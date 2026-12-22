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

#include "g_local.h"
#include "bg_saga.h"
#include <qcommon\q_string.h>
#include <search.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "bg_public.h"
#include "g_public.h"
#include "g_team.h"
#include "teams.h"
#include <qcommon\q_shared.h>
#include <qcommon\q_color.h>
#include <qcommon\q_math.h>
#include <qcommon\q_platform.h>

teamgame_t teamgame;

void Team_SetFlagStatus(int team, flagStatus_t status);

void Team_InitGame(void)
{
	memset(&teamgame, 0, sizeof teamgame);

	switch (level.gametype)
	{
	case GT_CTF:
	case GT_CTY:
		teamgame.redStatus = -1; // Invalid to force update
		Team_SetFlagStatus(TEAM_RED, FLAG_ATBASE);
		teamgame.blueStatus = -1; // Invalid to force update
		Team_SetFlagStatus(TEAM_BLUE, FLAG_ATBASE);
		break;
	default:
		break;
	}
}

int OtherTeam(const int team)
{
	if (team == TEAM_RED)
		return TEAM_BLUE;
	if (team == TEAM_BLUE)
		return TEAM_RED;
	return team;
}

const char* TeamName(const int team)
{
	if (team == TEAM_RED)
		return "RED";
	if (team == TEAM_BLUE)
		return "BLUE";
	if (team == TEAM_SPECTATOR)
		return "SPECTATOR";
	return "FREE";
}

const char* OtherTeamName(const int team)
{
	if (team == TEAM_RED)
		return "BLUE";
	if (team == TEAM_BLUE)
		return "RED";
	if (team == TEAM_SPECTATOR)
		return "SPECTATOR";
	return "FREE";
}

const char* TeamColorString(const int team)
{
	if (team == TEAM_RED)
		return S_COLOR_RED;
	if (team == TEAM_BLUE)
		return S_COLOR_BLUE;
	if (team == TEAM_SPECTATOR)
		return S_COLOR_YELLOW;
	return S_COLOR_WHITE;
}

//plIndex used to print pl->client->pers.netname
//teamIndex used to print team name
static void PrintCTFMessage(int plIndex, int teamIndex, const int ctfMessage)
{
	if (plIndex == -1)
	{
		plIndex = MAX_CLIENTS + 1;
	}
	if (teamIndex == -1)
	{
		teamIndex = 50;
	}

	gentity_t* te = G_TempEntity(vec3_origin, EV_CTFMESSAGE);
	te->r.svFlags |= SVF_BROADCAST;
	te->s.eventParm = ctfMessage;
	te->s.trickedentindex = plIndex;
	if (ctfMessage == CTFMESSAGE_PLAYER_CAPTURED_FLAG)
	{
		if (teamIndex == TEAM_RED)
		{
			te->s.trickedentindex2 = TEAM_BLUE;
		}
		else
		{
			te->s.trickedentindex2 = TEAM_RED;
		}
	}
	else
	{
		te->s.trickedentindex2 = teamIndex;
	}
}

/*
==============
AddTeamScore

 used for gametype > GT_TEAM
 for gametype GT_TEAM the level.teamScores is updated in AddScore in g_combat.c
==============
*/
void AddTeamScore(vec3_t origin, const int team, const int score)
{
	gentity_t* te = G_TempEntity(origin, EV_GLOBAL_TEAM_SOUND);
	te->r.svFlags |= SVF_BROADCAST;

	if (team == TEAM_RED)
	{
		if (level.teamScores[TEAM_RED] + score == level.teamScores[TEAM_BLUE])
		{
			//teams are tied sound
			te->s.eventParm = GTS_TEAMS_ARE_TIED;
		}
		else if (level.teamScores[TEAM_RED] <= level.teamScores[TEAM_BLUE] &&
			level.teamScores[TEAM_RED] + score > level.teamScores[TEAM_BLUE])
		{
			// red took the lead sound
			te->s.eventParm = GTS_REDTEAM_TOOK_LEAD;
		}
		else
		{
			// red scored sound
			te->s.eventParm = GTS_REDTEAM_SCORED;
		}
	}
	else
	{
		if (level.teamScores[TEAM_BLUE] + score == level.teamScores[TEAM_RED])
		{
			//teams are tied sound
			te->s.eventParm = GTS_TEAMS_ARE_TIED;
		}
		else if (level.teamScores[TEAM_BLUE] <= level.teamScores[TEAM_RED] &&
			level.teamScores[TEAM_BLUE] + score > level.teamScores[TEAM_RED])
		{
			// blue took the lead sound
			te->s.eventParm = GTS_BLUETEAM_TOOK_LEAD;
		}
		else
		{
			// blue scored sound
			te->s.eventParm = GTS_BLUETEAM_SCORED;
		}
	}
	level.teamScores[team] += score;
}

/*
==============
OnSameTeam
==============
*/
qboolean OnSameTeam(const gentity_t* ent1, const gentity_t* ent2)
{
	if (!ent1->client || !ent2->client)
	{
		return qfalse;
	}

	if (level.gametype == GT_POWERDUEL)
	{
		if (ent1->client->sess.duelTeam == ent2->client->sess.duelTeam)
		{
			return qtrue;
		}

		return qfalse;
	}

	if (level.gametype < GT_SINGLE_PLAYER)
	{
		return qfalse;
	}

	if (ent1->s.eType == ET_NPC &&
		ent1->s.NPC_class == CLASS_VEHICLE &&
		ent1->client &&
		ent1->client->sess.sessionTeam != TEAM_FREE &&
		ent2->client &&
		ent1->client->sess.sessionTeam == ent2->client->sess.sessionTeam)
	{
		return qtrue;
	}
	if (ent2->s.eType == ET_NPC &&
		ent2->s.NPC_class == CLASS_VEHICLE &&
		ent2->client &&
		ent2->client->sess.sessionTeam != TEAM_FREE &&
		ent1->client &&
		ent2->client->sess.sessionTeam == ent1->client->sess.sessionTeam)
	{
		return qtrue;
	}

	if (ent1->client->sess.sessionTeam == TEAM_FREE &&
		ent2->client->sess.sessionTeam == TEAM_FREE &&
		ent1->s.eType == ET_NPC &&
		ent2->s.eType == ET_NPC)
	{
		//NPCs don't do normal team rules
		return qfalse;
	}

	if (ent1->client->sess.sessionTeam == ent2->client->sess.sessionTeam)
	{
		return qtrue;
	}
	if (ent1->client->remote == ent2)
	{
		return qtrue;
	}
	if (ent2->client->remote == ent1)
	{
		return qtrue;
	}

	return qfalse;
}

static char ctfFlagStatusRemap[] = { '0', '1', '*', '*', '2' };

