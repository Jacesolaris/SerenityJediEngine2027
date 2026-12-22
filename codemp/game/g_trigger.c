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

#include "g_local.h"
#include "bg_saga.h"
#include "g_pazaak.h"

int gTrigFallSound;

void init_trigger(gentity_t* self)
{
	if (!VectorCompare(self->s.angles, vec3_origin))
	{
		G_SetMovedir(self->s.angles, self->movedir);
	}

	if (self->model)
	{
		trap->SetBrushModel((sharedEntity_t*)self, self->model);
	}

	self->r.contents = CONTENTS_TRIGGER; // replaces the -1 from trap->SetBrushModel
	self->r.svFlags = SVF_NOCLIENT;

	if (self->spawnflags & 128)
	{
		self->flags |= FL_INACTIVE;
	}
}

// the wait time has passed, so set back up for another activation
void multi_wait(gentity_t* ent)
{
	ent->nextthink = 0;
}

void trigger_cleared_fire(gentity_t* self);

// the trigger was just activated
// ent->activator should be set to the activator so it can be held through a delay
// so wait for the delay time before firing
void multi_trigger_run(gentity_t* ent)
{
	ent->think = 0;

	G_Pazaak_TriggerRan(ent); // (missions: a bar table asks "pazaak / shop", g_pazaak.c)
	G_ActivateBehavior(ent, BSET_USE);

	if (ent->soundSet && ent->soundSet[0])
	{
		trap->SetConfigstring(CS_GLOBAL_AMBIENT_SET, ent->soundSet);
	}

	if (ent->genericValue4)
	{
		//we want to activate target3 for team1 or target4 for team2
		if (ent->genericValue4 == SIEGETEAM_TEAM1 &&
			ent->target3 && ent->target3[0])
		{
			G_UseTargets2(ent, ent->activator, ent->target3);
		}
		else if (ent->genericValue4 == SIEGETEAM_TEAM2 &&
			ent->target4 && ent->target4[0])
		{
			G_UseTargets2(ent, ent->activator, ent->target4);
		}

		ent->genericValue4 = 0;
	}

	G_UseTargets(ent, ent->activator);
	if (ent->noise_index)
	{
		G_Sound(ent->activator, CHAN_AUTO, ent->noise_index);
	}

	if (ent->target2 && ent->target2[0] && ent->wait >= 0)
	{
		ent->think = trigger_cleared_fire;
		ent->nextthink = level.time + ent->speed;
	}
	else if (ent->wait > 0)
	{
		if (ent->painDebounceTime != level.time)
		{
			//first ent to touch it this frame
			//ent->e_ThinkFunc = thinkF_multi_wait;
			ent->nextthink = level.time + (ent->wait + ent->random * Q_flrand(-1.0f, 1.0f)) * 1000;
			ent->painDebounceTime = level.time;
		}
	}
	else if (ent->wait < 0)
	{
		// we can't just remove (self) here, because this is a touch function
		// called while looping through area links...
		ent->r.contents &= ~CONTENTS_TRIGGER; //so the EntityContact trace doesn't have to be done against me
		ent->think = 0;
		ent->use = 0;
	}
	if (ent->activator && ent->activator->client)
	{
		// mark the trigger as being touched by the player
		ent->aimDebounceTime = level.time;
	}
}

//determine if the class given is listed in the string using the | formatting
qboolean G_NameInTriggerClassList(const char* list, const char* str)
{
	char cmp[MAX_STRING_CHARS] = { 0 };
	int i = 0;

	while (list[i])
	{
		int j = 0;
		while (list[i] && list[i] != '|')
		{
			cmp[j] = list[i];
			i++;
			j++;
		}
		cmp[j] = 0;

		if (!Q_stricmp(str, cmp))
		{
			//found it
			return qtrue;
		}
		if (list[i] != '|')
		{
			//reached the end and never found it
			return qfalse;
		}
		i++;
	}

	return qfalse;
}

extern qboolean gSiegeRoundBegun;
void SiegeItemRemoveOwner(gentity_t* ent, gentity_t* carrier);

static void multi_trigger(gentity_t* ent, gentity_t* activator)
{
	qboolean halt_trigger = qfalse;

	if (ent->think == multi_trigger_run)
	{
		// already triggered, just waiting to run
		return;
	}

	if (G_SiegeMissionRules() && // SJE (2026-10-16): also siege missions in Team FFA
		!gSiegeRoundBegun)
	{
		// nothing can be used til the round starts
		return;
	}

	if (G_SiegeMissionRules() && // SJE (2026-10-16): team locks also in siege missions in Team FFA
		activator && activator->client &&
		ent->alliedTeam &&
		activator->client->sess.sessionTeam != ent->alliedTeam)
	{
		// this team can't activate this trigger
		return;
	}

	if (level.gametype == GT_SIEGE &&
		ent->idealclass && ent->idealclass[0])
	{
		// only certain classes can activate it
		if (!activator ||
			!activator->client ||
			activator->client->siegeClass < 0)
		{
			// no class
			return;
		}

		if (!G_NameInTriggerClassList(bgSiegeClasses[activator->client->siegeClass].name, ent->idealclass))
		{
			// wasn't in the list
			return;
		}
	}

	if (G_SiegeMissionRules() && ent->genericValue1) // SJE (2026-10-16): siege item goals also in Team FFA missions
	{
		halt_trigger = qtrue;

		if (activator && activator->client &&
			activator->client->holdingObjectiveItem &&
			ent->targetname && ent->targetname[0])
		{
			gentity_t* obj_item = &g_entities[activator->client->holdingObjectiveItem];

			if (obj_item && obj_item->inuse)
			{
				if (obj_item->goaltarget && obj_item->goaltarget[0] &&
					!Q_stricmp(ent->targetname, obj_item->goaltarget))
				{
					if (obj_item->genericValue7 != activator->client->sess.sessionTeam)
					{
						// The carrier of the item is not on the team which disallows objective scoring for it
						if (obj_item->target3 && obj_item->target3[0])
						{
							// if it has a target3, fire it off instead of using the trigger
							G_UseTargets2(obj_item, obj_item, obj_item->target3);

							// fire off the trigger target too if we have one
							if (ent->targetname && ent->targetname[0])
							{
								halt_trigger = qfalse;
							}
						}
						else
						{
							halt_trigger = qfalse;
						}

						// now that the item has been delivered, it can go away
						SiegeItemRemoveOwner(obj_item, activator);
						obj_item->nextthink = 0;
						obj_item->neverFree = qfalse;
						G_FreeEntity(obj_item);
					}
				}
			}
		}
	}
	else if (ent->genericValue1)
	{
		// never activate in non-siege gametype
		return;
	}

	if (ent->genericValue2)
	{
		// has "teambalance" property
		int i = 0;
		int team1_cl_num = 0;
		int team2_cl_num = 0;
		const int owning_team = ent->genericValue3;
		int new_owning_team = 0;

		// static: too big for the stack, and BG_Alloc is never freed: asked for on every call, this ran the pool dry
		static int entity_list[MAX_GENTITIES];

		if (!G_SiegeMissionRules()) // SJE (2026-10-16): also siege missions in Team FFA
		{
			return;
		}

		// SAFETY: activator must be valid (fixes C6011)
		if (!activator ||
			!activator->client ||
			(activator->client->sess.sessionTeam != SIEGETEAM_TEAM1 &&
				activator->client->sess.sessionTeam != SIEGETEAM_TEAM2))
		{
			// activator must be a valid client to begin with
			return;
		}

		// Count up the number of clients standing within the bounds of the trigger and the number of them on each team
		const int num_ents = trap->EntitiesInBox(ent->r.absmin, ent->r.absmax, entity_list, MAX_GENTITIES);
		while (i < num_ents)
		{
			if (entity_list[i] < MAX_CLIENTS)
			{
				// only care about clients
				const gentity_t* cl = &g_entities[entity_list[i]];

				// the client is valid
				if (cl->inuse && cl->client &&
					(cl->client->sess.sessionTeam == SIEGETEAM_TEAM1 ||
						cl->client->sess.sessionTeam == SIEGETEAM_TEAM2) &&
					cl->health > 0 &&
					!(cl->client->ps.eFlags & EF_DEAD))
				{
					// see which team he's on
					if (cl->client->sess.sessionTeam == SIEGETEAM_TEAM1)
					{
						team1_cl_num++;
					}
					else
					{
						team2_cl_num++;
					}
				}
			}
			i++;
		}

		if (!team1_cl_num && !team2_cl_num)
		{
			// no one in the box? how did we get activated? oh well
			return;
		}

		if (team1_cl_num == team2_cl_num)
		{
			// equal numbers: ownership remains the same
			return;
		}

		// decide who owns it now
		if (team1_cl_num > team2_cl_num)
		{
			new_owning_team = SIEGETEAM_TEAM1;
		}
		else
		{
			new_owning_team = SIEGETEAM_TEAM2;
		}

		if (owning_team == new_owning_team)
		{
			// same owner as before, nothing to do
			return;
		}

		// set the new owner and mark for team-specific target activation
		ent->genericValue3 = new_owning_team;
		ent->genericValue4 = new_owning_team;
	}

	if (halt_trigger)
	{
		// objective trigger and activator is not carrying a matching objective item
		return;
	}

	if (ent->nextthink > level.time)
	{
		if (ent->spawnflags & 2048) // MULTIPLE - allow multiple entities to touch this trigger in a single frame
		{
			if (ent->painDebounceTime && ent->painDebounceTime != level.time)
			{
				// still allow subsequent ents to fire this trigger in the current frame
				return; // can't retrigger until the wait is over
			}
		}
		else
		{
			return;
		}
	}

	// if the player has already activated this trigger this frame
	if (activator && activator->s.number < MAX_CLIENTS && ent->aimDebounceTime == level.time)
	{
		return;
	}

	if (ent->flags & FL_INACTIVE)
	{
		// not active at this time
		return;
	}

	ent->activator = activator;

	if (ent->delay && ent->painDebounceTime < level.time + ent->delay)
	{
		// delay before firing trigger
		ent->think = multi_trigger_run;
		ent->nextthink = level.time + ent->delay;
		ent->painDebounceTime = level.time;
	}
	else
	{
		multi_trigger_run(ent);
	}
}

void Use_Multi(gentity_t* ent, gentity_t* other, gentity_t* activator)
{
	multi_trigger(ent, activator);
}

qboolean G_PointInBounds(vec3_t point, vec3_t mins, vec3_t maxs);

extern int Pilot_ActivePilotCount(void); // AI_Vehicle.c

