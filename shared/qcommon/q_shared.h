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

#pragma once

#ifndef SP_GAME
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

// q_shared.h -- included first by ALL program modules.
// A user mod should never modify this file

#define PRODUCT_NAME			"SerenityJediEngine2027-MP"

#define CLIENT_WINDOW_TITLE "SerenityJediEngine2027 (MP)"
#define CLIENT_CONSOLE_TITLE "SerenityJediEngine2027 Console (MP)"
#define HOMEPATH_NAME_UNIX "SerenityJediEngine2027"
#define HOMEPATH_NAME_WIN "SerenityJediEngine2027"
#define HOMEPATH_NAME_MACOSX HOMEPATH_NAME_WIN

#define	BASEGAME "base"
#define SerenityJediEngine2027GAME "SerenityJediEngine2027"

#include "qcommon/q3_script_dirs.h"

#define MAX_TEAMNAME 32
#define MAX_MASTER_SERVERS      5	// number of supported master servers

#define BASE_COMPAT // some unused and leftover code has been stripped out, but this breaks compatibility
#endif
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

// q_shared.h -- included first by ALL program modules.
// A user mod should never modify this file

#include "qcommon/q_math.h"
#include "qcommon/q_color.h"
#include "qcommon/q_string.h"

#ifdef SP_GAME
#ifdef _MSC_VER
#pragma warning(disable : 4018)     // signed/unsigned mismatch
#pragma warning(disable : 4100)		// unreferenced formal parameter
#pragma warning(disable : 4125)		// decimal digit terminates octal escape sequence
#pragma warning(disable : 4127)		// conditional expression is constant
#pragma warning(disable : 4244)		//'conversion' conversion from 'type1' to 'type2', possible loss of data
#pragma warning(disable : 4284)		// return type not UDT
#pragma warning(disable : 4310)		// cast truncates constant value
#pragma warning(disable : 4514)		//unreferenced inline/local function has been removed
#pragma warning(disable : 4710)		// not inlined
#pragma warning(disable : 4711)		// selected for automatic inline expansion
#pragma warning(disable : 4786)		// identifier was truncated
#pragma warning(disable : 4996)		// This function or variable may be unsafe.
#pragma warning(disable : 5208)	    // This function or variable may be unsafe.
#endif

//rww - conveniently toggle "gore" code, for model decals and stuff.
#ifndef JK2_MODE
#define _G2_GORE
#endif // !JK2_MODE

#if JK2_MODE
#define PRODUCT_NAME		 "SerenityJediEngineJO2027-SP"

#define CLIENT_WINDOW_TITLE  "SerenityJediEngineJO2027 (SP)"
#define CLIENT_CONSOLE_TITLE "SerenityJediEngineJO2027 Console (SP)"
#define HOMEPATH_NAME_UNIX   "SerenityJediEngineJO2027"
#define HOMEPATH_NAME_WIN    "SerenityJediEngineJO2027"
#define HOMEPATH_NAME_MACOSX HOMEPATH_NAME_WIN
#else

#define PRODUCT_NAME         "SerenityJediEngine2027-SP"

constexpr auto CLIENT_WINDOW_TITLE = "SerenityJediEngine2027 (SP)";
constexpr auto CLIENT_CONSOLE_TITLE = "SerenityJediEngine2027 Console (SP)";
constexpr auto HOMEPATH_NAME_UNIX = "SerenityJediEngine2027";
constexpr auto HOMEPATH_NAME_WIN = "SerenityJediEngine2027";
#define HOMEPATH_NAME_MACOSX HOMEPATH_NAME_WIN
#endif

constexpr auto BASEGAME = "base";
constexpr auto SerenityJediEngine2027GAME = "SerenityJediEngine2027";

#include "qcommon/q3_script_dirs.h"

#define Q3CONFIG_NAME PRODUCT_NAME ".cfg"

#define BASE_SAVE_COMPAT // this is defined to disable/fix some changes that break save compatibility
#else
#include "qcommon/disablewarnings.h"

#include "game/teams.h" //npc team stuff

#define Q3_INFINITE			16777216

#define MAX_WORLD_COORD		( 64 * 1024 )
#define MIN_WORLD_COORD		( -64 * 1024 )
#define WORLD_SIZE			( MAX_WORLD_COORD - MIN_WORLD_COORD )

//Pointer safety utilities
#define VALID( a )		( a != NULL )
#define	VALIDATE( a )	( assert( a ) )

#define	VALIDATEV( a )	if ( a == NULL ) {	assert(0);	return;			}
#define	VALIDATEB( a )	if ( a == NULL ) {	assert(0);	return qfalse;	}
#define VALIDATEP( a )	if ( a == NULL ) {	assert(0);	return NULL;	}
#endif

#define VALIDSTRING( a )	( ( a != NULL ) && ( a[0] != '\0' ) )
#ifndef SP_GAME
#define VALIDENT( e )		( ( e != NULL ) && ( (e)->inuse ) )
#endif

//JAC: Added
#define ARRAY_LEN( x ) ( sizeof( x ) / sizeof( *(x) ) )
#define STRING( a ) #a
#define XSTRING( a ) STRING( a )

#ifdef SP_GAME
#ifndef FINAL_BUILD
#ifdef _WIN32
#define G2_PERFORMANCE_ANALYSIS
#endif
#endif

#include <cassert>
#include <cmath>
#include <cfloat>
#include <cstdio>
#include <cstdarg>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include <cctype>
#include <climits>
#include <cerrno>
#include <cstddef>

#ifdef __cplusplus
#include <cmath>
#endif
#else
/*
#define G2_EHNANCEMENTS

#ifdef G2_EHNANCEMENTS
//these two will probably explode if they're defined independent of one another.
//rww - RAGDOLL_BEGIN
#define JK2_RAGDOLL
//rww - RAGDOLL_END
//rww - Bone cache for multiplayer base.
#define MP_BONECACHE
#endif
*/

#ifndef FINAL_BUILD
// may want to enable timing and leak checking again. requires G2API changes.
//	#define G2_PERFORMANCE_ANALYSIS
//	#define _FULL_G2_LEAK_CHECKING
//	extern int g_Ghoul2Allocations;
//	extern int g_G2ServerAlloc;
//	extern int g_G2ClientAlloc;
//	extern int g_G2AllocServer;
#endif

#include <assert.h>
#include <math.h>
#include <float.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <ctype.h>
#include <limits.h>
#include <errno.h>
#include <stddef.h>
#endif

//Ignore __attribute__ on non-gcc platforms
#if !defined(__GNUC__) && !defined(__attribute__)
#define __attribute__(x)
#endif

#if defined(__GNUC__)
#define UNUSED_VAR __attribute__((unused))
#else
#define UNUSED_VAR
#endif

#if (defined _MSC_VER)
#define Q_EXPORT __declspec(dllexport)
#elif (defined __SUNPRO_C)
#define Q_EXPORT __global
#elif ((__GNUC__ >= 3) && (!__EMX__) && (!sun))
#define Q_EXPORT __attribute__((visibility("default")))
#else
#define Q_EXPORT
#endif

#if defined(__GNUC__)
#define NORETURN __attribute__((noreturn))
#elif defined(_MSC_VER)
#define NORETURN __declspec(noreturn)
#endif

// this is the define for determining if we have an asm version of a C function
#if (defined(_M_IX86) || defined(__i386__)) && !defined(__sun__)
#define id386	1
#else
#define id386	0
#endif

#if (defined(powerc) || defined(powerpc) || defined(ppc) || defined(__ppc) || defined(__ppc__)) && !defined(C_ONLY)
#define idppc	1
#else
#define idppc	0
#endif

#include "qcommon/q_platform.h"

#ifdef SP_GAME
#include "qcommon/ojk_saved_game_helper_fwd.h"

// ================================================================
// TYPE DEFINITIONS
// ================================================================

using qhandle_t = int32_t;
using thandle_t = int32_t;
using fxHandle_t = int32_t;
using sfxHandle_t = int32_t;
using fileHandle_t = int32_t;
using clipHandle_t = int32_t;
#else
typedef union fileBuffer_u {
	void* v;
	char* c;
	byte* b;
} fileBuffer_t;

typedef int32_t qhandle_t, thandle_t, fxHandle_t, sfxHandle_t, fileHandle_t, clipHandle_t;
#endif

#define NULL_HANDLE ((qhandle_t)0)
#define NULL_SOUND ((sfxHandle_t)0)
#define NULL_FX ((fxHandle_t)0)
#define NULL_SFX ((sfxHandle_t)0)
#define NULL_FILE ((fileHandle_t)0)
#define NULL_CLIP ((clipHandle_t)0)

#define PAD(base, alignment)	(((base)+(alignment)-1) & ~((alignment)-1))
#define PADLEN(base, alignment)	(PAD((base), (alignment)) - (base))

#define PADP(base, alignment)	((void *) PAD((intptr_t) (base), (alignment)))

#ifdef __GNUC__
#define QALIGN(x) __attribute__((aligned(x)))
#else
#define QALIGN(x)
#endif

#ifndef NULL
// NOTE: This is all c++ so casting to void * is wrong
#define nullptr ((void *)0)
#endif

#define INT_ID( a, b, c, d ) (uint32_t)((((a) & 0xff) << 24) | (((b) & 0xff) << 16) | (((c) & 0xff) << 8) | ((d) & 0xff))

// the game guarantees that no string from the network will ever
// exceed MAX_STRING_CHARS
#ifdef SP_GAME
constexpr auto MAX_STRING_CHARS = 1024; // max length of a string passed to Cmd_TokenizeString;
constexpr auto MAX_STRING_TOKENS = 1024; // max tokens resulting from Cmd_TokenizeString;
constexpr auto MAX_TOKEN_CHARS = 1024; // max length of an individual token;

constexpr auto MAX_INFO_STRING = 4096;
constexpr auto MAX_INFO_KEY = 1024;
constexpr auto MAX_INFO_VALUE = 1024;

constexpr auto BIG_INFO_STRING = 8192; // used for system info key only;
constexpr auto BIG_INFO_KEY = 8192;
constexpr auto BIG_INFO_VALUE = 8192;
#else
#define	MAX_STRING_CHARS	1024	// max length of a string passed to Cmd_TokenizeString
#define	MAX_STRING_TOKENS	1024	// max tokens resulting from Cmd_TokenizeString
#define	MAX_TOKEN_CHARS		1024	// max length of an individual token

#define	MAX_INFO_STRING		4096
#define	MAX_INFO_KEY		1024
#define	MAX_INFO_VALUE		1024

#define	BIG_INFO_STRING		8192  // used for system info key only
#define	BIG_INFO_KEY		8192
#define	BIG_INFO_VALUE		8192

#define NET_ADDRSTRMAXLEN 96 // maximum length of an IPv6 address string including trailing '\0'

// moved these from ui_local.h so we can access them everywhere
#define MAX_ADDRESSLENGTH		256//64
#define MAX_HOSTNAMELENGTH		256//22
#define MAX_MAPNAMELENGTH		256//16
#define MAX_STATUSLENGTH		256//64
#endif

#define MAX_QPATH 64		// max length of a quake game pathname;
#ifdef SP_GAME
#ifdef PATH_MAX
#define MAX_OSPATH			PATH_MAX
#else
constexpr auto MAX_OSPATH = 256; // max length of a filesystem pathname;
#endif

constexpr auto MAX_NAME_LENGTH = 64; // max length of a client name;

// parameters for command buffer stuffing
using cbufExec_t = enum
{
#else
#ifdef PATH_MAX
#define MAX_OSPATH			PATH_MAX
#else
#define	MAX_OSPATH			256		// max length of a filesystem pathname
#endif

#define	MAX_NAME_LENGTH		64		// max length of a client name
#define MAX_NETNAME			72

#define	MAX_SAY_TEXT	150

// paramters for command buffer stuffing
typedef enum {
#endif
	EXEC_NOW,			// don't return until completed, a VM should NEVER use this,
	// don't return until completed, a VM should NEVER use this,
	// because some commands might cause the VM to be unloaded...
	EXEC_INSERT,		// insert at current position, but don't run yet
#ifdef SP_GAME
	// insert at current position, but don't run yet
	EXEC_APPEND // add to end of the command buffer (normal case)
};
#else
	EXEC_APPEND			// add to end of the command buffer (normal case)
} cbufExec_t;
#endif

//
// these aren't needed by any of the VMs.  put in another header?
//
#define	MAX_MAP_AREA_BYTES		32		// bit vector of area visibility

// Light Style Constants

#define LS_STYLES_START			0
#define LS_NUM_STYLES			32
#define	LS_SWITCH_START			(LS_STYLES_START+LS_NUM_STYLES)
#define LS_NUM_SWITCH			32
#ifdef SP_GAME
#define MAX_LIGHT_STYLES		64

#define	LS_LSNONE			0xff

// print levels from renderer (FIXME: set up for game / cgame?)
using printParm_t = enum
{
#else
#if !defined MAX_LIGHT_STYLES
#define MAX_LIGHT_STYLES		64
#endif

//For system-wide prints
enum WL_e {
	WL_ERROR = 1,
	WL_WARNING,
	WL_VERBOSE,
	WL_DEBUG
};

extern float forceSpeedLevels[4];

// print levels from renderer (FIXME: set up for game / cgame?)
typedef enum {
#endif
	PRINT_ALL,
	PRINT_DEVELOPER,		// only print when "developer 1"
	// only print when "developer 1"
	PRINT_WARNING,
#ifdef SP_GAME
	PRINT_ERROR
};

// parameters to the main Error routine
using errorParm_t = enum
{
#else
	PRINT_ERROR
} printParm_t;

#ifdef ERR_FATAL
#undef ERR_FATAL			// this is be defined in malloc.h
#endif

// parameters to the main Error routine
typedef enum {
#endif
	ERR_FATAL,					// exit the entire game with a popup window
	// exit the entire game with a popup window
	ERR_DROP,					// print to console and disconnect from game
#ifndef SP_GAME
	ERR_SERVERDISCONNECT,		// don't kill server
#endif
	// print to console and disconnect from game
	ERR_DISCONNECT,				// client disconnected from the server
#ifdef SP_GAME
	// don't kill server
};

// font rendering values used by ui and cgame
constexpr auto PROP_GAP_WIDTH = 2; // 3;
constexpr auto PROP_SPACE_WIDTH = 4;
constexpr auto PROP_HEIGHT = 16;

constexpr auto PROP_TINY_SIZE_SCALE = 1;
constexpr auto PROP_SMALL_SIZE_SCALE = 1;
constexpr auto PROP_BIG_SIZE_SCALE = 1;
constexpr auto PROP_GIANT_SIZE_SCALE = 2;

constexpr auto PROP_TINY_HEIGHT = 10;
constexpr auto PROP_GAP_TINY_WIDTH = 1;
constexpr auto PROP_SPACE_TINY_WIDTH = 3;

constexpr auto PROP_BIG_HEIGHT = 24;
constexpr auto PROP_GAP_BIG_WIDTH = 3;
constexpr auto PROP_SPACE_BIG_WIDTH = 6;

constexpr auto BLINK_DIVISOR = 600;
constexpr auto PULSE_DIVISOR = 75;

constexpr auto UI_LEFT = 0x00000000; // default;
constexpr auto UI_CENTER = 0x00000001;
constexpr auto UI_RIGHT = 0x00000002;
constexpr auto UI_FORMATMASK = 0x00000007;
constexpr auto UI_SMALLFONT = 0x00000010;
constexpr auto UI_BIGFONT = 0x00000020; // default;

constexpr auto UI_DROPSHADOW = 0x00000800;
constexpr auto UI_BLINK = 0x00001000;
constexpr auto UI_INVERSE = 0x00002000;
constexpr auto UI_PULSE = 0x00004000;
#else
	ERR_NEED_CD					// pop up the need-cd dialog
} errorParm_t;

// font rendering values used by ui and cgame

#define PROP_GAP_WIDTH			2
#define PROP_SPACE_WIDTH		4
#define PROP_HEIGHT				16

#define PROP_TINY_SIZE_SCALE	1
#define PROP_SMALL_SIZE_SCALE	1
#define PROP_BIG_SIZE_SCALE		1
#define PROP_GIANT_SIZE_SCALE	2

#define PROP_TINY_HEIGHT		10
#define PROP_GAP_TINY_WIDTH		1
#define PROP_SPACE_TINY_WIDTH	3

#define PROP_BIG_HEIGHT			24
#define PROP_GAP_BIG_WIDTH		3
#define PROP_SPACE_BIG_WIDTH	6

#define BLINK_DIVISOR			200
#define PULSE_DIVISOR			75

#define UI_LEFT			0x00000000	// default
#define UI_CENTER		0x00000001
#define UI_RIGHT		0x00000002
#define UI_FORMATMASK	0x00000007
#define UI_SMALLFONT	0x00000010
#define UI_BIGFONT		0x00000020	// default

#define UI_DROPSHADOW	0x00000800
#define UI_BLINK		0x00001000
#define UI_INVERSE		0x00002000
#define UI_PULSE		0x00004000

#if defined(_DEBUG) && !defined(BSPC)
#define HUNK_DEBUG
#endif

typedef enum {
	h_high,
	h_low,
	h_dontcare
} ha_pref;

void* Hunk_Alloc(const int size, const ha_pref preference);
#endif

#define Com_Memset memset
#define Com_Memcpy memcpy

#ifdef SP_GAME
// stuff for TA's ROQ cinematic code...
//
constexpr auto CIN_system = 1;
constexpr auto CIN_loop = 2;
constexpr auto CIN_hold = 4;
constexpr auto CIN_silent = 8;
constexpr auto CIN_shader = 16;

// all drawing is done to a 640*480 virtual screen size
// and will be automatically scaled to the real resolution
constexpr auto SCREEN_WIDTH = 640;
constexpr auto SCREEN_HEIGHT = 480;

constexpr auto MINUTE_WIDTH = 4;
constexpr auto MINUTE_HEIGHT = 8;

#define TINYCHAR_WIDTH		(SMALLCHAR_WIDTH)
#define TINYCHAR_HEIGHT		(SMALLCHAR_HEIGHT/2)

constexpr auto SMALLCHAR_WIDTH = 8;
constexpr auto SMALLCHAR_HEIGHT = 16;

constexpr auto BIGCHAR_WIDTH = 16;
constexpr auto BIGCHAR_HEIGHT = 16;

constexpr auto GIANTCHAR_WIDTH = 32;
constexpr auto GIANTCHAR_HEIGHT = 48;

// Player weapons effects
using saber_colors_t = enum
{
#else
#define CIN_system	1
#define CIN_loop	2
#define	CIN_hold	4
#define CIN_silent	8
#define CIN_shader	16

#define MAX_BATTERIES	2500

typedef enum {
	BLK_NO,
	BLK_TIGHT,		// Block only attacks and shots around the saber itself, a bbox of around 12x12x12
	BLK_WIDE		// Block all attacks in an area around the player in a rough arc of 180 degrees
} saberBlockType_t;

typedef enum
{
	BLOCKED_NONE,
	BLOCKED_BOUNCE_MOVE,
	BLOCKED_PARRY_BROKEN,
	BLOCKED_ATK_BOUNCE,
	BLOCKED_UPPER_RIGHT,
	BLOCKED_UPPER_LEFT,
	BLOCKED_LOWER_RIGHT,
	BLOCKED_LOWER_LEFT,
	BLOCKED_TOP,
	BLOCKED_FRONT,
	BLOCKED_UPPER_RIGHT_PROJ,
	BLOCKED_UPPER_LEFT_PROJ,
	BLOCKED_LOWER_RIGHT_PROJ,
	BLOCKED_LOWER_LEFT_PROJ,
	BLOCKED_TOP_PROJ,
	BLOCKED_FRONT_PROJ,
	BLOCKED_BLOCKATTACK_LEFT,
	BLOCKED_BLOCKATTACK_RIGHT,
	BLOCKED_BLOCKATTACK_FRONT,
	BLOCKED_BACK
} saberBlockedType_t;

typedef enum //# movetype_e
{
	MT_STATIC = 0,
	MT_WALK,
	MT_RUNJUMP,
	MT_FLYSWIM,
	NUM_MOVETYPES
} movetype_t;

typedef enum
{
#endif
	SABER_RED,
	SABER_ORANGE,
	SABER_YELLOW,
	SABER_GREEN,
	SABER_BLUE,
	SABER_PURPLE,
	SABER_WHITE,
	SABER_BLACK,
#ifndef SP_GAME
	SABER_RGB,
#endif
	SABER_PIMP,
	SABER_SCRIPTED,
	// Custom saber glow, blade & dlight color code
	SABER_CUSTOM,
	SABER_LIME,
#ifdef SP_GAME
	SABER_RGB = 1 << 24
};

using holster_locations_t = enum
{
	HOLSTER_INVALID = -1,
	HOLSTER_NONE = 0,
	HOLSTER_HIPS,
	HOLSTER_BACK,
	HOLSTER_LHIP
};

#define randoms()	((rand () & 0x7fff) / ((float)0x7fff))
#define crandoms()	(2.0 * (randoms() - 0.5))

constexpr auto MAX_BATTERIES = 2500;

#define ENUM2STRING(arg)   { #arg,arg }
#else
	NUM_SABER_COLORS
} saber_colors_t;

typedef enum
{
	FP_FIRST = 0,//marker
	FP_HEAL = 0,//instant
	FP_LEVITATION,//hold/duration
	FP_SPEED,//duration
	FP_PUSH,//hold/duration
	FP_PULL,//hold/duration
	FP_TELEPATHY,//instant
	FP_GRIP,//hold/duration
	FP_LIGHTNING,//hold/duration
	FP_RAGE,//duration
	FP_PROTECT,
	FP_ABSORB,
	FP_TEAM_HEAL,
	FP_TEAM_FORCE,
	FP_DRAIN,
	FP_SEE,
	FP_SABER_OFFENSE,
	FP_SABER_DEFENSE,
	FP_SABERTHROW,
	// SJE SP powers ported to MP (2026-10-12). Added at the end so the indexes above, the force strings (forcepowers
	// userinfo, .fcf, bot forceinfo: a shorter string reads as level 0 for these) and the netfields keep working.
	// forcePowersKnown / forcePowersActive are 32-bit masks: room for 32 powers.
	FP_STASIS,
	FP_DESTRUCTION,
	FP_GRASP,
	FP_REPULSE,
	FP_LIGHTNING_STRIKE,
	FP_FEAR,
	FP_DEADLYSIGHT,
	FP_BLAST,
	FP_INSANITY,
	FP_BLINDING,
	FP_DARK_STASIS, // dark side: holds everyone in an arc around the caster (2026-10-27)
	FP_PROJECTION, // light side: a copy of the caster fights for him (MD 9 SP's power, 2026-11-09)
	NUM_FORCE_POWERS
} forcePowers_t;

typedef enum forcePowerLevels_e {
	FORCE_LEVEL_0,
	FORCE_LEVEL_1,
	FORCE_LEVEL_2,
	FORCE_LEVEL_3,
	NUM_FORCE_POWER_LEVELS
} forcePowerLevels_t;

#define	FORCE_LEVEL_4 (FORCE_LEVEL_3+1)
#define	FORCE_LEVEL_5 (FORCE_LEVEL_4+1)
#define FORCE_POWERS_ROSH_FROM_TWINS ((1<<FP_SPEED)|(1<<FP_GRIP)|(1<<FP_RAGE)|(1<<FP_SABERTHROW))

//rww - a C-ified structure version of the class which fires off callbacks and gives arguments to update ragdoll status.
enum sharedERagPhase
{
	RP_START_DEATH_ANIM,
	RP_END_DEATH_ANIM,
	RP_DEATH_COLLISION,
	RP_CORPSE_SHOT,
	RP_GET_PELVIS_OFFSET,  // this actually does nothing but set the pelvisAnglesOffset, and pelvisPositionOffset
	RP_SET_PELVIS_OFFSET,  // this actually does nothing but set the pelvisAnglesOffset, and pelvisPositionOffset
	RP_DISABLE_EFFECTORS  // this removes effectors given by the effectorsToTurnOff member
};

enum sharedERagEffector
{
	RE_MODEL_ROOT = 0x00000001, //"model_root"
	RE_PELVIS = 0x00000002, //"pelvis"
	RE_LOWER_LUMBAR = 0x00000004, //"lower_lumbar"
	RE_UPPER_LUMBAR = 0x00000008, //"upper_lumbar"
	RE_THORACIC = 0x00000010, //"thoracic"
	RE_CRANIUM = 0x00000020, //"cranium"
	RE_RHUMEROUS = 0x00000040, //"rhumerus"
	RE_LHUMEROUS = 0x00000080, //"lhumerus"
	RE_RRADIUS = 0x00000100, //"rradius"
	RE_LRADIUS = 0x00000200, //"lradius"
	RE_RFEMURYZ = 0x00000400, //"rfemurYZ"
	RE_LFEMURYZ = 0x00000800, //"lfemurYZ"
	RE_RTIBIA = 0x00001000, //"rtibia"
	RE_LTIBIA = 0x00002000, //"ltibia"
	RE_RHAND = 0x00004000, //"rhand"
	RE_LHAND = 0x00008000, //"lhand"
	RE_RTARSAL = 0x00010000, //"rtarsal"
	RE_LTARSAL = 0x00020000, //"ltarsal"
	RE_RTALUS = 0x00040000, //"rtalus"
	RE_LTALUS = 0x00080000, //"ltalus"
	RE_RRADIUSX = 0x00100000, //"rradiusX"
	RE_LRADIUSX = 0x00200000, //"lradiusX"
	RE_RFEMURX = 0x00400000, //"rfemurX"
	RE_LFEMURX = 0x00800000, //"lfemurX"
	RE_CEYEBROW = 0x01000000 //"ceyebrow"
};

typedef struct sharedRagDollParams_s {
	vec3_t angles;
	vec3_t position;
	vec3_t scale;
	vec3_t pelvisAnglesOffset;    // always set on return, an argument for RP_SET_PELVIS_OFFSET
	vec3_t pelvisPositionOffset; // always set on return, an argument for RP_SET_PELVIS_OFFSET

	float fImpactStrength; //should be applicable when RagPhase is RP_DEATH_COLLISION
	float fShotStrength; //should be applicable for setting velocity of corpse on shot (probably only on RP_CORPSE_SHOT)
	int me; //index of entity giving this update

	//rww - we have convenient animation/frame access in the game, so just send this info over from there.
	int startFrame;
	int endFrame;

	int collisionType; // 1 = from a fall, 0 from effectors, this will be going away soon, hence no enum

	qboolean CallRagDollBegin; // a return value, means that we are now begininng ragdoll and the NPC stuff needs to happen

	int RagPhase;

	// effector control, used for RP_DISABLE_EFFECTORS call

	int effectorsToTurnOff;  // set this to an | of the above flags for a RP_DISABLE_EFFECTORS
} sharedRagDollParams_t;

