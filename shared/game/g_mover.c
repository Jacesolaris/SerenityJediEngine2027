/*
===========================================================================
Copyright (C) 1999 - 2005, Id Software, Inc.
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

#ifdef SP_GAME
#include "game/bg_public.h"
#include "cgame/cg_local.h"
#include "game/g_functions.h"
#endif
#include "game/g_local.h"

#ifdef SP_GAME
#include "icarus/IcarusInterface.h"
#include "game/g_things.h"

int BMS_START = 0;
int BMS_MID = 1;
int BMS_END = 2;

extern void G_SetEnemy(gentity_t* self, gentity_t* enemy);
void CalcTeamDoorCenter(const gentity_t* ent, vec3_t center);
void InitMover(gentity_t* ent);
#else
#include "game/g_things.h"
#endif

/*
===============================================================================

PUSHMOVE

===============================================================================
*/

void MatchTeam(gentity_t* team_leader, int mover_state, int time);

#ifdef SP_GAME
extern qboolean G_BoundsOverlap(const vec3_t mins1, const vec3_t maxs1, const vec3_t mins2, const vec3_t maxs2);

using pushed_t = struct
{
#else
typedef struct pushed_s
{
#endif
	gentity_t* ent;
	vec3_t origin;
	vec3_t angles;
	float deltayaw;
#ifdef SP_GAME
};
#else
} pushed_t;
#endif
pushed_t pushed[MAX_GENTITIES], * pushed_p;

#ifdef SP_GAME
/*
-------------------------
G_SetLoopSound
-------------------------
*/

void G_PlayDoorLoopSound(gentity_t* ent)
{
	if (VALIDSTRING(ent->soundSet) == false)
		return;

	const sfxHandle_t sfx = CAS_GetBModelSound(ent->soundSet, BMS_MID);

	if (sfx == -1)
	{
		ent->s.loopSound = 0;
		return;
	}

	ent->s.loopSound = sfx;
}

/*
-------------------------
G_PlayDoorSound
-------------------------
*/

void G_PlayDoorSound(gentity_t* ent, const int type)
{
	if (VALIDSTRING(ent->soundSet) == false)
		return;

	const sfxHandle_t sfx = CAS_GetBModelSound(ent->soundSet, type);

	if (sfx == -1)
		return;

	vec3_t doorcenter = {};
	CalcTeamDoorCenter(ent, doorcenter);
	if (ent->activator && ent->activator->client && ent->activator->client->playerTeam == TEAM_PLAYER)
	{
		AddSoundEvent(ent->activator, doorcenter, 128, AEL_MINOR, qfalse, qtrue);
	}

	G_AddEvent(ent, EV_BMODEL_SOUND, sfx);
}
#else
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
#endif

/*
============
G_TestEntityPosition

============
*/
gentity_t* G_TestEntityPosition(const gentity_t* ent)
{
#ifdef SP_GAME
	trace_t tr;
	int mask = 0;

	if (ent->client && ent->health <= 0 || !ent->clipmask)
	{
		//corpse or something with no clipmask
		mask = MASK_SOLID;
	}
	else
	{
		mask = ent->clipmask;
	}
	if (ent->client)
	{
		gi.trace(&tr, ent->client->ps.origin, ent->mins, ent->maxs, ent->client->ps.origin, ent->s.number, mask,
			static_cast<EG2_Collision>(0), 0);
	}
	else
	{
		if (ent->s.eFlags & EF_MISSILE_STICK)
			//Arggh, this is dumb...but when it used the bbox, it was pretty much always in solid when it is riding something..which is wrong..so I changed it to basically be a point contents check
		{
			gi.trace(&tr, ent->s.pos.trBase, vec3_origin, vec3_origin, ent->s.pos.trBase, ent->s.number, mask,
				static_cast<EG2_Collision>(0), 0);
#else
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
#endif
		}
		else
		{
			SHR_Trace(&tr, ent->s.pos.trBase, ent->SHR_mins, ent->SHR_maxs, ent->s.pos.trBase, ent->s.number, mask);
		}
#ifdef SP_GAME
	}
#endif

	if (tr.startsolid)
		return &g_entities[tr.entityNum];

	return NULL;
}

#ifdef SP_GAME
/*
==================
G_TryPushingEntity

Returns qfalse if the move is blocked
==================
*/
extern qboolean G_OkayToRemoveCorpse(gentity_t* self);
#else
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
#endif

/*
==================
G_TryPushingEntity

Returns qfalse if the move is blocked
==================
*/
static qboolean G_TryPushingEntity(gentity_t* check, gentity_t* pusher, vec3_t move, vec3_t amove)
{
#ifdef SP_GAME
	vec3_t forward = {};
	vec3_t right = {};
	vec3_t up = {};
	vec3_t org = {};
	vec3_t org2{};
	vec3_t move2 = {};

	// save off the old position
	if (pushed_p > &pushed[MAX_GENTITIES])
	{
		G_Error("pushed_p > &pushed[MAX_GENTITIES]");
#else
	matrix3_t forward = { 0 }, transpose = { 0 };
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
#endif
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

#ifdef SP_GAME
	// we need this for pushing things later
	VectorSubtract(vec3_origin, amove, org);
	AngleVectors(org, forward, right, up);

	// try moving the contacted entity
	VectorAdd(check->s.pos.trBase, move, check->s.pos.trBase);
	if (check->client)
	{
		// make sure the client's view rotates when on a rotating mover
		check->client->ps.delta_angles[YAW] += ANGLE2SHORT(amove[YAW]);
	}
#else
	// try moving the contacted entity
	// figure movement due to the pusher's amove
	G_CreateRotationMatrix(amove, transpose);
	G_TransposeMatrix(transpose, forward);
	if (check->client)
	{
		VectorSubtract(check->client->ps.origin, pusher->r.currentOrigin, org);
	}
	else
	{
#endif

	// figure movement due to the pusher's amove
	VectorSubtract(check->s.pos.trBase, pusher->SHR_currentOrigin, org);
#ifdef SP_GAME
	org2[0] = DotProduct(org, forward);
	org2[1] = -DotProduct(org, right);
	org2[2] = DotProduct(org, up);
	VectorSubtract(org2, org, move2);
#else
	}
	VectorCopy(org, org2);
	G_RotatePoint(org2, forward);
	VectorSubtract(org2, org, move2);
	// add movement
	VectorAdd(check->s.pos.trBase, move, check->s.pos.trBase);
#endif
	VectorAdd(check->s.pos.trBase, move2, check->s.pos.trBase);
	if (check->client)
	{
		VectorAdd(check->client->ps.origin, move, check->client->ps.origin);
		VectorAdd(check->client->ps.origin, move2, check->client->ps.origin);
#ifndef SP_GAME
		// make sure the client's view rotates when on a rotating mover
		check->client->ps.delta_angles[YAW] += ANGLE2SHORT(amove[YAW]);
#endif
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
			VectorCopy(check->client->ps.origin, check->SHR_currentOrigin);
		}
		else
		{
			VectorCopy(check->s.pos.trBase, check->SHR_currentOrigin);
		}
		SHR_LinkEntity(check);
		return qtrue;
	}

#ifndef SP_GAME
	if (check->takedamage && !check->client && check->s.weapon && check->r.ownerNum < MAX_CLIENTS &&
		check->health < 500)
	{
		if (check->health > 0)
		{
			G_Damage(check, pusher, pusher, vec3_origin, check->r.currentOrigin, 999, 0, MOD_UNKNOWN);
		}
	}
#endif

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
#ifdef SP_GAME
	if (pusher->damage)
	{
		//Do damage
		if (pusher->spawnflags & MOVER_CRUSHER //a crusher
			&& check->s.clientNum >= MAX_CLIENTS //not the player
			&& check->client //NPC
			&& check->health <= 0 //dead
			&& G_OkayToRemoveCorpse(check)) //okay to remove him
		{
			//crusher stuck on a non->player corpse that does not have a key and is not running a script
			G_FreeEntity(check);
		}
		else
		{
			G_Damage(check, pusher, pusher->activator, move, check->currentOrigin, pusher->damage, 0, MOD_CRUSH);
		}
	}

	return qfalse;
}
#else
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
#endif

/*
(2026-12-20, Jace) A lift that comes down on an NPC disintegrates him and goes on, as in MP (codemp/game/g_mover.c). He
blocked it: a lift made of a door went back up, waited, came down again and took its 2 damage off him each time, a
mover with no blocked function stood still for good. The lift never arrived and the level hung.
A lift is: a brush mover that comes straight down, with him standing under its underside and not riding it, and
- a func_door that travels clearly further than it is high (more than 1.25 times and 16 units; a door travels its
  own height less its lip), or
- any other mover with room to stand on (48 units each way).
So a door that closes on someone in its doorway opens again as ever. A vehicle with somebody in it blocks it as before.
An NPC that can not die (undying, god mode) is put aside instead (DH 2026-12-20: "ja"), as in MP: next to the lift, on
the nearest side that has nothing solid between him and it, room for him and ground to stand on. Only if there is no
such place does he block it. (The mover's own damage has hit him once by then, as ever: G_TryPushingEntity.)
*/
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

