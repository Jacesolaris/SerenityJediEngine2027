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

#pragma once

#ifdef SP_GAME
// bg_public.h -- definitions shared by both the server game and client game modules
#include "game/weapons.h"
#include "game/g_items.h"
#include "game/teams.h"
#include "game/statindex.h"
#else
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

// bg_public.h -- definitions shared by both the server game and client game modules

// because games can change separately from the main system version, we need a
// second version that must match between game and cgame

#include "game/bg_weapons.h"
#include "game/anims.h"
#include "game/bg_vehicles.h"
#include <qcommon\q_shared.h>
#include <qcommon\q_math.h>
#include <qcommon\q_platform.h>
#include "game/surfaceflags.h"

//these two defs are shared now because we do clientside ent parsing
#define	MAX_SPAWN_VARS			64
#define	MAX_SPAWN_VARS_CHARS	4096

#define	GAME_VERSION		"SerenityJediEngine2027"
#endif

// Wall-run (Fallen Order style): the run lasts as long as its animation, which plays at this speed (slower = longer)
#define WALL_RUN_ANIM_SCALE	0.75f
#ifndef SP_GAME
#define LONG_LEAP_START_ANIM_SCALE	4.0f	// force long leap start anim speed: SP plays it under force speed 3 (timescale 0.25) - see PM_SaberStartTransAnim
#endif
#define WALL_RUN_SINK_TIME	600		// ms before the end of the run: from here the player sinks slowly
#define WALL_RUN_SINK_SPEED	60.0f		// (units per second)
#define WALL_RUN_CHAIN_DIST	40.0f		// wall-to-wall jump: a wall this close on the far side starts a new wall-run
#define WALL_RUN_FLIP_PUSH	250.0f		// jumping off a wall-run: sideways push (was 150)
#define WALL_RUN_FLIP_LIFT	120.0f		// and at least this upward speed
#define DOUBLE_JUMP_VELOCITY	300.0f		// double jump (Fallen Order style): upward speed of the second jump
#define DOUBLE_JUMP_MAX_RISE	(JUMP_VELOCITY * 0.5f)	// double jump: only while rising slower than this (second half of the rise, never falling)
#define AIR_DASH_SPEED			400.0f		// air dash (Jedi Survivor style): horizontal speed of the dash
#define AIR_DASH_TIME			250			// air dash: ms it holds that speed and the height (then falls normally)
#ifndef SP_GAME
#define AIR_DASH_MIN_HEIGHT		24.0f		// air dash: only this high above the ground (just above a step, so running down steps doesn't air dash)
#endif
#define AIR_WALL_RUN_REACH		28.0f		// wall-run from the air: a wall this close to the side catches the player
#define AIR_WALL_RUN_MIN_SPEED	150.0f		// wall-run from the air: horizontal speed needed
#define AIR_WALL_RUN_MAX_FALL	300.0f		// wall-run from the air: not when falling faster than this

#define DEFAULT_SABER			"Kyle"
#define DEFAULT_SABER_NAME		"lightsaber"
#define DEFAULT_SABER_STAFF		"dual_1"
#define DEFAULT_SABER_MODEL		"models/weapons2/saber/saber_w.glm"
#define	DEFAULT_MODEL			"kyle"
#define DEFAULT_MODEL_FEMALE	"jan"
#define DEFAULT_BACKHANDSABER_MODEL		"models/weapons2/saber_B/saber_B.glm"

#ifdef SP_GAME
constexpr auto DEFAULT_GRAVITY = 800;
constexpr auto GIB_HEALTH = -40;
constexpr auto ARMOR_PROTECTION = 0.40;

constexpr auto MAX_ITEMS = 256;

constexpr auto RANK_TIED_FLAG = 0x4000;

constexpr auto DEFAULT_SHOTGUN_SPREAD = 700;
constexpr auto DEFAULT_SHOTGUN_COUNT = 11;

constexpr auto ITEM_RADIUS = 15; // item sizes are needed for client side pickup detection;

//Player sizes
extern float DEFAULT_MINS_0;
extern float DEFAULT_MINS_1;
extern float DEFAULT_MAXS_0;
extern float DEFAULT_MAXS_1;
extern float DEFAULT_PLAYER_RADIUS;

constexpr auto DEFAULT_MINS_2 = -24;
constexpr auto DEFAULT_MAXS_2 = 40; // was 32, but too short for player;
constexpr auto CROUCH_MAXS_2 = 16;

constexpr auto ATST_MINS0 = -40;
constexpr auto ATST_MINS1 = -40;
constexpr auto ATST_MINS2 = -24;
constexpr auto ATST_MAXS0 = 40;
constexpr auto ATST_MAXS1 = 40;
constexpr auto ATST_MAXS2 = 248;

//Player viewheights
constexpr auto STANDARD_VIEWHEIGHT_OFFSET = -4;
constexpr auto DEAD_VIEWHEIGHT = -16;
//Player movement values
constexpr auto MIN_WALK_NORMAL = 0.7; // can't walk on very steep slopes;
constexpr auto JUMP_VELOCITY = 225; // 270;

#define	STEPSIZE			18

#define DEFAULT_BACKHANDSABER_MODEL		"models/weapons2/saber_B/saber_B.glm"

constexpr auto FATIGUEDTHRESHHOLD = .1;

constexpr auto FATIGUE_JUMP = 1;
constexpr auto FATIGUE_SABERBLOCK = 1;
constexpr auto FATIGUE_BOLTBLOCK = 1;
constexpr auto FATIGUE_MELEE = 2;
constexpr auto FATIGUE_SABERATTACK = 1;
constexpr auto FATIGUE_BLOCKED = 1;
constexpr auto FATIGUE_SABERTRANS = 1;
constexpr auto FATIGUE_BACKBLOCK = 2;
constexpr auto FATIGUE_DUALSABERTRANS = 2;
constexpr auto FATIGUE_BACKFLIP = 3;
constexpr auto FATIGUE_KICKHIT = 10;
constexpr auto FATIGUE_GROUNDATTACK = 3;
constexpr auto FATIGUE_AUTOSABERDEFENSE = 2;
constexpr auto FATIGUE_SPECIALMOVE = 2;
constexpr auto FATIGUE_AUTOBOLTBLOCK = 2;
constexpr auto FATIGUE_ATTACKFAKE = 2;
constexpr auto FATIGUE_DODGE = 45;
constexpr auto FATIGUE_DODGEING = 40;
constexpr auto FATIGUE_DODGEINGBOT = 70;
constexpr auto FATIGUE_AUTOSABERBOLTBLOCK = 1;
constexpr auto FATIGUE_BLOCKPOINTDRAIN = 5;
constexpr auto FATIGUE_BP_ABSORB = 2;

constexpr auto FLAG_FATIGUED = 1;
constexpr auto FLAG_DODGEROLL = 2;
constexpr auto FLAG_ATTACKFAKE = 3;
constexpr auto FLAG_SLOWBOUNCE = 4;
constexpr auto FLAG_OLDSLOWBOUNCE = 5;
constexpr auto FLAG_SABERLOCK_ATTACKER = 6;
constexpr auto FLAG_FLAMETHROWER = 7;
constexpr auto FLAG_PARRIED = 8;
constexpr auto FLAG_PREBLOCK = 9;
constexpr auto FLAG_BLOCKED = 10;
constexpr auto FLAG_BLOCKING = 11;
constexpr auto FLAG_BLOCKDRAINED = 12;
constexpr auto FLAG_FROZEN = 13;
constexpr auto FLAG_BLOCKEDBOUNCE = 14;
constexpr auto FLAG_WRISTBLASTER = 15;
constexpr auto FLAG_TIMEDBLOCK = 16;
constexpr auto FLAG_NPCBLOCKING = 17;
constexpr auto FLAG_DASHING = 18;
constexpr auto FLAG_ATTACKFATIGUE = 19;
constexpr auto FLAG_MBLOCKBOUNCE = 20;
constexpr auto FLAG_PERFECTBLOCK = 21;

constexpr auto DODGE_BOLTBLOCK = 1; //standard DP cost to block a missile bolt;
constexpr auto DODGE_BOWCASTERBLOCK = 2;
constexpr auto DODGE_TUSKENBLOCK = 3;
constexpr auto DODGE_REPEATERBLOCK = 1;
//the cost of blocking repeater shots is lower since the repeater shoots much faster.;
constexpr auto BLASTERMISHAPLEVEL_MAX = 16;
constexpr auto BLASTERMISHAPLEVEL_FULL = 15;
constexpr auto BLASTERMISHAPLEVEL_FOURTEEN = 14;
constexpr auto BLASTERMISHAPLEVEL_OVERLOAD = 13;
constexpr auto BLASTERMISHAPLEVEL_TWELVE = 12;
constexpr auto BLASTERMISHAPLEVEL_ELEVEN = 11;
constexpr auto BLASTERMISHAPLEVEL_HEAVYER = 10;
constexpr auto BLASTERMISHAPLEVEL_HALF = 9;
constexpr auto BLASTERMISHAPLEVEL_HEAVY = 8;
constexpr auto BLASTERMISHAPLEVEL_MEDIUM = 7;
constexpr auto BLASTERMISHAPLEVEL_LIGHT = 5;
constexpr auto BLASTERMISHAPLEVEL_THREE = 3;
constexpr auto BLASTERMISHAPLEVEL_TWO = 2;
constexpr auto BLASTERMISHAPLEVEL_MIN = 1;
constexpr auto BLASTERMISHAPLEVEL_NONE = 0;

constexpr auto MISHAPLEVEL_OVERLOAD = 16;
constexpr auto MISHAPLEVEL_MAX = 15;
constexpr auto MISHAPLEVEL_FULL = 14;
constexpr auto MISHAPLEVEL_THIRTEEN = 13;
constexpr auto MISHAPLEVEL_HUDFLASH = 12;
constexpr auto MISHAPLEVEL_ELEVEN = 11;
constexpr auto MISHAPLEVEL_TEN = 10;
constexpr auto MISHAPLEVEL_NINE = 9;
constexpr auto MISHAPLEVEL_HEAVY = 8;
constexpr auto MISHAPLEVEL_SEVEN = 7;
constexpr auto MISHAPLEVEL_SIX = 6;
constexpr auto MISHAPLEVEL_LIGHT = 5;
constexpr auto MISHAPLEVEL_PAIN = 5;
constexpr auto MISHAPLEVEL_FOUR = 4;
constexpr auto MISHAPLEVEL_THREE = 3;
constexpr auto MISHAPLEVEL_TWO = 2;
constexpr auto MISHAPLEVEL_MIN = 1;
constexpr auto MISHAPLEVEL_NONE = 0;

constexpr auto BLOCK_POINTS_MAX = 100;
constexpr auto BLOCKPOINTS_FULL = 90;
constexpr auto BLOCKPOINTS_MISSILE = 75;
constexpr auto BLOCKPOINTS_KNOCKAWAY = 65;
constexpr auto BLOCKPOINTS_HALF = 50;
constexpr auto BLOCKPOINTS_FOURTY = 40;
constexpr auto BLOCKPOINTS_THIRTY = 30;
constexpr auto BLOCKPOINTS_TWENTYFIVE = 25;
constexpr auto BLOCKPOINTS_FATIGUE = 20;
constexpr auto BLOCKPOINTS_FIFTEEN = 15;
constexpr auto BLOCKPOINTS_TWELVE = 12;
constexpr auto BLOCKPOINTS_TEN = 10;
constexpr auto BLOCKPOINTS_WARNING = 7;
constexpr auto BLOCKPOINTS_FIVE = 5;
constexpr auto BRYAR_MAX_CHARGE = 5;
constexpr auto BLOCKPOINTS_DANGER = 4;
constexpr auto BLOCKPOINTS_THREE = 3;
constexpr auto BLOCKPOINTS_FAIL = 2;
constexpr auto BLOCK_POINTS_MIN = 1;

constexpr auto DEFAULT_BLOCK_TIME_MAX_MILLISECONDS = 300;

#define BRYAR_PISTOL_ALT_DPDAMAGE			DODGE_BOLTBLOCK			//minimum DP damage of bryar secondary
#define BRYAR_PISTOL_ALT_DPMAXDAMAGE		DODGE_BOLTBLOCK*1.5		//maximum DP damage of bryar secondary
#define FATIGUE_CARTWHEEL		-FATIGUE_JUMP + 3
#define FATIGUE_CARTWHEEL_ATARU -FATIGUE_JUMP + 1
#define FATIGUE_JUMPATTACK		-FATIGUE_JUMP + 4

/*
===================================================================================

PMOVE MODULE

The pmove code takes a player_state_t and a usercmd_t and generates a new player_state_t
and some other output data.  Used for local prediction on the client game and true
movement on the server game.
===================================================================================
*/

