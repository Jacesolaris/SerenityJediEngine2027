/*
===========================================================================
Things (DH 2026-12-08): what lies or stands in a map can be lifted, carried, thrown and stacked

A THING is a pick-up item, a model the map lets fall (misc_model_breakable with the "gravity" key - the boxes force
push and pull already moved) and, with g_thingProps, a small solid model that stands on the floor or on another thing:
a crate, a barrel, a chair, a gas tank (g_thingProps 1: by the model's name; 2: every solid breakable model). Not what
hangs on a wall, not what can be used or is led by a script, not what is bigger than g_thingMaxSize. Force Grasp and
Force Grip take a thing as they take a cut-off body part (wp_saber.cpp): lifted where it lay at level 1 and 2, carried
with the view at level 3; let go, it keeps the speed it had.

While a thing is held or in motion it is moved HERE, once every game frame (G_ThingRun, from G_RunFrame): its own
speed, gravity, its box swept through the world and through whoever stands in the way; it bounces a little, slides
with friction and comes to rest - on the floor or ON ANOTHER THING. The engine's traces do not see pick-up items
(they are no obstacle to anyone), so the tops of the other things are clipped by hand: what comes down on a thing
rests on it. A thing at rest looks under itself a few times a second and falls when its support is gone (lifted
away, picked up, destroyed); what rested on a thing is woken the moment that thing is taken. A thing whose middle
hangs over an edge slides off it.

A stack is not one piece: every thing in it has its own speed. What stands on a thing is lifted with it and goes down
with it as long as that does not sink faster than a fall; sideways only the friction between them takes it along, as
far as it reaches - pressed on harder while the one under it is lifted faster and faster, not at all while it falls.
Carried calmly, a crate on a crate stays on it; set going hard, swung round or stopped short, the upper one slides on
and may fall off; pulled down faster than a fall, it is left in the air for a moment.

With g_thingPhysics 1 the boxes do not turn: every entity collides as an upright box in this engine, so a thing
cannot tip over, lean or roll; a stack is boxes standing on boxes. g_thingPhysics 2 makes the things that are not
pick-up items rigid bodies that do (Jolt Physics: the part before G_ThingRun).

Drawn through TR_INTERPOLATE (from one game frame to the next, never through anything); at rest TR_STATIONARY.
The table is not saved: after a load a thing that was in the air is taken up again where it is and falls (with
g_thingPhysics 2 a thing that lay aslant gets the upright box round it as its body).
===========================================================================
*/
#include "game/shr_names.h"

/*
===========================================================================
Things (DH 2026-12-08): what lies or stands in a map can be lifted, carried, thrown and stacked
(multiplayer; single player's is code/game/g_things.cpp - the same rules, the same numbers)

A THING is a pick-up item (the ones Force Push moves: ammo, health, armor, holdables, a dropped weapon), a model the
map lets fall (misc_model_breakable with the "gravity" key) and, with g_thingProps, a small solid model that stands on
the floor or on another thing: a crate, a barrel, a chair, a gas tank (g_thingProps 1: by the model's name; 2: every
solid breakable model). Not what hangs on a wall, not what can be used or is led by a script, not what is bigger than
g_thingMaxSize, not a flag. Force Grasp and Force Grip take a thing as they take a cut-off body part (w_force.c):
lifted where it lay at level 1 and 2, carried with the view at level 3; let go, it keeps the speed it had. Players
only: a bot or an NPC grips the living.

While a thing is held or in motion it is moved HERE, once every server frame (G_ThingRun, from G_RunFrame): its own
speed, gravity, its box swept through the world and through whoever stands in the way; it bounces a little, slides
with friction and comes to rest - on the floor or ON ANOTHER THING. The engine's traces do not see pick-up items
(they are no obstacle to anyone), so the tops of the other things are clipped by hand: what comes down on a thing
rests on it. A thing at rest looks under itself a few times a second and falls when its support is gone (lifted
away, picked up, destroyed); what rested on a thing is woken the moment that thing is taken. A thing whose middle
hangs over an edge slides off it.

An item the map placed has its place: 30 seconds after it was last moved it is back there (ResetItem - the rule Force
Push has for the items it moves), and it respawns there when it was picked up somewhere else.

A stack is not one piece: every thing in it has its own speed. What stands on a thing is lifted with it and goes down
with it as long as that does not sink faster than a fall; sideways only the friction between them takes it along, as
far as it reaches - pressed on harder while the one under it is lifted faster and faster, not at all while it falls.
Carried calmly, a crate on a crate stays on it; set going hard, swung round or stopped short, the upper one slides on
and may fall off; pulled down faster than a fall, it is left in the air for a moment.

With g_thingPhysics 1 the boxes do not turn: every entity collides as an upright box in this engine, so a thing
cannot tip over, lean or roll; a stack is boxes standing on boxes. g_thingPhysics 2 makes the things that are not
pick-up items rigid bodies that do (Jolt Physics: the part before G_ThingRun).

The clients get it through TR_INTERPOLATE (from one snapshot to the next, never through anything); at rest
TR_STATIONARY.
===========================================================================
*/
#include "game/g_local.h"
#ifdef SP_GAME
#include "game/g_functions.h"
#include "game/b_local.h"
#include "game/wp_saber.h"
#else
#include "game/w_saber.h"
#endif
#include "game/g_things.h"
#include "game/md_physics.h"
#include "game/md_brushcrates.h"
#include "game/md_closedmodel.h"

#include "game/md_doorcrate.h"
#ifdef SP_GAME
extern void misc_model_breakable_gravity_init(gentity_t* ent, qboolean drop_to_floor);
extern void DoImpact(gentity_t* self, gentity_t* other, qboolean damage_self, const trace_t* trace);
extern void G_RunThink(gentity_t* ent);
#else
extern void misc_model_breakable_gravity_init(gentity_t* ent, qboolean dropToFloor);
extern void DoImpact(gentity_t* self, gentity_t* other, qboolean damageSelf);
#endif
extern void g_mover_touch_push_triggers(gentity_t* ent, vec3_t old_org);
extern void G_Knockdown(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, qboolean breakSaberLock);
extern qboolean PM_InKnockDown(const playerState_t* ps);
extern qboolean PM_InGetUp(const playerState_t* ps);

#ifdef SP_GAME
constexpr int THING_HOLD_TIMEOUT = 200; // ms without a word of the holder: let go
constexpr int THING_CHECK_TIME = 250; // ms between two looks under a thing at rest
constexpr float THING_EPSILON = 0.125f;
constexpr float THING_FRICTION = 600.0f; // units / s^2 on the ground
constexpr float THING_STOP_SPEED = 12.0f;
constexpr float THING_REST_SPEED = 8.0f; // units / s: a loaded game's crate slower than this was at rest (the physics sleeps below about 1)
constexpr float THING_HOLD_PULL = 8.0f; // 1 / s: how fast a held thing goes to its place
constexpr float THING_HOLD_SPEED = 500.0f;
constexpr float THING_HOLD_ACCEL = 5000.0f; // g_thingPhysics 2: units / s^2 - the most a hand changes a held thing's speed
constexpr float THING_STAND_WEIGHT = 80.0f; // g_thingPhysics 2: what one who stands on a thing weighs (kg: a person)
constexpr float THING_DENSITY = 20.0f; // g_thingPhysics 2: kg a cubic metre of a thing's box weighs - the hangar's crate (48 x 48 x
// 64 units: 1.2 x 1.2 x 1.6 m) 48 kg, as an empty wooden crate that size
constexpr float THING_LEAST_MASS = 2.0f;
constexpr float THING_KNOCK_MASS = 15.0f; // g_thingPhysics 2: a thing this heavy (kg) knocks a figure down (Jolt_KnockDown)
constexpr float THING_KNOCK_SPEED = 60.0f; // when it gives him this speed (units / s, 1.5 m/s), or is put down on his head
constexpr int THING_KNOCK_OFF_TIME = 500; // ms: one who stood a knock (a Jedi's flip) is met as an obstacle so long (Jolt_KnockAsRag)
constexpr float THING_FROM_ABOVE = 0.7f; // a knock comes down on him from above when it goes at him this much downwards ...
constexpr float THING_FOLD = 0.4f; // ... and then he goes back with this share of its speed as he goes down (Jolt_Knocked)
constexpr float THING_LOAD_FALL = 40.0f; // units / s: a thing on one's head that comes down faster is no load yet (Jolt_Loads)
// one whom a thing this heavy (kg: the hangar's crate weighs 48, one of 48 x 48 x 48 units 35) lies on stays down till it
// is gone (G_ThingsPinning; DH 2026-12-12) - a lighter one he shoves off as he gets up (G_ThingsShoveFrom)
constexpr float THING_PIN_MASS = 30.0f;
constexpr float THING_SHOVE_SPEED = 120.0f; // units / s: one getting up shoves a thing off the place he stands up in
constexpr float THING_SLIDE_OFF_SPEED = 120.0f; // units / s: a thing on the head of one it knocks down slides off him so
// (from his head to the floor it falls about 0.4 s: 50 units aside, by him - half a crate and half a body)
constexpr float THING_PUSH_GRIP = 0.6f; // g_thingPhysics 2: walking into a thing one pushes it with at most this times his weight
// (what his soles hold on the floor): the hangar's crate slides off slowly, two stacked do not move
constexpr float THING_PUSH_WALK = 120.0f; // g_thingPhysics 2: units / s - pushing a thing one walks, no faster (3 m/s)
constexpr float THING_MAX_SPEED = 1500.0f;
constexpr int THING_STACK_MAX = 12; // a thing and what stands on it, lifted together
constexpr int THING_PASSENGERS_MAX = 8; // the players and NPCs standing on such a stack that a lift takes along
constexpr int THING_THROWN_TIME = 1500; // ms after a push out of a hand in which no grip takes the thing
constexpr float THING_PUSH_SPEED = 600.0f; // units / s: the most a force push or pull gives a thing
constexpr float THING_PULL_STOP = 48.0f; // a pulled thing comes to a stop this far in front of the one who pulled
constexpr float THING_PUSH_LEVER = 0.25f; // g_thingPhysics 2: a push or pull turns a thing as a blow would where its sender
// looked, with this part of the lever (a shove, not a blow: the hangar's crate pushed near its top goes over forwards in the
// air, at its foot it leans back, at its middle it does not turn)
constexpr float THING_PUSH_TURN = 460.0f; // degrees / s: the most a push makes a thing turn (a small one is not spun round)
constexpr float THING_FEET_FREE = 12.0f; // g_thingPhysics 2: a player's body in the physics starts this far over his feet: it
// does not touch what he stands on (his weight is Jolt_Weights; pressed by both, a crate he stood still on crept away under
// him at 2 units / s and rocked)
constexpr float THING_JUMP_SPEED = 2000.0f; // g_thingPhysics 2: an obstacle that went further in one step than at this speed
// (units / s) jumped there (a teleporter, a respawn, setviewpos) - its body is put there, not moved through all between
constexpr float THING_PUSH_SLACK = 8.0f; // a line of sight this close by a thing counts as on it (one it misses: pushed at its middle)
constexpr float THING_BLAST_SPEED = 700.0f; // units / s: the most an explosion gives a thing (g_thingPhysics 2)
constexpr float THING_HIT_PUSH = 0.4f; // a hit (a shot, a blade): this much of a player's knockback from the same damage
// (a bolt nudges a big crate by 3 - 4 units, a blade knocks it some 20: the floor's friction takes the rest)
constexpr float THING_HIT_SPEED = 250.0f; // units / s: the most a hit gives a thing
constexpr float THING_HIT_TURN = 120.0f; // degrees / s: the most a hit makes it turn
constexpr float THING_HIT_INSIDE = 1.5f; // a hit on one of the map's own crates: this far in from where it landed is inside its box
constexpr float THING_SABER_POINTS = 60.0f; // a saber blow on a thing, as damage
constexpr float THING_SABER_AWAY = 0.5f; // ... it goes the way the blade goes, and this much away from who struck
constexpr float THING_SABER_NEAR = 2.0f; // a wall the saber's trace met is a crate of the map's own: this near its box, in units
constexpr float THING_SABER_DOWN = 0.25f; // ... and at most this much of it down
constexpr int THING_SABER_PAUSE = 300; // ms: one knock a swing
constexpr float THING_WIND = 4.0f; // g_thingPhysics 2: what the wind does to a thing in the air, by its weight (units / s^2 per unit of wind speed and mass)
constexpr float THING_WIND_HELD = 8.0f; // and to a held one (units / s per unit of wind speed and mass: it sways in the hand)

struct thing_t
{
#else
extern void NPC_SetAnim(gentity_t* ent, int setAnimParts, int anim, int setAnimFlags);

#define THING_HOLD_TIMEOUT 200 // ms without a word of the holder: let go
#define THING_CHECK_TIME 250 // ms between two looks under a thing at rest
#define THING_EPSILON 0.125f
#define THING_FRICTION 600.0f // units / s^2 on the ground
#define THING_STOP_SPEED 12.0f
#define THING_HOLD_PULL 8.0f // 1 / s: how fast a held thing goes to its place
#define THING_HOLD_SPEED 500.0f
#define THING_HOLD_ACCEL 5000.0f // g_thingPhysics 2: units / s^2 - the most a hand changes a held thing's speed
#define THING_STAND_WEIGHT 80.0f // g_thingPhysics 2: what one who stands on a thing weighs (kg: a person)
#define THING_DENSITY 20.0f // g_thingPhysics 2: kg a cubic metre of a thing's box weighs - the hangar's crate (48 x 48 x 64
// units: 1.2 x 1.2 x 1.6 m) 48 kg, as an empty wooden crate that size
#define THING_LEAST_MASS 2.0f
#define THING_KNOCK_MASS 15.0f // g_thingPhysics 2: a thing this heavy (kg) knocks a figure down (Jolt_KnockDown)
#define THING_KNOCK_SPEED 60.0f // when it gives him this speed (units / s, 1.5 m/s), or is put down on his head
#define THING_KNOCK_OFF_TIME 500 // ms: one who stood a knock (a Jedi's flip) is met as an obstacle so long (Jolt_KnockAsRag)
#define THING_FROM_ABOVE 0.7f // a knock comes down on him from above when it goes at him this much downwards ...
#define THING_FOLD 0.4f // ... and then he goes back with this share of its speed as he goes down (Jolt_Knocked)
#define THING_SHOVE_SPEED 120.0f // units / s: one getting up shoves a thing off the place he stands up in
// one whom a thing this heavy (kg: the hangar's crate weighs 48, one of 48 x 48 x 48 units 35) lies on stays down till it
// is gone (G_ThingsPinning; DH 2026-12-12) - a lighter one he shoves off as he gets up (G_ThingsShoveFrom)
#define THING_PIN_MASS 30.0f
#define THING_LOAD_FALL 40.0f // units / s: a thing on one's head that comes down faster is no load yet (Jolt_Loads)
#define THING_SLIDE_OFF_SPEED 120.0f // units / s: a thing on the head of one it knocks down slides off him so (from his
// head to the floor it falls about 0.4 s: 50 units aside, by him - half a crate and half a body)
#define THING_PUSH_GRIP 0.6f // g_thingPhysics 2: walking into a thing one pushes it with at most this times his weight (what
// his soles hold on the floor): the hangar's crate slides off slowly, two stacked do not move
#define THING_PUSH_WALK 120.0f // g_thingPhysics 2: units / s - pushing a thing one walks, no faster (3 m/s)
#define THING_MAX_SPEED 1500.0f
#define THING_LIFT 48.0f // levels 1 and 2: this far over where it lay (single player's forceGripOrg)
#define THING_CARRY_MIN 128.0f // level 3: carried no nearer to the hand than this, and no further than that
#define THING_CARRY_MAX 256.0f
#define THING_HOME_TIME 30000 // ms after it was last moved a map's item is back in its place
#define THING_STACK_MAX 12 // a thing and what stands on it, lifted together
#define THING_PASSENGERS_MAX 8 // the players and NPCs standing on such a stack that a lift takes along
#define THING_THROWN_TIME 1500 // ms after a push out of a hand in which no grip takes the thing
#define THING_PUSH_SPEED 600.0f // units / s: the most a force push or pull gives a thing
#define THING_PULL_STOP 48.0f // a pulled thing comes to a stop this far in front of the one who pulled
#define THING_PUSH_LEVER 0.25f // g_thingPhysics 2: a push or pull turns a thing as a blow would where its sender looked, with
// this part of the lever (a shove, not a blow: the hangar's crate pushed near its top goes over forwards in the air, at its
// foot it leans back, at its middle it does not turn)
#define THING_PUSH_TURN 460.0f // degrees / s: the most a push makes a thing turn (a small one is not spun round)
#define THING_FEET_FREE 12.0f // g_thingPhysics 2: a player's body in the physics starts this far over his feet: it does not
// touch what he stands on (his weight is Jolt_Weights; pressed by both, a crate he stood still on crept away under him at
// 2 units / s and rocked)
#define THING_JUMP_SPEED 2000.0f // an obstacle that went further in one step than at this speed (units / s) jumped there (a
// teleporter, a respawn, setviewpos) - its body is put there, not moved through all between
#define THING_PUSH_SLACK 8.0f // a line of sight this close by a thing counts as on it (one it misses: pushed at its middle)
#define THING_SIGHT_MASK (MASK_OPAQUE | CONTENTS_SOLID)
#define THING_BLAST_SPEED 700.0f // units / s: the most an explosion gives a thing (g_thingPhysics 2)
#define THING_HIT_PUSH 0.4f // a hit (a shot, a blade): this much of a player's knockback from the same damage (a bolt
// nudges a big crate by 3 - 4 units, a blade knocks it some 20: the floor's friction takes the rest)
#define THING_HIT_SPEED 250.0f // units / s: the most a hit gives a thing
#define THING_HIT_TURN 120.0f // degrees / s: the most a hit makes it turn
#define THING_HIT_INSIDE 1.5f // a hit on one of the map's own crates: this far in from where it landed is inside its box
#define THING_SABER_POINTS 60.0f // a saber blow on a thing, as damage
#define THING_SABER_AWAY 0.5f // ... it goes the way the blade goes, and this much away from who struck
#define THING_SABER_DOWN 0.25f // ... and at most this much of it down
#define THING_SABER_PAUSE 300 // ms: one knock a swing
#define THING_WIND 4.0f // g_thingPhysics 2: what the wind does to a thing in the air, by its weight (units / s^2 per unit of wind speed and mass)
#define THING_WIND_HELD 8.0f // and to a held one (units / s per unit of wind speed and mass: it sways in the hand)

typedef struct thing_s
{
#endif
	qboolean claimed;
	int stamp; // the entity's 'freetime' when it was claimed: the same through one life of the entity number
	qboolean awake; // held or in motion; not awake = at rest
	int holder; // who holds it (ENTITYNUM_NONE: nobody)
	int holdTime; // the holder's last word
	float holdDist; // how far from his hand it was when he took it
#ifndef SP_GAME
	vec3_t holdFrom; // where it lay when he took it
#endif
	vec3_t holdTo; // where the holder wants its origin
	vec3_t vel;
	qboolean grounded;
	int groundEnt;
	int quiet; // frames it has hardly moved
	int checkTime; // at rest: the next look under it
	int soundTime;
	int rideEnt; // the lift, the platform it stands on (ENTITYNUM_NONE: none)
	vec3_t rideOrg; // where that was a frame ago
	int thrownTime; // pushed out of a hand: it flies, no grip takes it before this time
	vec3_t went; // how far it went by itself in its last frame, per second (what stands on it: the friction works against this)
	float rise; // how much its speed up grew in that frame, per second (> 0: it was lifted faster, -gravity: it fell freely)
	int aimedPush; // the forcePushTime of the last push that turned it (each push turns it once)
#ifdef SP_GAME
};
#else
} thing_t;
#endif

static thing_t s_things[MAX_GENTITIES];
static int s_holds[MAX_GENTITIES]; // by holder: the thing he holds + 1
static byte s_aside[MAX_GENTITIES]; // for the moment no obstacle to a trace: the things that are moved together
static int s_knockTime[MAX_GENTITIES]; // a blade knocked it: not again before this time (a loaded game: from nought)

#ifdef SP_GAME
static cvar_t* g_thingPhysics = nullptr;
static cvar_t* g_thingProps = nullptr;
static cvar_t* g_thingMaxSize = nullptr;
static cvar_t* g_thingMapModels = nullptr;
static void Jolt_Reset(); // (g_thingPhysics 2, below)
static void Thing_StaticsReset(); // (the map's own crates, below)

static void Thing_Cvars()
{
	if (!g_thingPhysics)
	{
		// 2 = Jolt by default (DH 2026-12-12: "Soll g_thingPhysics standardmaessig auf 2 (Jolt) stehen? standard"); a map the
		// physics cannot read keeps the things of 1 (Jolt_On)
		g_thingPhysics = gi.cvar("g_thingPhysics", "2", CVAR_ARCHIVE);
		g_thingProps = gi.cvar("g_thingProps", "1", CVAR_ARCHIVE);
		g_thingMaxSize = gi.cvar("g_thingMaxSize", "96", CVAR_ARCHIVE);
		// the crates and barrels the map draws by itself (misc_model_static) become things when one takes them (g_thingPhysics
		// 2; read when a map starts - DH 2026-12-12: "kann man die misc_model_static trotzdem so anheben lassen?")
		g_thingMapModels = gi.cvar("g_thingMapModels", "1", CVAR_ARCHIVE);
	}
}