#ifdef SP_GAME
	for (int m = 0; m < 3 && !found; m++)
	{
		for (int side = 0; side < 4; side++)
		{
#else
	int m, side, l;

	for (m = 0; m < 3 && !found; m++)
	{
		for (side = 0; side < 4; side++)
		{
#endif
			vec3_t spot = { 0 };
			trace_t tr;

			VectorCopy(check->SHR_currentOrigin, spot);
			switch (side)
			{
			case 0: spot[0] = pusher->SHR_absmin[0] - check->SHR_maxs[0] - margins[m]; break;
			case 1: spot[0] = pusher->SHR_absmax[0] - check->SHR_mins[0] + margins[m]; break;
			case 2: spot[1] = pusher->SHR_absmin[1] - check->SHR_maxs[1] - margins[m]; break;
			default: spot[1] = pusher->SHR_absmax[1] - check->SHR_mins[1] + margins[m]; break;
			}
			// (a shaft's wall between him and the place: it would be in another room, or in none)
#ifdef SP_GAME
			gi.trace(&tr, check->currentOrigin, vec3_origin, vec3_origin, spot, check->s.number, MASK_SOLID,
				static_cast<EG2_Collision>(0), 0);
#else
			trap->Trace(&tr, check->r.currentOrigin, NULL, NULL, spot, check->s.number, MASK_SOLID, qfalse, 0, 0);
#endif
			if (tr.fraction < 1.0f || tr.startsolid || tr.allsolid)
			{
				continue;
			}
#ifdef SP_GAME
			for (int l = 0; l < 2; l++)
			{
				vec3_t top = { 0 }, bottom = { 0 };
#else
			for (l = 0; l < 2; l++)
			{
				vec3_t top = { 0 }, bottom = { 0 };
				float dist = 0.0f;
#endif

				VectorCopy(spot, top);
				top[2] += lifts[l];
				VectorCopy(spot, bottom);
				bottom[2] -= 64.0f;
				SHR_Trace(&tr, top, check->SHR_mins, check->SHR_maxs, bottom, check->s.number,
					check->clipmask ? check->clipmask : MASK_NPCSOLID);
				if (tr.startsolid || tr.allsolid || tr.fraction >= 1.0f)
				{
					continue; // (no room, or nothing to stand on)
				}
#ifdef SP_GAME
				const float dist = DistanceSquared(check->currentOrigin, tr.endpos);
#else
				dist = DistanceSquared(check->r.currentOrigin, tr.endpos);
#endif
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
	check->client->ps.eFlags ^= EF_TELEPORT_BIT; // (he is not drawn sliding there)
	SHR_LinkEntity(check);
	return qtrue;
}

static qboolean G_LiftDisintegratesNPC(gentity_t* pusher, gentity_t* check, const vec3_t move)
{
#ifdef SP_GAME
	if (move[2] >= 0.0f || move[0] || move[1] || !pusher->bmodel || !check->s.number || !check->client || !check->NPC
		|| check->health <= 0 || check->s.groundEntityNum == pusher->s.number
		|| check->currentOrigin[2] >= pusher->absmin[2])
	{
#else
	if (move[2] >= 0.0f || move[0] || move[1] || check->s.eType != ET_NPC || !check->client || !check->NPC
		|| check->health <= 0 || check->s.groundEntityNum == pusher->s.number
		|| check->r.currentOrigin[2] >= pusher->r.absmin[2])
	{
#endif
		return qfalse;
	}
	if (pusher->classname && !Q_stricmp(pusher->classname, "func_door"))
	{
		if (fabs(pusher->pos2[2] - pusher->pos1[2]) <= (pusher->SHR_maxs[2] - pusher->SHR_mins[2]) * 1.25f + 16.0f)
		{
			return qfalse; // a door
		}
	}
	else if (pusher->SHR_maxs[0] - pusher->SHR_mins[0] < 48.0f || pusher->SHR_maxs[1] - pusher->SHR_mins[1] < 48.0f)
	{
		return qfalse;
	}
	if (check->m_pVehicle && check->m_pVehicle->m_pPilot)
	{
		return qfalse;
	}
#ifdef SP_GAME
	if (check->flags & (FL_GODMODE | FL_UNDYING))
	{
#else
	if (check->flags & (FL_GODMODE | FL_UNDYING) || G_MissionCriticalNPC(check))
	{
#endif
		return G_LiftPutsAsideNPC(pusher, check);
	}

#ifndef SP_GAME
	g_disintegratingHit = check->s.number;
#endif

	G_Damage(check, pusher, pusher, NULL, NULL, 99999, DAMAGE_NO_PROTECTION | DAMAGE_NO_KNOCKBACK, MOD_CRUSH);
#ifdef SP_GAME
	if (check->health > 0)
	{
		return qfalse;
	}
	// gone as by a full sniper shot (player_die, MOD_SNIPER)
	check->flags |= FL_DISINTEGRATED;
	check->svFlags |= SVF_BROADCAST;
	gentity_t* tent = G_TempEntity(check->currentOrigin, EV_DISINTEGRATION);
	tent->s.eventParm = PW_DISRUPTION;
	tent->svFlags |= SVF_BROADCAST;
	tent->owner = check;
	if (check->playerModel >= 0)
	{
		gi.G2API_PauseBoneAnimIndex(&check->ghoul2[check->playerModel], check->rootBone, cg.time);
		gi.G2API_PauseBoneAnimIndex(&check->ghoul2[check->playerModel], check->motionBone, cg.time);
		gi.G2API_PauseBoneAnimIndex(&check->ghoul2[check->playerModel], check->lowerLumbarBone, cg.time);
	}
	check->contents = 0;
	check->maxs[2] = -8;
	check->NPC->timeOfDeath = level.time + 2000; // the cgame's disruptor effect length
	return qtrue;
}

extern qboolean G_JoltRagLies(const gentity_t* ent, vec3_t hips, vec3_t chest, vec3_t front);
#else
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
extern qboolean G_PlayerAtCamera(const gentity_t* ent); // g_camera.c

#endif

// Does he lie on this mover as a ragdoll of the physics (2026-12-22)? The physics has the lift too and takes him along. His
// box takes in all his parts and a little more: it reaches into the lift he lies on, so he was always in its way - a body
// vanished as the lift started, one with a key on it turned the lift back for good.
// Does he lie on this mover as a ragdoll of the physics (2026-12-22)? The physics has the lift too and takes him along. His
// box takes in all his parts and a little more: it reaches into the lift he lies on, so he was always in its way - the
// body vanished as the lift started.
static qboolean G_RagRidesMover(const gentity_t* check, const gentity_t* pusher, const vec3_t move)
{
#ifdef SP_GAME
	vec3_t hips = {}, chest = {}, front = {};
#else
	vec3_t hips, chest, front;
#endif
	return G_JoltRagLies(check, hips, chest, front) && hips[2] > pusher->SHR_absmax[2] - move[2] - 6.0f ? qtrue : qfalse;
}

/*
============
G_MoverPush

Objects need to be moved back on a failed push,
otherwise riders would continue to slide.
If qfalse is returned, *obstacle will be the blocking entity
============
*/
// Attempt to move a mover and push intersecting entities; returns qfalse if blocked and sets *obstacle
static qboolean G_MoverPush(gentity_t* pusher, vec3_t move, vec3_t amove, gentity_t** obstacle)
{
	int i = 0;
#ifdef SP_GAME
	vec3_t mins{}, maxs{};
	vec3_t pusher_mins = {}, pusher_maxs = {}, totalMins{}, totalMaxs{};
	// Use static buffer to avoid large stack usage
	static gentity_t* entity_list[MAX_GENTITIES];

	*obstacle = nullptr;

	if (pusher->bmodel == qfalse)
	{
		// misc_model_breakable: compute world-space bounds
		VectorAdd(pusher->currentOrigin, pusher->mins, pusher_mins);
		VectorAdd(pusher->currentOrigin, pusher->maxs, pusher_maxs);
	}

	// mins/maxs are the bounds at the destination
	// totalMins / totalMaxs are the bounds for the entire move
	if (pusher->currentAngles[0] != 0.0f || pusher->currentAngles[1] != 0.0f || pusher->currentAngles[2] != 0.0f ||
		amove[0] != 0.0f || amove[1] != 0.0f || amove[2] != 0.0f)
	{
#else
	vec3_t mins = { 0 }, maxs = { 0 };

	// FIX: move large array off the stack (removes C6262)
	static int entity_list[MAX_GENTITIES];

	vec3_t totalMins = { 0 }, totalMaxs = { 0 };

	*obstacle = NULL;

	if (pusher->r.currentAngles[0] || pusher->r.currentAngles[1] || pusher->r.currentAngles[2]
		|| amove[0] || amove[1] || amove[2])
	{
#endif
		const float radius = RadiusFromBounds(pusher->SHR_mins, pusher->SHR_maxs);
		for (i = 0; i < 3; i++)
		{
			mins[i] = pusher->SHR_currentOrigin[i] + move[i] - radius;
			maxs[i] = pusher->SHR_currentOrigin[i] + move[i] + radius;
			totalMins[i] = mins[i] - move[i];
			totalMaxs[i] = maxs[i] - move[i];
		}
	}
	else
	{
		for (i = 0; i < 3; i++)
		{
			mins[i] = pusher->SHR_absmin[i] + move[i];
			maxs[i] = pusher->SHR_absmax[i] + move[i];
		}

		VectorCopy(pusher->SHR_absmin, totalMins);
		VectorCopy(pusher->SHR_absmax, totalMaxs);

		for (i = 0; i < 3; i++)
		{
#ifdef SP_GAME
			if (move[i] > 0.0f)
			{
#else
			if (move[i] > 0)
			{
#endif
				totalMaxs[i] += move[i];
			}
			else
			{
				totalMins[i] += move[i];
			}
		}
	}

	// unlink the pusher so we don't get it in the entity_list
	SHR_UnlinkEntity(pusher);

#ifdef SP_GAME
	const int listed_entities = gi.EntitiesInBox(totalMins, totalMaxs, entity_list, MAX_GENTITIES);
#else
	const int listed_entities =
		trap->EntitiesInBox(totalMins, totalMaxs, entity_list, MAX_GENTITIES);
#endif

	// move the pusher to its final position
	VectorAdd(pusher->SHR_currentOrigin, move, pusher->SHR_currentOrigin);
	VectorAdd(pusher->SHR_currentAngles, amove, pusher->SHR_currentAngles);
	SHR_LinkEntity(pusher);

#ifdef SP_GAME
	const qboolean not_moving =
		(VectorCompare(vec3_origin, move) && VectorCompare(vec3_origin, amove)) ? qtrue : qfalse;

	// see if any solid entities are inside the final position
	for (int e = 0; e < listed_entities; e++)
	{
		gentity_t* check = entity_list[e];

		if ((check->s.eFlags & EF_MISSILE_STICK) &&
			(not_moving == qtrue || check->s.groundEntityNum < 0 || check->s.groundEntityNum >= ENTITYNUM_NONE))
		{
			// special case hack for sticky things: destroy if not attached to mover but being pushed by it
			G_Damage(check, pusher, pusher, nullptr, nullptr, 99999, 0, MOD_CRUSH);
			continue;
		}

		// only push items and players (and sticky missiles)
		if (check->s.eType != ET_ITEM)
		{
			// allow items to be pushed through stuff; similar for corpses?
			if (check->s.eType != ET_PLAYER)
			{
				if ((check->s.eFlags & EF_MISSILE_STICK) == 0)
				{
					// cannot be pushed by this mover
					continue;
				}
			}
			else if (pusher->bmodel == qfalse)
			{
				vec3_t check_mins = {};
				vec3_t check_maxs = {};

				VectorAdd(check->currentOrigin, check->mins, check_mins);
				VectorAdd(check->currentOrigin, check->maxs, check_maxs);

				if (G_BoundsOverlap(check_mins, check_maxs, pusher_mins, pusher_maxs) == qtrue)
				{
					// already inside; no push
					continue;
				}
			}
		}

		if ((check->maxs[0] - check->mins[0] <= 0.0f) &&
			(check->maxs[1] - check->mins[1] <= 0.0f) &&
			(check->maxs[2] - check->mins[2] <= 0.0f))
		{
#else
	for (int e = 0; e < listed_entities; e++)
	{
		gentity_t* check = &g_entities[entity_list[e]];

		if (check->s.eType != ET_PLAYER &&
			check->s.eType != ET_NPC &&
			!check->physicsObject)
		{
#endif
			// no size, don't push
			continue;
		}

		if (G_RagRidesMover(check, pusher, move))
		{
			continue;
		}

#ifndef SP_GAME
		if (G_PlayerAtCamera(check))
		{
			continue; // (held at a cutscene's camera, no body there: a door that opens past the camera is not stopped, 2026-12-23)
		}
#endif

		// if the entity is standing on the pusher, it will definitely be moved
		if (check->s.groundEntityNum != pusher->s.number)
		{
			// see if the ent needs to be tested
			if (check->SHR_absmin[0] >= maxs[0] ||
				check->SHR_absmin[1] >= maxs[1] ||
				check->SHR_absmin[2] >= maxs[2] ||
				check->SHR_absmax[0] <= mins[0] ||
				check->SHR_absmax[1] <= mins[1] ||
				check->SHR_absmax[2] <= mins[2])
			{
				continue;
			}

#ifdef SP_GAME
			// see if the ent's bbox is inside the pusher's final position
			if (G_TestEntityPosition(check) != pusher)
			{
				continue;
			}
		}

		// impact damage for breakable/static movers
		if (((pusher->spawnflags & 2) && (Q_stricmp("func_breakable", pusher->classname) == 0)) ||
			((pusher->spawnflags & 16) && (Q_stricmp("func_static", pusher->classname) == 0)))
		{
			if (pusher->damage)
			{
				G_Damage(check, pusher, pusher->activator, move, check->currentOrigin, pusher->damage, 0, MOD_CRUSH);

				if (pusher->health >= 0 && pusher->takedamage && !(pusher->spawnflags & 1))
				{
					G_Damage(pusher, check, pusher->activator, move, pusher->s.pos.trBase,
						floor(pusher->damage / 4.0f), 0, MOD_CRUSH);
				}
			}
		}
		// rotating movers call touch instead of blocking
		else if ((pusher->spawnflags & 2) && (Q_stricmp("func_rotating", pusher->classname) == 0))
		{
			GEntity_TouchFunc(pusher, check, nullptr);
			continue;
		}

		vec3_t old_org = {};
		VectorCopy(check->s.pos.trBase, old_org);

		// the entity needs to be pushed
		if (G_TryPushingEntity(check, pusher, move, amove) == qtrue)
		{
			// the mover wasn't blocked
			if (check->s.eFlags & EF_MISSILE_STICK)
			{
				if (VectorCompare(old_org, check->s.pos.trBase) == qfalse)
				{
					// rider was actually pushed; interpolate to smooth ride
					check->s.pos.trType = TR_INTERPOLATE;
					continue;
				}
			}
			else
			{
				continue;
			}
		}

		// the move was blocked even after pushing this rider
		if (check->s.eFlags & EF_MISSILE_STICK)
		{
#else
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
#endif
			// nuke sticky so it doesn't block us anymore
			G_Damage(check, pusher, pusher, NULL, NULL, 99999, 0, MOD_CRUSH);
			continue;
		}

#ifdef SP_GAME
		// (2026-12-20) a lift takes the NPC under it away and goes on; the body that is going blocks nothing
		if (check->flags & FL_DISINTEGRATED || G_LiftDisintegratesNPC(pusher, check, move))
		{
#else
		if (G_LiftDisintegratesNPC(pusher, check, move))
		{
#endif
			continue;
		}

		// save off the obstacle so we can call the block function (crush, etc)
		*obstacle = check;

		// move back any entities we already moved
		for (pushed_t* p = pushed_p - 1; p >= pushed; p--)
		{
			VectorCopy(p->origin, p->ent->s.pos.trBase);
			VectorCopy(p->angles, p->ent->s.apos.trBase);

			if (p->ent->client)
			{
				p->ent->client->ps.delta_angles[YAW] = p->deltayaw;
				VectorCopy(p->origin, p->ent->client->ps.origin);
			}

			SHR_LinkEntity(p->ent);
		}

		return qfalse;
	}

	return qtrue;
}

#ifdef SP_GAME
// ---------------------------------------------------------------------------------------------------------------
// (2026-12-23) A door and a crate in its doorway. The movers push players, NPCs and pick-up items only: a door shut through a
// crate one had put under it and the crate was gone in it. Now it opens again as for an NPC who stands there, and it does not
// start to shut while a crate is in its way. It takes no damage, no key, no use script and no lock for that. A crusher and a
// lift go on as ever: a door that travels clearly further than it is high, as G_LiftDisintegratesNPC has it, or one that goes
// up and down far and is as wide as a platform (most lifts of the maps are such a func_door, a tall block with a cabin in it).
// ---------------------------------------------------------------------------------------------------------------
#define DOOR_PLATFORM 48.0f // this long and this wide one can stand on it
#define DOOR_LIFT_WAY 160.0f

static qboolean G_DoorIsPlatform(const gentity_t* part)
{
	return part->maxs[0] - part->mins[0] >= DOOR_PLATFORM && part->maxs[1] - part->mins[1] >= DOOR_PLATFORM ? qtrue : qfalse;
}

static qboolean G_DoorMindsThings(const gentity_t* door)
{
	if (!door->bmodel || door->spawnflags & MOVER_CRUSHER || !door->classname || Q_stricmp(door->classname, "func_door"))
	{
		return qfalse;
	}
	if (door->pos1[0] != door->pos2[0] || door->pos1[1] != door->pos2[1])
	{
		return qtrue;
	}
	const float way = fabsf(door->pos2[2] - door->pos1[2]);
	return way <= (door->maxs[2] - door->mins[2]) * 1.25f + 16.0f && (way <= DOOR_LIFT_WAY || !G_DoorIsPlatform(door)) ? qtrue : qfalse;
}

// what stands on the door goes with it and is not in its way (but on top of one that comes up out of the floor it is)
static qboolean G_DoorCarriesThing(const gentity_t* door, const gentity_t* thing, const vec3_t move)
{
	for (const gentity_t* part = door; part; part = part->teamchain)
	{
		if (G_ThingRidesOn(thing, part))
		{
			return move[2] <= 0.0f || G_DoorIsPlatform(part) ? qtrue : qfalse;
		}
	}
	return qfalse;
}

// the crate in the way of a part of a door that goes from where it is by 'move'
static gentity_t* G_DoorPartMeetsThing(const gentity_t* door, const gentity_t* part, const vec3_t move)
{
	static gentity_t* list[MAX_GENTITIES];
	vec3_t mins, maxs;
	int i;

	for (i = 0; i < 3; i++)
	{
		mins[i] = part->absmin[i] + (move[i] < 0.0f ? move[i] : 0.0f);
		maxs[i] = part->absmax[i] + (move[i] > 0.0f ? move[i] : 0.0f);
	}
	const int count = gi.EntitiesInBox(mins, maxs, list, MAX_GENTITIES);
	for (i = 0; i < count; i++)
	{
		gentity_t* thing = list[i];
		if (thing != part && !thing->client && G_ThingInWay(thing, part, move) && !G_DoorCarriesThing(door, thing, move))
		{
			return thing;
		}
	}
	return nullptr;
}

// (one that starts open, spawnflag 1, has its places the other way round)
static qboolean G_DoorShuts(const gentity_t* door)
{
	for (const gentity_t* part = door; part; part = part->teamchain)
	{
		if (part->moverState == (door->spawnflags & 1 ? MOVER_1TO2 : MOVER_2TO1))
		{
			return qtrue;
		}
	}
	return qfalse;
}

// a door that shuts: the crate it would go into in this frame; 'all_the_way': on its way from open to shut
static gentity_t* G_DoorMeetsThing(const gentity_t* door, const qboolean all_the_way)
{
	if (!G_DoorMindsThings(door) || (all_the_way ? door->spawnflags & 1 : !G_DoorShuts(door)))
	{
		return nullptr;
	}
	for (const gentity_t* part = door; part; part = part->teamchain)
	{
		vec3_t to = {}, move = {};
		if (all_the_way)
		{
			VectorCopy(part->pos1, to);
		}
		else
		{
			EvaluateTrajectory(&part->s.pos, level.time, to);
		}
		VectorSubtract(to, part->currentOrigin, move);
		gentity_t* thing = G_DoorPartMeetsThing(door, part, move);
		if (thing)
		{
			return thing;
		}
	}
	return nullptr;
}

#endif
#ifndef SP_GAME
// ---------------------------------------------------------------------------------------------------------------
// (2026-12-23) A door and a crate in its doorway. The movers push players, NPCs and pick-up items only: a door shut through a
// crate one had put under it and the crate was gone in it. Now it opens again as for an NPC who stands there, and it does not
// start to shut while a crate is in its way. It takes no damage, no key, no use script and no lock for that. A crusher and a
// lift go on as ever: a door that travels clearly further than it is high, as G_LiftDisintegratesNPC has it, or one that goes
// up and down far and is as wide as a platform (most lifts of the maps are such a func_door, a tall block with a cabin in it).
// ---------------------------------------------------------------------------------------------------------------
#define DOOR_PLATFORM 48.0f // this long and this wide one can stand on it
#define DOOR_LIFT_WAY 160.0f

static qboolean G_DoorIsPlatform(const gentity_t* part)
{
	return part->r.maxs[0] - part->r.mins[0] >= DOOR_PLATFORM && part->r.maxs[1] - part->r.mins[1] >= DOOR_PLATFORM ? qtrue : qfalse;
}

static qboolean G_DoorMindsThings(const gentity_t* door)
{
	if (!door->r.bmodel || door->spawnflags & MOVER_CRUSHER || !door->classname || Q_stricmp(door->classname, "func_door"))
	{
		return qfalse;
	}
	if (door->pos1[0] != door->pos2[0] || door->pos1[1] != door->pos2[1])
	{
		return qtrue;
	}
	const float way = fabsf(door->pos2[2] - door->pos1[2]);
	return way <= (door->r.maxs[2] - door->r.mins[2]) * 1.25f + 16.0f && (way <= DOOR_LIFT_WAY || !G_DoorIsPlatform(door)) ? qtrue : qfalse;
}

// what stands on the door goes with it and is not in its way (but on top of one that comes up out of the floor it is)
static qboolean G_DoorCarriesThing(const gentity_t* door, const gentity_t* thing, const vec3_t move)
{
	for (const gentity_t* part = door; part; part = part->teamchain)
	{
		if (G_ThingRidesOn(thing, part))
		{
			return move[2] <= 0.0f || G_DoorIsPlatform(part) ? qtrue : qfalse;
		}
	}
	return qfalse;
}

// the crate in the way of a part of a door that goes from where it is by 'move'
static gentity_t* G_DoorPartMeetsThing(const gentity_t* door, const gentity_t* part, const vec3_t move)
{
	static int list[MAX_GENTITIES];
	vec3_t mins, maxs;
	int i;

	for (i = 0; i < 3; i++)
	{
		mins[i] = part->r.absmin[i] + (move[i] < 0.0f ? move[i] : 0.0f);
		maxs[i] = part->r.absmax[i] + (move[i] > 0.0f ? move[i] : 0.0f);
	}
	const int count = trap->EntitiesInBox(mins, maxs, list, MAX_GENTITIES);
	for (i = 0; i < count; i++)
	{
		gentity_t* thing = &g_entities[list[i]];
		if (thing != part && !thing->client && G_ThingInWay(thing, part, move) && !G_DoorCarriesThing(door, thing, move))
		{
			return thing;
		}
	}
	return NULL;
}

// (one that starts open, spawnflag 1, has its places the other way round)
static qboolean G_DoorShuts(const gentity_t* door)
{
	for (const gentity_t* part = door; part; part = part->teamchain)
	{
		if (part->moverState == (door->spawnflags & 1 ? MOVER_1TO2 : MOVER_2TO1))
		{
			return qtrue;
		}
	}
	return qfalse;
}

// a door that shuts: the crate it would go into in this frame; 'all_the_way': on its way from open to shut
static gentity_t* G_DoorMeetsThing(const gentity_t* door, const qboolean all_the_way)
{
	if (!G_DoorMindsThings(door) || (all_the_way ? door->spawnflags & 1 : !G_DoorShuts(door)))
	{
		return NULL;
	}
	for (const gentity_t* part = door; part; part = part->teamchain)
	{
		vec3_t to = { 0 }, move = { 0 };
		if (all_the_way)
		{
			VectorCopy(part->pos1, to);
		}
		else
		{
			BG_EvaluateTrajectory(&part->s.pos, level.time, to);
		}
		VectorSubtract(to, part->r.currentOrigin, move);
		gentity_t* thing = G_DoorPartMeetsThing(door, part, move);
		if (thing)
		{
			return thing;
		}
	}
	return NULL;
}

#endif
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
	obstacle = G_DoorMeetsThing(ent, qfalse); // (2026-12-23) a crate in the doorway: nothing moves
	for (part = ent; part && !obstacle; part = part->teamchain)
	{
		vec3_t angles = { 0 };
		vec3_t origin = { 0 };
		vec3_t amove = { 0 };
		vec3_t move = { 0 };
		// get current position
#ifdef SP_GAME
		part->s.eFlags &= ~EF_BLOCKED_MOVER;
		EvaluateTrajectory(&part->s.pos, level.time, origin);
		EvaluateTrajectory(&part->s.apos, level.time, angles);
#else
		BG_EvaluateTrajectory(&part->s.pos, level.time, origin);
		BG_EvaluateTrajectory(&part->s.apos, level.time, angles);
#endif
		VectorSubtract(origin, part->SHR_currentOrigin, move);
		VectorSubtract(angles, part->SHR_currentAngles, amove);
#ifndef SP_GAME
		if (!VectorCompare(move, vec3_origin)
			|| !VectorCompare(amove, vec3_origin))
		{
#endif
			//actually moved
		if (!G_MoverPush(part, move, amove, &obstacle))
		{
			break; // move was blocked
		}
	}
#ifndef SP_GAME
	}
#endif

	if (part)
	{
		// if the pusher has a "blocked" function, call it
		// go back to the previous position
		for (part = ent; part; part = part->teamchain)
		{
			//Push up time so it doesn't wiggle when blocked
			part->s.pos.trTime += level.time - level.previousTime;
			part->s.apos.trTime += level.time - level.previousTime;
#ifdef SP_GAME
			EvaluateTrajectory(&part->s.pos, level.time, part->currentOrigin);
			EvaluateTrajectory(&part->s.apos, level.time, part->currentAngles);
#else
			BG_EvaluateTrajectory(&part->s.pos, level.time, part->r.currentOrigin);
			BG_EvaluateTrajectory(&part->s.apos, level.time, part->r.currentAngles);
#endif
			SHR_LinkEntity(part);
#ifdef SP_GAME
			part->s.eFlags |= EF_BLOCKED_MOVER;
		}

		if (ent->e_BlockedFunc != blockedF_NULL)
		{
			// this check no longer necessary, done internally below, but it's here for reference
			GEntity_BlockedFunc(ent, obstacle);
#else
		}

		// if the pusher has a "blocked" function, call it
		if (ent->blocked)
		{
			ent->blocked(ent, obstacle);
#endif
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
#ifdef SP_GAME
				GEntity_ReachedFunc(part);
			}
		}
	}
}
// (2026-12-23) whether the captain or any other part of his team is still on its way. The parts may have ways of
// different lengths: once the captain stood, the others stopped where they were for everything that collides, while
// the clients drew them going on to the end (md_jt2: two leaves drawn open that stood open by 16 of their 68 units)
static qboolean G_MoverTeamMoves(const gentity_t* ent)
{
	if (ent->s.pos.trType != TR_STATIONARY || ent->s.apos.trType != TR_STATIONARY)
	{
		return qtrue;
	}
	for (const gentity_t* part = ent->teamchain; part; part = part->teamchain)
	{
		if (part->s.pos.trType == TR_LINEAR_STOP || part->s.pos.trType == TR_NONLINEAR_STOP)
		{
			return qtrue;
		}
	}
	return qfalse;
}

#else
				if (part->reached)
				{
					part->reached(part);
				}
			}
		}
	}
}

// (2026-12-23) whether the captain or any other part of his team is still on its way. The parts may have ways of
// different lengths: once the captain stood, the others stopped where they were for everything that collides, while
// the clients drew them going on to the end (md_jt2: two leaves drawn open that stood open by 16 of their 68 units)
static qboolean G_MoverTeamMoves(const gentity_t* ent)
{
	if (ent->s.pos.trType != TR_STATIONARY || ent->s.apos.trType != TR_STATIONARY)
	{
		return qtrue;
	}
	for (const gentity_t* part = ent->teamchain; part; part = part->teamchain)
	{
		if (part->s.pos.trType == TR_LINEAR_STOP || part->s.pos.trType == TR_NONLINEAR_STOP)
		{
			return qtrue;
		}
	}
	return qfalse;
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
#endif

/*
================
G_RunMover

================
*/
void G_RunMover(gentity_t* ent)
{
	// if not a team captain, don't do anything, because
	// the captain will handle everything
	if (ent->flags & FL_TEAMSLAVE)
	{
		return;
	}

#ifndef SP_GAME
	G_MoverSanityCheck(ent);
#endif

	// if stationary at one of the positions, don't move anything
	if (G_MoverTeamMoves(ent))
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
	VectorAdd(ent->SHR_mins, ent->SHR_maxs, center);
	VectorScale(center, 0.5, center);
	for (const gentity_t* slave = ent->teamchain; slave; slave = slave->teamchain)
	{
		vec3_t slavecenter = { 0 };
		//Find slave's center
		VectorAdd(slave->SHR_mins, slave->SHR_maxs, slavecenter);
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
void SetMoverState(gentity_t* ent, const moverState_t mover_state, const int time)
{
	vec3_t delta = { 0 };
	float f = 0.0f;

	ent->moverState = mover_state;

	ent->s.pos.trTime = time;

	if (ent->s.pos.trDuration <= 0)
	{
		//Don't allow divide by zero!
		ent->s.pos.trDuration = 1;
	}

	switch (mover_state)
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
#ifdef SP_GAME
		ent->s.eFlags &= ~EF_BLOCKED_MOVER;
#endif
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
#ifdef SP_GAME
		ent->s.eFlags &= ~EF_BLOCKED_MOVER;
		break;
	}
	EvaluateTrajectory(&ent->s.pos, level.time, ent->currentOrigin);
#else
		break;
	}
	BG_EvaluateTrajectory(&ent->s.pos, level.time, ent->r.currentOrigin);
#endif
	SHR_LinkEntity(ent);
}

#ifdef SP_GAME
// (2026-12-23) a part that turns round where it is: how much of its way to the other end lies behind it already
static int G_MoverTimeBehind(const gentity_t* part, const int mover_state)
{
	vec3_t way, gone;

	VectorSubtract(part->pos2, part->pos1, way);
	VectorSubtract(part->currentOrigin, mover_state == MOVER_1TO2 ? part->pos1 : part->pos2, gone);
	const float length = VectorLength(way);
	float share = length > 0.0f ? VectorLength(gone) / length : 1.0f;
	if (share > 1.0f)
	{
		share = 1.0f;
	}
	if (!part->alt_fire)
	{
		share = asin(share) / (M_PI * 0.5); // (TR_NONLINEAR_STOP: it slows down towards the end)
	}
	return share * part->s.pos.trDuration;
}

#endif
#ifndef SP_GAME
// (2026-12-23) a part that turns round where it is: how much of its way to the other end lies behind it already
static int G_MoverTimeBehind(const gentity_t* part, const int mover_state)
{
	vec3_t way, gone;

	VectorSubtract(part->pos2, part->pos1, way);
	VectorSubtract(part->r.currentOrigin, mover_state == MOVER_1TO2 ? part->pos1 : part->pos2, gone);
	const float length = VectorLength(way);
	float share = length > 0.0f ? VectorLength(gone) / length : 1.0f;
	if (share > 1.0f)
	{
		share = 1.0f;
	}
	if (!part->alt_fire)
	{
		share = asin(share) / (M_PI * 0.5); // (TR_NONLINEAR_STOP: it slows down towards the end)
	}
	return share * part->s.pos.trDuration;
}

#endif
/*
================
MatchTeam

All entities in a mover team will move from pos1 to pos2
in the same amount of time
================
*/
#ifdef SP_GAME
void MatchTeam(gentity_t* team_leader, int mover_state, const int time)
{
#else
void MatchTeam(gentity_t* team_leader, const int mover_state, const int time)
{
#endif
	for (gentity_t* slave = team_leader; slave; slave = slave->teamchain)
	{
#ifdef SP_GAME
		// (2026-12-23) a part that needs longer than the captain may still be on its way back: it turns where it is
		if (slave->s.pos.trDuration != team_leader->s.pos.trDuration
			&& (mover_state == MOVER_1TO2 && slave->moverState == MOVER_2TO1
				|| mover_state == MOVER_2TO1 && slave->moverState == MOVER_1TO2))
		{
			SetMoverState(slave, static_cast<moverState_t>(mover_state), level.time - G_MoverTimeBehind(slave, mover_state));
			continue;
		}
		SetMoverState(slave, static_cast<moverState_t>(mover_state), time);
	}
}

/*
================
ReturnToPos1
================
*/
void ReturnToPos1(gentity_t* ent)
{
	if (G_DoorMeetsThing(ent, qtrue))
	{
		ent->e_ThinkFunc = thinkF_ReturnToPos1; // (2026-12-23) a crate in the doorway: it stays open until that is gone
		ent->nextthink = level.time + 1000;
		return;
	}
	ent->e_ThinkFunc = thinkF_NULL;
#else
		// (2026-12-23) a part that needs longer than the captain may still be on its way back: it turns where it is
		if (slave->s.pos.trDuration != team_leader->s.pos.trDuration
			&& (mover_state == MOVER_1TO2 && slave->moverState == MOVER_2TO1
				|| mover_state == MOVER_2TO1 && slave->moverState == MOVER_1TO2))
		{
			SetMoverState(slave, mover_state, level.time - G_MoverTimeBehind(slave, mover_state));
			continue;
		}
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
	if (G_DoorMeetsThing(ent, qtrue))
	{
		ent->think = ReturnToPos1; // (2026-12-23) a crate in the doorway: it stays open until that is gone
		ent->nextthink = level.time + 1000;
		return;
	}
	ent->think = 0;
#endif
	ent->nextthink = 0;
	ent->s.time = level.time;

	MatchTeam(ent, MOVER_2TO1, level.time);

	// starting sound
	G_PlayDoorLoopSound(ent);
	G_PlayDoorSound(ent, BMS_START); //??
}

#ifdef SP_GAME
/*
================
Reached_BinaryMover
================
*/

void Reached_BinaryMover(gentity_t* ent)
{
	// stop the looping sound
	ent->s.loopSound = 0;

	if (ent->moverState == MOVER_1TO2)
	{
		//reached open
		// reached pos2
		SetMoverState(ent, MOVER_POS2, level.time);

		vec3_t doorcenter = {};
		CalcTeamDoorCenter(ent, doorcenter);
		if (ent->activator && ent->activator->client && ent->activator->client->playerTeam == TEAM_PLAYER)
		{
			AddSightEvent(ent->activator, doorcenter, 256, AEL_MINOR, 1);
		}
#else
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
#endif

		// play sound
		G_PlayDoorSound(ent, BMS_END);

		if (ent->wait < 0)
		{
			//Done for good
#ifdef SP_GAME
			ent->e_ThinkFunc = thinkF_NULL;
			ent->nextthink = -1;
			ent->e_UseFunc = useF_NULL;
		}
		else
		{
			// return to pos1 after a delay
			ent->e_ThinkFunc = thinkF_ReturnToPos1;
#else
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
#endif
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
#ifdef SP_GAME
		//closed
		// reached pos1
		SetMoverState(ent, MOVER_POS1, level.time);

		vec3_t doorcenter = {};
		CalcTeamDoorCenter(ent, doorcenter);
		if (ent->activator && ent->activator->client && ent->activator->client->playerTeam == TEAM_PLAYER)
		{
			AddSightEvent(ent->activator, doorcenter, 256, AEL_MINOR, 1);
		}
#else
		//closed
		vec3_t doorcenter = { 0 };

		// reached pos1
		SetMoverState(ent, MOVER_POS1, level.time);

		CalcTeamDoorCenter(ent, doorcenter);
#endif
		// play sound
		G_PlayDoorSound(ent, BMS_END);

		// close areaportals
		if (ent->teammaster == ent || !ent->teammaster)
		{
			SHR_AdjustAreaPortalState(ent, qfalse);
		}
		G_UseTargets2(ent, ent->activator, ent->closetarget);
	}
	else
	{
#ifdef SP_GAME
		G_Error("Reached_BinaryMover: bad moverState");
	}
}

/*
================
Use_BinaryMover_Go
================
*/
void Use_BinaryMover_Go(gentity_t* ent)
{
#else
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
#endif
	int total = 0;
	int partial = 0;
	//	gentity_t	*other = ent->enemy;
	gentity_t* activator = ent->activator;

	ent->activator = activator;

	if (ent->moverState == MOVER_POS1)
	{
#ifdef SP_GAME
		// start moving 50 msec later, becase if this was player
		// triggered, level.time hasn't been advanced yet
		MatchTeam(ent, MOVER_1TO2, level.time + 50);

		vec3_t doorcenter = {};
		CalcTeamDoorCenter(ent, doorcenter);
		if (ent->activator && ent->activator->client && ent->activator->client->playerTeam == TEAM_PLAYER)
		{
			AddSightEvent(ent->activator, doorcenter, 256, AEL_MINOR, 1);
		}
#else
		vec3_t doorcenter = { 0 };

		// start moving 50 msec later, becase if this was player
		// triggered, level.time hasn't been advanced yet
		MatchTeam(ent, MOVER_1TO2, level.time + 50);

		CalcTeamDoorCenter(ent, doorcenter);
#endif

		// starting sound
		G_PlayDoorLoopSound(ent);
		G_PlayDoorSound(ent, BMS_START);
		ent->s.time = level.time;

		// open areaportal
		if (ent->teammaster == ent || !ent->teammaster)
		{
			SHR_AdjustAreaPortalState(ent, qtrue);
		}
		G_UseTargets(ent, ent->activator);
		return;
	}

	// if all the way up, just delay before coming down
	if (ent->moverState == MOVER_POS2)
	{
#ifdef SP_GAME
		//have to do this because the delay sets our think to Use_BinaryMover_Go
		ent->e_ThinkFunc = thinkF_ReturnToPos1;
#else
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
#endif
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
#ifdef SP_GAME
		total = ent->s.pos.trDuration - 50;
#endif
		if (ent->s.pos.trType == TR_NONLINEAR_STOP)
		{
#ifdef SP_GAME
			vec3_t cur_delta = {};
			VectorSubtract(ent->currentOrigin, ent->pos1, cur_delta);
			float fPartial = VectorLength(cur_delta) / VectorLength(ent->s.pos.trDelta);
			VectorScale(ent->s.pos.trDelta, fPartial, cur_delta);
#else
			vec3_t curDelta = { 0 };
			total = ent->s.pos.trDuration - 50;
			VectorSubtract(ent->r.currentOrigin, ent->pos1, curDelta);
			float fPartial = VectorLength(curDelta) / VectorLength(ent->s.pos.trDelta);
			VectorScale(ent->s.pos.trDelta, fPartial, curDelta);
#endif
			fPartial /= ent->s.pos.trDuration;
			fPartial /= 0.001f;
			fPartial = acos(fPartial);
			fPartial = RAD2DEG(fPartial);
			fPartial = (90.0f - fPartial) / 90.0f * ent->s.pos.trDuration;
			partial = total - floor(fPartial);
		}
		else
		{
#ifndef SP_GAME
			total = ent->s.pos.trDuration;
#endif
			partial = level.time - ent->s.pos.trTime; //ent->s.time;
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
#ifdef SP_GAME
		total = ent->s.pos.trDuration - 50;
#endif
		if (ent->s.pos.trType == TR_NONLINEAR_STOP)
		{
			vec3_t curDelta = { 0 };
#ifndef SP_GAME
			total = ent->s.pos.trDuration - 50;
#endif
			VectorSubtract(ent->SHR_currentOrigin, ent->pos2, curDelta);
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
#ifndef SP_GAME
			total = ent->s.pos.trDuration;
#endif
			partial = level.time - ent->s.pos.trTime; //ent->s.time;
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

#ifndef SP_GAME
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
#endif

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
#ifdef SP_GAME
void Use_BinaryMover(gentity_t* ent, gentity_t* other, gentity_t* activator)
{
	if (ent->e_UseFunc == useF_NULL)
	{
#else
extern qboolean INV_GoodieKeyTake(void);

static void Use_BinaryMover(gentity_t* ent, gentity_t* other, gentity_t* activator)
{
	if (!ent->use)
	{
#endif
		//I cannot be used anymore, must be a door with a wait of -1 that's opened.
		return;
	}

	// only the master should be used
	if (ent->flags & FL_TEAMSLAVE)
	{
		Use_BinaryMover(ent->teammaster, other, activator);
		return;
	}

#ifdef SP_GAME
	if (ent->svFlags & SVF_INACTIVE)
	{
#else
	if (ent->flags & FL_INACTIVE)
	{
#endif
		return;
	}

	if (ent->spawnflags & MOVER_LOCKED)
	{
		//a locked door, unlock it
		un_lock_doors(ent);
		return;
	}

#ifdef SP_GAME
	if (ent->spawnflags & MOVER_GOODIE)
	{
#else
	if (ent->spawnflags & MOVER_GOODIE && level.gametype == GT_SINGLE_PLAYER)
	{
		// SP's GOODIE door (Missions - the supply rooms, 28 doors on 11 maps): it wants a supply key from whoever
		// opens it, takes it, and is an ordinary door from then on. It was never asked for here: every supply room
		// stood open.
		const qboolean human = activator && activator->client && activator->s.number < MAX_CLIENTS ? qtrue : qfalse;
#endif
		if (ent->fly_sound_debounce_time > level.time)
		{
			return;
		}
#ifdef SP_GAME
		const int key = INV_GoodieKeyCheck(activator);
		if (key)
		{
			//activator has a goodie key, remove it
			activator->client->ps.inventory[key]--;
			G_Sound(activator, G_SoundIndex("sound/movers/goodie_pass.wav"));
			// once the goodie mover has been used, it no longer requires a goodie key
			ent->spawnflags &= ~MOVER_GOODIE;
		}
		else
		{
			//don't have a goodie key
			G_Sound(activator, G_SoundIndex("sound/movers/goodie_fail.wav"));
#else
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
#endif
			ent->fly_sound_debounce_time = level.time + 5000;
#ifdef SP_GAME
			const auto text = "cp @SP_INGAME_NEED_KEY_TO_OPEN";
			//FIXME: temp message, only on certain difficulties?, graphic instead of text?
			gi.SendServerCommand(0, text);
#else
				trap->SendServerCommand(activator - g_entities, "cp @SP_INGAME_NEED_KEY_TO_OPEN");
			}
#endif
			return;
		}
	}

	G_ActivateBehavior(ent, BSET_USE);

#ifdef SP_GAME
	G_SetEnemy(ent, other);
#else
	ent->enemy = other;
#endif
	ent->activator = activator;
	if (ent->delay)
	{
#ifdef SP_GAME
		ent->e_ThinkFunc = thinkF_Use_BinaryMover_Go;
#else
		ent->think = Use_BinaryMover_Go;
#endif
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

#ifdef SP_GAME
// MP maps: "model2scale" is the model2's size in percent (100 normal, up to 1023), e.g. the asteroids of
// mp/siege_destroyer2 are drawn ten times their model's size; CG_Mover scales it. For InitMover and InitBBrush.
void G_SpawnModel2Scale(gentity_t* ent)
{
	int model2Scale = 0;
	G_SpawnInt("model2scale", "0", &model2Scale);
	if (model2Scale > 0)
	{
		if (model2Scale > 1023)
		{
			model2Scale = 1023;
		}
		ent->s.modelScale[0] = ent->s.modelScale[1] = ent->s.modelScale[2] = model2Scale / 100.0f;
	}
}

void InitMover(gentity_t* ent)
{
	float light = 0.0f;
	vec3_t color = {};
#else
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
#endif

	// if the "model2" key is set, use a seperate model
	// for drawing, but clip against the brushes
	if (ent->model2)
	{
		if (strstr(ent->model2, ".glm"))
		{
#ifdef SP_GAME
			ent->s.modelindex2 = G_ModelIndex(ent->model2);
			ent->playerModel = gi.G2API_InitGhoul2Model(ent->ghoul2, ent->model2, ent->s.modelindex2, NULL_HANDLE,
				NULL_HANDLE, 0, 0);
			if (ent->playerModel >= 0)
			{
				ent->rootBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "model_root", qtrue);
			}

			ent->s.radius = 120;
		}
		else
		{
			ent->s.modelindex2 = G_ModelIndex(ent->model2);
			G_SpawnModel2Scale(ent);
		}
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

	ent->e_UseFunc = useF_Use_BinaryMover;
	ent->e_ReachedFunc = reachedF_Reached_BinaryMover;
#else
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
#endif

	ent->moverState = MOVER_POS1;
	ent->SHR_svFlags = SVF_USE_CURRENT_ORIGIN;
#ifdef SP_GAME
	if (ent->spawnflags & MOVER_INACTIVE)
	{
		// Make it inactive
		ent->svFlags |= SVF_INACTIVE;
#else
	ent->s.eType = ET_MOVER;

	// Inactive movers
	if (ent->spawnflags & MOVER_INACTIVE)
	{
		ent->flags |= FL_INACTIVE;
#endif
	}

	// Player-usable movers
	if (ent->spawnflags & MOVER_PLAYER_USE)
	{
		//Can be used by the player's BUTTON_USE
		ent->SHR_svFlags |= SVF_PLAYER_USABLE;
	}
#ifdef SP_GAME
	ent->s.eType = ET_MOVER;
#endif

	// ----------------------------------------------------------------------
	// Final origin and linking
	// ----------------------------------------------------------------------
	VectorCopy(ent->pos1, ent->SHR_currentOrigin);
	SHR_LinkEntity(ent);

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
#ifdef SP_GAME
void Blocked_Door(gentity_t* ent, gentity_t* other)
{
	if (G_DoorShuts(ent) && !other->client && other->s.eType != ET_ITEM && G_DoorMindsThings(ent))
	{
		if (ent->moverState != MOVER_POS2)
		{// (one that starts open, its captain shut already and a part with a longer way held up: that part waits. Go only
			// put off the way back there and fired target2 in every frame)
			Use_BinaryMover_Go(ent); // (2026-12-23) a crate in the doorway (G_DoorMeetsThing): it opens again, no more
		}
		return;
	}

	// remove anything other than a client -- no longer the case

	// don't remove security keys or goodie keys
	if (other->s.eType == ET_ITEM && (other->item->giTag >= INV_GOODIE_KEY && other->item->giTag <= INV_SECURITY_KEY))
	{
		// should we be doing anything special if a key blocks it... move it somehow..?
	}
	// if your not a client, or your a dead client remove yourself...
	else if (other->s.number && (!other->client || other->client && other->health <= 0 && other->contents ==
		CONTENTS_CORPSE && !other->message))
	{
		if (!IIcarusInterface::GetIcarus()->IsRunning(other->m_iIcarusID))
		{
			// if an item or weapon can we do a little explosion..?
			G_FreeEntity(other);
			return;
		}
	}

	if (ent->moverState == MOVER_POS2 && !(ent->spawnflags & MOVER_CRUSHER))
	{
		return; // (2026-12-23) only a part with a longer way is held up, the captain is there: it goes on when it can
	}

	if (ent->damage)
	{
		if (ent->spawnflags & MOVER_CRUSHER //a crusher
			&& other->s.clientNum >= MAX_CLIENTS //not the player
			&& other->client //NPC
			&& other->health <= 0 //dead
			&& G_OkayToRemoveCorpse(other)) //okay to remove him
		{
			//crusher stuck on a non->player corpse that does not have a key and is not running a script
			G_FreeEntity(other);
		}
		else
		{
#else
static void Blocked_Door(gentity_t* ent, gentity_t* other)
{
	if (G_DoorShuts(ent) && !other->client && other->s.eType != ET_ITEM && G_DoorMindsThings(ent))
	{
		if (ent->moverState != MOVER_POS2)
		{// (one that starts open, its captain shut already and a part with a longer way held up: that part waits. Go only
			// put off the way back there and fired target2 in every frame)
			Use_BinaryMover_Go(ent); // (2026-12-23) a crate in the doorway (G_DoorMeetsThing): it opens again, no more
		}
		return;
	}

	if (ent->moverState == MOVER_POS2 && !(ent->spawnflags & MOVER_CRUSHER))
	{
		return; // (2026-12-23) only a part with a longer way is held up, the captain is there: it goes on when it can
	}

	//determines if we need to relock after moving or not.
	const qboolean relock = ent->spawnflags & MOVER_LOCKED ? qtrue : qfalse;

	if (ent->damage)
	{
#endif
			G_Damage(other, ent, ent, NULL, NULL, ent->damage, 0, MOD_CRUSH);
		}
#ifdef SP_GAME
	}
#endif
	if (ent->spawnflags & MOVER_CRUSHER)
	{
		return; // crushers don't reverse
	}

	// reverse direction
	Use_BinaryMover(ent, ent, other);

#ifdef SP_GAME
}
#else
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
#endif

/*
================
Touch_DoorTrigger
================
*/

void Touch_DoorTrigger(gentity_t* ent, gentity_t* other, trace_t* trace)
{
#ifdef SP_GAME
	if (ent->svFlags & SVF_INACTIVE)
	{
		return;
	}

	if (ent->owner->spawnflags & MOVER_LOCKED)
	{
		//don't even try to use the door if it's locked
		return;
	}

	if (ent->owner->moverState != MOVER_1TO2)
	{
		//Door is not already opening
		//if ( ent->owner->moverState == MOVER_POS1 || ent->owner->moverState == MOVER_2TO1 )
		//{//only check these if closed or closing
		//If door is closed, opening or open, check this
		Use_BinaryMover(ent->owner, ent, other);
	}
}

/*
======================
Think_SpawnNewDoorTrigger

All of the parts of a door have been spawned, so create
a trigger that encloses all of them
======================
*/
// Spawns a door trigger sized to the combined bounds of all team-linked movers
void Think_SpawnNewDoorTrigger(gentity_t* ent)
{
	// SAFETY FIX: ent may be NULL in edge cases (modded maps, script errors)
	if (ent == NULL)
	{
		Com_Printf(S_COLOR_YELLOW "Think_SpawnNewDoorTrigger: ent was NULL, aborting\n");
#else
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
#endif
		return;
	}

	gentity_t* other = NULL;
	vec3_t mins = { 0 }, maxs = { 0 };

#ifdef SP_GAME
	// Mark all slaves as shootable
	if (ent->takedamage == qtrue)
	{
		for (other = ent; other != NULL; other = other->teamchain)
		{
#else
	// set all of the slaves as shootable
	if (ent->takedamage)
	{
		for (other = ent; other; other = other->teamchain)
		{
#endif
			other->takedamage = qtrue;
		}
	}

	// Start with the master mover's bounds
	VectorCopy(ent->SHR_absmin, mins);
	VectorCopy(ent->SHR_absmax, maxs);

#ifdef SP_GAME
	// Expand bounds to include all team-linked movers
	for (other = ent->teamchain; other != NULL; other = other->teamchain)
	{
#else
	for (other = ent->teamchain; other; other = other->teamchain)
	{
#endif
		AddPointToBounds(other->SHR_absmin, mins, maxs);
		AddPointToBounds(other->SHR_absmax, mins, maxs);
	}

	// Find thinnest axis and expand it to create a usable trigger volume
	int best = 0;
	for (int i = 1; i < 3; i++)
	{
#ifdef SP_GAME
		if ((maxs[i] - mins[i]) < (maxs[best] - mins[best]))
		{
			best = i;
		}
	}

	maxs[best] += 120.0f;
	mins[best] -= 120.0f;

	// Create the trigger entity
	other = G_Spawn();
	if (other == NULL)
	{
		Com_Printf(S_COLOR_RED "Think_SpawnNewDoorTrigger: G_Spawn failed\n");
		return;
	}
#else
		if (maxs[i] - mins[i] < maxs[best] - mins[best])
		{
			best = i;
		}
	}
	maxs[best] += 120;
	mins[best] -= 120;

	// create a trigger with this size
	other = G_Spawn();
#endif

	VectorCopy(mins, other->SHR_mins);
	VectorCopy(maxs, other->SHR_maxs);

#ifdef SP_GAME
	other->owner = ent;
	other->contents = CONTENTS_TRIGGER;
	other->e_TouchFunc = touchF_Touch_DoorTrigger;
	other->classname = "trigger_door";
#else
	other->parent = ent;
	other->r.contents = CONTENTS_TRIGGER;
	other->touch = Touch_DoorTrigger;
#endif

	SHR_LinkEntity(other);
#ifndef SP_GAME
	other->classname = "trigger_door";
	other->count = best;
#endif

	// Sync mover team state
	MatchTeam(ent, ent->moverState, level.time);
}

#ifdef SP_GAME
void Think_MatchTeam(gentity_t* ent)
{
#else
static void Think_MatchTeam(gentity_t* ent)
{
#endif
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
			if (owner && owner->SHR_contents & CONTENTS_TRIGGER)
			{
				return owner;
			}
		}
		owner = NULL;
		while ((owner = G_Find(owner, FOFS(target2), door->targetname)) != NULL)
		{
			if (owner && owner->SHR_contents & CONTENTS_TRIGGER)
			{
				return owner;
			}
		}
	}

	owner = NULL;
	while ((owner = G_Find(owner, FOFS(classname), "trigger_door")) != NULL)
	{
#ifdef SP_GAME
		if (owner->owner == door)
		{
#else
		if (owner->parent == door)
		{
#endif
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
#ifdef SP_GAME
		if (owner && owner->svFlags & SVF_INACTIVE)
		{
			//owning auto-created trigger is inactive
			return qfalse;
		}
		if (!(ent->svFlags & SVF_INACTIVE) && //assumes that the reactivate trigger isn't right next to the door!
			!ent->health &&
			!(ent->spawnflags & MOVER_PLAYER_USE) &&
			!(ent->spawnflags & MOVER_FORCE_ACTIVATE) &&
			!(ent->spawnflags & MOVER_LOCKED))
			//FIXME: what about MOVER_GOODIE?
		{
#else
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
#endif
			return qtrue;
		}
	}
	return qfalse;
}

/*QUAKED func_door (0 .5 .8) ? START_OPEN FORCE_ACTIVATE CRUSHER TOGGLE LOCKED GOODIE PLAYER_USE INACTIVE
START_OPEN	the door to moves to its destination when spawned, and operate in reverse.  It is used to temporarily or permanently close off an area when triggered (not useful for touch or takedamage doors).
FORCE_ACTIVATE	Can only be activated by a force push or pull
CRUSHER		?
TOGGLE		wait in both the start and end states for a trigger event - does NOT work on Trek doors.
LOCKED		Starts locked, with the shader animmap at the first frame and inactive.  Once used, the animmap changes to the second frame and the door operates normally.  Note that you cannot use the door again after this.
GOODIE		Door will not work unless activator has a "goodie key" in his inventory
PLAYER_USE	Player can use it with the use button
INACTIVE	must be used by a target_activate before it can be used

"target"     Door fires this when it starts moving from it's closed position to its open position.
"opentarget" Door fires this after reaching its "open" position
"target2"    Door fires this when it starts moving from it's open position to its closed position.
"closetarget" Door fires this after reaching its "closed" position
"model2"	.md3 model to also draw
"modelAngles" md3 model's angles <pitch yaw roll> (in addition to any rotation on the part of the brush entity itself)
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
"sounds" - sound door makes when opening/closing
"linear"	set to 1 and it will move linearly rather than with acceleration (default is 0)
0 - no sound (default)
*/
void SP_func_door(gentity_t* ent)
{
#ifdef SP_GAME
	vec3_t abs_movedir{};
	vec3_t size = {};
	float lip = 0.0f;

	ent->e_BlockedFunc = blockedF_Blocked_Door;

	if (ent->spawnflags & MOVER_GOODIE)
	{
#else
	vec3_t abs_movedir = { 0 };
	vec3_t size = { 0 };
	float lip = 0.0f;

	G_SpawnInt("vehopen", "0", &ent->genericValue14);

	ent->blocked = Blocked_Door;

	if (ent->spawnflags & MOVER_GOODIE && level.gametype == GT_SINGLE_PLAYER)
	{
#endif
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

#ifndef SP_GAME
	G_SpawnInt("teamallow", "0", &ent->alliedTeam);
#endif

	// first position at start
	VectorCopy(ent->s.origin, ent->pos1);

	// calculate second position
	SHR_SetBrushModel(ent, ent->model);
	G_SetMovedir(ent->s.angles, ent->movedir);
	abs_movedir[0] = fabs(ent->movedir[0]);
	abs_movedir[1] = fabs(ent->movedir[1]);
	abs_movedir[2] = fabs(ent->movedir[2]);
	VectorSubtract(ent->SHR_maxs, ent->SHR_mins, size);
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
#ifdef SP_GAME
			ent->e_ThinkFunc = thinkF_Think_MatchTeam;
		}
		else
		{
			//locked doors still spawn a trigger
			ent->e_ThinkFunc = thinkF_Think_SpawnNewDoorTrigger;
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

Don't allow decent if a living player is on it
===============
*/
void Touch_Plat(gentity_t* ent, const gentity_t* other, trace_t* trace)
{
#else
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
#endif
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
#ifdef SP_GAME
void Touch_PlatCenterTrigger(gentity_t* ent, gentity_t* other, trace_t* trace)
{
	if (!other->client)
	{
		return;
	}

	if (ent->owner->moverState == MOVER_POS1)
	{
		Use_BinaryMover(ent->owner, ent, other);
	}
}
#else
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
#endif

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
#ifdef SP_GAME
	vec3_t tmin{}, tmax{};

	// the middle trigger will be a thin trigger just
	// above the starting position
	gentity_t* trigger = G_Spawn();
	trigger->e_TouchFunc = touchF_Touch_PlatCenterTrigger;
	trigger->contents = CONTENTS_TRIGGER;
	trigger->owner = ent;
#else
	vec3_t tmin = { 0 }, tmax = { 0 };

	// the middle trigger will be a thin trigger just
	// above the starting position
	gentity_t* trigger = G_Spawn();
	trigger->touch = Touch_PlatCenterTrigger;
	trigger->r.contents = CONTENTS_TRIGGER;
	trigger->parent = ent;
#endif

	tmin[0] = ent->pos1[0] + ent->SHR_mins[0] + 33;
	tmin[1] = ent->pos1[1] + ent->SHR_mins[1] + 33;
	tmin[2] = ent->pos1[2] + ent->SHR_mins[2];

	tmax[0] = ent->pos1[0] + ent->SHR_maxs[0] - 33;
	tmax[1] = ent->pos1[1] + ent->SHR_maxs[1] - 33;
	tmax[2] = ent->pos1[2] + ent->SHR_maxs[2] + 8;

	if (tmax[0] <= tmin[0])
	{
		tmin[0] = ent->pos1[0] + (ent->SHR_mins[0] + ent->SHR_maxs[0]) * 0.5;
		tmax[0] = tmin[0] + 1;
	}
	if (tmax[1] <= tmin[1])
	{
		tmin[1] = ent->pos1[1] + (ent->SHR_mins[1] + ent->SHR_maxs[1]) * 0.5;
		tmax[1] = tmin[1] + 1;
	}

	VectorCopy(tmin, trigger->SHR_mins);
	VectorCopy(tmax, trigger->SHR_maxs);

	SHR_LinkEntity(trigger);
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
"modelAngles" md3 model's angles <pitch yaw roll> (in addition to any rotation on the part of the brush entity itself)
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
	SHR_SetBrushModel(ent, ent->model);

	if (!G_SpawnFloat("height", "0", &height))
	{
		height = ent->SHR_maxs[2] - ent->SHR_mins[2] - lip;
	}

	// pos1 is the rest (bottom) position, pos2 is the top
	VectorCopy(ent->s.origin, ent->pos2);
	VectorCopy(ent->pos2, ent->pos1);
	ent->pos1[2] -= height;

	InitMover(ent);

	// touch function keeps the plat from returning while
	// a live player is standing on it
#ifdef SP_GAME
	ent->e_TouchFunc = touchF_Touch_Plat;

	ent->e_BlockedFunc = blockedF_Blocked_Door;

	ent->owner = ent; // so it can be treated as a door
#else
	ent->touch = Touch_Plat;

	ent->blocked = Blocked_Door;

	ent->parent = ent; // so it can be treated as a door
#endif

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
"modelAngles" md3 model's angles <pitch yaw roll> (in addition to any rotation on the part of the brush entity itself)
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
#ifdef SP_GAME
	vec3_t abs_movedir{};
#else
	vec3_t abs_movedir = { 0 };
#endif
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
	SHR_SetBrushModel(ent, ent->model);

	G_SpawnFloat("lip", "4", &lip);

	G_SetMovedir(ent->s.angles, ent->movedir);
	abs_movedir[0] = fabs(ent->movedir[0]);
	abs_movedir[1] = fabs(ent->movedir[1]);
	abs_movedir[2] = fabs(ent->movedir[2]);
	VectorSubtract(ent->SHR_maxs, ent->SHR_mins, size);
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
#ifdef SP_GAME
		ent->e_TouchFunc = touchF_Touch_Button;
	}

	InitMover(ent);
}

/*
===============================================================================

TRAIN

===============================================================================
*/

constexpr auto TRAIN_START_ON = 1;
constexpr auto TRAIN_TOGGLE = 2;
constexpr auto TRAIN_BLOCK_STOPS = 4;

/*
===============
Think_BeginMoving

The wait time at a corner has completed, so start moving again
===============
*/
void Think_BeginMoving(gentity_t* ent)
{
	if (ent->spawnflags & 2048)
	{
		// this tie fighter hack is done for doom_detention, where the shooting gallery takes place. let them draw again when they start moving
		ent->s.eFlags &= ~EF_NODRAW;
	}

	ent->s.pos.trTime = level.time;
	if (ent->alt_fire)
	{
		ent->s.pos.trType = TR_LINEAR_STOP;
	}
	else
	{
		ent->s.pos.trType = TR_NONLINEAR_STOP;
	}
}

/*
===============
Reached_Train
===============
*/
void Reached_Train(gentity_t* ent)
{
#else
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
#endif
	float speed = 0.0f;
	vec3_t move = { 0 };

	// copy the apropriate values
	gentity_t* next = ent->nextTrain;
	if (!next || !next->nextTrain)
	{
		//FIXME: can we go backwards- say if we are toggle-able?
		return; // just stop
	}

#ifdef SP_GAME
	// fire all other targets
	G_UseTargets(next, ent);
#else
	// fire all other targets (SP gives them the train as the one who did it)
	G_UseTargets(next, level.gametype == GT_SINGLE_PLAYER ? ent : NULL);
#endif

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

#ifdef SP_GAME
	// looping sound
	/*
		if ( VALIDSTRING( next->soundSet ) )
		{
			ent->s.loopSound = CAS_GetBModelSound( next->soundSet, BMS_MID );//ent->soundLoop;
		}
	*/
	G_PlayDoorLoopSound(ent);
#endif

	// start it going
	SetMoverState(ent, MOVER_1TO2, level.time);

#ifdef SP_GAME
	if (next->spawnflags & 1)
	{
		vec3_t angs = {};
#else
	G_PlayDoorSound(ent, BMS_END);

	if (level.gametype == GT_SINGLE_PLAYER)
	{
		// SP's path_corner flags. None of them was read here: the ore carts of artus_mine went round their track
		// without turning, and the TIE fighters of doom_detention flew sideways and waited in plain sight.
		if (next->spawnflags & (CORNER_TURN_TRAIN | CORNER_YAW_TRAIN))
		{
			vec3_t angs;
#endif

		vectoangles(move, angs);
		AnglesSubtract(angs, ent->SHR_currentAngles, angs);

#ifdef SP_GAME
		for (const float ang : angs)
		{
			AngleNormalize360(ang);
		}
#endif
		VectorCopy(ent->SHR_currentAngles, ent->s.apos.trBase);
#ifndef SP_GAME
			if (next->spawnflags & CORNER_TURN_TRAIN)
			{
#endif
		VectorScale(angs, 0.5f, ent->s.apos.trDelta);
#ifdef SP_GAME
		ent->s.apos.trTime = level.time;
		ent->s.apos.trDuration = 2000;
		if (ent->alt_fire)
		{
			ent->s.apos.trType = TR_LINEAR_STOP;
		}
		else
		{
			ent->s.apos.trType = TR_NONLINEAR_STOP;
		}
	}
	else
	{
		if (next->spawnflags & 4)
		{
			//yaw
			vec3_t angs = {};

			vectoangles(move, angs);
			AnglesSubtract(angs, ent->currentAngles, angs);

			for (const float ang : angs)
			{
				AngleNormalize360(ang);
			}
			VectorCopy(ent->currentAngles, ent->s.apos.trBase);
#else
			}
			else
			{
#endif
			ent->s.apos.trDelta[YAW] = angs[YAW] * 0.5f;
#ifdef SP_GAME
			if (next->spawnflags & 8)
			{
#else
				if (next->spawnflags & CORNER_ROLL_TRAIN)
				{
#endif
				//roll, too
				ent->s.apos.trDelta[ROLL] = angs[YAW] * -0.1f;
			}
#ifndef SP_GAME
			}
#endif
			ent->s.apos.trTime = level.time;
			ent->s.apos.trDuration = 2000;
#ifdef SP_GAME
			if (ent->alt_fire)
			{
				ent->s.apos.trType = TR_LINEAR_STOP;
			}
			else
			{
				ent->s.apos.trType = TR_NONLINEAR_STOP;
			}
		}
	}

	// This is for the tie fighter shooting gallery on doom detention, you could see them waiting under the bay, but the architecture couldn't easily be changed..
	if (next->spawnflags & 2)
	{
		ent->s.eFlags |= EF_NODRAW; // make us invisible until we start moving again
	}

	// if there is a "wait" value on the target, don't start moving yet
	if (next->wait)
	{
#else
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
#endif
		ent->nextthink = level.time + next->wait * 1000;
#ifdef SP_GAME
		ent->e_ThinkFunc = thinkF_Think_BeginMoving;
		ent->s.pos.trType = TR_STATIONARY;
	}
	else if (!(next->spawnflags & 2))
	{
		// we aren't waiting to start, so let us draw right away
		ent->s.eFlags &= ~EF_NODRAW;
	}
}

void TrainUse(gentity_t* ent, gentity_t* other, gentity_t* activator)
{
	Reached_Train(ent);
}

/*
===============
Think_SetupTrainTargets

Link all the corners together
===============
*/
void Think_SetupTrainTargets(gentity_t* ent)
{
#else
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
Think_SetupTrainTargets

Link all the corners together
===============
*/
static void Think_SetupTrainTargets(gentity_t* ent)
{
	gentity_t* next = NULL;
#endif
	ent->nextTrain = G_Find(NULL, FOFS(targetname), ent->target);
	if (!ent->nextTrain)
	{
#ifdef SP_GAME
		gi.Printf("func_train at %s with an unfound target\n", vtos(ent->absmin));
		//Free me?`
		return;
	}

	//FIXME: this can go into an infinite loop if last path_corner doesn't link to first
	//path_corner, like so:
	// t1---->t2---->t3
	//         ^      |
	//          \_____|
	const gentity_t* start = nullptr;
	gentity_t* next = nullptr;
	int iterations = 2000; //max attempts to find our path start
#else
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
#endif
	for (gentity_t* path = ent->nextTrain; path != start; path = next)
	{
#ifdef SP_GAME
		if (!iterations--)
		{
			G_Error("Think_SetupTrainTargets:  last path_corner doesn't link back to first on func_train(%s)",
				vtos(ent->absmin));
		}
#endif
		if (!start)
		{
			start = path;
		}
		if (!path->target)
		{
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
				//				gi.Printf( "Train corner at %s without a target path_corner\n", vtos(path->s.origin) );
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
		SHR_Print("path_corner with no targetname at %s\n", vtos(self->s.origin));
		G_FreeEntity(self);
#ifdef SP_GAME
		return;
	}
	// path corners don't need to be linked in
	VectorCopy(self->s.origin, self->currentOrigin);
}

void func_train_die(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod, int dflags,
	int hit_loc)
{
	if (self->target3)
	{
		G_UseTargets2(self, self, self->target3);
	}

	//HACKHACKHACKHACK
	G_PlayEffect("explosions/fighter_explosion2", self->currentOrigin);
	G_FreeEntity(self);
	//HACKHACKHACKHACK
}
#else
	}
	// path corners don't need to be linked in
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
#endif

/*QUAKED func_train (0 .5 .8) ? START_ON TOGGLE BLOCK_STOPS x x LOOP PLAYER_USE INACTIVE TIE

LOOP - if it's a ghoul2 model, it will just loop the animation
PLAYER_USE	Player can use it with the use button
INACTIVE	must be used by a target_activate before it can be used
TIE  flying Tie-fighter hack, should be made more flexible so other things can use this if needed

A train is a mover that moves between path_corner target points.
Trains MUST HAVE AN ORIGIN BRUSH.
The train spawns at the first target it is pointing at.
"model2"	.md3 model to also draw
"modelAngles" md3 model's angles <pitch yaw roll> (in addition to any rotation on the part of the brush entity itself)
"speed"		default 100
"dmg"		default	2
"health"	default 0
"noise"		looping sound to play when the train is in motion
"targetname" will not start until used
"target"	next path corner
"target3" what to use when it breaks
"color"		constantLight color
"light"		constantLight radius
"linear" set to 1 and it will move linearly rather than with acceleration (default is 0)
"startframe" default 0...ghoul2 animation start frame
"endframe" default 0...ghoul2 animation end frame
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
		SHR_Print("func_train without a target at %s\n", vtos(self->SHR_absmin));
		G_FreeEntity(self);
		return;
	}

#ifdef SP_GAME
	char* noise = nullptr;

	G_SpawnInt("startframe", "0", &self->startFrame);
	G_SpawnInt("endframe", "0", &self->endFrame);

	if (G_SpawnString("noise", "", &noise))
	{
		if (VALIDSTRING(noise))
		{
			self->s.loopSound = cgi_S_RegisterSound(noise); //G_SoundIndex( noise );
		}
	}
#endif

	SHR_SetBrushModel(self, self->model);
	InitMover(self);

#ifdef SP_GAME
	if (self->spawnflags & 2048) // TIE HACK
	{
		//HACKHACKHACKHACKHACKHACKHACKHACKHACKHACKHACKHACKHACKHACKHACKHACKHACKHACKHACKHACK
		self->s.modelindex2 = G_ModelIndex("models/map_objects/ships/tie_fighter.md3");
#else
	if (level.gametype == GT_SINGLE_PLAYER)
	{
		// An SP map's train, as SP's SP_func_train makes it
		if (self->spawnflags & TRAIN_TIE)
		{
			// SP's "TIE hack" for the shooting gallery of doom_detention: a TIE fighter that can be shot down
			self->s.model_index2 = G_model_index("models/map_objects/ships/tie_fighter.md3");
#endif
		G_EffectIndex("explosions/fighter_explosion2");

		self->SHR_contents = CONTENTS_SHOTCLIP;
		self->takedamage = qtrue;
#ifndef SP_GAME
			self->genericValue4 = 1; // a mover with health of its own (G_Damage)
#endif
		VectorSet(self->SHR_maxs, 112, 112, 112);
		VectorSet(self->SHR_mins, -112, -112, -112);
#ifdef SP_GAME
		self->e_DieFunc = dieF_func_train_die;
#else
			self->die = func_train_die;
#endif
		SHR_LinkEntity(self);
		//HACKHACKHACKHACKHACKHACKHACKHACKHACKHACKHACKHACKHACKHACKHACKHACKHACKHACKHACKHACK
	}

	if (self->targetname)
	{
#ifdef SP_GAME
		self->e_UseFunc = useF_TrainUse;
	}

	self->e_ReachedFunc = reachedF_Reached_Train;

	// start trains on the second frame, to make sure their targets have had
	// a chance to spawn
	self->nextthink = level.time + START_TIME_LINK_ENTS;
	self->e_ThinkFunc = thinkF_Think_SetupTrainTargets;

	// SJE: only when a .glm model2 was actually loaded - playerModel is 0 (not -1) on a train without one, and
	// indexing the empty ghoul2 list then asserts (debug) / reads garbage (release) on maps with spawnflag 32
	if (self->playerModel >= 0 && self->playerModel < self->ghoul2.size() && self->spawnflags & 32)
		// loop...dunno, could support it on other things, but for now I need it for the glider...so...kill the flag
	{
		self->spawnflags &= ~32; // once only

		gi.G2API_SetBoneAnim(&self->ghoul2[self->playerModel], "model_root", self->startFrame, self->endFrame,
			BONE_ANIM_OVERRIDE_LOOP, 1.0f + Q_flrand(-1.0f, 1.0f) * 0.1f, 0, -1, -1);
		self->endFrame = 0; // don't allow it to do anything with the animation function in G_main
	}
}

/*
===============================================================================

STATIC

===============================================================================
*/

/*QUAKED func_static (0 .5 .8) ? F_PUSH F_PULL SWITCH_SHADER CRUSHER IMPACT SOLITARY PLAYER_USE INACTIVE BROADCAST
F_PUSH		Will be used when you Force-Push it
F_PULL		Will be used when you Force-Pull it
SWITCH_SHADER	Toggle the shader anim frame between 1 and 2 when used
CRUSHER		Make it do damage when it's blocked
IMPACT		Make it do damage when it hits any entity
SOLITARY	Can only be pushed when directly under crosshair, when pushed you shall push nothing else BUT me.
PLAYER_USE	Player can use it with the use button
INACTIVE	must be used by a target_activate before it can be used
BROADCAST   don't ever use this, it's evil

A bmodel that just sits there, doing nothing.  Can be used for conditional walls and models.
"model2"	.md3 model to also draw
"modelAngles" md3 model's angles <pitch yaw roll> (in addition to any rotation on the part of the brush entity itself)
"color"		constantLight color
"light"		constantLight radius
"dmg"		how much damage to do when it crushes (use with CRUSHER spawnflag default is 2)
"linear" set to 1 and it will move linearly rather than with acceleration (default is 0)
"NPC_targetname" if set up to be push/pullable, only this NPC can push/pull it (for the player, use "player")
*/
void SP_func_static(gentity_t* ent)
{
#else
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
#endif
	SHR_SetBrushModel(ent, ent->model);

	VectorCopy(ent->s.origin, ent->pos1);
	VectorCopy(ent->s.origin, ent->pos2);

	InitMover(ent);

#ifndef SP_GAME
	ent->use = func_static_use;
	ent->reached = 0;
#endif

	G_SetOrigin(ent, ent->s.origin);
	G_SetAngles(ent, ent->s.angles);

#ifdef SP_GAME
	ent->e_UseFunc = useF_func_static_use;
	ent->e_ReachedFunc = reachedF_NULL;
#endif

	if (ent->spawnflags & 2048)
	{
		// yes this is very very evil, but for now (pre-alpha) it's a solution
		ent->SHR_svFlags |= SVF_BROADCAST;
		// I need to rotate something that is huge and it's touching too many area portals...
	}

#ifdef SP_GAME
	if (ent->radarIcon && ent->radarIcon[0])
	{
		ent->svFlags |= SVF_BROADCAST;
		ent->s.eFlags2 |= EF2_RADAROBJECT;
		ent->s.radarIcon = G_IconIndex(ent->radarIcon);
	}
#endif

	if (ent->spawnflags & 4/*SWITCH_SHADER*/)
	{
		ent->s.eFlags |= EF_SHADER_ANIM; //use frame-controlled shader anim
		ent->s.frame = 0; //first stage of anim
#ifdef SP_GAME
		ent->spawnflags &= ~4; //this is the CRUSHER spawnflag!  remove it!
	}
	if (ent->spawnflags & 8)
	{
		//!!! 8 is NOT the crusher spawnflag, 4 is!!!
		ent->spawnflags &= ~8;
		ent->spawnflags |= MOVER_CRUSHER;
		if (!ent->damage)
		{
			ent->damage = 2;
		}
	}

	int test = 0;
#else
	}

	if (ent->spawnflags & 1 || ent->spawnflags & 2)
	{
		//so we know it's push/pullable on the client
		ent->s.bolt1 = 1;
	}

	G_SpawnInt("model2scale", "0", &ent->s.iModelScale);
	ent->s.iModelScale = BG_ModelScaleToNet(ent->s.iModelScale);
#endif
	G_SpawnInt("hyperspace", "0", &test);
	if (test)
	{
		ent->SHR_svFlags |= SVF_BROADCAST;
		// I need to rotate something that is huge and it's touching too many area portals...
		ent->s.eFlags2 |= EF2_HYPERSPACE;
	}

	SHR_LinkEntity(ent);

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

#ifdef SP_GAME
/*
===============================================================================

ROTATING

===============================================================================
*/
void func_rotating_touch(gentity_t* self, gentity_t* other, trace_t* trace)
{
	if (!other->client) // don't want to disintegrate items or weapons, etc...
	{
		return;
	}
	// yeah, this is a bit hacky...
	if (self->s.apos.trType != TR_STATIONARY && !(other->flags & FL_DISINTEGRATED)) // only damage if it's moving
	{
		// let G_Damage call the fx instead, beside, this way you can disintegrate a corpse this way
		G_Sound(other, G_SoundIndex("sound/effects/energy_crackle.wav"));
		G_Damage(other, self, self, nullptr, nullptr, 10000, DAMAGE_NO_KNOCKBACK, MOD_SNIPER);
	}
}

void func_rotating_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
#else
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

/*
===============================================================================

ROTATING

===============================================================================
*/

static void func_rotating_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
#endif
	if (self->s.apos.trType == TR_LINEAR)
	{
		self->s.apos.trType = TR_STATIONARY;
		// stop the sound if it stops moving
		self->s.loopSound = 0;
#ifdef SP_GAME
		// play stop sound too?
		if (VALIDSTRING(self->soundSet) == true)
		{
			G_AddEvent(self, EV_BMODEL_SOUND, CAS_GetBModelSound(self->soundSet, BMS_END));
		}
	}
	else
	{
		if (VALIDSTRING(self->soundSet) == true)
		{
			G_AddEvent(self, EV_BMODEL_SOUND, CAS_GetBModelSound(self->soundSet, BMS_START));
			self->s.loopSound = CAS_GetBModelSound(self->soundSet, BMS_MID);
			if (self->s.loopSound < 0)
			{
				self->s.loopSound = 0;
			}
		}
		self->s.apos.trType = TR_LINEAR;
	}
}

/*QUAKED func_rotating (0 .5 .8) ? START_ON TOUCH_KILL X_AXIS Y_AXIS x x PLAYER_USE INACTIVE
PLAYER_USE	Player can use it with the use button
TOUCH_KILL  Inflicts massive damage upon touching it, disitegrates bodies
INACTIVE	must be used by a target_activate before it can be used

You need to have an origin brush as part of this entity.  The center of that brush will be
the point around which it is rotated. It will rotate around the Z axis by default.  You can
check either the X_AXIS or Y_AXIS box to change that.

"model2"	.md3 model to also draw
"modelAngles" md3 model's angles <pitch yaw roll> (in addition to any rotation on the part of the brush entity itself)
"speed"		determines how fast it moves; default value is 100.
"dmg"		damage to inflict when blocked (2 default)
"color"		constantLight color
"light"		constantLight radius

MP maps also give it:
"spinangles"	how fast it turns around each axis <pitch yaw roll>, instead of speed and the axis flags; it turns from the
				start (unless it has a targetname)
"health"		it can be destroyed: it is a func_breakable as well ("material", "playfx", "numchunks"...), e.g. the
				asteroids of mp/siege_destroyer2
*/
extern void SP_func_breakable(gentity_t* self);
#else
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
#endif

void SP_func_rotating(gentity_t* ent)
{
	vec3_t spin_angles = { 0 };
#ifdef SP_GAME
	const qboolean has_spin_angles = G_SpawnVector("spinangles", "0 0 0", spin_angles);
#endif

	if (ent->health)
	{
		// MP: with health it is a breakable that turns (MP's SP_func_rotating does the same); the func_breakable
		// spawnflags mean other things, so it is made one without them
		const int map_flags = ent->spawnflags;
		ent->spawnflags = 0;
		SP_func_breakable(ent);
		ent->spawnflags = map_flags;

#ifdef SP_GAME
		if (has_spin_angles)
		{
#else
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
	ent->s.iModelScale = BG_ModelScaleToNet(ent->s.iModelScale);

	if (G_SpawnVector("spinangles", "0 0 0", spin_angles))
	{
#endif
			ent->speed = VectorLength(spin_angles);
		// set the axis of rotation
			VectorCopy(spin_angles, ent->s.apos.trDelta);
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
#ifdef SP_GAME
		ent->s.apos.trType = ent->targetname ? TR_STATIONARY : TR_LINEAR;

		VectorCopy(ent->s.origin, ent->s.pos.trBase);
		VectorCopy(ent->s.pos.trBase, ent->currentOrigin);
		VectorCopy(ent->s.apos.trBase, ent->currentAngles);
		if (ent->spawnflags & 2) //RADAR (MP)
		{
			ent->svFlags |= SVF_BROADCAST;
			ent->s.eFlags2 |= EF2_RADAROBJECT;
		}
		gi.linkentity(ent);
		return;
	}

	if (!ent->speed)
	{
		ent->speed = 100;
	}

	ent->s.apos.trType = TR_STATIONARY;
	if (ent->spawnflags & 1) // start on
	{
		ent->s.apos.trType = TR_LINEAR;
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
	if (has_spin_angles)
	{
		// MP: the turn around each axis, from the start unless something switches it on
		ent->speed = VectorLength(spin_angles);
		VectorCopy(spin_angles, ent->s.apos.trDelta);
		if (!ent->targetname)
		{
			ent->s.apos.trType = TR_LINEAR;
		}
	}

	if (!ent->damage)
	{
		ent->damage = 2;
	}

	gi.SetBrushModel(ent, ent->model);
	InitMover(ent);

	if (ent->targetname)
	{
		ent->e_UseFunc = useF_func_rotating_use;
	}

	VectorCopy(ent->s.origin, ent->s.pos.trBase);
	VectorCopy(ent->s.pos.trBase, ent->currentOrigin);
	VectorCopy(ent->s.apos.trBase, ent->currentAngles);
	if (ent->spawnflags & 2)
	{
		ent->e_TouchFunc = touchF_func_rotating_touch;
#else
	// MP: it turns from the start unless something targets it. An SP map (Missions) says it with START_ON, as SP's
	// SP_func_rotating - the fans of t3_hevil are named and START_ON: they stood still here, and the script that
	// switches them off started them.
	if (level.gametype == GT_SINGLE_PLAYER
		? !(ent->spawnflags & 1) && (VectorCompare(spin_angles, vec3_origin) || ent->targetname)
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
#endif
		G_SoundIndex("sound/effects/energy_crackle.wav");
	}
#ifdef SP_GAME
	if (ent->spawnflags & 2) //RADAR
	{
		//show up on Radar at close range and play impact sound when close...?  Range based on my size
		ent->speed = Distance(ent->absmin, ent->absmax) * 0.5f;
		ent->svFlags |= SVF_BROADCAST;
		ent->s.eFlags2 |= EF2_RADAROBJECT;
	}

	gi.linkentity(ent);
}

/*
===============================================================================

BOBBING

===============================================================================
*/

void func_bobbing_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	// Toggle our move state
	if (self->s.pos.trType == TR_SINE)
	{
		self->s.pos.trType = TR_INTERPOLATE;

		// Save off roughly where we were
		VectorCopy(self->currentOrigin, self->s.pos.trBase);
		// Store the current phase value so we know how to start up where we left off.
		self->radius = (level.time - self->s.pos.trTime) / static_cast<float>(self->s.pos.trDuration);
	}
	else
	{
		self->s.pos.trType = TR_SINE;

		// Set the time based on the saved phase value
		self->s.pos.trTime = level.time - self->s.pos.trDuration * self->radius;
		// Always make sure we are starting with a fresh base
		VectorCopy(self->s.origin, self->s.pos.trBase);
	}
}
#else
	else if (ent->spawnflags & 2) //RADAR
	{
		//show up on Radar at close range and play impact sound when close...?  Range based on my size
		ent->s.speed = Distance(ent->r.absmin, ent->r.absmax) * 0.5f;
		ent->s.eFlags |= EF_RADAROBJECT;
	}
	//make func_rotating toggle when used.
	ent->use = func_rotating_use;
}
#endif

/*QUAKED func_bobbing (0 .5 .8) ? X_AXIS Y_AXIS START_OFF x x x PLAYER_USE INACTIVE
PLAYER_USE	Player can use it with the use button
INACTIVE	must be used by a target_activate before it can be used

Normally bobs on the Z axis
"model2"	.md3 model to also draw
"modelAngles" md3 model's angles <pitch yaw roll> (in addition to any rotation on the part of the brush entity itself)
"height"	amplitude of bob (32 default)
"speed"		seconds to complete a bob cycle (4 default)
"phase"		the 0.0 to 1.0 offset in the cycle to start at
"dmg"		damage to inflict when blocked (2 default)
"color"		constantLight color
"light"		constantLight radius
"targetname" turns on/off when used
*/
void SP_func_bobbing(gentity_t* ent)
{
	float height = 0.0f;
	float phase = 0.0f;

	G_SpawnFloat("speed", "4", &ent->speed);
	G_SpawnFloat("height", "32", &height);
	G_SpawnInt("dmg", "2", &ent->damage);
	G_SpawnFloat("phase", "0", &phase);

	SHR_SetBrushModel(ent, ent->model);
	InitMover(ent);

	VectorCopy(ent->s.origin, ent->s.pos.trBase);
	VectorCopy(ent->s.origin, ent->SHR_currentOrigin);

#ifndef SP_GAME
	ent->s.pos.trDuration = ent->speed * 1000;
	ent->s.pos.trTime = ent->s.pos.trDuration * phase;
	ent->s.pos.trType = TR_SINE;
#endif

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

#ifdef SP_GAME
	ent->s.pos.trDuration = ent->speed * 1000;
	ent->s.pos.trTime = ent->s.pos.trDuration * phase;

	if (ent->spawnflags & 4) // start_off
	{
		ent->s.pos.trType = TR_INTERPOLATE;

		// Now use the phase to calculate where it should be at the start.
		ent->radius = phase;
		phase = sin(phase * M_PI * 2);
		VectorMA(ent->s.pos.trBase, phase, ent->s.pos.trDelta, ent->s.pos.trBase);

		if (ent->targetname)
		{
			ent->e_UseFunc = useF_func_bobbing_use;
		}
	}
	else
	{
		ent->s.pos.trType = TR_SINE;
	}
#endif
}

/*
===============================================================================

PENDULUM

===============================================================================
*/

/*QUAKED func_pendulum (0 .5 .8) ? x x x x x x PLAYER_USE INACTIVE
PLAYER_USE	Player can use it with the use button
INACTIVE	must be used by a target_activate before it can be used

You need to have an origin brush as part of this entity.
Pendulums always swing north / south on unrotated models.  Add an angles field to the model to allow rotation in other directions.
Pendulum frequency is a physical constant based on the length of the beam and gravity.
"model2"	.md3 model to also draw
"modelAngles" md3 model's angles <pitch yaw roll> (in addition to any rotation on the part of the brush entity itself)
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

	SHR_SetBrushModel(ent, ent->model);

	// find pendulum length
	float length = fabs(ent->SHR_mins[2]);
	if (length < 8)
	{
		length = 8;
	}

	const float freq = 1 / (M_PI * 2) * sqrt(SHR_CVAR(g_gravity).value / (3 * length));

	ent->s.pos.trDuration = 1000 / freq;

	InitMover(ent);

	VectorCopy(ent->s.origin, ent->s.pos.trBase);
	VectorCopy(ent->s.origin, ent->SHR_currentOrigin);

	VectorCopy(ent->s.angles, ent->s.apos.trBase);

	ent->s.apos.trDuration = 1000 / freq;
	ent->s.apos.trTime = ent->s.apos.trDuration * phase;
	ent->s.apos.trType = TR_SINE;

	ent->s.apos.trDelta[2] = speed;
}

#ifdef SP_GAME
/*
===============================================================================

WALL

===============================================================================
*/

/*
(2026-12-23) A wall that is switched on waits while a living player stands in it: he was held fast in it for good. It
comes (its picture, its contents, its area portal) as soon as he is out, looked at every 50 ms; until then others can go
through as well. Asked for its brushes, not for its box: a clip wall round a pillar has a box over the whole walkway. With
nobody in it, it comes at once as before; an NPC in it does not make it wait.
*/
static qboolean G_PlayerInWall(const gentity_t* wall)
{
	const gentity_t* pl = &g_entities[0];
	vec3_t mins = {}, maxs = {};
	trace_t tr;

	if (!pl->inuse || !pl->client || pl->health <= 0)
	{
		return qfalse;
	}
	VectorAdd(pl->client->ps.origin, pl->mins, mins);
	VectorAdd(pl->client->ps.origin, pl->maxs, maxs);
	if (!gi.EntityContact(mins, maxs, wall))
	{
		return qfalse;
	}
	// is it solid for him? (the wall is there just now, func_wall_comes)
	gi.trace(&tr, pl->client->ps.origin, pl->mins, pl->maxs, pl->client->ps.origin, pl->s.number, pl->clipmask,
		G2_NOCOLLIDE, 0);
	return tr.startsolid;
}

void func_wall_comes(gentity_t* self)
{
	//NOTE: reset the brush model because we need to get *all* the contents back
	//ent->contents |= CONTENTS_SOLID;
	gi.SetBrushModel(self, self->model);
	if (self->e_ThinkFunc == thinkF_NULL || self->e_ThinkFunc == thinkF_func_wall_comes) // (not a move of a script)
	{
		self->e_ThinkFunc = thinkF_NULL;
		if (G_PlayerInWall(self))
		{
			self->contents = 0;
			self->e_ThinkFunc = thinkF_func_wall_comes;
			self->nextthink = level.time + FRAMETIME / 2;
			return;
		}
	}
	self->svFlags &= ~SVF_NOCLIENT;
	self->s.eFlags &= ~EF_NODRAW;
	if (!(self->spawnflags & 1))
	{
		//START_OFF doesn't effect area portals
		gi.AdjustAreaPortalState(self, qfalse);
	}
}

//static -slc
void use_wall(gentity_t* ent, gentity_t* other, gentity_t* activator)
{
#else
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

/*
(2026-12-23) A wall that is switched on waits while a living player stands in it: he was held fast in it for good. It
comes (its picture, its contents, its area portal) as soon as he is out, looked at every 50 ms; until then others can go
through as well. Asked for its brushes, not for its box: a clip wall round a pillar has a box over the whole walkway. With
nobody in it, it comes at once as before; an NPC in it does not make it wait.
In the missions only.
*/
static qboolean G_PlayerInWall(const gentity_t* wall)
{
	for (int i = 0; i < level.maxclients; i++)
	{
		const gentity_t* pl = &g_entities[i];
		vec3_t mins = { 0 }, maxs = { 0 };
		trace_t tr = { 0 };

		if (!pl->inuse || !pl->client || pl->client->pers.connected != CON_CONNECTED || pl->health <= 0
			|| pl->client->sess.sessionTeam == TEAM_SPECTATOR || pl->client->tempSpectate >= level.time
			|| pl->client->ps.pm_type == PM_DEAD || pl->client->ps.pm_type == PM_SPECTATOR)
		{
			continue;
		}
		VectorAdd(pl->client->ps.origin, pl->r.mins, mins);
		VectorAdd(pl->client->ps.origin, pl->r.maxs, maxs);
		if (!trap->EntityContact(mins, maxs, (const sharedEntity_t*)wall, qfalse))
		{
			continue;
		}
		// is it solid for him? (the wall is there just now, func_wall_comes)
		trap->Trace(&tr, pl->client->ps.origin, pl->r.mins, pl->r.maxs, pl->client->ps.origin, i, pl->clipmask, qfalse, 0, 0);
		if (tr.startsolid)
		{
			return qtrue;
		}
	}
	return qfalse;
}

void func_wall_comes(gentity_t* self)
{
	//NOTE: reset the brush model because we need to get *all* the contents back
	trap->SetBrushModel((sharedEntity_t*)self, self->model);
	if (!self->think || self->think == func_wall_comes) // (not a move of a script)
	{
		self->think = NULL;
		if (level.gametype == GT_SINGLE_PLAYER && G_PlayerInWall(self))
		{
			self->r.contents = 0;
			self->think = func_wall_comes;
			self->nextthink = level.time + FRAMETIME / 2;
			return;
		}
	}
	self->r.svFlags &= ~SVF_NOCLIENT;
	self->s.eFlags &= ~EF_NODRAW;
	if (!(self->spawnflags & 1))
	{
		//START_OFF doesn't effect area portals
		trap->AdjustAreaPortalState((sharedEntity_t*)self, qfalse);
	}
}

//static -slc
static void use_wall(gentity_t* ent, gentity_t* other, gentity_t* activator)
{
#endif
	G_ActivateBehavior(ent, BSET_USE);

	// Not there so make it there
	//if (!(ent->contents & CONTENTS_SOLID))
	// Not there so make it there
	// (count is the on/off switch, as SP, 2026-12-22: the test was for CONTENTS_SOLID, which a wall of clip brushes only
	// does not have, so the use that takes such a wall away left it standing: t3_stamp, taspir2, t3_bounty, md_rt ...)
	if (!ent->count) // off
	{
		ent->count = 1;
		func_wall_comes(ent);
	}
#ifdef SP_GAME
	else if (ent->e_ThinkFunc == thinkF_func_wall_comes)
	{
		// switched off again before it came: it stays away (its area portal is still open)
		ent->e_ThinkFunc = thinkF_NULL;
		ent->nextthink = -1;
		ent->count = 0; // off
	}
#else
	else if (ent->think == func_wall_comes)
	{
		// switched off again before it came: it stays away (its area portal is still open)
		ent->think = NULL;
		ent->nextthink = 0;
		ent->count = 0; // off
	}
#endif
	// Make it go away
	else
	{
		//NOTE: MUST do this BEFORE clearing contents, or you may not open the area portal!!!
		if (!(ent->spawnflags & 1))
		{
			//START_OFF doesn't effect area portals
			SHR_AdjustAreaPortalState(ent, qtrue);
		}
		ent->SHR_contents = 0;
		ent->SHR_svFlags |= SVF_NOCLIENT;
		ent->s.eFlags |= EF_NODRAW;
		ent->count = 0; // off
	}
}

#ifdef SP_GAME
constexpr auto FUNC_WALL_OFF = 1;
constexpr auto FUNC_WALL_ANIM = 2;
#else
#define FUNC_WALL_OFF	1
#endif

/*QUAKED func_wall (0 .5 .8) ? START_OFF AUTOANIMATE x x x x PLAYER_USE INACTIVE
PLAYER_USE	Player can use it with the use button
INACTIVE	must be used by a target_activate before it can be used

A bmodel that just sits there, doing nothing.  Can be used for conditional walls and models.
"model2"	.md3 model to also draw
"modelAngles" md3 model's angles <pitch yaw roll> (in addition to any rotation on the part of the brush entity itself)
"color"		constantLight color
"light"		constantLight radius

START_OFF - the wall will not be there
AUTOANIMATE - if a model is used it will animate
*/
void SP_func_wall(gentity_t* ent)
{
	SHR_SetBrushModel(ent, ent->model);

	VectorCopy(ent->s.origin, ent->pos1);
	VectorCopy(ent->s.origin, ent->pos2);

	InitMover(ent);
	VectorCopy(ent->s.origin, ent->s.pos.trBase);
	VectorCopy(ent->s.origin, ent->SHR_currentOrigin);

	// count is used as an on/off switch (start it on)
	ent->count = 1;

	// it must be START_OFF
	if (ent->spawnflags & FUNC_WALL_OFF)
	{
#ifdef SP_GAME
		ent->spawnContents = ent->contents;
#endif
		ent->SHR_contents = 0;
		ent->SHR_svFlags |= SVF_NOCLIENT;
		ent->s.eFlags |= EF_NODRAW;
		// turn it off
		ent->count = 0;
	}

#ifdef SP_GAME
	if (!(ent->spawnflags & FUNC_WALL_ANIM))
	{
		ent->s.eFlags |= EF_ANIM_ALLFAST;
	}
	ent->e_UseFunc = useF_use_wall;
#else
	ent->use = use_wall;
#endif

	SHR_LinkEntity(ent);
}

#ifdef SP_GAME
void security_panel_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	if (!activator)
	{
		return;
	}
	if (INV_SecurityKeyCheck(activator, self->message))
	{
		//congrats!
		gi.SendServerCommand(0, "cp @SP_INGAME_SECURITY_KEY_UNLOCKEDDOOR");
		//use targets
		G_UseTargets(self, activator);
		//take key
		INV_SecurityKeyTake(activator, self->message);
		if (activator->ghoul2.size())
		{
			gi.G2API_SetSurfaceOnOff(&activator->ghoul2[activator->playerModel], "l_arm_key", 0x00000002);
		}
		//FIXME: maybe set frame on me to have key sticking out?
		//self->s.frame = 1;
		//play sound
		G_Sound(self, self->soundPos2);
		//unusable
		self->e_UseFunc = useF_NULL;
	}
	else
	{
		//failure sound/display
		if (activator->message)
		{
			//have a key, just the wrong one
			gi.SendServerCommand(0, "cp @SP_INGAME_INCORRECT_KEY");
		}
		else
		{
			//don't have a key at all
			gi.SendServerCommand(0, "cp @SP_INGAME_NEED_SECURITY_KEY");
		}
		G_UseTargets2(self, activator, self->target2);
		//FIXME: change display?  Maybe shader animmap change?
		//play sound
		G_Sound(self, self->soundPos1);
	}
}

/*QUAKED misc_security_panel (0 .5 .8) (-8 -8 -8) (8 8 8) x x x x x x x INACTIVE
model="models/map_objects/kejim/sec_panel.md3"
  A model that just sits there and opens when a player uses it and has right key

INACTIVE - Start off, has to be activated to be usable

"message"	name of the key player must have
"target"	thing to use when successfully opened
"target2"	thing to use when player uses the panel without the key
*/
void SP_misc_security_panel(gentity_t* self)
{
	self->s.modelindex = G_ModelIndex("models/map_objects/kejim/sec_panel.md3");
	self->soundPos1 = G_SoundIndex("sound/movers/sec_panel_fail.mp3");
	self->soundPos2 = G_SoundIndex("sound/movers/sec_panel_pass.mp3");
	G_SetOrigin(self, self->s.origin);
	G_SetAngles(self, self->s.angles);
	VectorSet(self->mins, -8, -8, -8);
	VectorSet(self->maxs, 8, 8, 8);
	self->contents = CONTENTS_SOLID;
	gi.linkentity(self);

	//NOTE: self->message is the key
	self->svFlags |= SVF_PLAYER_USABLE;
	if (self->spawnflags & 128)
	{
		self->svFlags |= SVF_INACTIVE;
	}
	self->e_UseFunc = useF_security_panel_use;
}
#endif
