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

#include "server.h"
#include "q_profile.h"

#include "ghoul2/ghoul2_shared.h"
#include "sv_gameapi.h"

serverStatic_t svs; // persistant server info
server_t sv; // local server

cvar_t* sv_snapsMin; // minimum snapshots/sec a client can request, also limited by sv_snapsMax
cvar_t* sv_snapsMax; // maximum snapshots/sec a client can request, also limited by sv_fps
cvar_t* sv_snapsPolicy; // 0-2
cvar_t* sv_fps = nullptr; // time rate for running non-clients
cvar_t* sv_timeout; // seconds without any message
cvar_t* sv_zombietime; // seconds to sink messages after disconnect
cvar_t* sv_rconPassword; // password for remote server commands
cvar_t* sv_privatePassword; // password for the privateClient slots
cvar_t* sv_maxclients;
cvar_t* sv_privateClients; // number of clients reserved for password
cvar_t* sv_hostname;
cvar_t* sv_allowDownload;
cvar_t* sv_master[MAX_MASTER_SERVERS]; // master server ip address
cvar_t* sv_reconnectlimit; // minimum seconds between connect messages
cvar_t* sv_showghoultraces; // report ghoul2 traces
cvar_t* sv_showloss; // report when usercmds are lost
cvar_t* sv_padPackets; // add nop bytes to messages
cvar_t* sv_killserver; // menu system can set to 1 to shut server down
cvar_t* sv_mapname;
cvar_t* sv_mapChecksum;
cvar_t* sv_serverid;
cvar_t* sv_ratePolicy; // 1-2
cvar_t* sv_clientRate;
cvar_t* sv_minRate;
cvar_t* sv_maxRate;
cvar_t* sv_minPing;
cvar_t* sv_maxPing;
cvar_t* sv_gametype;
cvar_t* sv_pure;
cvar_t* sv_floodProtect;
cvar_t* sv_lanForceRate; // dedicated 1 (LAN) server forces local client rates to 99999 (bug #491)
cvar_t* sv_needpass;
cvar_t* sv_filterCommands; // strict filtering on commands (1: strip ['\r', '\n'], 2: also strip ';')
cvar_t* sv_autoDemo;
cvar_t* sv_autoDemoBots;
cvar_t* sv_autoDemoMaxMaps;
cvar_t* sv_legacyFixes;
cvar_t* sv_banFile;

serverBan_t serverBans[SERVER_MAXBANS];
int serverBansCount = 0;

/*
=============================================================================

EVENT MESSAGES

=============================================================================
*/

/*
===============
SV_ExpandNewlines

Converts newlines to "\n" so a line prints nicer
===============
*/
char* SV_ExpandNewlines(char* in)
{
	static char string[1024];

	size_t l = 0;
	while (*in && l < sizeof string - 3)
	{
		if (*in == '\n')
		{
			string[l++] = '\\';
			string[l++] = 'n';
		}
		else
		{
			string[l++] = *in;
		}
		in++;
	}
	string[l] = 0;

	return string;
}

/*
======================
SV_AddServerCommand

The given command will be transmitted to the client, and is guaranteed to
not have future snapshot_t executed before it is executed
======================
*/
void SV_AddServerCommand(client_t* client, const char* cmd)
{
	// do not send commands until the gamestate has been sent
	if (client->state < CS_PRIMED)
	{
		return;
	}

	// A client still loading the map (gamestate sent, not in the game yet) can't acknowledge anything. With many
	// bots / NPCs and a long load (MD's big maps) the per-event commands sent meanwhile (kill / chat lines and the
	// game's "kls", "ircg", "kg2" model-state events) filled his 256-command queue and he was dropped with "Server
	// command overflow" (a hang at "awaiting gamestate"). They describe moments he never saw, so they aren't queued
	// for him; configstrings, centre prints (mission objectives) and everything else still are.
	// (NicJK Unlimited 798e4390a, 2026-12-01)
	if (client->state == CS_PRIMED && client->netchan.remoteAddress.type != NA_BOT
		&& (!Q_strncmp(cmd, "print", 5) || !Q_strncmp(cmd, "chat", 4)
			|| !Q_strncmp(cmd, "kls ", 4) || !Q_strncmp(cmd, "ircg ", 5) || !Q_strncmp(cmd, "kg2 ", 4)))
	{
		return;
	}

	client->reliableSequence++;
	// if we would be losing an old command that hasn't been acknowledged,
	// we must drop the connection
	// we check == instead of >= so a broadcast print added by SV_DropClient()
	// doesn't cause a recursive drop client
	if (client->reliableSequence - client->reliableAcknowledge == MAX_RELIABLE_COMMANDS + 1)
	{
		int i = 0;
		Com_Printf("===== pending server commands =====\n");
		for (i = client->reliableAcknowledge + 1; i <= client->reliableSequence; i++)
		{
			Com_Printf("cmd %5d: %s\n", i, client->reliableCommands[i & MAX_RELIABLE_COMMANDS - 1]);
		}
		Com_Printf("cmd %5d: %s\n", i, cmd);
		SV_DropClient(client, "Server command overflow");
		return;
	}
	const int index = client->reliableSequence & MAX_RELIABLE_COMMANDS - 1;
	Q_strncpyz(client->reliableCommands[index], cmd, sizeof client->reliableCommands[index]);
}

