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

#include "../icarus/IcarusInterface.h"
#include "../cgame/cg_local.h"
#include "Q3_Interface.h"
#include "g_local.h"
#include "g_functions.h"
#include "anims.h"
#include "wp_saber.h"
#include "g_vehicles.h"
#include "objectives.h"
#include "b_local.h"

extern int wp_saber_init_blade_data(gentity_t* ent);
extern void G_CreateG2AttachedWeaponModel(gentity_t* ent, const char* ps_weapon_model, const int bolt_num, const int weapon_num);
extern void Boba_Precache();
extern void Mando_Precache();
extern qboolean HeIsJedi(const gentity_t* ent);
extern cvar_t* com_outcast;

extern cvar_t* g_char_model;
extern cvar_t* g_char_skin_head;
extern cvar_t* g_char_skin_torso;
extern cvar_t* g_char_skin_legs;
extern cvar_t* g_char_color_red;
extern cvar_t* g_char_color_green;
extern cvar_t* g_char_color_blue;
extern cvar_t* g_saber;
extern cvar_t* g_saber2;
extern cvar_t* g_saber_color;
extern cvar_t* g_saber2_color;
extern cvar_t* g_saberDarkSideSaberColor;
extern void TurnBarrierOff(gentity_t* ent);

// GClient.c -- client functions that don't happen every frame

float DEFAULT_MINS_0 = -16;
float DEFAULT_MINS_1 = -16;
float DEFAULT_MAXS_0 = 16;
float DEFAULT_MAXS_1 = 16;
float DEFAULT_PLAYER_RADIUS = sqrt(DEFAULT_MAXS_0 * DEFAULT_MAXS_0 + DEFAULT_MAXS_1 * DEFAULT_MAXS_1);
vec3_t playerMins = { DEFAULT_MINS_0, DEFAULT_MINS_1, DEFAULT_MINS_2 };
vec3_t playerMinsStep = { DEFAULT_MINS_0, DEFAULT_MINS_1, DEFAULT_MINS_2 + STEPSIZE };
vec3_t playerMaxs = { DEFAULT_MAXS_0, DEFAULT_MAXS_1, DEFAULT_MAXS_2 };
extern void Player_CheckBurn(const gentity_t* self);
extern void Player_CheckFreeze(const gentity_t* self);
extern void RemoveBarrier(gentity_t* ent);
void SP_misc_teleporter_dest(gentity_t* ent);

/*QUAK-ED info_player_deathmatch (1 0 1) (-16 -16 -24) (16 16 32) KEEP_PREV DROPTOFLOOR x x x STUN_BATON NOWEAPON x
potential spawning position for deathmatch games.
Targets will be fired when someone spawns in on them.
*/
void SP_info_player_intermission(gentity_t* ent)
{}

/*QUAKED info_player_intermission_red (1 0 1) (-16 -16 -24) (16 16 32)
The intermission will be viewed from this point.  Target an info_notnull for the view direction.

In a Siege game, the intermission will happen here if the Red (attacking) team wins
target - ent to look at
target2 - ents to use when this intermission point is chosen
*/
void SP_info_player_intermission_red(gentity_t* ent)
{}

/*QUAKED info_player_intermission_blue (1 0 1) (-16 -16 -24) (16 16 32)
The intermission will be viewed from this point.  Target an info_notnull for the view direction.

In a Siege game, the intermission will happen here if the Blue (defending) team wins
target - ent to look at
target2 - ents to use when this intermission point is chosen
*/
void SP_info_player_intermission_blue(gentity_t* ent)
{}

/*QUAKED info_player_duel (1 0 1) (-16 -16 -24) (16 16 32) initial
potential spawning position for duelists in duel.
Targets will be fired when someone spawns in on them.
"nobots" will prevent bots from using this spot.
"nohumans" will prevent non-bots from using this spot.
*/
void SP_info_player_duel(gentity_t* ent)
{
	//
}

/*QUAKED info_player_duel1 (1 0 1) (-16 -16 -24) (16 16 32) initial
potential spawning position for lone duelists in powerduel.
Targets will be fired when someone spawns in on them.
"nobots" will prevent bots from using this spot.
"nohumans" will prevent non-bots from using this spot.
*/
void SP_info_player_duel1(gentity_t* ent)
{
	//
}

/*QUAKED info_player_duel2 (1 0 1) (-16 -16 -24) (16 16 32) initial
potential spawning position for paired duelists in powerduel.
Targets will be fired when someone spawns in on them.
"nobots" will prevent bots from using this spot.
"nohumans" will prevent non-bots from using this spot.
*/
void SP_info_player_duel2(gentity_t* ent)
{
	//
}

/*QUAKED info_player_siegeteam1 (1 0 0) (-16 -16 -24) (16 16 32)
siege start point - team1
name and behavior of team1 depends on what is defined in the
.siege file for this level

startoff - if non-0 spawn point will be disabled until used
idealclass - if specified, this spawn point will be considered
"ideal" for players of this class name. Corresponds to the name
entry in the .scl (siege class) file.
Targets will be fired when someone spawns in on them.
*/
void SP_info_player_siegeteam1(gentity_t* ent)
{
	//
}

/*QUAKED info_player_siegeteam2 (0 0 1) (-16 -16 -24) (16 16 32)
siege start point - team2
name and behavior of team2 depends on what is defined in the
.siege file for this level

startoff - if non-0 spawn point will be disabled until used
idealclass - if specified, this spawn point will be considered
"ideal" for players of this class name. Corresponds to the name
entry in the .scl (siege class) file.
Targets will be fired when someone spawns in on them.
*/
void SP_info_player_siegeteam2(gentity_t* ent)
{
	//
}

/*QUAK-ED info_player_deathmatch (1 0 1) (-16 -16 -24) (16 16 32) KEEP_PREV DROPTOFLOOR x x x STUN_BATON NOWEAPON x
potential spawning position for deathmatch games.
Targets will be fired when someone spawns in on them.
*/
void SP_info_player_deathmatch(gentity_t* ent)
{
	SP_misc_teleporter_dest(ent);

	if (ent->spawnflags & 32) // STUN_BATON
	{
		RegisterItem(FindItemForWeapon(WP_MELEE));
		//RegisterItem( FindItemForWeapon( WP_STUN_BATON ));
	}
	else
	{
		RegisterItem(FindItemForWeapon(WP_SABER));
		//these are given in ClientSpawn(), but we register them now before cgame starts
		saberInfo_t saber = {};
		WP_SaberParseParms(g_saber->string, &saber); //get saber sounds and models cached before client begins
		if (saber.model) G_ModelIndex(saber.model);
		if (saber.brokenSaber1) G_ModelIndex(saber.brokenSaber1);
		if (saber.brokenSaber2) G_ModelIndex(saber.brokenSaber2);
		if (saber.skin) G_SkinIndex(saber.skin);
		WP_SaberFreeStrings(saber);
	}
}

/*QUAKED info_player_start (1 0 0) (-16 -16 -24) (16 16 32) KEEP_PREV DROPTOFLOOR x x x STUN_BATON NOWEAPON x
KEEP_PREV - keep previous health + armor
DROPTOFLOOR - Player will start on the first solid structure under it
STUN_BATON - Gives player the stun baton and bryar pistol, but not the saber, plus any weapons they may have carried over from previous levels.

Targets will be fired when someone spawns in on them.
equivalant to info_player_deathmatch
*/
void SP_info_player_start(gentity_t* ent)
{
	ent->classname = "info_player_deathmatch";

	SP_info_player_deathmatch(ent);
}

/*QUAKED info_player_start_blue (1 0 0) (-16 -16 -24) (16 16 32) INITIAL
For Blue Team DM starts

Targets will be fired when someone spawns in on them.
equivalent to info_player_deathmatch

INITIAL - The first time a player enters the game, they will be at an 'initial' spot.

"nobots" will prevent bots from using this spot.
"nohumans" will prevent non-bots from using this spot.
*/
void SP_info_player_start_blue(gentity_t* ent)
{
	SP_info_player_deathmatch(ent);
}

/*QUAKED info_player_start_red (1 0 0) (-16 -16 -24) (16 16 32) INITIAL
For Red Team DM starts

Targets will be fired when someone spawns in on them.
equivalent to info_player_deathmatch

INITIAL - The first time a player enters the game, they will be at an 'initial' spot.

"nobots" will prevent bots from using this spot.
"nohumans" will prevent non-bots from using this spot.
*/
void SP_info_player_start_red(gentity_t* ent)
{
	SP_info_player_deathmatch(ent);
}

/*
=======================================================================

  SelectSpawnPoint

=======================================================================
*/

/*
================
SpotWouldTelefrag

================
*/
qboolean SpotWouldTelefrag(const gentity_t* spot, const team_t checkteam)
{
	static gentity_t* touch[MAX_GENTITIES];
	vec3_t mins = {}, maxs = {};

	// If we have a mins, use that instead of the hardcoded bounding box
	if (!VectorCompare(spot->mins, vec3_origin) && VectorLength(spot->mins))
		VectorAdd(spot->s.origin, spot->mins, mins);
	else
		VectorAdd(spot->s.origin, playerMins, mins);

	// If we have a maxs, use that instead of the hardcoded bounding box
	if (!VectorCompare(spot->maxs, vec3_origin) && VectorLength(spot->maxs))
		VectorAdd(spot->s.origin, spot->maxs, maxs);
	else
		VectorAdd(spot->s.origin, playerMaxs, maxs);

	const int num = gi.EntitiesInBox(mins, maxs, touch, MAX_GENTITIES);

	for (int i = 0; i < num; i++)
	{
		const gentity_t* hit = touch[i];
		if (hit != spot && hit->client && hit->client->ps.stats[STAT_HEALTH] > 0)
		{
			if (hit->contents & CONTENTS_BODY)
			{
				if (checkteam == TEAM_FREE || hit->client->playerTeam == checkteam)
				{
					//checking against teammates only...?
					return qtrue;
				}
			}
		}
	}

	return qfalse;
}

qboolean SpotWouldTelefrag2(const gentity_t* mover, vec3_t dest)
{
	static gentity_t* touch[MAX_GENTITIES]; // moved off stack
	vec3_t mins = {}, maxs = {};

	VectorAdd(dest, mover->mins, mins);
	VectorAdd(dest, mover->maxs, maxs);

	const int num = gi.EntitiesInBox(mins, maxs, touch, MAX_GENTITIES);

	for (int i = 0; i < num; i++)
	{
		const gentity_t* hit = touch[i];
		if (hit == mover)
			continue;

		if (hit->contents & mover->contents)
			return qtrue;
	}

	return qfalse;
}

/*
================
SelectNearestDeathmatchSpawnPoint

Find the spot that we DON'T want to use
================
*/
constexpr auto MAX_SPAWN_POINTS = 128;

static gentity_t* SelectNearestDeathmatchSpawnPoint(vec3_t from, team_t team)
{
	float nearestDist = static_cast<float>(WORLD_SIZE) * static_cast<float>(WORLD_SIZE);
	gentity_t* nearestSpot = nullptr;
	gentity_t* spot = nullptr;

	while ((spot = G_Find(spot, FOFS(classname), "info_player_deathmatch")) != nullptr)
	{
		if (spot->targetname != nullptr)
		{
			//this search routine should never find a spot that is targetted
			continue;
		}
		const float dist = DistanceSquared(spot->s.origin, from);
		if (dist < nearestDist)
		{
			nearestDist = dist;
			nearestSpot = spot;
		}
	}

	return nearestSpot;
}

/*
================
SelectRandomDeathmatchSpawnPoint

go to a random point that doesn't telefrag
================
*/

static gentity_t* SelectRandomDeathmatchSpawnPoint(team_t team)
{
	gentity_t* spots[MAX_SPAWN_POINTS]{};

	int count = 0;
	gentity_t* spot = nullptr;

	while ((spot = G_Find(spot, FOFS(classname), "info_player_deathmatch")) != nullptr && count < MAX_SPAWN_POINTS)
	{
		if (spot->targetname != nullptr)
		{
			//this search routine should never find a spot that is targetted
			continue;
		}
		if (SpotWouldTelefrag(spot, TEAM_FREE))
		{
			continue;
		}
		spots[count] = spot;
		count++;
	}

	// (2026-12-21) starts that set something off go before those that do not: md_ga_sith has a left over one, its target is
	// nowhere on the map. Who got that one (one time in four) stood on the map without its opening
	int fires = 0;
	for (int i = 0; i < count; i++)
	{
		if (spots[i]->target && spots[i]->target[0] && G_Find(nullptr, FOFS(targetname), spots[i]->target))
		{
			spots[fires++] = spots[i];
		}
	}
	if (fires)
	{
		count = fires;
	}

	if (!count)
	{
		// no spots that won't telefrag
		spot = G_Find(nullptr, FOFS(classname), "info_player_deathmatch");
		if (!spot)
		{
			return nullptr;
		}
		if (spot->targetname != nullptr)
		{
			//this search routine should never find a spot that is targetted
			return nullptr;
		}
		return spot;
	}

	const int selection = rand() % count;
	return spots[selection];
}

/*
================
SelectMultiplayerSpawnPoint

A multiplayer map played in singleplayer has no info_player_start / info_player_deathmatch, only the
spawn points of its game type: a random one of those (the first kind the map has, one that doesn't
telefrag if there is one; spots that are targeted, i.e. switched on later, only if there is nothing else)
================
*/
static gentity_t* SelectMultiplayerSpawnPoint()
{
	static const char* const classnames[] =
	{
		"info_player_siegeteam1", "info_player_siegeteam2",
		"team_CTF_redplayer", "team_CTF_blueplayer", "team_CTF_redspawn", "team_CTF_bluespawn",
		"info_player_duel", "info_player_duel1", "info_player_duel2",
		"info_player_start_red", "info_player_start_blue",
	};

	for (const char* classname : classnames)
	{
		gentity_t* spots[MAX_SPAWN_POINTS]{};
		int count = 0;
		gentity_t* fallback = nullptr;
		gentity_t* spot = nullptr;

		while ((spot = G_Find(spot, FOFS(classname), classname)) != nullptr && count < MAX_SPAWN_POINTS)
		{
			if (!fallback)
			{
				fallback = spot;
			}
			if (spot->targetname != nullptr || SpotWouldTelefrag(spot, TEAM_FREE))
			{
				continue;
			}
			spots[count++] = spot;
		}
		if (count)
		{
			return spots[rand() % count];
		}
		if (fallback)
		{
			return fallback;
		}
	}
	return nullptr;
}

/*
===========
SelectSpawnPoint

Chooses a player start, deathmatch start, etc
============
*/
gentity_t* SelectSpawnPoint(vec3_t avoid_point, const team_t team, vec3_t origin, vec3_t angles)
{
	gentity_t* spot = nullptr;
	gentity_t* nearestSpot = nullptr;

	if (level.spawntarget[0])
	{
		//we have a spawnpoint specified, try to find it
		if ((nearestSpot = spot = G_Find(nullptr, FOFS(targetname), level.spawntarget)) == nullptr)
		{
			//you HAVE to be able to find the desired spot
			G_Error("Couldn't find spawntarget %s\n", level.spawntarget);
		}
	}
	else
	{
		//not looking for a special startspot
		nearestSpot = SelectNearestDeathmatchSpawnPoint(avoid_point, team);

		spot = SelectRandomDeathmatchSpawnPoint(team);
		if (spot == nearestSpot)
		{
			// roll again if it would be real close to point of death
			spot = SelectRandomDeathmatchSpawnPoint(team);
		}
	}

	if (!spot)
	{
		// a multiplayer map (siege, CTF, duel) without singleplayer / deathmatch starts: use its own spawn points
		spot = SelectMultiplayerSpawnPoint();
	}

	// find a single player start spot
	if (!spot)
	{
		G_Error("Couldn't find a spawn point\n");
	}

	VectorCopy(spot->s.origin, origin);
	if (spot->spawnflags & 2)
	{
		trace_t tr;

		origin[2] = MIN_WORLD_COORD;
		gi.trace(&tr, spot->s.origin, playerMins, playerMaxs, origin, ENTITYNUM_NONE, MASK_PLAYERSOLID,
			static_cast<EG2_Collision>(0), 0);
		if (tr.fraction < 1.0 && !tr.allsolid && !tr.startsolid)
		{
			//found a floor
			VectorCopy(tr.endpos, origin);
		}
		else
		{
			//In solid or too far
			VectorCopy(spot->s.origin, origin);
		}
	}

	origin[2] += 9;
	VectorCopy(spot->s.angles, angles);

	return spot;
}

//======================================================================

/*
==================
SetClientViewAngle

==================
*/
void SetClientViewAngle(gentity_t* ent, vec3_t angle)
{
	// set the delta angle
	for (int i = 0; i < 3; i++)
	{
		ent->client->ps.delta_angles[i] = ANGLE2SHORT(angle[i]) - ent->client->pers.cmd_angles[i] & 0xffff;
	}
	VectorCopy(angle, ent->s.angles);
	VectorCopy(ent->s.angles, ent->client->ps.viewangles);
}

/*
================
respawn
================
*/
void respawn(gentity_t* ent)
{
	gi.SendConsoleCommand("load *respawn\n"); // special case
}

/*
===========
ClientCheckName
============
*/
static void client_clean_name(const char* in, char* out, const int outSize)
{
	int outpos = 0, colorless_len = 0, spaces = 0, ats = 0;

	// discard leading spaces
	for (; *in == ' '; in++);

	// discard leading asterisk's (fail raven for using * as a skipnotify)
	// apparently .* causes the issue too so... derp
	//for(; *in == '*'; in++);

	for (; *in && outpos < outSize - 1; in++)
	{
		out[outpos] = *in;

		if (*in == ' ')
		{
			// don't allow too many consecutive spaces
			if (spaces > 2)
				continue;

			spaces++;
		}
		else if (*in == '@')
		{
			// don't allow too many consecutive at signs
			if (ats > 2)
				continue;

			ats++;
		}
		else if (outpos > 0 && out[outpos - 1] == Q_COLOR_ESCAPE)
		{
			if (Q_IsColorStringExt(&out[outpos - 1]))
			{
				colorless_len--;

#if 0
				if (ColorIndex(*in) == 0)
				{// Disallow color black in names to prevent players from getting advantage playing in front of black backgrounds
					outpos--;
					continue;
				}
#endif
			}
			else
			{
				spaces = ats = 0;
				colorless_len++;
			}
		}
		else
		{
			spaces = ats = 0;
			colorless_len++;
		}

		outpos++;
	}

	out[outpos] = '\0';

	// don't allow empty names
	if (*out == '\0' || colorless_len == 0)
		Q_strncpyz(out, "Padawan", outSize);
}

