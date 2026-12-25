/*
===========================================================================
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

//NPC_stats.cpp
#include "game/b_local.h"
#include "game/b_public.h"
#include "game/anims.h"
#ifdef SP_GAME
#include "game/wp_saber.h"
#include "game/g_vehicles.h"
#include "cgame/cg_local.h"
#if !defined(RUFL_HSTRING_INC)
#include "Rufl/hstring.h"
#endif
#include "Ratl/string_vs.h"
#include "Rufl/hstring.h"
#include "Ratl/vector_vs.h"

extern void WP_RemoveSaber(gentity_t* ent, int saberNum);
extern void WP_RemoveSecondSaber(gentity_t* ent, int saberNum);
extern qboolean NPCsPrecached;
extern vec3_t playerMins;
extern vec3_t playerMaxs;
extern stringID_table_t WPTable[];
extern qboolean is_outcast_map();

extern cvar_t* g_allowAlignmentChange;

extern qboolean G_StandardHumanoid(const char* GLAName);

constexpr auto MAX_MODELS_PER_LEVEL = 60;

hstring modelsAlreadyDone[MAX_MODELS_PER_LEVEL];

stringID_table_t animEventTypeTable[] =
{
	ENUM2STRING(AEV_SOUND), //# animID AEV_SOUND framenum sound_path randomlow randomhi chancetoplay
	ENUM2STRING(AEV_FOOTSTEP), //# animID AEV_FOOTSTEP framenum footstepType
	ENUM2STRING(AEV_EFFECT), //# animID AEV_EFFECT framenum effectpath boltName
	ENUM2STRING(AEV_FIRE), //# animID AEV_FIRE framenum altfire chancetofire
	ENUM2STRING(AEV_MOVE), //# animID AEV_MOVE framenum forwardpush rightpush uppush
	ENUM2STRING(AEV_SOUNDCHAN), //# animID AEV_SOUNDCHAN framenum CHANNEL sound_path randomlow randomhi chancetoplay
	ENUM2STRING(AEV_SABER_SWING), //# animID AEV_SABER_SWING framenum CHANNEL randomlow randomhi chancetoplay
	ENUM2STRING(AEV_SABER_SPIN), //# animID AEV_SABER_SPIN framenum CHANNEL chancetoplay
	//must be terminated
	{ nullptr, -1 }
};

stringID_table_t footstepTypeTable[] =
{
	ENUM2STRING(FOOTSTEP_R),
	ENUM2STRING(FOOTSTEP_L),
	ENUM2STRING(FOOTSTEP_HEAVY_R),
	ENUM2STRING(FOOTSTEP_HEAVY_L),
	ENUM2STRING(FOOTSTEP_SBD_R),
	ENUM2STRING(FOOTSTEP_SBD_L),
	ENUM2STRING(FOOTSTEP_HEAVY_SBD_R),
	ENUM2STRING(FOOTSTEP_HEAVY_SBD_L),
	//must be terminated
	{ nullptr, -1 }
};

stringID_table_t FPTable[] =
{
	ENUM2STRING(FP_HEAL),
	ENUM2STRING(FP_LEVITATION),
	ENUM2STRING(FP_SPEED),
	ENUM2STRING(FP_PUSH),
	ENUM2STRING(FP_PULL),
	ENUM2STRING(FP_TELEPATHY),
	ENUM2STRING(FP_GRIP),
	ENUM2STRING(FP_LIGHTNING),
	ENUM2STRING(FP_SABERTHROW),
	ENUM2STRING(FP_SABER_DEFENSE),
	ENUM2STRING(FP_SABER_OFFENSE),
	//new Jedi Academy powers
	ENUM2STRING(FP_RAGE),
	ENUM2STRING(FP_PROTECT),
	ENUM2STRING(FP_ABSORB),
	ENUM2STRING(FP_DRAIN),
	ENUM2STRING(FP_SEE),
	ENUM2STRING(FP_STASIS),
	ENUM2STRING(FP_DESTRUCTION),
	ENUM2STRING(FP_GRASP),
	ENUM2STRING(FP_REPULSE),
	ENUM2STRING(FP_LIGHTNING_STRIKE),
	ENUM2STRING(FP_FEAR),
	ENUM2STRING(FP_DEADLYSIGHT),
	ENUM2STRING(FP_BLAST),
	ENUM2STRING(FP_INSANITY),
	ENUM2STRING(FP_BLINDING),
	ENUM2STRING(FP_DARK_STASIS),
	ENUM2STRING(FP_PROJECTION),
	{ "", -1 }
};

stringID_table_t TeamTable[] =
{
	{ "free", TEAM_FREE },
	// caution, some code checks a team_t via "if (!team_t_varname)" so I guess this should stay as entry 0, great or what? -slc
	ENUM2STRING(TEAM_FREE),
	// caution, some code checks a team_t via "if (!team_t_varname)" so I guess this should stay as entry 0, great or what? -slc
	{ "player", TEAM_PLAYER },
	ENUM2STRING(TEAM_PLAYER),
	{ "enemy", TEAM_ENEMY },
	ENUM2STRING(TEAM_ENEMY),
	{ "neutral", TEAM_NEUTRAL }, // most droids are team_neutral, there are some exceptions like Probe,Seeker,Interrogator
	ENUM2STRING(TEAM_NEUTRAL), // most droids are team_neutral, there are some exceptions like Probe,Seeker,Interrogator
	{ "solo", TEAM_SOLO },
	ENUM2STRING(TEAM_SOLO),
	{ "", -1 }
};
#else
#include "ghoul2/G2.h"
#include "game/g_local.h"
#include "game/bg_weapons.h"

extern qboolean NPCsPrecached;
qboolean NPC_AddMissingParms(const char* npc_name); // (2026-11-18)
static const char* NPC_ParmsFor(const char* npc_name);

extern qboolean WP_SaberParseParms(const char* SaberName, saberInfo_t* saber);
extern void WP_RemoveSaber(saberInfo_t* sabers, int saberNum);
void NPC_PrecacheByClassName(const char* type);

stringID_table_t TeamTable[] =
{
	ENUM2STRING(NPCTEAM_FREE),
	// caution, some code checks a team_t via "if (!team_t_varname)" so I guess this should stay as entry 0, great or what? -slc
	ENUM2STRING(NPCTEAM_ENEMY),
	ENUM2STRING(NPCTEAM_PLAYER),
	ENUM2STRING(NPCTEAM_NEUTRAL),
	// most droids are team_neutral, there are some exceptions like Probe,Seeker,Interrogator
	ENUM2STRING(NPCTEAM_SOLO),
	{ "", -1 }
};

// A team name to its NPCTEAM_ value, -1 if it is none (2026-11-19). The SP / JKO scripts and map keys name teams three
// ways: "NPCTEAM_ENEMY", "TEAM_ENEMY" (the scripts' SET_PLAYER_TEAM / SET_ENEMY_TEAM) and "enemy" (misc_sentry_turret's
// team key). TeamTable has only the first, so the others gave -1: a scripted NPC was on no team (kejim_post, bespin,
// cairn, doom scripts).
int G_NPCTeamForName(const char* name)
{
	char buf[64] = { 0 };
	int team = 0;

	if (!name || !name[0])
	{
		return -1;
	}
	team = GetIDForString(TeamTable, name);
	if (team >= 0)
	{
		return team;
	}
	if (!Q_stricmpn(name, "TEAM_", 5))
	{
		Com_sprintf(buf, sizeof buf, "NPC%s", name);
	}
	else
	{
		Com_sprintf(buf, sizeof buf, "NPCTEAM_%s", name);
	}
	return GetIDForString(TeamTable, buf);
}
#endif

// this list was made using the model directories, this MUST be in the same order as the CLASS_ enum in teams.h
stringID_table_t ClassTable[] =
{
	ENUM2STRING(CLASS_NONE), // hopefully this will never be used by an npc), just covering all bases
	ENUM2STRING(CLASS_ATST), // technically droid...
	ENUM2STRING(CLASS_BARTENDER),
	ENUM2STRING(CLASS_BESPIN_COP),
	ENUM2STRING(CLASS_CLAW),
	ENUM2STRING(CLASS_COMMANDO),
	ENUM2STRING(CLASS_DESANN),
	ENUM2STRING(CLASS_FISH),
	ENUM2STRING(CLASS_FLIER2),
	ENUM2STRING(CLASS_GALAK),
	ENUM2STRING(CLASS_GLIDER),
	ENUM2STRING(CLASS_GONK), // droid
	ENUM2STRING(CLASS_GRAN),
	ENUM2STRING(CLASS_HOWLER),
	ENUM2STRING(CLASS_RANCOR),
	ENUM2STRING(CLASS_SAND_CREATURE),
	ENUM2STRING(CLASS_WAMPA),
	ENUM2STRING(CLASS_IMPERIAL),
	ENUM2STRING(CLASS_IMPWORKER),
	ENUM2STRING(CLASS_INTERROGATOR), // droid
	ENUM2STRING(CLASS_JAN),
	ENUM2STRING(CLASS_JEDI),
	ENUM2STRING(CLASS_KYLE),
	ENUM2STRING(CLASS_LANDO),
	ENUM2STRING(CLASS_LIZARD),
	ENUM2STRING(CLASS_LUKE),
	ENUM2STRING(CLASS_MARK1), // droid
	ENUM2STRING(CLASS_MARK2), // droid
	ENUM2STRING(CLASS_GALAKMECH), // droid
	ENUM2STRING(CLASS_MINEMONSTER),
	ENUM2STRING(CLASS_MONMOTHA),
	ENUM2STRING(CLASS_MORGANKATARN),
	ENUM2STRING(CLASS_MOUSE), // droid
	ENUM2STRING(CLASS_MURJJ),
	ENUM2STRING(CLASS_PRISONER),
	ENUM2STRING(CLASS_PROBE), // droid
	ENUM2STRING(CLASS_PROTOCOL), // droid
	ENUM2STRING(CLASS_R2D2), // droid
	ENUM2STRING(CLASS_R5D2), // droid
	ENUM2STRING(CLASS_REBEL),
	ENUM2STRING(CLASS_REBORN),
	ENUM2STRING(CLASS_REELO),
	ENUM2STRING(CLASS_REMOTE),
	ENUM2STRING(CLASS_RODIAN),
	ENUM2STRING(CLASS_SEEKER), // droid
	ENUM2STRING(CLASS_SENTRY),
	ENUM2STRING(CLASS_SHADOWTROOPER),
	ENUM2STRING(CLASS_SABOTEUR),
	ENUM2STRING(CLASS_STORMTROOPER),
	ENUM2STRING(CLASS_SWAMP),
	ENUM2STRING(CLASS_SWAMPTROOPER),
	ENUM2STRING(CLASS_NOGHRI),
	ENUM2STRING(CLASS_TAVION),
	ENUM2STRING(CLASS_ALORA),
	ENUM2STRING(CLASS_TRANDOSHAN),
	ENUM2STRING(CLASS_UGNAUGHT),
	ENUM2STRING(CLASS_JAWA),
	ENUM2STRING(CLASS_WEEQUAY),
	ENUM2STRING(CLASS_TUSKEN),
	ENUM2STRING(CLASS_BOBAFETT),
	ENUM2STRING(CLASS_ROCKETTROOPER),
	ENUM2STRING(CLASS_SABER_DROID),
	ENUM2STRING(CLASS_PLAYER),
	ENUM2STRING(CLASS_ASSASSIN_DROID),
	ENUM2STRING(CLASS_HAZARD_TROOPER),
	ENUM2STRING(CLASS_VEHICLE),
	ENUM2STRING(CLASS_SBD),
	ENUM2STRING(CLASS_BATTLEDROID),
	ENUM2STRING(CLASS_DROIDEKA),
	ENUM2STRING(CLASS_MANDO),
	ENUM2STRING(CLASS_WOOKIE),
	ENUM2STRING(CLASS_CLONETROOPER),
	ENUM2STRING(CLASS_STORMCOMMANDO),
	ENUM2STRING(CLASS_VADER),
	ENUM2STRING(CLASS_SITHLORD),
#ifdef SP_GAME
	ENUM2STRING(CLASS_YODA),
	ENUM2STRING(CLASS_OBJECT),
	{ "CLASS_GALAK_MECH", CLASS_GALAKMECH },
	{ "", -1 }
};

/*
NPC_ReactionTime
*/
//FIXME use grandom in here
int NPC_ReactionTime()
{
	return 200 * (6 - NPCInfo->stats.reactions);
}

//
// parse support routines
//

qboolean G_ParseLiteral(const char** data, const char* string)
{
	const char* token = COM_ParseExt(data, qtrue);
	if (token[0] == 0)
	{
		gi.Printf("unexpected EOF\n");
		return qtrue;
	}

	if (Q_stricmp(token, string))
	{
		gi.Printf("required string '%s' missing\n", string);
		return qtrue;
	}

	return qfalse;
}

//
// NPC parameters file : ext_data/NPCs/*.npc*
//
//constexpr auto MAX_NPC_DATA_SIZE = 0x100000; // 1 MB was running until 27/08/2026
constexpr auto MAX_NPC_DATA_SIZE = 0x200000; // 2 MB // this will run 400 NPCs,
#else
	ENUM2STRING(CLASS_OBJECT),
	// SP classes (DH 2026-10-24)
	ENUM2STRING(CLASS_YODA),
	ENUM2STRING(CLASS_JANGO),
	ENUM2STRING(CLASS_JANGODUAL),
	ENUM2STRING(CLASS_GALEN),
	ENUM2STRING(CLASS_GUARD),
	ENUM2STRING(CLASS_AHSOKA),
	ENUM2STRING(CLASS_BOC),
	ENUM2STRING(CLASS_PROJECTION),
	ENUM2STRING(CLASS_JEDIMASTER),
	ENUM2STRING(CLASS_GROGU),
	ENUM2STRING(CLASS_CALONORD),
	{ "CLASS_MANDALORIAN", CLASS_MANDO },
	{ "CLASS_GALAK_MECH", CLASS_GALAKMECH },
	{ "CLASS_MONMOTHMA", CLASS_REBEL }, // SP's Mon Mothma class (her SP .npc files): MP's rebel (2026-12-12)
	{ "", -1 }
};

stringID_table_t BSTable[] =
{
	ENUM2STRING(BS_DEFAULT), //# default behavior for that NPC
	ENUM2STRING(BS_ADVANCE_FIGHT), //# Advance to captureGoal and shoot enemies if you can
	ENUM2STRING(BS_SLEEP), //# Play awake script when startled by sound
	ENUM2STRING(BS_FOLLOW_LEADER), //# Follow your leader and shoot any enemies you come across
	ENUM2STRING(BS_JUMP), //# Face navgoal and jump to it.
	ENUM2STRING(BS_SEARCH),
	//# Using current waypoint as a base), search the immediate branches of waypoints for enemies
	ENUM2STRING(BS_WANDER), //# Wander down random waypoint paths
	ENUM2STRING(BS_NOCLIP), //# Moves through walls), etc.
	ENUM2STRING(BS_REMOVE), //# Waits for player to leave PVS then removes itself
	ENUM2STRING(BS_CINEMATIC), //# Does nothing but face it's angles and move to a goal if it has one
	ENUM2STRING(BS_FLEE), //# Run toward the nav goal, avoiding danger
	//the rest are internal only
	// ... but we should list them anyway, otherwise workshop behavior will screw up
	ENUM2STRING(BS_WAIT),
	ENUM2STRING(BS_STAND_GUARD),
	ENUM2STRING(BS_PATROL),
	ENUM2STRING(BS_INVESTIGATE),
	ENUM2STRING(BS_HUNT_AND_KILL),
	ENUM2STRING(BS_FOLLOW_OVERRIDE), //# Follow your leader and shoot any enemies you come across
	{ "", -1 },
};

#define stringIDExpand(str, strEnum)	{str, strEnum}, ENUM2STRING(strEnum)

stringID_table_t BSETTable[] =
{
	ENUM2STRING(BSET_SPAWN), //# script to use when first spawned
	ENUM2STRING(BSET_USE), //# script to use when used
	ENUM2STRING(BSET_AWAKE), //# script to use when awoken/startled
	ENUM2STRING(BSET_ANGER), //# script to use when aquire an enemy
	ENUM2STRING(BSET_ATTACK), //# script to run when you attack
	ENUM2STRING(BSET_VICTORY), //# script to run when you kill someone
	ENUM2STRING(BSET_LOSTENEMY), //# script to run when you can't find your enemy
	ENUM2STRING(BSET_PAIN), //# script to use when take pain
	ENUM2STRING(BSET_FLEE), //# script to use when take pain below 50% of health
	ENUM2STRING(BSET_DEATH), //# script to use when killed
	ENUM2STRING(BSET_DELAYED), //# script to run when self->delayScriptTime is reached
	ENUM2STRING(BSET_BLOCKED), //# script to run when blocked by a friendly NPC or player
	ENUM2STRING(BSET_BUMPED), //# script to run when bumped into a friendly NPC or player (can set bumpRadius)
	ENUM2STRING(BSET_STUCK), //# script to run when blocked by a wall
	ENUM2STRING(BSET_FFIRE), //# script to run when player shoots their own teammates
	ENUM2STRING(BSET_FFDEATH), //# script to run when player kills a teammate
	stringIDExpand("", BSET_INVALID),
	{ "", -1 },
};

extern stringID_table_t WPTable[];
extern stringID_table_t FPTable[];

char* TeamNames[TEAM_NUM_TEAMS] =
{
	"",
	"player",
	"enemy",
	"neutral"
};

// this list was made using the model directories, this MUST be in the same order as the CLASS_ enum in teams.h
char* ClassNames[CLASS_NUM_CLASSES] =
{
	"", // class none
	"atst",
	"bartender",
	"bespin_cop",
	"claw",
	"commando",
	"desann",
	"fish",
	"flier2",
	"galak",
	"glider",
	"gonk",
	"gran",
	"howler",
	"imperial",
	"impworker",
	"interrogator",
	"jan",
	"jedi",
	"kyle",
	"lando",
	"lizard",
	"luke",
	"mark1",
	"mark2",
	"galak_mech",
	"minemonster",
	"monmotha",
	"morgankatarn",
	"mouse",
	"murjj",
	"prisoner",
	"probe",
	"protocol",
	"r2d2",
	"r5d2",
	"rebel",
	"reborn",
	"reelo",
	"remote",
	"rodian",
	"seeker",
	"sentry",
	"shadowtrooper",
	"stormtrooper",
	"swamp",
	"swamptrooper",
	"tavion",
	"alora",
	"trandoshan",
	"ugnaught",
	"weequay",
	"bobafett",
	"rockettrooper",
	"saberdroid",
	"assassindroid",
	"hazardtrooper",
	"vehicle",
	"rancor",
	"sandcreature",
	"wampa",
};

/*
NPC_ReactionTime
*/
//FIXME use grandom in here
int NPC_ReactionTime(void)
{
	return 200 * (6 - NPCS.NPCInfo->stats.reactions);
}

extern qboolean BG_ParseLiteral(const char** data, const char* string);

//#define MAX_NPC_DATA_SIZE 0x100000// 1 MB was running until 27/08/2026
#define MAX_NPC_DATA_SIZE 0x200000// 2 MB // this will run 400 NPCs,
#endif
//constexpr auto MAX_NPC_DATA_SIZE = 0x400000; // 4 MB  // this will run 800 NPCs, 4 MB is more than enough for any NPC data file
//constexpr auto MAX_NPC_DATA_SIZE = 0x800000; // 8 MB Absolut max can cause a crash if exceeded, but 4 MB is more than enough for any NPC data file

char NPCParms[MAX_NPC_DATA_SIZE];

/*
static rank_t TranslateRankName( const char *name )

  Should be used to determine pip bolt-ons
*/
static rank_t TranslateRankName(const char* name)
{
	if (!Q_stricmp(name, "civilian"))
	{
		return RANK_CIVILIAN;
	}

	if (!Q_stricmp(name, "crewman"))
	{
		return RANK_CREWMAN;
	}

	if (!Q_stricmp(name, "ensign"))
	{
		return RANK_ENSIGN;
	}

	if (!Q_stricmp(name, "ltjg"))
	{
		return RANK_LT_JG;
	}

	if (!Q_stricmp(name, "lt"))
	{
		return RANK_LT;
	}

	if (!Q_stricmp(name, "ltcomm"))
	{
		return RANK_LT_COMM;
	}

	if (!Q_stricmp(name, "commander"))
	{
		return RANK_COMMANDER;
	}

	if (!Q_stricmp(name, "captain"))
	{
		return RANK_CAPTAIN;
	}

	return RANK_CIVILIAN;
}

#ifdef SP_GAME
saber_colors_t TranslateSaberColor(const char* name)
{
	if (!Q_stricmp(name, "red"))
	{
		return SABER_RED;
	}
	if (!Q_stricmp(name, "orange"))
	{
		return SABER_ORANGE;
	}
	if (!Q_stricmp(name, "yellow"))
	{
		return SABER_YELLOW;
	}
	if (!Q_stricmp(name, "green"))
	{
		return SABER_GREEN;
	}
	if (!Q_stricmp(name, "blue"))
	{
		return SABER_BLUE;
	}
	if (!Q_stricmp(name, "purple"))
	{
		return SABER_PURPLE;
	}
	if (!Q_stricmp(name, "rgb"))
	{
		return SABER_RGB;
	}
	if (!Q_stricmp(name, "pimp"))
	{
		return SABER_PIMP;
	}
	if (!Q_stricmp(name, "white"))
	{
		return SABER_WHITE;
	}
	if (!Q_stricmp(name, "black"))
	{
		return SABER_BLACK;
	}
	if (!Q_stricmp(name, "scripted"))
	{
		return SABER_SCRIPTED;
	}
	if (!Q_stricmp(name, "lime"))
	{
		return SABER_LIME;
	}
	// Custom saber glow, blade & dlight color code
	if (!Q_stricmp(name, "custom"))
	{
		return SABER_CUSTOM;
	}
	if (!Q_stricmp(name, "random"))
	{
		return static_cast<saber_colors_t>(Q_irand(SABER_ORANGE, SABER_PURPLE));
	}
	float colors[3] = {};
	Q_parseSaberColor(name, colors);
	int colour_array[3]{};
	for (int i = 0; i < 3; i++)
	{
		colour_array[i] = static_cast<int>(colors[i] * 255);
	}
	return static_cast<saber_colors_t>(colour_array[0] + (colour_array[1] << 8) + (colour_array[2] << 16) + (1 << 24));
}
#endif

static int MoveTypeNameToEnum(const char* name)
{
	if (!Q_stricmp("runjump", name))
	{
		return MT_RUNJUMP;
	}
	if (!Q_stricmp("walk", name))
	{
#ifdef SP_GAME
		return MT_WALK;
	}
	if (!Q_stricmp("flyswim", name))
	{
		return MT_FLYSWIM;
#else
		return EF_WALK;
	}
	if (!Q_stricmp("flyswim", name))
	{
		return EF2_FLYING;
#endif
	}
	if (!Q_stricmp("static", name))
	{
		return MT_STATIC;
	}

	return MT_STATIC;
}

#ifdef SP_GAME
extern void CG_RegisterClientRenderInfo(clientInfo_t* ci, const renderInfo_t* ri);
extern void CG_RegisterClientModels(int entityNum);
extern void CG_RegisterNPCCustomSounds(clientInfo_t* ci);

static int CG_CheckAnimFrameForEventType(const animevent_t* animEvents, const int key_frame, const animEventType_t event_type,
	const unsigned short modelIndex)
{
	for (int i = 0; i < MAX_ANIM_EVENTS; i++)
	{
		// (2026-12-22, from MD9) the events fill the block from the start without gaps: the first empty one is the end,
		// no need to walk the rest of the (now 2048) slots for every event read
		if (animEvents[i].eventType == AEV_NONE)
		{
			break;
		}
		if (animEvents[i].keyFrame == key_frame)
		{
			//there is an animevent on this frame already
			if (animEvents[i].eventType == event_type)
			{
				//and it is of the same type
				if (animEvents[i].modelOnly == modelIndex)
				{
					//and it is for the same model
					return i;
				}
			}
		}
	}
	//nope
	return -1;
}

