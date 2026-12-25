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

#include "cgame/cgi_names.h"

#ifdef SP_GAME
// cg_predict.c -- this file generates cg.predictedPlayerState by either
// interpolating between snapshots from the server or locally predicting
// ahead the client's movement

// this line must stay at top so the whole PCH thing works...
#include "cgame/cg_headers.h"

#include "cgame/cg_media.h"

#include "game/g_vehicles.h"

static pmove_t cg_pmove;
#else
// cg_predict.c -- this file generates cg.predictedPlayerState by either
// interpolating between snapshots from the server or locally predicting
// ahead the client's movement.
// It also handles local physics interaction, like fragments bouncing off walls

#include "cgame/cg_local.h"
#include "qcommon/q_turnedbox.h"

static pmove_t cg_pmove;

// the local player's bbox half width from the last prediction (creature classes are wider): cg_view.c aim camera
float CG_PredictedHalfWidth(void)
{
	return cg_pmove.maxs[0] > 0.0f ? cg_pmove.maxs[0] : 15.0f;
}
#endif

static int cg_numSolidEntities;
static centity_t* cg_solidEntities[MAX_ENTITIES_IN_SNAPSHOT];

#ifdef SP_GAME
/*
====================
CG_BuildSolidList

When a new cg.snap has been set, this function builds a sublist
of the entities that are actually solid, to make for more
efficient collision detection
====================
*/
void CG_BuildSolidList()
{
	int i = 0;
	centity_t* cent = nullptr;

	cg_numSolidEntities = 0;

	if (!cg.snap)
	{
		return;
	}

	for (i = 0; i < cg.snap->numEntities; i++)
	{
		if (cg.snap->entities[i].number < ENTITYNUM_WORLD)
		{
			cent = &cg_entities[cg.snap->entities[i].number];

			if (cent->gent != nullptr && cent->gent->s.solid)
			{
#else
static int cg_numTriggerEntities;
static centity_t* cg_triggerEntities[MAX_ENTITIES_IN_SNAPSHOT];

//is this client piloting this veh?
static QINLINE qboolean CG_Piloting(const int veh_num)
{
	if (!veh_num)
	{
		return qfalse;
	}

	const centity_t* veh = &cg_entities[veh_num];

	if (veh->currentState.owner != cg.predictedPlayerState.clientNum)
	{
		//the owner should be the current pilot
		return qfalse;
	}

	return qtrue;
}

/*
====================
CG_BuildSolidList

When a new cg.snap has been set, this function builds a sublist
of the entities that are actually solid, to make for more
efficient collision detection
====================
*/
void CG_BuildSolidList(void)
{
	int i = 0;
	centity_t* cent = NULL;
	snapshot_t* snap = NULL;

	cg_numSolidEntities = 0;
	cg_numTriggerEntities = 0;

	if (cg.nextSnap && !cg.nextFrameTeleport && !cg.thisFrameTeleport)
	{
		snap = cg.nextSnap;
	}
	else
	{
		snap = cg.snap;
	}

	for (i = 0; i < snap->numEntities; i++)
	{
		cent = &cg_entities[snap->entities[i].number];
		const entityState_t* ent = &cent->currentState;

		if (ent->eType == ET_ITEM || ent->eType == ET_PUSH_TRIGGER || ent->eType == ET_TELEPORT_TRIGGER)
		{
			cg_triggerEntities[cg_numTriggerEntities] = cent;
			cg_numTriggerEntities++;
			continue;
		}

		if (cent->nextState.solid)
		{
#endif
				cg_solidEntities[cg_numSolidEntities] = cent;
				cg_numSolidEntities++;
			}
		}

#ifndef SP_GAME
	//rww - Horrible, terrible, awful hack.
	//We don't send your client entity from the server,
	//so it isn't added into the solid list from the snapshot,
	//and in addition, it has no solid data. So we will force
	//adding it in based on a hardcoded player bbox size.
	//This will cause issues if the player box size is ever
	//changed..
	if (cg_numSolidEntities < MAX_ENTITIES_IN_SNAPSHOT)
	{
		const vec3_t playerMins = { -15, -15, DEFAULT_MINS_2 };
		const vec3_t playerMaxs = { 15, 15, DEFAULT_MAXS_2 };

		int i1 = playerMaxs[0];
		if (i1 < 1)
			i1 = 1;
		if (i1 > 255)
			i1 = 255;

		// z is not symetric
		int j = -playerMins[2];
		if (j < 1)
			j = 1;
		if (j > 255)
			j = 255;

		// and z playerMaxs can be negative...
		int k = playerMaxs[2] + 32;
		if (k < 1)
			k = 1;
		if (k > 255)
			k = 255;

		cg_solidEntities[cg_numSolidEntities] = &cg_entities[cg.predictedPlayerState.clientNum];
		cg_solidEntities[cg_numSolidEntities]->currentState.solid = k << 16 | j << 8 | i1;

		cg_numSolidEntities++;
#endif
	}

	float dsquared = /*RMG_distancecull.value*/5000 + 500;
	dsquared *= dsquared;

	for (i = 0; i < cg_numpermanents; i++)
	{
		vec3_t difference = { 0 };
		cent = cg_permanents[i];
#ifdef SP_GAME
		VectorSubtract(cent->lerpOrigin, cg.snap->ps.origin, difference);
#else
		VectorSubtract(cent->lerpOrigin, snap->ps.origin, difference);
#endif
		if (cent->currentState.eType == ET_TERRAIN ||
			difference[0] * difference[0] + difference[1] * difference[1] + difference[2] * difference[2] <= dsquared)
		{
			cent->currentValid = qtrue;
#ifdef SP_GAME
			if (cent->nextState && cent->nextState->solid)
			{
#else
			if (cent->nextState.solid)
			{
#endif
				cg_solidEntities[cg_numSolidEntities] = cent;
				cg_numSolidEntities++;
			}
		}
		else
		{
			cent->currentValid = qfalse;
		}
	}
}

#ifdef SP_GAME
/*
====================
CG_ClipMoveToEntities

====================
*/
static void CG_ClipMoveToEntities(const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end,
	const int skipNumber, const int mask, trace_t* tr)
{
	trace_t trace;
	clipHandle_t cmodel = 0;
	vec3_t bmins{}, bmaxs{};
#else
static QINLINE qboolean CG_VehicleClipCheck(const centity_t* ignored, const trace_t* trace)
{
	if (!trace || trace->entityNum < 0 || trace->entityNum >= ENTITYNUM_WORLD)
	{
		//it's alright then
		return qtrue;
	}

	if (ignored->currentState.eType != ET_PLAYER &&
		ignored->currentState.eType != ET_NPC)
	{
		//can't possibly be valid then
		return qtrue;
	}

	if (ignored->currentState.m_iVehicleNum)
	{
		//see if the ignore ent is a vehicle/rider - if so, see if the ent we supposedly hit is a vehicle/rider.
		//if they belong to each other, we don't want to collide them.
		const centity_t* otherguy = &cg_entities[trace->entityNum];

		if (otherguy->currentState.eType != ET_PLAYER &&
			otherguy->currentState.eType != ET_NPC)
		{
			//can't possibly be valid then
			return qtrue;
		}

		if (otherguy->currentState.m_iVehicleNum)
		{
			//alright, both of these are either a vehicle or a player who is on a vehicle
			int index = 0;

			if (ignored->currentState.eType == ET_PLAYER
				|| ignored->currentState.eType == ET_NPC && ignored->currentState.NPC_class != CLASS_VEHICLE)
			{
				//must be a player or NPC riding a vehicle
				index = ignored->currentState.m_iVehicleNum;
			}
			else
			{
				//a vehicle
				index = ignored->currentState.m_iVehicleNum - 1;
			}

			if (index == otherguy->currentState.number)
			{
				//this means we're riding or being ridden by this guy, so don't collide
				return qfalse;
			}
			//see if I'm hitting one of my own passengers
			if (otherguy->currentState.eType == ET_PLAYER
				|| otherguy->currentState.eType == ET_NPC && otherguy->currentState.NPC_class != CLASS_VEHICLE)
			{
				//must be a player or NPC riding a vehicle
				if (otherguy->currentState.m_iVehicleNum == ignored->currentState.number)
				{
					//this means we're other guy is riding the ignored ent
					return qfalse;
				}
			}
		}
	}

	return qtrue;
}

/*
====================
CG_ClipMoveToEntities

====================
*/
extern void bg_vehicle_adjust_b_box_for_orientation(const Vehicle_t* veh, vec3_t origin, vec3_t mins, vec3_t maxs,
	int clientNum, int tracemask,
	void (*local_trace)(trace_t* results, const vec3_t start,
		const vec3_t minimum_mins,
		const vec3_t maximum_maxs, const vec3_t end,
		int passEntityNum,
		int content_mask)); // bg_pmove.c

// Read the actual bounds of a turned physics crate from the fields packed by the server.
static qboolean CG_ThingBox(const entityState_t* s, vec3_t bmins, vec3_t bmaxs)
{
	if (s->eType != ET_GENERAL || s->origin2[0] >= s->angles2[0] || s->origin2[1] >= s->angles2[1]
		|| s->origin2[2] >= s->angles2[2])
	{
		return qfalse;
	}
	int x = (int)s->angles2[0];
	int zd = (int)-s->origin2[2];
	int zu = (int)(s->angles2[2] + 32);
	x = x < 1 ? 1 : x > 255 ? 255 : x;
	zd = zd < 1 ? 1 : zd > 255 ? 255 : zd;
	zu = zu < 1 ? 1 : zu > 255 ? 255 : zu;
	if ((zu << 16 | zd << 8 | x) != s->solid && (zu << 16 | zd << 8 | (x - 1)) != s->solid)
	{
		return qfalse;
	}
	VectorCopy(s->origin2, bmins);
	VectorCopy(s->angles2, bmaxs);
	return qtrue;
}

static void CG_ClipMoveToEntities(const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end,
	int skipNumber, int mask, trace_t* tr, qboolean g2_check)
{
	int i = 0, x = 0, zd = 0, zu = 0;
	trace_t trace = { 0 }, old_trace = { 0 };
	entityState_t* ent = NULL;
	clipHandle_t cmodel = 0;
	vec3_t bmins = { 0 }, bmaxs = { 0 };
	centity_t* cent = NULL;
	centity_t* ignored = NULL;

	if (skipNumber != -1 && skipNumber != ENTITYNUM_NONE)
	{
		ignored = &cg_entities[skipNumber];
	}
#endif

	// the box the whole move sweeps through (plus a unit): an entity box outside it can't be hit or started
	// in, so its box trace is skipped - same result, much cheaper with many NPCs (effects trace every frame).
	// cg_traceCull 0 = test every entity as before.
	vec3_t sweepMins = { 0 }, sweepMaxs = { 0 };
	for (int k = 0; k < 3; k++)
	{
		sweepMins[k] = (start[k] < end[k] ? start[k] : end[k]) + (mins ? mins[k] : 0.0f) - 1.0f;
		sweepMaxs[k] = (start[k] > end[k] ? start[k] : end[k]) + (maxs ? maxs[k] : 0.0f) + 1.0f;
	}
#ifdef SP_GAME
	const bool cull = cg_traceCull.integer != 0;

	for (int i = 0; i < cg_numSolidEntities; i++)
	{
		vec3_t angles = {};
		vec3_t origin = {};
		const centity_t* cent = cg_solidEntities[i];
		const entityState_t* ent = &cent->currentState;

		if (ent->number == skipNumber)
		{
			continue;
		}

		if (ent->eType == ET_PUSH_TRIGGER)
		{
			continue;
		}
		if (ent->eType == ET_TELEPORT_TRIGGER)
		{
			continue;
		}

		if (ent->solid == SOLID_BMODEL)
		{
			// special value for bmodel
			cmodel = cgi_CM_InlineModel(ent->modelindex);
			VectorCopy(cent->lerpAngles, angles);

			//Hmm... this would cause traces against brush movers to snap at 20fps (as with the third person camera)...
			//Let's use the lerpOrigin for now and see if it breaks anything...
			//EvaluateTrajectory( &cent->currentState.pos, cg.snap->serverTime, origin );
			VectorCopy(cent->lerpOrigin, origin);
		}
		else
		{
			// encoded bbox
			const int x = ent->solid & 255;
			const int zd = ent->solid >> 8 & 255;
			const int zu = (ent->solid >> 16 & 255) - 32;
#else
	const qboolean cull = cg_traceCull.integer ? qtrue : qfalse;

	for (i = 0; i < cg_numSolidEntities; i++)
	{
		vec3_t angles = { 0 };
		vec3_t origin = { 0 };
		turnedBox_t turned;
		qboolean is_turned = qfalse;
		cent = cg_solidEntities[i];
		ent = &cent->currentState;

		if (ent->number == skipNumber)
		{
			continue;
		}

		if (ent->number > MAX_CLIENTS
			&& ent->eType != ET_NPC
			&& (ent->genericenemyindex - MAX_GENTITIES == cg.predictedPlayerState.clientNum || ent->genericenemyindex -
				MAX_GENTITIES == cg.predictedVehicleState.clientNum))
		{
			//rww - method of keeping objects from colliding in client-prediction (in case of ownership)
			continue;
		}

		if (ent->solid == SOLID_BMODEL)
		{
			// special value for bmodel
			cmodel = trap->CM_InlineModel(ent->modelIndex);
			VectorCopy(cent->lerpAngles, angles);
			BG_EvaluateTrajectory(&cent->currentState.pos, cg.physicsTime, origin);
		}
		else
		{
			// encoded bbox
			x = ent->solid & 255;
			zd = ent->solid >> 8 & 255;
			zu = (ent->solid >> 16 & 255) - 32;
#endif

			bmins[0] = bmins[1] = -x;
			bmaxs[0] = bmaxs[1] = x;
			bmins[2] = -zd;
			bmaxs[2] = zu;
#ifndef SP_GAME
			if (CG_ThingBox(ent, bmins, bmaxs))
			{
				is_turned = TB_Make(&turned, cent->lerpOrigin, bmins, bmaxs, ent->userVec1, ent->userVec2);
			}

			if (ent->eType == ET_NPC && ent->NPC_class == CLASS_VEHICLE &&
				cent->m_pVehicle)
			{
				//try to dynamically adjust his bbox dynamically, if possible
				float* old = cent->m_pVehicle->m_vOrientation;
				cent->m_pVehicle->m_vOrientation = &cent->lerpAngles[0];
				bg_vehicle_adjust_b_box_for_orientation(cent->m_pVehicle, cent->lerpOrigin, bmins, bmaxs,
					cent->currentState.number, MASK_PLAYERSOLID, NULL);
				cent->m_pVehicle->m_vOrientation = old;
			}
#endif

			if (cull)
			{
				const float* o = cent->lerpOrigin;
				if (o[0] + bmaxs[0] < sweepMins[0] || o[0] + bmins[0] > sweepMaxs[0]
					|| o[1] + bmaxs[1] < sweepMins[1] || o[1] + bmins[1] > sweepMaxs[1]
					|| o[2] + bmaxs[2] < sweepMins[2] || o[2] + bmins[2] > sweepMaxs[2])
				{
					continue;
				}
			}

#ifdef SP_GAME
			cmodel = cgi_CM_TempBoxModel(bmins, bmaxs); //, cent->gent->contents );
#else
			cmodel = trap->CM_TempModel(bmins, bmaxs, 0);
#endif
			VectorCopy(vec3_origin, angles);
			VectorCopy(cent->lerpOrigin, origin);
		}

#ifdef SP_GAME
		cgi_CM_TransformedBoxTrace(&trace, start, end,
			mins, maxs, cmodel, mask, origin, angles);
#else
		const int box_mask = mask & CONTENTS_THINGBOX && ent->solid != SOLID_BMODEL && ent->eType == ET_GENERAL
			? mask | CONTENTS_BODY : mask;
		if (is_turned)
		{
			memset(&trace, 0, sizeof trace);
			TB_Trace(&trace, start, end, mins ? mins : vec3_origin, maxs ? maxs : vec3_origin,
				&turned, CONTENTS_BODY, box_mask);
		}
		else
		{
			trap->CM_TransformedTrace(&trace, start, end, mins, maxs, cmodel, box_mask, origin, angles, 0);
		}
		trace.entityNum = trace.fraction != 1.0 ? ent->number : ENTITYNUM_NONE;

		if (g2_check || ignored && ignored->currentState.m_iVehicleNum)
		{
			//keep these older variables around for a bit, incase we need to replace them in the Ghoul2 Collision check
			//or in the vehicle owner trace check
			old_trace = *tr;
		}
#endif

		if (trace.allsolid || trace.fraction < tr->fraction)
		{
			trace.entityNum = ent->number;
			*tr = trace;
		}
		else if (trace.startsolid)
		{
			tr->startsolid = qtrue;

#ifdef SP_GAME
		}
		if (tr->allsolid)
		{
			return;
		}
	}
}
#else
			//rww 12-02-02
			tr->entityNum = trace.entityNum = ent->number;
		}
		if (tr->allsolid)
		{
			if (ignored && ignored->currentState.m_iVehicleNum)
			{
				trace.entityNum = ent->number;
				if (CG_VehicleClipCheck(ignored, &trace))
				{
					//this isn't our vehicle, we're really stuck
					return;
				}
				//it's alright, keep going
				trace = old_trace;
				*tr = trace;
			}
			else
			{
				return;
			}
		}

		if (g2_check)
		{
			if (trace.entityNum == ent->number && cent->ghoul2)
			{
				CG_G2TraceCollide(&trace, mins, maxs, start, end);

				if (trace.entityNum == ENTITYNUM_NONE)
				{
					//g2 trace failed, so put it back where it was.
					trace = old_trace;
					*tr = trace;
				}
			}
		}

		if (ignored && ignored->currentState.m_iVehicleNum)
		{
			//see if this is the vehicle we hit
			centity_t* hit = &cg_entities[trace.entityNum];
			if (!CG_VehicleClipCheck(ignored, &trace))
			{
				//looks like it
				trace = old_trace;
				*tr = trace;
			}
			else if (hit->currentState.eType == ET_MISSILE &&
				hit->currentState.owner == ignored->currentState.number)
			{
				//hack, don't hit own missiles
				trace = old_trace;
				*tr = trace;
			}
		}
	}
}

void CG_TraceItem(trace_t* result, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end,
	const int skip_number)
{
	trace_t tr = { 0 };
	vec3_t local_mins = { 0 }, local_maxs = { 0 };

	VectorSet(local_mins, -8, -8, -0);
	VectorSet(local_maxs, 8, 8, 16);

	trap->CM_Trace(&tr, start, end, mins, maxs, 0, CONTENTS_SOLID, 0);
	tr.entityNum = tr.fraction == 1.0f ? ENTITYNUM_NONE : ENTITYNUM_WORLD;

	for (int i = 0; i < cg_numTriggerEntities; i++)
	{
		const centity_t* cent = cg_triggerEntities[i];
		const entityState_t* ent = &cent->currentState;
		const gitem_t* item = &bg_itemlist[ent->modelIndex];
		vec3_t item_mins = { 0 }, item_maxs = { 0 };

		if (ent->number == skip_number)
		{
			continue;
		}

		if (ent->eType != ET_ITEM)
		{
			continue;
		}

		if (item->giType != IT_WEAPON)
		{
			continue;
		}

		VectorAdd(local_mins, ent->origin, item_mins);
		VectorAdd(local_maxs, ent->origin, item_maxs);
		const clipHandle_t cmodel = trap->CM_TempModel(item_mins, item_maxs, 0);
		trap->CM_Trace(&tr, start, end, mins, maxs, cmodel, -1, 0);

		if (tr.fraction < 1.0f)
		{
			tr.entityNum = ent->number;
			break;
		}
	}

	*result = tr;
}
#endif

/*
================
CG_Trace
================
*/
void CG_Trace(trace_t* result, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end,
	const int skip_number, const
	int mask)
{
#ifdef SP_GAME
	trace_t t;

	cgi_CM_BoxTrace(&t, start, end, mins, maxs, 0, mask);
#else
	trace_t t = { 0 };

	trap->CM_Trace(&t, start, end, mins, maxs, 0, mask, 0);
#endif
	t.entityNum = t.fraction != 1.0 ? ENTITYNUM_WORLD : ENTITYNUM_NONE;
	// check all other solid models
#ifdef SP_GAME
	CG_ClipMoveToEntities(start, mins, maxs, end, skip_number, mask, &t);

	*result = t;
}

/*
================
CG_PointContents
================
*/

#define USE_SV_PNT_CONTENTS (1)

#if USE_SV_PNT_CONTENTS
int CG_PointContents(const vec3_t point, const int passEntityNum)
{
	return gi.pointcontents(point, passEntityNum);
}
#else
int	CG_PointContents(const vec3_t point, int passEntityNum) {
	int			i;
	entityState_t* ent;
	centity_t* cent;
	clipHandle_t cmodel;
	int			contents;

	contents = cgi_CM_PointContents(point, 0);

	for (i = 0; i < cg_numSolidEntities; i++) {
		cent = cg_solidEntities[i];

		ent = &cent->currentState;

		if (ent->number == passEntityNum) {
			continue;
		}

		if (ent->solid != SOLID_BMODEL) { // special value for bmodel
			continue;
		}

		cmodel = cgi_CM_InlineModel(ent->modelindex);
		if (!cmodel) {
			continue;
		}

		contents |= cgi_CM_TransformedPointContents(point, cmodel, ent->origin, ent->angles);
	}

	return contents;
}
#endif

void CG_SetClientViewAngles(vec3_t angles, const qboolean override_view_ent)
{
	if (cg.snap->ps.viewEntity <= 0 || cg.snap->ps.viewEntity >= ENTITYNUM_WORLD || override_view_ent)
	{
		//don't clamp angles when looking through a viewEntity
		for (int i = 0; i < 3; i++)
		{
			cg.predictedPlayerState.viewangles[i] = angles[i];
			cg.predictedPlayerState.delta_angles[i] = 0;
			cg.snap->ps.viewangles[i] = angles[i];
			cg.snap->ps.delta_angles[i] = 0;
			g_entities[0].client->pers.cmd_angles[i] = ANGLE2SHORT(angles[i]);
		}
		cgi_SetUserCmdAngles(angles[PITCH], angles[YAW], angles[ROLL]);
	}
}

extern qboolean PM_AdjustAnglesToGripper(gentity_t* gent, usercmd_t* cmd);
extern qboolean PM_AdjustAnglesForSpinningFlip(gentity_t* ent, usercmd_t* ucmd, qboolean angles_only);
extern qboolean G_CheckClampUcmd(gentity_t* ent, usercmd_t* ucmd);
extern Vehicle_t* G_IsRidingVehicle(const gentity_t* pEnt);

// Meditating (the meditate anims, not their ends - as CG_MeditateCameraOrbit): the game holds the view (PM_LockAngles),
// but the mouse input must not be reset to the held angles, or CG_MeditateCameraOrbit (cg_view.cpp) never sees the
// mouse move and the third person camera can't orbit (MP doesn't reset it either). CG_MeditateCameraOrbit uses this too:
// the game's state, a snapshot ahead of cg.predictedPlayerState - with the snapshot's anim the orbit was read from the
// mouse input for a frame or two after it had been reset to the held angles here, and the camera snapped back behind
// the player instead of swinging back (Jace 2026-10-29)
qboolean CG_PlayerMeditating()
{
	if (!g_entities[0].inuse || !g_entities[0].client || g_entities[0].client->ps.stats[STAT_HEALTH] <= 0)
	{
		return qfalse;
	}
	const int anim = g_entities[0].client->ps.legsAnim;
	return anim == BOTH_MEDITATE || anim == BOTH_MEDITATE1 || anim == BOTH_MEDITATE_SABER ? qtrue : qfalse;
}

static qboolean CG_CheckModifyUCmd(usercmd_t* cmd, vec3_t viewangles)
{
	qboolean overrid_angles = qfalse;

	if (cg.snap->ps.viewEntity > 0 && cg.snap->ps.viewEntity < ENTITYNUM_WORLD)
	{
		//controlling something else
		memset(cmd, 0, sizeof(usercmd_t));
		VectorCopy(g_entities[0].pos4, viewangles);
		overrid_angles = qtrue;
	}
	else if (G_IsRidingVehicle(&g_entities[0]))
	{
		overrid_angles = qtrue;
	}

	if (g_entities[0].inuse && g_entities[0].client)
	{
		if (!PM_AdjustAnglesToGripper(&g_entities[0], cmd))
		{
			if (PM_AdjustAnglesForSpinningFlip(&g_entities[0], cmd, qtrue))
			{
				CG_SetClientViewAngles(g_entities[0].client->ps.viewangles, qfalse);
				if (viewangles)
				{
					VectorCopy(g_entities[0].client->ps.viewangles, viewangles);
					overrid_angles = qtrue;
				}
			}
		}
		else
		{
			CG_SetClientViewAngles(g_entities[0].client->ps.viewangles, qfalse);
			if (viewangles)
			{
				VectorCopy(g_entities[0].client->ps.viewangles, viewangles);
				overrid_angles = qtrue;
			}
		}
		if (G_CheckClampUcmd(&g_entities[0], cmd))
		{
			if (!CG_PlayerMeditating()) // meditating: the view is held, the mouse is left for the camera orbit
			{
				CG_SetClientViewAngles(g_entities[0].client->ps.viewangles, qfalse);
			}
			if (viewangles)
			{
				VectorCopy(g_entities[0].client->ps.viewangles, viewangles);
				overrid_angles = qtrue;
			}
		}
	}
	return overrid_angles;
}

qboolean CG_OnMovingPlat(const playerState_t* ps)
{
	if (ps->groundEntityNum != ENTITYNUM_NONE)
	{
		const entityState_t* es = &cg_entities[ps->groundEntityNum].currentState;
		if (es->eType == ET_MOVER)
		{
			//on a mover
			if (es->pos.trType != TR_STATIONARY)
			{
				if (es->pos.trType != TR_LINEAR_STOP && es->pos.trType != TR_NONLINEAR_STOP)
				{
					//a constant mover
					if (!VectorCompare(vec3_origin, es->pos.trDelta))
					{
						//is moving
						return qtrue;
					}
				}
				else
				{
					//a linear-stop mover
					if (es->pos.trTime + es->pos.trDuration > cg.time)
					{
						//still moving
						return qtrue;
					}
				}
			}
		}
	}
	return qfalse;
}
#else
	CG_ClipMoveToEntities(start, mins, maxs, end, skip_number, mask, &t, qfalse);

	*result = t;
}

/*
================
CG_G2Trace
================
*/
void CG_G2Trace(trace_t* result, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end,
	const int skip_number, const int mask)
{
	trace_t t = { 0 };

	trap->CM_Trace(&t, start, end, mins, maxs, 0, mask, 0);
	t.entityNum = t.fraction != 1.0 ? ENTITYNUM_WORLD : ENTITYNUM_NONE;
	// check all other solid models
	CG_ClipMoveToEntities(start, mins, maxs, end, skip_number, mask, &t, qtrue);

	*result = t;
}

/*
================
CG_PointContents
================
*/
int CG_PointContents(const vec3_t point, const int passEntityNum)
{
	int contents = trap->CM_PointContents(point, 0);

	for (int i = 0; i < cg_numSolidEntities; i++)
	{
		const centity_t* cent = cg_solidEntities[i];

		const entityState_t* ent = &cent->currentState;

		if (ent->number == passEntityNum)
		{
			continue;
		}

		if (ent->solid != SOLID_BMODEL)
		{
			// special value for bmodel
			continue;
		}

		const clipHandle_t cmodel = trap->CM_InlineModel(ent->modelIndex);
		if (!cmodel)
		{
			continue;
		}

		contents |= trap->CM_TransformedPointContents(point, cmodel, cent->lerpOrigin, cent->lerpAngles);
	}

	return contents;
}
#endif

/*
========================
CG_InterpolatePlayerState

Generates cg.predictedPlayerState by interpolating between
cg.snap->player_state and cg.nextFrame->player_state
========================
*/
static void CG_InterpolatePlayerState(const qboolean grab_angles)
{
#ifdef SP_GAME
	int i = 0;
	vec3_t old_org = {};
#endif

	playerState_t* out = &cg.predictedPlayerState;
	const snapshot_t* prev = cg.snap;
	const snapshot_t* next = cg.nextSnap;

#ifdef SP_GAME
	VectorCopy(out->origin, old_org);
	*out = cg.snap->ps;
	bool lerp_view = !grab_angles;
#else
	*out = cg.snap->ps;
#endif

	// if we are still allowing local input, short circuit the view angles
	if (grab_angles)
	{
		usercmd_t cmd = { 0 };

		const int cmd_num = cgi_GetCurrentCmdNumber();
		cgi_GetUserCmd(cmd_num, &cmd);

#ifdef SP_GAME
		const qboolean skip = CG_CheckModifyUCmd(&cmd, out->viewangles);

		if (!skip)
		{
			//NULL so that it doesn't execute a block of code that must be run from game
			PM_UpdateViewAngles(out->saberAnimLevel, out, &cmd, nullptr);
		}
		else if (out->m_iVehicleNum && VectorCompare(out->viewangles, prev->ps.viewangles))
		{
			// (2026-12-14) riding: the view angles come from the game, one snapshot at a time - interpolated below like the
			// origin (the vehicle camera follows them and turned in 50 ms steps, 3..6 degrees at a time in a turn)
			lerp_view = true;
		}
	}

	// if the next frame is a teleport, we can't lerp to it
	if (cg.nextFrameTeleport)
	{
		return;
	}

	if (!(!next || next->serverTime <= prev->serverTime))
	{
#else
		PM_UpdateViewAngles(out->fd.saberAnimLevel, out, &cmd);
	}

	// if the next frame is a teleport, we can't lerp to it
	if (cg.nextFrameTeleport)
	{
		return;
	}

	if (!next || next->serverTime <= prev->serverTime)
	{
		return;
	}
#endif
		const float f = (float)(cg.time - prev->serverTime) / (next->serverTime - prev->serverTime);

#ifdef SP_GAME
		i = next->ps.bobCycle;
#else
	int i = next->ps.bobCycle;
#endif
		if (i < prev->ps.bobCycle)
		{
			i += 256; // handle wraparound
		}
		out->bobCycle = prev->ps.bobCycle + f * (i - prev->ps.bobCycle);

		for (i = 0; i < 3; i++)
		{
			out->origin[i] = prev->ps.origin[i] + f * (next->ps.origin[i] - prev->ps.origin[i]);
#ifdef SP_GAME
			if (lerp_view)
			{
#else
		if (!grab_angles)
		{
#endif
				out->viewangles[i] = LerpAngle(
					prev->ps.viewangles[i], next->ps.viewangles[i], f);
			}
			out->velocity[i] = prev->ps.velocity[i] +
				f * (next->ps.velocity[i] - prev->ps.velocity[i]);
		}
	}

#ifdef SP_GAME
	bool on_plat = false;
	const centity_t* pent = nullptr;
	if (out->groundEntityNum > 0)
	{
		pent = &cg_entities[out->groundEntityNum];
		if (pent->currentState.eType == ET_MOVER)

		{
			on_plat = true;
		}
	}

	if (
		cg.validPPS &&
		cg_smoothPlayerPos.value > 0.0f &&
		cg_smoothPlayerPos.value < 1.0f &&
		!on_plat
		// (2026-12-14) not in a vehicle: the camera follows this origin, the ship is drawn at its own interpolated one -
		// smoothed, the pilot fell behind his ship by a frame-time dependent amount and the ship shook in the picture
		&& !out->m_iVehicleNum
		// (2026-12-22) nor from the place a teleport left: he slid over the map to the new one for some frames (of 200 units
		// the first 100 in one frame, then 50, ..), and his cape was torn after him
		&& !cg.thisFrameTeleport
		)
	{
		// 0 = no smoothing, 1 = no movement
		for (i = 0; i < 3; i++)
		{
			out->origin[i] = cg_smoothPlayerPos.value * (old_org[i] - out->origin[i]) + out->origin[i];
		}
	}
	else if (on_plat && cg_smoothPlayerPlat.value > 0.0f && cg_smoothPlayerPlat.value < 1.0f)
	{
		//		if (cg.frametime<150)
		//		{
		assert(pent);
		vec3_t p1 = {}, p2 = {}, vel{};
		float lerpTime = 0.0f;

		EvaluateTrajectory(&pent->currentState.pos, cg.snap->serverTime, p1);
		if (cg.nextSnap && cg.nextSnap->serverTime > cg.snap->serverTime && pent->nextState)
		{
			EvaluateTrajectory(&pent->nextState->pos, cg.nextSnap->serverTime, p2);
			lerpTime = static_cast<float>(cg.nextSnap->serverTime - cg.snap->serverTime);
		}
		else
		{
			EvaluateTrajectory(&pent->currentState.pos, cg.snap->serverTime + 50, p2);
			lerpTime = 50.0f;
		}

		float accel = cg_smoothPlayerPlatAccel.value * cg.frametime / lerpTime;

		if (accel > 20.0f)
		{
			accel = 20.0f;
		}

		for (i = 0; i < 3; i++)
		{
			vel[i] = accel * (p2[i] - p1[i]);
		}

		VectorAdd(out->origin, vel, out->origin);

		if (cg.validPPS &&
			cg_smoothPlayerPlat.value > 0.0f &&
			cg_smoothPlayerPlat.value < 1.0f
			&& !cg.thisFrameTeleport
			)
		{
			// 0 = no smoothing, 1 = no movement
			for (i = 0; i < 3; i++)
			{
				out->origin[i] = cg_smoothPlayerPlat.value * (old_org[i] - out->origin[i]) + out->origin[i];
			}
		}
		//		}
	}
}

/*
===================
CG_TouchItem
===================
*/
static void CG_TouchItem(centity_t* cent)
{
	// never pick an item up twice in a prediction
	if (cent->miscTime == cg.time)
	{
#else
static void CG_InterpolateVehiclePlayerState(const qboolean grab_angles)
{
	playerState_t* out = &cg.predictedVehicleState;
	const snapshot_t* prev = cg.snap;
	const snapshot_t* next = cg.nextSnap;

	*out = cg.snap->vps;

	// if we are still allowing local input, short circuit the view angles
	if (grab_angles)
	{
		usercmd_t cmd = { 0 };

		const int cmd_num = trap->GetCurrentCmdNumber();
		trap->GetUserCmd(cmd_num, &cmd);

		PM_UpdateViewAngles(out->fd.saberAnimLevel, out, &cmd);
	}

	// if the next frame is a teleport, we can't lerp to it
	if (cg.nextFrameTeleport)
	{
		return;
	}

	if (!next || next->serverTime <= prev->serverTime)
	{
		return;
	}

	const float f = (float)(cg.time - prev->serverTime) / (next->serverTime - prev->serverTime);

	int i = next->vps.bobCycle;
	if (i < prev->vps.bobCycle)
	{
		i += 256; // handle wraparound
	}
	out->bobCycle = prev->vps.bobCycle + f * (i - prev->vps.bobCycle);

	for (i = 0; i < 3; i++)
	{
		out->origin[i] = prev->vps.origin[i] + f * (next->vps.origin[i] - prev->vps.origin[i]);
		if (!grab_angles)
		{
			out->viewangles[i] = LerpAngle(
				prev->vps.viewangles[i], next->vps.viewangles[i], f);
		}
		out->velocity[i] = prev->vps.velocity[i] +
			f * (next->vps.velocity[i] - prev->vps.velocity[i]);
	}
}

/*
===================
CG_TouchItem
===================
*/
static void CG_TouchItem(centity_t* cent)
{
	if (!cg_predictItems.integer)
	{
#endif
		return;
	}

	if (!BG_PlayerTouchesItem(&cg.predictedPlayerState, &cent->currentState, cg.time))
	{
		return;
	}

#ifdef SP_GAME
	if (!BG_CanItemBeGrabbed(&cent->currentState, &cg.predictedPlayerState))
	{
		return; // can't hold it
	}

	const gitem_t* item = &bg_itemlist[cent->currentState.modelindex];

	// grab it
	AddEventToPlayerstate(EV_ITEM_PICKUP, cent->currentState.modelindex, &cg.predictedPlayerState);
#else
	if (cent->currentState.brokenLimbs)
	{
		//dropped item
		return;
	}

	if (cent->currentState.eFlags & EF_ITEMPLACEHOLDER)
	{
		return;
	}

	if (cent->currentState.eFlags & EF_NODRAW)
	{
		return;
	}

	// never pick an item up twice in a prediction
	if (cent->miscTime == cg.time)
	{
		return;
	}

	if (!BG_CanItemBeGrabbed(cgs.gametype, &cent->currentState, &cg.predictedPlayerState))
	{
		return; // can't hold it
	}

	if (BG_ItemNeedsUse(cgs.gametype, &cent->currentState))
	{
		return; // Missions: a gun taken with the use key, the server decides (Touch_Item)
	}

	const gitem_t* item = &bg_itemlist[cent->currentState.modelIndex];

	//Currently there is no reliable way of knowing if the client has touched a certain item before another if they are next to each other, or rather
	//if the server has touched them in the same order. This results often in grabbing an item in the prediction and the server giving you the other
	//item. So for now prediction of armor, health, and ammo is disabled.
	/*
		if (item->giType == IT_ARMOR)
		{ //rww - this will be stomped next update, but it's set so that we don't try to pick up two shields in one prediction and have the server cancel one
		//	cg.predictedPlayerState.stats[STAT_ARMOR] += item->quantity;

			//FIXME: This can't be predicted properly at the moment
			return;
		}

		if (item->giType == IT_HEALTH)
		{ //same as above, for health
		//	cg.predictedPlayerState.stats[STAT_HEALTH] += item->quantity;

			//FIXME: This can't be predicted properly at the moment
			return;
		}

		if (item->giType == IT_AMMO)
		{ //same as above, for ammo
		//	cg.predictedPlayerState.ammo[item->giTag] += item->quantity;

			//FIXME: This can't be predicted properly at the moment
			return;
		}

		if (item->giType == IT_HOLDABLE)
		{ //same as above, for holdables
		//	cg.predictedPlayerState.stats[STAT_HOLDABLE_ITEMS] |= (1 << item->giTag);
		}
	*/
	// Special case for flags.
	// We don't predict touching our own flag
	// Make sure the item type is also a flag too
	if (cgs.gametype == GT_CTF || cgs.gametype == GT_CTY)
	{
		if (cg.predictedPlayerState.persistant[PERS_TEAM] == TEAM_RED &&
			item->giType == IT_TEAM && item->giTag == PW_REDFLAG)
			return;
		if (cg.predictedPlayerState.persistant[PERS_TEAM] == TEAM_BLUE &&
			item->giType == IT_TEAM && item->giTag == PW_BLUEFLAG)
			return;
	}

	if (item->giType == IT_POWERUP &&
		(item->giTag == PW_FORCE_ENLIGHTENED_LIGHT || item->giTag == PW_FORCE_ENLIGHTENED_DARK))
	{
		if (item->giTag == PW_FORCE_ENLIGHTENED_LIGHT)
		{
			if (cg.predictedPlayerState.fd.forceSide != FORCE_LIGHTSIDE)
			{
				return;
			}
		}
		else
		{
			if (cg.predictedPlayerState.fd.forceSide != FORCE_DARKSIDE)
			{
				return;
			}
		}
	}

	// grab it
	BG_AddPredictableEventToPlayerstate(EV_ITEM_PICKUP, cent->currentState.number, &cg.predictedPlayerState);
#endif

	// remove it from the frame so it won't be drawn
	cent->currentState.eFlags |= EF_NODRAW;

	// don't touch it again this prediction
	cent->miscTime = cg.time;

	// if its a weapon, give them some predicted ammo so the autoswitch will work
	if (item->giType == IT_WEAPON)
	{
#ifdef SP_GAME
		const int ammotype = weaponData[item->giTag].ammoIndex;
		BG_GiveWeapon(&cg.predictedPlayerState, item->giTag);
		if (!cg.predictedPlayerState.ammo[ammotype])
		{
#else
		BG_GiveWeapon(cg.predictedPlayerState.stats, item->giTag);
		// the ammo slot of the weapon (this used the weapon number as the ammo slot)
		const int ammotype = (unsigned)item->giTag < WP_NUM_WEAPONS ? weaponData[item->giTag].ammoIndex : AMMO_NONE;
		if (ammotype > AMMO_NONE && ammotype < AMMO_MAX && !cg.predictedPlayerState.ammo[ammotype])
		{
#endif
			cg.predictedPlayerState.ammo[ammotype] = 1;
		}
	}
}

#ifdef SP_GAME
/*
=========================
CG_TouchTriggerPrediction

Predict push triggers and items
Only called for the last command
=========================
*/
static void CG_TouchTriggerPrediction()
{
	trace_t trace;
#else
/*
=========================
CG_TouchTriggerPrediction

Predict push triggers and items
=========================
*/
static void CG_TouchTriggerPrediction(void)
{
	trace_t trace = { 0 };
#endif

	// dead clients don't activate triggers
	if (cg.predictedPlayerState.stats[STAT_HEALTH] <= 0)
	{
		return;
	}

#ifdef SP_GAME
	const auto spectator = static_cast<qboolean>(cg.predictedPlayerState.pm_type == PM_SPECTATOR);

	if (cg.predictedPlayerState.pm_type != PM_NORMAL && !spectator)
	{
		return;
	}

	for (int i = 0; i < cg.snap->numEntities; i++)
	{
		centity_t* cent = &cg_entities[cg.snap->entities[i].number];
#else
	const qboolean spectator = cg.predictedPlayerState.pm_type == PM_SPECTATOR;

	if (cg.predictedPlayerState.pm_type != PM_NORMAL && cg.predictedPlayerState.pm_type != PM_JETPACK && cg.
		predictedPlayerState.pm_type != PM_FLOAT && !spectator)
	{
		return;
	}

	for (int i = 0; i < cg_numTriggerEntities; i++)
	{
		centity_t* cent = cg_triggerEntities[i];
#endif
		const entityState_t* ent = &cent->currentState;

		if (ent->eType == ET_ITEM && !spectator)
		{
			CG_TouchItem(cent);
			continue;
		}

#ifdef SP_GAME
		if (ent->eType != ET_PUSH_TRIGGER && ent->eType != ET_TELEPORT_TRIGGER)
		{
			continue;
		}

		if (ent->solid != SOLID_BMODEL)
		{
			continue;
		}

		const clipHandle_t cmodel = cgi_CM_InlineModel(ent->modelindex);
		if (!cmodel)
		{
			continue;
		}

		cgi_CM_BoxTrace(&trace, cg.predictedPlayerState.origin, cg.predictedPlayerState.origin,
			cg_pmove.mins, cg_pmove.maxs, cmodel, -1);
#else
		if (ent->solid != SOLID_BMODEL)
		{
			continue;
		}

		const clipHandle_t cmodel = trap->CM_InlineModel(ent->modelIndex);
		if (!cmodel)
		{
			continue;
		}

		trap->CM_Trace(&trace, cg.predictedPlayerState.origin, cg.predictedPlayerState.origin, cg_pmove.mins,
			cg_pmove.maxs, cmodel, -1, 0);
#endif

		if (!trace.startsolid)
		{
			continue;
		}

		if (ent->eType == ET_TELEPORT_TRIGGER)
		{
			cg.hyperspace = qtrue;
		}
#ifdef SP_GAME
		else
		{
			// we hit this push trigger
			if (spectator)
			{
				continue;
			}

			VectorCopy(ent->origin2, cg.predictedPlayerState.velocity);
		}
	}
}

/*
=================
CG_PredictPlayerState

Generates cg.predictedPlayerState for the current cg.time
cg.predictedPlayerState is guaranteed to be valid after exiting.

For normal gameplay, it will be the result of predicted usercmd_t on
top of the most recent playerState_t received from the server.

Each new refdef will usually have exactly one new usercmd over the last,
but we have to simulate all unacknowledged commands since the last snapshot
received.  This means that on an internet connection, quite a few
pmoves may be issued each frame.

OPTIMIZE: don't re-simulate unless the newly arrived snapshot playerState_t
differs from the predicted one.

We detect prediction errors and allow them to be decayed off over several frames
to ease the jerk.
=================
*/
extern qboolean player_locked;
extern qboolean PlayerAffectedByStasis();

void CG_PredictPlayerState()
{
#else
		else if (ent->eType == ET_PUSH_TRIGGER)
		{
			BG_TouchJumpPad(&cg.predictedPlayerState, ent);
		}
	}

	// if we didn't touch a jump pad this pmove frame
	if (cg.predictedPlayerState.jumppad_frame != cg.predictedPlayerState.pmove_framecount)
	{
		cg.predictedPlayerState.jumppad_frame = 0;
		cg.predictedPlayerState.jumppad_ent = 0;
	}
}

#if 0
static QINLINE void CG_EntityStateToPlayerState(entityState_t* s, playerState_t* ps)
{
	//currently unused vars commented out for speed.. only uncomment if you need them.
	ps->clientNum = s->number;
	VectorCopy(s->pos.trBase, ps->origin);
	VectorCopy(s->pos.trDelta, ps->velocity);
	ps->saberLockFrame = s->forceFrame;
	ps->legsAnim = s->legsAnim;
	ps->torsoAnim = s->torsoAnim;
	ps->legsFlip = s->legsFlip;
	ps->torsoFlip = s->torsoFlip;
	ps->clientNum = s->clientNum;
	ps->saberMove = s->saberMove;
}
#endif

playerState_t cgSendPSPool[MAX_GENTITIES];
playerState_t* cgSendPS[MAX_GENTITIES];

//#define _PROFILE_ES_TO_PS

#ifdef _PROFILE_ES_TO_PS
int g_cgEStoPSTime = 0;
#endif

//Assign all the entity playerstate pointers to the corresponding one
//so that we can access playerstate stuff in bg code (and then translate
//it back to entitystate data)
void CG_PmoveClientPointerUpdate()
{
	memset(&cgSendPSPool[0], 0, sizeof cgSendPSPool);

	for (int i = 0; i < MAX_GENTITIES; i++)
	{
		cgSendPS[i] = &cgSendPSPool[i];

		// These will be invalid at this point on Xbox
		cg_entities[i].playerState = cgSendPS[i];
	}

	//Set up bg entity data
	cg_pmove.baseEnt = (bgEntity_t*)cg_entities;
	cg_pmove.entSize = sizeof(centity_t);

	cg_pmove.ghoul2 = NULL;
}

//check if local client is on an eweb
qboolean CG_UsingEWeb(void)
{
	if (cg.predictedPlayerState.weapon == WP_EMPLACED_GUN && cg.predictedPlayerState.emplacedIndex &&
		cg_entities[cg.predictedPlayerState.emplacedIndex].currentState.weapon == WP_NONE)
	{
		return qtrue;
	}

	return qfalse;
}

/*
=================
CG_PredictPlayerState

Generates cg.predictedPlayerState for the current cg.time
cg.predictedPlayerState is guaranteed to be valid after exiting.

For demo playback, this will be an interpolation between two valid
playerState_t.

For normal gameplay, it will be the result of predicted usercmd_t on
top of the most recent playerState_t received from the server.

Each new snapshot will usually have one or more new usercmd over the last,
but we simulate all unacknowledged commands each time, not just the new ones.
This means that on an internet connection, quite a few pmoves may be issued
each frame.

OPTIMIZE: don't re-simulate unless the newly arrived snapshot playerState_t
differs from the predicted one.  Would require saving all intermediate
playerState_t during prediction.

We detect prediction errors and allow them to be decayed off over several frames
to ease the jerk.
=================
*/
extern void CG_Cube(vec3_t mins, vec3_t maxs, vec3_t color, float alpha);
extern vmCvar_t cg_showVehBounds;
pmove_t cg_vehPmove;
qboolean cg_vehPmoveSet = qfalse;

extern qboolean CG_InServerCamera(void);

extern int CG_JoltRagState(const centity_t* cent);

void CG_PredictPlayerState(void)
{
	int i = 0;
	playerState_t old_player_state = { 0 };
	playerState_t old_vehicle_state = { 0 };
	usercmd_t oldest_cmd = { 0 };
	usercmd_t latest_cmd = { 0 };
#endif
	cg.hyperspace = qfalse; // will be set if touching a trigger_teleport

	// if this is the first frame we must guarantee
	// predictedPlayerState is valid even if there is some
	// other error condition
	if (!cg.validPPS)
	{
		cg.validPPS = qtrue;
		cg.predictedPlayerState = cg.snap->ps;
#ifdef SP_GAME
	}

	if (true) //cg_timescale.value >= 1.0f )
	{
		// non-predicting local movement will grab the latest angles
		CG_InterpolatePlayerState(qtrue);
	}
}
#else
		if (CG_Piloting(cg.snap->ps.m_iVehicleNum))
		{
			cg.predictedVehicleState = cg.snap->vps;
		}
	}

	// demo playback just copies the moves
	// (also in a cutscene: the server holds the players on its camera, 2026-11-16)
	// (and while he looks through another entity and steers it, ps.viewEntity: the server holds him still, g_active.c)
	if (cg.demoPlayback || cg.snap->ps.pm_flags & PMF_FOLLOW || CG_InServerCamera()
		|| cg.snap->ps.viewEntity > 0 && cg.snap->ps.viewEntity < ENTITYNUM_WORLD)
	{
		CG_InterpolatePlayerState(qfalse);
		if (CG_Piloting(cg.predictedPlayerState.m_iVehicleNum))
		{
			CG_InterpolateVehiclePlayerState(qfalse);
		}
		return;
	}
	// dead, his body moved by the server's physics (g_ragphys.c, DH 2026-12-12): where it lies is the server's, not predicted
	{
		if (cg.snap->ps.stats[STAT_HEALTH] <= 0 && cg.snap->ps.clientNum >= 0 && cg.snap->ps.clientNum < MAX_CLIENTS
			&& CG_JoltRagState(&cg_entities[cg.snap->ps.clientNum]) == 1)
		{
			CG_InterpolatePlayerState(qtrue);
			return;
		}
	}

	// non-predicting local movement will grab the latest angles
	if (cg_noPredict.integer || g_synchronousClients.integer || CG_UsingEWeb())
	{
		CG_InterpolatePlayerState(qtrue);
		if (CG_Piloting(cg.predictedPlayerState.m_iVehicleNum))
		{
			CG_InterpolateVehiclePlayerState(qtrue);
		}
		return;
	}

	// prepare for pmove
	cg_pmove.ps = &cg.predictedPlayerState;
	cg_pmove.trace = CG_Trace;
	cg_pmove.pointcontents = CG_PointContents;

	const centity_t* pEnt = &cg_entities[cg.predictedPlayerState.clientNum];
	//rww - bgghoul2
	if (cg_pmove.ghoul2 != pEnt->ghoul2) //only update it if the g2 instance has changed
	{
		if (cg.snap &&
			pEnt->ghoul2 &&
			!(cg.snap->ps.pm_flags & PMF_FOLLOW) &&
			cg.snap->ps.persistant[PERS_TEAM] != TEAM_SPECTATOR)
		{
			cg_pmove.ghoul2 = pEnt->ghoul2;
			cg_pmove.g2Bolts_LFoot = trap->G2API_AddBolt(pEnt->ghoul2, 0, "*l_leg_foot");
			cg_pmove.g2Bolts_RFoot = trap->G2API_AddBolt(pEnt->ghoul2, 0, "*r_leg_foot");
		}
		else
		{
			cg_pmove.ghoul2 = NULL;
		}
	}

	const clientInfo_t* ci = &cgs.clientinfo[cg.predictedPlayerState.clientNum];

	//I'll just do this every frame in case the scale changes in realtime (don't need to update the g2 inst for that)
	VectorCopy(pEnt->modelScale, cg_pmove.modelScale);
	//rww end bgghoul2

	if (cg_pmove.ps->pm_type == PM_DEAD)
	{
		cg_pmove.tracemask = MASK_PLAYERSOLID & ~CONTENTS_BODY;
	}
	else
	{
		cg_pmove.tracemask = MASK_PLAYERSOLID;
	}
	if (cg.snap->ps.persistant[PERS_TEAM] == TEAM_SPECTATOR || cg.snap->ps.pm_type == PM_SPECTATOR)
	{
		cg_pmove.tracemask &= ~CONTENTS_BODY; // spectators can fly through bodies
	}
	cg_pmove.noFootsteps = (cgs.dmflags & DF_NO_FOOTSTEPS) > 0;

	// save the state before the pmove so we can detect transitions
	old_player_state = cg.predictedPlayerState;
	if (CG_Piloting(cg.predictedPlayerState.m_iVehicleNum))
	{
		old_vehicle_state = cg.predictedVehicleState;
	}

	const int current = trap->GetCurrentCmdNumber();

	// if we don't have the commands right after the snapshot, we
	// can't accurately predict a current position, so just freeze at
	// the last good position we had
	int cmd_num = current - CMD_BACKUP + 1;
	trap->GetUserCmd(cmd_num, &oldest_cmd);
	if (oldest_cmd.serverTime > cg.snap->ps.commandTime
		&& oldest_cmd.serverTime < cg.time)
	{
		// special check for map_restart
		if (cg_showMiss.integer)
		{
			trap->Print("exceeded PACKET_BACKUP on commands\n");
		}
		return;
	}

	// get the latest command so we can know which commands are from previous map_restarts
	trap->GetUserCmd(current, &latest_cmd);

	// get the most recent information we have, even if
	// the server time is beyond our current cg.time,
	// because predicted player positions are going to
	// be ahead of everything else anyway
	if (cg.nextSnap && !cg.nextFrameTeleport && !cg.thisFrameTeleport)
	{
		cg.nextSnap->ps.slopeRecalcTime = cg.predictedPlayerState.slopeRecalcTime;
		//this is the only value we want to maintain seperately on server/client
		cg.predictedPlayerState = cg.nextSnap->ps;
		if (CG_Piloting(cg.nextSnap->ps.m_iVehicleNum))
		{
			cg.predictedVehicleState = cg.nextSnap->vps;
		}
		cg.physicsTime = cg.nextSnap->serverTime;
	}
	else
	{
		cg.snap->ps.slopeRecalcTime = cg.predictedPlayerState.slopeRecalcTime;
		//this is the only value we want to maintain seperately on server/client
		cg.predictedPlayerState = cg.snap->ps;
		if (CG_Piloting(cg.snap->ps.m_iVehicleNum))
		{
			cg.predictedVehicleState = cg.snap->vps;
		}
		cg.physicsTime = cg.snap->serverTime;
	}

	if (pmove_msec.integer < 8)
	{
		trap->Cvar_Set("pmove_msec", "8");
	}
	else if (pmove_msec.integer > 33)
	{
		trap->Cvar_Set("pmove_msec", "33");
	}

	cg_pmove.pmove_fixed = pmove_fixed.integer; // | cg_pmove_fixed.integer;
	cg_pmove.pmove_float = pmove_float.integer;
	cg_pmove.pmove_msec = pmove_msec.integer;

	for (i = 0; i < MAX_GENTITIES; i++)
	{
		//Written this way for optimal speed, even though it doesn't look pretty.
		//(we don't want to spend the time assigning pointers as it does take
		//a small precious fraction of time and adds up in the loop.. so says
		//the precision timer!)

		if (cg_entities[i].currentState.eType == ET_PLAYER ||
			cg_entities[i].currentState.eType == ET_NPC)
		{
			// Need a new playerState_t on Xbox
			VectorCopy(cg_entities[i].currentState.pos.trBase, cgSendPS[i]->origin);
			VectorCopy(cg_entities[i].currentState.pos.trDelta, cgSendPS[i]->velocity);
			cgSendPS[i]->saberLockFrame = cg_entities[i].currentState.forceFrame;
			cgSendPS[i]->legsAnim = cg_entities[i].currentState.legsAnim;
			cgSendPS[i]->torsoAnim = cg_entities[i].currentState.torsoAnim;
			cgSendPS[i]->legsFlip = cg_entities[i].currentState.legsFlip;
			cgSendPS[i]->torsoFlip = cg_entities[i].currentState.torsoFlip;
			cgSendPS[i]->clientNum = cg_entities[i].currentState.clientNum;
			cgSendPS[i]->saberMove = cg_entities[i].currentState.saberMove;
		}
	}

	if (CG_Piloting(cg.predictedPlayerState.m_iVehicleNum))
	{
		cg_entities[cg.predictedPlayerState.clientNum].playerState = &cg.predictedPlayerState;
		cg_entities[cg.predictedPlayerState.m_iVehicleNum].playerState = &cg.predictedVehicleState;

		//use the player command time, because we are running with the player cmds (this is even the case
		//on the server)
		cg.predictedVehicleState.commandTime = cg.predictedPlayerState.commandTime;
	}

	// run cmds
	qboolean moved = qfalse;
	for (cmd_num = current - CMD_BACKUP + 1; cmd_num <= current; cmd_num++)
	{
		// get the command (the MD wheel's state out of it, as the server: bg_misc.c)
		trap->GetUserCmd(cmd_num, &cg_pmove.cmd);
		BG_MDWheel_UserCmd(&cg_pmove.cmd);

		if (cg_pmove.pmove_fixed)
		{
			PM_UpdateViewAngles(ci->fd.saberAnimLevel, cg_pmove.ps, &cg_pmove.cmd);
		}

		// don't do anything if the time is before the snapshot player time
		if (cg_pmove.cmd.serverTime <= cg.predictedPlayerState.commandTime)
		{
			continue;
		}

		// don't do anything if the command was from a previous map_restart
		if (cg_pmove.cmd.serverTime > latest_cmd.serverTime)
		{
			continue;
		}

		// check for a prediction error from last frame
		// on a lan, this will often be the exact value
		// from the snapshot, but on a wan we will have
		// to predict several commands to get to the point
		// we want to compare
		if (CG_Piloting(old_player_state.m_iVehicleNum) &&
			cg.predictedVehicleState.commandTime == old_vehicle_state.commandTime)
		{
			if (cg.thisFrameTeleport)
			{
				// a teleport will not cause an error decay
				VectorClear(cg.predictedError);
				if (cg_showVehMiss.integer)
				{
					trap->Print("VEH PredictionTeleport\n");
				}
				cg.thisFrameTeleport = qfalse;
			}
			else
			{
				vec3_t delta = { 0 };
				vec3_t adjusted = { 0 };
				CG_AdjustPositionForMover(cg.predictedVehicleState.origin,
					cg.predictedVehicleState.groundEntityNum, cg.physicsTime, cg.oldTime,
					adjusted);

				if (cg_showVehMiss.integer)
				{
					if (!VectorCompare(old_vehicle_state.origin, adjusted))
					{
						trap->Print("VEH prediction error\n");
					}
				}
				VectorSubtract(old_vehicle_state.origin, adjusted, delta);
				const float len = VectorLength(delta);
				if (len > 0.1)
				{
					if (cg_showVehMiss.integer)
					{
						trap->Print("VEH Prediction miss: %f\n", len);
					}
					if (cg_errorDecay.integer)
					{
						const int t = cg.time - cg.predictedErrorTime;
						float f = (cg_errorDecay.value - t) / cg_errorDecay.value;
						if (f < 0)
						{
							f = 0;
						}
						if (f > 0 && cg_showVehMiss.integer)
						{
							trap->Print("VEH Double prediction decay: %f\n", f);
						}
						VectorScale(cg.predictedError, f, cg.predictedError);
					}
					else
					{
						VectorClear(cg.predictedError);
					}
					VectorAdd(delta, cg.predictedError, cg.predictedError);
					cg.predictedErrorTime = cg.oldTime;
				}
				//
				if (cg_showVehMiss.integer)
				{
					if (!VectorCompare(old_vehicle_state.vehOrientation, cg.predictedVehicleState.vehOrientation))
					{
						trap->Print("VEH orient prediction error\n");
						trap->Print("VEH pitch prediction miss: %f\n",
							AngleSubtract(old_vehicle_state.vehOrientation[0],
								cg.predictedVehicleState.vehOrientation[0]));
						trap->Print("VEH yaw prediction miss: %f\n",
							AngleSubtract(old_vehicle_state.vehOrientation[1],
								cg.predictedVehicleState.vehOrientation[1]));
						trap->Print("VEH roll prediction miss: %f\n",
							AngleSubtract(old_vehicle_state.vehOrientation[2],
								cg.predictedVehicleState.vehOrientation[2]));
					}
				}
			}
		}
		else if (!old_player_state.m_iVehicleNum && //don't do pred err on ps while riding veh
			cg.predictedPlayerState.commandTime == old_player_state.commandTime)
		{
			if (cg.thisFrameTeleport)
			{
				// a teleport will not cause an error decay
				VectorClear(cg.predictedError);
				if (cg_showMiss.integer)
				{
					trap->Print("PredictionTeleport\n");
				}
				cg.thisFrameTeleport = qfalse;
			}
			else
			{
				vec3_t delta = { 0 };
				vec3_t adjusted = { 0 };
				CG_AdjustPositionForMover(cg.predictedPlayerState.origin,
					cg.predictedPlayerState.groundEntityNum, cg.physicsTime, cg.oldTime,
					adjusted);

				if (cg_showMiss.integer)
				{
					if (!VectorCompare(old_player_state.origin, adjusted))
					{
						trap->Print("prediction error\n");
					}
				}
				VectorSubtract(old_player_state.origin, adjusted, delta);
				const float len = VectorLength(delta);
				if (len > 0.1)
				{
					if (cg_showMiss.integer)
					{
						trap->Print("Prediction miss: %f\n", len);
					}
					if (cg_errorDecay.integer)
					{
						const int t = cg.time - cg.predictedErrorTime;
						float f = (cg_errorDecay.value - t) / cg_errorDecay.value;
						if (f < 0)
						{
							f = 0;
						}
						if (f > 0 && cg_showMiss.integer)
						{
							trap->Print("Double prediction decay: %f\n", f);
						}
						VectorScale(cg.predictedError, f, cg.predictedError);
					}
					else
					{
						VectorClear(cg.predictedError);
					}
					VectorAdd(delta, cg.predictedError, cg.predictedError);
					cg.predictedErrorTime = cg.oldTime;
				}
			}
		}

		if (cg_pmove.pmove_fixed)
		{
			cg_pmove.cmd.serverTime = (cg_pmove.cmd.serverTime + pmove_msec.integer - 1) / pmove_msec.integer *
				pmove_msec.integer;
		}

		cg_pmove.animations = bgAllAnims[pEnt->localAnimIndex].anims;
		cg_pmove.gametype = cgs.gametype;

		cg_pmove.stepSlideFix = cgs.stepSlideFix;
		cg_pmove.noSpecMove = cgs.noSpecMove;

		cg_pmove.nonHumanoid = !BG_AnimSetIsHumanoid(pEnt->localAnimIndex);

		if (cg.snap && cg.snap->ps.saberLockTime > cg.time)
		{
			const centity_t* block_opp = &cg_entities[cg.snap->ps.saberLockEnemy];

			if (block_opp)
			{
				vec3_t lock_dir = { 0 }, lock_ang = { 0 };

				VectorSubtract(block_opp->lerpOrigin, cg.snap->ps.origin, lock_dir);
				vectoangles(lock_dir, lock_ang);

				VectorCopy(lock_ang, cg_pmove.ps->viewangles);
			}
		}

		//THIS is pretty much bad, but...
		cg_pmove.ps->fd.saber_anim_levelBase = cg_pmove.ps->fd.saberAnimLevel;
		if (cg_pmove.ps->saberHolstered == 1)
		{
			if (ci->saber[0].numBlades > 0)
			{
				cg_pmove.ps->fd.saber_anim_levelBase = SS_STAFF;
			}
			else if (ci->saber[1].model[0])
			{
				cg_pmove.ps->fd.saber_anim_levelBase = SS_DUAL;
			}
		}

		// fd.forcePowerMax is not networked either: a player's is always FORCE_POWER_MAX (100, w_force.c
		// WP_SpawnInitForcePowers). The prediction's fatigue flag and saber smash read it; with 0 the client
		// predicted a smash the server refused and the fatigue flag late
		if (cg_pmove.ps->fd.forcePowerMax <= 0)
		{
			cg_pmove.ps->fd.forcePowerMax = 100;
		}

		Pmove(&cg_pmove);

		if (CG_Piloting(cg.predictedPlayerState.m_iVehicleNum) &&
			cg.predictedPlayerState.pm_type != PM_INTERMISSION)
		{
			//we're riding a vehicle, let's predict it
			centity_t* veh = &cg_entities[cg.predictedPlayerState.m_iVehicleNum];

			if (veh->m_pVehicle)
			{
				//make sure pointer is set up to go to our predicted state
				veh->m_pVehicle->m_vOrientation = &cg.predictedVehicleState.vehOrientation[0];

				//keep this updated based on what the playerstate says
				veh->m_pVehicle->m_iRemovedSurfaces = cg.predictedVehicleState.vehSurfaces;

				trap->GetUserCmd(cmd_num, &veh->m_pVehicle->m_ucmd);
				BG_MDWheel_UserCmd(&veh->m_pVehicle->m_ucmd);

				if (veh->m_pVehicle->m_ucmd.buttons & BUTTON_TALK)
				{
					//forced input if "chat bubble" is up
					veh->m_pVehicle->m_ucmd.buttons = BUTTON_TALK;
					veh->m_pVehicle->m_ucmd.forwardmove = 0;
					veh->m_pVehicle->m_ucmd.rightmove = 0;
					veh->m_pVehicle->m_ucmd.upmove = 0;
				}
				cg_vehPmove.ps = &cg.predictedVehicleState;
				cg_vehPmove.animations = bgAllAnims[veh->localAnimIndex].anims;

				memcpy(&cg_vehPmove.cmd, &veh->m_pVehicle->m_ucmd, sizeof(usercmd_t));
				/*
				cg_vehPmove.cmd.rightmove = 0; //no vehicle can move right/left
				cg_vehPmove.cmd.upmove = 0; //no vehicle can move up/down
				*/

				cg_vehPmove.gametype = cgs.gametype;
				cg_vehPmove.ghoul2 = veh->ghoul2;

				cg_vehPmove.nonHumanoid = !BG_AnimSetIsHumanoid(veh->localAnimIndex);

				/*
				x = (veh->currentState.solid & 255);
				zd = (veh->currentState.solid & 255);
				zu = (veh->currentState.solid & 255) - 32;

				cg_vehPmove.mins[0] = cg_vehPmove.mins[1] = -x;
				cg_vehPmove.maxs[0] = cg_vehPmove.maxs[1] = x;
				cg_vehPmove.mins[2] = -zd;
				cg_vehPmove.maxs[2] = zu;
				*/
				//I think this was actually wrong.. just copy-pasted from id code. Oh well.
				const int x = veh->currentState.solid & 255;
				int zd = veh->currentState.solid >> 8 & 255;
				int zu = veh->currentState.solid >> 15 & 255;

				zu -= 32; //I don't quite get the reason for this.
				zd = -zd;

				//z/y must be symmetrical (blah)
				cg_vehPmove.mins[0] = cg_vehPmove.mins[1] = -x;
				cg_vehPmove.maxs[0] = cg_vehPmove.maxs[1] = x;
				cg_vehPmove.mins[2] = zd;
				cg_vehPmove.maxs[2] = zu;

				VectorCopy(veh->modelScale, cg_vehPmove.modelScale);

				if (!cg_vehPmoveSet)
				{
					//do all the one-time things
					cg_vehPmove.trace = CG_Trace;
					cg_vehPmove.pointcontents = CG_PointContents;
					cg_vehPmove.tracemask = MASK_PLAYERSOLID;
					cg_vehPmove.debugLevel = 0;
					cg_vehPmove.g2Bolts_LFoot = -1;
					cg_vehPmove.g2Bolts_RFoot = -1;

					cg_vehPmove.baseEnt = (bgEntity_t*)cg_entities;
					cg_vehPmove.entSize = sizeof(centity_t);

					cg_vehPmoveSet = qtrue;
				}

				cg_vehPmove.noFootsteps = (cgs.dmflags & DF_NO_FOOTSTEPS) > 0;
				cg_vehPmove.pmove_fixed = pmove_fixed.integer;
				cg_vehPmove.pmove_msec = pmove_msec.integer;

				cg_entities[cg.predictedPlayerState.clientNum].playerState = &cg.predictedPlayerState;
				veh->playerState = &cg.predictedVehicleState;

				//update boarding value sent from server. boarding is not predicted, but no big deal
				veh->m_pVehicle->m_iBoarding = cg.predictedVehicleState.vehBoarding;

				Pmove(&cg_vehPmove);
				/*
				if ( !cg_paused.integer )
				{
					Com_Printf( "%d - PITCH change %4.2f\n", cg.time, AngleSubtract(veh->m_pVehicle->m_vOrientation[0],veh->m_pVehicle->m_vPrevOrientation[0]) );
				}
				*/
				if (cg_showVehBounds.integer)
				{
					vec3_t NPCDEBUG_RED = { 1.0, 0.0, 0.0 };
					vec3_t absmin = { 0 }, absmax = { 0 };
					VectorAdd(cg_vehPmove.ps->origin, cg_vehPmove.mins, absmin);
					VectorAdd(cg_vehPmove.ps->origin, cg_vehPmove.maxs, absmax);
					CG_Cube(absmin, absmax, NPCDEBUG_RED, 0.25);
				}
			}
		}

		moved = qtrue;

		// add push trigger movement effects
		CG_TouchTriggerPrediction();

		// check for predictable events that changed from previous predictions
		//CG_CheckChangedPredictableEvents(&cg.predictedPlayerState);
	}

	if (cg_showMiss.integer > 1)
	{
		trap->Print("[%i : %i] ", cg_pmove.cmd.serverTime, cg.time);
	}

	if (!moved)
	{
		if (cg_showMiss.integer)
		{
			trap->Print("not moved\n");
		}
		goto revertES;
	}

	if (CG_Piloting(cg.predictedPlayerState.m_iVehicleNum))
	{
		CG_AdjustPositionForMover(cg.predictedVehicleState.origin,
			cg.predictedVehicleState.groundEntityNum,
			cg.physicsTime, cg.time, cg.predictedVehicleState.origin);
	}
	else
	{
		// adjust for the movement of the groundentity
		CG_AdjustPositionForMover(cg.predictedPlayerState.origin,
			cg.predictedPlayerState.groundEntityNum,
			cg.physicsTime, cg.time, cg.predictedPlayerState.origin);
	}

	if (cg_showMiss.integer)
	{
		if (cg.predictedPlayerState.eventSequence > old_player_state.eventSequence + MAX_PS_EVENTS)
		{
			trap->Print("WARNING: dropped event\n");
		}
	}

	// fire events and other transition triggered things
	CG_TransitionPlayerState(&cg.predictedPlayerState, &old_player_state);

	if (cg_showMiss.integer)
	{
		if (cg.eventSequence > cg.predictedPlayerState.eventSequence)
		{
			trap->Print("WARNING: double event\n");
			cg.eventSequence = cg.predictedPlayerState.eventSequence;
		}
	}

	if (cg.predictedPlayerState.m_iVehicleNum &&
		!CG_Piloting(cg.predictedPlayerState.m_iVehicleNum))
	{
		//a passenger on this vehicle, bolt them in
		const centity_t* veh = &cg_entities[cg.predictedPlayerState.m_iVehicleNum];
		//VectorCopy(veh->lerpAngles, cg.predictedPlayerState.viewangles);
		VectorCopy(veh->lerpOrigin, cg.predictedPlayerState.origin);
	}

revertES:
	if (CG_Piloting(cg.predictedPlayerState.m_iVehicleNum))
	{
		centity_t* veh = &cg_entities[cg.predictedPlayerState.m_iVehicleNum];

		if (veh->m_pVehicle)
		{
			//switch ptr back for this ent in case we stop riding it
			veh->m_pVehicle->m_vOrientation = &cgSendPS[veh->currentState.number]->vehOrientation[0];
		}

		cg_entities[cg.predictedPlayerState.clientNum].playerState = cgSendPS[cg.predictedPlayerState.clientNum];
		veh->playerState = cgSendPS[veh->currentState.number];
	}

	//copy some stuff back into the entstates to help actually "predict" them if applicable
	for (i = 0; i < MAX_GENTITIES; i++)
	{
		if (cg_entities[i].currentState.eType == ET_PLAYER ||
			cg_entities[i].currentState.eType == ET_NPC)
		{
			cg_entities[i].currentState.torsoAnim = cgSendPS[i]->torsoAnim;
			cg_entities[i].currentState.legsAnim = cgSendPS[i]->legsAnim;
			cg_entities[i].currentState.forceFrame = cgSendPS[i]->saberLockFrame;
			cg_entities[i].currentState.saberMove = cgSendPS[i]->saberMove;
		}
	}
}
#endif
