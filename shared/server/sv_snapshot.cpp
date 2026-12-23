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

#ifdef SP_GAME
#include "server/exe_headers.h"

#include "client/vmachine.h"
#endif
#include "server/server.h"

#ifdef SP_GAME
/*
=============================================================================

Delta encode a client frame onto the network channel

A normal server packet will look like:

4	sequence number (high bit set if an oversize fragment)
<optional reliable commands>
1	svc_snapshot
4	last client reliable command
4	serverTime
1	lastframe for delta compression
1	snapFlags
1	areaBytes
<areabytes>
<playerstate>
<packetentities>

=============================================================================
*/

/*
=============
SV_EmitPacketEntities

Writes a delta update of an entityState_t list to the message.
=============
*/
static void SV_EmitPacketEntities(const clientSnapshot_t* from, const clientSnapshot_t* to, msg_t* msg)
{
#else
#include "qcommon/cm_public.h"

#include <memory>

/*
=============================================================================

Delta encode a client frame onto the network channel

A normal server packet will look like:

4	sequence number (high bit set if an oversize fragment)
<optional reliable commands>
1	svc_snapshot
4	last client reliable command
4	serverTime
1	lastframe for delta compression
1	snapFlags
1	areaBytes
<areabytes>
<playerstate>
<packetentities>

=============================================================================
*/

/*
=============
SV_EmitPacketEntities

Writes a delta update of an entityState_t list to the message.
=============
*/
static void SV_EmitPacketEntities(clientSnapshot_t* from, clientSnapshot_t* to, msg_t* msg)
{
#endif
	int oldnum = 0, newnum = 0;
	int from_num_entities = 0;

	// generate the delta update
	if (!from)
	{
		from_num_entities = 0;
	}
	else
	{
		from_num_entities = from->num_entities;
	}

#ifdef SP_GAME
	const entityState_t* newent = nullptr;
	const entityState_t* oldent = nullptr;
	int newindex = 0;
	int oldindex = 0;
	const int num2_send = to->num_entities >= svs.numSnapshotEntities ? svs.numSnapshotEntities : to->num_entities;

	while (newindex < num2_send || oldindex < from_num_entities)
	{
		if (newindex >= num2_send)
		{
#else
	entityState_t* newent = nullptr;
	entityState_t* oldent = nullptr;
	int newindex = 0;
	int oldindex = 0;
	while (newindex < to->num_entities || oldindex < from_num_entities)
	{
		if (newindex >= to->num_entities)
		{
#endif
			newnum = 9999;
		}
		else
		{
			newent = &svs.snapshotEntities[(to->first_entity + newindex) % svs.numSnapshotEntities];
			newnum = newent->number;
		}

		if (oldindex >= from_num_entities)
		{
			oldnum = 9999;
		}
		else
		{
			oldent = &svs.snapshotEntities[(from->first_entity + oldindex) % svs.numSnapshotEntities];
			oldnum = oldent->number;
		}

		if (newnum == oldnum)
		{
			// delta update from old position
			// because the force parm is qfalse, this will not result
			// in any bytes being emited if the entity has not changed at all
#ifdef SP_GAME
			MSG_WriteEntity(msg, newent, 0);
#else
			MSG_WriteDeltaEntity(msg, oldent, newent, qfalse);
#endif
			oldindex++;
			newindex++;
			continue;
		}

		if (newnum < oldnum)
		{
			// this is a new entity, send it from the baseline
#ifdef SP_GAME
			MSG_WriteEntity(msg, newent, 0);
			newindex++;
			continue;
		}

		if (newnum > oldnum)
		{
			// the old entity isn't present in the new message
			if (oldent)
			{
				MSG_WriteEntity(msg, nullptr, oldent->number);
			}
#else
			if (newnum < 0 || newnum >= MAX_GENTITIES) // never: entity numbers are < MAX_GENTITIES (lets the analyser see the svEntities index is valid, C6385)
			{
				Com_Error(ERR_DROP, "SV_EmitPacketEntities: bad entity number %i", newnum);
			}
			MSG_WriteDeltaEntity(msg, &sv.svEntities[newnum].baseline, newent, qtrue);
			newindex++;
			continue;
		}

		if (newnum > oldnum)
		{
			// the old entity isn't present in the new message
			MSG_WriteDeltaEntity(msg, oldent, nullptr, qtrue);
#endif
			oldindex++;
		}
	}

	MSG_WriteBits(msg, MAX_GENTITIES - 1, GENTITYNUM_BITS); // end of packetentities
}

/*
==================
SV_WriteSnapshotToClient
==================
*/
static void SV_WriteSnapshotToClient(client_t* client, msg_t* msg)
{
	clientSnapshot_t* oldframe = nullptr;
	int lastframe = 0;

	// this is the snapshot we are creating
	clientSnapshot_t* frame = &client->frames[client->netchan.outgoingSequence & PACKET_MASK];

#ifdef SP_GAME
	// try to use a previous frame as the source for delta compressing the snapshot
	if (client->deltaMessage <= 0 || client->state != CS_ACTIVE)
	{
		// client is asking for a retransmit
		oldframe = nullptr;
		lastframe = 0;
	}
	else if (client->netchan.outgoingSequence - client->deltaMessage
		>= PACKET_BACKUP - 3)
	{
#else
	// bots never acknowledge, but it doesn't matter since the only use case is for serverside demos
	// in which case we can delta against the very last message every time
	const int deltaMessage = client->deltaMessage;
	if (client->demo.isBot)
	{
		client->deltaMessage = client->netchan.outgoingSequence;
	}

	// try to use a previous frame as the source for delta compressing the snapshot
	if (deltaMessage <= 0 || client->state != CS_ACTIVE)
	{
		// client is asking for a retransmit
		oldframe = nullptr;
		lastframe = 0;
	}
	else if (client->netchan.outgoingSequence - deltaMessage
		>= PACKET_BACKUP - 3)
	{
#endif
		// client hasn't gotten a good message through in a long time
		Com_DPrintf("%s: Delta request from out of date packet.\n", client->name);
		oldframe = nullptr;
		lastframe = 0;
	}
#ifdef SP_GAME
	else
	{
		// we have a valid snapshot to delta from
		oldframe = &client->frames[client->deltaMessage & PACKET_MASK];
		lastframe = client->netchan.outgoingSequence - client->deltaMessage;
#else
	else if (client->demo.demorecording && client->demo.demowaiting)
	{
		// demo is waiting for a non-delta-compressed frame for this client, so don't delta compress
		oldframe = nullptr;
		lastframe = 0;
	}
	else if (client->demo.minDeltaFrame > deltaMessage)
	{
		// we saved a non-delta frame to the demo and sent it to the client, but the client didn't ack it
		// we can't delta against an old frame that's not in the demo without breaking the demo.  so send
		// non-delta frames until the client acks.
		oldframe = nullptr;
		lastframe = 0;
	}
	else
	{
		// we have a valid snapshot to delta from
		oldframe = &client->frames[deltaMessage & PACKET_MASK];
		lastframe = client->netchan.outgoingSequence - deltaMessage;
#endif

		// the snapshot's entities may still have rolled off the buffer, though
		if (oldframe->first_entity <= svs.nextSnapshotEntities - svs.numSnapshotEntities)
		{
			Com_DPrintf("%s: Delta request from out of date entities.\n", client->name);
			oldframe = nullptr;
			lastframe = 0;
		}
	}

#ifdef SP_GAME
	MSG_WriteByte(msg, svc_snapshot);

	// let the client know which reliable clientCommands we have received
	MSG_WriteLong(msg, client->lastClientCommand);

	// send over the current server time so the client can drift
	// its view of time to try to match
	MSG_WriteLong(msg, sv.time);

	// we must write a message number, because recorded demos won't have
	// the same network message sequences
	MSG_WriteLong(msg, client->netchan.outgoingSequence);
	MSG_WriteByte(msg, lastframe); // what we are delta'ing from
	MSG_WriteLong(msg, client->cmdNum); // we have executed up to here

	const int snap_flags = client->droppedCommands << 1;
	client->droppedCommands = qfalse;
#else
	if (oldframe == nullptr)
	{
		if (client->demo.demowaiting)
		{
			// this is a non-delta frame, so we can delta against it in the demo
			client->demo.minDeltaFrame = client->netchan.outgoingSequence;
		}
		client->demo.demowaiting = qfalse;
	}

	MSG_WriteByte(msg, svc_snapshot);

	// NOTE, MRE: now sent at the start of every message from server to client
	// let the client know which reliable clientCommands we have received
	//MSG_WriteLong( msg, client->lastClientCommand );

	// send over the current server time so the client can drift
	// its view of time to try to match
	if (client->oldServerTime &&
		!(client->demo.demorecording && client->demo.isBot))
	{
		// The server has not yet got an acknowledgement of the
		// new gamestate from this client, so continue to send it
		// a time as if the server has not restarted. Note from
		// the client's perspective this time is strictly speaking
		// incorrect, but since it'll be busy loading a map at
		// the time it doesn't really matter.
		MSG_WriteLong(msg, sv.time + client->oldServerTime);
	}
	else
	{
		MSG_WriteLong(msg, sv.time);
	}

	// what we are delta'ing from
	MSG_WriteByte(msg, lastframe);

	int snap_flags = svs.snapFlagServerBit;
	if (client->rateDelayed)
	{
		snap_flags |= SNAPFLAG_RATE_DELAYED;
	}
	if (client->state != CS_ACTIVE)
	{
		snap_flags |= SNAPFLAG_NOT_ACTIVE;
	}
#endif

	MSG_WriteByte(msg, snap_flags);

	// send over the areabits
	MSG_WriteByte(msg, frame->areabytes);
	MSG_WriteData(msg, frame->areabits, frame->areabytes);

	// delta encode the playerstate
	if (oldframe)
	{
#ifdef SP_GAME
		MSG_WriteDeltaPlayerstate(msg, &oldframe->ps, &frame->ps);
	}
	else
	{
		MSG_WriteDeltaPlayerstate(msg, nullptr, &frame->ps);
#else
#ifdef _ONEBIT_COMBO
		MSG_WriteDeltaPlayerstate(msg, &oldframe->ps, &frame->ps, frame->pDeltaOneBit, frame->pDeltaNumBit);
#else
		MSG_WriteDeltaPlayerstate(msg, &oldframe->ps, &frame->ps);
#endif
		if (frame->ps.m_iVehicleNum)
		{
			//then write the vehicle's playerstate too
			if (!oldframe->ps.m_iVehicleNum)
			{
				//if last frame didn't have vehicle, then the old vps isn't gonna delta
				//properly (because our vps on the client could be anything)
#ifdef _ONEBIT_COMBO
				MSG_WriteDeltaPlayerstate(msg, NULL, &frame->vps, NULL, NULL, qtrue);
#else
				MSG_WriteDeltaPlayerstate(msg, nullptr, &frame->vps, qtrue);
#endif
			}
			else
			{
#ifdef _ONEBIT_COMBO
				MSG_WriteDeltaPlayerstate(msg, &oldframe->vps, &frame->vps, frame->pDeltaOneBitVeh, frame->pDeltaNumBitVeh, qtrue);
#else
				MSG_WriteDeltaPlayerstate(msg, &oldframe->vps, &frame->vps, qtrue);
#endif
			}
		}
	}
	else
	{
#ifdef _ONEBIT_COMBO
		MSG_WriteDeltaPlayerstate(msg, NULL, &frame->ps, NULL, NULL);
#else
		MSG_WriteDeltaPlayerstate(msg, nullptr, &frame->ps);
#endif
		if (frame->ps.m_iVehicleNum)
		{
			//then write the vehicle's playerstate too
#ifdef _ONEBIT_COMBO
			MSG_WriteDeltaPlayerstate(msg, NULL, &frame->vps, NULL, NULL, qtrue);
#else
			MSG_WriteDeltaPlayerstate(msg, nullptr, &frame->vps, qtrue);
#endif
		}
#endif
	}

	// delta encode the entities
	SV_EmitPacketEntities(oldframe, frame, msg);

#ifdef SP_GAME
}

/*
==================
SV_UpdateServerCommandsToClient

(re)send all server commands the client hasn't acknowledged yet
==================
*/
static void SV_UpdateServerCommandsToClient(const client_t* client, msg_t* msg)
{
	// write any unacknowledged serverCommands
	for (int i = client->reliableAcknowledge + 1; i <= client->reliableSequence; i++)
	{
#else
	// padding for rate debugging
	if (sv_padPackets->integer)
	{
		for (int i = 0; i < sv_padPackets->integer; i++)
		{
			MSG_WriteByte(msg, svc_nop);
		}
	}
}

/*
==================
SV_UpdateServerCommandsToClient

(re)send all server commands the client hasn't acknowledged yet
==================
*/
void SV_UpdateServerCommandsToClient(client_t* client, msg_t* msg)
{
	int reliableAcknowledge = 0;

	if (client->demo.isBot && client->demo.demorecording)
	{
		reliableAcknowledge = client->demo.botReliableAcknowledge;
	}
	else
	{
		reliableAcknowledge = client->reliableAcknowledge;
	}

	// write any unacknowledged serverCommands
	for (int i = reliableAcknowledge + 1; i <= client->reliableSequence; i++)
	{
#endif
		MSG_WriteByte(msg, svc_serverCommand);
		MSG_WriteLong(msg, i);
		MSG_WriteString(msg, client->reliableCommands[i & MAX_RELIABLE_COMMANDS - 1]);
	}
#ifdef SP_GAME
}

/*
=============================================================================

Build a client snapshot structure

=============================================================================
*/

constexpr auto MAX_SNAPSHOT_ENTITIES = 1024;
using snapshotentity_numbers_t = struct
{
#else
	client->reliableSent = client->reliableSequence;
}

/*
=============================================================================

Build a client snapshot structure

=============================================================================
*/

using snapshotentity_numbers_t = struct snapshotentity_numbers_s
{
#endif
	int numSnapshotEntities;
	int snapshotEntities[MAX_SNAPSHOT_ENTITIES];
};

/*
=======================
SV_Qsortentity_numbers
=======================
*/
#ifdef SP_GAME
static int SV_Qsortentity_numbers(const void* a, const void* b)
{
#else
static int QDECL SV_Qsortentity_numbers(const void* a, const void* b)
{
#endif
	const int* ea = (int*)a;
	const int* eb = (int*)b;

	if (*ea == *eb)
	{
		Com_Error(ERR_DROP, "SV_QsortEntityStates: duplicated entity");
	}

	if (*ea < *eb)
	{
		return -1;
	}

	return 1;
}

/*
===============
SV_AddEntToSnapshot
===============
*/
#ifdef SP_GAME
static void SV_AddEntToSnapshot(svEntity_t* sv_ent, const gentity_t* g_ent, snapshotentity_numbers_t* e_nums)
{
#else
static void SV_AddEntToSnapshot(svEntity_t* sv_ent, sharedEntity_t* g_ent, snapshotentity_numbers_t* e_nums)
{
#endif
	// if we have already added this entity to this snapshot, don't add again
	if (sv_ent->snapshotCounter == sv.snapshotCounter)
	{
		return;
	}
	sv_ent->snapshotCounter = sv.snapshotCounter;

	// if we are full, silently discard entities
	if (e_nums->numSnapshotEntities == MAX_SNAPSHOT_ENTITIES)
	{
		// (2026-12-01) say so once a map: entities in view were left out of a snapshot (they flicker / vanish)
		static int warned_server_id = -1;
		if (warned_server_id != sv.serverId)
		{
			warned_server_id = sv.serverId;
			Com_Printf(S_COLOR_YELLOW "WARNING: snapshot entity limit (%d) reached, entities in view were left out\n", MAX_SNAPSHOT_ENTITIES);
		}
		return;
	}

#ifdef SP_GAME
	if (sv.snapshotCounter & 1 && e_nums->numSnapshotEntities == svs.numSnapshotEntities - 1)
	{
		//we're full, and about to wrap around and stomp ents, so half the time send the first set without stomping.
		return;
	}
#endif

	e_nums->snapshotEntities[e_nums->numSnapshotEntities] = g_ent->s.number;
	e_nums->numSnapshotEntities++;
}

#ifdef SP_GAME
//rww - bg_public.h won't cooperate in here
#define EF_PERMANENT			0x00080000

float sv_sightRangeForLevel[6] =
{
	0, //FORCE_LEVEL_0
	1024.f, //FORCE_LEVEL_1
	2048.0f, //FORCE_LEVEL_2
	4096.0f, //FORCE_LEVEL_3
	4096.0f, //FORCE_LEVEL_4
	4096.0f //FORCE_LEVEL_5
};

static qboolean SV_PlayerCanSeeEnt(const gentity_t* ent, const int sightLevel)
{
	//return true if this ent is in view
	//NOTE: this is similar to the func CG_PlayerCanSeeCent in cg_players
	vec3_t view_org;
	if (!ent)
	{
		return qfalse;
	}
	if (VM_Call(CG_CAMERA_POS, view_org))
	{
		vec3_t view_angles;
		if (VM_Call(CG_CAMERA_ANG, view_angles))
		{
			vec3_t dir2_ent;
			vec3_t view_fwd;
			float dot = 0.25f; //1.0f;
			const float range = sv_sightRangeForLevel[sightLevel];

			VectorSubtract(ent->currentOrigin, view_org, dir2_ent);
			const float ent_dist = VectorNormalize(dir2_ent);

			if (ent->s.eFlags & EF_FORCE_VISIBLE)
			{
				//no dist check on them?
			}
			else
			{
				if (ent_dist < 128.0f)
				{
					//can always see them if they're really close
					return qtrue;
				}

				if (ent_dist > range)
				{
					//too far away to see them
					return qfalse;
				}
			}

			dot += (0.99f - dot) * ent_dist / range; //the farther away they are, the more in front they have to be

			AngleVectors(view_angles, view_fwd, nullptr, nullptr);
			if (DotProduct(view_fwd, dir2_ent) < dot)
			{
				return qfalse;
			}
			return qtrue;
		}
	}
	return qfalse;
}

/*
===============
SV_AddEntitiesVisibleFromPoint
===============
*/
static void SV_AddEntitiesVisibleFromPoint(vec3_t origin, clientSnapshot_t* frame,
	snapshotentity_numbers_t* e_nums, const qboolean portal)
{
	int i = 0;
	gentity_t* ent = nullptr;
	svEntity_t* sv_ent = nullptr;
	int l = 0;
	int clientarea = 0, clientcluster = 0;
	int leafnum = 0;
	const byte* clientpvs = nullptr;
	const byte* bitvector = nullptr;
#ifndef JK2_MODE
	qboolean sightOn = qfalse;
#endif

	// during an error shutdown message we may need to transmit
	// the shutdown message after the server has shutdown, so
	// specfically check for it
	if (!sv.state)
	{
		return;
	}

	leafnum = CM_PointLeafnum(origin);
	clientarea = CM_LeafArea(leafnum);
	clientcluster = CM_LeafCluster(leafnum);
#else
/*
===============
SV_AddEntitiesVisibleFromPoint
===============
*/
float g_svCullDist = -1.0f;

static void SV_AddEntitiesVisibleFromPoint(vec3_t origin, clientSnapshot_t* frame,
	snapshotentity_numbers_t* e_nums, qboolean portal)
{
	int i = 0;

	// during an error shutdown message we may need to transmit
	// the shutdown message after the server has shutdown, so
	// specfically check for it
	if (!sv.state)
	{
		return;
	}

	const int leafnum = CM_PointLeafnum(origin);
	const int clientarea = CM_LeafArea(leafnum);
	const int clientcluster = CM_LeafCluster(leafnum);
#endif

	// calculate the visible areas
	frame->areabytes = CM_WriteAreaBits(frame->areabits, clientarea);

#ifdef SP_GAME
	clientpvs = CM_ClusterPVS(clientcluster);

#ifndef JK2_MODE
	if (!portal)
	{
		//not if this if through a portal...???  James said to do this...
		if (frame->ps.forcePowersActive & 1 << FP_SEE)
		{
			sightOn = qtrue;
		}
	}
#endif // !JK2_MODE

	for (int e = 0; e < ge->num_entities; e++)
	{
		ent = SV_GentityNum(e);

		if (!ent->inuse)
		{
#else
	const byte* clientpvs = CM_ClusterPVS(clientcluster);

	for (int e = 0; e < sv.num_entities; e++)
	{
		sharedEntity_t* ent = SV_GentityNum(e);

		// never send entities that aren't linked in
		if (!ent->r.linked)
		{
#endif
			continue;
		}

		if (ent->s.eFlags & EF_PERMANENT)
		{
			// he's permanent, so don't send him down!
			continue;
		}

		if (ent->s.number != e)
		{
			Com_DPrintf("FIXING ENT->S.NUMBER!!!\n");
			ent->s.number = e;
		}

#ifdef SP_GAME
		// never send entities that aren't linked in
		if (!ent->linked)
		{
			continue;
		}

		// entities can be flagged to explicitly not be sent to the client
		if (ent->svFlags & SVF_NOCLIENT)
		{
			continue;
		}

		sv_ent = SV_SvEntityForGentity(ent);
#else
		// entities can be flagged to explicitly not be sent to the client
		if (ent->r.svFlags & SVF_NOCLIENT)
		{
			continue;
		}

		// entities can be flagged to be sent to only one client
		if (ent->r.svFlags & SVF_SINGLECLIENT)
		{
			if (ent->r.singleClient != frame->ps.clientNum)
			{
				continue;
			}
		}
		// entities can be flagged to be sent to everyone but one client
		if (ent->r.svFlags & SVF_NOTSINGLECLIENT)
		{
			if (ent->r.singleClient == frame->ps.clientNum)
			{
				continue;
			}
		}

		svEntity_t* sv_ent = SV_SvEntityForGentity(ent);
#endif

		// don't double add an entity through portals
		if (sv_ent->snapshotCounter == sv.snapshotCounter)
		{
			continue;
		}

#ifdef SP_GAME
		// broadcast entities are always sent, and so is the main player so we don't see noclip weirdness
		if (ent->svFlags & SVF_BROADCAST || !e)
		{
			SV_AddEntToSnapshot(sv_ent, ent, e_nums);
			continue;
		}

#ifndef JK2_MODE
		if (ent->s.isPortalEnt)
		{
			//rww - portal entities are always sent as well
			SV_AddEntToSnapshot(sv_ent, ent, e_nums);
			continue;
		}
#endif // !JK2_MODE

#ifndef JK2_MODE
		if (sightOn)
		{
			//force sight is on, sees through portals, so draw them always if in radius
			if (SV_PlayerCanSeeEnt(ent, frame->ps.forcePowerLevel[FP_SEE]))
			{
				//entity is visible
				SV_AddEntToSnapshot(sv_ent, ent, e_nums);
				continue;
			}
		}
#endif // !JK2_MODE
#else
		// entities can request not to be sent to certain clients (NOTE: always send to ourselves)
		if (e != frame->ps.clientNum && ent->r.svFlags & SVF_BROADCASTCLIENTS
			&& !(ent->r.broadcastClients[frame->ps.clientNum / 32] & 1 << frame->ps.clientNum % 32))
		{
			continue;
		}
		// broadcast entities are always sent, and so is the main player so we don't see noclip weirdness
		if (ent->r.svFlags & SVF_BROADCAST || e == frame->ps.clientNum
			|| ent->r.broadcastClients[frame->ps.clientNum / 32] & 1 << frame->ps.clientNum % 32)
		{
			SV_AddEntToSnapshot(sv_ent, ent, e_nums);
			continue;
		}

		if (ent->s.isPortalEnt)
		{
			//rww - portal entities are always sent as well
			SV_AddEntToSnapshot(sv_ent, ent, e_nums);
			continue;
		}
#endif

		// ignore if not touching a PV leaf
		// check area
		if (!CM_AreasConnected(clientarea, sv_ent->areanum))
		{
			// doors can legally straddle two areas, so
			// we may need to check another one
			if (!CM_AreasConnected(clientarea, sv_ent->areanum2))
			{
				continue; // blocked by a door
			}
		}

#ifdef SP_GAME
		bitvector = clientpvs;

		// check individual leafs
		if (!sv_ent->numClusters)
		{
			continue;
		}
		l = 0;
#else
		const byte* bitvector = clientpvs;

		// check individual leafs
		if (!sv_ent->numClusters)
		{
			continue;
		}
		int l = 0;
#endif

		for (i = 0; i < sv_ent->numClusters; i++)
		{
			l = sv_ent->clusternums[i];
			if (bitvector[l >> 3] & 1 << (l & 7))
			{
				break;
			}
		}

		// if we haven't found it to be visible,
		// check overflow clusters that coudln't be stored
		if (i == sv_ent->numClusters)
		{
			if (sv_ent->lastCluster)
			{
				for (; l <= sv_ent->lastCluster; l++)
				{
					if (bitvector[l >> 3] & 1 << (l & 7))
					{
						break;
					}
				}
				if (l == sv_ent->lastCluster)
				{
					continue; // not visible
				}
			}
			else
			{
				continue;
			}
		}

#ifdef SP_GAME
		// add it
		SV_AddEntToSnapshot(sv_ent, ent, e_nums);

		// if its a portal entity, add everything visible from its camera position
		if (ent->svFlags & SVF_PORTAL)
		{
#else
		if (g_svCullDist != -1.0f)
		{
			vec3_t difference;
			//do a distance cull check
			VectorAdd(ent->r.absmax, ent->r.absmin, difference);
			VectorScale(difference, 0.5f, difference);
			VectorSubtract(origin, difference, difference);
			const float length = VectorLength(difference);

			// calculate the diameter
			VectorSubtract(ent->r.absmax, ent->r.absmin, difference);
			const float radius = VectorLength(difference);
			if (length - radius >= g_svCullDist)
			{
				//then don't add it
				continue;
			}
		}

		// add it
		SV_AddEntToSnapshot(sv_ent, ent, e_nums);

		// if its a portal entity, add everything visible from its camera position
		if (ent->r.svFlags & SVF_PORTAL)
		{
			if (ent->s.generic1)
			{
				vec3_t dir;
				VectorSubtract(ent->s.origin, origin, dir);
				if (VectorLengthSquared(dir) > static_cast<float>(ent->s.generic1) * ent->s.generic1)
				{
					continue;
				}
			}
#endif
			SV_AddEntitiesVisibleFromPoint(ent->s.origin2, frame, e_nums, qtrue);
		}
	}
}

#ifdef SP_GAME
/*
=============
SV_BuildClientSnapshot

Decides which entities are going to be visible to the client, and
copies off the playerstate and areabits.

This properly handles multiple recursive portals, but the render
currently doesn't.

For viewing through other player's eyes, clent can be something other than client->gentity
=============
*/
static clientSnapshot_t* SV_BuildClientSnapshot(client_t* client)
{
	vec3_t org;
	snapshotentity_numbers_t entity_numbers;
	int i = 0;
#else
/*
=============
SV_BuildClientSnapshot

Decides which entities are going to be visible to the client, and
copies off the playerstate and areabits.

This properly handles multiple recursive portals, but the render
currently doesn't.

For viewing through other player's eyes, client can be something other than client->gentity
=============
*/
static void SV_BuildClientSnapshot(client_t* client)
{
	vec3_t org;
	snapshotentity_numbers_t entity_numbers{};
	int i = 0;
	sharedEntity_t* ent = nullptr;
	entityState_t* state = nullptr;
	svEntity_t* svEnt = nullptr;
#endif

	// bump the counter used to prevent double adding
	sv.snapshotCounter++;

	// this is the frame we are creating
	clientSnapshot_t* frame = &client->frames[client->netchan.outgoingSequence & PACKET_MASK];

	// clear everything in this snapshot
	entity_numbers.numSnapshotEntities = 0;
#ifdef SP_GAME
	memset(frame->areabits, 0, sizeof frame->areabits);

	const gentity_t* clent = client->gentity;
	if (!clent)
	{
		return frame;
	}

	// grab the current playerState_t
	frame->ps = *clent->client;

	// this stops the main client entity playerstate from being sent across, which has the effect of breaking
	// looping sounds for the main client. So I took it out.
	/*	{
			int							clientNum;
			svEntity_t					*svEnt;
			clientNum = frame->ps.clientNum;
			if ( clientNum < 0 || clientNum >= MAX_GENTITIES ) {
				Com_Error( ERR_DROP, "SV_SvEntityForGentity: bad gEnt" );
			}
			svEnt = &sv.svEntities[ clientNum ];
			// never send client's own entity, because it can
			// be regenerated from the playerstate
			svEnt->snapshotCounter = sv.snapshotCounter;
		}
	*/
	// find the client's viewpoint

	//if in camera mode use camera position instead
	if (VM_Call(CG_CAMERA_POS, org))
	{
		//org[2] += clent->client->viewheight;
	}
	else
	{
		VectorCopy(clent->client->origin, org);
		org[2] += clent->client->viewheight;

		//============
		// need to account for lean, or areaportal doors don't draw properly... -slc
		if (frame->ps.leanofs != 0)
		{
			vec3_t right;
			//add leaning offset
			vec3_t v3_view_angles;
			VectorCopy(clent->client->viewangles, v3_view_angles);
			v3_view_angles[2] += static_cast<float>(frame->ps.leanofs) / 2;
			AngleVectors(v3_view_angles, nullptr, right, nullptr);
			VectorMA(org, static_cast<float>(frame->ps.leanofs), right, org);
		}
		//============
	}
	VectorCopy(org, frame->ps.serverViewOrg);
	VectorCopy(org, clent->client->serverViewOrg);
#else
	Com_Memset(frame->areabits, 0, sizeof frame->areabits);

	frame->num_entities = 0;

	const sharedEntity_t* clent = client->gentity;
	if (!clent || client->state == CS_ZOMBIE)
	{
		return;
	}

	// grab the current playerState_t
	playerState_t* ps = SV_GameclientNum(client - svs.clients);
	frame->ps = *ps;
#ifdef _ONEBIT_COMBO
	frame->pDeltaOneBit = &ps->deltaOneBits;
	frame->pDeltaNumBit = &ps->deltaNumBits;
#endif

	if (ps->m_iVehicleNum)
	{
		//get the vehicle's playerstate too then
		sharedEntity_t* veh = SV_GentityNum(ps->m_iVehicleNum);

		if (veh && veh->playerState)
		{
			//Now VMA it and we've got ourselves a playerState
			auto vps = static_cast<playerState_t*>(VM_ArgPtr(reinterpret_cast<intptr_t>(veh->playerState)));

			frame->vps = *vps;
#ifdef _ONEBIT_COMBO
			frame->pDeltaOneBitVeh = &vps->deltaOneBits;
			frame->pDeltaNumBitVeh = &vps->deltaNumBits;
#endif
		}
	}

	// never send client's own entity, because it can
	// be regenerated from the playerstate
	const int clientNum = frame->ps.clientNum;
	if (clientNum < 0 || clientNum >= MAX_GENTITIES)
	{
		Com_Error(ERR_DROP, "SV_SvEntityForGentity: bad gEnt");
	}
	svEnt = &sv.svEntities[clientNum];
	svEnt->snapshotCounter = sv.snapshotCounter;

	// find the client's viewpoint
	VectorCopy(ps->origin, org);
	org[2] += ps->viewheight;
	SV_ViewPointInLevel(org);
#endif

	// add all the entities directly visible to the eye, which
	// may include portal entities that merge other viewpoints
	SV_AddEntitiesVisibleFromPoint(org, frame, &entity_numbers, qfalse);

#ifndef SP_GAME
	// A player who looks through another entity (ps.viewEntity: a droid he steers, a security camera) also gets what is
	// visible from there, as from a portal's second viewpoint. (SP asks the game for the camera position.)
	if (ps->viewEntity > 0 && ps->viewEntity < ENTITYNUM_WORLD)
	{
		sharedEntity_t* viewEnt = SV_GentityNum(ps->viewEntity);

		if (viewEnt && viewEnt->r.linked)
		{
			vec3_t viewOrg;
			VectorCopy(viewEnt->r.currentOrigin, viewOrg);
			SV_AddEntitiesVisibleFromPoint(viewOrg, frame, &entity_numbers, qtrue);
		}
	}
#endif

	// if there were portals visible, there may be out of order entities
	// in the list which will need to be resorted for the delta compression
	// to work correctly.  This also catches the error condition
	// of an entity being included twice.
	qsort(entity_numbers.snapshotEntities, entity_numbers.numSnapshotEntities,
		sizeof entity_numbers.snapshotEntities[0], SV_Qsortentity_numbers);

	// now that all viewpoint's areabits have been OR'd together, invert
	// all of them to make it a mask vector, which is what the renderer wants
	for (i = 0; i < MAX_MAP_AREA_BYTES / 4; i++)
	{
		reinterpret_cast<int*>(frame->areabits)[i] = reinterpret_cast<int*>(frame->areabits)[i] ^ -1;
	}

	// copy the entity states out
	frame->num_entities = 0;
	frame->first_entity = svs.nextSnapshotEntities;
	for (i = 0; i < entity_numbers.numSnapshotEntities; i++)
	{
#ifdef SP_GAME
		const gentity_t* ent = SV_GentityNum(entity_numbers.snapshotEntities[i]);
		entityState_t* state = &svs.snapshotEntities[svs.nextSnapshotEntities % svs.numSnapshotEntities];
#else
		ent = SV_GentityNum(entity_numbers.snapshotEntities[i]);
		state = &svs.snapshotEntities[svs.nextSnapshotEntities % svs.numSnapshotEntities];
#endif
		*state = ent->s;
		svs.nextSnapshotEntities++;
#ifdef SP_GAME
		frame->num_entities++;
	}

	return frame;
}

/*
=======================
SV_SendMessageToClient

Called by SV_SendClientSnapshot and SV_SendClientGameState
=======================
*/
constexpr auto HEADER_RATE_BYTES = 48; // include our header, IP header, and some overhead;
void SV_SendMessageToClient(const msg_t* msg, client_t* client)
{
	// record information about the message
	client->frames[client->netchan.outgoingSequence & PACKET_MASK].messageSize = msg->cursize;
	client->frames[client->netchan.outgoingSequence & PACKET_MASK].messageSent = sv.time;

	// send the datagram
	Netchan_Transmit(&client->netchan, msg->cursize, msg->data);
}

/*
=======================
SV_SendClientEmptyMessage

This is just an empty message so that we can tell if
the client dropped the gamestate that went out before
=======================
*/
static void SV_SendClientEmptyMessage(client_t* client)
{
	msg_t msg;
	byte buffer[10];

	MSG_Init(&msg, buffer, sizeof buffer);
	SV_SendMessageToClient(&msg, client);
}
#else
		// this should never hit, map should always be restarted first in SV_Frame
		if (svs.nextSnapshotEntities >= 0x7FFFFFFE)
		{
			Com_Error(ERR_FATAL, "svs.nextSnapshotEntities wrapped");
		}
		frame->num_entities++;
	}
}

/*
====================
SV_RateMsec

Return the number of msec a given size message is supposed
to take to clear, based on the current rate
====================
*/
#define	HEADER_RATE_BYTES	48		// include our header, IP header, and some overhead

static int SV_RateMsec(client_t* client, int messageSize)
{
	// individual messages will never be larger than fragment size
	if (messageSize > 1500)
	{
		messageSize = 1500;
	}
	int rate = client->rate;
	if (sv_maxRate->integer)
	{
		if (sv_maxRate->integer < 1000)
		{
			Cvar_Set("sv_MaxRate", "1000");
		}
		if (sv_maxRate->integer < rate)
		{
			rate = sv_maxRate->integer;
		}
	}
	if (sv_minRate->integer)
	{
		if (sv_minRate->integer < 1000)
		{
			Cvar_Set("sv_minRate", "1000");
		}
		if (sv_minRate->integer > rate)
		{
			rate = sv_minRate->integer;
		}
	}

	const int rateMsec = (messageSize + HEADER_RATE_BYTES) * 1000 / static_cast<int>(rate * com_timescale->value);

	return rateMsec;
}

extern void SV_WriteDemoMessage(client_t* cl, msg_t* msg, int headerBytes);
/*
=======================
SV_SendMessageToClient

Called by SV_SendClientSnapshot and SV_SendClientGameState
=======================
*/
void SV_SendMessageToClient(msg_t* msg, client_t* client)
{
	// MW - my attempt to fix illegible server message errors caused by
	// packet fragmentation of initial snapshot.
	while (client->state && client->netchan.unsentFragments)
	{
		// send additional message fragments if the last message
		// was too large to send at once
		Com_Printf("[ISM]SV_SendClientGameState() [1] for %s, writing out old fragments\n", client->name);
		SV_Netchan_TransmitNextFragment(&client->netchan);
	}

	// record information about the message
	client->frames[client->netchan.outgoingSequence & PACKET_MASK].messageSize = msg->cursize;
	client->frames[client->netchan.outgoingSequence & PACKET_MASK].messageSent = svs.time;
	client->frames[client->netchan.outgoingSequence & PACKET_MASK].messageAcked = -1;

	// save the message to demo.  this must happen before sending over network as that encodes the backing databuf
	if (client->demo.demorecording && !client->demo.demowaiting)
	{
		msg_t msgcopy = *msg;
		MSG_WriteByte(&msgcopy, svc_EOF);
		SV_WriteDemoMessage(client, &msgcopy, 0);
	}

	// bots need to have their snapshots built, but
	// they query them directly without needing to be sent
	if (client->demo.isBot)
	{
		client->netchan.outgoingSequence++;
		client->demo.botReliableAcknowledge = client->reliableSent;
		return;
	}

	// send the datagram
	SV_Netchan_Transmit(client, msg); //msg->cursize, msg->data );

	// set nextSnapshotTime based on rate and requested number of updates

	// local clients get snapshots every server frame
	// TTimo - https://zerowing.idsoftware.com/bugzilla/show_bug.cgi?id=491
	// added sv_lanForceRate check
	if (client->netchan.remoteAddress.type == NA_LOOPBACK || sv_lanForceRate->integer && Sys_IsLANAddress(
		client->netchan.remoteAddress))
	{
		client->nextSnapshotTime = svs.time + static_cast<int>(1000.0 / sv_fps->integer * com_timescale->value);
		return;
	}

	// normal rate / snapshotMsec calculation
	int rateMsec = SV_RateMsec(client, msg->cursize);

	if (rateMsec < client->snapshotMsec)
	{
		// never send more packets than this, no matter what the rate is at
		rateMsec = client->snapshotMsec;
		client->rateDelayed = qfalse;
	}
	else
	{
		client->rateDelayed = qtrue;
	}

	client->nextSnapshotTime = svs.time + static_cast<int>(rateMsec * com_timescale->value);

	// don't pile up empty snapshots while connecting
	if (client->state != CS_ACTIVE)
	{
		// a gigantic connection message may have already put the nextSnapshotTime
		// more than a second away, so don't shorten it
		// do shorten if client is downloading
		if (!*client->downloadName && client->nextSnapshotTime < svs.time + static_cast<int>(1000.0 * com_timescale->
			value))
		{
			client->nextSnapshotTime = svs.time + static_cast<int>(1000 * com_timescale->value);
		}
	}
}

/*
=======================
SV_BotSnapshotsWanted
=======================
*/
static qboolean sv_botSnapshotsAsked = qfalse;

void SV_BotSnapshotAsked(void)
{
	sv_botSnapshotsAsked = qtrue;
}

qboolean SV_BotSnapshotsWanted(void)
{
	static cvar_t* sv_botSnapshots = nullptr;
	if (!sv_botSnapshots)
	{
		sv_botSnapshots = Cvar_Get("sv_botSnapshots", "-1", CVAR_ARCHIVE_ND,
			"Build snapshots for bots: 1 = always (original), 0 = never, -1 = only once the game module reads one (BotGetSnapshotEntity)");
	}
	if (sv_botSnapshots->integer >= 0)
	{
		return sv_botSnapshots->integer ? qtrue : qfalse;
	}
	return sv_botSnapshotsAsked;
}

/*
=======================
SV_SendClientSnapshot

Also called by SV_FinalMessage

=======================
*/
extern cvar_t* fs_gamedirvar;
#endif

/*
=======================
SV_SendClientSnapshot
=======================
*/
/*
=================
SV_SendClientSnapshot

Builds and sends a snapshot to the client. Bots do not receive network
snapshots; they query the snapshot directly.
=================
*/
void SV_SendClientSnapshot(client_t* client)
{
#ifdef SP_GAME
	// ----------------------------------------------------------------------
	// Allocate large message buffer on heap to avoid MSVC C6262 (large stack frame)
	// ----------------------------------------------------------------------
	byte* msg_buf = static_cast<byte*>(malloc(MAX_MSGLEN));
	if (msg_buf == nullptr)
	{
		Com_Printf("SV_SendClientSnapshot ERROR: malloc failed for %d bytes\n", MAX_MSGLEN);
		return;
	}

	msg_t msg;

	// ----------------------------------------------------------------------
	// Build the snapshot (always required, even for bots)
	// ----------------------------------------------------------------------
	SV_BuildClientSnapshot(client);

	// ----------------------------------------------------------------------
	// Bots do not receive network snapshots
	// ----------------------------------------------------------------------
	if (client->gentity && (client->gentity->svFlags & SVF_BOT))
	{
		free(msg_buf);
		return;
	}

	// ----------------------------------------------------------------------
	// Initialize message buffer
	// ----------------------------------------------------------------------
	MSG_Init(&msg, msg_buf, MAX_MSGLEN);
	msg.allowoverflow = qtrue;
#else
	// heap, not stack (C6262). One buffer per call: this is re-entered when a Com_Error inside it
	// shuts the server down (SV_FinalMessage), so a static buffer is not safe. Not zeroed, as on the stack.
	const std::unique_ptr<byte[]> msg_buf(new byte[MAX_MSGLEN]);
	msg_t msg;

	if (!client->sentGamedir)
	{
		//rww - if this is the case then make sure there is an svc_setgame sent before this snap
		int i = 0;

		MSG_Init(&msg, msg_buf.get(), MAX_MSGLEN);

		//have to include this for each message.
		MSG_WriteLong(&msg, client->lastClientCommand);

		MSG_WriteByte(&msg, svc_setgame);

		const char* gamedir = FS_GetCurrentGameDir(true);

		while (gamedir[i])
		{
			MSG_WriteByte(&msg, gamedir[i]);
			i++;
		}
		MSG_WriteByte(&msg, 0);

		// MW - my attempt to fix illegible server message errors caused by
		// packet fragmentation of initial snapshot.
		//rww - reusing this code here
		while (client->state && client->netchan.unsentFragments)
		{
			// send additional message fragments if the last message
			// was too large to send at once
			Com_Printf("[ISM]SV_SendClientGameState() [1] for %s, writing out old fragments\n", client->name);
			SV_Netchan_TransmitNextFragment(&client->netchan);
		}

		// record information about the message
		client->frames[client->netchan.outgoingSequence & PACKET_MASK].messageSize = msg.cursize;
		client->frames[client->netchan.outgoingSequence & PACKET_MASK].messageSent = svs.time;
		client->frames[client->netchan.outgoingSequence & PACKET_MASK].messageAcked = -1;

		// send the datagram
		SV_Netchan_Transmit(client, &msg); //msg->cursize, msg->data );

		client->sentGamedir = qtrue;
	}

	// a bot's snapshot is only read through BotGetSnapshotEntity (and by a demo of it); our bots
	// never ask for it (BotAI_GetSnapshotEntity is unused), so skip building it. sv_botSnapshots:
	// -1 (default) = none until the game module reads one, 1 = always (original), 0 = never
	if (client->netchan.remoteAddress.type == NA_BOT && !SV_BotSnapshotsWanted()
		&& !client->demo.demorecording && !(sv_autoDemo->integer && sv_autoDemoBots->integer))
	{
		return;
	}

	// build the snapshot
	SV_BuildClientSnapshot(client);

	if (sv_autoDemo->integer && !client->demo.demorecording)
	{
		if (client->netchan.remoteAddress.type != NA_BOT || sv_autoDemoBots->integer)
		{
			SV_BeginAutoRecordDemos();
		}
	}

	// bots need to have their snapshots built, but
	// they query them directly without needing to be sent
	if (client->netchan.remoteAddress.type == NA_BOT && !client->demo.demorecording)
	{
		return;
	}

	MSG_Init(&msg, msg_buf.get(), MAX_MSGLEN);
	msg.allowoverflow = qtrue;

	// NOTE, MRE: all server->client messages now acknowledge
	// let the client know which reliable clientCommands we have received
	MSG_WriteLong(&msg, client->lastClientCommand);
#endif

	// ----------------------------------------------------------------------
	// (Re)send any reliable server commands
	// ----------------------------------------------------------------------
	SV_UpdateServerCommandsToClient(client, &msg);

	// ----------------------------------------------------------------------
	// Write entityState_t and playerState_t to the snapshot
	// ----------------------------------------------------------------------
	SV_WriteSnapshotToClient(client, &msg);

#ifdef SP_GAME
	// ----------------------------------------------------------------------
	// Check for overflow
	// ----------------------------------------------------------------------
	if (msg.overflowed == qtrue)
	{
#else
	// (DH 2026-12-07) the voice of the others he hears, since his last snapshot
	SV_VoipWrite(client, &msg);

	// Add any download data if the client is downloading
	SV_WriteDownloadToClient(client, &msg);

	// check for overflow
	if (msg.overflowed)
	{
#endif
		Com_Printf("WARNING: msg overflowed for %s\n", client->name);
		MSG_Clear(&msg);
	}

	// ----------------------------------------------------------------------
	// Deliver snapshot to client
	// ----------------------------------------------------------------------
	SV_SendMessageToClient(&msg, client);

#ifdef SP_GAME
	// ----------------------------------------------------------------------
	// Cleanup heap buffer
	// ----------------------------------------------------------------------
	free(msg_buf);
}

/*
=======================
SV_SendClientMessages
=======================
*/
void SV_SendClientMessages()
{
	int i = 0;
	client_t* c = nullptr;

	// send a message to each connected client
	for (i = 0, c = svs.clients; i < 1; i++, c++)
	{
		if (!c->state)
		{
			continue; // not connected
		}

		if (c->state != CS_ACTIVE)
		{
			if (c->state != CS_ZOMBIE)
			{
				SV_SendClientEmptyMessage(c);
			}
#else
}

/*
=======================
SV_SendClientMessages
=======================
*/
void SV_SendClientMessages(void)
{
	int i = 0;
	client_t* c = nullptr;

	// send a message to each connected client
	for (i = 0, c = svs.clients; i < sv_maxclients->integer; i++, c++)
	{
		if (!c->state)
		{
			continue; // not connected
		}

		if (svs.time < c->nextSnapshotTime)
		{
			continue; // not time yet
		}

		// send additional message fragments if the last message
		// was too large to send at once
		if (c->netchan.unsentFragments)
		{
			c->nextSnapshotTime = svs.time +
				SV_RateMsec(c, c->netchan.unsentLength - c->netchan.unsentFragmentStart);
			SV_Netchan_TransmitNextFragment(&c->netchan);
#endif
			continue;
		}

		// generate and send a new message
		SV_SendClientSnapshot(c);
	}
}
