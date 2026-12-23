/*
===========================================================================
Copyright (C) 2026, MovieDuels contributors

This file is part of the MovieDuels source code (based on OpenJK).

This program is free software; you can redistribute it and/or modify it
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

// sv_voip.cpp -- (DH 2026-12-07) voice chat: the server passes the Opus frames a player records on to the players
// who may hear him. It never decodes them. Who hears whom:
//   team (default)  the sender's own team; in a game without teams every player, spectators among themselves;
//                   in Power Duel the two partners
//   all             everyone - only with sv_voipAllTalk 1 (then every voice goes to everyone)
//   near            everyone within sv_voipProximity units (only when that is > 0), heard from where he stands
// Nothing goes to a client whose userinfo does not announce cl_voipProtocol VOIP_PROTOCOL (an older program would
// drop on svc_voip), and a client only sends voice when the systeminfo announces sv_voipProtocol.

#include "server/server.h"

static cvar_t* sv_voip; // 0 = no voice chat on this server
static cvar_t* sv_voipAllTalk; // 1 = everyone hears everyone
static cvar_t* sv_voipProximity; // > 0: players may talk to everyone within this many units
static cvar_t* sv_voipMaxBytes; // voice bytes a second one player may send (flood guard)
static cvar_t* sv_voipProtocol; // systeminfo, read-only: VOIP_PROTOCOL while voice is on
static cvar_t* sv_voipRules; // systeminfo, read-only: 1 = all-talk, 2 = proximity allowed (for the clients' HUD)

void SV_VoipInit(void)
{
	sv_voip = Cvar_Get("sv_voip", "1", CVAR_ARCHIVE, "Voice chat: 0 = off, 1 = players can talk to their team");
	sv_voipAllTalk = Cvar_Get("sv_voipAllTalk", "0", CVAR_ARCHIVE, "Voice chat: 1 = everyone hears everyone, not only the own team");
	sv_voipProximity = Cvar_Get("sv_voipProximity", "0", CVAR_ARCHIVE,
		"Voice chat: > 0 lets players talk to everyone within this many units (cl_voipTarget near)");
	sv_voipMaxBytes = Cvar_Get("sv_voipMaxBytes", "8000", CVAR_ARCHIVE, "Voice chat: most voice bytes a second one player may send");
	sv_voipProtocol = Cvar_Get("sv_voipProtocol", "", CVAR_SYSTEMINFO | CVAR_ROM, "Voice chat protocol of this server (set from sv_voip)");
	sv_voipRules = Cvar_Get("sv_voipRules", "0", CVAR_SYSTEMINFO | CVAR_ROM, "Voice chat rules of this server: 1 = all-talk, 2 = proximity");
	sv_voip->modified = qtrue; // SV_VoipFrame fills the two read-only ones
}

// the systeminfo follows sv_voip, sv_voipAllTalk and sv_voipProximity (SV_Frame sends it when it changed)
void SV_VoipFrame(void)
{
	if (!sv_voip || !(sv_voip->modified || sv_voipAllTalk->modified || sv_voipProximity->modified))
	{
		return;
	}
	sv_voip->modified = sv_voipAllTalk->modified = sv_voipProximity->modified = qfalse;

	const char* protocol = sv_voip->integer ? VOIP_PROTOCOL : "";
	if (strcmp(sv_voipProtocol->string, protocol))
	{
		Cvar_Set("sv_voipProtocol", protocol);
	}
	const int rules = (sv_voipAllTalk->integer ? 1 : 0) | (sv_voipProximity->value > 0.0f ? 2 : 0);
	if (sv_voipRules->integer != rules)
	{
		Cvar_Set("sv_voipRules", va("%i", rules));
	}
	if (!sv_voip->integer && svs.clients)
	{
		for (int i = 0; i < sv_maxclients->integer; i++)
		{
			svs.clients[i].voipQueueCount = 0;
		}
	}
}

void SV_VoipUserinfoChanged(client_t* cl)
{
	cl->hasVoip = !Q_stricmp(Info_ValueForKey(cl->userinfo, "cl_voipProtocol"), VOIP_PROTOCOL) ? qtrue : qfalse;
	if (!cl->hasVoip)
	{
		cl->voipQueueCount = 0;
	}
}

// a dropped client: his waiting voice goes, and nobody keeps any of his
void SV_VoipClear(client_t* cl)
{
	cl->voipQueueCount = 0;
	cl->hasVoip = qfalse;
	if (!svs.clients)
	{
		return;
	}
	const int sender = cl - svs.clients;
	for (int i = 0; i < sv_maxclients->integer; i++)
	{
		client_t* other = &svs.clients[i];
		int kept = 0;
		for (int p = 0; p < other->voipQueueCount; p++)
		{
			if (other->voipQueue[p].sender != sender)
			{
				if (kept != p)
				{
					other->voipQueue[kept] = other->voipQueue[p];
				}
				kept++;
			}
		}
		other->voipQueueCount = kept;
	}
}

// the team a client's voice belongs to, from the game's configstring of him ("t", in Power Duel also "dt")
static int SV_VoipTeam(const int clientNum)
{
	const char* info = sv.configstrings[CS_PLAYERS + clientNum];
	if (!info || !info[0])
	{
		return -1;
	}
	const int team = atoi(Info_ValueForKey(info, "t"));
	if (team == TEAM_FREE)
	{
		const char* duelTeam = Info_ValueForKey(info, "dt");
		if (duelTeam[0] && atoi(duelTeam) > 0)
		{
			return 100 + atoi(duelTeam); // Power Duel: the two partners on one side
		}
	}
	return team;
}

static qboolean SV_VoipHears(const int sender, const int target, const int listener)
{
	if (target == VOIP_TARGET_NEAR)
	{
		const float range = sv_voipProximity->value;
		if (range <= 0.0f)
		{
			return qfalse;
		}
		const sharedEntity_t* a = SV_GentityNum(sender);
		const sharedEntity_t* b = SV_GentityNum(listener);
		return DistanceSquared(a->r.currentOrigin, b->r.currentOrigin) <= range * range ? qtrue : qfalse;
	}
	if (sv_voipAllTalk->integer)
	{
		return qtrue; // all-talk: also the team target reaches everyone
	}
	if (target == VOIP_TARGET_ALL)
	{
		return qfalse; // not allowed here: SV_VoipRead turned it into team already, this is a guard
	}
	const int teamA = SV_VoipTeam(sender);
	return teamA >= 0 && teamA == SV_VoipTeam(listener) ? qtrue : qfalse;
}

/*
==================
SV_VoipRead

clc_voip from a client. Returns qfalse when the packet is malformed: its length fields can't be trusted, so the
rest of the message (the move) is not read either.
==================
*/
qboolean SV_VoipRead(client_t* cl, msg_t* msg)
{
	int target = MSG_ReadByte(msg);
	const int generation = MSG_ReadByte(msg);
	const int sequence = MSG_ReadShort(msg) & 0xFFFF;
	const int frames = MSG_ReadByte(msg);
	const int dataLen = MSG_ReadShort(msg);

	if (frames < 1 || frames > VOIP_MAX_FRAMES || dataLen < 2 || dataLen > VOIP_MAX_DATA)
	{
		Com_DPrintf("SV_VoipRead: bad voice packet from %s (%i frames, %i bytes)\n", cl->name, frames, dataLen);
		return qfalse;
	}
	byte data[VOIP_MAX_DATA];
	MSG_ReadData(msg, data, dataLen);
	if (msg->readcount > msg->cursize)
	{
		return qfalse;
	}

	// the frames must fill the data exactly
	int pos = 0;
	for (int f = 0; f < frames; f++)
	{
		if (pos + 2 > dataLen)
		{
			return qfalse;
		}
		const int size = data[pos] | data[pos + 1] << 8;
		if (size < 1 || size > VOIP_MAX_FRAME_BYTES)
		{
			return qfalse;
		}
		pos += 2 + size;
	}
	if (pos != dataLen)
	{
		return qfalse;
	}

	if (!sv_voip->integer || !cl->hasVoip || cl->state != CS_ACTIVE)
	{
		return qtrue; // read and dropped
	}

	// flood guard: at most sv_voipMaxBytes a second
	if (svs.time - cl->voipFloodTime >= 1000 || svs.time < cl->voipFloodTime)
	{
		cl->voipFloodTime = svs.time;
		cl->voipFloodBytes = 0;
	}
	cl->voipFloodBytes += dataLen;
	if (sv_voipMaxBytes->integer > 0 && cl->voipFloodBytes > sv_voipMaxBytes->integer)
	{
		return qtrue;
	}

	if (target < 0 || target >= VOIP_TARGET_COUNT)
	{
		target = VOIP_TARGET_TEAM;
	}
	if (target == VOIP_TARGET_ALL && !sv_voipAllTalk->integer)
	{
		target = VOIP_TARGET_TEAM;
	}
	if (target == VOIP_TARGET_NEAR && sv_voipProximity->value <= 0.0f)
	{
		target = VOIP_TARGET_TEAM;
	}

	const int sender = cl - svs.clients;
	for (int i = 0; i < sv_maxclients->integer; i++)
	{
		client_t* listener = &svs.clients[i];
		if (i == sender || listener->state != CS_ACTIVE || !listener->hasVoip
			|| listener->netchan.remoteAddress.type == NA_BOT)
		{
			continue;
		}
		if (!SV_VoipHears(sender, target, i))
		{
			continue;
		}
		if (listener->voipQueueCount >= VOIP_QUEUE_LENGTH)
		{
			continue; // he gets no snapshots (rate, lag): his queue is full, this one is lost for him
		}
		voipServerPacket_t* packet = &listener->voipQueue[listener->voipQueueCount++];
		packet->sender = sender;
		packet->target = target;
		packet->generation = generation;
		packet->sequence = sequence;
		packet->frames = frames;
		packet->dataLen = dataLen;
		memcpy(packet->data, data, dataLen);
	}
	return qtrue;
}

// the waiting voice packets go out with the client's snapshot
void SV_VoipWrite(client_t* cl, msg_t* msg)
{
	if (!cl->voipQueueCount)
	{
		return;
	}
	if (cl->hasVoip && sv_voip->integer)
	{
		for (int p = 0; p < cl->voipQueueCount; p++)
		{
			const voipServerPacket_t* packet = &cl->voipQueue[p];
			// leave room for the rest of the message (download data, end); the rest waits for the next snapshot
			if (msg->cursize + packet->dataLen + 16 > msg->maxsize - 1024)
			{
				const int left = cl->voipQueueCount - p;
				memmove(cl->voipQueue, &cl->voipQueue[p], left * sizeof(voipServerPacket_t));
				cl->voipQueueCount = left;
				return;
			}
			MSG_WriteByte(msg, svc_voip);
			MSG_WriteByte(msg, packet->sender);
			MSG_WriteByte(msg, packet->target);
			MSG_WriteByte(msg, packet->generation);
			MSG_WriteShort(msg, packet->sequence);
			MSG_WriteByte(msg, packet->frames);
			MSG_WriteShort(msg, packet->dataLen);
			MSG_WriteData(msg, packet->data, packet->dataLen);
		}
	}
	cl->voipQueueCount = 0;
}