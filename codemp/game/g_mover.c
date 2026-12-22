/*
===========================================================================
Copyright (C) 1999 - 2005, Id Software, Inc.
Copyright (C) 2000 - 2013, Raven Software, Inc.
Copyright (C) 2001 - 2013, Activision, Inc.
Copyright (C) 2005 - 2015, ioquake3 contributors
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

#include "g_local.h"

/*
===============================================================================

PUSHMOVE

===============================================================================
*/

void MatchTeam(gentity_t* team_leader, int mover_state, int time);

typedef struct pushed_s
{
	gentity_t* ent;
	vec3_t origin;
	vec3_t angles;
	float deltayaw;
} pushed_t;

pushed_t pushed[MAX_GENTITIES], * pushed_p;

#define MOVER_START_ON		1
#define MOVER_FORCE_ACTIVATE	2
#define MOVER_CRUSHER		4
#define MOVER_TOGGLE		8
#define MOVER_LOCKED		16
#define MOVER_GOODIE		32
#define MOVER_PLAYER_USE	64
#define MOVER_INACTIVE		128

int BMS_START = 0;
int BMS_MID = 1;
int BMS_END = 2;

/*
-------------------------
G_PlayDoorLoopSound
-------------------------
*/

void G_PlayDoorLoopSound(gentity_t* ent)
{
	if (!ent->soundSet || !ent->soundSet[0])
	{
		return;
	}

	ent->s.soundSetIndex = G_SoundSetIndex(ent->soundSet);
	ent->s.loopIsSoundset = qtrue;
	ent->s.loopSound = BMS_MID;
	/*
	ent->s.soundSetIndex = G_SoundSetIndex(ent->soundSet);
	ent->loopingOnClient = qtrue;
	G_AddEvent(ent, EV_PLAYDOORLOOPSOUND, 0);
	*/
}

/*
-------------------------
G_PlayDoorSound
-------------------------
*/

void G_PlayDoorSound(gentity_t* ent, const int type)
{
	if (!ent->soundSet || !ent->soundSet[0])
	{
		return;
	}

	ent->s.soundSetIndex = G_SoundSetIndex(ent->soundSet);

	G_AddEvent(ent, EV_PLAYDOORSOUND, type);
}

/*
============
G_TestEntityPosition

============
*/
gentity_t* G_TestEntityPosition(const gentity_t* ent)
{
	trace_t tr = { 0 };
	int mask = 0;

	if (ent->clipmask)
	{
		mask = ent->clipmask;
	}
	else
	{
		mask = MASK_SOLID;
	}
	if (ent->client)
	{
		vec3_t vMax = { 0 };
		VectorCopy(ent->r.maxs, vMax);
		if (vMax[2] < 1)
		{
			vMax[2] = 1;
		}
		trap->Trace(&tr, ent->client->ps.origin, ent->r.mins, vMax, ent->client->ps.origin, ent->s.number, mask, qfalse,
			0, 0);
	}
	else
	{
		trap->Trace(&tr, ent->s.pos.trBase, ent->r.mins, ent->r.maxs, ent->s.pos.trBase, ent->s.number, mask, qfalse, 0,
			0);
	}

	if (tr.startsolid)
		return &g_entities[tr.entityNum];

	return NULL;
}

/*
================
G_CreateRotationMatrix
================
*/
static void G_CreateRotationMatrix(vec3_t angles, matrix3_t matrix)
{
	AngleVectors(angles, matrix[0], matrix[1], matrix[2]);
	VectorInverse(matrix[1]);
}

/*
================
G_TransposeMatrix
================
*/
static void G_TransposeMatrix(matrix3_t matrix, matrix3_t transpose)
{
	for (int i = 0; i < 3; i++)
	{
		for (int j = 0; j < 3; j++)
		{
			transpose[i][j] = matrix[j][i];
		}
	}
}

/*
================
G_RotatePoint
================
*/
static void G_RotatePoint(vec3_t point, matrix3_t matrix)
{
	vec3_t tvec = { 0 };

	VectorCopy(point, tvec);
	point[0] = DotProduct(matrix[0], tvec);
	point[1] = DotProduct(matrix[1], tvec);
	point[2] = DotProduct(matrix[2], tvec);
}

/*
==================
G_TryPushingEntity

Returns qfalse if the move is blocked
==================
*/
static qboolean G_TryPushingEntity(gentity_t* check, gentity_t* pusher, vec3_t move, vec3_t amove)
{
	matrix3_t matrix = { 0 }, transpose = { 0 };
	vec3_t org = { 0 }, org2 = { 0 }, move2 = { 0 };

	//This was only serverside not to mention it was never set.
	/*
	// EF_MOVER_STOP will just stop when contacting another entity
	// instead of pushing it, but entities can still ride on top of it
	if ( ( pusher->s.eFlags & EF_MOVER_STOP ) &&
		check->s.groundEntityNum != pusher->s.number ) {
		return qfalse;
	}
	*/
	if (pusher->s.apos.trType != TR_STATIONARY //rotating
		&& pusher->spawnflags & 16 //IMPACT
		&& Q_stricmp("func_rotating", pusher->classname) == 0)
	{
		//just blow the fuck out of them
		G_Damage(check, pusher, pusher, NULL, NULL, pusher->damage, DAMAGE_NO_KNOCKBACK, MOD_CRUSH);
		return qtrue;
	}

	// save off the old position
	if (pushed_p > &pushed[MAX_GENTITIES])
	{
		trap->Error(ERR_DROP, "pushed_p > &pushed[MAX_GENTITIES]");
	}
	pushed_p->ent = check;
	VectorCopy(check->s.pos.trBase, pushed_p->origin);
	VectorCopy(check->s.apos.trBase, pushed_p->angles);
	if (check->client)
	{
		pushed_p->deltayaw = check->client->ps.delta_angles[YAW];
		VectorCopy(check->client->ps.origin, pushed_p->origin);
	}
	pushed_p++;

	// try moving the contacted entity
	// figure movement due to the pusher's amove
	G_CreateRotationMatrix(amove, transpose);
	G_TransposeMatrix(transpose, matrix);
	if (check->client)
	{
		VectorSubtract(check->client->ps.origin, pusher->r.currentOrigin, org);
	}
	else
	{
		VectorSubtract(check->s.pos.trBase, pusher->r.currentOrigin, org);
	}
	VectorCopy(org, org2);
	G_RotatePoint(org2, matrix);
	VectorSubtract(org2, org, move2);
	// add movement
	VectorAdd(check->s.pos.trBase, move, check->s.pos.trBase);
	VectorAdd(check->s.pos.trBase, move2, check->s.pos.trBase);
	if (check->client)
	{
		VectorAdd(check->client->ps.origin, move, check->client->ps.origin);
		VectorAdd(check->client->ps.origin, move2, check->client->ps.origin);
		// make sure the client's view rotates when on a rotating mover
		check->client->ps.delta_angles[YAW] += ANGLE2SHORT(amove[YAW]);
	}

	// may have pushed them off an edge
	if (check->s.groundEntityNum != pusher->s.number)
	{
		check->s.groundEntityNum = ENTITYNUM_NONE;
	}

	const gentity_t* block = G_TestEntityPosition(check);
	if (!block)
	{
		// pushed ok
		if (check->client)
		{
			VectorCopy(check->client->ps.origin, check->r.currentOrigin);
		}
		else
		{
			VectorCopy(check->s.pos.trBase, check->r.currentOrigin);
		}
		trap->LinkEntity((sharedEntity_t*)check);
		return qtrue;
	}

	if (check->takedamage && !check->client && check->s.weapon && check->r.ownerNum < MAX_CLIENTS &&
		check->health < 500)
	{
		if (check->health > 0)
		{
			G_Damage(check, pusher, pusher, vec3_origin, check->r.currentOrigin, 999, 0, MOD_UNKNOWN);
		}
	}
	// if it is ok to leave in the old position, do it
	// this is only relevent for riding entities, not pushed
	// Sliding trapdoors can cause this.
	VectorCopy((pushed_p - 1)->origin, check->s.pos.trBase);
	if (check->client)
	{
		VectorCopy((pushed_p - 1)->origin, check->client->ps.origin);
	}
	VectorCopy((pushed_p - 1)->angles, check->s.apos.trBase);
	block = G_TestEntityPosition(check);
	if (!block)
	{
		check->s.groundEntityNum = ENTITYNUM_NONE;
		pushed_p--;
		return qtrue;
	}

	// blocked
	return qfalse;
}

void g_explode_missile(gentity_t* ent);

/*
============
G_MoverPush

Objects need to be moved back on a failed push,
otherwise riders would continue to slide.
If qfalse is returned, *obstacle will be the blocking entity
============
*/
void NPC_RemoveBody(gentity_t* ent);

/*
(2026-12-20, Jace) A lift that comes down on an NPC disintegrates him and goes on. He blocked it: a lift made of a door
went back up, waited, came down again and took its 2 damage off him each time (measured on kejim_post: a stormtrooper
had lost 16 of his 44 health after 16 s and 8 tries), a mover with no blocked function stood still for good. The lift
never arrived and the level hung.
A lift is: a mover that comes straight down, with him standing under its underside and not riding it, and
- a func_door that travels clearly further than it is high (more than 1.25 times and 16 units; a door travels its
  own height less its lip), or
- any other mover with room to stand on (48 units each way).
So a door that closes on someone in its doorway opens again as ever. A vehicle with somebody in it blocks it as before.
An NPC that can not die (undying, god mode) or that a mission fails without (they are put down, not killed -
G_MissionCriticalNPC) is put aside instead (DH 2026-12-20: "ja"): next to the lift, on the nearest side that has
nothing solid between him and it, room for him and ground to stand on. Only if there is no such place does he block it.
*/
static qboolean G_LiftPutsAsideNPC(const gentity_t* pusher, gentity_t* check)
{
	static const float margins[3] = { 4.0f, 28.0f, 56.0f };
	static const float lifts[2] = { 18.0f, 40.0f }; // (the floor next to a lift is often a step higher than its pit)
	vec3_t best = { 0 };
	float best_dist = 0.0f;
	qboolean found = qfalse;
	int m, side, l;

	for (m = 0; m < 3 && !found; m++)
	{
		for (side = 0; side < 4; side++)
		{
			vec3_t spot = { 0 };
			trace_t tr;

			VectorCopy(check->r.currentOrigin, spot);
			switch (side)
			{
			case 0: spot[0] = pusher->r.absmin[0] - check->r.maxs[0] - margins[m]; break;
			case 1: spot[0] = pusher->r.absmax[0] - check->r.mins[0] + margins[m]; break;
			case 2: spot[1] = pusher->r.absmin[1] - check->r.maxs[1] - margins[m]; break;
			default: spot[1] = pusher->r.absmax[1] - check->r.mins[1] + margins[m]; break;
			}
			// (a shaft's wall between him and the place: it would be in another room, or in none)
			trap->Trace(&tr, check->r.currentOrigin, NULL, NULL, spot, check->s.number, MASK_SOLID, qfalse, 0, 0);
			if (tr.fraction < 1.0f || tr.startsolid || tr.allsolid)
			{
				continue;
			}
			for (l = 0; l < 2; l++)
			{
				vec3_t top = { 0 }, bottom = { 0 };
				float dist = 0.0f;

				VectorCopy(spot, top);
				top[2] += lifts[l];
				VectorCopy(spot, bottom);
				bottom[2] -= 64.0f;
				trap->Trace(&tr, top, check->r.mins, check->r.maxs, bottom, check->s.number,
					check->clipmask ? check->clipmask : MASK_NPCSOLID, qfalse, 0, 0);
				if (tr.startsolid || tr.allsolid || tr.fraction >= 1.0f)
				{
					continue; // (no room, or nothing to stand on)
				}
				dist = DistanceSquared(check->r.currentOrigin, tr.endpos);
				if (!found || dist < best_dist)
				{
					found = qtrue;
					best_dist = dist;
					VectorCopy(tr.endpos, best);
				}
				break;
			}
		}
	}
	if (!found)
	{
		return qfalse;
	}
	G_SetOrigin(check, best);
	VectorCopy(best, check->client->ps.origin);
	VectorClear(check->client->ps.velocity);
	check->client->ps.eFlags ^= EF_TELEPORT_BIT; // (the clients do not draw him sliding there)
	trap->LinkEntity((sharedEntity_t*)check);
	return qtrue;
}

static qboolean G_LiftDisintegratesNPC(gentity_t* pusher, gentity_t* check, const vec3_t move)
{
	if (move[2] >= 0.0f || move[0] || move[1] || check->s.eType != ET_NPC || !check->client || !check->NPC
		|| check->health <= 0 || check->s.groundEntityNum == pusher->s.number
		|| check->r.currentOrigin[2] >= pusher->r.absmin[2])
	{
		return qfalse;
	}
	if (pusher->classname && !Q_stricmp(pusher->classname, "func_door"))
	{
		if (fabs(pusher->pos2[2] - pusher->pos1[2]) <= (pusher->r.maxs[2] - pusher->r.mins[2]) * 1.25f + 16.0f)
		{
			return qfalse; // a door
		}
	}
	else if (pusher->r.maxs[0] - pusher->r.mins[0] < 48.0f || pusher->r.maxs[1] - pusher->r.mins[1] < 48.0f)
	{
		return qfalse;
	}
	if (check->m_pVehicle && check->m_pVehicle->m_pPilot)
	{
		return qfalse;
	}
	if (check->flags & (FL_GODMODE | FL_UNDYING) || G_MissionCriticalNPC(check))
	{
		return G_LiftPutsAsideNPC(pusher, check);
	}

	g_disintegratingHit = check->s.number;
	G_Damage(check, pusher, pusher, NULL, NULL, 99999, DAMAGE_NO_PROTECTION | DAMAGE_NO_KNOCKBACK, MOD_CRUSH);
	g_disintegratingHit = ENTITYNUM_NONE;
	if (check->health > 0)
	{
		return qfalse;
	}
	check->client->ps.eFlags |= EF_DISINTEGRATION;
	VectorCopy(check->client->ps.origin, check->client->ps.lastHitLoc);
	VectorClear(check->client->ps.velocity);
	check->r.contents = 0;
	return qtrue;
}

static qboolean G_MoverPush(gentity_t* pusher, vec3_t move, vec3_t amove, gentity_t** obstacle)
{
	int i = 0;
	vec3_t mins = { 0 }, maxs = { 0 };

	// FIX: move large array off the stack (removes C6262)
	static int entity_list[MAX_GENTITIES];

	vec3_t totalMins = { 0 }, totalMaxs = { 0 };

	*obstacle = NULL;

	if (pusher->r.currentAngles[0] || pusher->r.currentAngles[1] || pusher->r.currentAngles[2]
		|| amove[0] || amove[1] || amove[2])
	{
		const float radius = RadiusFromBounds(pusher->r.mins, pusher->r.maxs);
		for (i = 0; i < 3; i++)
		{
			mins[i] = pusher->r.currentOrigin[i] + move[i] - radius;
			maxs[i] = pusher->r.currentOrigin[i] + move[i] + radius;
			totalMins[i] = mins[i] - move[i];
			totalMaxs[i] = maxs[i] - move[i];
		}
	}
	else
	{
		for (i = 0; i < 3; i++)
		{
			mins[i] = pusher->r.absmin[i] + move[i];
			maxs[i] = pusher->r.absmax[i] + move[i];
		}

		VectorCopy(pusher->r.absmin, totalMins);
		VectorCopy(pusher->r.absmax, totalMaxs);

		for (i = 0; i < 3; i++)
		{
			if (move[i] > 0)
			{
				totalMaxs[i] += move[i];
			}
			else
			{
				totalMins[i] += move[i];
			}
		}
	}

	trap->UnlinkEntity((sharedEntity_t*)pusher);

	const int listedEntities =
		trap->EntitiesInBox(totalMins, totalMaxs, entity_list, MAX_GENTITIES);

	VectorAdd(pusher->r.currentOrigin, move, pusher->r.currentOrigin);
	VectorAdd(pusher->r.currentAngles, amove, pusher->r.currentAngles);
	trap->LinkEntity((sharedEntity_t*)pusher);

	for (int e = 0; e < listedEntities; e++)
	{
		gentity_t* check = &g_entities[entity_list[e]];

		if (check->s.eType != ET_PLAYER &&
			check->s.eType != ET_NPC &&
			!check->physicsObject)
		{
			continue;
		}

		if (check->s.groundEntityNum != pusher->s.number)
		{
			if (check->r.absmin[0] >= maxs[0] ||
				check->r.absmin[1] >= maxs[1] ||
				check->r.absmin[2] >= maxs[2] ||
				check->r.absmax[0] <= mins[0] ||
				check->r.absmax[1] <= mins[1] ||
				check->r.absmax[2] <= mins[2])
			{
				continue;
			}

			if (!G_TestEntityPosition(check))
			{
				continue;
			}
		}

		if (G_TryPushingEntity(check, pusher, move, amove))
		{
			continue;
		}

		if (pusher->damage && check->client && (pusher->spawnflags & 32))
		{
			G_Damage(check, pusher, pusher, NULL, NULL, pusher->damage, 0, MOD_CRUSH);
			continue;
		}

		if (check->s.eType == ET_BODY ||
			(check->s.eType == ET_PLAYER && check->health < 1))
		{
			G_Damage(check, pusher, pusher, NULL, NULL, 999, 0, MOD_CRUSH);
			continue;
		}

		if ((check->r.contents & CONTENTS_TRIGGER) &&
			check->s.weapon == G2_MODEL_PART)
		{
			G_FreeEntity(check);
			continue;
		}

		if (check->s.eFlags & EF_DROPPEDWEAPON)
		{
			G_FreeEntity(check);
			continue;
		}

		if (check->s.eType == ET_NPC &&
			check->health <= 0 &&
			!(check->flags & FL_NOTARGET))
		{
			NPC_RemoveBody(check);
			continue;
		}

		if (pusher->s.pos.trType == TR_SINE ||
			pusher->s.apos.trType == TR_SINE)
		{
			G_Damage(check, pusher, pusher, NULL, NULL, 99999, 0, MOD_CRUSH);
			continue;
		}

		if (G_LiftDisintegratesNPC(pusher, check, move))
		{
			continue;
		}

		*obstacle = check;

		for (pushed_t* p = pushed_p - 1; p >= pushed; p--)
		{
			VectorCopy(p->origin, p->ent->s.pos.trBase);
			VectorCopy(p->angles, p->ent->s.apos.trBase);

			if (p->ent->client)
			{
				p->ent->client->ps.delta_angles[YAW] = p->deltayaw;
				VectorCopy(p->origin, p->ent->client->ps.origin);
			}

			trap->LinkEntity((sharedEntity_t*)p->ent);
		}

		return qfalse;
	}

	return qtrue;
}