using pmtype_t = enum
{
	PM_NORMAL,
#else
#define DEFAULT_REDTEAM_NAME	"Empire"
#define DEFAULT_BLUETEAM_NAME	"Rebellion"

#define CURRENT_SJE_CLIENTVERSION		"Day-25,Month-12,Year-26,BuildNum-01" // build date

#define	STEPSIZE		18

#define DEFAULT_FORCEPOWERS	"5-1-000000000000000000"
#define DEFAULT_FORCEPOWERS_LEN (22) // numPowers + rank + side + separators
// the longest forcepowers string: one digit per power, the ported SP powers (FP_STASIS ..) after the 18 JKA ones.
// Strings from DEFAULT_FORCEPOWERS_LEN (JKA configs, bots, .fcf files: the new powers are 0) up to this are valid.
#define FORCEPOWERS_MAX_LEN (5 + NUM_FORCE_POWERS) // + 1: a two-digit rank (the kyo / shinya bots: "15-2-...")
//"rank-side-heal.lev.speed.push.pull.tele.grip.lightning.rage.protect.absorb.teamheal.teamforce.drain.see"

#define	DEFAULT_GRAVITY		800
#define	GIB_HEALTH			-40
#define ARMOR_PROTECTION		0.50 // Shields only stop 50% of armor-piercing dmg
#define ARMOR_REDUCTION_FACTOR	0.50 // Certain damage doesn't take off armor as efficiently

#define	JUMP_VELOCITY		225//270

#define	MAX_ITEMS			256

#define	RANK_TIED_FLAG		0x4000

#define	ITEM_RADIUS			15		// item sizes are needed for client side pickup detection

#define	SCORE_NOT_PRESENT	-9999	// for the CS_SCORES[12] when only one player is present

#define	VOTE_TIME			30000	// 30 seconds before vote times out

#define DEFAULT_MINS_2		-24
#define DEFAULT_MAXS_2		40
#define CROUCH_MAXS_2		16
#define	STANDARD_VIEWHEIGHT_OFFSET -4

// an actor's model is drawn even far from his origin (SET_RENDER_CULL_RADIUS; 2026-12-21): the net field for the radius
// (entityState_t g2radius) holds 255 at the most, so this value stands for SP's largest one
#define G2RADIUS_FAR	254
#define G2RADIUS_FAR_UNITS	1000.0f

#define	MINS_Z				-24
#define	DEFAULT_VIEWHEIGHT	(DEFAULT_MAXS_2+STANDARD_VIEWHEIGHT_OFFSET)//26
#define CROUCH_VIEWHEIGHT	(CROUCH_MAXS_2+STANDARD_VIEWHEIGHT_OFFSET)//12
#define	DEAD_VIEWHEIGHT		-16

#define MAX_CLIENT_SCORE_SEND 20

#define DODGE_PARTIAL		.5
//Default amount of Maximum dodge
#define	DODGE_MAX			100
//The Fatigue (Force) Points to Dodge Points Ratio
#define	DODGE_FATIGUE		6
//The minimum damage level at which dodge works
#define DODGE_MINDAM		20
//Velocity at which you hop away from continued damage
#define DODGE_HOP			g_speed.value
//Distance at which Dodge Saber Blocks occur
#define	DODGE_SABDIST		200
//the level below which DP is critical (for the DP meterand desperation regen, etc)
#define	DODGE_CRITICALLEVEL	   35
#define SKILL_DP_PER_SKILL				200	//the number of DP damage a player has to cause before they get 1 skill point
#define SKILL_HP_PER_SKILL				200	//the number of HP damage a player has to cause before they get 1 skill point
#define FLAMETHROWER_FUELCOST 3		//fuel cost of flamethrower per hit trace
//as part of this fix I'm giving some defines for the ghoul2 model indexes.
#define		G2MODEL_PLAYER				0
#define		G2MODEL_INUSE_WEAPON1		1
#define		G2MODEL_INUSE_WEAPON2		2
#define		G2MODEL_JETPACK				3

//
// config strings are a general means of communicating variable length strings
// from the server to all connected clients.
//

// CS_SERVERINFO and CS_SYSTEMINFO are defined in q_shared.h
#define	CS_MUSIC				2
#define	CS_MESSAGE				3		// from the map worldspawn's message field
#define	CS_MOTD					4		// g_motd string for server message of the day
#define	CS_WARMUP				5		// server time when the match will be restarted
#define	CS_SCORES1				6
#define	CS_SCORES2				7
#define CS_VOTE_TIME			8
#define CS_VOTE_STRING			9
#define	CS_VOTE_YES				10
#define	CS_VOTE_NO				11

#define CS_TEAMVOTE_TIME		12
#define CS_TEAMVOTE_STRING		14
#define	CS_TEAMVOTE_YES			16
#define	CS_TEAMVOTE_NO			18

#define	CS_GAME_VERSION			20
#define	CS_LEVEL_START_TIME		21		// so the timer only shows the current level
#define	CS_INTERMISSION			22		// when 1, fraglimit/timelimit has been hit and intermission will start in a second or two
#define CS_FLAGSTATUS			23		// string indicating flag status in CTF
#define CS_SHADERSTATE			24
#define CS_BOTINFO				25

#define	CS_ITEMS				27		// string of 0's and 1's that tell which items are present

#define CS_CLIENT_JEDIMASTER	28		// current jedi master
#define CS_CLIENT_DUELWINNER	29		// current duel round winner - needed for printing at top of scoreboard
#define CS_CLIENT_DUELISTS		30		// client numbers for both current duelists. Needed for a number of client-side things.
#define CS_CLIENT_DUELHEALTHS	31		// nmckenzie: DUEL_HEALTH.  Hopefully adding this cs is safe and good?
#define CS_GLOBAL_AMBIENT_SET	32

#define CS_AMBIENT_SET			37

#define CS_SIEGE_STATE			(CS_AMBIENT_SET+MAX_AMBIENT_SETS)
#define CS_SIEGE_OBJECTIVES		(CS_SIEGE_STATE+1)
#define CS_SIEGE_TIMEOVERRIDE	(CS_SIEGE_OBJECTIVES+1)
#define CS_SIEGE_WINTEAM		(CS_SIEGE_TIMEOVERRIDE+1)
#define CS_SIEGE_ICONS			(CS_SIEGE_WINTEAM+1)

#define	CS_MODELS				(CS_SIEGE_ICONS+1)
#define	CS_SKYBOXORG			(CS_MODELS+MAX_MODELS)		//rww - skybox info
#define	CS_SOUNDS				(CS_SKYBOXORG+1)
#define CS_ICONS				(CS_SOUNDS+MAX_SOUNDS)
#define	CS_PLAYERS				(CS_ICONS+MAX_ICONS)
/*
Ghoul2 Insert Start
*/
#define CS_G2BONES				(CS_PLAYERS+MAX_CLIENTS)
//rww - used to be CS_CHARSKINS, but I have eliminated the need for that.
/*
Ghoul2 Insert End
*/
#define CS_LOCATIONS			(CS_G2BONES+MAX_G2BONES)
#define CS_PARTICLES			(CS_LOCATIONS+MAX_LOCATIONS)
#define CS_EFFECTS				(CS_PARTICLES+MAX_LOCATIONS)
#define	CS_LIGHT_STYLES			(CS_EFFECTS + MAX_FX)

//rwwRMG - added:
#define CS_TERRAINS				(CS_LIGHT_STYLES + (MAX_LIGHT_STYLES*3))
#define CS_BSP_MODELS			(CS_TERRAINS + MAX_TERRAINS)

#define CS_CAMERA				(CS_BSP_MODELS + MAX_SUB_BSP)
#define CS_CLOTH_ZONES			(CS_CAMERA + 1)	// the map's active pushers as boxes of moving air for mesh cloth (cg_clothFans)
#define CS_BREATH				(CS_CLOTH_ZONES + 1)	// an SP map's "breath" (worldspawn): 0 none, 1 cold breath + bubbles under water, 2 cold breath, 3 bubbles
#define CS_MAP_STATICS			(CS_BREATH + 1)	// the map's crates (misc_model_static) the server made things of: "<number> <brush> ..." each, ';' between (g_things.c)
#define CS_MAP_CRATES			(CS_MAP_STATICS + 1)	// the map's big crates of brushes (md_brushcrates.h): "" off; "+" on, then "<crate>:<entity>;" each the server made a thing of (g_things.c)
#define CS_NPC_NAMES			(CS_MAP_CRATES + 1)	// the NPCs' names for the crosshair (NPC_spawn.c NPC_NameUpdate): an NPC's s.userInt1 says which one is his
#define MAX_NPC_NAMES			96
#define NPC_NAME_INDEX			0xff	// s.userInt1 of an NPC: 1 + the number of his name, 0 none
#define NPC_NAME_OWN			0x100	// ... it is a name of his own (fullName), not that of his class
// (2026-12-23) ... and the limbs a cutscene's script cut off him (SET_DISMEMBER_LIMB, g_ICARUScb.c Q3_DismemberLimbMP), for as long
// as he is there: bit (G2_MODELPART_* - G2_MODELPART_HEAD) of these eight
#define NPC_LIMBS_CUT_SHIFT		16
#define NPC_LIMBS_CUT_MASK		(0xff << NPC_LIMBS_CUT_SHIFT)
#define CS_MAX					(CS_NPC_NAMES + MAX_NPC_NAMES)

#if (CS_MAX) > MAX_CONFIGSTRINGS
#error overflow: (CS_MAX) > MAX_CONFIGSTRINGS
#endif

typedef enum {
	G2_MODELPART_HEAD = 10,
	G2_MODELPART_WAIST,
	G2_MODELPART_LARM,
	G2_MODELPART_RARM,
	G2_MODELPART_RHAND,
	G2_MODELPART_LLEG,
	G2_MODELPART_RLEG,
	G2_MODELPART_LHAND, // (2026-12-23) only a cutscene's script cuts it off, as SP's HL_HAND_LT (g_ICARUScb.c Q3_DismemberLimbMP)
	G2_MODELPART_SLICE = 20 // saber slice piece (g_combat.c G_SaberSlice): generic1 = bone, origin2 + angles2[0] = cut plane in that bone's space, angles2[1] + [2] = who goes with its cut-away side, frame = which of the body's cuts it is (+1)
} g2ModelParts_t;

#define G2_MODEL_PART	50

#define BG_NUM_TOGGLEABLE_SURFACES 34

#define MAX_CUSTOM_SIEGE_SOUNDS 30

extern const char* bg_customSiegeSoundNames[MAX_CUSTOM_SIEGE_SOUNDS];

extern const char* bgToggleableSurfaces[BG_NUM_TOGGLEABLE_SURFACES];
extern const int bgToggleableSurfaceDebris[BG_NUM_TOGGLEABLE_SURFACES];

typedef enum {
	HANDEXTEND_NONE = 0,
	HANDEXTEND_FORCEPUSH,
	HANDEXTEND_FORCEPULL,
	HANDEXTEND_FORCE_HOLD,
	HANDEXTEND_SABERPULL,
	HANDEXTEND_CHOKE, //use handextend priorities to choke someone being gripped
	HANDEXTEND_WEAPONREADY,
	HANDEXTEND_DODGE,
	HANDEXTEND_KNOCKDOWN,
	HANDEXTEND_DUELCHALLENGE,
	HANDEXTEND_TAUNT,

	HANDEXTEND_PRETHROW,
	HANDEXTEND_POSTTHROW,
	HANDEXTEND_PRETHROWN,
	HANDEXTEND_POSTTHROWN,

	HANDEXTEND_DRAGGING,

	HANDEXTEND_JEDITAUNT,

	HANDEXTEND_FLAMETHROWER_HOLD,
	HANDEXTEND_RESIST_HOLD,
	HANDEXTEND_SUPEREPUSH,
	HANDEXTEND_SABERCATCH,
} forceHandAnims_t;

typedef enum
{
	EOC_ROLL = 0,
	EOC_LUNGE,
	EOC_FLIPATTACK,
	EOC_JUMPATTACK,
	EOC_STAFFSPECIAL,
	EOC_DUALSPECIAL,
	EOC_BACKATTACK,
	EOC_SPINATTACK,
	EOC_BACKFLIPATTACK,
	EOC_STAFFKICK,
	EOC_CLOSETHROW,
	EOC_SABERHIT
} nerf_t;

typedef enum
{
	BROKENLIMB_NONE = 0,
	BROKENLIMB_LARM,
	BROKENLIMB_RARM,
	NUM_BROKENLIMBS
} brokenLimb_t;

//for supplier class items
#define TOSS_DEBOUNCE_TIME				15000

typedef enum {
	GT_FFA,				// free for all
	GT_HOLOCRON,		// holocron ffa
	GT_JEDIMASTER,		// jedi master
	GT_DUEL,		// one on one tournament
	GT_POWERDUEL,
	GT_SINGLE_PLAYER,	// single player ffa

	//-- team games go after this --

	GT_TEAM,			// team deathmatch
	GT_SIEGE,			// siege
	GT_CTF,				// capture the flag
	GT_CTY,
	GT_MAX_GAME_TYPE
} gametype_t;

// gametype bits
#define GTB_NONE			0x000 // invalid
#define GTB_FFA				0x001 // free for all
#define GTB_HOLOCRON		0x002 // holocron ffa
#define GTB_JEDIMASTER		0x004 // jedi master
#define GTB_DUEL			0x008 // one on one tournament
#define GTB_POWERDUEL		0x010 // two on one tournament
#define GTB_SINGLE_PLAYER	0x020 // single player ffa
#define GTB_NOTTEAM			0x03F // **SPECIAL: All of the above gametypes, i.e. not team-based
#define GTB_TEAM			0x040 // team deathmatch
#define GTB_SIEGE			0x080 // siege
#define GTB_CTF				0x100 // capture the flag
#define GTB_CTY				0x200 // capture the ysalimiri
#define GTB_ALL				0x1FF // all

typedef enum _flag_status {
	FLAG_ATBASE = 0,
	FLAG_TAKEN,			// CTF
	FLAG_TAKEN_RED,		// One Flag CTF
	FLAG_TAKEN_BLUE,	// One Flag CTF
	FLAG_DROPPED
} flagStatus_t;

typedef enum { GENDER_MALE, GENDER_FEMALE, GENDER_NEUTER } gender_t;

extern vec3_t WP_muzzlePoint[WP_NUM_WEAPONS];
extern vec3_t WP_muzzlePoint2[WP_NUM_WEAPONS];

extern int forcePowerSorted[NUM_FORCE_POWERS];

typedef enum saberLockType_e
{
	SABER_LOCK_TOP,
	SABER_LOCK_SIDE,
	SABER_LOCK_LOCK,
	SABER_LOCK_BREAK,
	SABER_LOCK_SUPER_BREAK,
	SABER_LOCK_WIN,
	SABER_LOCK_LOSE
} saberLockType_t;

typedef enum direction_e
{
	DIR_RIGHT,
	DIR_LEFT,
	DIR_FRONT,
	DIR_BACK,
	DIR_LF,
	DIR_LB,
	DIR_RF,
	DIR_RB,
	DIR_ALL
} direction_t;

typedef enum npc_roll_direction_e
{
	EVASION_ROLL_DIR_NONE,
	EVASION_ROLL_DIR_BACK,
	EVASION_ROLL_DIR_LEFT,
	EVASION_ROLL_DIR_RIGHT
} npc_roll_direction_t;

/*
===================================================================================

PMOVE MODULE

The pmove code takes a playerState_t and a usercmd_t and generates a new playerState_t
and some other output data.  Used for local prediction on the client game and true
movement on the server game.
===================================================================================
*/

#pragma pack(push, 1)
typedef struct animation_s {
	int					firstFrame;			// SJE 2026-12-02: was unsigned short, the merged _humanoid.gla has over 65535 frames
	unsigned short		numFrames;
	short				frameLerp;			// msec between frames
	//initialLerp is abs(frameLerp)
	signed char			loopFrames;			// 0 to numFrames
} animation_t;
#pragma pack(pop)

extern qboolean			bgpa_ftext_loaded;
extern animation_t		bgHumanoidAnimations[MAX_TOTALANIMATIONS];

#define MAX_ANIM_FILES	64 // SJE: was 32; servers with many distinct player/NPC models ran out of animation sets (local index only, not networked)
#define MAX_ANIM_EVENTS 2048 // per block; (2026-12-22, was 1200) a model on the Master set now has the Master's events and its own on top

typedef enum
{
	FOOTSTEP_R,
	FOOTSTEP_L,
	FOOTSTEP_HEAVY_R,
	FOOTSTEP_HEAVY_L,
	FOOTSTEP_SBD_R,
	FOOTSTEP_SBD_L,
	FOOTSTEP_HEAVY_SBD_R,
	FOOTSTEP_HEAVY_SBD_L,
	NUM_FOOTSTEP_TYPES
} footstepType_t;

extern stringID_table_t animEventTypeTable[MAX_ANIM_EVENTS + 1];
extern stringID_table_t footstepTypeTable[NUM_FOOTSTEP_TYPES + 1];

//size of Anim eventData array...
#define MAX_RANDOM_ANIM_SOUNDS		4
#define	AED_ARRAY_SIZE				(MAX_RANDOM_ANIM_SOUNDS+3)
//indices for AEV_SOUND data
#define	AED_SOUNDINDEX_START		0
#define AED_CSOUND_RANDSTART		1
#define	AED_SOUNDINDEX_END			(MAX_RANDOM_ANIM_SOUNDS-1)
#define	AED_SOUND_NUMRANDOMSNDS		(MAX_RANDOM_ANIM_SOUNDS)
#define	AED_SOUND_PROBABILITY		(MAX_RANDOM_ANIM_SOUNDS+1)
//indices for AEV_SOUNDCHAN data
#define	AED_SOUNDCHANNEL			(MAX_RANDOM_ANIM_SOUNDS+2)
//indices for AEV_FOOTSTEP data
#define	AED_FOOTSTEP_TYPE			0
#define	AED_FOOTSTEP_PROBABILITY	1
//indices for AEV_EFFECT data
#define	AED_EFFECTINDEX				0
#define	AED_BOLTINDEX				1
#define	AED_EFFECT_PROBABILITY		2
#define	AED_model_index				3
//indices for AEV_FIRE data
#define	AED_FIRE_ALT				0
#define	AED_FIRE_PROBABILITY		1
//indices for AEV_MOVE data
#define	AED_MOVE_FWD				0
#define	AED_MOVE_RT					1
#define	AED_MOVE_UP					2
//indices for AEV_SABER_SWING data
#define	AED_SABER_SWING_saber_num	0
#define	AED_SABER_SWING_TYPE		1
#define	AED_SABER_SWING_PROBABILITY	2
//indices for AEV_SABER_SPIN data
#define	AED_SABER_SPIN_saber_num		0
#define	AED_SABER_SPIN_TYPE			1	//0 = saberspinoff, 1 = saberspin, 2-4 = saberspin1-saberspin3
#define	AED_SABER_SPIN_PROBABILITY	2

typedef enum
{//NOTENOTE:  Be sure to update animEventTypeTable and ParseAnimationEvtBlock(...) if you change this enum list!
	AEV_NONE,
	AEV_SOUND,		//# animID AEV_SOUND framenum sound_path randomlow randomhi chancetoplay
	AEV_FOOTSTEP,	//# animID AEV_FOOTSTEP framenum footstepType chancetoplay
	AEV_EFFECT,		//# animID AEV_EFFECT framenum effectpath boltName chancetoplay
	AEV_FIRE,		//# animID AEV_FIRE framenum altfire chancetofire
	AEV_MOVE,		//# animID AEV_MOVE framenum forwardpush rightpush uppush
	AEV_SOUNDCHAN,  //# animID AEV_SOUNDCHAN framenum CHANNEL sound_path randomlow randomhi chancetoplay
	AEV_SABER_SWING,  //# animID AEV_SABER_SWING framenum CHANNEL randomlow randomhi chancetoplay
	AEV_SABER_SPIN,  //# animID AEV_SABER_SPIN framenum CHANNEL chancetoplay
	AEV_AMBIENT,
	AEV_NUM_AEV
} animEventType_t;

typedef struct animevent_s
{
	animEventType_t	eventType;
	int				keyFrame;			//Frame to play event on (absolute GLA frame; SJE 2026-12-02: int, the merged _humanoid.gla has over 65535 frames, -1 = unused)
	signed short	eventData[AED_ARRAY_SIZE];	//Unique IDs, can be soundIndex of sound file to play OR effect index or footstep type, etc.
	char* stringData;		//we allow storage of one string, temporarily (in case we have to look up an index later, then make sure to set stringData to NULL so we only do the look-up once)
	int				ambtime;
	//Ambient Random Factor
	int				ambrandom;
} animevent_t;

typedef struct bgLoadedAnim_s {
	char			filename[MAX_QPATH];
	animation_t* anims;
	// MovieDuels: set once when the set is loaded (bg_panimate.c bg_parse_animation_file)
	qboolean		skelChecked;	// the flags below have been worked out
	qboolean		ownSkel;		// a humanoid-family model kept on its own skeleton (BG_IsOwnSkeletonPath): MP's class anims are resolved to what it has
	qboolean		humanoidSkel;	// its GLA has the humanoid key bones: it gets the humanoid-only code like the master set
	int				skelClass;		// the NPC class whose bone layout the skeleton has (CLASS_NONE if none)
	short* resolveLegs;			// ownSkel only: anim -> the anim this set plays for it on the legs (BG_ResolveOwnSkelAnim)
	short* resolveTorso;			// the same for the torso
} bgLoadedAnim_t;

typedef struct bgLoadedEvents_s {
	char			filename[MAX_QPATH];
	animevent_t		torsoAnimEvents[MAX_ANIM_EVENTS];
	animevent_t		legsAnimEvents[MAX_ANIM_EVENTS];
	qboolean		eventsParsed;
} bgLoadedEvents_t;

extern bgLoadedAnim_t bgAllAnims[MAX_ANIM_FILES];

// SJE port of MD9 PR #27 (2026-12-04): MD9 plays an animation style's copy of its Master set; SJE has no animation
// styles - a figure plays its set's own table. These stand in for MD9's style helpers in the ported code.
#define BG_UnstyleAnim(anim) (anim)
#define G_EntAnims(ent) (bgAllAnims[(ent)->localAnimIndex].anims)
#define CG_EntAnims(cent) (bgAllAnims[(cent)->localAnimIndex].anims)
qboolean BG_IsHumanoidAnims(const animation_t* animations); // the _humanoid set (bg_panimate.c)
int BG_ResolveOwnSkelAnim(const animation_t* animations, int anim, qboolean legs); // own-skeleton sets: the anim it plays for anim

//In SP this is shared in with the anim stuff, and humanoid anim sets can be loaded
//multiple times just for the sake of sounds being different. We probably wouldn't
//care normally but since we're working in VMs we have to do everything possible to
//cut memory cost.
//On the bright side this also means we're cutting a rather large size out of
//required game-side memory.
#ifndef _GAME
extern bgLoadedEvents_t bgAllEvents[MAX_ANIM_FILES];
extern int bgNumAnimEvents;
#endif

typedef enum {
	PM_NORMAL,		// can accelerate and turn
	PM_JETPACK,		// special jetpack movement
	PM_FLOAT,		// float with no gravity in general direction of velocity (intended for gripping)
#endif
	// can accelerate and turn
	PM_NOCLIP,		// noclip movement
	// noclip movement
	PM_SPECTATOR,	// still run into walls
	// still run into walls
	PM_DEAD,		// no acceleration or turning, but free falling
	// no acceleration or turning, but free falling
	PM_FREEZE,		// stuck in place with no control
#ifdef SP_GAME
	// stuck in place with no control
	PM_INTERMISSION // no movement or status bar
};

using weaponstate_t = enum
{
#else
	PM_INTERMISSION,	// no movement or status bar
	PM_SPINTERMISSION	// no movement or status bar
} pmtype_t;

typedef enum {
#endif
	WEAPON_READY,
	WEAPON_RAISING,
	WEAPON_DROPPING,
	WEAPON_FIRING,
	WEAPON_CHARGING,
	WEAPON_CHARGING_ALT,
	WEAPON_IDLE, //lowered		// NOTENOTE Added with saber
#ifdef SP_GAME
	//lowered
	WEAPON_RELOADING,
	// added for reloading weapon
};

// pmove->pm_flags
constexpr auto PMF_DUCKED = 1 << 0; //1;
constexpr auto PMF_JUMP_HELD = 1 << 1; //2;
constexpr auto PMF_JUMPING = 1 << 2;
//4		// yes, I really am in a jump -- Mike, you may want to come up with something better here since this is really a temp fix.;
constexpr auto PMF_BACKWARDS_JUMP = 1 << 3; //8		// go into backwards land;
constexpr auto PMF_BACKWARDS_RUN = 1 << 4; //16		// coast down to backwards run;
constexpr auto PMF_TIME_LAND = 1 << 5; //32		// pm_time is time before rejump;
constexpr auto PMF_TIME_KNOCKBACK = 1 << 6; //64		// pm_time is an air-accelerate only time;
constexpr auto PMF_TIME_NOFRICTION = 1 << 7; //128		// pm_time is a no-friction time;
constexpr auto PMF_TIME_WATERJUMP = 1 << 8; //256		// pm_time is waterjump;
constexpr auto PMF_RESPAWNED = 1 << 9; //512		// clear after attack and jump buttons come up;
constexpr auto PMF_USEFORCE_HELD = 1 << 10; //1024	// for debouncing the button;
constexpr auto PMF_JUMP_DUCKED = 1 << 11; //2048	// viewheight changes in mid-air;
constexpr auto PMF_TRIGGER_PUSHED = 1 << 12;
//4096	// pushed by a trigger_push or other such thing - cannot force jump and will not take impact damage;
constexpr auto PMF_STUCK_TO_WALL = 1 << 13; //8192	// grabbing a wall;
constexpr auto PMF_SLOW_MO_FALL = 1 << 14; //16384	// Fall slower until hit ground;
constexpr auto PMF_ATTACK_HELD = 1 << 15; //32768	// Holding down the attack button;
constexpr auto PMF_ALT_ATTACK_HELD = 1 << 16; //65536	// Holding down the alt-attack button;
constexpr auto PMF_BUMPED = 1 << 17; //131072	// Bumped into something;
constexpr auto PMF_FORCE_FOCUS_HELD = 1 << 18; //262144	// Holding down the saberthrow/kick button;
constexpr auto PMF_FIX_MINS = 1 << 19; //524288	// Mins raised for dual forward jump, fix them;
constexpr auto PMF_USE_HELD = 1 << 20; // Holding down the use button;
constexpr auto PMF_BLOCK_HELD = 1 << 21; // Holding down the attack button;
constexpr auto PMF_GRAPPLE_PULL = 1 << 22;
constexpr auto PMF_KICK_HELD = 1 << 23;
constexpr auto PMF_DASH_HELD = 1 << 24; // Holding down the DASH button;
constexpr auto PMF_ACCURATE_MISSILE_BLOCK_HELD = 1 << 25;
constexpr auto PMF_WALKING_HELD = 1 << 26; // Holding down the walking button;
constexpr auto PMF_DOUBLE_JUMPED = 1 << 27; // used the double jump (Fallen Order style) in this jump; cleared on landing
constexpr auto PMF_AIR_DASHED = 1 << 28; // used the air dash (Jedi Survivor style) in this jump; cleared on landing
constexpr auto PMF_RAG_LYING = 1 << 29; // living NPC ragdoll: walkers do not collide with its body

#define	PMF_ALL_TIMES	(PMF_TIME_WATERJUMP|PMF_TIME_LAND|PMF_TIME_KNOCKBACK|PMF_TIME_NOFRICTION)

constexpr auto MAXTOUCH = 32;
using gentity_t = struct gentity_s;
using pmove_t = struct
{
	// state (in / out)
	playerState_t* ps;
#else
} weaponstate_t;

typedef enum forceMasteries_e {
	FORCE_MASTERY_UNINITIATED,
	FORCE_MASTERY_INITIATE,
	FORCE_MASTERY_PADAWAN,
	FORCE_MASTERY_JEDI,
	FORCE_MASTERY_JEDI_GUARDIAN,
	FORCE_MASTERY_JEDI_ADEPT,
	FORCE_MASTERY_JEDI_KNIGHT,
	FORCE_MASTERY_JEDI_MASTER,
	NUM_FORCE_MASTERY_LEVELS
} forceMasteries_t;

extern char* forceMasteryLevels[NUM_FORCE_MASTERY_LEVELS];
extern int forceMasteryPoints[NUM_FORCE_MASTERY_LEVELS];

extern int bgForcePowerCost[NUM_FORCE_POWERS][NUM_FORCE_POWER_LEVELS];

// pmove->pm_flags
#define	PMF_DUCKED			1
#define	PMF_JUMP_HELD		2
#define PMF_ROLLING			4
#define	PMF_BACKWARDS_JUMP	8		// go into backwards land
#define	PMF_BACKWARDS_RUN	16		// coast down to backwards run
#define	PMF_TIME_LAND		32		// pm_time is time before rejump
#define	PMF_TIME_KNOCKBACK	64		// pm_time is an air-accelerate only time
#define	PMF_FIX_MINS		128		// mins have been brought up, keep tracing down to fix them
#define	PMF_TIME_WATERJUMP	256		// pm_time is waterjump
#define	PMF_RESPAWNED		512		// clear after attack and jump buttons come up
#define	PMF_USE_ITEM_HELD	1024
#define PMF_UPDATE_ANIM		2048	// The server updated the animation, the pmove should set the ghoul2 anim to match.
#define PMF_FOLLOW			4096	// spectate following another player
#define PMF_SCOREBOARD		8192	// spectate as a scoreboard
#define PMF_STUCK_TO_WALL	16384	// grabbing a wall
#define PMF_GRAPPLE_PULL	32768	//Grapple
#define PMF_JUMPING     	65536
#define PMF_SLOW_MO_FALL    131072
#define PMF_TIME_NOFRICTION	262144
#define PMF_LADDER			524288
#define PMF_LADDER_JUMP		1048576
#define PMF_ATTACK_HELD		2097152
#define	PMF_DASH_HELD   	4194304	// Holding down the DASH button
#define	PMF_ALT_ATTACK_HELD	8388608
#define	PMF_BLOCK_HELD		16777216
#define	PMF_KICK_HELD		33554432
#define	PMF_ACCURATE_MISSILE_BLOCK_HELD		67108864
#define	PMF_WALKING_HELD		134217728
#define	PMF_DOUBLE_JUMPED	268435456	// used the double jump (Fallen Order style) in this jump; cleared on landing
#define	PMF_AIR_DASHED		536870912	// used the air dash (Jedi Survivor style) in this jump; cleared on landing
#define	PMF_AIR_WALL_RAN	1073741824	// started a wall-run from the air (Fallen Order style) in this jump; cleared on landing
#define	PMF_DASH_FLIPPED	PMF_LADDER_JUMP	// the air dash chain's flip (dash / jump / dash) was used in this jump; cleared on landing (shares the unused ladder-jump bit)
#define	PMF_LEAP_CANCELLED	((int)0x80000000)	// the long leap / air dash was cancelled with +back: only falls until landing (the last free bit)

// Kata or smashdown (bots and NPCs, bg_saber.c PM_CanDoSmashdown, ai_main.c): distances between the two origins,
// horizontally. A kata only hits an enemy within PM_KATA_REACH; beyond that, up to PM_SMASHDOWN_REACH, the
// smashdown is used instead (tune here).
#define PM_KATA_REACH		100.0f
#define PM_SMASHDOWN_REACH	240.0f

#define	PMF_ALL_TIMES	(PMF_TIME_WATERJUMP|PMF_TIME_LAND|PMF_TIME_KNOCKBACK)

#define	MAXTOUCH	32

typedef struct bgEntity_s
{
	entityState_t	s;
	playerState_t* playerState;
	Vehicle_t* m_pVehicle; //vehicle data
	void* ghoul2; //g2 instance
	int				localAnimIndex; //index locally (game/cgame) to anim data for this skel
	vec3_t			modelScale; //needed for g2 collision
	float		    mass;//How heavy you are

	//Data type(s) must directly correspond to the head of the gentity and centity structures
#if defined(__GNUC__) || defined(__GCC__) || defined(MINGW32) || defined(MACOS_X)
} _bgEntity_t;
#else
} bgEntity_t;
#endif

