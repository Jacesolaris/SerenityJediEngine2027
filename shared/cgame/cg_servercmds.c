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
// cg_servercmds.c -- text commands sent by the server

#include "cgame/cg_headers.h"

#include "cgame/cg_media.h"
#include "cgame/FxScheduler.h"

/*
================
CG_ParseServerinfo

This is called explicitly when the gamestate is first received,
and whenever the server updates any serverinfo flagged cvars
================
*/
void CG_ParseServerinfo()
{
	const char* info = CG_ConfigString(CS_SERVERINFO);
	cgs.dmflags = atoi(Info_ValueForKey(info, "dmflags"));
	cgs.teamflags = atoi(Info_ValueForKey(info, "teamflags"));
	cgs.timelimit = atoi(Info_ValueForKey(info, "timelimit"));
	cgs.maxclients = 1;
	const char* mapname = Info_ValueForKey(info, "mapname");
	Com_sprintf(cgs.mapname, sizeof cgs.mapname, "maps/%s.bsp", mapname);
	const char* p = strrchr(mapname, '/');
	Q_strncpyz(cgs.stripLevelName[0], p ? p + 1 : mapname, sizeof cgs.stripLevelName[0]);
	Q_strupr(cgs.stripLevelName[0]);
	for (int i = 1; i < STRIPED_LEVELNAME_VARIATIONS; i++) // clear retry-array
	{
		cgs.stripLevelName[i][0] = '\0';
	}

	// JKA...
	if (!Q_stricmp(cgs.stripLevelName[0], "YAVIN1B"))
	{
		Q_strncpyz(cgs.stripLevelName[1], "YAVIN1", sizeof cgs.stripLevelName[1]);
	} // JK2...
	else if (!Q_stricmp(cgs.stripLevelName[0], "YAVIN_FINAL") || !Q_stricmp(cgs.stripLevelName[0], "YAVIN_SWAMP"))
	{
		Q_strncpyz(cgs.stripLevelName[0], "YAVIN_CANYON", sizeof cgs.stripLevelName[0]);
	}
	else if (!Q_stricmp(cgs.stripLevelName[0], "YAVIN_TRIAL"))
	{
		Q_strncpyz(cgs.stripLevelName[0], "YAVIN_TEMPLE", sizeof cgs.stripLevelName[0]);
	}
	else if (!Q_stricmp(cgs.stripLevelName[0], "VALLEY"))
	{
		Q_strncpyz(cgs.stripLevelName[0], "ARTUS_TOPSIDE", sizeof cgs.stripLevelName[0]);
	}
	else
	{
		// additional SP files needed for some levels...
		if (!Q_stricmp(cgs.stripLevelName[0], "KEJIM_BASE") || !Q_stricmp(cgs.stripLevelName[0], "KEJIM_POST"))
		{
			Q_strncpyz(cgs.stripLevelName[1], "ARTUS_MINE", sizeof cgs.stripLevelName[1]);
		}
		if (!Q_stricmp(cgs.stripLevelName[0], "DOOM_DETENTION") || !Q_stricmp(cgs.stripLevelName[0], "DOOM_SHIELDS"))
		{
			Q_strncpyz(cgs.stripLevelName[1], "DOOM_COMM", sizeof cgs.stripLevelName[1]);
		}
		if (!Q_stricmp(cgs.stripLevelName[0], "DOOM_COMM"))
		{
			Q_strncpyz(cgs.stripLevelName[1], "CAIRN_BAY", sizeof cgs.stripLevelName[1]);
		}
		if (!Q_stricmp(cgs.stripLevelName[0], "NS_STARPAD"))
		{
			Q_strncpyz(cgs.stripLevelName[1], "ARTUS_TOPSIDE", sizeof cgs.stripLevelName[1]); // for dream sequence...

			Q_strncpyz(cgs.stripLevelName[2], "BESPIN_UNDERCITY", sizeof cgs.stripLevelName[1]);
			// for dream sequence...
		}
		if (!Q_stricmp(cgs.stripLevelName[0], "BESPIN_PLATFORM"))
		{
			Q_strncpyz(cgs.stripLevelName[1], "BESPIN_UNDERCITY", sizeof cgs.stripLevelName[1]);
		}
	}
}

/*
================
CG_ConfigStringModified

================
*/
void CG_RegisterClientModels(int entityNum);
extern void cgi_RE_WorldEffectCommand(const char* command);