void Team_SetFlagStatus(const int team, const flagStatus_t status)
{
	qboolean modified = qfalse;

	switch (team)
	{
	case TEAM_RED: // CTF
		if (teamgame.redStatus != status)
		{
			teamgame.redStatus = status;
			modified = qtrue;
		}
		break;

	case TEAM_BLUE: // CTF
		if (teamgame.blueStatus != status)
		{
			teamgame.blueStatus = status;
			modified = qtrue;
		}
		break;

	case TEAM_FREE: // One Flag CTF
		if (teamgame.flagStatus != status)
		{
			teamgame.flagStatus = status;
			modified = qtrue;
		}
		break;
	default:;
	}

	if (modified)
	{
		char st[4] = { 0 };

		if (level.gametype == GT_CTF || level.gametype == GT_CTY)
		{
			st[0] = ctfFlagStatusRemap[teamgame.redStatus];
			st[1] = ctfFlagStatusRemap[teamgame.blueStatus];
			st[2] = 0;
		}

		trap->SetConfigstring(CS_FLAGSTATUS, st);
	}
}

void Team_CheckDroppedItem(const gentity_t* dropped)
{
	if (dropped->item->giTag == PW_REDFLAG)
	{
		Team_SetFlagStatus(TEAM_RED, FLAG_DROPPED);
	}
	else if (dropped->item->giTag == PW_BLUEFLAG)
	{
		Team_SetFlagStatus(TEAM_BLUE, FLAG_DROPPED);
	}
	else if (dropped->item->giTag == PW_NEUTRALFLAG)
	{
		Team_SetFlagStatus(TEAM_FREE, FLAG_DROPPED);
	}
}

/*
================
Team_FragBonuses

Calculate the bonuses for flag defense, flag carrier defense, etc.
Note that bonuses are not cumulative.  You get one, they are in importance
order.
================
*/
void Team_FragBonuses(const gentity_t* targ, const gentity_t* attacker)
{
	int i = 0;
	int flag_pw = 0, enemy_flag_pw = 0;
	const gentity_t* carrier = NULL;
	char* c = NULL;
	vec3_t v1 = { 0 }, v2 = { 0 };

	// no bonus for fragging yourself or team mates
	if (!targ->client || !attacker->client || targ == attacker || OnSameTeam(targ, attacker))
		return;

	const int team = targ->client->sess.sessionTeam;
	const int otherteam = OtherTeam(targ->client->sess.sessionTeam);
	if (otherteam < 0)
		return; // whoever died isn't on a team

	// same team, if the flag at base, check to he has the enemy flag
	if (team == TEAM_RED)
	{
		flag_pw = PW_REDFLAG;
		enemy_flag_pw = PW_BLUEFLAG;
	}
	else
	{
		flag_pw = PW_BLUEFLAG;
		enemy_flag_pw = PW_REDFLAG;
	}

	// did the attacker frag the flag carrier?
	if (targ->client->ps.powerups[enemy_flag_pw])
	{
		attacker->client->pers.teamState.lastfraggedcarrier = level.time;
		AddScore(attacker, CTF_FRAG_CARRIER_BONUS);
		attacker->client->pers.teamState.fragcarrier++;
		//PrintMsg(NULL, "%s" S_COLOR_WHITE " fragged %s's flag carrier!\n",
		//	attacker->client->pers.netname, TeamName(team));
		PrintCTFMessage(attacker->s.number, team, CTFMESSAGE_FRAGGED_FLAG_CARRIER);

		// the target had the flag, clear the hurt carrier
		// field on the other team
		for (i = 0; i < sv_maxclients.integer; i++)
		{
			const gentity_t* ent = g_entities + i;
			if (ent->inuse && ent->client->sess.sessionTeam == otherteam)
				ent->client->pers.teamState.lasthurtcarrier = 0;
		}
		return;
	}

	if (targ->client->pers.teamState.lasthurtcarrier &&
		level.time - targ->client->pers.teamState.lasthurtcarrier < CTF_CARRIER_DANGER_PROTECT_TIMEOUT &&
		!attacker->client->ps.powerups[flag_pw])
	{
		// attacker is on the same team as the flag carrier and
		// fragged a guy who hurt our flag carrier
		AddScore(attacker, CTF_CARRIER_DANGER_PROTECT_BONUS);

		attacker->client->pers.teamState.carrierdefense++;
		targ->client->pers.teamState.lasthurtcarrier = 0;

		attacker->client->ps.persistant[PERS_DEFEND_COUNT]++;
		attacker->client->sess.sessionTeam;
		attacker->client->rewardTime = level.time + REWARD_SPRITE_TIME;

		return;
	}

	if (targ->client->pers.teamState.lasthurtcarrier &&
		level.time - targ->client->pers.teamState.lasthurtcarrier < CTF_CARRIER_DANGER_PROTECT_TIMEOUT)
	{
		// attacker is on the same team as the skull carrier and
		AddScore(attacker, CTF_CARRIER_DANGER_PROTECT_BONUS);

		attacker->client->pers.teamState.carrierdefense++;
		targ->client->pers.teamState.lasthurtcarrier = 0;

		attacker->client->ps.persistant[PERS_DEFEND_COUNT]++;
		attacker->client->sess.sessionTeam;
		attacker->client->rewardTime = level.time + REWARD_SPRITE_TIME;

		return;
	}

	// flag and flag carrier area defense bonuses

	// we have to find the flag and carrier entities

	// find the flag
	switch (attacker->client->sess.sessionTeam)
	{
	case TEAM_RED:
		c = "team_CTF_redflag";
		break;
	case TEAM_BLUE:
		c = "team_CTF_blueflag";
		break;
	default:
		return;
	}
	// find attacker's team's flag carrier
	for (i = 0; i < sv_maxclients.integer; i++)
	{
		carrier = g_entities + i;
		if (carrier->inuse && carrier->client->ps.powerups[flag_pw])
			break;
		carrier = NULL;
	}
	gentity_t* flag = NULL;
	while ((flag = G_Find(flag, FOFS(classname), c)) != NULL)
	{
		if (!(flag->flags & FL_DROPPED_ITEM))
			break;
	}

	if (!flag)
		return; // can't find attacker's flag

	// ok we have the attackers flag and a pointer to the carrier

	// check to see if we are defending the base's flag
	VectorSubtract(targ->r.currentOrigin, flag->r.currentOrigin, v1);
	VectorSubtract(attacker->r.currentOrigin, flag->r.currentOrigin, v2);

	if ((VectorLength(v1) < CTF_TARGET_PROTECT_RADIUS &&
		trap->InPVS(flag->r.currentOrigin, targ->r.currentOrigin) ||
		VectorLength(v2) < CTF_TARGET_PROTECT_RADIUS &&
		trap->InPVS(flag->r.currentOrigin, attacker->r.currentOrigin)) &&
		attacker->client->sess.sessionTeam != targ->client->sess.sessionTeam)
	{
		// we defended the base flag
		AddScore(attacker, CTF_FLAG_DEFENSE_BONUS);
		attacker->client->pers.teamState.basedefense++;

		attacker->client->ps.persistant[PERS_DEFEND_COUNT]++;
		attacker->client->rewardTime = level.time + REWARD_SPRITE_TIME;

		return;
	}

	if (carrier && carrier != attacker)
	{
		VectorSubtract(targ->r.currentOrigin, carrier->r.currentOrigin, v1);
		VectorSubtract(attacker->r.currentOrigin, carrier->r.currentOrigin, v1);

		if ((VectorLength(v1) < CTF_ATTACKER_PROTECT_RADIUS &&
			trap->InPVS(carrier->r.currentOrigin, targ->r.currentOrigin) ||
			VectorLength(v2) < CTF_ATTACKER_PROTECT_RADIUS &&
			trap->InPVS(carrier->r.currentOrigin, attacker->r.currentOrigin)) &&
			attacker->client->sess.sessionTeam != targ->client->sess.sessionTeam)
		{
			AddScore(attacker, CTF_CARRIER_PROTECT_BONUS);
			attacker->client->pers.teamState.carrierdefense++;

			attacker->client->ps.persistant[PERS_DEFEND_COUNT]++;
			attacker->client->rewardTime = level.time + REWARD_SPRITE_TIME;
		}
	}
}