/*
=================
G_MoverTeam
=================
*/
static void G_MoverTeam(gentity_t* ent)
{
	gentity_t* part = NULL, * obstacle = NULL;

	obstacle = NULL;

	// make sure all team slaves can move before commiting
	// any moves or calling any think functions
	// if the move is blocked, all moved objects will be backed out
	pushed_p = pushed;
	for (part = ent; part; part = part->teamchain)
	{
		vec3_t angles = { 0 };
		vec3_t origin = { 0 };
		vec3_t amove = { 0 };
		vec3_t move = { 0 };
		// get current position
		BG_EvaluateTrajectory(&part->s.pos, level.time, origin);
		BG_EvaluateTrajectory(&part->s.apos, level.time, angles);
		VectorSubtract(origin, part->r.currentOrigin, move);
		VectorSubtract(angles, part->r.currentAngles, amove);
		if (!VectorCompare(move, vec3_origin)
			|| !VectorCompare(amove, vec3_origin))
		{
			//actually moved
			if (!G_MoverPush(part, move, amove, &obstacle))
			{
				break; // move was blocked
			}
		}
	}

	if (part)
	{
		// go back to the previous position
		for (part = ent; part; part = part->teamchain)
		{
			part->s.pos.trTime += level.time - level.previousTime;
			part->s.apos.trTime += level.time - level.previousTime;
			BG_EvaluateTrajectory(&part->s.pos, level.time, part->r.currentOrigin);
			BG_EvaluateTrajectory(&part->s.apos, level.time, part->r.currentAngles);
			trap->LinkEntity((sharedEntity_t*)part);
		}

		// if the pusher has a "blocked" function, call it
		if (ent->blocked)
		{
			ent->blocked(ent, obstacle);
		}
		return;
	}

	// the move succeeded
	for (part = ent; part; part = part->teamchain)
	{
		// call the reached function if time is at or past end point
		if (part->s.pos.trType == TR_LINEAR_STOP ||
			part->s.pos.trType == TR_NONLINEAR_STOP)
		{
			if (level.time >= part->s.pos.trTime + part->s.pos.trDuration)
			{
				if (part->reached)
				{
					part->reached(part);
				}
			}
		}
	}
}

/*
================
G_RunMover

================
*/
// a vector with no NaN / infinite / absurd component (a place: 1.0e7; a speed: G_DELTA_MAX)
static qboolean G_VecSaneMax(const vec3_t v, const float most)
{
	for (int i = 0; i < 3; i++)
	{
		if (v[i] != v[i] || v[i] > most || v[i] < -most)
		{
			return qfalse;
		}
	}
	return qtrue;
}

static qboolean G_VecSane(const vec3_t v)
{
	return G_VecSaneMax(v, 1.0e7f);
}

// a script's instant move ("move <tag> 0": Q3_Lerp2Pos makes it 1 ms) has the whole way as its speed per second - ns_starpad's
// fly-over ships jump 11000 units back to their start, 1.1e7 a second. Only a speed beyond any map (2 * 65536 units in
// 1 ms = 1.3e8) is broken. (DH 2026-12-10: the 1.0e7 place limit stopped those ships at the far end for good)
#define G_DELTA_MAX 1.0e12f

// DH 2026-11-02: a mover whose trajectory went non-finite (a bad script / ROFF move: t1_rail's transports) stops at its
// last good spot, so it never reaches the clients ("RE_AddRefEntityToScene passed a refEntity which has an origin with
// a NaN component")
static void G_MoverSanityCheck(gentity_t* ent)
{
	if (!G_VecSane(ent->s.pos.trBase) || !G_VecSaneMax(ent->s.pos.trDelta, G_DELTA_MAX))
	{
		vec3_t good = { 0 };
		VectorCopy(G_VecSane(ent->r.currentOrigin) ? ent->r.currentOrigin : ent->s.origin, good);
		if (!G_VecSane(good))
		{
			VectorClear(good);
		}
		if (developer.integer)
		{
			Com_Printf(S_COLOR_YELLOW "G_RunMover: %s (%s) had a non-finite position, stopped at %s\n",
				ent->classname, ent->targetname ? ent->targetname : "", vtos(good));
		}
		ent->s.pos.trType = TR_STATIONARY;
		VectorCopy(good, ent->s.pos.trBase);
		VectorClear(ent->s.pos.trDelta);
		VectorCopy(good, ent->r.currentOrigin);
		trap->LinkEntity((sharedEntity_t*)ent);
	}
	if (!G_VecSane(ent->s.apos.trBase) || !G_VecSaneMax(ent->s.apos.trDelta, G_DELTA_MAX))
	{
		ent->s.apos.trType = TR_STATIONARY;
		VectorCopy(G_VecSane(ent->r.currentAngles) ? ent->r.currentAngles : vec3_origin, ent->s.apos.trBase);
		VectorClear(ent->s.apos.trDelta);
	}
}

void G_RunMover(gentity_t* ent)
{
	// if not a team captain, don't do anything, because
	// the captain will handle everything
	if (ent->flags & FL_TEAMSLAVE)
	{
		return;
	}

	G_MoverSanityCheck(ent);

	// if stationary at one of the positions, don't move anything
	if (ent->s.pos.trType != TR_STATIONARY || ent->s.apos.trType != TR_STATIONARY)
	{
		G_MoverTeam(ent);
	}

	// check think function
	G_RunThink(ent);
}

/*
============================================================================

GENERAL MOVERS

Doors, plats, and buttons are all binary (two position) movers
Pos1 is "at rest", pos2 is "activated"
============================================================================
*/

/*
CalcTeamDoorCenter

Finds all the doors of a team and returns their center position
*/

void CalcTeamDoorCenter(const gentity_t* ent, vec3_t center)
{
	//Start with our center
	VectorAdd(ent->r.mins, ent->r.maxs, center);
	VectorScale(center, 0.5, center);
	for (const gentity_t* slave = ent->teamchain; slave; slave = slave->teamchain)
	{
		vec3_t slavecenter = { 0 };
		//Find slave's center
		VectorAdd(slave->r.mins, slave->r.maxs, slavecenter);
		VectorScale(slavecenter, 0.5, slavecenter);
		//Add that to our own, find middle
		VectorAdd(center, slavecenter, center);
		VectorScale(center, 0.5, center);
	}
}

/*
===============
SetMoverState
===============
*/
void SetMoverState(gentity_t* ent, const moverState_t moverState, const int time)
{
	vec3_t delta = { 0 };
	float f = 0.0f;

	ent->moverState = moverState;

	ent->s.pos.trTime = time;

	if (ent->s.pos.trDuration <= 0)
	{
		//Don't allow divide by zero!
		ent->s.pos.trDuration = 1;
	}

	switch (moverState)
	{
	case MOVER_POS1:
		VectorCopy(ent->pos1, ent->s.pos.trBase);
		ent->s.pos.trType = TR_STATIONARY;
		break;
	case MOVER_POS2:
		VectorCopy(ent->pos2, ent->s.pos.trBase);
		ent->s.pos.trType = TR_STATIONARY;
		break;
	case MOVER_1TO2:
		VectorCopy(ent->pos1, ent->s.pos.trBase);
		VectorSubtract(ent->pos2, ent->pos1, delta);
		f = 1000.0 / ent->s.pos.trDuration;
		VectorScale(delta, f, ent->s.pos.trDelta);
		if (ent->alt_fire)
		{
			ent->s.pos.trType = TR_LINEAR_STOP;
		}
		else
		{
			ent->s.pos.trType = TR_NONLINEAR_STOP;
		}
		break;
	case MOVER_2TO1:
		VectorCopy(ent->pos2, ent->s.pos.trBase);
		VectorSubtract(ent->pos1, ent->pos2, delta);
		f = 1000.0 / ent->s.pos.trDuration;
		VectorScale(delta, f, ent->s.pos.trDelta);
		if (ent->alt_fire)
		{
			ent->s.pos.trType = TR_LINEAR_STOP;
		}
		else
		{
			ent->s.pos.trType = TR_NONLINEAR_STOP;
		}
		break;
	}
	BG_EvaluateTrajectory(&ent->s.pos, level.time, ent->r.currentOrigin);
	trap->LinkEntity((sharedEntity_t*)ent);
}

/*
================
MatchTeam

All entities in a mover team will move from pos1 to pos2
in the same amount of time
================
*/
void MatchTeam(gentity_t* team_leader, const int mover_state, const int time)
{
	for (gentity_t* slave = team_leader; slave; slave = slave->teamchain)
	{
		SetMoverState(slave, mover_state, time);
	}
}

/*
================
ReturnToPos1
================
*/
static void ReturnToPos1(gentity_t* ent)
{
	ent->think = 0;
	ent->nextthink = 0;
	ent->s.time = level.time;

	MatchTeam(ent, MOVER_2TO1, level.time);

	// starting sound
	G_PlayDoorLoopSound(ent);
	G_PlayDoorSound(ent, BMS_START); //??
}

// Missions (GT_SINGLE_PLAYER): a door that has opened stays open (it does not go back after its wait), so no player
// is shut out behind it once it has opened for someone or for a script (t1_fatal). Toggle doors (8) as before.
// A lift is a func_door too (kejim_post's main lift, 2026-11-18: it stayed down and shut the player in): a flat one
// (thinner than it is wide either way) that moves up or down. It goes back after its wait, as in SP.
static qboolean G_DoorIsLift(const gentity_t* ent)
{
	vec3_t size = { 0 }, move = { 0 };

	VectorSubtract(ent->r.maxs, ent->r.mins, size);
	VectorSubtract(ent->pos2, ent->pos1, move);
	const float len = VectorLength(move);
	if (len < 1.0f || fabs(move[2]) < len * 0.7f)
	{
		return qfalse; // (not vertical)
	}
	if (size[2] < size[0] && size[2] < size[1])
	{
		return qtrue;
	}
	// a pillar that carries the players on its top (the team, 2026-12-13, bespin_undercity: "the lift behind us does
	// not work any more"): wide both ways and a long way to go - JKO's lifts (128 x 128 x 392, 376 up) and MD's
	// (md_dd controlroom_elevator, falconelevator). A door that slides up is thin one way or goes its own height
	return size[0] >= 96.0f && size[1] >= 96.0f && len >= 192.0f ? qtrue : qfalse;
}

// A door that fires a closetarget has to shut again: the map waits for it. JKO's lifts are such doors - they go up,
// come back after their wait and their closetarget (lift_end) switches their call buttons back on; held open they
// stayed up for good with the buttons off (bespin_undercity, bespin_streets, bespin_platform, doom_comm,
// doom_detention, doom_shields). The same for a real door whose shutting goes on with the map (yavin2, taspir2,
// ns_hideout, kejim_base, md_jt). Any door of its team counts.
static qboolean G_DoorHasCloseTarget(const gentity_t* ent)
{
	const gentity_t* door = ent->teammaster ? ent->teammaster : ent;

	if (ent->closetarget && ent->closetarget[0])
	{
		return qtrue;
	}
	for (int i = 0; door && i < 16; door = door->teamchain, i++)
	{
		if (door->closetarget && door->closetarget[0])
		{
			return qtrue;
		}
	}
	return qfalse;
}

// (the team, 2026-12-13: "after its lock is cut the door should not stand open for good, but open and shut like a
// normal door") A door every player opens himself shuts again after its wait, as in SP: nobody is shut out behind it.
// That is a door with its own touch trigger (no targetname; not opened by use, the Force or a shot) while the trigger
// is on - a JKO door's maglock switches it off until the lock is cut (g_misc.c maglock_link) - and the door is not
// locked. Doors a script, a switch or a map trigger opens stay open as before.
qboolean G_TriggerActive(const gentity_t* self);

static qboolean G_DoorOpensByTouch(const gentity_t* ent)
{
	const gentity_t* door = ent;
	gentity_t* trigger = NULL;

	for (int i = 0; i < 8 && door->teammaster && door->teammaster != door && door->flags & FL_TEAMSLAVE; i++)
	{
		door = door->teammaster;
	}
	if (door->spawnflags & MOVER_LOCKED)
	{
		return qfalse;
	}
	while ((trigger = G_Find(trigger, FOFS(classname), "trigger_door")) != NULL)
	{
		if (trigger->parent == door)
		{
			return G_TriggerActive(trigger);
		}
	}
	return qfalse;
}

static qboolean G_MissionDoorStaysOpen(const gentity_t* ent)
{
	return level.gametype == GT_SINGLE_PLAYER && !(ent->spawnflags & 8)
		&& ent->classname && !Q_stricmp(ent->classname, "func_door") && !G_DoorIsLift(ent) && !G_DoorHasCloseTarget(ent)
		&& !G_DoorOpensByTouch(ent) ? qtrue : qfalse;
}

/*
================
Reached_BinaryMover
================
*/
static void Reached_BinaryMover(gentity_t* ent)
{
	// stop the looping sound
	ent->s.loopSound = 0;
	ent->s.loopIsSoundset = qfalse;

	if (ent->moverState == MOVER_1TO2)
	{
		//reached open
		vec3_t doorcenter = { 0 };

		// reached pos2
		SetMoverState(ent, MOVER_POS2, level.time);

		CalcTeamDoorCenter(ent, doorcenter);

		// play sound
		G_PlayDoorSound(ent, BMS_END);

		if (ent->wait < 0)
		{
			//Done for good
			ent->think = 0;
			ent->nextthink = 0;
			ent->use = 0;
		}
		else if (G_MissionDoorStaysOpen(ent))
		{
			// a mission: open for good (still usable by a script)
			ent->think = 0;
			ent->nextthink = 0;
		}
		else
		{
			// return to pos1 after a delay
			ent->think = ReturnToPos1;
			if (ent->spawnflags & 8)
			{
				//Toggle, keep think, wait for next use?
				ent->nextthink = -1;
			}
			else
			{
				ent->nextthink = level.time + ent->wait;
			}
		}

		// fire targets
		if (!ent->activator)
		{
			ent->activator = ent;
		}
		G_UseTargets2(ent, ent->activator, ent->opentarget);
	}
	else if (ent->moverState == MOVER_2TO1)
	{
		//closed
		vec3_t doorcenter = { 0 };

		// reached pos1
		SetMoverState(ent, MOVER_POS1, level.time);

		CalcTeamDoorCenter(ent, doorcenter);

		// play sound
		G_PlayDoorSound(ent, BMS_END);

		// close areaportals
		if (ent->teammaster == ent || !ent->teammaster)
		{
			trap->AdjustAreaPortalState((sharedEntity_t*)ent, qfalse);
		}
		G_UseTargets2(ent, ent->activator, ent->closetarget);
	}
	else
	{
		trap->Error(ERR_DROP, "Reached_BinaryMover: bad moverState");
	}
}