/*
=================
SV_SendServerCommand

Sends a reliable command string to be interpreted by
the client game module: "cp", "print", "chat", etc
A NULL client will broadcast to all clients
=================
*/
void QDECL SV_SendServerCommand(client_t* cl, const char* fmt, ...)
{
	va_list argptr;
	char* message = NULL;
	client_t* client = nullptr;
	int j = 0;

	if (fmt == NULL)
	{
		Com_Printf("SV_SendServerCommand: NULL fmt\n");
		return;
	}

	/* Allocate the message buffer on the heap to avoid large stack frames.
	   MAX_MSGLEN is potentially large (many KB), which triggers MSVC C6262
	   when allocated on the stack. Heap allocation avoids that. */
	message = (char*)malloc(MAX_MSGLEN);
	if (message == NULL)
	{
		Com_Printf("SV_SendServerCommand: malloc failed for %d bytes\n", MAX_MSGLEN);
		return;
	}

	/* Format the message safely. Use vsnprintf and check the return value
	   to detect truncation. vsnprintf returns the number of characters that
	   would have been written (excluding the terminating NUL). */
	va_start(argptr, fmt);
	const int needed = Q_vsnprintf(message, (size_t)MAX_MSGLEN, fmt, argptr);
	va_end(argptr);

	/* Q_vsnprintf should behave like vsnprintf and return the required length.
	   If it indicates truncation (>= MAX_MSGLEN), drop the message to avoid
	   downstream issues (this mirrors the original defensive behaviour). */
	if (needed < 0)
	{
		/* Formatting error */
		Com_Printf("SV_SendServerCommand: formatting error\n");
		free(message);
		return;
	}

	if (needed >= MAX_MSGLEN)
	{
		/* Defensive: message too long; drop it. This fixes the historical
		   "q3msgboom" issue by preventing oversized server commands. */
		Com_Printf("SV_SendServerCommand: message too long (%d >= %d), dropping\n", needed, MAX_MSGLEN);
		free(message);
		return;
	}

	/* Extra safety: ensure NUL termination for static analyzers and paranoid checks */
	message[MAX_MSGLEN - 1] = '\0';

	/* If a specific client was provided, send only to that client */
	if (cl != NULL)
	{
		SV_AddServerCommand(cl, message);
		free(message);
		return;
	}

	/* Dedicated server: echo broadcast prints to console for operator visibility */
	if (com_dedicated != NULL && com_dedicated->integer != 0 && !Q_strncmp(message, "print", 5))
	{
		Com_Printf("broadcast: %s\n", SV_ExpandNewlines(message));
	}

	/* Broadcast to all connected clients */
	for (j = 0, client = svs.clients; j < sv_maxclients->integer; j++, client++)
	{
		SV_AddServerCommand(client, message);
	}

	free(message);
}

/*
==============================================================================

MASTER SERVER FUNCTIONS

==============================================================================
*/
#define NEW_RESOLVE_DURATION		86400000 //24 hours
static int g_lastResolveTime[MAX_MASTER_SERVERS];

static bool SV_MasterNeedsResolving(const int server, const int time)
{
	//refresh every so often regardless of if the actual address was modified -rww
	if (g_lastResolveTime[server] > time)
	{
		//time flowed backwards?
		return true;
	}

	if (time - g_lastResolveTime[server] > NEW_RESOLVE_DURATION)
	{
		//it's time again
		return true;
	}

	return false;
}

/*
================
SV_MasterHeartbeat

Send a message to the masters every few minutes to
let it know we are alive, and log information.
We will also have a heartbeat sent when a server
changes from empty to non-empty, and full to non-full,
but not on every player enter or exit.
================
*/
#define	HEARTBEAT_MSEC	300*1000
#define	HEARTBEAT_GAME	"QuakeArena-1"

void SV_MasterHeartbeat(void)
{
	// "dedicated 1" is for lan play, "dedicated 2" is for inet public play
	if (!com_dedicated || com_dedicated->integer != 2)
	{
		return; // only dedicated servers send heartbeats
	}

	// if not time yet, don't send anything
	if (svs.time < svs.nextHeartbeatTime)
	{
		return;
	}
	svs.nextHeartbeatTime = svs.time + HEARTBEAT_MSEC;

	//we need to use this instead of svs.time since svs.time resets over map changes (or rather
	//every time the game restarts), and we don't really need to resolve every map change
	const int time = Com_Milliseconds();

	// send to group masters
	for (int i = 0; i < MAX_MASTER_SERVERS; i++)
	{
		static netadr_t adr[MAX_MASTER_SERVERS];
		if (!sv_master[i]->string[0])
		{
			continue;
		}

		// see if we haven't already resolved the name
		// resolving usually causes hitches on win95, so only
		// do it when needed
		if (sv_master[i]->modified || SV_MasterNeedsResolving(i, time))
		{
			sv_master[i]->modified = qfalse;

			g_lastResolveTime[i] = time;

			Com_Printf("Resolving %s\n", sv_master[i]->string);
			if (!NET_StringToAdr(sv_master[i]->string, &adr[i]))
			{
				// if the address failed to resolve, clear it
				// so we don't take repeated dns hits
				Com_Printf("Couldn't resolve address: %s\n", sv_master[i]->string);
				Cvar_Set(sv_master[i]->name, "");
				sv_master[i]->modified = qfalse;
				continue;
			}
			if (!strstr(":", sv_master[i]->string))
			{
				adr[i].port = BigShort(PORT_MASTER);
			}
			Com_Printf("%s resolved to %s\n", sv_master[i]->string, NET_AdrToString(adr[i]));
		}

		Com_Printf("Sending heartbeat to %s\n", sv_master[i]->string);
		// this command should be changed if the server info / status format
		// ever incompatably changes
		NET_OutOfBandPrint(NS_SERVER, adr[i], "heartbeat %s\n", HEARTBEAT_GAME);
	}
}