void Touch_Multi(gentity_t* self, gentity_t* other, trace_t* trace)
{
	if (!other->client)
	{
		return;
	}

	if (self->flags & FL_INACTIVE)
	{
		//set by target_deactivate
		return;
	}

	if (self->alliedTeam)
	{
		if (other->client->sess.sessionTeam != self->alliedTeam)
		{
			return;
		}
	}

	// moved to just above multi_trigger because up here it just checks if the trigger is not being touched
	// we want it to check any conditions set on the trigger, if one of those isn't met, the trigger is considered to be "cleared"
	//	if ( self->e_ThinkFunc == thinkF_trigger_cleared_fire )
	//	{//We're waiting to fire our target2 first
	//		self->nextthink = level.time + self->speed;
	//		return;
	//	}

	if (self->spawnflags & 1)
	{
		if (other->s.eType == ET_NPC)
		{
			return;
		}
	}
	else
	{
		if (self->spawnflags & 16)
		{
			//NPCONLY
			if (other->NPC == NULL)
			{
				return;
			}
		}

		if (self->NPC_targetname && self->NPC_targetname[0])
		{
			if (other->script_targetname && other->script_targetname[0])
			{
				if (Q_stricmp(self->NPC_targetname, other->script_targetname) != 0)
				{
					//not the right guy to fire me off
					return;
				}
			}
			else
			{
				return;
			}
		}
	}

	if (self->spawnflags & 2)
	{
		//FACING
		vec3_t forward = { 0 };

		if (other->client)
		{
			AngleVectors(other->client->ps.viewangles, forward, NULL, NULL);
		}
		else
		{
			AngleVectors(other->r.currentAngles, forward, NULL, NULL);
		}

		if (DotProduct(self->movedir, forward) < 0.5)
		{
			//Not Within 45 degrees
			return;
		}
	}

	if (self->spawnflags & 4)
	{
		//USE_BUTTON
		if (!(other->client->pers.cmd.buttons & BUTTON_USE))
		{
			//not pressing use button
			return;
		}

		if (other->client->ps.weaponTime > 0 && other->client->ps.torsoAnim != BOTH_BUTTON_HOLD && other->client->ps.torsoAnim != BOTH_CONSOLE1 ||
			other->health < 1 ||
			other->client->ps.pm_flags & PMF_FOLLOW ||
			other->client->sess.sessionTeam == TEAM_SPECTATOR ||
			other->client->ps.forceHandExtend != HANDEXTEND_NONE)
		{
			//player has to be free of other things to use.
			return;
		}

		if (self->genericValue7)
		{
			//we have to be holding the use key in this trigger for x milliseconds before firing
			if (level.gametype == GT_SIEGE &&
				self->idealclass && self->idealclass[0])
			{
				//only certain classes can activate it
				if (!other ||
					!other->client ||
					other->client->siegeClass < 0)
				{
					//no class
					return;
				}

				if (!G_NameInTriggerClassList(bgSiegeClasses[other->client->siegeClass].name, self->idealclass))
				{
					//wasn't in the list
					return;
				}
			}

			if (!G_PointInBounds(other->client->ps.origin, self->r.absmin, self->r.absmax))
			{
				return; //dont press it
			}

			if (other->client->isHacking != self->s.number && other->s.number < MAX_CLIENTS)
			{//start the hack
				if (other->client->ps.saberHolstered == 1 && other->client->saber[1].model[0])
				{//turn off second saber
					G_Sound(other, CHAN_WEAPON, other->client->saber[1].soundOff);
				}
				else if (other->client->ps.saberHolstered == 0)
				{//turn off first
					G_Sound(other, CHAN_WEAPON, other->client->saber[0].soundOff);
				}
				other->client->ps.saberHolstered = 2;  // turn saber off if its on we need hands for console

				other->client->isHacking = self->s.number;
				VectorCopy(other->client->ps.viewangles, other->client->hackingAngles);

				other->client->ps.hackingTime = level.time + self->genericValue7;
				other->client->ps.hackingBaseTime = self->genericValue7;

				if (other->client->ps.hackingBaseTime > 60000)
				{//don't allow a bit overflow
					other->client->ps.hackingTime = level.time + 60000;
					other->client->ps.hackingBaseTime = 60000;
				}
				return; //dont press it
			}
			if (other->client->ps.hackingTime < level.time)
			{//finished with the hack, reset the hacking values and let it fall through
				other->client->isHacking = 0; //can't hack a client
				other->client->ps.hackingTime = 0;
			}
			else
			{//hack in progress
				if (other->client->ps.torsoAnim != BOTH_CONSOLE1)
				{
					G_SetAnim(other, NULL, SETANIM_TORSO, BOTH_CONSOLE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
				}
				else
				{
					other->client->ps.torsoTimer = 500;
				}
				other->client->ps.weaponTime = other->client->ps.torsoTimer;
				return; //dont press it
			}
		}
	}

	if (self->spawnflags & 8)
	{
		//FIRE_BUTTON
		if (!(other->client->pers.cmd.buttons & BUTTON_ATTACK) &&
			!(other->client->pers.cmd.buttons & BUTTON_ALT_ATTACK))
		{
			//not pressing fire button or altfire button
			return;
		}
	}

	if (self->radius)
	{
		vec3_t eye_spot = { 0 };

		//Only works if your head is in it, but we allow leaning out
		//NOTE: We don't use CalcEntitySpot SPOT_HEAD because we don't want this
		//to be reliant on the physical model the player uses.
		VectorCopy(other->client->ps.origin, eye_spot);
		eye_spot[2] += other->client->ps.viewheight;

		if (G_PointInBounds(eye_spot, self->r.absmin, self->r.absmax))
		{
			if (!(other->client->pers.cmd.buttons & BUTTON_ATTACK) &&
				!(other->client->pers.cmd.buttons & BUTTON_ALT_ATTACK))
			{
				//not attacking, so hiding bonus
				//should really have sound events clear the hiddenDist
				other->client->hiddenDist = self->radius;
				//movedir HAS to be normalized!
				if (VectorLength(self->movedir))
				{
					//They can only be hidden from enemies looking in this direction
					VectorCopy(self->movedir, other->client->hiddenDir);
				}
				else
				{
					VectorClear(other->client->hiddenDir);
				}
			}
		}
	}

	if (self->spawnflags & 4)
	{
		//USE_BUTTON
		if (other->client->ps.torsoAnim != BOTH_BUTTON_HOLD &&
			other->client->ps.torsoAnim != BOTH_CONSOLE1)
		{
			G_SetAnim(other, NULL, SETANIM_TORSO, BOTH_BUTTON_HOLD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
		}
		else
		{
			other->client->ps.torsoTimer = 500;
		}
		other->client->ps.weaponTime = other->client->ps.torsoTimer;
	}

	if (self->think == trigger_cleared_fire)
	{
		//We're waiting to fire our target2 first
		self->nextthink = level.time + self->speed;
		return;
	}

	if (self->spawnflags & 32 && Pilot_ActivePilotCount() >= self->genericValue8)
	{
		// LIMITED_PILOT (SP): no more than max_pilots swoop pilots riding (AI_Vehicle.c)
		return;
	}

	multi_trigger(self, other);
}

void trigger_cleared_fire(gentity_t* self)
{
	G_UseTargets2(self, self->activator, self->target2);
	self->think = 0;
	// should start the wait timer now, because the trigger's just been cleared, so we must "wait" from this point
	if (self->wait > 0)
	{
		self->nextthink = level.time + (self->wait + self->random * Q_flrand(-1.0f, 1.0f)) * 1000;
	}
}

qboolean G_TriggerActive(const gentity_t* self)
{
	if (self->flags & FL_INACTIVE)
	{
		//set by target_deactivate
		return qfalse;
	}

	if (self->spawnflags & 1)
	{
		//player only
		return qfalse;
	}
	return qtrue;
}

/*QUAKED trigger_multiple (.1 .5 .1) ? CLIENTONLY FACING USE_BUTTON FIRE_BUTTON NPCONLY LIMITED_PILOT x INACTIVE MULTIPLE
CLIENTONLY - only a player can trigger this by touch
FACING - Won't fire unless triggering ent's view angles are within 45 degrees of trigger's angles (in addition to any other conditions)
USE_BUTTON - Won't fire unless player is in it and pressing use button (in addition to any other conditions)
FIRE_BUTTON - Won't fire unless player/NPC is in it and pressing fire button (in addition to any other conditions)
NPCONLY - only non-player NPCs can trigger this by touch
INACTIVE - Start off, has to be activated to be touchable/usable
MULTIPLE - multiple entities can touch this trigger in a single frame *and* if needed, the trigger can have a wait of > 0

"wait"		Seconds between triggerings, 0 default, number < 0 means one time only.
"random"	wait variance, default is 0
"delay"		how many seconds to wait to fire targets after tripped
"hiderange" As long as NPC's head is in this trigger, NPCs out of this hiderange cannot see him.  If you set an angle on the trigger, they're only hidden from enemies looking in that direction.  the player's crouch viewheight is 36, his standing viewheight is 54.  So a trigger thast should hide you when crouched but not standing should be 48 tall.
"target2"	The trigger will fire this only when the trigger has been activated and subsequently 'cleared'( once any of the conditions on the trigger have not been satisfied).  This will not fire the "target" more than once until the "target2" is fired (trigger field is 'cleared')
"speed"		How many seconds to wait to fire the target2, default is 1
"noise"		Sound to play when the trigger fires (plays at activator's origin)
"NPC_targetname"  Only the NPC with this NPC_targetname fires this trigger

Variable sized repeatable trigger.  Must be targeted at one or more entities.
so, the basic time between firing is a random time between
(wait - random) and (wait + random)

"team" - If set, only this team can trip this trigger
	0 - any
	1 - red
	2 - blue

"soundSet"	Ambient sound set to play when this trigger is activated

usetime		-	If specified (in milliseconds) along with the USE_BUTTON flag, will
				require a client to hold the use key for x amount of ms before firing.

Applicable only during Siege gametype:
teamuser	-	if 1, team 2 can't use this. If 2, team 1 can't use this.
siegetrig	-	if non-0, can only be activated by players carrying a misc_siege_item
				which is associated with this trigger by the item's goaltarget value.
teambalance	-	if non-0, is "owned" by the last team that activated. Can only be activated
				by the other team if the number of players on the other team inside	the
				trigger outnumber the number of players on the owning team inside the
				trigger.
target3		-	fire when activated by team1
target4		-	fire when activated by team2

idealclass	-	Can only be used by this class/these classes. You can specify use by
				multiple classes with the use of |, e.g.:
				"Imperial Medic|Imperial Assassin|Imperial Demolitionist"
*/
void SP_trigger_multiple(gentity_t* ent)
{
	char* s = NULL;
	if (G_SpawnString("noise", "", &s))
	{
		if (s && s[0])
		{
			ent->noise_index = G_SoundIndex(s);
		}
		else
		{
			ent->noise_index = 0;
		}
	}

	G_SpawnInt("usetime", "0", &ent->genericValue7);

	//For siege gametype
	G_SpawnInt("siegetrig", "0", &ent->genericValue1);
	G_SpawnInt("teambalance", "0", &ent->genericValue2);

	G_SpawnInt("delay", "0", &ent->delay);
	G_SpawnInt("max_pilots", "2", &ent->genericValue8); // LIMITED_PILOT (SP)

	if (ent->wait > 0 && ent->random >= ent->wait)
	{
		ent->random = ent->wait - FRAMETIME;
		Com_Printf(S_COLOR_YELLOW"trigger_multiple has random >= wait\n");
	}

	ent->delay *= 1000; //1 = 1 msec, 1000 = 1 sec
	if (!ent->speed && ent->target2 && ent->target2[0])
	{
		ent->speed = 1000;
	}
	else
	{
		ent->speed *= 1000;
	}

	ent->touch = Touch_Multi;
	ent->use = Use_Multi;

	if (ent->team && ent->team[0])
	{
		ent->alliedTeam = atoi(ent->team);
		ent->team = NULL;
	}

	init_trigger(ent);
	trap->LinkEntity((sharedEntity_t*)ent);
}

/*QUAKED trigger_once (.5 1 .5) ? CLIENTONLY FACING USE_BUTTON FIRE_BUTTON x x x INACTIVE MULTIPLE
CLIENTONLY - only a player can trigger this by touch
FACING - Won't fire unless triggering ent's view angles are within 45 degrees of trigger's angles (in addition to any other conditions)
USE_BUTTON - Won't fire unless player is in it and pressing use button (in addition to any other conditions)
FIRE_BUTTON - Won't fire unless player/NPC is in it and pressing fire button (in addition to any other conditions)
INACTIVE - Start off, has to be activated to be touchable/usable
MULTIPLE - multiple entities can touch this trigger in a single frame *and* if needed, the trigger can have a wait of > 0

"random"	wait variance, default is 0
"delay"		how many seconds to wait to fire targets after tripped
Variable sized repeatable trigger.  Must be targeted at one or more entities.
so, the basic time between firing is a random time between
(wait - random) and (wait + random)
"noise"		Sound to play when the trigger fires (plays at activator's origin)
"NPC_targetname"  Only the NPC with this NPC_targetname fires this trigger

"team" - If set, only this team can trip this trigger
	0 - any
	1 - red
	2 - blue

"soundSet"	Ambient sound set to play when this trigger is activated

usetime		-	If specified (in milliseconds) along with the USE_BUTTON flag, will
				require a client to hold the use key for x amount of ms before firing.

Applicable only during Siege gametype:
teamuser - if 1, team 2 can't use this. If 2, team 1 can't use this.
siegetrig - if non-0, can only be activated by players carrying a misc_siege_item
			which is associated with this trigger by the item's goaltarget value.

idealclass	-	Can only be used by this class/these classes. You can specify use by
				multiple classes with the use of |, e.g.:
				"Imperial Medic|Imperial Assassin|Imperial Demolitionist"
*/
void SP_trigger_once(gentity_t* ent)
{
	char* s = NULL;
	if (G_SpawnString("noise", "", &s))
	{
		if (s && s[0])
		{
			ent->noise_index = G_SoundIndex(s);
		}
		else
		{
			ent->noise_index = 0;
		}
	}

	G_SpawnInt("usetime", "0", &ent->genericValue7);

	//For siege gametype
	G_SpawnInt("siegetrig", "0", &ent->genericValue1);

	G_SpawnInt("delay", "0", &ent->delay);

	ent->wait = -1;

	ent->touch = Touch_Multi;
	ent->use = Use_Multi;

	if (ent->team && ent->team[0])
	{
		ent->alliedTeam = atoi(ent->team);
		ent->team = NULL;
	}

	ent->delay *= 1000; //1 = 1 msec, 1000 = 1 sec

	init_trigger(ent);
	trap->LinkEntity((sharedEntity_t*)ent);
}

/*
======================================================================
trigger_lightningstrike -rww
======================================================================
*/
//lightning strike trigger lightning strike event
static void Do_Strike(gentity_t* ent)
{
	trace_t local_trace = { 0 };
	vec3_t strike_from = { 0 };
	vec3_t strike_point = { 0 };
	vec3_t fx_ang = { 0 };

	//maybe allow custom fx direction at some point?
	VectorSet(fx_ang, 90.0f, 0.0f, 0.0f);

	//choose a random point to strike within the bounds of the trigger
	strike_point[0] = flrand(ent->r.absmin[0], ent->r.absmax[0]);
	strike_point[1] = flrand(ent->r.absmin[1], ent->r.absmax[1]);

	//consider the bottom mins the ground level
	strike_point[2] = ent->r.absmin[2];

	//set the from point
	strike_from[0] = strike_point[0];
	strike_from[1] = strike_point[1];
	strike_from[2] = ent->r.absmax[2] - 4.0f;

	//now trace for damaging stuff, and do the effect
	trap->Trace(&local_trace, strike_from, NULL, NULL, strike_point, ent->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);
	VectorCopy(local_trace.endpos, strike_point);

	if (local_trace.startsolid || local_trace.allsolid)
	{
		//got a bad spot, think again next frame to try another strike
		ent->nextthink = level.time;
		return;
	}

	if (ent->radius)
	{
		//do a radius damage at the end pos
		g_radius_damage(strike_point, ent, ent->damage, ent->radius, ent, NULL, MOD_SUICIDE);
	}
	else
	{
		//only damage individuals
		gentity_t* trHit = &g_entities[local_trace.entityNum];

		if (trHit->inuse && trHit->takedamage)
		{
			//damage it then
			G_Damage(trHit, ent, ent, NULL, trHit->r.currentOrigin, ent->damage, 0, MOD_SUICIDE);
		}
	}

	G_PlayEffectID(ent->genericValue2, strike_from, fx_ang);
}

//lightning strike trigger think loop
static void Think_Strike(gentity_t* ent)
{
	if (ent->genericValue1)
	{
		//turned off currently
		return;
	}

	ent->nextthink = level.time + ent->wait + Q_irand(0, ent->random);
	Do_Strike(ent);
}

//lightning strike trigger use event function
static void Use_Strike(gentity_t* ent, gentity_t* other, gentity_t* activator)
{
	ent->genericValue1 = !ent->genericValue1;

	if (!ent->genericValue1)
	{
		//turn it back on
		ent->nextthink = level.time;
	}
}

/*QUAKED trigger_lightningstrike (.1 .5 .1) ? START_OFF
START_OFF - start trigger disabled

"lightningfx"	effect to use for lightning, MUST be specified
"wait"			Seconds between strikes, 1000 default
"random"		wait variance, default is 2000
"dmg"			damage on strike (default 50)
"radius"		if non-0, does a radius damage at the lightning strike
				impact point (using this value as the radius). otherwise
				will only do line trace damage. default 0.

use to toggle on and off
*/
void SP_trigger_lightningstrike(gentity_t* ent)
{
	char* s = NULL;

	ent->use = Use_Strike;
	ent->think = Think_Strike;
	ent->nextthink = level.time + 500;

	G_SpawnString("lightningfx", "", &s);
	if (!s || !s[0])
	{
		Com_Error(ERR_DROP, "trigger_lightningstrike with no lightningfx");
	}

	//get a configstring index for it
	ent->genericValue2 = G_EffectIndex(s);

	if (ent->spawnflags & 1)
	{
		//START_OFF
		ent->genericValue1 = 1;
	}

	if (!ent->wait)
	{
		//default 1000
		ent->wait = 1000;
	}
	if (!ent->random)
	{
		//default 2000
		ent->random = 2000;
	}
	if (!ent->damage)
	{
		//default 50
		ent->damage = 50;
	}

	init_trigger(ent);
	trap->LinkEntity((sharedEntity_t*)ent);
}

/*
==============================================================================

trigger_always

==============================================================================
*/

void trigger_always_think(gentity_t* ent)
{
	G_UseTargets(ent, ent);
	G_FreeEntity(ent);
}

/*QUAKED trigger_always (.5 .5 .5) (-8 -8 -8) (8 8 8)
This trigger will always fire.  It is activated by the world.
*/
void SP_trigger_always(gentity_t* ent)
{
	// we must have some delay to make sure our use targets are present

	// added a wait time so it will be possible to save it in entity file (before it gets removed)
	if (ent->spawnflags & 1024)
		ent->nextthink = level.time + ent->count;
	else
		ent->nextthink = level.time + 300;

	ent->think = trigger_always_think;
}

/*
==============================================================================

trigger_push

==============================================================================
*/
//trigger_push
#define PUSH_PLAYERONLY	1		// (an SP map's flag, honoured in Missions)
#define PUSH_LINEAR		4
#define PUSH_NPCONLY	8		// (an SP map's flag, honoured in Missions)
#define PUSH_RELATIVE	16
#define PUSH_CONVEYOR	32		// (an SP map's flag, honoured in Missions)
#define PUSH_MULTIPLE	2048
//target_push
#define PUSH_CONSTANT	2

void trigger_push_touch(gentity_t* self, gentity_t* other, trace_t* trace);

/*
The client predicts every push trigger it is sent as a jump pad (cg_predict.c: BG_TouchJumpPad, origin2 is the
velocity). That is right only for a plain throw that is switched on and meant for players. A trigger that pulls to a
point or pushes at a constant speed holds a place or a direction in origin2, a conveyor belt carries only who stands
on it, one for NPCs is not for the player and one that is switched off does nothing - those are the server's alone
and are not sent. (Sent, a conveyor belt threw the player with its target's coordinates as his speed, and the view
jumped in an updraft that was switched off.) Called at the spawn and whenever the trigger is switched.
*/
void trigger_push_net(gentity_t* self)
{
	const qboolean spMap = level.gametype == GT_SINGLE_PLAYER ? qtrue : qfalse;

	if (self->touch == trigger_push_touch && !(self->flags & FL_INACTIVE)
		&& !(self->spawnflags & (PUSH_LINEAR | PUSH_RELATIVE))
		&& !(spMap && self->spawnflags & (PUSH_NPCONLY | PUSH_CONVEYOR)))
	{
		self->r.svFlags &= ~SVF_NOCLIENT;
	}
	else
	{
		self->r.svFlags |= SVF_NOCLIENT;
	}
}

void trigger_push_touch(gentity_t* self, gentity_t* other, trace_t* trace)
{
	// (Missions play SP's maps: their push triggers have SP's flags and count their wait in seconds, as SP's g_trigger.cpp)
	static int pushedTime[MAX_CLIENTS], pushedBy[MAX_CLIENTS];
	const qboolean spMap = level.gametype == GT_SINGLE_PLAYER ? qtrue : qfalse;
	const qboolean isPlayer = other->client && other->s.number < MAX_CLIENTS ? qtrue : qfalse;

	if (self->flags & FL_INACTIVE)
	{
		//set by target_deactivate
		return;
	}

	if (spMap)
	{
		if (self->spawnflags & PUSH_PLAYERONLY)
		{
			if (!isPlayer)
			{
				return;
			}
		}
		else if (self->spawnflags & PUSH_NPCONLY && !other->NPC)
		{
			return;
		}
		if (self->spawnflags & PUSH_CONVEYOR
			&& (other->client ? other->client->ps.groundEntityNum : other->s.groundEntityNum) == ENTITYNUM_NONE)
		{
			// a conveyor belt carries only who stands on it
			return;
		}
	}

	if (!(self->spawnflags & (PUSH_LINEAR | PUSH_RELATIVE)))
	{
		//normal throw
		if (!other->client)
		{
			return;
		}
		if (other->client->ps.pm_type == PM_NORMAL || other->client->ps.pm_type == PM_JETPACK || other->client->ps.pm_type == PM_FLOAT)
		{
			other->client->triggerPushed = qtrue; // thrown by a trigger (SP: PMF_TRIGGER_PUSHED): this landing costs nothing
		}
		BG_TouchJumpPad(&other->client->ps, &self->s);
		return;
	}

	// pulled to a point (RELATIVE: origin2 is that point) or pushed at a constant speed (LINEAR: origin2 is the direction)
	if (spMap && isPlayer)
	{
		// each player waits for himself: SP has one player, with the trigger's own wait only the first of several
		// players on a conveyor belt would be carried
		const int n = other->s.number;
		if (self->wait > 0 && pushedBy[n] == self->s.number && level.time >= pushedTime[n]
			&& level.time < pushedTime[n] + self->wait)
		{
			return;
		}
	}
	else if (level.time < self->painDebounceTime + self->wait) // normal 'wait' check
	{
		if (self->spawnflags & PUSH_MULTIPLE) // MULTIPLE - allow multiple entities to touch this trigger in one frame
		{
			if (self->painDebounceTime && level.time > self->painDebounceTime)
				// if we haven't reached the next frame continue to let ents touch the trigger
			{
				return;
			}
		}
		else // only allowing one ent per frame to touch trigger
		{
			return;
		}
	}

	if (!other->client)
	{
		if (other->s.pos.trType != TR_STATIONARY && other->s.pos.trType != TR_LINEAR_STOP && other->s.pos.trType !=
			TR_NONLINEAR_STOP && VectorLengthSquared(other->s.pos.trDelta))
		{
			//already moving
			VectorCopy(other->r.currentOrigin, other->s.pos.trBase);
			VectorCopy(self->s.origin2, other->s.pos.trDelta);
			other->s.pos.trTime = level.time;
		}
		return;
	}

	if (other->client->ps.pm_type != PM_NORMAL
		&& other->client->ps.pm_type != PM_DEAD
		&& other->client->ps.pm_type != PM_FREEZE)
	{
		return;
	}

	if (self->spawnflags & PUSH_RELATIVE)
	{
		//relative, dir to it * speed
		vec3_t dir = { 0 };
		VectorSubtract(self->s.origin2, other->r.currentOrigin, dir);
		if (self->speed)
		{
			VectorNormalize(dir);
			VectorScale(dir, self->speed, dir);
		}
		VectorCopy(dir, other->client->ps.velocity);
	}
	else
	{
		//linear dir * speed
		VectorScale(self->s.origin2, self->speed, other->client->ps.velocity);
	}
	//so we don't take damage unless we land lower than we start here...
	other->client->triggerPushed = qtrue; // (SP: PMF_TRIGGER_PUSHED; g_missionSPFall)
	if (other->client->ps.velocity[2] > 100.0f)
	{
		// lifted off the ground (not a conveyor belt's carry): a throw for the pmove too
		other->client->ps.userInt1 |= USERINT1_TRIGGERPUSHED;
	}

	if (self->wait == -1)
	{
		self->touch = NULL;
		trigger_push_net(self);
	}
	else if (self->wait > 0)
	{
		if (spMap && isPlayer)
		{
			pushedTime[other->s.number] = level.time;
			pushedBy[other->s.number] = self->s.number;
		}
		else
		{
			self->painDebounceTime = level.time;
		}
	}
}

/*
=================
AimAtTarget

Calculate origin2 so the target apogee will be hit
=================
*/
void AimAtTarget(gentity_t* self)
{
	vec3_t origin = { 0 };

	VectorAdd(self->r.absmin, self->r.absmax, origin);
	VectorScale(origin, 0.5f, origin);

	const gentity_t* ent = G_PickTarget(self->target);
	if (!ent)
	{
		G_FreeEntity(self);
		return;
	}

	if (self->classname && !Q_stricmp("trigger_push", self->classname))
	{
		if (self->spawnflags & PUSH_RELATIVE)
		{
			//relative, not an arc or linear
			VectorCopy(ent->r.currentOrigin, self->s.origin2);
			return;
		}
		if (self->spawnflags & PUSH_LINEAR)
		{
			//linear, not an arc
			VectorSubtract(ent->r.currentOrigin, origin, self->s.origin2);
			VectorNormalize(self->s.origin2);
			return;
		}
	}

	if (self->classname && !Q_stricmp("target_push", self->classname))
	{
		if (self->spawnflags & PUSH_CONSTANT)
		{
			VectorSubtract(ent->s.origin, self->s.origin, self->s.origin2);
			VectorNormalize(self->s.origin2);
			VectorScale(self->s.origin2, self->speed, self->s.origin2);
			return;
		}
	}

	const float height = ent->s.origin[2] - origin[2];
	const float gravity = g_gravity.value;
	const float time = sqrt(height / (.5 * gravity));
	if (!time)
	{
		G_FreeEntity(self);
		return;
	}

	// set s.origin2 to the push velocity
	VectorSubtract(ent->s.origin, origin, self->s.origin2);
	self->s.origin2[2] = 0;
	const float dist = VectorNormalize(self->s.origin2);

	const float forward = dist / time;
	VectorScale(self->s.origin2, forward, self->s.origin2);

	self->s.origin2[2] = time * gravity;
}

/*QUAKED trigger_push (.5 .5 .5) ? x x LINEAR x RELATIVE x x INACTIVE MULTIPLE
Must point at a target_position, which will be the apex of the leap.
This will be client side predicted, unlike target_push

LINEAR - Instead of tossing the client at the target_position, it will push them towards it.  Must set a "speed" (see below)
RELATIVE - instead of pushing you in a direction that is always from the center of the trigger to the target_position, it pushes *you* toward the target position, relative to your current location (can use with "speed"... if don't set a speed, it will use the distance from you to the target_position)
INACTIVE - not active until targeted by a target_activate
MULTIPLE - multiple entities can touch this trigger in a single frame *and* if needed, the trigger can have a wait of > 0

wait - how long to wait between pushes: -1 = push only once
speed - when used with the LINEAR spawnflag, pushes the client toward the position at a constant speed (default is 1000)
*/
void SP_trigger_push(gentity_t* self)
{
	init_trigger(self);

	if (level.gametype == GT_SINGLE_PLAYER && self->wait > 0)
	{
		self->wait *= 1000; // (an SP map counts the wait in seconds, as SP's SP_trigger_push)
	}

	// make sure the client precaches this sound
	G_SoundIndex("sound/weapons/force/jump.wav");

	self->s.eType = ET_PUSH_TRIGGER;

	if (!(self->spawnflags & 2))
	{
		//start on
		self->touch = trigger_push_touch;
	}

	// unlike other triggers, this one is sent to the client - if it is a throw the client can predict
	trigger_push_net(self);

	if (self->spawnflags & 4)
	{
		//linear
		self->speed = 1000;
	}

	self->think = AimAtTarget;
	self->nextthink = level.time + FRAMETIME;
	trap->LinkEntity((sharedEntity_t*)self);
}

void Use_target_push(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	if (!activator->client)
	{
		return;
	}

	if (activator->client->ps.pm_type != PM_NORMAL && activator->client->ps.pm_type != PM_FLOAT)
	{
		return;
	}

	G_ActivateBehavior(self, BSET_USE);

	VectorCopy(self->s.origin2, activator->client->ps.velocity);
	activator->client->triggerPushed = qtrue; // thrown by a trigger (SP: PMF_TRIGGER_PUSHED): this landing costs nothing
	activator->client->ps.userInt1 |= USERINT1_TRIGGERPUSHED;

	// play fly sound every 1.5 seconds
	if (activator->fly_sound_debounce_time < level.time)
	{
		activator->fly_sound_debounce_time = level.time + 1500;
		if (self->noise_index)
		{
			G_Sound(activator, CHAN_AUTO, self->noise_index);
		}
	}
}

/*QUAKED target_push (.5 .5 .5) (-8 -8 -8) (8 8 8) bouncepad CONSTANT
CONSTANT will push activator in direction of 'target' at constant 'speed'

Pushes the activator in the direction.of angle, or towards a target apex.
"speed"		defaults to 1000
if "bouncepad", play bounce noise instead of none
*/
void SP_target_push(gentity_t* self)
{
	if (!self->speed)
	{
		self->speed = 1000;
	}
	G_SetMovedir(self->s.angles, self->s.origin2);
	VectorScale(self->s.origin2, self->speed, self->s.origin2);

	if (self->spawnflags & 1)
	{
		self->noise_index = G_SoundIndex("sound/weapons/force/jump.wav");
	}
	else
	{
		self->noise_index = 0;
	}
	if (self->target)
	{
		VectorCopy(self->s.origin, self->r.absmin);
		VectorCopy(self->s.origin, self->r.absmax);
		self->think = AimAtTarget;
		self->nextthink = level.time + FRAMETIME;
	}
	self->use = Use_target_push;
}

/*
=================
G_ClothWindZones

SJE cg_clothFans (mesh cloth wind, as SP): the map's pushers - trigger_push (jump pads, air streams, fans) and the
triggers that fire a target_push - as boxes of moving air, so they blow the capes and robes of the characters in them.
The game knows which pushers are on (the cgame sees only some of them, and not their state), so it lists them in
CS_CLOTH_ZONES: per zone the box (the trigger's, grown by G_FAN_GROW all round and by G_FAN_REACH along the push - the
air of a jump pad rises above it) and the push velocity (at most G_FAN_MAX), nine whole numbers. Each client works out
its stream from that with its own cg_clothFans (CG_ClothWindZones). Looked at every 200 ms; the configstring changes
only when a pusher does (switched on or off, used up, its aim worked out at the map's start). At most G_FAN_MAX_ZONES
(the configstring travels in the game state).
=================
*/
#define G_FAN_MAX			2000.0f	// a push faster than this counts as this fast
#define G_FAN_GROW			8.0f
#define G_FAN_REACH			96.0f
#define G_FAN_MAX_ZONES		64

// the velocity a trigger_push gives (trigger_push_touch; RELATIVE: as from the middle of the trigger)
static void G_TriggerPushVelocity(const gentity_t* ent, vec3_t push)
{
	if (ent->spawnflags & PUSH_RELATIVE)
	{
		// towards the target_position, whose point is in origin2 (with no speed: the distance as the speed)
		vec3_t mid;
		VectorAdd(ent->r.absmin, ent->r.absmax, mid);
		VectorScale(mid, 0.5f, mid);
		VectorSubtract(ent->s.origin2, mid, push);
		if (ent->speed)
		{
			VectorNormalize(push);
			VectorScale(push, ent->speed, push);
		}
	}
	else if (ent->spawnflags & PUSH_LINEAR)
	{
		VectorScale(ent->s.origin2, ent->speed, push);	// origin2 is the direction
	}
	else
	{
		VectorCopy(ent->s.origin2, push);	// a throw at the target's apex: origin2 is the velocity (AimAtTarget)
	}
}

// one zone onto the list (qfalse: no push)
static qboolean G_ClothFanZone(char* list, const size_t size, const vec3_t mins, const vec3_t maxs, const vec3_t pushIn)
{
	vec3_t push, dir;
	VectorCopy(pushIn, push);
	VectorCopy(pushIn, dir);
	const float speed = VectorNormalize(dir);
	if (speed < 1.0f)
	{
		return qfalse;
	}
	if (speed > G_FAN_MAX)
	{
		VectorScale(dir, G_FAN_MAX, push);
	}
	float zone[9] = { 0 };
	for (int k = 0; k < 3; k++)
	{
		zone[k] = mins[k] - G_FAN_GROW + (dir[k] < 0.0f ? G_FAN_REACH * dir[k] : 0.0f);
		zone[3 + k] = maxs[k] + G_FAN_GROW + (dir[k] > 0.0f ? G_FAN_REACH * dir[k] : 0.0f);
		zone[6 + k] = push[k];
	}
	Q_strcat(list, size, va("%s%.0f %.0f %.0f %.0f %.0f %.0f %.0f %.0f %.0f", list[0] ? " " : "", zone[0], zone[1], zone[2],
		zone[3], zone[4], zone[5], zone[6], zone[7], zone[8]));
	return qtrue;
}

void G_ClothWindZones(void)
{
	static int lastTime = -1;
	if (lastTime >= 0 && level.time >= lastTime && level.time - lastTime < 200)
	{
		return;
	}
	lastTime = level.time;

	static char list[G_FAN_MAX_ZONES * 72];
	list[0] = '\0';
	int n = 0;
	for (int i = MAX_CLIENTS; i < ENTITYNUM_WORLD && n < G_FAN_MAX_ZONES; i++)
	{
		const gentity_t* ent = &g_entities[i];
		if (!ent->inuse || !ent->classname)
		{
			continue;
		}
		// its aim (origin2) is worked out a moment after the map starts (AimAtTarget)
		const qboolean aimPending = ent->think == AimAtTarget && ent->nextthink > 0 ? qtrue : qfalse;
		if (!Q_stricmp(ent->classname, "trigger_push"))
		{
			if (ent->touch != trigger_push_touch || ent->flags & FL_INACTIVE || aimPending)
			{
				continue;	// off (start off, inactive, used up)
			}
			vec3_t push;
			G_TriggerPushVelocity(ent, push);
			if (G_ClothFanZone(list, sizeof list, ent->r.absmin, ent->r.absmax, push))
			{
				n++;
			}
		}
		else if (!Q_stricmp(ent->classname, "target_push") && ent->targetname && ent->use == Use_target_push && !aimPending)
		{
			// a target_push has no room of its own: the triggers that fire it are its zones
			for (int j = MAX_CLIENTS; j < ENTITYNUM_WORLD && n < G_FAN_MAX_ZONES; j++)
			{
				const gentity_t* t = &g_entities[j];
				if (!t->inuse || !t->classname || !t->target || !t->touch || t->flags & FL_INACTIVE
					|| Q_stricmpn(t->classname, "trigger_", 8) || !Q_stricmp(t->classname, "trigger_push")
					|| Q_stricmp(t->target, ent->targetname))
				{
					continue;
				}
				if (G_ClothFanZone(list, sizeof list, t->r.absmin, t->r.absmax, ent->s.origin2))
				{
					n++;
				}
			}
		}
	}
	char current[sizeof list];
	trap->GetConfigstring(CS_CLOTH_ZONES, current, sizeof current);
	if (strcmp(current, list))
	{
		trap->SetConfigstring(CS_CLOTH_ZONES, list);
	}
}

/*
==============================================================================

trigger_teleport

==============================================================================
*/

extern qboolean SpotWouldTelefrag2(const gentity_t* mover, vec3_t dest); // g_client.c

void trigger_teleporter_touch(const gentity_t* self, gentity_t* other, trace_t* trace)
{
	if (self->flags & FL_INACTIVE)
	{
		//set by target_deactivate
		return;
	}

	if (!other->client)
	{
		return;
	}
	if (level.gametype == GT_SINGLE_PLAYER)
	{
		// Missions: SP's flags (g_trigger.cpp) - 1 SNAP_ANGLES, 2 NO_MISSILES, 4 NO_NPCS, 16 DEAD_OK, 128 INACTIVE
		// (init_trigger). MP's flag 1 is "spectators only": md_arena1-3 mark all their teleporters 1 (snap angles),
		// so in MP the player was never taken to the next wave or the boss. (SP also sends moving movers and
		// missiles through; MP has no TeleportMover, none of MD's maps needs it.)
		if (other->client->ps.pm_type == PM_DEAD && !(self->spawnflags & 16))
		{
			return;
		}
		if (other->NPC && self->spawnflags & 4)
		{
			return;
		}
		gentity_t* spDest = G_PickTarget(self->target);
		if (!spDest)
		{
			trap->Print("Couldn't find teleporter destination\n");
			return;
		}
		// (don't go through if something blocks the other side)
		if (other->client->playerTeam != NPCTEAM_FREE && SpotWouldTelefrag2(other, spDest->s.origin))
		{
			return;
		}
		TeleportPlayer(other, spDest->s.origin, spDest->s.angles);
		return;
	}
	if (other->client->ps.pm_type == PM_DEAD)
	{
		return;
	}
	// Spectators only?
	if (self->spawnflags & 1 &&
		other->client->sess.sessionTeam != TEAM_SPECTATOR)
	{
		return;
	}

	gentity_t* dest = G_PickTarget(self->target);
	if (!dest)
	{
		trap->Print("Couldn't find teleporter destination\n");
		return;
	}

	TeleportPlayer(other, dest->s.origin, dest->s.angles);
}

/*QUAKED trigger_teleport (.5 .5 .5) ? SPECTATOR
Allows client side prediction of teleportation events.
Must point at a target_position, which will be the teleport destination.

If spectator is set, only spectators can use this teleport
Spectator teleporters are not normally placed in the editor, but are created
automatically near doors to allow spectators to move through them
*/
void SP_trigger_teleport(gentity_t* self)
{
	init_trigger(self);

	// unlike other triggers, we need to send this one to the client
	// unless is a spectator trigger
	if (self->spawnflags & 1)
	{
		self->r.svFlags |= SVF_NOCLIENT;
	}
	else
	{
		self->r.svFlags &= ~SVF_NOCLIENT;
	}

	// make sure the client precaches this sound
	G_SoundIndex("sound/weapons/force/speed.wav");

	self->s.eType = ET_TELEPORT_TRIGGER;
	self->touch = trigger_teleporter_touch;

	trap->LinkEntity((sharedEntity_t*)self);
}

/*
==============================================================================

trigger_hurt

==============================================================================
*/

/*QUAKED trigger_hurt (.5 .5 .5) ? START_OFF CAN_TARGET SILENT NO_PROTECTION SLOW
Any entity that touches this will be hurt.
It does dmg points of damage each server frame
Targeting the trigger will toggle its on / off state.

CAN_TARGET		if you target it, it will toggle on and off
SILENT			supresses playing the sound
SLOW			changes the damage rate to once per second
NO_PROTECTION	*nothing* stops the damage

"team"			team (1 or 2) to allow hurting (if none then hurt anyone) only applicable for siege
"dmg"			default 5 (whole numbers only)
If dmg is set to -1 this brush will use the fade-kill method

*/
void hurt_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	if (activator && activator->inuse && activator->client)
	{
		self->activator = activator;
	}
	else
	{
		self->activator = NULL;
	}

	G_ActivateBehavior(self, BSET_USE);

	if (self->r.linked)
	{
		trap->UnlinkEntity((sharedEntity_t*)self);
	}
	else
	{
		trap->LinkEntity((sharedEntity_t*)self);
	}
}

extern void G_SetOnFire(gentity_t* self, gentity_t* attacker); // burning (w_saber.c)
extern qboolean G_NearFireEffect(const gentity_t* area);
extern qboolean G_FxRunnerIsFire(const gentity_t* ent);

static void trigger_hurt_reset(gentity_t* self)
{
	self->attackDebounceTime = 0;
	self->think = 0;
}

/*
SP's hurt_touch, for an SP map (Missions). MP's own trigger hurts every 100 ms (once a second with spawnflag 16), always
past shields and armor, anyone, without a sound. An SP map means: every server frame of SP (50 ms) or every "wait"
seconds, shields and armor count unless NO_PROTECTION (8), spawnflag 2 is PLAYERONLY, 16 LOCKCAM, 32 FALLING,
64 ELECTRICAL, "delay" lets the damage grow, "noise" is heard unless SILENT (4), "NPC_targetname" is the one it is for.
SP has one player: the frame rule and the wait are kept for every player by himself here, so that several players in
one trigger are each hurt as the one of SP is.
*/
#define HURT_SP_FRAME	50
static void hurt_touch_sp(gentity_t* self, gentity_t* other)
{
	static int hurtTime[MAX_CLIENTS][2], hurtBy[MAX_CLIENTS][2];
	const qboolean isPlayer = other->client && other->s.number < MAX_CLIENTS ? qtrue : qfalse;
	const int n = other->s.number;
	int dflags = 0, slot = 0;
	int actual_dmg = self->damage;

	if (!other->takedamage)
	{
		return;
	}

	if (isPlayer)
	{
		// this player's last hurt by this trigger (he may stand in two of them)
		if (hurtBy[n][1] == self->s.number && hurtBy[n][0] != self->s.number)
		{
			slot = 1;
		}
		if (hurtBy[n][slot] == self->s.number && hurtTime[n][slot] <= level.time)
		{
			if (self->wait > 0 ? level.time < hurtTime[n][slot] + self->wait
				: level.time / HURT_SP_FRAME == hurtTime[n][slot] / HURT_SP_FRAME)
			{
				return;
			}
		}
		else if (hurtBy[n][slot] != self->s.number)
		{
			slot = hurtTime[n][0] <= hurtTime[n][1] ? 0 : 1; // the older note goes
		}
	}
	else
	{
		if (level.time < self->painDebounceTime + self->wait) // normal 'wait' check
		{
			if (self->spawnflags & 2048) // MULTIPLE - allow multiple entities to touch this trigger in one frame
			{
				if (self->painDebounceTime && level.time > self->painDebounceTime)
				{
					return;
				}
			}
			else
			{
				return;
			}
		}
		// (an NPC thinks, and touches, every 50 ms here as in SP)
	}

	if (self->spawnflags & 2 && !isPlayer)
	{
		//player only
		return;
	}

	if (self->NPC_targetname && self->NPC_targetname[0])
	{
		if (!other->script_targetname || !other->script_targetname[0]
			|| Q_stricmp(self->NPC_targetname, other->script_targetname) != 0)
		{
			//not the right guy to fire me off
			return;
		}
	}

	// play sound
	if (!(self->spawnflags & 4))
	{
		G_Sound(other, CHAN_AUTO, self->noise_index);
	}

	if (self->spawnflags & 8)
	{
		dflags = DAMAGE_NO_PROTECTION;
	}

	if (self->delay)
	{
		//Increase dmg over time
		if (self->attackDebounceTime < self->delay)
		{
			actual_dmg = (int)floorf((float)self->damage * self->attackDebounceTime / self->delay);
		}
		self->attackDebounceTime += FRAMETIME;

		self->think = trigger_hurt_reset;
		self->nextthink = level.time + FRAMETIME * 2;
	}

	if (actual_dmg)
	{
		if (self->spawnflags & 64 && other->client) //electrical damage
		{
			// zap effect
			other->client->ps.electrifyTime = level.time + 1000;
		}

		//make sure his jetpack is off
		Jetpack_Off(other);

		if (self->spawnflags & 32)
		{
			//falling death
			G_Damage(other, self, self, NULL, NULL, actual_dmg, dflags | DAMAGE_NO_ARMOR, MOD_FALLING);
		}
		else
		{
			G_Damage(other, self, self, NULL, NULL, actual_dmg, dflags, MOD_TRIGGER_HURT);
		}

		// burning: a trigger_hurt at a map fire (a fire fx_runner in / by it) also sets them alight
		if (other->client && other->health > 0 && G_NearFireEffect(self))
		{
			G_SetOnFire(other, NULL);
		}

		if (self->spawnflags & 64 && other->client && other->health <= 0) //electrical damage
		{
			//just killed them, make the effect last longer since dead clients don't touch triggers
			other->client->ps.electrifyTime = level.time + 10000;
		}

		if (isPlayer)
		{
			hurtBy[n][slot] = self->s.number;
			hurtTime[n][slot] = level.time;
		}
		else
		{
			self->painDebounceTime = level.time;
		}
	}

	if (self->wait < 0)
	{
		self->touch = 0;
	}
}

void hurt_touch(gentity_t* self, gentity_t* other, trace_t* trace)
{
	int dflags = 0;

	if (!other)
	{
		return;
	}

	if (level.gametype == GT_SINGLE_PLAYER)
	{
		if (!(self->flags & FL_INACTIVE))
		{
			hurt_touch_sp(self, other);
		}
		return;
	}

	// a hurt for one team only (siege_destroyer2's hangar shields: they keep the Rebels out, the Empire's own ships fly
	// through), in every game type: not only in siege, where the map's ships would die leaving their hangar
	if (self->team && self->team[0])
	{
		const int team = atoi(self->team);

		if (other->inuse && other->client && other->client->sess.sessionTeam != team
			&& (other->s.number < MAX_CLIENTS || other->client->ps.m_iVehicleNum))
		{
			//real client (or an NPC piloting a ship of the other team: ai_fighter.c) don't hurt
			return;
		}
		if (other->inuse && other->client && other->s.eType == ET_NPC &&
			other->s.NPC_class == CLASS_VEHICLE && other->s.teamowner != team)
		{
			//vehicle owned by team don't hurt
			return;
		}
	}

	if (self->flags & FL_INACTIVE)
	{
		//set by target_deactivate
		return;
	}

	if (!other->takedamage)
	{
		return;
	}

	if (self->timestamp > level.time)
	{
		return;
	}

	if (self->damage == -1 && other->client && other->health < 1)
	{
		other->client->ps.fallingToDeath = 0;
		ClientRespawn(other);
		return;
	}

	if (self->damage == -1 && other->client && other->client->ps.fallingToDeath)
	{
		return;
	}

	if (self->spawnflags & 16)
	{
		self->timestamp = level.time + 1000;
	}
	else
	{
		self->timestamp = level.time + FRAMETIME;
	}

	if (self->spawnflags & 8)
	{
		dflags = DAMAGE_NO_PROTECTION;
	}
	else
	{
		dflags = 0;
	}

	if (self->damage == -1 && other->client)
	{
		if (other->client->ps.otherKillerTime > level.time)
		{
			//we're as good as dead, so if someone pushed us into this then remember them
			other->client->ps.otherKillerTime = level.time + 20000;
			other->client->ps.otherKillerDebounceTime = level.time + 10000;
			other->client->otherKillerMOD = MOD_FALLING;
			other->client->otherKillerVehWeapon = 0;
			other->client->otherKillerWeaponType = WP_NONE;
		}
		other->client->ps.fallingToDeath = level.time;

		//rag on the way down, this flag will automatically be cleared for us on respawn
		other->client->ps.eFlags |= EF_RAG;

		//make sure his jetpack is off
		Jetpack_Off(other);

		if (other->NPC)
		{
			//kill it now
			vec3_t vDir = { 0 };

			VectorSet(vDir, 0, 1, 0);
			G_Damage(other, other, other, vDir, other->client->ps.origin, Q3_INFINITE, 0, MOD_FALLING);
		}
		else
		{
			G_EntitySound(other, CHAN_VOICE, G_SoundIndex("*falling1.wav"));
		}

		self->timestamp = 0; //do not ignore others
	}
	else
	{
		int dmg = self->damage;

		if (dmg == -1)
		{
			//so fall-to-blackness triggers destroy evertyhing
			dmg = 99999;
			self->timestamp = 0;
		}
		if (self->activator && self->activator->inuse && self->activator->client)
		{
			G_Damage(other, self->activator, self->activator, NULL, NULL, dmg, dflags | DAMAGE_NO_PROTECTION,
				MOD_TRIGGER_HURT);
		}
		else
		{
			G_Damage(other, self, self, NULL, NULL, dmg, dflags | DAMAGE_NO_PROTECTION, MOD_TRIGGER_HURT);
		}
		// burning: a trigger_hurt at a map fire (a fire fx_runner in / by it) also sets them alight
		if (other->client && other->health > 0 && G_NearFireEffect(self))
		{
			G_SetOnFire(other, self->activator && self->activator->inuse && self->activator->client ? self->activator : NULL);
		}
	}
}

void SP_trigger_hurt(gentity_t* self)
{
	init_trigger(self);

	gTrigFallSound = G_SoundIndex("*falling1.wav");

	self->noise_index = G_SoundIndex("sound/weapons/force/speed.wav");
	self->touch = hurt_touch;

	if (!self->damage)
	{
		self->damage = 5;
	}
	else if (self->damage < 0)
	{
		// Assuming a damage of -1 or lower is intended as a deathdrop (popular in Multiplayer maps)
		self->damage = 9999999;
		if (!(self->spawnflags & 32))
		{
			self->spawnflags |= 32;
		}
		if (!(self->spawnflags & 16))
		{
			self->spawnflags |= 16;
		}
	}

	self->r.contents = CONTENTS_TRIGGER;

	if (level.gametype == GT_SINGLE_PLAYER)
	{
		// an SP map (hurt_touch_sp): its sound, and its times are seconds
		if (!(self->spawnflags & 4))
		{
			char* s = NULL;
			G_SpawnString("noise", "sound/world/electro", &s);
			self->noise_index = G_SoundIndex(s);
		}
		self->delay *= 1000;
		self->wait *= 1000;
	}

	// SP maps (Missions): SP's trigger_hurt can be switched on / off by anything that targets it (spawnflag 2 is
	// PLAYERONLY there, not CAN_TARGET), e.g. the START_OFF laser beams on cairn_reactor (DH 2026-11-23)
	if (self->spawnflags & 2 || (level.gametype == GT_SINGLE_PLAYER && self->targetname && self->targetname[0]))
	{
		self->use = hurt_use;
	}

	// link in to the world if starting active
	if (!(self->spawnflags & 1))
	{
		trap->LinkEntity((sharedEntity_t*)self);
	}
	else if (self->r.linked)
	{
		trap->UnlinkEntity((sharedEntity_t*)self);
	}
}

#define	INITIAL_SUFFOCATION_DELAY	500 //.5 seconds

void space_touch(gentity_t* self, const gentity_t* other, trace_t* trace)
{
	if (!other || !other->inuse || !other->client)
	{
		return;
	}

	if ((other->s.number < MAX_CLIENTS || other->client->NPC_class != CLASS_VEHICLE) //a player, or an NPC that is no vehicle
		&& other->client->ps.m_iVehicleNum //in a vehicle
		&& other->client->ps.m_iVehicleNum >= MAX_CLIENTS)
	{
		// A player or non-vehicle NPC inside a protected vehicle is safe from space suffocation.
		const gentity_t* veh = &g_entities[other->client->ps.m_iVehicleNum];

		if (veh->inuse && veh->client && veh->m_pVehicle &&
			veh->m_pVehicle->m_pVehicleInfo->hideRider)
		{
			//if they are "inside" a vehicle, then let that protect them from THE HORRORS OF SPACE.
			other->client->inSpaceSuffocation = 0;
			other->client->inSpaceIndex = ENTITYNUM_NONE;
			return;
		}
	}
	//if (other->client->pers.botclass == BCLASS_PROBE
	//	|| other->client->pers.botclass == BCLASS_INTERROGATOR
	//	|| other->client->pers.botclass == BCLASS_MARK1
	//	|| other->client->pers.botclass == BCLASS_MARK2
	//	|| other->client->pers.botclass == BCLASS_SENTRY
	//	//|| other->client->pers.botclass == BCLASS_ATST
	//	|| other->client->pers.botclass == BCLASS_SBD
	//	|| other->client->pers.botclass == BCLASS_BATTLEDROID
	//	|| other->client->pers.botclass == BCLASS_DROIDEKA)
	//{
	//	//if they are droids, then let that protect them from THE HORRORS OF SPACE.
	//	other->client->inSpaceSuffocation = 0;
	//	other->client->inSpaceIndex = ENTITYNUM_NONE;
	//	return;
	//}

	if (!G_PointInBounds(other->client->ps.origin, self->r.absmin, self->r.absmax))
	{
		//his origin must be inside the trigger
		return;
	}

	if (!other->client->inSpaceIndex ||
		other->client->inSpaceIndex == ENTITYNUM_NONE)
	{
		//freshly entering space
		other->client->inSpaceSuffocation = level.time + INITIAL_SUFFOCATION_DELAY;
	}

	other->client->inSpaceIndex = self->s.number;
}

/*QUAKED trigger_space (.5 .5 .5) ?
causes human clients to suffocate and have no gravity.

*/
void SP_trigger_space(gentity_t* self)
{
	init_trigger(self);
	self->r.contents = CONTENTS_TRIGGER;

	self->touch = space_touch;

	trap->LinkEntity((sharedEntity_t*)self);
}

void shipboundary_touch(gentity_t* self, gentity_t* other, trace_t* trace)
{
	if (!other || !other->inuse || !other->client ||
		other->s.number < MAX_CLIENTS ||
		!other->m_pVehicle)
	{
		//only let vehicles touch
		return;
	}

	if (other->client->ps.hyperSpaceTime && level.time - other->client->ps.hyperSpaceTime < HYPERSPACE_TIME)
	{
		//don't interfere with hyperspacing ships
		return;
	}

	gentity_t* ent = G_Find(NULL, FOFS(targetname), self->target);
	if (!ent || !ent->inuse)
	{
		//this is bad
		trap->Error(ERR_DROP, "trigger_shipboundary has invalid target '%s'\n", self->target);
		return;
	}

	if (!other->client->ps.m_iVehicleNum || other->m_pVehicle->m_iRemovedSurfaces)
	{
		//if a vehicle touches a boundary without a pilot in it or with parts missing, just blow the thing up
		G_Damage(other, other, other, NULL, other->client->ps.origin, 99999, DAMAGE_NO_PROTECTION, MOD_SUICIDE);
		return;
	}

	//make sure this sucker is linked so the prediction knows where to go
	trap->LinkEntity((sharedEntity_t*)ent);

	other->client->ps.vehTurnaroundIndex = ent->s.number;
	other->client->ps.vehTurnaroundTime = level.time + self->genericValue1 * 2;

	//keep up the detailed checks for another 2 seconds
	self->genericValue7 = level.time + 2000;
}

void shipboundary_think(gentity_t* ent)
{
	// static: too big for the stack, and BG_Alloc is never freed: asked for on every call, this ran the pool dry
	static int iEntityList[MAX_GENTITIES];

	int i = 0;

	// Schedule next think
	ent->nextthink = level.time + 100;

	// If no recent touches, skip expensive check
	if (ent->genericValue7 < level.time)
	{
		return;
	}

	// Query all entities inside the ship boundary box
	const int num_listed_entities =
		trap->EntitiesInBox(ent->r.absmin, ent->r.absmax, iEntityList, MAX_GENTITIES);

	while (i < num_listed_entities)
	{
		gentity_t* listed_ent = &g_entities[iEntityList[i]];

		if (listed_ent->inuse &&
			listed_ent->client &&
			listed_ent->client->ps.m_iVehicleNum)
		{
			// Must be an NPC vehicle entity
			if (listed_ent->s.eType == ET_NPC &&
				listed_ent->s.NPC_class == CLASS_VEHICLE)
			{
				const Vehicle_t* p_veh = listed_ent->m_pVehicle;

				// Only fighters trigger boundary logic
				if (p_veh && p_veh->m_pVehicleInfo->type == VH_FIGHTER)
				{
					shipboundary_touch(ent, listed_ent, NULL);
				}
			}
		}

		i++;
	}
}

/*QUAKED trigger_shipboundary (.5 .5 .5) ?
causes vehicle to turn toward target and travel in that direction for a set time when hit.

"target"		name of entity to turn toward (can be info_notnull, or whatever).
"traveltime"	time to travel in this direction

*/
void SP_trigger_shipboundary(gentity_t* self)
{
	init_trigger(self);
	self->r.contents = CONTENTS_TRIGGER;

	if (!self->target || !self->target[0])
	{
		trap->Error(ERR_DROP, "trigger_shipboundary without a target.");
	}
	G_SpawnInt("traveltime", "0", &self->genericValue1);

	if (!self->genericValue1)
	{
		trap->Error(ERR_DROP, "trigger_shipboundary without traveltime.");
	}

	self->think = shipboundary_think;
	self->nextthink = level.time + 500;
	self->touch = shipboundary_touch;

	trap->LinkEntity((sharedEntity_t*)self);
}

extern qboolean G_PointInBounds(vec3_t point, vec3_t mins, vec3_t maxs);

void hyperspace_touch(const gentity_t* self, gentity_t* other, trace_t* trace)
{
	gentity_t* ent = NULL;

	if (!other || !other->inuse || !other->client ||
		other->s.number < MAX_CLIENTS ||
		!other->m_pVehicle)
	{
		//only let vehicles touch
		return;
	}

	if (other->client->ps.hyperSpaceTime && level.time - other->client->ps.hyperSpaceTime < HYPERSPACE_TIME)
	{
		//already hyperspacing, just keep us moving
		if (other->client->ps.eFlags2 & EF2_HYPERSPACE)
		{
			//they've started the hyperspace but haven't been teleported yet
			const float time_frac = (float)(level.time - other->client->ps.hyperSpaceTime) / HYPERSPACE_TIME;
			// (as SP) a ship is only sent through while it is in here: one about to fly out of the far side before its
			// time (it came in deep, or the jump is long for the size of this box) is sent now, its clock moved on
			vec3_t next_org = { 0 };
			VectorMA(other->client->ps.origin, 0.15f, other->client->ps.velocity, next_org);
			const qboolean leaving = time_frac < HYPERSPACE_TELEPORT_FRAC
				&& !G_PointInBounds(next_org, (float*)self->r.absmin, (float*)self->r.absmax);
			if (leaving)
			{
				other->client->ps.hyperSpaceTime = level.time - (int)(HYPERSPACE_TIME * HYPERSPACE_TELEPORT_FRAC);
			}
			if (time_frac >= HYPERSPACE_TELEPORT_FRAC || leaving)
			{
				//half-way, now teleport them!
				vec3_t diff = { 0 }, fwd = { 0 }, right = { 0 }, up = { 0 }, newOrg = { 0 };
				//take off the flag so we only do this once
				other->client->ps.eFlags2 &= ~EF2_HYPERSPACE;
				//Get the offset from the local position
				ent = G_Find(NULL, FOFS(targetname), self->target);
				if (!ent || !ent->inuse)
				{
					//this is bad
					trap->Error(ERR_DROP, "trigger_hyperspace has invalid target '%s'\n", self->target);
					return;
				}
				VectorSubtract(other->client->ps.origin, ent->s.origin, diff);
				AngleVectors(ent->s.angles, fwd, right, up);
				const float f_diff = DotProduct(fwd, diff);
				const float r_diff = DotProduct(right, diff);
				const float u_diff = DotProduct(up, diff);
				//Now get the base position of the destination
				ent = G_Find(NULL, FOFS(targetname), self->target2);
				if (!ent || !ent->inuse)
				{
					//this is bad
					trap->Error(ERR_DROP, "trigger_hyperspace has invalid target2 '%s'\n", self->target2);
					return;
				}
				VectorCopy(ent->s.origin, newOrg);
				//finally, add the offset into the new origin
				AngleVectors(ent->s.angles, fwd, right, up);
				VectorMA(newOrg, f_diff * self->radius, fwd, newOrg);
				VectorMA(newOrg, r_diff * self->radius, right, newOrg);
				VectorMA(newOrg, u_diff * self->radius, up, newOrg);
				// one that is short of the target (or wide of it) could be put past the map's edge, out of the world
				// (deathstar_trench: the exit is near a corner): then it comes out at the exit point itself
				{
					trace_t tr = { 0 };
					trap->Trace(&tr, ent->s.origin, other->r.mins, other->r.maxs, newOrg, other->s.number, MASK_SOLID, qfalse, 0, 0);
					if (tr.startsolid || tr.allsolid || tr.fraction < 1.0f)
					{
						VectorCopy(ent->s.origin, newOrg);
					}
				}
				//now put them in the offset position, facing the angles that position wants them to be facing
				TeleportPlayer(other, newOrg, ent->s.angles);
				if (other->m_pVehicle && other->m_pVehicle->m_pPilot)
				{
					//teleport the pilot, too
					TeleportPlayer((gentity_t*)other->m_pVehicle->m_pPilot, newOrg, ent->s.angles);
					//FIXME: and the passengers?
				}
				//make them face the new angle
				VectorCopy(ent->s.angles, other->client->ps.hyperSpaceAngles);
				//sound
				G_Sound(other, CHAN_LOCAL, G_SoundIndex("sound/vehicles/common/hyperend.wav"));
			}
		}
		return;
	}
	ent = G_Find(NULL, FOFS(targetname), self->target);
	if (!ent || !ent->inuse)
	{
		//this is bad
		trap->Error(ERR_DROP, "trigger_hyperspace has invalid target '%s'\n", self->target);
		return;
	}

	if (!other->client->ps.m_iVehicleNum || other->m_pVehicle->m_iRemovedSurfaces)
	{
		//if a vehicle touches a boundary without a pilot in it or with parts missing, just blow the thing up
		G_Damage(other, other, other, NULL, other->client->ps.origin, 99999, DAMAGE_NO_PROTECTION, MOD_SUICIDE);
		return;
	}
	//other->client->ps.hyperSpaceIndex = ent->s.number;
	VectorCopy(ent->s.angles, other->client->ps.hyperSpaceAngles);
	other->client->ps.hyperSpaceTime = level.time;
}

/*
void trigger_hyperspace_find_targets( gentity_t *self )
{
	gentity_t *targEnt = NULL;
	targEnt = G_Find (NULL, FOFS(targetname), self->target);
	if (!targEnt || !targEnt->inuse)
	{ //this is bad
		trap->Error( ERR_DROP, "trigger_hyperspace has invalid target '%s'\n", self->target );
		return;
	}
	targEnt->r.svFlags |= SVF_BROADCAST;//crap, need to tell the cgame about the target_position
	targEnt = G_Find (NULL, FOFS(targetname), self->target2);
	if (!targEnt || !targEnt->inuse)
	{ //this is bad
		trap->Error( ERR_DROP, "trigger_hyperspace has invalid target2 '%s'\n", self->target2 );
		return;
	}
	targEnt->r.svFlags |= SVF_BROADCAST;//crap, need to tell the cgame about the target_position
}
*/
/*QUAKED trigger_hyperspace (.5 .5 .5) ?
Ship will turn to face the angles of the first target_position then fly forward, playing the hyperspace effect, then pop out at a relative point around the target

"target"		whatever position the ship teleports from in relation to the target_position specified here, that's the relative position the ship will spawn at around the target2 target_position
"target2"		name of target_position to teleport the ship to (will be relative to it's origin)
*/
void SP_trigger_hyperspace(gentity_t* self)
{
	G_SpawnFloat("exitscale", "1", &self->radius);

	//register the hyperspace end sound (start sounds are customized)
	G_SoundIndex("sound/vehicles/common/hyperend.wav");

	init_trigger(self);
	self->r.contents = CONTENTS_TRIGGER;

	if (!self->target || !self->target[0])
	{
		trap->Error(ERR_DROP, "trigger_hyperspace without a target.");
	}
	if (!self->target2 || !self->target2[0])
	{
		trap->Error(ERR_DROP, "trigger_hyperspace without a target2.");
	}

	self->delay = Distance(self->r.absmax, self->r.absmin); //my size

	self->touch = hyperspace_touch;

	trap->LinkEntity((sharedEntity_t*)self);
}

/*
==============================================================================

timer

==============================================================================
*/

/*QUAKED func_timer (0.3 0.1 0.6) (-8 -8 -8) (8 8 8) START_ON
This should be renamed trigger_timer...
Repeatedly fires its targets.
Can be turned on or off by using.

"wait"			base time between triggering all targets, default is 1
"random"		wait variance, default is 0
so, the basic time between firing is a random time between
(wait - random) and (wait + random)

*/
void func_timer_think(gentity_t* self)
{
	G_UseTargets(self, self->activator);
	// set time before next firing
	self->nextthink = level.time + 1000 * (self->wait + Q_flrand(-1.0f, 1.0f) * self->random);
}

void func_timer_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	self->activator = activator;

	G_ActivateBehavior(self, BSET_USE);

	// if on, turn it off
	if (self->nextthink)
	{
		self->nextthink = 0;
		return;
	}

	// turn it on
	func_timer_think(self);
}