static void CG_ConfigStringModified()
{
#else
// cg_servercmds.c -- reliably sequenced text commands sent by the server
// these are processed at snapshot transition time, so there will definately
// be a valid snapshot this frame

#include "cgame/cg_local.h"
#include "ui/menudef.h"
#include "ghoul2/G2.h"
#include "ui/ui_public.h"

/*
=================
CG_ParseScores

=================
*/
#define SCORE_OFFSET (14)

static void CG_ParseScores(void)
{
	cg.numScores = atoi(CG_Argv(1));

	int readScores = cg.numScores;

	if (readScores > MAX_CLIENT_SCORE_SEND)
		readScores = MAX_CLIENT_SCORE_SEND;

	if (cg.numScores > MAX_CLIENTS)
		cg.numScores = MAX_CLIENTS;

	cg.numScores = readScores;

	cg.teamScores[0] = atoi(CG_Argv(2));
	cg.teamScores[1] = atoi(CG_Argv(3));

	memset(cg.scores, 0, sizeof cg.scores);
	for (int i = 0; i < readScores; i++)
	{
		cg.scores[i].client = atoi(CG_Argv(i * SCORE_OFFSET + 4));
		cg.scores[i].score = atoi(CG_Argv(i * SCORE_OFFSET + 5));
		cg.scores[i].ping = atoi(CG_Argv(i * SCORE_OFFSET + 6));
		cg.scores[i].time = atoi(CG_Argv(i * SCORE_OFFSET + 7));
		cg.scores[i].scoreFlags = atoi(CG_Argv(i * SCORE_OFFSET + 8));
		const int powerups = atoi(CG_Argv(i * SCORE_OFFSET + 9));
		cg.scores[i].accuracy = atoi(CG_Argv(i * SCORE_OFFSET + 10));
		cg.scores[i].impressiveCount = atoi(CG_Argv(i * SCORE_OFFSET + 11));
		cg.scores[i].excellentCount = atoi(CG_Argv(i * SCORE_OFFSET + 12));
		cg.scores[i].gauntletCount = atoi(CG_Argv(i * SCORE_OFFSET + 13));
		cg.scores[i].defendCount = atoi(CG_Argv(i * SCORE_OFFSET + 14));
		cg.scores[i].assistCount = atoi(CG_Argv(i * SCORE_OFFSET + 15));
		cg.scores[i].perfect = atoi(CG_Argv(i * SCORE_OFFSET + 16));
		cg.scores[i].captures = atoi(CG_Argv(i * SCORE_OFFSET + 17));

		if (cg.scores[i].client < 0 || cg.scores[i].client >= MAX_CLIENTS)
			cg.scores[i].client = 0;

		cgs.clientinfo[cg.scores[i].client].score = cg.scores[i].score;
		cgs.clientinfo[cg.scores[i].client].powerups = powerups;

		cg.scores[i].team = cgs.clientinfo[cg.scores[i].client].team;
	}
	CG_SetScoreSelection(NULL);
}

/*
=================
CG_ParseTeamInfo

=================
*/
#define TEAMINFO_OFFSET (6)

static void CG_ParseTeamInfo(void)
{
	numSortedTeamPlayers = atoi(CG_Argv(1));

	if (numSortedTeamPlayers < 0 || numSortedTeamPlayers > TEAM_MAXOVERLAY)
	{
		trap->Error(ERR_DROP, "CG_ParseTeamInfo: numSortedTeamPlayers out of range (%d)", numSortedTeamPlayers);
		return;
	}

	for (int i = 0; i < numSortedTeamPlayers; i++)
	{
		const int client = atoi(CG_Argv(i * TEAMINFO_OFFSET + 2));
		if (client < 0 || client >= MAX_CLIENTS)
		{
			trap->Error(ERR_DROP, "CG_ParseTeamInfo: bad client number: %d", client);
			return;
		}

		sortedTeamPlayers[i] = client;

		cgs.clientinfo[client].location = atoi(CG_Argv(i * TEAMINFO_OFFSET + 3));
		cgs.clientinfo[client].health = atoi(CG_Argv(i * TEAMINFO_OFFSET + 4));
		cgs.clientinfo[client].armor = atoi(CG_Argv(i * TEAMINFO_OFFSET + 5));
		cgs.clientinfo[client].curWeapon = atoi(CG_Argv(i * TEAMINFO_OFFSET + 6));
		cgs.clientinfo[client].powerups = atoi(CG_Argv(i * TEAMINFO_OFFSET + 7));
	}
}

/*
================
CG_ParseServerinfo

This is called explicitly when the gamestate is first received,
and whenever the server updates any serverinfo flagged cvars
================
*/
void CG_ParseServerinfo(void)
{
	int i = 0;

	const char* info = CG_ConfigString(CS_SERVERINFO);

	cgs.stepSlideFix = atoi(Info_ValueForKey(info, "g_stepSlideFix"));

	cgs.noSpecMove = atoi(Info_ValueForKey(info, "g_noSpecMove"));

	cgs.siegeTeamSwitch = atoi(Info_ValueForKey(info, "g_siegeTeamSwitch"));

	cgs.showDuelHealths = atoi(Info_ValueForKey(info, "g_showDuelHealths"));

	cgs.gametype = atoi(Info_ValueForKey(info, "g_gametype"));
	bg_shotClip = cgs.gametype == GT_SINGLE_PLAYER ? CONTENTS_SHOTCLIP : 0; // SP's MASK_SHOT (bg_public.h)
	// SP's shot delays and shot costs for the weapons, as the server has them (bg_weapons.c; without the cvar: MP's)
	BG_MissionWeaponData(cgs.gametype == GT_SINGLE_PLAYER && atoi(Info_ValueForKey(info, "g_missionSPWeapons"))
		? qtrue : qfalse);
	bg_opaqueMask = cgs.gametype == GT_SINGLE_PLAYER ? MASK_OPAQUE_SP : MASK_OPAQUE_BASE; // SP's MASK_OPAQUE
	trap->Cvar_Set("g_gametype", va("%i", cgs.gametype));
	cgs.needpass = atoi(Info_ValueForKey(info, "g_needpass"));
	cgs.jediVmerc = atoi(Info_ValueForKey(info, "g_jediVmerc"));

	// this changes on map_restart, attempt to precache weapons
	const int value = atoi(Info_ValueForKey(info, "g_weaponDisable"));
	if (cgs.wDisable != value)
	{
		gitem_t* item = NULL;
		itemInfo_t* itemInfo = NULL;

		cgs.wDisable = value;

		for (i = 1, item = bg_itemlist, itemInfo = cg_items;
			i < bg_numItems;
			i++, item++, itemInfo++)
		{
			// register all weapons that aren't disabled
			if (item->giType == IT_WEAPON)
				CG_RegisterWeapon(item->giTag);
		}
	}

	cgs.fDisable = atoi(Info_ValueForKey(info, "g_forcePowerDisable"));
	cgs.dmflags = atoi(Info_ValueForKey(info, "dmflags"));
	cgs.duel_fraglimit = atoi(Info_ValueForKey(info, "duel_fraglimit"));
	cgs.capturelimit = atoi(Info_ValueForKey(info, "capturelimit"));

	// reset fraglimit warnings
	i = atoi(Info_ValueForKey(info, "fraglimit"));
	if (cgs.fraglimit < i)
		cg.fraglimitWarnings &= ~(1 | 2 | 4);
	cgs.fraglimit = i;

	// reset timelimit warnings
	i = atoi(Info_ValueForKey(info, "timelimit"));
	if (cgs.timelimit != i)
		cg.timelimitWarnings &= ~(1 | 2);
	cgs.timelimit = i;

	cgs.maxclients = Com_Clampi(0, MAX_CLIENTS, atoi(Info_ValueForKey(info, "sv_maxclients")));
	char* mapname = Info_ValueForKey(info, "mapname");

	cgs.m_nerf = atoi(Info_ValueForKey(info, "m_nerf"));

	//rww - You must do this one here, Info_ValueForKey always uses the same memory pointer.
	trap->Cvar_Set("ui_about_mapname", mapname);

	Com_sprintf(cgs.mapname, sizeof cgs.mapname, "maps/%s.bsp", mapname);
	Com_sprintf(cgs.rawmapname, sizeof cgs.rawmapname, "maps/%s", mapname);
	cgs.laGogglesMap = cgs.gametype == GT_SINGLE_PLAYER && BG_IsOutcastSPMap(mapname) ? qtrue : qfalse;

	trap->Cvar_Set("ui_about_gametype", va("%i", cgs.gametype));
	trap->Cvar_Set("ui_about_fraglimit", va("%i", cgs.fraglimit));
	trap->Cvar_Set("ui_about_duellimit", va("%i", cgs.duel_fraglimit));
	trap->Cvar_Set("ui_about_capturelimit", va("%i", cgs.capturelimit));
	trap->Cvar_Set("ui_about_timelimit", va("%i", cgs.timelimit));
	trap->Cvar_Set("ui_about_maxclients", va("%i", cgs.maxclients));
	trap->Cvar_Set("ui_about_dmflags", va("%i", cgs.dmflags));
	trap->Cvar_Set("ui_about_hostname", Info_ValueForKey(info, "sv_hostname"));
	trap->Cvar_Set("ui_about_needpass", Info_ValueForKey(info, "g_needpass"));
	trap->Cvar_Set("ui_about_botminplayers", Info_ValueForKey(info, "bot_minplayers"));

	//Set the siege teams based on what the server has for overrides.
	trap->Cvar_Set("cg_siegeTeam1", Info_ValueForKey(info, "g_siegeTeam1"));
	trap->Cvar_Set("cg_siegeTeam2", Info_ValueForKey(info, "g_siegeTeam2"));

	Q_strncpyz(cgs.voteString, CG_ConfigString(CS_VOTE_STRING), sizeof cgs.voteString);

	// synchronise our expected snaps/sec with the server's framerate
	i = atoi(Info_ValueForKey(info, "sv_fps"));
	if (i)
		trap->Cvar_Set("snaps", va("%i", i));
}

/*
==================
CG_ParseWarmup
==================
*/
static void CG_ParseWarmup(void)
{
	const char* info = CG_ConfigString(CS_WARMUP);

	const int warmup = atoi(info);
	cg.warmupCount = -1;

	cg.warmup = warmup;
}

// this is a reverse map of flag statuses as seen in g_team.c
//static char ctfFlagStatusRemap[] = { '0', '1', '*', '*', '2' };
static char ctfFlagStatusRemap[] = {
	FLAG_ATBASE,
	FLAG_TAKEN, // CTF
	// server doesn't use FLAG_TAKEN_RED or FLAG_TAKEN_BLUE
	// which was originally for 1-flag CTF.
	FLAG_DROPPED
};

/*
================
CG_SetConfigValues

Called on load to set the initial values from configure strings
================
*/
void CG_SetConfigValues(void)
{
	cgs.scores1 = atoi(CG_ConfigString(CS_SCORES1));
	cgs.scores2 = atoi(CG_ConfigString(CS_SCORES2));
	cgs.levelStartTime = atoi(CG_ConfigString(CS_LEVEL_START_TIME));
	if (cgs.gametype == GT_CTF || cgs.gametype == GT_CTY)
	{
		const char* s = CG_ConfigString(CS_FLAGSTATUS);

		const int redflag_id = s[0] - '0';
		const int blueflag_id = s[1] - '0';

		// fix: proper flag statuses mapping for dropped flag
		if (redflag_id >= 0 && redflag_id < ARRAY_LEN(ctfFlagStatusRemap))
			cgs.redflag = ctfFlagStatusRemap[redflag_id];

		if (blueflag_id >= 0 && blueflag_id < ARRAY_LEN(ctfFlagStatusRemap))
			cgs.blueflag = ctfFlagStatusRemap[blueflag_id];
	}
	cg.warmup = atoi(CG_ConfigString(CS_WARMUP));

	// Track who the jedi master is
	cgs.jediMaster = atoi(CG_ConfigString(CS_CLIENT_JEDIMASTER));
	cgs.duelWinner = atoi(CG_ConfigString(CS_CLIENT_DUELWINNER));

	const char* str = CG_ConfigString(CS_CLIENT_DUELISTS);

	if (str && str[0])
	{
		char buf[64] = { 0 };
		int c = 0;
		int i = 0;

		while (str[i] && str[i] != '|')
		{
			buf[c] = str[i];
			c++;
			i++;
		}
		buf[c] = 0;

		cgs.duelist1 = atoi(buf);
		c = 0;

		i++;
		while (str[i])
		{
			buf[c] = str[i];
			c++;
			i++;
		}
		buf[c] = 0;

		cgs.duelist2 = atoi(buf);
	}
}

/*
=====================
CG_ShaderStateChanged
=====================
*/
void CG_ShaderStateChanged(void)
{
	char originalShader[MAX_QPATH] = { 0 };
	char newShader[MAX_QPATH] = { 0 };
	char timeOffset[16] = { 0 };

	const char* o = CG_ConfigString(CS_SHADERSTATE);
	while (o && *o)
	{
		char* n = strstr(o, "=");
		if (n && *n)
		{
			strncpy(originalShader, o, n - o);
			originalShader[n - o] = 0;
			n++;
			char* t = strstr(n, ":");
			if (t && *t)
			{
				strncpy(newShader, n, t - n);
				newShader[t - n] = 0;
			}
			else
			{
				break;
			}
			t++;
			o = strstr(t, "@");
			if (o)
			{
				strncpy(timeOffset, t, o - t);
				timeOffset[o - t] = 0;
				o++;
				trap->R_RemapShader(originalShader, newShader, timeOffset);
			}
		}
		else
		{
			break;
		}
	}
}

extern char* cg_customSoundNames[MAX_CUSTOM_SOUNDS];
extern const char* cg_customCombatSoundNames[MAX_CUSTOM_COMBAT_SOUNDS];
extern const char* cg_customExtraSoundNames[MAX_CUSTOM_EXTRA_SOUNDS];
extern const char* cg_customJediSoundNames[MAX_CUSTOM_JEDI_SOUNDS];
extern const char* cg_customDuelSoundNames[MAX_CUSTOM_DUEL_SOUNDS];
extern const char* cg_customCalloutSoundNames[MAX_CUSTOM_CALLOUT_SOUNDS];

static const char* GetCustomSoundForType(const int setType, const int index)
{
	switch (setType)
	{
	case 1:
		return cg_customSoundNames[index];
	case 2:
		return cg_customCombatSoundNames[index];
	case 3:
		return cg_customExtraSoundNames[index];
	case 4:
		return cg_customJediSoundNames[index];
	case 5:
		return bg_customSiegeSoundNames[index];
	case 6:
		return cg_customDuelSoundNames[index];
	case 7:
		return cg_customCalloutSoundNames[index];
	default:
		assert(0);
		return NULL;
	}
}

static void SetCustomSoundForType(clientInfo_t* ci, const int setType, const int index, const sfxHandle_t sfx)
{
	switch (setType)
	{
	case 1:
		ci->sounds[index] = sfx;
		break;
	case 2:
		ci->combatSounds[index] = sfx;
		break;
	case 3:
		ci->extraSounds[index] = sfx;
		break;
	case 4:
		ci->jediSounds[index] = sfx;
		break;
	case 5:
		ci->siegeSounds[index] = sfx;
		break;
	case 6:
		ci->duelSounds[index] = sfx;
		break;
	case 7:
		ci->calloutSounds[index] = sfx;
		break;
	default:
		assert(0);
		break;
	}
}

static void CG_RegisterCustomSounds(clientInfo_t* ci, const int setType, const char* psDir)
{
	int iTableEntries = 0;

	switch (setType)
	{
	case 1:
		iTableEntries = MAX_CUSTOM_SOUNDS;
		break;
	case 2:
		iTableEntries = MAX_CUSTOM_COMBAT_SOUNDS;
		break;
	case 3:
		iTableEntries = MAX_CUSTOM_EXTRA_SOUNDS;
		break;
	case 4:
		iTableEntries = MAX_CUSTOM_JEDI_SOUNDS;
		break;
	case 5:
		iTableEntries = MAX_CUSTOM_SIEGE_SOUNDS;
		break;
	case 6:
		iTableEntries = MAX_CUSTOM_CALLOUT_SOUNDS;
		break;
	default:
		assert(0);
		return;
	}

	for (int i = 0; i < iTableEntries; i++)
	{
		const char* s = GetCustomSoundForType(setType, i);

		if (!s)
		{
			break;
		}

		s++;
		sfxHandle_t hSFX = trap->S_RegisterSound(va("sound/chars/%s/misc/%s", psDir, s));

		if (hSFX == 0)
		{
			char modifiedSound[MAX_QPATH] = { 0 };

			strcpy(modifiedSound, s);
			char* p = strchr(modifiedSound, '.');

			if (p)
			{
				char testNumber[2] = { 0 };
				p--;

				//before we destroy it.. we want to see if this is actually a number.
				//If it isn't a number then don't try decrementing and registering as
				//it will only cause a disk hit (we don't try precaching such files)
				testNumber[0] = *p;
				testNumber[1] = 0;
				if (atoi(testNumber))
				{
					*p = 0;

					strcat(modifiedSound, "1.wav");

					hSFX = trap->S_RegisterSound(va("sound/chars/%s/misc/%s", psDir, modifiedSound));
				}
			}
		}

		SetCustomSoundForType(ci, setType, i, hSFX);
	}
}

void CG_PrecacheNPCSounds(const char* str)
{
	char sEnd[MAX_QPATH] = { 0 };
	char pEnd[MAX_QPATH] = { 0 };
	int i = 0;
	int j = 0;

	int k = 2;

	while (str[k])
	{
		pEnd[k - 2] = str[k];
		k++;
	}
	pEnd[k - 2] = 0;

	while (i < 4) //4 types
	{
		//It would be better if we knew what type this actually was (extra, combat, jedi, etc).
		//But that would require extra configstring indexing and that is a bad thing.

		while (j < MAX_CUSTOM_SOUNDS)
		{
			const char* s = GetCustomSoundForType(i + 1, j);

			if (s && s[0])
			{
				//whatever it is, try registering it under this folder.
				k = 1;
				while (s[k])
				{
					sEnd[k - 1] = s[k];
					k++;
				}
				sEnd[k - 1] = 0;

				trap->S_Shutup(qtrue);
				trap->S_RegisterSound(va("sound/chars/%s/misc/%s", pEnd, sEnd));
				trap->S_Shutup(qfalse);
			}
			else
			{
				//move onto the next set
				break;
			}

			j++;
		}

		j = 0;
		i++;
	}
}

void CG_HandleNPCSounds(const centity_t* cent)
{
	if (!cent->npcClient)
	{
		return;
	}

	//standard
	if (cent->currentState.csSounds_Std)
	{
		const char* s = CG_ConfigString(CS_SOUNDS + cent->currentState.csSounds_Std);

		if (s && s[0])
		{
			char sEnd[MAX_QPATH] = { 0 };
			int i = 2;
			int j = 0;

			//Parse past the initial "*" which indicates this is a custom sound, and the $ which indicates
			//it is an NPC custom sound dir.
			while (s[i])
			{
				sEnd[j] = s[i];
				j++;
				i++;
			}
			sEnd[j] = 0;

			CG_RegisterCustomSounds(cent->npcClient, 1, sEnd);
		}
	}
	else
	{
		memset(&cent->npcClient->sounds, 0, sizeof cent->npcClient->sounds);
	}

	//combat
	if (cent->currentState.csSounds_Combat)
	{
		const char* s = CG_ConfigString(CS_SOUNDS + cent->currentState.csSounds_Combat);

		if (s && s[0])
		{
			char sEnd[MAX_QPATH] = { 0 };
			int i = 2;
			int j = 0;

			//Parse past the initial "*" which indicates this is a custom sound, and the $ which indicates
			//it is an NPC custom sound dir.
			while (s[i])
			{
				sEnd[j] = s[i];
				j++;
				i++;
			}
			sEnd[j] = 0;

			CG_RegisterCustomSounds(cent->npcClient, 2, sEnd);
		}
	}
	else
	{
		memset(&cent->npcClient->combatSounds, 0, sizeof cent->npcClient->combatSounds);
	}

	//extra
	if (cent->currentState.csSounds_Extra)
	{
		const char* s = CG_ConfigString(CS_SOUNDS + cent->currentState.csSounds_Extra);

		if (s && s[0])
		{
			char sEnd[MAX_QPATH] = { 0 };
			int i = 2;
			int j = 0;

			//Parse past the initial "*" which indicates this is a custom sound, and the $ which indicates
			//it is an NPC custom sound dir.
			while (s[i])
			{
				sEnd[j] = s[i];
				j++;
				i++;
			}
			sEnd[j] = 0;

			CG_RegisterCustomSounds(cent->npcClient, 3, sEnd);
		}
	}
	else
	{
		memset(&cent->npcClient->extraSounds, 0, sizeof cent->npcClient->extraSounds);
	}

	//jedi
	if (cent->currentState.csSounds_Jedi)
	{
		const char* s = CG_ConfigString(CS_SOUNDS + cent->currentState.csSounds_Jedi);

		if (s && s[0])
		{
			char sEnd[MAX_QPATH] = { 0 };
			int i = 2;
			int j = 0;

			//Parse past the initial "*" which indicates this is a custom sound, and the $ which indicates
			//it is an NPC custom sound dir.
			while (s[i])
			{
				sEnd[j] = s[i];
				j++;
				i++;
			}
			sEnd[j] = 0;

			CG_RegisterCustomSounds(cent->npcClient, 4, sEnd);
		}
	}
	else
	{
		memset(&cent->npcClient->jediSounds, 0, sizeof cent->npcClient->jediSounds);
	}

	//jedi
	if (cent->currentState.csSounds_Custom)
	{
		const char* s = CG_ConfigString(CS_SOUNDS + cent->currentState.csSounds_Custom);

		if (s && s[0])
		{
			char sEnd[MAX_QPATH] = { 0 };
			int i = 2;
			int j = 0;

			//Parse past the initial "*" which indicates this is a custom sound, and the $ which indicates
			//it is an NPC custom sound dir.
			while (s[i])
			{
				sEnd[j] = s[i];
				j++;
				i++;
			}
			sEnd[j] = 0;

			CG_RegisterCustomSounds(cent->npcClient, 4, sEnd);
		}
	}
	else
	{
		memset(&cent->npcClient->calloutSounds, 0, sizeof cent->npcClient->calloutSounds);
	}
}

int CG_HandleAppendedSkin(const char* modelName);
void CG_CacheG2AnimInfo(const char* modelName);

// nmckenzie: DUEL_HEALTH - fixme - we could really clean this up immensely with some helper functions.
static void SetDuelistHealthsFromConfigString(const char* str)
{
	char buf[64] = { 0 };
	int c = 0;
	int i = 0;

	while (str[i] && str[i] != '|')
	{
		buf[c] = str[i];
		c++;
		i++;
	}
	buf[c] = 0;

	cgs.duelist1health = atoi(buf);

	c = 0;
	i++;
	while (str[i] && str[i] != '|')
	{
		buf[c] = str[i];
		c++;
		i++;
	}
	buf[c] = 0;

	cgs.duelist2health = atoi(buf);

	c = 0;
	i++;
	if (str[i] == '!')
	{
		// we only have 2 duelists, apparently.
		cgs.duelist3health = -1;
		return;
	}

	while (str[i] && str[i] != '|')
	{
		buf[c] = str[i];
		c++;
		i++;
	}
	buf[c] = 0;

	cgs.duelist3health = atoi(buf);
}

/*
================
CG_ConfigStringModified

================
*/
extern int cgSiegeRoundState;
extern int cgSiegeRoundTime;
void CG_ParseSiegeObjectiveStatus(const char* str);
void CG_ParseWeatherEffect(const char* str);
extern void CG_ParseSiegeState(const char* str); //cg_main.c
extern int cg_beatingSiegeTime;
extern int cg_siegeWinTeam;
void CG_CameraParse(void);

static void CG_ConfigStringModified(void)
{
#endif
	const int num = atoi(CG_Argv(1));

	// get the gamestate from the client system, which will have the
	// new configstring already integrated
	cgi_GetGameState(&cgs.gameState);

	// look up the individual string that was modified
	const char* str = CG_ConfigString(num);

	// do something with it if necessary
#ifdef SP_GAME
	if (num == CS_ITEMS)
	{
		for (int i = 1; i < bg_numItems; i++)
		{
			if (str[i] == '1')
			{
				if (bg_itemlist[i].classname)
				{
					CG_RegisterItemSounds(i);
					CG_RegisterItemVisuals(i);
				}
			}
		}
	}
	else if (num == CS_MUSIC)
	{
		CG_StartMusic(qtrue);
	}
	else if (num == CS_SERVERINFO)
	{
		CG_ParseServerinfo();
#else
	if (num == CS_MUSIC)
	{
		CG_StartMusic(qtrue);
	}
	else if (num == CS_SERVERINFO)
	{
		CG_ParseServerinfo();
	}
	else if (num == CS_WARMUP)
	{
		CG_ParseWarmup();
	}
	else if (num == CS_SCORES1)
	{
		cgs.scores1 = atoi(str);
	}
	else if (num == CS_SCORES2)
	{
		cgs.scores2 = atoi(str);
	}
	else if (num == CS_CLIENT_JEDIMASTER)
	{
		cgs.jediMaster = atoi(str);
	}
	else if (num == CS_CLIENT_DUELWINNER)
	{
		cgs.duelWinner = atoi(str);
	}
	else if (num == CS_CLIENT_DUELISTS)
	{
		char buf[64] = { 0 };
		int c = 0;
		int i = 0;

		while (str[i] && str[i] != '|')
		{
			buf[c] = str[i];
			c++;
			i++;
		}
		buf[c] = 0;

		cgs.duelist1 = atoi(buf);
		c = 0;

		i++;
		while (str[i] && str[i] != '|')
		{
			buf[c] = str[i];
			c++;
			i++;
		}
		buf[c] = 0;

		cgs.duelist2 = atoi(buf);

		if (str[i])
		{
			c = 0;
			i++;

			while (str[i])
			{
				buf[c] = str[i];
				c++;
				i++;
			}
			buf[c] = 0;

			cgs.duelist3 = atoi(buf);
		}
	}
	else if (num == CS_CLIENT_DUELHEALTHS)
	{
		// nmckenzie: DUEL_HEALTH
		SetDuelistHealthsFromConfigString(str);
	}
	else if (num == CS_LEVEL_START_TIME)
	{
		cgs.levelStartTime = atoi(str);
	}
	else if (num == CS_VOTE_TIME)
	{
		cgs.voteTime = atoi(str);
		cgs.voteModified = qtrue;
	}
	else if (num == CS_VOTE_YES)
	{
		cgs.voteYes = atoi(str);
		cgs.voteModified = qtrue;
	}
	else if (num == CS_VOTE_NO)
	{
		cgs.voteNo = atoi(str);
		cgs.voteModified = qtrue;
	}
	else if (num == CS_VOTE_STRING)
	{
		Q_strncpyz(cgs.voteString, str, sizeof cgs.voteString);
	}
	else if (num >= CS_TEAMVOTE_TIME && num <= CS_TEAMVOTE_TIME + 1)
	{
		cgs.teamVoteTime[num - CS_TEAMVOTE_TIME] = atoi(str);
		cgs.teamVoteModified[num - CS_TEAMVOTE_TIME] = qtrue;
	}
	else if (num >= CS_TEAMVOTE_YES && num <= CS_TEAMVOTE_YES + 1)
	{
		cgs.teamVoteYes[num - CS_TEAMVOTE_YES] = atoi(str);
		cgs.teamVoteModified[num - CS_TEAMVOTE_YES] = qtrue;
	}
	else if (num >= CS_TEAMVOTE_NO && num <= CS_TEAMVOTE_NO + 1)
	{
		cgs.teamVoteNo[num - CS_TEAMVOTE_NO] = atoi(str);
		cgs.teamVoteModified[num - CS_TEAMVOTE_NO] = qtrue;
	}
	else if (num >= CS_TEAMVOTE_STRING && num <= CS_TEAMVOTE_STRING + 1)
	{
		Q_strncpyz(cgs.teamVoteString[num - CS_TEAMVOTE_STRING], str, sizeof cgs.teamVoteString);
	}
	else if (num == CS_INTERMISSION)
	{
		cg.intermissionStarted = atoi(str);
#endif
	}
	else if (num >= CS_MODELS && num < CS_MODELS + MAX_MODELS)
	{
#ifdef SP_GAME
		CG_ClosedModelMake(str); // (one the game draws closed: made first)
		cgs.model_draw[num - CS_MODELS] = cgi_R_RegisterModel(str);
		//		OutputDebugString(va("### CG_ConfigStringModified(): cgs.model_draw[%d] = \"%s\"\n",num-CS_MODELS,str));
		// GHOUL2 Insert start
	}
	else if (num >= CS_CHARSKINS && num < CS_CHARSKINS + MAX_CHARSKINS)
	{
		cgs.skins[num - CS_CHARSKINS] = cgi_R_RegisterSkin(str);
#else
		char modelName[MAX_QPATH] = { 0 };
		strcpy(modelName, str);
		if (strstr(modelName, ".glm") || modelName[0] == '$')
		{
			//Check to see if it has a custom skin attached.
			CG_HandleAppendedSkin(modelName);
			CG_CacheG2AnimInfo(modelName);
		}

		if (modelName[0] != '$' && modelName[0] != '@')
		{
			//don't register vehicle names and saber names as models.
			CG_ClosedModelMake(modelName);
			cgs.game_models[num - CS_MODELS] = trap->R_RegisterModel(modelName);
		}
		else
		{
			cgs.game_models[num - CS_MODELS] = 0;
		}
#endif
		// Ghoul2 Insert end
	}
	else if (num >= CS_SOUNDS && num < CS_SOUNDS + MAX_SOUNDS)
	{
		if (str[0] != '*')
		{
#ifdef SP_GAME
			cgs.sound_precache[num - CS_SOUNDS] = cgi_S_RegisterSound(str);
#else
			// player specific sounds don't register here
			cgs.gameSounds[num - CS_SOUNDS] = trap->S_RegisterSound(str);
		}
		else if (str[1] == '$')
		{
			//an NPC soundset
			CG_PrecacheNPCSounds(str);
#endif
		}
	}
	else if (num >= CS_EFFECTS && num < CS_EFFECTS + MAX_FX)
	{
#ifdef SP_GAME
		theFxScheduler.RegisterEffect(str);
#else
		if (str[0] == '*')
		{
			//it's a special global weather effect
			CG_ParseWeatherEffect(str);
			cgs.gameEffects[num - CS_EFFECTS] = 0;
		}
		else if (!str[0])
		{
			// blanked (an old server weather string, see the game's G_SetWeather)
			cgs.gameEffects[num - CS_EFFECTS] = 0;
		}
		else
		{
			cgs.gameEffects[num - CS_EFFECTS] = trap->FX_RegisterEffect(str);
		}
	}
	else if (num >= CS_SIEGE_STATE && num < CS_SIEGE_STATE + 1)
	{
		if (str[0])
		{
			CG_ParseSiegeState(str);
		}
	}
	else if (num >= CS_SIEGE_WINTEAM && num < CS_SIEGE_WINTEAM + 1)
	{
		if (str[0])
		{
			cg_siegeWinTeam = atoi(str);
		}
	}
	else if (num >= CS_SIEGE_OBJECTIVES && num < CS_SIEGE_OBJECTIVES + 1)
	{
		CG_ParseSiegeObjectiveStatus(str);
	}
	else if (num >= CS_SIEGE_TIMEOVERRIDE && num < CS_SIEGE_TIMEOVERRIDE + 1)
	{
		cg_beatingSiegeTime = atoi(str);
		CG_SetSiegeTimerCvar(cg_beatingSiegeTime);
#endif
	}
	else if (num >= CS_PLAYERS && num < CS_PLAYERS + MAX_CLIENTS)
	{
#ifdef SP_GAME
		CG_NewClientinfo(num - CS_PLAYERS);
		CG_RegisterClientModels(num - CS_PLAYERS);
#else
		CG_NewClientInfo(num - CS_PLAYERS, qtrue);
		CG_BuildSpectatorString();
	}
	else if (num == CS_FLAGSTATUS)
	{
		if (cgs.gametype == GT_CTF || cgs.gametype == GT_CTY)
		{
			// format is rb where its red/blue, 0 is at base, 1 is taken, 2 is dropped
			const int redflagId = str[0] - '0', blueflagId = str[1] - '0';

			if (redflagId >= 0 && redflagId < ARRAY_LEN(ctfFlagStatusRemap))
				cgs.redflag = ctfFlagStatusRemap[redflagId];

			if (blueflagId >= 0 && blueflagId < ARRAY_LEN(ctfFlagStatusRemap))
				cgs.blueflag = ctfFlagStatusRemap[blueflagId];
		}
	}
	else if (num == CS_SHADERSTATE)
	{
		CG_ShaderStateChanged();
#endif
	}
	else if (num >= CS_LIGHT_STYLES && num < CS_LIGHT_STYLES + MAX_LIGHT_STYLES * 3)
	{
		CG_SetLightstyle(num - CS_LIGHT_STYLES);
	}
#ifdef SP_GAME
	else if (num >= CS_WORLD_FX && num < CS_WORLD_FX + MAX_WORLD_FX)
	{
		cgi_RE_WorldEffectCommand(str);
	}
}

static void CG_CenterPrint_f()
{
	CG_CenterPrint(CG_Argv(1), SCREEN_HEIGHT * 0.25);
}

// A center print that also shows during a cutscene camera (cg_draw.cpp): the Pazaak notices (g_pazaak.cpp)
int cg_pazaakPrintTime = 0;

static void CG_PazaakPrint_f()
{
	CG_CenterPrint(CG_Argv(1), SCREEN_HEIGHT * 0.25);
	cg_pazaakPrintTime = cg.centerPrintTime;
}

static void CG_Print_f()
{
	CG_Printf("%s", CG_Argv(1));
}

static void CG_CaptionText_f()
{
	const sfxHandle_t sound = atoi(CG_Argv(2));

	CG_CaptionText(CG_Argv(1), sound >= 0 && sound < MAX_SOUNDS ? cgs.sound_precache[sound] : NULL_SOUND);
}

static void CG_ScrollText_f()
{
	CG_ScrollText(CG_Argv(1), SCREEN_WIDTH - 16);
}

static void CG_LCARSText_f()
{
	CG_Printf("CG_LCARSText() being called. Tell Ste\n" "String: \"%s\"\n", CG_Argv(1));
}

static void CG_ClientLevelShot_f()
{
	// clientLevelShot is sent before taking a special screenshot for
	// the menu system during development
	cg.levelShot = qtrue;
}

using serverCommand_t = struct serverCommand_s
{
	const char* cmd;
	void (*func)();
};
#else
	else if (num == CS_CAMERA)
	{
		CG_CameraParse();
	}
	else if (num == CS_CLOTH_ZONES)
	{
		CG_ClothWindZones();	// a pusher was switched on or off (cg_clothFans)
	}
	else if (num == CS_MAP_STATICS)
	{
		CG_MapStaticsUpdate();	// a crate of the map became a thing (g_things.c), or the list began anew
	}
	else if (num == CS_MAP_CRATES)
	{
		CG_MapCratesUpdate();	// a big crate of the map's brushes became a thing (g_things.c), or the list began anew
	}
}

//frees all ghoul2 stuff and npc stuff from a centity -rww
void CG_KillCEntityG2(const int entNum)
{
	clientInfo_t* ci = NULL;
	centity_t* cent = &cg_entities[entNum];

	if (entNum < MAX_CLIENTS)
	{
		ci = &cgs.clientinfo[entNum];
	}
	else
	{
		ci = cent->npcClient;
	}

	if (ci)
	{
		if (ci == cent->npcClient)
		{
			//never going to be != cent->ghoul2, unless cent->ghoul2 has already been removed (and then this ptr is not valid)
			ci->ghoul2Model = NULL;
		}
		else if (ci->ghoul2Model == cent->ghoul2)
		{
			ci->ghoul2Model = NULL;
		}
		else if (ci->ghoul2Model && trap->G2_HaveWeGhoul2Models(ci->ghoul2Model))
		{
			trap->G2API_CleanGhoul2Models(&ci->ghoul2Model);
			ci->ghoul2Model = NULL;
		}

		//Clean up any weapon instances for custom saber stuff
		int j = 0;
		while (j < MAX_SABERS)
		{
			if (ci->ghoul2Weapons[j] && trap->G2_HaveWeGhoul2Models(ci->ghoul2Weapons[j]))
			{
				trap->G2API_CleanGhoul2Models(&ci->ghoul2Weapons[j]);
				ci->ghoul2Weapons[j] = NULL;
			}
			if (ci->ghoul2HolsterWeapons[j] && trap->G2_HaveWeGhoul2Models(ci->ghoul2HolsterWeapons[j]))
			{
				trap->G2API_CleanGhoul2Models(&ci->ghoul2HolsterWeapons[j]);
				ci->ghoul2HolsterWeapons[j] = NULL;
			}

			j++;
		}
	}

	if (cent->ghoul2 && trap->G2_HaveWeGhoul2Models(cent->ghoul2))
	{
		trap->G2API_CleanGhoul2Models(&cent->ghoul2);
		cent->ghoul2 = NULL;
	}

	if (cent->grip_arm && trap->G2_HaveWeGhoul2Models(cent->grip_arm))
	{
		trap->G2API_CleanGhoul2Models(&cent->grip_arm);
		cent->grip_arm = NULL;
	}

	if (cent->frame_hold && trap->G2_HaveWeGhoul2Models(cent->frame_hold))
	{
		trap->G2API_CleanGhoul2Models(&cent->frame_hold);
		cent->frame_hold = NULL;
	}

	if (cent->npcClient)
	{
		CG_DestroyNPCClient(&cent->npcClient);
	}

	cent->isRagging = qfalse; //just in case.
	cent->ikStatus = qfalse;

	cent->localAnimIndex = 0;
	cent->animIndexGhoul2 = NULL; // a kept player instance gets its own animation set again (CG_PlayerCheckAnimIndex)
}

static void CG_KillCEntityInstances(void)
{
	int i = 0;

	while (i < MAX_GENTITIES)
	{
		centity_t* cent = &cg_entities[i];

		if (i >= MAX_CLIENTS && cent->currentState.number == i)
		{
			//do not clear G2 instances on client ents, they are constant
			CG_KillCEntityG2(i);
		}

		cent->bolt1 = 0;
		cent->bolt2 = 0;
		cent->bolt3 = 0;
		cent->bolt4 = 0;

		cent->bodyHeight = 0; //SABER_LENGTH_MAX;
		//cent->saberExtendTime = 0;

		cent->boltInfo = 0;

		cent->frame_minus1_refreshed = 0;
		cent->frame_minus2_refreshed = 0;
		cent->dustTrailTime = 0;
		cent->ghoul2weapon = NULL;
		//cent->torsoBolt = 0;
		cent->trailTime = 0;
		cent->frame_hold_time = 0;
		cent->frame_hold_refreshed = 0;
		cent->trickAlpha = 0;
		cent->trickAlphaTime = 0;
		VectorClear(cent->turAngles);
		cent->weapon = 0;
		cent->teamPowerEffectTime = 0;
		cent->teamPowerType = 0;
		cent->numLoopingSounds = 0;

		cent->localAnimIndex = 0;
		cent->animIndexGhoul2 = NULL; // a kept player instance gets its own animation set again (CG_PlayerCheckAnimIndex)

		i++;
	}
}

/*
===============
CG_MapRestart

The server has issued a map_restart, so the next snapshot
is completely new and should not be interpolated to.

A tournament restart will clear everything, but doesn't
require a reload of all the media
===============
*/
extern void CG_SceneSkip_f(void); // cg_draw.c (a mission's scene is being skipped, 2026-12-24)
extern void CG_SceneSkipStop(void);

static void CG_MapRestart(void)
{
	if (cg_showMiss.integer)
	{
		trap->Print("CG_MapRestart\n");
	}

	trap->R_ClearDecals();

	CG_SceneSkipStop(); // (Missions: ... and none of its scenes is being skipped)
	CG_Credits_Stop(); // (Missions: the map starts again, its closing credits are off)
	memset(cg_scriptFace, 0, sizeof cg_scriptFace); // (a script's faces: new figures)
	CG_SubtitleStop();

	CG_InitLocalEntities();
	CG_InitMarkPolys();
	CG_KillCEntityInstances();

	// make sure the "3 frags left" warnings play again
	cg.fraglimitWarnings = 0;

	cg.timelimitWarnings = 0;

	cg.intermissionStarted = qfalse;

	cgs.voteTime = 0;

	cg.mapRestart = qtrue;

	CG_StartMusic(qtrue);

	trap->S_ClearLoopingSounds();

	// we really should clear more parts of cg here and stop sounds

	// play the "fight" sound if this is a restart without warmup
	if (cg.warmup == 0 && cgs.gametype != GT_SIEGE && cgs.gametype != GT_POWERDUEL/* && cgs.gametype == GT_DUEL */)
	{
		trap->S_StartLocalSound(cgs.media.countFightSound, CHAN_ANNOUNCER);
		CG_CenterPrint(CG_GetStringEdString("MP_SVGAME", "BEGIN_DUEL"), 120, GIANTCHAR_WIDTH * 2);
	}
}

/*
=================
CG_RemoveChatEscapeChar
=================
*/
static void CG_RemoveChatEscapeChar(char* text)
{
	int l = 0;
	for (int i = 0; text[i]; i++)
	{
		if (text[i] == '\x19')
			continue;
		text[l++] = text[i];
	}
	text[l] = '\0';
}

#define MAX_STRINGED_SV_STRING 1024	// this is an quake-engine limit, not a StringEd limit

// "@@@<ref>" in a server print: tried as MP_SVGAME_<ref>, then SJE_MENUS_<ref>, SP_INGAME_<ref>, then <ref> as the whole
// key ("OBJECTIVES_<name>" for the mission objectives, "SP_INGAME_<name>"). A missing string comes back as "??..."
static void CG_SVStringEdLookup(const char* ref, char* out, const int outSize)
{
	static const char* packages[] = { "MP_SVGAME", "SJE_MENUS", "SP_INGAME" };
	char text[MAX_STRINGED_SV_STRING] = { 0 };

	if (outSize <= 0)
	{
		return;
	}

	for (int p = 0; p < (int)ARRAY_LEN(packages); p++)
	{
		trap->SE_GetStringTextString(va("%s_%s", packages[p], ref), text, sizeof text);
		if (text[0] && !(text[0] == '?' && text[1] == '?'))
		{
			Q_strncpyz(out, text, outSize);
			return;
		}
	}

	trap->SE_GetStringTextString(ref, text, sizeof text);
	if (text[0] == '?' && text[1] == '?' && !Q_stricmpn(ref, "SP_INGAME_", 10))
	{ // an SP text the SP package lacks (the mission failed reasons JAN, LANDO, WARDEN, LADYLUCK2: "??" under the red
		// "Mission Failed"): MP's own package has the JKO mission texts as MD_MP_GAME_<name>
		char mdText[MAX_STRINGED_SV_STRING] = { 0 };

		trap->SE_GetStringTextString(va("MD_MP_GAME_%s", ref + 10), mdText, sizeof mdText);
		if (mdText[0] && !(mdText[0] == '?' && mdText[1] == '?'))
		{
			Q_strncpyz(out, mdText, outSize);
			return;
		}
		if (!Q_stricmpn(ref, "SP_INGAME_MISSIONFAILED_", 24))
		{
			// a mission failed reason no package knows (a new map, or a language without MP's texts): leave the line
			// empty under the red "Mission Failed" instead of "??"
			out[0] = '\0';
			return;
		}
	}
	Q_strncpyz(out, text, outSize);
}

static void CG_CheckSVStringEdRef(char* buf, const char* str)
{
	//I don't really like doing this. But it utilizes the system that was already in place.
	int i = 0;
	int b = 0;

	if (!str || !str[0])
	{
		if (str)
		{
			strcpy(buf, str);
		}
		return;
	}

	strcpy(buf, str);

	const int strLen = strlen(str);

	if (strLen >= MAX_STRINGED_SV_STRING)
	{
		return;
	}

	while (i < strLen && str[i])
	{
		const qboolean gotStrip = qfalse;

		if (str[i] == '@' && i + 1 < strLen)
		{
			if (str[i + 1] == '@' && i + 2 < strLen)
			{
				if (str[i + 2] == '@' && i + 3 < strLen)
				{
					//@@@ should mean to insert a StringEd reference here, so insert it into buf at the current place
					char stringRef[MAX_STRINGED_SV_STRING] = { 0 };
					int r = 0;

					while (i < strLen && str[i] == '@')
					{
						i++;
					}

					while (i < strLen && str[i] && str[i] != ' ' && str[i] != ':' && str[i] != '.' && str[i] != '\n')
					{
						stringRef[r] = str[i];
						r++;
						i++;
					}
					stringRef[r] = 0;

					buf[b] = 0;
					CG_SVStringEdLookup(stringRef, &buf[b], MAX_STRINGED_SV_STRING - b);
					b = strlen(buf);
				}
			}
		}

		if (!gotStrip)
		{
			buf[b] = str[i];
			b++;
		}
		i++;
	}

	buf[b] = 0;
}

static void CG_BodyQueueCopy(centity_t* cent, const int clientNum, const int knownWeapon)
{
	const int flags = BONE_ANIM_OVERRIDE_FREEZE;

	if (cent->ghoul2)
	{
		trap->G2API_CleanGhoul2Models(&cent->ghoul2);
	}

	if (clientNum < 0 || clientNum >= MAX_CLIENTS)
	{
		return;
	}

	centity_t* source = &cg_entities[clientNum];

	if (!source)
	{
		return;
	}

	if (!source->ghoul2)
	{
		return;
	}

	cent->isRagging = qfalse; //reset in case it's still set from another body that was in this cent slot.
	cent->ownerRagging = source->isRagging;
	cent->saberStuckNoRag = source->saberStuckNoRag; // a saber was stuck in it: the corpse gets no ragdoll either (DH 2026-11-01)
	source->saberStuckNoRag = qfalse;
	//if the owner was in ragdoll state, then we want to go into it too right away.

#if 0
	VectorCopy(source->lerpOriginOffset, cent->lerpOriginOffset);
#endif

	cent->bodyFadeTime = 0;
	cent->bodyHeight = 0;

	cent->dustTrailTime = source->dustTrailTime;

	trap->G2API_DuplicateGhoul2Instance(source->ghoul2, &cent->ghoul2);

	// SJE: the corpse uses the animation set (skeleton) of the player it was copied from. It stayed 0 (_humanoid), so a
	// corpse of an own-skeleton model (rockettrooper.gla...) passed the humanoid test in CG_RagDoll and the ragdoll was
	// started on bones its GLA does not have (Debug assert in G2_Set_Bone_Anim_No_BS), and the death frames came from
	// the _humanoid table.
	cent->localAnimIndex = source->localAnimIndex;
	cent->eventAnimIndex = source->eventAnimIndex;

	if (source->isRagging)
	{
		//just reset it now.
		source->isRagging = qfalse;
		trap->G2API_SetRagDoll(source->ghoul2, NULL); //calling with null parms resets to no ragdoll.
	}

	//either force the weapon from when we died or remove it if it was a dropped weapon
	if (knownWeapon > WP_BRYAR_PISTOL && trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, 1))
	{
		trap->G2API_RemoveGhoul2Model(&cent->ghoul2, 1);
	}
	else if (trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, 1))
	{
		trap->G2API_CopySpecificGhoul2Model(CG_G2WeaponInstance(cent, knownWeapon), 0, cent->ghoul2, 1);
	}

	if (!cent->ownerRagging)
	{
		animation_t* anim = NULL;
		int aNum = 0;
		qboolean fallBack = qfalse;

		//anim = &bgAllAnims[cent->localAnimIndex].anims[ cent->currentState.torsoAnim ];
		if (!BG_InDeathAnim(source->currentState.torsoAnim))
		{
			//then just snap the corpse into a default
			anim = &bgAllAnims[source->localAnimIndex].anims[BOTH_DEAD1];
			fallBack = qtrue;
		}
		else
		{
			anim = &bgAllAnims[source->localAnimIndex].anims[source->currentState.torsoAnim];
		}
		// SJE: a skeleton without this death anim (gonk and other droids: 0 frames) made the frame below -1 (Debug assert
		// startFrame >= 0 in G2_Get_Bone_Anim via CG_TriggerAnimSounds when the corpse was drawn; a bad frame in Release):
		// its BOTH_DEAD1 then, else its standing pose
		if (anim->numFrames <= 0)
		{
			anim = &bgAllAnims[source->localAnimIndex].anims[BOTH_DEAD1];
			fallBack = qtrue;
			if (anim->numFrames <= 0)
			{
				anim = &bgAllAnims[source->localAnimIndex].anims[BOTH_STAND1];
			}
		}
		const float animSpeed = anim->frameLerp ? 50.0f / anim->frameLerp : 1.0f;

		if (!fallBack)
		{
			//this will just set us to the last frame of the animation, in theory
			aNum = cgs.clientinfo[source->currentState.number].frame + 1;

			while (aNum >= anim->firstFrame + anim->numFrames)
			{
				aNum--;
			}

			if (aNum < anim->firstFrame) // SJE: was firstFrame - 1, which let frame -1 through for an anim at frame 0
			{
				//wrong animation...?
				aNum = anim->firstFrame + anim->numFrames - 1;
			}
		}
		else
		{
			aNum = anim->firstFrame;
		}

		const int eFrame = anim->firstFrame + anim->numFrames;

		if (anim->numFrames > 0) // else (no anim at all) it keeps the pose copied from the player
		{
			trap->G2API_SetBoneAnim(cent->ghoul2, 0, "model_root", aNum, eFrame, flags, animSpeed, cg.time, -1, 150);
			if (BG_AnimSetIsHumanoidLike(cent->localAnimIndex))
			{
				// SJE: only humanoid skeletons have these bones (creatures and droids are animated by model_root alone)
				trap->G2API_SetBoneAnim(cent->ghoul2, 0, "upper_lumbar", aNum, eFrame, flags, animSpeed, cg.time, -1, 150);
				trap->G2API_SetBoneAnim(cent->ghoul2, 0, "Motion", aNum, eFrame, flags, animSpeed, cg.time, -1, 150);
			}
		}
	}

	//After we create the bodyqueue, regenerate any limbs on the real instance
	if (source->torsoBolt)
	{
		CG_ReattachLimb(source);
	}
}

