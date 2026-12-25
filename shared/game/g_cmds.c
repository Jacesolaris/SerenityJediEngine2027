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

/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///
///																																///
///																																///
///													SERENITY JEDI ENGINE														///
///										          LIGHTSABER COMBAT SYSTEM													    ///
///																																///
///						      System designed by Serenity and modded by JaceSolaris. (c) 2026 SJE   		                    ///
///								    https://www.moddb.com/mods/serenityjediengine-20											///
///																																///
/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///

#include "game/g_local.h"
#ifdef SP_GAME
#include "game/objectives.h"
#include "game/wp_saber.h"
#include "game/g_vehicles.h"
#include "game/g_functions.h"
#else
#include "game/bg_saga.h"

#include "ui/menudef.h"			// for the voice chats
#include "game/teams.h"
#endif
#include "game/g_pazaak.h"
#ifdef SP_GAME
#include "cgame/cg_local.h"
#include "game/b_local.h"
#include "game/bg_modelanims.h" // SJE 2026-12-03: Vader models' taunt

extern bool in_camera;
extern stringID_table_t SaberStyleTable[];
extern cvar_t* com_outcast;

extern void ForceHeal(gentity_t* self);
extern void ForceGripAdvanced(gentity_t* self);
extern void ForceGripBasic(gentity_t* self);
extern void ForceTelepathy(gentity_t* self);
extern void ForceRage(gentity_t* self);
extern void ForceProtect(gentity_t* self);
extern void ForceAbsorb(gentity_t* self);
extern void ForceSeeing(gentity_t* self);
extern void G_StartMatrixEffect(const gentity_t* ent, int me_flags = 0, int length = 1000, float time_scale = 0.0f, int spin_time = 0);
extern void ItemUse_Bacta(gentity_t* ent);
extern gentity_t* G_GetSelfForPlayerCmd();
extern void ForceStasis(gentity_t* self);
extern void ForceDarkStasis(gentity_t* self);
extern void ForceProjection(gentity_t* self);
extern void ForceDestruction(gentity_t* self);
extern void ItemUse_UseCloak(gentity_t* ent);
extern void ItemUse_Barrier(gentity_t* ent);
extern void ItemUse_Barrier_with_saber(gentity_t* ent);
extern void ItemUse_Jetpack(const gentity_t* ent);
extern qboolean PM_SaberInAttack(int move);
extern cvar_t* g_sex;
extern qboolean Q3_TaskIDPending(const gentity_t* ent, taskID_t taskType);
extern void G_SpeechEvent(const gentity_t* self, int event);
extern void G_AddVoiceEvent(const gentity_t* self, int event, int speak_debounce_time);
extern qboolean PM_WalkingAnim(int anim);
extern qboolean PM_RunningAnim(int anim);
extern qboolean BG_IsAlreadyinTauntAnim(int anim);
extern cvar_t* g_sex;
extern void G_PilotXWing(gentity_t* ent);
extern void G_DriveATST(gentity_t* pEnt, gentity_t* atst);
extern qboolean IsHoldingReloadableGun(const gentity_t* ent);
extern void WP_ReloadGun(gentity_t* ent);
extern void RemoveBarrier(gentity_t* ent);
extern void CancelReload(gentity_t* ent);
extern Vehicle_t* G_IsRidingVehicle(const gentity_t* pEnt);
extern void TurnBarrierOff(gentity_t* ent);
extern qboolean PM_InKataAnim(const int anim);
extern void ForceRepulse(gentity_t* self);
extern void ForceGrasp(gentity_t* self);
extern void ForceFear(gentity_t* self);
extern void ForceLightningStrike(gentity_t* self);
extern void ForceDeadlySight(gentity_t* self);
extern void ForceBlast(gentity_t* self);
extern void ForceInsanity(gentity_t* self);
extern void ForceBlinding(gentity_t* self);
extern cvar_t* g_noIgniteTwirl;
extern qboolean IsSurrendering(const gentity_t* self);

/*
==================
CheatsOk
==================
*/
static qboolean CheatsOk(const gentity_t* ent)
{
	if (!g_cheats->integer)
	{
		gi.SendServerCommand(ent - g_entities, "print \"Cheats are not enabled on this server.\n\"");
		return qfalse;
	}
	if (ent->health <= 0)
	{
		gi.SendServerCommand(ent - g_entities, "print \"You must be alive to use this command.\n\"");
		return qfalse;
	}
	return qtrue;
#else
#include "game/anims.h"
#include "game/bg_weapons.h"

extern qboolean in_camera;
//rww - for getting bot commands...
int AcceptBotCommand(const char* cmd, const gentity_t* pl);
//end rww

void WP_SetSaber(int entNum, saberInfo_t* sabers, int saberNum, const char* saber_name);

void Cmd_NPC_f(gentity_t* ent);
void Cmd_AdminNPC_f(gentity_t* ent);
void SetTeamQuick(const gentity_t* ent, const int team, const qboolean doBegin);
extern void G_SetTauntAnim(gentity_t* ent, int taunt);

extern vmCvar_t d_saberStanceDebug;

extern qboolean WP_SaberCanTurnOffSomeBlades(const saberInfo_t* saber);

typedef enum
{
	TAUNT_TAUNT = 0,
	TAUNT_BOW,
	TAUNT_MEDITATE,
	TAUNT_FLOURISH,
	TAUNT_GLOAT,
	TAUNT_SURRENDER,
	TAUNT_RELOAD
} tauntTypes_t;

const gbuyable_t bg_buylist[] =
{
	// text				giTag				giType			quantity    price	wc
	{ "melee", WP_MELEE, IT_WEAPON, 0, 0, WC_MELEE }, // weaponless
	{ "pistol", WP_BRYAR_PISTOL, IT_WEAPON, 0, 2, WC_PISTOL }, // pistol
	{ "blaster", WP_BLASTER, IT_WEAPON, 350, 2, WC_RIFLE }, // rifle
	{ "disruptor", WP_DISRUPTOR, IT_WEAPON, 300, 2, WC_RIFLE }, // sniper rifle
	{ "bowcaster", WP_BOWCASTER, IT_WEAPON, 350, 2, WC_RIFLE }, // rifle
	{ "repeater", WP_REPEATER, IT_WEAPON, 350, 2, WC_RIFLE }, // auto rifle
	{ "electro", WP_DEMP2, IT_WEAPON, 350, 2, WC_RIFLE }, // electro gun
	{ "flechette", WP_FLECHETTE, IT_WEAPON, 350, 2, WC_RIFLE }, // shotgun
	{ "launcher", WP_ROCKET_LAUNCHER, IT_WEAPON, 3, 2, WC_HEAVY }, // rocket
	{ "concussion", WP_CONCUSSION, IT_WEAPON, 300, 2, WC_HEAVY }, // mega rifle
	{ "droideka", WP_DROIDEKA, IT_WEAPON, 350, 2, WC_RIFLE }, // the droideka's arm blasters
	{ "z6rotarycannon", WP_Z6_ROTARY_CANNON, IT_WEAPON, 350, 2, WC_RIFLE }, // the Z-6 rotary cannon (from MovieDuels)

	{ "energy", AMMO_BLASTER, IT_AMMO, 999, 0, WC_AMMO },
	{ "powercells", AMMO_POWERCELL, IT_AMMO, 999, 0, WC_AMMO },
	{ "bolts", AMMO_METAL_BOLTS, IT_AMMO, 999, 0, WC_AMMO },
	{ "rockets", AMMO_ROCKETS, IT_AMMO, 3, 0, WC_AMMO },
	{ "thermal", AMMO_THERMAL, IT_AMMO, 3, 0, WC_GRENADE },
	{ "mine", AMMO_TRIPMINE, IT_AMMO, 3, 0, WC_GRENADE },
	{ "detpack", AMMO_DETPACK, IT_AMMO, 3, 0, WC_GRENADE },
	{ "ammo", AMMO_NONE, IT_AMMO, 0, 0, WC_AMMO },

	{ "health", 4, IT_HEALTH, 25, 5, WC_ARMOR }, // heath boost
	{ "shield", 2, IT_ARMOR, 50, 5, WC_ARMOR }, // armor

	{ "binoculars", HI_BINOCULARS, IT_HOLDABLE, 1, 2, WC_ITEM }, // binoculars!
	{ "jetpack", HI_JETPACK, IT_HOLDABLE, 1, 5, WC_ITEM }, // jetpack!
	{ "cloak", HI_CLOAK, IT_HOLDABLE, 1, 3, WC_ITEM }, // cloak pack!
	{ "bacta", HI_MEDPAC_BIG, IT_HOLDABLE, 1, 2, WC_ITEM }, // portable health
	{ "Flamethrower", HI_FLAMETHROWER, IT_HOLDABLE, 1, 5, WC_ITEM }, // Flamethrower
	{ "sentry", HI_SENTRY_GUN, IT_HOLDABLE, 1, 2, WC_DEPLOY }, // sentry
	{ "seeker", HI_SEEKER, IT_HOLDABLE, 1, 2, WC_DEPLOY }, // seeker drone
	{ "barrier", HI_SHIELD, IT_HOLDABLE, 1, 2, WC_DEPLOY }, // shield barrier
	{ "Sphereshield", HI_SPHERESHIELD, IT_HOLDABLE, 1, 2, WC_DEPLOY }, // shield barrier
	// end of list marker
	{ NULL }
};

/*
==================
DeathmatchScoreboardMessage

==================
*/
void DeathmatchScoreboardMessage(const gentity_t* ent)
{
	char string[1400] = { 0 };
	int i = 0;
	int accuracy = 0;

	// send the latest information on all clients
	string[0] = 0;
	int stringlength = 0;

	int num_sorted = level.numConnectedClients;

	if (num_sorted > MAX_CLIENT_SCORE_SEND)
	{
		num_sorted = MAX_CLIENT_SCORE_SEND;
	}

	for (i = 0; i < num_sorted; i++)
	{
		const int score_flags = 0;
		char entry[1024] = { 0 };
		int ping = 0;

		const gclient_t* cl = &level.clients[level.sortedClients[i]];

		if (cl->pers.connected == CON_CONNECTING)
		{
			ping = -1;
		}
		else if (g_entities[cl->ps.clientNum].r.svFlags & SVF_BOT)
		{
			//make fake pings for bots.
			ping = Q_irand(40, 75);
		}
		else
		{
			ping = cl->ps.ping < 999 ? cl->ps.ping : 999;
		}

		if (cl->accuracy_shots)
		{
			accuracy = cl->accuracy_hits * 100 / cl->accuracy_shots;
		}
		else
		{
			accuracy = 0;
		}
		const int perfect = cl->ps.persistant[PERS_RANK] == 0 && cl->ps.persistant[PERS_KILLED] == 0 ? 1 : 0;

		Com_sprintf(entry, sizeof entry,
			" %i %i %i %i %i %i %i %i %i %i %i %i %i %i", level.sortedClients[i],
			cl->ps.persistant[PERS_SCORE], ping, (level.time - cl->pers.enterTime) / 60000,
			score_flags, g_entities[level.sortedClients[i]].s.powerups, accuracy,
			cl->ps.persistant[PERS_IMPRESSIVE_COUNT],
			cl->ps.persistant[PERS_EXCELLENT_COUNT],
			cl->ps.persistant[PERS_GAUNTLET_FRAG_COUNT],
			cl->ps.persistant[PERS_DEFEND_COUNT],
			cl->ps.persistant[PERS_ASSIST_COUNT],
			perfect,
			cl->ps.persistant[PERS_CAPTURES]);
		const int j = strlen(entry);
		if (stringlength + j > 1022)
			break;
		strcpy(string + stringlength, entry);
		stringlength += j;
	}

	//still want to know the total # of clients
	i = level.numConnectedClients;

	trap->SendServerCommand(ent - g_entities, va("scores %i %i %i%s", i,
		level.teamScores[TEAM_RED], level.teamScores[TEAM_BLUE],
		string));
}

/*
==================
Cmd_Score_f

Request current scoreboard information
==================
*/
void Cmd_Score_f(const gentity_t* ent)
{
	DeathmatchScoreboardMessage(ent);
#endif
}

/*
==================
ConcatArgs
==================
*/
char* ConcatArgs(const int start)
{
	static char line[MAX_STRING_CHARS];

	int len = 0;
	const int c = SHR_Argc();
	for (int i = start; i < c; i++)
	{
#ifdef SP_GAME
		const char* arg = gi.argv(i);
#else
		char arg[MAX_STRING_CHARS] = { 0 };
		trap->Argv(i, arg, sizeof arg);
#endif
		const int tlen = strlen(arg);
		if (len + tlen >= MAX_STRING_CHARS - 1)
		{
			break;
		}
		memcpy(line + len, arg, tlen);
		len += tlen;
		if (i != c - 1)
		{
			line[len] = ' ';
			len++;
		}
	}

	line[len] = 0;

	return line;
}

#ifdef SP_GAME
/*
==================
SanitizeString

Remove case and control characters
==================
*/
static void SanitizeString(char* in, char* out)
{
	while (*in)
	{
		if (*in == 94)
		{
			in += 2; // skip color code
			continue;
		}
		if (*in < 32)
		{
			in++;
			continue;
		}
		*out++ = tolower(*in++);
	}

	*out = 0;
}

/*
==================
clientNumberFromString

Returns a player number for either a number or name string
Returns -1 if invalid
==================
*/
static int clientNumberFromString(const gentity_t* to, char* s)
{
	gclient_t* cl = nullptr;
	int idnum = 0;
	char s2[MAX_STRING_CHARS] = {};

	// numeric values are just slot numbers
	if (s[0] >= '0' && s[0] <= '9')
	{
		idnum = atoi(s);
		if (idnum < 0 || idnum >= level.maxclients)
		{
			gi.SendServerCommand(to - g_entities, "print \"Bad client slot: %i\n\"", idnum);
			return -1;
		}

		cl = &level.clients[idnum];
		if (cl->pers.connected != CON_CONNECTED)
		{
			gi.SendServerCommand(to - g_entities, "print \"Client %i is not active\n\"", idnum);
			return -1;
		}
		return idnum;
	}

	// check for a name match
	SanitizeString(s, s2);
	for (idnum = 0, cl = level.clients; idnum < level.maxclients; idnum++, cl++)
	{
		char n2[MAX_STRING_CHARS] = {};
		if (cl->pers.connected != CON_CONNECTED)
		{
			continue;
		}
		SanitizeString(cl->pers.netname, n2);
		if (strcmp(n2, s2) == 0)
		{
			return idnum;
		}
	}

	gi.SendServerCommand(to - g_entities, "print \"User %s is not on the server\n\"", s);
	return -1;
}

extern qboolean HeIsJedi(const gentity_t* ent);
#else
/*
==================
StringIsInteger
==================
*/
qboolean StringIsInteger(const char* s)
{
	int i = 0, len = 0;
	qboolean found_digit = qfalse;

	for (i = 0, len = strlen(s); i < len; i++)
	{
		if (!isdigit(s[i]))
			return qfalse;

		found_digit = qtrue;
	}

	return found_digit;
}

/*
==================
clientNumberFromString

Returns a player number for either a number or name string
Returns -1 if invalid
==================
*/
static int clientNumberFromString(const gentity_t* to, const char* s, const qboolean allowconnecting)
{
	gclient_t* cl = NULL;
	int idnum = 0;
	char s2[MAX_NETNAME] = { 0 };

	if (StringIsInteger(s))
	{
		// numeric values could be slot numbers
		idnum = atoi(s);
		if (idnum >= 0 && idnum < level.maxclients)
		{
			cl = &level.clients[idnum];
			if (cl->pers.connected == CON_CONNECTED)
				return idnum;
			if (allowconnecting && cl->pers.connected == CON_CONNECTING)
				return idnum;
		}
	}

	Q_strncpyz(s2, s, sizeof s2);
	Q_StripColor(s2);

	for (idnum = 0, cl = level.clients; idnum < level.maxclients; idnum++, cl++)
	{
		// check for a name match
		if (cl->pers.connected != CON_CONNECTED)
			if (!allowconnecting || cl->pers.connected < CON_CONNECTING)
				continue;

		if (!Q_stricmp(cl->pers.netname_nocolor, s2))
			return idnum;
	}

	trap->SendServerCommand(to - g_entities, va("print \"User %s is not on the server\n\"", s));
	return -1;
}

static void SanitizeString2(char* in, char* out)
{
	int i = 0;
	int r = 0;

	while (in[i])
	{
		if (i >= MAX_NAME_LENGTH - 1)
		{ //the ui truncates the name here..
			break;
		}

		if (in[i] == '^')
		{
			if (in[i + 1] >= 48 && //'0'
				in[i + 1] <= 57) //'9'
			{ //only skip it if there's a number after it for the color
				i += 2;
				continue;
			}
			else
			{ //just skip the ^
				i++;
				continue;
			}
		}

		if (in[i] < 32)
		{
			i++;
			continue;
		}

		out[r] = tolower(in[i]);
		r++;
		i++;
	}
	out[r] = 0;
}

static int G_ClientNumberFromStrippedSubstring(const char* name)
{
	char		s2[MAX_STRING_CHARS] = { 0 };
	char		n2[MAX_STRING_CHARS] = { 0 };
	int			i = 0, match = -1;
	gclient_t* cl = NULL;

	// check for a name match
	SanitizeString2((char*)name, s2);

	for (i = 0; i < level.numConnectedClients; i++)
	{
		cl = &level.clients[level.sortedClients[i]];
		SanitizeString2(cl->pers.netname, n2);
		if (strstr(n2, s2))
		{
			if (match != -1)
			{ //found more than one match
				return -2;
			}
			match = level.sortedClients[i];
		}
	}

	return match;
}

static int G_ClientNumberFromArg(char* name)
{
	int client_id = 0;
	char* cp = NULL;

	cp = name;
	while (*cp)
	{
		if (*cp >= '0' && *cp <= '9') cp++;
		else
		{
			client_id = -1; //mark as alphanumeric
			break;
		}
	}

	if (client_id == 0)
	{ // arg is assumed to be client number
		client_id = atoi(name);
	}
	// arg is client name
	if (client_id == -1)
	{
		client_id = G_ClientNumberFromStrippedSubstring(name);
	}
	return client_id;
}
#endif

/*
==================
Cmd_Give_f

Give items to a client
==================
*/
static void G_Give(gentity_t* ent, const char* name, const char* args, const int argc)
{
#ifdef SP_GAME
	qboolean give_all = qfalse;
#else
	int i = 0;
	qboolean give_all = qfalse;
	trace_t trace = { 0 };
#endif

	if (!Q_stricmp(name, "all"))
		give_all = qtrue;

#ifndef SP_GAME
	if (give_all)
	{
		for (i = 0; i < HI_NUM_HOLDABLE; i++)
			ent->client->ps.stats[STAT_HOLDABLE_ITEMS] |= 1 << i;
	}
#endif

	if (give_all || !Q_stricmp(name, "health"))
	{
		if (argc == 3)
			ent->health = Com_Clampi(1, ent->client->ps.stats[STAT_MAX_HEALTH], atoi(args));
#ifdef SP_GAME
		else
			ent->health = ent->client->ps.stats[STAT_MAX_HEALTH];
		if (!give_all)
			return;
	}

	if (give_all || Q_stricmp(name, "inventory") == 0)
	{
		// Huh?  Was doing a INV_MAX+1 which was wrong because then you'd actually have every inventory item including INV_MAX
		ent->client->ps.stats[STAT_ITEMS] = (1 << INV_MAX) - (1 << INV_ELECTROBINOCULARS);

		if ((com_outcast && com_outcast->integer == 1) || (com_outcast && com_outcast->integer == 4)) //playing outcast
		{
			ent->client->ps.inventory[INV_LIGHTAMP_GOGGLES] = 1;
		}
		else
		{
			ent->client->ps.inventory[INV_ELECTROBINOCULARS] = 1;
		}
		ent->client->ps.inventory[INV_BACTA_CANISTER] = 5;
		ent->client->ps.inventory[INV_GOODIE_KEY] = 5;
		ent->client->ps.inventory[INV_SECURITY_KEY] = 5;

		if (HeIsJedi(ent))
		{// jedi inventory
			ent->client->ps.inventory[INV_CLOAK] = 1;
			ent->client->ps.inventory[INV_SEEKER] = 1;
		}
		if (!HeIsJedi(ent))
		{//Gunner inventory
			if ((com_outcast && com_outcast->integer == 1) || (com_outcast && com_outcast->integer == 4)) //playing outcast / dark forces
			{//Outcast inventory
				ent->client->ps.inventory[INV_CLOAK] = 1;
			}
			else
			{//Academy inventory
				ent->client->ps.inventory[INV_CLOAK] = 0;
			}
			if (ent->client->NPC_class == CLASS_DROIDEKA)
			{
				BG_SetOnlyWeapon(&ent->client->ps, WP_DROIDEKA);

				ent->client->ps.inventory[INV_BARRIER] = 1;
				//Remove these if he has them when changing model to decca
				ent->client->ps.inventory[INV_CLOAK] = 0;
				ent->client->ps.inventory[INV_SEEKER] = 0;
				ent->client->ps.inventory[INV_ELECTROBINOCULARS] = 0;
				ent->client->ps.inventory[INV_LIGHTAMP_GOGGLES] = 0;
				ent->client->ps.inventory[INV_BACTA_CANISTER] = 0;
				ent->client->ps.inventory[INV_SENTRY] = 0;
			}
			else
			{
				ent->client->ps.inventory[INV_BARRIER] = 1;
				ent->client->ps.inventory[INV_SENTRY] = 1;
				ent->client->ps.inventory[INV_SEEKER] = 1;
			}
		}

		if (!give_all)
		{
			return;
		}
	}

	if (give_all || Q_stricmp(name, "security") == 0)
	{
		// Huh?  Was doing a INV_MAX+1 which was wrong because then you'd actually have every inventory item including INV_MAX
		ent->client->ps.stats[STAT_ITEMS] = (1 << INV_MAX) - (1 << INV_ELECTROBINOCULARS);

		ent->client->ps.inventory[INV_GOODIE_KEY] = 1;
		ent->client->ps.inventory[INV_SECURITY_KEY] = 1;

		if (!give_all)
		{
			return;
		}
#else
		else
		{
			if (level.gametype == GT_SIEGE && ent->client->siegeClass != -1)
				ent->health = bgSiegeClasses[ent->client->siegeClass].maxhealth;
			else
				ent->health = ent->client->ps.stats[STAT_MAX_HEALTH];
		}
		if (!give_all)
			return;
#endif
	}

	if (give_all || !Q_stricmp(name, "armor") || !Q_stricmp(name, "shield"))
	{
		if (argc == 3)
			ent->client->ps.stats[STAT_ARMOR] = Com_Clampi(0, ent->client->ps.stats[STAT_MAX_HEALTH], atoi(args));
#ifndef SP_GAME
		else
		{
			if (level.gametype == GT_SIEGE && ent->client->siegeClass != -1)
				ent->client->ps.stats[STAT_ARMOR] = bgSiegeClasses[ent->client->siegeClass].maxarmor;
#endif
		else
			ent->client->ps.stats[STAT_ARMOR] = ent->client->ps.stats[STAT_MAX_HEALTH];

		if (ent->client->ps.stats[STAT_ARMOR] > 0)
			ent->client->ps.powerups[PW_BATTLESUIT] = Q3_INFINITE;
		else
			ent->client->ps.powerups[PW_BATTLESUIT] = 0;
#ifndef SP_GAME
		}
#endif

		if (!give_all)
			return;
	}

	if (give_all || !Q_stricmp(name, "force"))
	{
		if (argc == 3)
			ent->client->ps.SHR_forcePower = Com_Clampi(0, ent->client->ps.SHR_forcePowerMax, atoi(args));
		else
			ent->client->ps.SHR_forcePower = ent->client->ps.SHR_forcePowerMax;

		if (!give_all)
			return;
	}

	if (give_all || !Q_stricmp(name, "weapons"))
	{
#ifdef SP_GAME
		ent->client->ps.stats[STAT_WEAPONS] = (1 << MAX_PLAYER_WEAPONS) - (1 << WP_NONE);
		BG_GiveWeapon(&ent->client->ps, WP_Z6_ROTARY_CANNON);
		if (!give_all)
			return;
	}
#else
		BG_ClearWeapons(ent->client->ps.stats);
		for (int w = WP_NONE; w <= LAST_USEABLE_WEAPON; w++)
		{
			BG_GiveWeapon(ent->client->ps.stats, w);
		}
		BG_TakeWeapon(ent->client->ps.stats, WP_DROIDEKA); // the droideka's arm blasters are for droidekas only
		G_AddEvent(ent, EV_WEAPINVCHANGE, ent->client->ps.stats[STAT_WEAPONS]);
		if (!give_all)
			return;
	}
	if (give_all || Q_stricmp(name, "inventory") == 0)
	{
		for (i = 0; i < HI_NUM_HOLDABLE; i++)
		{
			ent->client->ps.stats[STAT_HOLDABLE_ITEMS] |= 1 << i;
		}
	}
#endif

	if (!give_all && !Q_stricmp(name, "weaponnum"))
	{
#ifdef SP_GAME
		BG_GiveWeapon(&ent->client->ps, atoi(args));
#else
		const int w = atoi(args);

		if (w > WP_NONE && w < WP_NUM_WEAPONS)
		{
			BG_GiveWeapon(ent->client->ps.stats, w);
		}
		G_AddEvent(ent, EV_WEAPINVCHANGE, ent->client->ps.stats[STAT_WEAPONS]);
#endif
		return;
	}

	if (give_all || !Q_stricmp(name, "ammo"))
	{
		int num = 500;
#ifdef SP_GAME
		if (argc == 3)
			num = Com_Clampi(-1, 500, atoi(args));
		for (int i = AMMO_BLASTER; i < AMMO_MAX; i++)
			ent->client->ps.ammo[i] = num != -1 ? num : ammoData[i].max;
		if (!give_all)
			return;
	}

	if (give_all || !Q_stricmp(name, "batteries"))
	{
		if (argc == 3)
			ent->client->ps.batteryCharge = Com_Clampi(0, MAX_BATTERIES, atoi(args));
		else
			ent->client->ps.batteryCharge = MAX_BATTERIES;

		if (!give_all)
			return;
	}

	// spawn a specific item right on the player
	if (!give_all)
	{
		trace_t trace;
		gitem_t* it = FindItem(args);
		if (!it)
		{
			it = FindItem(name);
			if (!it)
			{
				gi.SendServerCommand(ent - g_entities, "print \"unknown item\n\"");
				return;
			}
		}
#else
		if (argc == 3)
			num = Com_Clampi(0, 500, atoi(args));
		for (int i1 = AMMO_BLASTER; i1 < AMMO_MAX; i1++)
			ent->client->ps.ammo[i1] = num;
		if (!give_all)
			return;
	}

	if (!Q_stricmp(name, "excellent"))
	{
		ent->client->ps.persistant[PERS_EXCELLENT_COUNT]++;
		return;
	}
	if (!Q_stricmp(name, "impressive"))
	{
		ent->client->ps.persistant[PERS_IMPRESSIVE_COUNT]++;
		return;
	}
	if (!Q_stricmp(name, "gauntletaward"))
	{
		ent->client->ps.persistant[PERS_GAUNTLET_FRAG_COUNT]++;
		return;
	}
	if (!Q_stricmp(name, "defend"))
	{
		ent->client->ps.persistant[PERS_DEFEND_COUNT]++;
		return;
	}
	if (!Q_stricmp(name, "assist"))
	{
		ent->client->ps.persistant[PERS_ASSIST_COUNT]++;
		return;
	}

	// spawn a specific item right on the player
	if (!give_all)
	{
		gitem_t* it = BG_FindItem(name);
		if (!it)
			return;
#endif

		gentity_t* it_ent = G_Spawn();
		VectorCopy(ent->SHR_currentOrigin, it_ent->s.origin);
#ifdef SP_GAME
		it_ent->classname = G_NewString(it->classname);
		// It is picked up right here, so it need not find the floor: next to a wall a small character (Yoda, box 10)
		// stands closer than the item box (15), the floor trace started solid and FinishSpawningItem freed the item.
		it_ent->spawnflags |= 1; // ITMSF_SUSPEND
		G_SpawnItem(it_ent, it);
		FinishSpawningItem(it_ent);
		if (!it_ent->inuse)
		{
			// freed after all: touching the empty slot ended the game (BG_CanItemBeGrabbed: index out of range)
			return;
		}
#else
		it_ent->classname = it->classname;
		G_SpawnItem(it_ent, it);
		if (!it_ent || !it_ent->inuse)
			return;
		FinishSpawningItem(it_ent);
		if (!it_ent || !it_ent->inuse)
			return;
#endif
		memset(&trace, 0, sizeof trace);
		Touch_Item(it_ent, ent, &trace);
#ifdef SP_GAME
		if (it_ent->inuse)
		{
			G_FreeEntity(it_ent);
		}
	}
}

static void Cmd_Give_f(gentity_t* ent)
{
	if (ent->client->NPC_class == CLASS_DROIDEKA
		&& ent->s.weapon == WP_DROIDEKA)
	{
		return;
	}
	G_Give(ent, gi.argv(1), ConcatArgs(2), gi.argc());
}

// weaponvariant [name|number|0] (cheat, 2026-10-31): hold an SJE gun (a weapon variant) on your current weapon, to see
// and hear it; no name lists the variants of the weapon in hand. NPCs get theirs by themselves.
extern void G_CreateG2AttachedWeaponModel(gentity_t* ent, const char* ps_weapon_model, int bolt_num, int weapon_num);
#else
		if (it_ent->inuse)
			G_FreeEntity(it_ent);
	}
}

static void Cmd_Give_f(gentity_t* ent)
{
	char name[MAX_TOKEN_CHARS] = { 0 };

	trap->Argv(1, name, sizeof name);
	G_Give(ent, name, ConcatArgs(2), trap->Argc());
}
#endif

// weaponvariant [name|number|0] (cheat, 2026-10-31): hold an SJE gun (a weapon variant) on your current weapon, to see
// and hear it; no name lists the variants of the weapon in hand. NPCs and bots get theirs by themselves.
extern void G_Shop_GiveVariant(gentity_t* ent, int v);
extern void G_Shop_EquipStock(gentity_t* ent, int weapon);
extern qboolean G_Shop_Owns(const gentity_t* ent, int variant);

static void Cmd_WeaponVariant_f(gentity_t* ent)
{
#ifdef SP_GAME
	if (!CheatsOk(ent))
	{
		return;
	}
	const int weapon = ent->client->ps.weapon;
	const char* arg = gi.argv(1);
#else
	char arg[MAX_TOKEN_CHARS] = { 0 };
	const int weapon = ent->client->ps.weapon;

	trap->Argv(1, arg, sizeof arg);
#endif

	if (!arg[0])
	{
		int n = 0;
		for (int i = 1; i < bgNumWeaponVariants; i++)
		{
			if (bgWeaponVariants[i].baseWeapon == BG_WeaponVariantFamily(weapon))
			{
#ifdef SP_GAME
				gi.Printf("%3i %s (%s)\n", i, bgWeaponVariants[i].name, bgWeaponVariants[i].displayName);
				n++;
			}
		}
		gi.Printf("%i variants for this weapon (%i loaded), now: %i\n", n, bgNumWeaponVariants - 1, ent->client->ps.weaponVariant);
#else
				trap->SendServerCommand(ent - g_entities, va("print \"%3i %s (%s)\n\"", i, bgWeaponVariants[i].name,
					bgWeaponVariants[i].displayName));
				n++;
			}
		}
		trap->SendServerCommand(ent - g_entities, va("print \"%i variants for this weapon (%i loaded), now: %i\n\"", n,
			bgNumWeaponVariants - 1, ent->client->ps.weaponVariant));
#endif
		return;
	}

	int v = atoi(arg);
	if (v == 0 && Q_stricmp(arg, "0"))
	{
		v = BG_WeaponVariantByName(arg);
	}
	if (v != 0 && !BG_GetWeaponVariant(v, weapon))
	{
#ifdef SP_GAME
		gi.Printf("No such variant for the weapon in hand.\n");
#else
		trap->SendServerCommand(ent - g_entities, "print \"No such variant for the weapon in hand.\n\"");
#endif
		return;
	}
	ent->client->ps.weaponVariant = v;
	// the shop (2026-10-31): the player now owns it and uses it on this weapon (G_Shop_PlayerThink keeps it on)
	if (v)
	{
		G_Shop_GiveVariant(ent, v);
	}
	else
	{
		G_Shop_EquipStock(ent, weapon);
	}
#ifdef SP_GAME
	if (ent->weaponModel[0] > 0 && ent->ghoul2.size() && weapon > WP_NONE && weapon != WP_SABER)
	{
		gi.G2API_RemoveGhoul2Model(ent->ghoul2, ent->weaponModel[0]);
		ent->weaponModel[0] = -1;
		G_CreateG2AttachedWeaponModel(ent, weaponData[weapon].weaponMdl, ent->handRBolt, 0);
	}
#endif
}

// grenade [name|number|next|0] (2026-10-31, not a cheat): the grenade type you throw (a WP_THERMAL weapon variant);
// no name lists them. 0 = the stock thermal.
extern void Cmd_PersonalShield_f(gentity_t* ent); // g_weapon.cpp (personal shields, 2026-11-16)

static void Cmd_Grenade_f(gentity_t* ent)
{
#ifdef SP_GAME
	const char* arg = gi.argv(1);
	int v = 0;

	if (!arg[0])
	{
		gi.Printf("  0 Thermal Detonator (stock)\n");
#else
	char arg[MAX_TOKEN_CHARS] = { 0 };
	int v = 0;

	trap->Argv(1, arg, sizeof arg);

	if (!arg[0])
	{
		trap->SendServerCommand(ent - g_entities, "print \"  0 Thermal Detonator (stock)\n\"");
#endif
		for (int i = 1; i < bgNumWeaponVariants; i++)
		{
			if (bgWeaponVariants[i].baseWeapon == WP_THERMAL)
			{
#ifdef SP_GAME
				gi.Printf("%3i %s (%s)%s\n", i, bgWeaponVariants[i].displayName, bgWeaponVariants[i].name,
					G_Shop_Owns(ent, i) ? "" : " - not owned, buy it in the shop");
			}
		}
		gi.Printf("now: %i. grenade <number|name|next>\n", ent->grenadeKind);
#else
				trap->SendServerCommand(ent - g_entities, va("print \"%3i %s (%s)%s\n\"", i, bgWeaponVariants[i].displayName, bgWeaponVariants[i].name,
					G_Shop_Owns(ent, i) ? "" : " - not owned, buy it in the shop"));
			}
		}
		trap->SendServerCommand(ent - g_entities, va("print \"now: %i. grenade <number|name|next>\n\"", ent->grenadeKind));
#endif
		return;
	}
	if (!Q_stricmp(arg, "next"))
	{
		v = 0;
		for (int i = ent->grenadeKind + 1; i < bgNumWeaponVariants; i++)
		{
			if (bgWeaponVariants[i].baseWeapon == WP_THERMAL && G_Shop_Owns(ent, i))
			{
				v = i;
				break;
			}
		}
	}
	else
	{
		v = atoi(arg);
		if (v == 0 && Q_stricmp(arg, "0"))
		{
			v = BG_WeaponVariantByName(arg);
		}
	}
	if (v != 0 && !BG_GetWeaponVariant(v, WP_THERMAL))
	{
#ifdef SP_GAME
		gi.Printf("No such grenade.\n");
		return;
	}
	if (v != 0 && !G_Shop_Owns(ent, v) && !g_cheats->integer)
	{
		gi.Printf("You don't have that grenade: buy it in the shop.\n");
		return;
	}
	ent->grenadeKind = v;
	gi.Printf("Grenade: %s\n", v ? bgWeaponVariants[v].displayName : "Thermal Detonator");
}