/*
======================
ParseAnimationEvtBlock
======================
*/
static void ParseAnimationEvtBlock(const int gla_index, const unsigned short modelIndex, const char* aeb_filename,
	animevent_t* anim_events, const animation_t* animations,
	int& last_anim_event,
	const char** text_p, const bool b_is_frame_skipped)
{
	const char* token = nullptr;
	int num = 0, n = 0, lowest_val = 0, highest_val = 0;

	// get past starting bracket
	while (qtrue)
	{
		token = COM_Parse(text_p);
		if (!token || !token[0])
		{
			// malformed block, nothing more to do
			return;
		}

		if (Q_stricmp(token, "{") == 0)
		{
			break;
		}
	}

	// read information for each frame
	while (qtrue)
	{
		char string_data[MAX_QPATH] = {};

		// Get base frame of sequence
		token = COM_Parse(text_p);
		if (!token || !token[0])
		{
			break;
		}

		if (Q_stricmp(token, "}") == 0) // At end of block
		{
			break;
		}

		// Compare to same table as animations used
		const int anim_num = GetIDForString(animTable, token);
		if (anim_num == -1)
		{
			// Unrecognized ANIM ENUM name
			Com_Printf(S_COLOR_YELLOW"WARNING: Unknown ANIM %s in file %s\n", token, aeb_filename);
			// skip this entry
			SkipRestOfLine(text_p);
			continue;
		}

		if (animations[anim_num].numFrames == 0)
		{
#ifndef FINAL_BUILD
			Com_Printf(S_COLOR_YELLOW"WARNING: %s: anim %s not used by this model\n", aeb_filename, token);
#endif
			SkipRestOfLine(text_p);
			continue;
		}

		token = COM_Parse(text_p);
		const animEventType_t event_type = static_cast<animEventType_t>(GetIDForString(animEventTypeTable, token));
		if (event_type == AEV_NONE || event_type == static_cast<animEventType_t>(-1))
		{
			// Unrecognized ANIM EVENT TYPE
			Com_Printf(S_COLOR_RED"ERROR: Unknown EVENT %s in animEvent file %s\n", token, aeb_filename);
			SkipRestOfLine(text_p);
			continue;
		}

		// Get offset to frame within sequence
		token = COM_Parse(text_p);
		if (!token)
		{
			break;
		}

		int key_frame = atoi(token);

		if ((b_is_frame_skipped == qtrue) &&
			animations[anim_num].numFrames > 2)
		{
			// important, else frame 1 gets divided down and becomes frame 0
			key_frame /= 2;
		}

		if (key_frame >= animations[anim_num].numFrames)
		{
			key_frame = animations[anim_num].numFrames - 1; // clamp it
		}

		// set our start frame
		key_frame += animations[anim_num].firstFrame;

		// see if this frame already has an event of this type on it, if so, overwrite it
		int curAnimEvent = CG_CheckAnimFrameForEventType(anim_events, key_frame, event_type, modelIndex);
		if (curAnimEvent == -1)
		{
			// this anim frame doesn't already have an event of this type on it
			if (last_anim_event >= MAX_ANIM_EVENTS)
			{
				Com_Printf(S_COLOR_RED"ERROR: %s: more than %d events in one block, event ignored\n", aeb_filename, MAX_ANIM_EVENTS);
				SkipRestOfLine(text_p);
				continue;
			}
			curAnimEvent = last_anim_event;
		}

		// now that we know which event index we're going to plug the data into, start doing it
		anim_events[curAnimEvent].eventType = event_type;
		anim_events[curAnimEvent].keyFrame = key_frame;
		anim_events[curAnimEvent].glaIndex = gla_index;
		anim_events[curAnimEvent].modelOnly = modelIndex;
		int temp_val = 0;

		// now read out the proper data based on the type
		switch (anim_events[curAnimEvent].eventType)
		{
		case AEV_SOUNDCHAN: //# animID AEV_SOUNDCHAN framenum CHANNEL soundpath randomlow randomhi chancetoplay
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			if (Q_stricmp(token, "CHAN_VOICE_ATTEN") == 0)
			{
				anim_events[curAnimEvent].eventData[AED_SOUNDCHANNEL] = CHAN_VOICE_ATTEN;
			}
			else if (Q_stricmp(token, "CHAN_VOICE_GLOBAL") == 0)
			{
				anim_events[curAnimEvent].eventData[AED_SOUNDCHANNEL] = CHAN_VOICE_GLOBAL;
			}
			else if (Q_stricmp(token, "CHAN_ANNOUNCER") == 0)
			{
				anim_events[curAnimEvent].eventData[AED_SOUNDCHANNEL] = CHAN_ANNOUNCER;
			}
			else if (Q_stricmp(token, "CHAN_BODY") == 0)
			{
				anim_events[curAnimEvent].eventData[AED_SOUNDCHANNEL] = CHAN_BODY;
			}
			else if (Q_stricmp(token, "CHAN_WEAPON") == 0)
			{
				anim_events[curAnimEvent].eventData[AED_SOUNDCHANNEL] = CHAN_WEAPON;
			}
			else if (Q_stricmp(token, "CHAN_VOICE") == 0)
			{
				anim_events[curAnimEvent].eventData[AED_SOUNDCHANNEL] = CHAN_VOICE;
			}
			else
			{
				anim_events[curAnimEvent].eventData[AED_SOUNDCHANNEL] = CHAN_AUTO;
			}
			// fall through to normal sound

			[[fallthrough]];
		case AEV_SOUND: //# animID AEV_SOUND framenum soundpath randomlow randomhi chancetoplay
			// get soundstring
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			if (strlen(token) >= sizeof(string_data))
			{
				Com_Printf(S_COLOR_YELLOW"WARNING: %s: path too long, truncated: %s\n", aeb_filename, token);
			}
			Q_strncpyz(string_data, token, sizeof(string_data));

			// get lowest value
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			lowest_val = atoi(token);

			// get highest value
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			highest_val = atoi(token);

			// Now precache all the sounds
			if (lowest_val && highest_val)
			{
				assert(highest_val - lowest_val < MAX_RANDOM_ANIM_SOUNDS);
				for (n = lowest_val, num = AED_SOUNDINDEX_START; n <= highest_val && num <= AED_SOUNDINDEX_END; n++, num++)
				{
					anim_events[curAnimEvent].eventData[num] = G_SoundIndex(va(string_data, n));
				}
				anim_events[curAnimEvent].eventData[AED_SOUND_NUMRANDOMSNDS] = num - 1;
			}
			else
			{
				anim_events[curAnimEvent].eventData[AED_SOUNDINDEX_START] = G_SoundIndex(string_data);
				anim_events[curAnimEvent].eventData[AED_SOUND_NUMRANDOMSNDS] = 0;
			}

			// get probability
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			anim_events[curAnimEvent].eventData[AED_SOUND_PROBABILITY] = atoi(token);

			// saber swing / spin overrides
			if (Q_stricmpn("sound/weapons/saber/saberhup", string_data, 28) == 0)
			{
				anim_events[curAnimEvent].eventType = AEV_SABER_SWING;
				anim_events[curAnimEvent].eventData[AED_SABER_SWING_saber_num] = 0;
				anim_events[curAnimEvent].eventData[AED_SABER_SWING_PROBABILITY] =
					anim_events[curAnimEvent].eventData[AED_SOUND_PROBABILITY];

				if (lowest_val < 4)
				{
					anim_events[curAnimEvent].eventData[AED_SABER_SWING_TYPE] = SWING_FAST;
				}
				else if (lowest_val < 7)
				{
					anim_events[curAnimEvent].eventData[AED_SABER_SWING_TYPE] = SWING_MEDIUM;
				}
				else
				{
					anim_events[curAnimEvent].eventData[AED_SABER_SWING_TYPE] = SWING_STRONG;
				}
			}
			else if (Q_stricmpn("sound/weapons/saber/saberspin", string_data, 29) == 0)
			{
				anim_events[curAnimEvent].eventType = AEV_SABER_SPIN;
				anim_events[curAnimEvent].eventData[AED_SABER_SPIN_saber_num] = 0;
				anim_events[curAnimEvent].eventData[AED_SABER_SPIN_PROBABILITY] =
					anim_events[curAnimEvent].eventData[AED_SOUND_PROBABILITY];

				if (string_data[29] == 'o')
				{
					anim_events[curAnimEvent].eventData[AED_SABER_SPIN_TYPE] = 0;
				}
				else if (string_data[29] == '1')
				{
					anim_events[curAnimEvent].eventData[AED_SABER_SPIN_TYPE] = 2;
				}
				else if (string_data[29] == '2')
				{
					anim_events[curAnimEvent].eventData[AED_SABER_SPIN_TYPE] = 3;
				}
				else if (string_data[29] == '3')
				{
					anim_events[curAnimEvent].eventData[AED_SABER_SPIN_TYPE] = 4;
				}
				else if (string_data[29] == '%')
				{
					anim_events[curAnimEvent].eventData[AED_SABER_SPIN_TYPE] = 5;
				}
				else
				{
					anim_events[curAnimEvent].eventData[AED_SABER_SPIN_TYPE] = 1;
				}
			}
			break;

		case AEV_FOOTSTEP: //# animID AEV_FOOTSTEP framenum footstepType
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			anim_events[curAnimEvent].eventData[AED_FOOTSTEP_TYPE] = GetIDForString(footstepTypeTable, token);

			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			anim_events[curAnimEvent].eventData[AED_FOOTSTEP_PROBABILITY] = atoi(token);
			break;

		case AEV_EFFECT: //# animID AEV_EFFECT framenum effectpath boltName
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			if (token[0] && Q_stricmp("special", token) == 0)
			{
				anim_events[curAnimEvent].eventData[AED_EFFECTINDEX] = -1;
				token = COM_Parse(text_p);
				anim_events[curAnimEvent].stringData = G_NewString(token);
			}
			else
			{
				temp_val = G_EffectIndex(token);
				assert(temp_val > -32767 && temp_val < 32767);
				anim_events[curAnimEvent].eventData[AED_EFFECTINDEX] = temp_val;

				token = COM_Parse(text_p);
				if (!token)
				{
					break;
				}
				if (Q_stricmp("none", token) != 0 && Q_stricmp("NULL", token) != 0)
				{
					anim_events[curAnimEvent].stringData = G_NewString(token);
				}
			}

			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			anim_events[curAnimEvent].eventData[AED_EFFECT_PROBABILITY] = atoi(token);
			break;

		case AEV_FIRE: //# animID AEV_FIRE framenum altfire chancetofire
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			anim_events[curAnimEvent].eventData[AED_FIRE_ALT] = atoi(token);

			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			anim_events[curAnimEvent].eventData[AED_FIRE_PROBABILITY] = atoi(token);
			break;

		case AEV_MOVE: //# animID AEV_MOVE framenum forwardpush rightpush uppush
			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			temp_val = atoi(token);
			assert(temp_val > -32767 && temp_val < 32767);
			anim_events[curAnimEvent].eventData[AED_MOVE_FWD] = temp_val;

			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			temp_val = atoi(token);
			assert(temp_val > -32767 && temp_val < 32767);
			anim_events[curAnimEvent].eventData[AED_MOVE_RT] = temp_val;

			token = COM_Parse(text_p);
			if (!token)
			{
				break;
			}
			temp_val = atoi(token);
			assert(temp_val > -32767 && temp_val < 32767);
			anim_events[curAnimEvent].eventData[AED_MOVE_UP] = temp_val;
			break;

		default:
			SkipRestOfLine(text_p);
			continue;
		}

		if (curAnimEvent == last_anim_event)
		{
			last_anim_event++;
		}
	}
}

// -----------------------------------------------------------------------------
// G_ParseAnimationEvtFile
// Loads animevents.cfg for a given skeleton and fills animation event tables.
// Updated version: uses a sized heap buffer instead of a fixed 80 KB static
// buffer, and keeps behaviour while avoiding hard size limits.
// -----------------------------------------------------------------------------
static void G_ParseAnimationEvtFile(const int gla_index, const char* events_directory, const int file_index,
	const int i_real_gla_index = -1,
	const bool model_specific = false)
{
	// Sized to the file instead of a fixed 80000 byte buffer.
	std::vector<char> text;

	fileHandle_t f = 0;
	char events_path[MAX_QPATH] = {};
	int modelIndex = 0;

	// Validate file index
	if (!(file_index >= 0 && file_index < MAX_ANIM_FILES))
	{
		Com_Printf("G_ParseAnimationEvtFile: invalid file_index %d\n", file_index);
		return;
	}

	// Determine if this animation file is flagged as *_skip
	const char* ps_anim_file_internal_name =
		(i_real_gla_index == -1)
		? nullptr
		: gi.G2API_GetAnimFileInternalNameIndex(i_real_gla_index);

	const qboolean b_is_frame_skipped =
		(ps_anim_file_internal_name &&
			strlen(ps_anim_file_internal_name) > 5 &&
			Q_stricmp(&ps_anim_file_internal_name[strlen(ps_anim_file_internal_name) - 5], "_skip") == 0)
		? qtrue : qfalse;

	// -------------------------------------------------------------------------
	// Open animevents.cfg
	// -------------------------------------------------------------------------
	Com_sprintf(events_path, MAX_QPATH, "models/players/%s/animevents.cfg", events_directory);

	const int len = cgi_FS_FOpenFile(events_path, &f, FS_READ);

	if (len <= 0)
	{
		// No file → nothing to parse
		return;
	}

	// -------------------------------------------------------------------------
	// Read file into buffer sized to the file
	// -------------------------------------------------------------------------
	text.assign(static_cast<size_t>(len) + 1, '\0');
	cgi_FS_Read(text.data(), len, f);
	cgi_FS_FCloseFile(f);

	const char* text_p = text.data();

	// -------------------------------------------------------------------------
	// Get animation event arrays
	// -------------------------------------------------------------------------
	animFileSet_t& afileset = level.knownAnimFileSets[file_index];
	animevent_t* legs_anim_events = afileset.legsAnimEvents;
	animevent_t* torso_anim_events = afileset.torsoAnimEvents;
	const animation_t* animations = afileset.animations;

	// Model‑specific event blocks
	if (model_specific == true)
	{
		const hstring model_name(events_directory);
		modelIndex = model_name.handle();
	}

	// -------------------------------------------------------------------------
	// Parse event blocks
	// -------------------------------------------------------------------------
	COM_BeginParseSession();

	while (qtrue)
	{
		const char* token = COM_Parse(&text_p);

		if (!token || token[0] == '\0')
		{
			break; // End of file
		}

		// UPPER BODY EVENT BLOCK
		if (Q_stricmp(token, "UPPEREVENTS") == 0)
		{
			ParseAnimationEvtBlock(
				gla_index,
				modelIndex,
				events_path,
				torso_anim_events,
				animations,
				afileset.torsoAnimEventCount,
				&text_p,
				b_is_frame_skipped
			);
		}

		// LOWER BODY EVENT BLOCK
		else if (Q_stricmp(token, "LOWEREVENTS") == 0)
		{
			ParseAnimationEvtBlock(
				gla_index,
				modelIndex,
				events_path,
				legs_anim_events,
				animations,
				afileset.legsAnimEventCount,
				&text_p,
				b_is_frame_skipped
			);
		}
	}

	COM_EndParseSession();
}

// -----------------------------------------------------------------------------
// G_ParseAnimationFile
// Loads and parses an animation.cfg for a given skeleton.
// Updated version: uses a sized heap buffer instead of a fixed 160 KB static
// buffer, and keeps behaviour while avoiding hard size limits.
// -----------------------------------------------------------------------------
static qboolean G_ParseAnimationFile(const int gla_index, const char* skeletonName, const int file_index)
{
	// The renderer caches the whole file and answers a size query, so the buffer
	// is sized to the file instead of a fixed 160000 bytes. No "too long" case.
	std::vector<char> text;
	animation_t* animations = level.knownAnimFileSets[file_index].animations;

	char skeleton_path[MAX_QPATH] = {};

	// -------------------------------------------------------------------------
	// Load animation.cfg
	// -------------------------------------------------------------------------
	Com_sprintf(skeleton_path, MAX_QPATH, "models/players/%s/%s.cfg", skeletonName, skeletonName);

	if (!AnimCFG_Load(gi.RE_GetAnimationCFG, skeleton_path, text))
	{
		Com_sprintf(skeleton_path, MAX_QPATH, "models/players/%s/animation.cfg", skeletonName);

		if (!AnimCFG_Load(gi.RE_GetAnimationCFG, skeleton_path, text))
		{
			return qfalse;
		}
	}

	const char* text_p = text.data();

	// -------------------------------------------------------------------------
	// Begin parsing
	// -------------------------------------------------------------------------
	COM_BeginParseSession();

	while (qtrue)
	{
		const char* token = COM_Parse(&text_p);

		// End of file
		if (!token || token[0] == '\0')
		{
			break;
		}

		// Convert token to animation index
		const int anim_num = GetIDForString(animTable, token);

		if (anim_num < 0 || anim_num >= MAX_ANIMATIONS)
		{
			// Skip unknown tokens until end of line
			do
			{
				token = COM_ParseExt(&text_p, qfalse);
			} while (token && token[0] != '\0');

			continue;
		}

		// COM_Parse overwrites com_token on the next call, so keep the name for
		// the warning messages below.
		char anim_name[MAX_QPATH] = {};
		Q_strncpyz(anim_name, token, sizeof(anim_name));

		// ---------------------------------------------------------------------
		// Parse animation fields
		// ---------------------------------------------------------------------
		AnimCFG_Row row = {};
		if (!AnimCFG_ReadRow(&text_p, row))
		{
			Com_Printf(S_COLOR_YELLOW "WARNING: %s: %s has an incomplete row, ignored\n",
				skeleton_path, anim_name);
			continue;
		}

		if (!AnimCFG_Store(animations[anim_num], row, anim_name, skeleton_path))
		{
			continue;
		}

		animations[anim_num].glaIndex = gla_index;

		// Slowdown logic (unchanged, but applied once instead of duplicated)
		for (int x = 4; x < LS_MOVE_MAX; x++)
		{
			if (saberMoveData[x].animToUse + SABER_ANIM_GROUP_SIZE * 4 == anim_num)
			{
				animations[anim_num].frameLerp =
					static_cast<short>(animations[anim_num].frameLerp * 1.2f);
				break;
			}
			if (saberMoveData[x].animToUse + SABER_ANIM_GROUP_SIZE * 5 == anim_num)
			{
				animations[anim_num].frameLerp =
					static_cast<short>(animations[anim_num].frameLerp * 1.1f);
				break;
			}
			if (saberMoveData[x].animToUse + SABER_ANIM_GROUP_SIZE * 6 == anim_num)
			{
				animations[anim_num].frameLerp =
					static_cast<short>(animations[anim_num].frameLerp * 1.1f);
				break;
			}
		}
	}

	COM_EndParseSession();

	return qtrue;
}

////////////////////////////////////////////////////////////////////////
// G_ParseAnimFileSet
//
// This function is responsible for building the animation file and
// the animation event file.
//
////////////////////////////////////////////////////////////////////////
// The map's cutscene animations (models/players/_humanoid_<map>/_humanoid_<map>.gla, e.g. academy1) play on a
// character by giving its ghoul2 model a GLA handle offset (G2API_SetAnimIndex): its own GLA handle + offset = the
// cutscene GLA. animation_t / animevent_t glaIndex only say which GLA an anim is in (0 = the set's own, 1 = the
// map's cutscene GLA); G_AnimGLAOffset turns that into the real offset from the GLA handles of this map load.
// (Item 355, DH 2026-11-12: the code assumed the cutscene GLA always got the handle right after the set's own GLA,
// offset 1. It rarely does now - other models load in between, and every humanoid set shares one cutscene GLA - so
// the offset pointed at an unrelated model: "Ghoul2 model was reloaded and has changed" loading academy1.)
static qboolean G_CinematicGLAHandles(const char* skeletonName, int& normal_gla, int& cine_gla, char* skeleton_map_name)
{
	normal_gla = 0;
	cine_gla = 0;
	skeleton_map_name[0] = '\0';

	if (!skeletonName || !skeletonName[0] || !G_StandardHumanoid(skeletonName))
	{
		return qfalse;
	}

	const char* map_name = strrchr(level.mapname, '/');
	map_name = map_name ? map_name + 1 : level.mapname;
	Com_sprintf(skeleton_map_name, MAX_QPATH, "_humanoid_%s", map_name);

	char normal_path[MAX_QPATH] = {};
	Com_sprintf(normal_path, sizeof normal_path, "models/players/%s/_humanoid.gla", skeletonName);
	normal_gla = gi.G2API_PrecacheGhoul2Model(normal_path);
	if (normal_gla <= 0)
	{
		normal_gla = 0;
		return qfalse; // no GLA of its own to measure the offset from
	}

	// The cutscene GLA is optional. Its path can only be a file if it fits in MAX_QPATH, so for long map names
	// (duel_tradefed: 66 chars) skip the probe instead of the renderer warning on every map load.
	char cine_path[MAX_QPATH * 3] = {};
	Com_sprintf(cine_path, sizeof cine_path, "models/players/%s/%s.gla", skeleton_map_name, skeleton_map_name);
	if (strlen(cine_path) >= MAX_QPATH)
	{
		return qfalse;
	}
	const int cine = gi.G2API_PrecacheGhoul2Model(cine_path);
	if (cine <= 0 || cine == normal_gla)
	{
		return qfalse;
	}
	cine_gla = cine;
	return qtrue;
}

// Real G2API_SetAnimIndex offset for an anim of animation set file_index in GLA slot gla_slot (0 or 1, see above).
// Worked out from the handles every time (two name lookups), so it is right after a map change or a loaded save;
// only cutscene anims (slot 1) get here, so it costs nothing in normal play. 0 if the set has no cutscene GLA.
int G_AnimGLAOffset(const int file_index, const int gla_slot)
{
	if (gla_slot == 0 || file_index < 0 || file_index >= level.numKnownAnimFileSets)
	{
		return 0;
	}
	int normal_gla = 0;
	int cine_gla = 0;
	char skeleton_map_name[MAX_QPATH] = {};
	if (!G_CinematicGLAHandles(level.knownAnimFileSets[file_index].filename, normal_gla, cine_gla, skeleton_map_name))
	{
		return 0;
	}
	return cine_gla - normal_gla;
}

int G_ParseAnimFileSet(const char* skeletonName, const char* modelName = nullptr)
{
	int fileIndex = 0;

	// Try To Find An Existing Skeleton File For This Animation Set
	//--------------------------------------------------------------
	for (fileIndex = 0; fileIndex < level.numKnownAnimFileSets; fileIndex++)
	{
		if (Q_stricmp(level.knownAnimFileSets[fileIndex].filename, skeletonName) == 0)
		{
			break;
		}
	}

	// Ok, We Don't Already Have One, So Time To Create A New One And Initialize It
	//------------------------------------------------------------------------------
	if (fileIndex >= level.numKnownAnimFileSets)
	{
		if (level.numKnownAnimFileSets == MAX_ANIM_FILES)
		{
			G_Error("G_ParseAnimFileSet: MAX_ANIM_FILES");
		}

		// Allocate A new File Set, And Get Some Shortcut Pointers
		//---------------------------------------------------------
		fileIndex = level.numKnownAnimFileSets;
		level.numKnownAnimFileSets++;
		strcpy(level.knownAnimFileSets[fileIndex].filename, skeletonName);

		level.knownAnimFileSets[fileIndex].torsoAnimEventCount = 0;
		level.knownAnimFileSets[fileIndex].legsAnimEventCount = 0;

		animation_t* animations = level.knownAnimFileSets[fileIndex].animations;
		animevent_t* legs_anim_events = level.knownAnimFileSets[fileIndex].legsAnimEvents;
		animevent_t* torso_anim_events = level.knownAnimFileSets[fileIndex].torsoAnimEvents;

		int i = 0;

		// Initialize The Frames Information
		//-----------------------------------
		for (i = 0; i < MAX_ANIMATIONS; i++)
		{
			animations[i].firstFrame = 0;
			animations[i].numFrames = 0;
			animations[i].loopFrames = -1;
			animations[i].frameLerp = 100;
			animations[i].glaIndex = 0;
		}

		// Initialize Animation Event Array
		//----------------------------------
		for (i = 0; i < MAX_ANIM_EVENTS; i++)
		{
			torso_anim_events[i].eventType = AEV_NONE; //Type of event
			legs_anim_events[i].eventType = AEV_NONE;
			torso_anim_events[i].keyFrame = -1; // unused slot (SJE 2026-12-02: was 65535, a real frame now the merged _humanoid.gla has over 65535 frames)
			legs_anim_events[i].keyFrame = -1; //Frame to play event on (-1 = unused slot)
			torso_anim_events[i].stringData = nullptr;
			//we allow storage of one string, temporarily (in case we have to look up an index later,
			legs_anim_events[i].stringData = nullptr;
			//then make sure to set stringData to NULL so we only do the look-up once)
			torso_anim_events[i].modelOnly = 0;
			legs_anim_events[i].modelOnly = 0;
			torso_anim_events[i].glaIndex = 0;
			legs_anim_events[i].glaIndex = 0;

			for (int j = 0; j < AED_ARRAY_SIZE; j++)
				//Unique IDs, can be soundIndex of sound file to play OR effect index or footstep type, etc.
			{
				torso_anim_events[i].eventData[j] = -1;
				legs_anim_events[i].eventData[j] = -1;
			}
		}

		// Get The Cinematic GLA Name
		//----------------------------
		if (G_StandardHumanoid(skeletonName))
		{
			// This set's own GLA and the map's cutscene GLA (optional), with their real handles (item 355)
			int normalGLAIndex = 0;
			int cineGLAIndex = 0;
			char skeletonMapName[MAX_QPATH] = {};
			G_CinematicGLAHandles(skeletonName, normalGLAIndex, cineGLAIndex, skeletonMapName);

			G_ParseAnimationFile(0, skeletonName, fileIndex);
			G_ParseAnimationEvtFile(0, skeletonName, fileIndex, normalGLAIndex, false);

			if (cineGLAIndex)
			{
				// slot 1 = the cutscene GLA; G_AnimGLAOffset gives the handle offset when an anim is played
				G_ParseAnimationFile(1, skeletonMapName, fileIndex);
				G_ParseAnimationEvtFile(1, skeletonMapName, fileIndex, cineGLAIndex, false);
			}
		}
		else
		{
			// non-humanoid...
			//
			// Make Sure To Precache The GLAs (both regular and cinematic), And Remember Their Indicies
			//------------------------------------------------------------------------------------------
			G_ParseAnimationFile(0, skeletonName, fileIndex);
			G_ParseAnimationEvtFile(0, skeletonName, fileIndex);
		}
	}

	// Tack Any Additional Per Model Events
	//--------------------------------------
	if (modelName)
	{
		// Quick Search To See If We've Already Loaded This Model
		//--------------------------------------------------------
		int cur_model = 0;
		const hstring cur_model_name(modelName);
		while (cur_model < MAX_MODELS_PER_LEVEL && !modelsAlreadyDone[cur_model].empty())
		{
			if (modelsAlreadyDone[cur_model] == cur_model_name)
			{
				return fileIndex;
			}
			cur_model++;
		}

		if (cur_model == MAX_MODELS_PER_LEVEL)
		{
			Com_Error(ERR_DROP, "About to overflow modelsAlreadyDone, increase MAX_MODELS_PER_LEVEL\n");
		}

		// Nope, Ok, Record The Model As Found And Parse It's Event File
		//---------------------------------------------------------------
		modelsAlreadyDone[cur_model] = cur_model_name;

		// Only Do The Event File If The Model Is Not The Same As The Skeleton
		//---------------------------------------------------------------------
		if (Q_stricmp(skeletonName, modelName) != 0)
		{
			const int i_gla_index_to_check_for_skip = Q_stricmp(skeletonName, "_humanoid")
				? -1
				: gi.G2API_PrecacheGhoul2Model(
					"models/players/_humanoid/_humanoid.gla"); // ;-)

			G_ParseAnimationEvtFile(0, modelName, fileIndex, i_gla_index_to_check_for_skip, true);
		}
	}

	return fileIndex;
}

extern cvar_t* g_char_model;