// -----------------------------------------------------------------------------
// reset communicating / dash / speed-related state after save-load
// -----------------------------------------------------------------------------
static void Client_ResetCommunicatingDashAndSpeedState(gclient_t* client)
{
	// Clear communicating / gesture / special flags
	client->ps.communicatingflags &= ~(1 << CF_SABERLOCK_ADVANCE);
	client->ps.communicatingflags &= ~(1 << CF_SABERLOCKING);
	client->ps.communicatingflags &= ~(1 << CF_SURRENDERING);
	client->ps.communicatingflags &= ~(1 << CF_RESPECTING);
	client->ps.communicatingflags &= ~(1 << CF_GESTURING);
	client->ps.communicatingflags &= ~(1 << CF_DASHING);
	client->ps.communicatingflags &= ~(1 << CF_KICKING);
	client->ps.communicatingflags &= ~(1 << CF_SABERSMASHING);
	// Reset speed timers
	client->ps.forcePowerDebounce[FP_SPEED] = 0;
	client->ps.forcePowerDuration[FP_SPEED] = 0;
	client->ps.forceAllowDeactivateTime = 0;
	client->ps.forceSpeedRecoveryTime = 0;
	client->ps.forcePowersActive &= ~(1 << FP_SPEED);

	// Reset dash timers/count so cooldowns don't block post-load dashing
	client->ps.dashstartTime = 0;
	client->ps.dashlaststartTime = 0;
	client->ps.Dash_Count = 0;
	client->ps.Dash_NPC_Count = 0;
	client->ps.pm_flags &= ~PMF_DASH_HELD;
	client->pers.lastCommand.buttons &= ~BUTTON_DASH;
	client->ps.SaberSmashStartTime = 0;
	client->ps.SaberSmashLastStartTime = 0;
	client->ps.Smash_Count = 0;
	// Also clear any persisted command/button state that may have been saved
	// (e.g. held dash in client->pers.cmd) so the player doesn't need to
	// press another key after load to re-enable normal dashing.
	client->pers.cmd.buttons &= ~BUTTON_DASH;
	client->pers.cmd.forwardmove = 0;
	client->pers.cmd.rightmove = 0;
	client->pers.cmd.upmove = 0;
	client->latched_buttons &= ~BUTTON_DASH;
	client->buttons &= ~BUTTON_DASH;

	// Clear userInt3 CF_DASHING flag if a saved game mistakenly left it set.
	client->ps.userInt3 &= ~(1 << FLAG_DASHING);
}

/*
===========
client_userinfo_changed

Called from ClientConnect when the player first connects and
directly by the server system when the player updates a userinfo variable.

The game can override any of the settings and call gi.SetUserinfo
if desired.
============
*/
void client_userinfo_changed(const int clientNum)
{
	const gentity_t* ent = g_entities + clientNum;
	gclient_t* client = ent->client;
	char userinfo[MAX_INFO_STRING] = { 0 }, buf[MAX_INFO_STRING] = { 0 },
		sound[MAX_STRING_CHARS] = { 0 }, oldname[34] = { 0 };

	gi.GetUserinfo(clientNum, userinfo, sizeof userinfo);

	// set name
	Q_strncpyz(oldname, client->pers.netname, sizeof oldname);
	const char* s = Info_ValueForKey(userinfo, "name");
	client_clean_name(s, client->pers.netname, sizeof client->pers.netname);

	// set max health
	constexpr int max_health = 100;

	client->pers.maxHealth = player->client->ps.stats[STAT_MAX_HEALTH];
	if (client->pers.maxHealth < 1 || client->pers.maxHealth > max_health)
		client->pers.maxHealth = 100;
	client->ps.stats[STAT_MAX_HEALTH] = client->pers.maxHealth;

	// sounds
	Q_strncpyz(sound, Info_ValueForKey(userinfo, "snd"), sizeof sound);

	// send over a subset of the userinfo keys so other clients can
	// print scoreboards, display models, and play custom sounds
	buf[0] = '\0';
	Q_strcat(buf, sizeof buf, va("n\\%s\\", client->pers.netname));
	Q_strcat(buf, sizeof buf, va("t\\%i\\", client->sess.sessionTeam));
	Q_strcat(buf, sizeof buf, "headModel\\\\");
	Q_strcat(buf, sizeof buf, "torsoModel\\\\");
	Q_strcat(buf, sizeof buf, "legsModel\\\\");
	Q_strcat(buf, sizeof buf, va("hc\\%i\\", client->pers.maxHealth));
	Q_strcat(buf, sizeof buf, va("snd\\%s\\", sound));

	gi.SetConfigstring(CS_PLAYERS + clientNum, buf);
}

/*
===========
ClientConnect

Called when a player begins connecting to the server.
Called again for every map change or tournement restart.

The session information will be valid after exit.

Return NULL if the client should be allowed, otherwise return
a string with the reason for denial.

Otherwise, the client will be sent the current gamestate
and will eventually get to ClientBegin.

firstTime will be qtrue the very first time a client connects
to the server machine, but qfalse on map changes and tournement
restarts.
============
*/
char* client_connect(const int clientNum, const qboolean first_time,
	const SavedGameJustLoaded_e e_saved_game_just_loaded)
{
	gentity_t* ent = &g_entities[clientNum];
	char userinfo[MAX_INFO_STRING] = { 0 };

	gi.GetUserinfo(clientNum, userinfo, sizeof userinfo);

	// they can connect
	ent->client = level.clients + clientNum;
	gclient_t* client = ent->client;

	//	if (!qbFromSavedGame)
	if (e_saved_game_just_loaded != eFULL)
	{
		const clientSession_t savedSess = client->sess; //
		memset(client, 0, sizeof * client);
		client->sess = savedSess;
		if (first_time)
		{
			//not loading full, and directconnect
			client->playerTeam = TEAM_PLAYER;
			//set these now because after an auto_load kyle can see your team for a bit before you really join.
			client->enemyTeam = TEAM_ENEMY;

			// Reset communicating / dash / speed-related state on full save-load
			Client_ResetCommunicatingDashAndSpeedState(client);
		}
	}

	client->pers.connected = CON_CONNECTING;

	if (e_saved_game_just_loaded == eFULL) //qbFromSavedGame)
	{
		// G_WriteClientSessionData( client ); // forget it, this is DM stuff anyway
		// get and distribute relevent paramters
		client_userinfo_changed(clientNum);

		// Reset communicating / dash / speed-related state on full save-load
		Client_ResetCommunicatingDashAndSpeedState(client);
	}
	else
	{
		// read or initialize the session data
		if (first_time)
		{
			G_InitSessionData(client);
		}
		G_ReadSessionData(client);

		// get and distribute relevent paramters
		client_userinfo_changed(clientNum);

		// Reset communicating / dash / speed-related state on full save-load
		Client_ResetCommunicatingDashAndSpeedState(client);

		// don't do the "xxx connected" messages if they were caried over from previous level
		if (first_time)
		{
			gi.SendServerCommand(-1, "print \"%s connected\n\"", client->pers.netname);
		}
	}

	return nullptr;
}

/*
===========
ClientBegin

called when a client has finished connecting, and is ready
to be placed into the level.  This will happen every level load,
and on transition between teams, but doesn't happen on respawns
============
*/
void client_begin(const int clientNum, const usercmd_t* cmd, const SavedGameJustLoaded_e e_saved_game_just_loaded)
{
	gentity_t* ent = g_entities + clientNum;
	gclient_t* client = level.clients + clientNum;

	if (e_saved_game_just_loaded == eFULL)
	{
		client->pers.connected = CON_CONNECTED;
		ent->client = client;
		ClientSpawn(ent, e_saved_game_just_loaded);

		// Reset communicating / dash / speed-related state on full save-load
		Client_ResetCommunicatingDashAndSpeedState(client);
	}
	else
	{
		if (ent->linked)
		{
			gi.unlinkentity(ent);
		}
		G_InitGentity(ent, qfalse);
		ent->e_TouchFunc = touchF_NULL;
		ent->e_PainFunc = painF_PlayerPain;
		ent->client = client;

		client->pers.connected = CON_CONNECTED;
		client->pers.teamState.state = TEAM_BEGIN;
		VectorCopyM(cmd->angles, client->pers.cmd_angles);

		memset(&client->ps, 0, sizeof client->ps);
		if (gi.Cvar_VariableIntegerValue("g_clearstats"))
		{
			memset(&client->sess.missionStats, 0, sizeof client->sess.missionStats);
			client->sess.missionStats.totalSecrets = gi.Cvar_VariableIntegerValue("newTotalSecrets");
		}

		// locate ent at a spawn point
		if (ClientSpawn(ent, e_saved_game_just_loaded)) // SavedGameJustLoaded_e
		{
			// send teleport event
		}
		client->ps.inventory[INV_GOODIE_KEY] = 0;
		client->ps.inventory[INV_SECURITY_KEY] = 0;

		// Reset communicating / dash / speed-related state on full save-load
		Client_ResetCommunicatingDashAndSpeedState(client);
	}
}

/*
============
Player_CacheFromPrevLevel
  Description	: just need to grab the weapon items we're going to have when we spawn so they'll be cached
  Return type	: void
  Argument		: void
============
*/
extern gitem_t* FindItemForInventory(int inv);

void Player_CacheFromPrevLevel()
{
	char s[MAX_STRING_CHARS] = {};

	// ---------------------------------------------------------
	// Load the saved player string
	// ---------------------------------------------------------
	gi.Cvar_VariableStringBuffer(sCVARNAME_PLAYERSAVE, s, sizeof s);

	// Nothing saved → nothing to cache
	if (s[0] == '\0')
	{
		return;
	}

	// ---------------------------------------------------------
	// Parse the first four integers:
	//   health, armor, weapon bits, item bits
	// ---------------------------------------------------------
	int dummy = 0;
	int weaponBits = 0;
	int itemBits = 0;

	const int parsed = sscanf(
		s,
		"%i %i %i %i",
		&dummy,        // STAT_HEALTH (ignored)
		&dummy,        // STAT_ARMOR  (ignored)
		&weaponBits,   // STAT_WEAPONS
		&itemBits      // STAT_ITEMS
	);

	if (parsed < 4)
	{
		Com_Printf("Player_CacheFromPrevLevel: sscanf failed\n");
		return;
	}

	// ---------------------------------------------------------
	// Register weapons based on bitmask
	// ---------------------------------------------------------
	for (int i = 1; i < 16; i++)
	{
		if ((weaponBits & (1 << i)) != 0)
		{
			RegisterItem(FindItemForWeapon(static_cast<weapon_t>(i)));
		}
	}

	// ---------------------------------------------------------
	// Register inventory items based on bitmask
	// ---------------------------------------------------------
	for (int i = 0; i < 16; i++)
	{
		if ((itemBits & (1 << i)) != 0)
		{
			RegisterItem(FindItemForInventory(i));
		}
	}
}

/*
============
Player_RestoreFromPrevLevel
  Description	: retrieve maptransition data recorded by server when exiting previous level (to carry over weapons/ammo/health/etc)
  Return type	: void
  Argument		: gentity_t *ent
============
*/
extern void G_Shop_RestoreFromPrevLevel(gentity_t* ent);
extern int G_Shop_StartCredits();

static void Player_RestoreFromPrevLevel(gentity_t* ent)
{
	gclient_t* client = ent->client;

	// Safety check: client must exist
	if (client == nullptr)
	{
		gi.Printf("Player_RestoreFromPrevLevel: NULL client on entity %d\n", ent->s.number);
		return;
	}

	char s[MAX_STRING_CHARS] = {};

	// Load the main player-save string
	gi.Cvar_VariableStringBuffer(sCVARNAME_PLAYERSAVE, s, sizeof(s));

	// If nothing stored, nothing to restore
	if (s[0] == '\0')
	{
		return;
	}

	char saber1Name[MAX_QPATH] = {};
	char saber0Name[MAX_QPATH] = {};

	// Per-blade active flags and colors for both sabers
	int           saber1BladeActive[8] = { 0 };
	int           saber2BladeActive[8] = { 0 };
	unsigned int  saber1BladeColor[8] = { 0u };
	unsigned int  saber2BladeColor[8] = { 0u };

	// We expect a fixed number of fields from the save string
	const int expectedFields = 53;

	const int numScanned = sscanf(
		s,
		"%i %i %i %i %i %i %i %f %f %f %i %i %i %i %i %s %i %i %i %i %i %i %i %i %u %u %u %u %u %u %u %u %s %i %i %i %i %i %i %i %i %u %u %u %u %u %u %u %u %i %i %i %i",
		&client->ps.stats[STAT_HEALTH],
		&client->ps.stats[STAT_ARMOR],
		&client->ps.stats[STAT_WEAPONS],
		&client->ps.stats[STAT_ITEMS],
		&client->ps.weapon,
		&client->ps.weaponstate,
		&client->ps.batteryCharge,
		&client->ps.viewangles[0],
		&client->ps.viewangles[1],
		&client->ps.viewangles[2],
		// force power data
		&client->ps.forcePowersKnown,
		&client->ps.forcePower,
		&client->ps.forcePowerMax,
		&client->ps.forcePowerRegenRate,
		&client->ps.forcePowerRegenAmount,
		// saber 1 data
		saber0Name,
		&saber1BladeActive[0],
		&saber1BladeActive[1],
		&saber1BladeActive[2],
		&saber1BladeActive[3],
		&saber1BladeActive[4],
		&saber1BladeActive[5],
		&saber1BladeActive[6],
		&saber1BladeActive[7],
		&saber1BladeColor[0],
		&saber1BladeColor[1],
		&saber1BladeColor[2],
		&saber1BladeColor[3],
		&saber1BladeColor[4],
		&saber1BladeColor[5],
		&saber1BladeColor[6],
		&saber1BladeColor[7],
		// saber 2 data
		saber1Name,
		&saber2BladeActive[0],
		&saber2BladeActive[1],
		&saber2BladeActive[2],
		&saber2BladeActive[3],
		&saber2BladeActive[4],
		&saber2BladeActive[5],
		&saber2BladeActive[6],
		&saber2BladeActive[7],
		&saber2BladeColor[0],
		&saber2BladeColor[1],
		&saber2BladeColor[2],
		&saber2BladeColor[3],
		&saber2BladeColor[4],
		&saber2BladeColor[5],
		&saber2BladeColor[6],
		&saber2BladeColor[7],
		// general saber data
		&client->ps.saberStylesKnown,
		&client->ps.saberAnimLevel,
		&client->ps.saberLockEnemy,
		&client->ps.saberLockTime
	);

	// Handle malformed or incomplete save data gracefully
	if (numScanned != expectedFields)
	{
		gi.Printf(
			"Player_RestoreFromPrevLevel: sscanf read %d fields, expected %d. Save data may be corrupt.\n",
			numScanned, expectedFields);
		return;
	}

	// Restore saber blade states and colors
	for (int j = 0; j < 8; j++)
	{
		client->ps.saber[0].blade[j].active = (saber1BladeActive[j] != 0) ? qtrue : qfalse;
		client->ps.saber[0].blade[j].color = static_cast<saber_colors_t>(saber1BladeColor[j]);

		client->ps.saber[1].blade[j].active = (saber2BladeActive[j] != 0) ? qtrue : qfalse;
		client->ps.saber[1].blade[j].color = static_cast<saber_colors_t>(saber2BladeColor[j]);
	}

	// Sync entity health with playerstate
	ent->health = client->ps.stats[STAT_HEALTH];

	// the weapons from 32 on (the Z-6) are not in the exe's playersave string: ClientEndFrame keeps them in this cvar
	client->ps.stats[STAT_WEAPONS2] = gi.Cvar_VariableIntegerValue("sje_playersave_weapons2");
	G_Shop_RestoreFromPrevLevel(ent); // the shop (2026-10-31): credits, owned gun looks (sje_playersave_shop)

	// Free any existing saber names that came from the game alloc zone
	if (ent->client->ps.saber[0].name && gi.bIsFromZone(ent->client->ps.saber[0].name, TAG_G_ALLOC))
	{
		gi.Free(ent->client->ps.saber[0].name);
	}
	ent->client->ps.saber[0].name = nullptr;

	if (ent->client->ps.saber[1].name && gi.bIsFromZone(ent->client->ps.saber[1].name, TAG_G_ALLOC))
	{
		gi.Free(ent->client->ps.saber[1].name);
	}
	ent->client->ps.saber[1].name = nullptr;

	// NOTE: if sscanf can get a "(null)" out of strings that had NULL string pointers plugged into the original string
	if (saber0Name[0] != '\0' && Q_stricmp("(null)", saber0Name) != 0)
	{
		ent->client->ps.saber[0].name = G_NewString(saber0Name);
	}

	if (saber1Name[0] != '\0' && Q_stricmp("(null)", saber1Name) != 0)
	{
		// Have a second saber
		ent->client->ps.saber[1].name = G_NewString(saber1Name);
		ent->client->ps.dualSabers = qtrue;
	}
	else
	{
		// Have only 1 saber
		ent->client->ps.dualSabers = qfalse;
	}

	// slight issue with this for the moment in that although it'll correctly restore angles it doesn't take into account
	// the overall map orientation, so (eg) exiting east to enter south will be out by 90 degrees, best keep spawn angles for now
	//
	// VectorClear (ent->client->pers.cmd_angles);
	// SetClientViewAngle( ent, ent->client->ps.viewangles );

	// Restore ammo
	gi.Cvar_VariableStringBuffer("playerammo", s, sizeof(s));
	int         i = 0;
	const char* var = strtok(s, " ");
	while (var != nullptr)
	{
		client->ps.ammo[i++] = atoi(var);
		var = strtok(nullptr, " ");
	}
	if (i != AMMO_MAX)
	{
		gi.Printf(
			"Player_RestoreFromPrevLevel: ammo count mismatch (%d of %d)\n",
			i, AMMO_MAX);
	}

	// Restore inventory
	gi.Cvar_VariableStringBuffer("playerinv", s, sizeof(s));
	i = 0;
	var = strtok(s, " ");
	while (var != nullptr)
	{
		client->ps.inventory[i++] = atoi(var);
		var = strtok(nullptr, " ");
	}
	if (i != INV_MAX)
	{
		gi.Printf(
			"Player_RestoreFromPrevLevel: inventory count mismatch (%d of %d)\n",
			i, INV_MAX);
	}

	// Restore force power levels
	gi.Cvar_VariableStringBuffer("playerfplvl", s, sizeof(s));
	i = 0;
	var = strtok(s, " ");
	while (var != nullptr)
	{
		client->ps.forcePowerLevel[i++] = atoi(var);
		var = strtok(nullptr, " ");
	}
	if (i != NUM_FORCE_POWERS)
	{
		gi.Printf(
			"Player_RestoreFromPrevLevel: force power count mismatch (%d of %d)\n",
			i, NUM_FORCE_POWERS);
	}

	// Clear any lingering grip/drain targets
	client->ps.forceGripentity_num = ENTITYNUM_NONE;
	client->ps.forceDrainentity_num = ENTITYNUM_NONE;
}

