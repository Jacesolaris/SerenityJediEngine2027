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

#include "qcommon/q_shared.h"

#ifdef SP_GAME
// define GAME_INCLUDE so that g_public.h does not define the
// short, server-visible gclient_t and gentity_t structures,
// because we define the full size ones in this file
#define	GAME_INCLUDE
#include "game/g_shared.h"
#include "cgame/cg_camera.h"
#else
#include "rd-common/tr_types.h"
#include "game/bg_public.h"
#endif
#include "cgame/cg_public.h"
#ifdef SP_GAME
#include <rd-common\tr_types.h>
#include <qcommon\q_math.h>
#include <qcommon\q_platform.h>

// The entire cgame module is unloaded and reloaded on each level change,
// so there is NO persistant data between levels on the client side.
// If you absolutely need something stored, it can either be kept
// by the server in the server stored userinfos, or stashed in a cvar.

constexpr auto POWERUP_BLINKS = 5;
constexpr auto POWERUP_BLINK_TIME = 1000;
constexpr auto FADE_TIME = 200;
constexpr auto PULSE_TIME = 200;
constexpr auto DAMAGE_DEFLECT_TIME = 100;
constexpr auto DAMAGE_RETURN_TIME = 400;
constexpr auto DAMAGE_TIME = 500;
constexpr auto LAND_DEFLECT_TIME = 150;
constexpr auto LAND_RETURN_TIME = 300;
constexpr auto STEP_TIME = 200;
constexpr auto DUCK_TIME = 100;
constexpr auto WEAPON_SELECT_TIME = 1400;
constexpr auto ITEM_SCALEUP_TIME = 1000;
// Zoom vars
constexpr auto ZOOM_TIME = 150; // not currently used?;
constexpr auto MAX_ZOOM_FOV = 3.0f;
constexpr auto ZOOM_IN_TIME = 1500.0f;
constexpr auto ZOOM_OUT_TIME = 100.0f;
constexpr auto ZOOM_START_PERCENT = 0.3f;

constexpr auto ITEM_BLOB_TIME = 200;
constexpr auto MUZZLE_FLASH_TIME = 20;
constexpr auto FRAG_FADE_TIME = 1000; // time for fragments to fade away;

constexpr auto PULSE_SCALE = 1.5; // amount to scale up the icons when activating;

constexpr auto MAX_STEP_CHANGE = 32;

constexpr auto MAX_VERTS_ON_POLY = 10;
constexpr auto MAX_MARK_POLYS = 256;

constexpr auto STAT_MINUS = 10; // num frame for '-' stats digit;

constexpr auto ICON_SIZE = 48;
constexpr auto TEXT_ICON_SPACE = 4;

constexpr auto CHARSMALL_WIDTH = 16;
constexpr auto CHARSMALL_HEIGHT = 32;

// very large characters
constexpr auto GIANT_WIDTH = 32;
constexpr auto GIANT_HEIGHT = 48;

constexpr auto MAX_PRINTTEXT = 128;
constexpr auto MAX_CAPTIONTEXT = 32;
// we don't need 64 now since we don't use this for scroll text, and I needed to change a hardwired 128 to 256, so...;
constexpr auto MAX_LCARSTEXT = 128;

constexpr auto NUM_FONT_BIG = 1;
constexpr auto NUM_FONT_SMALL = 2;
constexpr auto NUM_FONT_CHUNKY = 3;

constexpr auto CS_BASIC = 0;
constexpr auto CS_COMBAT = 1;
constexpr auto CS_EXTRA = 2;
constexpr auto CS_JEDI = 3;
constexpr auto CS_TRY_ALL = 4;
constexpr auto CS_CALLOUT = 5;

constexpr auto WAVE_AMPLITUDE = 1;
constexpr auto WAVE_FREQUENCY = 0.4;

//=================================================

// player entities need to track more information
// than any other type of entity.

// note that not every player entity is a client entity,
// because corpses after respawn are outside the normal
// client numbering range