typedef struct pmove_s {
	// state (in / out)
	playerState_t* ps;

	//rww - shared ghoul2 stuff (not actually the same data, but hey)
	void* ghoul2;
	int			g2Bolts_LFoot;
	int			g2Bolts_RFoot;
	vec3_t		modelScale;

	//hacky bool so we know if we're dealing with a nonhumanoid (which is probably a rockettrooper)
	qboolean	nonHumanoid;
#endif

	// command (in)
	usercmd_t cmd;
	int tracemask; // collide against these types of surfaces
	int debugLevel; // if set, diagnostic output will be printed
	qboolean noFootsteps; // if the game is setup for no footsteps by the server
#ifndef SP_GAME
	qboolean	gauntletHit;		// true if a gauntlet attack would actually hit something

	int			framecount;
#endif

	// results (out)
	int numtouch;
	int touchents[MAXTOUCH];

	int useEvent;

#ifdef SP_GAME
	vec3_t mins; // bounding box size
	vec3_t maxs;

	int watertype;
	int waterlevel;

	float xyspeed;
	gentity_s* gent; // Pointer to entity in g_entities[]

	// callbacks to test the world
	// these will be different functions during game and cgame
	void (*trace)(trace_t* results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end,
		int passEntityNum, int content_mask, EG2_Collision eG2TraceType, int useLod);
#else
	vec3_t		mins, maxs;			// bounding box size

	int			watertype;
	int			waterlevel;

	int			gametype;

	int			stepSlideFix;
	int			noSpecMove;

	animation_t* animations;

	float		xyspeed;

	// for fixed msec Pmove
	int			pmove_fixed;
	int			pmove_float;
	int			pmove_msec;

	// callbacks to test the world
	// these will be different functions during game and cgame
	void(*trace)(trace_t* results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int passEntityNum, int content_mask);
#endif
	int (*pointcontents)(const vec3_t point, int passEntityNum);

#ifdef SP_GAME
};

// if a full pmove isn't done on the client, you can just update the angles
void PM_UpdateViewAngles(int saberAnimLevel, playerState_t* ps, usercmd_t* cmd, gentity_t* gent);
void Pmove(pmove_t* pmove);

constexpr auto SETANIM_TORSO = 1;
constexpr auto SETANIM_LEGS = 2;
constexpr auto SETANIM_BOTH = SETANIM_TORSO | SETANIM_LEGS; //3

constexpr auto SETANIM_FLAG_NORMAL = 0; //Only set if timer is 0;
constexpr auto SETANIM_FLAG_OVERRIDE = 1; //Override previous;
constexpr auto SETANIM_FLAG_HOLD = 2; //Set the new timer;
constexpr auto SETANIM_FLAG_RESTART = 4; //Allow restarting the anim if playing the same one (weapon fires);
constexpr auto SETANIM_FLAG_HOLDLESS = 8; //Set the new timer;
constexpr auto SETANIM_FLAG_PACE = 16; //acts like a SETANIM_FLAG_RESTART but only restarts if the animation is over.;
//Switch to this animation and keep repeating this animation while updating its timers
constexpr auto SETANIM_AFLAG_PACE = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD;
constexpr auto AFLAG_LEDGE = SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_HOLDLESS | SETANIM_FLAG_PACE;
constexpr auto SETANIM_BLEND_DEFAULT = 100;

void PM_SetAnim(const pmove_t* pm, int setAnimParts, int anim, int setAnimFlags, int blendTime = SETANIM_BLEND_DEFAULT);
void PM_SetAnimFinal(int* torso_anim, int* legs_anim, int setAnimParts, int anim, int setAnimFlags, int* torso_anim_timer,
	int* legs_anim_timer, gentity_t* gent, int blendTime = SETANIM_BLEND_DEFAULT);

//===================================================================================

// player_state->persistant[] indexes
// these fields are the only part of player_state that isn't
// cleared on respawn
//
//  NOTE!!! Even though this is an enum, the array that contains these uses #define MAX_PERSISTANT 16 in q_shared.h,
//		so be careful how many you add since it'll just overflow without telling you -slc
//
using persEnum_t = enum
{
#else
	int			checkDuelLoss;

	//rww - bg entitystate access method
	bgEntity_t* baseEnt; //base address of the entity array (g_entities or cg_entities)
	int			entSize; //size of the struct (gentity_t or centity_t) so things can be dynamic
} pmove_t;

extern	pmove_t* pm;

#define SETANIM_TORSO 1
#define SETANIM_LEGS  2
#define SETANIM_BOTH  (SETANIM_TORSO|SETANIM_LEGS)//3

#define SETANIM_FLAG_NORMAL		0//Only set if timer is 0
#define SETANIM_FLAG_OVERRIDE	1//Override previous
#define SETANIM_FLAG_HOLD		2//Set the new timer
#define SETANIM_FLAG_RESTART	4//Allow restarting the anim if playing the same one (weapon fires)
#define SETANIM_FLAG_HOLDLESS	8//Set the new timer
#define SETANIM_FLAG_PACE		16//acts like a SETANIM_FLAG_RESTART but only restarts if the animation is over.
//Switch to this animation and keep repeating this animation while updating its timers
#define	SETANIM_AFLAG_PACE (SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD)

#define	AFLAG_LEDGE (SETANIM_FLAG_OVERRIDE|SETANIM_FLAG_HOLD|SETANIM_FLAG_HOLDLESS|SETANIM_FLAG_PACE)

// if a full pmove isn't done on the client, you can just update the angles
void PM_UpdateViewAngles(int saberAnimLevel, playerState_t* ps, const usercmd_t* cmd);
void Pmove(pmove_t* pmove);

//===================================================================================

// playerState_t->stats[] indexes
// NOTE: may not have more than 16
typedef enum {
	STAT_HEALTH,
	STAT_HOLDABLE_ITEM,
	STAT_HOLDABLE_ITEMS,
	STAT_PERSISTANT_POWERUP,
	//MAKE SURE STAT_WEAPONS REMAINS 4!!!!
	//There is a hardcoded reference in msg.cpp to send it in 32 bits -rww
	STAT_WEAPONS = 4,					// 16 bit fields
	STAT_ARMOR,
	STAT_DEAD_YAW,					// look this direction when dead (FIXME: get rid of?)
	STAT_CLIENTS_READY,				// bit mask of clients wishing to exit the intermission (FIXME: configstring?)
	STAT_MAX_HEALTH,					// health / armor limit, changable by handicap
	STAT_DODGE,			//number of Dodge Points the player has.  DP is used for evading/blocking attacks before they hurt you.
	STAT_MAX_DODGE,		//maximum number of dodge points allowed.
	STAT_AMMOPOOL,
	STAT_SABER_WEAR,		//breakable saber staffs: 0-100 wear (101: broken by a heavy hit), the HUD tints the saber style icon by it
	STAT_AIR,				// air left under water for the breath bar: 0 = breathing, else 1 + tenths of seconds (0..120) (DH 2026-10-25)
	STAT_WEAPONS2 = 14,		// owned weapons 32-63 (msg.cpp sends it in 32 bits like STAT_WEAPONS), see BG_HasWeapon
	STAT_SHIELD = 15		// personal shield (2026-11-16): (bgPersonalShields index << 10) | charge, 0 = none
} statIndex_t;

// playerState_t->persistant[] indexes
// these fields are the only part of playerState_t that isn't
// cleared on respawn
// NOTE: may not have more than 16
typedef enum {
#endif
	PERS_SCORE,						// !!! MUST NOT CHANGE, SERVER AND GAME BOTH REFERENCE !!!
	// !!! MUST NOT CHANGE, SERVER AND GAME BOTH REFERENCE !!!
	PERS_HITS,						// total points damage inflicted so damage beeps can sound on change
#ifndef SP_GAME
	PERS_RANK,						// player rank or team rank
#endif
	// total points damage inflicted so damage beeps can sound on change
	PERS_TEAM,						// player team
	PERS_SPAWN_COUNT,				// incremented every respawn
	// incremented every respawn
	PERS_PLAYEREVENTS,				// 16 bits that can be flipped for events
	// incremented for each reward sound
	PERS_ATTACKER,					// clientNum of last damage inflicter
#ifndef SP_GAME
	PERS_ATTACKEE_ARMOR,			// health/armor of last person we attacked
#endif
	// clientNum of last damage inflicter
	PERS_KILLED,					// count of the number of times you died
	// count of the number of times you died
	// these were added for single player awards tracking
	PERS_IMPRESSIVE_COUNT,			// two railgun hits in a row
#ifdef SP_GAME
	PERS_GAUNTLET_FRAG_COUNT,
#endif
	PERS_EXCELLENT_COUNT,			// two successive kills in a short amount of time
#ifdef SP_GAME
	PERS_ACCURACY_SHOTS,
	// scoreboard - number of player shots
	PERS_ACCURACY_HITS,
	// scoreboard - number of player shots that hit an enemy
	PERS_ENEMIES_KILLED,
	// scoreboard - number of enemies player killed
	PERS_TEAMMATES_KILLED, // scoreboard - number of teammates killed
	PERS_CREDITS // player currency for betting
};

// entityState_t->eFlags
constexpr auto EF_HELD_BY_SAND_CREATURE = 0x00000001; // In a sand creature's mouth;
constexpr auto EF_HELD_BY_RANCOR = 0x00000002; // Being held by Rancor;
constexpr auto EF_TELEPORT_BIT = 0x00000004; // toggled every time the origin abruptly changes;
constexpr auto EF_SHADER_ANIM = 0x00000008; // Animating shader (by s.frame);
constexpr auto EF_BOUNCE = 0x00000010; // for missiles;
constexpr auto EF_BOUNCE_HALF = 0x00000020; // for missiles;
constexpr auto EF_MISSILE_STICK = 0x00000040; // missiles that stick to the wall.;
constexpr auto EF_NODRAW = 0x00000080; // may have an event, but no model (unspawned items);
constexpr auto EF_FIRING = 0x00000100; // for lightning gun;
constexpr auto EF_ALT_FIRING = 0x00000200; // for alt-fires, mostly for lightning guns though;
constexpr auto EF_VEH_BOARDING = 0x00000400; // Whether a vehicle is being boarded or not.;
constexpr auto EF_AUTO_SIZE = 0x00000800; // CG_Ents will create the mins & max itself based on model bounds;
constexpr auto EF_BOUNCE_SHRAPNEL = 0x00001000; // special shrapnel flag;
constexpr auto EF_USE_ANGLEDELTA = 0x00002000; // Not used.;
constexpr auto EF_ANIM_ALLFAST = 0x00004000; // automatically cycle through all frames at 10hz;
constexpr auto EF_ANIM_ONCE = 0x00008000; // cycle through all frames just once then stop;
constexpr auto EF_HELD_BY_WAMPA = 0x00010000; // being held by the Wampa;
constexpr auto EF_PROX_TRIP = 0x00020000; // Proximity trip mine has been activated;
constexpr auto EF_LOCKED_TO_WEAPON = 0x00040000;
// When we use an emplaced weapon, we turn this on to lock us to that weapon;

//rest not sent over net?

constexpr auto EF_PERMANENT = 0x00080000;
// this entity is permanent and is never updated (sent only in the game state);
constexpr auto EF_SPOTLIGHT = 0x00100000; // Your lights are on...;
constexpr auto EF_PLANTED_CHARGE = 0x00200000; // For detpack charge;
constexpr auto EF_POWERING_ROSH = 0x00400000; // Only for Twins powering up Rosh;
constexpr auto EF_FORCE_VISIBLE = 0x00800000; // Always visible with force sight;
constexpr auto EF_IN_ATST = 0x01000000; // Driving an ATST;
constexpr auto EF_DISINTEGRATION = 0x02000000; // Disruptor effect;
constexpr auto EF_LESS_ATTEN = 0x04000000; // Use less sound attenuation (louder even when farther).;
constexpr auto EF_JETPACK_ACTIVE = 0x08000000; // Not used;
constexpr auto EF_DISABLE_SHADER_ANIM = 0x10000000;
// Normally shader animation chugs along, but movers can force shader animation to be on frame 1;
constexpr auto EF_FORCE_GRIPPED = 0x20000000; // Force gripped effect;
constexpr auto EF_FORCE_DRAINED = 0x40000000; // Force drained effect;
constexpr auto EF_BLOCKED_MOVER = 0x80000000; // for movers that are blocked - shared with previous;
constexpr auto EF_WALK = 0x100000000;
constexpr auto EF_FORCE_GRASPED = 0x200000000;

constexpr auto EF_MEDITATING = 0x00000008; // draw an excellent sprite;
constexpr auto EF_AWARD_GAUNTLET = 0x00000040; // draw a gauntlet sprite;
constexpr auto EF_AWARD_CAP = 0x00000800; // draw the capture sprite;
constexpr auto EF_AWARD_IMPRESSIVE = 0x00008000; // draw an impressive sprite;
constexpr auto EF_AWARD_DEFEND = 0x00010000; // draw a defend sprite;
constexpr auto EF_AWARD_ASSIST = 0x00020000; // draw a assist sprite;
constexpr auto EF_AWARD_DENIED = 0x00040000; // denied;
constexpr auto EF_AWARD_EXCELLENT = 0x00080000; // denied;

constexpr auto EF2_RADAROBJECT = 1 << 0; // Being held by something, like a Rancor or a Wampa;
constexpr auto EF2_USE_ALT_ANIM = 1 << 1;
// For certain special runs/stands for creatures like the Rancor and Wampa whose runs/stands are conditional;
constexpr auto EF2_ALERTED = 1 << 2;
// For certain special anims, for Rancor: means you've had an enemy, so use the more alert stand;
constexpr auto EF2_GENERIC_NPC_FLAG = 1 << 3; // So far, used for Rancor...;
constexpr auto EF2_FLYING = 1 << 4;
// Flying FIXME: only used on NPCs doesn't *really* have to be passed over, does it?;
constexpr auto EF2_HYPERSPACE = 1 << 5;
// Used to both start the hyperspace effect on the predicted client and to let the vehicle know it can now jump into hyperspace (after turning to face the proper angle);
constexpr auto EF2_BRACKET_ENTITY = 1 << 6; // Draw as bracketed;
constexpr auto EF2_SHIP_DEATH = 1 << 7; // "died in ship" mode;
constexpr auto EF2_NOT_USED_1 = 1 << 8; // not used;
constexpr auto EF2_BOWCASTERSCOPE = 1 << 9; //[BowcasterScope];
constexpr auto EF2_PLAYERHIT = 1 << 10; //[SPShield];
constexpr auto EF2_DUAL_WEAPONS = 1 << 11; //[dual];

using powerup_t = enum
{
	PW_FORCE_PROJECTILE,
	PW_MEDITATE,
	// This can go away
	PW_BATTLESUIT,
	PW_STUNNED,
	PW_CLOAKED,
	PW_UNCLOAKING,
	PW_DISRUPTION,
	PW_GALAK_SHIELD,
	PW_SEEKER,
	PW_SHOCKED,
	//electricity effect
	PW_DRAINED,
	//drain effect
	PW_DISINT_2,
	//ghost
	PW_INVINCIBLE,
	PW_FORCE_PUSH,
	PW_FORCE_PUSH_RHAND,
	PW_FORCE_REPULSE,

	PW_NUM_POWERUPS
};

#define PW_REMOVE_AT_DEATH ((1<<PW_MEDITATE)|(1<<PW_BATTLESUIT)|(1<<PW_CLOAKED)|(1<<PW_UNCLOAKING)|(1<<PW_GALAK_SHIELD)|(1<<PW_DISINT_2)|(1<<PW_INVINCIBLE)|(1<<PW_SEEKER))
// reward sounds (stored in ps->persistant[PERS_PLAYEREVENTS])
constexpr auto PLAYEREVENT_DENIEDREWARD = 0x0001;
constexpr auto PLAYEREVENT_GAUNTLETREWARD = 0x0002;
//OJKFIXME: add holy shit :D
constexpr auto PLAYEREVENT_HOLYSHIT = 0x0004;

// entityState_t->event values
// entity events are for effects that take place relative
// to an existing entities origin.  Very network efficient.

// two bits at the top of the entityState->event field
// will be incremented with each change in the event so
// that an identical event started twice in a row can
// be distinguished.  And off the value with ~EV_EVENT_BITS
// to retrieve the actual event number
constexpr auto EV_EVENT_BIT1 = 0x00000100;
constexpr auto EV_EVENT_BIT2 = 0x00000200;
#else
	PERS_DEFEND_COUNT,				// defend awards
	PERS_ASSIST_COUNT,				// assist awards
	PERS_GAUNTLET_FRAG_COUNT,		// kills with the gauntlet
	PERS_CAPTURES					// captures
} persEnum_t;