static void G_SetSkin(gentity_t* ent)
{
	char skinName[MAX_QPATH] = {};
	//ok, lets register the skin name, and then pass that name to the config strings so the client can get it too.
	if (Q_stricmp("hoth2", level.mapname) == 0 ||
		Q_stricmp("hoth3", level.mapname) == 0)
	{
		Com_sprintf(skinName, sizeof skinName, "models/players/%s/|%s|%s|%s", g_char_model->string,
			g_char_skin_head->string, "torso_g1", "lower_e1");
	}
	else if (Q_stricmp(g_char_skin_head->string, "model_default") == 0 &&
		Q_stricmp(g_char_skin_torso->string, "model_default") == 0 && Q_stricmp(
			g_char_skin_legs->string, "model_default") == 0)
	{
		Com_sprintf(skinName, sizeof skinName, "models/players/%s/model_default.skin", g_char_model->string);
	}
	else
	{
		Com_sprintf(skinName, sizeof skinName, "models/players/%s/|%s|%s|%s", g_char_model->string,
			g_char_skin_head->string, g_char_skin_torso->string, g_char_skin_legs->string);
	}

	// lets see if it's out there
	const int skin = gi.RE_RegisterSkin(skinName);
	if (skin)
	{
		//what if this returns 0 because *one* part of a multi-skin didn't load?
		// put it in the config strings
		// and set the ghoul2 model to use it
		gi.G2API_SetSkin(&ent->ghoul2[ent->playerModel], G_SkinIndex(skinName), skin);
	}

	//color tinting
	if (g_char_color_red->integer
		|| g_char_color_green->integer
		|| g_char_color_blue->integer)
	{
		ent->client->renderInfo.customRGBA[0] = g_char_color_red->integer;
		ent->client->renderInfo.customRGBA[1] = g_char_color_green->integer;
		ent->client->renderInfo.customRGBA[2] = g_char_color_blue->integer;
		ent->client->renderInfo.customRGBA[3] = 255;
	}
}
// Returns qtrue if the entity uses a humanoid-compatible GLA
qboolean g_standard_humanoid(gentity_t* self)
{
	if (self == NULL || self->ghoul2.size() == 0)
	{
		return qfalse;
	}

	if (self->playerModel < 0 || self->playerModel >= self->ghoul2.size())
	{
		return qfalse;
	}

	const char* GLAName = gi.G2API_GetGLAName(&self->ghoul2[self->playerModel]);

	if (GLAName == NULL || GLAName[0] == '\0')
	{
		Com_Printf("g_standard_humanoid: WARNING - NULL or empty GLA name\n");
		return qfalse;
	}

	// ------------------------------------------------------------
	// List of all humanoid-compatible GLA prefixes
	// ------------------------------------------------------------
	static const char* humanoidPrefixes[] =
	{
		"models/players/_humanoid",
		"models/players/JK2anims",
		"models/players/_humanoid_ani",
		"models/players/_humanoid_bdroid",
		"models/players/_humanoid_ben",
		"models/players/_humanoid_cal",
		"models/players/_humanoid_clo",
		"models/players/_humanoid_deka",
		"models/players/_humanoid_df2",
		"models/players/_humanoid_dooku",
		"models/players/_humanoid_galen",
		"models/players/_humanoid_gon",
		"models/players/_humanoid_grievous",
		"models/players/_humanoid_jabba",
		"models/players/_humanoid_jango",
		"models/players/_humanoid_kotor",
		"models/players/_humanoid_luke",
		"models/players/_humanoid_mace",
		"models/players/_humanoid_maul",
		"models/players/_humanoid_md",
		"models/players/_humanoid_melee",
		"models/players/_humanoid_obi",
		"models/players/_humanoid_obi3",
		"models/players/_humanoid_pal",
		"models/players/_humanoid_reb",
		"models/players/_humanoid_ren",
		"models/players/_humanoid_rey",
		"models/players/_humanoid_sbd",
		"models/players/_humanoid_vader",
		"models/players/_humanoid_yoda",

		// Full-path GLAs (non-prefix)
		"models/players/protocol/protocol",
		"models/players/assassin_droid/model",
		"models/players/saber_droid/model",
		"models/players/hazardtrooper/hazardtrooper",
		"models/players/rockettrooper/rockettrooper",
		"models/players/wampa/wampa",
		"models/players/galak_mech/galak_mech",
		"models/players/droideka/droideka",
	};

	// ------------------------------------------------------------
	// Check against all prefixes
	// ------------------------------------------------------------
	for (int i = 0; i < ARRAY_LEN(humanoidPrefixes); i++)
	{
		const char* prefix = humanoidPrefixes[i];
		const int prefixLen = strlen(prefix);

		if (!Q_stricmpn(GLAName, prefix, prefixLen))
		{
			return qtrue;
		}
	}

	return qfalse;
}

// Returns qtrue if the GLA name corresponds to a humanoid-compatible skeleton
qboolean G_StandardHumanoid(const char* GLAName)
{
	if (GLAName == NULL || GLAName[0] == '\0')
	{
		Com_Printf("G_StandardHumanoid: WARNING - NULL or empty GLA name\n");
		return qfalse;
	}

	// ------------------------------------------------------------
	// List of all humanoid-compatible GLA names (exact matches)
	// ------------------------------------------------------------
	static const char* humanoidExact[] =
	{
		"_humanoid",
		"JK2anims",
		"_humanoid_ani",
		"_humanoid_bdroid",
		"_humanoid_ben",
		"_humanoid_cal",
		"_humanoid_clo",
		"_humanoid_deka",
		"_humanoid_df2",
		"_humanoid_dooku",
		"_humanoid_galen",
		"_humanoid_gon",
		"_humanoid_grievous",
		"_humanoid_jabba",
		"_humanoid_jango",
		"_humanoid_kotor",
		"_humanoid_luke",
		"_humanoid_mace",
		"_humanoid_maul",
		"_humanoid_md",
		"_humanoid_melee",
		"_humanoid_obi",
		"_humanoid_obi3",
		"_humanoid_pal",
		"_humanoid_reb",
		"_humanoid_ren",
		"_humanoid_rey",
		"_humanoid_sbd",
		"_humanoid_vader",
		"_humanoid_yoda",

		// Non-humanoid but compatible rigs
		"protocol",        // models/players/protocol/protocol
		"assassin_droid",  // models/players/assassin_droid/model
		"saber_droid",     // models/players/saber_droid/model
		"hazardtrooper",   // models/players/hazardtrooper/hazardtrooper
		"rockettrooper",   // models/players/rockettrooper/rockettrooper
		"wampa",           // models/players/wampa/wampa
		"galak_mech",      // models/players/galak_mech/galak_mech
		"droideka",
	};

	// ------------------------------------------------------------
	// Check exact matches
	// ------------------------------------------------------------
	for (int i = 0; i < ARRAY_LEN(humanoidExact); i++)
	{
		if (!Q_stricmp(GLAName, humanoidExact[i]))
		{
			return qtrue;
		}
	}

	return qfalse;
}

qboolean G_ClassHasBadBones(const int NPC_class)
{
	switch (NPC_class)
	{
	case CLASS_WAMPA:
	case CLASS_ROCKETTROOPER:
	case CLASS_SABER_DROID:
	case CLASS_HAZARD_TROOPER:
	case CLASS_ASSASSIN_DROID:
	case CLASS_RANCOR:
	case CLASS_DROIDEKA:
		return qtrue;
	default:;
	}
	return qfalse;
}

const char* AxesNames[] =
{
	"ORIGIN", //ORIGIN,
	"POSITIVE_X", //POSITIVE_X,
	"POSITIVE_Z", //POSITIVE_Z,
	"POSITIVE_Y", //POSITIVE_Y,
	"NEGATIVE_X", //NEGATIVE_X,
	"NEGATIVE_Z", //NEGATIVE_Z,
	"NEGATIVE_Y" //NEGATIVE_Y
};

Eorientations testAxes[3] = { POSITIVE_X, POSITIVE_Z, POSITIVE_Y };
int axes_0 = POSITIVE_X;
int axes_1 = POSITIVE_Z;
int axes_2 = POSITIVE_Y;

void G_NextTestAxes()
{
	static int which_axes = 0;
	do
	{
		which_axes++;
		if (which_axes > 216)
		{
			which_axes = 0;
			Com_Printf(S_COLOR_RED"WRAPPED\n");
			break;
		}
		int axes_count = 0;
		axes_0 = 0;
		axes_1 = 0;
		axes_2 = 0;
		for (axes_0 = 0; axes_0 < 6 && axes_count < which_axes; axes_0++)
		{
			axes_count++;
			for (axes_1 = 0; axes_1 < 6 && axes_count < which_axes; axes_1++)
			{
				axes_count++;
				for (axes_2 = 0; axes_2 < 6 && axes_count < which_axes; axes_2++)
				{
					axes_count++;
				}
			}
		}
		testAxes[0] = static_cast<Eorientations>(axes_0 % 6 + 1);
		testAxes[1] = static_cast<Eorientations>(axes_1 % 6 + 1);
		testAxes[2] = static_cast<Eorientations>(axes_2 % 6 + 1);
	} while (testAxes[1] == testAxes[0] || testAxes[1] - testAxes[0] == 3 || testAxes[0] - testAxes[1] == 3
		|| testAxes[2] == testAxes[0] || testAxes[2] - testAxes[0] == 3 || testAxes[0] - testAxes[2] == 3
		|| testAxes[2] == testAxes[1] || testAxes[2] - testAxes[1] == 3 || testAxes[1] - testAxes[2] == 3);

	Com_Printf("Up: %s\nRight: %s\nForward: %s\n", AxesNames[testAxes[0]], AxesNames[testAxes[1]],
		AxesNames[testAxes[2]]);
	if (testAxes[0] == POSITIVE_X
		&& testAxes[1] == POSITIVE_Z
		&& testAxes[2] == POSITIVE_Y)
	{
		Com_Printf(S_COLOR_RED"WRAPPED\n");
	}
}

void G_BoneOrientationsForClass(const int NPC_class, const char* boneName, Eorientations* oUp, Eorientations* oRt,
	Eorientations* oFwd)
{
	//defaults
	*oUp = POSITIVE_X;
	*oRt = NEGATIVE_Y;
	*oFwd = NEGATIVE_Z;
	//switch off class
	switch (NPC_class)
	{
	case CLASS_RANCOR:
		*oUp = NEGATIVE_X;
		*oRt = POSITIVE_Y;
		*oFwd = POSITIVE_Z;
		//*oUp = testAxes[0];
		//*oRt = testAxes[1];
		//*oFwd = testAxes[2];
		break;
	case CLASS_ROCKETTROOPER:
	case CLASS_HAZARD_TROOPER:
		//Root is:
		//*oUp = POSITIVE_Z;
		//*oRt = NEGATIVE_X;
		//*oFwd = NEGATIVE_Y;
		if (Q_stricmp("pelvis", boneName) == 0)
		{
			//child of root
			//in ModView:
			//*oUp = NEGATIVE_X;
			//*oRt = NEGATIVE_Z;
			//*oFwd = NEGATIVE_Y;
			//actual, when differences with root are accounted for:
			*oUp = POSITIVE_Z;
			*oRt = NEGATIVE_X;
			*oFwd = NEGATIVE_Y;
		}
		else
		{
			//all the rest are the same, children of root (not pelvis)
			//in ModView:
			//*oUp = POSITIVE_X;
			//*oRt = POSITIVE_Y;
			//*oFwd = POSITIVE_Z;
			//actual, when differences with root are accounted for:
			//*oUp = POSITIVE_Z;
			//*oRt = NEGATIVE_Y;
			//*oFwd = NEGATIVE_X;
			*oUp = NEGATIVE_X;
			*oRt = POSITIVE_Y;
			*oFwd = POSITIVE_Z;
		}
		break;
	case CLASS_SABER_DROID:
		if (Q_stricmp("pelvis", boneName) == 0
			|| Q_stricmp("thoracic", boneName) == 0)
		{
			*oUp = NEGATIVE_X;
			*oRt = NEGATIVE_Z;
			*oFwd = NEGATIVE_Y;
		}
		else
		{
			*oUp = NEGATIVE_X; //POSITIVE_X;
			*oRt = POSITIVE_Y;
			*oFwd = POSITIVE_Z;
		}
		break;
	case CLASS_WAMPA:
		if (Q_stricmp("pelvis", boneName) == 0)
		{
			*oUp = NEGATIVE_X;
			*oRt = POSITIVE_Y;
			*oFwd = NEGATIVE_Z;
		}
		else
		{
			//*oUp = POSITIVE_X;
			//*oRt = POSITIVE_Y;
			//*oFwd = POSITIVE_Z;
			//kinda worked
			*oUp = NEGATIVE_X;
			*oRt = POSITIVE_Y;
			*oFwd = POSITIVE_Z;
		}
		break;
	case CLASS_ASSASSIN_DROID:
		if (Q_stricmp("pelvis", boneName) == 0
			|| Q_stricmp("lower_lumbar", boneName) == 0
			|| Q_stricmp("upper_lumbar", boneName) == 0)
		{
			//only these 3 bones on them are wrong
			//*oUp = POSITIVE_X;
			//*oRt = POSITIVE_Y;
			//*oFwd = POSITIVE_Z;
			*oUp = NEGATIVE_X;
			*oRt = POSITIVE_Y;
			*oFwd = POSITIVE_Z;
		}
		break;
	case CLASS_DROIDEKA:
		if (Q_stricmp("pelvis", boneName) == 0
			|| Q_stricmp("lower_lumbar", boneName) == 0
			|| Q_stricmp("upper_lumbar", boneName) == 0)
		{
			//only these 3 bones on them are wrong
			//*oUp = POSITIVE_X;
			//*oRt = POSITIVE_Y;
			//*oFwd = POSITIVE_Z;
			*oUp = NEGATIVE_X;
			*oRt = POSITIVE_Y;
			*oFwd = POSITIVE_Z;
		}
		break;
	default:;
	}
}

extern void G_LoadAnimFileSet(gentity_t* ent, const char* pModelName);

qboolean G_SetG2PlayerModelInfo(gentity_t* ent, const char* modelName, const char* surf_off, const char* surf_on)
{
	if (ent->playerModel != -1)
	{
		// we found the model ok
		constexpr vec3_t angles = { 0, 0, 0 };
		const char* token = nullptr;
		const char* p = nullptr;

		//Now turn on/off any surfaces
		if (surf_off && surf_off[0])
		{
			p = surf_off;
			COM_BeginParseSession();
			while (true)
			{
				token = COM_ParseExt(&p, qtrue);
				if (!token[0])
				{
					//reached end of list
					break;
				}
				//turn off this surf
				gi.G2API_SetSurfaceOnOff(&ent->ghoul2[ent->playerModel], token, 0x00000002/*G2SURFACEFLAG_OFF*/);
			}
			COM_EndParseSession();
		}
		if (surf_on && surf_on[0])
		{
			p = surf_on;
			COM_BeginParseSession();
			while (true)
			{
				token = COM_ParseExt(&p, qtrue);
				if (!token[0])
				{
					//reached end of list
					break;
				}
				//turn on this surf
				gi.G2API_SetSurfaceOnOff(&ent->ghoul2[ent->playerModel], token, 0);
			}
			COM_EndParseSession();
		}
		if (ent->client->NPC_class == CLASS_IMPERIAL && ent->message)
		{
			//carrying a key, turn on the key sleeve surface (assuming we have one)
			gi.G2API_SetSurfaceOnOff(&ent->ghoul2[ent->playerModel], "l_arm_key", 0);
		}

		G_LoadAnimFileSet(ent, modelName);

		ent->headBolt = ent->cervicalBolt = ent->torsoBolt = ent->gutBolt = ent->chestBolt =
			ent->crotchBolt = ent->elbowLBolt = ent->elbowRBolt = ent->handLBolt =
			ent->handRBolt = ent->kneeLBolt = ent->kneeRBolt = ent->footLBolt =
			ent->footRBolt = -1;
		// now turn on the bolt in the hand - this one would be best always turned on.
		if (g_standard_humanoid(ent))
		{
			//only _humanoid skeleton is expected to have these
			ent->headBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*head_eyes");
			ent->cervicalBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "cervical");
			if (!Q_stricmp("protocol", modelName))
			{
				//*sigh*, no thoracic bone
				ent->gutBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "upper_lumbar");
				ent->chestBolt = ent->gutBolt;
			}
			else
			{
				ent->chestBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "thoracic");
				ent->gutBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "upper_lumbar");
			}
			ent->torsoBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "lower_lumbar");
			ent->crotchBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "pelvis");
			ent->elbowLBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*l_arm_elbow");
			ent->elbowRBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*r_arm_elbow");
			ent->handLBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*l_hand");
			ent->handRBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*r_hand");
			ent->kneeLBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*hips_l_knee");
			ent->kneeRBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*hips_r_knee");
			ent->footLBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*l_leg_foot");
			ent->footRBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*r_leg_foot");
			if (ent->client->NPC_class == CLASS_BOBAFETT
				|| ent->client->NPC_class == CLASS_MANDO
				|| ent->client->NPC_class == CLASS_ROCKETTROOPER)
			{
				//get jet bolts
				ent->genericBolt1 = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*jet1");
				ent->genericBolt2 = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*jet2");
			}
			if (ent->client->NPC_class == CLASS_BOBAFETT || ent->client->NPC_class == CLASS_MANDO)
			{
				//get the flamethrower bolt
				ent->genericBolt3 = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*flamethrower");
			}
		}
		else
		{
			if (ent->client->NPC_class == CLASS_VEHICLE)
			{
				//do vehicles tags
				// Setup the driver tag (where the driver is mounted to).
				ent->crotchBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*driver");

				// Setup the droid unit (or other misc tag we're using this for).
				ent->m_pVehicle->m_iDroidUnitTag = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*droidunit");

				char str_temp[128] = {};

				// Setup the Exhausts.
				for (int i = 0; i < MAX_VEHICLE_EXHAUSTS; i++)
				{
					Com_sprintf(str_temp, 128, "*exhaust%d", i + 1);
					ent->m_pVehicle->m_iExhaustTag[i] = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], str_temp);
				}

				// Setup the Muzzles.
				for (int i = 0; i < MAX_VEHICLE_MUZZLES; i++)
				{
					Com_sprintf(str_temp, 128, "*muzzle%d", i + 1);
					ent->m_pVehicle->m_iMuzzleTag[i] = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], str_temp);
					if (ent->m_pVehicle->m_iMuzzleTag[i] == -1)
					{
						//ergh, try *flash?
						Com_sprintf(str_temp, 128, "*flash%d", i + 1);
						ent->m_pVehicle->m_iMuzzleTag[i] = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], str_temp);
					}
				}

				// Setup the Turret gunner views (as MP). Was never set in SP: 0 is a real bolt, -1 means none.
				for (int i = 0; i < MAX_VEHICLE_TURRETS; i++)
				{
					const char* view_tag = ent->m_pVehicle->m_pVehicleInfo->turret[i].gunnerViewTag;
					ent->m_pVehicle->m_iGunnerViewTag[i] = view_tag && view_tag[0]
						? gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], view_tag)
						: -1;
				}
			}
			else if (ent->client->NPC_class == CLASS_HOWLER)
			{
				ent->genericBolt1 = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "Tongue01"); // tongue base
				ent->genericBolt2 = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "Tongue08"); // tongue tip
			}
			else if (!Q_stricmp("gonk", modelName) || !Q_stricmp("seeker", modelName) || !Q_stricmp("remote", modelName)
				|| !Q_stricmpn("r2d2", modelName, 4) || !Q_stricmpn("r5d2", modelName, 4))
			{
				//TEMP HACK: not a non-humanoid droid
				ent->headBolt = -1;
			}
			else if (!Q_stricmp("interrogator", modelName))
			{
				ent->headBolt = -1;
			}
			else if (!Q_stricmpn("probe", modelName, 5))
			{
				ent->headBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "cranium"); // head pivot point
				ent->genericBolt1 = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*flash"); // Gun 1
			}
			else if (!Q_stricmp("sentry", modelName))
			{
				ent->headBolt = -1;
				ent->genericBolt1 = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*flash1"); // Gun 1
				ent->genericBolt2 = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*flash2"); // Gun 2
				ent->genericBolt3 = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*flash03"); // Gun 3
			}
			else if (!Q_stricmp("mark1", modelName))
			{
				ent->headBolt = -1;
				ent->handRBolt = ent->genericBolt1 = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*flash1");
				// Blaster Gun 1
				ent->genericBolt2 = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*flash2"); // Blaster Gun 2
				ent->genericBolt3 = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*flash3"); // Blaster Gun 3
				ent->genericBolt4 = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*flash4"); // Blaster Gun 4
				ent->genericBolt5 = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*flash5"); // Missile Gun 1
			}
			else if (!Q_stricmp("mark2", modelName))
			{
				ent->headBolt = -1;
				ent->handRBolt = ent->genericBolt1 = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*flash");
				// Blaster Gun 1
			}
			else if (!Q_stricmp("atst", modelName)) //&& (ent->client->playerTeam != TEAM_PLAYER))
			{
				ent->headBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*head");

				ent->handLBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*flash1"); // Front guns
				ent->handRBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*flash2");

				ent->genericBolt1 = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*flash3"); // Left side gun
				ent->genericBolt2 = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*flash4");
				// Right side missle launcher

				ent->footLBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*l_foot");
				ent->footRBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*r_foot");
			}
			else if (!Q_stricmp("minemonster", modelName))
			{
				ent->handRBolt = ent->headBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*head_f1");
			}
			else if (!Q_stricmp("galak_mech", modelName))
			{
				ent->genericBolt1 = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*antenna_effect");
				ent->headBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*head_eyes");
				ent->torsoBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "torso");
				ent->crotchBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "hips");
				ent->handRBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*flasha");
				ent->genericBolt3 = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*flashb");
				ent->handLBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*flashc");
			}
			else if (!Q_stricmp("rancor", modelName)
				|| !Q_stricmp("mutant_rancor", modelName))
			{
				ent->handLBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*l_hand");
				ent->handRBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*r_hand");
				ent->headBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*head_eyes");
				ent->gutBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*head_mouth");
			}
			else if (!Q_stricmp("sand_creature", modelName))
			{
				ent->gutBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*mouth");
				ent->crotchBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*ground");
			}
			else if (!Q_stricmp("wampa", modelName))
			{
				ent->headBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*head_eyes");
				ent->cervicalBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "neck_bone");
				ent->chestBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "upper_spine");
				ent->gutBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "mid_spine");
				ent->torsoBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "lower_spine");
				ent->crotchBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "rear_bone");
				ent->elbowLBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*l_arm_elbow");
				ent->elbowRBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*r_arm_elbow");
				ent->handLBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*l_hand");
				ent->handRBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*r_hand");
				ent->kneeLBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*hips_l_knee");
				ent->kneeRBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*hips_r_knee");
				ent->footLBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*l_leg_foot");
				ent->footRBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*r_leg_foot");
			}
			else
			{
				//TEMP HACK: not a non-humanoid droid
				ent->handRBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*weapon"); //should be r_hand
				if (Q_stricmp("atst", modelName))
				{
					//not an ATST
					ent->headBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*headg");
					ent->cervicalBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "cervical");
					ent->torsoBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "lower_lumbar");
					ent->gutBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "upper_lumbar");
					ent->chestBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "thoracic");
					ent->crotchBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "pelvis");
					ent->elbowLBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*bicep_lg");
					ent->elbowRBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*bicep_rg");
					ent->handLBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*hand_l");
					ent->kneeLBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*thigh_lg");
					ent->kneeRBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*thigh_rg");
					ent->footLBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*foot_lg");
					ent->footRBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "*foot_rg");
				}
			}
		}

		ent->faceBone = BONE_INDEX_INVALID;
		ent->craniumBone = BONE_INDEX_INVALID;
		ent->cervicalBone = BONE_INDEX_INVALID;
		ent->thoracicBone = BONE_INDEX_INVALID;
		ent->upperLumbarBone = BONE_INDEX_INVALID;
		ent->lowerLumbarBone = BONE_INDEX_INVALID;
		ent->motionBone = BONE_INDEX_INVALID;
		ent->hipsBone = BONE_INDEX_INVALID;
		ent->rootBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "model_root", qtrue);
