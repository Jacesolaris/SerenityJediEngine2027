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
// g_local.h -- local definitions for game module

// define GAME_INCLUDE so that g_public.h does not define the
// short, server-visible gclient_t and gentity_t structures,
// because we define the full size ones in this file
#define	GAME_INCLUDE
#include "ui/gameinfo.h"
#include "game/g_shared.h"
#else
// g_local.h -- local definitions for game module

#include "qcommon/q_shared.h"
#include "game/bg_public.h"
#include "game/bg_vehicles.h"
#include "game/g_public.h"

typedef struct gentity_s gentity_t;
typedef struct gclient_s gclient_t;

//npc stuff
#include "game/b_public.h"
#include "game/ai.h"
#endif
#include "game/anims.h"

#ifdef SP_GAME
#include <vector>
#include <string>
#else
#include "game/teams.h"
#include <qcommon\q_platform.h>
#include <qcommon\q_math.h>

extern int gPainMOD;
extern int gPainHitLoc;
extern vec3_t gPainPoint;
#endif

//==================================================================

// the "game version" client command will print this plus compile date
#define	GAMEVERSION	"SerenityJediEngine2027"

#ifndef SP_GAME
#define SECURITY_LOG "security.log"
#endif

#define BODY_QUEUE_SIZE		8

#ifdef SP_GAME
#define Q3_INFINITE			16777216
#else
#ifndef INFINITE
#define INFINITE			1000000
#endif
#endif

#define	FRAMETIME			100					// msec
#ifdef SP_GAME
#define	EVENT_VALID_MSEC	300
#endif
#define	CARNAGE_REWARD_TIME	3000
#define REWARD_SPRITE_TIME  2000

#define	INTERMISSION_DELAY_TIME	1000
#ifndef SP_GAME
#define	SP_INTERMISSION_DELAY_TIME	5000

#define AUTOSAVE_TELE		0x00000001 //->spawnflag for autosave map entities that teleport all players when activated
#define AUTOSAVE_EDITOR		0x00000002 //this autosave point was created with the CoOp editor, used to know if the autosave should be rendered when the CoOp Editor is on.
#endif

//primarily used by NPCs
#define	START_TIME_LINK_ENTS		FRAMETIME*1 // time-delay after map start at which all ents have been spawned, so can link them

#define	START_TIME_FIND_LINKS		FRAMETIME*2 // time-delay after map start at which you can find linked entities
#define	START_TIME_MOVERS_SPAWNED	FRAMETIME*2 // time-delay after map start at which all movers should be spawned
#define	START_TIME_REMOVE_ENTS		FRAMETIME*3 // time-delay after map start to remove temporary ents
#define	START_TIME_NAV_CALC			FRAMETIME*4 // time-delay after map start to connect waypoints and calc routes
#define	START_TIME_FIND_WAYPOINT	FRAMETIME*5 // time-delay after map start after which it's okay to try to find your best waypoint

#ifdef SP_GAME
// gentity->flags
#define	FL_SHIELDED				  0x00000001	// protected from all damage except lightsabers
#define FL_DMG_BY_HEAVY_WEAP_ONLY 0x00000002	// protected from all damage except heavy weap class missiles
#define	FL_DMG_BY_SABER_ONLY	  0x00000004	//protected from all damage except saber damage
#endif

// gentity->flags
#define	FL_GODMODE				  0x00000010
#ifndef SP_GAME
#define FL_NO_SABER_RETURN		    0x00000040	// script SET_NO_SABER_RETURN: an NPC's saber that lies on the floor is not pulled back (SP)
#endif
#define	FL_NOTARGET				  0x00000020
#define	FL_TEAMSLAVE			  0x00000400	// not the first on the team
#define FL_NO_KNOCKBACK			  0x00000800
#define FL_DROPPED_ITEM			  0x00001000
#ifdef SP_GAME
#define	FL_DONT_SHOOT			  0x00002000	// Can target him, but not shoot him
#define	FL_UNDYING				  0x00004000	// Takes damage down to 1 point, but does not die
//#define FL_NO_SABER_RETURN		  0x00008000	//prevents NPC hilts from being auto-returned to their hand after a short time.
#define FL_NOFORCE       		  0x00008000
#define FL_LOCK_PLAYER_WEAPONS	  0x00010000	// player can't switch weapons... ask james if there's a better spot for this
#define FL_DISINTEGRATED		  0x00020000	// marks that the corpse has already been disintegrated
#define FL_FORCE_PULLABLE_ONLY	  0x00040000	// cannot be force pushed
#define FL_NO_IMPACT_DMG		  0x00080000	// Will not take impact damage
#define FL_OVERCHARGED_HEALTH	  0x00100000	// Reduce health back to max
#define FL_NO_ANGLES			  0x00200000	// No bone angle overrides, no pitch or roll in full angles
#else
#define FL_NO_BOTS				    0x00002000	// spawn point not for bot use
#define FL_NO_HUMANS			    0x00004000	// spawn point just for bots
#define FL_FORCE_GESTURE		    0x00008000	// force gesture on client
#define FL_INACTIVE				    0x00010000	// inactive
#define FL_NAVGOAL				    0x00020000	// for npc nav stuff
#define	FL_DONT_SHOOT			    0x00040000
#define FL_SHIELDED				    0x00080000
#define FL_UNDYING				    0x00100000	// takes damage down to 1, but never dies
#define FL_LOCK_PLAYER_WEAPONS	    0x00200000	// No bone angle overrides, no pitch or roll in full angles
#endif
#define FL_RED_CROSSHAIR		  0x00400000	// Crosshair red on me
#ifdef SP_GAME
#define FL_VADERBREATH		      0x00800000	// VADERBREATH
#define FL_VADERBREATHDAMAGED     0x01000000	// VADERBREATHDAMAGED
#define FL_FORCEMODE              0x02000000	// unlimitedpower
#define FL_BLOCKPOINTMODE         0x04000000	// thisweaponisyourlife
#define FL_MORELIGHPLAYER         0x08000000	// Just make him glow a bit
#define	FL_DINDJARIN			  0x10000000	// protected from all damage except lightsabers for 20% of the time
#define	FL_BOBAFETT 			  0x20000000	// protected from all damage
#define	FL_SABERDAMAGE_RESIST	  0x40000000	// Partially resistant to sabers
#define	FL_STAMINA_MODE     	  0x80000000	// uNLIMITED STAMINA

//Pointer safety utilities
#define VALID( a )		( a != NULL )
#define	VALIDATE( a )	( assert( a ) )

#define	VALIDATEV( a )	if ( a == NULL ) {	assert(0);	return;			}
#define	VALIDATEB( a )	if ( a == NULL ) {	assert(0);	return qfalse;	}
#define VALIDATEP( a )	if ( a == NULL ) {	assert(0);	return NULL;	}

#define VALIDSTRING( a )	( ( a != NULL ) && ( a[0] != '\0' ) )

#define SABER_SMASH_COOLDOWN_MS 20000

//animations
class animFileSet_t
{
public:
#else
#define	FL_DINDJARIN			    0x00800000	// protected from all damage except lightsabers for 20% of the time
#define	FL_BOBAFETT 			    0x01000000	// protected from all damage
#define	FL_BOUNCE				    0x00100000		// for missiles
#define	FL_BOUNCE_HALF			    0x00200000		// for missiles
#define	FL_BOUNCE_SHRAPNEL		    0x00400000		// special shrapnel flag
#define	FL_VEH_BOARDING			0x00000080		// a rider who climbs off a vehicle. (a bit of its own, 2026-12-22: it was FL_DINDJARIN's, whoever wears that armour was thrown off a speeder at once)
#define FL_DMG_BY_SABER_ONLY		0x00000100 //only take dmg from saber (a bit of its own, 2026-12-22: it was FL_BOBAFETT's: nothing but a saber could hurt Boba Fett. SP has a bit for each)
#define FL_DMG_BY_HEAVY_WEAP_ONLY	0x02000000 //only take dmg from explosives
#define FL_BBRUSH					0x04000000 //I am a breakable brush
#define FL_NO_IMPACT_DMG			0x08000000	// Will not take impact damage
#define	FL_SABERDAMAGE_RESIST		0x10000000	// protected from all damage except lightsabers for 20% of the time
#define FL_NOFORCE				    0x20000000
#define FL_BLOCKPOINTMODE			0x40000000	// script SET_ENDLESS_BP: the block points are always full (SP)

#define SABERTWEAK_INTERPOLATE			(0x0001u) // use SP style interpolation, also fix various small issues
#define SABERTWEAK_PROLONGDAMAGE		(0x0002u) // allow damaging in wind-up and return animations
#define SABERTWEAK_POSDEFLECTION		(0x0004u) // calculate deflection based on position rather than animation
#define SABERTWEAK_SPECIALMOVEDMG		(0x0008u) // tweak damages for special moves
#define SABERTWEAK_TRACESIZE			(0x0010u) // use SP saber trace size or based off radius defined in .sab file
#define SABERTWEAK_REDUCEBLOCKS			(0x0020u) // reduce chance of blocking based on saber stance
#define SABERTWEAK_TWOBLADEDEFLECTFIX	(0x0040u) // fix deflection bug when toggling second saber
#define SABERTWEAK_NERFDMG				(0x0080u) // nerf moves like roll-stab
#define SABERTWEAK_NOTLOCATIONBASED		(0x0100u) // never use location based damage for sabers

//#ifndef FINAL_BUILD
//#define DEBUG_SABER_BOX
//#endif

// make sure this matches game/match.h for botlibs
#define EC "\x19"

#define	MAX_G_SHARED_BUFFER_SIZE		8192

// used for communication with the engine
typedef union sharedBuffer_u
{
	char raw[MAX_G_SHARED_BUFFER_SIZE];
	T_G_ICARUS_PLAYSOUND playSound;
	T_G_ICARUS_SET set;
	T_G_ICARUS_LERP2POS lerp2Pos;
	T_G_ICARUS_LERP2ORIGIN lerp2Origin;
	T_G_ICARUS_LERP2ANGLES lerp2Angles;
	T_G_ICARUS_GETTAG getTag;
	T_G_ICARUS_LERP2START lerp2Start;
	T_G_ICARUS_LERP2END lerp2End;
	T_G_ICARUS_USE use;
	T_G_ICARUS_KILL kill;
	T_G_ICARUS_REMOVE remove;
	T_G_ICARUS_PLAY play;
	T_G_ICARUS_GETFLOAT getFloat;
	T_G_ICARUS_GETVECTOR getVector;
	T_G_ICARUS_GETSTRING getString;
	T_G_ICARUS_SOUNDINDEX soundIndex;
	T_G_ICARUS_GETSETIDFORSTRING getSetIDForString;
} sharedBuffer_t;

extern sharedBuffer_t gSharedBuffer;

//Airspace entities
gentity_t* airspace[32];
int numAirspaces;

// movers are things like doors, plats, buttons, etc
typedef enum
{
	MOVER_POS1,
	MOVER_POS2,
	MOVER_1TO2,
	MOVER_2TO1
} moverState_t;

#define SP_PODIUM_MODEL		"models/mapobjects/podium/podium4.md3"

typedef enum
{
	HL_NONE = 0,
	HL_FOOT_RT,
	HL_FOOT_LT,
	HL_LEG_RT,
	HL_LEG_LT,
	HL_WAIST,
	HL_BACK_RT,
	HL_BACK_LT,
	HL_BACK,
	HL_CHEST_RT,
	HL_CHEST_LT,
	HL_CHEST,
	HL_ARM_RT,
	HL_ARM_LT,
	HL_HAND_RT,
	HL_HAND_LT,
	HL_HEAD,
	HL_GENERIC1,
	HL_GENERIC2,
	HL_GENERIC3,
	HL_GENERIC4,
	HL_GENERIC5,
	HL_GENERIC6,
	//# #eol
	HL_MAX
} hitLocation_t;

#define		MAX_OBJECTIVES			6
#define		MAX_OBJECTIVEDEPENDANCY	6

#define MAX_GEN_NPCTYPES 32
#define MAX_GEN_COUNT 32
#define MAX_GEN_FIRSTGOALS 8

typedef gentity_t* pgentity_t;

typedef struct gnpcgentype_s
{
	int luck;
	char* type;
} gnpcgentype_t;

typedef struct gnpcgen_s
{
	gnpcgentype_t npcTypes[MAX_GEN_NPCTYPES];
	int totalLuck;

	int max2; //RoAR mod NOTE: This is our MAX linux busted function
	int interval;

	int numFirstGoals;
	vec3_t firstGoal[MAX_GEN_FIRSTGOALS];

	int lastSpawn;

	int numSpawned;
	pgentity_t spawned[MAX_GEN_COUNT];
} gnpcgen_t;

//============================================================================
extern void* precachedKyle;
extern void* g2SaberInstance;

extern qboolean gEscaping;
extern int gEscapeTime;

struct gentity_s
{
	//rww - entstate must be first, to correspond with the bg shared entity structure
	entityState_t s; // communicated by server to clients
	playerState_t* playerState; //ptr to playerstate if applicable (for bg ents)
	Vehicle_t* m_pVehicle; //vehicle data
	void* ghoul2; //g2 instance
	int localAnimIndex; //index locally (game/cgame) to anim data for this skel
	vec3_t modelScale; //needed for g2 collision

	//From here up must be the same as centity_t/bgEntity_t

	entityShared_t r; // shared by both the server system and game

	//rww - these are shared icarus things. They must be in this order as well in relation to the entityshared structure.
	int taskID[NUM_TIDS];
	parms_t* parms;
	char* behaviorSet[NUM_BSETS];
	char* script_targetname;
	int delayScriptTime;
	char* fullName;

	//rww - targetname and classname are now shared as well. ICARUS needs access to them.
	char* targetname;
	char* classname; // set in QuakeEd

	//rww - and yet more things to share. This is because the nav code is in the exe because it's all C++.
	int waypoint; //Set once per frame, if you've moved, and if someone asks
	int lastWaypoint; //To make sure you don't double-back
	int lastValidWaypoint; //ALWAYS valid -used for tracking someone you lost
	int noWaypointTime;
	//Debouncer - so don't keep checking every waypoint in existance every frame that you can't find one
	int combatPoint;
	int failedWaypoints[MAX_FAILED_NODES];
	int failedWaypointCheckTime;

	int next_roff_time; //rww - npc's need to know when they're getting roff'd

	// DO NOT MODIFY ANYTHING ABOVE THIS, THE SERVER
	// EXPECTS THE FIELDS IN THAT ORDER!
	//================================

	struct gclient_s* client; // NULL if not a client

	int clientNum; // ranges from 0 to MAX_CLIENTS-1

	gNPC_t* NPC; //Only allocated if the entity becomes an NPC
	int cantHitEnemyCounter;
	//HACK - Makes them look for another enemy on the same team if the one they're after can't be hit

	qboolean noLumbar; //see note in cg_local.h

	qboolean inuse;

	int lockCount; //used by NPCs

	int spawnflags; // set in QuakeEd

	int teamnodmg; // damage will be ignored if it comes from this team

	char* roffname; // set in QuakeEd
	char* rofftarget; // set in QuakeEd

	char* healingclass; //set in quakeed
	char* healingsound; //set in quakeed
	int healingrate; //set in quakeed
	int healingDebounce; //debounce for generic object healing shiz

	char* ownername;