/*
================
Use_BinaryMover_Go
================
*/
static void Use_BinaryMover_Go(gentity_t* ent)
{
	int total = 0;
	int partial = 0;
	//	gentity_t	*other = ent->enemy;
	gentity_t* activator = ent->activator;

	ent->activator = activator;

	if (ent->moverState == MOVER_POS1)
	{
		vec3_t doorcenter = { 0 };

		// start moving 50 msec later, becase if this was player
		// triggered, level.time hasn't been advanced yet
		MatchTeam(ent, MOVER_1TO2, level.time + 50);

		CalcTeamDoorCenter(ent, doorcenter);

		// starting sound
		G_PlayDoorLoopSound(ent);
		G_PlayDoorSound(ent, BMS_START);
		ent->s.time = level.time;

		// open areaportal
		if (ent->teammaster == ent || !ent->teammaster)
		{
			trap->AdjustAreaPortalState((sharedEntity_t*)ent, qtrue);
		}
		G_UseTargets(ent, ent->activator);
		return;
	}

	// if all the way up, just delay before coming down
	if (ent->moverState == MOVER_POS2)
	{
		if (G_MissionDoorStaysOpen(ent))
		{
			// a mission: it stays open (Reached_BinaryMover), using it again does not send it back
			ent->think = 0;
			ent->nextthink = 0;
			G_UseTargets2(ent, ent->activator, ent->target2);
			return;
		}
		//have to do this because the delay sets our think to Use_BinaryMover_Go
		ent->think = ReturnToPos1;
		if (ent->spawnflags & 8)
		{
			//TOGGLE doors don't use wait!
			ent->nextthink = level.time + FRAMETIME;
		}
		else
		{
			ent->nextthink = level.time + ent->wait;
		}
		G_UseTargets2(ent, ent->activator, ent->target2);
		return;
	}

	// only partway down before reversing
	if (ent->moverState == MOVER_2TO1)
	{
		if (ent->s.pos.trType == TR_NONLINEAR_STOP)
		{
			vec3_t curDelta = { 0 };
			total = ent->s.pos.trDuration - 50;
			VectorSubtract(ent->r.currentOrigin, ent->pos1, curDelta);
			float fPartial = VectorLength(curDelta) / VectorLength(ent->s.pos.trDelta);
			VectorScale(ent->s.pos.trDelta, fPartial, curDelta);
			fPartial /= ent->s.pos.trDuration;
			fPartial /= 0.001f;
			fPartial = acos(fPartial);
			fPartial = RAD2DEG(fPartial);
			fPartial = (90.0f - fPartial) / 90.0f * ent->s.pos.trDuration;
			partial = total - floor(fPartial);
		}
		else
		{
			total = ent->s.pos.trDuration;
			partial = level.time - ent->s.pos.trTime;
		}

		if (partial > total)
		{
			partial = total;
		}
		ent->s.pos.trTime = level.time - (total - partial); //ent->s.time;

		MatchTeam(ent, MOVER_1TO2, ent->s.pos.trTime);

		G_PlayDoorSound(ent, BMS_START);

		return;
	}

	// only partway up before reversing
	if (ent->moverState == MOVER_1TO2)
	{
		if (ent->s.pos.trType == TR_NONLINEAR_STOP)
		{
			vec3_t curDelta = { 0 };
			total = ent->s.pos.trDuration - 50;
			VectorSubtract(ent->r.currentOrigin, ent->pos2, curDelta);
			float fPartial = VectorLength(curDelta) / VectorLength(ent->s.pos.trDelta);
			VectorScale(ent->s.pos.trDelta, fPartial, curDelta);
			fPartial /= ent->s.pos.trDuration;
			fPartial /= 0.001f;
			fPartial = acos(fPartial);
			fPartial = RAD2DEG(fPartial);
			fPartial = (90.0f - fPartial) / 90.0f * ent->s.pos.trDuration;
			partial = total - floor(fPartial);
		}
		else
		{
			total = ent->s.pos.trDuration;
			partial = level.time - ent->s.pos.trTime;
		}
		if (partial > total)
		{
			partial = total;
		}

		ent->s.pos.trTime = level.time - (total - partial); //ent->s.time;
		MatchTeam(ent, MOVER_2TO1, ent->s.pos.trTime);

		G_PlayDoorSound(ent, BMS_START);
	}
}

// Missions (g_missionstate.c): a map start that goes back to a checkpoint puts a door's team open or shut as it was
// there (one on its way counts as where it goes), with its area portal as Use_BinaryMover_Go / Reached_BinaryMover
// have it: open while the door is not shut. Not lifts (they go back after their wait anyway).
void G_MissionDoorRestore(gentity_t* ent, const int state)
{
	gentity_t* master = ent->teammaster ? ent->teammaster : ent;
	const int now = master->moverState;
	const qboolean wasOpen = now == MOVER_POS2 || now == MOVER_1TO2 ? qtrue : qfalse;
	const qboolean open = state == MOVER_POS2 || state == MOVER_1TO2 ? qtrue : qfalse;

	if (open == wasOpen || G_DoorIsLift(master))
	{
		return;
	}
	MatchTeam(master, open ? MOVER_POS2 : MOVER_POS1, level.time);
	for (gentity_t* slave = master; slave; slave = slave->teamchain)
	{
		slave->s.loopSound = 0;
		slave->s.loopIsSoundset = qfalse;
		if (slave->think == ReturnToPos1 && (!open || !(slave->spawnflags & MOVER_TOGGLE)))
		{
			slave->think = 0; // (open for good as in a mission, or shut; a door's spawn think is left to run)
			slave->nextthink = 0;
		}
	}
	if (now == MOVER_POS1 && open)
	{
		trap->AdjustAreaPortalState((sharedEntity_t*)master, qtrue);
	}
	else if (now != MOVER_POS1 && !open)
	{
		trap->AdjustAreaPortalState((sharedEntity_t*)master, qfalse);
	}
}

void un_lock_doors(gentity_t* ent)
{
	//noise?
	//go through and unlock the door and all the slaves
	gentity_t* slave = ent;
	do
	{
		// want to allow locked toggle doors, so keep the targetname
		if (!(slave->spawnflags & MOVER_TOGGLE))
		{
			slave->targetname = NULL; //not usable ever again
		}
		slave->spawnflags &= ~MOVER_LOCKED;
		slave->s.frame = 1; //second stage of anim
		slave = slave->teamchain;
	} while (slave);
}

void lock_doors(gentity_t* ent)
{
	//noise?
	//go through and lock the door and all the slaves
	gentity_t* slave = ent;
	do
	{
		slave->spawnflags |= MOVER_LOCKED;
		slave->s.frame = 0; //first stage of anim
		slave = slave->teamchain;
	} while (slave);
}

/*
================
Use_BinaryMover
================
*/
extern qboolean INV_GoodieKeyTake(void);

static void Use_BinaryMover(gentity_t* ent, gentity_t* other, gentity_t* activator)
{
	if (!ent->use)
	{
		//I cannot be used anymore, must be a door with a wait of -1 that's opened.
		return;
	}

	// only the master should be used
	if (ent->flags & FL_TEAMSLAVE)
	{
		Use_BinaryMover(ent->teammaster, other, activator);
		return;
	}

	if (ent->flags & FL_INACTIVE)
	{
		return;
	}

	if (ent->spawnflags & MOVER_LOCKED)
	{
		//a locked door, unlock it
		un_lock_doors(ent);
		return;
	}

	if (ent->spawnflags & MOVER_GOODIE && level.gametype == GT_SINGLE_PLAYER)
	{
		// SP's GOODIE door (Missions - the supply rooms, 28 doors on 11 maps): it wants a supply key from whoever
		// opens it, takes it, and is an ordinary door from then on. It was never asked for here: every supply room
		// stood open.
		const qboolean human = activator && activator->client && activator->s.number < MAX_CLIENTS ? qtrue : qfalse;

		if (ent->fly_sound_debounce_time > level.time)
		{
			return;
		}
		if (human && INV_GoodieKeyTake())
		{
			//activator has a goodie key, remove it
			G_Sound(activator, CHAN_AUTO, G_SoundIndex("sound/movers/goodie_pass.wav"));
			// once the goodie mover has been used, it no longer requires a goodie key
			ent->spawnflags &= ~MOVER_GOODIE;
		}
		else
		{
			//don't have a goodie key
			if (human)
			{
				G_Sound(activator, CHAN_AUTO, G_SoundIndex("sound/movers/goodie_fail.wav"));
				ent->fly_sound_debounce_time = level.time + 5000;
				trap->SendServerCommand(activator - g_entities, "cp @SP_INGAME_NEED_KEY_TO_OPEN");
			}
			return;
		}
	}

	G_ActivateBehavior(ent, BSET_USE);

	ent->enemy = other;
	ent->activator = activator;
	if (ent->delay)
	{
		ent->think = Use_BinaryMover_Go;
		ent->nextthink = level.time + ent->delay;
	}
	else
	{
		Use_BinaryMover_Go(ent);
	}
}

/*
================
InitMover

"pos1", "pos2", and "speed" should be set before calling,
so the movement delta can be calculated
================
*/
void InitMoverTrData(gentity_t* ent)
{
	vec3_t move = { 0 };

	ent->s.pos.trType = TR_STATIONARY;
	VectorCopy(ent->pos1, ent->s.pos.trBase);

	// calculate time to reach second position from speed
	VectorSubtract(ent->pos2, ent->pos1, move);
	const float distance = VectorLength(move);
	if (!ent->speed)
	{
		ent->speed = 100;
	}
	VectorScale(move, ent->speed, ent->s.pos.trDelta);
	ent->s.pos.trDuration = distance * 1000 / ent->speed;
	if (ent->s.pos.trDuration <= 0)
	{
		ent->s.pos.trDuration = 1;
	}
}

static void InitMover(gentity_t* ent)
{
	// Safety: do nothing if ent is NULL
	if (!ent)
	{
		Com_Printf("InitMover: called with NULL ent\n");
		return;
	}

	float  light = 0.0f;
	vec3_t color = { 0 };

	// ----------------------------------------------------------------------
	// No locked doors in MP: clear MOVER_LOCKED on self and parent. Not in Missions (GT_SINGLE_PLAYER, 2026-11-30):
	// SP's maps keep their locks, a script unlocks them (t1_fatal: the lobby doors stay shut until the camera
	// console has been used, attackFromBehindDoor unlocks them)
	// ----------------------------------------------------------------------
	if (level.gametype != GT_SINGLE_PLAYER)
	{
		if (ent->spawnflags & MOVER_LOCKED)
		{
			ent->spawnflags &= ~MOVER_LOCKED;
		}

		if (ent->parent && (ent->parent->spawnflags & MOVER_LOCKED))
		{
			ent->parent->spawnflags &= ~MOVER_LOCKED;
		}
	}

	// ----------------------------------------------------------------------
	// Optional visual model: model2 used for drawing, brushes for clipping
	// ----------------------------------------------------------------------
	if (ent->model2)
	{
		if (strstr(ent->model2, ".glm"))
		{
			if (level.gametype == GT_SINGLE_PLAYER)
			{
				// An SP map's mover with a ghoul2 model (Missions: the ore carts of artus_mine, the glider of
				// yavin_swamp - they were not there at all). The client makes the model's instance (CG_Mover).
				ent->s.model_index2 = G_model_index(ent->model2);
				ent->s.modelGhoul2 = 1;
				ent->s.g2radius = 200;
			}
			else
			{
				// GLM movers not supported in MP
				ent->s.model_index2 = 0;
			}
		}
		else
		{
			ent->s.model_index2 = G_model_index(ent->model2);
		}

		// SP's "modelAngles": the model2's own rotation on top of the brush entity's (SP CG_Mover). It was not read,
		// so SP maps' model2s stood turned the wrong way (t2_rancor: the cell gates stood across the corridor instead
		// of in its walls; kor1's beam statues, t1_danger's ship parts, t1_surprise's crane). The client adds
		// s.angles2 to the mover's angles for the model2 (cg_ents.c CG_Mover); a mover does not use s.angles2 else.
		// Only while the map spawns: a func_usable that comes back (func_wait_return_solid) keeps what it got then.
		if (level.spawning)
		{
			G_SpawnVector("modelAngles", "0 0 0", ent->s.angles2);
		}
	}

	// ----------------------------------------------------------------------
	// Constant light setup from "light" and "color" spawn keys
	// ----------------------------------------------------------------------
	const qboolean lightSet = (G_SpawnFloat("light", "100", &light) == qtrue) ? qtrue : qfalse;
	const qboolean colorSet = (G_SpawnVector("color", "1 1 1", color) == qtrue) ? qtrue : qfalse;

	if (lightSet == qtrue || colorSet == qtrue)
	{
		int r = (int)(color[0] * 255.0f);
		if (r > 255)
		{
			r = 255;
		}
		else if (r < 0)
		{
			r = 0;
		}

		int g = (int)(color[1] * 255.0f);
		if (g > 255)
		{
			g = 255;
		}
		else if (g < 0)
		{
			g = 0;
		}

		int b = (int)(color[2] * 255.0f);
		if (b > 255)
		{
			b = 255;
		}
		else if (b < 0)
		{
			b = 0;
		}

		int i = (int)(light / 4.0f);
		if (i > 255)
		{
			i = 255;
		}
		else if (i < 0)
		{
			i = 0;
		}

		ent->s.constantLight = (r) | (g << 8) | (b << 16) | (i << 24);
	}

	// ----------------------------------------------------------------------
	// Mover behaviour setup
	// ----------------------------------------------------------------------
	ent->use = Use_BinaryMover;
	ent->reached = Reached_BinaryMover;

	ent->moverState = MOVER_POS1;
	ent->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	ent->s.eType = ET_MOVER;

	// Inactive movers
	if (ent->spawnflags & MOVER_INACTIVE)
	{
		ent->flags |= FL_INACTIVE;
	}

	// Player-usable movers
	if (ent->spawnflags & MOVER_PLAYER_USE)
	{
		ent->r.svFlags |= SVF_PLAYER_USABLE;
	}

	// ----------------------------------------------------------------------
	// Final origin and linking
	// ----------------------------------------------------------------------
	VectorCopy(ent->pos1, ent->r.currentOrigin);
	trap->LinkEntity((sharedEntity_t*)ent);

	InitMoverTrData(ent);
}

/*
===============================================================================

DOOR

A use can be triggered either by a touch function, by being shot, or by being
targeted by another entity.

===============================================================================
*/

/*
================
Blocked_Door
================
*/
static void Blocked_Door(gentity_t* ent, gentity_t* other)
{
	//determines if we need to relock after moving or not.
	const qboolean relock = ent->spawnflags & MOVER_LOCKED ? qtrue : qfalse;

	if (ent->damage)
	{
		G_Damage(other, ent, ent, NULL, NULL, ent->damage, 0, MOD_CRUSH);
	}
	if (ent->spawnflags & MOVER_CRUSHER)
	{
		return; // crushers don't reverse
	}

	// reverse direction
	Use_BinaryMover(ent, ent, other);

	if (relock)
	{
		//door was locked before reverse move, relock door.
		lock_doors(ent);
	}
}

/*
================
Touch_DoorTriggerSpectator
================
*/
static vec3_t doorangles = { 10000000.0, 0, 0 };

static void Touch_DoorTriggerSpectator(const gentity_t* ent, gentity_t* other, trace_t* trace)
{
	vec3_t origin = { 0 }, pMins = { 0 }, pMaxs = { 0 };
	trace_t tr = { 0 };

	const int axis = ent->count;
	// the constants below relate to constants in Think_SpawnNewDoorTrigger()
	const float doorMin = ent->r.absmin[axis] + 100;
	const float doorMax = ent->r.absmax[axis] - 100;

	VectorCopy(other->client->ps.origin, origin);

	if (origin[axis] < doorMin || origin[axis] > doorMax) return;

	if (fabs(origin[axis] - doorMax) < fabs(origin[axis] - doorMin))
	{
		origin[axis] = doorMin - 25; // 10
	}
	else
	{
		origin[axis] = doorMax + 25; // 10
	}

	VectorSet(pMins, -15.0f, -15.0f, DEFAULT_MINS_2);
	VectorSet(pMaxs, 15.0f, 15.0f, DEFAULT_MAXS_2);
	trap->Trace(&tr, origin, pMins, pMaxs, origin, other->s.number, other->clipmask, qfalse, 0, 0);
	if (!tr.startsolid &&
		!tr.allsolid &&
		tr.fraction == 1.0f &&
		tr.entityNum == ENTITYNUM_NONE)
	{
		TeleportPlayer(other, origin, doorangles);
	}
}