void SP_func_timer(gentity_t* self)
{
	G_SpawnFloat("random", "1", &self->random);
	G_SpawnFloat("wait", "1", &self->wait);

	self->use = func_timer_use;
	self->think = func_timer_think;

	if (self->random >= self->wait)
	{
		self->random = self->wait - 1;
		//NOTE: was - FRAMETIME, but FRAMETIME is in msec (100) and these numbers are in *seconds*!
		trap->Print("func_timer at %s has random >= wait\n", vtos(self->s.origin));
	}

	if (self->spawnflags & 1)
	{
		self->nextthink = level.time + FRAMETIME;
		self->activator = self;
	}

	self->r.svFlags = SVF_NOCLIENT;
}

static gentity_t* asteroid_pick_random_asteroid(const gentity_t* self)
{
	int t_count = 0;
	gentity_t* t = NULL;

	while ((t = G_Find(t, FOFS(targetname), self->target)) != NULL)
	{
		if (t != self)
		{
			t_count++;
		}
	}

	if (!t_count)
	{
		return NULL;
	}

	if (t_count == 1)
	{
		return t;
	}

	//FIXME: need a seed
	const int pick = Q_irand(1, t_count);
	t_count = 0;
	while ((t = G_Find(t, FOFS(targetname), self->target)) != NULL)
	{
		if (t != self)
		{
			t_count++;
		}
		else
		{
			continue;
		}

		if (t_count == pick)
		{
			return t;
		}
	}
	return NULL;
}