//And one for updating during model animation.
typedef struct sharedRagDollUpdateParams_s {
	vec3_t angles;
	vec3_t position;
	vec3_t scale;
	vec3_t velocity;
	int	me;
	int settleFrame;
} sharedRagDollUpdateParams_t;

//rww - update parms for ik bone stuff
typedef struct sharedIKMoveParams_s {
	char boneName[512]; //name of bone
	vec3_t desiredOrigin; //world coordinate that this bone should be attempting to reach
	vec3_t origin; //world coordinate of the entity who owns the g2 instance that owns the bone
	float movementSpeed; //how fast the bone should move toward the destination
} sharedIKMoveParams_t;

typedef struct sharedSetBoneIKStateParams_s {
	vec3_t pcjMins; //ik joint limit
	vec3_t pcjMaxs; //ik joint limit
	vec3_t origin; //origin of caller
	vec3_t angles; //angles of caller
	vec3_t scale; //scale of caller
	float radius; //bone rad
	int blendTime; //bone blend time
	int pcjOverrides; //override ik bone flags
	int startFrame; //base pose start
	int endFrame; //base pose end
	qboolean forceAnimOnBone; //normally if the bone has specified start/end frames already it will leave it alone.. if this is true, then the animation will be restarted on the bone with the specified frames anyway.
} sharedSetBoneIKStateParams_t;

enum sharedEIKMoveState
{
	IKS_NONE = 0,
	IKS_DYNAMIC,
	// (MD team) not an IK state: foot IK numbers for one bone (cgame cg_players.c CG_FootIK). The MP cgame has no
	// G2API_SetBoneAnglesMatrix, so the 3x4 matrix of SP's BONE_FOOT_IK call comes in params->pcjMins, pcjMaxs, origin
	// and angles (12 floats, row by row); the renderer's G2API_SetBoneIKState sets it with BONE_FOOT_IK (ghoul2/G2.h)
	IKS_FOOT_IK = 0x464B,
	IKS_BONE_MATRIX = 0x424D
};

//material stuff needs to be shared
typedef enum //# material_e
{
	MAT_METAL = 0,	// scorched blue-grey metal
	MAT_GLASS,		// not a real chunk type, just plays an effect with glass sprites
	MAT_ELECTRICAL,	// sparks only
	MAT_ELEC_METAL,	// sparks/electrical type metal
	MAT_DRK_STONE,	// brown
	MAT_LT_STONE,	// tan
	MAT_GLASS_METAL,// glass sprites and METAl chunk
	MAT_METAL2,		// electrical metal type
	MAT_NONE,		// no chunks
	MAT_GREY_STONE,	// grey
	MAT_METAL3,		// METAL and METAL2 chunks
	MAT_CRATE1,		// yellow multi-colored crate chunks
	MAT_GRATE1,		// grate chunks
	MAT_ROPE,		// for yavin trial...no chunks, just wispy bits
	MAT_CRATE2,		// read multi-colored crate chunks
	MAT_WHITE_METAL,// white angular chunks
	MAT_SNOWY_ROCK,	// gray & brown chunks

	NUM_MATERIALS
} material_t;

typedef enum //# lock_mode_e
{
	LM_NONE = 0,	//# Swing part to catch up with next upper part
	LM_SWING,		//# Only swing part to get within swing tolerance (usually 30 - 50 % of clamp tolerance)
	LM_CLAMP,		//# Only swing part to get within clamp tolerance
	LM_LOCKED
} lock_mode_t;

//renderFlags
#define	RF_LOCKEDANGLE	1

//rww - bot stuff that needs to be shared
#define MAX_WPARRAY_SIZE 8192 // bot route waypoints (2026-12-12, was 4096: MD's routes for t1_surprise have 6130, kor2 4173 -
// the rest was left out, with links to it). Sized by it: gWPArray here (sv_bot.cpp) and in ai_wpnav.c, the bot's route,
// fail penalties and A* lists (ai_main), the NPC route A* (NPC_AI_Path.c, waypoint numbers kept as short), g_team.c's
// spawn lists; the route file buffer is WPARRAY_BUFFER_SIZE (ai_wpnav.c)
#define MAX_NEIGHBOR_SIZE 32

#define MAX_NEIGHBOR_LINK_DISTANCE 128
#define MAX_NEIGHBOR_FORCEJUMP_LINK_DISTANCE 400

#define DEFAULT_GRID_SPACING 400

typedef struct wpneighbor_s
{
	int num;
	int forceJumpTo;
} wpneighbor_t;

typedef struct wpobject_s
{
	vec3_t origin;
	int inuse;
	int index;
	float weight;
	float disttonext;
	int flags;
	int associated_entity;

	int forceJumpTo;

	int neighbornum;
	wpneighbor_t neighbors[MAX_NEIGHBOR_SIZE];
} wpobject_t;

// all drawing is done to a 640*480 virtual screen size
// and will be automatically scaled to the real resolution
#define	SCREEN_WIDTH		640
#define	SCREEN_HEIGHT		480

#define MINUTE_WIDTH		4
#define MINUTE_HEIGHT	    8

#define TINYCHAR_WIDTH		(SMALLCHAR_WIDTH)
#define TINYCHAR_HEIGHT		(SMALLCHAR_HEIGHT >> 1) // half of SMALLCHAR_HEIGHT (a shift: no integer division warning where it is used as a float)

#define SMALLCHAR_WIDTH		8
#define SMALLCHAR_HEIGHT	16

#define BIGCHAR_WIDTH		16//
#define BIGCHAR_HEIGHT		16

#define	GIANTCHAR_WIDTH		32
#define	GIANTCHAR_HEIGHT	48
#endif

//=============================================

char* COM_SkipPath(char* pathname);
const char* COM_GetExtension(const char* name);
void COM_StripExtension(const char* in, char* out, int destsize);
qboolean COM_CompareExtension(const char* in, const char* ext);
void COM_DefaultExtension(char* path, int maxSize, const char* extension);

#ifdef SP_GAME
//JLFCALLOUT include MPNOTUSED
void COM_BeginParseSession();
void COM_EndParseSession();

// For compatibility with shared code
QINLINE void COM_BeginParseSession(const char* sessionName)
{
	COM_BeginParseSession();
}

class COM_ParseSession
{
public:
	COM_ParseSession() { COM_BeginParseSession(); };
	~COM_ParseSession() { COM_EndParseSession(); };
};

int COM_GetCurrentParseLine(void);
#else
void	COM_BeginParseSession(const char* name);
int		COM_GetCurrentParseLine();
const char* SkipWhitespace(const char* data, qboolean* hasNewLines);
#endif
char* COM_Parse(const char** data_p);
char* COM_ParseExt(const char** data_p, qboolean allow_line_breaks);
int COM_Compress(char* data_p);
#ifndef SP_GAME
void	COM_ParseError(char* format, ...);
void	COM_ParseWarning(char* format, ...);
#endif
qboolean COM_ParseString(const char** data, const char** s);
qboolean COM_ParseInt(const char** data, int* i);
qboolean COM_ParseFloat(const char** data, float* f);
qboolean COM_ParseVec4(const char** buffer, vec4_t* c);

#ifdef SP_GAME
// data is an in/out parm, returns a parsed out token

void COM_MatchToken(char** buf_p, char* match);

int Q_parseSaberColor(const char* p, float* color);
#else
//int		COM_ParseInfos( char *buf, int max, char infos[][MAX_INFO_STRING] );

#define randoms()	((rand () & 0x7fff) / ((float)0x7fff))
#define crandoms()	(2.0 * (randoms() - 0.5))

#define MAX_TOKENLENGTH		1024
#define UI_TARGET_FPS		60

#ifndef TT_STRING
//token types
#define TT_STRING					1			// string
#define TT_LITERAL					2			// literal
#define TT_NUMBER					3			// number
#define TT_NAME						4			// name
#define TT_PUNCTUATION				5			// punctuation
#endif

typedef struct pc_token_s
{
	int type;
	int subtype;
	int intvalue;
	float floatvalue;
	char string[MAX_TOKENLENGTH];
} pc_token_t;

// data is an in/out parm, returns a parsed out token

void	COM_MatchToken(const char** buf_p, char* match);
#endif
qboolean SkipBracedSection(const char** program, int depth);
#ifdef SP_GAME
void SkipBracedSection(const char** program);
#endif
void SkipRestOfLine(const char** data);

void Parse1DMatrix(const char** buf_p, int x, float* m);
void Parse2DMatrix(const char** buf_p, int y, int x, float* m);
void Parse3DMatrix(const char** buf_p, int z, int y, int x, float* m);
int Com_HexStrToInt(const char* str);

int QDECL Com_sprintf(char* dest, int size, const char* fmt, ...);

char* Com_SkipTokens(char* s, int numTokens, const char* sep);
char* Com_SkipCharset(char* s, const char* sep);

#ifdef SP_GAME
// mode parm for FS_FOpenFile
using fsMode_t = enum
{
	FS_READ,
	FS_WRITE,
	FS_APPEND,
	FS_APPEND_SYNC
};

using fsOrigin_t = enum
{
	FS_SEEK_CUR,
	FS_SEEK_END,
	FS_SEEK_SET
};

//=============================================
char* QDECL va(const char* format, ...);

constexpr auto TRUNCATE_LENGTH = 64;
#else
void Com_RandomBytes(byte* string, int len);

// mode parm for FS_FOpenFile
typedef enum {
	FS_READ,
	FS_WRITE,
	FS_APPEND,
	FS_APPEND_SYNC
} fsMode_t;

typedef enum {
	FS_SEEK_CUR,
	FS_SEEK_END,
	FS_SEEK_SET
} fsOrigin_t;

//=============================================

// 64-bit integers for global rankings interface
// implemented as a struct for qvm compatibility
typedef struct qint64_s {
	byte	b0;
	byte	b1;
	byte	b2;
	byte	b3;
	byte	b4;
	byte	b5;
	byte	b6;
	byte	b7;
} qint64;

int FloatAsInt(float f);

char* QDECL va(const char* format, ...);

#define TRUNCATE_LENGTH	64
#endif
void Com_TruncateLongString(char* buffer, const char* s);

//=============================================

//
// key / value info strings
//
#ifdef SP_GAME
const char* Info_ValueForKey(const char* s, const char* key);
#else
char* Info_ValueForKey(const char* s, const char* key);
#endif
void Info_RemoveKey(char* s, const char* key);
#ifndef SP_GAME
void Info_RemoveKey_Big(char* s, const char* key);
#endif
void Info_SetValueForKey(char* s, const char* key, const char* value);
#ifdef SP_GAME
qboolean Info_Validate(const char* s);
void Info_NextPair(const char** head, char key[MAX_INFO_KEY], char value[MAX_INFO_VALUE]);

// this is only here so the functions in q_shared.c and bg_*.c can link
void NORETURN QDECL Com_Error(int level, const char* error, ...);
void QDECL Com_Printf(const char* msg, ...);

/*
==========================================================

CVARS (console variables)

Many variables can be used for cheating purposes, so when
cheats is zero, force all unspecified variables to their
default values.
==========================================================
*/

constexpr auto CVAR_TEMP = 0; // can be set even when cheats are disabled, but is not archived;
constexpr auto CVAR_ARCHIVE = 1; // set to cause it to be saved to vars.rc;
// used for system variables, not for player
// specific configurations
constexpr auto CVAR_USERINFO = 2; // sent to server on connect or change;
constexpr auto CVAR_SERVERINFO = 4; // sent in response to front end requests;
constexpr auto CVAR_SYSTEMINFO = 8; // these cvars will be duplicated on all clients;
constexpr auto CVAR_INIT = 16; // don't allow change from console at all,;
// but can be set from the command line
constexpr auto CVAR_LATCH = 32; // will only change when C code next does;
// a Cvar_Get(), so it can't be changed
// without proper initialization.  modified
// will be set, even though the value hasn't
// changed yet
constexpr auto CVAR_ROM = 64; // display only, cannot be set by user at all;
constexpr auto CVAR_USER_CREATED = 128; // created by a set command;
constexpr auto CVAR_SAVEGAME = 256; // store this in the savegame;
constexpr auto CVAR_CHEAT = 512; // can not be changed if cheats are disabled;
constexpr auto CVAR_NORESTART = 1024; // do not clear when a cvar_restart is issued;

constexpr auto CVAR_SERVER_CREATED = 2048; // cvar was created by a server the client connected to.;
constexpr auto CVAR_VM_CREATED = 4096; // cvar was created exclusively in one of the VMs.;
constexpr auto CVAR_PROTECTED = 8192; // prevent modifying this var from VMs or the server;
constexpr auto CVAR_NODEFAULT = 16384; // do not write to config if matching with default value;
#else
void Info_SetValueForKey_Big(char* s, const char* key, const char* value);
qboolean Info_Validate(const char* s);
qboolean Info_NextPair(const char** head, char* key, char* value);

// this is only here so the functions in q_shared.c and bg_*.c can link
#if defined( _GAME ) || defined( _CGAME ) || defined( UI_BUILD )
void (*Com_Error)(int level, const char* error, ...);
void (*Com_Printf)(const char* msg, ...);
#else
void NORETURN QDECL Com_Error(int level, const char* error, ...);
void QDECL Com_Printf(const char* msg, ...);
#endif

/*
==========================================================

CVARS (console variables)

Many variables can be used for cheating purposes, so when cheats is zero,
	force all unspecified variables to their cefault values.

==========================================================
*/

#define	CVAR_NONE			(0x00000000u)
#define	CVAR_ARCHIVE		(0x00000001u)	// set to cause it to be saved to configuration file. used for system variables,
//	not for player specific configurations
#define	CVAR_USERINFO		(0x00000002u)	// sent to server on connect or change
#define	CVAR_SERVERINFO		(0x00000004u)	// sent in response to front end requests
#define	CVAR_SYSTEMINFO		(0x00000008u)	// these cvars will be duplicated on all clients
#define	CVAR_INIT			(0x00000010u)	// don't allow change from console at all, but can be set from the command line
#define	CVAR_LATCH			(0x00000020u)	// will only change when C code next does a Cvar_Get(), so it can't be changed
											//	without proper initialization. modified will be set, even though the value
											//	hasn't changed yet
#define	CVAR_ROM			(0x00000040u)	// display only, cannot be set by user at all (can be set by code)
#define	CVAR_USER_CREATED	(0x00000080u)	// created by a set command
#define	CVAR_TEMP			(0x00000100u)	// can be set even when cheats are disabled, but is not archived
#define CVAR_CHEAT			(0x00000200u)	// can not be changed if cheats are disabled
#define CVAR_NORESTART		(0x00000400u)	// do not clear when a cvar_restart is issued
#define CVAR_INTERNAL		(0x00000800u)	// cvar won't be displayed, ever (for passwords and such)
#define	CVAR_PARENTAL		(0x00001000u)	// lets cvar system know that parental stuff needs to be updated
#define CVAR_SERVER_CREATED	(0x00002000u)	// cvar was created by a server the client connected to.
#define CVAR_VM_CREATED		(0x00004000u)	// cvar was created exclusively in one of the VMs.
#define CVAR_PROTECTED		(0x00008000u)	// prevent modifying this var from VMs or the server
#define CVAR_NODEFAULT		(0x00010000u)	// do not write to config if matching with default value
#endif

#define CVAR_ARCHIVE_ND		(CVAR_ARCHIVE | CVAR_NODEFAULT)
// These flags are only returned by the Cvar_Flags() function
#ifdef SP_GAME
constexpr auto CVAR_MODIFIED = 0x40000000; // Cvar was modified;
constexpr auto CVAR_NONEXISTENT = 0x80000000; // Cvar doesn't exist.;

// nothing outside the Cvar_*() functions should modify these fields!
using cvar_t = struct cvar_s
{
	char* name;
#else
#define CVAR_MODIFIED		(0x40000000u)	// Cvar was modified
#define CVAR_NONEXISTENT	(0x80000000u)	// Cvar doesn't exist.

// nothing outside the Cvar_*() functions should modify these fields!
typedef struct cvar_s {
	char* name;
	char* description;
#endif
	char* string;
	char* resetString; // cvar_restart will reset to this value
	char* latchedString; // for CVAR_LATCH vars
#ifdef SP_GAME
	int flags;
#else
	uint32_t		flags;
#endif
	qboolean modified; // set each time the cvar is changed
	int modificationCount; // incremented each time the cvar is changed
	float value; // atof( string )
	int integer; // atoi( string )
	qboolean validate;
	qboolean integral;
#ifdef SP_GAME
	float min;
	float max;
	cvar_s* next;
	cvar_s* prev;
	cvar_s* hashNext;
	cvar_s* hashPrev;
	int hashIndex;
};

constexpr auto MAX_CVAR_VALUE_STRING = 256;

using cvarHandle_t = int;

// the modules that run in the virtual machine can't access the cvar_t directly,
// so they must ask for structured updates
using vmCvar_t = struct
{
#else
	float			min, max;

	struct cvar_s* next, * prev;
	struct cvar_s* hashNext, * hashPrev;
	int				hashIndex;
} cvar_t;

#define	MAX_CVAR_VALUE_STRING	256

typedef int	cvarHandle_t;

// the modules that run in the virtual machine can't access the cvar_t directly,
// so they must ask for structured updates
typedef struct vmCvar_s {
#endif
	cvarHandle_t handle;
	int modificationCount;
	float value;
	int integer;
	char string[MAX_CVAR_VALUE_STRING];
#ifdef SP_GAME
};
#else
} vmCvar_t;
#endif

/*
==============================================================

COLLISION DETECTION

==============================================================
*/

#include "game/surfaceflags.h"			// shared with the q3map utility

/*
Ghoul2 Insert Start
*/

#ifdef SP_GAME
#include "game/ghoul2_shared.h"	//for CGhoul2Info_v

/*
Ghoul2 Insert End
*/

constexpr auto MAX_G2_COLLISIONS = 32;
// a trace is returned when a box is swept through the world
using trace_t = struct
{
	qboolean allsolid = qfalse;
	qboolean startsolid = qfalse;
	float fraction = 1.0f;
	vec3_t endpos = { 0,0,0 };
	cplane_t plane = {};
	int surfaceFlags = 0;
	int contents = 0;
	int entityNum = 0;
	CCollisionRecord G2CollisionMap[MAX_G2_COLLISIONS];
	// map that describes all of the parts of ghoul2 models that got hit
	/*
	Ghoul2 Insert End
	*/

	void sg_export(ojk::SavedGameHelper& saved_game) const
	{
		// Use 32-bit values for cross-module consistency
		saved_game.write<int32_t>(static_cast<int32_t>(allsolid));
		saved_game.write<int32_t>(static_cast<int32_t>(startsolid));
		saved_game.write<float>(fraction);
		saved_game.write<>(endpos);
		saved_game.write<>(plane);
		saved_game.write<int32_t>(surfaceFlags);
		saved_game.write<int32_t>(contents);
		saved_game.write<int32_t>(entityNum);
		saved_game.write<>(G2CollisionMap);
	}
	void sg_import(ojk::SavedGameHelper& saved_game)
	{
		int32_t tmp = 0;
		saved_game.read<int32_t>(tmp); allsolid = static_cast<qboolean>(tmp);
		saved_game.read<int32_t>(tmp); startsolid = static_cast<qboolean>(tmp);
		saved_game.read<float>(fraction);
		saved_game.read<>(endpos);
		saved_game.read<>(plane);
		saved_game.read<int32_t>(surfaceFlags);
		saved_game.read<int32_t>(contents);
		saved_game.read<int32_t>(entityNum);
		saved_game.read<>(G2CollisionMap);
	}
};
// a float saved by its bits (entityState_t's userVec1 / userVec2, a crate's box), or an older save's whole number: that has
// no exponent bits (0 .. 8388607) or all of them (a negative one) - a float never written so
inline float sg_float_or_whole(const int32_t bits)
{
	const int32_t exponent = bits >> 23 & 0xff;
	if (bits != 0 && (exponent == 0 || exponent == 0xff))
	{
		return static_cast<float>(bits);
	}
	float f;
	memcpy(&f, &bits, sizeof f);
	return f;
}

// trace->entityNum can also be 0 to (MAX_GENTITIES-1)
// or ENTITYNUM_NONE, ENTITYNUM_WORLD

// markfragments are returned by CM_MarkFragments()
using markFragment_t = struct
{
	int firstPoint;
	int numPoints;
};

using orientation_t = struct
{
	vec3_t origin;
	vec3_t axis[3];
};

//=====================================================================

// in order from highest priority to lowest
// if none of the catchers are active, bound key strings will be executed
constexpr auto KEYCATCH_CONSOLE = 1;
constexpr auto KEYCATCH_UI = 2;

// sound channels
// channel 0 never willingly overrides
// other channels will allways override a playing sound on that channel
#include "game/channels.h"
#else
typedef struct CollisionRecord_s
{
	float		mDistance;
	int			mEntityNum;
	int			mModelindex;
	int			mPolyIndex;
	int			mSurfaceIndex;
	vec3_t		mCollisionPosition;
	vec3_t		mCollisionNormal;
	int			mFlags;
	int			mMaterial;
	int			mLocation;
	float		mBarycentricI; // two barycentic coodinates for the hit point
	float		mBarycentricJ; // K = 1-I-J
} CollisionRecord_t;

#define MAX_G2_COLLISIONS 32

typedef CollisionRecord_t G2Trace_t[MAX_G2_COLLISIONS];	// map that describes all of the parts of ghoul2 models that got hit

/*
Ghoul2 Insert End
*/
// a trace is returned when a box is swept through the world
typedef struct trace_s {
	byte		allsolid;	// if true, plane is not valid
	byte		startsolid;	// if true, the initial point was in a solid area
	short		entityNum;	// entity the contacted sirface is a part of

	float		fraction;	// time completed, 1.0 = didn't hit anything
	vec3_t		endpos;		// final position
	cplane_t	plane;		// surface normal at impact, transformed to world space
	int			surfaceFlags;	// surface hit
	int			contents;	// contents on other side of surface hit

	//rww - removed this for now, it's just wasting space in the trace structure.
	CollisionRecord_t G2CollisionMap[MAX_G2_COLLISIONS];	// map that describes all of the parts of ghoul2 models that got hit
} trace_t;

// trace->entityNum can also be 0 to (MAX_GENTITIES-1)
// or ENTITYNUM_NONE, ENTITYNUM_WORLD

// markfragments are returned by CM_MarkFragments()
typedef struct markFragment_s {
	int		firstPoint;
	int		numPoints;
} markFragment_t;

typedef struct orientation_s {
	vec3_t		origin;
	matrix3_t	axis;
} orientation_t;

//=====================================================================

// in order from highest priority to lowest
// if none of the catchers are active, bound key strings will be executed
#define KEYCATCH_CONSOLE		0x0001
#define	KEYCATCH_UI					0x0002
#define	KEYCATCH_MESSAGE		0x0004
#define	KEYCATCH_CGAME			0x0008

// sound channels
// channel 0 never willingly overrides
// other channels will allways override a playing sound on that channel
typedef enum {
	CHAN_AUTO,	//## %s !!"W:\game\base\!!sound\*.wav;*.mp3" # Auto-picks an empty channel to play sound on
	CHAN_LOCAL,	//## %s !!"W:\game\base\!!sound\*.wav;*.mp3" # menu sounds, etc
	CHAN_WEAPON,//## %s !!"W:\game\base\!!sound\*.wav;*.mp3"
	CHAN_VOICE, //## %s !!"W:\game\base\!!sound\voice\*.wav;*.mp3" # Voice sounds cause mouth animation
	CHAN_VOICE_ATTEN, //## %s !!"W:\game\base\!!sound\voice\*.wav;*.mp3" # Causes mouth animation but still use normal sound falloff
	CHAN_ITEM,  //## %s !!"W:\game\base\!!sound\*.wav;*.mp3"
	CHAN_BODY,	//## %s !!"W:\game\base\!!sound\*.wav;*.mp3"
	CHAN_AMBIENT,//## %s !!"W:\game\base\!!sound\*.wav;*.mp3" # added for ambient sounds
	CHAN_LOCAL_SOUND,	//## %s !!"W:\game\base\!!sound\*.wav;*.mp3" #chat messages, etc
	CHAN_ANNOUNCER,		//## %s !!"W:\game\base\!!sound\*.wav;*.mp3" #announcer voices, etc
	CHAN_LESS_ATTEN,	//## %s !!"W:\game\base\!!sound\*.wav;*.mp3" #attenuates similar to chan_voice, but uses empty channel auto-pick behaviour
	CHAN_MENU1,		//## %s !!"W:\game\base\!!sound\*.wav;*.mp3" #menu stuff, etc
	CHAN_VOICE_GLOBAL,  //## %s !!"W:\game\base\!!sound\voice\*.wav;*.mp3" # Causes mouth animation and is broadcast, like announcer
	CHAN_MUSIC,	//## %s !!"W:\game\base\!!sound\*.wav;*.mp3" #music played as a looping sound - added by BTO (VV)
} soundChannel_t;
#endif

/*
========================================================================

  ELEMENTS COMMUNICATED ACROSS THE NET

========================================================================
*/

#define	ANGLE2SHORT(x)	((int)((x)*65536/360) & 65535)
#define	SHORT2ANGLE(x)	((x)*(360.0/65536))

#ifdef SP_GAME
//
// per-level limits
//
constexpr auto MAX_CLIENTS = 1; // 128		// absolute limit;
constexpr auto MAX_TERRAINS = 1; //32;

constexpr auto GENTITYNUM_BITS = 12;// don't need to send any more
#else
#define	SNAPFLAG_RATE_DELAYED	1
#define	SNAPFLAG_NOT_ACTIVE		2	// snapshot used during connection and for zombies
#define SNAPFLAG_SERVERCOUNT	4	// toggled every map_restart so transitions can be detected

//
// per-level limits
//
#define	MAX_CLIENTS			64		// absolute limit
#define MAX_RADAR_ENTITIES	MAX_GENTITIES
#define MAX_TERRAINS		1//32 //rwwRMG: inserted
#define MAX_LOCATIONS		64

#define	GENTITYNUM_BITS		12	// don't need to send any more
#endif
#define	MAX_GENTITIES		(1<<GENTITYNUM_BITS)