void G_LoadAnimFileSet(gentity_t* ent, const char* pModelName)
{
	//load its animation config
	char* modelName = nullptr;
	const char* stripped_name = nullptr;
	// Must live for the whole function: stripped_name points into it and is used after the if/else below.
	char anim_name[MAX_QPATH] = {};

	if (ent->playerModel == -1)
	{
		return;
	}
	if (Q_stricmp("player", pModelName) == 0)
	{
		//model is actually stored on console
		modelName = g_char_model->string;
	}
	else
	{
		modelName = const_cast<char*>(pModelName);
	}
	//get the location of the animation.cfg
	const char* GLAName = gi.G2API_GetGLAName(&ent->ghoul2[ent->playerModel]);
	//now load and parse the animation.cfg, animevents.cfg and set the animFileIndex
	if (!GLAName)
	{
		Com_Printf(S_COLOR_RED"Failed find animation file name models/players/%s\n", modelName);
		stripped_name = "_humanoid"; //take a guess, maybe it's right?
	}
	else
	{
		Q_strncpyz(anim_name, GLAName, sizeof anim_name);
		char* slash = strrchr(anim_name, '/');
		if (slash)
		{
			*slash = 0;
		}
		stripped_name = COM_SkipPath(anim_name);
	}

	//now load and parse the animation.cfg, animevents.cfg and set the animFileIndex
	ent->client->clientInfo.animFileIndex = G_ParseAnimFileSet(stripped_name, modelName);

	if (ent->client->clientInfo.animFileIndex < 0)
	{
		Com_Printf(S_COLOR_RED"Failed to load animation file set models/players/%s/animation.cfg\n", modelName);
#ifndef FINAL_BUILD
		Com_Error(ERR_FATAL, "Failed to load animation file set models/players/%s/animation.cfg\n", modelName);
#endif
	}
}
#else
extern saber_colors_t TranslateSaberColor(const char* name);

static qboolean G_ParseAnimFileSet(const char* filename, const char* animCFG, int* animFileIndex)
{
	*animFileIndex = bg_parse_animation_file(filename, NULL, qfalse);
	//if it's humanoid we should have it cached and return it, if it is not it will be loaded (unless it's also cached already)

	if (*animFileIndex == -1)
	{
		return qfalse;
	}
	return qtrue;
}
#endif

void NPC_PrecacheAnimationCFG(const char* npc_type)
{
#ifdef SP_GAME
	const char* token = nullptr;
	const char* value = nullptr;
	const char* p = nullptr;

	if (!Q_stricmp("random", npc_type))
	{
		//sorry, can't precache a random just yet
		return;
	}

	p = NPCParms;
	COM_BeginParseSession();

	// look for the right NPC
	while (p)
	{
		token = COM_ParseExt(&p, qtrue);
		if (token[0] == 0)
		{
			COM_EndParseSession();
			return;
		}

		if (!Q_stricmp(token, npc_type))
		{
			break;
		}

		SkipBracedSection(&p);
	}

	if (!p)
	{
		COM_EndParseSession();
		return;
	}

	if (G_ParseLiteral(&p, "{"))
	{
		COM_EndParseSession();
		return;
	}

	// parse the NPC info block
	while (true)
	{
		char filename[MAX_QPATH] = {};
		token = COM_ParseExt(&p, qtrue);
		if (!token[0])
		{
			gi.Printf(S_COLOR_RED"ERROR: unexpected EOF while parsing '%s'\n", npc_type);
			COM_EndParseSession();
			return;
		}

		if (!Q_stricmp(token, "}"))
		{
			break;
		}

		// legsmodel
		if (!Q_stricmp(token, "legsmodel"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}
			//must copy data out of this pointer into a different part of memory because the funcs we're about to call will call COM_ParseExt
			Q_strncpyz(filename, value, sizeof filename);
			G_ParseAnimFileSet(filename);
			COM_EndParseSession();
			return;
		}

		// playerModel
		if (!Q_stricmp(token, "playerModel"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}

			const int handle = gi.G2API_PrecacheGhoul2Model(va("models/players/%s/model.glm", value));
			if (handle > 0) //FIXME: isn't 0 a valid handle?
			{
				const char* GLAName = gi.G2API_GetAnimFileNameIndex(handle);
				if (GLAName)
				{
					char anim_name[MAX_QPATH] = {};
					Q_strncpyz(anim_name, GLAName, sizeof anim_name);
					char* slash = strrchr(anim_name, '/');
					if (slash)
					{
						*slash = 0;
					}
					const char* stripped_name = COM_SkipPath(anim_name);

					//must copy data out of this pointer into a different part of memory because the funcs we're about to call will call COM_ParseExt
					Q_strncpyz(filename, value, sizeof filename);

					G_ParseAnimFileSet(stripped_name, filename);
					COM_EndParseSession();
					return;
				}
			}
		}
	}
	COM_EndParseSession();
}

extern int NPC_WeaponsForTeam(const team_t team, const int spawnflags, const char* NPC_type);

static void NPC_PrecacheWeapons(const team_t player_team, const int spawnflags, const char* np_ctype)
{
	const int weapons = NPC_WeaponsForTeam(player_team, spawnflags, np_ctype);
	for (int cur_weap = WP_SABER; cur_weap < WP_NUM_WEAPONS && cur_weap < 32; cur_weap++) // the team weapons are a 32-bit mask
	{
		if (weapons & 1 << cur_weap)
		{
			const gitem_t* item = FindItemForWeapon(static_cast<weapon_t>(cur_weap)); //precache the weapon
			CG_RegisterItemSounds(item - bg_itemlist);
			CG_RegisterItemVisuals(item - bg_itemlist);
			//precache the in-hand/in-world ghoul2 weapon model

			char weapon_model[64] = {};

			strcpy(weapon_model, weaponData[cur_weap].weaponMdl);
			if (char* spot = strstr(weapon_model, ".md3"))
			{
				*spot = 0;
				spot = strstr(weapon_model, "_w");
				//i'm using the in view weapon array instead of scanning the item list, so put the _w back on
				if (!spot)
				{
					strcat(weapon_model, "_w");
				}
				strcat(weapon_model, ".glm"); //and change to ghoul2
			}
			gi.G2API_PrecacheGhoul2Model(weapon_model); // correct way is item->world_model
		}
	}
}

extern void npc_droideka_precache();
extern void npc_sbd_precache();
extern void npc_shadow_trooper_precache();
extern void NPC_Gonk_Precache();
extern void NPC_Mouse_Precache();
extern void NPC_Seeker_Precache();
extern void NPC_Remote_Precache();
extern void NPC_R2D2_Precache();
extern void NPC_R5D2_Precache();
extern void NPC_Probe_Precache();
extern void NPC_Interrogator_Precache();
extern void NPC_MineMonster_Precache();
extern void NPC_Howler_Precache();
extern void NPC_Rancor_Precache();
extern void NPC_MutantRancor_Precache();
extern void NPC_Wampa_Precache();
extern void NPC_ATST_Precache();
extern void NPC_Sentry_Precache();
extern void NPC_Mark1_Precache();
extern void NPC_Mark2_Precache();
extern void NPC_Protocol_Precache();
extern void Boba_Precache();
extern void Mando_Precache();
extern void RT_Precache();
extern void SandCreature_Precache();
extern void NPC_TavionScepter_Precache();
extern void NPC_TavionSithSword_Precache();
extern void npc_rosh_dark_precache();
extern void NPC_Tusken_Precache();
extern void NPC_Saboteur_Precache();
extern void npc_cultist_destroyer_precache();
extern void NPC_GalakMech_Precache();

static void NPC_Jawa_Precache()
{
#else
#if 0
	char	filename[MAX_QPATH];
	const char* token;
	const char* value;
	const char* p;
	int		junk;

	if (!Q_stricmp("random", NPC_type))
	{//sorry, can't precache a random just yet
		return;
	}

	p = NPCParms;
	COM_BeginParseSession(NPCFile);

	// look for the right NPC
	while (p)
	{
		token = COM_ParseExt(&p, qtrue);
		if (token[0] == 0)
			return;

		if (!Q_stricmp(token, NPC_type))
		{
			break;
		}

		SkipBracedSection(&p, 0);
	}

	if (!p)
	{
		return;
	}

	if (BG_ParseLiteral(&p, "{"))
	{
		return;
	}

	// parse the NPC info block
	while (1)
	{
		token = COM_ParseExt(&p, qtrue);
		if (!token[0])
		{
			Com_Printf(S_COLOR_RED"ERROR: unexpected EOF while parsing '%s'\n", NPC_type);
			return;
		}

		if (!Q_stricmp(token, "}"))
		{
			break;
		}

		// legsmodel
		if (!Q_stricmp(token, "legsmodel"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}
			//must copy data out of this pointer into a different part of memory because the funcs we're about to call will call COM_ParseExt
			Q_strncpyz(filename, value, sizeof(filename));
			G_ParseAnimFileSet(filename, filename, &junk);
			return;
		}

		// playerModel
		if (!Q_stricmp(token, "playerModel"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}
		}
	}
#endif
}

extern int NPC_WeaponsForTeam(const npcteam_t team, const int spawnflags, const char* NPC_type);

static void NPC_PrecacheWeapons(npcteam_t player_team, int spawnflags, char* np_ctype)
{
	int weapons = NPC_WeaponsForTeam(player_team, spawnflags, np_ctype);

	for (int cur_weap = WP_SABER; cur_weap < WP_NUM_WEAPONS; cur_weap++)
	{
		if (WP_MASK_HAS(weapons, cur_weap))
		{
			RegisterItem(BG_FindItemForWeapon(cur_weap));
		}
	}

#if 0
	int weapons = NPC_WeaponsForTeam(player_team, spawnflags, np_ctype);
	gitem_t* item;
	for (int cur_weap = WP_SABER; cur_weap < WP_NUM_WEAPONS; cur_weap++)
	{
		if ((WP_MASK_HAS(weapons, cur_weap)))
		{
			item = FindItemForWeapon(((weapon_t)(cur_weap)));	//precache the weapon
			CG_RegisterItemSounds((item - bg_itemlist));
			CG_RegisterItemVisuals((item - bg_itemlist));
			//precache the in-hand/in-world ghoul2 weapon model

			char weapon_model[64];

			strcpy(weapon_model, weaponData[cur_weap].weaponMdl);
			if (char* spot = strstr(weapon_model, ".md3")) {
				*spot = 0;
				spot = strstr(weapon_model, "_w");//i'm using the in view weapon array instead of scanning the item list, so put the _w back on
				if (!spot) {
					strcat(weapon_model, "_w");
				}
				strcat(weapon_model, ".glm");	//and change to ghoul2
			}
			trap->G2API_PrecacheGhoul2Model(weapon_model); // correct way is item->world_model
		}
	}
#endif
}

static void NPC_Jawa_Precache(void)
{
#endif
	for (int i = 1; i < 7; i++)
	{
		G_SoundIndex(va("sound/chars/jawa/misc/chatter%d.wav", i));
	}
	G_SoundIndex("sound/chars/jawa/misc/ooh-tee-nee.wav");
}
#ifndef SP_GAME
extern void Boba_Precache(void);
extern void NPC_ATST_Precache(void);
extern void NPC_GalakMech_Precache(void);
extern void NPC_Gonk_Precache(void);
extern void NPC_Howler_Precache(void);
extern void NPC_Interrogator_Precache(void);
extern void NPC_Mark1_Precache(void);
extern void NPC_Mark2_Precache(void);
extern void NPC_MineMonster_Precache(void);
extern void NPC_Mouse_Precache(void);
extern void NPC_MutantRancor_Precache(void);
extern void NPC_Probe_Precache(void);
extern void NPC_Protocol_Precache(void);
extern void NPC_R2D2_Precache(void);
extern void NPC_R5D2_Precache(void);
extern void NPC_Rancor_Precache(void);
extern void NPC_Remote_Precache(void);
extern void NPC_Saboteur_Precache(void);
extern void NPC_Seeker_Precache(void);
extern void NPC_Sentry_Precache(void);
extern void NPC_TavionScepter_Precache(void);
extern void NPC_TavionSithSword_Precache(void);
extern void NPC_Tusken_Precache(void);
extern void NPC_Wampa_Precache(void);
extern void RT_Precache(void);
extern void SandCreature_Precache(void);
extern void npc_cultist_destroyer_precache(void);
extern void npc_rosh_dark_precache(void);
extern void npc_shadow_trooper_precache(void);
void NPC_Tusken_Precache(void);
#endif

void NPC_PrecacheByClassName(const char* type)
{
	//Precashes the extra fx/effects/etc used by special NPCs
	if (!type || !type[0])
	{
		return;
	}

	if (!Q_stricmp("gonk", type))
	{
		NPC_Gonk_Precache();
	}
	else if (!Q_stricmp("mouse", type))
	{
		NPC_Mouse_Precache();
	}
	else if (!Q_stricmpn("r2d2", type, 4))
	{
		NPC_R2D2_Precache();
	}
	else if (!Q_stricmp("atst", type))
	{
		NPC_ATST_Precache();
	}
	else if (!Q_stricmpn("r5d2", type, 4))
	{
		NPC_R5D2_Precache();
	}
	else if (!Q_stricmp("mark1", type))
	{
		NPC_Mark1_Precache();
	}
	else if (!Q_stricmp("mark2", type))
	{
		NPC_Mark2_Precache();
	}
	else if (!Q_stricmp("interrogator", type))
	{
		NPC_Interrogator_Precache();
	}
	else if (!Q_stricmp("probe", type))
	{
		NPC_Probe_Precache();
	}
	else if (!Q_stricmp("seeker", type))
	{
		NPC_Seeker_Precache();
	}
	else if (!Q_stricmpn("remote", type, 6))
	{
		NPC_Remote_Precache();
	}
	else if (!Q_stricmpn("shadowtrooper", type, 13))
	{
		npc_shadow_trooper_precache();
	}
	else if (!Q_stricmp("minemonster", type))
	{
		NPC_MineMonster_Precache();
	}
	else if (!Q_stricmp("howler", type))
	{
		NPC_Howler_Precache();
	}
#ifndef SP_GAME
	else if (!Q_stricmp("sentry", type))
	{
		NPC_Sentry_Precache();
	}
	else if (!Q_stricmpn("protocol", type, 8))
	{
		NPC_Protocol_Precache();
	}
	else if (!Q_stricmp("galak_mech", type))
	{
		NPC_GalakMech_Precache();
	}
	else if (!Q_stricmp("wampa", type))
	{
		NPC_Wampa_Precache();
	}
#endif
	else if (!Q_stricmp("rancor", type))
	{
		NPC_Rancor_Precache();
	}
	else if (!Q_stricmp("mutant_rancor", type))
	{
		NPC_Rancor_Precache();
		NPC_MutantRancor_Precache(); // (SP: breath attack)
	}
#ifdef SP_GAME
	else if (!Q_stricmp("wampa", type))
	{
		NPC_Wampa_Precache();
	}
#endif
	else if (!Q_stricmp("sand_creature", type))
	{
		SandCreature_Precache();
	}
#ifdef SP_GAME
	else if (!Q_stricmp("sentry", type))
	{
		NPC_Sentry_Precache();
	}
	else if (!Q_stricmp("protocol", type))
	{
		NPC_Protocol_Precache();
	}
	else if (!Q_stricmp("galak_mech", type))
	{
		NPC_GalakMech_Precache();
	}
#endif
	else if (!Q_stricmp("boba_fett", type))
	{
		Boba_Precache();
	}
#ifdef SP_GAME
	else if (!Q_stricmp("boba_fett2", type))
	{
		Mando_Precache();
	}
	else if (!Q_stricmp("boba_fett3", type))
	{
		Mando_Precache();
	}
	else if (!Q_stricmp("boba_fett4", type))
	{
		Mando_Precache();
	}
#endif
	else if (!Q_stricmp("rockettrooper2", type))
	{
		RT_Precache();
	}
	else if (!Q_stricmp("rockettrooper2Officer", type))
	{
		RT_Precache();
	}
	else if (!Q_stricmp("tavion_scepter", type))
	{
		NPC_TavionScepter_Precache();
	}
	else if (!Q_stricmp("tavion_sith_sword", type))
	{
		NPC_TavionSithSword_Precache();
	}
	else if (!Q_stricmp("rosh_dark", type))
	{
		npc_rosh_dark_precache();
	}
	else if (!Q_stricmpn("tusken", type, 6))
	{
		NPC_Tusken_Precache();
	}
	else if (!Q_stricmpn("saboteur", type, 8))
	{
		NPC_Saboteur_Precache();
	}
	else if (!Q_stricmp("cultist_destroyer", type))
	{
		npc_cultist_destroyer_precache();
	}
	else if (!Q_stricmpn("jawa", type, 4))
	{
		NPC_Jawa_Precache();
	}
#ifdef SP_GAME
	else if (!Q_stricmp("SBD", type))
	{
		npc_sbd_precache();
	}
	else if (!Q_stricmp("droideka", type))
	{
		npc_droideka_precache();
	}
	else if (!Q_stricmp("droideka2", type))
	{
		npc_droideka_precache();
	}
}

/*
void NPC_Precache ( char *NPCName )

Precaches NPC skins, tgas and md3s.

*/
void CG_NPC_Precache(gentity_t* spawner)
{
	clientInfo_t ci = {};
	renderInfo_t ri = {};
	team_t player_team = TEAM_FREE;
#else
}
void NPC_Precache(gentity_t* spawner)
{
	npcteam_t playerTeam = NPCTEAM_FREE;
#endif
	const char* token = NULL;
	const char* value = NULL;
	const char* p = NULL;
	char* patch = NULL;
#ifdef SP_GAME
	qboolean md3_model = qfalse;
	char player_model[MAX_QPATH] = { 0 };
	char customSkin[MAX_QPATH] = {};
#else
	qboolean md3Model = qfalse;
	char playerModel[MAX_QPATH] = { 0 };
	char customSkin[MAX_QPATH] = { 0 };
	char sessionName[MAX_QPATH + 15] = { 0 };
#endif

	if (!Q_stricmp("random", spawner->NPC_type))
	{
		//sorry, can't precache a random just yet
		return;
	}

	strcpy(customSkin, "default");

#ifdef SP_GAME
	p = NPCParms;
	COM_BeginParseSession();

	// look for the right NPC
	while (p)
	{
		token = COM_ParseExt(&p, qtrue);
		if (token[0] == 0)
		{
			COM_EndParseSession();
			return;
		}

		if (!Q_stricmp(token, spawner->NPC_type))
		{
			break;
		}

		SkipBracedSection(&p);
	}

	if (!p)
	{
		COM_EndParseSession();
		return;
	}

	if (G_ParseLiteral(&p, "{"))
	{
		COM_EndParseSession();
		return;
	}

	// parse the NPC info block
	while (true)
	{
		char sound[MAX_QPATH] = {};
		COM_EndParseSession(); // if still in session (or using continue;)
		COM_BeginParseSession();
#else
	// look for the right NPC (in a mission SP's definition of it first)
	Com_sprintf(sessionName, sizeof sessionName, "NPC_Precache(%s)", spawner->NPC_type);
	p = NPC_ParmsFor(spawner->NPC_type);
	COM_BeginParseSession(sessionName);

	if (!p)
	{
		return;
	}

	if (BG_ParseLiteral(&p, "{"))
	{
		return;
	}

	// parse the NPC info block
	while (1)
	{
		char sound[MAX_QPATH] = { 0 };
#endif
		token = COM_ParseExt(&p, qtrue);
		if (!token[0])
		{
#ifdef SP_GAME
			gi.Printf(S_COLOR_RED"ERROR: unexpected EOF while parsing '%s'\n", spawner->NPC_type);
			COM_EndParseSession();
#else
			Com_Printf(S_COLOR_RED"ERROR: unexpected EOF while parsing '%s'\n", spawner->NPC_type);
#endif
			return;
		}

		if (!Q_stricmp(token, "}"))
		{
			break;
		}

		// headmodel
		if (!Q_stricmp(token, "headmodel"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}

			if (!Q_stricmp("none", value))
			{
			}
			else
			{
#ifdef SP_GAME
				Q_strncpyz(ri.headModelName, value, sizeof ri.headModelName);
			}
			md3_model = qtrue;
#else
				//Q_strncpyz( ri->headModelName, value, sizeof(ri->headModelName), qtrue);
			}
			md3Model = qtrue;
#endif
			continue;
		}

		// torsomodel
		if (!Q_stricmp(token, "torsomodel"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}

			if (!Q_stricmp("none", value))
			{
			}
			else
			{
#ifdef SP_GAME
				Q_strncpyz(ri.torsoModelName, value, sizeof ri.torsoModelName);
			}
			md3_model = qtrue;
#else
				//Q_strncpyz( ri->torsoModelName, value, sizeof(ri->torsoModelName), qtrue);
			}
			md3Model = qtrue;
#endif
			continue;
		}

		// legsmodel
		if (!Q_stricmp(token, "legsmodel"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}
#ifdef SP_GAME
			Q_strncpyz(ri.legsModelName, value, sizeof ri.legsModelName);
			md3_model = qtrue;
#else
			Q_strncpyz(playerModel, value, sizeof playerModel);
			md3Model = qtrue;
#endif
			continue;
		}

		// playerModel
		if (!Q_stricmp(token, "playerModel"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}
#ifdef SP_GAME
			Q_strncpyz(player_model, value, sizeof player_model);
			md3_model = qfalse;
#else
			Q_strncpyz(playerModel, value, sizeof playerModel);
			md3Model = qfalse;
#endif
			continue;
		}

		// customSkin
		if (!Q_stricmp(token, "customSkin"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}
			Q_strncpyz(customSkin, value, sizeof customSkin);
			continue;
		}

		// playerTeam
		if (!Q_stricmp(token, "playerTeam"))
		{
#ifndef SP_GAME
			char tk[4096] = { 0 };
#endif
			if (COM_ParseString(&p, &value))
			{
				continue;
			}
#ifdef SP_GAME
			player_team = static_cast<team_t>(GetIDForString(TeamTable, token));
#else
			Com_sprintf(tk, sizeof tk, "NPC%s", token);
			playerTeam = (npcteam_t)(team_t)GetIDForString(TeamTable, tk);
#endif
			continue;
		}

		// snd
		if (!Q_stricmp(token, "snd"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}
			if (!(spawner->SHR_svFlags & SVF_NO_BASIC_SOUNDS))
			{
				//FIXME: store this in some sound field or parse in the soundTable like the animTable...
				Q_strncpyz(sound, value, sizeof sound);
				patch = strstr(sound, "/");
				if (patch)
				{
					*patch = 0;
				}
#ifdef SP_GAME
				ci.customBasicSoundDir = G_NewString(sound);
#else
				spawner->s.csSounds_Std = G_SoundIndex(va("*$%s", sound));
#endif
			}
			continue;
		}

		// sndcombat
		if (!Q_stricmp(token, "sndcombat"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}
			if (!(spawner->SHR_svFlags & SVF_NO_COMBAT_SOUNDS))
			{
				//FIXME: store this in some sound field or parse in the soundTable like the animTable...
				Q_strncpyz(sound, value, sizeof sound);
				patch = strstr(sound, "/");
				if (patch)
				{
					*patch = 0;
				}
#ifdef SP_GAME
				ci.customCombatSoundDir = G_NewString(sound);
#else
				spawner->s.csSounds_Combat = G_SoundIndex(va("*$%s", sound));
#endif
			}
			continue;
		}

		// sndextra
		if (!Q_stricmp(token, "sndextra"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}
			if (!(spawner->SHR_svFlags & SVF_NO_EXTRA_SOUNDS))
			{
				//FIXME: store this in some sound field or parse in the soundTable like the animTable...
				Q_strncpyz(sound, value, sizeof sound);
				patch = strstr(sound, "/");
				if (patch)
				{
					*patch = 0;
				}
#ifdef SP_GAME
				ci.customExtraSoundDir = G_NewString(sound);
#else
				spawner->s.csSounds_Extra = G_SoundIndex(va("*$%s", sound));
#endif
			}
			continue;
		}

		// sndjedi
		if (!Q_stricmp(token, "sndjedi"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}
			if (!(spawner->SHR_svFlags & SVF_NO_EXTRA_SOUNDS))
			{
				//FIXME: store this in some sound field or parse in the soundTable like the animTable...
				Q_strncpyz(sound, value, sizeof sound);
				patch = strstr(sound, "/");
				if (patch)
				{
					*patch = 0;
				}
#ifdef SP_GAME
				ci.customJediSoundDir = G_NewString(sound);
#else
				spawner->s.csSounds_Jedi = G_SoundIndex(va("*$%s", sound));
#endif
			}
			continue;
		}

		// sndcallout
		if (!Q_stricmp(token, "sndcallout"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}
			if (!(spawner->SHR_svFlags & SVF_NO_EXTRA_SOUNDS))
			{
				//FIXME: store this in some sound field or parse in the soundTable like the animTable...
				Q_strncpyz(sound, value, sizeof sound);
				patch = strstr(sound, "/");
				if (patch)
				{
					*patch = 0;
				}
#ifdef SP_GAME
				ci.customCalloutSoundDir = G_NewString(sound);
#else
				spawner->s.csSounds_Custom = G_SoundIndex(va("*$%s", sound));
#endif
			}
			continue;
		}

		//cache weapons
		if (!Q_stricmp(token, "weapon"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}

#ifdef SP_GAME
			int weap = GetIDForString(WPTable, value);
			if (weap >= WP_NONE && weap < WP_NUM_WEAPONS)
			{
				if (weap > WP_NONE)
				{
					RegisterItem(FindItemForWeapon(static_cast<weapon_t>(weap))); //precache the weapon
				}
			}
			continue;
		}
		//cache sabers
		//saber name
		if (!Q_stricmp(token, "saber"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}
			char* saber_name = G_NewString(value);
			saberInfo_t saber = {};
			WP_SaberParseParms(saber_name, &saber);
			if (saber.model && saber.model[0])
			{
				G_ModelIndex(saber.model);
			}
			if (saber.skin && saber.skin[0])
			{
				gi.RE_RegisterSkin(saber.skin);
				G_SkinIndex(saber.skin);
			}
			if (saber.g2MarksShader[0])
			{
				cgi_R_RegisterShader(saber.g2MarksShader);
			}
			if (saber.g2MarksShader2[0])
			{
				cgi_R_RegisterShader(saber.g2MarksShader2);
			}
			if (saber.g2WeaponMarkShader[0])
			{
				cgi_R_RegisterShader(saber.g2WeaponMarkShader);
			}
			if (saber.g2WeaponMarkShader2[0])
			{
				cgi_R_RegisterShader(saber.g2WeaponMarkShader2);
			}
			// Custom saber glow, blade & dlight color code
			if (saber.glowshader[0])
			{
				cgi_R_RegisterShader(saber.glowshader);
			}
			if (saber.bladeshader[0])
			{
				cgi_R_RegisterShader(saber.bladeshader);
			}
			continue;
		}

		//second saber name
		if (!Q_stricmp(token, "saber2"))
		{
			if (COM_ParseString(&p, &value))
			{
				continue;
			}
			char* saber_name = G_NewString(value);
			saberInfo_t saber = {};
			WP_SaberParseParms(saber_name, &saber);
			if (saber.model && saber.model[0])
			{
				G_ModelIndex(saber.model);
			}
			if (saber.skin && saber.skin[0])
			{
				gi.RE_RegisterSkin(saber.skin);
				G_SkinIndex(saber.skin);
			}
		}
	}

	COM_EndParseSession();

	if (md3_model)
	{
		CG_RegisterClientRenderInfo(&ci, &ri);
	}
	else
	{
		char skin_name[MAX_QPATH] = {};
		//precache ghoul2 model
		gi.G2API_PrecacheGhoul2Model(va("models/players/%s/model.glm", player_model));
		//precache skin
		if (strchr(customSkin, '|'))
		{
			//three part skin
			Com_sprintf(skin_name, sizeof skin_name, "models/players/%s/|%s", player_model, customSkin);
		}
		else
		{
			//standard skin
			Com_sprintf(skin_name, sizeof skin_name, "models/players/%s/model_%s.skin", player_model, customSkin);
		}
		// lets see if it's out there
		gi.RE_RegisterSkin(skin_name);
	}

	//precache this NPC's possible weapons
	NPC_PrecacheWeapons(player_team, spawner->spawnflags, spawner->NPC_type);