// entityState_t->eFlags
#define	EF_G2ANIMATING			(1<<0)		//perform g2 bone anims based on torsoAnim and legsAnim, works for ET_GENERAL -rww
#define	EF_DEAD					(1<<1)		// don't draw a foe marker over players with EF_DEAD
#define EF_RADAROBJECT			(1<<2)		// display on team radar
#define	EF_TELEPORT_BIT			(1<<3)		// toggled every time the origin abruptly changes
#define	EF_SHADER_ANIM			(1<<4)		// Animating shader (by s.frame)
#define EF_PLAYER_EVENT			(1<<5)
#define EF_RAG					(1<<6)		//ragdoll him even if he's alive
#define EF_PERMANENT			(1<<7)		// rww - I am claiming this. (for permanent entities)
#define	EF_NODRAW				(1<<8)		// may have an event, but no model (unspawned items)
#define	EF_FIRING				(1<<9)		// for lightning gun
#define EF_ALT_FIRING			(1<<10)		// for alt-fires, mostly for lightning guns though
#define	EF_JETPACK_ACTIVE		(1<<11)		//jetpack is activated
#define EF_DISABLE_SHADER_ANIM	(1<<12)		// Normally shader animation chugs along, but movers can force shader animation to be on frame 1
#define	EF_TALK					(1<<13)		// draw a talk balloon
#define	EF_CONNECTION			(1<<14)		// draw a connection trouble sprite
#define EF_WALK					(1<<15)
#define EF_ANIM_ONCE			(1<<16)		// cycle through all frames just once then stop
#define EF_ANIM_ALLFAST			(1<<17)		// automatically cycle through all frames at 10hz
#define EF_SPOTLIGHT			(1<<18)	    // Your lights are on...
#define	EF_BODYPUSH				(1<<19)		//rww - claiming this for fullbody push effect
#define	EF_DOUBLE_AMMO			(1<<20)		// Hacky way to get around ammo max
#define EF_SEEKERDRONE			(1<<21)		// show seeker drone floating around head
#define EF_MISSILE_STICK		(1<<22)		// missiles that stick to the wall.
#define EF_ITEMPLACEHOLDER		(1<<23)		// item effect
#define EF_MORELIGHT			EF_ITEMPLACEHOLDER	// on a player or an NPC: script SET_MORELIGHT(_PLAYER), he is never quite dark (CG_Player)
#define EF_SOUNDTRACKER			(1<<24)		// sound position needs to be updated in relation to another entity
#define EF_DROPPEDWEAPON		(1<<25)		// it's a dropped weapon
#define EF_DISINTEGRATION		(1<<26)		// being disintegrated by the disruptor
#define EF_INVULNERABLE			(1<<27)		// just spawned in or whatever, so is protected
#define EF_CLIENTSMOOTH			(1<<28)		// standard lerporigin smooth override on client
#define EF_JETPACK				(1<<29)		//rww - wearing a jetpack
#define EF_JETPACK_FLAMING		(1<<30)		//rww - jetpack fire effect
#define EF_FORCE_VISIBLE		(1<<31)		// Always visible with force sight

//These new EF2_??? flags were added for NPCs, they really should not be used often.
//NOTE: we only allow 10 of these!
#define	EF2_HELD_BY_MONSTER		(1<<0)		// Being held by something, like a Rancor or a Wampa
#define	EF2_USE_ALT_ANIM		(1<<1)		// For certain special runs/stands for creatures like the Rancor and Wampa whose runs/stands are conditional
#define	EF2_ALERTED				(1<<2)		// For certain special anims, for Rancor: means you've had an enemy, so use the more alert stand
#define	EF2_NO_ANGLES			EF2_ALERTED	// on any other NPC than the Rancor: script SET_NO_ANGLES, the anim alone poses him (BG_G2PlayerAngles)
#define	EF2_GENERIC_NPC_FLAG	(1<<3)		// So far, used for Rancor...
#define	EF2_FLYING				(1<<4)		// Flying FIXME: only used on NPCs doesn't *really* have to be passed over, does it?
#define	EF2_HYPERSPACE			(1<<5)		// Used to both start the hyperspace effect on the predicted client and to let the vehicle know it can now jump into hyperspace (after turning to face the proper angle)
#define	EF2_BRACKET_ENTITY		(1<<6)		// Draw as bracketed
#define	EF2_SHIP_DEATH			(1<<7)		// "died in ship" mode
#define	EF2_SCEPTER				(1<<8)		// holds Ragnos' scepter (SP's WP_SCEPTER) in the left hand: the Possessed Tavion bot (ai_main.c, cg_players.c)
#define EF2_BOWCASTERSCOPE		(1<<9)      //[BowcasterScope]
#define EF2_PLAYERHIT			(1<<10)     //[SPShield]
#define	EF3_JETPACK_HOVER		(1<<11)
#define	EF3_DUAL_WEAPONS		(1<<12)
#define	EF3_JETPACK_NO_MODEL	(1<<13)

#define	EF_AWARD_EXCELLENT	     0x00000008		// draw an excellent sprite
#define	EF_AWARD_GAUNTLET	     0x00000040		// draw a gauntlet sprite
#define EF_AWARD_CAP		     0x00000800		// draw the capture sprite
#define	EF_AWARD_IMPRESSIVE	     0x00008000		// draw an impressive sprite
#define	EF_AWARD_DEFEND		     0x00010000		// draw a defend sprite
#define	EF_AWARD_ASSIST		     0x00020000		// draw a assist sprite
#define EF_AWARD_DENIED		     0x00040000		// denied

typedef enum {
	EFFECT_NONE = 0,
	EFFECT_SMOKE,
	EFFECT_EXPLOSION,
	EFFECT_EXPLOSION_PAS,
	EFFECT_SPARK_EXPLOSION,
	EFFECT_EXPLOSION_TRIPMINE,
	EFFECT_EXPLOSION_DETPACK,
	EFFECT_EXPLOSION_FLECHETTE,
	EFFECT_STUNHIT,
	EFFECT_EXPLOSION_DEMP2ALT,
	EFFECT_EXPLOSION_TURRET,
	EFFECT_SPARKS,
	EFFECT_WATER_SPLASH,
	EFFECT_ACID_SPLASH,
	EFFECT_LAVA_SPLASH,
	EFFECT_LANDING_MUD,
	EFFECT_LANDING_SAND,
	EFFECT_LANDING_DIRT,
	EFFECT_LANDING_SNOW,
	EFFECT_LANDING_GRAVEL,
	EFFECT_MAX
} effectTypes_t;

// NOTE: may not have more than 16
typedef enum {
	PW_NONE,
	PW_MEDITATE,
	PW_BATTLESUIT,
	PW_PULL,
	PW_REDFLAG,
	PW_BLUEFLAG,
	PW_NEUTRALFLAG,
	PW_SHIELDHIT,
	PW_SPEEDBURST,
	PW_DISINT_4,
	PW_SPEED,
	PW_CLOAKED,
	PW_FORCE_ENLIGHTENED_LIGHT,
	PW_FORCE_ENLIGHTENED_DARK,
	PW_FORCE_BOON,
	PW_YSALAMIRI,
	PW_INVINCIBLE,
	PW_GALAK_SHIELD,
	PW_FORCE_PUSH,
	PW_FORCE_PUSH_RHAND,
	PW_FORCE_PROJECTILE,
	PW_SPHERESHIELDED,
	PW_VAMPIRE, // SET_VAMPIRE (SP: PW_DISINT_2): the body is drawn only in mirrors / portals
	PW_GRASPED, // (2026-12-20) held by Force Grasp (SP: EF_FORCE_GRASPED); grasp plays grip's choke anim on him too, this tells
	// the cgame to draw grasp's blur and not grip's choke effects. No item: never dropped or shown on the HUD

	PW_NUM_POWERUPS
} powerup_t;

typedef enum
{
	HI_NONE,

	HI_SEEKER,
	HI_SHIELD,
	HI_MEDPAC,
	HI_MEDPAC_BIG,
	HI_BINOCULARS,
	HI_SENTRY_GUN,
	HI_JETPACK,

	HI_HEALTHDISP,
	HI_AMMODISP,
	HI_EWEB,
	HI_CLOAK,

	HI_FLAMETHROWER,
	HI_SWOOP,
	HI_DROIDEKA,
	HI_SPHERESHIELD,

	HI_GRAPPLE,

	HI_NUM_HOLDABLE
} holdable_t;

typedef enum {
	CTFMESSAGE_FRAGGED_FLAG_CARRIER,
	CTFMESSAGE_FLAG_RETURNED,
	CTFMESSAGE_PLAYER_RETURNED_FLAG,
	CTFMESSAGE_PLAYER_CAPTURED_FLAG,
	CTFMESSAGE_PLAYER_GOT_FLAG
} ctfMsg_t;

#define PW_REMOVE_AT_DEATH ((1<<PW_MEDITATE)|(1<<PW_BATTLESUIT)|(1<<PW_CLOAKED)|(1<<PW_GALAK_SHIELD)|(1<<PW_INVINCIBLE)|(1<<PW_FORCE_PUSH)|(1<<PW_FORCE_PUSH_RHAND))
// reward sounds (stored in ps->persistant[PERS_PLAYEREVENTS])
#define	PLAYEREVENT_DENIEDREWARD		0x0001
#define	PLAYEREVENT_GAUNTLETREWARD		0x0002
//OJKFIXME: add holy shit :D
#define PLAYEREVENT_HOLYSHIT			0x0004

// entityState_t->event values
// entity events are for effects that take place reletive
// to an existing entities origin.  Very network efficient.

// two bits at the top of the entityState->event field
// will be incremented with each change in the event so
// that an identical event started twice in a row can
// be distinguished.  And off the value with ~EV_EVENT_BITS
// to retrieve the actual event number
#define	EV_EVENT_BIT1		0x00000100
#define	EV_EVENT_BIT2		0x00000200
#endif
#define	EV_EVENT_BITS		(EV_EVENT_BIT1|EV_EVENT_BIT2)