// entity_nums are communicated with GENTITY_BITS, so any reserved
// values thatare going to be communcated over the net need to
// also be in this range
#define	ENTITYNUM_NONE		(MAX_GENTITIES-1)
#define	ENTITYNUM_WORLD		(MAX_GENTITIES-2)
#define	ENTITYNUM_MAX_NORMAL	(MAX_GENTITIES-2)

#ifdef SP_GAME
constexpr auto MAX_MODELS = 512;

constexpr auto MAX_SOUNDS = 512;

constexpr auto MAX_SUB_BSP = 32;

constexpr auto MAX_SUBMODELS = 512; // nine bits;

constexpr auto MAX_FX = 256;

constexpr auto MAX_ICONS = 128;

constexpr auto MAX_WORLD_FX = 128;

/*
Ghoul2 Insert Start
*/
constexpr auto MAX_CHARSKINS = 256; // character skins;
#else
// these are also in be_aas_def.h - argh (rjr)
#define	MAX_MODELS			512		// these are sent over the net as -12 bits
#define	MAX_SOUNDS			512		// so they cannot be blindly increased
#define MAX_ICONS			64		// max registered icons you can have per map
#define MAX_FX				64		// max effects strings, I'm hoping that 64 will be plenty

#define MAX_SUB_BSP			32 //rwwRMG - added

/*
Ghoul2 Insert Start
*/
#define	MAX_G2BONES		64		//rww - changed from MAX_CHARSKINS to MAX_G2BONES. value still equal.
/*
Ghoul2 Insert End
*/

#define MAX_AMBIENT_SETS		256 //rww - ambient soundsets must be sent over in config strings.
#endif
/*
Ghoul2 Insert End
*/

#define	MAX_CONFIGSTRINGS	2048 //this is getting pretty high. Try not to raise it anymore than it already is.

// these are the only configstrings that the system reserves, all the
// other ones are strictly for servergame to clientgame communication
#ifdef SP_GAME
constexpr auto CS_SERVERINFO = 0; // an info string with all the serverinfo cvars;
constexpr auto CS_SYSTEMINFO = 1; // an info string for server system to client system configuration (timescale, etc);

constexpr auto RESERVED_CONFIGSTRINGS = 2; // game can't modify below this, only the system can;
//
// config strings are a general means of communicating variable length strings
// from the server to all connected clients.
//

// CS_SERVERINFO and CS_SYSTEMINFO are defined in q_shared.h
constexpr auto CS_MUSIC = 2;
constexpr auto CS_MESSAGE = 3; // from the map worldspawn's message field;
constexpr auto CS_ITEMS = 4; // string of 0's and 1's that tell which items are present;
constexpr auto CS_AMBIENT_SET = 5; // ambient set information for the player;

constexpr auto CS_MODELS = 10;

#define	CS_SKYBOXORG		(CS_MODELS+MAX_MODELS)

#define	CS_SOUNDS			(CS_SKYBOXORG+1)

#define	CS_PLAYERS			(CS_SOUNDS+MAX_SOUNDS)

#define	CS_LIGHT_STYLES		(CS_PLAYERS+MAX_CLIENTS)

#define CS_TERRAINS			(CS_LIGHT_STYLES + (MAX_LIGHT_STYLES*3))

#define CS_BSP_MODELS		(CS_TERRAINS + MAX_TERRAINS)

#define CS_EFFECTS			(CS_BSP_MODELS + MAX_SUB_BSP)

/*
Ghoul2 Insert Start
*/
#define CS_CHARSKINS 		(CS_EFFECTS + MAX_FX)
/*
Ghoul2 Insert End
*/
#define CS_DYNAMIC_MUSIC_STATE	(CS_CHARSKINS + MAX_CHARSKINS)
#define CS_WORLD_FX				(CS_DYNAMIC_MUSIC_STATE + 1)
#define CS_ICONS				(CS_WORLD_FX + MAX_WORLD_FX)
#define CS_MAX					(CS_WORLD_FX + MAX_WORLD_FX)
#define CS_CAMERA				(CS_BSP_MODELS + MAX_SUB_BSP)

#if (CS_MAX) > MAX_CONFIGSTRINGS
#error overflow: (CS_MAX) > MAX_CONFIGSTRINGS
#endif

constexpr auto MAX_GAMESTATE_CHARS = 32000;
using gameState_t = struct
{
#else
#define	CS_SERVERINFO		0		// an info string with all the serverinfo cvars
#define	CS_SYSTEMINFO		1		// an info string for server system to client system configuration (timescale, etc)

#define	RESERVED_CONFIGSTRINGS	2	// game can't modify below this, only the system can

#define	MAX_GAMESTATE_CHARS	32000
typedef struct gameState_s {
#endif
	int stringOffsets[MAX_CONFIGSTRINGS];
	char stringData[MAX_GAMESTATE_CHARS];
	int dataCount;
#ifdef SP_GAME
};

using forcePowers_t = enum
{
	FP_FIRST = 0,
	//marker
	FP_HEAL = 0,
	//instant
	FP_LEVITATION,
	//hold/duration
	FP_SPEED,
	//duration
	FP_PUSH,
	//hold/duration
	FP_PULL,
	//hold/duration
	FP_TELEPATHY,
	//instant
	FP_GRIP,
	//hold/duration
	FP_LIGHTNING,
	//hold/duration
	FP_SABERTHROW,
	FP_SABER_DEFENSE,
	FP_SABER_OFFENSE,

#ifndef JK2_MODE
	//new Jedi Academy powers
	FP_RAGE,
	//duration - speed, invincibility and extra damage for short period, drains your health and leaves you weak and slow afterwards.
	FP_PROTECT,
	//duration - protect against physical/energy (level 1 stops blaster/energy bolts, level 2 stops projectiles, level 3 protects against explosions)
	FP_ABSORB,
	//duration - protect against dark force powers (grip, lightning, drain - maybe push/pull, too?)
	FP_DRAIN,
	//hold/duration - drain force power for health
	FP_SEE,
	//duration - detect/see hidden enemies

	FP_STASIS,
	//duration + instant?
	FP_DESTRUCTION,
	//instant

	FP_GRASP,
	//hold/duration
	FP_REPULSE,
	//hold/duration
	FP_LIGHTNING_STRIKE,
	FP_FEAR,
	FP_DEADLYSIGHT,
	//duration
	FP_BLAST,
	//Instant
	FP_INSANITY,
	//instant
	FP_BLINDING,
	//instant
	FP_DARK_STASIS,
	//duration
	FP_PROJECTION,
	//duration - light side: a copy of the player appears and fights for him (from MD 9, 2026-11-09)
#endif // !JK2_MODE

	NUM_FORCE_POWERS
};

using skills_t = enum
{
	SK_JETPACK,
	//jetpack skill
	SK_PISTOL,
	//blaster pistol
	SK_BLASTER,
	//blaster rifle skill
	SK_THERMAL,
	//thermal detenator skill
	SK_ROCKET,
	//rocket launcher skill
	SK_BACTA,
	//bacta tank skill
	SK_FLAMETHROWER,
	//flamethrower skill
	SK_BOWCASTER,
	//bowcaster skill
	SK_FORCEFIELD,
	//forcefield skill
	SK_CLOAK,
	//cloaking device skill
	SK_SEEKER,
	//seeker droid skill
	SK_SENTRY,
	//sentry gun skill
	SK_DETPACK,
	//detpack skill
	SK_REPEATER,
	//Repeater/clone Rifle skill
	SK_DISRUPTOR,
	//Disruptor/sniper rifle skill
	SK_BLUESTYLE,
	//Yellow lightsaber style
	SK_REDSTYLE,
	//Red lightsaber style
	SK_PURPLESTYLE,
	//Purple lightsaber style
	SK_GREENSTYLE,
	//Green lightsaber style
	SK_DUALSTYLE,
	//Dual lightsaber style
	SK_STAFFSTYLE,
	//Staff lightsaber style
	SK_REPEATERUPGRADE,
	//[Repeater]
	SK_FLECHETTE,
	//[Flechette]
	SK_BLASTERRATEOFFIREUPGRADE,
	//[BlasterRateOfFire]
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
};

using saberType_t = enum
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
};

//=========================================================

// bit field limits
constexpr auto MAX_STATS = 16;

// NOTE!!! be careful about altering this because although it's used to define an array size, the entry indexes come from
//	the typedef'd enum "persEnum_t" in bg_public.h, and there's no compile-tie between the 2 -slc
//
constexpr auto MAX_PERSISTANT = 16;

constexpr auto MAX_POWERUPS = 16;
constexpr auto MAX_WEAPONS = 32;
#else
} gameState_t;

//=========================================================

// all the different tracking "channels"
typedef enum {
	TRACK_CHANNEL_NONE = 50,
	TRACK_CHANNEL_1,
	TRACK_CHANNEL_2, // force speed
	TRACK_CHANNEL_3, // force rage
	TRACK_CHANNEL_4,
	TRACK_CHANNEL_5, // force sight
	NUM_TRACK_CHANNELS
} trackchan_t;

#define TRACK_CHANNEL_MAX (NUM_TRACK_CHANNELS-50)

typedef struct forcedata_s {
	int			forcePowerDebounce[NUM_FORCE_POWERS];	//for effects that must have an interval
	int			forcePowersKnown;
	int			forcePowersActive;
	int			forcePowerSelected;
	int			forceButtonNeedRelease;
	int			forcePowerDuration[NUM_FORCE_POWERS];
	int			forcePower;
	int			forcePowerMax;
	int			forcePowerRegenDebounceTime;
	int			forcePowerLevel[NUM_FORCE_POWERS];		//so we know the max forceJump power you have
	int			forcePowerBaseLevel[NUM_FORCE_POWERS];
	int			forceUsingAdded;
	float		forceJumpZStart;					//So when you land, you don't get hurt as much
	float		forceJumpCharge;					//you're current forceJump charge-up level, increases the longer you hold the force jump button down
	int			forceJumpSound;
	int			forceJumpAddTime;
	int			forceGripentity_num;					//what entity I'm gripping
	int			forceGripDamageDebounceTime;		//debounce for grip damage
	float		forceGripBeingGripped;				//if > level.time then client is in someone's grip
	int			forceGripCripple;					//if != 0 then make it so this client can't move quickly (he's being gripped)
	int			forceGripUseTime;					//can't use if > level.time
	float		forceGripSoundTime;
	float		forceGripStarted;					//level.time when the grip was activated
	int			forceHealTime;
	int			forceHealAmount;

	//This hurts me somewhat to do, but there's no other real way to allow completely "dynamic" mindtricking.
	int			forceMindtrickTargetIndex; //0-15
	int			forceMindtrickTargetIndex2; //16-32
	int			forceMindtrickTargetIndex3; //33-48
	int			forceMindtrickTargetIndex4; //49-64

	int			forceRageRecoveryTime;
	int			forceSpeedRecoveryTime;
	int			forceDrainEntNum;
	float		forceDrainTime;

	int			BlockPointsRegenDebounceTime;
	int			BlockPointRegenRate;				//default is 100ms
	int			BlockPointRegenAmount;				//default is 1

	int			forceDoInit;

	int			forceSide;
	int			forceRank;

	int			forceDeactivateAll;

	int			killSoundEntIndex[TRACK_CHANNEL_MAX]; //this goes here so it doesn't get wiped over respawn

	qboolean	sentryDeployed;

	int			saber_anim_levelBase;//sigh...
	int			saberAnimLevel;
	int			saberDrawAnimLevel;

	int			suicides;

	int			privateDuelTime;

	int			blockPoints;
	int			blockPointsMax;
} forcedata_t;

typedef enum {
	SENTRY_NOROOM = 1,
	SENTRY_ALREADYPLACED,
	SHIELD_NOROOM,
	SEEKER_ALREADYDEPLOYED
} itemUseFail_t;

// bit field limits
#define	MAX_STATS				16
#define	MAX_PERSISTANT			16
#define	MAX_POWERUPS			32
#define	MAX_WEAPONS				32
#define MAX_AMMO_TRANSMIT		16 // This is needed because the ammo array is 19 but only 16 sized array is networked
#endif
#define MAX_AMMO				MAX_WEAPONS
#ifdef SP_GAME
constexpr auto MAX_INVENTORY = 15; // See INV_MAX;
constexpr auto MAX_SECURITY_KEYS = 5;
constexpr auto MAX_SECURITY_KEY_MESSSAGE = 24;

constexpr auto MAX_PS_EVENTS = 2; // this must be a power of 2 unless you change some &'s to %'s -ste;

#define MAX_WORLD_COORD		( 64*1024 )
#define MIN_WORLD_COORD		( -64*1024 )
#define WORLD_SIZE			( MAX_WORLD_COORD - MIN_WORLD_COORD )

using waterHeightLevel_t = enum
{
	WHL_NONE,
	WHL_ANKLES,
	WHL_KNEES,
	WHL_WAIST,
	WHL_TORSO,
	WHL_SHOULDERS,
	WHL_HEAD,
	WHL_UNDER
};

// !!!!!!! loadsave affecting struct !!!!!!!
using saberTrail_t = struct
{
	// Actual trail stuff
	int inAction; // controls whether should we even consider starting one
	int duration; // how long each trail seg stays in existence
	int lastTime; // time a saber segement was last stored
	vec3_t base, dualbase;
	vec3_t tip, dualtip;

	// Marks stuff
	qboolean haveOldPos[2];
	vec3_t oldPos[2];
	vec3_t oldNormal[2]; // store this in case we don't have a connect-the-dots situation
	//	..then we'll need the normal to project a mark blob onto the impact point

	void sg_export(
		ojk::SavedGameHelper& saved_game) const
	{
		saved_game.write<int32_t>(inAction);
		saved_game.write<int32_t>(duration);
		saved_game.write<int32_t>(lastTime);
		saved_game.write<float>(base);
		saved_game.write<float>(tip);
		saved_game.write<int32_t>(haveOldPos);
		saved_game.write<float>(oldPos);
		saved_game.write<float>(oldNormal);
	}

	void sg_import(
		ojk::SavedGameHelper& saved_game)
	{
		saved_game.read<int32_t>(inAction);
		saved_game.read<int32_t>(duration);
		saved_game.read<int32_t>(lastTime);
		saved_game.read<float>(base);
		saved_game.read<float>(tip);
		saved_game.read<int32_t>(haveOldPos);
		saved_game.read<float>(oldPos);
		saved_game.read<float>(oldNormal);
	}
};

constexpr auto MAX_SABER_TRAIL_SEGS = 8;

// !!!!!!!!!!!!! loadsave affecting struct !!!!!!!!!!!!!!!
using bladeInfo_t = struct
{
	qboolean active;
	saber_colors_t color;
	float radius;
	float length;
	float lengthMax;
	float lengthOld;
	vec3_t muzzlePoint;
	vec3_t muzzlePointOld;
	vec3_t muzzleDir;
	vec3_t muzzleDirOld;
	saberTrail_t trail;

	void ActivateTrail(const float duration)
	{
		trail.inAction = qtrue;
		trail.duration = duration;
	};

	void DeactivateTrail(const float duration)
	{
		trail.inAction = qfalse;
		trail.duration = duration;
	};

	void sg_export(
		ojk::SavedGameHelper& saved_game) const
	{
		saved_game.write<int32_t>(active);
		saved_game.write<int32_t>(color);
		saved_game.write<float>(radius);
		saved_game.write<float>(length);
		saved_game.write<float>(lengthMax);
		saved_game.write<float>(lengthOld);
		saved_game.write<float>(muzzlePoint);
		saved_game.write<float>(muzzlePointOld);
		saved_game.write<float>(muzzleDir);
		saved_game.write<float>(muzzleDirOld);
		saved_game.write<>(trail);
	}

	void sg_import(
		ojk::SavedGameHelper& saved_game)
	{
		saved_game.read<int32_t>(active);
		saved_game.read<int32_t>(color);
		saved_game.read<float>(radius);
		saved_game.read<float>(length);
		saved_game.read<float>(lengthMax);
		saved_game.read<float>(lengthOld);
		saved_game.read<float>(muzzlePoint);
		saved_game.read<float>(muzzlePointOld);
		saved_game.read<float>(muzzleDir);
		saved_game.read<float>(muzzleDirOld);
		saved_game.read<>(trail);
	}
};

constexpr auto MAX_BLADES = 8;

using saber_styles_t = enum
{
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
};

//SABER FLAGS
//Old bools converted to a flag now
constexpr auto SFL_NOT_LOCKABLE = 1 << 0; //can't get into a saberlock;
constexpr auto SFL_NOT_THROWABLE = 1 << 1;
//can't be thrown - FIXME: maybe make this a max level of force saber throw that can be used with this saber?;
constexpr auto SFL_NOT_DISARMABLE = 1 << 2; //can't be dropped;
constexpr auto SFL_NOT_ACTIVE_BLOCKING = 1 << 3; //don't to try to block incoming shots with this saber;
constexpr auto SFL_TWO_HANDED = 1 << 4; //uses both hands;
constexpr auto SFL_SINGLE_BLADE_THROWABLE = 1 << 5; //can throw this saber if only the first blade is on;
constexpr auto SFL_RETURN_DAMAGE = 1 << 6; //when returning from a saber throw, it keeps spinning and doing damage;
//NEW FLAGS
constexpr auto SFL_ON_IN_WATER = 1 << 7; //if set, weapon stays active even in water;
constexpr auto SFL_BOUNCE_ON_WALLS = 1 << 8;
//if set, the saber will bounce back when it hits solid architecture (good for real-sword type mods);
constexpr auto SFL_BOLT_TO_WRIST = 1 << 9;
//if set, saber model is bolted to wrist, not in hand... useful for things like claws & shields, etc.;
//#define SFL_STICK_ON_IMPACT		(1<<?)//if set, the saber will stick in the wall when thrown and hits solid architecture (good for sabers that are meant to be thrown).
//#define SFL_NO_ATTACK				(1<<?)//if set, you cannot attack with the saber (for sabers/weapons that are meant to be thrown only, not used as melee weapons).
//Move Restrictions
constexpr auto SFL_NO_PULL_ATTACK = 1 << 10; //if set, cannot do pull+attack move (move not available in MP anyway);
constexpr auto SFL_NO_BACK_ATTACK = 1 << 11; //if set, cannot do back-stab moves;
constexpr auto SFL_NO_STABDOWN = 1 << 12; //if set, cannot do stabdown move (when enemy is on ground);
constexpr auto SFL_NO_WALL_RUNS = 1 << 13; //if set, cannot side-run or forward-run on walls;
constexpr auto SFL_NO_WALL_FLIPS = 1 << 14; //if set, cannot do backflip off wall or side-flips off walls;
constexpr auto SFL_NO_WALL_GRAB = 1 << 15; //if set, cannot grab wall & jump off;
constexpr auto SFL_NO_ROLLS = 1 << 16; //if set, cannot roll;
constexpr auto SFL_NO_FLIPS = 1 << 17; //if set, cannot do flips;
constexpr auto SFL_NO_CARTWHEELS = 1 << 18; //if set, cannot do cartwheels;
constexpr auto SFL_NO_KICKS = 1 << 19;
//if set, cannot do kicks (can't do kicks anyway if using a throwable saber/sword);
constexpr auto SFL_NO_MIRROR_ATTACKS = 1 << 20;
//if set, cannot do the simultaneous attack left/right moves (only available in Dual Lightsaber Combat Style);
constexpr auto SFL_NO_ROLL_STAB = 1 << 21; //if set, cannot do roll-stab move at end of roll;
//SABER FLAGS2
//Primary Blade Style
constexpr auto SFL2_NO_WALL_MARKS = 1 << 0;
//if set, stops the saber from drawing marks on the world (good for real-sword type mods);
constexpr auto SFL2_NO_DLIGHT = 1 << 1;
//if set, stops the saber from drawing a dynamic light (good for real-sword type mods);
constexpr auto SFL2_NO_BLADE = 1 << 2; //if set, stops the saber from drawing a blade (good for real-sword type mods);
constexpr auto SFL2_NO_CLASH_FLARE = 1 << 3;
//if set, the saber will not do the big, white clash flare with other sabers;
constexpr auto SFL2_NO_DISMEMBERMENT = 1 << 4;
//if set, the saber never does dismemberment (good for pointed/blunt melee weapons);
constexpr auto SFL2_NO_IDLE_EFFECT = 1 << 5;
//if set, the saber will not do damage or any effects when it is idle (not in an attack anim).  (good for real-sword type mods);
constexpr auto SFL2_ALWAYS_BLOCK = 1 << 6;
//if set, the blades will always be blocking (good for things like shields that should always block);
constexpr auto SFL2_NO_MANUAL_DEACTIVATE = 1 << 7; //if set, the blades cannot manually be toggled on and off;
constexpr auto SFL2_TRANSITION_DAMAGE = 1 << 8;
//if set, the blade does damage in start, transition and return anims (like strong style does);
//Secondary Blade Style
constexpr auto SFL2_NO_WALL_MARKS2 = 1 << 9;
//if set, stops the saber from drawing marks on the world (good for real-sword type mods);
constexpr auto SFL2_NO_DLIGHT2 = 1 << 10;
//if set, stops the saber from drawing a dynamic light (good for real-sword type mods);
constexpr auto SFL2_NO_BLADE2 = 1 << 11; //if set, stops the saber from drawing a blade (good for real-sword type mods);
constexpr auto SFL2_NO_CLASH_FLARE2 = 1 << 12;
//if set, the saber will not do the big, white clash flare with other sabers;
constexpr auto SFL2_NO_DISMEMBERMENT2 = 1 << 13;
//if set, the saber never does dismemberment (good for pointed/blunt melee weapons);
constexpr auto SFL2_NO_IDLE_EFFECT2 = 1 << 14;
//if set, the saber will not do damage or any effects when it is idle (not in an attack anim).  (good for real-sword type mods);
constexpr auto SFL2_ALWAYS_BLOCK2 = 1 << 15;
//if set, the blades will always be blocking (good for things like shields that should always block);
constexpr auto SFL2_NO_MANUAL_DEACTIVATE2 = 1 << 16; //if set, the blades cannot manually be toggled on and off;
constexpr auto SFL2_TRANSITION_DAMAGE2 = 1 << 17;
//if set, the blade does damage in start, transition and return anims (like strong style does);