/*
================
Team_CheckHurtCarrier

Check to see if attacker hurt the flag carrier.  Needed when handing out bonuses for assistance to flag
carrier defense.
================
*/
void Team_CheckHurtCarrier(const gentity_t* targ, const gentity_t* attacker)
{
	int flag_pw = 0;

	if (!targ->client || !attacker->client)
		return;

	if (targ->client->sess.sessionTeam == TEAM_RED)
		flag_pw = PW_BLUEFLAG;
	else
		flag_pw = PW_REDFLAG;

	// flags
	if (targ->client->ps.powerups[flag_pw] &&
		targ->client->sess.sessionTeam != attacker->client->sess.sessionTeam)
		attacker->client->pers.teamState.lasthurtcarrier = level.time;

	// skulls
	if (targ->client->ps.generic1 &&
		targ->client->sess.sessionTeam != attacker->client->sess.sessionTeam)
		attacker->client->pers.teamState.lasthurtcarrier = level.time;
}

static gentity_t* Team_ResetFlag(const int team)
{
	char* c = NULL;
	gentity_t* rent = NULL;

	switch (team)
	{
	case TEAM_RED:
		c = "team_CTF_redflag";
		break;
	case TEAM_BLUE:
		c = "team_CTF_blueflag";
		break;
	case TEAM_FREE:
		c = "team_CTF_neutralflag";
		break;
	default:
		return NULL;
	}

	gentity_t* ent = NULL;
	while ((ent = G_Find(ent, FOFS(classname), c)) != NULL)
	{
		if (ent->flags & FL_DROPPED_ITEM)
			G_FreeEntity(ent);
		else
		{
			rent = ent;
			RespawnItem(ent);
		}
	}

	Team_SetFlagStatus(team, FLAG_ATBASE);

	return rent;
}

static void Team_ResetFlags(void)
{
	if (level.gametype == GT_CTF || level.gametype == GT_CTY)
	{
		Team_ResetFlag(TEAM_RED);
		Team_ResetFlag(TEAM_BLUE);
	}
}

static void Team_ReturnFlagSound(gentity_t* ent, const int team)
{
	if (ent == NULL)
	{
		trap->Print("Warning:  NULL passed to Team_ReturnFlagSound\n");
		return;
	}

	gentity_t* te = G_TempEntity(ent->s.pos.trBase, EV_GLOBAL_TEAM_SOUND);
	if (team == TEAM_BLUE)
	{
		te->s.eventParm = GTS_RED_RETURN;
	}
	else
	{
		te->s.eventParm = GTS_BLUE_RETURN;
	}
	te->r.svFlags |= SVF_BROADCAST;
}

static void Team_TakeFlagSound(gentity_t* ent, const int team)
{
	if (ent == NULL)
	{
		trap->Print("Warning:  NULL passed to Team_TakeFlagSound\n");
		return;
	}

	// only play sound when the flag was at the base
	// or not picked up the last 10 seconds
	switch (team)
	{
	case TEAM_RED:
		if (teamgame.blueStatus != FLAG_ATBASE)
		{
			if (teamgame.blueTakenTime > level.time - 10000)
				return;
		}
		teamgame.blueTakenTime = level.time;
		break;

	case TEAM_BLUE: // CTF
		if (teamgame.redStatus != FLAG_ATBASE)
		{
			if (teamgame.redTakenTime > level.time - 10000)
				return;
		}
		teamgame.redTakenTime = level.time;
		break;
	default:;
	}

	gentity_t* te = G_TempEntity(ent->s.pos.trBase, EV_GLOBAL_TEAM_SOUND);
	if (team == TEAM_BLUE)
	{
		te->s.eventParm = GTS_RED_TAKEN;
	}
	else
	{
		te->s.eventParm = GTS_BLUE_TAKEN;
	}
	te->r.svFlags |= SVF_BROADCAST;
}

static void Team_CaptureFlagSound(gentity_t* ent, const int team)
{
	if (ent == NULL)
	{
		trap->Print("Warning:  NULL passed to Team_CaptureFlagSound\n");
		return;
	}

	gentity_t* te = G_TempEntity(ent->s.pos.trBase, EV_GLOBAL_TEAM_SOUND);
	if (team == TEAM_BLUE)
	{
		te->s.eventParm = GTS_BLUE_CAPTURE;
	}
	else
	{
		te->s.eventParm = GTS_RED_CAPTURE;
	}
	te->r.svFlags |= SVF_BROADCAST;
}

void Team_ReturnFlag(const int team)
{
	Team_ReturnFlagSound(Team_ResetFlag(team), team);
	if (team == TEAM_FREE)
	{
		//PrintMsg(NULL, "The flag has returned!\n" );
	}
	else
	{
		//flag should always have team in normal CTF
		//PrintMsg(NULL, "The %s flag has returned!\n", TeamName(team));
		PrintCTFMessage(-1, team, CTFMESSAGE_FLAG_RETURNED);
	}
}

void Team_FreeEntity(const gentity_t* ent)
{
	if (ent->item->giTag == PW_REDFLAG)
	{
		Team_ReturnFlag(TEAM_RED);
	}
	else if (ent->item->giTag == PW_BLUEFLAG)
	{
		Team_ReturnFlag(TEAM_BLUE);
	}
	else if (ent->item->giTag == PW_NEUTRALFLAG)
	{
		Team_ReturnFlag(TEAM_FREE);
	}
}

/*
==============
Team_DroppedFlagThink

Automatically set in Launch_Item if the item is one of the flags

Flags are unique in that if they are dropped, the base flag must be respawned when they time out
==============
*/
void Team_DroppedFlagThink(const gentity_t* ent)
{
	int team = TEAM_FREE;

	if (ent->item->giTag == PW_REDFLAG)
	{
		team = TEAM_RED;
	}
	else if (ent->item->giTag == PW_BLUEFLAG)
	{
		team = TEAM_BLUE;
	}
	else if (ent->item->giTag == PW_NEUTRALFLAG)
	{
		team = TEAM_FREE;
	}

	Team_ReturnFlagSound(Team_ResetFlag(team), team);
	// Reset Flag will delete this entity
}

/*
==============
Team_DroppedFlagThink
==============
*/

// This is to account for situations when there are more players standing
// on flag stand and then flag gets returned. This leaded to bit random flag
// grabs/captures, improved version takes distance to the center of flag stand
// into consideration (closer player will get/capture the flag).
static vec3_t minFlagRange = { 50, 36, 36 };
static vec3_t maxFlagRange = { 44, 36, 36 };
int Team_TouchEnemyFlag(gentity_t* ent, const gentity_t* other, int team);

