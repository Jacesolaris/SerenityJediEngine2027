#pragma once

#ifdef SP_GAME
/*
===========================================================================
Things: what lies or stands in a map can be lifted, carried, thrown and stacked (g_things.cpp, DH 2026-12-08)
===========================================================================
*/

enum thingKind_t
{
#else
/*
===========================================================================
Things (DH 2026-12-08): what lies or stands in a map can be lifted, carried, thrown and stacked - see g_things.c
===========================================================================
*/

typedef enum thingKind_e
{
#endif
	THING_NONE,
	THING_ITEM, // a pick-up item
	THING_OBJECT, // a model that falls (the map's "gravity" key, or a prop that has been taken once)
#ifdef SP_GAME
	THING_PROP // a small solid model that stands on something and has not been moved yet (g_thingProps)
};

void G_ThingsReset();
#else
	THING_PROP // a small solid model that stands on something (it becomes an OBJECT when it is first taken)
} thingKind_t;

void G_ThingsReset(void);
#endif
thingKind_t G_ThingKind(const gentity_t* ent);
void G_ThingMiddle(const gentity_t* ent, vec3_t middle);
qboolean G_ThingClaim(gentity_t* ent);
#ifndef SP_GAME
void G_ThingPut(gentity_t* ent, const vec3_t org); // set down somewhere else at once
#endif
qboolean G_ThingPushable(const gentity_t* ent, const gentity_t* pusher);
qboolean G_ThingPushed(gentity_t* ent, const gentity_t* pusher);
qboolean G_ThingHold(gentity_t* ent, const gentity_t* holder, const vec3_t to);
qboolean G_ThingTake(gentity_t* ent, const gentity_t* holder);
#ifdef SP_GAME
qboolean G_ThingHoldGrip(gentity_t* ent, const gentity_t* holder, const vec3_t hand, const vec3_t dir, const vec3_t lift_to,
	qboolean carry);
#else
qboolean G_ThingHoldGrip(gentity_t* ent, const gentity_t* holder, const vec3_t eye, const vec3_t hand, const vec3_t dir, qboolean carry);
#endif
qboolean G_ThingHeldBy(const gentity_t* ent, const gentity_t* holder);
#ifndef SP_GAME
qboolean G_ThingInHand(const gentity_t* holder, const gentity_t* ent);
#endif
void G_ThingLetGo(gentity_t* ent);
qboolean G_ThingInWay(const gentity_t* ent, const gentity_t* door, const vec3_t move); // of a door that shuts
qboolean G_ThingRidesOn(const gentity_t* ent, const gentity_t* door);
qboolean G_ThingGripEnd(gentity_t* ent, const gentity_t* holder);
qboolean G_ThingRun(gentity_t* ent);
qboolean G_ThingVelocity(const gentity_t* ent, vec3_t vel); // a thing held or in motion: its speed (qfalse: none, or at rest)
#ifndef SP_GAME
qboolean G_ThingsShoveFrom(const gentity_t* who, const vec3_t at, const vec3_t mins, const vec3_t maxs); // one getting up at 'at' shoves a thing off his place (qtrue: none there)
qboolean G_ThingsPinning(const gentity_t* who, const vec3_t mins, const vec3_t maxs); // a heavy thing lies where he lies: he stays down
qboolean G_ThingsJoltOn(void); // the physics world runs (g_thingPhysics 2, the map read)
#endif
void G_ThingBlast(gentity_t* ent, const vec3_t origin, float points); // an explosion's push (g_thingPhysics 2)
// a hit knocks the thing it lands on (g_thingPhysics 2; 'other': what the trace met - the world: the map's own crate there)
void G_ThingShot(gentity_t* other, const vec3_t at, const vec3_t normal, const vec3_t dir, float points);
void G_ThingSaberBlade(const gentity_t* self, const vec3_t base, const vec3_t tip, const vec3_t swing);
#ifdef SP_GAME
void G_ThingSaberWall(const gentity_t* self, const vec3_t at);
#endif
gentity_t* G_ThingFindAim(const gentity_t* self, const vec3_t eye, const vec3_t forward, float range);
#ifdef SP_GAME
// the crates the map draws by itself (misc_model_static): noted when it spawns; a push or pull makes those it reaches things
void G_ThingStaticAdd(const gentity_t* ent, const vec3_t scale, int misc);
void G_ThingStaticsCone(const gentity_t* self, const vec3_t center, const vec3_t forward, float radius, float cone);
#else
// the map's own crates (misc_model_static): one more the map put down (g_misc.c; 'number' in the clients' list, -1: none);
// a push or pull is about to list what it reaches (w_force.c: those of them it reaches become things first); the game ends
void G_ThingStaticAdd(const gentity_t* ent, const vec3_t scale, int number);
void G_ThingStaticsCone(const gentity_t* self, const vec3_t eye, const vec3_t center, const vec3_t forward, float radius, float cone);
#endif
void G_ThingStaticsBlast(const vec3_t origin, float radius); // an explosion: those it reaches become things first
qboolean G_ThingBlastable(const gentity_t* ent); // would an explosion throw it?
#ifndef SP_GAME
void G_ThingsShutdown(void);

// the ragdolls of the physics world (g_ragphys.c; DH 2026-12-12)
qboolean G_JoltRagsOn(void);
qboolean G_JoltRagged(const gentity_t* ent); // his body is one now
qboolean G_JoltRagLed(const gentity_t* ent); // ... held up by a grip (pmove moves it)
qboolean G_JoltRagLedPlace(const gentity_t* ent, vec3_t place); // ... where it hangs then (not where it is led: ps.origin)
qboolean G_JoltRagLeadBox(const gentity_t* ent, vec3_t mins, vec3_t maxs); // ... with this box (qfalse: not led)
qboolean G_JoltRagLeadPoint(const gentity_t* ent, vec3_t point); // ... where its head is led (the grip's place for it)
qboolean G_JoltRagNow(gentity_t* ent); // one knocked down: his body is one now (qfalse: the clients' ragdoll)
void G_JoltRagStruck(const gentity_t* ent); // a heavy thing knocked him down and goes on into him
qboolean G_JoltRagUnder(const gentity_t* ent, const vec3_t centre, const vec3_t half, const vec3_t angles);
qboolean G_JoltRagLies(const gentity_t* ent, vec3_t hips, vec3_t chest, vec3_t front);
int G_JoltRagPoints(const gentity_t* ent, vec3_t* out, int most); // where its parts lie (Force Grip's search near the aim)
qboolean G_JoltRagStandAt(const gentity_t* ent, const float* from, vec3_t place, vec3_t mins, vec3_t maxs);
void G_JoltRagRise(gentity_t* ent, const float* from);
void G_JoltRagBox(gentity_t* ent, qboolean fresh);
void G_JoltRagBeforeStep(float frame);
void G_JoltRagFrame(void);
void G_JoltRagReset(void);
void G_JoltRagLimbCut(const gentity_t* ent, int limb_type);
void G_JoltRagToBody(gentity_t* ent, gentity_t* body); // a player respawns: his ragdoll goes on as his body's (or ends) // the old dismemberment took this limb off (G_Dismember)
#endif