#ifdef SP_GAME
using entity_event_t = enum
{
	EV_NONE,
#else
#define	EVENT_VALID_MSEC	300

typedef enum
{
	PDSOUND_NONE,
	PDSOUND_PROTECTHIT,
	PDSOUND_PROTECT,
	PDSOUND_ABSORBHIT,
	PDSOUND_ABSORB,
	PDSOUND_FORCEJUMP,
	PDSOUND_FORCEGRIP
} pdSounds_t;

typedef enum {
	EV_NONE,

	EV_CLIENTJOIN,
#endif

	EV_FOOTSTEP,
	EV_FOOTSTEP_METAL,
	EV_FOOTSPLASH,
	EV_FOOTWADE,
	EV_SWIM,

	EV_STEP_4,
	EV_STEP_8,
	EV_STEP_12,
	EV_STEP_16,

#ifdef SP_GAME
	EV_FALL_SHORT,
	EV_FALL_MEDIUM,
	EV_FALL_FAR,
#else
	EV_FALL,

	EV_JUMP_PAD,			// boing sound at origin, jump sound on player

	EV_GHOUL2_MARK,			//create a projectile impact mark on something with a client-side g2 instance.

	EV_GLOBAL_DUEL,
	EV_PRIVATE_DUEL,
#endif

	EV_JUMP,
	EV_ROLL,
	EV_WATER_TOUCH,	// foot touches
	// foot touches
	EV_WATER_LEAVE,	// foot leaves
	// foot leaves
	EV_WATER_UNDER,	// head touches
	// head touches
	EV_WATER_CLEAR,	// head leaves
	// head leaves
	EV_WATER_GURP1,	// need air 1
	// need air 1
	EV_WATER_GURP2,	// need air 2
	// need air 2
	EV_WATER_DROWN,	// drowned
	// drowned
	EV_LAVA_TOUCH,	// foot touches
	// foot touches
	EV_LAVA_LEAVE,	// foot leaves
	// foot leaves
	EV_LAVA_UNDER,	// head touches
	// head touches

	EV_ITEM_PICKUP,			// normal item pickups are predictable
#ifndef SP_GAME
	EV_GLOBAL_ITEM_PICKUP,	// powerup / team sounds are broadcast to everyone

	EV_VEH_FIRE,
#endif

	EV_NOAMMO,
	EV_CHANGE_WEAPON,
	EV_FIRE_WEAPON,
	EV_ALTFIRE,
#ifdef SP_GAME
	EV_POWERUP_SEEKER_FIRE,
	EV_POWERUP_BATTLESUIT,
	EV_USE,

	EV_REPLICATOR,

	EV_BATTERIES_CHARGED,
#else
	EV_SABER_ATTACK,
	EV_SABER_HIT,
	EV_SABER_BLOCK,
	EV_SABER_BODY_HIT,
	EV_SABER_CLASHFLARE,
	EV_SABER_SLAM,
	EV_SABER_UNHOLSTER,
	EV_BECOME_JEDIMASTER,
	EV_DISRUPTOR_MAIN_SHOT,
	EV_DISRUPTOR_SNIPER_SHOT,
	EV_DISRUPTOR_SNIPER_MISS,
	EV_DISRUPTOR_HIT,
	EV_DISRUPTOR_ZOOMSOUND,

	EV_PREDEFSOUND,

	EV_TEAM_POWER,

	EV_SCREENSHAKE,

	EV_BLOCKSHAKE,

	EV_LOCALTIMER,

	EV_SLAMTIMER,

	EV_DASHTIMER,

	EV_USE,			// +Use key

	EV_USE_ITEM0,
	EV_USE_ITEM1,
	EV_USE_ITEM2,
	EV_USE_ITEM3,
	EV_USE_ITEM4,
	EV_USE_ITEM5,
	EV_USE_ITEM6,
	EV_USE_ITEM7,
	EV_USE_ITEM8,
	EV_USE_ITEM9,
	EV_USE_ITEM10,
	EV_USE_ITEM11,
	EV_USE_ITEM12,
	EV_USE_ITEM13,
	EV_USE_ITEM14,
	EV_USE_ITEM15,
	EV_USE_ITEM16,

	EV_ITEMUSEFAIL,

	EV_ITEM_RESPAWN,
	EV_ITEM_POP,
	EV_PLAYER_TELEPORT_IN,
	EV_PLAYER_TELEPORT_OUT,
#endif

	EV_GRENADE_BOUNCE,		// eventParm will be the soundindex
	// eventParm will be the soundindex
	EV_MISSILE_STICK,		// eventParm will be the soundindex

#ifdef SP_GAME
	// eventParm will be the soundindex

	EV_BMODEL_SOUND,
#else
	EV_PLAY_EFFECT,
	EV_PLAY_EFFECT_ID,
	EV_PLAY_PORTAL_EFFECT_ID,

	EV_PLAYDOORSOUND,
	EV_PLAYDOORLOOPSOUND,
	EV_BMODEL_SOUND,

	EV_MUTE_SOUND,
	EV_VOICECMD_SOUND,
#endif
	EV_GENERAL_SOUND,
	EV_GLOBAL_SOUND,		// no attenuation
#ifdef SP_GAME
	// no attenuation

	EV_PLAY_EFFECT,
	EV_PLAY_MUZZLE_EFFECT,
	EV_STOP_EFFECT,

	EV_TARGET_BEAM_DRAW,

	EV_DISRUPTOR_MAIN_SHOT,
	EV_DISRUPTOR_SNIPER_SHOT,
	EV_DISRUPTOR_SNIPER_MISS,

	EV_DEMP2_ALT_IMPACT,
	//NEW for JKA weapons:
	EV_CONC_ALT_SHOT,
	EV_CONC_ALT_MISS,
	//END JKA weapons
	EV_PAIN,
	EV_DEATH1,
	EV_DEATH2,
	EV_DEATH3,

	EV_MISSILE_HIT,
	EV_MISSILE_MISS,

	EV_DISINTEGRATION,
#else
	EV_GLOBAL_TEAM_SOUND,
	EV_ENTITY_SOUND,

	EV_PLAY_ROFF,

	EV_GLASS_SHATTER,
	EV_DEBRIS,
	EV_MISC_MODEL_EXP,

	EV_CONC_ALT_IMPACT,

	EV_MISSILE_HIT,
	EV_MISSILE_MISS,
	EV_MISSILE_MISS_METAL,
	EV_BULLET,				// otherEntity is the shooter

	EV_PAIN,
	EV_DEATH1,
	EV_DEATH2,
	EV_DEATH3,
	EV_OBITUARY,
	EV_POWERUP_QUAD,

	EV_POWERUP_BATTLESUIT,

	EV_FORCE_DRAINED,

	EV_GIB_PLAYER,			// gib a previously living player
	EV_SCOREPLUM,			// score plum

	EV_CTFMESSAGE,

	EV_BODYFADE,

	EV_SIEGE_ROUNDOVER,
	EV_SIEGE_OBJECTIVECOMPLETE,

	EV_DESTROY_GHOUL2_INSTANCE,

	EV_DESTROY_WEAPON_MODEL,

	EV_GIVE_NEW_RANK,
	EV_SET_FREE_SABER,
	EV_SET_FORCE_DISABLE,

	EV_WEAPON_CHARGE,
	EV_WEAPON_CHARGE_ALT,

	EV_SHIELD_HIT,

	EV_DEBUG_LINE,
	EV_TESTLINE,
	EV_STOPLOOPINGSOUND,
	EV_STARTLOOPINGSOUND,
	EV_TAUNT,
#endif

	//rww - Begin NPC sound events
	EV_ANGER1,	//Say when acquire an enemy when didn't have one before
	//Say when acquire an enemy when didn't have one before
	EV_ANGER2,
	EV_ANGER3,

	EV_VICTORY1,	//Say when killed an enemy
	//Say when killed an enemy
	EV_VICTORY2,
	EV_VICTORY3,

	EV_CONFUSE1,	//Say when confused
	//Say when confused
	EV_CONFUSE2,
	EV_CONFUSE3,

	EV_PUSHED1,		//Say when pushed
	//Say when pushed
	EV_PUSHED2,
	EV_PUSHED3,

	EV_CHOKE1,		//Say when choking
	//Say when choking
	EV_CHOKE2,
	EV_CHOKE3,

	EV_FFWARN,		//ffire founds
	//ffire founds
	EV_FFTURN,
	//extra sounds for ST
	EV_CHASE1,
	EV_CHASE2,
	EV_CHASE3,
	EV_COVER1,
	EV_COVER2,
	EV_COVER3,
	EV_COVER4,
	EV_COVER5,
	EV_DETECTED1,
	EV_DETECTED2,
	EV_DETECTED3,
	EV_DETECTED4,
	EV_DETECTED5,
	EV_LOST1,
	EV_OUTFLANK1,
	EV_OUTFLANK2,
	EV_ESCAPING1,
	EV_ESCAPING2,
	EV_ESCAPING3,
	EV_GIVEUP1,
	EV_GIVEUP2,
	EV_GIVEUP3,
	EV_GIVEUP4,
	EV_LOOK1,
	EV_LOOK2,
	EV_SIGHT1,
	EV_SIGHT2,
	EV_SIGHT3,
	EV_SOUND1,
	EV_SOUND2,
	EV_SOUND3,
	EV_SUSPICIOUS1,
	EV_SUSPICIOUS2,
	EV_SUSPICIOUS3,
	EV_SUSPICIOUS4,
	EV_SUSPICIOUS5,
	//extra sounds for Jedi
	EV_COMBAT1,
	EV_COMBAT2,
	EV_COMBAT3,
	EV_JDETECTED1,
	EV_JDETECTED2,
	EV_JDETECTED3,
	EV_TAUNT1,
	EV_TAUNT2,
	EV_TAUNT3,
	EV_JCHASE1,
	EV_JCHASE2,
	EV_JCHASE3,
	EV_JLOST1,
	EV_JLOST2,
	EV_JLOST3,
	EV_DEFLECT1,
	EV_DEFLECT2,
	EV_DEFLECT3,
	EV_GLOAT1,
	EV_GLOAT2,
	EV_GLOAT3,
	EV_PUSHFAIL,

#ifdef SP_GAME
	EV_CALLOUT_BEHIND,
	EV_CALLOUT_NEAR,
	EV_CALLOUT_FAR,

	EV_CALLOUT_VC_ATT,
	EV_CALLOUT_VC_ATT_PRIMARY,
	EV_CALLOUT_VC_ATT_SECONDARY,
	EV_CALLOUT_VC_DEF_GUNS,
	EV_CALLOUT_VC_DEF_POSITION,
	EV_CALLOUT_VC_DEF_PRIMARY,
	EV_CALLOUT_VC_DEF_SECONDARY,
	EV_CALLOUT_VC_REPLY_COMING,
	EV_CALLOUT_VC_REPLY_GO,
	EV_CALLOUT_VC_REPLY_NO,
	EV_CALLOUT_VC_REPLY_STAY,
	EV_CALLOUT_VC_REPLY_YES,
	EV_CALLOUT_VC_REQ_ASSIST,
	EV_CALLOUT_VC_REQ_DEMO,
	EV_CALLOUT_VC_REQ_HVY,
	EV_CALLOUT_VC_REQ_MEDIC,
	EV_CALLOUT_VC_REQ_SUPPLY,
	EV_CALLOUT_VC_REQ_TECH,
	EV_CALLOUT_VC_SPOT_AIR,
	EV_CALLOUT_VC_SPOT_DEF,
	EV_CALLOUT_VC_SPOT_EMPLACED,
	EV_CALLOUT_VC_SPOT_SNIPER,
	EV_CALLOUT_VC_SPOT_TROOP,
	EV_CALLOUT_VC_TAC_COVER,
	EV_CALLOUT_VC_TAC_FALLBACK,
	EV_CALLOUT_VC_TAC_FOLLOW,
	EV_CALLOUT_VC_TAC_HOLD,
	EV_CALLOUT_VC_TAC_SPLIT,
	EV_CALLOUT_VC_TAC_TOGETHER,

	EV_USE_ITEM,

	EV_USE_INV_BINOCULARS,
	EV_USE_INV_BACTA,
	EV_USE_INV_SEEKER,
	EV_USE_INV_LIGHTAMP_GOGGLES,
	EV_USE_INV_SENTRY,
	EV_USE_INV_CLOAK,
	EV_USE_INV_BARRIER,

	EV_USE_FORCE,

	EV_DRUGGED,
	// hit by an interrogator

	EV_GIB_PLAYER_HEADSHOT,

	EV_BODY_NOHEAD,

	EV_GIB_PLAYER,
	// gib a previously living player

	EV_DEBUG_LINE,
	EV_KOTHOS_BEAM,

	EV_LIGHTNING_STRIKE,

	EV_LIGHTNING_BOLT,

	EV_STUNNED,

	EV_SHIELD_HIT,

	EV_TESTLINE,

	EV_LOCALTIMER,

	EV_SLAMTIMER,

	EV_DASHTIMER,
};

class animation_t
{
public:
	int   firstFrame;   // was unsigned short
	int   numFrames;    // was unsigned short
	short frameLerp;    // unchanged, kept in +-32767 and never 0
	short loopFrames;   // was signed char, now short
	unsigned char glaIndex;

	void sg_export(ojk::SavedGameHelper& saved_game) const
	{
		saved_game.write<int32_t>(firstFrame);
		saved_game.write<int32_t>(numFrames);
		saved_game.write<int16_t>(frameLerp);
		saved_game.write<int16_t>(loopFrames);
		saved_game.write<uint8_t>(glaIndex);
	}

	void sg_import(ojk::SavedGameHelper& saved_game)
	{
		saved_game.read<int32_t>(firstFrame);
		saved_game.read<int32_t>(numFrames);
		saved_game.read<int16_t>(frameLerp);
		saved_game.read<int16_t>(loopFrames);
		saved_game.read<uint8_t>(glaIndex);
	}
};
// animation_t

#define MAX_ANIM_FILES	32
// per block (UPPEREVENTS / LOWEREVENTS) of an animation set. (2026-12-22, from MD9) 1200 -> 2048, as MP. Every
// animFileSet_t is in level and in the save game: saves made before this do not load.
constexpr auto MAX_ANIM_EVENTS = 2048;

//size of Anim eventData array...
constexpr auto MAX_RANDOM_ANIM_SOUNDS = 8;
#define	AED_ARRAY_SIZE				(MAX_RANDOM_ANIM_SOUNDS+3)
//indices for AEV_SOUND data
constexpr auto AED_SOUNDINDEX_START = 0;
#define	AED_SOUNDINDEX_END			(MAX_RANDOM_ANIM_SOUNDS-1)
#define	AED_SOUND_NUMRANDOMSNDS		(MAX_RANDOM_ANIM_SOUNDS)
#define	AED_SOUND_PROBABILITY		(MAX_RANDOM_ANIM_SOUNDS+1)
//indices for AEV_SOUNDCHAN data
#define	AED_SOUNDCHANNEL			(MAX_RANDOM_ANIM_SOUNDS+2)
//indices for AEV_FOOTSTEP data
constexpr auto AED_FOOTSTEP_TYPE = 0;
constexpr auto AED_FOOTSTEP_PROBABILITY = 1;
//indices for AEV_EFFECT data
constexpr auto AED_EFFECTINDEX = 0;
constexpr auto AED_BOLTINDEX = 1;
constexpr auto AED_EFFECT_PROBABILITY = 2;
constexpr auto AED_MODELINDEX = 3;
//indices for AEV_FIRE data
constexpr auto AED_FIRE_ALT = 0;
constexpr auto AED_FIRE_PROBABILITY = 1;
//indices for AEV_MOVE data
constexpr auto AED_MOVE_FWD = 0;
constexpr auto AED_MOVE_RT = 1;
constexpr auto AED_MOVE_UP = 2;
//indices for AEV_SABER_SWING data
constexpr auto AED_SABER_SWING_saber_num = 0;
constexpr auto AED_SABER_SWING_TYPE = 1;
constexpr auto AED_SABER_SWING_PROBABILITY = 2;
//indices for AEV_SABER_SPIN data
constexpr auto AED_SABER_SPIN_saber_num = 0;
constexpr auto AED_SABER_SPIN_TYPE = 1; //0 = saberspinoff, 1 = saberspin, 2-4 = saberspin1-saberspin3;
constexpr auto AED_SABER_SPIN_PROBABILITY = 2;

using animEventType_t = enum
{
	//NOTENOTE:  Be sure to update animEventTypeTable and ParseAnimationEvtBlock(...) if you change this enum list!
	AEV_NONE,
	AEV_SOUND,
	//# animID AEV_SOUND framenum sound_path randomlow randomhi chancetoplay
	AEV_FOOTSTEP,
	//# animID AEV_FOOTSTEP framenum footstepType chancetoplay
	AEV_EFFECT,
	//# animID AEV_EFFECT framenum effectpath boltName chancetoplay
	AEV_FIRE,
	//# animID AEV_FIRE framenum altfire chancetofire
	AEV_MOVE,
	//# animID AEV_MOVE framenum forwardpush rightpush uppush
	AEV_SOUNDCHAN,
	//# animID AEV_SOUNDCHAN framenum CHANNEL sound_path randomlow randomhi chancetoplay
	AEV_SABER_SWING,
	//# animID AEV_SABER_SWING framenum CHANNEL randomlow randomhi chancetoplay
	AEV_SABER_SPIN,
	//# animID AEV_SABER_SPIN framenum CHANNEL chancetoplay
	AEV_NUM_AEV
};

using animevent_t = struct animevent_s
{
	animEventType_t eventType;
	signed short    modelOnly;
	unsigned short  glaIndex;
	int             keyFrame;   // -1 = unused slot
	signed short    eventData[AED_ARRAY_SIZE];
	char* stringData;

	void sg_export(ojk::SavedGameHelper& saved_game) const
	{
		saved_game.write<int32_t>(eventType);
		saved_game.write<int16_t>(modelOnly);
		saved_game.write<uint16_t>(glaIndex);
		saved_game.write<int32_t>(keyFrame);
		saved_game.write<int16_t>(eventData);
		saved_game.write<int32_t>(stringData);
	}

	void sg_import(ojk::SavedGameHelper& saved_game)
	{
		saved_game.read<int32_t>(eventType);
		saved_game.read<int16_t>(modelOnly);
		saved_game.read<uint16_t>(glaIndex);
		saved_game.read<int32_t>(keyFrame);
		saved_game.read<int16_t>(eventData);
		saved_game.read<int32_t>(stringData);
	}
};

using footstepType_t = enum
{
	FOOTSTEP_R,
	FOOTSTEP_L,
	FOOTSTEP_HEAVY_R,
	FOOTSTEP_HEAVY_L,
	FOOTSTEP_SBD_R,
	FOOTSTEP_SBD_L,
	FOOTSTEP_HEAVY_SBD_R,
	FOOTSTEP_HEAVY_SBD_L,
	NUM_FOOTSTEP_TYPES
};

constexpr auto LOCATION_NONE = 0x00000000;

// Height layers
constexpr auto LOCATION_HEAD = 0x00000001; // [F,B,L,R] Top of head;
constexpr auto LOCATION_FACE = 0x00000002; // [F] Face [B,L,R] Head;
constexpr auto LOCATION_SHOULDER = 0x00000004; // [L,R] Shoulder [F] Throat, [B] Neck;
constexpr auto LOCATION_CHEST = 0x00000008; // [F] Chest [B] Back [L,R] Arm;
constexpr auto LOCATION_STOMACH = 0x00000010; // [L,R] Sides [F] Stomach [B] Lower Back;
constexpr auto LOCATION_GROIN = 0x00000020; // [F] Groin [B] Butt [L,R] Hip;
constexpr auto LOCATION_LEG = 0x00000040; // [F,B,L,R] Legs;
constexpr auto LOCATION_FOOT = 0x00000080; // [F,B,L,R] Bottom of Feet;
// Relative direction strike came from
constexpr auto LOCATION_LEFT = 0x00000100;
constexpr auto LOCATION_RIGHT = 0x00000200;
constexpr auto LOCATION_FRONT = 0x00000400;
constexpr auto LOCATION_BACK = 0x00000800;

// means of death
using meansOfDeath_t = enum
{
	MOD_UNKNOWN,

	// weapons
	MOD_SABER,
	MOD_BRYAR,
	MOD_BRYAR_ALT,
	MOD_BLASTER,
	MOD_BLASTER_ALT,
	MOD_DISRUPTOR,
	MOD_SNIPER,
	MOD_BOWCASTER,
	MOD_BOWCASTER_ALT,
	MOD_REPEATER,
	MOD_REPEATER_ALT,
	MOD_DEMP2,
	MOD_DEMP2_ALT,
	MOD_FLECHETTE,
	MOD_FLECHETTE_ALT,
	MOD_ROCKET,
	MOD_ROCKET_ALT,
	//NEW for JKA weapons:
	MOD_CONC,
	MOD_CONC_ALT,
	//END JKA weapons.
	MOD_THERMAL,
	MOD_THERMAL_ALT,
	MOD_DETPACK,
	MOD_LASERTRIP,
	MOD_LASERTRIP_ALT,
	MOD_MELEE,
	MOD_SEEKER,
	MOD_FORCE_GRIP,
	MOD_FORCE_LIGHTNING,
	MOD_FORCE_DRAIN,
	MOD_EMPLACED,

	// world / generic
	MOD_ELECTROCUTE,
	MOD_EXPLOSIVE,
	MOD_EXPLOSIVE_SPLASH,
	MOD_KNOCKOUT,
	MOD_ENERGY,
	MOD_ENERGY_SPLASH,
	MOD_WATER,
	MOD_SLIME,
	MOD_LAVA,
	MOD_CRUSH,
	MOD_IMPACT,
	MOD_FALLING,
	MOD_SUICIDE,
	MOD_TRIGGER_HURT,
	MOD_GAS,
	MOD_HEADSHOT,
	MOD_BODYSHOT,
	MOD_TEAM_CHANGE,

	MOD_DESTRUCTION,
	MOD_BURNING,

	MOD_PISTOL,
	MOD_PISTOL_ALT,

	MOD_LIGHTNING_STRIKE,
	MOD_Z6_ROTARY_CANNON, // appended

	NUM_MODS,
};

//---------------------------------------------------------

// gitem_t->type
using itemType_t = enum
{
#else
	EV_SIEGESPEC,
	EV_WEAPINVCHANGE,
	EV_PLAY_EFFECT_BOLTED,	// new effect event that allows server to call effects bolted to ghoul2 ents
	EV_CRYOBAN,
	EV_CRYOBAN_EXPLODE,
	EV_SMOKEGRENADE,
	EV_EMPGRENADE,
	EV_FLASHGRENADE,
	EV_ROCKETNEEDCROUCH,
	EV_JETPACK_HEAT,
	EV_GIB_PLAYER_HEADSHOT,
	EV_BODY_NOHEAD,
	EV_DRUGGED,		// hit by an interrogator
	EV_STUNNED,
	EV_SABERLOCK,
	EV_BATTERIES_CHARGED,
	EV_STASIS,
	EV_BLOCKLINE,
	EV_SABERBLASTER, // SS_BLASTER (2026-10-14): left hand pistol fire / empty / reload / lock shot (parm saberBlasterEvent_t)
	EV_CLOTH_BLAST,	// a map explosion blows mesh cloth (cg_clothMapExplosion): origin2[0] damage, origin2[1] radius (MD9 PR #27)
	EV_LIMB_MARK, // a cut-off body part landed hard: a blood mark (origin2 = the surface's normal, parm = its radius)
	EV_MATRIX_EFFECT, // SP slow motion: the cgame camera effect; time2 0 ends it
	EV_LEDGE_MANTLE, // modern ledge grab: a mantle starts - the pull up, entered parm / 255 through its clip (PM_CheckMantle)
} entity_event_t;			// There is a maximum of 256 events (8 bits transmission, 2 high bits for uniqueness)

#define MEF_NO_TIMESCALE	0x000001
#define MEF_NO_VERTBOB		0x000002
#define MEF_NO_SPIN			0x000004
#define MEF_NO_RANGEVAR		0x000008
#define MEF_HIT_GROUND_STOP	0x000010
#define MEF_REVERSE_SPIN	0x000020
#define MEF_MULTI_SPIN		0x000040
#define MEF_LOOK_AT_ENEMY	0x000200

typedef enum
{
	MATRIX_KIND_MATRIX,
	MATRIX_KIND_STASIS,
	MATRIX_KIND_STASIS_LONG
} matrixKind_t;

typedef enum {
	GTS_RED_CAPTURE,
	GTS_BLUE_CAPTURE,
	GTS_RED_RETURN,
	GTS_BLUE_RETURN,
	GTS_RED_TAKEN,
	GTS_BLUE_TAKEN,
	GTS_REDTEAM_SCORED,
	GTS_BLUETEAM_SCORED,
	GTS_REDTEAM_TOOK_LEAD,
	GTS_BLUETEAM_TOOK_LEAD,
	GTS_TEAMS_ARE_TIED
} global_team_sound_t;

typedef enum {
	TEAM_FREE,
	TEAM_RED,
	TEAM_BLUE,
	TEAM_SPECTATOR,

	TEAM_NUM_TEAMS
} team_t;

typedef enum {
	DUELTEAM_FREE,
	DUELTEAM_LONE,
	DUELTEAM_DOUBLE,

	DUELTEAM_SINGLE,		// for regular duel matches (not power duel)
} duelTeam_t;

// Time between location updates
#define TEAM_LOCATION_UPDATE_TIME		1000

// How many players on the overlay
#define TEAM_MAXOVERLAY		32

//team task
typedef enum {
	TEAMTASK_NONE,
	TEAMTASK_OFFENSE,
	TEAMTASK_DEFENSE,
	TEAMTASK_PATROL,
	TEAMTASK_FOLLOW,
	TEAMTASK_RETRIEVE,
	TEAMTASK_ESCORT,
	TEAMTASK_CAMP
} teamtask_t;

// means of death
typedef enum {
	MOD_UNKNOWN,
	MOD_STUN_BATON,
	MOD_MELEE,
	MOD_SABER,
	MOD_BRYAR_PISTOL,
	MOD_BRYAR_PISTOL_ALT,
	MOD_BLASTER,
	MOD_TURBLAST,
	MOD_DISRUPTOR,
	MOD_DISRUPTOR_SPLASH,
	MOD_DISRUPTOR_SNIPER,
	MOD_BOWCASTER,
	MOD_REPEATER,
	MOD_REPEATER_ALT,
	MOD_REPEATER_ALT_SPLASH,
	MOD_DEMP2,
	MOD_DEMP2_ALT,
	MOD_FLECHETTE,
	MOD_FLECHETTE_ALT_SPLASH,
	MOD_ROCKET,
	MOD_ROCKET_SPLASH,
	MOD_ROCKET_HOMING,
	MOD_ROCKET_HOMING_SPLASH,
	MOD_THERMAL,
	MOD_THERMAL_SPLASH,
	MOD_TRIP_MINE_SPLASH,
	MOD_TIMED_MINE_SPLASH,
	MOD_DET_PACK_SPLASH,
	MOD_VEHICLE,
	MOD_CONC,
	MOD_CONC_ALT,
	MOD_FORCE_DARK,
	MOD_SENTRY,
	MOD_WATER,
	MOD_SLIME,
	MOD_LAVA,
	MOD_CRUSH,
	MOD_TELEFRAG,
	MOD_FALLING,
	MOD_SUICIDE,
	MOD_TARGET_LASER,
	MOD_TRIGGER_HURT,
	MOD_TEAM_CHANGE,
	MOD_COLLISION,
	MOD_VEH_EXPLOSION,
	MOD_SEEKER,
	MOD_ELECTROCUTE,
	MOD_SPECTATE,
	MOD_HEADSHOT,
	MOD_BODYSHOT,
	MOD_FORCE_LIGHTNING,
	MOD_BURNING,
	MOD_GAS,
	MOD_Z6_ROTARY_CANNON, // from MovieDuels

	MOD_MAX
} meansOfDeath_t;

#define LOCATION_NONE		0x00000000

// Height layers
#define LOCATION_HEAD		0x00000001 // [F,B,L,R] Top of head
#define LOCATION_FACE		0x00000002 // [F] Face [B,L,R] Head
#define LOCATION_SHOULDER	0x00000004 // [L,R] Shoulder [F] Throat, [B] Neck
#define LOCATION_CHEST		0x00000008 // [F] Chest [B] Back [L,R] Arm
#define LOCATION_STOMACH	0x00000010 // [L,R] Sides [F] Stomach [B] Lower Back
#define LOCATION_GROIN		0x00000020 // [F] Groin [B] Butt [L,R] Hip
#define LOCATION_LEG		0x00000040 // [F,B,L,R] Legs
#define LOCATION_FOOT		0x00000080 // [F,B,L,R] Bottom of Feet
// Relative direction strike came from
#define LOCATION_LEFT		0x00000100
#define LOCATION_RIGHT		0x00000200
#define LOCATION_FRONT		0x00000400
#define LOCATION_BACK		0x00000800

//---------------------------------------------------------

// gitem_t->type
typedef enum
{
#endif
	IT_BAD,
	IT_WEAPON,				// EFX: rotate + upscale + minlight
	IT_AMMO,				// EFX: rotate
	IT_ARMOR,				// EFX: rotate + minlight
	IT_HEALTH,				// EFX: static external sphere + rotating internal
#ifndef SP_GAME
	IT_POWERUP,				// instant on, timer based// EFX: rotate + external ring that rotates
#endif
	IT_HOLDABLE,			// single use, holdable item// EFX: rotate + bob
#ifdef SP_GAME
	IT_BATTERY,
	IT_HOLOCRON,
};

using gitem_t = struct gitem_s
{
	char* classname; // spawning name
	const char* pickup_sound;
	const char* world_model;

	const char* icon;
#else
	IT_PERSISTANT_POWERUP,
	IT_BATTERY,
	IT_TEAM
} itemType_t;

typedef enum
{
	WC_MELEE,
	WC_PISTOL,
	WC_RIFLE,
	WC_HEAVY,
	WC_GRENADE,
	WC_ARMOR,
	WC_AMMO,
	WC_ITEM,
	WC_DEPLOY
} gwclass_t;

typedef struct gbuyable_s
{
	char* text;
	int			giTag;
	itemType_t	giType;
	int			quantity;
	int			price;
	gwclass_t	wc;
} gbuyable_t;

#define MAX_ITEM_MODELS 4

typedef struct gitem_s {
	char* classname;	// spawning name
	char* pickup_sound;
	char* world_model[MAX_ITEM_MODELS];
	char* view_model;
	char* icon;
#endif
	//	char		*pickup_name;	// for printing on pickup

	int quantity; // for ammo how much, or duration of powerup
	itemType_t giType; // IT_* flags

	int giTag;

#ifdef SP_GAME
	const char* precaches; // string of all models and images this item will use
	const char* sounds; // string of all sounds this item will use
	vec3_t mins; // Bbox
	vec3_t maxs; // Bbox
};

// included in both the game dll and the client
extern gitem_t bg_itemlist[];
extern const int bg_numItems;
extern weaponData_t weaponData[WP_NUM_WEAPONS];
extern ammoData_t ammoData[AMMO_MAX];

//==============================================================================

gitem_t* FindItem(const char* className);
gitem_t* FindItemForWeapon(weapon_t weapon);
gitem_t* FindItemForInventory(int inv);
#else
	char* precaches;		// string of all models and images this item will use
	char* sounds;		// string of all sounds this item will use
	char* description;
} gitem_t;