#ifndef FINAL_BUILD
		if (g_developer->integer && ent->rootBone == -1)
		{
			Com_Error(ERR_DROP, "ERROR: model %s has no model_root bone (and hence cannot animate)!!!\n", modelName);
		}
#endif
		ent->footLBone = BONE_INDEX_INVALID;
		ent->footRBone = BONE_INDEX_INVALID;
		ent->humerusRBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "rhumerus", qtrue);

		// now add overrides on specific joints so the client can set angle overrides on the legs, torso and head
		if (ent->client->NPC_class == CLASS_VEHICLE)
		{
			//do vehicles tags
			//vehicleInfo_t *vehicle = ent->m_pVehicle->m_pVehicleInfo;
		}
		else if (ent->client->NPC_class == CLASS_HOWLER)
		{
		}
		else if (!Q_stricmp("gonk", modelName) || !Q_stricmp("seeker", modelName) || !Q_stricmp("remote", modelName))
		{
			//
		}
		else if (!Q_stricmp("sentry", modelName))
		{
		}
		else if (!Q_stricmpn("probe", modelName, 5))
		{
			ent->craniumBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "cranium", qtrue);
			if (ent->craniumBone >= 0)
			{
				gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->craniumBone, angles,
					BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, nullptr, 0, 0);
			}
			ent->thoracicBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "pelvis", qtrue);
			if (ent->thoracicBone >= 0)
			{
				gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->thoracicBone, angles,
					BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, nullptr, 0, 0);
			}
		}
		else if (!Q_stricmp("interrogator", modelName))
		{
			ent->genericBone1 = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "left_arm", qtrue);
			if (ent->genericBone1 >= 0)
			{
				gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->genericBone1, angles,
					BONE_ANGLES_POSTMULT, NEGATIVE_Y, NEGATIVE_X, NEGATIVE_Z, nullptr, 0, 0);
			}
			ent->genericBone2 = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "right_arm", qtrue);
			if (ent->genericBone2 >= 0)
			{
				gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->genericBone2, angles,
					BONE_ANGLES_POSTMULT, NEGATIVE_Y, NEGATIVE_X, NEGATIVE_Z, nullptr, 0, 0);
			}
			ent->genericBone3 = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "claw", qtrue);
			if (ent->genericBone3 >= 0)
			{
				gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->genericBone3, angles,
					BONE_ANGLES_POSTMULT, NEGATIVE_Y, NEGATIVE_X, NEGATIVE_Z, nullptr, 0, 0);
			}
		}
		else if (!Q_stricmpn("r2d2", modelName, 4))
		{
			ent->craniumBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "cranium", qtrue);
			if (ent->craniumBone >= 0)
			{
				gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->craniumBone, angles,
					BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, nullptr, 0, 0);
			}
			ent->thoracicBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "body", qtrue);
			if (ent->thoracicBone >= 0)
			{
				gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->thoracicBone, angles,
					BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, nullptr, 0, 0);
			}
			ent->genericBone1 = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "f_eye", qtrue);
			if (ent->genericBone1 >= 0)
			{
				gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->genericBone1, angles,
					BONE_ANGLES_POSTMULT, NEGATIVE_Y, NEGATIVE_X, NEGATIVE_Z, nullptr, 0, 0);
			}
		}
		else if (!Q_stricmpn("r5d2", modelName, 4))
		{
			ent->craniumBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "cranium", qtrue);
			if (ent->craniumBone >= 0)
			{
				gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->craniumBone, angles,
					BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, nullptr, 0, 0);
			}
			ent->thoracicBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "body", qtrue);
			if (ent->thoracicBone >= 0)
			{
				gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->thoracicBone, angles,
					BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, nullptr, 0, 0);
			}
		}
		else if (!Q_stricmp("atst", modelName))
		{
			ent->craniumBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "cranium", qtrue);
			if (ent->craniumBone >= 0)
			{
				gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->craniumBone, angles,
					BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, nullptr, 0, 0);
			}
			ent->thoracicBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "thoracic", qtrue);
			if (ent->thoracicBone >= 0)
			{
				gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->thoracicBone, angles,
					BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, nullptr, 0, 0);
			}
			ent->footLBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "l_tarsal", qtrue);
			if (ent->footLBone >= 0)
			{
				gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->footLBone, angles,
					BONE_ANGLES_POSTMULT, POSITIVE_Z, NEGATIVE_Y, NEGATIVE_X, nullptr, 0, 0);
			}
			ent->footRBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "r_tarsal", qtrue);
			if (ent->footRBone >= 0)
			{
				gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->footRBone, angles,
					BONE_ANGLES_POSTMULT, POSITIVE_Z, NEGATIVE_Y, NEGATIVE_X, nullptr, 0, 0);
			}
		}
		else if (!Q_stricmp("mark1", modelName))
		{
			ent->craniumBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "cranium", qtrue);
			if (ent->craniumBone >= 0)
			{
				gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->craniumBone, angles,
					BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, nullptr, 0, 0);
			}
			ent->upperLumbarBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "cranium", qtrue);
			if (ent->upperLumbarBone >= 0)
			{
				gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->upperLumbarBone, angles,
					BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, nullptr, 0, 0);
			}
		}
		else if (!Q_stricmp("mark2", modelName))
		{
			ent->craniumBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "cranium", qtrue);
			if (ent->craniumBone >= 0)
			{
				gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->craniumBone, angles,
					BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, nullptr, 0, 0);
			}
			ent->thoracicBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "thoracic", qtrue);
			if (ent->thoracicBone >= 0)
			{
				gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->thoracicBone, angles,
					BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, nullptr, 0, 0);
			}
		}
		else if (!Q_stricmp("minemonster", modelName))
		{
			ent->thoracicBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "thoracic1", qtrue);
			if (ent->thoracicBone >= 0)
			{
				gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->thoracicBone, angles,
					BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, nullptr, 0, 0);
			}
			ent->craniumBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "cranium", qtrue);
			if (ent->craniumBone >= 0)
			{
				gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->craniumBone, angles,
					BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, nullptr, 0, 0);
			}
		}
		else if (ent->client->NPC_class == CLASS_RANCOR)
			/*!Q_stricmp( "rancor", modelName )	|| !Q_stricmp( "mutant_rancor", modelName ) )*/
		{
			Eorientations oUp = ORIGIN, oRt = ORIGIN, oFwd = ORIGIN;
			//regular bones we need
			ent->lowerLumbarBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "lower_spine", qtrue);
			if (ent->lowerLumbarBone >= 0)
			{
				G_BoneOrientationsForClass(ent->client->NPC_class, "lower_lumbar", &oUp, &oRt, &oFwd);
				gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->lowerLumbarBone, angles,
					BONE_ANGLES_POSTMULT, oUp, oRt, oFwd, nullptr, 0, 0);
			}
			ent->upperLumbarBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "mid_spine", qtrue);
			if (ent->upperLumbarBone >= 0)
			{
				G_BoneOrientationsForClass(ent->client->NPC_class, "upper_lumbar", &oUp, &oRt, &oFwd);
				gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->upperLumbarBone, angles,
					BONE_ANGLES_POSTMULT, oUp, oRt, oFwd, nullptr, 0, 0);
			}
			ent->thoracicBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "upper_spine", qtrue);
			if (ent->thoracicBone >= 0)
			{
				G_BoneOrientationsForClass(ent->client->NPC_class, "thoracic", &oUp, &oRt, &oFwd);
				gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->thoracicBone, angles,
					BONE_ANGLES_POSTMULT, oUp, oRt, oFwd, nullptr, 0, 0);
			}
		}
		else if (!Q_stricmp("sand_creature", modelName))
		{
		}
		else if (!Q_stricmp("wampa", modelName))
		{
			//Eorientations oUp, oRt, oFwd;
			//bone needed for turning anims
			/*
			//SIGH... fucks him up BAD
			ent->hipsBone = gi.G2API_GetBoneIndex( &ent->ghoul2[ent->playerModel], "pelvis", qtrue );
			if (ent->hipsBone>=0)
			{
				G_BoneOrientationsForClass( ent->client->NPC_class, "pelvis", &oUp, &oRt, &oFwd );
				gi.G2API_SetBoneAnglesIndex( &ent->ghoul2[ent->playerModel], ent->hipsBone, angles, BONE_ANGLES_POSTMULT, oUp, oRt, oFwd, NULL );
			}
			*/
			/*
			//SIGH... no anim split
			ent->lowerLumbarBone = gi.G2API_GetBoneIndex( &ent->ghoul2[ent->playerModel], "lower_lumbar", qtrue );
			if (ent->lowerLumbarBone>=0)
			{
				G_BoneOrientationsForClass( ent->client->NPC_class, "lower_lumbar", &oUp, &oRt, &oFwd );
				gi.G2API_SetBoneAnglesIndex( &ent->ghoul2[ent->playerModel], ent->lowerLumbarBone, angles, BONE_ANGLES_POSTMULT, oUp, oRt, oFwd, NULL );
			}
			*/
			/*
			//SIGH... spine wiggles fuck all this shit
			ent->upperLumbarBone = gi.G2API_GetBoneIndex( &ent->ghoul2[ent->playerModel], "upper_lumbar", qtrue );
			if (ent->upperLumbarBone>=0)
			{
				G_BoneOrientationsForClass( ent->client->NPC_class, "upper_lumbar", &oUp, &oRt, &oFwd );
				gi.G2API_SetBoneAnglesIndex( &ent->ghoul2[ent->playerModel], ent->upperLumbarBone, angles, BONE_ANGLES_POSTMULT, oUp, oRt, oFwd, NULL );
			}
			ent->thoracicBone = gi.G2API_GetBoneIndex( &ent->ghoul2[ent->playerModel], "thoracic", qtrue );
			if (ent->thoracicBone>=0)
			{
				G_BoneOrientationsForClass( ent->client->NPC_class, "thoracic", &oUp, &oRt, &oFwd );
				gi.G2API_SetBoneAnglesIndex( &ent->ghoul2[ent->playerModel], ent->thoracicBone, angles, BONE_ANGLES_POSTMULT, oUp, oRt, oFwd, NULL );
			}
			ent->cervicalBone = gi.G2API_GetBoneIndex( &ent->ghoul2[ent->playerModel], "cervical", qtrue );
			if (ent->cervicalBone>=0)
			{
				G_BoneOrientationsForClass( ent->client->NPC_class, "cervical", &oUp, &oRt, &oFwd );
				gi.G2API_SetBoneAnglesIndex( &ent->ghoul2[ent->playerModel], ent->cervicalBone, angles, BONE_ANGLES_POSTMULT, oUp, oRt, oFwd, NULL );
			}
			ent->craniumBone = gi.G2API_GetBoneIndex( &ent->ghoul2[ent->playerModel], "cranium", qtrue );
			if (ent->craniumBone>=0)
			{
				G_BoneOrientationsForClass( ent->client->NPC_class, "cranium", &oUp, &oRt, &oFwd );
				gi.G2API_SetBoneAnglesIndex( &ent->ghoul2[ent->playerModel], ent->craniumBone, angles, BONE_ANGLES_POSTMULT, oUp, oRt, oFwd, NULL );
			}
			*/
		}
		else if (!Q_stricmp("rockettrooper", modelName)
			|| !Q_stricmp("hazardtrooper", modelName)
			|| !Q_stricmp("saber_droid", modelName)
			|| !Q_stricmp("assassin_droid", modelName))
		{
			Eorientations oUp = ORIGIN, oRt = ORIGIN, oFwd = ORIGIN;
			if (Q_stricmp("saber_droid", modelName))
			{
				//saber droid doesn't use these lower bones
				//regular bones we need
				ent->upperLumbarBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "upper_lumbar", qtrue);
				if (ent->upperLumbarBone >= 0)
				{
					G_BoneOrientationsForClass(ent->client->NPC_class, "upper_lumbar", &oUp, &oRt, &oFwd);
					gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->upperLumbarBone, angles,
						BONE_ANGLES_POSTMULT, oUp, oRt, oFwd, nullptr, 0, 0);
				}
				ent->lowerLumbarBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "lower_lumbar", qtrue);
				if (ent->lowerLumbarBone >= 0)
				{
					G_BoneOrientationsForClass(ent->client->NPC_class, "lower_lumbar", &oUp, &oRt, &oFwd);
					gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->lowerLumbarBone, angles,
						BONE_ANGLES_POSTMULT, oUp, oRt, oFwd, nullptr, 0, 0);
				}
			}
			if (Q_stricmp("hazardtrooper", modelName))
			{
				//hazard trooper doesn't have these upper bones
				if (Q_stricmp("saber_droid", modelName))
				{
					//saber droid doesn't use thoracic bone
					ent->thoracicBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "thoracic", qtrue);
					if (ent->thoracicBone >= 0)
					{
						G_BoneOrientationsForClass(ent->client->NPC_class, "thoracic", &oUp, &oRt, &oFwd);
						gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->thoracicBone, angles,
							BONE_ANGLES_POSTMULT, oUp, oRt, oFwd, nullptr, 0, 0);
					}
				}
				ent->cervicalBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "cervical", qtrue);
				if (ent->cervicalBone >= 0)
				{
					G_BoneOrientationsForClass(ent->client->NPC_class, "cervical", &oUp, &oRt, &oFwd);
					gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->cervicalBone, angles,
						BONE_ANGLES_POSTMULT, oUp, oRt, oFwd, nullptr, 0, 0);
				}
				ent->craniumBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "cranium", qtrue);
				if (ent->craniumBone >= 0)
				{
					G_BoneOrientationsForClass(ent->client->NPC_class, "cranium", &oUp, &oRt, &oFwd);
					gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->craniumBone, angles,
						BONE_ANGLES_POSTMULT, oUp, oRt, oFwd, nullptr, 0, 0);
				}
			}
		}
		else
		{
			//special case motion bone - to match up split anims
			ent->motionBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "Motion", qtrue);
			if (ent->motionBone >= 0)
			{
				gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->motionBone, angles,
					BONE_ANGLES_POSTMULT, POSITIVE_Z, NEGATIVE_X, NEGATIVE_Y, nullptr, 0, 0);
			}
			ent->motionBolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], "Motion");
			//bone needed for turning anims
			ent->hipsBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "pelvis", qtrue);
			if (ent->hipsBone >= 0)
			{
				gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->hipsBone, angles, BONE_ANGLES_POSTMULT,
					POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, nullptr, 0, 0);
			}
			//regular bones we need
			ent->upperLumbarBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "upper_lumbar", qtrue);
			if (ent->upperLumbarBone >= 0)
			{
				gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->upperLumbarBone, angles,
					BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, nullptr, 0, 0);
			}
			ent->lowerLumbarBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "lower_lumbar", qtrue);
			if (ent->lowerLumbarBone >= 0)
			{
				gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->lowerLumbarBone, angles,
					BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, nullptr, 0, 0);
			}

			ent->faceBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "face", qtrue);
			if (ent->faceBone >= 0)
			{
				gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->faceBone, angles, BONE_ANGLES_POSTMULT,
					POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, nullptr, 0, 0);
			}
			ent->craniumBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "cranium", qtrue);
			if (ent->craniumBone >= 0)
			{
				gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->craniumBone, angles,
					BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, nullptr, 0, 0);
			}
			ent->cervicalBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "cervical", qtrue);
			if (ent->cervicalBone >= 0)
			{
				gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->cervicalBone, angles,
					BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, nullptr, 0, 0);
			}
			ent->thoracicBone = gi.G2API_GetBoneIndex(&ent->ghoul2[ent->playerModel], "thoracic", qtrue);
			if (ent->thoracicBone >= 0)
			{
				gi.G2API_SetBoneAnglesIndex(&ent->ghoul2[ent->playerModel], ent->thoracicBone, angles,
					BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, nullptr, 0, 0);
			}
		}
		ent->client->clientInfo.infoValid = qtrue;
	}

	if (ent->client->NPC_class == CLASS_SAND_CREATURE)
	{
		ent->s.radius = 256;
	}
	else if (ent->client->NPC_class == CLASS_RANCOR)
	{
		if (ent->spawnflags & 1)
		{
			//mutant
			ent->s.radius = 300;
		}
		else
		{
			ent->s.radius = 150;
		}
	}
	else if (ent->s.radius <= 0) //radius cannot be negative or zero
	{
		float max = ent->mins[0]; //NOTE: mins is always negative
		if (max > ent->mins[1])
		{
			max = ent->mins[1];
		}

		if (max > ent->mins[2])
		{
			max = ent->mins[2];
		}

		max = fabs(max); //convert to positive to compare with maxs
		if (max < ent->maxs[0])
		{
			max = ent->maxs[0];
		}

		if (max < ent->maxs[1])
		{
			max = ent->maxs[1];
		}

		if (max < ent->maxs[2])
		{
			max = ent->maxs[2];
		}

		ent->s.radius = static_cast<int>(max);

		if (!ent->s.radius) // Still no radius?
		{
			ent->s.radius = 60;
		}
	}

	// set the weaponmodel to -1 so we don't try to remove it in Pmove before we have it built
	ent->weaponModel[0] = -1;

	if (ent->playerModel == -1)
	{
		return qfalse;
	}
	return qtrue;
}