static int asteroid_count_num_asteroids(const gentity_t* self)
{
	int count = 0;

	for (int i = MAX_CLIENTS; i < ENTITYNUM_WORLD; i++)
	{
		if (!g_entities[i].inuse)
		{
			continue;
		}
		if (g_entities[i].r.ownerNum == self->s.number)
		{
			count++;
		}
	}
	return count;
}

extern void SP_func_rotating(gentity_t* ent);
extern void Q3_Lerp2Origin(int taskID, int entID, vec3_t origin, float duration);

void asteroid_move_to_start(gentity_t* self);

static void asteroid_move_to_start2(gentity_t* self, const gentity_t* owner_trigger)
{
	//move asteroid to a new start position
	if (owner_trigger)
	{
		//move it
		vec3_t start_spot = { 0 }, end_spot = { 0 }, start_angles = { 0 };
		const float speed = flrand(self->speed * 0.25f, self->speed * 2.0f);

		const int capAxis = Q_irand(0, 2);
		for (int axis = 0; axis < 3; axis++)
		{
			if (axis == capAxis)
			{
				if (Q_irand(0, 1))
				{
					start_spot[axis] = owner_trigger->r.mins[axis];
					end_spot[axis] = owner_trigger->r.maxs[axis];
				}
				else
				{
					start_spot[axis] = owner_trigger->r.maxs[axis];
					end_spot[axis] = owner_trigger->r.mins[axis];
				}
			}
			else
			{
				start_spot[axis] = owner_trigger->r.mins[axis] + flrand(0, 1.0f) * (owner_trigger->r.maxs[axis] -
					owner_trigger->r.mins[axis]);
				end_spot[axis] = owner_trigger->r.mins[axis] + flrand(0, 1.0f) * (owner_trigger->r.maxs[axis] -
					owner_trigger->r.mins[axis]);
			}
		}
		//FIXME: maybe trace from start to end to make sure nothing is in the way?  How big of a trace?

		G_SetOrigin(self, start_spot);
		const float dist = Distance(end_spot, start_spot);
		const int time = ceil(dist / speed) * 1000;
		Q3_Lerp2Origin(-1, self->s.number, end_spot, time);

		//spin it
		start_angles[0] = flrand(-360, 360);
		start_angles[1] = flrand(-360, 360);
		start_angles[2] = flrand(-360, 360);
		G_SetAngles(self, start_angles);
		self->s.apos.trDelta[0] = flrand(-100, 100);
		self->s.apos.trDelta[1] = flrand(-100, 100);
		self->s.apos.trDelta[2] = flrand(-100, 100);
		self->s.apos.trTime = level.time;
		self->s.apos.trType = TR_LINEAR;
		//move itownerTrigger back to a new start when done
		self->think = asteroid_move_to_start;
		self->nextthink = level.time + time;
	}
	else
	{
		//crap, go bye-bye
		self->think = G_FreeEntity;
		self->nextthink = level.time + FRAMETIME;
	}
}

