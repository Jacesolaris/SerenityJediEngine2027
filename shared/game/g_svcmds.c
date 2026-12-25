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
#include "cgame/cg_local.h"
#include "game/Q3_Interface.h"
#endif
// this file holds commands that can be executed by the server console, but not remote clients

#include "game/g_local.h"
#ifdef SP_GAME
#include "game/wp_saber.h"
#include "game/g_functions.h"
#include <qcommon\q_math.h>
#include "game/b_public.h"

extern void G_NextTestAxes();
extern void G_ChangePlayerModel(gentity_t* ent, const char* newModel);
extern void G_ChangePlayerModelAndSabers(gentity_t* ent, const char* new_model);
extern void G_InitPlayerFromCvars(gentity_t* ent);
extern void Q3_SetViewEntity(int entID, const char* name);
extern qboolean G_ClearViewEntity(gentity_t* ent);
extern void G_Knockdown(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, const qboolean breakSaberLock);
extern qboolean G_ControlledByPlayer(const gentity_t* self);
extern void WP_SetSaber(gentity_t* ent, int saberNum, const char* saber_name);
extern void WP_RemoveSaber(gentity_t* ent, int saberNum);
extern saber_colors_t TranslateSaberColor(const char* name);
extern qboolean WP_SaberBladeUseSecondBladeStyle(const saberInfo_t* saber, int bladeNum);
extern qboolean WP_UseFirstValidSaberStyle(const gentity_t* ent, int* saberAnimLevel);
extern qboolean WP_SaberStyleValidForSaber(const gentity_t* ent, int saberAnimLevel); // SS_BLASTER (2026-10-15)
extern void G_RemoveWeather();
extern void RemoveBarrier(gentity_t* ent);

extern void G_SetWeapon(gentity_t* self, int wp);
extern stringID_table_t WPTable[];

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