void CG_SiegeBriefingDisplay(int team, int dontshow);
void CG_ParseSiegeExtendedData(void);

static void CG_SiegeBriefingDisplay_f(void)
{
	CG_SiegeBriefingDisplay(atoi(CG_Argv(1)), 0);
}

static void CG_SiegeClassSelect_f(void)
{
	//Well, I want it to come up even if the briefing display is up.
	trap->OpenUIMenu(UIMENU_CLASSSEL); //UIMENU_CLASSSEL
}

qboolean InBriefing = qfalse; //flag to let the client know that we're showing a briefing
qboolean InCinematic = qfalse; //flag to indicate we're watching a ROQ.
int CinematicNum;
int CinematicStart; // since this real time
// (2026-12-20) the opening video "video/jk0101_sw.roq" has the text crawl over it, as in SP (CG_CinematicTextCrawl,
// cg_view.c): the crawl's picture (0: this video has none), its clock in ms, the real time of its last frame, and
// the theme while it has still to start
qhandle_t CinematicCrawlShader = 0;
float CinematicCrawlTime = 0.0f;
int CinematicCrawlLast = 0;
sfxHandle_t CinematicCrawlTheme = 0;
extern void CG_CinematicCrawlEnd(void);

static void CG_menubrief_f(void)
{
	InBriefing = qtrue;
	trap->Cvar_Set("ui_menubrief", CG_Argv(1));
	trap->OpenUIMenu(UIMENU_BRIEFING);
}