void g_set_g2_player_model(gentity_t* ent, const char* modelName, const char* customSkin, const char* surf_off,
	const char* surf_on)
{
	char skinName[MAX_QPATH] = {};

	//ok, lets register the skin name, and then pass that name to the config strings so the client can get it too.
	if (!customSkin)
	{
		//use the default
		Com_sprintf(skinName, sizeof skinName, "models/players/%s/model_default.skin", modelName);
	}
	else
	{
		if (strchr(customSkin, '|'))
		{
			//three part skin
			Com_sprintf(skinName, sizeof skinName, "models/players/%s/|%s", modelName, customSkin);

			if (ent == player)
			{
				char name[MAX_QPATH] = {};
				strcpy(name, customSkin);
				char* p = strchr(name, '|');
				*p = 0;
				p++;

				gi.cvar_set("g_char_skin_head", name);

				//advance to second
				char* p2 = strchr(p, '|');
				if (!p2)
				{
					return;
				}
				*p2 = 0;
				p2++;
				gi.cvar_set("g_char_skin_torso", p);
				gi.cvar_set("g_char_skin_legs", p2);
			}
		}
		else
		{
			Com_sprintf(skinName, sizeof skinName, "models/players/%s/model_%s.skin", modelName, customSkin);

			if (ent == player)
			{
				gi.cvar_set("g_char_skin_head", va("model_%s", customSkin));
				gi.cvar_set("g_char_skin_torso", va("model_%s", customSkin));
				gi.cvar_set("g_char_skin_legs", va("model_%s", customSkin));
			}
		}
	}
	int skin = gi.RE_RegisterSkin(skinName);
	//now generate the ghoul2 model this client should be.
	if (ent->client->NPC_class == CLASS_VEHICLE)
	{
		//vehicles actually grab their model from the appropriate vehicle data entry
		// This will register the model and other assets.
		Vehicle_t* p_veh = ent->m_pVehicle;
		p_veh->m_pVehicleInfo->RegisterAssets(p_veh);
		ent->playerModel = gi.G2API_InitGhoul2Model(ent->ghoul2, va("models/players/%s/model.glm", modelName),
			p_veh->m_pVehicleInfo->modelIndex, G_SkinIndex(skinName),
			NULL_HANDLE, 0, 0);
	}
	else
	{
		//NOTE: attempting to load a special SP glm for models with their own animations
		ent->playerModel = gi.G2API_InitGhoul2Model(ent->ghoul2, va("models/players/%s/model_sp.glm", modelName),
			G_ModelIndex(va("models/players/%s/model_sp.glm", modelName)),
			G_SkinIndex(skinName), NULL_HANDLE, 0, 0);

		if (ent->playerModel == -1)
		{
			//NOTE: it still loads the default skin's tga's because they're referenced in the .glm.
			ent->playerModel = gi.G2API_InitGhoul2Model(ent->ghoul2, va("models/players/%s/model.glm", modelName),
				G_ModelIndex(va("models/players/%s/model.glm", modelName)),
				G_SkinIndex(skinName), NULL_HANDLE, 0, 0);
		}
	}
	if (ent->playerModel == -1)
	{
		//try the stormtrooper as a default
		gi.Printf(S_COLOR_RED"g_set_g2_player_model: cannot load model %s\n", modelName);
		modelName = "stormtrooper";
		Com_sprintf(skinName, sizeof skinName, "models/players/%s/model_default.skin", modelName);
		skin = gi.RE_RegisterSkin(skinName);
		ent->playerModel = gi.G2API_InitGhoul2Model(ent->ghoul2, va("models/players/%s/model.glm", modelName),
			G_ModelIndex(va("models/players/%s/model.glm", modelName)),
			NULL_HANDLE, NULL_HANDLE, 0, 0);
	}
	if (ent->playerModel == -1)
	{
		//very bad thing here!
		Com_Error(ERR_DROP, "Cannot fall back to default model %s!", modelName);
	}

	gi.G2API_SetSkin(&ent->ghoul2[ent->playerModel], G_SkinIndex(skinName), skin);
	//this is going to set the surfs on/off matching the skin file

	// did we find a ghoul2 model? if so, load the animation.cfg file
	if (!G_SetG2PlayerModelInfo(ent, modelName, surf_off, surf_on))
	{
		//couldn't set g2 info, fall back to a mouse md3
		NPC_ParseParms("mouse", ent);
		Com_Printf(S_COLOR_RED"couldn't load playerModel %s!\n", va("models/players/%s/model.glm", modelName));
	}
}

/*
Ghoul2 Insert End
*/

void G_RemovePlayerModel(gentity_t* ent)
{
	if (ent->playerModel >= 0 && ent->ghoul2.size())
	{
		gi.G2API_RemoveGhoul2Model(ent->ghoul2, ent->playerModel);
		ent->playerModel = -1;
	}
}

void G_RemoveWeaponModels(gentity_t* ent)
{
	if (ent->ghoul2.size())
	{
		if (ent->weaponModel[0] > 0)
		{
			gi.G2API_RemoveGhoul2Model(ent->ghoul2, ent->weaponModel[0]);
			ent->weaponModel[0] = -1;
		}
		if (ent->weaponModel[1] > 0)
		{
			gi.G2API_RemoveGhoul2Model(ent->ghoul2, ent->weaponModel[1]);
			ent->weaponModel[1] = -1;
		}
	}
}

void G_RemoveHolsterModels(gentity_t* ent)
{
	if (ent->ghoul2.size())
	{
		if (ent->holsterModel[0] > 0)
		{
			gi.G2API_RemoveGhoul2Model(ent->ghoul2, ent->holsterModel[0]);
			ent->holsterModel[0] = -1;
		}
		if (ent->holsterModel[1] > 0)
		{
			gi.G2API_RemoveGhoul2Model(ent->ghoul2, ent->holsterModel[1]);
			ent->holsterModel[1] = -1;
		}
	}
}

static void G_AddWeaponModels(gentity_t* ent)
{
	if (!ent || !ent->client)
	{
		return;
	}
	if (ent->weaponModel[0] == -1)
	{
		if (ent->client->ps.weapon == WP_SABER)
		{
			WP_SaberAddG2SaberModels(ent);
			G_RemoveHolsterModels(ent);
		}
		else if (ent->client->ps.weapon != WP_NONE)
		{
			if (ent->client->ps.weapon == WP_EMPLACED_GUN && !(ent->client->ps.eFlags & EF_LOCKED_TO_WEAPON))
			{
				G_CreateG2AttachedWeaponModel(ent, "models/map_objects/hoth/eweb_model.glm", ent->handRBolt, 0);
			}
			else if (ent->client->ps.weapon == WP_DROIDEKA)
			{
				G_CreateG2AttachedWeaponModel(ent, weaponData[ent->client->ps.weapon].weaponMdl, ent->handRBolt, 0);
				G_CreateG2AttachedWeaponModel(ent, weaponData[ent->client->ps.weapon].weaponMdl, ent->handLBolt, 1);
			}
			else
			{
				G_CreateG2AttachedWeaponModel(ent, weaponData[ent->client->ps.weapon].weaponMdl, ent->handRBolt, 0);
			}
			//holster sabers
			wp_saber_add_holstered_g2_saber_models(ent);
		}
		else
		{
			wp_saber_add_holstered_g2_saber_models(ent);
		}
	}
}

//HACK FOR FLYING
extern void CG_ChangeWeapon(int num);

void G_PilotXWing(gentity_t* ent)
{
	if (ent->client->ps.vehicleModel != 0)
	{
		CG_ChangeWeapon(WP_SABER);
		ent->client->ps.vehicleModel = 0;
		ent->svFlags &= ~SVF_CUSTOM_GRAVITY;
		ent->client->ps.stats[STAT_ARMOR] = 0; //HACK
		if (ent->client->ps.weapon != WP_SABER)
		{
			gi.cvar_set("cg_thirdperson", "0");
		}
		cg.overrides.active |= CG_OVERRIDE_3RD_PERSON_RNG;
		cg.overrides.thirdPersonRange = 240;
		cg.overrides.active &= ~CG_OVERRIDE_FOV;
		cg.overrides.fov = 0;
	}
	else
	{
		ent->client->ps.vehicleModel = G_ModelIndex("models/map_objects/ships/x_wing.md3");

		ent->client->ps.stats[STAT_WEAPONS] |= 1 << WP_ATST_SIDE;
		ent->client->ps.ammo[weaponData[WP_ATST_SIDE].ammoIndex] = ammoData[weaponData[WP_ATST_SIDE].ammoIndex].max;
		const gitem_t* item = FindItemForWeapon(WP_ATST_SIDE);
		RegisterItem(item); //make sure the weapon is cached in case this runs at startup
		G_AddEvent(ent, EV_ITEM_PICKUP, item - bg_itemlist);
		CG_ChangeWeapon(WP_ATST_SIDE);

		ent->client->ps.gravity = 0;
		ent->svFlags |= SVF_CUSTOM_GRAVITY;
		ent->client->ps.stats[STAT_ARMOR] = 200; //FIXME: define?
		ent->client->ps.speed = 0;
		gi.cvar_set("cg_thirdperson", "1");
		cg.overrides.active |= CG_OVERRIDE_3RD_PERSON_RNG | CG_OVERRIDE_FOV;
		cg.overrides.thirdPersonRange = 240;
		cg.overrides.fov = 100;
	}
}

//HACK FOR FLYING

extern saber_colors_t TranslateSaberColor(const char* name);
extern void WP_RemoveSaber(gentity_t* ent, int saberNum);
extern void WP_RemoveSecondSaber(gentity_t* ent, int saberNum);
void G_ChangePlayerModel(gentity_t* ent, const char* newModel);

// The saber builder (from JA Enhanced): a saber with "saberbuilder" in its name or "isCustomSaber 1" in its .sab gets a
// hilt skin built from the part skins picked in the saber menu (g_saber_skin1-5 / g_saber2_skin1-5):
// "models/weapons2/<hilt folder>/|_|em_1|bd_3|bt_2|hd_1|pm_4" (the renderer puts the parts together).
qboolean G_CustomSaberSkin(const char* saberName, const char* saberModel, const int saberNum, char* skinOut, const int skinOutSize)
{
	if (!saberName || !saberName[0] || !saberModel || !saberModel[0] || saberNum < 0 || saberNum > 1
		|| !WP_SaberIsCustomBuilt(saberName))
	{
		return qfalse;
	}
	cvar_t** parts = saberNum ? g_saber2_skin : g_saber_skin;
	qboolean anyPart = qfalse;
	for (int j = 0; j < MAX_SABER_PARTS; j++)
	{
		if (parts[j] && parts[j]->string && parts[j]->string[0])
		{
			anyPart = qtrue;
		}
	}
	if (!anyPart)
	{// nothing picked yet: the hilt's own skin
		return qfalse;
	}

	char skinRoot[MAX_QPATH] = { 0 };
	Q_strncpyz(skinRoot, saberModel, sizeof skinRoot);
	int l = static_cast<int>(strlen(skinRoot));
	while (l > 0 && skinRoot[l] != '/')
	{// back to the hilt's folder
		l--;
	}
	if (skinRoot[l] != '/')
	{
		return qfalse;
	}
	skinRoot[l + 1] = 0;
	Q_strcat(skinRoot, sizeof skinRoot, "|_");
	for (int j = 0; j < MAX_SABER_PARTS; j++)
	{
		Q_strcat(skinRoot, sizeof skinRoot, "|");
		if (parts[j] && parts[j]->string && parts[j]->string[0])
		{
			Q_strcat(skinRoot, sizeof skinRoot, parts[j]->string);
		}
	}
	Q_strncpyz(skinOut, skinRoot, skinOutSize);
	return qtrue;
}

// the player's built saber: its skin from the part cvars
void G_SetCustomSaberSkinFromCVars(const gentity_t* ent, const int saberNum)
{
	if (!ent || !ent->client || saberNum < 0 || saberNum > 1)
	{
		return;
	}
	saberInfo_t* saber = &ent->client->ps.saber[saberNum];
	char skin[MAX_QPATH] = {};
	if (!G_CustomSaberSkin(saber->name, saber->model, saberNum, skin, sizeof skin))
	{
		return;
	}
	if (saber->skin && gi.bIsFromZone(saber->skin, TAG_G_ALLOC))
	{
		gi.Free(saber->skin);
	}
	saber->skin = G_NewString(skin);
}

void G_SetSabersFromCVars(gentity_t* ent)
{
	if (g_saber->string
		&& g_saber->string[0]
		&& Q_stricmp("none", g_saber->string)
		&& Q_stricmp("NULL", g_saber->string))
	{
		WP_SaberParseParms(g_saber->string, &ent->client->ps.saber[0]);
		if (ent->client->ps.saber[0].stylesLearned)
		{
			ent->client->ps.saberStylesKnown |= ent->client->ps.saber[0].stylesLearned;
		}
		if (ent->client->ps.saber[0].singleBladeStyle)
		{
			ent->client->ps.saberStylesKnown |= ent->client->ps.saber[0].singleBladeStyle;
		}
		G_SetCustomSaberSkinFromCVars(ent, 0); // the saber builder
	}

	if (player
		&& player->client
		&& player->client->sess.mission_objectives[LIGHTSIDE_OBJ].status == 2
		&& g_saberDarkSideSaberColor->integer)
	{
		//dark side!
		//always use red
		for (auto& n : ent->client->ps.saber[0].blade)
		{
			n.color = SABER_RED;
		}
	}
	else if (g_saber_color->string)
	{
		//FIXME: how to specify color for each blade and/or color for second saber?
		saber_colors_t color = TranslateSaberColor(g_saber_color->string);
		// SJE: custom RGB black ("x000000") is what the menu wrote for an empty colour (a fresh profile): the saber came up
		// as a white core without colour or glow. Taken as the default yellow; a black saber by name is SABER_BLACK.
		if (color == static_cast<saber_colors_t>(1 << 24))
		{
			color = SABER_YELLOW;
		}
		for (auto& n : ent->client->ps.saber[0].blade)
		{
			n.color = color;
		}
	}
	if (g_saber2->string
		&& g_saber2->string[0]
		&& Q_stricmp("none", g_saber2->string)
		&& Q_stricmp("NULL", g_saber2->string))
	{
		if (!(ent->client->ps.saber[0].saberFlags & SFL_TWO_HANDED))
		{
			//can't use a second saber if first one is a two-handed saber...?
			WP_SaberParseParms(g_saber2->string, &ent->client->ps.saber[1]);
			if (ent->client->ps.saber[1].stylesLearned)
			{
				ent->client->ps.saberStylesKnown |= ent->client->ps.saber[1].stylesLearned;
			}
			if (ent->client->ps.saber[1].singleBladeStyle)
			{
				ent->client->ps.saberStylesKnown |= ent->client->ps.saber[1].singleBladeStyle;
			}
			G_SetCustomSaberSkinFromCVars(ent, 1); // the saber builder
			if (ent->client->ps.saber[1].saberFlags & SFL_TWO_HANDED)
			{
				//tsk tsk, can't use a twoHanded saber as second saber
				WP_RemoveSaber(ent, 1);
			}
			else
			{
				ent->client->ps.dualSabers = qtrue;
				if (player
					&& player->client
					&& player->client->sess.mission_objectives[LIGHTSIDE_OBJ].status == 2
					&& g_saberDarkSideSaberColor->integer)
				{
					//dark side!
					//always use red
					for (auto& n : ent->client->ps.saber[1].blade)
					{
						n.color = SABER_RED;
					}
				}
				else if (g_saber2_color->string)
				{
					//FIXME: how to specify color for each blade and/or color for second saber?
					saber_colors_t color = TranslateSaberColor(g_saber2_color->string);
					if (color == static_cast<saber_colors_t>(1 << 24))	// SJE: custom RGB black = an empty menu colour
					{
						color = SABER_YELLOW;
					}
					for (auto& n : ent->client->ps.saber[1].blade)
					{
						n.color = color;
					}
				}
			}
		}
	}
}