static int Team_TouchOurFlag(gentity_t* ent, const gentity_t* other, const int team)
{
	int enemyTeam = 0;
	gclient_t* cl = other->client;
	int enemy_flag = 0;
	vec3_t mins = { 0 }, maxs = { 0 };

	// static: too big for the stack, and BG_Alloc is never freed: asked for on every call, this ran the pool dry
	static int touch[MAX_GENTITIES];

	// Determine which flag is the enemy flag
	enemy_flag = (cl->sess.sessionTeam == TEAM_RED) ? PW_BLUEFLAG : PW_REDFLAG;

	// If the flag is dropped, return it
	if (ent->flags & FL_DROPPED_ITEM)
	{
		PrintCTFMessage(other->s.number, team, CTFMESSAGE_PLAYER_RETURNED_FLAG);

		AddScore(other, CTF_RECOVERY_BONUS);
		other->client->pers.teamState.flagrecovery++;
		other->client->pers.teamState.lastreturnedflag = level.time;

		// ResetFlag removes this entity; return immediately
		Team_ReturnFlagSound(Team_ResetFlag(team), team);
		return 0;
	}

	// If player does not have the enemy flag, nothing to do
	if (!cl->ps.powerups[enemy_flag])
	{
		return 0;
	}

	// Prevent captures during intermission
	if (level.intermissionQueued)
	{
		return 0;
	}

	// Check if an enemy is closer to the flag than us
	VectorSubtract(ent->s.pos.trBase, minFlagRange, mins);
	VectorAdd(ent->s.pos.trBase, maxFlagRange, maxs);

	const int num = trap->EntitiesInBox(mins, maxs, touch, MAX_GENTITIES);
	const float dist = Distance(ent->s.pos.trBase, other->client->ps.origin);

	enemyTeam = (other->client->sess.sessionTeam == TEAM_RED) ? TEAM_BLUE : TEAM_RED;

	for (int j = 0; j < num; j++)
	{
		const gentity_t* enemy = &g_entities[touch[j]];

		if (!enemy || !enemy->inuse || !enemy->client)
		{
			continue;
		}

		if (enemy->client->pers.connected != CON_CONNECTED)
		{
			continue;
		}

		// Dead players cannot pick up flags
		if (enemy->health < 1)
		{
			continue;
		}

		// Ignore spectators
		if (enemy->client->sess.sessionTeam == TEAM_SPECTATOR)
		{
			continue;
		}

		// Check if this is an enemy player
		if ((enemy->client->sess.sessionTeam != TEAM_RED &&
			enemy->client->sess.sessionTeam != TEAM_BLUE) ||
			enemy->client->sess.sessionTeam != enemyTeam)
		{
			continue;
		}

		// Check if enemy is closer to the flag
		const float enemyDist = Distance(ent->s.pos.trBase, enemy->client->ps.origin);

		if (enemyDist < dist)
		{
			// Recursion safe: cannot have a < b and b < a simultaneously
			return Team_TouchEnemyFlag(ent, enemy, team);
		}
	}

	// Player captured the flag
	PrintCTFMessage(other->s.number, team, CTFMESSAGE_PLAYER_CAPTURED_FLAG);

	cl->ps.powerups[enemy_flag] = 0;

	teamgame.last_flag_capture = level.time;
	teamgame.last_capture_team = team;

	// Increase team score
	AddTeamScore(ent->s.pos.trBase, other->client->sess.sessionTeam, 1);

	other->client->pers.teamState.captures++;
	other->client->rewardTime = level.time + REWARD_SPRITE_TIME;
	other->client->ps.persistant[PERS_CAPTURES]++;

	// Capture bonus
	AddScore(other, CTF_CAPTURE_BONUS);

	Team_CaptureFlagSound(ent, team);

	// Award team bonuses
	for (int i = 0; i < sv_maxclients.integer; i++)
	{
		const gentity_t* player = &g_entities[i];

		if (!player->inuse || player == other)
		{
			continue;
		}

		if (player->client->sess.sessionTeam != cl->sess.sessionTeam)
		{
			player->client->pers.teamState.lasthurtcarrier = -5;
		}
		else
		{
			AddScore(player, CTF_TEAM_BONUS);

			// Capture assist: returned flag recently
			if (player->client->pers.teamState.lastreturnedflag +
				CTF_RETURN_FLAG_ASSIST_TIMEOUT > level.time)
			{
				AddScore(player, CTF_RETURN_FLAG_ASSIST_BONUS);
				other->client->pers.teamState.assists++;

				player->client->ps.persistant[PERS_ASSIST_COUNT]++;
				player->client->rewardTime = level.time + REWARD_SPRITE_TIME;
			}

			// Capture assist: fragged carrier recently
			if (player->client->pers.teamState.lastfraggedcarrier +
				CTF_FRAG_CARRIER_ASSIST_TIMEOUT > level.time)
			{
				AddScore(player, CTF_FRAG_CARRIER_ASSIST_BONUS);
				other->client->pers.teamState.assists++;

				player->client->ps.persistant[PERS_ASSIST_COUNT]++;
				player->client->rewardTime = level.time + REWARD_SPRITE_TIME;
			}
		}
	}

	Team_ResetFlags();
	CalculateRanks();

	return 0; // Do not respawn this automatically
}

int Team_TouchEnemyFlag(gentity_t* ent, const gentity_t* other, const int team)
{
	gclient_t* cl = other->client;
	vec3_t mins = { 0 }, maxs = { 0 };
	int ourFlag = 0;

	// static: too big for the stack, and BG_Alloc is never freed: asked for on every call, this ran the pool dry
	static int touch[MAX_GENTITIES];

	VectorSubtract(ent->s.pos.trBase, minFlagRange, mins);
	VectorAdd(ent->s.pos.trBase, maxFlagRange, maxs);

	const int num = trap->EntitiesInBox(mins, maxs, touch, MAX_GENTITIES);

	const float dist = Distance(ent->s.pos.trBase, other->client->ps.origin);

	if (other->client->sess.sessionTeam == TEAM_RED)
	{
		ourFlag = PW_REDFLAG;
	}
	else
	{
		ourFlag = PW_BLUEFLAG;
	}

	for (int j = 0; j < num; ++j)
	{
		const gentity_t* enemy = &g_entities[touch[j]];

		if (!enemy || !enemy->inuse || !enemy->client)
		{
			continue;
		}

		// ignore spectators
		if (enemy->client->sess.sessionTeam == TEAM_SPECTATOR)
		{
			continue;
		}

		// must be alive
		if (enemy->health < 1)
		{
			continue;
		}

		// does this enemy have our flag?
		if (!enemy->client->ps.powerups[ourFlag])
		{
			continue;
		}

		// check if enemy is closer to our flag than us
		const float enemyDist = Distance(ent->s.pos.trBase, enemy->client->ps.origin);
		if (enemyDist < dist)
		{
			// recursion safe: cannot have a < b and b < a simultaneously
			return Team_TouchOurFlag(ent, enemy, team);
		}
	}

	//PrintMsg(NULL, "%s" S_COLOR_WHITE " got the %s flag!\n",
	//    other->client->pers.netname, TeamName(team));
	PrintCTFMessage(other->s.number, team, CTFMESSAGE_PLAYER_GOT_FLAG);

	if (team == TEAM_RED)
	{
		cl->ps.powerups[PW_REDFLAG] = INT_MAX; // flags never expire
	}
	else
	{
		cl->ps.powerups[PW_BLUEFLAG] = INT_MAX; // flags never expire
	}

	Team_SetFlagStatus(team, FLAG_TAKEN);

	AddScore(other, CTF_FLAG_BONUS);
	cl->pers.teamState.flagsince = level.time;
	Team_TakeFlagSound(ent, team);

	return -1; // Do not respawn automatically, but delete if FL_DROPPED
}