	int objective;
	int side;

	int passThroughNum; // set to index to pass through (+1) for missiles

	int aimDebounceTime;
	int painDebounceTime;
	int attackDebounceTime;
	int alliedTeam; // only useable by this team, never target this team
	int turretNPCTeam; // misc_turret(G2): 1 + the NPC team (NPCTEAM_*) it is on and never shoots, as SP's noDamageTeam; 0 none (2026-12-12)

	int roffid; // if roffname != NULL then set on spawn

	qboolean neverFree; // if true, FreeEntity will only unlink
	// bodyque uses this

	int flags; // FL_* variables

	char* model;
	char* model2;
	int freetime; // level.time when the object was freed

	int eventTime; // events will be cleared EVENT_VALID_MSEC after set
	qboolean freeAfterEvent;
	qboolean unlinkAfterEvent;
	int sentryDeadThink;
	int forceFieldThink;

	qboolean physicsObject; // if true, it can be pushed by movers and fall off edges
	// all game items are physicsObjects,
	float physicsBounce; // 1.0 = continuous bounce, 0.0 = no bounce
	int clipmask; // brushes with this content value will be collided against
	// when moving.  items and corpses do not collide against
	// players, for instance

	//Only used by NPC_spawners
	char* NPC_type;
	char* NPC_targetname;
	char* NPC_target;

	// movers
	moverState_t moverState;
	int soundPos1;
	int sound1to2;
	int sound2to1;
	int soundPos2;
	int soundLoop;
	gentity_t* parent;
	gentity_t* nextTrain;
	gentity_t* prevTrain;
	vec3_t pos1, pos2;

	//for npc's
	vec3_t pos3;

	union
	{
		vec3_t pos4;
	};

	char* message;

	int timestamp; // body queue sinking, etc

	float angle; // set in editor, -1 = up, -2 = down
	char* target;
	char* target2;
	char* target3; //For multiple targets, not used for firing/triggering/using, though, only for path branches
	char* target4; //For multiple targets, not used for firing/triggering/using, though, only for path branches
	char* target5; //mainly added for siege items
	char* target6; //mainly added for siege items

	char* team;
	char* targetShaderName;
	char* targetShaderNewName;
	gentity_t* targetEnt;

	char* closetarget;
	char* opentarget;
	char* paintarget;

	char* goaltarget;
	char* idealclass;

	float radius;

	int maxHealth; //used as a base for crosshair health display

	float speed;
	vec3_t movedir;
	float mass;
	int setTime;

	//Force effects
	int forcePushTime;
	int forcePuller; //who force-pulled me (so we don't damage them if we hit them)

	//Think Functions
	int nextthink;
	void (*think)(gentity_t* self);
	void (*reached)(gentity_t* self); // movers call this when hitting endpoint
	void (*blocked)(gentity_t* self, gentity_t* other);
	void (*touch)(gentity_t* self, gentity_t* other, trace_t* trace);
	void (*use)(gentity_t* self, gentity_t* other, gentity_t* activator);
	void (*pain)(gentity_t* self, gentity_t* attacker, int damage);
	void (*die)(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod);

	int pain_debounce_time;
	int fly_sound_debounce_time; // wind tunnel
	int last_move_time;

	//Health and damage fields
	int health;
	qboolean takedamage;
	material_t material;
	int damageDecreaseTime;

	//keeps track of jetpack fuel
	int jetpackFuel;
	int cloakFuel;

	int lives;
	int liveExp;

	int damage;
	int dflags;
	int splashDamage; // quad will increase this without increasing radius
	int splashRadius;
	int methodOfDeath;
	int splashMethodOfDeath;

	int locationDamage[HL_MAX]; // Damage accumulated on different body locations

	int count;
	int bounceCount;
	qboolean alt_fire;

	gentity_t* chain;
	gentity_t* enemy;
	gentity_t* lastEnemy;
	gentity_t* activator;
	gentity_t* teamchain; // next entity in team
	gentity_t* teammaster; // master of the team

	int watertype;
	int waterlevel;

	int noise_index;

	// timing variables
	float wait;
	float random;
	int delay;

	//generic values used by various entities for different purposes.
	int genericValue1;
	int genericValue2;
	int genericValue3;
	int genericValue4;
	int genericValue5;
	int genericValue6;
	int genericValue7;
	int genericValue8;
	int genericValue9;
	int genericValue10;
	int genericValue11;
	int genericValue12;
	int genericValue13;
	int genericValue14;
	int genericValue15;

	short genericBolt1; // For bolts special to an entity
	short genericBolt2;
	short genericBolt3;
	short genericBolt4;
	short genericBolt5;

	char* soundSet;

	qboolean isSaberEntity;

	int damageRedirect; //if entity takes damage, redirect to..
	int damageRedirectTo; //this entity number

	vec3_t epVelocity;
	float epGravFactor;

	gitem_t* item; // for bonus items
	int nDamageFromVehicleTimer;

	int IcarusSoundTime; //manual debouncer for Icarus sound scripting.
	char* cameraGroup; //used for cameragroup targeting

	int startFrame; //startframe for map entity animations
	int endFrame; //endframe for map entity animations
	qboolean loopAnim; //does this animation loop?

	int roff_ctr; // current roff frame we are playing
	// SerenityJediEngine2027 add
	int IDCode; // Used for GLua to identify old ent references
	int UsesELS;
	int useDebounceTime; // for cultist_destroyer

	vec3_t mins, maxs;
	int lastInAirTime;

	qhandle_t cinematicModel;

	vec3_t spawn_pos;

	vec3_t origOrigin;
	int bot_strafe_left_timer;
	int bot_strafe_right_timer;
	int bot_strafe_crouch_timer;
	int bot_strafe_jump_timer;
	int bot_strafe_target_timer;
	vec3_t bot_strafe_target_position;
	int bot_check_speach_time;
	int check_speach_time;

	gentity_t* owner; // objects never interact with their owners, to
	// prevent player missiles from immediately
	// colliding with their owner
	gnpcgen_t* npcgen;

	int npc_attack_time;

	int npc_roll_time;
	qboolean npc_roll_start;
	int npc_roll_direction;
	int fx_time; // timer for beam in/out effects.
	int wpCurrent;
	int beStillTime;

	int reloadTime; //Every 0.2 seconds reload a bullet
	int reloadCooldown;
	int aiClipShots; // AI clips and reloads (2026-10-31): shots fired from the current clip (bots + NPCs)
	int aiClipWeapon; // the weapon those shots were fired with
	int grenadeKind; // grenades (2026-10-31): a player's grenade type (grenade command), a WP_THERMAL variant, 0 = stock
	int grenadeCookStage; // cooking: 1 = pin pulled (cook sound), 2 = the warning beep has played
	int grenadeDotKind; // burning or poisoned (GK_FIRE / GK_POISON) until grenadeDotEnd
	int grenadeDotEnd;
	int grenadeDotNext; // the next damage tick
	int grenadeDotAttacker; // entity number of the thrower
	int grenadeDotDamage; // damage per tick
	int statusLookTime; // status looks (2026-11-16): FLAG_ICELOOK / FLAG_CARBONITE / FLAG_STUNLOOK in userInt3 until then
	// personal shields (2026-11-16, JKG; g_weapon.c): the worn shield (bgPersonalShields index, 0 = none) and its state
	int shieldType;
	int shieldCharge;
	int shieldLastHit;
	int shieldNextRegen;
	int shieldRecharging;
	int shieldChecked; // NPCs / bots: g_npcShields rolled
	int shieldWasDead; // refilled on respawn
	// NPC chatter (2026-11-16, NPC.c): partner entity + 1, role (1 leads), voice set + 1 (-1 none), dialog, line, timers
	int chatPartner;
	int chatRole;
	int chatSet;
	int chatDialog;
	int chatLine;
	int chatLines;
	int chatTime;
	int chatNext;
	// bot talk and taunts (2026-11-16, ai_main.c bot_social_think): partner client + 1, leads, line, timers
	int botChatPartner;
	int botChatLead;
	int botChatLine;
	int botChatLines;
	int botChatTime;
	int botChatNext;
	int botTauntNext;
	int botTauntReply;
	char botVoice[32]; // its character's voice folder with the voice command lines ("" = none)
	int botVoiceChecked;
	int TimeOfWeaponDrop;
	qboolean exPhysWarned;
	int weaponfiredelaytime;
	int corpsePushUntil; // ragdoll: until when this body can be pushed (G_PushCorpse)
	int corpseTouchTime; // ragdoll: walking into it pushes again after this (G_CorpseTouchPush)
	// SP NPC fields used by the SP Jedi AI port (DH 2026-10-24)
	int Dash_NPC_Count;
	qboolean saberPower;
	int saberPowerTime;
	int next_kick_time;
	// saber slice (g_combat.c G_SaberSlice): cuts made on this body since it last spawned
	int saberSliceCount;
	int saberSliceBones; // bit per SABERSLICE_BONE_* already cut
	int saberSliceSpawn; // ps.persistant[PERS_SPAWN_COUNT] when the cuts were made
	// DH 2026-12-03: each cut's slot and plane (in its anchor bone's space), so that a part an earlier cut took away is
	// not cut again (G_SaberSlice, g_saberSliceGone). 4 = MAX_SABER_SLICES
	int saberSliceGoneSlot[4];
	float saberSliceGonePlane[4][4];
	float saberSliceGoneOwned[4][2]; // ... and who went with it (the cut's owners, G_SaberSliceOwners; 0 0: not decided)
	// Missions: this entity's block in the map's entity string, from 1 (0: not one of the map's own), so a checkpoint's
	// state finds it again after the map's next load (g_missionstate.c)
	int missionSpawnIndex;
	// Missions: an NPC's spawner (its missionSpawnIndex; | 0x10000: its last NPC, the one with its closetarget), so a
	// checkpoint's state brings it back from there (g_missionstate.c)
	int missionSpawner;
};

#define DAMAGEREDIRECT_HEAD		1
#define DAMAGEREDIRECT_RLEG		2
#define DAMAGEREDIRECT_LLEG		3

typedef enum
{
	CON_DISCONNECTED,
	CON_CONNECTING,
	CON_CONNECTED
} clientConnected_t;

typedef enum
{
	SPECTATOR_NOT,
	SPECTATOR_FREE,
	SPECTATOR_FOLLOW,
	SPECTATOR_SCOREBOARD
} spectatorState_t;

typedef enum
{
	TEAM_BEGIN,
	// Beginning a team game, spawn at base
	TEAM_ACTIVE // Now actively playing
} playerTeamStateState_t;

typedef struct playerTeamState_s
{
	playerTeamStateState_t state;

	int location;

	int captures;
	int basedefense;
	int carrierdefense;
	int flagrecovery;
	int fragcarrier;
	int assists;

	float lasthurtcarrier;
	float lastreturnedflag;
	float flagsince;
	float lastfraggedcarrier;
} playerTeamState_t;

// the auto following clients don't follow a specific client
// number, but instead follow the first two active players
#define	FOLLOW_ACTIVE1	-1
#define	FOLLOW_ACTIVE2	-2

// client data that stays across multiple levels or tournament restarts
// this is achieved by writing all the data to cvar strings at game shutdown
// time and reading them back at connection time.  Anything added here
// MUST be dealt with in G_InitSessionData() / G_ReadSessionData() / G_WriteSessionData()
typedef struct clientSession_s
{
	team_t sessionTeam;
	int spectatorNum; // for determining next-in-line to play
	spectatorState_t spectatorState;
	int spectatorClient; // for chasecam and follow mode
	int wins, losses; // tournament stats
	int selectedFP; // check against this, if doesn't match value in playerstate then update userinfo
	int saberLevel; // similar to above method, but for current saber attack level
	int setForce; // set to true once player is given the chance to set force powers
	int updateUITime; // only update userinfo for FP/SL if < level.time
	qboolean teamLeader; // true when this client is a team leader
	char siegeClass[64];
	int duelTeam;
	int siegeDesiredTeam;

	char IP[NET_ADDRSTRMAXLEN];

	// used to set the ally ids. The allies dont receive damage from this player
	int ally1;
	int ally2;
} clientSession_t;

// playerstate mGameFlags
#define	PSG_VOTED				(1<<0)		// already cast a vote
#define PSG_TEAMVOTED			(1<<1)		// already cast a team vote

//
#define MAX_NETNAME			72
#define	MAX_VOTE_COUNT		3

// (2026-12-21) a player's camera as his cgame sends it (userinfo cg_camView, cg_view.c CG_UpdateCamView): the game
// rebuilds his view from it, so his guns shoot at the middle of his screen (g_weapon.c G_PlayerAimRay, g_aimConverge)
typedef struct camView_s
{
	qboolean known; // sent (a bot or an old client: no - his eyes are taken)
	qboolean thirdPerson; // his view with a gun in hand
	float range, vert, horz, angle, pitch; // cg_thirdPersonRange, VertOffset, HorzOffset, Angle, PitchOffset
	float aimHorz, shoulder; // cg_aimCamHorzOffset, cg_aimShoulder
	qboolean aimCamera; // g_AimingCinematicCamera: the aiming camera (over the shoulder while he aims a gun)
} camView_t;

// client data that stays across multiple respawns, but is cleared
// on each level change or team change at ClientBegin()
typedef struct clientPersistant_s
{
	clientConnected_t connected;
	usercmd_t cmd; // we would lose angles if not persistant
	qboolean localClient; // true if "ip" info key is "localhost"
	qboolean initialSpawn; // the first spawn should be at a cool location
	qboolean predictItemPickup; // based on cg_predictItems userinfo
	qboolean pmoveFixed; //
	char netname[MAX_NETNAME];
	char netname_nocolor[MAX_NETNAME];
	int netnameTime; // Last time the name was changed
	int maxHealth; // for handicapping
	camView_t camView; // (2026-12-21) his camera (userinfo cg_camView)
	int enterTime; // level.time the client entered the game
	playerTeamState_t teamState; // status in teamplay games
	qboolean teamInfo; // send team overlay updates?

	int connectTime;

	char saber1[MAX_QPATH], saber2[MAX_QPATH];

	int vote, teamvote; // 0 = none, 1 = yes, 2 = no

	char guid[33];

	bclass_t botclass;
	bclass_t nextbotclass;
	bclass_t accountclass;
	bclass_t nextaccountclass;
	int botmodelscale; // was qboolean, needs to store BOTZIZE_* integer values

	qboolean SJE_clientplugin;

	int save_score;

	int	padawantimer;
	qboolean	isapadawan;
	int			iamanadmin;
	int			bitvalue;
	char		login[1024];
	char		logout[1024];
	qboolean	plugindetect;
	qboolean	isbeingpunished;
	qboolean	adminMuted; // muted by an admin for this map (a player with no IP, a bot; the others are in the admin list, 2026-11-18)
	int			weaponVariant; // weapon variant (2026-10-31): the last one this bot/NPC had, kept over respawns (ClientSpawn clears ps)
	// the shop (2026-10-31, g_pazaak.c shop code): for this map (ClientConnect clears pers)
	int			shopInit; // the starting credits were given
	int			shopCredits;
	int			shopOwned[SHOP_OWNED_WORDS]; // bits: the weapon variants (gun looks, grenade types) the player owns
	int			shopEquip[SHOP_MAX_WEAPONS]; // per weapon number: the owned look he uses on it (0 = stock)
	int			shopStreak; // kills in a row (each within g_shopStreakTime of the last)
	int			shopStreakTime; // level.time of the last kill
} clientPersistant_t;

typedef struct renderInfo_s
{
	//In whole degrees, How far to let the different model parts yaw and pitch
	int headYawRangeLeft;
	int headYawRangeRight;
	int headPitchRangeUp;
	int headPitchRangeDown;

	int torsoYawRangeLeft;
	int torsoYawRangeRight;
	int torsoPitchRangeUp;
	int torsoPitchRangeDown;

	int legsFrame;
	int torsoFrame;

	float legsFpsMod;
	float torsoFpsMod;

	//Fields to apply to entire model set, individual model's equivalents will modify this value
	vec3_t customRGB; //Red Green Blue, 0 = don't apply
	int customAlpha; //Alpha to apply, 0 = none?

	//RF?
	int renderFlags;

	//
	vec3_t muzzlePoint;
	vec3_t muzzleDir;
	vec3_t muzzlePointOld;
	vec3_t muzzleDirOld;
	//vec3_t		muzzlePointNext;	// Muzzle point one server frame in the future!
	//vec3_t		muzzleDirNext;
	int mPCalcTime; //Last time muzzle point was calced

	//
	float lockYaw; //

	//
	vec3_t headPoint; //Where your tag_head is
	vec3_t headAngles; //where the tag_head in the torso is pointing
	vec3_t handRPoint; //where your right hand is
	vec3_t handLPoint; //where your left hand is
	vec3_t crotchPoint; //Where your crotch is
	vec3_t footRPoint; //where your right hand is
	vec3_t footLPoint; //where your left hand is
	vec3_t torsoPoint; //Where your chest is
	vec3_t torsoAngles; //Where the chest is pointing
	vec3_t eyePoint; //Where your eyes are
	vec3_t eyeAngles; //Where your eyes face
	int lookTarget; //Which ent to look at with lookAngles
	lookMode_t lookMode;
	int lookTargetClearTime; //Time to clear the lookTarget
	int lastVoiceVolume; //Last frame's voice volume
	vec3_t lastHeadAngles; //Last headAngles, NOT actual facing of head model
	vec3_t headBobAngles; //headAngle offsets
	vec3_t targetHeadBobAngles; //head bob angles will try to get to targetHeadBobAngles
	int lookingDebounceTime; //When we can stop using head looking angle behavior
	float legsYaw; //yaw angle your legs are actually rendering at

	//for tracking legitimate bolt indecies
	void* lastG2; //if it doesn't match ent->ghoul2, the bolts are considered invalid.
	int headBolt;
	int handRBolt;
	int handLBolt;
	int torsoBolt;
	int crotchBolt;
	int footRBolt;
	int footLBolt;
	int motionBolt;
	int elbowLBolt;
	int elbowRBolt;

	int boltValidityTime;
} renderInfo_t;

typedef struct
{
	int entityNum;
	int Debounce;
	int saberNum;
	int bladeNum;
} sabimpact_t;

typedef gentity_t* follower_t;

// this structure is cleared on each ClientSpawn(),
// except for 'client->pers' and 'client->sess'
struct gclient_s
{
	// ps MUST be the first element, because the server expects it
	playerState_t ps; // communicated by server to clients