extern void SP_fx_runner(gentity_t* ent);
//------------------
static void Cmd_Fx(const gentity_t* ent)
{
	gentity_t* fx_ent = nullptr;

	if (Q_stricmp(gi.argv(1), "play") == 0)
	{
		if (gi.argc() == 3)
		{
			vec3_t dir = {};
			// I guess, only allow one active at a time
			while ((fx_ent = G_Find(fx_ent, FOFS(classname), "cmd_fx")) != nullptr)
			{
				G_FreeEntity(fx_ent);
			}

			fx_ent = G_Spawn();

			fx_ent->fxFile = gi.argv(2);

			// Move out in front of the person spawning the effect
			AngleVectors(ent->currentAngles, dir, nullptr, nullptr);
			VectorMA(ent->currentOrigin, 32, dir, fx_ent->s.origin);

			SP_fx_runner(fx_ent);
			fx_ent->delay = 2000; // adjusting delay
			fx_ent->classname = "cmd_fx"; //	and classname

			return;
		}
	}
	else if (Q_stricmp(gi.argv(1), "stop") == 0)
	{
		while ((fx_ent = G_Find(fx_ent, FOFS(classname), "cmd_fx")) != nullptr)
		{
			G_FreeEntity(fx_ent);
		}

		return;
	}
	else if (Q_stricmp(gi.argv(1), "delay") == 0)
	{
		while ((fx_ent = G_Find(fx_ent, FOFS(classname), "cmd_fx")) != nullptr)
		{
			if (gi.argc() == 3)
			{
				fx_ent->delay = atoi(gi.argv(2));
			}
			else
			{
				gi.Printf(S_COLOR_GREEN"FX: current delay is: %i\n", fx_ent->delay);
			}

			return;
		}
	}
	else if (Q_stricmp(gi.argv(1), "random") == 0)
	{
		while ((fx_ent = G_Find(fx_ent, FOFS(classname), "cmd_fx")) != nullptr)
		{
			if (gi.argc() == 3)
			{
				fx_ent->random = atoi(gi.argv(2));
			}
			else
			{
				gi.Printf(S_COLOR_GREEN"FX: current random is: %6.2f\n", fx_ent->random);
			}

			return;
		}
	}
	else if (Q_stricmp(gi.argv(1), "origin") == 0)
	{
		while ((fx_ent = G_Find(fx_ent, FOFS(classname), "cmd_fx")) != nullptr)
		{
			if (gi.argc() == 5)
			{
				fx_ent->s.origin[0] = atof(gi.argv(2));
				fx_ent->s.origin[1] = atof(gi.argv(3));
				fx_ent->s.origin[2] = atof(gi.argv(4));

				G_SetOrigin(fx_ent, fx_ent->s.origin);
			}
			else
			{
				gi.Printf(S_COLOR_GREEN"FX: current origin is: <%6.2f %6.2f %6.2f>\n",
					fx_ent->currentOrigin[0], fx_ent->currentOrigin[1], fx_ent->currentOrigin[2]);
			}

			return;
		}
	}
	else if (Q_stricmp(gi.argv(1), "dir") == 0)
	{
		while ((fx_ent = G_Find(fx_ent, FOFS(classname), "cmd_fx")) != nullptr)
		{
			if (gi.argc() == 5)
			{
				fx_ent->s.angles[0] = atof(gi.argv(2));
				fx_ent->s.angles[1] = atof(gi.argv(3));
				fx_ent->s.angles[2] = atof(gi.argv(4));

				if (!VectorNormalize(fx_ent->s.angles))
				{
					// must have been zero length
					fx_ent->s.angles[2] = 1;
				}
			}
			else
			{
				gi.Printf(S_COLOR_GREEN"FX: current dir is: <%6.2f %6.2f %6.2f>\n",
					fx_ent->s.angles[0], fx_ent->s.angles[1], fx_ent->s.angles[2]);
			}

			return;
		}
	}

	gi.Printf(S_COLOR_CYAN"Fx--------------------------------------------------------\n");
	gi.Printf(S_COLOR_CYAN"commands:              sample usage:\n");
	gi.Printf(S_COLOR_CYAN"----------------------------------------------------------\n");
	gi.Printf(S_COLOR_CYAN"fx play <filename>     fx play sparks, fx play env/fire\n");
	gi.Printf(S_COLOR_CYAN"fx stop                fx stop\n");
	gi.Printf(S_COLOR_CYAN"fx delay <#>           fx delay 1000\n");
	gi.Printf(S_COLOR_CYAN"fx random <#>          fx random 200\n");
	gi.Printf(S_COLOR_CYAN"fx origin <#><#><#>    fx origin 10 20 30\n");
	gi.Printf(S_COLOR_CYAN"fx dir <#><#><#>       fx dir 0 0 -1\n\n");
}

/*
==================
Cmd_God_f

Sets client to godmode

argv(0) god
==================
*/
static void Cmd_God_f(gentity_t* ent)
{
	const char* msg = nullptr;

	if (!CheatsOk(ent))
	{
		return;
	}

	ent->flags ^= FL_GODMODE;
	if (!(ent->flags & FL_GODMODE))
		msg = "godmode OFF\n";
	else
		msg = "godmode ON\n";

	gi.SendServerCommand(ent - g_entities, "print \"%s\"", msg);
}

/*
==================
Cmd_Undying_f

Sets client to undead mode

argv(0) undying
==================
*/
static void Cmd_Undying_f(gentity_t* ent)
{
	const char* msg = nullptr;

	if (!CheatsOk(ent))
	{
		return;
	}
#else
		trap->SendServerCommand(ent - g_entities, "print \"No such grenade.\n\"");
		return;
	}
	if (v != 0 && !G_Shop_Owns(ent, v) && !(ent->r.svFlags & SVF_ADMIN))
	{
		trap->SendServerCommand(ent - g_entities, "print \"You don't have that grenade: buy it in the shop.\n\"");
		return;
	}
	ent->grenadeKind = v;
	trap->SendServerCommand(ent - g_entities, va("print \"Grenade: %s\n\"", v ? bgWeaponVariants[v].displayName : "Thermal Detonator"));
}

static void Cmd_GiveOther_f(const gentity_t* ent)
{
	char name[MAX_TOKEN_CHARS] = { 0 };
	char otherindex[MAX_TOKEN_CHARS] = { 0 };

	if (trap->Argc() < 3)
	{
		trap->SendServerCommand(ent - g_entities, "print \"Usage: giveother <player id> <givestring>\n\"");
		return;
	}

	trap->Argv(1, otherindex, sizeof otherindex);
	const int i = clientNumberFromString(ent, otherindex, qfalse);
	if (i == -1)
	{
		return;
	}

	gentity_t* other_ent = &g_entities[i];
	if (!other_ent->inuse || !other_ent->client)
	{
		return;
	}

	if (other_ent->health <= 0 || other_ent->client->tempSpectate >= level.time || other_ent->client->sess.sessionTeam ==
		TEAM_SPECTATOR)
	{
		// Intentionally displaying for the command user
		trap->SendServerCommand(ent - g_entities,
			va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "MUSTBEALIVE")));
		return;
	}

	trap->Argv(2, name, sizeof name);

	G_Give(other_ent, name, ConcatArgs(3), trap->Argc() - 1);
}

/*
==================
Cmd_God_f

Sets client to godmode

argv(0) god
==================
*/
static void Cmd_God_f(gentity_t* ent)
{
	char* msg = NULL;

	if (ent->client && ent->client->ruleGodMode)
	{
		// typed with the console open: the flag is on only as chat protection (g_active.c). Keep it on, as the cheat's
		// own now - a plain toggle would turn it off and say "OFF"
		ent->client->ruleGodMode = qfalse;
	}
	else
	{
		ent->flags ^= FL_GODMODE;
	}
	if (!(ent->flags & FL_GODMODE))
		msg = "godmode OFF";
	else
		msg = "godmode ON";

	trap->SendServerCommand(ent - g_entities, va("print \"%s\n\"", msg));
}

/*
==================
Cmd_Undying_f

"undying [health]" as SP has it: damage takes the client down to 1 health, but he never dies (FL_UNDYING) - also not
from what god mode lets through (a hurt trigger, a crushing door, a fall into the deep)

argv(0) undying
==================
*/
static void Cmd_Undying_f(gentity_t* ent)
{
	char* msg = NULL;
#endif

	ent->flags ^= FL_UNDYING;
	if (!(ent->flags & FL_UNDYING))
	{
#ifdef SP_GAME
		msg = "undead mode OFF\n";
	}
	else
	{
		int max = 0;

		const char* cmd = gi.argv(1);
		if (cmd && atoi(cmd))
		{
			max = atoi(cmd);
		}
		else
		{
			max = 999;
		}

		ent->health = ent->max_health = max;

		msg = "undead mode ON\n";

		if (ent->client)
		{
			ent->client->ps.stats[STAT_HEALTH] = ent->client->ps.stats[STAT_MAX_HEALTH] = 999;
		}
	}

	gi.SendServerCommand(ent - g_entities, "print \"%s\"", msg);
}

/*
==================
Cmd_Notarget_f

Sets client to notarget

argv(0) notarget
==================
*/
static void Cmd_Notarget_f(gentity_t* ent)
{
	const char* msg = nullptr;

	ent->flags ^= FL_NOTARGET;
	if (!(ent->flags & FL_NOTARGET))
		msg = "notarget OFF\n";
	else
		msg = "notarget ON\n";

	gi.SendServerCommand(ent - g_entities, "print \"%s\"", msg);
}

static void Cmd_Noforce_f(gentity_t* ent)
{
	const char* msg = nullptr;

	ent->flags ^= FL_NOFORCE;
	if (!(ent->flags & FL_NOFORCE))
		msg = "No Force OFF\n";
	else
		msg = "No Force ON\n";

	gi.SendServerCommand(ent - g_entities, "print \"%s\"", msg);
}

/*
==================
Cmd_Noclip_f

argv(0) noclip
==================
*/
static void Cmd_Noclip_f(gentity_t* ent)
{
	const char* msg = nullptr;

	if (ent->client->noclip)
	{
		msg = "noclip OFF\n";
	}
	else
	{
		msg = "noclip ON\n";
#else
		msg = "undead mode OFF";
	}
	else
	{
		char cmd[MAX_TOKEN_CHARS] = { 0 };
		int max = 999;

		trap->Argv(1, cmd, sizeof cmd);
		if (atoi(cmd))
		{
			max = atoi(cmd);
		}
		ent->health = ent->maxHealth = max;
		if (ent->client)
		{
			ent->client->ps.stats[STAT_HEALTH] = ent->client->ps.stats[STAT_MAX_HEALTH] = max;
		}
		msg = "undead mode ON";
	}

	trap->SendServerCommand(ent - g_entities, va("print \"%s\n\"", msg));
}

/*
==================
Cmd_Notarget_f

Sets client to notarget

argv(0) notarget
==================
*/
static void Cmd_Notarget_f(gentity_t* ent)
{
	char* msg = NULL;

	ent->flags ^= FL_NOTARGET;
	if (!(ent->flags & FL_NOTARGET))
		msg = "notarget OFF";
	else
		msg = "notarget ON";

	trap->SendServerCommand(ent - g_entities, va("print \"%s\n\"", msg));
}

static void Cmd_Noforce_f(gentity_t* ent)
{
	char* msg = NULL;

	ent->flags ^= FL_NOFORCE;
	if (!(ent->flags & FL_NOFORCE))
		msg = "No Force OFF";
	else
		msg = "No Force ON";

	trap->SendServerCommand(ent - g_entities, va("print \"%s\n\"", msg));
}

/*
==================
Cmd_Noclip_f

argv(0) noclip
==================
*/
static void Cmd_Noclip_f(gentity_t* ent)
{
	char* msg = NULL;

	if (in_camera)
		return;

	// (the message names the state it is switched to: it named the one before - "noclip OFF" came when it went on)
	if (ent->client->noclip)
	{
		msg = "noclip OFF";
	}
	else
	{
		msg = "noclip ON";
#endif
	}
	ent->client->noclip = !ent->client->noclip;
	ent->flags ^= FL_NOFORCE;

#ifdef SP_GAME
	gi.SendServerCommand(ent - g_entities, "print \"%s\"", msg);
#else
	trap->SendServerCommand(ent - g_entities, va("print \"%s\n\"", msg));
#endif
}

/*
==================
Cmd_LevelShot_f

This is just to help generate the level pictures
for the menus.  It goes to the intermission immediately
and sends over a command to the client to resize the view,
hide the scoreboard, and take a special screenshot
==================
*/
static void Cmd_LevelShot_f(const gentity_t* ent)
{
#ifdef SP_GAME
	gi.SendServerCommand(ent - g_entities, "clientLevelShot");
}

/*
=================
Cmd_Kill_f
=================
*/
static void Cmd_Kill_f(gentity_t* ent)
{
	if (level.time - ent->client->respawnTime < 5000)
	{
		gi.SendServerCommand(ent - g_entities, "cp @SP_INGAME_ONE_KILL_PER_5_SECONDS");
		return;
	}
	ent->flags &= ~FL_GODMODE;
	ent->client->ps.stats[STAT_HEALTH] = ent->health = 0;
	player_die(ent, ent, ent, 100000, MOD_SUICIDE);
}

/*
==================
Cmd_Where_f
==================
*/
static void Cmd_Where_f(const gentity_t* ent)
{
	const char* s = gi.argv(1);
	const int len = strlen(s);

	if (gi.argc() < 2)
	{
		gi.Printf("usage: where classname\n");
		return;
	}
	for (int i = 0; i < globals.num_entities; i++)
	{
		if (!PInUse(i))
			continue;
		const gentity_t* check = &g_entities[i];
		if (!Q_stricmpn(s, check->classname, len))
		{
			gi.SendServerCommand(ent - g_entities, "print \"%s %s\n\"", check->classname, vtos(check->s.pos.trBase));
		}
	}
}

/*
-------------------------
UserSpawn
-------------------------
*/

extern qboolean G_CallSpawn(gentity_t* ent);

static void UserSpawn(const gentity_t* ent, const char* name)
{
	vec3_t origin = {};
	vec3_t vf = {};
	vec3_t angles = {};

	//Spawn the ent
	gentity_t* ent2 = G_Spawn();
	ent2->classname = G_NewString(name);

	//Spawn the entity and place it there
	VectorSet(angles, 0, ent->s.apos.trBase[YAW], 0);
	AngleVectors(angles, vf, nullptr, nullptr);
	VectorMA(ent->s.pos.trBase, 96, vf, origin); //FIXME: Find the radius size of the object, and push out 32 + radius

	origin[2] += 8;
	VectorCopy(origin, ent2->s.pos.trBase);
	VectorCopy(origin, ent2->s.origin);
	VectorCopy(ent->s.apos.trBase, ent2->s.angles);

	gi.linkentity(ent2);

	//Find a valid spawning spot
	if (G_CallSpawn(ent2) == qfalse)
	{
		gi.SendServerCommand(ent - g_entities, "print \"Failed to spawn '%s'\n\"", name);
		G_FreeEntity(ent2);
	}
}

/*
-------------------------
Cmd_Spawn
-------------------------
*/

static void Cmd_Spawn(const gentity_t* ent)
{
	char* name = ConcatArgs(1);

	gi.SendServerCommand(ent - g_entities, "print \"Spawning '%s'\n\"", name);

	UserSpawn(ent, name);
#else
	if (!ent->client->pers.localClient)
	{
		trap->SendServerCommand(ent - g_entities,
			"print \"The levelshot command must be executed by a local client\n\"");
		return;
	}

	// doesn't work in single player
	if (level.gametype == GT_SINGLE_PLAYER)
	{
		trap->SendServerCommand(ent - g_entities, "print \"Must not be in singleplayer mode for levelshot\n\"");
		return;
	}

	BeginIntermission();
	trap->SendServerCommand(ent - g_entities, "clientLevelShot");
}

#if 0
/*
==================
Cmd_TeamTask_f

From TA.
==================
*/
static void Cmd_TeamTask_f(gentity_t* ent) {
	char userinfo[MAX_INFO_STRING];
	char		arg[MAX_TOKEN_CHARS];
	int task;
	int client = ent->client - level.clients;

	if (trap->Argc() != 2) {
		return;
	}
	trap->Argv(1, arg, sizeof(arg));
	task = atoi(arg);

	trap->GetUserinfo(client, userinfo, sizeof(userinfo));
	Info_SetValueForKey(userinfo, "teamtask", va("%d", task));
	trap->SetUserinfo(client, userinfo);
	client_userinfo_changed(client);
}
#endif

static void G_Kill(gentity_t* ent)
{
	if (in_camera)
		return;

	if ((level.gametype == GT_DUEL || level.gametype == GT_POWERDUEL) &&
		level.numPlayingClients > 1 && !level.warmupTime)
	{
		if (!g_allowDuelSuicide.integer)
		{
			trap->SendServerCommand(ent - g_entities,
				va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "ATTEMPTDUELKILL")));
			return;
		}
	}

	ent->flags &= ~FL_GODMODE;
	ent->client->ps.stats[STAT_HEALTH] = ent->health = -999;
	player_die(ent, ent, ent, 100000, MOD_SUICIDE);
}

/*
=================
Cmd_Kill_f
=================
*/
static void Cmd_Kill_f(gentity_t* ent)
{
	G_Kill(ent);
}

static void Cmd_KillOther_f(const gentity_t* ent)
{
	char otherindex[MAX_TOKEN_CHARS] = { 0 };

	if (trap->Argc() < 2)
	{
		trap->SendServerCommand(ent - g_entities, "print \"Usage: killother <player id>\n\"");
		return;
	}

	trap->Argv(1, otherindex, sizeof otherindex);
	const int i = clientNumberFromString(ent, otherindex, qfalse);
	if (i == -1)
	{
		return;
	}

	gentity_t* other_ent = &g_entities[i];
	if (!other_ent->inuse || !other_ent->client)
	{
		return;
	}

	if (other_ent->health <= 0 || other_ent->client->tempSpectate >= level.time || other_ent->client->sess.sessionTeam ==
		TEAM_SPECTATOR)
	{
		// Intentionally displaying for the command user
		trap->SendServerCommand(ent - g_entities,
			va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "MUSTBEALIVE")));
		return;
	}

	G_Kill(other_ent);
}

/*
=================
BroadCastTeamChange

Let everyone know about a team change
=================
*/
void BroadcastTeamChange(gclient_t* client, const int old_team)
{
	client->ps.fd.forceDoInit = 1; //every time we change teams make sure our force powers are set right

	if (level.gametype == GT_SIEGE)
	{
		//don't announce these things in siege
		return;
	}

	if (level.gametype == GT_SINGLE_PLAYER)
	{
		if (client->sess.sessionTeam == TEAM_SPECTATOR && old_team != TEAM_SPECTATOR)
		{
			trap->SendServerCommand(-1, va("cp \"%s" S_COLOR_WHITE " %s\n\"",
				client->pers.netname,
				G_GetStringEdString("MP_SVGAME", "JOINEDTHESPECTATORS")));
		}
		else if (client->sess.sessionTeam == TEAM_FREE)
		{
			trap->SendServerCommand(-1, va("cp \"%s" S_COLOR_WHITE " %s\n\"",
				client->pers.netname, G_GetStringEdString("MP_SVGAME", "JOINEDTHEBATTLE")));
		}
	}
	else
	{
		if (client->sess.sessionTeam == TEAM_RED)
		{
			trap->SendServerCommand(-1, va("cp \"%s" S_COLOR_WHITE " %s\n\"",
				client->pers.netname, G_GetStringEdString("MP_SVGAME", "JOINEDTHEREDTEAM")));
		}
		else if (client->sess.sessionTeam == TEAM_BLUE)
		{
			trap->SendServerCommand(-1, va("cp \"%s" S_COLOR_WHITE " %s\n\"",
				client->pers.netname,
				G_GetStringEdString("MP_SVGAME", "JOINEDTHEBLUETEAM")));
		}
		else if (client->sess.sessionTeam == TEAM_SPECTATOR && old_team != TEAM_SPECTATOR)
		{
			trap->SendServerCommand(-1, va("cp \"%s" S_COLOR_WHITE " %s\n\"",
				client->pers.netname,
				G_GetStringEdString("MP_SVGAME", "JOINEDTHESPECTATORS")));
		}
		else if (client->sess.sessionTeam == TEAM_FREE)
		{
			trap->SendServerCommand(-1, va("cp \"%s" S_COLOR_WHITE " %s\n\"",
				client->pers.netname, G_GetStringEdString("MP_SVGAME", "JOINEDTHEBATTLE")));
		}
	}

	G_LogPrintf("ChangeTeam: %i [%s] (%s) \"%s^7\" %s -> %s\n", client - level.clients, client->sess.IP,
		client->pers.guid, client->pers.netname, TeamName(old_team), TeamName(client->sess.sessionTeam));
}

static qboolean G_PowerDuelCheckFail(const gentity_t* ent)
{
	int loners = 0;
	int doubles = 0;

	if (!ent->client || ent->client->sess.duelTeam == DUELTEAM_FREE)
	{
		return qtrue;
	}

	G_PowerDuelCount(&loners, &doubles, qfalse);

	if (ent->client->sess.duelTeam == DUELTEAM_LONE && loners >= 1)
	{
		return qtrue;
	}

	if (ent->client->sess.duelTeam == DUELTEAM_DOUBLE && doubles >= 2)
	{
		return qtrue;
	}

	return qfalse;
}

/*
=================
SetTeam
=================
*/
qboolean g_dontPenalizeTeam = qfalse;
qboolean g_preventTeamBegin = qfalse;

/*
-------------------------
Missions squad (GT_SINGLE_PLAYER, 2026-11-25, Jace)

At most g_missionMaxPlayers (1-4) players are in a mission. A human who wants in while it is full stays a spectator and
waits in a queue; the first in line goes in by himself when a place is free (G_MissionSquadThink, from G_RunFrame).
Bots only with g_missionBots 1: they count in the squad, no bot is added to a full one, and a waiting human takes a
bot's place (the bot is kicked). With g_missionBots 0 a bot in a mission is kicked. The queue is kept in the cvar
g_missionQueue (client numbers in order), so it lasts over the campaign's map changes.
-------------------------
*/
static int g_missionQueue[MAX_CLIENTS];	// when he joined the queue (order); 0 = not waiting
static int g_missionQueueLoaded = -1;

int G_MissionSquadMax(void)
{
	const int max = g_missionMaxPlayers.integer;

	return max < 1 ? 1 : max > 4 ? 4 : max;
}

// the players in the mission (not spectators), not counting ignore; *bots: how many of them are bots
int G_MissionSquadCount(const int ignore, int* bots)
{
	int n = 0;

	if (bots)
	{
		*bots = 0;
	}
	for (int i = 0; i < level.maxclients; i++)
	{
		const gclient_t* cl = &level.clients[i];

		if (i == ignore || cl->pers.connected == CON_DISCONNECTED || cl->sess.sessionTeam == TEAM_SPECTATOR)
		{
			continue;
		}
		n++;
		if (bots && g_entities[i].r.svFlags & SVF_BOT)
		{
			(*bots)++;
		}
	}
	return n;
}

static void G_MissionQueueSave(void)
{
	char buf[MAX_CLIENTS * 4] = { 0 };
	int last = 0;

	for (;;)
	{
		// next in order after last
		int best = -1;
		for (int i = 0; i < MAX_CLIENTS; i++)
		{
			if (g_missionQueue[i] > last && (best < 0 || g_missionQueue[i] < g_missionQueue[best]))
			{
				best = i;
			}
		}
		if (best < 0)
		{
			break;
		}
		Q_strcat(buf, sizeof buf, va("%i ", best));
		last = g_missionQueue[best];
	}
	trap->Cvar_Set("g_missionQueue", buf);
}

static void G_MissionQueueLoad(void)
{
	char buf[MAX_CLIENTS * 4] = { 0 };
	const char* p = buf;
	int order = 1;

	if (g_missionQueueLoaded == level.startTime)
	{
		return;
	}
	g_missionQueueLoaded = level.startTime;
	memset(g_missionQueue, 0, sizeof g_missionQueue);
	trap->Cvar_VariableStringBuffer("g_missionQueue", buf, sizeof buf);
	for (;;)
	{
		const char* token = COM_ParseExt(&p, qfalse);
		if (!token[0])
		{
			break;
		}
		const int n = atoi(token);
		if (n >= 0 && n < MAX_CLIENTS)
		{
			g_missionQueue[n] = order++;
		}
	}
}

static int G_MissionQueuePlace(const int clientNum)
{
	int place = 1;

	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		if (i != clientNum && g_missionQueue[i] && g_missionQueue[i] < g_missionQueue[clientNum])
		{
			place++;
		}
	}
	return place;
}

void G_MissionQueueAdd(const gentity_t* ent)
{
	const int n = ent - g_entities;
	int newest = 0;

	if (n < 0 || n >= MAX_CLIENTS || ent->r.svFlags & SVF_BOT)
	{
		return;
	}
	G_MissionQueueLoad();
	if (!g_missionQueue[n])
	{
		for (int i = 0; i < MAX_CLIENTS; i++)
		{
			if (g_missionQueue[i] > newest)
			{
				newest = g_missionQueue[i];
			}
		}
		g_missionQueue[n] = newest + 1;
		G_MissionQueueSave();
	}
	trap->SendServerCommand(n, va("cp \"" S_COLOR_YELLOW "The squad is full (%i players)\n" S_COLOR_WHITE
		"You are number %i in the queue\n\"", G_MissionSquadMax(), G_MissionQueuePlace(n)));
	trap->SendServerCommand(n, va("print \"Missions: the squad is full (%i players). You are number %i in the queue"
		" and join the mission when a place is free.\n\"", G_MissionSquadMax(), G_MissionQueuePlace(n)));
}

void G_MissionQueueRemove(const int clientNum)
{
	if (clientNum < 0 || clientNum >= MAX_CLIENTS)
	{
		return;
	}
	G_MissionQueueLoad();
	if (g_missionQueue[clientNum])
	{
		g_missionQueue[clientNum] = 0;
		G_MissionQueueSave();
	}
}

static qboolean G_MissionKickBot(void)
{
	for (int i = 0; i < level.maxclients; i++)
	{
		if (level.clients[i].pers.connected != CON_DISCONNECTED && g_entities[i].r.svFlags & SVF_BOT)
		{
			trap->SendConsoleCommand(EXEC_INSERT, va("clientkick %d\n", i));
			return qtrue;
		}
	}
	return qfalse;
}

void G_MissionSquadThink(void)
{
	static int next = 0;
	int bots = 0;
	int first = -1;

	if (level.gametype != GT_SINGLE_PLAYER || level.intermissiontime)
	{
		return;
	}
	if (next > level.time && next - level.time <= 2000)
	{
		return;
	}
	next = level.time + 500;
	G_MissionQueueLoad();

	const int count = G_MissionSquadCount(-1, &bots);
	const int max = G_MissionSquadMax();

	// bots are off for missions, or too many players (g_missionMaxPlayers lowered): a bot goes
	if (bots && (!g_missionBots.integer || count > max))
	{
		G_MissionKickBot();
		next = level.time + 1000;
		return;
	}

	// the first in line (still here and still waiting)
	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		if (!g_missionQueue[i])
		{
			continue;
		}
		if (i >= level.maxclients || level.clients[i].pers.connected == CON_DISCONNECTED
			|| level.clients[i].sess.sessionTeam != TEAM_SPECTATOR || g_entities[i].r.svFlags & SVF_BOT)
		{
			g_missionQueue[i] = 0;
			G_MissionQueueSave();
			continue;
		}
		if (first < 0 || g_missionQueue[i] < g_missionQueue[first])
		{
			first = i;
		}
	}
	if (first < 0 || level.clients[first].pers.connected != CON_CONNECTED)
	{
		return;
	}
	if (count < max)
	{
		g_missionQueue[first] = 0;
		G_MissionQueueSave();
		trap->SendServerCommand(first, "cp \"" S_COLOR_GREEN "A place in the squad is free\n\"");
		SetTeam(&g_entities[first], "free");
		return;
	}
	if (bots && G_MissionKickBot()) // a waiting human takes a bot's place
	{
		next = level.time + 1000;
	}
}

extern qboolean G_MissionJoinMenuChange(int clientNum); // g_ICARUScb.c
void SetTeam(gentity_t* ent, const char* s)
{
	int team = 0;

	// fix: this prevents rare creation of invalid players
	if (!ent->inuse)
	{
		return;
	}

	//
	// see what change is requested
	//
	gclient_t* client = ent->client;

	const int clientNum = client - level.clients;
	int spec_client = 0;
	spectatorState_t spec_state = SPECTATOR_NOT;
	if (!Q_stricmp(s, "scoreboard") || !Q_stricmp(s, "score"))
	{
		team = TEAM_SPECTATOR;
		spec_state = SPECTATOR_FREE;
		// SPECTATOR_SCOREBOARD disabling this for now since it is totally broken on client side
	}
	else if (!Q_stricmp(s, "follow1"))
	{
		team = TEAM_SPECTATOR;
		spec_state = SPECTATOR_FOLLOW;
		spec_client = -1;
	}
	else if (!Q_stricmp(s, "follow2"))
	{
		team = TEAM_SPECTATOR;
		spec_state = SPECTATOR_FOLLOW;
		spec_client = -2;
	}
	else if (!Q_stricmp(s, "spectator") || !Q_stricmp(s, "s") || !Q_stricmp(s, "spectate"))
	{
		team = TEAM_SPECTATOR;
		spec_state = SPECTATOR_FREE;
	}
	else if (g_gametype.integer == GT_SINGLE_PLAYER)
	{
		//players spawn on NPCTEAM_PLAYER
		team = NPCTEAM_PLAYER;
	}
	else if (level.gametype >= GT_TEAM)
	{
		// if running a team game, assign player to one of the teams
		spec_state = SPECTATOR_NOT;
		if (!Q_stricmp(s, "red") || !Q_stricmp(s, "r"))
		{
			team = TEAM_RED;
		}
		else if (!Q_stricmp(s, "blue") || !Q_stricmp(s, "b"))
		{
			team = TEAM_BLUE;
		}
		else
		{
			team = PickTeam(clientNum);
		}

		if (g_teamForceBalance.integer && !g_jediVmerc.integer)
		{
			int counts[TEAM_NUM_TEAMS] = { 0 };

			//JAC: Invalid clientNum was being used
			counts[TEAM_BLUE] = TeamCount(ent - g_entities, TEAM_BLUE);
			counts[TEAM_RED] = TeamCount(ent - g_entities, TEAM_RED);

			// We allow a spread of two
			if (team == TEAM_RED && counts[TEAM_RED] - counts[TEAM_BLUE] > 1)
			{
				{
					//JAC: Invalid clientNum was being used
					trap->SendServerCommand(ent - g_entities,
						va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "TOOMANYRED")));
				}
				return; // ignore the request
			}
			if (team == TEAM_BLUE && counts[TEAM_BLUE] - counts[TEAM_RED] > 1)
			{
				{
					//JAC: Invalid clientNum was being used
					trap->SendServerCommand(ent - g_entities,
						va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "TOOMANYBLUE")));
				}
				return; // ignore the request
			}

			// It's ok, the team we are switching to has less or same number of players
		}
	}
	else
	{
		// force them to spectators if there aren't any spots free
		team = TEAM_FREE;
	}

	const int old_team = client->sess.sessionTeam;

	if (level.gametype == GT_SIEGE)
	{
		if (client->tempSpectate >= level.time &&
			team == TEAM_SPECTATOR)
		{
			//sorry, can't do that.
			return;
		}

		if (team == old_team && team != TEAM_SPECTATOR)
			return;

		client->sess.siegeDesiredTeam = team;

		if (client->sess.sessionTeam != TEAM_SPECTATOR &&
			team != TEAM_SPECTATOR)
		{
			//not a spectator now, and not switching to spec, so you have to wait til you die.
			qboolean do_begin = qfalse;
			if (ent->client->tempSpectate >= level.time)
			{
				do_begin = qfalse;
			}
			else
			{
				do_begin = qtrue;
			}

			if (do_begin)
			{
				// Kill them so they automatically respawn in the team they wanted.
				if (ent->health > 0)
				{
					ent->flags &= ~FL_GODMODE;
					ent->client->ps.stats[STAT_HEALTH] = ent->health = 0;
					player_die(ent, ent, ent, 100000, MOD_TEAM_CHANGE);
				}
			}

			if (ent->client->sess.sessionTeam != ent->client->sess.siegeDesiredTeam)
			{
				SetTeamQuick(ent, ent->client->sess.siegeDesiredTeam, qfalse);
			}

			return;
		}
	}

	// Missions: the squad is full - he waits in the queue as a spectator (G_MissionSquadThink lets him in)
	if (level.gametype == GT_SINGLE_PLAYER && team != TEAM_SPECTATOR && old_team == TEAM_SPECTATOR
		&& G_MissionSquadCount(clientNum, NULL) >= G_MissionSquadMax())
	{
		G_MissionQueueAdd(ent);
		return;
	}
	if (team == TEAM_SPECTATOR)
	{
		G_MissionQueueRemove(clientNum); // a spectator by choice no longer waits
	}

	// override decision if limiting the players
	if (level.gametype == GT_DUEL
		&& level.numNonSpectatorClients >= 2)
	{
		team = TEAM_SPECTATOR;
	}
	else if (level.gametype == GT_POWERDUEL
		&& (level.numPlayingClients >= 3 || G_PowerDuelCheckFail(ent)))
	{
		team = TEAM_SPECTATOR;
	}
	else if (g_maxGameClients.integer > 0 &&
		level.numNonSpectatorClients >= g_maxGameClients.integer)
	{
		team = TEAM_SPECTATOR;
	}

	//
	// decide if we will allow the change
	//
	if (team == old_team && team != TEAM_SPECTATOR)
	{
		return;
	}

	// if the player was dead leave the body
	if (client->ps.stats[STAT_HEALTH] <= 0 && client->sess.sessionTeam != TEAM_SPECTATOR)
	{
		MaintainBodyQueue(ent);
	}

	// he starts at 'base'
	client->pers.teamState.state = TEAM_BEGIN;

	// (Missions: not for "Spectate" in the join menu after a SOLO game's intro, 2026-12-24)
	if (old_team != TEAM_SPECTATOR && !(team == TEAM_SPECTATOR && G_MissionJoinMenuChange(ent - g_entities)))
	{
		// Kill him (makes sure he loses flags, etc)
		ent->flags &= ~FL_GODMODE;
		ent->client->ps.stats[STAT_HEALTH] = ent->health = 0;
		g_dontPenalizeTeam = qtrue;
		player_die(ent, ent, ent, 100000, MOD_SUICIDE);
		g_dontPenalizeTeam = qfalse;
	}

	// they go to the end of the line for tournaments
	if (team == TEAM_SPECTATOR && old_team != team)
	{
		AddTournamentQueue(client);
	}

	// hack to preserve score information around spectating sessions!
	if (team == TEAM_SPECTATOR && old_team != TEAM_SPECTATOR)
	{
		ent->client->pers.save_score = ent->client->ps.persistant[PERS_SCORE]; // tuck this away (lmo)
	}
	if (team != TEAM_SPECTATOR && old_team == TEAM_SPECTATOR)
	{
		// when oldteam is spectator, take care to restore old score info!
		// this is potentially changed during a specator/follow! (see SpectatorClientEndFrame)
		if (g_spectate_keep_score.integer >= 1
			&& level.gametype != GT_DUEL
			&& level.gametype != GT_POWERDUEL
			&& level.gametype != GT_SIEGE)
		{
			ent->client->ps.persistant[PERS_SCORE] = ent->client->pers.save_score; // restore!
		}
		else
		{
			if (level.gametype != GT_DUEL
				&& level.gametype != GT_POWERDUEL
				&& ent->s.eType != ET_NPC)
			{
				if (g_spectate_keep_score.integer >= 0)
				{
					ent->client->sess.losses = 0;
				}
				ent->client->sess.wins = 0;
			}
		}
	}

	// clear votes if going to spectator (specs can't vote)
	if (team == TEAM_SPECTATOR)
	{
		G_ClearVote(ent);
	}
	// also clear team votes if switching red/blue or going to spec
	G_ClearTeamVote(ent, old_team);

	client->sess.sessionTeam = (team_t)team;
	client->sess.spectatorState = spec_state;
	client->sess.spectatorClient = spec_client;

	client->sess.teamLeader = qfalse;
	if (team == TEAM_RED || team == TEAM_BLUE)
	{
		const int team_leader = TeamLeader(team);
		// if there is no team leader or the team leader is a bot and this client is not a bot
		if (team_leader == -1 || !(g_entities[clientNum].r.svFlags & SVF_BOT) && g_entities[team_leader].r.svFlags &
			SVF_BOT)
		{
			//SetLeader( team, clientNum );
		}
	}
	// make sure there is a team leader on the team the player came from
	if (old_team == TEAM_RED || old_team == TEAM_BLUE)
	{
		CheckTeamLeader(old_team);
	}

	BroadcastTeamChange(client, old_team);

	//make a disappearing effect where they were before teleporting them to the appropriate spawn point,
	//if we were not on the spec team
	if (old_team != TEAM_SPECTATOR)
	{
		gentity_t* tent = G_TempEntity(client->ps.origin, EV_PLAYER_TELEPORT_OUT);
		tent->s.clientNum = clientNum;
	}

	// get and distribute relevent paramters
	if (!client_userinfo_changed(clientNum))
		return;

	if (!g_preventTeamBegin)
	{
		ClientBegin(clientNum, qfalse);
	}
}

/*
=================
StopFollowing

If the client being followed leaves the game, or you just want to drop
to free floating spectator mode
=================
*/
void G_LeaveVehicle(gentity_t* ent, qboolean con_check);

void StopFollowing(gentity_t* ent)
{
	ent->client->ps.persistant[PERS_TEAM] = TEAM_SPECTATOR;
	ent->client->sess.sessionTeam = TEAM_SPECTATOR;
	ent->client->sess.spectatorState = SPECTATOR_FREE;
	ent->client->ps.pm_flags &= ~PMF_FOLLOW;
	ent->r.svFlags &= ~SVF_BOT;
	ent->client->ps.clientNum = ent - g_entities;
	ent->client->ps.weapon = WP_NONE;
	G_LeaveVehicle(ent, qfalse);
	ent->client->ps.emplacedIndex = 0;
	ent->client->ps.viewangles[ROLL] = 0.0f;
	ent->client->ps.forceHandExtend = HANDEXTEND_NONE;
	ent->client->ps.forceHandExtendTime = 0;
	ent->client->ps.zoomMode = 0;
	ent->client->ps.zoomLocked = qfalse;
	ent->client->ps.zoomLockTime = 0;
	ent->client->ps.saberMove = LS_NONE;
	ent->client->ps.legsAnim = 0;
	ent->client->ps.legsTimer = 0;
	ent->client->ps.torsoAnim = 0;
	ent->client->ps.torsoTimer = 0;
	ent->client->ps.duelInProgress = qfalse;
	ent->client->ps.isJediMaster = qfalse;
	ent->client->ps.cloakFuel = 100;
	ent->client->ps.jetpackFuel = 100;
	ent->client->ps.sprintFuel = 100;
	ent->health = ent->client->ps.stats[STAT_HEALTH] = 100;
	ent->client->ps.bobCycle = 0;
	ent->client->ps.pm_type = PM_SPECTATOR;
	ent->client->ps.eFlags &= ~EF_DISINTEGRATION;
	for (int i = 0; i < PW_NUM_POWERUPS; i++)
		ent->client->ps.powerups[i] = 0;

	// --- REQUIRED spectator reset to prevent out-of-bounds ---
	ent->client->ps.pm_type = PM_SPECTATOR;
	ent->client->ps.groundEntityNum = ENTITYNUM_NONE;

	// Clear movement
	VectorClear(ent->client->ps.velocity);
	ent->client->ps.pm_flags = 0;
	ent->client->ps.pm_time = 0;

	// Clear collision (THIS is the correct place)
	VectorClear(ent->r.mins);
	VectorClear(ent->r.maxs);
	ent->r.contents = 0; // no collision at all

	// Safe spectator spawn
	VectorCopy(level.intermission_origin, ent->client->ps.origin);
	VectorCopy(level.intermission_angle, ent->client->ps.viewangles);

	// Make sure the entity is linked with no collision
	trap->LinkEntity((sharedEntity_t*)ent);
	// -----------------------------------------------------------
}

