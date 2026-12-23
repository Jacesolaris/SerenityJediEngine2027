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
// cg_snapshot.c -- things that happen on snapshot transition,
// not necessarily every single frame

#include "cgame/cg_headers.h"
#include <string.h>
#include <qcommon\q_shared.h>
#include "cgame/cg_public.h"
#endif
// cg_snapshot.c -- things that happen on snapshot transition,
// not necessarily every single rendered frame

#include "cgame/cg_local.h"
#ifdef SP_GAME
#include <bg_public.h>
#include <qcommon\q_math.h>
#include <g_shared.h>
#endif

/*
==================
CG_ResetEntity
==================
*/
static void CG_ResetEntity(centity_t* cent)
{
#ifdef SP_GAME
	// if an event is set, assume it is new enough to use
	// if the event had timed out, it would have been cleared
	cent->previousEvent = 0;
#else
	// if the previous snapshot this entity was updated in is at least
	// an event window back in time then we can reset the previous event
	if (cent->snapShotTime < cg.time - EVENT_VALID_MSEC)
	{
		cent->previousEvent = 0;
	}

	cent->trailTime = cg.snap->serverTime;
#endif

	//	cent->trailTime = cg.snap->serverTime;

	VectorCopy(cent->currentState.origin, cent->lerpOrigin);
	VectorCopy(cent->currentState.angles, cent->lerpAngles);

#ifdef SP_GAME
	if (cent->currentState.eType == ET_PLAYER)
	{
#else
	if (cent->currentState.eFlags & EF_G2ANIMATING)
	{
		//reset the animation state
		cent->pe.torso.animationNumber = -1;
		cent->pe.legs.animationNumber = -1;
	}

#if 0
	if (cent->isRagging && (cent->currentState.eFlags & EF_DEAD))
	{
		VectorAdd(cent->lerpOrigin, cent->lerpOriginOffset, cent->lerpOrigin);
	}
#endif

	if (cent->currentState.eType == ET_PLAYER || cent->currentState.eType == ET_NPC)
	{
#endif
		CG_ResetPlayerEntity(cent);
	}
}

/*
===============
CG_TransitionEntity

cent->nextState is moved to cent->currentState and events are fired
===============
*/
static void CG_TransitionEntity(centity_t* cent)
{
#ifdef SP_GAME
	if (cent->nextState)
	{
		cent->currentState = *cent->nextState;
	}
#else
	cent->currentState = cent->nextState;
#endif
	cent->currentValid = qtrue;

	// reset if the entity wasn't in the last frame or was teleported
	if (!cent->interpolate)
	{
		CG_ResetEntity(cent);
	}

	// clear the next state.  if will be set by the next CG_SetNextSnap
	cent->interpolate = qfalse;

#ifdef SP_GAME
	if (cent->currentState.number != 0)
	{
		// check for events
		CG_CheckEvents(cent);
	}
}
#else
	// check for events
	CG_CheckEvents(cent);
}
#endif