	// the rest of the structure is private to game
	clientPersistant_t pers;
	clientSession_t sess;

	saberInfo_t saber[MAX_SABERS];
	void* weaponGhoul2[MAX_SABERS];

	// breakable saber staffs (ps.stats[STAT_SABER_WEAR] holds the wear)
	int saberWearTimer;			// ms until the next point of wear recovers
	int saberBreakSafeTime;		// saber damage is halved until this time after a break
	int saberWearHiltDebounce;	// one hilt hit per 500 ms

	int tossableItemDebounce;

	int fireDelay; // NPCs, as SP: ms until the shot they have begun leaves the gun (the homing rocket, bg_pmove.c PM_NPCFireDelay)

	int bodyGrabTime;
	int bodyGrabIndex;

	int pushEffectTime;

	int invulnerableTimer;

	int saberCycleQueue;
	int saberBlasterLockEnemy; // SS_BLASTER (2026-10-14): saberlock enemy before this Pmove (lock shot target)
	float aimCamBlend; // (2026-12-21) his aiming camera's blend 0..1, as his cgame's cg_aimBlend (g_weapon.c G_AimCamBlendUpdate)
	int aimCamBlendTime; // the commandTime it was last stepped at
	int saberStylesKnown; // (2026-10-15) 1 << SS_ bit per saber style this NPC / bot may use (NPC file saberStyle lines,
	// bot class); 0 = no limit. As SP ps.saberStylesKnown - checked by G_ValidSaberStyle

	int legsAnimExecute;
	int torsoAnimExecute;
	qboolean legsLastFlip;
	qboolean torsoLastFlip;

	int shotsBlocked;

	qboolean readyToExit; // wishes to leave the intermission

	qboolean noclip;

	int lastCmdTime; // level.time of last usercmd_t, for EF_CONNECTION
	// we can't just use pers.lastCommand.time, because
	// of the g_sycronousclients case
	int buttons;
	int oldbuttons;
	int latched_buttons;

	vec3_t oldOrigin;

	// sum up damage over an entire frame, so
	// shotgun blasts give a single big kick
	int damage_armor; // damage absorbed by armor
	int damage_blood; // damage taken out of health
	int damage_knockback; // impact damage
	vec3_t damage_from; // origin for vector calculation
	qboolean damage_fromWorld; // if true, don't use the damage_from vector

	int damageBoxHandle_Head; //entity number of head damage box
	int damageBoxHandle_RLeg; //entity number of right leg damage box
	int damageBoxHandle_LLeg; //entity number of left leg damage box

	int accurateCount; // for "impressive" reward sound

	int accuracy_shots; // total number of shots
	int accuracy_hits; // total number of hits

	//
	int lastkilled_client; // last client that this client killed
	int lasthurt_client; // last client that damaged this client
	int lasthurt_mod; // type of damage the client did
	int lasthurt_location; // Where the client was hit.

	// timers
	int respawnTime; // can respawn when time > this, force after g_forcerespwan
	int inactivityTime; // kick players when time > this
	qboolean inactivityWarning; // qtrue if the five seoond warning has been given
	int rewardTime; // clear the EF_AWARD_IMPRESSIVE, etc when time > this

	int airOutTime;

	int lastKillTime; // for multiple kill rewards

	qboolean fireHeld; // used for hook

	qboolean stunHeld;

	gentity_t* hook; // grapple hook if out
	gentity_t* stun; // grapple hook if out

	int switchTeamTime; // time the player switched teams

	int switchDuelTeamTime; // time the player switched duel teams

	int switchClassTime; // class changed debounce timer

	// timeResidual is used to handle events that happen every second
	// like health / armor countdowns and regeneration
	int timeResidual;

	qboolean noHead;
	// Facial Expression Timers

	float facial_blink; // time before next blink. If a minus value, we are in blink mode
	float facial_timer; // time before next alert, frown or smile. If a minus value, we are in anim mode
	int facial_anim; // anim to show in anim mode

	char* areabits;

	int g2LastSurfaceHit; //index of surface hit during the most recent ghoul2 collision performed on this client.
	int g2LastSurfaceTime; //time when the surface index was set (to make sure it's up to date)
	int g2LastSurfaceModel;

	int corrTime;

	vec3_t lastHeadAngles;
	int lookTime;

	movetype_t moveType;

	int brokenLimbs;

	qboolean noCorpse; //don't leave a corpse on respawn this time.
	int droidVanishTime; // a dead small droid is hidden at this time (G_DroidVanishThink), 0 = not
	// wampa / rancor player or bot holding someone (G_MonsterPlayerThink, NPC_AI_Wampa.c)
	int monsterHold; // 0 = nobody, 1 = in its hand, 2 = in the rancor's mouth
	int monsterVictim;
	int monsterTarget;
	int monsterDmgTime;
	int monsterDmg2Time;
	int monsterGrabTime;
	int monsterDropTime;
	int monsterClearTime;
	int monsterSniffDone;
	int monsterLastHealth;
	int monsterBotTime;
	qboolean monsterSniffed;
	int heldAttackTime; // held by a wampa / rancor player: his saber slash at it lands at this time
	int heldAttackDebounce; // and his next slash may start at this time
	int monsterBites; // a rancor bot's bites on the one in its hand (it eats him after a bite or two)

	int jetPackTime;

	qboolean jetPackOn;
	int jetPackToggleTime;
	int jetPackDebRecharge;
	int jetPackDebReduce;

	qboolean flamethrowerOn;

	qboolean IsSprinting;

	qboolean cloak_is_charging;

	int sprintkDebRecharge;
	int sprintDebReduce;

	int cloakToggleTime;
	int cloakDebRecharge;
	int cloakDebReduce;

	int saberStoredIndex;
	//stores saberEntityNum from playerstate for when it's set to 0 (indicating saber was knocked out of the air)

	int saberKnockedTime; //if saber gets knocked away, can't pull it back until this value is < level.time

	vec3_t olderSaberBase; //Set before lastSaberBase_Always, to whatever lastSaberBase_Always was previously
	qboolean olderIsValid; //is it valid?

	vec3_t lastSaberDir_Always; //every getboltmatrix, set to saber dir
	vec3_t lastSaberBase_Always; //every getboltmatrix, set to saber base
	int lastSaberStorageTime;
	//server time that the above two values were updated (for making sure they aren't out of date)

	int dashBoostTime; // ps.dashstartTime of the dash that already got its speed boost (one boost per dash, as SP)

	qboolean hasCurrentPosition; //are lastSaberTip and lastSaberBase valid?

	int dangerTime; // level.time when last attack occured

	int idleTime; //keep track of when to play an idle anim on the client.

	int idleHealth; //stop idling if health decreases
	vec3_t idleViewAngles; //stop idling if viewangles change

	int forcePowerSoundDebounce; //if > level.time, don't do certain sound events again (drain sound, absorb sound, etc)

	char modelname[MAX_QPATH];

	qboolean fjDidJump;

	qboolean ikStatus;

	int throwingIndex;
	int beingThrown;
	int doingThrow;

	float hiddenDist; //How close ents have to be to pick you up as an enemy
	vec3_t hiddenDir; //Normalized direction in which NPCs can't see you (you are hidden)

	renderInfo_t renderInfo;

	//mostly NPC stuff:
	npcteam_t playerTeam;
	npcteam_t enemyTeam;
	char* squadname;
	gentity_t* team_leader;
	gentity_t* leader;
	gentity_t* follower;
	gentity_t* formationGoal;
	int nextFormGoal;
	class_t NPC_class;
	bclass_t nextbotclass;
	bclass_t botclass;

	vec3_t pushVec;
	int pushVecTime;

	int siegeClass;
	int holdingObjectiveItem;

	//time values for when being healed/supplied by supplier class
	int isMedHealed;
	int isMedSupplied;

	//seperate debounce time for refilling someone's ammo as a supplier
	int medSupplyDebounce;

	//used in conjunction with ps.hackingTime
	int isHacking;
	vec3_t hackingAngles;

	//debounce time for sending extended siege data to certain classes
	int siegeEDataSend;

	int ewebIndex; //index of e-web gun if spawned
	int ewebTime; //e-web use debounce
	int ewebHealth; //health of e-web (to keep track between deployments)

	int inSpaceIndex; //ent index of space trigger if inside one
	int inSpaceSuffocation; //suffocation timer

	int tempSpectate; //time to force spectator mode

	//keep track of last person kicked and the time so we don't hit multiple times per kick
	int jediKickIndex;
	int jediKickTime;

	//special moves (designed for kyle boss npc, but useable by players in mp)
	int grappleIndex;
	int grappleState;

	int solidHack;

	int noLightningTime;

	unsigned mGameFlags;

	//fallen duelist
	qboolean iAmALoser;

	int lastGenCmd;
	int lastGenCmdTime;
	vec3_t prevviewangle;
	int prevviewtime;

	//the saberNum of the last enemy blade that you hit.
	int lastSaberCollided;
	//the bladeNum of the last enemy blade that you hit.
	int lastBladeCollided;

	sabimpact_t sabimpact[MAX_SABERS][MAX_BLADES];
	qboolean saberCollisions; // a script's SET_SABERCOLLISIONS: his blade sparks on others in a cutscene (w_saber.c, 2026-12-22)

	//racc - used to debounce saber projectile blocks.
	int DodgeDebounce;
	int ManualDodgeDebounce;
	int MishapDebounce;
	int viewLockTime;
	int otherKillerMOD;
	int otherKillerVehWeapon;
	int otherKillerWeaponType;
	int savedHP;
	int savedArmor;
	int chatDebounceTime;
	qboolean skillUpdated;
	int skillDebounce;
	int skillLevel[NUM_SKILLS];
	int flameTime;
	qboolean flamed; //When a jedi gets flamethrowed
	qboolean flameThrowed;
	gentity_t* remote;
	qboolean leftPistol;

	//dismember tracker
	qboolean dismembered;
	char dismemberProbLegs; // probability of the legs being dismembered (located in NPC.cfg, 0 = never, 100 = always)
	char dismemberProbHead; // probability of the head being dismembered (located in NPC.cfg, 0 = never, 100 = always)
	char dismemberProbArms; // probability of the arms being dismembered (located in NPC.cfg, 0 = never, 100 = always)
	char dismemberProbHands; // probability of the hands being dismembered (located in NPC.cfg, 0 = never, 100 = always)
	char dismemberProbWaist; // probability of the waist being dismembered (located in NPC.cfg, 0 = never, 100 = always)

	struct force
	{
		int regenDebounce;
		int drainDebounce;
		int lightningDebounce;
	} force;

	int hookDebounceTime;
	qboolean hookhasbeenfired;
	gentity_t* owner;
	int poisonDamage; // Amount of poison damage to be given
	int poisonTime; // When to apply poison damage

	int stunDebounceTime;
	qboolean stunhasbeenfired;

	int stunDamage; // Amount of stun damage to be given
	int stunTime; // When to apply stun damage
	int stunEventTime; // the last EV_STUNNED sent for this client (force lightning sends at most one a second)

	int forcePowersForced; // (2026-12-22) as SP: force powers a script makes him use (WP_CheckForcedPowers)
	signed char forced_forwardmove;
	signed char forced_rightmove;

	int AmputateDamage; // Amount of damage to be given
	int AmputateTime; // When to apply damage

#define MAX_FOLLOWERS 64

	gentity_t* playerLeader;

	follower_t plFollower[MAX_FOLLOWERS];
	int numPlFollowers;

	char botSoundDir[MAX_QPATH];

	int frozenTime;

	int MassiveBounceAnimTime;
	gentity_t* ManualBlockStaggerDefender;
	int StaggerAnimTime;
	int cloneFired;
	int BoltsFired;
	int Dash_Count;
	int Dash_BOT_Count;

	int VaderBreathTime;

	int			sphereshieldToggleTime;
	int			overloadToggleTime;
	int respawnPending;   // time when the client should retry spawning
	int botLastStyleSwitch;
	int painCooldownTime;
	qboolean IsAiming;

	// Tracks which entities have been hit in the current saber swing
	int	saberHitEntityBitMask;
	int	saberLastAttackSequence;

	int SaberSmashStartTime;
	int SaberSmashLastStartTime;
	int Smash_Count;