/*
=================
Cmd_Team_f
=================
*/
static void Cmd_Team_f(gentity_t* ent)
{
	char s[MAX_TOKEN_CHARS] = { 0 };

	const int old_team = ent->client->sess.sessionTeam;

	if (trap->Argc() != 2)
	{
		if (level.gametype == GT_SINGLE_PLAYER)
		{
			switch (old_team)
			{
			case NPCTEAM_PLAYER:
				trap->SendServerCommand(ent - g_entities,
					va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "PRINTFREETEAM")));
				break;
			case TEAM_SPECTATOR:
				trap->SendServerCommand(ent - g_entities,
					va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "PRINTSPECTEAM")));
				break;
			default:;
			}
		}
		else
		{
			switch (old_team)
			{
			case TEAM_BLUE:
				trap->SendServerCommand(ent - g_entities,
					va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "PRINTBLUETEAM")));
				break;
			case TEAM_RED:
				trap->SendServerCommand(ent - g_entities,
					va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "PRINTREDTEAM")));
				break;
			case TEAM_FREE:
				trap->SendServerCommand(ent - g_entities,
					va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "PRINTFREETEAM")));
				break;
			case TEAM_SPECTATOR:
				trap->SendServerCommand(ent - g_entities,
					va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "PRINTSPECTEAM")));
				break;
			default:;
			}
		}
		return;
	}

	if (ent->client->switchTeamTime > level.time)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "NOSWITCH")));
		return;
	}

	if (gEscaping)
	{
		return;
	}

	if (in_camera)
	{
		return;
	}

	// if they are playing a tournament game, count as a loss
	if (level.gametype == GT_DUEL
		&& ent->client->sess.sessionTeam == TEAM_FREE)
	{
		//in a tournament game
		//disallow changing teams
		trap->SendServerCommand(ent - g_entities, "print \"Cannot switch teams in Duel\n\"");
		return;
	}

	if (level.gametype == GT_POWERDUEL)
	{
		//don't let clients change teams manually at all in powerduel, it will be taken care of through automated stuff
		trap->SendServerCommand(ent - g_entities, "print \"Cannot switch teams in Power Duel\n\"");
		return;
	}

	trap->Argv(1, s, sizeof s);

	SetTeam(ent, s);

	// fix: update team switch time only if team change really happend
	if (old_team != ent->client->sess.sessionTeam)
		ent->client->switchTeamTime = level.time + 5000;
}

/*
=================
Cmd_DuelTeam_f
=================
*/
static void Cmd_DuelTeam_f(gentity_t* ent)
{
	int old_team = 0;
	char s[MAX_TOKEN_CHARS] = { 0 };

	if (level.gametype != GT_POWERDUEL)
	{
		//don't bother doing anything if this is not power duel
		return;
	}

	if (trap->Argc() != 2)
	{
		//No arg so tell what team we're currently on.
		old_team = ent->client->sess.duelTeam;
		switch (old_team)
		{
		case DUELTEAM_FREE:
			trap->SendServerCommand(ent - g_entities, va("print \"None\n\""));
			break;
		case DUELTEAM_LONE:
			trap->SendServerCommand(ent - g_entities, va("print \"Single\n\""));
			break;
		case DUELTEAM_DOUBLE:
			trap->SendServerCommand(ent - g_entities, va("print \"Double\n\""));
			break;
		default:
			break;
		}
		return;
	}

	if (ent->client->switchDuelTeamTime > level.time)
	{
		//debounce for changing
		trap->SendServerCommand(ent - g_entities, va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "NOSWITCH")));
		return;
	}

	trap->Argv(1, s, sizeof s);

	old_team = ent->client->sess.duelTeam;

	if (!Q_stricmp(s, "free"))
	{
		ent->client->sess.duelTeam = DUELTEAM_FREE;
	}
	else if (!Q_stricmp(s, "single"))
	{
		ent->client->sess.duelTeam = DUELTEAM_LONE;
	}
	else if (!Q_stricmp(s, "double"))
	{
		ent->client->sess.duelTeam = DUELTEAM_DOUBLE;
	}
	else
	{
		trap->SendServerCommand(ent - g_entities, va("print \"'%s' not a valid duel team.\n\"", s));
	}

	if (old_team == ent->client->sess.duelTeam)
	{
		//didn't actually change, so don't care.
		return;
	}

	if (ent->client->sess.sessionTeam != TEAM_SPECTATOR)
	{
		//ok..die
		const int cur_team = ent->client->sess.duelTeam;
		ent->client->sess.duelTeam = old_team;
		G_Damage(ent, ent, ent, NULL, ent->client->ps.origin, 99999, DAMAGE_NO_PROTECTION, MOD_SUICIDE);
		ent->client->sess.duelTeam = cur_team;
	}
	//reset wins and losses
	ent->client->sess.wins = 0;
	ent->client->sess.losses = 0;

	//get and distribute relevent paramters
	if (client_userinfo_changed(ent->s.number))
		return;

	ent->client->switchDuelTeamTime = level.time + 5000;
}

static int G_TeamForSiegeClass(const char* cl_name)
{
	int i = 0;
	int team = SIEGETEAM_TEAM1;
	const siegeTeam_t* stm = BG_SiegeFindThemeForTeam(team);

	if (!stm)
	{
		return 0;
	}

	while (team <= SIEGETEAM_TEAM2)
	{
		const siegeClass_t* scl = stm->classes[i];

		if (scl && scl->name[0])
		{
			if (!Q_stricmp(cl_name, scl->name))
			{
				return team;
			}
		}

		i++;
		if (i >= MAX_SIEGE_CLASSES || i >= stm->numClasses)
		{
			if (team == SIEGETEAM_TEAM2)
			{
				break;
			}
			team = SIEGETEAM_TEAM2;
			stm = BG_SiegeFindThemeForTeam(team);
			i = 0;
		}
	}

	return 0;
}

/*
=================
Cmd_SiegeClass_f
=================
*/
static void Cmd_SiegeClass_f(gentity_t* ent)
{
	char class_name[64] = { 0 };
	qboolean startedAsSpec = qfalse;

	if (level.gametype != GT_SIEGE)
	{
		//classes are only valid for this gametype
		return;
	}

	if (!ent->client)
	{
		return;
	}

	if (trap->Argc() < 1)
	{
		return;
	}

	if (ent->client->switchClassTime > level.time)
	{
		trap->SendServerCommand(ent - g_entities,
			va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "NOCLASSSWITCH")));
		return;
	}

	if (ent->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		startedAsSpec = qtrue;
	}

	trap->Argv(1, class_name, sizeof class_name);

	const int team = G_TeamForSiegeClass(class_name);

	if (!team)
	{
		//not a valid class name
		return;
	}

	if (ent->client->sess.sessionTeam != team)
	{
		//try changing it then
		g_preventTeamBegin = qtrue;
		if (team == TEAM_RED)
		{
			SetTeam(ent, "red");
		}
		else if (team == TEAM_BLUE)
		{
			SetTeam(ent, "blue");
		}
		g_preventTeamBegin = qfalse;

		if (ent->client->sess.sessionTeam != team)
		{
			//failed, oh well
			if (ent->client->sess.sessionTeam != TEAM_SPECTATOR ||
				ent->client->sess.siegeDesiredTeam != team)
			{
				trap->SendServerCommand(ent - g_entities,
					va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "NOCLASSTEAM")));
				return;
			}
		}
	}

	//preserve 'is score
	const int pre_score = ent->client->ps.persistant[PERS_SCORE];

	//Make sure the class is valid for the team
	BG_SiegeCheckClassLegality(team, class_name);

	//Set the session data
	strcpy(ent->client->sess.siegeClass, class_name);

	// get and distribute relevent paramters
	if (!client_userinfo_changed(ent->s.number))
		return;

	if (ent->client->tempSpectate < level.time)
	{
		// Kill him (makes sure he loses flags, etc)
		if (ent->health > 0 && !startedAsSpec)
		{
			ent->flags &= ~FL_GODMODE;
			ent->client->ps.stats[STAT_HEALTH] = ent->health = 0;
			player_die(ent, ent, ent, 100000, MOD_SUICIDE);
		}

		if (ent->client->sess.sessionTeam == TEAM_SPECTATOR || startedAsSpec)
		{
			//respawn them instantly.
			ClientBegin(ent->s.number, qfalse);
		}
	}
	//set it back after we do all the stuff
	ent->client->ps.persistant[PERS_SCORE] = pre_score;

	ent->client->switchClassTime = level.time + 5000;
}

/*
=================
Cmd_ForceChanged_f
=================
*/
static void Cmd_ForceChanged_f(gentity_t* ent)
{
	char fp_ch_str[1024] = { 0 };
	//	Cmd_Kill_f(ent);
	if (ent->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		//No longer print it, as the UI calls this a lot.
		WP_InitForcePowers(ent);
		goto argCheck;
	}

	if (G_MissionJoinMenuChange(ent - g_entities))
	{
		goto argCheck; // (Missions: from the join menu after a SOLO game's intro, he gets them at once, 2026-12-24)
	}

	const char* buf = G_GetStringEdString("MP_SVGAME", "FORCEPOWERCHANGED");

	strcpy(fp_ch_str, buf);

	trap->SendServerCommand(ent - g_entities, va("print \"%s%s\n\"", S_COLOR_GREEN, fp_ch_str));

	ent->client->ps.fd.forceDoInit = 1;
argCheck:
	if (level.gametype == GT_DUEL || level.gametype == GT_POWERDUEL)
	{
		//If this is duel, don't even bother changing team in relation to this.
		return;
	}

	if (trap->Argc() > 1)
	{
		char arg[MAX_TOKEN_CHARS] = { 0 };

		trap->Argv(1, arg, sizeof arg);

		if (arg[0])
		{
			//if there's an arg, assume it's a combo team command from the UI.
			Cmd_Team_f(ent);
		}
	}
}

extern qboolean WP_SaberStyleValidForSaber(const saberInfo_t* saber1, const saberInfo_t* saber2, int saberHolstered, int saberAnimLevel);
extern qboolean WP_UseFirstValidSaberStyle(const saberInfo_t* saber1, const saberInfo_t* saber2, int saberHolstered, int* saberAnimLevel);

qboolean G_ValidSaberStyle(const gentity_t* ent, int saber_style);
qboolean G_SetSaber(const gentity_t* ent, const int saberNum, const char* saber_name, const qboolean siege_override)
{
	char truncSaberName[MAX_QPATH] = { 0 };

	if (!siege_override && level.gametype == GT_SIEGE && ent->client->siegeClass != -1 &&
		(bgSiegeClasses[ent->client->siegeClass].saberStance || bgSiegeClasses[ent->client->siegeClass].saber1[0] || bgSiegeClasses[ent->client->siegeClass].saber2[0]))
	{ //don't let it be changed if the siege class has forced any saber-related things
		return qfalse;
	}

	Q_strncpyz(truncSaberName, saber_name, sizeof(truncSaberName));

	if (saberNum == 0 && (!Q_stricmp("none", truncSaberName) || !Q_stricmp("remove", truncSaberName)))
	{ //can't remove saber 0 like this
		Q_strncpyz(truncSaberName, DEFAULT_SABER, sizeof(truncSaberName));
	}

	//Set the saber with the arg given. If the arg is
	//not a valid sabername defaults will be used.
	WP_SetSaber(ent->s.number, ent->client->saber, saberNum, truncSaberName);

	if (!ent->client->saber[0].model[0])
	{
		assert(0); //should never happen!
		Q_strncpyz(ent->client->pers.saber1, DEFAULT_SABER, sizeof(ent->client->pers.saber1));
	}
	else
		Q_strncpyz(ent->client->pers.saber1, ent->client->saber[0].name, sizeof(ent->client->pers.saber1));

	if (!ent->client->saber[1].model[0])
		Q_strncpyz(ent->client->pers.saber2, "none", sizeof(ent->client->pers.saber2));
	else
		Q_strncpyz(ent->client->pers.saber2, ent->client->saber[1].name, sizeof(ent->client->pers.saber2));

	if (!WP_SaberStyleValidForSaber(&ent->client->saber[0], &ent->client->saber[1], ent->client->ps.saberHolstered, ent->client->ps.fd.saberAnimLevel))
	{
		WP_UseFirstValidSaberStyle(&ent->client->saber[0], &ent->client->saber[1], ent->client->ps.saberHolstered, &ent->client->ps.fd.saberAnimLevel);
		ent->client->ps.fd.saber_anim_levelBase = ent->client->saberCycleQueue = ent->client->ps.fd.saberAnimLevel;
	}

	return qtrue;
}

/*
=================
Cmd_Follow_f
=================
*/
static void Cmd_Follow_f(gentity_t* ent)
{
	char arg[MAX_TOKEN_CHARS] = { 0 };

	if (ent->client->sess.spectatorState == SPECTATOR_NOT && ent->client->switchTeamTime > level.time)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "NOSWITCH")));
		return;
	}

	if (trap->Argc() != 2)
	{
		if (ent->client->sess.spectatorState == SPECTATOR_FOLLOW)
		{
			StopFollowing(ent);
		}
		return;
	}

	trap->Argv(1, arg, sizeof arg);
	const int i = clientNumberFromString(ent, arg, qfalse);
	if (i == -1)
	{
		return;
	}

	// can't follow self
	if (&level.clients[i] == ent->client)
	{
		return;
	}

	// can't follow another spectator
	if (level.clients[i].sess.sessionTeam == TEAM_SPECTATOR)
	{
		return;
	}

	if (level.clients[i].tempSpectate >= level.time)
	{
		return;
	}

	// if they are playing a tournament game, count as a loss
	if ((level.gametype == GT_DUEL || level.gametype == GT_POWERDUEL)
		&& ent->client->sess.sessionTeam == TEAM_FREE)
	{
		//WTF???
		ent->client->sess.losses++;
	}

	// first set them to spectator
	if (ent->client->sess.sessionTeam != TEAM_SPECTATOR)
	{
		SetTeam(ent, "spectator");
		// fix: update team switch time only if team change really happend
		if (ent->client->sess.sessionTeam == TEAM_SPECTATOR)
			ent->client->switchTeamTime = level.time + 5000;
	}

	ent->client->sess.spectatorState = SPECTATOR_FOLLOW;
	ent->client->sess.spectatorClient = i;
}

/*
=================
Cmd_FollowCycle_f
=================
*/
void Cmd_FollowCycle_f(gentity_t* ent, const int dir)
{
	qboolean looped = qfalse;

	if (ent->client->sess.spectatorState == SPECTATOR_NOT && ent->client->switchTeamTime > level.time)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "NOSWITCH")));
		return;
	}

	// if they are playing a tournament game, count as a loss
	if ((level.gametype == GT_DUEL || level.gametype == GT_POWERDUEL)
		&& ent->client->sess.sessionTeam == TEAM_FREE)
	{
		//WTF???
		ent->client->sess.losses++;
	}
	// first set them to spectator
	if (ent->client->sess.spectatorState == SPECTATOR_NOT)
	{
		SetTeam(ent, "spectator");
		// fix: update team switch time only if team change really happend
		if (ent->client->sess.sessionTeam == TEAM_SPECTATOR)
			ent->client->switchTeamTime = level.time + 5000;
	}

	if (dir != 1 && dir != -1)
	{
		trap->Error(ERR_DROP, "Cmd_FollowCycle_f: bad dir %i", dir);
	}

	int clientNum = ent->client->sess.spectatorClient;
	const int original = clientNum;

	do
	{
		clientNum += dir;
		if (clientNum >= level.maxclients)
		{
			// Avoid /team follow1 crash
			if (looped)
			{
				break;
			}
			clientNum = 0;
			looped = qtrue;
		}
		if (clientNum < 0)
		{
			if (looped)
			{
				break;
			}
			clientNum = level.maxclients - 1;
			looped = qtrue;
		}

		// can only follow connected clients
		if (level.clients[clientNum].pers.connected != CON_CONNECTED)
		{
			continue;
		}

		// can't follow another spectator
		if (level.clients[clientNum].sess.sessionTeam == TEAM_SPECTATOR)
		{
			continue;
		}

		// can't follow another spectator
		if (level.clients[clientNum].tempSpectate >= level.time)
		{
			return;
		}

		// this is good, we can use it
		ent->client->sess.spectatorClient = clientNum;
		ent->client->sess.spectatorState = SPECTATOR_FOLLOW;
		return;
	} while (clientNum != original);

	// leave it where it was
}

static void Cmd_FollowNext_f(gentity_t* ent)
{
	Cmd_FollowCycle_f(ent, 1);
}

static void Cmd_FollowPrev_f(gentity_t* ent)
{
	Cmd_FollowCycle_f(ent, -1);
}

/*
==================
G_Say
==================
*/

static void G_SayTo(const gentity_t* ent, const gentity_t* other, const int mode, const int color, const char* name,
	const char* message,
	char* loc_msg)
{
	if (!other)
	{
		return;
	}
	if (!other->inuse)
	{
		return;
	}
	if (!other->client)
	{
		return;
	}
	if (other->client->pers.connected != CON_CONNECTED)
	{
		return;
	}
	if (mode == SAY_TEAM && !OnSameTeam(ent, other))
	{
		return;
	}
	if (mode == SAY_ALLY && ent != other && sje_is_ally(ent, other) == qfalse)
	{
		// allychat. Send it only to allies and to the player himself
		return;
	}

	if (level.gametype == GT_SIEGE &&
		ent->client && (ent->client->tempSpectate >= level.time || ent->client->sess.sessionTeam == TEAM_SPECTATOR) &&
		other->client->sess.sessionTeam != TEAM_SPECTATOR &&
		other->client->tempSpectate < level.time)
	{
		//siege temp spectators should not communicate to ingame players
		return;
	}

	if (loc_msg)
	{
		trap->SendServerCommand(other - g_entities, va("%s \"%s\" \"%s\" \"%c\" \"%s\" %i",
			mode == SAY_TEAM ? "ltchat" : "lchat",
			name, loc_msg, color, message, ent->s.number));
	}
	else
	{
		trap->SendServerCommand(other - g_entities, va("%s \"%s%c%c%s\" %i",
			mode == SAY_TEAM ? "tchat" : "chat",
			name, Q_COLOR_ESCAPE, color, message, ent->s.number));
	}
}

static void G_Say(const gentity_t* ent, const gentity_t* target, int mode, const char* chat_text)
{
	int color = 0;
	char name[64] = { 0 };
	// don't let text be too long for malicious reasons
	char text[MAX_SAY_TEXT] = { 0 };
	char location[64] = { 0 };
	char* loc_msg = NULL;

	{
		// an admin muted him (2026-11-18, Adminmute)
		const int muted = G_AdminMuteLeft(ent);
		if (muted)
		{
			trap->SendServerCommand(ent - g_entities, va("print \"^1You are muted%s%s.\n\"", muted > 0 ? " for " : "",
				muted > 0 ? G_AdminTimeText(muted) : ""));
			return;
		}
	}

	if (level.gametype < GT_TEAM && mode == SAY_TEAM)
	{
		mode = SAY_ALL;
	}

	Q_strncpyz(text, chat_text, sizeof text);

	Q_strstrip(text, "\n\r", "  ");

	switch (mode)
	{
	default:
	case SAY_ALL:
		G_LogPrintf("say: %s: %s\n", ent->client->pers.netname, text);
		Com_sprintf(name, sizeof name, "%s%c%c"EC": ", ent->client->pers.netname, Q_COLOR_ESCAPE, COLOR_WHITE);
		color = COLOR_GREEN;
		break;
	case SAY_TEAM:
		G_LogPrintf("sayteam: %s: %s\n", ent->client->pers.netname, text);
		if (Team_GetLocationMsg(ent, location, sizeof location))
		{
			Com_sprintf(name, sizeof name, EC"(%s%c%c"EC")"EC": ",
				ent->client->pers.netname, Q_COLOR_ESCAPE, COLOR_WHITE);
			loc_msg = location;
		}
		else
		{
			Com_sprintf(name, sizeof name, EC"(%s%c%c"EC")"EC": ",
				ent->client->pers.netname, Q_COLOR_ESCAPE, COLOR_WHITE);
		}
		color = COLOR_CYAN;
		break;
	case SAY_TELL:
		if (target && target->inuse && target->client && level.gametype >= GT_TEAM &&
			target->client->sess.sessionTeam == ent->client->sess.sessionTeam &&
			Team_GetLocationMsg(ent, location, sizeof location))
		{
			Com_sprintf(name, sizeof name, EC"[%s%c%c"EC"]"EC": ", ent->client->pers.netname, Q_COLOR_ESCAPE,
				COLOR_WHITE);
			loc_msg = location;
		}
		else
		{
			Com_sprintf(name, sizeof name, EC"[%s%c%c"EC"]"EC": ", ent->client->pers.netname, Q_COLOR_ESCAPE,
				COLOR_WHITE);
		}
		color = COLOR_MAGENTA;
		break;
	case SAY_ALLY: // say to allies
		G_LogPrintf("sayally: %s: %s\n", ent->client->pers.netname, text);
		Com_sprintf(name, sizeof name, EC"{%s%c%c"EC"}"EC": ", ent->client->pers.netname, Q_COLOR_ESCAPE, COLOR_WHITE);

		color = COLOR_WHITE;
		break;
	}

	if (target)
	{
		G_SayTo(ent, target, mode, color, name, text, loc_msg);
		return;
	}

	// echo the text to the console
	if (dedicated.integer)
	{
		trap->Print("%s%s\n", name, text);
	}

	// send it to all the appropriate clients
	for (int j = 0; j < level.maxclients; j++)
	{
		const gentity_t* other = &g_entities[j];
		G_SayTo(ent, other, mode, color, name, text, loc_msg);
	}
}

/*
==================
Cmd_Say_f
==================
*/
static void Cmd_Say_f(const gentity_t* ent)
{
	if (trap->Argc() < 2)
		return;

	char* p = ConcatArgs(1);

	if (strlen(p) >= MAX_SAY_TEXT)
	{
		p[MAX_SAY_TEXT - 1] = '\0';
		G_SecurityLogPrintf("Cmd_Say_f from %d (%s) has been truncated: %s\n", ent->s.number, ent->client->pers.netname,
			p);
	}

	G_Say(ent, NULL, SAY_ALL, p);
}

/*
==================
Cmd_SayTeam_f
==================
*/
static void Cmd_SayTeam_f(const gentity_t* ent)
{
	if (trap->Argc() < 2)
		return;

	char* p = ConcatArgs(1);

	if (strlen(p) >= MAX_SAY_TEXT)
	{
		p[MAX_SAY_TEXT - 1] = '\0';
		G_SecurityLogPrintf("Cmd_SayTeam_f from %d (%s) has been truncated: %s\n", ent->s.number,
			ent->client->pers.netname, p);
	}

	// if not in TEAM gametypes and player has allies, use allychat (SAY_ALLY) instead of SAY_ALL
	if (sje_number_of_allies(ent) > 0)
		G_Say(ent, NULL, level.gametype >= GT_TEAM ? SAY_TEAM : SAY_ALLY, p);
	else
		G_Say(ent, NULL, level.gametype >= GT_TEAM ? SAY_TEAM : SAY_ALL, p);
}

/*
==================
Cmd_Tell_f
==================
*/
static void Cmd_Tell_f(const gentity_t* ent)
{
	char arg[MAX_TOKEN_CHARS] = { 0 };

	if (trap->Argc() < 3)
	{
		trap->SendServerCommand(ent - g_entities, "print \"Usage: tell <player id> <message>\n\"");
		return;
	}

	trap->Argv(1, arg, sizeof arg);
	const int target_num = clientNumberFromString(ent, arg, qfalse);
	if (target_num == -1)
	{
		return;
	}

	const gentity_t* target = &g_entities[target_num];
	if (!target->inuse || !target->client)
	{
		return;
	}

	char* p = ConcatArgs(2);

	if (strlen(p) >= MAX_SAY_TEXT)
	{
		p[MAX_SAY_TEXT - 1] = '\0';
		G_SecurityLogPrintf("Cmd_Tell_f from %d (%s) has been truncated: %s\n", ent->s.number,
			ent->client->pers.netname, p);
	}

	G_LogPrintf("tell: %s to %s: %s\n", ent->client->pers.netname, target->client->pers.netname, p);
	G_Say(ent, target, SAY_TELL, p);
	// don't tell to the player self if it was already directed to this player
	// also don't send the chat back to a bot
	if (ent != target && !(ent->r.svFlags & SVF_BOT))
	{
		G_Say(ent, ent, SAY_TELL, p);
	}
}

//siege voice command
static void Cmd_VoiceCommand_f(gentity_t* ent)
{
	char arg[MAX_TOKEN_CHARS] = { 0 };
	char content[MAX_TOKEN_CHARS] = { 0 };
	int i = 0;

	strcpy(content, "");

	if (G_AdminMuteLeft(ent))
	{
		return; // muted by an admin (2026-11-18)
	}

	if (trap->Argc() < 2)
	{
		// other gamemodes will show info of how to use the voice_cmd
		if (level.gametype < GT_TEAM)
		{
			for (i = 0; i < MAX_CUSTOM_SIEGE_SOUNDS; i++)
			{
				strcpy(content, va("%s%s\n", content, bg_customSiegeSoundNames[i]));
			}
			trap->SendServerCommand(ent - g_entities,
				va(
					"print \"Usage: /voice_cmd <arg> [f]\nThe f argument is optional, it will make the command use female voice.\nThe arg may be one of the following:\n %s\"",
					content));
		}
		return;
	}

	if (ent->client->sess.sessionTeam == TEAM_SPECTATOR ||
		ent->client->tempSpectate >= level.time)
	{
		trap->SendServerCommand(ent - g_entities,
			va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "NOVOICECHATASSPEC")));
		return;
	}

	trap->Argv(1, arg, sizeof arg);

	if (arg[0] == '*')
	{
		//hmm.. don't expect a * to be prepended already. maybe someone is trying to be sneaky.
		return;
	}

	const char* s = va("*%s", arg);

	//now, make sure it's a valid sound to be playing like this.. so people can't go around
	//screaming out death sounds or whatever.
	while (i < MAX_CUSTOM_SIEGE_SOUNDS)
	{
		if (!bg_customSiegeSoundNames[i])
		{
			break;
		}
		if (!Q_stricmp(bg_customSiegeSoundNames[i], s))
		{
			//it matches this one, so it's ok
			break;
		}
		i++;
	}

	if (i == MAX_CUSTOM_SIEGE_SOUNDS || !bg_customSiegeSoundNames[i])
	{
		//didn't find it in the list
		return;
	}

	if (level.gametype >= GT_TEAM)
	{
		gentity_t* te = G_TempEntity(vec3_origin, EV_VOICECMD_SOUND);
		te->s.groundEntityNum = ent->s.number;
		te->s.eventParm = G_SoundIndex((char*)bg_customSiegeSoundNames[i]);
		te->r.svFlags |= SVF_BROADCAST;
	}
	else
	{
		// in other gamemodes that are not Team ones, just do a G_Sound call to each allied player
		char voice_dir[32] = { 0 };

		strcpy(voice_dir, "mp_generic_male");

		if (trap->Argc() == 3)
		{
			char arg2[MAX_TOKEN_CHARS] = { 0 };
			trap->Argv(2, arg2, sizeof arg2);
			if (Q_stricmp(arg2, "f") == 0)
				strcpy(voice_dir, "mp_generic_female");
		}

		G_Sound(ent, CHAN_VOICE, G_SoundIndex(va("sound/chars/%s/misc/%s.mp3", voice_dir, arg)));

		for (i = 0; i < MAX_CLIENTS; i++)
		{
			if (sje_is_ally(ent, &g_entities[i]) == qtrue)
			{
				trap->SendServerCommand(i, va("chat \"%s: ^3%s\"", ent->client->pers.netname, arg));
				G_Sound(&g_entities[i], CHAN_VOICE, G_SoundIndex(va("sound/chars/%s/misc/%s.mp3", voice_dir, arg)));
			}
		}
	}
}

static char* gc_orders[] = {
	"hold your position",
	"hold this position",
	"come here",
	"cover me",
	"guard location",
	"search and destroy",
	"report"
};
static size_t numgc_orders = ARRAY_LEN(gc_orders);

static void Cmd_GameCommand_f(const gentity_t* ent)
{
	char arg[MAX_TOKEN_CHARS] = { 0 };

	if (trap->Argc() != 3)
	{
		trap->SendServerCommand(ent - g_entities,
			va("print \"Usage: gc <player id> <order 0-%d>\n\"", numgc_orders - 1));
		return;
	}

	trap->Argv(2, arg, sizeof arg);
	const unsigned int order = atoi(arg);

	if (order >= numgc_orders)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"Bad order: %i\n\"", order));
		return;
	}

	trap->Argv(1, arg, sizeof arg);
	const int target_num = clientNumberFromString(ent, arg, qfalse);
	if (target_num == -1)
		return;

	const gentity_t* target = &g_entities[target_num];
	if (!target->inuse || !target->client)
		return;

	G_LogPrintf("tell: %s to %s: %s\n", ent->client->pers.netname, target->client->pers.netname, gc_orders[order]);
	G_Say(ent, target, SAY_TELL, gc_orders[order]);
	// don't tell to the player self if it was already directed to this player
	// also don't send the chat back to a bot
	if (ent != target && !(ent->r.svFlags & SVF_BOT))
		G_Say(ent, ent, SAY_TELL, gc_orders[order]);
}

/*
==================
Cmd_Where_f
==================
*/
static void Cmd_Where_f(const gentity_t* ent)
{
	//JAC: This wasn't working for non-spectators since s.origin doesn't update for active players.
	if (ent->client && ent->client->sess.sessionTeam != TEAM_SPECTATOR)
	{
		//active players use currentOrigin
		trap->SendServerCommand(ent - g_entities, va("print \"%s\n\"", vtos(ent->r.currentOrigin)));
	}
	else
	{
		trap->SendServerCommand(ent - g_entities, va("print \"%s\n\"", vtos(ent->s.origin)));
	}
	//trap->SendServerCommand( ent-g_entities, va("print \"%s\n\"", vtos( ent->s.origin ) ) );
}

static const char* gameNames[] = {
	"Free For All",
	"Holocron FFA",
	"Jedi Master",
	"Duel",
	"Power Duel",
	"Missions", // GT_SINGLE_PLAYER (as the menus' gameinfo.txt)
	"Team FFA",
	"Siege",
	"Capture the Flag",
	"Capture the Ysalamiri"
};

/*
==================
Cmd_CallVote_f
==================
*/
extern void SiegeClearSwitchData(void); //g_saga.c

static qboolean G_VoteCapturelimit(gentity_t* ent, int num_args, const char* arg1, const char* arg2)
{
	const int n = Com_Clampi(0, 0x7FFFFFFF, atoi(arg2));
	Com_sprintf(level.voteString, sizeof level.voteString, "%s %i", arg1, n);
	Com_sprintf(level.voteDisplayString, sizeof level.voteDisplayString, "%s", level.voteString);
	Q_strncpyz(level.voteStringClean, level.voteString, sizeof level.voteStringClean);
	return qtrue;
}

static qboolean G_VoteClientkick(const gentity_t* ent, int num_args, const char* arg1, const char* arg2)
{
	const int n = atoi(arg2);

	if (n < 0 || n >= level.maxclients)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"invalid client number %d.\n\"", n));
		return qfalse;
	}

	if (g_entities[n].client->pers.connected == CON_DISCONNECTED)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"there is no client with the client number %d.\n\"", n));
		return qfalse;
	}

	Com_sprintf(level.voteString, sizeof level.voteString, "%s %s", arg1, arg2);
	Com_sprintf(level.voteDisplayString, sizeof level.voteDisplayString, "%s %s", arg1,
		g_entities[n].client->pers.netname);
	Q_strncpyz(level.voteStringClean, level.voteString, sizeof level.voteStringClean);
	return qtrue;
}

static qboolean G_VoteFraglimit(gentity_t* ent, int num_args, const char* arg1, const char* arg2)
{
	const int n = Com_Clampi(0, 0x7FFFFFFF, atoi(arg2));
	Com_sprintf(level.voteString, sizeof level.voteString, "%s %i", arg1, n);
	Com_sprintf(level.voteDisplayString, sizeof level.voteDisplayString, "%s", level.voteString);
	Q_strncpyz(level.voteStringClean, level.voteString, sizeof level.voteStringClean);
	return qtrue;
}

static qboolean G_VoteGametype(const gentity_t* ent, int num_args, const char* arg1, const char* arg2)
{
	int gt = atoi(arg2);

	// ffa, ctf, tdm, etc
	if (arg2[0] && isalpha(arg2[0]))
	{
		gt = BG_GetGametypeForString(arg2);
		if (gt == -1)
		{
			trap->SendServerCommand(ent - g_entities,
				va("print \"Gametype (%s) unrecognised, defaulting to FFA/Deathmatch\n\"", arg2));
			gt = GT_FFA;
		}
	}
	// numeric but out of range
	else if (gt < 0 || gt >= GT_MAX_GAME_TYPE)
	{
		trap->SendServerCommand(ent - g_entities,
			va("print \"Gametype (%i) is out of range, defaulting to FFA/Deathmatch\n\"", gt));
		gt = GT_FFA;
	}

	// GT_SINGLE_PLAYER ("Missions", the SP maps in co-op) can be voted for, as it can be chosen in the menus
	// (ui/SJE_MP/gameinfo.txt): the next map comes from the arenas typed "missions" (G_RefreshNextMap)

	level.votingGametype = qtrue;
	level.votingGametypeTo = gt;

	Com_sprintf(level.voteString, sizeof level.voteString, "%s %d", arg1, gt);
	Com_sprintf(level.voteDisplayString, sizeof level.voteDisplayString, "%s %s", arg1, gameNames[gt]);
	Q_strncpyz(level.voteStringClean, level.voteString, sizeof level.voteStringClean);
	return qtrue;
}

static qboolean G_VoteKick(const gentity_t* ent, int num_args, const char* arg1, const char* arg2)
{
	const int clientid = clientNumberFromString(ent, arg2, qtrue);

	if (clientid == -1)
		return qfalse;

	const gentity_t* target = &g_entities[clientid];
	if (!target || !target->inuse || !target->client)
		return qfalse;

	Com_sprintf(level.voteString, sizeof level.voteString, "clientkick %d", clientid);
	Com_sprintf(level.voteDisplayString, sizeof level.voteDisplayString, "kick %s", target->client->pers.netname);
	Q_strncpyz(level.voteStringClean, level.voteString, sizeof level.voteStringClean);
	return qtrue;
}

const char* G_GetArenaInfoByMap(const char* map);

static void Cmd_MapList_f(const gentity_t* ent)
{
	int toggle = 0;
	char map[24] = "--", buf[512] = { 0 };

	Q_strcat(buf, sizeof buf, "Map list:");

	for (int i = 0; i < level.arenas.num; i++)
	{
		Q_strncpyz(map, Info_ValueForKey(level.arenas.infos[i], "map"), sizeof map);
		Q_StripColor(map);

		if (G_DoesMapSupportGametype(map, level.gametype))
		{
			const char* tmpMsg = va(" ^%c%s", ++toggle & 1 ? COLOR_GREEN : COLOR_YELLOW, map);
			if (strlen(buf) + strlen(tmpMsg) >= sizeof buf)
			{
				trap->SendServerCommand(ent - g_entities, va("print \"%s\"", buf));
				buf[0] = '\0';
			}
			Q_strcat(buf, sizeof buf, tmpMsg);
		}
	}

	trap->SendServerCommand(ent - g_entities, va("print \"%s\n\"", buf));
}

static qboolean G_VoteMap(const gentity_t* ent, const int num_args, const char* arg1, const char* arg2)
{
	char s[MAX_CVAR_VALUE_STRING] = { 0 }, bsp_name[MAX_QPATH] = { 0 }, * map_name = NULL, * map_name2 = NULL;
	fileHandle_t fp = NULL_FILE;

	// didn't specify a map, show available maps
	if (num_args < 3)
	{
		Cmd_MapList_f(ent);
		return qfalse;
	}

	if (strchr(arg2, '\\'))
	{
		trap->SendServerCommand(ent - g_entities, "print \"Can't have mapnames with a \\\n\"");
		return qfalse;
	}

	Com_sprintf(bsp_name, sizeof bsp_name, "maps/%s.bsp", arg2);
	if (trap->FS_Open(bsp_name, &fp, FS_READ) <= 0)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"Can't find map %s on server\n\"", bsp_name));
		if (fp != NULL_FILE)
			trap->FS_Close(fp);
		return qfalse;
	}
	trap->FS_Close(fp);

	if (!G_DoesMapSupportGametype(arg2, level.gametype))
	{
		trap->SendServerCommand(ent - g_entities,
			va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "NOVOTE_MAPNOTSUPPORTEDBYGAME")));
		return qfalse;
	}

	// preserve the map rotation
	trap->Cvar_VariableStringBuffer("nextmap", s, sizeof s);
	if (*s)
		Com_sprintf(level.voteString, sizeof level.voteString, "%s %s; set nextmap \"%s\"", arg1, arg2, s);
	else
		Com_sprintf(level.voteString, sizeof level.voteString, "%s %s", arg1, arg2);

	const char* arena_info = G_GetArenaInfoByMap(arg2);
	if (arena_info)
	{
		map_name = Info_ValueForKey(arena_info, "longname");
		map_name2 = Info_ValueForKey(arena_info, "map");
	}

	if (!map_name || !map_name[0])
		map_name = "ERROR";

	if (!map_name2 || !map_name2[0])
		map_name2 = "ERROR";

	Com_sprintf(level.voteDisplayString, sizeof level.voteDisplayString, "map %s (%s)", map_name, map_name2);
	Q_strncpyz(level.voteStringClean, level.voteString, sizeof level.voteStringClean);
	return qtrue;
}