extern void WP_RemoveSaber(gentity_t* ent, int saberNum);

// Force Projection (NPC_spawn.cpp): gives ent the player's look as it is right now: his model and skin (from his
// ghoul2 model, so also after a character change in game or a save game load), his tint, scale, sounds and sabers.
// qfalse if the player has no model to copy (the caller then uses the console cvars). Ported from MD 9 SP.
qboolean G_InitPlayerLookFromPlayer(gentity_t* ent)
{
	const gentity_t* pl = &g_entities[0];
	if (!ent || !ent->client || !pl->inuse || !pl->client || pl->playerModel < 0 || pl->ghoul2.size() <= pl->playerModel)
	{
		return qfalse;
	}
	const CGhoul2Info& g2 = pl->ghoul2[pl->playerModel];

	// the model: models/players/<model>/model.glm (or model_sp.glm)
	constexpr int prefix_len = sizeof "models/players/" - 1;
	if (Q_stricmpn(g2.mFileName, "models/players/", prefix_len))
	{
		return qfalse;
	}
	char model_name[MAX_QPATH] = {};
	Q_strncpyz(model_name, g2.mFileName + prefix_len, sizeof model_name);
	char* slash = strchr(model_name, '/');
	if (!slash)
	{
		return qfalse;
	}
	*slash = '\0';

	// the skin, as g_set_g2_player_model registered it: models/players/<model>/model_<skin>.skin or
	// models/players/<model>/|head|torso|legs
	char skin_path[MAX_QPATH] = {};
	char skin[MAX_QPATH] = {};
	const char* custom_skin = nullptr;
	if (g2.mCustomSkin > 0 && g2.mCustomSkin < MAX_CHARSKINS)
	{
		gi.GetConfigstring(CS_CHARSKINS + g2.mCustomSkin, skin_path, sizeof skin_path);
	}
	const char* folder = va("models/players/%s/", model_name);
	if (skin_path[0] && !Q_stricmpn(skin_path, folder, static_cast<int>(strlen(folder))))
	{
		const char* rest = skin_path + strlen(folder);
		if (rest[0] == '|')
		{
			Q_strncpyz(skin, rest + 1, sizeof skin); // three part skin
			custom_skin = skin;
		}
		else if (!Q_stricmpn(rest, "model_", 6))
		{
			Q_strncpyz(skin, rest + 6, sizeof skin);
			COM_StripExtension(skin, skin, sizeof skin);
			if (Q_stricmp(skin, "default"))
			{
				custom_skin = skin;
			}
		}
	}

	G_RemovePlayerModel(ent);
	G_RemoveWeaponModels(ent);
	G_RemoveHolsterModels(ent);
	g_set_g2_player_model(ent, model_name, custom_skin, nullptr, nullptr);

	VectorCopy(pl->s.modelScale, ent->s.modelScale);
	for (int i = 0; i < 4; i++)
	{
		ent->client->renderInfo.customRGBA[i] = pl->client->renderInfo.customRGBA[i];
	}

	if (ent->client->clientInfo.customBasicSoundDir && gi.bIsFromZone(ent->client->clientInfo.customBasicSoundDir, TAG_G_ALLOC))
	{
		gi.Free(ent->client->clientInfo.customBasicSoundDir);
	}
	ent->client->clientInfo.customBasicSoundDir = pl->client->clientInfo.customBasicSoundDir
		? G_NewString(pl->client->clientInfo.customBasicSoundDir)
		: nullptr;

	// the player's sabers, with his blade colours (G_MatchPlayerWeapon then gives the weapon and blade states)
	for (int s = 0; s < MAX_SABERS; s++)
	{
		const saberInfo_t& from = pl->client->ps.saber[s];
		if (from.name && from.name[0])
		{
			WP_SaberParseParms(from.name, &ent->client->ps.saber[s]);
			for (int b = 0; b < MAX_BLADES; b++)
			{
				ent->client->ps.saber[s].blade[b].color = from.blade[b].color;
			}
		}
		else if (s > 0)
		{
			WP_RemoveSaber(ent, s);
		}
	}
	ent->client->ps.dualSabers = pl->client->ps.dualSabers;
	ent->client->ps.saberStylesKnown |= pl->client->ps.saberStylesKnown;

	G_AddWeaponModels(ent);
	NPC_SetAnim(ent, SETANIM_LEGS, ent->client->ps.legsAnim, SETANIM_FLAG_NORMAL | SETANIM_FLAG_RESTART);
	NPC_SetAnim(ent, SETANIM_TORSO, ent->client->ps.torsoAnim, SETANIM_FLAG_NORMAL | SETANIM_FLAG_RESTART);
	return qtrue;
}

void G_InitPlayerFromCvars(gentity_t* ent)
{
	//set model based on cvars
	if (Q_stricmp(g_char_skin_head->string, "model_default") == 0 &&
		Q_stricmp(g_char_skin_torso->string, "model_default") == 0 && Q_stricmp(
			g_char_skin_legs->string, "model_default") == 0)
		G_ChangePlayerModel(ent, va("%s|model_default", g_char_model->string));
	else
		G_ChangePlayerModel(ent, va("%s|%s|%s|%s", g_char_model->string, g_char_skin_head->string,
			g_char_skin_torso->string, g_char_skin_legs->string));

	//FIXME: parse these 2 from some cvar or require playermodel to be in a *.npc?
	if (ent->NPC_type && gi.bIsFromZone(ent->NPC_type, TAG_G_ALLOC))
	{
		gi.Free(ent->NPC_type);
	}

	// Bad casting I know, but NPC_type can also come the memory manager,
	// and you can't free a const-pointer later on. This seemed like the
	// better options.
	ent->NPC_type = static_cast<char*>("player"); //default for now
	if (ent->client->clientInfo.customBasicSoundDir && gi.bIsFromZone(ent->client->clientInfo.customBasicSoundDir,
		TAG_G_ALLOC))
	{
		gi.Free(ent->client->clientInfo.customBasicSoundDir);
	}

	char snd[512] = {};
	gi.Cvar_VariableStringBuffer("snd", snd, sizeof snd);

	ent->client->clientInfo.customBasicSoundDir = G_NewString(snd); //copy current cvar

	//set the lightsaber
	G_RemoveWeaponModels(ent);
	G_RemoveHolsterModels(ent);
	G_SetSabersFromCVars(ent);
	//set up weapon models, etc.
	G_AddWeaponModels(ent);
	NPC_SetAnim(ent, SETANIM_LEGS, ent->client->ps.legsAnim, SETANIM_FLAG_NORMAL | SETANIM_FLAG_RESTART);
	NPC_SetAnim(ent, SETANIM_TORSO, ent->client->ps.torsoAnim, SETANIM_FLAG_NORMAL | SETANIM_FLAG_RESTART);
	if (!ent->s.number)
	{
		//the actual player, not an NPC pretending to be a player
		client_userinfo_changed(ent->s.number);
	}
	//color tinting
	//FIXME: the customRGBA shouldn't be set if the shader this guys .skin is using doesn't have the tinting on it
	if (g_char_color_red->integer
		|| g_char_color_green->integer
		|| g_char_color_blue->integer)
	{
		ent->client->renderInfo.customRGBA[0] = g_char_color_red->integer;
		ent->client->renderInfo.customRGBA[1] = g_char_color_green->integer;
		ent->client->renderInfo.customRGBA[2] = g_char_color_blue->integer;
		ent->client->renderInfo.customRGBA[3] = 255;
	}
}

void G_ReloadSaberData(const gentity_t* ent)
{
	//dualSabers should already be set
	if (ent->client->ps.saber[0].name != nullptr)
	{
		WP_SaberParseParms(ent->client->ps.saber[0].name, &ent->client->ps.saber[0], qfalse);
		if (ent->client->ps.saber[0].stylesLearned)
		{
			ent->client->ps.saberStylesKnown |= ent->client->ps.saber[0].stylesLearned;
		}
		if (ent->client->ps.saber[0].singleBladeStyle)
		{
			ent->client->ps.saberStylesKnown |= ent->client->ps.saber[0].singleBladeStyle;
		}
		if (ent->s.number == 0)
		{// the player's built saber (the saber builder)
			G_SetCustomSaberSkinFromCVars(ent, 0);
		}
	}
	if (ent->client->ps.saber[1].name != nullptr)
	{
		WP_SaberParseParms(ent->client->ps.saber[1].name, &ent->client->ps.saber[1], qfalse);
		if (ent->client->ps.saber[1].stylesLearned)
		{
			ent->client->ps.saberStylesKnown |= ent->client->ps.saber[1].stylesLearned;
		}
		if (ent->client->ps.saber[1].singleBladeStyle)
		{
			ent->client->ps.saberStylesKnown |= ent->client->ps.saber[1].singleBladeStyle;
		}
		if (ent->s.number == 0)
		{// the player's built saber (the saber builder)
			G_SetCustomSaberSkinFromCVars(ent, 1);
		}
	}
}

extern qboolean JET_Flying(const gentity_t* self);
extern void jet_fly_stop(gentity_t* self);
extern void Boba_StopFlameThrower(const gentity_t* self);
extern void Jetpack_Off(const gentity_t* ent);
extern void PM_RemoveGunnerAimFlag(qboolean removeFlag);

// ============================================================================
// Allow model change to cancel buttons and stop jetpack and flamethrower
// ============================================================================
static void G_ForceSafeModelChangeState(gentity_t* ent)
{
	if (ent == NULL || ent->client == NULL)
	{
		Com_Printf("G_ForceSafeModelChangeState: NULL ent or ent->client\n");
		return;
	}

	if (ent->client->ps.communicatingflags & (1u << CF_AIMINGGUN))
	{
		// Clear it on this entity; PM_RemoveGunnerAimFlag works on the global pm, which is not this entity
		// (or is null/stale) outside Pmove.
		ent->client->ps.communicatingflags &= ~(1 << CF_AIMINGGUN);
		ent->client->IsAiming = qfalse;
	}

	// ----------------------------------------------------------------------
	// Clear forbidden BUTTON_* inputs
	// ----------------------------------------------------------------------
	ent->client->usercmd.buttons &=
		~(BUTTON_ATTACK |
			BUTTON_ALT_ATTACK |
			BUTTON_USE_FORCE |
			BUTTON_FORCEGRIP |
			BUTTON_FORCE_LIGHTNING |
			BUTTON_FORCE_DRAIN |
			BUTTON_BLOCK |
			BUTTON_KICK |
			BUTTON_DASH);

	// ----------------------------------------------------------------------
	// Clear PMF_* flags representing held actions
	// ----------------------------------------------------------------------
	ent->client->ps.pm_flags &=
		~(PMF_ATTACK_HELD |
			PMF_ALT_ATTACK_HELD |
			PMF_USEFORCE_HELD |
			PMF_FORCE_FOCUS_HELD |
			PMF_USE_HELD |
			PMF_BLOCK_HELD |
			PMF_KICK_HELD |
			PMF_DASH_HELD |
			PMF_WALKING_HELD);

	// ----------------------------------------------------------------------
	// Turn off jetpack safely
	// ----------------------------------------------------------------------
	if (JET_Flying(ent) == qtrue)
	{
		jet_fly_stop(ent);
	}
	if (ent->client->jetPackOn)
	{
		Jetpack_Off(ent);
		ent->client->jetPackOn = qfalse;
	}

	// ----------------------------------------------------------------------
	// Turn off flamethrower safely
	// ----------------------------------------------------------------------
	if (ent->client->flamethrowerOn == qtrue)
	{
		ent->client->flamethrowerOn = qfalse;
		Jetpack_Off(ent);
		if (JET_Flying(ent))
		{
			jet_fly_stop(ent);
		}
		Boba_StopFlameThrower(ent);
	}

	// ----------------------------------------------------------------------
	// Clear movement flags that block model changes
	// ----------------------------------------------------------------------
	ent->client->ps.pm_flags &= ~(PMF_STUCK_TO_WALL);

	// Reset animation timers if needed
	ent->client->ps.legsAnimTimer = 0;
	ent->client->ps.torsoAnimTimer = 0;
}

// A character change can replace the sabers (NPC file, or the menu character's cvars) while the on / off flag of
// every blade is kept by blade number. So a lit single saber became a staff with one blade, or two sabers with one
// lit. The saber set is remembered before the change and settled after it:
// - another set (other saber, blade count, one / two sabers): all its blades get one state, on if the old weapon
//   was lit, off if it was not. A blade that comes on starts at no length: it grows out of the hilt and the client
//   game plays the on sound, as on any ignite. Blades the new set does not have are off.
// - the same set (the same character picked again, a savegame's autoload): every blade is as it was, also one that
//   was put out on purpose.
struct saberSetBefore_t
{
	qboolean on;
	qboolean dual;
	int blades[MAX_SABERS];
	char name[MAX_SABERS][MAX_QPATH];
	qboolean active[MAX_SABERS][MAX_BLADES];
	float length[MAX_SABERS][MAX_BLADES];
};

static void G_RememberSaberSet(gentity_t* ent, saberSetBefore_t* before)
{
	before->on = ent->client->ps.SaberActive();
	before->dual = ent->client->ps.dualSabers;
	for (int saber_num = 0; saber_num < MAX_SABERS; saber_num++)
	{
		const saberInfo_t& saber = ent->client->ps.saber[saber_num];

		before->blades[saber_num] = saber.numBlades;
		Q_strncpyz(before->name[saber_num], saber.name ? saber.name : "", sizeof before->name[saber_num]);
		for (int blade_num = 0; blade_num < MAX_BLADES; blade_num++)
		{
			before->active[saber_num][blade_num] = saber.blade[blade_num].active;
			before->length[saber_num][blade_num] = saber.blade[blade_num].length;
		}
	}
}

// (2026-12-20) A player who starts a map without the saber has no saber entity: ClientSpawn only sets one up for a player
// that spawns with it (Jedi Outcast's first levels start without: kejim_post, kejim_base, artus_mine ...). Changed into a
// saber character there (playermodel, the character menu) he held a saber without that entity (ps.saberEntityNum 0), and
// PM_WeaponLightsaber only lets him put the saber away "if we have our saber with us": the mouse wheel, the weapon wheel
// and the number keys moved the HUD's choice, the weapon in his hand never changed, and the saber could not be thrown.
// Set it up as the spawn does. A saber that is there (or thrown) is left alone.
static void G_GiveSaberEntity(gentity_t* ent)
{
	if (!(ent->client->ps.stats[STAT_WEAPONS] & 1 << WP_SABER))
	{
		return;
	}
	const int saber_ent_num = ent->client->ps.saberEntityNum;
	if (saber_ent_num > 0 && saber_ent_num < ENTITYNUM_WORLD)
	{
		return;
	}
	wp_saber_init_blade_data(ent);
}

static void G_SettleSaberBlades(gentity_t* ent, const saberSetBefore_t* before)
{
	G_GiveSaberEntity(ent); // (before the blades are settled: it starts them at length 0)

	qboolean changed = static_cast<qboolean>(before->dual != ent->client->ps.dualSabers);

	for (int saber_num = 0; saber_num < MAX_SABERS && !changed; saber_num++)
	{
		const saberInfo_t& saber = ent->client->ps.saber[saber_num];

		if (saber_num > 0 && !ent->client->ps.dualSabers)
		{
			break;
		}
		if (before->blades[saber_num] != saber.numBlades || Q_stricmp(before->name[saber_num], saber.name ? saber.name : ""))
		{
			changed = qtrue;
		}
	}
	for (int saber_num = 0; saber_num < MAX_SABERS; saber_num++)
	{
		saberInfo_t& saber = ent->client->ps.saber[saber_num];
		const bool saber_used = saber_num == 0 || ent->client->ps.dualSabers;

		for (int blade_num = 0; blade_num < MAX_BLADES; blade_num++)
		{
			const bool blade_there = saber_used && blade_num < saber.numBlades;

			if (!changed && blade_there)
			{
				//the same saber: as it was
				saber.blade[blade_num].active = before->active[saber_num][blade_num];
				saber.blade[blade_num].length = before->length[saber_num][blade_num];
				continue;
			}

			const bool blade_on = blade_there && before->on;

			if (blade_on != (saber.blade[blade_num].active != qfalse))
			{
				saber.blade[blade_num].active = blade_on ? qtrue : qfalse;
				saber.blade[blade_num].length = 0.0f;
			}
		}
	}
}

// The playermodel command (console, character menu): the old sabers are removed first, so nothing of them is left
// in the hands, then the new character is set. If the weapon was lit, the new saber set is in hand and lit as
// well, all its blades; before, it came up dark and the saber key had to be pressed. A saber that was off or put
// away stays off, and so does the new one after a change while the saber was thrown.
extern void WP_SaberCatch(gentity_t* self, gentity_t* saber, qboolean switch_to_saber);
void G_ChangePlayerModelAndSabers(gentity_t* ent, const char* new_model)
{
	if (!ent || !ent->client || !new_model)
	{
		return;
	}

	saberSetBefore_t sabers_before = {};
	G_RememberSaberSet(ent, &sabers_before);
	const qboolean saber_thrown = ent->client->ps.saberInFlight;
	if (saber_thrown)
	{
		// SJE: the thrown saber is caught back at once. Left 'in flight' it never came back to the new character and
		// the saber key did nothing (still in flight a minute later).
		const int sn = ent->client->ps.saberEntityNum;
		if (sn > 0 && sn < ENTITYNUM_WORLD && g_entities[sn].inuse)
		{
			WP_SaberCatch(ent, &g_entities[sn], qfalse);
		}
		ent->client->ps.saberInFlight = qfalse;
	}
	// SJE: the new character's saber styles, not those of every character before (the console command piled them up:
	// Dooku 49, after Vader and Maul 191). Kept if the new set brings none. The character menu sets its own after this.
	const int styles_before = ent->client->ps.saberStylesKnown;
	ent->client->ps.saberStylesKnown = 0;

	WP_RemoveSaber(ent, 0);
	WP_RemoveSecondSaber(ent, 1);
	G_ChangePlayerModel(ent, new_model);
	if (!ent->client->ps.saberStylesKnown)
	{
		ent->client->ps.saberStylesKnown = styles_before;
	}

	if (saber_thrown)
	{
		return;
	}
	if (ent->client->ps.weapon != WP_SABER)
	{
		//the new character does not hold a saber
		sabers_before.on = qfalse;
		memset(sabers_before.active, 0, sizeof sabers_before.active);
	}
	G_SettleSaberBlades(ent, &sabers_before);
}