static void CG_AdminMenu_f(void)
{
	trap->OpenUIMenu(UIMENU_ADMIN);
}

static void CG_inGameCinematic_f(void)
{
	fileHandle_t file = 0;
	char name[MAX_STRING_CHARS] = { 0 };
	int bits = 0;
	qhandle_t crawl = 0;
	strcpy(name, va("video/%s.roq", CG_Argv(1)));

	//precashe the file?
	trap->FS_Open(name, &file, FS_READ); // trigger the file copy
	if (file)
	{
		trap->FS_Close(file);
	}

	if (InCinematic)
	{
		// (2026-12-20) the next video comes while one is still up (the map started again): that one is closed first
		trap->CIN_StopCinematic(CinematicNum);
		CG_CinematicCrawlEnd();
	}
	if (!Q_stricmp(name, "video/jk0101_sw.roq"))
	{
		// (2026-12-20) the video with the text crawl over it, as SP's PlayCinematic (code/client/cl_cin.cpp)
		char language[MAX_QPATH] = { 0 };

		if (com_outcast.integer == 1)
		{
			crawl = trap->R_RegisterShaderNoMip("menu/video/tc_engl"); //outcast version of text crawl
		}
		else
		{
			trap->Cvar_VariableStringBuffer("se_language", language, sizeof language);
			if (language[0])
			{
				crawl = trap->R_RegisterShaderNoMip(va("menu/video/tc_%s", language)); //academy version of text crawl
			}
		}
		if (!crawl)
		{
			crawl = trap->R_RegisterShaderNoMip("menu/video/tc_english"); //failed, so go back to english
		}
		if (crawl)
		{
			bits |= CIN_hold; // (its last picture, the stars, stays under the crawl)
		}
	}

	CinematicNum = trap->CIN_PlayCinematic(name, 0, 0, 0, 0, bits);
	if (CinematicNum < 0)
	{
		// (2026-12-20) no such video: the game goes on at once. Before, the screen stood still until a key was pressed.
		CinematicNum = 0;
		InCinematic = qfalse;
		trap->SendClientCommand("EndCinematic");
		return;
	}
	trap->CIN_RunCinematic(CinematicNum);
	trap->CIN_SetExtents(CinematicNum, 0, 0, 640, 480);
	trap->CIN_DrawCinematic(CinematicNum);
	InCinematic = qtrue;
	CinematicStart = trap->Milliseconds();
	if (crawl)
	{
		CinematicCrawlShader = crawl;
		CinematicCrawlTime = 0.0f;
		CinematicCrawlLast = trap->Milliseconds();
		// the theme in place of the map's music: a sound as in SP (the file is mono, the music player takes stereo
		// only). CG_DrawActiveFrame starts it - a sound that starts while the in-game menu is open is dropped
		trap->S_StopBackgroundTrack();
		CinematicCrawlTheme = trap->S_RegisterSound("music/cinematic_1");
	}
}