static qboolean G_VoteMapRestart(gentity_t* ent, const int num_args, const char* arg1, const char* arg2)
{
	int n = Com_Clampi(0, 60, atoi(arg2));
	if (num_args < 3)
		n = 5;
	Com_sprintf(level.voteString, sizeof level.voteString, "%s %i", arg1, n);
	Q_strncpyz(level.voteDisplayString, level.voteString, sizeof level.voteDisplayString);
	Q_strncpyz(level.voteStringClean, level.voteString, sizeof level.voteStringClean);
	return qtrue;
}

static qboolean G_VoteNextmap(const gentity_t* ent, int num_args, const char* arg1, const char* arg2)
{
	char s[MAX_CVAR_VALUE_STRING] = { 0 };

	trap->Cvar_VariableStringBuffer("nextmap", s, sizeof s);
	if (!*s)
	{
		trap->SendServerCommand(ent - g_entities, "print \"nextmap not set.\n\"");
		return qfalse;
	}
	SiegeClearSwitchData();
	Com_sprintf(level.voteString, sizeof level.voteString, "vstr nextmap");
	Q_strncpyz(level.voteDisplayString, level.voteString, sizeof level.voteDisplayString);
	Q_strncpyz(level.voteStringClean, level.voteString, sizeof level.voteStringClean);
	return qtrue;
}

static qboolean G_VoteTimelimit(gentity_t* ent, int num_args, const char* arg1, const char* arg2)
{
	const float tl = Com_Clamp(0.0f, 35790.0f, atof(arg2));
	if (Q_isintegral(tl))
		Com_sprintf(level.voteString, sizeof level.voteString, "%s %i", arg1, (int)tl);
	else
		Com_sprintf(level.voteString, sizeof level.voteString, "%s %.3f", arg1, tl);
	Q_strncpyz(level.voteDisplayString, level.voteString, sizeof level.voteDisplayString);
	Q_strncpyz(level.voteStringClean, level.voteString, sizeof level.voteStringClean);
	return qtrue;
}

static qboolean G_VoteWarmup(gentity_t* ent, int num_args, const char* arg1, const char* arg2)
{
	const int n = Com_Clampi(0, 1, atoi(arg2));
	Com_sprintf(level.voteString, sizeof level.voteString, "%s %i", arg1, n);
	Q_strncpyz(level.voteDisplayString, level.voteString, sizeof level.voteDisplayString);
	Q_strncpyz(level.voteStringClean, level.voteString, sizeof level.voteStringClean);
	return qtrue;
}

typedef struct voteString_s
{
	const char* string;
	const char* aliases; // space delimited list of aliases, will always show the real vote string
	qboolean(*func)(gentity_t* ent, int num_args, const char* arg1, const char* arg2);
	int num_args; // number of REQUIRED arguments, not total/optional arguments
	uint32_t validGT; // bit-flag of valid gametypes
	qboolean voteDelay; // if true, will delay executing the vote string after it's accepted by g_voteDelay
	const char* shortHelp; // NULL if no arguments needed
} voteString_t;

static voteString_t validVoteStrings[] = {
	//	vote string				aliases										# args	valid gametypes							exec delay		short help
	{ "capturelimit", "caps", G_VoteCapturelimit, 1, GTB_CTF | GTB_CTY, qtrue, "<num>" },
	{ "clientkick", NULL, G_VoteClientkick, 1, GTB_ALL, qfalse, "<clientNum>" },
	{ "fraglimit", "frags", G_VoteFraglimit, 1, GTB_ALL & ~(GTB_SIEGE | GTB_CTF | GTB_CTY), qtrue, "<num>" },
	{ "g_doWarmup", "dowarmup warmup", G_VoteWarmup, 1, GTB_ALL, qtrue, "<0-1>" },
	{ "g_gametype", "gametype gt mode", G_VoteGametype, 1, GTB_ALL, qtrue, "<num or name>" },
	{ "kick", NULL, G_VoteKick, 1, GTB_ALL, qfalse, "<client name>" },
	{ "map", NULL, G_VoteMap, 0, GTB_ALL, qtrue, "<name>" },
	{ "map_restart", "restart", G_VoteMapRestart, 0, GTB_ALL, qtrue, "<optional delay>" },
	{ "nextmap", NULL, G_VoteNextmap, 0, GTB_ALL, qtrue, NULL },
	{ "timelimit", "time", G_VoteTimelimit, 1, GTB_ALL & ~GTB_SIEGE, qtrue, "<num>" },
};
static const int validVoteStringsSize = ARRAY_LEN(validVoteStrings);

// the votes players may call, one bit each. 1 is the default and what the configs hold: it means all votes, not only the
// first in the list
static int G_AllowedVotes(void)
{
	return g_allowVote.integer == 1 ? (1 << validVoteStringsSize) - 1 : g_allowVote.integer;
}

void Svcmd_ToggleAllowVote_f(void)
{
	if (trap->Argc() == 1)
	{
		for (int i = 0; i < validVoteStringsSize; i++)
		{
			if (G_AllowedVotes() & 1 << i) trap->Print("%2d [X] %s\n", i, validVoteStrings[i].string);
			else trap->Print("%2d [ ] %s\n", i, validVoteStrings[i].string);
		}
		return;
	}
	char arg[8] = { 0 };

	trap->Argv(1, arg, sizeof arg);
	const int index = atoi(arg);

	if (index < 0 || index >= validVoteStringsSize)
	{
		Com_Printf("ToggleAllowVote: Invalid range: %i [0, %i]\n", index, validVoteStringsSize - 1);
		return;
	}

	int votes = 1 << index ^ G_AllowedVotes() & (1 << validVoteStringsSize) - 1;
	if (votes == 1)
	{
		votes |= 1 << validVoteStringsSize; // only the first vote: a plain 1 means all votes
	}

	trap->Cvar_Set("g_allowVote", va("%i", votes));
	trap->Cvar_Update(&g_allowVote);

	Com_Printf("%s %s^7\n", validVoteStrings[index].string,
		G_AllowedVotes() & 1 << index ? "^2Enabled" : "^1Disabled");
}

static void CG_AdminMenu(gentity_t* ent)
{
	if (!(ent->r.svFlags & SVF_ADMIN))
	{
		trap->SendServerCommand(ent - g_entities, "print \"Must login with /adminlogin (password)\n\"");
		return;
	}

	trap->SendServerCommand(ent - g_entities, "openadminmenu");
}

static void Cmd_ChangeMap(gentity_t* ent)
{
	char   arg1[MAX_STRING_CHARS] = { 0 };

	if (!(ent->r.svFlags & SVF_ADMIN))
	{
		trap->SendServerCommand(ent - g_entities, "print \"Must login with /adminlogin (password)\n\"");
		return;
	}

	// The arguments come from the client and go into the server command buffer:
	// only accept a gametype number and a map name without command separators.
	char   arg2[MAX_STRING_CHARS] = { 0 };
	trap->Argv(1, arg1, sizeof(arg1));
	trap->Argv(2, arg2, sizeof(arg2));
	const int gametype = atoi(arg1);
	if (!arg1[0] || gametype < 0 || gametype >= GT_MAX_GAME_TYPE ||
		!arg2[0] || strpbrk(arg2, ";\"\n\r"))
	{
		trap->SendServerCommand(ent - g_entities, "print \"Usage: /Adminchangemap <gametype number> <map name> [allow NPCs 0/1] [bots]\n\"");
		return;
	}
	// (2026-12-12) the admin menu's Allow NPCs and Bots, as the launcher: g_allowNPC, and bot_minplayers (none in
	// Missions). Both optional: a typed "Adminchangemap <type> <map>" leaves them as they are
	{
		char arg3[16] = { 0 }, arg4[16] = { 0 };

		trap->Argv(3, arg3, sizeof arg3);
		trap->Argv(4, arg4, sizeof arg4);
		if (arg3[0])
		{
			trap->Cvar_Set("g_allowNPC", atoi(arg3) ? "1" : "0");
		}
		if (gametype == GT_SINGLE_PLAYER)
		{
			trap->Cvar_Set("bot_minplayers", "0"); // no bots on the missions (the launcher's rule)
		}
		else if (arg4[0])
		{
			const int bots = atoi(arg4);

			trap->Cvar_Set("bot_minplayers", va("%d", bots < 0 ? 0 : bots > MAX_CLIENTS - 1 ? MAX_CLIENTS - 1 : bots));
		}
	}
	trap->SendConsoleCommand(EXEC_APPEND, va("g_gametype %i\n", gametype));
	G_LogPrintf("ChangeMap admin command executed by SERVER to GAMETYPE:%i", gametype);
	trap->SendConsoleCommand(EXEC_APPEND, va("map %s\n", arg2));
	G_LogPrintf(" MAP:%s.\n", arg2);
}

static void Cmd_Punish(gentity_t* ent)
{
	int client_id = -1;
	char   arg1[MAX_STRING_CHARS] = { 0 };

	if (!(ent->r.svFlags & SVF_ADMIN))
	{
		trap->SendServerCommand(ent - g_entities, "print \"Must login with /adminlogin (password)\n\"");
		return;
	}

	trap->Argv(1, arg1, sizeof(arg1));
	client_id = G_ClientNumberFromArg(arg1);

	if (client_id == -1)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"Can't find client ID for %s\n\"", arg1));
		return;
	}
	if (client_id == -2)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"Ambiguous client ID for %s\n\"", arg1));
		return;
	}
	if (client_id >= MAX_CLIENTS || client_id < 0)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"Bad client ID for %s\n\"", arg1));
		return;
	}
	// either we have the client id or the string did not match
	if (!g_entities[client_id].inuse)
	{ // check to make sure client slot is in use
		trap->SendServerCommand(ent - g_entities, va("print \"Client %s is not active\n\"", arg1));
		return;
	}
	if (client_id != ent->s.number && g_entities[client_id].r.svFlags & SVF_ADMIN)
	{ // admins can't kick or punish each other (2026-11-18)
		trap->SendServerCommand(ent - g_entities, va("print \"%s^7 is an admin.\n\"", g_entities[client_id].client->pers.netname));
		return;
	}
	if (g_entities[client_id].client->ps.duelInProgress == 1)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"Client is currently dueling. Please wait for them to finish.\n\""));
		return;
	}

	if (g_entities[client_id].health > 0)
	{
		gentity_t* kEnt = &g_entities[client_id];

		G_ScreenShake(g_entities[client_id].client->ps.origin, &g_entities[client_id], 3.0f, 2000, qtrue);

		G_LogPrintf("Punishment admin command executed by %s on %s.\n", ent->client->pers.netname, g_entities[client_id].client->pers.netname);

		trap->SendServerCommand(-1, va("cp \"%s^7\n%s\n\"", g_entities[client_id].client->pers.netname, g_adminpunishment_saying.string));

		g_entities[client_id].client->ps.velocity[2] += 1000;
		g_entities[client_id].client->pers.isbeingpunished = 1;
		g_entities[client_id].client->ps.forceDodgeAnim = 0;
		g_entities[client_id].client->ps.forceHandExtend = HANDEXTEND_KNOCKDOWN;
		g_entities[client_id].client->ps.forceHandExtendTime = level.time + Q3_INFINITE;
		g_entities[client_id].client->ps.quickerGetup = qfalse;

		if (kEnt->inuse && kEnt->client)
		{
			g_entities[client_id].flags &= ~FL_GODMODE;
			g_entities[client_id].client->ps.stats[STAT_HEALTH] = kEnt->health = -99999;
			player_die(kEnt, kEnt, kEnt, 100000, MOD_SUICIDE);
		}
	}
	else
	{
		return;
	}
}

static void Cmd_Kick(gentity_t* ent)
{
	int client_id = -1;
	char   arg1[MAX_STRING_CHARS] = { 0 };

	if (!(ent->r.svFlags & SVF_ADMIN))
	{
		trap->SendServerCommand(ent - g_entities, "print \"Must login with /adminlogin (password)\n\"");
		return;
	}

	trap->Argv(1, arg1, sizeof(arg1));
	client_id = G_ClientNumberFromArg(arg1);

	if (client_id == -1)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"Can't find client ID for %s\n\"", arg1));
		return;
	}
	if (client_id == -2)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"Ambiguous client ID for %s\n\"", arg1));
		return;
	}
	if (client_id >= MAX_CLIENTS || client_id < 0)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"Bad client ID for %s\n\"", arg1));
		return;
	}
	// either we have the client id or the string did not match
	if (!g_entities[client_id].inuse)
	{ // check to make sure client slot is in use
		trap->SendServerCommand(ent - g_entities, va("print \"Client %s is not active\n\"", arg1));
		return;
	}
	if (client_id != ent->s.number && g_entities[client_id].r.svFlags & SVF_ADMIN)
	{ // admins can't kick or punish each other (2026-11-18)
		trap->SendServerCommand(ent - g_entities, va("print \"%s^7 is an admin.\n\"", g_entities[client_id].client->pers.netname));
		return;
	}
	if (client_id == ent->client->ps.clientNum)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"You cant kick yourself.\n\""));
		return;
	}
	if (g_entities[client_id].client->sess.spectatorState == SPECTATOR_FOLLOW)
	{
		g_entities[client_id].client->sess.spectatorState = SPECTATOR_FREE;
	}
	trap->DropClient(client_id, "was Kicked");

	G_LogPrintf("Kick command executed by %s on %s.\n", ent->client->pers.netname, g_entities[client_id].client->pers.netname);
}

// ---------------------------------------------------------------------------------------------------------------
// More admin commands (2026-11-18, DH; ideas from Jedi Knight Galaxies' admin system): bans, mutes, admin messages,
// a status list, noclip and teleports. g_svcmds.c keeps the ban / mute / login lock list. All in the admin menu.
// ---------------------------------------------------------------------------------------------------------------
static qboolean Admin_Check(const gentity_t* ent)
{
	if (!(ent->r.svFlags & SVF_ADMIN))
	{
		trap->SendServerCommand(ent - g_entities, "print \"Must login with /adminlogin (password)\n\"");
		return qfalse;
	}
	return qtrue;
}

// The player an admin command names (client number or name); NULL after telling the admin why not. protect: not
// another admin and not himself (kick, punish, ban, mute)
static gentity_t* Admin_Target(const gentity_t* ent, const char* arg, const qboolean protect)
{
	char name[MAX_STRING_CHARS] = { 0 };
	gentity_t* target = NULL;
	int client_id = 0;

	if (!arg || !arg[0])
	{
		trap->SendServerCommand(ent - g_entities, "print \"No player given.\n\"");
		return NULL;
	}
	Q_strncpyz(name, arg, sizeof name);
	client_id = G_ClientNumberFromArg(name);
	if (client_id == -1)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"Can't find client ID for %s\n\"", name));
		return NULL;
	}
	if (client_id == -2)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"Ambiguous client ID for %s\n\"", name));
		return NULL;
	}
	if (client_id < 0 || client_id >= MAX_CLIENTS)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"Bad client ID for %s\n\"", name));
		return NULL;
	}
	target = &g_entities[client_id];
	if (!target->inuse || !target->client || target->client->pers.connected == CON_DISCONNECTED)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"Client %s is not active\n\"", name));
		return NULL;
	}
	if (protect && target == ent)
	{
		trap->SendServerCommand(ent - g_entities, "print \"You can't do that to yourself.\n\"");
		return NULL;
	}
	if (protect && target->r.svFlags & SVF_ADMIN)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"%s^7 is an admin.\n\"", target->client->pers.netname));
		return NULL;
	}
	return target;
}

// the admin's own text (a reason, a message) with the characters that would break a server command taken out
static void Admin_CleanText(char* text)
{
	Q_strstrip(text, "\"\n\r;%", "'    ");
}

void Admin_PrintHelp(const gentity_t* ent)
{
	trap->SendServerCommand(ent - g_entities, "print \""
		"^3Admin commands (^7Adminmenu^3 opens the admin menu):\n"
		"^7Adminlogout ^5- log out\n"
		"^7Adminkick <player>   Adminpunish <player>\n"
		"^7Adminban <player> [time] [reason] ^5- time 30m, 2h, 7d or 0 = permanent (none = 1 day)\n"
		"^7Adminbanlist   Adminunban <id> ^5- the bans, mutes and login locks / lift one\n"
		"^7Adminmute <player> [time] [reason]   Adminunmute <player> ^5- chat and voice (none = 10 minutes)\n"
		"^7Adminsay <text>   Admintell <player> <text> ^5- admin messages\n"
		"^7Adminstatus ^5- players, IPs, admins and mutes\n"
		"^7Adminnoclip   Admingoto <player>   Adminbring <player>\n"
		"^7Admingrant <player>   Adminrevoke <player> ^5- make him admin / take it back\n"
		"^7Adminchangemap <gametype number> <map>\n"
		"^7Adminnpc spawn <NPC> / kill\n"
		// (2026-12-10: these were printed to everybody by the ui at start-up, ui_main.c; now admins only)
		"------Type (seta cl_noprint 0) to see text------\n"
		"------Type (helpdebug) to open debug command list------\n"
		"------Type (Adminlogin <password>) to log in as admin------\n\"");
}

// "Adminban <player> [time] [reason]"
static void Cmd_AdminBan_f(gentity_t* ent)
{
	char arg[MAX_STRING_CHARS] = { 0 }, reason[ADMINLIST_REASON] = { 0 };
	gentity_t* target = NULL;
	int seconds = 0, id = 0;
	const char* time_text = NULL;

	if (!Admin_Check(ent))
	{
		return;
	}
	if (trap->Argc() < 2)
	{
		trap->SendServerCommand(ent - g_entities, "print \"Usage: /Adminban <player> [time: 30m, 2h, 7d, 0 = permanent; none = 1d] [reason]\n\"");
		return;
	}
	trap->Argv(1, arg, sizeof arg);
	target = Admin_Target(ent, arg, qtrue);
	if (!target)
	{
		return;
	}
	trap->Argv(2, arg, sizeof arg);
	seconds = G_AdminParseDuration(arg);
	if (seconds == -2)
	{
		seconds = 86400;
	}
	if (seconds < 0)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"Bad time '%s' (30m, 2h, 7d, 0 = permanent)\n\"", arg));
		return;
	}
	Q_strncpyz(reason, trap->Argc() > 3 ? ConcatArgs(3) : "", sizeof reason);
	Admin_CleanText(reason);
	time_text = G_AdminTimeText(seconds);
	id = G_AdminListAdd('B', target->client->sess.IP, seconds, reason);
	if (id < 0)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"%s^7 has no IP address to ban (a bot or the host): kicked instead.\n\"",
			target->client->pers.netname));
	}
	G_LogPrintf("Admin %s banned %s [%s] (%s): %s\n", ent->client->pers.netname, target->client->pers.netname,
		target->client->sess.IP, time_text, reason);
	trap->SendServerCommand(-1, va("print \"%s^7 was banned by %s^7 (%s)%s%s\n\"", target->client->pers.netname,
		ent->client->pers.netname, time_text, reason[0] ? ": " : ".", reason));
	trap->DropClient(target - g_entities, va("was banned (%s)%s%s", time_text, reason[0] ? ": " : "", reason));
}

// "Adminunban <id>": a ban, a mute or a login lock, by its number in Adminbanlist
static void Cmd_AdminUnban_f(gentity_t* ent)
{
	char arg[MAX_STRING_CHARS] = { 0 };
	char type = 0;

	if (!Admin_Check(ent))
	{
		return;
	}
	trap->Argv(1, arg, sizeof arg);
	if (!arg[0] || atoi(arg) <= 0)
	{
		trap->SendServerCommand(ent - g_entities, "print \"Usage: /Adminunban <id> (/Adminbanlist shows them)\n\"");
		return;
	}
	type = G_AdminListRemove(atoi(arg));
	if (!type)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"No entry %i in the admin list (/Adminbanlist)\n\"", atoi(arg)));
		return;
	}
	G_LogPrintf("Admin %s lifted admin list entry %i (%c)\n", ent->client->pers.netname, atoi(arg), type);
	trap->SendServerCommand(ent - g_entities, va("print \"%s %i lifted.\n\"",
		type == 'B' ? "Ban" : type == 'M' ? "Mute" : "Admin login lock", atoi(arg)));
}

static void Cmd_AdminBanList_f(gentity_t* ent)
{
	if (!Admin_Check(ent))
	{
		return;
	}
	G_AdminListPrint(ent - g_entities);
}

// "Adminmute <player> [time] [reason]": his chat and voice commands are dropped
static void Cmd_AdminMute_f(gentity_t* ent)
{
	char arg[MAX_STRING_CHARS] = { 0 }, reason[ADMINLIST_REASON] = { 0 };
	gentity_t* target = NULL;
	int seconds = 0;
	const char* time_text = NULL;

	if (!Admin_Check(ent))
	{
		return;
	}
	if (trap->Argc() < 2)
	{
		trap->SendServerCommand(ent - g_entities, "print \"Usage: /Adminmute <player> [time: 10m, 1h, 0 = permanent; none = 10m] [reason]\n\"");
		return;
	}
	trap->Argv(1, arg, sizeof arg);
	target = Admin_Target(ent, arg, qtrue);
	if (!target)
	{
		return;
	}
	trap->Argv(2, arg, sizeof arg);
	seconds = G_AdminParseDuration(arg);
	if (seconds == -2)
	{
		seconds = 600;
	}
	if (seconds < 0)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"Bad time '%s' (10m, 1h, 0 = permanent)\n\"", arg));
		return;
	}
	Q_strncpyz(reason, trap->Argc() > 3 ? ConcatArgs(3) : "", sizeof reason);
	Admin_CleanText(reason);
	time_text = G_AdminTimeText(seconds);
	if (G_AdminListAdd('M', target->client->sess.IP, seconds, reason) < 0)
	{
		target->client->pers.adminMuted = qtrue; // no IP (a bot): for this map
	}
	G_LogPrintf("Admin %s muted %s [%s] (%s): %s\n", ent->client->pers.netname, target->client->pers.netname,
		target->client->sess.IP, time_text, reason);
	trap->SendServerCommand(-1, va("print \"%s^7 was muted by %s^7 (%s)%s%s\n\"", target->client->pers.netname,
		ent->client->pers.netname, time_text, reason[0] ? ": " : ".", reason));
}

static void Cmd_AdminUnmute_f(gentity_t* ent)
{
	char arg[MAX_STRING_CHARS] = { 0 };
	gentity_t* target = NULL;

	if (!Admin_Check(ent))
	{
		return;
	}
	trap->Argv(1, arg, sizeof arg);
	target = Admin_Target(ent, arg, qfalse);
	if (!target)
	{
		return;
	}
	G_AdminListRemoveIP('M', target->client->sess.IP);
	target->client->pers.adminMuted = qfalse;
	G_LogPrintf("Admin %s unmuted %s\n", ent->client->pers.netname, target->client->pers.netname);
	trap->SendServerCommand(-1, va("print \"%s^7 can talk again (unmuted by %s^7).\n\"", target->client->pers.netname,
		ent->client->pers.netname));
}

// "Adminsay <text>": to everyone, marked as from an admin
static void Cmd_AdminSay_f(gentity_t* ent)
{
	char text[MAX_SAY_TEXT] = { 0 };

	if (!Admin_Check(ent))
	{
		return;
	}
	if (trap->Argc() < 2)
	{
		trap->SendServerCommand(ent - g_entities, "print \"Usage: /Adminsay <text>\n\"");
		return;
	}
	Q_strncpyz(text, ConcatArgs(1), sizeof text);
	Admin_CleanText(text);
	G_LogPrintf("adminsay: %s: %s\n", ent->client->pers.netname, text);
	trap->SendServerCommand(-1, va("chat \"^1[Admin] %s^7: ^3%s\" %i", ent->client->pers.netname, text, ent->s.number));
}

// "Admintell <player> <text>": to one player, marked as from an admin
static void Cmd_AdminTell_f(gentity_t* ent)
{
	char arg[MAX_STRING_CHARS] = { 0 }, text[MAX_SAY_TEXT] = { 0 };
	gentity_t* target = NULL;

	if (!Admin_Check(ent))
	{
		return;
	}
	if (trap->Argc() < 3)
	{
		trap->SendServerCommand(ent - g_entities, "print \"Usage: /Admintell <player> <text>\n\"");
		return;
	}
	trap->Argv(1, arg, sizeof arg);
	target = Admin_Target(ent, arg, qfalse);
	if (!target)
	{
		return;
	}
	Q_strncpyz(text, ConcatArgs(2), sizeof text);
	Admin_CleanText(text);
	G_LogPrintf("admintell: %s to %s: %s\n", ent->client->pers.netname, target->client->pers.netname, text);
	trap->SendServerCommand(target - g_entities, va("chat \"^1[Admin to you] %s^7: ^3%s\" %i", ent->client->pers.netname, text,
		ent->s.number));
	if (target != ent)
	{
		trap->SendServerCommand(ent - g_entities, va("chat \"^1[Admin to %s^1]^7: ^3%s\" %i", target->client->pers.netname, text,
			ent->s.number));
	}
}

// "Adminstatus": every player with his number, team, ping and IP, and who is an admin or muted
static void Cmd_AdminStatus_f(gentity_t* ent)
{
	char chunk[1000] = { 0 };
	int i = 0;

	if (!Admin_Check(ent))
	{
		return;
	}
	Q_strncpyz(chunk, "^3Num  Team  Ping  IP                     Flags  Name\n", sizeof chunk);
	for (i = 0; i <= level.maxclients; i++)
	{
		char line[192] = { 0 };

		line[0] = 0;
		if (i < level.maxclients)
		{
			const gentity_t* other = &g_entities[i];
			const gclient_t* cl = &level.clients[i];
			const int mute = other->inuse && other->client ? G_AdminMuteLeft(other) : 0;
			const char* team = NULL;
			char flags[8] = { 0 };

			if (cl->pers.connected == CON_DISCONNECTED)
			{
				continue;
			}
			switch (cl->sess.sessionTeam)
			{
			case TEAM_RED:
				team = "red";
				break;
			case TEAM_BLUE:
				team = "blue";
				break;
			case TEAM_SPECTATOR:
				team = "spec";
				break;
			default:
				team = "free";
				break;
			}
			Com_sprintf(flags, sizeof flags, "%s%s%s", other->r.svFlags & SVF_ADMIN ? "A" : "",
				other->r.svFlags & SVF_BOT ? "B" : "", mute ? "M" : "");
			Com_sprintf(line, sizeof line, "^7%3i  %-4s  %4i  %-21s  %-5s  %s\n", i, team,
				cl->pers.connected == CON_CONNECTED ? cl->ps.ping : -1, cl->sess.IP, flags, cl->pers.netname);
		}
		if (i == level.maxclients || strlen(chunk) + strlen(line) >= sizeof chunk - 16)
		{
			if (i == level.maxclients)
			{
				Q_strcat(chunk, sizeof chunk, "^5Flags: A = admin, B = bot, M = muted\n");
			}
			Q_strstrip(chunk, "\"", "'");
			trap->SendServerCommand(ent - g_entities, va("print \"%s\"", chunk));
			chunk[0] = 0;
		}
		Q_strcat(chunk, sizeof chunk, line);
	}
}

// "Adminnoclip": fly through walls (no cheats needed)
static void Cmd_AdminNoclip_f(gentity_t* ent)
{
	if (!Admin_Check(ent))
	{
		return;
	}
	ent->client->noclip = !ent->client->noclip;
	trap->SendServerCommand(ent - g_entities, va("print \"Admin noclip %s\n\"", ent->client->noclip ? "ON" : "OFF"));
}

// A free spot next to near_ent for mover (in front, behind, to the sides, above), so the teleport kills no one
static qboolean Admin_FreeSpot(const gentity_t* mover, const gentity_t* near_ent, vec3_t out)
{
	static const float offsets[9][3] = {
		{ 64, 0, 1 },{ -64, 0, 1 },{ 0, 64, 1 },{ 0, -64, 1 },
		{ 48, 48, 1 },{ -48, 48, 1 },{ 48, -48, 1 },{ -48, -48, 1 },{ 0, 0, 80 }
	};
	vec3_t start = { 0 }, end = { 0 };
	trace_t tr = { 0 };
	int i = 0;

	VectorCopy(near_ent->client->ps.origin, start);
	for (i = 0; i < 9; i++)
	{
		VectorSet(end, start[0] + offsets[i][0], start[1] + offsets[i][1], start[2] + offsets[i][2]);
		trap->Trace(&tr, start, mover->r.mins, mover->r.maxs, end, near_ent->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);
		if (!tr.startsolid && !tr.allsolid && tr.fraction >= 1.0f)
		{
			VectorCopy(end, out);
			return qtrue;
		}
	}
	return qfalse;
}

static void Admin_Teleport(gentity_t* ent, gentity_t* mover, const gentity_t* to)
{
	vec3_t spot = { 0 }, angles = { 0 };

	if (mover == to)
	{
		trap->SendServerCommand(ent - g_entities, "print \"That's the same player.\n\"");
		return;
	}
	if (mover->health <= 0 || mover->client->sess.sessionTeam == TEAM_SPECTATOR || mover->client->ps.m_iVehicleNum
		|| to->health <= 0 || to->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		trap->SendServerCommand(ent - g_entities, "print \"Both players must be alive, in the game and not in a vehicle.\n\"");
		return;
	}
	if (!Admin_FreeSpot(mover, to, spot))
	{
		trap->SendServerCommand(ent - g_entities, "print \"No free spot there.\n\"");
		return;
	}
	VectorCopy(mover->client->ps.viewangles, angles);
	TeleportPlayer(mover, spot, angles);
}

// "Admingoto <player>": the admin goes to him
static void Cmd_AdminGoto_f(gentity_t* ent)
{
	char arg[MAX_STRING_CHARS] = { 0 };
	gentity_t* target = NULL;

	if (!Admin_Check(ent))
	{
		return;
	}
	trap->Argv(1, arg, sizeof arg);
	target = Admin_Target(ent, arg, qfalse);
	if (target)
	{
		Admin_Teleport(ent, ent, target);
	}
}

// "Adminbring <player>": he comes to the admin
static void Cmd_AdminBring_f(gentity_t* ent)
{
	char arg[MAX_STRING_CHARS] = { 0 };
	gentity_t* target = NULL;

	if (!Admin_Check(ent))
	{
		return;
	}
	trap->Argv(1, arg, sizeof arg);
	target = Admin_Target(ent, arg, qfalse);
	if (target)
	{
		Admin_Teleport(ent, target, ent);
		G_LogPrintf("Admin %s brought %s\n", ent->client->pers.netname, target->client->pers.netname);
	}
}

static void Cmd_AdminLogin(gentity_t* ent)
{
	char   password[MAX_STRING_CHARS] = { 0 };
	int locked = 0;

	trap->Cvar_Set("cl_noprint", "0");

	if (trap->Argc() != 2)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"Usage: /adminlogin <password>\n\""));
		return;
	}

	if (ent->r.svFlags & SVF_ADMIN)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"You are already logged in. Type in /adminlogout to remove admin status.\n\""));
		return;
	}

	// too many wrong passwords from this IP (2026-11-18): no tries for a while
	locked = G_AdminLoginLocked(ent->client->sess.IP);
	if (locked > 0)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"^1Too many wrong admin passwords: admin login is locked for %s.\n\"",
			G_AdminTimeText(locked)));
		return;
	}

	trap->Argv(1, password, sizeof(password)); // password

	if (ent->client->pers.plugindetect == qtrue)
	{
		// no admin login while g_adminpassword is not set (its default is ""), and never with a blank password
		if (g_adminpassword.string[0] && password[0] && strcmp(password, g_adminpassword.string) == 0)
		{
			G_AdminLoginGood(ent->client->sess.IP);

			strcpy(ent->client->pers.login, g_adminlogin_saying.string);
			strcpy(ent->client->pers.logout, g_adminlogout_saying.string);

			ent->client->pers.iamanadmin = 1;

			ent->r.svFlags |= SVF_ADMIN;

			G_LogPrintf("%s %s\n", ent->client->pers.netname, ent->client->pers.login);

			trap->SendServerCommand(-1, va("print \"%s ^7%s\n\"", ent->client->pers.netname, ent->client->pers.login));

			// the command list goes to the admin (it went to the server console with Com_Printf, 2026-11-18)
			Admin_PrintHelp(ent);
		}
		else
		{
			const int left = G_AdminLoginFailed(ent->client->sess.IP);

			G_SecurityLogPrintf("Wrong admin password from client %d (%s) [IP: %s]\n", ent->s.number,
				ent->client->pers.netname, ent->client->sess.IP);
			if (left > 0)
			{
				trap->SendServerCommand(ent - g_entities, va("print \"Incorrect password (%i more tr%s before admin login is locked).\n\"",
					left, left == 1 ? "y" : "ies"));
			}
			else
			{
				trap->SendServerCommand(ent - g_entities, va("print \"^1Incorrect password: admin login is now locked for %s.\n\"",
					G_AdminTimeText((g_adminLockTime.integer > 0 ? g_adminLockTime.integer : 120) * 60)));
			}
		}
	}
	else
	{
		trap->SendServerCommand(ent - g_entities, va("cp \"^1You are not qualified to be admin.\n\""));
	}
}

// "Admingrant <player>" (2026-12-12, the admin menu's ADMINS panel): an admin makes another player admin, as if he had
// logged in - the same rights, the same message to everybody, and it ends the same way (Adminlogout, Adminrevoke,
// leaving the server, the next map). Not bots, and not a client the login would refuse (no MovieDuels client).
static void Cmd_AdminGrant_f(gentity_t* ent)
{
	char arg[MAX_STRING_CHARS] = { 0 };
	gentity_t* target = NULL;

	if (!Admin_Check(ent))
	{
		return;
	}
	trap->Argv(1, arg, sizeof arg);
	target = Admin_Target(ent, arg, qfalse);
	if (!target)
	{
		return;
	}
	if (target->r.svFlags & SVF_BOT)
	{
		trap->SendServerCommand(ent - g_entities, "print \"Bots can't be admins.\n\"");
		return;
	}
	if (target->r.svFlags & SVF_ADMIN)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"%s^7 is an admin already.\n\"", target->client->pers.netname));
		return;
	}
	if (target->client->pers.connected != CON_CONNECTED || !target->client->pers.plugindetect)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"%s^7 can't be admin (not in the game yet, or no MovieDuels client).\n\"",
			target->client->pers.netname));
		return;
	}

	strcpy(target->client->pers.login, g_adminlogin_saying.string);
	strcpy(target->client->pers.logout, g_adminlogout_saying.string);
	target->client->pers.iamanadmin = 1;
	target->r.svFlags |= SVF_ADMIN;

	G_LogPrintf("Admin %s granted admin to %s\n", ent->client->pers.netname, target->client->pers.netname);
	trap->SendServerCommand(-1, va("print \"%s ^7%s ^7(granted by %s^7)\n\"", target->client->pers.netname,
		target->client->pers.login, ent->client->pers.netname));
	Admin_PrintHelp(target);
}

// "Adminrevoke <player>" (2026-12-12): an admin takes another admin's rights away, as his logout would. Not his own
// (that is Adminlogout). A password admin can log in again.
// cheats are for admins only (2026-12-24): the ones he turned on end with his admin status
static void Admin_ClearCheats(gentity_t* ent)
{
	ent->flags &= ~(FL_GODMODE | FL_NOTARGET | FL_UNDYING);
	ent->client->noclip = qfalse;
}

static void Cmd_AdminRevoke_f(gentity_t* ent)
{
	char arg[MAX_STRING_CHARS] = { 0 };
	gentity_t* target = NULL;

	if (!Admin_Check(ent))
	{
		return;
	}
	trap->Argv(1, arg, sizeof arg);
	target = Admin_Target(ent, arg, qfalse);
	if (!target)
	{
		return;
	}
	if (target == ent)
	{
		trap->SendServerCommand(ent - g_entities, "print \"That is you: Adminlogout gives up your own admin status.\n\"");
		return;
	}
	if (!(target->r.svFlags & SVF_ADMIN))
	{
		trap->SendServerCommand(ent - g_entities, va("print \"%s^7 is not an admin.\n\"", target->client->pers.netname));
		return;
	}

	G_LogPrintf("Admin %s revoked the admin status of %s\n", ent->client->pers.netname, target->client->pers.netname);
	trap->SendServerCommand(-1, va("print \"%s ^7%s ^7(revoked by %s^7)\n\"", target->client->pers.netname,
		g_adminlogout_saying.string, ent->client->pers.netname));
	target->client->pers.iamanadmin = 0;
	target->r.svFlags &= ~SVF_ADMIN;
	Admin_ClearCheats(target);
	target->client->pers.bitvalue = 0;
}

static void Cmd_AdminLogout(gentity_t* ent)
{
	if (ent->r.svFlags & SVF_ADMIN)
	{
		G_LogPrintf("%s %s\n", ent->client->pers.netname, ent->client->pers.logout);

		trap->SendServerCommand(-1, va("print \"%s ^7%s\n\"", ent->client->pers.netname, ent->client->pers.logout));

		ent->client->pers.iamanadmin = 0;
		ent->r.svFlags &= ~SVF_ADMIN;
		Admin_ClearCheats(ent);
		ent->client->pers.bitvalue = 0;
	}
}