	// BOT_SABER_PENDING_MASK / BOT_PENDING_STAND_ANIM. Kept out of ps.userInt1, whose bits are the LOCK_* view/move
	// locks (any bit there also zeroes ps.speed), so a pending bot action no longer freezes the bot.
	int botPendingFlags;

	// models that can't jump (BG_AnimSetCantJump / BG_ClassCantJump): the jump key plays a taunt, at most every
	// NOJUMP_TAUNT_COOLDOWN ms (G_NoJumpTaunt)
	int noJumpTauntTime;
	qboolean noJumpTauntHeld;
	qboolean noCrouchTauntHeld; // models that can't crouch (BG_AnimSetCantCrouch): the crouch key plays the same taunt

	// the SJE SP force powers ported to MP (w_force.c, 2026-10-12)
	int graspEntityNum;			// FP_GRASP: who we hold + 1 (0 = nobody; the client struct is zeroed on spawn)
	int graspStartTime;
	float graspLiftZ;			// level 2: the height he is lifted to
	int gripTargetSpawn;		// DH 2026-12-04: Force Grip's target, one with a client: its PERS_SPAWN_COUNT + 1 when he took it (0: a part)
	int graspTargetSpawn;		// ... the same for Force Grasp
	int scriptLoopSound;		// a player's loop sound from a script (SET_LOOPSOUND), G_SetClientSound
	int repulseChargeStart;		// FP_REPULSE: when the charge began (0 = not charging)
	int repulseBlastTime;		// FP_REPULSE: when the released charge blasts (the throw frame of the anim), 0 = none
	int repulseBlastCharge;		// FP_REPULSE: the charge time of that blast (its strength)
	int repulseRelightTime;		// FP_REPULSE: when the saber comes back on after the throw, 0 = none
	int repulseHoverEnd;		// FP_REPULSE: released, he floats on until this time (a moment after the blast), 0 = no
	int repulseSaberHolster;	// FP_REPULSE: saberHolstered before the charge put it out, -1 = it was not on
	int deadlySightNextTick;	// FP_DEADLYSIGHT: next damage tick

	qboolean ruleGodMode;		// FL_GODMODE is on only by a rule (typing = chat protection, spawn protection); g_active.c takes it back

	// Missions: he looks through another entity and steers it (ps.viewEntity, the script command SET_VIEWENTITY; g_active.c)
	usercmd_t viewEntityCmd;	// his keys and mouse of this move: they are the entity's, he himself stands still
	vec3_t viewEntityAngles;	// where he looked when it began: his body keeps that, and he looks there again afterwards
	int viewEntityKeysHeld;		// the key he left it with is still down (1 jump, 2 block, 4 use): it does nothing until he lets go
	qboolean viewEntityGhost; // (2026-12-17) his body stands there walk-through and cloaked while he steers an NPC (g_active.c G_ViewEntityGhostStart)
	qboolean viewEntityGhostCloak; // ... and the cloak is ours (he was not cloaked himself)

	// g_missionSPFall: a fall hurts as in SP (bg_pmove.c PM_SPFallDamage)
	int spFallDamage;			// what the landing of this move costs by SP's rule; ClientEvents deals it in place of MP's own
	qboolean triggerPushed;		// a push trigger threw him (SP: PMF_TRIGGER_PUSHED): the landing after it costs nothing
	float spJumpZStart;			// SP's ps.jumpZStart: the height his fall counts from (bg_pmove.c PM_SPJumpZStart); 0 on the ground

	// the MD weapon / force wheel (its state comes in his moves, bg_misc.c BG_MDWheel_UserCmd; g_active.c G_MDWheel_Move)
	qboolean mdWheelOpen;		// open in his last move
	int mdWheelPitch;			// his view's pitch (short units) before it opened: it goes back there when the wheel closes
	int mdWheelLastPitch;		// his last move's pitch
	char mdForceLevelsSent[NUM_FORCE_POWERS + 1];	// his force levels as his wheel was told last ("mdfplv", g_active.c)

	// a script switched his weapon (g_ICARUScb.c G_ScriptWeaponSwitch): his cgame is told ("mdweapon"), and until his
	// moves carry that weapon (at most SCRIPT_WEAPON_TIME) they are taken as if they did (g_active.c)
	int scriptWeapon;
	int scriptWeaponTime;
	// Missions, the story's gear: a script's SET_WEAPON WP_NONE left his hands empty, as SP's (he keeps his weapons,
	// holds his fists and can't strike) until he takes up a weapon or a script gives him one (g_active.c)
	qboolean missionHandsEmpty;
};

//animations
typedef struct
{
#endif
	char filename[MAX_QPATH];
	animation_t animations[MAX_ANIMATIONS];
	animevent_t torsoAnimEvents[MAX_ANIM_EVENTS];
	animevent_t legsAnimEvents[MAX_ANIM_EVENTS];
#ifdef SP_GAME
	int torsoAnimEventCount;
	int legsAnimEventCount;

	void sg_export(
		ojk::SavedGameHelper& saved_game) const
	{
		saved_game.write<int8_t>(filename);
		saved_game.write<>(animations);
		saved_game.write<>(torsoAnimEvents);
		saved_game.write<>(legsAnimEvents);
		saved_game.write<int32_t>(torsoAnimEventCount);
		saved_game.write<int32_t>(legsAnimEventCount);
		saved_game.skip(2);
	}

	void sg_import(
		ojk::SavedGameHelper& saved_game)
	{
		saved_game.read<int8_t>(filename);
		saved_game.read<>(animations);
		saved_game.read<>(torsoAnimEvents);
		saved_game.read<>(legsAnimEvents);
		saved_game.read<int32_t>(torsoAnimEventCount);
		saved_game.read<int32_t>(legsAnimEventCount);
		saved_game.skip(2);
	}
}; // animFileSet_t

static_assert(MAX_ANIM_EVENTS <= 0x7fffffff, "event counters in animFileSet_t are int");
static_assert(MAX_ANIMATIONS <= 65536, "legsAnim/torsoAnim are networked with 16 bits - see code/qcommon/msg.cpp");
static_assert(SABER_ANIM_GROUP_SIZE == 77, "G_ParseAnimationFile assumes a saber anim group stride of 77");

extern stringID_table_t animTable[MAX_ANIMATIONS + 1];
qboolean G_AnimSetHasOwnVersion(const gentity_t* ent, int anim); // bg_pmove.cpp: the model group's own version, not the base (SJE)
#else
	unsigned char torsoAnimEventCount;
	unsigned char legsAnimEventCount;
} animFileSet_t;
#endif

//Interest points

#define MAX_INTEREST_POINTS		64

#ifdef SP_GAME
using interestPoint_t = struct
{
	vec3_t origin;
	char* target;
};
#else
typedef struct
{
	vec3_t origin;
	char* target;
} interestPoint_t;
#endif

//Combat points

#define MAX_COMBAT_POINTS		512

#ifdef SP_GAME
using combatPoint_t = struct
{
#else
typedef struct
{
#endif
	vec3_t origin;
	int flags;
	//	char		*NPC_targetname;
	//	team_t		team;
	qboolean occupied;
	int waypoint;
	int dangerTime;
#ifdef SP_GAME
};
#else
} combatPoint_t;
#endif

// Alert events

#define	MAX_ALERT_EVENTS	128

#ifdef SP_GAME
enum alertEventType_e
{
	AET_SIGHT,
	AET_SOUND,
};

enum alertEventLevel_e
{
#else
typedef enum
{
	AET_SIGHT,
	AET_SOUND,
} alertEventType_e;

typedef enum
{
#endif
	AEL_MINOR,
	//Enemy responds to the sound, but only by looking
	AEL_SUSPICIOUS,
	//Enemy looks at the sound, and will also investigate it
	AEL_DISCOVERED,
	//Enemy knows the player is around, and will actively hunt
	AEL_DANGER,
	//Enemy should try to find cover
	AEL_DANGER_GREAT,
	//Enemy should run like hell!
#ifdef SP_GAME
};

// !!!!!!!!! LOADSAVE-affecting struct !!!!!!!!!!
class alertEvent_t
{
public:
#else
} alertEventLevel_e;

typedef struct alertEvent_s
{
#endif
	vec3_t position; //Where the event is located
	float radius; //Consideration radius
	alertEventLevel_e level; //Priority level of the event
	alertEventType_e type; //Event type (sound,sight)
	gentity_t* owner; //Who made the sound
	float light; //ambient light level at point
	float addLight; //additional light- makes it more noticable, even in darkness
	int ID;
	//unique... if get a ridiculous number, this will repeat, but should not be a problem as it's just comparing it to your lastAlertID
	int timestamp; //when it was created
	qboolean onGround; //alert is on the ground (only used for sounds)

#ifdef SP_GAME
	void sg_export(
		ojk::SavedGameHelper& saved_game) const
	{
		saved_game.write<float>(position);
		saved_game.write<float>(radius);
		saved_game.write<int32_t>(level);
		saved_game.write<int32_t>(type);
		saved_game.write<int32_t>(owner);
		saved_game.write<float>(light);
		saved_game.write<float>(addLight);
		saved_game.write<int32_t>(ID);
		saved_game.write<int32_t>(timestamp);
		saved_game.write<int32_t>(onGround);
	}

	void sg_import(
		ojk::SavedGameHelper& saved_game)
	{
		saved_game.read<float>(position);
		saved_game.read<float>(radius);
		saved_game.read<int32_t>(level);
		saved_game.read<int32_t>(type);
		saved_game.read<int32_t>(owner);
		saved_game.read<float>(light);
		saved_game.read<float>(addLight);
		saved_game.read<int32_t>(ID);
		saved_game.read<int32_t>(timestamp);
		saved_game.read<int32_t>(onGround);
	}
}; // alertEvent_t

//
// this structure is cleared as each map is entered
//

#define	MAX_SPAWN_VARS			64
#define	MAX_SPAWN_VARS_CHARS	2048

using waypointData_t = struct
{
#else
} alertEvent_t;

//
// this structure is cleared as each map is entered
//
typedef struct waypointData_s
{
#endif
	char targetname[MAX_QPATH];
	char target[MAX_QPATH];
	char target2[MAX_QPATH];
	char target3[MAX_QPATH];
	char target4[MAX_QPATH];
#ifndef SP_GAME
	char targetJump[MAX_QPATH]; // (missions, 2026-12-22)
#endif
	int nodeID;
#ifdef SP_GAME
};

#define	WF_RAINING		0x00000001	// raining
#define	WF_SNOWING		0x00000002	// snowing
#define	WF_PUFFING		0x00000004	// puffing something

// !!!!!!!!!! LOADSAVE-affecting structure !!!!!!!!!!
class level_locals_t
{
public:
	gclient_t* clients; // [maxclients]
#else
} waypointData_t;

typedef struct
{
	char message[MAX_SPAWN_VARS_CHARS];
	int count;
	int cs_index;
	vec3_t origin;
} locationData_t;

// Missions, g_missionStoryGear 1: a player's gear (weapons, items, force powers, style) between his death and respawn
typedef struct
{
	qboolean spawned; // he came into this map's game (saved / given back from then on)
	qboolean saved;   // what follows is his, kept at his respawn
	qboolean locked;  // FL_LOCK_PLAYER_WEAPONS
	qboolean handsEmpty; // gclient_t missionHandsEmpty
	int weapons, weapons2, weapon, items, item, known, saberAnimLevel;
	int ammo[AMMO_MAX];
	int levels[NUM_FORCE_POWERS];
} missionStoryGear_t;

typedef struct level_locals_s
{
	struct gclient_s* clients; // [maxclients]

	struct gentity_s* gentities;
	int gentitySize;
	int num_entities; // current number, <= MAX_GENTITIES

	int warmupTime; // restart match at this time

	fileHandle_t logFile;
#endif

	// store latched cvars here that we want to get at often
	int maxclients;

	int framenum;
	int time; // in msec
	int previousTime; // so movers can back up when blocked

	int startTime; // level.time the map was started

#ifdef SP_GAME
	int globalTime; // global time at level initialization

	char mapname[MAX_QPATH]; // the server name (base1, etc)

	qboolean locationLinked; // target_locations get linked
	gentity_t* locationHead; // head of the location list
#else
	int teamScores[TEAM_NUM_TEAMS];
	int lastTeamLocationTime; // last time of client team location update

	qboolean newSession; // don't use any old session data, because
	// we changed gametype

	qboolean restarted; // waiting for a map_restart to fire

	int numConnectedClients;
	int numNonSpectatorClients; // includes connecting clients
	int numPlayingClients; // connected, non-spectators
	int sortedClients[MAX_CLIENTS]; // sorted by score
	int follow1, follow2; // clientNums for auto-follow spectators

	int snd_fry; // sound index for standing in lava

	int snd_hack; //hacking loop sound
	int snd_medHealed; //being healed by supply class
	int snd_medSupplied; //being supplied by supply class

	// voting state
	char voteString[MAX_STRING_CHARS];
	char voteStringClean[MAX_STRING_CHARS];
	char voteDisplayString[MAX_STRING_CHARS];
	int voteTime; // level.time vote was called
	int voteExecuteTime; // time the vote is executed
	int voteExecuteDelay; // set per-vote
	int voteYes;
	int voteNo;
	int numVotingClients; // set by CalculateRanks

	qboolean votingGametype;
	int votingGametypeTo;

	// team voting state
	char teamVoteString[2][MAX_STRING_CHARS];
	char teamVoteStringClean[2][MAX_STRING_CHARS];
	char teamVoteDisplayString[2][MAX_STRING_CHARS];
	int teamVoteTime[2]; // level.time vote was called
	int teamVoteExecuteTime[2]; // time the vote is executed
	int teamVoteYes[2];
	int teamVoteNo[2];
	int numteamVotingClients[2]; // set by CalculateRanks

	// spawn variables
	qboolean spawning; // the G_Spawn*() functions are valid
	int numSpawnVars;
	char* spawnVars[MAX_SPAWN_VARS][2]; // key / value pairs
	int numSpawnVarChars;
	char spawnVarChars[MAX_SPAWN_VARS_CHARS];

	// intermission state
	int intermissionQueued; // intermission was qualified, but
	// wait INTERMISSION_DELAY_TIME before
	// actually going there so the last
	// frag can be watched.  Disable future
	// kills during this delay
	int intermissiontime; // time the intermission was started
	char* changemap;
	qboolean readyToExit; // at least one client wants to exit
	int exitTime;
	vec3_t intermission_origin; // also used for spectator spawns
	vec3_t intermission_angle;

	int bodyQueIndex; // dead bodies
	gentity_t* bodyQue[BODY_QUEUE_SIZE];
	int portalSequence;
#endif

	alertEvent_t alertEvents[MAX_ALERT_EVENTS];
	int numAlertEvents;
	int curAlertID;

	AIGroupInfo_t groups[MAX_FRAME_GROUPS];

#ifdef SP_GAME
	animFileSet_t knownAnimFileSets[MAX_ANIM_FILES];
	int numKnownAnimFileSets;

	int worldFlags;

	int dmState; //actually, we do want save/load the dynamic music state
	// =====================================
	//
	// NOTE!!!!!!   The only things beyond this point in the structure should be the ones you do NOT wish to be
	//					affected by loading saved-games. Since loading a game first starts the map and then loads
	//					over things like entities etc then these fields are usually the ones setup by the map loader.
	//					If they ever get modified in-game let me know and I'll include them in the save. -Ste
	//
#define LEVEL_LOCALS_T_SAVESTOP logFile	// name of whichever field is next below this in the source

	fileHandle_t logFile;
#endif

	//Interest points- squadmates automatically look at these if standing around and close to them
	interestPoint_t interestPoints[MAX_INTEREST_POINTS];
	int numInterestPoints;

	//Combat points- NPCs in b_state BS_COMBAT_POINT will find their closest empty combat_point
	combatPoint_t combatPoints[MAX_COMBAT_POINTS];
	int numCombatPoints;
#ifdef SP_GAME
	char spawntarget[MAX_QPATH]; // the targetname of the spawnpoint you want the player to start at

	int dmDebounceTime;
	int dmBeatTime;
#endif

	//rwwRMG - added:
	int mNumBSPInstances;
	int mBSPInstanceDepth;
	vec3_t mOriginAdjust;
	float mRotationAdjust;
	char* mTargetAdjust;

#ifdef SP_GAME
	qboolean hasBspInstances;
	int num_entities; // current number, <= MAX_GENTITIES

	void sg_export(
		ojk::SavedGameHelper& saved_game) const
	{
		saved_game.write<int32_t>(clients);
		saved_game.write<int32_t>(maxclients);
		saved_game.write<int32_t>(framenum);
		saved_game.write<int32_t>(time);
		saved_game.write<int32_t>(previousTime);
		saved_game.write<int32_t>(globalTime);
		saved_game.write<int8_t>(mapname);
		saved_game.write<int32_t>(locationLinked);
		saved_game.write<int32_t>(locationHead);
		saved_game.write<>(alertEvents);
		saved_game.write<int32_t>(numAlertEvents);
		saved_game.write<int32_t>(curAlertID);
		saved_game.write<>(groups);
		saved_game.write<>(knownAnimFileSets);
		saved_game.write<int32_t>(numKnownAnimFileSets);
		saved_game.write<int32_t>(worldFlags);
		saved_game.write<int32_t>(dmState);
		saved_game.write<int32_t>(num_entities);
	}

	void sg_import(
		ojk::SavedGameHelper& saved_game)
	{
		saved_game.read<int32_t>(clients);
		saved_game.read<int32_t>(maxclients);
		saved_game.read<int32_t>(framenum);
		saved_game.read<int32_t>(time);
		saved_game.read<int32_t>(previousTime);
		saved_game.read<int32_t>(globalTime);
		saved_game.read<int8_t>(mapname);
		saved_game.read<int32_t>(locationLinked);
		saved_game.read<int32_t>(locationHead);
		saved_game.read<>(alertEvents);
		saved_game.read<int32_t>(numAlertEvents);
		saved_game.read<int32_t>(curAlertID);
		saved_game.read<>(groups);
		saved_game.read<>(knownAnimFileSets);
		saved_game.read<int32_t>(numKnownAnimFileSets);
		saved_game.read<int32_t>(worldFlags);
		saved_game.read<int32_t>(dmState);
		saved_game.read<int32_t>(num_entities);
	}
}; // level_locals_t

extern level_locals_t level;
extern game_export_t globals;

extern cvar_t* g_gravity;
extern cvar_t* g_speed;
extern cvar_t* g_cheats;
extern cvar_t* g_developer;
extern cvar_t* g_knockback;
extern cvar_t* g_inactivity;
extern cvar_t* g_debugMove;
extern cvar_t* g_subtitles;
extern cvar_t* g_removeDoors;
extern cvar_t* g_vehAutoAimLead;

extern cvar_t* g_ICARUSDebug;

extern cvar_t* g_npcdebug;
extern cvar_t* g_npc_is_smart_range;
extern cvar_t* g_squadTactics;
extern cvar_t* g_saberTargetLock;
extern int g_saberTargetLockEnt; // g_active.cpp: the enemy the block target lock holds (ENTITYNUM_NONE when none), for the crosshair marker
extern cvar_t* g_vehicleTargetLock;
extern int g_vehicleTargetLockEnt; // g_active.cpp: the enemy the vehicle target lock holds (ENTITYNUM_NONE when none), for the crosshair marker
extern cvar_t* g_gunTargetLock;
extern int g_gunTargetLockEnt; // g_active.cpp: the enemy the gun target lock holds (ENTITYNUM_NONE when none), for the crosshair marker
extern cvar_t* g_obstacleClimb; // NPC_move.cpp
extern cvar_t* g_squadAdvancers;
extern cvar_t* g_squadDebug;
extern cvar_t* g_squadCommandCooldown;
extern cvar_t* g_squadWoundedHealth;

extern cvar_t* g_allowBunnyhopping;
extern gentity_t* player;
//
// g_spawn.c
//
qboolean G_SpawnField(unsigned int uiField, char** ppKey, char** ppValue);
#else
	char mTeamFilter[MAX_QPATH];