void asteroid_move_to_start(gentity_t* self)
{
	//move asteroid to a new start position
	asteroid_move_to_start2(self, &g_entities[self->r.ownerNum]);
}

void asteroid_field_think(gentity_t* self)
{
	const int num_asteroids = asteroid_count_num_asteroids(self);

	self->nextthink = level.time + 500;

	if (num_asteroids < self->count)
	{
		//need to spawn a new asteroid
		gentity_t* new_asteroid = G_Spawn();
		if (new_asteroid)
		{
			gentity_t* copy_asteroid = asteroid_pick_random_asteroid(self);
			if (copy_asteroid)
			{
				new_asteroid->model = copy_asteroid->model;
				new_asteroid->model2 = copy_asteroid->model2;
				new_asteroid->health = copy_asteroid->health;
				new_asteroid->spawnflags = copy_asteroid->spawnflags;
				new_asteroid->mass = copy_asteroid->mass;
				new_asteroid->damage = copy_asteroid->damage;
				new_asteroid->speed = copy_asteroid->speed;

				G_SetOrigin(new_asteroid, copy_asteroid->s.origin);
				G_SetAngles(new_asteroid, copy_asteroid->s.angles);
				new_asteroid->classname = "func_rotating";

				SP_func_rotating(new_asteroid);

				new_asteroid->genericValue15 = copy_asteroid->genericValue15;
				new_asteroid->s.iModelScale = copy_asteroid->s.iModelScale;
				new_asteroid->maxHealth = new_asteroid->health;
				G_ScaleNetHealth(new_asteroid);
				new_asteroid->radius = copy_asteroid->radius;
				new_asteroid->material = copy_asteroid->material;
				//CacheChunkEffects( self->material );

				//keep track of it
				new_asteroid->r.ownerNum = self->s.number;
				//position it
				asteroid_move_to_start2(new_asteroid, self);
				//think again sooner if need even more
				if (num_asteroids + 1 < self->count)
				{
					//still need at least one more
					//spawn it in 100ms
					self->nextthink = level.time + 100;
				}
			}
		}
	}
}