static void Cmd_CallVote_f(gentity_t* ent)
{
	int i = 0;
	char arg1[MAX_CVAR_VALUE_STRING] = { 0 };
	char arg2[MAX_CVAR_VALUE_STRING] = { 0 };
	voteString_t* vote = NULL;

	// not allowed to vote at all
	if (!g_allowVote.integer)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "NOVOTE")));
		return;
	}

	// vote in progress
	if (level.voteTime)
	{
		trap->SendServerCommand(ent - g_entities,
			va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "VOTEINPROGRESS")));
		return;
	}

	// can't vote as a spectator, except in (power)duel
	if (level.gametype != GT_DUEL && level.gametype != GT_POWERDUEL && ent->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "NOSPECVOTE")));
		return;
	}

	// make sure it is a valid command to vote on
	const int num_args = trap->Argc();
	trap->Argv(1, arg1, sizeof arg1);
	if (num_args > 1)
		Q_strncpyz(arg2, ConcatArgs(2), sizeof arg2);

	// filter ; \n \r
	if (Q_strchrs(arg1, ";\r\n") || Q_strchrs(arg2, ";\r\n"))
	{
		trap->SendServerCommand(ent - g_entities, "print \"Invalid vote string.\n\"");
		return;
	}

	// check for invalid votes
	for (i = 0; i < validVoteStringsSize; i++)
	{
		if (!(G_AllowedVotes() & 1 << i))
			continue;

		if (!Q_stricmp(arg1, validVoteStrings[i].string))
			break;

		// see if they're using an alias, and set arg1 to the actual vote string
		if (validVoteStrings[i].aliases)
		{
			char tmp[MAX_TOKEN_CHARS] = { 0 };
			const char* delim = " ";
			Q_strncpyz(tmp, validVoteStrings[i].aliases, sizeof tmp);
			const char* p = strtok(tmp, delim);
			while (p != NULL)
			{
				if (!Q_stricmp(arg1, p))
				{
					Q_strncpyz(arg1, validVoteStrings[i].string, sizeof arg1);
					goto validVote;
				}
				p = strtok(NULL, delim);
			}
		}
	}
	// invalid vote string, abandon ship
	if (i == validVoteStringsSize)
	{
		char buf[1024] = { 0 };
		int toggle = 0;
		trap->SendServerCommand(ent - g_entities, "print \"Invalid vote string.\n\"");
		trap->SendServerCommand(ent - g_entities, "print \"Allowed vote strings are: \"");
		for (i = 0; i < validVoteStringsSize; i++)
		{
			if (!(G_AllowedVotes() & 1 << i))
				continue;

			toggle = !toggle;
			if (validVoteStrings[i].shortHelp)
			{
				Q_strcat(buf, sizeof buf, va("^%c%s %s ",
					toggle ? COLOR_GREEN : COLOR_YELLOW,
					validVoteStrings[i].string,
					validVoteStrings[i].shortHelp));
			}
			else
			{
				Q_strcat(buf, sizeof buf, va("^%c%s ",
					toggle ? COLOR_GREEN : COLOR_YELLOW,
					validVoteStrings[i].string));
			}
		}

		//FIXME: buffer and send in multiple messages in case of overflow
		trap->SendServerCommand(ent - g_entities, va("print \"%s\n\"", buf));
		return;
	}

validVote:
	vote = &validVoteStrings[i];

	if (!(vote->validGT & 1 << level.gametype))
	{
		trap->SendServerCommand(ent - g_entities, va("print \"%s is not applicable in this gametype.\n\"", arg1));
		return;
	}

	if (num_args < vote->num_args + 2)
	{
		trap->SendServerCommand(ent - g_entities,
			va("print \"%s requires more arguments: %s\n\"", arg1, vote->shortHelp));
		return;
	}

	level.votingGametype = qfalse;

	level.voteExecuteDelay = vote->voteDelay ? g_voteDelay.integer : 0;

	// there is still a vote to be executed, execute it and store the new vote
	if (level.voteExecuteTime)
	{
		level.voteExecuteTime = 0;
		trap->SendConsoleCommand(EXEC_APPEND, va("%s\n", level.voteString));
	}

	// pass the args onto vote-specific handlers for parsing/filtering
	if (vote->func)
	{
		if (!vote->func(ent, num_args, arg1, arg2))
			return;
	}
	// otherwise assume it's a command
	else
	{
		Com_sprintf(level.voteString, sizeof level.voteString, "%s \"%s\"", arg1, arg2);
		Q_strncpyz(level.voteDisplayString, level.voteString, sizeof level.voteDisplayString);
		Q_strncpyz(level.voteStringClean, level.voteString, sizeof level.voteStringClean);
	}
	Q_strstrip(level.voteStringClean, "\"\n\r", NULL);

	trap->SendServerCommand(-1, va("print \"%s^7 %s (%s)\n\"", ent->client->pers.netname,
		G_GetStringEdString("MP_SVGAME", "PLCALLEDVOTE"), level.voteStringClean));

	// start the voting, the caller automatically votes yes
	level.voteTime = level.time;
	level.voteYes = 1;
	level.voteNo = 0;

	for (i = 0; i < level.maxclients; i++)
	{
		level.clients[i].mGameFlags &= ~PSG_VOTED;
		level.clients[i].pers.vote = 0;
	}

	ent->client->mGameFlags |= PSG_VOTED;
	ent->client->pers.vote = 1;

	trap->SetConfigstring(CS_VOTE_TIME, va("%i", level.voteTime));
	trap->SetConfigstring(CS_VOTE_STRING, level.voteDisplayString);
	trap->SetConfigstring(CS_VOTE_YES, va("%i", level.voteYes));
	trap->SetConfigstring(CS_VOTE_NO, va("%i", level.voteNo));
}

/*
==================
Cmd_AllyChat_f
==================
*/
static void Cmd_AllyChat_f(const gentity_t* ent)
{
	// allows chatting with allies
	if (trap->Argc() < 2)
		return;

	char* p = ConcatArgs(1);

	if (strlen(p) >= MAX_SAY_TEXT)
	{
		p[MAX_SAY_TEXT - 1] = '\0';
		G_SecurityLogPrintf("Cmd_AllyChat_f from %d (%s) has been truncated: %s\n", ent->s.number,
			ent->client->pers.netname, p);
	}

	G_Say(ent, NULL, SAY_ALLY, p);
}

/*
==================
Cmd_Vote_f
==================
*/
static void Cmd_Vote_f(const gentity_t* ent)
{
	char msg[64] = { 0 };

	if (!level.voteTime)
	{
		trap->SendServerCommand(ent - g_entities,
			va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "NOVOTEINPROG")));
		return;
	}
	if (ent->client->mGameFlags & PSG_VOTED)
	{
		trap->SendServerCommand(ent - g_entities,
			va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "VOTEALREADY")));
		return;
	}
	if (level.gametype != GT_DUEL && level.gametype != GT_POWERDUEL)
	{
		if (ent->client->sess.sessionTeam == TEAM_SPECTATOR)
		{
			trap->SendServerCommand(ent - g_entities,
				va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "NOVOTEASSPEC")));
			return;
		}
	}

	trap->SendServerCommand(ent - g_entities, va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "PLVOTECAST")));

	ent->client->mGameFlags |= PSG_VOTED;

	trap->Argv(1, msg, sizeof msg);

	if (tolower(msg[0]) == 'y' || msg[0] == '1')
	{
		level.voteYes++;
		ent->client->pers.vote = 1;
		trap->SetConfigstring(CS_VOTE_YES, va("%i", level.voteYes));
	}
	else
	{
		level.voteNo++;
		ent->client->pers.vote = 2;
		trap->SetConfigstring(CS_VOTE_NO, va("%i", level.voteNo));
	}

	// a majority will be determined in CheckVote, which will also account
	// for players entering or leaving
}

static qboolean G_TeamVoteLeader(const gentity_t* ent, const int cs_offset, const team_t team, const int num_args,
	const char* arg2)
{
	const int clientid = num_args == 2 ? ent->s.number : clientNumberFromString(ent, arg2, qfalse);

	if (clientid == -1)
		return qfalse;

	const gentity_t* target = &g_entities[clientid];
	if (!target || !target->inuse || !target->client)
		return qfalse;

	if (target->client->sess.sessionTeam != team)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"User %s is not on your team\n\"", arg2));
		return qfalse;
	}

	Com_sprintf(level.teamVoteString[cs_offset], sizeof level.teamVoteString[cs_offset], "leader %d", clientid);
	Q_strncpyz(level.teamVoteDisplayString[cs_offset], level.teamVoteString[cs_offset],
		sizeof level.teamVoteDisplayString[cs_offset]);
	Q_strncpyz(level.teamVoteStringClean[cs_offset], level.teamVoteString[cs_offset],
		sizeof level.teamVoteStringClean[cs_offset]);
	return qtrue;
}

/*
==================
Cmd_CallTeamVote_f
==================
*/
static void Cmd_CallTeamVote_f(const gentity_t* ent)
{
	const team_t team = ent->client->sess.sessionTeam;
	int i = 0, cs_offset = 0;
	char arg1[MAX_CVAR_VALUE_STRING] = { 0 };
	char arg2[MAX_CVAR_VALUE_STRING] = { 0 };

	if (team == TEAM_RED)
		cs_offset = 0;
	else if (team == TEAM_BLUE)
		cs_offset = 1;
	else
		return;

	// not allowed to vote at all
	if (!g_allowTeamVote.integer)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "NOVOTE")));
		return;
	}

	// vote in progress
	if (level.teamVoteTime[cs_offset])
	{
		trap->SendServerCommand(ent - g_entities,
			va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "TEAMVOTEALREADY")));
		return;
	}

	// can't vote as a spectator
	if (ent->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "NOSPECVOTE")));
		return;
	}

	// make sure it is a valid command to vote on
	const int num_args = trap->Argc();
	trap->Argv(1, arg1, sizeof arg1);
	if (num_args > 1)
		Q_strncpyz(arg2, ConcatArgs(2), sizeof arg2);

	// filter ; \n \r
	if (Q_strchrs(arg1, ";\r\n") || Q_strchrs(arg2, ";\r\n"))
	{
		trap->SendServerCommand(ent - g_entities, "print \"Invalid team vote string.\n\"");
		return;
	}

	// pass the args onto vote-specific handlers for parsing/filtering
	if (!Q_stricmp(arg1, "leader"))
	{
		if (!G_TeamVoteLeader(ent, cs_offset, team, num_args, arg2))
			return;
	}
	else
	{
		trap->SendServerCommand(ent - g_entities, "print \"Invalid team vote string.\n\"");
		trap->SendServerCommand(ent - g_entities, va("print \"Allowed team vote strings are: ^%c%s %s\n\"", COLOR_GREEN,
			"leader", "<optional client name or number>"));
		return;
	}

	Q_strstrip(level.teamVoteStringClean[cs_offset], "\"\n\r", NULL);

	for (i = 0; i < level.maxclients; i++)
	{
		if (level.clients[i].pers.connected == CON_DISCONNECTED)
			continue;
		if (level.clients[i].sess.sessionTeam == team)
			trap->SendServerCommand(i, va("print \"%s^7 called a team vote (%s)\n\"", ent->client->pers.netname,
				level.teamVoteStringClean[cs_offset]));
	}

	// start the voting, the caller autoamtically votes yes
	level.teamVoteTime[cs_offset] = level.time;
	level.teamVoteYes[cs_offset] = 1;
	level.teamVoteNo[cs_offset] = 0;

	for (i = 0; i < level.maxclients; i++)
	{
		if (level.clients[i].pers.connected == CON_DISCONNECTED)
			continue;
		if (level.clients[i].sess.sessionTeam == team)
		{
			level.clients[i].mGameFlags &= ~PSG_TEAMVOTED;
			level.clients[i].pers.teamvote = 0;
		}
	}
	ent->client->mGameFlags |= PSG_TEAMVOTED;
	ent->client->pers.teamvote = 1;

	trap->SetConfigstring(CS_TEAMVOTE_TIME + cs_offset, va("%i", level.teamVoteTime[cs_offset]));
	trap->SetConfigstring(CS_TEAMVOTE_STRING + cs_offset, level.teamVoteDisplayString[cs_offset]);
	trap->SetConfigstring(CS_TEAMVOTE_YES + cs_offset, va("%i", level.teamVoteYes[cs_offset]));
	trap->SetConfigstring(CS_TEAMVOTE_NO + cs_offset, va("%i", level.teamVoteNo[cs_offset]));
}

/*
==================
Cmd_TeamVote_f
==================
*/
static void Cmd_TeamVote_f(const gentity_t* ent)
{
	const team_t team = ent->client->sess.sessionTeam;
	int cs_offset = 0;
	char msg[64] = { 0 };

	if (team == TEAM_RED)
		cs_offset = 0;
	else if (team == TEAM_BLUE)
		cs_offset = 1;
	else
		return;

	if (!level.teamVoteTime[cs_offset])
	{
		trap->SendServerCommand(ent - g_entities,
			va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "NOTEAMVOTEINPROG")));
		return;
	}
	if (ent->client->mGameFlags & PSG_TEAMVOTED)
	{
		trap->SendServerCommand(ent - g_entities,
			va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "TEAMVOTEALREADYCAST")));
		return;
	}
	if (ent->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		trap->SendServerCommand(ent - g_entities,
			va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "NOVOTEASSPEC")));
		return;
	}

	trap->SendServerCommand(ent - g_entities, va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "PLTEAMVOTECAST")));

	ent->client->mGameFlags |= PSG_TEAMVOTED;

	trap->Argv(1, msg, sizeof msg);

	if (tolower(msg[0]) == 'y' || msg[0] == '1')
	{
		level.teamVoteYes[cs_offset]++;
		ent->client->pers.teamvote = 1;
		trap->SetConfigstring(CS_TEAMVOTE_YES + cs_offset, va("%i", level.teamVoteYes[cs_offset]));
	}
	else
	{
		level.teamVoteNo[cs_offset]++;
		ent->client->pers.teamvote = 2;
		trap->SetConfigstring(CS_TEAMVOTE_NO + cs_offset, va("%i", level.teamVoteNo[cs_offset]));
	}
#endif

	// a majority will be determined in TeamCheckVote, which will also account
	// for players entering or leaving
}

/*
=================
Cmd_SetViewpos_f
=================
*/
static void Cmd_SetViewpos_f(gentity_t* ent)
{
#ifdef SP_GAME
	vec3_t origin{}, angles = {};

	if (!g_cheats->integer)
	{
		gi.SendServerCommand(ent - g_entities, va("print \"Cheats are not enabled on this server.\n\""));
		return;
	}
	if (gi.argc() != 5)
	{
		gi.SendServerCommand(ent - g_entities, va("print \"usage: setviewpos x y z yaw\n\""));
#else
	vec3_t origin = { 0 }, angles = { 0 };
	char buffer[MAX_TOKEN_CHARS] = { 0 };

	if (trap->Argc() != 5)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"usage: setviewpos x y z yaw\n\""));
#endif
		return;
	}

	VectorClear(angles);
	for (int i = 0; i < 3; i++)
	{
#ifdef SP_GAME
		origin[i] = atof(gi.argv(i + 1));
	}
	origin[2] -= 25; //acount for eye height from viewpos cmd

	angles[YAW] = atof(gi.argv(4));

	TeleportPlayer(ent, origin, angles);
}

/*
=================
Cmd_SetObjective_f
=================
*/
qboolean g_check_player_dark_side();

static void Cmd_SetObjective_f(const gentity_t* ent)
{
	int objective_i = 0;

	if (gi.argc() == 2)
	{
		objective_i = atoi(gi.argv(1));
		gi.Printf("objective #%d  display status=%d, status=%d\n", objective_i,
			ent->client->sess.mission_objectives[objective_i].display,
			ent->client->sess.mission_objectives[objective_i].status
		);
		return;
	}
	if (gi.argc() != 4)
	{
		gi.SendServerCommand(ent - g_entities,
			va("print \"usage: setobjective <objective #>  <display status> <status>\n\""));
		return;
	}

	objective_i = atoi(gi.argv(1));
	const int display_status = atoi(gi.argv(2));
	const int status = atoi(gi.argv(3));

	ent->client->sess.mission_objectives[objective_i].display = static_cast<qboolean>(display_status != 0);
	ent->client->sess.mission_objectives[objective_i].status = status;
	g_check_player_dark_side();
}

/*
=================
Cmd_ViewObjective_f
=================
*/
static void Cmd_ViewObjective_f(const gentity_t* ent)
{
	if (gi.argc() != 2)
	{
		gi.SendServerCommand(ent - g_entities, va("print \"usage: viewobjective <objective #>\n\""));
		return;
	}

	const int objectiveI = atoi(gi.argv(1));

	gi.SendServerCommand(ent - g_entities, va("print \"Objective %d   Display Status(1=show): %d  Status:%d\n\"",
		objectiveI, ent->client->sess.mission_objectives[objectiveI].display,
		ent->client->sess.mission_objectives[objectiveI].status));
}

/*
================
Cmd_UseElectrobinoculars_f
================
*/
static void Cmd_UseElectrobinoculars_f(gentity_t* ent)
{
	if (ent->health < 1 || in_camera)
	{
		return;
	}
	if (G_IsRidingVehicle(ent))
	{
		return;
	}

	if (ent->client->ps.inventory[INV_ELECTROBINOCULARS] <= 0)
	{
		// have none to place...play sound?
		return;
	}

	G_AddEvent(ent, EV_USE_INV_BINOCULARS, 0);
}

/*
================
Cmd_UseBacta_f
================
*/
static void Cmd_UseBacta_f(gentity_t* ent)
{
	if (G_IsRidingVehicle(ent))
	{
		return;
	}
	if (ent->health < 1 || in_camera)
	{
		return;
	}

	ItemUse_Bacta(ent);
}

/*
================
Cmd_UseCloak_f
================
*/
static void Cmd_UseCloak_f(gentity_t* ent)
{
	if (ent->health < 1 || in_camera)
	{
		return;
	}
	if (G_IsRidingVehicle(ent))
	{
		return;
	}

	ItemUse_UseCloak(ent);
}

/*
================
Cmd_UseJetpack_f
================
*/
static void Cmd_UseJetpack_f(const gentity_t* ent)
{
	if (ent->health < 1 || in_camera)
	{
		return;
	}
	if (G_IsRidingVehicle(ent))
	{
		return;
	}

	if (ent->client->ps.jetpackFuel > 10)
	{
		//too low on fuel to start it up
		ItemUse_Jetpack(ent);
	}
}

//----------------------------------------------------------------------------------
static qboolean pick_seeker_spawn_point(vec3_t org, vec3_t fwd, vec3_t right, const int skip, vec3_t spot)
{
	vec3_t mins{}, maxs = {}, forward = {}, end = {};
	trace_t tr;

	VectorSet(maxs, -8, -8, -24); // ?? size
	VectorSet(maxs, 8, 8, 8);

	VectorCopy(fwd, forward);

	// to the front and side a bit
	forward[2] = 0.3f; // start up a bit

	VectorMA(org, 80, forward, end);
	VectorMA(end, -8, right, end);

	gi.trace(&tr, org, mins, maxs, end, skip, MASK_PLAYERSOLID, static_cast<EG2_Collision>(0), 0);

	if (!tr.startsolid && !tr.allsolid && tr.fraction >= 1.0f)
	{
		VectorCopy(tr.endpos, spot);
		return qtrue;
	}

	// side
	VectorMA(org, 80, right, end);

	gi.trace(&tr, org, mins, maxs, end, skip, MASK_PLAYERSOLID, static_cast<EG2_Collision>(0), 0);

	if (!tr.startsolid && !tr.allsolid && tr.fraction >= 1.0f)
	{
		VectorCopy(tr.endpos, spot);
		return qtrue;
	}

	// other side
	VectorMA(org, -80, right, end);

	gi.trace(&tr, org, mins, maxs, end, skip, MASK_PLAYERSOLID, static_cast<EG2_Collision>(0), 0);

	if (!tr.startsolid && !tr.allsolid && tr.fraction >= 1.0f)
	{
		VectorCopy(tr.endpos, spot);
		return qtrue;
	}

	// behind
	VectorMA(org, -80, fwd, end);

	gi.trace(&tr, org, mins, maxs, end, skip, MASK_PLAYERSOLID, static_cast<EG2_Collision>(0), 0);

	if (!tr.startsolid && !tr.allsolid && tr.fraction >= 1.0f)
	{
		VectorCopy(tr.endpos, spot);
		return qtrue;
	}

	return qfalse;
}

extern void SP_NPC_Droid_Seeker(gentity_t* ent);