/*
=================
SV_MasterShutdown

Informs all masters that this server is going down
=================
*/
void SV_MasterShutdown(void)
{
	// send a hearbeat right now
	svs.nextHeartbeatTime = -9999;
	SV_MasterHeartbeat();

	// send it again to minimize chance of drops
	svs.nextHeartbeatTime = -9999;
	SV_MasterHeartbeat();

	// when the master tries to poll the server, it won't respond, so
	// it will be removed from the list
}

/*
==============================================================================

CONNECTIONLESS COMMANDS

==============================================================================
*/

// This is deliberately quite large to make it more of an effort to DoS
#define MAX_BUCKETS			16384
#define MAX_HASHES			1024

static leakyBucket_t buckets[MAX_BUCKETS];
static leakyBucket_t* bucketHashes[MAX_HASHES];
leakyBucket_t outboundLeakyBucket;

/*
================
SVC_HashForAddress
================
*/
static long SVC_HashForAddress(const netadr_t address)
{
	const byte* ip = nullptr;
	size_t size = 0;
	long hash = 0;

	switch (address.type)
	{
	case NA_IP: ip = address.ip;
		size = 4;
		break;
	default: break;
	}

	for (size_t i = 0; i < size; i++)
	{
		hash += static_cast<long>(ip[i]) * (i + 119);
	}

	hash = hash ^ hash >> 10 ^ hash >> 20;
	hash &= MAX_HASHES - 1;

	return hash;
}

/*
================
SVC_BucketForAddress

Find or allocate a bucket for an address
================
*/
static leakyBucket_t* SVC_BucketForAddress(const netadr_t address, const int burst, const int period)
{
	leakyBucket_t* bucket = nullptr;
	const long hash = SVC_HashForAddress(address);
	const int now = Sys_Milliseconds();

	for (bucket = bucketHashes[hash]; bucket; bucket = bucket->next)
	{
		switch (bucket->type)
		{
		case NA_IP:
			if (memcmp(bucket->ipv._4, address.ip, 4) == 0)
			{
				return bucket;
			}
			break;

		default:
			break;
		}
	}

	for (int i = 0; i < MAX_BUCKETS; i++)
	{
		bucket = &buckets[i];
		const int interval = now - bucket->lastTime;

		// Reclaim expired buckets
		if (bucket->lastTime > 0 && (interval > burst * period ||
			interval < 0))
		{
			if (bucket->prev != nullptr)
			{
				bucket->prev->next = bucket->next;
			}
			else
			{
				bucketHashes[bucket->hash] = bucket->next;
			}

			if (bucket->next != nullptr)
			{
				bucket->next->prev = bucket->prev;
			}

			Com_Memset(bucket, 0, sizeof(leakyBucket_t));
		}

		if (bucket->type == NA_BAD)
		{
			bucket->type = address.type;
			switch (address.type)
			{
			case NA_IP: Com_Memcpy(bucket->ipv._4, address.ip, 4);
				break;
			default: break;
			}

			bucket->lastTime = now;
			bucket->burst = 0;
			bucket->hash = hash;

			// Add to the head of the relevant hash chain
			bucket->next = bucketHashes[hash];
			if (bucketHashes[hash] != nullptr)
			{
				bucketHashes[hash]->prev = bucket;
			}

			bucket->prev = nullptr;
			bucketHashes[hash] = bucket;

			return bucket;
		}
	}

	// Couldn't allocate a bucket for this address
	return nullptr;
}

/*
================
SVC_RateLimit
================
*/
qboolean SVC_RateLimit(leakyBucket_t* bucket, const int burst, const int period)
{
	if (bucket != nullptr)
	{
		const int now = Sys_Milliseconds();
		const int interval = now - bucket->lastTime;
		const int expired = interval / period;
		const int expiredRemainder = interval % period;

		if (expired > bucket->burst || interval < 0)
		{
			bucket->burst = 0;
			bucket->lastTime = now;
		}
		else
		{
			bucket->burst -= expired;
			bucket->lastTime = now - expiredRemainder;
		}

		if (bucket->burst < burst)
		{
			bucket->burst++;

			return qfalse;
		}
	}

	return qtrue;
}

/*
================
SVC_RateLimitAddress

Rate limit for a particular address
================
*/
qboolean SVC_RateLimitAddress(const netadr_t from, const int burst, const int period)
{
	leakyBucket_t* bucket = SVC_BucketForAddress(from, burst, period);

	return SVC_RateLimit(bucket, burst, period);
}