/*
==================
CG_SetInitialSnapshot

This will only happen on the very first snapshot, or
on tourney restarts.  All other times will use
CG_TransitionSnapshot instead.
==================
*/
static void CG_SetInitialSnapshot(snapshot_t* snap)
{
	cg.snap = snap;

#ifndef SP_GAME
	if (cg_entities[snap->ps.clientNum].ghoul2 == NULL && trap->G2_HaveWeGhoul2Models(
		cgs.clientinfo[snap->ps.clientNum].ghoul2Model))
	{
		trap->G2API_DuplicateGhoul2Instance(cgs.clientinfo[snap->ps.clientNum].ghoul2Model,
			&cg_entities[snap->ps.clientNum].ghoul2);
		CG_CopyG2WeaponInstance(&cg_entities[snap->ps.clientNum], FIRST_WEAPON,
			cg_entities[snap->ps.clientNum].ghoul2);

		if (trap->G2API_AddBolt(cg_entities[snap->ps.clientNum].ghoul2, 0, "face") == -1)
		{
			//check now to see if we have this bone for setting anims and such
			cg_entities[snap->ps.clientNum].noFace = qtrue;
		}
	}
	BG_PlayerStateToEntityState(&snap->ps, &cg_entities[snap->ps.clientNum].currentState, qfalse);

	// sort out solid entities
	CG_BuildSolidList();
#endif

	// sort out solid entities
	//CG_BuildSolidList();

	CG_ExecuteNewServerCommands(snap->serverCommandSequence);

	// set our local weapon selection pointer to
	// what the server has indicated the current weapon is
	CG_Respawn();

	for (int i = 0; i < cg.snap->numEntities; i++)
	{
		const entityState_t* state = &cg.snap->entities[i];
		centity_t* cent = &cg_entities[state->number];

#ifdef SP_GAME
		cent->currentState = *state;
#else
		memcpy(&cent->currentState, state, sizeof(entityState_t));
#endif
		//cent->currentState = *state;
		cent->interpolate = qfalse;
		cent->currentValid = qtrue;

		CG_ResetEntity(cent);

		// check for events
		CG_CheckEvents(cent);
	}
}

/*
===================
CG_TransitionSnapshot

The transition point from snap to nextSnap has passed
===================
*/
#ifdef SP_GAME
static void CG_TransitionSnapshot()
{
#else
extern qboolean CG_UsingEWeb(void); //cg_predict.c
static void CG_TransitionSnapshot(void)
{
#endif
	centity_t* cent = NULL;
	int i = 0;

	// ------------------------------------------------------------------
	// SAFETY: cg.snap and cg.nextSnap must exist.
	// CG_Error does not return, but we add explicit returns to satisfy
	// static analysis and avoid false-positive NULL dereference warnings.
	// ------------------------------------------------------------------
	if (cg.snap == NULL)
	{
#ifdef SP_GAME
		CG_Error("CG_TransitionSnapshot: NULL cg.snap");
		return; // unreachable, but required for static analysis
	}

	if (cg.nextSnap == NULL)
	{
		CG_Error("CG_TransitionSnapshot: NULL cg.nextSnap");
#else
		Com_Printf(S_COLOR_RED "CG_TransitionSnapshot: cg.snap was NULL — aborting transition.\n");
		return;
	}

	// Validate cg.nextSnap
	if (cg.nextSnap == NULL)
	{
		Com_Printf(S_COLOR_RED "CG_TransitionSnapshot: cg.nextSnap was NULL — aborting transition.\n");
#endif
		return; // unreachable, but required for static analysis
	}

	// Execute any server string commands before transitioning entities
	CG_ExecuteNewServerCommands(cg.nextSnap->serverCommandSequence);

#ifndef SP_GAME
	// if we had a map_restart, set everthing with initial
	if (!cg.snap)
	{
	}
#endif

	// Clear currentValid flag for all entities in the existing snapshot
	for (i = 0; i < cg.snap->numEntities; i++)
	{
		cent = &cg_entities[cg.snap->entities[i].number];
		cent->currentValid = qfalse;
	}

	// Move nextSnap to snap and do the transitions
	snapshot_t* oldFrame = cg.snap;
	cg.snap = cg.nextSnap;

#ifndef SP_GAME
	BG_PlayerStateToEntityState(&cg.snap->ps, &cg_entities[cg.snap->ps.clientNum].currentState, qfalse);

	cg_entities[cg.snap->ps.clientNum].interpolate = qfalse;
#endif

	for (i = 0; i < cg.snap->numEntities; i++)
	{
		cent = &cg_entities[cg.snap->entities[i].number];
		CG_TransitionEntity(cent);

#ifdef SP_GAME
	}

	cg.nextSnap = NULL;

	// Playerstate transition events
	if (oldFrame != NULL)
	{
		CG_TransitionPlayerState(&cg.snap->ps, &oldFrame->ps);
	}
}

/*
===============
CG_SetEntityNextState

Determine if the entity can be interpolated between the states
present in cg.snap and cg,nextSnap
===============
*/
static void CG_SetEntityNextState(centity_t* cent, const entityState_t* state)
{
	cent->nextState = state;

	// since we can't interpolate ghoul2 stuff from one frame to another, I'm just going to copy the ghoul2 info directly into the current state now
	//	CGhoul2Info *currentModel = &state->ghoul2[1];
	//	cent->gent->ghoul2 = state->ghoul2;
	//	CGhoul2Info *newModel = &cent->gent->ghoul2[1];

	// if this frame is a teleport, or the entity wasn't in the
	// previous frame, don't interpolate
	if (!cent->currentValid || (cent->currentState.eFlags ^ state->eFlags) & EF_TELEPORT_BIT)
	{
		cent->interpolate = qfalse;
	}
	else
	{
		cent->interpolate = qtrue;
	}
}
#else
		// Remember time of snapshot this entity was last updated in
		cent->snapShotTime = cg.snap->serverTime;
	}

	// Clear nextSnap pointer
	cg.nextSnap = NULL;

	// Check for playerstate transition events
	if (oldFrame != NULL)
	{
		playerState_t* ops = &oldFrame->ps;
		const playerState_t* ps = &cg.snap->ps;

		// Teleporting checks are irrespective of prediction
		if (((ps->eFlags ^ ops->eFlags) & EF_TELEPORT_BIT) != 0)
		{
			cg.thisFrameTeleport = qtrue; // will be cleared by prediction code
		}

		// If we are not doing client-side movement prediction for any reason,
		// then the client events and view changes will be issued now
		if (cg.demoPlayback == qtrue ||
			(cg.snap->ps.pm_flags & PMF_FOLLOW) != 0 ||
			cg_noPredict.integer != 0 ||
			g_synchronousClients.integer != 0 ||
			CG_UsingEWeb() == qtrue)
		{
			CG_TransitionPlayerState(ps, ops);
		}
	}
}