/*QUAKED trigger_asteroid_field (.5 .5 .5) ?
speed - how fast, on average, the asteroid moves
count - how many asteroids, max, to have at one time
target - target this at func_rotating asteroids
*/
void SP_trigger_asteroid_field(gentity_t* self)
{
	trap->SetBrushModel((sharedEntity_t*)self, self->model);
	self->r.contents = 0;
	self->r.svFlags = SVF_NOCLIENT;

	if (!self->count)
	{
		self->health = 20;
	}

	if (!self->speed)
	{
		self->speed = 10000;
	}

	self->think = asteroid_field_think;
	self->nextthink = level.time + 100;

	trap->LinkEntity((sharedEntity_t*)self);
}

extern qboolean InFOV3(vec3_t spot, vec3_t from, vec3_t fromAngles, int hFOV, int vFOV);

static void trigger_visible_think(gentity_t* self)
{
	if (self->flags & FL_INACTIVE)
	{
		// INACTIVE (128, init_trigger) waits for its target_activate, as SP: yavin_final's mirror (vis_portal) showed
		// the Desann ghost before Kyle was in front of it (DH 2026-12-10)
		self->nextthink = level.time + 100;
		return;
	}
	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		gentity_t* player = &g_entities[i];

		if (!player || !player->client || !player->inuse)
		{
			continue;
		}

		if (player->client->sess.sessionTeam == TEAM_SPECTATOR)
			continue;

		if (!(player->client->ps.fd.forcePowersActive & 1 << FP_SEE) &&
			self->spawnflags & 2)
			continue;

		if (self->radius)
		{
			if (Distance(self->s.origin, player->client->renderInfo.eyePoint) > self->radius)
			{
				continue;
			}
		}

		if (level.gametype == GT_SINGLE_PLAYER)
		{
			// a Mission: SP's cone - the dot of view and direction above 1 - FOV / 90, no FOV: 0.7 (about 45 degrees)
			vec3_t dir = { 0 }, forward = { 0 };

			VectorSubtract(self->s.origin, player->client->renderInfo.eyePoint, dir);
			VectorNormalize(dir);
			AngleVectors(player->client->ps.viewangles, forward, NULL, NULL);
			if (DotProduct(forward, dir) <= (self->genericValue1 > 0 ? 1.0f - self->genericValue1 / 90.0f : 0.7f))
			{
				continue;
			}
		}
		else if (self->genericValue1)
		{
			//FOV check
			if (!InFOV3(self->s.origin, player->client->renderInfo.eyePoint, player->client->ps.viewangles,
				self->genericValue1, self->genericValue1))
			{
				continue;
			}
		}

		if (!self->genericValue2)
		{
			//visibility check
			if (!org_visible(player->client->renderInfo.eyePoint, self->s.origin, -1))
			{
				continue;
			}
		}

		self->think = G_FreeEntity;
		self->nextthink = level.time + 100;

		G_ActivateBehavior(self, BSET_USE);
		G_UseTargets(self, player);

		return;
	}

	self->nextthink = level.time + 500;
}

void SP_trigger_visible(gentity_t* self)
{
	init_trigger(self);

	G_SpawnInt("FOV", "0", &self->genericValue1);
	if (level.gametype == GT_SINGLE_PLAYER && self->radius <= 0)
	{
		self->radius = 512; // (SP: no radius is 512, not "any distance")
	}

	if (self->spawnflags & 1)
	{
		//no obsticle tracing
		self->genericValue2 = 1;
	}

	self->think = trigger_visible_think;
	self->nextthink = level.time + 500;

	trap->LinkEntity((sharedEntity_t*)self);
}

void SP_trigger_location(gentity_t* self)
{
	init_trigger(self);
	trap->LinkEntity((sharedEntity_t*)self);
}

void SP_trigger_airspace(gentity_t* self)
{
	airspace[numAirspaces] = self;
	numAirspaces++;
	init_trigger(self);
	trap->LinkEntity((sharedEntity_t*)self);
}