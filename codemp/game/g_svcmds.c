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

// this file holds commands that can be executed by the server console, but not remote clients

#include "g_local.h"
#include "g_nav.h"	// (missionents npc: the waypoint net)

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
		if (!check->inuse)
		{
			continue;
		}
		trap->Print("%3i:", e);
		switch (check->s.eType)
		{
		case ET_GENERAL:
			trap->Print("ET_GENERAL          ");
			break;
		case ET_PLAYER:
			trap->Print("ET_PLAYER           ");
			break;
		case ET_ITEM:
			trap->Print("ET_ITEM             ");
			break;
		case ET_MISSILE:
			trap->Print("ET_MISSILE          ");
			break;
		case ET_SPECIAL:
			trap->Print("ET_SPECIAL          ");
			break;
		case ET_HOLOCRON:
			trap->Print("ET_HOLOCRON         ");
			break;
		case ET_MOVER:
			trap->Print("ET_MOVER            ");
			break;
		case ET_BEAM:
			trap->Print("ET_BEAM             ");
			break;
		case ET_PORTAL:
			trap->Print("ET_PORTAL           ");
			break;
		case ET_SPEAKER:
			trap->Print("ET_SPEAKER          ");
			break;
		case ET_PUSH_TRIGGER:
			trap->Print("ET_PUSH_TRIGGER     ");
			break;
		case ET_TELEPORT_TRIGGER:
			trap->Print("ET_TELEPORT_TRIGGER ");
			break;
		case ET_INVISIBLE:
			trap->Print("ET_INVISIBLE        ");
			break;
		case ET_NPC:
			trap->Print("ET_NPC              ");
			break;
		case ET_BODY:
			trap->Print("ET_BODY             ");
			break;
		case ET_TERRAIN:
			trap->Print("ET_TERRAIN          ");
			break;
		case ET_FX:
			trap->Print("ET_FX               ");
			break;
		case ET_GRAPPLE:
			trap->Print("ET_GRAPPLE          ");
			break;
		default:
			trap->Print("%-3i                ", check->s.eType);
			break;
		}

		if (check->classname)
		{
			trap->Print("%s", check->classname);
		}
		trap->Print("\n");
	}
}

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

static int svcmdcmp(const void* a, const void* b)
{
	return Q_stricmp(a, ((svcmd_t*)b)->name);
}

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

	// "weather" (the engine has an "r_weather" cvar everywhere, so that name normally never gets here)
	if ((Q_stricmp(cmd, "r_weather") == 0) || (Q_stricmp(cmd, "weather") == 0))
	{
		G_WeatherCommand_f(NULL);
		return qtrue;
	}

	const svcmd_t* command = (svcmd_t*)Q_LinearSearch(cmd, svcmds, numsvcmds, sizeof svcmds[0], svcmdcmp);

	if (!command)
		return qfalse;

	if (command->dedicated && !dedicated.integer)
		return qfalse;

	command->func();
	return qtrue;
}