// !!!!!!!!!!!! loadsave affecting struct !!!!!!!!!!!!!!!!!!!!!!!!!!
using saberInfo_t = struct
{
	char* name; //entry in sabers.cfg, if any
	char* fullName; //the "Proper Name" of the saber, shown in the UI
	saberType_t type; //none, single or staff
	char* model; //hilt model
	char* skin; //hilt custom skin
	int soundOn; //game soundindex for turning on sound
	int soundLoop; //game soundindex for hum/loop sound
	int soundOff; //game soundindex for turning off sound
	int numBlades;
	bladeInfo_t blade[MAX_BLADES]; //blade info - like length, trail, origin, dir, etc.
	int stylesLearned; //styles you get when you get this saber, if any
	int stylesForbidden; //styles you cannot use with this saber, if any
	int maxChain; //how many moves can be chained in a row with this weapon (-1 is infinite, 0 is use default behavior)
	int forceRestrictions;
	//force powers that cannot be used while this saber is on (bitfield) - FIXME: maybe make this a limit on the max level, per force power, that can be used with this type?
	int lockBonus; //in saberlocks, this type of saber pushes harder or weaker
	int parryBonus; //added to strength of parry with this saber
	int breakParryBonus; //added to strength when hit a parry
	int breakParryBonus2; //for bladeStyle2 (see bladeStyle2Start below)
	int disarmBonus; //added to disarm chance when win saberlock or have a good parry (knockaway)
	int disarmBonus2; //for bladeStyle2 (see bladeStyle2Start below)
	saber_styles_t singleBladeStyle;
	//makes it so that you use a different style if you only have the first blade active
	char* brokenSaber1;
	//if saber is actually hit by another saber, it can be cut in half/broken and will be replaced with this saber in your right hand
	char* brokenSaber2;
	//if saber is actually hit by another saber, it can be cut in half/broken and will be replaced with this saber in your left hand
	//===NEW========================================================================================
	//these values are global to the saber, like all of the ones above
	int saberFlags; //from SFL_ list above
	int saberFlags2; //from SFL2_ list above

	//done in cgame (client-side code)
	qhandle_t spinSound; //none - if set, plays this sound as it spins when thrown
	qhandle_t swingSound[3];
	//none - if set, plays one of these 3 sounds when swung during an attack - NOTE: must provide all 3!!!
	qhandle_t fallSound[3];
	//none - if set, plays one of these 3 sounds when weapon drops to the ground - NOTE: must provide all 3!!!

	//done in game (server-side code)
	float moveSpeedScale; //1.0 - you move faster/slower when using this saber
	float animSpeedScale; //1.0 - plays normal attack animations faster/slower

	//done in both cgame and game (BG code)
	int kataMove;
	//LS_INVALID - if set, player will execute this move when they press both attack buttons at the same time
	int lungeAtkMove; //LS_INVALID - if set, player will execute this move when they crouch+fwd+attack
	int jumpAtkUpMove; //LS_INVALID - if set, player will execute this move when they jump+attack
	int jumpAtkFwdMove; //LS_INVALID - if set, player will execute this move when they jump+fwd+attack
	int jumpAtkBackMove; //LS_INVALID - if set, player will execute this move when they jump+back+attack
	int jumpAtkRightMove; //LS_INVALID - if set, player will execute this move when they jump+rightattack
	int jumpAtkLeftMove; //LS_INVALID - if set, player will execute this move when they jump+left+attack
	int readyAnim; //-1 - anim to use when standing idle
	int drawAnim; //-1 - anim to use when drawing weapon
	int putawayAnim; //-1 - anim to use when putting weapon away
	int tauntAnim; //-1 - anim to use when hit "taunt"
	int bowAnim; //-1 - anim to use when hit "bow"
	int meditateAnim; //-1 - anim to use when hit "meditate"
	int flourishAnim; //-1 - anim to use when hit "flourish"
	int gloatAnim; //-1 - anim to use when hit "gloat"
	int surrenderAnim; //-1 - anim to use when hit "surrender"

	holster_locations_t holsterPlace;

	//***NOTE: you can only have a maximum of 2 "styles" of blades, so this next value, "bladeStyle2Start" is the number of the first blade to use these value on... all blades before this use the normal values above, all blades at and after this number use the secondary values below***
	int bladeStyle2Start;
	//0 - if set, blades from this number and higher use the following values (otherwise, they use the normal values already set)

	//***The following can be different for the extra blades - not setting them individually defaults them to the value for the whole saber (and first blade)***

	//===PRIMARY BLADES=====================
	//done in cgame (client-side code)
	int trailStyle;
	//0 - default (0) is normal, 1 is a motion blur and 2 is no trail at all (good for real-sword type mods)
	char g2MarksShader[MAX_QPATH];
	//none - if set, the game will use this shader for marks on enemies instead of the default "gfx/damage/saberglowmark"
	char g2WeaponMarkShader[MAX_QPATH];
	//none - if set, the game will ry to project this shader onto the weapon when it damages a person (good for a blood splatter on the weapon)
	// Custom saber glow, blade & dlight color code
	char glowshader[MAX_QPATH]; //none - if set, overrides the shader used for the saber glow
	char bladeshader[MAX_QPATH]; //none - if set, overrides the shader used for the saber blade
	vec3_t saberDLightColor; //none - if set, overrides the default white color used for the saber dlight
	//int		trailShader;				//none - if set, overrides the shader used for the saber trail?
	qhandle_t hit_sound[3];
	//none - if set, plays one of these 3 sounds when saber hits a person - NOTE: must provide all 3!!!
	qhandle_t blockSound[3];
	//none - if set, plays one of these 3 sounds when saber/sword hits another saber/sword - NOTE: must provide all 3!!!
	qhandle_t bounceSound[3];
	//none - if set, plays one of these 3 sounds when saber/sword hits a wall and bounces off (must set bounceOnWall to 1 to use these sounds) - NOTE: must provide all 3!!!
	int blockEffect;
	//none - if set, plays this effect when the saber/sword hits another saber/sword (instead of "saber/saber_block.efx")
	int hitPersonEffect;
	//none - if set, plays this effect when the saber/sword hits a person (instead of "saber/blood_sparks_mp.efx")
	int hitOtherEffect;
	//none - if set, plays this effect when the saber/sword hits something else damagable (instead of "saber/saber_cut.efx")
	int bladeEffect; //none - if set, plays this effect at the blade tag

	//done in game (server-side code)
	float knockbackScale; //0 - if non-zero, uses damage done to calculate an appropriate amount of knockback
	float damageScale; //1 - scale up or down the damage done by the saber
	float splashRadius; //0 - radius of splashDamage
	int splashDamage; //0 - amount of splashDamage, 100% at a distance of 0, 0% at a distance = splashRadius
	float splashKnockback; //0 - amount of splashKnockback, 100% at a distance of 0, 0% at a distance = splashRadius

	//===SECONDARY BLADES===================
	//done in cgame (client-side code)
	int trailStyle2;
	//0 - default (0) is normal, 1 is a motion blur and 2 is no trail at all (good for real-sword type mods)
	char g2MarksShader2[MAX_QPATH];
	//none - if set, the game will use this shader for marks on enemies instead of the default "gfx/damage/saberglowmark"
	char g2WeaponMarkShader2[MAX_QPATH];
	//none - if set, the game will ry to project this shader onto the weapon when it damages a person (good for a blood splatter on the weapon)
	//int		bladeShader2;				//none - if set, overrides the shader used for the saber blade?
	//int		trailShader2;				//none - if set, overrides the shader used for the saber trail?
	qhandle_t hit2Sound[3];
	//none - if set, plays one of these 3 sounds when saber hits a person - NOTE: must provide all 3!!!
	qhandle_t block2Sound[3];
	//none - if set, plays one of these 3 sounds when saber/sword hits another saber/sword - NOTE: must provide all 3!!!
	qhandle_t bounce2Sound[3];
	//none - if set, plays one of these 3 sounds when saber/sword hits a wall and bounces off (must set bounceOnWall to 1 to use these sounds) - NOTE: must provide all 3!!!
	int blockEffect2;
	//none - if set, plays this effect when the saber/sword hits another saber/sword (instead of "saber/saber_block.efx")
	int hitPersonEffect2;
	//none - if set, plays this effect when the saber/sword hits a person (instead of "saber/blood_sparks_mp.efx")
	int hitOtherEffect2;
	//none - if set, plays this effect when the saber/sword hits something else damagable (instead of "saber/saber_cut.efx")
	int bladeEffect2; //none - if set, plays this effect at the blade tag

	//done in game (server-side code)
	float knockbackScale2; //0 - if non-zero, uses damage done to calculate an appropriate amount of knockback
	float damageScale2; //1 - scale up or down the damage done by the saber
	float splashRadius2; //0 - radius of splashDamage
	int splashDamage2; //0 - amount of splashDamage, 100% at a distance of 0, 0% at a distance = splashRadius
	float splashKnockback2; //0 - amount of splashKnockback, 100% at a distance of 0, 0% at a distance = splashRadius
	//=========================================================================================================================================
	int BPregenRate;

	void Activate()
	{
		for (int i = 0; i < numBlades; i++)
		{
			blade[i].active = qtrue;
		}
	};

	void Deactivate()
	{
		for (int i = 0; i < numBlades; i++)
		{
			blade[i].active = qfalse;
		}
	};

	// Description: Activate a specific Blade of this Saber.
	// Created: 10/03/02 by Aurelio Reis, Modified: 10/03/02 by Aurelio Reis.
	//	[in]		int iBlade		Which Blade to activate.
	//	[in]		bool bActive	Whether to activate it (default true), or deactivate it (false).
	//	[return]	void
	void BladeActivate(const int iBlade, const qboolean bActive = qtrue)
	{
		// Validate blade ID/Index.
		if (iBlade < 0 || iBlade >= numBlades)
			return;

		blade[iBlade].active = bActive;
	}

	qboolean Active() const
	{
		for (int i = 0; i < numBlades; i++)
		{
			if (blade[i].active)
			{
				return qtrue;
			}
		}
		return qfalse;
	}

	qboolean ActiveManualOnly() const
	{
		for (int i = 0; i < numBlades; i++)
		{
			if (bladeStyle2Start > 0)
			{
				if (i >= bladeStyle2Start)
				{
					if (saberFlags2 & SFL2_NO_MANUAL_DEACTIVATE2)
					{
						//don't count this blade
					}
				}
				else if (saberFlags2 & SFL2_NO_MANUAL_DEACTIVATE)
				{
					//don't count this blade
				}
			}
			else if (saberFlags2 & SFL2_NO_MANUAL_DEACTIVATE)
			{
				//don't count any of these blades!
			}
			else if (blade[i].active)
			{
				return qtrue;
			}
		}
		return qfalse;
	}

	void SetLength(const float length)
	{
		for (int i = 0; i < numBlades; i++)
		{
			blade[i].length = length;
		}
	}

	float Length() const
	{
		//return largest length
		float len1 = 0;
		for (int i = 0; i < numBlades; i++)
		{
			if (blade[i].length > len1)
			{
				len1 = blade[i].length;
			}
		}
		return len1;
	};

	float LengthMax() const
	{
		float len1 = 0;
		for (int i = 0; i < numBlades; i++)
		{
			if (blade[i].lengthMax > len1)
			{
				len1 = blade[i].lengthMax;
			}
		}
		return len1;
	};

	void ActivateTrail(const float duration)
	{
		for (int i = 0; i < numBlades; i++)
		{
			blade[i].ActivateTrail(duration);
		}
	};

	void DeactivateTrail(const float duration)
	{
		for (int i = 0; i < numBlades; i++)
		{
			blade[i].DeactivateTrail(duration);
		}
	};

	void sg_export(
		ojk::SavedGameHelper& saved_game) const
	{
		saved_game.write<int32_t>(name);
		saved_game.write<int32_t>(fullName);
		saved_game.write<int32_t>(type);
		saved_game.write<int32_t>(model);
		saved_game.write<int32_t>(skin);
		saved_game.write<int32_t>(soundOn);
		saved_game.write<int32_t>(soundLoop);
		saved_game.write<int32_t>(soundOff);
		saved_game.write<int32_t>(numBlades);
		saved_game.write<>(blade);
		saved_game.write<int32_t>(stylesLearned);
		saved_game.write<int32_t>(stylesForbidden);
		saved_game.write<int32_t>(maxChain);
		saved_game.write<int32_t>(forceRestrictions);
		saved_game.write<int32_t>(lockBonus);
		saved_game.write<int32_t>(parryBonus);
		saved_game.write<int32_t>(breakParryBonus);
		saved_game.write<int32_t>(breakParryBonus2);
		saved_game.write<int32_t>(disarmBonus);
		saved_game.write<int32_t>(disarmBonus2);
		saved_game.write<int32_t>(singleBladeStyle);
		saved_game.write<int32_t>(brokenSaber1);
		saved_game.write<int32_t>(brokenSaber2);
		saved_game.write<int32_t>(saberFlags);
		saved_game.write<int32_t>(saberFlags2);
		saved_game.write<int32_t>(spinSound);
		saved_game.write<int32_t>(swingSound);
		saved_game.write<int32_t>(fallSound);
		saved_game.write<float>(moveSpeedScale);
		saved_game.write<float>(animSpeedScale);
		saved_game.write<int32_t>(kataMove);
		saved_game.write<int32_t>(lungeAtkMove);
		saved_game.write<int32_t>(jumpAtkUpMove);
		saved_game.write<int32_t>(jumpAtkFwdMove);
		saved_game.write<int32_t>(jumpAtkBackMove);
		saved_game.write<int32_t>(jumpAtkRightMove);
		saved_game.write<int32_t>(jumpAtkLeftMove);
		saved_game.write<int32_t>(readyAnim);
		saved_game.write<int32_t>(drawAnim);
		saved_game.write<int32_t>(putawayAnim);
		saved_game.write<int32_t>(tauntAnim);
		saved_game.write<int32_t>(bowAnim);
		saved_game.write<int32_t>(meditateAnim);
		saved_game.write<int32_t>(flourishAnim);
		saved_game.write<int32_t>(gloatAnim);
		saved_game.write<int32_t>(surrenderAnim);
		saved_game.write<int32_t>(holsterPlace);
		saved_game.write<int32_t>(bladeStyle2Start);
		saved_game.write<int32_t>(trailStyle);
		saved_game.write<int8_t>(g2MarksShader);
		saved_game.write<int8_t>(g2WeaponMarkShader);
		saved_game.write<int32_t>(hit_sound);
		saved_game.write<int32_t>(blockSound);
		saved_game.write<int32_t>(bounceSound);
		saved_game.write<int32_t>(blockEffect);
		saved_game.write<int32_t>(hitPersonEffect);
		saved_game.write<int32_t>(hitOtherEffect);
		saved_game.write<int32_t>(bladeEffect);
		saved_game.write<float>(knockbackScale);
		saved_game.write<float>(damageScale);
		saved_game.write<float>(splashRadius);
		saved_game.write<int32_t>(splashDamage);
		saved_game.write<float>(splashKnockback);
		saved_game.write<int32_t>(trailStyle2);
		saved_game.write<int8_t>(g2MarksShader2);
		saved_game.write<int8_t>(g2WeaponMarkShader2);
		saved_game.write<int32_t>(hit2Sound);
		saved_game.write<int32_t>(block2Sound);
		saved_game.write<int32_t>(bounce2Sound);
		saved_game.write<int32_t>(blockEffect2);
		saved_game.write<int32_t>(hitPersonEffect2);
		saved_game.write<int32_t>(hitOtherEffect2);
		saved_game.write<int32_t>(bladeEffect2);
		saved_game.write<float>(knockbackScale2);
		saved_game.write<float>(damageScale2);
		saved_game.write<float>(splashRadius2);
		saved_game.write<int32_t>(splashDamage2);
		saved_game.write<float>(splashKnockback2);
		// Custom saber glow, blade & dlight color code
		saved_game.write<int8_t>(glowshader);
		saved_game.write<int8_t>(bladeshader);
		saved_game.write<float>(saberDLightColor[0]);
		saved_game.write<float>(saberDLightColor[1]);
		saved_game.write<float>(saberDLightColor[2]);
	}

	void sg_import(
		ojk::SavedGameHelper& saved_game)
	{
		saved_game.read<int32_t>(name);
		saved_game.read<int32_t>(fullName);
		saved_game.read<int32_t>(type);
		saved_game.read<int32_t>(model);
		saved_game.read<int32_t>(skin);
		saved_game.read<int32_t>(soundOn);
		saved_game.read<int32_t>(soundLoop);
		saved_game.read<int32_t>(soundOff);
		saved_game.read<int32_t>(numBlades);
		saved_game.read<>(blade);
		saved_game.read<int32_t>(stylesLearned);
		saved_game.read<int32_t>(stylesForbidden);
		saved_game.read<int32_t>(maxChain);
		saved_game.read<int32_t>(forceRestrictions);
		saved_game.read<int32_t>(lockBonus);
		saved_game.read<int32_t>(parryBonus);
		saved_game.read<int32_t>(breakParryBonus);
		saved_game.read<int32_t>(breakParryBonus2);
		saved_game.read<int32_t>(disarmBonus);
		saved_game.read<int32_t>(disarmBonus2);
		saved_game.read<int32_t>(singleBladeStyle);
		saved_game.read<int32_t>(brokenSaber1);
		saved_game.read<int32_t>(brokenSaber2);
		saved_game.read<int32_t>(saberFlags);
		saved_game.read<int32_t>(saberFlags2);
		saved_game.read<int32_t>(spinSound);
		saved_game.read<int32_t>(swingSound);
		saved_game.read<int32_t>(fallSound);
		saved_game.read<float>(moveSpeedScale);
		saved_game.read<float>(animSpeedScale);
		saved_game.read<int32_t>(kataMove);
		saved_game.read<int32_t>(lungeAtkMove);
		saved_game.read<int32_t>(jumpAtkUpMove);
		saved_game.read<int32_t>(jumpAtkFwdMove);
		saved_game.read<int32_t>(jumpAtkBackMove);
		saved_game.read<int32_t>(jumpAtkRightMove);
		saved_game.read<int32_t>(jumpAtkLeftMove);
		saved_game.read<int32_t>(readyAnim);
		saved_game.read<int32_t>(drawAnim);
		saved_game.read<int32_t>(putawayAnim);
		saved_game.read<int32_t>(tauntAnim);
		saved_game.read<int32_t>(bowAnim);
		saved_game.read<int32_t>(meditateAnim);
		saved_game.read<int32_t>(flourishAnim);
		saved_game.read<int32_t>(gloatAnim);
		saved_game.read<int32_t>(surrenderAnim);
		saved_game.read<int32_t>(holsterPlace);
		saved_game.read<int32_t>(bladeStyle2Start);
		saved_game.read<int32_t>(trailStyle);
		saved_game.read<int8_t>(g2MarksShader);
		saved_game.read<int8_t>(g2WeaponMarkShader);
		saved_game.read<int32_t>(hit_sound);
		saved_game.read<int32_t>(blockSound);
		saved_game.read<int32_t>(bounceSound);
		saved_game.read<int32_t>(blockEffect);
		saved_game.read<int32_t>(hitPersonEffect);
		saved_game.read<int32_t>(hitOtherEffect);
		saved_game.read<int32_t>(bladeEffect);
		saved_game.read<float>(knockbackScale);
		saved_game.read<float>(damageScale);
		saved_game.read<float>(splashRadius);
		saved_game.read<int32_t>(splashDamage);
		saved_game.read<float>(splashKnockback);
		saved_game.read<int32_t>(trailStyle2);
		saved_game.read<int8_t>(g2MarksShader2);
		saved_game.read<int8_t>(g2WeaponMarkShader2);
		saved_game.read<int32_t>(hit2Sound);
		saved_game.read<int32_t>(block2Sound);
		saved_game.read<int32_t>(bounce2Sound);
		saved_game.read<int32_t>(blockEffect2);
		saved_game.read<int32_t>(hitPersonEffect2);
		saved_game.read<int32_t>(hitOtherEffect2);
		saved_game.read<int32_t>(bladeEffect2);
		saved_game.read<float>(knockbackScale2);
		saved_game.read<float>(damageScale2);
		saved_game.read<float>(splashRadius2);
		saved_game.read<int32_t>(splashDamage2);
		saved_game.read<float>(splashKnockback2);
		// Custom saber glow, blade & dlight color code
		saved_game.read<int8_t>(glowshader);
		saved_game.read<int8_t>(bladeshader);
		saved_game.read<float>(saberDLightColor[0]);
		saved_game.read<float>(saberDLightColor[1]);
		saved_game.read<float>(saberDLightColor[2]);
	}
};

//NOTE: Below is the *retail* version of the saberInfo_t structure - it is ONLY used for loading retail-version savegames (we load the savegame into this smaller structure, then copy each field into the appropriate field in the new structure - see SG_ConvertRetailSaberinfoToNewSaberinfo()
class saberInfoRetail_t
{
public:
	char* name; //entry in sabers.cfg, if any
	char* fullName; //the "Proper Name" of the saber, shown in the UI
	saberType_t type; //none, single or staff
	char* model; //hilt model
	char* skin; //hilt custom skin
	int soundOn; //game soundindex for turning on sound
	int soundLoop; //game soundindex for hum/loop sound
	int soundOff; //game soundindex for turning off sound
	int numBlades;
	bladeInfo_t blade[MAX_BLADES]; //blade info - like length, trail, origin, dir, etc.
	saber_styles_t style; //locked style to use, if any
	int maxChain; //how many moves can be chained in a row with this weapon (-1 is infinite, 0 is use default behavior)
	qboolean lockable; //can get into a saberlock
	qboolean throwable;
	//whether or not this saber can be thrown - FIXME: maybe make this a max level of force saber throw that can be used with this saber?
	qboolean disarmable; //whether or not this saber can be dropped
	qboolean activeBlocking; //whether or not to try to block incoming shots with this saber
	qboolean twoHanded; //uses both hands
	int forceRestrictions;
	//force powers that cannot be used while this saber is on (bitfield) - FIXME: maybe make this a limit on the max level, per force power, that can be used with this type?
	int lockBonus; //in saberlocks, this type of saber pushes harder or weaker
	int parryBonus; //added to strength of parry with this saber
	int breakParryBonus; //added to strength when hit a parry
	int disarmBonus; //added to disarm chance when win saberlock or have a good parry (knockaway)
	saber_styles_t singleBladeStyle;
	//makes it so that you use a different style if you only have the first blade active
	qboolean singleBladeThrowable; //makes it so that you can throw this saber if only the first blade is on
	char* brokenSaber1;
	//if saber is actually hit by another saber, it can be cut in half/broken and will be replaced with this saber in your right hand
	char* brokenSaber2;
	//if saber is actually hit by another saber, it can be cut in half/broken and will be replaced with this saber in your left hand
	qboolean returnDamage; //when returning from a saber throw, it keeps spinning and doing damage
	void Activate()
	{
		for (int i = 0; i < numBlades; i++)
		{
			blade[i].active = qtrue;
		}
	};

	void Deactivate()
	{
		for (int i = 0; i < numBlades; i++)
		{
			blade[i].active = qfalse;
		}
	};

	// Description: Activate a specific Blade of this Saber.
	// Created: 10/03/02 by Aurelio Reis, Modified: 10/03/02 by Aurelio Reis.
	//	[in]		int iBlade		Which Blade to activate.
	//	[in]		bool bActive	Whether to activate it (default true), or deactivate it (false).
	//	[return]	void
	void BladeActivate(const int iBlade, const qboolean bActive = qtrue)
	{
		// Validate blade ID/Index.
		if (iBlade < 0 || iBlade >= numBlades)
			return;

		blade[iBlade].active = bActive;
	}

	qboolean Active() const
	{
		for (int i = 0; i < numBlades; i++)
		{
			if (blade[i].active)
			{
				return qtrue;
			}
		}
		return qfalse;
	}

	void SetLength(const float length)
	{
		for (int i = 0; i < numBlades; i++)
		{
			blade[i].length = length;
		}
	}

	float Length() const
	{
		//return largest length
		float len1 = 0;
		for (int i = 0; i < numBlades; i++)
		{
			if (blade[i].length > len1)
			{
				len1 = blade[i].length;
			}
		}
		return len1;
	};

	float LengthMax() const
	{
		float len1 = 0;
		for (int i = 0; i < numBlades; i++)
		{
			if (blade[i].lengthMax > len1)
			{
				len1 = blade[i].lengthMax;
			}
		}
		return len1;
	};

	void ActivateTrail(const float duration)
	{
		for (int i = 0; i < numBlades; i++)
		{
			blade[i].ActivateTrail(duration);
		}
	};

	void DeactivateTrail(const float duration)
	{
		for (int i = 0; i < numBlades; i++)
		{
			blade[i].DeactivateTrail(duration);
		}
	};

	void sg_export(
		ojk::SavedGameHelper& saved_game) const
	{
		saved_game.write<int32_t>(name);
		saved_game.write<int32_t>(fullName);
		saved_game.write<int32_t>(type);
		saved_game.write<int32_t>(model);
		saved_game.write<int32_t>(skin);
		saved_game.write<int32_t>(soundOn);
		saved_game.write<int32_t>(soundLoop);
		saved_game.write<int32_t>(soundOff);
		saved_game.write<int32_t>(numBlades);
		saved_game.write<>(blade);
		saved_game.write<int32_t>(style);
		saved_game.write<int32_t>(maxChain);
		saved_game.write<int32_t>(lockable);
		saved_game.write<int32_t>(throwable);
		saved_game.write<int32_t>(disarmable);
		saved_game.write<int32_t>(activeBlocking);
		saved_game.write<int32_t>(twoHanded);
		saved_game.write<int32_t>(forceRestrictions);
		saved_game.write<int32_t>(lockBonus);
		saved_game.write<int32_t>(parryBonus);
		saved_game.write<int32_t>(breakParryBonus);
		saved_game.write<int32_t>(disarmBonus);
		saved_game.write<int32_t>(singleBladeStyle);
		saved_game.write<int32_t>(singleBladeThrowable);
		saved_game.write<int32_t>(brokenSaber1);
		saved_game.write<int32_t>(brokenSaber2);
		saved_game.write<int32_t>(returnDamage);
	}

	void sg_import(
		ojk::SavedGameHelper& saved_game)
	{
		saved_game.read<int32_t>(name);
		saved_game.read<int32_t>(fullName);
		saved_game.read<int32_t>(type);
		saved_game.read<int32_t>(model);
		saved_game.read<int32_t>(skin);
		saved_game.read<int32_t>(soundOn);
		saved_game.read<int32_t>(soundLoop);
		saved_game.read<int32_t>(soundOff);
		saved_game.read<int32_t>(numBlades);
		saved_game.read<>(blade);
		saved_game.read<int32_t>(style);
		saved_game.read<int32_t>(maxChain);
		saved_game.read<int32_t>(lockable);
		saved_game.read<int32_t>(throwable);
		saved_game.read<int32_t>(disarmable);
		saved_game.read<int32_t>(activeBlocking);
		saved_game.read<int32_t>(twoHanded);
		saved_game.read<int32_t>(forceRestrictions);
		saved_game.read<int32_t>(lockBonus);
		saved_game.read<int32_t>(parryBonus);
		saved_game.read<int32_t>(breakParryBonus);
		saved_game.read<int32_t>(disarmBonus);
		saved_game.read<int32_t>(singleBladeStyle);
		saved_game.read<int32_t>(singleBladeThrowable);
		saved_game.read<int32_t>(brokenSaber1);
		saved_game.read<int32_t>(brokenSaber2);
		saved_game.read<int32_t>(returnDamage);
	}

	void sg_export(
		saberInfo_t& dst) const;
}; // saberInfoRetail_t

constexpr auto MAX_SABERS = 2;
// if this ever changes then update the table "static const save_field_t savefields_gClient[]"!!!!!!!!!!!!;

// playerState_t is the information needed by both the client and server
// to predict player motion and actions
// nothing outside of pmove should modify these, or some degree of prediction error
// will occur

// you can't add anything to this without modifying the code in msg.c