/*
================
SVC_Status

Responds with all the info that qplug or qspy can see about the server
and all connected players.  Used for getting detailed information after
the simple info query.
================
*/
static void SVC_Status(const netadr_t from)
{
	// Move the large status buffer off the stack to avoid excessive stack usage.
	// The server code is single-threaded for packet handling, so a static scratch
	// buffer is safe here and eliminates MSVC C6262 warnings.
	static char status[MAX_MSGLEN];
	char infostring[MAX_INFO_STRING];

	// Prevent using getstatus as an amplifier
	if (SVC_RateLimitAddress(from, 10, 1000) == qtrue)
	{
		if (com_developer != NULL && com_developer->integer != 0)
		{
			Com_Printf("SVC_Status: rate limit from %s exceeded, dropping request\n",
				NET_AdrToString(from));
		}
		return;
	}

	// Allow getstatus to be DoSed relatively easily, but prevent
	// excess outbound bandwidth usage when being flooded inbound
	if (SVC_RateLimit(&outboundLeakyBucket, 10, 100) == qtrue)
	{
		Com_DPrintf("SVC_Status: rate limit exceeded, dropping request\n");
		return;
	}

	// A maximum challenge length of 128 should be more than plenty.
	const char* arg1 = Cmd_Argv(1);
	if (arg1 != NULL && strlen(arg1) > 128)
	{
		return;
	}

	// Build server info string
	Q_strncpyz(infostring, Cvar_InfoString(CVAR_SERVERINFO), sizeof(infostring));

	// Echo back the parameter to status so master servers can use it as a challenge
	// to prevent timed spoofed reply packets that add ghost servers
	if (arg1 != NULL)
	{
		Info_SetValueForKey(infostring, "challenge", arg1);
	}
	else
	{
		Info_SetValueForKey(infostring, "challenge", "");
	}

	// Initialize status buffer
	status[0] = '\0';
	int statusLength = 0;

	// Iterate clients and append player lines until we run out of space
	for (int i = 0; i < sv_maxclients->integer; ++i)
	{
		client_t* cl = &svs.clients[i];
		if (cl == NULL)
		{
			continue;
		}

		if (cl->state >= CS_CONNECTED)
		{
			char player[1024];
			const playerState_t* ps = SV_GameclientNum(i);

			// Guard against NULL player state
			if (ps == NULL)
			{
				continue;
			}

			// Format: "<score> <ping> "<name>"\n"
			// Use snprintf to avoid overruns in the temporary buffer.
			const int written = Com_sprintf(player, sizeof(player), "%i %i \"%s\"\n",
				ps->persistant[PERS_SCORE],
				cl->ping,
				cl->name ? cl->name : "");

			// If formatting failed or produced nothing, skip this entry
			if (written <= 0)
			{
				continue;
			}

			const int playerLength = (int)strlen(player);

			// Ensure we don't overflow the status buffer.
			// Reserve one byte for the terminating NUL.
			if (statusLength + playerLength >= (int)sizeof(status))
			{
				break; // can't hold any more
			}

			// Safe append: copy the player string into the status buffer.
			memcpy(status + statusLength, player, (size_t)playerLength);
			statusLength += playerLength;
			status[statusLength] = '\0';
		}
	}

	// Send the assembled status response
	NET_OutOfBandPrint(NS_SERVER, from, "statusResponse\n%s\n%s", infostring, status);
}

/*
================
SVC_Info

Responds with a short info message that should be enough to determine
if a user is interested in a server to do a full status
================
*/
static void SVC_Info(const netadr_t from)
{
	int humans = 0, wDisable = 0;
	char infostring[MAX_INFO_STRING]{};

	// ignore if we are in single player
	/*
	if ( Cvar_VariableValue( "g_gametype" ) == GT_SINGLE_PLAYER || Cvar_VariableValue("ui_singlePlayerActive")) {
		return;
	}
	*/

	if (Cvar_VariableValue("ui_singlePlayerActive"))
	{
		return;
	}

	// Prevent using getinfo as an amplifier
	if (SVC_RateLimitAddress(from, 10, 1000))
	{
		if (com_developer->integer)
		{
			Com_Printf("SVC_Info: rate limit from %s exceeded, dropping request\n",
				NET_AdrToString(from));
		}
		return;
	}

	// Allow getinfo to be DoSed relatively easily, but prevent
	// excess outbound bandwidth usage when being flooded inbound
	if (SVC_RateLimit(&outboundLeakyBucket, 10, 100))
	{
		Com_DPrintf("SVC_Info: rate limit exceeded, dropping request\n");
		return;
	}

	/*
	 * Check whether Cmd_Argv(1) has a sane length. This was not done in the original Quake3 version which led
	 * to the Infostring bug discovered by Luigi Auriemma. See http://aluigi.altervista.org/ for the advisory.
	 */

	 // A maximum challenge length of 128 should be more than plenty.
	if (strlen(Cmd_Argv(1)) > 128)
		return;

	// don't count privateclients
	int count = humans = 0;
	for (int i = sv_privateClients->integer; i < sv_maxclients->integer; i++)
	{
		if (svs.clients[i].state >= CS_CONNECTED)
		{
			count++;
			if (svs.clients[i].netchan.remoteAddress.type != NA_BOT)
			{
				humans++;
			}
		}
	}

	infostring[0] = 0;

	// echo back the parameter to status. so servers can use it as a challenge
	// to prevent timed spoofed reply packets that add ghost servers
	Info_SetValueForKey(infostring, "challenge", Cmd_Argv(1));

	Info_SetValueForKey(infostring, "protocol", va("%i", PROTOCOL_VERSION));
	Info_SetValueForKey(infostring, "hostname", sv_hostname->string);
	Info_SetValueForKey(infostring, "mapname", sv_mapname->string);
	Info_SetValueForKey(infostring, "clients", va("%i", count));
	Info_SetValueForKey(infostring, "g_humanplayers", va("%i", humans));
	Info_SetValueForKey(infostring, "sv_maxclients",
		va("%i", sv_maxclients->integer - sv_privateClients->integer));
	Info_SetValueForKey(infostring, "gametype", va("%i", sv_gametype->integer));
	Info_SetValueForKey(infostring, "needpass", va("%i", sv_needpass->integer));
	Info_SetValueForKey(infostring, "truejedi", va("%i", Cvar_VariableIntegerValue("g_jediVmerc")));
	if (sv_gametype->integer == GT_DUEL || sv_gametype->integer == GT_POWERDUEL)
	{
		wDisable = Cvar_VariableIntegerValue("g_duelWeaponDisable");
	}
	else
	{
		wDisable = Cvar_VariableIntegerValue("g_weaponDisable");
	}
	Info_SetValueForKey(infostring, "wdisable", va("%i", wDisable));
	Info_SetValueForKey(infostring, "fdisable", va("%i", Cvar_VariableIntegerValue("g_forcePowerDisable")));
	//Info_SetValueForKey( infostring, "pure", va("%i", sv_pure->integer ) );
	Info_SetValueForKey(infostring, "autodemo", va("%i", sv_autoDemo->integer));

	if (sv_minPing->integer)
	{
		Info_SetValueForKey(infostring, "minPing", va("%i", sv_minPing->integer));
	}
	if (sv_maxPing->integer)
	{
		Info_SetValueForKey(infostring, "maxPing", va("%i", sv_maxPing->integer));
	}
	const char* gamedir = Cvar_VariableString("fs_game");
	if (*gamedir)
	{
		Info_SetValueForKey(infostring, "game", gamedir);
	}

	NET_OutOfBandPrint(NS_SERVER, from, "infoResponse\n%s", infostring);
}