/*
================
Touch_DoorTrigger
================
*/
void Touch_DoorTrigger(gentity_t* ent, gentity_t* other, trace_t* trace)
{
	// SAFETY: prevent NULL dereference (fixes C6011)
	if (ent == NULL || ent->parent == NULL)
	{
		Com_Printf(S_COLOR_YELLOW "Touch_DoorTrigger: ent or ent->parent is NULL\n");
		return;
	}

	gentity_t* relockEnt = NULL;

	if (other->client && other->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		if (ent->parent->moverState != MOVER_1TO2 &&
			ent->parent->moverState != MOVER_POS2)
		{
			Touch_DoorTriggerSpectator(ent, other, trace);
		}
		return;
	}

	if (!ent->genericValue14 &&
		(!ent->parent || !ent->parent->genericValue14))
	{
		if (other->client && other->s.number >= MAX_CLIENTS &&
			other->s.eType == ET_NPC && other->s.NPC_class == CLASS_VEHICLE)
		{
			return;
		}

		if (other->client && other->s.number < MAX_CLIENTS &&
			other->client->ps.m_iVehicleNum)
		{
			return;
		}
	}

	if (ent->flags & FL_INACTIVE)
	{
		return;
	}

	if (ent->parent && (ent->parent->spawnflags & MOVER_LOCKED))
	{
		if (!ent->parent->alliedTeam ||
			!other->client ||
			other->client->sess.sessionTeam != ent->parent->alliedTeam)
		{
			return;
		}

		if (ent->parent->flags & FL_TEAMSLAVE)
		{
			relockEnt = ent->parent->teammaster;
		}
		else
		{
			relockEnt = ent->parent;
		}

		if (relockEnt != NULL)
		{
			relockEnt->spawnflags &= ~MOVER_LOCKED;
		}
	}

	if (ent->parent->moverState != MOVER_1TO2)
	{
		Use_BinaryMover(ent->parent, ent, other);
	}

	if (relockEnt != NULL)
	{
		relockEnt->spawnflags |= MOVER_LOCKED;
	}
}

/*
======================
Think_SpawnNewDoorTrigger

All of the parts of a door have been spawned, so create
a trigger that encloses all of them
======================
*/
static void Think_SpawnNewDoorTrigger(gentity_t* ent)
{
	// SAFETY: prevent NULL dereference (fixes C6011)
	if (ent == NULL)
	{
		Com_Printf(S_COLOR_YELLOW "Think_SpawnNewDoorTrigger: ent is NULL\n");
		return;
	}

	gentity_t* other = NULL;
	vec3_t mins = { 0 }, maxs = { 0 };

	// set all of the slaves as shootable
	if (ent->takedamage)
	{
		for (other = ent; other; other = other->teamchain)
		{
			other->takedamage = qtrue;
		}
	}

	// find the bounds of everything on the team
	VectorCopy(ent->r.absmin, mins);
	VectorCopy(ent->r.absmax, maxs);

	for (other = ent->teamchain; other; other = other->teamchain)
	{
		AddPointToBounds(other->r.absmin, mins, maxs);
		AddPointToBounds(other->r.absmax, mins, maxs);
	}

	// find the thinnest axis
	int best = 0;
	for (int i = 1; i < 3; i++)
	{
		if (maxs[i] - mins[i] < maxs[best] - mins[best])
		{
			best = i;
		}
	}
	maxs[best] += 120;
	mins[best] -= 120;

	// create a trigger with this size
	other = G_Spawn();
	VectorCopy(mins, other->r.mins);
	VectorCopy(maxs, other->r.maxs);
	other->parent = ent;
	other->r.contents = CONTENTS_TRIGGER;
	other->touch = Touch_DoorTrigger;
	trap->LinkEntity((sharedEntity_t*)other);
	other->classname = "trigger_door";
	other->count = best;

	MatchTeam(ent, ent->moverState, level.time);
}

static void Think_MatchTeam(gentity_t* ent)
{
	MatchTeam(ent, ent->moverState, level.time);
}

qboolean G_EntIsDoor(const int entityNum)
{
	if (entityNum < 0 || entityNum >= ENTITYNUM_WORLD)
	{
		return qfalse;
	}

	const gentity_t* ent = &g_entities[entityNum];
	if (ent && !Q_stricmp("func_door", ent->classname))
	{
		//blocked by a door
		return qtrue;
	}
	return qfalse;
}

gentity_t* G_FindDoorTrigger(const gentity_t* ent)
{
	gentity_t* owner = NULL;
	const gentity_t* door = ent;
	if (door->flags & FL_TEAMSLAVE)
	{
		//not the master door, get the master door
		while (door->teammaster && door->flags & FL_TEAMSLAVE)
		{
			door = door->teammaster;
		}
	}
	if (door->targetname)
	{
		//find out what is targeting it
		//FIXME: if ent->targetname, check what kind of trigger/ent is targetting it?  If a normal trigger (active, etc), then it's okay?
		while ((owner = G_Find(owner, FOFS(target), door->targetname)) != NULL)
		{
			if (owner && owner->r.contents & CONTENTS_TRIGGER)
			{
				return owner;
			}
		}
		owner = NULL;
		while ((owner = G_Find(owner, FOFS(target2), door->targetname)) != NULL)
		{
			if (owner && owner->r.contents & CONTENTS_TRIGGER)
			{
				return owner;
			}
		}
	}

	owner = NULL;
	while ((owner = G_Find(owner, FOFS(classname), "trigger_door")) != NULL)
	{
		if (owner->parent == door)
		{
			return owner;
		}
	}

	return NULL;
}

qboolean G_TriggerActive(const gentity_t* self);

qboolean G_EntIsUnlockedDoor(const int entityNum)
{
	if (entityNum < 0 || entityNum >= ENTITYNUM_WORLD)
	{
		return qfalse;
	}

	if (G_EntIsDoor(entityNum))
	{
		const gentity_t* ent = &g_entities[entityNum];
		gentity_t* owner = NULL;
		if (ent->flags & FL_TEAMSLAVE)
		{
			//not the master door, get the master door
			while (ent->teammaster && ent->flags & FL_TEAMSLAVE)
			{
				ent = ent->teammaster;
			}
		}
		if (ent->targetname)
		{
			//find out what is targetting it
			owner = NULL;
			//FIXME: if ent->targetname, check what kind of trigger/ent is targetting it?  If a normal trigger (active, etc), then it's okay?
			while ((owner = G_Find(owner, FOFS(target), ent->targetname)) != NULL)
			{
				if (!Q_stricmp("trigger_multiple", owner->classname)
					|| !Q_stricmp("trigger_once", owner->classname)) //FIXME: other triggers okay too?
				{
					if (G_TriggerActive(owner))
					{
						return qtrue;
					}
				}
			}
			owner = NULL;
			while ((owner = G_Find(owner, FOFS(target2), ent->targetname)) != NULL)
			{
				if (!Q_stricmp("trigger_multiple", owner->classname)) //FIXME: other triggers okay too?
				{
					if (G_TriggerActive(owner))
					{
						return qtrue;
					}
				}
			}
			return qfalse;
		}
		//check the door's auto-created trigger instead
		owner = G_FindDoorTrigger(ent);
		if (owner && owner->flags & FL_INACTIVE)
		{
			//owning auto-created trigger is inactive
			return qfalse;
		}
		if (!(ent->flags & FL_INACTIVE) && //assumes that the reactivate trigger isn't right next to the door!
			!ent->health &&
			!(ent->spawnflags & MOVER_PLAYER_USE) &&
			!(ent->spawnflags & MOVER_FORCE_ACTIVATE) &&
			!(ent->spawnflags & MOVER_LOCKED))
			//FIXME: what about MOVER_GOODIE?
		{
			return qtrue;
		}
	}
	return qfalse;
}

/*QUAKED func_door (0 .5 .8) ? START_OPEN FORCE_ACTIVATE CRUSHER TOGGLE LOCKED x PLAYER_USE INACTIVE
START_OPEN	the door to moves to its destination when spawned, and operate in reverse.  It is used to temporarily or permanently close off an area when triggered (not useful for touch or takedamage doors).
FORCE_ACTIVATE	Can only be activated by a force push or pull
CRUSHER		?
TOGGLE		wait in both the start and end states for a trigger event - does NOT work on Trek doors.
LOCKED		Starts locked, with the shader animmap at the first frame and inactive.  Once used, the animmap changes to the second frame and the door operates normally.  Note that you cannot use the door again after this.
PLAYER_USE	Player can use it with the use button
INACTIVE	must be used by a target_activate before it can be used

"target"     Door fires this when it starts moving from it's closed position to its open position.
"opentarget" Door fires this after reaching its "open" position
"target2"    Door fires this when it starts moving from it's open position to its closed position.
"closetarget" Door fires this after reaching its "closed" position
"model2"	.md3 model to also draw
"angle"		determines the opening direction
"targetname" if set, no touch field will be spawned and a remote button or trigger field activates the door.
"speed"		movement speed (100 default)
"wait"		wait before returning (3 default, -1 = never return)
"delay"		when used, how many seconds to wait before moving - default is none
"lip"		lip remaining at end of move (8 default)
"dmg"		damage to inflict when blocked (2 default, set to negative for no damage)
"color"		constantLight color
"light"		constantLight radius
"health"	if set, the door must be shot open
"linear"	set to 1 and it will move linearly rather than with acceleration (default is 0)
"teamallow" even if locked, this team can always open and close it just by walking up to it
	0 - none (locked to everyone)
	1 - red
	2 - blue
"vehopen"	if non-0, vehicles/players riding vehicles can open
*/
void SP_func_door(gentity_t* ent)
{
	vec3_t abs_movedir = { 0 };
	vec3_t size = { 0 };
	float lip = 0.0f;

	G_SpawnInt("vehopen", "0", &ent->genericValue14);

	ent->blocked = Blocked_Door;

	if (ent->spawnflags & MOVER_GOODIE && level.gametype == GT_SINGLE_PLAYER)
	{
		G_SoundIndex("sound/movers/goodie_fail.wav");
		G_SoundIndex("sound/movers/goodie_pass.wav");
	}

	// default speed of 400
	if (!ent->speed)
		ent->speed = 400;

	// default wait of 2 seconds
	if (!ent->wait)
		ent->wait = 2;
	ent->wait *= 1000;

	ent->delay *= 1000;

	// default lip of 8 units
	G_SpawnFloat("lip", "8", &lip);

	// default damage of 2 points
	G_SpawnInt("dmg", "2", &ent->damage);
	if (ent->damage < 0)
	{
		ent->damage = 0;
	}

	G_SpawnInt("teamallow", "0", &ent->alliedTeam);

	// first position at start
	VectorCopy(ent->s.origin, ent->pos1);

	// calculate second position
	trap->SetBrushModel((sharedEntity_t*)ent, ent->model);
	G_SetMovedir(ent->s.angles, ent->movedir);
	abs_movedir[0] = fabs(ent->movedir[0]);
	abs_movedir[1] = fabs(ent->movedir[1]);
	abs_movedir[2] = fabs(ent->movedir[2]);
	VectorSubtract(ent->r.maxs, ent->r.mins, size);
	const float distance = DotProduct(abs_movedir, size) - lip;
	VectorMA(ent->pos1, distance, ent->movedir, ent->pos2);

	// if "start_open", reverse position 1 and 2
	if (ent->spawnflags & 1)
	{
		vec3_t temp = { 0 };

		VectorCopy(ent->pos2, temp);
		VectorCopy(ent->s.origin, ent->pos2);
		VectorCopy(temp, ent->pos1);
	}

	if (ent->spawnflags & MOVER_LOCKED)
	{
		//a locked door, set up as locked until used directly
		ent->s.eFlags |= EF_SHADER_ANIM; //use frame-controlled shader anim
		ent->s.frame = 0; //first stage of anim
	}
	InitMover(ent);

	ent->nextthink = level.time + FRAMETIME;

	if (!(ent->flags & FL_TEAMSLAVE))
	{
		int health = 0;

		G_SpawnInt("health", "0", &health);

		if (health)
		{
			ent->takedamage = qtrue;
		}

		if (!(ent->spawnflags & MOVER_LOCKED) && (ent->targetname || health || ent->spawnflags & MOVER_PLAYER_USE || ent
			->spawnflags & MOVER_FORCE_ACTIVATE))
		{
			// non touch/shoot doors
			ent->think = Think_MatchTeam;

			if (ent->spawnflags & MOVER_FORCE_ACTIVATE)
			{
				//so we know it's push/pullable on the client
				ent->s.bolt1 = 1;
			}
		}
		else
		{
			//locked doors still spawn a trigger
			ent->think = Think_SpawnNewDoorTrigger;
		}
	}
}

/*
===============================================================================

PLAT

===============================================================================
*/

/*
==============
Touch_Plat

Don't allow descent if a living player is on it
===============
*/
static void Touch_Plat(gentity_t* ent, const gentity_t* other, trace_t* trace)
{
	if (!other->client || other->client->ps.stats[STAT_HEALTH] <= 0)
	{
		return;
	}

	// delay return-to-pos1 by one second
	if (ent->moverState == MOVER_POS2)
	{
		ent->nextthink = level.time + 1000;
	}
}

/*
==============
Touch_PlatCenterTrigger

If the plat is at the bottom position, start it going up
===============
*/
static void Touch_PlatCenterTrigger(gentity_t* ent, gentity_t* other, trace_t* trace)
{
	if (!other->client)
	{
		return;
	}

	if (ent->parent->moverState == MOVER_POS1)
	{
		Use_BinaryMover(ent->parent, ent, other);
	}
}

/*
================
SpawnPlatTrigger

Spawn a trigger in the middle of the plat's low position
Elevator cars require that the trigger extend through the entire low position,
not just sit on top of it.
================
*/
static void SpawnPlatTrigger(gentity_t* ent)
{
	vec3_t tmin = { 0 }, tmax = { 0 };

	// the middle trigger will be a thin trigger just
	// above the starting position
	gentity_t* trigger = G_Spawn();
	trigger->touch = Touch_PlatCenterTrigger;
	trigger->r.contents = CONTENTS_TRIGGER;
	trigger->parent = ent;

	tmin[0] = ent->pos1[0] + ent->r.mins[0] + 33;
	tmin[1] = ent->pos1[1] + ent->r.mins[1] + 33;
	tmin[2] = ent->pos1[2] + ent->r.mins[2];

	tmax[0] = ent->pos1[0] + ent->r.maxs[0] - 33;
	tmax[1] = ent->pos1[1] + ent->r.maxs[1] - 33;
	tmax[2] = ent->pos1[2] + ent->r.maxs[2] + 8;

	if (tmax[0] <= tmin[0])
	{
		tmin[0] = ent->pos1[0] + (ent->r.mins[0] + ent->r.maxs[0]) * 0.5;
		tmax[0] = tmin[0] + 1;
	}
	if (tmax[1] <= tmin[1])
	{
		tmin[1] = ent->pos1[1] + (ent->r.mins[1] + ent->r.maxs[1]) * 0.5;
		tmax[1] = tmin[1] + 1;
	}

	VectorCopy(tmin, trigger->r.mins);
	VectorCopy(tmax, trigger->r.maxs);

	trap->LinkEntity((sharedEntity_t*)trigger);
}