// playerState_t is a full superset of entityState_t as it is used by players,
// so if a playerState_t is transmitted, the entityState_t can be fully derived
// from it.
// !!!!!!!!!! LOADSAVE-affecting structure !!!!!!!!!!
template <typename TSaberInfo>
class PlayerStateBase
{
public:
#else
#define MAX_INVENTORY			15		// See INV_MAX
#define MAX_SECURITY_KEYS		5
#define MAX_SECURITY_KEY_MESSSAGE		24

#define	MAX_PS_EVENTS			2

#define PS_PMOVEFRAMECOUNTBITS	6

#define FORCE_LIGHTSIDE			1
#define FORCE_DARKSIDE			2

#define MAX_FORCE_RANK			7

#define FALL_FADE_TIME			3000

//#define _ONEBIT_COMBO
//Crazy optimization attempt to take all those 1 bit values and shove them into a single
//send. May help us not have to send so many 1/0 bits to acknowledge modified values. -rww

#define _OPTIMIZED_VEHICLE_NETWORKING
//Instead of sending 2 full playerStates for the pilot and the vehicle, send a smaller,
//specialized pilot playerState and vehicle playerState.  Also removes some vehicle
//fields from the normal playerState -mcg

// playerState_t is the information needed by both the client and server
// to predict player motion and actions
// nothing outside of pmove should modify these, or some degree of prediction error
// will occur

// you can't add anything to this without modifying the code in msg.c

// playerState_t is a full superset of entityState_t as it is used by players,
// so if a playerState_t is transmitted, the entityState_t can be fully derived
// from it.
typedef struct playerState_s {
#endif
	int commandTime; // cmd->serverTime of last executed command
	int pm_type;
	int bobCycle; // for view bobbing and footstep generation
	int pm_flags; // ducked, jump_held, etc
	int pm_time;

	vec3_t origin;
	vec3_t velocity;

#ifdef SP_GAME
	int weaponTime;
	int weaponChargeTime;
	int rechargeTime; // for the phaser
	int gravity;
	int leanofs;
	int friction;
	int speed;
#else
	vec3_t		moveDir; //NOT sent over the net - nor should it be.

	int			batteryCharge;

	int			weaponTime;
	int			weaponChargeTime;
	int			weaponChargeSubtractTime;
	int			gravity;
	float		speed;
	int			basespeed; //used in prediction to know base server g_speed value when modifying speed between updates
#endif
	int delta_angles[3]; // add to command angles to get view direction
#ifndef SP_GAME
	// changed by spawns, rotating objects, and teleporters
	int			leanofs;

	int			slopeRecalcTime; //this is NOT sent across the net and is maintained seperately on game and cgame in pmove code.

	int			useTime;
#endif
	// changed by spawns, rotating objects, and teleporters

	int groundEntityNum; // ENTITYNUM_NONE = in air

#ifdef SP_GAME
	int legsAnim; //
	int legsAnimTimer; // don't change low priority animations on legs until this runs out
	int torsoAnim; //
	int torsoAnimTimer; // don't change low priority animations on torso until this runs out
#else
	int			legsTimer;		// don't change low priority animations until this runs out
	int			legsAnim;

	int			torsoTimer;		// don't change low priority animations until this runs out
	int			torsoAnim;

	qboolean	legsFlip; //set to opposite when the same anim needs restarting, sent over in only 1 bit. Cleaner and makes porting easier than having that god forsaken ANIM_TOGGLEBIT.
	qboolean	torsoFlip;
#endif
	int movementDir; // a number 0 to 7 that represents the relative angle
	// of movement to the view angle (axial and diagonals)
	// when at rest, the value will remain unchanged
	// used to twist the legs during strafing

	int eFlags; // copied to entityState_t->eFlags
	int			eFlags2;		// copied to entityState_t->eFlags2, EF2_??? used much less frequently

	int eventSequence; // pmove generated events
	int events[MAX_PS_EVENTS];
	int eventParms[MAX_PS_EVENTS];

	int externalEvent; // events set on player from another source
	int externalEventParm;
	int externalEventTime;

	int clientNum; // ranges from 0 to MAX_CLIENTS-1
	int weapon; // copied to entityState_t->weapon
	int weaponstate;

#ifdef SP_GAME
	int batteryCharge;

	vec3_t viewangles; // for fixed views
	float legsYaw; // actual legs forward facing
#else
	vec3_t		viewangles;		// for fixed views
#endif
	int viewheight;

	// damage feedback
	int damageEvent; // when it changes, latch the other parms
	int damageYaw;
	int damagePitch;
	int damageCount;
#ifndef SP_GAME
	int			damageType;

	int			painTime;		// used for both game and client side to process the pain twitch - NOT sent across the network
	int			painDirection;	// NOT sent across the network
	int         pushedTime; // when the last push sound occurred
	float		yawAngle;		// NOT sent across the network
	qboolean	yawing;			// NOT sent across the network
	float		pitchAngle;		// NOT sent across the network
	qboolean	pitching;		// NOT sent across the network
#endif

	int stats[MAX_STATS];
	int persistant[MAX_PERSISTANT]; // stats that aren't cleared on death
	int powerups[MAX_POWERUPS]; // level.time that the powerup runs out
	int ammo[MAX_AMMO];
	int inventory[MAX_INVENTORY]; // Count of each inventory item.

#ifdef SP_GAME
	char security_key_message[MAX_SECURITY_KEYS][MAX_SECURITY_KEY_MESSSAGE]; // Security key types

	vec3_t serverViewOrg;

	qboolean saberInFlight;
	int vehicleModel; // -- JK2 --
#ifdef JK2_MODE
	qboolean	saberActive;	// -- JK2 --

	int			viewEntity;		// For overriding player movement controls and vieworg
	saber_colors_t	saberColor; // -- JK2 --
	float		saberLength;	// -- JK2 --
	float		saberLengthMax;	// -- JK2 --
	int			forcePowersActive;	//prediction needs to know this
#else
	int viewEntity; // For overriding player movement controls and vieworg
	int forcePowersActive; //prediction needs to know this

#endif

	int useTime; //not sent
	int lastShotTime; //last time you shot your weapon
	int ping; // server to game info for scoreboard
#else
	int			generic1;
	int			loopSound;
	int			jumppad_ent;	// jumppad entity hit this frame

	// not communicated over the net at all
	int			ping;			// server to game info for scoreboard
	int			pmove_framecount;	// FIXME: don't transmit over the network
	int			jumppad_frame;
	int			entityEventSequence;

	int			lastShotTime;//last time you shot your weapon
#endif
	int lastOnGround; //last time you were on the ground

#ifdef SP_GAME
	int lastStationary; //last time you were on the ground
	int weaponShotCount;

#ifndef JK2_MODE
	//FIXME: maybe allocate all these structures (saber, force powers, vehicles)
	//			or descend them as classes - so not every client has all this info
	TSaberInfo saber[MAX_SABERS];
	qboolean dualSabers;
	int muzzleOverheatTime;

	qboolean SaberStaff()
	{
		return static_cast<qboolean>(saber[0].type == SABER_STAFF ||
			saber[0].type == SABER_STAFF_UNSTABLE ||
			saber[0].type == SABER_STAFF_SFX ||
			saber[0].type == SABER_STAFF_THIN ||
			saber[0].type == SABER_STAFF_MAUL ||
			saber[0].type == SABER_STAFF_ELECTROSTAFF ||
			dualSabers && saber[1].type == SABER_STAFF);
	};
	qboolean SaberActive() { return static_cast<qboolean>(saber[0].Active() || dualSabers && saber[1].Active()); };

	void SetSaberLength(float length)
	{
		saber[0].SetLength(length);
		if (dualSabers)
		{
			saber[1].SetLength(length);
		}
	}

	float SaberLength()
	{
		//return largest length
		float len1 = saber[0].Length();
		if (dualSabers && saber[1].Length() > len1)
		{
			return saber[1].Length();
		}
		return len1;
	};

	float SaberLengthMax()
	{
		if (saber[0].LengthMax() > saber[1].LengthMax())
		{
			return saber[0].LengthMax();
		}
		if (dualSabers)
		{
			return saber[1].LengthMax();
		}
		return 0.0f;
	};

	// Activate or deactivate a specific Blade of a Saber.
	// Created: 10/03/02 by Aurelio Reis, Modified: 10/03/02 by Aurelio Reis.
	//	[in]	int iSaber		Which Saber to modify.
	//	[in]	int iBlade		Which blade to modify (0 - (NUM_BLADES - 1)).
	//	[in]	bool bActive	Whether to make it active (default true) or inactive (false).
	//	[return]	void
	void SaberBladeActivate(int iSaber, int iBlade, qboolean bActive = qtrue)
	{
		// Validate saber (if it's greater than or equal to zero, OR it above the first saber but we
		// are not doing duel Sabers, leave, something is not right.
		if (iSaber < 0 || iSaber > 0 && !dualSabers)
			return;

		saber[iSaber].BladeActivate(iBlade, bActive);
	}

	void SaberActivate()
	{
		saber[0].Activate();
		if (dualSabers)
		{
			saber[1].Activate();
		}
	}

	void SaberDeactivate()
	{
		saber[0].Deactivate();
		saber[1].Deactivate();
	};

	void SaberActivateTrail(float duration)
	{
		saber[0].ActivateTrail(duration);
		if (dualSabers)
		{
			saber[1].ActivateTrail(duration);
		}
	};

	void SaberDeactivateTrail(float duration)
	{
		saber[0].DeactivateTrail(duration);
		if (dualSabers)
		{
			saber[1].DeactivateTrail(duration);
		}
	};

	int SaberDisarmBonus(int bladeNum)
	{
		int disarmBonus = 0;
		if (saber[0].Active())
		{
			if (saber[0].bladeStyle2Start > 0
				&& bladeNum >= saber[0].bladeStyle2Start)
			{
				disarmBonus += saber[0].disarmBonus2;
			}
			else
			{
				disarmBonus += saber[0].disarmBonus;
			}
		}
		if (dualSabers && saber[1].Active())
		{
			//bonus for having 2 sabers
			if (saber[1].bladeStyle2Start > 0
				&& bladeNum >= saber[1].bladeStyle2Start)
			{
				disarmBonus += 1 + saber[1].disarmBonus2;
			}
			else
			{
				disarmBonus += 1 + saber[1].disarmBonus;
			}
		}
		return disarmBonus;
	};

	int SaberParryBonus()
	{
		int parryBonus = 0;
		if (saber[0].Active())
		{
			parryBonus += saber[0].parryBonus;
		}
		if (dualSabers && saber[1].Active())
		{
			//bonus for having 2 sabers
			parryBonus += 1 + saber[1].parryBonus;
		}
		return parryBonus;
	};
#endif // !JK2_MODE

	short saberMove;

#ifndef JK2_MODE
	short saberMoveNext;
#endif // !JK2_MODE

	short saberBounceMove;
	short saberBlocking;
	short saberBlocked;
	short leanStopDebounceTime;

	int PlayerEffectFlags; // PlayerEffectFlags

	int ManualBlockingFlags; //Blockingflag on OK

	int Manual_m_blockingTime; //m_blocking on
	int ManualBlockingTime; //Blocking 1
	int ManualblockStartTime; //Blocking 2
	int BoltblockStartTime; //Blocking 4

	int MeleeblockStartTime; //Melee Blocking 1
	int BoltstasisStartTime; //Blocking 6
	int MeleeblockLastStartTime; //Melee Blocking 2

	int DodgeStartTime; //Dodgeing 1
	int DodgeLastStartTime; //Dodgeing 2

	int damageTime;

#ifdef JK2_MODE
	float		saberLengthOld;
#endif
	int saberEntityNum;
	float saberEntityDist;
	int saberThrowTime;
	int saberEntityState;
#else
	qboolean	saberInFlight;

	int			saberMove;
	int			saberBlocking;
	int			saberBlocked;
	int		    saberBounceMove;
	short 		leanStopDebounceTime;
	int			saberBlockingTime;
	int         saberManualBlockingTime;
	int			saberAnimLevel;

	int			saberLockTime;
	int			saberLockEnemy;
	int			saberLockFrame; //since we don't actually have the ability to get the current anim frame
	int			saberLockHits; //every x number of buttons hits, allow one push forward in a saber lock (server only)
	int			saberLockHitCheckTime; //so we don't allow more than 1 push per server frame
	int			saberLockHitIncrementTime; //so we don't add a hit per attack button press more than once per server frame
	qboolean	saberLockAdvance; //do an advance (sent across net as 1 bit)

	int			saberEntityNum;
	float		saberEntityDist;
	int			saberEntityState;
	int			saberThrowDelay;
	qboolean	saberCanThrow;
	int			saberDidThrowTime;
#endif
	int saberDamageDebounceTime;
	int saberHitWallSoundDebounceTime;
	int saberEventFlags;

#ifdef SP_GAME
	int saberBlockingTime;
	int saberManualBlockingTime;
	int saberAnimLevel;
#else
	int			rocketLockIndex;
	float		rocketLastValidTime;
	float		rocketLockTime;
	float		rocketTargetTime;

	int			emplacedIndex;
	float		emplacedTime;

	qboolean	isJediMaster;
	qboolean	forceRestricted;
	qboolean	trueJedi;
	qboolean	trueNonJedi;
	int			saberIndex;

	int			genericEnemyIndex;
	float		droneFireTime;
	float		droneExistTime;

	int			activeForcePass;

	qboolean	hasDetPackPlanted; //better than taking up an eFlag isn't it?

	float		holocronsCarried[NUM_FORCE_POWERS];
	int			holocronCantTouch;
	float		holocronCantTouchTime; //for keeping track of the last holocron that just popped out of me (if any)
	int			holocronBits;

	int			electrifyTime;

	int			saberAttackSequence;
	int			saberIdleWound;
	int			saberAttackWound;

	int			otherKiller;
	int			otherKillerTime;
	int			otherKillerDebounceTime;

	forcedata_t	fd;
	qboolean	forceJumpFlip;
	int			forceHandExtend;
	int			forceHandExtendTime;

	int			forceRageDrainTime;

	int			forceDodgeAnim;
	qboolean	quickerGetup;

	int			groundTime;		// time when first left ground

	int			footstepTime;

	int			otherSoundTime;
	float		otherSoundLen;

	int			forceGripMoveInterval;
	int			forceGripChangeMovetype;

	int			forceKickFlip;

	int			duelIndex;
	int			duelTime;
	qboolean	duelInProgress;
#endif
	int saberAttackChainCount;
	int saberFatigueChainCount;
	int BlasterAttackChainCount;

#ifdef SP_GAME
	int saberLockTime;
	int saberLockEnemy;
	int	saberLockHitIncrementTime; //so we don't add a hit per attack button press more than once per server frame
	int	saberLockHitCheckTime; //so we don't allow more than 1 push per server frame

#ifndef JK2_MODE
	int saberStylesKnown;
#endif // !JK2_MODE

#ifdef JK2_MODE
	char* saberModel;
#endif

	int forcePowersKnown;
	int forcePowerDuration[NUM_FORCE_POWERS]; //for effects that have a duration
	int forcePowerDebounce[NUM_FORCE_POWERS]; //for effects that must have an interval
	int forcePower;
	int forcePowerMax;
	int forcePowerRegenDebounceTime;
	int BlockPointsRegenDebounceTime;

#ifndef JK2_MODE
	int forcePowerRegenRate; //default is 100ms
	int BlockPointRegenRate; //default is 100ms
	int forcePowerRegenAmount; //default is 1
	int BlockPointRegenAmount; //default is 1
#endif // !JK2_MODE

	int forcePowerLevel[NUM_FORCE_POWERS]; //so we know the max forceJump power you have
	float forceJumpZStart; //So when you land, you don't get hurt as much
	float forceJumpCharge;
	//you're current forceJump charge-up level, increases the longer you hold the force jump button down
	int forceGripentity_num; //what entity I'm gripping
	vec3_t forceGripOrg; //where the gripped ent should be lifted to

#ifndef JK2_MODE
	int forceDrainentity_num; //what entity I'm draining
	vec3_t forceDrainOrg; //where the drained ent should be lifted to
#endif // !JK2_MODE

	int forceHealCount; //how many points of force heal have been applied so far

#ifndef JK2_MODE
	//new Jedi Academy force powers
	int forceAllowDeactivateTime;
	int forceRageDrainTime;
	int forceRageRecoveryTime;
	int forceSpeedRecoveryTime;
	int forceDrainEntNum;
	float forceDrainTime;
	int forcePowersForced; //client is being forced to use these powers (FIXME: and only these?)
	int pullAttackEntNum;
	int pullAttackTime;
	int lastKickedEntNum;
#endif // !JK2_MODE

	int taunting; //replaced BUTTON_GESTURE

	float jumpZStart; //So when you land, you don't get hurt as much
	vec3_t moveDir;

	vec3_t lastHitLoc;

	float waterheight;
	//exactly what the z org of the water is (will be +4 above if under water, -4 below if not in water)
	waterHeightLevel_t waterHeightLevel; //how high it really is

#ifndef JK2_MODE
	//testing IK grabbing
	qboolean ikStatus; //for IK
	int heldClient; //for IK, who I'm grabbing, if anyone
	int heldByClient; //for IK, someone is grabbing me
	int heldByBolt; //for IK, what bolt I'm attached to on the holdersomeone is grabbing me by
	int heldByBone; //for IK, what bone I'm being held by

	//vehicle turn-around stuff... FIXME: only vehicles need this in SP...
	int vehTurnaroundIndex;
	int vehTurnaroundTime;

	//NOTE: not really used in SP, just for Fighter Vehicle damage stuff
	int brokenLimbs;
	int electrifyTime;

	//when hyperspacing, you just go forward really fast for HYPERSPACE_TIME
	int hyperSpaceTime;
	vec3_t hyperSpaceAngles;
	// 0 if not in a vehicle, otherwise the client number.
	int m_iVehicleNum;

	int otherKiller;
	int otherKillerTime;
	int otherKillerDebounceTime;
	int cloakFuel;
	int BarrierFuel;
	int blockPoints;
	int blockPointsMax;

	int userInt1;
	int userInt2;
	int userInt3;
	float userFloat1;
	float userFloat2;
	float userFloat3;
	vec3_t userVec1;
	vec3_t userVec2;

	int stasisTime;
	int stasisJediTime;
	int darkStasisTime;
	int genericenemyindex;

	int respectingtime;
	int respectingstartTime;
	int respectinglaststartTime;

	int gesturingtime;
	int gesturingstartTime;
	int gesturinglaststartTime;

	int surrendertimeplayer;
	int surrenderstartTime;
	int surrenderlaststartTime;

	int dashstartTime;
	int dashlaststartTime;
	int Dash_Count;
	int Dash_NPC_Count;

	int kickstartTime;
	int kicklaststartTime;

	int grappletimeplayer;
	int grapplestartTime;
	int grapplelaststartTime;

	int communicatingflags;
	//keeps track of jetpack fuel
	int jetpackFuel;
	int jetPackToggleTime;
	int jetPackDebRecharge;
	int jetPackDebReduce;
	qboolean jetPackOn;

	qboolean flamethrowerOn;

	qboolean IsSprinting;
	int sprintFuel;
	int sprintkDebRecharge;
	int sprintDebReduce;
	int repulseChargeStart;
	int deadlySightLastChecked;

	qboolean hookhasbeenfired;

	//hacking when > time
	int			hackingTime;
	//actual hack amount - only for the proper percentage display when
	//drawing progress bar (is there a less bandwidth-eating way to do
	//this without a lot of hassle?)
	int		 hackingBaseTime;
	int      saberstuckinwalltimer;
	int      weaponfiredelaytime;
	qboolean IsAiming;
	int		saberAttackSequence;
	int     saberRiposteTime;
	int     saberSmashTriggered;
	int     SaberSmashStartTime;
	int     SaberSmashLastStartTime;
	int     Smash_Count;
	int     weaponVariant; // weapon variant (2026-10-31, weapons.h): 0 = the stock weapon

#endif // !JK2_MODE

	void sg_export(
		ojk::SavedGameHelper& saved_game) const
	{
		saved_game.write<int32_t>(commandTime);
		saved_game.write<int32_t>(pm_type);
		saved_game.write<int32_t>(bobCycle);
		saved_game.write<int32_t>(pm_flags);
		saved_game.write<int32_t>(pm_time);
		saved_game.write<float>(origin);
		saved_game.write<float>(velocity);
		saved_game.write<int32_t>(weaponTime);
		saved_game.write<int32_t>(weaponChargeTime);
		saved_game.write<int32_t>(rechargeTime);
		saved_game.write<int32_t>(gravity);
		saved_game.write<int32_t>(leanofs);
		saved_game.write<int32_t>(friction);
		saved_game.write<int32_t>(speed);
		saved_game.write<int32_t>(delta_angles);
		saved_game.write<int32_t>(groundEntityNum);
		saved_game.write<int32_t>(legsAnim);
		saved_game.write<int32_t>(legsAnimTimer);
		saved_game.write<int32_t>(torsoAnim);
		saved_game.write<int32_t>(torsoAnimTimer);
		saved_game.write<int32_t>(movementDir);
		saved_game.write<int32_t>(eFlags);
		saved_game.write<int32_t>(eFlags2);
		saved_game.write<int32_t>(eventSequence);
		saved_game.write<int32_t>(events);
		saved_game.write<int32_t>(eventParms);
		saved_game.write<int32_t>(externalEvent);
		saved_game.write<int32_t>(externalEventParm);
		saved_game.write<int32_t>(externalEventTime);
		saved_game.write<int32_t>(clientNum);
		saved_game.write<int32_t>(weapon);
		saved_game.write<int32_t>(weaponstate);
		saved_game.write<int32_t>(batteryCharge);
		saved_game.write<float>(viewangles);
		saved_game.write<float>(legsYaw);
		saved_game.write<int32_t>(viewheight);
		saved_game.write<int32_t>(damageEvent);
		saved_game.write<int32_t>(damageYaw);
		saved_game.write<int32_t>(damagePitch);
		saved_game.write<int32_t>(damageCount);
		saved_game.write<int32_t>(stats);
		saved_game.write<int32_t>(persistant);
		saved_game.write<int32_t>(powerups);
		saved_game.write<int32_t>(ammo);
		saved_game.write<int32_t>(inventory);
		saved_game.write<int8_t>(security_key_message);
		saved_game.write<float>(serverViewOrg);
		saved_game.write<int32_t>(saberInFlight);
		saved_game.write<int32_t>(vehicleModel);

#ifdef JK2_MODE
		saved_game.write<int32_t>(saberActive);
		saved_game.write<int32_t>(viewEntity);
		saved_game.write<int32_t>(saberColor);
		saved_game.write<float>(saberLength);
		saved_game.write<float>(saberLengthMax);
		saved_game.write<int32_t>(forcePowersActive);
#else
		saved_game.write<int32_t>(viewEntity);
		saved_game.write<int32_t>(forcePowersActive);
#endif // JK2_MODE

		saved_game.write<int32_t>(useTime);
		saved_game.write<int32_t>(lastShotTime);
		saved_game.write<int32_t>(ping);
		saved_game.write<int32_t>(lastOnGround);
		saved_game.write<int32_t>(lastStationary);
		saved_game.write<int32_t>(weaponShotCount);

#ifndef JK2_MODE
		saved_game.write<>(saber);
		saved_game.write<int32_t>(dualSabers);
#endif // !JK2_MODE
		saved_game.write<int32_t>(muzzleOverheatTime);

		saved_game.write<int16_t>(saberMove);

#ifndef JK2_MODE
		saved_game.write<int16_t>(saberMoveNext);
#endif // !JK2_MODE

		saved_game.write<int16_t>(saberBounceMove);
		saved_game.write<int16_t>(saberBlocking);
		saved_game.write<int16_t>(saberBlocked);
		saved_game.write<int16_t>(leanStopDebounceTime);

#ifdef JK2_MODE
		saved_game.skip(2);
		saved_game.write<float>(saberLengthOld);
#endif // JK2_MODE

		saved_game.write<int32_t>(saberEntityNum);
		saved_game.write<float>(saberEntityDist);
		saved_game.write<int32_t>(saberThrowTime);
		saved_game.write<int32_t>(saberEntityState);
		saved_game.write<int32_t>(saberDamageDebounceTime);
		saved_game.write<int32_t>(saberHitWallSoundDebounceTime);
		saved_game.write<int32_t>(saberEventFlags);
		saved_game.write<int32_t>(saberBlockingTime);
		saved_game.write<int32_t>(saberManualBlockingTime);
		saved_game.write<int32_t>(saberAnimLevel);
		saved_game.write<int32_t>(saberAttackChainCount);
		saved_game.write<int32_t>(saberFatigueChainCount);
		saved_game.write<int32_t>(BlasterAttackChainCount);
		saved_game.write<int32_t>(saberLockTime);
		saved_game.write<int32_t>(saberLockEnemy);
		saved_game.write<int32_t>(saberLockHitIncrementTime);
		saved_game.write<int32_t>(saberLockHitCheckTime);

#ifndef JK2_MODE
		saved_game.write<int32_t>(saberStylesKnown);
#endif // !JK2_MODE

#ifdef JK2_MODE
		saved_game.write<int32_t>(saberModel);
#endif // JK2_MODE

		saved_game.write<int32_t>(forcePowersKnown);
		saved_game.write<int32_t>(forcePowerDuration);
		saved_game.write<int32_t>(forcePowerDebounce);
		saved_game.write<int32_t>(forcePower);
		saved_game.write<int32_t>(forcePowerMax);
		saved_game.write<int32_t>(forcePowerRegenDebounceTime);
		saved_game.write<int32_t>(BlockPointsRegenDebounceTime);

#ifndef JK2_MODE
		saved_game.write<int32_t>(forcePowerRegenRate);
		saved_game.write<int32_t>(BlockPointRegenRate);
		saved_game.write<int32_t>(forcePowerRegenAmount);
		saved_game.write<int32_t>(BlockPointRegenAmount);
#endif // !JK2_MODE

		saved_game.write<int32_t>(forcePowerLevel);
		saved_game.write<float>(forceJumpZStart);
		saved_game.write<float>(forceJumpCharge);
		saved_game.write<int32_t>(forceGripentity_num);
		saved_game.write<float>(forceGripOrg);

#ifndef JK2_MODE
		saved_game.write<int32_t>(forceDrainentity_num);
		saved_game.write<float>(forceDrainOrg);
#endif // !JK2_MODE

		saved_game.write<int32_t>(forceHealCount);

#ifndef JK2_MODE
		saved_game.write<int32_t>(forceAllowDeactivateTime);
		saved_game.write<int32_t>(forceRageDrainTime);
		saved_game.write<int32_t>(forceRageRecoveryTime);
		saved_game.write<int32_t>(forceDrainEntNum);
		saved_game.write<float>(forceDrainTime);
		saved_game.write<int32_t>(forcePowersForced);
		saved_game.write<int32_t>(pullAttackEntNum);
		saved_game.write<int32_t>(pullAttackTime);
		saved_game.write<int32_t>(lastKickedEntNum);
#endif // !JK2_MODE

		saved_game.write<int32_t>(taunting);
		saved_game.write<float>(jumpZStart);
		saved_game.write<float>(moveDir);
		saved_game.write<float>(waterheight);
		saved_game.write<int32_t>(waterHeightLevel);

#ifndef JK2_MODE
		saved_game.write<int32_t>(ikStatus);
		saved_game.write<int32_t>(heldClient);
		saved_game.write<int32_t>(heldByClient);
		saved_game.write<int32_t>(heldByBolt);
		saved_game.write<int32_t>(heldByBone);
		saved_game.write<int32_t>(vehTurnaroundIndex);
		saved_game.write<int32_t>(vehTurnaroundTime);
		saved_game.write<int32_t>(brokenLimbs);
		saved_game.write<int32_t>(electrifyTime);

		saved_game.write<int32_t>(stasisTime);
		saved_game.write<int32_t>(stasisJediTime);
		saved_game.write<int32_t>(darkStasisTime);
		saved_game.write<int32_t>(cloakFuel);
		saved_game.write<int32_t>(BarrierFuel);
		saved_game.write<int32_t>(blockPoints);
		saved_game.write<int32_t>(blockPointsMax);

		saved_game.write<int32_t>(hyperSpaceTime);
		saved_game.write<float>(hyperSpaceAngles);
		saved_game.write<int32_t>(m_iVehicleNum); // SP sets it too now (the vehicle a pilot rides), savegame v2
		saved_game.write<int32_t>(forceSpeedRecoveryTime);

		saved_game.write<int32_t>(PlayerEffectFlags); // PlayerEffectFlags

		saved_game.write<int32_t>(ManualBlockingFlags); //Blockingflag on OK

		saved_game.write<int32_t>(Manual_m_blockingTime); //m_blocking on
		saved_game.write<int32_t>(ManualBlockingTime); //Blocking 1
		saved_game.write<int32_t>(ManualblockStartTime); //Blocking 2
		saved_game.write<int32_t>(BoltblockStartTime); //Blocking 4

		saved_game.write<int32_t>(MeleeblockStartTime); //Melee Blocking 1
		saved_game.write<int32_t>(BoltstasisStartTime); //Blocking 6
		saved_game.write<int32_t>(MeleeblockLastStartTime); //Melee Blocking 1

		saved_game.write<int32_t>(DodgeStartTime); //Dodgeing 1
		saved_game.write<int32_t>(DodgeLastStartTime); //Dodgeing 2

		saved_game.write<int32_t>(damageTime);

		saved_game.write<int32_t>(genericenemyindex);

		saved_game.write<int32_t>(userInt1);
		saved_game.write<int32_t>(userInt2);
		saved_game.write<int32_t>(userInt3);
		saved_game.write<int32_t>(userFloat1);
		saved_game.write<int32_t>(userFloat2);
		saved_game.write<int32_t>(userFloat3);
		saved_game.write<int32_t>(userVec1);
		saved_game.write<int32_t>(userVec2);

		saved_game.write<int32_t>(respectingtime);
		saved_game.write<int32_t>(respectingstartTime);
		saved_game.write<int32_t>(respectinglaststartTime);

		saved_game.write<int32_t>(gesturingtime);
		saved_game.write<int32_t>(gesturingstartTime);
		saved_game.write<int32_t>(gesturinglaststartTime);

		saved_game.write<int32_t>(surrendertimeplayer);
		saved_game.write<int32_t>(surrenderstartTime);
		saved_game.write<int32_t>(surrenderlaststartTime);

		saved_game.write<int32_t>(dashstartTime);
		saved_game.write<int32_t>(dashlaststartTime);
		saved_game.write<int32_t>(Dash_Count);
		saved_game.write<int32_t>(Dash_NPC_Count);

		saved_game.write<int32_t>(kickstartTime);
		saved_game.write<int32_t>(kicklaststartTime);

		saved_game.write<int32_t>(grappletimeplayer);
		saved_game.write<int32_t>(grapplestartTime);
		saved_game.write<int32_t>(grapplelaststartTime);

		saved_game.write<int32_t>(communicatingflags);
		saved_game.write<int32_t>(jetpackFuel);
		saved_game.write<int32_t>(jetPackOn);
		saved_game.write<int32_t>(jetPackToggleTime);
		saved_game.write<int32_t>(jetPackDebRecharge);
		saved_game.write<int32_t>(jetPackDebReduce);
		saved_game.write<int32_t>(flamethrowerOn);
		saved_game.write<int32_t>(IsSprinting);
		saved_game.write<int32_t>(sprintFuel);
		saved_game.write<int32_t>(sprintkDebRecharge);
		saved_game.write<int32_t>(sprintDebReduce);
		saved_game.write<int32_t>(repulseChargeStart);
		saved_game.write<int32_t>(deadlySightLastChecked);
		saved_game.write<int32_t>(hookhasbeenfired);

		saved_game.write<int32_t>(hackingTime);
		saved_game.write<int32_t>(hackingBaseTime);
		saved_game.write<int32_t>(saberstuckinwalltimer);
		saved_game.write<int32_t>(weaponfiredelaytime);
		saved_game.write<int32_t>(IsAiming);
		saved_game.write<int32_t>(saberAttackSequence);
		saved_game.write<int32_t>(saberRiposteTime);
		saved_game.write<int32_t>(saberSmashTriggered);
		saved_game.write<int32_t>(SaberSmashStartTime);
		saved_game.write<int32_t>(SaberSmashLastStartTime);
		saved_game.write<int32_t>(Smash_Count);
		saved_game.write<int32_t>(weaponVariant); // weapon variant (2026-10-31)
#endif // !JK2_MODE
	}

	void sg_import(
		ojk::SavedGameHelper& saved_game)
	{
		saved_game.read<int32_t>(commandTime);
		saved_game.read<int32_t>(pm_type);
		saved_game.read<int32_t>(bobCycle);
		saved_game.read<int32_t>(pm_flags);
		saved_game.read<int32_t>(pm_time);
		saved_game.read<float>(origin);
		saved_game.read<float>(velocity);
		saved_game.read<int32_t>(weaponTime);
		saved_game.read<int32_t>(weaponChargeTime);
		saved_game.read<int32_t>(rechargeTime);
		saved_game.read<int32_t>(gravity);
		saved_game.read<int32_t>(leanofs);
		saved_game.read<int32_t>(friction);
		saved_game.read<int32_t>(speed);
		saved_game.read<int32_t>(delta_angles);
		saved_game.read<int32_t>(groundEntityNum);
		saved_game.read<int32_t>(legsAnim);
		saved_game.read<int32_t>(legsAnimTimer);
		saved_game.read<int32_t>(torsoAnim);
		saved_game.read<int32_t>(torsoAnimTimer);
		saved_game.read<int32_t>(movementDir);
		saved_game.read<int32_t>(eFlags);
		saved_game.read<int32_t>(eFlags2);
		saved_game.read<int32_t>(eventSequence);
		saved_game.read<int32_t>(events);
		saved_game.read<int32_t>(eventParms);
		saved_game.read<int32_t>(externalEvent);
		saved_game.read<int32_t>(externalEventParm);
		saved_game.read<int32_t>(externalEventTime);
		saved_game.read<int32_t>(clientNum);
		saved_game.read<int32_t>(weapon);
		saved_game.read<int32_t>(weaponstate);
		saved_game.read<int32_t>(batteryCharge);
		saved_game.read<float>(viewangles);
		saved_game.read<float>(legsYaw);
		saved_game.read<int32_t>(viewheight);
		saved_game.read<int32_t>(damageEvent);
		saved_game.read<int32_t>(damageYaw);
		saved_game.read<int32_t>(damagePitch);
		saved_game.read<int32_t>(damageCount);
		saved_game.read<int32_t>(stats);
		saved_game.read<int32_t>(persistant);
		saved_game.read<int32_t>(powerups);
		saved_game.read<int32_t>(ammo);
		saved_game.read<int32_t>(inventory);
		saved_game.read<int8_t>(security_key_message);
		saved_game.read<float>(serverViewOrg);
		saved_game.read<int32_t>(saberInFlight);
		saved_game.read<int32_t>(vehicleModel);

#ifdef JK2_MODE
		saved_game.read<int32_t>(saberActive);
		saved_game.read<int32_t>(viewEntity);
		saved_game.read<int32_t>(saberColor);
		saved_game.read<float>(saberLength);
		saved_game.read<float>(saberLengthMax);
		saved_game.read<int32_t>(forcePowersActive);
#else
		saved_game.read<int32_t>(viewEntity);
		saved_game.read<int32_t>(forcePowersActive);
#endif // JK2_MODE

		saved_game.read<int32_t>(useTime);
		saved_game.read<int32_t>(lastShotTime);
		saved_game.read<int32_t>(ping);
		saved_game.read<int32_t>(lastOnGround);
		saved_game.read<int32_t>(lastStationary);
		saved_game.read<int32_t>(weaponShotCount);

#ifndef JK2_MODE
		saved_game.read<>(saber);
		saved_game.read<int32_t>(dualSabers);
#endif // !JK2_MODE
		saved_game.read<int32_t>(muzzleOverheatTime);

		saved_game.read<int16_t>(saberMove);

#ifndef JK2_MODE
		saved_game.read<int16_t>(saberMoveNext);
#endif // !JK2_MODE

		saved_game.read<int16_t>(saberBounceMove);
		saved_game.read<int16_t>(saberBlocking);
		saved_game.read<int16_t>(saberBlocked);
		saved_game.read<int16_t>(leanStopDebounceTime);

#ifdef JK2_MODE
		saved_game.skip(2);
		saved_game.read<float>(saberLengthOld);
#endif // JK2_MODE

		saved_game.read<int32_t>(saberEntityNum);
		saved_game.read<float>(saberEntityDist);
		saved_game.read<int32_t>(saberThrowTime);
		saved_game.read<int32_t>(saberEntityState);
		saved_game.read<int32_t>(saberDamageDebounceTime);
		saved_game.read<int32_t>(saberHitWallSoundDebounceTime);
		saved_game.read<int32_t>(saberEventFlags);
		saved_game.read<int32_t>(saberBlockingTime);
		saved_game.read<int32_t>(saberManualBlockingTime);
		saved_game.read<int32_t>(saberAnimLevel);
		saved_game.read<int32_t>(saberAttackChainCount);
		saved_game.read<int32_t>(saberFatigueChainCount);
		saved_game.read<int32_t>(BlasterAttackChainCount);
		saved_game.read<int32_t>(saberLockTime);
		saved_game.read<int32_t>(saberLockEnemy);
		saved_game.read<int32_t>(saberLockHitIncrementTime);
		saved_game.read<int32_t>(saberLockHitCheckTime);

#ifndef JK2_MODE
		saved_game.read<int32_t>(saberStylesKnown);
#endif // !JK2_MODE

#ifdef JK2_MODE
		saved_game.read<int32_t>(saberModel);
#endif // JK2_MODE

		saved_game.read<int32_t>(forcePowersKnown);
		saved_game.read<int32_t>(forcePowerDuration);
		saved_game.read<int32_t>(forcePowerDebounce);
		saved_game.read<int32_t>(forcePower);
		saved_game.read<int32_t>(forcePowerMax);
		saved_game.read<int32_t>(forcePowerRegenDebounceTime);
		saved_game.read<int32_t>(BlockPointsRegenDebounceTime);

#ifndef JK2_MODE
		saved_game.read<int32_t>(forcePowerRegenRate);
		saved_game.read<int32_t>(BlockPointRegenRate);
		saved_game.read<int32_t>(forcePowerRegenAmount);
		saved_game.read<int32_t>(BlockPointRegenAmount);
#endif // !JK2_MODE

		saved_game.read<int32_t>(forcePowerLevel);
		saved_game.read<float>(forceJumpZStart);
		saved_game.read<float>(forceJumpCharge);
		saved_game.read<int32_t>(forceGripentity_num);
		saved_game.read<float>(forceGripOrg);

#ifndef JK2_MODE
		saved_game.read<int32_t>(forceDrainentity_num);
		saved_game.read<float>(forceDrainOrg);
#endif // !JK2_MODE

		saved_game.read<int32_t>(forceHealCount);

#ifndef JK2_MODE
		saved_game.read<int32_t>(forceAllowDeactivateTime);
		saved_game.read<int32_t>(forceRageDrainTime);
		saved_game.read<int32_t>(forceRageRecoveryTime);
		saved_game.read<int32_t>(forceDrainEntNum);
		saved_game.read<float>(forceDrainTime);
		saved_game.read<int32_t>(forcePowersForced);
		saved_game.read<int32_t>(pullAttackEntNum);
		saved_game.read<int32_t>(pullAttackTime);
		saved_game.read<int32_t>(lastKickedEntNum);
#endif // !JK2_MODE

		saved_game.read<int32_t>(taunting);
		saved_game.read<float>(jumpZStart);
		saved_game.read<float>(moveDir);
		saved_game.read<float>(waterheight);
		saved_game.read<int32_t>(waterHeightLevel);

#ifndef JK2_MODE
		saved_game.read<int32_t>(ikStatus);
		saved_game.read<int32_t>(heldClient);
		saved_game.read<int32_t>(heldByClient);
		saved_game.read<int32_t>(heldByBolt);
		saved_game.read<int32_t>(heldByBone);
		saved_game.read<int32_t>(vehTurnaroundIndex);
		saved_game.read<int32_t>(vehTurnaroundTime);
		saved_game.read<int32_t>(brokenLimbs);
		saved_game.read<int32_t>(electrifyTime);

		saved_game.read<int32_t>(stasisTime);
		saved_game.read<int32_t>(stasisJediTime);
		saved_game.read<int32_t>(darkStasisTime);
		saved_game.read<int32_t>(cloakFuel);
		saved_game.read<int32_t>(BarrierFuel);
		saved_game.read<int32_t>(blockPoints);
		saved_game.read<int32_t>(blockPointsMax);

		saved_game.read<int32_t>(hyperSpaceTime);
		saved_game.read<float>(hyperSpaceAngles);
		saved_game.read<int32_t>(m_iVehicleNum); // savegame v2
		saved_game.read<int32_t>(forceSpeedRecoveryTime);

		saved_game.read<int32_t>(PlayerEffectFlags); // PlayerEffectFlags

		saved_game.read<int32_t>(ManualBlockingFlags); //Blockingflag on OK

		saved_game.read<int32_t>(Manual_m_blockingTime); //m_blocking on
		saved_game.read<int32_t>(ManualBlockingTime); //Blocking 1
		saved_game.read<int32_t>(ManualblockStartTime); //Blocking 2
		saved_game.read<int32_t>(BoltblockStartTime); //Blocking 4

		saved_game.read<int32_t>(MeleeblockStartTime); //Melee Blocking 1
		saved_game.read<int32_t>(BoltstasisStartTime); //Blocking 6
		saved_game.read<int32_t>(MeleeblockLastStartTime); //Melee Blocking 1

		saved_game.read<int32_t>(DodgeStartTime); //Dodgeing 1
		saved_game.read<int32_t>(DodgeLastStartTime); //Dodgeing 2

		saved_game.read<int32_t>(damageTime);

		saved_game.read<int32_t>(genericenemyindex);

		saved_game.read<int32_t>(userInt1);
		saved_game.read<int32_t>(userInt2);
		saved_game.read<int32_t>(userInt3);
		saved_game.read<int32_t>(userFloat1);
		saved_game.read<int32_t>(userFloat2);
		saved_game.read<int32_t>(userFloat3);
		saved_game.read<int32_t>(userVec1);
		saved_game.read<int32_t>(userVec2);

		saved_game.read<int32_t>(respectingtime);
		saved_game.read<int32_t>(respectingstartTime);
		saved_game.read<int32_t>(respectinglaststartTime);

		saved_game.read<int32_t>(gesturingtime);
		saved_game.read<int32_t>(gesturingstartTime);
		saved_game.read<int32_t>(gesturinglaststartTime);

		saved_game.read<int32_t>(surrendertimeplayer);
		saved_game.read<int32_t>(surrenderstartTime);
		saved_game.read<int32_t>(surrenderlaststartTime);

		saved_game.read<int32_t>(dashstartTime);
		saved_game.read<int32_t>(dashlaststartTime);
		saved_game.read<int32_t>(Dash_Count);
		saved_game.read<int32_t>(Dash_NPC_Count);

		saved_game.read<int32_t>(kickstartTime);
		saved_game.read<int32_t>(kicklaststartTime);

		saved_game.read<int32_t>(grappletimeplayer);
		saved_game.read<int32_t>(grapplestartTime);
		saved_game.read<int32_t>(grapplelaststartTime);

		saved_game.read<int32_t>(communicatingflags);
		saved_game.read<int32_t>(jetpackFuel);
		saved_game.read<int32_t>(jetPackOn);
		saved_game.read<int32_t>(jetPackToggleTime);
		saved_game.read<int32_t>(jetPackDebRecharge);
		saved_game.read<int32_t>(jetPackDebReduce);
		saved_game.read<int32_t>(flamethrowerOn);
		saved_game.read<int32_t>(IsSprinting);
		saved_game.read<int32_t>(sprintFuel);
		saved_game.read<int32_t>(sprintkDebRecharge);
		saved_game.read<int32_t>(sprintDebReduce);
		saved_game.read<int32_t>(repulseChargeStart);
		saved_game.read<int32_t>(deadlySightLastChecked);
		saved_game.read<int32_t>(hookhasbeenfired);

		saved_game.read<int32_t>(hackingTime);
		saved_game.read<int32_t>(hackingBaseTime);
		saved_game.read<int32_t>(saberstuckinwalltimer);
		saved_game.read<int32_t>(weaponfiredelaytime);
		saved_game.read<int32_t>(IsAiming);
		saved_game.read<int32_t>(saberAttackSequence);
		saved_game.read<int32_t>(saberRiposteTime);
		saved_game.read<int32_t>(saberSmashTriggered);
		saved_game.read<int32_t>(SaberSmashStartTime);
		saved_game.read<int32_t>(SaberSmashLastStartTime);
		saved_game.read<int32_t>(Smash_Count);
		saved_game.read<int32_t>(weaponVariant); // weapon variant (2026-10-31)
#endif // !JK2_MODE
	}
}; // PlayerStateBase

using playerState_t = PlayerStateBase<saberInfo_t>;
//====================================================================

//
// usercmd_t->button bits, many of which are generated by the client system,
// so they aren't game/cgame only definitions
//
constexpr auto BUTTON_ATTACK = 1;
constexpr auto BUTTON_FORCE_LIGHTNING = 2; // displays talk balloon and disables actions;
constexpr auto BUTTON_USE_FORCE = 4;
constexpr auto BUTTON_FORCE_DRAIN = 8; // draining;
constexpr auto BUTTON_VEH_SPEED = 8; // used for some horrible vehicle hack... :);
constexpr auto BUTTON_WALKING = 16;
// walking can't just be infered from MOVE_RUN because a key pressed late in the frame will;
constexpr auto BUTTON_USE = 32; // the ol' use key returns!;
constexpr auto BUTTON_FORCEGRIP = 64; //;
constexpr auto BUTTON_ALT_ATTACK = 128;
constexpr auto BUTTON_FORCE_FOCUS = 256; // any key whatsoever;
//New  buttons
constexpr auto BUTTON_REPULSE = 512; //+button9;
constexpr auto BUTTON_FORCEGRASP = 1024; //+button10;
constexpr auto BUTTON_PRONEUP = 2048; //+button11;
constexpr auto BUTTON_GRAPPLE = 4096; //+button12;
constexpr auto BUTTON_KICK = 8192; //+button13;
constexpr auto BUTTON_BLOCK = 16384; //+button14;
constexpr auto BUTTON_DASH = 32768; //+button15;
constexpr auto BUTTON_16 = 65536;
constexpr auto BUTTON_17 = 131072;
constexpr auto BUTTON_18 = 262144;
constexpr auto BUTTON_19 = 524288;
constexpr auto BUTTON_20 = 1048576;

constexpr auto MOVE_RUN = 120; // if forwardmove or rightmove are >= MOVE_RUN,;
// then BUTTON_WALKING should be set

//Bitmasks for view locking
constexpr auto LOCK_RIGHT = 1;
constexpr auto LOCK_LEFT = 2;
constexpr auto LOCK_UP = 4;
constexpr auto LOCK_DOWN = 8;

//Bitmasks for move locking
constexpr auto LOCK_MOVERIGHT = 16;
constexpr auto LOCK_MOVELEFT = 32;
constexpr auto LOCK_MOVEFORWARD = 64;
constexpr auto LOCK_MOVEBACK = 128;
constexpr auto LOCK_MOVEUP = 256;
constexpr auto LOCK_MOVEDOWN = 512;

using genCmds_t = enum
{
	GENCMD_FORCE_HEAL = 1,
#else
	int			saberHolstered;

	int			forceAllowDeactivateTime;
	int			lastKickedEntNum;

	// zoom key
	int			zoomMode;		// 0 - not zoomed, 1 - disruptor weapon
	int			zoomTime;
	qboolean	zoomLocked;
	float		zoomFov;
	int			zoomLockTime;

	int			fallingToDeath;

	int			useDelay;

	qboolean	inAirAnim;

	vec3_t		lastHitLoc;

	int			heldByClient; //can only be a client index - this client should be holding onto my arm using IK stuff.
	int			heldClient;		//for IK, who I'm grabbing, if anyone

	int			ragAttach; //attach to ent while ragging

	int			iModelScale;

	int			brokenLimbs;

	//for looking at an entity's origin (NPCs and players)
	qboolean	hasLookTarget;
	int			lookTarget;

	int			customRGBA[4];

	int			standheight;
	int			crouchheight;

	//If non-0, this is the index of the vehicle a player/NPC is riding.
	int			m_iVehicleNum;

	//lovely hack for keeping vehicle orientation in sync with prediction
	vec3_t		vehOrientation;
	qboolean	vehBoarding;
	int			vehSurfaces;

	//vehicle turnaround stuff (need this in ps so it doesn't jerk too much in prediction)
	int			vehTurnaroundIndex;
	int			vehTurnaroundTime;

	//vehicle has weapons linked
	qboolean	vehWeaponsLinked;

	//when hyperspacing, you just go forward really fast for HYPERSPACE_TIME
	int			hyperSpaceTime;
	vec3_t		hyperSpaceAngles;

	//hacking when > time
	int			hackingTime;
	//actual hack amount - only for the proper percentage display when
	//drawing progress bar (is there a less bandwidth-eating way to do
	//this without a lot of hassle?)
	int			hackingBaseTime;

	int			viewEntity;		// For overriding player movement controls and vieworg

	//keeps track of jetpack fuel
	int			jetpackFuel;

	int			sprintFuel;

	//keeps track of cloak fuel
	int			cloakFuel;
	int			friction;

	//rww - spare values specifically for use by mod authors.
	//See psf_overrides.txt if you want to increase the send
	//amount of any of these above 1 bit.
	int			userInt1;
	int			userInt2;
	int			userInt3;
	float		userFloat1;
	float		userFloat2;
	float		userFloat3;
	vec3_t		userVec1;
	vec3_t		userVec2;

#ifdef _ONEBIT_COMBO
	int			deltaOneBits;
	int			deltaNumBits;
#endif

	bclass_t    botclass;
	bclass_t    nextbotclass;
	int		    ManualBlockingFlags; //Blockingflag on OK
	int			localAnimIndex; //index locally (game/cgame) to anim data for this skel
	int  		PlayerEffectFlags;

	int	        ManualMBlockingTime; //MBlocking on
	int	        ManualBlockingTime; //Blocking time 1 on
	int			ManualblockStartTime; //Blocking 2
	int			BoltblockStartTime; //Blocking 4

	int			MeleeblockStartTime; //Blocking 2
	int			MeleeblockLastStartTime; //Blocking 3

	int		    DodgeStartTime; //Blocking 2
	int		    DodgeLastStartTime; //Blocking 3

	int	    respectingtime;
	int	    respectingstartTime;
	int	    respectinglaststartTime;

	int	    gesturingtime;
	int	    gesturingstartTime;
	int	    gesturinglaststartTime;

	int	    surrendertimeplayer;
	int	    surrenderstartTime;
	int	    surrenderlaststartTime;

	int	    dashstartTime;
	int	    dashlaststartTime;
	int     Dash_Count;
	int     Dash_BOT_Count;

	int     kickstartTime;
	int     kicklaststartTime;

	int     cloakCharcgestartTime;
	int     cloakchargelaststartTime;

	int	    grappletimeplayer;
	int	    grapplestartTime;
	int	    grapplelaststartTime;

	int	    communicatingflags;
	int     frozenTime;
	int     botPendingStandTime;
	int     botPendingStyleTime;
	int     holocronExpireTime;      // when the holocron should pop out
	int     holocronGlobalCooldown;  // when the player can pick up another holocron
	int     saberDisarmProtectTime;
	int         npcKickBlockStartTime;
	qboolean IsSprinting;
	qboolean IsAiming;
	int			saberRiposteTime;
	vec3_t		mins;
	vec3_t		maxs;
	int		saberLastSmashTime;
	int		saberSmashTriggered;
	int     SaberSmashStartTime;
	int     SaberSmashLastStartTime;
	int     Smash_Count;
	int		weaponVariant; // weapon variant (2026-10-31, bg_weapons.h): 0 = the stock weapon, networked in 8 bits
} playerState_t;

typedef struct siegePers_s
{
	qboolean	beatingTime;
	int			lastTeam;
	int			lastTime;
} siegePers_t;

//====================================================================

//
// usercmd_t->button bits, many of which are generated by the client system,
// so they aren't game/cgame only definitions
//
#define	BUTTON_ATTACK			1
#define	BUTTON_TALK				2			// displays talk balloon and disables actions
#define	BUTTON_USE_HOLDABLE		4
#define	BUTTON_GESTURE			8
#define	BUTTON_WALKING			16
#define	BUTTON_USE				32
#define BUTTON_FORCEGRIP		64
#define BUTTON_ALT_ATTACK		128
#define	BUTTON_ANY				256
#define BUTTON_FORCEPOWER		512
#define BUTTON_FORCE_LIGHTNING	1024
#define BUTTON_FORCE_DRAIN		2048
//New  buttons
#define	BUTTON_GRAPPLE     		4096		//+button12
#define	BUTTON_KICK	            8192		//+button13
#define	BUTTON_BLOCK			16384		//+button14
#define	BUTTON_DASH 			32768       //+button15
#define	BUTTON_BOTUSE     		65536	    //+button16
#define	BUTTON_PRONEUP			131072      //+button17
#define	BUTTON_BOTSABERTHROW	262144      //+button18
#define	BUTTON_PRONEDOWN		524288      //+button19
#define	BUTTON_GLOAT			1048576     //+button20
#define	BUTTON_RESPECT			2097152     //+button21
#define	BUTTON_FLOURISH			4194304     //+button21
#define	BUTTON_THERMALTHROW		8388608		//+button22

#define	MOVE_RUN			120			// if forwardmove or rightmove are >= MOVE_RUN,
										// then BUTTON_WALKING should be set
//Bitmasks for view locking
#define	LOCK_RIGHT			1
#define	LOCK_LEFT			2
#define LOCK_UP				4
#define LOCK_DOWN			8
#define LOCK_MOVERIGHT		16
#define LOCK_MOVELEFT		32
#define LOCK_MOVEFORWARD	64
#define LOCK_MOVEBACK		128
#define LOCK_MOVEUP			256
#define LOCK_MOVEDOWN		512

#define	FLAG_FATIGUED		1
#define FLAG_DODGEROLL		2
#define FLAG_ATTACKFAKE		3
#define FLAG_SLOWBOUNCE		4
#define FLAG_OLDSLOWBOUNCE	5
#define FLAG_SABERLOCK_ATTACKER		6
#define FLAG_FLAMETHROWER	7
#define FLAG_PARRIED		8
#define FLAG_PREBLOCK		9
#define FLAG_BLOCKED		10
#define FLAG_BLOCKING       11
#define FLAG_BLOCKDRAINED   12
#define FLAG_FROZEN			13
#define FLAG_BLOCKEDBOUNCE	14
#define FLAG_WRISTBLASTER	15
#define FLAG_TIMEDBLOCK 	16
#define FLAG_DASHING    	17
#define FLAG_NPCBLOCKING 	18
#define FLAG_ATTACKFATIGUE 	19
#define FLAG_MBLOCKBOUNCE   20
#define FLAG_PERFECTBLOCK   21
#define FLAG_SLIGHTFATIGUE  22
#define FLAG_DOUBLEJUMPFLIP 23	// the double jump's flip is playing (twice as fast: PM_SaberStartTransAnim)
#define FLAG_DARKSTASIS		24	// frozen by Dark Stasis (with FLAG_FROZEN): drawn red
#define FLAG_TALKHINT		25	// the NPC / bot he faces can be talked to (pazaak / shop, g_pazaak.c): the use icon
#define FLAG_RIPOSTEREADY	26	// riposte window after a perfect parry (g_saberPerfectParry): the next attack is the riposte (2026-11-09)
#define FLAG_RIPOSTE		27	// the riposte swing is playing: 15% faster, can't be perfect-parried (PM_SetSaberMove, 2026-11-09)
#define FLAG_ICELOOK		28	// status looks (2026-11-16, JKG body overlays): frozen by the cryoban grenade / its cloud: ice
#define FLAG_CARBONITE		29	// frozen by a "hitfreeze" gun (the carbonite rifle): carbonite
#define FLAG_STUNLOOK		30	// stunned by a stun grenade: the blue stun glow
#define FLAG_RAGHELD		0	// (was 28, the same bit as FLAG_ICELOOK; 2026-12-11)	// a dead body held by Force Grip / Grasp (w_force.c DoGripCorpse): its ragdoll hangs and swings (cg_players.c, 2026-12-03)
#define FLAG_USEHINT		31	// the use key would do something here - a use trigger he stands in, a panel in reach (g_utils.c G_UseHint): the use icon (MD9 has 23, taken in SJE)

// Mission state flags use the otherwise-unused high bits of userInt1; userInt3 is fully allocated in this branch.
#define USERINT1_TRIGGERPUSHED	(1u << 30)
#define USERINT1_DOWNED		((int)0x80000000u)
#define USERINT1_KEEP		((int)(USERINT1_TRIGGERPUSHED | (unsigned)USERINT1_DOWNED))	// the bits a reset of the view locks keeps / a test for a view lock leaves out (2026-12-17)

#define DODGE_BOLTBLOCK			1	//standard DP cost to block a missile bolt
#define DODGE_BOWCASTERBLOCK	2
#define DODGE_TUSKENBLOCK	    3
#define DODGE_REPEATERBLOCK		1  //the cost of blocking repeater shots is lower since the repeater shoots much faster.

#define FATIGUE_JUMP			1
#define FATIGUE_SABERBLOCK		1
#define FATIGUE_BOLTBLOCK		1
#define FATIGUE_MELEE			2
#define FATIGUE_SABERATTACK		1
#define FATIGUE_BLOCKED		    1
#define FATIGUE_SABERTRANS		1
#define FATIGUE_BACKBLOCK		2
#define FATIGUE_DUALSABERTRANS	2
#define FATIGUE_BACKFLIP		3
#define FATIGUE_BACKFLIP_ATARU		-FATIGUE_JUMP + 1
#define FATIGUE_AUTOSABERDEFENSE 2
#define FATIGUE_SPECIALMOVE		2
#define FATIGUE_AUTOBOLTBLOCK	2
#define FATIGUEDTHRESHHOLD		.1
#define FATIGUE_KICKHIT			10
#define FATIGUE_CARTWHEEL		-FATIGUE_JUMP + 3
#define FATIGUE_CARTWHEEL_ATARU -FATIGUE_JUMP + 1
#define FATIGUE_GROUNDATTACK	3
#define FATIGUE_JUMPATTACK		-FATIGUE_JUMP + 4
#define FATIGUE_ATTACKFAKE		2
#define FATIGUE_DODGE   		45
#define FATIGUE_DODGEING   		40
#define FATIGUE_DODGEINGBOT   	70
#define WALKSPEED			1.75
#define FLAMETHROWER_FUELCOST 3
#define FORCE_LONGJUMP_POWER	20
#define FORCE_DEFLECT_PUSH  	10
#define FATIGUE_AUTOSABERBOLTBLOCK	1
#define FATIGUE_BLOCKPOINTDRAIN	5
#define FATIGUE_BP_ABSORB	    2

#define MISHAPLEVEL_OVERLOAD	    16
#define MISHAPLEVEL_MAX			    15
#define MISHAPLEVEL_FULL		    14
#define MISHAPLEVEL_THIRTEEN	    13
#define	MISHAPLEVEL_HUDFLASH        12
#define	MISHAPLEVEL_ELEVEN	        11
#define	MISHAPLEVEL_TEN             10
#define	MISHAPLEVEL_NINE 	        9
#define MISHAPLEVEL_HEAVY		    8
#define MISHAPLEVEL_SEVEN		    7
#define MISHAPLEVEL_SIX 		    6
#define MISHAPLEVEL_LIGHT		    5
#define MISHAPLEVEL_PAIN		    5
#define MISHAPLEVEL_FOUR		    4
#define MISHAPLEVEL_THREE		    3
#define MISHAPLEVEL_TWO   2
#define MISHAPLEVEL_MIN		        1
#define MISHAPLEVEL_NONE		    0

#define BLASTERMISHAPLEVEL_MAX		       16
#define BLASTERMISHAPLEVEL_FULL            15
#define BLASTERMISHAPLEVEL_FOURTEEN        14
#define BLASTERMISHAPLEVEL_OVERLOAD	       13
#define BLASTERMISHAPLEVEL_TWELVE          12
#define BLASTERMISHAPLEVEL_ELEVEN		   11
#define BLASTERMISHAPLEVEL_HEAVYER	       10
#define BLASTERMISHAPLEVEL_HALF 	       9
#define BLASTERMISHAPLEVEL_HEAVY	       8
#define BLASTERMISHAPLEVEL_MEDIUM	       7
#define BLASTERMISHAPLEVEL_LIGHT	       5
#define BLASTERMISHAPLEVEL_THREE           3
#define BLASTERMISHAPLEVEL_TWO             2
#define BLASTERMISHAPLEVEL_MIN		       1
#define BLASTERMISHAPLEVEL_NONE		       0

#define	BLOCK_POINTS_MAX            100
#define BLOCKPOINTS_FULL            90
#define BLOCKPOINTS_MISSILE         75
#define BLOCKPOINTS_KNOCKAWAY       65
#define BLOCKPOINTS_HALF            50
#define BLOCKPOINTS_FOURTY          40
#define BLOCKPOINTS_THIRTY          30
#define BLOCKPOINTS_TWENTYFIVE      25
#define BLOCKPOINTS_FATIGUE         20
#define BLOCKPOINTS_FIFTEEN         15
#define BLOCKPOINTS_TWELVE          12
#define BLOCKPOINTS_TEN             10
#define BLOCKPOINTS_WARNING         7
#define BLOCKPOINTS_FIVE            5
#define BLOCKPOINTS_DANGER          4
#define BLOCKPOINTS_THREE           3
#define BLOCKPOINTS_FAIL            2
#define	BLOCK_POINTS_MIN            1

#define DEFAULT_BLOCK_TIME_MAX_MILLISECONDS 300

#define BOTZIZE_TINY    	55
#define BOTZIZE_SMALLEST	65
#define BOTZIZE_SMALLER		75
#define BOTZIZE_SMALL		95
#define BOTZIZE_NORMAL		100
#define BOTZIZE_TALLISH		105
#define BOTZIZE_TALL		110
#define BOTZIZE_LARGE		120
#define BOTZIZE_LARGER		125
#define BOTZIZE_MASSIVE		130

#define BOBA_MISSILE_ROCKET 0
#define BOBA_MISSILE_LASER	1
#define BOBA_MISSILE_DART	2
#define BOBA_MISSILE_VIBROBLADE	3

#define MISHAP_MAXINACCURACY	7  //maximum possible offset angle for weapon accuracy.

#define SABER_KATA_ATTACK_POWER		75
#define SABER_ALT_ATTACK_POWER		50
#define SABER_ALT_ATTACK_POWER_LR	FATIGUE_CARTWHEEL
#define SABER_ALT_ATTACK_POWER_FB	25
#define SABER_ALT_ATTACK_POWER_LRA	FATIGUE_CARTWHEEL_ATARU

typedef enum
{
	GENCMD_SABERSWITCH = 1,
	GENCMD_ENGAGE_DUEL,

	GENCMD_FORCE_HEAL,
#endif
	GENCMD_FORCE_SPEED,
	GENCMD_FORCE_THROW,
	GENCMD_FORCE_PULL,
	GENCMD_FORCE_DISTRACT,
#ifdef SP_GAME
	GENCMD_FORCE_GRIP,
	GENCMD_FORCE_LIGHTNING,
#endif
	GENCMD_FORCE_RAGE,
	GENCMD_FORCE_PROTECT,
	GENCMD_FORCE_ABSORB,
#ifdef SP_GAME
	GENCMD_FORCE_DRAIN,
	GENCMD_FORCE_SEEING,
	GENCMD_FORCE_STASIS,
	GENCMD_FORCE_DESTRUCTION,
	GENCMD_FORCE_GRASP,
	GENCMD_FORCE_REPULSE,
	GENCMD_FORCE_LIGHTNING_STRIKE,
	GENCMD_FORCE_BLAST,
	GENCMD_FORCE_FEAR,
	GENCMD_FORCE_DEADLYSIGHT,
	GENCMD_FORCE_INSANITY,
	GENCMD_FORCE_BLINDING,
#else
	GENCMD_FORCE_HEALOTHER,
	GENCMD_FORCE_FORCEPOWEROTHER,
	GENCMD_FORCE_SEEING,

	GENCMD_USE_SEEKER,                  //HI_SEEKER
	GENCMD_USE_SHIELD,                  //HI_SHIELD
	GENCMD_USE_MEDPAC,                  //HI_MEDPAC
	GENCMD_USE_MEDPAC_BIG,              //HI_MEDPAC_BIG
	GENCMD_USE_ELECTROBINOCULARS,       //HI_BINOCULARS
	GENCMD_USE_SENTRY,                  //HI_SENTRY_GUN
	GENCMD_USE_JETPACK,                 //HI_JETPACK

	GENCMD_USE_HEALTHDISP,              //HI_HEALTHDISP
	GENCMD_USE_AMMODISP,                //HI_AMMODISP
	GENCMD_USE_EWEB,                    //HI_EWEB
	GENCMD_USE_CLOAK,                   //HI_CLOAK

	GENCMD_FLAMETHROWER,                //HI_FLAMETHROWER
	GENCMD_USE_SWOOP,                   //HI_SWOOP
	GENCMD_USE_DECCA,                   //HI_DROIDEKA
	GENCMD_USE_SPHERESHIELD,            //HI_SPHERESHIELD

	GENCMD_USE_GRAPPLE,                 //HI_GRAPPLE

	GENCMD_SABERATTACKCYCLE,

	GENCMD_TAUNT,
	GENCMD_BOW,
	GENCMD_MEDITATE,
	GENCMD_FLOURISH,
	GENCMD_GLOAT,
	GENCMD_SURRENDER,
#endif
	GENCMD_FORCE_DARK_STASIS, // the force_darkstasis key (2026-10-27)
#ifdef SP_GAME
	GENCMD_FORCE_PROJECTION,
};

// usercmd_t is sent to the server each client frame
// !!!!!!!!!! LOADSAVE-affecting structure !!!!!!!!!!
using usercmd_t = struct usercmd_s
{
	int serverTime;
	int buttons;
	int oldbuttons;
	byte weapon;
	int angles[3];
#else
	GENCMD_FORCE_PROJECTION // the force_projection key (2026-11-09)
} genCmds_t;

// usercmd_t is sent to the server each client frame
typedef struct usercmd_s {
	int				serverTime;
	int				angles[3];
	int 			buttons;
	byte			weapon;           // weapon
	byte			forcesel;
	byte			invensel;
#endif
	byte generic_cmd;
	signed char forwardmove, rightmove, upmove;

#ifdef SP_GAME
	void sg_export(
		ojk::SavedGameHelper& saved_game) const
	{
		saved_game.write<int32_t>(serverTime);
		saved_game.write<int32_t>(buttons);
		saved_game.write<int32_t>(oldbuttons);
		saved_game.write<uint8_t>(weapon);
		saved_game.skip(3);
		saved_game.write<int32_t>(angles);
		saved_game.write<uint8_t>(generic_cmd);
		saved_game.write<int8_t>(forwardmove);
		saved_game.write<int8_t>(rightmove);
		saved_game.write<int8_t>(upmove);
	}

	void sg_import(
		ojk::SavedGameHelper& saved_game)
	{
		saved_game.read<int32_t>(serverTime);
		saved_game.read<int32_t>(buttons);
		saved_game.read<int32_t>(oldbuttons);
		saved_game.read<uint8_t>(weapon);
		saved_game.skip(3);
		saved_game.read<int32_t>(angles);
		saved_game.read<uint8_t>(generic_cmd);
		saved_game.read<int8_t>(forwardmove);
		saved_game.read<int8_t>(rightmove);
		saved_game.read<int8_t>(upmove);
	}
};

//===================================================================

// if entityState->solid == SOLID_BMODEL, modelindex is an inline model number
constexpr auto SOLID_BMODEL = 0xffffff;

using trType_t = enum
{
#else
} usercmd_t;

//===================================================================

//rww - unsightly hack to allow us to make an FX call that takes a horrible amount of args
typedef struct addpolyArgStruct_s {
	vec3_t				p[4];
	vec2_t				ev[4];
	int					numVerts;
	vec3_t				vel;
	vec3_t				accel;
	float				alpha1;
	float				alpha2;
	float				alphaParm;
	vec3_t				rgb1;
	vec3_t				rgb2;
	float				rgbParm;
	vec3_t				rotationDelta;
	float				bounce;
	int					motionDelay;
	int					killTime;
	qhandle_t			shader;
	int					flags;
} addpolyArgStruct_t;

typedef struct addbezierArgStruct_s {
	vec3_t start;
	vec3_t end;
	vec3_t control1;
	vec3_t control1Vel;
	vec3_t control2;
	vec3_t control2Vel;
	float size1;
	float size2;
	float sizeParm;
	float alpha1;
	float alpha2;
	float alphaParm;
	vec3_t sRGB;
	vec3_t eRGB;
	float rgbParm;
	int killTime;
	qhandle_t shader;
	int flags;
} addbezierArgStruct_t;

typedef struct addspriteArgStruct_s
{
	vec3_t origin;
	vec3_t vel;
	vec3_t accel;
	float scale;
	float dscale;
	float sAlpha;
	float eAlpha;
	float rotation;
	float bounce;
	int life;
	qhandle_t shader;
	int flags;
} addspriteArgStruct_t;

typedef struct effectTrailVertStruct_s {
	vec3_t	origin;

	// very specifc case, we can modulate the color and the alpha
	vec3_t	rgb;
	vec3_t	destrgb;
	vec3_t	curRGB;

	float	alpha;
	float	destAlpha;
	float	curAlpha;

	// this is a very specific case thing...allow interpolating the st coords so we can map the texture
	//	properly as this segement progresses through it's life
	float	ST[2];
	float	destST[2];
	float	curST[2];
} effectTrailVertStruct_t;

typedef struct effectTrailArgStruct_s {
	effectTrailVertStruct_t		mVerts[4];
	qhandle_t					mShader;
	int							mSetFlags;
	int							mKillTime;
} effectTrailArgStruct_t;

typedef struct addElectricityArgStruct_s {
	vec3_t start;
	vec3_t end;
	float size1;
	float size2;
	float sizeParm;
	float alpha1;
	float alpha2;
	float alphaParm;
	vec3_t sRGB;
	vec3_t eRGB;
	float rgbParm;
	float chaos;
	int killTime;
	qhandle_t shader;
	int flags;
} addElectricityArgStruct_t;

// if entityState->solid == SOLID_BMODEL, modelIndex is an inline model number
#define	SOLID_BMODEL	0xffffff

typedef enum {
#endif
	// !!!!!!!!!!! LOADSAVE-affecting struct !!!!!!!!!!
	TR_STATIONARY,
	TR_INTERPOLATE,				// non-parametric, but interpolate between snapshots
	// non-parametric, but interpolate between snapshots
	TR_LINEAR,
	TR_LINEAR_STOP,
	TR_NONLINEAR_STOP,
	TR_SINE,					// value = base + sin( time / duration ) * delta
#ifdef SP_GAME
	// value = base + sin( time / duration ) * delta
	TR_GRAVITY
};

using trajectory_t = struct
{
#else
	TR_GRAVITY
} trType_t;

typedef struct trajectory_s {
#endif
	// !!!!!!!!!!! LOADSAVE-affecting struct !!!!!!!!!!
	trType_t trType;
	int trTime;
	int trDuration; // if non 0, trTime + trDuration = stop time
	vec3_t trBase;
	vec3_t trDelta; // velocity, etc

#ifdef SP_GAME
	void sg_export(
		ojk::SavedGameHelper& saved_game) const
	{
		saved_game.write<int32_t>(trType);
		saved_game.write<int32_t>(trTime);
		saved_game.write<int32_t>(trDuration);
		saved_game.write<float>(trBase);
		saved_game.write<float>(trDelta);
	}

	void sg_import(
		ojk::SavedGameHelper& saved_game)
	{
		saved_game.read<int32_t>(trType);
		saved_game.read<int32_t>(trTime);
		saved_game.read<int32_t>(trDuration);
		saved_game.read<float>(trBase);
		saved_game.read<float>(trDelta);
	}
};

// entityState_t is the information conveyed from the server
// in an update message about entities that the client will
// need to render in some way
// Different eTypes may use the information in different ways
// The messages are delta compressed, so it doesn't really matter if
// the structure size is fairly large

using entityState_t = struct entityState_s
{
#else
} trajectory_t;

// entityState_t is the information conveyed from the server
// in an update message about entities that the client will
// need to render in some way
// Different eTypes may use the information in different ways
// The messages are delta compressed, so it doesn't really matter if
// the structure size is fairly large
typedef struct entityState_s {
#endif
	// !!!!!!!!!!! LOADSAVE-affecting struct !!!!!!!!!!!!!
	int number; // entity index
	int eType; // entityType_t
	int eFlags;
	int		eFlags2;		// EF2_??? used much less frequently

	trajectory_t pos; // for calculating position
	trajectory_t apos; // for calculating angles

	int time;
	int time2;

	vec3_t origin;
	vec3_t origin2;

	vec3_t angles;
	vec3_t angles2;

#ifndef SP_GAME
	//rww - these were originally because we shared g2 info client and server side. Now they
	//just get used as generic values everywhere.
	int		bolt1;
	int		bolt2;

	//rww - this is necessary for determining player visibility during a jedi mindtrick
	int		trickedentindex; //0-15
	int		trickedentindex2; //16-32
	int		trickedentindex3; //33-48
	int		trickedentindex4; //49-64

	float	speed;

	int		fireflag;

	int		genericenemyindex;

	int		activeForcePass;

	int		emplacedOwner;
#endif

	int otherEntityNum; // shotgun sources, etc
	int otherentityNum2;

	int groundEntityNum; // -1 = in air

	int constantLight; // r + (g<<8) + (b<<16) + (intensity<<24)
	int loopSound; // constantly loop this sound

#ifdef SP_GAME
	int modelindex;
	int modelindex2;
	int modelindex3;
#else
	qboolean	loopIsSoundset; //qtrue if the loopSound index is actually a soundset index

	int		soundSetIndex;

	int		modelGhoul2;
	int		g2radius;
	int		modelIndex;
	int		model_index2;
#endif
	int clientNum; // 0 to (MAX_CLIENTS - 1), for players and corpses
	int frame;

#ifdef SP_GAME
	int NPC_class; //we need to see what it is on the client for a few effects.
#else
	qboolean	saberInFlight;
	int			saberEntityNum;
	int			saberMove;
	int			forcePowersActive;
	int			saberHolstered;//sent in only only 2 bits - should be 0, 1 or 2

	qboolean	isJediMaster;

	qboolean	isPortalEnt; //this needs to be seperate for all entities I guess, which is why I couldn't reuse another value.
#endif

	int solid; // for client side prediction, gi.linkentity sets this properly

	int event; // impulse events -- muzzle flashes, footsteps, etc
	int eventParm;

#ifndef SP_GAME
	// so crosshair knows what it's looking at
	int			owner;
	int			teamowner;
	qboolean	shouldtarget;
#endif

	// for players
	int powerups; // bit flags
	int weapon; // determines weapon and flash model, etc
	int legsAnim; //
#ifdef SP_GAME
	int legsAnimTimer; // don't change low priority animations on legs until this runs out
	int torsoAnim; //
	int torsoAnimTimer; // don't change low priority animations on torso until this runs out

	int scale; //Scale players

	//FIXME: why did IMMERSION dupe these 2 fields here?  There's no reason for this!!!
	qboolean saberInFlight;
	qboolean saberActive;
	int vehicleModel; // For overriding your playermodel with a drivable vehicle

#ifndef JK2_MODE
	//int		vehicleIndex;		// What kind of vehicle you're driving
	vec3_t vehicleAngles; //
	int vehicleArmor; // current armor of your vehicle (explodes if drops to 0)
	// 0 if not in a vehicle, otherwise the client number.
	int m_iVehicleNum;
	int hyperSpaceTime;
	vec3_t hyperSpaceAngles;
#endif // !JK2_MODE

	/*
	Ghoul2 Insert Start
	*/
	vec3_t modelScale; // used to scale models in any axis
	int radius;
	// used for culling all the ghoul models attached to this ent NOTE - this is automatically scaled by Ghoul2 if/when you scale the model. This is a 100% size value
	int boltInfo;
#else
	int		torsoAnim;

	qboolean	legsFlip; //set to opposite when the same anim needs restarting, sent over in only 1 bit. Cleaner and makes porting easier than having that god forsaken ANIM_TOGGLEBIT.
	qboolean	torsoFlip;

	int		forceFrame;		//if non-zero, force the anim frame

	int		generic1;

	int		heldByClient; //can only be a client index - this client should be holding onto my arm using IK stuff.

	int		ragAttach; //attach to ent while ragging

	int		iModelScale; //rww - transfer a percentage of the normal scale in a single int instead of 3 x-y-z scale values

	int		brokenLimbs;

	int		boltToPlayer; //set to index of a real client+1 to bolt the ent to that client. Must be a real client, NOT an NPC.

	//for looking at an entity's origin (NPCs and players)
	qboolean	hasLookTarget;
	int			lookTarget;

	int			customRGBA[4];

	//I didn't want to do this, but I.. have no choice. However, we aren't setting this for all ents or anything,
	//only ones we want health knowledge about on cgame (like siege objective breakables) -rww
	int			health;
	int			maxhealth; //so I know how to draw the stupid health bar

	//NPC-SPECIFIC FIELDS
	//------------------------------------------------------------
	int		npcSaber1;
	int		npcSaber2;

	//index values for each type of sound, gets the folder the sounds
	//are in. I wish there were a better way to do this,
	int		csSounds_Std;
	int		csSounds_Combat;
	int		csSounds_Extra;
	int		csSounds_Jedi;
	int		csSounds_Custom;

	int		surfacesOn; //a bitflag of corresponding surfaces from a lookup table. These surfaces will be forced on.
	int		surfacesOff; //same as above, but forced off instead.

	//Allow up to 4 PCJ lookup values to be stored here.
	//The resolve to configstrings which contain the name of the
	//desired bone.
	int		boneIndex1;
	int		boneIndex2;
	int		boneIndex3;
	int		boneIndex4;

	//packed with x, y, z orientations for bone angles
	int		boneOrient;

	//I.. feel bad for doing this, but NPCs really just need to
	//be able to control this sort of thing from the server sometimes.
	//At least it's at the end so this stuff is never going to get sent
	//over for anything that isn't an NPC.
	vec3_t	boneAngles1; //angles of boneIndex1
	vec3_t	boneAngles2; //angles of boneIndex2
	vec3_t	boneAngles3; //angles of boneIndex3
	vec3_t	boneAngles4; //angles of boneIndex4

	int		NPC_class; //we need to see what it is on the client for a few effects.

	//If non-0, this is the index of the vehicle a player/NPC is riding.
	int		m_iVehicleNum;
#endif
	// info used for bolting entities to Ghoul2 models - NOT used for bolting ghoul2 models to themselves, more for stuff like bolting effects to ghoul2 models
	/*
	Ghoul2 Insert End
	*/

	//rww - spare values specifically for use by mod authors.
	//See netf_overrides.txt if you want to increase the send
	//amount of any of these above 1 bit.
	int userInt1;
	int userInt2;
	int userInt3;
	float userFloat1;
	float userFloat2;
	float userFloat3;
	vec3_t userVec1;
	vec3_t userVec2;

#ifdef SP_GAME
	int radarIcon;

	int generic1;

	int saberMove;

	int genericenemyindex;

	float speed;

	int PlayerEffectFlags; // PlayerEffectFlags
#else
	int    botclass;//we need to see what it is on the client for a few effects.
	int    nextbotclass;//we need to see what it is on the client for a few effects.
#endif

	int ManualBlockingFlags; //Blockingflag on OK

#ifdef SP_GAME
	int Manual_m_blockingTime; //m_blocking on
	int ManualBlockingTime; //Blocking 1
	int ManualblockStartTime; //Blocking 2
#else
	int    PlayerEffectFlags;
	int    blockPoints;
	int    blockPointsMax;
	int	   forceSpeedRecoveryTime;
	int	   ManualMBlockingTime;//MBlocking on
	int	   ManualblockStartTime; //Blocking 2
	int	   ManualBlockingTime; //Blocking time 1 on
#endif
	int BoltblockStartTime; //Blocking 4

	int MeleeblockStartTime; //Melee Blocking 1
#ifdef SP_GAME
	int BoltstasisStartTime; //Blocking 6
#endif
	int MeleeblockLastStartTime; //Melee Blocking 2

	int DodgeStartTime; //Dodgeing 1
	int DodgeLastStartTime; //Dodgeing 2

#ifdef SP_GAME
	int cloakFuel;
	int stasisTime;
	int stasisJediTime;
	int darkStasisTime;
	int forceSpeedRecoveryTime;
#endif

	int respectingtime;
	int respectingstartTime;
	int respectinglaststartTime;

	int gesturingtime;
	int gesturingstartTime;
	int gesturinglaststartTime;

	int surrendertimeplayer;
	int surrenderstartTime;
	int surrenderlaststartTime;

	int dashstartTime;
	int dashlaststartTime;
	int Dash_Count;
#ifdef SP_GAME
	int Dash_NPC_Count;

	int kickstartTime;
	int kicklaststartTime;
#else
	int     Dash_BOT_Count;

	int     kickstartTime;
	int     kicklaststartTime;

	int     cloakCharcgestartTime;
	int     cloakchargelaststartTime;
#endif

	int grappletimeplayer;
	int grapplestartTime;
	int grapplelaststartTime;

	int communicatingflags;

#ifdef SP_GAME
	//hacking when > time
	int			hackingTime;
	//actual hack amount - only for the proper percentage display when
	//drawing progress bar (is there a less bandwidth-eating way to do
	//this without a lot of hassle?)
	int			hackingBaseTime;
#else
	int     frozenTime;
	int		modelindex;		// model used
	int     weaponfiredelaytime;
	int     reloadTime;
#endif

	int SaberSmashStartTime;
	int SaberSmashLastStartTime;
	int Smash_Count;
	int weaponVariant; // weapon variant (2026-10-31, weapons.h): 0 = the stock weapon; NPCs from ps, missiles from the shooter

#ifdef SP_GAME
#ifndef JK2_MODE
	qboolean isPortalEnt;
#endif // !JK2_MODE

	void sg_export(
		ojk::SavedGameHelper& saved_game) const
	{
		saved_game.write<int32_t>(number);
		saved_game.write<int32_t>(eType);
		saved_game.write<int32_t>(eFlags);
		saved_game.write<int32_t>(eFlags2);
		saved_game.write<>(pos);
		saved_game.write<>(apos);
		saved_game.write<int32_t>(time);
		saved_game.write<int32_t>(time2);
		saved_game.write<float>(origin);
		saved_game.write<float>(origin2);
		saved_game.write<float>(angles);
		saved_game.write<float>(angles2);
		saved_game.write<int32_t>(otherEntityNum);
		saved_game.write<int32_t>(otherentityNum2);
		saved_game.write<int32_t>(groundEntityNum);
		saved_game.write<int32_t>(constantLight);
		saved_game.write<int32_t>(loopSound);
		saved_game.write<int32_t>(modelindex);
		saved_game.write<int32_t>(modelindex2);
		saved_game.write<int32_t>(modelindex3);
		saved_game.write<int32_t>(clientNum);
		saved_game.write<int32_t>(frame);
		saved_game.write<int32_t>(solid);
		saved_game.write<int32_t>(event);
		saved_game.write<int32_t>(eventParm);
		saved_game.write<int32_t>(powerups);
		saved_game.write<int32_t>(weapon);
		saved_game.write<int32_t>(legsAnim);
		saved_game.write<int32_t>(legsAnimTimer);
		saved_game.write<int32_t>(torsoAnim);
		saved_game.write<int32_t>(torsoAnimTimer);
		saved_game.write<int32_t>(scale);
		saved_game.write<int32_t>(saberInFlight);
		saved_game.write<int32_t>(saberActive);
		saved_game.write<int32_t>(vehicleModel);

#ifndef JK2_MODE
		saved_game.write<float>(vehicleAngles);
		saved_game.write<int32_t>(vehicleArmor);
		saved_game.write<int32_t>(m_iVehicleNum);
#endif // !JK2_MODE

		saved_game.write<float>(modelScale);
		saved_game.write<int32_t>(radius);
		saved_game.write<int32_t>(boltInfo);

#ifndef JK2_MODE
		saved_game.write<int32_t>(isPortalEnt);
		saved_game.write<int32_t>(radarIcon);

		saved_game.write<int32_t>(stasisTime);
		saved_game.write<int32_t>(stasisJediTime);
		saved_game.write<int32_t>(darkStasisTime);
		saved_game.write<int32_t>(cloakFuel);

		saved_game.write<int32_t>(hyperSpaceTime);
		saved_game.write<float>(hyperSpaceAngles);

		saved_game.write<int32_t>(speed);

		saved_game.write<int32_t>(PlayerEffectFlags); // PlayerEffectFlags

		saved_game.write<int32_t>(ManualBlockingFlags); //Blockingflag on OK

		saved_game.write<int32_t>(Manual_m_blockingTime); //m_blocking on
		saved_game.write<int32_t>(ManualBlockingTime); //Blocking 1
		saved_game.write<int32_t>(ManualblockStartTime); //Blocking 2
		saved_game.write<int32_t>(BoltblockStartTime); //Blocking 4

		saved_game.write<int32_t>(MeleeblockStartTime); //Melee Blocking 1
		saved_game.write<int32_t>(BoltstasisStartTime); //Blocking 6
		saved_game.write<int32_t>(MeleeblockLastStartTime); //Melee Blocking 1

		saved_game.write<int32_t>(DodgeStartTime); //Dodgeing 1
		saved_game.write<int32_t>(DodgeLastStartTime); //Dodgeing 2

		saved_game.write<int32_t>(forceSpeedRecoveryTime);
		saved_game.write<int32_t>(genericenemyindex);

		saved_game.write<int32_t>(userInt1);
		saved_game.write<int32_t>(userInt2);
		saved_game.write<int32_t>(userInt3);
		saved_game.write<int32_t>(userFloat1);
		saved_game.write<int32_t>(userFloat2);
		saved_game.write<int32_t>(userFloat3);
		// a crate's box as it lies (g_things.cpp): the floats' own bits - before, whole numbers (23.7 was 23); the reading
		// below takes either
		for (const float f : userVec1)
		{
			int32_t bits;
			memcpy(&bits, &f, sizeof bits);
			saved_game.write<int32_t>(bits);
		}
		for (const float f : userVec2)
		{
			int32_t bits;
			memcpy(&bits, &f, sizeof bits);
			saved_game.write<int32_t>(bits);
		}

		saved_game.write<int32_t>(respectingtime);
		saved_game.write<int32_t>(respectingstartTime);
		saved_game.write<int32_t>(respectinglaststartTime);

		saved_game.write<int32_t>(gesturingtime);
		saved_game.write<int32_t>(gesturingstartTime);
		saved_game.write<int32_t>(gesturinglaststartTime);

		saved_game.write<int32_t>(surrendertimeplayer);
		saved_game.write<int32_t>(surrenderstartTime);
		saved_game.write<int32_t>(surrenderlaststartTime);

		saved_game.write<int32_t>(dashstartTime);
		saved_game.write<int32_t>(dashlaststartTime);
		saved_game.write<int32_t>(Dash_Count);
		saved_game.write<int32_t>(Dash_NPC_Count);

		saved_game.write<int32_t>(kickstartTime);
		saved_game.write<int32_t>(kicklaststartTime);

		saved_game.write<int32_t>(grappletimeplayer);
		saved_game.write<int32_t>(grapplestartTime);
		saved_game.write<int32_t>(grapplelaststartTime);

		saved_game.write<int32_t>(communicatingflags);

		saved_game.write<int32_t>(hackingTime);
		saved_game.write<int32_t>(hackingBaseTime);

		saved_game.write<int32_t>(SaberSmashStartTime);
		saved_game.write<int32_t>(SaberSmashLastStartTime);
		saved_game.write<int32_t>(Smash_Count);
		saved_game.write<int32_t>(weaponVariant); // weapon variant (2026-10-31)
#endif // !JK2_MODE
	}

	void sg_import(
		ojk::SavedGameHelper& saved_game)
	{
		saved_game.read<int32_t>(number);
		saved_game.read<int32_t>(eType);
		saved_game.read<int32_t>(eFlags);
		saved_game.read<int32_t>(eFlags2);
		saved_game.read<>(pos);
		saved_game.read<>(apos);
		saved_game.read<int32_t>(time);
		saved_game.read<int32_t>(time2);
		saved_game.read<float>(origin);
		saved_game.read<float>(origin2);
		saved_game.read<float>(angles);
		saved_game.read<float>(angles2);
		saved_game.read<int32_t>(otherEntityNum);
		saved_game.read<int32_t>(otherentityNum2);
		saved_game.read<int32_t>(groundEntityNum);
		saved_game.read<int32_t>(constantLight);
		saved_game.read<int32_t>(loopSound);
		saved_game.read<int32_t>(modelindex);
		saved_game.read<int32_t>(modelindex2);
		saved_game.read<int32_t>(modelindex3);
		saved_game.read<int32_t>(clientNum);
		saved_game.read<int32_t>(frame);
		saved_game.read<int32_t>(solid);
		saved_game.read<int32_t>(event);
		saved_game.read<int32_t>(eventParm);
		saved_game.read<int32_t>(powerups);
		saved_game.read<int32_t>(weapon);
		saved_game.read<int32_t>(legsAnim);
		saved_game.read<int32_t>(legsAnimTimer);
		saved_game.read<int32_t>(torsoAnim);
		saved_game.read<int32_t>(torsoAnimTimer);
		saved_game.read<int32_t>(scale);
		saved_game.read<int32_t>(saberInFlight);
		saved_game.read<int32_t>(saberActive);
		saved_game.read<int32_t>(vehicleModel);

#ifndef JK2_MODE
		saved_game.read<float>(vehicleAngles);
		saved_game.read<int32_t>(vehicleArmor);
		saved_game.read<int32_t>(m_iVehicleNum);
#endif // !JK2_MODE

		saved_game.read<float>(modelScale);
		saved_game.read<int32_t>(radius);
		saved_game.read<int32_t>(boltInfo);

#ifndef JK2_MODE
		saved_game.read<int32_t>(isPortalEnt);
		saved_game.read<int32_t>(radarIcon);

		saved_game.read<int32_t>(stasisTime);
		saved_game.read<int32_t>(stasisJediTime);
		saved_game.read<int32_t>(darkStasisTime);
		saved_game.read<int32_t>(cloakFuel);

		saved_game.read<int32_t>(hyperSpaceTime);
		saved_game.read<float>(hyperSpaceAngles);

		saved_game.read<int32_t>(speed);

		saved_game.read<int32_t>(PlayerEffectFlags); // PlayerEffectFlags

		saved_game.read<int32_t>(ManualBlockingFlags); //Blockingflag on OK

		saved_game.read<int32_t>(Manual_m_blockingTime); //m_blocking on
		saved_game.read<int32_t>(ManualBlockingTime); //Blocking 1
		saved_game.read<int32_t>(ManualblockStartTime); //Blocking 2
		saved_game.read<int32_t>(BoltblockStartTime); //Blocking 4

		saved_game.read<int32_t>(MeleeblockStartTime); //Melee Blocking 1
		saved_game.read<int32_t>(BoltstasisStartTime); //Blocking 6
		saved_game.read<int32_t>(MeleeblockLastStartTime); //Melee Blocking 1

		saved_game.read<int32_t>(DodgeStartTime); //Dodgeing 1
		saved_game.read<int32_t>(DodgeLastStartTime); //Dodgeing 2

		saved_game.read<int32_t>(forceSpeedRecoveryTime);
		saved_game.read<int32_t>(genericenemyindex);

		saved_game.read<int32_t>(userInt1);
		saved_game.read<int32_t>(userInt2);
		saved_game.read<int32_t>(userInt3);
		saved_game.read<int32_t>(userFloat1);
		saved_game.read<int32_t>(userFloat2);
		saved_game.read<int32_t>(userFloat3);
		// (see sg_export: a float's bits; an older save's whole number has no exponent there - a small one - or all of it - a
		// negative one: never a float written so)
		for (float& f : userVec1)
		{
			int32_t bits = 0;
			saved_game.read<int32_t>(bits);
			f = sg_float_or_whole(bits);
		}
		for (float& f : userVec2)
		{
			int32_t bits = 0;
			saved_game.read<int32_t>(bits);
			f = sg_float_or_whole(bits);
		}

		saved_game.read<int32_t>(respectingtime);
		saved_game.read<int32_t>(respectingstartTime);
		saved_game.read<int32_t>(respectinglaststartTime);

		saved_game.read<int32_t>(gesturingtime);
		saved_game.read<int32_t>(gesturingstartTime);
		saved_game.read<int32_t>(gesturinglaststartTime);

		saved_game.read<int32_t>(surrendertimeplayer);
		saved_game.read<int32_t>(surrenderstartTime);
		saved_game.read<int32_t>(surrenderlaststartTime);

		saved_game.read<int32_t>(dashstartTime);
		saved_game.read<int32_t>(dashlaststartTime);
		saved_game.read<int32_t>(Dash_Count);
		saved_game.read<int32_t>(Dash_NPC_Count);

		saved_game.read<int32_t>(kickstartTime);
		saved_game.read<int32_t>(kicklaststartTime);

		saved_game.read<int32_t>(grappletimeplayer);
		saved_game.read<int32_t>(grapplestartTime);
		saved_game.read<int32_t>(grapplelaststartTime);

		saved_game.read<int32_t>(communicatingflags);

		saved_game.read<int32_t>(hackingTime);
		saved_game.read<int32_t>(hackingBaseTime);

		saved_game.read<int32_t>(SaberSmashStartTime);
		saved_game.read<int32_t>(SaberSmashLastStartTime);
		saved_game.read<int32_t>(Smash_Count);
		saved_game.read<int32_t>(weaponVariant); // weapon variant (2026-10-31)
#endif // !JK2_MODE
	}
};

using connstate_t = enum
{
#else
} entityState_t;//any additions here must also be added to entityStateFields in msg.cpp and netf_overrides.txt in ext-data/ mp

typedef enum {
#endif
	CA_UNINITIALIZED,
	CA_DISCONNECTED, 	// not talking to a server
#ifndef SP_GAME
	CA_AUTHORIZING,		// not used any more, was checking cd key
#endif
	// not talking to a server
	CA_CONNECTING,		// sending request packets to the server
	// sending request packets to the server
	CA_CHALLENGING,		// sending challenge packets to the server
	// sending challenge packets to the server
	CA_CONNECTED,		// netchan_t established, getting gamestate
	// netchan_t established, getting gamestate
	CA_LOADING,			// only during cgame initialization, never during main loop
	// only during cgame initialization, never during main loop
	CA_PRIMED,			// got gamestate, waiting for first frame
	// got gamestate, waiting for first frame
	CA_ACTIVE,			// game views should be displayed
#ifdef SP_GAME
	// game views should be displayed
	CA_CINEMATIC // playing a cinematic or a static pic, not connected to a server
};

using SSkinGoreData = struct SSkinGoreData_s
{
#else
	CA_CINEMATIC		// playing a cinematic or a static pic, not connected to a server
} connstate_t;

#define Square(x) ((x)*(x))

// real time
//=============================================

typedef struct qtime_s {
	int tm_sec;     /* seconds after the minute - [0,59] */
	int tm_min;     /* minutes after the hour - [0,59] */
	int tm_hour;    /* hours since midnight - [0,23] */
	int tm_mday;    /* day of the month - [1,31] */
	int tm_mon;     /* months since January - [0,11] */
	int tm_year;    /* years since 1900 */
	int tm_wday;    /* days since Sunday - [0,6] */
	int tm_yday;    /* days since January 1 - [0,365] */
	int tm_isdst;   /* daylight savings time flag */
} qtime_t;

// server browser sources
#define AS_LOCAL			0
#define AS_GLOBAL			1
#define AS_FAVORITES		2

#define AS_MPLAYER			3 // (Obsolete)

// cinematic states
typedef enum {
	FMV_IDLE,
	FMV_PLAY,		// play
	FMV_EOF,		// all other conditions, i.e. stop/EOF/abort
	FMV_ID_BLT,
	FMV_ID_IDLE,
	FMV_LOOPED,
	FMV_ID_WAIT
} e_status;

#define	MAX_GLOBAL_SERVERS			2048
#define	MAX_OTHER_SERVERS			128
#define MAX_PINGREQUESTS			32
#define MAX_SERVERSTATUSREQUESTS	16

#define SAY_ALL		0
#define SAY_TEAM	1
#define SAY_TELL	2
#define SAY_ALLY	3

float VectorDistance(vec3_t v1, vec3_t v2);

typedef struct mdxaBone_s {
	float		matrix[3][4];
} mdxaBone_t;

// For ghoul2 axis use

typedef enum Eorientations
{
	ORIGIN = 0,
	POSITIVE_X,
	POSITIVE_Z,
	POSITIVE_Y,
	NEGATIVE_X,
	NEGATIVE_Z,
	NEGATIVE_Y
} orientations_t;
/*
Ghoul2 Insert End
*/

// define the new memory tags for the zone, used by all modules now
//
#define TAGDEF(blah) TAG_ ## blah
typedef enum {
#include "qcommon/tags.h"
} memtag;
typedef unsigned memtag_t;

//rww - conveniently toggle "gore" code, for model decals and stuff.
#define _G2_GORE

typedef struct SSkinGoreData_s
{
#endif
	vec3_t angles;
	vec3_t position;
	int currentTime;
	int entNum;
	vec3_t rayDirection; // in world space
	vec3_t hitLocation; // in world space
	vec3_t scale;
	float SSize; // size of splotch in the S texture direction in world units
	float TSize; // size of splotch in the T texture direction in world units
	float theta; // angle to rotate the splotch
#ifdef SP_GAME
	vec3_t uaxis; //mark direction
	float depthStart; // limit marks begin depth
	float depthEnd; // depth to stop making marks

	bool useTheta;
	bool frontFaces;
	bool backFaces;
	bool fadeRGB; //specify fade method to modify RGB (by default, the alpha is set instead)
#endif

	// growing stuff
	int growDuration; // time over which we want this to scale up, set to -1 for no scaling
	float goreScaleStartFraction; // fraction of the final size at which we want the gore to initially appear

#ifndef SP_GAME
	qboolean		frontFaces;
	qboolean		backFaces;
	qboolean		baseModelOnly;
#endif

	//qboolean		baseModelOnly;
	int lifeTime; // effect expires after this amount of time
#ifdef SP_GAME
	int firstModel; // which model to start the gore on (can skip the first)
#endif
	int				fadeOutTime;			//specify the duration of fading, from the lifeTime (e.g. 3000 will start fading 3 seconds before removal and be faded entirely by removal)
#ifndef SP_GAME
	int				shrinkOutTime;			// unimplemented
	float			alphaModulate;			// unimplemented
	vec3_t			tint;					// unimplemented
	float			impactStrength;			// unimplemented
#endif
	//specify the duration of fading, from the lifeTime (e.g. 3000 will start fading 3 seconds before removal and be faded entirely by removal)
	//int				shrinkOutTime;			// unimplemented
	//float			alphaModulate;			// unimplemented
	//vec3_t			tint;					// unimplemented
	//float			impactStrength;			// unimplemented

	int shader; // shader handle

	int myIndex; // used internally

#ifdef SP_GAME
};

//rww - used for my ik stuff (ported directly from mp)
using sharedRagDollUpdateParams_t = struct
{
	vec3_t angles;
	vec3_t position;
	vec3_t scale;
	vec3_t velocity;
	int me;
};

//rww - update parms for ik bone stuff
using sharedIKMoveParams_t = struct
{
	char boneName[512]; //name of bone
	vec3_t desiredOrigin; //world coordinate that this bone should be attempting to reach
	vec3_t origin; //world coordinate of the entity who owns the g2 instance that owns the bone
	float movementSpeed; //how fast the bone should move toward the destination
};

using sharedSetBoneIKStateParams_t = struct
{
	vec3_t pcjMins; //ik joint limit
	vec3_t pcjMaxs; //ik joint limit
	vec3_t origin; //origin of caller
	vec3_t angles; //angles of caller
	vec3_t scale; //scale of caller
	float radius; //bone rad
	int blendTime; //bone blend time
	int pcjOverrides; //override ik bone flags
	int startFrame; //base pose start
	int endFrame; //base pose end
};

enum sharedEIKMoveState
{
	IKS_NONE = 0,
	IKS_DYNAMIC
};

/*
========================================================================

String ID Tables

========================================================================
*/
using stringID_table_t = struct stringID_table_s
{
	const char* name;
	int id;
};
#else
	qboolean		fadeRGB; //specify fade method to modify RGB (by default, the alpha is set instead)
} SSkinGoreData;

