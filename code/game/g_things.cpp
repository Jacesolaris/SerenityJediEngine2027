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
#include "g_local.h"
#include "g_functions.h"
#include "b_local.h"
#include "wp_saber.h"
#include "g_things.h"
#include "../../shared/game/md_physics.h"
#include "../../shared/game/md_brushcrates.h"
#include "../../shared/game/md_closedmodel.h"

extern void misc_model_breakable_gravity_init(gentity_t* ent, qboolean drop_to_floor);
extern void DoImpact(gentity_t* self, gentity_t* other, qboolean damage_self, const trace_t* trace);
extern void G_RunThink(gentity_t* ent);
extern void G_MoverTouchPushTriggers(gentity_t* ent, vec3_t old_org);
extern void G_Knockdown(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, qboolean breakSaberLock);
extern qboolean PM_InKnockDown(const playerState_t* ps);
extern qboolean PM_InGetUp(const playerState_t* ps);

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
	qboolean claimed;
	int stamp; // the entity's 'freetime' when it was claimed: the same through one life of the entity number
	qboolean awake; // held or in motion; not awake = at rest
	int holder; // who holds it (ENTITYNUM_NONE: nobody)
	int holdTime; // the holder's last word
	float holdDist; // how far from his hand it was when he took it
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
};

static thing_t s_things[MAX_GENTITIES];
static int s_holds[MAX_GENTITIES]; // by holder: the thing he holds + 1
static byte s_aside[MAX_GENTITIES]; // for the moment no obstacle to a trace: the things that are moved together
static int s_knockTime[MAX_GENTITIES]; // a blade knocked it: not again before this time (a loaded game: from nought)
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
	memset(s_things, 0, sizeof s_things);
	memset(s_holds, 0, sizeof s_holds);
	memset(s_aside, 0, sizeof s_aside);
	memset(s_knockTime, 0, sizeof s_knockTime);
	Thing_Cvars();
	Jolt_Reset();
	Thing_StaticsReset();
}

static thing_t* Thing_Get(const gentity_t* ent)
{
	if (ent->s.number < 0 || ent->s.number >= MAX_GENTITIES)
	{
		return nullptr; // (a freed entity's number)
	}
	thing_t* t = &s_things[ent->s.number];
	if (!t->claimed)
	{
		return nullptr;
	}
	if (!ent->inuse || t->stamp != ent->freetime)
	{
		memset(t, 0, sizeof * t); // the entity number has a new life
		return nullptr;
	}
	return t;
}

static int Thing_Mask(const gentity_t* ent)
{
	return ent->clipmask ? ent->clipmask : MASK_SOLID | CONTENTS_PLAYERCLIP;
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
		volume *= (turned ? 2.0f * ent->s.userVec2[i] : ent->maxs[i] - ent->mins[i]) * metres;
	}
	const float mass = THING_DENSITY * volume;
	return mass > THING_LEAST_MASS ? mass : THING_LEAST_MASS;
}

void G_ThingMiddle(const gentity_t* ent, vec3_t middle)
{
	for (int i = 0; i < 3; i++)
	{
		middle[i] = ent->currentOrigin[i] + 0.5f * (ent->mins[i] + ent->maxs[i]);
	}
}

// is there something under the middle of a model the map put down (the world, another model)?
static qboolean Thing_StandsOnSomething(const gentity_t* ent)
{
	trace_t tr;
	vec3_t from = {}, below = {};
	G_ThingMiddle(ent, from);
	VectorCopy(from, below);
	below[2] = ent->currentOrigin[2] + ent->mins[2] - 4.0f;
	// (CONTENTS_THINGBOX: the box of a model under it counts - an entity's box is CONTENTS_BODY to a trace, so MASK_SOLID
	// alone saw the world only, and the upper of two crates the map stacked was part of the room; DH 2026-12-12)
	gi.trace(&tr, from, vec3_origin, vec3_origin, below, ent->s.number, MASK_SOLID | CONTENTS_THINGBOX, static_cast<EG2_Collision>(0), 0);
	return tr.fraction < 1.0f && tr.plane.normal[2] > 0.7f ? qtrue : qfalse;
}