static void CG_LMSWin_f(void)
{
	trap->S_StartLocalSound(cgs.media.winnerSound, CHAN_ANNOUNCER);
}

static void CG_LMSLose_f(void)
{
	trap->S_StartLocalSound(cgs.media.loserSound, CHAN_ANNOUNCER);
}

static void CG_SiegeProfileMenu_f(void)
{
	if (!cg.demoPlayback)
	{
		trap->Cvar_Set("ui_myteam", "3");
		trap->OpenUIMenu(UIMENU_PLAYERCONFIG); //UIMENU_CLASSSEL
	}
}

qboolean cg_joinMenu = qfalse; // the join menu after a SOLO mission's intro is open (cg_view.c)
static void CG_NewForceRank_f(void)
{
	if (trap->Cmd_Argc() < 3)
	{
#ifdef _DEBUG
		trap->Print("WARNING: Invalid newForceRank string\n");
#endif
		return;
	}

	const int newRank = atoi(CG_Argv(1));
	const int doMenu = atoi(CG_Argv(2));
	const int setTeam = atoi(CG_Argv(3));

	trap->Cvar_Set("ui_rankChange", va("%i", newRank));

	trap->Cvar_Set("ui_myteam", va("%i", setTeam));

	if (!(trap->Key_GetCatcher() & KEYCATCH_UI) && doMenu && !cg.demoPlayback)
	{
		if (doMenu == 2)
		{
			// (Missions: he is in the game already - with the buttons of one who joins, and the game waits, 2026-12-24)
			cg_joinMenu = qtrue;
			trap->Cvar_Set("ui_myteam", va("%i", TEAM_SPECTATOR));
			trap->Cvar_Set("cl_paused", "1");
		}
		trap->OpenUIMenu(UIMENU_PLAYERCONFIG);
	}
}