// a new map, a loaded game: nothing is known any more
void G_ThingsReset()
{
#else
static void Thing_ItemHomeTimer(gentity_t* ent);
static void Jolt_Reset(void); // (g_thingPhysics 2, below)
static void Thing_StaticsReset(void); // (the map's own crates, below)

// a new map: nothing is known any more
void G_ThingsReset(void)
{
#endif
	memset(s_things, 0, sizeof s_things);
	memset(s_holds, 0, sizeof s_holds);
	memset(s_aside, 0, sizeof s_aside);
	memset(s_knockTime, 0, sizeof s_knockTime);
#ifdef SP_GAME
	Thing_Cvars();
#endif
	Jolt_Reset();
	Thing_StaticsReset();
}

static thing_t* Thing_Get(const gentity_t* ent)
{
#ifndef SP_GAME
	thing_t* t = NULL;
#endif
	if (ent->s.number < 0 || ent->s.number >= MAX_GENTITIES)
	{
		return NULL; // (a freed entity's number)
	}
#ifdef SP_GAME
	thing_t* t = &s_things[ent->s.number];
#else
	t = &s_things[ent->s.number];
#endif
	if (!t->claimed)
	{
		return NULL;
	}
	if (!ent->inuse || t->stamp != ent->freetime)
	{
		memset(t, 0, sizeof * t); // the entity number has a new life
		return NULL;
	}
	return t;
}

#ifdef SP_GAME
static qboolean Thing_DoorContact(const vec3_t mins, const vec3_t maxs, const void* door)
{
	return gi.EntityContact(mins, maxs, static_cast<const gentity_t*>(door)) ? qtrue : qfalse;
}

// Is it in the way of a door (or a part of one) that goes from where it is by 'move'? Only a thing somebody has moved: one the
// map put there and nobody touched never was in a door's way. No pick-up item.
qboolean G_ThingInWay(const gentity_t* ent, const gentity_t* door, const vec3_t move)
{
	turnedBox_t box;
	int i;

	if (!Thing_Get(ent) || ent->s.eType == ET_ITEM || G_ThingKind(ent) == THING_NONE)
	{
		return qfalse;
	}
	if (!TB_Make(&box, ent->currentOrigin, ent->mins, ent->maxs, ent->s.userVec1, ent->s.userVec2))
	{
		AxisClear(box.axis); // (upright)
		for (i = 0; i < 3; i++)
		{
			box.middle[i] = ent->currentOrigin[i] + 0.5f * (ent->mins[i] + ent->maxs[i]);
			box.half[i] = 0.5f * (ent->maxs[i] - ent->mins[i]);
		}
	}
	return DoorCrate_Meets(&box, move, Thing_DoorContact, door);
}

// does it stand on this door, a lift's floor (or on a thing that does)? It goes with it then (Thing_Ride).
qboolean G_ThingRidesOn(const gentity_t* ent, const gentity_t* door)
{
	int i;

	for (i = 0; i < THING_STACK_MAX; i++)
	{
		const thing_t* t = Thing_Get(ent);
		if (!t || t->groundEnt < 0 || t->groundEnt >= ENTITYNUM_WORLD)
		{
			return qfalse;
		}
		ent = &g_entities[t->groundEnt];
		if (ent == door)
		{
			return qtrue;
		}
	}
	return qfalse;
}

#endif
#ifndef SP_GAME
static qboolean Thing_DoorContact(const vec3_t mins, const vec3_t maxs, const void* door)
{
	return trap->EntityContact(mins, maxs, (const sharedEntity_t*)door, qfalse) ? qtrue : qfalse;
}

// Is it in the way of a door (or a part of one) that goes from where it is by 'move'? Only a thing somebody has moved: one the
// map put there and nobody touched never was in a door's way. No pick-up item.
qboolean G_ThingInWay(const gentity_t* ent, const gentity_t* door, const vec3_t move)
{
	turnedBox_t box;
	int i;

	if (!Thing_Get(ent) || ent->s.eType == ET_ITEM || G_ThingKind(ent) == THING_NONE)
	{
		return qfalse;
	}
	if (!TB_Make(&box, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, ent->s.userVec1, ent->s.userVec2))
	{
		AxisClear(box.axis); // (upright)
		for (i = 0; i < 3; i++)
		{
			box.middle[i] = ent->r.currentOrigin[i] + 0.5f * (ent->r.mins[i] + ent->r.maxs[i]);
			box.half[i] = 0.5f * (ent->r.maxs[i] - ent->r.mins[i]);
		}
	}
	return DoorCrate_Meets(&box, move, Thing_DoorContact, door);
}

// does it stand on this door, a lift's floor (or on a thing that does)? It goes with it then (Thing_Ride).
qboolean G_ThingRidesOn(const gentity_t* ent, const gentity_t* door)
{
	int i;

	for (i = 0; i < THING_STACK_MAX; i++)
	{
		const thing_t* t = Thing_Get(ent);
		if (!t || t->groundEnt < 0 || t->groundEnt >= ENTITYNUM_WORLD)
		{
			return qfalse;
		}
		ent = &g_entities[t->groundEnt];
		if (ent == door)
		{
			return qtrue;
		}
	}
	return qfalse;
}

#endif
static int Thing_Mask(const gentity_t* ent)
{
#ifdef SP_GAME
	return ent->clipmask ? ent->clipmask : MASK_SOLID | CONTENTS_PLAYERCLIP;
#else
	return ent->clipmask ? ent->clipmask : MASK_DEADSOLID; // (an item: the world and the players' clip, as G_RunItem)
#endif
}

static float Thing_Mass(const gentity_t* ent)
{
	if (ent->s.eType == ET_ITEM)
	{
		return 20.0f;
	}
	return ent->mass < 20.0f ? 20.0f : ent->mass;
}

// g_thingPhysics 2: what a thing weighs in the physics - by the size of its box, so two alike weigh alike and a big one more
// than a small one. (The game's mass goes by kind - the hangar's crate 20, a breakable model as big 106 - and stays what
// pushes, throws and the wind go by.)
static float Thing_BodyMass(const gentity_t* ent)
{
#ifdef SP_GAME
	constexpr float metres = 0.0254f; // (a unit)
	// (a box as it lies turned - one the physics had turned, a loaded game's; one of the map's brush crates, turned as the
	// map has it -: its own size, not the bigger upright box round it)
	bool turned = !ent->client;
	for (int i = 0; i < 3; i++)
	{
		turned = turned && ent->s.userVec2[i] > 0.5f && ent->s.userVec2[i] < 1000.0f;
	}
	float volume = 1.0f;
	for (int i = 0; i < 3; i++)
	{
#else
	const float metres = 0.0254f; // (a unit)
	float volume = 1.0f, mass = 0.0f;
	int i;
	// (a box as it lies turned - one the physics had turned; one of the map's brush crates, turned as the map has it -: its
	// own size, not the bigger upright box round it)
	qboolean turned = ent->client ? qfalse : qtrue;
	for (i = 0; i < 3; i++)
	{
		turned = turned && ent->s.userVec2[i] > 0.5f && ent->s.userVec2[i] < 1000.0f ? qtrue : qfalse;
	}
	for (i = 0; i < 3; i++)
	{
#endif
		volume *= (turned ? 2.0f * ent->s.userVec2[i] : ent->SHR_maxs[i] - ent->SHR_mins[i]) * metres;
	}
#ifdef SP_GAME
	const float mass = THING_DENSITY * volume;
#else
	mass = THING_DENSITY * volume;
#endif
	return mass > THING_LEAST_MASS ? mass : THING_LEAST_MASS;
}

void G_ThingMiddle(const gentity_t* ent, vec3_t middle)
{
#ifdef SP_GAME
	for (int i = 0; i < 3; i++)
	{
#else
	int i;
	for (i = 0; i < 3; i++)
	{
#endif
		middle[i] = ent->SHR_currentOrigin[i] + 0.5f * (ent->SHR_mins[i] + ent->SHR_maxs[i]);
	}
}

// is there something under the middle of a model the map put down (the world, another model)?
static qboolean Thing_StandsOnSomething(const gentity_t* ent)
{
#ifdef SP_GAME
	trace_t tr;
#else
	trace_t tr = { 0 };
#endif
	vec3_t from = { 0 }, below = { 0 };
	G_ThingMiddle(ent, from);
	VectorCopy(from, below);
	below[2] = ent->SHR_currentOrigin[2] + ent->SHR_mins[2] - 4.0f;
	// (CONTENTS_THINGBOX: the box of a model under it counts - an entity's box is CONTENTS_BODY to a trace, so MASK_SOLID
	// alone saw the world only, and the upper of two crates the map stacked was part of the room; DH 2026-12-12)
#ifdef SP_GAME
	gi.trace(&tr, from, vec3_origin, vec3_origin, below, ent->s.number, MASK_SOLID | CONTENTS_THINGBOX, static_cast<EG2_Collision>(0), 0);
#else
	trap->Trace(&tr, from, NULL, NULL, below, ent->s.number, MASK_SOLID | CONTENTS_THINGBOX, qfalse, 0, 0);
#endif
	return tr.fraction < 1.0f && tr.plane.normal[2] > 0.7f ? qtrue : qfalse;
}

// by its model's name: something one would pick up and put down somewhere else
static qboolean Thing_PropName(const char* model)
{
	static const char* words[] = { "crate", "cargo", "box", "barrel", "chair", "bench", "stool", "crystal", "cup", "wine",
		"bottle", "canister", "tank", "bucket" };
#ifdef SP_GAME
	if (!model)
	{
		return qfalse;
	}
	char name[MAX_QPATH];
#else
	char name[MAX_QPATH] = { 0 };
	int w;
	if (!model)
	{
		return qfalse;
	}
#endif
	Q_strncpyz(name, model, sizeof name);
	Q_strlwr(name);
#ifdef SP_GAME
	for (const char* word : words)
	{
		if (strstr(name, word))
		{
			return qtrue;
		}
	}
	return qfalse;
}

thingKind_t G_ThingKind(const gentity_t* ent)
{
	Thing_Cvars();
	if (!ent || !ent->inuse || ent->client || ent->bmodel || !g_thingPhysics->integer)
	{
		return THING_NONE;
	}
	if (ent->s.eFlags & EF_NODRAW || ent->svFlags & (SVF_NOCLIENT | SVF_BROKEN) || ent->flags & FL_NO_KNOCKBACK)
	{
		return THING_NONE; // not there (yet), broken, or the map wants it to stay (a "stationary" item)
	}
	if (ent->s.eType == ET_ITEM)
	{
		if (!ent->item || ent->item->giType == IT_WEAPON && ent->item->giTag == WP_SABER)
		{
			return THING_NONE; // (a saber on the floor has rules of its own: how it lies, who calls it back)
		}
		if (ent->item->giType == IT_HOLDABLE && (ent->item->giTag == INV_SECURITY_KEY || ent->item->giTag == INV_GOODIE_KEY))
		{
			return THING_NONE; // (a key stays the game's: carried off and let fall into a pit it was gone for good. Force Pull fetches it.)
		}
		return THING_ITEM;
	}
	if (ent->s.eType != ET_GENERAL || !ent->classname || ent->takedamage && ent->health <= 0)
	{
		return THING_NONE;
	}
	if (ent->e_ThinkFunc == thinkF_G_RunObject)
	{
		return Q_stricmp("limb", ent->classname) != 0 ? THING_OBJECT : THING_NONE;
	}
	if (!g_thingProps->integer || ent->e_ThinkFunc != thinkF_NULL && ent->e_ThinkFunc != thinkF_gas_random_jet // (a gas tank hisses now and then)
		|| !(ent->contents & CONTENTS_SOLID)
		|| ent->svFlags & SVF_PLAYER_USABLE || ent->spawnflags & (32 | 64 | 128 | 4096) // use model, use not break, player use, start off
		|| ent->script_targetname && ent->script_targetname[0])
	{
		return THING_NONE;
	}
	// one of the map's big crates of brushes, an entity since one took it (Thing_CrateWake): up to twice as big as others
	const qboolean map_crate = Q_stricmp("misc_map_crate", ent->classname) == 0 ? qtrue : qfalse;
	if (Q_stricmp("misc_model_breakable", ent->classname) == 0)
	{
		if (g_thingProps->integer < 2 && !Thing_PropName(ent->model))
		{
			return THING_NONE;
		}
	}
	else if (Q_stricmp("misc_model_static", ent->classname) == 0 || map_crate)
	{
		// one of the map's own crates, an entity since one took it (Thing_StaticWake)
	}
	else if (Q_stricmp("misc_exploding_crate", ent->classname) != 0 && Q_stricmp("misc_gas_tank", ent->classname) != 0
		&& Q_stricmp("misc_crystal_crate", ent->classname) != 0)
	{
		return THING_NONE;
	}
	bool turned = map_crate ? true : false; // (its size as it lies: not the upright box round it, bigger when it is turned)
	for (int i = 0; i < 3; i++)
	{
		turned = turned && ent->s.userVec2[i] > 0.5f && ent->s.userVec2[i] < 1000.0f;
	}
	for (int i = 0; i < 3; i++)
	{
		const float size = turned ? 2.0f * ent->s.userVec2[i] : ent->maxs[i] - ent->mins[i];
		if (size > (map_crate ? 2.0f * g_thingMaxSize->value + 0.5f : g_thingMaxSize->value))
		{
			return THING_NONE;
		}
	}
	if (!Thing_StandsOnSomething(ent))
	{
		return THING_NONE; // it hangs on a wall or from a ceiling: part of the room
	}
	return THING_PROP;
}
#else
	for (w = 0; w < (int)ARRAY_LEN(words); w++)
	{
		if (strstr(name, words[w]))
		{
			return qtrue;
		}
	}
	return qfalse;
}

thingKind_t G_ThingKind(const gentity_t* ent)
{
	int i;
	qboolean map_crate = qfalse, turned = qfalse;
	if (!ent || !ent->inuse || ent->client || ent->r.bmodel || !g_thingPhysics.integer)
	{
		return THING_NONE;
	}
	if (ent->s.eFlags & (EF_NODRAW | EF_ITEMPLACEHOLDER) || ent->r.svFlags & (SVF_NOCLIENT | SVF_BROKEN) || ent->flags & FL_NO_KNOCKBACK)
	{
		return THING_NONE; // not there (picked up, not yet shown), broken, or the map wants it to stay
	}
	if (ent->s.eType == ET_ITEM)
	{
		if (!ent->item || ent->freeAfterEvent)
		{
			return THING_NONE;
		}
		if (ent->flags & FL_DROPPED_ITEM)
		{
			// what somebody dropped: his weapon, a powerup - not a saber, not a flag
			return (ent->item->giType == IT_WEAPON && ent->item->giTag != WP_SABER) || ent->item->giType == IT_POWERUP
				|| ent->item->giType == IT_AMMO || ent->item->giType == IT_HEALTH || ent->item->giType == IT_ARMOR
				|| ent->item->giType == IT_HOLDABLE ? THING_ITEM : THING_NONE;
		}
		if (ent->spawnflags & 1)
		{
			return THING_NONE; // (ITMSF_SUSPEND: the map hangs it in the air)
		}
		// what the map placed: the kinds Force Push moves (w_force.c CheckPushItem) - a weapon or powerup keeps its place
		return ent->item->giType == IT_AMMO || ent->item->giType == IT_HEALTH || ent->item->giType == IT_ARMOR
			|| ent->item->giType == IT_HOLDABLE ? THING_ITEM : THING_NONE;
	}
	if (ent->s.eType != ET_GENERAL || !ent->classname || (ent->takedamage && ent->health <= 0))
	{
		return THING_NONE;
	}
	if (Q_stricmp("misc_model_breakable", ent->classname) != 0 && Q_stricmp("misc_exploding_crate", ent->classname) != 0
		&& Q_stricmp("misc_gas_tank", ent->classname) != 0 && Q_stricmp("misc_crystal_crate", ent->classname) != 0
		&& Q_stricmp("misc_model_static", ent->classname) != 0 // (one of the map's own crates, an entity since one took it)
		&& Q_stricmp("misc_map_crate", ent->classname) != 0) // (one of its big crates of brushes, Thing_CrateWake)
	{
		return THING_NONE; // (G_RunObject moves much else here: a thrown detonator, a dropped saber)
	}
	map_crate = Q_stricmp("misc_map_crate", ent->classname) == 0 ? qtrue : qfalse; // (up to twice as big as others)
	if (ent->think == G_RunObject)
	{
		return THING_OBJECT;
	}
	if (!g_thingProps.integer || (ent->think && Q_stricmp("misc_gas_tank", ent->classname) != 0) // (a gas tank hisses now and then)
		|| !(ent->r.contents & CONTENTS_SOLID)
		|| ent->r.svFlags & SVF_PLAYER_USABLE || ent->spawnflags & (32 | 64 | 128 | 4096) // use model, use not break, player use, start off
		|| (ent->script_targetname && ent->script_targetname[0]))
	{
		return THING_NONE;
	}
	if (Q_stricmp("misc_model_breakable", ent->classname) == 0 && g_thingProps.integer < 2 && !Thing_PropName(ent->model))
	{
		return THING_NONE;
	}
	turned = map_crate; // (its size as it lies: not the upright box round it, bigger when it is turned)
	for (i = 0; i < 3; i++)
	{
		turned = turned && ent->s.userVec2[i] > 0.5f && ent->s.userVec2[i] < 1000.0f ? qtrue : qfalse;
	}
	for (i = 0; i < 3; i++)
	{
		const float size = turned ? 2.0f * ent->s.userVec2[i] : ent->r.maxs[i] - ent->r.mins[i];
		if (size > (map_crate ? 2.0f * g_thingMaxSize.value + 0.5f : g_thingMaxSize.value))
		{
			return THING_NONE;
		}
	}
	if (!Thing_StandsOnSomething(ent))
	{
		return THING_NONE; // it hangs on a wall or from a ceiling: part of the room
	}
	return THING_PROP;
}
#endif

// Does the box of 'ent', going from 'from' to 'to', run into the box of 'other'? How far it gets, and the side it meets.
// (What starts well inside it does not meet it: it is free to leave.)
static qboolean Thing_BoxSweep(const gentity_t* ent, const vec3_t from, const vec3_t to, const gentity_t* other, float* fraction,
	vec3_t normal, float* dist)
{
	float enter = -1.0e9f, leave = 1.0f, enter_speed = 0.0f, side = 0.0f;
#ifdef SP_GAME
	int enter_axis = -1;
	for (int i = 0; i < 3; i++)
	{
#else
	int enter_axis = -1, i = 0;
	for (i = 0; i < 3; i++)
	{
#endif
		const float own_min = from[i] + ent->SHR_mins[i], own_max = from[i] + ent->SHR_maxs[i];
		const float other_min = other->SHR_currentOrigin[i] + other->SHR_mins[i], other_max = other->SHR_currentOrigin[i] + other->SHR_maxs[i];
		const float way = to[i] - from[i];
#ifndef SP_GAME
		float first = 0.0f, last = 0.0f;
#endif
		if (way == 0.0f)
		{
			if (own_max <= other_min + 0.5f || own_min >= other_max - 0.5f)
			{
				return qfalse; // beside it all the way
			}
			continue;
		}
#ifdef SP_GAME
		const float first = way > 0.0f ? (other_min - own_max) / way : (other_max - own_min) / way;
		const float last = way > 0.0f ? (other_max - own_min) / way : (other_min - own_max) / way;
#else
		first = way > 0.0f ? (other_min - own_max) / way : (other_max - own_min) / way;
		last = way > 0.0f ? (other_max - own_min) / way : (other_min - own_max) / way;
#endif
		if (first > enter)
		{
			enter = first;
			enter_axis = i;
			enter_speed = way;
			side = way > 0.0f ? other_min : other_max;
		}
		if (last < leave)
		{
			leave = last;
		}
	}
	if (enter_axis < 0 || enter >= leave || enter > 1.0f)
	{
		return qfalse;
	}
	if (enter < 0.0f)
	{
		if (-enter * fabsf(enter_speed) > 1.0f)
		{
			return qfalse; // in it from the start
		}
		enter = 0.0f; // (it lies on it, a hair's breadth in)
	}
#ifdef SP_GAME
	for (int i = 0; i < 3; i++)
	{
#else
	for (i = 0; i < 3; i++)
	{
#endif
		const float at = from[i] + enter * (to[i] - from[i]);
		if (i != enter_axis && (at + ent->SHR_maxs[i] <= other->SHR_currentOrigin[i] + other->SHR_mins[i] + 0.5f
			|| at + ent->SHR_mins[i] >= other->SHR_currentOrigin[i] + other->SHR_maxs[i] - 0.5f))
		{
			return qfalse; // past its edge
		}
	}
	enter -= THING_EPSILON / fabsf(enter_speed);
	*fraction = enter < 0.0f ? 0.0f : enter;
	VectorClear(normal);
	normal[enter_axis] = enter_speed > 0.0f ? -1.0f : 1.0f;
	*dist = normal[enter_axis] * side;
	return qtrue;
}

// the engine's trace, with the thing itself out of the way ...
static void Thing_Trace(trace_t* tr, gentity_t* ent, const vec3_t from, const vec3_t to)
{
#ifdef SP_GAME
	const int own_contents = ent->contents;
	ent->contents = 0; // (a solid thing would find itself)
	gi.trace(tr, from, ent->mins, ent->maxs, to, ent->s.number, Thing_Mask(ent), static_cast<EG2_Collision>(0), 0);
	ent->contents = own_contents;
#else
	static int entity_list[MAX_GENTITIES];
	vec3_t box_min = { 0 }, box_max = { 0 };
	int num = 0, e = 0, i = 0;
	float bottom_from = 0.0f, bottom_to = 0.0f;
#endif
	// The engine's trace shows a mask the box of another entity only if the mask has CONTENTS_BODY (the box it builds
	// for it is a body's). A pick-up item's has not: it fell through every crate. So, by hand: for an item the boxes of
	// the solid things; and for all, the tops of the things that are not solid (pick-up items) - coming down on one,
	// it rests on it.
	const int mask = Thing_Mask(ent);
	const qboolean sees_boxes = mask & CONTENTS_BODY ? qtrue : qfalse;

#ifdef SP_GAME
	if (tr->allsolid || sees_boxes && to[2] >= from[2])
	{
		return;
	}
	static gentity_t* entity_list[MAX_GENTITIES];
	vec3_t box_min = {}, box_max = {};
	for (int i = 0; i < 3; i++)
	{
#else
	trap->Trace(tr, from, ent->r.mins, ent->r.maxs, to, ent->s.number, mask, qfalse, 0, 0);
	// The engine's trace shows a mask the box of another entity only if the mask has CONTENTS_BODY (the box it builds
	// for it is a body's). A pick-up item's has not: it fell through every crate. So, by hand: for an item the boxes of
	// the solid things; and for all, the tops of the things that are not solid (pick-up items) - coming down on one,
	// it rests on it.
	if (tr->allsolid || (sees_boxes && to[2] >= from[2]))
	{
		return;
	}
	for (i = 0; i < 3; i++)
	{
#endif
		box_min[i] = (from[i] < to[i] ? from[i] : to[i]) + ent->SHR_mins[i] - 1.0f;
		box_max[i] = (from[i] > to[i] ? from[i] : to[i]) + ent->SHR_maxs[i] + 1.0f;
	}
#ifdef SP_GAME
	const int num = gi.EntitiesInBox(box_min, box_max, entity_list, MAX_GENTITIES);
	const float bottom_from = from[2] + ent->mins[2], bottom_to = to[2] + ent->mins[2];
	for (int e = 0; e < num; e++)
	{
		const gentity_t* other = entity_list[e];
		if (!other || other == ent || !other->inuse || s_aside[other->s.number] || G_ThingKind(other) == THING_NONE)
		{
#else
	num = trap->EntitiesInBox(box_min, box_max, entity_list, MAX_GENTITIES);
	bottom_from = from[2] + ent->r.mins[2];
	bottom_to = to[2] + ent->r.mins[2];
	for (e = 0; e < num; e++)
	{
		const gentity_t* other = &g_entities[entity_list[e]];
		const thing_t* ot = NULL;
		float top = 0.0f, f = 0.0f;
		vec3_t at = { 0 };
		if (other == ent || !other->inuse || s_aside[other->s.number] || G_ThingKind(other) == THING_NONE)
		{
#endif
			continue;
		}
		if (other->SHR_contents & mask)
		{
			float box_fraction = 0.0f, box_dist = 0.0f;
			vec3_t box_normal = { 0 };
			if (sees_boxes || !Thing_BoxSweep(ent, from, to, other, &box_fraction, box_normal, &box_dist)
				|| box_fraction >= tr->fraction)
			{
				continue; // the engine's trace has done it, or it is not in the way
			}
			tr->fraction = box_fraction;
			VectorSubtract(to, from, tr->endpos);
			VectorMA(from, box_fraction, tr->endpos, tr->endpos);
			VectorCopy(box_normal, tr->plane.normal);
			tr->plane.dist = box_dist;
			tr->entityNum = other->s.number;
			tr->surfaceFlags = 0;
			tr->contents = other->SHR_contents;
			continue;
		}
		if (to[2] >= from[2])
		{
			continue;
		}
#ifdef SP_GAME
		const thing_t* ot = &s_things[other->s.number];
		if (ot->claimed && ot->stamp == other->freetime && (ot->holder != ENTITYNUM_NONE || ot->awake && !ot->grounded))
		{
#else
		ot = &s_things[other->s.number];
		if (ot->claimed && ot->stamp == other->freetime && (ot->holder != ENTITYNUM_NONE || (ot->awake && !ot->grounded)))
		{
#endif
			continue; // in someone's grip or in the air itself: no floor
		}
#ifdef SP_GAME
		const float top = other->currentOrigin[2] + other->maxs[2];
#else
		top = other->r.currentOrigin[2] + other->r.maxs[2];
#endif
		if (bottom_from < top - 0.5f || bottom_to > top + THING_EPSILON)
		{
			continue; // not from above, or it does not get down to it
		}
#ifdef SP_GAME
		float f = (bottom_from - top - THING_EPSILON) / (bottom_from - bottom_to);
#else
		f = (bottom_from - top - THING_EPSILON) / (bottom_from - bottom_to);
#endif
		if (f < 0.0f)
		{
			f = 0.0f;
		}
		if (f >= tr->fraction)
		{
			continue;
		}
#ifdef SP_GAME
		vec3_t at = {};
#endif
		VectorSubtract(to, from, at);
		VectorMA(from, f, at, at);
		if (at[0] + ent->SHR_maxs[0] <= other->SHR_currentOrigin[0] + other->SHR_mins[0] + 0.5f
			|| at[0] + ent->SHR_mins[0] >= other->SHR_currentOrigin[0] + other->SHR_maxs[0] - 0.5f
			|| at[1] + ent->SHR_maxs[1] <= other->SHR_currentOrigin[1] + other->SHR_mins[1] + 0.5f
			|| at[1] + ent->SHR_mins[1] >= other->SHR_currentOrigin[1] + other->SHR_maxs[1] - 0.5f)
		{
			continue; // beside it
		}
		tr->fraction = f;
		VectorCopy(at, tr->endpos);
		VectorSet(tr->plane.normal, 0, 0, 1);
		tr->plane.dist = top;
		tr->entityNum = other->s.number;
		tr->surfaceFlags = 0;
		tr->contents = other->SHR_contents;
	}
}

#ifdef SP_GAME
static void Thing_Show(gentity_t* ent, const thing_t* t)
{
#else
// what the clients get: where it is now, from snapshot to snapshot (its speed is not sent: nothing is drawn from it)
static void Thing_Show(gentity_t* ent)
{
#endif
	VectorCopy(ent->SHR_currentOrigin, ent->s.pos.trBase);
#ifdef SP_GAME
	VectorCopy(t->vel, ent->s.pos.trDelta); // (not drawn from; what hits it reads its speed here - DoImpact)
#else
	VectorClear(ent->s.pos.trDelta);
	if (ent->s.pos.trType != TR_INTERPOLATE)
	{
#endif
	ent->s.pos.trType = TR_INTERPOLATE;
	ent->s.pos.trTime = level.time;
	ent->s.pos.trDuration = 0;
#ifndef SP_GAME
	}
#endif
	SHR_LinkEntity(ent);
}

static void Thing_Wake(gentity_t* ent, thing_t* t)
{
	if (!t->awake)
	{
		t->awake = qtrue;
		t->quiet = 0;
		VectorClear(t->vel);
		VectorClear(t->went);
		t->rise = 0.0f;
	}
	t->grounded = qfalse;
	t->groundEnt = ENTITYNUM_NONE;
	if (ent->s.eType == ET_ITEM)
	{
		ent->s.groundEntityNum = ENTITYNUM_WORLD; // (G_RunItem lets an item with no ground fall by its own rules)
	}
}

// make 'ent' one of ours (qfalse: it is no thing)
qboolean G_ThingClaim(gentity_t* ent)
{
	const thingKind_t kind = G_ThingKind(ent);
#ifdef SP_GAME
	if (kind == THING_NONE)
	{
		return qfalse;
	}
	thing_t* t = Thing_Get(ent);
#else
	thing_t* t = NULL;
	if (kind == THING_NONE)
	{
		return qfalse;
	}
	t = Thing_Get(ent);
#endif
	if (t)
	{
		return qtrue;
	}
	if (kind == THING_PROP)
	{
		// a model the map did not let fall: from now on it is one that does (its mass from its size, as there)
		misc_model_breakable_gravity_init(ent, qfalse);
	}
	t = &s_things[ent->s.number];
	memset(t, 0, sizeof * t);
	t->claimed = qtrue;
	t->stamp = ent->freetime;
	t->holder = ENTITYNUM_NONE;
	t->groundEnt = ENTITYNUM_NONE;
	t->rideEnt = ENTITYNUM_NONE;
	t->checkTime = level.time + THING_CHECK_TIME;
	if (ent->s.pos.trType == TR_STATIONARY)
	{
		// what it stands on (a lift?)
#ifdef SP_GAME
		trace_t tr;
#else
		trace_t tr = { 0 };
#endif
		vec3_t below = { 0 };
		VectorCopy(ent->SHR_currentOrigin, below);
		below[2] -= 1.0f;
		Thing_Trace(&tr, ent, ent->SHR_currentOrigin, below);
		if (tr.fraction < 1.0f && !tr.startsolid)
		{
			t->groundEnt = tr.entityNum;
		}
	}
	return qtrue;
}

// 'ent' is taken away or goes: what rested on it falls. The things the map itself put on it too.
#ifdef SP_GAME
static void Thing_WakeAbove(const gentity_t* ent, const int depth = 0)
{
	gentity_t* entity_list[64];
	vec3_t box_min = {}, box_max = {};
#else
static void Thing_WakeAbove(const gentity_t* ent, const int depth)
{
	int entity_list[64] = { 0 };
	vec3_t box_min = { 0 }, box_max = { 0 };
	int num = 0, e = 0;
#endif
	VectorAdd(ent->SHR_currentOrigin, ent->SHR_mins, box_min);
	VectorAdd(ent->SHR_currentOrigin, ent->SHR_maxs, box_max);
	box_min[2] = box_max[2] - 1.0f;
	box_max[2] += 2.0f;
#ifdef SP_GAME
	const int num = gi.EntitiesInBox(box_min, box_max, entity_list, 64);
	for (int e = 0; e < num; e++)
	{
		gentity_t* other = entity_list[e];
		if (!other || other == ent || G_ThingKind(other) == THING_NONE)
		{
			continue;
		}
		const float bottom = other->currentOrigin[2] + other->mins[2];
#else
	num = trap->EntitiesInBox(box_min, box_max, entity_list, 64);
	for (e = 0; e < num; e++)
	{
		gentity_t* other = &g_entities[entity_list[e]];
		thing_t* ot = NULL;
		float bottom = 0.0f;
		if (other == ent || G_ThingKind(other) == THING_NONE)
		{
			continue;
		}
		bottom = other->r.currentOrigin[2] + other->r.mins[2];
#endif
		if (bottom < box_min[2] - 1.0f || bottom > box_max[2])
		{
			continue; // beside it, not on it
		}
		if (!G_ThingClaim(other))
		{
			continue;
		}
#ifdef SP_GAME
		thing_t* ot = &s_things[other->s.number];
#else
		ot = &s_things[other->s.number];
#endif
		if (ot->holder == ENTITYNUM_NONE && !ot->awake)
		{
			Thing_Wake(other, ot);
			if (depth < 16)
			{
				Thing_WakeAbove(other, depth + 1); // and what stands on that
			}
		}
	}
}

// set going without losing its footing: what is carried, what rides
static void Thing_Stir(thing_t* t)
{
	if (!t->awake)
	{
		t->awake = qtrue;
		t->grounded = qtrue; // (it was at rest: on something)
		VectorClear(t->vel);
		VectorClear(t->went);
		t->rise = 0.0f;
	}
	t->quiet = 0;
}

// What it stands on, if that is a thing in motion (held, sliding, falling): how fast that went sideways, and how hard the
// one on it presses on it - 1 = with its weight; more while the one under it is lifted faster and faster, nothing while it
// falls freely. qfalse: it stands on the world, a lift, a thing at rest.
static qboolean Thing_Under(const thing_t* t, vec3_t speed, float* press)
{
#ifndef SP_GAME
	const thing_t* under = NULL;
#endif
	VectorClear(speed);
	*press = 1.0f;
	if (t->groundEnt < 0 || t->groundEnt >= ENTITYNUM_WORLD)
	{
		return qfalse;
	}
#ifdef SP_GAME
	const thing_t* under = Thing_Get(&g_entities[t->groundEnt]);
#else
	under = Thing_Get(&g_entities[t->groundEnt]);
#endif
	if (!under || !under->awake)
	{
		return qfalse;
	}
	speed[0] = under->went[0];
	speed[1] = under->went[1];
	if (SHR_CVAR(g_gravity).value > 0.0f)
	{
		const float weight = 1.0f + under->rise / SHR_CVAR(g_gravity).value;
		*press = weight < 0.0f ? 0.0f : weight > 2.0f ? 2.0f : weight;
	}
	return qtrue;
}

// How fast 'other' goes: a thing meets what it hits with the difference of their speeds
static void Thing_OtherSpeed(const gentity_t* other, vec3_t speed)
{
#ifndef SP_GAME
	const thing_t* ot = NULL;
#endif
	VectorClear(speed);
	if (!other)
	{
		return; // (the world)
	}
	if (other->client)
	{
		VectorCopy(other->client->ps.velocity, speed);
		return;
	}
#ifdef SP_GAME
	const thing_t* ot = Thing_Get(other);
#else
	ot = Thing_Get(other);
#endif
	if (ot)
	{
		if (ot->awake)
		{
			VectorCopy(ot->went, speed);
		}
		return;
	}
	if (other->s.pos.trType != TR_STATIONARY && other->s.pos.trType != TR_INTERPOLATE)
	{
#ifdef SP_GAME
		EvaluateTrajectoryDelta(&other->s.pos, level.time, speed); // (a lift, a door, a missile)
#else
		BG_EvaluateTrajectoryDelta(&other->s.pos, level.time, speed); // (a lift, a door, a missile)
#endif
	}
}

// What stands on 'ent', and on that, and so on: their numbers go into 'list' after the 'count' it holds already. A
// model carries what stands on it; a pick-up item carries nothing.
static int Thing_Riders(const gentity_t* ent, int* list, int count, const int most, const int depth)
{
#ifndef SP_GAME
	int entity_list[64] = { 0 };
	vec3_t box_min = { 0 }, box_max = { 0 };
	int num = 0, e = 0, k = 0;
	const float top = ent->r.currentOrigin[2] + ent->r.maxs[2];
#endif
	if (ent->s.eType == ET_ITEM || depth > 8)
	{
		return count;
	}
#ifdef SP_GAME
	gentity_t* entity_list[64];
	vec3_t box_min = {}, box_max = {};
	const float top = ent->currentOrigin[2] + ent->maxs[2];
#endif
	VectorAdd(ent->SHR_currentOrigin, ent->SHR_mins, box_min);
	VectorAdd(ent->SHR_currentOrigin, ent->SHR_maxs, box_max);
	box_min[2] = top - 1.0f;
	box_max[2] = top + 2.0f;
#ifdef SP_GAME
	const int num = gi.EntitiesInBox(box_min, box_max, entity_list, 64);
	for (int e = 0; e < num && count < most; e++)
	{
		gentity_t* other = entity_list[e];
		if (!other || other == ent)
		{
			continue;
		}
#else
	num = trap->EntitiesInBox(box_min, box_max, entity_list, 64);
	for (e = 0; e < num && count < most; e++)
	{
		gentity_t* other = &g_entities[entity_list[e]];
		const thing_t* ot = NULL;
#endif
		const float bottom = other->SHR_currentOrigin[2] + other->SHR_mins[2];
#ifdef SP_GAME
		if (bottom < top - 2.0f || bottom > top + 2.0f || G_ThingKind(other) == THING_NONE)
		{
#else
		if (other == ent || bottom < top - 2.0f || bottom > top + 2.0f || G_ThingKind(other) == THING_NONE)
		{
#endif
			continue;
		}
		if (other->SHR_currentOrigin[0] + other->SHR_maxs[0] <= box_min[0] + 0.5f
			|| other->SHR_currentOrigin[0] + other->SHR_mins[0] >= box_max[0] - 0.5f
			|| other->SHR_currentOrigin[1] + other->SHR_maxs[1] <= box_min[1] + 0.5f
			|| other->SHR_currentOrigin[1] + other->SHR_mins[1] >= box_max[1] - 0.5f)
		{
			continue; // beside it
		}
#ifdef SP_GAME
		int k = 0;
		while (k < count && list[k] != other->s.number)
		{
			k++;
#else
		for (k = 0; k < count && list[k] != other->s.number; k++)
		{
#endif
		}
		if (k < count || !G_ThingClaim(other))
		{
			continue;
		}
#ifdef SP_GAME
		const thing_t* ot = &s_things[other->s.number];
		if (ot->holder != ENTITYNUM_NONE || ot->awake && !ot->grounded)
		{
#else
		ot = &s_things[other->s.number];
		if (ot->holder != ENTITYNUM_NONE || (ot->awake && !ot->grounded))
		{
#endif
			continue; // in somebody's grip, or in the air
		}
		list[count++] = other->s.number;
		count = Thing_Riders(other, list, count, most, depth + 1);
	}
	return count;
}

// the things of 'list' out of the way of a trace, and back
static void Thing_Aside(const int* list, const int count, int* contents, const qboolean aside)
{
#ifdef SP_GAME
	for (int i = 0; i < count; i++)
	{
#else
	int i;
	for (i = 0; i < count; i++)
	{
#endif
		gentity_t* ent = &g_entities[list[i]];
		if (aside)
		{
			contents[i] = ent->SHR_contents;
			ent->SHR_contents = 0;
			s_aside[list[i]] = 1;
		}
		else
		{
			ent->SHR_contents = contents[i];
			s_aside[list[i]] = 0;
		}
	}
}

// How much of 'move' can the things of 'list' go, all of them? (They are set aside: they do not stop each other.)
static float Thing_StackRoom(const int* list, const int count, const vec3_t move)
{
	float room = 1.0f;
#ifdef SP_GAME
	for (int i = 0; i < count; i++)
	{
#else
	int i;
	for (i = 0; i < count; i++)
	{
#endif
		const gentity_t* ent = &g_entities[list[i]];
#ifdef SP_GAME
		trace_t tr;
#else
		trace_t tr = { 0 };
#endif
		vec3_t to = { 0 };
		VectorAdd(ent->SHR_currentOrigin, move, to);
		SHR_Trace(&tr, ent->SHR_currentOrigin, ent->SHR_mins, ent->SHR_maxs, to, ent->s.number, Thing_Mask(ent));
		if (!tr.allsolid && tr.fraction < room)
		{
			room = tr.fraction;
		}
	}
	return room;
}

// the things of 'list' go by 'move', each as far as it can (set aside still; shown when they are back)
static void Thing_StackGo(const int* list, const int count, const vec3_t move)
{
#ifdef SP_GAME
	for (int i = 0; i < count; i++)
	{
		gentity_t* ent = &g_entities[list[i]];
		trace_t tr;
#else
	int i;
	for (i = 0; i < count; i++)
	{
		gentity_t* ent = &g_entities[list[i]];
		trace_t tr = { 0 };
#endif
		vec3_t to = { 0 };
		VectorAdd(ent->SHR_currentOrigin, move, to);
		SHR_Trace(&tr, ent->SHR_currentOrigin, ent->SHR_mins, ent->SHR_maxs, to, ent->s.number, Thing_Mask(ent));
		if (!tr.allsolid)
		{
			VectorCopy(tr.endpos, ent->SHR_currentOrigin);
		}
	}
}

#ifdef SP_GAME
static void Thing_StackShow(const int* list, const int count)
{
	for (int i = 0; i < count; i++)
	{
		thing_t* t = &s_things[list[i]];
		Thing_Stir(t);
		Thing_Show(&g_entities[list[i]], t);
	}
}
#else
static void Thing_StackShow(const int* list, const int count)
{
	int i;
	for (i = 0; i < count; i++)
	{
		gentity_t* t = &g_entities[list[i]];
		Thing_Stir(&s_things[list[i]]);
		Thing_ItemHomeTimer(t);
		Thing_Show(t);
	}
}
#endif

// Who stands on one of the things of 'list', or is right over one and in the way of its move up - coming down on it this
// moment (the player, an NPC). Not who stands on the mover itself: him the mover takes along.
static int Thing_Passengers(const int* list, const int count, const gentity_t* mover, const vec3_t move, gentity_t** passengers,
	const int most)
{
#ifdef SP_GAME
	int found = 0;
	for (int i = 0; i < count && found < most; i++)
	{
#else
	int found = 0, i = 0, e = 0, k = 0;
	for (i = 0; i < count && found < most; i++)
	{
#endif
		const gentity_t* ent = &g_entities[list[i]];
#ifdef SP_GAME
		gentity_t* entity_list[32];
		vec3_t box_min = {}, box_max = {};
#else
		int entity_list[32] = { 0 }, num = 0;
		vec3_t box_min = { 0 }, box_max = { 0 };
		float top = 0.0f;
#endif
		VectorAdd(ent->SHR_currentOrigin, ent->SHR_mins, box_min);
		VectorAdd(ent->SHR_currentOrigin, ent->SHR_maxs, box_max);
#ifdef SP_GAME
		const float top = box_max[2];
#else
		top = box_max[2];
#endif
		box_min[2] = top - 1.0f;
		box_max[2] = top + 4.0f + (move[2] > 0.0f ? move[2] : 0.0f);
#ifdef SP_GAME
		const int num = gi.EntitiesInBox(box_min, box_max, entity_list, 32);
		for (int e = 0; e < num && found < most; e++)
		{
			gentity_t* other = entity_list[e];
			if (!other || !other->inuse || !other->client || other->client->ps.groundEntityNum == mover->s.number)
			{
#else
		num = trap->EntitiesInBox(box_min, box_max, entity_list, 32);
		for (e = 0; e < num && found < most; e++)
		{
			gentity_t* other = &g_entities[entity_list[e]];
			qboolean known = qfalse;
			if (!other->inuse || !other->client || other->client->ps.groundEntityNum == mover->s.number)
			{
#endif
				continue;
			}
			if (other->client->ps.groundEntityNum != ent->s.number
				&& (other->SHR_currentOrigin[2] + other->SHR_mins[2] < top - 1.0f
					|| other->SHR_currentOrigin[0] + other->SHR_maxs[0] <= box_min[0] + 0.5f
					|| other->SHR_currentOrigin[0] + other->SHR_mins[0] >= box_max[0] - 0.5f
					|| other->SHR_currentOrigin[1] + other->SHR_maxs[1] <= box_min[1] + 0.5f
					|| other->SHR_currentOrigin[1] + other->SHR_mins[1] >= box_max[1] - 0.5f))
			{
				continue; // beside it, or in it
			}
#ifdef SP_GAME
			qboolean known = qfalse;
			for (int k = 0; k < found; k++)
			{
#else
			for (k = 0; k < found; k++)
			{
#endif
				if (passengers[k] == other)
				{
					known = qtrue;
				}
			}
			if (!known)
			{
				passengers[found++] = other;
			}
		}
	}
	return found;
}

// A thing that stands on a lift, a platform, a door goes with it, and what stands on the thing too. (The game's movers
// push the player and pick-up items only: the lift went through a crate and left it behind.) qtrue: it was moved.
static qboolean Thing_Ride(gentity_t* ent, thing_t* t)
{
#ifdef SP_GAME
	if (t->groundEnt < 0 || t->groundEnt >= ENTITYNUM_WORLD || t->holder != ENTITYNUM_NONE || t->awake && !t->grounded)
	{
#else
	int stack[THING_STACK_MAX] = { 0 }, contents[THING_STACK_MAX] = { 0 }, count = 0, mover_contents = 0;
	gentity_t* mover = NULL;
	gentity_t* passengers[THING_PASSENGERS_MAX] = { NULL };
	int passenger_contents[THING_PASSENGERS_MAX] = { 0 }, passenger_count = 0, p = 0, on_thing = 0, upper_count = 0, u = 0;
	gentity_t* upper[THING_PASSENGERS_MAX] = { NULL };
	vec3_t move = { 0 }, up = { 0 };
	float room = 0.0f;

	if (t->groundEnt < 0 || t->groundEnt >= ENTITYNUM_WORLD || t->holder != ENTITYNUM_NONE || (t->awake && !t->grounded))
	{
#endif
		t->rideEnt = ENTITYNUM_NONE;
		return qfalse;
	}
#ifdef SP_GAME
	gentity_t* mover = &g_entities[t->groundEnt];
#else
	mover = &g_entities[t->groundEnt];
#endif
	if (!mover->inuse || mover->s.eType != ET_MOVER)
	{
		t->rideEnt = ENTITYNUM_NONE;
		return qfalse;
	}
	if (t->rideEnt != t->groundEnt)
	{
		t->rideEnt = t->groundEnt;
		VectorCopy(mover->SHR_currentOrigin, t->rideOrg);
		return qfalse;
	}
#ifdef SP_GAME
	vec3_t move = {};
#endif
	VectorSubtract(mover->SHR_currentOrigin, t->rideOrg, move);
	VectorCopy(mover->SHR_currentOrigin, t->rideOrg);
	if (VectorCompare(move, vec3_origin))
	{
		return qfalse;
	}
#ifdef SP_GAME
	int stack[THING_STACK_MAX] = {}, contents[THING_STACK_MAX] = {};
	stack[0] = ent->s.number;
	const int count = Thing_Riders(ent, stack, 1, THING_STACK_MAX, 0);
	// The lift takes the thing standing on it along as it takes a player standing on it. What stands on that thing it lifts
	// and lowers with it; sideways only the friction between them takes it along (Thing_Under - the speed of the thing
	// under it counts the lift's way). Who stands on the stack goes with what he stands on. (The lift takes along only
	// who stands on the lift itself: the player on a crate on it was in the crate's way, the crate could not follow, and
	// the lift broke it under him.)
	vec3_t up = { 0.0f, 0.0f, move[2] };
	gentity_t* passengers[THING_PASSENGERS_MAX] = {};
	int passenger_contents[THING_PASSENGERS_MAX] = {};
	int passenger_count = Thing_Passengers(stack, 1, mover, move, passengers, THING_PASSENGERS_MAX);
	const int on_thing = passenger_count; // (these all of the way; who stands on what stands on it, up and down only)
	if (count > 1)
	{
		gentity_t* upper[THING_PASSENGERS_MAX] = {};
		const int upper_count = Thing_Passengers(stack + 1, count - 1, mover, up, upper, THING_PASSENGERS_MAX);
		for (int u = 0; u < upper_count && passenger_count < THING_PASSENGERS_MAX; u++)
		{
#else
	stack[0] = ent->s.number;
	count = Thing_Riders(ent, stack, 1, THING_STACK_MAX, 0);
	// The lift takes the thing standing on it along as it takes a player standing on it. What stands on that thing it lifts
	// and lowers with it; sideways only the friction between them takes it along (Thing_Under - the speed of the thing
	// under it counts the lift's way). Who stands on the stack goes with what he stands on. (The lift takes along only
	// who stands on the lift itself: a player on a crate on it was in the crate's way, the crate could not follow, and
	// the lift broke it under him.)
	up[2] = move[2];
	passenger_count = Thing_Passengers(stack, 1, mover, move, passengers, THING_PASSENGERS_MAX);
	on_thing = passenger_count; // (these all of the way; who stands on what stands on it, up and down only)
	if (count > 1)
	{
		upper_count = Thing_Passengers(stack + 1, count - 1, mover, up, upper, THING_PASSENGERS_MAX);
		for (u = 0; u < upper_count && passenger_count < THING_PASSENGERS_MAX; u++)
		{
#endif
			int k = 0;
			while (k < passenger_count && passengers[k] != upper[u])
			{
				k++;
			}
			if (k == passenger_count)
			{
				passengers[passenger_count++] = upper[u];
			}
		}
	}
	Thing_Aside(stack, count, contents, qtrue);
#ifdef SP_GAME
	for (int p = 0; p < passenger_count; p++)
	{
#else
	for (p = 0; p < passenger_count; p++)
	{
#endif
		passenger_contents[p] = 0;
		if (!passengers[p])
		{
			continue;
		}
		passenger_contents[p] = passengers[p]->SHR_contents;
		passengers[p]->SHR_contents = 0;
	}
#ifdef SP_GAME
	const int mover_contents = mover->contents;
	mover->contents = 0;
	float room = Thing_StackRoom(stack, 1, move);
#else
	mover_contents = mover->r.contents;
	mover->r.contents = 0;
	room = Thing_StackRoom(stack, 1, move);
#endif
	if (count > 1)
	{
		const float upper_room = Thing_StackRoom(stack + 1, count - 1, up);
		if (upper_room < room)
		{
			room = upper_room;
		}
	}
#ifdef SP_GAME
	for (int p = 0; p < passenger_count; p++)
	{
#else
	for (p = 0; p < passenger_count; p++)
	{
#endif
		const gentity_t* who = passengers[p];
		if (!who)
		{
			continue;
		}
#ifdef SP_GAME
		trace_t tr;
#else
		trace_t tr = { 0 };
#endif
		vec3_t to = { 0 };
		VectorAdd(who->SHR_currentOrigin, p < on_thing ? move : up, to);
		SHR_Trace(&tr, who->SHR_currentOrigin, who->SHR_mins, who->SHR_maxs, to, who->s.number, who->clipmask);
		if (!tr.allsolid && tr.fraction < room)
		{
			room = tr.fraction; // (where he cannot go, the stack under him cannot)
		}
	}
	if (room > 0.0f)
	{
		VectorScale(move, room, move);
		VectorScale(up, room, up);
		Thing_StackGo(stack, 1, move);
		Thing_StackGo(stack + 1, count - 1, up);
	}
#ifdef SP_GAME
	for (int p = 0; p < passenger_count; p++)
	{
#else
	for (p = 0; p < passenger_count; p++)
	{
#endif
		gentity_t* who = passengers[p];
		if (!who)
		{
			continue;
		}
		who->SHR_contents = passenger_contents[p];
		if (room > 0.0f)
		{
#ifdef SP_GAME
			trace_t tr;
#else
			trace_t tr = { 0 };
#endif
			vec3_t to = { 0 };
			VectorAdd(who->SHR_currentOrigin, p < on_thing ? move : up, to);
			SHR_Trace(&tr, who->SHR_currentOrigin, who->SHR_mins, who->SHR_maxs, to, who->s.number, who->clipmask);
			if (!tr.allsolid)
			{
				VectorCopy(tr.endpos, who->client->ps.origin);
				VectorCopy(tr.endpos, who->SHR_currentOrigin);
				SHR_LinkEntity(who);
			}
		}
	}
	mover->SHR_contents = mover_contents;
	Thing_Aside(stack, count, contents, qfalse);
	Thing_StackShow(stack, count);
	if (room < 1.0f && ent->takedamage)
	{
		// it cannot go on with the lift: caught between it and what is over it, it breaks
#ifdef SP_GAME
		trace_t tr;
		const int own_contents = ent->contents;
		ent->contents = 0;
#else
		trace_t tr = { 0 };
#endif
		SHR_Trace(&tr, ent->SHR_currentOrigin, ent->SHR_mins, ent->SHR_maxs, ent->SHR_currentOrigin, ent->s.number, mover->SHR_contents);
#ifdef SP_GAME
		ent->contents = own_contents;
#endif
		if (tr.startsolid && tr.entityNum == mover->s.number)
		{
			G_Damage(ent, mover, mover, NULL, ent->SHR_currentOrigin, 9999, 0, MOD_CRUSH);
		}
	}
	return qtrue;
}

static void Thing_Sleep(gentity_t* ent, thing_t* t)
{
	t->awake = qfalse;
	t->quiet = 0;
	t->checkTime = level.time + THING_CHECK_TIME;
	VectorClear(t->vel);
	VectorClear(t->went);
	t->rise = 0.0f;
	G_SetOrigin(ent, ent->SHR_currentOrigin); // TR_STATIONARY
	if (ent->s.eType == ET_ITEM)
	{
		ent->s.groundEntityNum = t->groundEnt < ENTITYNUM_NONE ? t->groundEnt : ENTITYNUM_WORLD;
	}
	SHR_LinkEntity(ent);
}

// Is the middle of a thing on the ground held up? If not: which way is out (xy, unit length)
static qboolean Thing_MiddleHeld(gentity_t* ent, vec3_t out)
{
#ifdef SP_GAME
	const vec3_t save_mins = { ent->mins[0], ent->mins[1], ent->mins[2] }, save_maxs = { ent->maxs[0], ent->maxs[1], ent->maxs[2] };
	trace_t tr;
	vec3_t below = {};
#else
	vec3_t save_mins = { 0 }, save_maxs = { 0 }, below = { 0 };
	trace_t tr = { 0 };
	float mid_x = 0.0f, mid_y = 0.0f, third_x = 0.0f, third_y = 0.0f;
	int q = 0;

	VectorCopy(ent->r.mins, save_mins);
	VectorCopy(ent->r.maxs, save_maxs);
#endif
	VectorCopy(ent->SHR_currentOrigin, below);
	below[2] -= 2.0f;
	// its middle: an eighth of it round its centre - a box tips over once its centre is past the edge (the middle third
	// held one that hung far over the edge of the crate under it, sliding on as on a corner)
#ifdef SP_GAME
	const float mid_x = 0.5f * (save_mins[0] + save_maxs[0]), mid_y = 0.5f * (save_mins[1] + save_maxs[1]);
	const float third_x = (save_maxs[0] - save_mins[0]) / 16.0f, third_y = (save_maxs[1] - save_mins[1]) / 16.0f;
#else
	mid_x = 0.5f * (save_mins[0] + save_maxs[0]);
	mid_y = 0.5f * (save_mins[1] + save_maxs[1]);
	third_x = (save_maxs[0] - save_mins[0]) / 16.0f;
	third_y = (save_maxs[1] - save_mins[1]) / 16.0f;
#endif
	ent->SHR_mins[0] = mid_x - third_x; ent->SHR_maxs[0] = mid_x + third_x;
	ent->SHR_mins[1] = mid_y - third_y; ent->SHR_maxs[1] = mid_y + third_y;
	Thing_Trace(&tr, ent, ent->SHR_currentOrigin, below);
	VectorCopy(save_mins, ent->SHR_mins);
	VectorCopy(save_maxs, ent->SHR_maxs);
	if (tr.fraction < 1.0f || tr.startsolid)
	{
		return qtrue;
	}
	// which of the four quarters has nothing under it: away from the ones that have
	VectorClear(out);
#ifdef SP_GAME
	for (int q = 0; q < 4; q++)
	{
#else
	for (q = 0; q < 4; q++)
	{
#endif
		const float sx = q & 1 ? 1.0f : -1.0f, sy = q & 2 ? 1.0f : -1.0f;
		ent->SHR_mins[0] = sx > 0 ? mid_x : save_mins[0]; ent->SHR_maxs[0] = sx > 0 ? save_maxs[0] : mid_x;
		ent->SHR_mins[1] = sy > 0 ? mid_y : save_mins[1]; ent->SHR_maxs[1] = sy > 0 ? save_maxs[1] : mid_y;
		Thing_Trace(&tr, ent, ent->SHR_currentOrigin, below);
		if (tr.fraction >= 1.0f && !tr.startsolid)
		{
			out[0] += sx;
			out[1] += sy;
		}
	}
	VectorCopy(save_mins, ent->SHR_mins);
	VectorCopy(save_maxs, ent->SHR_maxs);
	out[2] = 0.0f;
	if (VectorNormalize(out) < 0.1f)
	{
		return qtrue; // (held up all round its middle - a hole under it: it stays)
	}
	return qfalse;
}

#ifdef SP_GAME
static void Thing_HitSound(const gentity_t* ent, thing_t* t, const float speed)
{
#else
static void Thing_HitSound(gentity_t* ent, thing_t* t, const float speed)
{
#endif
	if (ent->s.eType == ET_ITEM || speed < 120.0f || t->soundTime > level.time)
	{
		return;
	}
	t->soundTime = level.time + 200;
#ifdef SP_GAME
	G_Sound(ent, G_SoundIndex(Thing_Mass(ent) > 100.0f ? "sound/movers/objects/objectHitHeavy.wav" : "sound/movers/objects/objectHit.wav"));
}
#else
	G_Sound(ent, CHAN_ITEM, G_SoundIndex(Thing_Mass(ent) > 100.0f ? "sound/movers/objects/objectHitHeavy.wav" : "sound/movers/objects/objectHit.wav"));
}

// a map's item that was moved goes back to its place when it has lain a while (the rule Force Push has for them)
static void Thing_ItemHomeTimer(gentity_t* ent)
{
	if (ent->s.eType == ET_ITEM && !(ent->flags & FL_DROPPED_ITEM) && (ent->think == ResetItem || ent->nextthink <= 0))
	{
		// (nothing else waits to be thought: an item at rest keeps the think it was spawned with, long done)
		ent->think = ResetItem;
		ent->nextthink = level.time + THING_HOME_TIME;
	}
}
#endif

// Does 'holder' stand on 'ent', or on what stands on it? Nobody lifts the crate under his own feet (he would ride it up).
static qboolean Thing_UnderFeet(const gentity_t* ent, const gentity_t* holder)
{
#ifdef SP_GAME
	if (!holder->client)
	{
		return qfalse;
	}
	const int ground = holder->client->ps.groundEntityNum;
#else
	int list[32] = { 0 };
	int count = 0, k = 0, ground = 0;
	if (!holder->client)
	{
		return qfalse;
	}
	ground = holder->client->ps.groundEntityNum;
#endif
	if (ground == ent->s.number)
	{
		return qtrue;
	}
	if (ground < 0 || ground >= ENTITYNUM_WORLD)
	{
		return qfalse;
	}
#ifdef SP_GAME
	int list[32];
	const int count = Thing_Riders(ent, list, 0, 32, 0);
	for (int k = 0; k < count; k++)
	{
#else
	count = Thing_Riders(ent, list, 0, 32, 0);
	for (k = 0; k < count; k++)
	{
#endif
		if (list[k] == ground)
		{
			return qtrue;
		}
	}
	return qfalse;
}
#ifndef SP_GAME
static qboolean Thing_MayHold(const gentity_t* holder);
void G_ThingLetGo(gentity_t* ent);
#endif

// every frame a thing is held: 'to' is where the holder wants its middle. qfalse: he cannot have it.
qboolean G_ThingHold(gentity_t* ent, const gentity_t* holder, const vec3_t to)
{
#ifdef SP_GAME
	if (!holder || !G_ThingClaim(ent))
	{
		return qfalse;
	}
	thing_t* t = &s_things[ent->s.number];
#else
	thing_t* t = NULL;
	int i;
	if (!Thing_MayHold(holder) || !G_ThingClaim(ent))
	{
		return qfalse;
	}
	t = &s_things[ent->s.number];
#endif
	if (t->thrownTime > level.time)
	{
		return qfalse; // pushed out of a hand a moment ago: it flies
	}
	if (Thing_UnderFeet(ent, holder))
	{
		if (t->holder == holder->s.number)
		{
			G_ThingLetGo(ent); // (he stepped onto what he held: it falls)
		}
		return qfalse;
	}
	if (t->holder != ENTITYNUM_NONE && t->holder != holder->s.number)
	{
		if (level.time - t->holdTime <= THING_HOLD_TIMEOUT)
		{
			return qfalse; // somebody else has it
		}
		t->holder = ENTITYNUM_NONE;
	}
	if (t->holder == ENTITYNUM_NONE)
	{
		if (ent->s.eType == ET_ITEM)
		{
#ifdef SP_GAME
			Thing_WakeAbove(ent); // what lay on an item stays behind (a model takes along what stands on it)
		}
		t->holdDist = 0.0f;
#else
			Thing_WakeAbove(ent, 0); // what lay on an item stays behind (a model takes along what stands on it)
		}
		t->holdDist = 0.0f;
		VectorCopy(ent->r.currentOrigin, t->holdFrom);
#endif
	}
	Thing_Wake(ent, t);
	t->holder = holder->s.number;
	t->holdTime = level.time;
	s_holds[holder->s.number] = ent->s.number + 1;
#ifdef SP_GAME
	for (int i = 0; i < 3; i++)
	{
#else
	for (i = 0; i < 3; i++)
	{
#endif
		t->holdTo[i] = to[i] - 0.5f * (ent->SHR_mins[i] + ent->SHR_maxs[i]);
	}
#ifdef SP_GAME
	return qtrue;
}

extern qboolean G_ControlledByPlayer(const gentity_t* self);

// Things are for the player's hand (and for whom he leads): a Jedi the game plays grips his enemy, and when he cannot
// reach him he does not pick up a crate instead.
static qboolean Thing_MayHold(const gentity_t* holder)
{
	return holder && holder->client && (holder->s.number < MAX_CLIENTS || G_ControlledByPlayer(holder)) ? qtrue : qfalse;
}
#else
	Thing_ItemHomeTimer(ent);
	return qtrue;
}

// Things are for a player's hand: a bot or an NPC grips his enemy, and when he cannot reach him he does not pick up a
// crate instead (as the cut-off parts, w_force.c WP_GripFindNearMP).
static qboolean Thing_MayHold(const gentity_t* holder)
{
	return holder && holder->inuse && holder->client && holder->s.number < MAX_CLIENTS && !(holder->r.svFlags & SVF_BOT) && !holder->NPC
		&& holder->client->pers.connected == CON_CONNECTED && holder->client->sess.sessionTeam != TEAM_SPECTATOR ? qtrue : qfalse;
}
#endif

// Force Grasp / Force Grip take it (qfalse: no thing, or somebody else has it)
qboolean G_ThingTake(gentity_t* ent, const gentity_t* holder)
{
	vec3_t middle = { 0 };
	if (!Thing_MayHold(holder) || G_ThingKind(ent) == THING_NONE)
	{
		return qfalse;
	}
	G_ThingMiddle(ent, middle);
	return G_ThingHold(ent, holder, middle);
}

#ifdef SP_GAME
// ... and hold it, every frame, as they hold a cut-off body part: over where it lay ('lift_to'), or - 'carry' - with
// the view, at the distance from the hand it had when it was taken; never under the hand.
qboolean G_ThingHoldGrip(gentity_t* ent, const gentity_t* holder, const vec3_t hand, const vec3_t dir, const vec3_t lift_to,
	const qboolean carry)
{
	vec3_t middle = {}, to = {};
	if (G_ThingKind(ent) == THING_NONE)
	{
#else
static qboolean Thing_Seen(const gentity_t* self, const gentity_t* ent, const vec3_t eye);

// ... and hold it, every frame, as they hold a cut-off body part: over where it lay, or - 'carry' - with the view, at
// the distance from the hand it had when it was taken; never under the hand. qfalse: the hold is over (it is gone,
// out of reach, behind a wall, somebody else's).
qboolean G_ThingHoldGrip(gentity_t* ent, const gentity_t* holder, const vec3_t eye, const vec3_t hand, const vec3_t dir,
	const qboolean carry)
{
	vec3_t middle = { 0 }, to = { 0 };
	const thing_t* was = NULL;
	thing_t* t = NULL;
	qboolean first = qfalse;
	int i;

	if (!ent || !Thing_MayHold(holder) || G_ThingKind(ent) == THING_NONE)
	{
#endif
		return qfalse;
	}
	G_ThingMiddle(ent, middle);
#ifdef SP_GAME
	const thing_t* was = Thing_Get(ent);
	const qboolean first = !was || was->holder != holder->s.number || was->holdDist <= 0.0f ? qtrue : qfalse;
#else
	if (Distance(middle, eye) > MAX_GRIP_DISTANCE * 1.5f + 0.5f * Distance(ent->r.mins, ent->r.maxs) || !Thing_Seen(holder, ent, eye))
	{
		return qfalse;
	}
	was = Thing_Get(ent);
	first = !was || was->holder != holder->s.number || was->holdDist <= 0.0f ? qtrue : qfalse;
#endif
	if (!G_ThingHold(ent, holder, middle))
	{
		return qfalse;
	}
#ifdef SP_GAME
	thing_t* t = &s_things[ent->s.number];
#else
	t = &s_things[ent->s.number];
#endif
	if (first)
	{
		// (a big thing far enough away that it is not carried in his face)
		const float width = sqrtf((ent->SHR_maxs[0] - ent->SHR_mins[0]) * (ent->SHR_maxs[0] - ent->SHR_mins[0])
			+ (ent->SHR_maxs[1] - ent->SHR_mins[1]) * (ent->SHR_maxs[1] - ent->SHR_mins[1]));
#ifdef SP_GAME
		const float least = FORCE_GRIP_3_MIN_DIST > 0.5f * width + 64.0f ? FORCE_GRIP_3_MIN_DIST : 0.5f * width + 64.0f;
		const float most = FORCE_GRIP_3_MAX_DIST > least ? FORCE_GRIP_3_MAX_DIST : least;
#else
		const float least = THING_CARRY_MIN > 0.5f * width + 64.0f ? THING_CARRY_MIN : 0.5f * width + 64.0f;
		const float most = THING_CARRY_MAX > least ? THING_CARRY_MAX : least;
#endif
		const float dist = Distance(hand, middle);
		t->holdDist = dist < least ? least : dist > most ? most : dist;
	}
	if (carry)
	{
		VectorMA(hand, t->holdDist, dir, to);
	}
	else
	{
#ifdef SP_GAME
		for (int i = 0; i < 3; i++)
		{
			to[i] = lift_to[i] + 0.5f * (ent->mins[i] + ent->maxs[i]); // ('lift_to' is where its origin goes)
		}
	}
	if (to[2] < hand[2])
	{
		to[2] = hand[2];
	}
	for (int i = 0; i < 3; i++)
	{
#else
		for (i = 0; i < 3; i++)
		{
			to[i] = t->holdFrom[i] + 0.5f * (ent->r.mins[i] + ent->r.maxs[i]);
		}
		to[2] += THING_LIFT;
	}
	if (to[2] < hand[2])
	{
		to[2] = hand[2];
	}
	for (i = 0; i < 3; i++)
	{
#endif
		t->holdTo[i] = to[i] - 0.5f * (ent->SHR_mins[i] + ent->SHR_maxs[i]);
	}
	return qtrue;
}

qboolean G_ThingHeldBy(const gentity_t* ent, const gentity_t* holder)
{
#ifdef SP_GAME
	const thing_t* t = Thing_Get(ent);
#else
	const thing_t* t = ent ? Thing_Get(ent) : NULL;
#endif
	return t && t->holder != ENTITYNUM_NONE && (!holder || t->holder == holder->s.number) ? qtrue : qfalse;
}

#ifndef SP_GAME
// did 'holder' take 'ent' as a thing (it may be gone since: picked up, broken)?
qboolean G_ThingInHand(const gentity_t* holder, const gentity_t* ent)
{
	if (!holder || !ent || holder->s.number < 0 || holder->s.number >= MAX_GENTITIES)
	{
		return qfalse;
	}
	return s_holds[holder->s.number] == (int)(ent - g_entities) + 1 ? qtrue : qfalse;
}
#endif

// let go: it flies on as it went
void G_ThingLetGo(gentity_t* ent)
{
	thing_t* t = Thing_Get(ent);
#ifndef SP_GAME
	float speed = 0.0f;
#endif
	if (!t || t->holder == ENTITYNUM_NONE)
	{
		return;
	}
	if (t->holder >= 0 && t->holder < MAX_GENTITIES && s_holds[t->holder] == ent->s.number + 1)
	{
		s_holds[t->holder] = 0;
	}
	ent->forcePuller = t->holder; // (it does not hurt the one who threw it, DoImpact)
	ent->forcePushTime = level.time + 600;
	t->aimedPush = ent->forcePushTime; // (out of a hand it flies as it went: where he looks does not turn it)
	t->holder = ENTITYNUM_NONE;
	t->holdDist = 0.0f;
	t->grounded = qfalse;
	t->quiet = 0;
#ifdef SP_GAME
	const float speed = VectorLength(t->vel);
#else
	speed = VectorLength(t->vel);
#endif
	if (speed > THING_MAX_SPEED)
	{
		VectorScale(t->vel, THING_MAX_SPEED / speed, t->vel);
	}
#ifndef SP_GAME
	Thing_ItemHomeTimer(ent);
#endif
}

// the grip on 'ent' ends. qtrue: it is, or was, a thing - nothing else is to be done with it (it flies on by itself,
// or it is gone: picked up, broken)
qboolean G_ThingGripEnd(gentity_t* ent, const gentity_t* holder)
{
	qboolean held = qfalse;
#ifdef SP_GAME
	if (!ent || !holder)
	{
		return qfalse;
	}
	const int number = static_cast<int>(ent - g_entities); // (a freed entity has lost its own)
	if (s_holds[holder->s.number] == number + 1)
	{
#else
	if (!ent || !holder || holder->s.number < 0 || holder->s.number >= MAX_GENTITIES)
	{
		return qfalse;
	}
	if (s_holds[holder->s.number] == (int)(ent - g_entities) + 1) // (a freed entity has lost its own number)
	{
#endif
		s_holds[holder->s.number] = 0;
		held = qtrue;
	}
	if (!ent->inuse)
	{
		return held;
	}
	if (G_ThingHeldBy(ent, holder))
	{
		G_ThingLetGo(ent);
		return qtrue;
	}
#ifdef SP_GAME
	return held || ent->s.eType == ET_ITEM || ent->svFlags & SVF_BROKEN || Thing_Get(ent) || G_ThingKind(ent) != THING_NONE ? qtrue : qfalse;
}
#else
	return held;
}

// an item's own think goes on while it is ours: a dropped weapon's time runs out, a moved item goes back to its place
static void Thing_ItemThink(gentity_t* ent, thing_t* t)
{
	vec3_t was = { 0 };
	VectorCopy(ent->r.currentOrigin, was);
	G_RunThink(ent);
	if (!ent->inuse || VectorCompare(was, ent->r.currentOrigin))
	{
		return;
	}
	// put somewhere else (ResetItem): it lies there
	if (t->holder != ENTITYNUM_NONE)
	{
		G_ThingLetGo(ent);
	}
	t->awake = qfalse;
	t->quiet = 0;
	t->checkTime = level.time + THING_CHECK_TIME;
	VectorClear(t->vel);
	G_SetOrigin(ent, ent->r.currentOrigin);
	ent->s.groundEntityNum = ENTITYNUM_WORLD;
	trap->LinkEntity((sharedEntity_t*)ent);
}
#endif

// one game frame of a thing. qtrue: it was moved here, the frame's usual run of the entity is left out
// What force push / pull gave it is limited: the toss goes by mass, and a crate whose mass comes from its size left at up
// to 1500 units a second (pulled, it hit the one who pulled at that speed and blew up on him). Pulled, it is no faster than
// lets it come down and slide to a stop a step in front of him (a pick-up item: at his feet). What stands on it stays on
// it: lifted with it, taken along by the friction only - pushed out from under it, the upper one tips off behind it.
static void Thing_Pushed(const gentity_t* ent, thing_t* t)
{
#ifndef SP_GAME
	float most = THING_PUSH_SPEED, speed = 0.0f;
#endif
	if (ent->forcePushTime <= level.time)
	{
		return; // (not the Force: an explosion's toss)
	}
	if (t->vel[2] > 0.5f * THING_PUSH_SPEED)
	{
		t->vel[2] = 0.5f * THING_PUSH_SPEED;
	}
#ifdef SP_GAME
	float most = THING_PUSH_SPEED;
#endif
	if (ent->forcePuller >= 0 && ent->forcePuller < ENTITYNUM_WORLD && g_entities[ent->forcePuller].inuse
		&& g_entities[ent->forcePuller].client)
	{
		vec3_t to_him = { 0 };
#ifndef SP_GAME
		float dist = 0.0f;
#endif
		VectorSubtract(g_entities[ent->forcePuller].SHR_currentOrigin, ent->SHR_currentOrigin, to_him);
		to_him[2] = 0.0f;
#ifdef SP_GAME
		const float dist = VectorNormalize(to_him);
#else
		dist = VectorNormalize(to_him);
#endif
		if (t->vel[0] * to_him[0] + t->vel[1] * to_him[1] > 0.0f)
		{
			// pulled
			const float way = ent->s.eType == ET_ITEM ? dist : dist - THING_PULL_STOP - 0.5f * (ent->SHR_maxs[0] - ent->SHR_mins[0]);
			const float air = t->vel[2] > 0.0f && SHR_CVAR(g_gravity).value > 0.0f ? 2.0f * t->vel[2] / SHR_CVAR(g_gravity).value : 0.0f;
			const float stop = way > 0.0f ? THING_FRICTION * (sqrtf(air * air + 2.0f * way / THING_FRICTION) - air) : 0.0f;
			if (stop < most)
			{
				most = stop;
			}
		}
	}
#ifdef SP_GAME
	const float speed = sqrtf(t->vel[0] * t->vel[0] + t->vel[1] * t->vel[1]);
#else
	speed = sqrtf(t->vel[0] * t->vel[0] + t->vel[1] * t->vel[1]);
#endif
	if (speed > most)
	{
		t->vel[0] *= most / speed;
		t->vel[1] *= most / speed;
	}
}

// a model's script goes on while it is ours (its think - the fall the map gave it - does not: that is done here)
static void Thing_ModelScript(gentity_t* ent)
{
	const int next = ent->nextthink;
	ent->nextthink = 0;
	G_RunThink(ent);
	if (ent->inuse && ent->nextthink == 0)
	{
		ent->nextthink = next;
	}
}

#ifdef SP_GAME
// --- g_thingPhysics 2: the things as rigid bodies (Jolt Physics, shared/game/md_physics.cpp; DH 2026-12-10: "echte
// Physik-Engine") ---
// A crate tips over, rolls, lies aslant, stands on another as far as its weight lets it. The physics has the map's
// brushes as ground and walls; every other solid entity - players, NPCs, lifts, doors, the crates nobody has touched
// yet - is kept in it as an obstacle that goes where the game puts it (and pushes what is in its way). A thing that is
// taken, pushed, pulled or hit becomes a body the physics moves; the entity shows where it is and how it is turned.
// It is linked and found by the upright box round it as it lies (mins / maxs); players and traces meet its box as it lies,
// turned (s.userVec1: its angles, s.userVec2: half its size - qcommon/q_turnedbox.h, the engine's traces). Pick-up items
// keep the rules above (they are no obstacle to anyone).

enum joltKind_t : byte
{
#else
// a map's item back in its place, at rest
static void Thing_ItemHome(gentity_t* ent)
{
	VectorCopy(ent->origOrigin, ent->s.origin);
	G_SetOrigin(ent, ent->origOrigin);
	ent->s.groundEntityNum = ENTITYNUM_WORLD;
	if (ent->r.linked)
	{
		trap->LinkEntity((sharedEntity_t*)ent);
	}
}

/*
---------------------------------------------------------------------------
g_thingPhysics 2 (DH 2026-12-10): the things as rigid bodies (shared/game/md_physics.cpp, Jolt Physics) - a crate tips
over, rolls, lies aslant, stacks. The physics world has the map's solid brushes as ground and walls; every other solid
entity - players, NPCs, lifts, doors, the crates nobody has touched yet - is kept in it as an obstacle that goes where
the game puts it (and pushes what is in its way). A thing that is taken, pushed, pulled or hit becomes a body the
physics moves; the entity shows where it is and how it is turned. It is linked and found by the upright box round it as it
lies (r.mins / r.maxs); players and traces meet its box as it lies, turned (s.userVec1: its angles, s.userVec2: half its
size - qcommon/q_turnedbox.h, the server's and the clients' traces). The clients get the upright box as it is, too (the one
packed in s.solid is as wide as long round the origin): in s.origin2 (mins) and s.angles2 (maxs) - cg_predict.c
CG_ThingBox. Pick-up items keep the rules above (they are no obstacle to anyone).
---------------------------------------------------------------------------
*/

typedef enum
{
#endif
	JOLT_NONE,
	JOLT_OBSTACLE, // a box that goes where the entity is
	JOLT_MODEL, // a brush model (lift, door) that goes where the entity is
	JOLT_THING, // a thing the physics moves
#ifdef SP_GAME
	JOLT_FAILED // could not be made (a model with no solid brush): not tried again
};

struct joltMirror_t
{
#else
	JOLT_FAILED // could not be made (a model with no solid brush): not tried again
} joltKind_t;

typedef struct
{
#endif
	joltKind_t kind;
	int stamp; // the entity's 'freetime' when it was made: the same through one life of the entity number
	qboolean moving;
	vec3_t origin, angles, mins, maxs;
	vec3_t pressAt; // a body: where the weight of who stands on it pressed last (Jolt_Weights)
	int pressTime; // ... and when
	int teleportBit; // a figure: its EF_TELEPORT_BIT when its body was last put (the game flips it at every teleport)
#ifdef SP_GAME
};
#else
} joltMirror_t;
#endif

static joltMirror_t s_jolt[MAX_GENTITIES];
static int s_joltFrameTime = -1;
static qboolean s_joltMapTried = qfalse;

static void Jolt_Print(const char* text)
{
	SHR_Print("%s", text);
}

static int Jolt_ReadFile(const char* path, void** buffer)
{
#ifdef SP_GAME
	return static_cast<int>(gi.FS_ReadFile(path, buffer));
}

static void Jolt_FreeFile(void* buffer)
{
	gi.FS_FreeFile(buffer);
}

static qboolean Jolt_On()
{
	Thing_Cvars();
	return g_thingPhysics->integer == 2 && MDP_MapLoaded() ? qtrue : qfalse;
}

// the ragdolls of the physics world (g_ragphys.cpp)
extern void G_JoltRagBeforeStep(float frame);
extern void G_JoltRagFrame();
extern void G_JoltRagReset();

// a new map, a loaded game: no body is left
static void Jolt_Reset()
{
#else
	fileHandle_t f = 0;
	const int len = trap->FS_Open(path, &f, FS_READ);
	*buffer = NULL;
	if (len <= 0 || !f)
	{
		if (f)
		{
			trap->FS_Close(f);
		}
		return -1;
	}
	*buffer = malloc(len);
	if (*buffer)
	{
		trap->FS_Read(*buffer, len, f);
	}
	trap->FS_Close(f);
	return *buffer ? len : -1;
}

static void Jolt_FreeFile(void* buffer)
{
	free(buffer);
}

static qboolean Jolt_On(void)
{
	return g_thingPhysics.integer == 2 && MDP_MapLoaded() ? qtrue : qfalse;
}

// a new map: no body is left
static void Jolt_Reset(void)
{
#endif
	MDP_ClearAll();
	G_JoltRagReset(); // (the ragdolls of the physics world, g_ragphys.c)
	memset(s_jolt, 0, sizeof s_jolt);
	s_joltFrameTime = -1;
	s_joltMapTried = qfalse;
}

static void Jolt_Forget(const int n)
{
#ifndef SP_GAME
	if (s_jolt[n].kind == JOLT_THING && g_entities[n].inuse)
	{
		VectorClear(g_entities[n].s.origin2); // (its box as it lay: no more)
		VectorClear(g_entities[n].s.angles2);
	}
	VectorClear(g_entities[n].s.userVec1); // (traced upright again - Jolt_Run)
	VectorClear(g_entities[n].s.userVec2);
#endif
	if (s_jolt[n].kind != JOLT_NONE)
	{
		MDP_WakeAt(n); // (what lay on it falls: asleep, it hung in the air where this one had been)
		MDP_Remove(n);
	}
	memset(&s_jolt[n], 0, sizeof s_jolt[n]);
#ifdef SP_GAME
	VectorClear(g_entities[n].s.userVec1); // (no box as it lies: traced upright again - Jolt_Run)
	VectorClear(g_entities[n].s.userVec2);
#endif
}

#ifndef SP_GAME
// a thing is set down somewhere else at once, as if somebody had carried it there (the console's "missionents put")
void G_ThingPut(gentity_t* ent, const vec3_t org)
{
	vec3_t spot;

	VectorCopy(org, spot); // (G_SetOrigin takes no const here)
	Jolt_Forget(ent->s.number);
	memset(&s_things[ent->s.number], 0, sizeof s_things[ent->s.number]);
	G_SetOrigin(ent, spot);
	trap->LinkEntity((sharedEntity_t*)ent);
	if (G_ThingClaim(ent))
	{
		Thing_Wake(ent, &s_things[ent->s.number]);
	}
}

#endif
// Knocked down as a man by a car in a game of today (DH 2026-12-11: "wenn ich eine Kiste auf den Gegner werfe, soll er darunter
// begraben werden und sie wirklich an ihm dran sein ... wie bei GTA"): an NPC a crate hits hard becomes a ragdoll of the physics
// as it hits - the crate goes on into him without bouncing (MDP_SetKnockable) and meets his limbs in the next step with all
// its speed: it throws them as heavy as they are and comes down on them. Not the player (G_Knockdown: as before), not one
// knocked down already, nor for a while one who stood it (a Jedi's flip): the crate meets him as an obstacle then.
// Knocked down as a man by a car in a game of today (DH 2026-12-11: "wenn ich eine Kiste auf den Gegner werfe, soll er darunter
// begraben werden und sie wirklich an ihm dran sein ... wie bei GTA"; in MP DH 2026-12-12: "mach mit MP weiter bis es in beiden
// geht"; as single player g_things.cpp): an NPC a crate hits hard becomes a ragdoll of the physics as it hits - the crate goes on
// into him without bouncing (MDP_SetKnockable) and meets his limbs in the next step with all its speed: it throws them as heavy
// as they are and comes down on them. Not a player (G_Knockdown: as before), not one knocked down already, nor for a while one
// who stood it (a Jedi's flip): the crate meets him as an obstacle then.
static int s_knockOff[MAX_GENTITIES]; // until when he is no more knocked so

// one knocked down who lies (as an animation: not as a ragdoll - Jolt_Obstacle) - not one who gets up again
static qboolean Jolt_LiesKnocked(const gentity_t* e)
{
	return PM_InKnockDown(&e->client->ps) && !PM_InGetUp(&e->client->ps) ? qtrue : qfalse;
}

#ifdef SP_GAME
extern qboolean G_JoltRagsOn();
#endif

static qboolean Jolt_KnockAsRag(const gentity_t* e)
{
#ifdef SP_GAME
	// (one who gets up is knocked as one who stands - DH 2026-12-12: "wenn ich den NPC umstosse und er sich in der
	// aufsteh animaiton befindet ... das es abprallt": not to be knocked then, he met a crate as a wall the size of one
	// who stands - pmove gives that box from the getup's first frame on, bg_pmove.cpp - and it bounced off it)
	if (!e->inuse || !e->client || !e->NPC || e->s.number == 0 || e->health <= 0 || Jolt_LiesKnocked(e)
		|| !G_JoltRagsOn())
	{
		return qfalse;
	}
	const int off = s_knockOff[e->s.number];
#else
	int off = 0;
	// (one who gets up is knocked as one who stands - DH 2026-12-12, as single player g_things.cpp: not to be knocked then, he
	// met a crate as a wall the size of one who stands - pmove gives that box from the getup's first frame on - and it bounced)
	if (!e->inuse || !e->client || !e->NPC || e->s.number < MAX_CLIENTS || e->health <= 0 || Jolt_LiesKnocked(e)
		|| !g_thingRagFall.integer || !G_JoltRagsOn())
	{
		return qfalse;
	}
	off = s_knockOff[e->s.number];
#endif
	return level.time >= off || off - level.time > THING_KNOCK_OFF_TIME ? qtrue : qfalse; // (a time of an earlier map)
}

#ifdef SP_GAME
extern qboolean G_RagDoll(gentity_t* ent, vec3_t forcedAngles);
extern qboolean G_JoltRagged(const gentity_t* ent);
#endif

// he becomes a ragdoll of the physics now - before the next step, which the thing that knocks him then makes with his limbs
static qboolean Jolt_RagNow(gentity_t* other)
{
#ifdef SP_GAME
	vec3_t angles = { 0.0f, other->currentAngles[YAW], 0.0f };
	G_RagDoll(other, angles);
	return G_JoltRagged(other);
}

extern qboolean G_RagFalling(const gentity_t* ent);
#else
	return G_RagFallStart(other) && G_JoltRagged(other) ? qtrue : qfalse;
}
#endif

// is 'e' something a crate meets (and that the physics does not move)?
static qboolean Jolt_Obstacle(const gentity_t* e)
{
	if (!e->inuse || !e->SHR_linked || e->s.number >= ENTITYNUM_WORLD || !(e->SHR_contents & (CONTENTS_SOLID | CONTENTS_BODY | CONTENTS_PLAYERCLIP)))
	{
		return qfalse;
	}
	if (e->s.eType == ET_ITEM || e->s.eType == ET_MISSILE || e->SHR_svFlags & SVF_BROKEN)
	{
		return qfalse;
	}
#ifdef SP_GAME
	if (e->client && (e->health <= 0 || G_RagFalling(e)))
	{
#else
	if (e->client && (e->health <= 0 || e->client->sess.sessionTeam == TEAM_SPECTATOR || G_RagFalling(e)))
	{
#endif
		return qfalse; // (a body on the floor: no wall. Nor one knocked down who lies as a ragdoll - what fell on him falls on.)
		// on him falls on.)
	}
	return qtrue;
}

// has it its box as the physics had it turned (s.userVec1 / 2: a loaded game's crate, before it is a body again)?
static qboolean Jolt_HasTurnedBox(const gentity_t* e)
{
#ifdef SP_GAME
	for (int i = 0; i < 3; i++)
	{
#else
	int i = 0;
	for (i = 0; i < 3; i++)
	{
#endif
		if (!(e->s.userVec2[i] > 0.5f && e->s.userVec2[i] < 1000.0f)) // (not one: none, or a save of another build's)
		{
			return qfalse;
		}
	}
	return e->client ? qfalse : qtrue;
}

// keep every obstacle where its entity is
static void Jolt_Obstacles(const float frame)
{
#ifdef SP_GAME
	for (int n = 0; n < globals.num_entities && n < ENTITYNUM_WORLD; n++)
	{
#else
	int n = 0;
	for (n = 0; n < level.num_entities && n < ENTITYNUM_WORLD; n++)
	{
#endif
		gentity_t* e = &g_entities[n];
		joltMirror_t* m = &s_jolt[n];
#ifndef SP_GAME
		const thing_t* t = NULL;
		joltKind_t kind = JOLT_NONE;
		vec3_t angles = { 0 };
#endif
		if (m->kind != JOLT_NONE && (!e->inuse || m->stamp != e->freetime))
		{
			Jolt_Forget(n); // gone, or the number has a new life
		}
		MDP_SetKnockable(n, Jolt_KnockAsRag(e) ? THING_KNOCK_MASS : 0.0f, THING_STAND_WEIGHT, THING_KNOCK_SPEED);
		if (m->kind == JOLT_THING)
		{
			continue; // (Jolt_Run)
		}
#ifdef SP_GAME
		const thing_t* t = e->inuse ? Thing_Get(e) : nullptr;
#else
		t = e->inuse ? Thing_Get(e) : NULL;
#endif
		if (t && e->s.eType != ET_ITEM)
		{
			continue; // (claimed: Jolt_Run makes it a body the physics moves)
		}
		if (t || !Jolt_Obstacle(e))
		{
			if (m->kind != JOLT_NONE && m->kind != JOLT_FAILED)
			{
				Jolt_Forget(n);
			}
			else if (m->kind == JOLT_FAILED && !e->inuse)
			{
				Jolt_Forget(n);
			}
			continue;
		}
#ifdef SP_GAME
		const joltKind_t kind = e->bmodel ? JOLT_MODEL : JOLT_OBSTACLE;
		vec3_t angles = {};
#else
		kind = e->r.bmodel ? JOLT_MODEL : JOLT_OBSTACLE;
#endif
		if (!e->client)
		{
			VectorCopy(e->SHR_currentAngles, angles);
		}
		if (m->kind == JOLT_FAILED)
		{
			continue;
		}
		if (m->kind != kind || kind == JOLT_OBSTACLE && (!VectorCompare(m->mins, e->SHR_mins) || !VectorCompare(m->maxs, e->SHR_maxs)))
		{
			int made = 0;
			if (kind == JOLT_MODEL)
			{
				made = e->model && e->model[0] == '*' ? MDP_AddBrushModel(n, atoi(e->model + 1), e->SHR_currentOrigin, angles) : 0;
			}
			else
			{
#ifdef SP_GAME
				vec3_t low = {};
#else
				vec3_t low;
#endif
				VectorCopy(e->SHR_mins, low);
				if (e->client)
				{
					low[2] += THING_FEET_FREE;
				}
				// a loaded game's crate the physics had turned: its box as it lay (s.userVec1 / 2, Jolt_Run), not the upright
				// one round it - bigger, it would stand in what lay against it
				made = Jolt_HasTurnedBox(e) ? MDP_AddTurnedBox(n, e->SHR_currentOrigin, angles, e->SHR_mins, e->SHR_maxs, e->s.userVec2, e->s.userVec1,
					Thing_Mass(e), 0) : MDP_AddBox(n, e->SHR_currentOrigin, angles, low, e->SHR_maxs, Thing_Mass(e), 0);
				if (made && e->client)
				{
					MDP_SetFriction(n, 0.0f); // (he does not drag the crate he walks on)
				}
			}
			m->kind = made ? kind : JOLT_FAILED;
			m->stamp = e->freetime;
			m->moving = qfalse;
			VectorCopy(e->SHR_currentOrigin, m->origin);
			VectorCopy(angles, m->angles);
			VectorCopy(e->SHR_mins, m->mins);
			VectorCopy(e->SHR_maxs, m->maxs);
			m->teleportBit = e->client ? e->client->ps.eFlags & EF_TELEPORT_BIT : 0;
			continue;
		}
#ifdef SP_GAME
		const int teleport_bit = e->client ? e->client->ps.eFlags & EF_TELEPORT_BIT : 0;
		if (teleport_bit != m->teleportBit || Distance(m->origin, e->currentOrigin) > THING_JUMP_SPEED * frame + THING_PUSH_SLACK)
		{
			// it jumped (DH 2026-12-11, jp_jr8: one put by setviewpos beside a body under a crate sent the crate off at
			// 1200 units / s): moved there in one step its body would sweep through all between at that speed and throw
			// what it meets so - it is put there instead, still; what it is put into the world pushes out of it
			m->teleportBit = teleport_bit;
#else
		if ((e->client ? e->client->ps.eFlags & EF_TELEPORT_BIT : 0) != m->teleportBit
			|| Distance(m->origin, e->r.currentOrigin) > THING_JUMP_SPEED * frame + THING_PUSH_SLACK)
		{
			// it jumped (as SP g_things.cpp): moved there in one step its body would sweep through all between at that
			// speed and throw what it meets so - it is put there instead, still
			m->teleportBit = e->client ? e->client->ps.eFlags & EF_TELEPORT_BIT : 0;
#endif
			MDP_Teleport(n, e->SHR_currentOrigin, angles);
			VectorCopy(e->SHR_currentOrigin, m->origin);
			VectorCopy(angles, m->angles);
			m->moving = qfalse;
			continue;
		}
		if (!VectorCompare(m->origin, e->SHR_currentOrigin) || !VectorCompare(m->angles, angles))
		{
			MDP_MoveTo(n, e->SHR_currentOrigin, angles, frame);
			VectorCopy(e->SHR_currentOrigin, m->origin);
			VectorCopy(angles, m->angles);
			m->moving = qtrue;
		}
		else if (m->moving)
		{
			MDP_MoveTo(n, e->SHR_currentOrigin, angles, frame); // (it stopped: so does its body)
			m->moving = qfalse;
		}
	}
}

qboolean G_ThingVelocity(const gentity_t* ent, vec3_t vel)
{
	const thing_t* t = ent && ent->inuse ? Thing_Get(ent) : NULL;
	if (!t || !t->awake && t->holder == ENTITYNUM_NONE)
	{
		VectorClear(vel);
		return qfalse;
	}
	VectorCopy(t->vel, vel); // (not in s.pos.trDelta: here that is a push from outside, taken and cleared every frame)
	return qtrue;
}

// A thing that comes at a figure hard enough, or is put down on its head, knocks it down (DH 2026-12-11: "wenn ich eine
// Kiste auf einen NPC lege sollte dieser geragdollt werden stattdessen wird die kiste abgestossen von ihm bzw. slidet",
// "auch wenn ich ihn von der Seite damit treffe ist er wie eine Wand"). In the physics a figure is an obstacle that does
// not give - the game moves it -: the crate bounced off him as off a wall. He takes of the blow what a body of a person's
// weight would: the speed the two came together with, times the thing's weight over both weights. He goes with it, and so
// does the thing (a blow that does not part them), instead of bouncing back. The living fall and get up again (a ragdoll is
// only for the dead). qfalse: he stood it - too light a thing or too slow, held or just thrown by him, a Jedi's flip, the
// player not hit hard enough (G_Knockdown), a creature without the fall. 'resting': it lies on his head (Jolt_Loads).
// An NPC knocked down so falls as a ragdoll and gets up again (G_RagFallStart, g_main.cpp; DH 2026-12-11: "ich dachte wenn
// ich ein model mit der box anstosse das die ragdollt. Selbst wenn sie noch lebt").
// who did it, when a thing knocks 'other' down: who holds it, or threw or pushed it just now; else nobody - he himself, whom
// he does not blame (NPC_Pain). (A crate the map put down has the player, 0, as its puller from the start.)
static gentity_t* Thing_Blamed(const gentity_t* ent, const thing_t* t, gentity_t* other)
{
	if (t->holder != ENTITYNUM_NONE && g_entities[t->holder].inuse && g_entities[t->holder].client)
	{
		return &g_entities[t->holder];
	}
	if ((level.time < t->thrownTime || level.time < ent->forcePushTime + THING_THROWN_TIME) && ent->forcePuller >= 0
		&& ent->forcePuller < ENTITYNUM_WORLD && g_entities[ent->forcePuller].inuse && g_entities[ent->forcePuller].client)
	{
		return &g_entities[ent->forcePuller];
	}
	return other;
}

#ifdef SP_GAME
extern qboolean G_RagFallStart(gentity_t* ent);
extern void G_JoltRagStruck(const gentity_t* ent);

static qboolean Jolt_KnockDown(const gentity_t* ent, const thing_t* t, gentity_t* other, const float speed,
	const vec3_t normal_to_other, const qboolean resting = qfalse)
{
#else
// A thing that comes at a figure hard enough, or is put down on its head, knocks it down (DH 2026-12-11: "wenn ich eine
// Kiste auf einen NPC lege sollte dieser geragdollt werden stattdessen wird die kiste abgestossen von ihm bzw. slidet",
// "auch wenn ich ihn von der Seite damit treffe ist er wie eine Wand"). In the physics a figure is an obstacle that does
// not give - the game moves it -: the crate bounced off him as off a wall. He takes of the blow what a body of a person's
// weight would: the thing's own speed at him, times its weight over both weights. He goes with it, and so does the thing
// (a blow that does not part them), instead of bouncing back. The living fall and get up again (a ragdoll is only for the
// dead). qfalse: he stood it - too light a thing or too slow, held or just thrown by him, a Jedi's flip, a player not hit
// hard enough (as single player: G_Knockdown there), a creature without the fall. 'resting': it lies on his head
// (Jolt_Loads). An NPC knocked down so falls as a ragdoll and gets up again (G_RagFallStart, g_combat.c; DH 2026-12-11:
// "ich dachte wenn ich ein model mit der box anstosse das die ragdollt. Selbst wenn sie noch lebt"). (As single player
// g_things.cpp.)
static qboolean Jolt_KnockDown(const gentity_t* ent, const thing_t* t, gentity_t* other, const float speed,
	const vec3_t normal_to_other, const qboolean resting)
{
	float mass = 0.0f, into = 0.0f, given = 0.0f, strength = 0.0f;
	qboolean on_head = qfalse, as_rag = qfalse;
	vec3_t vel = { 0 }, dir = { 0 };
	gentity_t* by = other;
#endif
	if (!other->client || other->health <= 0 || other->s.number == t->holder || PM_InKnockDown(&other->client->ps)
		|| other->s.number == ent->forcePuller && level.time < t->thrownTime)
	{
		return qfalse;
	}
#ifdef SP_GAME
	const float mass = MDP_Mass(ent->s.number);
#else
	mass = MDP_Mass(ent->s.number);
#endif
	if (mass < THING_KNOCK_MASS)
	{
		return qfalse;
	}
#ifdef SP_GAME
	const qboolean as_rag = Jolt_KnockAsRag(other); // (before G_Knockdown: then he is knocked down)
	// (the thing's own speed at him, as it came: the physics has bounced it off him already. Not the speed they came
	// together with: one who runs into a crate at rest does not knock himself down.)
	vec3_t vel = {};
	VectorCopy(t->vel, vel);
	const float into = DotProduct(vel, normal_to_other);
	float given = mass * (into < speed ? into : speed) / (mass + THING_STAND_WEIGHT);
	const qboolean on_head = normal_to_other[2] < -0.6f && (into > 5.0f || resting) ? qtrue : qfalse; // (it came down on him)
#else
	as_rag = Jolt_KnockAsRag(other); // (before G_Knockdown: then he is knocked down)
	// (the thing's own speed at him, as it came: the physics has bounced it off him already. Not the speed they came
	// together with: one who runs into a crate at rest does not knock himself down.)
	VectorCopy(t->vel, vel);
	into = DotProduct(vel, normal_to_other);
	given = mass * (into < speed ? into : speed) / (mass + THING_STAND_WEIGHT);
	on_head = normal_to_other[2] < -0.6f && (into > 5.0f || resting) ? qtrue : qfalse; // (it came down on him)
#endif
	if (given < THING_KNOCK_SPEED && !on_head)
	{
		return qfalse;
	}
	given = given > THING_PUSH_SPEED ? THING_PUSH_SPEED : given;
#ifdef SP_GAME
	vec3_t dir = { normal_to_other[0], normal_to_other[1], 0.0f };
	if (VectorNormalize(dir) < 0.1f)
	{
		// straight down on him: he falls on his back
		const vec3_t yaw = { 0.0f, other->client->ps.viewangles[YAW], 0.0f };
#else
	strength = given * 2.0f;
	if (on_head && strength < 120.0f)
	{
		strength = 120.0f;
	}
	if (other->s.number < MAX_CLIENTS && !other->NPC && strength < 300.0f)
	{
		return qfalse; // (a player only if hit hard, as single player's G_Knockdown)
	}
	VectorSet(dir, normal_to_other[0], normal_to_other[1], 0.0f);
	if (VectorNormalize(dir) < 0.1f)
	{
		// straight down on him: he falls on his back
		vec3_t yaw = { 0 };
		yaw[YAW] = other->client->ps.viewangles[YAW];
#endif
		AngleVectors(yaw, dir, NULL, NULL);
		VectorScale(dir, -1.0f, dir);
	}
#ifdef SP_GAME
	gentity_t* by = Thing_Blamed(ent, t, other);
	const float strength = given * 2.0f;
	G_Knockdown(other, by, dir, on_head && strength < 120.0f ? 120.0f : strength, qtrue);
#else
	by = Thing_Blamed(ent, t, other);
	G_Knockdown(other, by, dir, strength, qtrue);
#endif
	if (!PM_InKnockDown(&other->client->ps))
	{
		return qfalse;
	}
#ifdef SP_GAME
	if (as_rag && G_RagFallStart(other) && Jolt_RagNow(other))
	{
#else
	if (as_rag && Jolt_RagNow(other))
	{
#endif
		// a ragdoll of the physics at once (Jolt_KnockAsRag): the thing the physics has bounced off him already goes on as it
		// came, into his limbs; one on his head comes down on him (it does not slide off him to a side, as it did when he
		// fell as an animation - into which it would have sunk)
		if (!resting)
		{
			MDP_SetVelocity(ent->s.number, t->vel);
		}
		MDP_Wake(ent->s.number);
		if (on_head)
		{
			G_JoltRagStruck(other); // (he goes down under it - G_JoltRagStruck)
		}
		return qtrue;
	}
	VectorMA(other->client->ps.velocity, given, dir, other->client->ps.velocity);
	if (!resting)
	{
		VectorMA(vel, -into * THING_STAND_WEIGHT / (mass + THING_STAND_WEIGHT), normal_to_other, vel);
	}
	if (on_head)
	{
		// as he gives way under it, it slides off him to a side - across the way he falls, to the side it is more on - and
		// comes down by him, not into him (his body lies along the way he falls; in the physics a body is no wall)
		vec3_t middle = { 0 }, off = { 0 };
#ifndef SP_GAME
		float across = 0.0f;
#endif
		G_ThingMiddle(ent, middle);
		VectorSet(off, -dir[1], dir[0], 0.0f);
		if ((middle[0] - other->SHR_currentOrigin[0]) * off[0] + (middle[1] - other->SHR_currentOrigin[1]) * off[1] < 0.0f)
		{
			VectorScale(off, -1.0f, off);
		}
#ifdef SP_GAME
		const float across = DotProduct(vel, off);
#else
		across = DotProduct(vel, off);
#endif
		if (across < THING_SLIDE_OFF_SPEED)
		{
			VectorMA(vel, THING_SLIDE_OFF_SPEED - across, off, vel);
		}
		MDP_Wake(ent->s.number);
	}
	if (!resting || on_head)
	{
		MDP_SetVelocity(ent->s.number, vel);
	}
	G_RagFallStart(other);
	return qtrue;
}

#ifdef SP_GAME
extern qboolean PM_InKnockDown(const playerState_t* ps);

// A heavy thing that lies on one's head knocks him down too (DH 2026-12-11: a crate put down on an NPC's head - "wenn ich
// eine Kiste auf einen NPC lege sollte dieser geragdollt werden" - lay on it and he stood on: put down gently, it came down
// on him too slowly for Jolt_KnockDown, and resting there it hit him no more). Not one a hand holds: the hand bears it.
static void Jolt_Loads()
{
	for (int n = 0; n < globals.num_entities && n < ENTITYNUM_WORLD; n++)
	{
		gentity_t* e = &g_entities[n];
		if (!e->inuse || !e->client || e->health <= 0)
		{
			continue;
		}
		if (PM_InKnockDown(&e->client->ps))
		{
			continue;
		}
		const float top = e->currentOrigin[2] + e->maxs[2];
		vec3_t low = {}, high = {};
#else
// A heavy thing that lies on one's head knocks him down too (DH 2026-12-11: a crate put down on an NPC's head - "wenn ich
// eine Kiste auf einen NPC lege sollte dieser geragdollt werden" - lay on it and he stood on: put down gently, it came down
// on him too slowly for Jolt_KnockDown, and resting there it hit him no more). Not one a hand holds: the hand bears it.
// (As single player g_things.cpp.)
static void Jolt_Loads(void)
{
	int n = 0, k = 0, num = 0;
	int list[8];
	for (n = 0; n < level.num_entities && n < ENTITYNUM_WORLD; n++)
	{
		gentity_t* e = &g_entities[n];
		float top = 0.0f;
		vec3_t low = { 0 }, high = { 0 };
		if (!e->inuse || !e->client || e->health <= 0 || e->client->sess.sessionTeam == TEAM_SPECTATOR
			|| PM_InKnockDown(&e->client->ps))
		{
			continue;
		}
		top = e->r.currentOrigin[2] + e->r.maxs[2];
#endif
		VectorSet(low, e->SHR_currentOrigin[0] + e->SHR_mins[0], e->SHR_currentOrigin[1] + e->SHR_mins[1], top - 2.0f);
		VectorSet(high, e->SHR_currentOrigin[0] + e->SHR_maxs[0], e->SHR_currentOrigin[1] + e->SHR_maxs[1], top + 4.0f);
#ifdef SP_GAME
		gentity_t* list[8];
		const int num = gi.EntitiesInBox(low, high, list, 8);
		for (int k = 0; k < num; k++)
		{
			gentity_t* thing = list[k];
			if (!thing || thing == e || s_jolt[thing->s.number].kind != JOLT_THING)
			{
				continue;
			}
			const thing_t* t = Thing_Get(thing);
			const float bottom = thing->currentOrigin[2] + thing->mins[2];
#else
		num = trap->EntitiesInBox(low, high, list, 8);
		for (k = 0; k < num; k++)
		{
			const gentity_t* thing = &g_entities[list[k]];
			const thing_t* t = NULL;
			float bottom = 0.0f;
			const vec3_t down = { 0.0f, 0.0f, -1.0f };
			if (thing == e || s_jolt[thing->s.number].kind != JOLT_THING)
			{
				continue;
			}
			t = Thing_Get(thing);
			bottom = thing->r.currentOrigin[2] + thing->r.mins[2];
#endif
			if (!t || t->holder != ENTITYNUM_NONE || bottom < top - 6.0f || bottom > top + 3.0f)
			{
				continue; // (held, or not on his head: beside him, above it)
			}
			if (t->vel[2] < -THING_LOAD_FALL)
			{
				// still coming down: it meets him in the step (Jolt_Knocked, Jolt_KnockDown) with its speed. (Taken as lying on
				// his head a frame early, 3 units over it, he fell as from a crate at rest, and it came down at 245 units / s
				// on his ragdoll standing upright - stopped dead on its head, jp_bury5n.)
				continue; // (still coming down: it meets him in the step, Jolt_Hit, with its speed - as single player)
			}
#ifdef SP_GAME
			const vec3_t down = { 0.0f, 0.0f, -1.0f };
#endif
			if (Jolt_KnockDown(thing, t, e, 0.0f, down, qtrue))
			{
				break;
			}
		}
	}
}

// One knocked down by a thing gets up (G_RagFallFrame, g_main.cpp): a thing that lies where he will stand - the crate that
// fell on him, now on the floor by him - he shoves away as he rises (pmove does not get one up into something solid: he
// would lie under it for good). 'at': where he will stand. qtrue: no thing is in his way. Not one a hand holds.
qboolean G_ThingsShoveFrom(const gentity_t* who, const vec3_t at, const vec3_t mins, const vec3_t maxs)
{
#ifdef SP_GAME
	if (!Jolt_On() || !who)
	{
		return qtrue;
	}
	// (as pmove looks whether he can stand up: his standing box there - a thing that lies turned is traced so too)
	trace_t tr = {};
	gi.trace(&tr, at, mins, maxs, at, who->s.number, who->clipmask ? who->clipmask : MASK_NPCSOLID,
		static_cast<EG2_Collision>(0), 0);
#else
	trace_t tr;
	gentity_t* thing = NULL;
	thing_t* t = NULL;
	vec3_t middle = { 0 }, away = { 0 };
	if (!Jolt_On() || !who)
	{
		return qtrue;
	}
	// (as pmove looks whether he can stand up: his standing box where he will stand - a thing that lies turned is traced so
	// too)
	memset(&tr, 0, sizeof tr);
	trap->Trace(&tr, at, mins, maxs, at, who->s.number, who->clipmask ? who->clipmask : MASK_PLAYERSOLID, qfalse, 0, 0);
#endif
	if (!tr.startsolid && !tr.allsolid)
	{
		return qtrue;
	}
	if (tr.entityNum < 0 || tr.entityNum >= ENTITYNUM_WORLD || s_jolt[tr.entityNum].kind != JOLT_THING)
	{
		return qtrue; // (the map, or no thing: not his to shove - pmove gets him up when it can)
	}
#ifdef SP_GAME
	gentity_t* thing = &g_entities[tr.entityNum];
	thing_t* t = Thing_Get(thing);
#else
	thing = &g_entities[tr.entityNum];
	t = Thing_Get(thing);
#endif
	if (!t || t->holder != ENTITYNUM_NONE)
	{
		return qtrue;
	}
#ifdef SP_GAME
	vec3_t middle = {}, away = {};
#endif
	G_ThingMiddle(thing, middle);
	VectorSet(away, middle[0] - at[0], middle[1] - at[1], 0.0f);
	if (VectorNormalize(away) < 0.1f)
	{
#ifdef SP_GAME
		const vec3_t yaw = { 0.0f, who->client ? who->client->ps.viewangles[YAW] : who->currentAngles[YAW], 0.0f };
#else
		vec3_t yaw = { 0 };
		yaw[YAW] = who->client ? who->client->ps.viewangles[YAW] : who->r.currentAngles[YAW];
#endif
		AngleVectors(yaw, away, NULL, NULL);
	}
	VectorScale(away, THING_SHOVE_SPEED, t->vel);
	t->vel[2] = THING_SHOVE_SPEED * 0.5f;
	MDP_SetVelocity(thing->s.number, t->vel);
	MDP_Wake(thing->s.number);
#ifdef SP_GAME
	VectorCopy(t->vel, thing->s.pos.trDelta);
	return qfalse;
}

extern qboolean G_JoltRagUnder(const gentity_t* ent, const vec3_t centre, const vec3_t half, const vec3_t angles);

// Does a heavy thing (THING_PIN_MASS) lie on one knocked down, on his ragdoll's trunk or legs (G_RagFallFrame, g_main.cpp)?
// He stays down till it is gone (DH 2026-12-12: "Soll ein Gegner unter einer schweren Kiste liegen bleiben, bis sie weg
// ist?" - yes). Not one a hand holds over him.
qboolean G_ThingsPinning(const gentity_t* who)
{
	if (!Jolt_On() || !who)
	{
		return qfalse;
	}
	for (int n = 0; n < globals.num_entities && n < ENTITYNUM_WORLD; n++)
	{
#else
	return qfalse;
}

// Does a heavy thing (THING_PIN_MASS) lie where one knocked down lies - in his standing box where he is (G_RagFallFrame,
// g_combat.c)? He stays down till it is gone (DH 2026-12-12: "Soll ein Gegner unter einer schweren Kiste liegen bleiben,
// bis sie weg ist?" - yes). Single player looks whether it lies on his ragdoll's trunk or legs; here the ragdoll is the
// clients', the server sees only where he lies. Not one a hand holds; a lighter one he shoves off (G_ThingsShoveFrom).
qboolean G_ThingsPinning(const gentity_t* who, const vec3_t mins, const vec3_t maxs)
{
	trace_t tr;
	const gentity_t* thing = NULL;
	const thing_t* t = NULL;
	int n = 0;
	if (!Jolt_On() || !who)
	{
		return qfalse;
	}
	if (G_JoltRagged(who))
	{
		// his ragdoll is the server's (g_ragphys.c): on its trunk or its legs, as single player - not only on an arm, his
		// head, a foot
		for (n = 0; n < level.num_entities && n < ENTITYNUM_WORLD; n++)
		{
			vec3_t centre = { 0 }, half = { 0 }, angles = { 0 };
#endif
		if (s_jolt[n].kind != JOLT_THING || n == who->s.number)
		{
			continue;
		}
#ifdef SP_GAME
		gentity_t* thing = &g_entities[n];
		const thing_t* t = thing->inuse ? Thing_Get(thing) : nullptr;
#else
			thing = &g_entities[n];
			t = thing->inuse ? Thing_Get(thing) : NULL;
#endif
		if (!t || t->holder != ENTITYNUM_NONE || MDP_Mass(n) < THING_PIN_MASS)
		{
			continue;
		}
#ifdef SP_GAME
		vec3_t centre = {}, half = {}, angles = {};
#endif
		MDP_GetCentre(n, centre);
		if (DistanceSquared(centre, who->SHR_currentOrigin) > 128.0f * 128.0f || !MDP_GetBox(n, half, angles))
		{
			continue;
		}
		if (G_JoltRagUnder(who, centre, half, angles))
		{
			return qtrue;
		}
	}
	return qfalse;
}
#ifndef SP_GAME
	memset(&tr, 0, sizeof tr);
	trap->Trace(&tr, who->r.currentOrigin, mins, maxs, who->r.currentOrigin, who->s.number,
		who->clipmask ? who->clipmask : MASK_PLAYERSOLID, qfalse, 0, 0);
	if ((!tr.startsolid && !tr.allsolid) || tr.entityNum < 0 || tr.entityNum >= ENTITYNUM_WORLD
		|| s_jolt[tr.entityNum].kind != JOLT_THING)
	{
		return qfalse;
	}
	thing = &g_entities[tr.entityNum];
	t = Thing_Get(thing);
	return t && t->holder == ENTITYNUM_NONE && MDP_Mass(tr.entityNum) >= THING_PIN_MASS ? qtrue : qfalse;
}
#endif

// a hit the physics found: the knock, and what it does to the one it hits (as DoImpact always did: only the one that came
// at the other hurts - 'impact' -, and the map is hurt by nobody nor hurts)
static void Jolt_Hit(const int me, const int other_number, const float speed, const vec3_t point, const vec3_t normal_to_other,
	const qboolean impact)
{
#ifndef SP_GAME
	gentity_t* ent = NULL;
	gentity_t* other = NULL;
	thing_t* t = NULL;
	trace_t tr;
#endif
	if (me < 0 || me >= ENTITYNUM_WORLD || s_jolt[me].kind != JOLT_THING)
	{
		return;
	}
#ifdef SP_GAME
	gentity_t* ent = &g_entities[me];
	thing_t* t = Thing_Get(ent);
#else
	ent = &g_entities[me];
	t = Thing_Get(ent);
#endif
	if (!t)
	{
		return;
	}
	Thing_HitSound(ent, t, speed);
#ifdef SP_GAME
	gentity_t* other = other_number == MDP_WORLD ? &g_entities[ENTITYNUM_WORLD]
		: other_number >= 0 && other_number < ENTITYNUM_WORLD ? &g_entities[other_number] : nullptr;
#else
	other = other_number == MDP_WORLD ? &g_entities[ENTITYNUM_WORLD]
		: other_number >= 0 && other_number < ENTITYNUM_WORLD ? &g_entities[other_number] : NULL;
#endif
	if (!other || !other->inuse && other->s.number != ENTITYNUM_WORLD)
	{
		return;
	}
	if (s_jolt[other->s.number].kind != JOLT_THING && other->s.number != ENTITYNUM_WORLD && speed >= 30.0f
		&& G_ThingKind(other) == THING_PROP)
	{
		G_ThingClaim(other); // (a crate the map put down, hit: from now on it is a body too)
	}
	if (other->client && impact)
	{
#ifdef SP_GAME
		Jolt_KnockDown(ent, t, other, speed, normal_to_other); // (held too: put down on his head, swung into him)
	}
	if (t->holder != ENTITYNUM_NONE)
	{
		return;
	}
	trace_t tr = {};
#else
		Jolt_KnockDown(ent, t, other, speed, normal_to_other, qfalse); // (held too: put down on his head, swung into him)
	}
	if (t->holder != ENTITYNUM_NONE)
	{
		return;
	}
	memset(&tr, 0, sizeof tr);
#endif
	tr.entityNum = other->s.number;
	tr.fraction = 0.0f;
	VectorCopy(point, tr.endpos);
	VectorScale(normal_to_other, -1.0f, tr.plane.normal);
	// (a ragdoll of the physics world, g_ragphys.cpp, is no wall to be hurt or broken on: the crate meets its limbs and
	// pushes them - a blow's knockback on top would throw the whole body a second time)
	if (impact && other->s.number != ENTITYNUM_WORLD && (other->takedamage && speed >= 150.0f || speed >= 400.0f)
		&& !G_JoltRagged(other))
	{
		vec3_t kept = { 0 };
		VectorCopy(ent->s.pos.trDelta, kept); // (a push this frame is still to come in Jolt_Run)
		VectorScale(normal_to_other, speed, ent->s.pos.trDelta); // (DoImpact reads the speed here)
#ifdef SP_GAME
		DoImpact(ent, other, speed >= 400.0f ? qtrue : qfalse, &tr);
#else
		DoImpact(ent, other, speed >= 400.0f ? qtrue : qfalse);
#endif
		if (!ent->inuse || G_ThingKind(ent) == THING_NONE)
		{
			return; // it broke (its body goes in the next frame)
		}
		VectorCopy(kept, ent->s.pos.trDelta);
	}
#ifdef SP_GAME
	if (ent->e_TouchFunc != touchF_NULL && other->s.number != ENTITYNUM_WORLD)
	{
		GEntity_TouchFunc(ent, other, &tr);
#else
	if (ent->touch && other->s.number != ENTITYNUM_WORLD)
	{
		ent->touch(ent, other, &tr);
#endif
	}
}

// One getting up whom a thing knocks (Jolt_KnockAsRag) goes down again as one who stands would: his getup gives way to a
// knockdown - G_Knockdown gives none to one in a getup (he is down already to it) - backwards hit from the front, forwards
// from behind, as G_Knockdown's; then he falls as a ragdoll (G_RagFallStart).
static void Jolt_BreakGetUp(gentity_t* other, const vec3_t dir)
{
#ifdef SP_GAME
	if (!other->client || !PM_InGetUp(&other->client->ps))
	{
		return;
	}
	vec3_t facing = {};
	const vec3_t yaw = { 0.0f, other->client->ps.viewangles[YAW], 0.0f };
#else
	vec3_t facing, yaw;
	if (!other->client || !other->NPC || !PM_InGetUp(&other->client->ps))
	{
		return;
	}
	VectorSet(yaw, 0.0f, other->client->ps.viewangles[YAW], 0.0f);
#endif
	AngleVectors(yaw, facing, NULL, NULL);
	NPC_SetAnim(other, SETANIM_BOTH, DotProduct(facing, dir) > 0.2f ? BOTH_KNOCKDOWN3 : BOTH_KNOCKDOWN1,
		SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
}

#ifdef SP_GAME
// A knock the physics told (MDP_Knocks, Jolt_KnockAsRag): the thing went on into him. He falls - a ragdoll now, whose limbs
// it meets in the next step with all its speed - and the blow hurts him as a hit of it did (Jolt_Hit). Where he stands it
// (a Jedi's flip), it meets him as an obstacle from the next step on - a step further in him, the physics pushes them apart.
static void Jolt_Knocked(const mdPhysKnock_t& k)
{
	if (k.ent <= 0 || k.ent >= ENTITYNUM_WORLD || k.by <= 0 || k.by >= ENTITYNUM_WORLD)
	{
		return;
	}
	gentity_t* other = &g_entities[k.ent];
	gentity_t* ent = &g_entities[k.by];
	thing_t* t = ent->inuse && s_jolt[k.by].kind == JOLT_THING ? Thing_Get(ent) : nullptr;
#else
// A knock the physics told (MDP_Knocks, Jolt_KnockAsRag): the thing went on into him. He falls - a ragdoll now, whose limbs
// it meets in the next step with all its speed - and the blow hurts him as a hit of it did (Jolt_Hit). Where he stands it
// (a Jedi's flip), it meets him as an obstacle from the next step on. (As single player g_things.cpp.)
static void Jolt_Knocked(const mdPhysKnock_t* k)
{
	gentity_t* other = NULL;
	gentity_t* ent = NULL;
	thing_t* t = NULL;
	qboolean from_above = qfalse;
	vec3_t dir = { 0 }, along = { 0 }, came = { 0 }, his_was = { 0 }, blow = { 0 }, vel = { 0 };
	float into = 0.0f, mass = 0.0f, given = 0.0f;
	if (k->ent < MAX_CLIENTS || k->ent >= ENTITYNUM_WORLD || k->by <= 0 || k->by >= ENTITYNUM_WORLD)
	{
		return;
	}
	other = &g_entities[k->ent];
	ent = &g_entities[k->by];
	t = ent->inuse && s_jolt[k->by].kind == JOLT_THING ? Thing_Get(ent) : NULL;
#endif
	if (!t || !Jolt_KnockAsRag(other) || other->s.number == t->holder
		|| other->s.number == ent->forcePuller && level.time < t->thrownTime)
	{
#ifdef SP_GAME
		s_knockOff[k.ent] = level.time + THING_KNOCK_OFF_TIME;
		return;
	}
	vec3_t dir = { k.dir[0], k.dir[1], 0.0f };
	if (VectorNormalize(dir) < 0.1f)
	{
		// straight down on him: he falls on his back
		const vec3_t yaw = { 0.0f, other->client->ps.viewangles[YAW], 0.0f };
#else
		s_knockOff[k->ent] = level.time + THING_KNOCK_OFF_TIME;
		return;
	}
	VectorSet(dir, k->dir[0], k->dir[1], 0.0f);
	if (VectorNormalize(dir) < 0.1f)
	{
		// straight down on him: he falls on his back
		vec3_t yaw = { 0 };
		yaw[YAW] = other->client->ps.viewangles[YAW];
#endif
		AngleVectors(yaw, dir, NULL, NULL);
		VectorScale(dir, -1.0f, dir);
	}
#ifdef SP_GAME
	// what they give each other goes along the way his body faces it there: across, a body upright (its front, its back,
	// its side) - from above, down. (Along the line from its middle to his, a crate at his chest - higher than his middle -
	// was thrown up off him as off a ramp, flew on over him and came down beyond his head: jp_bury4n, 92 units / s up.)
	const qboolean from_above = k.dir[2] < -THING_FROM_ABOVE ? qtrue : qfalse;
	vec3_t along = { 0.0f, 0.0f, -1.0f };
	if (!from_above)
	{
		VectorCopy(dir, along);
	}
	const vec3_t came = { k.vel[0], k.vel[1], k.vel[2] };
	float into = DotProduct(came, along);
	into = into > 0.0f ? into : 0.0f;
	const float mass = MDP_Mass(ent->s.number);
	const float given = mass * into / (mass + THING_STAND_WEIGHT);
#else
	// what they give each other goes along the way his body faces it there: across, a body upright - from above, down
	// (along the line from its middle to his, a crate at his chest was thrown up off him as off a ramp)
	from_above = k->dir[2] < -THING_FROM_ABOVE ? qtrue : qfalse;
	VectorSet(along, 0.0f, 0.0f, -1.0f);
	if (!from_above)
	{
		VectorCopy(dir, along);
	}
	VectorCopy(k->vel, came);
	into = DotProduct(came, along);
	into = into > 0.0f ? into : 0.0f;
	mass = MDP_Mass(ent->s.number);
	given = mass * into / (mass + THING_STAND_WEIGHT);
#endif
	Jolt_BreakGetUp(other, dir);
	G_Knockdown(other, Thing_Blamed(ent, t, other), dir, given * 2.0f < 120.0f ? 120.0f : given * 2.0f, qtrue);
	if (!PM_InKnockDown(&other->client->ps))
	{
#ifdef SP_GAME
		s_knockOff[k.ent] = level.time + THING_KNOCK_OFF_TIME; // (he stood it)
		return;
	}
	Thing_HitSound(ent, t, k.speed);
	// They go on together - a blow that does not bounce, as a body is no wall: he takes of it what a body of a person's
	// weight would ('given', the speed both have after it), the thing goes on into him with as much, and presses on him as
	// he goes over, and comes down on him. (Left to the physics, it met his limbs one by one - each light beside it -, threw
	// them off far faster than it went on, and came down short of him: jp_bury3, he lay 70 units beyond it.) Come down on
	// him from above, his body goes down under it, and a little back as his legs fold (THING_FOLD): he collapses where he
	// stood, the thing on him.
	vec3_t his_was = {};
#else
		s_knockOff[k->ent] = level.time + THING_KNOCK_OFF_TIME; // (he stood it)
		return;
	}
	Thing_HitSound(ent, t, k->speed);
#endif
	// They go on together - a blow that does not bounce, as a body is no wall: he takes of it what a body of a person's weight
	// would ('given'), the thing goes on into him with as much and comes down on him. Come down on him from above, his body
	// goes down under it, and a little back as his legs fold (THING_FOLD).
	VectorCopy(other->client->ps.velocity, his_was);
#ifdef SP_GAME
	vec3_t blow = {};
#endif
	VectorScale(along, given, blow);
	if (from_above)
	{
		VectorMA(blow, given * THING_FOLD, dir, blow);
	}
	VectorAdd(his_was, blow, other->client->ps.velocity); // (G_JoltRag gives his parts this, most to his chest)
#ifdef SP_GAME
	vec3_t vel = {};
#endif
	VectorMA(came, given - into, along, vel);
	MDP_SetVelocity(ent->s.number, vel);
	MDP_Wake(ent->s.number);
#ifdef SP_GAME
	if (!G_RagFallStart(other) || !Jolt_RagNow(other))
	{
#else
	if (!Jolt_RagNow(other))
	{
#endif
		// (no ragdoll of the physics for him after all: as Jolt_KnockDown - pushed along the floor)
		VectorMA(his_was, given > THING_PUSH_SPEED ? THING_PUSH_SPEED : given, dir, other->client->ps.velocity);
		return;
	}
	G_JoltRagStruck(other);
	// the blow hurts him as a hit of the thing did (Jolt_Hit); his throw is the physics' - the knockback is left out
#ifdef SP_GAME
	if (other->takedamage && k.speed >= 150.0f || k.speed >= 400.0f)
	{
		trace_t tr = {};
		tr.entityNum = other->s.number;
		tr.fraction = 0.0f;
		VectorCopy(other->currentOrigin, tr.endpos);
		VectorScale(k.dir, -1.0f, tr.plane.normal);
#else
	if (other->takedamage && k->speed >= 150.0f || k->speed >= 400.0f)
	{
#endif
		vec3_t kept = { 0 }, his = { 0 };
		VectorCopy(ent->s.pos.trDelta, kept);
		VectorCopy(other->client->ps.velocity, his);
#ifdef SP_GAME
		VectorScale(k.dir, k.speed, ent->s.pos.trDelta); // (DoImpact reads the speed here)
		DoImpact(ent, other, k.speed >= 400.0f ? qtrue : qfalse, &tr);
#else
		VectorScale(k->dir, k->speed, ent->s.pos.trDelta); // (DoImpact reads the speed here)
		DoImpact(ent, other, k->speed >= 400.0f ? qtrue : qfalse);
#endif
		if (other->client)
		{
			VectorCopy(his, other->client->ps.velocity);
		}
		if (ent->inuse && G_ThingKind(ent) != THING_NONE)
		{
			VectorCopy(kept, ent->s.pos.trDelta);
		}
	}
}

// Who stands on a thing presses it down with his weight, where his feet are on it: a crate stood on at its overhang tips
// over. (His body in the physics is moved by the game, it has no weight of its own there - DH 2026-12-10: "sollten die
// kisten nicht umfallen weil ich gewicht habe und drauf stehe".)
// Who stands on a thing presses it down with his weight, where his feet are on it: a crate stood on at its overhang tips
// over. (His body in the physics is moved by the game, it has no weight of its own there - DH 2026-12-10.)
static void Jolt_Weights(const float frame)
{
#ifdef SP_GAME
	if (frame <= 0.0f)
	{
		return;
	}
	for (int n = 0; n < globals.num_entities && n < ENTITYNUM_WORLD; n++)
	{
		const gentity_t* e = &g_entities[n];
#else
	int n = 0, i = 0;
	if (frame <= 0.0f)
	{
		return;
	}
	for (n = 0; n < level.num_entities && n < ENTITYNUM_WORLD; n++)
	{
		const gentity_t* e = &g_entities[n];
		const gentity_t* thing = NULL;
		const thing_t* t = NULL;
		vec3_t point = { 0 }, down = { 0 };
		int under = 0;
		float mass = 0.0f;
		joltMirror_t* m = NULL;
		qboolean wake = qfalse;
#endif
		if (!e->inuse || !e->client || e->health <= 0)
		{
			continue;
		}
#ifdef SP_GAME
		const int under = e->client->ps.groundEntityNum;
#else
		under = e->client->ps.groundEntityNum;
#endif
		if (under < 0 || under >= ENTITYNUM_WORLD || s_jolt[under].kind != JOLT_THING)
		{
			continue;
		}
#ifdef SP_GAME
		const gentity_t* thing = &g_entities[under];
		const thing_t* t = Thing_Get(thing);
#else
		thing = &g_entities[under];
		t = Thing_Get(thing);
#endif
		if (!t || t->holder != ENTITYNUM_NONE)
		{
			continue;
		}
		// the middle of where his feet overlap its top
#ifdef SP_GAME
		vec3_t point = {};
		for (int i = 0; i < 2; i++)
		{
#else
		for (i = 0; i < 2; i++)
		{
#endif
			const float low = e->SHR_currentOrigin[i] + e->SHR_mins[i], high = e->SHR_currentOrigin[i] + e->SHR_maxs[i];
			const float its_low = thing->SHR_currentOrigin[i] + thing->SHR_mins[i], its_high = thing->SHR_currentOrigin[i] + thing->SHR_maxs[i];
			const float a = low > its_low ? low : its_low, b = high < its_high ? high : its_high;
			point[i] = a < b ? 0.5f * (a + b) : 0.5f * (its_low + its_high);
		}
		point[2] = e->SHR_currentOrigin[2] + e->SHR_mins[2];
#ifdef SP_GAME
		if (MDP_Mass(under) <= 0.0f)
		{
			continue;
		}
		// as a steady weight through the frame's steps, as its own: given as one blow a frame (1.7 m/s down for a crate of 48
		// kg, 20 times a second) it bounced off the floor at every blow, rocked by a degree and walked away from under him at
		// 2 - 4 units / s (DH 2026-12-11: "auf der Kiste rutsche ich auch langsam wenn ich stehe", "die kiste shaked"). It
		// wakes the crate when he steps on or moves on it; one that came to rest under him rests.
		joltMirror_t* m = &s_jolt[under];
		const qboolean wake = m->pressTime < level.previousTime || DistanceSquared(point, m->pressAt) > 1.0f ? qtrue : qfalse;
#else
		mass = MDP_Mass(under);
		if (mass <= 0.0f)
		{
			continue;
		}
		// as a steady weight through the frame's steps, as its own: given as one blow a frame (1.7 m/s down for a crate of 48
		// kg, 20 times a second) it bounced off the floor at every blow, rocked by a degree and walked away from under him at
		// 2 - 4 units / s (DH 2026-12-11: "auf der Kiste rutsche ich auch langsam wenn ich stehe", "die kiste shaked"). It
		// wakes the crate when he steps on or moves on it; one that came to rest under him rests.
		m = &s_jolt[under];
		wake = m->pressTime < level.previousTime || DistanceSquared(point, m->pressAt) > 1.0f ? qtrue : qfalse;
#endif
		VectorCopy(point, m->pressAt);
		m->pressTime = level.time;
#ifdef SP_GAME
		const vec3_t weight = { 0.0f, 0.0f, -THING_STAND_WEIGHT * g_gravity->value };
		MDP_Press(under, weight, point, wake);
	}
}

// Who walks into a thing pushes it, as a person can: with at most THING_PUSH_GRIP times his weight, at his hips, and no faster
// than he walks. (The game stops him at the thing's box and his body in the physics never touches it: he stood at a crate as
// at a wall - DH 2026-12-11, "physikalisch korrekt".) Players only: an NPC on his way does not shove the map's crates about.
// A crate the map put down becomes a body when he leans on it.
static void Jolt_Pushes(const float frame)
{
	if (frame <= 0.0f)
	{
		return;
	}
	for (int n = 0; n < MAX_CLIENTS && n < globals.num_entities; n++)
	{
		const gentity_t* e = &g_entities[n];
#else
		down[2] = -THING_STAND_WEIGHT * g_gravity.value;
		MDP_Press(under, down, point, wake);
	}
}

// Who walks into a thing pushes it, as a person can: with at most THING_PUSH_GRIP times his weight, at his hips, and no faster
// than he walks. (The game stops him at the thing's box and his body in the physics never touches it: he stood at a crate as
// at a wall - DH 2026-12-11.) Players and bots only: an NPC on his way does not shove the map's crates about. A crate the map
// put down becomes a body when he leans on it.
static void Thing_StaticsPush(const vec3_t low, const vec3_t high, const vec3_t wish, const float reach);
static void Jolt_Pushes(const float frame)
{
	int n = 0;
	if (frame <= 0.0f)
	{
		return;
	}
	for (n = 0; n < MAX_CLIENTS && n < level.num_entities; n++)
	{
		const gentity_t* e = &g_entities[n];
		const usercmd_t* cmd = NULL;
		vec3_t wish = { 0 }, low = { 0 }, high = { 0 }, near_low = { 0 }, near_high = { 0 };
		float yaw = 0.0f, keys = 0.0f, speed = 0.0f, reach = 0.0f;
		int list[16] = { 0 };
		int num = 0, k = 0, i = 0;
#endif
		if (!e->inuse || !e->client || e->health <= 0 || e->client->ps.groundEntityNum == ENTITYNUM_NONE)
		{
			continue;
		}
#ifdef SP_GAME
		const usercmd_t* cmd = &e->client->usercmd;
#else
		cmd = &e->client->pers.cmd;
#endif
		if (!cmd->forwardmove && !cmd->rightmove)
		{
			continue;
		}
		// where he wants to go, and how fast
#ifdef SP_GAME
		const float yaw = DEG2RAD(e->client->ps.viewangles[YAW]);
		vec3_t wish = { cosf(yaw) * cmd->forwardmove + sinf(yaw) * cmd->rightmove, sinf(yaw) * cmd->forwardmove - cosf(yaw) * cmd->rightmove,
			0.0f };
		const float keys = VectorNormalize(wish);
		const float speed = e->client->ps.speed * (keys < 127.0f ? keys / 127.0f : 1.0f);
		const float reach = 2.0f + speed * frame; // (it went on by a frame since the game stopped him at it)
		vec3_t low = {}, high = {}, near_low = {}, near_high = {};
#else
		yaw = DEG2RAD(e->client->ps.viewangles[YAW]);
		wish[0] = cosf(yaw) * cmd->forwardmove + sinf(yaw) * cmd->rightmove;
		wish[1] = sinf(yaw) * cmd->forwardmove - cosf(yaw) * cmd->rightmove;
		keys = VectorNormalize(wish);
		speed = e->client->ps.speed * (keys < 127.0f ? keys / 127.0f : 1.0f);
		reach = 2.0f + speed * frame; // (it went on by a frame since the game stopped him at it)
#endif
		VectorAdd(e->SHR_currentOrigin, e->SHR_mins, low);
		VectorAdd(e->SHR_currentOrigin, e->SHR_maxs, high);
		VectorCopy(low, near_low);
		VectorCopy(high, near_high);
#ifdef SP_GAME
		for (int i = 0; i < 2; i++)
		{
#else
		for (i = 0; i < 2; i++)
		{
#endif
			near_low[i] -= reach;
			near_high[i] += reach;
		}
#ifdef SP_GAME
		gentity_t* list[16];
		const int num = gi.EntitiesInBox(near_low, near_high, list, 16);
		for (int k = 0; k < num; k++)
		{
			gentity_t* thing = list[k];
			if (!thing || thing == e || thing->s.number == e->client->ps.groundEntityNum)
			{
				continue;
			}
			const thingKind_t kind = G_ThingKind(thing);
#else
		Thing_StaticsPush(low, high, wish, reach);
		num = trap->EntitiesInBox(near_low, near_high, list, 16);
		for (k = 0; k < num; k++)
		{
			gentity_t* thing = &g_entities[list[k]];
			const thing_t* t = NULL;
			thingKind_t kind = THING_NONE;
			vec3_t its_low = { 0 }, its_high = { 0 }, at = { 0 }, vel = { 0 }, kick = { 0 }, point = { 0 };
			int axis = -1, j = 0;
			float side = 0.0f, mass = 0.0f, want = 0.0f, most = 0.0f;
			if (thing == e || thing->s.number == e->client->ps.groundEntityNum)
			{
				continue;
			}
			kind = G_ThingKind(thing);
#endif
			if (kind != THING_OBJECT && kind != THING_PROP)
			{
				continue;
			}
#ifdef SP_GAME
			vec3_t its_low = {}, its_high = {};
#endif
			VectorAdd(thing->SHR_currentOrigin, thing->SHR_mins, its_low);
			VectorAdd(thing->SHR_currentOrigin, thing->SHR_maxs, its_high);
			if (its_high[2] <= low[2] + STEPSIZE || its_low[2] >= high[2])
			{
				continue; // (so low he steps onto it, or above his head)
			}
			// the side of it he is at: close to it that way, beside it the other way
#ifdef SP_GAME
			int axis = -1;
			float side = 0.0f;
			for (int i = 0; i < 2; i++)
			{
				const int j = 1 - i;
#else
			for (i = 0; i < 2; i++)
			{
				j = 1 - i;
#endif
				if (low[j] >= its_high[j] || high[j] <= its_low[j])
				{
					continue;
				}
				if (its_low[i] - high[i] > -1.0f && its_low[i] - high[i] < reach)
				{
					axis = i;
					side = 1.0f;
				}
				else if (low[i] - its_high[i] > -1.0f && low[i] - its_high[i] < reach)
				{
					axis = i;
					side = -1.0f;
				}
			}
			if (axis < 0 || wish[axis] * side < 0.3f)
			{
				continue; // (not at a side of it, or he goes along it or away)
			}
			if (s_jolt[thing->s.number].kind != JOLT_THING)
			{
				G_ThingClaim(thing); // (a body from the next frame)
				continue;
			}
#ifdef SP_GAME
			const thing_t* t = Thing_Get(thing);
			const float mass = MDP_Mass(thing->s.number);
#else
			t = Thing_Get(thing);
			mass = MDP_Mass(thing->s.number);
#endif
			if (!t || t->holder != ENTITYNUM_NONE || mass <= 0.0f)
			{
				continue;
			}
#ifdef SP_GAME
			vec3_t at = {}, vel = {};
			MDP_Get(thing->s.number, at, nullptr, vel);
			const float want = (speed < THING_PUSH_WALK ? speed : THING_PUSH_WALK) * wish[axis] * side - vel[axis] * side;
#else
			MDP_Get(thing->s.number, at, NULL, vel);
			want = (speed < THING_PUSH_WALK ? speed : THING_PUSH_WALK) * wish[axis] * side - vel[axis] * side;
#endif
			if (want <= 0.0f)
			{
				continue; // (it goes as fast as he does)
			}
#ifdef SP_GAME
			const float most = THING_PUSH_GRIP * THING_STAND_WEIGHT * g_gravity->value * frame / mass;
			vec3_t kick = {}, point = {};
			kick[axis] = side * (want < most ? want : most);
			const int j = 1 - axis;
#else
			most = THING_PUSH_GRIP * THING_STAND_WEIGHT * g_gravity.value * frame / mass;
			kick[axis] = side * (want < most ? want : most);
			j = 1 - axis;
#endif
			point[axis] = side > 0.0f ? its_low[axis] : its_high[axis];
			point[j] = 0.5f * ((low[j] > its_low[j] ? low[j] : its_low[j]) + (high[j] < its_high[j] ? high[j] : its_high[j]));
			point[2] = e->SHR_currentOrigin[2] < its_low[2] + 1.0f ? its_low[2] + 1.0f
				: e->SHR_currentOrigin[2] > its_high[2] - 1.0f ? its_high[2] - 1.0f : e->SHR_currentOrigin[2];
			MDP_Kick(thing->s.number, kick, point);
		}
	}
}

#ifdef SP_GAME
// once a game frame, before the things are run: the world goes on by one frame
// ===========================================================================
// The map's own crates (DH 2026-12-12: "kann man die misc_model_static trotzdem so anheben lassen? ... das sie in unser
// system eingebaut werden"). What the map puts down as misc_model_static is no entity: the client draws it from a list of
// its own (cg_main.cpp, CG_DrawMiscEnts), and the map compiler gave it a clip brush of the world in its shape
// (textures/system/physics_clip - nearly every crate and barrel of the campaign has one: t1_sour 303 of 307). The crates
// and barrels of them (by their model's name, as g_thingProps 1) are noted here when the map spawns; the physics keeps
// their clip brushes apart from the world's body (MDP_MapApartPoints). Only when a grip or grasp is aimed at one, or a
// push or pull goes its way, it becomes an entity - a "misc_model_static" thing in the box of its brushes, taken as a
// misc_model_breakable prop is - and its clip brushes go (from the engine's collision and from the physics) and the client
// draws it no more; what the map stood on it, and those sharing its brushes, with it. (Not all at once: a map has hundreds,
// an entity each would fill the client's snapshots.)
// A loaded game: those entities are saved (classname misc_model_static, 'count' its number here); their brushes go again
// when the saved game is read (G_ThingsAfterLoad - the physics read the map in the frames before). A map started anew, or
// a game loaded, has every brush back first (CM_LoadMap).
// ===========================================================================
constexpr int MAX_MAP_STATICS = 1024;
constexpr int STATIC_MOST_BRUSHES = 8; // (its own at its point and the thin ones against it - handles, a lid: md_physics.cpp)
constexpr float STATIC_POINT_UP = 12.0f; // the point that finds its clip brush: this far over its origin (most stand on theirs)
constexpr int STATIC_MOST_PER_PUSH = 24; // a push into a room full of them takes so many at most
constexpr float STATIC_SIZE_SLACK = 0.5f; // (a brush of 96 measures 96.0001)

struct mapStatic_t
{
#else
// ===========================================================================
// The map's own crates (DH 2026-12-12: "kannst du map objekte einbauen?" - single player's is g_things.cpp, the same
// rules). What the map puts down as misc_model_static is no entity: every client draws it from a list of its own
// (cg_spawn.c, cgs.miscStaticModels) and the map compiler gave it a clip brush of the world in its shape
// (textures/system/physics_clip). The crates and barrels of them (by their model's name) are noted here when the map
// spawns, with their number in the clients' list (g_spawn.c counts them as the clients do); the physics keeps their clip
// brushes apart from the world's body (MDP_MapApartPoints). When a grip or grasp is aimed at one, or a push or pull goes
// its way, it becomes an entity - a "misc_model_static" thing in the box of its brushes - and its clip brushes go: from
// the server's collision, from the physics and, through CS_MAP_STATICS ("<number> <brush> ...;" each), from every
// client's collision and drawing (cg_mapstatics in cg_servercmds.c). What the map stood on it, and those sharing its
// brushes, go with it. The server's brushes come back when the game ends (G_ThingsShutdown: a map_restart keeps the
// collision map), the clients' when the string has them no more or their game ends.
// ===========================================================================
#define MAX_MAP_STATICS 1024
#define STATIC_MOST_BRUSHES 8 // (its own at its point and the thin ones against it - handles, a lid: md_physics.cpp; as
// many as the clients take, CG_STATIC_MOST_BRUSHES; its entry in CS_MAP_STATICS at most STATIC_ENTRY_MOST long)
#define STATIC_ENTRY_MOST 96
#define STATIC_POINT_UP 12.0f // the point that finds its clip brush: this far over its origin (most stand on theirs)
#define STATIC_MOST_PER_PUSH 24 // a push into a room full of them takes so many at most
#define STATIC_SIZE_SLACK 0.5f // (a brush of 96 measures 96.0001)
#define STATICS_CS_MOST 3800 // CS_MAP_STATICS no longer than this: what would make it longer stays as the map has it

typedef struct mapStatic_s
{
#endif
	char model[MAX_QPATH];
	vec3_t origin, angles, scale;
#ifdef SP_GAME
	int misc; // the client's number of it (CG_MiscEntHide)
#else
	int number; // its number in the clients' list of the map's misc_model_static
#endif
	qboolean apart; // its clip brushes were found and kept apart: it can become a thing
	qboolean shared; // another one has a brush of it (two crates in one brush): its box is cut to its model's
	qboolean woken; // a thing now (or gone)
	int brushes[STATIC_MOST_BRUSHES];
	int numBrushes;
	vec3_t mins, maxs; // the box round its brushes (in the world)
	int crate; // one of the map's big crates of brushes: its number there (md_brushcrates.h); -1: a model the map put down
#ifdef SP_GAME
};
#else
} mapStatic_t;
#endif
static mapStatic_t s_statics[MAX_MAP_STATICS];
static int s_numStatics = 0;

#ifdef SP_GAME
extern void CG_MiscEntHide(int index, qboolean hide); // cg_main.cpp
extern void CG_MiscEntHideFor(int index, int entnum);
extern qboolean CG_MiscEntBounds(int index, vec3_t mins, vec3_t maxs);
extern void CG_CrateHide(int crate); // cg_main.cpp: the map's big crates of brushes
extern void CG_CrateHideFor(int crate, int entnum);
extern qboolean CG_CrateReady(int crate);
extern void CG_CratesReset();
#else
static char s_staticsString[STATICS_CS_MOST + 64];
static char s_cratesString[STATICS_CS_MOST + 64]; // CS_MAP_CRATES
qboolean G_ThingCratesOn(void);

typedef struct md3Bounds_s
{
	char model[MAX_QPATH];
	qboolean known;
	vec3_t lo, hi;
} md3Bounds_t;
static md3Bounds_t s_md3Bounds[64];
static int s_numMd3Bounds = 0;

static void Thing_StaticsReset(void)
{
	s_numStatics = 0;
	s_numMd3Bounds = 0;
	s_staticsString[0] = '\0';
	trap->SetConfigstring(CS_MAP_STATICS, "");
	// (the clients read it before the world: on, they keep the crates' surfaces apart and make their models - cg_mapcrates.c)
	Q_strncpyz(s_cratesString, G_ThingCratesOn() ? "+" : "", sizeof s_cratesString);
	trap->SetConfigstring(CS_MAP_CRATES, s_cratesString);
}

// the game ends (G_ShutdownGame): the brushes taken out come back - a map_restart keeps the collision map
void G_ThingsShutdown(void)
{
	int i = 0, b = 0;
	for (i = 0; i < s_numStatics; i++)
	{
		for (b = 0; s_statics[i].woken && b < s_statics[i].numBrushes; b++)
		{
			if (trap->CM_BrushContents)
			{
				trap->CM_BrushContents(s_statics[i].brushes[b], -1);
			}
		}
	}
	s_numStatics = 0;
}
#endif

static qboolean Thing_StaticSmall(const vec3_t lo, const vec3_t hi)
{
#ifdef SP_GAME
	for (int k = 0; k < 3; k++)
	{
		if (hi[k] - lo[k] > g_thingMaxSize->value + STATIC_SIZE_SLACK)
		{
			return qfalse;
		}
	}
	return qtrue;
}

static void Thing_StaticsReset()
{
	s_numStatics = 0;
	CG_CratesReset();
}
#else
	int k = 0;
	for (k = 0; k < 3; k++)
	{
		if (hi[k] - lo[k] > g_thingMaxSize.value + STATIC_SIZE_SLACK)
		{
			return qfalse;
		}
	}
	return qtrue;
}
#endif

// by its model's name: a crate, a barrel, a chair... - and not part of the room the word list would take too (the rift's
// crystal pillars and lamps, tanks on a wall, a lamp, the seats bolted into a shuttle: all 34 maps' names, DH 2026-12-12)
static qboolean Thing_StaticName(const char* model)
{
	static const char* room[] = { "wall", "lamp", "pilar", "pillar", "floor", "shuttle", "bacta" };
#ifndef SP_GAME
	char name[MAX_QPATH];
	int i = 0;
#endif
	if (!Thing_PropName(model))
	{
		return qfalse;
	}
#ifdef SP_GAME
	char name[MAX_QPATH];
#endif
	Q_strncpyz(name, model, sizeof name);
	Q_strlwr(name);
#ifdef SP_GAME
	for (const char* word : room)
	{
		if (strstr(name, word))
		{
#else
	for (i = 0; i < (int)ARRAY_LEN(room); i++)
	{
		if (strstr(name, room[i]))
		{
#endif
			return qfalse;
		}
	}
	return qtrue;
}

// SP_misc_model_static: one more the map put down
void G_ThingStaticAdd(const gentity_t* ent, const vec3_t scale, const int misc)
{
#ifdef SP_GAME
	Thing_Cvars();
	if (!g_thingMapModels->integer || !g_thingProps->integer || misc < 0 || s_numStatics >= MAX_MAP_STATICS || !ent->model
		|| !Thing_StaticName(ent->model))
	{
		return;
	}
	mapStatic_t* st = &s_statics[s_numStatics++];
#else
	mapStatic_t* st = NULL;
	if (!g_thingMapModels.integer || !g_thingProps.integer || misc < 0 || s_numStatics >= MAX_MAP_STATICS || !ent->model
		|| !Thing_StaticName(ent->model))
	{
		return;
	}
	st = &s_statics[s_numStatics++];
#endif
	memset(st, 0, sizeof * st);
	Q_strncpyz(st->model, ent->model, sizeof st->model);
	VectorCopy(ent->s.origin, st->origin);
	VectorCopy(ent->s.angles, st->angles);
	VectorCopy(scale, st->scale);
#ifdef SP_GAME
	st->misc = misc;
#else
	st->number = misc;
#endif
	st->crate = -1;
}

// ===========================================================================
// The map's big crates of brushes (DH 2026-12-12: "dann lass uns den karten geometry bauen bitte. das auch bei uns die
// grossen kisten gehen / kann man was machen das die eine Unterseite haben? so das es nicht leer ist? und durchsichtig?").
// t1_sour's grey crates are no models: they are brushes of the world, drawn as its surfaces (md_brushcrates.h finds them,
// a box each with crate textures). They are noted here with the map's models, after them: the physics keeps each one's
// brush apart (by its number), and when one is taken it becomes an entity - a "misc_map_crate" thing with a model the
// client made of it, a closed box with its textures on all six sides (what the map compiler left of it has no side under
// it, nor against the next crate) -, its brush goes, and the client hides its surfaces of the world.
// ===========================================================================
// ===========================================================================
// The map's big crates of brushes (DH 2026-12-12: "dann lass uns den karten geometry bauen bitte. das auch bei uns die
// grossen kisten gehen / kann man was machen das die eine Unterseite haben? so das es nicht leer ist? und durchsichtig?";
// single player's is g_things.cpp, the same rules). t1_sour's grey crates are no models: they are brushes of the world,
// drawn as its surfaces (md_brushcrates.h finds them, a box each with crate textures). They are noted here with the map's
// models, after them: the physics keeps each one's brush apart (by its number), and when one is taken it becomes an entity
// - a "misc_map_crate" thing with a model the clients made of it, a closed box with its textures on all six sides (what
// the map compiler left of it has no side under it, nor against the next crate) -, its brush goes, and through
// CS_MAP_CRATES the clients hide its surfaces of the world and take its brush out of their collision (cg_mapcrates.c).
// ===========================================================================
static long Crate_ReadFile(const char* path, void** buffer)
{
#ifdef SP_GAME
	return static_cast<long>(gi.FS_ReadFile(path, buffer));
}

static void Crate_FreeFile(void* buffer)
{
	gi.FS_FreeFile(buffer);
}

// for the client (cg_main.cpp): are the map's big crates to be things? (read when the map starts)
qboolean G_ThingCratesOn()
{
	Thing_Cvars();
	return g_thingPhysics->integer == 2 && g_thingMapModels->integer && g_thingProps->integer ? qtrue : qfalse;
}

// before the physics reads the map: its big crates, after its models
static void Thing_StaticsCrates()
{
	if (!G_ThingCratesOn())
	{
		return;
	}
	const int count = MDC_Load(level.mapname, Crate_ReadFile, Crate_FreeFile);
	for (int c = 0; c < count && s_numStatics < MAX_MAP_STATICS; c++)
	{
#else
	return Jolt_ReadFile(path, buffer);
}

static void Crate_FreeFile(void* buffer)
{
	Jolt_FreeFile(buffer);
}

// are the map's big crates to be things? (read when the map starts)
qboolean G_ThingCratesOn(void)
{
	return g_thingPhysics.integer == 2 && g_thingMapModels.integer && g_thingProps.integer && trap->CM_BrushContents ? qtrue
		: qfalse;
}

// before the physics reads the map: its big crates, after its models
static void Thing_StaticsCrates(void)
{
	int count = 0, c = 0;
	char map[MAX_QPATH] = { 0 };
	if (!G_ThingCratesOn())
	{
		return;
	}
	// (by the map's bare name, as the clients read it from the server's info: the models' names are made of it -
	// level.mapname is "maps/<map>.bsp")
	trap->Cvar_VariableStringBuffer("mapname", map, sizeof map);
	count = MDC_Load(map, Crate_ReadFile, Crate_FreeFile);
	for (c = 0; c < count && s_numStatics < MAX_MAP_STATICS; c++)
	{
#endif
		const mdCrate_t* crate = MDC_Crate(c);
		mapStatic_t* st = &s_statics[s_numStatics++];
		memset(st, 0, sizeof * st);
		MDC_ModelName(c, st->model, sizeof st->model);
		VectorCopy(crate->origin, st->origin);
		st->angles[YAW] = crate->yaw;
		VectorSet(st->scale, 1.0f, 1.0f, 1.0f);
#ifdef SP_GAME
		st->misc = -1;
#else
		st->number = -1;
#endif
		st->crate = c;
	}
}

// may it be a thing: no side longer than twice what a thing may be (t1_sour: 64 x 64 x 128 the most of them)
static qboolean Thing_CrateSmall(const mdCrate_t* crate)
{
#ifdef SP_GAME
	for (int k = 0; k < 3; k++)
	{
		if (2.0f * crate->half[k] > 2.0f * g_thingMaxSize->value + STATIC_SIZE_SLACK)
		{
			return qfalse;
		}
	}
	return qtrue;
}

// before the physics reads the map: a point in each one's clip brush (a big crate: its brush itself)
static void Thing_StaticsPoints()
{
#else
	int k = 0;
	for (k = 0; k < 3; k++)
	{
		if (2.0f * crate->half[k] > 2.0f * g_thingMaxSize.value + STATIC_SIZE_SLACK)
		{
			return qfalse;
		}
	}
	return qtrue;
}

// before the physics reads the map: a point in each one's clip brush (a big crate: its brush itself)
static void Thing_StaticsPoints(void)
{
#endif
	static float points[MAX_MAP_STATICS][3];
	static int brushes[MAX_MAP_STATICS];
#ifdef SP_GAME
	for (int i = 0; i < s_numStatics; i++)
	{
		VectorCopy(s_statics[i].origin, points[i]);
#else
	int i = 0;
	for (i = 0; i < s_numStatics; i++)
	{
#endif
		const mdCrate_t* crate = s_statics[i].crate >= 0 ? MDC_Crate(s_statics[i].crate) : NULL;
#ifndef SP_GAME
		VectorCopy(s_statics[i].origin, points[i]);
#endif
		if (!crate)
		{
			points[i][2] += STATIC_POINT_UP;
		}
		brushes[i] = crate ? crate->brush : -1;
	}
#ifdef SP_GAME
	MDP_MapApartPoints(points, brushes, s_numStatics);
#else
	MDP_MapApartPoints((const float(*)[3])points, brushes, s_numStatics);
#endif
}

static qboolean Thing_StaticShares(const mapStatic_t* a, const mapStatic_t* b)
{
#ifdef SP_GAME
	for (int i = 0; i < a->numBrushes; i++)
	{
		for (int j = 0; j < b->numBrushes; j++)
		{
#else
	int i = 0, j = 0;
	for (i = 0; i < a->numBrushes; i++)
	{
		for (j = 0; j < b->numBrushes; j++)
		{
#endif
			if (a->brushes[i] == b->brushes[j])
			{
				return qtrue;
			}
		}
	}
	return qfalse;
}

#ifdef SP_GAME
// out of the world: its clip brushes (the engine's collision and the physics'), its drawing by the client - once the client
// draws 'ent', the entity it is now (hidden at once, it blinked out till the next snapshot brought that); a loaded game's
// entity is there: at once
static void Thing_StaticGone(const int i, const gentity_t* ent, const qboolean at_once)
{
	mapStatic_t* st = &s_statics[i];
	st->woken = qtrue;
	for (int b = 0; b < st->numBrushes; b++)
	{
		gi.CM_BrushContents(st->brushes[b], 0);
	}
	MDP_MapApartOff(i);
	if (st->crate >= 0)
	{
		if (at_once)
		{
			CG_CrateHide(st->crate);
		}
		else
		{
			CG_CrateHideFor(st->crate, ent->s.number);
		}
	}
	else if (at_once)
	{
		CG_MiscEntHide(st->misc, qtrue);
	}
	else
	{
		CG_MiscEntHideFor(st->misc, ent->s.number);
	}
}

// a loaded game's entities are in: those that were the map's crates take their brushes away again (and their drawing)
static void Thing_StaticsLoaded()
{
	for (int e = MAX_CLIENTS; e < globals.num_entities; e++)
	{
		const gentity_t* ent = &g_entities[e];
		if (ent->inuse && ent->classname && (Q_stricmp(ent->classname, "misc_model_static") == 0
			|| Q_stricmp(ent->classname, "misc_map_crate") == 0) && ent->count >= 0
			&& ent->count < s_numStatics && ent->model && Q_stricmp(ent->model, s_statics[ent->count].model) == 0
			&& s_statics[ent->count].apart && !s_statics[ent->count].woken)
		{
			Thing_StaticGone(ent->count, ent, qtrue);
		}
	}
}

// ReadLevel (g_savegame.cpp), the saved entities read: the physics read the map in the frames before (SV_SpawnServer)
void G_ThingsAfterLoad()
{
	if (s_joltMapTried && MDP_MapLoaded())
	{
		Thing_StaticsLoaded();
	}
}

// the physics has read the map: which of them have clip brushes of their own (and are no bigger than a thing may be);
// a loaded game's that were things already go again
static void Thing_StaticsRead()
{
	for (int i = 0; i < s_numStatics; i++)
	{
#else
// out of the world: its clip brushes (the server's collision and the physics'), and the clients are told (their collision,
// their drawing - once they draw 'ent', the entity it is now)
static void Thing_StaticGone(const int i, const gentity_t* ent)
{
	mapStatic_t* st = &s_statics[i];
	char entry[STATIC_ENTRY_MOST];
	int b = 0;
	st->woken = qtrue;
	if (st->crate >= 0)
	{
		// a big crate: its brush is known to the clients (they read the map's crates as this game does)
		if (trap->CM_BrushContents)
		{
			trap->CM_BrushContents(st->brushes[0], 0);
		}
		MDP_MapApartOff(i);
		Q_strcat(s_cratesString, sizeof s_cratesString, va("%d:%d;", st->crate, ent->s.number));
		trap->SetConfigstring(CS_MAP_CRATES, s_cratesString);
		return;
	}
	Com_sprintf(entry, sizeof entry, "%d:%d", st->number, ent->s.number);
	for (b = 0; b < st->numBrushes; b++)
	{
		if (trap->CM_BrushContents)
		{
			trap->CM_BrushContents(st->brushes[b], 0);
		}
		Q_strcat(entry, sizeof entry, va(" %d", st->brushes[b]));
	}
	MDP_MapApartOff(i);
	Q_strcat(s_staticsString, sizeof s_staticsString, va("%s;", entry));
	trap->SetConfigstring(CS_MAP_STATICS, s_staticsString);
}

// the physics has read the map: which of them have clip brushes of their own (and are no bigger than a thing may be)
static void Thing_StaticsRead(void)
{
	int i = 0, j = 0, k = 0;
	for (i = 0; i < s_numStatics; i++)
	{
#endif
		mapStatic_t* st = &s_statics[i];
		int brushes[16];
		const int n = MDP_MapApart(i, brushes, 16, st->mins, st->maxs);
#ifndef SP_GAME
		qboolean small = qtrue;
#endif
		st->apart = qfalse;
		if (n <= 0 || n > STATIC_MOST_BRUSHES)
		{
			continue;
		}
		if (st->crate >= 0)
		{
			// a big crate: its one brush (its own size, not that of the upright box round it when it is turned)
			const mdCrate_t* crate = MDC_Crate(st->crate);
			if (n == 1 && crate && brushes[0] == crate->brush && Thing_CrateSmall(crate))
			{
				st->apart = qtrue;
				st->numBrushes = 1;
				st->brushes[0] = brushes[0];
				// (its own box: one of the crates a block of them shows has its part of the brush - DH 2026-12-12, "2 kisten")
				VectorCopy(crate->mins, st->mins);
				VectorCopy(crate->maxs, st->maxs);
			}
			continue;
		}
		// (a brush two of them share - a stack - may be up to twice as big: each is measured by its model when it wakes)
#ifdef SP_GAME
		qboolean small = qtrue;
		for (int k = 0; k < 3; k++)
		{
			small = small && st->maxs[k] - st->mins[k] <= 2.0f * g_thingMaxSize->value + STATIC_SIZE_SLACK ? qtrue : qfalse;
#else
		for (k = 0; k < 3; k++)
		{
			small = small && st->maxs[k] - st->mins[k] <= 2.0f * g_thingMaxSize.value + STATIC_SIZE_SLACK ? qtrue : qfalse;
#endif
		}
		if (!small)
		{
			continue;
		}
		st->apart = qtrue;
		st->numBrushes = n;
		memcpy(st->brushes, brushes, n * sizeof brushes[0]);
	}
#ifdef SP_GAME
	for (int i = 0; i < s_numStatics; i++)
	{
		for (int j = i + 1; j < s_numStatics; j++)
		{
#else
	for (i = 0; i < s_numStatics; i++)
	{
		for (j = i + 1; j < s_numStatics; j++)
		{
#endif
			if (s_statics[i].apart && s_statics[j].apart && Thing_StaticShares(&s_statics[i], &s_statics[j]))
			{
				if (s_statics[i].crate >= 0 && s_statics[j].crate >= 0)
				{
					continue; // (the crates one block shows: they go together - Thing_CrateWake)
				}
				if (s_statics[i].crate >= 0 || s_statics[j].crate >= 0)
				{
					// a model whose point found a big crate's brush: not its own clip brush - the model stays as it is
#ifdef SP_GAME
					(s_statics[i].crate >= 0 ? s_statics[j] : s_statics[i]).apart = qfalse;
#else
					(s_statics[i].crate >= 0 ? &s_statics[j] : &s_statics[i])->apart = qfalse;
#endif
					continue;
				}
				s_statics[i].shared = s_statics[j].shared = qtrue;
			}
		}
	}
#ifdef SP_GAME
	for (int i = 0; i < s_numStatics; i++)
	{
#else
	for (i = 0; i < s_numStatics; i++)
	{
#endif
		mapStatic_t* st = &s_statics[i];
		if (st->apart && !st->shared && st->crate < 0 && !Thing_StaticSmall(st->mins, st->maxs))
		{
			st->apart = qfalse;
		}
	}
#ifdef SP_GAME
	Thing_StaticsLoaded();
}
#else
}

// the box of its model in the world (the server has no renderer: frame 0 of the md3 file)
static qboolean Thing_StaticModelBox(const mapStatic_t* st, vec3_t mins, vec3_t maxs)
{
	md3Bounds_t* known = NULL;
	vec3_t axis[3];
	int i = 0, corner = 0;
	for (i = 0; i < s_numMd3Bounds; i++)
	{
		if (!Q_stricmp(s_md3Bounds[i].model, st->model))
		{
			known = &s_md3Bounds[i];
			break;
		}
	}
	if (!known)
	{
		void* file = NULL;
		const int len = Jolt_ReadFile(st->model, &file);
		known = &s_md3Bounds[s_numMd3Bounds < (int)ARRAY_LEN(s_md3Bounds) ? s_numMd3Bounds++ : ARRAY_LEN(s_md3Bounds) - 1];
		memset(known, 0, sizeof * known);
		Q_strncpyz(known->model, st->model, sizeof known->model);
		// md3: "IDP3", version, name[64], flags, numFrames (byte 76), numTags, numSurfaces, numSkins, ofsFrames (byte 92);
		// a frame: bounds[2][3] first
		if (file && len >= 108 && !memcmp(file, "IDP3", 4))
		{
			const byte* data = (const byte*)file;
			int num_frames = 0, ofs_frames = 0;
			memcpy(&num_frames, data + 76, 4);
			memcpy(&ofs_frames, data + 92, 4);
			if (num_frames > 0 && ofs_frames >= 108 && ofs_frames + 24 <= len)
			{
				memcpy(known->lo, data + ofs_frames, 12);
				memcpy(known->hi, data + ofs_frames + 12, 12);
				known->known = qtrue;
			}
			// a frame box of -512 .. 512 (Movie Duels' own imperial/crate_01, cairn/cargo_big and more): its vertices' box
			// instead - a surface: ..., numVerts (byte 80), ..., ofsXyzNormals (100), ofsEnd (104); a vertex: short xyz[3]
			// (1/64 unit), short normal
			if (known->known && (known->hi[0] - known->lo[0] >= 1000.0f || known->hi[1] - known->lo[1] >= 1000.0f
				|| known->hi[2] - known->lo[2] >= 1000.0f))
			{
				int num_surfaces = 0, surface = 0, s_i = 0;
				qboolean any = qfalse;
				memcpy(&num_surfaces, data + 84, 4);
				memcpy(&surface, data + 100, 4);
				for (s_i = 0; s_i < num_surfaces && surface > 0 && surface + 108 <= len; s_i++)
				{
					int num_verts = 0, ofs_xyz = 0, next = 0, v = 0;
					memcpy(&num_verts, data + surface + 80, 4);
					memcpy(&ofs_xyz, data + surface + 100, 4);
					memcpy(&next, data + surface + 104, 4);
					if (num_verts > 0 && ofs_xyz > 0 && surface + ofs_xyz + num_verts * 8 <= len)
					{
						for (v = 0; v < num_verts; v++)
						{
							short c[3];
							int k = 0;
							memcpy(c, data + surface + ofs_xyz + v * 8, sizeof c);
							for (k = 0; k < 3; k++)
							{
								const float at = c[k] * (1.0f / 64.0f);
								if (!any)
								{
									known->lo[k] = known->hi[k] = at;
								}
								else
								{
									known->lo[k] = at < known->lo[k] ? at : known->lo[k];
									known->hi[k] = at > known->hi[k] ? at : known->hi[k];
								}
							}
							any = qtrue;
						}
					}
					if (next <= 0)
					{
						break;
					}
					surface += next;
				}
				known->known = any;
			}
		}
		if (file)
		{
			Jolt_FreeFile(file);
		}
	}
	if (!known->known)
	{
		return qfalse;
	}
	AnglesToAxis(st->angles, axis);
	for (corner = 0; corner < 8; corner++)
	{
		const float local[3] = { (corner & 1 ? known->hi[0] : known->lo[0]) * st->scale[0],
			(corner & 2 ? known->hi[1] : known->lo[1]) * st->scale[1], (corner & 4 ? known->hi[2] : known->lo[2]) * st->scale[2] };
		for (i = 0; i < 3; i++)
		{
			const float at = st->origin[i] + local[0] * axis[0][i] + local[1] * axis[1][i] + local[2] * axis[2][i];
			if (!corner)
			{
				mins[i] = maxs[i] = at;
			}
			else
			{
				mins[i] = at < mins[i] ? at : mins[i];
				maxs[i] = at > maxs[i] ? at : maxs[i];
			}
		}
	}
	return qtrue;
}
#endif

// the box it takes as a thing: its brushes'; sharing them (a stack in one brush), the part of it its model fills. qfalse: it
// cannot be one (too big; its model not known yet - the client loads them after the map)
static qboolean Thing_StaticBox(const mapStatic_t* st, vec3_t lo, vec3_t hi)
{
#ifndef SP_GAME
	vec3_t model_lo = { 0 }, model_hi = { 0 };
	int k = 0;
#endif
	VectorCopy(st->mins, lo);
	VectorCopy(st->maxs, hi);
	if (!st->shared)
	{
		return qtrue;
	}
#ifdef SP_GAME
	vec3_t model_lo = {}, model_hi = {};
	if (!CG_MiscEntBounds(st->misc, model_lo, model_hi))
	{
		return qfalse;
	}
	for (int k = 0; k < 3; k++)
	{
#else
	if (!Thing_StaticModelBox(st, model_lo, model_hi))
	{
		return qfalse;
	}
	for (k = 0; k < 3; k++)
	{
#endif
		const float cut_lo = model_lo[k] > lo[k] ? model_lo[k] : lo[k];
		const float cut_hi = model_hi[k] < hi[k] ? model_hi[k] : hi[k];
		if (cut_hi - cut_lo < 4.0f)
		{
			return qfalse;
		}
		lo[k] = cut_lo;
		hi[k] = cut_hi;
	}
	return Thing_StaticSmall(lo, hi);
}

static gentity_t* Thing_StaticWake(int i);

// what the map stood on it, and the one it shares a brush with, go with it (they would hang in the air)
static void Thing_StaticWakeOnIt(const int i)
{
	const mapStatic_t* st = &s_statics[i];
#ifdef SP_GAME
	for (int j = 0; j < s_numStatics; j++)
	{
		const mapStatic_t* other = &s_statics[j];
#else
	int j = 0;
	for (j = 0; j < s_numStatics; j++)
	{
		const mapStatic_t* other = &s_statics[j];
		qboolean on_it = qfalse;
#endif
		if (j == i || !other->apart || other->woken)
		{
			continue;
		}
#ifdef SP_GAME
		const qboolean on_it = fabsf(other->mins[2] - st->maxs[2]) <= 2.0f && other->mins[0] < st->maxs[0] - 1.0f
			&& other->maxs[0] > st->mins[0] + 1.0f && other->mins[1] < st->maxs[1] - 1.0f && other->maxs[1] > st->mins[1] + 1.0f
			? qtrue : qfalse;
#else
		on_it = fabs(other->mins[2] - st->maxs[2]) <= 2.0f && other->mins[0] < st->maxs[0] - 1.0f
			&& other->maxs[0] > st->mins[0] + 1.0f && other->mins[1] < st->maxs[1] - 1.0f && other->maxs[1] > st->mins[1] + 1.0f
			? qtrue : qfalse;
#endif
		if (on_it || Thing_StaticShares(st, other))
		{
			Thing_StaticWake(j);
		}
	}
}

#ifdef SP_GAME
// is there room for one more model the game names (MAX_MODELS: past it G_ModelIndex wrote over the sounds' names)? Some
// are left for what the game itself names later.
constexpr int CRATE_MODELS_LEFT = 32;
#else
// is there room for one more model the game names (MAX_MODELS: past it G_model_index stops the game)? Some are left for
// what the game itself names later.
#define CRATE_MODELS_LEFT 32
#endif

// how many more models the game may name (-1: 'name' is one already)
static int Thing_ModelsLeft(const char* name)
{
#ifdef SP_GAME
	for (int i = 1; i < MAX_MODELS; i++)
	{
#else
	int i = 0;
	for (i = 1; i < MAX_MODELS; i++)
	{
#endif
		char s[MAX_QPATH] = { 0 };
		SHR_GetConfigstring(CS_MODELS + i, s, sizeof s);
		if (!s[0])
		{
			return i < MAX_MODELS - CRATE_MODELS_LEFT ? MAX_MODELS - CRATE_MODELS_LEFT - i : 0;
		}
		if (name && !Q_stricmp(s, name))
		{
			return -1;
		}
	}
	return 0;
}

// can the crates of its brush become things - all of them: a block that shows several is one brush (md_brushcrates.cpp),
// which goes with the first of them? (each the client can draw so; a model more for each not named yet)
static qboolean Thing_CrateBrushReady(const mapStatic_t* st)
{
#ifdef SP_GAME
	int needed = 0;
	for (int j = 0; j < s_numStatics; j++)
	{
#else
	int j = 0, needed = 0, crates = 0;
	for (j = 0; j < s_numStatics; j++)
	{
#endif
		const mapStatic_t* o = &s_statics[j];
		if (o->crate < 0 || o->woken || !o->apart || o->numBrushes != 1 || o->brushes[0] != st->brushes[0])
		{
			continue;
		}
#ifdef SP_GAME
		if (!CG_CrateReady(o->crate))
		{
			return qfalse;
		}
#else
		crates++;
#endif
		if (Thing_ModelsLeft(o->model) >= 0)
		{
			needed++;
		}
	}
#ifdef SP_GAME
	const int left = Thing_ModelsLeft(nullptr);
	return needed <= left ? qtrue : qfalse;
#else
	return (int)strlen(s_cratesString) + 24 * crates <= STATICS_CS_MOST && needed <= Thing_ModelsLeft(NULL) ? qtrue : qfalse;
#endif
}

// a big crate of the map's brushes becomes an entity - a thing - where it stands, with the model the client made of it;
// nullptr: it cannot (the client cannot draw it so yet - its renderer cannot hide the world's surfaces, or the map is not
// loaded there yet -, or there is no room for one more model). The others of its brush go with it (Thing_StaticWakeOnIt).
static gentity_t* Thing_CrateWake(const int i)
{
	mapStatic_t* st = &s_statics[i];
	const mdCrate_t* crate = MDC_Crate(st->crate);
#ifndef SP_GAME
	gentity_t* ent = NULL;
	vec3_t origin = { 0 }, angles = { 0 };
#endif
	if (!crate || !Thing_CrateBrushReady(st))
	{
		return NULL;
	}
#ifdef SP_GAME
	gentity_t* ent = G_Spawn();
#else
	ent = G_Spawn();
#endif
	if (!ent)
	{
		return NULL;
	}
	ent->classname = "misc_map_crate";
	ent->model = G_NewString(st->model);
#ifdef SP_GAME
	ent->s.modelindex = G_ModelIndex(st->model);
#else
	ent->s.modelIndex = G_model_index(st->model);
#endif
	ent->spawnflags = 1; // (solid, as a misc_model_breakable that blocks)
	ent->SHR_contents = CONTENTS_SOLID | CONTENTS_OPAQUE | CONTENTS_BODY | CONTENTS_MONSTERCLIP | CONTENTS_BOTCLIP;
	ent->count = i; // (a loaded game finds it again by this)
#ifdef SP_GAME
	if (fabsf(crate->yaw) > 0.01f)
	{
#else
	if (fabs(crate->yaw) > 0.01f)
	{
#endif
		// turned as the map has it: its box as it lies (s.userVec1 / 2, as of one the physics turned), the upright one round it
		VectorCopy(crate->half, ent->s.userVec2);
		VectorSet(ent->s.userVec1, 0.0f, crate->yaw, 0.0f);
		VectorSubtract(crate->mins, crate->origin, ent->SHR_mins);
		VectorSubtract(crate->maxs, crate->origin, ent->SHR_maxs);
	}
	else
	{
		VectorScale(crate->half, -1.0f, ent->SHR_mins);
		VectorCopy(crate->half, ent->SHR_maxs);
	}
#ifdef SP_GAME
	G_SetOrigin(ent, st->origin);
	G_SetAngles(ent, st->angles);
	gi.linkentity(ent);
	Thing_StaticGone(i, ent, qfalse);
#else
	VectorCopy(st->origin, origin);
	VectorCopy(st->angles, angles);
	G_SetOrigin(ent, origin);
	G_SetAngles(ent, angles);
	trap->LinkEntity((sharedEntity_t*)ent);
	Thing_StaticGone(i, ent);
#endif
	Thing_StaticWakeOnIt(i);
	return ent;
}

// it becomes an entity - a thing - where it stands; nullptr: it cannot
static gentity_t* Thing_StaticWake(const int i)
{
	mapStatic_t* st = &s_statics[i];
#ifndef SP_GAME
	vec3_t lo = { 0 }, hi = { 0 }, origin = { 0 }, angles = { 0 };
	gentity_t* ent = NULL;
	int j = 0, k = 0;
	char drawn[MAX_QPATH];
#endif
	if (!st->apart || st->woken)
	{
		return NULL;
	}
	if (st->crate >= 0)
	{
		return Thing_CrateWake(i);
	}
#ifdef SP_GAME
	vec3_t lo = {}, hi = {};
	if (st->shared)
	{
		// all that share its brushes go with it: each must be able to (else none - the brush stays for them)
		for (int j = 0; j < s_numStatics; j++)
		{
#else
	if (strlen(s_staticsString) + STATIC_ENTRY_MOST > STATICS_CS_MOST || !trap->CM_BrushContents)
	{
		return NULL; // (the clients' list is full; an engine that cannot take brushes out)
	}
	if (st->shared)
	{
		// all that share its brushes go with it: each must be able to (else none - the brush stays for them)
		for (j = 0; j < s_numStatics; j++)
		{
#endif
			vec3_t other_lo = { 0 }, other_hi = { 0 };
			if (s_statics[j].apart && !s_statics[j].woken && (j == i || Thing_StaticShares(st, &s_statics[j]))
				&& !Thing_StaticBox(&s_statics[j], other_lo, other_hi))
			{
#ifdef SP_GAME
				if (CG_MiscEntBounds(s_statics[j].misc, other_lo, other_hi))
				{
					for (int k = 0; k < s_numStatics; k++)
					{
#else
				for (k = 0; k < s_numStatics; k++)
				{
#endif
						if (k == i || Thing_StaticShares(st, &s_statics[k]))
						{
							s_statics[k].apart = qfalse; // (too big: never)
						}
					}
#ifdef SP_GAME
				}
#endif
				return NULL;
			}
		}
	}
	if (!Thing_StaticBox(st, lo, hi))
	{
		return NULL;
	}
#ifdef SP_GAME
	// drawn as the client makes it closed - the side it stood on, any hole that looks down (md_closedmodel.h; DH
	// 2026-12-12: "die anderen map objekte sind unten auch ohne texturen") - if there is room for one more model's name
	char drawn[MAX_QPATH];
#endif
	// drawn as the clients make it closed - the side it stood on, any hole that looks down (md_closedmodel.h; DH
	// 2026-12-12: "die anderen map objekte sind unten auch ohne texturen") - if there is room for one more model's name
	if (!MDM_ClosedName(st->model, drawn, sizeof drawn))
	{
		Q_strncpyz(drawn, st->model, sizeof drawn);
	}
	if (!Thing_ModelsLeft(drawn))
	{
		return NULL; // (past MAX_MODELS G_ModelIndex writes over the sounds' names)
	}
#ifdef SP_GAME
	gentity_t* ent = G_Spawn();
#else
	ent = G_Spawn();
#endif
	if (!ent)
	{
		return NULL;
	}
	ent->classname = "misc_model_static";
	ent->model = G_NewString(st->model); // (a loaded game finds it again by this - Thing_StaticsLoaded)
#ifdef SP_GAME
	ent->s.modelindex = G_ModelIndex(drawn);
	if (st->scale[0] != 1.0f || st->scale[1] != 1.0f || st->scale[2] != 1.0f)
	{
		VectorCopy(st->scale, ent->s.modelScale);
#else
	ent->s.modelIndex = G_model_index(drawn);
	if (st->scale[0] != 1.0f && st->scale[0] == st->scale[1] && st->scale[1] == st->scale[2])
	{
		ent->s.iModelScale = BG_ModelScaleToNet((int)(st->scale[0] * 100.0f)); // (the clients draw one scale for all three)
		VectorCopy(st->scale, ent->modelScale);
#endif
	}
	ent->spawnflags = 1; // (solid, as a misc_model_breakable that blocks)
	ent->SHR_contents = CONTENTS_SOLID | CONTENTS_OPAQUE | CONTENTS_BODY | CONTENTS_MONSTERCLIP | CONTENTS_BOTCLIP;
	ent->count = i; // (a loaded game finds it again by this)
	VectorSubtract(lo, st->origin, ent->SHR_mins);
	VectorSubtract(hi, st->origin, ent->SHR_maxs);
#ifdef SP_GAME
	G_SetOrigin(ent, st->origin);
	G_SetAngles(ent, st->angles);
	gi.linkentity(ent);
	Thing_StaticGone(i, ent, qfalse);
	Thing_StaticWakeOnIt(i);
	return ent;
}
#else
	VectorCopy(st->origin, origin);
	VectorCopy(st->angles, angles);
	G_SetOrigin(ent, origin);
	G_SetAngles(ent, angles);
	trap->LinkEntity((sharedEntity_t*)ent);
	Thing_StaticGone(i, ent);
	Thing_StaticWakeOnIt(i);
	return ent;
}

// Wake a map static only when a grounded player's movement reaches and points into its side.
static void Thing_StaticsPush(const vec3_t low, const vec3_t high, const vec3_t wish, const float reach)
{
	for (int i = 0; i < s_numStatics; i++)
	{
		const mapStatic_t* st = &s_statics[i];
		if (!st->apart || st->woken || st->maxs[2] <= low[2] + STEPSIZE || st->mins[2] >= high[2])
		{
			continue;
		}
		for (int axis = 0; axis < 2; axis++)
		{
			const int other_axis = 1 - axis;
			float side = 0.0f;
			if (low[other_axis] >= st->maxs[other_axis] || high[other_axis] <= st->mins[other_axis])
			{
				continue;
			}
			if (st->mins[axis] - high[axis] > -1.0f && st->mins[axis] - high[axis] < reach)
			{
				side = 1.0f;
			}
			else if (low[axis] - st->maxs[axis] > -1.0f && low[axis] - st->maxs[axis] < reach)
			{
				side = -1.0f;
			}
			if (side != 0.0f && wish[axis] * side >= 0.3f)
			{
				Thing_StaticWake(i);
				break;
			}
		}
	}
}
#endif

// where a line from 'eye' along 'forward' goes into the box (units along it; -1: it does not, within 'range')
static float Thing_BoxLineEnters(const vec3_t lo, const vec3_t hi, const vec3_t eye, const vec3_t forward, const float range)
{
	float enter = 0.0f, leave = range;
#ifdef SP_GAME
	for (int k = 0; k < 3; k++)
	{
		if (fabsf(forward[k]) < 1.0e-6f)
		{
#else
	int k = 0;
	for (k = 0; k < 3; k++)
	{
		float t1 = 0.0f, t2 = 0.0f;
		if (fabs(forward[k]) < 1.0e-6f)
		{
#endif
			if (eye[k] < lo[k] || eye[k] > hi[k])
			{
				return -1.0f;
			}
			continue;
		}
#ifdef SP_GAME
		float t1 = (lo[k] - eye[k]) / forward[k], t2 = (hi[k] - eye[k]) / forward[k];
#else
		t1 = (lo[k] - eye[k]) / forward[k];
		t2 = (hi[k] - eye[k]) / forward[k];
#endif
		if (t1 > t2)
		{
			const float swap = t1;
			t1 = t2;
			t2 = swap;
		}
		enter = t1 > enter ? t1 : enter;
		leave = t2 < leave ? t2 : leave;
		if (enter > leave)
		{
			return -1.0f;
		}
	}
	return enter;
}

// can 'self' see it from 'eye'? (a trace to 'point' on it: it stops at its own brush, near the point. No 'self': an
// explosion, 'eye' is where it went off)
static qboolean Thing_StaticSeen(const gentity_t* self, const mapStatic_t* st, const vec3_t eye, const vec3_t point)
{
	trace_t tr;
#ifdef SP_GAME
	gi.trace(&tr, eye, vec3_origin, vec3_origin, point, self ? self->s.number : ENTITYNUM_NONE, MASK_OPAQUE | CONTENTS_SOLID,
		static_cast<EG2_Collision>(0), 0);
	if (tr.fraction >= 1.0f)
	{
		return qtrue;
	}
	for (int k = 0; k < 3; k++)
	{
#else
	int k = 0;
	trap->Trace(&tr, eye, NULL, NULL, point, self ? self->s.number : ENTITYNUM_NONE, MASK_OPAQUE | CONTENTS_SOLID, qfalse, 0, 0);
	if (tr.fraction >= 1.0f)
	{
		return qtrue;
	}
	for (k = 0; k < 3; k++)
	{
#endif
		if (tr.endpos[k] < st->mins[k] - 2.0f || tr.endpos[k] > st->maxs[k] + 2.0f)
		{
			return qfalse;
		}
	}
	return qtrue;
}

// a grip or grasp aimed (G_ThingFindAim): the one of them it would take - as of the entities: the one the line of sight goes
// into, the nearest; else the one nearest to it - becomes a thing first
static void Thing_StaticsAim(const gentity_t* self, const vec3_t eye, const vec3_t forward, const float range)
{
#ifdef SP_GAME
	int looked_at = -1, best = -1;
#else
	int looked_at = -1, best = -1, i = 0, k = 0;
#endif
	float looked_at_enter = range, best_dot = 0.978f;
	vec3_t best_point = { 0 };
#ifdef SP_GAME
	for (int i = 0; i < s_numStatics; i++)
	{
		const mapStatic_t* st = &s_statics[i];
		if (!st->apart || st->woken)
		{
			continue;
		}
		vec3_t middle = {}, dir = {};
		for (int k = 0; k < 3; k++)
		{
#else
	for (i = 0; i < s_numStatics; i++)
	{
		const mapStatic_t* st = &s_statics[i];
		vec3_t middle = { 0 }, dir = { 0 }, on_line = { 0 }, nearest = { 0 };
		float along = 0.0f, enter = 0.0f, dist = 0.0f, dot = 0.0f;
		if (!st->apart || st->woken)
		{
			continue;
		}
		for (k = 0; k < 3; k++)
		{
#endif
			middle[k] = 0.5f * (st->mins[k] + st->maxs[k]);
		}
		VectorSubtract(middle, eye, dir);
#ifdef SP_GAME
		const float along = DotProduct(dir, forward);
#else
		along = DotProduct(dir, forward);
#endif
		if (along < 8.0f || along > range + 64.0f)
		{
			continue;
		}
#ifdef SP_GAME
		const float enter = Thing_BoxLineEnters(st->mins, st->maxs, eye, forward, range);
#else
		enter = Thing_BoxLineEnters(st->mins, st->maxs, eye, forward, range);
#endif
		if (enter >= 0.0f)
		{
			if (enter < looked_at_enter)
			{
				looked_at = i;
				looked_at_enter = enter;
			}
			continue;
		}
		if (looked_at >= 0)
		{
			continue;
		}
#ifdef SP_GAME
		vec3_t on_line = {}, nearest = {};
		VectorMA(eye, along, forward, on_line);
		for (int k = 0; k < 3; k++)
		{
#else
		VectorMA(eye, along, forward, on_line);
		for (k = 0; k < 3; k++)
		{
#endif
			nearest[k] = on_line[k] < st->mins[k] ? st->mins[k] : on_line[k] > st->maxs[k] ? st->maxs[k] : on_line[k];
		}
		VectorSubtract(nearest, eye, dir);
#ifdef SP_GAME
		const float dist = VectorNormalize(dir);
		if (dist > range || dist < 1.0f)
		{
			continue;
		}
		const float dot = DotProduct(dir, forward);
#else
		dist = VectorNormalize(dir);
		if (dist > range || dist < 1.0f)
		{
			continue;
		}
		dot = DotProduct(dir, forward);
#endif
		if (dot > best_dot)
		{
			best = i;
			best_dot = dot;
			VectorMA(eye, dist - 1.0f, dir, best_point);
		}
	}
	if (looked_at >= 0)
	{
		vec3_t at = { 0 };
		VectorMA(eye, looked_at_enter > 1.0f ? looked_at_enter - 1.0f : 0.0f, forward, at);
		if (Thing_StaticSeen(self, &s_statics[looked_at], eye, at))
		{
			Thing_StaticWake(looked_at);
		}
	}
	else if (best >= 0 && Thing_StaticSeen(self, &s_statics[best], eye, best_point))
	{
		Thing_StaticWake(best);
	}
}

#ifdef SP_GAME
// a Force push or pull from 'center' along 'forward' (wp_saber.cpp, before it lists what it reaches): those of them it
// reaches become things first - in its cone ('cone' a dot product; 1 or more: only the one the line of sight goes into),
// within 'radius', seen from his eyes
void G_ThingStaticsCone(const gentity_t* self, const vec3_t center, const vec3_t forward, const float radius, const float cone)
{
	Thing_Cvars();
	if (!s_numStatics || !self || !self->client || !forward || g_thingPhysics->integer != 2)
	{
		return;
	}
	const float* eye = self->client->renderInfo.eyePoint;
#else
// a Force push or pull from 'center' along 'forward' (w_force.c, before it lists what it reaches): those of them it reaches
// become things first - in its cone ('cone' a dot product; 1 or more: only the one the line of sight goes into), within
// 'radius', seen from his eyes ('eye')
void G_ThingStaticsCone(const gentity_t* self, const vec3_t eye, const vec3_t center, const vec3_t forward, const float radius,
	const float cone)
{
	int taken = 0, i = 0, k = 0;
	if (!s_numStatics || !self || g_thingPhysics.integer != 2 || !MDP_MapLoaded())
	{
		return;
	}
#endif
	if (cone >= 1.0f)
	{
		Thing_StaticsAim(self, eye, forward, radius);
		return;
	}
#ifdef SP_GAME
	int taken = 0;
	for (int i = 0; i < s_numStatics && taken < STATIC_MOST_PER_PUSH; i++)
	{
		const mapStatic_t* st = &s_statics[i];
		if (!st->apart || st->woken)
		{
			continue;
		}
		vec3_t v = {}, middle = {}, dir = {};
		for (int k = 0; k < 3; k++)
		{
#else
	for (i = 0; i < s_numStatics && taken < STATIC_MOST_PER_PUSH; i++)
	{
		const mapStatic_t* st = &s_statics[i];
		vec3_t v = { 0 }, middle = { 0 }, dir = { 0 };
		if (!st->apart || st->woken)
		{
			continue;
		}
		for (k = 0; k < 3; k++)
		{
#endif
			v[k] = center[k] < st->mins[k] ? st->mins[k] - center[k] : center[k] > st->maxs[k] ? center[k] - st->maxs[k] : 0.0f;
			middle[k] = 0.5f * (st->mins[k] + st->maxs[k]);
		}
		if (VectorLength(v) > radius)
		{
			continue;
		}
		VectorSubtract(middle, center, dir);
		VectorNormalize(dir);
		if (DotProduct(dir, forward) < cone || !Thing_StaticSeen(self, st, eye, middle))
		{
			continue;
		}
		if (Thing_StaticWake(i))
		{
			taken++;
		}
	}
}

// an explosion at 'origin' (G_RadiusDamage, before it lists what it reaches): those of them within 'radius' that it
// sees become things first, so it can throw them (G_ThingBlast). The team 2026-12-13: "explosive knockback" for the
// crates - a thermal detonator beside one of the map's own crates did not move it, it was no entity yet.
// an explosion at 'origin' (G_RadiusDamage, before it lists what it reaches): those of them within 'radius' that it
// sees become things first, so it can throw them (G_ThingBlast). The team 2026-12-13: "explosive knockback" for the
// crates - a thermal detonator beside one of the map's own crates did not move it, it was no entity yet. (As single player.)
void G_ThingStaticsBlast(const vec3_t origin, const float radius)
{
#ifdef SP_GAME
	Thing_Cvars();
	if (!s_numStatics || g_thingPhysics->integer != 2)
	{
		return;
	}
	int taken = 0;
	for (int i = 0; i < s_numStatics && taken < STATIC_MOST_PER_PUSH; i++)
	{
		const mapStatic_t* st = &s_statics[i];
		if (!st->apart || st->woken)
		{
			continue;
		}
		vec3_t v = {}, middle = {}, nearest = {};
		for (int k = 0; k < 3; k++)
		{
#else
	int taken = 0, i = 0, k = 0;
	if (!s_numStatics || g_thingPhysics.integer != 2 || !MDP_MapLoaded())
	{
		return;
	}
	for (i = 0; i < s_numStatics && taken < STATIC_MOST_PER_PUSH; i++)
	{
		const mapStatic_t* st = &s_statics[i];
		vec3_t v = { 0 }, middle = { 0 }, nearest = { 0 };
		if (!st->apart || st->woken)
		{
			continue;
		}
		for (k = 0; k < 3; k++)
		{
#endif
			nearest[k] = origin[k] < st->mins[k] ? st->mins[k] : origin[k] > st->maxs[k] ? st->maxs[k] : origin[k];
			v[k] = nearest[k] - origin[k];
			middle[k] = 0.5f * (st->mins[k] + st->maxs[k]);
		}
		if (VectorLength(v) >= radius)
		{
			continue;
		}
		// (seen from where it went off: its middle, or the point of it nearest to that - one that went off on it or under it)
		if (!Thing_StaticSeen(NULL, st, origin, middle) && !Thing_StaticSeen(NULL, st, origin, nearest))
		{
			continue;
		}
		if (Thing_StaticWake(i))
		{
			taken++;
		}
	}
}

// would an explosion throw it (G_ThingBlast)? - for G_RadiusDamage: a thing that takes no damage is thrown all the same
#ifdef SP_GAME
qboolean G_ThingBlastable(const gentity_t* ent)
{
	Thing_Cvars();
	return ent && ent->s.eType != ET_ITEM && g_thingPhysics->integer == 2 && G_ThingKind(ent) != THING_NONE ? qtrue : qfalse;
}

static void Jolt_Frame()
{
	if (!s_joltMapTried)
	{
		s_joltMapTried = qtrue;
#else
qboolean G_ThingBlastable(const gentity_t* ent)
{
	return ent && ent->s.eType != ET_ITEM && g_thingPhysics.integer == 2 && G_ThingKind(ent) != THING_NONE ? qtrue : qfalse;
}

// once a server frame, before the things are run: the world goes on by one frame
static void Jolt_Frame(void)
{
	static mdPhysContact_t hits[MDP_CONTACTS_MOST]; // (all the step kept: read 64 of them, a pile's hits were lost)
	mdPhysKnock_t knocks[16];
	int count = 0, h = 0, knock_count = 0;
	float frame = 0.0f;
	if (!s_joltMapTried)
	{
#endif
		static const mdPhysImport_t imports = { Jolt_Print, Jolt_ReadFile, Jolt_FreeFile };
#ifndef SP_GAME
		s_joltMapTried = qtrue;
#endif
		MDP_Start(&imports);
		Thing_StaticsCrates(); // (its big crates of brushes, after its models)
		Thing_StaticsPoints(); // (the map's own crates: their clip brushes kept apart)
#ifdef SP_GAME
		MDP_LoadMap(va("maps/%s.bsp", level.mapname), CONTENTS_SOLID | CONTENTS_PLAYERCLIP);
#else
		MDP_LoadMap(level.mapname, CONTENTS_SOLID | CONTENTS_PLAYERCLIP);
#endif
		Thing_StaticsRead();
	}
	if (!MDP_MapLoaded())
	{
		return;
	}
#ifdef SP_GAME
	const float frame = (level.time - level.previousTime) * 0.001f;
#else
	frame = (level.time - level.previousTime) * 0.001f;
	if (frame < 0.0f || frame > 0.2f)
	{
		frame = 0.0f; // (a restart, a long stall: the world stands still this frame)
	}
#endif
	Jolt_Obstacles(frame);
	Jolt_Weights(frame);
	Jolt_Loads();
	Jolt_Pushes(frame);
	G_JoltRagBeforeStep(frame); // (the ragdolls of the physics world, g_ragphys.c: made, led, struck)
	MDP_Step(frame, SHR_CVAR(g_gravity).value);
#ifdef SP_GAME
	mdPhysKnock_t knocks[16];
	const int knock_count = MDP_Knocks(knocks, 16);
	for (int k = 0; k < knock_count; k++)
	{
		Jolt_Knocked(knocks[k]); // (who a thing went into is a ragdoll before the next step)
	}
	static mdPhysContact_t hits[MDP_CONTACTS_MOST]; // (all the step kept: read 64 of them, a pile's hits were lost)
	const int count = MDP_Contacts(hits, MDP_CONTACTS_MOST);
	for (int h = 0; h < count; h++)
	{
		vec3_t back = {};
		VectorScale(hits[h].normal, -1.0f, back);
		const bool a_body = hits[h].entA >= 0 && hits[h].entA < ENTITYNUM_WORLD && s_jolt[hits[h].entA].kind == JOLT_THING;
		const bool b_body = hits[h].entB >= 0 && hits[h].entB < ENTITYNUM_WORLD && s_jolt[hits[h].entB].kind == JOLT_THING;
#else
	knock_count = MDP_Knocks(knocks, 16);
	for (h = 0; h < knock_count; h++)
	{
		Jolt_Knocked(&knocks[h]); // (who a thing went into is a ragdoll before the next step)
	}
	count = MDP_Contacts(hits, MDP_CONTACTS_MOST);
	for (h = 0; h < count; h++)
	{
		vec3_t back = { 0 };
		const qboolean a_body = hits[h].entA >= 0 && hits[h].entA < ENTITYNUM_WORLD && s_jolt[hits[h].entA].kind == JOLT_THING;
		const qboolean b_body = hits[h].entB >= 0 && hits[h].entB < ENTITYNUM_WORLD && s_jolt[hits[h].entB].kind == JOLT_THING;
		VectorScale(hits[h].normal, -1.0f, back);
#endif
		Jolt_Hit(hits[h].entA, hits[h].entB, hits[h].speed, hits[h].point, hits[h].normal, !b_body || hits[h].lead == 0 ? qtrue : qfalse);
		Jolt_Hit(hits[h].entB, hits[h].entA, hits[h].speed, hits[h].point, back, !a_body || hits[h].lead == 1 ? qtrue : qfalse);
	}
	G_JoltRagFrame(); // (the bodies go where their ragdolls lie now)
}

#ifdef SP_GAME
// for g_ragphys.cpp: the physics world runs / is to be read in this frame
qboolean G_ThingsJoltOn()
{
	return Jolt_On();
}

qboolean G_ThingsJoltPending()
{
	Thing_Cvars();
	return g_thingPhysics->integer == 2 && !s_joltMapTried ? qtrue : qfalse;
}

// G_RunFrame, after every entity has run: the physics world goes on in a frame no thing went through G_ThingRun (a map
// without one, or none that runs: its ragdolls lie still else, a body falls on in the air)
void G_ThingsPhysicsFrame()
{
	Thing_Cvars();
	if (g_thingPhysics->integer == 2 && s_joltFrameTime != level.time)
	{
		s_joltFrameTime = level.time;
		Jolt_Frame();
	}
}
#else
// for g_ragphys.c: the physics world runs
qboolean G_ThingsJoltOn(void)
{
	return Jolt_On();
}
#endif

// A Force push or pull of a body: it goes as the Force sends it ('t->vel') and turns as its sender looked at it - over its
// middle it tips away from him, under it towards him, at its side it turns round; looked at its middle, it does not turn.
// qfalse: no such push, one whose sender did not look at it (one of the others in the push's cone, a script's throw) or one
// that turned it already: its speed is to be set as it is.
static qboolean Jolt_AimedPush(const gentity_t* ent, thing_t* t)
{
	const int n = ent->s.number;
#ifndef SP_GAME
	const gentity_t* sender;
	vec3_t eye, forward, middle, origin, now, dv, off, point, low, high;
	float ahead, size, along, enter = 0.0f, leave = 1.0e9f;
	int i;
#endif
	if (ent->forcePushTime <= level.time || ent->forcePushTime == t->aimedPush || ent->forcePuller < 0
		|| ent->forcePuller >= ENTITYNUM_WORLD || !g_entities[ent->forcePuller].inuse || !g_entities[ent->forcePuller].client)
	{
		return qfalse;
	}
#ifdef SP_GAME
	const gentity_t* sender = &g_entities[ent->forcePuller];
	t->aimedPush = ent->forcePushTime;
	vec3_t eye = {}, forward = {}, middle = {}, origin = {}, now = {}, dv = {}, off = {}, point = {}, low = {}, high = {};
	VectorCopy(sender->client->renderInfo.eyePoint, eye);
#else
	sender = &g_entities[ent->forcePuller];
	t->aimedPush = ent->forcePushTime;
	VectorCopy(sender->client->ps.origin, eye);
	eye[2] += sender->client->ps.viewheight;
#endif
	AngleVectors(sender->client->ps.viewangles, forward, NULL, NULL);
	MDP_GetCentre(n, middle);
	MDP_Get(n, origin, NULL, now);
	VectorSubtract(t->vel, now, dv);
	VectorSubtract(middle, eye, off);
#ifdef SP_GAME
	const float ahead = DotProduct(off, forward), size = VectorLength(dv);
#else
	ahead = DotProduct(off, forward);
	size = VectorLength(dv);
#endif
	if (ahead <= 0.0f || size <= 1.0f)
	{
		return qfalse;
	}
	// does his line of sight go through it (its box, a little wider)?
#ifdef SP_GAME
	float enter = 0.0f, leave = 1.0e9f;
	for (int i = 0; i < 3; i++)
	{
#else
	for (i = 0; i < 3; i++)
	{
		float a, b;
#endif
		low[i] = ent->SHR_currentOrigin[i] + ent->SHR_mins[i];
		high[i] = ent->SHR_currentOrigin[i] + ent->SHR_maxs[i];
		if (fabsf(forward[i]) < 1.0e-6f)
		{
			if (eye[i] < low[i] - THING_PUSH_SLACK || eye[i] > high[i] + THING_PUSH_SLACK)
			{
				return qfalse;
			}
			continue;
		}
#ifdef SP_GAME
		float a = (low[i] - THING_PUSH_SLACK - eye[i]) / forward[i], b = (high[i] + THING_PUSH_SLACK - eye[i]) / forward[i];
#else
		a = (low[i] - THING_PUSH_SLACK - eye[i]) / forward[i];
		b = (high[i] + THING_PUSH_SLACK - eye[i]) / forward[i];
#endif
		if (a > b)
		{
			const float swap = a;
			a = b;
			b = swap;
		}
		enter = a > enter ? a : enter;
		leave = b < leave ? b : leave;
	}
	if (enter > leave)
	{
		return qfalse;
	}
	// how far off its middle he looked: the point of his line of sight nearest the middle, within the box - across the push
	// only (along it a push turns nothing)
#ifdef SP_GAME
	for (int i = 0; i < 3; i++)
	{
#else
	for (i = 0; i < 3; i++)
	{
#endif
		const float at = eye[i] + forward[i] * ahead;
		off[i] = (at < low[i] ? low[i] : at > high[i] ? high[i] : at) - middle[i];
	}
#ifdef SP_GAME
	const float along = DotProduct(off, dv) / size;
	for (int i = 0; i < 3; i++)
	{
#else
	along = DotProduct(off, dv) / size;
	for (i = 0; i < 3; i++)
	{
#endif
		point[i] = middle[i] + THING_PUSH_LEVER * (off[i] - along * dv[i] / size);
	}
	MDP_Shove(n, dv, point, THING_PUSH_TURN);
	return qtrue;
}

// Who a body moved into - its top rising under his feet as it tips, a low one sliding in under them (his body in the physics
// starts THING_FEET_FREE over his feet) - is put up onto it, as a lift takes who stands on it: he stood in it, could not
// move and did not fall (DH 2026-12-11: "wenn Kiste auf Kiste steht und ich drauf stehe dann stuck ich"). Not by more than
// a step: one it went deeper into stays as he is.
static void Jolt_LiftOut(const gentity_t* ent)
{
#ifdef SP_GAME
	gentity_t* entity_list[32];
	vec3_t box_min = {}, box_max = {};
	for (int i = 0; i < 3; i++)
	{
#else
	int entity_list[32];
	vec3_t box_min = { 0 }, box_max = { 0 };
	int i = 0, e = 0, num = 0;
	for (i = 0; i < 3; i++)
	{
#endif
		box_min[i] = ent->SHR_currentOrigin[i] + ent->SHR_mins[i] - 1.0f;
		box_max[i] = ent->SHR_currentOrigin[i] + ent->SHR_maxs[i] + 1.0f;
	}
#ifdef SP_GAME
	const int num = gi.EntitiesInBox(box_min, box_max, entity_list, 32);
	for (int e = 0; e < num; e++)
	{
		gentity_t* who = entity_list[e];
		if (!who || who == ent || !who->inuse || !who->client || who->health <= 0)
		{
			continue;
		}
		const int mask = who->clipmask ? who->clipmask : MASK_PLAYERSOLID;
		trace_t tr;
#else
	num = trap->EntitiesInBox(box_min, box_max, entity_list, 32);
	for (e = 0; e < num; e++)
	{
		gentity_t* who = &g_entities[entity_list[e]];
		trace_t tr = { 0 };
		vec3_t above = { 0 };
		int mask = 0;
		if (who == ent || !who->inuse || !who->client || who->health <= 0)
		{
			continue;
		}
		mask = who->clipmask ? who->clipmask : MASK_PLAYERSOLID;
#endif
		SHR_Trace(&tr, who->SHR_currentOrigin, who->SHR_mins, who->SHR_maxs, who->SHR_currentOrigin, who->s.number, mask);
		if (!tr.startsolid || tr.entityNum != ent->s.number)
		{
			continue; // (not in it)
		}
#ifdef SP_GAME
		vec3_t above = {};
#endif
		VectorCopy(who->SHR_currentOrigin, above);
		above[2] += STEPSIZE;
		SHR_Trace(&tr, above, who->SHR_mins, who->SHR_maxs, who->SHR_currentOrigin, who->s.number, mask);
		if (tr.startsolid || tr.allsolid || tr.fraction >= 1.0f)
		{
			continue; // (no room over him, or in it deeper than a step)
		}
		VectorCopy(tr.endpos, who->client->ps.origin);
		VectorCopy(tr.endpos, who->SHR_currentOrigin);
		SHR_LinkEntity(who);
	}
}

#ifndef SP_GAME
extern const bgWeatherState_t* G_ServerWeather(void); // g_weather.c
#endif

// one game frame of a thing that is a body. qtrue: done here
static qboolean Jolt_Run(gentity_t* ent, thing_t* t)
{
	const int n = ent->s.number;
	joltMirror_t* m = &s_jolt[n];
#ifdef SP_GAME
	if (m->kind != JOLT_THING)
	{
		// from now on the physics moves it (an obstacle until now - with the mass the claim gave it now - or not in it
		// yet); what the map put on it is woken too, or it would hang in the air when this one goes
		MDP_Remove(n);
		// A loaded game's crate the physics had turned: its box as it lay (not the bigger upright one round it). At rest
		// then, it sleeps until something touches it - it does not fall in the frames before the body it lay on is a
		// ragdoll again (DH 2026-12-11, jp_sv3/4: it fell 4 units into his place, the ragdoll made in it threw it up 9).
		const qboolean turned = Jolt_HasTurnedBox(ent);
		const qboolean at_rest = turned && ent->s.pos.trType != TR_GRAVITY
			&& VectorLengthSquared(ent->s.pos.trDelta) < THING_REST_SPEED * THING_REST_SPEED ? qtrue : qfalse;
		if (!(turned ? MDP_AddTurnedBox(n, ent->currentOrigin, ent->currentAngles, ent->mins, ent->maxs, ent->s.userVec2, ent->s.userVec1,
			Thing_BodyMass(ent), at_rest ? 2 : 1) : MDP_AddBox(n, ent->currentOrigin, ent->currentAngles, ent->mins, ent->maxs,
				Thing_BodyMass(ent), 1)))
		{
			m->kind = JOLT_NONE;
			return qfalse;
		}
		Thing_WakeAbove(ent);
#else
	gentity_t* holder = NULL;
	vec3_t origin = { 0 }, angles = { 0 }, vel = { 0 }, mins = { 0 }, maxs = { 0 }, wind = { 0 };
	if (m->kind != JOLT_THING)
	{
		// from now on the physics moves it (an obstacle until now - with the mass the claim gave it now - or not in it
		// yet); what the map put on it is woken too, or it would hang in the air when this one goes
		MDP_Remove(n);
		// (one of the map's crates that stands turned: its box as it lies, as an obstacle's - Jolt_Obstacles)
		if (!(Jolt_HasTurnedBox(ent) ? MDP_AddTurnedBox(n, ent->r.currentOrigin, ent->r.currentAngles, ent->r.mins, ent->r.maxs,
			ent->s.userVec2, ent->s.userVec1, Thing_BodyMass(ent), 1) : MDP_AddBox(n, ent->r.currentOrigin, ent->r.currentAngles,
				ent->r.mins, ent->r.maxs, Thing_BodyMass(ent), 1)))
		{
			m->kind = JOLT_NONE;
			return qfalse;
		}
		Thing_WakeAbove(ent, 0);
#endif
		m->kind = JOLT_THING;
		m->stamp = ent->freetime;
#ifdef SP_GAME
		VectorCopy(ent->s.pos.trDelta, t->vel);
		if (ent->s.pos.trType == TR_STATIONARY)
		{
			VectorClear(t->vel);
			VectorClear(ent->s.pos.trDelta);
		}
		if (ent->s.pos.trType != TR_GRAVITY && !at_rest)
		{
			MDP_SetVelocity(n, t->vel);
		}
		// (one thrown - by a push just now, or in the air after a loaded game - gets its speed below, as a push: from rest,
		// so that where its sender looked turns it by all of the push)
	}

	// set going from outside (force push / pull, an explosion's toss): out of the hand, with the speed it was given
	if (ent->s.pos.trType == TR_GRAVITY || !VectorCompare(ent->s.pos.trDelta, t->vel))
	{
#else
		if (ent->s.pos.trType != TR_GRAVITY)
		{
			VectorClear(t->vel);
		}
	}

	// set going from outside (force push / pull - added to the speed in its trajectory -, an explosion's toss): out of
	// the hand, with the speed it was given
	if (ent->s.pos.trType == TR_GRAVITY || !VectorCompare(ent->s.pos.trDelta, vec3_origin))
	{
#endif
		if (t->holder != ENTITYNUM_NONE)
		{
			G_ThingLetGo(ent);
			t->thrownTime = level.time + THING_THROWN_TIME; // (the grip that still reaches for it does not catch it in the air)
		}
		if (ent->s.pos.trType == TR_GRAVITY)
		{
#ifdef SP_GAME
			EvaluateTrajectoryDelta(&ent->s.pos, level.time, t->vel);
		}
		else
		{
			VectorCopy(ent->s.pos.trDelta, t->vel);
#else
			BG_EvaluateTrajectoryDelta(&ent->s.pos, level.time, t->vel);
		}
		else
		{
			MDP_Get(n, origin, NULL, t->vel);
			VectorAdd(t->vel, ent->s.pos.trDelta, t->vel);
#endif
		}
		Thing_Pushed(ent, t);
		if (!Jolt_AimedPush(ent, t))
		{
			MDP_SetVelocity(n, t->vel);
		}
#ifdef SP_GAME
	}

	gentity_t* holder = nullptr;
#else
		ent->s.pos.trType = TR_INTERPOLATE;
		VectorClear(ent->s.pos.trDelta);
	}
#endif
	if (t->holder != ENTITYNUM_NONE)
	{
		holder = &g_entities[t->holder];
#ifdef SP_GAME
		if (level.time - t->holdTime > THING_HOLD_TIMEOUT || !holder->inuse || !holder->client || holder->health <= 0)
		{
#else
		if (level.time - t->holdTime > THING_HOLD_TIMEOUT || !Thing_MayHold(holder) || holder->health <= 0)
		{
#endif
			G_ThingLetGo(ent); // (the grip ended without a word: he died, he left)
			holder = NULL;
		}
	}
#ifdef SP_GAME
	// the wind (outside) takes along what flies or is held, the lighter the more. The engine gives its direction and whether
	// it gusts (over 1000), not its speed: a wind 400, a gust 1200.
	vec3_t wind = {};
	if ((holder || t->awake) && gi.WE_GetWindVector(wind, ent->currentOrigin) && VectorLengthSquared(wind) > 0.01f
		&& gi.WE_IsOutside(ent->currentOrigin))
	{
		VectorScale(wind, (gi.WE_GetWindGusting(ent->currentOrigin) ? 1200.0f : 400.0f) / Thing_Mass(ent), wind);
	}
	else
	{
		VectorClear(wind);
	}
	if (holder)
	{
		// to where the holder wants it, the heavier the slower; it does not fall and hardly turns while held
		vec3_t centre = {}, to = {}, want = {};
		MDP_GetCentre(n, centre);
		for (int i = 0; i < 3; i++)
		{
			to[i] = t->holdTo[i] + 0.5f * (ent->mins[i] + ent->maxs[i]);
		}
		VectorSubtract(to, centre, want);
		VectorScale(want, THING_HOLD_PULL, want);
		float most = THING_HOLD_SPEED * 100.0f / Thing_Mass(ent);
#else
	// the wind (outside) takes along what flies or is held, the lighter the more
	if (holder || t->awake)
	{
		const float speed = BG_WeatherWindAt(G_ServerWeather(), level.time, ent->r.currentOrigin, wind);
		if (speed > 1.0f && BG_WeatherPointOutside(ent->r.currentOrigin, ent->s.number))
		{
			VectorScale(wind, speed / Thing_Mass(ent), wind);
		}
		else
		{
			VectorClear(wind);
		}
	}
	if (holder)
	{
		// to where the holder wants it, the heavier the slower; it does not fall and hardly turns while held
		vec3_t want = { 0 };
		float most = THING_HOLD_SPEED * 100.0f / Thing_Mass(ent), speed = 0.0f;
		MDP_Get(n, origin, NULL, NULL);
		VectorSubtract(t->holdTo, origin, want);
		VectorScale(want, THING_HOLD_PULL, want);
#endif
		most = most > THING_HOLD_SPEED ? THING_HOLD_SPEED : most < 150.0f ? 150.0f : most;
#ifdef SP_GAME
		const float speed = VectorLength(want);
#else
		speed = VectorLength(want);
#endif
		if (speed > most)
		{
			VectorScale(want, most / speed, want);
		}
		VectorMA(want, THING_WIND_HELD, wind, want); // (it sways in the hand)
#ifdef SP_GAME
		// A hand has a most force: its speed changes by at most THING_HOLD_ACCEL a second. (Set outright every frame it was
		// driven into a wall with up to 500 units / s each frame and pressed there it shook and knocked - DH 2026-12-10:
		// "wenn ich dauerhaft die kiste dagegen druecke dann shaked sie ... und gibt dauerhaft sound von sich".)
		vec3_t place = {}, had = {}, change = {};
		MDP_Get(n, place, nullptr, had);
		VectorSubtract(want, had, change);
#else
		// A hand has a most force: its speed changes by at most THING_HOLD_ACCEL a second. (Set outright every frame it was
		// driven into a wall with up to 500 units / s each frame and pressed there it shook and knocked - DH 2026-12-10.)
		{
			vec3_t had = { 0 }, change = { 0 };
#endif
		const float most_change = THING_HOLD_ACCEL * (level.time - level.previousTime) * 0.001f;
#ifdef SP_GAME
		const float change_length = VectorLength(change);
		if (change_length > most_change)
		{
			VectorScale(change, most_change / change_length, change);
		}
		VectorAdd(had, change, want);
#else
			float change_length = 0.0f;
			MDP_Get(n, origin, NULL, had);
			VectorSubtract(want, had, change);
			change_length = VectorLength(change);
			if (change_length > most_change)
			{
				VectorScale(change, most_change > 0.0f ? most_change / change_length : 0.0f, change);
			}
			VectorAdd(had, change, want);
		}
#endif
		MDP_SetGravityFactor(n, 0.0f);
		MDP_SetVelocity(n, want);
		MDP_ScaleSpin(n, powf(0.7f, (level.time - level.previousTime) * 0.06f)); // (to 0.7 each 60th of a second: by the frame
		// it was a turn stopped twice as fast at 120 fps as at 60, and in MP by the server's frames)
	}
	else
	{
		MDP_SetGravityFactor(n, 1.0f);
		if (!VectorCompare(wind, vec3_origin))
		{
			VectorScale(wind, THING_WIND * (level.time - level.previousTime) * 0.001f, wind);
			MDP_AddVelocity(n, wind);
		}
	}

#ifdef SP_GAME
	// where it is now, how it is turned, the box round it
	vec3_t origin = {}, angles = {}, vel = {}, mins = {}, maxs = {};
#endif

	// where it is now, how it is turned, the box round it (to the clients too: CG_ThingBox)
	MDP_Get(n, origin, angles, vel);
	MDP_GetBounds(n, mins, maxs);
	if (origin[2] < -65536.0f)
	{
		MDP_MakeDynamic(n, 0); // (out of the world: it stays where it fell to)
	}
	VectorCopy(origin, ent->SHR_currentOrigin);
	VectorCopy(angles, ent->SHR_currentAngles);
	VectorCopy(mins, ent->SHR_mins);
	VectorCopy(maxs, ent->SHR_maxs);
#ifndef SP_GAME
	VectorCopy(mins, ent->s.origin2);
	VectorCopy(maxs, ent->s.angles2);
#endif
	// and its box as it lies, for the engine's traces (qcommon/q_turnedbox.h): who stands on it stands on its top aslant,
	// not on the upright box round it - that grew over his feet when it tipped by a hair, and he stuck in it
	if (!MDP_GetBox(n, ent->s.userVec2, ent->s.userVec1))
	{
		VectorClear(ent->s.userVec1);
		VectorClear(ent->s.userVec2);
	}
	t->awake = holder || MDP_Awake(n) ? qtrue : qfalse;
#ifdef SP_GAME
	if (t->awake)
	{
		VectorCopy(vel, t->vel);
		VectorCopy(origin, ent->s.pos.trBase);
		VectorCopy(vel, ent->s.pos.trDelta); // (not drawn from; what it hits reads its speed here)
#else
	VectorCopy(vel, t->vel);
	if (t->awake)
	{
		VectorCopy(origin, ent->s.pos.trBase);
		VectorClear(ent->s.pos.trDelta); // (the clients go from snapshot to snapshot)
		if (ent->s.pos.trType != TR_INTERPOLATE)
		{
#endif
		ent->s.pos.trType = TR_INTERPOLATE;
		ent->s.pos.trTime = level.time;
		ent->s.pos.trDuration = 0;
#ifndef SP_GAME
		}
#endif
		VectorCopy(angles, ent->s.apos.trBase);
		VectorClear(ent->s.apos.trDelta);
		ent->s.apos.trType = TR_INTERPOLATE;
		ent->s.apos.trTime = level.time;
		ent->s.apos.trDuration = 0;
	}
	else
	{
		VectorClear(t->vel);
		G_SetOrigin(ent, origin);
		G_SetAngles(ent, angles);
	}
#ifndef SP_GAME
	if (ent->r.linked)
	{
#endif
	SHR_LinkEntity(ent);
	if (t->awake)
	{
		Jolt_LiftOut(ent);
	}
#ifndef SP_GAME
	}
#endif
	Thing_ModelScript(ent);
	return qtrue;
}

// an explosion near a thing (G_RadiusDamage, after its damage): with g_thingPhysics 2 the thing is thrown - harder the
// nearer and the lighter, as a player's knockback - and turned, as the blast takes it at the side that faces it. (The
// engine's knockback does not move a thing at rest; the speed it gave one in motion is this one.)
void G_ThingBlast(gentity_t* ent, const vec3_t origin, const float points)
{
#ifndef SP_GAME
	thing_t* t = NULL;
	vec3_t middle = { 0 }, dir = { 0 }, hit = { 0 };
	float speed = 0.0f;
	int i = 0;
#endif
	if (!ent || !ent->inuse || ent->client || ent->s.eType == ET_ITEM || points <= 0.0f || !Jolt_On() || !G_ThingClaim(ent))
	{
		return;
	}
#ifdef SP_GAME
	thing_t* t = &s_things[ent->s.number];
#else
	t = &s_things[ent->s.number];
#endif
	if (s_jolt[ent->s.number].kind != JOLT_THING && !Jolt_Run(ent, t))
	{
		return;
	}
	if (t->holder != ENTITYNUM_NONE)
	{
		G_ThingLetGo(ent); // (torn out of the hand)
		t->thrownTime = level.time + THING_THROWN_TIME;
	}
#ifdef SP_GAME
	vec3_t middle = {}, dir = {}, hit = {};
	G_ThingMiddle(ent, middle);
	for (int i = 0; i < 3; i++)
	{
#else
	G_ThingMiddle(ent, middle);
	for (i = 0; i < 3; i++)
	{
#endif
		const float low = ent->SHR_currentOrigin[i] + ent->SHR_mins[i], high = ent->SHR_currentOrigin[i] + ent->SHR_maxs[i];
		hit[i] = origin[i] < low ? low : origin[i] > high ? high : origin[i]; // (the point of it nearest to the blast)
	}
	VectorSubtract(middle, origin, dir);
	dir[2] += 24.0f; // (as G_RadiusDamage: a little up)
	VectorNormalize(dir);
#ifdef SP_GAME
	float speed = g_knockback->value * points / Thing_Mass(ent) * 0.8f;
#else
	speed = g_knockback.value * points / Thing_Mass(ent) * 0.8f;
#endif
	speed = speed > THING_BLAST_SPEED ? THING_BLAST_SPEED : speed;
	VectorScale(dir, speed, dir);
	MDP_Kick(ent->s.number, dir, hit);
#ifdef SP_GAME
	VectorCopy(t->vel, ent->s.pos.trDelta); // (not a push for Jolt_Run: the knockback's speed is left out)
	ent->s.pos.trType = TR_INTERPOLATE;
	Thing_WakeAbove(ent);
#else
	VectorClear(ent->s.pos.trDelta); // (not a push for Jolt_Run: the knockback's speed is left out)
	ent->s.pos.trType = TR_INTERPOLATE;
	Thing_WakeAbove(ent, 0);
#endif
}

// One of the map's own crates at the point a shot or a blade landed on ('normal': of the face it met - a little in from
// there is inside its box, not in the floor or the wall beside it): it becomes a thing. No such crate there: nothing.
static gentity_t* Thing_StaticWakeAt(const vec3_t at, const vec3_t normal)
{
	vec3_t in = { 0 };
#ifndef SP_GAME
	int i = 0, k = 0;
#endif
	VectorMA(at, -THING_HIT_INSIDE, normal, in);
#ifdef SP_GAME
	for (int i = 0; i < s_numStatics; i++)
	{
#else
	for (i = 0; i < s_numStatics; i++)
	{
#endif
		const mapStatic_t* st = &s_statics[i];
		if (!st->apart || st->woken)
		{
			continue;
		}
#ifdef SP_GAME
		int k = 0;
		for (; k < 3; k++)
		{
#else
		for (k = 0; k < 3; k++)
		{
#endif
			if (in[k] < st->mins[k] || in[k] > st->maxs[k])
			{
				break;
			}
		}
		if (k == 3)
		{
			return Thing_StaticWake(i);
		}
	}
	return NULL;
}

// A hit lands on a thing (g_thingPhysics 2) - the team 2026-12-13: "physics objects also lack saber interaction"; DH: the
// blasters too. It is knocked the way the hit goes, by the hit's damage and the thing's weight as a player's knockback
// - a part of it: a bolt nudges a crate, throwing it is the explosion's (G_ThingBlast) -, and turned as the hit takes it
// off its middle. 'other' is what the trace met; the world: the map's own crate there becomes a thing first. 'pause':
// no second knock within so many ms (a blade is in it for several frames of one swing). Not one held in a hand or a grip.
static qboolean Thing_Knock(gentity_t* other, const vec3_t at, const vec3_t normal, const vec3_t dir, const float points,
	const int pause)
{
#ifndef SP_GAME
	thing_t* t = NULL;
	vec3_t dv = { 0 };
	float speed = 0.0f;
	int n = 0;
#endif
	if (points <= 0.0f || !Jolt_On())
	{
		return qfalse;
	}
	if (!other || other == &g_entities[ENTITYNUM_WORLD])
	{
		other = Thing_StaticWakeAt(at, normal);
	}
	if (!other || !other->inuse || other->client || !G_ThingBlastable(other) || !G_ThingClaim(other))
	{
		return qfalse;
	}
#ifdef SP_GAME
	const int n = other->s.number;
	thing_t* t = &s_things[n];
	if (s_knockTime[n] > level.time + pause)
	{
		s_knockTime[n] = 0; // (from a game played before this one was loaded)
	}
#else
	n = other->s.number;
	t = &s_things[n];
#endif
	if (t->holder != ENTITYNUM_NONE || (pause && level.time < s_knockTime[n]))
	{
		return qfalse;
	}
#ifdef SP_GAME
	vec3_t dv = {};
#endif
	VectorCopy(dir, dv);
	if (VectorNormalize(dv) < 0.001f || (s_jolt[n].kind != JOLT_THING && !Jolt_Run(other, t)))
	{
		return qfalse;
	}
#ifdef SP_GAME
	float speed = g_knockback->value * points / Thing_Mass(other) * THING_HIT_PUSH;
#else
	speed = g_knockback.value * points / Thing_Mass(other) * THING_HIT_PUSH;
#endif
	speed = speed > THING_HIT_SPEED ? THING_HIT_SPEED : speed;
	VectorScale(dv, speed, dv);
	MDP_Shove(n, dv, at, THING_HIT_TURN);
#ifdef SP_GAME
	VectorCopy(t->vel, other->s.pos.trDelta); // (not a push for Jolt_Run, as G_ThingBlast)
	other->s.pos.trType = TR_INTERPOLATE;
	Thing_WakeAbove(other);
#else
	VectorClear(other->s.pos.trDelta); // (not a push for Jolt_Run, as G_ThingBlast)
	other->s.pos.trType = TR_INTERPOLATE;
	Thing_WakeAbove(other, 0);
#endif
	s_knockTime[n] = level.time + pause;
	return qtrue;
}

// a shot landed on 'other' at 'at', going 'dir', with this much damage
void G_ThingShot(gentity_t* other, const vec3_t at, const vec3_t normal, const vec3_t dir, const float points)
{
	Thing_Knock(other, at, normal, dir, points, 0);
}

// a blade that strikes went into 'other' at 'at', moving 'dir': one knock a swing
// Where a line ('from' to 'to') enters a box: the part of the way there (0: it starts inside); -1: it misses it.
static float Thing_LineIntoBox(const vec3_t from, const vec3_t to, const vec3_t mins, const vec3_t maxs)
{
	float enter = 0.0f, leave = 1.0f;
#ifdef SP_GAME
	for (int k = 0; k < 3; k++)
	{
		const float way = to[k] - from[k];
#else
	int k = 0;
	for (k = 0; k < 3; k++)
	{
		const float way = to[k] - from[k];
		float a = 0.0f, b = 0.0f;
#endif
		if (fabsf(way) < 1.0e-6f)
		{
			if (from[k] < mins[k] || from[k] > maxs[k])
			{
				return -1.0f;
			}
			continue;
		}
#ifdef SP_GAME
		float a = (mins[k] - from[k]) / way, b = (maxs[k] - from[k]) / way;
#else
		a = (mins[k] - from[k]) / way;
		b = (maxs[k] - from[k]) / way;
#endif
		if (a > b)
		{
			const float swap = a;
			a = b;
			b = swap;
		}
		enter = a > enter ? a : enter;
		leave = b < leave ? b : leave;
	}
	return enter <= leave ? enter : -1.0f;
}

// A blade that strikes - from 'base' to 'tip', going 'swing': of the things and of the map's own crates it reaches into,
// the one nearest its hilt is knocked the way the blade goes (a crate of the map becomes a thing first). By the blade's
// line, not by the traces the saber's damage makes: at a crate he stands at they start in solid and say nothing of it
// (jp_th_sp5: two blows at a crate he stood at, none felt).
void G_ThingSaberBlade(const gentity_t* self, const vec3_t base, const vec3_t tip, const vec3_t swing)
{
#ifdef SP_GAME
	if (g_thingPhysics->integer != 2 || !Jolt_On())
	{
		return;
	}
	gentity_t* hit = nullptr;
	float nearest = 2.0f;
	int hit_static = -1;
	for (int i = 0; i < s_numStatics; i++)
	{
		const mapStatic_t* st = &s_statics[i];
		if (!st->apart || st->woken)
		{
			continue;
		}
		const float part = Thing_LineIntoBox(base, tip, st->mins, st->maxs);
#else
	int entity_list[64];
	vec3_t box_min = { 0 }, box_max = { 0 }, at = { 0 }, way = { 0 }, away = { 0 };
	gentity_t* hit = NULL;
	float nearest = 2.0f;
	int i = 0, num = 0, hit_static = -1;
	if (g_thingPhysics.integer != 2 || !Jolt_On())
	{
		return;
	}
	for (i = 0; i < s_numStatics; i++)
	{
		const mapStatic_t* st = &s_statics[i];
		float part = 0.0f;
		if (!st->apart || st->woken)
		{
			continue;
		}
		part = Thing_LineIntoBox(base, tip, st->mins, st->maxs);
#endif
		if (part >= 0.0f && part < nearest)
		{
			nearest = part;
			hit_static = i;
		}
	}
#ifdef SP_GAME
	gentity_t* entity_list[64];
	vec3_t box_min = {}, box_max = {};
	for (int i = 0; i < 3; i++)
	{
#else
	for (i = 0; i < 3; i++)
	{
#endif
		box_min[i] = base[i] < tip[i] ? base[i] : tip[i];
		box_max[i] = base[i] > tip[i] ? base[i] : tip[i];
	}
#ifdef SP_GAME
	const int num = gi.EntitiesInBox(box_min, box_max, entity_list, 64);
	for (int i = 0; i < num; i++)
	{
		gentity_t* other = entity_list[i];
		if (!other || other == self || !other->inuse || other->client || !G_ThingBlastable(other))
		{
			continue;
		}
		const float part = Thing_LineIntoBox(base, tip, other->absmin, other->absmax);
#else
	num = trap->EntitiesInBox(box_min, box_max, entity_list, 64);
	for (i = 0; i < num; i++)
	{
		gentity_t* other = &g_entities[entity_list[i]];
		float part = 0.0f;
		if (other == self || !other->inuse || other->client || !G_ThingBlastable(other))
		{
			continue;
		}
		part = Thing_LineIntoBox(base, tip, other->r.absmin, other->r.absmax);
#endif
		if (part >= 0.0f && part < nearest)
		{
			nearest = part;
			hit = other;
			hit_static = -1;
		}
	}
	if (hit_static >= 0)
	{
		hit = Thing_StaticWake(hit_static);
	}
	if (!hit)
	{
		return;
	}
#ifdef SP_GAME
	vec3_t at = {};
	for (int i = 0; i < 3; i++)
	{
#else
	for (i = 0; i < 3; i++)
	{
#endif
		at[i] = base[i] + nearest * (tip[i] - base[i]);
	}
#ifdef SP_GAME
	// the way the blade goes, and a little away from him - and not mostly down: a chop from above only pressed it into
	// the floor, and nothing was seen of the blow (jp_th_mp5)
	vec3_t way = {}, away = {};
#endif
	// the way the blade goes, and a little away from him - and not mostly down: a chop from above only pressed it into
	// the floor, and nothing was seen of the blow (jp_th_mp5)
	VectorCopy(swing, way);
	G_ThingMiddle(hit, away);
	VectorSubtract(away, self->SHR_currentOrigin, away);
	away[2] = 0.0f;
	if (VectorNormalize(way) > 0.001f && VectorNormalize(away) > 0.001f)
	{
		// (never toward him: a blade on its way back drew the crate at him - jp_th_mp6)
		const float toward = -DotProduct(way, away);
		if (toward > 0.0f)
		{
			VectorMA(way, toward, away, way);
		}
		VectorMA(way, THING_SABER_AWAY, away, way);
		VectorNormalize(way);
	}
	if (way[2] < -THING_SABER_DOWN)
	{
		way[2] = -THING_SABER_DOWN;
	}
	Thing_Knock(hit, at, vec3_origin, way, THING_SABER_POINTS, THING_SABER_PAUSE);
}

#ifdef SP_GAME
// A blade that strikes met a wall of the map at 'at' (the saber's own trace; it bounces off it): if that wall is one of
// the map's own crates, the crate is knocked away from him. (The blade's line alone does not say it: the saber's trace
// finds the crate's edge beside the hilt and turns the blade back before its line has reached into the crate -
// jp_th_sp11: of two blows at a crate he stood at, one was not felt.)
void G_ThingSaberWall(const gentity_t* self, const vec3_t at)
{
	if (g_thingPhysics->integer != 2 || !Jolt_On())
	{
		return;
	}
	for (int i = 0; i < s_numStatics; i++)
	{
		const mapStatic_t* st = &s_statics[i];
		if (!st->apart || st->woken
			|| at[0] < st->mins[0] - THING_SABER_NEAR || at[0] > st->maxs[0] + THING_SABER_NEAR
			|| at[1] < st->mins[1] - THING_SABER_NEAR || at[1] > st->maxs[1] + THING_SABER_NEAR
			|| at[2] < st->mins[2] - THING_SABER_NEAR || at[2] > st->maxs[2] + THING_SABER_NEAR)
		{
			continue;
		}
		gentity_t* hit = Thing_StaticWake(i);
		if (hit)
		{
			vec3_t away = {};
			G_ThingMiddle(hit, away);
			VectorSubtract(away, self->currentOrigin, away);
			away[2] = 0.0f;
			if (VectorNormalize(away) > 0.001f)
			{
				Thing_Knock(hit, at, vec3_origin, away, THING_SABER_POINTS, THING_SABER_PAUSE);
			}
		}
		return;
	}
}

qboolean G_ThingRun(gentity_t* ent)
{
	Thing_Cvars();
	if (g_thingPhysics->integer == 2 && !ent->client && s_joltFrameTime != level.time)
	{
#else
// one server frame of a thing. qtrue: it was moved here, the frame's usual run of the entity is left out
qboolean G_ThingRun(gentity_t* ent)
{
	thing_t* t = NULL;
	gentity_t* holder = NULL;
	float frame = 0.0f, left = 0.0f, was_up = 0.0f;
	qboolean is_item = qfalse;
	vec3_t old_origin = { 0 }, move = { 0 }, ride_from = { 0 };
	int bump = 0;
	int stack[THING_STACK_MAX] = { 0 }, stack_contents[THING_STACK_MAX] = { 0 }, stack_count = 1;

	if (g_thingPhysics.integer == 2 && !ent->client && s_joltFrameTime != level.time)
	{
#endif
		s_joltFrameTime = level.time;
		Jolt_Frame(); // (once a frame, before the first thing: the physics world goes on)
	}
#ifdef SP_GAME
	if (!g_thingPhysics->integer || ent->client)
	{
		return qfalse;
	}
	thing_t* t = Thing_Get(ent);
	if (!t)
	{
		// thrown by force push / pull (wp_saber.cpp gives it a speed and TR_GRAVITY): from here on it is ours. And after a
		// loaded game: what was in the air when it was saved - and, with g_thingPhysics 2, every thing the physics had
		// turned (its angles are still drawn from one frame to the next): its own fall (G_RunObject) would stand it up.
		if ((ent->forcePushTime > level.time && ent->s.pos.trType == TR_GRAVITY || ent->s.pos.trType == TR_INTERPOLATE
			&& ent->s.eType != ET_MISSILE || ent->s.apos.trType == TR_INTERPOLATE && ent->s.eType != ET_MISSILE
			&& ent->s.eType != ET_ITEM && Jolt_On()) && G_ThingClaim(ent))
		{
			t = &s_things[ent->s.number];
			if (ent->s.pos.trType == TR_INTERPOLATE)
			{
				Thing_Wake(ent, t);
			}
#else
	if (!g_thingPhysics.integer || ent->client)
	{
		return qfalse;
	}
	t = Thing_Get(ent);
	if (!t)
	{
		// a model that falls, thrown by force push / pull (w_force.c gives it a speed and a falling trajectory): from
		// here on it is ours, as in SP - it comes to rest on other things and other things on it
		if (ent->s.eType != ET_ITEM && ent->forcePushTime > level.time && ent->s.pos.trType == TR_GRAVITY && G_ThingClaim(ent))
		{
			t = &s_things[ent->s.number];
#endif
		}
		else
		{
			return qfalse;
		}
	}
	if (G_ThingKind(ent) == THING_NONE)
	{
		// picked up, broken, hidden by a script: no thing any more. What stood on it falls.
		if (!(ent->s.eFlags & EF_NODRAW))
		{
#ifdef SP_GAME
			Thing_WakeAbove(ent);
		}
		if (t->awake && ent->s.pos.trType == TR_INTERPOLATE)
		{
#else
			Thing_WakeAbove(ent, 0);
		}
		if (ent->s.eType == ET_ITEM && ent->item && !(ent->flags & FL_DROPPED_ITEM) && !ent->freeAfterEvent
			&& ent->s.eFlags & (EF_NODRAW | EF_ITEMPLACEHOLDER))
		{
			// a map's item, picked up where it was carried to: it comes back in its place
			Thing_ItemHome(ent);
		}
		else if (t->awake && ent->s.pos.trType == TR_INTERPOLATE)
		{
#endif
			if (ent->SHR_svFlags & SVF_BROKEN && !t->grounded)
			{
				// broken in the air: what is left of it lies on the floor under it
#ifdef SP_GAME
				trace_t tr;
#else
				trace_t tr = { 0 };
#endif
				vec3_t below = { 0 };
				VectorCopy(ent->SHR_currentOrigin, below);
				below[2] -= 4096.0f;
				SHR_Trace(&tr, ent->SHR_currentOrigin, ent->SHR_mins, ent->SHR_maxs, below, ent->s.number, MASK_SOLID);
				if (!tr.allsolid && tr.fraction < 1.0f)
				{
					VectorCopy(tr.endpos, ent->SHR_currentOrigin);
				}
			}
			G_SetOrigin(ent, ent->SHR_currentOrigin); // (it stays where it is)
#ifndef SP_GAME
			if (ent->r.linked)
			{
#endif
			SHR_LinkEntity(ent);
		}
#ifndef SP_GAME
		}
#endif
		memset(t, 0, sizeof * t); // (the holder's note stays: his grip ends on something that was a thing - G_ThingGripEnd)
		if (s_jolt[ent->s.number].kind == JOLT_THING)
		{
			Jolt_Forget(ent->s.number);
		}
		return qfalse;
	}
#ifdef SP_GAME
	const float frame = (level.time - level.previousTime) * 0.001f;
	const qboolean is_item = ent->s.eType == ET_ITEM ? qtrue : qfalse;
#else
	frame = (level.time - level.previousTime) * 0.001f;
	if (frame < 0.0f || frame > 0.2f)
	{
		frame = 0.0f; // (a restart, a long stall: no move this frame)
	}
	is_item = ent->s.eType == ET_ITEM ? qtrue : qfalse;
#endif
	if (!is_item && Jolt_On() && Jolt_Run(ent, t))
	{
		return qtrue; // (g_thingPhysics 2: a rigid body)
	}

#ifdef SP_GAME
	vec3_t ride_from = {};
#endif
	VectorCopy(ent->SHR_currentOrigin, ride_from); // (its speed - for what stands on it - counts the way a lift takes it)
	if (!is_item && Thing_Ride(ent, t) && (!ent->inuse || G_ThingKind(ent) == THING_NONE))
	{
		return qtrue; // (crushed)
	}

	if (!t->awake)
	{
		if (ent->s.pos.trType == TR_GRAVITY)
		{
			// somebody else set it going (force push / pull, an explosion's toss)
#ifdef SP_GAME
			EvaluateTrajectoryDelta(&ent->s.pos, level.time, t->vel);
#else
			BG_EvaluateTrajectoryDelta(&ent->s.pos, level.time, t->vel);
#endif
			Thing_Pushed(ent, t);
			t->awake = qtrue;
			t->grounded = qfalse;
			t->groundEnt = ENTITYNUM_NONE;
			t->quiet = 0;
			if (is_item)
			{
				// what stood on it stays on it - lifted with it, taken along by the friction between them (it slides off
				// behind when it is pushed out from under it); what lay on a pick-up item stays behind
#ifdef SP_GAME
				Thing_WakeAbove(ent);
			}
		}
		else if (level.time >= t->checkTime)
		{
			t->checkTime = level.time + THING_CHECK_TIME;
			trace_t tr;
			vec3_t below = {};
#else
				Thing_WakeAbove(ent, 0);
			}
		}
		else if (level.time >= t->checkTime)
		{
			trace_t tr = { 0 };
			vec3_t below = { 0 };
			t->checkTime = level.time + THING_CHECK_TIME;
#endif
			VectorCopy(ent->SHR_currentOrigin, below);
			below[2] -= 1.0f;
			Thing_Trace(&tr, ent, ent->SHR_currentOrigin, below);
			if (tr.fraction >= 1.0f && !tr.startsolid && !tr.allsolid && SHR_CVAR(g_gravity).value > 0)
			{
				Thing_Wake(ent, t); // its support is gone
			}
			else if (tr.fraction < 1.0f && !tr.startsolid)
			{
				t->groundEnt = tr.entityNum;
			}
		}
		if (!t->awake)
		{
			if (is_item)
			{
				return qfalse; // (G_RunItem: its think)
			}
			Thing_ModelScript(ent);
			return qtrue; // (a model's own think would drop it through the things under it)
		}
	}
#ifdef SP_GAME
	else if (ent->s.pos.trType == TR_GRAVITY || !VectorCompare(ent->s.pos.trDelta, t->vel))
	{
#else
	else if (ent->s.pos.trType == TR_GRAVITY || !VectorCompare(ent->s.pos.trDelta, vec3_origin))
	{
#endif
		// pushed or pulled while it moved or was held (the force code adds to the speed in its trajectory; it makes the
		// trajectory a fall only if the thing was at rest): out of the hand, with the speed it was given. What stands on
		// it stays on it (only the friction takes it along).
		if (t->holder != ENTITYNUM_NONE)
		{
			G_ThingLetGo(ent);
			t->thrownTime = level.time + THING_THROWN_TIME; // (the grip that still reaches for it does not catch it in the air)
		}
		if (ent->s.pos.trType == TR_GRAVITY)
		{
#ifdef SP_GAME
			EvaluateTrajectoryDelta(&ent->s.pos, level.time, t->vel);
		}
		else
		{
			VectorCopy(ent->s.pos.trDelta, t->vel);
#else
			BG_EvaluateTrajectoryDelta(&ent->s.pos, level.time, t->vel);
		}
		else
		{
			VectorAdd(t->vel, ent->s.pos.trDelta, t->vel); // (its own speed is not kept in the trajectory here)
#endif
		}
		Thing_Pushed(ent, t);
		t->grounded = qfalse;
		t->groundEnt = ENTITYNUM_NONE;
		t->quiet = 0;
		if (is_item)
		{
			// what stood on it stays on it - lifted with it, taken along by the friction between them (it slides off
			// behind when it is pushed out from under it); what lay on a pick-up item stays behind
#ifdef SP_GAME
			Thing_WakeAbove(ent);
		}
	}

	gentity_t* holder = nullptr;
#else
			Thing_WakeAbove(ent, 0);
		}
	}
#endif
	if (t->holder != ENTITYNUM_NONE)
	{
		holder = &g_entities[t->holder];
#ifdef SP_GAME
		if (level.time - t->holdTime > THING_HOLD_TIMEOUT || !holder->inuse || !holder->client || holder->health <= 0)
		{
#else
		if (level.time - t->holdTime > THING_HOLD_TIMEOUT || !Thing_MayHold(holder) || holder->health <= 0)
		{
#endif
			G_ThingLetGo(ent); // (the grip ended without a word)
			holder = NULL;
		}
	}

	// a model takes along what stands on it
#ifdef SP_GAME
	int stack[THING_STACK_MAX] = {}, stack_contents[THING_STACK_MAX] = {};
	stack[0] = ent->s.number;
	const int stack_count = is_item ? 1 : Thing_Riders(ent, stack, 1, THING_STACK_MAX, 0);

	if (holder)
	{
		// to where the holder wants it, the heavier the slower (all of the stack weighs)
		vec3_t want = {};
		VectorSubtract(t->holdTo, ent->currentOrigin, want);
		VectorScale(want, THING_HOLD_PULL, want);
		float mass = Thing_Mass(ent);
		for (int rider = 1; rider < stack_count; rider++)
		{
#else
	stack[0] = ent->s.number;
	stack_count = is_item ? 1 : Thing_Riders(ent, stack, 1, THING_STACK_MAX, 0);

	if (holder)
	{
		// to where the holder wants it, the heavier the slower (all of the stack weighs)
		vec3_t want = { 0 };
		float mass = Thing_Mass(ent), most = 0.0f, speed = 0.0f;
		int rider = 0;
		for (rider = 1; rider < stack_count; rider++)
		{
#endif
			mass += Thing_Mass(&g_entities[stack[rider]]);
		}
#ifdef SP_GAME
		float most = THING_HOLD_SPEED * 100.0f / mass;
#else
		most = THING_HOLD_SPEED * 100.0f / mass;
		VectorSubtract(t->holdTo, ent->r.currentOrigin, want);
		VectorScale(want, THING_HOLD_PULL, want);
#endif
		most = most > THING_HOLD_SPEED ? THING_HOLD_SPEED : most < 150.0f ? 150.0f : most;
#ifdef SP_GAME
		const float speed = VectorLength(want);
#else
		speed = VectorLength(want);
#endif
		if (speed > most)
		{
			VectorScale(want, most / speed, want);
		}
		VectorCopy(want, t->vel);
		t->grounded = qfalse;
	}
	else
	{
#ifdef SP_GAME
		if (t->grounded)
		{
			// friction - against the speed of what it stands on: on a thing in motion it is taken along by the friction
			// between them, as far as it reaches (the rest of the way it slides on it)
			vec3_t under = {};
			float press = 1.0f;
			Thing_Under(t, under, &press);
			const float slide_x = t->vel[0] - under[0], slide_y = t->vel[1] - under[1];
			const float speed = sqrtf(slide_x * slide_x + slide_y * slide_y);
			const float less = THING_FRICTION * press * frame;
#else
		float speed = 0.0f;
		if (t->grounded)
		{
			// friction - against the speed of what it stands on: on a thing in motion it is taken along by the friction
			// between them, as far as it reaches (the rest of the way it slides on it)
			vec3_t under = { 0 };
			float press = 1.0f, slide_x = 0.0f, slide_y = 0.0f, less = 0.0f;
			Thing_Under(t, under, &press);
			slide_x = t->vel[0] - under[0];
			slide_y = t->vel[1] - under[1];
			speed = sqrtf(slide_x * slide_x + slide_y * slide_y);
			less = THING_FRICTION * press * frame;
#endif
			if (speed <= less)
			{
				t->vel[0] = under[0];
				t->vel[1] = under[1];
			}
			else
			{
				t->vel[0] = under[0] + slide_x * (speed - less) / speed;
				t->vel[1] = under[1] + slide_y * (speed - less) / speed;
			}
			t->vel[2] = 0.0f;
		}
		else if (SHR_CVAR(g_gravity).value > 0)
		{
			t->vel[2] -= SHR_CVAR(g_gravity).value * frame;
		}
#ifdef SP_GAME
		const float speed = VectorLength(t->vel);
#else
		speed = VectorLength(t->vel);
#endif
		if (speed > THING_MAX_SPEED)
		{
			VectorScale(t->vel, THING_MAX_SPEED / speed, t->vel);
		}
	}

#ifdef SP_GAME
	// the move, in up to three pieces: stopped by a floor, turned by a wall
	vec3_t old_origin = {};
#endif

	// the move, in up to three pieces: stopped by a floor, turned by a wall
	VectorCopy(ent->SHR_currentOrigin, old_origin);
#ifdef SP_GAME
	float left = frame;
#else
	left = frame;
#endif
	Thing_Aside(stack + 1, stack_count - 1, stack_contents + 1, qtrue); // (what stands on it does not stop it)
#ifdef SP_GAME
	for (int bump = 0; bump < 3 && left > 0.0f; bump++)
	{
		vec3_t to = {};
		trace_t tr;
#else
	for (bump = 0; bump < 3 && left > 0.0f; bump++)
	{
		vec3_t to = { 0 };
		trace_t tr = { 0 };
		float into = 0.0f, away = 0.0f;
		gentity_t* other = NULL;
		vec3_t other_speed = { 0 };
#endif
		VectorMA(ent->SHR_currentOrigin, left, t->vel, to);
		if (VectorCompare(to, ent->SHR_currentOrigin))
		{
			break;
		}
		Thing_Trace(&tr, ent, ent->SHR_currentOrigin, to);
		if (tr.allsolid)
		{
#ifdef SP_GAME
			if (holder || ent->flags & FL_FORCE_PULLABLE_ONLY)
			{
				// it stands in something (an ammo rack's items do from the start; pressed into a corner it can end up
				// so): free to come out of it towards where it is wanted, not further in
				trace_t out;
#else
			if (holder)
			{
				// it stands in something (pressed into a corner it can end up so): free to come out of it towards
				// where it is wanted, not further in
				trace_t out = { 0 };
#endif
				SHR_Trace(&out, to, ent->SHR_mins, ent->SHR_maxs, to, ent->s.number, Thing_Mask(ent));
				if (!out.startsolid && !out.allsolid)
				{
					VectorCopy(to, ent->SHR_currentOrigin);
				}
			}
			else
			{
				VectorClear(t->vel);
				t->grounded = qtrue; // (nowhere to go: it rests)
			}
			break;
		}
		VectorCopy(tr.endpos, ent->SHR_currentOrigin);
		if (tr.fraction >= 1.0f)
		{
			break;
		}
		left *= 1.0f - tr.fraction;
#ifdef SP_GAME
		gentity_t* other = tr.entityNum < ENTITYNUM_WORLD ? &g_entities[tr.entityNum] : nullptr;
		// It meets what it hits with the difference of their speeds - a crate brushing a crate that goes the same way
		// hits it softly, one thrown at a player running at it hard. (Its own speed alone hurt: a crate sliding off the
		// one it stood on hurt that one.)
		vec3_t other_speed = {};
		Thing_OtherSpeed(other, other_speed);
		const float into = DotProduct(other_speed, tr.plane.normal) - DotProduct(t->vel, tr.plane.normal);
#else
		other = tr.entityNum < ENTITYNUM_WORLD ? &g_entities[tr.entityNum] : NULL;
		// It meets what it hits with the difference of their speeds - a crate brushing a crate that goes the same way
		// hits it softly, one thrown at a player running at it hard. (Its own speed alone hurt: a crate sliding off the
		// one it stood on hurt that one.)
		Thing_OtherSpeed(other, other_speed);
		into = DotProduct(other_speed, tr.plane.normal) - DotProduct(t->vel, tr.plane.normal);
#endif
		if (into > 0.0f)
		{
			// The knock with the speed it really came with in its last frame: held or pushed against a wall it is driven into
			// it every frame but does not move into it - no knock then. (By the speed it was given it knocked five times a
			// second - DH 2026-12-10: "wenn man die gegen eine Wand drueckt, spielt dauerhaft der sound ab".)
			const float knock = DotProduct(other_speed, tr.plane.normal) - DotProduct(t->went, tr.plane.normal);
			Thing_HitSound(ent, t, knock < into ? knock : into);
#ifdef SP_GAME
			if (!is_item && !holder && other && (other->takedamage && into >= 150.0f || into >= 400.0f))
			{
#else
			if (!is_item && !holder && other && ((other->takedamage && into >= 150.0f) || into >= 400.0f))
			{
#endif
				// a thrown model hurts whom it hits, and itself when it hits hard (as a falling model always did)
				VectorSubtract(t->vel, other_speed, ent->s.pos.trDelta); // (DoImpact reads the speed here)
#ifdef SP_GAME
				DoImpact(ent, other, static_cast<qboolean>(!(tr.surfaceFlags & SURF_NODAMAGE) && into >= 400.0f), &tr);
#else
				DoImpact(ent, other, !(tr.surfaceFlags & SURF_NODAMAGE) && into >= 400.0f ? qtrue : qfalse);
#endif
				if (!ent->inuse || G_ThingKind(ent) == THING_NONE)
				{
					Thing_Aside(stack + 1, stack_count - 1, stack_contents + 1, qfalse);
					return qtrue; // it broke (the next frame clears up)
				}
#ifdef SP_GAME
				VectorCopy(t->vel, ent->s.pos.trDelta);
			}
			if (!is_item && !holder && other && ent->e_TouchFunc != touchF_NULL)
			{
				GEntity_TouchFunc(ent, other, &tr);
#else
				VectorClear(ent->s.pos.trDelta);
			}
			if (!is_item && !holder && other && ent->touch)
			{
				ent->touch(ent, other, &tr);
#endif
				if (!ent->inuse || G_ThingKind(ent) == THING_NONE)
				{
					Thing_Aside(stack + 1, stack_count - 1, stack_contents + 1, qfalse);
					return qtrue;
				}
			}
		}
		if (holder)
		{
			// held against something: along it, no bounce
			if (into > 0.0f)
			{
				VectorMA(t->vel, into, tr.plane.normal, t->vel);
			}
		}
		else if (tr.plane.normal[2] > 0.7f)
		{
			// a floor, or the top of something
			if (into > 160.0f)
			{
				const float bounce = Thing_Mass(ent) > 100.0f ? 0.15f : 0.3f;
				VectorMA(t->vel, into * (1.0f + bounce), tr.plane.normal, t->vel);
			}
			else
			{
				if (into > 0.0f)
				{
					VectorMA(t->vel, into, tr.plane.normal, t->vel);
				}
				t->grounded = qtrue;
				t->groundEnt = tr.entityNum;
				continue;
			}
		}
		else if (into > 0.0f)
		{
			// a wall, a ceiling: back from it with a third of the speed it went in with
			VectorMA(t->vel, into * 1.3f, tr.plane.normal, t->vel);
		}
#ifdef SP_GAME
		// Never left going INTO what it has just touched, not by a rounding error either: a box that lies closer to a
		// wall than the trace's own margin is stopped dead by the slightest move towards it, and what slid along a
		// wall stayed hanging on it (the carried shield item, let go at a slanted wall: it did not fall).
		const float away = DotProduct(t->vel, tr.plane.normal) - DotProduct(other_speed, tr.plane.normal);
#else
		// Never left going INTO what it has just touched, not by a rounding error either: a box that lies closer to a
		// wall than the trace's own margin is stopped dead by the slightest move towards it, and what slid along a
		// wall stayed hanging on it.
		away = DotProduct(t->vel, tr.plane.normal) - DotProduct(other_speed, tr.plane.normal);
#endif
		if (away < 2.0f)
		{
			VectorMA(t->vel, 2.0f - away, tr.plane.normal, t->vel);
		}
	}

	// What stands on it is lifted with it, and goes down with it as long as it does not sink faster than a fall. Sideways it
	// is not moved with it: it has its own speed, and the friction between them takes it along (above, in its own frame).
	// (Until 10.12. a stack moved as one, as if glued together - DH: "wie in echt".)
#ifdef SP_GAME
	const float was_up = t->went[2];
	vec3_t move = {};
#else
	was_up = t->went[2];
#endif
	VectorSubtract(ent->SHR_currentOrigin, old_origin, move);
	if (stack_count > 1)
	{
		qboolean left_behind = qfalse;
		const int own_contents = ent->SHR_contents;
		ent->SHR_contents = 0;
		if (move[2] > 0.0f)
		{
#ifdef SP_GAME
			const vec3_t up = { 0.0f, 0.0f, move[2] };
#else
			vec3_t up = { 0 };
			up[2] = move[2];
#endif
			if (Thing_StackRoom(stack + 1, stack_count - 1, up) < 1.0f)
			{
#ifndef SP_GAME
				// they cannot go up so far (a ceiling over them): it cannot either. Back, and again piece by piece - up as
				// far as all of them can, then to the sides by itself. (All of the way or none of it: held up against a
				// ceiling it hung there and would not turn.)
				int axis = 0;
#endif
				// they cannot go up so far (a ceiling over them): it cannot either. Back, and again piece by piece - up as
				// far as all of them can, then to the sides by itself. (All of the way or none of it: held up against a
				// ceiling it hung there and would not turn.)
				VectorCopy(old_origin, ent->SHR_currentOrigin);
#ifdef SP_GAME
				for (int axis = 2; axis >= 0; axis--)
				{
					trace_t tr;
					vec3_t piece = {}, to = {};
#else
				for (axis = 2; axis >= 0; axis--)
				{
					trace_t tr = { 0 };
					vec3_t piece = { 0 }, to = { 0 };
					float part = 0.0f, riders_part = 0.0f;
#endif
					piece[axis] = move[axis];
					if (piece[axis] == 0.0f)
					{
						continue;
					}
					VectorAdd(ent->SHR_currentOrigin, piece, to);
					SHR_Trace(&tr, ent->SHR_currentOrigin, ent->SHR_mins, ent->SHR_maxs, to, ent->s.number, Thing_Mask(ent));
#ifdef SP_GAME
					float part = tr.allsolid ? 0.0f : tr.fraction;
					if (axis == 2)
					{
						const float riders_part = Thing_StackRoom(stack + 1, stack_count - 1, piece);
#else
					part = tr.allsolid ? 0.0f : tr.fraction;
					if (axis == 2)
					{
						riders_part = Thing_StackRoom(stack + 1, stack_count - 1, piece);
#endif
						if (riders_part < part)
						{
							part = riders_part;
						}
						if (part < 1.0f && !holder && t->vel[2] > 0.0f)
						{
							t->vel[2] = 0.0f;
						}
					}
					if (part <= 0.0f)
					{
						continue;
					}
					VectorScale(piece, part, piece);
					VectorAdd(ent->SHR_currentOrigin, piece, ent->SHR_currentOrigin);
					if (axis == 2)
					{
						Thing_StackGo(stack + 1, stack_count - 1, piece);
					}
				}
			}
			else
			{
				Thing_StackGo(stack + 1, stack_count - 1, up);
			}
		}
		else if (move[2] < 0.0f && frame > 0.0f)
		{
			if (SHR_CVAR(g_gravity).value <= 0.0f || was_up - move[2] / frame > 1.25f * SHR_CVAR(g_gravity).value * frame + 1.0f)
			{
				left_behind = qtrue; // pulled down faster than they fall: they are left in the air and fall after it
			}
			else
			{
#ifdef SP_GAME
				const vec3_t down = { 0.0f, 0.0f, move[2] };
#else
				vec3_t down = { 0 };
				down[2] = move[2];
#endif
				Thing_StackGo(stack + 1, stack_count - 1, down);
			}
		}
		ent->SHR_contents = own_contents;
		Thing_Aside(stack + 1, stack_count - 1, stack_contents + 1, qfalse);
		if (!VectorCompare(move, vec3_origin))
		{
#ifndef SP_GAME
			int rider = 0;
#endif
			Thing_StackShow(stack + 1, stack_count - 1); // (awake: the friction takes them along)
#ifdef SP_GAME
			for (int rider = 1; left_behind && rider < stack_count; rider++)
			{
#else
			for (rider = 1; left_behind && rider < stack_count; rider++)
			{
#endif
				thing_t* rt = &s_things[stack[rider]];
				rt->grounded = qfalse;
				rt->groundEnt = ENTITYNUM_NONE;
				rt->vel[2] = was_up; // (they went down with it till now)
			}
		}
	}
	if (frame > 0.0f)
	{
		vec3_t went = { 0 };
		VectorSubtract(ent->SHR_currentOrigin, ride_from, went);
		t->rise = (went[2] / frame - was_up) / frame;
		VectorScale(went, 1.0f / frame, t->went);
	}

	if (!holder && t->grounded)
	{
		// still something under it?
#ifdef SP_GAME
		trace_t tr;
#else
		trace_t tr = { 0 };
#endif
		vec3_t below = { 0 };
		VectorCopy(ent->SHR_currentOrigin, below);
		below[2] -= 1.0f;
		Thing_Trace(&tr, ent, ent->SHR_currentOrigin, below);
		if (tr.fraction >= 1.0f && !tr.startsolid && !tr.allsolid)
		{
			t->grounded = qfalse;
			t->groundEnt = ENTITYNUM_NONE;
			t->quiet = 0;
		}
		else
		{
#ifdef SP_GAME
			t->groundEnt = tr.entityNum;
			vec3_t under = {};
			float press = 1.0f;
			const qboolean on_moving = Thing_Under(t, under, &press); // (on a thing in motion it does not come to rest)
			const float slide_x = t->vel[0] - under[0], slide_y = t->vel[1] - under[1];
			vec3_t out = {};
#else
			vec3_t under = { 0 }, out = { 0 };
			float press = 1.0f, slide_x = 0.0f, slide_y = 0.0f;
			qboolean on_moving = qfalse;
			t->groundEnt = tr.entityNum;
			on_moving = Thing_Under(t, under, &press); // (on a thing in motion it does not come to rest)
			slide_x = t->vel[0] - under[0];
			slide_y = t->vel[1] - under[1];
#endif
			if (!Thing_MiddleHeld(ent, out))
			{
				// its middle hangs over the edge: it goes off it, away from the edge at no less than 90 - also while it
				// slides (a real box would tip over there; ours cannot turn, it slid on, hanging on the corner)
				const float off = slide_x * out[0] + slide_y * out[1];
				if (off < 90.0f)
				{
					t->vel[0] += (90.0f - off) * out[0];
					t->vel[1] += (90.0f - off) * out[1];
				}
				t->quiet = 0;
			}
			else if (slide_x * slide_x + slide_y * slide_y < THING_STOP_SPEED * THING_STOP_SPEED)
			{
				if (on_moving)
				{
					t->quiet = 0;
				}
				else if (++t->quiet >= 3)
				{
					Thing_Sleep(ent, t);
					if (is_item)
					{
#ifdef SP_GAME
						G_RunThink(ent);
#else
						Thing_ItemThink(ent, t);
#endif
					}
					else
					{
						Thing_ModelScript(ent);
					}
					return qtrue;
				}
			}
			else
			{
				t->quiet = 0;
			}
		}
	}

#ifdef SP_GAME
	// out of the world: gone, as a dropped item is
	if (ent->currentOrigin[2] < MIN_WORLD_COORD + 64 || !holder && is_item && gi.pointcontents(ent->currentOrigin, -1) & CONTENTS_NODROP)
	{
#else
	// out of the world, or where nothing is left lying (lava, a pit): a map's item is back in its place, what was
	// dropped is gone
	if (ent->r.currentOrigin[2] < MIN_WORLD_COORD + 64 || (!holder && is_item && trap->PointContents(ent->r.currentOrigin, -1) & CONTENTS_NODROP))
	{
		if (t->holder != ENTITYNUM_NONE)
		{
			G_ThingLetGo(ent);
		}
		if (is_item && !(ent->flags & FL_DROPPED_ITEM))
		{
			t->awake = qfalse;
			t->quiet = 0;
			t->checkTime = level.time + THING_CHECK_TIME;
			VectorClear(t->vel);
			Thing_ItemHome(ent);
			if (ent->think == ResetItem)
			{
				ent->nextthink = 0;
			}
			return qfalse;
		}
#endif
		memset(t, 0, sizeof * t);
		G_FreeEntity(ent);
		return qtrue;
	}

#ifdef SP_GAME
	Thing_Show(ent, t);
#else
	Thing_Show(ent);
#endif
	if (!holder && !is_item)
	{
		// a jump pad, a wind tunnel: it throws a model that moves (it writes the speed into the trajectory)
		g_mover_touch_push_triggers(ent, old_origin);
		if (!ent->inuse)
		{
			return qtrue;
		}
#ifdef SP_GAME
		if (!VectorCompare(ent->s.pos.trDelta, t->vel))
		{
			VectorCopy(ent->s.pos.trDelta, t->vel);
#else
		if (!VectorCompare(ent->s.pos.trDelta, vec3_origin))
		{
			VectorCopy(ent->s.pos.trDelta, t->vel);
			VectorClear(ent->s.pos.trDelta);
#endif
			t->grounded = qfalse;
			t->quiet = 0;
		}
	}
	if (is_item)
	{
#ifdef SP_GAME
		G_RunThink(ent); // (an item's own think goes on: a dropped weapon's time runs out)
#else
		if (holder && ent->think == ResetItem)
		{
			ent->nextthink = level.time + THING_HOME_TIME; // (not out of his hand)
		}
		Thing_ItemThink(ent, t);
#endif
	}
	else
	{
		Thing_ModelScript(ent);
	}
	return qtrue;
}

// Is 'ent' in the holder's sight, from 'eye'?
static qboolean Thing_SeenAt(const gentity_t* self, const gentity_t* ent, const vec3_t eye, const vec3_t point)
{
#ifdef SP_GAME
	trace_t tr;
	gi.trace(&tr, eye, vec3_origin, vec3_origin, point, self->s.number, MASK_FORCE_PUSH, static_cast<EG2_Collision>(0), 0);
#else
	trace_t tr = { 0 };
	trap->Trace(&tr, eye, NULL, NULL, point, self->s.number, THING_SIGHT_MASK, qfalse, 0, 0);
#endif
	return tr.fraction >= 1.0f || tr.entityNum == ent->s.number ? qtrue : qfalse;
}

static qboolean Thing_Seen(const gentity_t* self, const gentity_t* ent, const vec3_t eye)
{
	vec3_t middle = { 0 };
	G_ThingMiddle(ent, middle);
	return Thing_SeenAt(self, ent, eye, middle);
}

// how far along his line of sight ('eye', 'forward' of length 1) it goes into the box of 'ent', within 'range' - or -1:
// it does not
static float Thing_LineEnters(const gentity_t* ent, const vec3_t eye, const vec3_t forward, const float range)
{
	float enter = 0.0f, leave = range;
#ifdef SP_GAME
	for (int i = 0; i < 3; i++)
	{
#else
	int i = 0;

	for (i = 0; i < 3; i++)
	{
#endif
		const float low = ent->SHR_currentOrigin[i] + ent->SHR_mins[i] - eye[i], high = ent->SHR_currentOrigin[i] + ent->SHR_maxs[i] - eye[i];
#ifndef SP_GAME
		float near_side = 0.0f, far_side = 0.0f;
#endif
		if (fabsf(forward[i]) < 0.0001f)
		{
			if (low > 0.0f || high < 0.0f)
			{
				return -1.0f; // (beside it all the way)
			}
			continue;
		}
#ifdef SP_GAME
		float near_side = low / forward[i], far_side = high / forward[i];
#else
		near_side = low / forward[i];
		far_side = high / forward[i];
#endif
		if (near_side > far_side)
		{
			const float swap = near_side;
			near_side = far_side;
			far_side = swap;
		}
		if (near_side > enter)
		{
			enter = near_side;
		}
		if (far_side < leave)
		{
			leave = far_side;
		}
		if (enter > leave)
		{
			return -1.0f;
		}
	}
	return enter;
}

// Force Push and Force Pull reach what Force Grasp lifts: also a model of the map that does not fall by itself (a crate
// that only stands there). Pushable: the force code lets it through. Pushed: from here on it is a model that falls, and
// the force code's toss takes it as one. (Who may lift may push: the others move only what moves already.)
qboolean G_ThingPushable(const gentity_t* ent, const gentity_t* pusher)
{
	return G_ThingKind(ent) == THING_PROP && Thing_MayHold(pusher) ? qtrue : qfalse;
}

qboolean G_ThingPushed(gentity_t* ent, const gentity_t* pusher)
{
	return G_ThingPushable(ent, pusher) && G_ThingClaim(ent) ? qtrue : qfalse;
}

// the thing where 'self' looks (within 'range' of his eyes, in his sight): the first his line of sight goes into, else the
// one nearest to it within about 12 degrees
gentity_t* G_ThingFindAim(const gentity_t* self, const vec3_t eye, const vec3_t forward, const float range)
{
#ifdef SP_GAME
	Thing_Cvars();
	if (!g_thingPhysics->integer || !Thing_MayHold(self))
	{
		return nullptr;
	}
	if (g_thingPhysics->integer == 2)
	{
#else
	static int entity_list[MAX_GENTITIES];
	vec3_t box_min = { 0 }, box_max = { 0 };
	// The one his line of sight goes into comes before all that are only near it, the nearest of those first: of two crates
	// on each other he takes the one he looks at. (By the nearest point alone the lower one won as often, its top edge
	// being as near his line - DH 2026-12-10: "ich waehle die obere aus nimmt er trotzdem beide kisten hoch".)
	gentity_t* looked_at = NULL;
	float looked_at_enter = range;
	gentity_t* best = NULL;
	float best_dot = 0.978f;
	int num = 0, e = 0, i = 0;

	if (!g_thingPhysics.integer || !Thing_MayHold(self))
	{
		return NULL;
	}
	if (g_thingPhysics.integer == 2 && MDP_MapLoaded())
	{
#endif
		Thing_StaticsAim(self, eye, forward, range); // (one of the map's own crates he aims at: a thing now)
	}
#ifdef SP_GAME
	static gentity_t* entity_list[MAX_GENTITIES];
	vec3_t box_min = {}, box_max = {};
	for (int i = 0; i < 3; i++)
	{
#else
	for (i = 0; i < 3; i++)
	{
#endif
		box_min[i] = eye[i] - range;
		box_max[i] = eye[i] + range;
	}
#ifdef SP_GAME
	const int num = gi.EntitiesInBox(box_min, box_max, entity_list, MAX_GENTITIES);
	// The one his line of sight goes into comes before all that are only near it, the nearest of those first: of two crates
	// on each other he takes the one he looks at. (By the nearest point alone the lower one won as often, its top edge
	// being as near his line - DH 2026-12-10: "ich waehle die obere aus nimmt er trotzdem beide kisten hoch".)
	gentity_t* looked_at = nullptr;
	float looked_at_enter = range;
	gentity_t* best = nullptr;
	float best_dot = 0.978f;
	for (int e = 0; e < num; e++)
	{
		gentity_t* ent = entity_list[e];
		if (!ent || ent == self || ent->client || ent->s.eType != ET_ITEM && ent->s.eType != ET_GENERAL)
		{
			continue;
		}
		vec3_t middle = {}, dir = {};
#else
	num = trap->EntitiesInBox(box_min, box_max, entity_list, MAX_GENTITIES);
	for (e = 0; e < num; e++)
	{
		gentity_t* ent = &g_entities[entity_list[e]];
		vec3_t middle = { 0 }, dir = { 0 }, on_line = { 0 }, nearest = { 0 }, at = { 0 };
		const thing_t* t = NULL;
		float along = 0.0f, dist = 0.0f, dot = 1.0f, enter = -1.0f;

		if (ent == self || !ent->inuse || ent->client || (ent->s.eType != ET_ITEM && ent->s.eType != ET_GENERAL))
		{
			continue;
		}
#endif
		G_ThingMiddle(ent, middle);
		VectorSubtract(middle, eye, dir);
#ifdef SP_GAME
		const float along = DotProduct(dir, forward);
		if (along < 8.0f || along > range)
		{
			continue;
		}
		const float enter = Thing_LineEnters(ent, eye, forward, range);
		float dot = 1.0f;
#else
		along = DotProduct(dir, forward);
		if (along < 8.0f || along > range)
		{
			continue;
		}
		enter = Thing_LineEnters(ent, eye, forward, range);
#endif
		if (enter >= 0.0f)
		{
			if (looked_at && enter >= looked_at_enter)
			{
				continue; // (behind one he looks at)
			}
		}
		else
		{
			if (looked_at)
			{
				continue; // (he looks at one: those only near his line do not count)
			}
			// by the point of its box nearest to his line of sight
#ifdef SP_GAME
			vec3_t on_line = {}, nearest = {};
			VectorMA(eye, along, forward, on_line);
			for (int i = 0; i < 3; i++)
			{
#else
			VectorMA(eye, along, forward, on_line);
			for (i = 0; i < 3; i++)
			{
#endif
				const float low = ent->SHR_currentOrigin[i] + ent->SHR_mins[i], high = ent->SHR_currentOrigin[i] + ent->SHR_maxs[i];
				nearest[i] = on_line[i] < low ? low : on_line[i] > high ? high : on_line[i];
			}
			VectorSubtract(nearest, eye, dir);
#ifdef SP_GAME
			const float dist = VectorNormalize(dir);
#else
			dist = VectorNormalize(dir);
#endif
			if (dist > range || dist < 1.0f)
			{
				continue;
			}
			dot = DotProduct(dir, forward);
			if (dot <= best_dot)
			{
				continue;
			}
		}
		if (G_ThingKind(ent) == THING_NONE)
		{
			continue;
		}
#ifdef SP_GAME
		const thing_t* t = Thing_Get(ent);
#else
		t = Thing_Get(ent);
#endif
		if (t && t->holder != ENTITYNUM_NONE && t->holder != self->s.number && level.time - t->holdTime <= THING_HOLD_TIMEOUT)
		{
			continue; // somebody else has it
		}
		if (enter >= 0.0f)
		{
#ifdef SP_GAME
			vec3_t at = {};
#endif
			VectorMA(eye, enter + 1.0f, forward, at);
			if (!Thing_SeenAt(self, ent, eye, at))
			{
				continue;
			}
			looked_at = ent;
			looked_at_enter = enter;
		}
		else
		{
			if (!Thing_Seen(self, ent, eye))
			{
				continue;
			}
			best = ent;
			best_dot = dot;
		}
	}
	return looked_at ? looked_at : best;
}
