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
#include "g_local.h"
#include "w_saber.h"
#include "g_things.h"
#include "../../shared/game/md_physics.h"
#include "../../shared/game/md_brushcrates.h"
#include "../../shared/game/md_closedmodel.h"

extern void misc_model_breakable_gravity_init(gentity_t* ent, qboolean dropToFloor);
extern void DoImpact(gentity_t* self, gentity_t* other, qboolean damageSelf);
extern void g_mover_touch_push_triggers(gentity_t* ent, vec3_t old_org);
extern void G_Knockdown(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, qboolean breakSaberLock);
extern qboolean PM_InKnockDown(const playerState_t* ps);
extern qboolean PM_InGetUp(const playerState_t* ps);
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
	qboolean claimed;
	int stamp; // the entity's 'freetime' when it was claimed: the same through one life of the entity number
	qboolean awake; // held or in motion; not awake = at rest
	int holder; // who holds it (ENTITYNUM_NONE: nobody)
	int holdTime; // the holder's last word
	float holdDist; // how far from his hand it was when he took it
	vec3_t holdFrom; // where it lay when he took it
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
} thing_t;

static thing_t s_things[MAX_GENTITIES];
static int s_holds[MAX_GENTITIES]; // by holder: the thing he holds + 1
static byte s_aside[MAX_GENTITIES]; // for the moment no obstacle to a trace: the things that are moved together
static int s_knockTime[MAX_GENTITIES]; // a blade knocked it: not again before this time

static void Thing_ItemHomeTimer(gentity_t* ent);
static void Jolt_Reset(void); // (g_thingPhysics 2, below)
static void Thing_StaticsReset(void); // (the map's own crates, below)

// a new map: nothing is known any more
void G_ThingsReset(void)
{
	memset(s_things, 0, sizeof s_things);
	memset(s_holds, 0, sizeof s_holds);
	memset(s_aside, 0, sizeof s_aside);
	memset(s_knockTime, 0, sizeof s_knockTime);
	Jolt_Reset();
	Thing_StaticsReset();
}

static thing_t* Thing_Get(const gentity_t* ent)
{
	thing_t* t = NULL;
	if (ent->s.number < 0 || ent->s.number >= MAX_GENTITIES)
	{
		return NULL;
	}
	t = &s_things[ent->s.number];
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

static int Thing_Mask(const gentity_t* ent)
{
	return ent->clipmask ? ent->clipmask : MASK_DEADSOLID; // (an item: the world and the players' clip, as G_RunItem)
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
// than a small one. (The game's mass goes by kind and stays what pushes, throws and the wind go by.)
static float Thing_BodyMass(const gentity_t* ent)
{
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
		volume *= (turned ? 2.0f * ent->s.userVec2[i] : ent->r.maxs[i] - ent->r.mins[i]) * metres;
	}
	mass = THING_DENSITY * volume;
	return mass > THING_LEAST_MASS ? mass : THING_LEAST_MASS;
}

void G_ThingMiddle(const gentity_t* ent, vec3_t middle)
{
	int i;
	for (i = 0; i < 3; i++)
	{
		middle[i] = ent->r.currentOrigin[i] + 0.5f * (ent->r.mins[i] + ent->r.maxs[i]);
	}
}

// is there something under the middle of a model the map put down (the world, another model)?
static qboolean Thing_StandsOnSomething(const gentity_t* ent)
{
	trace_t tr = { 0 };
	vec3_t from = { 0 }, below = { 0 };
	G_ThingMiddle(ent, from);
	VectorCopy(from, below);
	below[2] = ent->r.currentOrigin[2] + ent->r.mins[2] - 4.0f;
	// (CONTENTS_THINGBOX: the box of a model under it counts - an entity's box is CONTENTS_BODY to a trace, so MASK_SOLID
	// alone saw the world only, and the upper of two crates the map stacked was part of the room; DH 2026-12-12)
	trap->Trace(&tr, from, NULL, NULL, below, ent->s.number, MASK_SOLID | CONTENTS_THINGBOX, qfalse, 0, 0);
	return tr.fraction < 1.0f && tr.plane.normal[2] > 0.7f ? qtrue : qfalse;
}

// by its model's name: something one would pick up and put down somewhere else
static qboolean Thing_PropName(const char* model)
{
	static const char* words[] = { "crate", "cargo", "box", "barrel", "chair", "bench", "stool", "crystal", "cup", "wine",
		"bottle", "canister", "tank", "bucket" };
	char name[MAX_QPATH] = { 0 };
	int w;
	if (!model)
	{
		return qfalse;
	}
	Q_strncpyz(name, model, sizeof name);
	Q_strlwr(name);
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

// Does the box of 'ent', going from 'from' to 'to', run into the box of 'other'? How far it gets, and the side it meets.
// (What starts well inside it does not meet it: it is free to leave.)
static qboolean Thing_BoxSweep(const gentity_t* ent, const vec3_t from, const vec3_t to, const gentity_t* other, float* fraction,
	vec3_t normal, float* dist)
{
	float enter = -1.0e9f, leave = 1.0f, enter_speed = 0.0f, side = 0.0f;
	int enter_axis = -1, i = 0;
	for (i = 0; i < 3; i++)
	{
		const float own_min = from[i] + ent->r.mins[i], own_max = from[i] + ent->r.maxs[i];
		const float other_min = other->r.currentOrigin[i] + other->r.mins[i], other_max = other->r.currentOrigin[i] + other->r.maxs[i];
		const float way = to[i] - from[i];
		float first = 0.0f, last = 0.0f;
		if (way == 0.0f)
		{
			if (own_max <= other_min + 0.5f || own_min >= other_max - 0.5f)
			{
				return qfalse; // beside it all the way
			}
			continue;
		}
		first = way > 0.0f ? (other_min - own_max) / way : (other_max - own_min) / way;
		last = way > 0.0f ? (other_max - own_min) / way : (other_min - own_max) / way;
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
	for (i = 0; i < 3; i++)
	{
		const float at = from[i] + enter * (to[i] - from[i]);
		if (i != enter_axis && (at + ent->r.maxs[i] <= other->r.currentOrigin[i] + other->r.mins[i] + 0.5f
			|| at + ent->r.mins[i] >= other->r.currentOrigin[i] + other->r.maxs[i] - 0.5f))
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
	static int entity_list[MAX_GENTITIES];
	vec3_t box_min = { 0 }, box_max = { 0 };
	int num = 0, e = 0, i = 0;
	float bottom_from = 0.0f, bottom_to = 0.0f;
	const int mask = Thing_Mask(ent);
	const qboolean sees_boxes = mask & CONTENTS_BODY ? qtrue : qfalse;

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
		box_min[i] = (from[i] < to[i] ? from[i] : to[i]) + ent->r.mins[i] - 1.0f;
		box_max[i] = (from[i] > to[i] ? from[i] : to[i]) + ent->r.maxs[i] + 1.0f;
	}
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
			continue;
		}
		if (other->r.contents & mask)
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
			tr->contents = other->r.contents;
			continue;
		}
		if (to[2] >= from[2])
		{
			continue;
		}
		ot = &s_things[other->s.number];
		if (ot->claimed && ot->stamp == other->freetime && (ot->holder != ENTITYNUM_NONE || (ot->awake && !ot->grounded)))
		{
			continue; // in someone's grip or in the air itself: no floor
		}
		top = other->r.currentOrigin[2] + other->r.maxs[2];
		if (bottom_from < top - 0.5f || bottom_to > top + THING_EPSILON)
		{
			continue; // not from above, or it does not get down to it
		}
		f = (bottom_from - top - THING_EPSILON) / (bottom_from - bottom_to);
		if (f < 0.0f)
		{
			f = 0.0f;
		}
		if (f >= tr->fraction)
		{
			continue;
		}
		VectorSubtract(to, from, at);
		VectorMA(from, f, at, at);
		if (at[0] + ent->r.maxs[0] <= other->r.currentOrigin[0] + other->r.mins[0] + 0.5f
			|| at[0] + ent->r.mins[0] >= other->r.currentOrigin[0] + other->r.maxs[0] - 0.5f
			|| at[1] + ent->r.maxs[1] <= other->r.currentOrigin[1] + other->r.mins[1] + 0.5f
			|| at[1] + ent->r.mins[1] >= other->r.currentOrigin[1] + other->r.maxs[1] - 0.5f)
		{
			continue; // beside it
		}
		tr->fraction = f;
		VectorCopy(at, tr->endpos);
		VectorSet(tr->plane.normal, 0, 0, 1);
		tr->plane.dist = top;
		tr->entityNum = other->s.number;
		tr->surfaceFlags = 0;
		tr->contents = other->r.contents;
	}
}

// what the clients get: where it is now, from snapshot to snapshot (its speed is not sent: nothing is drawn from it)
static void Thing_Show(gentity_t* ent)
{
	VectorCopy(ent->r.currentOrigin, ent->s.pos.trBase);
	VectorClear(ent->s.pos.trDelta);
	if (ent->s.pos.trType != TR_INTERPOLATE)
	{
		ent->s.pos.trType = TR_INTERPOLATE;
		ent->s.pos.trTime = level.time;
		ent->s.pos.trDuration = 0;
	}
	trap->LinkEntity((sharedEntity_t*)ent);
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
	thing_t* t = NULL;
	if (kind == THING_NONE)
	{
		return qfalse;
	}
	t = Thing_Get(ent);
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
		trace_t tr = { 0 };
		vec3_t below = { 0 };
		VectorCopy(ent->r.currentOrigin, below);
		below[2] -= 1.0f;
		Thing_Trace(&tr, ent, ent->r.currentOrigin, below);
		if (tr.fraction < 1.0f && !tr.startsolid)
		{
			t->groundEnt = tr.entityNum;
		}
	}
	return qtrue;
}

// 'ent' is taken away or goes: what rested on it falls. The things the map itself put on it too.
static void Thing_WakeAbove(const gentity_t* ent, const int depth)
{
	int entity_list[64] = { 0 };
	vec3_t box_min = { 0 }, box_max = { 0 };
	int num = 0, e = 0;
	VectorAdd(ent->r.currentOrigin, ent->r.mins, box_min);
	VectorAdd(ent->r.currentOrigin, ent->r.maxs, box_max);
	box_min[2] = box_max[2] - 1.0f;
	box_max[2] += 2.0f;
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
		if (bottom < box_min[2] - 1.0f || bottom > box_max[2])
		{
			continue; // beside it, not on it
		}
		if (!G_ThingClaim(other))
		{
			continue;
		}
		ot = &s_things[other->s.number];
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
	const thing_t* under = NULL;
	VectorClear(speed);
	*press = 1.0f;
	if (t->groundEnt < 0 || t->groundEnt >= ENTITYNUM_WORLD)
	{
		return qfalse;
	}
	under = Thing_Get(&g_entities[t->groundEnt]);
	if (!under || !under->awake)
	{
		return qfalse;
	}
	speed[0] = under->went[0];
	speed[1] = under->went[1];
	if (g_gravity.value > 0.0f)
	{
		const float weight = 1.0f + under->rise / g_gravity.value;
		*press = weight < 0.0f ? 0.0f : weight > 2.0f ? 2.0f : weight;
	}
	return qtrue;
}

// How fast 'other' goes: a thing meets what it hits with the difference of their speeds
static void Thing_OtherSpeed(const gentity_t* other, vec3_t speed)
{
	const thing_t* ot = NULL;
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
	ot = Thing_Get(other);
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
		BG_EvaluateTrajectoryDelta(&other->s.pos, level.time, speed); // (a lift, a door, a missile)
	}
}