/*
================
Cmd_UseSeeker_f
================
*/
static void Cmd_UseSeeker_f(gentity_t* ent)
{
	if (ent->health < 1 || in_camera)
	{
		return;
	}
	if (G_IsRidingVehicle(ent))
	{
		return;
	}

	// don't use them if we don't have any...also don't use them if one is already going
	if (ent->client && ent->client->ps.inventory[INV_SEEKER] > 0 && level.time > ent->client->ps.powerups[PW_SEEKER])
	{
		gentity_t* tent = G_Spawn();

		if (tent)
		{
			vec3_t fwd = {}, right = {}, spot = {};

			AngleVectors(ent->client->ps.viewangles, fwd, right, nullptr);

			VectorCopy(ent->currentOrigin, spot); // does nothing really, just initialize the goods...

			if (pick_seeker_spawn_point(ent->currentOrigin, fwd, right, ent->s.number, spot))
			{
				VectorCopy(spot, tent->s.origin);
				G_SetOrigin(tent, spot);
				G_SetAngles(tent, ent->currentAngles);
				//SP_NPC_Droid_Remote(tent);
				SP_NPC_Droid_Seeker(tent);
				G_Sound(tent, G_SoundIndex("sound/chars/seeker/misc/hiss"));

				// make sure that we even have some
				ent->client->ps.inventory[INV_SEEKER]--;
				ent->client->ps.powerups[PW_SEEKER] = level.time + 1000;
				// can only drop one every second..maybe this is annoying?
			}
		}
		NPC_SetAnim(ent, SETANIM_TORSO, TORSO_HANDSIGNAL3, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}
}

/*
================
Cmd_UseGoggles_f
================
*/
static void Cmd_UseGoggles_f(gentity_t* ent)
{
	if (ent->health < 1 || in_camera)
	{
		return;
	}
	if (G_IsRidingVehicle(ent))
	{
		return;
	}

	if (ent->client && ent->client->ps.inventory[INV_LIGHTAMP_GOGGLES] > 0)
	{
		G_AddEvent(ent, EV_USE_INV_LIGHTAMP_GOGGLES, 0);
	}
}

/*
================
Cmd_UseSentry_f
================
*/
qboolean place_portable_assault_sentry(gentity_t* self, vec3_t origin, vec3_t dir);

static void Cmd_UseSentry_f(gentity_t* ent)
{
	if (ent->health < 1 || in_camera)
	{
		return;
	}

	if (G_IsRidingVehicle(ent))
	{
		return;
	}
	if (ent->client->ps.inventory[INV_SENTRY] <= 0)
	{
		// have none to place...play sound?
		return;
	}

	if (place_portable_assault_sentry(ent, ent->currentOrigin, ent->client->ps.viewangles))
	{
		NPC_SetAnim(ent, SETANIM_TORSO, BOTH_INV_USE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		ent->client->ps.inventory[INV_SENTRY]--;
		G_AddEvent(ent, EV_USE_INV_SENTRY, 0);
	}
	else
	{
		// couldn't be placed....play a notification sound!!
	}
}

extern void CG_ChangeWeapon(int num);

static void Cmd_UseBarrier_f(gentity_t* ent)
{
	if (ent->health < 1 || in_camera)
	{
		return;
	}
	if (G_IsRidingVehicle(ent))
	{
		return;
	}

	if (ent->s.weapon == WP_SABER)
	{
		if (ent->client->ps.SaberActive())
		{
			ent->client->ps.SaberDeactivate();
			G_SoundOnEnt(ent, CHAN_WEAPON, "sound/weapons/saber/saberoffquick.mp3");
		}
		CG_ChangeWeapon(WP_MELEE);

		const int actual_time = cg.time ? cg.time : level.time;
		qboolean clear_to_activate_barrier = qtrue;

		if (actual_time < 1500)
		{
			clear_to_activate_barrier = qfalse;
		}
		if (clear_to_activate_barrier)
		{
			ItemUse_Barrier_with_saber(ent);
		}
	}
	else
	{
		ItemUse_Barrier(ent);
	}
}

static void Cmd_StopBarrier_f(gentity_t* ent)
{
	RemoveBarrier(ent);
}

/*
================
Cmd_UseInventory_f
================
*/
extern qboolean G_MPPlaceShieldWall(gentity_t* playerent);

static void Cmd_UseInventory_f(gentity_t* ent)
{
	if (G_IsRidingVehicle(ent))
	{
		return;
	}

	switch (cg.inventorySelect)
	{
	case INV_ELECTROBINOCULARS:
		Cmd_UseElectrobinoculars_f(ent);
		return;
	case INV_BACTA_CANISTER:
		Cmd_UseBacta_f(ent);
		return;
	case INV_SEEKER:
		Cmd_UseSeeker_f(ent);
		return;
	case INV_LIGHTAMP_GOGGLES:
		Cmd_UseGoggles_f(ent);
		return;
	case INV_SENTRY:
		Cmd_UseSentry_f(ent);
		return;
	case INV_CLOAK:
		Cmd_UseCloak_f(ent);
		return;
	case INV_BARRIER:
		Cmd_UseBarrier_f(ent);
		return;
	case INV_SHIELDWALL:
		// the MP portable shield (2026-12-03, g_items.cpp)
		if (ent->health > 0 && !in_camera && ent->client->ps.inventory[INV_SHIELDWALL] > 0 && G_MPPlaceShieldWall(ent))
		{
			ent->client->ps.inventory[INV_SHIELDWALL]--;
		}
		return;
	default:
		return;
	}
}

static void Cmd_FlushCamFile_f(gentity_t* ent)
{
	gi.FlushCamFile();
}

static void G_Taunt(gentity_t* ent)
{
	if (ent->client)
	{
		if (ent->client->ps.weapon == WP_SABER
			&& (ent->client->ps.saberAnimLevel == SS_STAFF
				|| ent->client->ps.dualSabers))
		{
			ent->client->ps.taunting = level.time + 100;
			//make sure all sabers are on
			ent->client->ps.SaberActivate();
			if (ent->client->ps.dualSabers && ent->weaponModel[1] == -1)
			{
				G_RemoveHolsterModels(ent);
				WP_SaberAddG2SaberModels(ent, qtrue);
			}
		}
		else
		{
			ent->client->ps.taunting = level.time + 100;
		}
	}
}

static void G_Victory(const gentity_t* ent)
{
	if (ent->health > 0)
	{
		//say something and put away saber
		G_SoundOnEnt(ent, CHAN_VOICE, "sound/chars/kyle/misc/taunt1.wav");
		if (ent->client)
		{
			ent->client->ps.SaberDeactivate();
		}
	}
}

enum
{
	TAUNT_TAUNT = 0,
	TAUNT_BOW,
	TAUNT_MEDITATE,
	TAUNT_FLOURISH,
	TAUNT_GLOAT,
	TAUNT_SURRENDER,
	TAUNT_RELOAD
};

// The droids have no taunt sounds (the protocol sound set points at missing files), so their taunts play their own
// chatter: the protocol droid one of its JK2 "use" conversation lines (sound/chars/protocol/misc/30proNNN, base
// assets), a different set for taunt / flourish / gloat (taunt -1 = any line: the crouch taunt, g_active.cpp);
// R2, R5, gonk and mouse their beeps. qfalse for everyone else.
qboolean G_DroidTauntSound(const gentity_t* ent, const int taunt)
{
	static const int taunt_lines[] = { 3, 5, 6, 7, 8 };
	static const int flourish_lines[] = { 9, 10, 11, 12 };
	static const int gloat_lines[] = { 13, 15, 16 };
	static const int any_lines[] = { 3, 5, 6, 7, 8, 9, 10, 11, 12, 13, 15, 16 };

	if (!ent || !ent->client)
	{
#else
		trap->Argv(i + 1, buffer, sizeof buffer);
		origin[i] = atof(buffer);
	}

	trap->Argv(4, buffer, sizeof buffer);
	angles[YAW] = atof(buffer);

	TeleportPlayer(ent, origin, angles);

	// The command puts the player exactly there, as in SP. TeleportPlayer throws him out at 400 units a
	// second like a teleporter does: he landed about 150 units past the place that was asked for.
	VectorClear(ent->client->ps.velocity);
	ent->client->ps.pm_time = 0;
	ent->client->ps.pm_flags &= ~PMF_TIME_KNOCKBACK;
}

void G_LeaveVehicle(gentity_t* ent, const qboolean con_check)
{
	if (ent->client->ps.m_iVehicleNum)
	{
		//tell it I'm getting off
		const gentity_t* veh = &g_entities[ent->client->ps.m_iVehicleNum];

		if (veh->inuse && veh->client && veh->m_pVehicle)
		{
			if (con_check)
			{
				// check connection
				const clientConnected_t pCon = ent->client->pers.connected;
				ent->client->pers.connected = CON_DISCONNECTED;
				veh->m_pVehicle->m_pVehicleInfo->Eject(veh->m_pVehicle, (bgEntity_t*)ent, qtrue);
				ent->client->pers.connected = pCon;
			}
			else
			{
				// or not.
				veh->m_pVehicle->m_pVehicleInfo->Eject(veh->m_pVehicle, (bgEntity_t*)ent, qtrue);
			}
		}
	}

	ent->client->ps.m_iVehicleNum = 0;
}

int G_ItemUsable(const playerState_t* ps, int forcedUse)
{
	vec3_t fwd = { 0 }, fwdorg = { 0 }, dest = { 0 };
	vec3_t yawonly = { 0 };
	vec3_t mins = { 0 }, maxs = { 0 };
	vec3_t trtest = { 0 };
	trace_t tr = { 0 };

	// fix: dead players shouldn't use items
	if (ps->stats[STAT_HEALTH] <= 0)
	{
		return 0;
	}

	if (ps->m_iVehicleNum)
	{
		return 0;
	}

	if (ps->pm_flags & PMF_USE_ITEM_HELD)
	{
		//force to let go first
		return 0;
	}

	if (!forcedUse)
	{
		forcedUse = bg_itemlist[ps->stats[STAT_HOLDABLE_ITEM]].giTag;
	}

	if (!BG_IsItemSelectable(forcedUse))
	{
		return 0;
	}

	switch (forcedUse)
	{
	case HI_SEEKER:
		if (ps->eFlags & EF_SEEKERDRONE)
		{
			G_AddEvent(&g_entities[ps->clientNum], EV_ITEMUSEFAIL, SEEKER_ALREADYDEPLOYED);
			return 0;
		}
		return 1;
	case HI_SHIELD:
		mins[0] = -8;
		mins[1] = -8;
		mins[2] = 0;

		maxs[0] = 8;
		maxs[1] = 8;
		maxs[2] = 8;

		AngleVectors(ps->viewangles, fwd, NULL, NULL);
		fwd[2] = 0;
		VectorMA(ps->origin, 64, fwd, dest);
		trap->Trace(&tr, ps->origin, mins, maxs, dest, ps->clientNum, MASK_SHOT, qfalse, 0, 0);
		if (tr.fraction > 0.9 && !tr.startsolid && !tr.allsolid)
		{
			vec3_t pos = { 0 };
			VectorCopy(tr.endpos, pos);
			VectorSet(dest, pos[0], pos[1], pos[2] - 4096);
			trap->Trace(&tr, pos, mins, maxs, dest, ps->clientNum, MASK_SOLID, qfalse, 0, 0);
			if (!tr.startsolid && !tr.allsolid)
			{
				return 1;
			}
		}
		G_AddEvent(&g_entities[ps->clientNum], EV_ITEMUSEFAIL, SHIELD_NOROOM);
		return 0;
	case HI_MEDPAC:
	case HI_MEDPAC_BIG:
		if (ps->stats[STAT_HEALTH] >= ps->stats[STAT_MAX_HEALTH])
		{
			return 0;
		}

		if (ps->stats[STAT_HEALTH] <= 0)
		{
			return 0;
		}

		return 1;
	case HI_BINOCULARS:
		return 1;
	case HI_SENTRY_GUN:
		if (ps->fd.sentryDeployed)
		{
			G_AddEvent(&g_entities[ps->clientNum], EV_ITEMUSEFAIL, SENTRY_ALREADYPLACED);
			return 0;
		}

		yawonly[ROLL] = 0;
		yawonly[PITCH] = 0;
		yawonly[YAW] = ps->viewangles[YAW];

		VectorSet(mins, -8, -8, 0);
		VectorSet(maxs, 8, 8, 24);

		AngleVectors(yawonly, fwd, NULL, NULL);

		fwdorg[0] = ps->origin[0] + fwd[0] * 64;
		fwdorg[1] = ps->origin[1] + fwd[1] * 64;
		fwdorg[2] = ps->origin[2] + fwd[2] * 64;

		trtest[0] = fwdorg[0] + fwd[0] * 16;
		trtest[1] = fwdorg[1] + fwd[1] * 16;
		trtest[2] = fwdorg[2] + fwd[2] * 16;

		trap->Trace(&tr, ps->origin, mins, maxs, trtest, ps->clientNum, MASK_PLAYERSOLID, qfalse, 0, 0);

		if (tr.fraction != 1 && tr.entityNum != ps->clientNum || tr.startsolid || tr.allsolid)
		{
			G_AddEvent(&g_entities[ps->clientNum], EV_ITEMUSEFAIL, SENTRY_NOROOM);
			return 0;
		}

		return 1;
	case HI_JETPACK: //done dont show
		return 1;
	case HI_HEALTHDISP:
		return 1;
	case HI_AMMODISP:
		return 1;
	case HI_EWEB:
		return 1;
	case HI_CLOAK:
		return 1;
	case HI_FLAMETHROWER:
		return 1;
		return 1;
	case HI_SWOOP:
		return 1;
	case HI_DROIDEKA:
		return 1;
	case HI_SPHERESHIELD:
		return 1;
	case HI_GRAPPLE: //done dont show
		return 1;
	default:
		return 1;
	}
}

void Cmd_ToggleSaber_f(gentity_t* ent)
{
	if (ent->client->ps.weapon != WP_SABER)
	{
		return;
	}

	if (level.intermissiontime)
	{
		// not during intermission
		return;
	}

	if (ent->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		// not when spec
		return;
	}

	if (ent->client->tempSpectate >= level.time)
	{
		// not when tempSpec
		return;
	}

	if (ent->client->ps.emplacedIndex)
	{
		//on an emplaced gun
		return;
	}

	if (ent->client->ps.m_iVehicleNum)
	{
		//in a vehicle like at-st
		const gentity_t* veh = &g_entities[ent->client->ps.m_iVehicleNum];

		if (veh->m_pVehicle && veh->m_pVehicle->m_pVehicleInfo->type == VH_WALKER)
			return;

		if (veh->m_pVehicle && veh->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
			return;
	}

	if (ent->client->ps.fd.forceGripCripple)
	{
		//if they are being gripped, don't let them unholster their saber
		if (ent->client->ps.saberHolstered)
		{
			return;
		}
	}

	if (ent->client->ps.saberInFlight)
	{
		if (ent->client->ps.saberEntityNum)
		{
			//our saber is dead, Try pulling it back.
			ent->client->ps.forceHandExtend = HANDEXTEND_SABERPULL;
			ent->client->ps.forceHandExtendTime = level.time + 300;
		}
		return;
	}

	if (ent->client->ps.forceHandExtend != HANDEXTEND_NONE)
	{
		return;
	}

	if (ent->client->ps.duelTime >= level.time)
	{
		return;
	}

	if (ent->client->ps.saberLockTime >= level.time)
	{
		return;
	}

	if (ent->client && ent->client->ps.weaponTime < 1 && ent->watertype != CONTENTS_WATER)
	{
		if (ent->client->ps.saberHolstered == 2)
		{
			ent->client->ps.saberHolstered = 0;

			if (ent->client->saber[0].soundOn)
			{
				G_Sound(ent, CHAN_AUTO, ent->client->saber[0].soundOn);
			}
			if (ent->client->saber[1].soundOn)
			{
				G_Sound(ent, CHAN_AUTO, ent->client->saber[1].soundOn);
			}
		}
		else
		{
			ent->client->ps.saberHolstered = 2;

			if (ent->client->saber[0].soundOff)
			{
				G_Sound(ent, CHAN_AUTO, ent->client->saber[0].soundOff);
			}
			if (ent->client->saber[1].soundOff &&
				ent->client->saber[1].model[0])
			{
				G_Sound(ent, CHAN_AUTO, ent->client->saber[1].soundOff);
			}
			ent->client->ps.ManualBlockingFlags &= ~(1 << MBF_HOLDINGBLOCK);
			ent->client->ps.ManualBlockingFlags &= ~(1 << MBF_HOLDINGBLOCKANDATTACK);

			// Clear any lingering saber‑combat state
			ent->client->ps.duelInProgress = qfalse;
			ent->client->ps.saberLockFrame = 0;
			ent->client->ps.saberLockTime = 0;

			//prevent anything from being done for 400ms after holster
			ent->client->ps.weaponTime = 400;
		}
	}
}

// SS_BLASTER is Kyle Katarn's style only (DH 2026-10-24): his model folders (kyle, kylejk2, kyle_jedimaster, DarkKyle, ...).
// Players and bots: their model from the userinfo; NPCs: from the NPC file (NPC_stats.c).
qboolean G_SaberBlasterKyleModel(const gentity_t* ent)
{
	char model[MAX_QPATH] = { 0 };
	if (!ent->client)
	{
		return qfalse;
	}
	if (ent->s.number < MAX_CLIENTS)
	{
		// players and bots: the model they picked (client->modelname is not kept up to date in siege)
		char userinfo[MAX_INFO_STRING] = { 0 };
		trap->GetUserinfo(ent->s.number, userinfo, sizeof userinfo);
		Q_strncpyz(model, G_PlayerModelString(ent->s.number, userinfo), sizeof model);
	}
	else
	{
		Q_strncpyz(model, ent->client->modelname, sizeof model);
	}
	Q_strlwr(model);
	// Cal Kestis too (item 373, DH 2026-11-15): cal_kestis*, cal_survivor, cal_inquisitor, cal_jacket, jedi_cal
	return strstr(model, "kyle") || strstr(model, "kestis") || strstr(model, "jedi_cal")
		|| !Q_strncmp(model, "cal_", 4) || strstr(model, "/cal_") ? qtrue : qfalse;
}

qboolean G_ValidSaberStyle(const gentity_t* ent, const int saber_style)
{
	if (saber_style == SS_BLASTER && !G_SaberBlasterKyleModel(ent))
	{
#endif
		return qfalse;	// even with give all / setforceall
	}
#ifdef SP_GAME
	switch (ent->client->NPC_class)
	{
	case CLASS_PROTOCOL:
	{
		const int* lines = any_lines;
		int count = static_cast<int>(sizeof any_lines / sizeof any_lines[0]);
		if (taunt == TAUNT_TAUNT)
		{
			lines = taunt_lines;
			count = static_cast<int>(sizeof taunt_lines / sizeof taunt_lines[0]);
		}
		else if (taunt == TAUNT_FLOURISH)
		{
			lines = flourish_lines;
			count = static_cast<int>(sizeof flourish_lines / sizeof flourish_lines[0]);
		}
		else if (taunt == TAUNT_GLOAT)
		{
			lines = gloat_lines;
			count = static_cast<int>(sizeof gloat_lines / sizeof gloat_lines[0]);
		}
		G_SoundOnEnt(ent, CHAN_VOICE, va("sound/chars/protocol/misc/30pro%03d.mp3", lines[Q_irand(0, count - 1)]));
		return qtrue;
	}
	case CLASS_R2D2:
		G_SoundOnEnt(ent, CHAN_VOICE, va("sound/chars/r2d2/misc/r2d2talk0%d.wav", Q_irand(1, 3)));
		return qtrue;
	case CLASS_R5D2:
		G_SoundOnEnt(ent, CHAN_VOICE, va("sound/chars/r5d2/misc/r5talk%d.wav", Q_irand(1, 4)));
		return qtrue;
	case CLASS_GONK:
		G_SoundOnEnt(ent, CHAN_VOICE, va("sound/chars/gonk/misc/gonktalk%d.wav", Q_irand(1, 2)));
		return qtrue;
	case CLASS_MOUSE:
		G_SoundOnEnt(ent, CHAN_VOICE, va("sound/chars/mouse/misc/mousego%d.wav", Q_irand(1, 3)));
		return qtrue;
	default:
		return qfalse;
	}
}

static void G_TauntSound(gentity_t* ent, int taunt)
{
	if (BG_IsAlreadyinTauntAnim(ent->client->ps.torsoAnim))
	{
		return;
	}
	if (G_DroidTauntSound(ent, taunt))
	{
		return;
	}

	switch (taunt)
	{
	case TAUNT_TAUNT:
	default:
		if (Q_irand(0, 1))
		{
			G_SpeechEvent(ent, Q_irand(EV_ANGER1, EV_ANGER3));
		}
		else
		{
			G_SpeechEvent(ent, Q_irand(EV_TAUNT1, EV_TAUNT3));
		}
		break;
	case TAUNT_BOW:
		break;
	case TAUNT_MEDITATE:
		//G_AddVoiceEvent(ent, EV_PUSHFAIL, 0);
		break;
	case TAUNT_FLOURISH:
		if (Q_irand(0, 1))
		{
			G_SpeechEvent(ent, Q_irand(EV_DEFLECT1, EV_DEFLECT3));
		}
		else
		{
			G_SpeechEvent(ent, Q_irand(EV_GLOAT1, EV_GLOAT3));
		}
		break;
	case TAUNT_GLOAT:
		G_SpeechEvent(ent, Q_irand(EV_VICTORY1, EV_VICTORY3));
		break;
	case TAUNT_SURRENDER:
		if (ent->client->NPC_class == CLASS_VADER || ent->client->NPC_class == CLASS_DESANN)
		{
			G_SpeechEvent(ent, Q_irand(EV_GLOAT1, EV_GLOAT3));
		}
		else
		{
			if (Q_irand(0, 1))
			{
				G_SpeechEvent(ent, Q_irand(EV_CONFUSE1, EV_CONFUSE3));
			}
			else
			{
				G_SpeechEvent(ent, Q_irand(EV_GIVEUP1, EV_GIVEUP4));
			}
		}
		break;
	case TAUNT_RELOAD:
		break;
	}
}

extern qboolean PM_CrouchAnim(int anim);
extern qboolean manual_saberblocking(const gentity_t* defender);
extern qboolean Block_Button_Held(const gentity_t* defender);
extern qboolean NPC_IsMando(const gentity_t* self);
extern qboolean PM_RestAnim(int anim);

// SJE 2026-12-03: Vader models (game/bg_modelanims.h) taunt with BOTH_VADERTAUNT, as CLASS_VADER does
static qboolean G_ModelVaderTaunt(const gentity_t* ent)
{
	return ent->playerModel >= 0 && ent->ghoul2.size() > ent->playerModel
		? BG_ModelVaderTaunt(ent->ghoul2[ent->playerModel].mFileName)
		: qfalse;
}

void G_SetTauntAnim(gentity_t* ent, const int taunt)
{
	const qboolean is_holding_block_button = ((ent->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0) ? qtrue : qfalse;
	//Normal Blocking

	if (!ent || !ent->client)
	{
		return;
	}

	if (ent->painDebounceTime > level.time)
	{
		return;
	}

	if (ent->client->ps.stats[STAT_HEALTH] <= 0)
	{
		return;
	}

	if (BG_IsAlreadyinTauntAnim(ent->client->ps.torsoAnim))
	{
		return;
	}

	if (taunt != TAUNT_RELOAD)
	{
		if (PM_CrouchAnim(ent->client->ps.legsAnim) ||
			PM_CrouchAnim(ent->client->ps.torsoAnim) ||
			PM_RestAnim(ent->client->ps.legsAnim) ||
			PM_RestAnim(ent->client->ps.torsoAnim))
		{
			return;
		}
	}

	if (is_holding_block_button || Block_Button_Held(ent))
	{
		return;
	}

	if (manual_saberblocking(ent))
	{
		return;
	}

	if (ent->client->ps.PlayerEffectFlags & 1 << PEF_SPRINTING)
	{
		return;
	}

	if (G_IsRidingVehicle(ent))
	{
		return;
	}

	if (ent->client->ps.weaponTime <= 0 && ent->client->ps.saberLockTime < level.time)
	{
		int anim = -1;

		switch (taunt)
		{
		case TAUNT_TAUNT:
			G_TauntSound(ent, TAUNT_TAUNT);
			if (ent->client->ps.weapon != WP_SABER) //SP
			{
				if (PM_WalkingAnim(ent->client->ps.legsAnim) || PM_RunningAnim(ent->client->ps.legsAnim))
				{
					//TORSO ONLY
					if (ent->client->NPC_class == CLASS_VADER || ent->client->NPC_class == CLASS_DESANN || G_ModelVaderTaunt(ent))
					{
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_VADERTAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else
					{
						if (ent->client->ps.weapon == WP_DISRUPTOR)
						{
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_TUSKENTAUNT1,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else
						{
							NPC_SetAnim(ent, SETANIM_TORSO, TORSO_HANDSIGNAL4,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
					}
				}
				else
				{
					if (ent->client->NPC_class == CLASS_VADER || ent->client->NPC_class == CLASS_DESANN || G_ModelVaderTaunt(ent))
					{
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_VADERTAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else
					{
						if (ent->client->ps.weapon == WP_DISRUPTOR)
						{
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_TUSKENTAUNT1,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else
						{
							NPC_SetAnim(ent, SETANIM_TORSO, TORSO_HANDSIGNAL4,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
					}
				}
			}
			else if (ent->client->ps.saber[0].tauntAnim != -1)
			{
				anim = ent->client->ps.saber[0].tauntAnim;
			}
			else if (ent->client->ps.dualSabers
				&& ent->client->ps.saber[1].tauntAnim != -1)
			{
				anim = ent->client->ps.saber[1].tauntAnim;
			}
			else
			{
				if (PM_WalkingAnim(ent->client->ps.legsAnim) || PM_RunningAnim(ent->client->ps.legsAnim))
				{
					//TORSO ONLY
					switch (ent->client->ps.saberAnimLevel)
					{
					case SS_FAST:
					case SS_TAVION:
						if (ent->client->ps.saber[1].Active())
						{
							//turn off second saber
							G_Sound(ent, ent->client->ps.saber[1].soundOff);
						}
						else if (ent->client->ps.saber[0].Active())
						{
							//turn off first
							G_Sound(ent, ent->client->ps.saber[0].soundOff);
						}
						ent->client->ps.SaberDeactivate();
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_GESTURE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						break;
					case SS_MEDIUM:
						if (ent->client->ps.saber[0].type == SABER_SINGLE_OBIWAN) //saber kylo
						{
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_SHOWOFF_OBI,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else
						{
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_ENGAGETAUNT,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						break;
					case SS_STRONG:
					case SS_DESANN:
					case SS_BLASTER: // SS_BLASTER (2026-10-14)
						if (ent->client->ps.saber[0].type == SABER_SINGLE_VADER || G_ModelVaderTaunt(ent)) //saber kylo
						{
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_VADERTAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else
						{
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_ENGAGETAUNT,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						break;
					case SS_DUAL:
						ent->client->ps.SaberActivate();
						if (ent->client->ps.dualSabers && ent->weaponModel[1] == -1)
						{
							G_RemoveHolsterModels(ent);
							WP_SaberAddG2SaberModels(ent, qtrue);
						}
						if (ent->client->ps.saber[0].type == SABER_DUAL_GRIE || ent->client->ps.saber[0].type == SABER_DUAL_GRIE4)
						{
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_STAFF_TAUNT,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else
						{
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_DUAL_TAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						break;
					case SS_STAFF:
						ent->client->ps.SaberActivate();
						if (ent->client->ps.dualSabers && ent->weaponModel[1] == -1)
						{
							G_RemoveHolsterModels(ent);
							WP_SaberAddG2SaberModels(ent, qtrue);
						}
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_STAFF_TAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						break;
					default:;
					}
#else
	// an NPC / bot with a set of known styles (NPC file saberStyle lines, bot class) only uses those (2026-10-15)
	if (ent->client->saberStylesKnown && !(ent->client->saberStylesKnown & 1 << saber_style))
	{
		return qfalse;
	}

	if (saber_style == SS_MEDIUM
		&& !(ent->client->saber[0].type == SABER_SINGLE_BACKHAND
			|| ent->client->saber[0].type == SABER_SINGLE_ASBACKHAND))
	{
		//SS_YELLOW is the default and always valid
		return qtrue;
	}

	if ((ent->client->saber[0].type == SABER_SINGLE_BACKHAND) && (saber_style != SS_STAFF))
	{
		return qfalse;
	}
	if ((ent->client->saber[0].type == SABER_SINGLE_ASBACKHAND) && (saber_style != SS_STAFF))
	{
		return qfalse;
	}
	//otherwise, check to see if the player has the skill to use this style
	switch (saber_style)
	{
	case SS_FAST:
		return qtrue;
	default:
		return qtrue;
	}
}

extern qboolean PM_InKnockDown(const playerState_t* ps);
extern qboolean PM_InSlapDown(const playerState_t* ps);
extern qboolean PM_InRoll(const playerState_t* ps);
void Cmd_SaberAttackCycle_f(gentity_t* ent)
{
	int select_level = 0;
	qboolean usingSiegeStyle = qfalse;

	if (!ent || !ent->client)
	{
		return;
	}

	if (level.intermissionQueued || level.intermissiontime)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"%s (saberAttackCycle)\n\"", G_GetStringEdString("MP_SVGAME", "CANNOT_TASK_INTERMISSION")));
		return;
	}

	if (ent->health <= 0
		|| ent->client->tempSpectate >= level.time
		|| ent->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		trap->SendServerCommand(ent - g_entities, va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "MUSTBEALIVE")));
		return;
	}

	if (ent->client->ps.m_iVehicleNum)
	{
		//in a vehicle like at-st
		const gentity_t* veh = &g_entities[ent->client->ps.m_iVehicleNum];

		if (veh->m_pVehicle && veh->m_pVehicle->m_pVehicleInfo->type == VH_WALKER)
			return;

		if (veh->m_pVehicle && veh->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
			return;
	}

	if (ent->r.svFlags & SVF_BOT)
	{
		if (ent->client->ps.weapon == WP_SABER && ent->client->ps.saberInFlight)
		{
			//saber not currently in use or available.
			return;
		}

		if (PM_InKnockDown(&ent->client->ps) || PM_InSlapDown(&ent->client->ps) || PM_InRoll(&ent->client->ps))
		{
			return;
		}
	}

	if (ent->client->ps.weapon != WP_SABER)
	{
		return;
	}

	if (G_SaberBlasterAIKeep(ent))
	{//a bot / NPC Kyle stays in SS_BLASTER (g_saberAIBlaster, 2026-11-15, item 371)
		return;
	}

	if ((ent->client->saber[0].type == SABER_SINGLE_BACKHAND) && ent->client->ps.fd.saberAnimLevel == SS_STAFF)
	{
		return;
	}

	if ((ent->client->saber[0].type == SABER_SINGLE_ASBACKHAND) && ent->client->ps.fd.saberAnimLevel == SS_STAFF)
	{
		return;
	}

	if ((ent->client->saber[0].type == SABER_STAFF_MAUL) && ent->client->ps.fd.saberAnimLevel == SS_STAFF)
	{
		return;
	}

	if ((ent->client->saber[0].type == SABER_STAFF_ELECTROSTAFF) && ent->client->ps.fd.saberAnimLevel == SS_STAFF)
	{
		return;
	}

	if (ent->client->saber[0].model[0] && ent->client->saber[1].model[0])
	{ //no cycling for akimbo
		if (WP_SaberCanTurnOffSomeBlades(&ent->client->saber[1]))
		{//can turn second saber off
			if (ent->client->ps.saberHolstered == 1)
			{//have one holstered
				//unholster it
				G_Sound(ent, CHAN_AUTO, ent->client->saber[1].soundOn);
				ent->client->ps.saberHolstered = 0;
				//g_active should take care of this, but...
				ent->client->ps.fd.saberAnimLevel = SS_DUAL;
			}
			else if (ent->client->ps.saberHolstered == 0)
			{//have none holstered
				if ((ent->client->saber[1].saberFlags2 & SFL2_NO_MANUAL_DEACTIVATE))
				{//can't turn it off manually
				}
				else if (ent->client->saber[1].bladeStyle2Start > 0
					&& (ent->client->saber[1].saberFlags2 & SFL2_NO_MANUAL_DEACTIVATE2))
				{//can't turn it off manually
				}
				else
				{
					//turn it off
					G_Sound(ent, CHAN_AUTO, ent->client->saber[1].soundOff);
					ent->client->ps.saberHolstered = 1;
					//g_active should take care of this, but...
					ent->client->ps.fd.saberAnimLevel = SS_FAST;
				}
			}
			else if (!ent->client->ps.saberInFlight)
			{// both off (after a bow or a meditation), SP: "first one is off, too, so just turn that one on"
				G_Sound(ent, CHAN_AUTO, ent->client->saber[0].soundOn);
				ent->client->ps.saberHolstered = 1;
				ent->client->ps.fd.saberAnimLevel = SS_FAST;
			}

			if (d_saberStanceDebug.integer)
			{
				trap->SendServerCommand(ent - g_entities, va("print \"SABERSTANCEDEBUG: Attempted to toggle dual saber blade.\n\""));
			}
			return;
		}
	}
	else if (ent->client->saber[0].numBlades > 1
		&& WP_SaberCanTurnOffSomeBlades(&ent->client->saber[0]))
	{ //use staff stance then.
		if (ent->client->ps.saberHolstered == 1)
		{//second blade off
			if (ent->client->ps.saberInFlight)
			{//can't turn second blade back on if it's in the air, you naughty boy!
				if (d_saberStanceDebug.integer)
				{
					trap->SendServerCommand(ent - g_entities, va("print \"SABERSTANCEDEBUG: Attempted to toggle staff blade in air.\n\""));
				}
				return;
			}
			//turn it on
			G_Sound(ent, CHAN_AUTO, ent->client->saber[0].soundOn);
			ent->client->ps.saberHolstered = 0;
			//g_active should take care of this, but...
			if (ent->client->saber[0].stylesForbidden)
			{//have a style we have to use
				WP_UseFirstValidSaberStyle(&ent->client->saber[0], &ent->client->saber[1], ent->client->ps.saberHolstered, &select_level);
				if (ent->client->ps.weaponTime <= 0)
				{ //not busy, set it now
					ent->client->ps.fd.saberAnimLevel = select_level;
#endif
				}
				else
				{ //can't set it now or we might cause unexpected chaining, so queue it
#ifdef SP_GAME
					switch (ent->client->ps.saberAnimLevel)
					{
					case SS_FAST:
					case SS_TAVION:
						if (ent->client->ps.saber[1].Active())
						{
							//turn off second saber
							G_Sound(ent, ent->client->ps.saber[1].soundOff);
						}
						else if (ent->client->ps.saber[0].Active())
						{
							//turn off first
							G_Sound(ent, ent->client->ps.saber[0].soundOff);
						}
						ent->client->ps.SaberDeactivate();
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_GESTURE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						break;
					case SS_MEDIUM:
						if (ent->client->ps.saber[0].type == SABER_SINGLE_OBIWAN) //saber kylo
						{
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_SHOWOFF_OBI,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else
						{
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_ENGAGETAUNT,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						break;
					case SS_STRONG:
					case SS_DESANN:
					case SS_BLASTER: // SS_BLASTER (2026-10-14)
						if (ent->client->ps.saber[0].type == SABER_SINGLE_VADER || G_ModelVaderTaunt(ent)) //saber kylo
						{
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_VADERTAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else
						{
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_ENGAGETAUNT,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						break;
					case SS_DUAL:
						ent->client->ps.SaberActivate();
						if (ent->client->ps.dualSabers && ent->weaponModel[1] == -1)
						{
							G_RemoveHolsterModels(ent);
							WP_SaberAddG2SaberModels(ent, qtrue);
						}
						if (ent->client->ps.saber[0].type == SABER_DUAL_GRIE || ent->client->ps.saber[0].type == SABER_DUAL_GRIE4)
						{
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_STAFF_TAUNT,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
#else
					ent->client->saberCycleQueue = select_level;
				}
			}
		}
		else if (ent->client->ps.saberHolstered == 0)
		{//both blades on
			if ((ent->client->saber[0].saberFlags2 & SFL2_NO_MANUAL_DEACTIVATE))
			{//can't turn it off manually
			}
			else if (ent->client->saber[0].bladeStyle2Start > 0
				&& (ent->client->saber[0].saberFlags2 & SFL2_NO_MANUAL_DEACTIVATE2))
			{//can't turn it off manually
			}
			else
			{
				//turn second one off
				G_Sound(ent, CHAN_AUTO, ent->client->saber[0].soundOff);
				ent->client->ps.saberHolstered = 1;
				//g_active should take care of this, but...
				if (ent->client->saber[0].singleBladeStyle != SS_NONE)
				{
					if (ent->client->ps.weaponTime <= 0)
					{ //not busy, set it now
						ent->client->ps.fd.saberAnimLevel = ent->client->saber[0].singleBladeStyle;
#endif
						}
					else
					{ //can't set it now or we might cause unexpected chaining, so queue it
#ifdef SP_GAME
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_DUAL_TAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						break;
					case SS_STAFF:
						ent->client->ps.SaberActivate();
						if (ent->client->ps.dualSabers && ent->weaponModel[1] == -1)
						{
							G_RemoveHolsterModels(ent);
							WP_SaberAddG2SaberModels(ent, qtrue);
						}
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_STAFF_TAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						break;
					default:;
					}
				}
			}
			break;
		case TAUNT_BOW:
			if (ent->client->ps.weapon != WP_SABER) //SP
			{
				if (PM_WalkingAnim(ent->client->ps.legsAnim) || PM_RunningAnim(ent->client->ps.legsAnim))
				{
					//TORSO ONLY
					if (ent->client->NPC_class == CLASS_VADER || ent->client->NPC_class == CLASS_DESANN || G_ModelVaderTaunt(ent))
					{
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_VADERTAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else
					{
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_BOW, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
				}
				else
				{
					NPC_SetAnim(ent, SETANIM_TORSO, BOTH_BOW, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
			}
			else if (ent->client->ps.saber[0].bowAnim != -1)
			{
				anim = ent->client->ps.saber[0].bowAnim;
			}
			else if (ent->client->ps.dualSabers
				&& ent->client->ps.saber[1].bowAnim != -1)
			{
				anim = ent->client->ps.saber[1].bowAnim;
			}
			else
			{
				if (PM_WalkingAnim(ent->client->ps.legsAnim) || PM_RunningAnim(ent->client->ps.legsAnim))
				{
					//TORSO ONLY
					if (ent->client->ps.saber[1].Active())
					{
						//turn off second saber
						G_Sound(ent, ent->client->ps.saber[1].soundOff);
					}
					else if (ent->client->ps.saber[0].Active())
					{
						//turn off first
						G_Sound(ent, ent->client->ps.saber[0].soundOff);
					}
					ent->client->ps.SaberDeactivate();
					NPC_SetAnim(ent, SETANIM_TORSO, BOTH_BOW, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				else
				{
					if (ent->client->ps.saber[1].Active())
					{
						//turn off second saber
						G_Sound(ent, ent->client->ps.saber[1].soundOff);
					}
					else if (ent->client->ps.saber[0].Active())
					{
						//turn off first
						G_Sound(ent, ent->client->ps.saber[0].soundOff);
					}
					ent->client->ps.SaberDeactivate();
					NPC_SetAnim(ent, SETANIM_TORSO, BOTH_BOW, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
			}
			break;
		case TAUNT_MEDITATE:
			//G_TauntSound(ent, TAUNT_MEDITATE);
			if (ent->client->ps.weapon != WP_SABER) //SP
			{
				if (PM_WalkingAnim(ent->client->ps.legsAnim) || PM_RunningAnim(ent->client->ps.legsAnim))
				{
					//TORSO ONLY
					if (ent->client->NPC_class == CLASS_VADER || ent->client->NPC_class == CLASS_DESANN || G_ModelVaderTaunt(ent))
					{
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_VADERTAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else
					{
						if (ent->client->ps.weapon == WP_DISRUPTOR)
						{
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_TUSKENTAUNT1,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else
						{
							NPC_SetAnim(ent, SETANIM_TORSO, TORSO_HANDSIGNAL1,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
					}
				}
				else
				{
					if (ent->client->NPC_class == CLASS_VADER || ent->client->NPC_class == CLASS_DESANN || G_ModelVaderTaunt(ent))
					{
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_VADERTAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else
					{
						anim = BOTH_MEDITATE1;
					}
				}
			}
			else if (ent->client->ps.saber[0].meditateAnim != -1)
			{
				anim = ent->client->ps.saber[0].meditateAnim;
			}
			else if (ent->client->ps.dualSabers
				&& ent->client->ps.saber[1].meditateAnim != -1)
			{
				anim = ent->client->ps.saber[1].meditateAnim;
			}
			else
			{
				if (PM_WalkingAnim(ent->client->ps.legsAnim) || PM_RunningAnim(ent->client->ps.legsAnim))
				{
					//TORSO ONLY
					NPC_SetAnim(ent, SETANIM_TORSO, TORSO_HANDSIGNAL1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				else
				{
					if (ent->client->ps.saber[1].Active())
					{
						//turn off second saber
						G_Sound(ent, ent->client->ps.saber[1].soundOff);
					}
					else if (ent->client->ps.saber[0].Active())
					{
						//turn off first
						G_Sound(ent, ent->client->ps.saber[0].soundOff);
					}
					ent->client->ps.SaberDeactivate();
					anim = BOTH_MEDITATE;
				}
			}
			break;
		case TAUNT_FLOURISH:
			G_TauntSound(ent, TAUNT_FLOURISH);
			if (ent->client->ps.weapon != WP_SABER) //SP
			{
				if (PM_WalkingAnim(ent->client->ps.legsAnim) || PM_RunningAnim(ent->client->ps.legsAnim))
				{
					//TORSO ONLY
					if (ent->client->NPC_class == CLASS_VADER || ent->client->NPC_class == CLASS_DESANN || G_ModelVaderTaunt(ent))
					{
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_VADERTAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else
					{
						if (ent->client->ps.weapon == WP_DISRUPTOR)
						{
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_TUSKENTAUNT1,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else
						{
							NPC_SetAnim(ent, SETANIM_TORSO, TORSO_HANDSIGNAL2,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
					}
				}
				else
				{
					if (ent->client->NPC_class == CLASS_VADER || ent->client->NPC_class == CLASS_DESANN || G_ModelVaderTaunt(ent))
					{
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_VADERTAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else
					{
						if (ent->client->ps.weapon == WP_DISRUPTOR)
						{
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_TUSKENTAUNT1,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else
						{
							NPC_SetAnim(ent, SETANIM_TORSO, TORSO_HANDSIGNAL2,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
					}
				}
			}
			else if (ent->client->ps.saber[0].flourishAnim != -1)
			{
				anim = ent->client->ps.saber[0].flourishAnim;
			}
			else if (ent->client->ps.dualSabers && ent->client->ps.saber[1].flourishAnim != -1)
			{
				anim = ent->client->ps.saber[1].flourishAnim;
#else
						ent->client->saberCycleQueue = ent->client->saber[0].singleBladeStyle;
					}
				}
			}
		}
		else if (!ent->client->ps.saberInFlight)
		{// all blades off (after a bow or a meditation), SP: "first one is not even on, turn only it on"
			G_Sound(ent, CHAN_AUTO, ent->client->saber[0].soundOn);
			ent->client->ps.saberHolstered = 1;
			if (ent->client->saber[0].singleBladeStyle != SS_NONE)
			{
				ent->client->ps.fd.saberAnimLevel = ent->client->saber[0].singleBladeStyle;
			}
		}
		if (d_saberStanceDebug.integer)
		{
			trap->SendServerCommand(ent - g_entities, va("print \"SABERSTANCEDEBUG: Attempted to toggle staff blade.\n\""));
		}
		return;
	}

	if (ent->client->saberCycleQueue)
	{ //resume off of the queue if we haven't gotten a chance to update it yet
		select_level = ent->client->saberCycleQueue;
	}
	else
	{
		select_level = ent->client->ps.fd.saberAnimLevel;
	}

	if (level.gametype == GT_SIEGE &&
		ent->client->siegeClass != -1 &&
		bgSiegeClasses[ent->client->siegeClass].saberStance)
	{ //we have a flag of useable stances so cycle through it instead
		int i = select_level + 1;

		usingSiegeStyle = qtrue;

		while (i != select_level)
		{ //cycle around upward til we hit the next style or end up back on this one
			if (i >= SS_NUM_SABER_STYLES)
			{ //loop back around to the first valid
				i = SS_FAST;
			}

			if (bgSiegeClasses[ent->client->siegeClass].saberStance & (1 << i))
			{ //we can use this one, select it and break out.
				select_level = i;
				break;
			}
			i++;
		}

		if (d_saberStanceDebug.integer)
		{
			trap->SendServerCommand(ent - g_entities, va("print \"SABERSTANCEDEBUG: Attempted to cycle given class stance.\n\""));
		}
	}
	else
	{
		// SS_BLASTER (2026-10-14): explicit cycle order, single saber styles FAST..TAVION then BLASTER
		select_level = BG_NextSaberStyleInCycle(select_level);

		for (int attempts = 0; attempts < SS_TAVION + 1; attempts++)
		{
			if (select_level >= SS_NUM_SABER_STYLES || select_level == SS_DUAL || select_level == SS_STAFF)
			{
				if ((ent->client->saber[0].type == SABER_SINGLE_BACKHAND))
				{
					select_level = SS_STAFF;
				}
				else if ((ent->client->saber[0].type == SABER_SINGLE_ASBACKHAND))
				{
					select_level = SS_STAFF;
				}
				else
				{
					select_level = SS_FAST;
				}
			}

			if (G_ValidSaberStyle(ent, select_level))
			{
				break;
			}

			//no dice, keep looking
			select_level = BG_NextSaberStyleInCycle(select_level); // SS_BLASTER (2026-10-14)
		}

		if (d_saberStanceDebug.integer)
		{
			trap->SendServerCommand(ent - g_entities, va("print \"SABERSTANCEDEBUG: Attempted to cycle stance normally.\n\""));
		}
	}

	if (!usingSiegeStyle)
	{
		//make sure it's valid, change it if not
		WP_UseFirstValidSaberStyle(&ent->client->saber[0], &ent->client->saber[1], ent->client->ps.saberHolstered, &select_level);
	}

	if (ent->client->ps.weaponTime <= 0)
	{ //not busy, set it now
		ent->client->ps.fd.saber_anim_levelBase = ent->client->ps.fd.saberAnimLevel = select_level;

		if (!ent->client->ps.saberInFlight)
		{
			if (!(((ent->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0)) && !PM_SaberInAttack(ent->client->ps.saberMove) && ent->client->ps.saberLockTime < level.time) // lets do a movement when changing styles // need better anims for this
			{
				G_SetAnim(ent, &ent->client->pers.cmd, SETANIM_TORSO, BOTH_STAND2TO1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);

				if (!(ent->r.svFlags & SVF_BOT)) // only player
				{
					if (ent->client->ps.saberHolstered)
					{
						G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/weapons/saber/saber_catch.mp3"));
					}
					else
					{
						G_Sound(ent, CHAN_AUTO, G_SoundIndex(va("sound/weapons/saber/lowswing%i.wav", Q_irand(1, 7))));
					}
				}
			}
		}
#endif
			}
	else
	{ //can't set it now or we might cause unexpected chaining, so queue it
#ifdef SP_GAME
				if (PM_WalkingAnim(ent->client->ps.legsAnim) || PM_RunningAnim(ent->client->ps.legsAnim))
				{
					//TORSO ONLY
					switch (ent->client->ps.saberAnimLevel)
					{
					case SS_FAST:
					case SS_TAVION:
						if (!ent->client->ps.SaberActive())
						{
							//turn on the saber if it's not on
							ent->client->ps.SaberActivate();
						}
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_SHOWOFF_FAST, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						break;
					case SS_MEDIUM:
						if (!ent->client->ps.SaberActive())
						{
							//turn on the saber if it's not on
							ent->client->ps.SaberActivate();
						}
						if (ent->client->ps.saber[0].type == SABER_SINGLE_OBIWAN) //saber kylo
						{
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_SHOWOFF_OBI,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else
						{
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_SHOWOFF_MEDIUM,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						break;
					case SS_STRONG:
					case SS_DESANN:
					case SS_BLASTER: // SS_BLASTER (2026-10-14)
						if (!ent->client->ps.SaberActive())
						{
							//turn on the saber if it's not on
							ent->client->ps.SaberActivate();
						}
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_SHOWOFF_STRONG, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						break;
					case SS_DUAL:
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_SHOWOFF_DUAL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						break;
					case SS_STAFF:
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_SHOWOFF_STAFF, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						break;
					default:;
					}
				}
				else
				{
					switch (ent->client->ps.saberAnimLevel)
					{
					case SS_FAST:
					case SS_TAVION:
						if (!ent->client->ps.SaberActive())
						{
							//turn on the saber if it's not on
							ent->client->ps.SaberActivate();
						}
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_SHOWOFF_FAST, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						break;
					case SS_MEDIUM:
						if (!ent->client->ps.SaberActive())
						{
							//turn on the saber if it's not on
							ent->client->ps.SaberActivate();
						}
						if (ent->client->ps.saber[0].type == SABER_SINGLE_OBIWAN) //saber kylo
						{
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_SHOWOFF_OBI,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else
						{
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_SHOWOFF_MEDIUM,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						break;
					case SS_STRONG:
					case SS_DESANN:
					case SS_BLASTER: // SS_BLASTER (2026-10-14)
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_SHOWOFF_STRONG, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						break;
					case SS_DUAL:
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_SHOWOFF_DUAL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						break;
					case SS_STAFF:
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_SHOWOFF_STAFF, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						break;
					default:;
					}
				}
				ent->client->ps.SaberActivate();
				if (ent->client->ps.dualSabers && ent->weaponModel[1] == -1)
				{
					G_RemoveHolsterModels(ent);
					WP_SaberAddG2SaberModels(ent, qtrue);
				}
			}
			break;
		case TAUNT_GLOAT:
			G_TauntSound(ent, TAUNT_GLOAT);
			if (ent->client->ps.weapon != WP_SABER) //SP
			{
				if (PM_WalkingAnim(ent->client->ps.legsAnim) || PM_RunningAnim(ent->client->ps.legsAnim))
				{
					//TORSO ONLY
					if (ent->client->NPC_class == CLASS_VADER || ent->client->NPC_class == CLASS_DESANN || G_ModelVaderTaunt(ent))
					{
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_VADERTAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else
					{
						if (ent->client->ps.weapon == WP_DISRUPTOR)
						{
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_TUSKENTAUNT1,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else
						{
							NPC_SetAnim(ent, SETANIM_TORSO, TORSO_HANDSIGNAL3,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
					}
				}
				else
				{
					if (ent->client->NPC_class == CLASS_VADER || ent->client->NPC_class == CLASS_DESANN || G_ModelVaderTaunt(ent))
					{
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_VADERTAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else
					{
						if (ent->client->ps.weapon == WP_DISRUPTOR)
						{
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_TUSKENTAUNT1,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else
						{
							NPC_SetAnim(ent, SETANIM_TORSO, TORSO_HANDSIGNAL3,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
					}
				}
			}
			else if (ent->client->ps.saber[0].gloatAnim != -1)
			{
				anim = ent->client->ps.saber[0].gloatAnim;
			}
			else if (ent->client->ps.dualSabers
				&& ent->client->ps.saber[1].gloatAnim != -1)
			{
				anim = ent->client->ps.saber[1].gloatAnim;
			}
			else
			{
				if (PM_WalkingAnim(ent->client->ps.legsAnim) || PM_RunningAnim(ent->client->ps.legsAnim))
				{
					//TORSO ONLY
					switch (ent->client->ps.saberAnimLevel)
					{
					case SS_FAST:
					case SS_TAVION:
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_VICTORY_FAST, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						if (!ent->client->ps.SaberActive())
						{
							//turn on the saber if it's not on
							ent->client->ps.SaberActivate();
						}
						break;
					case SS_MEDIUM:
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_VICTORY_MEDIUM, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						if (!ent->client->ps.SaberActive())
						{
							//turn on the saber if it's not on
							ent->client->ps.SaberActivate();
						}
						break;
					case SS_STRONG:
					case SS_DESANN:
					case SS_BLASTER: // SS_BLASTER (2026-10-14)
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_VICTORY_STRONG, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						if (!ent->client->ps.SaberActive())
						{
							//turn on the saber if it's not on
							ent->client->ps.SaberActivate();
						}
						break;
					case SS_DUAL:
						if (ent->client->ps.dualSabers && ent->weaponModel[1] == -1)
						{
							G_RemoveHolsterModels(ent);
							WP_SaberAddG2SaberModels(ent, qtrue);
						}
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_VICTORY_DUAL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						if (!ent->client->ps.SaberActive())
						{
							//turn on the saber if it's not on
							ent->client->ps.SaberActivate();
						}
						break;
					case SS_STAFF:
						if (ent->client->ps.dualSabers && ent->weaponModel[1] == -1)
						{
							G_RemoveHolsterModels(ent);
							WP_SaberAddG2SaberModels(ent, qtrue);
						}
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_SHOWOFF_STAFF, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						if (!ent->client->ps.SaberActive())
						{
							//turn on the saber if it's not on
							ent->client->ps.SaberActivate();
						}
						break;
					default:;
					}
				}
				else
				{
					switch (ent->client->ps.saberAnimLevel)
					{
					case SS_FAST:
					case SS_TAVION:
						if (!ent->client->ps.SaberActive())
						{
							//turn on the saber if it's not on
							ent->client->ps.SaberActivate();
						}
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_VICTORY_FAST, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						break;
					case SS_MEDIUM:
						if (!ent->client->ps.SaberActive())
						{
							//turn on the saber if it's not on
							ent->client->ps.SaberActivate();
						}
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_VICTORY_MEDIUM, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						break;
					case SS_STRONG:
					case SS_DESANN:
					case SS_BLASTER: // SS_BLASTER (2026-10-14)
						if (!ent->client->ps.SaberActive())
						{
							//turn on the saber if it's not on
							ent->client->ps.SaberActivate();
						}
						if (ent->client->ps.dualSabers && ent->weaponModel[1] == -1)
						{
							G_RemoveHolsterModels(ent);
							WP_SaberAddG2SaberModels(ent, qtrue);
						}
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_VICTORY_STRONG, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						break;
					case SS_DUAL:
						ent->client->ps.SaberActivate();
						if (ent->client->ps.dualSabers && ent->weaponModel[1] == -1)
						{
							G_RemoveHolsterModels(ent);
							WP_SaberAddG2SaberModels(ent, qtrue);
						}
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_VICTORY_DUAL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						break;
					case SS_STAFF:
						ent->client->ps.SaberActivate();
						if (ent->client->ps.dualSabers && ent->weaponModel[1] == -1)
						{
							G_RemoveHolsterModels(ent);
							WP_SaberAddG2SaberModels(ent, qtrue);
						}
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_SHOWOFF_STAFF, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						break;
					default:;
					}
				}
			}
			break;
		case TAUNT_SURRENDER:
			G_TauntSound(ent, TAUNT_SURRENDER);
			if (ent->client->ps.weapon != WP_SABER) //SP
			{
				if (PM_WalkingAnim(ent->client->ps.legsAnim) || PM_RunningAnim(ent->client->ps.legsAnim))
				{
					//TORSO ONLY
					if (ent->client->NPC_class == CLASS_VADER || ent->client->NPC_class == CLASS_DESANN || G_ModelVaderTaunt(ent))
					{
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_VADERTAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else
					{
						if (ent->client->ps.weapon == WP_DISRUPTOR)
						{
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_TUSKENTAUNT1,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else
						{
							NPC_SetAnim(ent, SETANIM_TORSO, TORSO_HANDSIGNAL4,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
					}
				}
				else
				{
					if (ent->client->NPC_class == CLASS_VADER || ent->client->NPC_class == CLASS_DESANN || G_ModelVaderTaunt(ent))
					{
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_VADERTAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else
					{
						if (ent->client->ps.torsoAnim != BOTH_COWER1 && ent->client->ps.torsoAnim != BOTH_COWER1_START)
						{
							anim = BOTH_COWER1_START;
						}
						else if (ent->client->ps.torsoAnim == BOTH_COWER1_START)
						{
							anim = BOTH_COWER1;
						}
					}
				}
			}
			else if (ent->client->ps.saber[0].surrenderAnim != -1)
			{
				anim = ent->client->ps.saber[0].surrenderAnim;
			}
			else if (ent->client->ps.dualSabers
				&& ent->client->ps.saber[1].surrenderAnim != -1)
			{
				anim = ent->client->ps.saber[1].surrenderAnim;
			}
			else
			{
				if (PM_WalkingAnim(ent->client->ps.legsAnim) || PM_RunningAnim(ent->client->ps.legsAnim))
				{
					//TORSO ONLY
					if (ent->client->NPC_class == CLASS_VADER || ent->client->NPC_class == CLASS_DESANN || G_ModelVaderTaunt(ent))
					{
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_VADERTAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else
					{
						NPC_SetAnim(ent, SETANIM_TORSO, TORSO_HANDSIGNAL4, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
				}
				else
				{
					if (ent->client->NPC_class == CLASS_VADER || ent->client->NPC_class == CLASS_DESANN || G_ModelVaderTaunt(ent))
					{
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_VADERTAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else
					{
						if (ent->client->ps.saber[1].Active())
						{
							//turn off second saber
							G_Sound(ent, ent->client->ps.saber[1].soundOff);
						}
						else if (ent->client->ps.saber[0].Active())
						{
							//turn off first
							G_Sound(ent, ent->client->ps.saber[0].soundOff);
						}
						ent->client->ps.SaberDeactivate();
						anim = PLAYER_SURRENDER_START;
					}
				}
			}
			break;
		case TAUNT_RELOAD:
			if (IsHoldingReloadableGun(ent)) //SP
			{
				if (ent->reloadTime > 0)
				{
					CancelReload(ent);
				}
				else
				{
					WP_ReloadGun(ent);
				}
				break;
			}
			if (PM_WalkingAnim(ent->client->ps.legsAnim) || PM_RunningAnim(ent->client->ps.legsAnim))
			{
				//TORSO ONLY
				switch (ent->client->ps.saberAnimLevel)
				{
				case SS_FAST:
				case SS_TAVION:
					if (ent->client->ps.saber[1].Active())
					{
						//turn off second saber
						G_Sound(ent, ent->client->ps.saber[1].soundOff);
					}
					else if (ent->client->ps.saber[0].Active())
					{
						//turn off first
						G_Sound(ent, ent->client->ps.saber[0].soundOff);
					}
					ent->client->ps.SaberDeactivate();
					NPC_SetAnim(ent, SETANIM_TORSO, BOTH_GESTURE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					break;
				case SS_MEDIUM:
					if (ent->client->ps.saber[0].type == SABER_SINGLE_OBIWAN) //saber kylo
					{
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_SHOWOFF_OBI,
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else
					{
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_ENGAGETAUNT,
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					break;
				case SS_STRONG:
				case SS_DESANN:
				case SS_BLASTER: // SS_BLASTER (2026-10-14)
					if (ent->client->ps.saber[0].type == SABER_SINGLE_VADER || G_ModelVaderTaunt(ent)) //saber kylo
					{
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_VADERTAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else
					{
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_ENGAGETAUNT,
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					break;
				case SS_DUAL:
					ent->client->ps.SaberActivate();
					if (ent->client->ps.dualSabers && ent->weaponModel[1] == -1)
					{
						G_RemoveHolsterModels(ent);
						WP_SaberAddG2SaberModels(ent, qtrue);
					}
					if (ent->client->ps.saber[0].type == SABER_DUAL_GRIE || ent->client->ps.saber[0].type == SABER_DUAL_GRIE4)
					{
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_STAFF_TAUNT,
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else
					{
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_DUAL_TAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					break;
				case SS_STAFF:
					ent->client->ps.SaberActivate();
					if (ent->client->ps.dualSabers && ent->weaponModel[1] == -1)
					{
						G_RemoveHolsterModels(ent);
						WP_SaberAddG2SaberModels(ent, qtrue);
					}
					NPC_SetAnim(ent, SETANIM_TORSO, BOTH_STAFF_TAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					break;
				default:;
				}
			}
			else
			{
				switch (ent->client->ps.saberAnimLevel)
				{
				case SS_FAST:
				case SS_TAVION:
					if (ent->client->ps.saber[1].Active())
					{
						//turn off second saber
						G_Sound(ent, ent->client->ps.saber[1].soundOff);
					}
					else if (ent->client->ps.saber[0].Active())
					{
						//turn off first
						G_Sound(ent, ent->client->ps.saber[0].soundOff);
					}
					ent->client->ps.SaberDeactivate();
					NPC_SetAnim(ent, SETANIM_TORSO, BOTH_GESTURE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					break;
				case SS_MEDIUM:
					if (ent->client->ps.saber[0].type == SABER_SINGLE_OBIWAN) //saber kylo
					{
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_SHOWOFF_OBI,
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else
					{
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_ENGAGETAUNT,
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					break;
				case SS_STRONG:
				case SS_DESANN:
				case SS_BLASTER: // SS_BLASTER (2026-10-14)
					if (ent->client->ps.saber[0].type == SABER_SINGLE_VADER || G_ModelVaderTaunt(ent)) //saber kylo
					{
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_VADERTAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else
					{
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_ENGAGETAUNT,
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					break;
				case SS_DUAL:
					ent->client->ps.SaberActivate();
					if (ent->client->ps.dualSabers && ent->weaponModel[1] == -1)
					{
						G_RemoveHolsterModels(ent);
						WP_SaberAddG2SaberModels(ent, qtrue);
					}
					if (ent->client->ps.saber[0].type == SABER_DUAL_GRIE || ent->client->ps.saber[0].type == SABER_DUAL_GRIE4)
					{
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_STAFF_TAUNT,
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					else
					{
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_DUAL_TAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					break;
				case SS_STAFF:
					ent->client->ps.SaberActivate();
					if (ent->client->ps.dualSabers && ent->weaponModel[1] == -1)
					{
						G_RemoveHolsterModels(ent);
						WP_SaberAddG2SaberModels(ent, qtrue);
					}
					NPC_SetAnim(ent, SETANIM_TORSO, BOTH_STAFF_TAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					break;
				default:;
				}
			}
			break;
		default:;
		}

		if (anim != -1)
		{
			if (ent->client->ps.groundEntityNum != ENTITYNUM_NONE || NPC_IsMando(ent))
			{
				int parts = SETANIM_TORSO;

				if (anim != BOTH_ENGAGETAUNT)
				{
					parts = SETANIM_BOTH;
					VectorClear(ent->client->ps.velocity);
				}
				NPC_SetAnim(ent, parts, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
		}
	}
}

static void G_SetsaberdownorAnim(gentity_t* ent)
{
	const qboolean is_holding_block_button = ((ent->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) != 0) ? qtrue : qfalse;
	const qboolean is_holding_block_button_and_attack = ((ent->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCKANDATTACK) != 0) ? qtrue : qfalse;
	const qboolean is_sprinting = ((ent->client->ps.PlayerEffectFlags & 1 << PEF_SPRINTING) != 0) ? qtrue : qfalse;

	if (ent->client->ps.saberLockTime >= level.time)
	{
		return;
	}

	// Cannot change from saber while holding block
	if ((is_holding_block_button == qtrue || is_holding_block_button_and_attack == qtrue || is_sprinting == qtrue))
	{
		return;
	}

	if (PM_InKataAnim(ent->client->ps.legsAnim) ||
		PM_InKataAnim(ent->client->ps.torsoAnim) ||
		PM_InLedgeMove(ent->client->ps.legsAnim) ||
		PM_InLedgeMove(ent->client->ps.torsoAnim) ||
		IsSurrendering(ent))
	{
		return;
	}

	if (ent->client->ps.weapon == WP_SABER)
	{
		if (ent->client && ent->client->ps.weaponTime < 1 && ent->watertype != CONTENTS_WATER)
		{
			if (ent->client->ps.SaberActive())
			{
				// deactivate saber
				ent->client->ps.SaberDeactivate();

				if (!g_noIgniteTwirl->integer && !is_holding_block_button)
				{//twirl on
					switch (ent->client->ps.saberAnimLevel)
					{
					case SS_DUAL:
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_GRIEVOUS_SABERON, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						G_Sound(ent, ent->client->ps.saber[0].soundOff);
						break;
					case SS_STAFF:
					case SS_NONE:
					case SS_FAST:
					case SS_MEDIUM:
					case SS_STRONG:
					case SS_TAVION:
					case SS_DESANN:
					case SS_BLASTER: // SS_BLASTER (2026-10-14)
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_STAND2TO1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						G_Sound(ent, ent->client->ps.saber[0].soundOff);
						break;
					default:
						NPC_SetAnim(ent, SETANIM_TORSO, BOTH_STAND2TO1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						G_Sound(ent, ent->client->ps.saber[0].soundOff);
						break;
					}
				}
				else
				{//twirl off
					G_Sound(ent, ent->client->ps.saber[0].soundOff);
				}

				// prevent actions for 200ms after holster
				ent->client->ps.weaponTime = 200;
			}
			// SABER OFF
			else
			{			// activate saber
				ent->client->ps.SaberActivate();

				if (!g_noIgniteTwirl->integer && !is_holding_block_button) //twirl on
				{
					if (PM_RunningAnim(ent->client->ps.legsAnim) || ent->client->ps.groundEntityNum == ENTITYNUM_NONE || in_camera)
					{// airborne or running
						switch (ent->client->ps.saberAnimLevel)
						{
						case SS_DUAL:
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_GRIEVOUS_SABERON, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							G_Sound(ent, ent->client->ps.saber[0].soundOn);
							break;
						case SS_STAFF:
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_SABER_BACKHAND_IGNITION, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							G_Sound(ent, ent->client->ps.saber[0].soundOn);
							break;
						case SS_NONE:
						case SS_FAST:
						case SS_MEDIUM:
						case SS_STRONG:
						case SS_TAVION:
						case SS_DESANN:
						case SS_BLASTER: // SS_BLASTER (2026-10-14)
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_STAND1TO2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							G_Sound(ent, ent->client->ps.saber[0].soundOn);
							break;
						default:
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_STAND1TO2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							G_Sound(ent, ent->client->ps.saber[0].soundOn);
							break;
						}
					}
					else if (PM_WalkingAnim(ent->client->ps.legsAnim))
					{// walking
						switch (ent->client->ps.saberAnimLevel)
						{
						case SS_DUAL:
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_GRIEVOUS_SABERON, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							G_Sound(ent, ent->client->ps.saber[0].soundOn);
							break;
						case SS_STAFF:
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_SABER_BACKHAND_IGNITION, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							G_Sound(ent, ent->client->ps.saber[0].soundOn);
							break;
						case SS_NONE:
						case SS_FAST:
						case SS_MEDIUM:
						case SS_STRONG:
						case SS_TAVION:
						case SS_DESANN:
						case SS_BLASTER: // SS_BLASTER (2026-10-14)
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_SABER_IGNITION_JFA, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							G_Sound(ent, ent->client->ps.saber[0].soundOn);
							break;
						default:
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_SABER_IGNITION_JFA, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							G_Sound(ent, ent->client->ps.saber[0].soundOn);
							break;
						}
					}
					else
					{// standing still
						switch (ent->client->ps.saberAnimLevel)
						{
						case SS_DUAL:
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_GRIEVOUS_SABERON, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							G_Sound(ent, ent->client->ps.saber[0].soundOn);
							break;
						case SS_STAFF:
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_SABER_BACKHAND_IGNITION, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							G_Sound(ent, ent->client->ps.saber[0].soundOn);
							break;
						case SS_NONE:
						case SS_FAST:
						case SS_MEDIUM:
						case SS_STRONG:
						case SS_TAVION:
						case SS_DESANN:
							if (ent->client->ps.saber[0].type == SABER_SINGLE_BACKHAND || ent->client->ps.saber[0].type == SABER_SINGLE_ASBACKHAND)
							{
								NPC_SetAnim(ent, SETANIM_TORSO, BOTH_SABER_BACKHAND_IGNITION, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else if (ent->client->ps.saber[0].type == SABER_SINGLE_YODA)
							{
								NPC_SetAnim(ent, SETANIM_TORSO, BOTH_SABER_IGNITION_JFA, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else if (ent->client->ps.saber[0].type == SABER_SINGLE_DOOKU)
							{
								NPC_SetAnim(ent, SETANIM_TORSO, BOTH_DOOKU_SMALLDRAW, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else if (ent->client->ps.saber[0].type == SABER_UNSTABLE || ent->client->ps.saber[0].type == SABER_SINGLE_KYLO_REN)
							{
								NPC_SetAnim(ent, SETANIM_TORSO, BOTH_SABERSTANCE_STANCE_ALT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else if (ent->client->ps.saber[0].type == SABER_SINGLE_OBIWAN)
							{
								NPC_SetAnim(ent, SETANIM_TORSO, BOTH_SHOWOFF_OBI, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else if (ent->client->ps.saber[0].type == SABER_SFX || ent->client->ps.saber[0].type == SABER_SINGLE_REY)
							{
								NPC_SetAnim(ent, SETANIM_TORSO, BOTH_SABER_IGNITION_JFA, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else if (ent->client->ps.saber[0].type == SABER_DUAL_GRIE || ent->client->ps.saber[0].type == SABER_DUAL_GRIE4)
							{
								NPC_SetAnim(ent, SETANIM_TORSO, BOTH_GRIEVOUS_SABERON, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else
							{
								NPC_SetAnim(ent, SETANIM_TORSO, BOTH_STAND1TO2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							G_Sound(ent, ent->client->ps.saber[0].soundOn);
							break;
						case SS_BLASTER: // SS_BLASTER (2026-10-14)
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_STAND1TO2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							G_Sound(ent, ent->client->ps.saber[0].soundOn);
							break;
						default:
							NPC_SetAnim(ent, SETANIM_TORSO, BOTH_STAND1TO2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							G_Sound(ent, ent->client->ps.saber[0].soundOn);
							break;
						}
					}
				}
				else // twirl is off or we are doing a ledge move, so just do a normal draw anim
				{
					// no anim
					G_Sound(ent, ent->client->ps.saber[0].soundOn);
				}
			}
		}
	}
	else
	{
		// NON-SABER WEAPONS
		if (IsHoldingReloadableGun(ent))
		{
			if (ent->reloadTime > 0)
			{
				CancelReload(ent);
			}
			else
			{
				WP_ReloadGun(ent);
			}
		}
		else
		{
			G_SetTauntAnim(ent, TAUNT_TAUNT);
		}
	}
}

extern cvar_t* g_saberPickuppableDroppedSabers;
extern void WP_RemoveSaber(gentity_t* ent, int saberNum);
extern void CG_ChangeWeapon(int num);
extern void ChangeWeapon(const gentity_t* ent, int new_weapon);

static void Cmd_SaberDrop_f(gentity_t* ent, const int saberNum)
{
	if (saberNum < 0)
	{
		return;
	}
	if (saberNum > 1)
	{
		return;
	}
	if (!ent || !ent->client)
	{
		return;
	}
	if (ent->weaponModel[saberNum] <= 0)
	{
		return;
	}

	if (ent->client->ps.weapon != WP_SABER)
	{
		return;
	}

	if (ent->client->ps.weaponTime > 0)
	{
		return;
	}

	if (ent->client->ps.saberMove != LS_READY
		&& ent->client->ps.saberMove != LS_PUTAWAY
		&& ent->client->ps.saberMove != LS_DRAW
		&& ent->client->ps.saberMove != LS_DRAW2
		&& ent->client->ps.saberMove != LS_DRAW3
		&& ent->client->ps.saberMove != LS_NONE)
	{
		return;
	}

	if (!g_saberPickuppableDroppedSabers->integer)
	{
		return;
	}

	if (!ent->client->ps.saber[saberNum].name
		|| !ent->client->ps.saber[saberNum].name[0])
	{
		return;
	}

	//have a valid string to use for saberType

	//turn it into a pick-uppable item!
	if (G_DropSaberItem(ent->client->ps.saber[saberNum].name,
		ent->client->ps.saber[saberNum].blade[0].color,
		saberNum == 0 ? ent->client->renderInfo.handRPoint : ent->client->renderInfo.handLPoint,
		ent->client->ps.velocity,
		ent->currentAngles)
		!= nullptr)
	{
		//dropped it
		WP_RemoveSaber(ent, saberNum);
	}

	if (ent->weaponModel[0] <= 0
		&& ent->weaponModel[1] <= 0)
	{
		//no sabers left!
		//remove saber from inventory
		ent->client->ps.stats[STAT_WEAPONS] &= ~(1 << WP_SABER);
		//change weapons
		if (ent->s.number < MAX_CLIENTS)
		{
			//player
			CG_ChangeWeapon(WP_NONE);
		}
		else
		{
			ChangeWeapon(ent, WP_NONE);
		}
		ent->client->ps.weapon = WP_NONE;
	}
}

void G_RemoveWeather()
{
	gi.SendConsoleCommand(va("execq Weather/clear.cfg"));
}
/*
=================
ClientCommand
=================
*/
extern void Svcmd_FighterTest_f(); // (2026-10-13) g_vehicles.cpp
// ---------------------------------------------------------------------------------------------
// Ally orders (2026-11-09): console commands ally_follow, ally_hold, ally_attack, bound on the controls page.
// The player gives the order to every ally NPC within ALLY_ORDER_RANGE that follows him or got one of these orders
// before (leader = player and BS_FOLLOW_LEADER / BS_STAND_GUARD / BS_STAND_AND_SHOOT / BS_HUNT_AND_KILL). Scripted or mission NPCs
// (other behaviour states, no leader, cinematic spawnflag) are left alone. The existing Use toggle on an ally
// (NPC_Use: follow <-> hunt) keeps working, because NPC_backupinfo is filled in the same way.
//   ally_follow: follow the player again
//   ally_hold:   stay here (stand guard; they still shoot at enemies they see)
//   ally_attack: hunt; the enemy under the crosshair becomes their target if there is one
// ---------------------------------------------------------------------------------------------
enum allyOrder_t
{
	ALLY_ORDER_FOLLOW,
	ALLY_ORDER_HOLD,
	ALLY_ORDER_ATTACK
};

constexpr float ALLY_ORDER_RANGE = 1024.0f;
extern void G_SetEnemy(gentity_t* self, gentity_t* enemy);
extern qboolean PM_HasAnimation(const gentity_t* ent, int animation);
#else
		ent->client->ps.fd.saber_anim_levelBase = ent->client->saberCycleQueue = select_level;
	}
}

void Cmd_EngageDuel_f(gentity_t* ent)
{
	trace_t tr = { 0 };
	vec3_t forward = { 0 }, fwd_org = { 0 };

	if (!g_privateDuel.integer)
	{
		return;
	}

	if (level.gametype == GT_DUEL || level.gametype == GT_POWERDUEL)
	{
		//rather pointless in this mode..
		trap->SendServerCommand(ent - g_entities,
			va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "NODUEL_GAMETYPE")));
		return;
	}

	if (ent->client->ps.duelTime >= level.time)
	{
		return;
	}

	if (ent->client->ps.weapon != WP_SABER)
	{
		return;
	}

	if (ent->client->ps.saberInFlight)
	{
		return;
	}

	if (ent->client->ps.duelInProgress)
	{
		return;
	}

	AngleVectors(ent->client->ps.viewangles, forward, NULL, NULL);

	fwd_org[0] = ent->client->ps.origin[0] + forward[0] * 256;
	fwd_org[1] = ent->client->ps.origin[1] + forward[1] * 256;
	fwd_org[2] = ent->client->ps.origin[2] + ent->client->ps.viewheight + forward[2] * 256;

	trap->Trace(&tr, ent->client->ps.origin, NULL, NULL, fwd_org, ent->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);

	G_SetAnim(ent, &ent->client->pers.cmd, SETANIM_TORSO, BOTH_ENGAGETAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);

	if (tr.fraction != 1 && tr.entityNum < MAX_CLIENTS)
	{
		gentity_t* challenged = &g_entities[tr.entityNum];

		if (!challenged || !challenged->client || !challenged->inuse ||
			challenged->health < 1 || challenged->client->ps.stats[STAT_HEALTH] < 1 ||
			challenged->client->ps.weapon != WP_SABER || challenged->client->ps.duelInProgress ||
			challenged->client->ps.saberInFlight)
		{
			return;
		}

		if (!g_friendlyFire.integer && (level.gametype >= GT_TEAM && OnSameTeam(ent, challenged)))
		{
			return;
		}

		if (challenged->client->ps.duelIndex == ent->s.number && challenged->client->ps.duelTime >= level.time)
		{
			trap->SendServerCommand(-1, va("print \"%s %s %s!\n\"", challenged->client->pers.netname,
				G_GetStringEdString("MP_SVGAME", "PLDUELACCEPT"),
				ent->client->pers.netname));

			ent->client->ps.duelInProgress = qtrue;
			challenged->client->ps.duelInProgress = qtrue;

			ent->client->ps.duelTime = level.time + 2000;
			challenged->client->ps.duelTime = level.time + 2000;

			ent->client->ps.powerups[PW_FORCE_ENLIGHTENED_LIGHT] = 0;
			ent->client->ps.powerups[PW_FORCE_ENLIGHTENED_DARK] = 0;
			ent->client->ps.powerups[PW_FORCE_BOON] = 0;
			challenged->client->ps.powerups[PW_FORCE_ENLIGHTENED_LIGHT] = 0;
			challenged->client->ps.powerups[PW_FORCE_ENLIGHTENED_DARK] = 0;
			challenged->client->ps.powerups[PW_FORCE_BOON] = 0;

			G_AddEvent(ent, EV_PRIVATE_DUEL, 1);
			G_AddEvent(challenged, EV_PRIVATE_DUEL, 1);

			ent->client->ps.stats[STAT_HEALTH] = ent->health = ent->client->ps.stats[STAT_MAX_HEALTH];
			ent->client->ps.stats[STAT_ARMOR] = 100;
			challenged->client->ps.stats[STAT_HEALTH] = challenged->health = challenged->client->ps.stats[
				STAT_MAX_HEALTH];
			challenged->client->ps.stats[STAT_ARMOR] = 100;

			//Holster their sabers now, until the duel starts (then they'll get auto-turned on to look cool)
			G_SetAnim(ent, &ent->client->pers.cmd, SETANIM_BOTH, BOTH_BOW, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD,
				0);
			G_SetAnim(challenged, &ent->client->pers.cmd, SETANIM_BOTH, BOTH_BOW,
				SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);

			if (!ent->client->ps.saberHolstered)
			{
				if (ent->client->saber[0].soundOff)
				{
					G_Sound(ent, CHAN_AUTO, ent->client->saber[0].soundOff);
				}
				if (ent->client->saber[1].soundOff &&
					ent->client->saber[1].model[0])
				{
					G_Sound(ent, CHAN_AUTO, ent->client->saber[1].soundOff);
				}
				ent->client->ps.ManualBlockingFlags &= ~(1 << MBF_HOLDINGBLOCK);
				ent->client->ps.ManualBlockingFlags &= ~(1 << MBF_HOLDINGBLOCKANDATTACK);
				ent->client->ps.weaponTime = 400;
				ent->client->ps.saberHolstered = 2;
			}
			if (!challenged->client->ps.saberHolstered)
			{
				if (challenged->client->saber[0].soundOff)
				{
					G_Sound(challenged, CHAN_AUTO, challenged->client->saber[0].soundOff);
				}
				if (challenged->client->saber[1].soundOff &&
					challenged->client->saber[1].model[0])
				{
					G_Sound(challenged, CHAN_AUTO, challenged->client->saber[1].soundOff);
				}
				challenged->client->ps.weaponTime = 400;
				challenged->client->ps.saberHolstered = 2;
			}

			//fully heal duelers at the start of duels
			if (ent->health > 0 && ent->client->ps.stats[STAT_HEALTH] > 0)
			{
				if (ent->health != ent->client->ps.stats[STAT_MAX_HEALTH])
				{
					ent->client->ps.stats[STAT_HEALTH] = ent->health = ent->client->ps.stats[STAT_MAX_HEALTH];
				}
				if (ent->client->ps.stats[STAT_ARMOR] != ent->client->ps.stats[STAT_MAX_HEALTH])
				{
					ent->client->ps.stats[STAT_ARMOR] = ent->client->ps.stats[STAT_MAX_HEALTH];
				}
			}

			if (challenged->health > 0 && challenged->client->ps.stats[STAT_HEALTH] > 0)
			{
				if (challenged->health != challenged->client->ps.stats[STAT_MAX_HEALTH])
				{
					challenged->client->ps.stats[STAT_HEALTH] = challenged->health = challenged->client->ps.stats[
						STAT_MAX_HEALTH];
				}
				if (challenged->client->ps.stats[STAT_ARMOR] != challenged->client->ps.stats[STAT_MAX_HEALTH])
				{
					challenged->client->ps.stats[STAT_ARMOR] = challenged->client->ps.stats[STAT_MAX_HEALTH];
				}
			}
		}
		else
		{
			//Print the message that a player has been challenged in private, only announce the actual duel initiation in private
			trap->SendServerCommand(challenged - g_entities,
				va("cp \"%s %s\n\"", ent->client->pers.netname,
					G_GetStringEdString("MP_SVGAME", "PLDUELCHALLENGE")));
			trap->SendServerCommand(ent - g_entities,
				va("cp \"%s %s\n\"", G_GetStringEdString("MP_SVGAME", "PLDUELCHALLENGED"),
					challenged->client->pers.netname));
		}

		challenged->client->ps.fd.privateDuelTime = 0;
		//reset the timer in case this player just got out of a duel. He should still be able to accept the challenge.

		ent->client->ps.forceHandExtend = HANDEXTEND_DUELCHALLENGE;
		ent->client->ps.forceHandExtendTime = level.time + 1000;

		ent->client->ps.duelIndex = challenged->s.number;
		ent->client->ps.duelTime = level.time + 5000;
	}
}

#ifndef FINAL_BUILD
extern stringID_table_t animTable[MAX_ANIMATIONS + 1];

static void Cmd_DebugSetSaberMove_f(gentity_t* self)
{
	int argNum = trap->Argc();
	char arg[MAX_STRING_CHARS];

	if (argNum < 2)
	{
		return;
	}

	trap->Argv(1, arg, sizeof(arg));

	if (!arg[0])
	{
		return;
	}

	self->client->ps.saberMove = atoi(arg);
	self->client->ps.saberBlocked = BLOCKED_BOUNCE_MOVE;

	if (self->client->ps.saberMove >= LS_MOVE_MAX)
	{
		self->client->ps.saberMove = LS_MOVE_MAX - 1;
	}

	Com_Printf("Anim for move: %s\n", animTable[saberMoveData[self->client->ps.saberMove].animToUse].name);
}

static void Cmd_DebugSetSaberBlock_f(gentity_t* self)
{//This is a simple debugging function for debugging the saberblocked code.
	int argNum = trap_Argc();
	char arg[MAX_STRING_CHARS];

	if (argNum < 2)
	{
		return;
	}

	trap_Argv(1, arg, sizeof(arg));

	if (!arg[0])
	{
		return;
	}
	self->client->ps.saberBlocked = atoi(arg);

	if (self->client->ps.saberBlocked > BLOCKED_TOP_PROJ)
	{
		self->client->ps.saberBlocked = BLOCKED_TOP_PROJ;
	}
}

static void Cmd_DebugSetBodyAnim_f(gentity_t* self)
{
	int argNum = trap->Argc();
	char arg[MAX_STRING_CHARS];
	int i = 0;

	if (argNum < 2)
	{
		return;
	}

	trap->Argv(1, arg, sizeof(arg));

	if (!arg[0])
	{
		return;
	}

	while (i < MAX_ANIMATIONS)
	{
		if (!Q_stricmp(arg, animTable[i].name))
		{
			break;
		}
		i++;
	}

	if (i == MAX_ANIMATIONS)
	{
		Com_Printf("Animation '%s' does not exist\n", arg);
		return;
	}

	G_SetAnim(self, NULL, SETANIM_BOTH, i, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);

	Com_Printf("Set body anim to %s\n", arg);
}
#endif

static void StandardSetBodyAnim(gentity_t* self, const int anim, const int flags)
{
	G_SetAnim(self, NULL, SETANIM_BOTH, anim, flags, 0);
}

void DismembermentTest(gentity_t* self);

void bot_set_forced_movement(int bot, int forward, int right, int up);

#ifndef FINAL_BUILD
extern void DismembermentByNum(gentity_t* self, int num);
extern void G_SetVehDamageFlags(gentity_t* veh, int shipSurf, int damageLevel);
#endif

qboolean TryGrapple(gentity_t* ent)
{
	if (ent->client->ps.weaponTime > 0)
	{
		//weapon busy
		return qfalse;
	}
	if (ent->client->ps.forceHandExtend != HANDEXTEND_NONE)
	{
		//force power or knockdown or something
		return qfalse;
	}
	if (ent->client->grappleState)
	{
		//already grappling? but weapontime should be > 0 then..
		return qfalse;
	}

	if (ent->client->ps.weapon != WP_SABER && ent->client->ps.weapon != WP_MELEE)
	{
		return qfalse;
	}

	if (ent->client->ps.weapon == WP_SABER && !ent->client->ps.saberHolstered)
	{
		Cmd_ToggleSaber_f(ent);
		if (!ent->client->ps.saberHolstered)
		{
			//must have saber holstered
			return qfalse;
		}
	}

	G_SetAnim(ent, &ent->client->pers.cmd, SETANIM_BOTH, BOTH_KYLE_GRAB, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	if (ent->client->ps.torsoAnim == BOTH_KYLE_GRAB)
	{
		//providing the anim set succeeded..
		ent->client->ps.torsoTimer += 500; //make the hand stick out a little longer than it normally would
		if (ent->client->ps.legsAnim == ent->client->ps.torsoAnim)
		{
			ent->client->ps.legsTimer = ent->client->ps.torsoTimer;
		}
		ent->client->ps.weaponTime = ent->client->ps.torsoTimer;
		ent->client->dangerTime = level.time;
		return qtrue;
	}

	return qfalse;
}

static void Cmd_TargetUse_f(gentity_t* ent)
{
	if (trap->Argc() > 1)
	{
		char s_arg[MAX_STRING_CHARS] = { 0 };

		trap->Argv(1, s_arg, sizeof s_arg);
		gentity_t* targ = G_Find(NULL, FOFS(targetname), s_arg);

		while (targ)
		{
			if (targ->use)
				targ->use(targ, ent, ent);
			targ = G_Find(targ, FOFS(targetname), s_arg);
		}
	}
}

static void Cmd_TheDestroyer_f(gentity_t* ent)
{
	if (!ent->client->ps.saberHolstered || ent->client->ps.weapon != WP_SABER)
		return;

	Cmd_ToggleSaber_f(ent);
}

static void Cmd_BotMoveForward_f(gentity_t* ent)
{
	const int arg = 4000;
	char sarg[MAX_STRING_CHARS] = { 0 };

	assert(trap->Argc() > 1);
	trap->Argv(1, sarg, sizeof sarg);

	assert(sarg[0]);
	const int b_cl = atoi(sarg);
	bot_set_forced_movement(b_cl, arg, -1, -1);
}

static void Cmd_BotMoveBack_f(gentity_t* ent)
{
	const int arg = -4000;
	char sarg[MAX_STRING_CHARS] = { 0 };

	assert(trap->Argc() > 1);
	trap->Argv(1, sarg, sizeof sarg);

	assert(sarg[0]);
	const int b_cl = atoi(sarg);
	bot_set_forced_movement(b_cl, arg, -1, -1);
}

static void Cmd_BotMoveRight_f(gentity_t* ent)
{
	const int arg = 4000;
	char sarg[MAX_STRING_CHARS] = { 0 };

	assert(trap->Argc() > 1);
	trap->Argv(1, sarg, sizeof sarg);

	assert(sarg[0]);
	const int b_cl = atoi(sarg);
	bot_set_forced_movement(b_cl, -1, arg, -1);
}

static void Cmd_BotMoveLeft_f(gentity_t* ent)
{
	const int arg = -4000;
	char sarg[MAX_STRING_CHARS] = { 0 };

	assert(trap->Argc() > 1);
	trap->Argv(1, sarg, sizeof sarg);

	assert(sarg[0]);
	const int b_cl = atoi(sarg);
	bot_set_forced_movement(b_cl, -1, arg, -1);
}

static void Cmd_BotMoveUp_f(gentity_t* ent)
{
	const int arg = 4000;
	char sarg[MAX_STRING_CHARS] = { 0 };

	assert(trap->Argc() > 1);
	trap->Argv(1, sarg, sizeof sarg);

	assert(sarg[0]);
	const int b_cl = atoi(sarg);
	bot_set_forced_movement(b_cl, -1, -1, arg);
}

static void Cmd_AddBot_f(const gentity_t* ent)
{
	//because addbot isn't a recognized command unless you're the server, but it is in the menus regardless
	trap->SendServerCommand(ent - g_entities,
		va("print \"%s.\n\"", G_GetStringEdString("MP_SVGAME", "ONLY_ADD_BOTS_AS_SERVER")));
}

/*
=================
ClientCommand
=================
*/

#define CMD_NOINTERMISSION		(1<<0)
#define CMD_CHEAT				(1<<1)
#define CMD_ALIVE				(1<<2)
#define CMD_CHEATOVERRIDE		(1<<3)

typedef struct command_s
{
	const char* name;
	void (*func)(gentity_t* ent);
	int flags;
} command_t;

static int cmdcmp(const void* a, const void* b)
{
	return Q_stricmp(a, ((command_t*)b)->name);
}

/*
Missions, the light amplification goggles (2026-12-13): SP's key "la_zoom". In SP whoever plays Jedi Outcast has the
goggles (code/game/g_client.cpp: com_outcast gives INV_LIGHTAMP_GOGGLES); here every player of a mission on a Jedi
Outcast map (level.laGogglesMap). In the inventory they are MP's binoculars slot there (2026-12-23, item 750: given on every
spawn, g_ICARUScb.c G_MissionGiveGoggles; used, g_items.c ItemUse_Binoculars) - the item bits that reach the clients are
16, all in use. The picture is the player's game's (cg_draw.c CG_DrawLAGoggles).
*/
void G_MissionToggleGoggles(const gentity_t* ent)
{
	if (!level.laGogglesMap || !ent->client
		|| ent->client->sess.sessionTeam == TEAM_SPECTATOR || ent->health <= 0)
	{
		return;
	}
	trap->SendServerCommand(ent - g_entities, "lagoggles");
}

static void Cmd_LAGoggles_f(gentity_t* ent)
{
	G_MissionToggleGoggles(ent);
}

command_t commands[] = {
	{ "addbot", Cmd_AddBot_f, 0 },
	{ "callteamvote", Cmd_CallTeamVote_f, CMD_NOINTERMISSION },
	{ "callvote", Cmd_CallVote_f, CMD_NOINTERMISSION },
	{ "allychat", Cmd_AllyChat_f, CMD_NOINTERMISSION },
	{ "debugBMove_Back", Cmd_BotMoveBack_f, CMD_CHEAT | CMD_ALIVE },
	{ "debugBMove_Forward", Cmd_BotMoveForward_f, CMD_CHEAT | CMD_ALIVE },
	{ "debugBMove_Left", Cmd_BotMoveLeft_f, CMD_CHEAT | CMD_ALIVE },
	{ "debugBMove_Right", Cmd_BotMoveRight_f, CMD_CHEAT | CMD_ALIVE },
	{ "debugBMove_Up", Cmd_BotMoveUp_f, CMD_CHEAT | CMD_ALIVE },
	{ "duelteam", Cmd_DuelTeam_f, CMD_NOINTERMISSION },
	{ "follow", Cmd_Follow_f, CMD_NOINTERMISSION },
	{ "follownext", Cmd_FollowNext_f, CMD_NOINTERMISSION },
	{ "followprev", Cmd_FollowPrev_f, CMD_NOINTERMISSION },
	{ "forcechanged", Cmd_ForceChanged_f, 0 },
	{ "gc", Cmd_GameCommand_f, CMD_NOINTERMISSION },
	{ "give", Cmd_Give_f, CMD_CHEAT | CMD_ALIVE | CMD_NOINTERMISSION },
	{ "weaponvariant", Cmd_WeaponVariant_f, CMD_CHEAT | CMD_ALIVE | CMD_NOINTERMISSION },
	{ "grenade", Cmd_Grenade_f, CMD_ALIVE | CMD_NOINTERMISSION },
	{ "shield", Cmd_PersonalShield_f, CMD_ALIVE | CMD_NOINTERMISSION }, // personal shields (2026-11-16, g_weapon.c)
	{ "giveother", Cmd_GiveOther_f, CMD_CHEAT | CMD_NOINTERMISSION },
	{ "god", Cmd_God_f, CMD_CHEAT | CMD_ALIVE | CMD_NOINTERMISSION },
	{ "kill", Cmd_Kill_f, CMD_ALIVE | CMD_NOINTERMISSION },
	{ "la_zoom", Cmd_LAGoggles_f, CMD_ALIVE | CMD_NOINTERMISSION }, // (SP's key for the light amp goggles)
	{ "killother", Cmd_KillOther_f, CMD_CHEAT | CMD_NOINTERMISSION },
	{ "levelshot", Cmd_LevelShot_f, CMD_NOINTERMISSION },
	{ "maplist", Cmd_MapList_f, CMD_NOINTERMISSION },
	{ "noclip", Cmd_Noclip_f, CMD_CHEAT | CMD_ALIVE | CMD_NOINTERMISSION },
	{ "notarget", Cmd_Notarget_f, CMD_CHEAT | CMD_ALIVE | CMD_NOINTERMISSION },
	{ "npc", Cmd_NPC_f, CMD_CHEAT | CMD_ALIVE },
	{ "ragrest", Cmd_RagRest_f, CMD_NOINTERMISSION },
	{ "say", Cmd_Say_f, 0 },
	{ "say_team", Cmd_SayTeam_f, 0 },
	{ "score", Cmd_Score_f, 0 },
	{ "setviewpos", Cmd_SetViewpos_f, CMD_CHEAT | CMD_NOINTERMISSION },
	{ "siegeclass", Cmd_SiegeClass_f, CMD_NOINTERMISSION },
	{ "team", Cmd_Team_f, CMD_NOINTERMISSION },
	{ "teamvote", Cmd_TeamVote_f, CMD_NOINTERMISSION },
	{ "tell", Cmd_Tell_f, 0 },
	{ "thedestroyer", Cmd_TheDestroyer_f, CMD_CHEAT | CMD_ALIVE | CMD_NOINTERMISSION },
	{ "t_use", Cmd_TargetUse_f, CMD_CHEAT | CMD_ALIVE },
	{ "undying", Cmd_Undying_f, CMD_CHEAT | CMD_ALIVE | CMD_NOINTERMISSION },
	{ "voice_cmd", Cmd_VoiceCommand_f, CMD_NOINTERMISSION },
	{ "vote", Cmd_Vote_f, CMD_NOINTERMISSION },
	{ "where", Cmd_Where_f, CMD_NOINTERMISSION },
	{ "sje", Cmd_NPC_f, CMD_CHEATOVERRIDE | CMD_ALIVE },
	// secrect commands
	{ "Adminlogin", Cmd_AdminLogin, 0 },
	{ "Adminlogout", Cmd_AdminLogout, 0 },
	{ "Adminnpc", Cmd_AdminNPC_f, CMD_CHEATOVERRIDE | CMD_ALIVE },
	{ "Adminchangemap", Cmd_ChangeMap, CMD_NOINTERMISSION },
	{ "Adminpunish", Cmd_Punish, CMD_NOINTERMISSION },
	{ "Adminkick", Cmd_Kick, CMD_NOINTERMISSION },
	{ "Adminmenu", CG_AdminMenu, CMD_NOINTERMISSION },
	// more admin commands (2026-11-18)
	{ "Adminban", Cmd_AdminBan_f, 0 },
	{ "Adminunban", Cmd_AdminUnban_f, 0 },
	{ "Adminbanlist", Cmd_AdminBanList_f, 0 },
	{ "Adminmute", Cmd_AdminMute_f, 0 },
	{ "Adminunmute", Cmd_AdminUnmute_f, 0 },
	{ "Adminsay", Cmd_AdminSay_f, 0 },
	{ "Admintell", Cmd_AdminTell_f, 0 },
	{ "Adminstatus", Cmd_AdminStatus_f, 0 },
	{ "Adminnoclip", Cmd_AdminNoclip_f, CMD_ALIVE | CMD_NOINTERMISSION },
	{ "Admingoto", Cmd_AdminGoto_f, CMD_ALIVE | CMD_NOINTERMISSION },
	{ "Adminbring", Cmd_AdminBring_f, CMD_NOINTERMISSION },
	{ "Admingrant", Cmd_AdminGrant_f, 0 }, // (2026-12-12)
	{ "Adminrevoke", Cmd_AdminRevoke_f, 0 },
	{ "noforce", Cmd_Noforce_f, CMD_ALIVE | CMD_NOINTERMISSION },
};

static const size_t num_commands = ARRAY_LEN(commands);

static qboolean Holocron_AdminCheck(gentity_t* ent)
{
	if ((ent->r.svFlags & SVF_ADMIN) == 0)
	{
		trap->SendServerCommand(ent->s.number,
			"print \"You must be an admin to use holocron commands.\n\"");
		return qfalse;
	}

	return qtrue;
}

extern qboolean inGameCinematic;
extern void Create_Autosave(vec3_t origin, int size, qboolean teleportPlayers);
extern void Save_Autosaves(void);
extern void Delete_Autosaves(const gentity_t* ent);
extern void G_SetsaberdownorAnim(gentity_t* ent);
extern qboolean G_FighterRoute_ClientCommand(gentity_t* ent, const char* cmd);

typedef enum
{
	ALLY_ORDER_FOLLOW,
	ALLY_ORDER_HOLD,
	ALLY_ORDER_ATTACK
} allyOrder_t;

#define ALLY_ORDER_RANGE 1024.0f
#define ALLY_ORDER_CINEMATIC 32
static int allyOrderTime[MAX_CLIENTS];
#endif

static qboolean Ally_TakesOrders(const gentity_t* player, const gentity_t* ally)
{
#ifdef SP_GAME
	if (!ally->inuse || ally == player || !ally->NPC || !ally->client || ally->health <= 0
		|| ally->client->playerTeam != player->client->playerTeam
		|| ally->client->NPC_class == CLASS_VEHICLE || ally->client->NPC_class == CLASS_PLAYER
		|| ally->spawnflags & SFB_CINEMATIC || ally->client->leader != player)
	{
#else
	if (!ally->inuse || ally == player || !ally->NPC || !ally->client || ally->health <= 0
		|| ally->client->playerTeam != player->client->playerTeam
		|| ally->client->NPC_class == CLASS_VEHICLE || ally->client->NPC_class == CLASS_PLAYER
		|| (ally->spawnflags & ALLY_ORDER_CINEMATIC) || ally->client->leader != player)
	{
#endif
		return qfalse;
	}
	switch (ally->NPC->behaviorState)
	{
	case BS_FOLLOW_LEADER:
	case BS_STAND_GUARD:
	case BS_STAND_AND_SHOOT: // a holding ally that saw an enemy (NPC_BSStandGuard switches to it)
	case BS_HUNT_AND_KILL:
		break;
	default:
		return qfalse; // scripted / mission behaviour
	}
	return DistanceSquared(ally->SHR_currentOrigin, player->SHR_currentOrigin) <= ALLY_ORDER_RANGE * ALLY_ORDER_RANGE
		? qtrue : qfalse;
}

// The living enemy NPC or player under the crosshair, or nullptr
static gentity_t* Ally_CrosshairEnemy(const gentity_t* player)
{
	trace_t tr;
#ifdef SP_GAME
	vec3_t eyes = {}, forward = {}, end = {};
	VectorCopy(player->client->renderInfo.eyePoint, eyes);
	if (VectorCompare(eyes, vec3_origin))
	{
		VectorCopy(player->currentOrigin, eyes);
		eyes[2] += player->client->ps.viewheight;
	}
#else
	vec3_t eyes, forward, end;
	VectorCopy(player->client->ps.origin, eyes);
	eyes[2] += player->client->ps.viewheight;
#endif
	AngleVectors(player->client->ps.viewangles, forward, NULL, NULL);
	VectorMA(eyes, 8192, forward, end);
	SHR_Trace(&tr, eyes, vec3_origin, vec3_origin, end, player->s.number, MASK_SHOT);
	if (tr.fraction >= 1.0f || tr.entityNum < 0 || tr.entityNum >= ENTITYNUM_WORLD)
	{
		return NULL;
	}
	gentity_t* hit = &g_entities[tr.entityNum];
#ifdef SP_GAME
	if (!hit->client || hit->health <= 0 || hit->client->playerTeam == player->client->playerTeam
		|| hit->client->playerTeam == TEAM_NEUTRAL)
	{
#else
	if (!hit->client || hit->health <= 0 || hit->client->playerTeam == player->client->playerTeam
		|| hit->client->playerTeam == NPCTEAM_NEUTRAL)
	{
#endif
		return NULL;
	}
	return hit;
}

static void Ally_PlayTorsoAnim(gentity_t* ent, const int anim)
{
	if (anim < 0 || !ent->client || ent->client->ps.groundEntityNum == ENTITYNUM_NONE
		|| ent->client->ps.weaponTime > 0 || ent->client->ps.SHR_torsoAnimTimer > 0)
	{
		return;
	}
#ifdef SP_GAME
	NPC_SetAnim(ent, SETANIM_TORSO, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
#else
	G_SetAnim(ent, NULL, SETANIM_TORSO, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
#endif
}

// SJE: the player's order gesture (attack: TORSO_HANDSIGNAL3 as in CommandNPCtoAttack) and the ally's answer
static int Ally_OrderAnim(const gentity_t* player, const allyOrder_t order)
{
#ifndef SP_GAME
	if (order == ALLY_ORDER_ATTACK && BG_HasAnimation(player->localAnimIndex, BOTH_ATTACK_COMMAND))
	{
		return BOTH_ATTACK_COMMAND;
	}
#endif
	const int anim = order == ALLY_ORDER_ATTACK ? TORSO_HANDSIGNAL3 : order == ALLY_ORDER_HOLD ? TORSO_HANDSIGNAL2 : TORSO_HANDSIGNAL1;
#ifdef SP_GAME
	return PM_HasAnimation(player, anim) ? anim : -1;
#else
	return BG_HasAnimation(player->localAnimIndex, anim) ? anim : -1;
#endif
}

static int Ally_AckAnim(const gentity_t* ally)
{
#ifdef SP_GAME
	return PM_HasAnimation(ally, TORSO_HANDSIGNAL1) ? TORSO_HANDSIGNAL1 : -1;
#else
	if (BG_HasAnimation(ally->localAnimIndex, BOTH_ORDER_RECIVED))
	{
		return BOTH_ORDER_RECIVED;
	}
	return BG_HasAnimation(ally->localAnimIndex, TORSO_HANDSIGNAL1) ? TORSO_HANDSIGNAL1 : -1;
#endif
}

static void Cmd_AllyOrder_f(gentity_t* player, const allyOrder_t order)
{
#ifdef SP_GAME
	static int next_order_time = 0;
	if (!player->client || player->health <= 0 || in_camera || player->s.number != 0)
	{
		return;
	}
	if (level.time < next_order_time && next_order_time - level.time < 1000)
	{
		return; // one order every half second (the second test survives a level.time reset on a new map)
	}
	next_order_time = level.time + 500;
#else
	const int playerNum = player->s.number;
	if (!player->client || player->health <= 0 || player->client->sess.sessionTeam == TEAM_SPECTATOR
		|| playerNum < 0 || playerNum >= MAX_CLIENTS)
	{
		return;
	}
	if (level.time < allyOrderTime[playerNum] && allyOrderTime[playerNum] - level.time < 1000)
	{
		return;
	}
	allyOrderTime[playerNum] = level.time + 500;
#endif

	gentity_t* target = order == ALLY_ORDER_ATTACK ? Ally_CrosshairEnemy(player) : NULL;
	int count = 0;
#ifdef SP_GAME
	const int num = globals.num_entities < MAX_GENTITIES ? globals.num_entities : MAX_GENTITIES;
	for (int i = 1; i < num; i++)
	{
		gentity_t* ally = &g_entities[i];
		if (Ally_TakesOrders(player, ally) == qfalse)
		{
			continue;
		}
		if (g_squadDebug && g_squadDebug->integer)
		{
			gi.Printf("ALLYORDER %d order=%d ent=%d dist=%d oldstate=%d player=%s ally=%s\n", level.time, static_cast<int>(order), i,
				static_cast<int>(Distance(ally->currentOrigin, player->currentOrigin)), static_cast<int>(ally->NPC->behaviorState), vtos(player->currentOrigin), vtos(ally->currentOrigin));
		}
		bState_t new_state = BS_DEFAULT;
		switch (order)
		{
		case ALLY_ORDER_HOLD:
			new_state = BS_STAND_GUARD;
			break;
		case ALLY_ORDER_ATTACK:
			new_state = BS_HUNT_AND_KILL;
			break;
		default:
			new_state = BS_FOLLOW_LEADER;
			break;
		}
		// what the Use toggle (NPC_Use) restores: following the player
		ally->NPC_backupinfo.behaviorState = BS_FOLLOW_LEADER;
		ally->NPC_backupinfo.tempBehavior = BS_FOLLOW_LEADER;
		ally->NPC_backupinfo.leader = player;
		ally->NPC_backupinfo.enemy = ally->enemy;
#else
	for (int i = MAX_CLIENTS; i < level.num_entities; i++)
	{
		gentity_t* ally = &g_entities[i];
		if (!Ally_TakesOrders(player, ally))
		{
			continue;
		}
		const bState_t new_state = order == ALLY_ORDER_HOLD ? BS_STAND_GUARD
			: order == ALLY_ORDER_ATTACK ? BS_HUNT_AND_KILL : BS_FOLLOW_LEADER;
#endif

		ally->NPC->behaviorState = new_state;
		ally->NPC->tempBehavior = new_state;
		ally->client->leader = player;
		if (order == ALLY_ORDER_HOLD)
		{
			ally->NPC->goalEntity = NULL; // stop where they are
		}
		else if (order == ALLY_ORDER_ATTACK && target)
		{
			G_SetEnemy(ally, target);
		}
		Ally_PlayTorsoAnim(ally, Ally_AckAnim(ally));
		count++;
	}

	Ally_PlayTorsoAnim(player, Ally_OrderAnim(player, order));
	if (order == ALLY_ORDER_ATTACK)
	{
		G_AddEvent(player, Q_irand(EV_CHASE1, EV_CHASE3), 0);
	}
	const char* what = order == ALLY_ORDER_HOLD ? "hold position" : order == ALLY_ORDER_ATTACK ? "attack" : "follow me";
#ifdef SP_GAME
	if (count > 0)
	{
		gi.SendServerCommand(0, va("cp \"Allies (%d): %s\"", count, what));
	}
	else
	{
		gi.SendServerCommand(0, "cp \"No allies nearby to command\"");
	}
}

extern qboolean G_FighterRoute_ClientCommand(const gentity_t* ent, const char* cmd);

void ClientCommand(const int clientNum)
{
	gentity_t* ent = g_entities + clientNum;
	if (!ent->client)
	{
		return; // not fully in game yet
	}

	const char* cmd = gi.argv(0);

	if (G_Pazaak_ClientCommand(ent, cmd))
	{
		return; // pazaak, pazaak_result
	}

	if (G_FighterRoute_ClientCommand(ent, cmd))
	{
		return; // ship_wp_add, ship_wp_save... (AI_Fighter.cpp)
	}

	if (Q_stricmp(cmd, "spawn") == 0)
	{
		Cmd_Spawn(ent);
		return;
	}

	if (Q_stricmp(cmd, "give") == 0)
		Cmd_Give_f(ent);
	else if (Q_stricmp(cmd, "weaponvariant") == 0)
		Cmd_WeaponVariant_f(ent);
	else if (Q_stricmp(cmd, "grenade") == 0)
		Cmd_Grenade_f(ent);
	else if (Q_stricmp(cmd, "shield") == 0)
		Cmd_PersonalShield_f(ent); // personal shields (2026-11-16, g_weapon.cpp)
	else if (Q_stricmp(cmd, "god") == 0)
		Cmd_God_f(ent);
	else if (Q_stricmp(cmd, "undying") == 0)
		Cmd_Undying_f(ent);
	else if (Q_stricmp(cmd, "notarget") == 0)
		Cmd_Notarget_f(ent);
	else if (Q_stricmp(cmd, "noforce") == 0)
		Cmd_Noforce_f(ent);
	else if (Q_stricmp(cmd, "noclip") == 0)
	{
		Cmd_Noclip_f(ent);
	}
	else if (Q_stricmp(cmd, "kill") == 0)
	{
		if (!CheatsOk(ent))
		{
			return;
		}
		Cmd_Kill_f(ent);
	}
	else if (Q_stricmp(cmd, "levelshot") == 0)
		Cmd_LevelShot_f(ent);
	else if (Q_stricmp(cmd, "where") == 0)
		Cmd_Where_f(ent);
	else if (Q_stricmp(cmd, "setviewpos") == 0)
		Cmd_SetViewpos_f(ent);
	else if (Q_stricmp(cmd, "setobjective") == 0)
		Cmd_SetObjective_f(ent);
	else if (Q_stricmp(cmd, "viewobjective") == 0)
		Cmd_ViewObjective_f(ent);
	else if (Q_stricmp(cmd, "force_throw") == 0)
	{
		ent = G_GetSelfForPlayerCmd();
		ForceThrow(ent, qfalse);
	}
	else if (Q_stricmp(cmd, "force_pull") == 0)
	{
		ent = G_GetSelfForPlayerCmd();
		ForceThrow(ent, qtrue);
	}
	else if (Q_stricmp(cmd, "force_speed") == 0)
	{
		ent = G_GetSelfForPlayerCmd();
		ForceSpeed(ent);
	}
	else if (Q_stricmp(cmd, "force_heal") == 0)
	{
		ent = G_GetSelfForPlayerCmd();
		ForceHeal(ent);
	}
	else if (Q_stricmp(cmd, "force_grip") == 0)
	{
		ent = G_GetSelfForPlayerCmd();
		if (ent->client->ps.forcePower < 90)
		{
			ForceGripBasic(ent);
		}
		else
		{
			ForceGripAdvanced(ent);
		}
	}
	else if (Q_stricmp(cmd, "force_distract") == 0)
	{
		ent = G_GetSelfForPlayerCmd();
		ForceTelepathy(ent);
	}
	else if (Q_stricmp(cmd, "force_rage") == 0)
	{
		ent = G_GetSelfForPlayerCmd();
		ForceRage(ent);
	}
	else if (Q_stricmp(cmd, "force_protect") == 0)
	{
		ent = G_GetSelfForPlayerCmd();
		ForceProtect(ent);
	}
	else if (Q_stricmp(cmd, "force_absorb") == 0)
	{
		ent = G_GetSelfForPlayerCmd();
		ForceAbsorb(ent);
	}
	else if (Q_stricmp(cmd, "force_sight") == 0)
	{
		ent = G_GetSelfForPlayerCmd();
		ForceSeeing(ent);
	}
	else if (Q_stricmp(cmd, "ForceStasis") == 0)
	{
		ent = G_GetSelfForPlayerCmd();
		ForceStasis(ent);
	}
	else if (Q_stricmp(cmd, "force_darkstasis") == 0)
	{
		ent = G_GetSelfForPlayerCmd();
		ForceDarkStasis(ent);
	}
	else if (Q_stricmp(cmd, "force_projection") == 0)
	{
		ent = G_GetSelfForPlayerCmd();
		ForceProjection(ent);
	}
	else if (Q_stricmp(cmd, "force_deadlysight") == 0)
	{
		ent = G_GetSelfForPlayerCmd();
		ForceDeadlySight(ent);
	}
	else if (Q_stricmp(cmd, "force_destruction") == 0)
	{
		ent = G_GetSelfForPlayerCmd();
		ForceDestruction(ent);
	}
	else if (Q_stricmp(cmd, "force_grasp") == 0)
	{
		ent = G_GetSelfForPlayerCmd();
		ForceGrasp(ent);
	}
	else if (Q_stricmp(cmd, "force_insanity") == 0)
	{
		ent = G_GetSelfForPlayerCmd();
		ForceInsanity(ent);
	}
	else if (Q_stricmp(cmd, "force_blinding") == 0)
	{
		ent = G_GetSelfForPlayerCmd();
		ForceBlinding(ent);
	}
	else if (Q_stricmp(cmd, "force_blast") == 0)
	{
		ent = G_GetSelfForPlayerCmd();
		ForceBlast(ent);
	}
	else if (Q_stricmp(cmd, "force_repulse") == 0)
	{
		ent = G_GetSelfForPlayerCmd();
		ForceRepulse(ent);
		ent->client->ps.powerups[PW_INVINCIBLE] = level.time + ent->client->ps.torsoAnimTimer + 2000;
	}
	else if (Q_stricmp(cmd, "force_strike") == 0)
	{
		ent = G_GetSelfForPlayerCmd();
		ForceLightningStrike(ent);
	}
	else if (Q_stricmp(cmd, "force_fear") == 0)
	{
		ent = G_GetSelfForPlayerCmd();
		ForceFear(ent);
	}
	else if (Q_stricmp(cmd, "addsaberstyle") == 0)
	{
		ent = G_GetSelfForPlayerCmd();
		if (!ent || !ent->client)
		{
			//wtf?
			return;
		}
		if (gi.argc() < 2)
		{
			gi.SendServerCommand(ent - g_entities, va("print \"usage: addsaberstyle <saber style>\n\""));
			gi.SendServerCommand(ent - g_entities,
				va(
					"print \"Valid styles: SS_FAST, SS_MEDIUM, SS_STRONG, SS_DESANN, SS_TAVION, SS_BLASTER, SS_DUAL and SS_STAFF\n\""));
			return;
		}

		const int addStyle = GetIDForString(SaberStyleTable, gi.argv(1));
		if (addStyle > SS_NONE && (addStyle < SS_STAFF || addStyle == SS_BLASTER)) // SS_BLASTER (2026-10-14)
		{
			ent->client->ps.saberStylesKnown |= 1 << addStyle;
		}
	}
	else if (Q_stricmp(cmd, "setsaberstyle") == 0)
	{
		ent = G_GetSelfForPlayerCmd();
		if (!ent || !ent->client)
		{
			//wtf?
			return;
		}
		if (gi.argc() < 2)
		{
			gi.SendServerCommand(ent - g_entities, va("print \"usage: setsaberstyle <saber style>\n\""));
			gi.SendServerCommand(ent - g_entities,
				va(
					"print \"Valid styles: SS_FAST, SS_MEDIUM, SS_STRONG, SS_DESANN, SS_TAVION, SS_BLASTER, SS_DUAL and SS_STAFF\n\""));
			return;
		}

		const int setStyle = GetIDForString(SaberStyleTable, gi.argv(1));
		if (setStyle > SS_NONE && (setStyle < SS_STAFF || setStyle == SS_BLASTER)) // SS_BLASTER (2026-10-14)
		{
			ent->client->ps.saberStylesKnown = 1 << setStyle;
			cg.saberAnimLevelPending = ent->client->ps.saberAnimLevel = setStyle;
		}
	}
	else if (Q_stricmp(cmd, "saberdown") == 0)
	{
		ent = G_GetSelfForPlayerCmd();
		G_SetsaberdownorAnim(ent);
	}
	else if (Q_stricmp(cmd, "taunt") == 0)
	{
		ent = G_GetSelfForPlayerCmd();
		G_SetTauntAnim(ent, TAUNT_TAUNT);
	}
	else if (Q_stricmp(cmd, "bow") == 0)
	{
		ent = G_GetSelfForPlayerCmd();
		G_SetTauntAnim(ent, TAUNT_BOW);
	}
	else if (Q_stricmp(cmd, "meditate") == 0)
	{
		ent = G_GetSelfForPlayerCmd();
		G_SetTauntAnim(ent, TAUNT_MEDITATE);
	}
	else if (Q_stricmp(cmd, "flourish") == 0)
	{
		ent = G_GetSelfForPlayerCmd();
		G_SetTauntAnim(ent, TAUNT_FLOURISH);
	}
	else if (Q_stricmp(cmd, "gloat") == 0)
	{
		ent = G_GetSelfForPlayerCmd();
		G_SetTauntAnim(ent, TAUNT_GLOAT);
	}
	else if (Q_stricmp(cmd, "surrender") == 0)
	{
		ent = G_GetSelfForPlayerCmd();
		G_SetTauntAnim(ent, TAUNT_SURRENDER);
	}
	else if (Q_stricmp(cmd, "reload") == 0)
	{
		ent = G_GetSelfForPlayerCmd();
		G_SetTauntAnim(ent, TAUNT_RELOAD);
	}
	else if (Q_stricmp(cmd, "NPCdrive") == 0)
	{
		if (!CheatsOk(ent))
		{
			return;
		}
		if (gi.argc() < 3)
		{
			gi.SendServerCommand(ent - g_entities, va("print \"usage: drive <NPC_targetname> <vehicle name>\n\""));
			gi.SendServerCommand(ent - g_entities,
				va("print \"Vehicles will be in vehicles.cfg, try using 'speeder' for now\n\""));
			return;
		}
		const gentity_t* found = G_Find(nullptr, FOFS(targetname), gi.argv(1));
		if (found && found->health > 0 && found->client)
		{
			// TEMPORARY! BRING BACK LATER!!!
			//G_DriveVehicle( found, NULL, gi.argv(2) );
		}
	}
	else if (Q_stricmp(cmd, "victory") == 0)
		G_Victory(ent);
	else if (Q_stricmp(cmd, "fly_xwing") == 0)
		G_PilotXWing(ent);
	else if (Q_stricmp(cmd, "drive_atst") == 0)
	{
		G_DriveATST(ent, nullptr);
	}
	else if (Q_stricmp(cmd, "thereisnospoon") == 0)
		G_StartMatrixEffect(ent);
	else if (Q_stricmp(cmd, "fx") == 0)
		Cmd_Fx(ent);
	else if (Q_stricmp(cmd, "use_electrobinoculars") == 0)
	{
		Cmd_UseElectrobinoculars_f(ent);
	}
	else if (Q_stricmp(cmd, "use_bacta") == 0)
	{
		Cmd_UseBacta_f(ent);
	}
	else if (Q_stricmp(cmd, "use_seeker") == 0)
	{
		Cmd_UseSeeker_f(ent);
	}
	else if (Q_stricmp(cmd, "use_lightamp_goggles") == 0)
	{
		Cmd_UseGoggles_f(ent);
	}
	else if (Q_stricmp(cmd, "use_sentry") == 0)
	{
		Cmd_UseSentry_f(ent);
	}
	else if (Q_stricmp(cmd, "use_cloak") == 0)
	{
		Cmd_UseCloak_f(ent);
	}
	else if (Q_stricmp(cmd, "use_barrier") == 0)
	{
		Cmd_UseBarrier_f(ent);
	}
	else if (Q_stricmp(cmd, "stop_barrier") == 0)
	{
		Cmd_StopBarrier_f(ent);
	}
	else if (Q_stricmp(cmd, "invuse") == 0)
	{
		Cmd_UseInventory_f(ent);
	}
	else if (Q_stricmp(cmd, "playmusic") == 0)
	{
		const char* cmd2 = gi.argv(1);
		if (cmd2)
		{
			gi.SetConfigstring(CS_MUSIC, cmd2);
		}
	}
	else if (Q_stricmp(cmd, "flushcam") == 0)
	{
		Cmd_FlushCamFile_f(ent);
	}
	else if (Q_stricmp(cmd, "dropsaber") == 0)
	{
		const char* cmd2 = gi.argv(1);
		int saberNum = 2; //by default, drop both
		if (cmd2 && cmd2[0])
		{
			saberNum = atoi(cmd2);
		}
		if (saberNum > 1)
		{
			//drop both
			Cmd_SaberDrop_f(ent, 1);
			Cmd_SaberDrop_f(ent, 0);
		}
		else
		{
			//drop either left or right
			Cmd_SaberDrop_f(ent, saberNum);
		}
	}
	else if ((Q_stricmp(cmd, "weather") == 0) || (Q_stricmp(cmd, "r_weather") == 0))
	{
		char arg1[MAX_STRING_CHARS]{};
		int num = 0;
		CG_Argv(1);

		if ((Q_stricmp(arg1, "snow") == 0) || (Q_stricmp(arg1, "1") == 0))
		{
			G_RemoveWeather();
			num = G_EffectIndex("*clear");
			gi.SetConfigstring(CS_EFFECTS + num, "");
			G_EffectIndex("*snow");
		}
		else if ((Q_stricmp(arg1, "lava") == 0) || (Q_stricmp(arg1, "3") == 0))
		{
			G_RemoveWeather();
			num = G_EffectIndex("*clear");
			gi.SetConfigstring(CS_EFFECTS + num, "");
			G_EffectIndex("*lava");
		}
		else if ((Q_stricmp(arg1, "rain") == 0) || (Q_stricmp(arg1, "2") == 0))
		{
			G_RemoveWeather();
			num = G_EffectIndex("*clear");
			gi.SetConfigstring(CS_EFFECTS + num, "");
			G_EffectIndex("*rain 800");
		}
		else if ((Q_stricmp(arg1, "sandstorm") == 0) || (Q_stricmp(arg1, "sand") == 0) || (Q_stricmp(arg1, "4") == 0))
		{
			G_RemoveWeather();
			num = G_EffectIndex("*clear");
			gi.SetConfigstring(CS_EFFECTS + num, "");
			G_EffectIndex("*wind");
			G_EffectIndex("*sand");
		}
		else if ((Q_stricmp(arg1, "fog") == 0) || (Q_stricmp(arg1, "6") == 0))
		{
			G_RemoveWeather();
			num = G_EffectIndex("*clear");
			gi.SetConfigstring(CS_EFFECTS + num, "");
			G_EffectIndex("*heavyrainfog");
		}
		else if ((Q_stricmp(arg1, "spacedust") == 0) || (Q_stricmp(arg1, "9") == 0))
		{
			G_RemoveWeather();
			num = G_EffectIndex("*clear");
			gi.SetConfigstring(CS_EFFECTS + num, "");
			G_EffectIndex("*spacedust 9000");
		}
		else if ((Q_stricmp(arg1, "acidrain") == 0) || (Q_stricmp(arg1, "7") == 0))
		{
			G_RemoveWeather();
			num = G_EffectIndex("*clear");
			gi.SetConfigstring(CS_EFFECTS + num, "");
			G_EffectIndex("*acidrain 500");
		}
		if ((Q_stricmp(arg1, "clear") == 0) || (Q_stricmp(arg1, "0") == 0))
		{
			G_RemoveWeather();
			num = G_EffectIndex("*clear");
			gi.SetConfigstring(CS_EFFECTS + num, "");
		}
	}
	else if (Q_stricmp(cmd, "fightertest") == 0)
	{
		//(2026-10-13) developer test of the fighter controls (g_vehicles.cpp), cheats only
		if (g_cheats->integer)
		{
			Svcmd_FighterTest_f();
		}
	}
	else if (Q_stricmp(cmd, "ally_follow") == 0)
	{
		Cmd_AllyOrder_f(ent, ALLY_ORDER_FOLLOW);
	}
	else if (Q_stricmp(cmd, "ally_hold") == 0)
	{
		Cmd_AllyOrder_f(ent, ALLY_ORDER_HOLD);
	}
	else if (Q_stricmp(cmd, "ally_attack") == 0)
	{
		Cmd_AllyOrder_f(ent, ALLY_ORDER_ATTACK);
	}
	else if (TryWorkshopCommand(ent))
	{
		//
	}
	else
	{
		gi.SendServerCommand(clientNum, va("print \"Unknown command %s\n\"", cmd));
	}
}
#else
	trap->SendServerCommand(playerNum, count > 0
		? va("cp \"Allies (%d): %s\"", count, what)
		: "cp \"No allies nearby to command\"");
}

void ClientCommand(const int clientNum)
{
	char cmd[MAX_TOKEN_CHARS] = { 0 };

	gentity_t* ent = g_entities + clientNum;
	if (!ent->client || ent->client->pers.connected != CON_CONNECTED)
	{
		G_SecurityLogPrintf("ClientCommand(%d) without an active connection\n", clientNum);
		return; // not fully in game yet
	}

	trap->Argv(0, cmd, sizeof cmd);

	if (G_Pazaak_ClientCommand(ent, cmd))
	{
		// pazaak, ~pzk
		return;
	}
	if (G_FighterRoute_ClientCommand(ent, cmd))
	{
		// ship_wp_add, ship_wp_save... (ai_fighter.c)
		return;
	}

	if (Q_stricmp(cmd, "EndCinematic") == 0)
	{
		//one of the clients just finished their cutscene, start rendering server frames again.
		inGameCinematic = qfalse;
		return;
	}

	if (Q_stricmp(cmd, "mdfplv") == 0)
	{
		// his cgame started again (vid_restart): his force levels for the wheel once more (g_active.c
		// G_MDWheel_SendForceLevels, next frame)
		ent->client->mdForceLevelsSent[0] = 0;
		return;
	}

	if (Q_stricmp(cmd, "addholocron") == 0)
	{
		if (Holocron_AdminCheck(ent) == qfalse)
		{
			return;
		}

		char typeName[MAX_QPATH] = { 0 };
		trap->Argv(1, typeName, sizeof typeName);

		if (!typeName[0])
		{
			// optionally Com_Printf("addholocron: missing type\n");
			return;
		}

		Holocron_Add(ent, typeName);
		return;
	}

	if (Q_stricmp(cmd, "spawnholocron") == 0)
	{
		if (Holocron_AdminCheck(ent) == qfalse)
		{
			return;
		}

		const int type = Q_irand(0, NUM_HOLOCRON_TYPES - 1);
		Create_Holocron(ent, type, ent->r.currentOrigin);
		return;
	}

	if (Q_stricmp(cmd, "saveholocrons") == 0)
	{
		if (Holocron_AdminCheck(ent) == qfalse)
		{
			return;
		}

		Holocron_Savepositions();
		return;
	}

	if (Q_stricmp(cmd, "loadholocrons") == 0)
	{
		if (Holocron_AdminCheck(ent) == qfalse)
		{
			return;
		}

		Create_Holocrons();
		return;
	}

	if (Q_stricmp(cmd, "autosave_add") == 0)
	{
		const int args = trap->Argc();

		if (args < 1)
		{
			//no args, use defaults
			Create_Autosave(ent->r.currentOrigin, 0, qfalse);
		}
		else
		{
			char arg1[MAX_STRING_CHARS] = { 0 };
			trap->Argv(1, arg1, sizeof arg1);
			if (arg1[0] == 't')
			{
				//use default size with teleport flag
				Create_Autosave(ent->r.currentOrigin, 0, qtrue);
			}
			else if (args > 1)
			{
				char arg2[MAX_STRING_CHARS] = { 0 };
				//size and teleport flag
				trap->Argv(2, arg2, sizeof arg2);
				Create_Autosave(ent->r.currentOrigin, atoi(arg1), arg2[0] == 't' ? qtrue : qfalse);
			}
			else
			{
				//just size
				Create_Autosave(ent->r.currentOrigin, atoi(arg1), qfalse);
			}
		}
	}
	else if (Q_stricmp(cmd, "autosave_save") == 0)
	{
		Save_Autosaves();
	}
	else if (Q_stricmp(cmd, "autosave_delete") == 0)
	{
		Delete_Autosaves(ent);
	}
	//rww - redirect bot commands
	if (strstr(cmd, "bot_") && AcceptBotCommand(cmd, ent))
	{
		return;
	}
	if (Q_stricmp(cmd, "ally_follow") == 0)
	{
		Cmd_AllyOrder_f(ent, ALLY_ORDER_FOLLOW);
		return;
	}
	if (Q_stricmp(cmd, "ally_hold") == 0)
	{
		Cmd_AllyOrder_f(ent, ALLY_ORDER_HOLD);
		return;
	}
	if (Q_stricmp(cmd, "ally_attack") == 0)
	{
		Cmd_AllyOrder_f(ent, ALLY_ORDER_ATTACK);
		return;
	}
	if (Q_stricmp(cmd, "saberdown") == 0)
	{
		G_SetsaberdownorAnim(ent);
	}
	else if (Q_stricmp(cmd, "taunt") == 0)
	{
		G_SetTauntAnim(ent, TAUNT_TAUNT);
	}
	else if (Q_stricmp(cmd, "bow") == 0)
	{
		G_SetTauntAnim(ent, TAUNT_BOW);
	}
	else if (Q_stricmp(cmd, "meditate") == 0)
	{
		G_SetTauntAnim(ent, TAUNT_MEDITATE);
	}
	else if (Q_stricmp(cmd, "flourish") == 0)
	{
		G_SetTauntAnim(ent, TAUNT_FLOURISH);
	}
	else if (Q_stricmp(cmd, "gloat") == 0)
	{
		G_SetTauntAnim(ent, TAUNT_GLOAT);
	}
	else if (Q_stricmp(cmd, "surrender") == 0)
	{
		G_SetTauntAnim(ent, TAUNT_SURRENDER);
	}
	else if (Q_stricmp(cmd, "reload") == 0)
	{
		G_SetTauntAnim(ent, TAUNT_RELOAD);
	}
	else if ((Q_stricmp(cmd, "weather") == 0) || (Q_stricmp(cmd, "r_weather") == 0))
	{
		// the server weather is everybody's (and hurts with acid rain / lava): only the listen server's host, a
		// logged in admin may change it. A player's own look is the r_weather cvar.
		if (ent->client->pers.localClient || ent->r.svFlags & SVF_ADMIN)
		{
			G_WeatherCommand_f(ent);
		}
		else
		{
			trap->SendServerCommand(ent - g_entities,
				"print \"Only the host or an admin can change the server weather. Your own weather: r_weather (0 = the map's), cg_weather 0 = none.\n\"");
		}
	}

	const command_t* command = (command_t*)Q_LinearSearch(cmd, commands, num_commands, sizeof commands[0], cmdcmp);
	if (!command)
	{
		return;
	}
	if (command->flags & CMD_NOINTERMISSION
		&& (level.intermissionQueued || level.intermissiontime))
	{
		trap->SendServerCommand(clientNum, va("print \"%s (%s)\n\"",
			G_GetStringEdString("MP_SVGAME", "CANNOT_TASK_INTERMISSION"), cmd));
		return;
	}
	// cheats are only for a logged in admin, on any map (2026-12-24, dennis): devmap (sv_cheats 1) and g_cheatoverride
	// no longer open them to everybody, and an admin needs neither
	if (command->flags & (CMD_CHEAT | CMD_CHEATOVERRIDE) && !(ent->r.svFlags & SVF_ADMIN))
	{
		trap->SendServerCommand(clientNum, "print \"Only admins can use cheats: adminlogin <password>\n\"");
		return;
	}
	if (command->flags & CMD_ALIVE
		&& (ent->health <= 0
			|| ent->client->tempSpectate >= level.time
			|| ent->client->sess.sessionTeam == TEAM_SPECTATOR))
	{
		trap->SendServerCommand(clientNum, va("print \"%s\n\"", G_GetStringEdString("MP_SVGAME", "MUSTBEALIVE")));
		return;
	}
	command->func(ent);
}
#endif
