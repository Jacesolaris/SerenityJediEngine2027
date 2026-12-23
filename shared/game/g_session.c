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

#include "game/g_local.h"
#ifdef SP_GAME
#include "game/objectives.h"

/*
=======================================================================

  SESSION DATA

Session data is the only data that stays persistant across level loads
and tournament restarts.
=======================================================================
*/

/*
================
G_WriteClientSessionData

Called on game shutdown
================
*/
void G_WriteClientSessionData(const gclient_t* client)
{
	int i = 0;

	const char* s = va("%i", client->sess.sessionTeam);
	const char* var = va("session%i", client - level.clients);
	gi.cvar_set(var, s);

	// We're saving only one objective
	const char* s2 = va("%i %i", client->sess.mission_objectives[LIGHTSIDE_OBJ].display,
		client->sess.mission_objectives[LIGHTSIDE_OBJ].status);

	var = va("sessionobj%i", client - level.clients);
	gi.cvar_set(var, s2);

	// Throw all mission stats in to a string
	s2 = va("%i %i %i %i %i %i %i %i %i %i %i %i",
		client->sess.missionStats.secretsFound,
		client->sess.missionStats.totalSecrets,
		client->sess.missionStats.shotsFired,
		client->sess.missionStats.hits,
		client->sess.missionStats.enemiesSpawned,
		client->sess.missionStats.enemiesKilled,
		client->sess.missionStats.saberThrownCnt,
		client->sess.missionStats.saberBlocksCnt,
		client->sess.missionStats.legAttacksCnt,
		client->sess.missionStats.armAttacksCnt,
		client->sess.missionStats.torsoAttacksCnt,
		client->sess.missionStats.otherAttacksCnt
	);

	var = va("missionstats%i", client - level.clients);
	gi.cvar_set(var, s2);

	s2 = "";
	for (i = 0; i < NUM_FORCE_POWERS; i++)
	{
		s2 = va("%s %i", s2, client->sess.missionStats.forceUsed[i]);
	}
	var = va("sessionpowers%i", client - level.clients);
	gi.cvar_set(var, s2);

	s2 = "";
	for (i = 0; i < MISSION_STATS_WEAPONS; i++)
	{
		s2 = va("%s %i", s2, client->sess.missionStats.weaponUsed[i]);
	}
	var = va("sessionweapons%i", client - level.clients);
	gi.cvar_set(var, s2);
}