	struct
	{
		fileHandle_t log;
	} security;

	struct
	{
		int num;
		char* infos[MAX_BOTS];
	} bots;

	struct
	{
		int num;
		char* infos[MAX_ARENAS];
	} arenas;

	struct
	{
		int num;
		qboolean linked;
		locationData_t data[MAX_LOCATIONS];
	} locations;

	gametype_t gametype;

	// current map name without the path from maps folder
	char sjemapname[128];

	// fix for vjun3 map. It crashs clients in MP because of the npc skin limit (16). It will not load the protocol_imp npc
	qboolean is_vjun3_map;
	qboolean is_t3_rift_map;
	qboolean is_t3_hevil_map;
	qboolean is_t1_fatal_map;
	qboolean is_t1_danger_map;
	qboolean is_t1_rail_map;
	qboolean is_t1_sour_map;
	qboolean is_t2_rouge_map;
	qboolean is_t2_trip_map;
	qboolean is_t3_byss_map;

	// tests if it is a sp map in loading time
	qboolean sp_map;
	qboolean is_outcast_map; // a Jedi Outcast map, SP or MP (G_IsOutcastMap; was two lists with is_outcast_mp_map, 2026-12-12)
	qboolean laGogglesMap; // a mission on a Jedi Outcast map: the binoculars are the light amp goggles (item 750)
	int missionKyleState; // 1: the SOLO player plays Kyle on this map, -1: not, 0: not decided yet (g_client.c G_PlayerModelString)
	int missionKyleClient; // ... and who he is
	char missionKyleModel[MAX_QPATH]; // ... Kyle's look, "folder" or "folder/skin"
	qboolean is_duel_mp_map;
	qboolean is_no_Dlight_map;
	qboolean NoCubeMapping_Maps;

	// used by Entity System to save and load spawnstring of entities
	char* sje_spawn_strings[ENTITYNUM_MAX_NORMAL][128];

	// amount of keys and values stored in this entity
	int sje_spawn_strings_values_count[ENTITYNUM_MAX_NORMAL];

	char mapname[MAX_QPATH];
	char rawmapname[MAX_QPATH];

	int numDeathmatchSpawns;

	// Missions: target_gravity_change GLOBAL (JO doom_shields) sets the gravity for the rest of this map only
	qboolean missionGravitySet;
	float missionGravity;

	// Missions: a script's SET_VADERBREATH / SET_VADERDAMAGEDBREATH (SP: the cvars cg_setVaderBreath / cg_setVaderBreathdamaged,
	// cleared with every map) - g_active.c G_ScriptVaderBreath
	qboolean scriptVaderBreath;
	qboolean scriptVaderBreathDamaged;

	// Missions: a script's SET_MORELIGHT_PLAYER: the players are never quite dark on this map (g_active.c ClientEndFrame)
	qboolean scriptPlayerLight;

	// Missions: the mind trick level this map's scripts gave the player (SET_FORCE_MINDTRICK_LEVEL); every player has at
	// least this, on top of what he picked (g_ICARUScb.c G_MissionGiveMindTrick)
	int missionMindTrick;

	// Missions, g_missionStoryGear 1 (g_ICARUScb.c G_MissionStoryGearSpawn): the force power levels this map's scripts
	// set for the player (a bit per power in missionStoryForceSet), and each player's weapons and force powers as he had
	// them before his respawn, given back to him
	int missionStoryForceSet;
	int missionStoryForce[NUM_FORCE_POWERS];
	missionStoryGear_t missionStoryGear[MAX_CLIENTS];
	qboolean missionStoryLocked; // the scripts locked the players' weapons (SET_LOCK_PLAYER_WEAPONS): who spawns now is too
} level_locals_t;

qboolean sje_is_ally(const gentity_t* ent, const gentity_t* other);
int sje_number_of_allies(const gentity_t* ent);
#endif
//
// g_spawn.c
//
qboolean G_SpawnString(const char* key, const char* defaultString, char** out);
// spawn string returns a temporary reference, you must CopyString() if you want to keep it
qboolean G_SpawnFloat(const char* key, const char* defaultString, float* out);
qboolean G_SpawnInt(const char* key, const char* defaultString, int* out);
qboolean G_SpawnVector(const char* key, const char* defaultString, float* out);
#ifdef SP_GAME
qboolean G_SpawnVector4(const char* key, const char* defaultString, float* out);
qboolean G_SpawnAngleHack(const char* key, const char* defaultString, float* out);
void G_SpawnEntitiesFromString(const char* entity_string);
void AnimateStun(gentity_t* self, gentity_t* inflictor);
void G_DebugBBox(const vec3_t origin, const vec3_t mins, const vec3_t maxs, int time, int color);

//
// g_cmds.c
//
void Cmd_Score_f(const gentity_t* ent);
#else
qboolean G_SpawnBoolean(const char* key, const char* defaultString, qboolean* out);
void G_SpawnEntitiesFromString(qboolean inSubBSP);
char* G_NewString(const char* string);

//
// g_cmds.c
//
void Cmd_Score_f(const gentity_t* ent);
void StopFollowing(gentity_t* ent);
void BroadcastTeamChange(gclient_t* client, int old_team);
void SetTeam(gentity_t* ent, const char* s);
void Cmd_FollowCycle_f(gentity_t* ent, int dir);
void Cmd_SaberAttackCycle_f(gentity_t* ent);
int G_ItemUsable(const playerState_t* ps, int forcedUse);
void Cmd_ToggleSaber_f(gentity_t* ent);
void Cmd_EngageDuel_f(gentity_t* ent);

//
// g_items.c
//
void ItemUse_Binoculars(const gentity_t* ent);
void ItemUse_Shield(gentity_t* ent);
void ItemUse_Sentry(gentity_t* ent);
void ItemUse_Sentry2(gentity_t* ent);

void Jetpack_Off(const gentity_t* ent);
void Jetpack_On(gentity_t* ent);
void ItemUse_Jetpack(gentity_t* ent);
void ItemUse_UseCloak(gentity_t* ent);
void ItemUse_UseSphereshield(gentity_t* ent);
void ItemUse_UseDisp(gentity_t* ent, int type);
void ItemUse_UseEWeb(gentity_t* ent);
void G_PrecacheDispensers(void);
void G_LoadDispensers(void);
void ItemUse_FlameThrower(const gentity_t* ent);

void ItemUse_Seeker(gentity_t* ent);
void ItemUse_MedPack(gentity_t* ent);
void ItemUse_MedPack_Big(gentity_t* ent);

void ItemUse_Decca(gentity_t* ent);
void ItemUse_Swoop(gentity_t* ent);

void ItemUse_ATST(gentity_t* ent);
void ItemUse_Rancor(gentity_t* ent);

void G_CheckTeamItems(void);
#endif

//
// g_items.c
//
void G_RunItem(gentity_t* ent);
void RespawnItem(gentity_t* ent);
#ifdef SP_GAME
gentity_t* Drop_Item(gentity_t* ent, gitem_t* item, float angle, qboolean copytarget);
#else
void ResetItem(gentity_t* ent);

gentity_t* Drop_Item(gentity_t* ent, gitem_t* item, float angle);
gentity_t* LaunchItem(gitem_t* item, vec3_t origin, vec3_t velocity);
#endif
void G_SpawnItem(gentity_t* ent, gitem_t* item);
void FinishSpawningItem(gentity_t* ent);
void Add_Ammo(const gentity_t* ent, int weapon, int count);
void Touch_Item(gentity_t* ent, gentity_t* other, trace_t* trace);

#ifdef SP_GAME
void clear_registered_items();
void RegisterItem(const gitem_t* item);
void SaveRegisteredItems();

//
// g_utils.c
//
int G_ModelIndex(const char* name);
int G_SoundIndex(const char* name);
int G_IconIndex(const char* name);
/*
Ghoul2 Insert Start
*/
int G_SkinIndex(const char* name);
void G_SetBoltSurfaceRemoval(int entNum, int modelIndex, int boltIndex, int surfaceIndex = -1, float duration = 5000);
/*
Ghoul2 Insert End
*/

int G_EffectIndex(const char* name);
void G_PlayEffect(const char* name, const vec3_t origin);
void G_PlayEffect(const char* name, int clientNum);
void G_PlayEffect(const char* name, const vec3_t origin, const vec3_t fwd);
void G_PlayEffect(const char* name, const vec3_t origin, const vec3_t axis[3]);
void G_PlayEffect(int fx_id, const vec3_t origin);
void G_PlayEffect(int fx_id, const vec3_t origin, const vec3_t fwd);
void G_PlayEffect(int fx_id, const vec3_t origin, const vec3_t axis[3]);
void G_PlayEffect(int fx_id, int modelIndex, int boltIndex, int entNum, const vec3_t origin,
	int i_loop_time = qfalse,
	qboolean is_relative = qfalse); //iLoopTime 0 = not looping, 1 for infinite, else duration
void G_PlayEffect(int fx_id, int entNum, const vec3_t fwd);
void G_StopEffect(int fx_id, int modelIndex, int boltIndex, int entNum);
void G_StopEffect(const char* name, int modelIndex, int boltIndex, int entNum);

int G_BSPIndex(const char* name);
#else
void clear_registered_items(void);
void RegisterItem(const gitem_t* item);
void SaveRegisteredItems(void);

//
// g_utils.c
//
int G_model_index(const char* name);
int G_SoundIndex(const char* name);
int G_SoundSetIndex(const char* name);
int G_EffectIndex(const char* name);
int G_BSPIndex(const char* name);
int G_IconIndex(const char* name);

qboolean G_PlayerHasCustomSkeleton(gentity_t* ent);
qboolean G_ModelHasOwnSkeleton(const char* model);
int G_ModelSkeletonFlags(const char* model);

void G_TeamCommand(team_t team, char* cmd);
void G_ScaleNetHealth(gentity_t* self);
#endif

void g_kill_box(gentity_t* ent);
gentity_t* G_Find(gentity_t* from, int fieldofs, const char* match);
int G_RadiusList(vec3_t origin, float radius, const gentity_t* ignore, qboolean take_damage,
	gentity_t* ent_list[MAX_GENTITIES]);

#ifndef SP_GAME
void G_Throw(gentity_t* targ, const vec3_t new_dir, float push);

void G_FreeFakeClient(gclient_t** cl);
void G_CreateFakeClient(int entNum, gclient_t** cl);
void G_CleanAllFakeClients(void);