static void CG_KillGhoul2_f(void)
{
	const int argNum = trap->Cmd_Argc();

	if (argNum < 1)
		return;

	for (int i = 1; i < argNum; i++)
	{
		const int indexNum = atoi(CG_Argv(i));

		if (cg_entities[indexNum].ghoul2 && trap->G2_HaveWeGhoul2Models(cg_entities[indexNum].ghoul2))
		{
			if (indexNum < MAX_CLIENTS)
			{
				//You try to do very bad thing!
#ifdef _DEBUG
				Com_Printf("WARNING: Tried to kill a client ghoul2 instance with a kg2 command!\n");
#endif
				return;
			}

			CG_KillCEntityG2(indexNum);
		}
	}
}

static void CG_KillLoopSounds_f(void)
{
	const int argNum = trap->Cmd_Argc();
	const centity_t* clent = NULL;
	const centity_t* trackerent = NULL;

	if (argNum < 1)
	{
		assert(0);
		return;
	}

	int indexNum = atoi(CG_Argv(1));

	if (indexNum >= 0 && indexNum < MAX_GENTITIES)
		clent = &cg_entities[indexNum];

	if (argNum >= 2)
	{
		indexNum = atoi(CG_Argv(2));

		if (indexNum >= 0 && indexNum < MAX_GENTITIES)
			trackerent = &cg_entities[indexNum];
	}

	if (clent)
		CG_S_StopLoopingSound(clent->currentState.number, -1);
	if (trackerent)
		CG_S_StopLoopingSound(trackerent->currentState.number, -1);
}

// Missions: a script's SET_CONSOLE_COMMAND "soundstop" (SP ran it on the player's console, e.g. the end of md_boh) -
// every sound and the music stop
static void CG_SoundStop_f(void) {
	trap->SendConsoleCommand("soundstop\n");
}

// (DH 2026-12-10) a shown cutscene was skipped (g_ICARUScb.c G_CameraSkip): the line an actor is saying stops
static void CG_StopVoices_f(void)
{
	for (int i = 0; i < MAX_GENTITIES; i++)
	{
		trap->S_MuteSound(i, CHAN_VOICE);
		trap->S_MuteSound(i, CHAN_VOICE_GLOBAL);
	}
}

static void CG_RestoreClientGhoul_f(void)
{
	const int argNum = trap->Cmd_Argc();
	qboolean ircg = qfalse;

	if (!strcmp(CG_Argv(0), "ircg"))
		ircg = qtrue;

	if (argNum < 1)
	{
		assert(0);
		return;
	}

	const int indexNum = atoi(CG_Argv(1));
	if (indexNum < 0 || indexNum >= MAX_CLIENTS)
	{
		assert(0);
		return;
	}

	centity_t* clent = &cg_entities[indexNum];

	//assert( clent->ghoul2 );
	//this can happen while connecting as a client
	if (!clent->ghoul2)
		return;

#ifdef _DEBUG
	if (!trap->G2_HaveWeGhoul2Models(clent->ghoul2))
		assert(!"Tried to reset state on a bad instance. Crash is inevitable.");
#endif

	if (ircg)
	{
		assert(argNum >= 3);
		const int bodyIndex = atoi(CG_Argv(2));
		const int weapon_index = atoi(CG_Argv(3));
		const int side = atoi(CG_Argv(4));

		centity_t* body = &cg_entities[bodyIndex];

		if (side)
			body->teamPowerType = 1; //light side
		else
			body->teamPowerType = 0; //dark side

		CG_BodyQueueCopy(body, clent->currentState.number, weapon_index);
		CG_SaberSliceTransfer(body, clent); // the body keeps the saber cuts
	}
	else
	{
		CG_SaberSliceClear(clent);
	}

	CG_JoltRagUndraw(clent); // restore animation-owned bones after transferring or discarding the death pose

	//reattach any missing limbs
	if (clent->torsoBolt)
		CG_ReattachLimb(clent);

	//make sure ragdoll state is reset
	if (clent->isRagging)
	{
		clent->isRagging = qfalse;
		trap->G2API_SetRagDoll(clent->ghoul2, NULL); //calling with null parms resets to no ragdoll.
	}

	//clear all the decals as well
	trap->G2API_ClearSkinGore(clent->ghoul2);

	clent->weapon = 0;
	clent->ghoul2weapon = NULL; //force a weapon reinit
}

/*
=================
CG_Pazaak_f

Pazaak: the board instructions of the game go on to the UI ("uipzk" console command)
=================
*/
static void CG_Pazaak_f(void)
{
	char buf[MAX_STRING_CHARS] = { 0 };
	const int argc = trap->Cmd_Argc();
	int i = 0;

	Q_strncpyz(buf, "uipzk", sizeof buf);
	for (i = 1; i < argc; i++)
	{
		Q_strcat(buf, sizeof buf, va(" \"%s\"", CG_Argv(i)));
	}
	Q_strcat(buf, sizeof buf, "\n");
	trap->SendConsoleCommand(buf);
}

// "wvlooks <client> [hex]": the gun looks a player uses per weapon (the shop, g_pazaak.c), for his holstered guns
static void CG_WeaponLooks_f(void)
{
	CG_SetWeaponLooks(atoi(CG_Argv(1)), CG_Argv(2));
}

// A centre print that is one whole StringEd key after a single '@' - SP's way ("cp @SP_INGAME_YOU_TOOK_SUPPLY_KEY" from
// the game, an ICARUS print "@<MAP>_<REF>" the engine sends as "cp", a map's target_print): looked up as SP does
// (cg_text.cpp CG_CenterPrint). MP's own "@@@<ref>" inside a text stays CG_CheckSVStringEdRef's. A key no string file
// has is shown as it is, as in SP (DH 2026-12-10: "@SP_INGAME_TOOK_IMPERIAL_GOODIE_KEY" came on screen as it was)
static qboolean CG_CenterPrintKey(const char* str, char* out, const int outSize)
{
	char key[256];
	int len;

	if (!str || str[0] != '@' || str[1] == '@' || !str[1])
	{
		return qfalse;
	}
	Q_strncpyz(key, str + 1, sizeof key);
	len = (int)strlen(key);
	while (len > 0 && (key[len - 1] == '\n' || key[len - 1] == '\r' || key[len - 1] == ' '))
	{
		key[--len] = '\0'; // ("centersay @KEY" and other senders put a line end after it)
	}
	if (!len || !trap->SE_GetStringTextString(key, out, outSize) || !out[0])
	{
		Com_Printf(S_COLOR_YELLOW "centre print: no string for '%s'\n", str);
		Q_strncpyz(out, str, outSize);
	}
	return qtrue;
}

extern void CG_MissionRevive_f(void); // cg_draw.c
extern void CG_MissionDowned_f(void); // cg_draw.c (the downed symbols, 2026-12-17)