/*
===================
CG_SetNextSnap

A new snapshot has just been read in from the client system.
===================
*/
extern void CGCam_Fade(vec4_t source, vec4_t dest, float duration);
#endif

/*
===================
CG_SetNextSnap

A new snapshot has just been read in from the client system.
===================
*/
static void CG_SetNextSnap(snapshot_t* snap)
{
	cg.nextSnap = snap;

#ifndef SP_GAME
	BG_PlayerStateToEntityState(&snap->ps, &cg_entities[snap->ps.clientNum].nextState, qfalse);
#endif

	// check for extrapolation errors
	for (int num = 0; num < snap->numEntities; num++)
	{
		const entityState_t* es = &snap->entities[num];
		centity_t* cent = &cg_entities[es->number];

#ifdef SP_GAME
		CG_SetEntityNextState(cent, es);
#else
		memcpy(&cent->nextState, es, sizeof(entityState_t));

		// if this frame is a teleport, or the entity wasn't in the
		// previous frame, don't interpolate
		if (!cent->currentValid || (cent->currentState.eFlags ^ es->eFlags) & EF_TELEPORT_BIT)
		{
			cent->interpolate = qfalse;
		}
		else
		{
			cent->interpolate = qtrue;
		}
#endif
	}

	// if the next frame is a teleport for the playerstate,
	if (cg.snap && (snap->ps.eFlags ^ cg.snap->ps.eFlags) & EF_TELEPORT_BIT)
	{
		cg.nextFrameTeleport = qtrue;
	}
	else
	{
		cg.nextFrameTeleport = qfalse;
	}

#ifdef SP_GAME
}