/*
===================
Svcmd_EntityList_f
===================
*/
static void Svcmd_EntityList_f()
{
	gentity_t* check = g_entities;
	for (int e = 0; e < globals.num_entities; e++, check++)
	{
#else
#include "game/g_things.h"	// (missionents put: a crate)
#include "game/g_nav.h"	// (missionents npc: the waypoint net)

/*
==============================================================================

PACKET FILTERING

You can add or remove addresses from the filter list with:

addip <ip>
removeip <ip>

The ip address is specified in dot format, and any unspecified digits will match any value, so you can specify an entire class C network with "addip 192.246.40".

Removeip will only remove an address specified exactly the same way.  You cannot addip a subnet, then removeip a single host.

listip
Prints the current list of filters.

g_filterban <0 or 1>

If 1 (the default), then ip addresses matching the current list will be prohibited from entering the game.  This is the default setting.

If 0, then only addresses matching the list will be allowed.  This lets you easily set up a private game, or a game that only allows players from your local network.

==============================================================================
*/

typedef struct ipFilter_s
{
	uint32_t mask, compare;
} ipFilter_t;

#define	MAX_IPFILTERS (1024)

static ipFilter_t ipFilters[MAX_IPFILTERS];
static int numIPFilters;

/*
=================
StringToFilter
=================
*/
static qboolean StringToFilter(char* s, ipFilter_t* f)
{
	char num[128] = { 0 };
	byteAlias_t b = { 0 }, m = { 0 };

	b.ui = m.ui = 0u;

	for (int i = 0; i < 4; i++)
	{
		if (*s < '0' || *s > '9')
		{
			if (*s == '*')
			{
				// 'match any'
				// b[i] and m[i] to 0
				s++;
				if (!*s)
					break;
				s++;
				continue;
			}
			trap->Print("Bad filter address: %s\n", s);
			return qfalse;
		}

		int j = 0;
		while (*s >= '0' && *s <= '9')
			num[j++] = *s++;

		num[j] = 0;
		b.b[i] = (byte)atoi(num);
		m.b[i] = 0xFF;

		if (!*s)
			break;

		s++;
	}

	f->mask = m.ui;
	f->compare = b.ui;

	return qtrue;
}

/*
=================
UpdateIPBans
=================
*/
static void UpdateIPBans(void)
{
	char iplist_final[MAX_CVAR_VALUE_STRING] = { 0 };

	*iplist_final = 0;
	for (int i = 0; i < numIPFilters; i++)
	{
		char ip[NET_ADDRSTRMAXLEN] = { 0 };
		byteAlias_t m = { 0 };
		byteAlias_t b = { 0 };
		if (ipFilters[i].compare == 0xFFFFFFFFu)
			continue;

		b.ui = ipFilters[i].compare;
		m.ui = ipFilters[i].mask;
		*ip = 0;
		for (int j = 0; j < 4; j++)
		{
			if (m.b[j] != 0xFF)
				Q_strcat(ip, sizeof ip, "*");
			else
				Q_strcat(ip, sizeof ip, va("%i", b.b[j]));
			Q_strcat(ip, sizeof ip, j < 3 ? "." : " ");
		}
		if (strlen(iplist_final) + strlen(ip) < MAX_CVAR_VALUE_STRING)
			Q_strcat(iplist_final, sizeof iplist_final, ip);
		else
		{
			Com_Printf("g_banIPs overflowed at MAX_CVAR_VALUE_STRING\n");
			break;
		}
	}

	trap->Cvar_Set("g_banIPs", iplist_final);
}

/*
=================
G_FilterPacket
=================
*/
qboolean G_FilterPacket(char* from)
{
	// FIX: ensure union is fully initialized
	byteAlias_t m = { 0 };

	int i = 0;
	char* p = from;

	// Parse up to 4 octets of an IPv4 address
	while (*p && i < 4)
	{
		m.b[i] = 0;

		// Accumulate numeric digits
		while (*p >= '0' && *p <= '9')
		{
			m.b[i] = (byte)(m.b[i] * 10 + (*p - '0'));
			p++;
		}

		// End of string or port separator
		if (*p == '\0' || *p == ':')
		{
			break;
		}

		i++;
		p++;
	}

	const uint32_t in = m.ui;

	// Compare against all IP filters
	for (i = 0; i < numIPFilters; i++)
	{
		const qboolean match = ((in & ipFilters[i].mask) == ipFilters[i].compare) ? qtrue : qfalse;

		if (match == qtrue)
		{
			// If filterBan is nonzero, ban; otherwise allow
			return (g_filterBan.integer != 0) ? qtrue : qfalse;
		}
	}

	// No match: invert logic
	return (g_filterBan.integer == 0) ? qtrue : qfalse;
}

/*
=================
AddIP
=================
*/
static void AddIP(char* str)
{
	int i = 0;

	for (i = 0; i < numIPFilters; i++)
	{
		if (ipFilters[i].compare == 0xFFFFFFFFu)
			break; // free spot
	}
	if (i == numIPFilters)
	{
		if (numIPFilters == MAX_IPFILTERS)
		{
			trap->Print("IP filter list is full\n");
			return;
		}
		numIPFilters++;
	}

	if (!StringToFilter(str, &ipFilters[i]))
		ipFilters[i].compare = 0xFFFFFFFFu;

	UpdateIPBans();
}

/*
=================
G_ProcessIPBans
=================
*/
void G_ProcessIPBans(void)
{
	char* s = NULL, str[MAX_CVAR_VALUE_STRING] = { 0 };

	Q_strncpyz(str, g_banIPs.string, sizeof str);

	for (char* t = s = g_banIPs.string; *t; t = s)
	{
		s = strchr(s, ' ');
		if (!s)
			break;

		while (*s == ' ')
			*s++ = 0;

		if (*t)
			AddIP(t);
	}
}

/*
=================
Svcmd_AddIP_f
=================
*/
static void Svcmd_AddIP_f(void)
{
	char str[MAX_TOKEN_CHARS] = { 0 };

	if (trap->Argc() < 2)
	{
		trap->Print("Usage: addip <ip-mask>\n");
		return;
	}

	trap->Argv(1, str, sizeof str);

	AddIP(str);
}

// (the server weather - "weather" command, map default weather: g_weather.c, as MD9 - 2026-12-11)

void G_Rename_Player(gentity_t* player, const char* newname)
{
	char userinfo[MAX_INFO_STRING] = { 0 };
	int clientNum = player - g_entities;
	trap->GetUserinfo(clientNum, userinfo, sizeof(userinfo));
	Info_SetValueForKey(userinfo, "name", newname);
	trap->SetUserinfo(clientNum, userinfo);
	client_userinfo_changed(clientNum);
	player->client->pers.netnameTime = level.time + 5000; // hmmm...
}

/*
=================
Svcmd_RemoveIP_f
=================
*/
static void Svcmd_RemoveIP_f(void)
{
	ipFilter_t f = { 0 };
	char str[MAX_TOKEN_CHARS] = { 0 };

	if (trap->Argc() < 2)
	{
		trap->Print("Usage: removeip <ip-mask>\n");
		return;
	}

	trap->Argv(1, str, sizeof str);

	if (!StringToFilter(str, &f))
		return;

	for (int i = 0; i < numIPFilters; i++)
	{
		if (ipFilters[i].mask == f.mask &&
			ipFilters[i].compare == f.compare)
		{
			ipFilters[i].compare = 0xffffffffu;
			trap->Print("Removed.\n");

			UpdateIPBans();
			return;
		}
	}

	trap->Print("Didn't find %s.\n", str);
}

static void Svcmd_ListIP_f(void)
{
	int count = 0;

	for (int i = 0; i < numIPFilters; i++)
	{
		byteAlias_t b = { 0 };
		if (ipFilters[i].compare == 0xffffffffu)
			continue;

		b.ui = ipFilters[i].compare;
		trap->Print("%i.%i.%i.%i\n", b.b[0], b.b[1], b.b[2], b.b[3]);
		count++;
	}
	trap->Print("%i bans.\n", count);
}

qboolean SJE_AllPlayersHaveClientPlugin(void);
char* ConcatArgs(int start);
static void Svcmd_CenterSay_f(void)
{
	if (SJE_AllPlayersHaveClientPlugin())
	{//just fire off the text without editting it for line breaks.
		trap->SendServerCommand(-1, va("cp \"%s\n\"", ConcatArgs(1)));
	}
	else
	{//since someone is running basejka, we need to add line breaks to make up for the
		//50 chars per line limit of basejka's cp code.
		char temp[1024] = { 0 };  //MAX_STRINGED_SV_STRING
		char output[1024] = { 0 };

		//copy the print text.
		strcpy(temp, ConcatArgs(1));

		TextWrapCenterPrint(temp, output);

		trap->SendServerCommand(-1, va("cp \"%s\n\"", output));
	}

	//also duplicate the message in the chat buffer and in the game log. (so the admin can follow admin<->player
	//conversations
	trap->SendServerCommand(-1, va("print \"server: %s\n\"", ConcatArgs(1)));
	G_LogPrintf("server: %s\n", ConcatArgs(1));
	return;
}

/*
===================
Svcmd_EntityList_f
===================
*/
static void Svcmd_EntityList_f(void)
{
	gentity_t* check = g_entities;
	for (int e = 0; e < level.num_entities; e++, check++)
	{
#endif
		if (!check->inuse)
		{
			continue;
		}
		SHR_Print("%3i:", e);
		switch (check->s.eType)
		{
		case ET_GENERAL:
			SHR_Print("ET_GENERAL          ");
			break;
		case ET_PLAYER:
			SHR_Print("ET_PLAYER           ");
			break;
		case ET_ITEM:
			SHR_Print("ET_ITEM             ");
			break;
		case ET_MISSILE:
			SHR_Print("ET_MISSILE          ");
			break;
#ifndef SP_GAME
		case ET_SPECIAL:
			trap->Print("ET_SPECIAL          ");
			break;
		case ET_HOLOCRON:
			trap->Print("ET_HOLOCRON         ");
			break;
#endif
		case ET_MOVER:
			SHR_Print("ET_MOVER            ");
			break;
		case ET_BEAM:
			SHR_Print("ET_BEAM             ");
			break;
		case ET_PORTAL:
			SHR_Print("ET_PORTAL           ");
			break;
		case ET_SPEAKER:
			SHR_Print("ET_SPEAKER          ");
			break;
		case ET_PUSH_TRIGGER:
			SHR_Print("ET_PUSH_TRIGGER     ");
			break;
		case ET_TELEPORT_TRIGGER:
			SHR_Print("ET_TELEPORT_TRIGGER ");
			break;
		case ET_INVISIBLE:
			SHR_Print("ET_INVISIBLE        ");
			break;
#ifdef SP_GAME
		case ET_THINKER:
			gi.Printf("ET_THINKER          ");
			break;
		case ET_CLOUD:
			gi.Printf("ET_CLOUD            ");
#else
		case ET_NPC:
			trap->Print("ET_NPC              ");
			break;
		case ET_BODY:
			trap->Print("ET_BODY             ");
#endif
			break;
		case ET_TERRAIN:
			SHR_Print("ET_TERRAIN          ");
			break;
#ifndef SP_GAME
		case ET_FX:
			trap->Print("ET_FX               ");
			break;
#endif
		case ET_GRAPPLE:
			SHR_Print("ET_GRAPPLE          ");
			break;
		default:
			SHR_Print("%-3i                ", check->s.eType);
			break;
		}

		if (check->classname)
		{
			SHR_Print("%s", check->classname);
		}
		SHR_Print("\n");
	}
}

#ifdef SP_GAME
//---------------------------
extern void G_StopCinematicSkip();
extern void G_StartCinematicSkip();
extern void ExitEmplacedWeapon(gentity_t* ent);

static void Svcmd_ExitView_f()
{
	static int exit_view_debounce = 0;
	if (exit_view_debounce > level.time)
	{
		return;
	}
	exit_view_debounce = level.time + 500;
	if (in_camera)
	{
		extern cvar_t* g_skippingcin;
		//see if we need to exit an in-game cinematic
		if (g_skippingcin->integer) // already doing cinematic skip?
		{
			// yes...   so stop skipping...
			G_StopCinematicSkip();
		}
		else
		{
			// no... so start skipping...
			G_StartCinematicSkip();
		}
	}
	else if (!G_ClearViewEntity(player))
	{
		//didn't exit control of a droid or turret
		//okay, now try exiting emplaced guns or AT-ST's
		if (player->s.eFlags & EF_LOCKED_TO_WEAPON)
		{
			//get out of emplaced gun
			ExitEmplacedWeapon(player);
		}
		else if (player->client && player->client->NPC_class == CLASS_ATST)
		{
			//a player trying to get out of his ATST
			GEntity_UseFunc(player->activator, player, player);
		}
	}
}

gentity_t* G_GetSelfForPlayerCmd()
{
	if (g_entities[0].client->ps.viewEntity > 0
		&& g_entities[0].client->ps.viewEntity < ENTITYNUM_WORLD
		&& g_entities[g_entities[0].client->ps.viewEntity].client
		&& g_entities[g_entities[0].client->ps.viewEntity].s.weapon == WP_SABER)
	{
		//you're controlling another NPC
		return &g_entities[g_entities[0].client->ps.viewEntity];
	}
	return &g_entities[0];
}

static void Svcmd_Saber_f()
{
	const char* saber = gi.argv(1);
	const char* saber2 = gi.argv(2);
	char name[MAX_CVAR_VALUE_STRING] = { 0 };

	if (gi.argc() < 2)
	{
		gi.Printf("Usage: saber <saber1> <saber2>\n");
		gi.Cvar_VariableStringBuffer("g_saber", name, sizeof name);
		gi.Printf("g_saber is set to %s\n", name);
		gi.Cvar_VariableStringBuffer("g_saber2", name, sizeof name);
		if (name[0])
			gi.Printf("g_saber2 is set to %s\n", name);
		return;
	}

	if (!g_entities[0].client || !saber || !saber[0])
	{
		return;
	}

	gi.cvar_set("g_saber", saber);
	WP_SetSaber(&g_entities[0], 0, saber);
	if (saber2 && saber2[0] && !(g_entities[0].client->ps.saber[0].saberFlags & SFL_TWO_HANDED))
	{
		//want to use a second saber and first one is not twoHanded
		gi.cvar_set("g_saber2", saber2);
		WP_SetSaber(&g_entities[0], 1, saber2);
	}
	else
	{
		gi.cvar_set("g_saber2", "");
		WP_RemoveSaber(&g_entities[0], 1);
	}
}

static void Svcmd_SaberBlade_f()
{
	if (gi.argc() < 2)
	{
		gi.Printf("USAGE: saberblade <saberNum> <bladeNum> [0 = off, 1 = on, no arg = toggle]\n");
		return;
	}
	if (g_entities[0].client == nullptr)
	{
		return;
	}
	const int saberNum = atoi(gi.argv(1)) - 1;
	if (saberNum < 0 || saberNum > 1)
	{
		return;
	}
	if (saberNum > 0 && !g_entities[0].client->ps.dualSabers)
	{
		return;
	}
	//FIXME: what if don't even have a single saber at all?
	const int bladeNum = atoi(gi.argv(2)) - 1;
	if (bladeNum < 0 || bladeNum >= g_entities[0].client->ps.saber[saberNum].numBlades)
	{
		return;
	}
	qboolean turnOn = qfalse;
	if (gi.argc() > 3)	// SJE: the command and two numbers are 3 arguments - with > 2 it never toggled
	{
		//explicit
		turnOn = static_cast<qboolean>(atoi(gi.argv(3)) != 0);
	}
	else
	{
		//toggle
		turnOn = static_cast<qboolean>(!g_entities[0].client->ps.saber[saberNum].blade[bladeNum].active);
	}

	g_entities[0].client->ps.SaberBladeActivate(saberNum, bladeNum, turnOn);
}

// the saber builder: customSaber <1|2> <part1> [part2] [part3] [part4] [part5], e.g. customSaber 1 em_1 bd_3 bt_2 hd_1 pm_4
static void Svcmd_CustomSaber_f()
{
	if (gi.argc() < 3)
	{
		gi.Printf(S_COLOR_RED"USAGE: customSaber <saberNum 1|2> <skin1> [skin2] [skin3] [skin4] [skin5]\n");
		return;
	}
	const int saberNum = atoi(gi.argv(1));
	if (saberNum < 1 || saberNum > 2)
	{
		gi.Printf(S_COLOR_RED"USAGE: customSaber <saberNum 1|2> <skin1> [skin2] [skin3] [skin4] [skin5]\n");
		return;
	}
	for (int i = 0; i < MAX_SABER_PARTS; i++)
	{
		gi.cvar_set(va("%s_skin%d", saberNum == 1 ? "g_saber" : "g_saber2", i + 1), gi.argc() > 2 + i ? gi.argv(2 + i) : "");
	}
	if (g_entities[0].client)
	{
		G_InitPlayerFromCvars(&g_entities[0]);
	}
}

static void Svcmd_SaberColor_f()
{
	//FIXME: just list the colors, each additional listing sets that blade
	int saberNum = atoi(gi.argv(1));
	const char* color[MAX_BLADES]{};
	int bladeNum = 0;

	for (bladeNum = 0; bladeNum < MAX_BLADES; bladeNum++)
	{
		color[bladeNum] = gi.argv(2 + bladeNum);
	}

	if (saberNum < 1 || saberNum > 2 || gi.argc() < 3)
	{
		gi.Printf("Usage:  saberColor <saberNum> <blade1 color> <blade2 color> ... <blade8 color>\n");
		gi.Printf("valid saber_nums:  1 or 2\n");
		gi.Printf("valid colors:  red, orange, yellow, green, blue, and purple\n");

		return;
	}
	saberNum--;

	const gentity_t* self = G_GetSelfForPlayerCmd();

	for (bladeNum = 0; bladeNum < MAX_BLADES; bladeNum++)
	{
		if (!color[bladeNum] || !color[bladeNum][0])
		{
			break;
		}
		self->client->ps.saber[saberNum].blade[bladeNum].color = TranslateSaberColor(color[bladeNum]);
	}

	if (saberNum == 0)
	{
		gi.cvar_set("g_saber_color", color[0]);
	}
	else if (saberNum == 1)
	{
		gi.cvar_set("g_saber2_color", color[0]);
	}
}

struct SetForceCmd
{
	const char* desc;
	const char* cmdname;
	const int maxlevel;
};

SetForceCmd SetForceTable[NUM_FORCE_POWERS] = {
	{ "forceHeal", "setForceHeal", FORCE_LEVEL_3 },
	{ "forceJump", "setForceJump", FORCE_LEVEL_3 },
	{ "forceSpeed", "setForceSpeed", FORCE_LEVEL_3 },
	{ "forcePush", "setForcePush", FORCE_LEVEL_3 },
	{ "forcePull", "setForcePull", FORCE_LEVEL_3 },
	{ "forceMindTrick", "setForceMindTrick", FORCE_LEVEL_4 },
	{ "forceGrip", "setForceGrip", FORCE_LEVEL_3 },
	{ "forceLightning", "setForceLightning", FORCE_LEVEL_3 },
	{ "saberThrow", "setSaberThrow", FORCE_LEVEL_3 },
	{ "saberDefense", "setSaberDefense", FORCE_LEVEL_3 },
	{ "saberOffense", "setSaberOffense", SS_STAFF }, // SS_BLASTER (2026-10-14): keep the old bound
	{ "forceRage", "setForceRage", FORCE_LEVEL_3 },
	{ "forceProtect", "setForceProtect", FORCE_LEVEL_3 },
	{ "forceAbsorb", "setForceAbsorb", FORCE_LEVEL_3 },
	{ "forceDrain", "setForceDrain", FORCE_LEVEL_3 },
	{ "forceSight", "setForceSight", FORCE_LEVEL_3 },
	{ "forceStasis", "setForceStasis", FORCE_LEVEL_3 },
	{ "forceDestruction", "setForceDestruction", FORCE_LEVEL_3 },
	{ "forceGrasp", "setForceGrasp", FORCE_LEVEL_3 },
	{ "forceRepulse", "setForceRepulse", FORCE_LEVEL_3 },
	{ "forceLightningStrike", "setForceLightningStrike", FORCE_LEVEL_3 },
	{ "forceFear", "setForceFear", FORCE_LEVEL_3 },
	{ "forceDeadlySight", "setForceDeadlySight", FORCE_LEVEL_3 },
	{ "forceblast", "setForceBlast", FORCE_LEVEL_3 },
	{ "forceInsanity", "setForceInsanity", FORCE_LEVEL_3 },
	{ "forceBlinding", "setForceBlinding", FORCE_LEVEL_3 },
	{ "forceDarkStasis", "setForceDarkStasis", FORCE_LEVEL_3 },
	{ "forceProjection", "setForceProjection", FORCE_LEVEL_3 },
};

static void Svcmd_ForceSetLevel_f(const int forcePower)
{
	if (!g_entities[0].client)
	{
		return;
	}
	if (g_entities[0].client->NPC_class == CLASS_DROIDEKA
		&& player->s.weapon == WP_DROIDEKA)
	{
		return;
	}
	const char* new_val = gi.argv(1);
	if (!VALIDSTRING(new_val))
	{
		gi.Printf("Current %s level is %d\n", SetForceTable[forcePower].desc,
			g_entities[0].client->ps.forcePowerLevel[forcePower]);
		gi.Printf("Usage:  %s <level> (0 - %i)\n", SetForceTable[forcePower].cmdname,
			SetForceTable[forcePower].maxlevel);
		return;
	}
	const int val = atoi(new_val);
	if (val > FORCE_LEVEL_0)
	{
		g_entities[0].client->ps.forcePowersKnown |= 1 << forcePower;
	}
	else
	{
		g_entities[0].client->ps.forcePowersKnown &= ~(1 << forcePower);
	}
	g_entities[0].client->ps.forcePowerLevel[forcePower] = val;
	if (g_entities[0].client->ps.forcePowerLevel[forcePower] < FORCE_LEVEL_0)
	{
		g_entities[0].client->ps.forcePowerLevel[forcePower] = FORCE_LEVEL_0;
	}
	else if (g_entities[0].client->ps.forcePowerLevel[forcePower] > SetForceTable[forcePower].maxlevel)
	{
		g_entities[0].client->ps.forcePowerLevel[forcePower] = SetForceTable[forcePower].maxlevel;
	}
}

extern qboolean PM_SaberInStart(int move);
extern qboolean PM_SaberInTransition(int move);
extern qboolean PM_SaberInAttack(int move);
extern qboolean WP_SaberCanTurnOffSomeBlades(const saberInfo_t* saber);
extern void NPC_SetAnim(gentity_t* ent, int setAnimParts, int anim, int setAnimFlags,
	int i_blend = SETANIM_BLEND_DEFAULT);

static void Svcmd_SaberAttackCycle_f()
{
	if (!g_entities[0].client)
	{
		return;
	}

	gentity_t* self = G_GetSelfForPlayerCmd();

	if (self->s.weapon != WP_SABER)
	{
		CG_PrevWeapon_f();
		return;
	}

	if (self->client->ps.saber[0].type == SABER_SINGLE_BACKHAND && self->client->ps.saberAnimLevel == SS_STAFF)
	{
		return;
	}

	if (self->client->ps.saber[0].type == SABER_SINGLE_ASBACKHAND && self->client->ps.saberAnimLevel == SS_STAFF)
	{
		return;
	}

	if (self->client->ps.saber[0].type == SABER_STAFF_ELECTROSTAFF && self->client->ps.saberAnimLevel == SS_STAFF)
	{
		return;
	}

	if (self->s.clientNum >= MAX_CLIENTS //not the player
		&& !G_ControlledByPlayer(self) &&
		(self->client->ps.saber[0].type == SABER_STAFF) &&
		self->client->ps.saberAnimLevel == SS_STAFF)
	{
		return;
	}

	if (self->s.clientNum >= MAX_CLIENTS //not the player
		&& !G_ControlledByPlayer(self) &&
		self->client->ps.saber[0].type == SABER_STAFF_ELECTROSTAFF &&
		self->client->ps.saberAnimLevel == SS_STAFF)
	{
		return;
	}

	if (self->s.clientNum >= MAX_CLIENTS //not the player
		&& !G_ControlledByPlayer(self) &&
		self->client->ps.saber[0].type == SABER_STAFF_UNSTABLE &&
		self->client->ps.saberAnimLevel == SS_STAFF)
	{
		return;
	}

	if (self->s.clientNum >= MAX_CLIENTS //not the player
		&& !G_ControlledByPlayer(self) &&
		self->client->ps.saber[0].type == SABER_STAFF_MAUL &&
		self->client->ps.saberAnimLevel == SS_STAFF)
	{
		return;
	}

	if (self->s.clientNum >= MAX_CLIENTS //not the player
		&& !G_ControlledByPlayer(self) &&
		(self->client->ps.saber[0].type == SABER_SINGLE) &&
		self->client->ps.saberAnimLevel == SS_DUAL)
	{
		return;
	}

	if (self->client->ps.dualSabers)
	{
		//can't cycle styles with dualSabers, so just toggle second saber on/off
		if (WP_SaberCanTurnOffSomeBlades(&self->client->ps.saber[1]))
		{
			//can turn second saber off
			if (self->client->ps.saber[1].ActiveManualOnly())
			{
				//turn it off
				for (int bladeNum = 0; bladeNum < self->client->ps.saber[1].numBlades; bladeNum++)
				{
					qboolean skipThisBlade = qfalse;
					if (WP_SaberBladeUseSecondBladeStyle(&self->client->ps.saber[1], bladeNum))
					{
						//check to see if we should check the secondary style's flags
						if (self->client->ps.saber[1].saberFlags2 & SFL2_NO_MANUAL_DEACTIVATE2)
						{
							skipThisBlade = qtrue;
						}
					}
					else
					{
						//use the primary style's flags
						if (self->client->ps.saber[1].saberFlags2 & SFL2_NO_MANUAL_DEACTIVATE)
						{
							skipThisBlade = qtrue;
						}
					}
					if (!skipThisBlade)
					{
						self->client->ps.saber[1].BladeActivate(bladeNum, qfalse);
						G_SoundIndexOnEnt(self, CHAN_WEAPON, self->client->ps.saber[1].soundOff);
					}
				}
				if (!self->client->ps.saber[1].Active())
				{
					G_RemoveWeaponModels(self);
					G_RemoveHolsterModels(self);
					if (!self->client->ps.saberInFlight)
					{
						WP_SaberAddG2SaberModels(self, qfalse);
					}
					wp_saber_add_holstered_g2_saber_models(self, qtrue);
					NPC_SetAnim(self, SETANIM_TORSO, BOTH_S6_S1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
			}
			else if (!self->client->ps.saber[0].ActiveManualOnly())
			{
				//first one is off, too, so just turn that one on
				if (!self->client->ps.saberInFlight)
				{
					//but only if it's in your hand!
					if (!self->client->ps.saber[1].Active())
					{
						G_RemoveWeaponModels(self);
						G_RemoveHolsterModels(self);
						if (!self->client->ps.saberInFlight)
						{
							WP_SaberAddG2SaberModels(self, qfalse);
						}
						wp_saber_add_holstered_g2_saber_models(self, qtrue);
					}
					self->client->ps.saber[0].Activate();
				}
			}
			else
			{
				//turn on the second one
				G_RemoveHolsterModels(self);
				WP_SaberAddG2SaberModels(self, qtrue);
				self->client->ps.saber[1].Activate();
			}
			return;
		}
	}
	else if (self->client->ps.saber[0].numBlades > 1
		&& WP_SaberCanTurnOffSomeBlades(&self->client->ps.saber[0]))
	{
		//can't cycle styles with saberstaff, so just toggles saber blades on/off
		if (self->client->ps.saberInFlight)
		{
			//can't turn second blade back on if it's in the air, you naughty boy!
			return;
		}
		qboolean playedSound = qfalse;
		if (!self->client->ps.saber[0].blade[0].active)
		{
			//first one is not even on
			//turn only it on
			self->client->ps.SaberBladeActivate(0, 0, qtrue);
			return;
		}

		for (int bladeNum = 1; bladeNum < self->client->ps.saber[0].numBlades; bladeNum++)
		{
			if (!self->client->ps.saber[0].blade[bladeNum].active)
			{
				//extra is off, turn it on
				self->client->ps.saber[0].BladeActivate(bladeNum, qtrue);
			}
			else
			{
				//turn extra off
				qboolean skipThisBlade = qfalse;
				if (WP_SaberBladeUseSecondBladeStyle(&self->client->ps.saber[1], bladeNum))
				{
					//check to see if we should check the secondary style's flags
					if (self->client->ps.saber[1].saberFlags2 & SFL2_NO_MANUAL_DEACTIVATE2)
					{
						skipThisBlade = qtrue;
					}
				}
				else
				{
					//use the primary style's flags
					if (self->client->ps.saber[1].saberFlags2 & SFL2_NO_MANUAL_DEACTIVATE)
					{
						skipThisBlade = qtrue;
					}
				}
				if (!skipThisBlade)
				{
					self->client->ps.saber[0].BladeActivate(bladeNum, qfalse);
					if (!playedSound)
					{
						G_SoundIndexOnEnt(self, CHAN_WEAPON, self->client->ps.saber[0].soundOff);
						playedSound = qtrue;
					}
				}
			}
		}
		return;
	}

	int allowedStyles = self->client->ps.saberStylesKnown;
	if (self->client->ps.dualSabers
		&& self->client->ps.saber[0].Active()
		&& self->client->ps.saber[1].Active())
	{
		allowedStyles |= 1 << SS_DUAL;

		for (int styleNum = SS_NONE + 1; styleNum < SS_NUM_SABER_STYLES; styleNum++)
		{
			if (styleNum == SS_TAVION
				&& (self->client->ps.saber[0].stylesLearned & 1 << SS_TAVION || self->client->ps.saber[1].stylesLearned & 1 << SS_TAVION) //was given this style by one of my sabers
				&& !(self->client->ps.saber[0].stylesForbidden & 1 << SS_TAVION)
				&& !(self->client->ps.saber[1].stylesForbidden & 1 << SS_TAVION))
			{
				//if have both sabers on, allow tavion only if one of our sabers specifically wanted to use it... (unless specifically forbidden)
			}
			else if (styleNum == SS_DUAL
				&& !(self->client->ps.saber[0].stylesForbidden & 1 << SS_DUAL)
				&& !(self->client->ps.saber[1].stylesForbidden & 1 << SS_DUAL))
			{
				//if have both sabers on, only dual style is allowed (unless specifically forbidden)
			}
			else
			{
				allowedStyles &= ~(1 << styleNum);
			}
		}
	}

	if (!allowedStyles)
	{
		return;
	}

	int saberAnimLevel = 0;
	if (!self->s.number)
	{
		saberAnimLevel = cg.saberAnimLevelPending;
		// SS_BLASTER (2026-10-15): a pending style he can't take (left over from an earlier character / map, or
		// one this saber can't use) would make the cycle stop on his current style and the key do nothing (e.g.
		// starting a map in SS_MEDIUM with only SS_MEDIUM and SS_BLASTER known): cycle from his current style
		if (saberAnimLevel <= SS_NONE || saberAnimLevel >= SS_NUM_SABER_STYLES
			|| !(allowedStyles & 1 << saberAnimLevel)
			|| !WP_SaberStyleValidForSaber(self, saberAnimLevel))
		{
			saberAnimLevel = self->client->ps.saberAnimLevel;
		}
	}
	else
	{
		saberAnimLevel = self->client->ps.saberAnimLevel;
	}
	saberAnimLevel = BG_NextSaberStyleInCycle(saberAnimLevel); // SS_BLASTER (2026-10-14): explicit cycle order
	int sanityCheck = 0;
	while (self->client->ps.saberAnimLevel != saberAnimLevel
		&& !(allowedStyles & 1 << saberAnimLevel)
		&& sanityCheck < SS_NUM_SABER_STYLES + 1)
	{
		saberAnimLevel = BG_NextSaberStyleInCycle(saberAnimLevel); // SS_BLASTER (2026-10-14)
		if (saberAnimLevel >= SS_NUM_SABER_STYLES) // SS_BLASTER (2026-10-14): past the end of the cycle
		{
			if (self->s.clientNum >= MAX_CLIENTS //not the player
				&& !G_ControlledByPlayer(self) &&
				(self->client->ps.saber[0].type == SABER_STAFF) &&
				self->client->ps.saberAnimLevel == SS_STAFF)
			{
				saberAnimLevel = SS_STAFF;
			}
			else if (self->s.clientNum >= MAX_CLIENTS //not the player
				&& !G_ControlledByPlayer(self)
				&& self->client->ps.saber[0].type == SABER_STAFF_UNSTABLE &&
				self->client->ps.saberAnimLevel == SS_STAFF)
			{
				saberAnimLevel = SS_STAFF;
			}
			else if (self->s.clientNum >= MAX_CLIENTS //not the player
				&& !G_ControlledByPlayer(self) &&
				self->client->ps.saber[0].type == SABER_STAFF_MAUL &&
				self->client->ps.saberAnimLevel == SS_STAFF)
			{
				saberAnimLevel = SS_STAFF;
			}
			else if (self->s.clientNum >= MAX_CLIENTS //not the player
				&& !G_ControlledByPlayer(self) &&
				(self->client->ps.saber[0].type == SABER_SINGLE) &&
				self->client->ps.saberAnimLevel == SS_DUAL)
			{
				saberAnimLevel = SS_DUAL;
			}
			else if (self->client->ps.saber[0].type == SABER_SINGLE_BACKHAND
				|| self->client->ps.saber[0].type == SABER_SINGLE_ASBACKHAND) //saber backhand
			{
				saberAnimLevel = SS_STAFF;
			}
			else
			{
				saberAnimLevel = SS_FAST;
			}
		}
		sanityCheck++;
	}

	if (!(allowedStyles & 1 << saberAnimLevel))
	{
		return;
	}

	WP_UseFirstValidSaberStyle(self, &saberAnimLevel);
	if (!self->s.number)
	{
		cg.saberAnimLevelPending = saberAnimLevel;

		if (!self->client->ps.saberInFlight)
		{
			if (!(self->client->ps.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK) && !PM_SaberInAttack(self->client->ps.saberMove) && self->client->ps.saberLockTime < level.time) // lets do a movement when changing styles // need better anims for this
			{
				NPC_SetAnim(self, SETANIM_TORSO, BOTH_STAND2TO1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

				if (self->s.number < MAX_CLIENTS || G_ControlledByPlayer(self)) //only player
				{
					if (self->client->ps.SaberActive())
					{
						G_Sound(self, G_SoundIndex(va("sound/weapons/saber/lowswing%d", Q_irand(1, 7))));
					}
					else
					{
						G_Sound(self, G_SoundIndex("sound/weapons/saber/saber_catch.mp3"));
					}
				}
			}
		}
	}
	else
	{
		self->client->ps.saberAnimLevel = saberAnimLevel;
	}

#ifndef FINAL_BUILD
	switch (saberAnimLevel)
	{
	case SS_FAST:
		gi.Printf(S_COLOR_BLUE"Lightsaber Combat Style: Fast\n");
		//LIGHTSABERCOMBATSTYLE_FAST
		break;
	case SS_MEDIUM:
		gi.Printf(S_COLOR_YELLOW"Lightsaber Combat Style: Medium\n");
		//LIGHTSABERCOMBATSTYLE_MEDIUM
		break;
	case SS_STRONG:
		gi.Printf(S_COLOR_RED"Lightsaber Combat Style: Strong\n");
		//LIGHTSABERCOMBATSTYLE_STRONG
		break;
	case SS_DESANN:
		gi.Printf(S_COLOR_CYAN"Lightsaber Combat Style: Desann\n");
		//LIGHTSABERCOMBATSTYLE_DESANN
		break;
	case SS_BLASTER: // SS_BLASTER (2026-10-14)
		gi.Printf(S_COLOR_MAGENTA"Lightsaber Combat Style: Blaster\n");
		break;
	case SS_TAVION:
		gi.Printf(S_COLOR_MAGENTA"Lightsaber Combat Style: Tavion\n");
		//LIGHTSABERCOMBATSTYLE_TAVION
		break;
	case SS_DUAL:
		gi.Printf(S_COLOR_MAGENTA"Lightsaber Combat Style: Dual\n");
		//LIGHTSABERCOMBATSTYLE_TAVION
		break;
	case SS_STAFF:
		gi.Printf(S_COLOR_MAGENTA"Lightsaber Combat Style: Staff\n");
		//LIGHTSABERCOMBATSTYLE_TAVION
		break;
	}
	//gi.Printf("\n");
#endif
}

qboolean G_ReleaseEntity(const gentity_t* grabber)
{
	if (grabber && grabber->client && grabber->client->ps.heldClient < ENTITYNUM_WORLD)
	{
		gentity_t* heldClient = &g_entities[grabber->client->ps.heldClient];
		grabber->client->ps.heldClient = ENTITYNUM_NONE;
		if (heldClient && heldClient->client)
		{
			heldClient->client->ps.heldByClient = ENTITYNUM_NONE;

			heldClient->owner = nullptr;
		}
		return qtrue;
	}
	return qfalse;
}

static void G_GrabEntity(gentity_t* grabber, const char* target)
{
	if (!grabber || !grabber->client)
	{
		return;
	}
	gentity_t* held_client = G_Find(nullptr, FOFS(targetname), target);
	if (held_client && held_client->client && held_client != grabber) //don't grab yourself, it's not polite
	{
		//found him
		grabber->client->ps.heldClient = held_client->s.number;
		held_client->client->ps.heldByClient = grabber->s.number;

		held_client->owner = grabber;
	}
}

static void Svcmd_ICARUS_f()
{
	Quake3Game()->Svcmd();
}

template <int32_t power>
static void Svcmd_ForceSetLevel_f()
{
	Svcmd_ForceSetLevel_f(power);
}

static void Svcmd_SetForceAll_f()
{
	for (int i = FP_HEAL; i < NUM_FORCE_POWERS; i++)
	{
		Svcmd_ForceSetLevel_f(i);
	}

	if (gi.argc() > 1)
	{
		for (int i = SS_NONE + 1; i < SS_NUM_SABER_STYLES; i++)
		{
			g_entities[0].client->ps.saberStylesKnown |= 1 << i;
		}
	}
}

static void Svcmd_ForceJump_f()
{
	if (!g_entities[0].client)
	{
		return;
	}
	const char* newVal = gi.argv(1);
	if (!VALIDSTRING(newVal))
	{
		gi.Printf("Current forceJump level is %d\n", g_entities[0].client->ps.forcePowerLevel[FP_LEVITATION]);
		gi.Printf("Usage:  setForceJump <level> (1 - 3)\n");
		return;
	}
	const int val = atoi(newVal);
	if (val > FORCE_LEVEL_0)
	{
		g_entities[0].client->ps.forcePowersKnown |= 1 << FP_LEVITATION;
	}
	else
	{
		g_entities[0].client->ps.forcePowersKnown &= ~(1 << FP_LEVITATION);
	}
	g_entities[0].client->ps.forcePowerLevel[FP_LEVITATION] = val;
	if (g_entities[0].client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_0)
	{
		g_entities[0].client->ps.forcePowerLevel[FP_LEVITATION] = FORCE_LEVEL_0;
	}
	else if (g_entities[0].client->ps.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_3)
	{
		g_entities[0].client->ps.forcePowerLevel[FP_LEVITATION] = FORCE_LEVEL_3;
	}
}

static void Svcmd_SaberThrow_f()
{
	if (!g_entities[0].client)
	{
		return;
	}
	const char* newVal = gi.argv(1);
	if (!VALIDSTRING(newVal))
	{
		gi.Printf("Current saberThrow level is %d\n", g_entities[0].client->ps.forcePowerLevel[FP_SABERTHROW]);
		gi.Printf("Usage:  setSaberThrow <level> (1 - 3)\n");
		return;
	}
	const int val = atoi(newVal);
	if (val > FORCE_LEVEL_0)
	{
		g_entities[0].client->ps.forcePowersKnown |= 1 << FP_SABERTHROW;
	}
	else
	{
		g_entities[0].client->ps.forcePowersKnown &= ~(1 << FP_SABERTHROW);
	}
	g_entities[0].client->ps.forcePowerLevel[FP_SABERTHROW] = val;
	if (g_entities[0].client->ps.forcePowerLevel[FP_SABERTHROW] < FORCE_LEVEL_0)
	{
		g_entities[0].client->ps.forcePowerLevel[FP_SABERTHROW] = FORCE_LEVEL_0;
	}
	else if (g_entities[0].client->ps.forcePowerLevel[FP_SABERTHROW] > FORCE_LEVEL_3)
	{
		g_entities[0].client->ps.forcePowerLevel[FP_SABERTHROW] = FORCE_LEVEL_3;
	}
}

static void Svcmd_ForceHeal_f()
{
	if (!g_entities[0].client)
	{
		return;
	}
	const char* newVal = gi.argv(1);
	if (!VALIDSTRING(newVal))
	{
		gi.Printf("Current forceHeal level is %d\n", g_entities[0].client->ps.forcePowerLevel[FP_HEAL]);
		gi.Printf("Usage:  forceHeal <level> (1 - 3)\n");
		return;
	}
	const int val = atoi(newVal);
	if (val > FORCE_LEVEL_0)
	{
		g_entities[0].client->ps.forcePowersKnown |= 1 << FP_HEAL;
	}
	else
	{
		g_entities[0].client->ps.forcePowersKnown &= ~(1 << FP_HEAL);
	}
	g_entities[0].client->ps.forcePowerLevel[FP_HEAL] = val;
	if (g_entities[0].client->ps.forcePowerLevel[FP_HEAL] < FORCE_LEVEL_0)
	{
		g_entities[0].client->ps.forcePowerLevel[FP_HEAL] = FORCE_LEVEL_0;
	}
	else if (g_entities[0].client->ps.forcePowerLevel[FP_HEAL] > FORCE_LEVEL_3)
	{
		g_entities[0].client->ps.forcePowerLevel[FP_HEAL] = FORCE_LEVEL_3;
	}
}

static void Svcmd_ForcePush_f()
{
	if (!g_entities[0].client)
	{
		return;
	}
	const char* newVal = gi.argv(1);
	if (!VALIDSTRING(newVal))
	{
		gi.Printf("Current forcePush level is %d\n", g_entities[0].client->ps.forcePowerLevel[FP_PUSH]);
		gi.Printf("Usage:  forcePush <level> (1 - 3)\n");
		return;
	}
	const int val = atoi(newVal);
	if (val > FORCE_LEVEL_0)
	{
		g_entities[0].client->ps.forcePowersKnown |= 1 << FP_PUSH;
	}
	else
	{
		g_entities[0].client->ps.forcePowersKnown &= ~(1 << FP_PUSH);
	}
	g_entities[0].client->ps.forcePowerLevel[FP_PUSH] = val;
	if (g_entities[0].client->ps.forcePowerLevel[FP_PUSH] < FORCE_LEVEL_0)
	{
		g_entities[0].client->ps.forcePowerLevel[FP_PUSH] = FORCE_LEVEL_0;
	}
	else if (g_entities[0].client->ps.forcePowerLevel[FP_PUSH] > FORCE_LEVEL_3)
	{
		g_entities[0].client->ps.forcePowerLevel[FP_PUSH] = FORCE_LEVEL_3;
	}
}

static void Svcmd_ForcePull_f()
{
	if (!g_entities[0].client)
	{
		return;
	}
	const char* newVal = gi.argv(1);
	if (!VALIDSTRING(newVal))
	{
		gi.Printf("Current forcePull level is %d\n", g_entities[0].client->ps.forcePowerLevel[FP_PULL]);
		gi.Printf("Usage:  forcePull <level> (1 - 3)\n");
		return;
	}
	const int val = atoi(newVal);
	if (val > FORCE_LEVEL_0)
	{
		g_entities[0].client->ps.forcePowersKnown |= 1 << FP_PULL;
	}
	else
	{
		g_entities[0].client->ps.forcePowersKnown &= ~(1 << FP_PULL);
	}
	g_entities[0].client->ps.forcePowerLevel[FP_PULL] = val;
	if (g_entities[0].client->ps.forcePowerLevel[FP_PULL] < FORCE_LEVEL_0)
	{
		g_entities[0].client->ps.forcePowerLevel[FP_PULL] = FORCE_LEVEL_0;
	}
	else if (g_entities[0].client->ps.forcePowerLevel[FP_PULL] > FORCE_LEVEL_3)
	{
		g_entities[0].client->ps.forcePowerLevel[FP_PULL] = FORCE_LEVEL_3;
	}
}

static void Svcmd_ForceSpeed_f()
{
	if (!g_entities[0].client)
	{
		return;
	}
	const char* newVal = gi.argv(1);
	if (!VALIDSTRING(newVal))
	{
		gi.Printf("Current forceSpeed level is %d\n", g_entities[0].client->ps.forcePowerLevel[FP_SPEED]);
		gi.Printf("Usage:  forceSpeed <level> (1 - 3)\n");
		return;
	}
	const int val = atoi(newVal);
	if (val > FORCE_LEVEL_0)
	{
		g_entities[0].client->ps.forcePowersKnown |= 1 << FP_SPEED;
	}
	else
	{
		g_entities[0].client->ps.forcePowersKnown &= ~(1 << FP_SPEED);
	}
	g_entities[0].client->ps.forcePowerLevel[FP_SPEED] = val;
	if (g_entities[0].client->ps.forcePowerLevel[FP_SPEED] < FORCE_LEVEL_0)
	{
		g_entities[0].client->ps.forcePowerLevel[FP_SPEED] = FORCE_LEVEL_0;
	}
	else if (g_entities[0].client->ps.forcePowerLevel[FP_SPEED] > FORCE_LEVEL_3)
	{
		g_entities[0].client->ps.forcePowerLevel[FP_SPEED] = FORCE_LEVEL_3;
	}
}

static void Svcmd_ForceMindTrick_f()
{
	if (!g_entities[0].client)
	{
		return;
	}
	const char* newVal = gi.argv(1);
	if (!VALIDSTRING(newVal))
	{
		gi.Printf("Current mindTrick level is %d\n", g_entities[0].client->ps.forcePowerLevel[FP_TELEPATHY]);
		gi.Printf("Usage:  mindTrick <level> (1 - 3)\n");
		return;
	}
	const int val = atoi(newVal);
	if (val > FORCE_LEVEL_0)
	{
		g_entities[0].client->ps.forcePowersKnown |= 1 << FP_TELEPATHY;
	}
	else
	{
		g_entities[0].client->ps.forcePowersKnown &= ~(1 << FP_TELEPATHY);
	}
	g_entities[0].client->ps.forcePowerLevel[FP_TELEPATHY] = val;
	if (g_entities[0].client->ps.forcePowerLevel[FP_TELEPATHY] < FORCE_LEVEL_0)
	{
		g_entities[0].client->ps.forcePowerLevel[FP_TELEPATHY] = FORCE_LEVEL_0;
	}
	else if (g_entities[0].client->ps.forcePowerLevel[FP_TELEPATHY] > FORCE_LEVEL_4)
	{
		g_entities[0].client->ps.forcePowerLevel[FP_TELEPATHY] = FORCE_LEVEL_4;
	}
}

static void Svcmd_SaberDefense_f()
{
	if (!g_entities[0].client)
	{
		return;
	}
	const char* newVal = gi.argv(1);
	if (!VALIDSTRING(newVal))
	{
		gi.Printf("Current saberDefense level is %d\n", g_entities[0].client->ps.forcePowerLevel[FP_SABER_DEFENSE]);
		gi.Printf("Usage:  saberDefense <level> (1 - 3)\n");
		return;
	}
	const int val = atoi(newVal);
	if (val > FORCE_LEVEL_0)
	{
		g_entities[0].client->ps.forcePowersKnown |= 1 << FP_SABER_DEFENSE;
	}
	else
	{
		g_entities[0].client->ps.forcePowersKnown &= ~(1 << FP_SABER_DEFENSE);
	}
	g_entities[0].client->ps.forcePowerLevel[FP_SABER_DEFENSE] = val;
	if (g_entities[0].client->ps.forcePowerLevel[FP_SABER_DEFENSE] < FORCE_LEVEL_0)
	{
		g_entities[0].client->ps.forcePowerLevel[FP_SABER_DEFENSE] = FORCE_LEVEL_0;
	}
	else if (g_entities[0].client->ps.forcePowerLevel[FP_SABER_DEFENSE] > FORCE_LEVEL_3)
	{
		g_entities[0].client->ps.forcePowerLevel[FP_SABER_DEFENSE] = FORCE_LEVEL_3;
	}
}

static void Svcmd_SaberOffense_f()
{
	if (!g_entities[0].client)
	{
		return;
	}
	const char* newVal = gi.argv(1);
	if (!VALIDSTRING(newVal))
	{
		gi.Printf("Current saberOffense level is %d\n", g_entities[0].client->ps.forcePowerLevel[FP_SABER_OFFENSE]);
		gi.Printf("Usage:  saberOffense <level> (1 - 3)\n");
		return;
	}
	const int val = atoi(newVal);
	if (val > FORCE_LEVEL_0)
	{
		g_entities[0].client->ps.forcePowersKnown |= 1 << FP_SABER_OFFENSE;
	}
	else
	{
		g_entities[0].client->ps.forcePowersKnown &= ~(1 << FP_SABER_OFFENSE);
	}
	g_entities[0].client->ps.forcePowerLevel[FP_SABER_OFFENSE] = val;
	if (g_entities[0].client->ps.forcePowerLevel[FP_SABER_OFFENSE] < FORCE_LEVEL_0)
	{
		g_entities[0].client->ps.forcePowerLevel[FP_SABER_OFFENSE] = FORCE_LEVEL_0;
	}
	else if (g_entities[0].client->ps.forcePowerLevel[FP_SABER_OFFENSE] > SS_STAFF) // SS_BLASTER (2026-10-14): keep the old bound
	{
		g_entities[0].client->ps.forcePowerLevel[FP_SABER_OFFENSE] = SS_STAFF;
	}
}

static void Svcmd_ForceStasis_f()
{
	if (!g_entities[0].client)
	{
		return;
	}
	const char* newVal = gi.argv(1);
	if (!VALIDSTRING(newVal))
	{
		gi.Printf("Current ForceStasis level is %d\n", g_entities[0].client->ps.forcePowerLevel[FP_STASIS]);
		gi.Printf("Usage:  ForceStasis <level> (1 - 3)\n");
		return;
	}
	const int val = atoi(newVal);
	if (val > FORCE_LEVEL_0)
	{
		g_entities[0].client->ps.forcePowersKnown |= 1 << FP_STASIS;
	}
	else
	{
		g_entities[0].client->ps.forcePowersKnown &= ~(1 << FP_STASIS);
	}
	g_entities[0].client->ps.forcePowerLevel[FP_STASIS] = val;
	if (g_entities[0].client->ps.forcePowerLevel[FP_STASIS] < FORCE_LEVEL_0)
	{
		g_entities[0].client->ps.forcePowerLevel[FP_STASIS] = FORCE_LEVEL_0;
	}
	else if (g_entities[0].client->ps.forcePowerLevel[FP_STASIS] > FORCE_LEVEL_3)
	{
		g_entities[0].client->ps.forcePowerLevel[FP_STASIS] = FORCE_LEVEL_3;
	}
}

static void Svcmd_ForceStrike_f()
{
	if (!g_entities[0].client)
	{
		return;
	}
	const char* newVal = gi.argv(1);
	if (!VALIDSTRING(newVal))
	{
		gi.Printf("Current ForceStrike level is %d\n", g_entities[0].client->ps.forcePowerLevel[FP_LIGHTNING_STRIKE]);
		gi.Printf("Usage:  ForceStrike <level> (1 - 3)\n");
		return;
	}
	const int val = atoi(newVal);
	if (val > FORCE_LEVEL_0)
	{
		g_entities[0].client->ps.forcePowersKnown |= 1 << FP_LIGHTNING_STRIKE;
	}
	else
	{
		g_entities[0].client->ps.forcePowersKnown &= ~(1 << FP_LIGHTNING_STRIKE);
	}
	g_entities[0].client->ps.forcePowerLevel[FP_LIGHTNING_STRIKE] = val;
	if (g_entities[0].client->ps.forcePowerLevel[FP_LIGHTNING_STRIKE] < FORCE_LEVEL_0)
	{
		g_entities[0].client->ps.forcePowerLevel[FP_LIGHTNING_STRIKE] = FORCE_LEVEL_0;
	}
	else if (g_entities[0].client->ps.forcePowerLevel[FP_LIGHTNING_STRIKE] > FORCE_LEVEL_3)
	{
		g_entities[0].client->ps.forcePowerLevel[FP_LIGHTNING_STRIKE] = FORCE_LEVEL_3;
	}
}

static void Svcmd_ForceBlast_f()
{
	if (!g_entities[0].client)
	{
		return;
	}
	const char* newVal = gi.argv(1);
	if (!VALIDSTRING(newVal))
	{
		gi.Printf("Current ForceBlast level is %d\n", g_entities[0].client->ps.forcePowerLevel[FP_BLAST]);
		gi.Printf("Usage:  ForceBlast <level> (1 - 3)\n");
		return;
	}
	const int val = atoi(newVal);
	if (val > FORCE_LEVEL_0)
	{
		g_entities[0].client->ps.forcePowersKnown |= 1 << FP_BLAST;
	}
	else
	{
		g_entities[0].client->ps.forcePowersKnown &= ~(1 << FP_BLAST);
	}
	g_entities[0].client->ps.forcePowerLevel[FP_BLAST] = val;
	if (g_entities[0].client->ps.forcePowerLevel[FP_BLAST] < FORCE_LEVEL_0)
	{
		g_entities[0].client->ps.forcePowerLevel[FP_BLAST] = FORCE_LEVEL_0;
	}
	else if (g_entities[0].client->ps.forcePowerLevel[FP_BLAST] > FORCE_LEVEL_3)
	{
		g_entities[0].client->ps.forcePowerLevel[FP_BLAST] = FORCE_LEVEL_3;
	}
}

static void Svcmd_ForceBlinding_f()
{
	if (!g_entities[0].client)
	{
		return;
	}
	const char* newVal = gi.argv(1);
	if (!VALIDSTRING(newVal))
	{
		gi.Printf("Current ForceBlast level is %d\n", g_entities[0].client->ps.forcePowerLevel[FP_BLINDING]);
		gi.Printf("Usage:  ForceBlast <level> (1 - 3)\n");
		return;
	}
	const int val = atoi(newVal);
	if (val > FORCE_LEVEL_0)
	{
		g_entities[0].client->ps.forcePowersKnown |= 1 << FP_BLINDING;
	}
	else
	{
		g_entities[0].client->ps.forcePowersKnown &= ~(1 << FP_BLINDING);
	}
	g_entities[0].client->ps.forcePowerLevel[FP_BLINDING] = val;
	if (g_entities[0].client->ps.forcePowerLevel[FP_BLINDING] < FORCE_LEVEL_0)
	{
		g_entities[0].client->ps.forcePowerLevel[FP_BLINDING] = FORCE_LEVEL_0;
	}
	else if (g_entities[0].client->ps.forcePowerLevel[FP_BLINDING] > FORCE_LEVEL_3)
	{
		g_entities[0].client->ps.forcePowerLevel[FP_BLINDING] = FORCE_LEVEL_3;
	}
}

static void Svcmd_ForceRepulse_f()
{
	if (!g_entities[0].client)
	{
		return;
	}
	const char* newVal = gi.argv(1);
	if (!VALIDSTRING(newVal))
	{
		gi.Printf("Current Repulse level is %d\n", g_entities[0].client->ps.forcePowerLevel[FP_REPULSE]);
		gi.Printf("Usage:  ForceRepulse <level> (1 - 3)\n");
		return;
	}
	const int val = atoi(newVal);
	if (val > FORCE_LEVEL_0)
	{
		g_entities[0].client->ps.forcePowersKnown |= 1 << FP_REPULSE;
	}
	else
	{
		g_entities[0].client->ps.forcePowersKnown &= ~(1 << FP_REPULSE);
	}
	g_entities[0].client->ps.forcePowerLevel[FP_REPULSE] = val;
	if (g_entities[0].client->ps.forcePowerLevel[FP_REPULSE] < FORCE_LEVEL_0)
	{
		g_entities[0].client->ps.forcePowerLevel[FP_REPULSE] = FORCE_LEVEL_0;
	}
	else if (g_entities[0].client->ps.forcePowerLevel[FP_REPULSE] > FORCE_LEVEL_3)
	{
		g_entities[0].client->ps.forcePowerLevel[FP_REPULSE] = FORCE_LEVEL_3;
	}
}

static void Svcmd_ForceDarkStasis_f()
{
	if (!g_entities[0].client)
	{
		return;
	}
	const char* newVal = gi.argv(1);
	if (!VALIDSTRING(newVal))
	{
		gi.Printf("Current Dark Stasis level is %d\n", g_entities[0].client->ps.forcePowerLevel[FP_DARK_STASIS]);
		gi.Printf("Usage:  ForceDarkStasis <level> (1 - 3)\n");
		return;
	}
	const int val = atoi(newVal);
	if (val > FORCE_LEVEL_0)
	{
		g_entities[0].client->ps.forcePowersKnown |= 1 << FP_DARK_STASIS;
	}
	else
	{
		g_entities[0].client->ps.forcePowersKnown &= ~(1 << FP_DARK_STASIS);
	}
	g_entities[0].client->ps.forcePowerLevel[FP_DARK_STASIS] = val;
	if (g_entities[0].client->ps.forcePowerLevel[FP_DARK_STASIS] < FORCE_LEVEL_0)
	{
		g_entities[0].client->ps.forcePowerLevel[FP_DARK_STASIS] = FORCE_LEVEL_0;
	}
	else if (g_entities[0].client->ps.forcePowerLevel[FP_DARK_STASIS] > FORCE_LEVEL_3)
	{
		g_entities[0].client->ps.forcePowerLevel[FP_DARK_STASIS] = FORCE_LEVEL_3;
	}
}

static void Svcmd_GiveForceAll_f()
{
	Svcmd_ForceJump_f();
	Svcmd_SaberThrow_f();
	Svcmd_ForceHeal_f();
	Svcmd_ForcePush_f();
	Svcmd_ForcePull_f();
	Svcmd_ForceSpeed_f();
	Svcmd_ForceMindTrick_f();
	Svcmd_ForceStasis_f();
	Svcmd_ForceStrike_f();
	Svcmd_ForceBlast_f();
	Svcmd_ForceBlinding_f();
	Svcmd_ForceRepulse_f();
	Svcmd_ForceDarkStasis_f();
	Svcmd_ForceSetLevel_f(FP_PROJECTION);
	Svcmd_SaberDefense_f();
	Svcmd_SaberOffense_f();
	Svcmd_ForceSetLevel_f(FP_ABSORB);
	Svcmd_ForceSetLevel_f(FP_SEE);

	if (gi.argc() > 1)
	{
		for (int i = SS_NONE + 1; i < SS_NUM_SABER_STYLES; i++)
		{
			g_entities[0].client->ps.saberStylesKnown |= 1 << i;
		}
	}
}

static void Svcmd_SetSaberAll_f()
{
	Svcmd_ForceSetLevel_f(FP_SABERTHROW);
	Svcmd_ForceSetLevel_f(FP_SABER_DEFENSE);
	Svcmd_ForceSetLevel_f(FP_SABER_OFFENSE);
	for (int i = SS_NONE + 1; i < SS_NUM_SABER_STYLES; i++)
	{
		g_entities[0].client->ps.saberStylesKnown |= 1 << i;
	}
}

static void Svcmd_Scale_f()
{
	if (gi.argc() == 1)
	{
		gi.Printf(S_COLOR_RED "USAGE: scale <30-150>" S_COLOR_WHITE "\n");
	}
	else if (gi.argc() == 2)
	{
		// Whole numbers only, checked without exceptions (item 355: was std::stoi inside a catch-all).
		const char* arg = gi.argv(1);
		char* end = nullptr;
		const long value = strtol(arg, &end, 10);

		if (end == arg || *end != '\0')
		{
			gi.Printf(S_COLOR_RED "ERROR: Scale must be a whole number between 30 and 150. You put %s." S_COLOR_WHITE "\n", arg);
		}
		else if (value < 30 || value > 150)
		{
			gi.Printf(S_COLOR_RED "ERROR: Scale must be between 30 and 150. You put %ld." S_COLOR_WHITE "\n", value);
		}
		else if (player)
		{
			player->s.modelScale[0] = player->s.modelScale[1] = player->s.modelScale[2] = static_cast<float>(value) / 100.0f;
		}
	}
}

static void Svcmd_RunScript_f()
{
	const char* cmd2 = gi.argv(1);

	if (cmd2 && cmd2[0])
	{
		const char* cmd3 = gi.argv(2);
		if (cmd3 && cmd3[0])
		{
			const gentity_t* found = nullptr;
			if ((found = G_Find(nullptr, FOFS(targetname), cmd2)) != nullptr)
			{
				Quake3Game()->RunScript(found, cmd3);
			}
			else
			{
				//can't find cmd2
				gi.Printf(S_COLOR_RED "runscript: can't find targetname %s\n", cmd2);
			}
		}
		else
		{
			Quake3Game()->RunScript(&g_entities[0], cmd2);
		}
	}
	else
	{
		gi.Printf(S_COLOR_RED "usage: runscript <ent targetname> scriptname\n");
	}
}

static void Svcmd_Weather_f(void)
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

static void Svcmd_PlayerTeam_f()
{
	const char* cmd2 = gi.argv(1);

	if (!*cmd2 || !cmd2[0])
	{
		gi.Printf(S_COLOR_RED "'playerteam' - change player team, requires a team name!\n");
		gi.Printf(S_COLOR_RED "Current team is: %s\n", GetStringForID(TeamTable, g_entities[0].client->playerTeam));
		gi.Printf(S_COLOR_RED "Valid team names are:\n");
		for (int n = TEAM_FREE + 1; n < TEAM_NUM_TEAMS; n++)
		{
			gi.Printf(S_COLOR_RED "%s\n", GetStringForID(TeamTable, n));
		}
	}
	else
	{
		const auto team = static_cast<team_t>(GetIDForString(TeamTable, cmd2));
		if (team == static_cast<team_t>(-1))
		{
			gi.Printf(S_COLOR_RED "'playerteam' unrecognized team name %s!\n", cmd2);
			gi.Printf(S_COLOR_RED "Current team is: %s\n", GetStringForID(TeamTable, g_entities[0].client->playerTeam));
			gi.Printf(S_COLOR_RED "Valid team names are:\n");
			for (int n = TEAM_FREE; n < TEAM_NUM_TEAMS; n++)
			{
				gi.Printf(S_COLOR_RED "%s\n", GetStringForID(TeamTable, n));
			}
		}
		else
		{
			g_entities[0].client->playerTeam = team;
			//FIXME: convert Imperial, Malon, Hirogen and Klingon to Scavenger?
		}
	}
}

static void Svcmd_Control_f()
{
	const char* cmd2 = gi.argv(1);
	if (!*cmd2 || !cmd2[0])
	{
		if (!G_ClearViewEntity(&g_entities[0]))
		{
			gi.Printf(S_COLOR_RED "control <NPC_targetname>\n", cmd2);
		}
	}
	else
	{
		Q3_SetViewEntity(0, cmd2);
	}
}

static void Svcmd_Grab_f()
{
	const char* cmd2 = gi.argv(1);
	if (!*cmd2 || !cmd2[0])
	{
		if (!G_ReleaseEntity(&g_entities[0]))
		{
			gi.Printf(S_COLOR_RED "grab <NPC_targetname>\n", cmd2);
		}
	}
	else
	{
		G_GrabEntity(&g_entities[0], cmd2);
	}
}

static void Svcmd_Knockdown_f()
{
	if (g_entities[0].s.groundEntityNum == ENTITYNUM_NONE)
	{
	}
	else
	{
		G_Knockdown(&g_entities[0], &g_entities[0], vec3_origin, 300, qtrue);
	}
}

static void Svcmd_PlayerModel_f()
{
	if (g_entities[0].s.groundEntityNum == ENTITYNUM_NONE && PM_InLedgeMove(g_entities[0].client->ps.legsAnim))
	{
		g_entities[0].client->ps.pm_flags &= ~PMF_STUCK_TO_WALL;
		g_entities[0].client->ps.legsAnimTimer = 0;
		g_entities[0].client->ps.torsoAnimTimer = 0;

		if (gi.argc() == 1)
		{
			gi.Printf(
				S_COLOR_RED
				"USAGE: playerModel <NPC Name>\n       playerModel <g2model> <skinhead> <skintorso> <skinlower>\n       playerModel player (builds player from customized menu settings)"
				S_COLOR_WHITE "\n");
			gi.Printf("playerModel = %s ", va("%s %s %s %s\n", g_char_model->string, g_char_skin_head->string,
				g_char_skin_torso->string, g_char_skin_legs->string));
		}
		else if (gi.argc() == 2)
		{
			G_ChangePlayerModelAndSabers(&g_entities[0], gi.argv(1)); // (the old sabers out, a lit one lit again, MD 2026-11-19)
		}
		else if (gi.argc() == 5)
		{
			gi.cvar_set("g_char_model", gi.argv(1));
			gi.cvar_set("g_char_skin_head", gi.argv(2));
			gi.cvar_set("g_char_skin_torso", gi.argv(3));
			gi.cvar_set("g_char_skin_legs", gi.argv(4));
			G_InitPlayerFromCvars(&g_entities[0]);
		}
	}
	else if (g_entities[0].client->ps.powerups[PW_GALAK_SHIELD])
	{
		RemoveBarrier(&g_entities[0]);

		if (gi.argc() == 1)
		{
			gi.Printf(
				S_COLOR_RED
				"USAGE: playerModel <NPC Name>\n       playerModel <g2model> <skinhead> <skintorso> <skinlower>\n       playerModel player (builds player from customized menu settings)"
				S_COLOR_WHITE "\n");
			gi.Printf("playerModel = %s ", va("%s %s %s %s\n", g_char_model->string, g_char_skin_head->string,
				g_char_skin_torso->string, g_char_skin_legs->string));
		}
		else if (gi.argc() == 2)
		{
			G_ChangePlayerModelAndSabers(&g_entities[0], gi.argv(1)); // (the old sabers out, a lit one lit again, MD 2026-11-19)
		}
		else if (gi.argc() == 5)
		{
			gi.cvar_set("g_char_model", gi.argv(1));
			gi.cvar_set("g_char_skin_head", gi.argv(2));
			gi.cvar_set("g_char_skin_torso", gi.argv(3));
			gi.cvar_set("g_char_skin_legs", gi.argv(4));
			G_InitPlayerFromCvars(&g_entities[0]);
		}
	}
	else
	{
		if (gi.argc() == 1)
		{
			gi.Printf(
				S_COLOR_RED
				"USAGE: playerModel <NPC Name>\n       playerModel <g2model> <skinhead> <skintorso> <skinlower>\n       playerModel player (builds player from customized menu settings)"
				S_COLOR_WHITE "\n");
			gi.Printf("playerModel = %s ", va("%s %s %s %s\n", g_char_model->string, g_char_skin_head->string,
				g_char_skin_torso->string, g_char_skin_legs->string));
		}
		else if (gi.argc() == 2)
		{
			G_ChangePlayerModelAndSabers(&g_entities[0], gi.argv(1)); // (the old sabers out, a lit one lit again, MD 2026-11-19)
		}
		else if (gi.argc() == 5)
		{
			gi.cvar_set("g_char_model", gi.argv(1));
			gi.cvar_set("g_char_skin_head", gi.argv(2));
			gi.cvar_set("g_char_skin_torso", gi.argv(3));
			gi.cvar_set("g_char_skin_legs", gi.argv(4));
			G_InitPlayerFromCvars(&g_entities[0]);
		}
	}
}

static void Svcmd_PlayerTint_f()
{
	if (gi.argc() == 4)
	{
		g_entities[0].client->renderInfo.customRGBA[0] = atoi(gi.argv(1));
		g_entities[0].client->renderInfo.customRGBA[1] = atoi(gi.argv(2));
		g_entities[0].client->renderInfo.customRGBA[2] = atoi(gi.argv(3));
		gi.cvar_set("g_char_color_red", gi.argv(1));
		gi.cvar_set("g_char_color_green", gi.argv(2));
		gi.cvar_set("g_char_color_blue", gi.argv(3));
	}
	else
	{
		gi.Printf(S_COLOR_RED "USAGE: playerTint <red 0 - 255> <green 0 - 255> <blue 0 - 255>\n");
		gi.Printf("playerTint = %s\n", va("%d %d %d", g_char_color_red->integer, g_char_color_green->integer,
			g_char_color_blue->integer));
	}
}

static void Svcmd_IKnowKungfu_f()
{
	G_SetWeapon(&g_entities[0], WP_MELEE);
	for (int i = FP_FIRST; i < NUM_FORCE_POWERS; i++)
	{
		g_entities[0].client->ps.forcePowersKnown |= 1 << i;
		if (i == FP_TELEPATHY)
		{
			g_entities[0].client->ps.forcePowerLevel[i] = FORCE_LEVEL_4;
		}
		else
		{
			g_entities[0].client->ps.forcePowerLevel[i] = FORCE_LEVEL_3;
		}
	}
}

static void Svcmd_Secrets_f()
{
	const gentity_t* pl = &g_entities[0];
	if (pl->client->sess.missionStats.totalSecrets < 1)
	{
		gi.Printf("There are" S_COLOR_RED " NO " S_COLOR_WHITE "secrets on this map!\n");
	}
	else if (pl->client->sess.missionStats.secretsFound == pl->client->sess.missionStats.totalSecrets)
	{
		gi.Printf("You've found all " S_COLOR_GREEN "%i" S_COLOR_WHITE " secrets on this map!\n",
			pl->client->sess.missionStats.secretsFound);
	}
	else
	{
		gi.Printf(
			"You've found " S_COLOR_GREEN "%i" S_COLOR_WHITE " out of " S_COLOR_GREEN "%i" S_COLOR_WHITE " secrets!\n",
			pl->client->sess.missionStats.secretsFound, pl->client->sess.missionStats.totalSecrets);
	}
}

// PADAWAN - g_spskill 0 + cg_crosshairForceHint 1 + handicap 100
// JEDI - g_spskill 1 + cg_crosshairForceHint 1 + handicap 100
// JEDI KNIGHT - g_spskill 2 + cg_crosshairForceHint 0 + handicap 100
// JEDI MASTER - g_spskill 2 + cg_crosshairForceHint 0 + handicap 50

extern cvar_t* g_spskill;

static void Svcmd_Difficulty_f()
{
	if (gi.argc() == 1)
	{
		if (g_spskill->integer == 0)
		{
			gi.Printf(S_COLOR_GREEN "Current Difficulty: Padawan" S_COLOR_WHITE "\n");
		}
		else if (g_spskill->integer == 1)
		{
			gi.Printf(S_COLOR_GREEN "Current Difficulty: Jedi" S_COLOR_WHITE "\n");
		}
		else if (g_spskill->integer == 2)
		{
			const int crosshairHint = gi.Cvar_VariableIntegerValue("cg_crosshairForceHint");
			const int handicap = gi.Cvar_VariableIntegerValue("handicap");
			if (handicap == 100 && crosshairHint == 0)
			{
				gi.Printf(S_COLOR_GREEN "Current Difficulty: Jedi Knight" S_COLOR_WHITE "\n");
			}
			else if (handicap == 50 && crosshairHint == 0)
			{
				gi.Printf(S_COLOR_GREEN "Current Difficulty: Jedi Master" S_COLOR_WHITE "\n");
			}
			else
			{
				gi.Printf(S_COLOR_GREEN "Current Difficulty: Jedi Knight (Custom)" S_COLOR_WHITE "\n");
				gi.Printf(S_COLOR_GREEN "Crosshair Force Hint: %i" S_COLOR_WHITE "\n", crosshairHint != 0 ? 1 : 0);
				gi.Printf(S_COLOR_GREEN "Handicap: %i" S_COLOR_WHITE "\n", handicap);
			}
		}
		else
		{
			gi.Printf(
				S_COLOR_RED "Invalid difficulty cvar set! g_spskill (%i) [0-2] is valid range only" S_COLOR_WHITE "\n",
				g_spskill->integer);
		}
	}
}

constexpr auto CMD_NONE = 0x00000000u;
constexpr auto CMD_CHEAT = 0x00000001u;
constexpr auto CMD_ALIVE = 0x00000002u;

using svcmd_t = struct svcmd_s
{
	const char* name;
	void (*func)();
	uint32_t flags;
};
#else
qboolean StringIsInteger(const char* s);
/*
===================
ClientForString
===================
*/
static gclient_t* ClientForString(const char* s)
{
	gclient_t* cl = NULL;
	int idnum = 0;
	char cleanInput[MAX_STRING_CHARS] = { 0 };

	// numeric values could be slot numbers
	if (StringIsInteger(s))
	{
		idnum = atoi(s);
		if (idnum >= 0 && idnum < level.maxclients)
		{
			cl = &level.clients[idnum];
			if (cl->pers.connected == CON_CONNECTED)
			{
				return cl;
			}
		}
	}

	Q_strncpyz(cleanInput, s, sizeof cleanInput);
	Q_StripColor(cleanInput);

	// check for a name match
	for (idnum = 0, cl = level.clients; idnum < level.maxclients; idnum++, cl++)
	{
		if (cl->pers.connected != CON_CONNECTED)
		{
			continue;
		}
		if (!Q_stricmp(cl->pers.netname_nocolor, cleanInput))
		{
			return cl;
		}
	}

	trap->Print("User %s is not on the server\n", s);
	return NULL;
}

/*
===================
Svcmd_ForceTeam_f

forceteam <player> <team>
===================
*/
static void Svcmd_ForceTeam_f(void)
{
	char str[MAX_TOKEN_CHARS] = { 0 };

	if (trap->Argc() < 3)
	{
		trap->Print("Usage: forceteam <player> <team>\n");
		return;
	}

	// find the player
	trap->Argv(1, str, sizeof str);
	const gclient_t* cl = ClientForString(str);
	if (!cl)
	{
		return;
	}

	// set the team
	trap->Argv(2, str, sizeof str);
	SetTeam(&g_entities[cl - level.clients], str);
}

static void Svcmd_Say_f(void)
{
	// don't let text be too long for malicious reasons
	char text[MAX_SAY_TEXT] = { 0 };

	if (trap->Argc() < 2)
		return;

	char* p = ConcatArgs(1);

	if (strlen(p) >= MAX_SAY_TEXT)
	{
		p[MAX_SAY_TEXT - 1] = '\0';
		G_SecurityLogPrintf("Cmd_Say_f from -1 (server) has been truncated: %s\n", p);
	}

	Q_strncpyz(text, p, sizeof text);
	Q_strstrip(text, "\n\r", "  ");

	trap->SendServerCommand(-1, va("print \"server: %s\n\"", text));
}

// ---------------------------------------------------------------------------------------------------------------
// Admin bans, mutes and login locks (2026-11-18, DH; after Jedi Knight Galaxies' jkg_bans.cpp and its hammer bans).
// One list, saved to g_adminListFile ("adminbans.txt" in the mod folder) at every change, so it is kept over map
// changes and server restarts:
//   B = ban (that IP can't connect), M = mute (his chat and voice commands are dropped), L = admin login locked.
// An IP may have '*' parts (192.168.*.*). The end is a real time (seconds since 1970), 0 = permanent.
// Wrong admin passwords: g_adminLockFails of them within 10 minutes lock that IP out of admin login for
// g_adminLockTime minutes. The counts are kept for this map; the lock goes in the list.
// Commands: g_cmds.c (Adminban, Adminmute...) and the rcon ones below (adminban, adminunban, adminbanlist,
// adminmute, adminunmute).
// ---------------------------------------------------------------------------------------------------------------
#define ADMINLIST_MAX		256

typedef struct
{
	int id;
	char type; // 'B', 'M' or 'L'
	unsigned char ip[4];
	unsigned char mask; // bit n set: part n must match (a '*' part has it clear)
	int expire; // time(NULL) when it ends, 0 = never
	char reason[ADMINLIST_REASON];
} adminListEntry_t;

static adminListEntry_t adminList[ADMINLIST_MAX];
static int adminListCount;
static int adminListNextId = 1;
static qboolean adminListLoaded;

#define ADMIN_FAIL_SLOTS	64
#define ADMIN_FAIL_WINDOW	600 // seconds

typedef struct
{
	unsigned char ip[4];
	int fails;
	int first; // time(NULL) of the first wrong password in this window
} adminFail_t;

static adminFail_t adminFails[ADMIN_FAIL_SLOTS];

static int AL_Now(void)
{
	return (int)time(NULL);
}

static const char* AL_File(void)
{
	return g_adminListFile.string[0] ? g_adminListFile.string : "adminbans.txt";
}

// "a.b.c.d" (a ":port" after it is ignored), '*' for any number in a part
static qboolean AL_ParseIP(const char* s, unsigned char* ip, unsigned char* mask)
{
	int part = 0;

	ip[0] = ip[1] = ip[2] = ip[3] = 0;
	*mask = 0;
	if (!s || !s[0])
	{
		return qfalse;
	}
	for (part = 0; part < 4; part++)
	{
		if (*s == '*')
		{
			s++;
		}
		else
		{
			int v = 0, digits = 0;
			while (*s >= '0' && *s <= '9' && digits < 4)
			{
				v = v * 10 + (*s - '0');
				s++;
				digits++;
			}
			if (!digits || v > 255)
			{
				return qfalse;
			}
			ip[part] = (unsigned char)v;
			*mask |= (unsigned char)(1 << part);
		}
		if (part < 3)
		{
			if (*s != '.')
			{
				return qfalse;
			}
			s++;
		}
	}
	return !*s || *s == ':' ? qtrue : qfalse;
}

static const char* AL_IPString(const adminListEntry_t* e)
{
	static char buf[32];
	int i = 0;

	buf[0] = 0;
	for (i = 0; i < 4; i++)
	{
		char part[8] = { 0 };
		if (e->mask & 1 << i)
		{
			Com_sprintf(part, sizeof part, "%s%i", i ? "." : "", e->ip[i]);
		}
		else
		{
			Com_sprintf(part, sizeof part, "%s*", i ? "." : "");
		}
		Q_strcat(buf, sizeof buf, part);
	}
	return buf;
}

// "2 days 3 hours", "1 hour 5 minutes", "12 minutes", "permanent"
const char* G_AdminTimeText(const int seconds)
{
	static char buf[64];
	const int days = seconds / 86400, hours = seconds % 86400 / 3600, minutes = seconds % 3600 / 60;

	if (seconds <= 0)
	{
		Q_strncpyz(buf, "permanent", sizeof buf);
	}
	else if (days)
	{
		Com_sprintf(buf, sizeof buf, "%i day%s %i hour%s", days, days == 1 ? "" : "s", hours, hours == 1 ? "" : "s");
	}
	else if (hours)
	{
		Com_sprintf(buf, sizeof buf, "%i hour%s %i minute%s", hours, hours == 1 ? "" : "s", minutes, minutes == 1 ? "" : "s");
	}
	else if (minutes)
	{
		Com_sprintf(buf, sizeof buf, "%i minute%s", minutes, minutes == 1 ? "" : "s");
	}
	else
	{
		Com_sprintf(buf, sizeof buf, "%i second%s", seconds, seconds == 1 ? "" : "s");
	}
	return buf;
}

// "30m", "2h", "7d", "1w", a plain number = minutes, "0" / "perm" = permanent (0). -1 = not a time, -2 = empty
int G_AdminParseDuration(const char* s)
{
	int n = 0, digits = 0;

	if (!s || !s[0])
	{
		return -2;
	}
	if (!Q_stricmp(s, "perm") || !Q_stricmp(s, "permanent") || !Q_stricmp(s, "forever"))
	{
		return 0;
	}
	while (*s >= '0' && *s <= '9' && digits < 6)
	{
		n = n * 10 + (*s - '0');
		s++;
		digits++;
	}
	if (!digits)
	{
		return -1;
	}
	switch (*s >= 'A' && *s <= 'Z' ? *s + ('a' - 'A') : *s)
	{
	case 0:
	case 'm':
		return n * 60;
	case 's':
		return n;
	case 'h':
		return n * 3600;
	case 'd':
		return n * 86400;
	case 'w':
		return n * 604800;
	default:
		return -1;
	}
}

static void AL_Save(void)
{
	fileHandle_t f = 0;
	int i = 0;

	trap->FS_Open(AL_File(), &f, FS_WRITE);
	if (!f)
	{
		Com_Printf(S_COLOR_YELLOW "Admin list: can't write %s\n", AL_File());
		return;
	}
	for (i = 0; i < adminListCount; i++)
	{
		const adminListEntry_t* e = &adminList[i];
		const char* line = va("%c %i %s %i %s\n", e->type, e->id, AL_IPString(e), e->expire, e->reason[0] ? e->reason : "-");
		trap->FS_Write(line, (int)strlen(line), f);
	}
	trap->FS_Close(f);
}

static void AL_Load(void)
{
	static char buf[ADMINLIST_MAX * 128];
	fileHandle_t f = 0;
	char* p = NULL;
	int len = 0;

	adminListLoaded = qtrue;
	adminListCount = 0;
	adminListNextId = 1;
	len = trap->FS_Open(AL_File(), &f, FS_READ);
	if (!f)
	{
		return; // no list yet
	}
	if (len <= 0 || len >= (int)sizeof buf)
	{
		trap->FS_Close(f);
		return;
	}
	trap->FS_Read(buf, len, f);
	trap->FS_Close(f);
	buf[len] = 0;

	p = buf;
	while (*p && adminListCount < ADMINLIST_MAX)
	{
		char* end = p;
		char type = 0, ipstr[32] = { 0 };
		int id = 0, expire = 0, used = 0;

		while (*end && *end != '\n' && *end != '\r')
		{
			end++;
		}
		{
			const char next = *end;
			*end = 0;
			if (sscanf(p, "%c %i %31s %i %n", &type, &id, ipstr, &expire, &used) >= 4
				&& (type == 'B' || type == 'M' || type == 'L') && id > 0)
			{
				adminListEntry_t* e = &adminList[adminListCount];
				if (AL_ParseIP(ipstr, e->ip, &e->mask))
				{
					e->id = id;
					e->type = type;
					e->expire = expire;
					Q_strncpyz(e->reason, used > 0 && strcmp(p + used, "-") ? p + used : "", sizeof e->reason);
					adminListCount++;
					if (id >= adminListNextId)
					{
						adminListNextId = id + 1;
					}
				}
			}
			p = next ? end + 1 : end;
		}
	}
}

// the ones that have ended go (and the file is written when any did)
static void AL_Purge(void)
{
	const int now = AL_Now();
	int i = 0, j = 0;

	if (!adminListLoaded)
	{
		AL_Load();
	}
	for (i = 0; i < adminListCount; i++)
	{
		if (adminList[i].expire && adminList[i].expire <= now)
		{
			continue;
		}
		if (i != j)
		{
			adminList[j] = adminList[i];
		}
		j++;
	}
	if (j != adminListCount)
	{
		adminListCount = j;
		AL_Save();
	}
}

static adminListEntry_t* AL_Match(const char type, const char* ipstr)
{
	unsigned char ip[4] = { 0 }, mask = 0;
	int i = 0;

	if (!AL_ParseIP(ipstr, ip, &mask) || mask != 15)
	{
		return NULL; // a bot, the host ("localhost")
	}
	AL_Purge();
	for (i = 0; i < adminListCount; i++)
	{
		const adminListEntry_t* e = &adminList[i];
		int part = 0;
		if (e->type != type)
		{
			continue;
		}
		for (part = 0; part < 4; part++)
		{
			if (e->mask & 1 << part && e->ip[part] != ip[part])
			{
				break;
			}
		}
		if (part == 4)
		{
			return &adminList[i];
		}
	}
	return NULL;
}

// a new entry (or the same IP's one of this type changed): its id, -1 = not an IP (a bot, the host) or the list is full
int G_AdminListAdd(const char type, const char* ipmask, const int seconds, const char* reason)
{
	unsigned char ip[4] = { 0 }, mask = 0;
	adminListEntry_t* e = NULL;
	int i = 0;

	if (!AL_ParseIP(ipmask, ip, &mask) || !mask)
	{
		return -1;
	}
	AL_Purge();
	for (i = 0; i < adminListCount; i++)
	{
		if (adminList[i].type == type && adminList[i].mask == mask && !memcmp(adminList[i].ip, ip, 4))
		{
			e = &adminList[i];
			break;
		}
	}
	if (!e)
	{
		if (adminListCount >= ADMINLIST_MAX)
		{
			return -1;
		}
		e = &adminList[adminListCount++];
		memset(e, 0, sizeof * e);
		e->id = adminListNextId++;
		e->type = type;
		memcpy(e->ip, ip, 4);
		e->mask = mask;
	}
	e->expire = seconds > 0 ? AL_Now() + seconds : 0;
	Q_strncpyz(e->reason, reason ? reason : "", sizeof e->reason);
	Q_strstrip(e->reason, "\"\n\r;%", "'    ");
	AL_Save();
	return e->id;
}

// takes away an entry by its id (a ban, a mute or a login lock); its type, 0 = none had that id
char G_AdminListRemove(const int id)
{
	int i = 0;

	AL_Purge();
	for (i = 0; i < adminListCount; i++)
	{
		if (adminList[i].id == id)
		{
			const char type = adminList[i].type;
			memmove(&adminList[i], &adminList[i + 1], ((size_t)adminListCount - i - 1) * sizeof adminList[0]);
			adminListCount--;
			AL_Save();
			return type;
		}
	}
	return 0;
}

// takes away every entry of this type that covers this player's IP (unmute); how many
int G_AdminListRemoveIP(const char type, const char* ipstr)
{
	int n = 0;
	adminListEntry_t* e = NULL;

	while ((e = AL_Match(type, ipstr)) != NULL && n < ADMINLIST_MAX)
	{
		G_AdminListRemove(e->id);
		n++;
	}
	return n;
}

// The list as text, to a client (clientNum) or the server console (-1)
void G_AdminListPrint(const int clientNum)
{
	char chunk[1000] = { 0 };
	int i = 0;

	AL_Purge();
	Com_sprintf(chunk, sizeof chunk, "^3Admin list (%s): %i entr%s. B = ban, M = mute, L = admin login locked\n",
		AL_File(), adminListCount, adminListCount == 1 ? "y" : "ies");
	for (i = 0; i <= adminListCount; i++)
	{
		char line[192] = { 0 };

		line[0] = 0;
		if (i < adminListCount)
		{
			const adminListEntry_t* e = &adminList[i];
			Com_sprintf(line, sizeof line, "^7%4i  %c  %-15s  %-22s  %s\n", e->id, e->type, AL_IPString(e),
				e->expire ? G_AdminTimeText(e->expire - AL_Now()) : "permanent", e->reason);
		}
		if (i == adminListCount || strlen(chunk) + strlen(line) >= sizeof chunk - 16)
		{
			if (clientNum >= 0)
			{
				Q_strstrip(chunk, "\"", "'");
				trap->SendServerCommand(clientNum, va("print \"%s\"", chunk));
			}
			else
			{
				trap->Print("%s", chunk);
			}
			chunk[0] = 0;
		}
		Q_strcat(chunk, sizeof chunk, line);
	}
}

// ClientConnect: the message for a banned IP, NULL = may connect
const char* G_AdminBanCheck(const char* ipstr)
{
	const adminListEntry_t* e = AL_Match('B', ipstr);
	static char msg[256];

	if (!e)
	{
		return NULL;
	}
	if (e->expire)
	{
		Com_sprintf(msg, sizeof msg, "You are banned from this server for %s more.%s%s", G_AdminTimeText(e->expire - AL_Now()),
			e->reason[0] ? "\nReason: " : "", e->reason);
	}
	else
	{
		Com_sprintf(msg, sizeof msg, "You are banned from this server.%s%s", e->reason[0] ? "\nReason: " : "", e->reason);
	}
	return msg;
}

// seconds of mute left (-1 = permanent), 0 = not muted
int G_AdminMuteLeft(const gentity_t* ent)
{
	const adminListEntry_t* e = NULL;

	if (!ent || !ent->client || ent->s.number < 0 || ent->s.number >= MAX_CLIENTS || ent->r.svFlags & SVF_ADMIN)
	{
		return 0;
	}
	if (ent->client->pers.adminMuted)
	{
		return -1; // no IP (a bot): muted for this map
	}
	e = AL_Match('M', ent->client->sess.IP);
	if (!e)
	{
		return 0;
	}
	return e->expire ? e->expire - AL_Now() : -1;
}

// seconds the admin login of this IP is still locked, 0 = it isn't
int G_AdminLoginLocked(const char* ipstr)
{
	const adminListEntry_t* e = AL_Match('L', ipstr);
	if (!e)
	{
		return 0;
	}
	return e->expire ? e->expire - AL_Now() : 1;
}

static adminFail_t* AL_FailSlot(const char* ipstr, const qboolean create)
{
	unsigned char ip[4] = { 0 }, mask = 0;
	adminFail_t* oldest = &adminFails[0];
	int i = 0;

	if (!AL_ParseIP(ipstr, ip, &mask) || mask != 15)
	{
		return NULL;
	}
	for (i = 0; i < ADMIN_FAIL_SLOTS; i++)
	{
		if (adminFails[i].fails && !memcmp(adminFails[i].ip, ip, 4))
		{
			return &adminFails[i];
		}
		if (adminFails[i].first < oldest->first)
		{
			oldest = &adminFails[i];
		}
	}
	if (!create)
	{
		return NULL;
	}
	memset(oldest, 0, sizeof * oldest);
	memcpy(oldest->ip, ip, 4);
	return oldest;
}

// a wrong admin password from this IP: the tries left before it is locked, 0 = it is locked now
int G_AdminLoginFailed(const char* ipstr)
{
	adminFail_t* slot = AL_FailSlot(ipstr, qtrue);
	const int now = AL_Now();
	const int limit = g_adminLockFails.integer > 0 ? g_adminLockFails.integer : 5;

	if (!slot)
	{
		return limit;
	}
	if (!slot->fails || now - slot->first > ADMIN_FAIL_WINDOW)
	{
		slot->fails = 0;
		slot->first = now;
	}
	slot->fails++;
	if (slot->fails < limit)
	{
		return limit - slot->fails;
	}
	slot->fails = 0;
	G_AdminListAdd('L', ipstr, (g_adminLockTime.integer > 0 ? g_adminLockTime.integer : 120) * 60, "too many wrong admin passwords");
	G_SecurityLogPrintf("Admin login locked for IP %s: %i wrong passwords\n", ipstr, limit);
	return 0;
}

void G_AdminLoginGood(const char* ipstr)
{
	adminFail_t* slot = AL_FailSlot(ipstr, qfalse);
	if (slot)
	{
		slot->fails = 0;
	}
}

// rcon: "adminban <player | ip mask> [time] [reason]" (time: 30m, 2h, 7d, 0 = permanent; none = 1 day)
static void Svcmd_AdminBan_f(void)
{
	char arg[MAX_TOKEN_CHARS] = { 0 }, reason[ADMINLIST_REASON] = { 0 };
	gclient_t* cl = NULL;
	int seconds = 0, id = 0;

	if (trap->Argc() < 2)
	{
		trap->Print("Usage: adminban <player | ip mask like 1.2.3.*> [time: 30m, 2h, 7d, 0 = permanent; none = 1d] [reason]\n");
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
		trap->Print("Bad time \"%s\" (30m, 2h, 7d, 0 = permanent)\n", arg);
		return;
	}
	Q_strncpyz(reason, trap->Argc() > 3 ? ConcatArgs(3) : "", sizeof reason);
	trap->Argv(1, arg, sizeof arg);
	if (strchr(arg, '.'))
	{
		id = G_AdminListAdd('B', arg, seconds, reason);
	}
	else
	{
		cl = ClientForString(arg);
		if (!cl)
		{
			return;
		}
		id = G_AdminListAdd('B', cl->sess.IP, seconds, reason);
	}
	if (id < 0)
	{
		trap->Print("Can't ban %s: not an IP address (or the list is full)\n", arg);
		if (!cl)
		{
			return;
		}
	}
	else
	{
		trap->Print("Ban %i: %s (%s)\n", id, arg, G_AdminTimeText(seconds));
	}
	G_LogPrintf("Admin ban by the server: %s (%s): %s\n", cl ? cl->pers.netname : arg, G_AdminTimeText(seconds), reason);
	if (cl)
	{
		trap->DropClient(cl - level.clients, va("was banned (%s)%s%s", G_AdminTimeText(seconds), reason[0] ? ": " : "", reason));
	}
	else
	{
		// everyone on that IP range goes now
		int i = 0;
		for (i = 0; i < level.maxclients; i++)
		{
			if (level.clients[i].pers.connected != CON_DISCONNECTED && G_AdminBanCheck(level.clients[i].sess.IP))
			{
				trap->DropClient(i, va("was banned (%s)%s%s", G_AdminTimeText(seconds), reason[0] ? ": " : "", reason));
			}
		}
	}
}

// rcon: "adminunban <id>" (adminbanlist shows them; also takes away a mute or a login lock)
static void Svcmd_AdminUnban_f(void)
{
	char arg[MAX_TOKEN_CHARS] = { 0 };
	char type = 0;

	trap->Argv(1, arg, sizeof arg);
	if (!arg[0])
	{
		trap->Print("Usage: adminunban <id> (adminbanlist shows them)\n");
		return;
	}
	type = G_AdminListRemove(atoi(arg));
	if (!type)
	{
		trap->Print("No entry %s in the admin list\n", arg);
		return;
	}
	trap->Print("%s %s lifted\n", type == 'B' ? "Ban" : type == 'M' ? "Mute" : "Admin login lock", arg);
}

static void Svcmd_AdminBanList_f(void)
{
	G_AdminListPrint(-1);
}

// rcon: "adminmute <player> [time] [reason]" (none = 10 minutes), "adminunmute <player>"
static void Svcmd_AdminMute_f(void)
{
	char arg[MAX_TOKEN_CHARS] = { 0 }, reason[ADMINLIST_REASON] = { 0 };
	gclient_t* cl = NULL;
	int seconds = 0;

	if (trap->Argc() < 2)
	{
		trap->Print("Usage: adminmute <player> [time: 10m, 1h, 0 = permanent; none = 10m] [reason]\n");
		return;
	}
	trap->Argv(1, arg, sizeof arg);
	cl = ClientForString(arg);
	if (!cl)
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
		trap->Print("Bad time \"%s\" (10m, 1h, 0 = permanent)\n", arg);
		return;
	}
	Q_strncpyz(reason, trap->Argc() > 3 ? ConcatArgs(3) : "", sizeof reason);
	if (G_AdminListAdd('M', cl->sess.IP, seconds, reason) < 0)
	{
		cl->pers.adminMuted = qtrue; // no IP (a bot): for this map
	}
	trap->SendServerCommand(cl - level.clients, va("print \"^1You have been muted (%s).\n\"", G_AdminTimeText(seconds)));
	trap->Print("%s muted (%s)\n", cl->pers.netname, G_AdminTimeText(seconds));
	G_LogPrintf("Admin mute by the server: %s (%s): %s\n", cl->pers.netname, G_AdminTimeText(seconds), reason);
}

static void Svcmd_AdminUnmute_f(void)
{
	char arg[MAX_TOKEN_CHARS] = { 0 };
	gclient_t* cl = NULL;

	trap->Argv(1, arg, sizeof arg);
	if (!arg[0])
	{
		trap->Print("Usage: adminunmute <player>\n");
		return;
	}
	cl = ClientForString(arg);
	if (!cl)
	{
		return;
	}
	G_AdminListRemoveIP('M', cl->sess.IP);
	cl->pers.adminMuted = qfalse;
	trap->SendServerCommand(cl - level.clients, "print \"^2You can talk again.\n\"");
	trap->Print("%s unmuted\n", cl->pers.netname);
}

typedef struct svcmd_s
{
	const char* name;
	void (*func)(void);
	qboolean dedicated;
} svcmd_t;

extern void G_FighterTest_f(void); // (2026-10-13) g_vehicles.c, developer test (sv_cheats 1)

extern void G_WP_AutoGridServer(float spacing, qboolean force);

// "wp_autogrid <spacing> [force]": bot_wp_autogrid from the server console, for a dedicated server (ai_wpnav.c
// G_WP_AutoGridServer; DH 2026-11-02, the bot routes of the campaign maps)
static void Svcmd_WPAutoGrid_f(void)
{
	char arg[MAX_TOKEN_CHARS] = { 0 };

	trap->Argv(1, arg, sizeof arg);
	const float spacing = (float)atof(arg);
	trap->Argv(2, arg, sizeof arg);
	G_WP_AutoGridServer(spacing, !Q_stricmp(arg, "force") ? qtrue : qfalse);
}

extern qboolean G_MissionLoadSave(const char* campaign);
extern const char* G_MissionCampaign(const char* map);
// Missions (DH 2026-11-02): "mission_continue [ja | jo | <save>]" loads a saved mission (missions/<name>.sav: its map,
// last checkpoint and loadouts; g_target.c G_MissionLoadSave). No name: this map's campaign.
static void Svcmd_MissionContinue_f(void)
{
	char arg[MAX_QPATH] = { 0 }, mapname[MAX_QPATH] = { 0 };

	trap->Argv(1, arg, sizeof arg);
	if (!arg[0])
	{
		trap->Cvar_VariableStringBuffer("mapname", mapname, sizeof mapname);
		Q_strncpyz(arg, G_MissionCampaign(mapname), sizeof arg);
	}
	trap->Cvar_Set("g_gametype", va("%i", GT_SINGLE_PLAYER)); // (a mission)
	if (!G_MissionLoadSave(arg))
	{
		trap->Print("No saved mission \"%s\" (missions/%s.sav)\n", arg, arg);
	}
}

extern qboolean G_MissionIsDowned(int clientNum);

extern qboolean in_camera;
extern qboolean G_MissionInCutscene(void);
extern qboolean G_CameraSkipped(void);
extern qboolean G_MissionSkipRunning(void);
// "missionplayers": who is in the mission and how he is doing, one line per client - for the host's console and to
// look at a mission with several players from outside (rcon): loading or in, team, health, down or dead, where he
// stands and on what
static void Svcmd_MissionPlayers_f(void)
{
	static const char* const teamNames[] = { "free", "red", "blue", "spectator" };
	// (a cutscene: shown, playing out unseen, or skipped and going on unseen - g_ICARUScb.c)
	trap->Print("map time %.1f s%s%s%s%s\n", (level.time - level.startTime) / 1000.0f, in_camera ? "  camera" : "",
		G_MissionInCutscene() ? "  cutscene unseen" : "", G_CameraSkipped() ? "  cutscene skipped" : "",
		G_MissionSkipRunning() ? "  skip running" : "");
	for (int i = 0; i < level.maxclients; i++)
	{
		const gentity_t* ent = &g_entities[i];
		if (!ent->client || ent->client->pers.connected == CON_DISCONNECTED)
		{
			continue;
		}
		const gclient_t* cl = ent->client;
		const int team = cl->sess.sessionTeam;
		const char* state = cl->pers.connected != CON_CONNECTED ? "loading"
			: team == TEAM_SPECTATOR ? "watching"
			: cl->ps.pm_type == PM_DEAD || ent->health <= 0 ? "dead"
			: G_MissionIsDowned(i) ? "down" : "up";
		trap->Print("%2i %-8s %-9s health %3i  at %.0f %.0f %.0f  on %i%s  %s" S_COLOR_WHITE "\n", i, state,
			team >= 0 && team < (int)ARRAY_LEN(teamNames) ? teamNames[team] : "?", ent->health,
			cl->ps.origin[0], cl->ps.origin[1], cl->ps.origin[2], cl->ps.groundEntityNum,
			ent->r.svFlags & SVF_BOT ? "  bot" : "", cl->pers.netname);
	}
}

// "runscript [<ent targetname>] <script>": run a script on an entity, as SP's cheat command of the same name (without a
// targetname: on the first player). Developer command (sv_cheats 1), e.g. to try one set field of a mission script
static void Svcmd_RunScript_f(void)
{
	char first[MAX_QPATH] = { 0 }, second[MAX_QPATH] = { 0 };
	gentity_t* ent = &g_entities[0];
	const char* script = first;

	if (!trap->Cvar_VariableIntegerValue("sv_cheats"))
	{
		trap->Print("runscript: needs sv_cheats 1\n");
		return;
	}

	trap->Argv(1, first, sizeof first);
	trap->Argv(2, second, sizeof second);
	if (!first[0])
	{
		trap->Print("usage: runscript [<ent targetname>] <scriptname>\n");
		return;
	}
	if (second[0])
	{
		ent = G_Find(NULL, FOFS(targetname), first);
		script = second;
	}
	if (!ent || !ent->inuse)
	{
		trap->Print("runscript: can't find targetname %s\n", second[0] ? first : "(first player)");
		return;
	}

	if (!trap->ICARUS_IsInitialized(ent->s.number))
	{// as target_scriptrunner does for its activator
		if (!ent->script_targetname || !ent->script_targetname[0])
		{
			ent->script_targetname = G_NewString(va("runscriptEnt%d", ent->s.number));
		}
		if (!trap->ICARUS_ValidEnt((sharedEntity_t*)ent))
		{
			trap->Print("runscript: %s cannot run scripts\n", second[0] ? first : "the first player");
			return;
		}
		trap->ICARUS_InitEnt((sharedEntity_t*)ent);
	}
	const char* scriptDir = Q3_SCRIPT_DIR_FOR_GAME(level.gametype, com_outcast.integer);
	trap->ICARUS_RunScript((sharedEntity_t*)ent, va("%s/%s", scriptDir, script));
}
#endif

static int svcmdcmp(const void* a, const void* b)
{
#ifdef SP_GAME
	return Q_stricmp(static_cast<const char*>(a), ((svcmd_t*)b)->name);
}

extern void Svcmd_FighterTest_f(); // (2026-10-13) g_vehicles.cpp, developer test (cheats)

// FIXME some of these should be made CMD_ALIVE too!
static svcmd_t svcmds[] = {
	{ "entitylist", Svcmd_EntityList_f, CMD_NONE },
	{ "fightertest", Svcmd_FighterTest_f, CMD_CHEAT },
	{ "game_memory", Svcmd_GameMem_f, CMD_NONE },

	{ "nav", Svcmd_Nav_f, CMD_CHEAT },
	{ "npc", Svcmd_NPC_f, CMD_CHEAT },
	{ "use", Svcmd_Use_f, CMD_CHEAT },
	{ "ICARUS", Svcmd_ICARUS_f, CMD_CHEAT },

	{ "saberColor", Svcmd_SaberColor_f, CMD_CHEAT },
	{ "customSaber", Svcmd_CustomSaber_f, CMD_CHEAT },
	{ "saber", Svcmd_Saber_f, CMD_CHEAT },
	{ "saberBlade", Svcmd_SaberBlade_f, CMD_CHEAT },

	{ "setForceJump", Svcmd_ForceSetLevel_f<FP_LEVITATION>, CMD_CHEAT },
	{ "setSaberThrow", Svcmd_ForceSetLevel_f<FP_SABERTHROW>, CMD_CHEAT },
	{ "setForceHeal", Svcmd_ForceSetLevel_f<FP_HEAL>, CMD_CHEAT },
	{ "setForcePush", Svcmd_ForceSetLevel_f<FP_PUSH>, CMD_CHEAT },
	{ "setForcePull", Svcmd_ForceSetLevel_f<FP_PULL>, CMD_CHEAT },
	{ "setForceSpeed", Svcmd_ForceSetLevel_f<FP_SPEED>, CMD_CHEAT },
	{ "setForceGrip", Svcmd_ForceSetLevel_f<FP_GRIP>, CMD_CHEAT },
	{ "setForceLightning", Svcmd_ForceSetLevel_f<FP_LIGHTNING>, CMD_CHEAT },
	{ "setMindTrick", Svcmd_ForceSetLevel_f<FP_TELEPATHY>, CMD_CHEAT },
	{ "setSaberDefense", Svcmd_ForceSetLevel_f<FP_SABER_DEFENSE>, CMD_CHEAT },
	{ "setSaberOffense", Svcmd_ForceSetLevel_f<FP_SABER_OFFENSE>, CMD_CHEAT },
	{ "setForceRage", Svcmd_ForceSetLevel_f<FP_RAGE>, CMD_CHEAT },
	{ "setForceDrain", Svcmd_ForceSetLevel_f<FP_DRAIN>, CMD_CHEAT },
	{ "setForceProtect", Svcmd_ForceSetLevel_f<FP_PROTECT>, CMD_CHEAT },
	{ "setForceAbsorb", Svcmd_ForceSetLevel_f<FP_ABSORB>, CMD_CHEAT },
	{ "setForceSight", Svcmd_ForceSetLevel_f<FP_SEE>, CMD_CHEAT },
	{ "setForceStasis", Svcmd_ForceSetLevel_f<FP_STASIS>, CMD_CHEAT },
	{ "setForceDestruction", Svcmd_ForceSetLevel_f<FP_DESTRUCTION>, CMD_CHEAT },
	{ "setForceGrasp", Svcmd_ForceSetLevel_f<FP_GRASP>, CMD_CHEAT },
	{ "setForceRepulse", Svcmd_ForceSetLevel_f<FP_REPULSE>, CMD_CHEAT },
	{ "setForceLightningStrike", Svcmd_ForceSetLevel_f<FP_LIGHTNING_STRIKE>, CMD_CHEAT },
	{ "setForceFear", Svcmd_ForceSetLevel_f<FP_FEAR>, CMD_CHEAT },
	{ "setForceDeadlySight", Svcmd_ForceSetLevel_f<FP_DEADLYSIGHT>, CMD_CHEAT },
	{ "setForceBlast", Svcmd_ForceSetLevel_f<FP_BLAST>, CMD_CHEAT },
	{ "setForceInsanity", Svcmd_ForceSetLevel_f<FP_INSANITY>, CMD_CHEAT },
	{ "setForceBlinding", Svcmd_ForceSetLevel_f<FP_BLINDING>, CMD_CHEAT },
	{ "setForceDarkStasis", Svcmd_ForceSetLevel_f<FP_DARK_STASIS>, CMD_CHEAT },
	{ "setForceProjection", Svcmd_ForceSetLevel_f<FP_PROJECTION>, CMD_CHEAT },
	{ "setForceAll", Svcmd_SetForceAll_f, CMD_CHEAT },
	{ "setSaberAll", Svcmd_SetSaberAll_f, CMD_CHEAT },

	{ "saberAttackCycle", Svcmd_SaberAttackCycle_f, CMD_NONE },

	{ "runscript", Svcmd_RunScript_f, CMD_CHEAT },

	{ "playerTeam", Svcmd_PlayerTeam_f, CMD_CHEAT },

	{ "control", Svcmd_Control_f, CMD_CHEAT },
	{ "grab", Svcmd_Grab_f, CMD_CHEAT },
	{ "knockdown", Svcmd_Knockdown_f, CMD_CHEAT },

	{ "playerModel", Svcmd_PlayerModel_f, CMD_NONE },
	{ "playerTint", Svcmd_PlayerTint_f, CMD_NONE },

	{ "nexttestaxes", G_NextTestAxes, CMD_NONE },

	{ "exitview", Svcmd_ExitView_f, CMD_NONE },

	{ "iknowkungfu", Svcmd_IKnowKungfu_f, CMD_CHEAT },

	{ "secrets", Svcmd_Secrets_f, CMD_NONE },
	{ "difficulty", Svcmd_Difficulty_f, CMD_NONE },

	{ "giveForceAll", Svcmd_GiveForceAll_f, CMD_NONE },

	{ "scale", Svcmd_Scale_f, CMD_NONE },
};
static constexpr size_t numsvcmds = std::size(svcmds);

/*
=================
ConsoleCommand
=================
*/
qboolean ConsoleCommand()
{
	const char* cmd = gi.argv(0);
	const auto command = static_cast<const svcmd_t*>(
		Q_LinearSearch(cmd, svcmds, numsvcmds, sizeof svcmds[0], svcmdcmp));

	if (!command)
		return qfalse;
#else
	return Q_stricmp(a, ((svcmd_t*)b)->name);
}

// "use <targetname>" as SP has it (cheats): uses every entity of that name as the first player in the game would - a
// tester's way past a switch, a door or a trigger. "use list" names what can be used.
static void Svcmd_Use_f(void)
{
	char name[MAX_QPATH] = { 0 };
	gentity_t* player = NULL;

	if (!trap->Cvar_VariableIntegerValue("sv_cheats"))
	{
		trap->Print("use: needs sv_cheats 1\n");
		return;
	}

	trap->Argv(1, name, sizeof name);
	if (!name[0])
	{
		trap->Print("'use' takes targetname of ent or 'list' (lists all usable ents)\n");
		return;
	}
	if (!Q_stricmp("list", name))
	{
		trap->Print("Listing all usable entities:\n");
		for (int i = MAX_CLIENTS; i < level.num_entities; i++)
		{
			const gentity_t* ent = &g_entities[i];
			if (ent->inuse && ent->targetname && ent->targetname[0] && ent->use)
			{
				trap->Print(ent->NPC ? "%s (NPC)\n" : "%s\n", ent->targetname);
			}
		}
		trap->Print("End of list.\n");
		return;
	}

	for (int i = 0; i < level.maxclients && !player; i++)
	{
		gentity_t* ent = &g_entities[i];
		if (ent->inuse && ent->client && ent->client->pers.connected == CON_CONNECTED
			&& ent->client->sess.sessionTeam != TEAM_SPECTATOR)
		{
			player = ent;
		}
	}
	if (!player)
	{
		trap->Print("use: no player in the game\n");
		return;
	}
	G_UseTargets2(player, player, name);
}

// "missionents": a map's building blocks from outside (the host's console, rcon) - what is there and in what state.
//   missionents                    the players' keys, and how many entities of each class there are
//   missionents <text>             every entity whose classname or targetname has <text> ("keys": whoever carries a
//                                  key, every key that lies about, every panel)
//   missionents use <nr> [<cl>]    use entity <nr> as client <cl> does (default: the first player there is);
//                                  <nr> may be a text instead: the first entity whose class or name has it
//   missionents touch <nr> [<cl>]  entity <nr> is touched by that client
//   missionents hurt <nr> <dmg> [sniper]   damage entity <nr>, from that player ("sniper": as the sniper shot)
//   missionents hurt <nr> <dmg> <nr2>      ... a blaster hit from entity <nr2> (an NPC hit by another one)
//   missionents shot [<cl>]        what a shot from client <cl>'s eye along his view hits, and how far he sees
//   missionents fire <pitch> <yaw> <wp> [<cl>]   that client fires weapon <wp> along pitch / yaw (and its missiles)
//   missionents aim <nr> [<cl> [<dist>]]   turn that client's view at entity <nr> (and say whether he aims at it now);
//                                  <dist>: first move him that far from it, towards where he stands
//   missionents npc <nr>           what NPC <nr> is doing: movement, behaviour, goal, the script tasks he waits for
//   missionents put <nr> x y z [vx vy vz]   put entity <nr> there (a client with that speed)
//   missionents node <n> [<n2>]    waypoint node <n>: where, its edges (cost, failed); <n2>: path cost and next node to it
static gentity_t* MissionEnts_Player(const int argNum)
{
	char arg[16];

	if (trap->Argc() > argNum)
	{
		trap->Argv(argNum, arg, sizeof arg);
		const int num = atoi(arg);
		if (num >= 0 && num < level.maxclients && g_entities[num].inuse && g_entities[num].client)
		{
			return &g_entities[num];
		}
		return NULL;
	}
	for (int i = 0; i < level.maxclients; i++)
	{
		if (g_entities[i].inuse && g_entities[i].client && g_entities[i].client->pers.connected == CON_CONNECTED
			&& g_entities[i].client->sess.sessionTeam != TEAM_SPECTATOR)
		{
			return &g_entities[i];
		}
	}
	return NULL;
}

static void MissionEnts_Line(const gentity_t* ent)
{
	const float* org = ent->client ? ent->client->ps.origin : ent->r.currentOrigin;
	const float* ang = ent->client ? ent->client->ps.viewangles : ent->r.currentAngles;
	vec3_t mid;

	if (ent->r.bmodel && ent->r.linked && VectorCompare(org, vec3_origin))
	{
		// brushes without an origin of their own: the middle of where they are
		VectorAdd(ent->r.absmin, ent->r.absmax, mid);
		VectorScale(mid, 0.5f, mid);
		org = mid;
	}

	trap->Print("%4i %s", ent->s.number, ent->classname ? ent->classname : "?");
	if (ent->targetname && ent->targetname[0])
	{
		trap->Print(" \"%s\"", ent->targetname);
	}
	trap->Print("  at %.0f %.0f %.0f  ang %.0f %.0f %.0f  hp %i  flags %i  cont %x  state %i  count %i", org[0], org[1],
		org[2], ang[0], ang[1], ang[2], ent->health, ent->spawnflags, ent->r.contents, ent->moverState, ent->count);
	if (ent->client)
	{
		trap->Print("  shield %i", ent->client->ps.stats[STAT_ARMOR]);
		if (ent->s.powerups)
		{
			trap->Print("  powerups %x", ent->s.powerups); // (bits: 1 << PW_...)
		}
		trap->Print("  team %i/%i", ent->client->playerTeam, ent->client->enemyTeam); // (a mission's players too, 2026-12-21)
		if (ent->s.eType == ET_NPC)
		{
			if (ent->NPC && ent->NPC->behaviorState == BS_CINEMATIC)
			{
				// (a cutscene's actor: players can't hurt it while its cutscene runs, g_ICARUScb.c G_MissionSceneActorSafe)
				trap->Print("  cinematic");
			}
			if (ent->enemy)
			{
				trap->Print("  enemy %i", ent->enemy->s.number);
			}
			if (ent->NPC && (ent->NPC->confusionTime > level.time || ent->NPC->charmedTime > level.time))
			{
				trap->Print(ent->NPC->charmedTime > level.time ? "  charmed" : "  confused");
			}
			if (ent->behaviorSet[BSET_MINDTRICK] && ent->behaviorSet[BSET_MINDTRICK][0])
			{
				trap->Print("  mindtrick \"%s\"", ent->behaviorSet[BSET_MINDTRICK]);
			}
		}
		else
		{
			trap->Print("  force %i trick %i", ent->client->ps.fd.forcePower, ent->client->ps.fd.forcePowerLevel[FP_TELEPATHY]);
			if (ent->enemy)
			{
				trap->Print("  enemy %i", ent->enemy->s.number);
			}
			// (his gear: weapon in hand, owned weapons, the levels of all force powers in forcePowers_t order - heal,
			// levitation ... sight, saber offense, saber defense, saber throw, stasis ...)
			char levels[NUM_FORCE_POWERS + 1] = { 0 };
			for (int fp = 0; fp < NUM_FORCE_POWERS; fp++)
			{
				levels[fp] = (char)('0' + Com_Clampi(0, 9, ent->client->ps.fd.forcePowerLevel[fp]));
			}
			trap->Print("  wp %i weapons %x/%x known %x levels %s%s%s", ent->client->ps.weapon,
				ent->client->ps.stats[STAT_WEAPONS], ent->client->ps.stats[STAT_WEAPONS2], ent->client->ps.fd.forcePowersKnown,
				levels, ent->flags & FL_LOCK_PLAYER_WEAPONS ? "  locked" : "",
				ent->client->ps.userInt3 & 1 << FLAG_USEHINT ? "  usehint" : "");
			// (the gravity he has (a script's target_gravity_change), a script's lock on all players: SET_PLAYER_LOCKED)
			extern qboolean player_locked;
			trap->Print("  grav %i%s", ent->client->ps.gravity, player_locked ? "  playerlocked" : "");
			// (the weapon his moves carry - his cgame's choice -, the weapon state, the saber's holster state, a script's
			// empty hands: SET_WEAPON from a script, g_ICARUScb.c G_ScriptWeaponSwitch)
			trap->Print("  cmdwp %i ws %i holster %i%s", ent->client->pers.cmd.weapon, ent->client->ps.weaponstate,
				ent->client->ps.saberHolstered, ent->client->missionHandsEmpty ? "  handsempty" : "");
		}
	}
	if (ent->message && ent->message[0])
	{
		trap->Print("  key \"%s\"", ent->message);
	}
	trap->Print("%s%s%s%s%s%s%s\n", ent->r.linked ? "" : "  unlinked", ent->use ? "  use" : "", ent->touch ? "  touch" : "",
		ent->flags & FL_INACTIVE ? "  inactive" : "", ent->s.eFlags & EF_NODRAW ? "  nodraw" : "",
		ent->r.svFlags & SVF_NOCLIENT ? "  notsent" : "", ent->s.model_index2 ? (ent->s.modelGhoul2 ? "  model2(g2)" : "  model2") : "");
}

extern void INV_KeysPrint(void);
extern stringID_table_t animTable[MAX_ANIMATIONS + 1];
static void Svcmd_MissionEnts_f(void)
{
	char arg[MAX_TOKEN_CHARS] = { 0 };

	if (trap->Argc() > 1)
	{
		trap->Argv(1, arg, sizeof arg);
	}

	if (!arg[0])
	{
		INV_KeysPrint();
		for (int i = 0; i < level.num_entities; i++)
		{
			const gentity_t* ent = &g_entities[i];
			int j, n = 0;

			if (!ent->inuse || !ent->classname)
			{
				continue;
			}
			for (j = 0; j < i; j++)
			{
				if (g_entities[j].inuse && g_entities[j].classname && !Q_stricmp(g_entities[j].classname, ent->classname))
				{
					break;
				}
			}
			if (j < i)
			{
				continue; // counted with the first of its class
			}
			for (j = i; j < level.num_entities; j++)
			{
				if (g_entities[j].inuse && g_entities[j].classname && !Q_stricmp(g_entities[j].classname, ent->classname))
				{
					n++;
				}
			}
			trap->Print("%4i %s\n", n, ent->classname);
		}
		return;
	}

	if (!Q_stricmp(arg, "use") || !Q_stricmp(arg, "hurt") || !Q_stricmp(arg, "touch"))
	{
		char numArg[MAX_QPATH] = { 0 };
		const qboolean hurt = !Q_stricmp(arg, "hurt") ? qtrue : qfalse;
		gentity_t* who = MissionEnts_Player(hurt ? 99 : 3);

		trap->Argv(2, numArg, sizeof numArg);
		int num = atoi(numArg);
		if (numArg[0] && !isdigit((unsigned char)numArg[0]))
		{
			// not a number: the first entity whose classname or targetname has that text
			for (num = MAX_CLIENTS; num < level.num_entities; num++)
			{
				const gentity_t* e = &g_entities[num];
				if (e->inuse && ((e->classname && Q_stristr(e->classname, numArg)) || (e->targetname && Q_stristr(e->targetname, numArg))))
				{
					break;
				}
			}
		}
		if (trap->Argc() < 3 || num < 0 || num >= level.num_entities || !g_entities[num].inuse)
		{
			trap->Print("missionents %s: no entity %s\n", arg, numArg);
			return;
		}
		gentity_t* ent = &g_entities[num];
		if (!who)
		{
			trap->Print("missionents %s: no player\n", arg);
			return;
		}
		if (hurt)
		{
			char dmgArg[16] = { 0 }, modArg[16] = { 0 };

			trap->Argv(3, dmgArg, sizeof dmgArg);
			trap->Argv(4, modArg, sizeof modArg);
			// (a player is hurt by the world: from a team mate the missions' friendly fire rule would stop it)
			// ("kill": through any protection - the god cheat, a script's invincibility; "sniper" / "saber": that kind of hit)
			gentity_t* attacker = num < MAX_CLIENTS ? &g_entities[ENTITYNUM_WORLD] : who;
			const qboolean kill = !Q_stricmp(modArg, "kill") ? qtrue : qfalse;
			if (isdigit((unsigned char)modArg[0]))
			{
				// a hit from that entity (an NPC shot by another one: a team mate's stray bolt)
				const int from = atoi(modArg);
				if (from < 0 || from >= level.num_entities || !g_entities[from].inuse)
				{
					trap->Print("missionents hurt: no entity %s\n", modArg);
					return;
				}
				G_Damage(ent, &g_entities[from], &g_entities[from], NULL, NULL, atoi(dmgArg), 0, MOD_BLASTER);
			}
			else
			{
				G_Damage(ent, attacker, attacker, NULL, NULL, atoi(dmgArg), kill ? DAMAGE_NO_PROTECTION : 0,
					kill ? MOD_SUICIDE : !Q_stricmp(modArg, "sniper") ? MOD_DISRUPTOR_SNIPER
					: !Q_stricmp(modArg, "saber") ? MOD_SABER : MOD_UNKNOWN);
			}
		}
		else if (!Q_stricmp(arg, "touch"))
		{
			if (ent->touch)
			{
				trace_t tr;

				memset(&tr, 0, sizeof tr);
				ent->touch(ent, who, &tr);
			}
		}
		else
		{
			GlobalUse(ent, who, who);
		}
		if (ent->inuse)
		{
			MissionEnts_Line(ent);
		}
		else
		{
			trap->Print("%4i is gone\n", num);
		}
		return;
	}

	if (!Q_stricmp(arg, "shot"))
	{
		gentity_t* who = MissionEnts_Player(2);
		trace_t tr;
		vec3_t start, end, fwd;

		if (!who)
		{
			trap->Print("missionents shot: no player\n");
			return;
		}
		VectorCopy(who->client->ps.origin, start);
		start[2] += who->client->ps.viewheight;
		AngleVectors(who->client->ps.viewangles, fwd, NULL, NULL);
		VectorMA(start, 8192.0f, fwd, end);
		trap->Trace(&tr, start, NULL, NULL, end, who->s.number, MASK_SHOT, qfalse, 0, 0);
		trap->Print("shot mask %x: %.0f units, hits %i %s, contents %x, at %.0f %.0f %.0f\n", MASK_SHOT, tr.fraction * 8192.0f,
			tr.entityNum, tr.entityNum < ENTITYNUM_MAX_NORMAL && g_entities[tr.entityNum].classname
			? g_entities[tr.entityNum].classname
			: tr.entityNum == ENTITYNUM_WORLD ? "world" : "-", tr.contents, tr.endpos[0], tr.endpos[1], tr.endpos[2]);
		// and how far he sees along it (what the NPCs' eyes and a mind trick go by)
		trap->Trace(&tr, start, NULL, NULL, end, who->s.number, MASK_OPAQUE | CONTENTS_BODY, qfalse, 0, 0);
		trap->Print("sight mask %x: %.0f units, hits %i %s, contents %x, at %.0f %.0f %.0f\n", MASK_OPAQUE | CONTENTS_BODY,
			tr.fraction * 8192.0f, tr.entityNum, tr.entityNum < ENTITYNUM_MAX_NORMAL && g_entities[tr.entityNum].classname
			? g_entities[tr.entityNum].classname
			: tr.entityNum == ENTITYNUM_WORLD ? "world" : "-", tr.contents, tr.endpos[0], tr.endpos[1], tr.endpos[2]);
		return;
	}

	if (!Q_stricmp(arg, "fire") && trap->Argc() > 4)
	{
		// one shot of weapon <wp> from client <cl>'s eye along pitch / yaw, and the missiles it made (a test with no
		// one at the keys: does a bolt burst, bounce...): missionents fire <pitch> <yaw> <wp> [<cl> [alt]]
		// (2026-12-10: <cl> may be an NPC - its number, or the first living one whose name / NPC type has that text -
		// for its damage; pitch "ziel": aimed at the first player's eyes, or with a name for yaw at that NPC's; each
		// missile's damage is printed)
		static qboolean hadMissile[MAX_GENTITIES];
		char pitchArg[16] = { 0 }, yawArg[16] = { 0 }, wpArg[16] = { 0 }, clArg[MAX_QPATH] = { 0 }, altArg[16] = { 0 };
		gentity_t* who = NULL;
		vec3_t angles = { 0 };

		trap->Argv(2, pitchArg, sizeof pitchArg);
		trap->Argv(3, yawArg, sizeof yawArg);
		trap->Argv(4, wpArg, sizeof wpArg);
		trap->Argv(5, clArg, sizeof clArg);
		trap->Argv(6, altArg, sizeof altArg);
		const int wp = atoi(wpArg);
		const qboolean alt = !Q_stricmp(altArg, "alt") ? qtrue : qfalse;
		if (clArg[0] && (!isdigit((unsigned char)clArg[0]) || atoi(clArg) >= MAX_CLIENTS))
		{
			for (int i = MAX_CLIENTS; i < level.num_entities && !who; i++)
			{
				gentity_t* e = &g_entities[i];
				if (e->inuse && e->client && e->NPC && e->health > 0 && (isdigit((unsigned char)clArg[0]) ? i == atoi(clArg)
					: (e->targetname && Q_stristr(e->targetname, clArg)) || (e->NPC_type && Q_stristr(e->NPC_type, clArg))))
				{
					who = e;
				}
			}
		}
		else
		{
			who = MissionEnts_Player(5);
		}
		if (!who || who->health <= 0 || wp <= WP_NONE || wp >= WP_NUM_WEAPONS)
		{
			trap->Print("missionents fire: no living player / NPC %s or no weapon %s\n", clArg, wpArg);
			return;
		}
		for (int i = 0; i < MAX_GENTITIES; i++)
		{
			hadMissile[i] = g_entities[i].inuse && g_entities[i].s.eType == ET_MISSILE ? qtrue : qfalse;
		}
		const gentity_t* target = MissionEnts_Player(99);
		if (!Q_stricmp(pitchArg, "ziel") && yawArg[0] && !isdigit((unsigned char)yawArg[0]) && yawArg[0] != '-')
		{
			// "ziel <name>": at the first living NPC whose name / NPC type has that text
			target = NULL;
			for (int i = MAX_CLIENTS; i < level.num_entities && !target; i++)
			{
				const gentity_t* e = &g_entities[i];
				if (e != who && e->inuse && e->client && e->NPC && e->health > 0
					&& ((e->targetname && Q_stristr(e->targetname, yawArg)) || (e->NPC_type && Q_stristr(e->NPC_type, yawArg))))
				{
					target = e;
				}
			}
		}
		if (!Q_stricmp(pitchArg, "ziel") && target && target != who)
		{
			vec3_t from, to, dir;

			VectorCopy(who->client->ps.origin, from);
			from[2] += who->client->ps.viewheight;
			VectorCopy(target->client->ps.origin, to);
			to[2] += target->client->ps.viewheight;
			VectorSubtract(to, from, dir);
			vectoangles(dir, angles);
		}
		else
		{
			angles[PITCH] = atof(pitchArg);
			angles[YAW] = atof(yawArg);
		}
		SetClientViewAngle(who, angles);
		who->client->ps.weapon = wp;
		who->s.weapon = wp;
		if (alt && wp == WP_DISRUPTOR)
		{
			who->client->ps.zoomMode = 1; // (its alt shot only comes zoomed, WP_FireDisruptor - a sniper NPC zooms too)
		}
		FireWeapon(who, alt);
		for (int i = 0; i < level.num_entities; i++)
		{
			const gentity_t* m = &g_entities[i];
			if (m->inuse && m->s.eType == ET_MISSILE && !hadMissile[i] && m->r.ownerNum == who->s.number)
			{
				MissionEnts_Line(m);
				trap->Print("        speed %.0f %.0f %.0f  bounces %i  damage %i  splash %i over %i\n", m->s.pos.trDelta[0],
					m->s.pos.trDelta[1], m->s.pos.trDelta[2], m->bounceCount, m->damage, m->splashDamage, m->splashRadius);
			}
		}
		return;
	}

	if (!Q_stricmp(arg, "aim") && trap->Argc() > 2)
	{
		// turn client <cl>'s view at the middle of entity <nr>: missionents aim <nr> [<cl>]
		char numArg[16] = { 0 };
		gentity_t* who = MissionEnts_Player(3);
		vec3_t eye, mid, dir, angles;

		trap->Argv(2, numArg, sizeof numArg);
		const int num = atoi(numArg);
		if (num < 0 || num >= level.num_entities || !g_entities[num].inuse || !who)
		{
			trap->Print("missionents aim: no entity %s or no player\n", numArg);
			return;
		}
		const gentity_t* ent = &g_entities[num];
		VectorAdd(ent->r.absmin, ent->r.absmax, mid);
		VectorScale(mid, 0.5f, mid);
		if (trap->Argc() > 4)
		{
			// "missionents aim <nr> <cl> <dist>": first put him <dist> units behind it - away from the NPC's goal, else
			// on the line back to where he stands (short of walls) - to follow someone a script walks
			char distArg[16] = { 0 };
			trace_t tr;
			vec3_t away, dest;

			trap->Argv(4, distArg, sizeof distArg);
			if (ent->NPC && ent->NPC->goalEntity)
			{
				VectorSubtract(ent->r.currentOrigin, ent->NPC->goalEntity->r.currentOrigin, away);
			}
			else
			{
				VectorSubtract(who->client->ps.origin, ent->r.currentOrigin, away);
			}
			away[2] = 0.0f;
			VectorNormalize(away);
			VectorMA(ent->r.currentOrigin, (float)atof(distArg), away, dest);
			dest[2] = ent->r.currentOrigin[2] + 8.0f;
			trap->UnlinkEntity((sharedEntity_t*)who); // (his own body would stop the trace)
			trap->Trace(&tr, ent->r.currentOrigin, who->r.mins, who->r.maxs, dest, num, MASK_PLAYERSOLID, qfalse, 0, 0);
			if (!tr.startsolid)
			{
				VectorCopy(tr.endpos, who->client->ps.origin);
				VectorCopy(tr.endpos, who->r.currentOrigin);
			}
			trap->LinkEntity((sharedEntity_t*)who);
		}
		VectorCopy(who->client->ps.origin, eye);
		eye[2] += who->client->ps.viewheight;
		VectorSubtract(mid, eye, dir);
		vectoangles(dir, angles);
		SetClientViewAngle(who, angles);
		trap->Print("missionents aim: client %i looks at %i (%.0f units), aimed at: %s\n", who->s.number, num,
			VectorLength(dir), G_PlayerAimsAt(num) ? "yes" : "no");
		return;
	}

	if (!Q_stricmp(arg, "npc") && trap->Argc() > 2)
	{
		// what an NPC is doing: missionents npc <nr>
		char numArg[16] = { 0 };

		trap->Argv(2, numArg, sizeof numArg);
		const int num = atoi(numArg);
		if (trap->Argc() < 3 || num < 0 || num >= level.num_entities || !g_entities[num].inuse || !g_entities[num].client
			|| !g_entities[num].NPC)
		{
			trap->Print("missionents npc: no NPC %s\n", numArg);
			return;
		}
		const gentity_t* ent = &g_entities[num];
		const playerState_t* ps = &ent->client->ps;
		const gentity_t* goal = ent->NPC->goalEntity;
		trace_t tr;

		MissionEnts_Line(ent);
		trap->Trace(&tr, ps->origin, ent->r.mins, ent->r.maxs, ps->origin, ent->s.number, ent->clipmask, qfalse, 0, 0);
		trap->Print("     vel %.0f %.0f %.0f  ground %i  pm_type %i  pm_flags %x  in solid %i (ent %i)  clip %x  box %.0f %.0f %.0f / %.0f %.0f %.0f\n",
			ps->velocity[0], ps->velocity[1], ps->velocity[2], ps->groundEntityNum, ps->pm_type, ps->pm_flags,
			tr.startsolid, tr.entityNum, ent->clipmask, ent->r.mins[0], ent->r.mins[1], ent->r.mins[2], ent->r.maxs[0],
			ent->r.maxs[1], ent->r.maxs[2]);
		trap->Print("     bstate %i  temp %i  default %i  scriptFlags %x%s  aiFlags %x  weapon %i  legs %s (%i ms)  torso %s (%i ms)  cmd %i %i %i buttons %x\n",
			ent->NPC->behaviorState, ent->NPC->tempBehavior, ent->NPC->defaultBehavior, ent->NPC->scriptFlags,
			G_PlayerAimsAt(num) ? " (aimed at)" : "",
			ent->NPC->aiFlags, ps->weapon, ps->legsAnim >= 0 && ps->legsAnim < MAX_ANIMATIONS ? animTable[ps->legsAnim].name : "?",
			ps->legsTimer, ps->torsoAnim >= 0 && ps->torsoAnim < MAX_ANIMATIONS ? animTable[ps->torsoAnim].name : "?",
			ps->torsoTimer, ent->client->pers.cmd.forwardmove, ent->client->pers.cmd.rightmove, ent->client->pers.cmd.upmove,
			ent->client->pers.cmd.buttons);
		if (goal)
		{
			trap->Print("     goal %i %s \"%s\" at %.0f %.0f %.0f  radius %i  away %.0f\n", goal->s.number,
				goal->classname ? goal->classname : "?", goal->targetname ? goal->targetname : "", goal->r.currentOrigin[0],
				goal->r.currentOrigin[1], goal->r.currentOrigin[2], ent->NPC->goalRadius,
				Distance(goal->r.currentOrigin, ps->origin));
			// the waypoint net (NAVNEW_MoveToGoal): his node and the goal's, the nearest ones now, the path between them
			const int nearMe = trap->Nav_GetNearestNode((sharedEntity_t*)ent, ent->waypoint, NF_CLEAR_PATH, WAYPOINT_NONE);
			const int nearGoal = goal->client ? trap->Nav_GetNearestNode((sharedEntity_t*)goal, goal->waypoint, NF_CLEAR_PATH, WAYPOINT_NONE)
				: trap->Nav_GetNearestNode((sharedEntity_t*)goal, WAYPOINT_NONE, 0, WAYPOINT_NONE);	// (the clear-path test, also
			// the one from its last node, needs a client: a navgoal crashed it)
			vec3_t at = { 0 };
			trap->Print("     nav: %i nodes  his node %i (nearest %i", trap->Nav_GetNumNodes(), ent->waypoint, nearMe);
			if (nearMe >= 0)
			{
				trap->Nav_GetNodePosition(nearMe, at);
				trap->Print(" at %.0f %.0f %.0f, %i edges", at[0], at[1], at[2], trap->Nav_GetNodeNumEdges(nearMe));
			}
			trap->Print(")  goal node %i (nearest %i", goal->waypoint, nearGoal);
			if (nearGoal >= 0)
			{
				trap->Nav_GetNodePosition(nearGoal, at);
				trap->Print(" at %.0f %.0f %.0f", at[0], at[1], at[2]);
			}
			trap->Print(")  path cost %i  no-node wait %i / %i ms\n", nearMe >= 0 && nearGoal >= 0 ? trap->Nav_GetPathCost(nearMe, nearGoal) : -1,
				ent->noWaypointTime - level.time, goal->noWaypointTime - level.time);
		}
		trap->Print("     waiting for:");
		for (int i = 0; i < NUM_TIDS; i++)
		{
			if (ent->taskID[i] != -1)
			{
				trap->Print(" task %i", i);
			}
		}
		trap->Print("\n");
		return;
	}

	if (!Q_stricmp(arg, "node") && trap->Argc() > 2)
	{
		// a waypoint node and its edges: missionents node <n> [<n2>]
		char numArg[16] = { 0 };
		vec3_t at = { 0 };

		trap->Argv(2, numArg, sizeof numArg);
		const int node = atoi(numArg);
		if (node < 0 || node >= trap->Nav_GetNumNodes())
		{
			trap->Print("missionents node: no node %s (%i nodes)\n", numArg, trap->Nav_GetNumNodes());
			return;
		}
		trap->Nav_GetNodePosition(node, at);
		const int edges = trap->Nav_GetNodeNumEdges(node);
		trap->Print("node %i at %.0f %.0f %.0f  radius %i  %i edges\n", node, at[0], at[1], at[2], trap->Nav_GetNodeRadius(node),
			edges);
		for (int i = 0; i < edges; i++)
		{
			const int other = trap->Nav_GetNodeEdge(node, i);
			if (other < 0 || other >= trap->Nav_GetNumNodes())
			{
				trap->Print("  -> %i (not a node)\n", other);
				continue;
			}
			trap->Nav_GetNodePosition(other, at);
			trap->Print("  -> %i at %.0f %.0f %.0f  cost %i  failed %i\n", other, at[0], at[1], at[2],
				trap->Nav_GetEdgeCost(node, other), trap->Nav_EdgeFailed(node, other));
		}
		if (trap->Argc() > 3)
		{
			trap->Argv(3, numArg, sizeof numArg);
			const int to = atoi(numArg);
			if (to >= 0 && to < trap->Nav_GetNumNodes())
			{
				trap->Print("  path to %i: cost %i  next node %i\n", to, trap->Nav_GetPathCost(node, to),
					trap->Nav_GetBestNode(node, to, NODE_NONE));
				// what stands between the two: NAVNEW_TestNodeConnectionBlocked's box (a player's, STEPSIZE up), once against
				// the world and the bodies, once against bodies only (as it is when it marks an edge failed)
				const vec3_t boxMins = { -15, -15, DEFAULT_MINS_2 + STEPSIZE }, boxMaxs = { 15, 15, DEFAULT_MAXS_2 };
				vec3_t toAt = { 0 };
				trap->Nav_GetNodePosition(node, at);
				trap->Nav_GetNodePosition(to, toAt);
				for (int pass = 0; pass < 2; pass++)
				{
					trace_t tr;
					trap->Trace(&tr, at, boxMins, boxMaxs, toAt, ENTITYNUM_NONE, pass ? CONTENTS_BODY : MASK_NPCSOLID | CONTENTS_BOTCLIP,
						qfalse, 0, 0);
					const gentity_t* hit = tr.entityNum < ENTITYNUM_MAX_NORMAL ? &g_entities[tr.entityNum] : NULL;
					trap->Print("  line to %i (%s): %.2f%s  hit %i %s \"%s\" at %.0f %.0f %.0f\n", to, pass ? "bodies" : "world+bodies",
						tr.fraction, tr.startsolid ? " startsolid" : "", tr.entityNum, hit && hit->classname ? hit->classname : "",
						hit && hit->targetname ? hit->targetname : "", tr.endpos[0], tr.endpos[1], tr.endpos[2]);
				}
			}
		}
		return;
	}

	if (!Q_stricmp(arg, "put") && trap->Argc() > 5)
	{
		// put entity <nr> at x y z, a client (NPC, player) with that speed: missionents put <nr> x y z [vx vy vz]
		// (an NPC thrown over an edge, say)
		char a[32] = { 0 };
		vec3_t org = { 0 }, vel = { 0 };

		trap->Argv(2, a, sizeof a);
		const int num = atoi(a);
		if (num < 0 || num >= level.num_entities || !g_entities[num].inuse)
		{
			trap->Print("missionents put: no entity %s\n", a);
			return;
		}
		for (int i = 0; i < 3; i++)
		{
			trap->Argv(3 + i, a, sizeof a);
			org[i] = atof(a);
			if (trap->Argc() > 6 + i)
			{
				trap->Argv(6 + i, a, sizeof a);
				vel[i] = atof(a);
			}
		}
		gentity_t* ent = &g_entities[num];
		if (ent->client)
		{
			VectorCopy(org, ent->client->ps.origin);
			VectorCopy(vel, ent->client->ps.velocity);
			ent->client->ps.groundEntityNum = ENTITYNUM_NONE;
		}
		G_SetOrigin(ent, org);
		trap->LinkEntity((sharedEntity_t*)ent);
		if (!ent->client && G_ThingKind(ent) != THING_NONE)
		{
			G_ThingPut(ent, org); // (2026-12-23) a crate: as if somebody had carried it there
		}
		MissionEnts_Line(ent);
		return;
	}

	const qboolean keys = !Q_stricmp(arg, "keys") ? qtrue : qfalse;
	if (keys)
	{
		INV_KeysPrint();
	}
	for (int i = 0; i < level.num_entities; i++)
	{
		const gentity_t* ent = &g_entities[i];

		if (!ent->inuse)
		{
			continue;
		}
		if (keys)
		{
			if (!(ent->message && ent->message[0] && (ent->s.eType == ET_NPC || ent->touch))
				&& !(ent->classname && !Q_stricmp(ent->classname, "misc_security_panel")))
			{
				continue;
			}
		}
		else if (!(ent->classname && Q_stristr(ent->classname, arg)) && !(ent->targetname && Q_stristr(ent->targetname, arg))
			&& !(ent->script_targetname && Q_stristr(ent->script_targetname, arg)))
		{
			continue;
		}
		MissionEnts_Line(ent);
	}
}

svcmd_t svcmds[] = {
	{ "addbot", Svcmd_AddBot_f, qfalse },
	{ "mission_continue", Svcmd_MissionContinue_f, qfalse },
	{ "missionents", Svcmd_MissionEnts_f, qfalse },
	{ "missionplayers", Svcmd_MissionPlayers_f, qfalse },
	{ "runscript", Svcmd_RunScript_f, qfalse },
	{ "use", Svcmd_Use_f, qfalse },
	{ "wp_autogrid", Svcmd_WPAutoGrid_f, qfalse },
	{ "fightertest", G_FighterTest_f, qfalse },
	{ "addip", Svcmd_AddIP_f, qfalse },
	{ "botlist", Svcmd_BotList_f, qfalse },
	{ "entitylist", Svcmd_EntityList_f, qfalse },
	{ "forceteam", Svcmd_ForceTeam_f, qfalse },
	{ "game_memory", Svcmd_GameMem_f, qfalse },
	{ "listip", Svcmd_ListIP_f, qfalse },
	{ "removeip", Svcmd_RemoveIP_f, qfalse },
	{ "say", Svcmd_Say_f, qtrue },
	{ "toggleallowvote", Svcmd_ToggleAllowVote_f, qfalse },
	{ "toggleuserinfovalidation", Svcmd_ToggleUserinfoValidation_f, qfalse },
	{ "centersay", Svcmd_CenterSay_f, qfalse },
	// admin bans, mutes and login locks (2026-11-18)
	{ "adminban", Svcmd_AdminBan_f, qfalse },
	{ "adminunban", Svcmd_AdminUnban_f, qfalse },
	{ "adminbanlist", Svcmd_AdminBanList_f, qfalse },
	{ "adminmute", Svcmd_AdminMute_f, qfalse },
	{ "adminunmute", Svcmd_AdminUnmute_f, qfalse },
};
static const size_t numsvcmds = ARRAY_LEN(svcmds);

/*
=================
ConsoleCommand

=================
*/
qboolean ConsoleCommand(void)
{
	char cmd[MAX_TOKEN_CHARS] = { 0 };

	trap->Argv(0, cmd, sizeof cmd);
#endif

	// "weather" (the engine has an "r_weather" cvar everywhere, so that name normally never gets here)
	if ((Q_stricmp(cmd, "r_weather") == 0) || (Q_stricmp(cmd, "weather") == 0))
	{
#ifdef SP_GAME
		Svcmd_Weather_f();
		return qtrue;
	}

	if (command->flags & CMD_CHEAT
		&& !g_cheats->integer)
	{
		gi.Printf("Cheats are not enabled on this server.\n");
		return qtrue;
	}
	if (command->flags & CMD_ALIVE
		&& g_entities[0].health <= 0)
	{
		gi.Printf("You must be alive to use this command.\n");
		return qtrue;
	}
#else
		G_WeatherCommand_f(NULL);
		return qtrue;
	}

	const svcmd_t* command = (svcmd_t*)Q_LinearSearch(cmd, svcmds, numsvcmds, sizeof svcmds[0], svcmdcmp);

	if (!command)
		return qfalse;

	if (command->dedicated && !dedicated.integer)
		return qfalse;
#endif
	command->func();
	return qtrue;
}