// included in both the game dll and the client

extern	gitem_t	bg_itemlist[];
extern	int		bg_numItems;

float vectoyaw(const vec3_t vec);

gitem_t* BG_FindItem(const char* classname);
gitem_t* BG_FindItemForWeapon(weapon_t weapon);
gitem_t* BG_FindItemForPowerup(powerup_t pw);
gitem_t* BG_FindItemForHoldable(holdable_t pw);
#endif

#define	ITEM_INDEX(x) ((x)-bg_itemlist)

#ifdef SP_GAME
qboolean BG_CanItemBeGrabbed(const entityState_t* ent, const playerState_t* ps);

// g_dmflags->integer flags
constexpr auto DF_NO_FALLING = 8;
constexpr auto DF_FIXED_FOV = 16;
constexpr auto DF_NO_FOOTSTEPS = 32;
constexpr auto DF_JK2ROLL = 64;
constexpr auto DF_SLIDEONHEADS = 128;
constexpr auto DF_EASYROLL = 256;
constexpr auto DF_JK2_YELLOWDFA = 512;

// content masks
constexpr auto MASK_ALL = -1;
#else
// (2026-12-21) g_aimConverge, as SP (g_weapon.cpp WP_PlayerAimRay): a player's gun shoots at what is in the middle of his
// screen, and the crosshair stays there. The game rebuilds his camera for it (g_weapon.c G_PlayerAimRay), the cgame
// takes its own (cg_draw.c CG_ScanForCrosshairEntity), so both need the aiming camera's values (cg_view.c).
#define CAMERA_BLEND_MS			250.0f	// a camera blend (aiming, saber lock, grasp) takes this long
#define AIM_CAMERA_ANGLE		0.0f	// yaw inward
#define AIM_CAMERA_PITCH		0.0f	// no pitch offset
#define AIM_CAMERA_SHOULDER		24.0f	// right-shoulder shift of a normal-sized model (cg_aimShoulder 1, BG_AimShoulderOffset)
#define AIM_CAMERA_VERT			4.0f	// slight upward shift
#define AIM_CAMERA_RANGE		50.0f	// closer to the player
qboolean BG_PlayerAimsGun(int weapon); // the guns whose shots go at the middle of the screen
float BG_AimShoulderOffset(float normal, float shoulder, float half_width, int standheight, int model_scale);

// A figure's size (iModelScale) has 10 bits on the net. 1 - 1000 is percent, 0 the normal size; 1001 - 1023 is 10.5 to
// 21.5 times the size in steps of a half. (2026-12-22: it was percent up to the end, and the emperor's hologram, 1200
// percent as in SP, arrived as 176.) Whoever sets or reads iModelScale goes through these two.
#define MODEL_SCALE_PERCENT_MAX	1000
#define MODEL_SCALE_NET_MAX		1023
int BG_ModelScaleToNet(int percent);
float BG_ModelScale(int net); // 1 = normal size
int BG_AimRayFromCamera(const vec3_t eye, const vec3_t view_dir, const vec3_t cam_org, const vec3_t cam_fwd,
	vec3_t start, vec3_t dir); // 0: from the eyes, 1: from the camera, 2: from a point level with him (check it for solid)

qboolean	BG_CanItemBeGrabbed(int gametype, const entityState_t* ent, const playerState_t* ps);
qboolean	BG_ItemNeedsUse(int gametype, const entityState_t* ent);

#define SABER_BLOCK_DUR 150		// number of milliseconds a block animation should take.

// g_dmflags->integer flags
#define	DF_NO_FALLING			8
#define DF_FIXED_FOV			16
#define	DF_NO_FOOTSTEPS			32
#define	DF_JK2ROLL		        64
#define	DF_SLIDEONHEADS			128
#define	DF_EASYROLL				256
#define	DF_JK2_YELLOWDFA		512

//rwwRMG - added in CONTENTS_TERRAIN
// content masks
#define	MASK_ALL				(0xFFFFFFFFu)
#endif
#define	MASK_SOLID				(CONTENTS_SOLID|CONTENTS_TERRAIN)
#define	MASK_PLAYERSOLID		(CONTENTS_SOLID|CONTENTS_PLAYERCLIP|CONTENTS_BODY|CONTENTS_TERRAIN)
#define	MASK_NPCSOLID			(CONTENTS_SOLID|CONTENTS_MONSTERCLIP|CONTENTS_BODY|CONTENTS_TERRAIN)
#define	MASK_DEADSOLID			(CONTENTS_SOLID|CONTENTS_PLAYERCLIP|CONTENTS_TERRAIN)
#define	MASK_WATER				(CONTENTS_WATER|CONTENTS_LAVA|CONTENTS_SLIME)
#ifdef SP_GAME
#define	MASK_OPAQUE				(CONTENTS_OPAQUE|CONTENTS_SLIME|CONTENTS_LAVA)//was CONTENTS_SOLID, not CONTENTS_OPAQUE...?
/*
Ghoul2 Insert Start
*/
#define	MASK_SHOT				(CONTENTS_SOLID|CONTENTS_BODY|CONTENTS_CORPSE|CONTENTS_SHOTCLIP|CONTENTS_TERRAIN)
/*
Ghoul2 Insert End
*/

//
// entityState_t->eType
//
using entityType_t = enum
{
#else
#define	MASK_OPAQUE_BASE		(CONTENTS_SOLID|CONTENTS_SLIME|CONTENTS_LAVA|CONTENTS_TERRAIN)
#define	MASK_OPAQUE_SP			(CONTENTS_OPAQUE|CONTENTS_SLIME|CONTENTS_LAVA|CONTENTS_TERRAIN)
#if defined(_GAME) || defined(_CGAME)
// SP's MASK_OPAQUE is what cannot be seen through (CONTENTS_OPAQUE), MP's is what is solid: on an SP map nobody saw
// through a pane of glass or a force field - a guard behind a window never noticed the player, and the mind trick
// did not reach the jailer of doom_detention behind his pane. bg_opaqueMask is SP's mask on a Mission and MP's in
// every other gametype (bg_misc.c; set by G_CacheGametype and CG_ParseServerinfo).
extern int bg_opaqueMask;
#define	MASK_OPAQUE				bg_opaqueMask
#else
#define	MASK_OPAQUE				MASK_OPAQUE_BASE
#endif
#define	MASK_SHOT_BASE		(CONTENTS_SOLID|CONTENTS_BODY|CONTENTS_CORPSE|CONTENTS_TERRAIN)
#if defined(_GAME) || defined(_CGAME)
// SP's MASK_SHOT has CONTENTS_SHOTCLIP and MP's never had it: on an SP map a shot went through the force fields of
// doom_shields and doom_comm and through the shot-only clip brushes, and whatever "can only be shot" (a breakable
// model that is not solid, the TIE fighters of doom_detention) could not be hit at all. bg_shotClip is
// CONTENTS_SHOTCLIP on a Mission and 0 in every other gametype (bg_misc.c; set by G_CacheGametype and
// CG_ParseServerinfo). The engine keeps the plain mask and leaves the bit out when it compares (sv_world.cpp).
extern int bg_shotClip;
#define	MASK_SHOT				(MASK_SHOT_BASE|bg_shotClip)
#else
#define	MASK_SHOT				MASK_SHOT_BASE
#endif

// ET_FX States (stored in model_index2)

#define	FX_STATE_OFF			0
#define FX_STATE_ONE_SHOT		1
#define FX_STATE_ONE_SHOT_LIMIT	10
#define FX_STATE_CONTINUOUS		20

//
// entityState_t->eType
//
typedef enum {
#endif
	ET_GENERAL,
	ET_PLAYER,
	ET_ITEM,
	ET_MISSILE,
#ifndef SP_GAME
	ET_SPECIAL,				// rww - force fields
	ET_HOLOCRON,			// rww - holocron icon displays
#endif
	ET_MOVER,
	ET_BEAM,
	ET_PORTAL,
	ET_SPEAKER,
	ET_PUSH_TRIGGER,
	ET_TELEPORT_TRIGGER,
	ET_INVISIBLE,
#ifdef SP_GAME
	ET_THINKER,
	ET_CLOUD,
	// dumb
	ET_TERRAIN,
	ET_GRAPPLE,
	// grapple hooked on wall

	ET_EVENTS // any of the EV_* events can be added freestanding
	// by setting eType to ET_EVENTS + eventNum
	// this avoids having to set eFlags and eventNum
};

void EvaluateTrajectory(const trajectory_t* tr, int atTime, vec3_t result);
void EvaluateTrajectoryDelta(const trajectory_t* tr, int atTime, vec3_t result);

void AddEventToPlayerstate(int newEvent, int eventParm, playerState_t* ps);
int CurrentPlayerstateEvent(playerState_t* ps);

void PlayerStateToEntityState(playerState_t* ps, entityState_t* s);

qboolean BG_PlayerTouchesItem(const playerState_t* ps, const entityState_t* item, int atTime);

// The owned weapons: stats[STAT_WEAPONS] holds weapons 0..31, stats[STAT_WEAPONS2] 32..63 (WP_Z6_ROTARY_CANNON).
// For a weapon number that is not a constant below 32 use these, a plain 1 << weapon is undefined from 32 on.
inline qboolean BG_HasWeapon(const playerState_t* ps, const int weapon)
{
	if (weapon < 0 || weapon >= WP_NUM_WEAPONS)
	{
		return qfalse;
	}
	const int bits = weapon < 32 ? ps->stats[STAT_WEAPONS] : ps->stats[STAT_WEAPONS2];
	return bits & 1 << (weapon & 31) ? qtrue : qfalse;
}

inline void BG_GiveWeapon(playerState_t* ps, const int weapon)
{
	if (weapon >= 0 && weapon < WP_NUM_WEAPONS)
	{
		ps->stats[weapon < 32 ? STAT_WEAPONS : STAT_WEAPONS2] |= 1 << (weapon & 31);
	}
}

inline void BG_TakeWeapon(playerState_t* ps, const int weapon)
{
	if (weapon >= 0 && weapon < WP_NUM_WEAPONS)
	{
		ps->stats[weapon < 32 ? STAT_WEAPONS : STAT_WEAPONS2] &= ~(1 << (weapon & 31));
	}
}

// only this weapon (the "stats[STAT_WEAPONS] = 1 << weapon" of the old code)
inline void BG_SetOnlyWeapon(playerState_t* ps, const int weapon)
{
	ps->stats[STAT_WEAPONS] = 0;
	ps->stats[STAT_WEAPONS2] = 0;
	BG_GiveWeapon(ps, weapon);
}

constexpr auto HYPERSPACE_TIME = 8000; //For hyperspace triggers (was 4000);
constexpr auto HYPERSPACE_TELEPORT_FRAC = 0.75f;
//half of what it was (10000; 30000 before that): with twice the time the ship would fly twice as far before it is
//teleported, out of the far end of the trigger_hyperspace boxes of the maps, and would never arrive
constexpr auto HYPERSPACE_SPEED = 5000.0f;
constexpr auto HYPERSPACE_TURN_RATE = 45.0f;
#else
	ET_NPC,					// ghoul2 player-like entity
	ET_TEAM,
	ET_BODY,
	ET_TERRAIN,
	ET_FX,
	ET_GRAPPLE,			// grapple hooked on wall

	ET_EVENTS				// any of the EV_* events can be added freestanding
							// by setting eType to ET_EVENTS + eventNum
							// this avoids having to set eFlags and eventNum
} entityType_t;

// Okay, here lies the much-dreaded Pat-created FSM movement chart...  Heretic II strikes again!
// Why am I inflicting this on you?  Well, it's better than hardcoded states.
// Ideally this will be replaced with an external file or more sophisticated move-picker
// once the game gets out of prototype stage.

// rww - Moved all this to bg_public so that we can access the saberMoveData stuff on the cgame
// which is currently used for determining if a saber trail should be rendered in a given frame
#ifdef LS_NONE
#undef LS_NONE
#endif

typedef enum {
	// Invalid, or saber not armed
	LS_INVALID = -1,
	// Invalid, or saber not armed
	LS_NONE = 0,

	// General movements with saber
	LS_READY,
	LS_DRAW,
	LS_DRAW2,
	LS_DRAW3,
	LS_PUTAWAY,

	// Attacks
	LS_A_TL2BR,//4
	LS_A_L2R,
	LS_A_BL2TR,
	LS_A_BR2TL,
	LS_A_R2L,
	LS_A_TR2BL,
	LS_A_T2B,
	LS_A_BACKSTAB,
	LS_A_BACKSTAB_B,
	LS_A_BACK,
	LS_A_BACK_CR,
	LS_ROLL_STAB,
	LS_A_LUNGE,
	LS_A_JUMP_T__B_,
	LS_A_JUMP_PALP_,
	LS_A_FLIP_STAB,
	LS_A_FLIP_SLASH,
	LS_JUMPATTACK_DUAL,
	LS_GRIEVOUS_LUNGE,
	LS_JUMPATTACK_ARIAL_LEFT,
	LS_JUMPATTACK_ARIAL_RIGHT,
	LS_JUMPATTACK_CART_LEFT,
	LS_JUMPATTACK_CART_RIGHT,
	LS_JUMPATTACK_STAFF_LEFT,
	LS_JUMPATTACK_STAFF_RIGHT,
	LS_BUTTERFLY_LEFT,
	LS_BUTTERFLY_RIGHT,
	LS_A_BACKFLIP_ATK,
	LS_SPINATTACK_DUAL,
	LS_SPINATTACK_GRIEV,
	LS_SPINATTACK,
	LS_LEAP_ATTACK,
	LS_LEAP_ATTACK2,
	LS_SWOOP_ATTACK_RIGHT,
	LS_SWOOP_ATTACK_LEFT,
	LS_TAUNTAUN_ATTACK_RIGHT,
	LS_TAUNTAUN_ATTACK_LEFT,
	LS_KICK_F,
	LS_KICK_F2,
	LS_KICK_B,
	LS_KICK_B2,
	LS_KICK_B3,
	LS_KICK_R,
	LS_SLAP_R,
	LS_KICK_L,
	LS_SLAP_L,
	LS_KICK_S,
	LS_KICK_BF,
	LS_KICK_RL,
	LS_KICK_F_AIR,
	LS_KICK_F_AIR2,
	LS_KICK_B_AIR,
	LS_KICK_R_AIR,
	LS_KICK_L_AIR,
	LS_STABDOWN,
	LS_STABDOWN_STAFF,
	LS_STABDOWN_DUAL,
	LS_STABDOWN_BACKHAND,
	LS_SMASHDOWN_SINGLE,
	LS_SMASHDOWN_STAFF,
	LS_SMASHDOWN_DUAL,
	LS_DUAL_SPIN_PROTECT,
	LS_DUAL_SPIN_PROTECT_GRIE,
	LS_STAFF_SOULCAL,
	LS_YODA_SPECIAL,
	LS_A1_SPECIAL,
	LS_A2_SPECIAL,
	LS_A3_SPECIAL,
	LS_A4_SPECIAL,
	LS_A5_SPECIAL,
	LS_GRIEVOUS_SPECIAL,
	LS_UPSIDE_DOWN_ATTACK,
	LS_PULL_ATTACK_STAB,
	LS_PULL_ATTACK_SWING,
	LS_SPINATTACK_ALORA,
	LS_DUAL_FB,
	LS_DUAL_LR,
	LS_HILT_BASH,
	LS_SMACK_R,
	LS_SMACK_L,

	//starts
	LS_S_TL2BR,//26
	LS_S_L2R,
	LS_S_BL2TR,//# Start of attack chaining to SLASH LR2UL
	LS_S_BR2TL,//# Start of attack chaining to SLASH LR2UL
	LS_S_R2L,
	LS_S_TR2BL,
	LS_S_T2B,

	//returns
	LS_R_TL2BR,//33
	LS_R_L2R,
	LS_R_BL2TR,
	LS_R_BR2TL,
	LS_R_R2L,
	LS_R_TR2BL,
	LS_R_T2B,

	//transitions
	LS_T1_BR__R,//40
	LS_T1_BR_TR,
	LS_T1_BR_T_,
	LS_T1_BR_TL,
	LS_T1_BR__L,
	LS_T1_BR_BL,
	LS_T1__R_BR,//46
	LS_T1__R_TR,
	LS_T1__R_T_,
	LS_T1__R_TL,
	LS_T1__R__L,
	LS_T1__R_BL,
	LS_T1_TR_BR,//52
	LS_T1_TR__R,
	LS_T1_TR_T_,
	LS_T1_TR_TL,
	LS_T1_TR__L,
	LS_T1_TR_BL,
	LS_T1_T__BR,//58
	LS_T1_T___R,
	LS_T1_T__TR,
	LS_T1_T__TL,
	LS_T1_T___L,
	LS_T1_T__BL,
	LS_T1_TL_BR,//64
	LS_T1_TL__R,
	LS_T1_TL_TR,
	LS_T1_TL_T_,
	LS_T1_TL__L,
	LS_T1_TL_BL,
	LS_T1__L_BR,//70
	LS_T1__L__R,
	LS_T1__L_TR,
	LS_T1__L_T_,
	LS_T1__L_TL,
	LS_T1__L_BL,
	LS_T1_BL_BR,//76
	LS_T1_BL__R,
	LS_T1_BL_TR,
	LS_T1_BL_T_,
	LS_T1_BL_TL,
	LS_T1_BL__L,

	//Bounces
	LS_B1_BR,
	LS_B1__R,
	LS_B1_TR,
	LS_B1_T_,
	LS_B1_TL,
	LS_B1__L,
	LS_B1_BL,

	//Deflected attacks
	LS_D1_BR,
	LS_D1__R,
	LS_D1_TR,
	LS_D1_T_,
	LS_D1_TL,
	LS_D1__L,
	LS_D1_BL,
	LS_D1_B_,

	//Reflected attacks
	LS_V1_BR,
	LS_V1__R,
	LS_V1_TR,
	LS_V1_T_,
	LS_V1_TL,
	LS_V1__L,
	LS_V1_BL,
	LS_V1_B_,

	// Broken parries
	LS_H1_T_,//
	LS_H1_TR,
	LS_H1_TL,
	LS_H1_BR,
	LS_H1_B_,
	LS_H1_BL,

	// Knockaways
	LS_K1_T_,//
	LS_K1_TR,
	LS_K1_TL,
	LS_K1_BR,
	LS_K1_BL,

	// Parries
	LS_PARRY_UP,//
	LS_PARRY_FRONT,//
	LS_PARRY_WALK,//
	LS_PARRY_WALK_DUAL,//
	LS_PARRY_WALK_STAFF,//
	LS_PARRY_UR,
	LS_PARRY_UL,
	LS_PARRY_LR,
	LS_PARRY_LL,

	// Projectile Reflections
	LS_REFLECT_UP,//
	LS_REFLECT_FRONT,//
	LS_REFLECT_UR,
	LS_REFLECT_UL,
	LS_REFLECT_LR,
	LS_REFLECT_LL,

	LS_REFLECT_ATTACK_LEFT,
	LS_REFLECT_ATTACK_RIGHT,
	LS_REFLECT_ATTACK_FRONT,

	LS_BLOCK_FULL_RIGHT,
	LS_BLOCK_FULL_LEFT,

	LS_PERFECTBLOCK_RIGHT,
	LS_PERFECTBLOCK_LEFT,

	LS_KNOCK_RIGHT,
	LS_KNOCK_LEFT,

	LS_JUMPDASH_ATTACK, // the force jump dash's attack (BOTH_FORCEJUMPDASH_ATTACK)
	LS_KICK_SWEEP, // SP's sweep kick (BOTH_SWEEP_KICK): Vader's multi-kick

	LS_MOVE_MAX
} saberMoveName_t;

typedef enum {
	Q_BR,
	Q_R,
	Q_TR,
	Q_T,
	Q_TL,
	Q_L,
	Q_BL,
	Q_B,
	Q_NUM_QUADS
} saberQuadrant_t;

typedef struct saberMoveData_s {
	char* name;
	int animToUse;
	int	startQuad;
	int	endQuad;
	unsigned animSetFlags;
	int blendTime;
	int blocking;
	saberMoveName_t chain_idle;			// What move to call if the attack button is not pressed at the end of this anim
	saberMoveName_t chain_attack;		// What move to call if the attack button (and nothing else) is pressed
	qboolean trailLength;
} saberMoveData_t;

extern saberMoveData_t	saberMoveData[LS_MOVE_MAX];

