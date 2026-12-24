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

#include "game/common_headers.h"

// included in both game dll and client

#include "game/g_local.h"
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

// bg_misc.c -- both games misc functions, all completely stateless

#include "qcommon/q_shared.h"
#endif
#include "game/bg_public.h"

#ifdef SP_GAME
#include "game/g_items.h"
#include "game/g_vehicles.h"

extern weaponData_t weaponData[WP_NUM_WEAPONS];
extern ammoData_t ammoData[AMMO_MAX];

constexpr auto PICKUPSOUND = "sound/weapons/w_pkup.wav";

gitem_t bg_itemlist[ITM_NUM_ITEMS + 1]; //need a null on the end
const int bg_numItems = ITM_NUM_ITEMS;

/*
===============
FindItemForWeapon

===============
*/
gitem_t* FindItemForWeapon(const weapon_t weapon)
{
	for (int i = 1; i < bg_numItems; i++)
	{
		if (bg_itemlist[i].giType == IT_WEAPON && bg_itemlist[i].giTag == weapon)
		{
			return &bg_itemlist[i];
		}
	}

	Com_Error(ERR_DROP, "Couldn't find item for weapon %i", weapon);
}

//----------------------------------------------
gitem_t* FindItemForInventory(const int inv)
{
	// Now just check for any other kind of item.
	for (int i = 1; i < bg_numItems; i++)
	{
		gitem_t* it = &bg_itemlist[i];

		if (it->giType == IT_HOLDABLE)
		{
			if (it->giTag == inv)
			{
				return it;
			}
		}
	}

	Com_Error(ERR_DROP, "Couldn't find item for inventory %i", inv);
}