/*
========================================================================

String ID Tables

========================================================================
*/
#define ENUM2STRING(arg)   { #arg, arg }
typedef struct stringID_table_s
{
	const char* name;
	int		id;
} stringID_table_t;
#endif

int GetIDForString(const stringID_table_t* table, const char* string);
const char* GetStringForID(const stringID_table_t* table, int id);

#ifdef SP_GAME
int Q_clampi(int min, int value, int max);

// savegame screenshot size stuff...
//
constexpr auto SG_SCR_WIDTH = 512; //256;
constexpr auto SG_SCR_HEIGHT = 512; //256;
constexpr auto iSG_COMMENT_SIZE = 64;

constexpr auto sCVARNAME_PLAYERSAVE = "playersave"; // used for level-transition, accessed by game and server modules;

/*
Ghoul2 Insert Start
*/

// For ghoul2 axis use

enum Eorientations
{
	ORIGIN = 0,
	POSITIVE_X,
	POSITIVE_Z,
	POSITIVE_Y,
	NEGATIVE_X,
	NEGATIVE_Z,
	NEGATIVE_Y
};

/*
Ghoul2 Insert End
*/

constexpr auto MAX_PARSEFILES = 16;
using parseData_t = struct parseData_s
{
	char fileName[MAX_QPATH]; // Name of current file being read in
	int com_lines; // Number of lines read in
	int com_tokenline;
	const char* bufferStart; // Start address of buffer holding data that was read in
	const char* bufferCurrent; // Where data is currently being parsed from buffer
};