/*
================
SVC_FlushRedirect

================
*/
static void SV_FlushRedirect(char* outputbuf)
{
	NET_OutOfBandPrint(NS_SERVER, svs.redirectAddress, "print\n%s", outputbuf);
}

/*
===============
SVC_RemoteCommand

An rcon packet arrived from the network.
Shift down the remaining args
Redirect all printfs
===============
*/
static void SVC_RemoteCommand(const netadr_t from, msg_t* msg)
{
	qboolean valid;
	// TTimo - scaled down to accumulate, but not overflow anything network wise, print wise etc.
	// (OOB messages are the bottleneck here)
#define	SV_OUTPUTBUF_LENGTH	(1024 - 16)
	char sv_outputbuf[SV_OUTPUTBUF_LENGTH];

	// Prevent using rcon as an amplifier and make dictionary attacks impractical
	if (SVC_RateLimitAddress(from, 10, 1000))
	{
		if (com_developer->integer)
		{
			Com_Printf("SVC_RemoteCommand: rate limit from %s exceeded, dropping request\n",
				NET_AdrToString(from));
		}
		return;
	}

	if (!strlen(sv_rconPassword->string) ||
		strcmp(Cmd_Argv(1), sv_rconPassword->string) != 0)
	{
		static leakyBucket_t bucket;

		// Make DoS via rcon impractical
		if (SVC_RateLimit(&bucket, 10, 1000))
		{
			Com_DPrintf("SVC_RemoteCommand: rate limit exceeded, dropping request\n");
			return;
		}

		valid = qfalse;
		Com_Printf("Bad rcon from %s: %s\n", NET_AdrToString(from), Cmd_ArgsFrom(2));
	}
	else
	{
		valid = qtrue;
		Com_Printf("Rcon from %s: %s\n", NET_AdrToString(from), Cmd_ArgsFrom(2));
	}

	// start redirecting all print outputs to the packet
	svs.redirectAddress = from;
	Com_BeginRedirect(sv_outputbuf, SV_OUTPUTBUF_LENGTH, SV_FlushRedirect);

	if (!strlen(sv_rconPassword->string))
	{
		Com_Printf("No rconpassword set.\n");
	}
	else if (!valid)
	{
		Com_Printf("Bad rconpassword.\n");
	}
	else
	{
		char remaining[1024]{};
		remaining[0] = 0;

		// https://zerowing.idsoftware.com/bugzilla/show_bug.cgi?id=543
		// get the command directly, "rcon <pass> <command>" to avoid quoting issues
		// extract the command by walking
		// since the cmd formatting can fuckup (amount of spaces), using a dumb step by step parsing
		char* cmd_aux = Cmd_Cmd();
		cmd_aux += 4;
		while (cmd_aux[0] == ' ')
			cmd_aux++;
		while (cmd_aux[0] && cmd_aux[0] != ' ') // password
			cmd_aux++;
		while (cmd_aux[0] == ' ')
			cmd_aux++;

		Q_strcat(remaining, sizeof remaining, cmd_aux);

		Cmd_ExecuteString(remaining);
	}

	Com_EndRedirect();
}

/*
=================
SV_ConnectionlessPacket

A connectionless packet has four leading 0xff
characters to distinguish it from a game channel.
Clients that are in the game can still send
connectionless packets.
=================
*/
static void SV_ConnectionlessPacket(const netadr_t from, msg_t* msg)
{
	MSG_BeginReadingOOB(msg);
	MSG_ReadLong(msg); // skip the -1 marker

	if (!Q_strncmp("connect", reinterpret_cast<const char*>(&msg->data[4]), 7))
	{
		Huff_Decompress(msg, 12);
	}

	char* s = MSG_ReadStringLine(msg);
	Cmd_TokenizeString(s);

	char* c = Cmd_Argv(0);
	if (com_developer->integer)
	{
		Com_Printf("SV packet %s : %s\n", NET_AdrToString(from), c);
	}

	if (!Q_stricmp(c, "getstatus"))
	{
		SVC_Status(from);
	}
	else if (!Q_stricmp(c, "getinfo"))
	{
		SVC_Info(from);
	}
	else if (!Q_stricmp(c, "getchallenge"))
	{
		SV_GetChallenge(from);
	}
	else if (!Q_stricmp(c, "connect"))
	{
		SV_DirectConnect(from);
	}
	else if (!Q_stricmp(c, "ipAuthorize"))
	{
		// ...
	}
	else if (!Q_stricmp(c, "rcon"))
	{
		SVC_RemoteCommand(from, msg);
	}
	else if (!Q_stricmp(c, "disconnect"))
	{
		// if a client starts up a local server, we may see some spurious
		// server disconnect messages when their new server sees our final
		// sequenced messages to the old client
	}
	else
	{
		if (com_developer->integer)
		{
			Com_Printf("bad connectionless packet from %s:\n%s\n",
				NET_AdrToString(from), s);
		}
	}
}

