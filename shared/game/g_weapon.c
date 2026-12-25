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

// g_weapon.c
// perform the server side effects of a weapon firing

#include "game/g_local.h"
#ifdef SP_GAME
#include "game/g_functions.h"
#include "game/anims.h"
#else
#include "game/g_things.h"
#include "ghoul2/G2.h" // BONE_ANGLES_POSTMULT (the emplaced gun chair's swivel, 2026-11-18)
extern qboolean BG_VehicleModern(const Vehicle_t* p_veh);
extern float BG_WalkerHeadYaw(const vehicleInfo_t* info, float viewYaw, float bodyYaw);
extern qboolean jedi_npc_disruptor_dodge_evasion(gentity_t* self, gentity_t* shooter, vec3_t dmg_origin, int hit_loc);
#endif
#include "game/b_local.h" // AI clips and reloads (2026-10-31): combat points, NPC globals
#ifdef SP_GAME
#include "game/wp_saber.h"
#include "game/g_vehicles.h"
#include "game/w_local.h"
#include "cgame/cg_local.h"

vec3_t forward_vec, vright_vec, up;
vec3_t muzzle;
vec3_t muzzle2;

gentity_t* ent_list[MAX_GENTITIES];
extern qboolean PM_RunningAnim(int anim);
extern qboolean PM_WalkingAnim(int anim);
#else
#include "botlib/be_aas.h"
#include "qcommon/q_shared.h"
#include <qcommon\q_platform.h>
#include <qcommon\q_math.h>
#include <assert.h>
#include "game/bg_weapons.h"
#include "game/surfaceflags.h"
#include "game/bg_public.h"
#include "game/g_public.h"

static vec3_t forward, vright, up;
static vec3_t muzzle;
static vec3_t muzzle2;
static vec3_t forward2; // where the second pistol (the droideka's left arm) points: as the first, but for an NPC (2026-12-23)
#endif
extern qboolean PM_InKnockDown(const playerState_t* ps);
#ifdef SP_GAME
extern Vehicle_t* G_IsRidingVehicle(const gentity_t* pEnt);
#else
extern void G_Knockdown(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, const qboolean breakSaberLock);
qboolean PM_RunningAnim(int anim);
qboolean PM_WalkingAnim(int anim);
float Distance2(const vec3_t p1, const vec3_t p2);
#endif
extern qboolean WalkCheck(const gentity_t* self);
#ifdef SP_GAME
extern qboolean PM_ReloadAnim(int anim);
extern qboolean PM_WeponRestAnim(int anim);
#else
extern qboolean PM_CrouchAnim(int anim);
const int FROZEN_TIME = 5000;

extern qboolean WP_DoingForcedAnimationForForcePowers(const gentity_t* self);
extern int WP_SaberMustBoltBlock(gentity_t* self, const gentity_t* atk, qboolean check_b_box_block, vec3_t point, int rSaberNum, int rBladeNum);
extern int WP_SaberMustDisruptorBlock(gentity_t* self, const gentity_t* atk, qboolean check_b_box_block, vec3_t point, int rSaberNum, int rBladeNum);
extern int wp_player_must_dodge(const gentity_t* self, const gentity_t* shooter);
extern qboolean WP_SaberBlockBolt(gentity_t* self, vec3_t hitloc, qboolean missileBlock);
extern void G_MissileReflectEffect(const gentity_t* ent, vec3_t dir);
extern void WP_ForcePowerDrain(playerState_t* ps, forcePowers_t force_power, int override_amt);
extern void Sphereshield_Off(gentity_t* self);
#endif
extern int fire_deley_time();
extern qboolean IsHoldingReloadableGun(const gentity_t* ent);

#ifdef SP_GAME
// some naughty little things that are used cg side
int g_rocketLockEntNum = ENTITYNUM_NONE;
int g_rocketLockTime = 0;
int g_rocketSlackTime = 0;

// Weapon Helper Functions
float weaponSpeed[WP_NUM_WEAPONS][2] =
{
	{ 0, 0 }, //WP_NONE,
	{ 0, 0 },
	//WP_SABER,				 // NOTE: lots of code assumes this is the first weapon (... which is crap) so be careful -Ste.
	{ BRYAR_PISTOL_VEL,BRYAR_PISTOL_VEL }, //WP_BLASTER_PISTOL,
	{ BLASTER_VELOCITY,BLASTER_VELOCITY }, //WP_BLASTER,
	{ Q3_INFINITE,Q3_INFINITE }, //WP_DISRUPTOR,
	{ BOWCASTER_VELOCITY,BOWCASTER_VELOCITY }, //WP_BOWCASTER,
	{ REPEATER_VELOCITY,REPEATER_ALT_VELOCITY }, //WP_REPEATER,
	{ DEMP2_VELOCITY,DEMP2_ALT_RANGE }, //WP_DEMP2,
	{ FLECHETTE_VEL,FLECHETTE_MINE_VEL }, //WP_FLECHETTE,
	{ ROCKET_VELOCITY,ROCKET_ALT_VELOCITY }, //WP_ROCKET_LAUNCHER,
	{ TD_VELOCITY,TD_ALT_VELOCITY }, //WP_THERMAL,
	{ 0, 0 }, //WP_TRIP_MINE,
	{ 0, 0 }, //WP_DET_PACK,
	{ CONC_VELOCITY,Q3_INFINITE }, //WP_CONCUSSION,
	{ 0, 0 }, //WP_MELEE,			// Any ol' melee attack
	{ 0, 0 }, //WP_STUN_BATON,
	{ BRYAR_PISTOL_VEL,BRYAR_PISTOL_VEL }, //WP_BRYAR_PISTOL,
	{ BRYAR_PISTOL_VEL,BRYAR_PISTOL_VEL }, //WP_SBD_PISTOL,
	{ CLONECOMMANDO_VELOCITY, CLONECOMMANDO_VELOCITY }, // WP_WRIST_BLASTER
	{ EMPLACED_VEL,EMPLACED_VEL }, //WP_EMPLACED_GUN,
	{ BLASTER_VELOCITY, BLASTER_VELOCITY }, // WP_DROIDEKA
	{ BRYAR_PISTOL_VEL,BRYAR_PISTOL_VEL }, //WP_BOT_LASER,		// Probe droid	- Laser blast
	{ 0, 0 }, //WP_TURRET,			// turret guns
	{ ATST_MAIN_VEL,ATST_MAIN_VEL }, //WP_ATST_MAIN,
	{ ATST_SIDE_MAIN_VELOCITY,ATST_SIDE_ALT_NPC_VELOCITY }, //WP_ATST_SIDE,
	{ EMPLACED_VEL,EMPLACED_VEL }, //WP_TIE_FIGHTER,
	{ EMPLACED_VEL,REPEATER_ALT_VELOCITY }, //WP_RAPID_FIRE_CONC,
	{ BRYAR_PISTOL_VEL,BRYAR_PISTOL_VEL }, //WP_JAWA,
	{ TUSKEN_RIFLE_VEL,TUSKEN_RIFLE_VEL }, //WP_TUSKEN_RIFLE,
	{ 0, 0 }, //WP_TUSKEN_STAFF,
	{ 0, 0 }, //WP_SCEPTER,
	{ 0, 0 }, //WP_NOGHRI_STICK,
	{ Z6_ROTARY_CANNON_VELOCITY, Z6_ROTARY_CANNON_VELOCITY }, //WP_Z6_ROTARY_CANNON,
};

float WP_SpeedOfMissileForWeapon(const int wp, const qboolean alt_fire)
{
	if (alt_fire)
	{
		return weaponSpeed[wp][1];
	}
	return weaponSpeed[wp][0];
}

//-----------------------------------------------------------------------------
void WP_TraceSetStart(const gentity_t* ent, vec3_t start)
//-----------------------------------------------------------------------------
{
	//make sure our start point isn't on the other side of a wall
	trace_t tr;
	vec3_t ent_mins = {}, newstart = {};
	vec3_t ent_maxs = {};

	VectorSet(ent_maxs, 5, 5, 5);
	VectorScale(ent_maxs, -1, ent_mins);

	if (!ent->client)
	{
		return;
	}

	VectorCopy(ent->currentOrigin, newstart);
	newstart[2] = start[2]; // force newstart to be on the same plane as the muzzle ( start )

	gi.trace(&tr, newstart, ent_mins, ent_maxs, start, ent->s.number, MASK_SOLID | CONTENTS_SHOTCLIP,
		static_cast<EG2_Collision>(0), 0);

	if (tr.startsolid || tr.allsolid)
	{
		// there is a problem here..
		return;
	}

	if (tr.fraction < 1.0f)
	{
		VectorCopy(tr.endpos, start);
	}
}

//-----------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------------
// Weapon variants (2026-10-31, DH: every gunner NPC its own gun, the SJE guns; see weapons.h)
// ---------------------------------------------------------------------------------------------------------------
extern cvar_t* g_weaponVariants;
extern void G_CreateG2AttachedWeaponModel(gentity_t* ent, const char* ps_weapon_model, int bolt_num, int weapon_num);

// the means of death a base weapon's shots do (so a variant only scales its own gun's damage)
static bool WV_ModOfWeapon(const int weapon, const int mod)
{
	switch (weapon)
	{
	case WP_BLASTER_PISTOL:
		return mod == MOD_BRYAR || mod == MOD_BRYAR_ALT;
	case WP_BLASTER:
		return mod == MOD_BLASTER || mod == MOD_BLASTER_ALT;
	case WP_DISRUPTOR:
		return mod == MOD_DISRUPTOR || mod == MOD_SNIPER;
	case WP_BOWCASTER:
		return mod == MOD_BOWCASTER || mod == MOD_BOWCASTER_ALT;
	case WP_REPEATER:
		return mod == MOD_REPEATER || mod == MOD_REPEATER_ALT;
#else
#define RUNNING_SPREAD			1.7f
#define WALKING_SPREAD			1.4f

// SDB Pistol
//--------
//spread for the sbd pistol.
#define SBD_PISTOL_DAMAGE			10

// Bryar Pistol
//--------
#define BRYAR_PISTOL_VEL			2000
#define BRYAR_PISTOL_DAMAGE			15
#define BRYAR_CHARGE_UNIT			200.0f	// bryar charging gives us one more unit every 200ms--if you change this, you'll have to do the same in bg_pmove

#define BRYAR_ALT_SIZE				1.0f

// E11 Blaster
//---------
#define BLASTER_MAIN_SPREAD			0.5f
#define BLASTER_ALT_SPREAD			1.0f
#define BLASTER_NPC_SPREAD			0.75f
#define BLASTER_VELOCITY			2300
#define BLASTER_NPC_VEL_CUT			0.5f
#define BLASTER_NPC_HARD_VEL_CUT	0.7f
#define BLASTER_DAMAGE				25
#define	BLASTER_NPC_DAMAGE_EASY		8
#define	BLASTER_NPC_DAMAGE_NORMAL	20
#define	BLASTER_NPC_DAMAGE_HARD		35
#define	SJE_BLASTER_NPC_DAMAGE_HARD		50

// Tenloss Disruptor
//----------
#define DISRUPTOR_MAIN_DAMAGE			30 //40
#define DISRUPTOR_MAIN_DAMAGE_SIEGE		50
#define DISRUPTOR_NPC_MAIN_DAMAGE_CUT	0.25f

#define DISRUPTOR_ALT_DAMAGE			900
#define DISRUPTOR_NPC_ALT_DAMAGE_CUT	0.2f
#define DISRUPTOR_ALT_TRACES			3		// can go through a max of 3 damageable(sp?) entities
#define DISRUPTOR_CHARGE_UNIT			50.0f	// distruptor charging gives us one more unit every 50ms--if you change this, you'll have to do the same in bg_pmove

#define DISRUPTOR_SHOT_SIZE				2		//disruptor shot size.  Was originally 0

// Wookiee Bowcaster
//----------
#define	BOWCASTER_DAMAGE			30
#define	BOWCASTER_VELOCITY			1600
#define BOWCASTER_SPLASH_DAMAGE		0
#define BOWCASTER_SPLASH_RADIUS		0
#define BOWCASTER_SIZE				2

#define BOWCASTER_ALT_SPREAD		0.5f
#define BOWCASTER_VEL_RANGE			0.3f
#define BOWCASTER_CHARGE_UNIT		200.0f	// bowcaster charging gives us one more unit every 200ms--if you change this, you'll have to do the same in bg_pmove

// Heavy Repeater
//----------
#define REPEATER_SPREAD				0.3f
#define REPEATER_NPC_SPREAD			0.7f
#define	REPEATER_DAMAGE				8
#define	REPEATER_VELOCITY			2000

#define REPEATER_ALT_SIZE				3	// half of bbox size
#define	REPEATER_ALT_DAMAGE				60
#define REPEATER_ALT_SPLASH_DAMAGE		60
#define REPEATER_ALT_SPLASH_RADIUS		128
#define REPEATER_ALT_SPLASH_RAD_SIEGE	80
#define	REPEATER_ALT_VELOCITY			1100

// Z-6 Rotary Cannon (from MovieDuels)
//----------
#define Z6_ROTARY_CANNON_SPREAD			1.1f
#define Z6_ROTARY_CANNON_VELOCITY		2200
#define Z6_ROTARY_CANNON_DAMAGE			12
#define Z6_ROTARY_CANNON_NPC_DAMAGE		10

// DEMP2
//----------
#define	DEMP2_DAMAGE				35
#define	DEMP2_VELOCITY				2000
#define	DEMP2_SIZE					2		// half of bbox size

#define DEMP2_ALT_DAMAGE			8 //12		// does 12, 36, 84 at each of the 3 charge levels.
#define DEMP2_CHARGE_UNIT			700.0f	// demp2 charging gives us one more unit every 700ms--if you change this, you'll have to do the same in bg_weapons

#define DEMP2_ALT_RANGE				4096
#define DEMP2_ALT_SPLASHRADIUS		256

// Golan Arms Flechette
//---------
#define FLECHETTE_SHOTS				5
#define FLECHETTE_SPREAD			0.5f
#define FLECHETTE_DAMAGE			5
#define FLECHETTE_VEL				3100
#define FLECHETTE_SIZE				1
#define FLECHETTE_MINE_RADIUS_CHECK	256
#define FLECHETTE_ALT_DAMAGE		60
#define FLECHETTE_ALT_SPLASH_DAM	60
#define FLECHETTE_ALT_SPLASH_RAD	128

// Personal Rocket Launcher
//---------
#define	ROCKET_VELOCITY				1200
#define	ROCKET_DAMAGE				800
#define	ROCKET_SPLASH_DAMAGE		350
#define	ROCKET_SPLASH_RADIUS		256
#define ROCKET_SIZE					3
#define ROCKET_ALT_THINK_TIME		100

// Concussion Rifle
//---------
//primary
//man, this thing is too absurdly powerful. having to
//slash the values way down from sp.
#define	CONC_VELOCITY				1500
#define	CONC_DAMAGE					150
#define CONC_NPC_SPREAD				0.5f
#define	CONC_NPC_DAMAGE_EASY		15	// SP's (was 40 / 80 / 100, unused until the missions took SP's, 2026-12-10)
#define	CONC_NPC_DAMAGE_NORMAL		30
#define	CONC_NPC_DAMAGE_HARD		50
#define	CONC_SPLASH_DAMAGE			50
#define	CONC_SPLASH_RADIUS			300
//alt
#define CONC_ALT_DAMAGE				225
#define CONC_ALT_NPC_DAMAGE_EASY	10	// SP's (was 20 / 35 / 50, unused until the missions took SP's, 2026-12-10)
#define CONC_ALT_NPC_DAMAGE_MEDIUM	20
#define CONC_ALT_NPC_DAMAGE_HARD	30

// Stun Baton
//--------------
#define STUN_BATON_DAMAGE			20
#define STUN_BATON_ALT_DAMAGE		20
#define STUN_BATON_RANGE			8

// Melee
//--------------
#define MELEE_SWING1_DAMAGE			3
#define MELEE_SWING2_DAMAGE			5
#define MELEE_RANGE					8
#define MELEE_SWING_WOOKIE_DAMAGE	50
#define MELEE_SWING_EXTRA_DAMAGE	 15

// ATST Main Gun
//--------------
#define ATST_MAIN_VEL				4000	//
#define ATST_MAIN_DAMAGE			25		//
#define ATST_MAIN_SIZE				3		// make it easier to hit things

// ATST Side Gun
//---------------
#define ATST_SIDE_MAIN_DAMAGE				75
#define ATST_SIDE_MAIN_VELOCITY				1300
#define ATST_SIDE_MAIN_NPC_DAMAGE_EASY		30
#define ATST_SIDE_MAIN_NPC_DAMAGE_NORMAL	40
#define ATST_SIDE_MAIN_NPC_DAMAGE_HARD		50
#define ATST_SIDE_MAIN_SIZE					4
#define ATST_SIDE_MAIN_SPLASH_DAMAGE		10	// yeah, pretty small, either zero out or make it worth having?
#define ATST_SIDE_MAIN_SPLASH_RADIUS		16	// yeah, pretty small, either zero out or make it worth having?

#define ATST_SIDE_ALT_VELOCITY				1100
#define ATST_SIDE_ALT_NPC_VELOCITY			600
#define ATST_SIDE_ALT_DAMAGE				130

#define ATST_SIDE_ROCKET_NPC_DAMAGE_EASY	30
#define ATST_SIDE_ROCKET_NPC_DAMAGE_NORMAL	50
#define ATST_SIDE_ROCKET_NPC_DAMAGE_HARD	90

#define	ATST_SIDE_ALT_SPLASH_DAMAGE			130
#define	ATST_SIDE_ALT_SPLASH_RADIUS			200
#define ATST_SIDE_ALT_ROCKET_SIZE			5
#define ATST_SIDE_ALT_ROCKET_SPLASH_SCALE	0.5f	// scales splash for NPC's

// Missions (DH 2026-12-10): an NPC's shot deals SP's NPC damage for the difficulty (code/game/weapons.h, wp_*.cpp) -
// g_npcspskill is SP's g_spskill there, 2 (hard) in both games by default - not a player's. SP's numbers:
#define	REBELBLASTER_NPC_DAMAGE_EASY	8
#define	REBELBLASTER_NPC_DAMAGE_NORMAL	12
#define	REBELBLASTER_NPC_DAMAGE_HARD	16
#define	CLONERIFLE_NPC_DAMAGE_EASY		6
#define	CLONERIFLE_NPC_DAMAGE_NORMAL	12
#define	CLONERIFLE_NPC_DAMAGE_HARD		16
#define	CLONECOMMANDO_NPC_DAMAGE_EASY	10
#define	CLONECOMMANDO_NPC_DAMAGE_NORMAL	13
#define	CLONECOMMANDO_NPC_DAMAGE_HARD	15
#define	REBELRIFLE_NPC_DAMAGE_EASY		10
#define	REBELRIFLE_NPC_DAMAGE_NORMAL	20
#define	REBELRIFLE_NPC_DAMAGE_HARD		35
#define	JANGO_NPC_DAMAGE_EASY			6
#define	JANGO_NPC_DAMAGE_NORMAL			8
#define	JANGO_NPC_DAMAGE_HARD			15
#define	BOBA_NPC_DAMAGE_EASY			20
#define	BOBA_NPC_DAMAGE_NORMAL			25
#define	BOBA_NPC_DAMAGE_HARD			35
#define DISRUPTOR_NPC_MAIN_DAMAGE_EASY	5
#define DISRUPTOR_NPC_MAIN_DAMAGE_MEDIUM 10
#define DISRUPTOR_NPC_MAIN_DAMAGE_HARD	15
#define DISRUPTOR_NPC_ALT_DAMAGE_EASY	15
#define DISRUPTOR_NPC_ALT_DAMAGE_MEDIUM	25
#define DISRUPTOR_NPC_ALT_DAMAGE_HARD	30
#define	BOWCASTER_NPC_DAMAGE_EASY		12
#define	BOWCASTER_NPC_DAMAGE_NORMAL		24
#define	BOWCASTER_NPC_DAMAGE_HARD		36
#define	REPEATER_NPC_DAMAGE_EASY		2
#define	REPEATER_NPC_DAMAGE_NORMAL		4
#define	REPEATER_NPC_DAMAGE_HARD		10
#define	REPEATER_ALT_NPC_DAMAGE_EASY	15
#define	REPEATER_ALT_NPC_DAMAGE_NORMAL	30
#define	REPEATER_ALT_NPC_DAMAGE_HARD	45
#define	DEMP2_NPC_DAMAGE_EASY			6
#define	DEMP2_NPC_DAMAGE_NORMAL			12
#define	DEMP2_NPC_DAMAGE_HARD			20
#define ROCKET_NPC_DAMAGE_EASY			20
#define ROCKET_NPC_DAMAGE_NORMAL		40
#define ROCKET_NPC_DAMAGE_HARD			60

#define SP_ROCKET_SPLASH_DAMAGE			100	// SP's rocket splash, an NPC's rocket has it there
#define SP_ROCKET_SPLASH_RADIUS			160
#define SP_TD_DAMAGE					100	// SP's thermal detonator: an NPC's deals TD_NPC_DAMAGE_CUT of it there
#define SP_TD_SPLASH_DAM				90
#define SP_TD_SPLASH_RAD				128
#define TD_NPC_DAMAGE_CUT				0.6f

extern qboolean G_IsMission(void);
extern qboolean G_ControlledByPlayer(const gentity_t* self);

// SP's g_spskill choice: 0 easy, 1 normal, 2 and 3 hard
static int WP_SPSkillDamage(const int easy, const int normal, const int hard)
{
	if (g_npcspskill.integer <= 0)
	{
		return easy;
	}
	return g_npcspskill.integer == 1 ? normal : hard;
}

// SP's "ent->s.number != 0" (bowcaster, repeater, DEMP2, rocket, concussion, thermal): any shooter but a player
static qboolean WP_MissionNPCShot(const gentity_t* ent)
{
	return G_IsMission() && ent && ent->s.number >= MAX_CLIENTS ? qtrue : qfalse;
}

/*
Missions (DH 2026-12-13: "jede Waffe in MP wie in SP"): a PLAYER's weapon deals what it deals in SP - SP's damage,
splash and projectile speed (here), SP's shot delays and shot costs (bg_weapons.c BG_MissionWeaponData), and no close
range bonus (g_missile.c). MP's own numbers are tuned for
players against players (rocket 800, thermal detonator 500, charged disruptor 870+ ...): against the campaign's NPCs,
who have SP's health, they made some weapons kill everything at once and others weak.
SP's numbers are its code defaults (code/game/weapons.h, g_weaponLoad.cpp) with MD's ext_data/weapons.dat on top
(MD_Assets.pk3, the [dat] ones). g_missionSPWeapons 0: MP's numbers. Every other game type keeps MP's.
*/
#define SPW_PISTOL_DAMAGE			14		// bryar / blaster pistol, Rey's, the clone pistol; charged: times 1..5
#define SPW_PISTOL_VEL				1800
#define SPW_REBELBLASTER_DAMAGE		15		// [dat] 15 / 15
#define SPW_REBELBLASTER_VEL		2000
#define SPW_CLONERIFLE_DAMAGE		15		// [dat] 15 / 15
#define SPW_CLONECOMMANDO_DAMAGE	15		// [dat]
#define SPW_CLONECOMMANDO_ALT		20		// [dat]
#define SPW_Z6_DAMAGE				10		// [dat] 10 / 10
#define SPW_REBELRIFLE_DAMAGE		20		// [dat]
#define SPW_REBELRIFLE_ALT			15		// [dat]
#define SPW_JANGO_DAMAGE			8		// [dat] (the droideka's and the dual pistols' too)
#define SPW_JANGO_ALT				10		// [dat]
#define SPW_JANGO_VEL				3800
#define SPW_BOBA_DAMAGE				10		// [dat]
#define SPW_BOBA_ALT				35		// [dat]
#define SPW_DISRUPTOR_DAMAGE		14
#define SPW_DISRUPTOR_ALT_DAMAGE	12		// per charge step (1..10, one every 150 ms), plus half of the main damage
#define SPW_BOWCASTER_DAMAGE		45		// every bolt, main and alt
#define SPW_BOWCASTER_VEL			1300
#define SPW_REPEATER_DAMAGE			10
#define SPW_REPEATER_VEL			1600
#define SPW_DEMP2_DAMAGE			15
#define SPW_DEMP2_VEL				1800
#define SPW_DEMP2_ALT_DAMAGE		15		// the blast's damage to everyone it reaches, whatever the charge (wp_demp2.cpp)
#define SPW_FLECHETTE_SHOTS			6
#define SPW_FLECHETTE_DAMAGE		15
#define SPW_FLECHETTE_NPC_CUT		0.75f	// an NPC's pellet: this much of it (wp_flechette.cpp)
#define SPW_FLECHETTE_VEL			3500
#define SPW_FLECHETTE_NPC_VEL		1750	// an NPC's (wp_flechette.cpp: half of it at any difficulty)
#define SPW_FLECHETTE_SPREAD		3.0f
#define SPW_FLECHETTE_ALT_DAMAGE	20		// and its splash; the radius is the same (128)
#define SPW_ROCKET_DAMAGE			100
#define SPW_ROCKET_VEL				900
#define SPW_TD_TIME					4000
#define SPW_CONC_VEL				3000
#define SPW_STUN_BATON_DAMAGE		22
#define SPW_LT_DAMAGE				150

// a player's (or a bot's) shot in a mission, with SP's numbers on
static qboolean WP_MissionPlayerShot(const gentity_t* ent)
{
	return G_IsMission() && g_missionSPWeapons.integer && ent && ent->client && ent->s.number >= 0
		&& ent->s.number < MAX_CLIENTS ? qtrue : qfalse;
}

// MP's number, in a mission SP's for a player's shot
#define WP_SPW(ent, mp, sp)	(WP_MissionPlayerShot(ent) ? (sp) : (mp))

// the same for an NPC's shot too, where SP makes no difference between the two (2026-12-23)
#define WP_SPA(ent, mp, sp)	(WP_MissionPlayerShot(ent) || WP_MissionNPCShot(ent) ? (sp) : (mp))

// SP's blaster family (wp_blaster_rifle.cpp, wp_clone.cpp): an NPC nobody steers shoots the NPC damage of the
// difficulty, a mandalorian (SP NPC_IsMando) or a steered one the weapon's own SP damage. Outside missions: as before.
static int WP_MissionBlasterDamage(const gentity_t* ent, const int damage, const int spOwn, const int easy,
	const int normal, const int hard)
{
	if (WP_MissionPlayerShot(ent))
	{
		return spOwn; // (2026-12-13: a player's shot too, see WP_MissionPlayerShot)
	}
	if (!WP_MissionNPCShot(ent) || !ent->client)
	{
		return damage;
	}
	if (G_ControlledByPlayer(ent))
	{
		return spOwn;
	}
	switch (ent->client->NPC_class)
	{
	case CLASS_ROCKETTROOPER:
	case CLASS_BOBAFETT:
	case CLASS_JANGO:
	case CLASS_JANGODUAL:
	case CLASS_MANDO:
		return spOwn;
	default:
		return WP_SPSkillDamage(easy, normal, hard);
	}
}

// SP's blaster family again: the bolt of an NPC nobody steers flies slower than a player's, so there is a chance to evade
// it (SP's *_NPC_VEL_CUT: 0.5 of it, on hard 0.7); a mandalorian's or a steered one's does not (2026-12-23)
#define SPW_NPC_VEL_CUT				0.5f
#define SPW_NPC_HARD_VEL_CUT		0.7f

// SP NPC_IsMando (MP's class names)
static qboolean WP_WristShooterIsMando(const gentity_t* ent)
{
	switch (ent->client->NPC_class)
	{
	case CLASS_ROCKETTROOPER:
	case CLASS_BOBAFETT:
	case CLASS_JANGO:
	case CLASS_JANGODUAL:
	case CLASS_MANDO:
		return qtrue;
	default:
		return qfalse;
	}
}

static int WP_MissionBoltSpeed(const gentity_t* ent, const int velocity, const int spOwn, const float cut, const float hardCut)
{
	if (WP_MissionPlayerShot(ent))
	{
		return spOwn;
	}
	if (!WP_MissionNPCShot(ent))
	{
		return velocity;
	}
	if (!ent->client || G_ControlledByPlayer(ent) || WP_WristShooterIsMando(ent))
	{
		return spOwn;
	}
	return (int)(spOwn * (g_npcspskill.integer < 2 ? cut : hardCut));
}

// SP's spread of an NPC's shot, in degrees to either side (code/game/weapons.h, 2026-12-23): MP's own numbers left most
// of their bolts dead on, blasters 0.125, pistols none at all
#define SPW_NPC_SPREAD				0.9f	// pistols, the blaster family, bowcaster (SP: half of BLASTER_NPC_SPREAD)
#define SPW_NPC_ALT_SPREAD			1.0f	// BLASTER_ALT_SPREAD
#define SPW_NPC_RAPID_SPREAD		1.2f	// repeater, Z6
#define SPW_NPC_STICK_SPREAD		1.8f	// noghri stick, plus what his aim lacks
#define SPW_NPC_CONC_SPREAD			1.0f	// concussion rifle, plus what his aim lacks

extern qboolean NPC_IsNotHavingEnoughForceSight(const gentity_t* self);

// Missions: puts SP's spread on the angles of an NPC's shot (none in a vehicle or with force sight 2 and up). qfalse: not
// such a shot - a player, a bot, an NPC a player steers, another game type - and MP's own spread is due.
static qboolean WP_MissionNPCSpread(const gentity_t* ent, vec3_t angs, const float spread)
{
	if (!WP_MissionNPCShot(ent) || !ent->client || !ent->NPC || G_ControlledByPlayer(ent))
	{
		return qfalse;
	}
	if (ent->client->NPC_class != CLASS_VEHICLE && NPC_IsNotHavingEnoughForceSight(ent))
	{
		angs[PITCH] += Q_flrand(-1.0f, 1.0f) * spread;
		angs[YAW] += Q_flrand(-1.0f, 1.0f) * spread;
	}
	return qtrue;
}

// the way a pistol's bolt goes: straight ahead, but for the NPCs above. SP's jawa pistol (here the jawa's bryar) has none.
static void WP_PistolDir(const gentity_t* ent, const qboolean alt_fire, const vec3_t ahead, vec3_t dir)
{
	vec3_t angs = { 0 };

	vectoangles(ahead, angs);
	if (ent->client && ent->client->NPC_class != CLASS_JAWA
		&& WP_MissionNPCSpread(ent, angs, alt_fire ? SPW_NPC_ALT_SPREAD : SPW_NPC_SPREAD))
	{
		AngleVectors(angs, dir, NULL, NULL);
	}
	else
	{
		VectorCopy(ahead, dir);
	}
}

extern qboolean G_BoxInBounds(vec3_t point, vec3_t mins, vec3_t maxs, vec3_t boundsMins, vec3_t boundsMaxs);
extern qboolean G_HeavyMelee(const gentity_t* attacker);
extern void Jedi_Decloak(gentity_t* self);

static void WP_FireEmplaced(gentity_t* ent, qboolean alt_fire);

void laserTrapStick(gentity_t* ent, vec3_t endpos, vec3_t normal);

static void touch_NULL(gentity_t* ent, gentity_t* other, trace_t* trace)
{}

void laserTrapExplode(gentity_t* self);
void RocketDie(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod);

extern vmCvar_t g_vehAutoAimLead;

//We should really organize weapon data into tables or parse from the ext data so we have accurate info for this,
float WP_SpeedOfMissileForWeapon(int wp, qboolean alt_fire)
{
	return 500;
}

// ---------------------------------------------------------------------------------------------------------------
// Weapon variants (2026-10-31, DH: every gunner bot and NPC its own gun, the SJE guns; see bg_weapons.h)
// ---------------------------------------------------------------------------------------------------------------

// the means of death a base weapon's shots do (so a variant only scales its own gun's damage)
static qboolean WV_ModOfWeapon(const int weapon, const int mod)
{
	switch (weapon)
	{
	case WP_BRYAR_PISTOL:
	case WP_BRYAR_OLD:
		return mod == MOD_BRYAR_PISTOL || mod == MOD_BRYAR_PISTOL_ALT;
	case WP_BLASTER:
		return mod == MOD_BLASTER;
	case WP_DISRUPTOR:
		return mod == MOD_DISRUPTOR || mod == MOD_DISRUPTOR_SPLASH || mod == MOD_DISRUPTOR_SNIPER;
	case WP_BOWCASTER:
		return mod == MOD_BOWCASTER;
	case WP_REPEATER:
		return mod == MOD_REPEATER || mod == MOD_REPEATER_ALT || mod == MOD_REPEATER_ALT_SPLASH;
#endif
	case WP_DEMP2:
		return mod == MOD_DEMP2 || mod == MOD_DEMP2_ALT;
	case WP_FLECHETTE:
#ifdef SP_GAME
		return mod == MOD_FLECHETTE || mod == MOD_FLECHETTE_ALT;
	case WP_ROCKET_LAUNCHER:
		return mod == MOD_ROCKET || mod == MOD_ROCKET_ALT;
#else
		return mod == MOD_FLECHETTE || mod == MOD_FLECHETTE_ALT_SPLASH;
	case WP_ROCKET_LAUNCHER:
		return mod == MOD_ROCKET || mod == MOD_ROCKET_SPLASH || mod == MOD_ROCKET_HOMING || mod == MOD_ROCKET_HOMING_SPLASH;
#endif
	case WP_CONCUSSION:
		return mod == MOD_CONC || mod == MOD_CONC_ALT;
	default:
		return qfalse;
	}
}

#ifdef SP_GAME
static bool WV_IsAltMod(const int mod)
{
	return mod == MOD_BRYAR_ALT || mod == MOD_BLASTER_ALT || mod == MOD_SNIPER || mod == MOD_BOWCASTER_ALT
		|| mod == MOD_REPEATER_ALT || mod == MOD_DEMP2_ALT || mod == MOD_FLECHETTE_ALT || mod == MOD_ROCKET_ALT
		|| mod == MOD_CONC_ALT;
}
#else
static qboolean WV_IsAltMod(const int mod)
{
	return mod == MOD_BRYAR_PISTOL_ALT || mod == MOD_DISRUPTOR_SNIPER || mod == MOD_REPEATER_ALT
		|| mod == MOD_REPEATER_ALT_SPLASH || mod == MOD_DEMP2_ALT || mod == MOD_FLECHETTE_ALT_SPLASH
		|| mod == MOD_ROCKET_HOMING || mod == MOD_ROCKET_HOMING_SPLASH || mod == MOD_CONC_ALT;
}
#endif

// G_Damage: a shot from a variant gun does the variant's share of the base weapon's damage
int G_WeaponVariantDamage(const gentity_t* inflictor, const gentity_t* attacker, const int damage, const int mod)
{
	const weaponVariant_t* wv = NULL;

	if (damage <= 0)
	{
		return damage;
	}
	if (inflictor && inflictor->s.eType == ET_MISSILE && inflictor->s.weaponVariant)
	{
		// a shot: the variant it was fired with
		wv = BG_GetWeaponVariant(inflictor->s.weaponVariant, inflictor->s.weapon); // a shot: the variant it was fired with
	}
	else if (attacker && attacker->client && (!inflictor || inflictor == attacker))
	{
		// an instant hit (disruptor, conc alt): the gun in hand
		wv = BG_GetWeaponVariant(attacker->client->ps.weaponVariant, attacker->client->ps.weapon); // an instant hit
	}
	if (!wv || !WV_ModOfWeapon(wv->baseWeapon, mod))
	{
		return damage;
	}
	const int d = (int)(damage * wv->fire[WV_IsAltMod(mod) ? 1 : 0].damageScale + 0.5f);
	return d < 1 ? 1 : d;
}

static unsigned WV_NameHash(const char* name)
{
	unsigned h = 5381;

	if (!name)
	{
		return 0;
	}
	while (*name)
	{
#ifdef SP_GAME
		const unsigned char c = static_cast<unsigned char>(*name);
#else
		const unsigned char c = (unsigned char)*name;
#endif
		h = h * 33 + (unsigned)(c >= 'A' && c <= 'Z' ? c + 32 : c);
		name++;
	}
	return h;
}

// stormtroopers keep the stock gun (2026-11-10, DH): the stormtrooper NPC types never get a weapon variant, so plain
// troopers carry the stock E-11 and officers / commanders / snipers / rocket troopers the stock version of their own
// gun. Matched by NPC type, not class: CLASS_STORMTROOPER is also used by mercs, Lando, droids and others.
// A "_nina" suffix counts as the same type.
// droids keep their stock guns too, never a variant (JKG) gun (Jace 2026-12-17)
// stormtroopers keep the stock gun (as SP, 2026-11-18): the stormtrooper NPC types never get a weapon variant, so plain
// troopers carry the stock E-11 and officers / commanders / snipers / rocket troopers the stock version of their own
// gun. Matched by NPC type, not class: CLASS_STORMTROOPER is also used by mercs, Lando, droids and others. A "_nina"
// suffix counts as the same type. Bots are not NPCs and keep their variants.

// droids keep their stock guns too, never a variant (JKG) gun (Jace 2026-12-17)
static qboolean WV_IsDroidClass(const int npc_class)
{
	switch (npc_class)
	{
	case CLASS_ATST:
	case CLASS_GONK:
	case CLASS_INTERROGATOR:
	case CLASS_MARK1:
	case CLASS_MARK2:
	case CLASS_MOUSE:
	case CLASS_PROBE:
	case CLASS_PROTOCOL:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_SEEKER:
	case CLASS_SENTRY:
	case CLASS_SBD:
	case CLASS_DROIDEKA:
	case CLASS_OBJECT:
	case CLASS_ASSASSIN_DROID:
	case CLASS_SABER_DROID:
		return qtrue;
	default:
		return qfalse;
	}
}

static qboolean WV_IsStormtrooper(const gentity_t* ent)
{
	static const char* const st_types[] = {
		"stormtrooper", "stormtrooper2", "stormtrooper_blue", "stormtrooper_red",
		"snowtrooper", "snowtrooper2", "elitetrooper", "elitetrooper2",
		"stofficer", "stofficer2", "stofficeralt", "stcommander", "etofficer", "etcommander",
		"st_sniper", "sniper_stormtrooper", "rockettrooper", "rockettrooper_ver1",
		"jan", "jan2", "janjk2" // Jan Ors keeps her own gun too (Jace 2026-12-12)
	};
#ifdef SP_GAME
	if (!ent->NPC_type || !ent->NPC_type[0])
	{
		return qfalse;
	}
	char type[64] = {};
#else
	char type[64] = { 0 };
	size_t len = 0;
	int i = 0;

	if (!ent->NPC || !ent->NPC_type || !ent->NPC_type[0])
	{
		return qfalse;
	}
#endif
	Q_strncpyz(type, ent->NPC_type, sizeof type);
#ifdef SP_GAME
	const size_t len = strlen(type);
#else
	len = strlen(type);
#endif
	if (len > 5 && !Q_stricmp(type + len - 5, "_nina"))
	{
		type[len - 5] = '\0';
	}
#ifdef SP_GAME
	for (const char* const st : st_types)
	{
		if (!Q_stricmp(type, st))
		{
			return qtrue;
		}
	}
	return qfalse;
}

// the least used variant of this base weapon among the living; ties go by the NPC type (and entity number)
static int WV_PickVariant(const gentity_t* self, const int weapon)
{
	static int used[MAX_WEAPON_VARIANTS];
	int candidates[MAX_WEAPON_VARIANTS] = {};
	int num_candidates = 0;
	int least = 0x7fffffff;
	const int family = BG_WeaponVariantFamily(weapon);

	memset(used, 0, sizeof used);
	for (int i = 0; i < globals.num_entities; i++)
	{
		if (!PInUse(i))
		{
			continue;
		}
		const gentity_t* other = &g_entities[i];

		if (other == self || !other->client || other->health <= 0)
		{
			continue; // a dead NPC's gun is free again
		}
		if (other->client->ps.weaponVariant > 0 && other->client->ps.weaponVariant < bgNumWeaponVariants)
		{
			used[other->client->ps.weaponVariant]++;
		}
	}

	for (int v = 1; v < bgNumWeaponVariants; v++)
	{
		if (bgWeaponVariants[v].baseWeapon != family || !bgWeaponVariants[v].npcUse)
		{
			continue;
		}
		if (used[v] < least)
		{
			least = used[v];
			num_candidates = 0;
		}
		if (used[v] == least)
		{
			candidates[num_candidates++] = v;
		}
	}
	if (!num_candidates)
	{
		return 0;
	}
	return candidates[(WV_NameHash(self->NPC_type) + static_cast<unsigned>(self->s.number) * 7u) % static_cast<unsigned>(num_candidates)];
}

// ---------------------------------------------------------------------------------------------------------------
// Personal shields (2026-11-16, DH; from Jedi Knight Galaxies, see weapons.h / ext_data/sje_shields.dat)
// ---------------------------------------------------------------------------------------------------------------
extern cvar_t* g_npcShields;
extern Vehicle_t* G_IsRidingVehicle(const gentity_t* pEnt);
#else
	for (i = 0; i < (int)ARRAY_LEN(st_types); i++)
	{
		if (!Q_stricmp(type, st_types[i]))
		{
			return qtrue;
		}
	}
	return qfalse;
}
#endif

// what a shield stops: guns and explosions (not sabers, melee, Force powers, falls, the environment, fire / gas ticks)
// ---------------------------------------------------------------------------------------------------------------
// Personal shields (2026-11-16, DH; from Jedi Knight Galaxies, see weapons.h / ext_data/sje_shields.dat)
// ---------------------------------------------------------------------------------------------------------------

// what a shield stops: guns and explosions (not sabers, melee, Force powers, falls, the environment, fire / gas ticks)
static qboolean G_PersonalShieldBlocks(const int mod)
{
	switch (mod)
	{
#ifdef SP_GAME
	case MOD_BRYAR:
	case MOD_BRYAR_ALT:
	case MOD_BLASTER:
	case MOD_BLASTER_ALT:
	case MOD_DISRUPTOR:
	case MOD_SNIPER:
	case MOD_BOWCASTER:
	case MOD_BOWCASTER_ALT:
	case MOD_REPEATER:
	case MOD_REPEATER_ALT:
#else
	case MOD_BRYAR_PISTOL:
	case MOD_BRYAR_PISTOL_ALT:
	case MOD_BLASTER:
	case MOD_TURBLAST:
	case MOD_DISRUPTOR:
	case MOD_DISRUPTOR_SPLASH:
	case MOD_DISRUPTOR_SNIPER:
	case MOD_BOWCASTER:
	case MOD_REPEATER:
	case MOD_REPEATER_ALT:
	case MOD_REPEATER_ALT_SPLASH:
#endif
	case MOD_DEMP2:
	case MOD_DEMP2_ALT:
	case MOD_FLECHETTE:
#ifdef SP_GAME
	case MOD_FLECHETTE_ALT:
	case MOD_ROCKET:
	case MOD_ROCKET_ALT:
	case MOD_CONC:
	case MOD_CONC_ALT:
	case MOD_THERMAL:
	case MOD_THERMAL_ALT:
	case MOD_DETPACK:
	case MOD_LASERTRIP:
	case MOD_LASERTRIP_ALT:
	case MOD_SEEKER:
	case MOD_EMPLACED:
	case MOD_EXPLOSIVE:
	case MOD_EXPLOSIVE_SPLASH:
	case MOD_ENERGY:
	case MOD_ENERGY_SPLASH:
	case MOD_HEADSHOT:
	case MOD_BODYSHOT:
	case MOD_PISTOL:
	case MOD_PISTOL_ALT:
#else
	case MOD_FLECHETTE_ALT_SPLASH:
	case MOD_ROCKET:
	case MOD_ROCKET_SPLASH:
	case MOD_ROCKET_HOMING:
	case MOD_ROCKET_HOMING_SPLASH:
	case MOD_THERMAL:
	case MOD_THERMAL_SPLASH:
	case MOD_TRIP_MINE_SPLASH:
	case MOD_TIMED_MINE_SPLASH:
	case MOD_DET_PACK_SPLASH:
	case MOD_VEHICLE:
	case MOD_CONC:
	case MOD_CONC_ALT:
	case MOD_SENTRY:
	case MOD_TARGET_LASER:
	case MOD_VEH_EXPLOSION:
	case MOD_SEEKER:
	case MOD_HEADSHOT:
	case MOD_BODYSHOT:
#endif
	case MOD_Z6_ROTARY_CANNON:
		return qtrue;
	default:
		return qfalse;
	}
}

static const personalShield_t* G_PersonalShield(const gentity_t* ent)
{
	return ent && ent->shieldType > 0 && ent->shieldType < bgNumPersonalShields ? &bgPersonalShields[ent->shieldType] : NULL;
}

// put a shield on (0 = take it off): full charge
void G_PersonalShieldEquip(gentity_t* ent, const int type)
{
	const personalShield_t* sh = NULL;

	ent->shieldType = type > 0 && type < bgNumPersonalShields ? type : 0;
	sh = G_PersonalShield(ent);
	ent->shieldCharge = sh ? sh->capacity : 0;
	ent->shieldRecharging = 0;
	ent->shieldLastHit = 0;
	if (sh && sh->equipSound[0])
	{
#ifdef SP_GAME
		G_SoundOnEnt(ent, CHAN_AUTO, sh->equipSound);
#else
		G_Sound(ent, CHAN_AUTO, G_SoundIndex(sh->equipSound));
#endif
	}
}

// G_Damage, before the health goes down: the shield takes what it can of a gun / explosion hit; returns what is left
int G_PersonalShieldAbsorb(gentity_t* targ, const gentity_t* inflictor, const int mod, int take, const int dflags, const vec3_t dir)
{
	const personalShield_t* sh = G_PersonalShield(targ);
	int absorbed = 0;

	if (!sh || take <= 0 || !targ->client || targ->health <= 0 || targ->shieldCharge <= 0 || inflictor == targ
		|| dflags & DAMAGE_NO_PROTECTION || !G_PersonalShieldBlocks(mod))
	{
		if (sh && take > 0 && targ->health > 0 && inflictor != targ && G_PersonalShieldBlocks(mod))
		{
			targ->shieldLastHit = level.time; // an empty shield still waits out its cooldown
			targ->shieldRecharging = 0;
		}
		return take;
	}
	absorbed = take < targ->shieldCharge ? take : targ->shieldCharge;
	targ->shieldCharge -= absorbed;
	targ->shieldLastHit = level.time;
	targ->shieldRecharging = 0;

	{
		// the shield shell flash (CG_PlayerShieldHit) and a hit sound
		gentity_t* ev = G_TempEntity(targ->SHR_currentOrigin, EV_SHIELD_HIT);
		vec3_t d = { 0, 0, 1 };

		if (dir && VectorLengthSquared(dir) > 0.0f)
		{
			VectorCopy(dir, d);
			VectorNormalize(d);
		}
		ev->s.otherEntityNum = targ->s.number;
		ev->s.eventParm = DirToByte(d);
		ev->s.time2 = absorbed;
#ifdef SP_GAME
		G_SoundOnEnt(targ, CHAN_AUTO, va("sound/weapons/shield/shieldhit%d.mp3", Q_irand(1, 6)));
#else
		G_Sound(targ, CHAN_AUTO, G_SoundIndex(va("sound/weapons/shield/shieldhit%d.mp3", Q_irand(1, 6))));
#endif
	}
	if (targ->shieldCharge <= 0 && sh->brokenSound[0])
	{
#ifdef SP_GAME
		G_SoundOnEnt(targ, CHAN_AUTO, sh->brokenSound);
#else
		G_Sound(targ, CHAN_AUTO, G_SoundIndex(sh->brokenSound));
#endif
	}
	return take - absorbed;
}

// every think (G_WeaponVariantThink): recharging, NPCs' shields (g_npcShields)
void G_PersonalShieldThink(gentity_t* ent)
{
	gclient_t* cl = ent->client;
	const personalShield_t* sh = NULL;

	if (!cl)
	{
		return;
	}
	if (!ent->shieldChecked && ent->health > 0)
	{
		// a gunner NPC wears one now and then (a saber user, a droid or a creature never)
		ent->shieldChecked = 1;
#ifdef SP_GAME
		if ((ent->NPC && ent->s.number != 0) && (g_npcShields ? g_npcShields->integer : 0) > 0 && bgNumPersonalShields > 1 && cl->ps.weapon != WP_SABER
			&& cl->ps.weapon > WP_NONE && !G_IsRidingVehicle(ent) && Q_irand(1, 100) <= (g_npcShields ? g_npcShields->integer : 0))
		{
#else
		if ((ent->s.eType == ET_NPC || ent->r.svFlags & SVF_BOT) && g_npcShields.integer > 0 && bgNumPersonalShields > 1 && cl->ps.weapon != WP_SABER
			&& cl->ps.weapon > WP_NONE && !cl->ps.m_iVehicleNum && Q_irand(1, 100) <= g_npcShields.integer)
		{
#endif
			ent->shieldType = Q_irand(1, bgNumPersonalShields - 1);
			sh = G_PersonalShield(ent);
			ent->shieldCharge = sh ? sh->capacity : 0;
		}
	}
	sh = G_PersonalShield(ent);
#ifdef SP_GAME
	if (!sh)
	{
		return;
	}
	if (ent->health <= 0)
	{
		return;
	}
#else
	cl->ps.stats[STAT_SHIELD] = sh ? ent->shieldType << 10 | (ent->shieldCharge & 1023) : 0;
	if (!sh)
	{
		return;
	}
	if (ent->health <= 0)
	{
		ent->shieldWasDead = 1;
		return;
	}
	if (ent->shieldWasDead)
	{
		ent->shieldWasDead = 0; // respawned: a full shield
		ent->shieldCharge = sh->capacity;
		ent->shieldRecharging = 0;
	}
#endif
	if (ent->shieldCharge >= sh->capacity || level.time < ent->shieldLastHit + sh->cooldown)
	{
		return;
	}
	if (!ent->shieldRecharging)
	{
		ent->shieldRecharging = 1;
		ent->shieldNextRegen = level.time + sh->regen;
		if (sh->rechargeSound[0])
		{
#ifdef SP_GAME
			G_SoundOnEnt(ent, CHAN_AUTO, sh->rechargeSound);
#else
			G_Sound(ent, CHAN_AUTO, G_SoundIndex(sh->rechargeSound));
#endif
		}
	}
	while (level.time >= ent->shieldNextRegen && ent->shieldCharge < sh->capacity)
	{
		ent->shieldCharge++;
		ent->shieldNextRegen += sh->regen;
	}
	if (ent->shieldCharge >= sh->capacity)
	{
		ent->shieldCharge = sh->capacity;
		ent->shieldRecharging = 0;
		if (sh->chargedSound[0])
		{
#ifdef SP_GAME
			G_SoundOnEnt(ent, CHAN_AUTO, sh->chargedSound);
#else
			G_Sound(ent, CHAN_AUTO, G_SoundIndex(sh->chargedSound));
#endif
		}
	}
}

// "shield": list the shields, "shield <id or number>" puts one on, "shield off" takes it off
void Cmd_PersonalShield_f(gentity_t* ent)
{
	char arg[64] = { 0 };
	int type = 0;

	if (!ent || !ent->client)
	{
		return;
	}
#ifdef SP_GAME
	Q_strncpyz(arg, gi.argv(1), sizeof arg);
#else
	if (!g_personalShields.integer)
	{
		trap->SendServerCommand(ent - g_entities, "print \"Personal shields are off on this server (g_personalShields 0).\n\"");
		return;
	}
	trap->Argv(1, arg, sizeof arg);
#endif
	if (!arg[0])
	{
		int i = 0;

		for (i = 1; i < bgNumPersonalShields; i++)
		{
#ifdef SP_GAME
			gi.Printf(va("%2i %-16s %s (%i)\n", i, bgPersonalShields[i].name, bgPersonalShields[i].displayName, bgPersonalShields[i].capacity));
		}
		gi.Printf(va("%i shields, now: %s\n", bgNumPersonalShields - 1, G_PersonalShield(ent) ? G_PersonalShield(ent)->name : "none"));
#else
			trap->SendServerCommand(ent - g_entities, va("print \"%2i %-16s %s (%i)\n\"", i, bgPersonalShields[i].name, bgPersonalShields[i].displayName, bgPersonalShields[i].capacity));
		}
		trap->SendServerCommand(ent - g_entities, va("print \"%i shields, now: %s\n\"", bgNumPersonalShields - 1, G_PersonalShield(ent) ? G_PersonalShield(ent)->name : "none"));
#endif
		return;
	}
	if (!Q_stricmp(arg, "off") || !Q_stricmp(arg, "none") || !Q_stricmp(arg, "0"))
	{
		G_PersonalShieldEquip(ent, 0);
		return;
	}
	type = BG_PersonalShieldByName(arg);
	if (!type)
	{
		type = atoi(arg);
	}
	if (type <= 0 || type >= bgNumPersonalShields)
	{
#ifdef SP_GAME
		gi.Printf("No such shield (\\shield lists them).\n");
#else
		trap->SendServerCommand(ent - g_entities, "print \"No such shield (\\shield lists them).\n\"");
#endif
		return;
	}
	G_PersonalShieldEquip(ent, type);
}

#ifdef SP_GAME
// every think, before the move (ClientThink_real): gunner NPCs get a variant of the gun in their hand, and the gun
// model in the hand becomes the variant's
extern void G_GrenadeClientThink(gentity_t* ent);
#else
static void G_GrenadeClientThink(gentity_t* ent);
#endif
extern void G_Shop_PlayerThink(gentity_t* ent);

#ifdef SP_GAME
void G_WeaponVariantThink(gentity_t* ent)
{
	gclient_t* cl = ent->client;

	G_GrenadeClientThink(ent); // grenades (2026-10-31, wp_thermal.cpp): cooking in hand, burning / poisoned people
	G_PersonalShieldThink(ent); // personal shields (2026-11-16)
	if (cl && ent->s.number == 0)
	{
		G_Shop_PlayerThink(ent); // the shop (2026-10-31, g_pazaak.cpp): the player's owned gun looks
		if (cl->NPC_class == CLASS_SBD)
		{
			cl->ps.weaponVariant = 0; // (DH 2026-12-10) the SBD fires its own arm gun only, never a variant (JKG) gun
		}
		return;
	}

	if (!cl || !ent->NPC || ent->s.number == 0)
	{
		return; // NPCs only: the player gets one only from the weaponvariant cheat
	}

	const int old_variant = cl->ps.weaponVariant;
	const int weapon = cl->ps.weapon;

	if (!g_weaponVariants->integer || bgNumWeaponVariants <= 1
		|| weapon == WP_SABER || BG_HasWeapon(&cl->ps, WP_SABER) || cl->NPC_class == CLASS_VEHICLE
		|| WV_IsStormtrooper(ent) || cl->NPC_class == CLASS_BOBAFETT || cl->NPC_class == CLASS_MANDO
		|| cl->NPC_class == CLASS_SBD || WV_IsDroidClass(cl->NPC_class))
	{
		// nor droids (Jace 2026-12-17)
		// off, or a saber user (never, DH), or a vehicle, or a stormtrooper (stock guns, DH 2026-11-10); Boba / Mando: own guns + flamethrower (DH 2026-12-03)
		// the super battle droid: its base weapon only, never a variant (JKG) gun (DH 2026-12-10)
		cl->ps.weaponVariant = 0;
	}
	else if (old_variant && BG_GetWeaponVariant(old_variant, weapon))
	{
		return; // has one for this gun
	}
	else if (!BG_WeaponVariantCount(weapon) || weapon == WP_THERMAL)
	{
		// no variants for what's in hand (melee...), or a grenade (its type is picked when thrown, G_GrenadeVariant):
		// keep the old one for when the gun comes back
		return;
	}
	else
	{
		cl->ps.weaponVariant = WV_PickVariant(ent, weapon);
	}

	if (cl->ps.weaponVariant != old_variant && ent->weaponModel[0] > 0 && ent->ghoul2.size()
		&& weapon > WP_NONE && weapon != WP_SABER)
	{
		// the gun in the hand changes to the new variant's (or back to the stock one)
		gi.G2API_RemoveGhoul2Model(ent->ghoul2, ent->weaponModel[0]);
		ent->weaponModel[0] = -1;
		G_CreateG2AttachedWeaponModel(ent, weaponData[weapon].weaponMdl, ent->handRBolt, 0);
	}
}

gentity_t* CreateMissile(vec3_t org, vec3_t dir, const float vel, const int life, gentity_t* owner,
	const qboolean alt_fire)
	//-----------------------------------------------------------------------------
{
	gentity_t* missile = G_Spawn();

	missile->nextthink = level.time + life;
	missile->e_ThinkFunc = thinkF_G_FreeEntity;
	missile->s.eType = ET_MISSILE;
	missile->owner = owner;
	//lmo tag owner info into state for duel Nox
	missile->s.otherEntityNum = owner->s.number;

	const Vehicle_t* p_veh = G_IsRidingVehicle(owner);

	missile->alt_fire = alt_fire;

	missile->s.pos.trType = TR_LINEAR;
	missile->s.pos.trTime = level.time; // - 10;	// move a bit on the very first frame
	VectorCopy(org, missile->s.pos.trBase);
	{
		// weapon variants (2026-10-31): the shot carries the shooter's gun variant (its shot, impact effects and damage
		// scale, see G_WeaponVariantDamage) and flies at the variant's speed
		float speed = vel;
		const weaponVariant_t* wv = owner && owner->client
			? BG_GetWeaponVariant(owner->client->ps.weaponVariant, owner->client->ps.weapon) : nullptr;

		if (wv && !p_veh)
		{
			missile->s.weaponVariant = owner->client->ps.weaponVariant;
			speed *= wv->fire[alt_fire ? 1 : 0].speedScale;
		}
		VectorScale(dir, speed, missile->s.pos.trDelta);
	}
	if (p_veh)
	{
		missile->s.eFlags |= EF_USE_ANGLEDELTA;
		vectoangles(missile->s.pos.trDelta, missile->s.angles);
		VectorMA(missile->s.pos.trDelta, 2.0f, p_veh->m_pParentEntity->client->ps.velocity, missile->s.pos.trDelta);
	}

	VectorCopy(org, missile->currentOrigin);
	gi.linkentity(missile);

	return missile;
}

//-----------------------------------------------------------------------------
void WP_Stick(gentity_t* missile, const trace_t* trace, const float fudge_distance)
//-----------------------------------------------------------------------------
{
	vec3_t org = {}, ang = {};

	// not moving or rotating
	missile->s.pos.trType = TR_STATIONARY;
	VectorClear(missile->s.pos.trDelta);
	VectorClear(missile->s.apos.trDelta);

	// so we don't stick into the wall
	VectorMA(trace->endpos, fudge_distance, trace->plane.normal, org);
	G_SetOrigin(missile, org);

	vectoangles(trace->plane.normal, ang);
	G_SetAngles(missile, ang);

	// I guess explode death wants me as the normal?
	//	VectorCopy( trace->plane.normal, missile->pos1 );
	gi.linkentity(missile);
#else
static void G_GrenadeClientThink(gentity_t* ent);
static int WV_PickVariant(const gentity_t* self, const int weapon);

void G_WeaponVariantThink(gentity_t* ent)
{
	gclient_t* cl = ent->client;

	if (!cl)
	{
		return;
	}
	G_GrenadeClientThink(ent); // grenades (2026-10-31): cooking in hand, burning / poisoned people
	G_PersonalShieldThink(ent); // personal shields (2026-11-16)
	if (ent->s.number < MAX_CLIENTS && !(ent->r.svFlags & SVF_BOT))
	{
		G_Shop_PlayerThink(ent); // a player: the gun looks he owns (the shop, 2026-10-31, g_pazaak.c)
		if (cl->ps.botclass == BCLASS_SBD)
		{
			cl->ps.weaponVariant = 0; // (DH 2026-12-10) the SBD fires its own arm gun only, never a variant (JKG) gun
		}
		return;
	}
	if (!g_weaponVariants.integer || bgNumWeaponVariants <= 1)
	{
		cl->ps.weaponVariant = 0;
		return;
	}

	const int weapon = cl->ps.weapon;

	if (weapon == WP_SABER || BG_HasWeapon(cl->ps.stats, WP_SABER) || ent->s.NPC_class == CLASS_VEHICLE
		|| WV_IsStormtrooper(ent) || (ent->NPC && (cl->NPC_class == CLASS_BOBAFETT || cl->NPC_class == CLASS_MANDO))
		|| ent->s.NPC_class == CLASS_SBD || (ent->NPC && cl->NPC_class == CLASS_SBD)
		|| (ent->s.number < MAX_CLIENTS && cl->ps.botclass == BCLASS_SBD)
		|| (ent->NPC && WV_IsDroidClass(cl->NPC_class)) || WV_IsDroidClass(ent->s.NPC_class)
		|| (ent->s.number < MAX_CLIENTS && WV_IsDroidClass(BG_ClassCreatureNPCClass(cl->pers.botclass))))
	{
		// nor droids, NPC or bot of a droid class (Jace 2026-12-17)
		// saber users never (DH), vehicles neither, nor stormtroopers (stock guns, as SP, DH 2026-11-18); nor NPC Boba / Mando (own guns + flamethrower, 2026-12-03)
		// nor the super battle droid, NPC or bot: its base weapon only, never a variant (JKG) gun (DH 2026-12-10)
		cl->ps.weaponVariant = 0;
		return;
	}
	if (cl->ps.weaponVariant && BG_GetWeaponVariant(cl->ps.weaponVariant, weapon))
	{
		return; // has one for this gun
	}
	if (!BG_WeaponVariantCount(weapon) || weapon == WP_THERMAL)
	{
		// no variants for what's in hand (melee...), or a grenade (its type is picked when thrown, G_GrenadeVariant):
		// keep the old one for when the gun comes back
		return;
	}

	// back with the gun of the last life (bots respawn with an empty ps)
	if (BG_GetWeaponVariant(cl->pers.weaponVariant, weapon))
	{
		cl->ps.weaponVariant = cl->pers.weaponVariant;
		return;
	}

	cl->ps.weaponVariant = WV_PickVariant(ent, weapon);
	if (cl->ps.weaponVariant)
	{
		cl->pers.weaponVariant = cl->ps.weaponVariant;
	}
}

//-----------------------------------------------------------------------------
static void W_TraceSetStart(const gentity_t* ent, vec3_t start, vec3_t mins, vec3_t maxs)
//-----------------------------------------------------------------------------
{
	//make sure our start point isn't on the other side of a wall
	trace_t tr = { 0 };
	vec3_t ent_mins = { 0 };
	vec3_t ent_maxs = { 0 };
	vec3_t eye_point = { 0 };

	VectorAdd(ent->r.currentOrigin, ent->r.mins, ent_mins);
	VectorAdd(ent->r.currentOrigin, ent->r.maxs, ent_maxs);

	if (G_BoxInBounds(start, mins, maxs, ent_mins, ent_maxs))
	{
		return;
	}

	if (!ent->client)
	{
		return;
	}

	VectorCopy(ent->s.pos.trBase, eye_point);
	eye_point[2] += ent->client->ps.viewheight;

	trap->Trace(&tr, eye_point, mins, maxs, start, ent->s.number, MASK_SOLID | CONTENTS_SHOTCLIP, qfalse, 0, 0);

	if (tr.startsolid || tr.allsolid)
	{
		return;
	}

	if (tr.fraction < 1.0f)
	{
		VectorCopy(tr.endpos, start);
	}
}

/*
----------------------------------------------
	PLAYER WEAPONS
----------------------------------------------
*/

/*
======================================================================

BRYAR PISTOL

======================================================================
*/

//----------------------------------------------
static void WP_FireBryarPistol(gentity_t* ent, const qboolean alt_fire)
//---------------------------------------------------------
{
	int damage = WP_SPA(ent, BRYAR_PISTOL_DAMAGE, SPW_PISTOL_DAMAGE);

	const int velocity = WP_SPA(ent, BRYAR_PISTOL_VEL, SPW_PISTOL_VEL);
	vec3_t dir = { 0 };

	WP_PistolDir(ent, alt_fire, forward, dir);
	gentity_t* missile = CreateMissile(muzzle, dir, velocity, 10000, ent, alt_fire);
	// the second pistol's bolt only with two pistols (2026-12-13, as Jango's: it was made with every shot - with one
	// pistol an empty missile, no weapon, no clipmask, flew on unseen for 10 s and held an entity)
	WP_PistolDir(ent, alt_fire, forward2, dir);
	gentity_t* missile2 = ent->client->ps.eFlags & EF3_DUAL_WEAPONS
		? CreateMissile(muzzle2, dir, velocity, 10000, ent, alt_fire) : NULL;

	missile->classname = "bryar_proj";
	missile->s.weapon = WP_BRYAR_PISTOL;

	if (ent->client->ps.eFlags & EF3_DUAL_WEAPONS)
	{
		missile2->classname = "bryar_proj";
		missile2->s.weapon = WP_BRYAR_PISTOL;
	}

	if (alt_fire)
	{
		int count = (level.time - ent->client->ps.weaponChargeTime) / BRYAR_CHARGE_UNIT;

		if (count < 1)
		{
			count = 1;
		}
		else if (count > BRYAR_MAX_CHARGE)
		{
			count = BRYAR_MAX_CHARGE;
		}

		damage = BRYAR_PISTOL_ALT_DPDAMAGE + (float)count / BRYAR_MAX_CHARGE * (BRYAR_PISTOL_ALT_DPMAXDAMAGE -
			BRYAR_PISTOL_ALT_DPDAMAGE);
		if (WP_MissionPlayerShot(ent) || WP_MissionNPCShot(ent))
		{
			damage = SPW_PISTOL_DAMAGE * count; // (SP: the damage times the charge; an NPC does not charge)
		}

		missile->s.generic1 = count; // The missile will then render according to the charge level.

		float box_size = BRYAR_ALT_SIZE * (count * 0.5);

		VectorSet(missile->r.maxs, box_size, box_size, box_size);
		VectorSet(missile->r.mins, -box_size, -box_size, -box_size);

		if (ent->client->ps.eFlags & EF3_DUAL_WEAPONS)
		{
			count = (level.time - ent->client->ps.weaponChargeTime) / BRYAR_CHARGE_UNIT;

			if (count < 1)
			{
				count = 1;
			}
			else if (count > BRYAR_MAX_CHARGE)
			{
				count = BRYAR_MAX_CHARGE;
			}

			damage = BRYAR_PISTOL_ALT_DPDAMAGE + (float)count / BRYAR_MAX_CHARGE * (BRYAR_PISTOL_ALT_DPMAXDAMAGE -
				BRYAR_PISTOL_ALT_DPDAMAGE);
			if (WP_MissionPlayerShot(ent) || WP_MissionNPCShot(ent))
			{
				damage = SPW_PISTOL_DAMAGE * count; // (SP: the damage times the charge; an NPC does not charge)
			}

			missile2->s.generic1 = count;

			box_size = BRYAR_ALT_SIZE * (count * 0.5);

			VectorSet(missile2->r.maxs, box_size, box_size, box_size);
			VectorSet(missile2->r.mins, -box_size, -box_size, -box_size);
		}
	}

	missile->damage = damage;
	missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK;

	if (alt_fire)
	{
		missile->methodOfDeath = MOD_BRYAR_PISTOL_ALT;
	}
	else
	{
		missile->methodOfDeath = MOD_BRYAR_PISTOL;
	}
	missile->clipmask = MASK_SHOT;
	// we don't want it to bounce forever
	missile->bounceCount = 8;

	if (ent->client->ps.eFlags & EF3_DUAL_WEAPONS)
	{
		missile2->damage = damage;
		missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK;

		if (alt_fire)
		{
			missile->methodOfDeath = MOD_BRYAR_PISTOL_ALT;
		}
		else
		{
			missile->methodOfDeath = MOD_BRYAR_PISTOL;
		}
		missile2->clipmask = MASK_SHOT | CONTENTS_LIGHTSABER;
		// we don't want it to bounce forever
		missile2->bounceCount = 8;
	}
}

//----------------------------------------------
static void WP_FireBryarPistolold(gentity_t* ent, const qboolean alt_fire)
//---------------------------------------------------------
{
	int damage = WP_SPA(ent, SBD_PISTOL_DAMAGE, SPW_PISTOL_DAMAGE);

	vec3_t dir = { 0 };

	WP_PistolDir(ent, alt_fire, forward, dir);
	gentity_t* missile = CreateMissile(muzzle, dir, WP_SPA(ent, BRYAR_PISTOL_VEL, SPW_PISTOL_VEL), 10000, ent, alt_fire);

	missile->classname = "bryar_proj";
	missile->s.weapon = WP_BRYAR_OLD;

	if (alt_fire)
	{
		int count = (level.time - ent->client->ps.weaponChargeTime) / BRYAR_CHARGE_UNIT;

		if (count < 1)
		{
			count = 1;
		}
		else if (count > 5)
		{
			count = 5;
		}

		if (WP_MissionPlayerShot(ent) || WP_MissionNPCShot(ent))
		{
			damage *= count; // (SP: the damage times the charge)
		}
		else if (count > 1)
		{
			damage *= count * 1.7;
		}
		else
		{
			damage *= count * 1.5;
		}

		missile->s.generic1 = count; // The missile will then render according to the charge level.

		const float box_size = BRYAR_ALT_SIZE * (count * 0.5);

		VectorSet(missile->r.maxs, box_size, box_size, box_size);
		VectorSet(missile->r.mins, -box_size, -box_size, -box_size);
	}

	missile->damage = damage;
	missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK;
	if (alt_fire)
	{
		missile->methodOfDeath = MOD_BOWCASTER;
	}
	else
	{
		missile->methodOfDeath = MOD_BRYAR_PISTOL;
	}
	missile->clipmask = MASK_SHOT;

	// we don't want it to bounce forever
	missile->bounceCount = 8;
}

/*
======================================================================

GENERIC

======================================================================
*/

//---------------------------------------------------------
void WP_FireTurretMissile(gentity_t* ent, vec3_t start, vec3_t dir, const qboolean alt_fire, const int damage,
	const int velocity, const int mod,
	const gentity_t* ignore)
	//---------------------------------------------------------
{
	gentity_t* missile = CreateMissile(start, dir, velocity, 10000, ent, alt_fire);

	missile->classname = "generic_proj";
	missile->s.weapon = WP_TURRET;

	missile->damage = damage;
	missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK;
	missile->methodOfDeath = mod;
	missile->clipmask = MASK_SHOT;

	if (ignore)
	{
		missile->passThroughNum = ignore->s.number + 1;
	}

	// we don't want it to bounce forever
	missile->bounceCount = 8;
#endif
}

// This version shares is in the thinkFunc format
//-----------------------------------------------------------------------------
void WP_Explode(gentity_t* self)
//-----------------------------------------------------------------------------
{
	gentity_t* attacker = self;
	vec3_t forward_vec = { 0, 0, 1 };

	// stop chain reaction runaway loops
	self->takedamage = qfalse;

	self->s.loopSound = 0;

	//	VectorCopy( self->currentOrigin, self->s.pos.trBase );
	if (!self->client)
	{
		AngleVectors(self->s.angles, forward_vec, NULL, NULL);
	}

#ifdef SP_GAME
	if (self->fxID > 0)
	{
		G_PlayEffect(self->fxID, self->currentOrigin, forward_vec);
	}

	if (self->owner)
	{
		attacker = self->owner;
#else
	if (self->s.owner && self->s.owner != 1023)
	{
		attacker = &g_entities[self->s.owner];
#endif
	}
	else if (self->activator)
	{
		attacker = self->activator;
	}
#ifndef SP_GAME
	else if (self->client)
	{
		attacker = self;
	}
#endif

	if (self->splashDamage > 0 && self->splashRadius > 0)
	{
#ifdef SP_GAME
		G_RadiusDamage(self->currentOrigin, attacker, self->splashDamage, self->splashRadius, nullptr,
			MOD_EXPLOSIVE_SPLASH);
#else
		g_radius_damage(self->r.currentOrigin, attacker, self->splashDamage, self->splashRadius,
			0/*don't ignore attacker*/, self, MOD_UNKNOWN);
#endif
	}

	if (self->target)
	{
		G_UseTargets(self, attacker);
	}

	G_SetOrigin(self, self->SHR_currentOrigin);

	self->nextthink = level.time + 50;
#ifdef SP_GAME
	self->e_ThinkFunc = thinkF_G_FreeEntity;
}

// We need to have a dieFunc, otherwise G_Damage won't actually make us die.  I could modify G_Damage, but that entails too many changes
//-----------------------------------------------------------------------------
void WP_ExplosiveDie(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int meansOfDeath,
	int dflags, int hit_loc)
	//-----------------------------------------------------------------------------
{
	self->enemy = attacker;

	if (attacker && !attacker->s.number)
	{
		// less damage when shot by player
		self->splashDamage /= 3;
		self->splashRadius /= 3;
	}

	self->s.eFlags &= ~EF_FIRING; // don't draw beam if we are dead

	WP_Explode(self);
}

bool WP_MissileTargetHint(gentity_t* shooter, vec3_t start, vec3_t out)
{
	return false;
}

int G_GetHitLocFromTrace(trace_t* trace, const int mod)
{
	int hit_loc = HL_NONE;
	for (auto& i : trace->G2CollisionMap)
	{
		if (i.mEntityNum == -1)
		{
			break;
		}

		CCollisionRecord& coll = i;
		if (coll.mFlags & G2_FRONTFACE)
		{
			G_GetHitLocFromSurfName(&g_entities[coll.mEntityNum],
				gi.G2API_GetSurfaceName(&g_entities[coll.mEntityNum].ghoul2[coll.mModelIndex],
					coll.mSurfaceIndex), &hit_loc, coll.mCollisionPosition,
				nullptr, nullptr, mod);
			//we only want the first "entrance wound", so break
			break;
		}
	}
	return hit_loc;
}

//---------------------------------------------------------
void AddLeanOfs(const gentity_t* const ent, vec3_t point)
//---------------------------------------------------------
{
	if (ent->client)
	{
		if (ent->client->ps.leanofs)
		{
			vec3_t right = {};
			//add leaning offset
			AngleVectors(ent->client->ps.viewangles, nullptr, right, nullptr);
			VectorMA(point, static_cast<float>(ent->client->ps.leanofs), right, point);
		}
	}
}

//---------------------------------------------------------
void SubtractLeanOfs(const gentity_t* ent, vec3_t point)
//---------------------------------------------------------
{
	if (ent->client)
	{
		if (ent->client->ps.leanofs)
		{
			vec3_t right = {};
			//add leaning offset
			AngleVectors(ent->client->ps.viewangles, nullptr, right, nullptr);
			VectorMA(point, ent->client->ps.leanofs * -1, right, point);
		}
	}
}

//---------------------------------------------------------
void ViewHeightFix(const gentity_t* const ent)
//---------------------------------------------------------
{
	//FIXME: this is hacky and doesn't need to be here.  Was only put here to make up
	//for the times a crouch anim would be used but not actually crouching.
	//When we start calcing eyepos (SPOT_HEAD) from the tag_eyes, we won't need
	//this (or viewheight at all?)
	if (!ent)
		return;

	if (!ent->client || !ent->NPC)
		return;

	if (ent->client->ps.stats[STAT_HEALTH] <= 0)
		return; //dead

	if (ent->client->ps.legsAnim == BOTH_CROUCH1IDLE || ent->client->ps.legsAnim == BOTH_CROUCH1 || ent->client->ps.
		legsAnim == BOTH_CROUCH1WALK)
	{
		if (ent->client->ps.viewheight != ent->client->crouchheight + STANDARD_VIEWHEIGHT_OFFSET)
			ent->client->ps.viewheight = ent->client->crouchheight + STANDARD_VIEWHEIGHT_OFFSET;
	}
	else
	{
		if (ent->client->ps.viewheight != ent->client->standheight + STANDARD_VIEWHEIGHT_OFFSET)
			ent->client->ps.viewheight = ent->client->standheight + STANDARD_VIEWHEIGHT_OFFSET;
	}
}

qboolean W_AccuracyLoggableWeapon(const int weapon, const qboolean alt_fire, const int mod)
{
	if (mod != MOD_UNKNOWN)
	{
		switch (mod)
		{
			//standard weapons
		case MOD_PISTOL:
		case MOD_PISTOL_ALT:
		case MOD_BRYAR:
		case MOD_BRYAR_ALT:
		case MOD_BLASTER:
		case MOD_BLASTER_ALT:
		case MOD_DISRUPTOR:
		case MOD_SNIPER:
		case MOD_BOWCASTER:
		case MOD_BOWCASTER_ALT:
		case MOD_ROCKET:
		case MOD_ROCKET_ALT:
		case MOD_CONC:
		case MOD_CONC_ALT:
			return qtrue;
			//non-alt standard
		case MOD_REPEATER:
		case MOD_Z6_ROTARY_CANNON:
		case MOD_DEMP2:
		case MOD_FLECHETTE:
			return qtrue;
			//emplaced gun
		case MOD_EMPLACED:
			return qtrue;
			//atst
		case MOD_ENERGY:
		case MOD_EXPLOSIVE:
			if (weapon == WP_ATST_MAIN || weapon == WP_ATST_SIDE)
			{
				return qtrue;
			}
			break;
		default:;
		}
	}
	else if (weapon != WP_NONE)
	{
		switch (weapon)
		{
		case WP_BRYAR_PISTOL:
		case WP_SBD_PISTOL:
		case WP_WRIST_BLASTER:
		case WP_BLASTER_PISTOL:
		case WP_BLASTER:
		case WP_DISRUPTOR:
		case WP_BOWCASTER:
		case WP_ROCKET_LAUNCHER:
		case WP_CONCUSSION:
		case WP_Z6_ROTARY_CANNON:
		case WP_DROIDEKA:
			return qtrue;
			//non-alt standard
		case WP_REPEATER:
		case WP_DEMP2:
		case WP_FLECHETTE:
			if (!alt_fire)
			{
				return qtrue;
			}
			break;
			//emplaced gun
		case WP_EMPLACED_GUN:
			return qtrue;
			//atst
		case WP_ATST_MAIN:
		case WP_ATST_SIDE:
			return qtrue;
		default:;
		}
	}
	return qfalse;
}
#else
	self->think = G_FreeEntity;
}

//Currently only the seeker drone uses this, but it might be useful for other things as well.

//---------------------------------------------------------
void WP_FireGenericBlasterMissile(gentity_t* ent, vec3_t start, vec3_t dir, const qboolean alt_fire, const int damage,
	const int velocity,
	const int mod)
	//---------------------------------------------------------
{
	gentity_t* missile = CreateMissile(start, dir, velocity, 10000, ent, alt_fire);

	missile->classname = "generic_proj";
	missile->s.weapon = WP_BRYAR_PISTOL;

	missile->damage = damage;
	missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK;
	missile->methodOfDeath = mod;
	missile->clipmask = MASK_SHOT;

	// we don't want it to bounce forever
	missile->bounceCount = 8;
}

/*
======================================================================

BLASTER

======================================================================
*/

//---------------------------------------------------------
void WP_FireBlasterMissile(gentity_t* ent, vec3_t start, vec3_t dir, const qboolean alt_fire)
//---------------------------------------------------------
{
	const int velocity = WP_MissionBoltSpeed(ent, BLASTER_VELOCITY, BLASTER_VELOCITY, SPW_NPC_VEL_CUT, SPW_NPC_HARD_VEL_CUT);
	const int damage = BLASTER_DAMAGE;

	gentity_t* missile = CreateMissile(start, dir, velocity, 10000, ent, alt_fire);

	missile->classname = "blaster_proj";
	missile->s.weapon = WP_BLASTER;

	// Missions: SP's NPC damage (WP_MissionBlasterDamage). Everyone else keeps BLASTER_DAMAGE as before - the NPC / bot
	// block that stood here was overwritten by it right after and never acted (2026-12-10).
	missile->damage = WP_MissionBlasterDamage(ent, damage, BLASTER_DAMAGE, BLASTER_NPC_DAMAGE_EASY,
		BLASTER_NPC_DAMAGE_NORMAL, BLASTER_NPC_DAMAGE_HARD);

	missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK;
	missile->methodOfDeath = MOD_BLASTER;
	missile->clipmask = MASK_SHOT;

	// we don't want it to bounce forever
	missile->bounceCount = 8;
}

//---------------------------------------------------------
void WP_FireTurboLaserMissile(gentity_t* ent, vec3_t start, vec3_t dir)
//---------------------------------------------------------
{
	const int velocity = ent->mass; //FIXME: externalize

	gentity_t* missile = CreateMissile(start, dir, velocity, 10000, ent, qfalse);

	//use a custom shot effect
	missile->s.otherentityNum2 = ent->genericValue14;
	//use a custom impact effect
	missile->s.emplacedOwner = ent->genericValue15;

	missile->classname = "turbo_proj";
	missile->s.weapon = WP_TURRET;

	missile->damage = ent->damage; //FIXME: externalize
	missile->splashDamage = ent->splashDamage; //FIXME: externalize
	missile->splashRadius = ent->splashRadius; //FIXME: externalize
	missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK;
	missile->methodOfDeath = MOD_TARGET_LASER; //MOD_TURBLAST; //count as a heavy weap
	missile->splashMethodOfDeath = MOD_TARGET_LASER; //MOD_TURBLAST;// ?SPLASH;
	missile->clipmask = MASK_SHOT;

	// we don't want it to bounce forever
	missile->bounceCount = 8;

	//set veh as cgame side owner for purpose of fx overrides
	missile->s.owner = ent->s.number;

	//don't let them last forever
	missile->think = G_FreeEntity;
	missile->nextthink = level.time + 5000; //at 20000 speed, that should be more than enough
}

//---------------------------------------------------------
static void WP_FireEmplacedMissile(gentity_t* ent, vec3_t start, vec3_t dir, const qboolean alt_fire, gentity_t* ignore)
//---------------------------------------------------------
{
	const int velocity = BLASTER_VELOCITY;
	const int damage = BLASTER_DAMAGE;

	gentity_t* missile = CreateMissile(start, dir, velocity, 10000, ent, alt_fire);

	missile->classname = "emplaced_gun_proj";
	missile->s.weapon = WP_TURRET; //WP_EMPLACED_GUN;

	missile->activator = ignore;

	missile->damage = damage;
	missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK | DAMAGE_HEAVY_WEAP_CLASS;
	missile->methodOfDeath = MOD_VEHICLE;
	missile->clipmask = MASK_SHOT;

	if (ignore)
	{
		missile->passThroughNum = ignore->s.number + 1;
	}

	// we don't want it to bounce forever
	missile->bounceCount = 8;
}

// The spread rules a shot gets: qtrue = a human player's (crouch / aiming steady, running and fatigue widen it),
// qfalse = the NPC slop, which bots get too (bots and NPCs should not be told apart by how they shoot).
static qboolean G_WeaponPlayerAim(const gentity_t* ent)
{
	return ent->s.number < MAX_CLIENTS && !(ent->r.svFlags & SVF_BOT) && ent->s.eType != ET_NPC ? qtrue : qfalse;
}

//---------------------------------------------------------
void WP_FireWristMissile(gentity_t* ent, vec3_t start, vec3_t dir)
//---------------------------------------------------------
{
	const int velocity = BLASTER_VELOCITY;
	const int damage = BLASTER_DAMAGE;

	gentity_t* missile = CreateMissile(start, dir, velocity, 10000, ent, qfalse);

	missile->classname = "emplaced_gun_proj";
	missile->s.weapon = WP_BLASTER;

	missile->damage = damage;
	missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK | DAMAGE_HEAVY_WEAP_CLASS;
	missile->methodOfDeath = MOD_VEHICLE;
	missile->clipmask = MASK_SHOT;

	// we don't want it to bounce forever
	missile->bounceCount = 8;
}

//---------------------------------------------------------
static void WP_FireWrist(gentity_t* ent)
{
	vec3_t dir = { 0 }, angs = { 0 };

	// SAFETY: prevent NULL dereference (fixes C6011)
	if (ent->client == NULL)
	{
		Com_Printf(S_COLOR_YELLOW "WP_FireWrist: ent->client is NULL\n");
		return;
	}

	vectoangles(forward, angs);

	if (ent->client && ent->client->NPC_class == CLASS_VEHICLE)
	{
		// no inherent aim screw up
	}
	else if (NPC_IsNotHavingEnoughForceSight(ent))
	{
		// force sight 2+ gives perfect aim
		if (G_WeaponPlayerAim(ent))
		{
			if (PM_CrouchAnim(ent->client->ps.legsAnim))
			{
				// firing position
				angs[PITCH] += Q_flrand(-0.0f, 0.0f);
				angs[YAW] += Q_flrand(-0.0f, 0.0f);
			}
			else
			{
				if (PM_RunningAnim(ent->client->ps.legsAnim) ||
					ent->client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_ELEVEN)
				{
					// running or very fatigued
					angs[PITCH] += Q_flrand(-2.0f, 2.0f) * RUNNING_SPREAD;
					angs[YAW] += Q_flrand(-2.0f, 2.0f) * RUNNING_SPREAD;
				}
				else if (PM_WalkingAnim(ent->client->ps.legsAnim) ||
					ent->client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_HALF)
				{
					// walking or fatigued a bit
					angs[PITCH] += Q_flrand(-1.1f, 1.1f) * WALKING_SPREAD;
					angs[YAW] += Q_flrand(-1.1f, 1.1f) * WALKING_SPREAD;
				}
				else
				{
					// just standing
					angs[PITCH] += Q_flrand(-1.0f, 1.0f) * BLASTER_MAIN_SPREAD;
					angs[YAW] += Q_flrand(-1.0f, 1.0f) * BLASTER_MAIN_SPREAD;
				}
			}
		}
		else
		{
			// add some slop to the fire direction for NPCs
			angs[PITCH] += Q_flrand(-1.0f, 1.0f) * BLASTER_MAIN_SPREAD;
			angs[YAW] += Q_flrand(-1.0f, 1.0f) * BLASTER_MAIN_SPREAD;
		}
	}

	AngleVectors(angs, dir, NULL, NULL);

	WP_FireWristMissile(ent, muzzle, dir);
}

//---------------------------------------------------------
static void WP_FireBlaster(gentity_t* ent, const qboolean alt_fire)
{
	if (ent->client == NULL)
	{
		Com_Printf(S_COLOR_YELLOW "WP_FireBlaster: ent->client is NULL\n");
		return;
	}

	vec3_t dir = { 0 };
	vec3_t angs = { 0 };

	// Start from perfect forward aim
	vectoangles(forward, angs);

	const qboolean is_player_controlled = G_WeaponPlayerAim(ent); // was qtrue for bots (SVF_BOT): bots got the player spread, humans the NPC one
	const int mishap = ent->client ? ent->client->ps.BlasterAttackChainCount : 0;
	// Determine movement state
	const int running = (ent->client && PM_RunningAnim(ent->client->ps.legsAnim));
	const int walking = (ent->client && PM_WalkingAnim(ent->client->ps.legsAnim));

	float pitchSpread = 0.0f;
	float yawSpread = 0.0f;

	if (WP_MissionNPCSpread(ent, angs, alt_fire ? SPW_NPC_ALT_SPREAD : SPW_NPC_SPREAD))
	{
		// Missions: SP's
	}
	else if (!(ent->client && ent->client->NPC_class == CLASS_VEHICLE)) // if not a vehicle, apply spread
	{
		if (NPC_IsNotHavingEnoughForceSight(ent)) // if the NPC is not having enough force sight, apply spread
		{
			if (is_player_controlled == qtrue)
			{
				if ((PM_CrouchAnim(ent->client->ps.legsAnim) == qtrue) || g_entities[ent->s.number].client->IsAiming == qtrue)
				{
					pitchSpread = 0.0f;
					yawSpread = 0.0f;
				}
				else
				{
					if (running || mishap >= BLASTERMISHAPLEVEL_ELEVEN && g_entities[ent->s.number].client->IsAiming == qfalse)
					{
						angs[PITCH] += Q_flrand(-2.0f, 2.0f) * RUNNING_SPREAD;
						angs[YAW] += Q_flrand(-2.0f, 2.0f) * RUNNING_SPREAD;
					}
					else if (walking || mishap >= BLASTERMISHAPLEVEL_HEAVY && g_entities[ent->s.number].client->IsAiming == qfalse)
					{
						angs[PITCH] += Q_flrand(-1.5f, 1.5f) * WALKING_SPREAD;
						angs[YAW] += Q_flrand(-1.5f, 1.5f) * WALKING_SPREAD;
					}
					else
					{
						if (g_entities[ent->s.number].client->IsAiming == qfalse)
						{
							if (alt_fire == qtrue)
							{
								angs[PITCH] += Q_flrand(-1.0f, 1.0f) * BLASTER_ALT_SPREAD;
								angs[YAW] += Q_flrand(-1.0f, 1.0f) * BLASTER_ALT_SPREAD;
							}
							else
							{
								angs[PITCH] += Q_flrand(-1.0f, 1.0f) * BLASTER_MAIN_SPREAD;
								angs[YAW] += Q_flrand(-1.0f, 1.0f) * BLASTER_MAIN_SPREAD;
							}
						}
					}
				}
			}
			else
			{
				if (alt_fire == qtrue)
				{// NPCs have a much harder time hitting with alt fire, so we give them a bit of a boost
					pitchSpread = BLASTER_ALT_SPREAD;
					yawSpread = BLASTER_ALT_SPREAD;
				}
				else
				{
					pitchSpread = BLASTER_NPC_SPREAD * 0.5f;
					yawSpread = BLASTER_NPC_SPREAD * 0.5f;
				}
			}
		}

		// Apply randomised spread
		angs[PITCH] += Q_flrand(-pitchSpread, pitchSpread);
		angs[YAW] += Q_flrand(-yawSpread, yawSpread);
	}

	AngleVectors(angs, dir, NULL, NULL);

	WP_FireBlasterMissile(ent, muzzle, dir, alt_fire);
}

/*
======================================================================

DISRUPTOR

======================================================================
*/
extern int WP_SaberBlockCost(gentity_t* defender, const gentity_t* attacker, vec3_t hit_loc);
qboolean G_PlayerAimRay(const gentity_t* ent, vec3_t start, vec3_t dir);
qboolean LogAccuracyHit(const gentity_t* target, const gentity_t* attacker);
//---------------------------------------------------------
static void WP_DisruptorMainFire(gentity_t* ent)
{
	int damage = DISRUPTOR_MAIN_DAMAGE;
	qboolean render_impact = qtrue;
	vec3_t start = { 0 }, end = { 0 };
	trace_t tr = { 0 };
	gentity_t* traceEnt = NULL;
	const float shot_range = 8192.0f;

	const vec3_t shot_maxs = { DISRUPTOR_SHOT_SIZE, DISRUPTOR_SHOT_SIZE, DISRUPTOR_SHOT_SIZE };
	const vec3_t shot_mins = { -DISRUPTOR_SHOT_SIZE, -DISRUPTOR_SHOT_SIZE, -DISRUPTOR_SHOT_SIZE };

	// SAFETY: prevent NULL client dereference
	if (ent == NULL || ent->client == NULL)
	{
		Com_Printf(S_COLOR_YELLOW "WP_DisruptorMainFire: ent or ent->client is NULL\n");
		return;
	}

	if (level.gametype == GT_SIEGE)
	{
		damage = DISRUPTOR_MAIN_DAMAGE_SIEGE;
	}
	else if (G_IsMission() && ent->NPC)
	{// Missions: SP's NPC damage (wp_disruptor.cpp: any NPC)
		damage = WP_SPSkillDamage(DISRUPTOR_NPC_MAIN_DAMAGE_EASY, DISRUPTOR_NPC_MAIN_DAMAGE_MEDIUM,
			DISRUPTOR_NPC_MAIN_DAMAGE_HARD);
	}
	else if (WP_MissionPlayerShot(ent))
	{
		damage = SPW_DISRUPTOR_DAMAGE;
	}

	memset(&tr, 0, sizeof(tr));

	VectorCopy(ent->client->ps.origin, start);
	start[2] += ent->client->ps.viewheight; // by eyes

	// and along the eyes' aim, at what the crosshair is on (the cgame's disruptor crosshair is from the eyes too):
	// forward may be turned from the gun to that point (G_AimFromMuzzle), and from the eyes it passed above it
	// (DH 2026-12-12)
	vec3_t dir = { 0 };
	AngleVectors(ent->client->ps.viewangles, dir, NULL, NULL);
	// a player's (2026-12-21, g_aimConverge): along the ray through the middle of his screen, from his camera, as SP
	G_PlayerAimRay(ent, start, dir);
	VectorMA(start, shot_range, dir, end);

	int ignore = ent->s.number;
	int traces = 0;

	while (traces < 10)
	{
		// need to loop this in case we hit a Jedi who dodges the shot
		if (d_projectileGhoul2Collision.integer)
		{
			trap->Trace(&tr, start, shot_mins, shot_maxs, end, ignore, MASK_SHOT, qfalse,
				G2TRFLAG_DOGHOULTRACE | G2TRFLAG_GETSURFINDEX | G2TRFLAG_THICK | G2TRFLAG_HITCORPSES,
				g_g2TraceLod.integer);
		}
		else
		{
			trap->Trace(&tr, start, shot_mins, shot_maxs, end, ignore, MASK_SHOT, qfalse, 0, 0);
		}

		traceEnt = &g_entities[tr.entityNum];

		if (d_projectileGhoul2Collision.integer && traceEnt->inuse && traceEnt->client)
		{
			// g2 collision checks
			if (traceEnt->inuse && traceEnt->client && traceEnt->ghoul2)
			{
				// tr.surfaceFlags contains the surface index on the ghoul2 model
				traceEnt->client->g2LastSurfaceHit = tr.surfaceFlags;
				traceEnt->client->g2LastSurfaceTime = level.time;
				traceEnt->client->g2LastSurfaceModel = G2MODEL_PLAYER;
			}

			if (traceEnt->ghoul2)
			{
				// clear surface flags after using them
				tr.surfaceFlags = 0;
			}
		}

		if (traceEnt && traceEnt->client &&
			traceEnt->client->ps.duelInProgress &&
			traceEnt->client->ps.duelIndex != ent->s.number)
		{
			ignore = tr.entityNum;
			VectorCopy(tr.endpos, start);
			traces++;
			continue;
		}

		// BLOCK / DODGE logic only valid for client entities
		if (traceEnt && traceEnt->client)
		{
			if (WP_SaberMustDisruptorBlock(traceEnt, ent, qfalse, tr.endpos, -1, -1) &&
				!WP_DoingForcedAnimationForForcePowers(traceEnt))
			{
				// players can block or dodge disruptor shots
				G_MissileReflectEffect(traceEnt, tr.plane.normal);
				WP_ForcePowerDrain(&traceEnt->client->ps, FP_SABER_DEFENSE,
					WP_SaberBlockCost(traceEnt, ent, tr.endpos));

				if (d_combatinfo.integer ||
					(g_DebugSaberCombat.integer && !(traceEnt->r.svFlags & SVF_BOT)))
				{
					Com_Printf(S_COLOR_ORANGE "should be blocking now\n");
				}

				WP_SaberBlockBolt(traceEnt, tr.endpos, qtrue);

				ignore = tr.entityNum;
				VectorCopy(tr.endpos, start);
				traces++;
				continue;
			}

			if (wp_player_must_dodge(traceEnt, ent) &&
				!WP_DoingForcedAnimationForForcePowers(traceEnt))
			{
				// players can dodge disruptor shots
				if (traceEnt->r.svFlags & SVF_BOT)
				{
					WP_ForcePowerDrain(&traceEnt->client->ps, FP_SABER_DEFENSE, FATIGUE_DODGEINGBOT);
				}
				else
				{
					WP_ForcePowerDrain(&traceEnt->client->ps, FP_SABER_DEFENSE, FATIGUE_DODGEING);
				}

				if (d_combatinfo.integer ||
					(g_DebugSaberCombat.integer && !(traceEnt->r.svFlags & SVF_BOT)))
				{
					Com_Printf(S_COLOR_ORANGE "should be dodging now\n");
				}

				if (!(traceEnt->NPC && jedi_npc_disruptor_dodge_evasion(traceEnt, ent, tr.endpos, -1))) jedi_disruptor_dodge_evasion(traceEnt, ent, tr.endpos, -1); // (NPCs: SP's NPC dodge, NPC_AI_Jedi.c)

				ignore = tr.entityNum;
				VectorCopy(tr.endpos, start);
				traces++;
				continue;
			}
		}

		if (traceEnt->flags & FL_SHIELDED)
		{
			// stopped cold
			return;
		}

		// a Jedi is not dodging this shot
		break;
	}

	if (tr.surfaceFlags & SURF_NOIMPACT)
	{
		render_impact = qfalse;
	}

	// always render a shot beam
	gentity_t* tent = G_TempEntity(tr.endpos, EV_DISRUPTOR_MAIN_SHOT);
	VectorCopy(muzzle, tent->s.origin2);
	tent->s.eventParm = ent->s.number;

	traceEnt = &g_entities[tr.entityNum];

	if (render_impact)
	{
		G_ThingShot(traceEnt, tr.endpos, tr.plane.normal, forward, (float)damage);
		if (tr.entityNum < ENTITYNUM_WORLD && traceEnt->takedamage)
		{
			if (traceEnt->client && LogAccuracyHit(traceEnt, ent))
			{
				ent->client->accuracy_hits++;
			}

			if (traceEnt && traceEnt->client &&
				traceEnt->client->NPC_class == CLASS_GALAKMECH)
			{
				// special case
				G_Damage(traceEnt, ent, ent, forward, tr.endpos, 3,
					DAMAGE_DEATH_KNOCKBACK, MOD_DISRUPTOR);
			}
			else
			{
				G_Damage(traceEnt, ent, ent, forward, tr.endpos, damage,
					DAMAGE_NORMAL, MOD_DISRUPTOR);
			}

			tent = G_TempEntity(tr.endpos, EV_DISRUPTOR_HIT);
			tent->s.eventParm = DirToByte(tr.plane.normal);
			if (traceEnt->client)
			{
				tent->s.weapon = 1;
			}
		}
		else
		{
			// miss impact
			tent = G_TempEntity(tr.endpos, EV_DISRUPTOR_SNIPER_MISS);
			tent->s.eventParm = DirToByte(tr.plane.normal);
			tent->s.weapon = 1;
		}
	}
}

static qboolean G_CanDisruptify(const gentity_t* ent)
{
	if (!ent || !ent->inuse || !ent->client || ent->s.eType != ET_NPC ||
		ent->s.NPC_class != CLASS_VEHICLE || !ent->m_pVehicle)
	{
		//not vehicle
		return qtrue;
	}

	if (ent->m_pVehicle->m_pVehicleInfo->type == VH_ANIMAL)
	{
		//animal is only type that can be disintegrated
		return qtrue;
	}

	//don't do it to any other veh
	return qfalse;
}

static int DetermineDisruptorCharge(const gentity_t* ent)
{
	//returns the current charge level of the disruptor.
	//WARNING: This function doesn't check ent to see if it is using a disruptor or if it is in alt-fire mode.
	int count = 0;
	const int max_count = DISRUPTOR_MAX_CHARGE;
	if (ent->client)
	{
		count = (level.time - ent->client->ps.weaponChargeTime) / DISRUPTOR_CHARGE_UNIT;
	}
	else
	{
		count = 100 / DISRUPTOR_CHARGE_UNIT;
	}

	count *= 2;

	if (count < 1)
	{
		count = 1;
	}
	else if (count >= max_count)
	{
		count = max_count;
	}

	return count;
}

//---------------------------------------------------------
static void WP_DisruptorAltFire(gentity_t* ent)
//---------------------------------------------------------
{
	qboolean render_impact = qtrue;
	vec3_t start = { 0 };
	vec3_t dir = { 0 };
	vec3_t muzzle2 = { 0 };
	trace_t tr = { 0 };
	int traces = DISRUPTOR_ALT_TRACES;
	qboolean full_charge = qfalse;

	const vec3_t shot_maxs = { DISRUPTOR_SHOT_SIZE, DISRUPTOR_SHOT_SIZE, DISRUPTOR_SHOT_SIZE };
	const vec3_t shot_mins = { -DISRUPTOR_SHOT_SIZE, -DISRUPTOR_SHOT_SIZE, -DISRUPTOR_SHOT_SIZE };

	int damage = DISRUPTOR_ALT_DAMAGE - 30;

	// backup muzzle for beam rendering
	VectorCopy(muzzle, muzzle2);

	// choose start from client eyes or entity origin
	if (ent->client)
	{
		VectorCopy(ent->client->ps.origin, start);
		start[2] += ent->client->ps.viewheight; // by eyes
		// and along the eyes' aim, as SP's alt shot (it starts at the eyes so it hits the crosshair): forward may be
		// turned from the gun (G_AimFromMuzzle), and from the eyes it passed above the crosshair (DH 2026-12-12)
		AngleVectors(ent->client->ps.viewangles, dir, NULL, NULL);
		// a player's (2026-12-21, g_aimConverge): along the ray through the middle of his screen, as SP
		G_PlayerAimRay(ent, start, dir);
	}
	else
	{
		VectorCopy(ent->r.currentOrigin, start);
		start[2] += 24.0f;
		VectorCopy(forward, dir);
	}

	// moved into DetermineDisruptorCharge so we can use it for dodge cost calcs
	const int count = DetermineDisruptorCharge(ent);

	if (count >= DISRUPTOR_MAX_CHARGE)
	{
		full_charge = qtrue;
	}

	// more powerful charges go through more things
	if (count < 10)
	{
		traces = 1;
	}
	else if (count < 20)
	{
		traces = 2;
	}

	// ent->s.generic1 = count;
	ent->genericValue6 = count;

	damage += count;

	if (WP_MissionPlayerShot(ent))
	{
		// SP (wp_disruptor.cpp): a charge step every 150 ms after the first 50, 1 to 10 of them; the step damage each
		// plus half of the main shot's - 19 uncharged, 127 at the full charge after 1.5 s (MP: 870 and up). Through one
		// target below 3 steps, two below 6, else three. MP's count is one every 50 ms.
		int steps = (count - 1) / 3;
		if (steps < 1)
		{
			steps = 1;
		}
		else if (steps > 10)
		{
			steps = 10;
		}
		damage = SPW_DISRUPTOR_ALT_DAMAGE * steps + SPW_DISRUPTOR_DAMAGE / 2;
		traces = steps < 3 ? 1 : steps < 6 ? 2 : DISRUPTOR_ALT_TRACES;
	}

	if (G_IsMission() && ent->NPC)
	{// Missions: SP doesn't let NPCs charge (wp_disruptor.cpp) - the NPC damage of the difficulty, through as much as
		// a full charge goes, a full charge (was this weapon's player shot, 870 and up)
		damage = WP_SPSkillDamage(DISRUPTOR_NPC_ALT_DAMAGE_EASY, DISRUPTOR_NPC_ALT_DAMAGE_MEDIUM,
			DISRUPTOR_NPC_ALT_DAMAGE_HARD);
		traces = DISRUPTOR_ALT_TRACES;
		full_charge = qtrue;
	}

	int ignore = ent->s.number;

	for (int i = 0; i < traces; i++)
	{
		const float shot_range = 8192.0f;
		vec3_t end = { 0 };
		VectorMA(start, shot_range, dir, end);

		if (d_projectileGhoul2Collision.integer)
		{
			trap->Trace(&tr, start, shot_mins, shot_maxs, end, ignore, MASK_SHOT, qfalse,
				G2TRFLAG_DOGHOULTRACE | G2TRFLAG_GETSURFINDEX | G2TRFLAG_THICK | G2TRFLAG_HITCORPSES,
				g_g2TraceLod.integer);
		}
		else
		{
			trap->Trace(&tr, start, shot_mins, shot_maxs, end, ignore, MASK_SHOT, qfalse, 0, 0);
		}

		gentity_t* traceEnt = &g_entities[tr.entityNum];

		// safety: traceEnt is always a valid array element, but keep defensive
		if (traceEnt == NULL)
		{
			Com_Printf(S_COLOR_YELLOW "WP_DisruptorAltFire: traceEnt is NULL\n");
			break;
		}

		if (d_projectileGhoul2Collision.integer && traceEnt->inuse && traceEnt->client)
		{
			// g2 collision checks
			if (traceEnt->inuse && traceEnt->client && traceEnt->ghoul2)
			{
				// tr.surfaceFlags contains the surface index on the ghoul2 model we collided with
				traceEnt->client->g2LastSurfaceHit = tr.surfaceFlags;
				traceEnt->client->g2LastSurfaceTime = level.time;
				traceEnt->client->g2LastSurfaceModel = G2MODEL_PLAYER;
			}

			if (traceEnt->ghoul2)
			{
				// clear surface flags after using them
				tr.surfaceFlags = 0;
			}
		}

		if (tr.surfaceFlags & SURF_NOIMPACT)
		{
			render_impact = qfalse;
		}

		if (traceEnt && traceEnt->client &&
			traceEnt->client->ps.duelInProgress &&
			traceEnt->client->ps.duelIndex != ent->s.number)
		{
			ignore = tr.entityNum;
			VectorCopy(tr.endpos, start);
			continue;
		}

		if (traceEnt)
		{
			if (traceEnt->client && WP_SaberMustDisruptorBlock(traceEnt, ent, qfalse, tr.endpos, -1, -1) &&
				!WP_DoingForcedAnimationForForcePowers(traceEnt))
			{
				// players can block disruptor shots
				G_MissileReflectEffect(traceEnt, tr.plane.normal);
				if (traceEnt->client)
				{
					WP_ForcePowerDrain(&traceEnt->client->ps, FP_SABER_DEFENSE,
						WP_SaberBlockCost(traceEnt, ent, tr.endpos));
				}

				if (d_combatinfo.integer ||
					(g_DebugSaberCombat.integer && !(traceEnt->r.svFlags & SVF_BOT)))
				{
					Com_Printf(S_COLOR_ORANGE "should be blocking now\n");
				}

				WP_SaberBlockBolt(traceEnt, tr.endpos, qtrue);

				ignore = tr.entityNum;
				VectorCopy(tr.endpos, start);
				continue;
			}

			if (wp_player_must_dodge(traceEnt, ent) &&
				!WP_DoingForcedAnimationForForcePowers(traceEnt))
			{
				// players can dodge disruptor shots
				if (traceEnt->client)
				{
					if (traceEnt->r.svFlags & SVF_BOT)
					{
						WP_ForcePowerDrain(&traceEnt->client->ps, FP_SABER_DEFENSE, FATIGUE_DODGEINGBOT);
					}
					else
					{
						WP_ForcePowerDrain(&traceEnt->client->ps, FP_SABER_DEFENSE, FATIGUE_DODGEING);
					}
				}

				if (d_combatinfo.integer ||
					(g_DebugSaberCombat.integer && !(traceEnt->r.svFlags & SVF_BOT)))
				{
					Com_Printf(S_COLOR_ORANGE "should be dodging now\n");
				}

				if (!(traceEnt->NPC && jedi_npc_disruptor_dodge_evasion(traceEnt, ent, tr.endpos, -1))) jedi_disruptor_dodge_evasion(traceEnt, ent, tr.endpos, -1); // (NPCs: SP's NPC dodge, NPC_AI_Jedi.c)

				ignore = tr.entityNum;
				VectorCopy(tr.endpos, start);
				continue;
			}
		}

		// always render a shot beam
		gentity_t* tent = G_TempEntity(tr.endpos, EV_DISRUPTOR_SNIPER_SHOT);
		VectorCopy(muzzle, tent->s.origin2);
		tent->s.shouldtarget = full_charge;
		tent->s.eventParm = ent->s.number;

		// If the beam hits a skybox, etc. it would look foolish to add impact effects
		if (render_impact)
		{
			G_ThingShot(traceEnt, tr.endpos, tr.plane.normal, forward, (float)damage);
			if (traceEnt->takedamage && traceEnt->client)
			{
				tent->s.otherEntityNum = traceEnt->s.number;

				// simple impact mark
				tent = G_TempEntity(tr.endpos, EV_MISSILE_MISS);
				tent->s.eventParm = DirToByte(tr.plane.normal);
				tent->s.eFlags |= EF_ALT_FIRING;

				// SAFETY: ensure client before LogAccuracyHit (fixes C6011)
				if (traceEnt->client != NULL && LogAccuracyHit(traceEnt, ent))
				{
					if (ent->client)
					{
						ent->client->accuracy_hits++;
					}
				}
			}
			else
			{
				if (traceEnt->r.svFlags & SVF_GLASS_BRUSH ||
					traceEnt->takedamage ||
					traceEnt->s.eType == ET_MOVER)
				{
					if (traceEnt->takedamage)
					{
						G_Damage(traceEnt, ent, ent, forward, tr.endpos, damage,
							DAMAGE_NO_KNOCKBACK, MOD_DISRUPTOR_SNIPER);

						tent = G_TempEntity(tr.endpos, EV_DISRUPTOR_HIT);
						tent->s.eventParm = DirToByte(tr.plane.normal);
					}
				}
				else
				{
					// no marks on things that could break
					tent = G_TempEntity(tr.endpos, EV_DISRUPTOR_SNIPER_MISS);
					tent->s.eventParm = DirToByte(tr.plane.normal);
				}
				break; // and don't try any more traces
			}

			if (traceEnt->flags & FL_SHIELDED)
			{
				// stops us cold
				break;
			}

			if (traceEnt->takedamage)
			{
				vec3_t pre_ang = { 0 };
				const int pre_health = traceEnt->health;
				int pre_legs = 0;
				int pre_torso = 0;

				if (traceEnt->client)
				{
					pre_legs = traceEnt->client->ps.legsAnim;
					pre_torso = traceEnt->client->ps.torsoAnim;
					VectorCopy(traceEnt->client->ps.viewangles, pre_ang);
				}
				if (full_charge && G_CanDisruptify(traceEnt))
				{
					g_disintegratingHit = traceEnt->s.number; // (a mission doesn't put him down: below he is gone)
				}

				G_Damage(traceEnt, ent, ent, forward, tr.endpos, damage,
					DAMAGE_NO_KNOCKBACK, MOD_DISRUPTOR_SNIPER);
				g_disintegratingHit = ENTITYNUM_NONE;

				// SAFETY: ensure client before disintegration logic (fixes C6011)
				if (traceEnt->client != NULL &&
					pre_health > 0 &&
					traceEnt->health <= 0 &&
					full_charge &&
					G_CanDisruptify(traceEnt))
				{
					// killed by fully charged sniper shot: disintegrate
					VectorCopy(pre_ang, traceEnt->client->ps.viewangles);

					traceEnt->client->ps.eFlags |= EF_DISINTEGRATION;
					VectorCopy(tr.endpos, traceEnt->client->ps.lastHitLoc);

					traceEnt->client->ps.legsAnim = pre_legs;
					traceEnt->client->ps.torsoAnim = pre_torso;

					traceEnt->r.contents = 0;

					VectorClear(traceEnt->client->ps.velocity);
				}

				tent = G_TempEntity(tr.endpos, EV_DISRUPTOR_HIT);
				tent->s.eventParm = DirToByte(tr.plane.normal);
				if (traceEnt->client)
				{
					tent->s.weapon = 1;
				}
			}
		}
		else
		{
			// not rendering impact, must be skybox or similar
			break; // don't try anymore traces
		}

		// Get ready for an attempt to trace through another person
		VectorCopy(tr.endpos, muzzle);
		VectorCopy(tr.endpos, start);
		ignore = tr.entityNum;
	}
}

//---------------------------------------------------------
static void WP_FireDisruptor(gentity_t* ent, qboolean alt_fire)
//---------------------------------------------------------
{
	if (!ent || !ent->client || ent->client->ps.zoomMode != 1)
	{
		//do not ever let it do the alt fire when not zoomed
		alt_fire = qfalse;
	}

	if (ent && ent->s.eType == ET_NPC && !ent->client)
	{
		//special case for animents
		WP_DisruptorAltFire(ent);
		return;
	}

	if (alt_fire)
	{
		WP_DisruptorAltFire(ent);
	}
	else
	{
		WP_DisruptorMainFire(ent);
	}
}

/*
======================================================================

BOWCASTER

======================================================================
*/

static void WP_BowcasterAltFire(gentity_t* ent)
{
	const int damage = WP_MissionNPCShot(ent)
		? WP_SPSkillDamage(BOWCASTER_NPC_DAMAGE_EASY, BOWCASTER_NPC_DAMAGE_NORMAL, BOWCASTER_NPC_DAMAGE_HARD)
		: WP_SPW(ent, BOWCASTER_DAMAGE, SPW_BOWCASTER_DAMAGE);

	gentity_t* missile = CreateMissile(muzzle, forward, WP_SPA(ent, BOWCASTER_VELOCITY, SPW_BOWCASTER_VEL), 10000, ent, qfalse);

	missile->classname = "bowcaster_proj";
	missile->s.weapon = WP_BOWCASTER;

	if (ent->client->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_HALF)
	{
		G_SetAnim(ent, NULL, SETANIM_BOTH, BOTH_H1_S1_TR, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	}

	VectorSet(missile->r.maxs, BOWCASTER_SIZE, BOWCASTER_SIZE, BOWCASTER_SIZE);
	VectorScale(missile->r.maxs, -1, missile->r.mins);

	missile->damage = damage;
	missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK;
	missile->methodOfDeath = MOD_BOWCASTER;
	missile->clipmask = MASK_SHOT;
	missile->splashDamage = BOWCASTER_SPLASH_DAMAGE;
	missile->splashRadius = BOWCASTER_SPLASH_RADIUS;

	missile->flags |= FL_BOUNCE;
	missile->bounceCount = 3;
}

//---------------------------------------------------------
static void WP_BowcasterMainFire(gentity_t* ent)
//---------------------------------------------------------
{
	// SAFETY: prevent NULL dereference (fixes C6011)
	if (ent->client == NULL)
	{
		Com_Printf(S_COLOR_YELLOW "WP_BowcasterMainFire: ent->client is NULL\n");
		return;
	}

	int damage = 0, count = 0;
	vec3_t angs = { 0 };

	// Determine charge count
	count = (level.time - ent->client->ps.weaponChargeTime) / BOWCASTER_CHARGE_UNIT;

	if (count < 1)
	{
		count = 1;
	}
	else if (count > 5)
	{
		count = 5;
	}

	if (!(count & 1))
	{
		// if we aren't odd, knock us down a level
		count--;
	}

	// Scale damage based on number of bolts
	if (count <= 1)
	{
		damage = 50;
	}
	else if (count == 2)
	{
		damage = 45;
	}
	else if (count == 3)
	{
		damage = 40;
	}
	else if (count == 4)
	{
		damage = 35;
	}
	else
	{
		damage = 30;
	}

	if (WP_MissionNPCShot(ent))
	{// Missions: every bolt SP's NPC damage (wp_bowcaster.cpp)
		damage = WP_SPSkillDamage(BOWCASTER_NPC_DAMAGE_EASY, BOWCASTER_NPC_DAMAGE_NORMAL, BOWCASTER_NPC_DAMAGE_HARD);
	}
	else if (WP_MissionPlayerShot(ent))
	{
		damage = SPW_BOWCASTER_DAMAGE; // (SP: every bolt the full damage, however many the charge sends)
	}

	for (int i = 0; i < count; i++)
	{
		vec3_t dir = { 0 };

		// create a range of different velocities
		const float vel = WP_SPA(ent, BOWCASTER_VELOCITY, SPW_BOWCASTER_VEL) *
			(Q_flrand(-1.0f, 1.0f) * BOWCASTER_VEL_RANGE + 1.0f);

		vectoangles(forward, angs);

		if (WP_MissionNPCSpread(ent, angs, SPW_NPC_SPREAD))
		{
			// Missions: SP's
		}
		else if (ent->client && ent->client->NPC_class == CLASS_VEHICLE)
		{
			// no inherent aim screw up
		}
		else if (NPC_IsNotHavingEnoughForceSight(ent))
		{
			// force sight 2+ gives perfect aim
			if (G_WeaponPlayerAim(ent))
			{
				if ((PM_CrouchAnim(ent->client->ps.legsAnim) == qtrue) || g_entities[ent->s.number].client->IsAiming == qtrue)
				{
					// firing position
					angs[PITCH] += Q_flrand(-0.0f, 0.0f);
					angs[YAW] += Q_flrand(-0.0f, 0.0f);
				}
				else
				{
					if (PM_RunningAnim(ent->client->ps.legsAnim) ||
						ent->client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_ELEVEN && g_entities[ent->s.number].client->IsAiming == qfalse)
					{
						// running or very fatigued
						angs[PITCH] += Q_flrand(-2.0f, 2.0f) * RUNNING_SPREAD;
						angs[YAW] += Q_flrand(-2.0f, 2.0f) * RUNNING_SPREAD;
					}
					else if (PM_WalkingAnim(ent->client->ps.legsAnim) ||
						ent->client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_HALF && g_entities[ent->s.number].client->IsAiming == qfalse)
					{
						// walking or fatigued a bit
						angs[PITCH] += Q_flrand(-1.1f, 1.1f) * WALKING_SPREAD;
						angs[YAW] += Q_flrand(-1.1f, 1.1f) * WALKING_SPREAD;
					}
					else
					{
						// just standing
						angs[PITCH] += Q_flrand(-1.0f, 1.0f) * BLASTER_MAIN_SPREAD;
						angs[YAW] += Q_flrand(-1.0f, 1.0f) * BLASTER_MAIN_SPREAD;
					}
				}
			}
			else
			{
				// add some slop to the fire direction for NPCs
				angs[PITCH] += Q_flrand(-1.0f, 1.0f) * BLASTER_MAIN_SPREAD;
				angs[YAW] += Q_flrand(-1.0f, 1.0f) * BLASTER_MAIN_SPREAD;
			}
		}

		AngleVectors(angs, dir, NULL, NULL);

		gentity_t* missile = CreateMissile(muzzle, dir, vel, 10000, ent, qtrue);

		missile->classname = "bowcaster_alt_proj";
		missile->s.weapon = WP_BOWCASTER;

		VectorSet(missile->r.maxs, BOWCASTER_SIZE, BOWCASTER_SIZE, BOWCASTER_SIZE);
		VectorScale(missile->r.maxs, -1, missile->r.mins);

		missile->damage = damage;
		missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK;
		missile->methodOfDeath = MOD_BOWCASTER;
		missile->clipmask = MASK_SHOT;

		// we don't want it to bounce
		missile->bounceCount = 0;
	}
}

//---------------------------------------------------------
static void WP_FireBowcaster(gentity_t* ent, const qboolean alt_fire)
//---------------------------------------------------------
{
	if (alt_fire)
	{
		WP_BowcasterAltFire(ent);
	}
	else
	{
		WP_BowcasterMainFire(ent);
	}
}

/*
======================================================================

REPEATER

======================================================================
*/

//---------------------------------------------------------
static void WP_RepeaterMainFire(gentity_t* ent, vec3_t dir)
//---------------------------------------------------------
{
	const int damage = WP_MissionNPCShot(ent)
		? WP_SPSkillDamage(REPEATER_NPC_DAMAGE_EASY, REPEATER_NPC_DAMAGE_NORMAL, REPEATER_NPC_DAMAGE_HARD)
		: WP_SPW(ent, REPEATER_DAMAGE, SPW_REPEATER_DAMAGE);

	gentity_t* missile = CreateMissile(muzzle, dir, WP_SPA(ent, REPEATER_VELOCITY, SPW_REPEATER_VEL), 10000, ent, qfalse);

	missile->classname = "repeater_proj";
	missile->s.weapon = WP_REPEATER;

	missile->damage = damage;
	missile->dflags = DAMAGE_DEATH_KNOCKBACK;
	missile->methodOfDeath = MOD_REPEATER;
	missile->clipmask = MASK_SHOT;

	// we don't want it to bounce forever
	missile->bounceCount = 8;
}

//---------------------------------------------------------
static void WP_RepeaterAltFire(gentity_t* ent)
//---------------------------------------------------------
{
	const int damage = WP_MissionNPCShot(ent)
		? WP_SPSkillDamage(REPEATER_ALT_NPC_DAMAGE_EASY, REPEATER_ALT_NPC_DAMAGE_NORMAL, REPEATER_ALT_NPC_DAMAGE_HARD)
		: REPEATER_ALT_DAMAGE;

	gentity_t* missile = CreateMissile(muzzle, forward, REPEATER_ALT_VELOCITY, 10000, ent, qtrue);

	missile->classname = "repeater_alt_proj";
	missile->s.weapon = WP_REPEATER;

	if (ent->client->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_HALF)
	{
		G_SetAnim(ent, NULL, SETANIM_BOTH, BOTH_H1_S1_TR, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	}

	VectorSet(missile->r.maxs, REPEATER_ALT_SIZE, REPEATER_ALT_SIZE, REPEATER_ALT_SIZE);
	VectorScale(missile->r.maxs, -1, missile->r.mins);
	missile->s.pos.trType = TR_GRAVITY;
	missile->s.pos.trDelta[2] += 40.0f; //give a slight boost in the upward direction
	missile->damage = damage;
	missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK;
	missile->methodOfDeath = MOD_REPEATER_ALT;
	missile->splashMethodOfDeath = MOD_REPEATER_ALT_SPLASH;
	missile->clipmask = MASK_SHOT;
	missile->splashDamage = REPEATER_ALT_SPLASH_DAMAGE;
	if (level.gametype == GT_SIEGE)
		// we've been having problems with this being too hyper-potent because of it's radius
	{
		missile->splashRadius = REPEATER_ALT_SPLASH_RAD_SIEGE;
	}
	else
	{
		missile->splashRadius = REPEATER_ALT_SPLASH_RADIUS;
	}

	// we don't want it to bounce forever
	missile->bounceCount = 8;
}

//---------------------------------------------------------
static void WP_FireZ6RotaryCannonMissile(gentity_t* ent, vec3_t start, vec3_t dir, const qboolean alt_fire)
//---------------------------------------------------------
{
	gentity_t* missile = CreateMissile(start, dir, Z6_ROTARY_CANNON_VELOCITY, 10000, ent, alt_fire);

	missile->classname = "z6_rotary_proj";
	missile->s.weapon = WP_Z6_ROTARY_CANNON;
	missile->damage = ent->s.eType == ET_NPC ? Z6_ROTARY_CANNON_NPC_DAMAGE : Z6_ROTARY_CANNON_DAMAGE;
	missile->dflags = DAMAGE_DEATH_KNOCKBACK;
	missile->methodOfDeath = MOD_Z6_ROTARY_CANNON;
	missile->clipmask = MASK_SHOT | CONTENTS_LIGHTSABER;

	// we don't want it to bounce forever
	missile->bounceCount = 8;
}

//---------------------------------------------------------
static void WP_FireZ6RotaryCannon(gentity_t* ent, const qboolean alt_fire)
//---------------------------------------------------------
{
	// the Z-6 (from MovieDuels): a fast stream of bolts, the alt fire sprays them
	vec3_t dir = { 0 }, angs = { 0 };

	vectoangles(forward, angs);
	if (!WP_MissionNPCSpread(ent, angs, alt_fire ? SPW_NPC_ALT_SPREAD : SPW_NPC_SPREAD) && alt_fire)
	{
		angs[PITCH] += Q_flrand(-1.0f, 1.0f) * Z6_ROTARY_CANNON_SPREAD;
		angs[YAW] += Q_flrand(-1.0f, 1.0f) * Z6_ROTARY_CANNON_SPREAD;
	}
	AngleVectors(angs, dir, NULL, NULL);
	WP_FireZ6RotaryCannonMissile(ent, muzzle, dir, alt_fire);
}

//---------------------------------------------------------
// the noghri stick (from SJE SP's wp_noghri_stick.cpp): the primary fire is a slow poison dart that leaves a cloud of
// gas where it lands (G_SpawnNoghriGasCloud), the alt fire swings the stick
//---------------------------------------------------------
#define NOGHRI_STICK_VELOCITY		1200
#define NOGHRI_STICK_DAMAGE			10 // players and bots (SP: the NPCs do 1/5/10 by skill)
#define NOGHRI_STICK_NPC_DAMAGE		5
#define NOGHRI_GAS_RADIUS			100 // as SP
#define NOGHRI_STICK_SWING_RANGE	64
#define NOGHRI_STICK_SWING_DELAY	300 // as SP's "smackTime": the hit comes at the right point of the swing

static void WP_FireNoghriStick(gentity_t* ent)
{
	vec3_t dir = { 0 }, angs = { 0 };

	vectoangles(forward, angs);

	if (ent->NPC && WP_MissionNPCSpread(ent, angs, SPW_NPC_STICK_SPREAD + (6 - ent->NPC->currentAim) * 0.25f))
	{
		// Missions: SP's
	}
	else if (ent->s.eType == ET_NPC && ent->NPC && NPC_IsNotHavingEnoughForceSight(ent))
	{
		// as SP: add some slop to the NPCs' aim (force sight 2+ gives perfect aim)
		angs[PITCH] += Q_flrand(-1.0f, 1.0f) * (BLASTER_NPC_SPREAD + (6 - ent->NPC->currentAim) * 0.25f);
		angs[YAW] += Q_flrand(-1.0f, 1.0f) * (BLASTER_NPC_SPREAD + (6 - ent->NPC->currentAim) * 0.25f);
	}

	AngleVectors(angs, dir, NULL, NULL);

	gentity_t* missile = CreateMissile(muzzle, dir, NOGHRI_STICK_VELOCITY, 10000, ent, qfalse);

	missile->classname = "noghri_proj";
	missile->s.weapon = WP_NOGHRI_STICK;
	missile->damage = WP_MissionNPCShot(ent) ? WP_SPSkillDamage(1, 5, 10) // (Missions: SP's NPC damage, wp_noghri_stick.cpp)
		: ent->s.eType == ET_NPC ? NOGHRI_STICK_NPC_DAMAGE : NOGHRI_STICK_DAMAGE;
	missile->dflags = DAMAGE_DEATH_KNOCKBACK;
	missile->methodOfDeath = MOD_BLASTER;
	missile->clipmask = MASK_SHOT;
	missile->splashDamage = 0;
	missile->splashRadius = NOGHRI_GAS_RADIUS; // the gas cloud's radius
	missile->splashMethodOfDeath = MOD_GAS;
}

// the swings of the noghri stick, the tusken staff (SP's Noghri_StickTrace / Tusken_StaffTracenew) and the tusken
// rifle's butt (SP: WP_Melee), traced along the view here as MP has no weapon bolt on the server
#define TUSKEN_STAFF_SWING_RANGE	78 // as SP's staff trace
#define TUSKEN_STAFF_LUNGE_RANGE	96
#define TUSKEN_RIFLE_SWING_RANGE	48

static void WP_StickSmack(gentity_t* ent, const int weapon, const qboolean lunge)
{
	trace_t tr = { 0 };
	vec3_t start = { 0 }, end = { 0 }, fwd = { 0 };
	vec3_t mins = { -6, -6, -6 }, maxs = { 6, 6, 6 };
	int range = 0, dmg = 0, knockdownDmg = 0;

	switch (weapon)
	{
	case WP_TUSKEN_STAFF:
		range = lunge ? TUSKEN_STAFF_LUNGE_RANGE : TUSKEN_STAFF_SWING_RANGE;
		dmg = Q_irand(10, 20) + (lunge ? 4 : 0); // SP: 5-10 times the skill level + 1
		knockdownDmg = 19; // as SP
		break;
	case WP_TUSKEN_RIFLE:
		range = TUSKEN_RIFLE_SWING_RANGE;
		dmg = Q_irand(6, 12); // SP's WP_Melee for an NPC on hard
		knockdownDmg = 999; // the butt does not knock down
		break;
	default:
		range = NOGHRI_STICK_SWING_RANGE;
		dmg = Q_irand(12, 20); // as SP
		knockdownDmg = 17;
		break;
	}

	AngleVectors(ent->client->ps.viewangles, fwd, NULL, NULL);
	VectorCopy(ent->client->ps.origin, start);
	start[2] += ent->client->ps.viewheight - 8;
	VectorMA(start, range + ent->r.maxs[0], fwd, end);

	trap->Trace(&tr, start, mins, maxs, end, ent->s.number, MASK_SHOT, qfalse, 0, 0);

	if (tr.entityNum >= ENTITYNUM_WORLD)
	{
		return;
	}

	gentity_t* traceEnt = &g_entities[tr.entityNum];

	if (!traceEnt->takedamage)
	{
		return;
	}

	G_Sound(traceEnt, CHAN_AUTO, G_SoundIndex(va("sound/weapons/tusken_staff/stickhit%d.mp3", Q_irand(1, 4))));
	G_Damage(traceEnt, ent, ent, fwd, tr.endpos, dmg, DAMAGE_NO_KNOCKBACK, MOD_MELEE);

	if (traceEnt->client && traceEnt->health > 0 && dmg > knockdownDmg)
	{
		// a hard one knocks them down (as SP)
		G_Knockdown(traceEnt, ent, fwd, 300, qtrue);
	}
}

static void StickSwingThink(gentity_t* self)
{
	gentity_t* owner = self->parent;
	const int weapon = self->s.weapon;

	G_FreeEntity(self);

	if (!owner || !owner->inuse || !owner->client || owner->health <= 0 || owner->client->ps.weapon != weapon)
	{
		// dead or switched weapons
		return;
	}

	const int anim = owner->client->ps.torsoAnim;

	if (anim == BOTH_TUSKENLUNGE1)
	{
		WP_StickSmack(owner, weapon, qtrue);
	}
	else if (BG_InAnimRange(anim, BOTH_TUSKENATTACK1, BOTH_TUSKENATTACK3))
	{
		WP_StickSmack(owner, weapon, qfalse);
	}
	// else knocked out of the swing
}

static void WP_StickSwing(gentity_t* ent)
{
	if (!ent->client)
	{
		return;
	}

	// bg_pmove.c started the swing anim (PM_Weapon); hit at the right point of it
	gentity_t* swing = G_Spawn();

	swing->classname = "stick_swing";
	swing->r.svFlags |= SVF_NOCLIENT;
	swing->parent = ent;
	swing->s.weapon = ent->client->ps.weapon;
	swing->think = StickSwingThink;
	swing->nextthink = level.time + NOGHRI_STICK_SWING_DELAY;
}

//---------------------------------------------------------
// the Tusken rifle beam test and shot as SP (wp_tusken.cpp).
//---------------------------------------------------------
#define TUSKEN_RIFLE_VEL			3000
#define TUSKEN_RIFLE_DAMAGE_EASY	20
#define TUSKEN_RIFLE_DAMAGE_MEDIUM	30
#define TUSKEN_RIFLE_DAMAGE_HARD	50
#define TUSKEN_SP_RUNNING_SPREAD	1.3f
#define TUSKEN_SP_WALKING_SPREAD	1.2f
#define TUSKEN_SP_MAIN_SPREAD		1.0f
#define TUSKEN_SP_NPC_SPREAD		1.8f

static void WP_TraceSetStart(const gentity_t* ent, vec3_t start, vec3_t mins, vec3_t maxs);

static void WP_FireTuskenRifle(gentity_t* ent)
{
	vec3_t start = { 0 }, dir = { 0 }, angs = { 0 };
	trace_t tr = { 0 };
	int ignore = ent->s.number;
	int traces = 0;

	VectorCopy(muzzle, start);
	WP_TraceSetStart(ent, start, vec3_origin, vec3_origin);

	while (traces < 10)
	{
		vec3_t end = { 0 };
		VectorMA(start, 8192.0f, forward, end);
		trap->Trace(&tr, start, NULL, NULL, end, ignore, MASK_SHOT, qfalse, 0, 0);
		if (tr.fraction >= 1.0f || tr.entityNum >= ENTITYNUM_WORLD)
		{
			break;
		}
		gentity_t* traceEnt = &g_entities[tr.entityNum];
		if (traceEnt->client)
		{
			if (WP_SaberMustDisruptorBlock(traceEnt, ent, qfalse, tr.endpos, -1, -1)
				&& !WP_DoingForcedAnimationForForcePowers(traceEnt))
			{
				G_MissileReflectEffect(traceEnt, tr.plane.normal);
				WP_ForcePowerDrain(&traceEnt->client->ps, FP_SABER_DEFENSE,
					WP_SaberBlockCost(traceEnt, ent, tr.endpos));
				WP_SaberBlockBolt(traceEnt, tr.endpos, qtrue);
				VectorCopy(tr.endpos, start);
				ignore = tr.entityNum;
				traces++;
				continue;
			}
			if (wp_player_must_dodge(traceEnt, ent) && !WP_DoingForcedAnimationForForcePowers(traceEnt))
			{
				WP_ForcePowerDrain(&traceEnt->client->ps, FP_SABER_DEFENSE,
					traceEnt->r.svFlags & SVF_BOT ? FATIGUE_DODGEINGBOT : FATIGUE_DODGEING);
				if (!(traceEnt->NPC && jedi_npc_disruptor_dodge_evasion(traceEnt, ent, tr.endpos, -1)))
				{
					jedi_disruptor_dodge_evasion(traceEnt, ent, tr.endpos, -1);
				}
				VectorCopy(tr.endpos, start);
				ignore = tr.entityNum;
				traces++;
				continue;
			}
		}
		break;
	}

	if (ent->client->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_FULL)
	{
		G_SetAnim(ent, NULL, SETANIM_BOTH, BOTH_H1_S1_TR, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	}

	vectoangles(forward, angs);
	if (ent->client->NPC_class != CLASS_VEHICLE && NPC_IsNotHavingEnoughForceSight(ent))
	{
		if (G_WeaponPlayerAim(ent))
		{
			if (PM_CrouchAnim(ent->client->ps.legsAnim) || ent->client->IsAiming)
			{
				// firing position: no spread
			}
			else if (PM_RunningAnim(ent->client->ps.legsAnim)
				|| (ent->client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_ELEVEN && !ent->client->IsAiming))
			{
				angs[PITCH] += Q_flrand(-1.2f, 1.2f) * TUSKEN_SP_RUNNING_SPREAD;
				angs[YAW] += Q_flrand(-1.2f, 1.2f) * TUSKEN_SP_RUNNING_SPREAD;
			}
			else if (PM_WalkingAnim(ent->client->ps.legsAnim)
				|| (ent->client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_HALF && !ent->client->IsAiming))
			{
				angs[PITCH] += Q_flrand(-1.0f, 1.0f) * TUSKEN_SP_WALKING_SPREAD;
				angs[YAW] += Q_flrand(-1.0f, 1.0f) * TUSKEN_SP_WALKING_SPREAD;
			}
			else
			{
				angs[PITCH] += Q_flrand(-0.5f, 0.5f) * TUSKEN_SP_MAIN_SPREAD;
				angs[YAW] += Q_flrand(-0.5f, 0.5f) * TUSKEN_SP_MAIN_SPREAD;
			}
		}
		else
		{
			angs[PITCH] += Q_flrand(-1.0f, 1.0f) * TUSKEN_SP_NPC_SPREAD;
			angs[YAW] += Q_flrand(-1.0f, 1.0f) * TUSKEN_SP_NPC_SPREAD;
		}
	}
	AngleVectors(angs, dir, NULL, NULL);

	gentity_t* missile = CreateMissile(start, dir, TUSKEN_RIFLE_VEL, 10000, ent, qtrue);
	missile->classname = "trifle_proj";
	missile->s.weapon = WP_TUSKEN_RIFLE;
	missile->damage = ent->s.number < MAX_CLIENTS || g_npcspskill.integer == 2 ? TUSKEN_RIFLE_DAMAGE_HARD
		: g_npcspskill.integer > 0 ? TUSKEN_RIFLE_DAMAGE_MEDIUM : TUSKEN_RIFLE_DAMAGE_EASY;
	missile->dflags = DAMAGE_DEATH_KNOCKBACK;
	missile->methodOfDeath = MOD_BLASTER;
	missile->clipmask = MASK_SHOT | CONTENTS_LIGHTSABER;
	missile->bounceCount = 8;
}

//---------------------------------------------------------
static void WP_FireRepeater(gentity_t* ent, const qboolean alt_fire)
//---------------------------------------------------------
{
	vec3_t angs = { 0 };

	// SAFETY: prevent NULL dereference (fixes C6011)
	if (ent->client == NULL)
	{
		Com_Printf(S_COLOR_YELLOW "WP_FireRepeater: ent->client is NULL\n");
		return;
	}

	vectoangles(forward, angs);

	if (!WP_MissionNPCSpread(ent, angs, SPW_NPC_RAPID_SPREAD) && alt_fire)
	{
		WP_RepeaterAltFire(ent);
	}
	else
	{
		vec3_t dir = { 0 };

		if (WP_MissionNPCSpread(ent, angs, SPW_NPC_RAPID_SPREAD))
		{
			// Missions: SP's
		}
		else if (ent->client && ent->client->NPC_class == CLASS_VEHICLE)
		{
			// no inherent aim screw up
		}
		else if (NPC_IsNotHavingEnoughForceSight(ent))
		{
			// force sight 2+ gives perfect aim
			if (G_WeaponPlayerAim(ent))
			{
				if (PM_CrouchAnim(ent->client->ps.legsAnim) == qtrue || g_entities[ent->s.number].client->IsAiming == qtrue)
				{
					// firing position
					angs[PITCH] += Q_flrand(-0.0f, 0.0f);
					angs[YAW] += Q_flrand(-0.0f, 0.0f);
				}
				else
				{
					if (PM_RunningAnim(ent->client->ps.legsAnim) ||
						ent->client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_ELEVEN && g_entities[ent->s.number].client->IsAiming == qfalse)
					{
						// running or very fatigued
						angs[PITCH] += Q_flrand(-2.0f, 2.0f) * RUNNING_SPREAD;
						angs[YAW] += Q_flrand(-2.0f, 2.0f) * RUNNING_SPREAD;
					}
					else if (PM_WalkingAnim(ent->client->ps.legsAnim) ||
						ent->client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_HALF && g_entities[ent->s.number].client->IsAiming == qfalse)
					{
						// walking or fatigued a bit
						angs[PITCH] += Q_flrand(-1.1f, 1.1f) * WALKING_SPREAD;
						angs[YAW] += Q_flrand(-1.1f, 1.1f) * WALKING_SPREAD;
					}
					else
					{
						// just standing
						angs[PITCH] += Q_flrand(-1.0f, 1.0f) * BLASTER_MAIN_SPREAD;
						angs[YAW] += Q_flrand(-1.0f, 1.0f) * BLASTER_MAIN_SPREAD;
					}
				}
			}
			else
			{
				// add some slop to the fire direction for NPCs
				angs[PITCH] += Q_flrand(-1.0f, 1.0f) * BLASTER_MAIN_SPREAD;
				angs[YAW] += Q_flrand(-1.0f, 1.0f) * BLASTER_MAIN_SPREAD;
			}
		}

		AngleVectors(angs, dir, NULL, NULL);

		WP_RepeaterMainFire(ent, dir);
	}
}

/*
======================================================================

DEMP2

======================================================================
*/

static void WP_DEMP2_MainFire(gentity_t* ent)
{
	const int damage = WP_MissionNPCShot(ent)
		? WP_SPSkillDamage(DEMP2_NPC_DAMAGE_EASY, DEMP2_NPC_DAMAGE_NORMAL, DEMP2_NPC_DAMAGE_HARD)
		: WP_SPW(ent, DEMP2_DAMAGE, SPW_DEMP2_DAMAGE);

	gentity_t* missile = CreateMissile(muzzle, forward, WP_SPA(ent, DEMP2_VELOCITY, SPW_DEMP2_VEL), 10000, ent, qfalse);

	missile->classname = "demp2_proj";
	missile->s.weapon = WP_DEMP2;

	VectorSet(missile->r.maxs, DEMP2_SIZE, DEMP2_SIZE, DEMP2_SIZE);
	VectorScale(missile->r.maxs, -1, missile->r.mins);
	missile->damage = damage;
	missile->dflags = DAMAGE_DEATH_KNOCKBACK;
	missile->methodOfDeath = MOD_DEMP2;
	missile->clipmask = MASK_SHOT;

	// we don't want it to ever bounce
	missile->bounceCount = 0;
}

static gentity_t* ent_list[MAX_GENTITIES];

static void DEMP2_AltRadiusDamage(gentity_t* ent)
{
	float frac = (level.time - ent->genericValue5) / 800.0f;

	// static: too big for the stack, and BG_Alloc is never freed: asked for on every call, this ran the pool dry
	static int iEntityList[MAX_GENTITIES];
	// static: too big for the stack, and BG_Alloc is never freed: asked for on every call, this ran the pool dry
	static gentity_t* entity_list[MAX_GENTITIES];

	gentity_t* my_owner = NULL;
	int i = 0;
	vec3_t mins = { 0 }, maxs = { 0 };
	vec3_t v = { 0 }, dir = { 0 };

	if (ent->r.ownerNum >= 0 &&
		ent->r.ownerNum < MAX_GENTITIES)
	{
		my_owner = &g_entities[ent->r.ownerNum];
	}

	if (!my_owner || !my_owner->inuse || !my_owner->client)
	{
		ent->think = G_FreeEntity;
		ent->nextthink = level.time;
		return;
	}

	frac *= frac * frac;

	float radius = frac * 200.0f;

	float fact = ent->count * 0.6f;
	if (fact < 1.0f)
	{
		fact = 1.0f;
	}

	radius *= fact;

	for (i = 0; i < 3; i++)
	{
		mins[i] = ent->r.currentOrigin[i] - radius;
		maxs[i] = ent->r.currentOrigin[i] + radius;
	}

	const int num_listed_entities = trap->EntitiesInBox(mins, maxs, iEntityList, MAX_GENTITIES);

	for (i = 0; i < num_listed_entities; i++)
	{
		entity_list[i] = &g_entities[iEntityList[i]];
	}

	for (int e = 0; e < num_listed_entities; e++)
	{
		gentity_t* gent = entity_list[e];

		if (!gent || !gent->takedamage || !gent->r.contents)
		{
			continue;
		}

		for (i = 0; i < 3; i++)
		{
			if (ent->r.currentOrigin[i] < gent->r.absmin[i])
			{
				v[i] = gent->r.absmin[i] - ent->r.currentOrigin[i];
			}
			else if (ent->r.currentOrigin[i] > gent->r.absmax[i])
			{
				v[i] = ent->r.currentOrigin[i] - gent->r.absmax[i];
			}
			else
			{
				v[i] = 0.0f;
			}
		}

		v[2] *= 0.5f;

		const float dist = VectorLength(v);

		if (dist >= radius)
		{
			continue;
		}

		if (dist + 16.0f * ent->count < ent->genericValue6)
		{
			continue;
		}

		VectorCopy(gent->r.currentOrigin, v);
		VectorSubtract(v, ent->r.currentOrigin, dir);

		dir[2] += 12.0f;

		if (gent != my_owner)
		{
			G_Damage(gent, my_owner, my_owner, dir, ent->r.currentOrigin,
				ent->damage, DAMAGE_DEATH_KNOCKBACK, ent->splashMethodOfDeath);

			if (gent->takedamage && gent->client)
			{
				if (gent->client->ps.electrifyTime < level.time)
				{
					if (gent->s.eType == ET_NPC &&
						gent->s.NPC_class == CLASS_VEHICLE &&
						gent->m_pVehicle &&
						(gent->m_pVehicle->m_pVehicleInfo->type == VH_SPEEDER ||
							gent->m_pVehicle->m_pVehicleInfo->type == VH_WALKER))
					{
						gent->client->ps.electrifyTime = level.time + Q_irand(3000, 4000);
					}
					else if (gent->s.NPC_class != CLASS_VEHICLE ||
						(gent->m_pVehicle &&
							gent->m_pVehicle->m_pVehicleInfo->type != VH_FIGHTER))
					{
						gent->client->ps.electrifyTime = level.time + Q_irand(300, 800);
					}
				}

				if (gent->client->ps.powerups[PW_CLOAKED])
				{
					Jedi_Decloak(gent);
					gent->client->cloakToggleTime = level.time + Q_irand(3000, 10000);
				}

				if (gent->client->ps.powerups[PW_SPHERESHIELDED])
				{
					Sphereshield_Off(gent);
					gent->client->cloakToggleTime = level.time + Q_irand(3000, 10000);
				}
			}
		}
	}

	ent->genericValue6 = radius;

	if (frac < 1.0f)
	{
		ent->nextthink = level.time + 50;
	}
	else
	{
		ent->think = G_FreeEntity;
		ent->nextthink = level.time;
	}
}

//---------------------------------------------------------
void DEMP2_AltDetonate(gentity_t* ent)
//---------------------------------------------------------
{
	G_SetOrigin(ent, ent->r.currentOrigin);
	if (!ent->pos1[0] && !ent->pos1[1] && !ent->pos1[2])
	{
		//don't play effect with a 0'd out directional vector
		ent->pos1[1] = 1;
	}
	//Let's just save ourself some bandwidth and play both the effect and sphere spawn in 1 event
	gentity_t* ef_ent = G_PlayEffect(EFFECT_EXPLOSION_DEMP2ALT, ent->r.currentOrigin, ent->pos1);

	if (ef_ent)
	{
		ef_ent->s.weapon = ent->count * 2;
	}

	ent->genericValue5 = level.time;
	ent->genericValue6 = 0;
	ent->nextthink = level.time + 50;
	ent->think = DEMP2_AltRadiusDamage;
	ent->s.eType = ET_GENERAL; // make us a missile no longer
}

//---------------------------------------------------------
static void WP_DEMP2_AltFire(gentity_t* ent)
//---------------------------------------------------------
{
	int damage = DEMP2_ALT_DAMAGE;
	vec3_t start = { 0 }, end = { 0 };
	trace_t tr = { 0 };

	VectorCopy(muzzle, start);

	VectorMA(start, DEMP2_ALT_RANGE, forward, end);

	if (ent->client->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_HALF)
	{
		G_SetAnim(ent, NULL, SETANIM_BOTH, BOTH_H1_S1_TR, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	}

	int count = (level.time - ent->client->ps.weaponChargeTime) / DEMP2_CHARGE_UNIT;

	const int origcount = count;

	if (count < 1)
	{
		count = 1;
	}
	else if (count > 3)
	{
		count = 3;
	}

	float fact = count * 0.8;
	if (fact < 1)
	{
		fact = 1;
	}
	damage *= fact;

	if (!origcount)
	{
		//this was just a tap-fire
		damage = 1;
	}
	if (WP_MissionPlayerShot(ent))
	{
		// SP (wp_demp2.cpp DEMP2_AltRadiusDamage): the blast deals the DEMP2's alt damage, 15, to everyone it reaches,
		// whatever the charge and also on a tap - the charge only makes the blast bigger. (SP's WP_DEMP2_AltFire works
		// out a charged number as well, but nothing reads it: an alt shot never runs the missile's own impact.)
		damage = SPW_DEMP2_ALT_DAMAGE;
	}

	trap->Trace(&tr, start, NULL, NULL, end, ent->s.number, MASK_SHOT, qfalse, 0, 0);

	gentity_t* missile = G_Spawn();
	G_SetOrigin(missile, tr.endpos);
	//In SP the impact actually travels as a missile based on the trace fraction, but we're
	//just going to be instant. -rww

	VectorCopy(tr.plane.normal, missile->pos1);

	missile->count = count;

	missile->classname = "demp2_alt_proj";
	missile->s.weapon = WP_DEMP2;

	missile->think = DEMP2_AltDetonate;
	missile->nextthink = level.time;

	missile->splashDamage = missile->damage = damage;
	missile->splashMethodOfDeath = missile->methodOfDeath = MOD_DEMP2;
	missile->splashRadius = DEMP2_ALT_SPLASHRADIUS;

	missile->r.ownerNum = ent->s.number;

	missile->dflags = DAMAGE_DEATH_KNOCKBACK;
	missile->clipmask = MASK_SHOT;

	// we don't want it to ever bounce
	missile->bounceCount = 0;
}

//---------------------------------------------------------
static void WP_FireDEMP2(gentity_t* ent, const qboolean alt_fire)
//---------------------------------------------------------
{
	if (alt_fire)
	{
		WP_DEMP2_AltFire(ent);
	}
	else
	{
		WP_DEMP2_MainFire(ent);
	}
}

/*
======================================================================

FLECHETTE

======================================================================
*/

//---------------------------------------------------------
static void WP_FlechetteMainFire(gentity_t* ent)
//---------------------------------------------------------
{
	vec3_t angs = { 0 };

	// SAFETY: prevent NULL dereference (fixes C6011)
	if (ent->client == NULL)
	{
		Com_Printf(S_COLOR_YELLOW "WP_FlechetteMainFire: ent->client is NULL\n");
		return;
	}

	const qboolean npc_shot = WP_MissionNPCShot(ent);
	const int shots = WP_SPA(ent, FLECHETTE_SHOTS, SPW_FLECHETTE_SHOTS);

	for (int i = 0; i < shots; i++)
	{
		vec3_t fwd = { 0 };
		vectoangles(forward, angs);

		if (npc_shot)
		{
			// Missions, as SP: every pellet of an NPC scatters, the first one too (2026-12-23)
			if (ent->client->NPC_class != CLASS_VEHICLE && NPC_IsNotHavingEnoughForceSight(ent))
			{
				angs[PITCH] += Q_flrand(-1.0f, 1.0f) * SPW_FLECHETTE_SPREAD;
				angs[YAW] += Q_flrand(-1.0f, 1.0f) * SPW_FLECHETTE_SPREAD;
			}
		}
		// add some slop to the alt-fire direction
		else if (i != 0)
		{
			// do nothing on the first shot, it will hit the crosshairs
			angs[PITCH] += Q_flrand(-1.0f, 1.0f) * WP_SPW(ent, FLECHETTE_SPREAD, SPW_FLECHETTE_SPREAD);
			angs[YAW] += Q_flrand(-1.0f, 1.0f) * WP_SPW(ent, FLECHETTE_SPREAD, SPW_FLECHETTE_SPREAD);
		}
		else
		{
			if (ent->client && ent->client->NPC_class == CLASS_VEHICLE)
			{
				// no inherent aim screw up
			}
			else if (NPC_IsNotHavingEnoughForceSight(ent))
			{
				// force sight 2+ gives perfect aim
				if (G_WeaponPlayerAim(ent))
				{
					if (PM_CrouchAnim(ent->client->ps.legsAnim) == qtrue || g_entities[ent->s.number].client->IsAiming == qtrue)
					{
						// firing position
						angs[PITCH] += Q_flrand(-0.0f, 0.0f);
						angs[YAW] += Q_flrand(-0.0f, 0.0f);
					}
					else
					{
						if (PM_RunningAnim(ent->client->ps.legsAnim) ||
							ent->client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_ELEVEN && g_entities[ent->s.number].client->IsAiming == qfalse)
						{
							// running or very fatigued
							angs[PITCH] += Q_flrand(-2.0f, 2.0f) * RUNNING_SPREAD;
							angs[YAW] += Q_flrand(-2.0f, 2.0f) * RUNNING_SPREAD;
						}
						else if (PM_WalkingAnim(ent->client->ps.legsAnim) ||
							ent->client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_HALF && g_entities[ent->s.number].client->IsAiming == qfalse)
						{
							// walking or fatigued a bit
							angs[PITCH] += Q_flrand(-1.1f, 1.1f) * WALKING_SPREAD;
							angs[YAW] += Q_flrand(-1.1f, 1.1f) * WALKING_SPREAD;
						}
						else
						{
							// just standing
							angs[PITCH] += Q_flrand(-1.0f, 1.0f) * BLASTER_MAIN_SPREAD;
							angs[YAW] += Q_flrand(-1.0f, 1.0f) * BLASTER_MAIN_SPREAD;
						}
					}
				}
				else
				{
					// add some slop to the fire direction for NPCs
					angs[PITCH] += Q_flrand(-1.0f, 1.0f) * BLASTER_MAIN_SPREAD;
					angs[YAW] += Q_flrand(-1.0f, 1.0f) * BLASTER_MAIN_SPREAD;
				}
			}
		}

		AngleVectors(angs, fwd, NULL, NULL);

		gentity_t* missile = CreateMissile(muzzle, fwd,
			npc_shot ? SPW_FLECHETTE_NPC_VEL : WP_SPW(ent, FLECHETTE_VEL, SPW_FLECHETTE_VEL), 10000, ent, qfalse);

		missile->classname = "flech_proj";
		missile->s.weapon = WP_FLECHETTE;

		VectorSet(missile->r.maxs, FLECHETTE_SIZE, FLECHETTE_SIZE, FLECHETTE_SIZE);
		VectorScale(missile->r.maxs, -1, missile->r.mins);

		missile->damage = npc_shot ? (int)(SPW_FLECHETTE_DAMAGE * SPW_FLECHETTE_NPC_CUT)
			: WP_SPW(ent, FLECHETTE_DAMAGE, SPW_FLECHETTE_DAMAGE);
		missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK;
		missile->methodOfDeath = MOD_FLECHETTE;
		missile->clipmask = MASK_SHOT;

		// we don't want it to bounce forever
		missile->bounceCount = npc_shot ? Q_irand(1, 2) : Q_irand(5, 8); // (SP: 1 or 2)

		missile->flags |= FL_BOUNCE_SHRAPNEL;
	}
}

//---------------------------------------------------------
void prox_mine_think(gentity_t* ent)
//---------------------------------------------------------
{
	qboolean blow = qfalse;

	// if it isn't time to auto-explode, do a small proximity check
	if (ent->delay > level.time)
	{
		const int count = G_RadiusList(ent->r.currentOrigin, FLECHETTE_MINE_RADIUS_CHECK, ent, qtrue, ent_list);

		for (int i = 0; i < count; i++)
		{
			if (ent_list[i]->client && ent_list[i]->health > 0 && ent->activator && ent_list[i]->s.number != ent->
				activator->s.number)
			{
				blow = qtrue;
				break;
			}
		}
	}
	else
	{
		// well, we must die now
		blow = qtrue;
	}

	if (blow)
	{
		ent->think = laserTrapExplode;
		ent->nextthink = level.time + 200;
	}
	else
	{
		// we probably don't need to do this thinking logic very often...maybe this is fast enough?
		ent->nextthink = level.time + 500;
	}
}

//-----------------------------------------------------------------------------
static void WP_TraceSetStart(const gentity_t* ent, vec3_t start, vec3_t mins, vec3_t maxs)
//-----------------------------------------------------------------------------
{
	//make sure our start point isn't on the other side of a wall
	trace_t tr = { 0 };
	vec3_t ent_mins = { 0 };
	vec3_t ent_maxs = { 0 };

	VectorAdd(ent->r.currentOrigin, ent->r.mins, ent_mins);
	VectorAdd(ent->r.currentOrigin, ent->r.maxs, ent_maxs);

	if (G_BoxInBounds(start, mins, maxs, ent_mins, ent_maxs))
	{
		return;
	}

	if (!ent->client)
	{
		return;
	}

	trap->Trace(&tr, ent->client->ps.origin, mins, maxs, start, ent->s.number, MASK_SOLID | CONTENTS_SHOTCLIP, qfalse,
		0, 0);

	if (tr.startsolid || tr.allsolid)
	{
		return;
	}

	if (tr.fraction < 1.0f)
	{
		VectorCopy(tr.endpos, start);
	}
}

static void WP_ExplosiveDie(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod)
{
	laserTrapExplode(self);
}

//----------------------------------------------
void wp_flechette_alt_blow(gentity_t* ent)
//----------------------------------------------
{
	ent->s.pos.trDelta[0] = 1;
	ent->s.pos.trDelta[1] = 0;
	ent->s.pos.trDelta[2] = 0;

	laserTrapExplode(ent);
}

#if 0 // (the old stasis end: a full blast after 20 s; a held missile now flies on, see g_missile.c)
static void StasismissileExplode(gentity_t* self)
{
	vec3_t v;
	self->takedamage = qfalse;

	if (self->activator)
	{
		g_radius_damage(self->r.currentOrigin, self->activator, self->splashDamage, self->splashRadius, self, self, MOD_BRYAR_PISTOL);
	}

	VectorCopy(self->s.pos.trDelta, v);
	//Explode outward from the surface

	if (self->s.time == -2)
	{
		v[0] = 0;
		v[1] = 0;
		v[2] = 0;
	}

	G_PlayEffect(EFFECT_SPARK_EXPLOSION, self->r.currentOrigin, v);

	self->think = G_FreeEntity;
	self->nextthink = level.time;
}
#endif

extern void G_StasisMissileThink(gentity_t* missile);
//----------------------------------------------
void wp_stasis_missile_blow(gentity_t* ent)
//----------------------------------------------
{
	// a missile held by Force Stasis, every frame (g_missile.c G_StasisMissile): touched it goes off, its time up it
	// flies on
	G_StasisMissileThink(ent);
}

//------------------------------------------------------------------------------
static void WP_CreateFlechetteBouncyThing(vec3_t start, vec3_t fwd, gentity_t* self)
//------------------------------------------------------------------------------
{
	// (Missions: an NPC's as fast as in SP, 2026-12-23)
	gentity_t* missile = CreateMissile(start, fwd, (WP_MissionNPCShot(self) ? 950 : 700) + Q_flrand(0.0f, 1.0f) * 700,
		1500 + Q_flrand(0.0f, 1.0f) * 2000,
		self, qtrue);

	missile->think = wp_flechette_alt_blow;

	missile->activator = self;

	missile->s.weapon = WP_FLECHETTE;
	missile->classname = "flech_alt";
	missile->mass = 4;

	// How 'bout we give this thing a size...
	VectorSet(missile->r.mins, -3.0f, -3.0f, -3.0f);
	VectorSet(missile->r.maxs, 3.0f, 3.0f, 3.0f);
	missile->clipmask = MASK_SHOT;

	missile->touch = touch_NULL;

	// normal ones bounce, alt ones explode on impact
	missile->s.pos.trType = TR_GRAVITY;

	missile->flags |= FL_BOUNCE_HALF;
	missile->s.eFlags |= EF_ALT_FIRING;

	missile->bounceCount = 50;

	missile->damage = WP_SPA(self, FLECHETTE_ALT_DAMAGE, SPW_FLECHETTE_ALT_DAMAGE);
	missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK;
	missile->splashDamage = WP_SPA(self, FLECHETTE_ALT_SPLASH_DAM, SPW_FLECHETTE_ALT_DAMAGE);
	missile->splashRadius = FLECHETTE_ALT_SPLASH_RAD;

	missile->r.svFlags = SVF_USE_CURRENT_ORIGIN;

	missile->methodOfDeath = MOD_FLECHETTE_ALT_SPLASH;
	missile->splashMethodOfDeath = MOD_FLECHETTE_ALT_SPLASH;

	VectorCopy(start, missile->pos2);
}

//---------------------------------------------------------
static void WP_FlechetteAltFire(gentity_t* ent)
//---------------------------------------------------------
{
	vec3_t dir = { 0 }, start = { 0 }, angs = { 0 };

	vectoangles(forward, angs);
	VectorCopy(muzzle, start);

	WP_TraceSetStart(ent, start, vec3_origin, vec3_origin);
	//make sure our start point isn't on the other side of a wall

	if (ent->client->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_HALF)
	{
		G_SetAnim(ent, NULL, SETANIM_BOTH, BOTH_H1_S1_TR, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	}

	for (int i = 0; i < 2; i++)
	{
		vec3_t fwd = { 0 };
		VectorCopy(angs, dir);

		dir[PITCH] -= Q_flrand(0.0f, 1.0f) * 4 + 8; // make it fly upwards
		dir[YAW] += Q_flrand(-1.0f, 1.0f) * 2;
		AngleVectors(dir, fwd, NULL, NULL);

		WP_CreateFlechetteBouncyThing(start, fwd, ent);
	}
}

//---------------------------------------------------------
static void WP_FireFlechette(gentity_t* ent, const qboolean alt_fire)
//---------------------------------------------------------
{
	if (alt_fire)
	{
		WP_FlechetteAltFire(ent);
	}
	else
	{
		WP_FlechetteMainFire(ent);
	}
}

/*
======================================================================

ROCKET LAUNCHER

======================================================================
*/

//---------------------------------------------------------
void rocketThink(gentity_t* ent)
//---------------------------------------------------------
{
	const vec3_t rup = { 0, 0, 1 };
	// missions (2026-12-23): an NPC's homing rocket keeps the speed it was fired with and turns as SP's (it was a third
	// faster and turned harder)
	const qboolean as_sp = WP_MissionNPCShot(&g_entities[ent->r.ownerNum]);
	const float hard_turn = as_sp ? 0.3f : 0.4f;
	float vel = ent->spawnflags & 1 ? ent->speed : as_sp ? SPW_ROCKET_VEL : ROCKET_VELOCITY;

	if (ent->genericValue1 && ent->genericValue1 < level.time)
	{
		//time's up, we're done, remove us
		if (ent->genericValue2)
		{
			//explode when die
			RocketDie(ent, &g_entities[ent->r.ownerNum], &g_entities[ent->r.ownerNum], 0, MOD_UNKNOWN);
		}
		else
		{
			//just remove when die
			G_FreeEntity(ent);
		}
		return;
	}
	if (!ent->enemy
		|| !ent->enemy->client
		|| ent->enemy->health <= 0
		|| ent->enemy->client->ps.powerups[PW_CLOAKED])
	{
		//no enemy or enemy not a client or enemy dead or enemy cloaked
		if (!ent->genericValue1)
		{
			//doesn't have its own self-kill time
			ent->nextthink = level.time + 10000;
			ent->think = G_FreeEntity;
		}
		return;
	}

	if (ent->spawnflags & 1)
	{
		//vehicle rocket
		if (ent->enemy->client && ent->enemy->client->NPC_class == CLASS_VEHICLE)
		{
			//tracking another vehicle
			if (ent->enemy->client->ps.speed + 4000 > vel)
			{
				vel = ent->enemy->client->ps.speed + 4000;
			}
		}
	}

	if (ent->enemy && ent->enemy->inuse)
	{
		vec3_t org = { 0 };
		vec3_t targetdir = { 0 };
		vec3_t newdir = { 0 };
		const float new_dir_mult = ent->angle ? ent->angle * 2.0f : 1.0f;
		const float old_dir_mult = ent->angle ? (1.0f - ent->angle) * 2.0f : 1.0f;

		VectorCopy(ent->enemy->r.currentOrigin, org);
		org[2] += (ent->enemy->r.mins[2] + ent->enemy->r.maxs[2]) * 0.5f;

		VectorSubtract(org, ent->r.currentOrigin, targetdir);
		VectorNormalize(targetdir);

		// Now the rocket can't do a 180 in space, so we'll limit the turn to about 45 degrees.
		const float dot = DotProduct(targetdir, ent->movedir);
		if (ent->spawnflags & 1)
		{
			//vehicle rocket
			if (ent->radius > -1.0f)
			{
				//can lose the lock if DotProduct drops below this number
				if (dot < ent->radius)
				{
					return;
				}
			}
		}

		// a dot of 1.0 means right-on-target.
		if (dot < 0.0f)
		{
			vec3_t right = { 0 };
			// Go in the direction opposite, start a 180.
			CrossProduct(ent->movedir, rup, right);
			const float dot2 = DotProduct(targetdir, right);

			if (dot2 > 0)
			{
				// Turn 45 degrees right.
				VectorMA(ent->movedir, hard_turn * new_dir_mult, right, newdir);
			}
			else
			{
				// Turn 45 degrees left.
				VectorMA(ent->movedir, -hard_turn * new_dir_mult, right, newdir);
			}

			// Yeah we've adjusted horizontally, but let's split the difference vertically, so we kinda try to move towards it.
			newdir[2] = (targetdir[2] * new_dir_mult + ent->movedir[2] * old_dir_mult) * 0.5;

			// let's also slow down a lot (SP does not)
			if (!as_sp)
			{
				vel *= 0.5f;
			}
		}
		else if (dot < 0.70f)
		{
			// Still a bit off, so we turn a bit softer
			VectorMA(ent->movedir, 0.5f * new_dir_mult, targetdir, newdir);
		}
		else
		{
			// getting close, so turn a bit harder
			VectorMA(ent->movedir, 0.9f * new_dir_mult, targetdir, newdir);
		}

		// add crazy drunkenness
		for (int i = 0; i < 3; i++)
		{
			newdir[i] += Q_flrand(-1.0f, 1.0f) * ent->random * 0.25f;
		}

		// decay the randomness
		ent->random *= 0.9f;

		if (ent->enemy->client
			&& ent->enemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			//tracking a client who's on the ground, aim at the floor...?
			// Try to crash into the ground if we get close enough to do splash damage
			const float dis = Distance(ent->r.currentOrigin, org);

			if (dis < 128)
			{
				// the closer we get, the more we push the rocket down, heh heh.
				newdir[2] -= (1.0f - dis / 128.0f) * 0.6f;
			}
		}

		VectorNormalize(newdir);

		VectorScale(newdir, vel * 0.5f, ent->s.pos.trDelta);
		VectorCopy(newdir, ent->movedir);
		SnapVector(ent->s.pos.trDelta); // save net bandwidth
		VectorCopy(ent->r.currentOrigin, ent->s.pos.trBase);
		ent->s.pos.trTime = level.time;
	}

	ent->nextthink = level.time + ROCKET_ALT_THINK_TIME; // Nothing at all spectacular happened, continue.
}

extern void g_explode_missile(gentity_t* ent);

void RocketDie(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod)
{
	self->die = 0;
	self->r.contents = 0;

	g_explode_missile(self);

	self->think = G_FreeEntity;
	self->nextthink = level.time;
}

//---------------------------------------------------------
static void WP_FireRocket(gentity_t* ent, const qboolean alt_fire)
//---------------------------------------------------------
{
	const int damage = WP_SPW(ent, ROCKET_DAMAGE, SPW_ROCKET_DAMAGE);
	int vel = WP_SPA(ent, ROCKET_VELOCITY, SPW_ROCKET_VEL);

	if (alt_fire)
	{
		vel *= 0.5f;

		if (!ent->NPC) // (SP doesn't shove him, and NPCs fire this one again since 2026-12-22: they would go over the edge)
		{
			//Shove us backwards for half a second
			VectorMA(ent->client->ps.velocity, -200, forward, ent->client->ps.velocity);
			ent->client->ps.groundEntityNum = ENTITYNUM_NONE;
		}

		if (ent->client->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_HALF)
		{
			G_SetAnim(ent, NULL, SETANIM_BOTH, BOTH_H1_S1_TR, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		}
	}

	gentity_t* missile = CreateMissile(muzzle, forward, vel, 30000, ent, alt_fire);

	if (alt_fire && ent->NPC && ent->client)
	{
		// (2026-12-22) as SP (wp_rocket_launcher.cpp): an NPC's homing rocket flies at his enemy, he needs no lock for it
		if (ent->enemy && ent->enemy->inuse && ent->enemy->client && ent->enemy->health > 0 && !OnSameTeam(ent, ent->enemy))
		{
			missile->enemy = ent->enemy;
			missile->angle = 0.5f;
			missile->random = 1.0f;
			VectorCopy(forward, missile->movedir);
			missile->think = rocketThink;
			missile->nextthink = level.time + ROCKET_ALT_THINK_TIME;
		}
		ent->client->ps.rocketLockIndex = ENTITYNUM_NONE;
		ent->client->ps.rocketLockTime = 0;
		ent->client->ps.rocketTargetTime = 0;
	}
	else if (ent->client && ent->client->ps.rocketLockIndex != ENTITYNUM_NONE)
	{
		const float lock_time_interval = (level.gametype == GT_SIEGE ? 2400.0f : 1200.0f) / 16.0f;
		float r_time = ent->client->ps.rocketLockTime;

		if (r_time == -1)
		{
			r_time = ent->client->ps.rocketLastValidTime;
		}
		int dif = (level.time - r_time) / lock_time_interval;

		if (dif < 0)
		{
			dif = 0;
		}

		//It's 10 even though it locks client-side at 8, because we want them to have a sturdy lock first, and because there's a slight difference in time between server and client
		if (dif >= 10 && r_time != -1)
		{
			missile->enemy = &g_entities[ent->client->ps.rocketLockIndex];

			if (missile->enemy && missile->enemy->client && missile->enemy->health > 0 && !OnSameTeam(
				ent, missile->enemy))
			{
				//if enemy became invalid, died, or is on the same team, then don't seek it
				missile->angle = 0.5f;
				missile->think = rocketThink;
				missile->nextthink = level.time + ROCKET_ALT_THINK_TIME;
			}
		}

		ent->client->ps.rocketLockIndex = ENTITYNUM_NONE;
		ent->client->ps.rocketLockTime = 0;
		ent->client->ps.rocketTargetTime = 0;
	}

	missile->classname = "rocket_proj";
	missile->s.weapon = WP_ROCKET_LAUNCHER;

	// Make it easier to hit things
	VectorSet(missile->r.maxs, ROCKET_SIZE, ROCKET_SIZE, ROCKET_SIZE);
	VectorScale(missile->r.maxs, -1, missile->r.mins);

	missile->damage = damage;
	missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK;
	if (alt_fire)
	{
		missile->methodOfDeath = MOD_ROCKET_HOMING;
		missile->splashMethodOfDeath = MOD_ROCKET_HOMING_SPLASH;
	}
	else
	{
		missile->methodOfDeath = MOD_ROCKET;
		missile->splashMethodOfDeath = MOD_ROCKET_SPLASH;
	}
	//===testing being able to shoot rockets out of the air==================================
	missile->health = 10;
	missile->takedamage = qtrue;
	missile->r.contents = MASK_SHOT;
	missile->die = RocketDie;
	//===testing being able to shoot rockets out of the air==================================

	missile->clipmask = MASK_SHOT;
	missile->splashDamage = WP_SPW(ent, ROCKET_SPLASH_DAMAGE, SP_ROCKET_SPLASH_DAMAGE);
	missile->splashRadius = WP_SPW(ent, ROCKET_SPLASH_RADIUS, SP_ROCKET_SPLASH_RADIUS);

	if (WP_MissionNPCShot(ent))
	{// Missions: SP's NPC rocket (wp_rocket_launcher.cpp) - the NPC damage of the difficulty, half of it from a
		// mandalorian, and SP's own splash (was this weapon's player rocket, 800 / splash 350 over 256)
		missile->damage = WP_SPSkillDamage(ROCKET_NPC_DAMAGE_EASY, ROCKET_NPC_DAMAGE_NORMAL, ROCKET_NPC_DAMAGE_HARD);
		if (ent->client && (ent->client->NPC_class == CLASS_BOBAFETT || ent->client->NPC_class == CLASS_MANDO
			|| ent->client->NPC_class == CLASS_JANGO || ent->client->NPC_class == CLASS_JANGODUAL))
		{
			missile->damage /= 2;
		}
		missile->splashDamage = SP_ROCKET_SPLASH_DAMAGE;
		missile->splashRadius = SP_ROCKET_SPLASH_RADIUS;
	}

	// we don't want it to ever bounce
	missile->bounceCount = 0;
}

/*
======================================================================

THERMAL DETONATOR

======================================================================
*/

#define TD_DAMAGE			500
#define TD_SPLASH_RAD		300
#define TD_SPLASH_DAM		250
//#define TD_VELOCITY			900
#define TD_MIN_CHARGE		0.15f
#define TD_TIME				2000

#define TD_ALT_DAMAGE		500
#define TD_ALT_SPLASH_RAD	256
#define TD_ALT_SPLASH_DAM	250
#define TD_ALT_VELOCITY		600
#define TD_ALT_MIN_CHARGE	0.15f
#define TD_ALT_TIME			3000

#define GRENADE_SPLASH_RAD	500

void thermalThinkStandard(gentity_t* ent);

//---------------------------------------------------------------------------------------------------------------------
// Grenades (2026-10-31, DH: the SJE grenades and grenade cooking, SJE SP + MP; see grenadeKind_t in bg_weapons.h)
//
// Grenade types are WP_THERMAL weapon variants (ext_data/sje_weaponvariants.dat, "grenade <kind>"). The type is picked
// when the grenade is thrown (G_GrenadeVariant): a player's pick (grenade command), a bot's or NPC's own (by its name /
// NPC type, some keep the stock thermal). The thrown grenade carries it in s.weaponVariant (its own model and, through
// EV_MISSILE_MISS, its blast effect), and G_GrenadeBlast does the rest: damage, radius and a status effect on everyone
// in reach (fire, poison, freeze, stun, flash, smoke, bacta heal). g_weaponVariants 0 = stock thermals only.
//
// Cooking (g_grenadeCook 1, players, not bots): hold the throw past a full wind-up (TD_VELOCITY ms) and the fuse starts
// burning in the hand (the pin sound). The thrown grenade blows that much sooner; the warning beep comes in the hand,
// and held too long it goes off in the hand. Quick and full-strength throws keep the old fuse.
//---------------------------------------------------------------------------------------------------------------------
extern void G_Knockdown(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, const qboolean breakSaberLock);

#define GRENADE_WARN_TIME	500		// the warning beep before the blast (thermalDetonatorExplode)
#define GRENADE_DOT_TICK	500		// burn / poison damage every ...ms
#define GRENADE_VELOCITY	900		// TD_VELOCITY: the ms of a full wind-up

// default ms of each kind's status effect (the variant's "effecttime" overrides), and its share of the thermal's damage
static const int grenadeKindTime[GK_NUM_KINDS] = { 0, 5000, 4000, 3000, 4000, 0, 8000, 0 };
static const float grenadeKindDamage[GK_NUM_KINDS] = { 1.0f, 0.6f, 0.1f, 0.3f, 0.1f, 0.0f, 0.15f, 0.0f };

static unsigned G_GrenadeHash(const char* name)
{
	unsigned h = 5381;

	while (name && *name)
	{
		const unsigned char c = (unsigned char)*name;
		h = h * 33 + (unsigned)(c >= 'A' && c <= 'Z' ? c + 32 : c);
		name++;
	}
	return h;
}

static qboolean G_GrenadeIsHuman(const gentity_t* ent)
{
	return ent->s.number < MAX_CLIENTS && !(ent->r.svFlags & SVF_BOT) && ent->s.eType != ET_NPC ? qtrue : qfalse;
}

// the grenade type someone throws, a WP_THERMAL variant; 0 = the stock thermal
static int G_GrenadeVariant(const gentity_t* ent)
{
	if (!ent || !ent->client || !g_weaponVariants.integer)
	{
		return 0;
	}
	if (BG_GetWeaponVariant(ent->client->ps.weaponVariant, WP_THERMAL))
	{
		return ent->client->ps.weaponVariant; // the weaponvariant cheat on a thermal
	}
	if (G_GrenadeIsHuman(ent))
	{
		return BG_GetWeaponVariant(ent->grenadeKind, WP_THERMAL) ? ent->grenadeKind : 0; // the player's pick
	}
	if (ent->client->ps.weapon == WP_SABER || BG_HasWeapon(ent->client->ps.stats, WP_SABER))
	{
		return 0; // saber users never (DH)
	}

	// a bot or NPC: its own type, by name / NPC type and entity number; one slot more than there are types = stock
	{
		const int n = BG_WeaponVariantCount(WP_THERMAL);
		const char* name = ent->s.eType == ET_NPC ? ent->NPC_type : ent->client->pers.netname;
		int pick = 0;

		if (!n)
		{
			return 0;
		}
		pick = (int)((G_GrenadeHash(name) + (unsigned)ent->s.number * 7u) % (unsigned)(n + 1));
		for (int v = 1; v < bgNumWeaponVariants; v++)
		{
			if (bgWeaponVariants[v].baseWeapon == WP_THERMAL && bgWeaponVariants[v].npcUse && pick-- == 0)
			{
				return v;
			}
		}
	}
	return 0;
}

static qboolean G_GrenadeIsDroid(const gentity_t* ent)
{
	switch (ent->client->NPC_class)
	{
	case CLASS_ATST:
	case CLASS_GONK:
	case CLASS_INTERROGATOR:
	case CLASS_MARK1:
	case CLASS_MARK2:
	case CLASS_MOUSE:
	case CLASS_PROBE:
	case CLASS_PROTOCOL:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_REMOTE:
	case CLASS_SEEKER:
	case CLASS_SENTRY:
	case CLASS_SBD:
	case CLASS_BATTLEDROID:
	case CLASS_DROIDEKA:
	case CLASS_ASSASSIN_DROID:
	case CLASS_SABER_DROID:
	case CLASS_VEHICLE:
		return qtrue;
	default:
		return qfalse;
	}
}

static qboolean G_GrenadeAlly(const gentity_t* a, const gentity_t* b)
{
	if (!a || !b || !a->client || !b->client)
	{
		return qfalse;
	}
	if (a == b || OnSameTeam(a, b))
	{
		return qtrue;
	}
	if ((a->s.eType == ET_NPC || b->s.eType == ET_NPC) && a->client->playerTeam == b->client->playerTeam
		&& a->client->playerTeam != NPCTEAM_FREE)
	{
		return qtrue;
	}
	return qfalse;
}

// fire or poison: damage every GRENADE_DOT_TICK ms until the time runs out (a new dose restarts the clock)
static void G_GrenadeDot(gentity_t* victim, const gentity_t* attacker, const int kind, const int time, const int damage)
{
	victim->grenadeDotKind = kind;
	victim->grenadeDotEnd = level.time + time;
	victim->grenadeDotDamage = damage;
	victim->grenadeDotAttacker = attacker ? attacker->s.number : ENTITYNUM_WORLD;
	if (victim->grenadeDotNext < level.time)
	{
		victim->grenadeDotNext = level.time + GRENADE_DOT_TICK;
	}
}

// frozen solid like the cryoban grenade / Force Stasis (FLAG_FROZEN, released in ClientThink when frozenTime is up)
static void G_GrenadeFreeze(gentity_t* ent, const int duration)
{
	gclient_t* cl = ent->client;
	vec3_t up = { 0, 0, 1 };

	if (cl->ps.userInt3 & 1 << FLAG_FROZEN && cl->frozenTime > level.time + duration)
	{
		return; // already frozen longer
	}
	cl->frozenTime = level.time + duration;
	cl->ps.userInt3 |= 1 << FLAG_FROZEN;
	cl->ps.userInt1 |= LOCK_UP | LOCK_DOWN | LOCK_RIGHT | LOCK_LEFT;
	cl->viewLockTime = level.time + duration;
	VectorClear(cl->ps.velocity);
	cl->ps.legsTimer = cl->ps.torsoTimer = duration;
	cl->ps.weaponTime = duration;
	Jetpack_Off(ent);
	G_AddEvent(ent, EV_CRYOBAN, DirToByte(up)); // the ice
}

// Status looks (2026-11-16, DH; the Jedi Knight Galaxies body overlays): one of FLAG_ICELOOK / FLAG_CARBONITE /
// FLAG_STUNLOOK in userInt3 (sent to every client) for duration ms; G_GrenadeClientThink takes it off again
static void G_SetStatusLook(gentity_t* ent, const int flag, const int duration)
{
	gclient_t* cl = ent->client;

	if (!cl)
	{
		return;
	}
	cl->ps.userInt3 &= ~(1 << FLAG_ICELOOK | 1 << FLAG_CARBONITE | 1 << FLAG_STUNLOOK);
	cl->ps.userInt3 |= 1 << flag;
	if (ent->statusLookTime < level.time + duration)
	{
		ent->statusLookTime = level.time + duration;
	}
}

// Carbonite (2026-11-16, DH; JKG's carbonite rifle): a weapon variant with "hitfreeze" freezes whoever its shots hurt
// for that many ms, with the carbonite overlay (G_Damage, next to the burning check)
void G_WeaponVariantHitFreeze(gentity_t* targ, const gentity_t* inflictor)
{
	const weaponVariant_t* wv = inflictor ? BG_GetWeaponVariant(inflictor->s.weaponVariant, inflictor->s.weapon) : NULL;
	gclient_t* cl = NULL;

	if (!wv || wv->hitFreeze <= 0 || !targ || !targ->client || targ->health <= 0)
	{
		return;
	}
	cl = targ->client;
	if (cl->NPC_class == CLASS_VEHICLE || cl->NPC_class == CLASS_RANCOR || cl->NPC_class == CLASS_ATST || cl->ps.m_iVehicleNum)
	{
		return;
	}
	G_GrenadeFreeze(targ, wv->hitFreeze);
	G_SetStatusLook(targ, FLAG_CARBONITE, wv->hitFreeze);
}

// what a grenade type does to someone in its blast (alive, in sight of it)
static void G_GrenadeStatus(gentity_t* victim, gentity_t* attacker, const int kind, const int time, vec3_t org)
{
	gclient_t* cl = victim->client;

	switch (kind)
	{
	case GK_FIRE:
		if (victim->waterlevel < 2 && !G_GrenadeIsDroid(victim))
		{
			G_GrenadeDot(victim, attacker, GK_FIRE, time, 4);
		}
		break;

	case GK_POISON:
		if (!G_GrenadeIsDroid(victim))
		{
			G_GrenadeDot(victim, attacker, GK_POISON, time, 3);
		}
		break;

	case GK_FREEZE:
		if (cl->NPC_class != CLASS_VEHICLE && cl->NPC_class != CLASS_RANCOR && cl->NPC_class != CLASS_ATST
			&& !cl->ps.m_iVehicleNum)
		{
			G_GrenadeFreeze(victim, time);
			G_SetStatusLook(victim, FLAG_ICELOOK, time); // the ice overlay (2026-11-16)
		}
		break;

	case GK_STUN:
	{
		vec3_t dir = { 0 };

		VectorSubtract(victim->r.currentOrigin, org, dir);
		dir[2] = 0.0f;
		VectorNormalize(dir);
		if (!G_GrenadeIsDroid(victim) && cl->NPC_class != CLASS_RANCOR && !cl->ps.m_iVehicleNum)
		{
			G_Knockdown(victim, attacker, dir, 300, qtrue);
		}
		cl->ps.electrifyTime = level.time + (time < 2000 ? time : 2000); // the shock look
		G_SetStatusLook(victim, FLAG_STUNLOOK, time); // the blue stun glow (2026-11-16)
		if (cl->ps.weaponTime < time)
		{
			cl->ps.weaponTime = time; // can't fire
		}
	}
	break;

	case GK_FLASH:
	{
		// blinded: fully when looking at the blast, a third as long when looking away
		vec3_t fwd = { 0 }, to = { 0 };
		int t = 0;

		AngleVectors(cl->ps.viewangles, fwd, NULL, NULL);
		VectorSubtract(org, victim->r.currentOrigin, to);
		VectorNormalize(to);
		t = DotProduct(fwd, to) > 0.3f ? time : time / 3;

		if (G_GrenadeIsHuman(victim))
		{
			G_AddEvent(victim, EV_FLASHGRENADE, t / 100 < 1 ? 1 : t / 100 > 255 ? 255 : t / 100); // white screen, tenths of a second
		}
		else if (!G_GrenadeIsDroid(victim))
		{
			if (victim->NPC)
			{
				victim->NPC->confusionTime = level.time + t; // can't find anyone
			}
			if (cl->ps.weaponTime < t / 2)
			{
				cl->ps.weaponTime = t / 2; // and can't fire for a while
			}
		}
	}
	break;

	case GK_HEAL:
		if (G_GrenadeAlly(victim, attacker))
		{
			vec3_t up_ang = { -90, 0, 0 };
			const int max_health = cl->ps.stats[STAT_MAX_HEALTH] > 0 ? cl->ps.stats[STAT_MAX_HEALTH] : 100;

			victim->health += 50;
			if (victim->health > max_health)
			{
				victim->health = max_health;
			}
			cl->ps.stats[STAT_HEALTH] = victim->health;
			victim->grenadeDotEnd = 0; // bacta cures fire and poison
			G_PlayEffectID(G_EffectIndex("force/heal"), victim->r.currentOrigin, up_ang);
		}
		break;

	default:
		break;
	}
}

//---------------------------------------------------------------------------------------------------------------------
// Lingering areas (2026-11-16, DH; after Jedi Knight Galaxies' damage areas, jkg_damageareas.cpp; as SP wp_thermal.cpp):
// poison gas, a fire patch and a cryo cloud stay where the grenade went off and keep working on whoever is inside and
// in sight of it: poison and fire renew a short dose each tick, the cryo cloud freezes people for 400 ms of every
// second. Droids are immune, water puts fire out. g_grenadeAreas 0 = the blast only (the old way).
//---------------------------------------------------------------------------------------------------------------------
// as long as each kind's effect is seen (DH 2026-11-16: the fire burned on with no damage): the poison smoke ~20 s,
// the burning patch (explosives/burnmedium_fire, played once: its flames go on for ~20 s) and the cryo snow ~15 s
#define GRENADE_AREA_POISON_TIME	18000
#define GRENADE_AREA_FIRE_TIME		20000
#define GRENADE_AREA_FREEZE_TIME	15000
#define GRENADE_AREA_TICK			500
#define GRENADE_AREA_FREEZE_TICK	1000
#define GRENADE_AREA_FREEZE_HOLD	400

static void G_GrenadeAreaThink(gentity_t* self)
{
	static gentity_t* victims[MAX_GENTITIES];
	const int kind = self->count;
	gentity_t* attacker = self->r.ownerNum >= 0 && self->r.ownerNum < ENTITYNUM_WORLD ? &g_entities[self->r.ownerNum] : NULL;
	int count = 0, i = 0;

	if (level.time >= self->delay || !g_grenadeAreas.integer)
	{
		G_FreeEntity(self);
		return;
	}
	if (attacker && !attacker->inuse)
	{
		attacker = NULL;
	}

	count = G_RadiusList(self->r.currentOrigin, self->radius, self, qtrue, victims);
	for (i = 0; i < count; i++)
	{
		gentity_t* victim = victims[i];
		gclient_t* cl = NULL;

		if (!victim || !victim->inuse || !victim->client || victim->health <= 0
			|| !CanDamage(victim, self->r.currentOrigin) || G_GrenadeIsDroid(victim))
		{
			continue;
		}
		cl = victim->client;
		switch (kind)
		{
		case GK_POISON:
			if (victim->grenadeDotKind != GK_POISON || victim->grenadeDotEnd < level.time + 1500) // never shortens a longer dose
			{
				G_GrenadeDot(victim, attacker, GK_POISON, 1500, 3);
			}
			break;
		case GK_FIRE:
			if (victim->waterlevel < 2)
			{
				if (victim->grenadeDotKind != GK_FIRE || victim->grenadeDotEnd < level.time + 1500) // never shortens a longer dose
				{
					G_GrenadeDot(victim, attacker, GK_FIRE, 1500, 4);
				}
			}
			break;
		case GK_FREEZE:
			if ((level.time / GRENADE_AREA_TICK) % (GRENADE_AREA_FREEZE_TICK / GRENADE_AREA_TICK) == 0
				&& cl->NPC_class != CLASS_RANCOR && cl->NPC_class != CLASS_WAMPA && !cl->ps.m_iVehicleNum
				&& !(cl->ps.userInt3 & 1 << FLAG_FROZEN))
			{
				G_GrenadeFreeze(victim, GRENADE_AREA_FREEZE_HOLD);
				G_SetStatusLook(victim, FLAG_ICELOOK, GRENADE_AREA_FREEZE_HOLD + 200);
			}
			break;
		default:
			break;
		}
	}
	self->nextthink = level.time + GRENADE_AREA_TICK;
}

static void G_SpawnGrenadeArea(vec3_t org, const gentity_t* attacker, const int kind, const float blast_radius)
{
	gentity_t* area = NULL;
	int life = 0;
	float radius = 0;

	if (!g_grenadeAreas.integer)
	{
		return;
	}
	switch (kind)
	{
	case GK_POISON:
		life = GRENADE_AREA_POISON_TIME;
		radius = blast_radius;
		break;
	case GK_FIRE:
		life = GRENADE_AREA_FIRE_TIME;
		radius = blast_radius * 0.5f < 64.0f ? 64.0f : blast_radius * 0.5f; // the flames spread ~50 units
		break;
	case GK_FREEZE:
		life = GRENADE_AREA_FREEZE_TIME;
		radius = blast_radius * 0.75f;
		break;
	default:
		return;
	}

	area = G_Spawn();
	if (!area)
	{
		return;
	}
	area->classname = "grenade_area";
	G_SetOrigin(area, org);
	area->r.svFlags |= SVF_NOCLIENT;
	area->r.ownerNum = attacker ? attacker->s.number : ENTITYNUM_NONE;
	area->count = kind;
	area->radius = radius;
	area->delay = level.time + life;
	if (kind == GK_FIRE)
	{
		vec3_t up = { -90, 0, 0 };
		G_PlayEffectID(G_EffectIndex("explosives/burnmedium_fire"), org, up); // once: it burns for ~20 s by itself
	}
	area->think = G_GrenadeAreaThink;
	area->nextthink = level.time + GRENADE_AREA_TICK;
	trap->LinkEntity((sharedEntity_t*)area);
}

// thermalDetonatorExplode, after the bolt has become the EV_MISSILE_MISS blast at org: the damage and status effect
// of a grenade type; qfalse = a stock thermal (the old radius damage)
static qboolean G_GrenadeBlast(gentity_t* ent, vec3_t org)
{
	static gentity_t* victims[MAX_GENTITIES];
	const weaponVariant_t* wv = BG_GetWeaponVariant(ent->s.weaponVariant, WP_THERMAL);
	int kind = 0, damage = 0, time = 0;
	float radius = 0;

	if (!wv)
	{
		return qfalse;
	}
	kind = wv->grenadeKind >= 0 && wv->grenadeKind < GK_NUM_KINDS ? wv->grenadeKind : GK_FRAG;
	radius = ent->splashRadius * wv->radiusScale;
	damage = (int)(ent->splashDamage * wv->fire[0].damageScale * grenadeKindDamage[kind]);
	time = wv->effectTime > 0 ? wv->effectTime : grenadeKindTime[kind];

	if (damage > 0)
	{
		if (g_radius_damage(org, ent->parent, damage, radius, ent, ent, kind == GK_POISON ? MOD_GAS : ent->splashMethodOfDeath)
			&& ent->r.ownerNum >= 0 && ent->r.ownerNum < MAX_CLIENTS && g_entities[ent->r.ownerNum].client)
		{
			g_entities[ent->r.ownerNum].client->accuracy_hits++;
		}
	}

	if (kind != GK_FRAG && kind != GK_SMOKE)
	{
		const int count = G_RadiusList(org, radius, ent, qtrue, victims);

		for (int i = 0; i < count; i++)
		{
			gentity_t* victim = victims[i];

			if (victim && victim->inuse && victim->client && victim->health > 0 && CanDamage(victim, org))
			{
				G_GrenadeStatus(victim, ent->parent, kind, time, org);
			}
		}
	}
	G_SpawnGrenadeArea(org, ent->parent, kind, radius);
	return qtrue;
}

// how long a player has been cooking the grenade in hand (the hold past a full wind-up), ms; 0 = not cooking
static int G_GrenadeCookTime(const gentity_t* ent)
{
	int cook = 0;

	if (!g_grenadeCook.integer || !ent || !ent->client || !G_GrenadeIsHuman(ent) || ent->client->ps.weaponChargeTime <= 0)
	{
		return 0; // players only: bots and NPCs throw as before
	}
	cook = level.time - ent->client->ps.weaponChargeTime - GRENADE_VELOCITY;
	if (cook <= 0)
	{
		return 0;
	}
	return cook < TD_TIME + GRENADE_WARN_TIME ? cook : TD_TIME + GRENADE_WARN_TIME;
}

gentity_t* WP_FireThermalDetonator(gentity_t* ent, qboolean alt_fire);

// held too long: it goes off in the hand (uses up the grenade)
static void G_GrenadeBlowInHand(gentity_t* ent)
{
	gclient_t* cl = ent->client;
	const int ammo_index = weaponData[WP_THERMAL].ammoIndex;
	gentity_t* bolt = NULL;

	ent->grenadeCookStage = 0;
	AngleVectors(cl->ps.viewangles, forward, vright, up);
	VectorCopy(cl->ps.origin, muzzle);
	muzzle[2] += cl->ps.viewheight - 8;
	bolt = WP_FireThermalDetonator(ent, qfalse);

	if (cl->ps.ammo[ammo_index] > 0)
	{
		cl->ps.ammo[ammo_index] -= weaponData[WP_THERMAL].energyPerShot > 0 ? weaponData[WP_THERMAL].energyPerShot : 1;
		if (cl->ps.ammo[ammo_index] < 0)
		{
			cl->ps.ammo[ammo_index] = 0;
		}
	}
	cl->ps.weaponstate = WEAPON_READY;
	cl->ps.weaponChargeTime = 0;
	cl->ps.weaponTime = 1000;

	if (bolt)
	{
		VectorClear(bolt->s.pos.trDelta);
		bolt->count = 1; // no second warning
		bolt->genericValue5 = level.time - 1;
	}
}

// every think (from G_WeaponVariantThink): cooking the grenade in hand, and burning / poisoned people
static void G_GrenadeClientThink(gentity_t* ent)
{
	gclient_t* cl = ent->client;

	// status looks (2026-11-16): off again when their time is up
	if (ent->statusLookTime && level.time >= ent->statusLookTime)
	{
		ent->statusLookTime = 0;
		cl->ps.userInt3 &= ~(1 << FLAG_ICELOOK | 1 << FLAG_CARBONITE | 1 << FLAG_STUNLOOK);
	}

	// cooking
	if (cl->ps.weapon == WP_THERMAL && (cl->ps.weaponstate == WEAPON_CHARGING || cl->ps.weaponstate == WEAPON_CHARGING_ALT)
		&& ent->health > 0)
	{
		const int cook = G_GrenadeCookTime(ent);

		if (cook > 0 && ent->grenadeCookStage < 1)
		{
			ent->grenadeCookStage = 1;
			G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/weapons/grenade_cook.mp3")); // the pin
		}
		if (cook >= TD_TIME && ent->grenadeCookStage < 2)
		{
			ent->grenadeCookStage = 2;
			G_Sound(ent, CHAN_WEAPON, G_SoundIndex("sound/weapons/thermal/warning.wav"));
		}
		if (cook >= TD_TIME + GRENADE_WARN_TIME)
		{
			G_GrenadeBlowInHand(ent);
		}
	}
	else
	{
		ent->grenadeCookStage = 0;
	}

	// burning / poisoned
	if (ent->grenadeDotEnd)
	{
		if (ent->health <= 0 || level.time >= ent->grenadeDotEnd || (ent->grenadeDotKind == GK_FIRE && ent->waterlevel >= 2))
		{
			ent->grenadeDotEnd = 0; // over, dead, or water put the fire out
		}
		else if (level.time >= ent->grenadeDotNext)
		{
			gentity_t* attacker = ent->grenadeDotAttacker >= 0 && ent->grenadeDotAttacker < ENTITYNUM_WORLD
				&& g_entities[ent->grenadeDotAttacker].inuse ? &g_entities[ent->grenadeDotAttacker] : NULL;
			vec3_t org = { 0 }, up_ang = { -90, 0, 0 };

			ent->grenadeDotNext = level.time + GRENADE_DOT_TICK;
			VectorSet(org, ent->r.currentOrigin[0], ent->r.currentOrigin[1], ent->r.currentOrigin[2] + 20);
			G_PlayEffectID(G_EffectIndex(ent->grenadeDotKind == GK_FIRE ? "player/fire" : "player/poison"), org, up_ang);
			G_Damage(ent, attacker, attacker, NULL, ent->r.currentOrigin, ent->grenadeDotDamage,
				DAMAGE_NO_KNOCKBACK | DAMAGE_NO_ARMOR, ent->grenadeDotKind == GK_FIRE ? MOD_BURNING : MOD_GAS);
		}
	}
}

//---------------------------------------------------------
void thermalDetonatorExplode(gentity_t* ent)
//---------------------------------------------------------
{
	if (!ent->count)
	{
		G_Sound(ent, CHAN_WEAPON, G_SoundIndex("sound/weapons/thermal/warning.wav"));
		ent->count = 1;
		ent->genericValue5 = level.time + 500;

		ent->think = thermalThinkStandard;

		ent->nextthink = level.time;
		ent->r.svFlags |= SVF_BROADCAST; //so everyone hears/sees the explosion?
	}
	else
	{
		vec3_t origin = { 0 };
		vec3_t dir = { 0, 0, 1 };

		BG_EvaluateTrajectory(&ent->s.pos, level.time, origin);
		origin[2] += 8;
		SnapVector(origin);
		G_SetOrigin(ent, origin);

		ent->s.eType = ET_GENERAL;
		G_AddEvent(ent, EV_MISSILE_MISS, DirToByte(dir));
		ent->freeAfterEvent = qtrue;

		if (G_GrenadeBlast(ent, ent->r.currentOrigin))
		{
			// a grenade type (2026-10-31): its own damage and status effect (the blast effect comes with the event)
		}
		else
		{
			g_clothBlastByCgame = G_ClothBlastByCgame(ent);	// not a map explosion: its EV_MISSILE_MISS blows the cloth
			const qboolean splashHit = g_radius_damage(ent->r.currentOrigin, ent->parent, ent->splashDamage, ent->splashRadius,
				ent->enemy ? ent->enemy : ent, ent, ent->splashMethodOfDeath); // (enemy: whom it hit, NPCThermalTouch)
			g_clothBlastByCgame = qfalse;
			if (splashHit)
			{
				g_entities[ent->r.ownerNum].client->accuracy_hits++;
			}
		}

		trap->LinkEntity((sharedEntity_t*)ent);
	}
}

static void WP_GrenadeBlow(gentity_t* self)
{
	if (Q_stricmp(self->classname, "cryoban_grenade") == 0
		|| Q_stricmp(self->classname, "flash_grenade") == 0)
	{
		vec3_t dir = { 0, 0, 1 };
		int entitys[1024] = { 0 };
		vec3_t mins = { 0 }, maxs = { 0 }, v = { 0 };
		int i = 0;
		for (i = 0; i < 3; i++)
		{
			mins[i] = self->r.currentOrigin[i] - GRENADE_SPLASH_RAD / 2.0f;
			maxs[i] = self->r.currentOrigin[i] + GRENADE_SPLASH_RAD / 2.0f;
		}
		const int num = trap->EntitiesInBox(mins, maxs, entitys, MAX_GENTITIES);
		for (i = 0; i < num; i++)
		{
			gentity_t* ent = &g_entities[entitys[i]];
			if (ent == self)
				continue;
			if (!ent->takedamage)
				continue;
			if (!ent->inuse || !ent->client)
				continue;

			// find the distance from the edge of the bounding box
			for (int e = 0; e < 3; e++)
			{
				if (self->r.currentOrigin[e] < ent->r.absmin[e])
				{
					v[e] = ent->r.absmin[e] - self->r.currentOrigin[e];
				}
				else if (self->r.currentOrigin[e] > ent->r.absmax[e])
				{
					v[e] = self->r.currentOrigin[e] - ent->r.absmax[e];
				}
				else
				{
					v[e] = 0;
				}
			}

			const int dist = VectorLength(v);

			if (dist >= GRENADE_SPLASH_RAD)
			{
				continue;
			}

			if (Q_stricmp(self->classname, "cryoban_grenade") == 0)
			{
				G_AddEvent(ent, EV_CRYOBAN, DirToByte(dir));
			}
			if (Q_stricmp(self->classname, "cryoban_grenade") == 0)
			{
				ent->client->frozenTime = level.time + FROZEN_TIME;
				ent->client->ps.userInt3 |= 1 << FLAG_FROZEN;
				ent->client->ps.userInt1 |= LOCK_UP;
				ent->client->ps.userInt1 |= LOCK_DOWN;
				ent->client->ps.userInt1 |= LOCK_RIGHT;
				ent->client->ps.userInt1 |= LOCK_LEFT;
				ent->client->viewLockTime = level.time + FROZEN_TIME;
				ent->client->ps.legsTimer = ent->client->ps.torsoTimer = level.time + FROZEN_TIME;
				G_SetAnim(ent, NULL, SETANIM_BOTH, WeaponReadyAnim[ent->client->ps.weapon],
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 300);
			}
			else if (Q_stricmp(self->classname, "flash_grenade") == 0)
			{
				G_AddEvent(ent, EV_FLASHGRENADE, 30); // 2026-10-31: the parm is the white screen time, tenths of a second
			}
		}
		self->s.eType = ET_GENERAL;

		if (Q_stricmp(self->classname, "flash_grenade") == 0)
		{
			G_AddEvent(self, EV_FLASHGRENADE, DirToByte(dir));
		}
		else if (Q_stricmp(self->classname, "cryoban_grenade") == 0)
		{
			G_AddEvent(self, EV_CRYOBAN_EXPLODE, DirToByte(dir));
		}
		self->freeAfterEvent = qtrue;
	}
	else if (Q_stricmp(self->classname, "smoke_grenade") == 0)
	{
		vec3_t dir = { 0, 0, 1 };
		G_AddEvent(self, EV_SMOKEGRENADE, DirToByte(dir));
		self->freeAfterEvent = qtrue;
	}
	else
	{
		self->think = G_FreeEntity;
		self->nextthink = level.time;
		if (self->client && self->client->ps.userInt3 & 1 << FLAG_FROZEN) // (was "|=" without the client check, 2026-12-11)
		{
			self->client->ps.userInt3 &= ~(1 << FLAG_FROZEN);
		}
	}
}

void thermalThinkStandard(gentity_t* ent)
{
	if (ent->genericValue5 < level.time)
	{
		ent->think = thermalDetonatorExplode;
		ent->nextthink = level.time;
		return;
	}
	G_RunObject(ent);
	ent->nextthink = level.time;
}

static void WP_GrenadeThink(gentity_t* ent)
{
	if (ent->genericValue5 < level.time)
	{
		ent->think = WP_GrenadeBlow;
		ent->nextthink = level.time;
		return;
	}
	G_RunObject(ent);
	ent->nextthink = level.time;
}

static void NPCThermalTouch(gentity_t* ent, gentity_t* other, trace_t* trace);
qboolean WP_LobFire(const gentity_t* self, vec3_t start, vec3_t target, vec3_t mins, vec3_t maxs, int clipmask,
	vec3_t velocity, qboolean trace_path, int ignore_ent_num, int enemy_num,
	float min_speed, float max_speed, float ideal_speed, qboolean must_hit);

//---------------------------------------------------------
gentity_t* WP_FireThermalDetonator(gentity_t* ent, const qboolean alt_fire)
//---------------------------------------------------------
{
	vec3_t dir = { 0 }, start = { 0 };
	float chargeAmount = 1.0f; // default of full charge

	VectorCopy(forward, dir);
	VectorCopy(muzzle, start);

	gentity_t* bolt = G_Spawn();

	bolt->physicsObject = qtrue;

	if (ent->client->skillLevel[SK_SMOKEGRENADE])
	{
		bolt->classname = "smoke_grenade";
		bolt->think = WP_GrenadeThink;
	}
	else if (ent->client->skillLevel[SK_FLASHGRENADE])
	{
		bolt->classname = "flash_grenade";
		bolt->think = WP_GrenadeThink;
	}
	else if (ent->client->skillLevel[SK_CRYOBAN])
	{
		bolt->classname = "cryoban_grenade";
		bolt->think = WP_GrenadeThink;
	}
	else
	{
		bolt->classname = "thermal_detonator";
		bolt->think = thermalThinkStandard;
	}

	bolt->nextthink = level.time;
	bolt->touch = touch_NULL;

	// How 'bout we give this thing a size...
	VectorSet(bolt->r.mins, -3.0f, -3.0f, -3.0f);
	VectorSet(bolt->r.maxs, 3.0f, 3.0f, 3.0f);
	bolt->clipmask = MASK_SHOT;

	W_TraceSetStart(ent, start, bolt->r.mins, bolt->r.maxs);
	//make sure our start point isn't on the other side of a wall

	if (ent->client)
	{
		chargeAmount = level.time - ent->client->ps.weaponChargeTime;
	}

	// get charge amount
	chargeAmount = chargeAmount / (float)TD_VELOCITY;

	if (chargeAmount > 1.0f)
	{
		chargeAmount = 1.0f;
	}
	else if (chargeAmount < TD_MIN_CHARGE)
	{
		chargeAmount = TD_MIN_CHARGE;
	}

	// normal ones bounce, alt ones explode on impact
	bolt->genericValue5 = level.time + WP_SPW(ent, TD_TIME, SPW_TD_TIME); // How long 'til she blows
	{
		// grenade cooking (2026-10-31): the time a player held it past a full wind-up comes off the fuse
		const int cook = G_GrenadeCookTime(ent);

		bolt->genericValue5 -= cook;
		if (cook >= TD_TIME)
		{
			// the warning already beeped in the hand: straight to the blast
			bolt->count = 1;
			bolt->genericValue5 = level.time + (TD_TIME + GRENADE_WARN_TIME - cook > 50 ? TD_TIME + GRENADE_WARN_TIME - cook : 50);
		}
		ent->grenadeCookStage = 0;
	}
	bolt->s.pos.trType = TR_GRAVITY;
	bolt->parent = ent;
	bolt->r.ownerNum = ent->s.number;
	VectorScale(dir, TD_VELOCITY * chargeAmount, bolt->s.pos.trDelta);

	if (ent->health >= 0)
	{
		bolt->s.pos.trDelta[2] += 120;
	}

	if (!alt_fire)
	{
		bolt->flags |= FL_BOUNCE_HALF;
	}

	bolt->s.loopSound = G_SoundIndex("sound/weapons/thermal/thermloop.wav");
	bolt->s.loopIsSoundset = qfalse;

	bolt->damage = WP_SPW(ent, TD_DAMAGE, SP_TD_DAMAGE);
	bolt->dflags = 0;
	bolt->splashDamage = WP_SPW(ent, TD_SPLASH_DAM, SP_TD_SPLASH_DAM);
	bolt->splashRadius = WP_SPW(ent, TD_SPLASH_RAD, SP_TD_SPLASH_RAD);

	if (WP_MissionNPCShot(ent))
	{// Missions: an NPC's detonator as SP's (wp_thermal.cpp) - TD_NPC_DAMAGE_CUT of SP's own, over SP's radius
		// (was this weapon's player detonator, 500 / splash 250 over 300)
		bolt->damage = SP_TD_DAMAGE * TD_NPC_DAMAGE_CUT;
		bolt->splashDamage = SP_TD_SPLASH_DAM * TD_NPC_DAMAGE_CUT;
		bolt->splashRadius = SP_TD_SPLASH_RAD;
	}

	bolt->s.eType = ET_MISSILE;
	bolt->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	bolt->s.weapon = WP_THERMAL;
	if (!Q_stricmp(bolt->classname, "thermal_detonator"))
	{
		bolt->s.weaponVariant = G_GrenadeVariant(ent); // grenades (2026-10-31): the grenade type (its model, blast, effect)
	}

	bolt->methodOfDeath = MOD_THERMAL;
	bolt->splashMethodOfDeath = MOD_THERMAL_SPLASH;

	if (WP_MissionNPCShot(ent) && ent->NPC && ent->client)
	{
		// (2026-12-22) missions: an NPC throws it as SP's does (wp_thermal.cpp), to where his enemy stands, less exact the
		// worse he aims, with SP's fuse. It flew straight on at full speed, far past the player. (SP's falls a little short
		// and rolls into him; here it stays where it lands)
		bolt->genericValue5 = level.time + SPW_TD_TIME;
		bolt->touch = NPCThermalTouch;
		if (ent->enemy && ent->health > 0)
		{
			vec3_t target;
			const float aimError = (6 - ent->NPC->currentAim) * 2;

			VectorCopy(ent->enemy->r.currentOrigin, target);
			for (int i = 0; i < 3; i++)
			{
				target[i] += flrand(-5.0f, 5.0f) + flrand(-1.0f, 1.0f) * aimError;
			}
			WP_LobFire(ent, start, target, bolt->r.mins, bolt->r.maxs, bolt->clipmask, bolt->s.pos.trDelta, qtrue,
				ent->s.number, ent->enemy->s.number, 0, 0, 0, qfalse);
		}
	}

	bolt->s.pos.trTime = level.time; // move a bit on the very first frame
	VectorCopy(start, bolt->s.pos.trBase);

	SnapVector(bolt->s.pos.trDelta); // save net bandwidth
	VectorCopy(start, bolt->r.currentOrigin);

	VectorCopy(start, bolt->pos2);

	bolt->bounceCount = -5;

	return bolt;
}

gentity_t* WP_DropThermal(gentity_t* ent)
{
	AngleVectors(ent->client->ps.viewangles, forward, vright, up);
	return WP_FireThermalDetonator(ent, qfalse);
}

qboolean WP_LobFire(const gentity_t* self, vec3_t start, vec3_t target, vec3_t mins, vec3_t maxs, const int clipmask,
	vec3_t velocity, const qboolean trace_path, const int ignore_ent_num, const int enemy_num,
	float min_speed, float max_speed, float ideal_speed, const qboolean must_hit);

// (2026-12-22) missions: an NPC's detonator that hits somebody goes off, as SP's (its G_MissileImpact): the hit for him, the
// splash for the others
static void NPCThermalTouch(gentity_t* ent, gentity_t* other, trace_t* trace)
{
	if (!other || !other->takedamage || other == ent->parent)
	{
		return;
	}
	ent->touch = touch_NULL;
	G_Damage(other, ent, ent->parent, ent->s.pos.trDelta, ent->r.currentOrigin, ent->damage, 0, ent->methodOfDeath);
	ent->enemy = other;
	ent->count = 1; // (no warning)
	ent->genericValue5 = 0;
}

//---------------------------------------------------------
qboolean WP_LobFire(const gentity_t* self, vec3_t start, vec3_t target, vec3_t mins, vec3_t maxs, const int clipmask,
	vec3_t velocity, const qboolean trace_path, const int ignore_ent_num, const int enemy_num,
	float min_speed, float max_speed, float ideal_speed, const qboolean must_hit)
	//---------------------------------------------------------
{
	const float speedInc = 100;
	//for the galak mech NPC
	float best_impact_dist = Q3_INFINITE; //fireSpeed,
	vec3_t shot_vel = { 0 }, fail_case = { 0 };
	trace_t trace = { 0 };
	trajectory_t tr = { 0 };
	int hit_count = 0;
	const int max_hits = 7;

	if (!ideal_speed)
	{
		ideal_speed = 300;
	}
	else if (ideal_speed < speedInc)
	{
		ideal_speed = speedInc;
	}
	float shot_speed = ideal_speed;
	const int skip_num = (ideal_speed - speedInc) / speedInc;

	if (!min_speed)
	{
		min_speed = 100;
	}
	if (!max_speed)
	{
		max_speed = 900;
	}
	while (hit_count < max_hits)
	{
		vec3_t target_dir = { 0 };
		VectorSubtract(target, start, target_dir);
		const float target_dist = VectorNormalize(target_dir);

		VectorScale(target_dir, shot_speed, shot_vel);
		float travel_time = target_dist / shot_speed;
		shot_vel[2] += travel_time * 0.5 * g_gravity.value;

		if (!hit_count)
		{
			//save the first (ideal) one as the failCase (fallback value)
			if (!must_hit)
			{
				//default is fine as a return value
				VectorCopy(shot_vel, fail_case);
			}
		}

		if (trace_path)
		{
			vec3_t last_pos = { 0 };
			const int time_step = 500;
			//do a rough trace of the path
			qboolean blocked = qfalse;

			VectorCopy(start, tr.trBase);
			VectorCopy(shot_vel, tr.trDelta);
			tr.trType = TR_GRAVITY;
			tr.trTime = level.time;
			travel_time *= 1000.0f;
			VectorCopy(start, last_pos);

			//This may be kind of wasteful, especially on long throws... use larger steps?  Divide the travelTime into a certain hard number of slices?  Trace just to apex and down?
			for (int elapsed_time = time_step; elapsed_time < floor(travel_time) + time_step; elapsed_time += time_step)
			{
				vec3_t test_pos = { 0 };
				if ((float)elapsed_time > travel_time)
				{
					//cap it
					elapsed_time = floor(travel_time);
				}
				BG_EvaluateTrajectory(&tr, level.time + elapsed_time, test_pos);
				trap->Trace(&trace, last_pos, mins, maxs, test_pos, ignore_ent_num, clipmask, qfalse, 0, 0);

				if (trace.allsolid || trace.startsolid)
				{
					blocked = qtrue;
					break;
				}
				if (trace.fraction < 1.0f)
				{
					//hit something
					if (trace.entityNum == enemy_num)
					{
						//hit the enemy, that's perfect!
						break;
					}
					if (trace.plane.normal[2] > 0.7 && DistanceSquared(trace.endpos, target) < 4096)
						//hit within 64 of desired location, should be okay
					{
						//close enough!
						break;
					}
					//FIXME: maybe find the extents of this brush and go above or below it on next try somehow?
					const float impact_dist = DistanceSquared(trace.endpos, target);
					if (impact_dist < best_impact_dist)
					{
						best_impact_dist = impact_dist;
						VectorCopy(shot_vel, fail_case);
					}
					blocked = qtrue;
					//see if we should store this as the failCase
					if (trace.entityNum < ENTITYNUM_WORLD)
					{
						//hit an ent
						const gentity_t* traceEnt = &g_entities[trace.entityNum];
						if (traceEnt && traceEnt->takedamage && !OnSameTeam(self, traceEnt))
						{
							//hit something breakable, so that's okay
							//we haven't found a clear shot yet so use this as the failcase
							VectorCopy(shot_vel, fail_case);
						}
					}
					break;
				}
				if (elapsed_time == floor(travel_time))
				{
					//reached end, all clear
					break;
				}
				//all clear, try next slice
				VectorCopy(test_pos, last_pos);
			}
			if (blocked)
			{
				//hit something, adjust speed (which will change arc)
				hit_count++;
				shot_speed = ideal_speed + (hit_count - skip_num) * speedInc; //from min to max (skipping ideal)
				if (hit_count >= skip_num)
				{
					//skip ideal since that was the first value we tested
					shot_speed += speedInc;
				}
			}
			else
			{
				//made it!
				break;
			}
		}
		else
		{
			//no need to check the path, go with first calc
			break;
		}
	}

	if (hit_count >= max_hits)
	{
		//NOTE: worst case scenario, use the one that impacted closest to the target (or just use the first try...?)
		VectorCopy(fail_case, velocity);
		return qfalse;
	}
	VectorCopy(shot_vel, velocity);
	return qtrue;
}

/*
======================================================================

LASER TRAP / TRIP MINE

======================================================================
*/
#define LT_DAMAGE			100
#define LT_SPLASH_RAD		256.0f
#define LT_SPLASH_DAM		105
#define LT_VELOCITY			900.0f
#define LT_SIZE				1.5f
#define LT_ALT_TIME			2000
#define	LT_ACTIVATION_DELAY	1000
#define	LT_DELAY_TIME		50
#define LT_SPLASH_DAM_SP	90 // SP's LT_SPLASH_DAM (weapons.h; weapons.dat sets none for the trip mine)
#define LT_VELOCITY_SP		250.0f // SP's LT_VELOCITY: how fast both kinds are thrown (MP: the proximity mine 512)
#define PROX_MINE_RADIUS_CHECK	190 // SP's: how close one comes to a proximity mine to set it off (weapons.h)

// the trip mines as SP's (wp_trip_mine.cpp): 90 splash, a tripwire's beam 2048 long and 8 wide that starts up to 32 out
// from the mine, and it goes off the moment it is tripped; the proximity mine as SP's (proxMineThinkSP) (DH 2026-12-12 /
// 13: "wie in SP", in all modes). For missions only:
// return G_IsMission();
static qboolean G_TripMineAsSP(void)
{
	return qtrue;
}

void laserTrapExplode(gentity_t* self)
{
	vec3_t v = { 0 };
	self->takedamage = qfalse;

	if (self->activator)
	{
		// not a map explosion: its EV_MISSILE_MISS below blows the cloth
		g_clothBlastByCgame = self->s.weapon != WP_FLECHETTE ? G_ClothBlastByCgame(self) : qfalse;
		g_radius_damage(self->r.currentOrigin, self->activator, self->splashDamage, self->splashRadius, self, self,
			MOD_TRIP_MINE_SPLASH/*MOD_LT_SPLASH*/);
		g_clothBlastByCgame = qfalse;
	}

	if (self->s.weapon != WP_FLECHETTE)
	{
		G_AddEvent(self, EV_MISSILE_MISS, 0);
	}

	if (self->target && self->target[0])
	{
		// a map's trip mine fires its target when it goes off, as SP's WP_Explode: t2_dpred's three mines count down
		// mine_counter1, which never counted here (DH 2026-12-12)
		G_UseTargets(self, self); // (SP: the map mine is its own owner, so its own activator)
	}

	VectorCopy(self->s.pos.trDelta, v);
	//Explode outward from the surface

	if (self->s.time == -2)
	{
		v[0] = 0;
		v[1] = 0;
		v[2] = 0;
	}

	if (self->s.weapon == WP_FLECHETTE)
	{
		G_PlayEffect(EFFECT_EXPLOSION_FLECHETTE, self->r.currentOrigin, v);
	}
	else
	{
		G_PlayEffect(EFFECT_EXPLOSION_TRIPMINE, self->r.currentOrigin, v);
	}

	self->think = G_FreeEntity;
	self->nextthink = level.time;
}

static void laserTrapDelayedExplode(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int means_of_death)
{
	self->enemy = attacker;
	self->think = laserTrapExplode;
	self->nextthink = level.time + FRAMETIME;
	self->takedamage = qfalse;
	if (attacker && attacker->s.number < MAX_CLIENTS)
	{
		//less damage when shot by player
		self->splashDamage /= 3;
		self->splashRadius /= 3;
	}
}

static void touchLaserTrap(gentity_t* ent, const gentity_t* other, trace_t* trace)
{
	if (other && other->s.number < ENTITYNUM_WORLD)
	{
		//just explode if we hit any entity. This way we don't have things happening like tripmines floating
		//in the air after getting stuck to a moving door
		if (ent->activator != other)
		{
			ent->touch = 0;
			ent->nextthink = level.time + FRAMETIME;
			ent->think = laserTrapExplode;
			VectorCopy(trace->plane.normal, ent->s.pos.trDelta);
		}
	}
	else
	{
		ent->touch = 0;
		if (trace->entityNum != ENTITYNUM_NONE)
		{
			ent->enemy = &g_entities[trace->entityNum];
		}
		laserTrapStick(ent, trace->endpos, trace->plane.normal);
	}
}

static void proxMineThink(gentity_t* ent)
{
	int i = 0;
	const gentity_t* owner = NULL;

	if (ent->r.ownerNum < ENTITYNUM_WORLD)
	{
		owner = &g_entities[ent->r.ownerNum];
	}

	ent->nextthink = level.time;

	if (ent->genericValue15 < level.time ||
		!owner ||
		!owner->inuse ||
		!owner->client ||
		owner->client->pers.connected != CON_CONNECTED)
	{
		//time to die!
		ent->think = laserTrapExplode;
		return;
	}

	while (i < MAX_CLIENTS)
	{
		//eh, just check for clients, don't care about anyone else...
		const gentity_t* cl = &g_entities[i];

		if (cl->inuse && cl->client && cl->client->pers.connected == CON_CONNECTED &&
			owner != cl && cl->client->sess.sessionTeam != TEAM_SPECTATOR &&
			cl->client->tempSpectate < level.time && cl->health > 0)
		{
			if (!OnSameTeam(owner, cl) || g_friendlyFire.integer)
			{
				//not on the same team, or friendly fire is enabled
				vec3_t v = { 0 };

				VectorSubtract(ent->r.currentOrigin, cl->client->ps.origin, v);
				if (VectorLength(v) < ent->splashRadius / 2.0f)
				{
					ent->think = laserTrapExplode;
					return;
				}
			}
		}
		i++;
	}
}

/*
The proximity mine (alt fire) as SP's WP_prox_mine_think: a second after it sticks it arms (its warning and its glow),
then every half second it looks for anyone alive with a client - a player or an NPC - but its owner within 190 of it (to
the edge of his box), and goes off 200 later; 40 seconds after it was placed it goes off anyway. MP's proxMineThink armed
it as it stuck, looked every frame from two seconds on for a player only, within 128 of his middle, went off the next
frame, and lived 30 seconds from sticking. MP's team rule stays outside missions (a team mate sets it off only with
friendly fire); in missions, as in SP, an ally sets it off too. Its owner gone, it goes off (MP's).
*/
static void proxMineThinkSP(gentity_t* ent)
{
	const gentity_t* owner = ent->r.ownerNum < ENTITYNUM_WORLD ? &g_entities[ent->r.ownerNum] : NULL;
	qboolean blow = qfalse;

	if (!(ent->s.eFlags & EF_FIRING))
	{
		//arm me
		G_Sound(ent, CHAN_WEAPON, G_SoundIndex("sound/weapons/laser_trap/warning.wav"));
		ent->s.eFlags |= EF_FIRING;
		ent->s.time = -1;
		ent->s.bolt2 = 1; // (its glow, cg_ents.c)
	}

	if (ent->genericValue15 < level.time ||
		!owner ||
		!owner->inuse ||
		!owner->client ||
		owner->client->pers.connected != CON_CONNECTED)
	{
		//time to die!
		blow = qtrue;
	}
	else
	{
		const int count = G_RadiusList(ent->r.currentOrigin, PROX_MINE_RADIUS_CHECK, ent, qtrue, ent_list);

		for (int i = 0; i < count && !blow; i++)
		{
			const gentity_t* other = ent_list[i];

			if (!other->client || other->health <= 0 || other == owner)
			{
				continue;
			}
			if (other->s.number < MAX_CLIENTS && (other->client->pers.connected != CON_CONNECTED ||
				other->client->sess.sessionTeam == TEAM_SPECTATOR || other->client->tempSpectate >= level.time))
			{
				continue;
			}
			if (!G_IsMission() && OnSameTeam(owner, other) && !g_friendlyFire.integer)
			{
				continue;
			}
			blow = qtrue;
		}
	}

	if (blow)
	{
		ent->think = laserTrapExplode;
		ent->nextthink = level.time + 200;
	}
	else
	{
		ent->nextthink = level.time + 500;
	}
}

static void laserTrapThink(gentity_t* ent)
{
	vec3_t end = { 0 };
	trace_t tr = { 0 };

	//just relink it every think
	trap->LinkEntity((sharedEntity_t*)ent);

	//turn on the beam effect
	if (!(ent->s.eFlags & EF_FIRING))
	{
		//arm me
		G_Sound(ent, CHAN_WEAPON, G_SoundIndex("sound/weapons/laser_trap/warning.wav"));
		ent->s.loopSound = G_SoundIndex("sound/weapons/laser_trap/hum_loop.wav"); // as SP's laserTrapThink
		ent->s.eFlags |= EF_FIRING;
	}
	ent->think = laserTrapThink;
	ent->nextthink = level.time + FRAMETIME;

	// Find the main impact point (SP's beam reaches 2048)
	VectorMA(ent->s.pos.trBase, G_TripMineAsSP() ? 2048 : 1024, ent->movedir, end);
	if (G_TripMineAsSP())
	{
		// as SP's laserTrapThink: a box 8 wide from the beam's start (laserTrapStick); a line from the mine let one
		// walk past its edge
		vec3_t mins = { -4, -4, -4 }, maxs = { 4, 4, 4 };
		trap->Trace(&tr, ent->pos3, mins, maxs, end, ent->s.number, MASK_SHOT, qfalse, 0, 0);
	}
	else
	{
		trap->Trace(&tr, ent->r.currentOrigin, NULL, NULL, end, ent->s.number, MASK_SHOT, qfalse, 0, 0);
	}

	const gentity_t* traceEnt = &g_entities[tr.entityNum];

	ent->s.time = -1; //let all clients know to draw a beam from this guy
	// and where it ends, for them to draw it no further (cg_ents.c: they drew it on to the next wall, however far; SP's
	// cgame draws it to here, pos4)
	VectorCopy(tr.endpos, ent->s.origin2);

	if (traceEnt->client || tr.startsolid)
	{
		//go boom
		ent->touch = 0;
		if (G_TripMineAsSP())
		{
			// at once, as SP's WP_Explode
			laserTrapExplode(ent);
			return;
		}
		ent->nextthink = level.time + LT_DELAY_TIME;
		ent->think = laserTrapExplode;
	}
}

void laserTrapStick(gentity_t* ent, vec3_t endpos, vec3_t normal)
{
	// the trace stopped the mine's box LT_SIZE short of the wall: move it onto the wall, it floated in front of it
	// (2026-11-16, fix from Jedi Knight Galaxies)
	VectorMA(endpos, -LT_SIZE, normal, endpos);
	G_SetOrigin(ent, endpos);
	VectorCopy(normal, ent->pos1);

	VectorClear(ent->s.apos.trDelta);
	// This will orient the object to face in the direction of the normal
	VectorCopy(normal, ent->s.pos.trDelta);
	//VectorScale( normal, -1, ent->s.pos.trDelta );
	ent->s.pos.trTime = level.time;

	//This does nothing, cg_missile makes assumptions about direction of travel controlling angles
	vectoangles(normal, ent->s.apos.trBase);
	VectorClear(ent->s.apos.trDelta);
	ent->s.apos.trType = TR_STATIONARY;
	VectorCopy(ent->s.apos.trBase, ent->s.angles);
	VectorCopy(ent->s.angles, ent->r.currentAngles);

	G_Sound(ent, CHAN_WEAPON, G_SoundIndex("sound/weapons/laser_trap/stick.wav"));
	if (ent->count)
	{
		//a tripwire
		//add draw line flag
		VectorCopy(normal, ent->movedir);
		if (G_TripMineAsSP())
		{
			// the beam's start, as SP's touchLaserTrap: 32 out, back towards the mine as far as a box 8 wide goes
			vec3_t mins = { -4, -4, -4 }, maxs = { 4, 4, 4 };
			trace_t tr;
			VectorMA(ent->r.currentOrigin, 32, ent->movedir, ent->pos3);
			trap->Trace(&tr, ent->pos3, mins, maxs, ent->r.currentOrigin, ent->s.number, MASK_SHOT, qfalse, 0, 0);
			VectorCopy(tr.endpos, ent->pos3);
		}
		ent->think = laserTrapThink;
		ent->nextthink = level.time + LT_ACTIVATION_DELAY; //delay the activation
		ent->touch = touch_NULL;
		//make it shootable
		ent->takedamage = qtrue;
		ent->health = 5;
		ent->die = laserTrapDelayedExplode;

		//shove the box through the wall
		VectorSet(ent->r.mins, -LT_SIZE * 2, -LT_SIZE * 2, -LT_SIZE * 2);
		VectorSet(ent->r.maxs, LT_SIZE * 2, LT_SIZE * 2, LT_SIZE * 2);

		//so that the owner can blow it up with projectiles
		ent->r.svFlags |= SVF_OWNERNOTSHARED;
	}
	else
	{
		if (G_TripMineAsSP())
		{
			// as SP's touchLaserTrap: it arms a second after it sticks and lives 40 seconds from when it was placed
			// (proxMineThinkSP); touching it does nothing (it went off at once, whoever it was)
			ent->touch = touch_NULL;
			ent->think = proxMineThinkSP;
			ent->genericValue15 = (ent->setTime ? ent->setTime : level.time) + 40000;
			ent->nextthink = level.time + LT_ACTIVATION_DELAY;
		}
		else
		{
			ent->touch = touchLaserTrap;
			ent->think = proxMineThink; //laserTrapExplode;
			ent->genericValue15 = level.time + 30000; //auto-explode after 30 seconds.
			ent->nextthink = level.time + LT_ALT_TIME; // How long 'til she blows
		}

		//make it shootable
		ent->takedamage = qtrue;
		ent->health = 5;
		ent->die = laserTrapDelayedExplode;

		//shove the box through the wall
		VectorSet(ent->r.mins, -LT_SIZE * 2, -LT_SIZE * 2, -LT_SIZE * 2);
		VectorSet(ent->r.maxs, LT_SIZE * 2, LT_SIZE * 2, LT_SIZE * 2);

		//so that the owner can blow it up with projectiles
		ent->r.svFlags |= SVF_OWNERNOTSHARED;

		if (!G_TripMineAsSP() && !(ent->s.eFlags & EF_FIRING))
		{
			//arm me
			G_Sound(ent, CHAN_WEAPON, G_SoundIndex("sound/weapons/laser_trap/warning.wav"));
			ent->s.eFlags |= EF_FIRING;
			ent->s.time = -1;
			ent->s.bolt2 = 1;
		}
	}
}

/*
A map's trip mine (misc_trip_mine, g_misc.c) turned on or off, as SP's misc_trip_mine_activate. Off: no beam, the mine
stays where it is (a START_OFF one stays hidden). On: the beam again, and a hidden one is seen, solid and shootable.
*/
void G_MapTripMineSwitch(gentity_t* ent, const qboolean on)
{
	if (on)
	{
		ent->r.svFlags &= ~SVF_NOCLIENT;
		ent->s.eFlags &= ~EF_NODRAW;
		ent->r.contents = MASK_SHOT;
		ent->takedamage = qtrue;
		ent->think = laserTrapThink;
		ent->nextthink = level.time + FRAMETIME;
	}
	else
	{
		ent->s.eFlags &= ~EF_FIRING;
		ent->s.time = 0; // (the client draws the beam only while s.time is -1)
		ent->s.loopSound = 0;
		ent->think = NULL;
		ent->nextthink = 0;
	}
	trap->LinkEntity((sharedEntity_t*)ent);
}

// using a map's trip mine turns it on or off (SP: misc_trip_mine_activate); not once it is going off
static void G_MapTripMineUse(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	if (self->think == laserTrapExplode || !self->inuse)
	{
		return;
	}
	G_MapTripMineSwitch(self, self->think == laserTrapThink ? qfalse : qtrue);
}

static void TrapThink(gentity_t* ent)
{
	//laser trap think
	ent->nextthink = level.time + 50;
	G_RunObject(ent);
}

void CreateLaserTrap(gentity_t* laser_trap, vec3_t start, gentity_t* owner)
{
	//create a laser trap entity
	laser_trap->classname = "laserTrap";
	laser_trap->flags |= FL_BOUNCE_HALF;
	laser_trap->s.eFlags |= EF_MISSILE_STICK;
	laser_trap->splashDamage = G_TripMineAsSP() ? LT_SPLASH_DAM_SP : LT_SPLASH_DAM;
	laser_trap->splashRadius = LT_SPLASH_RAD;
	laser_trap->damage = WP_SPW(owner, LT_DAMAGE, SPW_LT_DAMAGE);
	laser_trap->methodOfDeath = MOD_TRIP_MINE_SPLASH;
	laser_trap->splashMethodOfDeath = MOD_TRIP_MINE_SPLASH;
	laser_trap->s.eType = ET_GENERAL;
	laser_trap->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	laser_trap->s.weapon = WP_TRIP_MINE;
	laser_trap->s.pos.trType = TR_GRAVITY;
	laser_trap->r.contents = MASK_SHOT;
	laser_trap->parent = owner;
	laser_trap->activator = owner;
	laser_trap->r.ownerNum = owner->s.number;
	VectorSet(laser_trap->r.mins, -LT_SIZE, -LT_SIZE, -LT_SIZE);
	VectorSet(laser_trap->r.maxs, LT_SIZE, LT_SIZE, LT_SIZE);
	laser_trap->clipmask = MASK_SHOT;
	laser_trap->s.solid = 2;
	laser_trap->s.modelIndex = G_model_index("models/weapons2/laser_trap/laser_trap_w.glm");
	laser_trap->s.modelGhoul2 = 1;
	laser_trap->s.g2radius = 40;

	laser_trap->s.genericenemyindex = owner->s.number + MAX_GENTITIES;

	laser_trap->health = 1;

	laser_trap->s.time = 0;

	laser_trap->s.pos.trTime = level.time; // move a bit on the very first frame
	VectorCopy(start, laser_trap->s.pos.trBase);
	SnapVector(laser_trap->s.pos.trBase); // save net bandwidth

	SnapVector(laser_trap->s.pos.trDelta); // save net bandwidth
	VectorCopy(start, laser_trap->r.currentOrigin);

	laser_trap->s.apos.trType = TR_GRAVITY;
	laser_trap->s.apos.trTime = level.time;
	laser_trap->s.apos.trBase[YAW] = rand() % 360;
	laser_trap->s.apos.trBase[PITCH] = rand() % 360;
	laser_trap->s.apos.trBase[ROLL] = rand() % 360;

	if (rand() % 10 < 5)
	{
		laser_trap->s.apos.trBase[YAW] = -laser_trap->s.apos.trBase[YAW];
	}

	VectorCopy(start, laser_trap->pos2);
	laser_trap->touch = touchLaserTrap;
	laser_trap->think = TrapThink;
	laser_trap->nextthink = level.time + 50;
}

/*
A map's trip mine (misc_trip_mine, g_misc.c), as SP's SP_misc_trip_mine: it sits on the surface it points at (up to 128
ahead) and its beam goes out from there. With a targetname it starts off (the mine, no beam) unless START_ON (1);
START_OFF (4) hides it completely; using it turns it on and off (G_MapTripMineUse). MP had armed every map mine from the
start, whatever its flags, where the map entity stood, and using it did nothing: on t2_rancor the six hidden mines of
the bar fight were there and armed before the fight; the ones scripts turn on later (cairn_assembly 11, bespin_streets
12, kejim_base 1) were on from the start.
*/
void G_MapTripMineSpawn(gentity_t* ent)
{
	vec3_t fwd = { 0 }, end = { 0 }, spot = { 0 }, normal = { 0 };
	trace_t tr = { 0 };

	AngleVectors(ent->s.angles, fwd, NULL, NULL);
	VectorMA(ent->s.origin, 128, fwd, end);
	trap->Trace(&tr, ent->s.origin, NULL, NULL, end, ent->s.number, MASK_SHOT, qfalse, 0, 0);
	if (!tr.allsolid && !tr.startsolid && tr.fraction < 1.0f)
	{
		VectorCopy(tr.plane.normal, normal);
		VectorMA(tr.endpos, LT_SIZE, normal, spot); // (laserTrapStick moves it LT_SIZE back, onto the surface)
	}
	else
	{
		// no surface ahead (SP stops the game there): where it stands, its beam out backwards, as MP had it
		VectorScale(fwd, -1, normal);
		VectorCopy(ent->s.origin, spot);
	}

	CreateLaserTrap(ent, spot, &g_entities[ENTITYNUM_WORLD]);
	ent->count = 1; // a tripwire
	laserTrapStick(ent, spot, normal);
	ent->r.svFlags |= SVF_BROADCAST; // these should show up through areaportals
	trap->LinkEntity((sharedEntity_t*)ent);

	if (ent->targetname && ent->targetname[0])
	{
		ent->use = G_MapTripMineUse;
		if (!(ent->spawnflags & 1))
		{
			G_MapTripMineSwitch(ent, qfalse);
			if (ent->spawnflags & 4)
			{
				// START_OFF: not there at all until it is used
				ent->r.svFlags |= SVF_NOCLIENT;
				ent->s.eFlags |= EF_NODRAW;
				ent->r.contents = 0;
				ent->takedamage = qfalse;
				trap->LinkEntity((sharedEntity_t*)ent);
			}
		}
	}
}

static void WP_PlaceLaserTrap(gentity_t* ent, const qboolean alt_fire)
{
	// Validate entity and client
	if (!ent || !ent->client)
	{
		Com_Printf(S_COLOR_RED "WP_PlaceLaserTrap: invalid ent or ent->client\n");
		return;
	}

	gentity_t* found = NULL;
	vec3_t dir = { 0 }, start = { 0 };
	int trapcount = 0;

	// static: too big for the stack, and BG_Alloc is never freed: asked for on every call, this ran the pool dry
	static int found_laser_traps[MAX_GENTITIES];

	// Initialize array
	for (int i = 0; i < MAX_GENTITIES; i++)
	{
		found_laser_traps[i] = ENTITYNUM_NONE;
	}

	// Copy direction + muzzle start
	VectorCopy(forward, dir);
	VectorCopy(muzzle, start);

	// Spawn new trap entity
	gentity_t* laserTrap = G_Spawn();
	if (!laserTrap)
	{
		Com_Printf(S_COLOR_RED "WP_PlaceLaserTrap: G_Spawn failed\n");
		return;
	}

	// Count existing traps belonging to this entity
	while ((found = G_Find(found, FOFS(classname), "laserTrap")) != NULL)
	{
		if (found->parent != ent)
		{
			continue;
		}

		if (trapcount >= MAX_GENTITIES)
		{
			Com_Printf(S_COLOR_RED "WP_PlaceLaserTrap: trapcount exceeded MAX_GENTITIES\n");
			break;
		}

		found_laser_traps[trapcount++] = found->s.number;
	}

	// Remove oldest traps until only 9 remain
	const int trapcount_org = trapcount;

	while (trapcount > 9)
	{
		int removeMe = -1;
		int lowestTimeStamp = level.time;

		for (int i = 0; i < trapcount_org; i++)
		{
			const int entNum = found_laser_traps[i];

			if (entNum == ENTITYNUM_NONE)
			{
				continue;
			}

			// Validate index
			if (entNum < 0 || entNum >= MAX_GENTITIES)
			{
				Com_Printf(S_COLOR_RED "WP_PlaceLaserTrap: invalid trap index %d\n", entNum);
				found_laser_traps[i] = ENTITYNUM_NONE;
				continue;
			}

			found = &g_entities[entNum];

			// Find oldest trap
			if (found->setTime < lowestTimeStamp)
			{
				removeMe = i;
				lowestTimeStamp = found->setTime;
			}
		}

		if (removeMe != -1)
		{
			const int entNum = found_laser_traps[removeMe];

			if (entNum < 0 || entNum >= MAX_GENTITIES)
			{
				Com_Printf(S_COLOR_RED "WP_PlaceLaserTrap: removeMe index %d out of range\n", entNum);
				found_laser_traps[removeMe] = ENTITYNUM_NONE;
				trapcount--;
				continue;
			}

			// Remove oldest trap
			G_FreeEntity(&g_entities[entNum]);

			found_laser_traps[removeMe] = ENTITYNUM_NONE;
			trapcount--;
		}
		else
		{
			// No valid trap found to remove
			break;
		}
	}

	// Create the new trap
	CreateLaserTrap(laserTrap, start, ent);

	// Remember placement time
	laserTrap->setTime = level.time;

	// Tripwire mode
	if (alt_fire == qfalse)
	{
		laserTrap->count = 1;
	}

	// Movement physics
	laserTrap->s.pos.trType = TR_GRAVITY;

	if (alt_fire == qtrue)
	{
		VectorScale(dir, G_TripMineAsSP() ? LT_VELOCITY_SP : 512.0f, laserTrap->s.pos.trDelta);
	}
	else
	{
		VectorScale(dir, 256.0f, laserTrap->s.pos.trDelta);
	}

	// Link into world
	trap->LinkEntity((sharedEntity_t*)laserTrap);
}

/*
======================================================================

DET PACK

======================================================================
*/
static void VectorNPos(vec3_t in, vec3_t out)
{
	if (in[0] < 0) { out[0] = -in[0]; }
	else { out[0] = in[0]; }
	if (in[1] < 0) { out[1] = -in[1]; }
	else { out[1] = in[1]; }
	if (in[2] < 0) { out[2] = -in[2]; }
	else { out[2] = in[2]; }
}

void DetPackBlow(gentity_t* self);

void charge_stick(gentity_t* self, gentity_t* other, trace_t* trace)
{
	if (other
		&& other->flags & FL_BBRUSH
		&& other->s.pos.trType == TR_STATIONARY
		&& other->s.apos.trType == TR_STATIONARY)
	{
		//a perfectly still breakable brush, let us attach directly to it!
		self->targetEnt = other; //remember them when we blow up
	}
	else if (other
		&& other->s.number < ENTITYNUM_WORLD
		&& other->s.eType == ET_MOVER
		&& trace->plane.normal[2] > 0)
	{
		//stick to it?
		self->s.groundEntityNum = other->s.number;
	}
	else if (other && other->s.number < ENTITYNUM_WORLD &&
		(other->client || !other->s.weapon))
	{
		//hit another entity that is not stickable, "bounce" off
		vec3_t v_nor = { 0 }, t_n = { 0 };

		VectorCopy(trace->plane.normal, v_nor);
		VectorNormalize(v_nor);
		VectorNPos(self->s.pos.trDelta, t_n);
		self->s.pos.trDelta[0] += v_nor[0] * (t_n[0] * ((float)Q_irand(1, 10) * 0.1));
		self->s.pos.trDelta[1] += v_nor[1] * (t_n[1] * ((float)Q_irand(1, 10) * 0.1));
		self->s.pos.trDelta[2] += v_nor[2] * (t_n[2] * ((float)Q_irand(1, 10) * 0.1));

		vectoangles(v_nor, self->s.angles);
		vectoangles(v_nor, self->s.apos.trBase);
		self->touch = charge_stick;
		return;
	}
	else if (other && other->s.number < ENTITYNUM_WORLD)
	{
		//hit an entity that we just want to explode on (probably another projectile or something)
		vec3_t v = { 0 };

		self->touch = 0;
		self->think = 0;
		self->nextthink = 0;

		self->takedamage = qfalse;

		VectorClear(self->s.apos.trDelta);
		self->s.apos.trType = TR_STATIONARY;

		g_radius_damage(self->r.currentOrigin, self->parent, self->splashDamage, self->splashRadius, self, self,
			MOD_DET_PACK_SPLASH);
		VectorCopy(trace->plane.normal, v);
		VectorCopy(v, self->pos2);
		self->count = -1;
		G_PlayEffect(EFFECT_EXPLOSION_DETPACK, self->r.currentOrigin, v);

		self->think = G_FreeEntity;
		self->nextthink = level.time;
		return;
	}

	//if we get here I guess we hit hte world so we can stick to it

	// This requires a bit of explaining.
	// When you suicide, all of the detpacks you have placed (either on a wall, or still falling in the air) will have
	//	their ent->think() set to DetPackBlow and ent->nextthink will be between 100 <-> 300
	// If your detpacks land on a surface (i.e. charge_stick gets called) within that 100<->300 ms then ent->think()
	//	will be overwritten (set to DetpackBlow) and ent->nextthink will be 30000
	// The end result is your detpacks won't explode, but will be stuck to the wall for 30 seconds without being able to
	//	detonate them (or shoot them)
	// The fix Sil came up with is to check the think() function in charge_stick, and only overwrite it if they haven't
	//	been primed to detonate

	if (self->think == G_RunObject)
	{
		self->touch = 0;
		self->think = DetPackBlow;
		self->nextthink = level.time + 30000;
	}

	VectorClear(self->s.apos.trDelta);
	self->s.apos.trType = TR_STATIONARY;

	self->s.pos.trType = TR_STATIONARY;
	VectorCopy(self->r.currentOrigin, self->s.origin);
	VectorCopy(self->r.currentOrigin, self->s.pos.trBase);
	VectorClear(self->s.pos.trDelta);

	VectorClear(self->s.apos.trDelta);

	VectorNormalize(trace->plane.normal);

	vectoangles(trace->plane.normal, self->s.angles);
	VectorCopy(self->s.angles, self->r.currentAngles);
	VectorCopy(self->s.angles, self->s.apos.trBase);

	VectorCopy(trace->plane.normal, self->pos2);
	self->count = -1;

	G_Sound(self, CHAN_WEAPON, G_SoundIndex("sound/weapons/detpack/stick.wav"));

	gentity_t* tent = G_TempEntity(self->r.currentOrigin, EV_MISSILE_MISS);
	tent->s.weapon = 0;
	tent->parent = self;
	tent->r.ownerNum = self->s.number;

	//so that the owner can blow it up with projectiles
	self->r.svFlags |= SVF_OWNERNOTSHARED;
}

void DetPackBlow(gentity_t* self)
{
	vec3_t v = { 0 };

	self->pain = 0;
	self->die = 0;
	self->takedamage = qfalse;

	if (self->targetEnt)
	{
		//we were attached to something, do *direct* damage to it!
		G_Damage(self->targetEnt, self, &g_entities[self->r.ownerNum], v, self->r.currentOrigin, self->damage, 0,
			MOD_DET_PACK_SPLASH);
	}
	g_radius_damage(self->r.currentOrigin, self->parent, self->splashDamage, self->splashRadius, self, self,
		MOD_DET_PACK_SPLASH);
	v[0] = 0;
	v[1] = 0;
	v[2] = 1;

	if (self->count == -1)
	{
		VectorCopy(self->pos2, v);
	}

	G_PlayEffect(EFFECT_EXPLOSION_DETPACK, self->r.currentOrigin, v);

	self->think = G_FreeEntity;
	self->nextthink = level.time;
}

static void DetPackPain(gentity_t* self, gentity_t* attacker, int damage)
{
	self->think = DetPackBlow;
	self->nextthink = level.time + Q_irand(50, 100);
	self->takedamage = qfalse;
}

static void DetPackDie(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod)
{
	self->think = DetPackBlow;
	self->nextthink = level.time + Q_irand(50, 100);
	self->takedamage = qfalse;
}

static void drop_charge(gentity_t* self, vec3_t start, vec3_t dir)
{
	VectorNormalize(dir);

	gentity_t* bolt = G_Spawn();
	bolt->classname = "detpack";
	bolt->nextthink = level.time + FRAMETIME;
	bolt->think = G_RunObject;
	bolt->s.eType = ET_GENERAL;
	bolt->s.g2radius = 100;
	bolt->s.modelGhoul2 = 1;
	bolt->s.modelIndex = G_model_index("models/weapons2/detpack/det_pack_proj.glm");

	bolt->parent = self;
	bolt->r.ownerNum = self->s.number;
	bolt->damage = 100;
	bolt->splashDamage = 200;
	bolt->splashRadius = 200;
	bolt->methodOfDeath = MOD_DET_PACK_SPLASH;
	bolt->splashMethodOfDeath = MOD_DET_PACK_SPLASH;
	bolt->clipmask = MASK_SHOT;
	bolt->s.solid = 2;
	bolt->r.contents = MASK_SHOT;
	bolt->touch = charge_stick;

	bolt->physicsObject = qtrue;

	bolt->s.genericenemyindex = self->s.number + MAX_GENTITIES;
	//rww - so client prediction knows we own this and won't hit it

	VectorSet(bolt->r.mins, -2, -2, -2);
	VectorSet(bolt->r.maxs, 2, 2, 2);

	bolt->health = 1;
	bolt->takedamage = qtrue;
	bolt->pain = DetPackPain;
	bolt->die = DetPackDie;

	bolt->s.weapon = WP_DET_PACK;

	bolt->setTime = level.time;

	G_SetOrigin(bolt, start);
	bolt->s.pos.trType = TR_GRAVITY;
	VectorCopy(start, bolt->s.pos.trBase);
	VectorScale(dir, 300, bolt->s.pos.trDelta);
	bolt->s.pos.trTime = level.time;

	bolt->s.apos.trType = TR_GRAVITY;
	bolt->s.apos.trTime = level.time;
	bolt->s.apos.trBase[YAW] = rand() % 360;
	bolt->s.apos.trBase[PITCH] = rand() % 360;
	bolt->s.apos.trBase[ROLL] = rand() % 360;

	if (rand() % 10 < 5)
	{
		bolt->s.apos.trBase[YAW] = -bolt->s.apos.trBase[YAW];
	}

	vectoangles(dir, bolt->s.angles);
	VectorCopy(bolt->s.angles, bolt->s.apos.trBase);
	VectorSet(bolt->s.apos.trDelta, 300, 0, 0);
	bolt->s.apos.trTime = level.time;

	trap->LinkEntity((sharedEntity_t*)bolt);
	AddSoundEvent(NULL, bolt->r.currentOrigin, 128, AEL_MINOR, qtrue, qfalse);
	AddSightEvent(NULL, bolt->r.currentOrigin, 128, AEL_SUSPICIOUS, 10);
}

void BlowDetpacks(const gentity_t* ent)
{
	gentity_t* found = NULL;

	if (ent->client->ps.hasDetPackPlanted)
	{
		while ((found = G_Find(found, FOFS(classname), "detpack")) != NULL)
		{
			//loop through all ents and blow the crap out of them!
			if (found->parent == ent)
			{
				VectorCopy(found->r.currentOrigin, found->s.origin);
				found->think = DetPackBlow;
				found->nextthink = level.time + 100 + Q_flrand(0.0f, 1.0f) * 200;
				G_Sound(found, CHAN_BODY, G_SoundIndex("sound/weapons/detpack/warning.wav"));
				AddSoundEvent(NULL, found->r.currentOrigin, found->splashRadius * 2, AEL_DANGER, qfalse, qtrue);
				AddSightEvent(NULL, found->r.currentOrigin, found->splashRadius * 2, AEL_DISCOVERED, 100);
			}
		}
		ent->client->ps.hasDetPackPlanted = qfalse;
	}
}

void RemoveDetpacks(const gentity_t* ent)
{
	gentity_t* found = NULL;

	if (ent->client->ps.hasDetPackPlanted)
	{
		while ((found = G_Find(found, FOFS(classname), "detpack")) != NULL)
		{
			//loop through all ents and blow the crap out of them!
			if (found->parent == ent)
			{
				VectorCopy(found->r.currentOrigin, found->s.origin);
				found->think = G_FreeEntity;
				found->nextthink = level.time;
			}
		}
		ent->client->ps.hasDetPackPlanted = qfalse;
	}
}

static qboolean CheatsOn(void)
{
	if (!sv_cheats.integer)
	{
		return qfalse;
	}
	return qtrue;
}
void calcmuzzlePoint(const gentity_t* ent, const vec3_t in_forward, const vec3_t in_right, vec3_t muzzlePoint);

static void WP_DropDetPack(gentity_t* ent, const qboolean alt_fire)
{
	gentity_t* found = NULL;
	int trapcount = 0;

	// Early out if entity or client is invalid
	if (!ent || !ent->client)
	{
		Com_Printf(S_COLOR_RED "WP_DropDetPack: invalid ent or ent->client\n");
		return;
	}

	// static: too big for the stack, and BG_Alloc is never freed: asked for on every call, this ran the pool dry
	static int found_det_packs[MAX_GENTITIES];

	// Initialize all entries to ENTITYNUM_NONE
	for (int i = 0; i < MAX_GENTITIES; i++)
	{
		found_det_packs[i] = ENTITYNUM_NONE;
	}

	// Limit to 10 placed at any one time
	// See how many there are now
	while ((found = G_Find(found, FOFS(classname), "detpack")) != NULL)
	{
		if (found->parent != ent)
		{
			continue;
		}

		if (trapcount >= MAX_GENTITIES)
		{
			Com_Printf(S_COLOR_RED "WP_DropDetPack: trapcount exceeded MAX_GENTITIES\n");
			break;
		}

		found_det_packs[trapcount++] = found->s.number;
	}

	// Now remove first ones we find until there are only 9 left
	found = NULL;
	const int trapcount_org = trapcount;

	while (trapcount > 9)
	{
		int removeMe = -1;
		int lowestTimeStamp = level.time;

		for (int i = 0; i < trapcount_org; i++)
		{
			const int entNum = found_det_packs[i];

			if (entNum == ENTITYNUM_NONE)
			{
				continue;
			}

			if (entNum < 0 || entNum >= MAX_GENTITIES)
			{
				Com_Printf(S_COLOR_RED "WP_DropDetPack: invalid detpack entity index %d\n", entNum);
				found_det_packs[i] = ENTITYNUM_NONE;
				continue;
			}

			found = &g_entities[entNum];

			if (found->setTime < lowestTimeStamp)
			{
				removeMe = i;
				lowestTimeStamp = found->setTime;
			}
		}

		if (removeMe != -1)
		{
			const int entNum = found_det_packs[removeMe];

			if (entNum < 0 || entNum >= MAX_GENTITIES)
			{
				Com_Printf(S_COLOR_RED "WP_DropDetPack: removeMe index %d out of range\n", entNum);
				found_det_packs[removeMe] = ENTITYNUM_NONE;
				trapcount--;
				continue;
			}

			// Remove it... or blow it?
			if (!CheatsOn())
			{
				// Let them have unlimited if cheats are enabled
				G_FreeEntity(&g_entities[entNum]);
			}

			found_det_packs[removeMe] = ENTITYNUM_NONE;
			trapcount--;
		}
		else
		{
			// No valid detpack found to remove
			break;
		}
	}

	if (alt_fire == qtrue)
	{
		BlowDetpacks(ent);
	}
	else
	{
		AngleVectors(ent->client->ps.viewangles, forward, vright, up);

		calcmuzzlePoint(ent, forward, vright, muzzle);

		VectorNormalize(forward);
		VectorMA(muzzle, -4.0f, forward, muzzle);

		drop_charge(ent, muzzle, forward);

		ent->client->ps.hasDetPackPlanted = qtrue;
	}
}

// Missions, as SP: an NPC's shot goes where his aim leaves it, and the shove of the alt fire against it (2026-12-23)
static void WP_ConcussionNPCAim(const gentity_t* ent)
{
	vec3_t angs = { 0 };

	vectoangles(forward, angs);
	if (ent->NPC && WP_MissionNPCSpread(ent, angs, SPW_NPC_CONC_SPREAD + (6 - ent->NPC->currentAim) * 0.25f))
	{
		AngleVectors(angs, forward, vright, up);
	}
}

static void WP_FireConcussionAlt(gentity_t* ent)
{
	//a rail-gun-like beam
	const int traces = DISRUPTOR_ALT_TRACES;
	qboolean render_impact = qtrue;
	vec3_t start = { 0 };
	vec3_t dir = { 0 };
	trace_t tr = { 0 };
	qboolean hit_dodged = qfalse;
	vec3_t shot_mins = { 0 }, shot_maxs = { 0 };

	WP_ConcussionNPCAim(ent);

	//Shove us backwards for half a second
	VectorMA(ent->client->ps.velocity, -200, forward, ent->client->ps.velocity);
	ent->client->ps.groundEntityNum = ENTITYNUM_NONE;

	if (ent->client->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_HALF)
	{
		G_SetAnim(ent, NULL, SETANIM_BOTH, BOTH_H1_S1_TR, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	}
	else
	{
		G_SetAnim(ent, NULL, SETANIM_LEGS, BOTH_H1_S1_TR, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	}

	if (ent->client->ps.pm_flags & PMF_DUCKED)
	{
		//hunkered down
		ent->client->ps.pm_time = 100;
	}
	else
	{
		ent->client->ps.pm_time = 250;
	}

	VectorCopy(muzzle, start);
	WP_TraceSetStart(ent, start, vec3_origin, vec3_origin);

	int skip = ent->s.number;

	//Make it a little easier to hit guys at long range
	VectorSet(shot_mins, -1, -1, -1);
	VectorSet(shot_maxs, 1, 1, 1);

	for (int i = 0; i < traces; i++)
	{
		const float shot_range = 8192.0f;
		vec3_t end = { 0 };
		VectorMA(start, shot_range, forward, end);

		if (d_projectileGhoul2Collision.integer)
		{
			trap->Trace(&tr, start, shot_mins, shot_maxs, end, skip, MASK_SHOT, qfalse,
				G2TRFLAG_DOGHOULTRACE | G2TRFLAG_GETSURFINDEX | G2TRFLAG_HITCORPSES, g_g2TraceLod.integer);
		}
		else
		{
			trap->Trace(&tr, start, shot_mins, shot_maxs, end, skip, MASK_SHOT, qfalse, 0, 0);
		}

		gentity_t* traceEnt = &g_entities[tr.entityNum];

		if (d_projectileGhoul2Collision.integer && traceEnt->inuse && traceEnt->client)
		{
			//g2 collision checks -rww
			if (traceEnt->inuse && traceEnt->client && traceEnt->ghoul2)
			{
				//since we used G2TRFLAG_GETSURFINDEX, tr.surfaceFlags will actually contain the index of the surface on the ghoul2 model we collided with.
				traceEnt->client->g2LastSurfaceHit = tr.surfaceFlags;
				traceEnt->client->g2LastSurfaceTime = level.time;
			}

			if (traceEnt->ghoul2)
			{
				tr.surfaceFlags = 0; //clear the surface flags after, since we actually care about them in here.
			}
		}
		if (tr.surfaceFlags & SURF_NOIMPACT)
		{
			render_impact = qfalse;
		}

		if (tr.entityNum == ent->s.number)
		{
			VectorCopy(tr.endpos, start);
			skip = tr.entityNum;
#ifdef _DEBUG
			Com_Printf("BAD! Concussion gun shot somehow traced back and hit the owner!\n");
#endif
			continue;
		}

		if (tr.fraction >= 1.0f)
		{
			// draw the beam but don't do anything else
			break;
		}

		if (traceEnt)
		{
			if (traceEnt->client && WP_SaberMustDisruptorBlock(traceEnt, ent, qfalse, tr.endpos, -1, -1)
				&& !WP_DoingForcedAnimationForForcePowers(traceEnt))
			{
				G_MissileReflectEffect(traceEnt, tr.plane.normal);
				WP_ForcePowerDrain(&traceEnt->client->ps, FP_SABER_DEFENSE,
					WP_SaberBlockCost(traceEnt, ent, tr.endpos));
				hit_dodged = WP_SaberBlockBolt(traceEnt, tr.endpos, qtrue);
			}
			else if (traceEnt->client && wp_player_must_dodge(traceEnt, ent) && !
				WP_DoingForcedAnimationForForcePowers(traceEnt))
			{
				//players can block or dodge disruptor shots.
				if (traceEnt->r.svFlags & SVF_BOT)
				{
					WP_ForcePowerDrain(&traceEnt->client->ps, FP_SABER_DEFENSE, FATIGUE_DODGEINGBOT);
				}
				else
				{
					WP_ForcePowerDrain(&traceEnt->client->ps, FP_SABER_DEFENSE, FATIGUE_DODGEING);
				}
				if (d_combatinfo.integer || g_DebugSaberCombat.integer && !(traceEnt->r.svFlags & SVF_BOT))
				{
					Com_Printf(S_COLOR_ORANGE"should be dodging now\n");
				}

				//force player into a projective block move.
				if (!(traceEnt->NPC && jedi_npc_disruptor_dodge_evasion(traceEnt, ent, tr.endpos, -1))) jedi_disruptor_dodge_evasion(traceEnt, ent, tr.endpos, -1); // (NPCs: SP's NPC dodge, NPC_AI_Jedi.c)

				skip = tr.entityNum;
				VectorCopy(tr.endpos, start);
				continue;
			}
		}
		if (!hit_dodged)
		{
			if (render_impact)
			{
				if ((tr.entityNum < ENTITYNUM_WORLD && traceEnt->takedamage)
					|| (traceEnt->classname && !Q_stricmp(traceEnt->classname, "misc_model_breakable"))
					|| traceEnt->s.eType == ET_MOVER)
				{
					const int damage = G_IsMission() && ent->NPC // (Missions: SP's NPC damage, wp_concussion.cpp: any NPC)
						? WP_SPSkillDamage(CONC_ALT_NPC_DAMAGE_EASY, CONC_ALT_NPC_DAMAGE_MEDIUM, CONC_ALT_NPC_DAMAGE_HARD)
						: CONC_ALT_DAMAGE;
					if (traceEnt->client && LogAccuracyHit(traceEnt, ent))
					{
						//NOTE: hitting multiple ents can still get you over 100% accuracy
						ent->client->accuracy_hits++;
					}

					const qboolean no_knock_back = traceEnt->flags & FL_NO_KNOCKBACK;
					//will be set if they die, I want to know if it was on *before* they died
					if (traceEnt && traceEnt->client && traceEnt->client->NPC_class == CLASS_GALAKMECH)
					{
						//hehe
						G_Damage(traceEnt, ent, ent, forward, tr.endpos, 10, DAMAGE_NO_KNOCKBACK | DAMAGE_NO_HIT_LOC,
							MOD_CONC_ALT);
						break;
					}
					G_Damage(traceEnt, ent, ent, forward, tr.endpos, damage, DAMAGE_NO_KNOCKBACK | DAMAGE_NO_HIT_LOC,
						MOD_CONC_ALT);

					//do knockback and knockdown manually
					if (traceEnt->client)
					{
						//only if we hit a client
						vec3_t push_dir = { 0 };
						VectorCopy(forward, push_dir);
						if (push_dir[2] < 0.2f)
						{
							push_dir[2] = 0.2f;
						} //hmm, re-normalize?  nah...

						// The same as SP (wp_concussion.cpp): throw, then the SP knockdown and getup.
						if (!no_knock_back)
						{
							//knock-backable
							G_Throw(traceEnt, push_dir, 200);
							if (traceEnt->client->NPC_class == CLASS_ROCKETTROOPER)
							{
								traceEnt->client->ps.pm_time = Q_irand(1500, 3000);
							}
						}
						if (traceEnt->health > 0)
						{
							//alive
							if (BG_AnimSetIsHumanoid(traceEnt->localAnimIndex) && BG_KnockDownable(&traceEnt->client->ps))
							{
								//knock-downable (humanoids)
								traceEnt->client->ps.otherKiller = ent->s.number;
								traceEnt->client->ps.otherKillerTime = level.time + 5000;
								traceEnt->client->ps.otherKillerDebounceTime = level.time + 100;
								traceEnt->client->otherKillerMOD = MOD_UNKNOWN;
								traceEnt->client->otherKillerVehWeapon = 0;
								traceEnt->client->otherKillerWeaponType = WP_NONE;

								G_Knockdown(traceEnt, ent, push_dir, 400, qtrue);
							}
						}
					}

					if (traceEnt->s.eType == ET_MOVER)
					{
						//stop the traces on any mover
						break;
					}
				}
				else
				{
					break;
					// hit solid, but doesn't take damage, so stop the shot...we _could_ allow it to shoot through walls, might be cool?
				}
			}
			else // not rendering impact, must be a skybox or other similar thing?
			{
				break; // don't try anymore traces
			}
		}
		// Get ready for an attempt to trace through another person
		//VectorCopy( tr.endpos, muzzle2 );
		VectorCopy(tr.endpos, start);
		skip = tr.entityNum;
		hit_dodged = qfalse;
	}

	// now go along the trail and make sight events
	VectorSubtract(tr.endpos, muzzle, dir);
	if (render_impact && tr.fraction < 1.0f && tr.entityNum >= MAX_CLIENTS)
	{
		G_ThingShot(&g_entities[tr.entityNum], tr.endpos, tr.plane.normal, forward, (float)CONC_ALT_DAMAGE);
	}

	//let's pack all this junk into a single tempent, and send it off.
	gentity_t* tent = G_TempEntity(tr.endpos, EV_CONC_ALT_IMPACT);
	tent->s.eventParm = DirToByte(tr.plane.normal);
	tent->s.owner = ent->s.number;
	VectorCopy(dir, tent->s.angles);
	VectorCopy(muzzle, tent->s.origin2);
	VectorCopy(forward, tent->s.angles2);

#if 0 //yuck
	//FIXME: if shoot *really* close to someone, the alert could be way out of their FOV
	for (dist = 0; dist < shotDist; dist += 64)
	{
		//FIXME: on a really long shot, this could make a LOT of alerts in one frame...
		VectorMA(muzzle, dist, dir, spot);
		AddSightEvent(ent, spot, 256, AEL_DISCOVERED, 50);
		//FIXME: creates *way* too many effects, make it one effect somehow?
		G_PlayEffectID(G_EffectIndex("concussion/alt_ring"), spot, actualAngles);
	}
	//FIXME: spawn a temp ent that continuously spawns sight alerts here?  And 1 sound alert to draw their attention?
	VectorMA(start, shotDist - 4, forward, spot);
	AddSightEvent(ent, spot, 256, AEL_DISCOVERED, 50);

	G_PlayEffectID(G_EffectIndex("concussion/altmuzzle_flash"), muzzle, forward);
#endif
}

static void WP_FireConcussion(gentity_t* ent)
{
	//a fast rocket-like projectile
	vec3_t start = { 0 };
	const int damage = WP_MissionNPCShot(ent) // (Missions: SP's NPC damage, wp_concussion.cpp)
		? WP_SPSkillDamage(CONC_NPC_DAMAGE_EASY, CONC_NPC_DAMAGE_NORMAL, CONC_NPC_DAMAGE_HARD)
		: CONC_DAMAGE;
	const float vel = WP_SPA(ent, CONC_VELOCITY, SPW_CONC_VEL);

	WP_ConcussionNPCAim(ent);

	VectorCopy(muzzle, start);
	WP_TraceSetStart(ent, start, vec3_origin, vec3_origin);
	//make sure our start point isn't on the other side of a wall

	gentity_t* missile = CreateMissile(start, forward, vel, 10000, ent, qfalse);

	missile->classname = "conc_proj";
	missile->s.weapon = WP_CONCUSSION;
	missile->mass = 10;

	// Make it easier to hit things
	VectorSet(missile->r.maxs, ROCKET_SIZE, ROCKET_SIZE, ROCKET_SIZE);
	VectorScale(missile->r.maxs, -1, missile->r.mins);

	missile->damage = damage;
	missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK;

	missile->methodOfDeath = MOD_CONC;
	missile->splashMethodOfDeath = MOD_CONC;

	missile->clipmask = MASK_SHOT;
	missile->splashDamage = CONC_SPLASH_DAMAGE;
	missile->splashRadius = CONC_SPLASH_RADIUS;

	// we don't want it to ever bounce
	missile->bounceCount = 0;
}

//---------------------------------------------------------
// FireStunBaton
//---------------------------------------------------------
void WP_FireStunBaton(gentity_t* ent, const qboolean alt_fire)
{
	if (alt_fire)
	{
		//
	}
	else
	{
		trace_t tr = { 0 };
		vec3_t mins = { 0 }, maxs = { 0 }, end = { 0 };
		vec3_t muzzle_stun = { 0 };

		if (!ent->client)
		{
			VectorCopy(ent->r.currentOrigin, muzzle_stun);
			muzzle_stun[2] += 8;
		}
		else
		{
			VectorCopy(ent->client->ps.origin, muzzle_stun);
			muzzle_stun[2] += ent->client->ps.viewheight - 6;
		}

		VectorMA(muzzle_stun, 20.0f, forward, muzzle_stun);
		VectorMA(muzzle_stun, 4.0f, vright, muzzle_stun);

		VectorMA(muzzle_stun, STUN_BATON_RANGE, forward, end);

		VectorSet(maxs, 6, 6, 6);
		VectorScale(maxs, -1, mins);

		trap->Trace(&tr, muzzle_stun, mins, maxs, end, ent->s.number, MASK_SHOT, qfalse, 0, 0);

		if (tr.entityNum >= ENTITYNUM_WORLD)
		{
			return;
		}

		gentity_t* tr_ent = &g_entities[tr.entityNum];

		if (tr_ent && tr_ent->takedamage && tr_ent->client)
		{
			//see if either party is involved in a duel
			if (tr_ent->client->ps.duelInProgress &&
				tr_ent->client->ps.duelIndex != ent->s.number)
			{
				return;
			}

			if (ent->client &&
				ent->client->ps.duelInProgress &&
				ent->client->ps.duelIndex != tr_ent->s.number)
			{
				return;
			}
		}

		if (tr_ent && tr_ent->takedamage)
		{
			G_PlayEffect(EFFECT_STUNHIT, tr.endpos, tr.plane.normal);

			G_Sound(tr_ent, CHAN_WEAPON, G_SoundIndex(va("sound/weapons/melee/punch%d", Q_irand(1, 4))));
			G_Damage(tr_ent, ent, ent, forward, tr.endpos, WP_SPA(ent, STUN_BATON_DAMAGE, SPW_STUN_BATON_DAMAGE), DAMAGE_NO_KNOCKBACK | DAMAGE_HALF_ABSORB,
				MOD_STUN_BATON);

			if (tr_ent->client)
			{
				//if it's a player then use the shock effect
				if (tr_ent->client->NPC_class == CLASS_VEHICLE)
				{
					//not on vehicles
					if (!tr_ent->m_pVehicle
						|| tr_ent->m_pVehicle->m_pVehicleInfo->type == VH_ANIMAL
						|| tr_ent->m_pVehicle->m_pVehicleInfo->type == VH_FLIER)
					{
						//can zap animals
						tr_ent->client->ps.electrifyTime = level.time + Q_irand(3000, 4000);
					}
				}
				else
				{
					tr_ent->client->ps.electrifyTime = level.time + 700;
				}
			}
		}
	}
}

//---------------------------------------------------------
// FireMelee
//---------------------------------------------------------
//-----------------------------------------------------------------------------
// WP_FireMelee
//
// Performs a short-range melee punch/strike:
// - Uses current torso anim to decide which arm is used and checks broken limbs.
// - Builds a small swept box in front of the attacker.
// - Traces for a hit and applies damage with class/anim-based modifiers.
// - Keeps original behaviour, but fixes precedence bugs and adds safety.
//-----------------------------------------------------------------------------
static void WP_FireMelee(gentity_t* ent, qboolean alt_fire)
{
	trace_t tr = { 0 };
	vec3_t  mins = { 0 };
	vec3_t  maxs = { 0 };
	vec3_t  end = { 0 };
	vec3_t  muzzle_punch = { 0 };

	qboolean hasClient = qfalse;
	qboolean usingRightArmAnim = qfalse;
	qboolean rightArmBroken = qfalse;
	qboolean leftArmBroken = qfalse;

	(void)alt_fire; // unused, keep signature

	if (ent == NULL)
	{
		trap->Print("WP_FireMelee: ent is NULL\n");
		return;
	}

	hasClient = (ent->client != NULL ? qtrue : qfalse);

	// Determine which arm is used based on torso anim
	if (hasClient == qtrue)
	{
		int torsoAnim = ent->client->ps.torsoAnim;

		if (torsoAnim == BOTH_MELEE2 ||
			torsoAnim == BOTH_MELEE4 ||
			torsoAnim == BOTH_MELEEUP ||
			torsoAnim == BOTH_WOOKIE_SLAP)
		{
			usingRightArmAnim = qtrue;
		}
		else
		{
			usingRightArmAnim = qfalse;
		}
	}
	else
	{
		usingRightArmAnim = qfalse;
	}

	// Broken limb checks
	if (hasClient == qtrue)
	{
		rightArmBroken = ((ent->client->ps.brokenLimbs & (1 << BROKENLIMB_RARM)) != 0 ? qtrue : qfalse);
		leftArmBroken = ((ent->client->ps.brokenLimbs & (1 << BROKENLIMB_LARM)) != 0 ? qtrue : qfalse);

		if (usingRightArmAnim == qtrue && rightArmBroken == qtrue)
		{
			return;
		}
		if (usingRightArmAnim == qfalse && leftArmBroken == qtrue)
		{
			return;
		}
	}

	// Build muzzle position
	if (hasClient == qfalse)
	{
		VectorCopy(ent->r.currentOrigin, muzzle_punch);
		muzzle_punch[2] += 8.0f;
	}
	else
	{
		VectorCopy(ent->client->ps.origin, muzzle_punch);
		muzzle_punch[2] += ent->client->ps.viewheight - 6.0f;
	}

	// SJE: creature players (wampa, rancor, howler, mine monster) reach from the edge of their own (SP sized) bbox, with
	// a claw / jaw sized box, so a rancor does not swing inside its own body
	const int creatureAnim = hasClient && ent->s.number < MAX_CLIENTS && level.gametype != GT_SIEGE
		? BG_ClassCreatureAttackAnim(ent->client->pers.botclass, WP_MELEE, qfalse) : -1;

	if (creatureAnim != -1)
	{
		// (rancor: 70% of the SP reach, as its 70% size - owner decision 2026-10-11)
		const float reach = ent->client->pers.botclass == BCLASS_RANCOR ? 45.0f :
			ent->client->pers.botclass == BCLASS_WAMPA ? 48.0f : 24.0f;
		const float box = ent->client->pers.botclass == BCLASS_RANCOR ? 17.0f :
			ent->client->pers.botclass == BCLASS_WAMPA ? 16.0f : 8.0f;

		VectorMA(muzzle_punch, ent->r.maxs[0], forward, muzzle_punch);
		VectorMA(muzzle_punch, reach, forward, end);
		VectorSet(maxs, box, box, box);
		VectorScale(maxs, -1.0f, mins);
	}
	else
	{
		// Slight forward/right offset from the body
		VectorMA(muzzle_punch, 20.0f, forward, muzzle_punch);
		VectorMA(muzzle_punch, 4.0f, vright, muzzle_punch);

		// End point of the melee trace
		VectorMA(muzzle_punch, MELEE_RANGE, forward, end);

		// Small box around the punch path
		VectorSet(maxs, 6.0f, 6.0f, 6.0f);
		VectorScale(maxs, -1.0f, mins);
	}

	trap->Trace(&tr,
		muzzle_punch,
		mins,
		maxs,
		end,
		ent->s.number,
		MASK_SHOT,
		qfalse,
		0,
		0);

	if (tr.entityNum != ENTITYNUM_NONE)
	{
		gentity_t* tr_ent = &g_entities[tr.entityNum];

		// Play punch sound on attacker
		G_Sound(ent,
			CHAN_AUTO,
			G_SoundIndex(va("sound/weapons/melee/punch%d", Q_irand(1, 4))));

		if (tr_ent->takedamage == qtrue && tr_ent->client != NULL)
		{
			// Special duel checks
			if (tr_ent->client->ps.duelInProgress == qtrue &&
				tr_ent->client->ps.duelIndex != ent->s.number)
			{
				return;
			}

			if (hasClient == qtrue &&
				ent->client->ps.duelInProgress == qtrue &&
				ent->client->ps.duelIndex != tr_ent->s.number)
			{
				return;
			}
		}

		if (tr_ent->takedamage == qtrue)
		{
			int dmg = MELEE_SWING1_DAMAGE;

			if (hasClient == qtrue)
			{
				// Base second-swing bonus
				if (ent->client->ps.torsoAnim == BOTH_MELEE2)
				{
					dmg = MELEE_SWING2_DAMAGE;
				}

				// Class-based bonuses
				if (ent->client->pers.botclass == BCLASS_GRAN)
				{
					dmg = MELEE_SWING_EXTRA_DAMAGE;
				}
				if (ent->client->pers.botclass == BCLASS_CHEWIE ||
					ent->client->pers.botclass == BCLASS_WOOKIE ||
					ent->client->pers.botclass == BCLASS_WOOKIEMELEE)
				{
					dmg = MELEE_SWING_WOOKIE_DAMAGE;
				}
				if (ent->client->pers.botclass == BCLASS_SBD)
				{
					dmg = MELEE_SWING_EXTRA_DAMAGE;
				}
				if (ent->client->ps.torsoAnim == BOTH_WOOKIE_SLAP)
				{
					dmg = MELEE_SWING_WOOKIE_DAMAGE;
				}
				if (ent->client->ps.torsoAnim == BOTH_MELEEUP)
				{
					dmg = MELEE_SWING_EXTRA_DAMAGE;
				}
				if (creatureAnim != -1)
				{
					// SJE: the damage the SP AI does with these attacks (AI_Wampa Wampa_Slash, AI_Rancor swing / bite,
					// AI_Howler (several small hits per attack there, one hit here), AI_MineMonster)
					const int anim = ent->client->ps.torsoAnim;

					switch (ent->client->pers.botclass)
					{
					case BCLASS_WAMPA:
						dmg = (anim == BOTH_ATTACK3 || anim == BOTH_ATTACK3_BDROID) ? Q_irand(10, 15) : Q_irand(20, 30);
						break;
					case BCLASS_RANCOR:
						dmg = anim == BOTH_MELEE2 ? Q_irand(35, 50) : Q_irand(40, 55);
						break;
					case BCLASS_HOWLER:
						dmg = 8;
						break;
					case BCLASS_MINEMONSTER:
						dmg = (anim == BOTH_ATTACK2 || anim == BOTH_ATTACK2_CLO || anim == BOTH_ATTACK2_JANGO) ? 10 : 5;
						break;
					default:
						break;
					}
				}
			}

			// Heavy melee doubles damage
			if (G_HeavyMelee(ent) == qtrue)
			{
				dmg *= 2;
			}

			G_Damage(tr_ent,
				ent,
				ent,
				forward,
				tr.endpos,
				dmg,
				DAMAGE_NO_ARMOR,
				MOD_MELEE);
		}
	}
}

////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////

/*
======================================================================

GRAPPLING HOOK

======================================================================
*/
extern gentity_t* fire_grapple(gentity_t* self, vec3_t start, vec3_t dir);
extern gentity_t* fire_stun(gentity_t* self, vec3_t start, vec3_t dir);
#endif

/*
===============
LogAccuracyHit
===============
*/
qboolean LogAccuracyHit(const gentity_t* target, const gentity_t* attacker)
{
	if (!target->takedamage)
	{
		return qfalse;
	}

	if (target == attacker)
	{
		return qfalse;
	}

	if (!target->client)
	{
		return qfalse;
	}

#ifndef SP_GAME
	if (!attacker)
	{
		return qfalse;
	}
#endif

	if (!attacker->client)
	{
		return qfalse;
	}

	if (target->client->ps.stats[STAT_HEALTH] <= 0)
	{
		return qfalse;
	}

	if (OnSameTeam(target, attacker))
	{
		return qfalse;
	}

	return qtrue;
}

#ifdef SP_GAME
static void calcmuzzlePoint2(const gentity_t* const ent, vec3_t muzzlePoint, const float lead_in)
{
	if (!lead_in)
	{
		//Not players or melee
		if (ent->client)
		{
			if (ent->client->renderInfo.mPCalcTime >= level.time - FRAMETIME * 2)
			{
				//Our muzz point was calced no more than 2 frames ago
				VectorCopy(ent->client->renderInfo.muzzlePointOld, muzzlePoint);
			}
		}
	}
}

//---------------------------------------------------------
void calcmuzzlePoint(gentity_t* const ent, vec3_t forward_vec, vec3_t muzzlePoint, const float lead_in)
{
	// SAFETY FIX: ent or ent->client may be NULL in edge cases (bad spawns, script errors)
	if (ent == NULL || ent->client == NULL)
	{
		Com_Printf(S_COLOR_YELLOW "calcmuzzlePoint: NULL ent or ent->client\n");
		if (ent)
		{
			VectorCopy(ent->currentOrigin, muzzlePoint);
		}
		else
		{
			muzzlePoint[0] = muzzlePoint[1] = muzzlePoint[2] = 0.0f;
		}
		return;
	}

	vec3_t org = {};
	mdxaBone_t boltMatrix = {};

	if (!lead_in)
	{
		if (ent->client)
		{
			if (ent->client->renderInfo.mPCalcTime >= level.time - FRAMETIME * 2)
			{
				VectorCopy(ent->client->renderInfo.muzzlePoint, muzzlePoint);
				return;
			}
		}
	}

	VectorCopy(ent->currentOrigin, muzzlePoint);

	switch (ent->s.weapon)
	{
	case WP_BRYAR_PISTOL:
	case WP_BLASTER_PISTOL:
	case WP_SBD_PISTOL:
		ViewHeightFix(ent);
		muzzlePoint[2] += ent->client->ps.viewheight;
		muzzlePoint[2] -= 16;
		VectorMA(muzzlePoint, 28, forward_vec, muzzlePoint);
		VectorMA(muzzlePoint, 6, vright_vec, muzzlePoint);
		break;

	case WP_DROIDEKA:
		ViewHeightFix(ent);
		muzzlePoint[2] += ent->client->ps.viewheight;
		muzzlePoint[2] -= 1;
		if (ent->s.number == 0)
			VectorMA(muzzlePoint, 12, forward_vec, muzzlePoint);
		else
			VectorMA(muzzlePoint, 2, forward_vec, muzzlePoint);
		VectorMA(muzzlePoint, 1, vright_vec, muzzlePoint);
		break;

	case WP_ROCKET_LAUNCHER:
	case WP_CONCUSSION:
	case WP_THERMAL:
		ViewHeightFix(ent);
		muzzlePoint[2] += ent->client->ps.viewheight;
		muzzlePoint[2] -= 2;
		break;

	case WP_BLASTER:
	case WP_Z6_ROTARY_CANNON: // as MovieDuels (rifle muzzle height)
		ViewHeightFix(ent);
		muzzlePoint[2] += ent->client->ps.viewheight;
		muzzlePoint[2] -= 1;
		if (ent->s.number == 0)
			VectorMA(muzzlePoint, 12, forward_vec, muzzlePoint);
		else
			VectorMA(muzzlePoint, 2, forward_vec, muzzlePoint);
		VectorMA(muzzlePoint, 1, vright_vec, muzzlePoint);
		break;

	case WP_WRIST_BLASTER:
		ViewHeightFix(ent);
		muzzlePoint[2] += ent->client->ps.viewheight;
		muzzlePoint[2] -= 1;
		if (ent->s.number == 0)
			VectorMA(muzzlePoint, 12, forward_vec, muzzlePoint);
		else
			VectorMA(muzzlePoint, 2, forward_vec, muzzlePoint);
		VectorMA(muzzlePoint, 1, vright_vec, muzzlePoint);
		break;

	case WP_SABER:
		if (ent->NPC != NULL &&
			((ent->client->ps.torsoAnim == TORSO_WEAPONREADY2 || ent->client->ps.torsoAnim == TORSO_WEAPONREADY2_CLO || ent->client->ps.torsoAnim == TORSO_WEAPONREADY2_JANGO) ||
				(ent->client->ps.torsoAnim == BOTH_ATTACK2 || ent->client->ps.torsoAnim == BOTH_ATTACK2_CLO || ent->client->ps.torsoAnim == BOTH_ATTACK2_JANGO)))
		{
			ViewHeightFix(ent);
			muzzlePoint[2] += ent->client->ps.viewheight;
		}
		else
		{
			muzzlePoint[2] += 16;
		}
		VectorMA(muzzlePoint, 8, forward_vec, muzzlePoint);
		VectorMA(muzzlePoint, 16, vright_vec, muzzlePoint);
		break;

	case WP_BOT_LASER:
		muzzlePoint[2] -= 16;
		break;

	case WP_ATST_MAIN:
		if (ent->count > 0)
		{
			ent->count = 0;
			gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel,
				ent->handLBolt,
				&boltMatrix, ent->s.angles, ent->s.origin,
				cg.time ? cg.time : level.time,
				NULL, ent->s.modelScale);
		}
		else
		{
			ent->count = 1;
			gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel,
				ent->handRBolt,
				&boltMatrix, ent->s.angles, ent->s.origin,
				cg.time ? cg.time : level.time,
				NULL, ent->s.modelScale);
		}

		gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, org);
		VectorCopy(org, muzzlePoint);
		break;

	default:
		break;
	}

	AddLeanOfs(ent, muzzlePoint);
}

// Muzzle point table...
vec3_t WP_muzzlePoint[WP_NUM_WEAPONS] =
{
	//	Fwd,	right,	up.
	{ 0, 0, 0 }, // WP_NONE,
	{ 8, 16, 0 }, // WP_SABER,
	{ 12, 6, -6 }, // WP_BLASTER_PISTOL,
	{ 12, 6, -6 }, // WP_BLASTER,
	{ 12, 6, -6 }, // WP_DISRUPTOR,
	{ 12, 2, -6 }, // WP_BOWCASTER,
	{ 12, 4.5, -6 }, // WP_REPEATER,
	{ 12, 6, -6 }, // WP_DEMP2,
	{ 12, 6, -6 }, // WP_FLECHETTE,
	{ 12, 8, -4 }, // WP_ROCKET_LAUNCHER,
	{ 12, 0, -4 }, // WP_THERMAL,
	{ 12, 0, -10 }, // WP_TRIP_MINE,
	{ 12, 0, -4 }, // WP_DET_PACK,
	{ 12, 8, -4 }, // WP_CONCUSSION,
	{ 0, 8, 0 }, // WP_MELEE,
	{ 0, 0, 0 }, // WP_ATST_MAIN,
	{ 0, 0, 0 }, // WP_ATST_SIDE,
	{ 0, 8, 0 }, // WP_STUN_BATON,
	{ 12, 6, -6 }, // WP_BRYAR_PISTOL,
	{ 12, 6, -6 }, // WP_SBD_PISTOL,
	{ 12, 6, -6 }, // WP_WRIST_BLASTER,
	{ 12, 6, -6 }, // WP_DROIDEKA,
};

static void WP_RocketLock(const gentity_t* ent, const float lockDist)
{
	// Not really a charge weapon, but we still want to delay fire until the button comes up so that we can
	//	implement our alt-fire locking stuff
	vec3_t ang = {};
	trace_t tr;

	vec3_t muzzleOffPoint = {}, muzzlePoint = {}, forward_vec = {}, right = {}, up = {};

	AngleVectors(ent->client->ps.viewangles, forward_vec, right, up);

	AngleVectors(ent->client->ps.viewangles, ang, nullptr, nullptr);

	VectorCopy(ent->client->ps.origin, muzzlePoint);
	VectorCopy(WP_muzzlePoint[WP_ROCKET_LAUNCHER], muzzleOffPoint);

	VectorMA(muzzlePoint, muzzleOffPoint[0], forward_vec, muzzlePoint);
	VectorMA(muzzlePoint, muzzleOffPoint[1], right, muzzlePoint);
	muzzlePoint[2] += ent->client->ps.viewheight + muzzleOffPoint[2];

	ang[0] = muzzlePoint[0] + ang[0] * lockDist;
	ang[1] = muzzlePoint[1] + ang[1] * lockDist;
	ang[2] = muzzlePoint[2] + ang[2] * lockDist;

	gi.trace(&tr, muzzlePoint, nullptr, nullptr, ang, ent->client->ps.clientNum, MASK_PLAYERSOLID,
		static_cast<EG2_Collision>(0), 0);

	if (tr.fraction != 1 && tr.entityNum < ENTITYNUM_NONE && tr.entityNum != ent->client->ps.clientNum)
	{
		const gentity_t* bgEnt = &g_entities[tr.entityNum];
		if (bgEnt && bgEnt->s.powerups & PW_CLOAKED)
		{
			ent->client->rocketLockIndex = ENTITYNUM_NONE;
			ent->client->rocketLockTime = 0;
		}
		else if (bgEnt && bgEnt->s.eType == ET_PLAYER)
		{
			if (ent->client->rocketLockIndex == ENTITYNUM_NONE)
			{
				ent->client->rocketLockIndex = tr.entityNum;
				ent->client->rocketLockTime = level.time;
			}
			else if (ent->client->rocketLockIndex != tr.entityNum && ent->client->rocketTargetTime < level.time)
			{
				ent->client->rocketLockIndex = tr.entityNum;
				ent->client->rocketLockTime = level.time;
			}
			else if (ent->client->rocketLockIndex == tr.entityNum)
			{
				if (ent->client->rocketLockTime == -1)
				{
					ent->client->rocketLockTime = ent->client->rocketLastValidTime;
				}
			}

			if (ent->client->rocketLockIndex == tr.entityNum)
			{
				ent->client->rocketTargetTime = level.time + 500;
			}
		}
	}
	else if (ent->client->rocketTargetTime < level.time)
	{
		ent->client->rocketLockIndex = ENTITYNUM_NONE;
		ent->client->rocketLockTime = 0;
	}
	else
	{
		if (ent->client->rocketLockTime != -1)
		{
			ent->client->rocketLastValidTime = ent->client->rocketLockTime;
		}
		ent->client->rocketLockTime = -1;
	}
}

constexpr auto VEH_HOMING_MISSILE_THINK_TIME = 100;

//(not static: the turrets of a ship fire through it too, g_vehicleTurret.cpp)
void WP_FireVehicleWeapon(gentity_t* ent, vec3_t start, vec3_t dir, const vehWeaponInfo_t* vehWeapon,
	const qboolean is_turret_weap)
{
	if (!vehWeapon)
	{
		//invalid vehicle weapon
		return;
#else
/*
===============
calcmuzzlePoint

set muzzle location relative to pivoting eye
rwwFIXMEFIXME: Since ghoul2 models are on server and properly updated now,
it may be reasonable to base muzzle point off actual weapon bolt point.
The down side would be that it does not necessarily look alright from a
first person perspective.
===============
*/
void calcmuzzlePoint(const gentity_t* ent, const vec3_t in_forward, const vec3_t in_right,
	vec3_t muzzlePoint)
{
	vec3_t muzzle_off_point = { 0 };

	const int weapontype = ent->s.weapon;
	VectorCopy(ent->s.pos.trBase, muzzlePoint);

	VectorCopy(WP_muzzlePoint[weapontype], muzzle_off_point);

	if (weapontype > WP_NONE && weapontype < WP_NUM_WEAPONS)
	{
		// Use the table to generate the muzzlePoint;
		{
			// Crouching.  Use the add-to-Z method to adjust vertically.
			VectorMA(muzzlePoint, muzzle_off_point[0], in_forward, muzzlePoint);
			VectorMA(muzzlePoint, muzzle_off_point[1], in_right, muzzlePoint);
			muzzlePoint[2] += ent->client->ps.viewheight + muzzle_off_point[2];
		}
	}

	// snap to integer coordinates for more efficient network bandwidth usage
	SnapVector(muzzlePoint);
}

static void calcmuzzlePoint2(const gentity_t* ent, vec3_t forward, vec3_t right, vec3_t muzzlePoint)
{
	vec3_t muzzle_off_point = { 0 };

	const int weapontype = ent->s.weapon;
	VectorCopy(ent->s.pos.trBase, muzzlePoint);

	VectorCopy(WP_muzzlePoint2[weapontype], muzzle_off_point);

	if (weapontype > WP_NONE && weapontype < WP_NUM_WEAPONS)
	{
		// Use the table to generate the muzzlePoint;
		{
			// Crouching.  Use the add-to-Z method to adjust vertically.
			VectorMA(muzzlePoint, muzzle_off_point[0], forward, muzzlePoint);
			VectorMA(muzzlePoint, muzzle_off_point[1], right, muzzlePoint);
			muzzlePoint[2] += ent->client->ps.viewheight + muzzle_off_point[2];
		}
	}

	// snap to integer coordinates for more efficient network bandwidth usage
	SnapVector(muzzlePoint);
}

/*
===============
Muzzle at the gun (2026-10-31, DH: in MP the shots came from behind the player, not from the gun)

SP fires the player's and the NPCs' shots from the gun's own "*flash" tag (renderInfo.muzzlePoint, from the cgame).
MP worked the muzzle out from the eyes (calcmuzzlePoint: view height plus a small offset per weapon), so in third
person the shots came out of the head, behind and above the gun. The server has every client's ghoul2 model and keeps
its anims in step (WP_SaberPositionUpdate, which also sets renderInfo's hand bolts), so here the muzzle is the gun's
"*flash" tag where the cgame draws it: the weapon's world model (bg_itemlist world_model, the model CG_InitG2Weapons
bolts to "*r_hand", and to "*l_hand" for the second gun) on the hand bolt. Where the tag is on the gun is read once
per weapon from its model, which is then freed again.
The shot then aims from the gun at what the eyes look at (the crosshair), so it still goes where it did.
Not for melee, the saber, thrown / placed explosives, the droideka (its own arm tables), emplaced guns, turrets and
vehicles; a model without hand bolts, or a gun behind a wall from the eyes, keeps the eye muzzle.
g_muzzleFromWeapon 0 = the old eye muzzle.
===============
*/
static qboolean weaponFlashTried[WP_NUM_WEAPONS];
static qboolean weaponFlashValid[WP_NUM_WEAPONS];
static vec3_t weaponFlashOffset[WP_NUM_WEAPONS]; // the "*flash" tag in the weapon model's own space

static qboolean G_WeaponFlashOffset(const int weapon, vec3_t offset)
{
	if (weapon <= WP_NONE || weapon >= WP_NUM_WEAPONS)
	{
		return qfalse;
	}

	if (!weaponFlashTried[weapon])
	{
		const gitem_t* item = BG_FindItemForWeapon((weapon_t)weapon);
		void* g2 = NULL;

		weaponFlashTried[weapon] = qtrue;

		if (item && item->world_model[0] && item->world_model[0][0])
		{
			// the Z-6 in the hand is its model with the barrel bone (CG_InitG2Weapons)
			const char* model = weapon == WP_Z6_ROTARY_CANNON ? "models/weapons2/z6_rotary/model.glm" : item->world_model[0];
			trap->G2API_InitGhoul2Model(&g2, model, 0, 0, 0, 0, 0);
		}
		if (g2)
		{
			const int bolt = trap->G2API_AddBolt(g2, 0, "*flash");

			if (bolt >= 0)
			{
				mdxaBone_t tag = { 0 };
				vec3_t default_scale = { 0.0f, 0.0f, 0.0f };

				if (trap->G2API_GetBoltMatrix(g2, 0, bolt, &tag, vec3_origin, vec3_origin, level.time, NULL, default_scale))
				{
					weaponFlashOffset[weapon][0] = tag.matrix[0][3];
					weaponFlashOffset[weapon][1] = tag.matrix[1][3];
					weaponFlashOffset[weapon][2] = tag.matrix[2][3];
					weaponFlashValid[weapon] = qtrue;
				}
			}
			trap->G2API_CleanGhoul2Models(&g2);
		}
	}

	if (!weaponFlashValid[weapon])
	{
		return qfalse;
	}
	VectorCopy(weaponFlashOffset[weapon], offset);
	return qtrue;
}

static qboolean G_UseWeaponMuzzle(const gentity_t* ent)
{
	if (!g_muzzleFromWeapon.integer || !ent->client || !ent->ghoul2
		|| ent->client->ps.emplacedIndex || ent->client->ps.m_iVehicleNum)
	{
		return qfalse;
	}

	switch (ent->s.weapon)
	{
	case WP_NONE:
	case WP_STUN_BATON:
	case WP_MELEE:
	case WP_SABER:
	case WP_THERMAL:
	case WP_TRIP_MINE:
	case WP_DET_PACK:
	case WP_DROIDEKA:
	case WP_TUSKEN_STAFF:
	case WP_EMPLACED_GUN:
	case WP_TURRET:
		return qfalse;
	default:
		return qtrue;
	}
}

// the gun's "*flash" tag in the right hand (left: the second gun, in the left hand); qfalse keeps the eye muzzle
static qboolean G_WeaponMuzzle(const gentity_t* ent, const qboolean left, vec3_t muzzlePoint)
{
	const renderInfo_t* ri = &ent->client->renderInfo;
	const int bolt = left ? ri->handLBolt : ri->handRBolt;
	mdxaBone_t hand = { 0 };
	vec3_t angles = { 0 }, offset = { 0 }, point = { 0 }, eye = { 0 };
	trace_t tr = { 0 };

	if (ri->lastG2 != ent->ghoul2 || bolt < 0)
	{
		return qfalse; // no hand bolts (a skeleton that isn't humanoid), or not set up for this model yet
	}

	// as the server's saber and hand positions (WP_SaberPositionUpdate)
	VectorSet(angles, 0.0f, ent->client->ps.viewangles[YAW], 0.0f);
	if (!trap->G2API_GetBoltMatrix(ent->ghoul2, 0, bolt, &hand, angles, ent->client->ps.origin, level.time, NULL,
		(float*)ent->modelScale))
	{
		return qfalse;
	}

	if (!G_WeaponFlashOffset(ent->s.weapon, offset))
	{
		VectorClear(offset); // no "*flash" tag on the gun: the hand
	}
	else if (ent->modelScale[0] > 0.0f)
	{
		VectorScale(offset, ent->modelScale[0], offset); // the gun is scaled with the model
	}
	for (int i = 0; i < 3; i++)
	{
		point[i] = hand.matrix[i][3] + hand.matrix[i][0] * offset[0] + hand.matrix[i][1] * offset[1]
			+ hand.matrix[i][2] * offset[2];
	}

	// not through a wall (or someone) that is between the eyes and the gun
	VectorCopy(ent->client->ps.origin, eye);
	eye[2] += ent->client->ps.viewheight;
	trap->Trace(&tr, eye, NULL, NULL, point, ent->s.number, MASK_SHOT, qfalse, 0, 0);
	if (tr.startsolid || tr.allsolid || tr.fraction < 1.0f)
	{
		return qfalse;
	}

	VectorCopy(point, muzzlePoint);
	SnapVector(muzzlePoint);
	return qtrue;
}

// ---------------------------------------------------------------------------------------------------------------
// g_aimConverge (2026-12-21), as SP (g_weapon.cpp WP_PlayerAimRay / WP_PlayerAimAtCrosshair): a player's gun shoots
// from its muzzle at what is in the middle of his screen, and his crosshair stays in the middle. Until now the game aimed
// along the line from his eyes - in third person his camera sits above them (the shots went some 16 units below the
// crosshair) and, with the aiming camera, over his right shoulder (some 40 pixels to the left). The game has no
// picture: it rebuilds his camera as cg_view.c places it (without its damping) from what his cgame sends in the
// userinfo (cg_camView: his view with a gun in hand and his camera settings, cg_view.c CG_UpdateCamView). His
// crosshair takes the same ray from his real camera (cg_draw.c CG_PlayerAimRay).
// ---------------------------------------------------------------------------------------------------------------
#define AIM_CONVERGE_RANGE		8192.0f
#define AIM_CONVERGE_MIN_AHEAD	48.0f	// a target nearer than this ahead of the muzzle: the view direction as before
#define AIM_CONVERGE_MIN_DOT	0.819f	// the muzzle's line to the target more than 35 degrees off the view: as before

#define CAMERAWALL_NO_PICTURE
#include "game/md_camerawall.h"

static void G_CameraTrace(trace_t* result, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end,
	const int skip_number, const int mask)
{
	trap->Trace(result, start, mins, maxs, end, skip_number, mask, qfalse, 0, 0);
}

#define AIM_CAMERA_CLIP			(MASK_SOLID | CONTENTS_PLAYERCLIP)	// cg_view.c MASK_CAMERACLIP
#define AIM_CAMERA_BOX			4.0f	// cg_view.c CAMERA_SIZE

static float G_AimCamClamp(const float value, const float low, const float high)
{
	return value < low ? low : value > high ? high : value;
}

// userinfo cg_camView: "third_person range vert horz angle pitch aim_horz shoulder aim_camera"
void G_ParseCamView(const char* info, camView_t* cam)
{
	int third = 0, aim_camera = 0;
	float range = 0.0f, vert = 0.0f, horz = 0.0f, angle = 0.0f, pitch = 0.0f, aim_horz = 0.0f, shoulder = 0.0f;

	memset(cam, 0, sizeof * cam);
	if (!info || !info[0] || sscanf(info, "%i %f %f %f %f %f %f %f %i", &third, &range, &vert, &horz, &angle, &pitch,
		&aim_horz, &shoulder, &aim_camera) != 9)
	{
		return; // a bot or an old client: his eyes are his camera, as before
	}
	cam->known = qtrue;
	cam->thirdPerson = third ? qtrue : qfalse;
	cam->range = G_AimCamClamp(range, 0.0f, 1000.0f);
	cam->vert = G_AimCamClamp(vert, -200.0f, 200.0f);
	cam->horz = G_AimCamClamp(horz, -200.0f, 200.0f);
	cam->angle = G_AimCamClamp(angle, -180.0f, 180.0f);
	cam->pitch = G_AimCamClamp(pitch, -89.0f, 89.0f);
	cam->aimHorz = G_AimCamClamp(aim_horz, -200.0f, 200.0f);
	cam->shoulder = G_AimCamClamp(shoulder, 0.0f, 5.0f);
	cam->aimCamera = aim_camera ? qtrue : qfalse;
}

// his aiming camera (CF_AIMINGGUN) blends in and out over CAMERA_BLEND_MS, as his cgame's cg_aimBlend
// (cg_view.c CG_UpdateCameraBlends); stepped by his own command time after each Pmove
void G_AimCamBlendUpdate(gentity_t* ent)
{
	gclient_t* client = ent->client;

	if (!client || ent->s.number >= MAX_CLIENTS)
	{
		return;
	}
	int msec = client->ps.commandTime - client->aimCamBlendTime;
	if (msec < 0 || msec > 100)
	{
		msec = 0;
	}
	client->aimCamBlendTime = client->ps.commandTime;

	const camView_t* cam = &client->pers.camView;
	if (!cam->known || !cam->thirdPerson || !cam->aimCamera || client->ps.zoomMode)
	{
		client->aimCamBlend = 0.0f; // first person or the camera option off: no blending
		return;
	}
	const float step = msec / CAMERA_BLEND_MS;
	if (client->ps.stats[STAT_HEALTH] > 0 && !client->ps.m_iVehicleNum
		&& client->ps.communicatingflags & 1u << CF_AIMINGGUN)
	{
		client->aimCamBlend += step;
		if (client->aimCamBlend > 1.0f)
		{
			client->aimCamBlend = 1.0f;
		}
		else if (client->aimCamBlend <= 0.0f)
		{
			client->aimCamBlend = 0.001f; // start blending on the first frame
		}
	}
	else
	{
		client->aimCamBlend -= step;
		if (client->aimCamBlend < 0.0f)
		{
			client->aimCamBlend = 0.0f;
		}
	}
}

// The ray a player aims his gun along: from his camera through the middle of his screen. qfalse: no convergence for
// him or this gun now (a bot, an NPC, a vehicle, a turret, a thrown or placed thing).
qboolean G_PlayerAimRay(const gentity_t* ent, vec3_t start, vec3_t dir)
{
	if (!g_aimConverge.integer || !ent || !ent->client || ent->s.number >= MAX_CLIENTS || ent->r.svFlags & SVF_BOT)
	{
		return qfalse;
	}
	const playerState_t* ps = &ent->client->ps;
	if (!BG_PlayerAimsGun(ps->weapon) || ps->m_iVehicleNum || ps->emplacedIndex)
	{
		return qfalse;
	}

	vec3_t eye = { 0 }, view_dir = { 0 };
	VectorCopy(ps->origin, eye);
	eye[2] += ps->viewheight;
	AngleVectors(ps->viewangles, view_dir, NULL, NULL);
	VectorCopy(eye, start);
	VectorCopy(view_dir, dir);

	const camView_t* cam = &ent->client->pers.camView;
	if (!cam->known || !cam->thirdPerson || ps->zoomMode || ps->stats[STAT_HEALTH] <= 0)
	{
		return qtrue; // first person (or a client that sends nothing): his eyes are his camera
	}

	// his third person camera, as cg_view.c places it (CG_CalcIdealThirdPersonViewTarget / ...ViewLocation,
	// CG_OffsetThirdPersonView), blended toward the aiming camera as his is
	const float blend = ent->client->aimCamBlend;
	const float ease = blend * blend * (3.0f - 2.0f * blend);
	float vert = cam->vert + (AIM_CAMERA_VERT - cam->vert) * ease;
	const float range = cam->range + (AIM_CAMERA_RANGE - cam->range) * ease;
	const float angle = cam->angle + (AIM_CAMERA_ANGLE - cam->angle) * ease;
	const float pitch = cam->pitch + (AIM_CAMERA_PITCH - cam->pitch) * ease;
	float horz = cam->horz;
	if (blend > 0.0f)
	{
		const float shoulder = BG_AimShoulderOffset(cam->aimHorz, cam->shoulder, ent->r.maxs[0], ps->standheight,
			ps->iModelScale);
		horz = cam->horz + (shoulder - cam->horz) * ease;
	}
	if (ps->communicatingflags & 1u << CF_OVERSIZEDGUNNER)
	{
		vert = 30.0f;
	}
	else if (ps->communicatingflags & 1u << CF_UNDERSIZEDGUNNER)
	{
		vert = 0.0f;
	}

	const vec3_t box_mins = { -AIM_CAMERA_BOX, -AIM_CAMERA_BOX, -AIM_CAMERA_BOX };
	const vec3_t box_maxs = { AIM_CAMERA_BOX, AIM_CAMERA_BOX, AIM_CAMERA_BOX };
	vec3_t cam_angles = { 0 }, cam_fwd = { 0 }, cam_right = { 0 }, target = { 0 }, loc = { 0 }, cam_org = { 0 };
	trace_t tr = { 0 };

	cam_angles[PITCH] = AngleNormalize180(ps->viewangles[PITCH] + pitch);
	cam_angles[YAW] = ps->viewangles[YAW] + angle;
	if (cam_angles[PITCH] > 80.0f)
	{
		cam_angles[PITCH] = 80.0f;
	}
	else if (cam_angles[PITCH] < -80.0f)
	{
		cam_angles[PITCH] = -80.0f;
	}
	AngleVectors(cam_angles, cam_fwd, cam_right, NULL);

	// the point it looks at, above his eyes (not into a low ceiling), and the camera behind it (not through a wall)
	VectorCopy(eye, target);
	target[2] += vert;
	trap->Trace(&tr, eye, box_mins, box_maxs, target, ent->s.number, AIM_CAMERA_CLIP, qfalse, 0, 0);
	if (tr.fraction < 1.0f && !tr.startsolid)
	{
		VectorCopy(tr.endpos, target);
	}
	VectorMA(target, -range, cam_fwd, loc);
	trap->Trace(&tr, target, box_mins, box_maxs, loc, ent->s.number, AIM_CAMERA_CLIP, qfalse, 0, 0);
	if (tr.fraction < 1.0f && !tr.startsolid)
	{
		VectorCopy(tr.endpos, loc);
	}
	// moved sideways (the view's left is -right): the shift stops at a wall, as in cg_view.c (2026-12-23: the preset's too)
	VectorCopy(loc, cam_org);
	if (horz != 0.0f)
	{
		vec3_t cam_left = { 0 };
		VectorNegate(cam_right, cam_left);
		CameraWall_SideStep(G_CameraTrace, target, cam_org, cam_left, horz, ent->s.number, AIM_CAMERA_CLIP);
	}

	if (BG_AimRayFromCamera(eye, view_dir, cam_org, cam_fwd, start, dir) == 2)
	{
		// that point can sit in a low ceiling or a wall beside him: then from his eyes (SP)
		trap->Trace(&tr, start, NULL, NULL, start, ent->s.number, MASK_SOLID, qfalse, 0, 0);
		if (tr.startsolid || tr.allsolid)
		{
			VectorCopy(eye, start);
		}
	}
	return qtrue;
}

// Call after the muzzle point is known: turns forward (and vright, up) from the muzzle to what the player aims at.
// qfalse: not for him or this gun (G_PlayerAimRay), forward stays as it was.
static qboolean G_AimAtCrosshair(const gentity_t* ent, const vec3_t muzzlePoint)
{
	vec3_t start = { 0 }, dir = { 0 }, end = { 0 }, to_target = { 0 }, aim_angles = { 0 };
	trace_t tr = { 0 };

	if (!G_PlayerAimRay(ent, start, dir))
	{
		return qfalse;
	}
	VectorMA(start, AIM_CONVERGE_RANGE, dir, end);
	trap->Trace(&tr, start, NULL, NULL, end, ent->s.number, MASK_SHOT, qfalse, 0, 0);
	if (tr.startsolid || tr.allsolid)
	{
		return qtrue;
	}
	VectorSubtract(tr.endpos, muzzlePoint, to_target);
	const float ahead = DotProduct(to_target, dir);
	if (ahead < AIM_CONVERGE_MIN_AHEAD || VectorNormalize(to_target) < 1.0f
		|| DotProduct(to_target, dir) < AIM_CONVERGE_MIN_DOT)
	{
		return qtrue; // right at the muzzle or far off to the side of it: the view direction as before
	}
	// right and up follow, with no roll, as from the view angles (the spread of the bowcaster, flechette and the
	// second gun use them)
	vectoangles(to_target, aim_angles);
	AngleVectors(aim_angles, forward, vright, up);
	return qtrue;
}

// from the gun at what the eyes look at (the crosshair): forward is the eyes' aim until now
static void G_AimFromMuzzle(const gentity_t* ent, const vec3_t muzzlePoint)
{
	vec3_t eye = { 0 }, end = { 0 }, dir = { 0 };
	trace_t tr = { 0 };

	VectorCopy(ent->client->ps.origin, eye);
	eye[2] += ent->client->ps.viewheight;
	VectorMA(eye, 8192.0f, forward, end);
	trap->Trace(&tr, eye, NULL, NULL, end, ent->s.number, MASK_SHOT, qfalse, 0, 0);

	VectorSubtract(tr.endpos, muzzlePoint, dir);
	if (VectorNormalize(dir) > 32.0f && DotProduct(dir, forward) > 0.7f)
	{
		// (very close, or a turn of more than 45 degrees: keep the eyes' aim). right and up follow, with no roll, as
		// from the view angles (the spread of the bowcaster, flechette and the second gun use them)
		vec3_t aim_angles = { 0 };

		vectoangles(dir, aim_angles);
		AngleVectors(aim_angles, forward, vright, up);
	}
}

// (2026-12-22) as SP (g_weapon.cpp WP_NPCAimAtEnemy): an NPC's gun shoots from its muzzle at his enemy's chest, off by an
// angle that depends on how well he aims now (currentAim: bad when he has just seen an enemy, better the longer he keeps
// him in sight, up to his "aim" stat) and on the difficulty. Until now each shot went exactly where his eyes looked and
// currentAim was not used at all, so he hit with the first shot as well as later. The weapon's own spread comes on top.
#define NPC_AIM_ERROR_BASE		0.4f	// degrees, with the best aim
#define NPC_AIM_ERROR_PER_POINT	0.3f	// degrees more for every point of aim below 6
#define NPC_AIM_ERROR_MAX		5.0f	// degrees
#define NPC_AIM_CORRECT_YAW		20.0f	// only when he already faces the enemy this closely
#define NPC_AIM_CORRECT_PITCH	45.0f

static qboolean G_NPCFacesLine(const vec3_t from, const vec3_t target, const vec3_t view_angles, vec3_t line_angles)
{
	vec3_t line = { 0 };

	VectorSubtract(target, from, line);
	vectoangles(line, line_angles);
	return fabs(AngleDelta(line_angles[YAW], view_angles[YAW])) <= NPC_AIM_CORRECT_YAW
		&& fabs(AngleDelta(line_angles[PITCH], view_angles[PITCH])) <= NPC_AIM_CORRECT_PITCH ? qtrue : qfalse;
}

// Call after the muzzle point is known: turns forward (and vright, up)
static void G_NPCAimAtEnemy(const gentity_t* ent, const vec3_t muzzlePoint)
{
	vec3_t target = { 0 }, eye = { 0 }, aim_angles = { 0 }, eye_angles = { 0 };

	if (!ent->NPC || !ent->enemy || !ent->enemy->inuse || ent->s.number < MAX_CLIENTS || G_ControlledByPlayer(ent)
		|| !BG_PlayerAimsGun(ent->s.weapon) || ent->s.weapon == WP_DISRUPTOR || ent->s.weapon == WP_ROCKET_LAUNCHER
		|| ent->s.weapon == WP_CONCUSSION) // (snipers and these two have their own aiming)
	{
		return;
	}
	const gentity_t* enemy = ent->enemy;
	if (enemy->client)
	{
		// chest height: about two thirds up the body
		VectorCopy(enemy->r.currentOrigin, target);
		target[2] += enemy->r.mins[2] + (enemy->r.maxs[2] - enemy->r.mins[2]) * 0.65f;
	}
	else
	{
		VectorAdd(enemy->r.absmin, enemy->r.absmax, target);
		VectorScale(target, 0.5f, target);
	}
	if (Distance(target, muzzlePoint) < 1.0f)
	{
		return;
	}
	VectorCopy(ent->client->ps.origin, eye);
	eye[2] += ent->client->ps.viewheight;
	// (he does not hit what he is not looking at: judged from his eyes or from the gun)
	const qboolean faces = G_NPCFacesLine(muzzlePoint, target, ent->client->ps.viewangles, aim_angles);
	if (!faces && !G_NPCFacesLine(eye, target, ent->client->ps.viewangles, eye_angles))
	{
		return;
	}

	float error = NPC_AIM_ERROR_BASE + (float)(6 - ent->NPC->currentAim) * NPC_AIM_ERROR_PER_POINT;
	if (g_npcspskill.integer <= 0)
	{
		error *= 1.5f;
	}
	else if (g_npcspskill.integer >= 2)
	{
		error *= 0.75f;
	}
	if (error < NPC_AIM_ERROR_BASE * 0.75f)
	{
		error = NPC_AIM_ERROR_BASE * 0.75f;
	}
	else if (error > NPC_AIM_ERROR_MAX)
	{
		error = NPC_AIM_ERROR_MAX;
	}
	aim_angles[PITCH] += Q_flrand(-1.0f, 1.0f) * error;
	aim_angles[YAW] += Q_flrand(-1.0f, 1.0f) * error;
	AngleVectors(aim_angles, forward, vright, up);
}

extern qboolean G_MissileImpact(gentity_t* ent, trace_t* trace);

static void WP_TouchVehMissile(gentity_t* ent, const gentity_t* other, const trace_t* trace)
{
	trace_t myTrace = { 0 };
	memcpy(&myTrace, trace, sizeof myTrace);
	if (other)
	{
		myTrace.entityNum = other->s.number;
	}
	G_MissileImpact(ent, &myTrace);
}

void WP_CalcVehMuzzle(gentity_t* ent, const int muzzle_num)
{
	Vehicle_t* p_veh = ent->m_pVehicle;
	mdxaBone_t boltMatrix = { 0 };
	vec3_t veh_angles = { 0 };

	assert(p_veh);

	if (p_veh->m_iMuzzleTime[muzzle_num] == level.time)
	{
		//already done for this frame, don't need to do it again
		return;
	}
	//Uh... how about we set this, hunh...?  :)
	p_veh->m_iMuzzleTime[muzzle_num] = level.time;

	VectorCopy(ent->client->ps.viewangles, veh_angles);
	if (p_veh->m_pVehicleInfo
		&& (p_veh->m_pVehicleInfo->type == VH_ANIMAL
			|| p_veh->m_pVehicleInfo->type == VH_WALKER
			|| p_veh->m_pVehicleInfo->type == VH_SPEEDER))
	{
		veh_angles[PITCH] = veh_angles[ROLL] = 0;
	}

	trap->G2API_GetBoltMatrix_NoRecNoRot(ent->ghoul2, 0, p_veh->m_iMuzzleTag[muzzle_num], &boltMatrix, veh_angles,
		ent->client->ps.origin, level.time, NULL, ent->modelScale);
	BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, p_veh->m_vMuzzlePos[muzzle_num]);
	BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_Y, p_veh->m_vMuzzleDir[muzzle_num]);
}

static void WP_VehWeapSetSolidToOwner(gentity_t* self)
{
	self->r.svFlags |= SVF_OWNERNOTSHARED;
	if (self->genericValue1)
	{
		//expire after a time
		if (self->genericValue2)
		{
			//blow up when your lifetime is up
			self->think = g_explode_missile; //FIXME: custom func?
		}
		else
		{
			//just remove yourself
			self->think = G_FreeEntity; //FIXME: custom func?
		}
		self->nextthink = level.time + self->genericValue1;
	}
}

#define VEH_HOMING_MISSILE_THINK_TIME		100

gentity_t* WP_FireVehicleWeapon(gentity_t* ent, vec3_t start, vec3_t dir, const vehWeaponInfo_t* vehWeapon,
	const qboolean alt_fire,
	const qboolean is_turret_weap)
{
	gentity_t* missile = NULL;

	//FIXME: add some randomness...?  Inherent inaccuracy stat of weapon?  Pilot skill?
	if (!vehWeapon)
	{
		//invalid vehicle weapon
		return NULL;
#endif
	}
	if (vehWeapon->bIsProjectile)
	{
		//projectile entity
		vec3_t mins = { 0 }, maxs = { 0 };

		VectorSet(maxs, vehWeapon->fWidth / 2.0f, vehWeapon->fWidth / 2.0f, vehWeapon->fHeight / 2.0f);
		VectorScale(maxs, -1, mins);

		//make sure our start point isn't on the other side of a wall
#ifdef SP_GAME
		WP_TraceSetStart(ent, start);

		//QUERY: alt_fire true or not?  Does it matter?
		gentity_t* missile = CreateMissile(start, dir, vehWeapon->fSpeed, 10000, ent, qfalse);
		if (vehWeapon->bHasGravity)
		{
			//TESTME: is this all we need to do?
			missile->s.pos.trType = TR_GRAVITY;
		}

		missile->classname = "vehicle_proj";
#else
		WP_TraceSetStart(ent, start, mins, maxs);

		//FIXME: CUSTOM MODEL?
		//QUERY: alt_fire true or not?  Does it matter?
		missile = CreateMissile(start, dir, vehWeapon->fSpeed, 10000, ent, qfalse);

		missile->classname = "vehicle_proj";

		missile->s.genericenemyindex = ent->s.number + MAX_GENTITIES;
#endif

		missile->damage = vehWeapon->iDamage;
		missile->splashDamage = vehWeapon->iSplashDamage;
		missile->splashRadius = vehWeapon->fSplashRadius;

#ifdef SP_GAME
		// HUGE HORRIBLE HACK
		if (ent->owner && ent->owner->s.number == 0)
		{
			//Should only be for speeders - mainly for t2_trip
			if (ent->m_pVehicle->m_pVehicleInfo && ent->m_pVehicle->m_pVehicleInfo->type == VH_SPEEDER)
			{
				missile->damage *= 20.0f;
				missile->splashDamage *= 20.0f;
				missile->splashRadius *= 20.0f;
			}
		}

		//FIXME: externalize some of these properties?
		// a ship's guns count as heavy weapons, as in MP (MOD_VEHICLE): what only those can hurt (FL_DMG_BY_HEAVY_WEAP_ONLY,
		// e.g. the reactor, shield domes and comm array of mp/siege_destroyer2) took no damage from them
		missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK | DAMAGE_HEAVY_WEAP_CLASS;
#else
		//FIXME: externalize some of these properties?
		missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK;
#endif
		missile->clipmask = MASK_SHOT;
		//Maybe by checking flags...?
		if (vehWeapon->bSaberBlockable)
		{
			missile->clipmask |= CONTENTS_LIGHTSABER;
		}

#ifdef SP_GAME
		missile->s.weapon = WP_BLASTER; //does this really matter?
#endif

		// Make it easier to hit things
		VectorCopy(mins, missile->SHR_mins);
		VectorCopy(maxs, missile->SHR_maxs);
		//some slightly different stuff for things with bboxes
		if (vehWeapon->fWidth || vehWeapon->fHeight)
		{
			//we assume it's a rocket-like thing
#ifdef SP_GAME
			missile->methodOfDeath = MOD_ROCKET;
			missile->splashMethodOfDeath = MOD_ROCKET; // ?SPLASH;
#else
			missile->s.weapon = WP_ROCKET_LAUNCHER; //does this really matter?
			missile->methodOfDeath = MOD_VEHICLE; //MOD_ROCKET;
			missile->splashMethodOfDeath = MOD_VEHICLE; //MOD_ROCKET;// ?SPLASH;
#endif

			// we don't want it to ever bounce
			missile->bounceCount = 0;

			missile->mass = 10;
		}
		else
		{
			//a blaster-laser-like thing
			missile->s.weapon = WP_BLASTER; //does this really matter?
#ifdef SP_GAME
			missile->methodOfDeath = MOD_EMPLACED; //MOD_TURBLAST; //count as a heavy weap
			missile->splashMethodOfDeath = MOD_EMPLACED; //MOD_TURBLAST;// ?SPLASH;
			// we don't want it to bounce forever
			missile->bounceCount = 8;
		}

		if (vehWeapon->iHealth)
		{
			//the missile can take damage
		}

		//set veh as cgame side owner for purpose of fx overrides
		//(a turret's shot stays the ship's own, as in MP: a missile passes through its owner, and the turrets sit on the
		//hull - owned by the pilot, their shots hit the ship they came from)
		if (ent->m_pVehicle && ent->m_pVehicle->m_pPilot && !is_turret_weap)
		{
			missile->owner = ent->m_pVehicle->m_pPilot;
		}
		else
		{
			missile->owner = ent;
		}
		missile->s.otherEntityNum = ent->s.number;
		missile->s.otherentityNum2 = vehWeapon - &g_vehWeaponInfo[0];
#else
			missile->methodOfDeath = MOD_VEHICLE; //count as a heavy weap
			missile->splashMethodOfDeath = MOD_VEHICLE; // ?SPLASH;
			// we don't want it to bounce forever
			missile->bounceCount = 8;
		}

		if (vehWeapon->bHasGravity)
		{
			//TESTME: is this all we need to do?
			missile->s.weapon = WP_THERMAL; //does this really matter?
			missile->s.pos.trType = TR_GRAVITY;
		}

		if (vehWeapon->bIonWeapon)
		{
			//so it disables ship shields and sends them out of control
			missile->s.weapon = WP_DEMP2;
		}

		if (vehWeapon->iHealth)
		{
			//the missile can take damage
		}

		//pilot should own this projectile on server if we have a pilot
		if (ent->m_pVehicle && ent->m_pVehicle->m_pPilot)
		{
			//owned by vehicle pilot
			missile->r.ownerNum = ent->m_pVehicle->m_pPilot->s.number;
		}
		else
		{
			//owned by vehicle?
			missile->r.ownerNum = ent->s.number;
		}

		//set veh as cgame side owner for purpose of fx overrides
		missile->s.owner = ent->s.number;
		if (alt_fire)
		{
			//use the second weapon's iShotFX
			missile->s.eFlags |= EF_ALT_FIRING;
		}
		if (is_turret_weap)
		{
			//look for the turret weapon info on cgame side, not vehicle weapon info
			missile->s.weapon = WP_TURRET;
		}
#endif

		if (vehWeapon->iLifeTime)
		{
			//expire after a time
			if (vehWeapon->bExplodeOnExpire)
			{
				//blow up when your lifetime is up
#ifdef SP_GAME
				missile->e_ThinkFunc = thinkF_WP_Explode; //FIXME: custom func?
			}
			else
			{
				//just remove yourself
				missile->e_ThinkFunc = thinkF_G_FreeEntity; //FIXME: custom func?
#else
				missile->think = g_explode_missile; //FIXME: custom func?
			}
			else
			{
				//just remove yourself
				missile->think = G_FreeEntity; //FIXME: custom func?
#endif
			}
			missile->nextthink = level.time + vehWeapon->iLifeTime;
		}
#ifdef SP_GAME
		if (vehWeapon->fHoming)
		{
			//homing missile
			//crap, we need to set up the homing stuff like it is in MP...
			WP_RocketLock(ent, 16384);
			if (ent->client && ent->client->rocketLockIndex != ENTITYNUM_NONE)
			{
				int dif = 0;
				float rTime = ent->client->rocketLockTime;

				if (rTime == -1)
				{
					rTime = ent->client->rocketLastValidTime;
#else
		missile->s.otherentityNum2 = vehWeapon - &g_vehWeaponInfo[0];
		missile->s.eFlags |= EF_JETPACK_ACTIVE;
		//homing
		if (vehWeapon->fHoming)
		{
			//homing missile
			if (ent->client && ent->client->ps.rocketLockIndex != ENTITYNUM_NONE)
			{
				int dif = 0;
				float rTime = ent->client->ps.rocketLockTime;

				if (rTime == -1)
				{
					rTime = ent->client->ps.rocketLastValidTime;
#endif
				}

				if (!vehWeapon->iLockOnTime)
				{
					//no minimum lock-on time
					dif = 10; //guaranteed lock-on
				}
				else
				{
					const float lockTimeInterval = vehWeapon->iLockOnTime / 16.0f;
					dif = (level.time - rTime) / lockTimeInterval;
				}

				if (dif < 0)
				{
					dif = 0;
				}

				//It's 10 even though it locks client-side at 8, because we want them to have a sturdy lock first, and because there's a slight difference in time between server and client
				if (dif >= 10 && rTime != -1)
				{
#ifdef SP_GAME
					missile->enemy = &g_entities[ent->client->rocketLockIndex];
#else
					missile->enemy = &g_entities[ent->client->ps.rocketLockIndex];
#endif

					if (missile->enemy && missile->enemy->client && missile->enemy->health > 0 && !OnSameTeam(
						ent, missile->enemy))
					{
						//if enemy became invalid, died, or is on the same team, then don't seek it
						missile->spawnflags |= 1; //just to let it know it should be faster... FIXME: EXTERNALIZE
						missile->speed = vehWeapon->fSpeed;
						missile->angle = vehWeapon->fHoming;
#ifdef SP_GAME
						if (vehWeapon->iLifeTime)
						{
							//expire after a time
							missile->disconnectDebounceTime = level.time + vehWeapon->iLifeTime;
							missile->lockCount = static_cast<int>(vehWeapon->bExplodeOnExpire);
						}
						missile->e_ThinkFunc = thinkF_rocketThink;
#else
						missile->radius = vehWeapon->fHomingFOV;
						//crap, if we have a lifetime, need to store that somewhere else on ent and have rocketThink func check it every frame...
						if (vehWeapon->iLifeTime)
						{
							//expire after a time
							missile->genericValue1 = level.time + vehWeapon->iLifeTime;
							missile->genericValue2 = (int)vehWeapon->bExplodeOnExpire;
						}
						//now go ahead and use the rocketThink func
						missile->think = rocketThink; //FIXME: custom func?
#endif
						missile->nextthink = level.time + VEH_HOMING_MISSILE_THINK_TIME;
#ifdef SP_GAME
						missile->s.eFlags2 |= EF2_RADAROBJECT;
					}
				}

				ent->client->rocketLockIndex = ENTITYNUM_NONE;
				ent->client->rocketLockTime = 0;
				ent->client->rocketTargetTime = 0;
#else
						missile->s.eFlags |= EF_RADAROBJECT; //FIXME: externalize
						if (missile->enemy->s.NPC_class == CLASS_VEHICLE)
						{
							//let vehicle know we've locked on to them
							missile->s.otherEntityNum = missile->enemy->s.number;
						}
					}
				}
#endif

				VectorCopy(dir, missile->movedir);
				missile->random = 1.0f; //FIXME: externalize?
			}
		}
#ifdef SP_GAME
	}
	else
	{
		//traceline
		//FIXME: implement
	}
}
#else
		if (!vehWeapon->fSpeed)
		{
			//a mine or something?
			if (vehWeapon->iHealth)
			{
				//the missile can take damage
				missile->health = vehWeapon->iHealth;
				missile->takedamage = qtrue;
				missile->r.contents = MASK_SHOT;
				missile->die = RocketDie;
			}
			//only do damage when someone touches us
			missile->s.weapon = WP_THERMAL; //does this really matter?
			G_SetOrigin(missile, start);
			missile->touch = WP_TouchVehMissile;
			missile->s.eFlags |= EF_RADAROBJECT; //FIXME: externalize
			//crap, if we have a lifetime, need to store that somewhere else on ent and have rocketThink func check it every frame...
			if (vehWeapon->iLifeTime)
			{
				//expire after a time
				missile->genericValue1 = vehWeapon->iLifeTime;
				missile->genericValue2 = (int)vehWeapon->bExplodeOnExpire;
			}
			//now go ahead and use the setsolidtoowner func
			missile->think = WP_VehWeapSetSolidToOwner;
			missile->nextthink = level.time + 3000;
		}
	}
	else
	{
		//traceline
		//FIXME: implement
	}

	return missile;
}

//custom routine to not waste tempents horribly -rww
void G_VehMuzzleFireFX(const gentity_t* ent, gentity_t* broadcaster, const int muzzles_fired)
{
	const Vehicle_t* p_veh = ent->m_pVehicle;
	gentity_t* b = NULL;

	if (!p_veh)
	{
		return;
	}

	if (!broadcaster)
	{
		//oh well. We will WASTE A TEMPENT.
		b = G_TempEntity(ent->client->ps.origin, EV_VEH_FIRE);
	}
	else
	{
		//joy
		b = broadcaster;
	}

	//this guy owns it
	b->s.owner = ent->s.number;

	//this is the bitfield of all muzzles fired this time
	//NOTE: just need MAX_VEHICLE_MUZZLES bits for this... should be cool since it's currently 12 and we're sending it in 16 bits
	b->s.trickedentindex = muzzles_fired;

	if (broadcaster)
	{
		//add the event
		G_AddEvent(b, EV_VEH_FIRE, 0);
	}
}

static void G_EstimateCamPos(vec3_t view_angles, vec3_t camera_focus_loc, const float viewheight, const float third_person_range,
	const float third_person_horz_offset, const float vert_offset, const float pitch_offset,
	const int ignore_ent_num, vec3_t cam_pos)
{
	const int MASK_CAMERACLIP = MASK_SOLID | CONTENTS_PLAYERCLIP;
	const float CAMERA_SIZE = 4;
	vec3_t cameramins = { 0 };
	vec3_t cameramaxs = { 0 };
	vec3_t camera_focus_angles = { 0 }, camerafwd = { 0 }, cameraup = { 0 };
	vec3_t camera_ideal_target = { 0 }, camera_cur_target = { 0 };
	vec3_t camera_ideal_loc = { 0 }, camera_cur_loc = { 0 };
	vec3_t diff = { 0 };
	vec3_t cam_angles = { 0 };
	trace_t trace = { 0 };

	VectorSet(cameramins, -CAMERA_SIZE, -CAMERA_SIZE, -CAMERA_SIZE);
	VectorSet(cameramaxs, CAMERA_SIZE, CAMERA_SIZE, CAMERA_SIZE);

	VectorCopy(view_angles, camera_focus_angles);
	camera_focus_angles[PITCH] += pitch_offset;
	if (!bg_fighterAltControl.integer)
	{
		//clamp view pitch
		camera_focus_angles[PITCH] = AngleNormalize180(camera_focus_angles[PITCH]);
		if (camera_focus_angles[PITCH] > 80.0)
		{
			camera_focus_angles[PITCH] = 80.0;
		}
		else if (camera_focus_angles[PITCH] < -80.0)
		{
			camera_focus_angles[PITCH] = -80.0;
		}
	}
	AngleVectors(camera_focus_angles, camerafwd, NULL, cameraup);

	camera_focus_loc[2] += viewheight;

	VectorCopy(camera_focus_loc, camera_ideal_target);
	camera_ideal_target[2] += vert_offset;

	//NOTE: on cgame, this uses the thirdpersontargetdamp value, we ignore that here
	VectorCopy(camera_ideal_target, camera_cur_target);
	trap->Trace(&trace, camera_focus_loc, cameramins, cameramaxs, camera_cur_target, ignore_ent_num, MASK_CAMERACLIP, qfalse,
		0, 0);
	if (trace.fraction < 1.0)
	{
		VectorCopy(trace.endpos, camera_cur_target);
	}

	VectorMA(camera_ideal_target, -third_person_range, camerafwd, camera_ideal_loc);
	//NOTE: on cgame, this uses the thirdpersoncameradamp value, we ignore that here
	VectorCopy(camera_ideal_loc, camera_cur_loc);
	trap->Trace(&trace, camera_cur_target, cameramins, cameramaxs, camera_cur_loc, ignore_ent_num, MASK_CAMERACLIP, qfalse, 0,
		0);
	if (trace.fraction < 1.0)
	{
		VectorCopy(trace.endpos, camera_cur_loc);
	}

	VectorSubtract(camera_cur_target, camera_cur_loc, diff);
	{
		const float dist = VectorNormalize(diff);
		//under normal circumstances, should never be 0.00000 and so on.
		if (!dist || (diff[0] == 0 || diff[1] == 0))
		{
			//must be hitting something, need some value to calc angles, so use cam forward
			VectorCopy(camerafwd, diff);
		}
	}

	vectoangles(diff, cam_angles);

	if (third_person_horz_offset != 0.0f)
	{
		matrix3_t viewaxis = { 0 };
		AnglesToAxis(cam_angles, viewaxis);
		CameraWall_SideStep(G_CameraTrace, camera_cur_target, camera_cur_loc, viewaxis[1], third_person_horz_offset,
			ignore_ent_num, MASK_CAMERACLIP); // (2026-12-23) as cg_view.c
	}

	VectorCopy(camera_cur_loc, cam_pos);
}

void WP_GetVehicleCamPos(const gentity_t* ent, const gentity_t* pilot, vec3_t cam_pos)
{
	if (!pilot || !pilot->client)
	{
		// a ship still firing with nobody in it (its AI pilot - ai_fighter.c - killed with the trigger held): no
		// pilot's camera to aim from, the ship's own place does
		VectorCopy(ent->r.currentOrigin, cam_pos);
		return;
	}

	float third_person_horz_offset = ent->m_pVehicle->m_pVehicleInfo->cameraHorzOffset;
	float third_person_range = ent->m_pVehicle->m_pVehicleInfo->cameraRange;
	float pitch_offset = ent->m_pVehicle->m_pVehicleInfo->cameraPitchOffset;
	float vert_offset = ent->m_pVehicle->m_pVehicleInfo->cameraVertOffset;

	if (ent->client->ps.hackingTime)
	{
		third_person_horz_offset += (float)ent->client->ps.hackingTime / MAX_STRAFE_TIME * -80.0f;
		third_person_range += fabs((float)ent->client->ps.hackingTime / MAX_STRAFE_TIME) * 100.0f;
	}

	if (ent->m_pVehicle->m_pVehicleInfo->cameraPitchDependantVertOffset)
	{
		if (pilot->client->ps.viewangles[PITCH] > 0)
		{
			vert_offset = 130 + pilot->client->ps.viewangles[PITCH] * -10;
			if (vert_offset < -170)
			{
				vert_offset = -170;
			}
		}
		else if (pilot->client->ps.viewangles[PITCH] < 0)
		{
			vert_offset = 130 + pilot->client->ps.viewangles[PITCH] * -5;
			if (vert_offset > 130)
			{
				vert_offset = 130;
			}
		}
		else
		{
			vert_offset = 30;
		}
		if (pilot->client->ps.viewangles[PITCH] > 0)
		{
			pitch_offset = pilot->client->ps.viewangles[PITCH] * -0.75;
		}
		else if (pilot->client->ps.viewangles[PITCH] < 0)
		{
			pitch_offset = pilot->client->ps.viewangles[PITCH] * -0.75;
		}
		else
		{
			pitch_offset = 0;
		}
	}

	//Control Scheme 3 Method:
	G_EstimateCamPos(ent->client->ps.viewangles, pilot->client->ps.origin, pilot->client->ps.viewheight,
		third_person_range,
		third_person_horz_offset, vert_offset, pitch_offset,
		pilot->s.number, cam_pos);
}
#endif

static void WP_VehLeadCrosshairVeh(const gentity_t* camtrace_ent, vec3_t new_end, const vec3_t dir, const vec3_t shot_start,
	vec3_t shot_dir)
{
	if (SHR_CVAR(g_vehAutoAimLead).integer)
	{
		if (camtrace_ent
			&& camtrace_ent->client
			&& camtrace_ent->client->NPC_class == CLASS_VEHICLE)
		{
			//if the crosshair is on a vehicle, lead it
			const float distAdjust = DotProduct(camtrace_ent->client->ps.velocity, dir);
			if (distAdjust > 500 || DistanceSquared(camtrace_ent->client->ps.origin, shot_start) > 7000000)
			{
				vec3_t predShotDir = { 0 };
				vec3_t predPos = { 0 };
				//moving away from me at a decent speed and/or more than @2600 units away from me
				VectorMA(new_end, distAdjust, dir, predPos);
				VectorSubtract(predPos, shot_start, predShotDir);
				VectorNormalize(predShotDir);
				const float dot = DotProduct(predShotDir, shot_dir);
				if (dot >= 0.75f)
				{
					//if the new aim vector is no more than 23 degrees off the original one, go ahead and adjust the aim
					VectorCopy(predPos, new_end);
				}
			}
		}
	}
	VectorSubtract(new_end, shot_start, shot_dir);
	VectorNormalize(shot_dir);
}

#ifndef SP_GAME
#define MAX_XHAIR_DIST_ACCURACY	20000.0f
extern float g_cullDistance;
extern int BG_VehTraceFromCamPos(trace_t* cam_trace, const bgEntity_t* bg_ent, const vec3_t ent_org, const vec3_t shot_start,
	const vec3_t end, vec3_t new_end, vec3_t shot_dir, float best_dist);
#endif

static qboolean WP_VehCheckTraceFromCamPos(gentity_t* ent, const vec3_t shot_start, vec3_t shot_dir)
{
#ifdef SP_GAME
	//FIXME: only if dynamicCrosshair and dynamicCrosshairPrecision is on!
	//if (!ent
	//	|| !ent->m_pVehicle
	//	|| !ent->m_pVehicle->m_pVehicleInfo
	//	|| !ent->m_pVehicle->m_pPilot//not being driven
	//	|| !((gentity_t*)ent->m_pVehicle->m_pPilot)->client//not being driven by a client...?!!!
	//	|| (ent->m_pVehicle->m_pPilot->s.number >= MAX_CLIENTS))//being driven, but not by a real client, no need to worry about crosshair
	//{
	//	return qfalse;
	//}
	//if ((ent->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER && g_cullDistance > MAX_XHAIR_DIST_ACCURACY)
	//	|| ent->m_pVehicle->m_pVehicleInfo->type == VH_WALKER)
	//{
	//	FIRST: simulate the normal crosshair trace from the center of the veh straight forward
	//	trace_t trace;
	//	vec3_t	dir, start, end;
	//	if (ent->m_pVehicle->m_pVehicleInfo->type == VH_WALKER)
	//	{//for some reason, the walker always draws the crosshair out from from the first muzzle point
	//		AngleVectors(ent->client->ps.viewangles, dir, NULL, NULL);
	//		VectorCopy(ent->r.currentOrigin, start);
	//		start[2] += ent->m_pVehicle->m_pVehicleInfo->height - DEFAULT_MINS_2 - 48;
	//	}
	//	else
	//	{
	//		vec3_t ang;
	//		if (ent->m_pVehicle->m_pVehicleInfo->type == VH_SPEEDER)
	//		{
	//			VectorSet(ang, 0.0f, ent->m_pVehicle->m_vOrientation[1], 0.0f);
	//		}
	//		else
	//		{
	//			VectorCopy(ent->m_pVehicle->m_vOrientation, ang);
	//		}
	//		AngleVectors(ang, dir, NULL, NULL);
	//		VectorCopy(ent->r.currentOrigin, start);
	//	}
	//	VectorMA(start, g_cullDistance, dir, end);
	//	trap->Trace(&trace, start, vec3_origin, vec3_origin, end, ent->s.number, CONTENTS_SOLID | CONTENTS_BODY, qfalse, 0, 0);

	//	if (ent->m_pVehicle->m_pVehicleInfo->type == VH_WALKER)
	//	{//just use the result of that one trace since walkers don't do the extra trace
	//		VectorSubtract(trace.endpos, shotStart, shotDir);
	//		VectorNormalize(shotDir);
	//		return qtrue;
	//	}
	//	else
	//	{//NOW do the trace from the camPos and compare with above trace
	//		trace_t	extraTrace;
	//		vec3_t	newEnd;
	//		int camtrace_entNum = BG_VehTraceFromCamPos(&extraTrace, (bgEntity_t *)ent, ent->r.currentOrigin, shotStart, end, newEnd, shotDir, (trace.fraction*g_cullDistance));
	//		if (camtrace_entNum)
	//		{
	//			WP_VehLeadCrosshairVeh(&g_entities[camtrace_entNum - 1], newEnd, dir, shotStart, shotDir);
	//			return qtrue;
	//		}
	//	}
	//}
	return qfalse;
}

//---------------------------------------------------------
// The muzzle points of a vehicle are worked out in cgame (CG_Player) while it is drawn: a ship an NPC flies far
// from the player (AI_Fighter.cpp) may not be, so for those they are worked out here, from its model.
static void G_VehicleUpdateMuzzles(gentity_t* ent)
//---------------------------------------------------------
{
	Vehicle_t* p_veh = ent->m_pVehicle;
	if (!ent->ghoul2.size() || ent->playerModel < 0)
	{
		return;
	}
	for (int i = 0; i < MAX_VEHICLE_MUZZLES; i++)
	{
		if (p_veh->m_iMuzzleTag[i] == -1)
		{
			break;
		}
		mdxaBone_t matrix = {};
		gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, p_veh->m_iMuzzleTag[i], &matrix, p_veh->m_vOrientation,
			ent->currentOrigin, cg.time ? cg.time : level.time, nullptr, ent->s.modelScale);
		gi.G2API_GiveMeVectorFromMatrix(matrix, ORIGIN, p_veh->m_Muzzles[i].m_vMuzzlePos);
		gi.G2API_GiveMeVectorFromMatrix(matrix, NEGATIVE_Y, p_veh->m_Muzzles[i].m_vMuzzleDir);
	}
}
#else
	if (!ent
		|| !ent->m_pVehicle
		|| !ent->m_pVehicle->m_pVehicleInfo
		|| !ent->m_pVehicle->m_pPilot //not being driven
		|| !((gentity_t*)ent->m_pVehicle->m_pPilot)->client //not being driven by a client...?!!!
		|| ent->m_pVehicle->m_pPilot->s.number >= MAX_CLIENTS)
		//being driven, but not by a real client, no need to worry about crosshair
	{
		return qfalse;
	}
	if (ent->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER && g_cullDistance > MAX_XHAIR_DIST_ACCURACY
		|| ent->m_pVehicle->m_pVehicleInfo->type == VH_WALKER)
	{
		//FIRST: simulate the normal crosshair trace from the center of the veh straight forward
		trace_t trace = { 0 };
		vec3_t dir = { 0 }, start = { 0 }, end = { 0 };
		if (ent->m_pVehicle->m_pVehicleInfo->type == VH_WALKER)
		{
			//for some reason, the walker always draws the crosshair out from from the first muzzle point
			vec3_t aim = { 0 };
			VectorCopy(ent->client->ps.viewangles, aim);
			if (BG_VehicleModern(ent->m_pVehicle) && ent->m_pVehicle->m_pPilot->playerState)
			{
				//(2026-12-12) g_vehicleModernControls: where the head looks, turned toward the pilot's view as far as
				//lookYaw (WalkerNPC.c; the cgame's crosshair the same, cg_draw.c)
				aim[YAW] += BG_WalkerHeadYaw(ent->m_pVehicle->m_pVehicleInfo,
					ent->m_pVehicle->m_pPilot->playerState->viewangles[YAW], ent->client->ps.viewangles[YAW]);
			}
			AngleVectors(aim, dir, NULL, NULL);
			VectorCopy(ent->r.currentOrigin, start);
			start[2] += ent->m_pVehicle->m_pVehicleInfo->height - DEFAULT_MINS_2 - 48;
		}
		else
		{
			vec3_t ang = { 0 };
			if (ent->m_pVehicle->m_pVehicleInfo->type == VH_SPEEDER)
			{
				VectorSet(ang, 0.0f, ent->m_pVehicle->m_vOrientation[1], 0.0f);
			}
			else
			{
				VectorCopy(ent->m_pVehicle->m_vOrientation, ang);
			}
			AngleVectors(ang, dir, NULL, NULL);
			VectorCopy(ent->r.currentOrigin, start);
		}
		VectorMA(start, g_cullDistance, dir, end);
		trap->Trace(&trace, start, vec3_origin, vec3_origin, end, ent->s.number, CONTENTS_SOLID | CONTENTS_BODY, qfalse,
			0, 0);

		if (ent->m_pVehicle->m_pVehicleInfo->type == VH_WALKER)
		{
			//just use the result of that one trace since walkers don't do the extra trace
			VectorSubtract(trace.endpos, shot_start, shot_dir);
			VectorNormalize(shot_dir);
			return qtrue;
		}
		//NOW do the trace from the camPos and compare with above trace
		trace_t extra_trace = { 0 };
		vec3_t new_end = { 0 };
		const int camtrace_ent_num = BG_VehTraceFromCamPos(&extra_trace, (bgEntity_t*)ent, ent->r.currentOrigin, shot_start,
			end, new_end, shot_dir, trace.fraction * g_cullDistance);
		if (camtrace_ent_num)
		{
			WP_VehLeadCrosshairVeh(&g_entities[camtrace_ent_num - 1], new_end, dir, shot_start, shot_dir);
			return qtrue;
		}
	}
	return qfalse;
}
#endif

//---------------------------------------------------------
static void FireVehicleWeapon(gentity_t* ent, const qboolean alt_fire)
//---------------------------------------------------------
{
	Vehicle_t* p_veh = ent->m_pVehicle;

#ifdef SP_GAME
	if (!p_veh)
	{
		return;
	}

	if (p_veh->m_pPilot && p_veh->m_pPilot->s.number >= MAX_CLIENTS)
	{
		G_VehicleUpdateMuzzles(ent);
	}

	if (p_veh->m_iRemovedSurfaces)
	{
		//can't fire when the thing is breaking apart
		return;
	}

	if (ent->owner && ent->owner->client && ent->owner->client->ps.weapon != WP_NONE)
	{
#else
	int muzzles_fired = 0;
	gentity_t* missile = NULL;
	const vehWeaponInfo_t* vehWeapon = NULL;
	qboolean clear_rocket_lock_entity = qfalse;

	if (!p_veh)
	{
		return;
	}

	if (p_veh->m_iRemovedSurfaces)
	{
		//can't fire when the thing is breaking apart
		return;
	}

	if (p_veh->m_pVehicleInfo->type == VH_WALKER &&
		ent->client->ps.electrifyTime > level.time)
	{
#endif
		//don't fire while being electrocuted
		return;
	}

	// TODO?: If possible (probably not enough time), it would be nice if secondary fire was actually a mode switch/toggle
	// so that, for instance, an x-wing can have 4-gun fire, or individual muzzle fire. If you wanted a different weapon, you
	// would actually have to press the 2 key or something like that (I doubt I'd get a graphic for it anyways though). -AReis

	// If this is not the alternate fire, fire a normal blaster shot...
	if (p_veh->m_pVehicleInfo &&
		(p_veh->m_pVehicleInfo->type != VH_FIGHTER || p_veh->m_ulFlags & VEH_WINGSOPEN))
		// NOTE: Wings open also denotes that it has already launched.
	{
		//fighters can only fire when wings are open
		int weapon_num = 0;
		qboolean linkedFiring = qfalse;

		if (!alt_fire)
		{
			weapon_num = 0;
		}
		else
		{
			weapon_num = 1;
		}

		const int vehweapon_index = p_veh->m_pVehicleInfo->weapon[weapon_num].ID;

		if (p_veh->weaponStatus[weapon_num].ammo <= 0)
		{
			//no ammo for this weapon
			if (p_veh->m_pPilot && p_veh->m_pPilot->s.number < MAX_CLIENTS)
			{
				// let the client know he's out of ammo
				//but only if one of the vehicle muzzles is actually ready to fire this weapon
				for (int i = 0; i < MAX_VEHICLE_MUZZLES; i++)
				{
					if (p_veh->m_pVehicleInfo->weapMuzzle[i] != vehweapon_index)
					{
						//this muzzle doesn't match the weapon we're trying to use
						continue;
					}
#ifdef SP_GAME
					if (p_veh->m_iMuzzleTag[i] != -1
						&& p_veh->m_Muzzles[i].m_iMuzzleWait < level.time)
					{
						//this one would have fired, send the no ammo message
						G_AddEvent(p_veh->m_pPilot, EV_NOAMMO, weapon_num);
#else
					if (p_veh->m_iMuzzleTag[i] != -1
						&& p_veh->m_iMuzzleWait[i] < level.time)
					{
						//this one would have fired, send the no ammo message
						G_AddEvent((gentity_t*)p_veh->m_pPilot, EV_NOAMMO, weapon_num);
#endif
						break;
					}
				}
			}
			return;
		}

		const int delay = p_veh->m_pVehicleInfo->weapon[weapon_num].delay;
#ifdef SP_GAME
		const qboolean aimCorrect = p_veh->m_pVehicleInfo->weapon[weapon_num].aimCorrect;
#else
		const qboolean aim_correct = p_veh->m_pVehicleInfo->weapon[weapon_num].aimCorrect;
#endif
		if (p_veh->m_pVehicleInfo->weapon[weapon_num].linkable == 2 //always linked
			|| p_veh->m_pVehicleInfo->weapon[weapon_num].linkable == 1 //optionally linkable
			&& p_veh->weaponStatus[weapon_num].linked) //linked
		{
			//we're linking the primary or alternate weapons, so we'll do *all* the muzzles
			linkedFiring = qtrue;
		}

		if (vehweapon_index <= VEH_WEAPON_BASE || vehweapon_index >= MAX_VEH_WEAPONS)
		{
			//invalid vehicle weapon
			return;
		}
		int i = 0, numMuzzles = 0, numMuzzlesReady = 0, cumulativeDelay = 0, cumulativeAmmo = 0;
		qboolean sentAmmoWarning = qfalse;

#ifdef SP_GAME
		const vehWeaponInfo_t* vehWeapon = &g_vehWeaponInfo[vehweapon_index];
#else
		vehWeapon = &g_vehWeaponInfo[vehweapon_index];
#endif

		if (p_veh->m_pVehicleInfo->weapon[weapon_num].linkable == 2)
		{
			//always linked weapons don't accumulate delay, just use specified delay
			cumulativeDelay = delay;
		}
		//find out how many we've got for this weapon
		for (i = 0; i < MAX_VEHICLE_MUZZLES; i++)
		{
			if (p_veh->m_pVehicleInfo->weapMuzzle[i] != vehweapon_index)
			{
				//this muzzle doesn't match the weapon we're trying to use
				continue;
			}
#ifdef SP_GAME
			if (p_veh->m_iMuzzleTag[i] != -1 && p_veh->m_Muzzles[i].m_iMuzzleWait < level.time)
			{
#else
			if (p_veh->m_iMuzzleTag[i] != -1 && p_veh->m_iMuzzleWait[i] < level.time)
			{
#endif
				numMuzzlesReady++;
			}
			if (p_veh->m_pVehicleInfo->weapMuzzle[p_veh->weaponStatus[weapon_num].nextMuzzle] != vehweapon_index)
			{
				//Our designated next muzzle for this weapon isn't valid for this weapon (happens when ships fire for the first time)
				//set the next to this one
				p_veh->weaponStatus[weapon_num].nextMuzzle = i;
			}
			if (linkedFiring)
			{
				cumulativeAmmo += vehWeapon->iAmmoPerShot;
				if (p_veh->m_pVehicleInfo->weapon[weapon_num].linkable != 2)
				{
					//always linked weapons don't accumulate delay, just use specified delay
					cumulativeDelay += delay;
				}
			}
			numMuzzles++;
		}

		if (linkedFiring)
		{
			//firing all muzzles at once
			if (numMuzzlesReady != numMuzzles)
			{
				//can't fire all linked muzzles yet
				return;
			}
			//can fire all linked muzzles, check ammo
			if (p_veh->weaponStatus[weapon_num].ammo < cumulativeAmmo)
			{
				//can't fire, not enough ammo
				if (p_veh->m_pPilot && p_veh->m_pPilot->s.number < MAX_CLIENTS)
				{
					// let the client know he's out of ammo
#ifdef SP_GAME
					G_AddEvent(p_veh->m_pPilot, EV_NOAMMO, weapon_num);
#else
					G_AddEvent((gentity_t*)p_veh->m_pPilot, EV_NOAMMO, weapon_num);
#endif
				}
				return;
			}
		}

		for (i = 0; i < MAX_VEHICLE_MUZZLES; i++)
		{
			if (p_veh->m_pVehicleInfo->weapMuzzle[i] != vehweapon_index)
			{
				//this muzzle doesn't match the weapon we're trying to use
				continue;
			}
			if (!linkedFiring
				&& i != p_veh->weaponStatus[weapon_num].nextMuzzle)
			{
				//we're only firing one muzzle and this isn't it
				continue;
			}

			// Fire this muzzle.
#ifdef SP_GAME
			if (p_veh->m_iMuzzleTag[i] != -1 && p_veh->m_Muzzles[i].m_iMuzzleWait < level.time)
			{
#else
			if (p_veh->m_iMuzzleTag[i] != -1 && p_veh->m_iMuzzleWait[i] < level.time)
			{
#endif
				if (p_veh->weaponStatus[weapon_num].ammo < vehWeapon->iAmmoPerShot)
				{
					//out of ammo!
					if (!sentAmmoWarning)
					{
						sentAmmoWarning = qtrue;
						if (p_veh->m_pPilot && p_veh->m_pPilot->s.number < MAX_CLIENTS)
						{
							// let the client know he's out of ammo
#ifdef SP_GAME
							G_AddEvent(p_veh->m_pPilot, EV_NOAMMO, weapon_num);
						}
					}
				}
				else
				{
					vec3_t dir = {};
					vec3_t start = {};
					//have enough ammo to shoot
					//do the firing
					//WP_CalcVehMuzzle(ent, i);
					VectorCopy(p_veh->m_Muzzles[i].m_vMuzzlePos, start);
					VectorCopy(p_veh->m_Muzzles[i].m_vMuzzleDir, dir);
#else
							G_AddEvent((gentity_t*)p_veh->m_pPilot, EV_NOAMMO, weapon_num);
						}
					}
				}
				else
				{
					vec3_t dir = { 0 };
					vec3_t start = { 0 };
					//have enough ammo to shoot
					//do the firing
					WP_CalcVehMuzzle(ent, i);
					VectorCopy(p_veh->m_vMuzzlePos[i], start);
					VectorCopy(p_veh->m_vMuzzleDir[i], dir);
#endif
					if (WP_VehCheckTraceFromCamPos(ent, start, dir))
					{
						//auto-aim at whatever crosshair would be over from camera's point of view (if closer)
					}
#ifdef SP_GAME
					else if (aimCorrect)
					{
						//auto-aim the missile at the crosshair if there's anything there
						trace_t trace;
#else
					else if (aim_correct)
					{
						//auto-aim the missile at the crosshair if there's anything there
						trace_t trace = { 0 };
#endif
						vec3_t end = { 0 };
						vec3_t ang = { 0 };
						vec3_t fixedDir = { 0 };

						if (p_veh->m_pVehicleInfo->type == VH_SPEEDER)
						{
							VectorSet(ang, 0.0f, p_veh->m_vOrientation[1], 0.0f);
						}
						else
						{
							VectorCopy(p_veh->m_vOrientation, ang);
						}
						AngleVectors(ang, fixedDir, NULL, NULL);
#ifdef SP_GAME
						//VectorMA( ent->currentOrigin, 32768, dir, end );
						VectorMA(ent->currentOrigin, 8192, dir, end);
#else
						VectorMA(ent->r.currentOrigin, 32768, fixedDir, end);
#endif
						//VectorMA( ent->r.currentOrigin, 8192, dir, end );
						SHR_Trace(&trace, ent->SHR_currentOrigin, vec3_origin, vec3_origin, end, ent->s.number, MASK_SHOT);
						if (trace.fraction < 1.0f && !trace.allsolid && !trace.startsolid)
						{
							vec3_t newEnd = { 0 };
							VectorCopy(trace.endpos, newEnd);
							WP_VehLeadCrosshairVeh(&g_entities[trace.entityNum], newEnd, fixedDir, start, dir);
						}
					}

#ifdef SP_GAME
					//play the weapon's muzzle effect if we have one
					//(on the muzzle's tag, as MP does, so that the firing sound goes with the ship)
					if (vehWeapon->iMuzzleFX)
					{
						G_PlayEffect(vehWeapon->iMuzzleFX, ent->playerModel, p_veh->m_iMuzzleTag[i], ent->s.number,
							p_veh->m_Muzzles[i].m_vMuzzlePos, 0, qtrue);
					}
					WP_FireVehicleWeapon(ent, start, dir, vehWeapon, qfalse);
#else
					//play the weapon's muzzle effect if we have one
					//NOTE: just need MAX_VEHICLE_MUZZLES bits for this... should be cool since it's currently 12 and we're sending it in 16 bits
					muzzles_fired |= 1 << i;

					missile = WP_FireVehicleWeapon(ent, start, dir, vehWeapon, alt_fire, qfalse);
					if (vehWeapon->fHoming)
					{
						//clear the rocket lock entity *after* all muzzles have fired
						clear_rocket_lock_entity = qtrue;
					}
#endif
				}

				if (linkedFiring)
				{
					//we're linking the weapon, so continue on and fire all appropriate muzzles
					continue;
				}
				//else just firing one
				//take the ammo, set the next muzzle and set the delay on it
				if (numMuzzles > 1)
				{
					//more than one, look for it
					int nextMuzzle = p_veh->weaponStatus[weapon_num].nextMuzzle;
#ifdef SP_GAME
					while (true)
					{
#else
					while (1)
					{
#endif
						nextMuzzle++;
						if (nextMuzzle >= MAX_VEHICLE_MUZZLES)
						{
							nextMuzzle = 0;
						}
						if (nextMuzzle == p_veh->weaponStatus[weapon_num].nextMuzzle)
						{
							//WTF?  Wrapped without finding another valid one!
							break;
						}
						if (p_veh->m_pVehicleInfo->weapMuzzle[nextMuzzle] == vehweapon_index)
						{
							//this is the next muzzle for this weapon
							p_veh->weaponStatus[weapon_num].nextMuzzle = nextMuzzle;
							break;
						}
					}
				} //else, just stay on the one we just fired
				//set the delay on the next muzzle
#ifdef SP_GAME
				p_veh->m_Muzzles[p_veh->weaponStatus[weapon_num].nextMuzzle].m_iMuzzleWait = level.time + delay;
#else
				p_veh->m_iMuzzleWait[p_veh->weaponStatus[weapon_num].nextMuzzle] = level.time + delay;
#endif
				//take away the ammo
				p_veh->weaponStatus[weapon_num].ammo -= vehWeapon->iAmmoPerShot;
				//NOTE: in order to send the vehicle's ammo info to the client, we copy the ammo into the first 2 ammo slots on the vehicle NPC's client->ps.ammo array
#ifdef SP_GAME
				if (p_veh->m_pParentEntity && p_veh->m_pParentEntity->client)
				{
					p_veh->m_pParentEntity->client->ps.ammo[weapon_num] = p_veh->weaponStatus[weapon_num].ammo;
				}
				//done!
				//we'll get in here again next frame and try the next muzzle...
				//return;
				return;
#else
				if (p_veh->m_pParentEntity && ((gentity_t*)p_veh->m_pParentEntity)->client)
				{
					((gentity_t*)p_veh->m_pParentEntity)->client->ps.ammo[weapon_num] = p_veh->weaponStatus[weapon_num].
						ammo;
				}
				//done!
				//we'll get in here again next frame and try the next muzzle...
				//return;
				goto tryFire;
#endif
			}
		}
		//we went through all the muzzles, so apply the cumulative delay and ammo cost
		if (cumulativeAmmo)
		{
			//taking ammo one shot at a time
			//take the ammo
			p_veh->weaponStatus[weapon_num].ammo -= cumulativeAmmo;
			//NOTE: in order to send the vehicle's ammo info to the client, we copy the ammo into the first 2 ammo slots on the vehicle NPC's client->ps.ammo array
#ifdef SP_GAME
			if (p_veh->m_pParentEntity && p_veh->m_pParentEntity->client)
			{
				p_veh->m_pParentEntity->client->ps.ammo[weapon_num] = p_veh->weaponStatus[weapon_num].ammo;
#else
			if (p_veh->m_pParentEntity && ((gentity_t*)p_veh->m_pParentEntity)->client)
			{
				((gentity_t*)p_veh->m_pParentEntity)->client->ps.ammo[weapon_num] = p_veh->weaponStatus[weapon_num].ammo;
#endif
			}
		}
		if (cumulativeDelay)
		{
			//we linked muzzles so we need to apply the cumulative delay now, to each of the linked muzzles
			for (i = 0; i < MAX_VEHICLE_MUZZLES; i++)
			{
				if (p_veh->m_pVehicleInfo->weapMuzzle[i] != vehweapon_index)
				{
					//this muzzle doesn't match the weapon we're trying to use
					continue;
				}
				//apply the cumulative delay
#ifdef SP_GAME
				p_veh->m_Muzzles[i].m_iMuzzleWait = level.time + cumulativeDelay;
			}
		}
	}
}

static void WP_FireScepter(gentity_t* ent, qboolean alt_fire)
{
	//just a straight beam
	vec3_t start = {}, end = {};
	trace_t tr;
	constexpr float shot_range = 8192;
	qboolean render_impact = qtrue;

	VectorCopy(muzzle, start);
	WP_TraceSetStart(ent, start);

	WP_MissileTargetHint(ent, start, forward_vec);
	VectorMA(start, shot_range, forward_vec, end);

	gi.trace(&tr, start, nullptr, nullptr, end, ent->s.number, MASK_SHOT, G2_RETURNONHIT, 10);
	gentity_t* traceEnt = &g_entities[tr.entityNum];

	if (tr.surfaceFlags & SURF_NOIMPACT)
	{
		render_impact = qfalse;
	}

	// always render a shot beam, doing this the old way because I don't much feel like overriding the effect.
	gentity_t* tent = G_TempEntity(tr.endpos, EV_DISRUPTOR_MAIN_SHOT);
	tent->svFlags |= SVF_BROADCAST;
	VectorCopy(muzzle, tent->s.origin2);

	if (render_impact)
	{
		if (tr.entityNum < ENTITYNUM_WORLD && traceEnt->takedamage)
		{
			constexpr int damage = 1;
			// Create a simple impact type mark that doesn't last long in the world
			G_PlayEffect(G_EffectIndex("disruptor/flesh_impact"), tr.endpos, tr.plane.normal);

			const int hit_loc = G_GetHitLocFromTrace(&tr, MOD_DISRUPTOR);
			G_Damage(traceEnt, ent, ent, forward_vec, tr.endpos, damage, DAMAGE_EXTRA_KNOCKBACK, MOD_DISRUPTOR, hit_loc);
		}
		else
		{
			G_PlayEffect(G_EffectIndex("disruptor/wall_impact"), tr.endpos, tr.plane.normal);
		}
	}
}

extern qboolean G_ControlledByPlayer(const gentity_t* self);
#else
				p_veh->m_iMuzzleWait[i] = level.time + cumulativeDelay;
			}
		}
	}

tryFire:
	if (clear_rocket_lock_entity)
	{
		//hmm, should probably clear that anytime any weapon fires?
		ent->client->ps.rocketLockIndex = ENTITYNUM_NONE;
		ent->client->ps.rocketLockTime = 0;
		ent->client->ps.rocketTargetTime = 0;
	}

	if (vehWeapon && muzzles_fired > 0)
	{
		G_VehMuzzleFireFX(ent, missile, muzzles_fired);
	}
}
#endif

static qboolean doesnot_drain_mishap(const gentity_t* ent)
{
	switch (ent->s.weapon)
	{
	case WP_STUN_BATON:
	case WP_MELEE:
	case WP_SABER:
	case WP_THERMAL:
	case WP_TRIP_MINE:
	case WP_DET_PACK:
	case WP_EMPLACED_GUN:
#ifdef SP_GAME
	case WP_ATST_MAIN:
	case WP_ATST_SIDE:
	case WP_SBD_PISTOL:
	case WP_WRIST_BLASTER:
	case WP_BOT_LASER:
	case WP_TURRET:
	case WP_TIE_FIGHTER:
	case WP_TUSKEN_STAFF:
	case WP_TUSKEN_RIFLE:
	case WP_SCEPTER:
	case WP_JAWA:
	case WP_NOGHRI_STICK:
	case WP_RAPID_FIRE_CONC:
#else
	case WP_TURRET:
#endif
		return qtrue;
	default:;
	}
	return qfalse;
}

static void G_AddBlasterAttackChainCount(const gentity_t* ent, int amount)
{
#ifdef SP_GAME
	if (ent->s.clientNum >= MAX_CLIENTS)
	{
#else
	if (ent->r.svFlags & SVF_BOT)
	{
		return;
	}
	if (ent->NPC && !G_ViewEntityController(ent))
	{
#endif
		return; // (2026-12-22) as SP: an NPC's gun doesn't overheat (two or three misfires, and pain, every 28 shots)
	}

	if (!WalkCheck(ent))
	{
		if (amount > 0)
		{
			amount *= 2;
		}
		else
		{
			amount = amount * .5f;
		}
	}

	ent->client->ps.BlasterAttackChainCount += amount;

	if (ent->client->ps.BlasterAttackChainCount < BLASTERMISHAPLEVEL_NONE)
	{
		ent->client->ps.BlasterAttackChainCount = BLASTERMISHAPLEVEL_NONE;
	}
	else if (ent->client->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_MAX)
	{
		ent->client->ps.BlasterAttackChainCount = BLASTERMISHAPLEVEL_MAX;
	}
}

#ifdef SP_GAME
// NPC gunners: shoot from the muzzle at the enemy's chest, instead of along the view angles.
// The view angles point from the NPC's eyes at the enemy's eyes. Fired from the gun, which is beside and below
// the eyes, that line passes just beside the enemy's head: even at point blank range a stormtrooper missed a
// target that stood still most of the time.
// The aim error is an angle, so the miss distance grows with the range: the closer the target, the more shots
// hit. It depends on the NPC's aim (currentAim: up to its "aim" stat, building up while it keeps a clear shot,
// dropping when it loses sight of the enemy) and on the skill level. The weapon's own spread comes on top.
constexpr float NPC_AIM_ERROR_BASE = 0.4f;      // degrees, with the best aim
constexpr float NPC_AIM_ERROR_PER_POINT = 0.3f; // degrees more for every point of aim below 6
constexpr float NPC_AIM_ERROR_MAX = 5.0f;       // degrees
constexpr float NPC_AIM_CORRECT_YAW = 20.0f;    // only correct the aim when already facing the enemy this closely
constexpr float NPC_AIM_CORRECT_PITCH = 45.0f;

extern cvar_t* g_aimConverge;
static qboolean WP_NPCAimsGun(const int weapon)
{
	switch (weapon)
	{
	case WP_NONE:
	case WP_SABER:
	case WP_MELEE:
	case WP_STUN_BATON:
	case WP_TUSKEN_STAFF:
	case WP_SCEPTER:
	case WP_THERMAL:
	case WP_TRIP_MINE:
	case WP_DET_PACK:
	case WP_DISRUPTOR: //snipers have their own aiming (AI_Sniper)
	case WP_ROCKET_LAUNCHER:
	case WP_CONCUSSION:
	case WP_RAPID_FIRE_CONC:
	case WP_ATST_MAIN:
	case WP_ATST_SIDE:
	case WP_EMPLACED_GUN:
	case WP_BOT_LASER:
	case WP_TURRET:
	case WP_TIE_FIGHTER:
		return qfalse;
	default:
		return qtrue;
	}
}

// Call after the muzzle point is known: replaces forward_vec (and vright_vec, up).
static void WP_NPCAimAtEnemy(const gentity_t* ent)
{
	if (!ent->NPC || !ent->enemy || ent->s.number < MAX_CLIENTS || G_ControlledByPlayer(ent) || !WP_NPCAimsGun(ent->s.weapon))
	{
		return;
	}

	const gentity_t* enemy = ent->enemy;
	vec3_t target = {};
	if (enemy->client)
	{
		//chest height: about two thirds up the body
		VectorCopy(enemy->currentOrigin, target);
		target[2] += enemy->mins[2] + (enemy->maxs[2] - enemy->mins[2]) * 0.65f;
	}
	else
	{
		VectorAdd(enemy->absmin, enemy->absmax, target);
		VectorScale(target, 0.5f, target);
	}

	vec3_t to_enemy = {}, aim_angles = {}, view_angles = {};
	VectorSubtract(target, muzzle, to_enemy);
	if (VectorNormalize(to_enemy) < 1.0f)
	{
		return;
	}
	vectoangles(to_enemy, aim_angles);
	vectoangles(forward_vec, view_angles);

	//this corrects the aim of an NPC that is facing its enemy: it does not let one hit what it is not looking at
	// (g_aimConverge: "facing" is judged from his EYES. From the muzzle, a gun held far from the eyes - another stance,
	// a gait clip - is more than the limit off at close range, and the shot then went along the view angles past the
	// enemy; DH 2026-12-01)
	vec3_t face_angles = {};
	VectorCopy(aim_angles, face_angles);
	if (g_aimConverge && g_aimConverge->integer && ent->client)
	{
		vec3_t from_eyes = {};
		VectorSubtract(target, ent->client->renderInfo.eyePoint, from_eyes);
		if (VectorNormalize(from_eyes) >= 1.0f)
		{
			vectoangles(from_eyes, face_angles);
		}
	}
	// (either line within the limits is "facing": the eyes' or, as before, the muzzle's - a figure without a head
	// bolt has its origin, its feet, as the eye point)
	if ((fabs(AngleDelta(face_angles[YAW], view_angles[YAW])) > NPC_AIM_CORRECT_YAW
		|| fabs(AngleDelta(face_angles[PITCH], view_angles[PITCH])) > NPC_AIM_CORRECT_PITCH)
		&& (fabs(AngleDelta(aim_angles[YAW], view_angles[YAW])) > NPC_AIM_CORRECT_YAW
			|| fabs(AngleDelta(aim_angles[PITCH], view_angles[PITCH])) > NPC_AIM_CORRECT_PITCH))
	{
		return;
	}

	float error = NPC_AIM_ERROR_BASE + static_cast<float>(6 - ent->NPC->currentAim) * NPC_AIM_ERROR_PER_POINT;
	if (g_spskill->integer == 0)
	{
		error *= 1.5f;
	}
	else if (g_spskill->integer >= 2)
	{
		error *= 0.75f;
	}
	if (error < NPC_AIM_ERROR_BASE * 0.75f)
	{
		error = NPC_AIM_ERROR_BASE * 0.75f;
	}
	else if (error > NPC_AIM_ERROR_MAX)
	{
		error = NPC_AIM_ERROR_MAX;
	}

	aim_angles[PITCH] += Q_flrand(-1.0f, 1.0f) * error;
	aim_angles[YAW] += Q_flrand(-1.0f, 1.0f) * error;
	AngleVectors(aim_angles, forward_vec, vright_vec, up);
}
#else
/*
===============
FireWeapon
===============
*/
int BG_EmplacedView(vec3_t base_angles, vec3_t angles, float* new_yaw, float constraint);
#endif

extern void FireOverheatFail(gentity_t* ent);
#ifdef SP_GAME
//---------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------------
// A PLAYER'S SHOT GOES AT WHAT IS IN THE MIDDLE OF THE SCREEN (DH 2026-12-01; g_aimConverge 1, 0 = as before).
// FireWeapon starts a shot at the gun's muzzle in the pose of the moment and used to send it along the view angles:
// the camera's direction put on the muzzle. With the gun held lower, further to the side or in a gait clip the
// shot flew past what he aimed at by that offset, and the crosshair wandered with the gun. Now the point he aims at
// is found first (a ray through the middle of the screen), and the shot flies from the muzzle AT that point - so
// any animation can hold the gun as it likes. What follows in the weapon functions (spread for running, walking,
// the blaster mishap levels, alt fire ...) is added to this direction as it was to the view direction.
// ---------------------------------------------------------------------------------------------------------------
// The guns whose shots a PLAYER aims this way: the NPCs' list (WP_NPCAimsGun) and the three it leaves out because NPCs
// have their own aiming for them - for the player they fly / trace straight like the others.
static qboolean WP_PlayerAimsGun(const int weapon)
{
	switch (weapon)
	{
	case WP_DISRUPTOR:
	case WP_ROCKET_LAUNCHER:
	case WP_CONCUSSION:
	case WP_RAPID_FIRE_CONC:
		return qtrue;
	default:
		return WP_NPCAimsGun(weapon);
	}
}

extern bool in_camera;
constexpr float AIM_CONVERGE_RANGE = 8192.0f;
constexpr float AIM_CONVERGE_MIN_AHEAD = 48.0f; // a target nearer than this ahead of the muzzle: the view direction as before
constexpr float AIM_CONVERGE_MIN_DOT = 0.819f;  // the muzzle's line to the target more than 35 degrees off the view: as before

// The ray a player (or a figure he controls) aims with. qfalse: no convergence for this figure / gun right now.
// Used by FireWeapon and by the crosshair (cg_draw.cpp), so both always mean the same point.
qboolean WP_PlayerAimRay(const gentity_t* ent, vec3_t start, vec3_t dir)
{
	if (!g_aimConverge || !g_aimConverge->integer || !ent || !ent->client || in_camera)
	{
		return qfalse;
	}
	if (ent->s.number >= MAX_CLIENTS && !G_ControlledByPlayer(ent))
	{
		return qfalse; // NPCs: WP_NPCAimAtEnemy
	}
	if (!WP_PlayerAimsGun(ent->s.weapon) || G_IsRidingVehicle(ent))
	{
		return qfalse; // thrown / placed / locked-on things, the sniper scope, vehicles and turrets keep their own aim
	}
	vec3_t eye = {}, view_dir = {};
	VectorCopy(ent->client->renderInfo.eyePoint, eye);
	AngleVectors(ent->client->ps.viewangles, view_dir, nullptr, nullptr);
	VectorCopy(eye, start);
	VectorCopy(view_dir, dir);
	// the camera, when it is his own view: within 15 degrees of where he looks and no further than 400 units from his
	// eyes (a security camera, a remote view or a frame before the first picture is not)
	if (VectorLengthSquared(cg.refdef.viewaxis[0]) > 0.5f && DotProduct(cg.refdef.viewaxis[0], view_dir) > 0.966f
		&& DistanceSquared(cg.refdef.vieworg, eye) < 400.0f * 400.0f)
	{
		vec3_t to_eye = {};
		VectorCopy(cg.refdef.viewaxis[0], dir);
		VectorSubtract(eye, cg.refdef.vieworg, to_eye);
		// level with the figure: a third person camera is behind him, and what stands between it and him is not his target
		float level_with = DotProduct(to_eye, dir);
		if (level_with < 0.0f)
		{
			level_with = 0.0f;
		}
		VectorMA(cg.refdef.vieworg, level_with, dir, start);
		if (level_with > 0.0f)
		{
			// that point can sit in a low ceiling or a wall beside him: then from the camera itself, or from his eyes
			trace_t tr;
			gi.trace(&tr, start, vec3_origin, vec3_origin, start, ent->s.number, MASK_SOLID, static_cast<EG2_Collision>(0), 0);
			if (tr.startsolid || tr.allsolid)
			{
				VectorCopy(eye, start);
			}
		}
	}
	return qtrue;
}

// Call after the muzzle point is known (and muzzle2, where a second gun fires from its own): replaces forward_vec
// (and vright_vec, up) by the direction from the muzzle to what the player aims at.
static void WP_PlayerAimAtCrosshair(const gentity_t* ent)
{
	vec3_t start = {}, dir = {}, end = {}, from = {}, to_target = {}, aim_angles = {};
	if (!WP_PlayerAimRay(ent, start, dir))
	{
		return;
	}
	trace_t tr;
	VectorMA(start, AIM_CONVERGE_RANGE, dir, end);
	gi.trace(&tr, start, vec3_origin, vec3_origin, end, ent->s.number, MASK_SHOT, static_cast<EG2_Collision>(0), 0);
	if (tr.startsolid || tr.allsolid)
	{
		return;
	}
	VectorCopy(muzzle, from);
	if (!cg_trueguns.integer && !cg.renderingThirdPerson && ent->weaponModel[1] > 0 && DistanceSquared(muzzle, muzzle2) < 48.0f * 48.0f)
	{
		// first person with two guns: every other shot starts at muzzle2 with this same direction - aim from between them
		VectorAdd(muzzle, muzzle2, from);
		VectorScale(from, 0.5f, from);
	}
	VectorSubtract(tr.endpos, from, to_target);
	const float ahead = DotProduct(to_target, dir);
	if (ahead < AIM_CONVERGE_MIN_AHEAD || VectorNormalize(to_target) < 1.0f || DotProduct(to_target, dir) < AIM_CONVERGE_MIN_DOT)
	{
		return; // right at the muzzle or far off to the side of it: the view direction as before
	}
	vectoangles(to_target, aim_angles);
	AngleVectors(aim_angles, forward_vec, vright_vec, up);
}

// ---------------------------------------------------------------------------------------------------------------
// AI clips and reloads (2026-10-31, DH: enemies should stop to reload like real people; see weapons.h). Gunner NPCs
// count the shots of their clip (FireWeapon -> G_AIClipShot). When it is empty they reload for the gun's reload time:
// no firing (ps.weaponTime + shotTime), BOTH_RELOAD, the reload sound, a duck (the "duck" timer the gunner AI already
// obeys while standing) or a run to a cover combat point close by, and now and then a "cover me" callout.
// Clip sizes and reload times come from the weapon variant (the gun data) or the stock gun defaults (BG_WeaponClipShots).
// The reserve ammo stays as before (NPCs top it up). g_aiReload 0 = the old endless fire; g_aiClipScale x every clip.
// ---------------------------------------------------------------------------------------------------------------
extern cvar_t* g_aiReload;
extern cvar_t* g_aiClipScale;
extern qboolean PM_HasAnimation(const gentity_t* ent, int animation);
#else
extern qboolean PM_ReloadAnim(int anim);
extern qboolean PM_WeponRestAnim(int anim);
extern qboolean PM_PainAnim(int anim);
extern void NPC_SetAnim(gentity_t* ent, int setAnimParts, int anim, int setAnimFlags);
extern void G_SoundOnEnt(gentity_t* ent, soundChannel_t channel, const char* sound_path);

//---------------------------------------------------------
static void WP_FireDroideka(gentity_t* ent, const qboolean alt_fire)
//---------------------------------------------------------
{// the droideka's twin arm blasters (from MovieDuels SP): the arms fire in turn
	static qboolean droideka_left_arm[MAX_GENTITIES];
	vec3_t angs = { 0 }, dir = { 0 }, start = { 0 };
	int damage = BLASTER_DAMAGE;

	droideka_left_arm[ent->s.number] = droideka_left_arm[ent->s.number] ? qfalse : qtrue;
	vectoangles(droideka_left_arm[ent->s.number] ? forward2 : forward, angs);

	if (ent->s.eType == ET_NPC || ent->r.svFlags & SVF_BOT)
	{// a little spread, and the NPC blaster damage (Missions: SP's droideka hits where it aims, 2026-12-23)
		const float spread = WP_MissionNPCShot(ent) ? 0.0f : alt_fire ? BLASTER_ALT_SPREAD : BLASTER_MAIN_SPREAD;

		angs[PITCH] += Q_flrand(-1.0f, 1.0f) * spread;
		angs[YAW] += Q_flrand(-1.0f, 1.0f) * spread;

		if (g_npcspskill.integer == 0)
		{
			damage = BLASTER_NPC_DAMAGE_EASY;
		}
		else if (g_npcspskill.integer == 1)
		{
			damage = BLASTER_NPC_DAMAGE_NORMAL;
		}
		else
		{
			damage = BLASTER_NPC_DAMAGE_HARD;
		}
	}

	AngleVectors(angs, dir, NULL, NULL);

	VectorCopy(droideka_left_arm[ent->s.number] ? muzzle2 : muzzle, start);
	WP_TraceSetStart(ent, start, vec3_origin, vec3_origin);

	const int velocity = WP_MissionBoltSpeed(ent, BLASTER_VELOCITY, BLASTER_VELOCITY, SPW_NPC_VEL_CUT, SPW_NPC_HARD_VEL_CUT);
	gentity_t* missile = CreateMissile(start, dir, velocity, 10000, ent, alt_fire);

	missile->classname = "blaster_proj";
	missile->s.weapon = WP_DROIDEKA;
	// (Missions: SP's droideka arms - Jango's NPC damage, wp_blaster_rifle.cpp WP_FireDroidekaDualPistolMissile)
	missile->damage = WP_MissionBlasterDamage(ent, damage, alt_fire ? SPW_JANGO_ALT : SPW_JANGO_DAMAGE, JANGO_NPC_DAMAGE_EASY,
		JANGO_NPC_DAMAGE_NORMAL, JANGO_NPC_DAMAGE_HARD);
	missile->dflags = DAMAGE_DEATH_KNOCKBACK;
	missile->methodOfDeath = MOD_BLASTER;
	missile->clipmask = MASK_SHOT | CONTENTS_LIGHTSABER;

	// we don't want it to bounce forever
	missile->bounceCount = 8;
}

// the least used variant of this base weapon among everyone in the game; ties go by the holder's name, so a bot or
// an NPC type tends to get the same gun every time
static int WV_PickVariant(const gentity_t* self, const int weapon)
{
	static int used[MAX_WEAPON_VARIANTS];
	int candidates[MAX_WEAPON_VARIANTS] = { 0 };
	int num_candidates = 0;
	int least = 0x7fffffff;

	memset(used, 0, sizeof used);
	for (int i = 0; i < level.num_entities; i++)
	{
		const gentity_t* other = &g_entities[i];

		if (other == self || !other->inuse || !other->client)
		{
			continue;
		}
		if (other->health <= 0 && other->s.eType == ET_NPC)
		{
			continue; // a dead NPC's gun is free again
		}
		if (other->client->ps.weaponVariant > 0 && other->client->ps.weaponVariant < bgNumWeaponVariants)
		{
			used[other->client->ps.weaponVariant]++;
		}
	}

	for (int v = 1; v < bgNumWeaponVariants; v++)
	{
		if (bgWeaponVariants[v].baseWeapon != BG_WeaponVariantFamily(weapon) || !bgWeaponVariants[v].npcUse)
		{
			continue;
		}
		if (used[v] < least)
		{
			least = used[v];
			num_candidates = 0;
		}
		if (used[v] == least)
		{
			candidates[num_candidates++] = v;
		}
	}
	if (!num_candidates)
	{
		return 0;
	}

	const char* name = self->s.eType == ET_NPC && self->NPC_type ? self->NPC_type : self->client->pers.netname;
	return candidates[(WV_NameHash(name) + (unsigned)self->s.number * (self->s.eType == ET_NPC ? 7u : 0u)) % (unsigned)num_candidates];
}

// every think, before the move (ClientThink_real): gunner bots and NPCs get a variant of the gun in their hand
static void G_GrenadeClientThink(gentity_t* ent);
extern void G_Shop_PlayerThink(gentity_t* ent);
#endif

// ---------------------------------------------------------------------------------------------------------------
// AI clips and reloads (2026-10-31, DH: enemies should stop to reload like real people; see bg_weapons.h). Gunner
// bots and NPCs count the shots of their clip (FireWeapon -> G_AIClipShot). When it is empty they reload for the gun's
// reload time: no firing (ps.weaponTime, NPC shotTime), BOTH_RELOAD, the reload sound; NPCs also duck (the "duck"
// timer the gunner AI obeys while standing) or run to a cover combat point close by, and now and then call out.
// Clip sizes and reload times come from the weapon variant (the gun data) or the stock gun defaults (BG_WeaponClipShots).
// Reserve ammo is unchanged (NPCs top it up, bots as before). g_aiReload 0 = the old endless fire.
// ---------------------------------------------------------------------------------------------------------------
extern void G_AddVoiceEvent(const gentity_t* self, int event, int speak_debounce_time);

#ifdef SP_GAME
constexpr float AI_RELOAD_COVER_DIST = 384.0f; // only run to cover this close
static int aiReloadCalloutTime[TEAM_NUM_TEAMS]; // per team, so a whole squad doesn't shout at once
#else
#define AI_RELOAD_COVER_DIST	384.0f	// NPCs only run to cover this close
static int aiReloadCalloutTime[NPCTEAM_NUM_TEAMS]; // NPC callouts per team, so a whole squad doesn't shout at once
#endif

static qboolean G_AIUsesClips(const gentity_t* ent)
{
#ifdef SP_GAME
	if (!g_aiReload || !g_aiReload->integer || !ent || !ent->client || !ent->NPC)
	{
		return qfalse;
	}
	if (ent->s.number == 0 || G_ControlledByPlayer(ent) || G_IsRidingVehicle(ent))
	{
#else
	if (!g_aiReload.integer || !ent || !ent->client)
	{
		return qfalse;
	}
	if (!ent->NPC && !(ent->r.svFlags & SVF_BOT))
	{
		return qfalse; // real players keep their own rules
	}
	if (ent->client->ps.m_iVehicleNum)
	{
#endif
		return qfalse; // the player keeps the manual reload
	}
	switch (ent->client->NPC_class)
	{
	case CLASS_ATST:
	case CLASS_VEHICLE:
	case CLASS_DROIDEKA: // has its own reload
	case CLASS_GALAKMECH:
	case CLASS_MARK1:
	case CLASS_MARK2:
	case CLASS_PROBE:
	case CLASS_REMOTE:
	case CLASS_SEEKER:
	case CLASS_SENTRY:
	case CLASS_INTERROGATOR:
		return qfalse;
	default:
		break;
	}
	return BG_WeaponClipShots(ent->client->ps.weaponVariant, ent->client->ps.weapon) > 0 ? qtrue : qfalse;
}

static int G_AIClipSize(const gentity_t* ent)
{
	int clip = BG_WeaponClipShots(ent->client->ps.weaponVariant, ent->client->ps.weapon);

#ifdef SP_GAME
	if (g_aiClipScale && g_aiClipScale->value > 0.0f)
	{
#else
	if (g_aiClipScale.value > 0.0f)
	{
#endif
		clip = (int)(clip * SHR_CVAR(g_aiClipScale).value + 0.5f);
	}
	return clip < 1 ? 1 : clip;
}

extern void G_GunStancePlay(gentity_t* ent, int clip); // bg_pmove.cpp

static void G_AIStartReload(gentity_t* ent)
{
	gclient_t* client = ent->client;
	const int reload_time = BG_WeaponReloadTime(client->ps.weaponVariant, client->ps.weapon);

	ent->aiClipShots = 0;

	// no shooting until the reload is done
	if (client->ps.weaponTime < reload_time)
	{
		client->ps.weaponTime = reload_time;
	}
#ifdef SP_GAME
	client->ps.weaponstate = WEAPON_RELOADING;
	ent->NPC->shotTime = level.time + reload_time;
#endif

	// stop aiming down the gun
	client->ps.communicatingflags &= ~(1u << CF_AIMINGGUN);
	client->IsAiming = qfalse;

#ifdef SP_GAME
	if (PM_HasAnimation(ent, BOTH_RELOAD))
	{
#else
	if (BG_HasAnimation(ent->localAnimIndex, BOTH_RELOAD))
	{
#endif
		NPC_SetAnim(ent, SETANIM_TORSO, BOTH_RELOAD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
	}
	{
		G_GunStancePlay(ent, 4); // GUNCLIP_RELOAD: standing in a gun stance, the weapon set's whole-body reload (g_gunStance)
	}
	G_SoundOnEnt(ent, CHAN_WEAPON, "sound/weapons/reload.mp3");

#ifndef SP_GAME
	if (!ent->NPC)
	{
		return; // bots: the bot AI keeps strafing as it does
	}
	ent->NPC->shotTime = level.time + reload_time;
	if (ent->NPC->shotTime < ent->attackDebounceTime)
	{
		// (2026-12-22) as SP, where the gun stays in WEAPON_RELOADING until he may attack again (PM_Weapon): a slow gun's
		// pause isn't cut short by the reload
		ent->NPC->shotTime = ent->attackDebounceTime;
	}
#endif

	// get down while reloading (the gunner AI crouches while this runs and it isn't moving)
	TIMER_Set(ent, "duck", reload_time);

	// cover close by (maps with combat points): run there while reloading
	// (2026-12-22) not who a script told not to chase (SET_CHASE_ENEMIES false: a guard who is to stay at his post): like all
	// combat points it is not for him, and he never came back from there. He gets down where he is.
	if (ent->enemy && level.numCombatPoints > 0 && ent->NPC->combatPoint == -1 && ent->NPC->scriptFlags & SCF_CHASE_ENEMIES)
	{
		vec3_t here = { 0 };
#ifndef SP_GAME
		int cp = 0;
#endif

		VectorCopy(ent->SHR_currentOrigin, here);
		SaveNPCGlobals();
		SetNPCGlobals(ent);

#ifdef SP_GAME
		const int cp = NPC_FindCombatPoint(ent->currentOrigin, ent->enemy->currentOrigin, here,
			CP_COVER | CP_AVOID_ENEMY | CP_HAS_ROUTE, 0, -1);
#else
		cp = NPC_FindCombatPoint(ent->r.currentOrigin, ent->enemy->r.currentOrigin, here,
			CP_COVER | CP_AVOID_ENEMY | CP_HAS_ROUTE, 0, -1);
#endif

		if (cp != -1 && DistanceSquared(level.combatPoints[cp].origin, ent->SHR_currentOrigin) <
			AI_RELOAD_COVER_DIST * AI_RELOAD_COVER_DIST)
		{
			vec3_t cover = { 0 };

			VectorCopy(level.combatPoints[cp].origin, cover);
			NPC_SetCombatPoint(cp);
#ifdef SP_GAME
			NPC_SetMoveGoal(ent, cover, 8, qtrue, cp);
#else
			NPC_SetMoveGoal(ent, cover, 8, qtrue, cp, NULL);
#endif
			TIMER_Set(ent, "verifyCP", reload_time + 1000);
			TIMER_Set(ent, "roamTime", reload_time + 1000);
		}
		RestoreNPCGlobals();
	}

	// "cover me!" now and then
#ifdef SP_GAME
	const int team = client->playerTeam;
	if (team > TEAM_FREE && team < TEAM_NUM_TEAMS)
	{
#else
	{
		const int team = ent->client->playerTeam;

		if (team > NPCTEAM_FREE && team < NPCTEAM_NUM_TEAMS)
		{
#endif
		if (aiReloadCalloutTime[team] > level.time + 20000)
		{
			aiReloadCalloutTime[team] = 0; // a new level
		}
		if (aiReloadCalloutTime[team] < level.time && Q_irand(0, 1))
		{
			G_AddVoiceEvent(ent, Q_irand(EV_COVER1, EV_COVER5), 3000);
			aiReloadCalloutTime[team] = level.time + Q_irand(6000, 10000);
		}
	}
}
#ifndef SP_GAME
}
#endif

// a gunner NPC fired a shot: count it, reload when the clip is empty
static void G_AIClipShot(gentity_t* ent, const qboolean alt_fire)
{
#ifndef SP_GAME
	int cost = 1;
#endif
	if (!G_AIUsesClips(ent))
	{
		return;
	}
	if (ent->aiClipWeapon != ent->client->ps.weapon)
	{
		ent->aiClipWeapon = ent->client->ps.weapon; // a fresh clip with a new gun
		ent->aiClipShots = 0;
	}

#ifdef SP_GAME
	int cost = 1;
#endif
	if (alt_fire)
	{
		// big alt shots use more of the clip
		const weaponData_t* wd = &weaponData[ent->client->ps.weapon];
		if (wd->energyPerShot > 0 && wd->altEnergyPerShot > wd->energyPerShot)
		{
			cost = wd->altEnergyPerShot / wd->energyPerShot;
			if (cost > 8)
			{
				cost = 8;
			}
		}
	}
	ent->aiClipShots += cost;

	if (ent->aiClipShots >= G_AIClipSize(ent))
	{
		G_AIStartReload(ent);
	}
}

#ifdef SP_GAME
extern void G_GunStanceReloadClip(gentity_t* ent); // bg_pmove.cpp
#else
/*
-------------------------
SP's AT-ST weapons (2026-12-11, SJE SP wp_atst.cpp + weapons.h): the AT-ST NPC's main cannons and side guns. As SP,
the shot leaves the gun's own tag on the AT-ST model (main: *flash1 / *flash2 in turn, side blaster: *flash3, side
rocket: *flash4) and an NPC aims it at its enemy; damage, speed and splash are SP's (NPC damage by g_npcspskill).
-------------------------
*/
#define ATST_MAIN_VEL						4000
#define ATST_MAIN_DAMAGE					25
#define ATST_MAIN_SIZE						3
#define ATST_SIDE_MAIN_DAMAGE				75
#define ATST_SIDE_MAIN_VELOCITY				1300
#define ATST_SIDE_MAIN_NPC_DAMAGE_EASY		30
#define ATST_SIDE_MAIN_NPC_DAMAGE_NORMAL	40
#define ATST_SIDE_MAIN_NPC_DAMAGE_HARD		50
#define ATST_SIDE_MAIN_SIZE					4
#define ATST_SIDE_MAIN_SPLASH_DAMAGE		10
#define ATST_SIDE_MAIN_SPLASH_RADIUS		16
#define ATST_SIDE_ALT_VELOCITY				1100
#define ATST_SIDE_ALT_NPC_VELOCITY			600
#define ATST_SIDE_ALT_DAMAGE				130
#define ATST_SIDE_ROCKET_NPC_DAMAGE_EASY	30
#define ATST_SIDE_ROCKET_NPC_DAMAGE_NORMAL	50
#define ATST_SIDE_ROCKET_NPC_DAMAGE_HARD	90
#define ATST_SIDE_ALT_SPLASH_DAMAGE			130
#define ATST_SIDE_ALT_SPLASH_RADIUS			200
#define ATST_SIDE_ALT_ROCKET_SIZE			5
#define ATST_SIDE_ALT_ROCKET_SPLASH_SCALE	0.5f

// the shot's start at the AT-ST's gun tag, aimed at its enemy (an NPC) or along its view; qfalse: muzzle / forward stay
static qboolean WP_ATSTMuzzle(gentity_t* ent, const char* tag, vec3_t start, vec3_t dir)
{
	mdxaBone_t m = { 0 };
	vec3_t angles = { 0 };
	int bolt;

	if (!ent->client || ent->client->NPC_class != CLASS_ATST || !ent->ghoul2)
	{
		return qfalse;
	}
	bolt = trap->G2API_AddBolt(ent->ghoul2, 0, tag);
	if (bolt < 0)
	{
		return qfalse;
	}
	VectorSet(angles, 0.0f, ent->client->ps.viewangles[YAW], 0.0f);
	if (!trap->G2API_GetBoltMatrix(ent->ghoul2, 0, bolt, &m, angles, ent->client->ps.origin, level.time, NULL,
		(float*)ent->modelScale))
	{
		return qfalse;
	}
	start[0] = m.matrix[0][3];
	start[1] = m.matrix[1][3];
	start[2] = m.matrix[2][3];
	if (ent->NPC && ent->enemy && ent->enemy->inuse)
	{
		vec3_t target;

		VectorCopy(ent->enemy->r.currentOrigin, target);
		target[2] += (ent->enemy->r.mins[2] + ent->enemy->r.maxs[2]) * 0.5f;
		VectorSubtract(target, start, dir);
		if (VectorNormalize(dir) > 0.0f)
		{
			return qtrue;
		}
	}
	VectorCopy(forward, dir);
	return qtrue;
}

static void WP_ATSTMainFire(gentity_t* ent)
{
	static int barrel; // the two cannons in turn
	vec3_t start, dir;
	float vel = ATST_MAIN_VEL;

	VectorCopy(muzzle, start);
	VectorCopy(forward, dir);
	WP_ATSTMuzzle(ent, barrel++ & 1 ? "*flash2" : "*flash1", start, dir);
	if (ent->s.number < MAX_CLIENTS && !ent->NPC)
	{
		vel *= 1.6f; // SP: a player shoots faster
	}

	gentity_t* missile = CreateMissile(start, dir, vel, 10000, ent, qfalse);

	missile->classname = "atst_main_proj";
	missile->s.weapon = WP_ATST_MAIN;
	missile->damage = ATST_MAIN_DAMAGE;
	missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK;
	missile->methodOfDeath = MOD_TURBLAST;
	missile->clipmask = MASK_SHOT;
	VectorSet(missile->r.maxs, ATST_MAIN_SIZE, ATST_MAIN_SIZE, ATST_MAIN_SIZE);
	VectorScale(missile->r.maxs, -1, missile->r.mins);
	missile->bounceCount = 0;
}

static void WP_ATSTSideFire(gentity_t* ent)
{
	vec3_t start, dir;
	const qboolean npc = ent->NPC ? qtrue : qfalse;

	VectorCopy(muzzle, start);
	VectorCopy(forward, dir);
	WP_ATSTMuzzle(ent, "*flash3", start, dir);

	gentity_t* missile = CreateMissile(start, dir, ATST_SIDE_MAIN_VELOCITY, 10000, ent, qfalse);

	missile->classname = "atst_side_proj";
	missile->s.weapon = WP_ATST_SIDE;
	missile->damage = npc
		? WP_SPSkillDamage(ATST_SIDE_MAIN_NPC_DAMAGE_EASY, ATST_SIDE_MAIN_NPC_DAMAGE_NORMAL, ATST_SIDE_MAIN_NPC_DAMAGE_HARD)
		: ATST_SIDE_MAIN_DAMAGE;
	missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK;
	missile->methodOfDeath = MOD_TURBLAST;
	missile->clipmask = MASK_SHOT;
	missile->splashDamage = (int)(ATST_SIDE_MAIN_SPLASH_DAMAGE * (npc ? 0.6f : 1.0f));
	missile->splashRadius = ATST_SIDE_MAIN_SPLASH_RADIUS;
	missile->splashMethodOfDeath = MOD_TURBLAST;
	VectorSet(missile->r.maxs, ATST_SIDE_MAIN_SIZE, ATST_SIDE_MAIN_SIZE, ATST_SIDE_MAIN_SIZE);
	VectorScale(missile->r.maxs, -1, missile->r.mins);
	missile->bounceCount = 0;
}

static void WP_ATSTSideAltFire(gentity_t* ent)
{
	vec3_t start, dir;
	const qboolean npc = ent->NPC ? qtrue : qfalse;

	VectorCopy(muzzle, start);
	VectorCopy(forward, dir);
	WP_ATSTMuzzle(ent, "*flash4", start, dir);

	gentity_t* missile = CreateMissile(start, dir, npc ? ATST_SIDE_ALT_NPC_VELOCITY : ATST_SIDE_ALT_VELOCITY, 10000, ent,
		qtrue);

	missile->classname = "atst_rocket";
	missile->s.weapon = WP_ATST_SIDE;
	missile->mass = 10;
	missile->damage = npc
		? WP_SPSkillDamage(ATST_SIDE_ROCKET_NPC_DAMAGE_EASY, ATST_SIDE_ROCKET_NPC_DAMAGE_NORMAL,
			ATST_SIDE_ROCKET_NPC_DAMAGE_HARD)
		: ATST_SIDE_ALT_DAMAGE;
	missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK;
	missile->methodOfDeath = MOD_ROCKET;
	missile->splashMethodOfDeath = MOD_ROCKET_SPLASH;
	missile->clipmask = MASK_SHOT;
	missile->splashDamage = (int)(ATST_SIDE_ALT_SPLASH_DAMAGE * (npc ? ATST_SIDE_ALT_ROCKET_SPLASH_SCALE : 1.0f));
	missile->splashRadius = ATST_SIDE_ALT_SPLASH_RADIUS;
	VectorSet(missile->r.maxs, ATST_SIDE_ALT_ROCKET_SIZE, ATST_SIDE_ALT_ROCKET_SIZE, ATST_SIDE_ALT_ROCKET_SIZE);
	VectorScale(missile->r.maxs, -1, missile->r.mins);
	missile->bounceCount = 0;
}
#endif
void FireWeapon(gentity_t* ent, const qboolean alt_fire)
//---------------------------------------------------------
{
#ifdef SP_GAME
	// SAFETY FIX: ent or ent->client may be NULL in edge cases (bad spawns, scripts, vehicles)
	if (ent == nullptr || ent->client == nullptr)
	{
		Com_Printf(S_COLOR_YELLOW "FireWeapon: NULL ent or ent->client\n");
		return;
	}

	float alert = 256;
	const Vehicle_t* p_veh = nullptr;

	// track shots taken for accuracy tracking.
	ent->client->ps.persistant[PERS_ACCURACY_SHOTS]++;

	if (PM_ReloadAnim(ent->client->ps.torsoAnim) || PM_WeponRestAnim(ent->client->ps.torsoAnim))
	{
		return;
	}

	if (ent->weaponfiredelaytime > level.time)
	{
		return;
	}

	if (ent->s.weapon == WP_DROIDEKA && PM_RunningAnim(ent->client->ps.legsAnim))
	{
		return;
	}

	if (ent && ent->client && ent->client->NPC_class == CLASS_DROIDEKA && PM_RunningAnim(ent->client->ps.legsAnim))
	{
		return;
	}

	if (ent && ent->client && ent->client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_FOURTEEN && IsHoldingReloadableGun(ent))
	{
		if (ent->s.number < MAX_CLIENTS || G_ControlledByPlayer(ent))
		{
			FireOverheatFail(ent);
			return;
		}
		else
		{
			if (ent->s.weapon == WP_DROIDEKA)
			{
				NPC_SetAnim(ent, SETANIM_TORSO, BOTH_RELOAD_DEKA, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else
			{
				NPC_SetAnim(ent, SETANIM_TORSO, BOTH_RELOADFAIL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			G_GunStanceReloadClip(ent); // standing in a gun stance: the set's whole-body fail clip (g_gunStance) (MD9 PR #27)
			G_SoundOnEnt(ent, CHAN_WEAPON, "sound/weapons/reloadfail.mp3");
			G_SoundOnEnt(ent, CHAN_VOICE_ATTEN, "*pain25.wav");
			G_Damage(ent, nullptr, nullptr, nullptr, ent->currentOrigin, 2, DAMAGE_NO_ARMOR, MOD_LAVA);
			ent->reloadTime = level.time + fire_deley_time();
			return;
#else
	float alert = 256;

	// SAFETY: prevent NULL dereference (fixes C6011)
	if (ent == NULL || ent->client == NULL)
	{
		Com_Printf(S_COLOR_YELLOW "FireWeapon: ent or ent->client is NULL\n");
		return;
	}

	if (PM_InKnockDown(&ent->client->ps))
	{
		return;
	}

	if (ent->client->ps.userInt3 & (1 << FLAG_FROZEN))
	{
		return;
	}

	if (ent->weaponfiredelaytime > level.time)
	{
		return;
	}

	// track shots taken for accuracy tracking. melee weapons are not tracked.
	if (ent->s.weapon != WP_SABER && ent->s.weapon != WP_STUN_BATON && ent->s.weapon != WP_MELEE)
	{
		if (ent->s.weapon == WP_FLECHETTE)
		{
			ent->client->accuracy_shots += FLECHETTE_SHOTS;
		}
		else
		{
			ent->client->accuracy_shots++;
#endif
		}
	}

	// If this is a vehicle, fire it's weapon and we're done.
	if (ent && ent->client && ent->client->NPC_class == CLASS_VEHICLE)
	{
		FireVehicleWeapon(ent, alt_fire);
		return;
	}

#ifdef SP_GAME
	// set aiming directions
	if (ent && ent->s.weapon == WP_DISRUPTOR && alt_fire)
	{
		if (ent->NPC)
		{
			//snipers must use the angles they actually did their shot trace with
			AngleVectors(ent->lastAngles, forward_vec, vright_vec, up);
		}
	}
	else if (ent && (ent->s.weapon == WP_ATST_SIDE || ent->s.weapon == WP_ATST_MAIN))
	{
		vec3_t muzzle1 = {};

		VectorCopy(ent->client->renderInfo.muzzlePoint, muzzle1);

		if (!ent->s.number)
		{
			//player driving an AT-ST
			//SIGH... because we can't anticipate alt-fire, must calc muzzle here and now
			mdxaBone_t boltMatrix = {};
			int bolt = 0;

			if (ent->client->ps.weapon == WP_ATST_MAIN)
			{
				//FIXME: alt_fire should fire both barrels, but slower?
				if (ent->alt_fire)
				{
					bolt = ent->handRBolt;
				}
				else
				{
					bolt = ent->handLBolt;
				}
			}
			else
			{
				// ATST SIDE weapons
				if (ent->alt_fire)
				{
					if (gi.G2API_GetSurfaceRenderStatus(&ent->ghoul2[ent->playerModel], "head_light_blaster_cann"))
					{
						//don't have it!
						return;
					}
					bolt = ent->genericBolt2;
				}
				else
				{
					if (gi.G2API_GetSurfaceRenderStatus(&ent->ghoul2[ent->playerModel], "head_concussion_charger"))
					{
						//don't have it!
						return;
					}
					bolt = ent->genericBolt1;
				}
			}

			vec3_t yaw_only_angles = { 0, ent->currentAngles[YAW], 0 };
			if (ent->currentAngles[YAW] != ent->client->ps.legsYaw)
			{
				yaw_only_angles[YAW] = ent->client->ps.legsYaw;
			}
			gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, bolt, &boltMatrix, yaw_only_angles, ent->currentOrigin,
				cg.time ? cg.time : level.time, nullptr, ent->s.modelScale);

			// work the matrix axis stuff into the original axis and origins used.
			gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, ent->client->renderInfo.muzzlePoint);
			gi.G2API_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_Y, ent->client->renderInfo.muzzleDir);
			ent->client->renderInfo.mPCalcTime = level.time;

			AngleVectors(ent->client->ps.viewangles, forward_vec, vright_vec, up);
		}
		else if (!ent->enemy)
		{
			//an NPC with no enemy to auto-aim at
			VectorCopy(ent->client->renderInfo.muzzleDir, forward_vec);
		}
		else
		{
			vec3_t angle_to_enemy1 = {};
			vec3_t enemy_org1 = {};
			vec3_t delta1 = {};
			//NPC, auto-aim at enemy
			CalcEntitySpot(ent->enemy, SPOT_HEAD, enemy_org1);

			VectorSubtract(enemy_org1, muzzle1, delta1);

			vectoangles(delta1, angle_to_enemy1);
			AngleVectors(angle_to_enemy1, forward_vec, vright_vec, up);
		}
	}
	else if (ent && ent->client && ent->s.weapon == WP_BOT_LASER && ent->enemy)
	{
		vec3_t delta1 = {}, enemy_org1 = {}, muzzle1 = {};
		vec3_t angle_to_enemy1 = {};

		CalcEntitySpot(ent->enemy, SPOT_HEAD, enemy_org1);
		CalcEntitySpot(ent, SPOT_WEAPON, muzzle1);

		VectorSubtract(enemy_org1, muzzle1, delta1);

		vectoangles(delta1, angle_to_enemy1);
		AngleVectors(angle_to_enemy1, forward_vec, vright_vec, up);
	}
	else
	{
		if ((p_veh = G_IsRidingVehicle(ent)) != nullptr) //riding a vehicle
		{
			//use our muzzleDir, can't use viewangles or vehicle m_vOrientation because we may be animated to shoot left or right...
			if (ent->s.eFlags & EF_NODRAW) //we're inside it
			{
				vec3_t aimAngles = {};
				VectorCopy(ent->client->renderInfo.muzzleDir, forward_vec);
				vectoangles(forward_vec, aimAngles);
				//we're only keeping the yaw
				aimAngles[PITCH] = ent->client->ps.viewangles[PITCH];
				aimAngles[ROLL] = 0;
				AngleVectors(aimAngles, forward_vec, vright_vec, up);
			}
			else
			{
				vec3_t actor_right = {};
				vec3_t actor_fwd = {};

				VectorCopy(ent->client->renderInfo.muzzlePoint, muzzle);
				AngleVectors(ent->currentAngles, actor_fwd, actor_right, nullptr);

				// Aiming Left
				//-------------
				if (ent->client->ps.torsoAnim == BOTH_VT_ATL_G || ent->client->ps.torsoAnim == BOTH_VS_ATL_G)
				{
					VectorScale(actor_right, -1.0f, forward_vec);
				}

				// Aiming Right
				//--------------
				else if (ent->client->ps.torsoAnim == BOTH_VT_ATR_G || ent->client->ps.torsoAnim == BOTH_VS_ATR_G)
				{
					VectorCopy(actor_right, forward_vec);
				}

				// Aiming Forward
				//----------------
				else
				{
					VectorCopy(actor_fwd, forward_vec);
				}

				// If We Have An Enemy, Fudge The Aim To Hit The Enemy
				if (ent->enemy)
				{
					vec3_t toEnemy = {};
					VectorSubtract(ent->enemy->currentOrigin, ent->currentOrigin, toEnemy);
					VectorNormalize(toEnemy);
					if (DotProduct(toEnemy, forward_vec) > 0.75f &&
						(ent->s.number == 0 && !Q_irand(0, 2) || // the player has a 1 in 3 chance
							ent->s.number != 0 && !Q_irand(0, 5))) // other guys have a 1 in 6 chance
					{
						VectorCopy(toEnemy, forward_vec);
					}
					else
					{
						forward_vec[0] += Q_flrand(-0.1f, 0.1f);
						forward_vec[1] += Q_flrand(-0.1f, 0.1f);
						forward_vec[2] += Q_flrand(-0.1f, 0.1f);
					}
				}
			}
		}
		else
		{
			AngleVectors(ent->client->ps.viewangles, forward_vec, vright_vec, up);
		}
	}

	ent->alt_fire = alt_fire;
	if (!p_veh)
	{
		if (ent->NPC && ent->NPC->scriptFlags & SCF_FIRE_WEAPON_NO_ANIM)
		{
			VectorCopy(ent->client->renderInfo.muzzlePoint, muzzle);
			VectorCopy(ent->client->renderInfo.muzzleDir, forward_vec);
			MakeNormalVectors(forward_vec, vright_vec, up);
		}
		else
		{
			calcmuzzlePoint(ent, forward_vec, muzzle, 0);
			WP_NPCAimAtEnemy(ent);

			if (!cg_trueguns.integer && !cg.renderingThirdPerson && ent->client->ps.eFlags & EF2_DUAL_WEAPONS)
			{
				calcmuzzlePoint2(ent, muzzle2, 0);
			}
			if (ent->s.weapon == WP_DROIDEKA)
			{
				calcmuzzlePoint2(ent, muzzle2, 0);
			}
			WP_PlayerAimAtCrosshair(ent); // the player's shot: from the muzzle at what is in the middle of the screen (g_aimConverge)
#else
	if (ent && ent->client && ent->client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_FOURTEEN && IsHoldingReloadableGun(ent))
	{
		FireOverheatFail(ent); // bots too, the same misfire and pain as a player's (they had a copy of it)
		return;
	}

	if (ent && ent->client && ent->client->frozenTime > level.time)
	{
		return; // this entity is mind-tricking the current client, so don't render it
	}

	if (ent && ent->client && PM_ReloadAnim(ent->client->ps.torsoAnim))
	{
		return;
	}

	if (ent && ent->client && PM_WeponRestAnim(ent->client->ps.torsoAnim))
	{
		return;
	}

	if (ent && ent->client && PM_PainAnim(ent->client->ps.torsoAnim))
	{
		return;
	}

	// set aiming directions
	if (ent && ent->client && ent->s.weapon == WP_EMPLACED_GUN && ent->client->ps.emplacedIndex)
	{
		// if using emplaced then base muzzle point off of gun position/angles
		gentity_t* emp = &g_entities[ent->client->ps.emplacedIndex];

		if (emp->inuse)
		{
			float yaw = 0.0f;
			vec3_t view_ang_cap = { 0 };

			VectorCopy(ent->client->ps.viewangles, view_ang_cap);
			if (view_ang_cap[PITCH] > 40)
			{
				view_ang_cap[PITCH] = 40;
			}

			const int override = BG_EmplacedView(ent->client->ps.viewangles, emp->s.angles, &yaw,
				emp->s.origin2[0]);

			if (override)
			{
				view_ang_cap[YAW] = yaw;
			}

			AngleVectors(view_ang_cap, forward, vright, up);
		}
		else
		{
			AngleVectors(ent->client->ps.viewangles, forward, vright, up);
		}
	}
	else if (ent->s.number < MAX_CLIENTS &&
		ent->client->ps.m_iVehicleNum && ent->s.weapon == WP_BLASTER)
	{
		// riding a vehicle...with blaster selected
		vec3_t actor_right = { 0 };
		const gentity_t* vehEnt = &g_entities[ent->client->ps.m_iVehicleNum];

		if (vehEnt->inuse && vehEnt->client && vehEnt->m_pVehicle)
		{
			VectorCopy(vehEnt->m_pVehicle->m_vOrientation, actor_right);
			actor_right[PITCH] = ent->client->ps.viewangles[PITCH];
		}
		else
		{
			VectorCopy(ent->client->ps.viewangles, actor_right);
		}
		if (ent->client->pers.cmd.rightmove > 0)
		{
			// shooting to right
			actor_right[YAW] -= 90.0f;
		}
		else if (ent->client->pers.cmd.rightmove < 0)
		{
			// shooting to left
			actor_right[YAW] += 90.0f;
		}

		AngleVectors(actor_right, forward, vright, up);
	}
	else
	{
		AngleVectors(ent->client->ps.viewangles, forward, vright, up);
	}

	calcmuzzlePoint(ent, forward, vright, muzzle);
	if (ent->client->ps.eFlags & EF3_DUAL_WEAPONS || ent->s.weapon == WP_DROIDEKA) // the droideka fires from both arms
	{
		calcmuzzlePoint2(ent, forward, vright, muzzle2);
	}

	// the shot from the gun, not the eyes (G_WeaponMuzzle)
	if (G_UseWeaponMuzzle(ent) && G_WeaponMuzzle(ent, qfalse, muzzle))
	{
		if (ent->client->ps.eFlags & EF3_DUAL_WEAPONS)
		{
			G_WeaponMuzzle(ent, qtrue, muzzle2);
		}
		// a player: at the middle of his screen (g_aimConverge); the others at what their eyes look at
		if (!G_AimAtCrosshair(ent, muzzle))
		{
			G_AimFromMuzzle(ent, muzzle);
		}
	}
	else
	{
		G_AimAtCrosshair(ent, muzzle); // from the old muzzle point too, as SP (2026-12-21)
	}
	G_NPCAimAtEnemy(ent, muzzle);
	VectorCopy(forward, forward2);
	if (ent->NPC && WP_MissionNPCShot(ent)
		&& (ent->client->ps.eFlags & EF3_DUAL_WEAPONS || ent->s.weapon == WP_DROIDEKA))
	{
		// missions: an NPC's second pistol (the droideka's left arm) aims at his enemy from its own muzzle (2026-12-23): its
		// bolt flew beside the first one's, so past him - every second bolt
		vec3_t first[3] = { { 0 } };

		VectorCopy(forward, first[0]);
		VectorCopy(vright, first[1]);
		VectorCopy(up, first[2]);
		G_NPCAimAtEnemy(ent, muzzle2);
		VectorCopy(forward, forward2);
		VectorCopy(first[0], forward);
		VectorCopy(first[1], vright);
		VectorCopy(first[2], up);
	}
#endif

			if (!doesnot_drain_mishap(ent) && ent->client->ps.BlasterAttackChainCount <= BLASTERMISHAPLEVEL_FULL)
			{
				if (ent->s.weapon == WP_REPEATER)
				{
					ent->client->cloneFired++;

					if (ent->client->cloneFired == 2)
					{
#ifdef SP_GAME
						if (ent->client->usercmd.forwardmove == 0 && ent->client->usercmd.rightmove == 0)
						{
#else
				if (ent->client->pers.cmd.forwardmove == 0 && ent->client->pers.cmd.rightmove == 0)
				{
#endif
							G_AddBlasterAttackChainCount(ent, BLASTERMISHAPLEVEL_MIN);
						}
						else
						{
							G_AddBlasterAttackChainCount(ent, BLASTERMISHAPLEVEL_TWO);
						}

						ent->client->cloneFired = 0;
					}
				}
#ifdef SP_GAME
				else if (ent->s.weapon == WP_Z6_ROTARY_CANNON)
				{
					// the minigun builds fatigue every 4th shot (MovieDuels)
					ent->client->cloneFired++;

					if (ent->client->cloneFired >= 4)
					{
						G_AddBlasterAttackChainCount(ent, BLASTERMISHAPLEVEL_MIN);
						ent->client->cloneFired = 0;
					}
				}
				else if (ent->s.weapon == WP_DROIDEKA)
				{
					ent->client->DekaFired++;

					if (ent->client->DekaFired == 5)
					{
						G_AddBlasterAttackChainCount(ent, BLASTERMISHAPLEVEL_MIN);

						ent->client->DekaFired = 0;
					}
				}
#endif
				else if (ent->s.weapon == WP_DISRUPTOR)
				{
					G_AddBlasterAttackChainCount(ent, BLASTERMISHAPLEVEL_THREE);
				}
				else
				{
					ent->client->BoltsFired++;

					if (ent->client->BoltsFired == 2)
					{
#ifdef SP_GAME
						if (ent->client->usercmd.forwardmove == 0 && ent->client->usercmd.rightmove == 0)
						{
#else
				if (ent->client->pers.cmd.forwardmove == 0 && ent->client->pers.cmd.rightmove == 0)
				{
#endif
							G_AddBlasterAttackChainCount(ent, BLASTERMISHAPLEVEL_MIN);
						}
						else
						{
							G_AddBlasterAttackChainCount(ent, Q_irand(BLASTERMISHAPLEVEL_MIN, BLASTERMISHAPLEVEL_TWO)); // 1 was not enough
					// 1 was not enough
						}

						ent->client->BoltsFired = 0;
					}
				}
			}

#ifdef SP_GAME
		}
	}

	// fire the specific weapon
	switch (ent->s.weapon)
	{
		// Player weapons
		//-----------------
	case WP_SABER:
		return;

	case WP_SBD_PISTOL:
		WP_FireBryarsbdPistol(ent, alt_fire);
		break;
	case WP_BRYAR_PISTOL:
		WP_FireBryarPistolold(ent, alt_fire);
		break;
	case WP_BLASTER_PISTOL:
		if (!cg_trueguns.integer && !cg.renderingThirdPerson)
		{
			WP_FireBryarPistolDuals(ent, alt_fire, qfalse);

			if (ent->client->ps.eFlags & EF2_DUAL_WEAPONS)
			{
				WP_FireBryarPistolDuals(ent, alt_fire, qtrue);
			}
		}
		else
		{
			WP_FireBryarPistol(ent, alt_fire);
		}
		break;
#else
	// fire the specific weapon
	switch (ent->s.weapon)
	{
	case WP_STUN_BATON:
		WP_FireStunBaton(ent, alt_fire);
		break;

	case WP_MELEE:
		alert = 0;
		WP_FireMelee(ent, alt_fire);
		break;

	case WP_SABER:
		break;

	case WP_BRYAR_PISTOL:
		WP_FireBryarPistol(ent, alt_fire);
		break;

	case WP_CONCUSSION:
		if (alt_fire)
		{
			WP_FireConcussionAlt(ent);
		}
		else
		{
			WP_FireConcussion(ent);
		}
		break;

	case WP_BRYAR_OLD:
		WP_FireBryarPistolold(ent, alt_fire);
		break;
#endif

	case WP_BLASTER:
		WP_FireBlaster(ent, alt_fire);
		break;

#ifdef SP_GAME
	case WP_TUSKEN_RIFLE:
		if (alt_fire)
		{
			WP_FireTuskenRifle(ent);
		}
		else
		{
			WP_Melee(ent);
		}
		break;
#else
	case WP_DROIDEKA:
		WP_FireDroideka(ent, alt_fire);
		break;

	case WP_Z6_ROTARY_CANNON:
		WP_FireZ6RotaryCannon(ent, alt_fire);
		break;

	case WP_NOGHRI_STICK:
		if (alt_fire)
		{
			alert = 0;
			WP_StickSwing(ent);
		}
		else
		{
			WP_FireNoghriStick(ent);
		}
		break;

	case WP_TUSKEN_RIFLE:
		if (alt_fire)
		{
			// the alt fire bashes with the butt (SP has it the other way round)
			alert = 0;
			WP_StickSwing(ent);
		}
		else
		{
			WP_FireTuskenRifle(ent);
		}
		break;

	case WP_TUSKEN_STAFF:
		alert = 0;
		WP_StickSwing(ent);
		break;
#endif

	case WP_DISRUPTOR:
		alert = 50; // if you want it to alert enemies, remove this
		WP_FireDisruptor(ent, alt_fire);
		break;

	case WP_BOWCASTER:
		WP_FireBowcaster(ent, alt_fire);
		break;

	case WP_REPEATER:
		WP_FireRepeater(ent, alt_fire);
		break;

#ifdef SP_GAME
	case WP_Z6_ROTARY_CANNON:
		WP_FireZ6RotaryCannon(ent);
		break;
#endif

	case WP_DEMP2:
		WP_FireDEMP2(ent, alt_fire);
		break;

	case WP_FLECHETTE:
		WP_FireFlechette(ent, alt_fire);
		break;

	case WP_ROCKET_LAUNCHER:
		WP_FireRocket(ent, alt_fire);
		break;

#ifdef SP_GAME
	case WP_CONCUSSION:
		WP_Concussion(ent, alt_fire);
		break;
#endif

	case WP_THERMAL:
		WP_FireThermalDetonator(ent, alt_fire);
		break;

	case WP_TRIP_MINE:
		alert = 0; // if you want it to alert enemies, remove this
		WP_PlaceLaserTrap(ent, alt_fire);
		break;

	case WP_DET_PACK:
		alert = 0; // if you want it to alert enemies, remove this
#ifdef SP_GAME
		WP_FireDetPack(ent, alt_fire);
		break;

	case WP_BOT_LASER:
		WP_BotLaser(ent);
		break;

	case WP_EMPLACED_GUN:
		// doesn't care about whether it's alt-fire or not.  We can do an alt-fire if needed
		WP_EmplacedFire(ent);
		break;

	case WP_MELEE:
		alert = 0; // if you want it to alert enemies, remove this
		if (!alt_fire)
		{
			WP_Melee(ent);
		}
#else
		WP_DropDetPack(ent, alt_fire);
		break;

	case WP_EMPLACED_GUN:
		if (ent->client && ent->client->ewebIndex)
		{
			// specially handled by the e-web itself
			break;
		}
		WP_FireEmplaced(ent, alt_fire);
#endif
		break;

	case WP_ATST_MAIN:
		WP_ATSTMainFire(ent);
		break;

	case WP_ATST_SIDE:

		// TEMP
		if (alt_fire)
		{
			WP_ATSTSideAltFire(ent);
		}
		else
		{
			WP_ATSTSideFire(ent);
		}
		break;

#ifdef SP_GAME
	case WP_TIE_FIGHTER:
		// TEMP
		WP_EmplacedFire(ent);
		break;

	case WP_RAPID_FIRE_CONC:
		// TEMP
		if (alt_fire)
		{
			WP_FireRepeater(ent, alt_fire);
		}
		else
		{
			WP_EmplacedFire(ent);
		}
		break;

	case WP_STUN_BATON:
		WP_FireStunBaton(ent, alt_fire);
		break;

	case WP_JAWA:
		WP_FireJawaPistol(ent, qfalse); // never an alt-fire?
		break;

	case WP_SCEPTER:
		WP_FireScepter(ent, alt_fire);
		break;

	case WP_NOGHRI_STICK:
		if (!alt_fire)
		{
			WP_FireNoghriStick(ent);
		}
		//else does melee attack/damage/func
		break;
	case WP_WRIST_BLASTER:
		WP_FireWristPistol(ent, alt_fire);
#else
	default:
		// debug only, no assert
		if (ent->s.weapon == WP_NONE)
		{
#endif
			break; // SJE: a weaponless NPC told to attack (it was printed every frame)

#ifdef SP_GAME
	case WP_DROIDEKA:
		if (!cg_trueguns.integer && !cg.renderingThirdPerson)
		{
			WP_FireDroidekaFPPistolDuals(ent, alt_fire, qtrue); // in first person // should never happen with deka
		}
		else
		{
			WP_FireDroidekaDualPistol(ent, alt_fire);
		}
		break;

	case WP_TUSKEN_STAFF:
	default:
		return;
#else
		}
		Com_Printf(S_COLOR_YELLOW "FireWeapon: unknown weapon %d\n", ent->s.weapon);
		break;
#endif
	}

	G_AIClipShot(ent, alt_fire); // AI clips and reloads (2026-10-31)

#ifdef SP_GAME
	if (!ent->s.number)
	{
		if (ent->s.weapon == WP_FLECHETTE || ent->s.weapon == WP_BOWCASTER && !alt_fire)
		{
			//these can fire multiple shots, count them individually within the firing functions
		}
		else if (W_AccuracyLoggableWeapon(ent->s.weapon, alt_fire, MOD_UNKNOWN))
		{
			ent->client->sess.missionStats.shotsFired++;
		}
	}
	// We should probably just use this as a default behavior, in special cases, just set alert to false.
	if (ent->s.number == 0 && alert > 0)
	{
		if (ent->client->ps.groundEntityNum == ENTITYNUM_WORLD //FIXME: check for sand contents type?
			&& ent->s.weapon != WP_STUN_BATON
			&& ent->s.weapon != WP_MELEE
			&& ent->s.weapon != WP_TUSKEN_STAFF
			&& ent->s.weapon != WP_THERMAL
			&& ent->s.weapon != WP_TRIP_MINE
			&& ent->s.weapon != WP_DET_PACK)
		{
#else
	// We should probably just use this as a default behavior, in special cases, just set alert to false.
	if (alert > 0)
	{
		if (ent->client->ps.groundEntityNum == ENTITYNUM_WORLD // FIXME: check for sand contents type?
			&& ent->s.weapon != WP_STUN_BATON
			&& ent->s.weapon != WP_MELEE
			// && ent->s.weapon != WP_TUSKEN_STAFF // RAFIXME - Impliment?
			&& ent->s.weapon != WP_THERMAL
			&& ent->s.weapon != WP_TRIP_MINE
			&& ent->s.weapon != WP_DET_PACK)
		{
#endif
			//the vibration of the shot carries through your feet into the ground
			AddSoundEvent(ent, muzzle, alert, AEL_DISCOVERED, qfalse, qtrue);
		}
		else
		{
#ifdef SP_GAME
			//an in-air alert
			AddSoundEvent(ent, muzzle, alert, AEL_DISCOVERED);
#else
			// an in-air alert
			AddSoundEvent(ent, muzzle, alert, AEL_DISCOVERED, qfalse, qfalse);
#endif
		}
		AddSightEvent(ent, muzzle, alert * 2, AEL_DISCOVERED, 20);
	}

#ifdef SP_GAME
}

//NOTE: Emplaced gun moved to g_emplaced.cpp

/*QUAKED misc_weapon_shooter (1 0 0) (-8 -8 -8) (8 8 8) ALTFIRE TOGGLE
ALTFIRE - fire the alt-fire of the chosen weapon
TOGGLE - keep firing until used again (fires at intervals of "wait")

"wait" - debounce time between refires (defaults to 500)
"delay" - speed of WP_THERMAL (default is 900)
"random" - ranges from 0 to random, added to wait (defaults to 0)

"target" - what to aim at (will update aim every frame if it's a moving target)

"weapon" - specify the weapon to use (default is WP_BLASTER)
	WP_BRYAR_PISTOL
	WP_BLASTER
	WP_DISRUPTOR
	WP_BOWCASTER
	WP_REPEATER
	WP_DEMP2
	WP_FLECHETTE
	WP_ROCKET_LAUNCHER
	WP_CONCUSSION
	WP_THERMAL
	WP_TRIP_MINE
	WP_DET_PACK
	WP_STUN_BATON
	WP_EMPLACED_GUN
	WP_BOT_LASER
	WP_TURRET
	WP_ATST_MAIN
	WP_ATST_SIDE
	WP_TIE_FIGHTER
	WP_RAPID_FIRE_CONC
	WP_BLASTER_PISTOL
*/
void misc_weapon_shooter_fire(gentity_t* self)
{
	FireWeapon(self, static_cast<qboolean>((self->spawnflags & 1) != 0));
	if (self->spawnflags & 2)
	{
		//repeat
		self->e_ThinkFunc = thinkF_misc_weapon_shooter_fire;
		if (self->random)
		{
			self->nextthink = level.time + self->wait + static_cast<int>(Q_flrand(0.0f, 1.0f) * self->random);
		}
		else
		{
			self->nextthink = level.time + self->wait;
		}
	}
}

void misc_weapon_shooter_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	if (self->e_ThinkFunc == thinkF_misc_weapon_shooter_fire)
	{
		//repeating fire, stop
		self->e_ThinkFunc = thinkF_NULL;
		self->nextthink = -1;
		return;
	}
	//otherwise, fire
	misc_weapon_shooter_fire(self);
}

void misc_weapon_shooter_aim(gentity_t* self)
{
	//update my aim
	if (self->target)
	{
		gentity_t* targ = G_Find(nullptr, FOFS(targetname), self->target);
		if (targ)
		{
			self->enemy = targ;
			VectorSubtract(targ->currentOrigin, self->currentOrigin, self->client->renderInfo.muzzleDir);
			VectorCopy(targ->currentOrigin, self->pos1);
			vectoangles(self->client->renderInfo.muzzleDir, self->client->ps.viewangles);
			SetClientViewAngle(self, self->client->ps.viewangles);
			//FIXME: don't keep doing this unless target is a moving target?
			self->nextthink = level.time + FRAMETIME;
		}
		else
		{
			self->enemy = nullptr;
		}
	}
}

extern stringID_table_t WPTable[];

void SP_misc_weapon_shooter(gentity_t* self)
{
	//alloc a client just for the weapon code to use
	self->client = static_cast<gclient_t*>(gi.Malloc(sizeof(gclient_t), TAG_G_ALLOC, qtrue));

	//set weapon
	self->s.weapon = self->client->ps.weapon = WP_BLASTER;
	if (self->paintarget)
	{
		//use a different weapon
		self->s.weapon = self->client->ps.weapon = GetIDForString(WPTable, self->paintarget);
	}

	//set where our muzzle is
	VectorCopy(self->s.origin, self->client->renderInfo.muzzlePoint);
	//permanently updated
	self->client->renderInfo.mPCalcTime = Q3_INFINITE;

	//set up to link
	if (self->target)
	{
		self->e_ThinkFunc = thinkF_misc_weapon_shooter_aim;
		self->nextthink = level.time + START_TIME_LINK_ENTS;
	}
	else
	{
		//just set aim angles
		VectorCopy(self->s.angles, self->client->ps.viewangles);
		AngleVectors(self->s.angles, self->client->renderInfo.muzzleDir, nullptr, nullptr);
	}

	//set up to fire when used
	self->e_UseFunc = useF_misc_weapon_shooter_use;

	if (!self->wait)
	{
		self->wait = 500;
	}
}

/*
======================================================================

GRAPPLING HOOK

======================================================================
*/
extern gentity_t* fire_grapple(gentity_t* self, vec3_t start, vec3_t dir);
extern gentity_t* fire_stun(gentity_t* self, vec3_t start, vec3_t dir);
#else
	G_LogWeaponFire(ent->s.number, ent->s.weapon);
}
#endif

void Weapon_GrapplingHook_Fire(gentity_t* ent)
{
#ifdef SP_GAME
	vec3_t forward = {}, right = {}, vup = {};

	AngleVectors(ent->client->ps.viewangles, forward, right, vup);
	calcmuzzlePoint(ent, forward, muzzle, 0);
#else
	vec3_t right = { 0 };

	AngleVectors(ent->client->ps.viewangles, forward, right, up);
	calcmuzzlePoint(ent, forward, right, muzzle);
#endif
	if (!ent->client->fireHeld && !ent->client->hook)
	{
		fire_grapple(ent, muzzle, forward);
	}
	ent->client->fireHeld = qtrue;
}

void Weapon_AltStun_Fire(gentity_t* ent)
{
	vec3_t forward = { 0 }, right = { 0 }, vup = { 0 };

	AngleVectors(ent->client->ps.viewangles, forward, right, vup);
#ifdef SP_GAME
	calcmuzzlePoint(ent, forward, muzzle, 0);
#else
	calcmuzzlePoint(ent, forward, right, muzzle);
#endif
	if (!ent->client->stunHeld && !ent->client->stun)
	{
		fire_stun(ent, muzzle, forward);
		ent->client->ps.pm_flags &=
			~(PMF_BLOCK_HELD |
				PMF_KICK_HELD |
				PMF_DASH_HELD);
	}
	ent->client->stunHeld = qtrue;
}

void Weapon_HookFree(gentity_t* ent)
{
	ent->parent->client->fireHeld = qfalse;
	ent->parent->client->hookhasbeenfired = qfalse;
	ent->parent->client->hook = NULL;
	ent->parent->client->ps.pm_flags &= ~PMF_GRAPPLE_PULL;
	G_FreeEntity(ent);
}

void Weapon_StunFree(gentity_t* ent)
{
	ent->parent->client->stunHeld = qfalse;
	ent->parent->client->stunhasbeenfired = qfalse;
	ent->parent->client->stun = NULL;
	ent->parent->client->ps.pm_flags &= ~PMF_GRAPPLE_PULL;
	G_FreeEntity(ent);
}
#ifndef SP_GAME
void SnapVectorTowards(vec3_t v, vec3_t to);
#endif

void Weapon_HookThink(gentity_t* ent)
{
	if (ent->enemy)
	{
#ifdef SP_GAME
		vec3_t v{}, oldorigin = {};
#else
		vec3_t v = { 0 }, oldorigin = { 0 };
#endif

		VectorCopy(ent->SHR_currentOrigin, oldorigin);
		v[0] = ent->enemy->SHR_currentOrigin[0] + (ent->enemy->SHR_mins[0] + ent->enemy->SHR_maxs[0]) * 0.5;
		v[1] = ent->enemy->SHR_currentOrigin[1] + (ent->enemy->SHR_mins[1] + ent->enemy->SHR_maxs[1]) * 0.5;
		v[2] = ent->enemy->SHR_currentOrigin[2] + (ent->enemy->SHR_mins[2] + ent->enemy->SHR_maxs[2]) * 0.5;
		SnapVectorTowards(v, oldorigin); // save net bandwidth

		G_SetOrigin(ent, v);
		ent->nextthink = level.time + 50; //continue to think if attached to an enemy!
	}

	VectorCopy(ent->SHR_currentOrigin, ent->parent->client->ps.lastHitLoc);
}

void Weapon_StunThink(gentity_t* ent)
{
	if (ent->enemy)
	{
#ifdef SP_GAME
		vec3_t v{}, oldorigin = {};
#else
		vec3_t v = { 0 }, oldorigin = { 0 };
#endif

		VectorCopy(ent->SHR_currentOrigin, oldorigin);

		G_SetOrigin(ent, v);
		ent->nextthink = level.time + 50; //continue to think if attached to an enemy!
	}

	VectorCopy(ent->SHR_currentOrigin, ent->parent->client->ps.lastHitLoc);
}

/*
======================
SnapVectorTowards

Round a vector to integers for more efficient network
transmission, but make sure that it rounds towards a given point
rather than blindly truncating.  This prevents it from truncating
into a wall.
======================
*/
void SnapVectorTowards(vec3_t v, vec3_t to)
{
	for (int i = 0; i < 3; i++)
	{
		if (to[i] <= v[i])
		{
			v[i] = floorf(v[i]);
		}
		else
		{
			v[i] = ceilf(v[i]);
		}
	}
}

#ifndef SP_GAME
// ---------------------------------------------------------------------------------------------------------------
// SP emplaced gun chairs in MP (2026-11-18, DH: kejim_post's turret had no chair and could not be used as in SP).
// On SP maps (g_emplacedChair 1: a map name without "mp/", or a mission; 2: every map; 0: never; the spawn key
// "mpturret" "1" keeps one gun MP's) emplaced_gun is SP's models/map_objects/imp_mine/turret_chair.glm, as SP
// g_emplaced.cpp: you sit in it from any side, the whole chair turns the way you look, the guns pitch with your view
// and fire from its two muzzle tags; use, back or jump gets you out where you got in. s.origin2[1] = 1 tells bg and
// the cgame it is a chair (s.origin2[0] = 360: no turning limit). SP's spawnflags on a chair: 1 INACTIVE (until a
// target_activate), 4 VULNERABLE (else it can't be hurt). The MP stand-behind gun is unchanged on MP maps.
// ---------------------------------------------------------------------------------------------------------------
#define EMPLACED_CHAIR_MODEL	"models/map_objects/imp_mine/turret_chair.glm"

static qboolean G_EmplacedChairMap(void)
{
	char mapname[MAX_QPATH] = { 0 };

	if (g_emplacedChair.integer <= 0)
	{
		return qfalse;
	}
	if (g_emplacedChair.integer >= 2 || level.gametype == GT_SINGLE_PLAYER)
	{
		return qtrue;
	}
	trap->Cvar_VariableStringBuffer("mapname", mapname, sizeof mapname);
	return Q_stricmpn(mapname, "mp/", 3) ? qtrue : qfalse;
}

static qboolean G_IsEmplacedChair(const gentity_t* gun)
{
	return gun && gun->inuse && gun->s.origin2[1] > 0.5f && gun->ghoul2 ? qtrue : qfalse;
}

// the chair turned to this yaw (as SP: the whole chair turns with its user), the guns to this pitch
static void G_EmplacedChairAim(gentity_t* gun, const float yaw, const float pitch)
{
	vec3_t swivel = { 0 };

	VectorSet(gun->s.angles, 0, yaw, 0);
	VectorCopy(gun->s.angles, gun->s.apos.trBase);
	VectorCopy(gun->s.angles, gun->r.currentAngles);
	VectorSet(swivel, -pitch, 0, 0);
	trap->G2API_SetBoneAngles(gun->ghoul2, 0, "swivel_bone", swivel, BONE_ANGLES_POSTMULT, POSITIVE_Y, POSITIVE_Z,
		POSITIVE_X, NULL, 0, level.time);
}

static qboolean G_EmplacedChairBolt(gentity_t* gun, const int bolt, vec3_t origin)
{
	mdxaBone_t matrix = { 0 };

	if (!gun->ghoul2 || bolt < 0)
	{
		return qfalse;
	}
	if (!trap->G2API_GetBoltMatrix(gun->ghoul2, 0, bolt, &matrix, gun->r.currentAngles, gun->r.currentOrigin,
		level.time, NULL, gun->modelScale))
	{
		return qfalse;
	}
	BG_GiveMeVectorFromMatrix(&matrix, ORIGIN, origin);
	return qtrue;
}

extern void ChangeWeapon(const gentity_t* ent, int new_weapon);

// he gets off: back where he got on (or a free spot around the chair), his own weapon back
static void G_EmplacedChairDetach(gentity_t* gun)
{
	gentity_t* user = gun->activator;

	if (!user || !user->client)
	{
		gun->activator = NULL;
		gun->s.activeForcePass = 0;
		return;
	}
	if (user->inuse)
	{
		static const float around[8][2] = {
			{ -56, 0 },{ 56, 0 },{ 0, 56 },{ 0, -56 },{ -48, 48 },{ -48, -48 },{ 48, 48 },{ 48, -48 }
		};
		vec3_t spot = { 0 }, fwd = { 0 }, right = { 0 };
		trace_t tr = { 0 };
		int i = 0;

		VectorCopy(gun->pos2, spot);
		trap->Trace(&tr, spot, user->r.mins, user->r.maxs, spot, user->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);
		if (tr.startsolid || tr.allsolid)
		{
			// something stands there now: another free spot around the chair (behind it first)
			AngleVectors(gun->s.angles, fwd, right, NULL);
			for (i = 0; i < 8; i++)
			{
				VectorMA(gun->r.currentOrigin, around[i][0], fwd, spot);
				VectorMA(spot, around[i][1], right, spot);
				spot[2] = gun->pos2[2];
				trap->Trace(&tr, spot, user->r.mins, user->r.maxs, spot, user->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);
				if (!tr.startsolid && !tr.allsolid)
				{
					break;
				}
			}
			if (i == 8)
			{
				VectorCopy(gun->pos2, spot);
			}
		}
		VectorCopy(spot, user->client->ps.origin);
		VectorCopy(spot, user->r.currentOrigin);
		VectorClear(user->client->ps.velocity);
		user->client->ps.eFlags ^= EF_TELEPORT_BIT;
		trap->LinkEntity((sharedEntity_t*)user);
		G_Sound(user, CHAN_AUTO, G_SoundIndex("sound/weapons/emplaced/emplaced_dismount.mp3"));
	}
	// the chair keeps facing the way it was left (as SP)
	VectorCopy(gun->s.angles, gun->pos1);

	BG_TakeWeapon(user->client->ps.stats, WP_EMPLACED_GUN);
	user->client->ps.ammo[weaponData[WP_EMPLACED_GUN].ammoIndex] = 0;
	{
		const int old_weap = user->client->ps.weapon;
		user->client->ps.weapon = gun->s.weapon;
		gun->s.weapon = old_weap;
	}
	if (user->NPC && user->inuse && user->health > 0)
	{
		ChangeWeapon(user, user->client->ps.weapon); // (an NPC: his AI back on his own weapon)
	}
	user->r.ownerNum = ENTITYNUM_NONE;
	user->client->ps.emplacedTime = level.time + 1000;
	user->client->ps.emplacedIndex = 0;
	user->client->ps.saberHolstered = 0;
	gun->activator = NULL;
	gun->s.activeForcePass = 0;
	gun->s.weapon = WP_EMPLACED_GUN;
}

// ClientThink, after his pmove: the chair turned the way he looks and he in its seat; or he just got off it
void G_EmplacedChairThink(gentity_t* ent)
{
	gentity_t* gun = NULL;
	vec3_t seat = { 0 };

	if (!ent->client || ent->r.ownerNum <= 0 || ent->r.ownerNum >= ENTITYNUM_WORLD)
	{
		return;
	}
	gun = &g_entities[ent->r.ownerNum];
	if (!G_IsEmplacedChair(gun) || gun->activator != ent)
	{
		return;
	}
	if (ent->client->ps.emplacedIndex != gun->s.number || ent->health <= 0)
	{
		G_EmplacedChairDetach(gun); // (use, back, jump or death took him off)
		return;
	}
	G_EmplacedChairAim(gun, ent->client->ps.viewangles[YAW], ent->client->ps.viewangles[PITCH]);
	if (G_EmplacedChairBolt(gun, gun->genericValue11, seat))
	{
		VectorCopy(seat, ent->client->ps.origin);
		VectorClear(ent->client->ps.velocity);
	}
}

// emplaced_gun_use on a chair: he sits in it from any side
static void G_EmplacedChairUse(gentity_t* self, gentity_t* activator)
{
	vec3_t v_len = { 0 };
	// (2026-12-21) an NPC gets in too, as in SP g_emplaced.cpp: a script's "use" puts him in the seat from wherever he
	// stands (ns_starpad's Reelo: his spawnscript uses the gun next to him, then he fires it at Lando from a cutscene).
	// Only players had been let in, so he stayed on foot beside it.
	const qboolean npc = activator && activator->s.number >= MAX_CLIENTS && activator->NPC ? qtrue : qfalse;

	if (self->health <= 0 || self->activator || !activator || !activator->client
		|| (activator->s.number >= MAX_CLIENTS && !npc) || activator->health <= 0)
	{
		return;
	}
	if (activator->client->ps.emplacedTime > level.time || activator->client->ps.forceHandExtend != HANDEXTEND_NONE
		|| activator->client->ps.isJediMaster || activator->client->ps.m_iVehicleNum
		|| activator->client->ps.duelInProgress)
	{
		return;
	}
	VectorSubtract(self->r.currentOrigin, activator->client->ps.origin, v_len);
	if (!npc && VectorLength(v_len) > 96.0f)
	{
		return;
	}

	self->genericValue1 = 1; // (the use button is still down: not a get-off)
	{
		const int old_weapon = activator->s.weapon;
		activator->client->ps.weapon = WP_EMPLACED_GUN;
		activator->client->ps.weaponstate = WEAPON_READY;
		BG_GiveWeapon(activator->client->ps.stats, WP_EMPLACED_GUN);
		if (npc)
		{
			ChangeWeapon(activator, WP_EMPLACED_GUN); // (his AI's weapon too: burst, ammo, the weapon his moves carry)
		}
		self->s.weapon = old_weapon; // the gun keeps the weapon he had
	}
	activator->client->ps.emplacedIndex = self->s.number;
	self->s.emplacedOwner = activator->s.number;
	self->s.activeForcePass = NUM_FORCE_POWERS + 1;
	activator->r.ownerNum = self->s.number;
	self->activator = activator;
	VectorCopy(activator->client->ps.origin, self->pos2); // where he gets off again

	// facing the way the chair faces, in its seat now
	SetClientViewAngle(activator, self->pos1);
	G_EmplacedChairThink(activator);
	activator->client->ps.eFlags ^= EF_TELEPORT_BIT;

	G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/weapons/emplaced/emplaced_mount.mp3"));
	G_ActivateBehavior(self, BSET_USE);
}

//---------------------------------------------------------
static void WP_FireEmplaced(gentity_t* ent, const qboolean alt_fire)
//---------------------------------------------------------
{
	vec3_t dir = { 0 }, angs = { 0 }, gunpoint = { 0 };
	vec3_t right = { 0 };
	int side = 0;

	if (!ent->client)
	{
		return;
	}

	if (!ent->client->ps.emplacedIndex)
	{
		//shouldn't be using WP_EMPLACED_GUN if we aren't on an emplaced weapon
		return;
	}

	gentity_t* gun = &g_entities[ent->client->ps.emplacedIndex];

	if (!gun->inuse || gun->health <= 0)
	{
		//gun was removed or killed, although we should never hit this check because we should have been forced off it already
		return;
	}

	VectorCopy(gun->s.origin, gunpoint);
	gunpoint[2] += 46;

	AngleVectors(ent->client->ps.viewangles, NULL, right, NULL);

	if (gun->genericValue10)
	{
		//fire out of the right cannon side
		VectorMA(gunpoint, 10.0f, right, gunpoint);
		side = 0;
	}
	else
	{
		//the left
		VectorMA(gunpoint, -10.0f, right, gunpoint);
		side = 1;
	}

	gun->genericValue10 = side;
	if (G_IsEmplacedChair(gun))
	{
		// an SP chair: out of its muzzle tag on that side (the cgame's flash uses *flash02 for side 1), the guns pitched
		// the way he looks
		G_EmplacedChairAim(gun, ent->client->ps.viewangles[YAW], ent->client->ps.viewangles[PITCH]);
		G_EmplacedChairBolt(gun, side ? gun->genericValue13 : gun->genericValue12, gunpoint);
	}
	G_AddEvent(gun, EV_FIRE_WEAPON, side);

	vectoangles(forward, angs);

	AngleVectors(angs, dir, NULL, NULL);

	WP_FireEmplacedMissile(gun, gunpoint, dir, alt_fire, ent);
}

#define EMPLACED_CANRESPAWN 1

//----------------------------------------------------------

/*QUAKED emplaced_gun (0 0 1) (-30 -20 8) (30 20 60) CANRESPAWN

 count - if CANRESPAWN spawnflag, decides how long it is before gun respawns (in ms)
 constraint - number of degrees gun is constrained from base angles on each side (default 60.0)

 showhealth - set to 1 to show health bar on this entity when crosshair is over it

  teamowner - crosshair shows green for this team, red for opposite team
	0 - none
	1 - red
	2 - blue

  alliedTeam - team that can use this
	0 - any
	1 - red
	2 - blue

  teamnodmg - team that turret does not take damage from or do damage to
	0 - none
	1 - red
	2 - blue
*/

//----------------------------------------------------------
extern qboolean TryHeal(gentity_t* ent, gentity_t* target); //g_utils.c
void emplaced_gun_use(gentity_t* self, gentity_t* other)
{
	vec3_t fwd1 = { 0 }, fwd2 = { 0 };
	gentity_t* activator = other;
	const float zoffset = 50;
	vec3_t angles_to_owner = { 0 };
	vec3_t v_len = { 0 };

	if (G_IsEmplacedChair(self))
	{
		G_EmplacedChairUse(self, other); // an SP chair: sit in it from any side
		return;
	}

	if (self->health <= 0)
	{
		//gun is destroyed
		return;
	}

	if (self->activator)
	{
		//someone is already using me
		return;
	}

	if (!activator->client)
	{
		return;
	}

	if (activator->client->ps.emplacedTime > level.time)
	{
		//last use attempt still too recent
		return;
	}

	if (activator->client->ps.forceHandExtend != HANDEXTEND_NONE)
	{
		//don't use if busy doing something else
		return;
	}

	if (activator->client->ps.origin[2] > self->s.origin[2] + zoffset - 8)
	{
		//can't use it from the top
		return;
	}

	if (activator->client->ps.pm_flags & PMF_DUCKED)
	{
		//must be standing
		return;
	}

	if (activator->client->ps.isJediMaster)
	{
		//jm can't use weapons
		return;
	}

	VectorSubtract(self->s.origin, activator->client->ps.origin, v_len);
	const float own_len = VectorLength(v_len);

	if (own_len > 64.0f)
	{
		//must be within 64 units of the gun to use at all
		return;
	}

	// Let's get some direction vectors for the user
	AngleVectors(activator->client->ps.viewangles, fwd1, NULL, NULL);

	// Get the guns direction vector
	AngleVectors(self->pos1, fwd2, NULL, NULL);

	float dot = DotProduct(fwd1, fwd2);

	// Must be reasonably facing the way the gun points ( 110 degrees or so ), otherwise we don't allow to use it.
	if (dot < -0.2f)
	{
		goto tryHeal;
	}

	VectorSubtract(self->s.origin, activator->client->ps.origin, fwd1);
	VectorNormalize(fwd1);

	dot = DotProduct(fwd1, fwd2);

	//check the positioning in relation to the gun as well
	if (dot < 0.6f)
	{
		goto tryHeal;
	}

	self->genericValue1 = 1;

	const int old_weapon = activator->s.weapon;

	// swap the users weapon with the emplaced gun
	activator->client->ps.weapon = self->s.weapon;
	activator->client->ps.weaponstate = WEAPON_READY;
	BG_GiveWeapon(activator->client->ps.stats, WP_EMPLACED_GUN);

	activator->client->ps.emplacedIndex = self->s.number;

	self->s.emplacedOwner = activator->s.number;
	self->s.activeForcePass = NUM_FORCE_POWERS + 1;

	// the gun will track which weapon we used to have
	self->s.weapon = old_weapon;

	//user's new owner becomes the gun ent
	activator->r.ownerNum = self->s.number;
	self->activator = activator;

	VectorSubtract(self->r.currentOrigin, activator->client->ps.origin, angles_to_owner);
	vectoangles(angles_to_owner, angles_to_owner);
	return;

tryHeal: //well, not in the right dir, try healing it instead...
	TryHeal(activator, self);
}

static void emplaced_gun_realuse(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	emplaced_gun_use(self, other);
}

//----------------------------------------------------------
void emplaced_gun_pain(gentity_t* self, gentity_t* attacker, int damage)
{
	self->s.health = self->health;

	if (self->health <= 0)
	{
		//death effect.. for now taken care of on cgame
	}
	else
	{
		//if we have a pain behavior set then use it I guess
		G_ActivateBehavior(self, BSET_PAIN);
	}
}

#define EMPLACED_GUN_HEALTH 800

//----------------------------------------------------------
static void emplaced_gun_update(gentity_t* self)
{
	vec3_t puff_angle = { 0 };
	float own_len = 0;

	if (self->health < 1 && !self->genericValue5)
	{
		//we are dead, set our respawn delay if we have one
		if (self->spawnflags & EMPLACED_CANRESPAWN)
		{
			self->genericValue5 = level.time + 4000 + self->count;
		}
	}
	else if (self->health < 1 && self->genericValue5 < level.time)
	{
		//we are dead, see if it's time to respawn
		self->s.time = 0;
		self->genericValue4 = 0;
		self->genericValue3 = 0;
		self->health = EMPLACED_GUN_HEALTH * 0.4;
		self->s.health = self->health;
	}

	if (self->genericValue4 && self->genericValue4 < 2 && self->s.time < level.time)
	{
		//we have finished our warning (red flashing) effect, it's time to finish dying
		vec3_t expl_org = { 0 };

		VectorSet(puff_angle, 0, 0, 1);

		VectorCopy(self->r.currentOrigin, expl_org);
		expl_org[2] += 16;

		//just use the detpack explosion effect
		G_PlayEffect(EFFECT_EXPLOSION_DETPACK, expl_org, puff_angle);

		self->genericValue3 = level.time + Q_irand(2500, 3500);

		g_radius_damage(self->r.currentOrigin, self, self->splashDamage, self->splashRadius, self, NULL, MOD_UNKNOWN);

		self->s.time = -1;

		self->genericValue4 = 2;
	}

	if (self->genericValue3 > level.time)
	{
		//see if we are freshly dead and should be smoking
		if (self->genericValue2 < level.time)
		{
			vec3_t smoke_org = { 0 };
			//is it time yet to spawn another smoke puff?
			VectorSet(puff_angle, 0, 0, 1);
			VectorCopy(self->r.currentOrigin, smoke_org);

			smoke_org[2] += 60;

			G_PlayEffect(EFFECT_SMOKE, smoke_org, puff_angle);
			self->genericValue2 = level.time + Q_irand(250, 400);
		}
	}

	if (self->activator && self->activator->client && self->activator->inuse)
	{
		//handle updating current user
		vec3_t v_len = { 0 };
		VectorSubtract(self->s.origin, self->activator->client->ps.origin, v_len);
		own_len = VectorLength(v_len);

		if (!(self->activator->client->pers.cmd.buttons & BUTTON_USE) && self->genericValue1)
		{
			self->genericValue1 = 0;
		}

		if (self->activator->client->pers.cmd.buttons & BUTTON_USE && !self->genericValue1)
		{
			self->activator->client->ps.emplacedIndex = 0;
			self->activator->client->ps.saberHolstered = 0;
			self->nextthink = level.time + 50;
			return;
		}
	}

	if (self->activator && self->activator->client &&
		(!self->activator->inuse || self->activator->client->ps.emplacedIndex != self->s.number || self->genericValue4
			|| own_len > (G_IsEmplacedChair(self) ? 160.0f : 64.0f)))
	{
		//get the user off of me then
		if (G_IsEmplacedChair(self))
		{
			G_EmplacedChairDetach(self); // an SP chair: back where he got on
			self->nextthink = level.time + 50;
			return;
		}
		BG_TakeWeapon(self->activator->client->ps.stats, WP_EMPLACED_GUN);
		self->activator->client->ps.ammo[weaponData[WP_EMPLACED_GUN].ammoIndex] = 0;

		const int old_weap = self->activator->client->ps.weapon;
		self->activator->client->ps.weapon = self->s.weapon;
		self->s.weapon = old_weap;
		self->activator->r.ownerNum = ENTITYNUM_NONE;
		self->activator->client->ps.emplacedTime = level.time + 1000;
		self->activator->client->ps.emplacedIndex = 0;
		self->activator->client->ps.saberHolstered = 0;
		self->activator = NULL;

		self->s.activeForcePass = 0;
	}
	else if (self->activator && self->activator->client)
	{
		//make sure the user is using the emplaced gun weapon
		self->activator->client->ps.weapon = WP_EMPLACED_GUN;
		self->activator->client->ps.weaponstate = WEAPON_READY;
		if (self->activator->client->ps.ammo[weaponData[WP_EMPLACED_GUN].ammoIndex] < ammoData[weaponData[
			WP_EMPLACED_GUN].ammoIndex].max)
		{
			self->activator->client->ps.ammo[weaponData[WP_EMPLACED_GUN].ammoIndex]++;
		}
	}
	self->nextthink = level.time + 50;
}

//----------------------------------------------------------
static void emplaced_gun_die(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod)
{
	//set us up to flash and then explode
	if (self->genericValue4)
	{
		return;
	}

	self->genericValue4 = 1;

	self->s.time = level.time + 3000;

	self->genericValue5 = 0;
}

// emplaced_gun on an SP map: SP's chair (see G_EmplacedChairMap)
static void SP_emplaced_gun_chair(gentity_t* ent)
{
	const qboolean vulnerable = ent->spawnflags & 4 ? qtrue : qfalse; // (SP's VULNERABLE)

	RegisterItem(BG_FindItemForWeapon(WP_EMPLACED_GUN));

	ent->r.contents = CONTENTS_SOLID;
	ent->s.solid = SOLID_BBOX;
	VectorSet(ent->r.mins, -30, -30, -5);
	VectorSet(ent->r.maxs, 30, 30, 60);

	if (ent->spawnflags & 1)
	{
		ent->flags |= FL_INACTIVE; // SP's INACTIVE: can't be used until a target_activate
	}
	ent->spawnflags = 4; // deadsolid (SP's flags are not MP's: 1 would be CANRESPAWN)

	ent->genericValue5 = 0;
	ent->genericValue4 = 0;
	G_SpawnInt("health", "250", &ent->health);
	if (ent->health <= 0)
	{
		ent->health = 250;
	}
	ent->maxHealth = ent->health;
	G_ScaleNetHealth(ent);
	ent->takedamage = vulnerable;
	ent->pain = emplaced_gun_pain;
	ent->die = emplaced_gun_die;
	G_SpawnInt("splashDamage", "80", &ent->splashDamage);
	G_SpawnInt("splashRadius", "128", &ent->splashRadius);
	G_SpawnInt("count", "999", &ent->count);

	ent->s.origin2[0] = 360.0f; // no turning limit (BG_EmplacedView)
	ent->s.origin2[1] = 1.0f; // a chair (bg_pmove.c / cgame)
	ent->s.modelIndex = G_model_index(EMPLACED_CHAIR_MODEL);
	ent->s.modelGhoul2 = 1;
	ent->s.g2radius = 110;
	ent->s.weapon = WP_EMPLACED_GUN;

	// the server's copy of the model, for its seat and muzzle tags
	trap->G2API_InitGhoul2Model(&ent->ghoul2, EMPLACED_CHAIR_MODEL, 0, 0, 0, 0, 0);
	if (ent->ghoul2)
	{
		ent->genericValue11 = trap->G2API_AddBolt(ent->ghoul2, 0, "*seat");
		ent->genericValue12 = trap->G2API_AddBolt(ent->ghoul2, 0, "*flash01");
		ent->genericValue13 = trap->G2API_AddBolt(ent->ghoul2, 0, "*flash02");
	}
	else
	{
		Com_Printf(S_COLOR_YELLOW "emplaced_gun: can't load %s, using the MP gun\n", EMPLACED_CHAIR_MODEL);
		ent->s.origin2[1] = 0.0f;
	}
	G_SoundIndex("sound/weapons/emplaced/emplaced_mount.mp3");
	G_SoundIndex("sound/weapons/emplaced/emplaced_dismount.mp3");

	G_SetOrigin(ent, ent->s.origin);
	VectorCopy(ent->s.angles, ent->pos1);
	VectorCopy(ent->s.angles, ent->r.currentAngles);
	VectorCopy(ent->s.angles, ent->s.apos.trBase);

	ent->think = emplaced_gun_update;
	ent->nextthink = level.time + 50;
	ent->use = emplaced_gun_realuse;
	ent->r.svFlags |= SVF_PLAYER_USABLE;
	ent->s.pos.trType = TR_STATIONARY;
	ent->s.owner = MAX_CLIENTS + 1;
	ent->s.shouldtarget = qtrue;

	trap->LinkEntity((sharedEntity_t*)ent);
}

void SP_emplaced_gun(gentity_t* ent)
{
	const char* name = "models/map_objects/mp/turret_chair.glm";
	vec3_t down = { 0 };
	trace_t tr = { 0 };
	int mpturret = 0;

	G_SpawnInt("mpturret", "0", &mpturret);
	if (!mpturret && G_EmplacedChairMap())
	{
		SP_emplaced_gun_chair(ent); // an SP map: SP's chair (2026-11-18)
		return;
	}

	//make sure our assets are precached
	RegisterItem(BG_FindItemForWeapon(WP_EMPLACED_GUN));

	ent->r.contents = CONTENTS_SOLID;
	ent->s.solid = SOLID_BBOX;

	ent->genericValue5 = 0;

	VectorSet(ent->r.mins, -30, -20, 8);
	VectorSet(ent->r.maxs, 30, 20, 60);

	VectorCopy(ent->s.origin, down);

	down[2] -= 1024;

	trap->Trace(&tr, ent->s.origin, ent->r.mins, ent->r.maxs, down, ent->s.number, MASK_SOLID, qfalse, 0, 0);

	if (tr.fraction != 1 && !tr.allsolid && !tr.startsolid)
	{
		VectorCopy(tr.endpos, ent->s.origin);
	}

	ent->spawnflags |= 4; // deadsolid

	ent->health = EMPLACED_GUN_HEALTH;

	if (ent->spawnflags & EMPLACED_CANRESPAWN)
	{
		//make it somewhat easier to kill if it can respawn
		ent->health *= 0.4;
	}

	ent->maxHealth = ent->health;
	G_ScaleNetHealth(ent);

	ent->genericValue4 = 0;

	ent->takedamage = qtrue;
	ent->pain = emplaced_gun_pain;
	ent->die = emplaced_gun_die;

	// being caught in this thing when it blows would be really bad.
	ent->splashDamage = 80;
	ent->splashRadius = 128;

	// amount of ammo that this little poochie has
	G_SpawnInt("count", "600", &ent->count);

	G_SpawnFloat("constraint", "60", &ent->s.origin2[0]);

	ent->s.modelIndex = G_model_index((char*)name);
	ent->s.modelGhoul2 = 1;
	ent->s.g2radius = 110;

	//so the cgame knows for sure that we're an emplaced weapon
	ent->s.weapon = WP_EMPLACED_GUN;

	G_SetOrigin(ent, ent->s.origin);

	// store base angles for later
	VectorCopy(ent->s.angles, ent->pos1);
	VectorCopy(ent->s.angles, ent->r.currentAngles);
	VectorCopy(ent->s.angles, ent->s.apos.trBase);

	ent->think = emplaced_gun_update;
	ent->nextthink = level.time + 50;

	ent->use = emplaced_gun_realuse;

	ent->r.svFlags |= SVF_PLAYER_USABLE;

	ent->s.pos.trType = TR_STATIONARY;

	ent->s.owner = MAX_CLIENTS + 1;
	ent->s.shouldtarget = qtrue;

	trap->LinkEntity((sharedEntity_t*)ent);
}

extern void G_SpawnMapEWeb(gentity_t* ent); // g_items.c: a standing E-Web on the portable one's code (2026-11-30)

void SP_emplaced_eweb(gentity_t* ent)
{
	G_SpawnMapEWeb(ent);
}

//SS_BLASTER (2026-10-14)===================================================================
// The left hand bryar pistol of SS_BLASTER: the shot is spawned here on EV_SABERBLASTER (g_active.c ClientEvents),
// the anim, fire rate and clip are predicted in bg_pmove.c PM_SaberBlasterWeapon / bg_saber.c PM_SaberLocked.
extern void CalcEntitySpot(const gentity_t* ent, spot_t spot, vec3_t point);
extern qboolean G_ValidEnemy(const gentity_t* self, const gentity_t* enemy);

static qboolean G_SaberBlasterIsEnemy(const gentity_t* self, const gentity_t* other)
{
	if (other == self || !other->inuse || !other->client || other->health <= 0)
	{
		return qfalse;
	}
	if (other->client->ps.pm_type == PM_DEAD
		|| other->client->sess.sessionTeam == TEAM_SPECTATOR
		|| other->client->ps.pm_flags & PMF_FOLLOW
		|| other->s.NPC_class == CLASS_VEHICLE)
	{
		return qfalse;
	}
	if (self->enemy == other)
	{
		return qtrue;
	}
	if (self->s.number < MAX_CLIENTS && other->s.number < MAX_CLIENTS)
	{
		// player vs player: anyone not on my team
		return OnSameTeam(self, other) ? qfalse : qtrue;
	}
	return G_ValidEnemy(self, other);
}

// auto aim: the enemy whose chest is nearest the crosshair within the arc (g_saberBlasterAimArc half angle,
// g_saberBlasterAimRange), with a clear line of sight
static gentity_t* G_SaberBlasterFindTarget(const gentity_t* ent, const vec3_t eye, const vec3_t fwd)
{
	const float arc = Com_Clamp(0.0f, 180.0f, g_saberBlasterAimArc.value);
	const float range = g_saberBlasterAimRange.value;
	float best_dot = cosf(DEG2RAD(arc));
	gentity_t* best = NULL;

	for (int i = 0; i < level.num_entities; i++)
	{
		gentity_t* other = &g_entities[i];
		vec3_t spot = { 0 }, dir = { 0 };
		trace_t tr = { 0 };

		if (!G_SaberBlasterIsEnemy(ent, other))
		{
			continue;
		}
		CalcEntitySpot(other, SPOT_CHEST, spot);
		VectorSubtract(spot, eye, dir);
		if (VectorNormalize(dir) > range)
		{
			continue;
		}
		const float dot = DotProduct(dir, fwd);
		if (dot < best_dot)
		{
			continue;
		}
		trap->Trace(&tr, eye, NULL, NULL, spot, ent->s.number, MASK_SHOT, qfalse, 0, 0);
		if (tr.fraction < 1.0f && tr.entityNum != other->s.number)
		{
			continue;
		}
		best_dot = dot;
		best = other;
	}
	return best;
}

// Kyle bot / NPC pistol AI (2026-11-15, item 371): who the AI's burst is aimed at (entity number + 1, 0 = nobody).
// The auto aim arc is made for a player's crosshair; a bot / NPC whose burst was aimed at an enemy shoots him when he
// is roughly in front of him (60 degrees) with a clear line of fire
static int g_saberBlasterAITarget[MAX_GENTITIES];

static gentity_t* G_SaberBlasterAITargetFallback(const gentity_t* ent, const vec3_t eye, const vec3_t fwd)
{
	const int target_num = g_saberBlasterAITarget[ent->s.number] - 1;
	gentity_t* other = NULL;
	vec3_t spot = { 0 }, dir = { 0 };
	trace_t tr = { 0 };

	if (target_num < 0 || target_num >= ENTITYNUM_WORLD)
	{
		return NULL;
	}
	other = &g_entities[target_num];
	if (!G_SaberBlasterIsEnemy(ent, other))
	{
		return NULL;
	}
	CalcEntitySpot(other, SPOT_CHEST, spot);
	VectorSubtract(spot, eye, dir);
	if (VectorNormalize(dir) > g_saberBlasterAimRange.value || DotProduct(dir, fwd) < 0.5f)
	{
		return NULL;
	}
	trap->Trace(&tr, eye, NULL, NULL, spot, ent->s.number, MASK_SHOT, qfalse, 0, 0);
	if (tr.fraction < 1.0f && tr.entityNum != other->s.number)
	{
		return NULL;
	}
	return other;
}

// charge: 0 = a normal shot, 1 .. SABERBLASTER_CHARGE_LEVELS = a charged one (2026-10-31: walk + dash held, then let
// go; the saberlock shot is the full charge). The bolt grows with it and hits harder: CONC_DAMAGE x (2 + charge) / 2
void G_SaberBlasterFire(gentity_t* ent, const int charge, gentity_t* target)
{
	const qboolean charged = charge > 0 ? qtrue : qfalse;

	vec3_t eye = { 0 }, fwd = { 0 }, right = { 0 }, start = { 0 }, dir = { 0 };

	if (!ent || !ent->client || ent->health <= 0)
	{
		return;
	}

	VectorCopy(ent->client->ps.origin, eye);
	eye[2] += ent->client->ps.viewheight;
	AngleVectors(ent->client->ps.viewangles, fwd, right, NULL);

	// the pistol muzzle of the gun arm held out (item 404; the server has no pistol model and no arm pose)
	VectorCopy(eye, start);
	start[2] -= 10.0f;
	VectorMA(start, 28.0f, fwd, start);
	VectorMA(start, -8.0f, right, start);
	WP_TraceSetStart(ent, start, vec3_origin, vec3_origin);

	if (!target)
	{
		target = G_SaberBlasterFindTarget(ent, eye, fwd);
	}
	if (!target)
	{
		target = G_SaberBlasterAITargetFallback(ent, eye, fwd); // Kyle bot / NPC pistol AI (item 371)
	}
	if (target && target->inuse)
	{
		vec3_t spot = { 0 };
		CalcEntitySpot(target, SPOT_CHEST, spot);
		VectorSubtract(spot, start, dir);
	}
	else
	{
		// no enemy in the arc: where the crosshair points
		trace_t tr = { 0 };
		vec3_t end = { 0 };
		VectorMA(eye, 8192.0f, fwd, end);
		trap->Trace(&tr, eye, NULL, NULL, end, ent->s.number, MASK_SHOT, qfalse, 0, 0);
		VectorSubtract(tr.endpos, start, dir);
	}
	if (VectorNormalize(dir) < 1.0f)
	{
		VectorCopy(fwd, dir);
	}

	gentity_t* missile = CreateMissile(start, dir, BRYAR_PISTOL_VEL, 10000, ent, charged);

	missile->classname = "bryar_proj";
	missile->s.weapon = WP_BRYAR_PISTOL;

	if (charged)
	{
		const int level = charge > SABERBLASTER_CHARGE_LEVELS ? SABERBLASTER_CHARGE_LEVELS : charge;
		const int count = BRYAR_MAX_CHARGE * level / SABERBLASTER_CHARGE_LEVELS; // full charge = BRYAR_MAX_CHARGE
		const float box_size = BRYAR_ALT_SIZE * (count * 0.5f);

		missile->s.generic1 = count;
		missile->damage = CONC_DAMAGE * (2 + level) / 2;
		missile->methodOfDeath = MOD_BRYAR_PISTOL_ALT;
		VectorSet(missile->r.maxs, box_size, box_size, box_size);
		VectorSet(missile->r.mins, -box_size, -box_size, -box_size);
	}
	else
	{
		missile->damage = CONC_DAMAGE;
		missile->methodOfDeath = MOD_BRYAR_PISTOL;
	}
	missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK;
	missile->clipmask = MASK_SHOT;
	missile->bounceCount = 8;

	ent->client->accuracy_shots++;
}
// 2026-11-15 (DH, item 371, g_saberAIBlaster 1): Kyle Katarn bots and NPCs fight in SS_BLASTER and use it with
// thought. While the enemy is too far for the saber (more than 224 units edge to edge, or far above / below him) Kyle
// shoots the left hand pistol in short bursts, from far away now and then a charged shot, and reloads while nobody is
// near; once the enemy is close (under 144 units) he fights with the saber. The gap between the two distances keeps
// him from flickering between them, a change waits for a reaction time (easy 0.7 s .. hard 0.25 s) and he keeps a
// mode at least 1.2 s; an enemy who rushes in (under 72 units) ends the pistol at once. Pauses between bursts:
// g_saberBlasterAIFire (ms on average; shorter for better bots / harder skill). The pistol goes through the player's
// own fire path (walk + dash: bg_pmove.c PM_SaberBlasterFilterCmd - auto aim, clip, anims, charge). Human players are
// left alone. Bots: ai_main.c bot_saber_blaster; NPCs: g_active.c ClientThink_real.
extern qboolean PM_SaberInStart(int move);
extern qboolean PM_SaberInTransition(int move);

#define SABERBLASTER_AI_GUN_DIST	224.0f	// farther than this (edge to edge): out of saber reach, the pistol
#define SABERBLASTER_AI_SABER_DIST	144.0f	// nearer than this: back to the saber
#define SABERBLASTER_AI_DANGER_DIST	72.0f	// nearer than this: the pistol stops at once
#define SABERBLASTER_AI_HEIGHT		96.0f	// more height difference than this: out of saber reach too
#define SABERBLASTER_AI_CHARGE_DIST	384.0f	// charged shots only from this far
#define SABERBLASTER_AI_MODE_TIME	1200	// ms he keeps a mode before he changes again
#define SABERBLASTER_AI_LOST_SIGHT	1000	// ms the pistol waits for a lost enemy to show again
#define SABERBLASTER_AI_TAP			150		// ms walk + dash are held for a normal shot

static qboolean g_saberBlasterAIGun[MAX_GENTITIES];	// qtrue = pistol mode, qfalse = saber mode
static int g_saberBlasterAIModeTime[MAX_GENTITIES];	// when the mode last changed
static int g_saberBlasterAIWantSince[MAX_GENTITIES];	// since when the other mode has been wanted (0 = it isn't)
static int g_saberBlasterAISeenTime[MAX_GENTITIES];	// when he last had a clear line to the enemy
static int g_saberBlasterAIBurstEnd[MAX_GENTITIES];	// walk + dash held until then
static int g_saberBlasterAINextBurst[MAX_GENTITIES];	// no new burst before then

// a bot / NPC Kyle Katarn with one single-bladed saber: he gets SS_BLASTER and keeps it
qboolean G_SaberBlasterAIKeep(const gentity_t* ent)
{
	if (!g_saberAIBlaster.integer || !ent || !ent->client || ent->health <= 0)
	{
		return qfalse;
	}
	if (!(ent->r.svFlags & SVF_BOT) && ent->s.eType != ET_NPC)
	{
		return qfalse;
	}
	if (ent->client->ps.weapon != WP_SABER
		|| !ent->client->saber[0].model[0]
		|| ent->client->saber[1].model[0]
		|| ent->client->saber[0].numBlades != 1
		|| (ent->client->saber[0].stylesForbidden & (1 << SS_BLASTER)))
	{
		return qfalse;
	}
	return G_SaberBlasterKyleModel(ent);
}

// every frame before Pmove (g_active.c): an AI Kyle is put on SS_BLASTER once he is free, and the random style
// switches of the bot / NPC AI don't stick
void G_SaberBlasterAIStyle(gentity_t* ent)
{
	gclient_t* client = NULL;
	playerState_t* ps = NULL;

	if (!G_SaberBlasterAIKeep(ent))
	{
		return;
	}
	client = ent->client;
	ps = &client->ps;
	if (client->saberStylesKnown)
	{
		client->saberStylesKnown |= 1 << SS_BLASTER;
	}
	if (ps->fd.saberAnimLevel == SS_BLASTER && ps->fd.saber_anim_levelBase == SS_BLASTER)
	{
		return;
	}
	if (ps->weaponTime > 0
		|| ps->saberLockTime >= level.time
		|| PM_SaberInAttack(ps->saberMove)
		|| PM_SaberInStart(ps->saberMove)
		|| PM_SaberInTransition(ps->saberMove))
	{
		return;
	}
	ps->fd.saber_anim_levelBase = ps->fd.saberAnimLevel = SS_BLASTER;
	ps->fd.saberDrawAnimLevel = SS_BLASTER;
	client->saberCycleQueue = SS_BLASTER;
}

static void G_SaberBlasterAIReset(const int ent_num)
{
	g_saberBlasterAIGun[ent_num] = qfalse;
	g_saberBlasterAIWantSince[ent_num] = 0;
	g_saberBlasterAIBurstEnd[ent_num] = 0;
	g_saberBlasterAITarget[ent_num] = 0;
}

static void G_SaberBlasterAIDebug(const gentity_t* ent, const char* what, const float dist)
{
	if (d_JediAI.integer || g_DebugSaberCombat.integer)
	{
		Com_Printf(S_COLOR_CYAN"%s: %s (%.0f away)\n", ent->NPC_type ? ent->NPC_type : ent->client->pers.netname, what, dist);
	}
}

// picks pistol or saber for an AI Kyle and holds walk + dash for his bursts; skill 0 (easy) .. 3 (hard)
void G_SaberBlasterAI(gentity_t* ent, gentity_t* enemy, int skill, usercmd_t* ucmd)
{
	const int ent_num = ent ? ent->s.number : 0;
	playerState_t* ps = NULL;
	vec3_t eye = { 0 }, spot = { 0 }, to_enemy = { 0 };
	trace_t tr = { 0 };
	qboolean high = qfalse, visible = qfalse, want_gun = qfalse;
	float edge_dist = 0;

	if (!ent || !ucmd || !G_SaberBlasterAIKeep(ent))
	{
		if (ent && (g_saberBlasterAIGun[ent_num] || g_saberBlasterAIBurstEnd[ent_num] || g_saberBlasterAITarget[ent_num]))
		{
			G_SaberBlasterAIReset(ent_num);
		}
		return;
	}
	ps = &ent->client->ps;
	skill = skill < 0 ? 0 : skill > 3 ? 3 : skill;

	if (ps->fd.saberAnimLevel != SS_BLASTER
		|| ps->saberHolstered == 2
		|| g_saberBlasterAIFire.integer <= 0
		|| !enemy || !enemy->inuse || !enemy->client || enemy->health <= 0
		|| ps->saberLockTime >= level.time
		|| ps->saberInFlight
		|| PM_InKnockDown(ps)
		|| (ent->NPC && (ent->NPC->scriptFlags & SCF_DONT_FIRE))
		|| (ent->flags & FL_LOCK_PLAYER_WEAPONS))
	{
		G_SaberBlasterAIReset(ent_num);
		return;
	}

	VectorCopy(ps->origin, eye);
	eye[2] += ps->viewheight;
	CalcEntitySpot(enemy, SPOT_CHEST, spot);
	VectorSubtract(enemy->r.currentOrigin, ent->r.currentOrigin, to_enemy);
	high = fabs(to_enemy[2]) > SABERBLASTER_AI_HEIGHT ? qtrue : qfalse;
	to_enemy[2] = 0;
	edge_dist = VectorLength(to_enemy) - (ent->r.maxs[0] + enemy->r.maxs[0]);

	trap->Trace(&tr, eye, NULL, NULL, spot, ent_num, MASK_SHOT, qfalse, 0, 0);
	visible = tr.fraction >= 1.0f || tr.entityNum == enemy->s.number ? qtrue : qfalse;
	if (visible)
	{
		g_saberBlasterAISeenTime[ent_num] = level.time;
	}

	if (edge_dist < SABERBLASTER_AI_DANGER_DIST && !high)
	{//he rushed in: the saber, now
		if (g_saberBlasterAIGun[ent_num])
		{
			G_SaberBlasterAIReset(ent_num);
			g_saberBlasterAIModeTime[ent_num] = level.time;
			G_SaberBlasterAIDebug(ent, "saber, enemy rushed in", edge_dist);
		}
		g_saberBlasterAIWantSince[ent_num] = 0;
		return;
	}

	if (g_saberBlasterAIGun[ent_num])
	{//keep shooting until he is close, or gone from sight a while
		want_gun = (edge_dist >= SABERBLASTER_AI_SABER_DIST || high)
			&& edge_dist <= g_saberBlasterAimRange.value
			&& level.time - g_saberBlasterAISeenTime[ent_num] < SABERBLASTER_AI_LOST_SIGHT
			? qtrue : qfalse;
	}
	else
	{//start shooting once he is out of saber reach and in sight
		want_gun = visible
			&& edge_dist <= g_saberBlasterAimRange.value
			&& (edge_dist > SABERBLASTER_AI_GUN_DIST || high)
			? qtrue : qfalse;
	}

	if (want_gun != g_saberBlasterAIGun[ent_num])
	{
		static const int react_time[4] = { 700, 500, 350, 250 };
		if (!g_saberBlasterAIWantSince[ent_num])
		{
			g_saberBlasterAIWantSince[ent_num] = level.time;
		}
		if (level.time - g_saberBlasterAIWantSince[ent_num] >= react_time[skill]
			&& level.time - g_saberBlasterAIModeTime[ent_num] >= SABERBLASTER_AI_MODE_TIME)
		{
			if (want_gun)
			{
				g_saberBlasterAIGun[ent_num] = qtrue;
				g_saberBlasterAIWantSince[ent_num] = 0;
				g_saberBlasterAINextBurst[ent_num] = level.time + Q_irand(0, 300);
				G_SaberBlasterAIDebug(ent, "pistol", edge_dist);
			}
			else
			{
				G_SaberBlasterAIReset(ent_num); // a charge being held goes as walk + dash go up
				G_SaberBlasterAIDebug(ent, "saber", edge_dist);
			}
			g_saberBlasterAIModeTime[ent_num] = level.time;
		}
	}
	else
	{
		g_saberBlasterAIWantSince[ent_num] = 0;
	}

	if (!g_saberBlasterAIGun[ent_num])
	{
		return;
	}

	if (ps->ammo[SABERBLASTER_CLIP_SLOT] >= SABERBLASTER_CLIP_SIZE)
	{//empty clip: reload (nobody is near in pistol mode)
		g_saberBlasterAIBurstEnd[ent_num] = 0;
		if (ps->weaponTime <= 0)
		{
			ucmd->buttons |= BUTTON_WALKING | BUTTON_DASH | BUTTON_ATTACK;
		}
		return;
	}

	if (level.time >= g_saberBlasterAIBurstEnd[ent_num] && level.time >= g_saberBlasterAINextBurst[ent_num])
	{
		static const int pause_pct[4] = { 150, 115, 85, 60 };
		static const int charge_pct[4] = { 10, 20, 30, 40 };
		vec3_t fwd = { 0 }, dir = { 0 };
		int pause = 0, chance = 0, burst = 0;

		if (!visible
			|| ps->weaponTime > 0
			|| ps->groundEntityNum == ENTITYNUM_NONE
			|| PM_SaberInAttack(ps->saberMove)
			|| PM_SaberInStart(ps->saberMove))
		{
			return;
		}
		AngleVectors(ps->viewangles, fwd, NULL, NULL);
		VectorSubtract(spot, eye, dir);
		VectorNormalize(dir);
		if (DotProduct(fwd, dir) < 0.9f)
		{//not facing him yet
			return;
		}
		pause = g_saberBlasterAIFire.integer * pause_pct[skill] / 100;
		chance = charge_pct[skill];
		if (ent->NPC && ent->NPC->rank >= RANK_CAPTAIN)
		{
			chance = chance * 3 / 2;
		}
		else if (ent->NPC && ent->NPC->rank >= RANK_COMMANDER)
		{
			chance = chance * 5 / 4;
		}
		burst = SABERBLASTER_AI_TAP;
		if (SABERBLASTER_CLIP_SIZE - ps->ammo[SABERBLASTER_CLIP_SLOT] > SABERBLASTER_CHARGE_LEVELS
			&& edge_dist >= SABERBLASTER_AI_CHARGE_DIST
			&& Q_irand(1, 100) <= chance)
		{
			burst = SABERBLASTER_CHARGE_FULL + 100; // a charged shot
		}
		g_saberBlasterAIBurstEnd[ent_num] = level.time + burst;
		g_saberBlasterAINextBurst[ent_num] = g_saberBlasterAIBurstEnd[ent_num] + Q_irand(pause / 2, pause * 3 / 2);
		g_saberBlasterAITarget[ent_num] = enemy->s.number + 1;
	}

	if (level.time < g_saberBlasterAIBurstEnd[ent_num])
	{
		ucmd->buttons |= BUTTON_WALKING | BUTTON_DASH;
		ucmd->buttons &= ~(BUTTON_ATTACK | BUTTON_ALT_ATTACK); // attack held too would reload instead
	}
}
#endif