/*QUAKED func_plat (0 .5 .8) ? x x x x x x PLAYER_USE INACTIVE
PLAYER_USE	Player can use it with the use button
INACTIVE	must be used by a target_activate before it can be used

Plats are always drawn in the extended position so they will light correctly.

"lip"		default 8, protrusion above rest position
"height"	total height of movement, defaults to model height
"speed"		overrides default 200.
"dmg"		overrides default 2
"model2"	.md3 model to also draw
"color"		constantLight color
"light"		constantLight radius
*/
void SP_func_plat(gentity_t* ent)
{
	float lip = 0.0f, height = 0.0f;

	//	ent->sound1to2 = ent->sound2to1 = G_SoundIndex("sound/movers/plats/pt1_strt.wav");
	//	ent->soundPos1 = ent->soundPos2 = G_SoundIndex("sound/movers/plats/pt1_end.wav");

	VectorClear(ent->s.angles);

	G_SpawnFloat("speed", "200", &ent->speed);
	G_SpawnInt("dmg", "2", &ent->damage);
	G_SpawnFloat("wait", "1", &ent->wait);
	G_SpawnFloat("lip", "8", &lip);

	ent->wait = 1000;

	// create second position
	trap->SetBrushModel((sharedEntity_t*)ent, ent->model);

	if (!G_SpawnFloat("height", "0", &height))
	{
		height = ent->r.maxs[2] - ent->r.mins[2] - lip;
	}

	// pos1 is the rest (bottom) position, pos2 is the top
	VectorCopy(ent->s.origin, ent->pos2);
	VectorCopy(ent->pos2, ent->pos1);
	ent->pos1[2] -= height;

	InitMover(ent);

	// touch function keeps the plat from returning while
	// a live player is standing on it
	ent->touch = Touch_Plat;

	ent->blocked = Blocked_Door;

	ent->parent = ent; // so it can be treated as a door

	// spawn the trigger if one hasn't been custom made
	if (!ent->targetname)
	{
		SpawnPlatTrigger(ent);
	}
}

/*
===============================================================================

BUTTON

===============================================================================
*/

/*
==============
Touch_Button

===============
*/
void Touch_Button(gentity_t* ent, gentity_t* other, trace_t* trace)
{
	if (!other->client)
	{
		return;
	}

	if (ent->moverState == MOVER_POS1)
	{
		Use_BinaryMover(ent, other, other);
	}
}

/*QUAKED func_button (0 .5 .8) ? x x x x x x PLAYER_USE INACTIVE
PLAYER_USE	Player can use it with the use button
INACTIVE	must be used by a target_activate before it can be used

When a button is touched, it moves some distance in the direction of it's angle, triggers all of it's targets, waits some time, then returns to it's original position where it can be triggered again.

"model2"	.md3 model to also draw
"angle"		determines the opening direction
"target"	all entities with a matching targetname will be used
"speed"		override the default 40 speed
"wait"		override the default 1 second wait (-1 = never return)
"lip"		override the default 4 pixel lip remaining at end of move
"health"	if set, the button must be killed instead of touched
"color"		constantLight color
"light"		constantLight radius
*/
void SP_func_button(gentity_t* ent)
{
	vec3_t abs_movedir = { 0 };
	vec3_t size = { 0 };
	float lip = 0.0f;

	//	ent->sound1to2 = G_SoundIndex("sound/movers/switches/butn2.wav");

	if (!ent->speed)
	{
		ent->speed = 40;
	}

	if (!ent->wait)
	{
		ent->wait = 1;
	}
	ent->wait *= 1000;

	// first position
	VectorCopy(ent->s.origin, ent->pos1);

	// calculate second position
	trap->SetBrushModel((sharedEntity_t*)ent, ent->model);

	G_SpawnFloat("lip", "4", &lip);

	G_SetMovedir(ent->s.angles, ent->movedir);
	abs_movedir[0] = fabs(ent->movedir[0]);
	abs_movedir[1] = fabs(ent->movedir[1]);
	abs_movedir[2] = fabs(ent->movedir[2]);
	VectorSubtract(ent->r.maxs, ent->r.mins, size);
	const float distance = abs_movedir[0] * size[0] + abs_movedir[1] * size[1] + abs_movedir[2] * size[2] - lip;
	VectorMA(ent->pos1, distance, ent->movedir, ent->pos2);

	if (ent->health)
	{
		// shootable button
		ent->takedamage = qtrue;
	}
	else
	{
		// touchable button
		ent->touch = Touch_Button;
	}

	InitMover(ent);
}

/*
===============================================================================

TRAIN

===============================================================================
*/

#define TRAIN_START_ON		1
#define TRAIN_TOGGLE		2
#define TRAIN_BLOCK_STOPS	4
#define TRAIN_LOOP			32 // Missions: SP's LOOP (a ghoul2 model2 plays its animation round and round)
#define TRAIN_TIE			2048 // Missions: SP's TIE fighters of doom_detention

// SP's path_corner flags (Missions)
#define CORNER_TURN_TRAIN	1 // the train turns to face its way within two seconds
#define CORNER_INVISIBLE	2 // the train is not seen from here until it moves on
#define CORNER_YAW_TRAIN	4 // it turns about its upright axis only
#define CORNER_ROLL_TRAIN	8 // (with YAW_TRAIN) and banks into the turn

// Missions: SP hides a train at an INVISIBLE path_corner until it moves on - the TIE fighters of doom_detention wait
// out of sight below the hangar. SP's client draws no mover that is EF_NODRAW; MP's draws it whatever the flag says,
// so it is not sent either.
static void Train_Show(gentity_t* ent, const qboolean show)
{
	if (show)
	{
		ent->s.eFlags &= ~EF_NODRAW;
		ent->r.svFlags &= ~SVF_NOCLIENT;
	}
	else
	{
		ent->s.eFlags |= EF_NODRAW;
		ent->r.svFlags |= SVF_NOCLIENT;
	}
}

/*
===============
Think_BeginMoving

The wait time at a corner has completed, so start moving again
===============
*/
static void Think_BeginMoving(gentity_t* ent)
{
	G_PlayDoorSound(ent, BMS_START);
	G_PlayDoorLoopSound(ent);
	ent->s.pos.trTime = level.time;
	if (level.gametype == GT_SINGLE_PLAYER)
	{
		// As SP's: a TIE fighter is seen again when it leaves, and a train eases in and out unless its map says
		// "linear" - after a wait as well.
		if (ent->spawnflags & TRAIN_TIE)
		{
			Train_Show(ent, qtrue);
		}
		ent->s.pos.trType = ent->alt_fire ? TR_LINEAR_STOP : TR_NONLINEAR_STOP;
		return;
	}
	ent->s.pos.trType = TR_LINEAR_STOP;
}

/*
===============
Reached_Train
===============
*/
static void Reached_Train(gentity_t* ent)
{
	float speed = 0.0f;
	vec3_t move = { 0 };

	// copy the apropriate values
	gentity_t* next = ent->nextTrain;
	if (!next || !next->nextTrain)
	{
		return; // just stop
	}

	// fire all other targets (SP gives them the train as the one who did it)
	G_UseTargets(next, level.gametype == GT_SINGLE_PLAYER ? ent : NULL);

	// set the new trajectory
	ent->nextTrain = next->nextTrain;
	VectorCopy(next->s.origin, ent->pos1);
	VectorCopy(next->nextTrain->s.origin, ent->pos2);

	// if the path_corner has a speed, use that
	if (next->speed)
	{
		speed = next->speed;
	}
	else
	{
		// otherwise use the train's speed
		speed = ent->speed;
	}
	if (speed < 1)
	{
		speed = 1;
	}

	// calculate duration
	VectorSubtract(ent->pos2, ent->pos1, move);
	const float length = VectorLength(move);

	ent->s.pos.trDuration = length * 1000 / speed;

	// start it going
	SetMoverState(ent, MOVER_1TO2, level.time);

	G_PlayDoorSound(ent, BMS_END);

	if (level.gametype == GT_SINGLE_PLAYER)
	{
		// SP's path_corner flags. None of them was read here: the ore carts of artus_mine went round their track
		// without turning, and the TIE fighters of doom_detention flew sideways and waited in plain sight.
		if (next->spawnflags & (CORNER_TURN_TRAIN | CORNER_YAW_TRAIN))
		{
			vec3_t angs;

			vectoangles(move, angs);
			AnglesSubtract(angs, ent->r.currentAngles, angs);
			VectorCopy(ent->r.currentAngles, ent->s.apos.trBase);
			if (next->spawnflags & CORNER_TURN_TRAIN)
			{
				VectorScale(angs, 0.5f, ent->s.apos.trDelta);
			}
			else
			{
				ent->s.apos.trDelta[YAW] = angs[YAW] * 0.5f;
				if (next->spawnflags & CORNER_ROLL_TRAIN)
				{
					ent->s.apos.trDelta[ROLL] = angs[YAW] * -0.1f;
				}
			}
			ent->s.apos.trTime = level.time;
			ent->s.apos.trDuration = 2000;
			ent->s.apos.trType = ent->alt_fire ? TR_LINEAR_STOP : TR_NONLINEAR_STOP;
		}
		if (next->spawnflags & CORNER_INVISIBLE)
		{
			Train_Show(ent, qfalse); // until it moves again
		}
	}

	// if there is a "wait" value on the target, don't start moving yet
	if (next->wait)
	{
		ent->s.loopSound = 0;
		ent->s.loopIsSoundset = qfalse;
		ent->nextthink = level.time + next->wait * 1000;
		ent->think = Think_BeginMoving;
		ent->s.pos.trType = TR_STATIONARY;
	}
	else
	{
		if (level.gametype == GT_SINGLE_PLAYER && !(next->spawnflags & CORNER_INVISIBLE))
		{
			Train_Show(ent, qtrue); // not waiting to start, so it is seen right away (SP)
		}
		G_PlayDoorLoopSound(ent);
	}
}

/*
===============
TrainUse

Missions: SP's use of a train that has a name - it goes on to its next corner. MP used it like a door instead
(Use_BinaryMover): a train that waits for its start jumped to the middle of the map for a moment first, and one
that was on its way turned round.
===============
*/
static void TrainUse(gentity_t* ent, gentity_t* other, gentity_t* activator)
{
	Reached_Train(ent);
}

/*
===============
func_train_die

Missions: SP's TIE fighter of doom_detention is shot down - it fires its target3, blows up and is gone
===============
*/
static void func_train_die(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod)
{
	vec3_t up = { -90.0f, 0.0f, 0.0f };

	if (self->target3 && self->target3[0])
	{
		G_UseTargets2(self, self, self->target3);
	}

	G_PlayEffectID(G_EffectIndex("explosions/fighter_explosion2"), self->r.currentOrigin, up);

	// (SP frees it on the spot; here G_Damage still has it in its hands, so it goes with the next frame)
	self->takedamage = qfalse;
	self->r.contents = 0;
	self->s.pos.trType = TR_STATIONARY;
	self->s.apos.trType = TR_STATIONARY;
	Train_Show(self, qfalse);
	trap->LinkEntity((sharedEntity_t*)self);
	self->think = G_FreeEntity;
	self->nextthink = level.time + FRAMETIME;
}

/*
===============
Think_SetupTrainTargets

Link all the corners together
===============
*/
static void Think_SetupTrainTargets(gentity_t* ent)
{
	gentity_t* next = NULL;

	ent->nextTrain = G_Find(NULL, FOFS(targetname), ent->target);
	if (!ent->nextTrain)
	{
		Com_Printf("func_train at %s with an unfound target\n",
			vtos(ent->r.absmin));
		//Free me?`
		return;
	}

	//FIXME: this can go into an infinite loop if last path_corner doesn't link to first
	//path_corner, like so:
	// t1---->t2---->t3
	//         ^      |
	//          \_____|
	const gentity_t* start = NULL;
	for (gentity_t* path = ent->nextTrain; path != start; path = next)
	{
		if (!start)
		{
			start = path;
		}

		if (!path->target)
		{
			//			trap->Printf( "Train corner at %s without a target\n",
			//				vtos(path->s.origin) );
			//end of path
			break;
		}

		// find a path_corner among the targets
		// there may also be other targets that get fired when the corner
		// is reached
		next = NULL;
		do
		{
			next = G_Find(next, FOFS(targetname), path->target);
			if (!next)
			{
				//				trap->Printf( "Train corner at %s without a target path_corner\n",
				//					vtos(path->s.origin) );
				//end of path
				break;
			}
		} while (strcmp(next->classname, "path_corner") != 0);

		if (next)
		{
			path->nextTrain = next;
		}
		else
		{
			break;
		}
	}

	if (!ent->targetname || ent->spawnflags & 1 /*start on*/)
	{
		// start the train moving from the first corner
		Reached_Train(ent);
	}
	else
	{
		G_SetOrigin(ent, ent->s.origin);
	}
}

/*QUAKED path_corner (.5 .3 0) (-8 -8 -8) (8 8 8) TURN_TRAIN INVISIBLE YAW_TRAIN ROLL_TRAIN
(the flags are SP's and are read on a Mission only - Reached_Train)
TURN_TRAIN	func_train moving on this path will turn to face the next path_corner within 2 seconds
INVISIBLE - train will become invisible ( but still solid ) when it reaches this path_corner.
		It will become visible again at the next path_corner that does not have this option checked
Train path corners.
Target: next path corner and other targets to fire
"speed" speed to move to the next corner
"wait" seconds to wait before behining move to next corner
*/
void SP_path_corner(gentity_t* self)
{
	if (!self->targetname)
	{
		trap->Print("path_corner with no targetname at %s\n", vtos(self->s.origin));
		G_FreeEntity(self);
	}
	// path corners don't need to be linked in
}

/*QUAKED func_train (0 .5 .8) ? START_ON TOGGLE BLOCK_STOPS ? ? CRUSH_THROUGH PLAYER_USE INACTIVE
A train is a mover that moves between path_corner target points.
Trains MUST HAVE AN ORIGIN BRUSH.
The train spawns at the first target it is pointing at.
CRUSH_THROUGH spawnflag combined with a dmg value will make the train pass through
entities and damage them on contact as well.
"model2"	.md3 model to also draw
"speed"		default 100
"dmg"		default	2
"target"	next path corner
"color"		constantLight color
"light"		constantLight radius
*/
void SP_func_train(gentity_t* self)
{
	VectorClear(self->s.angles);

	if (self->spawnflags & TRAIN_BLOCK_STOPS)
	{
		self->damage = 0;
	}
	else
	{
		if (!self->damage)
		{
			self->damage = 2;
		}
	}

	if (!self->speed)
	{
		self->speed = 100;
	}

	if (!self->target)
	{
		trap->Print("func_train without a target at %s\n", vtos(self->r.absmin));
		G_FreeEntity(self);
		return;
	}

	trap->SetBrushModel((sharedEntity_t*)self, self->model);
	InitMover(self);

	if (level.gametype == GT_SINGLE_PLAYER)
	{
		// An SP map's train, as SP's SP_func_train makes it
		if (self->spawnflags & TRAIN_TIE)
		{
			// SP's "TIE hack" for the shooting gallery of doom_detention: a TIE fighter that can be shot down
			self->s.model_index2 = G_model_index("models/map_objects/ships/tie_fighter.md3");
			G_EffectIndex("explosions/fighter_explosion2");

			self->r.contents = CONTENTS_SHOTCLIP;
			self->takedamage = qtrue;
			self->genericValue4 = 1; // a mover with health of its own (G_Damage)
			VectorSet(self->r.maxs, 112, 112, 112);
			VectorSet(self->r.mins, -112, -112, -112);
			self->die = func_train_die;
			trap->LinkEntity((sharedEntity_t*)self);
		}

		if (self->targetname)
		{
			self->use = TrainUse;
		}

		if (self->s.modelGhoul2 && self->spawnflags & TRAIN_LOOP)
		{
			// SP's LOOP: the ghoul2 model plays "startframe".."endframe" round and round (the glider of
			// yavin_swamp); the client starts it (CG_Mover). Here 32 is CRUSH_THROUGH, which the map does not mean -
			// SP takes the flag away as well.
			int start_frame = 0, end_frame = 0;

			self->spawnflags &= ~TRAIN_LOOP;
			G_SpawnInt("startframe", "0", &start_frame);
			G_SpawnInt("endframe", "0", &end_frame);
			self->s.torsoAnim = start_frame; // (as EF_G2ANIMATING has them: torsoAnim the first frame, legsAnim the last)
			self->s.legsAnim = end_frame;
		}
	}

	self->reached = Reached_Train;

	// start trains on the second frame, to make sure their targets have had
	// a chance to spawn
	self->nextthink = level.time + FRAMETIME;
	self->think = Think_SetupTrainTargets;
}

/*
===============================================================================

STATIC

===============================================================================
*/