// (2026-12-19) a cutscene was skipped (game g_ICARUScb.c G_CameraSkip): the actors' lines still playing stop - on the
// voice channels of every body still talking (its lip sync's voice volume) and of every player and NPC in the snapshot.
// The lines its script goes on to start are not sent any more (G_MissionCutsceneMutesVoice)
static void CG_CutsceneSkipMute_f(void)
{
	static char mute[MAX_GENTITIES];
	int i;
	CG_SubtitleStop();
	memset(mute, 0, sizeof mute);
	for (i = 0; i < MAX_GENTITIES; i++)
	{
		if (trap->S_GetVoiceVolume(i) > 0)
		{
			mute[i] = 1;
		}
	}
	if (cg.snap)
	{
		for (i = 0; i < cg.snap->numEntities; i++)
		{
			const entityState_t* es = &cg.snap->entities[i];
			if ((es->eType == ET_PLAYER || es->eType == ET_NPC) && es->number >= 0 && es->number < MAX_GENTITIES)
			{
				mute[es->number] = 1;
			}
		}
	}
	for (i = 0; i < MAX_GENTITIES; i++)
	{
		if (mute[i])
		{
			trap->S_MuteSound(i, CHAN_VOICE);
			trap->S_MuteSound(i, CHAN_VOICE_GLOBAL);
		}
	}
}
static void CG_CenterPrint_f(void) {
	char strEd[MAX_STRINGED_SV_STRING] = { 0 };

	if (!CG_CenterPrintKey(CG_Argv(1), strEd, sizeof strEd))
	{
		CG_CheckSVStringEdRef(strEd, CG_Argv(1));
	}
	CG_CenterPrint(strEd, SCREEN_HEIGHT * 0.30, BIGCHAR_WIDTH);
}

static void CG_CenterPrintSE_f(void)
{
	char strEd[MAX_STRINGED_SV_STRING] = { 0 };
	const char* x = CG_Argv(1);

	if (!CG_CenterPrintKey(x, strEd, sizeof strEd)
		&& (!trap->SE_GetStringTextString(x[0] == '@' ? x + 1 : x, strEd, sizeof strEd) || !strEd[0]))
	{
		Q_strncpyz(strEd, x, sizeof strEd); // (a key no string file has: shown as it is, not as "??")
	}
	CG_CenterPrint(strEd, SCREEN_HEIGHT * 0.20, BIGCHAR_WIDTH);
}

static void CG_Print_f(void)
{
	char strEd[MAX_STRINGED_SV_STRING] = { 0 };

	CG_CheckSVStringEdRef(strEd, CG_Argv(1));
	trap->Print("%s", strEd);
}

void CG_ChatBox_AddString(char* chat_str);

static void CG_Chat_f(void)
{
	char cmd[MAX_STRING_CHARS] = { 0 }, text[MAX_SAY_TEXT] = { 0 };

	trap->Cmd_Argv(0, cmd, sizeof cmd);

	if (!strcmp(cmd, "chat"))
	{
		if (!cg_teamChatsOnly.integer)
		{
			if (cg_chatBeep.integer)
				trap->S_StartLocalSound(cgs.media.talkSound, CHAN_LOCAL_SOUND);
			trap->Cmd_Argv(1, text, sizeof text);
			CG_RemoveChatEscapeChar(text);
			CG_ChatBox_AddString(text);
			trap->Print("*%s\n", text);
		}
	}
	else if (!strcmp(cmd, "lchat"))
	{
		if (!cg_teamChatsOnly.integer)
		{
			char name[MAX_NETNAME] = { 0 }, loc[MAX_STRING_CHARS] = { 0 },
				color[8] = { 0 }, message[MAX_STRING_CHARS] = { 0 };

			if (trap->Cmd_Argc() < 4)
				return;

			trap->Cmd_Argv(1, name, sizeof name);
			trap->Cmd_Argv(2, loc, sizeof loc);
			trap->Cmd_Argv(3, color, sizeof color);
			trap->Cmd_Argv(4, message, sizeof message);

			//get localized text
			if (loc[0] == '@')
				trap->SE_GetStringTextString(loc + 1, loc, sizeof loc);

			if (cg_chatBeep.integer)
				trap->S_StartLocalSound(cgs.media.talkSound, CHAN_LOCAL_SOUND);
			Com_sprintf(text, sizeof text, "%s^7<%s> ^%s%s", name, loc, color, message);
			CG_RemoveChatEscapeChar(text);
			CG_ChatBox_AddString(text);
			trap->Print("*%s\n", text);
		}
	}
	else if (!strcmp(cmd, "tchat"))
	{
		if (cg_teamChatBeep.integer)
			trap->S_StartLocalSound(cgs.media.talkSound, CHAN_LOCAL_SOUND);
		trap->Cmd_Argv(1, text, sizeof text);
		CG_RemoveChatEscapeChar(text);
		CG_ChatBox_AddString(text);
		trap->Print("*%s\n", text);
	}
	else if (!strcmp(cmd, "ltchat"))
	{
		char name[MAX_NETNAME] = { 0 }, loc[MAX_STRING_CHARS] = { 0 },
			color[8] = { 0 }, message[MAX_STRING_CHARS] = { 0 };

		if (trap->Cmd_Argc() < 4)
			return;

		trap->Cmd_Argv(1, name, sizeof name);
		trap->Cmd_Argv(2, loc, sizeof loc);
		trap->Cmd_Argv(3, color, sizeof color);
		trap->Cmd_Argv(4, message, sizeof message);

		//get localized text
		if (loc[0] == '@')
			trap->SE_GetStringTextString(loc + 1, loc, sizeof loc);

		if (cg_teamChatBeep.integer)
			trap->S_StartLocalSound(cgs.media.talkSound, CHAN_LOCAL_SOUND);
		Com_sprintf(text, sizeof text, "%s^7<%s> ^%s%s", name, loc, color, message);
		CG_RemoveChatEscapeChar(text);
		CG_ChatBox_AddString(text);
		trap->Print("*%s\n", text);
	}
}

static void CG_RemapShader_f(void)
{
	if (trap->Cmd_Argc() == 4)
	{
		char shader1[MAX_QPATH] = { 0 }, shader2[MAX_QPATH] = { 0 };

		trap->Cmd_Argv(1, shader1, sizeof shader1);
		trap->Cmd_Argv(2, shader2, sizeof shader2);
		trap->R_RemapShader(shader1, shader2, CG_Argv(3));
	}
}

static void CG_ClientLevelShot_f(void)
{
	// clientLevelShot is sent before taking a special screenshot for
	// the menu system during development
	cg.levelShot = qtrue;
}

typedef struct serverCommand_s
{
	const char* cmd;
	void (*func)(void);
} serverCommand_t;
#endif

static int svcmdcmp(const void* a, const void* b)
{
#ifdef SP_GAME
	return Q_stricmp(static_cast<const char*>(a), ((serverCommand_t*)b)->cmd);
}

/* This array MUST be sorted correctly by alphabetical name field */
static serverCommand_t commands[] = {
	{ "chat", CG_Print_f },
#else
	return Q_stricmp(a, ((serverCommand_t*)b)->cmd);
}

/*
-------------------------
Missions (DH 2026-11-02): the mission's objective list

The server sends "mobj <name> <state>" (0 hidden, 1 shown, 2 completed, 3 failed; name = the objectives.str reference)
and "mobjclear" (g_ICARUScb.c G_MissionSetObjective). The console command "missionobjectives" (bind a key) shows the list
in ui/SJE_MP/missionobjectives.menu, through the cvars ui_mobj1 .. ui_mobj12 (the objective's text from OBJECTIVES_<name>):
the open ones first, then the completed / failed ones.
-------------------------
*/
#define MAX_CG_MISSION_OBJECTIVES	48
#define CG_MISSION_OBJ_LINES		12

typedef struct
{
	char name[64];
	int state;
} cgMissionObjective_t;

static cgMissionObjective_t cgMissionObjectives[MAX_CG_MISSION_OBJECTIVES];
static int cgNumMissionObjectives;

static void CG_MissionObjectivesToCvars(void)
{
	int line = 0;

	for (int pass = 0; pass < 2; pass++)
	{
		for (int i = 0; i < cgNumMissionObjectives && line < CG_MISSION_OBJ_LINES; i++)
		{
			const cgMissionObjective_t* obj = &cgMissionObjectives[i];
			char text[512] = { 0 };

			if (pass == 0 ? obj->state != 1 : obj->state != 2 && obj->state != 3)
			{
				continue;
			}
			if (!trap->SE_GetStringTextString(va("OBJECTIVES_%s", obj->name), text, sizeof text) || !text[0])
			{
				Q_strncpyz(text, obj->name, sizeof text);
			}
			trap->Cvar_Set(va("ui_mobj%i", ++line), va("%s%s", obj->state == 1 ? S_COLOR_WHITE "- " :
				obj->state == 2 ? S_COLOR_GREEN "Done: " S_COLOR_WHITE : S_COLOR_RED "Failed: " S_COLOR_WHITE, text));
		}
	}
	trap->Cvar_Set("ui_mobjcount", va("%i", line));
	if (!line)
	{
		// as SP's datapad: "No objectives currently specified." (2026-12-12)
		char text[512] = { 0 };

		if (!trap->SE_GetStringTextString("MD_MP_GAME_OBJNONE", text, sizeof text) || !text[0] || text[0] == '?')
		{
			trap->SE_GetStringTextString("SP_INGAME_OBJNONE", text, sizeof text);
		}
		trap->Cvar_Set(va("ui_mobj%i", ++line), va(S_COLOR_WHITE "%s", text));
	}
	while (line < CG_MISSION_OBJ_LINES)
	{
		trap->Cvar_Set(va("ui_mobj%i", ++line), "");
	}
}

// SP's "New Objective Information" (2026-12-12, SP cg_draw.cpp missionInfo_Updated): an objective was shown, completed
// or failed - the line stays at the top for 10 s or until the datapad opens (cg_draw.c CG_DrawMissionInfoUpdated).
// Not for the table the server sends again after "mobjclear" (a player who comes in gets the whole table): what was known
// before the clear is no news.
int cg_missionInfoUpdatedTime;
static cgMissionObjective_t cgMissionObjectivesBeforeClear[MAX_CG_MISSION_OBJECTIVES];
static int cgNumMissionObjectivesBeforeClear;

static int CG_MissionObjectiveStateBeforeClear(const char* name)
{
	for (int i = 0; i < cgNumMissionObjectivesBeforeClear; i++)
	{
		if (!Q_stricmp(cgMissionObjectivesBeforeClear[i].name, name))
		{
			return cgMissionObjectivesBeforeClear[i].state;
		}
	}
	return 0;
}

static void CG_MissionObjective_f(void)
{
	char name[64];

	// (2026-12-12) a copy: CG_Argv has one buffer, the next CG_Argv(2) wrote the state over the name - every objective was
	// called "1" (or "2", "3"), the list showed "- 1" once for all the shown ones
	Q_strncpyz(name, CG_Argv(1), sizeof name);
	const int state = atoi(CG_Argv(2));
	cgMissionObjective_t* obj = NULL;

	for (int i = 0; i < cgNumMissionObjectives; i++)
	{
		if (!Q_stricmp(cgMissionObjectives[i].name, name))
		{
			obj = &cgMissionObjectives[i];
			break;
		}
	}
	if (!obj)
	{
		if (!name[0] || cgNumMissionObjectives >= MAX_CG_MISSION_OBJECTIVES)
		{
			return;
		}
		obj = &cgMissionObjectives[cgNumMissionObjectives++];
		Q_strncpyz(obj->name, name, sizeof obj->name);
		obj->state = CG_MissionObjectiveStateBeforeClear(name); // (for the notice below)
	}
	if (obj->state != state && state >= 1 && state <= 3)
	{
		cg_missionInfoUpdatedTime = cg.time ? cg.time : 1;
		trap->S_StartLocalSound(cgs.media.messageLitSound, CHAN_LOCAL_SOUND);
	}
	obj->state = state;
	CG_MissionObjectivesToCvars();
}