//JFLCALLOUT include
//changed to array
extern parseData_t parseData[];
extern int parseDataCount;

// cinematic states
using e_status = enum
{
	FMV_IDLE,
	FMV_PLAY,
	// play
	FMV_EOF,
	// all other conditions, i.e. stop/EOF/abort
	FMV_ID_BLT,
	FMV_ID_IDLE,
	FMV_LOOPED,
	FMV_ID_WAIT
};

// define the new memory tags for the zone, used by all modules now
//
#define TAGDEF(blah) TAG_ ## blah

enum
{
#include "qcommon/tags.h"
};

using memtag_t = unsigned;

// stuff to help out during development process, force reloading/uncacheing of certain filetypes...
//
using ForceReload_e = enum
{
	eForceReload_NOTHING,
	eForceReload_BSP,
	eForceReload_MODELS,
	eForceReload_ALL
};

using ManualBlockingFlag_e = enum
{
#else
// stuff to help out during development process, force reloading/uncacheing of certain filetypes...
//
typedef enum
{
	eForceReload_NOTHING,
	eForceReload_MODELS,
	eForceReload_ALL
} ForceReload_e;

typedef enum
{
#endif
	MBF_HOLDINGBLOCK,
	MBF_HOLDINGBLOCKANDATTACK,
	MBF_QUICKPARRY,
	MBF_LIGHTNINGBLOCKING,
	MBF_NPCBLOCKING,
	MBF_PERFECTBLOCKING,
	MBF_NPCKICKBLOCK,
	MBF_MELEEBLOCK,
	MBF_MELEEDODGE,
	MBF_BLOCKWALKING,
	MBF_ACCURATEMISSILEBLOCKING,
#ifdef SP_GAME
	MBF_MISSILESTASIS,
#endif
	MBF_NPCBLOCKSTANCE, // SP: NPC holds a block stance (DH 2026-10-24 SP NPC port)
#ifdef SP_GAME
};

using communicatingflags_e = enum
{
#else
} ManualBlockingFlag_e;

typedef enum
{
#endif
	CF_RESPECTING,
	CF_GESTURING,
	CF_SURRENDERING,
	CF_DASHING,
	CF_STUNNING,
	CF_KICKING,
#ifndef SP_GAME
	CF_CLOAK_CHARGE_RESTRICTION,
#endif
	CF_SABERLOCKING,
	CF_SABERLOCK_ADVANCE,
	CF_OVERSIZEDGUNNER,
	CF_UNDERSIZEDGUNNER,
	CF_UNDERSIZEDJEDI,
	CF_AIMINGGUN,
	CF_SABERSMASHING,
#ifdef SP_GAME
};

using PlayerEffectFlags_e = enum
{
#else
} communicatingflags_e;

typedef enum
{
#endif
	PEF_BURNING,
	PEF_FREEZING,
	PEF_SPRINTING,
	PEF_WEAPONSPRINTING,
#ifdef SP_GAME
};

//EMOTE BITRATES !!!!
using emote_type_t = enum
{
#else
	PEF_FLAMING,
	PEF_LEDGEFAST, // Force Jump 2 or more: his ledge clips play faster (bg_pmove.c BG_LedgeAnimSpeed)
} PlayerEffectFlags_e;

enum {
	FONT_NONE,
	FONT_SMALL = 1,
	FONT_MEDIUM,
	FONT_LARGE,
	FONT_SMALL2
};

//EMOTE BITRATES !!!!
typedef enum
{
#endif
	E_MYHEAD = 0,
	E_COWER,
	E_SMACK,
	E_ENRAGED,
	E_VICTORY1,
	E_VICTORY2,
	E_VICTORY3,
	E_SWIRL,
	E_DANCE1,
	E_DANCE2,
	E_DANCE3,
	E_SIT1, //Punch
	//Punch
	E_SIT2, //Intimidate
	//Intimidate
	E_SIT3, //Slash
	//Slash
	E_SIT4, //Sit
	//Sit
	E_SIT5, //Sit2
	//Sit2
	E_KNEEL1,
	E_KNEEL2,
	E_KNEEL3,
	E_SLEEP,
	E_BREAKDANCE,
	E_CHEER,
	E_HEADSHAKE, //v1.08 BEGINS
	//v1.08 BEGINS
	E_HEADNOD,
	E_ATEASE,
	E_COMEON,
	E_KISS,
	E_HUG,
	E_HARLEM, // Do the harlem shake
#ifdef SP_GAME
	// Do the harlem shake
	E_WAIT
};

using emote2_type_t = enum
{
	E_HELLO,
	E_HEAL,
	E_HIPS,
	E_FLIP,
	E_WON
};
#else
	E_WAIT
} emote_type_t;

typedef enum
{
	E_HELLO,
	E_HEAL,
	E_HIPS,
	E_FLIP,
	E_WON
} emote2_type_t;

int Q_clampi(int min, int value, int max);
#endif

qboolean Q_InBitflags(const uint32_t* bits, int index, uint32_t bitsPerByte);
void Q_AddToBitflags(uint32_t* bits, int index, uint32_t bitsPerByte);
void Q_RemoveFromBitflags(uint32_t* bits, int index, uint32_t bitsPerByte);

#ifdef SP_GAME
using cmpFunc_t = int(*)(const void* a, const void* b);
#else
typedef int(*cmpFunc_t)(const void* a, const void* b);
#endif

void* Q_LinearSearch(const void* key, const void* ptr, size_t count,
	size_t size, cmpFunc_t cmp);