void func_static_use(gentity_t* self, gentity_t* other, gentity_t* activator);
/*QUAKED func_static (0 .5 .8) ? F_PUSH F_PULL SWITCH_SHADER CRUSHER IMPACT x PLAYER_USE INACTIVE BROADCAST
F_PUSH		Will be used when you Force-Push it
F_PULL		Will be used when you Force-Pull it
SWITCH_SHADER	Toggle the shader anim frame between 1 and 2 when used
CRUSHER		Make it do damage when it's blocked
IMPACT		Make it do damage when it hits any entity
PLAYER_USE	Player can use it with the use button
INACTIVE	must be used by a target_activate before it can be used
BROADCAST   don't ever use this, it's evil

A bmodel that just sits there, doing nothing.  Can be used for conditional walls and models.
"model2"	.md3 model to also draw
"model2scale"	percent of normal scale (on all x y and z axii) to scale the model2 if there is one. 100 is normal scale, min is 1 (100 times smaller than normal), max is 1000 (ten times normal).
"color"		constantLight color
"light"		constantLight radius
"dmg"		how much damage to do when it crushes (use with CRUSHER spawnflag)
"linear" set to 1 and it will move linearly rather than with acceleration (default is 0)
*/
void SP_func_static(gentity_t* ent)
{
	int test = 0;
	trap->SetBrushModel((sharedEntity_t*)ent, ent->model);

	VectorCopy(ent->s.origin, ent->pos1);
	VectorCopy(ent->s.origin, ent->pos2);

	InitMover(ent);

	ent->use = func_static_use;
	ent->reached = 0;

	G_SetOrigin(ent, ent->s.origin);
	G_SetAngles(ent, ent->s.angles);

	if (ent->spawnflags & 2048)
	{
		// yes this is very very evil, but for now (pre-alpha) it's a solution
		ent->r.svFlags |= SVF_BROADCAST;
		// I need to rotate something that is huge and it's touching too many area portals...
	}

	if (ent->spawnflags & 4/*SWITCH_SHADER*/)
	{
		ent->s.eFlags |= EF_SHADER_ANIM; //use frame-controlled shader anim
		ent->s.frame = 0; //first stage of anim
	}

	if (ent->spawnflags & 1 || ent->spawnflags & 2)
	{
		//so we know it's push/pullable on the client
		ent->s.bolt1 = 1;
	}

	G_SpawnInt("model2scale", "0", &ent->s.iModelScale);
	if (ent->s.iModelScale < 0)
	{
		ent->s.iModelScale = 0;
	}
	else if (ent->s.iModelScale > 1023)
	{
		ent->s.iModelScale = 1023;
	}

	G_SpawnInt("hyperspace", "0", &test);
	if (test)
	{
		ent->r.svFlags |= SVF_BROADCAST;
		// I need to rotate something that is huge and it's touching too many area portals...
		ent->s.eFlags2 |= EF2_HYPERSPACE;
	}

	trap->LinkEntity((sharedEntity_t*)ent);

	if (level.mBSPInstanceDepth)
	{
		// this means that this guy will never be updated, moved, changed, etc.
		ent->s.eFlags = EF_PERMANENT;
	}
}

void func_static_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	G_ActivateBehavior(self, BSET_USE);

	if (self->spawnflags & 4/*SWITCH_SHADER*/)
	{
		self->s.frame = self->s.frame ? 0 : 1; //toggle frame
	}
	G_UseTargets(self, activator);
}

/*
===============================================================================

ROTATING

===============================================================================
*/

static void func_rotating_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	if (self->s.apos.trType == TR_LINEAR)
	{
		self->s.apos.trType = TR_STATIONARY;
		// stop the sound if it stops moving
		self->s.loopSound = 0;
		self->s.loopIsSoundset = qfalse;
		// play stop sound too?
		if (self->soundSet && self->soundSet[0])
		{
			self->s.soundSetIndex = G_SoundSetIndex(self->soundSet);
			G_AddEvent(self, EV_BMODEL_SOUND, BMS_END);
		}
	}
	else
	{
		if (self->soundSet && self->soundSet[0])
		{
			self->s.soundSetIndex = G_SoundSetIndex(self->soundSet);
			G_AddEvent(self, EV_BMODEL_SOUND, BMS_START);
			self->s.loopSound = BMS_MID;
			self->s.loopIsSoundset = qtrue;
		}
		self->s.apos.trType = TR_LINEAR;
	}
}

/*QUAKED func_rotating (0 .5 .8) ? START_ON RADAR X_AXIS Y_AXIS IMPACT x PLAYER_USE INACTIVE
RADAR - shows up on Radar in Siege mode (good for asteroids when you're in a ship)
IMPACT - Kills anything on impact when rotating (10000 points of damage, unless specified otherwise)

You need to have an origin brush as part of this entity.  The center of that brush will be
the point around which it is rotated. It will rotate around the Z axis by default.  You can
check either the X_AXIS or Y_AXIS box to change that.

"model2"		.md3 model to also draw
"model2scale"	percent of normal scale (on all x y and z axii) to scale the model2 if there is one. 100 is normal scale, min is 1 (100 times smaller than normal), max is 1000 (ten times normal).
"speed"			determines how fast it moves; default value is 100.
"dmg"			damage to inflict when blocked (2 default)
"color"			constantLight color
"light"			constantLight radius
"spinangles"	instead of using "speed", you can set use this to set rotation on all 3 axes (pitch yaw and roll)

==================================================
"health"	default is 0

If health is set, the following key/values are available:

"numchunks" Multiplies the number of chunks spawned.  Chunk code tries to pick a good volume of chunks, but you can alter this to scale the number of spawned chunks. (default 1)  (.5) is half as many chunks, (2) is twice as many chunks
"chunksize"	scales up/down the chunk size by this number (default is 1)

"showhealth" if non-0, will display the health bar on the hud when the crosshair is over this ent (in siege)
"teamowner" in siege this will specify which team this thing is "owned" by. To that team the crosshair will
highlight green, to the other team it will highlight red.

Damage: default is none
"splashDamage" - damage to do
"splashRadius" - radius for above damage

"team" - If set, only this team can trip this trigger
	0 - any
	1 - red
	2 - blue

Don't know if these work:
"color"		constantLight color
"light"		constantLight radius

"material" - default is "0 - MAT_METAL" - choose from this list:
0 = MAT_METAL		(basic blue-grey scorched-DEFAULT)
1 = MAT_GLASS
2 = MAT_ELECTRICAL	(sparks only)
3 = MAT_ELEC_METAL	(METAL2 chunks and sparks)
4 =	MAT_DRK_STONE	(brown stone chunks)
5 =	MAT_LT_STONE	(tan stone chunks)
6 =	MAT_GLASS_METAL (glass and METAL2 chunks)
7 = MAT_METAL2		(electronic type of metal)
8 = MAT_NONE		(no chunks)
9 = MAT_GREY_STONE	(grey colored stone)
10 = MAT_METAL3		(METAL and METAL2 chunk combo)
11 = MAT_CRATE1		(yellow multi-colored crate chunks)
12 = MAT_GRATE1		(grate chunks--looks horrible right now)
13 = MAT_ROPE		(for yavin_trial, no chunks, just wispy bits )
14 = MAT_CRATE2		(red multi-colored crate chunks)
15 = MAT_WHITE_METAL (white angular chunks for Stu, NS_hideout )
16 = MAT_SNOWY_ROCK	 (mix of gray and brown rocks)

Applicable only during Siege gametype:
teamnodmg - if 1, team 1 can't damage this. If 2, team 2 can't damage this.

*/
void SP_func_breakable(gentity_t* self);

// SP's TOUCH_KILL (func_rotating_touch): who touches it while it turns is dead
static void func_rotating_touch(gentity_t* self, gentity_t* other, trace_t* trace)
{
	if (!other->client || other->health <= 0)
	{
		return;
	}
	if (self->s.apos.trType != TR_STATIONARY)
	{
		G_Sound(other, CHAN_AUTO, G_SoundIndex("sound/effects/energy_crackle.wav"));
		G_Damage(other, self, self, NULL, NULL, 10000, DAMAGE_NO_KNOCKBACK, MOD_DISRUPTOR_SNIPER);
	}
}

void SP_func_rotating(gentity_t* ent)
{
	vec3_t spinangles = { 0 };
	if (ent->health)
	{
		const int sav_spawnflags = ent->spawnflags;
		ent->spawnflags = 0;
		SP_func_breakable(ent);
		ent->spawnflags = sav_spawnflags;
	}
	else
	{
		trap->SetBrushModel((sharedEntity_t*)ent, ent->model);
		InitMover(ent);

		VectorCopy(ent->s.origin, ent->s.pos.trBase);
		VectorCopy(ent->s.pos.trBase, ent->r.currentOrigin);
		VectorCopy(ent->s.apos.trBase, ent->r.currentAngles);

		trap->LinkEntity((sharedEntity_t*)ent);
	}

	G_SpawnInt("model2scale", "0", &ent->s.iModelScale);
	if (ent->s.iModelScale < 0)
	{
		ent->s.iModelScale = 0;
	}
	else if (ent->s.iModelScale > 1023)
	{
		ent->s.iModelScale = 1023;
	}

	if (G_SpawnVector("spinangles", "0 0 0", spinangles))
	{
		ent->speed = VectorLength(spinangles);
		// set the axis of rotation
		VectorCopy(spinangles, ent->s.apos.trDelta);
	}
	else
	{
		if (!ent->speed)
		{
			ent->speed = 100;
		}
		// set the axis of rotation
		if (ent->spawnflags & 4)
		{
			ent->s.apos.trDelta[2] = ent->speed;
		}
		else if (ent->spawnflags & 8)
		{
			ent->s.apos.trDelta[0] = ent->speed;
		}
		else
		{
			ent->s.apos.trDelta[1] = ent->speed;
		}
	}
	// MP: it turns from the start unless something targets it. An SP map (Missions) says it with START_ON, as SP's
	// SP_func_rotating - the fans of t3_hevil are named and START_ON: they stood still here, and the script that
	// switches them off started them.
	if (level.gametype == GT_SINGLE_PLAYER
		? !(ent->spawnflags & 1) && (VectorCompare(spinangles, vec3_origin) || ent->targetname)
		: ent->targetname != NULL)
	{
		//we're used as a target of another entity, don't move until we're triggered
		ent->s.apos.trType = TR_STATIONARY;
		// stop the sound if it stops moving
		ent->s.loopSound = 0;
		ent->s.loopIsSoundset = qfalse;
	}
	else
	{
		if (ent->soundSet && ent->soundSet[0])
		{
			ent->s.soundSetIndex = G_SoundSetIndex(ent->soundSet);
			ent->s.loopSound = BMS_MID;
			ent->s.loopIsSoundset = qtrue;
		}
		ent->s.apos.trType = TR_LINEAR;
	}

	if (!ent->damage)
	{
		if (ent->spawnflags & 16) //IMPACT
		{
			ent->damage = 10000;
		}
		else
		{
			ent->damage = 2;
		}
	}
	if (ent->spawnflags & 2 && level.gametype == GT_SINGLE_PLAYER)
	{
		// spawnflag 2 on an SP map is TOUCH_KILL (cairn_reactor, t3_hevil), not RADAR
		ent->touch = func_rotating_touch;
		G_SoundIndex("sound/effects/energy_crackle.wav");
	}
	else if (ent->spawnflags & 2) //RADAR
	{
		//show up on Radar at close range and play impact sound when close...?  Range based on my size
		ent->s.speed = Distance(ent->r.absmin, ent->r.absmax) * 0.5f;
		ent->s.eFlags |= EF_RADAROBJECT;
	}
	//make func_rotating toggle when used.
	ent->use = func_rotating_use;
}

/*
===============================================================================

BOBBING

===============================================================================
*/

/*QUAKED func_bobbing (0 .5 .8) ? X_AXIS Y_AXIS x x x x PLAYER_USE INACTIVE
Normally bobs on the Z axis
"model2"	.md3 model to also draw
"height"	amplitude of bob (32 default)
"speed"		seconds to complete a bob cycle (4 default)
"phase"		the 0.0 to 1.0 offset in the cycle to start at
"dmg"		damage to inflict when blocked (2 default)
"color"		constantLight color
"light"		constantLight radius
*/
void SP_func_bobbing(gentity_t* ent)
{
	float height = 0.0f;
	float phase = 0.0f;

	G_SpawnFloat("speed", "4", &ent->speed);
	G_SpawnFloat("height", "32", &height);
	G_SpawnInt("dmg", "2", &ent->damage);
	G_SpawnFloat("phase", "0", &phase);

	trap->SetBrushModel((sharedEntity_t*)ent, ent->model);
	InitMover(ent);

	VectorCopy(ent->s.origin, ent->s.pos.trBase);
	VectorCopy(ent->s.origin, ent->r.currentOrigin);

	ent->s.pos.trDuration = ent->speed * 1000;
	ent->s.pos.trTime = ent->s.pos.trDuration * phase;
	ent->s.pos.trType = TR_SINE;

	// set the axis of bobbing
	if (ent->spawnflags & 1)
	{
		ent->s.pos.trDelta[0] = height;
	}
	else if (ent->spawnflags & 2)
	{
		ent->s.pos.trDelta[1] = height;
	}
	else
	{
		ent->s.pos.trDelta[2] = height;
	}
}

/*
===============================================================================

PENDULUM

===============================================================================
*/

/*QUAKED func_pendulum (0 .5 .8) ? x x x x x x PLAYER_USE INACTIVE
You need to have an origin brush as part of this entity.
Pendulums always swing north / south on unrotated models.  Add an angles field to the model to allow rotation in other directions.
Pendulum frequency is a physical constant based on the length of the beam and gravity.
"model2"	.md3 model to also draw
"speed"		the number of degrees each way the pendulum swings, (30 default)
"phase"		the 0.0 to 1.0 offset in the cycle to start at
"dmg"		damage to inflict when blocked (2 default)
"color"		constantLight color
"light"		constantLight radius
*/
void SP_func_pendulum(gentity_t* ent)
{
	float phase = 0.0f;
	float speed = 0.0f;

	G_SpawnFloat("speed", "30", &speed);
	G_SpawnInt("dmg", "2", &ent->damage);
	G_SpawnFloat("phase", "0", &phase);

	trap->SetBrushModel((sharedEntity_t*)ent, ent->model);

	// find pendulum length
	float length = fabs(ent->r.mins[2]);
	if (length < 8)
	{
		length = 8;
	}

	const float freq = 1 / (M_PI * 2) * sqrt(g_gravity.value / (3 * length));

	ent->s.pos.trDuration = 1000 / freq;

	InitMover(ent);

	VectorCopy(ent->s.origin, ent->s.pos.trBase);
	VectorCopy(ent->s.origin, ent->r.currentOrigin);

	VectorCopy(ent->s.angles, ent->s.apos.trBase);

	ent->s.apos.trDuration = 1000 / freq;
	ent->s.apos.trTime = ent->s.apos.trDuration * phase;
	ent->s.apos.trType = TR_SINE;
	ent->s.apos.trDelta[2] = speed;
}

/*
===============================================================================

BREAKABLE BRUSH

===============================================================================
*/
//---------------------------------------------------
void CacheChunkEffects(const material_t material)
{
	switch (material)
	{
	case MAT_GLASS:
		G_EffectIndex("chunks/glassbreak");
		break;
	case MAT_GLASS_METAL:
		G_EffectIndex("chunks/glassbreak");
		G_EffectIndex("chunks/metalexplode");
		break;
	case MAT_ELECTRICAL:
	case MAT_ELEC_METAL:
		G_EffectIndex("chunks/sparkexplode");
		break;
	case MAT_METAL:
	case MAT_METAL2:
	case MAT_METAL3:
	case MAT_CRATE1:
	case MAT_CRATE2:
		G_EffectIndex("chunks/metalexplode");
		break;
	case MAT_GRATE1:
		G_EffectIndex("chunks/grateexplode");
		break;
	case MAT_DRK_STONE:
	case MAT_LT_STONE:
	case MAT_GREY_STONE:
	case MAT_WHITE_METAL: // what is this crap really supposed to be??
	case MAT_SNOWY_ROCK:
		G_EffectIndex("chunks/rockbreaklg");
		G_EffectIndex("chunks/rockbreakmed");
		break;
	case MAT_ROPE:
		G_EffectIndex("chunks/ropebreak");
		break;
	default:
		break;
	}
}

void G_MiscModelExplosion(vec3_t mins, vec3_t maxs, const int size, const material_t chunkType)
{
	vec3_t mid = { 0 };

	VectorAdd(mins, maxs, mid);
	VectorScale(mid, 0.5f, mid);

	gentity_t* te = G_TempEntity(mid, EV_MISC_MODEL_EXP);

	VectorCopy(maxs, te->s.origin2);
	VectorCopy(mins, te->s.angles2);
	te->s.time = size;
	te->s.eventParm = chunkType;
}