/*
===============
FindItemForWeapon

===============
*/
gitem_t* FindItemForAmmo(const ammo_t ammo)
{
	for (int i = 1; i < bg_numItems; i++)
	{
		if (bg_itemlist[i].giType == IT_AMMO && bg_itemlist[i].giTag == ammo)
		{
			return &bg_itemlist[i];
		}
	}
#else
#if defined(_GAME)
#include "game/g_local.h"
#elif defined(_CGAME)
#include "cgame/cg_local.h"
#elif defined(UI_BUILD)
#include "ui/ui_local.h"
#endif
#include "game/teams.h"
#include "game/bg_vehicles.h"

const char* bgToggleableSurfaces[BG_NUM_TOGGLEABLE_SURFACES] =
{
	"l_arm_key", //0
	"torso_canister1",
	"torso_canister2",
	"torso_canister3",
	"torso_tube1",
	"torso_tube2", //5
	"torso_tube3",
	"torso_tube4",
	"torso_tube5",
	"torso_tube6",
	"r_arm", //10
	"l_arm",
	"torso_shield_off", // (2026-12-20) Galak's shield bubble under the galak_mech model's own name (was "torso_shield",
	// a surface the model does not have: the bubble never switched in MP)
	"torso_galaktorso",
	"torso_collar",
	"r_wing1", //15
	"r_wing2",
	"l_wing1",
	"l_wing2",
	"r_gear",
	"l_gear", //20
	"nose",
	"torso_antenna", // (2026-12-20, was the spare "blah4") Galak's shield generator, gone once it is shot off as in SP
	"blah5",
	"l_hand",
	"r_hand", //25
	"helmet",
	"head",
	"head_concussion_charger",
	"head_light_blaster_cann", //29
	"force_shield",
	"torso_galakface",
	"torso_galakhead",
	"torso_eyes_mouth"
	//NULL
};

const int bgToggleableSurfaceDebris[BG_NUM_TOGGLEABLE_SURFACES] =
{
	0, //0
	0,
	0,
	0,
	0,
	0, //5
	0,
	0,
	0,
	0,
	0, //10
	0,
	0,
	0,
	0, //>= 2 means it should create a flame trail when destroyed (for vehicles)
	3, //15
	5, //rwing2
	4,
	6, //lwing2
	0, //rgear
	0, //lgear			//20
	7, //nose
	0, //blah
	0, //blah
	0,
	0, //25
	0,
	0,
	0,
	0, //29
	-1
};

const char* bg_customSiegeSoundNames[MAX_CUSTOM_SIEGE_SOUNDS] =
{
	"*att_attack",
	"*att_primary",
	"*att_second",
	"*def_guns",
	"*def_position",
	"*def_primary",
	"*def_second",
	"*reply_coming",
	"*reply_go",
	"*reply_no",
	"*reply_stay",
	"*reply_yes",
	"*req_assist",
	"*req_demo",
	"*req_hvy",
	"*req_medic",
	"*req_sup",
	"*req_tech",
	"*spot_air",
	"*spot_defenses",
	"*spot_emplaced",
	"*spot_sniper",
	"*spot_troops",
	"*tac_cover",
	"*tac_fallback",
	"*tac_follow",
	"*tac_hold",
	"*tac_split",
	"*tac_together",
	NULL
};

//rww - not putting @ in front of these because
//we don't need them in a cgame StringEd lookup.
//Let me know if this causes problems, pat.
char* forceMasteryLevels[NUM_FORCE_MASTERY_LEVELS] =
{
	"MASTERY0", //"Uninitiated",	// FORCE_MASTERY_UNINITIATED,
	"MASTERY1", //"Initiate",		// FORCE_MASTERY_INITIATE,
	"MASTERY2", //"Padawan",		// FORCE_MASTERY_PADAWAN,
	"MASTERY3", //"Jedi",			// FORCE_MASTERY_JEDI,
	"MASTERY4", //"Jedi Adept",		// FORCE_MASTERY_JEDI_GUARDIAN,
	"MASTERY5", //"Jedi Guardian",	// FORCE_MASTERY_JEDI_ADEPT,
	"MASTERY6", //"Jedi Knight",	// FORCE_MASTERY_JEDI_KNIGHT,
	"MASTERY7", //"Jedi Master"		// FORCE_MASTERY_JEDI_MASTER,
};

int forceMasteryPoints[NUM_FORCE_MASTERY_LEVELS] =
{
	0, // FORCE_MASTERY_UNINITIATED,
	5, // FORCE_MASTERY_INITIATE,
	10, // FORCE_MASTERY_PADAWAN,
	20, // FORCE_MASTERY_JEDI,
	30, // FORCE_MASTERY_JEDI_GUARDIAN,
	50, // FORCE_MASTERY_JEDI_ADEPT,
	75, // FORCE_MASTERY_JEDI_KNIGHT,
	100 // FORCE_MASTERY_JEDI_MASTER,
};

int bgForcePowerCost[NUM_FORCE_POWERS][NUM_FORCE_POWER_LEVELS] = //0 == neutral
{
	{ 0, 2, 4, 6 }, // Heal			// FP_HEAL
	{ 0, 2, 4, 6 }, // Jump			//FP_LEVITATION,//hold/duration
	{ 0, 2, 4, 6 }, // Speed		//FP_SPEED,//duration
	{ 0, 1, 3, 6 }, // Push			//FP_PUSH,//hold/duration
	{ 0, 1, 3, 6 }, // Pull			//FP_PULL,//hold/duration
	{ 0, 4, 6, 8 }, // Mind Trick	//FP_TELEPATHY,//instant
	{ 0, 1, 3, 6 }, // Grip			//FP_GRIP,//hold/duration
	{ 0, 2, 5, 8 }, // Lightning	//FP_LIGHTNING,//hold/duration
	{ 0, 4, 6, 8 }, // Dark Rage	//FP_RAGE,//duration
	{ 0, 2, 5, 8 }, // Protection	//FP_PROTECT,//duration
	{ 0, 1, 3, 6 }, // Absorb		//FP_ABSORB,//duration
	{ 0, 1, 3, 6 }, // Team Heal	//FP_TEAM_HEAL,//instant
	{ 0, 1, 3, 6 }, // Team Force	//FP_TEAM_FORCE,//instant
	{ 0, 2, 4, 6 }, // Drain		//FP_DRAIN,//hold/duration
	{ 0, 2, 5, 8 }, // Sight		//FP_SEE,//duration
	{ 0, 1, 5, 8 }, // Saber Attack	//FP_SABER_OFFENSE,
	{ 0, 1, 5, 8 }, // Saber Defend	//FP_SABER_DEFENSE,
	{ 0, 2, 6, 8 }, // Saber Throw	//FP_SABERTHROW,
	// the SP powers ported to MP (2026-10-12): as the MP power they are closest to
	{ 0, 2, 4, 6 }, // Stasis		//FP_STASIS
	{ 0, 2, 5, 8 }, // Destruction	//FP_DESTRUCTION
	{ 0, 1, 3, 6 }, // Grasp		//FP_GRASP (as grip)
	{ 0, 1, 3, 6 }, // Repulse	//FP_REPULSE (as push)
	{ 0, 2, 5, 8 }, // Lightning Strike //FP_LIGHTNING_STRIKE (as lightning)
	{ 0, 2, 4, 6 }, // Fear		//FP_FEAR
	{ 0, 2, 5, 8 }, // Deadly Sight //FP_DEADLYSIGHT
	{ 0, 1, 3, 6 }, // Blast		//FP_BLAST
	{ 0, 2, 5, 8 }, // Insanity	//FP_INSANITY
	{ 0, 2, 4, 6 }, // Blinding	//FP_BLINDING
	{ 0, 2, 5, 8 }, // Dark Stasis	//FP_DARK_STASIS
	{ 0, 2, 4, 6 }  // Projection	//FP_PROJECTION (as heal)
	//NUM_FORCE_POWERS
};

#if defined(_GAME) || defined(_CGAME)
int bg_shotClip = 0; // CONTENTS_SHOTCLIP on a Mission: part of MASK_SHOT there, as in SP (bg_public.h)
int bg_opaqueMask = MASK_OPAQUE_BASE; // MASK_OPAQUE: SP's on a Mission (what cannot be seen through), bg_public.h
#endif

int forcePowerSorted[NUM_FORCE_POWERS] =
{
	//rww - always use this order when drawing force powers for any reason
	FP_TELEPATHY,
	FP_HEAL,
	FP_ABSORB,
	FP_PROTECT,
	FP_TEAM_HEAL,
	FP_LEVITATION,
	FP_SPEED,
	FP_PUSH,
	FP_PULL,
	FP_SEE,
	FP_LIGHTNING,
	FP_DRAIN,
	FP_RAGE,
	FP_GRIP,
	FP_TEAM_FORCE,
	FP_SABER_OFFENSE,
	FP_SABER_DEFENSE,
	FP_SABERTHROW,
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
	FP_DARK_STASIS,
	FP_PROJECTION
};

int force_power_dark_light[NUM_FORCE_POWERS] = //0 == neutral
{
	//nothing should be usable at rank 0..
	FORCE_LIGHTSIDE, //FP_HEAL,//instant
	0, //FP_LEVITATION,//hold/duration
	0, //FP_SPEED,//duration
	0, //FP_PUSH,//hold/duration
	0, //FP_PULL,//hold/duration
	FORCE_LIGHTSIDE, //FP_TELEPATHY,//instant
	FORCE_DARKSIDE, //FP_GRIP,//hold/duration
	FORCE_DARKSIDE, //FP_LIGHTNING,//hold/duration
	FORCE_DARKSIDE, //FP_RAGE,//duration
	FORCE_LIGHTSIDE, //FP_PROTECT,//duration
	FORCE_LIGHTSIDE, //FP_ABSORB,//duration
	FORCE_LIGHTSIDE, //FP_TEAM_HEAL,//instant
	FORCE_DARKSIDE, //FP_TEAM_FORCE,//instant
	FORCE_DARKSIDE, //FP_DRAIN,//hold/duration
	0, //FP_SEE,//duration
	0, //FP_SABER_OFFENSE,
	0, //FP_SABER_DEFENSE,
	0, //FP_SABERTHROW,
	FORCE_LIGHTSIDE, //FP_STASIS (as SP)
	FORCE_DARKSIDE, //FP_DESTRUCTION
	FORCE_LIGHTSIDE, //FP_GRASP
	FORCE_LIGHTSIDE, //FP_REPULSE
	FORCE_LIGHTSIDE, //FP_LIGHTNING_STRIKE
	FORCE_DARKSIDE, //FP_FEAR
	FORCE_DARKSIDE, //FP_DEADLYSIGHT
	FORCE_LIGHTSIDE, //FP_BLAST
	FORCE_DARKSIDE, //FP_INSANITY
	FORCE_LIGHTSIDE, //FP_BLINDING
	FORCE_DARKSIDE, //FP_DARK_STASIS
	FORCE_LIGHTSIDE //FP_PROJECTION
	//NUM_FORCE_POWERS
};

int WeaponIdleAnim[WP_NUM_WEAPONS] =
{
	TORSO_DROPWEAP1, //WP_NONE,

	BOTH_STAND3, //WP_STUN_BATON,
	BOTH_STAND6, //WP_MELEE,
	BOTH_STAND2, //WP_SABER,
	TORSO_WEAPONIDLE2, //WP_BRYAR_PISTOL,
	BOTH_STAND3, //WP_BLASTER,
	BOTH_STAND3, //WP_DISRUPTOR,
	BOTH_STAND3, //WP_BOWCASTER,
	BOTH_STAND3, //WP_REPEATER,
	BOTH_STAND3, //WP_DEMP2,
	BOTH_STAND3, //WP_FLECHETTE,
	BOTH_STAND3, //WP_ROCKET_LAUNCHER,
	TORSO_WEAPONREADY10, //WP_THERMAL,
	TORSO_WEAPONREADY10, //TORSO_WEAPONREADY11,//WP_TRIP_MINE,
	TORSO_WEAPONREADY10, //TORSO_WEAPONREADY12,//WP_DET_PACK,
	BOTH_STAND3, //WP_CONCUSSION
	BOTH_STAND3, //WP_DROIDEKA,
	BOTH_STAND3, //WP_Z6_ROTARY_CANNON,
	BOTH_STAND3, //WP_NOGHRI_STICK,
	BOTH_STAND3, //WP_TUSKEN_RIFLE,
	BOTH_STAND3, //WP_TUSKEN_STAFF,
	SBD_WEAPON_STANDING, //WP_BRYAR_OLD,

	//NOT VALID (e.g. should never really be used):
	BOTH_STAND1, //WP_EMPLACED_GUN,
	TORSO_WEAPONREADY1, //WP_TURRET,
	TORSO_WEAPONREADY1, //WP_ATST_MAIN (SP's AT-ST weapons, 2026-12-12: as the turret)
	TORSO_WEAPONREADY1 //WP_ATST_SIDE
};

int WeaponReadyAnim[WP_NUM_WEAPONS] =
{
	TORSO_DROPWEAP1,    //WP_NONE,

	TORSO_WEAPONREADY3,        //WP_STUN_BATON, // (DH 2026-12-10) as the bowcaster, MD9 SP
	BOTH_STAND6,        //WP_MELEE,
	BOTH_STAND2,        //WP_SABER,
	TORSO_WEAPONREADY2, //WP_BRYAR_PISTOL,
	TORSO_WEAPONREADY3, //WP_BLASTER,
	TORSO_WEAPONREADY3, //WP_DISRUPTOR,
	TORSO_WEAPONREADY3, //WP_BOWCASTER,
	TORSO_WEAPONREADY3, //WP_REPEATER,
	TORSO_WEAPONREADY3, //WP_DEMP2,
	TORSO_WEAPONREADY3, //WP_FLECHETTE,
	TORSO_WEAPONREADY3, //WP_ROCKET_LAUNCHER,
	TORSO_WEAPONREADY10,//WP_THERMAL,
	TORSO_WEAPONREADY10,//WP_TRIP_MINE,
	TORSO_WEAPONREADY10,//WP_DET_PACK,
	TORSO_WEAPONREADY3, //WP_CONCUSSION
	TORSO_WEAPONREADY3, //WP_DROIDEKA,
	TORSO_WEAPONREADY3, //WP_Z6_ROTARY_CANNON,
	TORSO_WEAPONREADY3, //WP_NOGHRI_STICK,
	TORSO_WEAPONREADY3, //WP_TUSKEN_RIFLE,
	TORSO_WEAPONREADY3, //WP_TUSKEN_STAFF,
	SBD_WEAPON_STANDING,//WP_BRYAR_OLD,

	//NOT VALID (e.g. should never really be used):
	BOTH_STAND1, //WP_EMPLACED_GUN,
	TORSO_WEAPONREADY1, //WP_TURRET,
	TORSO_WEAPONREADY1, //WP_ATST_MAIN (SP's AT-ST weapons, 2026-12-12: as the turret)
	TORSO_WEAPONREADY1 //WP_ATST_SIDE
};

int WeaponReadyAnim2[WP_NUM_WEAPONS] =
{
	TORSO_DROPWEAP1,     //WP_NONE,

	TORSO_WEAPONREADY3,         //WP_STUN_BATON, // (DH 2026-12-10) as the bowcaster, MD9 SP
	BOTH_STAND6,         //WP_MELEE,
	BOTH_STAND2,         //WP_SABER,
	BOTH_DUELPISTOL_STAND,//WP_BRYAR_PISTOL,,
	TORSO_WEAPONREADY3,  //WP_BLASTER,
	TORSO_WEAPONREADY3,  //WP_DISRUPTOR,
	TORSO_WEAPONREADY3,  //WP_BOWCASTER,
	TORSO_WEAPONREADY3,  //WP_REPEATER,
	TORSO_WEAPONREADY3,  //WP_DEMP2,
	TORSO_WEAPONREADY3,  //WP_FLECHETTE,
	TORSO_WEAPONREADY3,  //WP_ROCKET_LAUNCHER,
	TORSO_WEAPONREADY10, //WP_THERMAL,
	TORSO_WEAPONREADY10, //WP_TRIP_MINE,
	TORSO_WEAPONREADY10, //WP_DET_PACK,
	TORSO_WEAPONREADY3,  //WP_CONCUSSION
	TORSO_WEAPONREADY3, //WP_DROIDEKA,
	TORSO_WEAPONREADY3, //WP_Z6_ROTARY_CANNON,
	TORSO_WEAPONREADY3, //WP_NOGHRI_STICK,
	TORSO_WEAPONREADY3, //WP_TUSKEN_RIFLE,
	TORSO_WEAPONREADY3, //WP_TUSKEN_STAFF,
	SBD_WEAPON_STANDING, //WP_BRYAR_OLD,

	//NOT VALID (e.g. should never really be used):
	BOTH_STAND1, //WP_EMPLACED_GUN,
	TORSO_WEAPONREADY1, //WP_TURRET,
	TORSO_WEAPONREADY1, //WP_ATST_MAIN (SP's AT-ST weapons, 2026-12-12: as the turret)
	TORSO_WEAPONREADY1 //WP_ATST_SIDE
};

int WeaponReadyLegsAnim[WP_NUM_WEAPONS] =
{
	BOTH_STAND1, //WP_NONE,

	BOTH_STAND1, //WP_STUN_BATON,
	BOTH_STAND6, //WP_MELEE,
	BOTH_STAND2, //WP_SABER,
	BOTH_STAND1, //WP_BRYAR_PISTOL,
	BOTH_STAND1, //WP_BLASTER,
	BOTH_STAND1, //WP_DISRUPTOR,
	BOTH_STAND1, //WP_BOWCASTER,
	BOTH_STAND1, //WP_REPEATER,
	BOTH_STAND1, //WP_DEMP2,
	BOTH_STAND1, //WP_FLECHETTE,
	BOTH_STAND1, //WP_ROCKET_LAUNCHER,
	BOTH_STAND1, //WP_THERMAL,
	BOTH_STAND1, //WP_TRIP_MINE,
	BOTH_STAND1, //WP_DET_PACK,
	BOTH_STAND1, //WP_CONCUSSION
	BOTH_STAND1, //WP_DROIDEKA,
	BOTH_STAND1, //WP_Z6_ROTARY_CANNON,
	BOTH_STAND1, //WP_NOGHRI_STICK,
	BOTH_STAND1, //WP_TUSKEN_RIFLE,
	BOTH_STAND1, //WP_TUSKEN_STAFF,
	BOTH_STAND1, //WP_BRYAR_OLD,

	//NOT VALID (e.g. should never really be used):
	BOTH_STAND1, //WP_EMPLACED_GUN,
	BOTH_STAND1,  //WP_TURRET,
	BOTH_STAND1, //WP_ATST_MAIN (SP's AT-ST weapons, 2026-12-12: as the turret)
	BOTH_STAND1 //WP_ATST_SIDE
};

int WeaponAttackAnim[WP_NUM_WEAPONS] =
{
	BOTH_ATTACK1, //WP_NONE, //(shouldn't happen)

	BOTH_ATTACK4, //WP_STUN_BATON, // (DH 2026-12-10) as the bowcaster, MD9 SP
	BOTH_ATTACK3, //WP_MELEE,
	BOTH_STAND2,  //WP_SABER, //(has its own handling)
	BOTH_ATTACK2, //WP_BRYAR_PISTOL,
	BOTH_ATTACK4, //WP_BLASTER,
	BOTH_ATTACK4, //WP_DISRUPTOR,
	BOTH_ATTACK4, //WP_BOWCASTER,
	BOTH_ATTACK4, //WP_REPEATER,
	BOTH_ATTACK4, //WP_DEMP2,
	BOTH_ATTACK4, //WP_FLECHETTE,
	BOTH_ATTACK4, //WP_ROCKET_LAUNCHER,
	BOTH_THERMAL_THROW, //WP_THERMAL,
	BOTH_ATTACK11, //WP_TRIP_MINE,
	BOTH_ATTACK11, //WP_DET_PACK,
	BOTH_ATTACK4,  //WP_CONCUSSION,
	BOTH_ATTACK4, //WP_DROIDEKA,
	BOTH_ATTACK3, //WP_Z6_ROTARY_CANNON,
	BOTH_ATTACK3, //WP_NOGHRI_STICK,
	BOTH_ATTACK3, //WP_TUSKEN_RIFLE,
	BOTH_ATTACK3, //WP_TUSKEN_STAFF,
	SBD_WEAPON_OUT_STANDING, //WP_BRYAR_OLD,

	//NOT VALID (e.g. should never really be used):
	BOTH_STAND1, //WP_EMPLACED_GUN,
	BOTH_ATTACK1, //WP_TURRET,
	BOTH_ATTACK1, //WP_ATST_MAIN (SP's AT-ST weapons, 2026-12-12: as the turret)
	BOTH_ATTACK1 //WP_ATST_SIDE
};

int WeaponAttackAnim2[WP_NUM_WEAPONS] =
{
	BOTH_ATTACK1, //WP_NONE, //(shouldn't happen)

	BOTH_ATTACK4, //WP_STUN_BATON, // (DH 2026-12-10) as the bowcaster, MD9 SP
	BOTH_ATTACK3, //WP_MELEE,
	BOTH_STAND2,  //WP_SABER, //(has its own handling)
	BOTH_ATTACK_DUAL, //WP_BRYAR_PISTOL,
	BOTH_ATTACK4, //WP_BLASTER,
	BOTH_ATTACK4, //WP_DISRUPTOR,
	BOTH_ATTACK4, //WP_BOWCASTER,
	BOTH_ATTACK4, //WP_REPEATER,
	BOTH_ATTACK4, //WP_DEMP2,
	BOTH_ATTACK4, //WP_FLECHETTE,
	BOTH_ATTACK4, //WP_ROCKET_LAUNCHER,
	BOTH_THERMAL_THROW, //WP_THERMAL,
	BOTH_ATTACK11, //WP_TRIP_MINE,
	BOTH_ATTACK11, //WP_DET_PACK,
	BOTH_ATTACK4,  //WP_CONCUSSION,
	BOTH_ATTACK4, //WP_DROIDEKA,
	BOTH_ATTACK3, //WP_Z6_ROTARY_CANNON,
	BOTH_ATTACK3, //WP_NOGHRI_STICK,
	BOTH_ATTACK3, //WP_TUSKEN_RIFLE,
	BOTH_ATTACK3, //WP_TUSKEN_STAFF,
	SBD_WEAPON_OUT_STANDING, //WP_BRYAR_OLD,

	//NOT VALID (e.g. should never really be used):
	BOTH_STAND1, //WP_EMPLACED_GUN,
	BOTH_ATTACK1, //WP_TURRET,
	BOTH_ATTACK1, //WP_ATST_MAIN (SP's AT-ST weapons, 2026-12-12: as the turret)
	BOTH_ATTACK1 //WP_ATST_SIDE
};

int WeaponAltAttackAnim[WP_NUM_WEAPONS] =
{
	BOTH_ATTACK1, //WP_NONE, //(shouldn't happen)

	BOTH_ATTACK3, //WP_STUN_BATON,
	BOTH_ATTACK3, //WP_MELEE,
	BOTH_STAND2,  //WP_SABER, //(has its own handling)
	BOTH_ATTACK2, //WP_BRYAR_PISTOL,
	BOTH_ATTACK3, //WP_BLASTER,
	BOTH_ATTACK4, //WP_DISRUPTOR,
	BOTH_ATTACK3, //WP_BOWCASTER,
	BOTH_ATTACK3, //WP_REPEATER,
	BOTH_ATTACK3, //WP_DEMP2,
	BOTH_ATTACK3, //WP_FLECHETTE,
	BOTH_ATTACK3, //WP_ROCKET_LAUNCHER,
	BOTH_THERMAL_THROW, //WP_THERMAL,
	BOTH_ATTACK11, //WP_TRIP_MINE,
	BOTH_ATTACK11, //WP_DET_PACK,
	BOTH_ATTACK3,  //WP_CONCUSSION,
	BOTH_ATTACK3, //WP_DROIDEKA,
	BOTH_ATTACK3, //WP_Z6_ROTARY_CANNON,
	BOTH_ATTACK3, //WP_NOGHRI_STICK,
	BOTH_ATTACK3, //WP_TUSKEN_RIFLE,
	BOTH_ATTACK3, //WP_TUSKEN_STAFF,
	SBD_WEAPON_OUT_STANDING, //WP_BRYAR_OLD,

	//NOT VALID (e.g. should never really be used):
	BOTH_STAND1, //WP_EMPLACED_GUN,
	BOTH_ATTACK1, //WP_TURRET,
	BOTH_ATTACK1, //WP_ATST_MAIN (SP's AT-ST weapons, 2026-12-12: as the turret)
	BOTH_ATTACK1 //WP_ATST_SIDE
};

int WeaponAltAttackAnim2[WP_NUM_WEAPONS] =
{
	BOTH_ATTACK1, //WP_NONE, //(shouldn't happen)

	BOTH_ATTACK3, //WP_STUN_BATON,
	BOTH_ATTACK3, //WP_MELEE,
	BOTH_STAND2,  //WP_SABER, //(has its own handling)
	BOTH_ATTACK_DUAL, //WP_BRYAR_PISTOL,
	BOTH_ATTACK3, //WP_BLASTER,
	BOTH_ATTACK4, //WP_DISRUPTOR,
	BOTH_ATTACK3, //WP_BOWCASTER,
	BOTH_ATTACK3, //WP_REPEATER,
	BOTH_ATTACK3, //WP_DEMP2,
	BOTH_ATTACK3, //WP_FLECHETTE,
	BOTH_ATTACK3, //WP_ROCKET_LAUNCHER,
	BOTH_THERMAL_THROW, //WP_THERMAL,
	BOTH_ATTACK11, //WP_TRIP_MINE,
	BOTH_ATTACK11, //WP_DET_PACK,
	BOTH_ATTACK3,  //WP_CONCUSSION,
	BOTH_ATTACK3, //WP_DROIDEKA,
	BOTH_ATTACK3, //WP_Z6_ROTARY_CANNON,
	BOTH_ATTACK3, //WP_NOGHRI_STICK,
	BOTH_ATTACK3, //WP_TUSKEN_RIFLE,
	BOTH_ATTACK3, //WP_TUSKEN_STAFF,
	SBD_WEAPON_OUT_STANDING, //WP_BRYAR_OLD,

	//NOT VALID (e.g. should never really be used):
	BOTH_STAND1, //WP_EMPLACED_GUN,
	BOTH_ATTACK1, //WP_TURRET,
	BOTH_ATTACK1, //WP_ATST_MAIN (SP's AT-ST weapons, 2026-12-12: as the turret)
	BOTH_ATTACK1 //WP_ATST_SIDE
};

int WeaponAimAnim[WP_NUM_WEAPONS] =
{
	TORSO_DROPWEAP1, //WP_NONE, //(shouldn't happen)

	TORSO_WEAPONREADY4, //WP_STUN_BATON, // (DH 2026-12-10) as the bowcaster, MD9 SP
	BOTH_STAND6, //WP_MELEE,
	BOTH_STAND2,  //WP_SABER, //(has its own handling)
	TORSO_WEAPONREADY2, //WP_BRYAR_PISTOL,
	TORSO_WEAPONREADY4, //WP_BLASTER,
	TORSO_WEAPONREADY4, //WP_DISRUPTOR,
	TORSO_WEAPONREADY4, //WP_BOWCASTER,
	TORSO_WEAPONREADY4, //WP_REPEATER,
	TORSO_WEAPONREADY4, //WP_DEMP2,
	TORSO_WEAPONREADY4, //WP_FLECHETTE,
	TORSO_WEAPONREADY4, //WP_ROCKET_LAUNCHER,
	TORSO_WEAPONREADY10, //WP_THERMAL,
	TORSO_WEAPONREADY10, //WP_TRIP_MINE,
	TORSO_WEAPONREADY10, //WP_DET_PACK,
	TORSO_WEAPONREADY4,  //WP_CONCUSSION,
	TORSO_WEAPONREADY4, //WP_DROIDEKA,
	TORSO_WEAPONREADY3, //WP_Z6_ROTARY_CANNON,
	TORSO_WEAPONREADY3, //WP_NOGHRI_STICK,
	TORSO_WEAPONREADY3, //WP_TUSKEN_RIFLE,
	TORSO_WEAPONREADY3, //WP_TUSKEN_STAFF,
	SBD_WEAPON_OUT_STANDING, //WP_BRYAR_OLD,

	//NOT VALID (e.g. should never really be used):
	BOTH_STAND1, //WP_EMPLACED_GUN,
	BOTH_ATTACK1, //WP_TURRET,
	BOTH_ATTACK1, //WP_ATST_MAIN (SP's AT-ST weapons, 2026-12-12: as the turret)
	BOTH_ATTACK1 //WP_ATST_SIDE
};

int WeaponAimAnim2[WP_NUM_WEAPONS] =
{
	TORSO_DROPWEAP1, //WP_NONE, //(shouldn't happen)

	TORSO_WEAPONREADY4, //WP_STUN_BATON, // (DH 2026-12-10) as the bowcaster, MD9 SP
	BOTH_STAND6, //WP_MELEE,
	BOTH_STAND2,  //WP_SABER, //(has its own handling)
	BOTH_DUELPISTOL_FIRE, //WP_BRYAR_PISTOL,
	TORSO_WEAPONREADY4, //WP_BLASTER,
	TORSO_WEAPONREADY4, //WP_DISRUPTOR,
	TORSO_WEAPONREADY4, //WP_BOWCASTER,
	TORSO_WEAPONREADY4, //WP_REPEATER,
	TORSO_WEAPONREADY4, //WP_DEMP2,
	TORSO_WEAPONREADY4, //WP_FLECHETTE,
	TORSO_WEAPONREADY4, //WP_ROCKET_LAUNCHER,
	TORSO_WEAPONREADY10, //WP_THERMAL,
	TORSO_WEAPONREADY10, //WP_TRIP_MINE,
	TORSO_WEAPONREADY10, //WP_DET_PACK,
	TORSO_WEAPONREADY4,  //WP_CONCUSSION,
	TORSO_WEAPONREADY4, //WP_DROIDEKA,
	TORSO_WEAPONREADY3, //WP_Z6_ROTARY_CANNON,
	TORSO_WEAPONREADY3, //WP_NOGHRI_STICK,
	TORSO_WEAPONREADY3, //WP_TUSKEN_RIFLE,
	TORSO_WEAPONREADY3, //WP_TUSKEN_STAFF,
	SBD_WEAPON_OUT_STANDING, //WP_BRYAR_OLD,

	//NOT VALID (e.g. should never really be used):
	BOTH_STAND1, //WP_EMPLACED_GUN,
	BOTH_ATTACK1, //WP_TURRET,
	BOTH_ATTACK1, //WP_ATST_MAIN (SP's AT-ST weapons, 2026-12-12: as the turret)
	BOTH_ATTACK1 //WP_ATST_SIDE
};

int WeaponAltAimAnim[WP_NUM_WEAPONS] =
{
	TORSO_DROPWEAP1, //WP_NONE, //(shouldn't happen)

	TORSO_WEAPONREADY3, //WP_STUN_BATON,
	BOTH_STAND6, //WP_MELEE,
	BOTH_STAND2,  //WP_SABER, //(has its own handling)
	TORSO_WEAPONREADY2, //WP_BRYAR_PISTOL,
	TORSO_WEAPONREADY3, //WP_BLASTER,
	TORSO_WEAPONREADY4, //WP_DISRUPTOR,
	TORSO_WEAPONREADY3, //WP_BOWCASTER,
	TORSO_WEAPONREADY3, //WP_REPEATER,
	TORSO_WEAPONREADY3, //WP_DEMP2,
	TORSO_WEAPONREADY3, //WP_FLECHETTE,
	TORSO_WEAPONREADY3, //WP_ROCKET_LAUNCHER,
	TORSO_WEAPONREADY10, //WP_THERMAL,
	TORSO_WEAPONREADY10, //WP_TRIP_MINE,
	TORSO_WEAPONREADY10, //WP_DET_PACK,
	TORSO_WEAPONREADY4,  //WP_CONCUSSION,
	TORSO_WEAPONREADY3, //WP_DROIDEKA,
	TORSO_WEAPONREADY3, //WP_Z6_ROTARY_CANNON,
	TORSO_WEAPONREADY3, //WP_NOGHRI_STICK,
	TORSO_WEAPONREADY3, //WP_TUSKEN_RIFLE,
	TORSO_WEAPONREADY3, //WP_TUSKEN_STAFF,
	SBD_WEAPON_OUT_STANDING, //WP_BRYAR_OLD,

	//NOT VALID (e.g. should never really be used):
	BOTH_STAND1, //WP_EMPLACED_GUN,
	BOTH_ATTACK1, //WP_TURRET,
	BOTH_ATTACK1, //WP_ATST_MAIN (SP's AT-ST weapons, 2026-12-12: as the turret)
	BOTH_ATTACK1 //WP_ATST_SIDE
};

int WeaponAltAimAnim2[WP_NUM_WEAPONS] =
{
	TORSO_DROPWEAP1, //WP_NONE, //(shouldn't happen)

	TORSO_WEAPONREADY3, //WP_STUN_BATON,
	BOTH_STAND6, //WP_MELEE,
	BOTH_STAND2,  //WP_SABER, //(has its own handling)
	BOTH_DUELPISTOL_FIRE, //WP_BRYAR_PISTOL,
	TORSO_WEAPONREADY3, //WP_BLASTER,
	TORSO_WEAPONREADY4, //WP_DISRUPTOR,
	TORSO_WEAPONREADY3, //WP_BOWCASTER,
	TORSO_WEAPONREADY3, //WP_REPEATER,
	TORSO_WEAPONREADY3, //WP_DEMP2,
	TORSO_WEAPONREADY3, //WP_FLECHETTE,
	TORSO_WEAPONREADY3, //WP_ROCKET_LAUNCHER,
	TORSO_WEAPONREADY10, //WP_THERMAL,
	TORSO_WEAPONREADY10, //WP_TRIP_MINE,
	TORSO_WEAPONREADY10, //WP_DET_PACK,
	TORSO_WEAPONREADY4,  //WP_CONCUSSION,
	TORSO_WEAPONREADY3, //WP_DROIDEKA,
	TORSO_WEAPONREADY3, //WP_Z6_ROTARY_CANNON,
	TORSO_WEAPONREADY3, //WP_NOGHRI_STICK,
	TORSO_WEAPONREADY3, //WP_TUSKEN_RIFLE,
	TORSO_WEAPONREADY3, //WP_TUSKEN_STAFF,
	SBD_WEAPON_OUT_STANDING, //WP_BRYAR_OLD,

	//NOT VALID (e.g. should never really be used):
	BOTH_STAND1, //WP_EMPLACED_GUN,
	BOTH_ATTACK1, //WP_TURRET,
	BOTH_ATTACK1, //WP_ATST_MAIN (SP's AT-ST weapons, 2026-12-12: as the turret)
	BOTH_ATTACK1 //WP_ATST_SIDE
};

int WeaponAimingAnim[WP_NUM_WEAPONS] =
{
	TORSO_DROPWEAP1, //WP_NONE, //(shouldn't happen)

	TORSO_WEAPONREADY4, //WP_STUN_BATON, // (DH 2026-12-10) as the bowcaster, MD9 SP
	BOTH_STAND6, //WP_MELEE,
	BOTH_STAND2,  //WP_SABER, //(has its own handling)
	TORSO_WEAPONREADY2, //WP_BRYAR_PISTOL,
	TORSO_WEAPONREADY4, //WP_BLASTER,
	TORSO_WEAPONREADY4, //WP_DISRUPTOR,
	TORSO_WEAPONREADY4, //WP_BOWCASTER,
	TORSO_WEAPONREADY4, //WP_REPEATER,
	TORSO_WEAPONREADY4, //WP_DEMP2,
	TORSO_WEAPONREADY4, //WP_FLECHETTE,
	TORSO_WEAPONREADY4, //WP_ROCKET_LAUNCHER,
	TORSO_WEAPONREADY10, //WP_THERMAL,
	TORSO_WEAPONREADY10, //WP_TRIP_MINE,
	TORSO_WEAPONREADY10, //WP_DET_PACK,
	TORSO_WEAPONREADY4,  //WP_CONCUSSION,
	TORSO_WEAPONREADY4, //WP_DROIDEKA,
	TORSO_WEAPONREADY3, //WP_Z6_ROTARY_CANNON,
	TORSO_WEAPONREADY3, //WP_NOGHRI_STICK,
	TORSO_WEAPONREADY3, //WP_TUSKEN_RIFLE,
	TORSO_WEAPONREADY3, //WP_TUSKEN_STAFF,
	SBD_WEAPON_OUT_STANDING, //WP_BRYAR_OLD,

	//NOT VALID (e.g. should never really be used):
	BOTH_STAND1, //WP_EMPLACED_GUN,
	BOTH_ATTACK1, //WP_TURRET,
	BOTH_ATTACK1, //WP_ATST_MAIN (SP's AT-ST weapons, 2026-12-12: as the turret)
	BOTH_ATTACK1 //WP_ATST_SIDE
};

int WeaponAimingAnim2[WP_NUM_WEAPONS] =
{
	TORSO_DROPWEAP1, //WP_NONE, //(shouldn't happen)

	TORSO_WEAPONREADY4, //WP_STUN_BATON, // (DH 2026-12-10) as the bowcaster, MD9 SP
	BOTH_STAND6, //WP_MELEE,
	BOTH_STAND2,  //WP_SABER, //(has its own handling)
	BOTH_DUELPISTOL_STAND, //WP_BRYAR_PISTOL,
	TORSO_WEAPONREADY4, //WP_BLASTER,
	TORSO_WEAPONREADY4, //WP_DISRUPTOR,
	TORSO_WEAPONREADY4, //WP_BOWCASTER,
	TORSO_WEAPONREADY4, //WP_REPEATER,
	TORSO_WEAPONREADY4, //WP_DEMP2,
	TORSO_WEAPONREADY4, //WP_FLECHETTE,
	TORSO_WEAPONREADY4, //WP_ROCKET_LAUNCHER,
	TORSO_WEAPONREADY10, //WP_THERMAL,
	TORSO_WEAPONREADY10, //WP_TRIP_MINE,
	TORSO_WEAPONREADY10, //WP_DET_PACK,
	TORSO_WEAPONREADY4,  //WP_CONCUSSION,
	TORSO_WEAPONREADY4, //WP_DROIDEKA,
	TORSO_WEAPONREADY3, //WP_Z6_ROTARY_CANNON,
	TORSO_WEAPONREADY3, //WP_NOGHRI_STICK,
	TORSO_WEAPONREADY3, //WP_TUSKEN_RIFLE,
	TORSO_WEAPONREADY3, //WP_TUSKEN_STAFF,
	SBD_WEAPON_OUT_STANDING, //WP_BRYAR_OLD,

	//NOT VALID (e.g. should never really be used):
	BOTH_STAND1, //WP_EMPLACED_GUN,
	BOTH_ATTACK1, //WP_TURRET,
	BOTH_ATTACK1, //WP_ATST_MAIN (SP's AT-ST weapons, 2026-12-12: as the turret)
	BOTH_ATTACK1 //WP_ATST_SIDE
};

static qboolean BG_FileExists(const char* fileName)
{
	if (fileName && fileName[0])
	{
		fileHandle_t f = NULL_FILE;
		trap->FS_Open(fileName, &f, FS_READ);

		if (f > 0)
		{
			trap->FS_Close(f);
			return qtrue;
		}
	}
	return qfalse;
}

// given a boltmatrix, return in vec a normalised vector for the axis requested in flags
void BG_GiveMeVectorFromMatrix(mdxaBone_t* boltMatrix, int flags, vec3_t vec)
{
	switch (flags)
	{
	case ORIGIN:
		vec[0] = boltMatrix->matrix[0][3];
		vec[1] = boltMatrix->matrix[1][3];
		vec[2] = boltMatrix->matrix[2][3];
		break;
	case POSITIVE_Y:
		vec[0] = boltMatrix->matrix[0][1];
		vec[1] = boltMatrix->matrix[1][1];
		vec[2] = boltMatrix->matrix[2][1];
		break;
	case POSITIVE_X:
		vec[0] = boltMatrix->matrix[0][0];
		vec[1] = boltMatrix->matrix[1][0];
		vec[2] = boltMatrix->matrix[2][0];
		break;
	case POSITIVE_Z:
		vec[0] = boltMatrix->matrix[0][2];
		vec[1] = boltMatrix->matrix[1][2];
		vec[2] = boltMatrix->matrix[2][2];
		break;
	case NEGATIVE_Y:
		vec[0] = -boltMatrix->matrix[0][1];
		vec[1] = -boltMatrix->matrix[1][1];
		vec[2] = -boltMatrix->matrix[2][1];
		break;
	case NEGATIVE_X:
		vec[0] = -boltMatrix->matrix[0][0];
		vec[1] = -boltMatrix->matrix[1][0];
		vec[2] = -boltMatrix->matrix[2][0];
		break;
	case NEGATIVE_Z:
		vec[0] = -boltMatrix->matrix[0][2];
		vec[1] = -boltMatrix->matrix[1][2];
		vec[2] = -boltMatrix->matrix[2][2];
		break;
	default:;
	}
}

/*
================
BG_LegalizedForcePowers

The magical function to end all functions.
This will take the force power string in powerOut and parse through it, then legalize
it based on the supposed rank and spit it into powerOut, returning true if it was legal
to begin with and false if not.
fpDisabled is actually only expected (needed) from the server, because the ui disables
force power selection anyway when force powers are disabled on the server.
================
*/
qboolean BG_LegalizedForcePowers(
	char* power_out,
	const size_t power_out_size,
	const int max_rank,
	const qboolean free_saber,
	const int team_force,
	const int gametype,
	const int fp_disabled)
{
	char power_buf[128] = { 0 };
	char read_buf[128] = { 0 };
	qboolean maintains_validity = qtrue;
	const int power_len = (int)strlen(power_out);
	int i = 0;
	int c = 0;

	int final_powers[NUM_FORCE_POWERS] = { 0 };

	// ----------------------------------------------------------------------
	// Basic validation and initial copy
	// ----------------------------------------------------------------------
	if (power_len >= (int)sizeof(power_buf))
	{
		// Bogus or too-long string: fall back to default powers
		Q_strncpyz(power_buf, DEFAULT_FORCEPOWERS, sizeof(power_buf));
		maintains_validity = qfalse;
	}
	else
	{
		// Copy original string
		Q_strncpyz(power_buf, power_out, sizeof(power_buf));
	}

	// ----------------------------------------------------------------------
	// Start building output: write rank first
	// ----------------------------------------------------------------------
	Q_strncpyz(power_out, va("%i-", max_rank), power_out_size);

	// ----------------------------------------------------------------------
	// Parse side from input string
	// ----------------------------------------------------------------------
	while (i < (int)sizeof(power_buf) && power_buf[i] && power_buf[i] != '-')
	{
		i++;
	}
	i++;

	while (i < (int)sizeof(power_buf) &&
		power_buf[i] &&
		power_buf[i] != '-')
	{
		read_buf[c] = power_buf[i];
		c++;
		i++;
	}
	read_buf[c] = 0;
	i++;

	// read_buf now contains the intended side
	int final_side = atoi(read_buf);

	if (final_side != FORCE_LIGHTSIDE &&
		final_side != FORCE_DARKSIDE)
	{
		// Invalid side: default to dark
		final_side = FORCE_DARKSIDE;
		maintains_validity = qfalse;
	}

	// ----------------------------------------------------------------------
	// Team-based side enforcement
	// ----------------------------------------------------------------------
	if (team_force != 0)
	{
		if (final_side != team_force)
		{
			final_side = team_force;
			// We allow this without marking invalid to avoid punishing configs.
		}
	}

	// ----------------------------------------------------------------------
	// Read force powers from string into final_powers[]
	// ----------------------------------------------------------------------
	c = 0;
	while (i < (int)sizeof(power_buf) &&
		power_buf[i] &&
		power_buf[i] != '\n' &&
		power_buf[i] != '\r' &&
		power_buf[i] >= '0' &&
		power_buf[i] <= '3' &&
		c < NUM_FORCE_POWERS)
	{
		read_buf[0] = power_buf[i];
		read_buf[1] = 0;
		final_powers[c] = atoi(read_buf);
		c++;
		i++;
	}

	// ----------------------------------------------------------------------
	// Side filtering and disabled powers
	// ----------------------------------------------------------------------
	const int allowed_points = forceMasteryPoints[max_rank];

	i = 0;
	while (i < NUM_FORCE_POWERS)
	{
		// Remove powers that don't match our side
		if (final_powers[i] != 0 &&
			force_power_dark_light[i] != 0 &&
			force_power_dark_light[i] != final_side)
		{
			final_powers[i] = 0;
		}

		// Remove powers disabled by server flags
		if (final_powers[i] != 0 &&
			(fp_disabled & (1 << i)) != 0)
		{
			final_powers[i] = 0;
		}

		i++;
	}

	// ----------------------------------------------------------------------
	// Non-team gametypes: remove team powers
	// ----------------------------------------------------------------------
	// (a mission is a team game for them: who has one revives a downed teammate faster - Team Revive, g_target.c)
	if (gametype < GT_TEAM && gametype != GT_SINGLE_PLAYER)
	{
		final_powers[FP_TEAM_HEAL] = 0;
		final_powers[FP_TEAM_FORCE] = 0;
	}

	// ----------------------------------------------------------------------
	// Count used points
	// ----------------------------------------------------------------------
	int used_points = 0;
	i = 0;
	while (i < NUM_FORCE_POWERS)
	{
		int count_down = Com_Clampi(0, NUM_FORCE_POWER_LEVELS, final_powers[i]);

		while (count_down > 0)
		{
			used_points += bgForcePowerCost[i][count_down];

			// Level 1 jump, offense, defense can be free under certain conditions
			if (count_down == 1 &&
				((i == FP_SABER_OFFENSE && free_saber == qtrue) ||
					(i == FP_SABER_DEFENSE && free_saber == qtrue)))
			{
				used_points -= bgForcePowerCost[i][count_down];
			}

			count_down--;
		}

		i++;
	}

	// ----------------------------------------------------------------------
	// If over budget, trim powers according to Raven's heuristic
	// ----------------------------------------------------------------------
	if (used_points > allowed_points)
	{
		int attempted_cycles = 0;
		int power_cycle = 2;
		int min_pow = 0;

		if (free_saber == qtrue)
		{
			min_pow = 1;
		}

		maintains_validity = qfalse;

		while (used_points > allowed_points)
		{
			c = 0;

			while (c < NUM_FORCE_POWERS && used_points > allowed_points)
			{
				if (final_powers[c] != 0 &&
					final_powers[c] < power_cycle)
				{
					// Prefer to remove lower-level powers first
					if (c == FP_SABER_OFFENSE &&
						(final_powers[FP_SABER_DEFENSE] > min_pow ||
							final_powers[FP_SABERTHROW] > 0))
					{
						int which_one = FP_SABERTHROW;

						if (final_powers[which_one] == 0)
						{
							which_one = FP_SABER_DEFENSE;
						}

						while (final_powers[which_one] > 0 &&
							used_points > allowed_points)
						{
							if (final_powers[which_one] > 1 ||
								((which_one != FP_SABER_OFFENSE || free_saber == qfalse) &&
									(which_one != FP_SABER_DEFENSE || free_saber == qfalse)))
							{
								used_points -= bgForcePowerCost[which_one][final_powers[which_one]];
								final_powers[which_one]--;
							}
							else
							{
								break;
							}
						}
					}
					else
					{
						while (final_powers[c] > 0 &&
							used_points > allowed_points)
						{
							if (final_powers[c] > 1 ||
								(c != FP_SABER_OFFENSE || !free_saber) &&
								(c != FP_SABER_DEFENSE || !free_saber))
							{
								used_points -= bgForcePowerCost[c][final_powers[c]];
								final_powers[c]--;
							}
							else
							{
								break;
							}
						}
					}
				}

				c++;
			}

			power_cycle++;
			attempted_cycles++;

			if (attempted_cycles > NUM_FORCE_POWERS)
			{
				// Safety break
				break;
			}
		}

		if (used_points > allowed_points)
		{
			// Wipe all powers except freebies
			i = 0;
			while (i < NUM_FORCE_POWERS)
			{
				final_powers[i] = 0;

				if ((i == FP_SABER_OFFENSE && free_saber == qtrue) ||
					(i == FP_SABER_DEFENSE && free_saber == qtrue))
				{
					final_powers[i] = 1;
				}

				i++;
			}
		}
	}

	// ----------------------------------------------------------------------
	// Free saber: enforce minimum offense/defense
	// ----------------------------------------------------------------------
	if (free_saber == qtrue)
	{
		if (final_powers[FP_SABER_OFFENSE] < 1)
		{
			final_powers[FP_SABER_OFFENSE] = 1;
		}
		if (final_powers[FP_SABER_DEFENSE] < 1)
		{
			final_powers[FP_SABER_DEFENSE] = 1;
		}
	}

	// ----------------------------------------------------------------------
	// Cap all powers to max level
	// ----------------------------------------------------------------------
	i = 0;
	while (i < NUM_FORCE_POWERS)
	{
		if (final_powers[i] > FORCE_LEVEL_3)
		{
			final_powers[i] = FORCE_LEVEL_3;
		}
		i++;
	}

	// ----------------------------------------------------------------------
	// Special handling when powers are disabled
	// ----------------------------------------------------------------------
	if (fp_disabled != 0)
	{
		if ((fp_disabled & (1 << FP_SABER_OFFENSE)) != 0)
		{
			final_powers[FP_SABER_OFFENSE] = 3;
		}
		if ((fp_disabled & (1 << FP_SABER_DEFENSE)) != 0)
		{
			final_powers[FP_SABER_DEFENSE] = 3;
		}
	}

	// ----------------------------------------------------------------------
	// If no saber offense, remove saber defense and throw
	// ----------------------------------------------------------------------
	if (final_powers[FP_SABER_OFFENSE] < 1)
	{
		final_powers[FP_SABER_DEFENSE] = 0;
		final_powers[FP_SABERTHROW] = 0;
	}

	// ----------------------------------------------------------------------
	// Rebuild output string: rank already written, now side and powers
	// ----------------------------------------------------------------------
	Q_strcat(power_out, power_out_size, va("%i-", final_side));

	i = (int)strlen(power_out);
	c = 0;
	while (c < NUM_FORCE_POWERS)
	{
		Q_strncpyz(read_buf, va("%i", final_powers[c]), sizeof(read_buf));
		power_out[i] = read_buf[0];
		c++;
		i++;
	}
	power_out[i] = 0;

	return maintains_validity;
}

/*QUAKED item_***** ( 0 0 0 ) (-16 -16 -16) (16 16 16) suspended
DO NOT USE THIS CLASS, IT JUST HOLDS GENERAL INFORMATION.
The suspended flag will allow items to hang in the air, otherwise they are dropped to the next surface.

If an item is the target of another entity, it will not spawn in until fired.

An item fires all of its targets when it is picked up.  If the toucher can't carry it, the targets won't be fired.

"notfree" if set to 1, don't spawn in free for all games
"notteam" if set to 1, don't spawn in team games
"notsingle" if set to 1, don't spawn in single player games
"wait"	override the default wait before respawning.  -1 = never respawn automatically, which can be used with targeted spawning.
"random" random number of plus or minus seconds varied from the respawn time
"count" override quantity or duration on most items.
*/

gitem_t bg_itemlist[] =
{
	{
		NULL, // classname
		NULL, // pickup_sound
		{
			NULL, // world_model[0]
			NULL, // world_model[1]
			0, 0
		}, // world_model[2],[3]
		NULL, // view_model
	/* icon */ NULL, // icon
	/* pickup */ //NULL,		// pickup_name
	0, // quantity
	IT_BAD, // giType (IT_*)
	0, // giTag
	/* precache */ "", // precaches
	/* sounds */ "", // sounds
	"" // description
},      // leave index 0 alone

//
// Pickups
//

/*QUAKED item_shield_sm_instant (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
Instant shield pickup, restores 25
*/
{
	"item_shield_sm_instant",
	"sound/player/pickupshield.wav",
	{
		"models/map_objects/mp/psd_sm.md3",
		0, 0, 0
	},
	/* view */ NULL,
	/* icon */ "gfx/mp/small_shield",
	/* pickup */ //	"Shield Small",
	25,
	IT_ARMOR,
	1, //special for shield - max on pickup is maxhealth*tag, thus small shield goes up to 100 shield
	/* precache */ "",
	/* sounds */ ""
	"" // description
},

/*QUAKED item_shield_lrg_instant (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
Instant shield pickup, restores 100
*/
{
	"item_shield_lrg_instant",
	"sound/player/pickupshield.wav",
	{
		"models/map_objects/mp/psd.md3",
		0, 0, 0
	},
	/* view */ NULL,
	/* icon */ "gfx/mp/large_shield",
	/* pickup */ //	"Shield Large",
	100,
	IT_ARMOR,
	2, //special for shield - max on pickup is maxhealth*tag, thus large shield goes up to 200 shield
	/* precache */ "",
	/* sounds */ "",
	"" // description
},

/*QUAKED item_medpak_instant (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
Instant medpack pickup, heals 25
*/
{
	"item_medpak_instant",
	"sound/player/pickuphealth.wav",
	{
		"models/map_objects/mp/medpac.md3",
		0, 0, 0
	},
	/* view */ NULL,
	/* icon */ "gfx/hud/i_icon_medkit",
	/* pickup */ //	"Medpack",
	25,
	IT_HEALTH,
	0,
	/* precache */ "",
	/* sounds */ "",
	"" // description
},

//
// ITEMS
//

//////////////////////////////////////////////////////////////////////////////  IT_HOLDABLE START
/*QUAKED item_seeker (.3 .3 1) (-8 -8 -0) (8 8 16) suspended
30 seconds of seeker drone
*/
{
	"item_seeker",
	"sound/weapons/w_pkup.wav",
	{
		"models/items/remote.md3",
		0, 0, 0
	},
	/* view */ NULL,
	/* icon */ "gfx/hud/i_icon_seeker",
	/* pickup */ //	"Seeker Drone",
	120,
	IT_HOLDABLE,
	HI_SEEKER,
	/* precache */ "",
	/* sounds */ "",
	"@MENUS_AN_ATTACK_DRONE_SIMILAR" // description
},

/*QUAKED item_shield (.3 .3 1) (-8 -8 -0) (8 8 16) suspended
Portable shield
*/
{
	"item_shield",
	"sound/weapons/w_pkup.wav",
	{
		"models/map_objects/mp/shield.md3",
		0, 0, 0
	},
	/* view */ NULL,
	/* icon */ "gfx/hud/i_icon_shieldwall",
	/* pickup */ //	"Forcefield",
	120,
	IT_HOLDABLE,
	HI_SHIELD,
	/* precache */ "",
	/* sounds */
	"sound/weapons/detpack/stick.wav sound/movers/doors/forcefield_on.wav sound/movers/doors/forcefield_off.wav sound/movers/doors/forcefield_lp.wav sound/effects/bumpfield.wav",
	"@MENUS_THIS_STATIONARY_ENERGY" // description
},

/*QUAKED item_medpac (.3 .3 1) (-8 -8 -0) (8 8 16) suspended
Bacta canister pickup, heals 25 on use
*/
{
	"item_medpac", //should be item_bacta
	"sound/weapons/w_pkup.wav",
	{
		"models/map_objects/mp/bacta.md3",
		0, 0, 0
	},
	/* view */ NULL,
	/* icon */ "gfx/hud/i_icon_bacta",
	/* pickup */ //	"Bacta Canister",
	25,
	IT_HOLDABLE,
	HI_MEDPAC,
	/* precache */ "",
	/* sounds */ "",
	"@SP_INGAME_BACTA_DESC" // description
},

/*QUAKED item_medpac_big (.3 .3 1) (-8 -8 -0) (8 8 16) suspended
Big bacta canister pickup, heals 50 on use
*/
{
	"item_medpac_big", //should be item_bacta
	"sound/weapons/w_pkup.wav",
	{
		"models/items/big_bacta.md3",
		0, 0, 0
	},
	/* view */ NULL,
	/* icon */ "gfx/hud/i_icon_big_bacta",
	/* pickup */ //	"Bacta Canister",
	25,
	IT_HOLDABLE,
	HI_MEDPAC_BIG,
	/* precache */ "",
	/* sounds */ "",
	"@SP_INGAME_BACTA_DESC" // description
},

/*QUAKED item_binoculars (.3 .3 1) (-8 -8 -0) (8 8 16) suspended
These will be standard equipment on the player - DO NOT PLACE
*/
{
	"item_binoculars",
	"sound/weapons/w_pkup.wav",
	{
		"models/items/binoculars.md3",
		0, 0, 0
	},
	/* view */ NULL,
	/* icon */ "gfx/hud/i_icon_zoom",
	/* pickup */ //	"Binoculars",
	60,
	IT_HOLDABLE,
	HI_BINOCULARS,
	/* precache */ "",
	/* sounds */ "",
	"@SP_INGAME_LA_GOGGLES_DESC" // description
},

/*QUAKED item_sentry_gun (.3 .3 1) (-8 -8 -0) (8 8 16) suspended
Sentry gun inventory pickup.
*/
{
	"item_sentry_gun",
	"sound/weapons/w_pkup.wav",
	{
		"models/items/psgun.glm",
		0, 0, 0
	},
	/* view */ NULL,
	/* icon */ "gfx/hud/i_icon_sentrygun",
	/* pickup */ //	"Sentry Gun",
	120,
	IT_HOLDABLE,
	HI_SENTRY_GUN,
	/* precache */ "",
	/* sounds */ "",
	"@MENUS_THIS_DEADLY_WEAPON_IS" // description
},
//done dont show
/*QUAKED item_jetpack (.3 .3 1) (-8 -8 -0) (8 8 16) suspended
Do not place.
*/
{
	"item_jetpack",
	"sound/weapons/w_pkup.wav",
	{
		"models/items/psgun.glm", //FIXME: no model
		0, 0, 0
	},
	/* view */ NULL,
	/* icon */ "gfx/hud/i_icon_jetpack",
	/* pickup */ //	"Sentry Gun",
	120,
	IT_HOLDABLE,
	HI_JETPACK,
	/* precache */ "effects/boba/jet.efx",
	/* sounds */ "sound/jetpack/ignite.wav sound/jetpack/idle.wav sound/jetpack/thrust.wav",
	"@MENUS_JETPACK_DESC" // description
},

/*QUAKED item_healthdisp (.3 .3 1) (-8 -8 -0) (8 8 16) suspended
Do not place. For siege classes ONLY.
*/
{
	"item_healthdisp",
	"sound/weapons/w_pkup.wav",
	{
		"models/map_objects/mp/bacta.md3", //replace me
		0, 0, 0
	},
	/* view */ NULL,
	/* icon */ "gfx/hud/i_icon_health_disp",
	/* pickup */ //	"Sentry Gun",
	120,
	IT_HOLDABLE,
	HI_HEALTHDISP,
	/* precache */ "",
	/* sounds */ "",
	"" // description
},

/*QUAKED item_ammodisp (.3 .3 1) (-8 -8 -0) (8 8 16) suspended
Do not place. For siege classes ONLY.
*/
{
	"item_ammodisp",
	"sound/weapons/w_pkup.wav",
	{
		"models/map_objects/mp/bacta.md3", //replace me
		0, 0, 0
	},
	/* view */ NULL,
	/* icon */ "gfx/hud/i_icon_ammo_disp",
	/* pickup */ //	"Sentry Gun",
	120,
	IT_HOLDABLE,
	HI_AMMODISP,
	/* precache */ "",
	/* sounds */ "",
	"" // description
},

/*QUAKED item_eweb_holdable (.3 .3 1) (-8 -8 -0) (8 8 16) suspended
Do not place. For siege classes ONLY.
*/
{
	"item_eweb_holdable",
	"sound/interface/shieldcon_empty",
	{
		"models/map_objects/hoth/eweb_model.glm",
		0, 0, 0
	},
	/* view */ NULL,
	/* icon */ "gfx/hud/i_icon_eweb",
	/* pickup */ //	"Sentry Gun",
	120,
	IT_HOLDABLE,
	HI_EWEB,
	/* precache */ "",
	/* sounds */ "",
	"@MENUS_EWEB_DESC" // description
},

/*QUAKED item_seeker (.3 .3 1) (-8 -8 -0) (8 8 16) suspended
30 seconds of seeker drone
*/
{
	"item_cloak",
	"sound/weapons/w_pkup.wav",
	{
		"models/items/psgun.glm", //FIXME: no model
		0, 0, 0
	},
	/* view */ NULL,
	/* icon */ "gfx/hud/i_icon_cloak",
	/* pickup */ //	"Seeker Drone",
	120,
	IT_HOLDABLE,
	HI_CLOAK,
	/* precache */ "",
	/* sounds */ "",
	"@MENUS_CLOAK_DESC" // description
},

{
	"Flamethrower",
	"sound/weapons/w_pkup.wav",
	{
		"models/items/psgun.glm", //FIXME: no model
		0, 0, 0
	},
	/* view */ NULL,
	/* icon */ "gfx/hud/i_icon_flame",
	/* pickup */ //	"Seeker Drone",
	120,
	IT_HOLDABLE,
	HI_FLAMETHROWER,
	/* precache */ "",
	/* sounds */ "",
	"Flamethrower" // description
},

{
	"item_swoop",
	"sound/weapons/w_pkup.wav",
	{
		"models/items/psgun.glm", //FIXME: no model
		0, 0, 0
	},
	/* view */ NULL,
	/* icon */ "gfx/hud/i_icon_swoop",
	/* pickup */ //	"Seeker Drone",
	120,
	IT_HOLDABLE,
	HI_SWOOP,
	/* precache */ "",
	/* sounds */ "",
	"Swoop" // description
},

{
	"item_decca",
	"sound/weapons/w_pkup.wav",
	{
		"models/items/psgun.glm", //FIXME: no model
		0, 0, 0
	},
	/* view */ NULL,
	/* icon */ "gfx/hud/i_icon_droidecca",
	/* pickup */ //	"Seeker Drone",
	120,
	IT_HOLDABLE,
	HI_DROIDEKA,
	/* precache */ "",
	/* sounds */ "",
	"Droidecca" // description
},

/*QUAKED item_shield (.3 .3 1) (-8 -8 -0) (8 8 16) suspended
Portable shield
*/
{
	"item_barrier",
	"sound/weapons/w_pkup.wav",
	{
		"models/items/psgun.glm", //FIXME: no model
		0, 0, 0
	 } ,
	/* view */		NULL,
	/* icon */		"gfx/hud/i_icon_sphereshield",
	/* pickup *///	"Seeker Drone",
	120,
	IT_HOLDABLE,
	HI_SPHERESHIELD,
	/* precache */ "",
	/* sounds */ "",
	"Sphereshield"					// description
},

//done dont show
{
	"item_grapple",
	"sound/weapons/w_pkup.wav",
	{
		"models/items/psgun.glm", //FIXME: no model
		0, 0, 0
	},
	/* view */ NULL,
	/* icon */ "gfx/hud/i_icon_grapple",
	/* pickup */ //	"Seeker Drone",
	120,
	IT_HOLDABLE,
	HI_GRAPPLE,
	/* precache */ "",
	/* sounds */ "",
	"Grapple" // description
},

//////////////////////////////////////////////////////////////////////////////  IT_HOLDABLE END

/*QUAKED item_force_enlighten_light (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
Adds one rank to all Force powers temporarily. Only light jedi can use.
*/
{
	"item_force_enlighten_light",
	"sound/player/enlightenment.wav",
	{
		"models/map_objects/mp/jedi_enlightenment.md3",
		0, 0, 0
	},
	/* view */ NULL,
	/* icon */ "gfx/hud/mpi_jlight",
	/* pickup */ //	"Light Force Enlightenment",
	25,
	IT_POWERUP,
	PW_FORCE_ENLIGHTENED_LIGHT,
	/* precache */ "",
	/* sounds */ "",
	"" // description
},

/*QUAKED item_force_enlighten_dark (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
Adds one rank to all Force powers temporarily. Only dark jedi can use.
*/
{
	"item_force_enlighten_dark",
	"sound/player/enlightenment.wav",
	{
		"models/map_objects/mp/dk_enlightenment.md3",
		0, 0, 0
	},
	/* view */ NULL,
	/* icon */ "gfx/hud/mpi_dklight",
	/* pickup */ //	"Dark Force Enlightenment",
	25,
	IT_POWERUP,
	PW_FORCE_ENLIGHTENED_DARK,
	/* precache */ "",
	/* sounds */ "",
	"" // description
},

/*QUAKED item_force_boon (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
Unlimited Force Pool for a short time.
*/
{
	"item_force_boon",
	"sound/player/boon.wav",
	{
		"models/map_objects/mp/force_boon.md3",
		0, 0, 0
	},
	/* view */ NULL,
	/* icon */ "gfx/hud/mpi_fboon",
	/* pickup */ //	"Force Boon",
	25,
	IT_POWERUP,
	PW_FORCE_BOON,
	/* precache */ "",
	/* sounds */ "",
	"" // description
},

/*QUAKED item_ysalimari (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
A small lizard carried on the player, which prevents the possessor from using any Force power.  However, he is unaffected by any Force power.
*/
{
	"item_ysalimari",
	"sound/player/ysalimari.wav",
	{
		"models/map_objects/mp/ysalimari.md3",
		0, 0, 0
	},
	/* view */ NULL,
	/* icon */ "gfx/hud/mpi_ysamari",
	/* pickup */ //	"Ysalamiri",
	25,
	IT_POWERUP,
	PW_YSALAMIRI,
	/* precache */ "",
	/* sounds */ "",
	"" // description
},

//
// WEAPONS
//

/*QUAKED weapon_stun_baton (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
Don't place this
*/
{
	"weapon_stun_baton",
	"sound/weapons/w_pkup.wav",
	{
		"models/weapons2/stun_baton/baton_w.glm",
		0, 0, 0
	},
	/* view */ "models/weapons2/stun_baton/baton.md3",
	/* icon */ "gfx/hud/w_icon_stunbaton",
	/* pickup */ //	"Stun Baton",
	100,
	IT_WEAPON,
	WP_STUN_BATON,
	/* precache */ "",
	/* sounds */ "",
	"" // description
},

/*QUAKED weapon_melee (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
Don't place this
*/
{
	"weapon_melee",
	"sound/weapons/w_pkup.wav",
	{
		"models/weapons2/stun_baton/baton_w.glm",
		0, 0, 0
	},
	/* view */ "models/weapons2/stun_baton/baton.md3",
	/* icon */ "gfx/hud/w_icon_melee",
	/* pickup */ //	"Stun Baton",
	100,
	IT_WEAPON,
	WP_MELEE,
	/* precache */ "",
	/* sounds */ "",
	"@MENUS_MELEE_DESC" // description
},

/*QUAKED weapon_saber (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
Don't place this
*/
{
	"weapon_saber",
	"sound/weapons/w_pkup.wav",
	{
		DEFAULT_SABER_MODEL,
		0, 0, 0
	},
	/* view */ "models/weapons2/saber/saber_w.md3",
	/* icon */ "gfx/hud/w_icon_lightsaber",
	/* pickup */ //	"Lightsaber",
	100,
	IT_WEAPON,
	WP_SABER,
	/* precache */ "",
	/* sounds */ "",
	"@MENUS_AN_ELEGANT_WEAPON_FOR" // description
},

/*QUAKED weapon_bryar_pistol (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
Don't place this
*/
{
	//"weapon_bryar_pistol",
	"weapon_blaster_pistol",
	"sound/weapons/w_pkup.wav",
	{
		"models/weapons2/blaster_pistol/blaster_pistol_w.glm", //"models/weapons2/briar_pistol/briar_pistol_w.glm",
		0, 0, 0
	},
	/* view */ "models/weapons2/blaster_pistol/blaster_pistol.md3",
	//"models/weapons2/briar_pistol/briar_pistol.md3",
	/* icon */ "gfx/hud/w_icon_blaster_pistol", //"gfx/hud/w_icon_rifle",
	/* pickup */ //	"Bryar Pistol",
	100,
	IT_WEAPON,
	WP_BRYAR_PISTOL,
	/* precache */ "",
	/* sounds */ "",
	"@MENUS_BLASTER_PISTOL_DESC" // description
},

/*QUAKED weapon_concussion_rifle (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
*/
{
	"weapon_concussion_rifle",
	"sound/weapons/w_pkup.wav",
	{
		"models/weapons2/concussion/c_rifle_w.glm",
		0, 0, 0
	},
	/* view */ "models/weapons2/concussion/c_rifle.md3",
	/* icon */ "gfx/hud/w_icon_c_rifle", //"gfx/hud/w_icon_rifle",
	/* pickup */ //	"Concussion Rifle",
	50,
	IT_WEAPON,
	WP_CONCUSSION,
	/* precache */ "",
	/* sounds */ "",
	"@MENUS_CONC_RIFLE_DESC" // description
},

/*QUAKED weapon_droideka (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
Don't place this: the droideka's built in arm blasters (from MovieDuels SP)
*/
{
	"weapon_droideka",
	"sound/weapons/w_pkup.wav",
	{
		"models/weapons2/noweap/noweap.glm",
		0, 0, 0
	},
	/* view */ "models/weapons2/noweap/noweap.md3",
	/* icon */ "gfx/hud/w_icon_droideka",
	/* pickup */ //	"Droideka",
	100,
	IT_WEAPON,
	WP_DROIDEKA,
	/* precache */ "",
	/* sounds */ "",
	"" // description
},

/*QUAKED weapon_z6rotarycannon (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
the Z-6 rotary cannon (from MovieDuels)
*/
{
	"weapon_z6rotarycannon",
	"sound/weapons/w_pkup.wav",
	{
		"models/weapons2/z6_rotary/rotary_cannon_w.glm",
		0, 0, 0
	},
	/* view */ "models/weapons2/z6_rotary/rotary_cannon.md3",
	/* icon */ "gfx/hud/w_icon_z6_rotary_cannon",
	/* pickup */ //	"Z-6 Rotary Cannon",
	100,
	IT_WEAPON,
	WP_Z6_ROTARY_CANNON,
	/* precache */ "",
	/* sounds */ "",
	"" // description
},

/*QUAKED weapon_noghri_stick (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
the noghri stick (from SJE SP)
*/
{
	"weapon_noghri_stick",
	"sound/weapons/w_pkup.wav",
	{
		"models/weapons2/noghri_stick/noghri_stick_w.glm",
		0, 0, 0
	},
	/* view */ "models/weapons2/noghri_stick/noghri_stick.md3",
	/* icon */ "gfx/hud/w_icon_noghri",
	/* pickup */ //	"Noghri Stick",
	100,
	IT_WEAPON,
	WP_NOGHRI_STICK,
	/* precache */ "",
	/* sounds */ "",
	"" // description
},

/*QUAKED weapon_tusken_rifle (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
the tusken rifle (from SJE SP)
*/
{
	"weapon_tusken_rifle",
	"sound/weapons/w_pkup.wav",
	{
		"models/weapons2/tusken_rifle/tusken_rifle_w.glm",
		0, 0, 0
	},
	/* view */ "models/weapons2/tusken_rifle/tusken_rifle.md3",
	/* icon */ "gfx/hud/w_icon_tusken",
	/* pickup */ //	"Tusken Rifle",
	100,
	IT_WEAPON,
	WP_TUSKEN_RIFLE,
	/* precache */ "",
	/* sounds */ "",
	"" // description
},

/*QUAKED weapon_tusken_staff (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
the tusken staff (from SJE SP; SP has no icon for it, the melee one is used)
*/
{
	"weapon_tusken_staff",
	"sound/weapons/w_pkup.wav",
	{
		"models/weapons2/tusken_staff/tusken_staff_w.glm",
		0, 0, 0
	},
	/* view */ "models/weapons2/tusken_staff/tusken_staff.md3",
	/* icon */ "gfx/hud/w_icon_melee",
	/* pickup */ //	"Tusken Staff",
	100,
	IT_WEAPON,
	WP_TUSKEN_STAFF,
	/* precache */ "",
	/* sounds */ "",
	"" // description
},

/*QUAKED weapon_bryar_pistol_old (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
Don't place this
*/
{
	"weapon_sbd_Arm",
	"sound/weapons/SBDarm/cannon_charge.mp3",
	{
		"models/weapons2/noweap/noweap.glm",
		0, 0, 0
	},
	/* view */ "models/weapons2/noweap/noweap.md3",
	/* icon */ "gfx/hud/w_icon_sbdarm", //"gfx/hud/w_icon_rifle",
	/* pickup */ //	"Bryar Pistol",
	100,
	IT_WEAPON,
	WP_BRYAR_OLD, //for superbattledroid now
	/* precache */ "",
	/* sounds */ "",
	"@SP_INGAME_SBD" //for superbattledroid now	// description
},

/*QUAKED weapon_blaster (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
*/
{
	"weapon_blaster",
	"sound/weapons/w_pkup.wav",
	{
		"models/weapons2/blaster_r/blaster_w.glm",
		0, 0, 0
	},
	/* view */ "models/weapons2/blaster_r/blaster.md3",
	/* icon */ "gfx/hud/w_icon_blaster",
	/* pickup */ //	"E11 Blaster Rifle",
	100,
	IT_WEAPON,
	WP_BLASTER,
	/* precache */ "",
	/* sounds */ "",
	"@MENUS_THE_PRIMARY_WEAPON_OF" // description
},

/*QUAKED weapon_disruptor (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
*/
{
	"weapon_disruptor",
	"sound/weapons/w_pkup.wav",
	{
		"models/weapons2/disruptor/disruptor_w.glm",
		0, 0, 0
	},
	/* view */ "models/weapons2/disruptor/disruptor.md3",
	/* icon */ "gfx/hud/w_icon_disruptor",
	/* pickup */ //	"Tenloss Disruptor Rifle",
	100,
	IT_WEAPON,
	WP_DISRUPTOR,
	/* precache */ "",
	/* sounds */ "",
	"@MENUS_THIS_NEFARIOUS_WEAPON" // description
},

/*QUAKED weapon_bowcaster (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
*/
{
	"weapon_bowcaster",
	"sound/weapons/w_pkup.wav",
	{
		"models/weapons2/bowcaster/bowcaster_w.glm",
		0, 0, 0
	},
	/* view */ "models/weapons2/bowcaster/bowcaster.md3",
	/* icon */ "gfx/hud/w_icon_bowcaster",
	/* pickup */ //	"Wookiee Bowcaster",
	100,
	IT_WEAPON,
	WP_BOWCASTER,
	/* precache */ "",
	/* sounds */ "",
	"@MENUS_THIS_ARCHAIC_LOOKING" // description
},

/*QUAKED weapon_repeater (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
*/
{
	"weapon_repeater",
	"sound/weapons/w_pkup.wav",
	{ "models/weapons2/heavy_repeater/heavy_repeater_w.glm", 0, 0, 0 },
	/* view */ "models/weapons2/heavy_repeater/heavy_repeater.md3",
	/* icon */ "gfx/hud/w_icon_repeater",
	/* pickup */ //	"Imperial Heavy Repeater",
	100,
	IT_WEAPON,
	WP_REPEATER,
	/* precache */ "",
	/* sounds */ "",
	"@MENUS_THIS_DESTRUCTIVE_PROJECTILE" // description
},

///*QUAKED weapon_repeater (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
//*/
//	{
//		"weapon_repeater",
//		"sound/weapons/w_pkup.wav",
//        { "models/weapons2/z6_rotary/rotary_cannon_w.glm",0, 0, 0},
///* view */		"models/weapons2/z6_rotary/rotary_cannon.md3",
///* icon */		"gfx/hud/w_icon_repeater",
///* pickup *///	"Imperial Heavy Repeater",
//		100,
//		IT_WEAPON,
//		WP_REPEATER,
///* precache */ "",
///* sounds */ "",
//		"@MENUS_THIS_DESTRUCTIVE_PROJECTILE"					// description
//	},

/*QUAKED weapon_demp2 (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
NOTENOTE This weapon is not yet complete.  Don't place it.
*/
{
	"weapon_demp2",
	"sound/weapons/w_pkup.wav",
	{
		"models/weapons2/demp2/demp2_w.glm",
		0, 0, 0
	},
	/* view */ "models/weapons2/demp2/demp2.md3",
	/* icon */ "gfx/hud/w_icon_demp2",
	/* pickup */ //	"DEMP2",
	100,
	IT_WEAPON,
	WP_DEMP2,
	/* precache */ "",
	/* sounds */ "",
	"@MENUS_COMMONLY_REFERRED_TO" // description
},

/*QUAKED weapon_flechette (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
*/
{
	"weapon_flechette",
	"sound/weapons/w_pkup.wav",
	{
		"models/weapons2/golan_arms/golan_arms_w.glm",
		0, 0, 0
	},
	/* view */ "models/weapons2/golan_arms/golan_arms.md3",
	/* icon */ "gfx/hud/w_icon_flechette",
	/* pickup */ //	"Golan Arms Flechette",
	100,
	IT_WEAPON,
	WP_FLECHETTE,
	/* precache */ "",
	/* sounds */ "",
	"@MENUS_WIDELY_USED_BY_THE_CORPORATE" // description
},

/*QUAKED weapon_rocket_launcher (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
*/
{
	"weapon_rocket_launcher",
	"sound/weapons/w_pkup.wav",
	{
		"models/weapons2/merr_sonn/merr_sonn_w.glm",
		0, 0, 0
	},
	/* view */ "models/weapons2/merr_sonn/merr_sonn.md3",
	/* icon */ "gfx/hud/w_icon_merrsonn",
	/* pickup */ //	"Merr-Sonn Missile System",
	3,
	IT_WEAPON,
	WP_ROCKET_LAUNCHER,
	/* precache */ "",
	/* sounds */ "",
	"@MENUS_THE_PLX_2M_IS_AN_EXTREMELY" // description
},

/*QUAKED ammo_thermal (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
*/
{
	"ammo_thermal",
	"sound/weapons/w_pkup.wav",
	{
		"models/weapons2/thermal/thermal_pu.md3",
		"models/weapons2/thermal/thermal_w.glm", 0, 0
	},
	/* view */ "models/weapons2/thermal/thermal.md3",
	/* icon */ "gfx/hud/w_icon_thermal",
	/* pickup */ //	"Thermal Detonators",
	4,
	IT_AMMO,
	AMMO_THERMAL,
	/* precache */ "",
	/* sounds */ "",
	"@MENUS_THE_THERMAL_DETONATOR" // description
},

/*QUAKED ammo_tripmine (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
*/
{
	"ammo_tripmine",
	"sound/weapons/w_pkup.wav",
	{
		"models/weapons2/laser_trap/laser_trap_pu.md3",
		"models/weapons2/laser_trap/laser_trap_w.glm", 0, 0
	},
	/* view */ "models/weapons2/laser_trap/laser_trap.md3",
	/* icon */ "gfx/hud/w_icon_tripmine",
	/* pickup */ //	"Trip Mines",
	3,
	IT_AMMO,
	AMMO_TRIPMINE,
	/* precache */ "",
	/* sounds */ "",
	"@MENUS_TRIP_MINES_CONSIST_OF" // description
},

/*QUAKED ammo_detpack (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
*/
{
	"ammo_detpack",
	"sound/weapons/w_pkup.wav",
	{
		"models/weapons2/detpack/det_pack_pu.md3", "models/weapons2/detpack/det_pack_proj.glm",
		"models/weapons2/detpack/det_pack_w.glm", 0
	},
	/* view */ "models/weapons2/detpack/det_pack.md3",
	/* icon */ "gfx/hud/w_icon_detpack",
	/* pickup */ //	"Det Packs",
	3,
	IT_AMMO,
	AMMO_DETPACK,
	/* precache */ "",
	/* sounds */ "",
	"@MENUS_A_DETONATION_PACK_IS" // description
},

/*QUAKED weapon_thermal (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
*/
{
	"weapon_thermal",
	"sound/weapons/w_pkup.wav",
	{
		"models/weapons2/thermal/thermal_w.glm", "models/weapons2/thermal/thermal_pu.md3",
		0, 0
	},
	/* view */ "models/weapons2/thermal/thermal.md3",
	/* icon */ "gfx/hud/w_icon_thermal",
	/* pickup */ //	"Thermal Detonator",
	4,
	IT_WEAPON,
	WP_THERMAL,
	/* precache */ "",
	/* sounds */ "",
	"@MENUS_THE_THERMAL_DETONATOR" // description
},

/*QUAKED weapon_trip_mine (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
*/
{
	"weapon_trip_mine",
	"sound/weapons/w_pkup.wav",
	{
		"models/weapons2/laser_trap/laser_trap_w.glm", "models/weapons2/laser_trap/laser_trap_pu.md3",
		0, 0
	},
	/* view */ "models/weapons2/laser_trap/laser_trap.md3",
	/* icon */ "gfx/hud/w_icon_tripmine",
	/* pickup */ //	"Trip Mine",
	3,
	IT_WEAPON,
	WP_TRIP_MINE,
	/* precache */ "",
	/* sounds */ "",
	"@MENUS_TRIP_MINES_CONSIST_OF" // description
},

/*QUAKED weapon_det_pack (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
*/
{
	"weapon_det_pack",
	"sound/weapons/w_pkup.wav",
	{
		"models/weapons2/detpack/det_pack_proj.glm", "models/weapons2/detpack/det_pack_pu.md3",
		"models/weapons2/detpack/det_pack_w.glm", 0
	},
	/* view */ "models/weapons2/detpack/det_pack.md3",
	/* icon */ "gfx/hud/w_icon_detpack",
	/* pickup */ //	"Det Pack",
	3,
	IT_WEAPON,
	WP_DET_PACK,
	/* precache */ "",
	/* sounds */ "",
	"@MENUS_A_DETONATION_PACK_IS" // description
},

/*QUAKED weapon_emplaced (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
*/
{
	"weapon_emplaced",
	"sound/weapons/w_pkup.wav",
	{
		"models/weapons2/blaster_r/blaster_w.glm",
		0, 0, 0
	},
	/* view */ "models/weapons2/blaster_r/blaster.md3",
	/* icon */ "gfx/hud/w_icon_blaster",
	/* pickup */ //	"Emplaced Gun",
	50,
	IT_WEAPON,
	WP_EMPLACED_GUN,
	/* precache */ "",
	/* sounds */ "",
	"" // description
},

//NOTE: This is to keep things from messing up because the turret weapon type isn't real
{
	"weapon_turretwp",
	"sound/weapons/w_pkup.wav",
	{
		"models/weapons2/blaster_r/blaster_w.glm",
		0, 0, 0
	},
	/* view */ "models/weapons2/blaster_r/blaster.md3",
	/* icon */ "gfx/hud/w_icon_blaster",
	/* pickup */ //	"Turret Gun",
	50,
	IT_WEAPON,
	WP_TURRET,
	/* precache */ "",
	/* sounds */ "",
	"" // description
},

//
// AMMO ITEMS
//

/*QUAKED ammo_force (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
SP's force crystal (ext_data/items.dat): a shadowtrooper drops it (g_combat.c G_DropForceCrystal)
*/
{
	"ammo_force",
	"sound/player/enlightenment.wav",
	{
		"models/items/forcegem.md3",
		0, 0, 0
	},
	/* view */ NULL,
	/* icon */ "gfx/hud/forcegem_icon2",
	/* pickup */ //	"Force??",
	100,
	IT_AMMO,
	AMMO_FORCE,
	/* precache */ "",
	/* sounds */ "",
	"" // description
},

/*QUAKED ammo_blaster (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
Ammo for the Bryar and Blaster pistols.
*/
{
	"ammo_blaster",
	"sound/player/pickupenergy.wav",
	{
		"models/items/energy_cell.md3",
		0, 0, 0
	},
	/* view */ NULL,
	/* icon */ "gfx/hud/i_icon_battery",
	/* pickup */ //	"Blaster Pack",
	100,
	IT_AMMO,
	AMMO_BLASTER,
	/* precache */ "",
	/* sounds */ "",
	"" // description
},

/*QUAKED ammo_powercell (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
Ammo for Tenloss Disruptor, Wookie Bowcaster, and the Destructive Electro Magnetic Pulse (demp2 ) guns
*/
{
	"ammo_powercell",
	"sound/player/pickupenergy.wav",
	{
		"models/items/power_cell.md3",
		0, 0, 0
	},
	/* view */ NULL,
	/* icon */ "gfx/mp/ammo_power_cell",
	/* pickup */ //	"Power Cell",
	100,
	IT_AMMO,
	AMMO_POWERCELL,
	/* precache */ "",
	/* sounds */ "",
	"" // description
},

/*QUAKED ammo_metallic_bolts (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
Ammo for Imperial Heavy Repeater and the Golan Arms Flechette
*/
{
	"ammo_metallic_bolts",
	"sound/player/pickupenergy.wav",
	{
		"models/items/metallic_bolts.md3",
		0, 0, 0
	},
	/* view */ NULL,
	/* icon */ "gfx/mp/ammo_metallic_bolts",
	/* pickup */ //	"Metallic Bolts",
	100,
	IT_AMMO,
	AMMO_METAL_BOLTS,
	/* precache */ "",
	/* sounds */ "",
	"" // description
},

/*QUAKED ammo_rockets (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
Ammo for Merr-Sonn portable missile launcher
*/
{
	"ammo_rockets",
	"sound/player/pickupenergy.wav",
	{
		"models/items/rockets.md3",
		0, 0, 0
	},
	/* view */ NULL,
	/* icon */ "gfx/mp/ammo_rockets",
	/* pickup */ //	"Rockets",
	3,
	IT_AMMO,
	AMMO_ROCKETS,
	/* precache */ "",
	/* sounds */ "",
	"" // description
},

/*QUAKED ammo_all (.3 .3 1) (-16 -16 -16) (16 16 16) suspended
DO NOT PLACE in a map, this is only for siege classes that have ammo
dispensing ability
*/
{
	"ammo_all",
	"sound/player/pickupenergy.wav",
	{
		"models/items/battery.md3", //replace me
		0, 0, 0
	},
	/* view */ NULL,
	/* icon */ "gfx/mp/ammo_rockets", //replace me
	/* pickup */ //	"Rockets",
	0,
	IT_AMMO,
	-1,
	/* precache */ "",
	/* sounds */ "",
	"" // description
},

//
// POWERUP ITEMS
//
/*QUAKED team_CTF_redflag (1 0 0) (-16 -16 -16) (16 16 16)
Only in CTF games
*/
{
	"team_CTF_redflag",
	NULL,
	{
		"models/flags/r_flag.md3",
		"models/flags/r_flag_ysal.md3", 0, 0
	},
	/* view */ NULL,
	/* icon */ "gfx/hud/mpi_rflag",
	/* pickup */ //	"Red Flag",
	0,
	IT_TEAM,
	PW_REDFLAG,
	/* precache */ "",
	/* sounds */ "",
	"" // description
},

/*QUAKED team_CTF_blueflag (0 0 1) (-16 -16 -16) (16 16 16)
Only in CTF games
*/
{
	"team_CTF_blueflag",
	NULL,
	{
		"models/flags/b_flag.md3",
		"models/flags/b_flag_ysal.md3", 0, 0
	},
	/* view */ NULL,
	/* icon */ "gfx/hud/mpi_bflag",
	/* pickup */ //	"Blue Flag",
	0,
	IT_TEAM,
	PW_BLUEFLAG,
	/* precache */ "",
	/* sounds */ "",
	"" // description
},

//
// PERSISTANT POWERUP ITEMS
//

/*QUAKED team_CTF_neutralflag (0 0 1) (-16 -16 -16) (16 16 16)
Only in One Flag CTF games
*/
	{
		"team_CTF_neutralflag",
		NULL,
		{
			"models/flags/n_flag.md3",
			0, 0, 0
		},
	/* view */ NULL,
	/* icon */ "icons/iconf_neutral1",
	/* pickup */ //	"Neutral Flag",
	0,
	IT_TEAM,
	PW_NEUTRALFLAG,
	/* precache */ "",
	/* sounds */ "",
	"" // description
},

{
	"item_redcube",
	"sound/player/pickupenergy.wav",
	{
		"models/powerups/orb/r_orb.md3",
		0, 0, 0
	},
	/* view */ NULL,
	/* icon */ "icons/iconh_rorb",
	/* pickup */ //	"Red Cube",
	0,
	IT_TEAM,
	0,
	/* precache */ "",
	/* sounds */ "",
	"" // description
},

{
	"item_bluecube",
	"sound/player/pickupenergy.wav",
	{
		"models/powerups/orb/b_orb.md3",
		0, 0, 0
	},
	/* view */ NULL,
	/* icon */ "icons/iconh_borb",
	/* pickup */ //	"Blue Cube",
	0,
	IT_TEAM,
	0,
	/* precache */ "",
	/* sounds */ "",
	"" // description
},

/*QUAKED item_battery (.3 .3 1) (-8 -8 0) (8 8 16) suspended
SP maps' battery (2026-11-16, DH: "item_battery doesn't have a spawn function" on doom_comm): charges the batteries
(ps.batteryCharge), as SP's ext_data/items.dat item_battery (count 1000). Kept last, the other items keep their index.
*/
{
	"item_battery",
	"sound/player/pickupenergy.wav",
	{
		"models/items/battery.md3",
		0, 0, 0
	},
	/* view */ NULL,
	/* icon */ "gfx/hud/i_icon_battery",
	/* pickup */ //	"Battery",
	1000,
	IT_BATTERY,
	0,
	/* precache */ "",
	/* sounds */ "",
	"" // description
},

/*QUAKED weapon_atst_main / weapon_atst_side (2026-12-11): SP's AT-ST weapons (ext_data/items.dat), not placed in
maps - the AT-ST NPC's. Kept last with item_battery's rule: the other items keep their index.
*/
{
	"weapon_atst_main",
	"sound/weapons/w_pkup.wav",
	{
		"models/weapons2/noweap/noweap.md3",
		0, 0, 0
	},
	/* view */ "models/weapons2/noweap/noweap.md3",
	/* icon */ "gfx/hud/w_icon_atst",
	/* pickup */ //	"AT-ST Main Cannons",
	0,
	IT_WEAPON,
	WP_ATST_MAIN,
	/* precache */ "",
	/* sounds */ "",
	"" // description
},
{
	"weapon_atst_side",
	"sound/weapons/w_pkup.wav",
	{
		"models/weapons2/noweap/noweap.md3",
		0, 0, 0
	},
	/* view */ "models/weapons2/noweap/noweap.md3",
	/* icon */ "gfx/hud/w_icon_atstside",
	/* pickup */ //	"AT-ST Side Guns",
	0,
	IT_WEAPON,
	WP_ATST_SIDE,
	/* precache */ "",
	/* sounds */ "",
	"" // description
},

// end of list marker
{ NULL }
};

int bg_numItems = sizeof bg_itemlist / sizeof bg_itemlist[0] - 1;

float vectoyaw(const vec3_t vec)
{
	float yaw = 0.0f;

	if (vec[YAW] == 0 && vec[PITCH] == 0)
	{
		yaw = 0;
	}
	else
	{
		if (vec[PITCH])
		{
			yaw = atan2(vec[YAW], vec[PITCH]) * 180 / M_PI;
		}
		else if (vec[YAW] > 0)
		{
			yaw = 90;
		}
		else
		{
			yaw = 270;
		}
		if (yaw < 0)
		{
			yaw += 360;
		}
	}

	return yaw;
}

qboolean BG_HasYsalamiri(const int gametype, const playerState_t* ps)
{
	if (gametype == GT_CTY &&
		(ps->powerups[PW_REDFLAG] || ps->powerups[PW_BLUEFLAG]))
	{
		return qtrue;
	}

	if (ps->powerups[PW_YSALAMIRI])
	{
		return qtrue;
	}

	return qfalse;
}
qboolean BG_IsUsingHeavyWeap(const playerState_t* ps);
qboolean BG_IsUsingMediumWeap(const playerState_t* ps);

qboolean BG_CanUseFPNow(const int gametype, const playerState_t* ps, const int time, const forcePowers_t power)
{
	if (BG_HasYsalamiri(gametype, ps))
	{
		return qfalse;
	}

	if (ps->forceRestricted || ps->trueNonJedi)
	{
		return qfalse;
	}

	if (ps->duelInProgress)
	{
		if (power != FP_SABER_OFFENSE && power != FP_SABER_DEFENSE)
		{
			if (!ps->saberLockFrame || power != FP_PUSH)
			{
				return qfalse;
			}
		}
	}

	if (ps->saberLockFrame || ps->saberLockTime > time)
	{
		if (power != FP_PUSH)
		{
			return qfalse;
		}
	}

	if (ps->fallingToDeath)
	{
		return qfalse;
	}

	// Not in a Mission (DH 2026-12-13): SP has every force power with any weapon in hand, and the campaign needs its
	// mind trick to go on (the officer of cairn_assembly, the jailer of doom_detention, the ugnaught of
	// bespin_undercity - every player gets it, g_ICARUScb.c G_MissionGiveMindTrick): a player with a rifle out, or a
	// figure that carries nothing else (Jango, Boba, a trooper), could not trick them and the map went no further
	if ((BG_IsUsingHeavyWeap(ps) //heavy weapons
		|| BG_IsUsingMediumWeap(ps)) //medium weapons
		&& gametype != GT_SINGLE_PLAYER)
	{
		//can't use offensive powers while holding medium/heavy weapons
		switch (power)
		{
		case FP_PUSH:
		case FP_PULL:
		case FP_GRIP:
		case FP_TELEPATHY:
		case FP_LIGHTNING:
		case FP_DRAIN:
			return qfalse;
		default:
			break;
		}
	}

	if (ps->brokenLimbs & 1 << BROKENLIMB_RARM ||
		ps->brokenLimbs & 1 << BROKENLIMB_LARM)
	{
		//powers we can't use with a broken arm
		switch (power)
		{
		case FP_PUSH:
		case FP_PULL:
		case FP_GRIP:
		case FP_LIGHTNING:
		case FP_DRAIN:
			return qfalse;
		default:
			break;
		}
	}

	return qtrue;
}

/*
==============
BG_FindItemForPowerup
==============
*/
gitem_t* BG_FindItemForPowerup(const powerup_t pw)
{
	for (int i = 0; i < bg_numItems; i++)
	{
		if ((bg_itemlist[i].giType == IT_POWERUP ||
			bg_itemlist[i].giType == IT_TEAM) &&
			bg_itemlist[i].giTag == pw)
		{
			return &bg_itemlist[i];
		}
	}

	return NULL;
}

/*
==============
BG_FindItemForHoldable
==============
*/
gitem_t* BG_FindItemForHoldable(const holdable_t pw)
{
	for (int i = 0; i < bg_numItems; i++)
	{
		if (bg_itemlist[i].giType == IT_HOLDABLE && bg_itemlist[i].giTag == pw)
		{
			return &bg_itemlist[i];
		}
	}

	Com_Error(ERR_DROP, "HoldableItem not found");

	return NULL;
}

/*
===============
BG_FindItemForWeapon

===============
*/
gitem_t* BG_FindItemForWeapon(const weapon_t weapon)
{
	for (gitem_t* it = bg_itemlist + 1; it->classname; it++)
	{
		if (it->giType == IT_WEAPON && it->giTag == weapon)
		{
			return it;
		}
	}

	Com_Error(ERR_DROP, "Couldn't find item for weapon %i", weapon);
	return NULL;
}

/*
===============
BG_FindItemForAmmo

===============
*/
gitem_t* BG_FindItemForAmmo(const ammo_t ammo)
{
	for (gitem_t* it = bg_itemlist + 1; it->classname; it++)
	{
		if (it->giType == IT_AMMO && it->giTag == ammo)
		{
			return it;
		}
	}
#endif

	Com_Error(ERR_DROP, "Couldn't find item for ammo %i", ammo);
#ifdef SP_GAME
}

/*
===============
FindItem

===============
*/
gitem_t* FindItem(const char* className)
{
	for (int i = 1; i < bg_numItems; i++)
	{
		if (!Q_stricmp(bg_itemlist[i].classname, className))
			return &bg_itemlist[i];
	}

	return nullptr;
}

/*
================
BG_CanItemBeGrabbed

Returns false if the item should not be picked up.
This needs to be the same for client side prediction and server use.
================
*/
qboolean BG_CanItemBeGrabbed(const entityState_t* ent, const playerState_t* ps)
{
	if (ent->modelindex < 1 || ent->modelindex >= bg_numItems)
	{
#else
	return NULL;
}

/*
===============
BG_FindItem

===============
*/
gitem_t* BG_FindItem(const char* classname)
{
	for (gitem_t* it = bg_itemlist + 1; it->classname; it++)
	{
		if (!Q_stricmp(it->classname, classname))
			return it;
	}

	return NULL;
}

int BG_ProperForceIndex(const int power)
{
	for (int i = 0; i < NUM_FORCE_POWERS; i++)
	{
		if (forcePowerSorted[i] == power)
			return i;
	}

	return -1;
}

void bg_cycle_force(playerState_t* ps, const int direction)
{
	int i = 0, x = 0;
	int foundnext = -1;

	int presel = x = i = ps->fd.forcePowerSelected;

	// no valid force powers
	if (x >= NUM_FORCE_POWERS || x == -1)
		return;

	presel = x = BG_ProperForceIndex(x);

	// get the next/prev power and handle overflow
	if (direction == 1) x++;
	else x--;
	if (x >= NUM_FORCE_POWERS) x = 0;
	if (x < 0) x = NUM_FORCE_POWERS - 1;

	i = forcePowerSorted[x]; //the "sorted" value of this power

	while (x != presel)
	{
		// loop around to the current force power
		if (ps->fd.forcePowersKnown & 1 << i && i != ps->fd.forcePowerSelected)
		{
			// we have this power
			if (i != FP_LEVITATION && i != FP_SABER_OFFENSE && i != FP_SABER_DEFENSE && i != FP_SABERTHROW)
			{
				// it's selectable
				foundnext = i;
				break;
			}
		}

		// get the next/prev power and handle overflow
		if (direction == 1) x++;
		else x--;
		if (x >= NUM_FORCE_POWERS) x = 0;
		if (x < 0) x = NUM_FORCE_POWERS - 1;

		i = forcePowerSorted[x]; //set to the sorted value again
	}

	// if we found one, select it
	if (foundnext != -1)
		ps->fd.forcePowerSelected = foundnext;
}

int BG_GetItemIndexByTag(const int tag, const int type)
{
	//Get the itemlist index from the tag and type
	int i = 0;

	while (i < bg_numItems)
	{
		if (bg_itemlist[i].giTag == tag &&
			bg_itemlist[i].giType == type)
		{
			return i;
		}

		i++;
	}

	return 0;
}

//yeah..
qboolean BG_IsItemSelectable(const int item)
{
	if (item == HI_JETPACK ||
		item == HI_GRAPPLE)
	{
		return qfalse;
	}
	return qtrue;
}

// Jedi Outcast's SP maps (level.is_outcast_map), 2026-11-18: also asked before the level is set up (NPC_stats.c), and by the
// player's game (cgs.laGogglesMap, item 750)
qboolean BG_IsOutcastSPMap(const char* mapname)
{
	static const char* maps[] =
	{
		"kejim_post", "kejim_base", "artus_mine", "artus_detention", "artus_topside", "valley", "yavin_temple",
		"yavin_trial", "ns_streets", "ns_hideout", "ns_starpad", "bespin_undercity", "bespin_streets", "bespin_platform",
		"cairn_bay", "cairn_assembly", "cairn_reactor", "cairn_dock1", "doom_comm", "doom_detention", "doom_shields",
		"yavin_swamp", "yavin_canyon", "yavin_courtyard", "yavin_final", "dtention", "fuelstat", "gromas", "jabship",
		"narshada", "robotics", "secbase", "sewers", "talay", "testbase", "jodemo", "demo"
	};
	int i = 0;

	for (i = 0; i < (int)ARRAY_LEN(maps); i++)
	{
		if (!Q_stricmp(mapname, maps[i]))
		{
			return qtrue;
		}
	}
	return qfalse;
}

void BG_CycleInven(playerState_t* ps, const int direction)
{
	int dont_freeze = 0;

	int i = bg_itemlist[ps->stats[STAT_HOLDABLE_ITEM]].giTag;
	const int original = i;

	if (direction == 1)
	{
		//next
		i++;
		if (i == HI_NUM_HOLDABLE)
		{
			i = 1;
		}
	}
	else
	{
		//previous
		i--;
		if (i == 0)
		{
			i = HI_NUM_HOLDABLE - 1;
		}
	}

	while (i != original)
	{
		//go in a full loop until hitting something, if hit nothing then select nothing
		if (ps->stats[STAT_HOLDABLE_ITEMS] & 1 << i)
		{
			//we have it, select it.
			if (BG_IsItemSelectable(i))
			{
				ps->stats[STAT_HOLDABLE_ITEM] = BG_GetItemIndexByTag(i, IT_HOLDABLE);
				break;
			}
		}

		if (direction == 1)
		{
			//next
			i++;
		}
		else
		{
			//previous
			i--;
		}

		if (i <= 0)
		{
			//wrap around to the last
			i = HI_NUM_HOLDABLE - 1;
		}
		else if (i >= HI_NUM_HOLDABLE)
		{
			//wrap around to the first
			i = 1;
		}

		dont_freeze++;
		if (dont_freeze >= 32)
		{
			//yeah, sure, whatever (it's 2 am and I'm paranoid and can't frickin think)
			break;
		}
	}
}

/*
==================
COM_BitCheck

  Allows bit-wise checks on arrays with more than one item (> 32 bits)
==================
*/
static qboolean COM_BitCheck(const int array[], int bit_num)
{
	int i = 0;
	while (bit_num > 31)
	{
		i++;
		bit_num -= 32;
	}
	if (i >= sizeof array) return qfalse;
	return (array[i] & 1 << bit_num) != 0; // (SA) heh, whoops. :)
}

/*
================
BG_CanItemBeGrabbed

Returns false if the item should not be picked up.
This needs to be the same for client side prediction and server use.
================
*/
pmove_t* pm;

bgEntity_t* pm_entBot = NULL;

// Missions (GT_SINGLE_PLAYER, 2026-11-30): as SP, the player takes a gun with the use key (touching it, holding use);
// the saber and the Bryar pistol are still taken by walking over them (SP's exceptions). Asked by the server's
// Touch_Item (players, not bots), the cgame's pickup prediction (not predicted) and its use icon.
qboolean BG_ItemNeedsUse(const int gametype, const entityState_t* ent)
{
	if (gametype != GT_SINGLE_PLAYER || !ent || ent->modelIndex < 1 || ent->modelIndex >= bg_numItems)
	{
		return qfalse;
	}
	const gitem_t* item = &bg_itemlist[ent->modelIndex];
	return item->giType == IT_WEAPON && item->giTag != WP_SABER && item->giTag != WP_BRYAR_PISTOL ? qtrue : qfalse;
}

qboolean BG_CanItemBeGrabbed(const int gametype, const entityState_t* ent, const playerState_t* ps)
{
	if (ent->modelIndex < 1 || ent->modelIndex >= bg_numItems)
	{
#endif
		Com_Error(ERR_DROP, "BG_CanItemBeGrabbed: index out of range");
	}

#ifdef SP_GAME
	const gitem_t* item = &bg_itemlist[ent->modelindex];

	switch (item->giType)
	{
	case IT_WEAPON:
		// See if we already have this weapon.
	{
		// See if we already have this weapon.
		if (!BG_HasWeapon(ps, item->giTag))
		{
			// Don't have this weapon yet, so pick it up.
			return qtrue;
		}
		if (item->giTag == WP_SABER)
		{
			//always pick up a saber, might be a new one?
			return qtrue;
		}
	}

	// Make sure that we aren't already full on ammo for this weapon
	if (ps->ammo[weaponData[item->giTag].ammoIndex] >= ammoData[weaponData[item->giTag].ammoIndex].max)
	{
		// full, so don't grab the item
		return qfalse;
	}

	return qtrue; // could use more of this type of ammo, so grab the item

	case IT_AMMO:

		if (item->giTag != AMMO_FORCE)
		{
			// since the ammo is the weapon in this case, picking up ammo should actually give you the weapon
			switch (item->giTag)
			{
			case AMMO_THERMAL:
				if (!(ps->stats[STAT_WEAPONS] & 1 << WP_THERMAL))
				{
					return qtrue;
				}
				break;
			case AMMO_DETPACK:
				if (!(ps->stats[STAT_WEAPONS] & 1 << WP_DET_PACK))
				{
					return qtrue;
				}
				break;
			case AMMO_TRIPMINE:
				if (!(ps->stats[STAT_WEAPONS] & 1 << WP_TRIP_MINE))
				{
					return qtrue;
				}
				break;
			default:;
#else
	const gitem_t* item = &bg_itemlist[ent->modelIndex];

	// Nobody picks up SBD gun
	if (item->giType == IT_WEAPON && item->giTag == WP_BRYAR_OLD)
	{
		return qfalse;
	}

	if (!ps)
	{
		return qfalse; // safety
	}

	// (2026-12-22) SP's force crystal (ammo_force): for whoever has the Force and has used some of it - with a saber too
	// (below, a saber user takes no ammo outside the missions). forcePowerMax is not sent to the clients: 100 there
	if (item->giType == IT_AMMO && item->giTag == AMMO_FORCE)
	{
		return !ps->duelInProgress && ps->fd.forcePowersKnown
			&& ps->fd.forcePower < (ps->fd.forcePowerMax > 0 ? ps->fd.forcePowerMax : ammoData[AMMO_FORCE].max) ? qtrue : qfalse;
	}

	/*
	==========================================================
		GLOBAL BOT RESTRICTION:
		These bot classes NEVER pick up weapons.
	==========================================================
	*/
	if (pm_entBot &&
		(pm_entBot->s.botclass == BCLASS_SBD ||
			pm_entBot->s.botclass == BCLASS_WOOKIEMELEE ||
			pm_entBot->s.botclass == BCLASS_FORCE_DARK_NO_SABER ||
			pm_entBot->s.botclass == BCLASS_FORCE_LIGHT_NO_SABER))
	{
		if (item->giType == IT_WEAPON)
		{
			return qfalse;
		}
	}

	/*
	==========================================================
		TRUE JEDI RESTRICTIONS
	==========================================================
	*/
	if (ps->trueJedi)
	{
		if (item->giType != IT_TEAM &&
			item->giType != IT_ARMOR &&
			!(item->giType == IT_WEAPON && item->giTag == WP_SABER) &&
			!(item->giType == IT_HOLDABLE && item->giTag == HI_SEEKER) &&
			!(item->giType == IT_POWERUP && item->giTag != PW_YSALAMIRI))
		{
			return qfalse;
		}
	}
	else if (ps->trueNonJedi)
	{
		if ((item->giType == IT_POWERUP && item->giTag != PW_YSALAMIRI) ||
			(item->giType == IT_HOLDABLE && item->giTag == HI_SEEKER) ||
			(item->giType == IT_WEAPON && item->giTag == WP_SABER))
		{
			return qfalse;
		}
	}

	/*
	==========================================================
		JEDI MASTER / JEDI RESTRICTIONS
	==========================================================
	*/
	if (gametype != GT_JEDIMASTER &&
		gametype != GT_SINGLE_PLAYER &&
		gametype != GT_HOLOCRON &&
		gametype != GT_SIEGE &&
		gametype != GT_CTY)
	{
		if (ps->isJediMaster && (item->giType == IT_WEAPON || item->giType == IT_AMMO))
		{
			return qfalse;
		}

		if (ps->fd.forcePowerLevel[FP_SABER_OFFENSE] >= FORCE_LEVEL_1 &&
			(item->giType == IT_WEAPON || item->giType == IT_AMMO || item->giType == IT_HEALTH))
		{
			return qfalse;
		}

		if (ps->weapon == WP_SABER &&
			(item->giType == IT_WEAPON || item->giType == IT_AMMO || item->giType == IT_HEALTH))
		{
			return qfalse;
		}
	}

	// SBD weapon restriction (redundant but preserved)
	if (item->giType == IT_WEAPON && item->giTag == WP_BRYAR_OLD)
	{
		return qfalse;
	}

	// Weapon restriction for players holding WP_BRYAR_OLD
	if (ps->weapon == WP_BRYAR_OLD)
	{
		return qfalse;
	}

	// No pickups during duel
	if (ps->duelInProgress)
	{
		return qfalse;
	}

	/*
	==========================================================
		ITEM TYPE SWITCH
	==========================================================
	*/
	switch (item->giType)
	{
	case IT_WEAPON:
	{
		if (ent->generic1 == ps->clientNum && ent->powerups)
		{
			return qfalse;
		}

		if (gametype != GT_JEDIMASTER &&
			gametype != GT_SINGLE_PLAYER &&
			gametype != GT_HOLOCRON &&
			gametype != GT_SIEGE &&
			gametype != GT_CTY)
		{
			if (item->giTag == WP_BRYAR_OLD)
			{
				return qfalse;
			}

			if (pm_entBot &&
				(pm_entBot->s.botclass == BCLASS_SBD ||
					pm_entBot->s.botclass == BCLASS_WOOKIEMELEE ||
					pm_entBot->s.botclass == BCLASS_FORCE_DARK_NO_SABER ||
					pm_entBot->s.botclass == BCLASS_FORCE_LIGHT_NO_SABER))
			{
				return qfalse;
			}
		}

		if (gametype == GT_SINGLE_PLAYER)
		{
			const int ammo_index = weaponData[item->giTag].ammoIndex;

			if (BG_HasWeapon(ps->stats, item->giTag) &&
				ps->ammo[ammo_index] >= ammoData[ammo_index].max &&
				item->giTag != WP_THERMAL &&
				item->giTag != WP_TRIP_MINE &&
				item->giTag != WP_DET_PACK)
			{
				return qfalse;
			}
		}
		else
		{
			if (!(ent->eFlags & EF_DROPPEDWEAPON) &&
				(BG_HasWeapon(ps->stats, item->giTag)) &&
				item->giTag != WP_THERMAL &&
				item->giTag != WP_TRIP_MINE &&
				item->giTag != WP_DET_PACK)
			{
				return qfalse;
			}
		}

		if (item->giTag == WP_THERMAL ||
			item->giTag == WP_TRIP_MINE ||
			item->giTag == WP_DET_PACK)
		{
			const int ammo_index = weaponData[item->giTag].ammoIndex;

			if (ps->ammo[ammo_index] >= ammoData[ammo_index].max &&
				(BG_HasWeapon(ps->stats, item->giTag)))
			{
				return qfalse;
			}
		}

		return qtrue;
	}

	case IT_AMMO:
		if (item->giTag == -1)
		{
			return qtrue;
#endif
			}

			if (ps->ammo[item->giTag] >= ammoData[item->giTag].max) // checkme
			{
				return qfalse; // can't hold any more
			}

#ifdef SP_GAME
		}
		else
		{
			if (ps->forcePower >= ammoData[item->giTag].max * 2)
			{
				return qfalse; // can't hold any more
			}
		}
#else
		if (pm_entBot &&
			(pm_entBot->s.botclass == BCLASS_SBD ||
				pm_entBot->s.botclass == BCLASS_WOOKIEMELEE ||
				pm_entBot->s.botclass == BCLASS_FORCE_DARK_NO_SABER ||
				pm_entBot->s.botclass == BCLASS_FORCE_LIGHT_NO_SABER))
		{
			return qfalse;
		}
#endif

		return qtrue;

	case IT_ARMOR:
		// we also clamp armor to the maxhealth for handicapping
		if (ps->stats[STAT_ARMOR] >= ps->stats[STAT_MAX_HEALTH])
		{
			return qfalse;
		}
		return qtrue;

	case IT_HEALTH:
#ifdef SP_GAME
		if (ps->forcePowersActive & 1 << FP_RAGE)
		{
			//ragers can't use health
			return qfalse;
		}
#else
		if (ps->fd.forcePowersActive & (1 << FP_RAGE))
		{
			return qfalse;
		}

		if (item->quantity == 5 || item->quantity == 100)
		{
			if (ps->stats[STAT_HEALTH] >= ps->stats[STAT_MAX_HEALTH] * 2)
			{
				return qfalse;
			}
			return qtrue;
		}
#endif
		// don't pick up if already at max
		if (ps->stats[STAT_HEALTH] >= ps->stats[STAT_MAX_HEALTH])
		{
			return qfalse;
		}
		return qtrue;

#ifdef SP_GAME
	case IT_BATTERY:
		// don't pick up if already at max
		if (ps->batteryCharge >= MAX_BATTERIES)
		{
			return qfalse;
		}
		return qtrue;

	case IT_HOLOCRON:
		// pretty lame but for now you can always pick these up
		return qtrue;

	case IT_HOLDABLE:
		if (item->giTag >= INV_ELECTROBINOCULARS && item->giTag <= INV_SENTRY)
		{
			// hardcoded--can only pick up five of any holdable
			if (ps->inventory[item->giTag] >= 5)
			{
				return qfalse;
			}
		}
		return qtrue;

	default:
		break;
	}

	return qfalse;
}

//======================================================================

/*
================
EvaluateTrajectory

================
*/
void EvaluateTrajectory(const trajectory_t* tr, int atTime, vec3_t result)
{
	float deltaTime = 0.0f;
	float phase = 0.0f;

	switch (tr->trType)
	{
	case TR_STATIONARY:
	case TR_INTERPOLATE:
		VectorCopy(tr->trBase, result);
		break;
	case TR_LINEAR:
		deltaTime = (atTime - tr->trTime) * 0.001F; // milliseconds to seconds
		VectorMA(tr->trBase, deltaTime, tr->trDelta, result);
		break;
	case TR_SINE:
		deltaTime = (atTime - tr->trTime) / static_cast<float>(tr->trDuration);
		phase = sin(deltaTime * M_PI * 2);
		VectorMA(tr->trBase, phase, tr->trDelta, result);
		break;
	case TR_LINEAR_STOP:
		if (atTime > tr->trTime + tr->trDuration)
		{
			atTime = tr->trTime + tr->trDuration;
		}
		//old totally linear
		deltaTime = (atTime - tr->trTime) * 0.001F; // milliseconds to seconds
		if (deltaTime < 0)
		{
			//going past the total duration
			deltaTime = 0;
		}
		VectorMA(tr->trBase, deltaTime, tr->trDelta, result);
		break;
	case TR_NONLINEAR_STOP:
		if (atTime > tr->trTime + tr->trDuration)
		{
			atTime = tr->trTime + tr->trDuration;
		}
		//new slow-down at end
		if (atTime - tr->trTime > tr->trDuration || atTime - tr->trTime <= 0)
		{
			deltaTime = 0;
		}
		else
		{
			//FIXME: maybe scale this somehow?  So that it starts out faster and stops faster?
			deltaTime = tr->trDuration * 0.001f * cos(DEG2RAD(
				90.0f - 90.0f * (static_cast<float>(atTime) - tr->trTime) / static_cast<float>(tr->trDuration)));
		}
		VectorMA(tr->trBase, deltaTime, tr->trDelta, result);
		break;
	case TR_GRAVITY:
		deltaTime = (atTime - tr->trTime) * 0.001F; // milliseconds to seconds
		VectorMA(tr->trBase, deltaTime, tr->trDelta, result);
		result[2] -= 0.5F * g_gravity->value * deltaTime * deltaTime; //DEFAULT_GRAVITY
		break;
	default:
		Com_Error(ERR_DROP, "EvaluateTrajectory: unknown trType: %i", tr->trTime);
	}
}

/*
================
EvaluateTrajectoryDelta

Returns current speed at given time
================
*/
void EvaluateTrajectoryDelta(const trajectory_t* tr, const int atTime, vec3_t result)
{
	float deltaTime = 0.0f;
	float phase = 0.0f;

	switch (tr->trType)
	{
	case TR_STATIONARY:
	case TR_INTERPOLATE:
		VectorClear(result);
		break;
	case TR_LINEAR:
		VectorCopy(tr->trDelta, result);
		break;
	case TR_SINE:
		deltaTime = (atTime - tr->trTime) / static_cast<float>(tr->trDuration);
		phase = cos(deltaTime * M_PI * 2); // derivative of sin = cos
		phase *= 0.5;
		VectorScale(tr->trDelta, phase, result);
		break;
	case TR_LINEAR_STOP:
		if (atTime > tr->trTime + tr->trDuration)
		{
			VectorClear(result);
			return;
		}
		VectorCopy(tr->trDelta, result);
		break;
	case TR_NONLINEAR_STOP:
		if (atTime - tr->trTime > tr->trDuration || atTime - tr->trTime <= 0)
		{
			VectorClear(result);
			return;
		}
		deltaTime = tr->trDuration * 0.001f * cos(
			DEG2RAD(90.0f - 90.0f * (static_cast<float>(atTime) - tr->trTime) / static_cast<float>(tr->trDuration)));
		VectorScale(tr->trDelta, deltaTime, result);
		break;
	case TR_GRAVITY:
		deltaTime = (atTime - tr->trTime) * 0.001F; // milliseconds to seconds
		VectorCopy(tr->trDelta, result);
		result[2] -= g_gravity->value * deltaTime; // DEFAULT_GRAVITY
		break;
	default:
		Com_Error(ERR_DROP, "EvaluateTrajectoryDelta: unknown trType: %i", tr->trTime);
	}
}

/*
===============
AddEventToPlayerstate

Handles the sequence numbers
===============
*/
void AddEventToPlayerstate(const int newEvent, const int eventParm, playerState_t* ps)
{
	ps->events[ps->eventSequence & MAX_PS_EVENTS - 1] = newEvent;
	ps->eventParms[ps->eventSequence & MAX_PS_EVENTS - 1] = eventParm;
	ps->eventSequence++;
}

/*
===============
CurrentPlayerstateEvent

===============
*/
int CurrentPlayerstateEvent(const playerState_t* ps)
{
	return ps->events[ps->eventSequence - 1 & MAX_PS_EVENTS - 1];
}

/*
========================
PlayerStateToEntityState

This is done after each set of usercmd_t on the server,
and after local prediction on the client
========================
*/
void PlayerStateToEntityState(playerState_t* ps, entityState_t* s)
{
	if (ps->pm_type == PM_INTERMISSION || ps->pm_type == PM_SPECTATOR)
	{
		s->eType = ET_INVISIBLE;
	}
	else
	{
		s->eType = ET_PLAYER;
	}

	s->number = ps->clientNum;

	s->pos.trType = TR_INTERPOLATE;
	VectorCopy(ps->origin, s->pos.trBase);

	s->apos.trType = TR_INTERPOLATE;
	VectorCopy(ps->viewangles, s->apos.trBase);

	s->angles2[YAW] = ps->movementDir;
	s->legsAnim = ps->legsAnim;
	s->torsoAnim = ps->torsoAnim;
	s->clientNum = ps->clientNum; // ET_PLAYER looks here instead of at number
	// so corpses can also reference the proper config
	s->eFlags = ps->eFlags;
	s->eFlags2 = ps->eFlags2;

	// new sabre stuff
	s->saberActive = ps->SaberActive(); //WHY is this on the entityState_t, too???
	s->saberInFlight = ps->saberInFlight;

	// NOTE: Although we store this stuff locally on a vehicle, who's to say we
	// can't bring back these variables and fill them at the appropriate time? -Aurelio
	// We need to bring these in from the vehicle NPC.
	if (g_entities[ps->clientNum].client && g_entities[ps->clientNum].client->NPC_class == CLASS_VEHICLE && g_entities
		[
			ps->clientNum].NPC)
	{
		const Vehicle_t* p_veh = g_entities[ps->clientNum].m_pVehicle;
		s->vehicleArmor = p_veh->m_iArmor;
		VectorCopy(p_veh->m_vOrientation, s->vehicleAngles);
	}

	s->vehicleModel = ps->vehicleModel;

	s->weapon = ps->weapon;
	s->weaponVariant = ps->weaponVariant; // weapon variant (2026-10-31)
	s->groundEntityNum = ps->groundEntityNum;
	s->ManualBlockingFlags = ps->ManualBlockingFlags; //Blockingflag on OK
	s->ManualBlockingTime = ps->ManualBlockingTime; //Blocking time 1 on
	s->ManualblockStartTime = ps->ManualblockStartTime; //Blocking 2
	s->Manual_m_blockingTime = ps->Manual_m_blockingTime;

	s->BoltblockStartTime = ps->BoltblockStartTime; //Blocking 2

	s->respectingtime = ps->respectingtime;
	s->respectingstartTime = ps->respectingstartTime;
	s->respectinglaststartTime = ps->respectinglaststartTime;

	s->gesturingtime = ps->gesturingtime;
	s->gesturingstartTime = ps->gesturingstartTime;
	s->gesturinglaststartTime = ps->gesturinglaststartTime;

	s->surrendertimeplayer = ps->surrendertimeplayer;
	s->surrenderstartTime = ps->surrenderstartTime;
	s->surrenderlaststartTime = ps->surrenderlaststartTime;

	s->dashstartTime = ps->dashstartTime;
	s->dashlaststartTime = ps->dashlaststartTime;
	s->Dash_Count = ps->Dash_Count;
	s->Dash_NPC_Count = ps->Dash_NPC_Count;

	s->kickstartTime = ps->kickstartTime;
	s->kicklaststartTime = ps->kicklaststartTime;

	s->grappletimeplayer = ps->grappletimeplayer;
	s->grapplestartTime = ps->grapplestartTime;
	s->grapplelaststartTime = ps->grapplelaststartTime;

	s->communicatingflags = ps->communicatingflags;

	s->PlayerEffectFlags = ps->PlayerEffectFlags;
	s->genericenemyindex = ps->genericenemyindex;

	s->MeleeblockStartTime = ps->MeleeblockStartTime; //Blocking 2
	s->BoltstasisStartTime = ps->BoltstasisStartTime; //Blocking 6
	s->MeleeblockLastStartTime = ps->MeleeblockLastStartTime; //Blocking 3

	s->DodgeStartTime = ps->DodgeStartTime; //Blocking 2
	s->DodgeLastStartTime = ps->DodgeLastStartTime; //Blocking 3

	s->userInt3 = ps->userInt3;

	s->hackingTime = ps->hackingTime;
	s->hackingBaseTime = ps->hackingBaseTime;

	s->speed = ps->speed;

	s->SaberSmashStartTime = ps->SaberSmashStartTime;
	s->SaberSmashLastStartTime = ps->SaberSmashLastStartTime;
	s->Smash_Count = ps->Smash_Count;

	s->powerups = 0;
	for (int i = 0; i < MAX_POWERUPS; i++)
	{
		if (ps->powerups[i])
		{
			s->powerups |= 1 << i;
		}
	}
#if 0
	if (ps->externalEvent) {
		s->event = ps->externalEvent;
		s->eventParm = ps->externalEventParm;
	}
	else {
		int		seq;

		seq = (ps->eventSequence - 1) & (MAX_PS_EVENTS - 1);
		s->event = ps->events[seq] | ((ps->eventSequence & 3) << 8);
		s->eventParm = ps->eventParms[seq];
	}

	// show some roll in the body based on velocity and angle
	if (ps->stats[STAT_HEALTH] > 0) {
		vec3_t		right;
		float		sign;
		float		side;
		float		value;

		AngleVectors(ps->viewangles, NULL, right, NULL);

		side = DotProduct(ps->velocity, right);
		sign = side < 0 ? -1 : 1;
		side = fabs(side);

		value = 2;	// g_rollangle->value;

		if (side < 200 /* g_rollspeed->value */)
			side = side * value / 200; // g_rollspeed->value;
		else
			side = value;

		s->angles[ROLL] = (int)(side * sign * 4);
	}
#endif
}
#else
	case IT_POWERUP:
		if (ps->powerups[PW_YSALAMIRI] && item->giTag != PW_YSALAMIRI)
		{
			return qfalse;
		}
		return qtrue;

	case IT_TEAM:
		if (gametype == GT_CTF || gametype == GT_CTY)
		{
			if (ps->persistant[PERS_TEAM] == TEAM_RED)
			{
				if (item->giTag == PW_BLUEFLAG ||
					(item->giTag == PW_REDFLAG && ent->model_index2) ||
					(item->giTag == PW_REDFLAG && ps->powerups[PW_BLUEFLAG]))
				{
					return qtrue;
				}
			}
			else if (ps->persistant[PERS_TEAM] == TEAM_BLUE)
			{
				if (item->giTag == PW_REDFLAG ||
					(item->giTag == PW_BLUEFLAG && ent->model_index2) ||
					(item->giTag == PW_BLUEFLAG && ps->powerups[PW_REDFLAG]))
				{
					return qtrue;
				}
			}
		}
		return qfalse;

	case IT_HOLDABLE:
		if (ps->stats[STAT_HOLDABLE_ITEMS] & (1 << item->giTag))
		{
			return qfalse;
		}
		return qtrue;

	case IT_BATTERY: // (item_battery, 2026-11-16)
		return ps->batteryCharge < MAX_BATTERIES ? qtrue : qfalse;

	case IT_BAD:
		Com_Error(ERR_DROP, "BG_CanItemBeGrabbed: IT_BAD");
		break;

	default:
#ifndef NDEBUG
		Com_Printf("BG_CanItemBeGrabbed: unknown enum %d\n", item->giType);
#endif
		break;
	}

	return qfalse;
}
void BG_EvaluateTrajectory(const trajectory_t* tr, int at_time, vec3_t result);
#endif

/*
============
BG_PlayerTouchesItem

Items can be picked up without actually touching their physical bounds
============
*/
qboolean BG_PlayerTouchesItem(const playerState_t* ps, const entityState_t* item, const int atTime)
{
#ifdef SP_GAME
	vec3_t origin = { 0.0f };

	EvaluateTrajectory(&item->pos, atTime, origin);
#else
	vec3_t origin = { 0 };

	BG_EvaluateTrajectory(&item->pos, atTime, origin);
#endif

	// we are ignoring ducked differences here
	if (ps->origin[0] - origin[0] > 44
		|| ps->origin[0] - origin[0] < -50
		|| ps->origin[1] - origin[1] > 36
		|| ps->origin[1] - origin[1] < -36
		|| ps->origin[2] - origin[2] > 36
		|| ps->origin[2] - origin[2] < -36)
	{
		return qfalse;
	}

	return qtrue;
}

#ifndef SP_GAME
//======================================================================

/*
================
BG_EvaluateTrajectory

================
*/
void BG_EvaluateTrajectory(const trajectory_t* tr, int at_time, vec3_t result)
{
	float delta_time = 0.0f;
	float phase = 0.0f;

	switch (tr->trType)
	{
	case TR_STATIONARY:
	case TR_INTERPOLATE:
		VectorCopy(tr->trBase, result);
		break;
	case TR_LINEAR:
		delta_time = ((double)at_time - tr->trTime) * 0.001; // milliseconds to seconds
		VectorMA(tr->trBase, delta_time, tr->trDelta, result);
		break;
	case TR_SINE:
		delta_time = (at_time - tr->trTime) / (float)tr->trDuration;
		phase = sin(delta_time * M_PI * 2);
		VectorMA(tr->trBase, phase, tr->trDelta, result);
		break;
	case TR_LINEAR_STOP:
		if (at_time > tr->trTime + tr->trDuration)
		{
			at_time = tr->trTime + tr->trDuration;
		}
		delta_time = ((double)at_time - tr->trTime) * 0.001; // milliseconds to seconds
		if (delta_time < 0)
		{
			delta_time = 0;
		}
		VectorMA(tr->trBase, delta_time, tr->trDelta, result);
		break;
	case TR_NONLINEAR_STOP:
		if (at_time > tr->trTime + tr->trDuration)
		{
			at_time = tr->trTime + tr->trDuration;
		}
		//new slow-down at end
		if (at_time - tr->trTime > tr->trDuration || at_time - tr->trTime <= 0)
		{
			delta_time = 0;
		}
		else
		{
			//FIXME: maybe scale this somehow?  So that it starts out faster and stops faster?
			delta_time = tr->trDuration * 0.001f * (float)cos(
				DEG2RAD(90.0f - 90.0f * (float)(at_time - tr->trTime) / (float)tr->trDuration));
		}
		VectorMA(tr->trBase, delta_time, tr->trDelta, result);
		break;
	case TR_GRAVITY:
		delta_time = ((double)at_time - tr->trTime) * 0.001; // milliseconds to seconds
		VectorMA(tr->trBase, delta_time, tr->trDelta, result);
		result[2] -= 0.5 * DEFAULT_GRAVITY * delta_time * delta_time; // FIXME: local gravity...
		break;
	default:
#ifdef _GAME
		Com_Error(ERR_DROP, "BG_EvaluateTrajectory: [ GAME] unknown trType: %i", tr->trType);
#else
		Com_Error(ERR_DROP, "BG_EvaluateTrajectory: [CGAME] unknown trType: %i", tr->trType);
#endif
		break;
	}
}

/*
================
BG_EvaluateTrajectoryDelta

For determining velocity at a given time
================
*/
void BG_EvaluateTrajectoryDelta(const trajectory_t* tr, const int at_time, vec3_t result)
{
	float delta_time = 0.0f;
	float phase = 0.0f;

	switch (tr->trType)
	{
	case TR_STATIONARY:
	case TR_INTERPOLATE:
		VectorClear(result);
		break;
	case TR_LINEAR:
		VectorCopy(tr->trDelta, result);
		break;
	case TR_SINE:
		delta_time = (at_time - tr->trTime) / (float)tr->trDuration;
		phase = cos(delta_time * M_PI * 2); // derivative of sin = cos
		phase *= 0.5;
		VectorScale(tr->trDelta, phase, result);
		break;
	case TR_LINEAR_STOP:
		if (at_time > tr->trTime + tr->trDuration)
		{
			VectorClear(result);
			return;
		}
		VectorCopy(tr->trDelta, result);
		break;
	case TR_NONLINEAR_STOP:
		if (at_time - tr->trTime > tr->trDuration || at_time - tr->trTime <= 0)
		{
			VectorClear(result);
			return;
		}
		delta_time = tr->trDuration * 0.001f * (float)cos(
			DEG2RAD(90.0f - 90.0f * (float)(at_time - tr->trTime) / (float)tr->trDuration));
		VectorScale(tr->trDelta, delta_time, result);
		break;
	case TR_GRAVITY:
		delta_time = ((double)at_time - tr->trTime) * 0.001; // milliseconds to seconds
		VectorCopy(tr->trDelta, result);
		result[2] -= DEFAULT_GRAVITY * delta_time; // FIXME: local gravity...
		break;
	default:
#ifdef _GAME
		Com_Error(ERR_DROP, "BG_EvaluateTrajectoryDelta: [ GAME] unknown trType: %i", tr->trType);
#else
		Com_Error(ERR_DROP, "BG_EvaluateTrajectoryDelta: [CGAME] unknown trType: %i", tr->trType);
#endif
		break;
	}
}

const char* eventnames[] = {
	"EV_NONE",

	"EV_CLIENTJOIN",

	"EV_FOOTSTEP",
	"EV_FOOTSTEP_METAL",
	"EV_FOOTSPLASH",
	"EV_FOOTWADE",
	"EV_SWIM",

	"EV_STEP_4",
	"EV_STEP_8",
	"EV_STEP_12",
	"EV_STEP_16",

	"EV_FALL",

	"EV_JUMP_PAD", // boing sound at origin", jump sound on player

	"EV_GHOUL2_MARK", //create a projectile impact mark on something with a client-side g2 instance.

	"EV_GLOBAL_DUEL",
	"EV_PRIVATE_DUEL",

	"EV_JUMP",
	"EV_ROLL",
	"EV_WATER_TOUCH", // foot touches
	"EV_WATER_LEAVE", // foot leaves
	"EV_WATER_UNDER", // head touches
	"EV_WATER_CLEAR", // head leaves
	"EV_WATER_GURP1", // head leaves
	"EV_WATER_GURP2", // head leaves
	"EV_WATER_DROWN", // head leaves
	"EV_LAVA_TOUCH", // head leaves
	"EV_LAVA_LEAVE", // head leaves
	"EV_LAVA_UNDER", // head leaves

	"EV_ITEM_PICKUP", // normal item pickups are predictable
	"EV_GLOBAL_ITEM_PICKUP", // powerup / team sounds are broadcast to everyone

	"EV_VEH_FIRE",

	"EV_NOAMMO",
	"EV_CHANGE_WEAPON",
	"EV_FIRE_WEAPON",
	"EV_ALTFIRE",
	"EV_SABER_ATTACK",
	"EV_SABER_HIT",
	"EV_SABER_BLOCK",
	"EV_SABER_BODY_HIT",
	"EV_SABER_CLASHFLARE",
	"EV_SABER_SLAM",
	"EV_SABER_UNHOLSTER",
	"EV_BECOME_JEDIMASTER",
	"EV_DISRUPTOR_MAIN_SHOT",
	"EV_DISRUPTOR_SNIPER_SHOT",
	"EV_DISRUPTOR_SNIPER_MISS",
	"EV_DISRUPTOR_HIT",
	"EV_DISRUPTOR_ZOOMSOUND",

	"EV_PREDEFSOUND",

	"EV_TEAM_POWER",

	"EV_SCREENSHAKE",

	"EV_BLOCKSHAKE",

	"EV_LOCALTIMER",

	"EV_SLAMTIMER",

	"EV_DASHTIMER",

	"EV_USE", // +Use key

	"EV_USE_ITEM0",
	"EV_USE_ITEM1",
	"EV_USE_ITEM2",
	"EV_USE_ITEM3",
	"EV_USE_ITEM4",
	"EV_USE_ITEM5",
	"EV_USE_ITEM6",
	"EV_USE_ITEM7",
	"EV_USE_ITEM8",
	"EV_USE_ITEM9",
	"EV_USE_ITEM10",
	"EV_USE_ITEM11",
	"EV_USE_ITEM12",
	"EV_USE_ITEM13",
	"EV_USE_ITEM14",
	"EV_USE_ITEM15",
	"EV_USE_ITEM16",

	"EV_ITEMUSEFAIL",

	"EV_ITEM_RESPAWN",
	"EV_ITEM_POP",
	"EV_PLAYER_TELEPORT_IN",
	"EV_PLAYER_TELEPORT_OUT",

	"EV_GRENADE_BOUNCE", // eventParm will be the soundindex
	"EV_MISSILE_STICK",

	"EV_PLAY_EFFECT",
	"EV_PLAY_EFFECT_ID", //finally gave in and added it..
	"EV_PLAY_PORTAL_EFFECT_ID",

	"EV_PLAYDOORSOUND",
	"EV_PLAYDOORLOOPSOUND",
	"EV_BMODEL_SOUND",

	"EV_MUTE_SOUND",
	"EV_VOICECMD_SOUND",
	"EV_GENERAL_SOUND",
	"EV_GLOBAL_SOUND", // no attenuation
	"EV_GLOBAL_TEAM_SOUND",
	"EV_ENTITY_SOUND",

	"EV_PLAY_ROFF",

	"EV_GLASS_SHATTER",
	"EV_DEBRIS",
	"EV_MISC_MODEL_EXP",

	"EV_CONC_ALT_IMPACT",

	"EV_MISSILE_HIT",
	"EV_MISSILE_MISS",
	"EV_MISSILE_MISS_METAL",
	"EV_BULLET", // otherEntity is the shooter

	"EV_PAIN",
	"EV_DEATH1",
	"EV_DEATH2",
	"EV_DEATH3",
	"EV_OBITUARY",

	"EV_POWERUP_QUAD",

	"EV_POWERUP_BATTLESUIT",

	"EV_FORCE_DRAINED",

	"EV_GIB_PLAYER", // gib a previously living player
	"EV_SCOREPLUM", // score plum

	"EV_CTFMESSAGE",

	"EV_BODYFADE",

	"EV_SIEGE_ROUNDOVER",
	"EV_SIEGE_OBJECTIVECOMPLETE",

	"EV_DESTROY_GHOUL2_INSTANCE",

	"EV_DESTROY_WEAPON_MODEL",

	"EV_GIVE_NEW_RANK",
	"EV_SET_FREE_SABER",
	"EV_SET_FORCE_DISABLE",

	"EV_WEAPON_CHARGE",
	"EV_WEAPON_CHARGE_ALT",

	"EV_SHIELD_HIT",

	"EV_DEBUG_LINE",
	"EV_TESTLINE",
	"EV_STOPLOOPINGSOUND",
	"EV_STARTLOOPINGSOUND",
	"EV_TAUNT",
	"EV_PLAY_EFFECT_BOLTED",
	"EV_GIB_PLAYER_HEADSHOT",
	"EV_BODY_NOHEAD",
	"EV_DRUGGED",
	"EV_STUNNED",
	"EV_SABERLOCK", // Player is in saberlock (render sound/effects)
	"EV_BLOCKLINE",

	//fixme, added a bunch that aren't here!
};

/*
===============
BG_AddPredictableEventToPlayerstate

Handles the sequence numbers
===============
*/

void BG_AddPredictableEventToPlayerstate(const int new_event, const int event_parm, playerState_t* ps)
{
#ifdef _DEBUG
	{
		static vmCvar_t show_events;
		static qboolean is_registered = qfalse;

		if (!is_registered)
		{
			trap->Cvar_Register(&show_events, "showevents", "0", 0);
			is_registered = qtrue;
		}

		if (show_events.integer != 0)
		{
#ifdef _GAME
			Com_Printf(" game event svt %5d -> %5d: num = %20s parm %d\n", ps->pmove_framecount, ps->eventSequence,
				eventnames[new_event], event_parm);
#else
			Com_Printf("Cgame event svt %5d -> %5d: num = %20s parm %d\n", ps->pmove_framecount, ps->eventSequence,
				eventnames[new_event], event_parm);
#endif
		}
	}
#endif
	ps->events[ps->eventSequence & MAX_PS_EVENTS - 1] = new_event;
	ps->eventParms[ps->eventSequence & MAX_PS_EVENTS - 1] = event_parm;
	ps->eventSequence++;
}

/*
========================
BG_TouchJumpPad
========================
*/
void BG_TouchJumpPad(playerState_t* ps, const entityState_t* jumppad)
{
	// spectators don't use jump pads
	if (ps->pm_type != PM_NORMAL && ps->pm_type != PM_JETPACK && ps->pm_type != PM_FLOAT)
	{
		return;
	}

	// if we didn't hit this same jumppad the previous frame
	// then don't play the event sound again if we are in a fat trigger
	/*
	if ( ps->jumppad_ent != jumppad->number ) {
		vec3_t angles;
		float p;

		vectoangles( jumppad->origin2, angles);
		p = fabs( AngleNormalize180( angles[PITCH] ) );
		effectNum =  (p<45) ? 0 : 1;
	}
	*/

	// remember hitting this jumppad this frame
	ps->jumppad_ent = jumppad->number;
	ps->jumppad_frame = ps->pmove_framecount;
	// give the player the velocity from the jumppad
	VectorCopy(jumppad->origin2, ps->velocity);
	ps->userInt1 |= USERINT1_TRIGGERPUSHED; // (until he is back on the ground: bg_pmove.c PmoveSingle)
	// fix: no more force draining after bouncing the jumppad
	ps->fd.forcePowersActive &= ~(1 << FP_LEVITATION);
}

/*
=================
BG_ClothBlastSize

The blast of a weapon's missile on mesh cloth (qfalse: it has none): the cgame sends it from the missile's impact event
(cg_event.c CG_ClothBlast, cg_clothExplosion), and the game asks it too, so that missile's radius damage does not blow
the cloth a second time as a map explosion (G_ClothMapBlast, cg_clothMapExplosion). As SP's CG_ClothBlastSize.
=================
*/
qboolean BG_ClothBlastSize(const int weapon, const qboolean altFire, float* radius, float* strength)
{
	*radius = 0.0f;
	*strength = 0.0f;
	switch (weapon)
	{
	case WP_ROCKET_LAUNCHER:	*radius = 200.0f; *strength = 800.0f; break;
	case WP_THERMAL:			*radius = 280.0f; *strength = 1000.0f; break;
	case WP_TRIP_MINE:
	case WP_DET_PACK:			*radius = 280.0f; *strength = 1100.0f; break;
	case WP_CONCUSSION:			if (!altFire) { *radius = 200.0f; *strength = 800.0f; } break;
	case WP_REPEATER:			if (altFire) { *radius = 160.0f; *strength = 600.0f; } break;
	case WP_FLECHETTE:			if (altFire) { *radius = 160.0f; *strength = 600.0f; } break;
	case WP_DEMP2:				if (altFire) { *radius = 200.0f; *strength = 500.0f; } break;
	default: break;
	}
	return *radius > 0.0f ? qtrue : qfalse;
}

/*
=================
BG_MDWheel_UserCmd

The MD weapon / force wheel's state rides in every move of the player (the top bits of the usercmd's weapon byte, set
by the cgame, cg_weapons.c CG_MDWheel_CmdFlags): taken out of the move before anything uses it, by the server
(g_active.c) and the prediction (cg_predict.c) alike. While the wheel has the attack buttons, attack / alt attack are
taken out too: the press that picks doesn't fire (as SP's wheel, g_active.cpp ClientThink). Returns the bits.
=================
*/
int BG_MDWheel_UserCmd(usercmd_t* cmd)
{
	const int flags = cmd->weapon & MDWHEEL_CMD_FLAGS;

	cmd->weapon = (byte)(cmd->weapon & ~MDWHEEL_CMD_FLAGS);
	if (flags & MDWHEEL_CMD_BUTTONS)
	{
		cmd->buttons &= ~(BUTTON_ATTACK | BUTTON_ALT_ATTACK);
	}
	return flags;
}
#endif

/*
=================
BG_EmplacedView

Shared code for emplaced angle gun constriction
=================
*/
int BG_EmplacedView(vec3_t base_angles, vec3_t angles, float* new_yaw, const float constraint)
{
	float dif = AngleSubtract(base_angles[YAW], angles[YAW]);

	if (dif > constraint ||
		dif < -constraint)
	{
		float amt = 0.0f;

		if (dif > constraint)
		{
			amt = dif - constraint;
			dif = constraint;
		}
		else if (dif < -constraint)
		{
			amt = dif + constraint;
			dif = -constraint;
		}
		else
		{
			amt = 0.0f;
		}

		*new_yaw = AngleSubtract(angles[YAW], -dif);

		if (amt > 1.0f || amt < -1.0f)
		{
			//significant, force the view
			return 2;
		}
		//just a little out of range
		return 1;
	}

	return 0;
}

#ifndef SP_GAME
//To see if the client is trying to use one of the included skins not meant for MP.
//I don't much care for hardcoded strings, but this seems the best way to go.
qboolean BG_IsValidCharacterModel(const char* modelName, const char* skin_name)
{
	if (!Q_stricmp(skin_name, "menu"))
	{
		return qfalse;
	}
	if (!Q_stricmp(modelName, "kyle"))
	{
		if (!Q_stricmp(skin_name, "fpls"))
		{
			return qfalse;
		}
		if (!Q_stricmp(skin_name, "fpls2"))
		{
			return qfalse;
		}
		if (!Q_stricmp(skin_name, "fpls3"))
		{
			return qfalse;
		}
	}
	return qtrue;
}

qboolean BG_ValidateSkinForTeam(const char* modelName, char* skin_name, const int team, float* colors)
{
	if (strlen(modelName) > 5 && Q_stricmpn(modelName, "jedi_", 5) == 0)
	{
		//argh, it's a custom player skin!
		if (team == TEAM_RED && colors)
		{
			colors[0] = 1.0f;
			colors[1] = 0.0f;
			colors[2] = 0.0f;
		}
		else if (team == TEAM_BLUE && colors)
		{
			colors[0] = 0.0f;
			colors[1] = 0.0f;
			colors[2] = 1.0f;
		}
		return qtrue;
	}

	if (team == TEAM_RED)
	{
		if (Q_stricmp("red", skin_name) != 0)
		{
			//not "red"
			if (Q_stricmp("blue", skin_name) == 0
				|| Q_stricmp("default", skin_name) == 0
				|| strchr(skin_name, '|') //a multi-skin playerModel
				|| !BG_IsValidCharacterModel(modelName, skin_name))
			{
				Q_strncpyz(skin_name, "red", MAX_QPATH);
				return qfalse;
			}
			//need to set it to red
			const int len = strlen(skin_name);
			if (len < 3)
			{
				//too short to be "red"
				Q_strcat(skin_name, MAX_QPATH, "_red");
			}
			else
			{
				const char* start = &skin_name[len - 3];
				if (Q_strncmp("red", start, 3) != 0)
				{
					//doesn't already end in "red"
					if (len + 4 >= MAX_QPATH)
					{
						//too big to append "_red"
						Q_strncpyz(skin_name, "red", MAX_QPATH);
						return qfalse;
					}
					Q_strcat(skin_name, MAX_QPATH, "_red");
				}
			}
			//if file does not exist, set to "red"
			if (!BG_FileExists(va("models/players/%s/model_%s.skin", modelName, skin_name)))
			{
				Q_strncpyz(skin_name, "red", MAX_QPATH);
			}
			return qfalse;
		}
	}
	else if (team == TEAM_BLUE)
	{
		if (Q_stricmp("blue", skin_name) != 0)
		{
			if (Q_stricmp("red", skin_name) == 0
				|| Q_stricmp("default", skin_name) == 0
				|| strchr(skin_name, '|') //a multi-skin playerModel
				|| !BG_IsValidCharacterModel(modelName, skin_name))
			{
				Q_strncpyz(skin_name, "blue", MAX_QPATH);
				return qfalse;
			}
			//need to set it to blue
			const int len = strlen(skin_name);
			if (len < 4)
			{
				//too short to be "blue"
				Q_strcat(skin_name, MAX_QPATH, "_blue");
			}
			else
			{
				const char* start = &skin_name[len - 4];
				if (Q_strncmp("blue", start, 4) != 0)
				{
					//doesn't already end in "blue"
					if (len + 5 >= MAX_QPATH)
					{
						//too big to append "_blue"
						Q_strncpyz(skin_name, "blue", MAX_QPATH);
						return qfalse;
					}
					Q_strcat(skin_name, MAX_QPATH, "_blue");
				}
			}
			//if file does not exist, set to "blue"
			if (!BG_FileExists(va("models/players/%s/model_%s.skin", modelName, skin_name)))
			{
				Q_strncpyz(skin_name, "blue", MAX_QPATH);
			}
			return qfalse;
		}
	}
	return qtrue;
}

/*
========================
BG_PlayerStateToEntityState

This is done after each set of usercmd_t on the server,
and after local prediction on the client
========================
*/
void BG_PlayerStateToEntityState(playerState_t* ps, entityState_t* s, const qboolean snap)
{
	if (ps->pm_type == PM_INTERMISSION || ps->pm_type == PM_SPECTATOR)
	{
		s->eType = ET_INVISIBLE;
	}
	else if (ps->stats[STAT_HEALTH] <= GIB_HEALTH)
	{
		s->eType = ET_INVISIBLE;
	}
	else
	{
		s->eType = ET_PLAYER;
	}

	s->number = ps->clientNum;

	s->pos.trType = TR_INTERPOLATE;
	VectorCopy(ps->origin, s->pos.trBase);
	if (snap)
	{
		SnapVector(s->pos.trBase);
	}
	// set the trDelta for flag direction
	VectorCopy(ps->velocity, s->pos.trDelta);

	s->apos.trType = TR_INTERPOLATE;
	VectorCopy(ps->viewangles, s->apos.trBase);
	if (snap)
	{
		SnapVector(s->apos.trBase);
	}

	s->trickedentindex = ps->fd.forceMindtrickTargetIndex;
	s->trickedentindex2 = ps->fd.forceMindtrickTargetIndex2;
	s->trickedentindex3 = ps->fd.forceMindtrickTargetIndex3;
	s->trickedentindex4 = ps->fd.forceMindtrickTargetIndex4;

	s->forceFrame = ps->saberLockFrame;

	s->emplacedOwner = ps->electrifyTime;

	s->speed = ps->speed;

	s->genericenemyindex = ps->genericEnemyIndex;

	s->activeForcePass = ps->activeForcePass;

	s->angles2[YAW] = ps->movementDir;
	s->legsAnim = ps->legsAnim;
	s->torsoAnim = ps->torsoAnim;

	s->legsFlip = ps->legsFlip;
	s->torsoFlip = ps->torsoFlip;

	s->clientNum = ps->clientNum; // ET_PLAYER looks here instead of at number
	// so corpses can also reference the proper config
	s->eFlags = ps->eFlags;
	s->eFlags2 = ps->eFlags2;

	s->saberInFlight = ps->saberInFlight;
	s->saberEntityNum = ps->saberEntityNum;
	s->saberMove = ps->saberMove;
	s->forcePowersActive = ps->fd.forcePowersActive;

	if (ps->duelInProgress)
	{
		s->bolt1 = 1;
	}
	else
	{
		s->bolt1 = 0;
	}

	s->otherentityNum2 = ps->emplacedIndex;

	s->saberHolstered = ps->saberHolstered;

	if (ps->genericEnemyIndex != -1)
	{
		s->eFlags |= EF_SEEKERDRONE;
	}

	if (ps->stats[STAT_HEALTH] <= 0)
	{
		s->eFlags |= EF_DEAD;
	}
	else
	{
		s->eFlags &= ~EF_DEAD;
	}

	if (ps->externalEvent)
	{
		s->event = ps->externalEvent;
		s->eventParm = ps->externalEventParm;
	}
	else if (ps->entityEventSequence < ps->eventSequence)
	{
		if (ps->entityEventSequence < ps->eventSequence - MAX_PS_EVENTS)
		{
			ps->entityEventSequence = ps->eventSequence - MAX_PS_EVENTS;
		}
		const int seq = ps->entityEventSequence & MAX_PS_EVENTS - 1;
		s->event = ps->events[seq] | (ps->entityEventSequence & 3) << 8;
		s->eventParm = ps->eventParms[seq];
		ps->entityEventSequence++;
	}

	s->weapon = ps->weapon;
	s->weaponVariant = ps->weaponVariant; // weapon variant (2026-10-31)
	s->groundEntityNum = ps->groundEntityNum;
	s->ManualBlockingFlags = ps->ManualBlockingFlags; //Blockingflag on OK
	// SJE: the class too (ps.botclass is networked, kept = pers.botclass in ClientThink): the local player's entity
	// (prediction, effects, the jetpack model) never had it and saw class 0
	s->botclass = ps->botclass;
	s->ManualBlockingTime = ps->ManualBlockingTime; //Blocking time 1 on
	s->ManualblockStartTime = ps->ManualblockStartTime; //Blocking 2
	s->BoltblockStartTime = ps->BoltblockStartTime; //Blocking 4
	s->ManualMBlockingTime = ps->ManualMBlockingTime;

	s->MeleeblockStartTime = ps->MeleeblockStartTime; //Blocking 2
	s->MeleeblockLastStartTime = ps->MeleeblockLastStartTime; //Blocking 3

	s->DodgeStartTime = ps->DodgeStartTime; //Blocking 2
	s->DodgeLastStartTime = ps->DodgeLastStartTime; //Blocking 3

	s->respectingtime = ps->respectingtime;
	s->respectingstartTime = ps->respectingstartTime;
	s->respectinglaststartTime = ps->respectinglaststartTime;

	s->gesturingtime = ps->gesturingtime;
	s->gesturingstartTime = ps->gesturingstartTime;
	s->gesturinglaststartTime = ps->gesturinglaststartTime;

	s->surrendertimeplayer = ps->surrendertimeplayer;
	s->surrenderstartTime = ps->surrenderstartTime;
	s->surrenderlaststartTime = ps->surrenderlaststartTime;

	s->dashstartTime = ps->dashstartTime;
	s->dashlaststartTime = ps->dashlaststartTime;
	s->Dash_Count = ps->Dash_Count;
	s->Dash_BOT_Count = ps->Dash_BOT_Count;

	s->kickstartTime = ps->kickstartTime;
	s->kicklaststartTime = ps->kicklaststartTime;

	s->cloakCharcgestartTime = ps->cloakCharcgestartTime;
	s->cloakchargelaststartTime = ps->cloakchargelaststartTime;

	s->grappletimeplayer = ps->grappletimeplayer;
	s->grapplestartTime = ps->grapplestartTime;
	s->grapplelaststartTime = ps->grapplelaststartTime;

	// as BG_PlayerStateToEntityStateExtraPolate: the cgame's prediction reads the class from its own entity
	// (pm_entSelf->s.botclass, e.g. Vader's crouch walk), and this copy is its only source of it
	s->botclass = ps->botclass;

	s->communicatingflags = ps->communicatingflags;
	s->frozenTime = ps->frozenTime;

	s->PlayerEffectFlags = ps->PlayerEffectFlags;

	s->SaberSmashStartTime = ps->SaberSmashStartTime;
	s->SaberSmashLastStartTime = ps->SaberSmashLastStartTime;
	s->Smash_Count = ps->Smash_Count;

	s->powerups = 0;
	for (int i = 0; i < MAX_POWERUPS; i++)
	{
		if (ps->powerups[i])
		{
			s->powerups |= 1 << i;
		}
	}

	s->loopSound = ps->loopSound;
	s->generic1 = ps->generic1;

	s->userInt3 = ps->userInt3;
	s->userFloat2 = ps->userFloat2; // script anim speeds (SET_ANIM_SPEED_*_FORCED): torso
	s->userFloat3 = ps->userFloat3; // ... and legs

	// the bars over the heads (cgame cg_debugHealthBars / cg_drawblockpointbar): the clients only get the other
	// players' and NPCs' health, block points and saber fatigue from here
	if (ps->stats[STAT_MAX_HEALTH] > 0 && ps->stats[STAT_MAX_HEALTH] < 1000)
	{//bigger ones (vehicles) are scaled down by G_ScaleNetHealth
		s->health = ps->stats[STAT_HEALTH] > 0 ? ps->stats[STAT_HEALTH] : 0;
		s->maxhealth = ps->stats[STAT_MAX_HEALTH];
	}
	s->blockPoints = ps->fd.blockPoints;
	s->blockPointsMax = ps->fd.blockPointsMax;
	s->userInt2 = ps->saberFatigueChainCount < 0 ? 0 : ps->saberFatigueChainCount > 255 ? 255 : ps->saberFatigueChainCount;

	//NOT INCLUDED IN ENTITYSTATETOPLAYERSTATE:
	s->model_index2 = ps->weaponstate;
	s->constantLight = ps->weaponChargeTime;

	VectorCopy(ps->lastHitLoc, s->origin2);

	s->isJediMaster = ps->isJediMaster;

	s->time2 = ps->holocronBits;

	s->fireflag = ps->fd.saberAnimLevel;

	s->heldByClient = ps->heldByClient;
	s->ragAttach = ps->ragAttach;

	s->iModelScale = ps->iModelScale;

	s->brokenLimbs = ps->brokenLimbs;

	s->hasLookTarget = ps->hasLookTarget;
	s->lookTarget = ps->lookTarget;

	s->customRGBA[0] = ps->customRGBA[0];
	s->customRGBA[1] = ps->customRGBA[1];
	s->customRGBA[2] = ps->customRGBA[2];
	s->customRGBA[3] = ps->customRGBA[3];

	s->m_iVehicleNum = ps->m_iVehicleNum;
}

/*
========================
BG_PlayerStateToEntityStateExtraPolate

This is done after each set of usercmd_t on the server,
and after local prediction on the client
========================
*/
void BG_PlayerStateToEntityStateExtraPolate(playerState_t* ps, entityState_t* s, const int time, const qboolean snap)
{
	if (ps->pm_type == PM_INTERMISSION || ps->pm_type == PM_SPECTATOR)
	{
		s->eType = ET_INVISIBLE;
	}
	else if (ps->stats[STAT_HEALTH] <= GIB_HEALTH)
	{
		s->eType = ET_INVISIBLE;
	}
	else
	{
		s->eType = ET_PLAYER;
	}

	s->number = ps->clientNum;

	s->pos.trType = TR_LINEAR_STOP;
	VectorCopy(ps->origin, s->pos.trBase);
	if (snap)
	{
		SnapVector(s->pos.trBase);
	}
	// set the trDelta for flag direction and linear prediction
	VectorCopy(ps->velocity, s->pos.trDelta);
	// set the time for linear prediction
	s->pos.trTime = time;
	// set maximum extra polation time
	s->pos.trDuration = 50; // 1000 / sv_fps (default = 20)

	s->apos.trType = TR_INTERPOLATE;
	VectorCopy(ps->viewangles, s->apos.trBase);
	if (snap)
	{
		SnapVector(s->apos.trBase);
	}

	s->trickedentindex = ps->fd.forceMindtrickTargetIndex;
	s->trickedentindex2 = ps->fd.forceMindtrickTargetIndex2;
	s->trickedentindex3 = ps->fd.forceMindtrickTargetIndex3;
	s->trickedentindex4 = ps->fd.forceMindtrickTargetIndex4;

	s->forceFrame = ps->saberLockFrame;

	s->emplacedOwner = ps->electrifyTime;

	s->speed = ps->speed;

	s->genericenemyindex = ps->genericEnemyIndex;

	s->activeForcePass = ps->activeForcePass;

	s->angles2[YAW] = ps->movementDir;
	s->legsAnim = ps->legsAnim;
	s->torsoAnim = ps->torsoAnim;

	s->legsFlip = ps->legsFlip;
	s->torsoFlip = ps->torsoFlip;

	s->clientNum = ps->clientNum; // ET_PLAYER looks here instead of at number
	// so corpses can also reference the proper config
	s->eFlags = ps->eFlags;
	s->eFlags2 = ps->eFlags2;

	s->saberInFlight = ps->saberInFlight;
	s->saberEntityNum = ps->saberEntityNum;
	s->saberMove = ps->saberMove;
	s->forcePowersActive = ps->fd.forcePowersActive;

	if (ps->duelInProgress)
	{
		s->bolt1 = 1;
	}
	else
	{
		s->bolt1 = 0;
	}

	s->otherentityNum2 = ps->emplacedIndex;

	s->saberHolstered = ps->saberHolstered;

	if (ps->genericEnemyIndex != -1)
	{
		s->eFlags |= EF_SEEKERDRONE;
	}

	if (ps->stats[STAT_HEALTH] <= 0)
	{
		s->eFlags |= EF_DEAD;
	}
	else
	{
		s->eFlags &= ~EF_DEAD;
	}

	if (ps->externalEvent)
	{
		s->event = ps->externalEvent;
		s->eventParm = ps->externalEventParm;
	}
	else if (ps->entityEventSequence < ps->eventSequence)
	{
		if (ps->entityEventSequence < ps->eventSequence - MAX_PS_EVENTS)
		{
			ps->entityEventSequence = ps->eventSequence - MAX_PS_EVENTS;
		}
		const int seq = ps->entityEventSequence & MAX_PS_EVENTS - 1;
		s->event = ps->events[seq] | (ps->entityEventSequence & 3) << 8;
		s->eventParm = ps->eventParms[seq];
		ps->entityEventSequence++;
	}
	s->weapon = ps->weapon;
	s->weaponVariant = ps->weaponVariant; // weapon variant (2026-10-31)
	s->groundEntityNum = ps->groundEntityNum;
	s->ManualBlockingFlags = ps->ManualBlockingFlags; //Blockingflag on OK
	// SJE: the class too (ps.botclass is networked, kept = pers.botclass in ClientThink): the local player's entity
	// (prediction, effects, the jetpack model) never had it and saw class 0
	s->botclass = ps->botclass;
	s->ManualBlockingTime = ps->ManualBlockingTime; //Blocking time 1 on
	s->ManualblockStartTime = ps->ManualblockStartTime; //Blocking 2
	s->BoltblockStartTime = ps->BoltblockStartTime; //Blocking 4
	s->ManualMBlockingTime = ps->ManualMBlockingTime;

	s->MeleeblockStartTime = ps->MeleeblockStartTime; //Blocking 2
	s->MeleeblockLastStartTime = ps->MeleeblockLastStartTime; //Blocking 3

	s->DodgeStartTime = ps->DodgeStartTime; //Blocking 2
	s->DodgeLastStartTime = ps->DodgeLastStartTime; //Blocking 3

	s->respectingtime = ps->respectingtime;
	s->respectingstartTime = ps->respectingstartTime;
	s->respectinglaststartTime = ps->respectinglaststartTime;

	s->gesturingtime = ps->gesturingtime;
	s->gesturingstartTime = ps->gesturingstartTime;
	s->gesturinglaststartTime = ps->gesturinglaststartTime;

	s->surrendertimeplayer = ps->surrendertimeplayer;
	s->surrenderstartTime = ps->surrenderstartTime;
	s->surrenderlaststartTime = ps->surrenderlaststartTime;

	s->kickstartTime = ps->kickstartTime;
	s->kicklaststartTime = ps->kicklaststartTime;

	s->cloakCharcgestartTime = ps->cloakCharcgestartTime;
	s->cloakchargelaststartTime = ps->cloakchargelaststartTime;

	s->dashstartTime = ps->dashstartTime;
	s->dashlaststartTime = ps->dashlaststartTime;
	s->Dash_Count = ps->Dash_Count;
	s->Dash_BOT_Count = ps->Dash_BOT_Count;

	s->grappletimeplayer = ps->grappletimeplayer;
	s->grapplestartTime = ps->grapplestartTime;
	s->grapplelaststartTime = ps->grapplelaststartTime;

	s->botclass = ps->botclass;

	s->communicatingflags = ps->communicatingflags;
	s->frozenTime = ps->frozenTime;

	s->PlayerEffectFlags = ps->PlayerEffectFlags;

	s->SaberSmashStartTime = ps->SaberSmashStartTime;
	s->SaberSmashLastStartTime = ps->SaberSmashLastStartTime;
	s->Smash_Count = ps->Smash_Count;

	s->powerups = 0;
	for (int i = 0; i < MAX_POWERUPS; i++)
	{
		if (ps->powerups[i])
		{
			s->powerups |= 1 << i;
		}
	}

	s->loopSound = ps->loopSound;
	s->generic1 = ps->generic1;

	s->userInt3 = ps->userInt3;
	s->userFloat2 = ps->userFloat2; // script anim speeds (SET_ANIM_SPEED_*_FORCED): torso
	s->userFloat3 = ps->userFloat3; // ... and legs

	// the bars over the heads (cgame cg_debugHealthBars / cg_drawblockpointbar): the clients only get the other
	// players' and NPCs' health, block points and saber fatigue from here
	if (ps->stats[STAT_MAX_HEALTH] > 0 && ps->stats[STAT_MAX_HEALTH] < 1000)
	{//bigger ones (vehicles) are scaled down by G_ScaleNetHealth
		s->health = ps->stats[STAT_HEALTH] > 0 ? ps->stats[STAT_HEALTH] : 0;
		s->maxhealth = ps->stats[STAT_MAX_HEALTH];
	}
	s->blockPoints = ps->fd.blockPoints;
	s->blockPointsMax = ps->fd.blockPointsMax;
	s->userInt2 = ps->saberFatigueChainCount < 0 ? 0 : ps->saberFatigueChainCount > 255 ? 255 : ps->saberFatigueChainCount;

	//NOT INCLUDED IN ENTITYSTATETOPLAYERSTATE:
	s->model_index2 = ps->weaponstate;
	s->constantLight = ps->weaponChargeTime;

	VectorCopy(ps->lastHitLoc, s->origin2);

	s->isJediMaster = ps->isJediMaster;

	s->time2 = ps->holocronBits;

	s->fireflag = ps->fd.saberAnimLevel;

	s->heldByClient = ps->heldByClient;
	s->ragAttach = ps->ragAttach;

	s->iModelScale = ps->iModelScale;

	s->brokenLimbs = ps->brokenLimbs;

	s->hasLookTarget = ps->hasLookTarget;
	s->lookTarget = ps->lookTarget;

	s->customRGBA[0] = ps->customRGBA[0];
	s->customRGBA[1] = ps->customRGBA[1];
	s->customRGBA[2] = ps->customRGBA[2];
	s->customRGBA[3] = ps->customRGBA[3];

	s->m_iVehicleNum = ps->m_iVehicleNum;
}

/*
=============================================================================

PLAYER ANGLES

=============================================================================
*/

int BG_ModelCache(const char* modelName, const char* skin_name)
{
#ifdef _GAME
	void* g2 = NULL;

	if (VALIDSTRING(skin_name))
		trap->R_RegisterSkin(skin_name);

	//I could hook up a precache ghoul2 function, but oh well, this works
	trap->G2API_InitGhoul2Model(&g2, modelName, 0, 0, 0, 0, 0);
	//now get rid of it
	if (g2)
		trap->G2API_CleanGhoul2Models(&g2);

	return 0;
#else // !_GAME
	if (VALIDSTRING(skin_name))
	{
#ifdef _CGAME
		trap->R_RegisterSkin(skin_name);
#else // !_CGAME
		trap->R_RegisterSkin(skin_name);
#endif // _CGAME
	}
#ifdef _CGAME
	return trap->R_RegisterModel(modelName);
#else // !_CGAME
	return trap->R_RegisterModel(modelName);
#endif // _CGAME
#endif // _GAME
}

// ============================================================================
//  BG Memory Pool System (Dynamic Version)
//  Safe, modernized, behaviour-preserving
// ============================================================================

#if defined(_GAME)
	// Server: NPCs, animation structs, saber data, AI pools, Increase for more NPCs/Bots
//#define MAX_POOL_SIZE 4194304    // 4 MB
//#define MAX_POOL_SIZE   8388608    // 8 MB
#define MAX_POOL_SIZE 12582912   // 12 MB (SJE: MAX_ANIM_FILES 64, each animation set is about 32 KB)
//#define MAX_POOL_SIZE 15728640   // 15 MB
//#define MAX_POOL_SIZE 20971520   // 20 MB
#elif defined(_CGAME)
	// Client game: less needed, but still safe
#define MAX_POOL_SIZE   12582912   // 12 MB (SJE 2026-12-22: was 8 MB; MAX_ANIM_FILES 64 animation sets of about 32 KB each plus their event strings, the Master's copied per model: BG_CopyAnimEvents)
#elif defined(UI_BUILD)
	// UI: only G2 menu models + small allocations
#define MAX_POOL_SIZE   4194304    // 4 MB (SJE 2026-12-02: was 1 MB; the merged _humanoid has 3042 animations, each UI animation set is about 27 KB)
//#define MAX_POOL_SIZE   2097152    // 2 MB Increase for larger menu count
#endif

// ============================================================================
//  BG Memory Pool System
//  Safe, modernized, behaviour-preserving version
// ============================================================================

// Global pool buffer
static char bg_pool[MAX_POOL_SIZE];
static int  bg_poolSize = 0;
static int  bg_poolTail = MAX_POOL_SIZE;

// ----------------------------------------------------------------------------
// Reset pool (call once per level load or game init)
// ----------------------------------------------------------------------------
void BG_InitPool(void)
{
	bg_poolSize = 0;
	bg_poolTail = MAX_POOL_SIZE;
}

// ----------------------------------------------------------------------------
// Correct aligned allocator (4-byte aligned)
// ----------------------------------------------------------------------------
void* BG_Alloc(const int size)
{
	// Align to 4 bytes
	const int alignedSize = (size + 3) & ~3;

	bg_poolSize = (bg_poolSize + 3) & ~3;

	if (bg_poolSize + alignedSize > bg_poolTail)
	{
		Com_Printf(
			"BG_Alloc: buffer exceeded tail (%d > %d). "
			"Increase MAX_POOL_SIZE or reduce allocations.\n",
			bg_poolSize + alignedSize, bg_poolTail
		);
		return NULL;
	}

	void* ptr = &bg_pool[bg_poolSize];
	bg_poolSize += alignedSize;

	return ptr;
}

// ----------------------------------------------------------------------------
// Unaligned allocator (no alignment)
// ----------------------------------------------------------------------------
void* BG_AllocUnaligned(const int size)
{
	if (bg_poolSize + size > bg_poolTail)
	{
		Com_Printf(
			"BG_AllocUnaligned: buffer exceeded tail (%d > %d)\n",
			bg_poolSize + size, bg_poolTail
		);
		return NULL;
	}

	void* ptr = &bg_pool[bg_poolSize];
	bg_poolSize += size;

	return ptr;
}

// ----------------------------------------------------------------------------
// Temporary allocator (from the tail)
// ----------------------------------------------------------------------------
void* BG_TempAlloc(int size)
{
	const int alignedSize = (size + 3) & ~3;

	if (bg_poolTail - alignedSize < bg_poolSize)
	{
		Com_Printf(
			"BG_TempAlloc: buffer exceeded head (%d < %d)\n",
			bg_poolTail - alignedSize, bg_poolSize
		);
		return NULL;
	}

	bg_poolTail -= alignedSize;
	return &bg_pool[bg_poolTail];
}

// ----------------------------------------------------------------------------
// Free temporary allocation (tail)
// ----------------------------------------------------------------------------
void BG_TempFree(int size)
{
	const int alignedSize = (size + 3) & ~3;

	if (bg_poolTail + alignedSize > MAX_POOL_SIZE)
	{
		Com_Printf(
			"BG_TempFree: tail greater than size (%d > %d)\n",
			bg_poolTail + alignedSize, MAX_POOL_SIZE
		);
		return;
	}

	bg_poolTail += alignedSize;
}

// ----------------------------------------------------------------------------
// Allocate a string inside the pool
// ----------------------------------------------------------------------------
char* BG_StringAlloc(const char* source)
{
	const int len = strlen(source) + 1;
	char* dest = (char*)BG_Alloc(len);

	if (!dest)
	{
		Com_Printf("BG_StringAlloc: out of memory\n");
		return NULL;
	}

	strcpy(dest, source);
	return dest;
}

// ----------------------------------------------------------------------------
// Check if pool is exhausted
// ----------------------------------------------------------------------------
qboolean BG_OutOfMemory(void)
{
	return (bg_poolSize >= bg_poolTail) ? qtrue : qfalse;
}

qboolean BG_IsWhiteSpace(const char c)
{
	//this function simply checks to see if the given character is whitespace.
	if (c == ' ' || c == '\n' || c == '\0')
	{
		return qtrue;
	}

	return qfalse;
}

const char* gametypeStringShort[GT_MAX_GAME_TYPE] =
{
	"FFA",
	"HOLO",
	"JM",
	"1v1",
	"2v1",
	"SP",
	"TDM",
	"SAGA",
	"CTF",
	"CTY"
};

const char* BG_GetGametypeString(const int gametype)
{
	switch (gametype)
	{
	case GT_FFA:
		return "Free For All";
	case GT_HOLOCRON:
		return "Holocron";
	case GT_JEDIMASTER:
		return "Jedi Master";
	case GT_DUEL:
		return "Duel";
	case GT_POWERDUEL:
		return "Power Duel";
	case GT_SINGLE_PLAYER:
		return "missions";
	case GT_TEAM:
		return "Team Deathmatch";
	case GT_SIEGE:
		return "Siege";
	case GT_CTF:
		return "Capture The Flag";
	case GT_CTY:
		return "Capture The Ysalimiri";

	default:
		return "Unknown Gametype";
	}
}

int BG_GetGametypeForString(const char* gametype)
{
	if (!Q_stricmp(gametype, "ffa")
		|| !Q_stricmp(gametype, "dm")
		|| !Q_stricmp(gametype, "MB"))
		return GT_FFA;
	if (!Q_stricmp(gametype, "holocron")) return GT_HOLOCRON;
	if (!Q_stricmp(gametype, "jm")) return GT_JEDIMASTER;
	if (!Q_stricmp(gametype, "duel")) return GT_DUEL;
	if (!Q_stricmp(gametype, "powerduel")) return GT_POWERDUEL;
	if (!Q_stricmp(gametype, "sp")
		|| !Q_stricmp(gametype, "missions"))
		return GT_SINGLE_PLAYER;
	if (!Q_stricmp(gametype, "tdm")
		|| !Q_stricmp(gametype, "tffa")
		|| !Q_stricmp(gametype, "team"))
		return GT_TEAM;
	if (!Q_stricmp(gametype, "siege")) return GT_SIEGE;
	if (!Q_stricmp(gametype, "ctf")) return GT_CTF;
	if (!Q_stricmp(gametype, "cty")) return GT_CTY;
	return -1;
}

qboolean BG_IsUsingMediumWeap(const playerState_t* ps)
{
	//checks to see if the player is using a "medium" class weapon, which prevent offensive Force powers, but not defensive ones.
	assert(ps);

	if (ps->PlayerEffectFlags & 1 << PEF_FLAMING)
	{
		return qtrue;
	}
	switch (ps->weapon)
	{
	case WP_BLASTER:
	case WP_DISRUPTOR:
		return qtrue;
	default:
		return qfalse;
	}
}

qboolean BG_IsUsingHeavyWeap(const playerState_t* ps)
{
	//checks to see if the player is using a "heavy" class weapon, which is too unweildy to be able to use offensive or defense Force powers.
	assert(ps);

	switch (ps->weapon)
	{
	case WP_DISRUPTOR:
	case WP_REPEATER:
	case WP_Z6_ROTARY_CANNON:
	case WP_ROCKET_LAUNCHER:
	case WP_FLECHETTE:
	case WP_BOWCASTER:
		return qtrue;
	default:
		return qfalse;
	}
}

qboolean BG_IsLMSGametype(const int gametype)
{
	//indicates if this is a Last Man Standing compatible gametype or not.
	if (gametype != GT_DUEL && gametype != GT_POWERDUEL && gametype != GT_SIEGE)
	{
		return qtrue;
	}

	return qfalse;
}

void AngleClamp(vec3_t ang)
{
	// Normalize yaw
	while (ang[YAW] > 180.0f)  ang[YAW] -= 360.0f;
	while (ang[YAW] < -180.0f) ang[YAW] += 360.0f;

	// Normalize pitch
	if (ang[PITCH] > 89.0f)  ang[PITCH] = 89.0f;
	if (ang[PITCH] < -89.0f) ang[PITCH] = -89.0f;

	// Roll is usually unused for bots, but clamp anyway
	while (ang[ROLL] > 180.0f)  ang[ROLL] -= 360.0f;
	while (ang[ROLL] < -180.0f) ang[ROLL] += 360.0f;

	// NaN safety
	if (Q_isnan(ang[YAW]))   ang[YAW] = 0;
	if (Q_isnan(ang[PITCH])) ang[PITCH] = 0;
	if (Q_isnan(ang[ROLL]))  ang[ROLL] = 0;
}

/*
=============
G_NewString

Builds a copy of the string, translating \n to real linefeeds
so message texts can be multi-line
=============
*/

char* G_NewString(const char* string)
{
	if (string == NULL)
	{
		Com_Printf("G_NewString: NULL input string\n");
		return NULL;
	}

	const int len = strlen(string) + 1;
	char* newb = (char*)BG_Alloc(len);
	if (!newb)
	{
		// SJE: the BG pool is full - drop to the menu with a clear message instead of writing through NULL
		Com_Error(ERR_DROP, "G_NewString: out of BG pool memory (increase MAX_POOL_SIZE)");
		return NULL;
	}
	char* out_p = newb;

	for (int i = 0; i < len; i++)
	{
		if (string[i] == '\\' && i < len - 1)
		{
			if (string[i + 1] == 'n')
			{
				*out_p++ = '\n';
				i++;
			}
			else
			{
				*out_p++ = '\\';
			}
		}
		else
		{
			*out_p++ = string[i];
		}
	}

	return newb;
}

// (2026-12-21) g_aimConverge (as SP g_weapon.cpp WP_PlayerAimsGun): the guns whose shots go from the muzzle at what is in
// the middle of the player's screen. Not thrown or placed things, not the melee weapons, and not the turrets and
// vehicle guns, which keep their own aim.
qboolean BG_PlayerAimsGun(const int weapon)
{
	switch (weapon)
	{
	case WP_NONE:
	case WP_STUN_BATON:
	case WP_MELEE:
	case WP_SABER:
	case WP_THERMAL:
	case WP_TRIP_MINE:
	case WP_DET_PACK:
	case WP_TUSKEN_STAFF:
	case WP_EMPLACED_GUN:
	case WP_TURRET:
	case WP_ATST_MAIN:
	case WP_ATST_SIDE:
		return qfalse;
	default:
		return weapon > WP_NONE && weapon < WP_NUM_WEAPONS ? qtrue : qfalse;
	}
}

// percent -> iModelScale (see bg_public.h); over 1000 percent the nearest half
int BG_ModelScaleToNet(const int percent)
{
	if (percent <= 0)
	{
		return 0;
	}
	if (percent <= MODEL_SCALE_PERCENT_MAX)
	{
		return percent;
	}
	if (percent >= MODEL_SCALE_PERCENT_MAX + (MODEL_SCALE_NET_MAX - MODEL_SCALE_PERCENT_MAX) * 50)
	{
		return MODEL_SCALE_NET_MAX;
	}
	return MODEL_SCALE_PERCENT_MAX + (percent - MODEL_SCALE_PERCENT_MAX + 25) / 50;
}

// iModelScale -> how many times the normal size
float BG_ModelScale(const int net)
{
	if (net <= 0)
	{
		return 1.0f;
	}
	if (net <= MODEL_SCALE_PERCENT_MAX)
	{
		return net / 100.0f;
	}
	return MODEL_SCALE_PERCENT_MAX / 100.0f + (net - MODEL_SCALE_PERCENT_MAX) * 0.5f;
}

// The aiming camera's sideways offset (viewaxis[1] points left, so negative = over the right shoulder): shoulder
// (cg_aimShoulder) x AIM_CAMERA_SHOULDER, scaled by the player's size (bbox half width against a normal 15, stand
// height against 40, model scale) so a big model gets a bigger shift. shoulder 0 = the old centred camera (normal).
float BG_AimShoulderOffset(const float normal, const float shoulder, const float half_width, const int standheight,
	const int model_scale)
{
	float scale = (half_width > 0.0f ? half_width : 15.0f) / 15.0f;

	if (standheight > 0 && standheight / (float)DEFAULT_MAXS_2 > scale)
	{
		scale = standheight / (float)DEFAULT_MAXS_2;
	}
	if (model_scale > 0 && BG_ModelScale(model_scale) > scale)
	{
		scale = BG_ModelScale(model_scale);
	}
	if (scale < 0.5f)
	{
		scale = 0.5f;
	}
	else if (scale > 3.0f)
	{
		scale = 3.0f;
	}
	if (shoulder <= 0.0f)
	{
		return normal;
	}
	return normal - AIM_CAMERA_SHOULDER * shoulder * scale;
}

// The ray a player's gun aims along (as SP WP_PlayerAimRay): his camera's, when it is his own view - within 15 degrees
// of where he looks and no further than 400 units from his eyes - starting level with him (a third person camera is
// behind him, and what stands between it and him is not his target); otherwise from his eyes along his view.
// Returns 0 (eyes), 1 (from the camera) or 2 (from the point level with him: the caller checks it for solid).
int BG_AimRayFromCamera(const vec3_t eye, const vec3_t view_dir, const vec3_t cam_org, const vec3_t cam_fwd,
	vec3_t start, vec3_t dir)
{
	vec3_t to_eye = { 0 };
	float level_with;

	VectorCopy(eye, start);
	VectorCopy(view_dir, dir);
	if (VectorLengthSquared(cam_fwd) < 0.5f || DotProduct(cam_fwd, view_dir) <= 0.966f
		|| DistanceSquared(cam_org, eye) >= 400.0f * 400.0f)
	{
		return 0;
	}
	VectorCopy(cam_fwd, dir);
	VectorSubtract(eye, cam_org, to_eye);
	level_with = DotProduct(to_eye, dir);
	if (level_with <= 0.0f)
	{
		VectorCopy(cam_org, start);
		return 1;
	}
	VectorMA(cam_org, level_with, dir, start);
	return 2;
}
#endif