int Pickup_Team(gentity_t* ent, const gentity_t* other)
{
	int team = 0;
	const gclient_t* cl = other->client;

	// figure out what team this flag is
	if (strcmp(ent->classname, "team_CTF_redflag") == 0)
	{
		team = TEAM_RED;
	}
	else if (strcmp(ent->classname, "team_CTF_blueflag") == 0)
	{
		team = TEAM_BLUE;
	}
	else if (strcmp(ent->classname, "team_CTF_neutralflag") == 0)
	{
		team = TEAM_FREE;
	}
	else
	{
		//		PrintMsg ( other, "Don't know what team the flag is on.\n");
		return 0;
	}
	// GT_CTF
	if (team == cl->sess.sessionTeam)
	{
		return Team_TouchOurFlag(ent, other, team);
	}
	return Team_TouchEnemyFlag(ent, other, team);
}

/*
===========
Team_GetLocation

Report a location for the player. Uses placed nearby target_location entities
============
*/
locationData_t* Team_GetLocation(const gentity_t* ent)
{
	vec3_t origin = { 0 };

	locationData_t* best = NULL;
	float bestlen = 3 * 8192.0 * 8192.0;

	VectorCopy(ent->r.currentOrigin, origin);

	for (int i = 0; i < level.locations.num; i++)
	{
		locationData_t* loc = &level.locations.data[i];
		const float len = (origin[0] - loc->origin[0]) * (origin[0] - loc->origin[0])
			+ (origin[1] - loc->origin[1]) * (origin[1] - loc->origin[1])
			+ (origin[2] - loc->origin[2]) * (origin[2] - loc->origin[2]);

		if (len > bestlen)
		{
			continue;
		}

		if (!trap->InPVS(origin, loc->origin))
		{
			continue;
		}

		bestlen = len;
		best = loc;
	}

	return best;
}

/*
===========
Team_GetLocation

Report a location for the player. Uses placed nearby target_location entities
============
*/
qboolean Team_GetLocationMsg(const gentity_t* ent, char* loc, const int loclen)
{
	locationData_t* best = Team_GetLocation(ent);

	if (!best)
		return qfalse;

	if (best->count)
	{
		if (best->count < 0)
			best->count = 0;
		if (best->count > 7)
			best->count = 7;
		Com_sprintf(loc, loclen, "%c%c%s" S_COLOR_WHITE, Q_COLOR_ESCAPE, best->count + '0', best->message);
	}
	else
		Com_sprintf(loc, loclen, "%s", best->message);

	return qtrue;
}

/*---------------------------------------------------------------------------*/

/*
================
SelectRandomTeamSpawnPoint

go to a random point that doesn't telefrag
================
*/
#define	MAX_TEAM_SPAWN_POINTS	32

static gentity_t* SelectRandomTeamSpawnPoint(const int teamstate, const team_t team, const int siegeClass)
{
	int selection = 0;
	gentity_t* spots[MAX_TEAM_SPAWN_POINTS] = { 0 };
	char* classname = NULL;
	qboolean mustBeEnabled = qfalse;

	if (G_SiegeMissionRules()) // SJE (2026-10-16): also siege missions in Team FFA
	{
		if (team == SIEGETEAM_TEAM1)
		{
			classname = "info_player_siegeteam1";
		}
		else
		{
			classname = "info_player_siegeteam2";
		}

		mustBeEnabled = qtrue;
		//siege spawn points need to be "enabled" to be used (because multiple spawnpoint sets can be placed at once)
	}
	else
	{
		if (teamstate == TEAM_BEGIN)
		{
			if (team == TEAM_RED)
				classname = "team_CTF_redplayer";
			else if (team == TEAM_BLUE)
				classname = "team_CTF_blueplayer";
			else
				return NULL;
		}
		else
		{
			if (team == TEAM_RED)
				classname = "team_CTF_redspawn";
			else if (team == TEAM_BLUE)
				classname = "team_CTF_bluespawn";
			else
				return NULL;
		}
	}
	int count = 0;

	gentity_t* spot = NULL;

	while ((spot = G_Find(spot, FOFS(classname), classname)) != NULL)
	{
		if (SpotWouldTelefrag(spot))
		{
			continue;
		}

		if (mustBeEnabled && !spot->genericValue1)
		{
			//siege point that's not enabled, can't use it
			continue;
		}

		spots[count] = spot;
		if (++count == MAX_TEAM_SPAWN_POINTS)
			break;
	}

	if (!count && !G_SiegeMissionRules() && teamstate == TEAM_BEGIN)
	{// Try using other type...
		count = 0;

		spot = NULL;

		if (team == TEAM_RED)
			classname = "team_CTF_redspawn";
		else if (team == TEAM_BLUE)
			classname = "team_CTF_bluespawn";
		else
			classname = "info_player_deathmatch";

		while ((spot = G_Find(spot, FOFS(classname), classname)) != NULL) {
			if (SpotWouldTelefrag(spot)) {
				continue;
			}

			if (mustBeEnabled && !spot->genericValue1)
			{ //siege point that's not enabled, can't use it
				continue;
			}

			spots[count] = spot;
			if (++count == MAX_TEAM_SPAWN_POINTS)
				break;
		}
	}

	if (!count)
	{
		// no spots that won't telefrag
		return G_Find(NULL, FOFS(classname), classname);
	}

	if (level.gametype == GT_SIEGE && siegeClass >= 0 &&
		bgSiegeClasses[siegeClass].name[0])
	{
		//out of the spots found, see if any have an idealclass to match our class name
		gentity_t* classSpots[MAX_TEAM_SPAWN_POINTS] = { 0 };
		int classCount = 0;
		int i = 0;

		while (i < count)
		{
			if (spots[i] && spots[i]->idealclass && spots[i]->idealclass[0] &&
				!Q_stricmp(spots[i]->idealclass, bgSiegeClasses[siegeClass].name))
			{
				//this spot's idealclass matches the class name
				classSpots[classCount] = spots[i];
				classCount++;
			}
			i++;
		}

		if (classCount > 0)
		{
			//found at least one
			selection = rand() % classCount;
			return classSpots[selection];
		}
	}

	selection = rand() % count;
	return spots[selection];
}