// when changing animation, set animationTime to frameTime + lerping time
// The current lerp will finish out, then it will lerp to the new animation
using lerpFrame_t = struct
{
#else
#include "cgame/cg_holster.h"

// The entire cgame module is unloaded and reloaded on each level change,
// so there is NO persistant data between levels on the client side.
// If you absolutely need something stored, it can either be kept
// by the server in the server stored userinfos, or stashed in a cvar.

#define	POWERUP_BLINKS		5

#define	POWERUP_BLINK_TIME	1000
#define	FADE_TIME			200
#define	PULSE_TIME			200
#define	DAMAGE_DEFLECT_TIME	100
#define	DAMAGE_RETURN_TIME	400
#define DAMAGE_TIME			500
#define	LAND_DEFLECT_TIME	150
#define	LAND_RETURN_TIME	300
#define	STEP_TIME			200
#define	DUCK_TIME			100
#define	WEAPON_SELECT_TIME	1400
#define	ITEM_SCALEUP_TIME	1000

// Zoom vars
#define	ZOOM_TIME			150		// not currently used?
#define MAX_ZOOM_FOV		3.0f
#define ZOOM_IN_TIME		1500.0f
#define ZOOM_OUT_TIME		100.0f
#define ZOOM_START_PERCENT	0.3f

#define	ITEM_BLOB_TIME		200
#define	MUZZLE_FLASH_TIME	20
#define	SINK_TIME			1000		// time for fragments to sink into ground before going away
#define	ATTACKER_HEAD_TIME	10000
#define	REWARD_TIME			3000

#define	PULSE_SCALE			1.5			// amount to scale up the icons when activating

#define	MAX_STEP_CHANGE		32

#define	MAX_VERTS_ON_POLY	10
#define	MAX_MARK_POLYS		256

#define STAT_MINUS			10	// num frame for '-' stats digit

#define	ICON_SIZE			48
#define	TEXT_ICON_SPACE		4

// very large characters
#define	GIANT_WIDTH			32
#define	GIANT_HEIGHT		48

#define NUM_FONT_BIG	1
#define NUM_FONT_SMALL	2
#define NUM_FONT_CHUNKY	3

#define	NUM_CROSSHAIRS		9

#define TEAM_OVERLAY_MAXNAME_WIDTH	32
#define TEAM_OVERLAY_MAXLOCATION_WIDTH	64

#define	WAVE_AMPLITUDE	1
#define	WAVE_FREQUENCY	0.4

typedef enum {
	FOOTSTEP_STONEWALK,
	FOOTSTEP_STONERUN,
	FOOTSTEP_METALWALK,
	FOOTSTEP_METALRUN,
	FOOTSTEP_PIPEWALK,
	FOOTSTEP_PIPERUN,
	FOOTSTEP_SPLASH,
	FOOTSTEP_WADE,
	FOOTSTEP_SWIM,
	FOOTSTEP_SNOWWALK,
	FOOTSTEP_SNOWRUN,
	FOOTSTEP_SANDWALK,
	FOOTSTEP_SANDRUN,
	FOOTSTEP_GRASSWALK,
	FOOTSTEP_GRASSRUN,
	FOOTSTEP_DIRTWALK,
	FOOTSTEP_DIRTRUN,
	FOOTSTEP_MUDWALK,
	FOOTSTEP_MUDRUN,
	FOOTSTEP_GRAVELWALK,
	FOOTSTEP_GRAVELRUN,
	FOOTSTEP_RUGWALK,
	FOOTSTEP_RUGRUN,
	FOOTSTEP_WOODWALK,
	FOOTSTEP_WOODRUN,
	FOOTSTEP_SBDWALK,
	FOOTSTEP_SBDRUN,

	FOOTSTEP_TOTAL
} footstep_t;

typedef enum {
	IMPACTSOUND_DEFAULT,
	IMPACTSOUND_METAL,
	IMPACTSOUND_FLESH
} impactSound_t;

//=================================================

// player entities need to track more information
// than any other type of entity.

// note that not every player entity is a client entity,
// because corpses after respawn are outside the normal
// client numbering range

// when changing animation, set animationTime to frameTime + lerping time
// The current lerp will finish out, then it will lerp to the new animation
typedef struct lerpFrame_s {
#endif
	int oldFrame;
	int oldFrameTime; // time when ->oldFrame was exactly on

	int frame;
	int frameTime; // time when ->frame will be exactly on

	float backlerp;

#ifndef SP_GAME
	qboolean	lastFlip; //if does not match torsoFlip/legsFlip, restart the anim.

	int			lastForcedFrame;
#endif

	float yawAngle;
	qboolean yawing;
	float pitchAngle;
	qboolean pitching;

#ifndef SP_GAME
	float		yawSwingDif;
#endif

	int animationNumber;
	animation_t* animation;
	int animationTime; // time when the first frame of the animation will be exact

#ifdef SP_GAME
};

using playerEntity_t = struct
{
	lerpFrame_t legs, torso;
#else
	float		animationSpeed;		// scale the animation speed
	float		animationTorsoSpeed;

	qboolean	torsoYawing;
} lerpFrame_t;

typedef struct playerEntity_s {
	lerpFrame_t		legs, torso, flag;
#endif
	int painTime;
	int painDirection; // flip from 0 to 1

	int pushedTime; // when the last push sound occurred

#ifdef SP_GAME
	// For persistent beam weapons, so they don't play their start sound more than once
	qboolean lightningFiring;

	// machinegun spinning
	float barrelAngle;
	int barrelTime;
	bool barrelSpinning;

	qboolean noHead;
};

//=================================================

// centity_t have a direct corespondence with gentity_t in the game, but
// only the entityState_t is directly communicated to the cgame
struct centity_s
{
#else
	int				lightningFiring;

	// machinegun spinning
	float			barrelAngle;
	int				barrelTime;
	qboolean		barrelSpinning;

	qboolean	noHead;
} playerEntity_t;

//=================================================

// each client has an associated clientInfo_t
// that contains media references necessary to present the
// client model and other color coded effects
// this is regenerated each time a client's configstring changes,
// usually as a result of a userinfo (name, model, etc) change
#define	MAX_CUSTOM_COMBAT_SOUNDS	40
#define	MAX_CUSTOM_EXTRA_SOUNDS	40
#define	MAX_CUSTOM_JEDI_SOUNDS	40
#define MAX_CUSTOM_DUEL_SOUNDS	40
#define MAX_CUSTOM_CALLOUT_SOUNDS 40

#define	MAX_CUSTOM_SOUNDS	40 //rww - Note that for now these must all be the same, because of the way I am
							   //cycling through them and comparing for custom sounds.

typedef struct clientInfo_s {
	qboolean		infoValid;

	float			colorOverride[3];

	saberInfo_t		saber[MAX_SABERS];
	void* ghoul2Weapons[MAX_SABERS];
	void* ghoul2HolsterWeapons[MAX_SABERS];

	char			saber_name[64];
	char			saber2Name[64];
	char			saberSkinParts[MAX_SABERS][64]; // the saber builder: a built hilt's parts ("sk1" / "sk2")

	char			name[MAX_QPATH];
	char			cleanname[MAX_QPATH];
	team_t			team;
	npcteam_t		npcteam;

	int				duelTeam;

	int				botSkill;		// -1 = not bot, 0-5 = bot

	int				frame;

	vec3_t			color1;
	vec3_t			color2;

	int				icolor1;
	int				icolor2;

	int				score;			// updated by score servercmds
	int				location;		// location index for team mode
	int				health;			// you only get this info about your teammates
	int				armor;
	int				curWeapon;

	int				handicap;
	unsigned int	holsterHide;	// "hh": the guns this player doesn't carry on his body (weapon wheel "Holster")
	int				wins, losses;	// in tourney mode

	int				teamTask;		// task in teamplay (offence/defence)
	qboolean		teamLeader;		// true when this is a team leader

	int				powerups;		// so can display quad/flag status

	int				medkitUsageTime;

	int				breathPuffTime;

	// when clientinfo is changed, the loading of models/skins/sounds
	// can be deferred until you are dead, to prevent hitches in
	// gameplay
	char			modelName[MAX_QPATH];
	char			skinName[MAX_QPATH];
	char			forcePowers[MAX_QPATH];
	char			teamName[MAX_TEAMNAME];

	int				corrTime;

	vec3_t			lastHeadAngles;
	int				lookTime;

	int				brokenLimbs;

	qboolean		deferred;

	qboolean		newAnims;		// true if using the new mission pack animations
	qboolean		fixedlegs;		// true if legs yaw is always the same as torso yaw
	qboolean		fixedtorso;		// true if torso never changes yaw

	vec3_t			headOffset;		// move head in icon views
	//footstep_t		footsteps;
	gender_t		gender;			// from model

	qhandle_t		legsModel;
	qhandle_t		legsSkin;

	qhandle_t		torsoModel;
	qhandle_t		torsoSkin;

	void* ghoul2Model;

	qhandle_t		modelIcon;

	qhandle_t		bolt_rhand;
	qhandle_t		bolt_lhand;

	qhandle_t		bolt_head;

	qhandle_t		bolt_motion;

	qhandle_t		bolt_llumbar;

	qboolean		creatureSkel;	// SJE: own skeleton without the full humanoid bolts (creature / droid): missing bolts point at others
	qboolean		noHandBolt;		// SJE: the model has no *r_hand: no weapon model is drawn on it

	int				siegeIndex;
	int				siegeDesiredTeam;

	sfxHandle_t		sounds[MAX_CUSTOM_SOUNDS];
	sfxHandle_t		combatSounds[MAX_CUSTOM_COMBAT_SOUNDS];
	sfxHandle_t		extraSounds[MAX_CUSTOM_EXTRA_SOUNDS];
	sfxHandle_t		jediSounds[MAX_CUSTOM_JEDI_SOUNDS];
	sfxHandle_t		siegeSounds[MAX_CUSTOM_SIEGE_SOUNDS];
	sfxHandle_t		duelSounds[MAX_CUSTOM_DUEL_SOUNDS];
	sfxHandle_t		calloutSounds[MAX_CUSTOM_CALLOUT_SOUNDS];

	int				legsAnim;
	int				torsoAnim;

	float		facial_blink;		// time before next blink. If a minus value, we are in blink mode
	float		facial_frown;		// time before next frown. If a minus value, we are in frown mode
	float		facial_aux;			// time before next aux. If a minus value, we are in aux mode

	int			superSmoothTime; //do crazy amount of smoothing
	int			saberLockSoundDebounce;  //debounces the saberlock saber noises.

	vec3_t	rgb1;
	vec3_t	rgb2;
	vec3_t	PimpColorFrom[2];
	vec3_t	PimpColorTo[2];
	int		PimpStartTime[2];
	int		PimpEndTime[2];
	vec3_t  ScriptedColors[10][2];
	int		ScriptedTimes[10][2];
	int		ScriptedNum[2]; //number of colors
	int		ScriptedActualNum[2];
	int		ScriptedStartTime[2];
	int		ScriptedEndTime[2];

	//Holster bolts.

	//Primary Saber
	qhandle_t	holster_saber;
	qboolean	saberHolstered;

	//Secondary Saber
	qhandle_t	holster_saber2;
	qboolean	saber2_holstered;

	//Staff Saber
	qhandle_t	holster_staff;
	qboolean	staff_holstered;

	//Primary Blaster
	qhandle_t	holster_blaster;
	int			blaster_holstered;

	//Secondary Blaster
	qhandle_t	holster_blaster2;
	int			blaster2_holstered;

	//Golan Holster
	qhandle_t	holster_golan;
	qboolean	golan_holstered;

	//Launchers
	qhandle_t	holster_launcher;
	int			launcher_holstered;

	//offset bolts
	qhandle_t	bolt_rfemurYZ;  //right hip used for the holster offsetting method
	qhandle_t	bolt_lfemurYZ;	//left hip used for the holster offsetting method

	holster_t	holsterData[MAX_HOLSTER];

	int			saberAttackChainCount;
	int         saberFatigueChainCount;
	int			BlasterAttackChainCount;
	int			blockPoints;
	int			saberAnimLevel;

	forcedata_t	fd;
} clientInfo_t;

//rww - cheap looping sound struct
#define MAX_CG_LOOPSOUNDS 8

typedef struct cgLoopSound_s {
	int entityNum;
	vec3_t origin;
	vec3_t velocity;
	sfxHandle_t sfx;
} cgLoopSound_t;

// centity_t have a direct corespondence with gentity_t in the game, but
// only the entityState_t is directly communicated to the cgame
typedef struct centity_s {
#endif
	// This comment below is correct, but now m_pVehicle is the first thing in bg shared entity, so it goes first. - AReis
	//rww - entstate must be first, to correspond with the bg shared entity structure
	entityState_t currentState; // from cg.frame
#ifdef SP_GAME
	const entityState_t* nextState; // from cg.nextFrame, if available
#else
	playerState_t* playerState;	//ptr to playerstate if applicable (for bg ents)
	Vehicle_t* m_pVehicle; //vehicle data
	void* ghoul2; //g2 instance
	int				localAnimIndex; //index locally (game/cgame) to anim data for this skel
	void* animIndexGhoul2; // players: the ghoul2 instance localAnimIndex was worked out for (CG_PlayerCheckAnimIndex)
	vec3_t			modelScale; //needed for g2 collision

	//from here up must be unified with bgEntity_t -rww

	entityState_t	nextState;		// from cg.nextFrame, if available
#endif
	qboolean interpolate; // true if next is valid to interpolate to
	qboolean currentValid; // true if cg.frame holds this entity

	int muzzleFlashTime; // move to playerEntity?
#ifdef SP_GAME
	int muzzleFlashTimeL; // move to playerEntity?
	int muzzleFlashTimeR; // move to playerEntity?
	qboolean alt_fire; // move to playerEntity?

	int previousEvent;
	//	int				teleportFlag;
	Vehicle_t* m_pVehicle; //vehicle data
#else
	int				previousEvent;
#endif
	//	int				teleportFlag;

	int trailTime; // so missile trails can handle dropped initial packets
#ifdef SP_GAME
	int miscTime;

	playerEntity_t pe;

	//	int				errorTime;		// decay the error from this time
	//	vec3_t			errorOrigin;
	//	vec3_t			errorAngles;

	//	qboolean		extrapolated;	// false if origin / angles is an interpolation
	//	vec3_t			rawOrigin;
	//	vec3_t			rawAngles;

	//	vec3_t			beamEnd;

	// exact interpolated position of entity on this frame
	vec3_t lerpOrigin;
	vec3_t lerpAngles;
	vec3_t renderAngles;
#else
	int				dustTrailTime;
	int				miscTime;

	vec3_t			damageAngles;
	int				damageTime;

	int				snapShotTime;	// last time this entity was found in a snapshot

	playerEntity_t	pe;

	vec3_t			rawAngles;

	vec3_t			beamEnd;

	// exact interpolated position of entity on this frame
	vec3_t			lerpOrigin;
	vec3_t			lerpAngles;
#endif

	vec3_t			predictionErrorOffset;
	int				predictionErrorTime;

#ifdef SP_GAME
	//for ET_PLAYERS, the actual angles it was rendered at- should be used by any getboltmatrix calls after CG_Player
	vec3_t renderOrigin;
	int renderTime;
	// 2026-12-22: ... and where its model was put, and the cg.time of it. A ragdoll, a held body that swings, a scaled
	// one is not drawn at lerpOrigin (wp_saber.cpp WP_SaberBodyBoneFrame)

	float rotValue; //rotation increment for repeater effect

	int snapShotTime;

	vec3_t damageAngles;
	int damageTime;

	//Pointer to corresponding gentity
	gentity_t* gent;
#else
#if 0
	//add up bone offsets until next client frame before adding them in
	qboolean		hasRagOffset;
	vec3_t			ragOffsets;
	int				ragOffsetTime;
#endif

	vec3_t			ragLastOrigin;
	int				ragLastOriginTime;

	qboolean		noLumbar; //if true only do anims and things on model_root instead of lower_lumbar, this will be the case for some NPCs.
	qboolean		noFace;

	//For keeping track of the current surface status in relation to the entitystate surface fields.
	int				npcLocalSurfOn;
	int				npcLocalSurfOff;
	int				npcSkinModelIndex; // the model entry ("model.glm*skin") the NPC's ghoul2 has its skin from (SET_SKIN)

	int				eventAnimIndex;

	clientInfo_t* npcClient; //dynamically allocated - always free it, and never stomp over it.

	int				weapon;

	void* ghoul2weapon; //rww - pointer to ghoul2 instance of the current 3rd person weapon
	void* ghoul2weapon2;//[DualPistols]

	float			radius;
	int				boltInfo;

	//sometimes used as a bolt index, but these values are also used as generic values for clientside entities
	//at times
	int				bolt1;
	int				bolt2;
	int				bolt3;
	int				bolt4;

	float			bodyHeight;

	int				torsoBolt;

	vec3_t			turAngles;

	vec3_t			frame_minus1;
	vec3_t			frame_minus2;

	int				frame_minus1_refreshed;
	int				frame_minus2_refreshed;

	void* frame_hold; //pointer to a ghoul2 instance

	int				frame_hold_time;
	int				frame_hold_refreshed;

	void* grip_arm; //pointer to a ghoul2 instance

	int				trickAlpha;
	int				trickAlphaTime;

	int				teamPowerEffectTime;
	int				teamPowerType; //0 regen, 1 heal, 2 drain, 3 absorb

	qboolean		isRagging;
	qboolean		ownerRagging;
	int				overridingBones;

	int				bodyFadeTime;
	int				repulseFadeTime;	// the Force Repulse blast refraction (CG_ForceRepulseRefraction's timer)
	vec3_t			pushEffectOrigin;

	cgLoopSound_t	loopingSound[MAX_CG_LOOPSOUNDS];
	int				numLoopingSounds;

	int				serverSaberHitIndex;
	int				serverSaberHitTime;
	qboolean		serverSaberFleshImpact; //true if flesh, false if anything else.

	qboolean		ikStatus;

	qboolean		saberWasInFlight;
	qboolean		scepterModel;	// Ragnos' scepter (EF2_SCEPTER) is in ghoul2 slot 2, her left hand (CG_ScepterUpdate)
	int				scepterAnim;	// the torso anim its effects were last started for
	int				scepterFxTime;	// when its beam effect is renewed
	qboolean		saberBlasterPistol; // SS_BLASTER (2026-10-14): the left hand pistol model is in ghoul2 slot 2
	int				saberBlasterArmState; // SS_BLASTER gun arm pose set on lhumerus (item 404): 0 none, 1 low, 2 aim
	int				saberBlasterArmTime; // when it was set
	int				saberBlasterAimUntil; // the arm aims until then
	int				saberBlasterTorsoKey; // torso anim | restart flip last seen (a new shot anim)

	float			smoothYaw;

	int				uncloaking;
	qboolean		cloaked;

	int				vChatTime;

	qboolean		bobaInit;

	int				bolt_jet1;
	int				bolt_jet2;

	int				weapons;
	int				AmbTorsoTimer;
	int				AmbLegsTimer;
	int			    fx_time;		// timer for beam in/out effects.

	int			    saberAttackChainCount;
	int             saberFatigueChainCount;
	int			    BlasterAttackChainCount;
#endif

	int shieldHitTime;
	int shieldRechargeTime;
	int muzzleOverheatTime;

#ifdef SP_GAME
};

using centity_t = centity_s;

//======================================================================

// local entities are created as a result of events or predicted actions,
// and live independently from all server transmitted entities

using markPoly_t = struct markPoly_s
{
	markPoly_s* prevMark, * nextMark;
#else
	int				unsphereshielding;
	qboolean		sphereshielded;

	int				unoverloading;
	qboolean		overloaded;

	// the body's shadow settings of the last frame, for the holstered weapons (CG_HolsteredWeaponRender runs
	// before CG_Player works them out)
	float			bodyShadowPlane;
	int				bodyShadowRenderfx;

	// 2026-12-22: where a player / NPC model was drawn last (the ragdoll's place, the held body's swing in it) and the
	// cg.time of it: what sticks in the body goes by it (cg_ents.c CG_SaberBodyStickPlace)
	vec3_t			drawnOrigin;
	vec3_t			drawnAngles;
	int				drawnTime;

	// 2026-12-22: his eyes and where they look, from the head as it was drawn last (SP's renderInfo.eyePoint and
	// eyeAngles): kept for one who has a look target and for one who is looked at (CG_KeepEyes)
	vec3_t			eyePoint;
	vec3_t			eyeAngles;
	int				eyeTime;		// cg.time they were taken, 0 = never
	int				eyeWantedTime;	// someone looks at him until then

	// a thrown saber stuck in a body (CG_SaberBodyStickPlace): the hilt and the blade direction in the body's chest
	// bone axes, taken on the first frame it is seen stuck
	int				saberBodyStickIn;	// the body, and the throw (angles2), the two below were made for
	vec3_t			saberBodyStickThrow;
	qboolean		saberBodyStickSet;
	vec3_t			saberBodyStickOfs;
	vec3_t			saberBodyStickDir;
	qboolean		saberStuckNoRag;	// a thrown saber is (was) stuck in this body: a normal death, no ragdoll (DH 2026-11-01)

	// a gun's shot (CG_MissileFromMuzzle): drawn leaving the shooter's gun muzzle, blending into its real path
	int				muzzleOfsTrTime;	// the shot (its trajectory start) the offset was taken for
	vec3_t			muzzleOfs;			// gun muzzle - where the shot was first drawn
	int				muzzleSeenTime;		// cg.time the shot was first drawn (0 = not drawn from a muzzle)

	// saber slice cuts on this body or piece (cg_players.c CG_SaberSliceApply), in the anchor bones' space
	int				saberSliceCount;
	int				saberSliceBone[MAX_SABER_SLICES];	// SABERSLICE_BONE_*
	float			saberSlicePlane[MAX_SABER_SLICES][4];
	float			saberSliceOwned[MAX_SABER_SLICES][2];	// who goes with each cut's cut-away side, as the server decided at the cut (0 0: not decided)
	int				saberSliceOrder[MAX_SABER_SLICES];	// which of its body's cuts each one is (the server's piece s.frame - 1; an older server: as we saw them)
	int				saberSliceTime[MAX_SABER_SLICES];	// cg.time of each cut (the cut face cools down)
	int				saberSliceInvert;					// bit i: this is the cut-off piece of cut i
	int				saberSliceFxTime;					// next ember puff
	int				saberSliceSpawnTime;				// piece: cg.time it was first drawn
	// SJE 2026-12-02: a piece turns around its cut bone (saberSliceAnchorBolt, model space) and ragdolls once it
	// has come to rest (cg_players.c CG_SaberSlicePiece)
	int				saberSliceAnchorBolt;				// -1 none
	int				saberSliceRestTime;					// cg.time the piece last moved
	vec3_t			saberSliceRestOrg;
	int				saberSliceRagTime;					// cg.time the ragdoll started, 0 = not yet
	vec3_t			saberSliceRagOrg;					// where it ragdolls (the model's origin)
	vec3_t			saberSliceRagAngles;
	int				saberSliceRagStart;					// the settle anim's frames
	int				saberSliceRagEnd;
	void* saberSliceGhoul2;					// the ghoul2 instance the cuts belong to
} centity_t;

//======================================================================

// local entities are created as a result of events or predicted actions,
// and live independently from all server transmitted entities

typedef struct markPoly_s {
	struct markPoly_s* prevMark, * nextMark;
#endif
	int time;
	qhandle_t markShader;
	qboolean alphaFade; // fade alpha instead of rgb
	float color[4];
	poly_t poly;
	polyVert_t verts[MAX_VERTS_ON_POLY];
#ifdef SP_GAME
};

using leType_t = enum
{
	LE_MARK,
	LE_FADE_MODEL,
#else
} markPoly_t;

typedef enum {
	LE_MARK,
	LE_EXPLOSION,
	LE_SPRITE_EXPLOSION,
#endif
	LE_FADE_SCALE_MODEL, // currently only for Demp2 shock sphere
	// currently only for Demp2 shock sphere
	LE_FRAGMENT,
	LE_PUFF,
#ifdef SP_GAME
	LE_FADE_RGB,
	LE_LIGHT,
	LE_LINE,
	LE_QUAD,
	LE_SPRITE,
};

using leFlag_t = enum
{
#else
	LE_MOVE_SCALE_FADE,
	LE_FALL_SCALE_FADE,
	LE_FADE_RGB,
	LE_SCALE_FADE,
	LE_SCOREPLUM,
	LE_OLINE,
	LE_SHOWREFENTITY,
	LE_LINE
} leType_t;

typedef enum {
#endif
	LEF_PUFF_DONT_SCALE = 0x0001,			// do not scale size over time
	// do not scale size over time
	LEF_TUMBLE = 0x0002,			// tumble over time, used for ejecting shells
	// tumble over time, used for ejecting shells
	LEF_FADE_RGB = 0x0004,			// explicitly fade
#ifdef SP_GAME
	// explicitly fade
	LEF_NO_RANDOM_ROTATE = 0x0008 // MakeExplosion adds random rotate which could be bad in some cases
};

using leBounceSound_t = enum
{
	LEBS_NONE,
	LEBS_METAL,
	LEBS_ROCK
}; // fragment local entities can make sounds on impacts

using localEntity_t = struct localEntity_s
{
	localEntity_s* prev, * next;
#else
	LEF_NO_RANDOM_ROTATE = 0x0008			// MakeExplosion adds random rotate which could be bad in some cases
} leFlag_t;

typedef enum {
	LEMT_NONE,
	LEMT_BURN,
	LEMT_BLOOD
} leMarkType_t;			// fragment local entities can leave marks on walls

typedef enum {
	LEBS_NONE,
	LEBS_BLOOD,
	LEBS_BRASS,
	LEBS_METAL,
	LEBS_ROCK
} leBounceSoundType_t;	// fragment local entities can make sounds on impacts

typedef struct localEntity_s {
	struct localEntity_s* prev, * next;
#endif
	leType_t leType;
	int leFlags;

	int startTime;
	int endTime;
#ifndef SP_GAME
	int				fadeInTime;
#endif

	float lifeRate; // 1.0 / (endTime - startTime)

	trajectory_t pos;
	trajectory_t angles;

	float bounceFactor; // 0.0 = no bounce, 1.0 = perfect

#ifdef SP_GAME
	float alpha;
	float dalpha;
#else
	int				bounceSound;		// optional sound index to play upon bounce

	float			alpha;
	float			dalpha;

	int				forceAlpha;
#endif

	float color[4];

	float radius;

	float light;
	vec3_t lightColor;

#ifdef SP_GAME
	leBounceSound_t leBounceSoundType;

	refEntity_t refEntity;
	int ownerGentNum;
};

//======================================================================

// each IT_* item has an associated itemInfo_t
// that constains media references necessary to present the
// item and its effects
using itemInfo_t = struct
{
	qboolean registered;
	qhandle_t models;
	qhandle_t icon;
};

using powerupInfo_t = struct
{
	int itemNum;
};

constexpr auto CG_OVERRIDE_3RD_PERSON_ENT = 0x00000001; // override the 3rd person entity for this frame
constexpr auto CG_OVERRIDE_3RD_PERSON_RNG = 0x00000002; // override the 3rd person entity for this frame, but only for a random number of frames
constexpr auto CG_OVERRIDE_3RD_PERSON_ANG = 0x00000004; // override the 3rd person entity for this frame, but only for a random number of frames, and with a random angle
constexpr auto CG_OVERRIDE_3RD_PERSON_VOF = 0x00000008; // override the 3rd person entity for this frame, but only for a random number of frames, and with a random vertical offset
constexpr auto CG_OVERRIDE_3RD_PERSON_POF = 0x00000010; // override the 3rd person entity for this frame, but only for a random number of frames, and with a random pitch offset
constexpr auto CG_OVERRIDE_3RD_PERSON_CDP = 0x00000020; // override the 3rd person entity for this frame, but only for a random number of frames, and with a random camera damp
constexpr auto CG_OVERRIDE_3RD_PERSON_APH = 0x00000040; // override the 3rd person entity for this frame, but only for a random number of frames, and with a random alpha
constexpr auto CG_OVERRIDE_3RD_PERSON_HOF = 0x00000080; // override the 3rd person entity for this frame, but only for a random number of frames, and with a random horizontal offset
constexpr auto CG_OVERRIDE_FOV = 0x00000100;
constexpr auto CG_OVERRIDE_3RD_PERSON_TDP = 0x00000200; // override the 3rd person target damp

using overrides_t = struct
{
	//NOTE: these probably get cleared in save/load!!!
	int active; //bit-flag field of which overrides are active
	int thirdPersonEntity; //who to center on
	float thirdPersonRange; //how far to be from them
	float thirdPersonAngle; //what angle to look at them from
	float thirdPersonVertOffset; //how high to be above them
	float thirdPersonPitchOffset; //what offset pitch to apply the the camera view
	float thirdPersonCameraDamp; //how tightly to move the camera pos behind the player
	float thirdPersonTargetDamp; //how tightly to move the camera pos behind the player
	float thirdPersonHorzOffset; //NOTE: could put Alpha and HorzOffset and the target & camera damps, but no-one is trying to override those, so... YES WE ARE
	float thirdPersonAlpha; //how tightly to move the camera pos behind the player
	float fov; //what fov to use
	//NOTE: could put Alpha and HorzOffset and the target & camera damps, but no-one is trying to override those, so...
};

//======================================================================

// all cg.stepTime, cg.duckTime, cg.landTime, etc are set to cg.time when the action
// occurs, and they will have visible effects for #define STEP_TIME or whatever msec after

using cg_t = struct
{
	int clientFrame; // incremented each frame
#else
	leMarkType_t		leMarkType;		// mark to leave on fragment impact
	leBounceSoundType_t	leBounceSoundType;

	union {
		struct {
			float radius;
			float dradius;
			vec3_t startRGB;
			vec3_t dRGB;
		} sprite;
		struct {
			float width;
			float dwidth;
			float length;
			float dlength;
			vec3_t startRGB;
			vec3_t dRGB;
		} trail;
		struct {
			float width;
			float dwidth;
			// Below are bezier specific.
			vec3_t			control1;				// initial position of control points
			vec3_t			control2;
			vec3_t			control1_velocity;		// initial velocity of control points
			vec3_t			control2_velocity;
			vec3_t			control1_acceleration;	// constant acceleration of control points
			vec3_t			control2_acceleration;
		} line;
		struct {
			float width;
			float dwidth;
			float width2;
			float dwidth2;
			vec3_t startRGB;
			vec3_t dRGB;
		} line2;
		struct {
			float width;
			float dwidth;
			float width2;
			float dwidth2;
			float height;
			float dheight;
		} cylinder;
		struct {
			float width;
			float dwidth;
		} electricity;
		struct
		{
			// fight the power! open and close brackets in the same column!
			float radius;
			float dradius;
			qboolean(*thinkFn)(struct localEntity_s* le);
			vec3_t	dir;	// magnitude is 1, but this is oldpos - newpos right before the
			//particle is sent to the renderer
// may want to add something like particle::localEntity_s *le (for the particle's think fn)
		} particle;
		struct
		{
			qboolean	dontDie;
			vec3_t		dir;
			float		variance;
			int			delay;
			int			nextthink;
			qboolean(*thinkFn)(struct localEntity_s* le);
			int			data1;
			int			data2;
		} spawner;
		struct
		{
			float radius;
		} fragment;
	} data;

	refEntity_t		refEntity;
} localEntity_t;

//======================================================================

typedef struct score_s {
	int				client;
	int				score;
	int				ping;
	int				time;
	int				scoreFlags;
	int				powerUps;
	int				accuracy;
	int				impressiveCount;
	int				excellentCount;
	int				gauntletCount;
	int				defendCount;
	int				assistCount;
	int				captures;
	qboolean	perfect;
	int				team;
} score_t;

// each WP_* weapon enum has an associated weaponInfo_t
// that contains media references necessary to present the
// weapon and its effects
typedef struct weaponInfo_s {
	qboolean		registered;
	gitem_t* item;

	qhandle_t		handsModel;			// the hands don't actually draw, they just position the weapon
	qhandle_t		weaponModel;		// this is the pickup model
	qhandle_t		viewModel;			// this is the in-view model used by the player
	qhandle_t		barrelModel;
	qhandle_t		flashModel;

	vec3_t			weaponMidpoint;		// so it will rotate centered instead of by tag

	float			flashDlight;
	vec3_t			flashDlightColor;

	qhandle_t		weaponIcon;
	qhandle_t		ammoIcon;

	qhandle_t		ammoModel;

	sfxHandle_t		flashSound[4];		// fast firing weapons randomly choose
	sfxHandle_t		firingSound;
	sfxHandle_t		chargeSound;
	fxHandle_t		muzzleEffect;
	qhandle_t		missileModel;
	sfxHandle_t		missileSound;
	void			(*missileTrailFunc)(centity_t*, const struct weaponInfo_s* wi);
	float			missileDlight;
	vec3_t			missileDlightColor;
	int				missileRenderfx;
	sfxHandle_t		missilehit_sound;

	sfxHandle_t		altFlashSound[4];
	sfxHandle_t		altFiringSound;
	sfxHandle_t		altChargeSound;
	fxHandle_t		altMuzzleEffect;
	qhandle_t		altMissileModel;
	sfxHandle_t		altMissileSound;
	void			(*altMissileTrailFunc)(centity_t*, const struct weaponInfo_s* wi);
	float			altMissileDlight;
	vec3_t			altMissileDlightColor;
	int				altMissileRenderfx;
	sfxHandle_t		altMissilehit_sound;

	sfxHandle_t		selectSound;

	sfxHandle_t		readySound;
	float			trailRadius;
	float			wiTrailTime;

	fxHandle_t		mOverloadMuzzleEffect;
	fxHandle_t		mOverloadMuzzleEffect2;
	fxHandle_t		mOverloadMuzzleEffect3;
} weaponInfo_t;

// each IT_* item has an associated itemInfo_t
// that constains media references necessary to present the
// item and its effects
typedef struct itemInfo_s {
	qboolean		registered;
	qhandle_t		models[MAX_ITEM_MODELS];
	qhandle_t		icon;
	/*
	Ghoul2 Insert Start
	*/
	void* g2Models[MAX_ITEM_MODELS];
	float			radius[MAX_ITEM_MODELS];
	/*
	Ghoul2 Insert End
	*/
} itemInfo_t;

typedef struct powerupInfo_s {
	int				itemNum;
} powerupInfo_t;

#define MAX_SKULLTRAIL		10

typedef struct skulltrail_s {
	vec3_t positions[MAX_SKULLTRAIL];
	int numpositions;
} skulltrail_t;

#define MAX_REWARDSTACK		10
#define MAX_SOUNDBUFFER		20

//======================================================================

// all cg.stepTime, cg.duckTime, cg.landTime, etc are set to cg.time when the action
// occurs, and they will have visible effects for #define STEP_TIME or whatever msec after

#define MAX_PREDICTED_EVENTS	16

#define	MAX_CHATBOX_ITEMS		5
typedef struct chatBoxItem_s
{
	char	string[MAX_SAY_TEXT];
	int		time;
	int		lines;
} chatBoxItem_t;

typedef struct cg_s {
	int			clientFrame;		// incremented each frame

	int			clientNum;

	qboolean	demoPlayback;
#endif

	qboolean levelShot; // taking a level menu screenshot
#ifndef SP_GAME
	int			deferredPlayerLoading;
	qboolean	loading;			// don't defer players at initial startup
	qboolean	intermissionStarted;	// don't play voice rewards, because game will end shortly
#endif

	// there are only one or two snapshot_t that are relevent at a time
	int latestSnapshotNum; // the number of snapshots the client system has received
	int latestSnapshotTime; // the time from latestSnapshotNum, so we don't need to read the snapshot yet
#ifdef SP_GAME
	int processedSnapshotNum; // the number of snapshots cgame has requested
#endif
	snapshot_t* snap; // cg.snap->serverTime <= cg.time
	snapshot_t* nextSnap; // cg.nextSnap->serverTime > cg.time, or NULL
	//	snapshot_t	activeSnapshots[2];

	float		frameInterpolation;	// (float)( cg.time - cg.frame->serverTime ) / (cg.nextFrame->serverTime - cg.frame->serverTime)

#ifndef SP_GAME
	qboolean	mMapChange;
#endif
	// (float)( cg.time - cg.frame->serverTime ) / (cg.nextFrame->serverTime - cg.frame->serverTime)

	qboolean thisFrameTeleport;
	qboolean nextFrameTeleport;

	int frametime; // cg.time - cg.oldTime

	int time; // this is the time value that the client
	// is rendering at.
	int oldTime; // time at last frame, used for missile trails and prediction checking

#ifndef SP_GAME
	int			physicsTime;	// either cg.snap->time or cg.nextSnap->time
#endif

	int timelimitWarnings; // 5 min, 1 min, overtime
#ifndef SP_GAME
	int			fraglimitWarnings;

	qboolean	mapRestart;			// set on a map restart to set back the weapon

	qboolean	mInRMG; //rwwRMG - added
	qboolean	mRMGWeather; //rwwRMG - added
#endif

	qboolean renderingThirdPerson; // during deaths, chasecams, etc

	// prediction state
	qboolean hyperspace; // true if prediction has hit a trigger_teleport
	playerState_t predictedPlayerState;
#ifndef SP_GAME
	playerState_t	predictedVehicleState;
#endif
	//playerState_t	predictedVehicleState;
	qboolean validPPS; // clear until the first call to CG_PredictPlayerState
	int predictedErrorTime;
	vec3_t predictedError;

#ifndef SP_GAME
	int			eventSequence;
	int			predictableEvents[MAX_PREDICTED_EVENTS];
#endif

	float stepChange; // for stair up smoothing
	int stepTime;

	float duckChange; // for duck viewheight smoothing
	int duckTime;

	float landChange; // for landing hard
	int landTime;

	// input state sent to server
	int weaponSelect;

#ifdef SP_GAME
	int saberAnimLevelPending;

	// auto rotating items
	vec3_t autoAngles;
	vec3_t autoAxis[3];
	vec3_t autoAnglesFast;
	vec3_t autoAxisFast[3];

	// view rendering
	refdef_t refdef;
	vec3_t refdefViewAngles; // will be converted to refdef.viewaxis

	// zoom key
	int zoomMode; // 0 - not zoomed, 1 - binoculars, 2 - disruptor weapon
	int zoomDir; // -1, 1
	int zoomTime;
	qboolean zoomLocked;

	// gonk use
	int batteryChargeTime;

	// FIXME:
	int forceCrosshairStartTime;
	int forceCrosshairEndTime;

	// information screen text during loading
	char infoScreenText[MAX_STRING_CHARS];

	// centerprinting
	int centerPrintTime;
#else
	int			forceSelect;
	int			itemSelect;
	qboolean	laGoggles; // Missions: my light amp goggles are on (cg_servercmds.c "lagoggles", cg_draw.c)

	// auto rotating items
	vec3_t		autoAngles;
	matrix3_t	autoAxis;
	vec3_t		autoAnglesFast;
	matrix3_t	autoAxisFast;

	// view rendering
	refdef_t	refdef;

	// zoom key
	qboolean	zoomed;
	int			zoomTime;
	float		zoomSensitivity;

	// information screen text during loading
	char		infoScreenText[MAX_STRING_CHARS];

	// scoreboard
	int			scoresRequestTime;
	int			numScores;
	int			selectedScore;
	int			teamScores[2];
	score_t		scores[MAX_CLIENTS];
	qboolean	showScores;
	qboolean	scoreBoardShowing;
	int			scoreFadeTime;
	char		killerName[MAX_NETNAME];
	char			spectatorList[MAX_STRING_CHARS];		// list of names
	int				spectatorLen;												// length of list
	float			spectatorWidth;											// width in device units
	int				spectatorTime;											// next time to offset
	int				spectatorPaintX;										// current paint x
	int				spectatorPaintX2;										// current paint x
	int				spectatorOffset;										// current offset from start
	int				spectatorPaintLen; 									// current offset from start

	// skull trails
	skulltrail_t	skulltrails[MAX_CLIENTS];

	// centerprinting
	int			centerPrintTime;
	int			centerPrintCharWidth;
#endif
	int centerPrintY;
	char centerPrint[1024];
	int centerPrintLines;

#ifdef SP_GAME
	// Scrolling text, caption text and LCARS text use this
	char printText[MAX_PRINTTEXT][128];
	int printTextY;

	char captionText[MAX_CAPTIONTEXT][256/*128*/]; // bosted for taiwanese squealy radio static speech in kejim post
	int captionTextY;

	int scrollTextLines; // Number of lines being printed
	int scrollTextTime;

	int captionNextTextTime;
	int captionTextCurrentLine;
	int captionTextTime;
	int captionLetterTime;

	// For flashing health armor counter
	int oldhealth;
	int oldHealthTime;
	int oldarmor;
	int oldArmorTime;
#endif
	int oldammo;
	int oldAmmoTime;

	// low ammo warning state
	int lowAmmoWarning; // 1 = low, 2 = empty

#ifdef SP_GAME
	// reward medals
	int rewardTime;
	int rewardCount;
#else
	// kill timers for carnage reward
	int			lastKillTime;
#endif

	// crosshair client ID
	int crosshairclientNum; //who you're looking at
	int crosshairClientTime; //last time you looked at them

#ifdef SP_GAME
	// powerup active flashing
	int powerupActive;
	int powerupTime;

	//==========================
	int creditsStart;
#else
	int			crosshairVehNum;
	int			crosshairVehTime;

	// powerup active flashing
	int			powerupActive;
	int			powerupTime;

	// attacking player
	int			attackerTime;
	int			voiceTime;

	// reward medals
	int			rewardStack;
	int			rewardTime;
	int			rewardCount[MAX_REWARDSTACK];
	qhandle_t	rewardShader[MAX_REWARDSTACK];
	qhandle_t	rewardSound[MAX_REWARDSTACK];

	// sound buffer mainly for announcer sounds
	int			soundBufferIn;
	int			soundBufferOut;
	int			soundTime;
	qhandle_t	soundBuffer[MAX_SOUNDBUFFER];

	// for voice chat buffer
	int			voiceChatTime;
	int			voiceChatBufferIn;
	int			voiceChatBufferOut;

	// warmup countdown
	int			warmup;
	int			warmupCount;
#endif

	//==========================

	int itemPickup;
	int itemPickupTime;
	int itemPickupBlendTime; // the pulse around the crosshair is timed seperately

#ifdef SP_GAME
	float iconHUDPercent; // How far into opening sequence the icon HUD is
	int iconSelectTime; // How long the Icon HUD has been active
	qboolean iconHUDActive;

	int DataPadInventorySelect; // Current inventory item chosen on Data Pad
	int DataPadWeaponSelect; // Current weapon item chosen on Data Pad
	int DataPadforcepowerSelect; // Current force power chosen on Data Pad

	qboolean messageLitActive; // Flag to show of message lite is active
#else
	int			forceCrosshairStartTime;	// the force hint round the crosshair fades in from here ...
	int			forceCrosshairEndTime;		// ... and out from here (as SP's cg_draw.cpp, 2026-12-12)
#endif

	int weaponSelectTime;
	int weaponAnimation;
	int weaponAnimationTime;

#ifdef SP_GAME
	int inventorySelect; // Current inventory item chosen
	int inventorySelectTime;

	int forcepowerSelect; // Current force power chosen
	int forcepowerSelectTime;
#endif

	// blend blobs
	float damageTime;
	float damageX, damageY, damageValue;

	// status bar head
	float headYaw;
	float headEndPitch;
	float headEndYaw;
	int headEndTime;
	float headStartPitch;
	float headStartYaw;
	int headStartTime;

#ifdef SP_GAME
	int loadLCARSStage;

	int missionInfoFlashTime;
	qboolean missionStatusShow;
	int missionStatusDeadTime;
#else
	// view movement
	float		v_dmg_time;
	float		v_dmg_pitch;
	float		v_dmg_roll;

	vec3_t		kick_angles;	// weapon kicks
	int			kick_time;
	vec3_t		kick_origin;

	// temp working variables for player view
	float		bobfracsin;
	int			bobcycle;
	float		xyspeed;
	int     nextOrbitTime;

	//qboolean cameraMode;		// if rendering from a loaded camera
	int			loadLCARSStage;
#endif

	int mishapHUDTotalFlashTime;
	int mishapHUDNextFlashTime;
	qboolean mishapHUDActive;

	int forceHUDTotalFlashTime;
	int forceHUDNextFlashTime;
	qboolean forceHUDActive; // Flag to show force hud is off/on

#ifndef SP_GAME
	qboolean messageLitActive; // Flag to show of message lite is active
#endif

	int blockHUDTotalFlashTime;
	int blockHUDNextFlashTime;
	qboolean blockHUDActive;

#ifdef SP_GAME
	qboolean missionFailedScreen; // qtrue if opened

	int weaponPickupTextTime;

	int VHUDFlashTime;
	qboolean VHUDTurboFlag;
	int HUDTickFlashTime;
#else
	// development tool
	refEntity_t		testModelEntity;
	char			testModelName[MAX_QPATH];
	qboolean		testGun;

	int			VHUDFlashTime;
	qboolean	VHUDTurboFlag;

	// HUD stuff
	float			HUDTickFlashTime;
#endif
	qboolean HUDArmorFlag;
	qboolean HUDHealthFlag;

#ifdef SP_GAME
	// view movement
	float v_dmg_time;
	float v_dmg_pitch;
	float v_dmg_roll;

	int wonkyTime; // when interrogator gets you, wonky time controls "drugged" camera view.
	int stunnedTime;

	vec3_t kick_angles; // weapon kicks
	int kick_time; // when the kick happened, so it gets reduced over time

	// temp working variables for player view
	float bobfracsin;
	int bobcycle;
	float xyspeed;

	// development tool
	char testModelName[MAX_QPATH];
#else
	qboolean		iconHUDActive;
	float			iconHUDPercent;
	float			iconSelectTime;
	float			invenSelectTime;
	float			forceSelectTime;

	vec3_t			lastFPFlashPoint;
#endif
	/*
	Ghoul2 Insert Start
	*/
	int testModel;
	// had to be moved so we wouldn't wipe these out with the memset - these have STL in them and shouldn't be cleared that way
	snapshot_t activeSnapshots[2];
#ifdef SP_GAME
	refEntity_t testModelEntity;
	/*
	Ghoul2 Insert End
	*/
	overrides_t overrides; //for overriding certain third-person camera properties
#else
	/*
	Ghoul2 Insert End
	*/

	// used for communication with the engine
	union {
		char						raw[MAX_CG_SHARED_BUFFER_SIZE];
		TCGPointContents			pointContents;
		TCGVectorData				vectorData;
		TCGGetBoltData				getBoltData;
		TCGTrace					trace;
		TCGG2Mark					g2Mark;
		TCGImpactMark				impactMark;
		ragCallbackDebugBox_t		rcbDebugBox;
		ragCallbackDebugLine_t		rcbDebugLine;
		ragCallbackBoneSnap_t		rcbBoneSnap;
		ragCallbackBoneInSolid_t	rcbBoneInSolid;
		ragCallbackTraceLine_t		rcbTraceLine;
		TCGMiscEnt					miscEnt;
		TCGIncomingConsoleCommand	icc;
		autoMapInput_t				autoMapInput;
		TCGCameraShake				cameraShake;
	} sharedBuffer;
#endif

	short radarEntityCount;
	short radarEntities[128];

	short bracketedEntityCount;
#ifdef SP_GAME
	short bracketedEntities[64];
};

constexpr auto MAX_SHOWPOWERS = 24;
extern int showPowers[MAX_SHOWPOWERS];
extern const char* showPowersName[MAX_SHOWPOWERS];
extern int force_icons[NUM_FORCE_POWERS];
constexpr auto MAX_DPSHOWPOWERS = 28;

void Weapon_HookThink(gentity_t* ent);
void Weapon_HookFree(gentity_t* ent);
void Weapon_StunFree(gentity_t* ent);
void Weapon_StunThink(gentity_t* ent);

//==============================================================================

using screengraphics_s = struct
{
	int type; // STRING or GRAPHIC
	float timer; // When it changes
	int x; // X position
	int y; // Y positon
	int width; // Graphic width
	int height; // Graphic height
	char* file; // File name of graphic/ text if STRING
	int ingameEnum; // Index to ingame_text[]
	qhandle_t graphic; // Handle of graphic if GRAPHIC
	int min; //
	int max;
	int target; // Final value
	int inc;
	int style;
	int color; // Normal color
	void* pointer; // To an address
};

extern cg_t cg;
// Counts the runs of CG_Init (2026-12-20). The SP game DLL, with the cgame in it, stays loaded over a vid_restart, so a
// function's static keeps its value while the new renderer numbers its shaders and models anew: a handle kept in a
// static is another shader's afterwards (the droid wreck smoke was drawn with a lamp texture of the map). Whoever
// keeps a handle outside cgs.media compares this with the value it registered at and registers again when they differ.
extern int cg_mediaEpoch;
#else
	short				bracketedEntities[MAX_CLIENTS + 16];

	float				distanceCull;

	chatBoxItem_t		chatItems[MAX_CHATBOX_ITEMS];
	int					chatItemActive;

#if 0
	int					snapshotTimeoutTime;
#endif

	qboolean spawning;
	int	numSpawnVars;
	char* spawnVars[MAX_SPAWN_VARS][2];	// key / value pairs
	int numSpawnVarChars;
	char spawnVarChars[MAX_SPAWN_VARS_CHARS];

	int			wonkyTime;		// when interrogator gets you, wonky time controls "drugged" camera view.
	int			stunnedTime;
	int			batteryChargeTime;

	int			hitmarkerLastTime;
} cg_t;