#else
			const int curWeap = GetIDForString(WPTable, value);

			if (curWeap > WP_NONE && curWeap < WP_NUM_WEAPONS)
			{
				RegisterItem(BG_FindItemForWeapon(curWeap));
			}
		}
	}

	// If we're not a vehicle, then an error here would be valid...
	if (!spawner->client || spawner->client->NPC_class != CLASS_VEHICLE)
	{
		//adding in md3 NPC support

		if (md3Model)
		{
			//Com_sprintf(modelName, sizeof(modelName), "models/players/%s/lower.md3", playerModel);
		}
		else
		{
			char modelName[MAX_QPATH] = { 0 };
			//if we have a model/skin then index them so they'll be registered immediately
			//when the client gets a configstring update.
			Com_sprintf(modelName, sizeof modelName, "models/players/%s/model.glm", playerModel);
			if (customSkin[0])
			{
				//append it after a *
				strcat(modelName, va("*%s", customSkin));
			}
			G_model_index(modelName);
		}
	}

	//precache this NPC's possible weapons
	NPC_PrecacheWeapons(playerTeam, spawner->spawnflags, spawner->NPC_type);
#endif

	// Anything else special about them
	NPC_PrecacheByClassName(spawner->NPC_type);

#ifdef SP_GAME
	CG_RegisterNPCCustomSounds(&ci);
}

static void NPC_BuildRandom()
{}

extern cvar_t* com_outcast;
extern void G_MatchPlayerWeapon(gentity_t* ent);
extern void G_InitPlayerFromCvars(gentity_t* ent);
extern qboolean G_InitPlayerLookFromPlayer(gentity_t* ent);
extern qboolean G_IsForceProjection(const gentity_t* ent);
extern void g_set_g2_player_model(gentity_t* ent, const char* modelName, const char* customSkin, const char* surf_off, const char* surf_on);
extern qboolean G_IsPlayerStandIn(const gentity_t* ent, const char* type);
extern qboolean G_PlayerHasOwnCharacter();
#else
}

static void NPC_BuildRandom()
{}

#define TURN_ON				0x00000000
#define TURN_OFF			0x00000100
extern void SetupGameGhoul2Model(gentity_t* ent, char* modelname, char* skinName);

int NPC_SaberConfigIndex(const gentity_t* npc, const int saberNum)
{
	char cs[MAX_STRING_CHARS];
	int used = 0;

	if (!npc || !npc->client || saberNum < 0 || saberNum >= MAX_SABERS)
	{
		return 0;
	}
	const saberInfo_t* saber = &npc->client->saber[saberNum];
	if (!saber->model[0] || !saber->name[0])
	{
		return 0;
	}
	const int blades = saber->numBlades > 0 && saber->numBlades <= MAX_BLADES ? saber->numBlades : 1;
	Com_sprintf(cs, sizeof cs, "@%s|", saber->name);
	for (int n = 0; n < blades; n++)
	{
		Q_strcat(cs, sizeof cs, va(n ? ",%x" : "%x", (unsigned int)saber->blade[n].color));
	}
	for (int i = 1; i < MAX_MODELS; i++)
	{
		char s[MAX_STRING_CHARS];
		trap->GetConfigstring(CS_MODELS + i, s, sizeof s);
		if (!s[0])
		{
			break;
		}
		if (!strcmp(s, cs))
		{
			return i;
		}
		used = i;
	}
	return used < MAX_MODELS - 32 ? G_model_index(cs) : G_model_index(va("@%s", saber->name));
}

// Jedi Outcast's stand-in for the player in its scenes: Kyle, by the NPC's type, on one of its maps (2026-12-20)
qboolean G_OutcastKyleType(const char* type)
{
	return level.is_outcast_map && type && (!Q_stricmp(type, "kyle") || !Q_stricmp(type, "kylejk2")) ? qtrue : qfalse;
}
qboolean NPC_OutcastGame(void);
#endif