/*
================
G_ReadSessionData

Called on a reconnect
================
*/
void G_ReadSessionData(gclient_t* client)
{
	// Safety: client must exist
	if (client == NULL)
	{
		Com_Printf(S_COLOR_RED "G_ReadSessionData: NULL client passed in\n");
		return;
	}

	char s[MAX_STRING_CHARS] = { 0 };
	int i = 0;
	int lightside_display = 0;

	// -----------------------------
	// Load session team
	// -----------------------------
	const char* var = va("session%i", (int)(client - level.clients));
	gi.Cvar_VariableStringBuffer(var, s, sizeof(s));

	if (sscanf(s, "%i", &i) != 1)
	{
		Com_Printf(S_COLOR_YELLOW "G_ReadSessionData: malformed team data '%s'\n", s);
		i = TEAM_FREE;
	}

	client->sess.sessionTeam = (team_t)i;

	// -----------------------------
	// Load LIGHTSIDE objective
	// -----------------------------
	var = va("sessionobj%i", (int)(client - level.clients));
	gi.Cvar_VariableStringBuffer(var, s, sizeof(s));

	// Clear all objectives
	for (i = 0; i < MAX_OBJECTIVES; i++)
	{
		client->sess.mission_objectives[i].display = qfalse;
		client->sess.mission_objectives[i].status = OBJECTIVE_STAT_PENDING;
	}

	// Parse LIGHTSIDE objective
	if (sscanf(s, "%i %i",
		&lightside_display,
		&client->sess.mission_objectives[LIGHTSIDE_OBJ].status) != 2)
	{
		Com_Printf(S_COLOR_YELLOW "G_ReadSessionData: malformed lightside objective '%s'\n", s);
		lightside_display = 0;
		client->sess.mission_objectives[LIGHTSIDE_OBJ].status = OBJECTIVE_STAT_PENDING;
	}

	client->sess.mission_objectives[LIGHTSIDE_OBJ].display =
		(lightside_display != 0) ? qtrue : qfalse;

	// -----------------------------
	// Load mission stats
	// -----------------------------
	var = va("missionstats%i", (int)(client - level.clients));
	gi.Cvar_VariableStringBuffer(var, s, sizeof(s));

	const int expected_stats = 12;
	int parsed_stats = sscanf(
		s, "%i %i %i %i %i %i %i %i %i %i %i %i",
		&client->sess.missionStats.secretsFound,
		&client->sess.missionStats.totalSecrets,
		&client->sess.missionStats.shotsFired,
		&client->sess.missionStats.hits,
		&client->sess.missionStats.enemiesSpawned,
		&client->sess.missionStats.enemiesKilled,
		&client->sess.missionStats.saberThrownCnt,
		&client->sess.missionStats.saberBlocksCnt,
		&client->sess.missionStats.legAttacksCnt,
		&client->sess.missionStats.armAttacksCnt,
		&client->sess.missionStats.torsoAttacksCnt,
		&client->sess.missionStats.otherAttacksCnt);

	if (parsed_stats != expected_stats)
	{
		Com_Printf(S_COLOR_YELLOW
			"G_ReadSessionData: missionstats malformed (%d/%d fields) '%s'\n",
			parsed_stats, expected_stats, s);
	}

	// -----------------------------
	// Load force power usage
	// -----------------------------
	var = va("sessionpowers%i", (int)(client - level.clients));
	gi.Cvar_VariableStringBuffer(var, s, sizeof(s));

	i = 0;
	char* tok = strtok(s, " ");
	while (tok != NULL && i < NUM_FORCE_POWERS)
	{
		client->sess.missionStats.forceUsed[i] = atoi(tok);
		i++;
		tok = strtok(NULL, " ");
	}

	if (i != NUM_FORCE_POWERS)
	{
		Com_Printf(S_COLOR_YELLOW
			"G_ReadSessionData: sessionpowers expected %d entries, got %d\n",
			NUM_FORCE_POWERS, i);
	}

	// -----------------------------
	// Load weapon usage
	// -----------------------------
	var = va("sessionweapons%i", (int)(client - level.clients));
	gi.Cvar_VariableStringBuffer(var, s, sizeof(s));

	i = 0;
	tok = strtok(s, " ");
	while (tok != NULL && i < MISSION_STATS_WEAPONS)
	{
		client->sess.missionStats.weaponUsed[i] = atoi(tok);
		i++;
		tok = strtok(NULL, " ");
	}

	if (i != MISSION_STATS_WEAPONS)
	{
		Com_Printf(S_COLOR_YELLOW
			"G_ReadSessionData: sessionweapons expected %d entries, got %d\n",
			MISSION_STATS_WEAPONS, i);
	}
}

/*
================
G_InitSessionData

Called on a first-time connect
================
*/
void G_InitSessionData(gclient_t* client)
{
	clientSession_t* sess = &client->sess;

	sess->sessionTeam = TEAM_FREE;

	G_WriteClientSessionData(client);
}

/*
==================
G_InitWorldSession

==================
*/
void G_InitWorldSession()
{}