#define MAX_TICS	14

typedef struct forceTicPos_s
{
	int				x;
	int				y;
	int				width;
	int				height;
	char* file;
	qhandle_t		tic;
} forceTicPos_t;
extern forceTicPos_t forceTicPos[];
extern forceTicPos_t ammoTicPos[];
extern forceTicPos_t JK2forceTicPos[];
extern forceTicPos_t JK2ammoTicPos[];

typedef struct cgscreffects_s
{
	float		music_volume_multiplier;
	int			music_volume_time;
	qboolean	music_volume_set;
} cgscreffects_t;

extern cgscreffects_t cgScreenEffects;

void CGCam_BlockShake(float intensity, int duration);
void CGCam_Shake(float intensity, int duration);
void CGCam_SetMusicMult(float multiplier, int duration);

enum
{
	CHUNK_METAL1 = 0,
	CHUNK_METAL2,
	CHUNK_ROCK1,
	CHUNK_ROCK2,
	CHUNK_ROCK3,
	CHUNK_CRATE1,
	CHUNK_CRATE2,
	CHUNK_WHITE_METAL,
	NUM_CHUNK_TYPES
};
#define NUM_CHUNK_MODELS	4

// all of the model, shader, and sound references that are
// loaded at gamestate time are stored in cgMedia_t
// Other media that can be tied to clients, weapons, or items are
// stored in the clientInfo_t, itemInfo_t, weaponInfo_t, and powerupInfo_t
typedef struct cgMedia_s {
	qhandle_t	charsetShader;
	qhandle_t	whiteShader;

	qhandle_t	loadBarLED;
	qhandle_t	loadBarLEDCap;
	qhandle_t	loadBarLEDSurround;

	qhandle_t	bryarFrontFlash;
	qhandle_t	greenFrontFlash;
	qhandle_t	lightningFlash;

	qhandle_t	itemHoloModel;
	qhandle_t	redFlagModel;
	qhandle_t	blueFlagModel;

	qhandle_t	teamStatusBar;

	qhandle_t	deferShader;

	qhandle_t	radarShader;
	qhandle_t	radarScanShader;

	qhandle_t	siegeItemShader;
	qhandle_t	mAutomapPlayerIcon;
	qhandle_t	mAutomapRocketIcon;

	qhandle_t	wireframeAutomapFrame_left;
	qhandle_t	wireframeAutomapFrame_right;
	qhandle_t	wireframeAutomapFrame_top;
	qhandle_t	wireframeAutomapFrame_bottom;

	//Chunks
	qhandle_t	chunkModels[NUM_CHUNK_TYPES][4];
	sfxHandle_t	chunkSound;
	sfxHandle_t	grateSound;
	sfxHandle_t	rockBreakSound;
	sfxHandle_t	rockBounceSound[2];
	sfxHandle_t	metalBounceSound[2];
	sfxHandle_t	glassChunkSound;
	sfxHandle_t	crateBreakSound[2];

	qhandle_t	hackerIconShader;

	// Saber shaders
	//-----------------------------
	qhandle_t	forceCoronaShader;

	qhandle_t	redSaberGlowShader;
	qhandle_t	redSaberCoreShader;
	qhandle_t	orangeSaberGlowShader;
	qhandle_t	orangeSaberCoreShader;
	qhandle_t	yellowSaberGlowShader;
	qhandle_t	yellowSaberCoreShader;
	qhandle_t	greenSaberGlowShader;
	qhandle_t	greenSaberCoreShader;
	qhandle_t	blueSaberGlowShader;
	qhandle_t	blueSaberCoreShader;
	qhandle_t	purpleSaberGlowShader;
	qhandle_t	purpleSaberCoreShader;
	qhandle_t	saberSolidCoreShader; // cg_saberSolidCore mask passes
	qhandle_t	saberSolidCoreHotShader;
	qhandle_t	saberBlurShader;
	qhandle_t	unstableBlurShader;
	qhandle_t	swordTrailShader;
	qhandle_t	rgbSaberGlowShader;
	qhandle_t	rgbSaberCoreShader;
	qhandle_t	rgbSaberCore2Shader;
	qhandle_t	blackSaberGlowShader;
	qhandle_t   blackSaberCoreShader;
	qhandle_t	blackSaberTrail;
	qhandle_t   sfxSaberTrailShader;
	qhandle_t   sfxSaberBladeShader;
	qhandle_t   sfxSaberBlade2Shader;
	qhandle_t   sfxSaberEndShader;
	qhandle_t   sfxSaberEnd2Shader;
	qhandle_t   blackIgniteFlare;
	qhandle_t   whiteIgniteFlare02;
	qhandle_t   blackIgniteFlare02;
	qhandle_t   redIgniteFlare;
	qhandle_t   greenIgniteFlare;
	qhandle_t   purpleIgniteFlare;
	qhandle_t   blueIgniteFlare;
	qhandle_t   orangeIgniteFlare;
	qhandle_t   yellowIgniteFlare;
	qhandle_t   rgbTFASaberCoreShader;
	// Custom saber glow, blade & dlight color code
	qhandle_t	customSaberGlowShader;
	qhandle_t	customSaberCoreShader;
	qhandle_t	limeSaberGlowShader;
	qhandle_t	limeSaberCoreShader;

	qhandle_t	unstableRedSaberCoreShader;

	//Original Trilogy Sabers
	qhandle_t otSaberCoreShader;
	qhandle_t redOTGlowShader;
	qhandle_t orangeOTGlowShader;
	qhandle_t yellowOTGlowShader;
	qhandle_t greenOTGlowShader;
	qhandle_t blueOTGlowShader;
	qhandle_t purpleOTGlowShader;

	//Episode I Sabers
	qhandle_t ep1SaberCoreShader;
	qhandle_t redEp1GlowShader;
	qhandle_t orangeEp1GlowShader;
	qhandle_t yellowEp1GlowShader;
	qhandle_t greenEp1GlowShader;
	qhandle_t blueEp1GlowShader;
	qhandle_t purpleEp1GlowShader;

	//Episode II Sabers
	qhandle_t ep2SaberCoreShader;
	qhandle_t whiteIgniteFlare;
	qhandle_t redEp2GlowShader;
	qhandle_t orangeEp2GlowShader;
	qhandle_t yellowEp2GlowShader;
	qhandle_t greenEp2GlowShader;
	qhandle_t blueEp2GlowShader;
	qhandle_t purpleEp2GlowShader;

	//Episode III Sabers
	qhandle_t ep3SaberCoreShader;
	qhandle_t redEp3GlowShader;
	qhandle_t orangeEp3GlowShader;
	qhandle_t yellowEp3GlowShader;
	qhandle_t greenEp3GlowShader;
	qhandle_t blueEp3GlowShader;
	qhandle_t purpleEp3GlowShader;

	qhandle_t	yellowDroppedSaberShader;

	qhandle_t	rivetMarkShader;

	qhandle_t	teamRedShader;
	qhandle_t	teamBlueShader;

	qhandle_t	powerDuelAllyShader;

	qhandle_t	balloonShader;
	qhandle_t	vchatShader;
	qhandle_t	connectionShader;

	qhandle_t	crosshairShader[NUM_CROSSHAIRS];
	qhandle_t	lagometerShader;
	qhandle_t	backTileShader;

	qhandle_t	numberShaders[11];
	qhandle_t	smallnumberShaders[11];
	qhandle_t	chunkyNumberShaders[11];

	qhandle_t	electricBodyShader;
	qhandle_t	electricBody2Shader;
	// status looks (2026-11-16, the Jedi Knight Galaxies body overlays, shaders/claude_jkg_overlays.shader)
	qhandle_t overlayIceShader;
	qhandle_t overlayCarboniteShader;
	qhandle_t overlayStunShader;

	qhandle_t	fsrMarkShader;
	qhandle_t	fslMarkShader;
	qhandle_t	fshrMarkShader;
	qhandle_t	fshlMarkShader;

	qhandle_t	refractionShader;

	qhandle_t	cloakedShader;

	qhandle_t	boltShader;

	qhandle_t	shadowMarkShader;

	//glass shard shader
	qhandle_t	glassShardShader;

	// wall mark shaders
	qhandle_t	wakeMarkShader;

	qhandle_t	HUDblockpoint1;
	qhandle_t	HUDblockpoint2;

	qhandle_t	HUDblockpointMB1;
	qhandle_t	HUDblockpointMB2;

	// Pain view shader
	qhandle_t	viewPainShader;
	qhandle_t	viewPainShader_Shields;
	qhandle_t	viewPainShader_ShieldsAndHealth;

	qhandle_t	itemRespawningPlaceholder;
	qhandle_t	itemRespawningRezOut;

	qhandle_t	playerShieldDamage;
	qhandle_t	protectShader;
	qhandle_t	forceSightBubble;
	qhandle_t	forceShell;
	qhandle_t	sightShell;

	// Disruptor zoom graphics
	qhandle_t	disruptorMask;
	qhandle_t	disruptorInsert;
	qhandle_t	disruptorLight;
	qhandle_t	disruptorInsertTick;
	qhandle_t	disruptorChargeShader;

	// Binocular graphics
	qhandle_t	binocularCircle;
	qhandle_t	binocularMask;
	qhandle_t	binocularArrow;
	qhandle_t	binocularTri;
	qhandle_t	binocularStatic;
	qhandle_t	binocularOverlay;
	qhandle_t	useableHint;
	qhandle_t	npcBarBack;	// the bars over the heads (cg_draw.c CG_DrawOverheadBars)
	qhandle_t	npcBarFill;
	qhandle_t	npcBarFrame;

	// weapon effect models
	qhandle_t	lightningExplosionModel;

	// explosion assets
	qhandle_t	explosionModel;
	qhandle_t	surfaceExplosionShader;

	qhandle_t	disruptorShader;

	qhandle_t	solidWhite;

	qhandle_t	heartShader;

	// All the player shells
	qhandle_t	ysaliredShader;
	qhandle_t	ysaliblueShader;
	qhandle_t	ysalimariShader;
	qhandle_t	boonShader;
	qhandle_t	endarkenmentShader;
	qhandle_t	enlightenmentShader;
	qhandle_t	invulnerabilityShader;
	qhandle_t	galakShader;

	//#ifdef JK2AWARDS
		// medals shown during gameplay
	qhandle_t	medalImpressive;
	qhandle_t	medalExcellent;
	qhandle_t	medalGauntlet;
	qhandle_t	medalDefend;
	qhandle_t	medalAssist;
	qhandle_t	medalCapture;
	//#endif

		// sounds
	sfxHandle_t	selectSound;
	sfxHandle_t	footsteps[FOOTSTEP_TOTAL][4];

	sfxHandle_t	tripMineBeamSound; // the hum of a trip mine's beam (cg_ents.c CG_TripMineBeamSound)
	sfxHandle_t	winnerSound;
	sfxHandle_t	loserSound;

	sfxHandle_t crackleSound;

	sfxHandle_t	grenadeBounce1;
	sfxHandle_t	grenadeBounce2;

	sfxHandle_t	saberBounce1;
	sfxHandle_t	saberBounce2;

	sfxHandle_t teamHealSound;
	sfxHandle_t teamRegenSound;

	sfxHandle_t	teleInSound;
	sfxHandle_t	teleOutSound;
	sfxHandle_t	respawnSound;
	sfxHandle_t talkSound;
	sfxHandle_t landSound;
	sfxHandle_t fallSound;

	sfxHandle_t oneMinuteSound;
	sfxHandle_t fiveMinuteSound;

	sfxHandle_t threeFragSound;
	sfxHandle_t twoFragSound;
	sfxHandle_t oneFragSound;

	//#ifdef JK2AWARDS

	sfxHandle_t hit_sound;
	sfxHandle_t hitTeamSound;
	sfxHandle_t impressiveSound;
	sfxHandle_t excellentSound;
	sfxHandle_t deniedSound;
	sfxHandle_t humiliationSound;
	sfxHandle_t defendSound;
	//#endif

	sfxHandle_t atstWaterInSound[2];
	sfxHandle_t atstWaterOutSound[2];

	sfxHandle_t rollSound;

	sfxHandle_t watrInSound;
	sfxHandle_t watrOutSound;
	sfxHandle_t watrUnSound;

	sfxHandle_t lavaInSound;
	sfxHandle_t lavaOutSound;
	sfxHandle_t lavaUnSound;

	sfxHandle_t noforceSound;

	sfxHandle_t overload;

	sfxHandle_t overheatgun;

	sfxHandle_t deploySeeker;
	sfxHandle_t medkitSound;
	sfxHandle_t medkitSound2;

	// teamplay sounds
	sfxHandle_t redScoredSound;
	sfxHandle_t blueScoredSound;
	sfxHandle_t redLeadsSound;
	sfxHandle_t blueLeadsSound;
	sfxHandle_t teamsTiedSound;

	sfxHandle_t redFlagReturnedSound;
	sfxHandle_t blueFlagReturnedSound;
	sfxHandle_t	redTookFlagSound;
	sfxHandle_t blueTookFlagSound;

	sfxHandle_t redYsalReturnedSound;
	sfxHandle_t blueYsalReturnedSound;
	sfxHandle_t	redTookYsalSound;
	sfxHandle_t blueTookYsalSound;

	sfxHandle_t	drainSound;

	sfxHandle_t hitmarkerSound;
	qhandle_t	hitmarkerGraphic;

	//music blips
	sfxHandle_t	happyMusic;
	sfxHandle_t dramaticFailure;

	// tournament sounds
	sfxHandle_t	count3Sound;
	sfxHandle_t	count2Sound;
	sfxHandle_t	count1Sound;
	sfxHandle_t	countFightSound;

	// new stuff
	qhandle_t patrolShader;
	qhandle_t assaultShader;
	qhandle_t campShader;
	qhandle_t followShader;
	qhandle_t defendShader;
	qhandle_t retrieveShader;
	qhandle_t escortShader;

	qhandle_t halfShieldModel;
	qhandle_t halfShieldShader;

	qhandle_t demp2Shell;
	qhandle_t demp2ShellShader;

	qhandle_t cursor;
	qhandle_t selectCursor;
	qhandle_t sizeCursor;

	//weapon icons
	qhandle_t weaponIcons[WP_NUM_WEAPONS];
	qhandle_t weaponIcons_NA[WP_NUM_WEAPONS];

	//holdable inventory item icons
	qhandle_t invenIcons[HI_NUM_HOLDABLE];

	//force power icons
	qhandle_t forcePowerIcons[NUM_FORCE_POWERS];

	qhandle_t rageRecShader;

	//other HUD parts
	int			currentBackground;
	qhandle_t	weaponIconBackground;
	qhandle_t	forceIconBackground;
	qhandle_t	inventoryIconBackground;
	qhandle_t	weaponProngsOff;
	qhandle_t	weaponProngsOn;
	qhandle_t	forceProngsOn;
	qhandle_t	inventoryProngsOn;

	sfxHandle_t	holocronPickup;

	qhandle_t	load_SerenitySaberSystems;

	// Zoom
	sfxHandle_t	zoomStart;
	sfxHandle_t	zoomLoop;
	sfxHandle_t	zoomEnd;
	sfxHandle_t	disruptorZoomLoop;

	qhandle_t	bdecal_bodyburn1;
	qhandle_t	bdecal_saberglow;
	qhandle_t	saberSliceCapShader; // glowing cut face of a saber slice (vanilla renderer)
	qhandle_t	bdecal_burn1;
	qhandle_t	mSaberDamageGlow;
	// force lightning burn marks (JKG burn line images, 2026-11-04)
	qhandle_t	lightningBurnShader;
	qhandle_t	lightningBurnAshShader;
	qhandle_t	lightningBurnGlowShader;
	qhandle_t	lightningBurnBodyShader;

	// For vehicles only now
	sfxHandle_t	noAmmoSound;

	sfxHandle_t	batteryChargeSound;

	//jk2 hud
	qhandle_t JK2HUDLeftFrame;
	qhandle_t JK2HUDInnerLeft;

	qhandle_t JK2HUDRightFrame;
	qhandle_t JK2HUDInnerRight;

	qhandle_t JK2HUDArmor1;
	qhandle_t JK2HUDArmor2;
	qhandle_t JK2HUDArmorTic;

	qhandle_t JK2HUDHealth;
	qhandle_t JK2HUDHealthTic;

	qhandle_t	JK2HUDSaberStyleFast;
	qhandle_t	JK2HUDSaberStyleMed;
	qhandle_t	JK2HUDSaberStyleStrong;
	qhandle_t   JK2HUDSaberStyleDesann;
	qhandle_t   JK2HUDSaberStyleTavion;
	qhandle_t   JK2HUDSaberStyleStaff;
	qhandle_t   JK2HUDSaberStyleDuels;

	sfxHandle_t messageLitSound;

	qhandle_t messageLitOn;
	qhandle_t messageLitOff;
	qhandle_t messageObjCircle;
	qhandle_t qhFontMenu; // the menu font (albertus_bold) for the weapon / force wheel's names (MD9 2026-12-10); 0: none
} cgMedia_t;