#include "ai_main.h"
// SJE: a spawn waypoint nobody stands on, tried in a random order (so bots do not spawn on top of each
// other); all taken: -1, the caller falls back to the map's own spawn points (ClientSpawn has no KillBox, a bot
// put on a taken point ended up inside the other player) (2026-10-13)
static int BOT_FreeSpawnWP(const int* list, const int count)
{
	static int touch[MAX_GENTITIES];
	const int start = Q_irand(0, count - 1);

	for (int k = 0; k < count; k++)
	{
		const int idx = list[(start + k) % count];
		vec3_t mins = { 0 }, maxs = { 0 };
		qboolean busy = qfalse;

		VectorSet(mins, gWPArray[idx]->origin[0] - 16, gWPArray[idx]->origin[1] - 16, gWPArray[idx]->origin[2] - 24);
		VectorSet(maxs, gWPArray[idx]->origin[0] + 16, gWPArray[idx]->origin[1] + 16, gWPArray[idx]->origin[2] + 40);
		const int num = trap->EntitiesInBox(mins, maxs, touch, MAX_GENTITIES);
		for (int i = 0; i < num && !busy; i++)
		{
			busy = g_entities[touch[i]].client && g_entities[touch[i]].health > 0 ? qtrue : qfalse;
		}
		if (!busy)
		{
			return idx;
		}
	}
	return -1;
}

// the way a bot spawned on a waypoint faces (it used to be yaw 0): team games the centre of the other team's spawn
// waypoints, otherwise (or none) the centre of the whole route (2026-10-13)
void BOT_WaypointSpawnAngles(const int team, const vec3_t origin, vec3_t angles)
{
	const int enemyFlag = team == TEAM_RED ? WPFLAG_SPAWN_TEAM_BLUE : team == TEAM_BLUE ? WPFLAG_SPAWN_TEAM_RED : 0;
	vec3_t centre = { 0 }, dir = { 0 };

	VectorClear(angles);
	for (int pass = enemyFlag ? 0 : 1; pass < 2; pass++)
	{
		int count = 0;
		VectorClear(centre);
		for (int i = 0; i < gWPNum; i++)
		{
			const wpobject_t* wp = gWPArray[i];
			if (!wp || !wp->inuse || (pass == 0 && !(wp->flags & enemyFlag)))
			{
				continue;
			}
			VectorAdd(centre, wp->origin, centre);
			count++;
		}
		if (count > 0)
		{
			VectorScale(centre, 1.0f / count, centre);
			VectorSubtract(centre, origin, dir);
			dir[2] = 0;
			if (VectorLength(dir) > 1.0f)
			{
				angles[YAW] = vectoyaw(dir);
				return;
			}
		}
	}
}

qboolean BOT_FindCTFWaypointSpawnPoint_blue(gentity_t* bot, vec3_t outOrigin)
{
	// Validate bot entity and client
	const qboolean botValid = (bot && bot->client) ? qtrue : qfalse;
	if (botValid == qfalse)
	{
		return qfalse;
	}

	// static: too big for the stack, and BG_Alloc is never freed: asked for on every call, this ran the pool dry
	static int spawnList[MAX_WPARRAY_SIZE];

	int spawnCount = 0;

	// ---------------------------------------------------------
	// Scan all waypoints for BLUE spawn flags only
	// ---------------------------------------------------------
	for (int i = 0; i < gWPNum; i++)
	{
		const wpobject_t* wp = gWPArray[i]; // gWPArray is an array of pointers
		if (!wp)
		{
			continue;
		}

		// ignore unused entries
		if (wp->inuse == qfalse)
		{
			continue;
		}

		// Must be a blue spawnpoint
		if ((wp->flags & WPFLAG_SPAWN_TEAM_BLUE) == 0)
		{
			continue;
		}

		// Valid blue spawnpoint
		spawnList[spawnCount++] = i;
	}

	// No valid blue waypoint spawnpoints — fallback to normal logic
	if (spawnCount <= 0)
	{
		return qfalse;
	}

	// Pick a random free waypoint spawnpoint; all taken: the normal spawn points
	const int chosen = BOT_FreeSpawnWP(spawnList, spawnCount);
	if (chosen < 0)
	{
		return qfalse;
	}

	// Get pointer to the chosen waypoint and copy its origin
	const wpobject_t* chosenWP = gWPArray[chosen];

	if (!chosenWP)
	{
		return qfalse;
	}

	VectorCopy(chosenWP->origin, outOrigin);

	return qtrue;
}

qboolean BOT_FindCTFWaypointSpawnPoint_red(gentity_t* bot, vec3_t outOrigin)
{
	// Validate bot entity and client
	const qboolean botValid = (bot && bot->client) ? qtrue : qfalse;
	if (botValid == qfalse)
	{
		return qfalse;
	}

	// static: too big for the stack, and BG_Alloc is never freed: asked for on every call, this ran the pool dry
	static int spawnList[MAX_WPARRAY_SIZE];

	int spawnCount = 0;

	// ---------------------------------------------------------
	// Scan all waypoints for RED spawn flags only
	// ---------------------------------------------------------
	for (int i = 0; i < gWPNum; i++)
	{
		const wpobject_t* wp = gWPArray[i]; // gWPArray is an array of pointers
		if (!wp)
		{
			continue;
		}

		// ignore unused entries
		if (wp->inuse == qfalse)
		{
			continue;
		}

		// Must be a red spawnpoint
		if ((wp->flags & WPFLAG_SPAWN_TEAM_RED) == 0)
		{
			continue;
		}

		// Valid red spawnpoint
		spawnList[spawnCount++] = i;
	}

	// No valid red waypoint spawnpoints — fallback to normal logic
	if (spawnCount <= 0)
	{
		return qfalse;
	}

	// Pick a random free waypoint spawnpoint; all taken: the normal spawn points
	const int chosen = BOT_FreeSpawnWP(spawnList, spawnCount);
	if (chosen < 0)
	{
		return qfalse;
	}

	// Get pointer to the chosen waypoint and copy its origin
	const wpobject_t* chosenWP = gWPArray[chosen];

	if (!chosenWP)
	{
		return qfalse;
	}

	VectorCopy(chosenWP->origin, outOrigin);

	return qtrue;
}

qboolean BOT_FindFFAWaypointSpawnPoint(gentity_t* bot, vec3_t outOrigin)
{
	// Validate bot entity and client
	const qboolean botValid = (bot && bot->client) ? qtrue : qfalse;
	if (botValid == qfalse)
	{
		return qfalse;
	}

	// static: too big for the stack, and BG_Alloc is never freed: asked for on every call, this ran the pool dry
	static int spawnList[MAX_WPARRAY_SIZE];

	int spawnCount = 0;

	// ---------------------------------------------------------
	// Scan all waypoints for NEUTRAL spawn flags only
	// ---------------------------------------------------------
	for (int i = 0; i < gWPNum; i++)
	{
		const wpobject_t* wp = gWPArray[i]; // gWPArray is an array of pointers
		if (!wp)
		{
			continue;
		}

		// ignore unused entries
		if (wp->inuse == qfalse)
		{
			continue;
		}

		// Must be a neutral spawnpoint
		if ((wp->flags & WPFLAG_SPAWN_NEUTRAL) == 0)
		{
			continue;
		}

		// Valid FFA spawnpoint
		spawnList[spawnCount++] = i;
	}

	// No valid FFA waypoint spawnpoints — fallback to normal logic
	if (spawnCount <= 0)
	{
		return qfalse;
	}

	// Pick a random free waypoint spawnpoint; all taken: the normal spawn points
	const int chosen = BOT_FreeSpawnWP(spawnList, spawnCount);
	if (chosen < 0)
	{
		return qfalse;
	}

	// Get pointer to the chosen waypoint and copy its origin
	const wpobject_t* chosenWP = gWPArray[chosen];

	if (!chosenWP)
	{
		return qfalse;
	}

	VectorCopy(chosenWP->origin, outOrigin);

	return qtrue;
}