void G_ChangePlayerModel(gentity_t* ent, const char* newModel)
{
	if (!ent || !ent->client || !newModel)
	{
		return;
	}

	saberSetBefore_t sabers_before = {};
	G_RememberSaberSet(ent, &sabers_before);

	if (cg_trueguns.integer > 0)
	{
		gi.cvar_set("cg_trueguns", "0");
	}

	G_ForceSafeModelChangeState(ent);

	if (ent->client->NPC_class != CLASS_MANDO && ent->client->ps.eFlags & EF2_DUAL_WEAPONS)
	{
		ent->client->ps.eFlags &= ~EF2_DUAL_WEAPONS;
	}

	if (ent->client->ps.weapon != WP_BLASTER_PISTOL && ent->client->ps.eFlags & EF2_DUAL_WEAPONS)
	{
		ent->client->ps.eFlags &= ~EF2_DUAL_WEAPONS;
	}

	if (ent->client->ps.weapon == WP_DROIDEKA && ent->client->NPC_class == CLASS_DROIDEKA)
	{
		G_CreateG2AttachedWeaponModel(ent, weaponData[ent->client->ps.weapon].weaponMdl, ent->handLBolt, 1);
	}

	// The armour flags belong to the old character: drop them here. Only the NPC file branch below sets them
	// again (Boba / Mandalorian checks), so a character without armour no longer keeps the old one's bolt deflect.
	ent->flags &= ~(FL_DINDJARIN | FL_BOBAFETT | FL_SABERDAMAGE_RESIST);

	if (ent->client->ps.groundEntityNum == ENTITYNUM_NONE && PM_InLedgeMove(ent->client->ps.legsAnim))
	{
		ent->client->ps.pm_flags &= ~PMF_STUCK_TO_WALL;
		ent->client->ps.legsAnimTimer = 0;
		ent->client->ps.torsoAnimTimer = 0;

		G_RemovePlayerModel(ent);

		if (Q_stricmp("player", newModel) == 0)
		{
			G_InitPlayerFromCvars(ent);
			G_SettleSaberBlades(ent, &sabers_before);
			return;
		}

		//attempt to free the string (currently can't since it's always "player" )
		if (ent->NPC_type && gi.bIsFromZone(ent->NPC_type, TAG_G_ALLOC))
		{
			gi.Free(ent->NPC_type);
		}
		ent->NPC_type = G_NewString(newModel);

		G_RemoveWeaponModels(ent);
		G_RemoveHolsterModels(ent);

		if (strchr(newModel, '|'))
		{
			char name[MAX_QPATH] = {};
			strcpy(name, newModel);
			char* p = strchr(name, '|');
			*p = 0;
			p++;

			if (strstr(p, "model_default"))
			{
				g_set_g2_player_model(ent, name, nullptr, nullptr, nullptr);
			}
			else
			{
				g_set_g2_player_model(ent, name, p, nullptr, nullptr);
			}
		}
		else
		{
			if (NPC_ParseParms(ent->NPC_type, ent))
			{
				G_SettleSaberBlades(ent, &sabers_before);
				G_AddWeaponModels(ent);

				NPC_SetAnim(ent, SETANIM_LEGS, ent->client->ps.legsAnim, SETANIM_FLAG_NORMAL | SETANIM_FLAG_RESTART);
				NPC_SetAnim(ent, SETANIM_TORSO, ent->client->ps.torsoAnim, SETANIM_FLAG_NORMAL | SETANIM_FLAG_RESTART);

				client_userinfo_changed(ent->s.number);

				if (HeIsJedi(ent))
				{// jedi inventory
					if ((com_outcast && com_outcast->integer == 1) || (com_outcast && com_outcast->integer == 4)) //playing outcast / dark forces
					{//Outcast inventory
						ent->client->ps.inventory[INV_LIGHTAMP_GOGGLES] = 1;
						ent->client->ps.inventory[INV_CLOAK] = 1;
						ent->client->ps.inventory[INV_SEEKER] = 1;
						ent->client->ps.inventory[INV_BACTA_CANISTER] = 1;
					}
					else
					{//Academy inventory
						ent->client->ps.inventory[INV_ELECTROBINOCULARS] = 1;
						ent->client->ps.inventory[INV_CLOAK] = 0;
						ent->client->ps.inventory[INV_SEEKER] = 0;
						ent->client->ps.inventory[INV_BACTA_CANISTER] = 1;
					}
					//remove if held when changing models
					ent->client->ps.inventory[INV_SENTRY] = 0;
					ent->client->ps.inventory[INV_BARRIER] = 0;
				}

				if (!HeIsJedi(ent))
				{//Gunner inventory
					if (ent->client->NPC_class == CLASS_DROIDEKA)
					{
						BG_SetOnlyWeapon(&ent->client->ps, WP_DROIDEKA);

						ent->client->ps.inventory[INV_BARRIER] = 1;
						//Remove these if he has them when changing model to decca
						ent->client->ps.inventory[INV_CLOAK] = 0;
						ent->client->ps.inventory[INV_SEEKER] = 0;
						ent->client->ps.inventory[INV_ELECTROBINOCULARS] = 0;
						ent->client->ps.inventory[INV_LIGHTAMP_GOGGLES] = 0;
						ent->client->ps.inventory[INV_SENTRY] = 0;
						ent->client->ps.inventory[INV_BACTA_CANISTER] = 0;

						if (ent->client->ps.powerups[PW_GALAK_SHIELD] || ent->flags & FL_SHIELDED)
						{
							TurnBarrierOff(ent);
						}
					}
					else if (ent->client->NPC_class == CLASS_BOBAFETT || ent->client->NPC_class == CLASS_ROCKETTROOPER)
					{
						Boba_Precache(); // player as boba?
						G_RemoveHolsterModels(ent);

						if (ent->client->NPC_class == CLASS_BOBAFETT)
						{
							ent->flags |= FL_BOBAFETT; //low-level shots bounce off, no knockback
							ent->flags |= FL_SABERDAMAGE_RESIST; //Partially resistant to sabers
						}
						if ((com_outcast && com_outcast->integer == 1) || (com_outcast && com_outcast->integer == 4)) //playing outcast / dark forces
						{//Outcast inventory
							ent->client->ps.inventory[INV_LIGHTAMP_GOGGLES] = 1;
							ent->client->ps.inventory[INV_CLOAK] = 1;
							ent->client->ps.inventory[INV_SENTRY] = 1;
							ent->client->ps.inventory[INV_BARRIER] = 1;
							ent->client->ps.inventory[INV_SEEKER] = 1;
							ent->client->ps.inventory[INV_BACTA_CANISTER] = 1;
						}
						else
						{//Academy inventory
							ent->client->ps.inventory[INV_ELECTROBINOCULARS] = 1;
							ent->client->ps.inventory[INV_CLOAK] = 1;
							ent->client->ps.inventory[INV_SENTRY] = 1;
							ent->client->ps.inventory[INV_BARRIER] = 1;
							ent->client->ps.inventory[INV_SEEKER] = 1;
							ent->client->ps.inventory[INV_BACTA_CANISTER] = 1;
						}
					}
					else if (ent->client->NPC_class == CLASS_MANDO)
					{
						Mando_Precache(); // player as boba?
						G_RemoveHolsterModels(ent);
						ent->flags |= FL_DINDJARIN; //low-level shots bounce off, no knockback
						ent->flags |= FL_SABERDAMAGE_RESIST; //Partially resistant to sabers
						if ((com_outcast && com_outcast->integer == 1) || (com_outcast && com_outcast->integer == 4)) //playing outcast / dark forces
						{//Outcast inventory
							ent->client->ps.inventory[INV_LIGHTAMP_GOGGLES] = 1;
							ent->client->ps.inventory[INV_CLOAK] = 1;
							ent->client->ps.inventory[INV_SENTRY] = 1;
							ent->client->ps.inventory[INV_BARRIER] = 1;
							ent->client->ps.inventory[INV_SEEKER] = 1;
							ent->client->ps.inventory[INV_BACTA_CANISTER] = 1;
						}
						else
						{//Academy inventory
							ent->client->ps.inventory[INV_ELECTROBINOCULARS] = 1;
							ent->client->ps.inventory[INV_CLOAK] = 1;
							ent->client->ps.inventory[INV_SENTRY] = 1;
							ent->client->ps.inventory[INV_BARRIER] = 1;
							ent->client->ps.inventory[INV_SEEKER] = 1;
							ent->client->ps.inventory[INV_BACTA_CANISTER] = 1;
						}
					}
					else
					{
						if ((com_outcast && com_outcast->integer == 1) || (com_outcast && com_outcast->integer == 4)) //playing outcast / dark forces
						{//Outcast inventory
							ent->client->ps.inventory[INV_LIGHTAMP_GOGGLES] = 1;
							ent->client->ps.inventory[INV_CLOAK] = 1;
							ent->client->ps.inventory[INV_SENTRY] = 1;
							ent->client->ps.inventory[INV_BARRIER] = 1;
							ent->client->ps.inventory[INV_SEEKER] = 1;
							ent->client->ps.inventory[INV_BACTA_CANISTER] = 1;
						}
						else
						{//Academy inventory
							ent->client->ps.inventory[INV_ELECTROBINOCULARS] = 1;
							ent->client->ps.inventory[INV_CLOAK] = 1;
							ent->client->ps.inventory[INV_SENTRY] = 1;
							ent->client->ps.inventory[INV_BARRIER] = 1;
							ent->client->ps.inventory[INV_SEEKER] = 1;
							ent->client->ps.inventory[INV_BACTA_CANISTER] = 1;
						}
					}
				}
			}
			else
			{
				if (ent == player)
				{
					G_ChangePlayerModel(player, "player");
				}
				else
				{
					gi.Printf(S_COLOR_RED"G_ChangePlayerModel: cannot find NPC %s\n", newModel);
					G_ChangePlayerModel(ent, "stormtrooper"); //need a better fallback?
				}

				if (ent->client->ps.powerups[PW_GALAK_SHIELD] || ent->flags & FL_SHIELDED)
				{
					TurnBarrierOff(ent);
				}
			}
		}
	}
	else
	{
		G_RemovePlayerModel(ent);

		if (Q_stricmp("player", newModel) == 0)
		{
			G_InitPlayerFromCvars(ent);
			G_SettleSaberBlades(ent, &sabers_before);
			return;
		}

		//attempt to free the string (currently can't since it's always "player" )
		if (ent->NPC_type && gi.bIsFromZone(ent->NPC_type, TAG_G_ALLOC))
		{
			gi.Free(ent->NPC_type);
		}
		ent->NPC_type = G_NewString(newModel);

		G_RemoveWeaponModels(ent);
		G_RemoveHolsterModels(ent);

		if (strchr(newModel, '|'))
		{
			char name[MAX_QPATH] = {};
			strcpy(name, newModel);
			char* p = strchr(name, '|');
			*p = 0;
			p++;

			if (strstr(p, "model_default"))
			{
				g_set_g2_player_model(ent, name, nullptr, nullptr, nullptr);
			}
			else
			{
				g_set_g2_player_model(ent, name, p, nullptr, nullptr);
			}
		}
		else
		{
			if (NPC_ParseParms(ent->NPC_type, ent))
			{
				G_SettleSaberBlades(ent, &sabers_before);
				G_AddWeaponModels(ent);

				NPC_SetAnim(ent, SETANIM_LEGS, ent->client->ps.legsAnim, SETANIM_FLAG_NORMAL | SETANIM_FLAG_RESTART);
				NPC_SetAnim(ent, SETANIM_TORSO, ent->client->ps.torsoAnim, SETANIM_FLAG_NORMAL | SETANIM_FLAG_RESTART);

				client_userinfo_changed(ent->s.number);

				if (HeIsJedi(ent))
				{// jedi inventory
					if ((com_outcast && com_outcast->integer == 1) || (com_outcast && com_outcast->integer == 4)) //playing outcast or dark forces
					{//Outcast inventory
						ent->client->ps.inventory[INV_LIGHTAMP_GOGGLES] = 1;
						ent->client->ps.inventory[INV_CLOAK] = 1;
						ent->client->ps.inventory[INV_SEEKER] = 1;
						ent->client->ps.inventory[INV_BACTA_CANISTER] = 1;
					}
					else
					{//Academy inventory
						ent->client->ps.inventory[INV_ELECTROBINOCULARS] = 1;
						ent->client->ps.inventory[INV_CLOAK] = 0;
						ent->client->ps.inventory[INV_SEEKER] = 0;
						ent->client->ps.inventory[INV_BACTA_CANISTER] = 1;
					}
					//remove if held when changing models
					ent->client->ps.inventory[INV_SENTRY] = 0;
					ent->client->ps.inventory[INV_BARRIER] = 0;
				}

				if (!HeIsJedi(ent))
				{//Gunner inventory
					if (ent->client->NPC_class == CLASS_DROIDEKA)
					{
						BG_SetOnlyWeapon(&ent->client->ps, WP_DROIDEKA);

						ent->client->ps.inventory[INV_BARRIER] = 1;
						//Remove these if he has them when changing model to decca
						ent->client->ps.inventory[INV_CLOAK] = 0;
						ent->client->ps.inventory[INV_SEEKER] = 0;
						ent->client->ps.inventory[INV_ELECTROBINOCULARS] = 0;
						ent->client->ps.inventory[INV_LIGHTAMP_GOGGLES] = 0;
						ent->client->ps.inventory[INV_SENTRY] = 0;
						ent->client->ps.inventory[INV_BACTA_CANISTER] = 0;

						if (ent->client->ps.powerups[PW_GALAK_SHIELD] || ent->flags & FL_SHIELDED)
						{
							TurnBarrierOff(ent);
						}
					}
					else if (ent->client->NPC_class == CLASS_BOBAFETT || ent->client->NPC_class == CLASS_ROCKETTROOPER)
					{
						Boba_Precache(); // player as boba?
						G_RemoveHolsterModels(ent);

						if (ent->client->NPC_class == CLASS_BOBAFETT)
						{
							ent->flags |= FL_BOBAFETT; //low-level shots bounce off, no knockback
							ent->flags |= FL_SABERDAMAGE_RESIST; //Partially resistant to sabers
						}
						if ((com_outcast && com_outcast->integer == 1) || (com_outcast && com_outcast->integer == 4)) //playing outcast or dark forces
						{//Outcast inventory
							ent->client->ps.inventory[INV_LIGHTAMP_GOGGLES] = 1;
							ent->client->ps.inventory[INV_CLOAK] = 1;
							ent->client->ps.inventory[INV_SENTRY] = 1;
							ent->client->ps.inventory[INV_BARRIER] = 1;
							ent->client->ps.inventory[INV_SEEKER] = 1;
							ent->client->ps.inventory[INV_BACTA_CANISTER] = 1;
						}
						else
						{//Academy inventory
							ent->client->ps.inventory[INV_ELECTROBINOCULARS] = 1;
							ent->client->ps.inventory[INV_CLOAK] = 1;
							ent->client->ps.inventory[INV_SENTRY] = 1;
							ent->client->ps.inventory[INV_BARRIER] = 1;
							ent->client->ps.inventory[INV_SEEKER] = 1;
							ent->client->ps.inventory[INV_BACTA_CANISTER] = 1;
						}
					}
					else if (ent->client->NPC_class == CLASS_MANDO)
					{
						Mando_Precache(); // player as boba?
						G_RemoveHolsterModels(ent);
						ent->flags |= FL_DINDJARIN; //low-level shots bounce off, no knockback
						ent->flags |= FL_SABERDAMAGE_RESIST; //Partially resistant to sabers
						if ((com_outcast && com_outcast->integer == 1) || (com_outcast && com_outcast->integer == 4)) //playing outcast or dark forces
						{//Outcast inventory
							ent->client->ps.inventory[INV_LIGHTAMP_GOGGLES] = 1;
							ent->client->ps.inventory[INV_CLOAK] = 1;
							ent->client->ps.inventory[INV_SENTRY] = 1;
							ent->client->ps.inventory[INV_BARRIER] = 1;
							ent->client->ps.inventory[INV_SEEKER] = 1;
							ent->client->ps.inventory[INV_BACTA_CANISTER] = 1;
						}
						else
						{//Academy inventory
							ent->client->ps.inventory[INV_ELECTROBINOCULARS] = 1;
							ent->client->ps.inventory[INV_CLOAK] = 1;
							ent->client->ps.inventory[INV_SENTRY] = 1;
							ent->client->ps.inventory[INV_BARRIER] = 1;
							ent->client->ps.inventory[INV_SEEKER] = 1;
							ent->client->ps.inventory[INV_BACTA_CANISTER] = 1;
						}
					}
					else
					{
						if ((com_outcast && com_outcast->integer == 1) || (com_outcast && com_outcast->integer == 4)) //playing outcast or dark forces
						{//Outcast inventory
							ent->client->ps.inventory[INV_LIGHTAMP_GOGGLES] = 1;
							ent->client->ps.inventory[INV_CLOAK] = 1;
							ent->client->ps.inventory[INV_SENTRY] = 1;
							ent->client->ps.inventory[INV_BARRIER] = 1;
							ent->client->ps.inventory[INV_SEEKER] = 1;
							ent->client->ps.inventory[INV_BACTA_CANISTER] = 1;
						}
						else
						{//Academy inventory
							ent->client->ps.inventory[INV_ELECTROBINOCULARS] = 1;
							ent->client->ps.inventory[INV_CLOAK] = 1;
							ent->client->ps.inventory[INV_SENTRY] = 1;
							ent->client->ps.inventory[INV_BARRIER] = 1;
							ent->client->ps.inventory[INV_SEEKER] = 1;
							ent->client->ps.inventory[INV_BACTA_CANISTER] = 1;
						}
					}
				}
			}
			else
			{
				if (ent == player)
				{
					G_ChangePlayerModel(player, "player");
				}
				else
				{
					gi.Printf(S_COLOR_RED"G_ChangePlayerModel: cannot find NPC %s\n", newModel);
					G_ChangePlayerModel(ent, "stormtrooper"); //need a better fallback?
				}

				if (ent->client->ps.powerups[PW_GALAK_SHIELD] || ent->flags & FL_SHIELDED)
				{
					TurnBarrierOff(ent);
				}
			}
		}
	}
}

qboolean G_PlayerSpawned()
{
	if (!player
		|| !player->client
		|| player->client->pers.teamState.state != TEAM_ACTIVE
		|| level.time - player->client->pers.enterTime < 100)
	{
		//player hasn't spawned yet
		return qfalse;
	}
	return qtrue;
}

/*
===========
ClientSpawn

Called every time a client is placed fresh in the world:
after the first ClientBegin, and after each respawn
Initializes all non-persistant parts of playerState
============
*/

qboolean g_check_player_dark_side()
{
	if (player && player->client && player->client->sess.mission_objectives[LIGHTSIDE_OBJ].status == 2)
	{
		//dark side player!
		player->client->playerTeam = TEAM_FREE;
		player->client->enemyTeam = TEAM_FREE;
		if (g_saberDarkSideSaberColor->integer)
		{
			//dark side!
			//always use red
			for (int n = 0; n < MAX_BLADES; n++)
			{
				player->client->ps.saber[0].blade[n].color = player->client->ps.saber[1].blade[n].color = SABER_RED;
			}
		}
		G_SoundIndex("sound/chars/jedi2/28je2008.wav");
		G_SoundIndex("sound/chars/jedi2/28je2009.wav");
		G_SoundIndex("sound/chars/jedi2/28je2012.wav");
		return qtrue;
	}
	return qfalse;
}