// Stored FX handles
//--------------------
typedef struct cgEffects_s {
	//concussion
	fxHandle_t	concussionShotEffect;
	fxHandle_t	concussionImpactEffect;

	// BRYAR PISTOL
	fxHandle_t	bryarShotEffect;
	fxHandle_t	bryarPowerupShotEffect;
	fxHandle_t	bryarWallImpactEffect;
	fxHandle_t	bryarWallImpactEffect2;
	fxHandle_t	bryarWallImpactEffect3;
	fxHandle_t	bryarFleshImpactEffect;
	fxHandle_t	bryarDroidImpactEffect;

	// SBD PISTOL
	fxHandle_t	sbdShotEffect;
	fxHandle_t	sbdPowerupShotEffect;
	fxHandle_t	sbdWallImpactEffect;
	fxHandle_t	sbdWallImpactEffect2;
	fxHandle_t	sbdWallImpactEffect3;
	fxHandle_t	sbdFleshImpactEffect;
	fxHandle_t	sbdDroidImpactEffect;

	// BLASTER
	fxHandle_t  blasterShotEffect;
	fxHandle_t  blasterWallImpactEffect;
	fxHandle_t  blasterFleshImpactEffect;
	fxHandle_t  blasterDroidImpactEffect;
	fxHandle_t  droidekaShotEffect; // the droideka's bolts (WP_DROIDEKA)
	fxHandle_t  cloneShotEffect; // the Z-6 rotary cannon (from MovieDuels): its bolts and their impacts
	fxHandle_t  cloneWallImpactEffect;
	fxHandle_t  cloneFleshImpactEffect;
	fxHandle_t  noghriShotEffect; // the noghri stick (from SJE SP): its darts, their impact and the gas cloud
	fxHandle_t  noghriImpactEffect;
	fxHandle_t  tuskenShotEffect; // the tusken rifle (from SJE SP): its shot and the impacts
	fxHandle_t  tuskenHitEffect;
	fxHandle_t  tuskenHitWallEffect;

	// EWEB
	fxHandle_t  ewebShotEffect;
	fxHandle_t  ewebWallImpactEffect;
	fxHandle_t  ewebFleshImpactEffect;
	fxHandle_t  ewebDroidImpactEffect;

	// DISRUPTOR
	fxHandle_t  disruptorRingsEffect;
	fxHandle_t  disruptorProjectileEffect;
	fxHandle_t  disruptorWallImpactEffect;
	fxHandle_t  disruptorFleshImpactEffect;
	fxHandle_t  disruptorAltMissEffect;
	fxHandle_t  disruptorAltHitEffect;

	// BOWCASTER
	fxHandle_t	bowcasterShotEffect;
	fxHandle_t	bowcasterImpactEffect;
	fxHandle_t	bowcasterBounceEffect;

	// REPEATER
	fxHandle_t  repeaterProjectileEffect;
	fxHandle_t  repeaterAltProjectileEffect;
	fxHandle_t  repeaterWallImpactEffect;
	fxHandle_t  repeaterFleshImpactEffect;
	fxHandle_t  repeaterAltWallImpactEffect;

	// DEMP2
	fxHandle_t  demp2ProjectileEffect;
	fxHandle_t  demp2WallImpactEffect;
	fxHandle_t  demp2FleshImpactEffect;

	// FLECHETTE
	fxHandle_t	flechetteShotEffect;
	fxHandle_t	flechetteAltShotEffect;
	fxHandle_t	flechetteWallImpactEffect;
	fxHandle_t	flechetteFleshImpactEffect;
	fxHandle_t	flechetteAltBlowEffect;
	fxHandle_t	flechetteRicochetEffect;

	// ROCKET
	fxHandle_t  rocketShotEffect;
	fxHandle_t  rocketExplosionEffect;

	// THERMAL
	fxHandle_t	thermalExplosionEffect;
	fxHandle_t	thermalShockwaveEffect;

	// TRIPMINE
	fxHandle_t	tripmineLaserFX;
	fxHandle_t	tripmineGlowFX;

	//FORCE
	fxHandle_t forceLightning;
	fxHandle_t forceLightningWide;
	fxHandle_t	redlightningwide;
	fxHandle_t	redlightning;
	fxHandle_t	greenlightningwide;
	fxHandle_t	greenlightning;
	fxHandle_t	purplelightningwide;
	fxHandle_t	purplelightning;
	fxHandle_t	forceInvincibility;

	fxHandle_t	yellowlightningwide;
	fxHandle_t	yellowlightning;

	fxHandle_t flamethrower;
	fxHandle_t flame_impact;
	fxHandle_t Bobaflamethrower;

	fxHandle_t forceDrain;
	fxHandle_t forceDrainWide;
	fxHandle_t forceDrained;

	//TURRET
	fxHandle_t turretShotEffect;

	//Whatever
	fxHandle_t itemCone;

	fxHandle_t	mSparks;
	fxHandle_t	mSaberCut;
	fxHandle_t	mDroidCut;
	fxHandle_t	mDroidtouch;
	fxHandle_t	mTurretMuzzleFlash;
	fxHandle_t	mSaberBlock;
	fxHandle_t	mSaberBodyHit;
	fxHandle_t	mSaberlimb_Bolton;
	fxHandle_t	mSaberBloodSparks;
	fxHandle_t	mSaberBloodSparksSmall;
	fxHandle_t	mSaberBloodSparksMid;
	fxHandle_t	mSaberBloodSparks2; // SJE SP's blade on a body (wp_saber.cpp hit_blood_sparks), 2026-12-17
	fxHandle_t	mSaberprfectBlock;
	fxHandle_t	mSpawn;
	fxHandle_t	mJediSpawn;
	fxHandle_t	mBlasterDeflect;
	fxHandle_t	mBlasterDeflectpassthrough;
	fxHandle_t	mBlasterSmoke;
	fxHandle_t	mForceConfustionOld;
	fxHandle_t	mDisruptorDeathSmoke;
	fxHandle_t	mSparkExplosion;
	fxHandle_t	mTurretExplode;
	fxHandle_t	mEmplacedExplode;
	fxHandle_t	mEmplacedDeadSmoke;
	fxHandle_t	mTripmineExplosion;
	fxHandle_t	mDetpackExplosion;
	fxHandle_t	mFlechetteAltBlow;
	fxHandle_t	mStunBatonFleshImpact;
	fxHandle_t	mAltDetonate;
	fxHandle_t	mSparksExplodeNoSound;
	fxHandle_t	mTripMineLaser;
	fxHandle_t	mEmplacedMuzzleFlash;
	fxHandle_t	mConcussionAltRing;
	fxHandle_t	mHyperspaceStars;
	fxHandle_t	mBlackSmoke;
	fxHandle_t	mShipDestDestroyed;
	fxHandle_t	mShipDestBurning;
	fxHandle_t	mBobaJet;
	fxHandle_t  mSaberFriction;
	fxHandle_t  mSaberLock;
	fxHandle_t	mBlueJet;

	fxHandle_t	mboil;
	fxHandle_t	mSaberRainFizz;	// saber blade in the rain (SP wp_saber.cpp "saber/fizz")

	//footstep effects
	fxHandle_t footstepMud;
	fxHandle_t footstepSand;
	fxHandle_t footstepSnow;
	fxHandle_t footstepGravel;
	//landing effects
	fxHandle_t landingMud;
	fxHandle_t landingSand;
	fxHandle_t landingDirt;
	fxHandle_t landingSnow;
	fxHandle_t landingGravel;
	//splashes
	fxHandle_t waterSplash;
	fxHandle_t lavaSplash;
	fxHandle_t acidSplash;
	fxHandle_t breath;
	fxHandle_t mapBreath;		// an SP map's cold breath (CS_BREATH, CG_MapBreathPuffs)
	fxHandle_t mapWaterBreath;	// and its bubbles under water

	fxHandle_t destructionProjectile;
	fxHandle_t destructionHit;

	fxHandle_t blastProjectile;
	fxHandle_t blastHit;

	fxHandle_t strikeProjectile;
	fxHandle_t strikeHit;
	fxHandle_t saberSlamEffect;
} cgEffects_t;