void G_SetAnim(gentity_t* ent, usercmd_t* ucmd, int setAnimParts, int anim, int setAnimFlags, int blendTime);
// Ragnos' scepter for the Possessed Tavion bot (ai_main.c): EF2_SCEPTER and her attack timers, at each spawn
void G_ScepterSpawnCheck(gentity_t* ent);
void G_ScepterShutdown(void); // G_ShutdownGame: frees the scepter model
void G_ScepterNPCSetup(gentity_t* ent);
qboolean G_ScepterBolt(gentity_t* self, int time, qboolean tip, vec3_t org, vec3_t dir);
#endif
gentity_t* G_PickTarget(char* targetname);
#ifdef SP_GAME
void G_UseTargets(gentity_t* ent, gentity_t* activator);
#else
void GlobalUse(gentity_t* self, gentity_t* other, gentity_t* activator);
#endif
void G_UseTargets2(gentity_t* ent, gentity_t* activator, const char* string);
#ifndef SP_GAME
void G_UseTargets(gentity_t* ent, gentity_t* activator);
#endif
void G_SetMovedir(vec3_t angles, vec3_t movedir);

#ifdef SP_GAME
void G_InitGentity(gentity_t* e, qboolean b_free_g2);
gentity_t* G_Spawn();
gentity_t* G_TempEntity(const vec3_t origin, int event);
void G_Sound(const gentity_t* ent, int sound_index);
void G_FreeEntity(gentity_t* ed);

void G_TouchTriggers(gentity_t* ent);
char* vtos(const vec3_t v);

float vectoyaw(const vec3_t vec);
#else
void G_SetAngles(gentity_t* ent, vec3_t angles);

void G_InitGentity(gentity_t* e);
gentity_t* G_Spawn(void);
gentity_t* G_TempEntity(vec3_t origin, int event);
gentity_t* G_PlayEffect(int fxID, vec3_t org, vec3_t ang);
gentity_t* G_PlayEffectID(int fxID, vec3_t org, vec3_t ang);
gentity_t* G_PlayBoltedEffect(int fxID, gentity_t* owner, const char* bolt);
gentity_t* G_ScreenShake(vec3_t org, const gentity_t* target, float intensity, int duration, qboolean global);
gentity_t* CGCam_BlockShakeMP(vec3_t org, const gentity_t* target, float intensity, int duration);
void G_MuteSound(int entnum, int channel);
void G_Sound(gentity_t* ent, int channel, int soundIndex);
void G_SoundAtLoc(vec3_t loc, int channel, int soundIndex);
void G_EntitySound(gentity_t* ent, soundChannel_t channel, int soundIndex);
void TryUse(gentity_t* ent);
void G_SendG2KillQueue(void);
void G_KillG2Queue(int entNum);
void G_FreeEntity(gentity_t* ed);
qboolean G_EntitiesFree(void);

qboolean G_ActivateBehavior(gentity_t* self, int bset);
void G_NPCLoopSound(const gentity_t* ent); // g_active.c: before BG_PlayerStateToEntityState (2026-12-22)
const char* G_ScriptFileName(const char* name); // g_ICARUScb.c: the scriptsmp/ file of a script name, as SP (2026-12-15)
void G_EmplacedChairThink(gentity_t* ent); // g_weapon.c: SP emplaced gun chairs (2026-11-18)
void G_MissionToggleGoggles(const gentity_t* ent); // g_cmds.c: his light amp goggles on or off
qboolean G_IsOutcastMap(const char* mapname); // g_main.c: a Jedi Outcast map, SP or MP: played as JKO (2026-12-12)
qboolean G_OutcastMapNow(void); // g_main.c: the map being loaded is one (also before level is set up)
qboolean NPC_OutcastGame(void); // NPC_stats.c: a Jedi Outcast game for the NPCs (SP's is_outcast_map)
qboolean G_MissionSceneActorSafe(const gentity_t* targ, const gentity_t* attacker); // g_ICARUScb.c: no hurt (2026-12-12)
int G_MissionSideTeam(void); // g_ICARUScb.c: the NPC team a mission's players are on (NPCTEAM_PLAYER unless a script changed it, 2026-12-21)
int G_MissionSideEnemy(void); // ... and the one they fight
int G_NPCTeamForName(const char* name); // NPC_stats.c: a team name ("enemy", "TEAM_ENEMY", "NPCTEAM_ENEMY") to its NPCTEAM_, -1 if none (2026-11-19)

void GetAnglesForDirection(const vec3_t p1, const vec3_t p2, vec3_t out);

#define CENTERPRINT_MAXSTRING		1024
void TextWrapCenterPrint(char orgtext[CENTERPRINT_MAXSTRING], char output[CENTERPRINT_MAXSTRING]);
//
// g_object.c
//

extern void G_RunObject(gentity_t* ent);

float* tv(float x, float y, float z);
char* vtos(const vec3_t v);

void G_AddPredictableEvent(const gentity_t* ent, int event, int eventParm);
#endif

void G_AddEvent(gentity_t* ent, int event, int event_parm);
#ifdef SP_GAME
void G_SetOrigin(gentity_t* ent, const vec3_t origin);
void G_SetAngles(gentity_t* ent, const vec3_t angles);

void G_DebugLine(vec3_t a, vec3_t b, int duration, int color);

//
// g_combat.c
//
qboolean CanDamage(const gentity_t* targ, const vec3_t origin);
void G_Damage(gentity_t* targ, gentity_t* inflictor, gentity_t* attacker, const vec3_t dir, const vec3_t point,
	int damage, int dflags, int mod, int hit_loc = HL_NONE);
void G_RadiusDamage(const vec3_t origin, gentity_t* attacker, const float damage, float radius, const gentity_t* ignore, const int mod);
gentity_t* TossClientItems(gentity_t* self);
void ExplodeDeath_Wait(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int meansOfDeath,
	int dflags, int hit_loc);
void ExplodeDeath(gentity_t* self);
void GoExplodeDeath(gentity_t* self, gentity_t* other, gentity_t* activator);
void G_ApplyKnockback(gentity_t* targ, const vec3_t newDir, float knockback);
void G_Throw(gentity_t* targ, const vec3_t new_dir, float push);
#else
void G_SetOrigin(gentity_t* ent, vec3_t origin);
qboolean G_CheckInSolid(gentity_t* self, qboolean fix);
void AddRemap(const char* oldShader, const char* newShader, float timeOffset);
const char* BuildShaderStateConfig(void);
/*
Ghoul2 Insert Start
*/
int G_BoneIndex(const char* name);

/*
Ghoul2 Insert End
*/

//
// g_combat.c
//
qboolean CanDamage(const gentity_t* targ, vec3_t origin);
void G_Damage(gentity_t* targ, gentity_t* inflictor, gentity_t* attacker, vec3_t dir, vec3_t point, int damage,
	int dflags, int mod);
qboolean g_radius_damage(vec3_t origin, gentity_t* attacker, float damage, float radius, const gentity_t* ignore,
	gentity_t* missile, int mod);
void body_die(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int means_of_death);
void TossClientWeapon(gentity_t* self, vec3_t direction, const float speed);
void TossClientItems(gentity_t* self);
void ExplodeDeath(gentity_t* self);
void G_CheckForDismemberment(gentity_t* ent, const gentity_t* enemy, vec3_t point, int damage);
extern int gGAvoidDismember;
void G_DodgeDrain(const gentity_t* victim, const gentity_t* attacker, int amount);

// damage flags
#define DAMAGE_NORMAL				0x00000000	// No flags set.
#endif

// damage flags
#define DAMAGE_RADIUS			0x00000001	// damage was indirect
#define DAMAGE_NO_ARMOR			0x00000002	// armour does not protect from this damage
#ifdef SP_GAME
#define DAMAGE_NO_KNOCKBACK		0x00000008	// do not affect velocity, just view angles
#define DAMAGE_NO_HIT_LOC		0x00000010	// do not modify damage by hit loc
#define DAMAGE_NO_PROTECTION	0x00000020  // armor, shields, invulnerability, and godmode have no effect
#else
#define DAMAGE_NO_KNOCKBACK			0x00000004	// do not affect velocity, just view angles
#define DAMAGE_NO_PROTECTION		0x00000008  // armor, shields, invulnerability, and god mode have no effect
#define DAMAGE_NO_TEAM_PROTECTION	0x00000010  // armor, shields, invulnerability, and god mode have no effect
#endif
//JK2 flags
#define DAMAGE_EXTRA_KNOCKBACK	0x00000040	// add extra knockback to this damage
#define DAMAGE_DEATH_KNOCKBACK	0x00000080	// only does knockback on death of target
#define DAMAGE_IGNORE_TEAM		0x00000100	// damage is always done, regardless of teams
#define DAMAGE_NO_DAMAGE		0x00000200	// do no actual damage but react as if damage was taken
#ifdef SP_GAME
#define DAMAGE_DISMEMBER		0x00000400	// do dismemberment
#define DAMAGE_NO_KILL			0x00000800	// do damage, but don't kill them
#else
#define DAMAGE_HALF_ABSORB			0x00000400	// half shields, half health
#define DAMAGE_HALF_ARMOR_REDUCTION	0x00000800	// This damage doesn't whittle down armor as efficiently.
#endif
#define DAMAGE_HEAVY_WEAP_CLASS	0x00001000	// doing heavy weapon type damage, certain objects may only take damage by missiles containing this flag

#ifdef SP_GAME
#define DAMAGE_CUSTOM_HUD		0x00002000	// really dumb, but....
#define	DAMAGE_IMPACT_DIE		0x00004000	// if a vehicle hits a wall it should instantly die
#define	DAMAGE_DIE_ON_IMPACT	0x00008000	// ignores force-power based protection
#else
#define DAMAGE_NO_HIT_LOC			0x00002000	// No hit location
#define DAMAGE_NO_SELF_PROTECTION	0x00004000	// Dont apply half damage to self attacks
#define DAMAGE_NO_DISMEMBER			0x00008000	// Dont do dismemberment
#endif
#define	DAMAGE_SABER_KNOCKBACK1 0x00010000	// scale knockback based on saber1's knockbackScale value
#define	DAMAGE_SABER_KNOCKBACK2 0x00020000	// scale knockback based on saber2's knockbackScale value
#define	DAMAGE_SABER_KNOCKBACK1_B2 0x00040000	// scale knockback based on saber1's knockbackScale2 value
#define	DAMAGE_SABER_KNOCKBACK2_B2 0x00080000	// scale knockback based on saber2's knockbackScale2 value
#define DAMAGE_LIGHNING_KNOCKBACK  0x00100000	// small knockback for lightning death with saber
#ifdef SP_GAME
//
// g_missile.c
//
void g_run_missile(gentity_t* ent);

//
// g_mover.c
//
#define MOVER_START_ON		1
#define MOVER_FORCE_ACTIVATE	2
#define MOVER_CRUSHER		4
#define MOVER_TOGGLE		8
#define MOVER_LOCKED		16
#define MOVER_GOODIE		32
#define MOVER_PLAYER_USE	64
#define MOVER_INACTIVE		128
void G_RunMover(gentity_t* ent);
#else
//
// g_exphysics.c
//
void G_RunExPhys(gentity_t* ent, float gravity, float mass, float bounce, qboolean autoKill, int* g2Bolts,
	int numG2Bolts);

//
// g_missile.c
//
void g_run_missile(gentity_t* ent);

gentity_t* CreateMissile(vec3_t org, vec3_t dir, float vel, int life,
	gentity_t* owner, qboolean alt_fire);
void g_bounce_projectile(vec3_t start, vec3_t impact, vec3_t dir, vec3_t endout);
void g_explode_missile(gentity_t* ent);
extern qboolean g_clothBlastByCgame;	// cg_clothMapExplosion: the next radius damage is a missile's whose blast the cgame sends
qboolean G_ClothBlastByCgame(const gentity_t* ent);
void G_ClothMapBlast(vec3_t origin, float damage, float radius, int mod);

void WP_FireBlasterMissile(gentity_t* ent, vec3_t start, vec3_t dir, qboolean alt_fire);

//
// g_mover.c
//
extern int BMS_START;
extern int BMS_MID;
extern int BMS_END;

#define SPF_BUTTON_USABLE		1
#define SPF_BUTTON_FPUSHABLE	2
void G_PlayDoorLoopSound(gentity_t* ent);
void G_PlayDoorSound(gentity_t* ent, int type);
void G_RunMover(gentity_t* ent);
void Touch_DoorTrigger(gentity_t* ent, gentity_t* other, trace_t* trace);

//
// g_rail.c (t1_rail's rail system, as SP)
//
void Rail_Reset(void);
void Rail_Initialize(void);
void Rail_Update(void);
void Rail_LockCenterOfTrack(const char* trackName);
void Rail_UnLockCenterOfTrack(const char* trackName);

//
// g_trigger.c
//
void trigger_teleporter_touch(const gentity_t* self, gentity_t* other, trace_t* trace);
void G_ClothWindZones(void);	// the map's pushers as wind for mesh cloth (CS_CLOTH_ZONES; G_RunFrame)
void G_ResetMatrixEffect(void);
void G_StopMatrixEffectFor(const gentity_t* ent);
void G_RunMatrixEffect(void);
void G_StartMatrixEffect(const gentity_t* ent, const int me_flags, const int length, const float time_scale,
	const int spin_time);
void G_StartStasisEffect_FORCE_LEVEL_1(const gentity_t* ent, const int me_flags, const int length,
	const float time_scale, const int spin_time);
void G_StartStasisEffect_FORCE_LEVEL_2(const gentity_t* ent, const int me_flags, const int length,
	const float time_scale, const int spin_time);
qboolean G_SlowMoPlayer(const gentity_t* ent);

//
// g_misc.c
//
#define MAX_REFNAME	32
#define	START_TIME_LINK_ENTS		FRAMETIME*1

#define	RTF_NONE	0
#define	RTF_NAVGOAL	0x00000001

typedef struct reference_tag_s
{
	char name[MAX_REFNAME];
	vec3_t origin;
	vec3_t angles;
	int flags; //Just in case
	int radius; //For nav goals
	qboolean inuse;
} reference_tag_t;

void TAG_Init(void);
reference_tag_t* TAG_Find(const char* owner, const char* name);
reference_tag_t* TAG_Add(const char* name, const char* owner, vec3_t origin, vec3_t angles, int radius, int flags);
int TAG_GetOrigin(const char* owner, const char* name, vec3_t origin);
int TAG_GetOrigin2(const char* owner, const char* name, vec3_t origin);
int TAG_GetAngles(const char* owner, const char* name, vec3_t angles);
int TAG_GetRadius(const char* owner, const char* name);
int TAG_GetFlags(const char* owner, const char* name);
#endif

//
// g_misc.c
//
void TeleportPlayer(gentity_t* player, vec3_t origin, vec3_t angles);

#ifndef SP_GAME
//
// g_weapon.c
//
void WP_FireTurretMissile(gentity_t* ent, vec3_t start, vec3_t dir, qboolean alt_fire, int damage, int velocity, int mod,
	const gentity_t* ignore);
void WP_FireGenericBlasterMissile(gentity_t* ent, vec3_t start, vec3_t dir, qboolean alt_fire, int damage, int velocity,
	int mod);
qboolean LogAccuracyHit(const gentity_t* target, const gentity_t* attacker);
void calcmuzzlePoint(const gentity_t* ent, const vec3_t in_forward, const vec3_t in_right,
	vec3_t muzzlePoint);