// What stands on 'ent', and on that, and so on: their numbers go into 'list' after the 'count' it holds already. A
// model carries what stands on it; a pick-up item carries nothing.
static int Thing_Riders(const gentity_t* ent, int* list, int count, const int most, const int depth)
{
	int entity_list[64] = { 0 };
	vec3_t box_min = { 0 }, box_max = { 0 };
	int num = 0, e = 0, k = 0;
	const float top = ent->r.currentOrigin[2] + ent->r.maxs[2];

	if (ent->s.eType == ET_ITEM || depth > 8)
	{
		return count;
	}
	VectorAdd(ent->r.currentOrigin, ent->r.mins, box_min);
	VectorAdd(ent->r.currentOrigin, ent->r.maxs, box_max);
	box_min[2] = top - 1.0f;
	box_max[2] = top + 2.0f;
	num = trap->EntitiesInBox(box_min, box_max, entity_list, 64);
	for (e = 0; e < num && count < most; e++)
	{
		gentity_t* other = &g_entities[entity_list[e]];
		const thing_t* ot = NULL;
		const float bottom = other->r.currentOrigin[2] + other->r.mins[2];
		if (other == ent || bottom < top - 2.0f || bottom > top + 2.0f || G_ThingKind(other) == THING_NONE)
		{
			continue;
		}
		if (other->r.currentOrigin[0] + other->r.maxs[0] <= box_min[0] + 0.5f
			|| other->r.currentOrigin[0] + other->r.mins[0] >= box_max[0] - 0.5f
			|| other->r.currentOrigin[1] + other->r.maxs[1] <= box_min[1] + 0.5f
			|| other->r.currentOrigin[1] + other->r.mins[1] >= box_max[1] - 0.5f)
		{
			continue; // beside it
		}
		for (k = 0; k < count && list[k] != other->s.number; k++)
		{
		}
		if (k < count || !G_ThingClaim(other))
		{
			continue;
		}
		ot = &s_things[other->s.number];
		if (ot->holder != ENTITYNUM_NONE || (ot->awake && !ot->grounded))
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
	int i;
	for (i = 0; i < count; i++)
	{
		gentity_t* ent = &g_entities[list[i]];
		if (aside)
		{
			contents[i] = ent->r.contents;
			ent->r.contents = 0;
			s_aside[list[i]] = 1;
		}
		else
		{
			ent->r.contents = contents[i];
			s_aside[list[i]] = 0;
		}
	}
}

// How much of 'move' can the things of 'list' go, all of them? (They are set aside: they do not stop each other.)
static float Thing_StackRoom(const int* list, const int count, const vec3_t move)
{
	float room = 1.0f;
	int i;
	for (i = 0; i < count; i++)
	{
		const gentity_t* ent = &g_entities[list[i]];
		trace_t tr = { 0 };
		vec3_t to = { 0 };
		VectorAdd(ent->r.currentOrigin, move, to);
		trap->Trace(&tr, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, to, ent->s.number, Thing_Mask(ent), qfalse, 0, 0);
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
	int i;
	for (i = 0; i < count; i++)
	{
		gentity_t* ent = &g_entities[list[i]];
		trace_t tr = { 0 };
		vec3_t to = { 0 };
		VectorAdd(ent->r.currentOrigin, move, to);
		trap->Trace(&tr, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, to, ent->s.number, Thing_Mask(ent), qfalse, 0, 0);
		if (!tr.allsolid)
		{
			VectorCopy(tr.endpos, ent->r.currentOrigin);
		}
	}
}

static void Thing_StackShow(const int* list, const int count)
{
	int i;
	for (i = 0; i < count; i++)
	{
		gentity_t* ent = &g_entities[list[i]];
		Thing_Stir(&s_things[list[i]]);
		Thing_ItemHomeTimer(ent);
		Thing_Show(ent);
	}
}

// Who stands on one of the things of 'list', or is right over one and in the way of its move up - coming down on it this
// moment (a player, an NPC). Not who stands on the mover itself: him the mover takes along.
static int Thing_Passengers(const int* list, const int count, const gentity_t* mover, const vec3_t move, gentity_t** passengers,
	const int most)
{
	int found = 0, i = 0, e = 0, k = 0;
	for (i = 0; i < count && found < most; i++)
	{
		const gentity_t* ent = &g_entities[list[i]];
		int entity_list[32] = { 0 }, num = 0;
		vec3_t box_min = { 0 }, box_max = { 0 };
		float top = 0.0f;
		VectorAdd(ent->r.currentOrigin, ent->r.mins, box_min);
		VectorAdd(ent->r.currentOrigin, ent->r.maxs, box_max);
		top = box_max[2];
		box_min[2] = top - 1.0f;
		box_max[2] = top + 4.0f + (move[2] > 0.0f ? move[2] : 0.0f);
		num = trap->EntitiesInBox(box_min, box_max, entity_list, 32);
		for (e = 0; e < num && found < most; e++)
		{
			gentity_t* other = &g_entities[entity_list[e]];
			qboolean known = qfalse;
			if (!other->inuse || !other->client || other->client->ps.groundEntityNum == mover->s.number)
			{
				continue;
			}
			if (other->client->ps.groundEntityNum != ent->s.number
				&& (other->r.currentOrigin[2] + other->r.mins[2] < top - 1.0f
					|| other->r.currentOrigin[0] + other->r.maxs[0] <= box_min[0] + 0.5f
					|| other->r.currentOrigin[0] + other->r.mins[0] >= box_max[0] - 0.5f
					|| other->r.currentOrigin[1] + other->r.maxs[1] <= box_min[1] + 0.5f
					|| other->r.currentOrigin[1] + other->r.mins[1] >= box_max[1] - 0.5f))
			{
				continue; // beside it, or in it
			}
			for (k = 0; k < found; k++)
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
// push players and pick-up items only: the lift went through a crate and left it behind.) qtrue: it was moved.
static qboolean Thing_Ride(gentity_t* ent, thing_t* t)
{
	int stack[THING_STACK_MAX] = { 0 }, contents[THING_STACK_MAX] = { 0 }, count = 0, mover_contents = 0;
	gentity_t* mover = NULL;
	gentity_t* passengers[THING_PASSENGERS_MAX] = { NULL };
	int passenger_contents[THING_PASSENGERS_MAX] = { 0 }, passenger_count = 0, p = 0, on_thing = 0, upper_count = 0, u = 0;
	gentity_t* upper[THING_PASSENGERS_MAX] = { NULL };
	vec3_t move = { 0 }, up = { 0 };
	float room = 0.0f;

	if (t->groundEnt < 0 || t->groundEnt >= ENTITYNUM_WORLD || t->holder != ENTITYNUM_NONE || (t->awake && !t->grounded))
	{
		t->rideEnt = ENTITYNUM_NONE;
		return qfalse;
	}
	mover = &g_entities[t->groundEnt];
	if (!mover->inuse || mover->s.eType != ET_MOVER)
	{
		t->rideEnt = ENTITYNUM_NONE;
		return qfalse;
	}
	if (t->rideEnt != t->groundEnt)
	{
		t->rideEnt = t->groundEnt;
		VectorCopy(mover->r.currentOrigin, t->rideOrg);
		return qfalse;
	}
	VectorSubtract(mover->r.currentOrigin, t->rideOrg, move);
	VectorCopy(mover->r.currentOrigin, t->rideOrg);
	if (VectorCompare(move, vec3_origin))
	{
		return qfalse;
	}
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
	for (p = 0; p < passenger_count; p++)
	{
		passenger_contents[p] = 0;
		if (!passengers[p])
		{
			continue;
		}
		passenger_contents[p] = passengers[p]->r.contents;
		passengers[p]->r.contents = 0;
	}
	mover_contents = mover->r.contents;
	mover->r.contents = 0;
	room = Thing_StackRoom(stack, 1, move);
	if (count > 1)
	{
		const float upper_room = Thing_StackRoom(stack + 1, count - 1, up);
		if (upper_room < room)
		{
			room = upper_room;
		}
	}
	for (p = 0; p < passenger_count; p++)
	{
		const gentity_t* who = passengers[p];
		if (!who)
		{
			continue;
		}
		trace_t tr = { 0 };
		vec3_t to = { 0 };
		VectorAdd(who->r.currentOrigin, p < on_thing ? move : up, to);
		trap->Trace(&tr, who->r.currentOrigin, who->r.mins, who->r.maxs, to, who->s.number, who->clipmask, qfalse, 0, 0);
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
	for (p = 0; p < passenger_count; p++)
	{
		gentity_t* who = passengers[p];
		if (!who)
		{
			continue;
		}
		who->r.contents = passenger_contents[p];
		if (room > 0.0f)
		{
			trace_t tr = { 0 };
			vec3_t to = { 0 };
			VectorAdd(who->r.currentOrigin, p < on_thing ? move : up, to);
			trap->Trace(&tr, who->r.currentOrigin, who->r.mins, who->r.maxs, to, who->s.number, who->clipmask, qfalse, 0, 0);
			if (!tr.allsolid)
			{
				VectorCopy(tr.endpos, who->client->ps.origin);
				VectorCopy(tr.endpos, who->r.currentOrigin);
				trap->LinkEntity((sharedEntity_t*)who);
			}
		}
	}
	mover->r.contents = mover_contents;
	Thing_Aside(stack, count, contents, qfalse);
	Thing_StackShow(stack, count);
	if (room < 1.0f && ent->takedamage)
	{
		// it cannot go on with the lift: caught between it and what is over it, it breaks
		trace_t tr = { 0 };
		trap->Trace(&tr, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, ent->r.currentOrigin, ent->s.number, mover->r.contents, qfalse, 0, 0);
		if (tr.startsolid && tr.entityNum == mover->s.number)
		{
			G_Damage(ent, mover, mover, NULL, ent->r.currentOrigin, 9999, 0, MOD_CRUSH);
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
	G_SetOrigin(ent, ent->r.currentOrigin); // TR_STATIONARY
	if (ent->s.eType == ET_ITEM)
	{
		ent->s.groundEntityNum = t->groundEnt < ENTITYNUM_NONE ? t->groundEnt : ENTITYNUM_WORLD;
	}
	trap->LinkEntity((sharedEntity_t*)ent);
}

// Is the middle of a thing on the ground held up? If not: which way is out (xy, unit length)
static qboolean Thing_MiddleHeld(gentity_t* ent, vec3_t out)
{
	vec3_t save_mins = { 0 }, save_maxs = { 0 }, below = { 0 };
	trace_t tr = { 0 };
	float mid_x = 0.0f, mid_y = 0.0f, third_x = 0.0f, third_y = 0.0f;
	int q = 0;

	VectorCopy(ent->r.mins, save_mins);
	VectorCopy(ent->r.maxs, save_maxs);
	VectorCopy(ent->r.currentOrigin, below);
	below[2] -= 2.0f;
	// its middle: an eighth of it round its centre - a box tips over once its centre is past the edge (the middle third
	// held one that hung far over the edge of the crate under it, sliding on as on a corner)
	mid_x = 0.5f * (save_mins[0] + save_maxs[0]);
	mid_y = 0.5f * (save_mins[1] + save_maxs[1]);
	third_x = (save_maxs[0] - save_mins[0]) / 16.0f;
	third_y = (save_maxs[1] - save_mins[1]) / 16.0f;
	ent->r.mins[0] = mid_x - third_x; ent->r.maxs[0] = mid_x + third_x;
	ent->r.mins[1] = mid_y - third_y; ent->r.maxs[1] = mid_y + third_y;
	Thing_Trace(&tr, ent, ent->r.currentOrigin, below);
	VectorCopy(save_mins, ent->r.mins);
	VectorCopy(save_maxs, ent->r.maxs);
	if (tr.fraction < 1.0f || tr.startsolid)
	{
		return qtrue;
	}
	// which of the four quarters has nothing under it: away from the ones that have
	VectorClear(out);
	for (q = 0; q < 4; q++)
	{
		const float sx = q & 1 ? 1.0f : -1.0f, sy = q & 2 ? 1.0f : -1.0f;
		ent->r.mins[0] = sx > 0 ? mid_x : save_mins[0]; ent->r.maxs[0] = sx > 0 ? save_maxs[0] : mid_x;
		ent->r.mins[1] = sy > 0 ? mid_y : save_mins[1]; ent->r.maxs[1] = sy > 0 ? save_maxs[1] : mid_y;
		Thing_Trace(&tr, ent, ent->r.currentOrigin, below);
		if (tr.fraction >= 1.0f && !tr.startsolid)
		{
			out[0] += sx;
			out[1] += sy;
		}
	}
	VectorCopy(save_mins, ent->r.mins);
	VectorCopy(save_maxs, ent->r.maxs);
	out[2] = 0.0f;
	if (VectorNormalize(out) < 0.1f)
	{
		return qtrue; // (held up all round its middle - a hole under it: it stays)
	}
	return qfalse;
}

static void Thing_HitSound(gentity_t* ent, thing_t* t, const float speed)
{
	if (ent->s.eType == ET_ITEM || speed < 120.0f || t->soundTime > level.time)
	{
		return;
	}
	t->soundTime = level.time + 200;
	G_Sound(ent, CHAN_ITEM, G_SoundIndex(Thing_Mass(ent) > 100.0f ? "sound/movers/objects/objectHitHeavy.wav" : "sound/movers/objects/objectHit.wav"));
}

// Things are for a player's hand: a bot or an NPC grips his enemy, and when he cannot reach him he does not pick up a
// crate instead (as the cut-off parts, w_force.c WP_GripFindNearMP).
static qboolean Thing_MayHold(const gentity_t* holder)
{
	return holder && holder->inuse && holder->client && holder->s.number < MAX_CLIENTS && !(holder->r.svFlags & SVF_BOT) && !holder->NPC
		&& holder->client->pers.connected == CON_CONNECTED && holder->client->sess.sessionTeam != TEAM_SPECTATOR ? qtrue : qfalse;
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

// Does 'holder' stand on 'ent', or on what stands on it? Nobody lifts the crate under his own feet (he would ride it up).
static qboolean Thing_UnderFeet(const gentity_t* ent, const gentity_t* holder)
{
	int list[32] = { 0 };
	int count = 0, k = 0, ground = 0;
	if (!holder->client)
	{
		return qfalse;
	}
	ground = holder->client->ps.groundEntityNum;
	if (ground == ent->s.number)
	{
		return qtrue;
	}
	if (ground < 0 || ground >= ENTITYNUM_WORLD)
	{
		return qfalse;
	}
	count = Thing_Riders(ent, list, 0, 32, 0);
	for (k = 0; k < count; k++)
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
	thing_t* t = NULL;
	int i;
	if (!Thing_MayHold(holder) || !G_ThingClaim(ent))
	{
		return qfalse;
	}
	t = &s_things[ent->s.number];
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
			Thing_WakeAbove(ent, 0); // what lay on an item stays behind (a model takes along what stands on it)
		}
		t->holdDist = 0.0f;
		VectorCopy(ent->r.currentOrigin, t->holdFrom);
	}
	Thing_Wake(ent, t);
	t->holder = holder->s.number;
	t->holdTime = level.time;
	s_holds[holder->s.number] = ent->s.number + 1;
	for (i = 0; i < 3; i++)
	{
		t->holdTo[i] = to[i] - 0.5f * (ent->r.mins[i] + ent->r.maxs[i]);
	}
	Thing_ItemHomeTimer(ent);
	return qtrue;
}

// Is 'ent' in the holder's sight, from 'eye'?
static qboolean Thing_SeenAt(const gentity_t* self, const gentity_t* ent, const vec3_t eye, const vec3_t point)
{
	trace_t tr = { 0 };
	trap->Trace(&tr, eye, NULL, NULL, point, self->s.number, THING_SIGHT_MASK, qfalse, 0, 0);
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
	int i = 0;

	for (i = 0; i < 3; i++)
	{
		const float low = ent->r.currentOrigin[i] + ent->r.mins[i] - eye[i], high = ent->r.currentOrigin[i] + ent->r.maxs[i] - eye[i];
		float near_side = 0.0f, far_side = 0.0f;

		if (fabsf(forward[i]) < 0.0001f)
		{
			if (low > 0.0f || high < 0.0f)
			{
				return -1.0f; // (beside it all the way)
			}
			continue;
		}
		near_side = low / forward[i];
		far_side = high / forward[i];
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
		return qfalse;
	}
	G_ThingMiddle(ent, middle);
	if (Distance(middle, eye) > MAX_GRIP_DISTANCE * 1.5f + 0.5f * Distance(ent->r.mins, ent->r.maxs) || !Thing_Seen(holder, ent, eye))
	{
		return qfalse;
	}
	was = Thing_Get(ent);
	first = !was || was->holder != holder->s.number || was->holdDist <= 0.0f ? qtrue : qfalse;
	if (!G_ThingHold(ent, holder, middle))
	{
		return qfalse;
	}
	t = &s_things[ent->s.number];
	if (first)
	{
		// (a big thing far enough away that it is not carried in his face)
		const float width = sqrtf((ent->r.maxs[0] - ent->r.mins[0]) * (ent->r.maxs[0] - ent->r.mins[0])
			+ (ent->r.maxs[1] - ent->r.mins[1]) * (ent->r.maxs[1] - ent->r.mins[1]));
		const float least = THING_CARRY_MIN > 0.5f * width + 64.0f ? THING_CARRY_MIN : 0.5f * width + 64.0f;
		const float most = THING_CARRY_MAX > least ? THING_CARRY_MAX : least;
		const float dist = Distance(hand, middle);
		t->holdDist = dist < least ? least : dist > most ? most : dist;
	}
	if (carry)
	{
		VectorMA(hand, t->holdDist, dir, to);
	}
	else
	{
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
		t->holdTo[i] = to[i] - 0.5f * (ent->r.mins[i] + ent->r.maxs[i]);
	}
	return qtrue;
}

qboolean G_ThingHeldBy(const gentity_t* ent, const gentity_t* holder)
{
	const thing_t* t = ent ? Thing_Get(ent) : NULL;
	return t && t->holder != ENTITYNUM_NONE && (!holder || t->holder == holder->s.number) ? qtrue : qfalse;
}

// did 'holder' take 'ent' as a thing (it may be gone since: picked up, broken)?
qboolean G_ThingInHand(const gentity_t* holder, const gentity_t* ent)
{
	if (!holder || !ent || holder->s.number < 0 || holder->s.number >= MAX_GENTITIES)
	{
		return qfalse;
	}
	return s_holds[holder->s.number] == (int)(ent - g_entities) + 1 ? qtrue : qfalse;
}

// let go: it flies on as it went
void G_ThingLetGo(gentity_t* ent)
{
	thing_t* t = Thing_Get(ent);
	float speed = 0.0f;
	if (!t || t->holder == ENTITYNUM_NONE)
	{
		return;
	}
	if (t->holder >= 0 && t->holder < MAX_GENTITIES && s_holds[t->holder] == ent->s.number + 1)
	{
		s_holds[t->holder] = 0;
	}
	ent->forcePuller = t->holder;
	ent->forcePushTime = level.time + 600;
	t->aimedPush = ent->forcePushTime; // (out of a hand it flies as it went: where he looks does not turn it)
	t->holder = ENTITYNUM_NONE;
	t->holdDist = 0.0f;
	t->grounded = qfalse;
	t->quiet = 0;
	speed = VectorLength(t->vel);
	if (speed > THING_MAX_SPEED)
	{
		VectorScale(t->vel, THING_MAX_SPEED / speed, t->vel);
	}
	Thing_ItemHomeTimer(ent);
}

// the grip on 'ent' ends. qtrue: it is, or was, a thing - nothing else is to be done with it (it flies on by itself,
// or it is gone: picked up, broken)
qboolean G_ThingGripEnd(gentity_t* ent, const gentity_t* holder)
{
	qboolean held = qfalse;
	if (!ent || !holder || holder->s.number < 0 || holder->s.number >= MAX_GENTITIES)
	{
		return qfalse;
	}
	if (s_holds[holder->s.number] == (int)(ent - g_entities) + 1) // (a freed entity has lost its own number)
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

// What force push / pull gave it is limited: the toss goes by mass, and a crate whose mass comes from its size left at up
// to 1500 units a second (pulled, it hit the one who pulled at that speed and blew up on him). Pulled, it is no faster than
// lets it come down and slide to a stop a step in front of him (a pick-up item: at his feet). What stands on it stays on
// it: lifted with it, taken along by the friction only - pushed out from under it, the upper one tips off behind it.
static void Thing_Pushed(const gentity_t* ent, thing_t* t)
{
	float most = THING_PUSH_SPEED, speed = 0.0f;
	if (ent->forcePushTime <= level.time)
	{
		return; // (not the Force: an explosion's toss)
	}
	if (t->vel[2] > 0.5f * THING_PUSH_SPEED)
	{
		t->vel[2] = 0.5f * THING_PUSH_SPEED;
	}
	if (ent->forcePuller >= 0 && ent->forcePuller < ENTITYNUM_WORLD && g_entities[ent->forcePuller].inuse
		&& g_entities[ent->forcePuller].client)
	{
		vec3_t to_him = { 0 };
		float dist = 0.0f;
		VectorSubtract(g_entities[ent->forcePuller].r.currentOrigin, ent->r.currentOrigin, to_him);
		to_him[2] = 0.0f;
		dist = VectorNormalize(to_him);
		if (t->vel[0] * to_him[0] + t->vel[1] * to_him[1] > 0.0f)
		{
			// pulled
			const float way = ent->s.eType == ET_ITEM ? dist : dist - THING_PULL_STOP - 0.5f * (ent->r.maxs[0] - ent->r.mins[0]);
			const float air = t->vel[2] > 0.0f && g_gravity.value > 0.0f ? 2.0f * t->vel[2] / g_gravity.value : 0.0f;
			const float stop = way > 0.0f ? THING_FRICTION * (sqrtf(air * air + 2.0f * way / THING_FRICTION) - air) : 0.0f;
			if (stop < most)
			{
				most = stop;
			}
		}
	}
	speed = sqrtf(t->vel[0] * t->vel[0] + t->vel[1] * t->vel[1]);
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
	JOLT_NONE,
	JOLT_OBSTACLE, // a box that goes where the entity is
	JOLT_MODEL, // a brush model (lift, door) that goes where the entity is
	JOLT_THING, // a thing the physics moves
	JOLT_FAILED // could not be made (a model with no solid brush): not tried again
} joltKind_t;

typedef struct
{
	joltKind_t kind;
	int stamp; // the entity's 'freetime' when it was made: the same through one life of the entity number
	qboolean moving;
	vec3_t origin, angles, mins, maxs;
	vec3_t pressAt; // a body: where the weight of who stands on it pressed last (Jolt_Weights)
	int pressTime; // ... and when
	int teleportBit; // a figure: its EF_TELEPORT_BIT when its body was last put (the game flips it at every teleport)
} joltMirror_t;

static joltMirror_t s_jolt[MAX_GENTITIES];
static int s_joltFrameTime = -1;
static qboolean s_joltMapTried = qfalse;

static void Jolt_Print(const char* text)
{
	trap->Print("%s", text);
}

static int Jolt_ReadFile(const char* path, void** buffer)
{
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
	MDP_ClearAll();
	G_JoltRagReset(); // (the ragdolls of the physics world, g_ragphys.c)
	memset(s_jolt, 0, sizeof s_jolt);
	s_joltFrameTime = -1;
	s_joltMapTried = qfalse;
}

static void Jolt_Forget(const int n)
{
	if (s_jolt[n].kind == JOLT_THING && g_entities[n].inuse)
	{
		VectorClear(g_entities[n].s.origin2); // (its box as it lay: no more)
		VectorClear(g_entities[n].s.angles2);
	}
	VectorClear(g_entities[n].s.userVec1); // (traced upright again - Jolt_Run)
	VectorClear(g_entities[n].s.userVec2);
	if (s_jolt[n].kind != JOLT_NONE)
	{
		MDP_WakeAt(n); // (what lay on it falls: asleep, it hung in the air where this one had been)
		MDP_Remove(n);
	}
	memset(&s_jolt[n], 0, sizeof s_jolt[n]);
}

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

static qboolean Jolt_KnockAsRag(const gentity_t* e)
{
	int off = 0;
	// (one who gets up is knocked as one who stands - DH 2026-12-12, as single player g_things.cpp: not to be knocked then, he
	// met a crate as a wall the size of one who stands - pmove gives that box from the getup's first frame on - and it bounced)
	if (!e->inuse || !e->client || !e->NPC || e->s.number < MAX_CLIENTS || e->health <= 0 || Jolt_LiesKnocked(e)
		|| !g_thingRagFall.integer || !G_JoltRagsOn())
	{
		return qfalse;
	}
	off = s_knockOff[e->s.number];
	return level.time >= off || off - level.time > THING_KNOCK_OFF_TIME ? qtrue : qfalse; // (a time of an earlier map)
}

// he becomes a ragdoll of the physics now - before the next step, which the thing that knocks him then makes with his limbs
// (G_RagFallStart makes it: g_combat.c)
static qboolean Jolt_RagNow(gentity_t* other)
{
	return G_RagFallStart(other) && G_JoltRagged(other) ? qtrue : qfalse;
}

// who did it: who holds it, or threw or pushed it just now; else nobody - he himself, whom he does not blame (NPC_Pain)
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

// is 'e' something a crate meets (and that the physics does not move)?
static qboolean Jolt_Obstacle(const gentity_t* e)
{
	if (!e->inuse || !e->r.linked || e->s.number >= ENTITYNUM_WORLD || !(e->r.contents & (CONTENTS_SOLID | CONTENTS_BODY | CONTENTS_PLAYERCLIP)))
	{
		return qfalse;
	}
	if (e->s.eType == ET_ITEM || e->s.eType == ET_MISSILE || e->r.svFlags & SVF_BROKEN)
	{
		return qfalse;
	}
	if (e->client && (e->health <= 0 || e->client->sess.sessionTeam == TEAM_SPECTATOR || G_RagFalling(e)))
	{
		return qfalse; // (a body on the floor, one who looks on: no wall. Nor one knocked down who lies as a ragdoll - what fell
		// on him falls on.)
	}
	return qtrue;
}

// has it its box as it lies (s.userVec1 / 2: one of the map's crates that stands turned - Thing_CrateWake -, before it is a
// body)?
static qboolean Jolt_HasTurnedBox(const gentity_t* e)
{
	int i = 0;
	for (i = 0; i < 3; i++)
	{
		if (!(e->s.userVec2[i] > 0.5f && e->s.userVec2[i] < 1000.0f))
		{
			return qfalse;
		}
	}
	return e->client ? qfalse : qtrue;
}

// keep every obstacle where its entity is
static void Jolt_Obstacles(const float frame)
{
	int n = 0;
	for (n = 0; n < level.num_entities && n < ENTITYNUM_WORLD; n++)
	{
		gentity_t* e = &g_entities[n];
		joltMirror_t* m = &s_jolt[n];
		const thing_t* t = NULL;
		joltKind_t kind = JOLT_NONE;
		vec3_t angles = { 0 };
		if (m->kind != JOLT_NONE && (!e->inuse || m->stamp != e->freetime))
		{
			Jolt_Forget(n); // gone, or the number has a new life
		}
		MDP_SetKnockable(n, Jolt_KnockAsRag(e) ? THING_KNOCK_MASS : 0.0f, THING_STAND_WEIGHT, THING_KNOCK_SPEED);
		if (m->kind == JOLT_THING)
		{
			continue; // (Jolt_Run)
		}
		t = e->inuse ? Thing_Get(e) : NULL;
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
		kind = e->r.bmodel ? JOLT_MODEL : JOLT_OBSTACLE;
		if (!e->client)
		{
			VectorCopy(e->r.currentAngles, angles);
		}
		if (m->kind == JOLT_FAILED)
		{
			continue;
		}
		if (m->kind != kind || kind == JOLT_OBSTACLE && (!VectorCompare(m->mins, e->r.mins) || !VectorCompare(m->maxs, e->r.maxs)))
		{
			int made = 0;
			if (kind == JOLT_MODEL)
			{
				made = e->model && e->model[0] == '*' ? MDP_AddBrushModel(n, atoi(e->model + 1), e->r.currentOrigin, angles) : 0;
			}
			else
			{
				vec3_t low;
				VectorCopy(e->r.mins, low);
				if (e->client)
				{
					low[2] += THING_FEET_FREE;
				}
				// one of the map's crates that stands turned: its box as it lies (s.userVec1 / 2), not the upright one
				// round it - bigger, it stands in what is beside it (jp_th_mp3: woken, it leapt 26 units out of the stack)
				made = Jolt_HasTurnedBox(e) ? MDP_AddTurnedBox(n, e->r.currentOrigin, angles, e->r.mins, e->r.maxs, e->s.userVec2,
					e->s.userVec1, Thing_Mass(e), 0) : MDP_AddBox(n, e->r.currentOrigin, angles, low, e->r.maxs, Thing_Mass(e), 0);
				if (made && e->client)
				{
					MDP_SetFriction(n, 0.0f); // (he does not drag the crate he walks on)
				}
			}
			m->kind = made ? kind : JOLT_FAILED;
			m->stamp = e->freetime;
			m->moving = qfalse;
			VectorCopy(e->r.currentOrigin, m->origin);
			VectorCopy(angles, m->angles);
			VectorCopy(e->r.mins, m->mins);
			VectorCopy(e->r.maxs, m->maxs);
			m->teleportBit = e->client ? e->client->ps.eFlags & EF_TELEPORT_BIT : 0;
			continue;
		}
		if ((e->client ? e->client->ps.eFlags & EF_TELEPORT_BIT : 0) != m->teleportBit
			|| Distance(m->origin, e->r.currentOrigin) > THING_JUMP_SPEED * frame + THING_PUSH_SLACK)
		{
			// it jumped (as SP g_things.cpp): moved there in one step its body would sweep through all between at that
			// speed and throw what it meets so - it is put there instead, still
			m->teleportBit = e->client ? e->client->ps.eFlags & EF_TELEPORT_BIT : 0;
			MDP_Teleport(n, e->r.currentOrigin, angles);
			VectorCopy(e->r.currentOrigin, m->origin);
			VectorCopy(angles, m->angles);
			m->moving = qfalse;
			continue;
		}
		if (!VectorCompare(m->origin, e->r.currentOrigin) || !VectorCompare(m->angles, angles))
		{
			MDP_MoveTo(n, e->r.currentOrigin, angles, frame);
			VectorCopy(e->r.currentOrigin, m->origin);
			VectorCopy(angles, m->angles);
			m->moving = qtrue;
		}
		else if (m->moving)
		{
			MDP_MoveTo(n, e->r.currentOrigin, angles, frame); // (it stopped: so does its body)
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
	if (!other->client || other->health <= 0 || other->s.number == t->holder || PM_InKnockDown(&other->client->ps)
		|| other->s.number == ent->forcePuller && level.time < t->thrownTime)
	{
		return qfalse;
	}
	mass = MDP_Mass(ent->s.number);
	if (mass < THING_KNOCK_MASS)
	{
		return qfalse;
	}
	as_rag = Jolt_KnockAsRag(other); // (before G_Knockdown: then he is knocked down)
	// (the thing's own speed at him, as it came: the physics has bounced it off him already. Not the speed they came
	// together with: one who runs into a crate at rest does not knock himself down.)
	VectorCopy(t->vel, vel);
	into = DotProduct(vel, normal_to_other);
	given = mass * (into < speed ? into : speed) / (mass + THING_STAND_WEIGHT);
	on_head = normal_to_other[2] < -0.6f && (into > 5.0f || resting) ? qtrue : qfalse; // (it came down on him)
	if (given < THING_KNOCK_SPEED && !on_head)
	{
		return qfalse;
	}
	given = given > THING_PUSH_SPEED ? THING_PUSH_SPEED : given;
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
		AngleVectors(yaw, dir, NULL, NULL);
		VectorScale(dir, -1.0f, dir);
	}
	by = Thing_Blamed(ent, t, other);
	G_Knockdown(other, by, dir, strength, qtrue);
	if (!PM_InKnockDown(&other->client->ps))
	{
		return qfalse;
	}
	if (as_rag && Jolt_RagNow(other))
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
			G_JoltRagStruck(other); // (he goes down under it)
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
		float across = 0.0f;
		G_ThingMiddle(ent, middle);
		VectorSet(off, -dir[1], dir[0], 0.0f);
		if ((middle[0] - other->r.currentOrigin[0]) * off[0] + (middle[1] - other->r.currentOrigin[1]) * off[1] < 0.0f)
		{
			VectorScale(off, -1.0f, off);
		}
		across = DotProduct(vel, off);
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
		VectorSet(low, e->r.currentOrigin[0] + e->r.mins[0], e->r.currentOrigin[1] + e->r.mins[1], top - 2.0f);
		VectorSet(high, e->r.currentOrigin[0] + e->r.maxs[0], e->r.currentOrigin[1] + e->r.maxs[1], top + 4.0f);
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
			if (!t || t->holder != ENTITYNUM_NONE || bottom < top - 6.0f || bottom > top + 3.0f)
			{
				continue; // (held, or not on his head: beside him, above it)
			}
			if (t->vel[2] < -THING_LOAD_FALL)
			{
				continue; // (still coming down: it meets him in the step, Jolt_Hit, with its speed - as single player)
			}
			if (Jolt_KnockDown(thing, t, e, 0.0f, down, qtrue))
			{
				break;
			}
		}
	}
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
			if (s_jolt[n].kind != JOLT_THING || n == who->s.number)
			{
				continue;
			}
			thing = &g_entities[n];
			t = thing->inuse ? Thing_Get(thing) : NULL;
			if (!t || t->holder != ENTITYNUM_NONE || MDP_Mass(n) < THING_PIN_MASS)
			{
				continue;
			}
			MDP_GetCentre(n, centre);
			if (DistanceSquared(centre, who->r.currentOrigin) > 128.0f * 128.0f || !MDP_GetBox(n, half, angles))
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

// One knocked down by a thing gets up (G_RagFallFrame, g_combat.c): a thing that lies where he will stand - the crate that
// fell on him, now on the floor by him - he shoves away as he rises (pmove does not get one up into something solid: he
// would lie under it for good). qtrue: no thing is in his way. Not one a hand holds. (As single player g_things.cpp.)
qboolean G_ThingsShoveFrom(const gentity_t* who, const vec3_t at, const vec3_t mins, const vec3_t maxs)
{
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
	if (!tr.startsolid && !tr.allsolid)
	{
		return qtrue;
	}
	if (tr.entityNum < 0 || tr.entityNum >= ENTITYNUM_WORLD || s_jolt[tr.entityNum].kind != JOLT_THING)
	{
		return qtrue; // (the map, or no thing: not his to shove - pmove gets him up when it can)
	}
	thing = &g_entities[tr.entityNum];
	t = Thing_Get(thing);
	if (!t || t->holder != ENTITYNUM_NONE)
	{
		return qtrue;
	}
	G_ThingMiddle(thing, middle);
	VectorSet(away, middle[0] - at[0], middle[1] - at[1], 0.0f);
	if (VectorNormalize(away) < 0.1f)
	{
		vec3_t yaw = { 0 };
		yaw[YAW] = who->client ? who->client->ps.viewangles[YAW] : who->r.currentAngles[YAW];
		AngleVectors(yaw, away, NULL, NULL);
	}
	VectorScale(away, THING_SHOVE_SPEED, t->vel);
	t->vel[2] = THING_SHOVE_SPEED * 0.5f;
	MDP_SetVelocity(thing->s.number, t->vel);
	MDP_Wake(thing->s.number);
	return qfalse;
}

// a hit the physics found: the knock, and what it does to the one it hits (as DoImpact always did: only the one that came
// at the other hurts - 'impact' -, and the map is hurt by nobody nor hurts)
static void Jolt_Hit(const int me, const int other_number, const float speed, const vec3_t point, const vec3_t normal_to_other,
	const qboolean impact)
{
	gentity_t* ent = NULL;
	gentity_t* other = NULL;
	thing_t* t = NULL;
	trace_t tr;
	if (me < 0 || me >= ENTITYNUM_WORLD || s_jolt[me].kind != JOLT_THING)
	{
		return;
	}
	ent = &g_entities[me];
	t = Thing_Get(ent);
	if (!t)
	{
		return;
	}
	Thing_HitSound(ent, t, speed);
	other = other_number == MDP_WORLD ? &g_entities[ENTITYNUM_WORLD]
		: other_number >= 0 && other_number < ENTITYNUM_WORLD ? &g_entities[other_number] : NULL;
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
		Jolt_KnockDown(ent, t, other, speed, normal_to_other, qfalse); // (held too: put down on his head, swung into him)
	}
	if (t->holder != ENTITYNUM_NONE)
	{
		return;
	}
	memset(&tr, 0, sizeof tr);
	tr.entityNum = other->s.number;
	tr.fraction = 0.0f;
	VectorCopy(point, tr.endpos);
	VectorScale(normal_to_other, -1.0f, tr.plane.normal);
	// (a ragdoll of the physics world, g_ragphys.c, is no wall to be hurt or broken on: the crate meets its limbs and pushes
	// them - a blow's knockback on top would throw the whole body a second time)
	if (impact && other->s.number != ENTITYNUM_WORLD && (other->takedamage && speed >= 150.0f || speed >= 400.0f)
		&& !G_JoltRagged(other))
	{
		vec3_t kept = { 0 };
		VectorCopy(ent->s.pos.trDelta, kept); // (a push this frame is still to come in Jolt_Run)
		VectorScale(normal_to_other, speed, ent->s.pos.trDelta); // (DoImpact reads the speed here)
		DoImpact(ent, other, speed >= 400.0f ? qtrue : qfalse);
		if (!ent->inuse || G_ThingKind(ent) == THING_NONE)
		{
			return; // it broke (its body goes in the next frame)
		}
		VectorCopy(kept, ent->s.pos.trDelta);
	}
	if (ent->touch && other->s.number != ENTITYNUM_WORLD)
	{
		ent->touch(ent, other, &tr);
	}
}

// One getting up whom a thing knocks (Jolt_KnockAsRag) goes down again as one who stands would: his getup gives way to a
// knockdown - G_Knockdown gives none to one in a getup - backwards hit from the front, forwards from behind, as G_Knockdown's;
// then he falls as a ragdoll (G_RagFallStart). As single player.
static void Jolt_BreakGetUp(gentity_t* other, const vec3_t dir)
{
	vec3_t facing, yaw;
	if (!other->client || !other->NPC || !PM_InGetUp(&other->client->ps))
	{
		return;
	}
	VectorSet(yaw, 0.0f, other->client->ps.viewangles[YAW], 0.0f);
	AngleVectors(yaw, facing, NULL, NULL);
	NPC_SetAnim(other, SETANIM_BOTH, DotProduct(facing, dir) > 0.2f ? BOTH_KNOCKDOWN3 : BOTH_KNOCKDOWN1,
		SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
}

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
	if (!t || !Jolt_KnockAsRag(other) || other->s.number == t->holder
		|| other->s.number == ent->forcePuller && level.time < t->thrownTime)
	{
		s_knockOff[k->ent] = level.time + THING_KNOCK_OFF_TIME;
		return;
	}
	VectorSet(dir, k->dir[0], k->dir[1], 0.0f);
	if (VectorNormalize(dir) < 0.1f)
	{
		// straight down on him: he falls on his back
		vec3_t yaw = { 0 };
		yaw[YAW] = other->client->ps.viewangles[YAW];
		AngleVectors(yaw, dir, NULL, NULL);
		VectorScale(dir, -1.0f, dir);
	}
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
	Jolt_BreakGetUp(other, dir);
	G_Knockdown(other, Thing_Blamed(ent, t, other), dir, given * 2.0f < 120.0f ? 120.0f : given * 2.0f, qtrue);
	if (!PM_InKnockDown(&other->client->ps))
	{
		s_knockOff[k->ent] = level.time + THING_KNOCK_OFF_TIME; // (he stood it)
		return;
	}
	Thing_HitSound(ent, t, k->speed);
	// They go on together - a blow that does not bounce, as a body is no wall: he takes of it what a body of a person's weight
	// would ('given'), the thing goes on into him with as much and comes down on him. Come down on him from above, his body
	// goes down under it, and a little back as his legs fold (THING_FOLD).
	VectorCopy(other->client->ps.velocity, his_was);
	VectorScale(along, given, blow);
	if (from_above)
	{
		VectorMA(blow, given * THING_FOLD, dir, blow);
	}
	VectorAdd(his_was, blow, other->client->ps.velocity); // (G_JoltRagNow gives his parts this, most to his chest)
	VectorMA(came, given - into, along, vel);
	MDP_SetVelocity(ent->s.number, vel);
	MDP_Wake(ent->s.number);
	if (!Jolt_RagNow(other))
	{
		// (no ragdoll of the physics for him after all: as Jolt_KnockDown - pushed along the floor)
		VectorMA(his_was, given > THING_PUSH_SPEED ? THING_PUSH_SPEED : given, dir, other->client->ps.velocity);
		return;
	}
	G_JoltRagStruck(other);
	// the blow hurts him as a hit of the thing did (Jolt_Hit); his throw is the physics' - the knockback is left out
	if (other->takedamage && k->speed >= 150.0f || k->speed >= 400.0f)
	{
		vec3_t kept = { 0 }, his = { 0 };
		VectorCopy(ent->s.pos.trDelta, kept);
		VectorCopy(other->client->ps.velocity, his);
		VectorScale(k->dir, k->speed, ent->s.pos.trDelta); // (DoImpact reads the speed here)
		DoImpact(ent, other, k->speed >= 400.0f ? qtrue : qfalse);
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
// over. (His body in the physics is moved by the game, it has no weight of its own there - DH 2026-12-10.)
static void Jolt_Weights(const float frame)
{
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
		if (!e->inuse || !e->client || e->health <= 0)
		{
			continue;
		}
		under = e->client->ps.groundEntityNum;
		if (under < 0 || under >= ENTITYNUM_WORLD || s_jolt[under].kind != JOLT_THING)
		{
			continue;
		}
		thing = &g_entities[under];
		t = Thing_Get(thing);
		if (!t || t->holder != ENTITYNUM_NONE)
		{
			continue;
		}
		// the middle of where his feet overlap its top
		for (i = 0; i < 2; i++)
		{
			const float low = e->r.currentOrigin[i] + e->r.mins[i], high = e->r.currentOrigin[i] + e->r.maxs[i];
			const float its_low = thing->r.currentOrigin[i] + thing->r.mins[i], its_high = thing->r.currentOrigin[i] + thing->r.maxs[i];
			const float a = low > its_low ? low : its_low, b = high < its_high ? high : its_high;
			point[i] = a < b ? 0.5f * (a + b) : 0.5f * (its_low + its_high);
		}
		point[2] = e->r.currentOrigin[2] + e->r.mins[2];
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
		VectorCopy(point, m->pressAt);
		m->pressTime = level.time;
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
		if (!e->inuse || !e->client || e->health <= 0 || e->client->ps.groundEntityNum == ENTITYNUM_NONE)
		{
			continue;
		}
		cmd = &e->client->pers.cmd;
		if (!cmd->forwardmove && !cmd->rightmove)
		{
			continue;
		}
		// where he wants to go, and how fast
		yaw = DEG2RAD(e->client->ps.viewangles[YAW]);
		wish[0] = cosf(yaw) * cmd->forwardmove + sinf(yaw) * cmd->rightmove;
		wish[1] = sinf(yaw) * cmd->forwardmove - cosf(yaw) * cmd->rightmove;
		keys = VectorNormalize(wish);
		speed = e->client->ps.speed * (keys < 127.0f ? keys / 127.0f : 1.0f);
		reach = 2.0f + speed * frame; // (it went on by a frame since the game stopped him at it)
		VectorAdd(e->r.currentOrigin, e->r.mins, low);
		VectorAdd(e->r.currentOrigin, e->r.maxs, high);
		VectorCopy(low, near_low);
		VectorCopy(high, near_high);
		for (i = 0; i < 2; i++)
		{
			near_low[i] -= reach;
			near_high[i] += reach;
		}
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
			if (kind != THING_OBJECT && kind != THING_PROP)
			{
				continue;
			}
			VectorAdd(thing->r.currentOrigin, thing->r.mins, its_low);
			VectorAdd(thing->r.currentOrigin, thing->r.maxs, its_high);
			if (its_high[2] <= low[2] + STEPSIZE || its_low[2] >= high[2])
			{
				continue; // (so low he steps onto it, or above his head)
			}
			// the side of it he is at: close to it that way, beside it the other way
			for (i = 0; i < 2; i++)
			{
				j = 1 - i;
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
			t = Thing_Get(thing);
			mass = MDP_Mass(thing->s.number);
			if (!t || t->holder != ENTITYNUM_NONE || mass <= 0.0f)
			{
				continue;
			}
			MDP_Get(thing->s.number, at, NULL, vel);
			want = (speed < THING_PUSH_WALK ? speed : THING_PUSH_WALK) * wish[axis] * side - vel[axis] * side;
			if (want <= 0.0f)
			{
				continue; // (it goes as fast as he does)
			}
			most = THING_PUSH_GRIP * THING_STAND_WEIGHT * g_gravity.value * frame / mass;
			kick[axis] = side * (want < most ? want : most);
			j = 1 - axis;
			point[axis] = side > 0.0f ? its_low[axis] : its_high[axis];
			point[j] = 0.5f * ((low[j] > its_low[j] ? low[j] : its_low[j]) + (high[j] < its_high[j] ? high[j] : its_high[j]));
			point[2] = e->r.currentOrigin[2] < its_low[2] + 1.0f ? its_low[2] + 1.0f
				: e->r.currentOrigin[2] > its_high[2] - 1.0f ? its_high[2] - 1.0f : e->r.currentOrigin[2];
			MDP_Kick(thing->s.number, kick, point);
		}
	}
}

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
	char model[MAX_QPATH];
	vec3_t origin, angles, scale;
	int number; // its number in the clients' list of the map's misc_model_static
	qboolean apart; // its clip brushes were found and kept apart: it can become a thing
	qboolean shared; // another one has a brush of it (two crates in one brush): its box is cut to its model's
	qboolean woken; // a thing now (or gone)
	int brushes[STATIC_MOST_BRUSHES];
	int numBrushes;
	vec3_t mins, maxs; // the box round its brushes (in the world)
	int crate; // one of the map's big crates of brushes: its number there (md_brushcrates.h); -1: a model the map put down
} mapStatic_t;
static mapStatic_t s_statics[MAX_MAP_STATICS];
static int s_numStatics = 0;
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

static qboolean Thing_StaticSmall(const vec3_t lo, const vec3_t hi)
{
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

// by its model's name: a crate, a barrel, a chair... - and not part of the room the word list would take too (the rift's
// crystal pillars and lamps, tanks on a wall, a lamp, the seats bolted into a shuttle)
static qboolean Thing_StaticName(const char* model)
{
	static const char* room[] = { "wall", "lamp", "pilar", "pillar", "floor", "shuttle", "bacta" };
	char name[MAX_QPATH];
	int i = 0;
	if (!Thing_PropName(model))
	{
		return qfalse;
	}
	Q_strncpyz(name, model, sizeof name);
	Q_strlwr(name);
	for (i = 0; i < (int)ARRAY_LEN(room); i++)
	{
		if (strstr(name, room[i]))
		{
			return qfalse;
		}
	}
	return qtrue;
}

// SP_misc_model_static (g_misc.c): one more the map put down - 'number' its number in the clients' list (-1: none)
void G_ThingStaticAdd(const gentity_t* ent, const vec3_t scale, const int number)
{
	mapStatic_t* st = NULL;
	if (!g_thingMapModels.integer || !g_thingProps.integer || number < 0 || s_numStatics >= MAX_MAP_STATICS || !ent->model
		|| !Thing_StaticName(ent->model))
	{
		return;
	}
	st = &s_statics[s_numStatics++];
	memset(st, 0, sizeof * st);
	Q_strncpyz(st->model, ent->model, sizeof st->model);
	VectorCopy(ent->s.origin, st->origin);
	VectorCopy(ent->s.angles, st->angles);
	VectorCopy(scale, st->scale);
	st->number = number;
	st->crate = -1;
}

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
		const mdCrate_t* crate = MDC_Crate(c);
		mapStatic_t* st = &s_statics[s_numStatics++];
		memset(st, 0, sizeof * st);
		MDC_ModelName(c, st->model, sizeof st->model);
		VectorCopy(crate->origin, st->origin);
		st->angles[YAW] = crate->yaw;
		VectorSet(st->scale, 1.0f, 1.0f, 1.0f);
		st->number = -1;
		st->crate = c;
	}
}

// may it be a thing: no side longer than twice what a thing may be (t1_sour: 64 x 64 x 128 the most of them)
static qboolean Thing_CrateSmall(const mdCrate_t* crate)
{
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
	static float points[MAX_MAP_STATICS][3];
	static int brushes[MAX_MAP_STATICS];
	int i = 0;
	for (i = 0; i < s_numStatics; i++)
	{
		const mdCrate_t* crate = s_statics[i].crate >= 0 ? MDC_Crate(s_statics[i].crate) : NULL;
		VectorCopy(s_statics[i].origin, points[i]);
		if (!crate)
		{
			points[i][2] += STATIC_POINT_UP;
		}
		brushes[i] = crate ? crate->brush : -1;
	}
	MDP_MapApartPoints((const float(*)[3])points, brushes, s_numStatics);
}

static qboolean Thing_StaticShares(const mapStatic_t* a, const mapStatic_t* b)
{
	int i = 0, j = 0;
	for (i = 0; i < a->numBrushes; i++)
	{
		for (j = 0; j < b->numBrushes; j++)
		{
			if (a->brushes[i] == b->brushes[j])
			{
				return qtrue;
			}
		}
	}
	return qfalse;
}

// the physics has read the map: which of them have clip brushes of their own (and are no bigger than a thing may be)
static void Thing_StaticsRead(void)
{
	int i = 0, j = 0, k = 0;
	for (i = 0; i < s_numStatics; i++)
	{
		mapStatic_t* st = &s_statics[i];
		int brushes[16];
		const int n = MDP_MapApart(i, brushes, 16, st->mins, st->maxs);
		qboolean small = qtrue;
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
		for (k = 0; k < 3; k++)
		{
			small = small && st->maxs[k] - st->mins[k] <= 2.0f * g_thingMaxSize.value + STATIC_SIZE_SLACK ? qtrue : qfalse;
		}
		if (!small)
		{
			continue;
		}
		st->apart = qtrue;
		st->numBrushes = n;
		memcpy(st->brushes, brushes, n * sizeof brushes[0]);
	}
	for (i = 0; i < s_numStatics; i++)
	{
		for (j = i + 1; j < s_numStatics; j++)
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
					(s_statics[i].crate >= 0 ? &s_statics[j] : &s_statics[i])->apart = qfalse;
					continue;
				}
				s_statics[i].shared = s_statics[j].shared = qtrue;
			}
		}
	}
	for (i = 0; i < s_numStatics; i++)
	{
		mapStatic_t* st = &s_statics[i];
		if (st->apart && !st->shared && st->crate < 0 && !Thing_StaticSmall(st->mins, st->maxs))
		{
			st->apart = qfalse;
		}
	}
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

// the box it takes as a thing: its brushes'; sharing them (a stack in one brush), the part of it its model fills. qfalse: it
// cannot be one (too big; its model unreadable)
static qboolean Thing_StaticBox(const mapStatic_t* st, vec3_t lo, vec3_t hi)
{
	vec3_t model_lo = { 0 }, model_hi = { 0 };
	int k = 0;
	VectorCopy(st->mins, lo);
	VectorCopy(st->maxs, hi);
	if (!st->shared)
	{
		return qtrue;
	}
	if (!Thing_StaticModelBox(st, model_lo, model_hi))
	{
		return qfalse;
	}
	for (k = 0; k < 3; k++)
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

static gentity_t* Thing_StaticWake(int i);

// what the map stood on it, and the one it shares a brush with, go with it (they would hang in the air)
static void Thing_StaticWakeOnIt(const int i)
{
	const mapStatic_t* st = &s_statics[i];
	int j = 0;
	for (j = 0; j < s_numStatics; j++)
	{
		const mapStatic_t* other = &s_statics[j];
		qboolean on_it = qfalse;
		if (j == i || !other->apart || other->woken)
		{
			continue;
		}
		on_it = fabs(other->mins[2] - st->maxs[2]) <= 2.0f && other->mins[0] < st->maxs[0] - 1.0f
			&& other->maxs[0] > st->mins[0] + 1.0f && other->mins[1] < st->maxs[1] - 1.0f && other->maxs[1] > st->mins[1] + 1.0f
			? qtrue : qfalse;
		if (on_it || Thing_StaticShares(st, other))
		{
			Thing_StaticWake(j);
		}
	}
}

// is there room for one more model the game names (MAX_MODELS: past it G_model_index stops the game)? Some are left for
// what the game itself names later.
#define CRATE_MODELS_LEFT 32

// how many more models the game may name (-1: 'name' is one already)
static int Thing_ModelsLeft(const char* name)
{
	int i = 0;
	for (i = 1; i < MAX_MODELS; i++)
	{
		char s[MAX_QPATH] = { 0 };
		trap->GetConfigstring(CS_MODELS + i, s, sizeof s);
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
// which goes with the first of them? (room in the clients' list for each, a model more for each not named yet)
static qboolean Thing_CrateBrushReady(const mapStatic_t* st)
{
	int j = 0, needed = 0, crates = 0;
	for (j = 0; j < s_numStatics; j++)
	{
		const mapStatic_t* o = &s_statics[j];
		if (o->crate < 0 || o->woken || !o->apart || o->numBrushes != 1 || o->brushes[0] != st->brushes[0])
		{
			continue;
		}
		crates++;
		if (Thing_ModelsLeft(o->model) >= 0)
		{
			needed++;
		}
	}
	return (int)strlen(s_cratesString) + 24 * crates <= STATICS_CS_MOST && needed <= Thing_ModelsLeft(NULL) ? qtrue : qfalse;
}

// a big crate of the map's brushes becomes an entity - a thing - where it stands, with the model the clients made of it;
// NULL: it cannot (the clients' list is full, or there is no room for one more model). The others of its brush go with it
// (Thing_StaticWakeOnIt).
static gentity_t* Thing_CrateWake(const int i)
{
	mapStatic_t* st = &s_statics[i];
	const mdCrate_t* crate = MDC_Crate(st->crate);
	gentity_t* ent = NULL;
	vec3_t origin = { 0 }, angles = { 0 };
	if (!crate || !Thing_CrateBrushReady(st))
	{
		return NULL;
	}
	ent = G_Spawn();
	if (!ent)
	{
		return NULL;
	}
	ent->classname = "misc_map_crate";
	ent->model = G_NewString(st->model);
	ent->s.modelIndex = G_model_index(st->model);
	ent->spawnflags = 1; // (solid, as a misc_model_breakable that blocks)
	ent->r.contents = CONTENTS_SOLID | CONTENTS_OPAQUE | CONTENTS_BODY | CONTENTS_MONSTERCLIP | CONTENTS_BOTCLIP;
	ent->count = i;
	if (fabs(crate->yaw) > 0.01f)
	{
		// turned as the map has it: its box as it lies (s.userVec1 / 2, as of one the physics turned), the upright one round it
		VectorCopy(crate->half, ent->s.userVec2);
		VectorSet(ent->s.userVec1, 0.0f, crate->yaw, 0.0f);
		VectorSubtract(crate->mins, crate->origin, ent->r.mins);
		VectorSubtract(crate->maxs, crate->origin, ent->r.maxs);
	}
	else
	{
		VectorScale(crate->half, -1.0f, ent->r.mins);
		VectorCopy(crate->half, ent->r.maxs);
	}
	VectorCopy(st->origin, origin);
	VectorCopy(st->angles, angles);
	G_SetOrigin(ent, origin);
	G_SetAngles(ent, angles);
	trap->LinkEntity((sharedEntity_t*)ent);
	Thing_StaticGone(i, ent);
	Thing_StaticWakeOnIt(i);
	return ent;
}

// it becomes an entity - a thing - where it stands; NULL: it cannot
static gentity_t* Thing_StaticWake(const int i)
{
	mapStatic_t* st = &s_statics[i];
	vec3_t lo = { 0 }, hi = { 0 }, origin = { 0 }, angles = { 0 };
	gentity_t* ent = NULL;
	int j = 0, k = 0;
	char drawn[MAX_QPATH];
	if (!st->apart || st->woken)
	{
		return NULL;
	}
	if (st->crate >= 0)
	{
		return Thing_CrateWake(i);
	}
	if (strlen(s_staticsString) + STATIC_ENTRY_MOST > STATICS_CS_MOST || !trap->CM_BrushContents)
	{
		return NULL; // (the clients' list is full; an engine that cannot take brushes out)
	}
	if (st->shared)
	{
		// all that share its brushes go with it: each must be able to (else none - the brush stays for them)
		for (j = 0; j < s_numStatics; j++)
		{
			vec3_t other_lo = { 0 }, other_hi = { 0 };
			if (s_statics[j].apart && !s_statics[j].woken && (j == i || Thing_StaticShares(st, &s_statics[j]))
				&& !Thing_StaticBox(&s_statics[j], other_lo, other_hi))
			{
				for (k = 0; k < s_numStatics; k++)
				{
					if (k == i || Thing_StaticShares(st, &s_statics[k]))
					{
						s_statics[k].apart = qfalse; // (too big: never)
					}
				}
				return NULL;
			}
		}
	}
	if (!Thing_StaticBox(st, lo, hi))
	{
		return NULL;
	}
	// drawn as the clients make it closed - the side it stood on, any hole that looks down (md_closedmodel.h; DH
	// 2026-12-12: "die anderen map objekte sind unten auch ohne texturen") - if there is room for one more model's name
	if (!MDM_ClosedName(st->model, drawn, sizeof drawn))
	{
		Q_strncpyz(drawn, st->model, sizeof drawn);
	}
	if (!Thing_ModelsLeft(drawn))
	{
		return NULL; // (past MAX_MODELS G_model_index stops the game)
	}
	ent = G_Spawn();
	if (!ent)
	{
		return NULL;
	}
	ent->classname = "misc_model_static";
	ent->model = G_NewString(st->model);
	ent->s.modelIndex = G_model_index(drawn);
	if (st->scale[0] != 1.0f && st->scale[0] == st->scale[1] && st->scale[1] == st->scale[2])
	{
		ent->s.iModelScale = (int)(st->scale[0] * 100.0f); // (the clients draw one scale for all three)
		VectorCopy(st->scale, ent->modelScale);
	}
	ent->spawnflags = 1; // (solid, as a misc_model_breakable that blocks)
	ent->r.contents = CONTENTS_SOLID | CONTENTS_OPAQUE | CONTENTS_BODY | CONTENTS_MONSTERCLIP | CONTENTS_BOTCLIP;
	ent->count = i;
	VectorSubtract(lo, st->origin, ent->r.mins);
	VectorSubtract(hi, st->origin, ent->r.maxs);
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

// where a line from 'eye' along 'forward' goes into the box (units along it; -1: it does not, within 'range')
static float Thing_BoxLineEnters(const vec3_t lo, const vec3_t hi, const vec3_t eye, const vec3_t forward, const float range)
{
	float enter = 0.0f, leave = range;
	int k = 0;
	for (k = 0; k < 3; k++)
	{
		float t1 = 0.0f, t2 = 0.0f;
		if (fabs(forward[k]) < 1.0e-6f)
		{
			if (eye[k] < lo[k] || eye[k] > hi[k])
			{
				return -1.0f;
			}
			continue;
		}
		t1 = (lo[k] - eye[k]) / forward[k];
		t2 = (hi[k] - eye[k]) / forward[k];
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
	int k = 0;
	trap->Trace(&tr, eye, NULL, NULL, point, self ? self->s.number : ENTITYNUM_NONE, MASK_OPAQUE | CONTENTS_SOLID, qfalse, 0, 0);
	if (tr.fraction >= 1.0f)
	{
		return qtrue;
	}
	for (k = 0; k < 3; k++)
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
	int looked_at = -1, best = -1, i = 0, k = 0;
	float looked_at_enter = range, best_dot = 0.978f;
	vec3_t best_point = { 0 };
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
			middle[k] = 0.5f * (st->mins[k] + st->maxs[k]);
		}
		VectorSubtract(middle, eye, dir);
		along = DotProduct(dir, forward);
		if (along < 8.0f || along > range + 64.0f)
		{
			continue;
		}
		enter = Thing_BoxLineEnters(st->mins, st->maxs, eye, forward, range);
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
		VectorMA(eye, along, forward, on_line);
		for (k = 0; k < 3; k++)
		{
			nearest[k] = on_line[k] < st->mins[k] ? st->mins[k] : on_line[k] > st->maxs[k] ? st->maxs[k] : on_line[k];
		}
		VectorSubtract(nearest, eye, dir);
		dist = VectorNormalize(dir);
		if (dist > range || dist < 1.0f)
		{
			continue;
		}
		dot = DotProduct(dir, forward);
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
	if (cone >= 1.0f)
	{
		Thing_StaticsAim(self, eye, forward, radius);
		return;
	}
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
// crates - a thermal detonator beside one of the map's own crates did not move it, it was no entity yet. (As single player.)
void G_ThingStaticsBlast(const vec3_t origin, const float radius)
{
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
		static const mdPhysImport_t imports = { Jolt_Print, Jolt_ReadFile, Jolt_FreeFile };
		s_joltMapTried = qtrue;
		MDP_Start(&imports);
		Thing_StaticsCrates(); // (its big crates of brushes, after its models)
		Thing_StaticsPoints(); // (the map's own crates: their clip brushes kept apart)
		MDP_LoadMap(level.mapname, CONTENTS_SOLID | CONTENTS_PLAYERCLIP);
		Thing_StaticsRead();
	}
	if (!MDP_MapLoaded())
	{
		return;
	}
	frame = (level.time - level.previousTime) * 0.001f;
	if (frame < 0.0f || frame > 0.2f)
	{
		frame = 0.0f; // (a restart, a long stall: the world stands still this frame)
	}
	Jolt_Obstacles(frame);
	Jolt_Weights(frame);
	Jolt_Loads();
	Jolt_Pushes(frame);
	G_JoltRagBeforeStep(frame); // (the ragdolls of the physics world, g_ragphys.c: made, led, struck)
	MDP_Step(frame, g_gravity.value);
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
		Jolt_Hit(hits[h].entA, hits[h].entB, hits[h].speed, hits[h].point, hits[h].normal, !b_body || hits[h].lead == 0 ? qtrue : qfalse);
		Jolt_Hit(hits[h].entB, hits[h].entA, hits[h].speed, hits[h].point, back, !a_body || hits[h].lead == 1 ? qtrue : qfalse);
	}
	G_JoltRagFrame(); // (the bodies go where their ragdolls lie now)
}

// for g_ragphys.c: the physics world runs
qboolean G_ThingsJoltOn(void)
{
	return Jolt_On();
}

// A Force push or pull of a body: it goes as the Force sends it ('t->vel') and turns as its sender looked at it - over its
// middle it tips away from him, under it towards him, at its side it turns round; looked at its middle, it does not turn.
// qfalse: no such push, one whose sender did not look at it (one of the others in the push's cone, a script's throw) or one
// that turned it already: its speed is to be set as it is.
static qboolean Jolt_AimedPush(const gentity_t* ent, thing_t* t)
{
	const int n = ent->s.number;
	const gentity_t* sender;
	vec3_t eye, forward, middle, origin, now, dv, off, point, low, high;
	float ahead, size, along, enter = 0.0f, leave = 1.0e9f;
	int i;
	if (ent->forcePushTime <= level.time || ent->forcePushTime == t->aimedPush || ent->forcePuller < 0
		|| ent->forcePuller >= ENTITYNUM_WORLD || !g_entities[ent->forcePuller].inuse || !g_entities[ent->forcePuller].client)
	{
		return qfalse;
	}
	sender = &g_entities[ent->forcePuller];
	t->aimedPush = ent->forcePushTime;
	VectorCopy(sender->client->ps.origin, eye);
	eye[2] += sender->client->ps.viewheight;
	AngleVectors(sender->client->ps.viewangles, forward, NULL, NULL);
	MDP_GetCentre(n, middle);
	MDP_Get(n, origin, NULL, now);
	VectorSubtract(t->vel, now, dv);
	VectorSubtract(middle, eye, off);
	ahead = DotProduct(off, forward);
	size = VectorLength(dv);
	if (ahead <= 0.0f || size <= 1.0f)
	{
		return qfalse;
	}
	// does his line of sight go through it (its box, a little wider)?
	for (i = 0; i < 3; i++)
	{
		float a, b;
		low[i] = ent->r.currentOrigin[i] + ent->r.mins[i];
		high[i] = ent->r.currentOrigin[i] + ent->r.maxs[i];
		if (fabsf(forward[i]) < 1.0e-6f)
		{
			if (eye[i] < low[i] - THING_PUSH_SLACK || eye[i] > high[i] + THING_PUSH_SLACK)
			{
				return qfalse;
			}
			continue;
		}
		a = (low[i] - THING_PUSH_SLACK - eye[i]) / forward[i];
		b = (high[i] + THING_PUSH_SLACK - eye[i]) / forward[i];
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
	for (i = 0; i < 3; i++)
	{
		const float at = eye[i] + forward[i] * ahead;
		off[i] = (at < low[i] ? low[i] : at > high[i] ? high[i] : at) - middle[i];
	}
	along = DotProduct(off, dv) / size;
	for (i = 0; i < 3; i++)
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
	int entity_list[32];
	vec3_t box_min = { 0 }, box_max = { 0 };
	int i = 0, e = 0, num = 0;
	for (i = 0; i < 3; i++)
	{
		box_min[i] = ent->r.currentOrigin[i] + ent->r.mins[i] - 1.0f;
		box_max[i] = ent->r.currentOrigin[i] + ent->r.maxs[i] + 1.0f;
	}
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
		trap->Trace(&tr, who->r.currentOrigin, who->r.mins, who->r.maxs, who->r.currentOrigin, who->s.number, mask, qfalse, 0, 0);
		if (!tr.startsolid || tr.entityNum != ent->s.number)
		{
			continue; // (not in it)
		}
		VectorCopy(who->r.currentOrigin, above);
		above[2] += STEPSIZE;
		trap->Trace(&tr, above, who->r.mins, who->r.maxs, who->r.currentOrigin, who->s.number, mask, qfalse, 0, 0);
		if (tr.startsolid || tr.allsolid || tr.fraction >= 1.0f)
		{
			continue; // (no room over him, or in it deeper than a step)
		}
		VectorCopy(tr.endpos, who->client->ps.origin);
		VectorCopy(tr.endpos, who->r.currentOrigin);
		trap->LinkEntity((sharedEntity_t*)who);
	}
}

extern const bgWeatherState_t* G_ServerWeather(void); // g_weather.c

// one server frame of a thing that is a body. qtrue: done here
static qboolean Jolt_Run(gentity_t* ent, thing_t* t)
{
	const int n = ent->s.number;
	joltMirror_t* m = &s_jolt[n];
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
		m->kind = JOLT_THING;
		m->stamp = ent->freetime;
		if (ent->s.pos.trType != TR_GRAVITY)
		{
			VectorClear(t->vel);
		}
	}

	// set going from outside (force push / pull - added to the speed in its trajectory -, an explosion's toss): out of
	// the hand, with the speed it was given
	if (ent->s.pos.trType == TR_GRAVITY || !VectorCompare(ent->s.pos.trDelta, vec3_origin))
	{
		if (t->holder != ENTITYNUM_NONE)
		{
			G_ThingLetGo(ent);
			t->thrownTime = level.time + THING_THROWN_TIME; // (the grip that still reaches for it does not catch it in the air)
		}
		if (ent->s.pos.trType == TR_GRAVITY)
		{
			BG_EvaluateTrajectoryDelta(&ent->s.pos, level.time, t->vel);
		}
		else
		{
			MDP_Get(n, origin, NULL, t->vel);
			VectorAdd(t->vel, ent->s.pos.trDelta, t->vel);
		}
		Thing_Pushed(ent, t);
		if (!Jolt_AimedPush(ent, t))
		{
			MDP_SetVelocity(n, t->vel);
		}
		ent->s.pos.trType = TR_INTERPOLATE;
		VectorClear(ent->s.pos.trDelta);
	}

	if (t->holder != ENTITYNUM_NONE)
	{
		holder = &g_entities[t->holder];
		if (level.time - t->holdTime > THING_HOLD_TIMEOUT || !Thing_MayHold(holder) || holder->health <= 0)
		{
			G_ThingLetGo(ent); // (the grip ended without a word: he died, he left)
			holder = NULL;
		}
	}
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
		most = most > THING_HOLD_SPEED ? THING_HOLD_SPEED : most < 150.0f ? 150.0f : most;
		speed = VectorLength(want);
		if (speed > most)
		{
			VectorScale(want, most / speed, want);
		}
		VectorMA(want, THING_WIND_HELD, wind, want); // (it sways in the hand)
		// A hand has a most force: its speed changes by at most THING_HOLD_ACCEL a second. (Set outright every frame it was
		// driven into a wall with up to 500 units / s each frame and pressed there it shook and knocked - DH 2026-12-10.)
		{
			vec3_t had = { 0 }, change = { 0 };
			const float most_change = THING_HOLD_ACCEL * (level.time - level.previousTime) * 0.001f;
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

	// where it is now, how it is turned, the box round it (to the clients too: CG_ThingBox)
	MDP_Get(n, origin, angles, vel);
	MDP_GetBounds(n, mins, maxs);
	if (origin[2] < -65536.0f)
	{
		MDP_MakeDynamic(n, 0); // (out of the world: it stays where it fell to)
	}
	VectorCopy(origin, ent->r.currentOrigin);
	VectorCopy(angles, ent->r.currentAngles);
	VectorCopy(mins, ent->r.mins);
	VectorCopy(maxs, ent->r.maxs);
	VectorCopy(mins, ent->s.origin2);
	VectorCopy(maxs, ent->s.angles2);
	// and its box as it lies, for the traces of the server and of the clients' prediction (qcommon/q_turnedbox.h): who
	// stands on it stands on its top aslant, not on the upright box round it - that grew over his feet when it tipped by a
	// hair, and he stuck in it
	if (!MDP_GetBox(n, ent->s.userVec2, ent->s.userVec1))
	{
		VectorClear(ent->s.userVec1);
		VectorClear(ent->s.userVec2);
	}
	t->awake = holder || MDP_Awake(n) ? qtrue : qfalse;
	VectorCopy(vel, t->vel);
	if (t->awake)
	{
		VectorCopy(origin, ent->s.pos.trBase);
		VectorClear(ent->s.pos.trDelta); // (the clients go from snapshot to snapshot)
		if (ent->s.pos.trType != TR_INTERPOLATE)
		{
			ent->s.pos.trType = TR_INTERPOLATE;
			ent->s.pos.trTime = level.time;
			ent->s.pos.trDuration = 0;
		}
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
	if (ent->r.linked)
	{
		trap->LinkEntity((sharedEntity_t*)ent);
		if (t->awake)
		{
			Jolt_LiftOut(ent);
		}
	}
	Thing_ModelScript(ent);
	return qtrue;
}

// an explosion near a thing (G_RadiusDamage, after its damage): with g_thingPhysics 2 the thing is thrown - harder the
// nearer and the lighter, as a player's knockback - and turned, as the blast takes it at the side that faces it. (The
// game's knockback does not move a thing at rest; the speed it gave one in motion is this one.)
void G_ThingBlast(gentity_t* ent, const vec3_t origin, const float points)
{
	thing_t* t = NULL;
	vec3_t middle = { 0 }, dir = { 0 }, hit = { 0 };
	float speed = 0.0f;
	int i = 0;
	if (!ent || !ent->inuse || ent->client || ent->s.eType == ET_ITEM || points <= 0.0f || !Jolt_On() || !G_ThingClaim(ent))
	{
		return;
	}
	t = &s_things[ent->s.number];
	if (s_jolt[ent->s.number].kind != JOLT_THING && !Jolt_Run(ent, t))
	{
		return;
	}
	if (t->holder != ENTITYNUM_NONE)
	{
		G_ThingLetGo(ent); // (torn out of the hand)
		t->thrownTime = level.time + THING_THROWN_TIME;
	}
	G_ThingMiddle(ent, middle);
	for (i = 0; i < 3; i++)
	{
		const float low = ent->r.currentOrigin[i] + ent->r.mins[i], high = ent->r.currentOrigin[i] + ent->r.maxs[i];
		hit[i] = origin[i] < low ? low : origin[i] > high ? high : origin[i]; // (the point of it nearest to the blast)
	}
	VectorSubtract(middle, origin, dir);
	dir[2] += 24.0f; // (as G_RadiusDamage: a little up)
	VectorNormalize(dir);
	speed = g_knockback.value * points / Thing_Mass(ent) * 0.8f;
	speed = speed > THING_BLAST_SPEED ? THING_BLAST_SPEED : speed;
	VectorScale(dir, speed, dir);
	MDP_Kick(ent->s.number, dir, hit);
	VectorClear(ent->s.pos.trDelta); // (not a push for Jolt_Run: the knockback's speed is left out)
	ent->s.pos.trType = TR_INTERPOLATE;
	Thing_WakeAbove(ent, 0);
}

// One of the map's own crates at the point a shot or a blade landed on ('normal': of the face it met - a little in from
// there is inside its box, not in the floor or the wall beside it): it becomes a thing. No such crate there: nothing.
static gentity_t* Thing_StaticWakeAt(const vec3_t at, const vec3_t normal)
{
	vec3_t in = { 0 };
	int i = 0, k = 0;
	VectorMA(at, -THING_HIT_INSIDE, normal, in);
	for (i = 0; i < s_numStatics; i++)
	{
		const mapStatic_t* st = &s_statics[i];
		if (!st->apart || st->woken)
		{
			continue;
		}
		for (k = 0; k < 3; k++)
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
	thing_t* t = NULL;
	vec3_t dv = { 0 };
	float speed = 0.0f;
	int n = 0;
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
	n = other->s.number;
	t = &s_things[n];
	if (t->holder != ENTITYNUM_NONE || (pause && level.time < s_knockTime[n]))
	{
		return qfalse;
	}
	VectorCopy(dir, dv);
	if (VectorNormalize(dv) < 0.001f || (s_jolt[n].kind != JOLT_THING && !Jolt_Run(other, t)))
	{
		return qfalse;
	}
	speed = g_knockback.value * points / Thing_Mass(other) * THING_HIT_PUSH;
	speed = speed > THING_HIT_SPEED ? THING_HIT_SPEED : speed;
	VectorScale(dv, speed, dv);
	MDP_Shove(n, dv, at, THING_HIT_TURN);
	VectorClear(other->s.pos.trDelta); // (not a push for Jolt_Run, as G_ThingBlast)
	other->s.pos.trType = TR_INTERPOLATE;
	Thing_WakeAbove(other, 0);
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
	int k = 0;
	for (k = 0; k < 3; k++)
	{
		const float way = to[k] - from[k];
		float a = 0.0f, b = 0.0f;
		if (fabsf(way) < 1.0e-6f)
		{
			if (from[k] < mins[k] || from[k] > maxs[k])
			{
				return -1.0f;
			}
			continue;
		}
		a = (mins[k] - from[k]) / way;
		b = (maxs[k] - from[k]) / way;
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
// line, not by the trace the saber's damage makes: that one is a box as thick as the blade, it starts inside the crate
// he stands at and says nothing of it then (jp_th_mp2: every blow at a crate he stood at).
void G_ThingSaberBlade(const gentity_t* self, const vec3_t base, const vec3_t tip, const vec3_t swing)
{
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
		if (part >= 0.0f && part < nearest)
		{
			nearest = part;
			hit_static = i;
		}
	}
	for (i = 0; i < 3; i++)
	{
		box_min[i] = base[i] < tip[i] ? base[i] : tip[i];
		box_max[i] = base[i] > tip[i] ? base[i] : tip[i];
	}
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
	for (i = 0; i < 3; i++)
	{
		at[i] = base[i] + nearest * (tip[i] - base[i]);
	}
	// the way the blade goes, and a little away from him - and not mostly down: a chop from above only pressed it into
	// the floor, and nothing was seen of the blow (jp_th_mp5)
	VectorCopy(swing, way);
	G_ThingMiddle(hit, away);
	VectorSubtract(away, self->r.currentOrigin, away);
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
		s_joltFrameTime = level.time;
		Jolt_Frame(); // (once a frame, before the first thing: the physics world goes on)
	}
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
			if (ent->r.svFlags & SVF_BROKEN && !t->grounded)
			{
				// broken in the air: what is left of it lies on the floor under it
				trace_t tr = { 0 };
				vec3_t below = { 0 };
				VectorCopy(ent->r.currentOrigin, below);
				below[2] -= 4096.0f;
				trap->Trace(&tr, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, below, ent->s.number, MASK_SOLID, qfalse, 0, 0);
				if (!tr.allsolid && tr.fraction < 1.0f)
				{
					VectorCopy(tr.endpos, ent->r.currentOrigin);
				}
			}
			G_SetOrigin(ent, ent->r.currentOrigin); // (it stays where it is)
			if (ent->r.linked)
			{
				trap->LinkEntity((sharedEntity_t*)ent);
			}
		}
		memset(t, 0, sizeof * t); // (the holder's note stays: his grip ends on something that was a thing - G_ThingGripEnd)
		if (s_jolt[ent->s.number].kind == JOLT_THING)
		{
			Jolt_Forget(ent->s.number);
		}
		return qfalse;
	}
	frame = (level.time - level.previousTime) * 0.001f;
	if (frame < 0.0f || frame > 0.2f)
	{
		frame = 0.0f; // (a restart, a long stall: no move this frame)
	}
	is_item = ent->s.eType == ET_ITEM ? qtrue : qfalse;
	if (!is_item && Jolt_On() && Jolt_Run(ent, t))
	{
		return qtrue; // (g_thingPhysics 2: a rigid body)
	}

	VectorCopy(ent->r.currentOrigin, ride_from); // (its speed - for what stands on it - counts the way a lift takes it)
	if (!is_item && Thing_Ride(ent, t) && (!ent->inuse || G_ThingKind(ent) == THING_NONE))
	{
		return qtrue; // (crushed)
	}

	if (!t->awake)
	{
		if (ent->s.pos.trType == TR_GRAVITY)
		{
			// somebody else set it going (force push / pull, an explosion's toss)
			BG_EvaluateTrajectoryDelta(&ent->s.pos, level.time, t->vel);
			Thing_Pushed(ent, t);
			t->awake = qtrue;
			t->grounded = qfalse;
			t->groundEnt = ENTITYNUM_NONE;
			t->quiet = 0;
			if (is_item)
			{
				// what stood on it stays on it - lifted with it, taken along by the friction between them (it slides off
				// behind when it is pushed out from under it); what lay on a pick-up item stays behind
				Thing_WakeAbove(ent, 0);
			}
		}
		else if (level.time >= t->checkTime)
		{
			trace_t tr = { 0 };
			vec3_t below = { 0 };
			t->checkTime = level.time + THING_CHECK_TIME;
			VectorCopy(ent->r.currentOrigin, below);
			below[2] -= 1.0f;
			Thing_Trace(&tr, ent, ent->r.currentOrigin, below);
			if (tr.fraction >= 1.0f && !tr.startsolid && !tr.allsolid && g_gravity.value > 0)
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
	else if (ent->s.pos.trType == TR_GRAVITY || !VectorCompare(ent->s.pos.trDelta, vec3_origin))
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
			BG_EvaluateTrajectoryDelta(&ent->s.pos, level.time, t->vel);
		}
		else
		{
			VectorAdd(t->vel, ent->s.pos.trDelta, t->vel); // (its own speed is not kept in the trajectory here)
		}
		Thing_Pushed(ent, t);
		t->grounded = qfalse;
		t->groundEnt = ENTITYNUM_NONE;
		t->quiet = 0;
		if (is_item)
		{
			// what stood on it stays on it - lifted with it, taken along by the friction between them (it slides off
			// behind when it is pushed out from under it); what lay on a pick-up item stays behind
			Thing_WakeAbove(ent, 0);
		}
	}

	if (t->holder != ENTITYNUM_NONE)
	{
		holder = &g_entities[t->holder];
		if (level.time - t->holdTime > THING_HOLD_TIMEOUT || !Thing_MayHold(holder) || holder->health <= 0)
		{
			G_ThingLetGo(ent); // (the grip ended without a word: he died, he left)
			holder = NULL;
		}
	}

	// a model takes along what stands on it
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
			mass += Thing_Mass(&g_entities[stack[rider]]);
		}
		most = THING_HOLD_SPEED * 100.0f / mass;
		VectorSubtract(t->holdTo, ent->r.currentOrigin, want);
		VectorScale(want, THING_HOLD_PULL, want);
		most = most > THING_HOLD_SPEED ? THING_HOLD_SPEED : most < 150.0f ? 150.0f : most;
		speed = VectorLength(want);
		if (speed > most)
		{
			VectorScale(want, most / speed, want);
		}
		VectorCopy(want, t->vel);
		t->grounded = qfalse;
	}
	else
	{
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
		else if (g_gravity.value > 0)
		{
			t->vel[2] -= g_gravity.value * frame;
		}
		speed = VectorLength(t->vel);
		if (speed > THING_MAX_SPEED)
		{
			VectorScale(t->vel, THING_MAX_SPEED / speed, t->vel);
		}
	}

	// the move, in up to three pieces: stopped by a floor, turned by a wall
	VectorCopy(ent->r.currentOrigin, old_origin);
	left = frame;
	Thing_Aside(stack + 1, stack_count - 1, stack_contents + 1, qtrue); // (what stands on it does not stop it)
	for (bump = 0; bump < 3 && left > 0.0f; bump++)
	{
		vec3_t to = { 0 };
		trace_t tr = { 0 };
		float into = 0.0f, away = 0.0f;
		gentity_t* other = NULL;
		vec3_t other_speed = { 0 };

		VectorMA(ent->r.currentOrigin, left, t->vel, to);
		if (VectorCompare(to, ent->r.currentOrigin))
		{
			break;
		}
		Thing_Trace(&tr, ent, ent->r.currentOrigin, to);
		if (tr.allsolid)
		{
			if (holder)
			{
				// it stands in something (pressed into a corner it can end up so): free to come out of it towards
				// where it is wanted, not further in
				trace_t out = { 0 };
				trap->Trace(&out, to, ent->r.mins, ent->r.maxs, to, ent->s.number, Thing_Mask(ent), qfalse, 0, 0);
				if (!out.startsolid && !out.allsolid)
				{
					VectorCopy(to, ent->r.currentOrigin);
				}
			}
			else
			{
				VectorClear(t->vel);
				t->grounded = qtrue; // (nowhere to go: it rests)
			}
			break;
		}
		VectorCopy(tr.endpos, ent->r.currentOrigin);
		if (tr.fraction >= 1.0f)
		{
			break;
		}
		left *= 1.0f - tr.fraction;
		other = tr.entityNum < ENTITYNUM_WORLD ? &g_entities[tr.entityNum] : NULL;
		// It meets what it hits with the difference of their speeds - a crate brushing a crate that goes the same way
		// hits it softly, one thrown at a player running at it hard. (Its own speed alone hurt: a crate sliding off the
		// one it stood on hurt that one.)
		Thing_OtherSpeed(other, other_speed);
		into = DotProduct(other_speed, tr.plane.normal) - DotProduct(t->vel, tr.plane.normal);
		if (into > 0.0f)
		{
			// The knock with the speed it really came with in its last frame: held or pushed against a wall it is driven into
			// it every frame but does not move into it - no knock then. (By the speed it was given it knocked five times a
			// second - DH 2026-12-10: "wenn man die gegen eine Wand drueckt, spielt dauerhaft der sound ab".)
			const float knock = DotProduct(other_speed, tr.plane.normal) - DotProduct(t->went, tr.plane.normal);
			Thing_HitSound(ent, t, knock < into ? knock : into);
			if (!is_item && !holder && other && ((other->takedamage && into >= 150.0f) || into >= 400.0f))
			{
				// a thrown model hurts whom it hits, and itself when it hits hard (as a falling model always did)
				VectorSubtract(t->vel, other_speed, ent->s.pos.trDelta); // (DoImpact reads the speed here)
				DoImpact(ent, other, !(tr.surfaceFlags & SURF_NODAMAGE) && into >= 400.0f ? qtrue : qfalse);
				if (!ent->inuse || G_ThingKind(ent) == THING_NONE)
				{
					Thing_Aside(stack + 1, stack_count - 1, stack_contents + 1, qfalse);
					return qtrue; // it broke (the next frame clears up)
				}
				VectorClear(ent->s.pos.trDelta);
			}
			if (!is_item && !holder && other && ent->touch)
			{
				ent->touch(ent, other, &tr);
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
		// wall stayed hanging on it.
		away = DotProduct(t->vel, tr.plane.normal) - DotProduct(other_speed, tr.plane.normal);
		if (away < 2.0f)
		{
			VectorMA(t->vel, 2.0f - away, tr.plane.normal, t->vel);
		}
	}

	// What stands on it is lifted with it, and goes down with it as long as it does not sink faster than a fall. Sideways it
	// is not moved with it: it has its own speed, and the friction between them takes it along (above, in its own frame).
	// (Until 10.12. a stack moved as one, as if glued together - DH: "wie in echt".)
	was_up = t->went[2];
	VectorSubtract(ent->r.currentOrigin, old_origin, move);
	if (stack_count > 1)
	{
		qboolean left_behind = qfalse;
		const int own_contents = ent->r.contents;
		ent->r.contents = 0;
		if (move[2] > 0.0f)
		{
			vec3_t up = { 0 };
			up[2] = move[2];
			if (Thing_StackRoom(stack + 1, stack_count - 1, up) < 1.0f)
			{
				// they cannot go up so far (a ceiling over them): it cannot either. Back, and again piece by piece - up as
				// far as all of them can, then to the sides by itself. (All of the way or none of it: held up against a
				// ceiling it hung there and would not turn.)
				int axis = 0;
				VectorCopy(old_origin, ent->r.currentOrigin);
				for (axis = 2; axis >= 0; axis--)
				{
					trace_t tr = { 0 };
					vec3_t piece = { 0 }, to = { 0 };
					float part = 0.0f, riders_part = 0.0f;
					piece[axis] = move[axis];
					if (piece[axis] == 0.0f)
					{
						continue;
					}
					VectorAdd(ent->r.currentOrigin, piece, to);
					trap->Trace(&tr, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, to, ent->s.number, Thing_Mask(ent), qfalse, 0, 0);
					part = tr.allsolid ? 0.0f : tr.fraction;
					if (axis == 2)
					{
						riders_part = Thing_StackRoom(stack + 1, stack_count - 1, piece);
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
					VectorAdd(ent->r.currentOrigin, piece, ent->r.currentOrigin);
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
			if (g_gravity.value <= 0.0f || was_up - move[2] / frame > 1.25f * g_gravity.value * frame + 1.0f)
			{
				left_behind = qtrue; // pulled down faster than they fall: they are left in the air and fall after it
			}
			else
			{
				vec3_t down = { 0 };
				down[2] = move[2];
				Thing_StackGo(stack + 1, stack_count - 1, down);
			}
		}
		ent->r.contents = own_contents;
		Thing_Aside(stack + 1, stack_count - 1, stack_contents + 1, qfalse);
		if (!VectorCompare(move, vec3_origin))
		{
			int rider = 0;
			Thing_StackShow(stack + 1, stack_count - 1); // (awake: the friction takes them along)
			for (rider = 1; left_behind && rider < stack_count; rider++)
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
		vec3_t went = { 0 };
		VectorSubtract(ent->r.currentOrigin, ride_from, went);
		t->rise = (went[2] / frame - was_up) / frame;
		VectorScale(went, 1.0f / frame, t->went);
	}

	if (!holder && t->grounded)
	{
		// still something under it?
		trace_t tr = { 0 };
		vec3_t below = { 0 };
		VectorCopy(ent->r.currentOrigin, below);
		below[2] -= 1.0f;
		Thing_Trace(&tr, ent, ent->r.currentOrigin, below);
		if (tr.fraction >= 1.0f && !tr.startsolid && !tr.allsolid)
		{
			t->grounded = qfalse;
			t->groundEnt = ENTITYNUM_NONE;
			t->quiet = 0;
		}
		else
		{
			vec3_t under = { 0 }, out = { 0 };
			float press = 1.0f, slide_x = 0.0f, slide_y = 0.0f;
			qboolean on_moving = qfalse;
			t->groundEnt = tr.entityNum;
			on_moving = Thing_Under(t, under, &press); // (on a thing in motion it does not come to rest)
			slide_x = t->vel[0] - under[0];
			slide_y = t->vel[1] - under[1];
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
						Thing_ItemThink(ent, t);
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
		memset(t, 0, sizeof * t);
		G_FreeEntity(ent);
		return qtrue;
	}

	Thing_Show(ent);
	if (!holder && !is_item)
	{
		// a jump pad, a wind tunnel: it throws a model that moves (it writes the speed into the trajectory)
		g_mover_touch_push_triggers(ent, old_origin);
		if (!ent->inuse)
		{
			return qtrue;
		}
		if (!VectorCompare(ent->s.pos.trDelta, vec3_origin))
		{
			VectorCopy(ent->s.pos.trDelta, t->vel);
			VectorClear(ent->s.pos.trDelta);
			t->grounded = qfalse;
			t->quiet = 0;
		}
	}
	if (is_item)
	{
		if (holder && ent->think == ResetItem)
		{
			ent->nextthink = level.time + THING_HOME_TIME; // (not out of his hand)
		}
		Thing_ItemThink(ent, t);
	}
	else
	{
		Thing_ModelScript(ent);
	}
	return qtrue;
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
		Thing_StaticsAim(self, eye, forward, range); // (the map's own crate he aims at is an entity first)
	}
	for (i = 0; i < 3; i++)
	{
		box_min[i] = eye[i] - range;
		box_max[i] = eye[i] + range;
	}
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
		G_ThingMiddle(ent, middle);
		VectorSubtract(middle, eye, dir);
		along = DotProduct(dir, forward);
		if (along < 8.0f || along > range)
		{
			continue;
		}
		enter = Thing_LineEnters(ent, eye, forward, range);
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
			VectorMA(eye, along, forward, on_line);
			for (i = 0; i < 3; i++)
			{
				const float low = ent->r.currentOrigin[i] + ent->r.mins[i], high = ent->r.currentOrigin[i] + ent->r.maxs[i];
				nearest[i] = on_line[i] < low ? low : on_line[i] > high ? high : on_line[i];
			}
			VectorSubtract(nearest, eye, dir);
			dist = VectorNormalize(dir);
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
		t = Thing_Get(ent);
		if (t && t->holder != ENTITYNUM_NONE && t->holder != self->s.number && level.time - t->holdTime <= THING_HOLD_TIMEOUT)
		{
			continue; // somebody else has it
		}
		if (enter >= 0.0f)
		{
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