//============================================================================

/*
=================
SV_ReadPackets
=================
*/
void SV_PacketEvent(const netadr_t from, msg_t* msg)
{
	int i = 0;
	client_t* cl = nullptr;

	// check for connectionless packet (0xffffffff) first
	if (msg->cursize >= 4 && *reinterpret_cast<int*>(msg->data) == -1)
	{
		SV_ConnectionlessPacket(from, msg);
		return;
	}

	// read the qport out of the message so we can fix up
	// stupid address translating routers
	MSG_BeginReadingOOB(msg);
	MSG_ReadLong(msg); // sequence number
	const int qport = MSG_ReadShort(msg) & 0xffff;

	// find which client the message is from
	for (i = 0, cl = svs.clients; i < sv_maxclients->integer; i++, cl++)
	{
		if (cl->state == CS_FREE)
		{
			continue;
		}
		if (!NET_CompareBaseAdr(from, cl->netchan.remoteAddress))
		{
			continue;
		}
		// it is possible to have multiple clients from a single IP
		// address, so they are differentiated by the qport variable
		if (cl->netchan.qport != qport)
		{
			continue;
		}

		// the IP port can't be used to differentiate them, because
		// some address translating routers periodically change UDP
		// port assignments
		if (cl->netchan.remoteAddress.port != from.port)
		{
			Com_Printf("SV_ReadPackets: fixing up a translated port\n");
			cl->netchan.remoteAddress.port = from.port;
		}

		// make sure it is a valid, in sequence packet
		if (SV_Netchan_Process(cl, msg))
		{
			// zombie clients still need to do the Netchan_Process
			// to make sure they don't need to retransmit the final
			// reliable message, but they don't do any other processing
			if (cl->state != CS_ZOMBIE)
			{
				cl->lastPacketTime = svs.time; // don't timeout
				SV_ExecuteClientMessage(cl, msg);
			}
		}
		return;
	}

	// if we received a sequenced packet from an address we don't recognize,
	// send an out of band disconnect packet to it
	NET_OutOfBandPrint(NS_SERVER, from, "disconnect");
}

/*
===================
SV_CalcPings

Updates the cl->ping variables
===================
*/
static void SV_CalcPings(void)
{
	for (int i = 0; i < sv_maxclients->integer; i++)
	{
		client_t* cl = &svs.clients[i];
		if (cl->state != CS_ACTIVE)
		{
			cl->ping = 999;
			continue;
		}
		if (!cl->gentity)
		{
			cl->ping = 999;
			continue;
		}
		if (cl->gentity->r.svFlags & SVF_BOT)
		{
			cl->ping = 0;
			continue;
		}

		int total = 0;
		int count = 0;
		for (int j = 0; j < PACKET_BACKUP; j++)
		{
			if (cl->frames[j].messageAcked <= 0)
			{
				continue;
			}
			const int delta = cl->frames[j].messageAcked - cl->frames[j].messageSent;
			count++;
			total += delta;
		}
		if (!count)
		{
			cl->ping = 999;
		}
		else
		{
			cl->ping = total / count;
			if (cl->ping > 999)
			{
				cl->ping = 999;
			}
		}

		// let the game dll know about the ping
		playerState_t* ps = SV_GameclientNum(i);
		ps->ping = cl->ping;
	}
}

/*
==================
SV_CheckTimeouts

If a packet has not been received from a client for timeout->integer
seconds, drop the conneciton.  Server time is used instead of
realtime to avoid dropping the local client while debugging.

When a client is normally dropped, the client_t goes into a zombie state
for a few seconds to make sure any final reliable message gets resent
if necessary
==================
*/
static void SV_CheckTimeouts(void)
{
	int i = 0;
	client_t* cl = nullptr;

	const int droppoint = svs.time - 1000 * sv_timeout->integer;
	const int zombiepoint = svs.time - 1000 * sv_zombietime->integer;

	for (i = 0, cl = svs.clients; i < sv_maxclients->integer; i++, cl++)
	{
		// message times may be wrong across a changelevel
		if (cl->lastPacketTime > svs.time)
		{
			cl->lastPacketTime = svs.time;
		}

		if (cl->state == CS_ZOMBIE
			&& cl->lastPacketTime < zombiepoint)
		{
			Com_DPrintf("Going from CS_ZOMBIE to CS_FREE for %s\n", cl->name);
			cl->state = CS_FREE; // can now be reused
			continue;
		}
		if (cl->state >= CS_CONNECTED && cl->lastPacketTime < droppoint)
		{
			// wait several frames so a debugger session doesn't
			// cause a timeout
			if (++cl->timeoutCount > 5)
			{
				SV_DropClient(cl, "timed out");
				cl->state = CS_FREE; // don't bother with zombie state
			}
		}
		else
		{
			cl->timeoutCount = 0;
		}
	}
}

