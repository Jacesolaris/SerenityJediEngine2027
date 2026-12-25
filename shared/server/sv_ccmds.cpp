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
#endif

#include "server/server.h"
#ifdef SP_GAME
#include "game/weapons.h"
#include "game/g_items.h"
#include "game/statindex.h"

#include "win32/AutoVersion.h"

/*
===============================================================================

OPERATOR CONSOLE ONLY COMMANDS

These commands can only be entered from stdin or by a remote operator datagram
===============================================================================
*/

qboolean qbLoadTransition = qfalse;
extern vmCvar_t r_ratiofix;

//=========================================================
// don't call this directly, it should only be called from SV_Map_f() or SV_MapTransition_f()
//
static bool SV_Map_(const ForceReload_e eForceReload)
{
	char expanded[MAX_QPATH] = { 0 };

	// Tracks whether this map belongs to any known category
	bool not_jk_map = true;

	// -------------------------------------------------
	// MAP GROUP DEFINITIONS
	// -------------------------------------------------
	const char* JKO_Maps[] =
	{
		"kejim_post","kejim_base","kejim_impb",
		"artus_mine","artus_detention","artus_topside",
		"valley","yavin_temple","yavin_trial",
		"ns_streets","ns_hideout","ns_starpad",
		"bespin_undercity","bespin_streets","bespin_platform",
		"cairn_bay","cairn_assembly","cairn_reactor","cairn_dock1",
		"doom_comm","doom_detention","doom_shields",
		"yavin_swamp","yavin_canyon","yavin_courtyard","yavin_final",
		"demo","jodemo","pit"
	};

	const char* JKA_Maps[] =
	{
		"academy1","academy2","academy3","academy4","academy5","academy6",
		"hoth2","hoth3",
		"kor1","kor2",
		"t1_danger","t1_fatal","t1_inter","t1_rail","t1_sour","t1_surprise",
		"t2_dpred","t2_rancor","t2_rogue","t2_trip","t2_wedge",
		"t3_bounty","t3_byss","t3_hevil","t3_rift","t3_stamp",
		"taspir1","taspir2",
		"vjun1","vjun2","vjun3",
		"yavin1","yavin1b","yavin2",
		"ladder"
	};

	const char* DF_Maps[] =
	{
		"dtention","executor","fuelstat","gromas","jabship",
		"narshada","robotics","secbase","sewers","talay","testbase"
	};

	const char* Surv_Maps[] =
	{
		"asajjsurv","asajjwin",
		"clonesurv","clonewin",
		"headtoheadsurv",
		"immysurv","immywin",
		"izzysurv","izzywin"
	};

	const char* Izzy_Maps[] = { "izzysurv","izzywin" };
	const char* Immy_Maps[] = { "immysurv","immywin" };
	const char* Asajj_Maps[] = { "asajjsurv","asajjwin" };

	const char* Kotor_Maps[] =
	{
		"CitadelStationDocks126HangarThief","Credits",
		"DantooineMasterVrookLastStand","DarthRevanEncounter",
		"DarthSionDuel","DarthSionFinalDuel",
		"DxunDuelWithTheSithLords","DxunMandalorianOutpostUnderAttack",
		"KreiaVision","MalakVision",
		"NarShaddaaZezKaiEllDuel","NihilusLastStand",
		"OnderonMasterKavarDuel","PeragusFightwithHK50",
		"TelosAtrisDuel",
		"TelosCitadelStationUnderAttackPart1",
		"TelosCitadelStationUnderAttackPart2",
		"TelosCitadelStationUnderAttackPart3",
		"TrayusCoreFight","VisasDuel"
	};

	const char* Nina_Maps[] =
	{
		"conclusion","nina01","nina02","nina03","nina04",
		"nina_05","nina_06","nina_06_","nina_07","intro_07",
		"nina_08","intro_08","nina_09","nina_10","yavin_cine"
	};

	const char* Yavin_Maps[] =
	{
		"level_jedi_council1","level_jedi_council2","level_jedi_council3",
		"level_jedi_council4","level_jedi_council5","level_jedi_council6",
		"level0","level1","level1_comm_station","level1_comm_station_c",
		"level1_lava","level1_outside",
		"level2","level2_caves","level2_saber_shipment",
		"level2_transport_entry","level2_transport_entry_c",
		"level3","level3_old_reactor","level3_power_reserves",
		"level4","level4_crystal_cavern","level4_lower_lake",
		"level4_weapons_cache",
		"level5","level5_apprentice","level5_fueling_station",
		"level5_sith_command_ship",
		"level6","level6_defeat_council","level6_outskirts",
		"level6_outskirts_sith","level6_queen","level6_queen_sith",
		"level6_sith",
		"level7_fanfare","level7_fanfare_dark","level7_fanfare_sith"
	};

	const char* Veng_Maps[] = { "Part_1","Part_2","Part_3","Part_4" };

	const char* NoCubeMapping_Maps[] = { "yavin1","yavin1b" };

	// -------------------------------------------------
	// GET MAP NAME
	// -------------------------------------------------
	char* map = Cmd_Argv(1);
	if (!*map)
	{
		Com_Printf("no map specified\n");
		return false;
	}

	// Disallow backslashes
	if (strchr(map, '\\'))
	{
		Com_Printf("Can't have mapnames with a \\\n");
		return false;
	}

	// Build BSP path
	Com_sprintf(expanded, sizeof(expanded), "maps/%s.bsp", map);

	// Check map exists
	if (FS_ReadFile(expanded, nullptr) == -1)
	{
		Com_Printf("Can't find map %s\n", expanded);

		extern cvar_t* com_buildScript;
		if (com_buildScript != nullptr && com_buildScript->integer != 0)
		{
			Com_Error(ERR_FATAL, "Can't find map %s\n", expanded);
		}
		return false;
	}

	// Clamp SP skill
	if (g_spskill->integer > 2)
	{
		Cvar_Set("g_spskill", "2");
	}

	// -------------------------------------------------
	// MAP TYPE DETECTION + com_outcast MODE ASSIGNMENT
	// -------------------------------------------------

	// JKA maps → com_outcast = 0
	for (auto& jka_map : JKA_Maps)
	{
		if (strcmp(map, jka_map) == 0)
		{
			if (com_outcast && com_outcast->integer != 0)
			{
				Cvar_Set("com_outcast", "0");
			}
			not_jk_map = false;
			break;
		}
	}

	// JKO maps → com_outcast = 1 + Kyle loadout
	for (auto& jko_map : JKO_Maps)
	{
		if (strcmp(map, jko_map) == 0)
		{
			if (com_outcast && com_outcast->integer != 1)
			{
				Cvar_Set("com_outcast", "1");
			}

			// Kyle defaults
			Cvar_Set("g_char_model", "kyle");
			Cvar_Set("g_char_skin_head", "model_default");
			Cvar_Set("g_char_skin_torso", "model_default");
			Cvar_Set("g_char_skin_legs", "model_default");
			Cvar_Set("g_saber", "kyle");
			Cvar_Set("g_saber_color", "blue");
			Cvar_Set("g_saber2", "none");
			Cvar_Set("snd", "kyle");
			Cvar_Set("sex", "m");

			not_jk_map = false;
			break;
		}
	}

	// Yavin campaign → com_outcast = 3
	for (auto& Yavin_map : Yavin_Maps)
	{
		if (strcmp(map, Yavin_map) == 0)
		{
			if (com_outcast && com_outcast->integer != 3)
			{
				Cvar_Set("com_outcast", "3");
			}
			not_jk_map = false;
			break;
		}
	}

	// Dark Forces → com_outcast = 4 + DF Kyle loadout
	for (auto& DF_map : DF_Maps)
	{
		if (strcmp(map, DF_map) == 0)
		{
			if (com_outcast && com_outcast->integer != 4)
			{
				Cvar_Set("com_outcast", "4");
			}

			Cvar_Set("g_char_model", "df2_kyle");
			Cvar_Set("g_char_skin_head", "head_a1");
			Cvar_Set("g_char_skin_torso", "torso_a1");
			Cvar_Set("g_char_skin_legs", "lower_a1");
			Cvar_Set("g_saber", "kyle");
			Cvar_Set("g_saber_color", "blue");
			Cvar_Set("g_saber2", "none");
			Cvar_Set("snd", "kyle");
			Cvar_Set("sex", "m");

			not_jk_map = false;
			break;
		}
	}

	// KOTOR → com_outcast = 5
	for (auto& Kotor_map : Kotor_Maps)
	{
		if (strcmp(map, Kotor_map) == 0)
		{
			if (com_outcast && com_outcast->integer != 5)
			{
				Cvar_Set("com_outcast", "5");
			}
			not_jk_map = false;
			break;
		}
	}

	// Survival → com_outcast = 6 + character overrides
	for (auto& Surv_map : Surv_Maps)
	{
		if (strcmp(map, Surv_map) == 0)
		{
			if (com_outcast && com_outcast->integer != 6)
			{
				Cvar_Set("com_outcast", "6");
			}

			// Izzy
			for (auto& Izzy_map : Izzy_Maps)
			{
				if (strcmp(map, Izzy_map) == 0)
				{
					Cvar_Set("g_char_model", "izzyv3");
					Cvar_Set("g_char_skin_head", "head_a1");
					Cvar_Set("g_char_skin_torso", "torso_a1");
					Cvar_Set("g_char_skin_legs", "lower_a1");
					Cvar_Set("g_saber", "izzysith");
					Cvar_Set("g_saber_color", "orange");
					Cvar_Set("g_saber2", "none");
					Cvar_Set("snd", "jaden_male");
					Cvar_Set("sex", "m");
				}
			}

			// Immy
			for (auto& Immy_map : Immy_Maps)
			{
				if (strcmp(map, Immy_map) == 0)
				{
					Cvar_Set("g_char_model", "Immy");
					Cvar_Set("g_char_skin_head", "head_a1");
					Cvar_Set("g_char_skin_torso", "torso_a1");
					Cvar_Set("g_char_skin_legs", "lower_a1");
					Cvar_Set("g_saber", "dual_1");
					Cvar_Set("g_saber_color", "purple");
					Cvar_Set("g_saber2", "none");
					Cvar_Set("snd", "jaden_fmle");
					Cvar_Set("sex", "f");
				}
			}

			// Asajj
			for (auto& Asajj_map : Asajj_Maps)
			{
				if (strcmp(map, Asajj_map) == 0)
				{
					Cvar_Set("g_char_model", "asajj");
					Cvar_Set("g_char_skin_head", "head_a1");
					Cvar_Set("g_char_skin_torso", "torso_a1");
					Cvar_Set("g_char_skin_legs", "lower_a1");
					Cvar_Set("g_saber_color", "red");
					Cvar_Set("snd", "asajj");
					Cvar_Set("sex", "f");
				}
			}

			not_jk_map = false;
			break;
		}
	}

	// Nina → com_outcast = 7
	for (auto& Nina_map : Nina_Maps)
	{
		if (strcmp(map, Nina_map) == 0)
		{
			if (com_outcast && com_outcast->integer != 7)
			{
				Cvar_Set("com_outcast", "7");
			}

			Cvar_Set("g_char_model", "jedi_nina");
			Cvar_Set("snd", "tavion");
			Cvar_Set("sex", "f");

			not_jk_map = false;
			break;
		}
	}

	// Vengeance → com_outcast = 8
	for (auto& veng_map : Veng_Maps)
	{
		if (strcmp(map, veng_map) == 0)
		{
			if (com_outcast && com_outcast->integer != 8)
			{
				Cvar_Set("com_outcast", "8");
			}

			Cvar_Set("g_char_model", "mara_ponytail");
			Cvar_Set("snd", "jaden_fmle");
			Cvar_Set("sex", "f");

			not_jk_map = false;
			break;
		}
	}

	// Only operate when Rend2 is active
	qboolean rend2Active = (com_rend2->integer == 1) ? qtrue : qfalse;

	if (rend2Active == qtrue)
	{
		// ------------------------------------------------------------------
		// Check if map is in the NoCubeMapping list
		// ------------------------------------------------------------------
		qboolean mapIsBlocked = qfalse;

		for (auto& NoCubeMapping_Map : NoCubeMapping_Maps)
		{
			if (strcmp(map, NoCubeMapping_Map) == 0)
			{
				mapIsBlocked = qtrue;
				break;
			}
		}

		// ------------------------------------------------------------------
		// If map is blocked → force cubeMapping OFF
		// ------------------------------------------------------------------
		if (mapIsBlocked == qtrue)
		{
			if (r_cubeMapping->integer != 0)
			{
				Cvar_Set("r_cubeMapping", "0");
			}
		}
		else
		{
			// ------------------------------------------------------------------
			// Map is NOT blocked → check bounce count
			// ------------------------------------------------------------------
			qboolean hasBounces = (r_cubeMappingBounces->integer > 0) ? qtrue : qfalse;

			if (hasBounces == qtrue)
			{
				// Turn cube mapping ON
				if (r_cubeMapping->integer != 1)
				{
					Cvar_Set("r_cubeMapping", "1");
				}
			}
			else
			{
				// No bounces → cube mapping OFF
				if (r_cubeMapping->integer != 0)
				{
					Cvar_Set("r_cubeMapping", "0");
				}
			}
		}
	}

	// -------------------------------------------------
	// RESET WEATHER / FREEZE / RATIOFIX
	// -------------------------------------------------
	if (g_Weather->integer >= 0)
	{
		Cvar_Set("r_weather", "0");
	}

	if (debugNPCFreeze->integer >= 0)
	{
		Cvar_Set("d_npcfreeze", "0");
	}

	if (r_ratiofix.integer >= 0)
	{
		Cvar_Set("r_ratiofix", "0");
	}

	// -------------------------------------------------
	// WIPE AUTOSAVE (unless special "_" map)
	// -------------------------------------------------
	if (map[0] != '_')
	{
		SG_WipeSavegame("auto");
	}

	// -------------------------------------------------
	// START THE MAP
	// -------------------------------------------------
	SV_SpawnServer(map, eForceReload, qtrue);
	return true;
}