static void CG_MissionObjectiveClear_f(void)
{
	if (cgNumMissionObjectives)
	{
		memcpy(cgMissionObjectivesBeforeClear, cgMissionObjectives, sizeof cgMissionObjectives);
		cgNumMissionObjectivesBeforeClear = cgNumMissionObjectives;
	}
	cgNumMissionObjectives = 0;
	CG_MissionObjectivesToCvars();
}

// the server command "mcredits <dark side>": the campaign is over (a mission script set SET_CLOSINGCREDITS), its closing
// credits start (cg_credits.c)
static void CG_MissionCredits_f(void)
{
	CG_Credits_Start(atoi(CG_Argv(1)) ? qtrue : qfalse);
}

// the server command "mdark <0|1> <team>": the players of this mission are on the dark side (the Jedi Academy
// campaign's choice, g_ICARUScb.c G_MissionPlayerSide) - nobody is their friend any more; and the NPC team they are on
// (2026-12-21: NPCTEAM_ENEMY on the maps played as a Sith). The crosshair, the radar, the target lock and the dynamic
// HUD go by it (cg_draw.c CG_TeamColorForEnt). Sent at every spawn.
qboolean cg_missionDarkSide;
static int cg_missionSide = NPCTEAM_PLAYER;

static void CG_MissionDarkSide_f(void)
{
	const int side = atoi(CG_Argv(2));

	cg_missionDarkSide = atoi(CG_Argv(1)) ? qtrue : qfalse;
	cg_missionSide = side > NPCTEAM_FREE && side < NPCTEAM_NUM_TEAMS ? side : NPCTEAM_PLAYER; // (an older server names none)
}

// the NPC team that is on my side (not in Siege, which goes by its own teams)
int CG_MissionSide(void)
{
	return cgs.gametype == GT_SINGLE_PLAYER ? cg_missionSide : NPCTEAM_PLAYER;
}

// the server command "mdweapon <weapon>": a script switched my weapon (g_ICARUScb.c G_ScriptWeaponSwitch) - my selection
// follows, as SP's CG_ChangeWeapon, so my moves carry it and Pmove does not change back (2026-12-12)
static void CG_MDScriptWeapon_f(void)
{
	const int weapon = atoi(CG_Argv(1));

	if (weapon <= WP_NONE || weapon >= WP_NUM_WEAPONS)
	{
		return;
	}
	cg.weaponSelectTime = cg.time;
	cg.weaponSelect = weapon;
}

// the console commands "missionobjectives" and "datapad" (SP's datapad key): the objective list menu
// the objective at this place of the list: its name and state (0 hidden, 1 shown, 2 done, 3 failed); -1 = no more
int CG_MissionObjectiveAt(const int index, char* name, const int nameSize)
{
	if (index < 0 || index >= cgNumMissionObjectives)
	{
		return -1;
	}
	Q_strncpyz(name, cgMissionObjectives[index].name, nameSize);
	return cgMissionObjectives[index].state;
}

extern void CG_DatapadOpened(void); // (cg_newDraw.c)

// the UI opens SP's datapad (ui_main.c UI_DatapadOpen), or this list of objectives if SP's menus are not there
void CG_MissionObjectives_f(void)
{
	extern qboolean in_camera; // (cg_camera.c)

	if (in_camera)
	{
		return; // (2026-12-22) as in SP: no datapad over a cutscene (it stood still behind it in a solo game)
	}
	CG_DatapadOpened();
	cg_missionInfoUpdatedTime = 0; // (read: SP's notice goes, as when SP's datapad opens)
	CG_MissionObjectivesToCvars();
	trap->Cvar_Set("ui_menubrief", "SJE_MP/missionobjectives"); // (the MP menu folder: ui/SJE_MP/missionobjectives.menu)
	trap->OpenUIMenu(UIMENU_BRIEFING); // (ui_main.c loads ui/<ui_menubrief>.menu)
}

// the server command "lagoggles": my light amp goggles go on or off (Missions on a Jedi Outcast map, the key "la_zoom":
// g_cmds.c Cmd_LAGoggles_f). As SP's CG_ToggleLAGoggles: not while dead or zoomed, with the zoom sounds.
static void CG_LAGoggles_f(void)
{
	if (!cg.snap)
	{
		return;
	}
	if (!cg.laGoggles && (cg.snap->ps.stats[STAT_HEALTH] <= 0 || cg.predictedPlayerState.zoomMode))
	{
		return;
	}
	cg.laGoggles = cg.laGoggles ? qfalse : qtrue;
	trap->S_StartSound(NULL, cg.snap->ps.clientNum, CHAN_AUTO, cg.laGoggles ? cgs.media.zoomStart : cgs.media.zoomEnd);
}

int cg_allyMarkTime[MAX_GENTITIES];

static void CG_AllyMark_f(void)
{
	const int entNum = atoi(CG_Argv(1));
	const int duration = atoi(CG_Argv(2));

	if (entNum < 0 || entNum >= MAX_GENTITIES || duration <= 0 || duration > 10000)
	{
		return;
	}
	cg_allyMarkTime[entNum] = cg.time + duration;
}

// (2026-12-22) a script's face for a figure (game g_ICARUScb.c Q3_Face); CG_G2PlayerHeadAnims draws it
scriptFace_t cg_scriptFace[MAX_GENTITIES];

static void CG_ScriptFace_f(void)
{
	const int entNum = atoi(CG_Argv(1)), face = atoi(CG_Argv(3));

	if (entNum < 0 || entNum >= MAX_GENTITIES)
	{
		return;
	}
	cg_scriptFace[entNum].eyes = atoi(CG_Argv(2));
	cg_scriptFace[entNum].face = face;
	cg_scriptFace[entNum].faceUntil = face >= FACE_TALK0 && face <= FACE_DEAD ? cg.time + atoi(CG_Argv(4)) : 0;
}

static serverCommand_t commands[] = {
	{ "chat",            CG_Chat_f },
	{ "mobj",            CG_MissionObjective_f },
	{ "mobjclear",       CG_MissionObjectiveClear_f },
	{ "mcredits",        CG_MissionCredits_f },
	{ "allymark",         CG_AllyMark_f },
	{ "mdface",				CG_ScriptFace_f }, // a script's face for a figure (2026-12-22)
	{ "mdsub",				CG_Subtitle_f }, // the text of a script's voice line (cg_draw.c, 2026-12-22)
	{ "mdark",           CG_MissionDarkSide_f },
	{ "mdweapon",		 CG_MDScriptWeapon_f }, // a script switched my weapon (g_ICARUScb.c, 2026-12-12)
	{ "lagoggles",		 CG_LAGoggles_f }, // Missions: my light amp goggles on / off (2026-12-13)
#endif
	{ "clientLevelShot", CG_ClientLevelShot_f },
#ifdef SP_GAME
	{ "cp", CG_CenterPrint_f },
	{ "cs", CG_ConfigStringModified },
	{ "ct", CG_CaptionText_f },
	{ "cts", CG_CaptionTextStop },
	{ "lt", CG_LCARSText_f },
	{ "print", CG_Print_f },
	{ "pzkcp", CG_PazaakPrint_f },
	{ "st", CG_ScrollText_f },
};

static constexpr size_t num_commands = std::size(commands);
#else
	{ "mdrevive",        CG_MissionRevive_f }, // Missions: the revive bar (cg_draw.c, 2026-12-12)
	{ "mddowned",        CG_MissionDowned_f }, // Missions: who is down, for the symbols over them (cg_draw.c, 2026-12-17)
	{ "cutsceneskip",    CG_CutsceneSkipMute_f }, // a skipped cutscene: its lines still playing stop (2026-12-19)
	{ "sceneskip",       CG_SceneSkip_f }, // Missions: a scene is being skipped, black screen (cg_draw.c, 2026-12-24)
	{ "cp",              CG_CenterPrint_f },
	{ "cps",             CG_CenterPrintSE_f },
	{ "cs",              CG_ConfigStringModified },
	{ "ircg",            CG_RestoreClientGhoul_f },
	{ "kg2",             CG_KillGhoul2_f },
	{ "kls",             CG_KillLoopSounds_f },
	{ "lchat",           CG_Chat_f },
	// loaddeferred can be both a servercmd and a consolecmd
	{ "loaddefered",     CG_LoadDeferredPlayers }, // FIXME: spelled wrong, but not changing for demo
	{ "pzk",             CG_Pazaak_f },
	{ "ltchat",          CG_Chat_f },
	{ "map_restart",     CG_MapRestart },
	{ "mdfplv",          CG_MDWheel_ForceLevels_f }, // his force levels for the wheel (cg_weapons.c, MD9 2026-12-10)
	{ "nfr",             CG_NewForceRank_f },
	{ "print",           CG_Print_f },
	{ "rcg",             CG_RestoreClientGhoul_f },
	{ "remapShader",     CG_RemapShader_f },
	{ "sb",              CG_SiegeBriefingDisplay_f },
	{ "scl",             CG_SiegeClassSelect_f },
	{ "scores",          CG_ParseScores },
	{ "soundstop",		 CG_SoundStop_f },
	{ "stopvoices",      CG_StopVoices_f },
	{ "spc",             CG_SiegeProfileMenu_f },
	{ "sxd",             CG_ParseSiegeExtendedData },
	{ "tchat",           CG_Chat_f },
	{ "tinfo",           CG_ParseTeamInfo },
	{ "briefmenu",       CG_menubrief_f },
	{ "inGameCinematic", CG_inGameCinematic_f },
	{ "LMSWin",          CG_LMSWin_f },
	{ "LMSLose",         CG_LMSLose_f },
	{ "openadminmenu",   CG_AdminMenu_f },
	{ "wvlooks",         CG_WeaponLooks_f },
};

static const size_t num_commands = ARRAY_LEN(commands);
#endif

/*
=================
CG_ServerCommand

The string has been tokenized and can be retrieved with
Cmd_Argc() / Cmd_Argv()
=================
*/
static void CG_ServerCommand(void)
{
	const char* cmd = CG_Argv(0);

	if (!cmd[0])
	{
		// server claimed the command
		return;
	}

#ifdef SP_GAME
	const serverCommand_t* command = static_cast<serverCommand_t*>(Q_LinearSearch(
		cmd, commands, num_commands, sizeof commands[0],
		svcmdcmp));

	if (command)
	{
		command->func();
		return;
	}

	CG_Printf("Unknown client game command: %s\n", cmd);
#else
	const serverCommand_t* command = (serverCommand_t*)Q_LinearSearch(cmd, commands, num_commands, sizeof commands[0], svcmdcmp);

	if (command)
	{
		command->func();
		return;
	}

	trap->Print("Unknown client game command: %s\n", cmd);
#endif
}

/*
====================
CG_ExecuteNewServerCommands

Execute all of the server commands that were received along
with this this snapshot.
====================
*/
void CG_ExecuteNewServerCommands(const int latestSequence)
{
	while (cgs.serverCommandSequence < latestSequence)
	{
		if (cgi_GetServerCommand(++cgs.serverCommandSequence))
		{
			CG_ServerCommand();
		}
	}
}