/*
==================
SV_CheckPaused
==================
*/
static qboolean SV_CheckPaused(void)
{
	client_t* cl = nullptr;
	int i = 0;

	if (!cl_paused->integer)
	{
		return qfalse;
	}

	// only pause if there is just a single client connected
	int count = 0;
	for (i = 0, cl = svs.clients; i < sv_maxclients->integer; i++, cl++)
	{
		if (cl->state >= CS_CONNECTED && cl->netchan.remoteAddress.type != NA_BOT)
		{
			count++;
		}
	}

	if (count > 1)
	{
		// don't pause
		if (sv_paused->integer)
			Cvar_Set("sv_paused", "0");
		return qfalse;
	}

	if (!sv_paused->integer)
		Cvar_Set("sv_paused", "1");
	return qtrue;
}

/*
==================
SV_CheckCvars
==================
*/
static void SV_CheckCvars(void)
{
	static int lastModHostname = -1, lastModFramerate = -1, lastModSnapsMin = -1, lastModSnapsMax = -1;
	static int lastModSnapsPolicy = -1, lastModRatePolicy = -1, lastModClientRate = -1;
	static int lastModMaxRate = -1, lastModMinRate = -1;
	qboolean changed = qfalse;

	if (sv_hostname->modificationCount != lastModHostname)
	{
		char hostname[MAX_INFO_STRING]{};
		char* c = hostname;
		lastModHostname = sv_hostname->modificationCount;

		strcpy(hostname, sv_hostname->string);
		while (*c)
		{
			if (*c == '\\' || *c == ';' || *c == '"')
			{
				*c = '.';
				changed = qtrue;
			}
			c++;
		}
		if (changed)
		{
			Cvar_Set("sv_hostname", hostname);
		}
	}

	// check limits on client "rate" values based on server settings
	if (sv_clientRate->modificationCount != lastModClientRate ||
		sv_minRate->modificationCount != lastModMinRate ||
		sv_maxRate->modificationCount != lastModMaxRate ||
		sv_ratePolicy->modificationCount != lastModRatePolicy)
	{
		sv_clientRate->modificationCount = lastModClientRate;
		sv_maxRate->modificationCount = lastModMaxRate;
		sv_minRate->modificationCount = lastModMinRate;
		sv_ratePolicy->modificationCount = lastModRatePolicy;

		if (sv_ratePolicy->integer == 1)
		{
			// NOTE: what if server sets some dumb sv_clientRate value?
			client_t* cl = nullptr;
			int i = 0;

			for (i = 0, cl = svs.clients; i < sv_maxclients->integer; i++, cl++)
			{
				// if the client is on the same subnet as the server and we aren't running an
				// internet public server, assume they don't need a rate choke
				if (Sys_IsLANAddress(cl->netchan.remoteAddress) && com_dedicated->integer != 2 && sv_lanForceRate->
					integer == 1)
				{
					cl->rate = 100000; // lans should not rate limit
				}
				else
				{
					const int val = sv_clientRate->integer;
					if (val != cl->rate)
					{
						cl->rate = val;
					}
				}
			}
		}
		else if (sv_ratePolicy->integer == 2)
		{
			// NOTE: what if server sets some dumb sv_clientRate value?
			client_t* cl = nullptr;
			int i = 0;

			for (i = 0, cl = svs.clients; i < sv_maxclients->integer; i++, cl++)
			{
				// if the client is on the same subnet as the server and we aren't running an
				// internet public server, assume they don't need a rate choke
				if (Sys_IsLANAddress(cl->netchan.remoteAddress) && com_dedicated->integer != 2 && sv_lanForceRate->
					integer == 1)
				{
					cl->rate = 100000; // lans should not rate limit
				}
				else
				{
					int val = cl->rate;
					if (!val)
					{
						val = sv_maxRate->integer;
					}
					val = Com_Clampi(1000, 90000, val);
					val = Com_Clampi(sv_minRate->integer, sv_maxRate->integer, val);
					if (val != cl->rate)
					{
						cl->rate = val;
					}
				}
			}
		}
	}

	// check limits on client "snaps" value based on server framerate and snapshot rate
	if (sv_fps->modificationCount != lastModFramerate ||
		sv_snapsMin->modificationCount != lastModSnapsMin ||
		sv_snapsMax->modificationCount != lastModSnapsMax ||
		sv_snapsPolicy->modificationCount != lastModSnapsPolicy)
	{
		lastModFramerate = sv_fps->modificationCount;
		lastModSnapsMin = sv_snapsMin->modificationCount;
		lastModSnapsMax = sv_snapsMax->modificationCount;
		lastModSnapsPolicy = sv_snapsPolicy->modificationCount;

		if (sv_snapsPolicy->integer == 1)
		{
			client_t* cl = nullptr;
			int i = 0;

			for (i = 0, cl = svs.clients; i < sv_maxclients->integer; i++, cl++)
			{
				const int val = 1000 / sv_fps->integer;
				if (val != cl->snapshotMsec)
				{
					// Reset last sent snapshot so we avoid desync between server frame time and snapshot send time
					cl->nextSnapshotTime = -1;
					cl->snapshotMsec = val;
				}
			}
		}
		else if (sv_snapsPolicy->integer == 2)
		{
			client_t* cl = nullptr;
			int i = 0;
			const int min_snaps = Com_Clampi(1, sv_snapsMax->integer, sv_snapsMin->integer);
			// between 1 and sv_snapsMax ( 1 <-> 40 )
			const int max_snaps = Q_min(sv_fps->integer, sv_snapsMax->integer);
			// can't produce more than sv_fps snapshots/sec, but can send less than sv_fps snapshots/sec

			for (i = 0, cl = svs.clients; i < sv_maxclients->integer; i++, cl++)
			{
				const int val = 1000 / Com_Clampi(min_snaps, max_snaps, cl->wishSnaps);
				if (val != cl->snapshotMsec)
				{
					// Reset last sent snapshot so we avoid desync between server frame time and snapshot send time
					cl->nextSnapshotTime = -1;
					cl->snapshotMsec = val;
				}
			}
		}
	}
}