typedef enum
{
	SK_JETPACK,		//jetpack skill
	SK_PISTOL,		//blaster pistol
	SK_BLASTER,		//blaster rifle skill
	SK_THERMAL,		//thermal detenator skill
	SK_ROCKET,		//rocket launcher skill
	SK_BACTA,		//bacta tank skill
	SK_FLAMETHROWER,//flamethrower skill
	SK_BOWCASTER,	//bowcaster skill
	SK_FORCEFIELD,	//forcefield skill
	SK_CLOAK,		//cloaking device skill
	SK_SEEKER,		//seeker droid skill
	SK_SENTRY,		//sentry gun skill
	SK_DETPACK,		//detpack skill
	SK_REPEATER,	//Repeater/clone Rifle skill
	SK_DISRUPTOR,	//Disruptor/sniper rifle skill
	SK_BLUESTYLE,	//Yellow lightsaber style
	SK_REDSTYLE,	//Red lightsaber style
	SK_PURPLESTYLE,	//Purple lightsaber style
	SK_GREENSTYLE,	//Green lightsaber style
	SK_DUALSTYLE,	//Dual lightsaber style
	SK_STAFFSTYLE,	//Staff lightsaber style
	SK_REPEATERUPGRADE,//[Repeater]
	SK_FLECHETTE,//[Flechette]
	SK_BLASTERRATEOFFIREUPGRADE,//[BlasterRateOfFire]
	SK_ACROBATICS,
	SK_SHIELD,
	SK_TUSKEN_RIFLE,
	SK_MELEE,
	SK_GRENADE,
	SK_SMOKEGRENADE,
	SK_FLASHGRENADE,
	SK_CRYOBAN,
	SK_EMP,
	SK_VEHICLE,
	SK_EOPIE,
	SK_TAUNTAUN,
	SK_SWOOP,
	SK_DROIDEKA,
	SK_RANCOR,
	SK_CONCUSSION,
	SK_ELECTROPULSE,
	SK_GRAPPLE,
	NUM_SKILLS
} skills_t;

#define NUM_TOTAL_SKILLS	(NUM_FORCE_POWERS+NUM_SKILLS)

typedef enum saberType_e
{
	SABER_NONE = 0,
	SABER_SINGLE, //Base Jka
	SABER_STAFF,  //Base Jka
	//Custom Jka Sabers
	SABER_DAGGER,
	SABER_BROAD,
	SABER_PRONG,
	SABER_ARC,
	SABER_SAI,
	SABER_CLAW,
	SABER_LANCE,
	SABER_STAR,
	SABER_TRIDENT,
	SABER_SITH_SWORD,// Tavion sword
	// custom Added sabers for specific animations
	SABER_SINGLE_ANAKIN,
	SABER_SINGLE_KENOBI,
	SABER_SINGLE_KESTIS,
	SABER_SINGLE_DARKFORCES,
	SABER_SINGLE_DOOKU,
	SABER_SINGLE_GALEN,
	SABER_SINGLE_QUIGON,
	SABER_DUAL_GRIE,
	SABER_DUAL_GRIE4,
	SABER_SINGLE_KOTOR,
	SABER_SINGLE_LUKE,
	SABER_SINGLE_WINDU,
	SABER_SINGLE_MAUL,
	SABER_STAFF_MAUL,
	SABER_SINGLE_MOVIEDUELS,
	SABER_SINGLE_OBIWAN,
	SABER_SINGLE_PALP,
	SABER_SINGLE_KYLO_REN,
	SABER_SINGLE_REY,
	SABER_SINGLE_VADER,
	SABER_SINGLE_YODA,
	// custom added sabers for specific models
	SABER_SINGLE_BACKHAND,
	SABER_SINGLE_ASBACKHAND,
	SABER_STAFF_ELECTROSTAFF,
	//Misc added sabers
	SABER_SINGLE_CLASSIC,
	SABER_UNSTABLE,
	SABER_STAFF_UNSTABLE,
	SABER_THIN,
	SABER_STAFF_THIN,
	SABER_SFX,
	SABER_STAFF_SFX,
	SABER_CUSTOMSFX,
	NUM_SABERS
} saberType_t;

typedef enum
{
	WHL_NONE,
	WHL_ANKLES,
	WHL_KNEES,
	WHL_WAIST,
	WHL_TORSO,
	WHL_SHOULDERS,
	WHL_HEAD,
	WHL_UNDER
} waterHeightLevel_t;

typedef struct saberTrail_s {
	// Actual trail stuff
	int			inAction;	// controls whether should we even consider starting one
	int			duration;	// how long each trail seg stays in existence
	int			lastTime;	// time a saber segement was last stored
	vec3_t		base, dualbase;
	vec3_t		tip, dualtip;

	// Marks stuff
	qboolean	haveOldPos[2];
	vec3_t		oldPos[2];
	vec3_t		oldNormal[2];	// store this in case we don't have a connect-the-dots situation
	//	..then we'll need the normal to project a mark blob onto the impact point
} saberTrail_t;

typedef struct bladeInfo_s {
	qboolean		active;
	saber_colors_t	color;
	float			radius;
	float			length, lengthMax, lengthOld;
	float			desiredLength;
	vec3_t			muzzlePoint, muzzlePointOld;
	vec3_t			muzzleDir, muzzleDirOld;
	saberTrail_t	trail;
	int				hitWallDebounceTime;
	int				storageTime;
	int				extendDebounce;
} bladeInfo_t;

#define MAX_BLADES 8

typedef enum saber_styles_e {
	SS_NONE = 0,
	SS_FAST,
	SS_MEDIUM,
	SS_STRONG,
	SS_DESANN,
	SS_TAVION,
	SS_DUAL,
	SS_STAFF,
	SS_BLASTER, // SS_BLASTER (2026-10-14): saber right hand + bryar pistol left hand, appended so existing values do not shift
	SS_NUM_SABER_STYLES
} saber_styles_t;

// SS_BLASTER (2026-10-14): the left hand bryar pistol of SS_BLASTER (visual only, no inventory weapon)
#define SABERBLASTER_CLIP_SIZE		20			// bryar shots per clip
#define SABERBLASTER_RELOAD_TIME	1000		// ms, alt attack + attack
#define SABERBLASTER_LOCK_CHARGE	1500		// ms of charging in a saberlock before the shot
#define SABERBLASTER_CLIP_SLOT		AMMO_MAX	// unused ps.ammo[] slot (networked): shots used from the clip (0 = full)
// the charged shot (Jace 2026-10-31): walk + dash fire on release; held past CHARGE_START the shot charges, a level
// more every (CHARGE_FULL - CHARGE_START) / (CHARGE_LEVELS - 1) ms, full at CHARGE_FULL (= the saberlock shot).
// A charged shot costs 1 + its level from the clip
#define SABERBLASTER_CHARGE_START	300			// ms held before the charge starts (shorter = a tap, a normal shot)
#define SABERBLASTER_CHARGE_FULL	1500		// ms held to full charge
#define SABERBLASTER_CHARGE_LEVELS	3
int BG_SaberBlasterChargeLevel(int held, int clip_used);
// the gun arm (2026-11-16, item 404): the shot / charge anims (BOTH_FORCELIGHTNING(_RELEASE), BOTH_FORCEGRIP_HOLD while
// charging) only time and network the shot now; the body plays its legs anim there (server + cgame) and the cgame
// puts the left arm in BOTH_ATTACK_DUAL's pistol pose (CG_SaberBlasterArmPose)
#define SABERBLASTER_AIM_RAISE		120			// ms the gun arm takes to go out; the shot waits for it
qboolean BG_SaberBlasterAimAnim(int torso_anim, int weapon, int saber_anim_level, int charge_start);
int BG_SaberBlasterTorsoAnim(int torso_anim, int legs_anim, int weapon, int saber_anim_level, int charge_start);

typedef enum
{
	SBE_FIRE,		// EV_SABERBLASTER parms
	SBE_EMPTY,
	SBE_RELOAD,
	SBE_LOCKSHOT,
	SBE_CHARGE,
	SBE_CHARGED1,	// the charged shot (2026-10-31), level 1 .. SABERBLASTER_CHARGE_LEVELS
	SBE_CHARGED2,
	SBE_CHARGED3
} saberBlasterEvent_t;

int BG_NextSaberStyleInCycle(int style);

//SABER FLAGS
//Old bools converted to a flag now
#define SFL_NOT_LOCKABLE			(1<<0)//can't get into a saberlock
#define SFL_NOT_THROWABLE			(1<<1)//can't be thrown - FIXME: maybe make this a max level of force saber throw that can be used with this saber?
#define SFL_NOT_DISARMABLE			(1<<2)//can't be dropped
#define SFL_NOT_ACTIVE_BLOCKING		(1<<3)//don't to try to block incoming shots with this saber
#define SFL_TWO_HANDED				(1<<4)//uses both hands
#define SFL_SINGLE_BLADE_THROWABLE	(1<<5)//can throw this saber if only the first blade is on
#define SFL_RETURN_DAMAGE			(1<<6)//when returning from a saber throw, it keeps spinning and doing damage
//NEW FLAGS
#define SFL_ON_IN_WATER				(1<<7)//if set, weapon stays active even in water
#define SFL_BOUNCE_ON_WALLS			(1<<8)//if set, the saber will bounce back when it hits solid architecture (good for real-sword type mods)
#define SFL_BOLT_TO_WRIST			(1<<9)//if set, saber model is bolted to wrist, not in hand... useful for things like claws & shields, etc.
//#define SFL_STICK_ON_IMPACT		(1<<?)//if set, the saber will stick in the wall when thrown and hits solid architecture (good for sabers that are meant to be thrown).
//#define SFL_NO_ATTACK				(1<<?)//if set, you cannot attack with the saber (for sabers/weapons that are meant to be thrown only, not used as melee weapons).
//Move Restrictions
#define SFL_NO_PULL_ATTACK			(1<<10)//if set, cannot do pull+attack move (move not available in MP anyway)
#define SFL_NO_BACK_ATTACK			(1<<11)//if set, cannot do back-stab moves
#define SFL_NO_STABDOWN				(1<<12)//if set, cannot do stabdown move (when enemy is on ground)
#define SFL_NO_WALL_RUNS			(1<<13)//if set, cannot side-run or forward-run on walls
#define SFL_NO_WALL_FLIPS			(1<<14)//if set, cannot do backflip off wall or side-flips off walls
#define SFL_NO_WALL_GRAB			(1<<15)//if set, cannot grab wall & jump off
#define SFL_NO_ROLLS				(1<<16)//if set, cannot roll
#define SFL_NO_FLIPS				(1<<17)//if set, cannot do flips
#define SFL_NO_CARTWHEELS			(1<<18)//if set, cannot do cartwheels
#define SFL_NO_KICKS				(1<<19)//if set, cannot do kicks (can't do kicks anyway if using a throwable saber/sword)
#define SFL_NO_MIRROR_ATTACKS		(1<<20)//if set, cannot do the simultaneous attack left/right moves (only available in Dual Lightsaber Combat Style)
#define SFL_NO_ROLL_STAB			(1<<21)//if set, cannot do roll-stab move at end of roll
//SABER FLAGS2
//Primary Blade Style
#define SFL2_NO_WALL_MARKS			(1<<0)//if set, stops the saber from drawing marks on the world (good for real-sword type mods)
#define SFL2_NO_DLIGHT				(1<<1)//if set, stops the saber from drawing a dynamic light (good for real-sword type mods)
#define SFL2_NO_BLADE				(1<<2)//if set, stops the saber from drawing a blade (good for real-sword type mods)
#define SFL2_NO_CLASH_FLARE			(1<<3)//if set, the saber will not do the big, white clash flare with other sabers
#define SFL2_NO_DISMEMBERMENT		(1<<4)//if set, the saber never does dismemberment (good for pointed/blunt melee weapons)
#define SFL2_NO_IDLE_EFFECT			(1<<5)//if set, the saber will not do damage or any effects when it is idle (not in an attack anim).  (good for real-sword type mods)
#define SFL2_ALWAYS_BLOCK			(1<<6)//if set, the blades will always be blocking (good for things like shields that should always block)
#define SFL2_NO_MANUAL_DEACTIVATE	(1<<7)//if set, the blades cannot manually be toggled on and off
#define SFL2_TRANSITION_DAMAGE		(1<<8)//if set, the blade does damage in start, transition and return anims (like strong style does)
//Secondary Blade Style
#define SFL2_NO_WALL_MARKS2			(1<<9)//if set, stops the saber from drawing marks on the world (good for real-sword type mods)
#define SFL2_NO_DLIGHT2				(1<<10)//if set, stops the saber from drawing a dynamic light (good for real-sword type mods)
#define SFL2_NO_BLADE2				(1<<11)//if set, stops the saber from drawing a blade (good for real-sword type mods)
#define SFL2_NO_CLASH_FLARE2		(1<<12)//if set, the saber will not do the big, white clash flare with other sabers
#define SFL2_NO_DISMEMBERMENT2		(1<<13)//if set, the saber never does dismemberment (good for pointed/blunt melee weapons)
#define SFL2_NO_IDLE_EFFECT2		(1<<14)//if set, the saber will not do damage or any effects when it is idle (not in an attack anim).  (good for real-sword type mods)
#define SFL2_ALWAYS_BLOCK2			(1<<15)//if set, the blades will always be blocking (good for things like shields that should always block)
#define SFL2_NO_MANUAL_DEACTIVATE2	(1<<16)//if set, the blades cannot manually be toggled on and off
#define SFL2_TRANSITION_DAMAGE2		(1<<17)//if set, the blade does damage in start, transition and return anims (like strong style does)

#define SABER_NAME_LENGTH (64)
typedef struct saberInfo_s {
	char			name[SABER_NAME_LENGTH];				// entry in sabers.cfg, if any
	char			fullName[SABER_NAME_LENGTH];			// the "Proper Name" of the saber, shown in UI
	saberType_t		type;									// none, single or staff
	char			model[MAX_QPATH];						// hilt model
	qhandle_t		skin;									// registered skin id
	int				soundOn;								// game soundindex for turning on sound
	int				soundLoop;								// game soundindex for hum/loop sound
	int				soundOff;								// game soundindex for turning off sound
	int				numBlades;
	bladeInfo_t		blade[MAX_BLADES];						// blade info - like length, trail, origin, dir, etc.
	int				stylesLearned;							// styles you get when you get this saber, if any
	int				stylesForbidden;						// styles you cannot use with this saber, if any
	int				maxChain;								// how many moves can be chained in a row with this weapon (-1 is infinite, 0 is use default behavior)
	int				forceRestrictions;						// force powers that cannot be used while this saber is on (bitfield) - FIXME: maybe make this a limit on the max level, per force power, that can be used with this type?
	int				lockBonus;								// in saberlocks, this type of saber pushes harder or weaker
	int				parryBonus;								// added to strength of parry with this saber
	int				breakParryBonus, breakParryBonus2;		// added to strength when hit a parry
	int				disarmBonus, disarmBonus2;				// added to disarm chance when win saberlock or have a good parry (knockaway)
	saber_styles_t	singleBladeStyle;						// makes it so that you use a different style if you only have the first blade active

	//these values are global to the saber, like all of the ones above
	int				saberFlags, saberFlags2;				// from SFL(2)_ list above

	//done in cgame (client-side code)
	qhandle_t		spinSound;								// none - if set, plays this sound as it spins when thrown
	qhandle_t		swingSound[3];							// none - if set, plays one of these 3 sounds when swung during an attack - NOTE: must provide all 3!!!

	//done in game (server-side code)
	float			moveSpeedScale;							// 1.0 - you move faster/slower when using this saber
	float			animSpeedScale;							// 1.0 - plays normal attack animations faster/slower

	//done in both cgame and game (BG code)
	int				kataMove;								// LS_INVALID - if set, player will execute this move when they press both attack buttons at the same time
	int				lungeAtkMove;							// LS_INVALID - if set, player will execute this move when they crouch+fwd+attack
	int				jumpAtkUpMove;							// LS_INVALID - if set, player will execute this move when they jump+attack
	int				jumpAtkFwdMove;							// LS_INVALID - if set, player will execute this move when they jump+fwd+attack
	int				jumpAtkBackMove;						// LS_INVALID - if set, player will execute this move when they jump+back+attack
	int				jumpAtkRightMove;						// LS_INVALID - if set, player will execute this move when they jump+rightattack
	int				jumpAtkLeftMove;						// LS_INVALID - if set, player will execute this move when they jump+left+attack
	int				readyAnim;								// -1 - anim to use when standing idle
	int				drawAnim;								// -1 - anim to use when drawing weapon
	int				putawayAnim;							// -1 - anim to use when putting weapon away
	int				tauntAnim;								// -1 - anim to use when hit "taunt"
	int				bowAnim;								// -1 - anim to use when hit "bow"
	int				meditateAnim;							// -1 - anim to use when hit "meditate"
	int				flourishAnim;							// -1 - anim to use when hit "flourish"
	int				gloatAnim;								// -1 - anim to use when hit "gloat"
	int	            surrenderAnim;			                // -1 - anim to use when hit "surrender"

	//***NOTE: you can only have a maximum of 2 "styles" of blades, so this next value, "bladeStyle2Start" is the number of the first blade to use these value on... all blades before this use the normal values above, all blades at and after this number use the secondary values below***
	int				bladeStyle2Start;						// 0 - if set, blades from this number and higher use the following values (otherwise, they use the normal values already set)

	//***The following can be different for the extra blades - not setting them individually defaults them to the value for the whole saber (and first blade)***

	//done in cgame (client-side code)
	int				trailStyle, trailStyle2;				// 0 - default (0) is normal, 1 is a motion blur and 2 is no trail at all (good for real-sword type mods)
	int				g2MarksShader, g2MarksShader2;			// none - if set, the game will use this shader for marks on enemies instead of the default "gfx/damage/saberglowmark"
	int				g2WeaponMarkShader, g2WeaponMarkShader2;// none - if set, the game will ry to project this shader onto the weapon when it damages a person (good for a blood splatter on the weapon)
	qhandle_t		hit_sound[3], hit2Sound[3];				// none - if set, plays one of these 3 sounds when saber hits a person - NOTE: must provide all 3!!!
	qhandle_t		blockSound[3], block2Sound[3];			// none - if set, plays one of these 3 sounds when saber/sword hits another saber/sword - NOTE: must provide all 3!!!
	qhandle_t		bounceSound[3], bounce2Sound[3];		// none - if set, plays one of these 3 sounds when saber/sword hits a wall and bounces off (must set bounceOnWall to 1 to use these sounds) - NOTE: must provide all 3!!!
	int				blockEffect, blockEffect2;				// none - if set, plays this effect when the saber/sword hits another saber/sword (instead of "saber/saber_block.efx")
	int				hitPersonEffect, hitPersonEffect2;		// none - if set, plays this effect when the saber/sword hits a person (instead of "saber/blood_sparks_mp.efx")
	int				hitOtherEffect, hitOtherEffect2;		// none - if set, plays this effect when the saber/sword hits something else damagable (instead of "saber/saber_cut.efx")
	int				bladeEffect, bladeEffect2;				// none - if set, plays this effect at the blade tag

	//done in game (server-side code)
	float			knockbackScale, knockbackScale2;		// 0 - if non-zero, uses damage done to calculate an appropriate amount of knockback
	float			damageScale, damageScale2;				// 1 - scale up or down the damage done by the saber
	float			splashRadius, splashRadius2;			// 0 - radius of splashDamage
	int				splashDamage, splashDamage2;			// 0 - amount of splashDamage, 100% at a distance of 0, 0% at a distance = splashRadius
	float			splashKnockback, splashKnockback2;		// 0 - amount of splashKnockback, 100% at a distance of 0, 0% at a distance = splashRadius

	int			BPregenRate;

	char			brokenSaber1[SABER_NAME_LENGTH];	// "" - breakable saber staffs: when it breaks the right hand gets this saber
	char			brokenSaber2[SABER_NAME_LENGTH];	// "" - and the left hand this one
} saberInfo_t;
#define MAX_SABERS 2

bgEntity_t* PM_BGEntForNum(int num);
qboolean BG_KnockDownable(const playerState_t* ps);
qboolean BG_LegalizedForcePowers(char* power_out, size_t power_out_size, int max_rank, qboolean free_saber, int team_force, int gametype, int fp_disabled);

// given a boltmatrix, return in vec a normalised vector for the axis requested in flags
void BG_GiveMeVectorFromMatrix(mdxaBone_t* boltMatrix, int flags, vec3_t vec);

void BG_IK_MoveArm(void* ghoul2, int lHandBolt, int time, const entityState_t* ent, int basePose, vec3_t desiredPos, qboolean* ikInProgress,
	vec3_t origin, vec3_t angles, vec3_t scale, int blendTime, qboolean forceHalt);