#endif

void SnapVectorTowards(vec3_t v, vec3_t to);

#ifdef SP_GAME
//
// g_weapon.c
//
void WP_LoadWeaponParms();

void IT_LoadItemParms();

void IT_LoadWeatherParms(void);
#else
void Weapon_HookThink(gentity_t* ent);
void Weapon_HookFree(gentity_t* ent);
void Weapon_StunFree(gentity_t* ent);
void Weapon_StunThink(gentity_t* ent);

#define TD_VELOCITY			900		//max velocity for thermal dets

#define DISRUPTOR_MAX_CHARGE (level.gametype == GT_SIEGE ? 200 : 60)
#define BRYAR_PISTOL_ALT_DPDAMAGE			DODGE_BOLTBLOCK			//minimum DP damage of bryar secondary
#define BRYAR_PISTOL_ALT_DPMAXDAMAGE		DODGE_BOLTBLOCK*1.5		//maximum DP damage of bryar secondary
#define BRYAR_MAX_CHARGE					5

//
// GClient.c
//
int TeamCount(int ignoreclientNum, team_t team);
int TeamLeader(int team);
team_t PickTeam(int ignoreclientNum);
#endif

//
// GClient.c
//
void SetClientViewAngle(gentity_t* ent, vec3_t angle);
#ifdef SP_GAME
gentity_t* SelectSpawnPoint(vec3_t avoid_point, team_t team, vec3_t origin, vec3_t angles);
void respawn(gentity_t* ent);
qboolean ClientSpawn(gentity_t* ent, SavedGameJustLoaded_e e_saved_game_just_loaded);
void player_die(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, const int damage, const int means_of_death, const int dflags, const int hit_loc);
#else
void G_SetViewEntity(gentity_t* self, gentity_t* viewEntity); // (g_active.c)
qboolean G_ClearViewEntity(gentity_t* ent);
gentity_t* G_ViewEntityController(const gentity_t* self);
void G_MiscCameraPlayerCmd(gentity_t* self, gentity_t* player, const usercmd_t* cmd); // (g_misc.c, a security camera)
void G_PanelTurretPlayerCmd(gentity_t* self, gentity_t* player, const usercmd_t* ucmd); // (g_turret.c, a panel's gun)
gentity_t* SelectSpawnPoint(vec3_t avoidPoint, vec3_t origin, vec3_t angles, team_t team, qboolean isbot);
void MaintainBodyQueue(gentity_t* ent);
void ClientRespawn(gentity_t* ent);
void BeginIntermission(void);
void InitBodyQue(void);
void ClientSpawn(gentity_t* ent);
void player_die(gentity_t* self, const gentity_t* inflictor, gentity_t* attacker, const int damage, const int means_of_death);
// Missions downed / revive (g_target.c)
qboolean G_MissionDownPlayer(gentity_t* targ, const int mod);
qboolean G_MissionCriticalNPC(const gentity_t* ent); // an NPC a mission fails without: put down, not killed
qboolean G_OutcastKyleType(const char* type); // NPC_stats.c: Kyle as the player's stand-in on a Jedi Outcast map
extern int g_disintegratingHit;	// set around a G_Damage that disintegrates this entity if it kills him (g_target.c)
qboolean G_MissionIsDowned(int clientNum);
qboolean G_MissionUseIsRevive(const gentity_t* player); // g_target.c: his USE is for reviving (someone down near)
qboolean G_PlayerAimsAt(int entNum); // g_utils.c: a player's crosshair is on it (SP's g_crosshairEntNum)
void G_MissionClearDown(int clientNum);
void G_MissionDownThink(gentity_t* ent, usercmd_t* ucmd);
void G_MissionForgetDown(int entNum); // (G_FreeEntity: a mission NPC that goes, 2026-12-17)
qboolean G_MissionDownNPCThink(gentity_t* self); // (NPC_Think: a downed mission NPC lies there)
void func_wall_comes(gentity_t* self); // (g_mover.c: a func_wall waits for the players to leave it)
int G_MissionDownRevives(int entNum);	// (the checkpoint, g_missionstate.c: how often he was revived)
void G_MissionDownRestore(gentity_t* ent, qboolean down, int revives); // (... back as he was)
void G_DroidVanishThink(gentity_t* ent);

// Force Crush, the force grip on a droid (2026-12-23, g_combat)
qboolean G_ForceCrushable(const gentity_t* self, const gentity_t* droid);
qboolean G_ForceGraspable(const gentity_t* self, const gentity_t* droid);
qboolean G_ForceCrushing(const gentity_t* droid);
qboolean G_ForceCrushed(const gentity_t* droid);
qboolean G_ForceCrushThink(gentity_t* self, gentity_t* droid, int grip_level);
void G_ForceCrushStart(gentity_t* droid);
void G_ForceCrushEnd(gentity_t* droid);
void G_ForceCrushForget(int num);
gentity_t* G_ForceCrushGunAim(const gentity_t* self); // the guns: turrets, portable sentries
qboolean G_ForceCrushGunSeen(const gentity_t* self, const gentity_t* gun);
void G_ForceCrushGunStart(gentity_t* gun);
qboolean G_ForceCrushingGun(const gentity_t* gun);
qboolean G_ForceCrushGunThink(gentity_t* self, gentity_t* gun, int grip_level);
void G_ForceCrushGunEnd(gentity_t* gun);
// wampa / rancor players and bots grab, hold and eat like the SP AI (NPC_AI_Wampa.c)
int G_MonsterPlayerClass(const gentity_t* ent);
void G_MonsterPlayerThink(gentity_t* ent, usercmd_t* ucmd);
void G_MonsterReleaseVictim(gentity_t* self, qboolean dropAnim);
qboolean G_HeldByMonsterPlayer(gentity_t* ent, gentity_t* monster, usercmd_t* ucmd);
qboolean G_CorpsePushable(const gentity_t* ent);
qboolean G_SaberBlasterKyleModel(const gentity_t* ent);	// g_cmds.c: SS_BLASTER is Kyle Katarn's style only
void G_PushCorpse(gentity_t* ent, const vec3_t push);
void G_CorpseTouchPush(gentity_t* corpse);
void G_RagFallClear(void);
qboolean G_RagFalling(const gentity_t* ent);
qboolean G_RagFallStart(gentity_t* ent);
void G_RagFallFrame(gentity_t* ent);
void Cmd_RagRest_f(gentity_t* ent);
void G_ForceThrowCorpses(gentity_t* self, qboolean pull, int radius, float arc);
#endif
void AddScore(const gentity_t* ent, const int score);
#ifdef SP_GAME
qboolean SpotWouldTelefrag(const gentity_t* spot, team_t checkteam);
void G_RemoveWeaponModels(gentity_t* ent);

// Force Crush, the force grip on a droid (2026-12-23, g_combat)
qboolean G_ForceCrushable(const gentity_t* self, const gentity_t* droid);
qboolean G_ForceGraspable(const gentity_t* self, const gentity_t* droid);
qboolean G_ForceCrushing(const gentity_t* droid);
qboolean G_ForceCrushed(const gentity_t* droid);
qboolean G_ForceCrushThink(gentity_t* self, gentity_t* droid, int grip_level);
void G_ForceCrushStart(gentity_t* droid);
void G_ForceCrushEnd(gentity_t* droid);
void G_ForceCrushForget(int num);
gentity_t* G_ForceCrushGunAim(const gentity_t* self); // the guns: turrets, portable sentries
qboolean G_ForceCrushGunSeen(const gentity_t* self, const gentity_t* gun);
void G_ForceCrushGunStart(gentity_t* gun);
qboolean G_ForceCrushingGun(const gentity_t* gun);
qboolean G_ForceCrushGunThink(gentity_t* self, gentity_t* gun, int grip_level);
qboolean G_ForceCrushGunEnd(gentity_t* gun);
#else
void CalculateRanks(void);
qboolean SpotWouldTelefrag(const gentity_t* spot);

qboolean LMS_EnoughPlayers();

extern gentity_t* gJMSaberEnt;

//
// g_svcmds.c
//
qboolean ConsoleCommand(void);
void G_ProcessIPBans(void);
qboolean G_FilterPacket(char* from);
// admin bans, mutes and login locks (g_svcmds.c, 2026-11-18)
#define ADMINLIST_REASON	64
const char* G_AdminTimeText(int seconds);
int G_AdminParseDuration(const char* s);
int G_AdminListAdd(char type, const char* ipmask, int seconds, const char* reason);
char G_AdminListRemove(int id);
int G_AdminListRemoveIP(char type, const char* ipstr);
void G_AdminListPrint(int clientNum);
const char* G_AdminBanCheck(const char* ipstr);
int G_AdminMuteLeft(const gentity_t* ent);
int G_AdminLoginLocked(const char* ipstr);
int G_AdminLoginFailed(const char* ipstr);
void G_AdminLoginGood(const char* ipstr);

//
// g_weapon.c
//
void FireWeapon(gentity_t* ent, const qboolean alt_fire);
qboolean G_PlayerAimRay(const gentity_t* ent, vec3_t start, vec3_t dir); // (2026-12-21) g_aimConverge: his screen's middle
void G_AimCamBlendUpdate(gentity_t* ent); // his aiming camera's blend, after each Pmove
void G_ParseCamView(const char* info, camView_t* cam); // userinfo cg_camView
#endif
// weapon variants (2026-10-31, g_weapon.cpp): SJE guns on the base weapons, see weapons.h
// weapon variants (2026-10-31, g_weapon.c): SJE guns on the base weapons, see bg_weapons.h
int G_WeaponVariantDamage(const gentity_t* inflictor, const gentity_t* attacker, int damage, int mod);
void G_WeaponVariantThink(gentity_t* ent);
#ifdef SP_GAME
void G_RemoveHolsterModels(gentity_t* ent);

//
// g_svcmds.c
//
qboolean ConsoleCommand();

//
// g_weapon.c
//
void FireWeapon(gentity_t* ent, const qboolean alt_fire);
#else
void BlowDetpacks(const gentity_t* ent);
void RemoveDetpacks(const gentity_t* ent);
#endif

//
// p_hud.c
//
void MoveClientToIntermission(gentity_t* ent);
void DeathmatchScoreboardMessage(const gentity_t* ent);

#ifdef SP_GAME
//
// g_pweapon.c
//

//
// g_main.c
//
void G_RunThink(gentity_t* ent);
void NORETURN QDECL G_Error(const char* fmt, ...);
void SetInUse(const gentity_t* ent);
void ClearInUse(const gentity_t* ent);
qboolean PInUse(unsigned int entNum);
void WriteInUseBits();
void ReadInUseBits();

//
// g_nav.cpp
//
void Svcmd_Nav_f();

//
// g_utils.cpp
//
void Svcmd_Use_f();
extern void G_SoundOnEnt(const gentity_t* ent, soundChannel_t channel, const char* sound_path);
extern void G_SoundIndexOnEnt(const gentity_t* ent, soundChannel_t channel, int index);

//
// g_weapons.cpp
//

//
// GClient.c
//
char* client_connect(int clientNum, qboolean first_time, SavedGameJustLoaded_e e_saved_game_just_loaded);
void client_userinfo_changed(int clientNum);
void ClientDisconnect(int clientNum);
void client_begin(int clientNum, const usercmd_t* cmd, SavedGameJustLoaded_e e_saved_game_just_loaded);
void ClientCommand(int clientNum);

//
// g_active.c
//
void ClientThink(const int clientNum, usercmd_t* ucmd);
void ClientEndFrame(gentity_t* ent);

//
// g_inventory.cpp
//
extern qboolean INV_GoodieKeyGive(const gentity_t* target);
extern qboolean INV_GoodieKeyTake(const gentity_t* target);
extern int INV_GoodieKeyCheck(const gentity_t* target);
extern qboolean INV_SecurityKeyGive(const gentity_t* target, const char* keyname);
extern void INV_SecurityKeyTake(const gentity_t* target, const char* keyname);
extern qboolean INV_SecurityKeyCheck(const gentity_t* target, const char* keyname);
#else
//
// g_cmds.c
//

//
// g_pweapon.c
//

//
// g_main.c
//
extern vmCvar_t g_ff_objectives;
extern qboolean gDoSlowMoDuel;
extern int gSlowMoDuelTime;

void G_PowerDuelCount(int* loners, int* doubles, qboolean countSpec);

void FindIntermissionPoint(void);
void SetLeader(int team, int client);
void CheckTeamLeader(int team);
void G_RunThink(gentity_t* ent);
void AddTournamentQueue(const gclient_t* client);
void QDECL G_LogPrintf(const char* fmt, ...);
void QDECL G_SecurityLogPrintf(const char* fmt, ...);
void SendScoreboardMessageToAllClients(void);
const char* G_GetStringEdString(char* refSection, char* refName);

//
// GClient.c
//
char* ClientConnect(int clientNum, qboolean firstTime, qboolean isBot);
qboolean client_userinfo_changed(int clientNum);
void ClientDisconnect(int clientNum);
void ClientBegin(const int clientNum, const qboolean allowTeamReset);
void G_BreakArm(gentity_t* ent, int arm);
void G_UpdateClientAnims(gentity_t* self, float animSpeedScale);
void ClientCommand(int clientNum);
void G_ClearVote(const gentity_t* ent);
void G_ClearTeamVote(const gentity_t* ent, int team);

//
// g_active.c
//
void G_CheckClientTimeouts(gentity_t* ent);
void ClientThink(const int clientNum, const usercmd_t* ucmd);
void ClientEndFrame(gentity_t* ent);
void G_RunClient(gentity_t* ent);
// g_weather.c: the server weather (CS_EFFECTS "*..." strings) and its damage (as MD9, 2026-12-11)
void G_WeatherInit(void);
void G_WeatherRescan(void);
void G_WeatherEffectCreated(const char* name);
void G_WeatherDamageCheck(gentity_t* ent);
void G_RunWeatherDamage(void);
void G_WeatherNewMap(void);
void G_WeatherLoadMapDefault(void);
void G_WeatherCommand_f(const gentity_t* ent);
qboolean G_SPFallRule(void);
#endif

//
// g_team.c
//
qboolean OnSameTeam(const gentity_t* ent1, const gentity_t* ent2);

#ifdef SP_GAME
//
// g_mem.c
//
void* G_Alloc(int size);
void G_InitMemory();
void Svcmd_GameMem_f();
#else
qboolean G_SaberBlasterAIKeep(const gentity_t* ent); // g_weapon.c (2026-11-15, item 371): a bot / NPC Kyle keeps SS_BLASTER (g_saberAIBlaster)
void G_SaberBlasterAIStyle(gentity_t* ent); // g_weapon.c (item 371): puts an AI Kyle on SS_BLASTER, before Pmove
void G_SaberBlasterAI(gentity_t* ent, gentity_t* enemy, int skill, usercmd_t* ucmd); // g_weapon.c (item 371): pistol out of saber reach, saber close up
void G_SaberBlasterFire(gentity_t* ent, int charge, gentity_t* target); // SS_BLASTER (2026-10-14); charge 0 = normal, 1 .. SABERBLASTER_CHARGE_LEVELS (2026-10-31)
void Team_CheckDroppedItem(const gentity_t* dropped);

// Holocron table Externs.
#define MAX_HOLOCRON_POSITIONS 50