#define MAX_STATIC_MODELS 4000

typedef struct cg_staticmodel_s {
	qhandle_t		model;
	vec3_t			org;
	matrix3_t		axes;
	float			radius;
	float			zoffset;
	qboolean		hidden; // a crate the server made a thing of: the entity is drawn instead (CS_MAP_STATICS)
	int				hideFor; // ... from when that entity (its number + 1; 0: none) is drawn - hidden at once, none of the two
	int				hideBy; // was drawn till a snapshot brought the entity, it blinked out; or by this time at the latest
} cg_staticmodel_t;

// The client game static (cgs) structure hold everything
// loaded or calculated from the gamestate.  It will NOT
// be cleared when a tournament restart is done, allowing
// all clients to begin playing instantly
typedef struct cgs_s {
	gameState_t		gameState;			// gamestate from server
	glconfig_t		glconfig;			// rendering configuration
	float			screenXScale;		// derived from glconfig
	float			screenYScale;
	float			screenXBias;

	int				serverCommandSequence;	// reliable command stream counter
	int				processedSnapshotNum;// the number of snapshots cgame has requested

	qboolean		localServer;		// detected on startup by checking sv_running

	// parsed from serverinfo
	int				siegeTeamSwitch;
	int				showDuelHealths;
	gametype_t		gametype;
	int				stepSlideFix;
	int				noSpecMove;
	int				dmflags;
	int				fraglimit;
	int				duel_fraglimit;
	int				capturelimit;
	int				timelimit;
	int				maxclients;
	qboolean		needpass;
	qboolean		jediVmerc;
	int				wDisable;
	int				fDisable;

	char			mapname[MAX_QPATH];
	char			rawmapname[MAX_QPATH];
	qboolean		laGogglesMap; // a mission on a Jedi Outcast map: the binoculars item is the light amp goggles (item 750)
	//	char			redTeam[MAX_QPATH];
	//	char			blueTeam[MAX_QPATH];

	int				voteTime;
	int				voteYes;
	int				voteNo;
	qboolean		voteModified;			// beep whenever changed
	char			voteString[MAX_STRING_TOKENS];

	int				teamVoteTime[2];
	int				teamVoteYes[2];
	int				teamVoteNo[2];
	qboolean		teamVoteModified[2];	// beep whenever changed
	char			teamVoteString[2][MAX_STRING_TOKENS];

	int				levelStartTime;

	int				scores1, scores2;		// from configstrings
	int				jediMaster;
	int				duelWinner;
	int				duelist1;
	int				duelist2;
	int				duelist3;
	// nmckenzie: DUEL_HEALTH.  hmm.
	int				duelist1health;
	int				duelist2health;
	int				duelist3health;

	int				redflag, blueflag;		// flag status from configstrings
	int				flagStatus;

	qboolean  newHud;

	//
	// locally derived information from gamestate
	//
	qhandle_t		game_models[MAX_MODELS];
	sfxHandle_t		gameSounds[MAX_SOUNDS];
	fxHandle_t		gameEffects[MAX_FX];
	qhandle_t		gameIcons[MAX_ICONS];

	int				numInlineModels;
	qhandle_t		inlineDrawModel[MAX_MODELS];
	vec3_t			inlineModelMidpoints[MAX_MODELS];

	clientInfo_t	clientinfo[MAX_CLIENTS];

	int cursorX;
	int cursorY;
	qboolean eventHandling;
	qboolean mouseCaptured;
	qboolean sizingHud;
	void* capturedItem;
	qhandle_t activeCursor;

	// media
	cgMedia_t		media;

	// effects
	cgEffects_t		effects;

	int					numMiscStaticModels;
	cg_staticmodel_t	miscStaticModels[MAX_STATIC_MODELS];

	int m_nerf;
	// the global weather from the server's "*..." CS_EFFECTS strings (CG_ParseWeatherEffect), for the saber rain fizz
	bgWeatherState_t	weather;
	// the server's weather whatever this client shows (r_weather, cg_weather): the wind brace is predicted from it, as
	// the game decides it (bg_weather.c BG_WeatherGust) (as MD9, 2026-12-11)
	bgWeatherState_t	serverWeather;
} cgs_t;

typedef struct siegeExtended_s
{
	int			health;
	int			maxhealth;
	int			ammo;
	int			weapon;
	int			lastUpdated;
} siegeExtended_t;

//keep an entry available for each client
extern siegeExtended_t cg_siegeExtendedData[MAX_CLIENTS];

//==============================================================================

extern	cgs_t			cgs;
extern	cg_t			cg;
#endif
extern centity_t cg_entities[MAX_GENTITIES];

extern centity_t* cg_permanents[MAX_GENTITIES];
extern int cg_numpermanents;

extern weaponInfo_t cg_weapons[WP_NUM_WEAPONS];
extern itemInfo_t cg_items[MAX_ITEMS];
extern markPoly_t cg_markPolys[MAX_MARK_POLYS];

#ifdef SP_GAME
extern vmCvar_t cg_runpitch;
extern vmCvar_t cg_runroll;
extern vmCvar_t cg_bobup;
extern vmCvar_t cg_bobpitch;
extern vmCvar_t cg_bobroll;
extern vmCvar_t cg_shadows;
extern vmCvar_t cg_renderToTextureFX;
extern vmCvar_t cg_shadowCullDistance;
extern vmCvar_t cg_paused;
extern vmCvar_t cg_drawTimer;
extern vmCvar_t cg_drawFPS;
extern vmCvar_t cg_clothForcePush;
extern vmCvar_t cg_clothExplosion;
extern vmCvar_t cg_clothFans;
extern vmCvar_t cg_clothMapExplosion;
void CG_ClothMapBlast(const vec3_t origin, float damage, float radius, int mod);	// cg_event.cpp: a map explosion blows mesh cloth
void CG_ClothMapBlastUp(qboolean up);	// ... only while the cgame runs (CG_Init / CG_Shutdown)
qboolean CG_ClothBlastSize(int weapon, qboolean altFire, float* radius, float* strength);	// cg_event.cpp
void CG_ClothWindZones();		// cg_players.cpp: the map's pushers blow mesh cloth (cg_clothFans)
void CG_ClothWindZonesReset();	// ... sent again from scratch (a new map, CG_Init)
extern vmCvar_t cg_traceCull;
extern vmCvar_t cg_drawSnapshot;
extern vmCvar_t cg_drawAmmoWarning;
extern vmCvar_t cg_drawCrosshair;
extern vmCvar_t cg_dynamicCrosshair;
extern vmCvar_t cg_adaptiveCrosshair;
extern vmCvar_t cg_drawCrosshairNames;
extern vmCvar_t cg_DrawCrosshairItem;
extern vmCvar_t cg_crosshairForceHint;
extern vmCvar_t cg_crosshairIdentifyTarget;
extern vmCvar_t cg_crosshairX;
extern vmCvar_t cg_crosshairY;
extern vmCvar_t cg_crosshairSize;
extern vmCvar_t cg_crosshairDualSize;
extern vmCvar_t cg_weaponcrosshairs;
extern vmCvar_t cg_drawStatus;
extern vmCvar_t cg_drawHUD;
extern vmCvar_t cg_draw2D;
extern vmCvar_t cg_debugAnim;
#ifndef FINAL_BUILD
extern	vmCvar_t		cg_debugAnimTarget;
#endif
extern vmCvar_t cg_gun_frame;
extern vmCvar_t cg_gun_x;
extern vmCvar_t cg_gun_y;
extern vmCvar_t cg_gun_z;
extern vmCvar_t cg_debugSaber;
extern vmCvar_t cg_debugEvents;
extern vmCvar_t cg_errorDecay;
extern vmCvar_t cg_footsteps;
extern vmCvar_t cg_addMarks;
extern vmCvar_t cg_drawGun;
extern vmCvar_t cg_autoswitch;
extern vmCvar_t cg_simpleItems;
extern vmCvar_t cg_fov;
extern vmCvar_t cg_fovAspectAdjust;
extern vmCvar_t cg_sprintFov;
extern vmCvar_t cg_sprintFovTime;
extern vmCvar_t cg_endcredits;
extern vmCvar_t cg_updatedDataPadForcePower1;
extern vmCvar_t cg_updatedDataPadForcePower2;
extern vmCvar_t cg_updatedDataPadForcePower3;
extern vmCvar_t cg_updatedDataPadObjective;
extern vmCvar_t cg_drawBreath;
extern vmCvar_t cg_drawAirBar;
extern vmCvar_t cg_saberSliceCaps;
extern vmCvar_t cg_saberSliceCoolTime;
extern vmCvar_t cg_saberSliceRenderer;
qboolean CG_SaberSliceApply(gentity_t* gent, refEntity_t* ent);
extern vmCvar_t cg_roffdebug;
#ifndef FINAL_BUILD
extern	vmCvar_t		cg_roffval1;
extern	vmCvar_t		cg_roffval2;
extern	vmCvar_t		cg_roffval3;
extern	vmCvar_t		cg_roffval4;
#endif
extern vmCvar_t cg_thirdPerson;
extern vmCvar_t cg_thirdPersonRange;
extern vmCvar_t cg_thirdPersonMaxRange;
extern vmCvar_t cg_thirdPersonAngle;
extern vmCvar_t cg_thirdPersonPitchOffset;
extern vmCvar_t cg_thirdPersonVertOffset;
extern vmCvar_t cg_thirdPersonHorzOffset;
extern vmCvar_t cg_thirdPersonCameraDamp;
extern vmCvar_t cg_thirdPersonTargetDamp;
extern vmCvar_t cg_gunAutoFirst;

extern vmCvar_t cg_stereoSeparation;
extern vmCvar_t cg_developer;
extern vmCvar_t cg_timescale;
extern vmCvar_t cg_skippingcin;

extern vmCvar_t cg_pano;
extern vmCvar_t cg_panoNumShots;

extern vmCvar_t fx_freeze;
extern vmCvar_t fx_debug;
extern vmCvar_t fx_optimizedParticles;

extern vmCvar_t cg_missionInfoFlashTime;
extern vmCvar_t cg_hudFiles;

extern vmCvar_t cg_turnAnims;
extern vmCvar_t cg_motionBoneComp;
extern vmCvar_t cg_reliableAnimSounds;

extern vmCvar_t cg_smoothPlayerPos;
extern vmCvar_t cg_smoothPlayerPlat;
extern vmCvar_t cg_smoothPlayerPlatAccel;

extern vmCvar_t cg_smoothCamera;
extern vmCvar_t cg_speedTrail;
extern vmCvar_t cg_precacheWeaponVariants;
extern vmCvar_t cg_variantViewModels;
extern vmCvar_t cg_gunCounters;
void CG_PrecacheWeaponVariants();
void CG_ClearWeaponVariantMedia();
extern vmCvar_t cg_fovViewmodel;
extern vmCvar_t cg_fovViewmodelAdjust;

extern vmCvar_t cg_scaleVehicleSensitivity;
extern vmCvar_t cg_scaleJoystickSensitivity;
extern vmCvar_t cg_vehicleStickYaw;
extern vmCvar_t cg_vehicleStickPitch;
extern vmCvar_t cg_vehicleStickEaseIn;
extern vmCvar_t cg_fighterCamTight; // (2026-10-13)
extern vmCvar_t cg_vehCamPreset; // (2026-12-14) the vehicle camera
extern vmCvar_t cg_vehCamDistance;
extern vmCvar_t cg_vehCamFx;
extern vmCvar_t cg_vehCamShake;
extern vmCvar_t cg_vehCamRoll;
extern vmCvar_t cg_drawRadar;
extern vmCvar_t cg_dynamicHud;
extern vmCvar_t cg_dynamicHudTime;
extern vmCvar_t cg_dynamicHudRange;
extern vmCvar_t cg_drawVehLeadIndicator;

extern vmCvar_t cg_trueguns;
extern vmCvar_t cg_holsteredweapons;
extern vmCvar_t cg_holsterHide;
#else
extern vmCvar_t	rgb_saber1;
extern vmCvar_t	rgb_saber2;
extern vmCvar_t	rgb_script1;
extern vmCvar_t	rgb_script2;
extern vmCvar_t team_sabercolours;
extern vmCvar_t cg_SFXSabers;

// cg_cvar.c
#define XCVAR_PROTO
#include "cgame/cg_xcvar.h"
#undef XCVAR_PROTO

extern vmCvar_t	cg_holsteredweapons;
#endif
extern vmCvar_t cg_holsterdebug;
extern vmCvar_t cg_holsterdebug_boneindex;
extern vmCvar_t cg_holsterdebug_posoffset;
#ifdef SP_GAME
extern vmCvar_t cg_blasterHipPullIn; // SS_BLASTER (2026-10-15)
extern vmCvar_t cg_saberLightRadius; // saber-only light (DH 2026-10-27)
extern vmCvar_t cg_lightningFxInterval; // force lightning (DH 2026-11-02)
extern vmCvar_t cg_lightningMarks;
extern vmCvar_t cg_lightningMarkInterval;
extern vmCvar_t cg_saberLightIntensity;
#endif
extern vmCvar_t cg_holsterdebug_angoffset;
#ifdef SP_GAME
extern vmCvar_t cg_fpls;
extern vmCvar_t cg_trueroll;
extern vmCvar_t cg_trueflip;
extern vmCvar_t cg_truespin;
extern vmCvar_t cg_truemoveroll;
extern vmCvar_t cg_truesaberonly;
extern vmCvar_t cg_trueeyeposition;
extern vmCvar_t cg_trueinvertsaber;
extern vmCvar_t cg_truefov;
extern vmCvar_t cg_truebobbing;