extern void g_kill_box(gentity_t* ent);

qboolean ClientSpawn(gentity_t* ent, SavedGameJustLoaded_e e_saved_game_just_loaded)
{
	int index = 0;
	gclient_t* client = nullptr;
	int i = 0;
	clientInfo_t saved_ci = {};
	usercmd_t ucmd = {};
	qboolean beam_in_effect = qfalse;
	extern qboolean g_qbLoadTransition;

	index = static_cast<int>(ent - g_entities);
	client = ent->client;

	client->lastSaberTarget = nullptr;
	client->lastSaberTargetTime = 0;

	if (e_saved_game_just_loaded == eFULL && g_qbLoadTransition == qfalse) //qbFromSavedGame)
	{
		//loading up a full save game
		ent->client->pers.teamState.state = TEAM_ACTIVE;

		// increment the spawncount so the client will detect the respawn
		client->ps.persistant[PERS_SPAWN_COUNT]++;
		client->ps.persistant[PERS_TEAM] = client->sess.sessionTeam;

		client->airOutTime = level.time + 12000;

		// initialize credits if not set (default starting currency)
		if (client->ps.persistant[PERS_CREDITS] == 0 && !client->pers.shopInit)
		{
			client->ps.persistant[PERS_CREDITS] = G_Shop_StartCredits(); // default starting credits (g_shopStartCredits)
		}

		for (i = 0; i < 3; i++)
		{
			ent->client->pers.cmd_angles[i] = 0.0f;
		}

		SetClientViewAngle(ent, ent->client->ps.viewangles); //spawn_angles );

		gi.linkentity(ent);

		// run the presend to set anything else
		ClientEndFrame(ent);

		// clear entity state values
		PlayerStateToEntityState(&client->ps, &ent->s);

		// ALL OF MY RAGE... they decided it would be a great idea to treat NPC_type like a player model here,
		// which is all kinds of unbelievable. I will be having a stern talk with James later.
		if (ent->NPC_type && Q_stricmp(ent->NPC_type, "player"))
		{
			// FIXME: game doesn't like it when you pass ent->NPC_type into this func. Insert all kinds of noises here
			char bleh[MAX_SPAWN_VARS_CHARS] = {};
			Q_strncpyz(bleh, ent->NPC_type, sizeof bleh);

			// G_ChangePlayerModel re-reads the NPC file (NPC_ParseParms), which puts back that character's
			// playerTeam / enemyTeam: keep the saved ones, so a team changed in game by the playerteam / enemyteam
			// commands or a script survives the save and load (2026-10-15, as MD)
			const team_t saved_player_team = ent->client->playerTeam;
			const team_t saved_enemy_team = ent->client->enemyTeam;

			G_ChangePlayerModel(ent, bleh);

			ent->client->playerTeam = saved_player_team;
			ent->client->enemyTeam = saved_enemy_team;
		}
		else
		{
			// Rebuild the player from the saved character cvars after a full save-load.
			// This mirrors the in-game character menu workaround and refreshes model,
			// sound, saber, and weapon state that can otherwise go stale.
			//G_InitPlayerFromCvars(ent);
			G_LoadAnimFileSet(ent, ent->NPC_type);
			G_SetSkin(ent);
		}

		//setup sabers
		G_ReloadSaberData(ent);

		// On full save-load, ensure dash / speed / communicating state is clean
		Client_ResetCommunicatingDashAndSpeedState(client);
	}
	else
	{
		gentity_t* spawnPoint = nullptr;
		int persistant[MAX_PERSISTANT]{};
		clientSession_t savedSess = {};
		clientPersistant_t saved = {};
		vec3_t spawn_angles = {};
		vec3_t spawn_origin = {};
		// find a spawn point
		// do it before setting health back up, so farthest
		// ranging doesn't count this client
		// don't spawn near existing origin if possible
		spawnPoint = SelectSpawnPoint(ent->client->ps.origin, static_cast<team_t>(ent->client->ps.persistant[PERS_TEAM]), spawn_origin, spawn_angles);

		ent->client->pers.teamState.state = TEAM_ACTIVE;

		// clear everything but the persistant data
		saved = client->pers;
		savedSess = client->sess;
		for (i = 0; i < MAX_PERSISTANT; i++)
		{
			persistant[i] = client->ps.persistant[i];
		}
		//Preserve clientInfo
		memcpy(&saved_ci, &client->clientInfo, sizeof(clientInfo_t));

		memset(client, 0, sizeof * client);

		memcpy(&client->clientInfo, &saved_ci, sizeof(clientInfo_t));

		client->pers = saved;
		client->sess = savedSess;
		for (i = 0; i < MAX_PERSISTANT; i++)
		{
			client->ps.persistant[i] = persistant[i];
		}

		// increment the spawncount so the client will detect the respawn
		client->ps.persistant[PERS_SPAWN_COUNT]++;
		client->ps.persistant[PERS_TEAM] = client->sess.sessionTeam;

		client->airOutTime = level.time + 12000;

		// initialize credits if not set (default starting currency)
		if (client->ps.persistant[PERS_CREDITS] == 0 && !client->pers.shopInit)
		{
			client->ps.persistant[PERS_CREDITS] = G_Shop_StartCredits(); // default starting credits (g_shopStartCredits)
		}

		// clear entity values
		client->ps.stats[STAT_MAX_HEALTH] = client->pers.maxHealth;
		ent->s.groundEntityNum = ENTITYNUM_NONE;
		ent->client = &level.clients[index];
		ent->mass = 10;
		ent->takedamage = qtrue;
		ent->inuse = qtrue;
		SetInUse(ent);
		ent->m_iIcarusID = IIcarusInterface::ICARUS_INVALID;
		if (!ent->NPC_type)
		{
			ent->NPC_type = static_cast<char*>("player");
		}
		ent->classname = const_cast<char*>("player");
		ent->targetname = ent->script_targetname = const_cast<char*>("player");
		if (ent->client->NPC_class == CLASS_NONE)
		{
			ent->client->NPC_class = CLASS_PLAYER;
		}
		client->playerTeam = TEAM_PLAYER;
		client->enemyTeam = TEAM_ENEMY;
		ent->contents = CONTENTS_BODY;
		ent->clipmask = MASK_PLAYERSOLID;
		ent->e_DieFunc = dieF_player_die;
		ent->waterlevel = 0;
		ent->watertype = 0;
		client->ps.friction = 6;
		client->ps.gravity = g_gravity->value;
		ent->flags &= ~FL_NO_KNOCKBACK;
		client->renderInfo.lookTarget = ENTITYNUM_NONE;
		client->renderInfo.lookTargetClearTime = 0;
		client->renderInfo.lookMode = LM_ENT;

		VectorCopy(playerMins, ent->mins);
		VectorCopy(playerMaxs, ent->maxs);
		client->crouchheight = CROUCH_MAXS_2;
		client->standheight = DEFAULT_MAXS_2;

		client->ps.clientNum = index;

		// give default weapons
		//these are precached in g_items, ClearRegisteredItems()

		if (com_outcast && com_outcast->integer == 0) //playing academy
		{ //starts as a jedi
			BG_SetOnlyWeapon(&client->ps, WP_MELEE);

			client->ps.inventory[INV_ELECTROBINOCULARS] = 1;
			client->ps.inventory[INV_BACTA_CANISTER] = 1;
			client->ps.inventory[INV_CLOAK] = 1;
		}
		else if ((com_outcast && com_outcast->integer == 1) || (com_outcast && com_outcast->integer == 4)) //playing outcast
		{// starts as a gunner
			BG_SetOnlyWeapon(&client->ps, WP_MELEE);
			client->ps.stats[STAT_WEAPONS] |= 1 << WP_BRYAR_PISTOL;
			client->ps.stats[STAT_WEAPONS] |= 1 << WP_STUN_BATON;

			client->ps.inventory[INV_SENTRY] = 1;
			client->ps.inventory[INV_BARRIER] = 1;
			client->ps.inventory[INV_CLOAK] = 1;
			client->ps.inventory[INV_SEEKER] = 1;
		}
		else
		{// all the other mods
			BG_SetOnlyWeapon(&client->ps, WP_MELEE);

			client->ps.inventory[INV_ELECTROBINOCULARS] = 1;
			client->ps.inventory[INV_BACTA_CANISTER] = 1;
			client->ps.inventory[INV_SEEKER] = 2;
			client->ps.inventory[INV_SENTRY] = 1;
			client->ps.inventory[INV_CLOAK] = 1;
			client->ps.inventory[INV_BARRIER] = 1;
		}

		// give EITHER the saber or the stun baton..never both
		if (spawnPoint->spawnflags & 32) // STUN_BATON
		{
			client->ps.stats[STAT_WEAPONS] |= 1 << WP_STUN_BATON;
			client->ps.weapon = WP_STUN_BATON;
		}
		else
		{
			// give the saber because most test maps will not have the STUN BATON flag set
			client->ps.stats[STAT_WEAPONS] |= 1 << WP_SABER; //this is precached in SP_info_player_deathmatch
			client->ps.weapon = WP_SABER;
		}
		// force the base weapon up
		client->ps.weaponstate = WEAPON_READY;

		for (i = FIRST_WEAPON; i < MAX_PLAYER_WEAPONS; i++) // don't give ammo for explosives
		{
			if (playerUsableWeapons[i] && BG_HasWeapon(&client->ps, i))
			{
				//if starting with this weapon, gimme max ammo for it
				client->ps.ammo[weaponData[i].ammoIndex] = ammoData[weaponData[i].ammoIndex].max;
			}
		}

		if (e_saved_game_just_loaded == eNO)
		{
			//FIXME: get player's info from NPCs.cfg
			client->ps.dualSabers = qfalse;
			WP_SaberParseParms(g_saber->string, &client->ps.saber[0]); //get saber info

			client->ps.saberStylesKnown |= 1 << gi.Cvar_VariableIntegerValue("g_fighting_style");

			WP_InitForcePowers(ent); //Initialize force powers
		}
		else
		{
			//autoload, will be taken care of below
		}

		ent->health = client->ps.stats[STAT_HEALTH] = client->ps.stats[STAT_MAX_HEALTH];
		ent->client->dismemberProbHead = 90;
		ent->client->dismemberProbArms = 95;
		ent->client->dismemberProbHands = 20;
		ent->client->dismemberProbWaist = 90;
		ent->client->dismemberProbLegs = 90;

		ent->client->ps.batteryCharge = 2500;
		ent->client->ps.cloakFuel = 100;
		ent->client->ps.blockPoints = 100;
		ent->client->ps.jetpackFuel = 100;
		ent->client->ps.sprintFuel = 100;
		ent->client->ps.BarrierFuel = 100;

		ent->reloadTime = 0;
		ent->client->ps.muzzleOverheatTime = 0;

		VectorCopy(spawn_origin, client->ps.origin);
		VectorCopy(spawn_origin, ent->currentOrigin);

		// the respawned flag will be cleared after the attack and jump keys come up
		client->ps.pm_flags |= PMF_RESPAWNED;

		SetClientViewAngle(ent, spawn_angles);

		g_kill_box(ent);
		gi.linkentity(ent);

		// don't allow full run speed for a bit
		client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
		client->ps.pm_time = 100;

		client->respawnTime = level.time;
		client->latched_buttons = 0;

		// set default animations
		client->ps.torsoAnim = BOTH_STAND2;
		client->ps.legsAnim = BOTH_STAND2;

		//clear IK grabbing stuff
		client->ps.heldClient = client->ps.heldByClient = ENTITYNUM_NONE;
		client->ps.saberLockEnemy = ENTITYNUM_NONE; //duh, don't think i'm locking with myself

		// restore some player data
		//
		Player_RestoreFromPrevLevel(ent);

		//FIXME: put this BEFORE the Player_RestoreFromPrevLevel check above?
		if (e_saved_game_just_loaded == eNO)
		{
			//fresh start
			if (!(spawnPoint->spawnflags & 1)) // not KEEP_PREV
			{
				//then restore health and armor
				ent->health = client->ps.stats[STAT_ARMOR] = client->ps.stats[STAT_HEALTH] = client->ps.stats[STAT_MAX_HEALTH];
				ent->client->ps.forcePower = ent->client->ps.forcePowerMax;
				ent->client->ps.cloakFuel = 100;
				ent->client->ps.blockPoints = 100;
				ent->client->ps.jetpackFuel = 100;
				ent->client->ps.sprintFuel = 100;
				ent->client->ps.BarrierFuel = 100;

				ent->reloadTime = 0;
				ent->client->ps.muzzleOverheatTime = 0;
			}
			G_InitPlayerFromCvars(ent);

			// Reset communicating / dash / speed-related state on full save-load
			Client_ResetCommunicatingDashAndSpeedState(client);
		}
		else
		{
			//autoload
			if (ent->NPC_type && Q_stricmp(ent->NPC_type, "player"))
			{
				// FIXME: game doesn't like it when you pass ent->NPC_type into this func. Insert all kinds of noises here
				char bleh[MAX_SPAWN_VARS_CHARS] = {};
				Q_strncpyz(bleh, ent->NPC_type, sizeof bleh);

				G_ChangePlayerModel(ent, bleh);
			}
			else
			{
				G_LoadAnimFileSet(ent, ent->NPC_type);
				G_SetSkin(ent);
			}
			G_ReloadSaberData(ent);

			// Reset communicating / dash / speed-related state on full save-load
			Client_ResetCommunicatingDashAndSpeedState(client);
		}

		//NEVER start a map with either of your sabers or blades on...
		ent->client->ps.SaberDeactivate();
		// run a client frame to drop exactly to the floor,
		// initialize animations and other things
		client->ps.commandTime = level.time - 100;
		ucmd = client->pers.lastCommand;
		ucmd.serverTime = level.time;
		VectorCopyM(client->pers.cmd_angles, ucmd.angles);
		ucmd.weapon = client->ps.weapon;
		// client think calls Pmove which sets the client->ps.weapon to ucmd.weapon, so ...
		ent->client->ps.groundEntityNum = ENTITYNUM_NONE;
		ClientThink(ent - g_entities, &ucmd);

		// run the presend to set anything else
		ClientEndFrame(ent);

		// clear entity state values
		PlayerStateToEntityState(&client->ps, &ent->s);

		//ICARUS include
		Quake3Game()->FreeEntity(ent);
		Quake3Game()->InitEntity(ent);

		// Make sure no Sequencer exists then Get a new one.
		IIcarusInterface::GetIcarus()->DeleteIcarusID(ent->m_iIcarusID);
		ent->m_iIcarusID = IIcarusInterface::GetIcarus()->GetIcarusID(ent->s.number);

		if (spawnPoint->spawnflags & 64) //NOWEAPON
		{
			//player starts with absolutely no weapons
			BG_SetOnlyWeapon(&ent->client->ps, WP_NONE);
			ent->client->ps.ammo[weaponData[WP_NONE].ammoIndex] = 32000;
			ent->client->ps.weapon = WP_NONE;
			ent->client->ps.weaponstate = WEAPON_READY;
			ent->client->ps.dualSabers = qfalse;
		}

		if (ent->client->ps.stats[STAT_WEAPONS] & 1 << WP_SABER)
		{
			//set up so has lightsaber
			wp_saber_init_blade_data(ent);
			if ((ent->weaponModel[0] <= 0 || ent->weaponModel[1] <= 0 && ent->client->ps.dualSabers)
				//one or both of the saber models is not initialized
				&& ent->client->ps.weapon == WP_SABER) //current weapon is saber
			{
				//add the proper models
				WP_SaberAddG2SaberModels(ent);
				G_RemoveHolsterModels(ent);
			}
		}
		if (ent->weaponModel[0] == -1 && ent->client->ps.weapon != WP_NONE)
		{
			if (ent->client->ps.weapon == WP_EMPLACED_GUN && !(ent->client->ps.eFlags & EF_LOCKED_TO_WEAPON))
			{
				G_CreateG2AttachedWeaponModel(ent, "models/map_objects/hoth/eweb_model.glm", ent->handRBolt, 0);
			}
			else if (ent->client->ps.weapon == WP_DROIDEKA)
			{
				G_CreateG2AttachedWeaponModel(ent, weaponData[ent->client->ps.weapon].weaponMdl, ent->handRBolt, 0);
				G_CreateG2AttachedWeaponModel(ent, weaponData[ent->client->ps.weapon].weaponMdl, ent->handLBolt, 1);
			}
			else
			{
				G_CreateG2AttachedWeaponModel(ent, weaponData[ent->client->ps.weapon].weaponMdl, ent->handRBolt, 0);
			}
			//holster sabers
			wp_saber_add_holstered_g2_saber_models(ent);
		}

		{
			// fire the targets of the spawn point
			G_UseTargets(spawnPoint, ent);
			//Designers needed them to fire off target2's as well... this is kind of messy
			G_UseTargets2(spawnPoint, ent, spawnPoint->target2);
		}
	}

	client->pers.enterTime = level.time; //needed mainly to stop the weapon switch to WP_NONE that happens on loads
	ent->max_health = client->ps.stats[STAT_MAX_HEALTH];

	if (e_saved_game_just_loaded == eNO)
	{
		//on map transitions, Ghoul2 frame gets reset to zero, restart our anim
		NPC_SetAnim(ent, SETANIM_LEGS, ent->client->ps.legsAnim, SETANIM_FLAG_NORMAL | SETANIM_FLAG_RESTART);
		NPC_SetAnim(ent, SETANIM_TORSO, ent->client->ps.torsoAnim, SETANIM_FLAG_NORMAL | SETANIM_FLAG_RESTART);
	}

	if (ent->s.number == 0)
	{
		//player
		g_check_player_dark_side();
	}

	if (ent->client->ps.stats[STAT_WEAPONS] & 1 << WP_SABER
		&& !ent->client->ps.saberStylesKnown)
	{
		//um, if you have a saber, you need at least 1 style to use it with...
		ent->client->ps.saberStylesKnown |= 1 << SS_MEDIUM;
	}

	Player_CheckBurn(ent);
	Player_CheckFreeze(ent);
	TurnBarrierOff(ent);

	return beam_in_effect;
}

/*
===========
ClientDisconnect

Called when a player drops from the server.
Will not be called between levels.
============
*/
void ClientDisconnect(const int clientNum)
{
	gentity_t* ent = g_entities + clientNum;
	if (!ent->client)
	{
		return;
	}

	gi.unlinkentity(ent);
	ent->s.modelindex = 0;
	ent->inuse = qfalse;
	ClearInUse(ent);
	ent->classname = "disconnected";
	ent->client->pers.connected = CON_DISCONNECTED;
	ent->client->ps.persistant[PERS_TEAM] = TEAM_FREE;
	if (ent->client->hook)
	{
		// free it!
		Weapon_HookFree(ent->client->hook);
	}
	if (ent->client->stun)
	{
		// free it!
		Weapon_StunFree(ent->client->stun);
	}

	gi.SetConfigstring(CS_PLAYERS + clientNum, "");

	IIcarusInterface::GetIcarus()->DeleteIcarusID(ent->m_iIcarusID);
}