void G_Chunks(const int owner, vec3_t origin, const vec3_t normal, const vec3_t mins, const vec3_t maxs,
	const float speed, const int numChunks, const material_t chunkType, const int customChunk,
	const float baseScale)
{
	gentity_t* te = G_TempEntity(origin, EV_DEBRIS);

	//Now it's time to cram everything horribly into the entitystate of an event entity.
	te->s.owner = owner;
	VectorCopy(origin, te->s.origin);
	VectorCopy(normal, te->s.angles);
	VectorCopy(maxs, te->s.origin2);
	VectorCopy(mins, te->s.angles2);
	te->s.speed = speed;
	te->s.eventParm = numChunks;
	te->s.trickedentindex = chunkType;
	te->s.modelIndex = customChunk;
	te->s.apos.trBase[0] = baseScale;
}

//--------------------------------------
static void funcBBrushDieGo(gentity_t* ent)
{
	vec3_t org = { 0 }, dir = { 0 }, up = { 0 };
	gentity_t* attacker = ent->enemy;
	int size = 0;
	const material_t chunkType = ent->material;

	// if a missile is stuck to us, blow it up so we don't look dumb
	for (int i = 0; i < MAX_GENTITIES; i++)
	{
		if (g_entities[i].s.groundEntityNum == ent->s.number && g_entities[i].s.eFlags & EF_MISSILE_STICK)
		{
			G_Damage(&g_entities[i], ent, ent, NULL, NULL, 99999, 0, MOD_CRUSH); //?? MOD?
		}
	}

	//So chunks don't get stuck inside me
	ent->s.solid = 0;
	ent->r.contents = 0;
	ent->clipmask = 0;
	trap->LinkEntity((sharedEntity_t*)ent);

	VectorSet(up, 0, 0, 1);

	if (ent->target && attacker != NULL)
	{
		G_UseTargets(ent, attacker);
	}

	VectorSubtract(ent->r.absmax, ent->r.absmin, org); // size

	int numChunks = Q_flrand(0.0f, 1.0f) * 6 + 18;

	// This formula really has no logical basis other than the fact that it seemed to be the closest to yielding the results that I wanted.
	// Volume is length * width * height...then break that volume down based on how many chunks we have
	float scale = sqrt(sqrt(org[0] * org[1] * org[2])) * 1.75f;

	if (scale > 48)
	{
		size = 2;
	}
	else if (scale > 24)
	{
		size = 1;
	}

	scale = scale / numChunks;

	if (ent->radius > 0.0f)
	{
		// designer wants to scale number of chunks, helpful because the above scale code is far from perfect
		//	I do this after the scale calculation because it seems that the chunk size generally seems to be very close, it's just the number of chunks is a bit weak
		numChunks *= ent->radius;
	}

	VectorMA(ent->r.absmin, 0.5, org, org);
	VectorAdd(ent->r.absmin, ent->r.absmax, org);
	VectorScale(org, 0.5f, org);

	if (attacker != NULL && attacker->client)
	{
		VectorSubtract(org, attacker->r.currentOrigin, dir);
		VectorNormalize(dir);
	}
	else
	{
		VectorCopy(up, dir);
	}

	if (!(ent->spawnflags & 2048)) // NO_EXPLOSION
	{
		// we are allowed to explode
		G_MiscModelExplosion(ent->r.absmin, ent->r.absmax, size, chunkType);
	}

	if (ent->genericValue15)
	{
		//a custom effect to play
		vec3_t ang = { 0 };
		VectorSet(ang, 0.0f, 1.0f, 0.0f);
		G_PlayEffectID(ent->genericValue15, org, ang);
	}

	if (ent->classname && !Q_stricmp(ent->classname, "func_rotating"))
	{
		// a breakable turning in space (the asteroids of mp/siege_destroyer2) goes with a big bang, heard far off: its
		// effect's own sound carries no farther than any other, and they are thousands of units away. Each player
		// hears it on the way to it, nearer him the farther it is (fainter, but from where it is), out to about 25000.
		const int sound = G_SoundIndex(va("sound/weapons/explosions/explosion_huge%d.mp3", Q_irand(1, 4)));
		for (int i = 0; i < level.maxclients; i++)
		{
			const gentity_t* pl = &g_entities[i];
			if (!pl->inuse || !pl->client || pl->client->pers.connected != CON_CONNECTED || pl->r.svFlags & SVF_BOT)
			{
				continue;
			}
			vec3_t to_it = { 0 }, spot = { 0 };
			VectorSubtract(org, pl->client->ps.origin, to_it);
			const float dist = VectorNormalize(to_it);
			if (dist < 25000.0f)
			{
				VectorMA(pl->client->ps.origin, Q_min(dist, 200.0f + dist * 0.04f), to_it, spot);
				gentity_t* te = G_TempEntity(spot, EV_GENERAL_SOUND);
				te->s.eventParm = sound;
				te->r.svFlags |= SVF_SINGLECLIENT;
				te->r.singleClient = i;
			}
		}
	}
	if (ent->splashDamage > 0 && ent->splashRadius > 0)
	{
		//explode
		AddSightEvent(attacker, org, 256, AEL_DISCOVERED, 100);
		AddSoundEvent(attacker, org, 128, AEL_DISCOVERED, qfalse, qtrue);
		g_radius_damage(org, ent, ent->splashDamage, ent->splashRadius, ent, NULL, MOD_UNKNOWN);

		gentity_t* te = G_TempEntity(org, EV_GENERAL_SOUND);
		te->s.eventParm = G_SoundIndex("sound/weapons/explosions/cargoexplode.wav");
	}
	else
	{
		//just break
		AddSightEvent(attacker, org, 128, AEL_DISCOVERED, 100);
		AddSoundEvent(attacker, org, 64, AEL_SUSPICIOUS, qfalse, qtrue); //FIXME: am I on ground or not?
	}

	//FIXME: base numChunks off size?
	G_Chunks(ent->s.number, org, dir, ent->r.absmin, ent->r.absmax, 300, numChunks, chunkType, 0,
		scale * ent->mass);

	trap->AdjustAreaPortalState((sharedEntity_t*)ent, qtrue);
	ent->think = G_FreeEntity;
	ent->nextthink = level.time + 50;
}

static void funcBBrushDie(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod)
{
	self->takedamage = qfalse; //stop chain reaction runaway loops

	self->enemy = attacker;

	if (self->delay)
	{
		self->think = funcBBrushDieGo;
		self->nextthink = level.time + floor(self->delay * 1000.0f);
		return;
	}

	funcBBrushDieGo(self);
}

// Missions (g_missionstate.c, a checkpoint's state): a breakable brush that was hit and breaks after its "delay"
qboolean G_MissionBBrushDying(const gentity_t* ent)
{
	return ent->think == funcBBrushDieGo && ent->nextthink > level.time ? qtrue : qfalse;
}

// ... it breaks that much later again, firing its targets as then (the one who broke it is not known any more)
void G_MissionBBrushResume(gentity_t* ent, const int ms)
{
	ent->takedamage = qfalse;
	ent->enemy = ent;
	ent->think = funcBBrushDieGo;
	ent->nextthink = level.time + (ms > FRAMETIME ? ms : FRAMETIME);
}

static void funcBBrushUse(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	G_ActivateBehavior(self, BSET_USE);
	if (self->spawnflags & 64)
	{
		//Using it doesn't break it, makes it use it's targets
		if (self->target && self->target[0])
		{
			G_UseTargets(self, activator);
		}
	}
	else
	{
		funcBBrushDie(self, other, activator, self->health, MOD_UNKNOWN);
	}
}

void funcBBrushPain(gentity_t* self, gentity_t* attacker, int damage)
{
	if (self->painDebounceTime > level.time)
	{
		return;
	}

	if (self->paintarget && self->paintarget[0])
	{
		if (!self->activator)
		{
			if (attacker && attacker->inuse && attacker->client)
			{
				G_UseTargets2(self, attacker, self->paintarget);
			}
		}
		else
		{
			G_UseTargets2(self, self->activator, self->paintarget);
		}
	}

	G_ActivateBehavior(self, BSET_PAIN);

	if (self->material == MAT_DRK_STONE
		|| self->material == MAT_LT_STONE
		|| self->material == MAT_GREY_STONE
		|| self->material == MAT_SNOWY_ROCK)
	{
		vec3_t org = { 0 }, dir = { 0 };
		VectorSubtract(self->r.absmax, self->r.absmin, org); // size
		// This formula really has no logical basis other than the fact that it seemed to be the closest to yielding the results that I wanted.
		// Volume is length * width * height...then break that volume down based on how many chunks we have
		const float scale = VectorLength(org) / 100.0f;
		VectorMA(self->r.absmin, 0.5, org, org);
		VectorAdd(self->r.absmin, self->r.absmax, org);
		VectorScale(org, 0.5f, org);
		if (attacker != NULL && attacker->client)
		{
			VectorSubtract(attacker->r.currentOrigin, org, dir);
			VectorNormalize(dir);
		}
		else
		{
			VectorSet(dir, 0, 0, 1);
		}
		int numChunks = Q_irand(1, 3);
		if (self->radius > 0.0f)
		{
			// designer wants to scale number of chunks, helpful because the above scale code is far from perfect
			//	I do this after the scale calculation because it seems that the chunk size generally seems to be very close, it's just the number of chunks is a bit weak
			numChunks = ceil(numChunks * self->radius);
		}
		G_Chunks(self->s.number, org, dir, self->r.absmin, self->r.absmax, 300, numChunks, self->material, 0,
			scale * self->mass);
	}

	if (self->wait == -1)
	{
		self->pain = 0;
		return;
	}

	self->painDebounceTime = level.time + self->wait;
}

static void InitBBrush(gentity_t* ent)
{
	float light = 0.0f;
	vec3_t color = { 0 };

	VectorCopy(ent->s.origin, ent->pos1);

	trap->SetBrushModel((sharedEntity_t*)ent, ent->model);

	ent->die = funcBBrushDie;

	ent->flags |= FL_BBRUSH;

	//This doesn't have to be an svFlag, can just be a flag.
	//And it might not be needed anyway.
	//ent->r.svFlags |= SVF_BBRUSH;

	// if the "model2" key is set, use a seperate model
	// for drawing, but clip against the brushes
	if (ent->model2 && ent->model2[0])
	{
		ent->s.model_index2 = G_model_index(ent->model2);
	}

	// if the "color" or "light" keys are set, setup constantLight
	const qboolean lightSet = G_SpawnFloat("light", "100", &light);
	const qboolean colorSet = G_SpawnVector("color", "1 1 1", color);
	if (lightSet || colorSet)
	{
		int r = color[0] * 255;
		if (r > 255)
		{
			r = 255;
		}
		int g = color[1] * 255;
		if (g > 255)
		{
			g = 255;
		}
		int b = color[2] * 255;
		if (b > 255)
		{
			b = 255;
		}
		int i = light / 4;
		if (i > 255)
		{
			i = 255;
		}
		ent->s.constantLight = r | g << 8 | b << 16 | i << 24;
	}

	if (ent->spawnflags & 128)
	{
		//Can be used by the player's BUTTON_USE
		ent->r.svFlags |= SVF_PLAYER_USABLE;
	}

	ent->s.eType = ET_MOVER;
	trap->LinkEntity((sharedEntity_t*)ent);

	ent->s.pos.trType = TR_STATIONARY;
	VectorCopy(ent->pos1, ent->s.pos.trBase);
}

static void funcBBrushTouch(gentity_t* ent, gentity_t* other, trace_t* trace)
{}

/*QUAKED func_breakable (0 .8 .5) ? INVINCIBLE IMPACT CRUSHER THIN SABERONLY HEAVY_WEAP USE_NOT_BREAK PLAYER_USE NO_EXPLOSION
INVINCIBLE - can only be broken by being used
IMPACT - does damage on impact
CRUSHER - won't reverse movement when hit an obstacle
THIN - can be broken by impact damage, like glass
SABERONLY - only takes damage from sabers
HEAVY_WEAP - only takes damage by a heavy weapon, like an emplaced gun or AT-ST gun.
USE_NOT_BREAK - Using it doesn't make it break, still can be destroyed by damage
PLAYER_USE - Player can use it with the use button
NO_EXPLOSION - Does not play an explosion effect, though will still create chunks if specified

When destroyed, fires it's trigger and chunks and plays sound "noise" or sound for type if no noise specified

"targetname" entities with matching target will fire it
"paintarget" target to fire when hit (but not destroyed)
"wait"		how long minimum to wait between firing paintarget each time hit
"delay"		When killed or used, how long (in seconds) to wait before blowing up (none by default)
"model2"	.md3 model to also draw
"target"	all entities with a matching targetname will be used when this is destoryed
"health"	default is 10
"numchunks" Multiplies the number of chunks spawned.  Chunk code tries to pick a good volume of chunks, but you can alter this to scale the number of spawned chunks. (default 1)  (.5) is half as many chunks, (2) is twice as many chunks
"chunksize"	scales up/down the chunk size by this number (default is 1)
"playfx"	path of effect to play on death

"showhealth" if non-0, will display the health bar on the hud when the crosshair is over this ent (in siege)
"teamowner" in siege this will specify which team this thing is "owned" by. To that team the crosshair will
highlight green, to the other team it will highlight red.

Damage: default is none
"splashDamage" - damage to do
"splashRadius" - radius for above damage

"team" - If set, only this team can trip this trigger
	0 - any
	1 - red
	2 - blue

Don't know if these work:
"color"		constantLight color
"light"		constantLight radius

"material" - default is "0 - MAT_METAL" - choose from this list:
0 = MAT_METAL		(basic blue-grey scorched-DEFAULT)
1 = MAT_GLASS
2 = MAT_ELECTRICAL	(sparks only)
3 = MAT_ELEC_METAL	(METAL2 chunks and sparks)
4 =	MAT_DRK_STONE	(brown stone chunks)
5 =	MAT_LT_STONE	(tan stone chunks)
6 =	MAT_GLASS_METAL (glass and METAL2 chunks)
7 = MAT_METAL2		(electronic type of metal)
8 = MAT_NONE		(no chunks)
9 = MAT_GREY_STONE	(grey colored stone)
10 = MAT_METAL3		(METAL and METAL2 chunk combo)
11 = MAT_CRATE1		(yellow multi-colored crate chunks)
12 = MAT_GRATE1		(grate chunks--looks horrible right now)
13 = MAT_ROPE		(for yavin_trial, no chunks, just wispy bits )
14 = MAT_CRATE2		(red multi-colored crate chunks)
15 = MAT_WHITE_METAL (white angular chunks for Stu, NS_hideout )
16 = MAT_SNOWY_ROCK	 (mix of gray and brown rocks)

Applicable only during Siege gametype:
teamnodmg - if 1, team 1 can't damage this. If 2, team 2 can't damage this.

*/
void SP_func_breakable(gentity_t* self)
{
	int t = 0;
	int forceVisible = 0;
	char* s = NULL;

	G_SpawnString("playfx", "", &s);

	if (s && s[0])
	{
		//should we play a special death effect?
		self->genericValue15 = G_EffectIndex(s);
	}
	else
	{
		self->genericValue15 = 0;
	}

	if (!(self->spawnflags & 1))
	{
		if (!self->health)
		{
			self->health = 10;
		}
	}

	G_SpawnInt("showhealth", "0", &t);

	if (t)
	{
		//a non-0 maxhealth value will mean we want to show the health on the hud
		self->maxHealth = self->health;
		G_ScaleNetHealth(self);
	}

	if (self->spawnflags & 16) // saber only
	{
		self->flags |= FL_DMG_BY_SABER_ONLY;
	}
	else if (self->spawnflags & 32) // heavy weap
	{
		self->flags |= FL_DMG_BY_HEAVY_WEAP_ONLY;
	}

	if (self->health)
	{
		self->takedamage = qtrue;
	}

	G_SoundIndex("sound/weapons/explosions/cargoexplode.wav"); //precaching
	G_SpawnFloat("radius", "1", &self->radius); // used to scale chunk code if desired by a designer
	G_SpawnInt("material", "0", (int*)&self->material);

	G_SpawnInt("splashDamage", "0", &self->splashDamage);
	G_SpawnInt("splashRadius", "0", &self->splashRadius);

	CacheChunkEffects(self->material);

	self->use = funcBBrushUse;

	//if ( self->paintarget )
	{
		self->pain = funcBBrushPain;
	}

	self->touch = funcBBrushTouch;

	if (self->team && self->team[0] && G_SiegeMissionRules() && // SJE (2026-10-16): also siege missions in Team FFA
		!self->teamnodmg)
	{
		self->teamnodmg = atoi(self->team);
	}
	self->team = NULL;
	if (!self->model)
	{
		trap->Error(ERR_DROP, "func_breakable with NULL model\n");
	}
	InitBBrush(self);

	if (G_SpawnString("noise", "*NOSOUND*", &s))
	{
		char buffer[MAX_QPATH] = { 0 };
		Q_strncpyz(buffer, s, sizeof buffer);
		COM_DefaultExtension(buffer, sizeof buffer, ".wav");
		self->noise_index = G_SoundIndex(buffer);
	}

	G_SpawnInt("forcevisible", "0", &forceVisible);
	if (forceVisible)
	{
		//can see these through walls with force sight, so must be broadcast
		if (VectorCompare(self->s.origin, vec3_origin))
		{
			//no origin brush
			self->r.svFlags |= SVF_BROADCAST;
		}
		self->s.eFlags |= EF_FORCE_VISIBLE;
	}

	int redCrosshair = 0;
	G_SpawnInt("redCrosshair", "0", &redCrosshair);
	if (redCrosshair)
	{
		//can see these through walls with force sight, so must be broadcast
		self->flags |= FL_RED_CROSSHAIR;
	}

	if (!self->radius)
	{
		//numchunks multiplier
		self->radius = 1.0f;
	}
	if (!self->mass)
	{
		//chunksize multiplier
		self->mass = 1.0f;
	}
	self->genericValue4 = 1; //so damage sys knows it's a bbrush
}