extern vmCvar_t cg_awardsounds;
extern vmCvar_t cg_jumpSounds;
extern vmCvar_t cg_rollSounds;

extern vmCvar_t cg_missionstatusscreen;

extern vmCvar_t cg_hudRatio;
extern vmCvar_t cg_hudScale;

// HUD scale (cg_hudScale, SJE 2026-12-01): the 2D draw calls of the HUD are scaled on their way to the renderer
#define HUDX_OFF		0	// drawn as given
#define HUDX_AUTO		1	// each piece shrinks towards the screen corner / edge it is in (the side HUDs, the radar)
#define HUDX_CENTER		2	// shrinks towards the bottom centre (the force / item / weapon select icons)
#define HUDX_STRETCH	3	// every edge follows its own side (the select bar between the two HUD bezels)
void CG_HudScaleBegin(int mode);
void CG_HudScaleEnd();
extern vmCvar_t cg_saberLockCinematicCamera;
extern vmCvar_t cg_saberLockMeter;
extern vmCvar_t cg_AimingCinematicCamera;
extern vmCvar_t cg_aimShoulder;
extern vmCvar_t cg_aimCamHorzOffset;

extern vmCvar_t cg_com_rend2;

extern vmCvar_t cg_textprintscale;
extern vmCvar_t cg_subtitleSize; // (2026-10-13)

void CG_NewClientinfo(const int clientNum);
#else
void CG_RegisterCvars(void);
void CG_UpdateCvars(void);
#endif
//
// cg_main.c
//
const char* CG_ConfigString(const int index);
const char* CG_Argv(int arg);

#ifdef SP_GAME
void QDECL CG_Printf(const char* msg, ...);
NORETURN void QDECL CG_Error(const char* msg, ...);

void CG_StartMusic(qboolean bForceStart);

void CG_UpdateCvars();

int CG_CrosshairPlayer();
void CG_LoadMenus(const char* menuFile);

//
// cg_view.c
//
void CG_TestModel_f();
void CG_TestModelNextFrame_f();
void CG_TestModelPrevFrame_f();
void CG_TestModelNextSkin_f();
void CG_TestModelPrevSkin_f();

void CG_DrawActiveFrame(const int serverTime, const stereoFrame_t stereoView);
/*
Ghoul2 Insert Start
*/

void CG_TestG2Model_f();
void CG_TestModelSurfaceOnOff_f();
void CG_ListModelSurfaces_f();
void CG_ListModelBones_f();
void CG_TestModelSetAnglespre_f();
void CG_TestModelSetAnglespost_f();
void CG_TestModelAnimate_f();
/*
Ghoul2 Insert End
*/

//
// cg_drawtools.c
//

constexpr auto CG_LEFT = 0x00000000; // default;
constexpr auto CG_CENTER = 0x00000001;
constexpr auto CG_RIGHT = 0x00000002;
constexpr auto CG_FORMATMASK = 0x00000007;
constexpr auto CG_SMALLFONT = 0x00000010;
constexpr auto CG_BIGFONT = 0x00000020; // default;

constexpr auto CG_DROPSHADOW = 0x00000800;
constexpr auto CG_BLINK = 0x00001000;
constexpr auto CG_INVERSE = 0x00002000;
constexpr auto CG_PULSE = 0x00004000;

void CG_DrawRect(float x, float y, float width, float height, float size, const float* color);
#else
int CG_Argc(void);

void CG_StartMusic(qboolean bForceStart);

extern float cg_fxTraceMax; // (while > 0: how far the effects' traces go, C_Trace - a trip mine's beam, cg_ents.c)

void CG_ApplyWeather(void);
void CG_WeatherCvarChanged(void);
void CG_ClothWindZones(void);	// cg_players.c: the map's pushers blow mesh cloth (CS_CLOTH_ZONES, cg_clothFans)
void CG_ClothWindZonesUp(void);	// ... the world is loaded: from now on (CG_Init)

int CG_CrosshairPlayer(void);
int CG_LastAttacker(void);
void CG_LoadMenus(const char* menuFile);
void CG_KeyEvent(int key, qboolean down);
void CG_MouseEvent(int x, int y);
void CG_MDWheel_Down_f(void);				// +md_wheel / -md_wheel: held, the pick on letting go (as SP)
void CG_MDWheel_Up_f(void);
void CG_MDWheel_ForceDown_f(void);			// +md_forcewheel / -md_forcewheel and md_wheel_open: toggles
void CG_MDWheel_ForceUp_f(void);
void CG_MDWheel_Open_f(void);
void CG_MDWheel_Frame(void);				// every frame before SetUserCmdValue (cg_view.c)
qboolean CG_MDWheel_SwitchRing(void);		// weapnext / weapprev while it is open
float CG_MDWheel_SensitivityScale(void);
int CG_MDWheel_CmdFlags(void);				// its MDWHEEL_CMD_ bits for the usercmd's weapon byte
void CG_MDWheel_Reset(void);
void CG_MDWheel_ForceLevels_f(void);		// the server command "mdfplv"
void CG_DrawMDWheel(void);
qboolean CG_VoipSpeaking(int clientNum); // (DH 2026-12-07) voice chat, cg_draw.c
qboolean CG_BotVoiceTeammate(int clientNum); // (DH 2026-12-10) a bot teammate talks like a voice chat player, cg_draw.c
void CG_BotVoiceSpoke(int clientNum);
void CG_EventHandling(int type);
void CG_SetScoreSelection(void* p);
void CG_BuildSpectatorString(void);
void cg_next_inventory_f(void);
void cg_prev_inventory_f(void);
void CG_NextForcePower_f(void);
void CG_PrevForcePower_f(void);

//
// cg_view.c
//
void CG_TestModel_f(void);
void CG_TestGun_f(void);
void CG_TestModelNextFrame_f(void);
void CG_TestModelPrevFrame_f(void);
void CG_TestModelNextSkin_f(void);
void CG_TestModelPrevSkin_f(void);
void CG_AddBufferedSound(sfxHandle_t sfx);
float CG_CameraBlendAlpha(float alpha);
int CG_ViewEntityNum(void); // the entity this client looks through (ps.viewEntity, a droid he steers), 0 = none

void CG_DrawActiveFrame(const int serverTime, const stereoFrame_t stereoView, const qboolean demoPlayback);
/*
Ghoul2 Insert Start
*/

void CG_TestG2Model_f(void);
void CG_TestModelSurfaceOnOff_f(void);
void CG_ListModelSurfaces_f(void);
void CG_ListModelBones_f(void);
void CG_TestModelSetAnglespre_f(void);
void CG_TestModelSetAnglespost_f(void);
void CG_TestModelAnimate_f(void);
#endif
/*
Ghoul2 Insert End
*/

//
// cg_drawtools.c
//
void CG_FillRect(float x, float y, float width, float height, const float* color);
#ifdef SP_GAME
void CG_Scissor(float x, float y, float width, float height);
#endif
void CG_DrawPic(float x, float y, float width, float height, qhandle_t hShader);

#ifdef SP_GAME
void CG_DrawPic2(float x, float y, float width, float height, float s1, float t1, float s2, float t2,
	qhandle_t hShader);
void CG_DrawRotatePic(float x, float y, float width, float height, float angle, qhandle_t hShader,
	float aspectCorrection = 1.0f);
void CG_DrawRotatePic2(float x, float y, float width, float height, float angle, qhandle_t hShader,
	float aspectCorrection = 1.0f);
#else
// HUD scale (cg_hudScale, SJE 2026-12-01): the 2D draw calls of the HUD are scaled on their way to the renderer
#define HUDX_OFF		0	// drawn as given
#define HUDX_AUTO		1	// each piece shrinks towards the screen corner / edge it is in (the side HUDs, the radar)
#define HUDX_CENTER		2	// shrinks towards the bottom centre (the force / item / weapon select icons)
#define HUDX_STRETCH	3	// every edge follows its own side (the select bar between the two HUD bezels)
void CG_HudScaleBegin(int mode);
void CG_HudScaleEnd(void);
void CG_DrawRotatePic(float x, float y, float width, float height, float angle, qhandle_t hShader);
void CG_DrawRotatePic2(float x, float y, float width, float height, float angle, qhandle_t hShader);
#endif
void CG_DrawNumField(int x, int y, int width, int value, int charWidth, int charHeight, int style, qboolean zeroFill);

#ifdef SP_GAME
void CG_DrawProportionalString(int x, const int y, const char* str, int style, vec4_t color);

void CG_DrawStringExt(int x, int y, const char* string, const float* setColor, qboolean forceColor, qboolean shadow,
	int charWidth, int charHeight);
void CG_DrawSmallStringColor(int x, int y, const char* s, vec4_t color);
#else
void CG_DrawStringExt(int x, int y, const char* string, const float* setColor, qboolean forceColor, qboolean shadow, int charWidth, int charHeight, int maxChars);
void CG_DrawBigString(int x, int y, const char* s, float alpha);
#endif
void CG_DrawBigStringColor(int x, int y, const char* s, vec4_t color);
#ifndef SP_GAME
void CG_DrawSmallString(int x, int y, const char* s, float alpha);
void CG_DrawSmallStringColor(int x, int y, const char* s, vec4_t color);
#endif

int CG_DrawStrlen(const char* str);

float* CG_FadeColor(int startMsec, int totalMsec);
#ifdef SP_GAME
void CG_TileClear();

//
// cg_draw.c
//
void CG_CenterPrint(const char* str, int y);
#else
void CG_TileClear(void);
void CG_ColorForHealth(vec4_t hcolor);
void CG_GetColorForHealth(int health, int armor, vec4_t hcolor);

void UI_DrawProportionalString(int x, const int y, const char* str, const int style, vec4_t color, int font);
void CG_DrawProportionalString(int x, const int y, const char* str, const int style, vec4_t color);
void CG_DrawSmallProportionalString(int x, const int y, const char* str, const int style, vec4_t color);
void CG_DrawScaledProportionalString(int x, int y, const char* str, int style, vec4_t color, float scale);
void CG_DrawRect(float x, float y, float width, float height, float size, const float* color);
void CG_DrawSides(float x, float y, float w, float h, float size);
void CG_DrawTopBottom(float x, float y, float w, float h, float size);

//
// cg_draw.c, cg_newDraw.c
//
extern	int sortedTeamPlayers[TEAM_MAXOVERLAY];
extern	int	numSortedTeamPlayers;
extern  char systemChat[256];

void CG_AddLagometerFrameInfo(void);
void CG_AddLagometerSnapshotInfo(const snapshot_t* snap);
void CG_CenterPrint(const char* str, int y, int char_width);
void CG_DrawHead(float x, float y, float w, float h, int clientNum);
#endif
void CG_DrawActive(stereoFrame_t stereo_view);
#ifdef SP_GAME
void CG_ScrollText(const char* str, int iPixelWidth);
void CG_CaptionText(const char* str, int sound);
void CG_CaptionTextStop();

//
// cg_text.c
//
void CG_DrawScrollText();
void CG_DrawCaptionText();
void CG_DrawCenterString();

//
// cg_player.c
//
void CG_AddGhoul2Mark(const int type, const float size, vec3_t hitloc, vec3_t hitdirection,
	const int entnum, vec3_t entposition, const float entangle, CGhoul2Info_v& ghoul2,
	vec3_t modelScale, const int lifeTime = 0, const int firstModel = 0, const vec3_t uaxis = nullptr);
void CG_Player(centity_t* cent);
const playerState_t* CG_MyVehiclePS(); // playerState of the vehicle the local player rides (MP: predictedVehicleState)
#else
void CG_DrawFlagModel(float x, float y, float w, float h, int team, qboolean force_2d);
void CG_DrawTeamBackground(int x, int y, int w, int h, float alpha, int team);
void CG_OwnerDraw(float x, float y, float w, float h, float text_x, float text_y, int ownerDraw, int ownerDrawFlags, int align, float special, float scale, vec4_t color, qhandle_t shader, int textStyle, int font);
void CG_Text_Paint(float x, float y, float scale, vec4_t color, const char* text, float adjust, int limit, int style, int i_menu_font);
int CG_Text_Width(const char* text, float scale, int i_menu_font);
int CG_Text_Height(const char* text, float scale, int i_menu_font);
float CG_GetValue(int owner_draw);
qboolean CG_OwnerDrawVisible(int flags);
void CG_RunMenuScript(char** args);
qboolean CG_DeferMenuScript(char** args);
void CG_ShowResponseHead(void);
void CG_GetTeamColor(vec4_t* color);
const char* CG_GetGameStatusText(void);
const char* CG_GetKillerText(void);
void CG_Draw3DModel(float x, float y, float w, float h, qhandle_t model, void* ghoul2, int g2_radius, qhandle_t skin, vec3_t origin, vec3_t angles);
qboolean CG_YourTeamHasFlag(void);
qboolean CG_OtherTeamHasFlag(void);
qhandle_t CG_StatusHandle(int task);
void CG_LedgeMantleStart(int entNum, int parm); // EV_LEDGE_MANTLE: the pull up starts parm / 255 through its clip

//
// cg_player.c
//
qboolean CG_RagDoll(centity_t* cent, vec3_t forced_angles);
int CG_JoltRagState(const centity_t* cent);
qboolean CG_JoltRagDraw(centity_t* cent, vec3_t forced_angles);
qboolean CG_JoltRagPlace(const centity_t* cent, vec3_t origin);
qboolean CG_JoltRagDrawn(const centity_t* cent);
void CG_JoltRagAfterFootIK(centity_t* cent);
void CG_JoltRagUndraw(centity_t* cent);
qboolean CG_RagGripSwingPlace(const centity_t* cent, vec3_t place); // a held body that swings: where it is drawn (DH 2026-12-03)
// cut-off parts go limp (cg_limbbody.c, DH 2026-12-03)
void CG_LimbBodyFrame(centity_t* cent);
void CG_LimbBodyForget(const centity_t* cent);
qboolean CG_G2TraceCollide(trace_t* tr, const vec3_t mins, const vec3_t maxs, const vec3_t last_valid_start, const vec3_t last_valid_end);
void CG_AddGhoul2Mark(const int shader, const float size, vec3_t start, vec3_t end, const int entnum,
	vec3_t entposition, const float entangle, void* ghoul2, vec3_t scale, const int lifeTime);

void CG_CreateNPCClient(clientInfo_t** ci);
int FindGender(const char* model_path, const centity_t* cent);
void CG_DestroyNPCClient(clientInfo_t** ci);

void CG_Player(centity_t* cent);
#endif
void CG_ResetPlayerEntity(centity_t* cent);
#ifdef SP_GAME
void CG_AddRefEntityWithPowerups(refEntity_t* ent, int powerups, centity_t* cent);
void CG_GetTagWorldPosition(refEntity_t* model, const char* tag, vec3_t pos, vec3_t axis[3]);
#else
qboolean CG_SaberSliceApply(centity_t* cent, refEntity_t* ent);
qboolean CG_SaberSlicePiece(centity_t* cent);
void CG_SaberSliceClear(centity_t* cent);
void CG_SaberSliceTransfer(centity_t* body, centity_t* from);
qboolean CG_SaberSliceOwnedModes(const centity_t* cent, int cut, const char* const* bones, int count, signed char* modes);
void CG_AddRefEntityWithPowerups(const refEntity_t* ent, const entityState_t* state);
void CG_NewClientInfo(int clientNum, qboolean entities_initialized);
sfxHandle_t	CG_CustomSound(int clientNum, const char* sound_name);
#endif
void CG_PlayerShieldHit(int entityNum, vec3_t dir, int amount);

#ifndef SP_GAME
//
// cg_predict.c
//
void CG_BuildSolidList(void);
#endif

//
// cg_predict.c
//
int CG_PointContents(const vec3_t point, int passEntityNum);
void CG_Trace(trace_t* result, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end,
	int skip_number, int mask);
#ifdef SP_GAME
void CG_PredictPlayerState();

//
// cg_events.c
//
void CG_CheckEvents(centity_t* cent);
#else
void CG_G2Trace(trace_t* result, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end,
	int skip_number, int mask);
void CG_PredictPlayerState(void);
void CG_SaberTargetLock(void); // cg_draw.c, saber block target lock (g_saberTargetLock)
void CG_VehicleTargetLock(void); // cg_draw.c, vehicle target lock (g_vehicleTargetLock)
void CG_GunTargetLock(void); // cg_draw.c, gun target lock (g_gunTargetLock)
void CG_LoadDeferredPlayers(void);

//
// cg_events.c
//
void CG_CheckEvents(centity_t* cent);
int CG_EventParmFromNet(int event, int eventParm);
#endif
const char* CG_PlaceString(int rank);
void CG_EntityEvent(centity_t* cent, vec3_t position);

#ifdef SP_GAME
//
// cg_ents.c
//
vec3_t* CG_SetEntitySoundPosition(const centity_t* cent);
#else
void CG_PainEvent(centity_t* cent, int health);
void CG_ReattachLimb(centity_t* source);
int CG_NPCLimbsCut(const centity_t* cent); // the limbs a script cut off him (cg_players.c)
fxHandle_t CG_SaberBloodEffectForMode(void);

//
// cg_ents.c
//

void CG_S_AddLoopingSound(int entityNum, const vec3_t origin, const vec3_t velocity, sfxHandle_t sfx);
void CG_S_AddRealLoopingSound(int entityNum, const vec3_t origin, const vec3_t velocity, sfxHandle_t sfx);
void CG_S_StopLoopingSound(int entityNum, sfxHandle_t sfx);
void CG_S_UpdateLoopingSounds(int entityNum);

void CG_SetEntitySoundPosition(const centity_t* cent);
#endif
void CG_AddPacketEntities(qboolean is_portal);
#ifdef SP_GAME
void CG_Beam(const centity_t* cent, int color);
void CG_AdjustPositionForMover(const vec3_t in, int mover_num, int at_time, vec3_t out);
#else
void CG_ManualEntityRender(centity_t* cent);
void CG_Beam(const centity_t* cent);
void CG_AdjustPositionForMover(const vec3_t in, int mover_num, int from_time, int to_time, vec3_t out);
#endif

void CG_PositionEntityOnTag(refEntity_t* entity, const refEntity_t* parent,
	qhandle_t parent_model, const char* tag_name);