// Save out some player data for later restore if this is a spawn point with KEEP_PREV (spawnflags&1) set...
//
// (now also called by auto-save code to setup the cvars correctly
void SV_Player_EndOfLevelSave()
{
	// I could just call GetClientState() but that's in sv_bot.cpp, and I'm not sure if that's going to be deleted for
	//	the single player build, so here's the guts again...
	//
	const client_t* cl = &svs.clients[0]; // 0 because only ever us as a player

	if (cl
		&&
		cl->gentity && cl->gentity->client // crash fix for voy4->brig transition when you kill Foster.
		//	Shouldn't happen, but does sometimes...
		)
	{
		int i = 0;
		Cvar_Set(sCVARNAME_PLAYERSAVE, ""); // default to blank

		playerState_t* p_state = cl->gentity->client;
		const char* s2 = nullptr;
		const char* s = nullptr;
#ifdef JK2_MODE
		s = va("%i %i %i %i %i %i %i %f %f %f %i %i %i %i %i %i",
			p_state->stats[STAT_HEALTH],
			p_state->stats[STAT_ARMOR],
			p_state->stats[STAT_WEAPONS],
			p_state->stats[STAT_ITEMS],
			p_state->weapon,
			p_state->weaponstate,
			p_state->batteryCharge,
			p_state->viewangles[0],
			p_state->viewangles[1],
			p_state->viewangles[2],
			p_state->forcePowersKnown,
			p_state->forcePower,
			p_state->saberActive,
			p_state->saberAnimLevel,
			p_state->saberLockEnemy,
			p_state->saberLockTime
		);
#else
		//				|general info				  |-force powers |-saber 1		|-saber 2										  |-general saber
		s = va(
			"%i %i %i %i %i %i %i %f %f %f %i %i %i %i %i %s %i %i %i %i %i %i %i %i %i %i %i %i %i %i %i %i %s %i %i %i %i %i %i %i %i %i %i %i %i %i %i %i %i %i %i %i %i",
			p_state->stats[STAT_HEALTH],
			p_state->stats[STAT_ARMOR],
			p_state->stats[STAT_WEAPONS],
			p_state->stats[STAT_ITEMS],
			p_state->weapon,
			p_state->weaponstate,
			p_state->batteryCharge,
			p_state->viewangles[0],
			p_state->viewangles[1],
			p_state->viewangles[2],
			//force power data
			p_state->forcePowersKnown,
			p_state->forcePower,
			p_state->forcePowerMax,
			p_state->forcePowerRegenRate,
			p_state->forcePowerRegenAmount,
			//saber 1 data
			p_state->saber[0].name,
			p_state->saber[0].blade[0].active,
			p_state->saber[0].blade[1].active,
			p_state->saber[0].blade[2].active,
			p_state->saber[0].blade[3].active,
			p_state->saber[0].blade[4].active,
			p_state->saber[0].blade[5].active,
			p_state->saber[0].blade[6].active,
			p_state->saber[0].blade[7].active,
			p_state->saber[0].blade[0].color,
			p_state->saber[0].blade[1].color,
			p_state->saber[0].blade[2].color,
			p_state->saber[0].blade[3].color,
			p_state->saber[0].blade[4].color,
			p_state->saber[0].blade[5].color,
			p_state->saber[0].blade[6].color,
			p_state->saber[0].blade[7].color,
			//saber 2 data
			p_state->saber[1].name,
			p_state->saber[1].blade[0].active,
			p_state->saber[1].blade[1].active,
			p_state->saber[1].blade[2].active,
			p_state->saber[1].blade[3].active,
			p_state->saber[1].blade[4].active,
			p_state->saber[1].blade[5].active,
			p_state->saber[1].blade[6].active,
			p_state->saber[1].blade[7].active,
			p_state->saber[1].blade[0].color,
			p_state->saber[1].blade[1].color,
			p_state->saber[1].blade[2].color,
			p_state->saber[1].blade[3].color,
			p_state->saber[1].blade[4].color,
			p_state->saber[1].blade[5].color,
			p_state->saber[1].blade[6].color,
			p_state->saber[1].blade[7].color,
			//general saber data
			p_state->saberStylesKnown,
			p_state->saberAnimLevel,
			p_state->saberLockEnemy,
			p_state->saberLockTime
		);
		// who he is (2026-12-23), last: the game's md_playersave_character (g_client.cpp G_KeepPlayerCharacter). Here it
		// also goes into the autosave.
		if (Cvar_VariableString("md_playersave_character")[0])
		{
			s = va("%s @%s", s, Cvar_VariableString("md_playersave_character"));
		}
#endif
		Cvar_Set(sCVARNAME_PLAYERSAVE, s);

		//ammo
		s2 = "";
		for (i = 0; i < AMMO_MAX; i++)
		{
			s2 = va("%s %i", s2, p_state->ammo[i]);
		}
		Cvar_Set("playerammo", s2);

		//inventory
		s2 = "";
		for (i = 0; i < INV_MAX; i++)
		{
			s2 = va("%s %i", s2, p_state->inventory[i]);
		}
		Cvar_Set("playerinv", s2);

		// the new JK2 stuff - force powers, etc...
		//
		s2 = "";
		for (i = 0; i < NUM_FORCE_POWERS; i++)
		{
			s2 = va("%s %i", s2, p_state->forcePowerLevel[i]);
		}
		Cvar_Set("playerfplvl", s2);
	}
}

// Restart the server on a different map
//
static void SV_MapTransition_f()
{
	const char* spawntarget = nullptr;

#ifdef JK2_MODE
	SCR_PrecacheScreenshot();
#endif
	SV_Player_EndOfLevelSave();

	spawntarget = Cmd_Argv(2);
	if (*spawntarget != '\0')
	{
		Cvar_Set("spawntarget", spawntarget);
	}
	else
	{
		Cvar_Set("spawntarget", "");
	}

	SV_Map_(eForceReload_NOTHING);
}

/*
==================
SV_Map_f

Restart the server on a different map, but clears a cvar so that typing "map blah" doesn't try and preserve
player weapons/ammo/etc from the previous level that you haven't really exited (ie ignores KEEP_PREV on spawn points)
==================
*/
#ifdef JK2_MODE
extern void SCR_UnprecacheScreenshot();
#endif
static void SV_Map_f()
{
	Cvar_Set(sCVARNAME_PLAYERSAVE, "");
	Cvar_Set("spawntarget", "");
	Cvar_Set("tier_storyinfo", "0");
	Cvar_Set("tiers_complete", "");
#ifdef JK2_MODE
	SCR_UnprecacheScreenshot();
#endif

	ForceReload_e e_force_reload = eForceReload_NOTHING; // default for normal load

	const char* cmd = Cmd_Argv(0);
	if (!Q_stricmp(cmd, "devmapbsp"))
		e_force_reload = eForceReload_BSP;
	else if (!Q_stricmp(cmd, "devmapmdl"))
		e_force_reload = eForceReload_MODELS;
	else if (!Q_stricmp(cmd, "devmapall"))
		e_force_reload = eForceReload_ALL;

	auto cheat = static_cast<qboolean>(!Q_stricmpn(cmd, "devmap", 6));

	// retain old cheat state
	if (!cheat && Cvar_VariableIntegerValue("helpUsObi"))
		cheat = qtrue;

	if (SV_Map_(e_force_reload))
	{
		// set the cheat value
		// if the level was started with "map <levelname>", then
		// cheats will not be allowed.  If started with "devmap <levelname>"
		// then cheats will be allowed
		Cvar_Set("helpUsObi", cheat ? "1" : "0");
	}
#ifdef JK2_MODE
	Cvar_Set("cg_missionstatusscreen", "1");
#endif
}

/*
==================
SV_LoadTransition_f
==================
*/
void SV_LoadTransition_f()
{
	const char* spawntarget = nullptr;

	const char* map = Cmd_Argv(1);
	if (!*map)
	{
		return;
	}

	qbLoadTransition = qtrue;

#ifdef JK2_MODE
	SCR_PrecacheScreenshot();
#endif
	SV_Player_EndOfLevelSave();

	//Save the full current state of the current map so we can return to it later
	SG_WriteSavegame(va("hub/%s", sv_mapname->string), qfalse);

	//set the spawntarget if there is one
	spawntarget = Cmd_Argv(2);
	if (*spawntarget != '\0')
	{
		Cvar_Set("spawntarget", spawntarget);
	}
	else
	{
		Cvar_Set("spawntarget", "");
	}

	if (!SV_TryLoadTransition(map))
	{
		//couldn't load a savegame
		SV_Map_(eForceReload_NOTHING);
	}
	qbLoadTransition = qfalse;
}

//===============================================================

static char* ivtos(const vec3_t v)
{
	static int index;
	static char str[8][32];

	// use an array so that multiple vtos won't collide
	char* s = str[index];
	index = index + 1 & 7;

	Com_sprintf(s, 32, "( %i %i %i )", static_cast<int>(v[0]), static_cast<int>(v[1]), static_cast<int>(v[2]));

	return s;
}

