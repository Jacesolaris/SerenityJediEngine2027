/*
===========================================================================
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

#include "game/g_local.h"
#ifdef SP_GAME
#include "game/g_functions.h"
#include "game/b_local.h"
#endif

extern void g_mover_touch_push_triggers(gentity_t* ent, vec3_t old_org);
void G_StopObjectMoving(gentity_t* object);

#ifndef SP_GAME
void pitch_roll_for_slope(gentity_t* forwhom, vec3_t pass_slope);
#endif

/*
================
G_BounceMissile

================
*/
void G_BounceObject(gentity_t* ent, const trace_t* trace)
{
	vec3_t velocity = { 0 };

	// reflect the velocity on the trace plane
	const int hit_time = level.previousTime + (level.time - level.previousTime) * trace->fraction;
#ifdef SP_GAME
	EvaluateTrajectoryDelta(&ent->s.pos, hit_time, velocity);
#else
	BG_EvaluateTrajectoryDelta(&ent->s.pos, hit_time, velocity);
#endif
	const float dot = DotProduct(velocity, trace->plane.normal);
#ifdef SP_GAME
	float bounce_factor = 60 / ent->mass;
#else
	//	bounceFactor = 60/ent->mass;		// NOTENOTE Mass is not yet implemented
	float bounce_factor = 1.0f;
#endif
	if (bounce_factor > 1.0f)
	{
		bounce_factor = 1.0f;
	}
	VectorMA(velocity, -2 * dot * bounce_factor, trace->plane.normal, ent->s.pos.trDelta);

	//FIXME: customized or material-based impact/bounce sounds
#ifdef SP_GAME
	if (ent->s.eFlags & EF_BOUNCE_HALF)
	{
#else
	if (ent->flags & FL_BOUNCE_HALF)
	{
#endif
		VectorScale(ent->s.pos.trDelta, 0.5, ent->s.pos.trDelta);

		// check for stop
		if ((trace->plane.normal[2] > 0.7 && SHR_CVAR(g_gravity).value > 0 || trace->plane.normal[2] < -0.7 && SHR_CVAR(g_gravity).value <
			0) && (ent->s.pos.trDelta[2] < 40 && SHR_CVAR(g_gravity).value > 0 || ent->s.pos.trDelta[2] > -40 && SHR_CVAR(g_gravity).value
				< 0)) //this can happen even on very slightly sloped walls, so changed it from > 0 to > 0.7
		{
			//G_SetOrigin( ent, trace->endpos );
			//ent->nextthink = level.time + 500;
			ent->s.apos.trType = TR_STATIONARY;
			VectorCopy(ent->SHR_currentAngles, ent->s.apos.trBase);
			VectorCopy(trace->endpos, ent->SHR_currentOrigin);
			VectorCopy(trace->endpos, ent->s.pos.trBase);
			ent->s.pos.trTime = level.time;
			return;
		}
	}

	// NEW--It would seem that we want to set our trBase to the trace endpos
	//	and set the trTime to the actual time of impact....
	//	FIXME: Should we still consider adding the normal though??
	VectorCopy(trace->endpos, ent->SHR_currentOrigin);
	ent->s.pos.trTime = hit_time;

	VectorCopy(ent->SHR_currentOrigin, ent->s.pos.trBase);
	VectorCopy(trace->plane.normal, ent->pos1); //???
}

#ifdef SP_GAME
/*
================
G_RunObject
================
*/
extern void DoImpact(gentity_t* self, gentity_t* other, qboolean damageSelf, const trace_t* trace);

void G_RunObject(gentity_t* ent)
{
	vec3_t origin = {}, old_org = {};
	trace_t tr;
#else
/*
================
G_RunObject

  TODO:  When transition to 0 grav, push away from surface you were resting on
  TODO:  When free-floating in air, apply some friction to your trDelta (based on mass?)
================
*/
extern void DoImpact(gentity_t* self, gentity_t* other, qboolean damageSelf);
extern void pitch_roll_for_slope(gentity_t* forwhom, vec3_t pass_slope);

void G_RunObject(gentity_t* ent)
{
	vec3_t origin = { 0 }, oldOrg = { 0 };
	trace_t tr = { 0 };
#endif

	//FIXME: floaters need to stop floating up after a while, even if gravity stays negative?
	if (ent->s.pos.trType == TR_STATIONARY) //g_gravity->value <= 0 &&
	{
		ent->s.pos.trType = TR_GRAVITY;
		VectorCopy(ent->SHR_currentOrigin, ent->s.pos.trBase);
		ent->s.pos.trTime = level.previousTime; //?necc?
		if (!SHR_CVAR(g_gravity).value)
		{
			ent->s.pos.trDelta[2] += 100;
		}
	}

	ent->nextthink = level.time + FRAMETIME;

#ifdef SP_GAME
	VectorCopy(ent->currentOrigin, old_org);
	// get current position
	EvaluateTrajectory(&ent->s.pos, level.time, origin);
	//Get current angles?
	EvaluateTrajectory(&ent->s.apos, level.time, ent->currentAngles);
#else
	VectorCopy(ent->r.currentOrigin, oldOrg);
	// get current position
	BG_EvaluateTrajectory(&ent->s.pos, level.time, origin);
	//Get current angles?
	BG_EvaluateTrajectory(&ent->s.apos, level.time, ent->r.currentAngles);
#endif

	if (VectorCompare(ent->SHR_currentOrigin, origin))
	{
		//error - didn't move at all!
		return;
	}
	// trace a line from the previous position to the current position,
	// ignoring interactions with the missile owner
#ifdef SP_GAME
	gi.trace(&tr, ent->currentOrigin, ent->mins, ent->maxs, origin,
		ent->owner ? ent->owner->s.number : ent->s.number, ent->clipmask, static_cast<EG2_Collision>(0), 0);
#else
	trap->Trace(&tr, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, origin,
		ent->parent ? ent->parent->s.number : ent->s.number, ent->clipmask, qfalse, 0, 0);
#endif

	if (!tr.startsolid && !tr.allsolid && tr.fraction)
	{
		VectorCopy(tr.endpos, ent->SHR_currentOrigin);
		SHR_LinkEntity(ent);
	}
	else
		//if ( tr.startsolid )
	{
		tr.fraction = 0;
	}

#ifdef SP_GAME
	g_mover_touch_push_triggers(ent, old_org);
#else
	g_mover_touch_push_triggers(ent, oldOrg);
#endif

	if (tr.fraction == 1)
	{
		if (SHR_CVAR(g_gravity).value <= 0)
		{
			if (ent->s.apos.trType == TR_STATIONARY)
			{
				VectorCopy(ent->SHR_currentAngles, ent->s.apos.trBase);
				ent->s.apos.trType = TR_LINEAR;
#ifdef SP_GAME
				ent->s.apos.trDelta[1] = Q_flrand(-300, 300);
				ent->s.apos.trDelta[0] = Q_flrand(-10, 10);
				ent->s.apos.trDelta[2] = Q_flrand(-10, 10);
#else
				ent->s.apos.trDelta[1] = flrand(-300, 300);
				ent->s.apos.trDelta[0] = flrand(-10, 10);
				ent->s.apos.trDelta[2] = flrand(-10, 10);
#endif
				ent->s.apos.trTime = level.time;
			}
		}
		//friction in zero-G
		if (!SHR_CVAR(g_gravity).value)
		{
#ifdef SP_GAME
			constexpr float friction = 0.975f;
#else
			float friction = 0.975f;
			//friction -= ent->mass/1000.0f;
			if (friction < 0.1)
			{
				friction = 0.1f;
			}
#endif
			VectorScale(ent->s.pos.trDelta, friction, ent->s.pos.trDelta);
			VectorCopy(ent->SHR_currentOrigin, ent->s.pos.trBase);
			ent->s.pos.trTime = level.time;
		}
		return;
	}

	//hit something

	//Do impact damage
	gentity_t* traceEnt = &g_entities[tr.entityNum];
	if (tr.fraction || traceEnt && traceEnt->takedamage)
	{
#ifdef SP_GAME
		if (!VectorCompare(ent->currentOrigin, old_org))
		{
			//moved and impacted
			if (traceEnt && traceEnt->takedamage)
			{
				//hurt someone
				vec3_t fx_dir = {};
				VectorNormalize2(ent->s.pos.trDelta, fx_dir);
				VectorScale(fx_dir, -1, fx_dir);
				G_PlayEffect(G_EffectIndex("melee/kick_impact"), tr.endpos, fx_dir);
				//G_Sound( ent, G_SoundIndex( va( "sound/weapons/melee/punch%d", Q_irand( 1, 4 ) ) ) );
			}
			else
			{
				G_PlayEffect(G_EffectIndex("melee/kick_impact_silent"), tr.endpos, tr.plane.normal);
			}
			if (ent->mass > 100)
			{
				G_Sound(ent, G_SoundIndex("sound/movers/objects/objectHitHeavy.wav"));
			}
			else
			{
				G_Sound(ent, G_SoundIndex("sound/movers/objects/objectHit.wav"));
			}
		}
		DoImpact(ent, traceEnt, static_cast<qboolean>(!(tr.surfaceFlags & SURF_NODAMAGE)), &tr);
#else
		if (!VectorCompare(ent->r.currentOrigin, oldOrg))
		{
			//moved and impacted
			if (traceEnt && traceEnt->takedamage)
			{
				//hurt someone
				G_Sound(ent, CHAN_ITEM, G_SoundIndex("sound/movers/objects/objectHurt.wav"));
			}
			G_Sound(ent, CHAN_ITEM, G_SoundIndex("sound/movers/objects/objectHit.wav"));
		}

		DoImpact(ent, traceEnt, !(tr.surfaceFlags & SURF_NODAMAGE));
#endif
	}

	if (!ent || ent->takedamage && ent->health <= 0)
	{
#ifdef SP_GAME
		//been destroyed by impact
		//chunks?
		G_Sound(ent, G_SoundIndex("sound/movers/objects/objectBreak.wav"));
#else
		//been destroyed by impact
		G_Sound(ent, CHAN_ITEM, G_SoundIndex("sound/movers/objects/objectBreak.wav"));
#endif
		return;
	}

	//do impact physics
	if (ent->s.pos.trType == TR_GRAVITY) //tr.fraction < 1.0 &&
	{
		//FIXME: only do this if no trDelta
		if (SHR_CVAR(g_gravity).value <= 0 || tr.plane.normal[2] < 0.7)
		{
#ifdef SP_GAME
			if (ent->s.eFlags & (EF_BOUNCE | EF_BOUNCE_HALF))
			{
#else
			if (ent->flags & (FL_BOUNCE | FL_BOUNCE_HALF))
			{
#endif
				if (tr.fraction <= 0.0f)
				{
					VectorCopy(tr.endpos, ent->SHR_currentOrigin);
					VectorCopy(tr.endpos, ent->s.pos.trBase);
					VectorClear(ent->s.pos.trDelta);
					ent->s.pos.trTime = level.time;
				}
				else
				{
					G_BounceObject(ent, &tr);
				}
			}
			else
			{
				//slide down?
				//FIXME: slide off the slope
			}
		}
		else
		{
			ent->s.apos.trType = TR_STATIONARY;
			pitch_roll_for_slope(ent, tr.plane.normal);
			//ent->currentAngles[0] = 0;//FIXME: match to slope
			//ent->currentAngles[2] = 0;//FIXME: match to slope
			VectorCopy(ent->SHR_currentAngles, ent->s.apos.trBase);
			//okay, we hit the floor, might as well stop or prediction will
			//make us go through the floor!
			//FIXME: this means we can't fall if something is pulled out from under us...
			G_StopObjectMoving(ent);
		}
	}
#ifdef SP_GAME
	else
	{
#else
	else if (ent->s.weapon != WP_SABER)
	{
#endif
		ent->s.apos.trType = TR_STATIONARY;
		pitch_roll_for_slope(ent, tr.plane.normal);
		//ent->currentAngles[0] = 0;//FIXME: match to slope
		//ent->currentAngles[2] = 0;//FIXME: match to slope
		VectorCopy(ent->SHR_currentAngles, ent->s.apos.trBase);
	}

#ifdef SP_GAME
	//call touch func
	GEntity_TouchFunc(ent, &g_entities[tr.entityNum], &tr);
#else
	//call touch func (as SP's GEntity_TouchFunc: an object may have none)
	if (ent->touch)
	{
		ent->touch(ent, &g_entities[tr.entityNum], &tr);
	}
#endif
}

void G_StopObjectMoving(gentity_t* object)
{
	object->s.pos.trType = TR_STATIONARY;
	VectorCopy(object->SHR_currentOrigin, object->s.origin);
	VectorCopy(object->SHR_currentOrigin, object->s.pos.trBase);
	VectorClear(object->s.pos.trDelta);
}

void G_StartObjectMoving(gentity_t* object, vec3_t dir, const float speed, const trType_t tr_type)
{
	VectorNormalize(dir);

	//object->s.eType = ET_GENERAL;
	object->s.pos.trType = tr_type;
	VectorCopy(object->SHR_currentOrigin, object->s.pos.trBase);
	VectorScale(dir, speed, object->s.pos.trDelta);
	object->s.pos.trTime = level.time;

	//FIXME: make these objects go through G_RunObject automatically, like missiles do
#ifdef SP_GAME
	if (object->e_ThinkFunc == thinkF_NULL)
	{
		object->nextthink = level.time + FRAMETIME;
		object->e_ThinkFunc = thinkF_G_RunObject;
	}
	else
	{
		//You're responsible for calling RunObject
	}
}

gentity_t* G_CreateObject(gentity_t* owner, vec3_t origin, vec3_t angles, const int modelIndex, const int frame,
	const trType_t tr_type,
	const int effect_id = 0)
{
	gentity_t* object = G_Spawn();

	if (object == nullptr)
	{
		return nullptr;
	}

	object->classname = "object"; //?
	object->nextthink = level.time + FRAMETIME;
	object->e_ThinkFunc = thinkF_G_RunObject;
	object->s.eType = ET_GENERAL;
	object->s.eFlags |= EF_AUTO_SIZE; //CG_Ents will create the mins & max itself based on model bounds
	object->s.modelindex = modelIndex;
	//FIXME: allow to set a targetname/script_targetname and animation info?
	object->s.frame = object->startFrame = object->endFrame = frame;
	object->owner = owner;
	object->clipmask = MASK_SOLID; //?
	//object->e_TouchFunc = touchF_charge_stick;

	// The effect to play.
	object->count = effect_id;

	//Give it SOME size for now
	VectorSet(object->mins, -4, -4, -4);
	VectorSet(object->maxs, 4, 4, 4);

	//Origin
	G_SetOrigin(object, origin);
	object->s.pos.trType = tr_type;
	VectorCopy(origin, object->s.pos.trBase);
	//Velocity
	VectorClear(object->s.pos.trDelta);
	object->s.pos.trTime = level.time;
	//VectorScale( dir, 300, object->s.pos.trDelta );
	//object->s.pos.trTime = level.time;

	//Angles
	VectorCopy(angles, object->s.angles);
	VectorCopy(object->s.angles, object->s.apos.trBase);
	//Angular Velocity
	VectorClear(object->s.apos.trDelta);
	object->s.apos.trTime = level.time;
	//VectorSet( object->s.apos.trDelta, 300, 0, 0 );
	//object->s.apos.trTime = level.time;

	gi.linkentity(object);

	return object;
}
#else
	if (object->think == NULL)
	{
		object->nextthink = level.time + FRAMETIME;
		object->think = G_RunObject;
	}
	else
	{
		//You're responsible for calling RunObject
	}
}
#endif
