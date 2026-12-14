/*
===========================================================================
Things: what lies or stands in a map can be lifted, carried, thrown and stacked (g_things.cpp, DH 2026-12-08)
===========================================================================
*/
#pragma once

enum thingKind_t
{
	THING_NONE,
	THING_ITEM, // a pick-up item
	THING_OBJECT, // a model that falls (the map's "gravity" key, or a prop that has been taken once)
	THING_PROP // a small solid model that stands on something and has not been moved yet (g_thingProps)
};

void G_ThingsReset();
thingKind_t G_ThingKind(const gentity_t* ent);
void G_ThingMiddle(const gentity_t* ent, vec3_t middle);
qboolean G_ThingClaim(gentity_t* ent);
qboolean G_ThingPushable(const gentity_t* ent, const gentity_t* pusher);
qboolean G_ThingPushed(gentity_t* ent, const gentity_t* pusher);
qboolean G_ThingHold(gentity_t* ent, const gentity_t* holder, const vec3_t to);
qboolean G_ThingTake(gentity_t* ent, const gentity_t* holder);
qboolean G_ThingHoldGrip(gentity_t* ent, const gentity_t* holder, const vec3_t hand, const vec3_t dir, const vec3_t lift_to,
	qboolean carry);
qboolean G_ThingHeldBy(const gentity_t* ent, const gentity_t* holder);
void G_ThingLetGo(gentity_t* ent);
qboolean G_ThingGripEnd(gentity_t* ent, const gentity_t* holder);
qboolean G_ThingRun(gentity_t* ent);
qboolean G_ThingVelocity(const gentity_t* ent, vec3_t vel); // a thing held or in motion: its speed (qfalse: none, or at rest)
void G_ThingBlast(gentity_t* ent, const vec3_t origin, float points); // an explosion's push (g_thingPhysics 2)
// a hit knocks the thing it lands on (g_thingPhysics 2; 'other': what the trace met - the world: the map's own crate there)
void G_ThingShot(gentity_t* other, const vec3_t at, const vec3_t normal, const vec3_t dir, float points);
void G_ThingSaberBlade(const gentity_t* self, const vec3_t base, const vec3_t tip, const vec3_t swing);
void G_ThingSaberWall(const gentity_t* self, const vec3_t at);
gentity_t* G_ThingFindAim(const gentity_t* self, const vec3_t eye, const vec3_t forward, float range);
// the crates the map draws by itself (misc_model_static): noted when it spawns; a push or pull makes those it reaches things
void G_ThingStaticAdd(const gentity_t* ent, const vec3_t scale, int misc);
void G_ThingStaticsCone(const gentity_t* self, const vec3_t center, const vec3_t forward, float radius, float cone);
void G_ThingStaticsBlast(const vec3_t origin, float radius); // an explosion: those it reaches become things first
qboolean G_ThingBlastable(const gentity_t* ent); // would an explosion throw it?