/*
================
SV_Status_f
================
*/
static void SV_Status_f()
{
#else
#include "qcommon/stringed_ingame.h"
#include "server/sv_gameapi.h"
#include "qcommon/game_version.h"

/*
===============================================================================

OPERATOR CONSOLE ONLY COMMANDS

These commands can only be entered from stdin or by a remote operator datagram
===============================================================================
*/

const char* SV_GetStringEdString(char* refSection, char* refName)
{
	//Well, it would've been lovely doing it the above way, but it would mean mixing
	//languages for the client depending on what the server is. So we'll mark this as
	//a stringed reference with @@@ and send the refname to the client, and when it goes
	//to print it will get scanned for the stringed reference indication and dealt with
	//properly.
	static char text[1024] = { 0 };
	Com_sprintf(text, sizeof text, "@@@%s", refName);
	return text;
}

/*
==================
SV_GetPlayerByHandle

Returns the player with player id or name from Cmd_Argv(1)
==================
*/
static client_t* SV_GetPlayerByHandle()
{
	client_t* cl = nullptr;
	int i = 0;

	// make sure server is running
	if (!com_sv_running->integer)
	{
		return nullptr;
	}

	if (Cmd_Argc() < 2)
	{
		Com_Printf("No player specified.\n");
		return nullptr;
	}

	char* s = Cmd_Argv(1);

	// Check whether this is a numeric player handle
	for (i = 0; s[i] >= '0' && s[i] <= '9'; i++);

	if (!s[i])
	{
		const int plid = atoi(s);

		// Check for numeric playerid match
		if (plid >= 0 && plid < sv_maxclients->integer)
		{
			cl = &svs.clients[plid];

			if (cl->state)
				return cl;
		}
	}

	// check for a name match
	for (i = 0, cl = svs.clients; i < sv_maxclients->integer; i++, cl++)
	{
		char clean_name[64];
		if (!cl->state)
		{
			continue;
		}
		if (!Q_stricmp(cl->name, s))
		{
			return cl;
		}

		Q_strncpyz(clean_name, cl->name, sizeof clean_name);
		Q_StripColor(clean_name);
		//Q_CleanStr( cleanName );
		if (!Q_stricmp(clean_name, s))
		{
			return cl;
		}
	}

	Com_Printf("Player %s is not on the server\n", s);

	return nullptr;
}

/*
==================
SV_GetPlayerByNum

Returns the player with idnum from Cmd_Argv(1)
==================
*/
static client_t* SV_GetPlayerByNum(void)
{
	// make sure server is running
	if (!com_sv_running->integer)
	{
		return nullptr;
	}

	if (Cmd_Argc() < 2)
	{
		Com_Printf("No player specified.\n");
		return nullptr;
	}

	char* s = Cmd_Argv(1);

	for (int i = 0; s[i]; i++)
	{
		if (s[i] < '0' || s[i] > '9')
		{
			Com_Printf("Bad slot number: %s\n", s);
			return nullptr;
		}
	}
	const int idnum = atoi(s);
	if (idnum < 0 || idnum >= sv_maxclients->integer)
	{
		Com_Printf("Bad client slot: %i\n", idnum);
		return nullptr;
	}

	client_t* cl = &svs.clients[idnum];
	if (!cl->state)
	{
		Com_Printf("Client %i is not active\n", idnum);
		return nullptr;
	}
	return cl;
}

//=========================================================

/*
==================
SV_Map_f

Restart the server on a different map
==================
*/
static void SV_Map_f(void)
{
	qboolean kill_bots, cheat;
	char expanded[MAX_QPATH] = { 0 }, mapname[MAX_QPATH] = { 0 };

	char* map = Cmd_Argv(1);
	if (!map)
		return;

	// make sure the level exists before trying to change, so that
	// a typo at the server console won't end the game
	if (strchr(map, '\\'))
	{
		Com_Printf("Can't have mapnames with a \\\n");
		return;
	}

	Com_sprintf(expanded, sizeof expanded, "maps/%s.bsp", map);
	if (FS_ReadFile(expanded, nullptr) == -1)
	{
		Com_Printf("Can't find map %s\n", expanded);
		return;
	}

	// force latched values to get set
	Cvar_Get("g_gametype", "0", CVAR_SERVERINFO | CVAR_LATCH);

	const char* cmd = Cmd_Argv(0);
	if (!Q_stricmpn(cmd, "devmap", 6))
	{
		cheat = qtrue;
		kill_bots = qtrue;
	}
	else if (Cvar_VariableValue("g_gametype") == GT_SINGLE_PLAYER)
	{
		cheat = qfalse; // missions too (2026-12-24, was qtrue): cheats are only on with devmap
		kill_bots = qtrue;
	}
	else
	{
		cheat = qfalse;
		kill_bots = qfalse;
	}

	// save the map name here cause on a map restart we reload the SJE-mpconfig.cfg
	// and thus nuke the arguments of the map command
	Q_strncpyz(mapname, map, sizeof mapname);

	ForceReload_e eForceReload = eForceReload_NOTHING; // default for normal load

	if (!Q_stricmp(cmd, "devmapmdl"))
	{
		eForceReload = eForceReload_MODELS;
	}
	else if (!Q_stricmp(cmd, "devmapall"))
	{
		eForceReload = eForceReload_ALL;
	}

	if (!cheat)
	{
		Cvar_Set("timescale", "1"); // (2026-12-24) none left over from a map with cheats, or from a slow motion that was cut off
	}

	// start up the map
	SV_SpawnServer(mapname, kill_bots, eForceReload);

	// set the cheat value
	// if the level was started with "map <levelname>", then
	// cheats will not be allowed.  If started with "devmap <levelname>"
	// then cheats will be allowed
	Cvar_Set("sv_cheats", cheat ? "1" : "0");
}

/*
================
SV_MapRestart_f

Completely restarts a level, but doesn't send a new gamestate to the clients.
This allows fair starts with variable load times.
================
*/
static void SV_MapRestart_f(void)
{
	int i = 0;
	qboolean isBot;
	int delay = 0;

	// make sure we aren't restarting twice in the same frame
	if (com_frameTime == sv.serverId)
	{
		return;
	}

	// make sure server is running
	if (!com_sv_running->integer)
	{
		Com_Printf("Server is not running.\n");
		return;
	}

	if (sv.restartTime)
	{
		return;
	}

	if (Cmd_Argc() > 1)
	{
		delay = atoi(Cmd_Argv(1));
	}
	else
	{
		delay = 5;
	}
	if (delay)
	{
		sv.restartTime = sv.time + delay * 1000;
		SV_SetConfigstring(CS_WARMUP, va("%i", sv.restartTime));
		return;
	}

	// check for changes in variables that can't just be restarted
	// check for maxclients change
	if (sv_maxclients->modified || sv_gametype->modified)
	{
		char mapname[MAX_QPATH];

		Com_Printf("variable change -- restarting.\n");
		// restart the map the slow way
		Q_strncpyz(mapname, Cvar_VariableString("mapname"), sizeof mapname);

		SV_SpawnServer(mapname, qfalse, eForceReload_NOTHING);
		return;
	}

	SV_StopAutoRecordDemos();

	// toggle the server bit so clients can detect that a
	// map_restart has happened
	svs.snapFlagServerBit ^= SNAPFLAG_SERVERCOUNT;

	// generate a new serverid
	// TTimo - don't update restartedserverId there, otherwise we won't deal correctly with multiple map_restart
	sv.serverId = com_frameTime;
	Cvar_Set("sv_serverid", va("%i", sv.serverId));

	time(&sv.realMapTimeStarted);
	sv.demosPruned = qfalse;

	// if a map_restart occurs while a client is changing maps, we need
	// to give them the correct time so that when they finish loading
	// they don't violate the backwards time check in cl_cgame.c
	for (i = 0; i < sv_maxclients->integer; i++)
	{
		if (svs.clients[i].state == CS_PRIMED)
		{
			svs.clients[i].oldServerTime = sv.restartTime;
		}
	}

	// reset all the vm data in place without changing memory allocation
	// note that we do NOT set sv.state = SS_LOADING, so configstrings that
	// had been changed from their default values will generate broadcast updates
	sv.state = SS_LOADING;
	sv.restarting = qtrue;

	SV_RestartGame();

	// run a few frames to allow everything to settle
	for (i = 0; i < 4; i++)
	{
		GVM_RunFrame(sv.time);
		sv.time += 100;
		svs.time += 100;
	}

	sv.state = SS_GAME;
	sv.restarting = qfalse;

	// connect and begin all the clients
	for (i = 0; i < sv_maxclients->integer; i++)
	{
		client_t* client = &svs.clients[i];

		// send the new gamestate to all connected clients
		if (client->state < CS_CONNECTED)
		{
			continue;
		}

		if (client->netchan.remoteAddress.type == NA_BOT)
		{
			isBot = qtrue;
		}
		else
		{
			isBot = qfalse;
		}

		// add the map_restart command
		SV_AddServerCommand(client, "map_restart\n");

		// connect the client again, without the firstTime flag
		const char* denied = GVM_ClientConnect(i, qfalse, isBot);
		if (denied)
		{
			// this generally shouldn't happen, because the client
			// was connected before the level change
			SV_DropClient(client, denied);
			Com_Printf("SV_MapRestart_f(%d): dropped client %i - denied!\n", delay, i);
			continue;
		}

		if (client->state == CS_ACTIVE)
			SV_ClientEnterWorld(client, &client->lastUsercmd);
		else
		{
			// If we don't reset client->lastUsercmd and are restarting during map load,
			// the client will hang because we'll use the last Usercmd from the previous map,
			// which is wrong obviously.
			SV_ClientEnterWorld(client, nullptr);
		}
	}

	// run another frame to allow things to look at all the players
	GVM_RunFrame(sv.time);
	sv.time += 100;
	svs.time += 100;

	SV_BeginAutoRecordDemos();
}

//===============================================================

/*
==================
SV_KickBlankPlayers
==================
*/
static void SV_KickBlankPlayers(void)
{
	client_t* cl = nullptr;
	int i = 0;

	// make sure server is running
	if (!com_sv_running->integer)
	{
		return;
	}

	// check for a name match
	for (i = 0, cl = svs.clients; i < sv_maxclients->integer; i++, cl++)
	{
		char cleanName[64];
		if (!cl->state)
		{
			continue;
		}
		if (cl->netchan.remoteAddress.type == NA_LOOPBACK)
		{
			continue;
		}
		if (!Q_stricmp(cl->name, ""))
		{
			SV_DropClient(cl, SV_GetStringEdString("MP_SVGAME", "WAS_KICKED")); // "was kicked" );
			cl->lastPacketTime = svs.time; // in case there is a funny zombie
			continue;
		}

		Q_strncpyz(cleanName, cl->name, sizeof cleanName);
		Q_StripColor(cleanName);
		//Q_CleanStr( cleanName );
		if (!Q_stricmp(cleanName, ""))
		{
			SV_DropClient(cl, SV_GetStringEdString("MP_SVGAME", "WAS_KICKED")); // "was kicked" );
			cl->lastPacketTime = svs.time; // in case there is a funny zombie
		}
	}
}

/*
==================
SV_Kick_f

Kick a user off of the server
==================
*/
static void SV_Kick_f(void)
{
	// make sure server is running
	if (!com_sv_running->integer)
	{
		Com_Printf("Server is not running.\n");
		return;
	}

	if (Cmd_Argc() != 2)
	{
		Com_Printf("Usage: kick <player name>\nkick all = kick everyone\nkick allbots = kick all bots\n");
		return;
	}

	if (!Q_stricmp(Cmd_Argv(1), "Padawan"))
	{
		//if you try to kick the default name, also try to kick ""
		SV_KickBlankPlayers();
	}

	client_t* cl = SV_GetPlayerByHandle();
	if (!cl)
	{
		int i = 0;
		if (!Q_stricmp(Cmd_Argv(1), "all"))
		{
			for (i = 0, cl = svs.clients; i < sv_maxclients->integer; i++, cl++)
			{
				if (!cl->state)
				{
					continue;
				}
				if (cl->netchan.remoteAddress.type == NA_LOOPBACK)
				{
					continue;
				}
				SV_DropClient(cl, SV_GetStringEdString("MP_SVGAME", "WAS_KICKED")); // "was kicked" );
				cl->lastPacketTime = svs.time; // in case there is a funny zombie
			}
		}
		else if (!Q_stricmp(Cmd_Argv(1), "allbots"))
		{
			for (i = 0, cl = svs.clients; i < sv_maxclients->integer; i++, cl++)
			{
				if (!cl->state)
				{
					continue;
				}
				if (cl->netchan.remoteAddress.type != NA_BOT)
				{
					continue;
				}
				SV_DropClient(cl, SV_GetStringEdString("MP_SVGAME", "WAS_KICKED")); // "was kicked" );
				cl->lastPacketTime = svs.time; // in case there is a funny zombie
			}
		}
		return;
	}
	if (cl->netchan.remoteAddress.type == NA_LOOPBACK)
	{
		Com_Printf("Cannot kick host player\n");
		return;
	}

	SV_DropClient(cl, SV_GetStringEdString("MP_SVGAME", "WAS_KICKED")); // "was kicked" );
	cl->lastPacketTime = svs.time; // in case there is a funny zombie
}

/*
==================
SV_KickBots_f

Kick all bots off of the server
==================
*/
static void SV_KickBots_f(void)
{
	client_t* cl = nullptr;
	int i = 0;

	// make sure server is running
	if (!com_sv_running->integer)
	{
		Com_Printf("Server is not running.\n");
		return;
	}

	for (i = 0, cl = svs.clients; i < sv_maxclients->integer; i++, cl++)
	{
		if (!cl->state)
		{
			continue;
		}

		if (cl->netchan.remoteAddress.type != NA_BOT)
		{
			continue;
		}

		SV_DropClient(cl, SV_GetStringEdString("MP_SVGAME", "WAS_KICKED")); // "was kicked" );
		cl->lastPacketTime = svs.time; // in case there is a funny zombie
	}
}

/*
==================
SV_KickAll_f

Kick all users off of the server
==================
*/
static void SV_KickAll_f(void)
{
	client_t* cl = nullptr;
	int i = 0;

	// make sure server is running
	if (!com_sv_running->integer)
	{
		Com_Printf("Server is not running.\n");
		return;
	}

	for (i = 0, cl = svs.clients; i < sv_maxclients->integer; i++, cl++)
	{
		if (!cl->state)
		{
			continue;
		}

		if (cl->netchan.remoteAddress.type == NA_LOOPBACK)
		{
			continue;
		}

		SV_DropClient(cl, SV_GetStringEdString("MP_SVGAME", "WAS_KICKED")); // "was kicked" );
		cl->lastPacketTime = svs.time; // in case there is a funny zombie
	}
}

/*
==================
SV_KickNum_f

Kick a user off of the server
==================
*/
static void SV_KickNum_f(void)
{
	// make sure server is running
	if (!com_sv_running->integer)
	{
		Com_Printf("Server is not running.\n");
		return;
	}

	if (Cmd_Argc() != 2)
	{
		Com_Printf("Usage: %s <client number>\n", Cmd_Argv(0));
		return;
	}

	client_t* cl = SV_GetPlayerByNum();
	if (!cl)
	{
		return;
	}
	if (cl->netchan.remoteAddress.type == NA_LOOPBACK)
	{
		Com_Printf("Cannot kick host player\n");
		return;
	}

	SV_DropClient(cl, SV_GetStringEdString("MP_SVGAME", "WAS_KICKED")); // "was kicked" );
	cl->lastPacketTime = svs.time; // in case there is a funny zombie
}

/*
==================
SV_RehashBans_f

Load saved bans from file.
==================
*/
static void SV_RehashBans_f(void)
{
	int filelen = 0;
	fileHandle_t readfrom = 0;
	char filepath[MAX_QPATH];

	// make sure server is running
	if (!com_sv_running->integer)
	{
		return;
	}

	serverBansCount = 0;

	if (!sv_banFile->string || !*sv_banFile->string)
		return;

	Com_sprintf(filepath, sizeof filepath, "%s/%s", FS_GetCurrentGameDir(), sv_banFile->string);

	if ((filelen = FS_SV_FOpenFileRead(filepath, &readfrom)) >= 0)
	{
		char* newlinepos = nullptr;
		char* maskpos = nullptr;
		char* textbuf = nullptr;
		int index = 0;
		if (filelen < 2)
		{
			// Don't bother if file is too short.
			FS_FCloseFile(readfrom);
			return;
		}

		char* curpos = textbuf = static_cast<char*>(Z_Malloc(filelen, TAG_TEMP_WORKSPACE));

		filelen = FS_Read(textbuf, filelen, readfrom);
		FS_FCloseFile(readfrom);

		const char* endpos = textbuf + filelen;

		for (index = 0; index < SERVER_MAXBANS && curpos + 2 < endpos; index++)
		{
			// find the end of the address string
			for (maskpos = curpos + 2; maskpos < endpos && *maskpos != ' '; maskpos++);

			if (maskpos + 1 >= endpos)
				break;

			*maskpos = '\0';
			maskpos++;

			// find the end of the subnet specifier
			for (newlinepos = maskpos; newlinepos < endpos && *newlinepos != '\n'; newlinepos++);

			if (newlinepos >= endpos)
				break;

			*newlinepos = '\0';

			if (NET_StringToAdr(curpos + 2, &serverBans[index].ip))
			{
				serverBans[index].isexception = static_cast<qboolean>(curpos[0] != '0');
				serverBans[index].subnet = atoi(maskpos);

				if (serverBans[index].ip.type == NA_IP &&
					(serverBans[index].subnet < 1 || serverBans[index].subnet > 32))
				{
					serverBans[index].subnet = 32;
				}
			}

			curpos = newlinepos + 1;
		}

		serverBansCount = index;

		Z_Free(textbuf);
	}
}

/*
==================
SV_WriteBans

Save bans to file.
==================
*/
static void SV_WriteBans(void)
{
	fileHandle_t writeto = 0;
	char filepath[MAX_QPATH];

	if (!sv_banFile->string || !*sv_banFile->string)
		return;

	Com_sprintf(filepath, sizeof filepath, "%s/%s", FS_GetCurrentGameDir(), sv_banFile->string);

	if ((writeto = FS_SV_FOpenFileWrite(filepath)))
	{
		for (int index = 0; index < serverBansCount; index++)
		{
			char writebuf[128];
			const serverBan_t* curban = &serverBans[index];

			Com_sprintf(writebuf, sizeof writebuf, "%d %s %d\n",
				curban->isexception, NET_AdrToString(curban->ip), curban->subnet);
			FS_Write(writebuf, strlen(writebuf), writeto);
		}

		FS_FCloseFile(writeto);
	}
}

/*
==================
SV_DelBanEntryFromList

Remove a ban or an exception from the list.
==================
*/

static qboolean SV_DelBanEntryFromList(const int index)
{
	if (index == serverBansCount - 1)
		serverBansCount--;
	else if (index < static_cast<int>(std::size(serverBans)) - 1)
	{
		memmove(serverBans + index, serverBans + index + 1, (static_cast<size_t>(serverBansCount) - index - 1) * sizeof * serverBans);
		serverBansCount--;
	}
	else
		return qtrue;

	return qfalse;
}

/*
==================
SV_ParseCIDRNotation

Parse a CIDR notation type string and return a netadr_t and suffix by reference
==================
*/

static qboolean SV_ParseCIDRNotation(netadr_t* dest, int* mask, char* adrstr)
{
	char* suffix = strchr(adrstr, '/');
	if (suffix)
	{
		*suffix = '\0';
		suffix++;
	}

	if (!NET_StringToAdr(adrstr, dest))
		return qtrue;

	if (suffix)
	{
		*mask = atoi(suffix);

		if (dest->type == NA_IP)
		{
			if (*mask < 1 || *mask > 32)
				*mask = 32;
		}
		else
			*mask = 32;
	}
	//else if ( dest->type == NA_IP )
	//	*mask = 32;
	else
		*mask = 32;

	return qfalse;
}

/*
==================
SV_AddBanToList

Ban a user from being able to play on this server based on his ip address.
==================
*/

static void SV_AddBanToList(const qboolean isexception)
{
	netadr_t ip;
	int index = 0, mask = 0;
	serverBan_t* curban = nullptr;

	// make sure server is running
	if (!com_sv_running->integer)
	{
		Com_Printf("Server is not running.\n");
		return;
	}

	const int argc = Cmd_Argc();

	if (argc < 2 || argc > 3)
	{
		Com_Printf("Usage: %s (ip[/subnet] | clientNum [subnet])\n", Cmd_Argv(0));
		return;
	}

	if (serverBansCount >= static_cast<int>(std::size(serverBans)))
	{
		Com_Printf("Error: Maximum number of bans/exceptions exceeded.\n");
		return;
	}

	char* banstring = Cmd_Argv(1);

	if (strchr(banstring, '.') /*|| strchr( banstring, ':' )*/)
	{
		// This is an ip address, not a client num.

		if (SV_ParseCIDRNotation(&ip, &mask, banstring))
		{
			Com_Printf("Error: Invalid address %s\n", banstring);
			return;
		}
	}
	else
	{
		// client num.

		const client_t* cl = SV_GetPlayerByNum();

		if (!cl)
		{
			Com_Printf("Error: Playernum %s does not exist.\n", Cmd_Argv(1));
			return;
		}

		ip = cl->netchan.remoteAddress;

		if (argc == 3)
		{
			mask = atoi(Cmd_Argv(2));

			if (ip.type == NA_IP)
			{
				if (mask < 1 || mask > 32)
					mask = 32;
			}
			else
				mask = 32;
		}
		else
			mask = 32;
	}

	if (ip.type != NA_IP)
	{
		Com_Printf("Error: Can ban players connected via the internet only.\n");
		return;
	}

	// first check whether a conflicting ban exists that would supersede the new one.
	for (index = 0; index < serverBansCount; index++)
	{
		char addy2[NET_ADDRSTRMAXLEN];
		curban = &serverBans[index];

		if (curban->subnet <= mask)
		{
			if ((curban->isexception || !isexception) && NET_CompareBaseAdrMask(curban->ip, ip, curban->subnet))
			{
				Q_strncpyz(addy2, NET_AdrToString(ip), sizeof addy2);

				Com_Printf("Error: %s %s/%d supersedes %s %s/%d\n", curban->isexception ? "Exception" : "Ban",
					NET_AdrToString(curban->ip), curban->subnet,
					isexception ? "exception" : "ban", addy2, mask);
				return;
			}
		}
		if (curban->subnet >= mask)
		{
			if (!curban->isexception && isexception && NET_CompareBaseAdrMask(curban->ip, ip, mask))
			{
				Q_strncpyz(addy2, NET_AdrToString(curban->ip), sizeof addy2);

				Com_Printf("Error: %s %s/%d supersedes already existing %s %s/%d\n", isexception ? "Exception" : "Ban",
					NET_AdrToString(ip), mask,
					curban->isexception ? "exception" : "ban", addy2, curban->subnet);
				return;
			}
		}
	}

	// now delete bans that are superseded by the new one
	index = 0;
	while (index < serverBansCount)
	{
		curban = &serverBans[index];

		if (curban->subnet > mask && (!curban->isexception || isexception) && NET_CompareBaseAdrMask(
			curban->ip, ip, mask))
			SV_DelBanEntryFromList(index);
		else
			index++;
	}

	serverBans[serverBansCount].ip = ip;
	serverBans[serverBansCount].subnet = mask;
	serverBans[serverBansCount].isexception = isexception;

	serverBansCount++;

	SV_WriteBans();

	Com_Printf("Added %s: %s/%d\n", isexception ? "ban exception" : "ban",
		NET_AdrToString(ip), mask);
}

/*
==================
SV_DelBanFromList

Remove a ban or an exception from the list.
==================
*/

static void SV_DelBanFromList(const qboolean isexception)
{
	int index = 0, mask = 0;
	netadr_t ip;

	// make sure server is running
	if (!com_sv_running->integer)
	{
		Com_Printf("Server is not running.\n");
		return;
	}

	if (Cmd_Argc() != 2)
	{
		Com_Printf("Usage: %s (ip[/subnet] | num)\n", Cmd_Argv(0));
		return;
	}

	char* banstring = Cmd_Argv(1);

	if (strchr(banstring, '.') || strchr(banstring, ':'))
	{
		if (SV_ParseCIDRNotation(&ip, &mask, banstring))
		{
			Com_Printf("Error: Invalid address %s\n", banstring);
			return;
		}

		index = 0;

		while (index < serverBansCount)
		{
			const serverBan_t* curban = &serverBans[index];

			if (curban->isexception == isexception &&
				curban->subnet >= mask &&
				NET_CompareBaseAdrMask(curban->ip, ip, mask))
			{
				Com_Printf("Deleting %s %s/%d\n",
					isexception ? "exception" : "ban",
					NET_AdrToString(curban->ip), curban->subnet);

				SV_DelBanEntryFromList(index);
			}
			else
				index++;
		}
	}
	else
	{
		int count = 0;
		const int todel = atoi(Cmd_Argv(1));

		if (todel < 1 || todel > serverBansCount)
		{
			Com_Printf("Error: Invalid ban number given\n");
			return;
		}

		for (index = 0; index < serverBansCount; index++)
		{
			if (serverBans[index].isexception == isexception)
			{
				count++;

				if (count == todel)
				{
					Com_Printf("Deleting %s %s/%d\n",
						isexception ? "exception" : "ban",
						NET_AdrToString(serverBans[index].ip), serverBans[index].subnet);

					SV_DelBanEntryFromList(index);

					break;
				}
			}
		}
	}

	SV_WriteBans();
}

/*
==================
SV_ListBans_f

List all bans and exceptions on console
==================
*/

static void SV_ListBans_f(void)
{
	int index = 0, count = 0;
	serverBan_t* ban = nullptr;

	// make sure server is running
	if (!com_sv_running->integer)
	{
		Com_Printf("Server is not running.\n");
		return;
	}

	// List all bans
	for (index = count = 0; index < serverBansCount; index++)
	{
		ban = &serverBans[index];
		if (!ban->isexception)
		{
			count++;

			Com_Printf("Ban #%d: %s/%d\n", count,
				NET_AdrToString(ban->ip), ban->subnet);
		}
	}
	// List all exceptions
	for (index = count = 0; index < serverBansCount; index++)
	{
		ban = &serverBans[index];
		if (ban->isexception)
		{
			count++;

			Com_Printf("Except #%d: %s/%d\n", count,
				NET_AdrToString(ban->ip), ban->subnet);
		}
	}
}

/*
==================
SV_FlushBans_f

Delete all bans and exceptions.
==================
*/

static void SV_FlushBans_f(void)
{
	// make sure server is running
	if (!com_sv_running->integer)
	{
		Com_Printf("Server is not running.\n");
		return;
	}

	serverBansCount = 0;

	// empty the ban file.
	SV_WriteBans();

	Com_Printf("All bans and exceptions have been deleted.\n");
}

static void SV_BanAddr_f(void)
{
	SV_AddBanToList(qfalse);
}

static void SV_ExceptAddr_f(void)
{
	SV_AddBanToList(qtrue);
}

static void SV_BanDel_f(void)
{
	SV_DelBanFromList(qfalse);
}

static void SV_ExceptDel_f(void)
{
	SV_DelBanFromList(qtrue);
}

static const char* SV_CalcUptime(void)
{
	static char buf[MAX_STRING_CHARS / 4] = { '\0' };
	char tmp[64] = { '\0' };
	time_t currTime = 0;

	time(&currTime);

	int secs = difftime(currTime, svs.startTime);
	int mins = secs / 60;
	int hours = mins / 60;
	const int days = hours / 24;

	secs %= 60;
	mins %= 60;
	hours %= 24;
	//days %= 365;

	buf[0] = '\0';
	if (days > 0)
	{
		Com_sprintf(tmp, sizeof tmp, "%i days ", days);
		Q_strcat(buf, sizeof buf, tmp);
	}

	Com_sprintf(tmp, sizeof tmp, "%ih%im%is", hours, mins, secs);
	Q_strcat(buf, sizeof buf, tmp);

	return buf;
}

/*
================
SV_Status_f
================
*/
static void SV_Status_f()
{
	int i = 0, bots = 0;
	client_t* cl = nullptr;
	playerState_t* ps = nullptr;
	const char* s = nullptr;
	int ping = 0;
	qboolean avoidTruncation = qfalse;
#endif
	// make sure server is running
	if (!com_sv_running->integer)
	{
		Com_Printf("Server is not running.\n");
		return;
	}

#ifdef SP_GAME
	client_t* cl = &svs.clients[0];

	if (!cl)
	{
		Com_Printf("Server is not running.\n");
		return;
#else
	if (Cmd_Argc() > 1)
	{
		if (!Q_stricmp("notrunc", Cmd_Argv(1)))
		{
			avoidTruncation = qtrue;
		}
	}

	int humans = bots = 0;
	for (i = 0; i < sv_maxclients->integer; i++)
	{
		if (svs.clients[i].state >= CS_CONNECTED)
		{
			if (svs.clients[i].netchan.remoteAddress.type != NA_BOT)
			{
				humans++;
			}
			else
			{
				bots++;
			}
		}
#endif
	}

#if defined(_WIN32)
#define STATUS_OS "Windows"
#elif defined(__linux__)
#define STATUS_OS "Linux"
#elif defined(MACOS_X)
#define STATUS_OS "OSX"
#else
#define STATUS_OS "Unknown"
#endif

#ifdef SP_GAME
	Com_Printf("name    : %s^7\n", cl->name);
	Com_Printf("score   : %i\n", cl->gentity->client->persistant[PERS_SCORE]);
	Com_Printf("version : %s %s %i\n", STATUS_OS, VERSION_STRING_DOTTED, PROTOCOL_VERSION);

	if (com_outcast && com_outcast->integer == 1)
	{
		Com_Printf("game    : Jedi Outcast %s\n", FS_GetCurrentGameDir());
	}
	else
	{
		Com_Printf("game    : Jedi Academy %s\n", FS_GetCurrentGameDir());
	}
	Com_Printf("map     : %s at %s\n", sv_mapname->string, ivtos(cl->gentity->client->origin));
}

/*
===========
SV_Serverinfo_f

Examine the serverinfo string
===========
*/
static void SV_Serverinfo_f()
{
#else
	const char* ded_table[] =
	{
		"listen",
		"lan dedicated",
		"public dedicated",
	};

	char hostname[MAX_HOSTNAMELENGTH] = { 0 };

	Q_strncpyz(hostname, sv_hostname->string, sizeof hostname);
	Q_StripColor(hostname);

	Com_Printf("hostname: %s^7\n", hostname);
	Com_Printf("version : %s %i\n", VERSION_STRING_DOTTED, PROTOCOL_VERSION);
	Com_Printf("game    : %s\n", FS_GetCurrentGameDir());
	Com_Printf("udp/ip  : %s:%i os(%s) type(%s)\n", Cvar_VariableString("net_ip"),
		Cvar_VariableIntegerValue("net_port"), STATUS_OS, ded_table[com_dedicated->integer]);
	Com_Printf("map     : %s gametype(%i)\n", sv_mapname->string, sv_gametype->integer);
	Com_Printf("players : %i humans, %i bots (%i max)\n", humans, bots,
		sv_maxclients->integer - sv_privateClients->integer);
	Com_Printf("uptime  : %s\n", SV_CalcUptime());

	Com_Printf("cl score ping name            address                                 rate \n");
	Com_Printf("-- ----- ---- --------------- --------------------------------------- -----\n");
	for (i = 0, cl = svs.clients; i < sv_maxclients->integer; i++, cl++)
	{
		char state[32];
		if (!cl->state)
			continue;

		if (cl->state == CS_CONNECTED)
			Q_strncpyz(state, "CON ", sizeof state);
		else if (cl->state == CS_ZOMBIE)
			Q_strncpyz(state, "ZMB ", sizeof state);
		else
		{
			ping = cl->ping < 9999 ? cl->ping : 9999;
			Com_sprintf(state, sizeof state, "%4i", ping);
		}

		ps = SV_GameclientNum(i);
		s = NET_AdrToString(cl->netchan.remoteAddress);

		if (!avoidTruncation)
		{
			Com_Printf("%2i %5i %s %-15.15s ^7%39s %5i\n",
				i,
				ps->persistant[PERS_SCORE],
				state,
				cl->name,
				s,
				cl->rate
			);
		}
		else
		{
			Com_Printf("%2i %5i %s %s ^7%39s %5i\n",
				i,
				ps->persistant[PERS_SCORE],
				state,
				cl->name,
				s,
				cl->rate
			);
		}
	}
	Com_Printf("\n");
}

char* SV_ExpandNewlines(char* in);
#define SVSAY_PREFIX "Server^7\x19: "

/*
==================
SV_ConSay_f
==================
*/
static void SV_ConSay_f(void)
{
	char text[MAX_SAY_TEXT] = { 0 };

	if (!com_dedicated->integer)
	{
		Com_Printf("Server is not dedicated.\n");
		return;
	}

	// make sure server is running
	if (!com_sv_running->integer)
	{
		Com_Printf("Server is not running.\n");
		return;
	}

	if (Cmd_Argc() < 2)
	{
		return;
	}

	Cmd_ArgsBuffer(text, sizeof text);

	Com_Printf("broadcast: chat \"" SVSAY_PREFIX "%s\\n\"\n", SV_ExpandNewlines(text));
	SV_SendServerCommand(nullptr, "chat \"" SVSAY_PREFIX "%s\"\n", text);
}

#define SVTELL_PREFIX "\x19[Server^7\x19]\x19: "

/*
==================
SV_ConTell_f
==================
*/
static void SV_ConTell_f(void)
{
	char text[MAX_SAY_TEXT] = { 0 };

	if (!com_dedicated->integer)
	{
		Com_Printf("Server is not dedicated.\n");
		return;
	}

	// make sure server is running
	if (!com_sv_running->integer)
	{
		Com_Printf("Server is not running.\n");
		return;
	}

	if (Cmd_Argc() < 3)
	{
		Com_Printf("Usage: svtell <client number> <text>\n");
		return;
	}

	client_t* cl = SV_GetPlayerByNum();
	if (!cl)
	{
		return;
	}

	Cmd_ArgsFromBuffer(2, text, sizeof text);

	Com_Printf("tell: svtell to %s" S_COLOR_WHITE ": %s\n", cl->name, SV_ExpandNewlines(text));
	SV_SendServerCommand(cl, "chat \"" SVTELL_PREFIX S_COLOR_MAGENTA "%s" S_COLOR_WHITE "\"\n", text);
}

const char* forceToggleNamePrints[NUM_FORCE_POWERS] = {
	"HEAL",
	"JUMP",
	"SPEED",
	"PUSH",
	"PULL",
	"MINDTRICK",
	"GRIP",
	"LIGHTNING",
	"DARK RAGE",
	"PROTECT",
	"ABSORB",
	"TEAM HEAL",
	"TEAM REPLENISH",
	"DRAIN",
	"SEEING",
	"SABER OFFENSE",
	"SABER DEFENSE",
	"SABER THROW",
	"STASIS",
	"DESTRUCTION",
	"GRASP",
	"REPULSE",
	"LIGHTNING STRIKE",
	"FEAR",
	"DEADLY SIGHT",
	"BLAST",
	"INSANITY",
	"BLINDING",
	"DARK STASIS",
	"PROJECTION",
};

static void SV_ForceToggle_f(void)
{
	int bits = Cvar_VariableIntegerValue("g_forcePowerDisable");
	int i = 0;

	// make sure server is running
	if (!com_sv_running->integer)
	{
		Com_Printf("Server is not running.\n");
		return;
	}

	if (Cmd_Argc() != 2)
	{
		for (i = 0; i < NUM_FORCE_POWERS; i++)
		{
			if (bits & 1 << i) Com_Printf("%2d [X] %s\n", i, forceToggleNamePrints[i]);
			else Com_Printf("%2d [ ] %s\n", i, forceToggleNamePrints[i]);
		}
		Com_Printf("Example usage: forcetoggle 3(toggles PUSH)\n");
		return;
	}

	const char* s = Cmd_Argv(1);

	if (Q_isanumber(s))
	{
		const int val = atoi(s);
		if (val >= 0 && val < NUM_FORCE_POWERS)
		{
			bits ^= 1 << val;
			Cvar_SetValue("g_forcePowerDisable", bits);
			Com_Printf("%s %s^7\n", forceToggleNamePrints[val], bits & 1 << val ? "^2Enabled" : "^1Disabled");
		}
		else
		{
			for (i = 0; i < NUM_FORCE_POWERS; i++)
			{
				if (bits & 1 << i) Com_Printf("%2d [X] %s\n", i, forceToggleNamePrints[i]);
				else Com_Printf("%2d [ ] %s\n", i, forceToggleNamePrints[i]);
			}
			Com_Printf("Specified a power that does not exist.\nExample usage: forcetoggle 3\n(toggles PUSH)\n");
		}
	}
	else
	{
		for (i = 0; i < NUM_FORCE_POWERS; i++)
		{
			if (bits & 1 << i) Com_Printf("%2d [X] %s\n", i, forceToggleNamePrints[i]);
			else Com_Printf("%2d [ ] %s\n", i, forceToggleNamePrints[i]);
		}
		Com_Printf("Specified a power that does not exist.\nExample usage: forcetoggle 3\n(toggles PUSH)\n");
	}
}

const char* weaponToggleNamePrints[WP_NUM_WEAPONS] = {
	"NO WEAPON",
	"STUN BATON",
	"MELEE",
	"SABER",
	"BRYAR PISTOL",
	"BLASTER",
	"DISRUPTOR",
	"BOWCASTER",
	"REPEATER",
	"DEMP2",
	"FLECHETTE",
	"ROCKET LAUNCHER",
	"THERMAL",
	"TRIP MINE",
	"DET PACK",
	"CONCUSSION",
	"BRYAR OLD",
	"EMPLACED GUN",
	"TURRET"
};

static void SV_WeaponToggle_f(void)
{
	int bits = 0;
	int i = 0;
	const char* cvar_str = nullptr;

	if (sv_gametype->integer == GT_DUEL || sv_gametype->integer == GT_POWERDUEL)
	{
		cvar_str = "g_duelWeaponDisable";
		bits = Cvar_VariableIntegerValue("g_duelWeaponDisable");
	}
	else
	{
		cvar_str = "g_weaponDisable";
		bits = Cvar_VariableIntegerValue("g_weaponDisable");
	}

	// make sure server is running
	if (!com_sv_running->integer)
	{
		Com_Printf("Server is not running.\n");
		return;
	}

	if (Cmd_Argc() != 2)
	{
		for (i = 0; i < WP_NUM_WEAPONS; i++)
		{
			if (bits & 1 << i) Com_Printf("%2d [X] %s\n", i, weaponToggleNamePrints[i]);
			else Com_Printf("%2d [ ] %s\n", i, weaponToggleNamePrints[i]);
		}
		Com_Printf("Example usage: weapontoggle 3(toggles SABER)\n");
		return;
	}

	const char* s = Cmd_Argv(1);

	if (Q_isanumber(s))
	{
		const int val = atoi(s);
		if (val >= 0 && val < WP_NUM_WEAPONS)
		{
			bits ^= 1 << val;
			Cvar_SetValue(cvar_str, bits);
			Com_Printf("%s %s^7\n", weaponToggleNamePrints[val], bits & 1 << val ? "^2Enabled" : "^1Disabled");
		}
		else
		{
			for (i = 0; i < WP_NUM_WEAPONS; i++)
			{
				if (bits & 1 << i) Com_Printf("%2d [X] %s\n", i, weaponToggleNamePrints[i]);
				else Com_Printf("%2d [ ] %s\n", i, weaponToggleNamePrints[i]);
			}
			Com_Printf("Specified a weapon that does not exist.\nExample usage: weapontoggle 3\n(toggles SABER)\n");
		}
	}
	else
	{
		for (i = 0; i < WP_NUM_WEAPONS; i++)
		{
			if (bits & 1 << i) Com_Printf("%2d [X] %s\n", i, weaponToggleNamePrints[i]);
			else Com_Printf("%2d [ ] %s\n", i, weaponToggleNamePrints[i]);
		}
		Com_Printf("Specified a weapon that does not exist.\nExample usage: weapontoggle 3\n(toggles SABER)\n");
	}
}

/*
==================
SV_Heartbeat_f

Also called by SV_DropClient, SV_DirectConnect, and SV_SpawnServer
==================
*/
void SV_Heartbeat_f(void)
{
	svs.nextHeartbeatTime = -9999999;
}

/*
===========
SV_Serverinfo_f

Examine the serverinfo string
===========
*/
static void SV_Serverinfo_f()
{
	// make sure server is running
	if (!com_sv_running->integer)
	{
		Com_Printf("Server is not running.\n");
		return;
	}
#endif
	Com_Printf("Server info settings:\n");
	Info_Print(Cvar_InfoString(CVAR_SERVERINFO));
}

/*
===========
SV_Systeminfo_f

Examine or change the serverinfo string
===========
*/
#ifdef SP_GAME
static void SV_Systeminfo_f()
{
	Com_Printf("System info settings:\n");
	Info_Print(Cvar_InfoString(CVAR_SYSTEMINFO));
}

/*
===========
SV_DumpUser_f

Examine all a users info strings FIXME: move to game
===========
*/
static void SV_DumpUser_f()
{
#else
static void SV_Systeminfo_f(void)
{
	// make sure server is running
	if (!com_sv_running->integer)
	{
		Com_Printf("Server is not running.\n");
		return;
	}

	Com_Printf("System info settings:\n");
	Info_Print(Cvar_InfoString_Big(CVAR_SYSTEMINFO));
}

/*
===========
SV_DumpUser_f

Examine all a users info strings FIXME: move to game
===========
*/
static void SV_DumpUser_f(void)
{
#endif
	// make sure server is running
	if (!com_sv_running->integer)
	{
		Com_Printf("Server is not running.\n");
		return;
	}

#ifdef SP_GAME
	if (Cmd_Argc() != 1)
	{
		Com_Printf("Usage: info\n");
		return;
	}

	const client_t* cl = &svs.clients[0];
	if (!cl->state)
	{
		Com_Printf("Client is not active\n");
#else
	if (Cmd_Argc() != 2)
	{
		Com_Printf("Usage: dumpuser <userid>\n");
		return;
	}

	const client_t* cl = SV_GetPlayerByHandle();
	if (!cl)
	{
#endif
		return;
	}

	Com_Printf("userinfo\n");
	Com_Printf("--------\n");
	Info_Print(cl->userinfo);
}

#ifndef SP_GAME
/*
=================
SV_KillServer
=================
*/
static void SV_KillServer_f(void)
{
	SV_Shutdown("killserver");
}

void SV_WriteDemoMessage(client_t* cl, msg_t* msg, const int headerBytes)
{
	int swlen = 0;

	// write the packet sequence
	int len = cl->netchan.outgoingSequence;
	swlen = LittleLong len;
	FS_Write(&swlen, 4, cl->demo.demofile);

	// skip the packet sequencing information
	len = msg->cursize - headerBytes;
	swlen = LittleLong len;
	FS_Write(&swlen, 4, cl->demo.demofile);
	FS_Write(msg->data + headerBytes, len, cl->demo.demofile);
}

void SV_StopRecordDemo(client_t* cl)
{
	int len = 0;

	if (!cl->demo.demorecording)
	{
		Com_Printf("Client %d is not recording a demo.\n", cl - svs.clients);
		return;
	}

	// finish up
	len = -1;
	FS_Write(&len, 4, cl->demo.demofile);
	FS_Write(&len, 4, cl->demo.demofile);
	FS_FCloseFile(cl->demo.demofile);
	cl->demo.demofile = 0;
	cl->demo.demorecording = qfalse;
	Com_Printf("Stopped demo for client %d.\n", cl - svs.clients);
}

// stops all recording demos
void SV_StopAutoRecordDemos()
{
	if (svs.clients && sv_autoDemo->integer)
	{
		for (client_t* client = svs.clients; client - svs.clients < sv_maxclients->integer; client++)
		{
			if (client->demo.demorecording)
			{
				SV_StopRecordDemo(client);
			}
		}
	}
}

/*
====================
SV_StopRecording_f

stop recording a demo
====================
*/
void SV_StopRecord_f(void)
{
	client_t* cl = nullptr;
	if (Cmd_Argc() == 2)
	{
		const int clIndex = atoi(Cmd_Argv(1));
		if (clIndex < 0 || clIndex >= sv_maxclients->integer)
		{
			Com_Printf("Unknown client number %d.\n", clIndex);
			return;
		}
		cl = &svs.clients[clIndex];
	}
	else
	{
		for (int i = 0; i < sv_maxclients->integer; i++)
		{
			if (svs.clients[i].demo.demorecording)
			{
				cl = &svs.clients[i];
				break;
			}
		}
		if (cl == nullptr)
		{
			Com_Printf("No demo being recorded.\n");
			return;
		}
	}
	SV_StopRecordDemo(cl);
}

/*
==================
SV_DemoFilename
==================
*/
void SV_DemoFilename(char* buf, const int bufSize)
{
	time_t rawtime = 0;
	char timeStr[32] = { 0 }; // should really only reach ~19 chars

	time(&rawtime);
	strftime(timeStr, sizeof timeStr, "%Y-%m-%d_%H-%M-%S", localtime(&rawtime)); // or gmtime

	Com_sprintf(buf, bufSize, "demo%s", timeStr);
}

// defined in sv_client.cpp
extern void SV_CreateClientGameStateMessage(client_t* client, msg_t* msg);

void SV_RecordDemo(client_t* cl, char* demoName)
{
	char name[MAX_OSPATH];
	msg_t msg;
	int len = 0;

	// ----------------------------------------------------------------------
	// Prevent duplicate recording
	// ----------------------------------------------------------------------
	if (cl->demo.demorecording == qtrue)
	{
		Com_Printf("Already recording.\n");
		return;
	}

	// ----------------------------------------------------------------------
	// Only active clients can be recorded
	// ----------------------------------------------------------------------
	if (cl->state != CS_ACTIVE)
	{
		Com_Printf("Client is not active.\n");
		return;
	}

	// ----------------------------------------------------------------------
	// Open demo file
	// ----------------------------------------------------------------------
	Q_strncpyz(cl->demo.demoName, demoName, sizeof(cl->demo.demoName));
	Com_sprintf(name, sizeof(name), "demos/%s.dm_%d", cl->demo.demoName, PROTOCOL_VERSION);
	Com_Printf("recording to %s.\n", name);

	cl->demo.demofile = FS_FOpenFileWrite(name);
	if (cl->demo.demofile == 0)
	{
		Com_Printf("ERROR: couldn't open.\n");
		return;
	}

	cl->demo.demorecording = qtrue;

	// ----------------------------------------------------------------------
	// Wait for first non-delta message before saving
	// ----------------------------------------------------------------------
	cl->demo.demowaiting = qtrue;

	cl->demo.isBot = (cl->netchan.remoteAddress.type == NA_BOT) ? qtrue : qfalse;
	cl->demo.botReliableAcknowledge = cl->reliableSent;

	// ----------------------------------------------------------------------
	// Allocate large message buffer on heap to avoid C6262
	// ----------------------------------------------------------------------
	byte* bufData = static_cast<byte*>(malloc(MAX_MSGLEN));
	if (bufData == nullptr)
	{
		Com_Printf("SV_RecordDemo ERROR: malloc failed for %d bytes\n", MAX_MSGLEN);
		cl->demo.demorecording = qfalse;
		FS_FCloseFile(cl->demo.demofile);
		cl->demo.demofile = 0;
		return;
	}

	// ----------------------------------------------------------------------
	// Write out the gamestate message
	// ----------------------------------------------------------------------
	MSG_Init(&msg, bufData, MAX_MSGLEN);

	// NOTE, MRE: all server->client messages now acknowledge
	const int tmp = cl->reliableSent;
	SV_CreateClientGameStateMessage(cl, &msg);
	cl->reliableSent = tmp;

	// Finished writing the client packet
	MSG_WriteByte(&msg, svc_EOF);

	// ----------------------------------------------------------------------
	// Write header and message to demo file
	// ----------------------------------------------------------------------
	len = LittleLong(cl->netchan.outgoingSequence - 1);
	FS_Write(&len, 4, cl->demo.demofile);

	len = LittleLong(msg.cursize);
	FS_Write(&len, 4, cl->demo.demofile);
	FS_Write(msg.data, msg.cursize, cl->demo.demofile);

	// ----------------------------------------------------------------------
	// Cleanup
	// ----------------------------------------------------------------------
	free(bufData);

	// The rest of the demo file will be copied from net messages
}

void SV_AutoRecordDemo(client_t* cl)
{
	char demoName[MAX_OSPATH];
	char demoFolderName[MAX_OSPATH];
	char demoFileName[MAX_OSPATH];
	char* demoNames[] = { demoFolderName, demoFileName };
	char date[MAX_OSPATH];
	char folderDate[MAX_OSPATH];
	char folderTreeDate[MAX_OSPATH];
	char demoPlayerName[MAX_NAME_LENGTH];
	time_t rawtime = 0;
	time(&rawtime);
	const tm* timeinfo = localtime(&rawtime);
	strftime(date, sizeof date, "%Y-%m-%d_%H-%M-%S", timeinfo);
	timeinfo = localtime(&sv.realMapTimeStarted);
	strftime(folderDate, sizeof folderDate, "%Y-%m-%d_%H-%M-%S", timeinfo);
	strftime(folderTreeDate, sizeof folderTreeDate, "%Y/%m/%d", timeinfo);
	Q_strncpyz(demoPlayerName, cl->name, sizeof demoPlayerName);
	Q_CleanStr(demoPlayerName);
	Com_sprintf(demoFileName, sizeof demoFileName, "%d %s %s %s",
		cl - svs.clients, demoPlayerName, Cvar_VariableString("mapname"), date);
	Com_sprintf(demoFolderName, sizeof demoFolderName, "%s %s", Cvar_VariableString("mapname"), folderDate);
	// sanitize filename
	for (char** start = demoNames; start - demoNames < static_cast<ptrdiff_t>(std::size(demoNames)); start++)
	{
		Q_strstrip(*start, "\n\r;:.?*<>|\\/\"", nullptr);
	}
	Com_sprintf(demoName, sizeof demoName, "autorecord/%s/%s/%s", folderTreeDate, demoFolderName, demoFileName);
	SV_RecordDemo(cl, demoName);
}

static time_t SV_ExtractTimeFromDemoFolder(char* folder)
{
	char* slash = strrchr(folder, '/');
	if (slash)
	{
		folder = slash + 1;
	}
	const size_t timeLen = strlen("0000-00-00_00-00-00");
	if (strlen(folder) < timeLen)
	{
		return 0;
	}
	tm timeinfo{};
	timeinfo.tm_isdst = 0;
	const int numMatched = sscanf(folder + (strlen(folder) - timeLen), "%4d-%2d-%2d_%2d-%2d-%2d",
		&timeinfo.tm_year, &timeinfo.tm_mon, &timeinfo.tm_mday, &timeinfo.tm_hour,
		&timeinfo.tm_min, &timeinfo.tm_sec);
	if (numMatched < 6)
	{
		// parsing failed
		return 0;
	}
	timeinfo.tm_year -= 1900;
	timeinfo.tm_mon--;
	return mktime(&timeinfo);
}

static int QDECL SV_DemoFolderTimeComparator(const void* arg1, const void* arg2)
{
	const auto left = (char*)arg1, right = (char*)arg2;
	const time_t leftTime = SV_ExtractTimeFromDemoFolder(left);
	const time_t rightTime = SV_ExtractTimeFromDemoFolder(right);
	if (leftTime == 0 && rightTime == 0)
	{
		return -strcmp(left, right);
	}
	if (leftTime == 0)
	{
		return 1;
	}
	if (rightTime == 0)
	{
		return -1;
	}
	return rightTime - leftTime;
}

// returns number of folders found.  pass NULL result pointer for just a count.
static int SV_FindLeafFolders(const char* baseFolder, char* result, const int maxResults, const int maxFolderLength)
{
	const auto fileList = static_cast<char*>(Z_Malloc(MAX_OSPATH * maxResults, TAG_FILESYS));
	// too big for stack since this is recursive
	int resultCount = 0;
	const int numFiles = FS_GetFileList(baseFolder, "/", fileList, MAX_OSPATH * maxResults);

	char* fileName = fileList;
	for (int i = 0; i < numFiles; i++)
	{
		if (Q_stricmp(fileName, ".") && Q_stricmp(fileName, ".."))
		{
			char fullFolder[MAX_OSPATH];
			char* nextResult = nullptr;
			Com_sprintf(fullFolder, sizeof fullFolder, "%s/%s", baseFolder, fileName);
			if (result != nullptr)
			{
				nextResult = &result[maxFolderLength * resultCount];
			}
			const int newResults =
				SV_FindLeafFolders(fullFolder, nextResult, maxResults - resultCount, maxFolderLength);
			resultCount += newResults;
			if (result != nullptr && resultCount >= maxResults)
			{
				break;
			}
			if (newResults == 0)
			{
				if (result != nullptr)
				{
					Q_strncpyz(&result[maxFolderLength * resultCount], fullFolder, maxFolderLength);
				}
				resultCount++;
				if (result != nullptr && resultCount >= maxResults)
				{
					break;
				}
			}
		}
		fileName += strlen(fileName) + 1;
	}

	Z_Free(fileList);

	return resultCount;
}

// starts demo recording on all active clients
void SV_BeginAutoRecordDemos()
{
	if (sv_autoDemo->integer == 0)
	{
		return;
	}

	// ----------------------------------------------------------------------
	// Auto-start demo recording for active clients
	// ----------------------------------------------------------------------
	for (client_t* client = svs.clients;
		client - svs.clients < sv_maxclients->integer;
		client++)
	{
		if (client->state == CS_ACTIVE &&
			client->demo.demorecording == qfalse)
		{
			// Bots only recorded if sv_autoDemoBots is enabled
			if (client->netchan.remoteAddress.type != NA_BOT ||
				sv_autoDemoBots->integer != 0)
			{
				SV_AutoRecordDemo(client);
			}
		}
	}

	// ----------------------------------------------------------------------
	// Auto-prune old autorecord folders
	// ----------------------------------------------------------------------
	if (sv_autoDemoMaxMaps->integer > 0 &&
		sv.demosPruned == qfalse)
	{
		// Allocate large directory list on heap (avoid C6262)
		const int maxFolders = 500;
		const int folderSize = MAX_OSPATH;

		char* autorecordDirList =
			static_cast<char*>(malloc(static_cast<size_t>(maxFolders) * folderSize));

		if (autorecordDirList == nullptr)
		{
			Com_Printf("SV_BeginAutoRecordDemos WARNING: malloc failed for autorecordDirList\n");
			return;
		}

		const int autorecordDirListCount =
			SV_FindLeafFolders("demos/autorecord",
				autorecordDirList,
				maxFolders,
				folderSize);

		// Sort folders by timestamp
		qsort(autorecordDirList,
			autorecordDirListCount,
			folderSize,
			SV_DemoFolderTimeComparator);

		// Prune excess folders
		for (int i = sv_autoDemoMaxMaps->integer;
			i < autorecordDirListCount;
			i++)
		{
			char* folder = &autorecordDirList[i * folderSize];
			FS_HomeRmdir(folder, qtrue);

			// ------------------------------------------------------------------
			// Remove empty parent folders
			// ------------------------------------------------------------------
			for (;;)
			{
				char* slash = strrchr(folder, '/');
				if (slash == nullptr)
				{
					break;
				}

				slash[0] = '\0';

				if (strcmp(folder, "demos/autorecord") == 0)
				{
					break;
				}

				// Allocate tmp list on heap (avoid C6262)
				char* tmpFileList =
					static_cast<char*>(malloc(static_cast<size_t>(5) * folderSize));

				if (tmpFileList == nullptr)
				{
					Com_Printf("SV_BeginAutoRecordDemos WARNING: malloc failed for tmpFileList\n");
					break;
				}

				const int numFiles =
					FS_GetFileList(folder, "", tmpFileList, 5 * folderSize);

				const int numFolders =
					FS_GetFileList(folder, "/", tmpFileList, 5 * folderSize);

				// numFolders includes "." and ".."
				if (numFiles == 0 && numFolders == 2)
				{
					FS_HomeRmdir(folder, qfalse);
				}
				else
				{
					free(tmpFileList);
					break;
				}

				free(tmpFileList);
			}
		}

		free(autorecordDirList);
		sv.demosPruned = qtrue;
	}
}

// code is a merge of the cl_main.cpp function of the same name and SV_SendClientGameState in sv_client.cpp
static void SV_Record_f(void)
{
	char demoName[MAX_OSPATH];
	char name[MAX_OSPATH];
	client_t* cl = nullptr;

	if (svs.clients == nullptr)
	{
		Com_Printf("cannot record server demo - null svs.clients\n");
		return;
	}

	if (Cmd_Argc() > 3)
	{
		Com_Printf("record <demoname> <clientNum>\n");
		return;
	}

	if (Cmd_Argc() == 3)
	{
		const int clIndex = atoi(Cmd_Argv(2));
		if (clIndex < 0 || clIndex >= sv_maxclients->integer)
		{
			Com_Printf("Unknown client number %d.\n", clIndex);
			return;
		}
		cl = &svs.clients[clIndex];
	}
	else
	{
		int i = 0;
		for (i = 0, cl = svs.clients; i < sv_maxclients->integer; i++, cl++)
		{
			if (!cl->state)
			{
				continue;
			}

			if (cl->demo.demorecording)
			{
				continue;
			}

			if (cl->state == CS_ACTIVE)
			{
				break;
			}
		}
	}

	if (cl - svs.clients >= sv_maxclients->integer)
	{
		Com_Printf("No active client could be found.\n");
		return;
	}

	if (cl->demo.demorecording)
	{
		Com_Printf("Already recording.\n");
		return;
	}

	if (cl->state != CS_ACTIVE)
	{
		Com_Printf("Client is not active.\n");
		return;
	}

	if (Cmd_Argc() >= 2)
	{
		const char* s = Cmd_Argv(1);
		Q_strncpyz(demoName, s, sizeof demoName);
		Com_sprintf(name, sizeof name, "demos/%s.dm_%d", demoName, PROTOCOL_VERSION);
	}
	else
	{
		// timestamp the file
		SV_DemoFilename(demoName, sizeof demoName);

		Com_sprintf(name, sizeof name, "demos/%s.dm_%d", demoName, PROTOCOL_VERSION);

		if (FS_FileExists(name))
		{
			Com_Printf("Record: Couldn't create a file\n");
			return;
		}
	}

	SV_RecordDemo(cl, demoName);
}
#endif

//===========================================================

/*
==================
SV_CompleteMapName
==================
*/
static void SV_CompleteMapName(char* args, const int arg_num)
{
	if (arg_num == 2)
		Field_CompleteFilename("maps", "bsp", qtrue, qfalse);
}

#ifdef SP_GAME
/*
==================
SV_CompleteMapName
==================
*/
static void SV_CompleteSaveName(char* args, const int arg_num)
{
	if (arg_num == 2)
	{
		if (com_outcast && com_outcast->integer == 0)
		{
			if (!g_newgameplusJKA->integer)
			{
				Field_CompleteFilename("Account/Saved-Missions-JediAcademy/", "sav", qtrue, qtrue);
			}
			else
			{
				Field_CompleteFilename("Account/Saved-Missions-JediAcademyplus/", "sav", qtrue, qtrue);
			}
		}
		else if (com_outcast && com_outcast->integer == 1)
		{
			if (!g_newgameplusJKO->integer)
			{
				Field_CompleteFilename("Account/Saved-Missions-JediOutcast/", "sav", qtrue, qtrue);
			}
			else
			{
				Field_CompleteFilename("Account/Saved-Missions-JediOutcastplus/", "sav", qtrue, qtrue);
			}
		}
		else if (com_outcast && com_outcast->integer == 2)//playing creative
		{
			Field_CompleteFilename("Account/Saved-Missions-JediCreative/", "sav", qtrue, qtrue);
		}
		else if (com_outcast && com_outcast->integer == 3) //playing yav
		{
			Field_CompleteFilename("Account/Saved-Missions-Yavin4/", "sav", qtrue, qtrue);
		}
		else if (com_outcast && com_outcast->integer == 4) //playing darkforces
		{
			Field_CompleteFilename("Account/Saved-Missions-DarkForces/", "sav", qtrue, qtrue);
		}
		else if (com_outcast && com_outcast->integer == 5)//playing kotor
		{
			Field_CompleteFilename("Account/Saved-Missions-Kotor/", "sav", qtrue, qtrue);
		}
		else if (com_outcast && com_outcast->integer == 6) // playing survival
		{
			Field_CompleteFilename("Account/Saved-Missions-Survival/", "sav", qtrue, qtrue);
		}
		else if (com_outcast && com_outcast->integer == 7) // playing nina
		{
			Field_CompleteFilename("Account/Saved-Missions-Nina/", "sav", qtrue, qtrue);
		}
		else if (com_outcast && com_outcast->integer == 8) // playing veng
		{
			Field_CompleteFilename("Account/Saved-Missions-Veng/", "sav", qtrue, qtrue);
		}
		else
		{
			if (!g_newgameplusJKA->integer)
			{
				Field_CompleteFilename("Account/Saved-Missions-JediAcademy/", "sav", qtrue, qtrue);
			}
			else
			{
				Field_CompleteFilename("Account/Saved-Missions-JediAcademyplus/", "sav", qtrue, qtrue);
			}
		}
	}
}

/*
==================
SV_AddOperatorCommands
==================
*/
void SV_AddOperatorCommands()
{
	static qboolean initialized;

	if (initialized)
	{
		return;
	}
	initialized = qtrue;

	Cmd_AddCommand("status", SV_Status_f);
	Cmd_AddCommand("serverinfo", SV_Serverinfo_f);
	Cmd_AddCommand("systeminfo", SV_Systeminfo_f);
	Cmd_AddCommand("dumpuser", SV_DumpUser_f);
	Cmd_AddCommand("sectorlist", SV_SectorList_f);
	Cmd_AddCommand("map", SV_Map_f);
	Cmd_SetCommandCompletionFunc("map", SV_CompleteMapName);
	Cmd_AddCommand("devmap", SV_Map_f);
	Cmd_SetCommandCompletionFunc("devmap", SV_CompleteMapName);
	Cmd_AddCommand("devmapbsp", SV_Map_f);
	Cmd_SetCommandCompletionFunc("devmapbsp", SV_CompleteMapName);
	Cmd_AddCommand("devmapmdl", SV_Map_f);
	Cmd_SetCommandCompletionFunc("devmapmdl", SV_CompleteMapName);
	Cmd_AddCommand("devmapsnd", SV_Map_f);
	Cmd_SetCommandCompletionFunc("devmapsnd", SV_CompleteMapName);
	Cmd_AddCommand("devmapall", SV_Map_f);
	Cmd_SetCommandCompletionFunc("devmapall", SV_CompleteMapName);
	Cmd_AddCommand("maptransition", SV_MapTransition_f);
	Cmd_AddCommand("load", SV_LoadGame_f);
	Cmd_SetCommandCompletionFunc("load", SV_CompleteSaveName);
	Cmd_AddCommand("loadtransition", SV_LoadTransition_f);
	Cmd_AddCommand("save", SV_SaveGame_f);
	Cmd_AddCommand("wipe", SV_WipeGame_f);
}

/*
==================
SV_RemoveOperatorCommands
==================
*/
void SV_RemoveOperatorCommands()
{
#if 0
	// removing these won't let the server start again
	Cmd_RemoveCommand("status");
	Cmd_RemoveCommand("serverinfo");
	Cmd_RemoveCommand("systeminfo");
	Cmd_RemoveCommand("dumpuser");
	Cmd_RemoveCommand("serverrecord");
	Cmd_RemoveCommand("serverstop");
	Cmd_RemoveCommand("sectorlist");
#endif
}
#else
/*
==================
SV_AddOperatorCommands
==================
*/
void SV_AddOperatorCommands(void)
{
	static qboolean initialized;

	if (initialized)
	{
		return;
	}
	initialized = qtrue;

	Cmd_AddCommand("heartbeat", SV_Heartbeat_f, "Sends a heartbeat to the masterserver");
	Cmd_AddCommand("kick", SV_Kick_f, "Kick a user from the server");
	Cmd_AddCommand("kickbots", SV_KickBots_f, "Kick all bots from the server");
	Cmd_AddCommand("kickall", SV_KickAll_f, "Kick all users from the server");
	Cmd_AddCommand("kicknum", SV_KickNum_f, "Kick a user from the server by userid");
	Cmd_AddCommand("clientkick", SV_KickNum_f, "Kick a user from the server by userid");
	Cmd_AddCommand("status", SV_Status_f, "Prints status of server and connected clients");
	Cmd_AddCommand("serverinfo", SV_Serverinfo_f, "Prints the serverinfo that is visible in the server browsers");
	Cmd_AddCommand("systeminfo", SV_Systeminfo_f, "Prints the systeminfo variables that are replicated to clients");
	Cmd_AddCommand("dumpuser", SV_DumpUser_f, "Prints the userinfo for a given userid");
	Cmd_AddCommand("map_restart", SV_MapRestart_f, "Restart the current map");
	Cmd_AddCommand("sectorlist", SV_SectorList_f);
	Cmd_AddCommand("map", SV_Map_f, "Load a new map with cheats disabled");
	Cmd_SetCommandCompletionFunc("map", SV_CompleteMapName);
	Cmd_AddCommand("devmap", SV_Map_f, "Load a new map with cheats enabled");
	Cmd_SetCommandCompletionFunc("devmap", SV_CompleteMapName);
	Cmd_AddCommand("devmapmdl", SV_Map_f, "Load a new map with cheats enabled");
	Cmd_SetCommandCompletionFunc("devmapmdl", SV_CompleteMapName);
	Cmd_AddCommand("devmapall", SV_Map_f, "Load a new map with cheats enabled");
	Cmd_SetCommandCompletionFunc("devmapall", SV_CompleteMapName);
	Cmd_AddCommand("killserver", SV_KillServer_f, "Shuts the server down and disconnects all clients");
	Cmd_AddCommand("svsay", SV_ConSay_f, "Broadcast server messages to clients");
	Cmd_AddCommand("svtell", SV_ConTell_f, "Private message from the server to a user");
	Cmd_AddCommand("forcetoggle", SV_ForceToggle_f, "Toggle g_forcePowerDisable bits");
	Cmd_AddCommand("weapontoggle", SV_WeaponToggle_f, "Toggle g_weaponDisable bits");
	Cmd_AddCommand("svrecord", SV_Record_f, "Record a server-side demo");
	Cmd_AddCommand("svstoprecord", SV_StopRecord_f, "Stop recording a server-side demo");
	Cmd_AddCommand("sv_rehashbans", SV_RehashBans_f, "Reloads banlist from file");
	Cmd_AddCommand("sv_listbans", SV_ListBans_f, "Lists bans");
	Cmd_AddCommand("sv_banaddr", SV_BanAddr_f, "Bans a user");
	Cmd_AddCommand("sv_exceptaddr", SV_ExceptAddr_f, "Adds a ban exception for a user");
	Cmd_AddCommand("sv_bandel", SV_BanDel_f, "Removes a ban");
	Cmd_AddCommand("sv_exceptdel", SV_ExceptDel_f, "Removes a ban exception");
	Cmd_AddCommand("sv_flushbans", SV_FlushBans_f, "Removes all bans and exceptions");
}

/*
==================
SV_RemoveOperatorCommands
==================
*/
void SV_RemoveOperatorCommands(void)
{
#if 0
	// removing these won't let the server start again
	Cmd_RemoveCommand("heartbeat");
	Cmd_RemoveCommand("kick");
	Cmd_RemoveCommand("banUser");
	Cmd_RemoveCommand("banClient");
	Cmd_RemoveCommand("status");
	Cmd_RemoveCommand("serverinfo");
	Cmd_RemoveCommand("systeminfo");
	Cmd_RemoveCommand("dumpuser");
	Cmd_RemoveCommand("map_restart");
	Cmd_RemoveCommand("sectorlist");
	Cmd_RemoveCommand("svsay");
#endif
}
#endif