qboolean G_EntIsBreakable(const int entityNum)
{
	if (entityNum < 0 || entityNum >= ENTITYNUM_WORLD)
	{
		return qfalse;
	}

	const gentity_t* ent = &g_entities[entityNum];

	if (!ent->takedamage)
	{
		return qfalse;
	}
	if (ent->r.svFlags & SVF_GLASS_BRUSH)
	{
		return qtrue;
	}

	if (ent->r.svFlags & SVF_BBRUSH)
	{
		return qtrue;
	}
	if (!Q_stricmp("func_breakable", ent->classname))
	{
		return qtrue;
	}

	if (!Q_stricmp("misc_model_breakable", ent->classname))
	{
		return qtrue;
	}
	if (!Q_stricmp("misc_maglock", ent->classname))
	{
		return qtrue;
	}

	return qfalse;
}

/*
===============================================================================

GLASS

===============================================================================
*/
static void GlassDie(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod)
{
	vec3_t dif = { 0 };

	if (self->genericValue5)
	{
		//was already destroyed, do not retrigger it
		return;
	}

	self->genericValue5 = 1;

	dif[0] = (self->r.absmax[0] + self->r.absmin[0]) / 2;
	dif[1] = (self->r.absmax[1] + self->r.absmin[1]) / 2;
	dif[2] = (self->r.absmax[2] + self->r.absmin[2]) / 2;

	G_UseTargets(self, attacker);

	self->splashRadius = 40; // ?? some random number, maybe it's ok?

	gentity_t* te = G_TempEntity(dif, EV_GLASS_SHATTER);
	te->s.genericenemyindex = self->s.number;
	VectorCopy(self->pos1, te->s.origin);
	VectorCopy(self->pos2, te->s.angles);
	te->s.trickedentindex = self->splashRadius;
	te->s.pos.trTime = self->genericValue3;

	G_FreeEntity(self);
}

static void GlassDie_Old(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod)
{
	vec3_t dif = { 0 };

	dif[0] = (self->r.absmax[0] + self->r.absmin[0]) / 2;
	dif[1] = (self->r.absmax[1] + self->r.absmin[1]) / 2;
	dif[2] = (self->r.absmax[2] + self->r.absmin[2]) / 2;

	G_UseTargets(self, attacker);

	gentity_t* te = G_TempEntity(dif, EV_GLASS_SHATTER);
	te->s.genericenemyindex = self->s.number;
	VectorCopy(self->r.maxs, te->s.origin);
	VectorCopy(self->r.mins, te->s.angles);

	G_FreeEntity(self);
}

static void GlassPain(gentity_t* self, gentity_t* attacker, int damage)
{
	//trap->Print("Mr. Glass says: PLZ NO IT HURTS\n");
	//Make "cracking" sound?
}

static void GlassUse(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	vec3_t temp1 = { 0 }, temp2 = { 0 };

	//no direct object to blame for the break, so fill the values with whatever
	VectorAdd(self->r.mins, self->r.maxs, temp1);
	VectorScale(temp1, 0.5f, temp1);

	VectorAdd(other->r.mins, other->r.maxs, temp2);
	VectorScale(temp2, 0.5f, temp2);

	VectorSubtract(temp1, temp2, self->pos2);
	VectorCopy(temp1, self->pos1);

	VectorNormalize(self->pos2);
	VectorScale(self->pos2, 390, self->pos2);

	GlassDie(self, other, activator, 100, MOD_UNKNOWN);
}

/*QUAKED func_glass (0 .5 .8) ? x x x x x x PLAYER_USE INACTIVE
Breakable glass
"model2"	.md3 model to also draw
"color"		constantLight color
"light"		constantLight radius
"maxshards"	Max number of shards to spawn on glass break
*/
void SP_func_glass(gentity_t* ent)
{
	trap->SetBrushModel((sharedEntity_t*)ent, ent->model);
	InitMover(ent);

	ent->r.svFlags = SVF_GLASS_BRUSH | SVF_BBRUSH;

	VectorCopy(ent->s.origin, ent->s.pos.trBase);
	VectorCopy(ent->s.origin, ent->r.currentOrigin);
	if (!ent->health)
	{
		ent->health = 1;
	}

	G_SpawnInt("maxshards", "0", &ent->genericValue3);

	ent->genericValue1 = 0;

	ent->genericValue4 = 1;

	ent->moverState = MOVER_POS1;

	if (ent->spawnflags & 1)
	{
		ent->takedamage = qfalse;
	}
	else
	{
		ent->takedamage = qtrue;
	}

	ent->die = GlassDie;
	ent->use = GlassUse;
	ent->pain = GlassPain;
}

void func_usable_use(gentity_t* self, const gentity_t* other, gentity_t* activator);

extern gentity_t* G_TestEntityPosition(const gentity_t* ent);

static void func_wait_return_solid(gentity_t* self)
{
	//once a frame, see if it's clear.
	self->clipmask = CONTENTS_BODY;
	if (!(self->spawnflags & 16) || G_TestEntityPosition(self) == NULL)
	{
		trap->SetBrushModel((sharedEntity_t*)self, self->model);
		InitMover(self);
		VectorCopy(self->s.origin, self->s.pos.trBase);
		VectorCopy(self->s.origin, self->r.currentOrigin);
		self->r.svFlags &= ~SVF_NOCLIENT;
		self->s.eFlags &= ~EF_NODRAW;
		self->use = func_usable_use;
		self->clipmask = 0;
		if (self->target2 && self->target2[0])
		{
			G_UseTargets2(self, self->activator, self->target2);
		}
		if (self->s.eFlags & EF_ANIM_ONCE)
		{
			//Start our anim
			self->s.frame = 0;
		}
		if (!(self->spawnflags & 1))
		{
			//START_OFF doesn't effect area portals
			trap->AdjustAreaPortalState((sharedEntity_t*)self, qfalse);
		}
	}
	else
	{
		self->clipmask = 0;
		self->think = func_wait_return_solid;
		self->nextthink = level.time + FRAMETIME;
	}
}

static	void func_usable_think(gentity_t* self)
{
	if (self->spawnflags & 8)
	{
		self->r.svFlags |= SVF_PLAYER_USABLE; //Replace the usable flag
		self->use = func_usable_use;
		self->think = 0;
	}
}

qboolean G_EntIsRemovableUsable(const int entNum)
{
	const gentity_t* ent = &g_entities[entNum];
	if (ent->classname && !Q_stricmp("func_usable", ent->classname))
	{
		if (!(ent->s.eFlags & EF_SHADER_ANIM) && !(ent->spawnflags & 8) && ent->targetname)
		{
			//not just a shader-animator and not ALWAYS_ON, so it must be removable somehow
			return qtrue;
		}
	}
	return qfalse;
}

void func_usable_use(gentity_t* self, const gentity_t* other, gentity_t* activator)
{
	//Toggle on and off
	G_ActivateBehavior(self, BSET_USE);
	if (self->s.eFlags & EF_SHADER_ANIM)
	{
		//animate shader when used
		self->s.frame++; //inc frame
		if (self->s.frame > self->genericValue5)
		{
			//wrap around
			self->s.frame = 0;
		}
		if (self->target && self->target[0])
		{
			G_UseTargets(self, activator);
		}
	}
	else if (self->spawnflags & 8)
	{
		//ALWAYS_ON
		//Remove the ability to use the entity directly
		self->r.svFlags &= ~SVF_PLAYER_USABLE;
		//also remove ability to call any use func at all!
		self->use = 0;

		if (self->target && self->target[0])
		{
			G_UseTargets(self, activator);
		}

		if (self->wait)
		{
			self->think = func_usable_think;
			self->nextthink = level.time + self->wait * 1000;
		}
	}
	else if (!self->count)
	{
		//become solid again
		self->count = 1;
		func_wait_return_solid(self);
	}
	else
	{
		// As SP: going away opens the area portal, coming back (func_wait_return_solid) closes it again.
		// Only the closing was here, so the second use counted the portal below zero and the server
		// ended the game (cairn_bay: "r_light2" is used twice).
		//NOTE: MUST do this BEFORE clearing contents, or you may not open the area portal!!!
		if (!(self->spawnflags & 1))
		{
			//START_OFF doesn't effect area portals
			trap->AdjustAreaPortalState((sharedEntity_t*)self, qtrue);
		}
		self->s.solid = 0;
		self->r.contents = 0;
		self->clipmask = 0;
		self->r.svFlags |= SVF_NOCLIENT;
		self->s.eFlags |= EF_NODRAW;
		self->count = 0;

		if (self->target && self->target[0])
		{
			G_UseTargets(self, activator);
		}
		self->think = 0;
		self->nextthink = -1;
	}
}

void func_usable_pain(gentity_t* self, gentity_t* attacker, int damage)
{
	if (self->paintarget && self->paintarget[0])
	{
		// As SP: one with a "paintarget" fires that when it is hit and stays as it is (the practice targets of
		// t2_dpred: here a hit switched the target itself off and its script never ran)
		G_UseTargets2(self, self->activator ? self->activator : attacker, self->paintarget);
	}
	else
	{
		GlobalUse(self, attacker, attacker);
	}
}

static void func_usable_die(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod)
{
	self->takedamage = qfalse;
	GlobalUse(self, inflictor, attacker);
}

void station_pain(gentity_t* self, gentity_t* inflictor, int damagec)
{
	self->s.modelIndex = self->s.model_index2;
	trap->LinkEntity((sharedEntity_t*)self);
}

/*QUAKED func_usable (0 .5 .8) ? STARTOFF x x ALWAYS_ON x x PLAYER_USE INACTIVE
START_OFF - the wall will not be there
ALWAYS_ON - Doesn't toggle on and off when used, just runs usescript and fires target

A bmodel that just sits there, doing nothing.  Can be used for conditional walls and models.
"targetname" - When used, will toggle on and off
"target"	Will fire this target every time it is toggled OFF
"model2"	.md3 model to also draw
"color"		constantLight color
"light"		constantLight radius
"usescript" script to run when turned on
"deathscript"  script to run when turned off
"wait"		amount of time before the object is usable again (only valid with ALWAYS_ON flag)
"health"	if it has health, it will be used whenever shot at/killed - if you want it to only be used once this way, set health to 1
"endframe"	Will make it animate to next shader frame when used, not turn on/off... set this to number of frames in the shader, minus 1

Applicable only during Siege gametype:
teamuser - if 1, team 2 can't use this. If 2, team 1 can't use this.

*/

void SP_func_usable(gentity_t* self)
{
	trap->SetBrushModel((sharedEntity_t*)self, self->model);
	InitMover(self);
	VectorCopy(self->s.origin, self->s.pos.trBase);
	VectorCopy(self->s.origin, self->r.currentOrigin);
	VectorCopy(self->s.origin, self->pos1);

	G_SpawnInt("endframe", "0", &self->genericValue5);

	if (self->model2 && self->model2[0])
	{
		if (strstr(self->model2, ".glm"))
		{
			//for now, not supported in MP.
			self->s.model_index2 = 0;
		}
		else
		{
			self->s.model_index2 = G_model_index(self->model2);
		}
	}

	self->count = 1;
	if (self->spawnflags & 1)
	{
		self->s.solid = 0;
		self->r.contents = 0;
		self->clipmask = 0;
		self->r.svFlags |= SVF_NOCLIENT;
		self->s.eFlags |= EF_NODRAW;
		self->count = 0;
	}

	if (self->spawnflags & 2)
	{
		self->s.eFlags |= EF_ANIM_ALLFAST;
	}

	if (self->spawnflags & 4)
	{
		//FIXME: need to be able to do change to something when it's done?  Or not be usable until it's done?
		self->s.eFlags |= EF_ANIM_ONCE;
	}

	self->use = func_usable_use;

	if (self->health)
	{
		self->takedamage = qtrue;
		self->die = func_usable_die;
		self->pain = func_usable_pain;
		if (level.gametype == GT_SINGLE_PLAYER)
		{
			// An SP map's func_usable with "health" has that health, as in SP: a hit takes from it and goes to its
			// pain (its "paintarget", or a use), and at none it dies - used once more, then it is past hurting. Here a
			// mover has no health unless it says so (G_Damage): every hit was a plain use, for ever, and the pain
			// function was never reached.
			self->genericValue4 = 1;
		}
	}

	if (self->genericValue5 > 0)
	{
		self->s.frame = 0;
		self->s.eFlags |= EF_SHADER_ANIM;
		self->s.time = self->genericValue5 + 1;
	}

	trap->LinkEntity((sharedEntity_t*)self);

	int forceVisible = 0;
	G_SpawnInt("forcevisible", "0", &forceVisible);
	if (forceVisible)
	{
		//can see these through walls with force sight, so must be broadcast
		if (VectorCompare(self->s.origin, vec3_origin))
		{
			//no origin brush
			self->r.svFlags |= SVF_BROADCAST;
		}
		self->s.eFlags |= EF_FORCE_VISIBLE;
	}
}

/*
===============================================================================

WALL

===============================================================================
*/

//static -slc
static void use_wall(gentity_t* ent, gentity_t* other, gentity_t* activator)
{
	G_ActivateBehavior(ent, BSET_USE);

	// Not there so make it there
	if (!(ent->r.contents & CONTENTS_SOLID))
	{
		ent->r.svFlags &= ~SVF_NOCLIENT;
		ent->s.eFlags &= ~EF_NODRAW;
		ent->r.contents = CONTENTS_SOLID;
		if (!(ent->spawnflags & 1))
		{
			//START_OFF doesn't effect area portals
			trap->AdjustAreaPortalState((sharedEntity_t*)ent, qfalse);
		}
	}
	// Make it go away
	else
	{
		ent->r.contents = 0;
		ent->r.svFlags |= SVF_NOCLIENT;
		ent->s.eFlags |= EF_NODRAW;
		if (!(ent->spawnflags & 1))
		{
			//START_OFF doesn't effect area portals
			trap->AdjustAreaPortalState((sharedEntity_t*)ent, qtrue);
		}
	}
}

#define FUNC_WALL_OFF	1

/*QUAKED func_wall (0 .5 .8) ? START_OFF x x x x x PLAYER_USE INACTIVE
PLAYER_USE	Player can use it with the use button
INACTIVE	must be used by a target_activate before it can be used

A bmodel that just sits there, doing nothing.  Can be used for conditional walls and models.
"model2"	.md3 model to also draw
"color"		constantLight color
"light"		constantLight radius

START_OFF - the wall will not be there
*/
void SP_func_wall(gentity_t* ent)
{
	trap->SetBrushModel((sharedEntity_t*)ent, ent->model);

	VectorCopy(ent->s.origin, ent->pos1);
	VectorCopy(ent->s.origin, ent->pos2);

	InitMover(ent);
	VectorCopy(ent->s.origin, ent->s.pos.trBase);
	VectorCopy(ent->s.origin, ent->r.currentOrigin);

	// it must be START_OFF
	if (ent->spawnflags & FUNC_WALL_OFF)
	{
		ent->r.contents = 0;
		ent->r.svFlags |= SVF_NOCLIENT;
		ent->s.eFlags |= EF_NODRAW;
	}

	ent->use = use_wall;

	trap->LinkEntity((sharedEntity_t*)ent);
}