/*
==================
G_WriteSessionData

==================
*/
void G_WriteSessionData()
{
	gi.cvar_set("session", nullptr);
#else
#include "game/g_public.h"
#include <stdlib.h>
#include <qcommon\q_platform.h>
#include "game/bg_public.h"
#include <qcommon\q_shared.h>
#include <qcommon\q_string.h>

/*
=======================================================================

  SESSION DATA

Session data is the only data that stays persistant across level loads
and tournament restarts.
=======================================================================
*/

/*
================
G_WriteClientSessionData

Called on game shutdown
================
*/
void G_WriteClientSessionData(const gclient_t* client)
{
	char s[MAX_CVAR_VALUE_STRING] = { 0 },
		siegeClass[64] = { 0 }, IP[NET_ADDRSTRMAXLEN] = { 0 };
	int i = 0;

	// for the strings, replace ' ' with 1

	Q_strncpyz(siegeClass, client->sess.siegeClass, sizeof siegeClass);
	for (i = 0; siegeClass[i]; i++)
	{
		if (siegeClass[i] == ' ')
			siegeClass[i] = 1;
	}
	if (!siegeClass[0])
		Q_strncpyz(siegeClass, "none", sizeof siegeClass);

	Q_strncpyz(IP, client->sess.IP, sizeof IP);
	for (i = 0; IP[i]; i++)
	{
		if (IP[i] == ' ')
			IP[i] = 1;
	}

	// Make sure there is no space on the last entry
	Q_strcat(s, sizeof s, va("%i ", client->sess.sessionTeam));
	Q_strcat(s, sizeof s, va("%i ", client->sess.spectatorNum));
	Q_strcat(s, sizeof s, va("%i ", client->sess.spectatorState));
	Q_strcat(s, sizeof s, va("%i ", client->sess.spectatorClient));
	Q_strcat(s, sizeof s, va("%i ", client->sess.wins));
	Q_strcat(s, sizeof s, va("%i ", client->sess.losses));
	Q_strcat(s, sizeof s, va("%i ", client->sess.teamLeader));
	Q_strcat(s, sizeof s, va("%i ", client->sess.setForce));
	Q_strcat(s, sizeof s, va("%i ", client->sess.saberLevel));
	Q_strcat(s, sizeof s, va("%i ", client->sess.selectedFP));
	Q_strcat(s, sizeof s, va("%i ", client->sess.duelTeam));
	Q_strcat(s, sizeof s, va("%i ", client->sess.siegeDesiredTeam));
	Q_strcat(s, sizeof s, va("%s ", siegeClass));
	Q_strcat(s, sizeof s, va("%s", IP));

	const char* var = va("session%i", client - level.clients);

	trap->Cvar_Set(var, s);
}

/*
================
G_ReadSessionData

Called on a reconnect
================
*/
void G_ReadSessionData(gclient_t* client)
{
	char s[MAX_CVAR_VALUE_STRING] = { 0 };
	int i = 0;
	int tempSessionTeam = 0;
	int tempSpectatorState = 0;
	int lightside_display = 0;

	if (client == NULL)
	{
		Com_Printf(S_COLOR_RED "G_ReadSessionData: NULL client passed in\n");
		return;
	}

	// Build session variable name
	const char* var = va("session%i", (int)(client - level.clients));

	// Read session string
	trap->Cvar_VariableStringBuffer(var, s, sizeof(s));

	// Parse session data
	// FIX: check sscanf return value to avoid MSVC warning C6031
	const int fields = sscanf(
		s, "%i %i %i %i %i %i %i %i %i %i %i %i %s %s",
		&tempSessionTeam,
		&client->sess.spectatorNum,
		&tempSpectatorState,
		&client->sess.spectatorClient,
		&client->sess.wins,
		&client->sess.losses,
		&lightside_display,
		&client->sess.setForce,
		&client->sess.saberLevel,
		&client->sess.selectedFP,
		&client->sess.duelTeam,
		&client->sess.siegeDesiredTeam,
		client->sess.siegeClass,
		client->sess.IP
	);

	if (fields < 14)
	{
		// Not fatal — just warn and continue with whatever was parsed.
		//Com_Printf(S_COLOR_YELLOW"G_ReadSessionData: sscanf parsed only %i fields for client %i\n",	fields, (int)(client - level.clients));
	}

	// Restore enumerated types
	client->sess.sessionTeam = (team_t)tempSessionTeam;
	client->sess.spectatorState = (spectatorState_t)tempSpectatorState;

	// Explicit qboolean conversion
	client->sess.teamLeader = (lightside_display != 0) ? qtrue : qfalse;

	// Convert placeholder 1 → space (session data uses 1 as encoded space)
	for (i = 0; client->sess.siegeClass[i] != '\0'; i++)
	{
		if (client->sess.siegeClass[i] == 1)
		{
			client->sess.siegeClass[i] = ' ';
		}
	}

	for (i = 0; client->sess.IP[i] != '\0'; i++)
	{
		if (client->sess.IP[i] == 1)
		{
			client->sess.IP[i] = ' ';
		}
	}

	// Restore gameplay‑relevant fields
	client->ps.fd.saberAnimLevel = client->sess.saberLevel;
	client->ps.fd.saberDrawAnimLevel = client->sess.saberLevel;
	client->ps.fd.forcePowerSelected = client->sess.selectedFP;
}

/*
================
G_InitSessionData

Called on a first-time connect
================
*/
void G_InitSessionData(gclient_t* client, const char* userinfo, const qboolean isBot)
{
	const char* value = NULL;

	clientSession_t* sess = &client->sess;

	client->sess.siegeDesiredTeam = TEAM_FREE;

	// initial team determination
	if (level.gametype >= GT_SINGLE_PLAYER)
	{
		if (g_teamAutoJoin.integer && !(g_entities[client - level.clients].r.svFlags & SVF_BOT))
		{
			sess->sessionTeam = PickTeam(-1);
			client->ps.fd.forceDoInit = 1; //every time we change teams make sure our force powers are set right
			if (level.gametype == GT_SINGLE_PLAYER && G_MissionSquadCount(client - level.clients, NULL) >= G_MissionSquadMax())
			{
				// Missions: the squad is full - he waits in the queue (g_cmds.c G_MissionSquadThink)
				sess->sessionTeam = TEAM_SPECTATOR;
				G_MissionQueueAdd(&g_entities[client - level.clients]);
			}
		}
		else
		{
			// always spawn as spectator in team games
			if (!isBot)
			{
				sess->sessionTeam = TEAM_SPECTATOR;
			}
			else
			{
				//Bots choose their team on creation
				value = Info_ValueForKey(userinfo, "team");
				if (value[0] == 'r' || value[0] == 'R')
				{
					sess->sessionTeam = TEAM_RED;
				}
				else if (value[0] == 'b' || value[0] == 'B')
				{
					sess->sessionTeam = TEAM_BLUE;
				}
				else
				{
					sess->sessionTeam = PickTeam(-1);
				}
				client->ps.fd.forceDoInit = 1; //every time we change teams make sure our force powers are set right
			}
		}
	}
	else
	{
		value = Info_ValueForKey(userinfo, "team");
		if (value[0] == 's')
		{
			// a willing spectator, not a waiting-in-line
			sess->sessionTeam = TEAM_SPECTATOR;
		}
		else
		{
			switch (level.gametype)
			{
			default:
			case GT_FFA:
			case GT_HOLOCRON:
			case GT_JEDIMASTER:
				if (g_maxGameClients.integer > 0 &&
					level.numNonSpectatorClients >= g_maxGameClients.integer)
				{
					sess->sessionTeam = TEAM_SPECTATOR;
				}
				else
				{
					sess->sessionTeam = TEAM_FREE;
				}
				break;
			case GT_DUEL:
				// if the game is full, go into a waiting mode
				if (level.numNonSpectatorClients >= 2)
				{
					sess->sessionTeam = TEAM_SPECTATOR;
				}
				else
				{
					sess->sessionTeam = TEAM_FREE;
				}
				break;
			case GT_POWERDUEL:
				//sess->duelTeam = DUELTEAM_LONE; //default
			{
				int loners = 0;
				int doubles = 0;

				G_PowerDuelCount(&loners, &doubles, qtrue);

				if (!doubles || loners > doubles / 2)
				{
					sess->duelTeam = DUELTEAM_DOUBLE;
				}
				else
				{
					sess->duelTeam = DUELTEAM_LONE;
				}
			}
			sess->sessionTeam = TEAM_SPECTATOR;
			break;
			}
		}
	}

	sess->spectatorState = SPECTATOR_FREE;
	AddTournamentQueue(client);

	sess->siegeClass[0] = 0;

	G_WriteClientSessionData(client);
}

/*
==================
G_InitWorldSession

==================
*/
void G_InitWorldSession(void)
{
	char s[MAX_STRING_CHARS] = { 0 };

	trap->Cvar_VariableStringBuffer("session", s, sizeof s);
	const int gt = atoi(s);

	// if the gametype changed since the last session, don't use any
	// client sessions
	if (level.gametype != gt)
	{
		level.newSession = qtrue;
		trap->Print("Game type changed, clearing session data.\n");
	}
}

/*
==================
G_WriteSessionData

==================
*/
void G_WriteSessionData(void)
{
	trap->Cvar_Set("session", va("%i", level.gametype));
#endif

	for (int i = 0; i < level.maxclients; i++)
	{
		if (level.clients[i].pers.connected == CON_CONNECTED)
		{
			G_WriteClientSessionData(&level.clients[i]);
		}
	}
}