void BG_G2PlayerAngles(void* ghoul2, int motionBolt, entityState_t* cent, int time, vec3_t cent_lerpOrigin,
	vec3_t cent_lerpAngles, matrix3_t legs, vec3_t legsAngles, qboolean* tYawing,
	qboolean* tPitching, qboolean* lYawing, float* tYawAngle, float* tPitchAngle,
	float* lYawAngle, int frametime, vec3_t turAngles, vec3_t modelScale, int ciLegs,
	int ciTorso, int* corrTime, vec3_t lookAngles, vec3_t lastHeadAngles, int lookTime,
	const entityState_t* emplaced, int* crazySmoothFactor, int ManualBlockingFlags, int animIndex);

void BG_G2ATSTAngles(void* ghoul2, int time, vec3_t cent_lerpAngles);

//BG anim utility functions:

int BG_AnimLength(int index, animNumber_t anim);
float BG_GetSelfTorsoAnimPoint(const playerState_t* ps, const int animSetIndex);
float BG_GetLegsAnimPoint(const playerState_t* ps, const int animSetIndex);

qboolean PM_InSpecialJump(int anim);
qboolean PM_InSaberStandAnim(int anim);
qboolean PM_InReboundJump(int anim);
qboolean PM_InReboundHold(int anim);
qboolean BG_LedgePullAnim(int anim); // modern ledge grab (g_ledgeGrabModern): a pull up with its own root motion
void BG_LedgeClimbDrawOffset(int anim, float q, float scale, float* up, float* fwd);
qboolean BG_LedgeSetClimbAnim(int anim); // a climb of the two ledge sets (it ends on its origin)
int BG_LedgeSetBlend(int old_anim, int new_anim); // msec to blend into a clip of the ledge sets (0: the usual)
float BG_LedgeAnimSpeed(int effectFlags, int anim); // how much faster a ledge clip plays (PEF_LEDGEFAST)
qboolean PM_InReboundRelease(int anim);
#endif

qboolean PM_InLedgeMove(int anim);
qboolean In_LedgeIdle(int anim);
#ifdef SP_GAME
// Items
extern cvar_t* g_pullitems;
extern cvar_t* g_pushitems;
extern cvar_t* g_gripitems;
extern cvar_t* g_stasistems;
extern cvar_t* g_sentryexplode;

// SS_BLASTER (2026-10-14): saber in the right hand, a bryar pistol (visual only, no inventory weapon) in the left
constexpr auto SABERBLASTER_CLIP_SIZE = 20; // bryar shots per clip
constexpr auto SABERBLASTER_RELOAD_TIME = 1000; // ms, alt attack + attack
constexpr auto SABERBLASTER_CLIP_SLOT = AMMO_MAX; // unused ps.ammo[] slot: shots used from the clip (0 = full clip)
// the charged shot (Jace 2026-10-31): walk + dash fire on release; held past CHARGE_START the shot charges, a level
// more every (CHARGE_FULL - CHARGE_START) / (CHARGE_LEVELS - 1) ms, full at CHARGE_FULL (= the saberlock shot).
// A charged shot costs 1 + its level from the clip
constexpr int SABERBLASTER_CHARGE_START = 300; // ms held before the charge starts (shorter = a tap, a normal shot)
constexpr int SABERBLASTER_CHARGE_FULL = 1500; // ms held to full charge
constexpr int SABERBLASTER_CHARGE_LEVELS = 3;
int BG_NextSaberStyleInCycle(int style);
extern cvar_t* g_saberBlasterAimArc;
extern cvar_t* g_saberBlasterAIFire; // SS_BLASTER (2026-10-24)
extern cvar_t* g_saberBlasterAimRange;
extern cvar_t* g_saberBlasterLockCharge;
#else
qboolean PM_InBackFlip(int anim);
qboolean BG_DirectFlippingAnim(int anim);
qboolean PM_SaberInAttack(int move);
qboolean PM_SaberInSpecial(int move);
qboolean PM_KickMove(int move);
qboolean PM_SaberInIdle(int move);
qboolean PM_FlippingAnim(int anim);
qboolean PM_SpinningSaberAnim(int anim);
qboolean PM_SaberInSpecialAttack(int anim);
qboolean PM_SaberInKata(saberMoveName_t saberMove);
qboolean PM_InKataAnim(const int anim);
qboolean PM_InKataBotDashDodgeAnim(const int anim);
qboolean PM_KickingAnim(int anim);
qboolean PM_PunchAnim(int anim);
qboolean BG_InRoll(const playerState_t* ps, int anim);
qboolean BG_GunStanceStanding(const playerState_t* ps, const bgEntity_t* ent, const usercmd_t* cmd, const animation_t* animations, int* gunClass); // stands in a gun stance (bg_pmove.c, bg_gunStance)
qboolean BG_FootIKOddClass(int npc_class); // NPC classes without foot IK - the server keeps their slope poses (bg_pmove.c)
qboolean BG_InDeathAnim(int anim);
qboolean BG_StrafeAnim(int anim); // a side step (bg_pmove.c PM_SPStrafeLegsAnim) (MD9 PR #27)
qboolean BG_StrafeLeftAnim(int anim); // ... to the left
qboolean BG_GunStancePoseAnim(int anim); // a gun stance of the weapon set or its idle (bg_pmove.c, bg_gunStance)
qboolean BG_GunStanceTimedAnim(int anim); // a shot / reload / fail / recharge clip of the weapon set
int BG_GunStanceOfClip(int anim); // the stance such a clip belongs to, or -1
qboolean BG_InSaberLockOld(int anim);
qboolean PM_InSaberLock(int anim);

void PM_SaberStartTransAnim(int clientNum, int saberAnimLevel, int weapon, int anim, float* animSpeed, int
	fatigued);

void WP_ForcePowerDrain(playerState_t* ps, forcePowers_t force_power, int override_amt);
void WP_SaberFatigueRegenerate(playerState_t* ps, int override_amt);
void WP_BlasterFatigueRegenerate(playerState_t* ps, int override_amt);
void BG_ForcePowerKill(playerState_t* ps);

void	BG_EvaluateTrajectory(const trajectory_t* tr, int at_time, vec3_t result);
void	BG_EvaluateTrajectoryDelta(const trajectory_t* tr, int at_time, vec3_t result);

void	BG_AddPredictableEventToPlayerstate(int new_event, int event_parm, playerState_t* ps);

void	BG_TouchJumpPad(playerState_t* ps, const entityState_t* jumppad);
qboolean BG_ClothBlastSize(int weapon, qboolean altFire, float* radius, float* strength);	// a missile's blast on mesh cloth

// the MD weapon / force wheel's state in a usercmd (cgame cg_weapons.c CG_MDWheel_CmdFlags): the top bits of its weapon
// byte, above every weapon number (WP_NUM_WEAPONS must stay at most 64). BG_MDWheel_UserCmd takes them out again
#define MDWHEEL_CMD_OPEN	0x40	// the wheel is open: when it closes the server gives the view's pitch back (g_active.c)
#define MDWHEEL_CMD_BUTTONS	0x80	// attack / alt attack are the wheel's: they are taken out of the move
#define MDWHEEL_CMD_FLAGS	(MDWHEEL_CMD_OPEN | MDWHEEL_CMD_BUTTONS)
int BG_MDWheel_UserCmd(usercmd_t* cmd);

void	BG_PlayerStateToEntityState(playerState_t* ps, entityState_t* s, qboolean snap);
void	BG_PlayerStateToEntityStateExtraPolate(playerState_t* ps, entityState_t* s, int time, qboolean snap);

qboolean	BG_PlayerTouchesItem(const playerState_t* ps, const entityState_t* item, int at_time);

void	BG_InitAnimsets(void);
void	BG_ClearAnimsets(void);
int		bg_parse_animation_file(const char* filename, animation_t* anim_set, qboolean is_humanoid);
// SJE: per-model skeletons (like SP). A model.glm may name its own GLA; its <GLA dir>/animation.cfg is then used.
int		BG_ParseAnimationFileForGLA(const char* glaName);	// glaName as G2API_GetGLAName gives it (no .gla); -1 on failure
qboolean BG_AnimSetIsHumanoid(int animIndex);		// slot 0, or a set whose skeleton has the humanoid bones (was: index == 0)
qboolean BG_AnimSetIsHumanoidLike(int animIndex);	// the above, or the rockettrooper slot 1 (was: index <= 1)
qboolean BG_ModelOwnSkeletonGLA(const char* modelName, char* glaOut, int glaOutSize); // model uses its own player-capable GLA?
qboolean BG_AnimSetIsRocketTrooper(int animIndex);	// the rockettrooper skeleton's set (slot 1, players/rockettrooper/animation.cfg)
qboolean BG_AnimSetIsGonk(int animIndex);			// the gonk's own set (a player / bot drawn as the gonk)
int		BG_SkeletonClass(int NPC_class, int animIndex);	// the NPC class whose bone layout the skeleton has (players: from the anim set)
// SJE: jetpack bot classes (players and bots of these botclasses)
qboolean BG_ClassIsJetpackFlyer(int botclass);		// flies with the jetpack like SP's Boba/Mando/rockettrooper (double tap jump, bot flight AI)
qboolean BG_ClassHasBuiltInJetpack(int botclass);	// the jets are part of the model (*jet1/*jet2): no jetpack model drawn
// SJE: creature/droid player skeletons. BG_ModelOwnSkeletonGLA accepts any own skeleton with model_root, an animation.cfg
// and BOTH_STAND1; BG_ModelSkeletonFlags says which player bolts/bones it has. The botclass decides what it needs.
#define SKELF_OWN		0x0001	// the model uses its own skeleton that BG_ModelOwnSkeletonGLA accepts
#define SKELF_RHAND		0x0002	// *r_hand
#define SKELF_LHAND		0x0004	// *l_hand
#define SKELF_HEAD		0x0008	// *head_top, ceyebrow, *head_t or *head_eyes
#define SKELF_MOTION	0x0010	// Motion
#define SKELF_LLUMBAR	0x0020	// lower_lumbar
#define SKELF_ULUMBAR	0x0040	// upper_lumbar
#define SKELF_CRANIUM	0x0080	// cranium
#define SKELF_FULL		0x0100	// every bolt/bone the humanoid player code needs (the old, fixed test): no class limits
int		BG_ModelSkeletonFlags(const char* modelName);	// SKELF_* of the model's own skeleton, 0 when it has none / it is unusable
// MD->SJE parity (2026-10-13): MovieDuels' skeleton rules (bg_skeleton.c), the same the renderers use (R_SJE_ChooseAnimGLA)
qboolean BG_IsHumanoidFamilyPath(const char* path);	// a GLA / cfg path in a humanoid-family folder (_humanoid*, JK2anims, ...)
qboolean BG_IsOwnSkeletonModel(const char* model);	// MD's bone rule: the glm has neither the master's nor 72 bones, cfg next to its GLA
qboolean BG_GLAFallsBackToMaster(const char* gla, int meshBones); // the renderer puts this glm on the master _humanoid GLA
qboolean BG_ClassIsCreature(int botclass);			// a creature/droid class that may use a skeleton without the full humanoid bolts
qboolean BG_ClassSkeletonOk(int botclass, int skelFlags);	// may a model with these SKELF_* flags be played as this class?
qboolean BG_ClassHasNoFists(int botclass);			// gets no melee either (R2/R5: stun only; gonk, protocol: nothing), as the SP NPC files
qboolean BG_ClassCantJump(int botclass);			// SP PM_GentCantJump droids
qboolean BG_AnimSetCantJump(int animIndex);			// own skeleton without a real jump anim (galak_mech, mark1...)
qboolean BG_AnimSetCantCrouch(int animIndex);		// own skeleton without a real crouch anim (protocol, R2/R5, gonk...)
qboolean BG_ClassIsWholeBody(int botclass);			// every anim drives the whole body (no separate torso/weapon anims)
qboolean BG_ClassCreatureSize(int botclass, float* halfWidth, int* standheight, int* crouchheight); // SP .npc width/height
int		BG_ClassCreatureScale(int botclass);		// SP .npc scale (percent), 0 = not a creature class
int		BG_ClassCreatureAttackAnim(int botclass, int weapon, qboolean alt);	// the SP attack anim of a creature class, -1 = none
int		BG_ClassCreatureNPCClass(int botclass);		// the SP NPC class of a creature class (death effects), CLASS_NONE otherwise
#ifndef _GAME
int		BG_ParseAnimationEvtFile(const char* as_filename, const int animFileIndex, const int eventFileIndex);
#endif

qboolean BG_HasAnimation(int AnimIndex, int animation);
int		PM_PickAnim(int AnimIndex, int min_anim, int max_anim);

int BG_GetItemIndexByTag(int tag, int type);

qboolean BG_IsUsingMediumWeap(const playerState_t* ps);
qboolean BG_IsUsingHeavyWeap(const playerState_t* ps);

qboolean BG_IsItemSelectable(int item);
qboolean BG_IsOutcastSPMap(const char* mapname); // bg_misc.c: a Jedi Outcast SP map
qboolean BG_IsLMSGametype(const int gametype);

qboolean BG_HasYsalamiri(int gametype, const playerState_t* ps);
qboolean BG_CanUseFPNow(int gametype, const playerState_t* ps, int time, forcePowers_t power);

void* BG_Alloc(int size);
void* BG_AllocUnaligned(int size);
void* BG_TempAlloc(int size);
void BG_TempFree(int size);
char* BG_StringAlloc(const char* source);
qboolean BG_OutOfMemory(void);

qboolean BG_IsWhiteSpace(char c);

void BG_BLADE_ActivateTrail(bladeInfo_t* blade, float duration);
void BG_BLADE_DeactivateTrail(bladeInfo_t* blade, float duration);
void BG_SI_Activate(saberInfo_t* saber);
void BG_SI_Deactivate(saberInfo_t* saber);
void BG_SI_BladeActivate(saberInfo_t* saber, int iBlade, qboolean bActive);
qboolean BG_SI_Active(const saberInfo_t* saber);
void BG_SI_SetLength(saberInfo_t* saber, float length);
void BG_SI_SetDesiredLength(saberInfo_t* saber, float len, int bladeNum);
void BG_SI_SetLengthGradual(saberInfo_t* saber, int time);
float BG_SI_Length(const saberInfo_t* saber);
float BG_SI_LengthMax(const saberInfo_t* saber);
void BG_SI_ActivateTrail(saberInfo_t* saber, float duration);
void BG_SI_DeactivateTrail(saberInfo_t* saber, float duration);
extern void BG_AttachToRancor(void* ghoul2, float ranc_yaw, vec3_t ranc_origin, int time, qhandle_t* modelList, vec3_t modelScale, qboolean in_mouth, vec3_t out_origin, vec3_t out_angles, matrix3_t out_axis);
void BG_ClearRocketLock(playerState_t* ps);
extern void BG_AttachToSandCreature(void* ghoul2, float ranc_yaw, vec3_t ranc_origin, int time, qhandle_t* modelList, vec3_t modelScale, vec3_t out_origin, vec3_t out_angles, vec3_t out_axis[3]);

extern int WeaponIdleAnim[WP_NUM_WEAPONS];

extern int WeaponReadyAnim[WP_NUM_WEAPONS];
extern int WeaponReadyAnim2[WP_NUM_WEAPONS];

extern int WeaponAttackAnim[WP_NUM_WEAPONS];
extern int WeaponAttackAnim2[WP_NUM_WEAPONS];

extern int WeaponAltAttackAnim[WP_NUM_WEAPONS];
extern int WeaponAltAttackAnim2[WP_NUM_WEAPONS];

extern int WeaponAimAnim[WP_NUM_WEAPONS];
extern int WeaponAimAnim2[WP_NUM_WEAPONS];

extern int WeaponAltAimAnim[WP_NUM_WEAPONS];
extern int WeaponAltAimAnim2[WP_NUM_WEAPONS];

extern int WeaponAimingAnim[WP_NUM_WEAPONS];
extern int WeaponAimingAnim2[WP_NUM_WEAPONS];

extern int force_power_dark_light[NUM_FORCE_POWERS];

//KNOCKDOWN HOLD
#define PLAYER_KNOCKDOWN_HOLD_EXTRA_TIME	1000
#define NPC_KNOCKDOWN_HOLD_EXTRA_TIME	    1500
#define BOT_KNOCKDOWN_HOLD_EXTRA_TIME	    1000
//KNOCKOVERHOLD
#define PLAYER_KNOCKOVER_HOLD_EXTRA_TIME	300
#define NPC_KNOCKOVER_HOLD_EXTRA_TIME	    400
#define BOT_KNOCKOVER_HOLD_EXTRA_TIME	    1000

#define MAX_WALL_GRAB_SLOPE	0.2f

#define ARENAS_PER_TIER		4
#define MAX_ARENAS			1024
#define	MAX_ARENAS_TEXT		8192

#define MAX_BOTS			1024
#define MAX_BOTS_TEXT		8192

#define	HYPERSPACE_TIME				8000 //For hyperspace triggers (was 4000)
#define	HYPERSPACE_TELEPORT_FRAC	0.75f
//half of what it was (10000; 30000 before that): with twice the time the ship would fly twice as far before it is
//teleported, out of the far end of the trigger_hyperspace boxes of the maps, and would never arrive
#define	HYPERSPACE_SPEED			5000.0f
#define	HYPERSPACE_TURN_RATE		45.0f

extern const char* gametypeStringShort[GT_MAX_GAME_TYPE];
const char* BG_GetGametypeString(int gametype);
int BG_GetGametypeForString(const char* gametype);

// the saber builder (from JA Enhanced): a built hilt's parts are skins in its model's folder
qboolean BG_SaberIsCustomBuilt(const char* saber_name);
qboolean BG_SaberBuiltSkin(const char* saber_name, const char* saberModel, const char* parts, char* skinOut, int skinOutSize);

#define BOT_SABER_PENDING_MASK     0x1
#define BOT_PENDING_STAND_ANIM     0x2
#define BOT_SABER_PENDING_DELAY_MS 400 // milliseconds delay before cycling saber style

// bg_weather.c: the global weather effects ("*rain", "*acidrain", "*lava", ...: CS_EFFECTS strings starting with '*')
// as seen by the gameplay code, and a gameplay "is this point outside" test for the game (works on dedicated servers,
// no renderer) and the cgame
#define BG_WEATHER_MAX_WINDS	10	// as the vanilla renderer's wind zones (MAX_WIND_ZONES): all kinds of wind together
#define BG_WIND_CONSTANT		10	// windKind: "constantwind"
#define BG_WIND_ZONE			11	// windKind: "windzone" (a wind in a box only, the map's fx_wind_zone)
typedef struct bgWeatherState_s
{
	qboolean raining; // lightrain / rain / heavyrain / acidrain
	float saberFizzChance; // chance per 50 ms (one SP server frame) that a lit saber blade fizzes in the rain (as SP)
	qboolean acidPain; // standing outside hurts: set by "acidrain", toggled by "outsidepain" (as SP vanilla)
	qboolean outsideShake; // the view shakes outside: toggled by "outsideshake" (SP: fx_rain's OUTSIDE_SHAKE, t1_rail)

	// the winds, in the order they came (constantwind, wind, gustingwind, swirlingwind, windzone), as the renderers keep
	// them: the changing ones from the server time (qcommon/q_windgust.h), so the server and every client agree
	int numWinds;
	int windKind[BG_WEATHER_MAX_WINDS];			// WINDGUST_* (q_windgust.h), BG_WIND_CONSTANT or BG_WIND_ZONE
	unsigned int windSeed[BG_WEATHER_MAX_WINDS];	// the changing ones
	vec3_t windVel[BG_WEATHER_MAX_WINDS];			// constant winds and zones
	vec3_t windMins[BG_WEATHER_MAX_WINDS];			// zones: their box
	vec3_t windMaxs[BG_WEATHER_MAX_WINDS];
} bgWeatherState_t;

void BG_WeatherReset(bgWeatherState_t* ws);
void BG_WeatherParseCommand(bgWeatherState_t* ws, const char* command);
qboolean BG_WeatherPointOutside(const vec3_t point, int pass_entity_num);
float BG_WeatherWindAt(const bgWeatherState_t* ws, int timeMs, const vec3_t point, vec3_t dir); // speed, dir: as the renderers
qboolean BG_WeatherGust(const vec3_t point, int timeMs, int clientNum, vec3_t dir); // BOTH_WIND: a strong gust, outside
#define BG_WEATHER_NUM_PRESETS	10	// weather presets 0 (none) - 9, see BG_WeatherPresetName
const char* BG_WeatherPresetName(int preset);
#endif