// by its model's name: something one would pick up and put down somewhere else
static qboolean Thing_PropName(const char* model)
{
	static const char* words[] = { "crate", "cargo", "box", "barrel", "chair", "bench", "stool", "crystal", "cup", "wine",
		"bottle", "canister", "tank", "bucket" };
	if (!model)
	{
		return qfalse;
	}
	char name[MAX_QPATH];
	Q_strncpyz(name, model, sizeof name);
	Q_strlwr(name);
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

// Does the box of 'ent', going from 'from' to 'to', run into the box of 'other'? How far it gets, and the side it meets.
// (What starts well inside it does not meet it: it is free to leave.)
static qboolean Thing_BoxSweep(const gentity_t* ent, const vec3_t from, const vec3_t to, const gentity_t* other, float* fraction,
	vec3_t normal, float* dist)
{
	float enter = -1.0e9f, leave = 1.0f, enter_speed = 0.0f, side = 0.0f;
	int enter_axis = -1;
	for (int i = 0; i < 3; i++)
	{
		const float own_min = from[i] + ent->mins[i], own_max = from[i] + ent->maxs[i];
		const float other_min = other->currentOrigin[i] + other->mins[i], other_max = other->currentOrigin[i] + other->maxs[i];
		const float way = to[i] - from[i];
		if (way == 0.0f)
		{
			if (own_max <= other_min + 0.5f || own_min >= other_max - 0.5f)
			{
				return qfalse; // beside it all the way
			}
			continue;
		}
		const float first = way > 0.0f ? (other_min - own_max) / way : (other_max - own_min) / way;
		const float last = way > 0.0f ? (other_max - own_min) / way : (other_min - own_max) / way;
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
	for (int i = 0; i < 3; i++)
	{
		const float at = from[i] + enter * (to[i] - from[i]);
		if (i != enter_axis && (at + ent->maxs[i] <= other->currentOrigin[i] + other->mins[i] + 0.5f
			|| at + ent->mins[i] >= other->currentOrigin[i] + other->maxs[i] - 0.5f))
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
	const int own_contents = ent->contents;
	ent->contents = 0; // (a solid thing would find itself)
	gi.trace(tr, from, ent->mins, ent->maxs, to, ent->s.number, Thing_Mask(ent), static_cast<EG2_Collision>(0), 0);
	ent->contents = own_contents;
	// The engine's trace shows a mask the box of another entity only if the mask has CONTENTS_BODY (the box it builds
	// for it is a body's). A pick-up item's has not: it fell through every crate. So, by hand: for an item the boxes of
	// the solid things; and for all, the tops of the things that are not solid (pick-up items) - coming down on one,
	// it rests on it.
	const int mask = Thing_Mask(ent);
	const qboolean sees_boxes = mask & CONTENTS_BODY ? qtrue : qfalse;
	if (tr->allsolid || sees_boxes && to[2] >= from[2])
	{
		return;
	}
	static gentity_t* entity_list[MAX_GENTITIES];
	vec3_t box_min = {}, box_max = {};
	for (int i = 0; i < 3; i++)
	{
		box_min[i] = (from[i] < to[i] ? from[i] : to[i]) + ent->mins[i] - 1.0f;
		box_max[i] = (from[i] > to[i] ? from[i] : to[i]) + ent->maxs[i] + 1.0f;
	}
	const int num = gi.EntitiesInBox(box_min, box_max, entity_list, MAX_GENTITIES);
	const float bottom_from = from[2] + ent->mins[2], bottom_to = to[2] + ent->mins[2];
	for (int e = 0; e < num; e++)
	{
		const gentity_t* other = entity_list[e];
		if (!other || other == ent || !other->inuse || s_aside[other->s.number] || G_ThingKind(other) == THING_NONE)
		{
			continue;
		}
		if (other->contents & mask)
		{
			float box_fraction = 0.0f, box_dist = 0.0f;
			vec3_t box_normal = {};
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
			tr->contents = other->contents;
			continue;
		}
		if (to[2] >= from[2])
		{
			continue;
		}
		const thing_t* ot = &s_things[other->s.number];
		if (ot->claimed && ot->stamp == other->freetime && (ot->holder != ENTITYNUM_NONE || ot->awake && !ot->grounded))
		{
			continue; // in someone's grip or in the air itself: no floor
		}
		const float top = other->currentOrigin[2] + other->maxs[2];
		if (bottom_from < top - 0.5f || bottom_to > top + THING_EPSILON)
		{
			continue; // not from above, or it does not get down to it
		}
		float f = (bottom_from - top - THING_EPSILON) / (bottom_from - bottom_to);
		if (f < 0.0f)
		{
			f = 0.0f;
		}
		if (f >= tr->fraction)
		{
			continue;
		}
		vec3_t at = {};
		VectorSubtract(to, from, at);
		VectorMA(from, f, at, at);
		if (at[0] + ent->maxs[0] <= other->currentOrigin[0] + other->mins[0] + 0.5f
			|| at[0] + ent->mins[0] >= other->currentOrigin[0] + other->maxs[0] - 0.5f
			|| at[1] + ent->maxs[1] <= other->currentOrigin[1] + other->mins[1] + 0.5f
			|| at[1] + ent->mins[1] >= other->currentOrigin[1] + other->maxs[1] - 0.5f)
		{
			continue; // beside it
		}
		tr->fraction = f;
		VectorCopy(at, tr->endpos);
		VectorSet(tr->plane.normal, 0, 0, 1);
		tr->plane.dist = top;
		tr->entityNum = other->s.number;
		tr->surfaceFlags = 0;
		tr->contents = other->contents;
	}
}

static void Thing_Show(gentity_t* ent, const thing_t* t)
{
	VectorCopy(ent->currentOrigin, ent->s.pos.trBase);
	VectorCopy(t->vel, ent->s.pos.trDelta); // (not drawn from; what hits it reads its speed here - DoImpact)
	ent->s.pos.trType = TR_INTERPOLATE;
	ent->s.pos.trTime = level.time;
	ent->s.pos.trDuration = 0;
	gi.linkentity(ent);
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
	if (kind == THING_NONE)
	{
		return qfalse;
	}
	thing_t* t = Thing_Get(ent);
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
		trace_t tr;
		vec3_t below = {};
		VectorCopy(ent->currentOrigin, below);
		below[2] -= 1.0f;
		Thing_Trace(&tr, ent, ent->currentOrigin, below);
		if (tr.fraction < 1.0f && !tr.startsolid)
		{
			t->groundEnt = tr.entityNum;
		}
	}
	return qtrue;
}

// 'ent' is taken away or goes: what rested on it falls. The things the map itself put on it too.
static void Thing_WakeAbove(const gentity_t* ent, const int depth = 0)
{
	gentity_t* entity_list[64];
	vec3_t box_min = {}, box_max = {};
	VectorAdd(ent->currentOrigin, ent->mins, box_min);
	VectorAdd(ent->currentOrigin, ent->maxs, box_max);
	box_min[2] = box_max[2] - 1.0f;
	box_max[2] += 2.0f;
	const int num = gi.EntitiesInBox(box_min, box_max, entity_list, 64);
	for (int e = 0; e < num; e++)
	{
		gentity_t* other = entity_list[e];
		if (!other || other == ent || G_ThingKind(other) == THING_NONE)
		{
			continue;
		}
		const float bottom = other->currentOrigin[2] + other->mins[2];
		if (bottom < box_min[2] - 1.0f || bottom > box_max[2])
		{
			continue; // beside it, not on it
		}
		if (!G_ThingClaim(other))
		{
			continue;
		}
		thing_t* ot = &s_things[other->s.number];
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
	VectorClear(speed);
	*press = 1.0f;
	if (t->groundEnt < 0 || t->groundEnt >= ENTITYNUM_WORLD)
	{
		return qfalse;
	}
	const thing_t* under = Thing_Get(&g_entities[t->groundEnt]);
	if (!under || !under->awake)
	{
		return qfalse;
	}
	speed[0] = under->went[0];
	speed[1] = under->went[1];
	if (g_gravity->value > 0.0f)
	{
		const float weight = 1.0f + under->rise / g_gravity->value;
		*press = weight < 0.0f ? 0.0f : weight > 2.0f ? 2.0f : weight;
	}
	return qtrue;
}

// How fast 'other' goes: a thing meets what it hits with the difference of their speeds
static void Thing_OtherSpeed(const gentity_t* other, vec3_t speed)
{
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
	const thing_t* ot = Thing_Get(other);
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
		EvaluateTrajectoryDelta(&other->s.pos, level.time, speed); // (a lift, a door, a missile)
	}
}

// What stands on 'ent', and on that, and so on: their numbers go into 'list' after the 'count' it holds already. A
// model carries what stands on it; a pick-up item carries nothing.
static int Thing_Riders(const gentity_t* ent, int* list, int count, const int most, const int depth)
{
	if (ent->s.eType == ET_ITEM || depth > 8)
	{
		return count;
	}
	gentity_t* entity_list[64];
	vec3_t box_min = {}, box_max = {};
	const float top = ent->currentOrigin[2] + ent->maxs[2];
	VectorAdd(ent->currentOrigin, ent->mins, box_min);
	VectorAdd(ent->currentOrigin, ent->maxs, box_max);
	box_min[2] = top - 1.0f;
	box_max[2] = top + 2.0f;
	const int num = gi.EntitiesInBox(box_min, box_max, entity_list, 64);
	for (int e = 0; e < num && count < most; e++)
	{
		gentity_t* other = entity_list[e];
		if (!other || other == ent)
		{
			continue;
		}
		const float bottom = other->currentOrigin[2] + other->mins[2];
		if (bottom < top - 2.0f || bottom > top + 2.0f || G_ThingKind(other) == THING_NONE)
		{
			continue;
		}
		if (other->currentOrigin[0] + other->maxs[0] <= box_min[0] + 0.5f
			|| other->currentOrigin[0] + other->mins[0] >= box_max[0] - 0.5f
			|| other->currentOrigin[1] + other->maxs[1] <= box_min[1] + 0.5f
			|| other->currentOrigin[1] + other->mins[1] >= box_max[1] - 0.5f)
		{
			continue; // beside it
		}
		int k = 0;
		while (k < count && list[k] != other->s.number)
		{
			k++;
		}
		if (k < count || !G_ThingClaim(other))
		{
			continue;
		}
		const thing_t* ot = &s_things[other->s.number];
		if (ot->holder != ENTITYNUM_NONE || ot->awake && !ot->grounded)
		{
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
	for (int i = 0; i < count; i++)
	{
		gentity_t* ent = &g_entities[list[i]];
		if (aside)
		{
			contents[i] = ent->contents;
			ent->contents = 0;
			s_aside[list[i]] = 1;
		}
		else
		{
			ent->contents = contents[i];
			s_aside[list[i]] = 0;
		}
	}
}

// How much of 'move' can the things of 'list' go, all of them? (They are set aside: they do not stop each other.)
static float Thing_StackRoom(const int* list, const int count, const vec3_t move)
{
	float room = 1.0f;
	for (int i = 0; i < count; i++)
	{
		const gentity_t* ent = &g_entities[list[i]];
		trace_t tr;
		vec3_t to = {};
		VectorAdd(ent->currentOrigin, move, to);
		gi.trace(&tr, ent->currentOrigin, ent->mins, ent->maxs, to, ent->s.number, Thing_Mask(ent), static_cast<EG2_Collision>(0), 0);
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
	for (int i = 0; i < count; i++)
	{
		gentity_t* ent = &g_entities[list[i]];
		trace_t tr;
		vec3_t to = {};
		VectorAdd(ent->currentOrigin, move, to);
		gi.trace(&tr, ent->currentOrigin, ent->mins, ent->maxs, to, ent->s.number, Thing_Mask(ent), static_cast<EG2_Collision>(0), 0);
		if (!tr.allsolid)
		{
			VectorCopy(tr.endpos, ent->currentOrigin);
		}
	}
}

static void Thing_StackShow(const int* list, const int count)
{
	for (int i = 0; i < count; i++)
	{
		thing_t* t = &s_things[list[i]];
		Thing_Stir(t);
		Thing_Show(&g_entities[list[i]], t);
	}
}

// Who stands on one of the things of 'list', or is right over one and in the way of its move up - coming down on it this
// moment (the player, an NPC). Not who stands on the mover itself: him the mover takes along.
static int Thing_Passengers(const int* list, const int count, const gentity_t* mover, const vec3_t move, gentity_t** passengers,
	const int most)
{
	int found = 0;
	for (int i = 0; i < count && found < most; i++)
	{
		const gentity_t* ent = &g_entities[list[i]];
		gentity_t* entity_list[32];
		vec3_t box_min = {}, box_max = {};
		VectorAdd(ent->currentOrigin, ent->mins, box_min);
		VectorAdd(ent->currentOrigin, ent->maxs, box_max);
		const float top = box_max[2];
		box_min[2] = top - 1.0f;
		box_max[2] = top + 4.0f + (move[2] > 0.0f ? move[2] : 0.0f);
		const int num = gi.EntitiesInBox(box_min, box_max, entity_list, 32);
		for (int e = 0; e < num && found < most; e++)
		{
			gentity_t* other = entity_list[e];
			if (!other || !other->inuse || !other->client || other->client->ps.groundEntityNum == mover->s.number)
			{
				continue;
			}
			if (other->client->ps.groundEntityNum != ent->s.number
				&& (other->currentOrigin[2] + other->mins[2] < top - 1.0f
					|| other->currentOrigin[0] + other->maxs[0] <= box_min[0] + 0.5f
					|| other->currentOrigin[0] + other->mins[0] >= box_max[0] - 0.5f
					|| other->currentOrigin[1] + other->maxs[1] <= box_min[1] + 0.5f
					|| other->currentOrigin[1] + other->mins[1] >= box_max[1] - 0.5f))
			{
				continue; // beside it, or in it
			}
			qboolean known = qfalse;
			for (int k = 0; k < found; k++)
			{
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
	if (t->groundEnt < 0 || t->groundEnt >= ENTITYNUM_WORLD || t->holder != ENTITYNUM_NONE || t->awake && !t->grounded)
	{
		t->rideEnt = ENTITYNUM_NONE;
		return qfalse;
	}
	gentity_t* mover = &g_entities[t->groundEnt];
	if (!mover->inuse || mover->s.eType != ET_MOVER)
	{
		t->rideEnt = ENTITYNUM_NONE;
		return qfalse;
	}
	if (t->rideEnt != t->groundEnt)
	{
		t->rideEnt = t->groundEnt;
		VectorCopy(mover->currentOrigin, t->rideOrg);
		return qfalse;
	}
	vec3_t move = {};
	VectorSubtract(mover->currentOrigin, t->rideOrg, move);
	VectorCopy(mover->currentOrigin, t->rideOrg);
	if (VectorCompare(move, vec3_origin))
	{
		return qfalse;
	}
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
	for (int p = 0; p < passenger_count; p++)
	{
		passenger_contents[p] = 0;
		if (!passengers[p])
		{
			continue;
		}
		passenger_contents[p] = passengers[p]->contents;
		passengers[p]->contents = 0;
	}
	const int mover_contents = mover->contents;
	mover->contents = 0;
	float room = Thing_StackRoom(stack, 1, move);
	if (count > 1)
	{
		const float upper_room = Thing_StackRoom(stack + 1, count - 1, up);
		if (upper_room < room)
		{
			room = upper_room;
		}
	}
	for (int p = 0; p < passenger_count; p++)
	{
		const gentity_t* who = passengers[p];
		if (!who)
		{
			continue;
		}
		trace_t tr;
		vec3_t to = {};
		VectorAdd(who->currentOrigin, p < on_thing ? move : up, to);
		gi.trace(&tr, who->currentOrigin, who->mins, who->maxs, to, who->s.number, who->clipmask, static_cast<EG2_Collision>(0), 0);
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
	for (int p = 0; p < passenger_count; p++)
	{
		gentity_t* who = passengers[p];
		if (!who)
		{
			continue;
		}
		who->contents = passenger_contents[p];
		if (room > 0.0f)
		{
			trace_t tr;
			vec3_t to = {};
			VectorAdd(who->currentOrigin, p < on_thing ? move : up, to);
			gi.trace(&tr, who->currentOrigin, who->mins, who->maxs, to, who->s.number, who->clipmask, static_cast<EG2_Collision>(0), 0);
			if (!tr.allsolid)
			{
				VectorCopy(tr.endpos, who->client->ps.origin);
				VectorCopy(tr.endpos, who->currentOrigin);
				gi.linkentity(who);
			}
		}
	}
	mover->contents = mover_contents;
	Thing_Aside(stack, count, contents, qfalse);
	Thing_StackShow(stack, count);
	if (room < 1.0f && ent->takedamage)
	{
		// it cannot go on with the lift: caught between it and what is over it, it breaks
		trace_t tr;
		const int own_contents = ent->contents;
		ent->contents = 0;
		gi.trace(&tr, ent->currentOrigin, ent->mins, ent->maxs, ent->currentOrigin, ent->s.number, mover->contents, static_cast<EG2_Collision>(0), 0);
		ent->contents = own_contents;
		if (tr.startsolid && tr.entityNum == mover->s.number)
		{
			G_Damage(ent, mover, mover, nullptr, ent->currentOrigin, 9999, 0, MOD_CRUSH);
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
	G_SetOrigin(ent, ent->currentOrigin); // TR_STATIONARY
	if (ent->s.eType == ET_ITEM)
	{
		ent->s.groundEntityNum = t->groundEnt < ENTITYNUM_NONE ? t->groundEnt : ENTITYNUM_WORLD;
	}
	gi.linkentity(ent);
}

// Is the middle of a thing on the ground held up? If not: which way is out (xy, unit length)
static qboolean Thing_MiddleHeld(gentity_t* ent, vec3_t out)
{
	const vec3_t save_mins = { ent->mins[0], ent->mins[1], ent->mins[2] }, save_maxs = { ent->maxs[0], ent->maxs[1], ent->maxs[2] };
	trace_t tr;
	vec3_t below = {};
	VectorCopy(ent->currentOrigin, below);
	below[2] -= 2.0f;
	// its middle: an eighth of it round its centre - a box tips over once its centre is past the edge (the middle third
	// held one that hung far over the edge of the crate under it, sliding on as on a corner)
	const float mid_x = 0.5f * (save_mins[0] + save_maxs[0]), mid_y = 0.5f * (save_mins[1] + save_maxs[1]);
	const float third_x = (save_maxs[0] - save_mins[0]) / 16.0f, third_y = (save_maxs[1] - save_mins[1]) / 16.0f;
	ent->mins[0] = mid_x - third_x; ent->maxs[0] = mid_x + third_x;
	ent->mins[1] = mid_y - third_y; ent->maxs[1] = mid_y + third_y;
	Thing_Trace(&tr, ent, ent->currentOrigin, below);
	VectorCopy(save_mins, ent->mins);
	VectorCopy(save_maxs, ent->maxs);
	if (tr.fraction < 1.0f || tr.startsolid)
	{
		return qtrue;
	}
	// which of the four quarters has nothing under it: away from the ones that have
	VectorClear(out);
	for (int q = 0; q < 4; q++)
	{
		const float sx = q & 1 ? 1.0f : -1.0f, sy = q & 2 ? 1.0f : -1.0f;
		ent->mins[0] = sx > 0 ? mid_x : save_mins[0]; ent->maxs[0] = sx > 0 ? save_maxs[0] : mid_x;
		ent->mins[1] = sy > 0 ? mid_y : save_mins[1]; ent->maxs[1] = sy > 0 ? save_maxs[1] : mid_y;
		Thing_Trace(&tr, ent, ent->currentOrigin, below);
		if (tr.fraction >= 1.0f && !tr.startsolid)
		{
			out[0] += sx;
			out[1] += sy;
		}
	}
	VectorCopy(save_mins, ent->mins);
	VectorCopy(save_maxs, ent->maxs);
	out[2] = 0.0f;
	if (VectorNormalize(out) < 0.1f)
	{
		return qtrue; // (held up all round its middle - a hole under it: it stays)
	}
	return qfalse;
}

static void Thing_HitSound(const gentity_t* ent, thing_t* t, const float speed)
{
	if (ent->s.eType == ET_ITEM || speed < 120.0f || t->soundTime > level.time)
	{
		return;
	}
	t->soundTime = level.time + 200;
	G_Sound(ent, G_SoundIndex(Thing_Mass(ent) > 100.0f ? "sound/movers/objects/objectHitHeavy.wav" : "sound/movers/objects/objectHit.wav"));
}

// Does 'holder' stand on 'ent', or on what stands on it? Nobody lifts the crate under his own feet (he would ride it up).
static qboolean Thing_UnderFeet(const gentity_t* ent, const gentity_t* holder)
{
	if (!holder->client)
	{
		return qfalse;
	}
	const int ground = holder->client->ps.groundEntityNum;
	if (ground == ent->s.number)
	{
		return qtrue;
	}
	if (ground < 0 || ground >= ENTITYNUM_WORLD)
	{
		return qfalse;
	}
	int list[32];
	const int count = Thing_Riders(ent, list, 0, 32, 0);
	for (int k = 0; k < count; k++)
	{
		if (list[k] == ground)
		{
			return qtrue;
		}
	}
	return qfalse;
}

// every frame a thing is held: 'to' is where the holder wants its middle. qfalse: he cannot have it.
qboolean G_ThingHold(gentity_t* ent, const gentity_t* holder, const vec3_t to)
{
	if (!holder || !G_ThingClaim(ent))
	{
		return qfalse;
	}
	thing_t* t = &s_things[ent->s.number];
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
			Thing_WakeAbove(ent); // what lay on an item stays behind (a model takes along what stands on it)
		}
		t->holdDist = 0.0f;
	}
	Thing_Wake(ent, t);
	t->holder = holder->s.number;
	t->holdTime = level.time;
	s_holds[holder->s.number] = ent->s.number + 1;
	for (int i = 0; i < 3; i++)
	{
		t->holdTo[i] = to[i] - 0.5f * (ent->mins[i] + ent->maxs[i]);
	}
	return qtrue;
}

// Things are for the player's hand (and for whom he leads): a Jedi the game plays grips his enemy, and when he cannot
// reach him he does not pick up a crate instead.
static qboolean Thing_MayHold(const gentity_t* holder)
{
	extern qboolean G_ControlledByPlayer(const gentity_t * self);
	return holder && holder->client && (holder->s.number < MAX_CLIENTS || G_ControlledByPlayer(holder)) ? qtrue : qfalse;
}

// Force Grasp / Force Grip take it (qfalse: no thing, or somebody else has it)
qboolean G_ThingTake(gentity_t* ent, const gentity_t* holder)
{
	vec3_t middle = {};
	if (!Thing_MayHold(holder) || G_ThingKind(ent) == THING_NONE)
	{
		return qfalse;
	}
	G_ThingMiddle(ent, middle);
	return G_ThingHold(ent, holder, middle);
}

// ... and hold it, every frame, as they hold a cut-off body part: over where it lay ('lift_to'), or - 'carry' - with
// the view, at the distance from the hand it had when it was taken; never under the hand.
qboolean G_ThingHoldGrip(gentity_t* ent, const gentity_t* holder, const vec3_t hand, const vec3_t dir, const vec3_t lift_to,
	const qboolean carry)
{
	vec3_t middle = {}, to = {};
	if (G_ThingKind(ent) == THING_NONE)
	{
		return qfalse;
	}
	G_ThingMiddle(ent, middle);
	const thing_t* was = Thing_Get(ent);
	const qboolean first = !was || was->holder != holder->s.number || was->holdDist <= 0.0f ? qtrue : qfalse;
	if (!G_ThingHold(ent, holder, middle))
	{
		return qfalse;
	}
	thing_t* t = &s_things[ent->s.number];
	if (first)
	{
		// (a big thing far enough away that it is not carried in his face)
		const float width = sqrtf((ent->maxs[0] - ent->mins[0]) * (ent->maxs[0] - ent->mins[0])
			+ (ent->maxs[1] - ent->mins[1]) * (ent->maxs[1] - ent->mins[1]));
		const float least = FORCE_GRIP_3_MIN_DIST > 0.5f * width + 64.0f ? FORCE_GRIP_3_MIN_DIST : 0.5f * width + 64.0f;
		const float most = FORCE_GRIP_3_MAX_DIST > least ? FORCE_GRIP_3_MAX_DIST : least;
		const float dist = Distance(hand, middle);
		t->holdDist = dist < least ? least : dist > most ? most : dist;
	}
	if (carry)
	{
		VectorMA(hand, t->holdDist, dir, to);
	}
	else
	{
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
		t->holdTo[i] = to[i] - 0.5f * (ent->mins[i] + ent->maxs[i]);
	}
	return qtrue;
}

qboolean G_ThingHeldBy(const gentity_t* ent, const gentity_t* holder)
{
	const thing_t* t = Thing_Get(ent);
	return t && t->holder != ENTITYNUM_NONE && (!holder || t->holder == holder->s.number) ? qtrue : qfalse;
}

// let go: it flies on as it went
void G_ThingLetGo(gentity_t* ent)
{
	thing_t* t = Thing_Get(ent);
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
	const float speed = VectorLength(t->vel);
	if (speed > THING_MAX_SPEED)
	{
		VectorScale(t->vel, THING_MAX_SPEED / speed, t->vel);
	}
}

// the grip on 'ent' ends. qtrue: it is, or was, a thing - nothing else is to be done with it (it flies on by itself,
// or it is gone: picked up, broken)
qboolean G_ThingGripEnd(gentity_t* ent, const gentity_t* holder)
{
	qboolean held = qfalse;
	if (!ent || !holder)
	{
		return qfalse;
	}
	const int number = static_cast<int>(ent - g_entities); // (a freed entity has lost its own)
	if (s_holds[holder->s.number] == number + 1)
	{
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
	return held || ent->s.eType == ET_ITEM || ent->svFlags & SVF_BROKEN || Thing_Get(ent) || G_ThingKind(ent) != THING_NONE ? qtrue : qfalse;
}

// one game frame of a thing. qtrue: it was moved here, the frame's usual run of the entity is left out
// What force push / pull gave it is limited: the toss goes by mass, and a crate whose mass comes from its size left at up
// to 1500 units a second (pulled, it hit the one who pulled at that speed and blew up on him). Pulled, it is no faster than
// lets it come down and slide to a stop a step in front of him (a pick-up item: at his feet). What stands on it stays on
// it: lifted with it, taken along by the friction only - pushed out from under it, the upper one tips off behind it.
static void Thing_Pushed(const gentity_t* ent, thing_t* t)
{
	if (ent->forcePushTime <= level.time)
	{
		return; // (not the Force: an explosion's toss)
	}
	if (t->vel[2] > 0.5f * THING_PUSH_SPEED)
	{
		t->vel[2] = 0.5f * THING_PUSH_SPEED;
	}
	float most = THING_PUSH_SPEED;
	if (ent->forcePuller >= 0 && ent->forcePuller < ENTITYNUM_WORLD && g_entities[ent->forcePuller].inuse
		&& g_entities[ent->forcePuller].client)
	{
		vec3_t to_him = {};
		VectorSubtract(g_entities[ent->forcePuller].currentOrigin, ent->currentOrigin, to_him);
		to_him[2] = 0.0f;
		const float dist = VectorNormalize(to_him);
		if (t->vel[0] * to_him[0] + t->vel[1] * to_him[1] > 0.0f)
		{
			// pulled
			const float way = ent->s.eType == ET_ITEM ? dist : dist - THING_PULL_STOP - 0.5f * (ent->maxs[0] - ent->mins[0]);
			const float air = t->vel[2] > 0.0f && g_gravity->value > 0.0f ? 2.0f * t->vel[2] / g_gravity->value : 0.0f;
			const float stop = way > 0.0f ? THING_FRICTION * (sqrtf(air * air + 2.0f * way / THING_FRICTION) - air) : 0.0f;
			if (stop < most)
			{
				most = stop;
			}
		}
	}
	const float speed = sqrtf(t->vel[0] * t->vel[0] + t->vel[1] * t->vel[1]);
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
	JOLT_NONE,
	JOLT_OBSTACLE, // a box that goes where the entity is
	JOLT_MODEL, // a brush model (lift, door) that goes where the entity is
	JOLT_THING, // a thing the physics moves
	JOLT_FAILED // could not be made (a model with no solid brush): not tried again
};

struct joltMirror_t
{
	joltKind_t kind;
	int stamp; // the entity's 'freetime' when it was made: the same through one life of the entity number
	qboolean moving;
	vec3_t origin, angles, mins, maxs;
	vec3_t pressAt; // a body: where the weight of who stands on it pressed last (Jolt_Weights)
	int pressTime; // ... and when
	int teleportBit; // a figure: its EF_TELEPORT_BIT when its body was last put (the game flips it at every teleport)
};

static joltMirror_t s_jolt[MAX_GENTITIES];
static int s_joltFrameTime = -1;
static qboolean s_joltMapTried = qfalse;

static void Jolt_Print(const char* text)
{
	gi.Printf("%s", text);
}

static int Jolt_ReadFile(const char* path, void** buffer)
{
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
	MDP_ClearAll();
	G_JoltRagReset();
	memset(s_jolt, 0, sizeof s_jolt);
	s_joltFrameTime = -1;
	s_joltMapTried = qfalse;
}

static void Jolt_Forget(const int n)
{
	if (s_jolt[n].kind != JOLT_NONE)
	{
		MDP_WakeAt(n); // (what lay on it falls: asleep, it hung in the air where this one had been)
		MDP_Remove(n);
	}
	memset(&s_jolt[n], 0, sizeof s_jolt[n]);
	VectorClear(g_entities[n].s.userVec1); // (no box as it lies: traced upright again - Jolt_Run)
	VectorClear(g_entities[n].s.userVec2);
}

// Knocked down as a man by a car in a game of today (DH 2026-12-11: "wenn ich eine Kiste auf den Gegner werfe, soll er darunter
// begraben werden und sie wirklich an ihm dran sein ... wie bei GTA"): an NPC a crate hits hard becomes a ragdoll of the physics
// as it hits - the crate goes on into him without bouncing (MDP_SetKnockable) and meets his limbs in the next step with all
// its speed: it throws them as heavy as they are and comes down on them. Not the player (G_Knockdown: as before), not one
// knocked down already, nor for a while one who stood it (a Jedi's flip): the crate meets him as an obstacle then.
static int s_knockOff[MAX_GENTITIES]; // until when he is no more knocked so

// one knocked down who lies (as an animation: not as a ragdoll - Jolt_Obstacle) - not one who gets up again
static qboolean Jolt_LiesKnocked(const gentity_t* e)
{
	return PM_InKnockDown(&e->client->ps) && !PM_InGetUp(&e->client->ps) ? qtrue : qfalse;
}

static qboolean Jolt_KnockAsRag(const gentity_t* e)
{
	extern qboolean G_JoltRagsOn();
	// (one who gets up is knocked as one who stands - DH 2026-12-12: "wenn ich den NPC umstosse und er sich in der
	// aufsteh animaiton befindet ... das es abprallt": not to be knocked then, he met a crate as a wall the size of one
	// who stands - pmove gives that box from the getup's first frame on, bg_pmove.cpp - and it bounced off it)
	if (!e->inuse || !e->client || !e->NPC || e->s.number == 0 || e->health <= 0 || Jolt_LiesKnocked(e)
		|| !G_JoltRagsOn())
	{
		return qfalse;
	}
	const int off = s_knockOff[e->s.number];
	return level.time >= off || off - level.time > THING_KNOCK_OFF_TIME ? qtrue : qfalse; // (a time of an earlier map)
}

// he becomes a ragdoll of the physics now - before the next step, which the thing that knocks him then makes with his limbs
static qboolean Jolt_RagNow(gentity_t* other)
{
	extern qboolean G_RagDoll(gentity_t * ent, vec3_t forcedAngles);
	extern qboolean G_JoltRagged(const gentity_t * ent);
	vec3_t angles = { 0.0f, other->currentAngles[YAW], 0.0f };
	G_RagDoll(other, angles);
	return G_JoltRagged(other);
}

// is 'e' something a crate meets (and that the physics does not move)?
static qboolean Jolt_Obstacle(const gentity_t* e)
{
	if (!e->inuse || !e->linked || e->s.number >= ENTITYNUM_WORLD || !(e->contents & (CONTENTS_SOLID | CONTENTS_BODY | CONTENTS_PLAYERCLIP)))
	{
		return qfalse;
	}
	if (e->s.eType == ET_ITEM || e->s.eType == ET_MISSILE || e->svFlags & SVF_BROKEN)
	{
		return qfalse;
	}
	extern qboolean G_RagFalling(const gentity_t * ent);
	if (e->client && (e->health <= 0 || G_RagFalling(e)))
	{
		return qfalse; // (a body on the floor: no wall. Nor one knocked down who lies as a ragdoll - what fell on him falls on.)
	}
	return qtrue;
}

// has it its box as the physics had it turned (s.userVec1 / 2: a loaded game's crate, before it is a body again)?
static qboolean Jolt_HasTurnedBox(const gentity_t* e)
{
	for (int i = 0; i < 3; i++)
	{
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
	for (int n = 0; n < globals.num_entities && n < ENTITYNUM_WORLD; n++)
	{
		gentity_t* e = &g_entities[n];
		joltMirror_t* m = &s_jolt[n];
		if (m->kind != JOLT_NONE && (!e->inuse || m->stamp != e->freetime))
		{
			Jolt_Forget(n); // gone, or the number has a new life
		}
		MDP_SetKnockable(n, Jolt_KnockAsRag(e) ? THING_KNOCK_MASS : 0.0f, THING_STAND_WEIGHT, THING_KNOCK_SPEED);
		if (m->kind == JOLT_THING)
		{
			continue; // (Jolt_Run)
		}
		const thing_t* t = e->inuse ? Thing_Get(e) : nullptr;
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
		const joltKind_t kind = e->bmodel ? JOLT_MODEL : JOLT_OBSTACLE;
		vec3_t angles = {};
		if (!e->client)
		{
			VectorCopy(e->currentAngles, angles);
		}
		if (m->kind == JOLT_FAILED)
		{
			continue;
		}
		if (m->kind != kind || kind == JOLT_OBSTACLE && (!VectorCompare(m->mins, e->mins) || !VectorCompare(m->maxs, e->maxs)))
		{
			int made = 0;
			if (kind == JOLT_MODEL)
			{
				made = e->model && e->model[0] == '*' ? MDP_AddBrushModel(n, atoi(e->model + 1), e->currentOrigin, angles) : 0;
			}
			else
			{
				vec3_t low = {};
				VectorCopy(e->mins, low);
				if (e->client)
				{
					low[2] += THING_FEET_FREE;
				}
				// a loaded game's crate the physics had turned: its box as it lay (s.userVec1 / 2, Jolt_Run), not the upright
				// one round it - bigger, it would stand in what lay against it
				made = Jolt_HasTurnedBox(e) ? MDP_AddTurnedBox(n, e->currentOrigin, angles, e->mins, e->maxs, e->s.userVec2, e->s.userVec1,
					Thing_Mass(e), 0) : MDP_AddBox(n, e->currentOrigin, angles, low, e->maxs, Thing_Mass(e), 0);
				if (made && e->client)
				{
					MDP_SetFriction(n, 0.0f); // (he does not drag the crate he walks on)
				}
			}
			m->kind = made ? kind : JOLT_FAILED;
			m->stamp = e->freetime;
			m->moving = qfalse;
			VectorCopy(e->currentOrigin, m->origin);
			VectorCopy(angles, m->angles);
			VectorCopy(e->mins, m->mins);
			VectorCopy(e->maxs, m->maxs);
			m->teleportBit = e->client ? e->client->ps.eFlags & EF_TELEPORT_BIT : 0;
			continue;
		}
		const int teleport_bit = e->client ? e->client->ps.eFlags & EF_TELEPORT_BIT : 0;
		if (teleport_bit != m->teleportBit || Distance(m->origin, e->currentOrigin) > THING_JUMP_SPEED * frame + THING_PUSH_SLACK)
		{
			// it jumped (DH 2026-12-11, jp_jr8: one put by setviewpos beside a body under a crate sent the crate off at
			// 1200 units / s): moved there in one step its body would sweep through all between at that speed and throw
			// what it meets so - it is put there instead, still; what it is put into the world pushes out of it
			m->teleportBit = teleport_bit;
			MDP_Teleport(n, e->currentOrigin, angles);
			VectorCopy(e->currentOrigin, m->origin);
			VectorCopy(angles, m->angles);
			m->moving = qfalse;
			continue;
		}
		if (!VectorCompare(m->origin, e->currentOrigin) || !VectorCompare(m->angles, angles))
		{
			MDP_MoveTo(n, e->currentOrigin, angles, frame);
			VectorCopy(e->currentOrigin, m->origin);
			VectorCopy(angles, m->angles);
			m->moving = qtrue;
		}
		else if (m->moving)
		{
			MDP_MoveTo(n, e->currentOrigin, angles, frame); // (it stopped: so does its body)
			m->moving = qfalse;
		}
	}
}

qboolean G_ThingVelocity(const gentity_t* ent, vec3_t vel)
{
	const thing_t* t = ent && ent->inuse ? Thing_Get(ent) : nullptr;
	if (!t || !t->awake && t->holder == ENTITYNUM_NONE)
	{
		VectorClear(vel);
		return qfalse;
	}
	VectorCopy(t->vel, vel);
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

static qboolean Jolt_KnockDown(const gentity_t* ent, const thing_t* t, gentity_t* other, const float speed,
	const vec3_t normal_to_other, const qboolean resting = qfalse)
{
	if (!other->client || other->health <= 0 || other->s.number == t->holder || PM_InKnockDown(&other->client->ps)
		|| other->s.number == ent->forcePuller && level.time < t->thrownTime)
	{
		return qfalse;
	}
	const float mass = MDP_Mass(ent->s.number);
	if (mass < THING_KNOCK_MASS)
	{
		return qfalse;
	}
	const qboolean as_rag = Jolt_KnockAsRag(other); // (before G_Knockdown: then he is knocked down)
	// (the thing's own speed at him, as it came: the physics has bounced it off him already. Not the speed they came
	// together with: one who runs into a crate at rest does not knock himself down.)
	vec3_t vel = {};
	VectorCopy(t->vel, vel);
	const float into = DotProduct(vel, normal_to_other);
	float given = mass * (into < speed ? into : speed) / (mass + THING_STAND_WEIGHT);
	const qboolean on_head = normal_to_other[2] < -0.6f && (into > 5.0f || resting) ? qtrue : qfalse; // (it came down on him)
	if (given < THING_KNOCK_SPEED && !on_head)
	{
		return qfalse;
	}
	given = given > THING_PUSH_SPEED ? THING_PUSH_SPEED : given;
	vec3_t dir = { normal_to_other[0], normal_to_other[1], 0.0f };
	if (VectorNormalize(dir) < 0.1f)
	{
		// straight down on him: he falls on his back
		const vec3_t yaw = { 0.0f, other->client->ps.viewangles[YAW], 0.0f };
		AngleVectors(yaw, dir, nullptr, nullptr);
		VectorScale(dir, -1.0f, dir);
	}
	gentity_t* by = Thing_Blamed(ent, t, other);
	const float strength = given * 2.0f;
	G_Knockdown(other, by, dir, on_head && strength < 120.0f ? 120.0f : strength, qtrue);
	if (!PM_InKnockDown(&other->client->ps))
	{
		return qfalse;
	}
	extern qboolean G_RagFallStart(gentity_t * ent);
	if (as_rag && G_RagFallStart(other) && Jolt_RagNow(other))
	{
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
			extern void G_JoltRagStruck(const gentity_t * ent);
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
		vec3_t middle = {}, off = {};
		G_ThingMiddle(ent, middle);
		VectorSet(off, -dir[1], dir[0], 0.0f);
		if ((middle[0] - other->currentOrigin[0]) * off[0] + (middle[1] - other->currentOrigin[1]) * off[1] < 0.0f)
		{
			VectorScale(off, -1.0f, off);
		}
		const float across = DotProduct(vel, off);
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
		extern qboolean PM_InKnockDown(const playerState_t * ps);
		if (PM_InKnockDown(&e->client->ps))
		{
			continue;
		}
		const float top = e->currentOrigin[2] + e->maxs[2];
		vec3_t low = {}, high = {};
		VectorSet(low, e->currentOrigin[0] + e->mins[0], e->currentOrigin[1] + e->mins[1], top - 2.0f);
		VectorSet(high, e->currentOrigin[0] + e->maxs[0], e->currentOrigin[1] + e->maxs[1], top + 4.0f);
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
			if (!t || t->holder != ENTITYNUM_NONE || bottom < top - 6.0f || bottom > top + 3.0f)
			{
				continue; // (held, or not on his head: beside him, above it)
			}
			if (t->vel[2] < -THING_LOAD_FALL)
			{
				// still coming down: it meets him in the step (Jolt_Knocked, Jolt_KnockDown) with its speed. (Taken as lying on
				// his head a frame early, 3 units over it, he fell as from a crate at rest, and it came down at 245 units / s
				// on his ragdoll standing upright - stopped dead on its head, jp_bury5n.)
				continue;
			}
			const vec3_t down = { 0.0f, 0.0f, -1.0f };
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
	if (!Jolt_On() || !who)
	{
		return qtrue;
	}
	// (as pmove looks whether he can stand up: his standing box there - a thing that lies turned is traced so too)
	trace_t tr = {};
	gi.trace(&tr, at, mins, maxs, at, who->s.number, who->clipmask ? who->clipmask : MASK_NPCSOLID,
		static_cast<EG2_Collision>(0), 0);
	if (!tr.startsolid && !tr.allsolid)
	{
		return qtrue;
	}
	if (tr.entityNum < 0 || tr.entityNum >= ENTITYNUM_WORLD || s_jolt[tr.entityNum].kind != JOLT_THING)
	{
		return qtrue; // (the map, or no thing: not his to shove - pmove gets him up when it can)
	}
	gentity_t* thing = &g_entities[tr.entityNum];
	thing_t* t = Thing_Get(thing);
	if (!t || t->holder != ENTITYNUM_NONE)
	{
		return qtrue;
	}
	vec3_t middle = {}, away = {};
	G_ThingMiddle(thing, middle);
	VectorSet(away, middle[0] - at[0], middle[1] - at[1], 0.0f);
	if (VectorNormalize(away) < 0.1f)
	{
		const vec3_t yaw = { 0.0f, who->client ? who->client->ps.viewangles[YAW] : who->currentAngles[YAW], 0.0f };
		AngleVectors(yaw, away, nullptr, nullptr);
	}
	VectorScale(away, THING_SHOVE_SPEED, t->vel);
	t->vel[2] = THING_SHOVE_SPEED * 0.5f;
	MDP_SetVelocity(thing->s.number, t->vel);
	MDP_Wake(thing->s.number);
	VectorCopy(t->vel, thing->s.pos.trDelta);
	return qfalse;
}

// Does a heavy thing (THING_PIN_MASS) lie on one knocked down, on his ragdoll's trunk or legs (G_RagFallFrame, g_main.cpp)?
// He stays down till it is gone (DH 2026-12-12: "Soll ein Gegner unter einer schweren Kiste liegen bleiben, bis sie weg
// ist?" - yes). Not one a hand holds over him.
qboolean G_ThingsPinning(const gentity_t* who)
{
	if (!Jolt_On() || !who)
	{
		return qfalse;
	}
	extern qboolean G_JoltRagUnder(const gentity_t * ent, const vec3_t centre, const vec3_t half, const vec3_t angles);
	for (int n = 0; n < globals.num_entities && n < ENTITYNUM_WORLD; n++)
	{
		if (s_jolt[n].kind != JOLT_THING || n == who->s.number)
		{
			continue;
		}
		gentity_t* thing = &g_entities[n];
		const thing_t* t = thing->inuse ? Thing_Get(thing) : nullptr;
		if (!t || t->holder != ENTITYNUM_NONE || MDP_Mass(n) < THING_PIN_MASS)
		{
			continue;
		}
		vec3_t centre = {}, half = {}, angles = {};
		MDP_GetCentre(n, centre);
		if (DistanceSquared(centre, who->currentOrigin) > 128.0f * 128.0f || !MDP_GetBox(n, half, angles))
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

// a hit the physics found: the knock, and what it does to the one it hits (as DoImpact always did: only the one that came
// at the other hurts - 'impact' -, and the map is hurt by nobody nor hurts)
static void Jolt_Hit(const int me, const int other_number, const float speed, const vec3_t point, const vec3_t normal_to_other,
	const qboolean impact)
{
	if (me < 0 || me >= ENTITYNUM_WORLD || s_jolt[me].kind != JOLT_THING)
	{
		return;
	}
	gentity_t* ent = &g_entities[me];
	thing_t* t = Thing_Get(ent);
	if (!t)
	{
		return;
	}
	Thing_HitSound(ent, t, speed);
	gentity_t* other = other_number == MDP_WORLD ? &g_entities[ENTITYNUM_WORLD]
		: other_number >= 0 && other_number < ENTITYNUM_WORLD ? &g_entities[other_number] : nullptr;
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
		Jolt_KnockDown(ent, t, other, speed, normal_to_other); // (held too: put down on his head, swung into him)
	}
	if (t->holder != ENTITYNUM_NONE)
	{
		return;
	}
	trace_t tr = {};
	tr.entityNum = other->s.number;
	tr.fraction = 0.0f;
	VectorCopy(point, tr.endpos);
	VectorScale(normal_to_other, -1.0f, tr.plane.normal);
	extern qboolean G_JoltRagged(const gentity_t * ent);
	// (a ragdoll of the physics world, g_ragphys.cpp, is no wall to be hurt or broken on: the crate meets its limbs and
	// pushes them - a blow's knockback on top would throw the whole body a second time)
	if (impact && other->s.number != ENTITYNUM_WORLD && (other->takedamage && speed >= 150.0f || speed >= 400.0f)
		&& !G_JoltRagged(other))
	{
		vec3_t kept = {};
		VectorCopy(ent->s.pos.trDelta, kept);
		VectorScale(normal_to_other, speed, ent->s.pos.trDelta); // (DoImpact reads the speed here)
		DoImpact(ent, other, speed >= 400.0f ? qtrue : qfalse, &tr);
		if (!ent->inuse || G_ThingKind(ent) == THING_NONE)
		{
			return; // it broke (its body goes in the next frame)
		}
		VectorCopy(kept, ent->s.pos.trDelta);
	}
	if (ent->e_TouchFunc != touchF_NULL && other->s.number != ENTITYNUM_WORLD)
	{
		GEntity_TouchFunc(ent, other, &tr);
	}
}

// One getting up whom a thing knocks (Jolt_KnockAsRag) goes down again as one who stands would: his getup gives way to a
// knockdown - G_Knockdown gives none to one in a getup (he is down already to it) - backwards hit from the front, forwards
// from behind, as G_Knockdown's; then he falls as a ragdoll (G_RagFallStart).
static void Jolt_BreakGetUp(gentity_t* other, const vec3_t dir)
{
	if (!other->client || !PM_InGetUp(&other->client->ps))
	{
		return;
	}
	vec3_t facing = {};
	const vec3_t yaw = { 0.0f, other->client->ps.viewangles[YAW], 0.0f };
	AngleVectors(yaw, facing, nullptr, nullptr);
	NPC_SetAnim(other, SETANIM_BOTH, DotProduct(facing, dir) > 0.2f ? BOTH_KNOCKDOWN3 : BOTH_KNOCKDOWN1,
		SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
}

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
	if (!t || !Jolt_KnockAsRag(other) || other->s.number == t->holder
		|| other->s.number == ent->forcePuller && level.time < t->thrownTime)
	{
		s_knockOff[k.ent] = level.time + THING_KNOCK_OFF_TIME;
		return;
	}
	vec3_t dir = { k.dir[0], k.dir[1], 0.0f };
	if (VectorNormalize(dir) < 0.1f)
	{
		// straight down on him: he falls on his back
		const vec3_t yaw = { 0.0f, other->client->ps.viewangles[YAW], 0.0f };
		AngleVectors(yaw, dir, nullptr, nullptr);
		VectorScale(dir, -1.0f, dir);
	}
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
	Jolt_BreakGetUp(other, dir);
	G_Knockdown(other, Thing_Blamed(ent, t, other), dir, given * 2.0f < 120.0f ? 120.0f : given * 2.0f, qtrue);
	extern qboolean G_RagFallStart(gentity_t * ent);
	if (!PM_InKnockDown(&other->client->ps))
	{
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
	VectorCopy(other->client->ps.velocity, his_was);
	vec3_t blow = {};
	VectorScale(along, given, blow);
	if (from_above)
	{
		VectorMA(blow, given * THING_FOLD, dir, blow);
	}
	VectorAdd(his_was, blow, other->client->ps.velocity); // (G_JoltRag gives his parts this, most to his chest)
	vec3_t vel = {};
	VectorMA(came, given - into, along, vel);
	MDP_SetVelocity(ent->s.number, vel);
	MDP_Wake(ent->s.number);
	if (!G_RagFallStart(other) || !Jolt_RagNow(other))
	{
		// (no ragdoll of the physics for him after all: as Jolt_KnockDown - pushed along the floor)
		VectorMA(his_was, given > THING_PUSH_SPEED ? THING_PUSH_SPEED : given, dir, other->client->ps.velocity);
		return;
	}
	extern void G_JoltRagStruck(const gentity_t * ent);
	G_JoltRagStruck(other);
	// the blow hurts him as a hit of the thing did (Jolt_Hit); his throw is the physics' - the knockback is left out
	if (other->takedamage && k.speed >= 150.0f || k.speed >= 400.0f)
	{
		trace_t tr = {};
		tr.entityNum = other->s.number;
		tr.fraction = 0.0f;
		VectorCopy(other->currentOrigin, tr.endpos);
		VectorScale(k.dir, -1.0f, tr.plane.normal);
		vec3_t kept = {}, his = {};
		VectorCopy(ent->s.pos.trDelta, kept);
		VectorCopy(other->client->ps.velocity, his);
		VectorScale(k.dir, k.speed, ent->s.pos.trDelta); // (DoImpact reads the speed here)
		DoImpact(ent, other, k.speed >= 400.0f ? qtrue : qfalse, &tr);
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
static void Jolt_Weights(const float frame)
{
	if (frame <= 0.0f)
	{
		return;
	}
	for (int n = 0; n < globals.num_entities && n < ENTITYNUM_WORLD; n++)
	{
		const gentity_t* e = &g_entities[n];
		if (!e->inuse || !e->client || e->health <= 0)
		{
			continue;
		}
		const int under = e->client->ps.groundEntityNum;
		if (under < 0 || under >= ENTITYNUM_WORLD || s_jolt[under].kind != JOLT_THING)
		{
			continue;
		}
		const gentity_t* thing = &g_entities[under];
		const thing_t* t = Thing_Get(thing);
		if (!t || t->holder != ENTITYNUM_NONE)
		{
			continue;
		}
		// the middle of where his feet overlap its top
		vec3_t point = {};
		for (int i = 0; i < 2; i++)
		{
			const float low = e->currentOrigin[i] + e->mins[i], high = e->currentOrigin[i] + e->maxs[i];
			const float its_low = thing->currentOrigin[i] + thing->mins[i], its_high = thing->currentOrigin[i] + thing->maxs[i];
			const float a = low > its_low ? low : its_low, b = high < its_high ? high : its_high;
			point[i] = a < b ? 0.5f * (a + b) : 0.5f * (its_low + its_high);
		}
		point[2] = e->currentOrigin[2] + e->mins[2];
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
		VectorCopy(point, m->pressAt);
		m->pressTime = level.time;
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
		if (!e->inuse || !e->client || e->health <= 0 || e->client->ps.groundEntityNum == ENTITYNUM_NONE)
		{
			continue;
		}
		const usercmd_t* cmd = &e->client->usercmd;
		if (!cmd->forwardmove && !cmd->rightmove)
		{
			continue;
		}
		// where he wants to go, and how fast
		const float yaw = DEG2RAD(e->client->ps.viewangles[YAW]);
		vec3_t wish = { cosf(yaw) * cmd->forwardmove + sinf(yaw) * cmd->rightmove, sinf(yaw) * cmd->forwardmove - cosf(yaw) * cmd->rightmove,
			0.0f };
		const float keys = VectorNormalize(wish);
		const float speed = e->client->ps.speed * (keys < 127.0f ? keys / 127.0f : 1.0f);
		const float reach = 2.0f + speed * frame; // (it went on by a frame since the game stopped him at it)
		vec3_t low = {}, high = {}, near_low = {}, near_high = {};
		VectorAdd(e->currentOrigin, e->mins, low);
		VectorAdd(e->currentOrigin, e->maxs, high);
		VectorCopy(low, near_low);
		VectorCopy(high, near_high);
		for (int i = 0; i < 2; i++)
		{
			near_low[i] -= reach;
			near_high[i] += reach;
		}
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
			if (kind != THING_OBJECT && kind != THING_PROP)
			{
				continue;
			}
			vec3_t its_low = {}, its_high = {};
			VectorAdd(thing->currentOrigin, thing->mins, its_low);
			VectorAdd(thing->currentOrigin, thing->maxs, its_high);
			if (its_high[2] <= low[2] + STEPSIZE || its_low[2] >= high[2])
			{
				continue; // (so low he steps onto it, or above his head)
			}
			// the side of it he is at: close to it that way, beside it the other way
			int axis = -1;
			float side = 0.0f;
			for (int i = 0; i < 2; i++)
			{
				const int j = 1 - i;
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
			const thing_t* t = Thing_Get(thing);
			const float mass = MDP_Mass(thing->s.number);
			if (!t || t->holder != ENTITYNUM_NONE || mass <= 0.0f)
			{
				continue;
			}
			vec3_t at = {}, vel = {};
			MDP_Get(thing->s.number, at, nullptr, vel);
			const float want = (speed < THING_PUSH_WALK ? speed : THING_PUSH_WALK) * wish[axis] * side - vel[axis] * side;
			if (want <= 0.0f)
			{
				continue; // (it goes as fast as he does)
			}
			const float most = THING_PUSH_GRIP * THING_STAND_WEIGHT * g_gravity->value * frame / mass;
			vec3_t kick = {}, point = {};
			kick[axis] = side * (want < most ? want : most);
			const int j = 1 - axis;
			point[axis] = side > 0.0f ? its_low[axis] : its_high[axis];
			point[j] = 0.5f * ((low[j] > its_low[j] ? low[j] : its_low[j]) + (high[j] < its_high[j] ? high[j] : its_high[j]));
			point[2] = e->currentOrigin[2] < its_low[2] + 1.0f ? its_low[2] + 1.0f
				: e->currentOrigin[2] > its_high[2] - 1.0f ? its_high[2] - 1.0f : e->currentOrigin[2];
			MDP_Kick(thing->s.number, kick, point);
		}
	}
}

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
	char model[MAX_QPATH];
	vec3_t origin, angles, scale;
	int misc; // the client's number of it (CG_MiscEntHide)
	qboolean apart; // its clip brushes were found and kept apart: it can become a thing
	qboolean shared; // another one has a brush of it (two crates in one brush): its box is cut to its model's
	qboolean woken; // a thing now (or gone)
	int brushes[STATIC_MOST_BRUSHES];
	int numBrushes;
	vec3_t mins, maxs; // the box round its brushes (in the world)
	int crate; // one of the map's big crates of brushes: its number there (md_brushcrates.h); -1: a model the map put down
};
static mapStatic_t s_statics[MAX_MAP_STATICS];
static int s_numStatics = 0;

extern void CG_MiscEntHide(int index, qboolean hide); // cg_main.cpp
extern void CG_MiscEntHideFor(int index, int entnum);
extern qboolean CG_MiscEntBounds(int index, vec3_t mins, vec3_t maxs);
extern void CG_CrateHide(int crate); // cg_main.cpp: the map's big crates of brushes
extern void CG_CrateHideFor(int crate, int entnum);
extern qboolean CG_CrateReady(int crate);
extern void CG_CratesReset();

static qboolean Thing_StaticSmall(const vec3_t lo, const vec3_t hi)
{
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

// by its model's name: a crate, a barrel, a chair... - and not part of the room the word list would take too (the rift's
// crystal pillars and lamps, tanks on a wall, a lamp, the seats bolted into a shuttle: all 34 maps' names, DH 2026-12-12)
static qboolean Thing_StaticName(const char* model)
{
	static const char* room[] = { "wall", "lamp", "pilar", "pillar", "floor", "shuttle", "bacta" };
	if (!Thing_PropName(model))
	{
		return qfalse;
	}
	char name[MAX_QPATH];
	Q_strncpyz(name, model, sizeof name);
	Q_strlwr(name);
	for (const char* word : room)
	{
		if (strstr(name, word))
		{
			return qfalse;
		}
	}
	return qtrue;
}

// SP_misc_model_static: one more the map put down
void G_ThingStaticAdd(const gentity_t* ent, const vec3_t scale, const int misc)
{
	Thing_Cvars();
	if (!g_thingMapModels->integer || !g_thingProps->integer || misc < 0 || s_numStatics >= MAX_MAP_STATICS || !ent->model
		|| !Thing_StaticName(ent->model))
	{
		return;
	}
	mapStatic_t* st = &s_statics[s_numStatics++];
	memset(st, 0, sizeof * st);
	Q_strncpyz(st->model, ent->model, sizeof st->model);
	VectorCopy(ent->s.origin, st->origin);
	VectorCopy(ent->s.angles, st->angles);
	VectorCopy(scale, st->scale);
	st->misc = misc;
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
static long Crate_ReadFile(const char* path, void** buffer)
{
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
		const mdCrate_t* crate = MDC_Crate(c);
		mapStatic_t* st = &s_statics[s_numStatics++];
		memset(st, 0, sizeof * st);
		MDC_ModelName(c, st->model, sizeof st->model);
		VectorCopy(crate->origin, st->origin);
		st->angles[YAW] = crate->yaw;
		VectorSet(st->scale, 1.0f, 1.0f, 1.0f);
		st->misc = -1;
		st->crate = c;
	}
}

// may it be a thing: no side longer than twice what a thing may be (t1_sour: 64 x 64 x 128 the most of them)
static qboolean Thing_CrateSmall(const mdCrate_t* crate)
{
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
	static float points[MAX_MAP_STATICS][3];
	static int brushes[MAX_MAP_STATICS];
	for (int i = 0; i < s_numStatics; i++)
	{
		VectorCopy(s_statics[i].origin, points[i]);
		const mdCrate_t* crate = s_statics[i].crate >= 0 ? MDC_Crate(s_statics[i].crate) : nullptr;
		if (!crate)
		{
			points[i][2] += STATIC_POINT_UP;
		}
		brushes[i] = crate ? crate->brush : -1;
	}
	MDP_MapApartPoints(points, brushes, s_numStatics);
}

static qboolean Thing_StaticShares(const mapStatic_t* a, const mapStatic_t* b)
{
	for (int i = 0; i < a->numBrushes; i++)
	{
		for (int j = 0; j < b->numBrushes; j++)
		{
			if (a->brushes[i] == b->brushes[j])
			{
				return qtrue;
			}
		}
	}
	return qfalse;
}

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
		mapStatic_t* st = &s_statics[i];
		int brushes[16];
		const int n = MDP_MapApart(i, brushes, 16, st->mins, st->maxs);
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
		qboolean small = qtrue;
		for (int k = 0; k < 3; k++)
		{
			small = small && st->maxs[k] - st->mins[k] <= 2.0f * g_thingMaxSize->value + STATIC_SIZE_SLACK ? qtrue : qfalse;
		}
		if (!small)
		{
			continue;
		}
		st->apart = qtrue;
		st->numBrushes = n;
		memcpy(st->brushes, brushes, n * sizeof brushes[0]);
	}
	for (int i = 0; i < s_numStatics; i++)
	{
		for (int j = i + 1; j < s_numStatics; j++)
		{
			if (s_statics[i].apart && s_statics[j].apart && Thing_StaticShares(&s_statics[i], &s_statics[j]))
			{
				if (s_statics[i].crate >= 0 && s_statics[j].crate >= 0)
				{
					continue; // (the crates one block shows: they go together - Thing_CrateWake)
				}
				if (s_statics[i].crate >= 0 || s_statics[j].crate >= 0)
				{
					// a model whose point found a big crate's brush: not its own clip brush - the model stays as it is
					(s_statics[i].crate >= 0 ? s_statics[j] : s_statics[i]).apart = qfalse;
					continue;
				}
				s_statics[i].shared = s_statics[j].shared = qtrue;
			}
		}
	}
	for (int i = 0; i < s_numStatics; i++)
	{
		mapStatic_t* st = &s_statics[i];
		if (st->apart && !st->shared && st->crate < 0 && !Thing_StaticSmall(st->mins, st->maxs))
		{
			st->apart = qfalse;
		}
	}
	Thing_StaticsLoaded();
}

// the box it takes as a thing: its brushes'; sharing them (a stack in one brush), the part of it its model fills. qfalse: it
// cannot be one (too big; its model not known yet - the client loads them after the map)
static qboolean Thing_StaticBox(const mapStatic_t* st, vec3_t lo, vec3_t hi)
{
	VectorCopy(st->mins, lo);
	VectorCopy(st->maxs, hi);
	if (!st->shared)
	{
		return qtrue;
	}
	vec3_t model_lo = {}, model_hi = {};
	if (!CG_MiscEntBounds(st->misc, model_lo, model_hi))
	{
		return qfalse;
	}
	for (int k = 0; k < 3; k++)
	{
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
	for (int j = 0; j < s_numStatics; j++)
	{
		const mapStatic_t* other = &s_statics[j];
		if (j == i || !other->apart || other->woken)
		{
			continue;
		}
		const qboolean on_it = fabsf(other->mins[2] - st->maxs[2]) <= 2.0f && other->mins[0] < st->maxs[0] - 1.0f
			&& other->maxs[0] > st->mins[0] + 1.0f && other->mins[1] < st->maxs[1] - 1.0f && other->maxs[1] > st->mins[1] + 1.0f
			? qtrue : qfalse;
		if (on_it || Thing_StaticShares(st, other))
		{
			Thing_StaticWake(j);
		}
	}
}

// is there room for one more model the game names (MAX_MODELS: past it G_ModelIndex wrote over the sounds' names)? Some
// are left for what the game itself names later.
constexpr int CRATE_MODELS_LEFT = 32;

// how many more models the game may name (-1: 'name' is one already)
static int Thing_ModelsLeft(const char* name)
{
	for (int i = 1; i < MAX_MODELS; i++)
	{
		char s[MAX_QPATH] = {};
		gi.GetConfigstring(CS_MODELS + i, s, sizeof s);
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
	int needed = 0;
	for (int j = 0; j < s_numStatics; j++)
	{
		const mapStatic_t* o = &s_statics[j];
		if (o->crate < 0 || o->woken || !o->apart || o->numBrushes != 1 || o->brushes[0] != st->brushes[0])
		{
			continue;
		}
		if (!CG_CrateReady(o->crate))
		{
			return qfalse;
		}
		if (Thing_ModelsLeft(o->model) >= 0)
		{
			needed++;
		}
	}
	const int left = Thing_ModelsLeft(nullptr);
	return needed <= left ? qtrue : qfalse;
}

// a big crate of the map's brushes becomes an entity - a thing - where it stands, with the model the client made of it;
// nullptr: it cannot (the client cannot draw it so yet - its renderer cannot hide the world's surfaces, or the map is not
// loaded there yet -, or there is no room for one more model). The others of its brush go with it (Thing_StaticWakeOnIt).
static gentity_t* Thing_CrateWake(const int i)
{
	mapStatic_t* st = &s_statics[i];
	const mdCrate_t* crate = MDC_Crate(st->crate);
	if (!crate || !Thing_CrateBrushReady(st))
	{
		return nullptr;
	}
	gentity_t* ent = G_Spawn();
	if (!ent)
	{
		return nullptr;
	}
	ent->classname = "misc_map_crate";
	ent->model = G_NewString(st->model);
	ent->s.modelindex = G_ModelIndex(st->model);
	ent->spawnflags = 1; // (solid, as a misc_model_breakable that blocks)
	ent->contents = CONTENTS_SOLID | CONTENTS_OPAQUE | CONTENTS_BODY | CONTENTS_MONSTERCLIP | CONTENTS_BOTCLIP;
	ent->count = i; // (a loaded game finds it again by this)
	if (fabsf(crate->yaw) > 0.01f)
	{
		// turned as the map has it: its box as it lies (s.userVec1 / 2, as of one the physics turned), the upright one round it
		VectorCopy(crate->half, ent->s.userVec2);
		VectorSet(ent->s.userVec1, 0.0f, crate->yaw, 0.0f);
		VectorSubtract(crate->mins, crate->origin, ent->mins);
		VectorSubtract(crate->maxs, crate->origin, ent->maxs);
	}
	else
	{
		VectorScale(crate->half, -1.0f, ent->mins);
		VectorCopy(crate->half, ent->maxs);
	}
	G_SetOrigin(ent, st->origin);
	G_SetAngles(ent, st->angles);
	gi.linkentity(ent);
	Thing_StaticGone(i, ent, qfalse);
	Thing_StaticWakeOnIt(i);
	return ent;
}

// it becomes an entity - a thing - where it stands; nullptr: it cannot
static gentity_t* Thing_StaticWake(const int i)
{
	mapStatic_t* st = &s_statics[i];
	if (!st->apart || st->woken)
	{
		return nullptr;
	}
	if (st->crate >= 0)
	{
		return Thing_CrateWake(i);
	}
	vec3_t lo = {}, hi = {};
	if (st->shared)
	{
		// all that share its brushes go with it: each must be able to (else none - the brush stays for them)
		for (int j = 0; j < s_numStatics; j++)
		{
			vec3_t other_lo = {}, other_hi = {};
			if (s_statics[j].apart && !s_statics[j].woken && (j == i || Thing_StaticShares(st, &s_statics[j]))
				&& !Thing_StaticBox(&s_statics[j], other_lo, other_hi))
			{
				if (CG_MiscEntBounds(s_statics[j].misc, other_lo, other_hi))
				{
					for (int k = 0; k < s_numStatics; k++)
					{
						if (k == i || Thing_StaticShares(st, &s_statics[k]))
						{
							s_statics[k].apart = qfalse; // (too big: never)
						}
					}
				}
				return nullptr;
			}
		}
	}
	if (!Thing_StaticBox(st, lo, hi))
	{
		return nullptr;
	}
	// drawn as the client makes it closed - the side it stood on, any hole that looks down (md_closedmodel.h; DH
	// 2026-12-12: "die anderen map objekte sind unten auch ohne texturen") - if there is room for one more model's name
	char drawn[MAX_QPATH];
	if (!MDM_ClosedName(st->model, drawn, sizeof drawn))
	{
		Q_strncpyz(drawn, st->model, sizeof drawn);
	}
	if (!Thing_ModelsLeft(drawn))
	{
		return nullptr; // (past MAX_MODELS G_ModelIndex writes over the sounds' names)
	}
	gentity_t* ent = G_Spawn();
	if (!ent)
	{
		return nullptr;
	}
	ent->classname = "misc_model_static";
	ent->model = G_NewString(st->model); // (a loaded game finds it again by this - Thing_StaticsLoaded)
	ent->s.modelindex = G_ModelIndex(drawn);
	if (st->scale[0] != 1.0f || st->scale[1] != 1.0f || st->scale[2] != 1.0f)
	{
		VectorCopy(st->scale, ent->s.modelScale);
	}
	ent->spawnflags = 1; // (solid, as a misc_model_breakable that blocks)
	ent->contents = CONTENTS_SOLID | CONTENTS_OPAQUE | CONTENTS_BODY | CONTENTS_MONSTERCLIP | CONTENTS_BOTCLIP;
	ent->count = i; // (a loaded game finds it again by this)
	VectorSubtract(lo, st->origin, ent->mins);
	VectorSubtract(hi, st->origin, ent->maxs);
	G_SetOrigin(ent, st->origin);
	G_SetAngles(ent, st->angles);
	gi.linkentity(ent);
	Thing_StaticGone(i, ent, qfalse);
	Thing_StaticWakeOnIt(i);
	return ent;
}

// where a line from 'eye' along 'forward' goes into the box (units along it; -1: it does not, within 'range')
static float Thing_BoxLineEnters(const vec3_t lo, const vec3_t hi, const vec3_t eye, const vec3_t forward, const float range)
{
	float enter = 0.0f, leave = range;
	for (int k = 0; k < 3; k++)
	{
		if (fabsf(forward[k]) < 1.0e-6f)
		{
			if (eye[k] < lo[k] || eye[k] > hi[k])
			{
				return -1.0f;
			}
			continue;
		}
		float t1 = (lo[k] - eye[k]) / forward[k], t2 = (hi[k] - eye[k]) / forward[k];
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
	gi.trace(&tr, eye, vec3_origin, vec3_origin, point, self ? self->s.number : ENTITYNUM_NONE, MASK_OPAQUE | CONTENTS_SOLID,
		static_cast<EG2_Collision>(0), 0);
	if (tr.fraction >= 1.0f)
	{
		return qtrue;
	}
	for (int k = 0; k < 3; k++)
	{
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
	int looked_at = -1, best = -1;
	float looked_at_enter = range, best_dot = 0.978f;
	vec3_t best_point = {};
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
			middle[k] = 0.5f * (st->mins[k] + st->maxs[k]);
		}
		VectorSubtract(middle, eye, dir);
		const float along = DotProduct(dir, forward);
		if (along < 8.0f || along > range + 64.0f)
		{
			continue;
		}
		const float enter = Thing_BoxLineEnters(st->mins, st->maxs, eye, forward, range);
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
		vec3_t on_line = {}, nearest = {};
		VectorMA(eye, along, forward, on_line);
		for (int k = 0; k < 3; k++)
		{
			nearest[k] = on_line[k] < st->mins[k] ? st->mins[k] : on_line[k] > st->maxs[k] ? st->maxs[k] : on_line[k];
		}
		VectorSubtract(nearest, eye, dir);
		const float dist = VectorNormalize(dir);
		if (dist > range || dist < 1.0f)
		{
			continue;
		}
		const float dot = DotProduct(dir, forward);
		if (dot > best_dot)
		{
			best = i;
			best_dot = dot;
			VectorMA(eye, dist - 1.0f, dir, best_point);
		}
	}
	if (looked_at >= 0)
	{
		vec3_t at = {};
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
	if (cone >= 1.0f)
	{
		Thing_StaticsAim(self, eye, forward, radius);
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
		vec3_t v = {}, middle = {}, dir = {};
		for (int k = 0; k < 3; k++)
		{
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
void G_ThingStaticsBlast(const vec3_t origin, const float radius)
{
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
			nearest[k] = origin[k] < st->mins[k] ? st->mins[k] : origin[k] > st->maxs[k] ? st->maxs[k] : origin[k];
			v[k] = nearest[k] - origin[k];
			middle[k] = 0.5f * (st->mins[k] + st->maxs[k]);
		}
		if (VectorLength(v) >= radius)
		{
			continue;
		}
		// (seen from where it went off: its middle, or the point of it nearest to that - one that went off on it or under it)
		if (!Thing_StaticSeen(nullptr, st, origin, middle) && !Thing_StaticSeen(nullptr, st, origin, nearest))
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
		static const mdPhysImport_t imports = { Jolt_Print, Jolt_ReadFile, Jolt_FreeFile };
		MDP_Start(&imports);
		Thing_StaticsCrates(); // (its big crates of brushes, after its models)
		Thing_StaticsPoints(); // (the map's own crates: their clip brushes kept apart)
		MDP_LoadMap(va("maps/%s.bsp", level.mapname), CONTENTS_SOLID | CONTENTS_PLAYERCLIP);
		Thing_StaticsRead();
	}
	if (!MDP_MapLoaded())
	{
		return;
	}
	const float frame = (level.time - level.previousTime) * 0.001f;
	Jolt_Obstacles(frame);
	Jolt_Weights(frame);
	Jolt_Loads();
	Jolt_Pushes(frame);
	G_JoltRagBeforeStep(frame);
	MDP_Step(frame, g_gravity->value);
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
		Jolt_Hit(hits[h].entA, hits[h].entB, hits[h].speed, hits[h].point, hits[h].normal, !b_body || hits[h].lead == 0 ? qtrue : qfalse);
		Jolt_Hit(hits[h].entB, hits[h].entA, hits[h].speed, hits[h].point, back, !a_body || hits[h].lead == 1 ? qtrue : qfalse);
	}
	G_JoltRagFrame(); // (the bodies go where their ragdolls lie now)
}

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

// A Force push or pull of a body: it goes as the Force sends it ('t->vel') and turns as its sender looked at it - over its
// middle it tips away from him, under it towards him, at its side it turns round; looked at its middle, it does not turn.
// qfalse: no such push, one whose sender did not look at it (one of the others in the push's cone, a script's throw) or one
// that turned it already: its speed is to be set as it is.
static qboolean Jolt_AimedPush(const gentity_t* ent, thing_t* t)
{
	const int n = ent->s.number;
	if (ent->forcePushTime <= level.time || ent->forcePushTime == t->aimedPush || ent->forcePuller < 0
		|| ent->forcePuller >= ENTITYNUM_WORLD || !g_entities[ent->forcePuller].inuse || !g_entities[ent->forcePuller].client)
	{
		return qfalse;
	}
	const gentity_t* sender = &g_entities[ent->forcePuller];
	t->aimedPush = ent->forcePushTime;
	vec3_t eye = {}, forward = {}, middle = {}, origin = {}, now = {}, dv = {}, off = {}, point = {}, low = {}, high = {};
	VectorCopy(sender->client->renderInfo.eyePoint, eye);
	AngleVectors(sender->client->ps.viewangles, forward, nullptr, nullptr);
	MDP_GetCentre(n, middle);
	MDP_Get(n, origin, nullptr, now);
	VectorSubtract(t->vel, now, dv);
	VectorSubtract(middle, eye, off);
	const float ahead = DotProduct(off, forward), size = VectorLength(dv);
	if (ahead <= 0.0f || size <= 1.0f)
	{
		return qfalse;
	}
	// does his line of sight go through it (its box, a little wider)?
	float enter = 0.0f, leave = 1.0e9f;
	for (int i = 0; i < 3; i++)
	{
		low[i] = ent->currentOrigin[i] + ent->mins[i];
		high[i] = ent->currentOrigin[i] + ent->maxs[i];
		if (fabsf(forward[i]) < 1.0e-6f)
		{
			if (eye[i] < low[i] - THING_PUSH_SLACK || eye[i] > high[i] + THING_PUSH_SLACK)
			{
				return qfalse;
			}
			continue;
		}
		float a = (low[i] - THING_PUSH_SLACK - eye[i]) / forward[i], b = (high[i] + THING_PUSH_SLACK - eye[i]) / forward[i];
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
	for (int i = 0; i < 3; i++)
	{
		const float at = eye[i] + forward[i] * ahead;
		off[i] = (at < low[i] ? low[i] : at > high[i] ? high[i] : at) - middle[i];
	}
	const float along = DotProduct(off, dv) / size;
	for (int i = 0; i < 3; i++)
	{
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
	gentity_t* entity_list[32];
	vec3_t box_min = {}, box_max = {};
	for (int i = 0; i < 3; i++)
	{
		box_min[i] = ent->currentOrigin[i] + ent->mins[i] - 1.0f;
		box_max[i] = ent->currentOrigin[i] + ent->maxs[i] + 1.0f;
	}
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
		gi.trace(&tr, who->currentOrigin, who->mins, who->maxs, who->currentOrigin, who->s.number, mask, static_cast<EG2_Collision>(0), 0);
		if (!tr.startsolid || tr.entityNum != ent->s.number)
		{
			continue; // (not in it)
		}
		vec3_t above = {};
		VectorCopy(who->currentOrigin, above);
		above[2] += STEPSIZE;
		gi.trace(&tr, above, who->mins, who->maxs, who->currentOrigin, who->s.number, mask, static_cast<EG2_Collision>(0), 0);
		if (tr.startsolid || tr.allsolid || tr.fraction >= 1.0f)
		{
			continue; // (no room over him, or in it deeper than a step)
		}
		VectorCopy(tr.endpos, who->client->ps.origin);
		VectorCopy(tr.endpos, who->currentOrigin);
		gi.linkentity(who);
	}
}

// one game frame of a thing that is a body. qtrue: done here
static qboolean Jolt_Run(gentity_t* ent, thing_t* t)
{
	const int n = ent->s.number;
	joltMirror_t* m = &s_jolt[n];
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
		m->kind = JOLT_THING;
		m->stamp = ent->freetime;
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
		if (t->holder != ENTITYNUM_NONE)
		{
			G_ThingLetGo(ent);
			t->thrownTime = level.time + THING_THROWN_TIME;
		}
		if (ent->s.pos.trType == TR_GRAVITY)
		{
			EvaluateTrajectoryDelta(&ent->s.pos, level.time, t->vel);
		}
		else
		{
			VectorCopy(ent->s.pos.trDelta, t->vel);
		}
		Thing_Pushed(ent, t);
		if (!Jolt_AimedPush(ent, t))
		{
			MDP_SetVelocity(n, t->vel);
		}
	}

	gentity_t* holder = nullptr;
	if (t->holder != ENTITYNUM_NONE)
	{
		holder = &g_entities[t->holder];
		if (level.time - t->holdTime > THING_HOLD_TIMEOUT || !holder->inuse || !holder->client || holder->health <= 0)
		{
			G_ThingLetGo(ent);
			holder = nullptr;
		}
	}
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
		most = most > THING_HOLD_SPEED ? THING_HOLD_SPEED : most < 150.0f ? 150.0f : most;
		const float speed = VectorLength(want);
		if (speed > most)
		{
			VectorScale(want, most / speed, want);
		}
		VectorMA(want, THING_WIND_HELD, wind, want); // (it sways in the hand)
		// A hand has a most force: its speed changes by at most THING_HOLD_ACCEL a second. (Set outright every frame it was
		// driven into a wall with up to 500 units / s each frame and pressed there it shook and knocked - DH 2026-12-10:
		// "wenn ich dauerhaft die kiste dagegen druecke dann shaked sie ... und gibt dauerhaft sound von sich".)
		vec3_t place = {}, had = {}, change = {};
		MDP_Get(n, place, nullptr, had);
		VectorSubtract(want, had, change);
		const float most_change = THING_HOLD_ACCEL * (level.time - level.previousTime) * 0.001f;
		const float change_length = VectorLength(change);
		if (change_length > most_change)
		{
			VectorScale(change, most_change / change_length, change);
		}
		VectorAdd(had, change, want);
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

	// where it is now, how it is turned, the box round it
	vec3_t origin = {}, angles = {}, vel = {}, mins = {}, maxs = {};
	MDP_Get(n, origin, angles, vel);
	MDP_GetBounds(n, mins, maxs);
	if (origin[2] < -65536.0f)
	{
		MDP_MakeDynamic(n, 0); // (out of the world: it stays where it fell to)
	}
	VectorCopy(origin, ent->currentOrigin);
	VectorCopy(angles, ent->currentAngles);
	VectorCopy(mins, ent->mins);
	VectorCopy(maxs, ent->maxs);
	// and its box as it lies, for the engine's traces (qcommon/q_turnedbox.h): who stands on it stands on its top aslant,
	// not on the upright box round it - that grew over his feet when it tipped by a hair, and he stuck in it
	if (!MDP_GetBox(n, ent->s.userVec2, ent->s.userVec1))
	{
		VectorClear(ent->s.userVec1);
		VectorClear(ent->s.userVec2);
	}
	t->awake = holder || MDP_Awake(n) ? qtrue : qfalse;
	if (t->awake)
	{
		VectorCopy(vel, t->vel);
		VectorCopy(origin, ent->s.pos.trBase);
		VectorCopy(vel, ent->s.pos.trDelta); // (not drawn from; what it hits reads its speed here)
		ent->s.pos.trType = TR_INTERPOLATE;
		ent->s.pos.trTime = level.time;
		ent->s.pos.trDuration = 0;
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
	gi.linkentity(ent);
	if (t->awake)
	{
		Jolt_LiftOut(ent);
	}
	Thing_ModelScript(ent);
	return qtrue;
}

// an explosion near a thing (G_RadiusDamage, after its damage): with g_thingPhysics 2 the thing is thrown - harder the
// nearer and the lighter, as a player's knockback - and turned, as the blast takes it at the side that faces it. (The
// engine's knockback does not move a thing at rest; the speed it gave one in motion is this one.)
void G_ThingBlast(gentity_t* ent, const vec3_t origin, const float points)
{
	if (!ent || !ent->inuse || ent->client || ent->s.eType == ET_ITEM || points <= 0.0f || !Jolt_On() || !G_ThingClaim(ent))
	{
		return;
	}
	thing_t* t = &s_things[ent->s.number];
	if (s_jolt[ent->s.number].kind != JOLT_THING && !Jolt_Run(ent, t))
	{
		return;
	}
	if (t->holder != ENTITYNUM_NONE)
	{
		G_ThingLetGo(ent); // (torn out of the hand)
		t->thrownTime = level.time + THING_THROWN_TIME;
	}
	vec3_t middle = {}, dir = {}, hit = {};
	G_ThingMiddle(ent, middle);
	for (int i = 0; i < 3; i++)
	{
		const float low = ent->currentOrigin[i] + ent->mins[i], high = ent->currentOrigin[i] + ent->maxs[i];
		hit[i] = origin[i] < low ? low : origin[i] > high ? high : origin[i]; // (the point of it nearest to the blast)
	}
	VectorSubtract(middle, origin, dir);
	dir[2] += 24.0f; // (as G_RadiusDamage: a little up)
	VectorNormalize(dir);
	float speed = g_knockback->value * points / Thing_Mass(ent) * 0.8f;
	speed = speed > THING_BLAST_SPEED ? THING_BLAST_SPEED : speed;
	VectorScale(dir, speed, dir);
	MDP_Kick(ent->s.number, dir, hit);
	VectorCopy(t->vel, ent->s.pos.trDelta); // (not a push for Jolt_Run: the knockback's speed is left out)
	ent->s.pos.trType = TR_INTERPOLATE;
	Thing_WakeAbove(ent);
}

// One of the map's own crates at the point a shot or a blade landed on ('normal': of the face it met - a little in from
// there is inside its box, not in the floor or the wall beside it): it becomes a thing. No such crate there: nothing.
static gentity_t* Thing_StaticWakeAt(const vec3_t at, const vec3_t normal)
{
	vec3_t in = {};
	VectorMA(at, -THING_HIT_INSIDE, normal, in);
	for (int i = 0; i < s_numStatics; i++)
	{
		const mapStatic_t* st = &s_statics[i];
		if (!st->apart || st->woken)
		{
			continue;
		}
		int k = 0;
		for (; k < 3; k++)
		{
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
	return nullptr;
}

// A hit lands on a thing (g_thingPhysics 2) - the team 2026-12-13: "physics objects also lack saber interaction"; DH: the
// blasters too. It is knocked the way the hit goes, by the hit's damage and the thing's weight as a player's knockback
// - a part of it: a bolt nudges a crate, throwing it is the explosion's (G_ThingBlast) -, and turned as the hit takes it
// off its middle. 'other' is what the trace met; the world: the map's own crate there becomes a thing first. 'pause':
// no second knock within so many ms (a blade is in it for several frames of one swing). Not one held in a hand or a grip.
static qboolean Thing_Knock(gentity_t* other, const vec3_t at, const vec3_t normal, const vec3_t dir, const float points,
	const int pause)
{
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
	const int n = other->s.number;
	thing_t* t = &s_things[n];
	if (s_knockTime[n] > level.time + pause)
	{
		s_knockTime[n] = 0; // (from a game played before this one was loaded)
	}
	if (t->holder != ENTITYNUM_NONE || (pause && level.time < s_knockTime[n]))
	{
		return qfalse;
	}
	vec3_t dv = {};
	VectorCopy(dir, dv);
	if (VectorNormalize(dv) < 0.001f || (s_jolt[n].kind != JOLT_THING && !Jolt_Run(other, t)))
	{
		return qfalse;
	}
	float speed = g_knockback->value * points / Thing_Mass(other) * THING_HIT_PUSH;
	speed = speed > THING_HIT_SPEED ? THING_HIT_SPEED : speed;
	VectorScale(dv, speed, dv);
	MDP_Shove(n, dv, at, THING_HIT_TURN);
	VectorCopy(t->vel, other->s.pos.trDelta); // (not a push for Jolt_Run, as G_ThingBlast)
	other->s.pos.trType = TR_INTERPOLATE;
	Thing_WakeAbove(other);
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
	for (int k = 0; k < 3; k++)
	{
		const float way = to[k] - from[k];
		if (fabsf(way) < 1.0e-6f)
		{
			if (from[k] < mins[k] || from[k] > maxs[k])
			{
				return -1.0f;
			}
			continue;
		}
		float a = (mins[k] - from[k]) / way, b = (maxs[k] - from[k]) / way;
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
		if (part >= 0.0f && part < nearest)
		{
			nearest = part;
			hit_static = i;
		}
	}
	gentity_t* entity_list[64];
	vec3_t box_min = {}, box_max = {};
	for (int i = 0; i < 3; i++)
	{
		box_min[i] = base[i] < tip[i] ? base[i] : tip[i];
		box_max[i] = base[i] > tip[i] ? base[i] : tip[i];
	}
	const int num = gi.EntitiesInBox(box_min, box_max, entity_list, 64);
	for (int i = 0; i < num; i++)
	{
		gentity_t* other = entity_list[i];
		if (!other || other == self || !other->inuse || other->client || !G_ThingBlastable(other))
		{
			continue;
		}
		const float part = Thing_LineIntoBox(base, tip, other->absmin, other->absmax);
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
	vec3_t at = {};
	for (int i = 0; i < 3; i++)
	{
		at[i] = base[i] + nearest * (tip[i] - base[i]);
	}
	// the way the blade goes, and a little away from him - and not mostly down: a chop from above only pressed it into
	// the floor, and nothing was seen of the blow (jp_th_mp5)
	vec3_t way = {}, away = {};
	VectorCopy(swing, way);
	G_ThingMiddle(hit, away);
	VectorSubtract(away, self->currentOrigin, away);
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
		s_joltFrameTime = level.time;
		Jolt_Frame(); // (once a frame, before the first thing: the physics world goes on)
	}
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
			Thing_WakeAbove(ent);
		}
		if (t->awake && ent->s.pos.trType == TR_INTERPOLATE)
		{
			if (ent->svFlags & SVF_BROKEN && !t->grounded)
			{
				// broken in the air: what is left of it lies on the floor under it
				trace_t tr;
				vec3_t below = {};
				VectorCopy(ent->currentOrigin, below);
				below[2] -= 4096.0f;
				gi.trace(&tr, ent->currentOrigin, ent->mins, ent->maxs, below, ent->s.number, MASK_SOLID, static_cast<EG2_Collision>(0), 0);
				if (!tr.allsolid && tr.fraction < 1.0f)
				{
					VectorCopy(tr.endpos, ent->currentOrigin);
				}
			}
			G_SetOrigin(ent, ent->currentOrigin); // (it stays where it is)
			gi.linkentity(ent);
		}
		memset(t, 0, sizeof * t); // (the holder's note stays: his grip ends on something that was a thing - G_ThingGripEnd)
		if (s_jolt[ent->s.number].kind == JOLT_THING)
		{
			Jolt_Forget(ent->s.number);
		}
		return qfalse;
	}
	const float frame = (level.time - level.previousTime) * 0.001f;
	const qboolean is_item = ent->s.eType == ET_ITEM ? qtrue : qfalse;
	if (!is_item && Jolt_On() && Jolt_Run(ent, t))
	{
		return qtrue; // (g_thingPhysics 2: a rigid body)
	}

	vec3_t ride_from = {};
	VectorCopy(ent->currentOrigin, ride_from); // (its speed - for what stands on it - counts the way a lift takes it)
	if (!is_item && Thing_Ride(ent, t) && (!ent->inuse || G_ThingKind(ent) == THING_NONE))
	{
		return qtrue; // (crushed)
	}

	if (!t->awake)
	{
		if (ent->s.pos.trType == TR_GRAVITY)
		{
			// somebody else set it going (force push / pull, an explosion's toss)
			EvaluateTrajectoryDelta(&ent->s.pos, level.time, t->vel);
			Thing_Pushed(ent, t);
			t->awake = qtrue;
			t->grounded = qfalse;
			t->groundEnt = ENTITYNUM_NONE;
			t->quiet = 0;
			if (is_item)
			{
				// what stood on it stays on it - lifted with it, taken along by the friction between them (it slides off
				// behind when it is pushed out from under it); what lay on a pick-up item stays behind
				Thing_WakeAbove(ent);
			}
		}
		else if (level.time >= t->checkTime)
		{
			t->checkTime = level.time + THING_CHECK_TIME;
			trace_t tr;
			vec3_t below = {};
			VectorCopy(ent->currentOrigin, below);
			below[2] -= 1.0f;
			Thing_Trace(&tr, ent, ent->currentOrigin, below);
			if (tr.fraction >= 1.0f && !tr.startsolid && !tr.allsolid && g_gravity->value > 0)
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
	else if (ent->s.pos.trType == TR_GRAVITY || !VectorCompare(ent->s.pos.trDelta, t->vel))
	{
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
			EvaluateTrajectoryDelta(&ent->s.pos, level.time, t->vel);
		}
		else
		{
			VectorCopy(ent->s.pos.trDelta, t->vel);
		}
		Thing_Pushed(ent, t);
		t->grounded = qfalse;
		t->groundEnt = ENTITYNUM_NONE;
		t->quiet = 0;
		if (is_item)
		{
			// what stood on it stays on it - lifted with it, taken along by the friction between them (it slides off
			// behind when it is pushed out from under it); what lay on a pick-up item stays behind
			Thing_WakeAbove(ent);
		}
	}

	gentity_t* holder = nullptr;
	if (t->holder != ENTITYNUM_NONE)
	{
		holder = &g_entities[t->holder];
		if (level.time - t->holdTime > THING_HOLD_TIMEOUT || !holder->inuse || !holder->client || holder->health <= 0)
		{
			G_ThingLetGo(ent); // (the grip ended without a word)
			holder = nullptr;
		}
	}

	// a model takes along what stands on it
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
			mass += Thing_Mass(&g_entities[stack[rider]]);
		}
		float most = THING_HOLD_SPEED * 100.0f / mass;
		most = most > THING_HOLD_SPEED ? THING_HOLD_SPEED : most < 150.0f ? 150.0f : most;
		const float speed = VectorLength(want);
		if (speed > most)
		{
			VectorScale(want, most / speed, want);
		}
		VectorCopy(want, t->vel);
		t->grounded = qfalse;
	}
	else
	{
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
		else if (g_gravity->value > 0)
		{
			t->vel[2] -= g_gravity->value * frame;
		}
		const float speed = VectorLength(t->vel);
		if (speed > THING_MAX_SPEED)
		{
			VectorScale(t->vel, THING_MAX_SPEED / speed, t->vel);
		}
	}

	// the move, in up to three pieces: stopped by a floor, turned by a wall
	vec3_t old_origin = {};
	VectorCopy(ent->currentOrigin, old_origin);
	float left = frame;
	Thing_Aside(stack + 1, stack_count - 1, stack_contents + 1, qtrue); // (what stands on it does not stop it)
	for (int bump = 0; bump < 3 && left > 0.0f; bump++)
	{
		vec3_t to = {};
		trace_t tr;
		VectorMA(ent->currentOrigin, left, t->vel, to);
		if (VectorCompare(to, ent->currentOrigin))
		{
			break;
		}
		Thing_Trace(&tr, ent, ent->currentOrigin, to);
		if (tr.allsolid)
		{
			if (holder || ent->flags & FL_FORCE_PULLABLE_ONLY)
			{
				// it stands in something (an ammo rack's items do from the start; pressed into a corner it can end up
				// so): free to come out of it towards where it is wanted, not further in
				trace_t out;
				gi.trace(&out, to, ent->mins, ent->maxs, to, ent->s.number, Thing_Mask(ent), static_cast<EG2_Collision>(0), 0);
				if (!out.startsolid && !out.allsolid)
				{
					VectorCopy(to, ent->currentOrigin);
				}
			}
			else
			{
				VectorClear(t->vel);
				t->grounded = qtrue; // (nowhere to go: it rests)
			}
			break;
		}
		VectorCopy(tr.endpos, ent->currentOrigin);
		if (tr.fraction >= 1.0f)
		{
			break;
		}
		left *= 1.0f - tr.fraction;
		gentity_t* other = tr.entityNum < ENTITYNUM_WORLD ? &g_entities[tr.entityNum] : nullptr;
		// It meets what it hits with the difference of their speeds - a crate brushing a crate that goes the same way
		// hits it softly, one thrown at a player running at it hard. (Its own speed alone hurt: a crate sliding off the
		// one it stood on hurt that one.)
		vec3_t other_speed = {};
		Thing_OtherSpeed(other, other_speed);
		const float into = DotProduct(other_speed, tr.plane.normal) - DotProduct(t->vel, tr.plane.normal);
		if (into > 0.0f)
		{
			// The knock with the speed it really came with in its last frame: held or pushed against a wall it is driven into
			// it every frame but does not move into it - no knock then. (By the speed it was given it knocked five times a
			// second - DH 2026-12-10: "wenn man die gegen eine Wand drueckt, spielt dauerhaft der sound ab".)
			const float knock = DotProduct(other_speed, tr.plane.normal) - DotProduct(t->went, tr.plane.normal);
			Thing_HitSound(ent, t, knock < into ? knock : into);
			if (!is_item && !holder && other && (other->takedamage && into >= 150.0f || into >= 400.0f))
			{
				// a thrown model hurts whom it hits, and itself when it hits hard (as a falling model always did)
				VectorSubtract(t->vel, other_speed, ent->s.pos.trDelta); // (DoImpact reads the speed here)
				DoImpact(ent, other, static_cast<qboolean>(!(tr.surfaceFlags & SURF_NODAMAGE) && into >= 400.0f), &tr);
				if (!ent->inuse || G_ThingKind(ent) == THING_NONE)
				{
					Thing_Aside(stack + 1, stack_count - 1, stack_contents + 1, qfalse);
					return qtrue; // it broke (the next frame clears up)
				}
				VectorCopy(t->vel, ent->s.pos.trDelta);
			}
			if (!is_item && !holder && other && ent->e_TouchFunc != touchF_NULL)
			{
				GEntity_TouchFunc(ent, other, &tr);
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
		// Never left going INTO what it has just touched, not by a rounding error either: a box that lies closer to a
		// wall than the trace's own margin is stopped dead by the slightest move towards it, and what slid along a
		// wall stayed hanging on it (the carried shield item, let go at a slanted wall: it did not fall).
		const float away = DotProduct(t->vel, tr.plane.normal) - DotProduct(other_speed, tr.plane.normal);
		if (away < 2.0f)
		{
			VectorMA(t->vel, 2.0f - away, tr.plane.normal, t->vel);
		}
	}

	// What stands on it is lifted with it, and goes down with it as long as it does not sink faster than a fall. Sideways it
	// is not moved with it: it has its own speed, and the friction between them takes it along (above, in its own frame).
	// (Until 10.12. a stack moved as one, as if glued together - DH: "wie in echt".)
	const float was_up = t->went[2];
	vec3_t move = {};
	VectorSubtract(ent->currentOrigin, old_origin, move);
	if (stack_count > 1)
	{
		qboolean left_behind = qfalse;
		const int own_contents = ent->contents;
		ent->contents = 0;
		if (move[2] > 0.0f)
		{
			const vec3_t up = { 0.0f, 0.0f, move[2] };
			if (Thing_StackRoom(stack + 1, stack_count - 1, up) < 1.0f)
			{
				// they cannot go up so far (a ceiling over them): it cannot either. Back, and again piece by piece - up as
				// far as all of them can, then to the sides by itself. (All of the way or none of it: held up against a
				// ceiling it hung there and would not turn.)
				VectorCopy(old_origin, ent->currentOrigin);
				for (int axis = 2; axis >= 0; axis--)
				{
					trace_t tr;
					vec3_t piece = {}, to = {};
					piece[axis] = move[axis];
					if (piece[axis] == 0.0f)
					{
						continue;
					}
					VectorAdd(ent->currentOrigin, piece, to);
					gi.trace(&tr, ent->currentOrigin, ent->mins, ent->maxs, to, ent->s.number, Thing_Mask(ent), static_cast<EG2_Collision>(0), 0);
					float part = tr.allsolid ? 0.0f : tr.fraction;
					if (axis == 2)
					{
						const float riders_part = Thing_StackRoom(stack + 1, stack_count - 1, piece);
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
					VectorAdd(ent->currentOrigin, piece, ent->currentOrigin);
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
			if (g_gravity->value <= 0.0f || was_up - move[2] / frame > 1.25f * g_gravity->value * frame + 1.0f)
			{
				left_behind = qtrue; // pulled down faster than they fall: they are left in the air and fall after it
			}
			else
			{
				const vec3_t down = { 0.0f, 0.0f, move[2] };
				Thing_StackGo(stack + 1, stack_count - 1, down);
			}
		}
		ent->contents = own_contents;
		Thing_Aside(stack + 1, stack_count - 1, stack_contents + 1, qfalse);
		if (!VectorCompare(move, vec3_origin))
		{
			Thing_StackShow(stack + 1, stack_count - 1); // (awake: the friction takes them along)
			for (int rider = 1; left_behind && rider < stack_count; rider++)
			{
				thing_t* rt = &s_things[stack[rider]];
				rt->grounded = qfalse;
				rt->groundEnt = ENTITYNUM_NONE;
				rt->vel[2] = was_up; // (they went down with it till now)
			}
		}
	}
	if (frame > 0.0f)
	{
		vec3_t went = {};
		VectorSubtract(ent->currentOrigin, ride_from, went);
		t->rise = (went[2] / frame - was_up) / frame;
		VectorScale(went, 1.0f / frame, t->went);
	}

	if (!holder && t->grounded)
	{
		// still something under it?
		trace_t tr;
		vec3_t below = {};
		VectorCopy(ent->currentOrigin, below);
		below[2] -= 1.0f;
		Thing_Trace(&tr, ent, ent->currentOrigin, below);
		if (tr.fraction >= 1.0f && !tr.startsolid && !tr.allsolid)
		{
			t->grounded = qfalse;
			t->groundEnt = ENTITYNUM_NONE;
			t->quiet = 0;
		}
		else
		{
			t->groundEnt = tr.entityNum;
			vec3_t under = {};
			float press = 1.0f;
			const qboolean on_moving = Thing_Under(t, under, &press); // (on a thing in motion it does not come to rest)
			const float slide_x = t->vel[0] - under[0], slide_y = t->vel[1] - under[1];
			vec3_t out = {};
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
						G_RunThink(ent);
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

	// out of the world: gone, as a dropped item is
	if (ent->currentOrigin[2] < MIN_WORLD_COORD + 64 || !holder && is_item && gi.pointcontents(ent->currentOrigin, -1) & CONTENTS_NODROP)
	{
		memset(t, 0, sizeof * t);
		G_FreeEntity(ent);
		return qtrue;
	}

	Thing_Show(ent, t);
	if (!holder && !is_item)
	{
		// a jump pad, a wind tunnel: it throws a model that moves (it writes the speed into the trajectory)
		G_MoverTouchPushTriggers(ent, old_origin);
		if (!ent->inuse)
		{
			return qtrue;
		}
		if (!VectorCompare(ent->s.pos.trDelta, t->vel))
		{
			VectorCopy(ent->s.pos.trDelta, t->vel);
			t->grounded = qfalse;
			t->quiet = 0;
		}
	}
	if (is_item)
	{
		G_RunThink(ent); // (an item's own think goes on: a dropped weapon's time runs out)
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
	trace_t tr;
	gi.trace(&tr, eye, vec3_origin, vec3_origin, point, self->s.number, MASK_FORCE_PUSH, static_cast<EG2_Collision>(0), 0);
	return tr.fraction >= 1.0f || tr.entityNum == ent->s.number ? qtrue : qfalse;
}

static qboolean Thing_Seen(const gentity_t* self, const gentity_t* ent, const vec3_t eye)
{
	vec3_t middle = {};
	G_ThingMiddle(ent, middle);
	return Thing_SeenAt(self, ent, eye, middle);
}

// how far along his line of sight ('eye', 'forward' of length 1) it goes into the box of 'ent', within 'range' - or -1:
// it does not
static float Thing_LineEnters(const gentity_t* ent, const vec3_t eye, const vec3_t forward, const float range)
{
	float enter = 0.0f, leave = range;
	for (int i = 0; i < 3; i++)
	{
		const float low = ent->currentOrigin[i] + ent->mins[i] - eye[i], high = ent->currentOrigin[i] + ent->maxs[i] - eye[i];
		if (fabsf(forward[i]) < 0.0001f)
		{
			if (low > 0.0f || high < 0.0f)
			{
				return -1.0f; // (beside it all the way)
			}
			continue;
		}
		float near_side = low / forward[i], far_side = high / forward[i];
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
	Thing_Cvars();
	if (!g_thingPhysics->integer || !Thing_MayHold(self))
	{
		return nullptr;
	}
	if (g_thingPhysics->integer == 2)
	{
		Thing_StaticsAim(self, eye, forward, range); // (one of the map's own crates he aims at: a thing now)
	}
	static gentity_t* entity_list[MAX_GENTITIES];
	vec3_t box_min = {}, box_max = {};
	for (int i = 0; i < 3; i++)
	{
		box_min[i] = eye[i] - range;
		box_max[i] = eye[i] + range;
	}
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
		G_ThingMiddle(ent, middle);
		VectorSubtract(middle, eye, dir);
		const float along = DotProduct(dir, forward);
		if (along < 8.0f || along > range)
		{
			continue;
		}
		const float enter = Thing_LineEnters(ent, eye, forward, range);
		float dot = 1.0f;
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
			vec3_t on_line = {}, nearest = {};
			VectorMA(eye, along, forward, on_line);
			for (int i = 0; i < 3; i++)
			{
				const float low = ent->currentOrigin[i] + ent->mins[i], high = ent->currentOrigin[i] + ent->maxs[i];
				nearest[i] = on_line[i] < low ? low : on_line[i] > high ? high : on_line[i];
			}
			VectorSubtract(nearest, eye, dir);
			const float dist = VectorNormalize(dir);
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
		const thing_t* t = Thing_Get(ent);
		if (t && t->holder != ENTITYNUM_NONE && t->holder != self->s.number && level.time - t->holdTime <= THING_HOLD_TIMEOUT)
		{
			continue; // somebody else has it
		}
		if (enter >= 0.0f)
		{
			vec3_t at = {};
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