#ifdef SP_GAME
void CG_PositionRotatedEntityOnTag(refEntity_t* entity, const refEntity_t* parent,
	qhandle_t parent_model, const char* tag_name, orientation_t* tag_orient);

/*
Ghoul2 Insert Start
*/
void ScaleModelAxis(refEntity_t* ent);
/*
Ghoul2 Insert End
*/

//
// cg_weapons.c
//
void CG_NextWeapon_f();
void CG_PrevWeapon_f();
void CG_Weapon_f();
void CG_DPNextWeapon_f();
void CG_DPPrevWeapon_f();
void CG_DPNextInventory_f();
void CG_DPPrevInventory_f();
void CG_DPNextForcePower_f();
void CG_DPPrevForcePower_f();
// the weapon / force wheel (cg_main.cpp)
void CG_MDWheel_Down_f();
void CG_MDWheel_ForceDown_f();
void CG_MDWheel_Up_f();
void CG_MDWheel_ForceUp_f();
void CG_MDWheel_Menu_f();
void CG_MDWheel_Reset();
void CG_MDWheel_Frame();
void CG_DrawMDWheel();
qboolean CG_MDWheel_SwitchRing();
qboolean CG_MDWheel_BlocksButtons();
float CG_MDWheel_SensitivityScale();
#else
void CG_PositionRotatedEntityOnTag(refEntity_t* entity, const refEntity_t* parent,
	qhandle_t parent_model, const char* tag_name);

/*
Ghoul2 Insert Start
*/
void ScaleModelAxis(refEntity_t* ent);
/*
Ghoul2 Insert End
*/

//
// cg_turret.c
//
void TurretClientRun(centity_t* ent);

//
// cg_weapons.c
//
void CG_GetClientWeaponMuzzleBoltPoint(const int cl_index, vec3_t to);
void CG_GetClientWeaponMuzzleBoltPointduals(const int cl_index, vec3_t to, const qboolean leftweap);

void CG_NextWeapon_f(void);
void CG_PrevWeapon_f(void);
void CG_Weapon_f(void);
void CG_WeaponClean_f(void);
#endif

void CG_RegisterWeapon(int weapon_num);
void CG_RegisterItemVisuals(int itemNum);
#ifdef SP_GAME
void CG_RegisterItemSounds(int itemNum);
#endif

void CG_FireWeapon(centity_t* cent, const qboolean alt_fire);
#ifdef SP_GAME
// weapon variants (2026-10-31, cg_weapons.cpp): the SJE guns, see weapons.h (the gun model in the hand is the game's)
const char* CG_WeaponVariantMuzzleFx(const entityState_t* es, qboolean alt_fire);
void CG_WeaponVariantFireSound(const centity_t* cent, qboolean alt_fire);
qboolean CG_WeaponVariantMissile(centity_t* cent);
qboolean CG_WeaponVariantImpact(const entityState_t* es, vec3_t origin, vec3_t dir, qboolean hit_body, qboolean alt_fire);
qhandle_t CG_WeaponVariantIcon(int weapon, qhandle_t stock_icon);

void CG_AddViewWeapon(playerState_t* ps);
void CG_AddViewWeaponDuals(playerState_t* ps);
void CG_DrawWeaponSelect();

void CG_OutOfAmmoChange(); // should this be in pmove?

//
// cg_marks.c
//
void CG_InitMarkPolys();
void CG_AddMarks();
#else
void cg_missile_hit_wall(int weapon, vec3_t origin, vec3_t dir, qboolean alt_fire, int charge, int powerups);
void cg_missile_hit_player(int weapon, vec3_t origin, vec3_t dir, qboolean alt_fire, int powerups);

void CG_AddViewWeapon(playerState_t* ps);
void cg_add_player_weaponduals(refEntity_t* parent, playerState_t* ps, centity_t* cent, vec3_t new_angles, qboolean third_person, qboolean leftweap);
void CG_AddPlayerWeapon(refEntity_t* parent, playerState_t* ps, centity_t* cent, vec3_t new_angles, qboolean third_person);
void CG_DrawWeaponSelect(void);
void CG_DrawIconBackground(void);

void CG_OutOfAmmoChange(int old_weapon);	// should this be in pmove?

//
// cg_marks.c
//
void	CG_InitMarkPolys(void);
void	CG_AddMarks(void);
#endif
void CG_ImpactMark(qhandle_t mark_shader,
	const vec3_t origin, const vec3_t dir,
	float orientation,
	float red, float green, float blue, float alpha,
	qboolean alphaFade,
	float radius, qboolean temporary);

//
// cg_localents.c
//
#ifdef SP_GAME
void CG_InitLocalEntities();
localEntity_t* CG_AllocLocalEntity();
void CG_AddLocalEntities();

//
// cg_effects.c
//

/*localEntity_t *CG_MakeExplosion( vec3_t origin, vec3_t dir,
								qhandle_t hModel, int numframes, qhandle_t shader, int msec,
								qboolean isSprite, float scale = 1.0f );// Overloaded

localEntity_t *CG_MakeExplosion( vec3_t origin, vec3_t dir,
								qhandle_t hModel, int numframes, qhandle_t shader, int msec,
								qboolean isSprite, float scale, int flags );// Overloaded
*/
localEntity_t* CG_AddTempLight(vec3_t origin, float scale, vec3_t color, int msec);
#else
void	CG_InitLocalEntities(void);
localEntity_t* CG_AllocLocalEntity(void);
void	CG_AddLocalEntities(void);

//
// cg_effects.c
//
localEntity_t* CG_SmokePuff(const vec3_t p,
	const vec3_t vel,
	float radius,
	float r, float g, float b, float a,
	float duration,
	int start_time,
	int fade_in_time,
	int le_flags,
	qhandle_t hShader);
void CG_BubbleTrail(vec3_t start, vec3_t end, float spacing);
void CG_GlassShatter(int entnum, vec3_t dmg_pt, vec3_t dmg_dir, float dmg_radius, int max_shards);
void CG_ScorePlum(int client, vec3_t org, int score);

void CG_GibPlayer(vec3_t player_origin);
void CG_GibPlayerHeadshot(vec3_t player_origin);

void CG_Chunks(int owner, vec3_t origin, const vec3_t mins, const vec3_t maxs,
	float speed, int num_chunks, material_t chunk_type, int custom_chunk, float base_scale);
void CG_MiscModelExplosion(vec3_t mins, vec3_t maxs, int size, material_t chunk_type);

localEntity_t* CG_MakeExplosion(vec3_t origin, vec3_t dir,
	qhandle_t h_model, int numFrames, qhandle_t shader, int msec,
	qboolean is_sprite, float scale, int flags);// Overloaded in single player
#endif

void CG_TestLine(vec3_t start, vec3_t end, int time, unsigned int color, int radius);

void CG_BlockLine(vec3_t start, vec3_t end, int time, unsigned int color, int radius);

void CG_GrappleLine(vec3_t start, vec3_t end, int time, unsigned int color, int radius);
void CG_GrappleStartpoint(vec3_t start_pos);
void CG_StunStartpoint(vec3_t start_pos);

#ifdef SP_GAME
//
// cg_snapshot.c
//
void CG_ProcessSnapshots();

//
// cg_info.c
//
void CG_DrawInformation(void);

//
// cg_scoreboard.c
//
qboolean CG_DrawScoreboard();
extern void CG_MissionCompletion();

//
// cg_consolecmds.c
//
qboolean CG_ConsoleCommand();
void CG_InitConsoleCommands();

//
// cg_servercmds.c
//
void CG_ExecuteNewServerCommands(int latestSequence);
void CG_ParseServerinfo();

//
// cg_playerstate.c
//
void CG_Respawn();
void CG_TransitionPlayerState(playerState_t* ps, playerState_t* ops);

// cg_credits.cpp
//
void CG_Credits_Init(const char* psStripReference, vec4_t* pv4Color);
qboolean CG_Credits_Running();
qboolean CG_Credits_Draw();

//===============================================

//
// system calls
// These functions are how the cgame communicates with the main game system
//

// print message on the local console
void cgi_Printf(const char* fmt);

// abort the game
NORETURN void cgi_Error(const char* fmt);

// milliseconds should only be used for performance tuning, never
// for anything game related.  Get time from the CG_DrawActiveFrame parameter
int cgi_Milliseconds();

// console variable interaction
void cgi_Cvar_Register(vmCvar_t* vmCvar, const char* varName, const char* defaultValue, int flags);
void cgi_Cvar_Update(vmCvar_t* vmCvar);
void cgi_Cvar_Set(const char* var_name, const char* value);

// ServerCommand and ConsoleCommand parameter access
int cgi_Argc();
void cgi_Argv(int n, char* buffer, int bufferLength);
void cgi_Args(char* buffer, int bufferLength);

// filesystem access
// returns length of file
int cgi_FS_FOpenFile(const char* qpath, fileHandle_t* f, fsMode_t mode);
int cgi_FS_Read(void* buffer, int len, fileHandle_t f);
int cgi_FS_Write(const void* buffer, int len, fileHandle_t f);
void cgi_FS_FCloseFile(fileHandle_t f);

// add commands to the local console as if they were typed in
// for map changing, etc.  The command is not executed immediately,
// but will be executed in order the next time console commands
// are processed
void cgi_SendConsoleCommand(const char* text);

// register a command name so the console can perform command completion.
// FIXME: replace this with a normal console command "defineCommand"?
void cgi_AddCommand(const char* cmdName);

// send a string to the server over the network
void cgi_SendClientCommand(const char* s);

// force a screen update, only used during gamestate load
void cgi_UpdateScreen();

//RMG
void cgi_RMG_Init(int terrainID, const char* terrainInfo);
int cgi_CM_RegisterTerrain(const char* terrainInfo);
void cgi_RE_InitRendererTerrain(const char* terrainInfo);

// model collision
void cgi_CM_LoadMap(const char* mapname, qboolean subBSP);
int cgi_CM_NumInlineModels();
clipHandle_t cgi_CM_InlineModel(int index); // 0 = world, 1+ = bmodels
clipHandle_t cgi_CM_TempBoxModel(const vec3_t mins, const vec3_t maxs); //, const int contents );
int cgi_CM_PointContents(const vec3_t p, clipHandle_t model);
int cgi_CM_TransformedPointContents(const vec3_t p, clipHandle_t model, const vec3_t origin, const vec3_t angles);
void cgi_CM_BoxTrace(trace_t* results, const vec3_t start, const vec3_t end,
	const vec3_t mins, const vec3_t maxs,
	clipHandle_t model, int brushmask);
void cgi_CM_TransformedBoxTrace(trace_t* results, const vec3_t start, const vec3_t end,
	const vec3_t mins, const vec3_t maxs,
	clipHandle_t model, int brushmask,
	const vec3_t origin, const vec3_t angles);

// Returns the projection of a polygon onto the solid brushes in the world
int cgi_CM_MarkFragments(int numPoints, const vec3_t* points,
	const vec3_t projection,
	int maxPoints, vec3_t pointBuffer,
	int maxFragments, markFragment_t* fragmentBuffer);

// normal sounds will have their volume dynamically changed as their entity
// moves and the listener moves
void cgi_S_StartSound(const vec3_t origin, int entityNum, int entchannel, sfxHandle_t sfx);
void cgi_S_StopSounds();

// a local sound is always played full volume
void cgi_S_StartLocalSound(sfxHandle_t sfx, int channelNum);
void cgi_S_ClearLoopingSounds();
void cgi_S_AddLoopingSound(int entityNum, const vec3_t origin, const vec3_t velocity, sfxHandle_t sfx,
	soundChannel_t chan = CHAN_AUTO);
void cgi_S_UpdateEntityPosition(int entityNum, const vec3_t origin);

// repatialize recalculates the volumes of sound as they should be heard by the
// given entityNum and position
void cgi_S_Respatialize(int entityNum, const vec3_t origin, vec3_t axis[3], qboolean inwater);
sfxHandle_t cgi_S_RegisterSound(const char* sample); // returns buzz if not found
void cgi_S_StartBackgroundTrack(const char* intro, const char* loop, qboolean bForceStart); // empty name stops music
float cgi_S_GetSampleLength(sfxHandle_t sfx);

void cgi_R_LoadWorldMap(const char* mapname);
void cgi_R_WorldSurfacesApart(const int* surfaces, int count);
qboolean cgi_R_HideWorldSurface(int surface, qboolean hide);
void cgi_FS_VirtualFile(const char* qpath, const void* data, int len);
// a model the game draws closed (shared/game/md_closedmodel.h): made from the map's one before the renderer reads it
void CG_ClosedModelMake(const char* name);

// all media should be registered during level startup to prevent
// hitches during gameplay
qhandle_t cgi_R_RegisterModel(const char* name); // returns rgb axis if not found
qhandle_t cgi_R_RegisterSkin(const char* name);
qhandle_t cgi_R_RegisterShader(const char* name); // returns default shader if not found
qhandle_t cgi_R_RegisterShaderNoMip(const char* name); // returns all white if not found
qhandle_t cgi_R_RegisterFont(const char* name);
int cgi_R_Font_StrLenPixels(const char* text, int iFontIndex, float scale = 1.0f);
int cgi_R_Font_StrLenChars(const char* text);
int cgi_R_Font_HeightPixels(int iFontIndex, float scale = 1.0f);
void cgi_R_Font_DrawString(int ox, int oy, const char* text, const float* rgba, int setIndex, int iMaxPixelWidth,
	float scale = 1.0f, float aspectCorrection = 1.0f);
qboolean cgi_Language_IsAsian();
qboolean cgi_Language_UsesSpaces();
unsigned cgi_AnyLanguage_ReadCharFromString(const char* psText, int* pi_advance_count,
	qboolean* pbIsTrailingPunctuation = nullptr);

void cgi_R_SetRefractProp(float alpha, float stretch, qboolean prepost, qboolean negate);

// a scene is built up by calls to R_ClearScene and the various R_Add functions.
// Nothing is drawn until R_RenderScene is called.
void cgi_R_ClearScene();
void cgi_R_AddRefEntityToScene(const refEntity_t* re);
void cgi_R_GetLighting(const vec3_t origin, vec3_t ambientLight, vec3_t directedLight, vec3_t ligthDir);

//used by miscents
qboolean cgi_R_inPVS(vec3_t p1, vec3_t p2);

// polys are intended for simple wall marks, not really for doing
// significant construction
void cgi_R_AddPolyToScene(qhandle_t hShader, int numVerts, const polyVert_t* verts);
void cgi_R_AddLightToScene(const vec3_t org, float intensity, float r, float g, float b);
void cgi_R_RenderScene(const refdef_t* fd);
void cgi_R_SetColor(const float* rgba); // NULL = 1,1,1,1
void cgi_R_DrawStretchPic(float x, float y, float w, float h,
	float s1, float t1, float s2, float t2, qhandle_t hShader);
void cgi_R_DrawScreenShot(float x, float y, float w, float h); // JKO save game screenshot

void cgi_R_ModelBounds(qhandle_t model, vec3_t mins, vec3_t maxs);
void cgi_R_LerpTag(orientation_t* tag, qhandle_t mod, int startFrame, int endFrame, float frac, const char* tagName);
// Does weird, barely controllable rotation behaviour
void cgi_R_DrawRotatePic(float x, float y, float w, float h,
	float s1, float t1, float s2, float t2, float a, qhandle_t hShader, float aspectCorrection);
// rotates image around exact center point of passed in coords
void cgi_R_DrawRotatePic2(float x, float y, float w, float h,
	float s1, float t1, float s2, float t2, float a, qhandle_t hShader, float aspectCorrection);
void cgi_R_SetRangeFog(float range);
void cgi_R_LAGoggles();
void cgi_R_Scissor(float x, float y, float w, float h);

// The glconfig_t will not change during the life of a cgame.
// If it needs to change, the entire cgame will be restarted, because
// all the qhandle_t are then invalid.
void cgi_GetGlconfig(glconfig_t* glconfig);

// the gamestate should be grabbed at startup, and whenever a
// configstring changes
void cgi_GetGameState(gameState_t* gamestate);

// cgame will poll each frame to see if a newer snapshot has arrived
// that it is interested in.  The time is returned seperately so that
// snapshot latency can be calculated.
void cgi_GetCurrentSnapshotNumber(int* snapshotNumber, int* serverTime);

// a snapshot get can fail if the snapshot (or the entties it holds) is so
// old that it has fallen out of the client system queue
qboolean cgi_GetSnapshot(int snapshotNumber, snapshot_t* snapshot);

qboolean cgi_GetDefaultState(int entityIndex, entityState_t* state);

// retrieve a text command from the server stream
// the current snapshot will hold the number of the most recent command
// qfalse can be returned if the client system handled the command
// argc() / argv() can be used to examine the parameters of the command
qboolean cgi_GetServerCommand(int serverCommandNumber);

// returns the most recent command number that can be passed to GetUserCmd
// this will always be at least one higher than the number in the current
// snapshot, and it may be quite a few higher if it is a fast computer on
// a lagged connection
int cgi_GetCurrentCmdNumber();
qboolean cgi_GetUserCmd(int cmdNumber, usercmd_t* ucmd);

// used for the weapon select and zoom
void cgi_SetUserCmdValue(int stateValue, float sensitivityScale, float mPitchOverride, float mYawOverride,
	float keyPitchScale, float keyYawScale);
void cgi_SetUserCmdAngles(float pitchOverride, float yawOverride, float rollOverride);

void cgi_S_UpdateAmbientSet(const char* name, vec3_t origin);
void cgi_AS_ParseSets();
void cgi_AS_AddPrecacheEntry(const char* name);
int cgi_S_AddLocalSet(const char* name, vec3_t listener_origin, vec3_t origin, int entID, int time);
sfxHandle_t cgi_AS_GetBModelSound(const char* name, int stage);

void CG_DrawMiscEnts();

//-----------------------------
// Effects related prototypes
//-----------------------------

void FX_YellowLightningStrike(vec3_t start, vec3_t end);
void FX_LightningStrike(vec3_t start, vec3_t end);
#else
void CG_InitGlass(void);

//
// cg_snapshot.c
//
void CG_ProcessSnapshots(void);

//
// cg_info.c
//
void CG_LoadingString(const char* s);
void CG_LoadingItem(int itemNum);
void CG_LoadingClient(int clientNum);
void CG_DrawInformation(void);