/*
===========
SelectCTFSpawnPoint

============
*/
gentity_t* SelectCTFSpawnPoint(const team_t team, const int teamstate, vec3_t origin, vec3_t angles,
	const qboolean isbot)
{
	gentity_t* spot = SelectRandomTeamSpawnPoint(teamstate, team, -1);

	if (!spot)
	{
		return SelectSpawnPoint(vec3_origin, origin, angles, team, isbot);
	}

	VectorCopy(spot->s.origin, origin);
	origin[2] += 9;
	VectorCopy(spot->s.angles, angles);

	return spot;
}

static vec3_t playerMins = { -15, -15, DEFAULT_MINS_2 };
static vec3_t playerMaxs = { 15, 15, DEFAULT_MAXS_2 };
extern qboolean CheckforGoodSpawnPoint(vec3_t location, qboolean playersolidcheck);

//checks to see if a certain location would telefrag.
static qboolean PointWouldTelefrag(vec3_t point)
{
	vec3_t mins = { 0 }, maxs = { 0 };

	// static: too big for the stack, and BG_Alloc is never freed: asked for on every call, this ran the pool dry
	static int touch[MAX_GENTITIES];

	// Compute bounding box around the point
	VectorAdd(point, playerMins, mins);
	VectorAdd(point, playerMaxs, maxs);

	const int num = trap->EntitiesInBox(mins, maxs, touch, MAX_GENTITIES);

	for (int i = 0; i < num; i++)
	{
		const gentity_t* hit = &g_entities[touch[i]];

		// If any client entity is inside the box, telefrag would occur
		if (hit && hit->client)
		{
			return qtrue;
		}
	}

	return qfalse;
}

//checks to see if a certain spawnpoint would telefrag, then scans around it see if it can
//open positions.
qboolean SPSpawnpointCheck(vec3_t spawnloc)
{
	vec3_t originalLoc = { 0 };

	//check first position
	if (CheckforGoodSpawnPoint(spawnloc, qtrue) && !PointWouldTelefrag(spawnloc))
	{
		return qtrue;
	}

	//save original position
	VectorCopy(spawnloc, originalLoc);

	Com_Printf("Default spawnpoint is occuped, checking for nearby safe spots.\n");

	for (int i = 0; i < 9; i++)
	{
		VectorCopy(originalLoc, spawnloc);

		//left/right movement
		if (i == 0 || i > 5)
		{
			//left
			spawnloc[0] += 60;
		}
		else if (i > 1 && i < 5)
		{
			//right
			spawnloc[0] -= 60;
		}

		//forward/back
		if (i >= 0 && i < 3)
		{
			//forward
			spawnloc[1] += 60;
		}
		else if (i < 7 && i > 3)
		{
			//backward
			spawnloc[1] -= 60;
		}
		else if (i == 8)
		{
			//straight up
			spawnloc[2] += 90;
		}

		if (!CheckforGoodSpawnPoint(spawnloc, qtrue))
		{
			//bad spot
			continue;
		}

		if (!PointWouldTelefrag(spawnloc))
		{
			return qtrue;
		}
	}

	return qfalse;
}

// does this player start set anything off (its target names something on the map)? (2026-12-21) md_ga_sith has two starts:
// one fires the map's opening, the other is left over, its target is nowhere on the map. Taken - it stands first - the
// opening never ran: no character and no dark side for the player, his own droids took him for a Jedi
static qboolean G_SpawnSpotFires(const gentity_t* spot)
{
	return spot && spot->target && spot->target[0] && G_Find(NULL, FOFS(targetname), spot->target) ? qtrue : qfalse;
}

//special spawnpoint selection code for CoOp mode.  We need this because SP
//requires you to select the CLOSEST valid spawnpoint and because SP doesn't have enough
//read spawnpoints to start with
gentity_t* SelectSPSpawnPoint(vec3_t origin, vec3_t angles)
{
	gentity_t* spot = NULL;
	gentity_t* bestspot = NULL;
	vec3_t bestspawnloc = { 0 };
	int bestSeq = 99;

	// ---------------------------------------------------------
	// Scan all SP deathmatch spawnpoints
	// ---------------------------------------------------------
	while ((spot = G_Find(spot, FOFS(classname), "info_player_deathmatch")) != NULL)
	{
		vec3_t spawnloc = { 0 };
		VectorCopy(spot->s.origin, spawnloc);

		// Skip telefrag‑unsafe spawnpoints
		if (SPSpawnpointCheck(spawnloc) == qfalse)
		{
			continue;
		}

		// Pick the lowest sequence number (of two with the same one that which sets something off)
		if (spot->genericValue1 < bestSeq
			|| bestspot && spot->genericValue1 == bestSeq && !G_SpawnSpotFires(bestspot) && G_SpawnSpotFires(spot))
		{
			bestspot = spot;
			bestSeq = spot->genericValue1;
			VectorCopy(spawnloc, bestspawnloc);
		}
	}

	// ---------------------------------------------------------
	// Fallback: no safe spawnpoint found
	// ---------------------------------------------------------
	if (bestspot == NULL)
	{
		bestspot = G_Find(NULL, FOFS(classname), "info_player_deathmatch");

		if (bestspot == NULL)
		{
			// Hard failure — no spawnpoints exist at all
			Com_Printf(S_COLOR_RED "SelectSPSpawnPoint: no info_player_deathmatch found\n");
			trap->Error(ERR_DROP, "SelectSPSpawnPoint couldn't find any spawnpoints.\n");
			return NULL; // unreachable after ERR_DROP, but keeps analyzer happy
		}

		// Use the first available spawnpoint
		VectorCopy(bestspot->s.origin, bestspawnloc);
	}

	// ---------------------------------------------------------
	// Output final spawn origin & angles
	// ---------------------------------------------------------
	VectorCopy(bestspawnloc, origin);
	origin[2] += 9; // lift slightly above ground
	VectorCopy(bestspot->s.angles, angles);

	return bestspot;
}

/*
===========
SelectSiegeSpawnPoint

============
*/
gentity_t* SelectSiegeSpawnPoint(const int siegeClass, const team_t team, const int teamstate, vec3_t origin,
	vec3_t angles,
	const qboolean isbot)
{
	gentity_t* spot = SelectRandomTeamSpawnPoint(teamstate, team, siegeClass);

	if (!spot)
	{
		return SelectSpawnPoint(vec3_origin, origin, angles, team, isbot);
	}

	VectorCopy(spot->s.origin, origin);
	origin[2] += 9;
	VectorCopy(spot->s.angles, angles);

	return spot;
}

/*---------------------------------------------------------------------------*/