/*
==================
SV_FrameMsec
Return time in millseconds until processing of the next server frame.
==================
*/
int SV_FrameMsec()
{
	if (sv_fps)
	{
		const int frameMsec = 1000.0f / sv_fps->value;

		if (frameMsec < sv.timeResidual)
			return 0;
		return frameMsec - sv.timeResidual;
	}
	return 1;
}

/*
==================
SV_Frame

Player movement occurs as a result of packet events, which
happen before SV_Frame is called
==================
*/
#ifdef DEDICATED
void G2_FastBonesReport(const char* why); // rd-dedicated/tr_ghoul2.cpp
#endif

void SV_Frame(const int msec)
{
	PROFILE_ZONE("Server frame (game)");
	int startTime = 0;

	// the menu kills the server with this cvar
	if (sv_killserver->integer)
	{
		SV_Shutdown("Server was killed.\n");
		Cvar_Set("sv_killserver", "0");
		return;
	}

	if (!com_sv_running->integer)
	{
		return;
	}

	// allow pause if only the local client is connected
#ifdef DEDICATED
	{
		// g2_fastBones counters (poses reused, verify checks / differences) once a minute while verifying
		static int g2FastNextReport = 0;
		const int now = Sys_Milliseconds();
		if (now - g2FastNextReport >= 0)
		{
			if (g2FastNextReport && Cvar_VariableIntegerValue("g2_fastBonesVerify"))
			{
				G2_FastBonesReport("periodic");
			}
			g2FastNextReport = now + 60000;
		}
	}
#endif

	if (SV_CheckPaused())
	{
		return;
	}

	// if it isn't time for the next frame, do nothing
	if (sv_fps->integer < 1)
	{
		Cvar_Set("sv_fps", "10");
	}
	int frameMsec = static_cast<float>(1000) / sv_fps->integer * com_timescale->value;
	// don't let it scale below 1ms
	if (frameMsec < 1)
	{
		Cvar_Set("timescale", va("%f", sv_fps->integer / 1000.0f));
		frameMsec = 1;
	}

	sv.timeResidual += msec;

	if (!com_dedicated->integer) SV_BotFrame(sv.time + sv.timeResidual);

	// if time is about to hit the 32nd bit, kick all clients
	// and clear sv.time, rather
	// than checking for negative time wraparound everywhere.
	// 2giga-milliseconds = 23 days, so it won't be too often
	if (svs.time > 0x70000000)
	{
		SV_Shutdown("Restarting server due to time wrapping");
		Cbuf_AddText(va("map %s\n", Cvar_VariableString("mapname")));
		return;
	}
	// this can happen considerably earlier when lots of clients play and the map doesn't change
	if (svs.nextSnapshotEntities >= 0x7FFFFFFE - svs.numSnapshotEntities)
	{
		SV_Shutdown("Restarting server due to numSnapshotEntities wrapping");
		Cbuf_AddText(va("map %s\n", Cvar_VariableString("mapname")));
		return;
	}

	if (sv.restartTime && sv.time >= sv.restartTime)
	{
		sv.restartTime = 0;
		Cbuf_AddText("map_restart 0\n");
		return;
	}

	// (DH 2026-12-07) voice chat switched on / off or its rules changed: tell the clients (systeminfo below)
	SV_VoipFrame();

	// update infostrings if anything has been changed
	if (cvar_modifiedFlags & CVAR_SERVERINFO)
	{
		SV_SetConfigstring(CS_SERVERINFO, Cvar_InfoString(CVAR_SERVERINFO));
		cvar_modifiedFlags &= ~CVAR_SERVERINFO;
	}
	if (cvar_modifiedFlags & CVAR_SYSTEMINFO)
	{
		SV_SetConfigstring(CS_SYSTEMINFO, Cvar_InfoString_Big(CVAR_SYSTEMINFO));
		cvar_modifiedFlags &= ~CVAR_SYSTEMINFO;
	}

	if (com_speeds->integer)
	{
		startTime = Sys_Milliseconds();
	}
	else
	{
		startTime = 0; // quite a compiler warning
	}

	// update ping based on the all received frames
	SV_CalcPings();

	if (com_dedicated->integer) SV_BotFrame(sv.time);

	// run the game simulation in chunks
	while (sv.timeResidual >= frameMsec)
	{
		sv.timeResidual -= frameMsec;
		svs.time += frameMsec;
		sv.time += frameMsec;

		// let everything in the world think and move
		GVM_RunFrame(sv.time);
	}

	//rww - RAGDOLL_BEGIN
	re->G2API_SetTime(sv.time, 0);
	//rww - RAGDOLL_END

	if (com_speeds->integer)
	{
		time_game = Sys_Milliseconds() - startTime;
	}

	// check timeouts
	SV_CheckTimeouts();

	// send messages back to the clients
	SV_SendClientMessages();

	SV_CheckCvars();

	// send a heartbeat to the master if needed
	SV_MasterHeartbeat();
}

//============================================================================