//
// cg_spawn.c
//
qboolean	CG_SpawnString(const char* key, const char* default_string, char** out);
// spawn string returns a temporary reference, you must CopyString() if you want to keep it
qboolean	CG_SpawnFloat(const char* key, const char* default_string, float* out);
qboolean	CG_SpawnInt(const char* key, const char* default_string, int* out);
qboolean	CG_SpawnBoolean(const char* key, const char* default_string, qboolean* out);
qboolean	CG_SpawnVector(const char* key, const char* default_string, float* out);
void		CG_ParseEntitiesFromString(void);
// the map's crates the server made things of (CS_MAP_STATICS): out of this client's collision and drawing; back at the end
void		CG_MapStaticsUpdate(void);
// the map's big crates of brushes (cg_mapcrates.c, CS_MAP_CRATES): drawn as models, their surfaces hidden
void		CG_CratesBeforeWorld(void);
void		CG_CratesAfterWorld(void);
void		CG_MapCratesUpdate(void);
void		CG_MapCratesRestore(void);
void		CG_DrawCrates(void);
void		CG_MapStaticsRestore(void);
// a model the server draws closed (shared/game/md_closedmodel.h): made from the map's one before the renderer reads it
void		CG_ClosedModelMake(const char* name);

//
// cg_scoreboard.c
//
qboolean CG_DrawOldScoreboard(void);

//
// cg_consolecmds.c
//
qboolean CG_ConsoleCommand(void);
void CG_InitConsoleCommands(void);

//
// cg_credits.c (Missions: the closing credits of a campaign)
int CG_MissionSide(void); // (cg_servercmds.c "mdark": the NPC team a mission's players are on, NPCTEAM_PLAYER everywhere else)
qboolean cg_missionDarkSide; // (Missions: the players are on the dark side, cg_servercmds.c "mdark")
void CG_Credits_Start(qboolean darkSide);
qboolean CG_Credits_Active(void);
void CG_Credits_Stop(void);
void CG_Credits_Frame(void);

// cg_servercmds.c
//
void CG_ExecuteNewServerCommands(int latestSequence);
void CG_ParseServerinfo(void);
void CG_SetConfigValues(void);
void CG_ShaderStateChanged(void);

//
// cg_playerstate.c
//
int CG_IsMindTricked(int trick_index1, int trick_index2, int trick_index3, int trick_index4, int client);
void CG_Respawn(void);
void CG_TransitionPlayerState(const playerState_t* ps, playerState_t* ops);
void CG_CheckChangedPredictableEvents(const playerState_t* ps);

//
// cg_siege.c
//
void CG_InitSiegeMode(void);
qboolean CG_SiegeMissionsTFFA(void); // SJE (2026-10-16): siege missions in Team FFA (cg_saga.c)
void CG_DrawSiegeMissionObjectives(void);
void CG_DrawSiegeMessageNonMenu(const char* str);
void CG_SiegeRoundOver(centity_t* ent, int won);
void CG_SiegeObjectiveCompleted(centity_t* ent, const int won, const int objectivenum);
void CG_TrueViewInit(void);
void CG_AdjustEyePos(const char* modelName);
void CG_TrueViewCheckModel(const char* modelName); // the player's model changed: its trueview.cfg eye position
void CG_TrueViewSave_f(void); // "trueview_save [value]": saves the player's model with its eye position in trueview.cfg

//===============================================

void		BG_CycleInven(playerState_t* ps, int direction);
int			BG_ProperForceIndex(int power);
void		bg_cycle_force(playerState_t* ps, int direction);

const char* CG_GetStringEdString(char* refSection, char* refName);

void FX_TurretProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon);
void FX_TurretHitWall(vec3_t origin, vec3_t normal);
void FX_TurretHitPlayer(vec3_t origin, vec3_t normal, qboolean humanoid);

void FX_ConcussionHitWall(vec3_t origin, vec3_t normal);
void FX_ConcussionHitPlayer(vec3_t origin, vec3_t normal, qboolean humanoid);
void FX_ConcussionProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon);
void FX_ConcAltShot(vec3_t start, vec3_t end);

void FX_ForceDrained(vec3_t origin, vec3_t dir);

void FX_DestructionProjectileThink(centity_t* cent);
void FX_DestructionHitWall(vec3_t origin, vec3_t normal);
void FX_DestructionHitPlayer(vec3_t origin, vec3_t normal, qboolean humanoid);
#endif
// Weapon prototypes
void FX_BryarHitWall(vec3_t origin, vec3_t normal);
void FX_BryarAltHitWall(vec3_t origin, vec3_t normal, int power);
#ifdef SP_GAME
void FX_BryarHitPlayer(gentity_t* hit, vec3_t origin, vec3_t normal, qboolean humanoid);
void FX_BryarAltHitPlayer(gentity_t* hit, vec3_t origin, vec3_t normal, qboolean humanoid);
void FX_BryarsbdHitPlayer(gentity_t* hit, vec3_t origin, vec3_t normal, qboolean humanoid);
void FX_BryarsbdAltHitPlayer(gentity_t* hit, vec3_t origin, vec3_t normal, qboolean humanoid);
#else
void FX_BryarHitPlayer(vec3_t origin, vec3_t normal, qboolean humanoid);
void FX_BryarAltHitPlayer(vec3_t origin, vec3_t normal, qboolean humanoid);
#endif
void FX_BryarsbdHitWall(vec3_t origin, vec3_t normal);
void FX_BryarsbdAltHitWall(vec3_t origin, vec3_t normal, int power);

#ifdef SP_GAME
void FX_BlasterProjectileThink(centity_t* cent, const weaponInfo_s* weapon);
void FX_BlasterAltFireThink(centity_t* cent, const weaponInfo_s* weapon);
#else
void FX_BlasterProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon);
void FX_BlasterAltFireThink(centity_t* cent, const struct weaponInfo_s* weapon);
#endif
void FX_BlasterWeaponHitWall(vec3_t origin, vec3_t normal);
#ifdef SP_GAME
void FX_BlasterWeaponHitPlayer(gentity_t* hit, vec3_t origin, vec3_t normal, qboolean humanoid);

void FX_DroidekaProjectileThink(centity_t* cent, const weaponInfo_s* weapon);

void FX_DisruptorMainShot(vec3_t start, vec3_t end);
void FX_DisruptorAltShot(vec3_t start, vec3_t end, qboolean full_charge);
void FX_DisruptorAltMiss(vec3_t origin, vec3_t normal);

void FX_BowcasterHitWall(vec3_t origin, vec3_t normal);
void FX_BowcasterHitPlayer(gentity_t* hit, vec3_t origin, vec3_t normal, qboolean humanoid);

void FX_RepeaterHitWall(vec3_t origin, vec3_t normal);
void FX_CloneWeaponHitWall(vec3_t origin, vec3_t normal);
void FX_CloneWeaponHitPlayer(gentity_t* hit, vec3_t origin, vec3_t normal, qboolean humanoid);
void FX_RepeaterAltHitWall(vec3_t origin, vec3_t normal);
void FX_RepeaterHitPlayer(gentity_t* hit, vec3_t origin, vec3_t normal, qboolean humanoid);
void FX_RepeaterAltHitPlayer(gentity_t* hit, vec3_t origin, vec3_t normal, qboolean humanoid);

void FX_DEMP2_HitWall(vec3_t origin, vec3_t normal);
void FX_DEMP2_HitPlayer(gentity_t* hit, vec3_t origin, vec3_t normal, qboolean humanoid);
void FX_DEMP2_AltDetonate(vec3_t org, float size);

void FX_FlechetteProjectileThink(centity_t* cent, const weaponInfo_s* weapon);
void FX_FlechetteWeaponHitWall(vec3_t origin, vec3_t normal);
void FX_FlechetteWeaponHitPlayer(gentity_t* hit, vec3_t origin, vec3_t normal, qboolean humanoid);

void FX_DestructionProjectileThink(centity_t* cent);
void FX_DestructionHitWall(vec3_t origin, vec3_t normal);
void FX_DestructionHitPlayer(gentity_t* hit, vec3_t origin, vec3_t normal, qboolean humanoid);

void FX_BlastProjectileThink(centity_t* cent);
void FX_BlastHitWall(vec3_t origin, vec3_t normal);
void FX_BlastHitPlayer(vec3_t origin, vec3_t normal);

void FX_StrikeProjectileThink(centity_t* cent);
void FX_StrikeHitWall(vec3_t origin, vec3_t normal);
void FX_StrikeHitPlayer(vec3_t origin, vec3_t normal);

void FX_RocketHitWall(vec3_t origin, vec3_t normal);
void FX_RocketHitPlayer(vec3_t origin, vec3_t normal, qboolean humanoid);

void FX_ConcProjectileThink(centity_t* cent, const weaponInfo_s* weapon);
void FX_ConcHitWall(vec3_t origin, vec3_t normal);
void FX_ConcHitPlayer(gentity_t* hit, vec3_t origin, vec3_t normal, qboolean humanoid);
void FX_ConcAltShot(vec3_t start, vec3_t end);
void FX_ConcAltMiss(vec3_t origin, vec3_t normal);

void FX_EmplacedHitWall(vec3_t origin, vec3_t normal, qboolean eweb);
void FX_EmplacedHitPlayer(gentity_t* hit, vec3_t origin, vec3_t normal, qboolean eweb);
void FX_EmplacedProjectileThink(centity_t* cent, const weaponInfo_s* weapon);

void FX_ATSTMainHitWall(vec3_t origin, vec3_t normal);
void FX_ATSTMainHitPlayer(gentity_t* hit, vec3_t origin, vec3_t normal, qboolean humanoid);
void FX_ATSTMainProjectileThink(centity_t* cent, const weaponInfo_s* weapon);

void FX_TuskenShotProjectileThink(centity_t* cent, const weaponInfo_s* weapon);
void FX_TuskenShotWeaponHitWall(vec3_t origin, vec3_t normal);
void FX_TuskenShotWeaponHitPlayer(gentity_t* hit, vec3_t origin, vec3_t normal, qboolean humanoid);

void FX_NoghriShotProjectileThink(centity_t* cent, const weaponInfo_s* weapon);
void FX_NoghriShotWeaponHitWall(vec3_t origin, vec3_t normal);
void FX_NoghriShotWeaponHitPlayer(gentity_t* hit, vec3_t origin, vec3_t normal, qboolean humanoid);

void CG_BounceEffect(int weapon, vec3_t origin, vec3_t normal);
void CG_MissileStick(const centity_t* cent, const int weapon);

void cg_missile_hit_player(const centity_t* cent, int weapon, vec3_t origin, vec3_t dir, qboolean alt_fire);
void cg_missile_hit_wall(const centity_t* cent, int weapon, vec3_t origin, vec3_t dir, qboolean alt_fire);

void CG_DrawTargetBeam(vec3_t start, vec3_t end, vec3_t norm, const char* beam_fx, const char* impact_fx);

qboolean CG_VehicleWeaponImpact(centity_t* cent);

/*
Ghoul2 Insert Start
*/
// CG specific API access
void trap_G2_SetGhoul2ModelIndexes(CGhoul2Info_v& ghoul2, qhandle_t* modelList, const qhandle_t* skinList);
void CG_Init_CG();
#else
void FX_BlasterWeaponHitPlayer(vec3_t origin, vec3_t normal, qboolean humanoid);

void FX_EwebProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon);
void FX_EwebAltFireThink(centity_t* cent, const struct weaponInfo_s* weapon);
void FX_EwebWeaponHitWall(vec3_t origin, vec3_t normal);
void FX_EwebWeaponHitPlayer(vec3_t origin, vec3_t normal, qboolean humanoid);

void		CG_Init_CG(void);
void		CG_Init_CGents(void);
#endif

void CG_SetGhoul2Info(refEntity_t* ent, const centity_t* cent);

#ifdef SP_GAME
/*
Ghoul2 Insert End
*/
void trap_Com_SetOrgAngles(vec3_t org, vec3_t angles);
void trap_R_GetLightStyle(int style, color4ub_t color);
void trap_R_SetLightStyle(int style, int color);

int trap_CIN_PlayCinematic(const char* arg0, int xpos, int ypos, int width, int height, int bits,
	const char* psAudioFile = nullptr);
e_status trap_CIN_StopCinematic(int handle);
e_status trap_CIN_RunCinematic(int handle);
void trap_CIN_DrawCinematic(int handle);
void trap_CIN_SetExtents(int handle, int x, int y, int w, int h);
void* cgi_Z_Malloc(int size, int tag);
void cgi_Z_Free(void* ptr);

int cgi_SP_GetStringTextString(const char* text, char* buffer, int buffer_length);

void cgi_UI_Menu_Reset();
void cgi_UI_Menu_New(char* buf);
void cgi_UI_Menu_OpenByName(char* buf);
void cgi_UI_SetActive_Menu(char* name);
void cgi_UI_Parse_Int(int* value);
void cgi_UI_Parse_String(char* buf);
void cgi_UI_Parse_Float(float* value);
int cgi_UI_StartParseSession(char* menuFile, char** buf);
void cgi_UI_ParseExt(char** token);
void cgi_UI_MenuPaintAll();
void cgi_UI_MenuCloseAll();
void cgi_UI_String_Init();
int cgi_UI_GetMenuItemInfo(const char* menuFile, const char* itemName, int* x, int* y, int* w, int* h, vec4_t color,
	qhandle_t* background);
int cgi_UI_GetMenuInfo(char* menuFile, int* x, int* y, int* w, int* h);
void cgi_UI_Menu_Paint(void* menu, qboolean force);
void* cgi_UI_GetMenuByName(const char* menu);

void SetWeaponSelectTime();

void CG_PlayEffectBolted(const char* fx_name, const int modelIndex, const int boltIndex, const int entNum, vec3_t origin, const int i_loop_time = 0, const bool is_relative = false);
void CG_PlayEffectIDBolted(int fx_id, int modelIndex, int boltIndex, int entNum, vec3_t origin, int i_loop_time = 0, bool is_relative = false);
void CG_PlayEffectOnEnt(const char* fx_name, int clientNum, vec3_t origin, const vec3_t fwd);
void CG_PlayEffectIDOnEnt(int fx_id, int clientNum, vec3_t origin, const vec3_t fwd);
void CG_PlayEffect(const char* fx_name, vec3_t origin, const vec3_t fwd);
void CG_PlayEffectID(int fx_id, vec3_t origin, const vec3_t fwd);

void CG_ClearLightStyles();
void CG_RunLightStyles();
void CG_SetLightstyle(int i);

void CG_TrueViewInit();
void CG_AdjustEyePos(const char* modelName);
void CG_TrueViewCheckModel(const char* model_name); // the player's model changed: its trueview.cfg eye position
void CG_TrueViewSave_f(); // "trueview_save [value]": saves the player's model with its eye position in trueview.cfg

// continuous force effects started at most once per 16 ms per entity and effect (see CG_ContinuousFxReady, cg_players.cpp)
enum
{
	CFX_SHOCKED,
	CFX_STUNNED,
	CFX_DRAINED,
	CFX_LIGHTNING,
	CFX_LIGHTNING_STRIKE,
	CFX_ROSH,
	CFX_DRAIN,
	CFX_VIEW_LIGHTNING,
	CFX_VIEW_LIGHTNING_STRIKE,
	CFX_VIEW_DRAIN,
	CFX_NUM_SLOTS
};
qboolean CG_ContinuousFxReady(int ent_num, int slot);
#else
void CG_CreateBBRefEnts(entityState_t* s1, vec3_t origin);

void CG_InitG2Weapons(void);
void CG_ShutDownG2Weapons(void);
void CG_ScepterShutdown(void); // cg_players.c: Ragnos' scepter model
void CG_CopyG2WeaponInstance(const centity_t* cent, int weapon_num, void* to_ghoul2);
void* CG_G2WeaponInstance(const centity_t* cent, int weapon);

// weapon variants (2026-10-31, cg_weapons.c): the SJE guns, see bg_weapons.h
typedef struct cgWeaponVariant_s
{
	qboolean registered;
	void* g2; // in the hand (*flash bolt)
	void* g2Holster;
	qhandle_t icon;
	sfxHandle_t selectSound;
	sfxHandle_t sounds[2][MAX_WEAPON_VARIANT_SOUNDS];
	int numSounds[2];
	fxHandle_t muzzleFx[2];
	fxHandle_t shotFx[2];
	fxHandle_t missFx[2];
	fxHandle_t hitFx[2];
	qhandle_t shotModel[2];
	sfxHandle_t shotSound[2];
	// first person (2026-11-16, from Jedi Knight Galaxies): the gun's own view model, 0 = the base weapon's
	qboolean viewRegistered; // registered on first use
	qhandle_t viewModel;
	qhandle_t viewHands;
	qhandle_t viewBarrels[4];
	int numViewBarrels;
	qhandle_t viewSkinMain; // ammo counter skins (2026-11-16)
	qhandle_t viewDigitSkin[3];
	int numViewDigits;
} cgWeaponVariant_t;
const cgWeaponVariant_t* CG_WeaponVariant(int variant, int weapon);
const cgWeaponVariant_t* CG_WeaponVariantView(const playerState_t* ps); // 2026-11-16: the held gun's own first-person model
void CG_SetWeaponLooks(int clientNum, const char* hex); // the shop: a player's gun looks per weapon ("wvlooks")
void CG_WeaponVariantMuzzleFx(const entityState_t* es, fxHandle_t* muzzle_fx, fxHandle_t* alt_muzzle_fx);
void CG_PrecacheWeaponVariants(void); // map load (2026-11-01): every variant's media, cg_precacheWeaponVariants
qboolean CG_WeaponVariantMissile(centity_t* cent);
qboolean CG_WeaponVariantImpact(const entityState_t* es, vec3_t origin, vec3_t dir, qboolean hit_body, qboolean alt_fire);
qhandle_t CG_WeaponVariantIcon(int variant, int weapon);
void CG_CheckPlayerG2Weapons(const playerState_t* ps, centity_t* cent);

void CG_SetSiegeTimerCvar(int msec);

typedef struct scriptFace_s
{
	int eyes; // to do: 1 shut until told otherwise, 2 open, 3 blink as usual again
	int face; // the face to show ...
	int faceUntil; // ... until then
} scriptFace_t;
extern scriptFace_t cg_scriptFace[MAX_GENTITIES]; // cg_servercmds.c: the faces a script gave the figures (2026-12-22)
void CG_Subtitle_f(void); // cg_draw.c: the text of a script's voice line (2026-12-22)
void CG_SubtitleStop(void);

void	CG_ClearLightStyles(void);
void	CG_RunLightStyles(void);
void	CG_SetLightstyle(int i);

extern cgameImport_t* trap;
#endif