/*
========================
CG_ReadNextSnapshot

This is the only place new snapshots are requested
This may increment cg.processedSnapshotNum multiple
times if the client system fails to return a
valid snapshot.
========================
*/
static snapshot_t* CG_ReadNextSnapshot()
{
	snapshot_t* dest = nullptr;

	while (cg.processedSnapshotNum < cg.latestSnapshotNum)
	{
#else
	// if changing follow mode, don't interpolate
	if (cg.nextSnap->ps.clientNum != cg.snap->ps.clientNum)
	{
		cg.nextFrameTeleport = qtrue;
	}

	// if changing server restarts, don't interpolate
	if ((cg.nextSnap->snapFlags ^ cg.snap->snapFlags) & SNAPFLAG_SERVERCOUNT)
	{
		//hack to turn off camera fade on map_restarts
		vec4_t vec4_origin = { 0, 0, 0, 0 };
		CGCam_Fade(vec4_origin, vec4_origin, 0);
		cg.nextFrameTeleport = qtrue;
	}

	// sort out solid entities
	CG_BuildSolidList();
}

/*
========================
CG_ReadNextSnapshot

This is the only place new snapshots are requested
This may increment cgs.processedSnapshotNum multiple
times if the client system fails to return a
valid snapshot.
========================
*/
static snapshot_t* CG_ReadNextSnapshot(void)
{
	snapshot_t* dest = NULL;

	if (cg.latestSnapshotNum > cgs.processedSnapshotNum + 1000)
	{
		trap->Print("WARNING: CG_ReadNextSnapshot: way out of range, %i > %i\n",
			cg.latestSnapshotNum, cgs.processedSnapshotNum);
	}

	while (cgs.processedSnapshotNum < cg.latestSnapshotNum)
	{
#endif
		// decide which of the two slots to load it into
		if (cg.snap == &cg.activeSnapshots[0])
		{
			dest = &cg.activeSnapshots[1];
		}
		else
		{
			dest = &cg.activeSnapshots[0];
		}

		// try to read the snapshot from the client system
#ifdef SP_GAME
		cg.processedSnapshotNum++;
		const qboolean r = cgi_GetSnapshot(cg.processedSnapshotNum, dest);

		// if it succeeded, return
		if (r)
		{
			return dest;
		}

		// a GetSnapshot will return failure if the snapshot
		// never arrived, or  is so old that its entities
		// have been shoved off the end of the circular
		// buffer in the client system.

		// record as a dropped packet
		//		CG_AddLagometerSnapshotInfo( NULL );

		// If there are additional snapshots, continue trying to
		// read them.
	}

	// nothing left to read
	return nullptr;
}

/*
=================
CG_RestartLevel

A tournement restart will clear everything, but doesn't
require a reload of all the media
=================
*/
extern void CG_LinkCentsToGents();

static void CG_RestartLevel()
{
	const int snapshotNum = cg.processedSnapshotNum;

	memset(cg_entities, 0, sizeof cg_entities);
	CG_Init_CG();

	CG_LinkCentsToGents();
	CG_InitLocalEntities();
	CG_InitMarkPolys();

	// regrab the first snapshot of the restart

	cg.processedSnapshotNum = snapshotNum;
	const int r = cgi_GetSnapshot(cg.processedSnapshotNum, &cg.activeSnapshots[0]);
	if (!r)
	{
		CG_Error("cgi_GetSnapshot failed on restart");
	}

	CG_SetInitialSnapshot(&cg.activeSnapshots[0]);
	cg.time = cg.snap->serverTime;
}

/*
============
CG_ProcessSnapshots

We are trying to set up a renderable view, so determine
what the simulated time is, and try to get snapshots
both before and after that time if available.

If we don't have a valid cg.snap after exiting this function,
then a 3D game view cannot be rendered.  This should only happen
right after the initial connection.  After cg.snap has been valid
once, it will never turn invalid.

Even if cg.snap is valid, cg.nextSnap may not be, if the snapshot
hasn't arrived yet (it becomes an extrapolating situation instead
of an interpolating one)

============
*/
void CG_ProcessSnapshots()
{
#else
		cgs.processedSnapshotNum++;
		const qboolean r = trap->GetSnapshot(cgs.processedSnapshotNum, dest);

		// FIXME: why would trap->GetSnapshot return a snapshot with the same server time
		if (cg.snap && r && dest->serverTime == cg.snap->serverTime)
		{
			//According to dumbledore, this situation occurs when you're playing back a demo that was record when
			//the game was running in local mode.  As such, we need to skip those snaps or the demo looks laggy.
			if (cg.demoPlayback)
			{
				continue;
			}
		}

		// if it succeeded, return
		if (r)
		{
			CG_AddLagometerSnapshotInfo(dest);
			return dest;
		}

		// a GetSnapshot will return failure if the snapshot
		// never arrived, or  is so old that its entities
		// have been shoved off the end of the circular
		// buffer in the client system.

		// record as a dropped packet
		CG_AddLagometerSnapshotInfo(NULL);

		// If there are additional snapshots, continue trying to
		// read them.
	}

	// nothing left to read
	return NULL;
}