qboolean NPC_ParseParms(const char* npc_name, gentity_t* npc)
{
	const char* value = NULL;
	const char* p = NULL;
	int n = 0;
	float f = 0.0f;
	char player_model[MAX_QPATH] = { 0 };
	char customSkin[MAX_QPATH] = { 0 };
#ifdef SP_GAME
	clientInfo_t* ci = &npc->client->clientInfo;
#endif
	renderInfo_t* ri = &npc->client->renderInfo;
	gNPCstats_t* stats = NULL;
	qboolean md3_model = qtrue;
	char surf_off[1024] = { 0 };
	char surf_on[1024] = { 0 };
	qboolean parsingPlayer = qfalse;
#ifndef SP_GAME
	vec3_t playerMins = { 0 };
	vec3_t playerMaxs = { 0 };
	int npcSaber1 = 0;
	int npcSaber2 = 0;

	VectorSet(playerMins, -15, -15, DEFAULT_MINS_2);
	VectorSet(playerMaxs, 15, 15, DEFAULT_MAXS_2);
#endif

	strcpy(customSkin, "default");
	if (!npc_name || !npc_name[0])
	{
		npc_name = "Player";
	}

	if (!npc->s.number && npc->client != NULL)
	{
		//player, only want certain data
		parsingPlayer = qtrue;
	}

	if (npc->NPC)
	{
		stats = &npc->NPC->stats;
		// fill in defaults
		stats->sex = SEX_MALE;

#ifdef SP_GAME
		if (is_outcast_map() || ((com_outcast && com_outcast->integer == 1) || (com_outcast && com_outcast->integer == 4))) //playing outcast
		{
			stats->aggression = 3;
			stats->earshot = 1024;
			stats->visrange = 1024;
		}
		else
		{
			stats->aggression = 5;
			stats->earshot = 2048;
			stats->visrange = 2048;
		}

		stats->aim = 5;
#else
		stats->aggression = 5;
		stats->aim = 5;
		stats->earshot = 2048;
#endif
		stats->evasion = 5;
		stats->hfov = 140;
		stats->intelligence = 5;
		stats->move = 5;
		stats->reactions = 5;
		stats->vfov = 120;

#ifdef SP_GAME
		if (npc->client->NPC_class == CLASS_KYLE || (is_outcast_map() || ((com_outcast && com_outcast->integer == 1) || (com_outcast && com_outcast->integer == 4))))
		{
			stats->vigilance = 0.2f;
		}
		else
		{
			stats->vigilance = 1.0f;
		}

		if (g_entities[ENTITYNUM_WORLD].max_health && stats->visrange > g_entities[ENTITYNUM_WORLD].max_health)
		{
			stats->visrange = g_entities[ENTITYNUM_WORLD].max_health;
		}
#else
		stats->vigilance = 0.1f;
		stats->visrange = 2048;
		if (NPC_OutcastGame())
		{
			// as SP on a Jedi Outcast map (NPC_stats.cpp, 2026-12-12): JKO's calmer NPCs - they hear and see half as
			// far and are less aggressive (an NPC file still sets its own)
			stats->aggression = 3;
			stats->earshot = 1024;
			stats->visrange = 1024;
			stats->vigilance = 0.2f;
		}
#endif
		stats->health = 0;

		stats->yawSpeed = 190;
		stats->walkSpeed = 90;
		stats->runSpeed = 300;
		stats->acceleration = 25; //Increase/descrease speed this much per frame (20fps)
	}
	else
	{
		stats = NULL;
	}

#ifdef SP_GAME
	Q_strncpyz(ci->name, npc_name, sizeof ci->name);

	npc->playerModel = -1;

	ri->headModelName[0] = 0;
	ri->torsoModelName[0] = 0;
	ri->legsModelName[0] = 0;
#else
	memset(surf_off, 0, sizeof surf_off);
	memset(surf_on, 0, sizeof surf_on);
#endif

	ri->headYawRangeLeft = 80;
	ri->headYawRangeRight = 80;
	ri->headPitchRangeUp = 45;
	ri->headPitchRangeDown = 45;
	ri->torsoYawRangeLeft = 60;
	ri->torsoYawRangeRight = 60;
	ri->torsoPitchRangeUp = 30;
	ri->torsoPitchRangeDown = 50;

	VectorCopy(playerMins, npc->SHR_mins);
	VectorCopy(playerMaxs, npc->SHR_maxs);
#ifdef SP_GAME
	npc->client->crouchheight = CROUCH_MAXS_2;
	npc->client->standheight = DEFAULT_MAXS_2;

	npc->client->moveType = MT_RUNJUMP;
#else
	npc->client->ps.crouchheight = CROUCH_MAXS_2;
	npc->client->ps.standheight = DEFAULT_MAXS_2;
#endif

	npc->client->dismemberProbHead = 100;
	npc->client->dismemberProbArms = 100;
	npc->client->dismemberProbHands = 100;
	npc->client->dismemberProbWaist = 100;
	npc->client->dismemberProbLegs = 100;

#ifdef SP_GAME
	npc->s.modelScale[0] = npc->s.modelScale[1] = npc->s.modelScale[2] = 1.0f;

	ri->customRGBA[0] = ri->customRGBA[1] = ri->customRGBA[2] = ri->customRGBA[3] = 0xFFu;
#else
	npc->client->ps.customRGBA[0] = 255;
	npc->client->ps.customRGBA[1] = 255;
	npc->client->ps.customRGBA[2] = 255;
	npc->client->ps.customRGBA[3] = 255;
#endif

	if (!Q_stricmp("random", npc_name))
	{
		//Randomly assemble an NPC
		NPC_BuildRandom();
	}
	else
	{
#ifdef SP_GAME
		char* patch = nullptr;
		const char* token = nullptr;
		p = NPCParms;
		COM_BeginParseSession();
#ifdef _WIN32
#pragma region(NPC Stats)
#endif
		// look for the right NPC
		while (p)
		{
			token = COM_ParseExt(&p, qtrue);
			if (token[0] == 0)
			{
				COM_EndParseSession();
				return qfalse;
			}

			if (!Q_stricmp(token, npc_name))
			{
				break;
			}

			SkipBracedSection(&p);
		}
		if (!p)
		{
			COM_EndParseSession();
			return qfalse;
		}

		if (G_ParseLiteral(&p, "{"))
		{
			COM_EndParseSession();
			return qfalse;
		}

		// SJE: whether this file names a second saber (a new first saber without one drops one left from before)
		bool parsed_saber2 = false;
		// SJE 2026-12-03: the force powers this file lists (see after the parse)
		int fp_listed = 0;
		// parse the NPC info block
		while (true)
		{
#else
		char session_name[MAX_QPATH + 17] = { 0 };
		char* patch = NULL;
		const char* token = NULL;
		int fp = 0;

		// look for the right NPC (in a mission SP's definition of it first)
		Com_sprintf(session_name, sizeof session_name, "NPC_ParseParms(%s)", npc_name);
		p = NPC_ParmsFor(npc_name);
		COM_BeginParseSession(session_name);
		if (!p)
		{
			return qfalse;
		}

		if (BG_ParseLiteral(&p, "{"))
		{
			return qfalse;
		}

		// parse the NPC info block
		while (1)
		{
#endif
			char sound[MAX_QPATH] = { 0 };
			token = COM_ParseExt(&p, qtrue);
			if (!token[0])
			{
#ifdef SP_GAME
				gi.Printf(S_COLOR_RED"ERROR: unexpected EOF while parsing '%s'\n", npc_name);
				COM_EndParseSession();
#else
				Com_Printf(S_COLOR_RED"ERROR: unexpected EOF while parsing '%s'\n", npc_name);
#endif
				return qfalse;
			}

			if (!Q_stricmp(token, "}"))
			{
				break;
			}
			//===MODEL PROPERTIES===========================================================
			// custom color
			if (!Q_stricmp(token, "customRGBA"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}

				if (!Q_stricmp(value, "random"))
				{
#ifdef SP_GAME
					ri->customRGBA[0] = Q_irand(0, 255);
					ri->customRGBA[1] = Q_irand(0, 255);
					ri->customRGBA[2] = Q_irand(0, 255);
					ri->customRGBA[3] = 255;
				}
				else if (!Q_stricmp(value, "random1"))
				{
					ri->customRGBA[3] = 255;
					switch (Q_irand(0, 5))
					{
					default:
					case 0:
						ri->customRGBA[0] = 127;
						ri->customRGBA[1] = 153;
						ri->customRGBA[2] = 255;
						break;
					case 1:
						ri->customRGBA[0] = 177;
						ri->customRGBA[1] = 29;
						ri->customRGBA[2] = 13;
						break;
					case 2:
						ri->customRGBA[0] = 47;
						ri->customRGBA[1] = 90;
						ri->customRGBA[2] = 40;
						break;
					case 3:
						ri->customRGBA[0] = 181;
						ri->customRGBA[1] = 207;
						ri->customRGBA[2] = 255;
						break;
					case 4:
						ri->customRGBA[0] = 138;
						ri->customRGBA[1] = 83;
						ri->customRGBA[2] = 0;
						break;
					case 5:
						ri->customRGBA[0] = 254;
						ri->customRGBA[1] = 199;
						ri->customRGBA[2] = 14;
#else
					npc->client->ps.customRGBA[0] = Q_irand(0, 255);
					npc->client->ps.customRGBA[1] = Q_irand(0, 255);
					npc->client->ps.customRGBA[2] = Q_irand(0, 255);
					npc->client->ps.customRGBA[3] = 255;
				}
				else if (!Q_stricmp(value, "random1"))
				{
					npc->client->ps.customRGBA[3] = 255;
					switch (Q_irand(0, 5))
					{
					default:
					case 0:
						npc->client->ps.customRGBA[0] = 127;
						npc->client->ps.customRGBA[1] = 153;
						npc->client->ps.customRGBA[2] = 255;
						break;
					case 1:
						npc->client->ps.customRGBA[0] = 177;
						npc->client->ps.customRGBA[1] = 29;
						npc->client->ps.customRGBA[2] = 13;
						break;
					case 2:
						npc->client->ps.customRGBA[0] = 47;
						npc->client->ps.customRGBA[1] = 90;
						npc->client->ps.customRGBA[2] = 40;
						break;
					case 3:
						npc->client->ps.customRGBA[0] = 181;
						npc->client->ps.customRGBA[1] = 207;
						npc->client->ps.customRGBA[2] = 255;
						break;
					case 4:
						npc->client->ps.customRGBA[0] = 138;
						npc->client->ps.customRGBA[1] = 83;
						npc->client->ps.customRGBA[2] = 0;
						break;
					case 5:
						npc->client->ps.customRGBA[0] = 254;
						npc->client->ps.customRGBA[1] = 199;
						npc->client->ps.customRGBA[2] = 14;
#endif
						break;
					}
				}
				else if (!Q_stricmp(value, "jedi_hf"))
				{
#ifdef SP_GAME
					ri->customRGBA[3] = 255;
#else
					npc->client->ps.customRGBA[3] = 255;
#endif
					switch (Q_irand(0, 7))
					{
					default:
					case 0: //red1
#ifdef SP_GAME
						ri->customRGBA[0] = 165;
						ri->customRGBA[1] = 48;
						ri->customRGBA[2] = 21;
						break;
					case 1: //yellow1
						ri->customRGBA[0] = 254;
						ri->customRGBA[1] = 230;
						ri->customRGBA[2] = 132;
						break;
					case 2: //bluegray
						ri->customRGBA[0] = 181;
						ri->customRGBA[1] = 207;
						ri->customRGBA[2] = 255;
						break;
					case 3: //pink
						ri->customRGBA[0] = 233;
						ri->customRGBA[1] = 183;
						ri->customRGBA[2] = 208;
						break;
					case 4: //lt blue
						ri->customRGBA[0] = 161;
						ri->customRGBA[1] = 226;
						ri->customRGBA[2] = 240;
						break;
					case 5: //blue
						ri->customRGBA[0] = 101;
						ri->customRGBA[1] = 159;
						ri->customRGBA[2] = 255;
						break;
					case 6: //orange
						ri->customRGBA[0] = 255;
						ri->customRGBA[1] = 157;
						ri->customRGBA[2] = 114;
						break;
					case 7: //violet
						ri->customRGBA[0] = 216;
						ri->customRGBA[1] = 160;
						ri->customRGBA[2] = 255;
#else
						npc->client->ps.customRGBA[0] = 165;
						npc->client->ps.customRGBA[1] = 48;
						npc->client->ps.customRGBA[2] = 21;
						break;
					case 1: //yellow1
						npc->client->ps.customRGBA[0] = 254;
						npc->client->ps.customRGBA[1] = 230;
						npc->client->ps.customRGBA[2] = 132;
						break;
					case 2: //bluegray
						npc->client->ps.customRGBA[0] = 181;
						npc->client->ps.customRGBA[1] = 207;
						npc->client->ps.customRGBA[2] = 255;
						break;
					case 3: //pink
						npc->client->ps.customRGBA[0] = 233;
						npc->client->ps.customRGBA[1] = 183;
						npc->client->ps.customRGBA[2] = 208;
						break;
					case 4: //lt blue
						npc->client->ps.customRGBA[0] = 161;
						npc->client->ps.customRGBA[1] = 226;
						npc->client->ps.customRGBA[2] = 240;
						break;
					case 5: //blue
						npc->client->ps.customRGBA[0] = 101;
						npc->client->ps.customRGBA[1] = 159;
						npc->client->ps.customRGBA[2] = 255;
						break;
					case 6: //orange
						npc->client->ps.customRGBA[0] = 255;
						npc->client->ps.customRGBA[1] = 157;
						npc->client->ps.customRGBA[2] = 114;
						break;
					case 7: //violet
						npc->client->ps.customRGBA[0] = 216;
						npc->client->ps.customRGBA[1] = 160;
						npc->client->ps.customRGBA[2] = 255;
#endif
						break;
					}
				}
				else if (!Q_stricmp(value, "jedi_hm"))
				{
#ifdef SP_GAME
					ri->customRGBA[3] = 255;
#else
					npc->client->ps.customRGBA[3] = 255;
#endif
					switch (Q_irand(0, 7))
					{
					default:
					case 0: //yellow
#ifdef SP_GAME
						ri->customRGBA[0] = 252;
						ri->customRGBA[1] = 243;
						ri->customRGBA[2] = 180;
						break;
					case 1: //blue
						ri->customRGBA[0] = 69;
						ri->customRGBA[1] = 109;
						ri->customRGBA[2] = 255;
						break;
					case 2: //gold
						ri->customRGBA[0] = 254;
						ri->customRGBA[1] = 197;
						ri->customRGBA[2] = 73;
						break;
					case 3: //orange
						ri->customRGBA[0] = 178;
						ri->customRGBA[1] = 78;
						ri->customRGBA[2] = 18;
						break;
					case 4: //bluegreen
						ri->customRGBA[0] = 112;
						ri->customRGBA[1] = 153;
						ri->customRGBA[2] = 161;
						break;
					case 5: //blue2
						ri->customRGBA[0] = 123;
						ri->customRGBA[1] = 182;
						ri->customRGBA[2] = 255;
						break;
					case 6: //green2
						ri->customRGBA[0] = 0;
						ri->customRGBA[1] = 88;
						ri->customRGBA[2] = 105;
						break;
					case 7: //violet
						ri->customRGBA[0] = 138;
						ri->customRGBA[1] = 0;
						ri->customRGBA[2] = 0;
#else
						npc->client->ps.customRGBA[0] = 252;
						npc->client->ps.customRGBA[1] = 243;
						npc->client->ps.customRGBA[2] = 180;
						break;
					case 1: //blue
						npc->client->ps.customRGBA[0] = 69;
						npc->client->ps.customRGBA[1] = 109;
						npc->client->ps.customRGBA[2] = 255;
						break;
					case 2: //gold
						npc->client->ps.customRGBA[0] = 254;
						npc->client->ps.customRGBA[1] = 197;
						npc->client->ps.customRGBA[2] = 73;
						break;
					case 3: //orange
						npc->client->ps.customRGBA[0] = 178;
						npc->client->ps.customRGBA[1] = 78;
						npc->client->ps.customRGBA[2] = 18;
						break;
					case 4: //bluegreen
						npc->client->ps.customRGBA[0] = 112;
						npc->client->ps.customRGBA[1] = 153;
						npc->client->ps.customRGBA[2] = 161;
						break;
					case 5: //blue2
						npc->client->ps.customRGBA[0] = 123;
						npc->client->ps.customRGBA[1] = 182;
						npc->client->ps.customRGBA[2] = 255;
						break;
					case 6: //green2
						npc->client->ps.customRGBA[0] = 0;
						npc->client->ps.customRGBA[1] = 88;
						npc->client->ps.customRGBA[2] = 105;
						break;
					case 7: //violet
						npc->client->ps.customRGBA[0] = 138;
						npc->client->ps.customRGBA[1] = 0;
						npc->client->ps.customRGBA[2] = 0;
#endif
						break;
					}
				}
				else if (!Q_stricmp(value, "jedi_kdm"))
				{
#ifdef SP_GAME
					ri->customRGBA[3] = 255;
#else
					npc->client->ps.customRGBA[3] = 255;
#endif
					switch (Q_irand(0, 8))
					{
					default:
					case 0: //blue
#ifdef SP_GAME
						ri->customRGBA[0] = 85;
						ri->customRGBA[1] = 120;
						ri->customRGBA[2] = 255;
						break;
					case 1: //violet
						ri->customRGBA[0] = 173;
						ri->customRGBA[1] = 142;
						ri->customRGBA[2] = 219;
						break;
					case 2: //brown1
						ri->customRGBA[0] = 254;
						ri->customRGBA[1] = 197;
						ri->customRGBA[2] = 73;
						break;
					case 3: //orange
						ri->customRGBA[0] = 138;
						ri->customRGBA[1] = 83;
						ri->customRGBA[2] = 0;
						break;
					case 4: //gold
						ri->customRGBA[0] = 254;
						ri->customRGBA[1] = 199;
						ri->customRGBA[2] = 14;
						break;
					case 5: //blue2
						ri->customRGBA[0] = 68;
						ri->customRGBA[1] = 194;
						ri->customRGBA[2] = 217;
						break;
					case 6: //red1
						ri->customRGBA[0] = 170;
						ri->customRGBA[1] = 3;
						ri->customRGBA[2] = 30;
						break;
					case 7: //yellow1
						ri->customRGBA[0] = 225;
						ri->customRGBA[1] = 226;
						ri->customRGBA[2] = 144;
						break;
					case 8: //violet2
						ri->customRGBA[0] = 167;
						ri->customRGBA[1] = 202;
						ri->customRGBA[2] = 255;
#else
						npc->client->ps.customRGBA[0] = 85;
						npc->client->ps.customRGBA[1] = 120;
						npc->client->ps.customRGBA[2] = 255;
						break;
					case 1: //violet
						npc->client->ps.customRGBA[0] = 173;
						npc->client->ps.customRGBA[1] = 142;
						npc->client->ps.customRGBA[2] = 219;
						break;
					case 2: //brown1
						npc->client->ps.customRGBA[0] = 254;
						npc->client->ps.customRGBA[1] = 197;
						npc->client->ps.customRGBA[2] = 73;
						break;
					case 3: //orange
						npc->client->ps.customRGBA[0] = 138;
						npc->client->ps.customRGBA[1] = 83;
						npc->client->ps.customRGBA[2] = 0;
						break;
					case 4: //gold
						npc->client->ps.customRGBA[0] = 254;
						npc->client->ps.customRGBA[1] = 199;
						npc->client->ps.customRGBA[2] = 14;
						break;
					case 5: //blue2
						npc->client->ps.customRGBA[0] = 68;
						npc->client->ps.customRGBA[1] = 194;
						npc->client->ps.customRGBA[2] = 217;
						break;
					case 6: //red1
						npc->client->ps.customRGBA[0] = 170;
						npc->client->ps.customRGBA[1] = 3;
						npc->client->ps.customRGBA[2] = 30;
						break;
					case 7: //yellow1
						npc->client->ps.customRGBA[0] = 225;
						npc->client->ps.customRGBA[1] = 226;
						npc->client->ps.customRGBA[2] = 144;
						break;
					case 8: //violet2
						npc->client->ps.customRGBA[0] = 167;
						npc->client->ps.customRGBA[1] = 202;
						npc->client->ps.customRGBA[2] = 255;
#endif
						break;
					}
				}
				else if (!Q_stricmp(value, "jedi_rm"))
				{
#ifdef SP_GAME
					ri->customRGBA[3] = 255;
#else
					npc->client->ps.customRGBA[3] = 255;
#endif
					switch (Q_irand(0, 8))
					{
					default:
					case 0: //blue
#ifdef SP_GAME
						ri->customRGBA[0] = 127;
						ri->customRGBA[1] = 153;
						ri->customRGBA[2] = 255;
						break;
					case 1: //green1
						ri->customRGBA[0] = 208;
						ri->customRGBA[1] = 249;
						ri->customRGBA[2] = 85;
						break;
					case 2: //blue2
						ri->customRGBA[0] = 181;
						ri->customRGBA[1] = 207;
						ri->customRGBA[2] = 255;
						break;
					case 3: //gold
						ri->customRGBA[0] = 138;
						ri->customRGBA[1] = 83;
						ri->customRGBA[2] = 0;
						break;
					case 4: //gold
						ri->customRGBA[0] = 224;
						ri->customRGBA[1] = 171;
						ri->customRGBA[2] = 44;
						break;
					case 5: //green2
						ri->customRGBA[0] = 49;
						ri->customRGBA[1] = 155;
						ri->customRGBA[2] = 131;
						break;
					case 6: //red1
						ri->customRGBA[0] = 163;
						ri->customRGBA[1] = 79;
						ri->customRGBA[2] = 17;
						break;
					case 7: //violet2
						ri->customRGBA[0] = 148;
						ri->customRGBA[1] = 104;
						ri->customRGBA[2] = 228;
						break;
					case 8: //green3
						ri->customRGBA[0] = 138;
						ri->customRGBA[1] = 136;
						ri->customRGBA[2] = 0;
#else
						npc->client->ps.customRGBA[0] = 127;
						npc->client->ps.customRGBA[1] = 153;
						npc->client->ps.customRGBA[2] = 255;
						break;
					case 1: //green1
						npc->client->ps.customRGBA[0] = 208;
						npc->client->ps.customRGBA[1] = 249;
						npc->client->ps.customRGBA[2] = 85;
						break;
					case 2: //blue2
						npc->client->ps.customRGBA[0] = 181;
						npc->client->ps.customRGBA[1] = 207;
						npc->client->ps.customRGBA[2] = 255;
						break;
					case 3: //gold
						npc->client->ps.customRGBA[0] = 138;
						npc->client->ps.customRGBA[1] = 83;
						npc->client->ps.customRGBA[2] = 0;
						break;
					case 4: //gold
						npc->client->ps.customRGBA[0] = 224;
						npc->client->ps.customRGBA[1] = 171;
						npc->client->ps.customRGBA[2] = 44;
						break;
					case 5: //green2
						npc->client->ps.customRGBA[0] = 49;
						npc->client->ps.customRGBA[1] = 155;
						npc->client->ps.customRGBA[2] = 131;
						break;
					case 6: //red1
						npc->client->ps.customRGBA[0] = 163;
						npc->client->ps.customRGBA[1] = 79;
						npc->client->ps.customRGBA[2] = 17;
						break;
					case 7: //violet2
						npc->client->ps.customRGBA[0] = 148;
						npc->client->ps.customRGBA[1] = 104;
						npc->client->ps.customRGBA[2] = 228;
						break;
					case 8: //green3
						npc->client->ps.customRGBA[0] = 138;
						npc->client->ps.customRGBA[1] = 136;
						npc->client->ps.customRGBA[2] = 0;
#endif
						break;
					}
				}
				else if (!Q_stricmp(value, "jedi_tf"))
				{
#ifdef SP_GAME
					ri->customRGBA[3] = 255;
#else
					npc->client->ps.customRGBA[3] = 255;
#endif
					switch (Q_irand(0, 5))
					{
					default:
					case 0: //green1
#ifdef SP_GAME
						ri->customRGBA[0] = 255;
						ri->customRGBA[1] = 235;
						ri->customRGBA[2] = 100;
						break;
					case 1: //blue1
						ri->customRGBA[0] = 62;
						ri->customRGBA[1] = 155;
						ri->customRGBA[2] = 255;
						break;
					case 2: //red1
						ri->customRGBA[0] = 255;
						ri->customRGBA[1] = 110;
						ri->customRGBA[2] = 120;
						break;
					case 3: //purple
						ri->customRGBA[0] = 180;
						ri->customRGBA[1] = 150;
						ri->customRGBA[2] = 255;
						break;
					case 4: //flesh
						ri->customRGBA[0] = 255;
						ri->customRGBA[1] = 200;
						ri->customRGBA[2] = 212;
						break;
					case 5: //base
						ri->customRGBA[0] = 255;
						ri->customRGBA[1] = 255;
						ri->customRGBA[2] = 255;
#else
						npc->client->ps.customRGBA[0] = 255;
						npc->client->ps.customRGBA[1] = 235;
						npc->client->ps.customRGBA[2] = 100;
						break;
					case 1: //blue1
						npc->client->ps.customRGBA[0] = 62;
						npc->client->ps.customRGBA[1] = 155;
						npc->client->ps.customRGBA[2] = 255;
						break;
					case 2: //red1
						npc->client->ps.customRGBA[0] = 255;
						npc->client->ps.customRGBA[1] = 110;
						npc->client->ps.customRGBA[2] = 120;
						break;
					case 3: //purple
						npc->client->ps.customRGBA[0] = 180;
						npc->client->ps.customRGBA[1] = 150;
						npc->client->ps.customRGBA[2] = 255;
						break;
					case 4: //flesh
						npc->client->ps.customRGBA[0] = 255;
						npc->client->ps.customRGBA[1] = 200;
						npc->client->ps.customRGBA[2] = 212;
						break;
					case 5: //base
						npc->client->ps.customRGBA[0] = 255;
						npc->client->ps.customRGBA[1] = 255;
						npc->client->ps.customRGBA[2] = 255;
#endif
						break;
					}
				}
				else if (!Q_stricmp(value, "jedi_zf"))
				{
#ifdef SP_GAME
					ri->customRGBA[3] = 255;
#else
					npc->client->ps.customRGBA[3] = 255;
#endif
					switch (Q_irand(0, 7))
					{
					default:
					case 0: //red1
#ifdef SP_GAME
						ri->customRGBA[0] = 204;
						ri->customRGBA[1] = 19;
						ri->customRGBA[2] = 21;
						break;
					case 1: //orange1
						ri->customRGBA[0] = 255;
						ri->customRGBA[1] = 107;
						ri->customRGBA[2] = 40;
						break;
					case 2: //pink1
						ri->customRGBA[0] = 255;
						ri->customRGBA[1] = 148;
						ri->customRGBA[2] = 155;
						break;
					case 3: //gold
						ri->customRGBA[0] = 255;
						ri->customRGBA[1] = 164;
						ri->customRGBA[2] = 59;
						break;
					case 4: //violet1
						ri->customRGBA[0] = 216;
						ri->customRGBA[1] = 160;
						ri->customRGBA[2] = 255;
						break;
					case 5: //blue1
						ri->customRGBA[0] = 101;
						ri->customRGBA[1] = 159;
						ri->customRGBA[2] = 255;
						break;
					case 6: //blue2
						ri->customRGBA[0] = 161;
						ri->customRGBA[1] = 226;
						ri->customRGBA[2] = 240;
						break;
					case 7: //blue3
						ri->customRGBA[0] = 37;
						ri->customRGBA[1] = 155;
						ri->customRGBA[2] = 181;
						break;
					}
				}
				else
				{
					ri->customRGBA[0] = atoi(value);

					if (COM_ParseInt(&p, &n))
					{
						continue;
					}
					ri->customRGBA[1] = n;

					if (COM_ParseInt(&p, &n))
					{
						continue;
					}
					ri->customRGBA[2] = n;

					if (COM_ParseInt(&p, &n))
					{
						continue;
					}
					ri->customRGBA[3] = n;
#else
						npc->client->ps.customRGBA[0] = 204;
						npc->client->ps.customRGBA[1] = 19;
						npc->client->ps.customRGBA[2] = 21;
						break;
					case 1: //orange1
						npc->client->ps.customRGBA[0] = 255;
						npc->client->ps.customRGBA[1] = 107;
						npc->client->ps.customRGBA[2] = 40;
						break;
					case 2: //pink1
						npc->client->ps.customRGBA[0] = 255;
						npc->client->ps.customRGBA[1] = 148;
						npc->client->ps.customRGBA[2] = 155;
						break;
					case 3: //gold
						npc->client->ps.customRGBA[0] = 255;
						npc->client->ps.customRGBA[1] = 164;
						npc->client->ps.customRGBA[2] = 59;
						break;
					case 4: //violet1
						npc->client->ps.customRGBA[0] = 216;
						npc->client->ps.customRGBA[1] = 160;
						npc->client->ps.customRGBA[2] = 255;
						break;
					case 5: //blue1
						npc->client->ps.customRGBA[0] = 101;
						npc->client->ps.customRGBA[1] = 159;
						npc->client->ps.customRGBA[2] = 255;
						break;
					case 6: //blue2
						npc->client->ps.customRGBA[0] = 161;
						npc->client->ps.customRGBA[1] = 226;
						npc->client->ps.customRGBA[2] = 240;
						break;
					case 7: //blue3
						npc->client->ps.customRGBA[0] = 37;
						npc->client->ps.customRGBA[1] = 155;
						npc->client->ps.customRGBA[2] = 181;
						break;
					}
				}
				else
				{
					npc->client->ps.customRGBA[0] = atoi(value);

					if (COM_ParseInt(&p, &n))
					{
						continue;
					}
					npc->client->ps.customRGBA[1] = n;

					if (COM_ParseInt(&p, &n))
					{
						continue;
					}
					npc->client->ps.customRGBA[2] = n;

					if (COM_ParseInt(&p, &n))
					{
						continue;
					}
					npc->client->ps.customRGBA[3] = n;
#endif
				}
				continue;
			}

			// headmodel
			if (!Q_stricmp(token, "headmodel"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}

				if (!Q_stricmp("none", value))
				{
#ifdef SP_GAME
					ri->headModelName[0] = '\0';
#endif
					//Zero the head clamp range so the torso & legs don't lag behind
					ri->headYawRangeLeft =
						ri->headYawRangeRight =
						ri->headPitchRangeUp =
						ri->headPitchRangeDown = 0;
				}
#ifdef SP_GAME
				else
				{
					Q_strncpyz(ri->headModelName, value, sizeof ri->headModelName);
				}
#endif
				continue;
			}

			// torsomodel
			if (!Q_stricmp(token, "torsomodel"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}

				if (!Q_stricmp("none", value))
				{
#ifdef SP_GAME
					ri->torsoModelName[0] = '\0';
#endif
					//Zero the torso clamp range so the legs don't lag behind
					ri->torsoYawRangeLeft =
						ri->torsoYawRangeRight =
						ri->torsoPitchRangeUp =
						ri->torsoPitchRangeDown = 0;
				}
#ifdef SP_GAME
				else
				{
					Q_strncpyz(ri->torsoModelName, value, sizeof ri->torsoModelName);
				}
#endif
				continue;
			}

			// legsmodel
			if (!Q_stricmp(token, "legsmodel"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
#ifdef SP_GAME
				Q_strncpyz(ri->legsModelName, value, sizeof ri->legsModelName);
				//Need to do this here to get the right index
				ci->animFileIndex = G_ParseAnimFileSet(ri->legsModelName);
#else
				//md3 models use their legsmodel as their player model
				Q_strncpyz(player_model, value, sizeof player_model);
#endif
				continue;
			}

			// playerModel
			if (!Q_stricmp(token, "playerModel"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				Q_strncpyz(player_model, value, sizeof player_model);
				md3_model = qfalse;
				continue;
			}

			// customSkin
			if (!Q_stricmp(token, "customSkin"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				Q_strncpyz(customSkin, value, sizeof customSkin);
				continue;
			}

			// surfOff
			if (!Q_stricmp(token, "surfOff"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				if (surf_off[0])
				{
					Q_strcat(surf_off, sizeof surf_off, ",");
					Q_strcat(surf_off, sizeof surf_off, value);
				}
				else
				{
					Q_strncpyz(surf_off, value, sizeof surf_off);
				}
				continue;
			}

			// surfOn
			if (!Q_stricmp(token, "surfOn"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				if (surf_on[0])
				{
					Q_strcat(surf_on, sizeof surf_on, ",");
					Q_strcat(surf_on, sizeof surf_on, value);
				}
				else
				{
					Q_strncpyz(surf_on, value, sizeof surf_on);
				}
				continue;
			}

			//headYawRangeLeft
			if (!Q_stricmp(token, "headYawRangeLeft"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
#ifdef SP_GAME
					gi.Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
#else
					Com_Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
#endif
					continue;
				}
				ri->headYawRangeLeft = n;
				continue;
			}

			//headYawRangeRight
			if (!Q_stricmp(token, "headYawRangeRight"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
#ifdef SP_GAME
					gi.Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
#else
					Com_Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
#endif
					continue;
				}
				ri->headYawRangeRight = n;
				continue;
			}

			//headPitchRangeUp
			if (!Q_stricmp(token, "headPitchRangeUp"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
#ifdef SP_GAME
					gi.Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
#else
					Com_Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
#endif
					continue;
				}
				ri->headPitchRangeUp = n;
				continue;
			}

			//headPitchRangeDown
			if (!Q_stricmp(token, "headPitchRangeDown"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
#ifdef SP_GAME
					gi.Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
#else
					Com_Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
#endif
					continue;
				}
				ri->headPitchRangeDown = n;
				continue;
			}

			//torsoYawRangeLeft
			if (!Q_stricmp(token, "torsoYawRangeLeft"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
#ifdef SP_GAME
					gi.Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
#else
					Com_Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
#endif
					continue;
				}
				ri->torsoYawRangeLeft = n;
				continue;
			}

			//torsoYawRangeRight
			if (!Q_stricmp(token, "torsoYawRangeRight"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
#ifdef SP_GAME
					gi.Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
#else
					Com_Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
#endif
					continue;
				}
				ri->torsoYawRangeRight = n;
				continue;
			}

			//torsoPitchRangeUp
			if (!Q_stricmp(token, "torsoPitchRangeUp"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
#ifdef SP_GAME
					gi.Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
#else
					Com_Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
#endif
					continue;
				}
				ri->torsoPitchRangeUp = n;
				continue;
			}

			//torsoPitchRangeDown
			if (!Q_stricmp(token, "torsoPitchRangeDown"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
#ifdef SP_GAME
					gi.Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
#else
					Com_Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
#endif
					continue;
				}
				ri->torsoPitchRangeDown = n;
				continue;
			}

			// Uniform XYZ scale
			if (!Q_stricmp(token, "scale"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
#ifdef SP_GAME
					gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				if (n != 100)
				{
					npc->s.modelScale[0] = npc->s.modelScale[1] = npc->s.modelScale[2] = n / 100.0f;
#else
					Com_Printf("bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				if (n != 100)
				{
					npc->client->ps.iModelScale = BG_ModelScaleToNet(n); //so the client knows

					// (n 0: no size, as before; else the size the client draws, 2026-12-22)
					npc->modelScale[0] = npc->modelScale[1] = npc->modelScale[2] = n ? BG_ModelScale(npc->client->ps.iModelScale) : 0.0f;
#endif
				}
				continue;
			}

			//X scale
			if (!Q_stricmp(token, "scaleX"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
#ifdef SP_GAME
					gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				if (n != 100)
				{
					npc->s.modelScale[0] = n / 100.0f;
#else
					Com_Printf("bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				if (n != 100)
				{
					Com_Printf("MP doesn't support xyz scaling, use 'scale'.\n");
#endif
					//NPC->s.modelScale[0] = n/100.0f;
				}
				continue;
			}

			//Y scale
			if (!Q_stricmp(token, "scaleY"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
#ifdef SP_GAME
					gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				if (n != 100)
				{
					npc->s.modelScale[1] = n / 100.0f;
#else
					Com_Printf("bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				if (n != 100)
				{
					Com_Printf("MP doesn't support xyz scaling, use 'scale'.\n");
#endif
					//NPC->s.modelScale[1] = n/100.0f;
				}
				continue;
			}

			//Z scale
			if (!Q_stricmp(token, "scaleZ"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
#ifdef SP_GAME
					gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				if (n != 100)
				{
					npc->s.modelScale[2] = n / 100.0f;
#else
					Com_Printf("bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				if (n != 100)
				{
					Com_Printf("MP doesn't support xyz scaling, use 'scale'.\n");
#endif
					//	NPC->s.modelScale[2] = n/100.0f;
				}
				continue;
			}

			//===AI STATS=====================================================================
			if (!parsingPlayer)
			{
				// aggression
				if (!Q_stricmp(token, "aggression"))
				{
					if (COM_ParseInt(&p, &n))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (n < 1 || n > 5)
					{
#ifdef SP_GAME
						gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
#else
						Com_Printf("bad %s in NPC '%s'\n", token, npc_name);
#endif
						continue;
					}
					if (npc->NPC)
					{
						stats->aggression = n;
					}
					continue;
				}

				// aim
				if (!Q_stricmp(token, "aim"))
				{
					if (COM_ParseInt(&p, &n))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (n < 1 || n > 5)
					{
#ifdef SP_GAME
						gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
#else
						Com_Printf("bad %s in NPC '%s'\n", token, npc_name);
#endif
						continue;
					}
					if (npc->NPC)
					{
						stats->aim = n;
					}
					continue;
				}

				// earshot
				if (!Q_stricmp(token, "earshot"))
				{
					if (COM_ParseFloat(&p, &f))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (f < 0.0f)
					{
#ifdef SP_GAME
						gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
#else
						Com_Printf("bad %s in NPC '%s'\n", token, npc_name);
#endif
						continue;
					}
					if (npc->NPC)
					{
						stats->earshot = f;
					}
					continue;
				}

				// evasion
				if (!Q_stricmp(token, "evasion"))
				{
					if (COM_ParseInt(&p, &n))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (n < 1 || n > 5)
					{
#ifdef SP_GAME
						gi.Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
#else
						Com_Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
#endif
						continue;
					}
					if (npc->NPC)
					{
						stats->evasion = n;
					}
					continue;
				}

				// hfov
				if (!Q_stricmp(token, "hfov"))
				{
					if (COM_ParseInt(&p, &n))
					{
						SkipRestOfLine(&p);
						continue;
					}
#ifdef SP_GAME
					if (n < 1 || n > 180)
					{
						gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
#else
					if (n < 30 || n > 180)
					{
						Com_Printf("bad %s in NPC '%s'\n", token, npc_name);
#endif
						continue;
					}
					if (npc->NPC)
					{
						stats->hfov = n; // / 2;	//FIXME: Why was this being done?!
					}
					continue;
				}

				// intelligence
				if (!Q_stricmp(token, "intelligence"))
				{
					if (COM_ParseInt(&p, &n))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (n < 1 || n > 5)
					{
#ifdef SP_GAME
						gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
#else
						Com_Printf("bad %s in NPC '%s'\n", token, npc_name);
#endif
						continue;
					}
					if (npc->NPC)
					{
						stats->intelligence = n;
					}
					continue;
				}

				// move
				if (!Q_stricmp(token, "move"))
				{
					if (COM_ParseInt(&p, &n))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (n < 1 || n > 5)
					{
#ifdef SP_GAME
						gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
#else
						Com_Printf("bad %s in NPC '%s'\n", token, npc_name);
#endif
						continue;
					}
					if (npc->NPC)
					{
						stats->move = n;
					}
					continue;
				}

				// reactions
				if (!Q_stricmp(token, "reactions"))
				{
					if (COM_ParseInt(&p, &n))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (n < 1 || n > 5)
					{
#ifdef SP_GAME
						gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
#else
						Com_Printf("bad %s in NPC '%s'\n", token, npc_name);
#endif
						continue;
					}
					if (npc->NPC)
					{
						stats->reactions = n;
					}
					continue;
				}

				// shootDistance
				if (!Q_stricmp(token, "shootDistance"))
				{
					if (COM_ParseFloat(&p, &f))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (f < 0.0f)
					{
#ifdef SP_GAME
						gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
#else
						Com_Printf("bad %s in NPC '%s'\n", token, npc_name);
#endif
						continue;
					}
					if (npc->NPC)
					{
						stats->shootDistance = f;
					}
					continue;
				}

				// vfov
				if (!Q_stricmp(token, "vfov"))
				{
					if (COM_ParseInt(&p, &n))
					{
						SkipRestOfLine(&p);
						continue;
					}
#ifdef SP_GAME
					if (n < 2 || n > 360)
					{
						gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
#else
					if (n < 30 || n > 180)
					{
						Com_Printf("bad %s in NPC '%s'\n", token, npc_name);
#endif
						continue;
					}
					if (npc->NPC)
					{
						stats->vfov = n / 2;
					}
					continue;
				}

				// vigilance
				if (!Q_stricmp(token, "vigilance"))
				{
					if (COM_ParseFloat(&p, &f))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (f < 0.0f)
					{
#ifdef SP_GAME
						gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
#else
						Com_Printf("bad %s in NPC '%s'\n", token, npc_name);
#endif
						continue;
					}
					if (npc->NPC)
					{
						stats->vigilance = f;
					}
					continue;
				}

				// visrange
				if (!Q_stricmp(token, "visrange"))
				{
					if (COM_ParseFloat(&p, &f))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (f < 0.0f)
					{
#ifdef SP_GAME
						gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
#else
						Com_Printf("bad %s in NPC '%s'\n", token, npc_name);
#endif
						continue;
					}
					if (npc->NPC)
					{
						stats->visrange = f;
#ifdef SP_GAME
						if (g_entities[ENTITYNUM_WORLD].max_health && stats->visrange > g_entities[ENTITYNUM_WORLD].
							max_health)
						{
							stats->visrange = g_entities[ENTITYNUM_WORLD].max_health;
						}
#endif
					}
					continue;
				}

				// rank
				if (!Q_stricmp(token, "rank"))
				{
					if (COM_ParseString(&p, &value))
					{
						continue;
					}
					if (npc->NPC)
					{
						npc->NPC->rank = TranslateRankName(value);
					}
					continue;
				}
			}

			// health
			if (!Q_stricmp(token, "health"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
#ifdef SP_GAME
					gi.Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
#else
					Com_Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
#endif
					continue;
				}
				if (npc->NPC)
				{
					stats->health = n;
				}
				else if (parsingPlayer)
				{
#ifdef SP_GAME
					npc->client->ps.stats[STAT_MAX_HEALTH] = npc->client->pers.maxHealth = npc->max_health = n;

					player->health = Com_Clampi(1, player->client->ps.stats[STAT_MAX_HEALTH], n);

					player->client->ps.stats[STAT_ARMOR] = n;
#else
					npc->client->ps.stats[STAT_MAX_HEALTH] = npc->client->pers.maxHealth = n;
#endif
				}
				continue;
			}

			// fullName
			if (!Q_stricmp(token, "fullName"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				npc->fullName = G_NewString(value);
				continue;
			}

			// playerTeam
#ifdef SP_GAME
			if (!Q_stricmp(token, "playerTeam") && (npc != player || npc == player && g_allowAlignmentChange->integer))
			{
#else
			if (!Q_stricmp(token, "playerTeam"))
			{
				char tk[4096] = { 0 }; //rww - hackilicious!
#endif
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
#ifdef SP_GAME
				npc->client->playerTeam = static_cast<team_t>(GetIDForString(TeamTable, value));
				continue;
			}

			// enemyTeam
			if (!Q_stricmp(token, "enemyTeam") && (npc != player || npc == player && g_allowAlignmentChange->integer))
			{
#else
				Com_sprintf(tk, sizeof tk, "NPC%s", token);
				npc->client->playerTeam = npc->s.teamowner = (team_t)GetIDForString(TeamTable, tk);
				continue;
			}

			// enemyTeam
			if (!Q_stricmp(token, "enemyTeam"))
			{
				char tk[4096] = { 0 }; //rww - hackilicious!
#endif
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
#ifdef SP_GAME
				npc->client->enemyTeam = static_cast<team_t>(GetIDForString(TeamTable, value));
#else
				Com_sprintf(tk, sizeof tk, "NPC%s", token);
				npc->client->enemyTeam = (npcteam_t)GetIDForString(TeamTable, tk);
#endif
				continue;
			}

			// class
			if (!Q_stricmp(token, "class"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
#ifdef SP_GAME
				npc->client->NPC_class = static_cast<class_t>(GetIDForString(ClassTable, value));
#else
				npc->client->NPC_class = (class_t)GetIDForString(ClassTable, value);
				if ((int)npc->client->NPC_class < 0)
				{
					// a class MP does not know (an SP name, or a model name as SP's nulldriver.npc "class kyle"): no class, not
					// -1 - that indexes the class tables out of range (2026-12-12)
					if (developer.integer)
					{
						Com_Printf(S_COLOR_YELLOW "NPC %s: unknown class %s, using CLASS_NONE\n", npc_name, value);
					}
					npc->client->NPC_class = CLASS_NONE;
				}
				npc->s.NPC_class = npc->client->NPC_class;
#endif

				// No md3's for vehicles.
				if (npc->client->NPC_class == CLASS_VEHICLE)
				{
					if (!npc->m_pVehicle)
					{
						//you didn't spawn this guy right!
						Com_Printf(
							S_COLOR_RED
							"ERROR: Tried to spawn a vehicle NPC (%s) without using NPC_Vehicle or 'NPC spawn vehicle <vehiclename>'!!!  Bad, bad, bad!  Shame on you!\n",
							npc_name);
#ifdef SP_GAME
						COM_EndParseSession();
#endif
						return qfalse;
					}
					md3_model = qfalse;
				}

				continue;
			}

			// dismemberment probability for head
			if (!Q_stricmp(token, "dismemberProbHead"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
#ifdef SP_GAME
					gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				if (npc->NPC)
				{
					npc->client->dismemberProbHead = n;
#else
					Com_Printf("bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				if (npc->NPC)
				{
#endif
					//	NPC->client->dismemberProbHead = n;
					//rwwFIXMEFIXME: support for this?
				}
				continue;
			}

			// dismemberment probability for arms
			if (!Q_stricmp(token, "dismemberProbArms"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
#ifdef SP_GAME
					gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				if (npc->NPC)
				{
					npc->client->dismemberProbArms = n;
#else
					Com_Printf("bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				if (npc->NPC)
				{
#endif
					//	NPC->client->dismemberProbArms = n;
				}
				continue;
			}

			// dismemberment probability for hands
			if (!Q_stricmp(token, "dismemberProbHands"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
#ifdef SP_GAME
					gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				if (npc->NPC)
				{
					npc->client->dismemberProbHands = n;
#else
					Com_Printf("bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				if (npc->NPC)
				{
#endif
					//	NPC->client->dismemberProbHands = n;
				}
				continue;
			}

			// dismemberment probability for waist
			if (!Q_stricmp(token, "dismemberProbWaist"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
#ifdef SP_GAME
					gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				if (npc->NPC)
				{
					npc->client->dismemberProbWaist = n;
#else
					Com_Printf("bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				if (npc->NPC)
				{
#endif
					//	NPC->client->dismemberProbWaist = n;
				}
				continue;
			}

			// dismemberment probability for legs
			if (!Q_stricmp(token, "dismemberProbLegs"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (n < 0)
				{
#ifdef SP_GAME
					gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				if (npc->NPC)
				{
					npc->client->dismemberProbLegs = n;
#else
					Com_Printf("bad %s in NPC '%s'\n", token, npc_name);
					continue;
				}
				if (npc->NPC)
				{
#endif
					//	NPC->client->dismemberProbLegs = n;
				}
				continue;
			}

			//===MOVEMENT STATS============================================================

			if (!Q_stricmp(token, "width"))
			{
				if (COM_ParseInt(&p, &n))
				{
					continue;
				}

				npc->SHR_mins[0] = npc->SHR_mins[1] = -n;
				npc->SHR_maxs[0] = npc->SHR_maxs[1] = n;
				continue;
			}

			if (!Q_stricmp(token, "height"))
			{
				if (COM_ParseInt(&p, &n))
				{
					continue;
				}

				if (npc->client->NPC_class == CLASS_VEHICLE
					&& npc->m_pVehicle
					&& npc->m_pVehicle->m_pVehicleInfo
					&& npc->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
				{
#ifdef SP_GAME
					//a flying vehicle's origin must be centered in bbox
					npc->maxs[2] = npc->client->standheight = n / 2.0f;
#else
					//a flying vehicle's origin must be centered in bbox and it should spawn on the ground
					//trace_t		tr;
					//vec3_t		bottom;
					//float		adjust = 32.0f;
					npc->r.maxs[2] = npc->client->ps.standheight = n / 2.0f;
#endif
					npc->SHR_mins[2] = -npc->SHR_maxs[2];
					npc->s.origin[2] += DEFAULT_MINS_2 - npc->SHR_mins[2] + 0.125f;
					VectorCopy(npc->s.origin, npc->client->ps.origin);
					VectorCopy(npc->s.origin, npc->SHR_currentOrigin);
					G_SetOrigin(npc, npc->s.origin);
					SHR_LinkEntity(npc);
				}
				else
				{
					npc->SHR_mins[2] = DEFAULT_MINS_2; //Cannot change
#ifdef SP_GAME
					npc->maxs[2] = npc->client->standheight = n + DEFAULT_MINS_2;
				}
				npc->s.radius = n;
#else
					npc->r.maxs[2] = npc->client->ps.standheight = n + DEFAULT_MINS_2;
				}
				npc->radius = n;
#endif
				continue;
			}

			if (!Q_stricmp(token, "crouchheight"))
			{
				if (COM_ParseInt(&p, &n))
				{
					continue;
				}

#ifdef SP_GAME
				npc->client->crouchheight = n + DEFAULT_MINS_2;
#else
				npc->client->ps.crouchheight = n + DEFAULT_MINS_2;
#endif
				continue;
			}

			if (!parsingPlayer)
			{
				if (!Q_stricmp(token, "movetype"))
				{
					if (COM_ParseString(&p, &value))
					{
						continue;
					}
#ifndef SP_GAME
					if (Q_stricmp("flyswim", value) == 0)
					{
						npc->client->ps.eFlags2 |= EF2_FLYING;
					}
#endif

					npc->client->moveType = (movetype_t)(MoveTypeNameToEnum(value));
					continue;
				}

				// yawSpeed
				if (!Q_stricmp(token, "yawSpeed"))
				{
					if (COM_ParseInt(&p, &n))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (n <= 0)
					{
#ifdef SP_GAME
						gi.Printf("bad %s in NPC '%s'\n", token, npc_name);
#else
						Com_Printf("bad %s in NPC '%s'\n", token, npc_name);
#endif
						continue;
					}
					if (npc->NPC)
					{
						stats->yawSpeed = (float)(n);
					}
					continue;
				}

				// walkSpeed
				if (!Q_stricmp(token, "walkSpeed"))
				{
					if (COM_ParseInt(&p, &n))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (n < 0)
					{
#ifdef SP_GAME
						gi.Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
#else
						Com_Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
#endif
						continue;
					}
					if (npc->NPC)
					{
						stats->walkSpeed = n;
					}
					continue;
				}

				//runSpeed
				if (!Q_stricmp(token, "runSpeed"))
				{
					if (COM_ParseInt(&p, &n))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (n < 0)
					{
#ifdef SP_GAME
						gi.Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
#else
						Com_Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
#endif
						continue;
					}
					if (npc->NPC)
					{
						stats->runSpeed = n;
					}
					continue;
				}

				//acceleration
				if (!Q_stricmp(token, "acceleration"))
				{
					if (COM_ParseInt(&p, &n))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (n < 0)
					{
#ifdef SP_GAME
						gi.Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
#else
						Com_Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
#endif
						continue;
					}
					if (npc->NPC)
					{
						stats->acceleration = n;
					}
					continue;
				}

				//sex
				if (!Q_stricmp(token, "sex"))
				{
					if (COM_ParseString(&p, &value))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (value[0] == 'm')
					{
						//male
						stats->sex = SEX_MALE;
					}
					else if (value[0] == 'n')
					{
						//neutral
						stats->sex = SEX_NEUTRAL;
					}
					else if (value[0] == 'a')
					{
						//asexual?
						stats->sex = SEX_NEUTRAL;
					}
					else if (value[0] == 'f')
					{
						//female
						stats->sex = SEX_FEMALE;
					}
					else if (value[0] == 's')
					{
						//shemale?
						stats->sex = SEX_SHEMALE;
					}
					else if (value[0] == 'h')
					{
						//hermaphrodite?
						stats->sex = SEX_SHEMALE;
					}
					else if (value[0] == 't')
					{
						//transsexual/transvestite?
						stats->sex = SEX_SHEMALE;
					}
					continue;
				}
				//===MISC===============================================================================
				// default behavior
				if (!Q_stricmp(token, "behavior"))
				{
					if (COM_ParseInt(&p, &n))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (n < BS_DEFAULT || n >= NUM_BSTATES)
					{
#ifdef SP_GAME
						gi.Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
#else
						Com_Printf(S_COLOR_YELLOW"WARNING: bad %s in NPC '%s'\n", token, npc_name);
#endif
						continue;
					}
					if (npc->NPC)
					{
						npc->NPC->defaultBehavior = (bState_t)(n);
					}
					continue;
				}
			}

			// snd
			if (!Q_stricmp(token, "snd"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				if (!(npc->SHR_svFlags & SVF_NO_BASIC_SOUNDS))
				{
					//FIXME: store this in some sound field or parse in the soundTable like the animTable...
					Q_strncpyz(sound, value, sizeof sound);
					patch = strstr(sound, "/");
					if (patch)
					{
						*patch = 0;
					}
#ifdef SP_GAME
					ci->customBasicSoundDir = G_NewString(sound);
#endif
					//	ci->customBasicSoundDir = G_NewString( sound )
				}
				continue;
			}

			// sndcombat
			if (!Q_stricmp(token, "sndcombat"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				if (!(npc->SHR_svFlags & SVF_NO_COMBAT_SOUNDS))
				{
					//FIXME: store this in some sound field or parse in the soundTable like the animTable...
					Q_strncpyz(sound, value, sizeof sound);
					patch = strstr(sound, "/");
					if (patch)
					{
						*patch = 0;
					}
#ifdef SP_GAME
					ci->customCombatSoundDir = G_NewString(sound);
#endif
					//	ci->customCombatSoundDir = G_NewString( sound );
				}
				continue;
			}

			// sndextra
			if (!Q_stricmp(token, "sndextra"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				if (!(npc->SHR_svFlags & SVF_NO_EXTRA_SOUNDS))
				{
					//FIXME: store this in some sound field or parse in the soundTable like the animTable...
					Q_strncpyz(sound, value, sizeof sound);
					patch = strstr(sound, "/");
					if (patch)
					{
						*patch = 0;
					}
#ifdef SP_GAME
					ci->customExtraSoundDir = G_NewString(sound);
#endif
					//	ci->customExtraSoundDir = G_NewString( sound );
				}
				continue;
			}

			// sndjedi
			if (!Q_stricmp(token, "sndjedi"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				if (!(npc->SHR_svFlags & SVF_NO_EXTRA_SOUNDS))
				{
					//FIXME: store this in some sound field or parse in the soundTable like the animTable...
					Q_strncpyz(sound, value, sizeof sound);
					patch = strstr(sound, "/");
					if (patch)
					{
						*patch = 0;
					}
#ifdef SP_GAME
					ci->customJediSoundDir = G_NewString(sound);
#endif
					//ci->customJediSoundDir = G_NewString( sound );
				}
				continue;
			}

			// sndcallout
			if (!Q_stricmp(token, "sndcallout"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				if (!(npc->SHR_svFlags & SVF_NO_EXTRA_SOUNDS))
				{
					//FIXME: store this in some sound field or parse in the soundTable like the animTable...
					Q_strncpyz(sound, value, sizeof sound);
					patch = strstr(sound, "/");
					if (patch)
					{
						*patch = 0;
					}
#ifdef SP_GAME
					ci->customCalloutSoundDir = G_NewString(sound);
#endif
					//ci->customJediSoundDir = G_NewString(sound);
				}
				continue;
			}

			//New NPC/jedi stats:
			//starting weapon
			if (!Q_stricmp(token, "weapon"))
			{
#ifndef SP_GAME
				int weap = 0;
#endif
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
#ifdef SP_GAME
				//FIXME: need to precache the weapon, too?  (in above func)
				int weap = GetIDForString(WPTable, value);
				if (weap >= WP_NONE && weap < WP_NUM_WEAPONS)
				{
					npc->client->ps.weapon = weap;
					BG_GiveWeapon(&npc->client->ps, weap);
					if (weap > WP_NONE)
					{
						RegisterItem(FindItemForWeapon(static_cast<weapon_t>(weap))); //precache the weapon
						npc->client->ps.ammo[weaponData[weap].ammoIndex] = ammoData[weaponData[weap].ammoIndex].max;
#else
				if (!Q_stricmp(value, "WP_SCEPTER"))
				{
					// MP has no weapon slot for the scepter; the cgame attaches it to her free left hand.
					if (npc->NPC)
					{
						npc->client->ps.eFlags2 |= EF2_SCEPTER;
					}
					continue;
				}
				//FIXME: need to precache the weapon, too?  (in above func)
				weap = GetIDForString(WPTable, value);

				if (weap == WP_STUN_BATON)
				{
					//  EEEWWWWW!!!!!
					weap = WP_BLASTER;
				}
				if (weap >= WP_NONE && weap <= WP_NUM_WEAPONS)
				{
					npc->client->ps.weapon = weap;
					BG_GiveWeapon(npc->client->ps.stats, npc->client->ps.weapon);
					if (weap > WP_NONE)
					{
						npc->client->ps.ammo[weaponData[npc->client->ps.weapon].ammoIndex] = 100; //FIXME: max ammo!
#endif
					}
				}
				continue;
			}

			if (!parsingPlayer)
			{
				//alt_fire
				if (!Q_stricmp(token, "alt_fire"))
				{
					if (COM_ParseInt(&p, &n))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (npc->NPC)
					{
						if (n != 0)
						{
							npc->NPC->scriptFlags |= SCF_ALT_FIRE;
						}
					}
					continue;
				}
				if (!Q_stricmp(token, "altFire"))
				{
					if (COM_ParseInt(&p, &n))
					{
						SkipRestOfLine(&p);
						continue;
					}
					if (npc->NPC)
					{
						if (n != 0)
						{
							npc->NPC->scriptFlags |= SCF_ALT_FIRE;
						}
					}
					continue;
				}
				//Other unique behaviors/numbers that are currently hardcoded?
			}

			//force powers
#ifdef SP_GAME
			const int fp = GetIDForString(FPTable, token);
#else
			fp = GetIDForString(FPTable, token);
#endif
			if (fp >= FP_FIRST && fp < NUM_FORCE_POWERS)
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
#ifdef SP_GAME
				fp_listed |= 1 << fp;
#endif
				//FIXME: need to precache the fx, too?  (in above func)
				//cap
				if (n > 5)
				{
					n = 5;
				}
				else if (n < 0)
				{
					n = 0;
				}
				if (n)
				{
					//set
					npc->client->ps.SHR_forcePowersKnown |= 1 << fp;
				}
				else
				{
					//clear
					npc->client->ps.SHR_forcePowersKnown &= ~(1 << fp);
				}
				npc->client->ps.SHR_forcePowerLevel[fp] = n;
				continue;
			}

			//max force power
			if (!Q_stricmp(token, "forcePowerMax"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				npc->client->ps.SHR_forcePowerMax = n;
				continue;
			}

			//force regen rate - default is 100ms
			if (!Q_stricmp(token, "forceRegenRate"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
#ifdef SP_GAME
					continue;
				}
				npc->client->ps.forcePowerRegenRate = n;
#else
				}
#endif
				//NPC->client->ps.forcePowerRegenRate = n;
				continue;
			}

			if (!Q_stricmp(token, "BlockPointRegenRate"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
#ifdef SP_GAME
					continue;
				}
				npc->client->ps.BlockPointRegenRate = n;
#else
				}
#endif
				//NPC->client->ps.BlockPointRegenRate = n;
				continue;
			}

			//force regen amount - default is 1 (points per second)
			if (!Q_stricmp(token, "forceRegenAmount"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
#ifdef SP_GAME
					continue;
				}
				npc->client->ps.forcePowerRegenAmount = n;
#else
				}
#endif
				//NPC->client->ps.forcePowerRegenAmount = n;
				continue;
			}

			//have a sabers.cfg and just name your saber in your NPCs.cfg/ICARUS script
			//saber name
			if (!Q_stricmp(token, "saber"))
			{
#ifndef SP_GAME
				char* saber_name = NULL;
#endif
				if (COM_ParseString(&p, &value))
				{
					continue;
				}

#ifdef SP_GAME
				const char* saber_name = G_NewString(value);
				WP_SaberParseParms(saber_name, &npc->client->ps.saber[0]);
				// SJE: a new first saber from this file - a second saber left from the character before goes, unless this file
				// names its own (a script changing the player from Ahsoka to Dooku: Dooku held her second saber). A new NPC
				// has none to drop.
				if (!parsed_saber2 && npc->client->ps.dualSabers)
				{
					WP_RemoveSecondSaber(npc, 1);
				}
				//if it requires a specific style, make sure we know to use it
				if (npc->client->ps.saber[0].stylesLearned)
				{
					npc->client->ps.saberStylesKnown |= npc->client->ps.saber[0].stylesLearned;
				}
				if (npc->client->ps.saber[0].singleBladeStyle)
				{
					npc->client->ps.saberStylesKnown |= npc->client->ps.saber[0].singleBladeStyle;
				}
				continue;
			}

			//second saber name
			if (!Q_stricmp(token, "saber2"))
			{
				parsed_saber2 = true;	// SJE
#else
				saber_name = (char*)BG_TempAlloc(4096); //G_NewString( value );
				strcpy(saber_name, value);

				WP_SaberParseParms(saber_name, &npc->client->saber[0]);
				npcSaber1 = G_model_index(va("@%s", saber_name));
				//if it requires a specific style, make sure we know how to use it (as SP, 2026-12-21)
				npc->client->saberStylesKnown |= npc->client->saber[0].stylesLearned;
				if (npc->client->saber[0].singleBladeStyle != SS_NONE)
				{
					npc->client->saberStylesKnown |= 1 << npc->client->saber[0].singleBladeStyle;
				}

				BG_TempFree(4096);
				continue;
			}

			//second saber name
			if (!Q_stricmp(token, "saber2"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}

				if (!(npc->client->saber[0].saberFlags & SFL_TWO_HANDED))
				{
					//can't use a second saber if first one is a two-handed saber...?
					char* saber_name = BG_TempAlloc(4096); //G_NewString( value );
					strcpy(saber_name, value);

					WP_SaberParseParms(saber_name, &npc->client->saber[1]);
					if (npc->client->saber[1].saberFlags & SFL_TWO_HANDED)
					{
						//tsk tsk, can't use a twoHanded saber as second saber
						WP_RemoveSaber(npc->client->saber, 1);
					}
					else
					{
						//NPC->client->ps.dualSabers = qtrue;
						npcSaber2 = G_model_index(va("@%s", saber_name));
						npc->client->saberStylesKnown |= npc->client->saber[1].stylesLearned;
						if (npc->client->saber[1].singleBladeStyle != SS_NONE)
						{
							npc->client->saberStylesKnown |= 1 << npc->client->saber[1].singleBladeStyle;
						}
					}
					BG_TempFree(4096);
				}
				continue;
			}

			// saberColor
			if (!Q_stricmp(token, "saberColor"))
			{
#endif
				if (COM_ParseString(&p, &value))
				{
					continue;
				}

#ifdef SP_GAME
				if (!(npc->client->ps.saber[0].saberFlags & SFL_TWO_HANDED))
				{
					//can't use a second saber if first one is a two-handed saber...?
					const char* saber_name = G_NewString(value);
					WP_SaberParseParms(saber_name, &npc->client->ps.saber[1]);
					if (npc->client->ps.saber[1].stylesLearned)
					{
						npc->client->ps.saberStylesKnown |= npc->client->ps.saber[1].stylesLearned;
					}
					if (npc->client->ps.saber[1].singleBladeStyle)
					{
						npc->client->ps.saberStylesKnown |= npc->client->ps.saber[1].singleBladeStyle;
					}
					if (npc->client->ps.saber[1].saberFlags & SFL_TWO_HANDED)
					{
						//tsk tsk, can't use a twoHanded saber as second saber
						WP_RemoveSaber(npc, 1);
					}
					else
					{
						npc->client->ps.dualSabers = qtrue;
					}
				}
				continue;
			}

			// saberColor
			if (!Q_stricmpn(token, "saberColor", 10))
			{
				if (!npc->client)
				{
					continue;
				}

				if (strlen(token) == 10)
				{
#else
				if (npc->client)
				{
					saber_colors_t color = TranslateSaberColor(value);
					for (n = 0; n < MAX_BLADES; n++)
					{
						npc->client->saber[0].blade[n].color = color;
						npc->s.boltToPlayer = npc->s.boltToPlayer & 0x38; //(111000)
						npc->s.boltToPlayer += color + 1;
					}
				}
				continue;
			}

			if (!Q_stricmp(token, "saberColor2"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				if (npc->client)
				{
					npc->client->saber[0].blade[1].color = TranslateSaberColor(value);
				}
				continue;
			}

			if (!Q_stricmp(token, "saberColor3"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				if (npc->client)
				{
					npc->client->saber[0].blade[2].color = TranslateSaberColor(value);
				}
				continue;
			}

			if (!Q_stricmp(token, "saberColor4"))
			{
#endif
					if (COM_ParseString(&p, &value))
					{
						continue;
					}
#ifdef SP_GAME
					const saber_colors_t color = TranslateSaberColor(value);
					for (n = 0; n < MAX_BLADES; n++)
					{
						npc->client->ps.saber[0].blade[n].color = color;
					}
				}
				else if (strlen(token) == 11)
				{
					const int index = atoi(&token[10]) - 1;
					if (index > 7 || index < 1)
					{
						gi.Printf(S_COLOR_YELLOW"WARNING: bad saberColor '%s' in %s\n", token, npc_name);
						continue;
					}
#else
				if (npc->client)
				{
					npc->client->saber[0].blade[3].color = TranslateSaberColor(value);
				}
				continue;
			}

			if (!Q_stricmp(token, "saberColor5"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				if (npc->client)
				{
					npc->client->saber[0].blade[4].color = TranslateSaberColor(value);
				}
				continue;
			}

			if (!Q_stricmp(token, "saberColor6"))
			{
#endif
					if (COM_ParseString(&p, &value))
					{
						continue;
					}
#ifdef SP_GAME
					npc->client->ps.saber[0].blade[index].color = TranslateSaberColor(value);
				}
				else
				{
					gi.Printf(S_COLOR_YELLOW"WARNING: bad saberColor '%s' in %s\n", token, npc_name);
				}
				continue;
			}

			if (!Q_stricmpn(token, "saber2Color", 11))
			{
				if (!npc->client)
				{
					continue;
				}

				if (strlen(token) == 11)
				{
#else
				if (npc->client)
				{
					npc->client->saber[0].blade[5].color = TranslateSaberColor(value);
				}
				continue;
			}

			if (!Q_stricmp(token, "saberColor7"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				if (npc->client)
				{
					npc->client->saber[0].blade[6].color = TranslateSaberColor(value);
				}
				continue;
			}

			if (!Q_stricmp(token, "saberColor8"))
			{
#endif
					if (COM_ParseString(&p, &value))
					{
						continue;
					}
#ifdef SP_GAME
					const saber_colors_t color = TranslateSaberColor(value);
					for (n = 0; n < MAX_BLADES; n++)
					{
						npc->client->ps.saber[1].blade[n].color = color;
					}
				}
				else if (strlen(token) == 12)
				{
					n = atoi(&token[11]) - 1;
					if (n > 7 || n < 1)
					{
						gi.Printf(S_COLOR_YELLOW"WARNING: bad saber2Color '%s' in %s\n", token, npc_name);
						continue;
					}
#else
				if (npc->client)
				{
					npc->client->saber[0].blade[7].color = TranslateSaberColor(value);
				}
				continue;
			}

			if (!Q_stricmp(token, "saber2Color"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				if (npc->client)
				{
					saber_colors_t color = TranslateSaberColor(value);
					for (n = 0; n < MAX_BLADES; n++)
					{
						npc->client->saber[1].blade[n].color = color;
						npc->s.boltToPlayer = npc->s.boltToPlayer & 0x7; //(000111)
						npc->s.boltToPlayer += ((color + 1) << 3);
					}
				}
				continue;
			}

			if (!Q_stricmp(token, "saber2Color2"))
			{
#endif
					if (COM_ParseString(&p, &value))
					{
						continue;
					}
#ifdef SP_GAME
					npc->client->ps.saber[1].blade[n].color = TranslateSaberColor(value);
				}
				else
				{
					gi.Printf(S_COLOR_YELLOW"WARNING: bad saber2Color '%s' in %s\n", token, npc_name);
				}
				continue;
			}

			//saber length
			if (!Q_stricmpn(token, "saberLength", 11))
			{
				if (strlen(token) == 11)
				{
					n = -1;
				}
				else if (strlen(token) == 12)
				{
					n = atoi(&token[11]) - 1;
					if (n > 7 || n < 1)
					{
						gi.Printf(S_COLOR_YELLOW"WARNING: bad saberLength '%s' in %s\n", token, npc_name);
						continue;
					}
				}
				else
				{
					gi.Printf(S_COLOR_YELLOW"WARNING: bad saberLength '%s' in %s\n", token, npc_name);
					continue;
				}
#else
				if (npc->client)
				{
					npc->client->saber[1].blade[1].color = TranslateSaberColor(value);
				}
				continue;
			}

			if (!Q_stricmp(token, "saber2Color3"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				if (npc->client)
				{
					npc->client->saber[1].blade[2].color = TranslateSaberColor(value);
				}
				continue;
			}

			if (!Q_stricmp(token, "saber2Color4"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				if (npc->client)
				{
					npc->client->saber[1].blade[3].color = TranslateSaberColor(value);
				}
				continue;
			}

			if (!Q_stricmp(token, "saber2Color5"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				if (npc->client)
				{
					npc->client->saber[1].blade[4].color = TranslateSaberColor(value);
				}
				continue;
			}

			if (!Q_stricmp(token, "saber2Color6"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				if (npc->client)
				{
					npc->client->saber[1].blade[5].color = TranslateSaberColor(value);
				}
				continue;
			}

			if (!Q_stricmp(token, "saber2Color7"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				if (npc->client)
				{
					npc->client->saber[1].blade[6].color = TranslateSaberColor(value);
				}
				continue;
			}

			if (!Q_stricmp(token, "saber2Color8"))
			{
				if (COM_ParseString(&p, &value))
				{
					continue;
				}
				if (npc->client)
				{
					npc->client->saber[1].blade[7].color = TranslateSaberColor(value);
				}
				continue;
			}

			//saber length
			if (!Q_stricmp(token, "saberLength"))
			{
#endif

				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 4.0f)
				{
					f = 4.0f;
				}

#ifdef SP_GAME
				if (n == -1) //do them all
				{
					for (n = 0; n < MAX_BLADES; n++)
					{
						npc->client->ps.saber[0].blade[n].lengthMax = f;
					}
				}
				else //just one
				{
					npc->client->ps.saber[0].blade[n].lengthMax = f;
				}
				continue;
			}

			if (!Q_stricmpn(token, "saber2Length", 12))
			{
				if (strlen(token) == 12)
				{
					n = -1;
				}
				else if (strlen(token) == 13)
				{
					n = atoi(&token[12]) - 1;
					if (n > 7 || n < 1)
					{
						gi.Printf(S_COLOR_YELLOW"WARNING: bad saber2Length '%s' in %s\n", token, npc_name);
						continue;
					}
				}
				else
				{
					gi.Printf(S_COLOR_YELLOW"WARNING: bad saber2Length '%s' in %s\n", token, npc_name);
					continue;
				}
#else
				for (n = 0; n < MAX_BLADES; n++)
				{
					npc->client->saber[0].blade[n].lengthMax = f;
				}
				continue;
			}

			if (!Q_stricmp(token, "saberLength2"))
			{
				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 4.0f)
				{
					f = 4.0f;
				}
				npc->client->saber[0].blade[1].lengthMax = f;
				continue;
			}

			if (!Q_stricmp(token, "saberLength3"))
			{
				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 4.0f)
				{
					f = 4.0f;
				}
				npc->client->saber[0].blade[2].lengthMax = f;
				continue;
			}

			if (!Q_stricmp(token, "saberLength4"))
			{
				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 4.0f)
				{
					f = 4.0f;
				}
				npc->client->saber[0].blade[3].lengthMax = f;
				continue;
			}

			if (!Q_stricmp(token, "saberLength5"))
			{
#endif

				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 4.0f)
				{
					f = 4.0f;
				}

#ifdef SP_GAME
				if (n == -1) //do them all
				{
					for (n = 0; n < MAX_BLADES; n++)
					{
						npc->client->ps.saber[1].blade[n].lengthMax = f;
					}
				}
				else //just one
				{
					npc->client->ps.saber[1].blade[n].lengthMax = f;
				}
				continue;
			}

			//saber radius
			if (!Q_stricmpn(token, "saberRadius", 11))
			{
				if (strlen(token) == 11)
				{
					n = -1;
				}
				else if (strlen(token) == 12)
				{
					n = atoi(&token[11]) - 1;
					if (n > 7 || n < 1)
					{
						gi.Printf(S_COLOR_YELLOW"WARNING: bad saberRadius '%s' in %s\n", token, npc_name);
						continue;
					}
				}
				else
				{
					gi.Printf(S_COLOR_YELLOW"WARNING: bad saberRadius '%s' in %s\n", token, npc_name);
					continue;
				}
#else
				npc->client->saber[0].blade[4].lengthMax = f;
				continue;
			}

			if (!Q_stricmp(token, "saberLength6"))
			{
				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 4.0f)
				{
					f = 4.0f;
				}
				npc->client->saber[0].blade[5].lengthMax = f;
				continue;
			}

			if (!Q_stricmp(token, "saberLength7"))
			{
				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 4.0f)
				{
					f = 4.0f;
				}
				npc->client->saber[0].blade[6].lengthMax = f;
				continue;
			}

			if (!Q_stricmp(token, "saberLength8"))
			{
				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 4.0f)
				{
					f = 4.0f;
				}
				npc->client->saber[0].blade[7].lengthMax = f;
				continue;
			}

			if (!Q_stricmp(token, "saber2Length"))
			{
				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 4.0f)
				{
					f = 4.0f;
				}
				npc->client->saber[1].blade[0].lengthMax = f;
				continue;
			}

			if (!Q_stricmp(token, "saber2Length2"))
			{
				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 4.0f)
				{
					f = 4.0f;
				}
				npc->client->saber[1].blade[1].lengthMax = f;
				continue;
			}

			if (!Q_stricmp(token, "saber2Length3"))
			{
				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 4.0f)
				{
					f = 4.0f;
				}
				npc->client->saber[1].blade[2].lengthMax = f;
				continue;
			}

			if (!Q_stricmp(token, "saber2Length4"))
			{
				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 4.0f)
				{
					f = 4.0f;
				}
				npc->client->saber[1].blade[3].lengthMax = f;
				continue;
			}

			if (!Q_stricmp(token, "saber2Length5"))
			{
				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 4.0f)
				{
					f = 4.0f;
				}
				npc->client->saber[1].blade[4].lengthMax = f;
				continue;
			}

			if (!Q_stricmp(token, "saber2Length6"))
			{
				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 4.0f)
				{
					f = 4.0f;
				}
				npc->client->saber[1].blade[5].lengthMax = f;
				continue;
			}

			if (!Q_stricmp(token, "saber2Length7"))
			{
				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 4.0f)
				{
					f = 4.0f;
				}
				npc->client->saber[1].blade[6].lengthMax = f;
				continue;
			}

			if (!Q_stricmp(token, "saber2Length8"))
			{
				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 4.0f)
				{
					f = 4.0f;
				}
				npc->client->saber[1].blade[7].lengthMax = f;
				continue;
			}

			//saber radius
			if (!Q_stricmp(token, "saberRadius"))
			{
#endif

				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 0.25f)
				{
					f = 0.25f;
				}

#ifdef SP_GAME
				if (n == -1)
				{
					//NOTE: this fills in the rest of the blades with the same length by default
					for (n = 0; n < MAX_BLADES; n++)
					{
						npc->client->ps.saber[0].blade[n].radius = f;
					}
				}
				else
				{
					npc->client->ps.saber[0].blade[n].radius = f;
				}
				continue;
			}

			if (!Q_stricmpn(token, "saber2Radius", 12))
			{
				if (strlen(token) == 12)
				{
					n = -1;
				}
				else if (strlen(token) == 13)
				{
					n = atoi(&token[12]) - 1;
					if (n > 7 || n < 1)
					{
						gi.Printf(S_COLOR_YELLOW"WARNING: bad saber2Radius '%s' in %s\n", token, npc_name);
						continue;
					}
				}
				else
				{
					gi.Printf(S_COLOR_YELLOW"WARNING: bad saber2Radius '%s' in %s\n", token, npc_name);
					continue;
				}
#else
				for (n = 0; n < MAX_BLADES; n++)
				{
					npc->client->saber[0].blade[n].radius = f;
				}
				continue;
			}

			if (!Q_stricmp(token, "saberRadius2"))
			{
				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 0.25f)
				{
					f = 0.25f;
				}
				npc->client->saber[0].blade[1].radius = f;
				continue;
			}

			if (!Q_stricmp(token, "saberRadius3"))
			{
				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 0.25f)
				{
					f = 0.25f;
				}
				npc->client->saber[0].blade[2].radius = f;
				continue;
			}

			if (!Q_stricmp(token, "saberRadius4"))
			{
				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 0.25f)
				{
					f = 0.25f;
				}
				npc->client->saber[0].blade[3].radius = f;
				continue;
			}

			if (!Q_stricmp(token, "saberRadius5"))
			{
				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 0.25f)
				{
					f = 0.25f;
				}
				npc->client->saber[0].blade[4].radius = f;
				continue;
			}

			if (!Q_stricmp(token, "saberRadius6"))
			{
				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 0.25f)
				{
					f = 0.25f;
				}
				npc->client->saber[0].blade[5].radius = f;
				continue;
			}

			if (!Q_stricmp(token, "saberRadius7"))
			{
				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 0.25f)
				{
					f = 0.25f;
				}
				npc->client->saber[0].blade[6].radius = f;
				continue;
			}

			if (!Q_stricmp(token, "saberRadius8"))
			{
				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 0.25f)
				{
					f = 0.25f;
				}
				npc->client->saber[0].blade[7].radius = f;
				continue;
			}

			if (!Q_stricmp(token, "saber2Radius"))
			{
#endif

				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 0.25f)
				{
					f = 0.25f;
				}

#ifdef SP_GAME
				if (n == -1)
				{
					//NOTE: this fills in the rest of the blades with the same length by default
					for (n = 0; n < MAX_BLADES; n++)
					{
						npc->client->ps.saber[1].blade[n].radius = f;
					}
				}
				else
				{
					npc->client->ps.saber[1].blade[n].radius = f;
				}
#else
				for (n = 0; n < MAX_BLADES; n++)
				{
					npc->client->saber[1].blade[n].radius = f;
				}
				continue;
			}

			if (!Q_stricmp(token, "saber2Radius2"))
			{
				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 0.25f)
				{
					f = 0.25f;
				}
				npc->client->saber[1].blade[1].radius = f;
				continue;
			}

			if (!Q_stricmp(token, "saber2Radius3"))
			{
				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 0.25f)
				{
					f = 0.25f;
				}
				npc->client->saber[1].blade[2].radius = f;
				continue;
			}

			if (!Q_stricmp(token, "saber2Radius4"))
			{
				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 0.25f)
				{
					f = 0.25f;
				}
				npc->client->saber[1].blade[3].radius = f;
				continue;
			}

			if (!Q_stricmp(token, "saber2Radius5"))
			{
				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 0.25f)
				{
					f = 0.25f;
				}
				npc->client->saber[1].blade[4].radius = f;
				continue;
			}

			if (!Q_stricmp(token, "saber2Radius6"))
			{
				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 0.25f)
				{
					f = 0.25f;
				}
				npc->client->saber[1].blade[5].radius = f;
				continue;
			}

			if (!Q_stricmp(token, "saber2Radius7"))
			{
				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 0.25f)
				{
					f = 0.25f;
				}
				npc->client->saber[1].blade[6].radius = f;
				continue;
			}

			if (!Q_stricmp(token, "saber2Radius8"))
			{
				if (COM_ParseFloat(&p, &f))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				if (f < 0.25f)
				{
					f = 0.25f;
				}
				npc->client->saber[1].blade[7].radius = f;
#endif
				continue;
			}

			//ADD:
			//saber sounds (on, off, loop)
			//loop sound (like Vader's breathing or droid bleeps, etc.)

			//starting saber style
			if (!Q_stricmp(token, "saberStyle"))
			{
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				//cap
				//cap - as SP (2026-10-15): every style up to SS_BLASTER; each line adds a known style
				// (client->saberStylesKnown, G_ValidSaberStyle) and the last one is the starting style
				if (n > SS_BLASTER) // SS_BLASTER (2026-10-14)
				{
					n = SS_BLASTER;
				}
				else if (n < SS_FAST)
				{
					n = SS_FAST;
				}
#ifdef SP_GAME
				if (n)
				{
					//set
					npc->client->ps.saberStylesKnown |= 1 << n;
				}
				else
				{
					//clear
					npc->client->ps.saberStylesKnown &= ~(1 << n);
				}
				npc->client->ps.saberAnimLevel = n;
				if (parsingPlayer)
				{
					cg.saberAnimLevelPending = n;
				}
				continue;
			}

			if (!parsingPlayer)
			{
				gi.Printf("WARNING: unknown keyword '%s' while parsing '%s'\n", token, npc_name);
			}
			SkipRestOfLine(&p);
		}
		// SJE 2026-12-03: a character file that lists force powers gives only those. The ones it does not list no longer
		// carry over from the character before (the player changing character kept them: Boba Fett had MD9's FP_DARK_STASIS
		// and FP_PROJECTION, which no NPC file lists). A new NPC has none before the parse, so nothing changes for NPCs
		if (fp_listed && npc->client)
		{
			for (int fp = FP_FIRST; fp < NUM_FORCE_POWERS; fp++)
			{
				if (!(fp_listed & 1 << fp))
				{
					npc->client->ps.forcePowersKnown &= ~(1 << fp);
					npc->client->ps.forcePowerLevel[fp] = 0;
				}
			}
		}
#ifdef _WIN32
#pragma endregion
#endif
		COM_EndParseSession();
	}

	ci->infoValid = qfalse;

	/*
	Ghoul2 Insert Start
	*/
	if (!md3_model)
	{
		npc->weaponModel[0] = -1;
		if (Q_stricmp("player", player_model) == 0)
		{
			// a Force Projection copy and a scene's figure for the player are the player exactly as he looks now (he
			// may have changed character in game); otherwise set the model from the console cvars
			if (!G_IsForceProjection(npc) && !(G_IsPlayerStandIn(npc, npc_name) && G_PlayerHasOwnCharacter())
				|| !G_InitPlayerLookFromPlayer(npc))
			{
				G_InitPlayerFromCvars(npc);
			}
			//now set the weapon, etc.
			G_MatchPlayerWeapon(npc);
			//NPC->NPC->aiFlags |= NPCAI_MATCHPLAYERWEAPON;//FIXME: may not always want this
		}
		else
		{
			//do a normal model load
			// If this is a vehicle, set the model name from the vehicle type array.
			if (npc->client->NPC_class == CLASS_VEHICLE)
			{
				const int i_veh_index = BG_VehicleGetIndex(npc->NPC_type);
				strcpy(customSkin, "default"); // Ignore any custom skin that may have come from the NPC File
				Q_strncpyz(player_model, g_vehicleInfo[i_veh_index].model, sizeof player_model);
				if (g_vehicleInfo[i_veh_index].skin && g_vehicleInfo[i_veh_index].skin[0])
				{
					bool force_skin = false;

					// Iterate Over All Possible Skins
					//---------------------------------
					ratl::vector_vs<hstring, 15> skinarray;
					ratl::string_vs<256> skins(g_vehicleInfo[i_veh_index].skin);
					for (ratl::string_vs<256>::tokenizer i = skins.begin("|"); i != skins.end(); i++)
					{
						if (npc->soundSet && npc->soundSet[0] && Q_stricmp(*i, npc->soundSet) == 0)
						{
							force_skin = true;
						}
						skinarray.push_back(*i);
					}

					// Soundset Is The Designer Set Way To Supply A Skin
					//---------------------------------------------------
					if (force_skin)
					{
						Q_strncpyz(customSkin, npc->soundSet, sizeof customSkin);
					}

					// Otherwise Choose A Random Skin
					//--------------------------------
					else
					{
						if (npc->soundSet && npc->soundSet[0])
						{
							gi.Printf(S_COLOR_RED"WARNING: Unable to use skin (%s)", npc->soundSet);
						}
						Q_strncpyz(customSkin, *skinarray[Q_irand(0, skinarray.size() - 1)], sizeof customSkin);
					}
					if (npc->soundSet && gi.bIsFromZone(npc->soundSet, TAG_G_ALLOC))
					{
						gi.Free(npc->soundSet);
					}
					npc->soundSet = nullptr; // clear the pointer
				}
			}

			g_set_g2_player_model(npc, player_model, customSkin, surf_off, surf_on);
			if (G_IsPlayerStandIn(npc, npc_name) && G_PlayerHasOwnCharacter())
			{
				// (Jedi Outcast's scenes: "kyle" / "kylejk2" is the player there, g_client.cpp)
				G_InitPlayerLookFromPlayer(npc);
			}
		}
	}
	if (NPCsPrecached)
	{
		//Spawning in after initial precache, our models are precached, we just need to set our clientInfo
		CG_RegisterClientModels(npc->s.number);
		CG_RegisterNPCCustomSounds(ci);
	}

	return qtrue;
}

// -----------------------------------------------------------------------------
// NPC_LoadParms
// Loads and concatenates all .npc definition files into NPCParms.
// NOTE: Original version used a 16 KB stack buffer. This version moves that
//       buffer to static storage to avoid MSVC C6262 stack warnings.
// -----------------------------------------------------------------------------
void NPC_LoadParms()
{
	int npc_ext_fn_len = 0;
	char* buffer = nullptr;

	// Large filename list buffer moved off stack → static storage (BSS)
	static char npc_extension_list_buf[16384];

	// Set where to store the first concatenated NPC definition
	int totallen = 0;
	char* marker = NPCParms;
	marker[0] = '\0';

	// Get list of all .npc files in ext_data/npcs
	const int file_cnt = gi.FS_GetFileList(
		"ext_data/npcs",
		".npc",
		npc_extension_list_buf,
		sizeof(npc_extension_list_buf)
	);

	char* hold_char = npc_extension_list_buf;

	for (int i = 0; i < file_cnt; i++, hold_char += npc_ext_fn_len + 1)
	{
		npc_ext_fn_len = (int)strlen(hold_char);

		int len = gi.FS_ReadFile(
			va("ext_data/npcs/%s", hold_char),
			reinterpret_cast<void**>(&buffer)
		);

		if (len == -1)
		{
			gi.Printf("NPC_LoadParms: error reading file %s\n", hold_char);
			continue;
		}

		// Ensure previous file does not end with '}' (must be a standalone token)
		if (totallen > 0 && *(marker - 1) == '}')
		{
			strcat(marker, " ");
			totallen++;
			marker++;
		}

		// Compress the loaded buffer
		len = COM_Compress(buffer);

		// Ensure we have enough space in NPCParms
		if (totallen + len >= MAX_NPC_DATA_SIZE)
		{
			G_Error(
				"NPC_LoadParms: ran out of space before reading %s\n"
				"(you must make the .npc files smaller)",
				hold_char
			);
		}

		// Append compressed data
		strcat(marker, buffer);

		// Free file buffer
		gi.FS_FreeFile(buffer);

		totallen += len;
		marker += len;
	}
}

// -----------------------------------------------------------------------------
// NPC_LoadParms1  (JKO version)
// Loads and concatenates all .npc definition files from ext_data/jkonpcs.
// NOTE: Original version used a 16 KB stack buffer. This version moves that
//       buffer to static storage to avoid MSVC C6262 stack warnings.
// -----------------------------------------------------------------------------
void NPC_LoadParms1()
{
	int npc_ext_fn_len = 0;
	char* buffer = nullptr;

	// Large filename list buffer moved off stack → static storage (BSS)
	static char npc_extension_list_buf[16384];

	// Set where to store the first concatenated NPC definition
	int totallen = 0;
	char* marker = NPCParms;
	marker[0] = '\0';

	// Get list of all .npc files in ext_data/jkonpcs
	const int file_cnt = gi.FS_GetFileList(
		"ext_data/jkonpcs",
		".npc",
		npc_extension_list_buf,
		sizeof(npc_extension_list_buf)
	);

	char* hold_char = npc_extension_list_buf;

	for (int i = 0; i < file_cnt; i++, hold_char += npc_ext_fn_len + 1)
	{
		npc_ext_fn_len = (int)strlen(hold_char);

		int len = gi.FS_ReadFile(
			va("ext_data/jkonpcs/%s", hold_char),
			reinterpret_cast<void**>(&buffer)
		);

		if (len == -1)
		{
			gi.Printf("NPC_LoadParms1: error reading file %s\n", hold_char);
			continue;
		}

		// Ensure previous file does not end with '}' (must be a standalone token)
		if (totallen > 0 && *(marker - 1) == '}')
		{
			strcat(marker, " ");
			totallen++;
			marker++;
		}

		// Compress the loaded buffer
		len = COM_Compress(buffer);

		// Ensure we have enough space in NPCParms
		if (totallen + len >= MAX_NPC_DATA_SIZE)
		{
			G_Error(
				"NPC_LoadParms1: ran out of space before reading %s\n"
				"(you must make the .npc files smaller)",
				hold_char
			);
		}

		// Append compressed data
		strcat(marker, buffer);

		// Free file buffer
		gi.FS_FreeFile(buffer);

		totallen += len;
		marker += len;
	}
}

// -----------------------------------------------------------------------------
// NPC_LoadParms2  (Creative version)
// Loads and concatenates all .npc definition files from ext_data/mod_npcs.
// NOTE: Original version used a 16 KB stack buffer. This version moves that
//       buffer to static storage to avoid MSVC C6262 stack warnings.
// -----------------------------------------------------------------------------
void NPC_LoadParms2()
{
	int npc_ext_fn_len = 0;
	char* buffer = nullptr;

	// Large filename list buffer moved off stack → static storage (BSS)
	static char npc_extension_list_buf[16384];

	int totallen = 0;
	char* marker = NPCParms;
	marker[0] = '\0';

	// Get list of all .npc files in ext_data/mod_npcs
	const int file_cnt = gi.FS_GetFileList(
		"ext_data/mod_npcs",
		".npc",
		npc_extension_list_buf,
		sizeof(npc_extension_list_buf)
	);

	char* hold_char = npc_extension_list_buf;

	for (int i = 0; i < file_cnt; i++, hold_char += npc_ext_fn_len + 1)
	{
		npc_ext_fn_len = (int)strlen(hold_char);

		int len = gi.FS_ReadFile(
			va("ext_data/mod_npcs/%s", hold_char),
			reinterpret_cast<void**>(&buffer)
		);

		if (len == -1)
		{
			gi.Printf("NPC_LoadParms2: error reading file %s\n", hold_char);
			continue;
		}

		// Ensure previous file does not end with '}' (must be a standalone token)
		if (totallen > 0 && *(marker - 1) == '}')
		{
			strcat(marker, " ");
			totallen++;
			marker++;
		}

		// Compress the loaded buffer
		len = COM_Compress(buffer);

		// Ensure we have enough space in NPCParms
		if (totallen + len >= MAX_NPC_DATA_SIZE)
		{
			G_Error(
				"NPC_LoadParms2: ran out of space before reading %s\n"
				"(you must make the .npc files smaller)",
				hold_char
			);
		}

		// Append compressed data
		strcat(marker, buffer);

		// Free file buffer
		gi.FS_FreeFile(buffer);

		totallen += len;
		marker += len;
	}
}

// -----------------------------------------------------------------------------
// NPC_LoadParms3  (YAV version)
// Loads and concatenates all .npc definition files from ext_data/yavnpcs.
// NOTE: Original version used a 16 KB stack buffer. This version moves that
//       buffer to static storage to avoid MSVC C6262 stack warnings.
// -----------------------------------------------------------------------------
void NPC_LoadParms3()
{
	int npc_ext_fn_len = 0;
	char* buffer = nullptr;

	// Large filename list buffer moved off stack → static storage (BSS)
	static char npc_extension_list_buf[16384];

	int totallen = 0;
	char* marker = NPCParms;
	marker[0] = '\0';

	// Get list of all .npc files in ext_data/yavnpcs
	const int file_cnt = gi.FS_GetFileList(
		"ext_data/yavnpcs",
		".npc",
		npc_extension_list_buf,
		sizeof(npc_extension_list_buf)
	);

	char* hold_char = npc_extension_list_buf;

	for (int i = 0; i < file_cnt; i++, hold_char += npc_ext_fn_len + 1)
	{
		npc_ext_fn_len = (int)strlen(hold_char);

		int len = gi.FS_ReadFile(
			va("ext_data/yavnpcs/%s", hold_char),
			reinterpret_cast<void**>(&buffer)
		);

		if (len == -1)
		{
			gi.Printf("NPC_LoadParms3: error reading file %s\n", hold_char);
			continue;
		}

		// Ensure previous file does not end with '}' (must be a standalone token)
		if (totallen > 0 && *(marker - 1) == '}')
		{
			strcat(marker, " ");
			totallen++;
			marker++;
		}

		// Compress the loaded buffer
		len = COM_Compress(buffer);

		// Ensure we have enough space in NPCParms
		if (totallen + len >= MAX_NPC_DATA_SIZE)
		{
			G_Error(
				"NPC_LoadParms3: ran out of space before reading %s\n"
				"(you must make the .npc files smaller)",
				hold_char
			);
		}

		// Append compressed data
		strcat(marker, buffer);

		// Free file buffer
		gi.FS_FreeFile(buffer);

		totallen += len;
		marker += len;
	}
}

// -----------------------------------------------------------------------------
// NPC_LoadParms4  (Playing Dark Forces version)
// Loads and concatenates all .npc definition files from ext_data/jkonpcs.
// NOTE: Original version used a 16 KB stack buffer. This version moves that
//       buffer to static storage to avoid MSVC C6262 stack warnings.
// -----------------------------------------------------------------------------
void NPC_LoadParms4()
{
	int npc_ext_fn_len = 0;
	char* buffer = nullptr;

	// Large filename list buffer moved off stack → static storage (BSS)
	static char npc_extension_list_buf[16384];

	int totallen = 0;
	char* marker = NPCParms;
	marker[0] = '\0';

	// Get list of all .npc files in ext_data/jkonpcs
	const int file_cnt = gi.FS_GetFileList(
		"ext_data/jkonpcs",
		".npc",
		npc_extension_list_buf,
		sizeof(npc_extension_list_buf)
	);

	char* hold_char = npc_extension_list_buf;

	for (int i = 0; i < file_cnt; i++, hold_char += npc_ext_fn_len + 1)
	{
		npc_ext_fn_len = (int)strlen(hold_char);

		int len = gi.FS_ReadFile(
			va("ext_data/jkonpcs/%s", hold_char),
			reinterpret_cast<void**>(&buffer)
		);

		if (len == -1)
		{
			gi.Printf("NPC_LoadParms4: error reading file %s\n", hold_char);
			continue;
		}

		if (totallen > 0 && *(marker - 1) == '}')
		{
			// don't let previous file end on a } because that must be a stand-alone token
			strcat(marker, " ");
			totallen++;
			marker++;
		}

		len = COM_Compress(buffer);

		if (totallen + len >= MAX_NPC_DATA_SIZE)
		{
			G_Error(
				"NPC_LoadParms4: ran out of space before reading %s\n"
				"(you must make the .npc files smaller)",
				hold_char
			);
		}

		strcat(marker, buffer);
		gi.FS_FreeFile(buffer);

		totallen += len;
		marker += len;
	}
}

// -----------------------------------------------------------------------------
// NPC_LoadParms5  (KOTOR version)
// Loads and concatenates all .npc definition files from ext_data/mod_npcs.
// NOTE: Original version used a 16 KB stack buffer. This version moves that
//       buffer to static storage to avoid MSVC C6262 stack warnings.
// -----------------------------------------------------------------------------
void NPC_LoadParms5()
{
	int npc_ext_fn_len = 0;
	char* buffer = nullptr;

	// Large filename list buffer moved off stack → static storage (BSS)
	static char npc_extension_list_buf[16384];

	int totallen = 0;
	char* marker = NPCParms;
	marker[0] = '\0';

	// Get list of all .npc files in ext_data/mod_npcs
	const int file_cnt = gi.FS_GetFileList(
		"ext_data/mod_npcs",
		".npc",
		npc_extension_list_buf,
		sizeof(npc_extension_list_buf)
	);

	char* hold_char = npc_extension_list_buf;

	for (int i = 0; i < file_cnt; i++, hold_char += npc_ext_fn_len + 1)
	{
		npc_ext_fn_len = (int)strlen(hold_char);

		int len = gi.FS_ReadFile(
			va("ext_data/mod_npcs/%s", hold_char),
			reinterpret_cast<void**>(&buffer)
		);

		if (len == -1)
		{
			gi.Printf("NPC_LoadParms5: error reading file %s\n", hold_char);
			continue;
		}

		// Ensure previous file does not end with '}' (must be a stand‑alone token)
		if (totallen > 0 && *(marker - 1) == '}')
		{
			strcat(marker, " ");
			totallen++;
			marker++;
		}

		// Compress the loaded buffer
		len = COM_Compress(buffer);

		// Ensure we have enough space in NPCParms
		if (totallen + len >= MAX_NPC_DATA_SIZE)
		{
			G_Error(
				"NPC_LoadParms5: ran out of space before reading %s\n"
				"(you must make the .npc files smaller)",
				hold_char
			);
		}

		// Append compressed data
		strcat(marker, buffer);

		// Free file buffer
		gi.FS_FreeFile(buffer);

		totallen += len;
		marker += len;
	}
}

// -----------------------------------------------------------------------------
// NPC_LoadParms6  (Survival version)
// Loads and concatenates all .npc definition files from ext_data/mod_npcs.
// NOTE: Original version used a 16 KB stack buffer. This version moves that
//       buffer to static storage to avoid MSVC C6262 stack warnings.
// -----------------------------------------------------------------------------
void NPC_LoadParms6()
{
	int npc_ext_fn_len = 0;
	char* buffer = nullptr;

	// Large filename list buffer moved off stack → static storage (BSS)
	static char npc_extension_list_buf[16384];

	int totallen = 0;
	char* marker = NPCParms;
	marker[0] = '\0';

	// Get list of all .npc files in ext_data/mod_npcs
	const int file_cnt = gi.FS_GetFileList(
		"ext_data/mod_npcs",
		".npc",
		npc_extension_list_buf,
		sizeof(npc_extension_list_buf)
	);

	char* hold_char = npc_extension_list_buf;

	for (int i = 0; i < file_cnt; i++, hold_char += npc_ext_fn_len + 1)
	{
		npc_ext_fn_len = (int)strlen(hold_char);

		int len = gi.FS_ReadFile(
			va("ext_data/mod_npcs/%s", hold_char),
			reinterpret_cast<void**>(&buffer)
		);

		if (len == -1)
		{
			gi.Printf("NPC_LoadParms6: error reading file %s\n", hold_char);
			continue;
		}

		// Ensure previous file does not end with '}' (must be a stand‑alone token)
		if (totallen > 0 && *(marker - 1) == '}')
		{
			strcat(marker, " ");
			totallen++;
			marker++;
		}

		// Compress the loaded buffer
		len = COM_Compress(buffer);

		// Ensure we have enough space in NPCParms
		if (totallen + len >= MAX_NPC_DATA_SIZE)
		{
			G_Error(
				"NPC_LoadParms6: ran out of space before reading %s\n"
				"(you must make the .npc files smaller)",
				hold_char
			);
		}

		// Append compressed data
		strcat(marker, buffer);

		// Free file buffer
		gi.FS_FreeFile(buffer);

		totallen += len;
		marker += len;
	}
}

// -----------------------------------------------------------------------------
// NPC_LoadParms7  (Nina version)
// Loads and concatenates all .npc definition files from ext_data/mod_npcs.
// NOTE: Original version used a 16 KB stack buffer. This version moves that
//       buffer to static storage to avoid MSVC C6262 stack warnings.
// -----------------------------------------------------------------------------
void NPC_LoadParms7()
{
	int npc_ext_fn_len = 0;
	char* buffer = nullptr;

	// Large filename list buffer moved off stack → static storage (BSS)
	static char npc_extension_list_buf[16384];

	int totallen = 0;
	char* marker = NPCParms;
	marker[0] = '\0';

	// Get list of all .npc files in ext_data/mod_npcs
	const int file_cnt = gi.FS_GetFileList(
		"ext_data/mod_npcs",
		".npc",
		npc_extension_list_buf,
		sizeof(npc_extension_list_buf)
	);

	char* hold_char = npc_extension_list_buf;

	for (int i = 0; i < file_cnt; i++, hold_char += npc_ext_fn_len + 1)
	{
		npc_ext_fn_len = (int)strlen(hold_char);

		int len = gi.FS_ReadFile(
			va("ext_data/mod_npcs/%s", hold_char),
			reinterpret_cast<void**>(&buffer)
		);

		if (len == -1)
		{
			gi.Printf("NPC_LoadParms7: error reading file %s\n", hold_char);
			continue;
		}

		// Ensure previous file does not end with '}' (must be a stand‑alone token)
		if (totallen > 0 && *(marker - 1) == '}')
		{
			strcat(marker, " ");
			totallen++;
			marker++;
		}

		// Compress the loaded buffer
		len = COM_Compress(buffer);

		// Ensure we have enough space in NPCParms
		if (totallen + len >= MAX_NPC_DATA_SIZE)
		{
			G_Error(
				"NPC_LoadParms7: ran out of space before reading %s\n"
				"(you must make the .npc files smaller)",
				hold_char
			);
		}

		// Append compressed data
		strcat(marker, buffer);

		// Free file buffer
		gi.FS_FreeFile(buffer);

		totallen += len;
		marker += len;
	}
}

// -----------------------------------------------------------------------------
// NPC_LoadParms8  (Vengeance version)
// Loads and concatenates all .npc definition files from ext_data/mod_npcs.
// NOTE: Original version used a 16 KB stack buffer. This version moves that
//       buffer to static storage to avoid MSVC C6262 stack warnings.
// -----------------------------------------------------------------------------
void NPC_LoadParms8()
{
	int npc_ext_fn_len = 0;
	char* buffer = nullptr;

	// Large filename list buffer moved off stack → static storage (BSS)
	static char npc_extension_list_buf[16384];

	int totallen = 0;
	char* marker = NPCParms;
	marker[0] = '\0';

	// Get list of all .npc files in ext_data/mod_npcs
	const int file_cnt = gi.FS_GetFileList(
		"ext_data/mod_npcs",
		".npc",
		npc_extension_list_buf,
		sizeof(npc_extension_list_buf)
	);

	char* hold_char = npc_extension_list_buf;

	for (int i = 0; i < file_cnt; i++, hold_char += npc_ext_fn_len + 1)
	{
		npc_ext_fn_len = (int)strlen(hold_char);

		int len = gi.FS_ReadFile(
			va("ext_data/mod_npcs/%s", hold_char),
			reinterpret_cast<void**>(&buffer)
		);

		if (len == -1)
		{
			gi.Printf("NPC_LoadParms8: error reading file %s\n", hold_char);
			continue;
		}

		// Ensure previous file does not end with '}' (must be a stand‑alone token)
		if (totallen > 0 && *(marker - 1) == '}')
		{
			strcat(marker, " ");
			totallen++;
			marker++;
		}

		// Compress the loaded buffer
		len = COM_Compress(buffer);

		// Ensure we have enough space in NPCParms
		if (totallen + len >= MAX_NPC_DATA_SIZE)
		{
			G_Error(
				"NPC_LoadParms8: ran out of space before reading %s\n"
				"(you must make the .npc files smaller)",
				hold_char
			);
		}

		// Append compressed data
		strcat(marker, buffer);

		// Free file buffer
		gi.FS_FreeFile(buffer);

		totallen += len;
		marker += len;
	}
}
#else
				npc->client->saberStylesKnown |= 1 << n;
				npc->client->ps.fd.saberAnimLevel = n;
				continue;
			}

			// SP NPC keys for beskar armour, dual pistols, and Force-only users.
			if (!Q_stricmp(token, "beskar") || !Q_stricmp(token, "dualPistols") || !Q_stricmp(token, "forceUser"))
			{
				const int flag = !Q_stricmp(token, "beskar") ? NPCAI2_BESKAR
					: !Q_stricmp(token, "dualPistols") ? NPCAI2_DUAL_PISTOLS : NPCAI2_FORCE_USER;
				if (COM_ParseInt(&p, &n))
				{
					SkipRestOfLine(&p);
					continue;
				}
				if (npc->NPC)
				{
					npc->NPC->aiFlags2 |= flag;
				}
				continue;
			}

			// Keys of systems only SP has (factions, gun bash, KOTOR weapons, beskar ...): SP's .npc files, which a
			// mission reads, carry them on most types. MP has nothing to set for them.
			if (!Q_stricmp(token, "friendlyfaction") || !Q_stricmp(token, "enemyfaction")
				|| !Q_stricmp(token, "gunBash") || !Q_stricmp(token, "kotorWeapons") || !Q_stricmp(token, "noKnockback")
				|| !Q_stricmp(token, "blockPointsMax") || !Q_stricmp(token, "blockPointRegenAmount"))
			{
				SkipRestOfLine(&p);
				continue;
			}

			if (!parsingPlayer)
			{
				Com_Printf("WARNING: unknown keyword '%s' while parsing '%s'\n", token, npc_name);
			}
			SkipRestOfLine(&p);
		}
	}

	/*
	Ghoul2 Insert Start
	*/
	if (!md3_model)
	{
		qboolean setTypeBack = qfalse;

		// (2026-12-20, Jace) Jedi Outcast's maps: Kyle in a scripted scene is the player's stand-in (NPC_Kyle and the
		// spawners of "kyle" / "kylejk2": fake_kyle, cinematic12_kyle, cockpit_kyle ... 45 on its maps). He takes the look
		// of the player who leads the game - in a SOLO game, the only one that shows the scenes, the one who started it -
		// as Jedi Academy's stand-in does (NPC_type "player", just below). With no player there yet he stays Kyle.
		// (Jace 2026-12-20) Only with the menus' "Story Gear" off (g_missionStoryGearAuto 0). With it on, the maps go as
		// SP's story, and so does Kyle: the model of his NPC file ("kyle" / "kylejk2").
		// (Jace 2026-12-22) With it on in a SOLO game the player is Kyle himself (g_client.c G_PlayerModelString): every
		// stand-in, "kyle" and "kylejk2", has the player's look then, so the two are always the same.
		if (G_OutcastKyleType(npc_name) && (!g_missionStoryGearAuto.integer || level.missionKyleState > 0)
			&& G_Find(NULL, FOFS(script_targetname), "player"))
		{
			Q_strncpyz(player_model, "player", sizeof player_model);
			customSkin[0] = 0;
		}

		if (Q_stricmp("player", player_model) == 0)
		{
			//set up the playerModel to be the playerModel of the entity with the player script_targetname
			// (a Force Projection copy: its caster, w_force.c)
			extern gentity_t* g_projectionCaster;
			gentity_t* player = g_projectionCaster ? g_projectionCaster : G_Find(NULL, FOFS(script_targetname), "player");
			char* s = NULL;

			if (!player)
			{
				//no players have spawned in yet.  As such, wing it by using jan
				int scan = 0, rgb[3] = { 255, 255, 255 };
				char* s2 = NULL;
				Q_strncpyz(player_model, g_spmodel.string, sizeof player_model);
				s2 = va("%s", g_spmodelrgb.string);
				scan = sscanf(s2, "%i %i %i", &rgb[0], &rgb[1], &rgb[2]);
				*s2 = '\0';
				if (scan != 3)
				{
					rgb[0] = 255;
					rgb[1] = 255;
					rgb[2] = 255;
				}
				if (rgb[0] + rgb[1] + rgb[2] < 100) // too dark
					rgb[0] = rgb[1] = rgb[2] = 255;
				npc->client->ps.customRGBA[0] = rgb[0];
				npc->client->ps.customRGBA[1] = rgb[1];
				npc->client->ps.customRGBA[2] = rgb[2];
			}
			else
			{
				char userinfo[MAX_INFO_STRING] = { 0 };
				trap->GetUserinfo(player->s.number, userinfo, sizeof userinfo);
				Q_strncpyz(player_model, G_PlayerModelString(player->s.number, userinfo), sizeof player_model);
				//copy over the customRGB data
				npc->client->ps.customRGBA[0] = player->client->ps.customRGBA[0];
				npc->client->ps.customRGBA[1] = player->client->ps.customRGBA[1];
				npc->client->ps.customRGBA[2] = player->client->ps.customRGBA[2];
			}

			//parse custom skin if there is one.
			s = Q_strrchr(player_model, '/');
			if (s)
			{
				//model has custom skin
				s++;
				strcpy(customSkin, s);
				s--;
				*s = '\0';
			}
		}

		if (npcSaber1 == 0)
		{
			//use "kyle" for a default then
			npcSaber1 = G_model_index("@Kyle");
			WP_SaberParseParms(DEFAULT_SABER, &npc->client->saber[0]);
		}

		if (npc->client->saber[0].model[0])
		{
			npcSaber1 = NPC_SaberConfigIndex(npc, 0);
		}
		if (npcSaber2 && npc->client->saber[1].model[0])
		{
			npcSaber2 = NPC_SaberConfigIndex(npc, 1);
		}
		npc->s.npcSaber1 = npcSaber1;
		npc->s.npcSaber2 = npcSaber2;

		if (!customSkin[0])
		{
			strcpy(customSkin, "default");
		}

		if (npc->client && npc->client->NPC_class == CLASS_VEHICLE)
		{
			//vehicles want their names fed in as models
			//we put the $ in front to indicate a name and not a model
			strcpy(player_model, va("$%s", npc_name));
		}
		if (npc->client)
		{
			Q_strncpyz(npc->client->modelname, player_model, sizeof npc->client->modelname);	// G_SaberBlasterKyleModel
		}
		SetupGameGhoul2Model(npc, player_model, customSkin);

		if (!npc->NPC_type)
		{
			//just do this for now so NPC_Precache can see the name.
			npc->NPC_type = (char*)npc_name;
			setTypeBack = qtrue;
		}

		NPC_Precache(npc); //this will just soundindex some values for sounds on the client,

		if (setTypeBack)
		{
			//don't want this being set if we aren't ready yet.
			npc->NPC_type = NULL;
		}
	}
	else
	{
		npc->s.modelIndex = G_model_index(va("models/players/%s/lower.md3", player_model));
	}

	return qtrue;
}

#define NPC_MP_FOLDER "ext_data/mpnpcs"
#define NPC_SP_FOLDERS "ext_data/npcs", "ext_data/jkonpcs" // SJE SP's NPCs, with its Jedi Outcast (and Dark Forces) ones
char npcParseBuffer[MAX_NPC_DATA_SIZE];

/*
-------------------------
SP's NPC definitions in MP (2026-11-18; all of them in a mission since 2026-12-09, DH: "as in SP")

MP's NPCs come from NPC_MP_FOLDER. Its values are made for MP's fights: SJE's stormtroopers have 10 health (SP's 60),
Alora 10 (SP 300), the Galak mech 100 (SP 1000), its "mouse" is a Reborn with a red saber, imperials and probes have
other guns and voices. A mission is played as SP plays it, so in a mission (g_missionSPNPCs 1; 2: in any game;
0: never) SP's folder is read into a buffer of its own and an NPC type is looked for there first. Outside missions
nothing changes: MP's folder only, and a type it does not have (an SP cutscene actor, MD's _jk2 troopers) is looked
for in SP's folder when one is spawned, and added (NPC_AddMissingParms).
-------------------------
*/
static char npcSPParms[MAX_NPC_DATA_SIZE]; // SP's NPC definitions, read in a mission only
static int npcSPParmsLen;

// a Jedi Outcast game, as SP's is_outcast_map(): a JKO map, SP or MP (G_IsOutcastMap, 2026-12-12). (Not com_outcast:
// MP sets it from the map in G_InitGame, after the NPC files are read - before that it is still the last map's)
qboolean NPC_OutcastGame(void)
{
	return G_OutcastMapNow();
}

// SP's NPC folders in the order this game reads them: in a Jedi Outcast game its JKO ones first (SP reads only those
// in JKO, NPC_LoadParms1), with SP's main folder after them for a type they don't have
enum { NPC_SP_FOLDER_COUNT = 2 };

static const char* const* NPC_SPFolders(void)
{
	static const char* jka[] = { "ext_data/npcs", "ext_data/jkonpcs" };
	static const char* jko[] = { "ext_data/jkonpcs", "ext_data/npcs" };

	return NPC_OutcastGame() ? jko : jka;
}

// qtrue: this game takes its NPCs as SP defines them
qboolean NPC_UseSPParms(void)
{
	return g_missionSPNPCs.integer > 0 && (g_missionSPNPCs.integer >= 2 || level.gametype == GT_SINGLE_PLAYER);
}

// one folder's .npc files added to dest[totallen], up to room bytes (must_fit: an error if one doesn't fit, as
// before; else it is left out); returns the new length
static int NPC_LoadParmsFolder(char* dest, const char* folder, int totallen, const int room, const qboolean must_fit)
{
	// static: too big for the stack, and BG_Alloc is never freed: asked for on every call, this ran the pool dry
	static char npcExtensionListBuf[16384];
	int npcExtFNLen = 0;
	char* marker = dest + totallen;
	char* holdChar = npcExtensionListBuf;
	const int fileCnt = trap->FS_GetFileList(folder, ".npc", npcExtensionListBuf, sizeof npcExtensionListBuf);
	int i = 0;

	*marker = 0;
	for (i = 0; i < fileCnt; i++, holdChar += npcExtFNLen + 1)
	{
		fileHandle_t f = 0;
		int len = 0;

		npcExtFNLen = strlen(holdChar);

		len = trap->FS_Open(va("%s/%s", folder, holdChar), &f, FS_READ);
		if (len == -1 || !f)
		{
			Com_Printf("NPC_LoadParms: error reading file %s\n", holdChar);
			continue;
		}

		// Check space
		if (totallen + len + 1 >= room || len >= MAX_NPC_DATA_SIZE)
		{
			trap->FS_Close(f);
			if (must_fit)
			{
				trap->Error(ERR_DROP,
					"NPC_LoadParms: ran out of space before reading %s\n(you must make the .npc files smaller)",
					holdChar);
			}
			Com_Printf(S_COLOR_YELLOW "NPC_LoadParms: no room for %s/%s, left out\n", folder, holdChar);
			continue;
		}

		// Read file
		trap->FS_Read(npcParseBuffer, len, f);
		npcParseBuffer[len] = 0;
		trap->FS_Close(f);

		// Compress
		len = COM_Compress(npcParseBuffer);

		// Append to dest
		strcat(marker, npcParseBuffer);
		strcat(marker, "\n");
		len++;

		totallen += len;
		marker = dest + totallen;
	}
	return totallen;
}

static int npcParmsLen; // NPCParms' length
static char npcMissing[64][MAX_QPATH]; // types not found in NPC_SP_FOLDERS either
static int npcNumMissing;

// Load NPC extension files from NPC_MP_FOLDER into NPCParms, and in a mission SP's into npcSPParms.
void NPC_LoadParms(void)
{
	NPCParms[0] = 0;
	npcSPParms[0] = 0;
	npcSPParmsLen = 0;
	npcNumMissing = 0;
	if (NPC_UseSPParms())
	{
		// SJE: SP's folders in turn (ext_data/npcs, then its Jedi Outcast ones); the first one of a name is the one used
		const char* const* spFolders = NPC_SPFolders(); // (a JKO game: its JKO NPCs first, 2026-12-12)
		for (int f = 0; f < NPC_SP_FOLDER_COUNT; f++)
		{
			npcSPParmsLen = NPC_LoadParmsFolder(npcSPParms, spFolders[f], npcSPParmsLen, MAX_NPC_DATA_SIZE, qfalse);
		}
		Com_Printf("NPC_LoadParms: NPCs as SP defines them (%s + %s, %d bytes; g_missionSPNPCs)\n",
			spFolders[0], spFolders[1], npcSPParmsLen);
	}
	npcParmsLen = NPC_LoadParmsFolder(NPCParms, NPC_MP_FOLDER, 0, MAX_NPC_DATA_SIZE, qtrue);
}

// the block of an NPC type in a buffer of .npc text: points behind its name, at the "{" (NULL: not in there)
static const char* NPC_FindParms(const char* buffer, const char* npc_name)
{
	const char* p = buffer;

	COM_BeginParseSession("NPC_FindParms");
	while (p)
	{
		const char* token = COM_ParseExt(&p, qtrue);

		if (token[0] == 0)
		{
			return NULL;
		}
		if (!Q_stricmp(token, npc_name))
		{
			return p;
		}
		SkipBracedSection(&p, 0);
	}
	return NULL;
}

// where an NPC type is defined: in a mission SP's definition first, then MP's own, then (a type MP does not have)
// SP's file, added to NPCParms. The caller begins its own parse session after this.
static const char* NPC_ParmsFor(const char* npc_name)
{
	const char* p = NULL;

	// (2026-12-20) Not the Force Projection copies: MP's own code makes them (w_force.c SJE_SpawnProjection) from MP's
	// own definition, a Jedi with a saber. SP's file has the same three names (ext_data/npcs/projection.npc) for SP's
	// code, which arms its copy itself and gives no weapon line. Taken in a mission since the SP definitions came first
	// (2026-12-09), the copy stood there with no weapon and never fought.
	if (npcSPParmsLen > 0 && Q_stricmpn(npc_name, "projection_", 11))
	{
		p = NPC_FindParms(npcSPParms, npc_name);
	}
	if (!p)
	{
		p = NPC_FindParms(NPCParms, npc_name);
	}
	if (!p && NPC_AddMissingParms(npc_name))
	{
		p = NPC_FindParms(NPCParms, npc_name);
	}
	return p;
}

// The force power levels an NPC type's definition gives (its FP_ lines, read as NPC_ParseParms reads them: capped to
// 0..5) put in levels[]; a power it has no line for is left as it is. Returns how many FP_ lines it has (0: none, or
// no such NPC type). Missions: a player's force powers are his character's (G_MissionCharacterForce).
int NPC_ForceLevelsOf(const char* npc_name, int levels[NUM_FORCE_POWERS])
{
	const char* p = npc_name && npc_name[0] ? NPC_ParmsFor(npc_name) : NULL;
	int count = 0;

	COM_BeginParseSession("NPC_ForceLevelsOf");
	if (!p || BG_ParseLiteral(&p, "{"))
	{
		return 0;
	}
	while (1)
	{
		const char* token = COM_ParseExt(&p, qtrue);
		int n = 0;

		if (!token[0] || !Q_stricmp(token, "}"))
		{
			break;
		}
		const int fp = GetIDForString(FPTable, token);
		if (fp < FP_FIRST || fp >= NUM_FORCE_POWERS || COM_ParseInt(&p, &n))
		{
			SkipRestOfLine(&p); // another key and its value(s)
			continue;
		}
		levels[fp] = n > 5 ? 5 : n < 0 ? 0 : n;
		count++;
	}
	return count;
}

// The look of an NPC type as a player's model string, "folder" or "folder/skin" (its definition's playerModel and
// customSkin); qfalse: no such NPC type, or it wears the player's own model (2026-12-22, G_PlayerModelString)
qboolean NPC_LookOf(const char* npc_name, char* model, const int modelSize)
{
	const char* p = npc_name && npc_name[0] ? NPC_ParmsFor(npc_name) : NULL;
	char folder[MAX_QPATH] = { 0 };
	char skin[MAX_QPATH] = { 0 };

	COM_BeginParseSession("NPC_LookOf");
	if (!p || BG_ParseLiteral(&p, "{"))
	{
		return qfalse;
	}
	while (1)
	{
		const char* token = COM_ParseExt(&p, qtrue);
		const char* value = NULL;

		if (!token[0] || !Q_stricmp(token, "}"))
		{
			break;
		}
		char* which = !Q_stricmp(token, "playerModel") ? folder : !Q_stricmp(token, "customSkin") ? skin : NULL;
		if (!which || COM_ParseString(&p, &value))
		{
			SkipRestOfLine(&p); // another key and its value(s)
			continue;
		}
		Q_strncpyz(which, value, MAX_QPATH);
	}
	if (!folder[0] || !Q_stricmp(folder, "player"))
	{
		return qfalse;
	}
	Com_sprintf(model, modelSize, skin[0] ? "%s/%s" : "%s", folder, skin);
	return qtrue;
}

// The side of an NPC type: its definition's playerTeam and enemyTeam, each left as it is if there is no such line.
// Missions: the players are on the side of the character a script makes them (g_ICARUScb.c SET_PLAYERMODEL, 2026-12-21).
void NPC_TeamsOf(const char* npc_name, int* team, int* enemy)
{
	const char* p = npc_name && npc_name[0] ? NPC_ParmsFor(npc_name) : NULL;

	COM_BeginParseSession("NPC_TeamsOf");
	if (!p || BG_ParseLiteral(&p, "{"))
	{
		return;
	}
	while (1)
	{
		const char* token = COM_ParseExt(&p, qtrue);
		const char* value = NULL;

		if (!token[0] || !Q_stricmp(token, "}"))
		{
			break;
		}
		int* which = !Q_stricmp(token, "playerTeam") ? team : !Q_stricmp(token, "enemyTeam") ? enemy : NULL;
		if (!which || COM_ParseString(&p, &value))
		{
			SkipRestOfLine(&p); // another key and its value(s)
			continue;
		}
		const int named = G_NPCTeamForName(value);
		if (named >= 0)
		{
			*which = named;
		}
	}
}

// an NPC type NPCParms doesn't have, looked for in SP's NPC folders and added to NPCParms; qtrue: it's there now
qboolean NPC_AddMissingParms(const char* npc_name)
{
	const char* const* folders = NPC_SPFolders(); // (a JKO game: its JKO NPCs first, 2026-12-12)
	static char npcMissingListBuf[16384];
	int i = 0, k = 0;

	if (!npc_name || !npc_name[0] || !Q_stricmp(npc_name, "random"))
	{
		return qfalse;
	}
	for (i = 0; i < npcNumMissing; i++)
	{
		if (!Q_stricmp(npcMissing[i], npc_name))
		{
			return qfalse; // looked for already
		}
	}

	for (k = 0; k < NPC_SP_FOLDER_COUNT; k++)
	{
		int npcExtFNLen = 0;
		char* holdChar = npcMissingListBuf;
		const int fileCnt = trap->FS_GetFileList(folders[k], ".npc", npcMissingListBuf, sizeof npcMissingListBuf);

		for (i = 0; i < fileCnt; i++, holdChar += npcExtFNLen + 1)
		{
			fileHandle_t f = 0;
			const int len = trap->FS_Open(va("%s/%s", folders[k], holdChar), &f, FS_READ);
			const char* p = NULL;

			npcExtFNLen = strlen(holdChar);
			if (!f)
			{
				continue;
			}
			if (len <= 0 || len >= MAX_NPC_DATA_SIZE)
			{
				trap->FS_Close(f);
				continue;
			}
			trap->FS_Read(npcParseBuffer, len, f);
			npcParseBuffer[len] = 0;
			trap->FS_Close(f);
			COM_Compress(npcParseBuffer);

			p = npcParseBuffer;
			COM_BeginParseSession("NPC_AddMissingParms");
			while (p)
			{
				const char* token = COM_ParseExt(&p, qtrue);
				const char* block = NULL;

				if (!token[0])
				{
					break;
				}
				if (Q_stricmp(token, npc_name))
				{
					SkipBracedSection(&p, 0);
					continue;
				}
				// found it: "name { ... }" added to NPCParms
				block = p;
				SkipBracedSection(&p, 0);
				if (p && p > block)
				{
					const int name_len = strlen(npc_name);
					const int block_len = p - block;

					if (npcParmsLen + name_len + block_len + 3 >= MAX_NPC_DATA_SIZE)
					{
						Com_Printf(S_COLOR_YELLOW "NPC_AddMissingParms: no room for NPC '%s'\n", npc_name);
						return qfalse;
					}
					NPCParms[npcParmsLen++] = '\n';
					memcpy(NPCParms + npcParmsLen, npc_name, name_len);
					npcParmsLen += name_len;
					memcpy(NPCParms + npcParmsLen, block, block_len);
					npcParmsLen += block_len;
					NPCParms[npcParmsLen++] = '\n';
					NPCParms[npcParmsLen] = 0;
					Com_Printf("NPC '%s' isn't in %s: using %s/%s\n", npc_name, NPC_MP_FOLDER, folders[k], holdChar);
					return qtrue;
				}
				break;
			}
		}
	}

	if (npcNumMissing < (int)ARRAY_LEN(npcMissing))
	{
		Q_strncpyz(npcMissing[npcNumMissing++], npc_name, sizeof npcMissing[0]);
	}
	return qfalse;
}

extern void npc_shadow_trooper_precache(void);
extern void NPC_Gonk_Precache(void);
extern void NPC_Mouse_Precache(void);
extern void NPC_Seeker_Precache(void);
extern void NPC_Remote_Precache(void);
extern void NPC_R2D2_Precache(void);
extern void NPC_R5D2_Precache(void);
extern void NPC_Probe_Precache(void);
extern void NPC_Interrogator_Precache(void);
extern void NPC_MineMonster_Precache(void);
extern void NPC_Howler_Precache(void);
extern void NPC_Rancor_Precache(void);
extern void NPC_MutantRancor_Precache(void);
extern void NPC_MutantRancor_Precache(void);
extern void NPC_Wampa_Precache(void);
extern void NPC_ATST_Precache(void);
extern void NPC_Sentry_Precache(void);
extern void NPC_Mark1_Precache(void);
extern void NPC_Mark2_Precache(void);
extern void NPC_Protocol_Precache(void);
extern void Boba_Precache(void);
extern void RT_Precache(void);
extern void SandCreature_Precache(void);
extern void NPC_TavionScepter_Precache(void);
extern void NPC_TavionSithSword_Precache(void);
extern void npc_rosh_dark_precache(void);
extern void NPC_Tusken_Precache(void);
extern void NPC_Saboteur_Precache(void);
extern void npc_cultist_destroyer_precache(void);
extern void NPC_GalakMech_Precache(void);

void NPC_Tusken_Precache(void)
{
	for (int i = 1; i < 5; i++)
	{
		G_SoundIndex(va("sound/weapons/tusken_staff/stickhit%d.wav", i));
	}
}
#endif