static int QDECL SortClients(const void* a, const void* b)
{
	return *(int*)a - *(int*)b;
}

/*
==================
TeamplayLocationsMessage

Format:
	clientNum location health armor weapon powerups

==================
*/
typedef struct
{
	int location;
	int health;
	int armor;
	int weapon;
	int powerups;
} teamOverLay_t;

teamOverLay_t oldOverLayData[MAX_CLIENTS];

void TeamplayInfoMessage(const gentity_t* ent)
{
	// Validate client and team info flag
	if (!ent || !ent->client || ent->client->pers.teamInfo == qfalse)
	{
		return;
	}

	int team = 0;

	// Spectators follow the team of the client they are watching
	if (ent->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		if (ent->client->sess.spectatorState != SPECTATOR_FOLLOW ||
			ent->client->sess.spectatorClient < 0)
		{
			return;
		}

		const gentity_t* followed = &g_entities[ent->client->sess.spectatorClient];
		if (!followed || !followed->client)
		{
			return;
		}

		team = followed->client->sess.sessionTeam;
	}
	else
	{
		team = ent->client->sess.sessionTeam;
	}

	// Only RED or BLUE teams get overlays
	if (team != TEAM_RED && team != TEAM_BLUE)
	{
		return;
	}

	// ---------------------------------------------------------
	// Build list of up to 8 teammates (sorted by client order)
	// ---------------------------------------------------------
	int clients[TEAM_MAXOVERLAY] = { 0 };
	int cnt = 0;

	for (int i = 0; i < sv_maxclients.integer && cnt < TEAM_MAXOVERLAY; i++)
	{
		gentity_t* player = &g_entities[level.sortedClients[i]];

		if (player->inuse &&
			player->client &&
			player->client->sess.sessionTeam == team)
		{
			clients[cnt++] = level.sortedClients[i];
		}
	}

	// Sort the selected clients by clientNum
	qsort(clients, cnt, sizeof(clients[0]), SortClients);

	// ---------------------------------------------------------
	// Allocate large string buffer safely (fixes C6262)
	// static: too big for the stack, and BG_Alloc is never freed: asked for on every call, this ran the pool dry
	static char string[8192];

	string[0] = '\0';
	size_t stringlength = 0;

	// ---------------------------------------------------------
	// Build overlay entries
	// ---------------------------------------------------------
	cnt = 0;

	for (int i = 0; i < sv_maxclients.integer && cnt < TEAM_MAXOVERLAY; i++)
	{
		gentity_t* player = &g_entities[i];

		if (!player->inuse || !player->client)
		{
			continue;
		}

		if (player->client->sess.sessionTeam != team)
		{
			continue;
		}

		char entry[1024] = { 0 };
		int h = 0, a = 0;

		// -----------------------------------------------------
		// Temp spectate: health/armor = 0
		// -----------------------------------------------------
		if (player->client->tempSpectate >= level.time)
		{
			h = 0;
			a = 0;

			// Avoid sending duplicate overlay data
			if (ent->client->pers.SJE_clientplugin &&
				oldOverLayData[i].location == player->client->pers.teamState.location &&
				oldOverLayData[i].health == h &&
				oldOverLayData[i].armor == a &&
				oldOverLayData[i].weapon == player->client->ps.weapon &&
				oldOverLayData[i].powerups == player->s.powerups)
			{
				continue;
			}

			// Save new overlay data
			oldOverLayData[i].location = player->client->pers.teamState.location;
			oldOverLayData[i].health = h;
			oldOverLayData[i].armor = a;
			oldOverLayData[i].weapon = player->client->ps.weapon;
			oldOverLayData[i].powerups = player->s.powerups;

			Com_sprintf(entry, sizeof(entry),
				" %i %i %i %i %i %i",
				i, 0, h, a, 0, 0);
		}
		else
		{
			// -------------------------------------------------
			// Normal player: real health/armor
			// -------------------------------------------------
			h = player->client->ps.stats[STAT_HEALTH];
			a = player->client->ps.stats[STAT_ARMOR];

			if (h < 0) h = 0;
			if (a < 0) a = 0;

			Com_sprintf(entry, sizeof(entry),
				" %i %i %i %i %i %i",
				i,
				player->client->pers.teamState.location,
				h,
				a,
				player->client->ps.weapon,
				player->s.powerups);
		}

		// -----------------------------------------------------
		// Safe bounds check (fixes overflow warning)
		// -----------------------------------------------------
		const size_t j = strlen(entry);
		const size_t nextIndex = stringlength + j;

		if (nextIndex >= 8192)
		{
			break;
		}

		strcpy(string + stringlength, entry);
		stringlength = nextIndex;
		cnt++;
	}

	// ---------------------------------------------------------
	// Send overlay only if at least one entry was added
	// ---------------------------------------------------------
	if (cnt > 0)
	{
		trap->SendServerCommand(ent - g_entities,
			va("tinfo %i %s", cnt, string));
	}
}

void CheckTeamStatus(void)
{
	if (level.time - level.lastTeamLocationTime > TEAM_LOCATION_UPDATE_TIME)
	{
		gentity_t* ent = NULL;
		int i = 0;
		level.lastTeamLocationTime = level.time;

		for (i = 0; i < sv_maxclients.integer; i++)
		{
			ent = g_entities + i;

			if (!ent->client)
			{
				continue;
			}

			if (ent->client->pers.connected != CON_CONNECTED)
			{
				continue;
			}

			if (ent->inuse && (ent->client->sess.sessionTeam == TEAM_RED || ent->client->sess.sessionTeam == TEAM_BLUE))
			{
				const locationData_t* loc = Team_GetLocation(ent);
				if (loc)
					ent->client->pers.teamState.location = loc->cs_index;
				else
					ent->client->pers.teamState.location = 0;
			}
		}

		for (i = 0; i < sv_maxclients.integer; i++)
		{
			ent = g_entities + i;

			if (!ent->client) // uhm
				continue;

			if (ent->client->pers.connected != CON_CONNECTED)
			{
				continue;
			}

			if (ent->inuse)
			{
				TeamplayInfoMessage(ent);
			}
		}
	}
}

/*-----------------------------------------------------------------*/

/*QUAKED team_CTF_redplayer (1 0 0) (-16 -16 -16) (16 16 32)
Only in CTF games.  Red players spawn here at game start.
*/
void SP_team_CTF_redplayer(gentity_t* ent)
{}

/*QUAKED team_CTF_blueplayer (0 0 1) (-16 -16 -16) (16 16 32)
Only in CTF games.  Blue players spawn here at game start.
*/
void SP_team_CTF_blueplayer(gentity_t* ent)
{}

/*QUAKED team_CTF_redspawn (1 0 0) (-16 -16 -24) (16 16 32)
potential spawning position for red team in CTF games.
Targets will be fired when someone spawns in on them.
*/
void SP_team_CTF_redspawn(gentity_t* ent)
{}

/*QUAKED team_CTF_bluespawn (0 0 1) (-16 -16 -24) (16 16 32)
potential spawning position for blue team in CTF games.
Targets will be fired when someone spawns in on them.
*/
void SP_team_CTF_bluespawn(gentity_t* ent)
{}