/*
============
CG_ProcessSnapshots

We are trying to set up a renderable view, so determine
what the simulated time is, and try to get snapshots
both before and after that time if available.

If we don't have a valid cg.snap after exiting this function,
then a 3D game view cannot be rendered.  This should only happen
right after the initial connection.  After cg.snap has been valid
once, it will never turn invalid.

Even if cg.snap is valid, cg.nextSnap may not be, if the snapshot
hasn't arrived yet (it becomes an extrapolating situation instead
of an interpolating one)

============
*/
void CG_ProcessSnapshots(void)
{
#endif
	snapshot_t* snap = NULL;
	int n = 0;

	// ------------------------------------------------------------------
	// Query latest snapshot number from engine
	// ------------------------------------------------------------------
	cgi_GetCurrentSnapshotNumber(&n, &cg.latestSnapshotTime);

	if (n != cg.latestSnapshotNum)
	{
		if (n < cg.latestSnapshotNum)
		{
#ifdef SP_GAME
			CG_Error("CG_ProcessSnapshots: n < cg.latestSnapshotNum");
			return; // unreachable, but required for static analysis
		}

		cg.latestSnapshotNum = n;
	}

	// ------------------------------------------------------------------
	// If we have not yet received our first snapshot, try to read it.
	// ------------------------------------------------------------------
	if (cg.snap == NULL)
	{
#else
			Com_Printf(S_COLOR_RED "CG_ProcessSnapshots: n < cg.latestSnapshotNum — ignoring invalid snapshot.\n");
			return;
		}

		cg.latestSnapshotNum = n;
	}

	/*
	 * If we have yet to receive a snapshot, keep trying to read one.
	 * Once we have the first snapshot, cg.snap will be valid for the rest of the game.
	 */
	while (cg.snap == NULL)
	{
#endif
		snap = CG_ReadNextSnapshot();

		if (snap == NULL)
		{
			// Cannot continue until we get a snapshot
			return;
		}

#ifdef SP_GAME
		CG_SetInitialSnapshot(snap);
	}

	// ------------------------------------------------------------------
	// Main snapshot processing loop
	// ------------------------------------------------------------------
	while (qtrue)
	{
#else
		/* Set our weapon selection and other initial state from the first active snapshot */
		if ((snap->snapFlags & SNAPFLAG_NOT_ACTIVE) == 0)
		{
			CG_SetInitialSnapshot(snap);
		}
	}

	/* At this point we expect cg.snap to be non-NULL; still check defensively. */
	if (cg.snap == NULL)
	{
		Com_Printf(S_COLOR_RED "CG_ProcessSnapshots: cg.snap == NULL after initial read — aborting.\n");
		return;
	}

	/*
	 * Main loop: advance snapshots until we have a nextSnap with serverTime > cg.time,
	 * or until we run out of snapshots.
	 */
	for (;;)
	{
		/* Ensure cg.snap is valid before dereferencing it in any comparisons */
		if (cg.snap == NULL)
		{
			Com_Printf(S_COLOR_RED "CG_ProcessSnapshots: cg.snap became NULL unexpectedly — aborting loop.\n");
			break;
		}
#endif
		// If we do not have a next snapshot, try to read one
		if (cg.nextSnap == NULL)
		{
			snap = CG_ReadNextSnapshot();

			/* If no next snapshot available, we'll extrapolate from the current one */
			if (snap == NULL)
			{
				// No more snapshots available → extrapolate
				break;
			}

			CG_SetNextSnap(snap);

#ifdef SP_GAME
			// SAFETY: ensure nextSnap is valid before dereferencing
			if (cg.nextSnap == NULL)
			{
				CG_Error("CG_ProcessSnapshots: cg.nextSnap became NULL after CG_SetNextSnap");
				return;
			}

			// Level restart detection
			if (cg.nextSnap->serverTime < cg.snap->serverTime)
			{
				CG_RestartLevel();
				continue;
			}
		}

		// If our current time is before nextSnap, we can interpolate
		if (cg.time < cg.nextSnap->serverTime)
		{
			break;
		}

		// We have passed the transition point → advance snapshot
		CG_TransitionSnapshot();
	}

	// ------------------------------------------------------------------
	// Time correction logic
	// ------------------------------------------------------------------
	if (cg.snap != NULL && cg.snap->serverTime > cg.time)
	{
		cg.time = cg.snap->serverTime;
#if _DEBUG
		Com_Printf("CG_ProcessSnapshots: corrected cg.time to cg.snap->serverTime\n");
#endif
	}

	if (cg.nextSnap != NULL && cg.nextSnap->serverTime <= cg.time)
	{
		cg.time = cg.nextSnap->serverTime - 1;
#if _DEBUG
		Com_Printf("CG_ProcessSnapshots: corrected cg.time to nextSnap->serverTime - 1\n");
#endif
	}

	// ------------------------------------------------------------------
	// Final validity assertions
	// ------------------------------------------------------------------
	if (cg.snap == NULL)
	{
		CG_Error("CG_ProcessSnapshots: cg.snap == NULL");
		return;
	}

	if (cg.snap->serverTime > cg.time)
	{
		CG_Error("CG_ProcessSnapshots: cg.snap->serverTime > cg.time");
		return;
#else
			/* If time went backwards, treat as a level restart and abort */
			if (cg.nextSnap != NULL && cg.nextSnap->serverTime < cg.snap->serverTime)
			{
				Com_Printf(S_COLOR_RED "CG_ProcessSnapshots: Server time went backwards — aborting.\n");
				cg.nextSnap = NULL;
				return;
			}
		}

		/* Defensive: cg.nextSnap may still be NULL if CG_SetNextSnap failed */
		if (cg.nextSnap == NULL)
		{
			/* No next snapshot available — extrapolate */
			break;
		}

		/* Ensure both snapshots are valid before comparing serverTime */
		if (cg.snap == NULL || cg.nextSnap == NULL)
		{
			/* If either is NULL, break out and avoid dereference */
			break;
		}

		/* If our current time lies between snap and nextSnap, we can interpolate */
		if (cg.time >= cg.snap->serverTime && cg.time < cg.nextSnap->serverTime)
		{
			break;
		}

		/* We've passed the transition point: advance the snapshots */
		CG_TransitionSnapshot();
	}

	/* Final validation before returning */
	if (cg.snap == NULL)
	{
		Com_Printf(S_COLOR_RED "CG_ProcessSnapshots: cg.snap == NULL — aborting.\n");
		return;
	}

	/* If time is earlier than the snapshot (can happen after vid_restart), clamp it */
	if (cg.time < cg.snap->serverTime)
	{
		cg.time = cg.snap->serverTime;
#endif
	}

	/* If nextSnap is stale (serverTime <= current time), clear it */
	if (cg.nextSnap != NULL && cg.nextSnap->serverTime <= cg.time)
	{
#ifdef SP_GAME
		CG_Error("CG_ProcessSnapshots: cg.nextSnap->serverTime <= cg.time");
		return;
	}
}
#else
		Com_Printf(S_COLOR_RED "CG_ProcessSnapshots: cg.nextSnap->serverTime <= cg.time — clearing nextSnap.\n");
		cg.nextSnap = NULL;
	}
}
#endif