typedef enum
{
	HC_HEAL,
	HC_LEVITATION,
	HC_SPEED,
	HC_PUSH,
	HC_PULL,
	HC_TELEPATHY,
	HC_GRIP,
	HC_LIGHTNING,
	HC_RAGE,
	HC_PROTECT,
	HC_ABSORB,
	HC_TEAM_HEAL,
	HC_TEAM_FORCE,
	HC_DRAIN,
	HC_SEE,
	HC_SABER_OFFENSE,
	HC_SABER_DEFENSE,
	HC_SABERTHROW,
	HC_RANDOM,

	NUM_HOLOCRON_TYPES
} holocrontypes_t;

typedef struct holocrons_s
{
	vec3_t origin;
	qboolean inuse;
	int type;
} holocrons_t;

/* Extern globals */
extern holocrons_t holocrons[MAX_HOLOCRON_POSITIONS];
extern int number_of_holocronpositions;
extern qboolean holocrons_loaded;

/* Function prototypes */
void Holocron_Add(gentity_t* ent, const char* typeName);
void Holocron_Savepositions(void);
void Holocron_Loadpositions(void);
gentity_t* Create_Holocron(gentity_t* owner, int type, const vec3_t origin);
void Create_Holocrons(void);

typedef struct teamgame_s {
	float			last_flag_capture;
	int				last_capture_team;
	flagStatus_t	redStatus;	// CTF
	flagStatus_t	blueStatus;	// CTF
	flagStatus_t	flagStatus;	// One Flag CTF
	int				redTakenTime;
	int				blueTakenTime;
} teamgame_t;

//
// g_mem.c
//
void* G_Alloc(int size);
void G_InitMemory(void);
void Svcmd_GameMem_f(void);
#endif

//
// g_session.c
//
void G_ReadSessionData(gclient_t* client);
#ifdef SP_GAME
void G_InitSessionData(gclient_t* client);

void G_InitWorldSession();
void G_WriteSessionData();

//
// jke_aiworkshop.cpp
//
extern qboolean inAIWorkshop;
void WorkshopToggle(gentity_t* ent);
void WorkshopThink();
qboolean TryWorkshopCommand(gentity_t* ent);

//
// NPC_senses.cpp
//
extern void AddSightEvent(gentity_t* owner, vec3_t position, float radius, alertEventLevel_e alertLevel,
	float addLight = 0.0f);
extern void AddSoundEvent(gentity_t* owner, vec3_t position, float radius, alertEventLevel_e alertLevel,
	qboolean needLOS = qfalse, qboolean onGround = qfalse);
#else
void G_InitSessionData(gclient_t* client, const char* userinfo, qboolean isBot);

void G_InitWorldSession(void);
void G_WriteSessionData(void);

//
// NPC_senses.cpp
//
extern void AddSightEvent(gentity_t* owner, vec3_t position, float radius, alertEventLevel_e alertLevel,
	float addLight); //addLight = 0.0f
extern void AddSoundEvent(gentity_t* owner, vec3_t position, float radius, alertEventLevel_e alertLevel,
	qboolean needLOS, qboolean onGround);
#endif
extern qboolean G_CheckForDanger(const gentity_t* self, int alert_event);
#ifdef SP_GAME
extern int G_CheckAlertEvents(gentity_t* self, qboolean checkSight, qboolean checkSound, float maxSeeDist,
	float maxHearDist, int ignoreAlert = -1, qboolean mustHaveOwner = qfalse,
	int minAlertLevel = AEL_MINOR, qboolean onGroundOnly = qfalse);
#else
extern int G_CheckAlertEvents(gentity_t* self, qboolean checkSight, qboolean checkSound, float maxSeeDist,
	float maxHearDist, int ignoreAlert, qboolean mustHaveOwner, int minAlertLevel);
#endif
//ignoreAlert = -1, mustHaveOwner = qfalse, minAlertLevel = AEL_MINOR
extern qboolean G_CheckForDanger(const gentity_t* self, int alert_event);
extern qboolean G_ClearLOS(gentity_t* self, const vec3_t start, const vec3_t end);
#ifdef SP_GAME
extern qboolean G_ClearLOS(gentity_t* self, const gentity_t* ent, const vec3_t end);
extern qboolean G_ClearLOS(gentity_t* self, const vec3_t start, const gentity_t* ent);
extern qboolean G_ClearLOS(gentity_t* self, const gentity_t* ent);
extern qboolean G_ClearLOS(gentity_t* self, const vec3_t end);

//============================================================================

//Tags

// Reference tags

#define MAX_REFTAGS	128		// Probably more than we'll ever need
#define MAX_REFNAME	32

#define	RTF_NONE	0
#define	RTF_NAVGOAL	0x00000001

using reference_tag_t = struct reference_tag_s
{
	char name[MAX_REFNAME];
	vec3_t origin;
	vec3_t angles;
	int flags; //Just in case
	int radius; //For nav goals
};

extern void TAG_Init();
extern reference_tag_t* TAG_Add(const char* name, const char* owner, vec3_t origin, vec3_t angles, int radius,
	int flags);

extern int TAG_GetOrigin(const char* owner, const char* name, vec3_t origin);
extern int TAG_GetAngles(const char* owner, const char* name, vec3_t angles);
extern int TAG_GetRadius(const char* owner, const char* name);
extern int TAG_GetFlags(const char* owner, const char* name);

void TAG_ShowTags(int flags);

// Reference tags END

extern char* G_NewString(const char* string);

// some stuff for savegames...
//
void WriteLevel(qboolean qbAutosave);
void ReadLevel(qboolean qbAutosave, qboolean qbLoadTransition);
qboolean game_allowed_to_save_here();

extern qboolean G_ActivateBehavior(gentity_t* self, int bset);

//Timing information
void TIMER_Clear();
void TIMER_Clear(int idx);
void TIMER_Save();
void TIMER_Load();
#else
extern qboolean G_ClearLOS2(gentity_t* self, const gentity_t* ent, const vec3_t end);
extern qboolean G_ClearLOS3(gentity_t* self, const vec3_t start, const gentity_t* ent);
extern qboolean G_ClearLOS4(gentity_t* self, gentity_t* ent);
extern qboolean G_ClearLOS5(gentity_t* self, const vec3_t end);

//
// g_bot.c
//
void G_InitBots(void);
char* G_GetBotInfoByNumber(int num);
char* G_GetBotInfoByName(const char* name);
void G_CheckBotSpawn(void);
void G_RemoveQueuedBotBegin(int clientNum);
qboolean G_BotConnect(int clientNum, qboolean restart);
void Svcmd_AddBot_f(void);
void Svcmd_BotList_f(void);
qboolean G_DoesMapSupportGametype(const char* mapname, int gametype);
const char* G_RefreshNextMap(int gametype, qboolean forced);
void g_load_arenas(void);
void g_load_sp_arenas(void);

// w_force.c / w_saber.c
gentity_t* G_PreDefSound(vec3_t org, int pdSound);
qboolean HasSetSaberOnly(void);
void WP_ForcePowerStop(gentity_t* self, forcePowers_t forcePower);
void WP_SaberPositionUpdate(gentity_t* self, usercmd_t* ucmd);
void wp_saber_init_blade_data(const gentity_t* ent);
void WP_InitForcePowers(gentity_t* ent);
void WP_SpawnInitForcePowers(gentity_t* ent);
void WP_ForcePowersUpdate(gentity_t* self, usercmd_t* ucmd);
int ForcePowerUsableOn(const gentity_t* attacker, const gentity_t* other, forcePowers_t forcePower);
void ForceHeal(gentity_t* self);
void ForceSpeed(gentity_t* self, int forceDuration);
void ForceRage(gentity_t* self);
void ForceGrip(const gentity_t* self);
void ForceProtect(gentity_t* self);
void ForceAbsorb(gentity_t* self);
void ForceTeamHeal(const gentity_t* self);
void ForceTeamForceReplenish(const gentity_t* self);
void ForceSeeing(gentity_t* self);
void ForceThrow(gentity_t* self, qboolean pull);
void ForceTelepathy(gentity_t* self);
qboolean jedi_dodge_evasion(gentity_t* self, const gentity_t* shooter, trace_t* tr, int hit_loc);
qboolean jedi_disruptor_dodge_evasion(gentity_t* self, gentity_t* shooter, vec3_t dmg_origin, int hit_loc);
void AnimateStun(gentity_t* self, gentity_t* inflictor, vec3_t impact);

// g_log.c
void QDECL G_LogWeaponPickup(int client, int weaponid);
void QDECL G_LogWeaponFire(int client, int weaponid);
void QDECL G_LogWeaponDamage(int client, int mod, int amount);
void QDECL G_LogWeaponKill(int client, int mod);
void QDECL G_LogWeaponDeath(int client, int weaponid);
void QDECL G_LogWeaponFrag(int attacker, int deadguy);
void QDECL G_LogWeaponPowerup(int client, int powerupid);
void QDECL G_LogWeaponItem(int client, int itemid);
void QDECL G_LogWeaponInit(void);
void QDECL G_LogWeaponOutput(void);
void QDECL G_ClearClientLog(int client);

// g_siege.c
void InitSiegeMode(void);
qboolean G_SiegeMissionsTFFA(void); // SJE (2026-10-16): siege missions in Team FFA (g_saga.c)
qboolean G_SiegeMissionRules(void);
void G_SiegeClientExData(const gentity_t* msg_targ);

// g_timer
//Timing information
void TIMER_Clear(void);
void TIMER_Clear2(const gentity_t* ent);
#endif
void TIMER_Set(const gentity_t* ent, const char* identifier, int duration);
int TIMER_Get(const gentity_t* ent, const char* identifier);
qboolean TIMER_Done(const gentity_t* ent, const char* identifier);
qboolean TIMER_Start(const gentity_t* self, const char* identifier, int duration);
#ifdef SP_GAME
qboolean TIMER_Done2(const gentity_t* ent, const char* identifier, qboolean remove = qfalse);
#else
qboolean TIMER_Done2(const gentity_t* ent, const char* identifier, qboolean remove);
#endif
qboolean TIMER_Exists(const gentity_t* ent, const char* identifier);
void TIMER_Remove(const gentity_t* ent, const char* identifier);
#ifdef SP_GAME
std::vector<std::pair<std::string, int>> TIMER_List(const gentity_t* ent);
#endif

float NPC_GetHFOVPercentage(vec3_t spot, vec3_t from, vec3_t facing, float hFOV);
float NPC_GetVFOVPercentage(vec3_t spot, vec3_t from, vec3_t facing, float vFOV);

#ifdef SP_GAME
void sentry_explode(gentity_t* ent);

// the saber builder (from JA Enhanced): a hilt built from part skins, picked in the saber menu (ui_saber_skin1-5)
constexpr int MAX_SABER_PARTS = 5;
extern cvar_t* g_saber_skin[MAX_SABER_PARTS];
extern cvar_t* g_saber2_skin[MAX_SABER_PARTS];
qboolean WP_SaberIsCustomBuilt(const char* saberName);
qboolean G_CustomSaberSkin(const char* saberName, const char* saberModel, int saberNum, char* skinOut, int skinOutSize);
void G_SetCustomSaberSkinFromCVars(const gentity_t* ent, int saberNum);
#else
extern void G_SetEnemy(gentity_t* self, gentity_t* enemy);
qboolean InFront(vec3_t spot, vec3_t from, vec3_t from_angles, float thresh_hold);

// ai_main.c
#define MAX_FILEPATH			144

int org_visible(vec3_t org1, vec3_t org2, int ignore);
void bot_order(gentity_t* ent, int clientNum, int ordernum);
int in_field_of_vision(vec3_t viewangles, float fov, vec3_t angles);

// ai_util.c
void B_InitAlloc(void);
void B_CleanupAlloc(void);

//bot settings
typedef struct bot_settings_s
{
	char personalityfile[MAX_FILEPATH];
	float skill;
	char team[MAX_FILEPATH];
} bot_settings_t;

int bot_ai_setup(int restart);
int bot_ai_shutdown(int restart);
int BotAILoadMap();
int bot_ai_setup_client(int client, const struct bot_settings_s* settings);
int BotAIShutdownClient(int client);
int bot_ai_startframe(const int time);
qboolean NPC_IsNotHavingEnoughForceSight(const gentity_t* self);

#include "game/g_team.h" // teamplay specific stuff
#include <stddef.h>

extern level_locals_t level;
extern gentity_t g_entities[MAX_GENTITIES];

#define	FOFS(x) offsetof(gentity_t, x)

// userinfo validation bitflags
// default is all except extended ascii
// numUserinfoFields + USERINFO_VALIDATION_MAX should not exceed 31
typedef enum userinfoValidationBits_e
{
	// validation & (1<<(numUserinfoFields+USERINFO_VALIDATION_BLAH))
	USERINFO_VALIDATION_SIZE = 0,
	USERINFO_VALIDATION_SLASH,
	USERINFO_VALIDATION_EXTASCII,
	USERINFO_VALIDATION_CONTROLCHARS,
	USERINFO_VALIDATION_MAX
} userinfoValidationBits_t;

void Svcmd_ToggleUserinfoValidation_f(void);
void Svcmd_ToggleAllowVote_f(void);

// g_cvar.c
#define XCVAR_PROTO
#include "game/g_xcvar.h"
#undef XCVAR_PROTO
void G_RegisterCvars(void);

// g_cmds.c: the Missions squad (GT_SINGLE_PLAYER)
int G_MissionSquadMax(void);
int G_MissionSquadCount(int ignore, int* bots);
void G_MissionQueueAdd(const gentity_t* ent);
void G_MissionQueueRemove(int clientNum);
void G_MissionSquadThink(void);
// g_target.c: a start spot's targets wait until the map's NPCs are in (as SP)
qboolean G_MissionDeferSpawnTargets(const gentity_t* spot, const gentity_t* ent);
void G_MissionSpawnTargetsThink(void);
// g_client.c: a player's force powers in a mission are his character's (g_missionCharForce; NPC_stats.c reads them)
qboolean G_MissionCharacterForceFor(const gentity_t* ent, int levels[NUM_FORCE_POWERS]);
qboolean G_MissionCharacterForce(gentity_t* ent);
int NPC_ForceLevelsOf(const char* npc_name, int levels[NUM_FORCE_POWERS]);
qboolean NPC_LookOf(const char* npc_name, char* model, int modelSize); // his model "folder/skin"
const char* G_PlayerModelString(int clientNum, const char* userinfo); // g_client.c: the model a player has in the game
void G_UpdateCvars(void);

extern gameImport_t* trap;

// Obstacle climb (DH 2026-11-12, g_obstacleClimb; NPC_move.c): what blocks an NPC or a bot who is stuck on his way,
// shared by NPC_ObstacleClimb and the bots' bot_obstacle_climb (ai_main.c)
#define OC_PROBE_CLEAR	0	// nothing solid ahead
#define OC_PROBE_PERSON	1	// someone in the way
#define OC_PROBE_WALL	2	// something he can't get onto
#define OC_PROBE_LEDGE	3	// a ledge he can get onto
int OC_Probe(const gentity_t* ent, const vec3_t dir, float max_climb, float* top_z);
qboolean OC_FindSideStep(const gentity_t* ent, const vec3_t dir, vec3_t out);
qboolean OC_GroundBelow(const gentity_t* ent, const vec3_t pos, float dist);
void NPC_ObstacleClimb(void);
#endif
