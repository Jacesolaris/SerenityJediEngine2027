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

#ifdef SP_GAME
#include "cgame/cg_local.h"
#include "game/Q3_Interface.h"
#endif
#include "game/g_local.h"

#ifdef SP_GAME
#include "game/g_functions.h"
extern void G_SetEnemy(gentity_t* self, gentity_t* enemy);

//==========================================================

/*QUAKED target_give (1 0 0) (-8 -8 -8) (8 8 8)
Gives the activator all the items pointed to.
*/
void Use_Target_Give(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	trace_t trace;
#else
//==========================================================

/*QUAKED target_give (1 0 0) (-8 -8 -8) (8 8 8)
Gives the activator all the items pointed to.
*/
void Use_Target_Give(const gentity_t* self, gentity_t* other, gentity_t* activator)
{
	trace_t trace = { 0 };
#endif

	if (!activator->client)
	{
		return;
	}

	if (!self->target)
	{
		return;
	}

#ifdef SP_GAME
	G_ActivateBehavior(self, BSET_USE);
#endif

	memset(&trace, 0, sizeof trace);
	gentity_t* t = NULL;
	while ((t = G_Find(t, FOFS(targetname), self->target)) != NULL)
	{
		if (!t->item)
		{
			continue;
		}
		Touch_Item(t, activator, &trace);

		// make sure it isn't going to respawn or show any events
		t->nextthink = 0;
		SHR_UnlinkEntity(t);
	}
}

void SP_target_give(gentity_t* ent)
{
#ifdef SP_GAME
	ent->e_UseFunc = useF_Use_Target_Give;
}
#else
	ent->use = Use_Target_Give;
}

//==========================================================

/*QUAKED target_remove_powerups (1 0 0) (-8 -8 -8) (8 8 8)
takes away all the activators powerups.
Used to drop flight powerups into death puts.
*/
static void Use_target_remove_powerups(gentity_t* ent, gentity_t* other, const gentity_t* activator)
{
	if (!activator->client)
	{
		return;
	}

	if (activator->client->ps.powerups[PW_REDFLAG])
	{
		Team_ReturnFlag(TEAM_RED);
	}
	else if (activator->client->ps.powerups[PW_BLUEFLAG])
	{
		Team_ReturnFlag(TEAM_BLUE);
	}
	else if (activator->client->ps.powerups[PW_NEUTRALFLAG])
	{
		Team_ReturnFlag(TEAM_FREE);
	}

	memset(activator->client->ps.powerups, 0, sizeof activator->client->ps.powerups);
}

void SP_target_remove_powerups(gentity_t* ent)
{
	ent->use = Use_target_remove_powerups;
}
#endif

//==========================================================

/*QUAKED target_delay (1 0 0) (-8 -8 -8) (8 8 8)
"wait" seconds to pause before firing targets.
"random" delay variance, total delay = delay +/- random seconds
*/
void Think_Target_Delay(gentity_t* ent)
{
	G_UseTargets(ent, ent->activator);
}

void Use_Target_Delay(gentity_t* ent, gentity_t* other, gentity_t* activator)
{
#ifndef SP_GAME
	if (ent->nextthink > level.time && ent->spawnflags & 1)
	{
		//Leave me alone, I am thinking.
		return;
	}
#endif
	G_ActivateBehavior(ent, BSET_USE);

	ent->nextthink = level.time + (ent->wait + ent->random * Q_flrand(-1.0f, 1.0f)) * 1000;
#ifdef SP_GAME
	ent->e_ThinkFunc = thinkF_Think_Target_Delay;
#else
	ent->think = Think_Target_Delay;
#endif
	ent->activator = activator;
}

void SP_target_delay(gentity_t* ent)
{
	// check delay for backwards compatability
	if (!G_SpawnFloat("delay", "0", &ent->wait))
	{
		G_SpawnFloat("wait", "1", &ent->wait);
	}

	if (!ent->wait)
	{
		ent->wait = 1;
	}

#ifdef SP_GAME
	ent->e_UseFunc = useF_Use_Target_Delay;
}

//==========================================================

/*QUAKED target_score (1 0 0) (-8 -8 -8) (8 8 8)
"count" number of points to add, default 1

The activator is given this many points.
*/
void Use_Target_Score(gentity_t* ent, gentity_t* other, const gentity_t* activator)
{
	G_ActivateBehavior(ent, BSET_USE);
#else
	ent->use = Use_Target_Delay;
}

//==========================================================

/*QUAKED target_score (1 0 0) (-8 -8 -8) (8 8 8)
"count" number of points to add, default 1

The activator is given this many points.
*/
void Use_Target_Score(gentity_t* ent, gentity_t* other, const gentity_t* activator)
{
	// (2026-12-23) as SP: its script (md_am_sith: "ani1_door1" opens the door once the first droids are dead)
	G_ActivateBehavior(ent, BSET_USE);

#endif

	AddScore(activator, ent->count);
}

void SP_target_score(gentity_t* ent)
{
	if (!ent->count)
	{
		ent->count = 1;
	}
#ifdef SP_GAME
	ent->e_UseFunc = useF_Use_Target_Score;
}

//==========================================================

/*QUAKED target_print (1 0 0) (-8 -8 -8) (8 8 8)
"message"	text to print
If "private", only the activator gets the message.  If no checks, all clients get the message.
*/
void Use_Target_Print(gentity_t* ent, gentity_t* other, const gentity_t* activator)
{
	// an MP map's prints (mp/siege_destroyer2: "the turbolasers are under attack") are fired by what is hit, a turret
	// or a breakable, not by a client, and say so at most every "wait" ms, as in MP. They are for the player, unless
	// "private" (4): then only for the one who set it off, as SP prints are.
	const auto mp_map = static_cast<qboolean>(!Q_stricmpn(level.mapname, "mp/", 3));
	if (mp_map && ent->wait > 0.0f)
	{
		if (ent->painDebounceTime > level.time)
		{
			return;
		}
		ent->painDebounceTime = level.time + static_cast<int>(ent->wait);
	}

	G_ActivateBehavior(ent, BSET_USE);
	if (g_developer && g_developer->integer)
	{
		gi.Printf("target_print '%s' used by %s %d: \"%s\"\n", ent->targetname ? ent->targetname : "",
			activator && activator->classname ? activator->classname : "?", activator ? activator->s.number : -1,
			ent->message ? ent->message : "(no message)");
	}

	if (activator && activator->client)
	{
		gi.SendServerCommand(activator - g_entities, "cp \"%s\"", ent->message);
	}
	else if (mp_map && !(ent->spawnflags & 4))
	{
		gi.SendServerCommand(0, "cp \"%s\"", ent->message);
	}
}

void SP_target_print(gentity_t* ent)
{
	ent->e_UseFunc = useF_Use_Target_Print;
#else
	ent->use = Use_Target_Score;
}

//==========================================================

/*QUAKED target_print (1 0 0) (-8 -8 -8) (8 8 8) redteam blueteam private
"message"	text to print
"wait"		don't fire off again if triggered within this many milliseconds ago
If "private", only the activator gets the message.  If no checks, all clients get the message.
*/
void Use_Target_Print(gentity_t* ent, gentity_t* other, const gentity_t* activator)
{
	if (!ent || !ent->inuse)
	{
		Com_Printf("ERROR: Bad ent in Use_Target_Print");
		return;
	}

	if (ent->wait)
	{
		if (ent->genericValue14 >= level.time)
		{
			return;
		}
		ent->genericValue14 = level.time + ent->wait;
	}

	// (the debug build's checks - no activator: nothing printed; two prints within 5 s: ERR_DROP - are gone: the SP
	// maps' scripts fire prints with no activator and close together, and a mission's messages must show)

	G_ActivateBehavior(ent, BSET_USE);
	if (!ent->message || !ent->message[0])
	{
		return; // nothing to print
	}
	if (ent->spawnflags & 4)
	{
		//private, to one client only
		if (!activator || !activator->inuse)
		{
			Com_Printf("ERROR: Bad activator in Use_Target_Print");
		}
		if (activator && activator->client)
		{
			//make sure there's a valid client ent to send it to
			if (ent->message[0] == '@' && ent->message[1] != '@')
			{
				trap->SendServerCommand(activator - g_entities, va("cps \"%s\"", ent->message));
			}
			else
			{
				trap->SendServerCommand(activator - g_entities, va("cp \"%s\"", ent->message));
			}
		}
		//NOTE: change in functionality - if there *is* no valid client ent, it won't send it to anyone at all
		return;
	}

	if (ent->spawnflags & 3)
	{
		if (ent->spawnflags & 1)
		{
			if (ent->message[0] == '@' && ent->message[1] != '@')
			{
				G_TeamCommand(TEAM_RED, va("cps \"%s\"", ent->message));
			}
			else
			{
				G_TeamCommand(TEAM_RED, va("cp \"%s\"", ent->message));
			}
		}
		if (ent->spawnflags & 2)
		{
			if (ent->message[0] == '@' && ent->message[1] != '@')
			{
				G_TeamCommand(TEAM_BLUE, va("cps \"%s\"", ent->message));
			}
			else
			{
				G_TeamCommand(TEAM_BLUE, va("cp \"%s\"", ent->message));
			}
		}
		return;
	}

	if (ent->message[0] == '@' && ent->message[1] != '@')
	{
		trap->SendServerCommand(-1, va("cps \"%s\"", ent->message));
	}
	else
	{
		trap->SendServerCommand(-1, va("cp \"%s\"", ent->message));
	}
}

void SP_target_print(gentity_t* ent)
{
	ent->use = Use_Target_Print;
#endif
}

//==========================================================

/*QUAKED target_speaker (1 0 0) (-8 -8 -8) (8 8 8) looped-on looped-off global activator
"noise"		wav file to play

"sounds" va() min max, so if your sound string is borgtalk%d.wav, and you set a "sounds" value of 4, it will randomly play borgtalk1.wav - borgtalk4.wav when triggered
to use this, you must store the wav name in "soundGroup", NOT "noise"

A global sound will play full volume throughout the level.
Activator sounds will play on the player that activated the target.
Global and activator sounds can't be combined with looping.
Normal sounds play each time the target is used.
Looped sounds will be toggled by use functions.
Multiple identical looping sounds will just increase volume without any speed cost.
"wait" : Seconds between triggerings, 0 = don't auto trigger
"random"	wait variance, default is 0
*/
void Use_Target_Speaker(gentity_t* ent, gentity_t* other, gentity_t* activator)
{
#ifdef SP_GAME
	if (ent->painDebounceTime > level.time)
	{
		return;
	}

	G_ActivateBehavior(ent, BSET_USE);

	if (ent->sounds)
	{
		ent->noise_index = G_SoundIndex(va(ent->paintarget, Q_irand(1, ent->sounds)));
	}

	if (ent->spawnflags & 3)
	{
		// looping sound toggles
		gentity_t* looper = ent;
		if (ent->spawnflags & 8)
		{
			looper = activator;
		}
		if (looper->s.loopSound)
			looper->s.loopSound = 0; // turn it off
		else
			looper->s.loopSound = ent->noise_index; // start it
#else
	G_ActivateBehavior(ent, BSET_USE);

	if (ent->spawnflags & 3)
	{
		// looping sound toggles
		if (ent->s.loopSound)
		{
			ent->s.loopSound = 0; // turn it off
			ent->s.loopIsSoundset = qfalse;
			ent->s.trickedentindex = 1;
		}
		else
		{
			ent->s.loopSound = ent->noise_index; // start it
			ent->s.loopIsSoundset = qfalse;
			ent->s.trickedentindex = 0;
		}
#endif
	}
	else
	{
		// normal sound
		if (ent->spawnflags & 8)
		{
			G_AddEvent(activator, EV_GENERAL_SOUND, ent->noise_index);
		}
		else if (ent->spawnflags & 4)
		{
			G_AddEvent(ent, EV_GLOBAL_SOUND, ent->noise_index);
		}
		else
		{
			G_AddEvent(ent, EV_GENERAL_SOUND, ent->noise_index);
		}
	}

#ifdef SP_GAME
	if (ent->wait < 0)
	{
		//BYE!
		ent->e_UseFunc = useF_NULL;
	}
	else
	{
		ent->painDebounceTime = level.time + ent->wait;
	}
}

void SP_target_speaker(gentity_t* ent)
{
	char* s = nullptr;

	if (VALIDSTRING(ent->soundSet))
	{
#else
}

void SP_target_speaker(gentity_t* ent)
{
	char buffer[MAX_QPATH] = { 0 };
	char* s = NULL;

	G_SpawnFloat("wait", "0", &ent->wait);
	G_SpawnFloat("random", "0", &ent->random);

	if (G_SpawnString("soundSet", "", &s))
	{
		// this is a sound set
		ent->s.soundSetIndex = G_SoundSetIndex(s);
		ent->s.eFlags = EF_PERMANENT;
#endif
		VectorCopy(ent->s.origin, ent->s.pos.trBase);
		SHR_LinkEntity(ent);
		return;
	}

#ifdef SP_GAME
	G_SpawnFloat("wait", "0", &ent->wait);
	G_SpawnFloat("random", "0", &ent->random);

	if (!ent->sounds)
	{
		char buffer[MAX_QPATH] = {};
		if (!G_SpawnString("noise", "*NOSOUND*", &s))
		{
			G_Error("target_speaker without a noise key at %s", vtos(ent->s.origin));
		}

		Q_strncpyz(buffer, s, sizeof buffer);
		COM_DefaultExtension(buffer, sizeof buffer, ".wav");
		ent->noise_index = G_SoundIndex(buffer);
	}
	else
	{
		//Precache all possible sounds
		for (int i = 0; i < ent->sounds; i++)
		{
			ent->noise_index = G_SoundIndex(va(ent->paintarget, i + 1));
		}
	}
#else
	if (!G_SpawnString("noise", "NOSOUND", &s))
	{
		trap->Error(ERR_DROP, "target_speaker without a noise key at %s", vtos(ent->s.origin));
	}

	// force all client reletive sounds to be "activator" speakers that
	// play on the entity that activates it
	if (s[0] == '*')
	{
		ent->spawnflags |= 8;
	}

	Q_strncpyz(buffer, s, sizeof buffer);

	ent->noise_index = G_SoundIndex(buffer);
#endif

	// a repeating speaker can be done completely client side
	ent->s.eType = ET_SPEAKER;
	ent->s.eventParm = ent->noise_index;
	ent->s.frame = ent->wait * 10;
	ent->s.clientNum = ent->random * 10;

#ifdef SP_GAME
	ent->wait *= 1000;
#endif

	// check for prestarted looping sound
	if (ent->spawnflags & 1)
	{
		ent->s.loopSound = ent->noise_index;
#ifdef SP_GAME
	}

	ent->e_UseFunc = useF_Use_Target_Speaker;
#else
		ent->s.loopIsSoundset = qfalse;
	}

	ent->use = Use_Target_Speaker;
#endif

	if (ent->spawnflags & 4)
	{
		ent->SHR_svFlags |= SVF_BROADCAST;
	}

	VectorCopy(ent->s.origin, ent->s.pos.trBase);

	// must link the entity so we get areas and clusters so
	// the server can determine who to send updates to
	SHR_LinkEntity(ent);
}

//==========================================================

/*QUAKED target_laser (0 .5 .8) (-8 -8 -8) (8 8 8) START_ON
When triggered, fires a laser.  You can either set a target or a direction.
*/
void target_laser_think(gentity_t* ent)
{
	vec3_t end = { 0 };
#ifdef SP_GAME
	trace_t tr;
#else
	trace_t tr = { 0 };
#endif

	// if pointed at another entity, set movedir to point at it
	if (ent->enemy)
	{
		vec3_t point = { 0 };
		VectorMA(ent->enemy->s.origin, 0.5, ent->enemy->SHR_mins, point);
		VectorMA(point, 0.5, ent->enemy->SHR_maxs, point);
		VectorSubtract(point, ent->s.origin, ent->movedir);
		VectorNormalize(ent->movedir);
	}

	// fire forward and see what we hit
	VectorMA(ent->s.origin, 2048, ent->movedir, end);

	SHR_Trace(&tr, ent->s.origin, NULL, NULL, end, ent->s.number,
		CONTENTS_SOLID | CONTENTS_BODY | CONTENTS_CORPSE);

	if (tr.entityNum)
	{
		// hurt it if we can
#ifdef SP_GAME
		G_Damage(&g_entities[tr.entityNum], ent, ent->activator, ent->movedir,
			tr.endpos, ent->damage, DAMAGE_NO_KNOCKBACK, MOD_ENERGY);
#else
		G_Damage(&g_entities[tr.entityNum], ent, ent->activator, ent->movedir,
			tr.endpos, ent->damage, DAMAGE_NO_KNOCKBACK, MOD_TARGET_LASER);
#endif
	}

	VectorCopy(tr.endpos, ent->s.origin2);

	SHR_LinkEntity(ent);
	ent->nextthink = level.time + FRAMETIME;
}

static void target_laser_on(gentity_t* self)
{
	if (!self->activator)
		self->activator = self;
	target_laser_think(self);
}

static void target_laser_off(gentity_t* self)
{
	SHR_UnlinkEntity(self);
	self->nextthink = 0;
}

void target_laser_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
#ifdef SP_GAME
	G_ActivateBehavior(self, BSET_USE);
#endif

	self->activator = activator;
	if (self->nextthink > 0)
		target_laser_off(self);
	else
		target_laser_on(self);
}

void target_laser_start(gentity_t* self)
{
	self->s.eType = ET_BEAM;

	if (self->target)
	{
		gentity_t* ent = G_Find(NULL, FOFS(targetname), self->target);
		if (!ent)
		{
			SHR_Print("%s at %s: %s is a bad target\n", self->classname, vtos(self->s.origin), self->target);
		}
#ifdef SP_GAME
		G_SetEnemy(self, ent);
#else
		self->enemy = ent;
#endif
	}
	else
	{
		G_SetMovedir(self->s.angles, self->movedir);
	}

#ifdef SP_GAME
	self->e_UseFunc = useF_target_laser_use;
	self->e_ThinkFunc = thinkF_target_laser_think;
#else
	self->use = target_laser_use;
	self->think = target_laser_think;
#endif

	if (!self->damage)
	{
		self->damage = 1;
	}

	if (self->spawnflags & 1)
		target_laser_on(self);
	else
		target_laser_off(self);
}

void SP_target_laser(gentity_t* self)
{
	// let everything else get spawned before we start firing
#ifdef SP_GAME
	self->e_ThinkFunc = thinkF_target_laser_start;
	self->nextthink = level.time + START_TIME_LINK_ENTS;
#else
	self->think = target_laser_start;
	self->nextthink = level.time + FRAMETIME;
#endif
}

//==========================================================

void target_teleporter_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	if (!activator->client)
		return;

	G_ActivateBehavior(self, BSET_USE);

	gentity_t* dest = G_PickTarget(self->target);
	if (!dest)
	{
		SHR_Print("Couldn't find teleporter destination\n");
		return;
	}

	TeleportPlayer(activator, dest->s.origin, dest->s.angles);
}

/*QUAK-ED target_teleporter (1 0 0) (-8 -8 -8) (8 8 8)
The activator will be teleported away.
*/
void SP_target_teleporter(gentity_t* self)
{
	if (!self->targetname)
		SHR_Print("untargeted %s at %s\n", self->classname, vtos(self->s.origin));

#ifdef SP_GAME
	self->e_UseFunc = useF_target_teleporter_use;
}

//==========================================================

/*QUAKED target_relay (.5 .5 .5) (-8 -8 -8) (8 8 8) RED_ONLY BLUE_ONLY RANDOM x x x x INACTIVE
This doesn't perform any actions except fire its targets.
The activator can be forced to be from a certain team.
if RANDOM is checked, only one of the targets will be fired, not all of them

INACTIVE  Can't be used until activated

  "delay" - Will actually fire this many seconds after being used
  "wait" - Cannot be fired again until this many seconds after the last time it was used
*/
void target_relay_use_go(gentity_t* self)
{
	G_ActivateBehavior(self, BSET_USE);

	if (self->spawnflags & 4)
	{
		gentity_t* ent = G_PickTarget(self->target);
		if (ent && ent->e_UseFunc != useF_NULL)
		{
			// e_UseFunc check can be omitted
			GEntity_UseFunc(ent, self, self->activator);
		}
		return;
	}

	G_UseTargets(self, self->activator);
}

void target_relay_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	if (self->spawnflags & 1 && activator->client)
	{
		//&& activator->client->ps.persistant[PERS_TEAM] != TEAM_RED ) {
		return;
	}

	if (self->spawnflags & 2 && activator->client)
	{
		//&& activator->client->ps.persistant[PERS_TEAM] != TEAM_BLUE ) {
		return;
	}

	if (self->svFlags & SVF_INACTIVE)
	{
		//set by target_deactivate
		return;
	}

	if (self->painDebounceTime > level.time)
	{
		return;
	}

	G_SetEnemy(self, other);
	self->activator = activator;

	if (self->delay)
	{
		self->e_ThinkFunc = thinkF_target_relay_use_go;
		self->nextthink = level.time + self->delay;
		return;
	}

	target_relay_use_go(self);

	if (self->wait < 0)
	{
		self->e_UseFunc = useF_NULL;
	}
	else
	{
		self->painDebounceTime = level.time + self->wait;
	}
}

void SP_target_relay(gentity_t* self)
{
	self->e_UseFunc = useF_target_relay_use;
	self->wait *= 1000;
	self->delay *= 1000;
	if (self->spawnflags & 128)
	{
		self->svFlags |= SVF_INACTIVE;
	}
}

//==========================================================

extern void CGCam_Fade(vec4_t source, vec4_t dest, float duration);
#else
	self->use = target_teleporter_use;
}

//==========================================================

/*QUAKED target_relay (.5 .5 .5) (-8 -8 -8) (8 8 8) RED_ONLY BLUE_ONLY RANDOM x x x x INACTIVE
This doesn't perform any actions except fire its targets.
The activator can be forced to be from a certain team.
if RANDOM is checked, only one of the targets will be fired, not all of them

  INACTIVE  Can't be used until activated

wait - set to -1 to use it only once
*/
void target_relay_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	if (self->spawnflags & 1 && activator->client
		&& activator->client->sess.sessionTeam != TEAM_RED)
	{
		return;
	}
	if (self->spawnflags & 2 && activator->client
		&& activator->client->sess.sessionTeam != TEAM_BLUE)
	{
		return;
	}

	if (self->flags & FL_INACTIVE)
	{
		//set by target_deactivate
		return;
	}

	const qboolean ranscript = G_ActivateBehavior(self, BSET_USE);
	if (self->wait == -1)
	{
		//never use again
		if (ranscript)
		{
			//crap, can't remove!
			self->use = NULL;
		}
		else
		{
			//remove
			self->think = G_FreeEntity;
			self->nextthink = level.time + FRAMETIME;
		}
	}
	if (self->spawnflags & 4)
	{
		gentity_t* ent = G_PickTarget(self->target);
		if (ent && ent->use)
		{
			GlobalUse(ent, self, activator);
		}
		return;
	}
	G_UseTargets(self, activator);
}

void SP_target_relay(gentity_t* self)
{
	self->use = target_relay_use;
	if (self->spawnflags & 128)
	{
		self->flags |= FL_INACTIVE;
	}
}
#endif

/*QUAKED target_kill (.5 .5 .5) (-8 -8 -8) (8 8 8) FALLING ELECTRICAL
Kills the activator.
*/
void target_kill_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	G_ActivateBehavior(self, BSET_USE);

#ifdef SP_GAME
	if (self->spawnflags & 1)
	{
		//falling death
		G_Damage(activator, nullptr, nullptr, nullptr, nullptr, 100000, DAMAGE_NO_PROTECTION, MOD_FALLING);

		if (!activator->s.number && activator->health <= 0)
		{
			float src[4] = { 0, 0, 0, 0 }, dst[4] = { 0, 0, 0, 1 };
			CGCam_Fade(src, dst, 10000);
		}
	}
	else if (self->spawnflags & 2) // electrical
	{
#else
	if (!activator)
	{
		return;
	}

	if (level.gametype == GT_SINGLE_PLAYER)
	{
		// missions: SP's kinds of death (ns_hideout's and ns_streets' electric traps and pit)
		if (self->spawnflags & 1) // FALLING
		{
			G_Damage(activator, self, self, NULL, NULL, 100000, DAMAGE_NO_PROTECTION, MOD_FALLING);
			return;
		}
		if (self->spawnflags & 2) // ELECTRICAL
		{
#endif
		G_Damage(activator, NULL, NULL, NULL, NULL, 100000, DAMAGE_NO_PROTECTION, MOD_ELECTROCUTE);

		if (activator->client)
		{
#ifdef SP_GAME
			activator->s.powerups |= 1 << PW_SHOCKED;
			activator->client->ps.powerups[PW_SHOCKED] = level.time + 4000;
		}
	}
	else
	{
		G_Damage(activator, nullptr, nullptr, nullptr, nullptr, 100000, DAMAGE_NO_PROTECTION, MOD_UNKNOWN);
	}
}

void SP_target_kill(gentity_t* self)
{
	self->e_UseFunc = useF_target_kill_use;
#else
				activator->client->ps.electrifyTime = level.time + 4000;
			}
			return;
		}
	}

	G_Damage(activator, NULL, NULL, NULL, NULL, 100000, DAMAGE_NO_PROTECTION, MOD_TELEFRAG);
}

void SP_target_kill(gentity_t* self)
{
	self->use = target_kill_use;
#endif
}

/*QUAKED target_position (0 0.5 0) (-4 -4 -4) (4 4 4)
Used as a positional target for in-game calculation, like jumppad targets.
info_notnull does the same thing
*/
void SP_target_position(gentity_t* self)
{
	G_SetOrigin(self, self->s.origin);
}

#ifdef SP_GAME
//static -slc
void target_location_linkup(gentity_t* ent)
{
	int i = 0;

	if (level.locationLinked)
		return;

	level.locationLinked = qtrue;

	level.locationHead = nullptr;

	for (i = 0, ent = g_entities; i < globals.num_entities; i++, ent++)
	{
		if (ent->classname && !Q_stricmp(ent->classname, "target_location"))
		{
			ent->nextTrain = level.locationHead;
			level.locationHead = ent;
		}
	}

	// All linked together now
}

/*QUAKED target_location (0 0.5 0) (-8 -8 -8) (8 8 8)
Set "message" to the name of this location.
Set "count" to 0-7 for color.
0:white 1:red 2:green 3:yellow 4:blue 5:cyan 6:magenta 7:white

Closest target_location in sight used for the location, if none
in site, closest in distance
*/
void SP_target_location(gentity_t* self)
{
	self->e_ThinkFunc = thinkF_target_location_linkup;
	self->nextthink = level.time + 1000; // Let them all spawn first

	G_SetOrigin(self, self->s.origin);
}
#else
/*QUAKED target_location (0 0.5 0) (-8 -8 -8) (8 8 8)
Set "message" to the name of this location.
Set "count" to 0-7 for color.
0:white 1:red 2:green 3:yellow 4:blue 5:cyan 6:magenta 7:white

Closest target_location in sight used for the location, if none
in site, closest in distance
*/
void SP_target_location(gentity_t* self)
{
	if (self->targetname && self->targetname[0])
	{
		SP_target_position(self);
		return;
	}
	static qboolean didwarn = qfalse;
	if (!self->message)
	{
		trap->Print("target_location with no message at %s\n", vtos(self->s.origin));
		G_FreeEntity(self);
		return;
	}

	if (level.locations.num >= MAX_LOCATIONS)
	{
		if (!didwarn)
		{
			trap->Print("Maximum target_locations hit (%d)! Remaining locations will be removed.\n", MAX_LOCATIONS);
			didwarn = qtrue;
		}
		G_FreeEntity(self);
		return;
	}

	VectorCopy(self->s.origin, level.locations.data[level.locations.num].origin);
	Q_strncpyz(level.locations.data[level.locations.num].message, self->message,
		sizeof level.locations.data[level.locations.num].message);
	level.locations.data[level.locations.num].count = Com_Clampi(0, 7, self->count);

	level.locations.num++;

	G_FreeEntity(self);
}

/*QUAKED target_counter (1.0 0 0) (-4 -4 -4) (4 4 4) x x x x x x x INACTIVE
Acts as an intermediary for an action that takes multiple inputs.

INACTIVE cannot be used until used by a target_activate

target2 - what the counter should fire each time it's incremented and does NOT reach it's count

After the counter has been triggered "count" times (default 2), it will fire all of it's targets and remove itself.

bounceCount - number of times the counter should reset to it's full count when it's done
*/
extern void G_DebugPrint(int level, const char* format, ...);
#endif

//===NEW===================================================================

/*QUAKED target_counter (1.0 0 0) (-4 -4 -4) (4 4 4) x x x x x x x INACTIVE
Acts as an intermediary for an action that takes multiple inputs.

INACTIVE cannot be used until used by a target_activate

target2 - what the counter should fire each time it's incremented and does NOT reach it's count

After the counter has been triggered "count" times (default 2), it will fire all of it's targets and remove itself.

bounceCount - number of times the counter should reset to it's full count when it's done
*/

void target_counter_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	if (self->count == 0)
	{
		return;
	}

	//gi.Printf("target_counter %s used by %s, entnum %d\n", self->targetname, activator->targetname, activator->s.number );
	self->count--;

	if (activator)
	{
#ifdef SP_GAME
		Quake3Game()->DebugPrint(IGameInterface::WL_VERBOSE, "target_counter %s used by %s (%d/%d)\n", self->targetname,
			activator->targetname, self->max_health - self->count, self->max_health);
#else
		G_DebugPrint(WL_VERBOSE, "target_counter %s used by %s (%d/%d)\n", self->targetname, activator->targetname,
			self->genericValue1 - self->count, self->genericValue1);
#endif
	}

	if (self->count)
	{
		if (self->target2)
		{
			//gi.Printf("target_counter %s firing target2 from %s, entnum %d\n", self->targetname, activator->targetname, activator->s.number );
			G_UseTargets2(self, activator, self->target2);
		}
		return;
	}

	G_ActivateBehavior(self, BSET_USE);

	if (self->spawnflags & 128)
	{
#ifdef SP_GAME
		self->svFlags |= SVF_INACTIVE;
#else
		self->flags |= FL_INACTIVE;
#endif
	}

	self->activator = activator;
	G_UseTargets(self, activator);

	if (self->count == 0)
	{
		if (self->bounceCount == 0)
		{
			return;
		}
#ifdef SP_GAME
		self->count = self->max_health;
#else
		self->count = self->genericValue1;
#endif
		if (self->bounceCount > 0)
		{
			//-1 means bounce back forever
			self->bounceCount--;
		}
	}
}

void SP_target_counter(gentity_t* self)
{
	self->wait = -1;
	if (!self->count)
	{
		self->count = 2;
	}
	//if ( self->bounceCount > 0 )//let's always set this anyway
	{
		//we will reset when we use up our count, remember our initial count
#ifdef SP_GAME
		self->max_health = self->count;
	}

	self->e_UseFunc = useF_target_counter_use;
#else
		self->genericValue1 = self->count;
	}

	self->use = target_counter_use;
#endif
}

/*QUAKED target_random (.5 .5 .5) (-4 -4 -4) (4 4 4) USEONCE
Randomly fires off only one of it's targets each time used

USEONCE	set to never fire again
*/

void target_random_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	int t_count = 0;
	gentity_t* t = NULL;

	//gi.Printf("target_random %s used by %s (entnum %d)\n", self->targetname, activator->targetname, activator->s.number );
	G_ActivateBehavior(self, BSET_USE);

	if (self->spawnflags & 1)
	{
#ifdef SP_GAME
		self->e_UseFunc = useF_NULL;
#else
		self->use = 0;
#endif
	}

	while ((t = G_Find(t, FOFS(targetname), self->target)) != NULL)
	{
		if (t != self)
		{
			t_count++;
		}
	}

	if (!t_count)
	{
		return;
	}

	if (t_count == 1)
	{
		G_UseTargets(self, activator);
		return;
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

		if (t == self)
		{
			//				gi.Printf ("WARNING: Entity used itself.\n");
		}
		else if (t_count == pick)
		{
#ifdef SP_GAME
			if (t->e_UseFunc != useF_NULL) // check can be omitted
			{
				GEntity_UseFunc(t, self, activator);
				return;
			}
		}

		if (!self->inuse)
		{
			gi.Printf("entity was removed while using targets\n");
#else
			if (t->use != NULL) // check can be omitted
			{
				GlobalUse(t, self, activator);
				return;
			}
		}

		if (!self->inuse)
		{
			Com_Printf("entity was removed while using targets\n");
#endif
			return;
		}
	}
}

void SP_target_random(gentity_t* self)
{
#ifdef SP_GAME
	self->e_UseFunc = useF_target_random_use;
}

int numNewICARUSEnts = 0;
#else
	self->use = target_random_use;
}

int numNewICARUSEnts = 0;

extern qboolean G_MissionReplayBlocksScript(const char* script);
extern const char* G_MissionCutsceneSeen(void);

// Missions: the last script a target_scriptrunner ran on each entity (its activator), so a cutscene that script starts
// can be told apart (g_ICARUScb.c G_MissionCutsceneMessage)
static char missionScriptRun[MAX_GENTITIES][MAX_QPATH];
static int missionScriptRunLevel[MAX_GENTITIES];
// ... and the ones started in this frame on any entity (2026-12-12: a cutscene's camera comes on in an affect block on
// another entity - t2_dpred's end_intro1, run on npc_fakeplayer4, turns it on on Rax, after its use of a switch has
// started that one's script)
#define MISSION_SCRIPTS_NOW	8
static char missionScriptNow[MISSION_SCRIPTS_NOW][MAX_QPATH];
static int missionScriptsNow, missionScriptNowTime = -1, missionScriptNowLevel = -1;

void G_MissionNoteScript(const int entNum, const char* script)
{
	if (entNum < 0 || entNum >= MAX_GENTITIES || !script)
	{
		return;
	}
	Q_strncpyz(missionScriptRun[entNum], script, sizeof missionScriptRun[entNum]);
	missionScriptRunLevel[entNum] = level.startTime;
	if (missionScriptNowTime != level.time || missionScriptNowLevel != level.startTime)
	{
		missionScriptsNow = 0;
		missionScriptNowTime = level.time;
		missionScriptNowLevel = level.startTime;
	}
	if (missionScriptsNow < MISSION_SCRIPTS_NOW)
	{
		Q_strncpyz(missionScriptNow[missionScriptsNow++], script, sizeof missionScriptNow[0]);
	}
}

// the n-th script started in this very frame, on any entity, the last one first ("" if none)
const char* G_MissionScriptStartedNow(const int n)
{
	if (missionScriptNowTime != level.time || missionScriptNowLevel != level.startTime || n < 0 || n >= missionScriptsNow)
	{
		return "";
	}
	return missionScriptNow[missionScriptsNow - 1 - n];
}

const char* G_MissionScriptRunOn(const int entNum)
{
	if (entNum < 0 || entNum >= MAX_GENTITIES || missionScriptRunLevel[entNum] != level.startTime)
	{
		return "";
	}
	return missionScriptRun[entNum];
}
#endif

void scriptrunner_run(gentity_t* ent)
{
	if (ent->count != -1)
	{
		if (ent->count <= 0)
		{
#ifdef SP_GAME
			ent->e_UseFunc = useF_NULL;
#else
			ent->use = 0;
#endif
			ent->behaviorSet[BSET_USE] = NULL;
			return;
		}
		--ent->count;
	}

	if (ent->behaviorSet[BSET_USE])
	{
		if (ent->spawnflags & 1)
		{
			if (!ent->activator)
			{
#ifdef SP_GAME
				Quake3Game()->DebugPrint(IGameInterface::WL_ERROR,
					"target_scriptrunner tried to run on invalid entity!\n");
				return;
			}

			if (ent->activator->m_iIcarusID == IIcarusInterface::ICARUS_INVALID)
			{
#else
				if (developer.integer)
				{
					Com_Printf("target_scriptrunner tried to run on invalid entity!\n");
				}
				return;
			}

			if (!trap->ICARUS_IsInitialized(ent->s.number))
			{
#endif
				//Need to be initialized through ICARUS
				if (!ent->activator->script_targetname || !ent->activator->script_targetname[0])
				{
					//We don't have a script_targetname, so create a new one
					ent->activator->script_targetname = va("newICARUSEnt%d", numNewICARUSEnts++);
				}

#ifdef SP_GAME
				if (Quake3Game()->ValidEntity(ent->activator))
				{
					Quake3Game()->InitEntity(ent->activator);
				}
				else
				{
					Quake3Game()->DebugPrint(IGameInterface::WL_ERROR,
						"target_scriptrunner tried to run on invalid ICARUS activator!\n");
					return;
				}
			}

			Quake3Game()->DebugPrint(IGameInterface::WL_VERBOSE, "target_scriptrunner running %s on activator %s\n",
				ent->behaviorSet[BSET_USE], ent->activator->targetname);

			Quake3Game()->RunScript(ent->activator, ent->behaviorSet[BSET_USE]);
		}
		else
		{
			if (ent->activator)
			{
				Quake3Game()->DebugPrint(IGameInterface::WL_VERBOSE, "target_scriptrunner %s used by %s\n",
					ent->targetname, ent->activator->targetname);
#else
				if (trap->ICARUS_ValidEnt((sharedEntity_t*)ent->activator))
				{
					trap->ICARUS_InitEnt((sharedEntity_t*)ent->activator);
				}
				else
				{
					if (developer.integer)
					{
						Com_Printf("target_scriptrunner tried to run on invalid ICARUS activator!\n");
					}
					return;
				}
			}

			if (developer.integer)
			{
				Com_Printf("target_scriptrunner running %s on activator %s\n", ent->behaviorSet[BSET_USE],
					ent->activator->targetname);
			}

			G_MissionNoteScript(ent->activator->s.number, ent->behaviorSet[BSET_USE]);
			if (G_MissionReplayBlocksScript(ent->behaviorSet[BSET_USE]))
			{
				return; // (Missions: a replayed map's first cutscene does not run again, g_ICARUScb.c)
			}

			// make the code handle the case of the scripts directory already being given (MP's or SP's, g_ICARUScb.c)
			trap->ICARUS_RunScript((sharedEntity_t*)ent->activator, G_ScriptFileName(ent->behaviorSet[BSET_USE]));
		}
		else
		{
			if (developer.integer && ent->activator)
			{
				Com_Printf("target_scriptrunner %s used by %s\n", ent->targetname, ent->activator->targetname);
#endif
			}
			G_ActivateBehavior(ent, BSET_USE);
		}
	}

	if (ent->wait)
	{
		ent->nextthink = level.time + ent->wait;
	}
}

#ifndef SP_GAME
extern void G_MissionNoteScriptUser(const gentity_t* activator); // g_ICARUScb.c
#endif

void target_scriptrunner_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
#ifndef SP_GAME
	G_MissionNoteScriptUser(activator); // (2026-12-17: whose press the script's "player" is, Q3_SetViewEntity)
#endif
	if (self->nextthink > level.time)
	{
		return;
	}

	self->activator = activator;
#ifdef SP_GAME
	G_SetEnemy(self, other);
	if (self->delay)
	{
		//delay before firing scriptrunner
		self->e_ThinkFunc = thinkF_scriptrunner_run;
#else
	self->enemy = other;
	if (self->delay)
	{
		//delay before firing scriptrunner
		self->think = scriptrunner_run;
#endif
		self->nextthink = level.time + self->delay;
	}
	else
	{
		scriptrunner_run(self);
	}
}

/*QUAKED target_scriptrunner (1 0 0) (-4 -4 -4) (4 4 4) runonactivator x x x x x x INACTIVE
--- SPAWNFLAGS ---
runonactivator - Will run the script on the entity that used this or tripped the trigger that used this
INACTIVE - start off

----- KEYS ------
Usescript - Script to run when used
count - how many times to run, -1 = infinite.  Default is once
wait - can't be used again in this amount of seconds (Default is 1 second if it's multiple-use)
delay - how long to wait after use to run script

*/
void SP_target_scriptrunner(gentity_t* self)
{
#ifdef SP_GAME
	if (!self->behaviorSet[BSET_USE])
	{
		gi.Printf(S_COLOR_RED "SP_target_scriptrunner %s has no USESCRIPT\n", self->targetname);
	}
	if (self->spawnflags & 128)
	{
		self->svFlags |= SVF_INACTIVE;
#else
	float v = 0.0f;
	if (self->spawnflags & 128)
	{
		self->flags |= FL_INACTIVE;
#endif
	}

	if (!self->count)
	{
		self->count = 1; //default 1 use only
	}
#ifdef SP_GAME
	/*
	else if ( !self->wait )
	{
		self->wait = 1;//default wait of 1 sec
	}
	*/
	// FIXME: this is a hack... because delay is read in as an int, so I'm bypassing that because it's too late in the project to change it and I want to be able to set less than a second delays
	// no one should be setting a radius on a scriptrunner, if they are this would be bad, take this out for the next project
	self->radius = 0.0f;
	G_SpawnFloat("delay", "0", &self->radius);
	self->delay = self->radius * 1000; //sec to ms
#else
	// FIXME: this is a hack... because delay is read in as an int, so I'm bypassing that because it's too late in the project to change it and I want to be able to set less than a second delays
	// no one should be setting a radius on a scriptrunner, if they are this would be bad, take this out for the next project
	v = 0.0f;
	G_SpawnFloat("delay", "0", &v);
	self->delay = v * 1000; //sec to ms
#endif
	self->wait *= 1000; //sec to ms

	G_SetOrigin(self, self->s.origin);
#ifdef SP_GAME
	self->e_UseFunc = useF_target_scriptrunner_use;
}

void target_gravity_change_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	G_ActivateBehavior(self, BSET_USE);

	if (self->spawnflags & 1)
	{
		gi.cvar_set("g_gravity", va("%f", self->speed));
	}
	else if (activator->client)
	{
		const int grav = floor(self->speed);
		/*
		if ( activator->client->ps.gravity != grav )
		{
			gi.Printf("%s gravity changed to %d\n", activator->targetname, grav );
		}
		*/
		activator->client->ps.gravity = grav;
		activator->svFlags |= SVF_CUSTOM_GRAVITY;
		//FIXME: need a way to set this back to normal?
	}
}
#else
	self->use = target_scriptrunner_use;
}
static void target_gravity_change_use(gentity_t* self, gentity_t* other, gentity_t* activator);
#endif

/*QUAKED target_friction_change (1 0 0) (-4 -4 -4) (4 4 4)

"friction" Normal = 6, Valid range 0 - 10

*/
void target_friction_change_use(gentity_t* self, gentity_t* other, const gentity_t* activator)
{
	G_ActivateBehavior(self, BSET_USE);

	if (self->spawnflags & 1)
	{
		//FIXME - make a global?
		//gi.Cvar_Set("g_friction", va("%d", self->health));
	}
	else if (activator && activator->client)
	{
		activator->client->ps.friction = SHR_FRICTION_TO_PS(self->health);
	}
}

void SP_target_friction_change(gentity_t* self)
{
	G_SpawnInt("friction", "0", &self->health);
	G_SetOrigin(self, self->s.origin);
	SHR_SET_USE(self, target_friction_change_use);
}

/*QUAKED target_change_parm (1 0 0) (-4 -4 -4) (4 4 4)
Copies any parms set on this ent to the entity that  fired the trigger/button/whatever that uses this
parm1 - parm16
*/
void Q3_SetParm(int entID, int parmNum, const char* parmValue);

void target_change_parm_use(const gentity_t* self, gentity_t* other, const gentity_t* activator)
{
	if (!activator || !self || !self->parms)
	{
		return;
	}

	//FIXME: call capyparms
	for (int parmNum = 0; parmNum < MAX_PARMS; parmNum++)
	{
		if (self->parms->parm[parmNum][0])
		{
			Q3_SetParm(activator->s.number, parmNum, self->parms->parm[parmNum]);
		}
	}
}

void SP_target_change_parm(gentity_t* self)
{
	if (!self->parms)
	{
		//ERROR!
		return;
	}
	G_SetOrigin(self, self->s.origin);
	SHR_SET_USE(self, target_change_parm_use);
}

/*QUAKED target_gravity_change (1 0 0) (-4 -4 -4) (4 4 4) GLOBAL

"gravity" - Normal = 800, Valid range: any

GLOBAL - Apply to entire world, not just the activator
*/
void SP_target_gravity_change(gentity_t* self)
{
	G_SetOrigin(self, self->s.origin);
	G_SpawnFloat("gravity", "0", &self->speed);
#ifdef SP_GAME
	self->e_UseFunc = useF_target_gravity_change_use;
}

static void set_mission_stats_cvars()
{
	char text[1024] = { 0 };

	//we'll assume that the activator is the player
	const gclient_t* const client = &level.clients[0];

	if (!client)
	{
		return;
	}

	gi.cvar_set("ui_stats_enemieskilled", va("%d", client->sess.missionStats.enemiesKilled)); //pass this on to the menu

	if (cg_entities[0].gent->client->sess.missionStats.totalSecrets)
	{
		cgi_SP_GetStringTextString("SP_INGAME_SECRETAREAS_OF", text, sizeof text);
		gi.cvar_set("ui_stats_secretsfound", va("%d %s %d",
			cg_entities[0].gent->client->sess.missionStats.secretsFound,
			text,
			cg_entities[0].gent->client->sess.missionStats.totalSecrets));
	}
	else // Setting ui_stats_secretsfound to 0 will hide the text on screen
	{
		gi.cvar_set("ui_stats_secretsfound", "0");
	}

	// Find the favorite weapon
	int wpn = 0;
	int max_wpn = cg_entities[0].gent->client->sess.missionStats.weaponUsed[0];
	for (int i = 1; i < MISSION_STATS_WEAPONS; i++)
	{
		if (cg_entities[0].gent->client->sess.missionStats.weaponUsed[i] > max_wpn)
		{
			max_wpn = cg_entities[0].gent->client->sess.missionStats.weaponUsed[i];
			wpn = i;
		}
	}

	if (wpn)
	{
		const gitem_t* wItem = FindItemForWeapon(static_cast<weapon_t>(wpn));
		cgi_SP_GetStringTextString(va("SP_INGAME_%s", wItem->classname), text, sizeof text);
		gi.cvar_set("ui_stats_fave", va("%s", text)); //pass this on to the menu
	}

	gi.cvar_set("ui_stats_shots", va("%d", client->sess.missionStats.shotsFired)); //pass this on to the menu

	gi.cvar_set("ui_stats_hits", va("%d", client->sess.missionStats.hits)); //pass this on to the menu

	const float percent = cg_entities[0].gent->client->sess.missionStats.shotsFired
		? 100.0f * static_cast<float>(cg_entities[0].gent->client->sess.missionStats.hits) /
		cg_entities[0].gent->client->sess.missionStats.shotsFired
		: 0;
	gi.cvar_set("ui_stats_accuracy", va("%.2f%%", percent)); //pass this on to the menu

	gi.cvar_set("ui_stats_thrown", va("%d", client->sess.missionStats.saberThrownCnt)); //pass this on to the menu

	gi.cvar_set("ui_stats_blocks", va("%d", client->sess.missionStats.saberBlocksCnt));
	gi.cvar_set("ui_stats_legattacks", va("%d", client->sess.missionStats.legAttacksCnt));
	gi.cvar_set("ui_stats_armattacks", va("%d", client->sess.missionStats.armAttacksCnt));
	gi.cvar_set("ui_stats_bodyattacks", va("%d", client->sess.missionStats.torsoAttacksCnt));

	gi.cvar_set("ui_stats_absorb", va("%d", client->sess.missionStats.forceUsed[FP_ABSORB]));
	gi.cvar_set("ui_stats_heal", va("%d", client->sess.missionStats.forceUsed[FP_HEAL]));
	gi.cvar_set("ui_stats_mindtrick", va("%d", client->sess.missionStats.forceUsed[FP_TELEPATHY]));
	gi.cvar_set("ui_stats_protect", va("%d", client->sess.missionStats.forceUsed[FP_PROTECT]));

	gi.cvar_set("ui_stats_jump", va("%d", client->sess.missionStats.forceUsed[FP_LEVITATION]));
	gi.cvar_set("ui_stats_pull", va("%d", client->sess.missionStats.forceUsed[FP_PULL]));
	gi.cvar_set("ui_stats_push", va("%d", client->sess.missionStats.forceUsed[FP_PUSH]));
	gi.cvar_set("ui_stats_sense", va("%d", client->sess.missionStats.forceUsed[FP_SEE]));
	gi.cvar_set("ui_stats_speed", va("%d", client->sess.missionStats.forceUsed[FP_SPEED]));
	gi.cvar_set("ui_stats_defense", va("%d", client->sess.missionStats.forceUsed[FP_SABER_DEFENSE]));
	gi.cvar_set("ui_stats_offense", va("%d", client->sess.missionStats.forceUsed[FP_SABER_OFFENSE]));
	gi.cvar_set("ui_stats_throw", va("%d", client->sess.missionStats.forceUsed[FP_SABERTHROW]));

	gi.cvar_set("ui_stats_drain", va("%d", client->sess.missionStats.forceUsed[FP_DRAIN]));
	gi.cvar_set("ui_stats_grip", va("%d", client->sess.missionStats.forceUsed[FP_GRIP]));
	gi.cvar_set("ui_stats_lightning", va("%d", client->sess.missionStats.forceUsed[FP_LIGHTNING]));
	gi.cvar_set("ui_stats_rage", va("%d", client->sess.missionStats.forceUsed[FP_RAGE]));
	gi.cvar_set("ui_stats_stasis", va("%d", client->sess.missionStats.forceUsed[FP_STASIS]));
	gi.cvar_set("ui_stats_destruction", va("%d", client->sess.missionStats.forceUsed[FP_DESTRUCTION]));
	gi.cvar_set("ui_stats_insanity", va("%d", client->sess.missionStats.forceUsed[FP_INSANITY]));

	gi.cvar_set("ui_stats_grasp", va("%d", client->sess.missionStats.forceUsed[FP_GRASP]));
	gi.cvar_set("ui_stats_repulse", va("%d", client->sess.missionStats.forceUsed[FP_REPULSE]));
	gi.cvar_set("ui_stats_lightning_strike", va("%d", client->sess.missionStats.forceUsed[FP_LIGHTNING_STRIKE]));
	gi.cvar_set("ui_stats_fear", va("%d", client->sess.missionStats.forceUsed[FP_FEAR]));
	gi.cvar_set("ui_stats_deadlysight", va("%d", client->sess.missionStats.forceUsed[FP_DEADLYSIGHT]));
	gi.cvar_set("ui_stats_blast", va("%d", client->sess.missionStats.forceUsed[FP_BLAST]));
	gi.cvar_set("ui_stats_blinding", va("%d", client->sess.missionStats.forceUsed[FP_BLINDING]));
	gi.cvar_set("ui_stats_projection", va("%d", client->sess.missionStats.forceUsed[FP_PROJECTION]));
}

#include "cgame/cg_media.h"	//access to cgs
extern void G_ChangeMap(const char* mapname, const char* spawntarget, qboolean hub); //g_utils
void target_level_change_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	G_ActivateBehavior(self, BSET_USE);

	if (self->message && !Q_stricmp("disconnect", self->message))
	{
		gi.SendConsoleCommand("disconnect\n");
	}
	else
	{
		G_ChangeMap(self->message, self->target, static_cast<qboolean>((self->spawnflags & 1) != 0));
	}
	if (self->count >= 0)
	{
		gi.cvar_set("tier_storyinfo", va("%i", self->count));
		if (level.mapname[0] == 't' && level.mapname[2] == '_'
			&& (level.mapname[1] == '1' || level.mapname[1] == '2' || level.mapname[1] == '3')
			)
		{
			char s[2048] = {};
			gi.Cvar_VariableStringBuffer("tiers_complete", s, sizeof s); //get the current list
			if (*s)
			{
				gi.cvar_set("tiers_complete", va("%s %s", s, level.mapname)); //strcat this level into the existing list
			}
			else
			{
				gi.cvar_set("tiers_complete", level.mapname); //set this level into the list
			}
		}
		if (self->noise_index)
		{
			cgi_S_StopSounds();
			cgi_S_StartSound(nullptr, 0, CHAN_VOICE, cgs.sound_precache[self->noise_index]);
		}
	}
	//if (self->spawnflags & 2)	//HIDEINFO
	//{
	//	gi.cvar_set("cg_missionstatusscreen", "0");
	//}
	//else
	//{
	//	gi.cvar_set("cg_missionstatusscreen", "1");	//turn it on!
	//}

	set_mission_stats_cvars();
}

/*QUAKED target_level_change (1 0 0) (-4 -4 -4) (4 4 4) HUB NO_STORYSOUND
HUB - Will save the current map's status and load the next map with any saved status it may have
NO_STORYSOUND - will not play storyinfo wav file, even if you '++' or set tier_storyinfo

"mapname" - Name of map to change to or "+menuname" to launch a menu instead
"target" - Name of spawnpoint to start at in the new map
"tier_storyinfo" - integer to set cvar or "++" to just increment
"storyhead"	 - which head to show on menu [luke, kyle, or prot]
"saber_menu" - integer to set cvar for menu
"weapon_menu" - integer to set cvar for ingame weapon menu
*/
void SP_target_level_change(gentity_t* self)
{
	if (!self->message)
	{
		G_Error("target_level_change with no mapname!\n");
	}

	char* s = nullptr;
	if (G_SpawnString("tier_storyinfo", "", &s))
	{
		if (*s == '+')
		{
			self->noise_index = G_SoundIndex(va("sound/chars/tiervictory/%s.mp3", level.mapname));
			self->count = gi.Cvar_VariableIntegerValue("tier_storyinfo") + 1;
			G_SoundIndex(va("sound/chars/storyinfo/%d.mp3", self->count)); //cache for menu
		}
		else
		{
			self->count = atoi(s);
			if (!(self->spawnflags & 2))
			{
				self->noise_index = G_SoundIndex(va("sound/chars/storyinfo/%d.mp3", self->count));
			}
		}

		if (G_SpawnString("storyhead", "", &s))
		{
			//[luke, kyle, or prot]
			gi.cvar_set("storyhead", s); //pass this on to the menu
		}
		else
		{
			//show head based on mapname
			gi.cvar_set("storyhead", level.mapname); //pass this on to the menu
		}
	}
	if (G_SpawnString("saber_menu", "", &s))
	{
		gi.cvar_set("saber_menu", s); //pass this on to the menu
	}

	if (G_SpawnString("weapon_menu", "1", &s))
	{
		gi.cvar_set("weapon_menu", s); //pass this on to the menu
	}
	else
	{
		gi.cvar_set("weapon_menu", "0"); //pass this on to the menu
	}

	G_SetOrigin(self, self->s.origin);
	self->e_UseFunc = useF_target_level_change_use;
}

#else
	self->use = target_gravity_change_use;
}

extern void trigger_push_net(gentity_t* self);

static void G_SetActiveState(const char* targetstring, const qboolean act_state)
{
	gentity_t* target = NULL;
	while (NULL != (target = G_Find(target, FOFS(targetname), targetstring)))
	{
		target->flags = act_state ? target->flags & ~FL_INACTIVE : target->flags | FL_INACTIVE;
		if (target->s.eType == ET_PUSH_TRIGGER)
		{
			trigger_push_net(target); // (the client predicts only a push trigger that is on, g_trigger.c)
		}
	}
}

#define ACT_ACTIVE		qtrue
#define ACT_INACTIVE	qfalse

void target_activate_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	G_ActivateBehavior(self, BSET_USE);

	G_SetActiveState(self->target, ACT_ACTIVE);
}

void target_deactivate_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	G_ActivateBehavior(self, BSET_USE);

	G_SetActiveState(self->target, ACT_INACTIVE);
}

//FIXME: make these apply to doors, etc too?
/*QUAKED target_activate (1 0 0) (-4 -4 -4) (4 4 4)
Will set the target(s) to be usable/triggerable
*/
void SP_target_activate(gentity_t* self)
{
	G_SetOrigin(self, self->s.origin);
	self->use = target_activate_use;
}

/*QUAKED target_deactivate (1 0 0) (-4 -4 -4) (4 4 4)
Will set the target(s) to be non-usable/triggerable
*/
void SP_target_deactivate(gentity_t* self)
{
	G_SetOrigin(self, self->s.origin);
	self->use = target_deactivate_use;
}

extern void ExitLevel(void);

/*
-------------------------
Missions (GT_SINGLE_PLAYER): the campaign goes on from map to map (DH 2026-11-02)

A target_level_change always goes to the next map (g_autoMapCycle is not looked at). A "+menu" mapname (the SP mission
select / tier menus of Jedi Academy) is never opened: the next map comes from ext_data/mission_order.dat, a line
"<map> <next map> [spawn target]" per map, which also overrides any other map change it lists. The spawn target (the
entity's "target", as SP's G_ChangeMap) is kept in g_missionSpawnTarget / g_missionSpawnMap, and each player who came
along starts the new map there (G_MissionSpawnPoint). Each player's loadout (weapons, ammo, force powers, health,
armor, items) goes along in the cvar g_missionLoadout<client slot> and is given back on his first spawn on the new map
(G_MissionApplyLoadout), bots too. Not on a respawn after a death.
-------------------------
*/
#define MISSION_ORDER_FILE		"ext_data/mission_order.dat"
#define MISSION_ORDER_MAXSIZE	8192
#define MISSION_LOADOUT_CVAR	"g_missionLoadout%i"

extern qboolean SPSpawnpointCheck(vec3_t spawnloc);
qboolean CheckforGoodSpawnPoint(vec3_t location, qboolean playersolidcheck);

// the next map (and spawn target) for this map in the mission order file; qfalse if the file does not list it
static qboolean G_MissionOrderNext(const char* mapname, char* next, const int nextSize, char* spawnTarget,
	const int targetSize)
{
	static char buf[MISSION_ORDER_MAXSIZE];
	fileHandle_t f = 0;
	const int len = trap->FS_Open(MISSION_ORDER_FILE, &f, FS_READ);

	next[0] = 0;
	spawnTarget[0] = 0;
	if (!f)
	{
		return qfalse;
	}
	if (len <= 0 || len >= (int)sizeof buf)
	{
		trap->FS_Close(f);
		Com_Printf(S_COLOR_YELLOW "Missions: %s is empty or too big\n", MISSION_ORDER_FILE);
		return qfalse;
	}
	trap->FS_Read(buf, len, f);
	buf[len] = 0;
	trap->FS_Close(f);

	const char* p = buf;
	while (1)
	{
		const char* token = COM_ParseExt(&p, qtrue);
		if (!token[0])
		{
			return qfalse;
		}
		if (Q_stricmp(token, mapname))
		{
			SkipRestOfLine(&p);
			continue;
		}
		token = COM_ParseExt(&p, qfalse);
		Q_strncpyz(next, token, nextSize);
		token = COM_ParseExt(&p, qfalse);
		Q_strncpyz(spawnTarget, token, targetSize);
		return next[0] ? qtrue : qfalse;
	}
}

// a player in the game (not a spectator), whose loadout goes along / is saved
static qboolean G_MissionInGame(const gentity_t* ent)
{
	return ent->inuse && ent->client && ent->client->pers.connected == CON_CONNECTED
		&& ent->client->sess.sessionTeam != TEAM_SPECTATOR ? qtrue : qfalse;
}

// a player's loadout as text: <map> weapons weapons2 forceKnown health armor items item weapon ammo... forceLevels...
static void G_MissionLoadoutString(const gentity_t* ent, const char* map, char* buf, const int bufSize)
{
	const playerState_t* ps = &ent->client->ps;
	Q_strncpyz(buf, va("%s %i %i %i %i %i %i %i %i", map, ps->stats[STAT_WEAPONS], ps->stats[STAT_WEAPONS2],
		ps->fd.forcePowersKnown, ent->health > 0 ? ent->health : 0, ps->stats[STAT_ARMOR],
		ps->stats[STAT_HOLDABLE_ITEMS], ps->stats[STAT_HOLDABLE_ITEM], ps->weapon), bufSize);
	for (int a = 0; a < AMMO_MAX; a++)
	{
		Q_strcat(buf, bufSize, va(" %i", ps->ammo[a]));
	}
	for (int fp = 0; fp < NUM_FORCE_POWERS; fp++)
	{
		Q_strcat(buf, bufSize, va(" %i", ps->fd.forcePowerLevel[fp]));
	}
}

// each player's loadout goes along to the next map (given back by G_MissionApplyLoadout)
static void G_MissionSaveLoadouts(const char* nextMap)
{
	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		const gentity_t* ent = &g_entities[i];
		char buf[MAX_CVAR_VALUE_STRING] = { 0 };

		if (!G_MissionInGame(ent))
		{
			trap->Cvar_Set(va(MISSION_LOADOUT_CVAR, i), "");
			continue;
		}
		G_MissionLoadoutString(ent, nextMap, buf, sizeof buf);
		trap->Cvar_Set(va(MISSION_LOADOUT_CVAR, i), buf);
	}
}

/*
-------------------------
Missions checkpoints (DH 2026-11-02, Phase 3)

One save per campaign in the mod's home folder: missions/<campaign>.sav (ja, jo, or the map name for other maps).
Written at every checkpoint (target_autosave) and at every level change: the map, the checkpoint spot (none: the map
start / the level change's spawn target), each player's loadout by client slot and the map's objectives. A checkpoint
restarts its map fresh at that spot (doors / kills before it are not replayed), each player with the loadout he had
there: when the mission fails (SET_MISSIONFAILED), when the whole team is down (only with g_missionTeamDownRestart 1;
by default, DH 2026-12-10, they respawn at the checkpoint and the world stays), or to continue a saved mission
(g_missionContinue 1 / ja / jo, then start any mission map). ICARUS variables are not saved: the map starts fresh, its
scripts set their own variables again.
-------------------------
*/
#define MISSION_SAVE_MAXSIZE	16384

extern int G_MissionObjectivesString(char* buf, int bufSize);
extern int G_MissionLightSide(void); // (the campaign's light side objective: g_ICARUScb.c)
extern void G_MissionLightSideCarry(const char* nextMap);
extern void G_MissionSetSide(int team, int enemy);

// the campaign a map belongs to: its save file's name
const char* G_MissionCampaign(const char* map)
{
	static const char* jaPrefix[] = { "academy", "hoth", "kor", "t1_", "t2_", "t3_", "taspir", "vjun", "yavin1", "yavin2", NULL };
	static const char* joMaps[] = { "kejim_post", "kejim_base", "artus_mine", "artus_detention", "artus_topside", "valley",
		"yavin_temple", "yavin_trial", "ns_streets", "ns_hideout", "ns_starpad", "bespin_undercity", "bespin_streets",
		"bespin_platform", "cairn_bay", "cairn_assembly", "cairn_reactor", "cairn_dock1", "doom_comm", "doom_detention",
		"doom_shields", "yavin_swamp", "yavin_canyon", "yavin_courtyard", "yavin_final", "demo", NULL };

	for (int i = 0; joMaps[i]; i++)
	{
		if (!Q_stricmp(map, joMaps[i]))
		{
			return "jo";
		}
	}
	for (int i = 0; jaPrefix[i]; i++)
	{
		if (!Q_stricmpn(map, jaPrefix[i], strlen(jaPrefix[i])))
		{
			return "ja";
		}
	}
	return map;
}

// the text of a campaign's save; qfalse if there is none
qboolean G_MissionSaveText(const char* campaign, char* buf, const int bufSize)
{
	fileHandle_t f = 0;
	const int len = trap->FS_Open(va("missions/%s.sav", campaign), &f, FS_READ);

	buf[0] = 0;
	if (!f)
	{
		return qfalse;
	}
	if (len > 0 && len < bufSize)
	{
		trap->FS_Read(buf, len, f);
		buf[len] = 0;
	}
	trap->FS_Close(f);
	return buf[0] ? qtrue : qfalse;
}

/*
-------------------------
Missions: the checkpoints of a map stay done (DH 2026-12-12, g_missionCheckpointState 1)

A checkpoint (target_autosave) saves once per map start: Use_Autosave takes its use away. A map that goes back to a
checkpoint starts fresh, so every checkpoint before it was there again: on t1_surprise the players come back in the
trigger of the second one (it saved again at once), and walking back over the first one moved the save back to it.
So the save names the checkpoints of its map reached so far ("reached x y z", the target_autosave's spot), and a map
start that goes back to that save takes their use away again (G_MissionCheckpointLevelStart). As SP, whose save has
them used.
-------------------------
*/
#define MISSION_MAX_REACHED	64

// the map's state at a checkpoint (g_missionstate.c)
extern qboolean G_MissionStateDefer(const vec3_t spot, float yaw);
extern void G_MissionStateWait(int msec);
extern void G_Shop_Revived(gentity_t* reviver); // g_pazaak.c
extern void G_MissionStateCancel(void);
extern void G_MissionStateRestore(const char* campaign, int id);

static vec3_t mission_reached[MISSION_MAX_REACHED]; // the target_autosave spots of this map reached so far
static int mission_numReached, mission_reachedLevel = -1; // (for the map start mission_reachedLevel)

static void G_MissionReachedClear(void)
{
	if (mission_reachedLevel != level.startTime)
	{
		mission_reachedLevel = level.startTime;
		mission_numReached = 0;
	}
}

static void G_MissionReachedAdd(const vec3_t spot)
{
	G_MissionReachedClear();
	for (int i = 0; i < mission_numReached; i++)
	{
		if (Distance(mission_reached[i], spot) < 1.0f)
		{
			return;
		}
	}
	if (mission_numReached < MISSION_MAX_REACHED)
	{
		VectorCopy(spot, mission_reached[mission_numReached]);
		mission_numReached++;
	}
}

// write the campaign save: the map, the checkpoint spot (hasSpot) or spawn target, the loadouts, the objectives;
// stateId: the map's state at this checkpoint (g_missionstate.c), 0 none
static void G_MissionWriteSave(const char* map, const qboolean hasSpot, const vec3_t spot, const float yaw,
	const char* target, const int stateId)
{
	static char buf[MISSION_SAVE_MAXSIZE];
	char mapname[MAX_QPATH] = { 0 }, loadout[MAX_CVAR_VALUE_STRING] = { 0 };
	fileHandle_t f = 0;

	if (level.gametype != GT_SINGLE_PLAYER)
	{
		return;
	}
	trap->Cvar_VariableStringBuffer("mapname", mapname, sizeof mapname);
	Q_strncpyz(buf, va("map %s\n", map), sizeof buf);
	if (hasSpot)
	{
		Q_strcat(buf, sizeof buf, va("spot %.1f %.1f %.1f %.1f\n", spot[0], spot[1], spot[2], yaw));
	}
	if (target && target[0])
	{
		Q_strcat(buf, sizeof buf, va("target %s\n", target));
	}
	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		if (G_MissionInGame(&g_entities[i]))
		{
			G_MissionLoadoutString(&g_entities[i], map, loadout, sizeof loadout);
			Q_strcat(buf, sizeof buf, va("load %i %s\n", i, loadout));
		}
	}
	if (G_MissionLightSide())
	{
		Q_strcat(buf, sizeof buf, va("lightside %i\n", G_MissionLightSide())); // (the campaign's, not this map's)
	}
	if (!Q_stricmp(map, mapname))
	{
		// (the side this map's scripts put the players on, 2026-12-21: g_ICARUScb.c G_MissionPlayerSide)
		if (G_MissionSideTeam() != NPCTEAM_PLAYER || G_MissionSideEnemy() != NPCTEAM_ENEMY)
		{
			Q_strcat(buf, sizeof buf, va("side %i %i\n", G_MissionSideTeam(), G_MissionSideEnemy()));
		}
		// (this map's first cutscene, which a restart does not play again: g_ICARUScb.c)
		const char* seen = G_MissionCutsceneSeen();
		if (seen[0])
		{
			Q_strcat(buf, sizeof buf, va("cutscene %s\n", seen));
		}
		// (the objectives of this map; a new map starts with none)
		const int len = strlen(buf);
		G_MissionObjectivesString(buf + len, sizeof buf - len);
		// (its checkpoints reached so far: they stay done when the map goes back to this save)
		G_MissionReachedClear();
		for (int i = 0; i < mission_numReached && g_missionCheckpointState.integer; i++)
		{
			Q_strcat(buf, sizeof buf, va("reached %.0f %.0f %.0f\n", mission_reached[i][0], mission_reached[i][1],
				mission_reached[i][2]));
		}
		if (stateId)
		{
			Q_strcat(buf, sizeof buf, va("state %i\n", stateId)); // (missions/<campaign>.state)
		}
	}

	trap->FS_Open(va("missions/%s.sav", G_MissionCampaign(map)), &f, FS_WRITE);
	if (!f)
	{
		Com_Printf(S_COLOR_YELLOW "Missions: could not write missions/%s.sav\n", G_MissionCampaign(map));
		return;
	}
	trap->FS_Write(buf, strlen(buf), f);
	trap->FS_Close(f);
	if (developer.integer)
	{
		Com_Printf("Missions: checkpoint saved (missions/%s.sav, %s)\n", G_MissionCampaign(map), map);
	}
}

// a checkpoint was reached (Use_Autosave): saved, so a restart / continue starts here
static void G_MissionCheckpointReached(const gentity_t* autosave, const vec3_t spot, const float yaw)
{
	char mapname[MAX_QPATH] = { 0 };

	if (autosave)
	{
		G_MissionReachedAdd(autosave->s.origin);
	}
	if (G_MissionStateDefer(spot, yaw))
	{
		trap->Cvar_VariableStringBuffer("mapname", mapname, sizeof mapname);
		if (autosave && autosave->targetname && !Q_stricmp(autosave->targetname, "damage_level")
			&& !Q_stricmp(mapname, "doom_shields"))
		{
			// (2026-12-23) Galak's death starts this checkpoint and the script that 6.3 s later takes the gravity away and
			// opens the way out (doom_shields/damage_level). A running script is not in the state: a restart from in
			// between left the players behind the shut door for good. So it is taken once the script is through
			G_MissionStateWait(8000);
		}
		return; // (a little later, with the map's state: G_MissionCheckpointWrite)
	}
	trap->Cvar_VariableStringBuffer("mapname", mapname, sizeof mapname);
	G_MissionWriteSave(mapname, qtrue, spot, yaw, "", 0);
}

// g_missionstate.c: the checkpoint that waited for the map's state, whose file has that id (0: none)
void G_MissionCheckpointWrite(const vec3_t spot, const float yaw, const int stateId)
{
	char mapname[MAX_QPATH] = { 0 };

	trap->Cvar_VariableStringBuffer("mapname", mapname, sizeof mapname);
	G_MissionWriteSave(mapname, qtrue, spot, yaw, "", stateId);
}

extern qboolean G_MissionIsReplay(void);

// G_InitGame, after the map's entities: a map start that goes back to a checkpoint of this map (G_MissionLoadSave,
// also after G_MissionLateStart's restart) gets the save's reached checkpoints done again; qtrue if it is one
qboolean G_MissionCheckpointLevelStart(void)
{
	static char buf[MISSION_SAVE_MAXSIZE];
	char mapname[MAX_QPATH] = { 0 }, cpMap[MAX_QPATH] = { 0 };
	int done = 0;

	G_MissionReachedClear();
	if (level.gametype != GT_SINGLE_PLAYER || !G_MissionIsReplay())
	{
		return qfalse;
	}
	trap->Cvar_VariableStringBuffer("mapname", mapname, sizeof mapname);
	trap->Cvar_VariableStringBuffer("g_missionCheckpointMap", cpMap, sizeof cpMap);
	if (Q_stricmp(cpMap, mapname) || !G_MissionSaveText(G_MissionCampaign(mapname), buf, sizeof buf))
	{
		return qfalse;
	}
	const char* p = buf;
	if (Q_stricmp(COM_ParseExt(&p, qtrue), "map") || Q_stricmp(COM_ParseExt(&p, qfalse), mapname))
	{
		return qfalse; // (the save is another map's)
	}
	int stateId = 0;
	while (1)
	{
		const char* token = COM_ParseExt(&p, qtrue);
		vec3_t spot = { 0 };
		gentity_t* ent = NULL;

		if (!token[0])
		{
			break;
		}
		if (!Q_stricmp(token, "side"))
		{
			// the players' side as it was there (2026-12-21): the script that set it may not run again
			const int team = atoi(COM_ParseExt(&p, qfalse));
			G_MissionSetSide(team, atoi(COM_ParseExt(&p, qfalse)));
			continue;
		}
		if (!g_missionCheckpointState.integer)
		{
			SkipRestOfLine(&p);
			continue;
		}
		if (!Q_stricmp(token, "state"))
		{
			stateId = atoi(COM_ParseExt(&p, qfalse));
			continue;
		}
		if (Q_stricmp(token, "reached"))
		{
			SkipRestOfLine(&p);
			continue;
		}
		for (int i = 0; i < 3; i++)
		{
			spot[i] = atof(COM_ParseExt(&p, qfalse));
		}
		G_MissionReachedAdd(spot);
		while ((ent = G_Find(ent, FOFS(classname), "target_autosave")) != NULL)
		{
			if (Distance(ent->s.origin, spot) < 1.5f && ent->use)
			{
				ent->use = 0; // (as Use_Autosave leaves it)
				ent->touch = 0;
				done++;
			}
		}
	}
	if (done && developer.integer)
	{
		Com_Printf("Missions: %i checkpoint%s reached before stay%s done\n", done, done == 1 ? "" : "s",
			done == 1 ? "s" : "");
	}
	if (!g_missionCheckpointState.integer)
	{
		return qtrue;
	}
	// the map as it was at the checkpoint (g_missionstate.c; a save without a state: fresh, as before)
	G_MissionStateRestore(G_MissionCampaign(mapname), stateId);
	return qtrue;
}

// load a campaign's save: set everything up for its map (loadouts, checkpoint, spawn target), then load that map
qboolean G_MissionLoadSave(const char* campaign)
{
	static char buf[MISSION_SAVE_MAXSIZE];
	char map[MAX_QPATH] = { 0 }, target[MAX_QPATH] = { 0 }, spot[128] = { 0 }, cutscene[MAX_CVAR_VALUE_STRING] = { 0 };
	int lightSide = 0;

	if (!G_MissionSaveText(campaign, buf, sizeof buf))
	{
		return qfalse;
	}
	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		trap->Cvar_Set(va(MISSION_LOADOUT_CVAR, i), "");
	}

	const char* p = buf;
	while (1)
	{
		const char* token = COM_ParseExt(&p, qtrue);
		if (!token[0])
		{
			break;
		}
		if (!Q_stricmp(token, "map"))
		{
			Q_strncpyz(map, COM_ParseExt(&p, qfalse), sizeof map);
		}
		else if (!Q_stricmp(token, "target"))
		{
			Q_strncpyz(target, COM_ParseExt(&p, qfalse), sizeof target);
		}
		else if (!Q_stricmp(token, "cutscene"))
		{
			// <map> <script> <skip script>
			while ((token = COM_ParseExt(&p, qfalse))[0])
			{
				Q_strcat(cutscene, sizeof cutscene, cutscene[0] ? va(" %s", token) : token);
			}
		}
		else if (!Q_stricmp(token, "lightside"))
		{
			lightSide = atoi(COM_ParseExt(&p, qfalse));
		}
		else if (!Q_stricmp(token, "spot"))
		{
			spot[0] = 0;
			for (int i = 0; i < 4; i++)
			{
				Q_strcat(spot, sizeof spot, va("%s ", COM_ParseExt(&p, qfalse)));
			}
		}
		else if (!Q_stricmp(token, "load"))
		{
			char loadout[MAX_CVAR_VALUE_STRING] = { 0 };
			const int slot = atoi(COM_ParseExt(&p, qfalse));
			while ((token = COM_ParseExt(&p, qfalse))[0])
			{
				Q_strcat(loadout, sizeof loadout, loadout[0] ? va(" %s", token) : token);
			}
			if (slot >= 0 && slot < MAX_CLIENTS)
			{
				trap->Cvar_Set(va(MISSION_LOADOUT_CVAR, slot), loadout);
			}
		}
		else
		{
			SkipRestOfLine(&p); // (obj lines: read by the objectives at the map start)
		}
	}
	if (!map[0])
	{
		return qfalse;
	}

	trap->Cvar_Set("g_missionSpawnMap", map);
	trap->Cvar_Set("g_missionSpawnTarget", target);
	trap->Cvar_Set("g_missionCheckpoint", spot);
	trap->Cvar_Set("g_missionCheckpointMap", spot[0] ? map : "");
	trap->Cvar_Set("g_missionRestoreMap", map); // (the objectives come back from the save: g_ICARUScb.c)
	trap->Cvar_Set("g_missionLightSide", va("%s %i", map, lightSide)); // (as it was at the checkpoint: g_ICARUScb.c)
	if (cutscene[0])
	{
		trap->Cvar_Set("g_missionCutsceneSeen", cutscene); // (its first cutscene does not play again: g_ICARUScb.c)
	}
	trap->Cvar_Set("g_missionReplay", "1");
	trap->SendServerCommand(-1, va("cp \"" S_COLOR_CYAN "Back to the last checkpoint (%s)...\n\"", map));
	trap->SendConsoleCommand(EXEC_APPEND, va("map %s\n", map));
	Com_Printf("Missions: loading missions/%s.sav (%s)\n", campaign, map);
	return qtrue;
}

// mission failed / team down: back to the last checkpoint after delay ms (G_MissionRestartThink)
static int missionRestartTime, missionRestartLevel;

void G_MissionRestartSoon(const int delay)
{
	if (level.gametype != GT_SINGLE_PLAYER || missionRestartLevel == level.startTime && missionRestartTime)
	{
		return;
	}
	missionRestartTime = level.time + delay;
	missionRestartLevel = level.startTime;
}

void G_MissionRestartThink(void)
{
	char mapname[MAX_QPATH] = { 0 };
	static char buf[MISSION_SAVE_MAXSIZE];

	if (missionRestartLevel != level.startTime || !missionRestartTime || level.time < missionRestartTime)
	{
		return;
	}
	missionRestartTime = 0;
	trap->Cvar_VariableStringBuffer("mapname", mapname, sizeof mapname);

	// the save of this campaign, if it is for this map; else this map from its start
	const char* campaign = G_MissionCampaign(mapname);
	if (G_MissionSaveText(campaign, buf, sizeof buf))
	{
		const char* p = buf;
		const char* token = COM_ParseExt(&p, qtrue);
		if (!Q_stricmp(token, "map") && !Q_stricmp(COM_ParseExt(&p, qfalse), mapname) && G_MissionLoadSave(campaign))
		{
			return;
		}
	}
	trap->Cvar_Set("g_missionReplay", "1"); // (the map's first cutscene does not play again: g_ICARUScb.c)
	trap->SendServerCommand(-1, "cp \"" S_COLOR_CYAN "Restarting the mission...\n\"");
	trap->SendConsoleCommand(EXEC_APPEND, "map_restart 0\n");
}

/*
-------------------------
Missions: the mission starts with its first player (g_missionStartOnJoin 1, the default)

In SP a map never runs without the player. In MP it runs from its load, also while nobody is in the game: a listen
server's host is in about a second after the load at the earliest (later if he goes through the join menu), a client of
a dedicated server when he has loaded the map. By then the map's opening can be over: on ns_hideout the garbage cart
the players start on leaves within the first second - whoever came later dropped into the crusher below and died,
at every start of that map.

So when the first human player comes into the game later than MISSION_START_GRACE after the load, the map starts again
at once (map_restart: quick, nobody loads anything; the players are back in it 0.3 s after its start), with him in it
from its first frames. His loadout from the last map is not given out before that restart (ClientSpawn), it waits for
his spawn in it. A map start that goes back to a checkpoint starts again as that (g_missionReplay and the objectives of
the save, which the first start used up). Once per map start.
-------------------------
*/
#define MISSION_START_GRACE	500

extern qboolean G_MissionIsReplay(void);

// run from ClientSpawn: qtrue if the map starts again because of this spawn (or is about to)
qboolean G_MissionLateStart(const gentity_t* ent)
{
	static int firstLevel = -1, restartLevel = -1; // the map start whose first player has come in / that starts again
	static char buf[MISSION_SAVE_MAXSIZE];
	char mapname[MAX_QPATH] = { 0 };

	if (level.gametype != GT_SINGLE_PLAYER || !ent->client || ent->r.svFlags & SVF_BOT
		|| ent->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		return qfalse;
	}
	if (firstLevel == level.startTime)
	{
		return restartLevel == level.startTime ? qtrue : qfalse;
	}
	firstLevel = level.startTime;
	if (!g_missionStartOnJoin.integer || level.time - level.startTime < MISSION_START_GRACE || level.intermissiontime)
	{
		return qfalse;
	}
	restartLevel = level.startTime;
	if (G_MissionIsReplay())
	{
		// back at a checkpoint again: what that map start used up
		trap->Cvar_Set("g_missionReplay", "1");
		trap->Cvar_VariableStringBuffer("mapname", mapname, sizeof mapname);
		if (G_MissionSaveText(G_MissionCampaign(mapname), buf, sizeof buf))
		{
			const char* p = buf;
			const char* token = COM_ParseExt(&p, qtrue);
			if (!Q_stricmp(token, "map") && !Q_stricmp(COM_ParseExt(&p, qfalse), mapname))
			{
				trap->Cvar_Set("g_missionRestoreMap", mapname); // (the objectives of the save: g_ICARUScb.c)
			}
		}
	}
	Com_Printf("Missions: the first player comes in %.1f s after the map start, the map starts again with him\n",
		(level.time - level.startTime) / 1000.0f);
	trap->SendServerCommand(-1, "cp \"" S_COLOR_CYAN "Starting the mission...\n\"");
	trap->SendConsoleCommand(EXEC_APPEND, "map_restart 0\n");
	return qtrue;
}

/*
-------------------------
Missions: a start spot's targets fire once the map's NPCs are in, as in SP

In SP the player comes in when the map has loaded, in the frame in which the NPCs placed in it begin (spawn scripts):
when his start spot's targets fire, those NPCs are there. kejim_post/kejim_start makes the two guards at the shuttle
see and hear little and keep quiet, so they talk, walk to the shuttle and only then look out. In MP the first player of
a mission is in 0.3 s after the map start (G_MissionLateStart) and an NPC placed in the map begins at 0.45 s
(NPC_spawner: START_TIME_REMOVE_ENTS + 50, NPC_Begin a frame later): the start script's "affect" found none of them
("invalid affect() target"), the guards saw the player at once from 1200 units and their anger script took the talk
away. So in a mission the targets of a spot a player comes in at before MISSION_SPAWN_TARGETS_TIME fire at that time
(G_MissionSpawnTargetsThink), with him as their activator.
-------------------------
*/
#define MISSION_SPAWN_TARGETS_TIME	(START_TIME_REMOVE_ENTS + 50 + FRAMETIME * 2)

static int mission_spawnTargetsLevel = -1;			  // the map start the spots below belong to
static int mission_spawnTargetsSpot[MAX_CLIENTS];	  // per player: the spot whose targets wait, -1 none

// from ClientSpawn: qtrue if the spot's targets wait for the map's NPCs
qboolean G_MissionDeferSpawnTargets(const gentity_t* spot, const gentity_t* ent)
{
	if (level.gametype != GT_SINGLE_PLAYER || !spot || !spot->target || !ent->client || ent->s.number >= MAX_CLIENTS
		|| level.time - level.startTime >= MISSION_SPAWN_TARGETS_TIME)
	{
		return qfalse;
	}
	if (mission_spawnTargetsLevel != level.startTime)
	{
		mission_spawnTargetsLevel = level.startTime;
		for (int i = 0; i < MAX_CLIENTS; i++)
		{
			mission_spawnTargetsSpot[i] = -1;
		}
	}
	mission_spawnTargetsSpot[ent->s.number] = spot->s.number;
	return qtrue;
}

// every frame (G_RunFrame)
void G_MissionSpawnTargetsThink(void)
{
	if (mission_spawnTargetsLevel != level.startTime || level.time - level.startTime < MISSION_SPAWN_TARGETS_TIME)
	{
		return;
	}
	mission_spawnTargetsLevel = -1;
	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		gentity_t* ent = &g_entities[i];
		gentity_t* spot;

		if (mission_spawnTargetsSpot[i] < 0)
		{
			continue;
		}
		spot = &g_entities[mission_spawnTargetsSpot[i]];
		mission_spawnTargetsSpot[i] = -1;
		if (!spot->inuse || !spot->target || level.intermissiontime || !ent->inuse || !ent->client
			|| ent->client->pers.connected != CON_CONNECTED || ent->client->sess.sessionTeam == TEAM_SPECTATOR)
		{
			continue; // (he left: the spot fires for whoever comes in at it next, as before)
		}
		G_UseTargets(spot, ent);
		spot->target = NULL; // (once, as ClientSpawn does in a mission)
	}
}

// g_missionContinue (1 = this map's campaign, or ja / jo / a save name): at the first player of a mission map, that
// save is loaded (its map, checkpoint and loadouts); then the cvar goes back to 0
void G_MissionCheckContinue(void)
{
	static int doneLevel = -1;
	char value[MAX_QPATH] = { 0 }, mapname[MAX_QPATH] = { 0 };

	if (level.gametype != GT_SINGLE_PLAYER || doneLevel == level.startTime)
	{
		return;
	}
	doneLevel = level.startTime;
	trap->Cvar_VariableStringBuffer("g_missionContinue", value, sizeof value);
	if (!value[0] || !Q_stricmp(value, "0"))
	{
		return;
	}
	trap->Cvar_Set("g_missionContinue", "0");
	trap->Cvar_VariableStringBuffer("mapname", mapname, sizeof mapname);
	if (!G_MissionLoadSave(!Q_stricmp(value, "1") ? G_MissionCampaign(mapname) : value))
	{
		Com_Printf(S_COLOR_YELLOW "Missions: no saved mission to continue (%s)\n", value);
	}
}

// the respawn spot of the checkpoint a restart / continue brings the players back to (once per map start)
static gentity_t* G_MissionCheckpointSpot(const vec3_t origin, const float yaw)
{
	static gentity_t* spotEnt = NULL;
	static int spotLevel = -1;
	gentity_t* other = NULL;

	if (spotLevel == level.startTime && spotEnt && spotEnt->inuse)
	{
		return spotEnt;
	}
	spotLevel = level.startTime;
	while ((other = G_Find(other, FOFS(classname), "info_player_deathmatch")) != NULL)
	{
		other->genericValue1++; // (as Use_Autosave: the checkpoint is the respawn spot from now on)
	}
	spotEnt = G_Spawn();
	if (spotEnt)
	{
		spotEnt->classname = "info_player_deathmatch";
		VectorCopy(origin, spotEnt->s.origin);
		VectorSet(spotEnt->s.angles, 0, yaw, 0);
		spotEnt->genericValue1 = 0;
	}
	return spotEnt;
}

// the loadout this player brought along to this map, or qfalse (buf gets the rest after the map name)
static qboolean G_MissionLoadoutFor(const int clientNum, char* buf, const int bufSize)
{
	char mapname[MAX_QPATH] = { 0 };
	const char* p = buf;

	trap->Cvar_VariableStringBuffer(va(MISSION_LOADOUT_CVAR, clientNum), buf, bufSize);
	if (!buf[0])
	{
		return qfalse;
	}
	trap->Cvar_VariableStringBuffer("mapname", mapname, sizeof mapname);
	const char* token = COM_ParseExt(&p, qfalse);
	return Q_stricmp(token, mapname) == 0 ? qtrue : qfalse;
}

// a free spot for a player at a spawn spot or around it, on the floor, that the spot can see (all the players come in
// at the same place); qfalse if there is none. rings: how far around (5: 192; 8: 384, its outer rings in 16 steps)
static qboolean G_MissionFreeSpotRings(const gentity_t* ent, const vec3_t center, vec3_t out, const int rings)
{
	static const float radii[] = { 0.0f, 48.0f, 96.0f, 144.0f, 192.0f, 256.0f, 320.0f, 384.0f };
	static const vec3_t mins = { -15.0f, -15.0f, DEFAULT_MINS_2 };
	static const vec3_t maxs = { 15.0f, 15.0f, DEFAULT_MAXS_2 };

	for (int r = 0; r < rings && r < (int)ARRAY_LEN(radii); r++)
	{
		const int steps = r ? r >= 5 ? 16 : 8 : 1;
		for (int k = 0; k < steps; k++)
		{
			const float yaw = DEG2RAD(k * 360.0f / steps + ent->s.number * 15.0f);
			vec3_t loc = { 0 }, eye = { 0 };
			trace_t tr = { 0 };

			VectorCopy(center, loc);
			loc[0] += cos(yaw) * radii[r];
			loc[1] += sin(yaw) * radii[r];
			if (r)
			{
				VectorCopy(center, eye);
				eye[2] += 16.0f;
				loc[2] += 16.0f;
				trap->Trace(&tr, eye, NULL, NULL, loc, ent->s.number, MASK_SOLID, qfalse, 0, 0);
				loc[2] -= 16.0f;
				if (tr.fraction < 1.0f)
				{
					continue;
				}
			}
			if (!CheckforGoodSpawnPoint(loc, qtrue)) // (dropped to the floor; not over a drop)
			{
				continue;
			}
			trap->Trace(&tr, loc, mins, maxs, loc, ent->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);
			if (tr.startsolid || tr.allsolid) // (a wall or another player)
			{
				continue;
			}
			VectorCopy(loc, out);
			return qtrue;
		}
	}
	return qfalse;
}

// a free spot for a player at a spawn spot or around it, on the floor, that the spot can see (all the players come in
// at the same place); qfalse if there is none
static qboolean G_MissionFreeSpotNear(const gentity_t* ent, const vec3_t center, vec3_t out)
{
	static const float radii[] = { 0.0f, 48.0f, 96.0f, 144.0f, 192.0f };
	static const vec3_t mins = { -15.0f, -15.0f, DEFAULT_MINS_2 };
	static const vec3_t maxs = { 15.0f, 15.0f, DEFAULT_MAXS_2 };

	for (int r = 0; r < 5; r++)
	{
		for (int k = 0; k < (r ? 8 : 1); k++)
		{
			const float yaw = DEG2RAD(k * 45.0f + ent->s.number * 15.0f);
			vec3_t loc = { 0 }, eye = { 0 };
			trace_t tr = { 0 };

			VectorCopy(center, loc);
			loc[0] += cos(yaw) * radii[r];
			loc[1] += sin(yaw) * radii[r];
			if (r)
			{
				VectorCopy(center, eye);
				eye[2] += 16.0f;
				loc[2] += 16.0f;
				trap->Trace(&tr, eye, NULL, NULL, loc, ent->s.number, MASK_SOLID, qfalse, 0, 0);
				loc[2] -= 16.0f;
				if (tr.fraction < 1.0f)
				{
					continue;
				}
			}
			if (!CheckforGoodSpawnPoint(loc, qtrue)) // (dropped to the floor; not over a drop)
			{
				continue;
			}
			trap->Trace(&tr, loc, mins, maxs, loc, ent->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);
			if (tr.startsolid || tr.allsolid) // (a wall or another player)
			{
				continue;
			}
			VectorCopy(loc, out);
			return qtrue;
		}
	}
	return qfalse;
}

// the checkpoint (its target_autosave) a checkpoint spot was saved at: of the save's reached ones the nearest to it,
// else the map's nearest target_autosave; qfalse if there is none
static qboolean G_MissionCheckpointOrigin(const vec3_t spot, vec3_t out)
{
	float best = -1.0f;

	if (mission_reachedLevel == level.startTime)
	{
		for (int i = 0; i < mission_numReached; i++)
		{
			const float d = Distance(mission_reached[i], spot);
			if (best < 0.0f || d < best)
			{
				best = d;
				VectorCopy(mission_reached[i], out);
			}
		}
	}
	if (best < 0.0f)
	{
		gentity_t* as = NULL;
		while ((as = G_Find(as, FOFS(classname), "target_autosave")) != NULL)
		{
			const float d = Distance(as->s.origin, spot);
			if (best < 0.0f || d < best)
			{
				best = d;
				VectorCopy(as->s.origin, out);
			}
		}
	}
	return best >= 0.0f ? qtrue : qfalse;
}

// Missions: the spot a player who came along from the last map starts this map at (its spawn target), or NULL
gentity_t* G_MissionSpawnPoint(const gentity_t* ent, vec3_t origin, vec3_t angles)
{
	char buf[MAX_CVAR_VALUE_STRING] = { 0 };
	char mapname[MAX_QPATH] = { 0 }, spawnMap[MAX_QPATH] = { 0 }, target[MAX_QPATH] = { 0 };

	if (level.gametype != GT_SINGLE_PLAYER || !G_MissionLoadoutFor(ent->s.number, buf, sizeof buf))
	{
		return NULL;
	}
	trap->Cvar_VariableStringBuffer("mapname", mapname, sizeof mapname);

	// a restart / continue: back at the saved checkpoint
	trap->Cvar_VariableStringBuffer("g_missionCheckpointMap", spawnMap, sizeof spawnMap);
	if (spawnMap[0] && !Q_stricmp(spawnMap, mapname))
	{
		char cp[128] = { 0 };
		vec3_t cpOrigin = { 0 };
		float cpYaw = 0.0f;
		trap->Cvar_VariableStringBuffer("g_missionCheckpoint", cp, sizeof cp);
		if (sscanf(cp, "%f %f %f %f", &cpOrigin[0], &cpOrigin[1], &cpOrigin[2], &cpYaw) == 4)
		{
			gentity_t* cpSpot = G_MissionCheckpointSpot(cpOrigin, cpYaw);
			if (cpSpot && G_MissionFreeSpotNear(ent, cpOrigin, origin))
			{
				VectorSet(angles, 0, cpYaw, 0);
				return cpSpot;
			}
			// DH 2026-12-12: no room there (the spot in a wall, the place full): at the checkpoint itself (its
			// target_autosave) or around it, a little further; the map's start only as the very last - the map is as it
			// was at the checkpoint (g_missionCheckpointState), its start may be far behind the players
			vec3_t asOrigin = { 0 };
			if (cpSpot && G_MissionCheckpointOrigin(cpOrigin, asOrigin) && G_MissionFreeSpotRings(ent, asOrigin, origin, 8))
			{
				Com_Printf("Missions: no room at the checkpoint spot %s, %s comes back at its checkpoint %s\n",
					vtos(cpOrigin), ent->client->pers.netname, vtos(asOrigin));
				VectorSet(angles, 0, cpYaw, 0);
				return cpSpot;
			}
			Com_Printf(S_COLOR_YELLOW "Missions: no room for %s" S_COLOR_YELLOW " at the checkpoint %s nor around it: "
				"the map's start\n", ent->client->pers.netname, vtos(cpOrigin));
		}
	}

	trap->Cvar_VariableStringBuffer("g_missionSpawnMap", spawnMap, sizeof spawnMap);
	trap->Cvar_VariableStringBuffer("g_missionSpawnTarget", target, sizeof target);
	if (!target[0] || Q_stricmp(spawnMap, mapname))
	{
		return NULL;
	}

	gentity_t* spot = G_Find(NULL, FOFS(targetname), target);
	if (!spot)
	{
		Com_Printf(S_COLOR_YELLOW "Missions: no spawn target \"%s\" on %s\n", target, mapname);
		return NULL;
	}
	if (!G_MissionFreeSpotNear(ent, spot->s.origin, origin))
	{
		return NULL;
	}
	VectorCopy(spot->s.angles, angles);
	return spot;
}

// Missions: a player who would come in on top of another at the SP start gets a free spot around it (DH 2026-11-02:
// several players join at once, the SP maps have one start), no per-map spawn files needed
void G_MissionSpreadSpawn(const gentity_t* ent, const gentity_t* spot, vec3_t origin)
{
	static const vec3_t mins = { -15.0f, -15.0f, DEFAULT_MINS_2 };
	static const vec3_t maxs = { 15.0f, 15.0f, DEFAULT_MAXS_2 };
	trace_t tr = { 0 };
	vec3_t loc = { 0 };

	if (level.gametype != GT_SINGLE_PLAYER || !spot)
	{
		return;
	}
	trap->Trace(&tr, origin, mins, maxs, origin, ent->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);
	if (!tr.startsolid && !tr.allsolid)
	{
		return; // (free)
	}
	if (G_MissionFreeSpotNear(ent, spot->s.origin, loc))
	{
		VectorCopy(loc, origin);
	}
}

/*
-------------------------
Missions: a start vehicle for every player (2026-12-12)

DH: "man spawnt auch in dem level nur mit einem bike, es müssten mehrere sein, pro spieler 1, und wenn man stirbt und
respawnt müsste da dann wieder eines stehen". An SP map that starts the player on a vehicle has it right under its
info_player_start (t2_trip: a swoop 60 units under it; SP's player drops onto it and is on it - and the save he goes
back to after a death has him on it). In MP that one is there once, for whoever comes first. Now every player who
spawns there or anywhere else on such a map (start, respawn, checkpoint, beside the team) gets one under him the same
way, so he drops onto it (bg_pmove.c PM_GroundTrace boards it): his own from before if it is empty and whole (brought
over - they do not pile up), else a free one of that type near the spot, else a new one. Not for bots.
-------------------------
*/
static struct
{
	int level;			// level.startTime of the look below
	qboolean found;
	char type[MAX_QPATH];	// its NPC_type (vehicle file)
	char name[MAX_QPATH];	// its targetname: the map's scripts treat the new ones as the map's own (t2_trip: "playerswoop")
	float hover;		// its origin over the floor
	float above;		// the player's spawn origin over its origin
	vec3_t mins, maxs;
} missionStartVehicle;

static int missionPlayerVehicle[MAX_CLIENTS]; // each player's vehicle (entity number + 1)

extern gentity_t* NPC_Spawn_Do(gentity_t* ent);

static float G_MissionFloorUnder(const vec3_t org, const int skip)
{
	trace_t tr;
	vec3_t down = { 0 };

	VectorCopy(org, down);
	down[2] -= 512.0f;
	trap->Trace(&tr, org, NULL, NULL, down, skip, MASK_SOLID, qfalse, 0, 0);
	return tr.fraction < 1.0f && !tr.allsolid ? tr.endpos[2] : org[2] - 512.0f;
}

// a speeder / animal no one rides and that is not dying (of this map's start type)
static qboolean G_MissionFreeVehicle(const gentity_t* veh)
{
	return veh->inuse && veh->client && veh->s.eType == ET_NPC && veh->s.NPC_class == CLASS_VEHICLE && veh->m_pVehicle
		&& veh->health > 0 && !veh->m_pVehicle->m_pPilot && !veh->m_pVehicle->m_iNumPassengers
		&& veh->NPC_type && !Q_stricmp(veh->NPC_type, missionStartVehicle.type) ? qtrue : qfalse;
}

// once a level: does the player start on a vehicle here?
static qboolean G_MissionStartVehicleFind(void)
{
	gentity_t* spot = NULL;

	if (missionStartVehicle.level == level.startTime)
	{
		return missionStartVehicle.found;
	}
	memset(&missionStartVehicle, 0, sizeof missionStartVehicle);
	memset(missionPlayerVehicle, 0, sizeof missionPlayerVehicle);
	missionStartVehicle.level = level.startTime;
	while ((spot = G_Find(spot, FOFS(classname), "info_player_deathmatch")) != NULL && !missionStartVehicle.found)
	{
		for (int i = MAX_CLIENTS; i < level.num_entities; i++)
		{
			const gentity_t* veh = &g_entities[i];
			if (!veh->inuse || !veh->client || veh->s.eType != ET_NPC || veh->s.NPC_class != CLASS_VEHICLE || !veh->m_pVehicle
				|| veh->m_pVehicle->m_pVehicleInfo->type != VH_SPEEDER && veh->m_pVehicle->m_pVehicleInfo->type != VH_ANIMAL
				|| !veh->NPC_type || fabs(veh->r.currentOrigin[0] - spot->s.origin[0]) > 32.0f
				|| fabs(veh->r.currentOrigin[1] - spot->s.origin[1]) > 32.0f
				|| spot->s.origin[2] - veh->r.currentOrigin[2] <= 0.0f || spot->s.origin[2] - veh->r.currentOrigin[2] > 128.0f)
			{
				continue;
			}
			missionStartVehicle.found = qtrue;
			Q_strncpyz(missionStartVehicle.type, veh->NPC_type, sizeof missionStartVehicle.type);
			Q_strncpyz(missionStartVehicle.name, veh->targetname ? veh->targetname : "", sizeof missionStartVehicle.name);
			missionStartVehicle.hover = veh->r.currentOrigin[2] - G_MissionFloorUnder(veh->r.currentOrigin, veh->s.number);
			missionStartVehicle.above = spot->s.origin[2] + 9.0f - veh->r.currentOrigin[2]; // (+9: SelectSPSpawnPoint)
			VectorCopy(veh->r.mins, missionStartVehicle.mins);
			VectorCopy(veh->r.maxs, missionStartVehicle.maxs);
			Com_Printf("Missions: the players start on a vehicle here (%s \"%s\"): one for each\n", veh->NPC_type,
				missionStartVehicle.name);
			break;
		}
	}
	return missionStartVehicle.found;
}

// where his vehicle can stand: at his spawn or around it, on the floor, room for it and for him on it; qfalse if none
static qboolean G_MissionVehicleSpot(const gentity_t* ent, const gentity_t* veh, const vec3_t origin, vec3_t vehOrg)
{
	static const float radii[] = { 0.0f, 96.0f, 160.0f, 224.0f };
	static const vec3_t mins = { -15.0f, -15.0f, DEFAULT_MINS_2 };
	static const vec3_t maxs = { 15.0f, 15.0f, DEFAULT_MAXS_2 };
	const int skip = veh ? veh->s.number : ent->s.number;

	for (int r = 0; r < (int)ARRAY_LEN(radii); r++)
	{
		for (int k = 0; k < (r ? 8 : 1); k++)
		{
			const float yaw = DEG2RAD(k * 45.0f);
			vec3_t loc = { 0 }, me = { 0 };
			trace_t tr;

			VectorCopy(origin, loc);
			loc[0] += cos(yaw) * radii[r];
			loc[1] += sin(yaw) * radii[r];
			if (r)
			{
				trap->Trace(&tr, origin, NULL, NULL, loc, ent->s.number, MASK_SOLID, qfalse, 0, 0); // (not through a wall)
				if (tr.fraction < 1.0f)
				{
					continue;
				}
			}
			const float floor = G_MissionFloorUnder(loc, ent->s.number);
			if (loc[2] - floor > 256.0f)
			{
				continue; // (over a drop)
			}
			loc[2] = floor + missionStartVehicle.hover;
			trap->Trace(&tr, loc, missionStartVehicle.mins, missionStartVehicle.maxs, loc, skip, MASK_PLAYERSOLID, qfalse, 0, 0);
			if ((tr.startsolid || tr.allsolid) && tr.entityNum != ent->s.number && tr.entityNum != ENTITYNUM_WORLD)
			{
				continue; // (another vehicle, a player) - the floor itself it may touch, as the map's own did
			}
			VectorCopy(loc, me);
			me[2] += missionStartVehicle.above;
			trap->Trace(&tr, me, mins, maxs, me, ent->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);
			if ((tr.startsolid || tr.allsolid) && tr.entityNum != skip)
			{
				continue;
			}
			VectorCopy(loc, vehOrg);
			return qtrue;
		}
	}
	return qfalse;
}

// Missions: the player spawns at origin - on a map that starts him on a vehicle, his own goes under him (origin
// becomes the spot over it)
void G_MissionPlayerVehicle(const gentity_t* ent, vec3_t origin, const vec3_t angles)
{
	gentity_t* veh = NULL;
	vec3_t vehOrg = { 0 }, vehAngles = { 0 };

	if (level.gametype != GT_SINGLE_PLAYER || !ent->client || ent->s.number >= MAX_CLIENTS || ent->r.svFlags & SVF_BOT
		|| ent->client->sess.sessionTeam == TEAM_SPECTATOR || !G_MissionStartVehicleFind())
	{
		return;
	}

	// his own from before, if no one else has got on it since
	const int own = missionPlayerVehicle[ent->s.number] - 1;
	if (own >= MAX_CLIENTS && own < level.num_entities && G_MissionFreeVehicle(&g_entities[own]))
	{
		veh = &g_entities[own];
	}
	// a free one near the spot no other player has (the map's own at the start)
	for (int i = MAX_CLIENTS; i < level.num_entities && !veh; i++)
	{
		gentity_t* other = &g_entities[i];
		qboolean taken = qfalse;

		if (!G_MissionFreeVehicle(other) || DistanceSquared(other->r.currentOrigin, origin) > 512.0f * 512.0f)
		{
			continue;
		}
		for (int c = 0; c < MAX_CLIENTS && !taken; c++)
		{
			taken = c != ent->s.number && missionPlayerVehicle[c] == i + 1 && g_entities[c].inuse && g_entities[c].client
				&& g_entities[c].client->pers.connected != CON_DISCONNECTED ? qtrue : qfalse;
		}
		if (!taken)
		{
			veh = other;
		}
	}
	missionPlayerVehicle[ent->s.number] = 0;

	if (!G_MissionVehicleSpot(ent, veh, origin, vehOrg))
	{
		Com_Printf(S_COLOR_YELLOW "Missions: no room for %s's %s at his spawn\n", ent->client->pers.netname,
			missionStartVehicle.type);
		return;
	}
	VectorSet(vehAngles, 0.0f, angles[YAW], 0.0f);
	if (veh)
	{
		// (brought over: no new one each death)
		G_SetOrigin(veh, vehOrg);
		VectorCopy(vehOrg, veh->client->ps.origin);
		VectorClear(veh->client->ps.velocity);
		veh->client->ps.eFlags ^= EF_TELEPORT_BIT;
		SetClientViewAngle(veh, vehAngles);
		if (veh->m_pVehicle->m_vOrientation)
		{
			VectorCopy(vehAngles, veh->m_pVehicle->m_vOrientation);
		}
		trap->LinkEntity((sharedEntity_t*)veh);
	}
	else
	{
		// a new one, as the map's spawner made its own (g_vehicles.c G_VehicleSpawn)
		gentity_t* spawner = G_Spawn();
		if (!spawner)
		{
			return;
		}
		spawner->classname = "NPC_Vehicle";
		spawner->NPC_type = G_NewString(missionStartVehicle.type);
		if (missionStartVehicle.name[0])
		{
			spawner->NPC_targetname = G_NewString(missionStartVehicle.name);
		}
		spawner->count = 1;
		G_SetOrigin(spawner, vehOrg);
		VectorCopy(vehOrg, spawner->s.origin);
		VectorCopy(vehAngles, spawner->s.angles);
		spawner->think = G_FreeEntity;
		spawner->nextthink = level.time + FRAMETIME;
		trap->LinkEntity((sharedEntity_t*)spawner);
		veh = NPC_Spawn_Do(spawner);
		if (!veh || !veh->m_pVehicle || !veh->NPC)
		{
			return;
		}
		veh->s.angles[YAW] = vehAngles[YAW];
		if (veh->m_pVehicle->m_pVehicleInfo->type != VH_ANIMAL)
		{
			veh->NPC->behaviorState = BS_CINEMATIC;
		}
	}
	missionPlayerVehicle[ent->s.number] = veh->s.number + 1;
	VectorCopy(vehOrg, origin);
	origin[2] += missionStartVehicle.above;
}

// Missions: the most players (humans + bots) in a mission, g_missionMaxPlayers (default 4, 0 = no limit); qtrue if
// this client may not join the game now
qboolean G_MissionFull(const int clientNum)
{
	static vmCvar_t maxPlayers;
	static qboolean registered = qfalse;
	int inGame = 0;

	if (level.gametype != GT_SINGLE_PLAYER)
	{
		return qfalse;
	}
	if (!registered)
	{
		trap->Cvar_Register(&maxPlayers, "g_missionMaxPlayers", "4", CVAR_ARCHIVE | CVAR_SERVERINFO);
		registered = qtrue;
	}
	trap->Cvar_Update(&maxPlayers);
	if (maxPlayers.integer <= 0)
	{
		return qfalse;
	}
	for (int i = 0; i < level.maxclients; i++)
	{
		const gclient_t* cl = &level.clients[i];
		if (i != clientNum && cl->pers.connected != CON_DISCONNECTED && cl->sess.sessionTeam != TEAM_SPECTATOR)
		{
			inGame++;
		}
	}
	return inGame >= maxPlayers.integer ? qtrue : qfalse;
}

// Missions: the loadout a player brought from the last map, given back on his first spawn on this one, then cleared
extern qboolean G_MissionJoinMenuSpot(vec3_t origin, vec3_t angles); // g_ICARUScb.c
void G_MissionApplyLoadout(gentity_t* ent)
{
	// (what he was given on this map start: the join menu after a SOLO game's intro gives it to him again, 2026-12-24)
	static char given[MAX_CVAR_VALUE_STRING];
	static int givenLevel = -1, givenClient;
	char buf[MAX_CVAR_VALUE_STRING] = { 0 };
	int v[8] = { 0 };
	playerState_t* ps = &ent->client->ps;
	const char* p = buf;

	if (level.gametype != GT_SINGLE_PLAYER || ent->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		return;
	}
	qboolean found = G_MissionLoadoutFor(ent->s.number, buf, sizeof buf);
	if (G_MissionJoinMenuSpot(NULL, NULL))
	{
		found = givenLevel == level.startTime && givenClient == ent->s.number ? qtrue : qfalse;
		Q_strncpyz(buf, found ? given : "", sizeof buf);
	}
	else if (found && !(ent->r.svFlags & SVF_BOT))
	{
		Q_strncpyz(given, buf, sizeof given);
		givenLevel = level.startTime;
		givenClient = ent->s.number;
	}
	if (buf[0])
	{
		trap->Cvar_Set(va(MISSION_LOADOUT_CVAR, ent->s.number), ""); // once (a stale one from another map goes too)
	}
	if (!found)
	{
		return;
	}

	COM_ParseExt(&p, qfalse); // (the map name)
	for (int i = 0; i < 8; i++)
	{
		v[i] = atoi(COM_ParseExt(&p, qfalse));
	}
	// (g_missionCharForce: his force powers are his character's, not the ones he had on the last map)
	int charLevels[NUM_FORCE_POWERS];
	const qboolean charForce = G_MissionCharacterForceFor(ent, charLevels);

	ps->stats[STAT_WEAPONS] |= v[0];
	ps->stats[STAT_WEAPONS2] |= v[1];
	if (!charForce)
	{
		ps->fd.forcePowersKnown |= v[2];
	}
	if (v[3] > 0)
	{
		ent->health = ps->stats[STAT_HEALTH] = v[3] > ps->stats[STAT_MAX_HEALTH] ? ps->stats[STAT_MAX_HEALTH] : v[3];
	}
	ps->stats[STAT_ARMOR] = v[4];
	ps->stats[STAT_HOLDABLE_ITEMS] |= v[5];
	if (v[6] && !ps->stats[STAT_HOLDABLE_ITEM])
	{
		ps->stats[STAT_HOLDABLE_ITEM] = v[6];
	}
	for (int a = 0; a < AMMO_MAX; a++)
	{
		const int n = atoi(COM_ParseExt(&p, qfalse));
		if (n > ps->ammo[a])
		{
			ps->ammo[a] = n;
		}
	}
	for (int fp = 0; fp < NUM_FORCE_POWERS; fp++)
	{
		const int n = atoi(COM_ParseExt(&p, qfalse));
		if (n > ps->fd.forcePowerLevel[fp] && !charForce)
		{
			ps->fd.forcePowerLevel[fp] = n;
		}
	}
	if (v[7] > WP_NONE && v[7] < WP_NUM_WEAPONS && BG_HasWeapon(ps->stats, v[7]))
	{
		ps->weapon = v[7];
		ps->weaponstate = WEAPON_READY;
	}
}

// Missions: on to the next map of the campaign (see above); qfalse if there is none to go to.
// newCampaign: the campaign is over and the next map starts another one - fresh, as from the menu: no loadout goes
// along, and that campaign's own save is left as it is.
static qboolean G_MissionLevelChange(const gentity_t* self, const qboolean newCampaign)
{
	char mapname[MAX_QPATH] = { 0 }, next[MAX_QPATH] = { 0 }, spawnTarget[MAX_QPATH] = { 0 };

	trap->Cvar_VariableStringBuffer("mapname", mapname, sizeof mapname);
	if (!G_MissionOrderNext(mapname, next, sizeof next, spawnTarget, sizeof spawnTarget))
	{
		if (!self->message || !self->message[0] || self->message[0] == '+')
		{
			Com_Printf(S_COLOR_YELLOW "Missions: no next map for %s (\"%s\") in %s\n", mapname,
				self->message ? self->message : "", MISSION_ORDER_FILE);
			return qfalse;
		}
		Q_strncpyz(next, self->message, sizeof next);
		Q_strncpyz(spawnTarget, self->target ? self->target : "", sizeof spawnTarget);
	}

	trap->Cvar_Set("g_missionSpawnMap", next);
	trap->Cvar_Set("g_missionSpawnTarget", spawnTarget);
	trap->Cvar_Set("g_missionCheckpointMap", "");
	G_MissionLightSideCarry(newCampaign ? "" : next);
	if (!newCampaign)
	{
		G_MissionSaveLoadouts(next);
		G_MissionStateCancel(); // (a checkpoint still waiting is older than this)
		G_MissionWriteSave(next, qfalse, vec3_origin, 0.0f, spawnTarget, 0); // (a continue starts the next map)
	}
	trap->Cvar_Set("nextmap", va("map %s", next));
	ExitLevel();
	return qtrue;
}

extern qboolean G_MissionSolo(void); // g_ICARUScb.c

void target_level_change_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	vmCvar_t mapname = { 0 };
	G_ActivateBehavior(self, BSET_USE);

	//Add this map's name to the tiers_complete cvar
	trap->Cvar_Register(&mapname, "mapname", "", CVAR_SERVERINFO | CVAR_ROM);

	strcpy(tiers_complete.string, va("%s|%s", tiers_complete.string, mapname.string));

	if (level.gametype == GT_SINGLE_PLAYER)
	{
		// (never a menu in a mission: with no next map, the server's map cycle)
		// MD's missions end with "+creditsingame", SP's end menu: its "next mission" buttons start the next one fresh
		// (devmap, setforceall 0) - so here too: nothing goes along, as a new campaign (2026-12-15)
		if (!G_MissionLevelChange(self, self->message && !Q_stricmp(self->message, "+creditsingame") ? qtrue : qfalse))
		{
			if (G_MissionSolo())
			{
				// (2026-12-23) the last mission of its series, played alone: SP opens its end menu here, so back to the
				// main menu. With no next map set, the map cycle started the same mission again. A server goes on.
				Com_Printf("Missions: the last mission of this series, back to the main menu\n");
				trap->SendConsoleCommand(EXEC_APPEND, "disconnect\n");
				return;
			}
			ExitLevel();
		}
		return;
	}

	if (g_autoMapCycle.integer)
	{
		//cycle to whatever this map is supposed to go to.
		if (self->message[0] == '+')
		{
			//a menu, open it
			char* s = self->message;
			s++;

			trap->SendServerCommand(-1, va("briefmenu %s", s));
		}
		else
		{
			//a menu, open it
			trap->Cvar_Set("nextmap", va("map %s", self->message));
			ExitLevel();
		}
	}
	else
	{
		//otherwise, just go to the next map in the mapcycle
		ExitLevel();
	}
}

/*
-------------------------
Missions: the end of a campaign

The last map of a campaign has no target_level_change: its last script ends with the closing credits
(SET_CLOSINGCREDITS). As in SP they roll over the last shot (g_ICARUScb.c G_MissionCreditsCamera), and when they are
over the game is back in the main menu (DH 2026-12-09): every client gets "mcredits", rolls them itself and leaves
when they are over (cgame cg_credits.c) - the host's leaving ends a listen server.

A server that goes on without its players (a dedicated one) would stay on that last shot for ever, the players' places
locked by the script. When the last player has left - or after MISSION_CREDITS_MAX, should somebody stay - it loads the
next map of the mission order file (kor2 and yavin_final each go on to the other campaign; no line: the server's map
cycle). That campaign starts fresh, as from the menu: no loadouts come along and its save is not written until its
first checkpoint.
-------------------------
*/
#define MISSION_CAMPAIGN_END_CLASS	"mission_campaign_end"
#define MISSION_CREDITS_MAX			900000 // (the credits run a few minutes)

static void G_MissionCampaignEndThink(gentity_t* self)
{
	int humans = 0;

	for (int i = 0; i < level.maxclients; i++)
	{
		if (level.clients[i].pers.connected != CON_DISCONNECTED && !(g_entities[i].r.svFlags & SVF_BOT))
		{
			humans++;
		}
	}
	if (humans && level.time - self->genericValue1 < MISSION_CREDITS_MAX)
	{
		self->nextthink = level.time + 1000;
		return;
	}
	self->think = NULL;
	if (!G_MissionLevelChange(self, qtrue))
	{
		ExitLevel();
	}
}

extern void G_MissionCreditsCamera(void);

void G_MissionCampaignEnd(void)
{
	if (level.gametype != GT_SINGLE_PLAYER || G_Find(NULL, FOFS(classname), MISSION_CAMPAIGN_END_CLASS))
	{
		return; // (not a mission, or the end is already on its way)
	}
	gentity_t* timer = G_Spawn();
	if (!timer)
	{
		return;
	}
	timer->classname = MISSION_CAMPAIGN_END_CLASS;
	timer->r.svFlags |= SVF_NOCLIENT;
	timer->genericValue1 = level.time;
	timer->think = G_MissionCampaignEndThink;
	timer->nextthink = level.time + 1000;
	G_MissionCreditsCamera(); // (over the last shot of the last cutscene, g_ICARUScb.c)
	trap->SendServerCommand(-1, va("mcredits %i", G_MissionLightSide() == 2)); // (the dark side has its own music, as SP)
	Com_Printf("Missions: the campaign ends here: the closing credits, then the main menu\n");
}

/*QUAKED target_level_change (1 0 0) (-4 -4 -4) (4 4 4)
"mapname" - Name of map to change to
*/
void SP_target_level_change(gentity_t* self)
{
	char* s = NULL;
	vmCvar_t mapname = { 0 };

	trap->Cvar_Register(&mapname, "mapname", "", CVAR_SERVERINFO | CVAR_ROM);

	G_SpawnString("mapname", "", &s);
	self->message = G_NewString(s);

	//set custom storyhead varible or use the mapname by default.
	G_SpawnString("storyhead", mapname.string, &s);
	trap->Cvar_Set("storyhead", s);

	//set up tier_storyinfo.
	G_SpawnString("tier_storyinfo", "++", &s);
	if (s[0] == '+' && s[1] == '+')
	{
		//increment tier_storyinfo
		trap->Cvar_Set("tier_storyinfo", va("%i", tier_storyinfo.integer + 1));
	}
	else
	{
		//override with new value
		trap->Cvar_Set("tier_storyinfo", s);
	}

	if (!self->message || !self->message[0])
	{
		trap->Error(ERR_DROP, "target_level_change with no mapname!\n");
		return;
	}

	G_SetOrigin(self, self->s.origin);
	self->use = target_level_change_use;
}
#endif

void target_play_music_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	G_ActivateBehavior(self, BSET_USE);
	SHR_SetConfigstring(CS_MUSIC, self->message);
}

/*QUAKED target_play_music (1 0 0) (-4 -4 -4) (4 4 4)
target_play_music
Plays the requested music files when this target is used.

"targetname"
"music"		music WAV or MP3 file ( music/introfile.mp3 [optional]  music/loopfile.mp3 )

If an intro file and loop file are specified, the intro plays first, then the looping
portion will start and loop indefinetly.  If no introfile is entered, only the loopfile
will play.
*/
void SP_target_play_music(gentity_t* self)
{
	char* s = NULL;
	G_SetOrigin(self, self->s.origin);
	if (!G_SpawnString("music", "", &s))
	{
#ifdef SP_GAME
		G_Error("target_play_music without a music key at %s", vtos(self->s.origin));
	}
	self->message = G_NewString(s);
	self->e_UseFunc = useF_target_play_music_use;
	extern cvar_t* com_buildScript;
	//Precache!
	if (com_buildScript->integer)
	{
		//copy this puppy over
		char buffer[MAX_QPATH] = {};
		fileHandle_t hFile = 0;

		Q_strncpyz(buffer, s, sizeof buffer);
		COM_DefaultExtension(buffer, sizeof buffer, ".mp3");

		gi.FS_FOpenFile(buffer, &hFile, FS_READ);
		if (hFile)
		{
			gi.FS_FCloseFile(hFile);
		}
	}
}

void target_autosave_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	G_ActivateBehavior(self, BSET_USE);
	CG_CenterPrint("@SP_INGAME_CHECKPOINT", SCREEN_HEIGHT * 0.25); //jump the network
	gi.SendConsoleCommand("wait 2;save auto\n");
}

/*QUAKED target_autosave (1 0 0) (-4 -4 -4) (4 4 4)
Auto save the game in two frames.
Make sure it won't trigger during dialogue or cinematic or it will stutter!
*/
void SP_target_autosave(gentity_t* self)
{
	G_SetOrigin(self, self->s.origin);
	self->e_UseFunc = useF_target_autosave_use;
}

void target_secret_use(const gentity_t* self, gentity_t* other, const gentity_t* activator)
{
	//we'll assume that the activator is the player
	gclient_t* const client = &level.clients[0];
	client->sess.missionStats.secretsFound++;
	if (activator)
	{
		G_Sound(activator, self->noise_index);
	}
	else
	{
		G_Sound(self, self->noise_index);
	}
	gi.SendServerCommand(0, "cp @SP_INGAME_SECRET_AREA");
	if (client->sess.missionStats.secretsFound > client->sess.missionStats.totalSecrets)
		client->sess.missionStats.totalSecrets++;
}

/*QUAKED target_secret (1 0 1) (-4 -4 -4) (4 4 4)
You found a Secret!
"count" - how many secrets on this level,
		  if more than one on a level, be sure they all have the same count!
*/
void SP_target_secret(gentity_t* self)
{
	G_SetOrigin(self, self->s.origin);
	self->e_UseFunc = useF_target_secret_use;
	self->noise_index = G_SoundIndex("sound/interface/secret_area");
	if (self->count)
	{
		gi.cvar_set("newTotalSecrets", va("%i", self->count));
	}
}
#else
		trap->Error(ERR_DROP, "target_play_music without a music key at %s", vtos(self->s.origin));
	}

	self->message = G_NewString(s);

	self->use = target_play_music_use;
}
void Use_Autosave(gentity_t* ent, gentity_t* other, const gentity_t* activator);

/*QUAKED target_autosave (1 0 0) (-4 -4 -4) (4 4 4)
SP Behavior - Auto save the game in two frames.
Make sure it won't trigger during dialogue or cinematic or it will stutter!

MP Behavior - Now used to create sequencial created spawnpoints for CoOp mode.  This will create
create a new spawnpoint at the current location and then increase the spawn sequencial
counter for the other spawns.  This only works for the CoOp gametype.

Use spawnflag = 1 to teleport all the other players to the autosave point when the autosave
is triggered.
*/
void SP_target_autosave(gentity_t* self)
{
	self->use = Use_Autosave;
	//need classname so we can save/delete/load this entity.
	self->classname = "target_autosave";
}

static void Use_Secret(gentity_t* ent, gentity_t* other, gentity_t* activator)
{
	// (This ended the game with an error when something that is not a player fired it - a script, a breakable
	// broken by an explosion. An SP map fires it from anything; the secret is then found without a name.)
	const qboolean byClient = activator && activator->client ? qtrue : qfalse;

	ent->count--;

	if (byClient)
	{
		trap->SendServerCommand(-1, va("cp \"%s^7 discovered a secret area.\n\"", activator->client->pers.netname));
	}
	else
	{
		trap->SendServerCommand(-1, "cp \"A secret area has been discovered.\n\"");
	}
	G_Sound(byClient ? activator : ent, CHAN_AUTO, G_SoundIndex("sound/interface/secret_area"));

	if (ent->genericValue1 <= 0)
	{
		// the map does not say how many there are
		return;
	}

	if (ent->count == 1)
	{
		trap->SendServerCommand(-1, "cp \"^1One secret remains.\n\"");
	}
	else if (ent->count <= 0)
	{
		trap->SendServerCommand(-1, "cp \"^1All secrets have been found!\n\"");
		ent->use = 0;
	}
	else
	{
		trap->SendServerCommand(-1, va("cp \"^4%i / %i^1 Secrets Found\n\"", ent->genericValue1 - ent->count,
			ent->genericValue1));
	}
}

/*QUAKED target_secret - keeps count of the number of secret areas left undiscovered
on the map.
count - number of secret areas on map
*/
void SP_target_secret(gentity_t* self)
{
	self->use = Use_Secret;
	self->genericValue1 = self->count;
	G_SoundIndex("sound/interface/secret_area");
}

/*
check to see if this is a good spawnpoint if not, return false.  In addition, move the
spawn location vector down to the ground.
*/
qboolean CheckforGoodSpawnPoint(vec3_t location, const qboolean playersolidcheck)
{
	trace_t tr = { 0 };
	vec3_t locend = { 0 };
	const vec3_t playerMins = { -15, -15, DEFAULT_MINS_2 };
	const vec3_t playerMaxs = { 15, 15, DEFAULT_MAXS_2 };

	VectorCopy(location, locend);
	locend[2] -= 900;
	location[2] += 9;

	//use a playersolid check, otherwise just check solid
	const int mask = playersolidcheck ? MASK_PLAYERSOLID : MASK_SOLID;

	trap->Trace(&tr, location, playerMins, playerMaxs, locend, -1, mask, qfalse, 0, 0);

	// DH 2026-12-09: under a low ceiling the lift of 9 (and the 9 more of a neighbouring spot) put his head into it,
	// and a free point counted as taken. ns_hideout: the player start on the garbage cart has less than 9 of air over
	// a player's head, so he began the mission 60 further along the cart - and it tipped him into the press, where
	// SP's player is set down on the ledge. Come back down: the point is free if he fits at the height it has.
	const float lifted = location[2];

	for (int lowered = 0; tr.startsolid && lowered < 18; lowered++)
	{
		location[2] -= 1.0f;
		trap->Trace(&tr, location, playerMins, playerMaxs, locend, -1, mask, qfalse, 0, 0);
	}

	const float free_height = location[2]; // the highest he fits at

	if (tr.startsolid || tr.fraction == 1)
	{
		//either inside a solid or over a cliff
		location[2] = lifted; // (what a caller got back before)
		return qfalse;
	}

	VectorCopy(tr.endpos, location);

	location[2] += 9;
	if (free_height < lifted && location[2] > free_height - 9.0f)
	{
		// under that ceiling: also with the 9 more a caller puts on top he stays below it
		location[2] = free_height - 9.0f > tr.endpos[2] ? free_height - 9.0f : tr.endpos[2];
	}
	return qtrue;
}

#define FLAG_TELETOSAVE		1
extern qboolean SPSpawnpointCheck(vec3_t spawnloc);
static qboolean G_MissionPlayerUp(const gentity_t* ent);

void Use_Autosave(gentity_t* ent, gentity_t* other, const gentity_t* activator)
{
	// (no activator - a script or a relay fired it: the checkpoint is where the target_autosave stands; in Missions where
	// the players are, below)

	gentity_t* oldspawn = NULL;
	vec3_t spawnloc = { 0 };
	vec3_t spawnang = { 0 };
	vec3_t nearTo = { 0 };
	const gentity_t* spotOwner = NULL; // whose place the checkpoint is

	VectorCopy(ent->s.origin, nearTo);
	if (activator && activator->client && activator->NPC)
	{
		if (level.gametype != GT_SINGLE_PLAYER)
		{
			// NPCs should not trigger autosaves
			return;
		}
		// Missions (2026-12-10): SP saves wherever its autosave is used from - a script's "use" inside an "affect <NPC>"
		// block (kejim_post enter_lift: Jan, on his way into the lift) or an NPC's death target (doom_shields: Galak's
		// mech). Turned away here, those two maps never saved their checkpoint: a death went back to the map start.
		VectorCopy(activator->r.currentOrigin, nearTo);
		activator = NULL;
	}

	if (activator && activator->client && activator->health > 0)
	{
		spotOwner = activator;
	}
	else if (level.gametype == GT_SINGLE_PLAYER)
	{
		// Missions (DH 2026-12-10): SP's save keeps the player where he stands, not at the target_autosave - kejim_post's
		// stands at the shuttle, the map start, so a death there sent everyone back to the beginning. Fired by a script
		// or an NPC, the checkpoint is the place of the player who is up nearest to that NPC (else to the target_autosave)
		float best = 0.0f;
		for (int i = 0; i < level.maxclients; i++)
		{
			const gentity_t* player = &g_entities[i];
			if (G_MissionPlayerUp(player))
			{
				const float dist = DistanceSquared(player->client->ps.origin, nearTo);
				if (!spotOwner || dist < best)
				{
					spotOwner = player;
					best = dist;
				}
			}
		}
	}

	if (spotOwner)
	{
		VectorCopy(spotOwner->client->ps.origin, spawnloc);
		VectorSet(spawnang, 0, spotOwner->client->ps.viewangles[YAW], 0);
	}
	else
	{
		VectorCopy(ent->s.origin, spawnloc);
		VectorSet(spawnang, 0, ent->s.angles[YAW], 0);
	}

	// (as JACoop: a checkpoint is on the floor, not where its activator was in the air)
	{
		const vec3_t box_mins = { -15.0f, -15.0f, -24.0f };
		const vec3_t box_maxs = { 15.0f, 15.0f, 40.0f };
		vec3_t up = { 0 }, down = { 0 };
		trace_t tr = { 0 };
		VectorCopy(spawnloc, up);
		up[2] += 8.0f;
		VectorCopy(spawnloc, down);
		down[2] -= 512.0f;
		trap->Trace(&tr, up, box_mins, box_maxs, down, spotOwner ? spotOwner->s.number : ENTITYNUM_NONE,
			MASK_PLAYERSOLID, qfalse, 0, 0);
		if (!tr.startsolid && !tr.allsolid && tr.fraction < 1.0f && tr.plane.normal[2] >= 0.7f)
		{
			VectorCopy(tr.endpos, spawnloc);
		}
	}

	while ((oldspawn = G_Find(oldspawn, FOFS(classname), "info_player_deathmatch")) != NULL)
	{
		// increase the other spawn's sequential number
		oldspawn->genericValue1++;
	}

	if (!CheckforGoodSpawnPoint(spawnloc, qfalse))
	{
		trap->SendServerCommand(-1, "cp \"^1Bad spawnpoint in Use_Autosave()..\n\"");
	}

	gentity_t* spawn = G_Spawn();

	if (spawn)
	{
		spawn->classname = "info_player_deathmatch";
		VectorCopy(spawnang, spawn->s.angles);
		VectorCopy(spawnloc, spawn->s.origin);
	}

	if (activator && activator->client && activator->client->pers.netname)
	{
		trap->SendServerCommand(-1,
			va("cp \"%s^1 Reached Checkpoint.\n\"", activator->client->pers.netname));
	}
	else
	{
		trap->SendServerCommand(-1, "cp \"^1Reached Checkpoint.\n\"");
	}

	if (ent->spawnflags & FLAG_TELETOSAVE)
	{
		// teleport all players to the savepoint

		for (int counter = 0; counter < MAX_CLIENTS; counter++)
		{
			gentity_t* player = &g_entities[counter];

			if (!player->inuse ||
				!player->client ||
				player->client->pers.connected != CON_CONNECTED ||
				player->client->sess.sessionTeam == TEAM_SPECTATOR ||
				player->health <= 0 ||
				(activator && activator->client && activator->s.number == player->s.number))
			{
				continue;
			}

			if (SPSpawnpointCheck(spawnloc))
			{
				// flip teleport flag to prevent client lerp
				int flags = player->client->ps.eFlags & EF_TELEPORT_BIT;
				flags ^= EF_TELEPORT_BIT;
				player->client->ps.eFlags = flags;

				// set origin
				G_SetOrigin(player, spawnloc);
				VectorCopy(spawnloc, player->client->ps.origin);

				// set angles
				SetClientViewAngle(player, spawnang);

				trap->LinkEntity((sharedEntity_t*)player);
			}
			else
			{
				Com_Printf("Warning: Client %i couldn't spawn at savegame.\n",
					player->s.number);
			}
		}
	}

	if (level.gametype == GT_SINGLE_PLAYER)
	{
		// Missions: the checkpoint is saved (a restart / continue starts here)
		G_MissionCheckpointReached(ent, spawnloc, spawnang[YAW]);
	}

	ent->touch = 0;
	ent->use = 0;
}
/*QUAKED target_gravity_change (1 0 0) (-4 -4 -4) (4 4 4) GLOBAL
SP entity (JO doom_shields), for Missions. "gravity" - Normal = 800.
GLOBAL - the gravity of the whole map until it ends (not g_gravity, so a mission restart or the next map are
normal again). Without GLOBAL (no campaign map uses it) it does nothing in MP: client gravity is set every frame.
*/
static void target_gravity_change_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	G_ActivateBehavior(self, BSET_USE);

	if (self->spawnflags & 1)
	{
		level.missionGravitySet = qtrue;
		level.missionGravity = self->speed;
	}
}

/*
============================================================================
Missions: downed / revive (Claude 2026-11-11, from JACoop's design; g_missionRevive, default 1)

A lethal hit puts a player down instead of killing him, while another player in the game is still up: he lies on the
ground at 1 health, damage can't finish him, enemies leave him, he can't move or fight. A teammate who stands next to
him and holds USE for 3 s brings him back with 40 % of his max health. Unhelped for 60 s (or holding JUMP for 2 s to
give up) he really dies and respawns at the checkpoint as before. Falls, crushers, drowning, lava, trigger_hurt and
suicide still kill at once. When nobody is up any more, everyone down really dies and respawns at the checkpoint (with
g_missionTeamDownRestart 1, G_MissionWipeCheck takes the mission back to the last checkpoint, the map fresh).

2026-12-13 (Jace, DH):
- A player is revived three times in one life at most (g_missionReviveMax, 0 = no limit): the lethal hit after that
  kills him as it would without the revive. Respawned, he has his three again.
- Several players can revive the same one at once, and it goes that many times as fast: two take 1.5 s, three 1 s.
  Each reviver's time counts (reviveWork: the ms of work done, one reviver does one a ms); the bars on the screens
  are sent again whenever the number of revivers changes. A reviver counts while he has worked within the last
  MISSION_REVIVER_ACTIVE ms - so one who is shot down or leaves in the middle of it no longer blocks the others (before,
  the downed player stayed "taken" by him until he bled out).

2026-12-14 (Jace, DH) - Team Revive (g_missionTeamRevive, default 1):
- A reviver who has a team force power (Team Heal or Team Energize; a mission lets a player pick them as a team game
  does, and with the character's force powers these two stay his own pick) works faster: 1.5, 2 and 3 times at level
  1, 2 and 3 - alone he needs 2 s, 1.5 s and 1 s in place of 3 s. It adds up with several revivers (one at level 3
  and one without: four times, 0.75 s). The bar says "Team Revive" and how fast it goes.
============================================================================
*/
#define MISSION_DOWN_BLEED		60000	// ms down before he dies
#define MISSION_DOWN_REVIVE		3000	// ms of USE held next to him
#define MISSION_DOWN_RANGE		96.0f	// how close the reviver must be
#define MISSION_DOWN_GIVEUP		2000	// ms of JUMP held to give up
#define MISSION_REVIVER_ACTIVE	250		// ms since his last work that a reviver still counts as at it

typedef struct
{
	int downTime;		// level.time he went down, 0 = up
	int reviverTime[MAX_CLIENTS];	// level.time each client last worked on reviving him, 0 = not at it
	float reviveWork;	// ms of revive done (MISSION_DOWN_REVIVE brings him back; n revivers do n a ms)
	int reviveWorkTime;	// level.time reviveWork was last counted up
	int reviveBar;		// the number of revivers the bars on the screens were last sent for, 0 = no bar
	int revives;		// times he has been revived in this life (g_missionReviveMax)
	int giveUpStart;	// level.time he started holding JUMP, 0 = not
	int nextNote;		// next progress print
	vec3_t safeOrigin;	// last ground he stood on (pit rescue)
	float safeYaw;
	int safeTime;		// 0 = none yet
} missionDown_t;

static missionDown_t missionDown[MAX_GENTITIES]; // players, and mission NPCs (2026-12-17: G_MissionCriticalNPC)
static qboolean missionReviveUseHeld[MAX_CLIENTS]; // (2026-12-21) he revived someone and still holds USE (G_MissionUseIsRevive)
extern void G_SetAnim(gentity_t* ent, usercmd_t* ucmd, int setAnimParts, int anim, int setAnimFlags, int blendTime);
static int missionDownLevel = -1;
static vmCvar_t g_missionRevive;
static vmCvar_t g_missionReviveMax;
static vmCvar_t g_missionTeamRevive;
static vmCvar_t g_missionPitRescue;
static vmCvar_t g_missionNPCRevive;

static void G_MissionDownInit(void)
{
	static qboolean registered = qfalse;
	if (!registered)
	{
		trap->Cvar_Register(&g_missionRevive, "g_missionRevive", "1", CVAR_ARCHIVE);
		trap->Cvar_Register(&g_missionReviveMax, "g_missionReviveMax", "3", CVAR_ARCHIVE);
		trap->Cvar_Register(&g_missionTeamRevive, "g_missionTeamRevive", "1", CVAR_ARCHIVE);
		trap->Cvar_Register(&g_missionPitRescue, "g_missionPitRescue", "1", CVAR_ARCHIVE);
		trap->Cvar_Register(&g_missionNPCRevive, "g_missionNPCRevive", "1", CVAR_ARCHIVE);
		registered = qtrue;
	}
	trap->Cvar_Update(&g_missionRevive);
	trap->Cvar_Update(&g_missionReviveMax);
	trap->Cvar_Update(&g_missionTeamRevive);
	trap->Cvar_Update(&g_missionPitRescue);
	trap->Cvar_Update(&g_missionNPCRevive);
	if (missionDownLevel != level.startTime)
	{
		missionDownLevel = level.startTime;
		memset(missionDown, 0, sizeof missionDown);
		memset(missionReviveUseHeld, 0, sizeof missionReviveUseHeld);
	}
}

qboolean G_MissionIsDowned(const int clientNum)
{
	if (level.gametype != GT_SINGLE_PLAYER || clientNum < 0 || clientNum >= MAX_GENTITIES) // (a player or a mission NPC)
	{
		return qfalse;
	}
	G_MissionDownInit();
	return missionDown[clientNum].downTime ? qtrue : qfalse;
}

// (2026-12-21) this player's USE is for reviving: someone down (a player or a mission NPC) is within his reviving
// reach, or he has just revived someone and still holds the key. The talk menu (g_pazaak.c Shop_CanTalk) took USE
// then - "buy / pazaak" came up over and over while he held it next to a downed prisoner.
qboolean G_MissionUseIsRevive(const gentity_t* player)
{
	if (level.gametype != GT_SINGLE_PLAYER || !player || !player->client)
	{
		return qfalse;
	}
	G_MissionDownInit();
	if (player->s.number < MAX_CLIENTS && missionReviveUseHeld[player->s.number])
	{
		return qtrue;
	}
	for (int i = 0; i < level.num_entities && i < MAX_GENTITIES; i++)
	{
		const gentity_t* other = &g_entities[i];
		if (i == player->s.number || !missionDown[i].downTime || !other->inuse || !other->client)
		{
			continue;
		}
		if (Distance(player->client->ps.origin, other->client->ps.origin) < MISSION_DOWN_RANGE)
		{
			return qtrue;
		}
	}
	return qfalse;
}

// ClientSpawn: a (re)spawned player is up
// the players at work on reviving him now (first: one of them)
static int G_MissionRevivers(const missionDown_t* d, int* first)
{
	int n = 0;
	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		if (d->reviverTime[i] && level.time >= d->reviverTime[i] && level.time - d->reviverTime[i] <= MISSION_REVIVER_ACTIVE)
		{
			if (!n && first)
			{
				*first = i;
			}
			n++;
		}
	}
	return n;
}
// Team Revive: how fast this player revives - 1 without a team force power, 1.5 / 2 / 3 at its level 1 / 2 / 3
static float G_MissionReviverRate(const int clientNum)
{
	static const float rate[4] = { 1.0f, 1.5f, 2.0f, 3.0f };
	const gclient_t* client = clientNum >= 0 && clientNum < MAX_CLIENTS ? g_entities[clientNum].client : NULL;
	int rank = 0;

	G_MissionDownInit();
	if (!client || !g_missionTeamRevive.integer)
	{
		return 1.0f;
	}
	if (client->ps.fd.forcePowersKnown & 1 << FP_TEAM_HEAL)
	{
		rank = client->ps.fd.forcePowerLevel[FP_TEAM_HEAL];
	}
	if (client->ps.fd.forcePowersKnown & 1 << FP_TEAM_FORCE && client->ps.fd.forcePowerLevel[FP_TEAM_FORCE] > rank)
	{
		rank = client->ps.fd.forcePowerLevel[FP_TEAM_FORCE];
	}
	return rate[rank < 0 ? 0 : rank > 3 ? 3 : rank];
}

// the work the players at it now do together in one ms (one reviver without a team power: 1), 0 = nobody is at it
static float G_MissionReviveSpeed(const missionDown_t* d)
{
	float speed = 0.0f;
	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		if (d->reviverTime[i] && level.time >= d->reviverTime[i] && level.time - d->reviverTime[i] <= MISSION_REVIVER_ACTIVE)
		{
			speed += G_MissionReviverRate(i);
		}
	}
	return speed;
}

// that speed as the number the bars remember (reviveBar): another one = send the bars again
static int G_MissionReviveMark(const missionDown_t* d)
{
	return (int)(G_MissionReviveSpeed(d) * 100.0f + 0.5f);
}

// The revive bar (2026-12-12, Jace): the revivers and the downed player see a bar that runs down like the grenade
// cook bar, with who is reviving whom over it (cgame "mdrevive <start> <length> <label>"; "mdrevive 0": gone). It
// took the place of the "... 3, 2, 1" centre prints. Sent again when the number of revivers changes: start and
// length are made up so that the bar stands where the work stands now and is empty when it will be done at this
// number of revivers. A reviver who is no longer at it loses his bar; with nobody left, the downed player's goes too.
static const char* G_MissionDownName(const gentity_t* ent);

static void G_MissionReviveBars(const int downed)
{
	if (downed < 0 || downed >= MAX_GENTITIES)
	{
		return;
	}
	missionDown_t* d = &missionDown[downed];
	int first = -1;
	const int n = G_MissionRevivers(d, &first);
	const float speed = G_MissionReviveSpeed(d);
	const int length = n > 0 && speed > 0.0f ? (int)(MISSION_DOWN_REVIVE / speed) : MISSION_DOWN_REVIVE;
	float done = d->reviveWork / MISSION_DOWN_REVIVE;
	done = done < 0.0f ? 0.0f : done > 1.0f ? 1.0f : done;
	const int start = level.time - (int)(done * length);
	char label[128] = { 0 };

	Com_sprintf(label, sizeof label, n > 1 ? "Reviving %s" S_COLOR_WHITE " (x%i)" : "Reviving %s" S_COLOR_WHITE,
		G_MissionDownName(&g_entities[downed]), n);
	if (speed > (float)n + 0.01f)
	{
		// a team force power among them: Team Revive, and how fast it goes
		Com_sprintf(label, sizeof label, "Team Revive: %s" S_COLOR_WHITE " (x%.1f)",
			G_MissionDownName(&g_entities[downed]), speed);
	}
	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		if (!d->reviverTime[i])
		{
			continue;
		}
		if (n > 0 && level.time >= d->reviverTime[i] && level.time - d->reviverTime[i] <= MISSION_REVIVER_ACTIVE)
		{
			trap->SendServerCommand(i, va("mdrevive %i %i \"%s\"", start, length, label));
		}
		else
		{
			d->reviverTime[i] = 0;
			trap->SendServerCommand(i, "mdrevive 0");
		}
	}
	d->reviveBar = G_MissionReviveMark(d);
	if (downed >= MAX_CLIENTS)
	{
		return; // a mission NPC: no screen of its own
	}
	if (n <= 0)
	{
		trap->SendServerCommand(downed, "mdrevive 0");
		return;
	}
	if (n > 1)
	{
		Com_sprintf(label, sizeof label, "%i players are reviving you", n);
	}
	else
	{
		Com_sprintf(label, sizeof label, "%s" S_COLOR_WHITE " is reviving you",
			first >= 0 && g_entities[first].client ? g_entities[first].client->pers.netname : "");
	}
	trap->SendServerCommand(downed, va("mdrevive %i %i \"%s\"", start, length, label));
}

// nobody is reviving him any more (revived, dead or gone): the bars go
static void G_MissionReviveBarsOff(const int downed)
{
	missionDown_t* d = &missionDown[downed];
	qboolean any = d->reviveBar > 0 ? qtrue : qfalse;
	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		if (d->reviverTime[i])
		{
			d->reviverTime[i] = 0;
			trap->SendServerCommand(i, "mdrevive 0");
			any = qtrue;
		}
	}
	if (any && downed < MAX_CLIENTS)
	{
		trap->SendServerCommand(downed, "mdrevive 0");
	}
	d->reviveBar = 0;
	d->reviveWork = 0.0f;
}

void G_MissionClearDown(const int clientNum)
{
	if (clientNum < 0 || clientNum >= MAX_GENTITIES)
	{
		return;
	}
	G_MissionDownInit();
	if (missionDown[clientNum].downTime)
	{
		g_entities[clientNum].flags &= ~FL_NOTARGET;
	}
	G_MissionReviveBarsOff(clientNum); // (revived, dead or gone: the bars go)
	memset(&missionDown[clientNum], 0, sizeof missionDown[clientNum]);
}

// a mission NPC for the checkpoint state (g_missionstate.c, 2026-12-23): how often he was revived in this life
int G_MissionDownRevives(const int entNum)
{
	return entNum >= MAX_CLIENTS && entNum < MAX_GENTITIES && missionDownLevel == level.startTime
		? missionDown[entNum].revives : 0;
}

// ... and back as he was at the checkpoint. Down again with the whole time: with the rest of it every return could be his
// death before anybody is with him
void G_MissionDownRestore(gentity_t* ent, const qboolean down, const int revives)
{
	if (level.gametype != GT_SINGLE_PLAYER || !ent || !ent->client || !ent->NPC || ent->s.number < MAX_CLIENTS)
	{
		return;
	}
	G_MissionDownInit();
	missionDown_t* d = &missionDown[ent->s.number];
	d->revives = revives > 0 ? revives : 0;
	if (!down)
	{
		return;
	}
	d->downTime = level.time;
	d->nextNote = 0;
	ent->health = 1;
	ent->client->ps.stats[STAT_HEALTH] = 1;
	ent->flags |= FL_NOTARGET;
	ent->enemy = NULL;
}

// a player in the game who is up (alive and not down)
static qboolean G_MissionPlayerUp(const gentity_t* ent)
{
	return G_MissionInGame(ent) && ent->health > 0 && ent->client->ps.pm_type != PM_DEAD
		&& !missionDown[ent->s.number].downTime ? qtrue : qfalse;
}

static qboolean G_MissionSomeoneElseUp(const int clientNum)
{
	for (int i = 0; i < level.maxclients; i++)
	{
		if (i != clientNum && G_MissionPlayerUp(&g_entities[i]))
		{
			return qtrue;
		}
	}
	return qfalse;
}

/*
Mission NPCs (2026-12-17, Jace): the NPCs a mission fails without (escorts, those you defend - SP's FL_GODMODE list in
NPC_stats.cpp) are put down by a lethal hit as a player is, instead of dying: they lie there, enemies leave them, and
a player who holds USE next to one revives it (with the same bar, Team Revive and 40 % of its health). Unhelped for
MISSION_DOWN_BLEED it dies; revived g_missionReviveMax times in its life, the next lethal hit kills it - and the
mission fails as before. g_missionNPCRevive 0: they die as before. Anyone down (player or NPC) has the downed symbol
over him on every screen (cgame "mddowned", cg_draw.c).
*/
qboolean G_MissionCriticalNPC(const gentity_t* ent)
{
	static const char* const critical[] = {
		"rosh_penin_noforce", "chewie", "chewie2", "jan", "jan2", "JanJK2", "lando",
		"prisoner", "prisoner2", "prisoner3", "prisoner4", "prisoner5", "prisoner6", "prisoner7", "prisoner8",
		"elder", "elder2", "elder3", "elder4", "elder5", "elder6", "elder7", "elder8", "LukeJK2"
	};

	if (!g_missionNPCRevive.integer || !ent || !ent->inuse || !ent->NPC || !ent->client || !ent->NPC_type
		|| ent->client->playerTeam != NPCTEAM_PLAYER)
	{
		return qfalse;
	}
	switch (ent->client->NPC_class)
	{
	case CLASS_LANDO:
	case CLASS_JAN:
	case CLASS_PRISONER:
		return qtrue;
	default:
		break;
	}
	for (int i = 0; i < (int)ARRAY_LEN(critical); i++)
	{
		if (!Q_stricmp(ent->NPC_type, critical[i]))
		{
			return qtrue;
		}
	}
	return qfalse;
}

// who is down, for the prints and the bars
static const char* G_MissionDownName(const gentity_t* ent)
{
	if (ent->s.number < MAX_CLIENTS)
	{
		return ent->client ? ent->client->pers.netname : "";
	}
	return ent->fullName && ent->fullName[0] ? ent->fullName : ent->NPC_type ? ent->NPC_type : "";
}

// G_FreeEntity: a mission NPC that goes - the next one in its slot is not down
void G_MissionForgetDown(const int entNum)
{
	if (entNum < MAX_CLIENTS || entNum >= MAX_GENTITIES || missionDownLevel != level.startTime
		|| !missionDown[entNum].downTime && !missionDown[entNum].revives)
	{
		return;
	}
	G_MissionClearDown(entNum);
}

// everyone down, for the symbols over them (cgame "mddowned <entity numbers>"): sent when it changes, and again every
// 2 s while anyone is down (for a player who joins)
static void G_MissionDownedList(void)
{
	static int lastLevel = -1, nextSend;
	static char lastList[MAX_STRING_CHARS] = { 0 };
	char list[MAX_STRING_CHARS] = { 0 };

	if (lastLevel != level.startTime)
	{
		lastLevel = level.startTime;
		lastList[0] = '\0';
		nextSend = 0;
	}
	for (int i = 0; i < level.num_entities && i < MAX_GENTITIES; i++)
	{
		const gentity_t* ent = &g_entities[i];
		if (missionDown[i].downTime && ent->inuse && ent->client && ent->health > 0
			&& strlen(list) + 8 < sizeof list)
		{
			Q_strcat(list, sizeof list, va(" %i", i));
		}
	}
	if (strncmp(list, lastList, sizeof lastList) || list[0] && level.time >= nextSend)
	{
		Q_strncpyz(lastList, list, sizeof lastList);
		nextSend = level.time + 2000;
		trap->SendServerCommand(-1, va("mddowned%s", list));
	}
}

/*
Pit rescue (JACoop's, g_missionPitRescue, default 1): where each player last stood on solid ground, alive, up and
nearly still, so a fall into a pit (or a trigger_hurt) puts him down back there instead of killing him. The spot is
his own and a few seconds old at most, so a teammate can walk to it and revive him.
*/
static qboolean G_MissionOnSolidGround(const gentity_t* ent)
{
	trace_t tr = { 0 };
	vec3_t end = { 0 };

	VectorCopy(ent->r.currentOrigin, end);
	end[2] -= 24.0f;
	trap->Trace(&tr, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, end, ent->s.number, ent->clipmask, qfalse, 0, 0);
	return !tr.startsolid && !tr.allsolid && tr.fraction < 1.0f && tr.plane.normal[2] >= 0.7f ? qtrue : qfalse;
}

static void G_MissionRememberSafeGround(const gentity_t* ent)
{
	missionDown_t* d = &missionDown[ent->s.number];

	if (!G_MissionOnSolidGround(ent)
		|| VectorLengthSquared(ent->client->ps.velocity) > 40.0f * 40.0f	// a jump, a slide: wait for him to settle
		|| ent->watertype & (CONTENTS_LAVA | CONTENTS_SLIME)
		|| ent->client->ps.emplacedIndex // on an emplaced gun
		|| ent->client->ps.m_iVehicleNum)
	{
		return;
	}
	VectorCopy(ent->r.currentOrigin, d->safeOrigin);
	d->safeYaw = ent->client->ps.viewangles[YAW];
	d->safeTime = level.time;
}

static void G_MissionPitRescue(gentity_t* ent, const missionDown_t* d)
{
	trace_t tr = { 0 };
	vec3_t org = { 0 }, end = { 0 }, angles = { 0 };

	// on the floor under the spot
	VectorCopy(d->safeOrigin, org);
	VectorCopy(org, end);
	end[2] -= 256.0f;
	trap->Trace(&tr, org, ent->r.mins, ent->r.maxs, end, ent->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);
	if (!tr.startsolid && !tr.allsolid && tr.fraction < 1.0f)
	{
		VectorCopy(tr.endpos, org);
	}

	G_SetOrigin(ent, org);
	VectorCopy(org, ent->client->ps.origin);
	VectorClear(ent->client->ps.velocity);
	ent->client->ps.pm_time = 0;
	ent->client->ps.pm_flags &= ~PMF_TIME_KNOCKBACK;
	VectorSet(angles, 0, d->safeYaw, 0);
	SetClientViewAngle(ent, angles);
	ent->client->ps.groundEntityNum = ENTITYNUM_WORLD;
	ent->client->ps.eFlags ^= EF_TELEPORT_BIT; // a jump, not a slide up from the bottom of the pit
	trap->LinkEntity((sharedEntity_t*)ent);
}
// the entity a G_Damage under way disintegrates if it kills him (a full sniper shot, repulse, lightning on a gunner, the
// taser's bolt); ENTITYNUM_NONE otherwise
int g_disintegratingHit = ENTITYNUM_NONE;

/*
G_Damage, when a hit would kill targ (or targ is already down): qtrue = he stays down at 1 health instead.
*/
qboolean G_MissionDownPlayer(gentity_t* targ, const int mod)
{
	if (targ && g_disintegratingHit == targ->s.number)
	{
		// a hit that disintegrates him: no body is left to revive, as in a rancor's mouth - he dies and respawns (DH
		// 2026-12-12). Put down, he kept his health of 1, and the disintegration (only at 0) never came
		return qfalse;
	}
	if (level.gametype == GT_SINGLE_PLAYER && targ && targ->NPC && targ->client && targ->s.number >= MAX_CLIENTS)
	{
		// a mission NPC (2026-12-17): down instead of dead, as a player
		G_MissionDownInit();
		if (!G_MissionCriticalNPC(targ) || targ->client->ps.pm_type == PM_DEAD)
		{
			return qfalse;
		}
		missionDown_t* nd = &missionDown[targ->s.number];
		if (targ->client->ps.eFlags2 & EF2_HELD_BY_MONSTER)
		{
			return qfalse; // eaten
		}
		if (nd->downTime)
		{
			return qtrue; // already down
		}
		if (g_missionReviveMax.integer > 0 && nd->revives >= g_missionReviveMax.integer)
		{
			return qfalse; // revived as often as one life allows
		}
		switch (mod)
		{
		case MOD_WATER:
		case MOD_SLIME:
		case MOD_LAVA:
		case MOD_CRUSH:
		case MOD_TELEFRAG:
		case MOD_SUICIDE:
		case MOD_TRIGGER_HURT:
		case MOD_FALLING:
			return qfalse; // drowned, burnt, crushed, fallen: straight to death
		default:
			break;
		}
		nd->downTime = level.time;
		memset(nd->reviverTime, 0, sizeof nd->reviverTime);
		nd->reviveWork = 0.0f;
		nd->reviveWorkTime = 0;
		nd->reviveBar = 0;
		nd->giveUpStart = 0;
		nd->nextNote = level.time + 10000;
		for (int fp = 0; fp < NUM_FORCE_POWERS; fp++)
		{
			if (targ->client->ps.fd.forcePowerDuration[fp] || targ->client->ps.fd.forcePowersActive & 1 << fp)
			{
				WP_ForcePowerStop(targ, (forcePowers_t)fp);
				targ->client->ps.fd.forcePowerDuration[fp] = 0;
			}
		}
		targ->client->ps.fd.forcePowersActive = 0;
		targ->flags |= FL_NOTARGET;
		targ->enemy = NULL;
		for (int i = MAX_CLIENTS; i < level.num_entities; i++)
		{
			gentity_t* other = &g_entities[i];
			if (other->inuse && other->NPC && other->enemy == targ)
			{
				other->enemy = NULL; // its attackers leave it
			}
		}
		trap->SendServerCommand(-1, va("cp \"%s" S_COLOR_RED " is down!\n" S_COLOR_WHITE
			"Stand next to %s and hold USE to revive.\n\"", G_MissionDownName(targ),
			targ->client->NPC_class == CLASS_JAN || !Q_stricmpn(targ->NPC_type, "jan", 3) ? "her" : "him"));
		return qtrue;
	}
	if (level.gametype != GT_SINGLE_PLAYER || !targ || !targ->client || targ->NPC || targ->s.number >= MAX_CLIENTS
		|| !G_MissionInGame(targ) || targ->client->ps.pm_type == PM_DEAD)
	{
		return qfalse;
	}
	G_MissionDownInit();
	missionDown_t* d = &missionDown[targ->s.number];
	if (targ->client->ps.eFlags2 & EF2_HELD_BY_MONSTER)
	{
		// in a rancor's or a wampa's hand or mouth (also when he was down already): eaten or mauled, nothing is left to
		// revive - he dies and respawns at the checkpoint, as after giving up. Downed there, the rancor swallowed him
		// alive: he lay inside it, unseen, for the whole countdown (2026-12-12, the team)
		return qfalse;
	}
	if (d->downTime)
	{
		return qtrue; // already down: damage doesn't finish him (bleeding out, giving up or a team wipe do)
	}
	if (!g_missionRevive.integer || targ->client->ps.m_iVehicleNum)
	{
		return qfalse;
	}
	if (g_missionReviveMax.integer > 0 && d->revives >= g_missionReviveMax.integer)
	{
		return qfalse; // revived as often as one life allows: this hit kills him (Jace 2026-12-13)
	}
	switch (mod)
	{
	case MOD_WATER:
	case MOD_SLIME:
	case MOD_LAVA:
	case MOD_CRUSH:
	case MOD_TELEFRAG:
	case MOD_SUICIDE:
		return qfalse; // drowned, burnt, crushed, "kill": straight to death
	default:
		break;
	}
	if (!G_MissionSomeoneElseUp(targ->s.number))
	{
		return qfalse; // the last one up: the team is down
	}

	// a fall into a pit (or a trigger_hurt): back on the last ground he stood on, down there (pit rescue)
	const qboolean pit = mod == MOD_TRIGGER_HURT || mod == MOD_FALLING && !G_MissionOnSolidGround(targ) ? qtrue : qfalse;
	if (pit)
	{
		if (!g_missionPitRescue.integer || !d->safeTime)
		{
			return qfalse;
		}
		G_MissionPitRescue(targ, d);
	}

	d->downTime = level.time;
	memset(d->reviverTime, 0, sizeof d->reviverTime);
	d->reviveWork = 0.0f;
	d->reviveWorkTime = 0;
	d->reviveBar = 0;
	d->giveUpStart = 0;
	d->nextNote = level.time + 5000;
	// his powers end as at death (WP_ForcePowersUpdate): each one stopped. Only clearing the bits left what the stop undoes -
	// the lightning's hand effect (activeForcePass) ran on while he was down and after his revive, a grip's victim
	// stayed caught, a loop sound went on (2026-12-12, DH). (Before the notarget: Force Projection's stop clears it)
	for (int fp = 0; fp < NUM_FORCE_POWERS; fp++)
	{
		if (targ->client->ps.fd.forcePowerDuration[fp] || targ->client->ps.fd.forcePowersActive & 1 << fp)
		{
			WP_ForcePowerStop(targ, (forcePowers_t)fp);
			targ->client->ps.fd.forcePowerDuration[fp] = 0;
		}
	}
	targ->flags |= FL_NOTARGET;
	targ->client->ps.fd.forcePowersActive = 0;
	trap->SendServerCommand(-1, va("cp \"%s" S_COLOR_RED " is down!\n" S_COLOR_WHITE "Stand next to him and hold USE to revive.\n\"",
		targ->client->pers.netname));
	return qtrue;
}

static void G_MissionReallyDie(gentity_t* ent)
{
	missionDown[ent->s.number].downTime = 0;
	G_MissionReviveBarsOff(ent->s.number);
	ent->flags &= ~FL_NOTARGET;
	ent->health = 0;
	ent->client->ps.stats[STAT_HEALTH] = 0;
	player_die(ent, ent, ent, 100000, ent->s.number < MAX_CLIENTS ? MOD_SUICIDE : MOD_UNKNOWN);
}

/*
NPC_Think, every think of a mission NPC (2026-12-17): qtrue = it is down - it lies there (its AI and scripts rest,
NPC_Think runs only its pmove) until revived or bled out.
*/
qboolean G_MissionDownNPCThink(gentity_t* self)
{
	if (level.gametype != GT_SINGLE_PLAYER || !self || !self->NPC || !self->client || self->s.number < MAX_CLIENTS)
	{
		return qfalse;
	}
	G_MissionDownInit();
	missionDown_t* d = &missionDown[self->s.number];
	if (!d->downTime)
	{
		return qfalse;
	}
	if (self->health <= 0 || self->client->ps.pm_type == PM_DEAD)
	{
		G_MissionClearDown(self->s.number);
		return qfalse;
	}
	if (level.time - d->downTime > MISSION_DOWN_BLEED)
	{
		trap->SendServerCommand(-1, va("cp \"%s" S_COLOR_RED " was not revived in time.\n\"", G_MissionDownName(self)));
		G_MissionReallyDie(self);
		return qtrue;
	}
	self->health = 1;
	self->client->ps.stats[STAT_HEALTH] = 1;
	self->client->ps.velocity[0] = self->client->ps.velocity[1] = 0;
	self->client->ps.forceHandExtend = HANDEXTEND_KNOCKDOWN;
	self->client->ps.forceHandExtendTime = level.time + 500;
	self->client->ps.forceDodgeAnim = 0;
	self->client->ps.eFlags &= ~EF_FIRING;
	self->enemy = NULL;
	if (d->reviveBar > 0 && G_MissionReviveMark(d) != d->reviveBar)
	{
		if (G_MissionRevivers(d, NULL) <= 0)
		{
			d->reviveWork = 0.0f;
		}
		G_MissionReviveBars(self->s.number);
	}
	if (level.time >= d->nextNote && d->reviveBar <= 0)
	{
		d->nextNote = level.time + 10000;
		trap->SendServerCommand(-1, va("cp \"%s" S_COLOR_RED " is down (%i s).\n" S_COLOR_WHITE "Hold USE next to %s to revive.\n\"",
			G_MissionDownName(self), (MISSION_DOWN_BLEED - (level.time - d->downTime) + 999) / 1000,
			self->client->NPC_class == CLASS_JAN || !Q_stricmpn(self->NPC_type, "jan", 3) ? "her" : "him"));
	}
	return qtrue;
}

/*
ClientThink, every player in Missions: a downed player's controls, pose, bleed-out and give-up; a player who is up
reviving the downed teammate he stands next to.
*/
extern qboolean G_MissionFastSkip(void); // g_ICARUScb.c

// a cutscene ran on fast for that long (g_ICARUScb.c G_CameraSkipFFEnd): it does not count for who lies there bleeding
void G_MissionDownShift(const int msec)
{
	if (msec <= 0 || level.gametype != GT_SINGLE_PLAYER)
	{
		return;
	}
	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		if (missionDown[i].downTime)
		{
			missionDown[i].downTime = missionDown[i].downTime + msec < level.time ? missionDown[i].downTime + msec : level.time;
		}
	}
}

void G_MissionDownThink(gentity_t* ent, usercmd_t* ucmd)
{
	if (level.gametype != GT_SINGLE_PLAYER || !ent->client || ent->s.number >= MAX_CLIENTS || ent->NPC)
	{
		return;
	}
	G_MissionDownInit();
	G_MissionDownedList(); // (the downed symbols, 2026-12-17)
	missionDown_t* d = &missionDown[ent->s.number];
	ent->client->ps.userInt1 &= ~USERINT1_DOWNED; // (set again below while he lies there)

	if (d->downTime)
	{
		if (ent->client->ps.pm_type == PM_DEAD || ent->health <= 0 || !G_MissionInGame(ent))
		{
			G_MissionClearDown(ent->s.number);
			return;
		}

		const qboolean jumping = ucmd->upmove > 0 ? qtrue : qfalse;
		if (jumping && !d->giveUpStart)
		{
			d->giveUpStart = level.time;
		}
		else if (!jumping)
		{
			d->giveUpStart = 0;
		}

		if (!G_MissionSomeoneElseUp(ent->s.number) || !G_MissionFastSkip() && level.time - d->downTime > MISSION_DOWN_BLEED
			|| d->giveUpStart && level.time - d->giveUpStart > MISSION_DOWN_GIVEUP)
		{
			G_MissionReallyDie(ent);
			return;
		}

		// lying there: no moving, fighting or using - but he may look around: the pmove holds his view angles
		// (PM_AdjustAnglesForKnockdown), the cgame turns the camera alone (CG_DownedLook; the team, 2026-12-13)
		ent->client->ps.userInt1 |= USERINT1_DOWNED;
		if (ent->client->ps.weapon == WP_SABER && ent->client->ps.saberHolstered < 2 && !ent->client->ps.saberInFlight)
		{
			// his lightsaber goes off (the team, 2026-12-13). Here and not once as he goes down: a thrown saber comes
			// back first. It stays off - Cmd_ToggleSaber_f refuses while forceHandExtend is set, and he cannot attack
			ent->client->ps.saberHolstered = 2;
			if (ent->client->saber[0].soundOff)
			{
				G_Sound(ent, CHAN_AUTO, ent->client->saber[0].soundOff);
			}
			if (ent->client->saber[1].soundOff && ent->client->saber[1].model[0])
			{
				G_Sound(ent, CHAN_AUTO, ent->client->saber[1].soundOff);
			}
			ent->client->ps.ManualBlockingFlags &= ~(1 << MBF_HOLDINGBLOCK);
			ent->client->ps.ManualBlockingFlags &= ~(1 << MBF_HOLDINGBLOCKANDATTACK);
		}
		ucmd->forwardmove = 0;
		ucmd->rightmove = 0;
		ucmd->upmove = 0;
		ucmd->buttons = 0;
		ent->health = 1;
		ent->client->ps.stats[STAT_HEALTH] = 1;
		ent->client->ps.velocity[0] = ent->client->ps.velocity[1] = 0;
		// on the ground: MP's knockdown (pmove holds BOTH_KNOCKDOWN1) kept going while he is down
		ent->client->ps.forceHandExtend = HANDEXTEND_KNOCKDOWN;
		ent->client->ps.forceHandExtendTime = level.time + 500;
		ent->client->ps.forceDodgeAnim = 0;

		if (d->reviveBar > 0 && G_MissionReviveMark(d) != d->reviveBar)
		{
			// a reviver stopped without letting go (shot down himself, gone): the bars for those who are left
			if (G_MissionRevivers(d, NULL) <= 0)
			{
				d->reviveWork = 0.0f;
			}
			G_MissionReviveBars(ent->s.number);
		}
		if (level.time >= d->nextNote && d->reviveBar <= 0)
		{
			d->nextNote = level.time + 5000;
			trap->SendServerCommand(ent->s.number, va("cp \"" S_COLOR_RED "You are down (%i s).\n" S_COLOR_WHITE
				"A teammate can revive you. Hold JUMP to give up.\n\"",
				(MISSION_DOWN_BLEED - (level.time - d->downTime) + 999) / 1000));
		}
		return;
	}

	// up: reviving?
	if (!G_MissionPlayerUp(ent))
	{
		return;
	}
	G_MissionRememberSafeGround(ent);
	int target = -1;
	if (!(ucmd->buttons & BUTTON_USE) && ent->s.number < MAX_CLIENTS)
	{
		missionReviveUseHeld[ent->s.number] = qfalse; // (he let go after a revive: USE talks again, G_MissionUseIsRevive)
	}
	if (ucmd->buttons & BUTTON_USE)
	{
		float best = MISSION_DOWN_RANGE;
		for (int i = 0; i < level.num_entities && i < MAX_GENTITIES; i++) // (players, and mission NPCs: 2026-12-17)
		{
			const gentity_t* other = &g_entities[i];
			if (i == ent->s.number || !missionDown[i].downTime
				|| (i < MAX_CLIENTS ? !G_MissionInGame(other) : !other->inuse || !other->client || other->health <= 0))
			{
				continue;
			}
			const float dist = Distance(ent->client->ps.origin, other->client->ps.origin);
			if (dist < best)
			{
				best = dist;
				target = i;
			}
		}
	}

	// let go of anyone else this player was reviving
	for (int i = 0; i < level.num_entities && i < MAX_GENTITIES; i++)
	{
		missionDown_t* od = &missionDown[i];
		if (od->reviverTime[ent->s.number] && i != target)
		{
			od->reviverTime[ent->s.number] = 0;
			trap->SendServerCommand(ent->s.number, "mdrevive 0");
			if (od->downTime)
			{
				if (G_MissionRevivers(od, NULL) <= 0)
				{
					od->reviveWork = 0.0f; // nobody is left at it: from the start next time
				}
				G_MissionReviveBars(i); // (the others' bars at their number now, or gone)
			}
		}
	}
	if (target < 0)
	{
		return;
	}

	missionDown_t* td = &missionDown[target];
	gentity_t* downed = &g_entities[target];
	{
		// the work since it was last counted, at the speed of the revivers of that time (before this one joins)
		// the work since it was last counted, at the number of revivers of that time (before this one joins)
		const int before = G_MissionRevivers(td, NULL);
		const float speedBefore = G_MissionReviveSpeed(td);
		if (before <= 0)
		{
			td->reviveWork = 0.0f;
		}
		else if (level.time > td->reviveWorkTime)
		{
			td->reviveWork += (float)(level.time - td->reviveWorkTime) * speedBefore;
		}
		td->reviveWorkTime = level.time;
	}
	td->reviverTime[ent->s.number] = level.time;
	td->nextNote = 0;
	if (G_MissionReviveMark(td) != td->reviveBar)
	{
		G_MissionReviveBars(target);
	}
	if (td->reviveWork >= MISSION_DOWN_REVIVE)
	{
		int health = downed->client->ps.stats[STAT_MAX_HEALTH] * 40 / 100;
		const int revives = td->revives + 1;
		char count[96] = { 0 };
		if (health < 1)
		{
			health = 1;
		}
		for (int i = 0; i < MAX_CLIENTS; i++)
		{
			// (2026-12-23, Jace) credits for the shop, for everyone who was at it
			if (i == ent->s.number || td->reviverTime[i] && level.time >= td->reviverTime[i]
				&& level.time - td->reviverTime[i] <= MISSION_REVIVER_ACTIVE)
			{
				G_Shop_Revived(&g_entities[i]);
			}
		}
		G_MissionClearDown(target);
		td->revives = revives; // (kept through the clear: it is this life's count)
		downed->health = health;
		downed->client->ps.stats[STAT_HEALTH] = health;
		// gets up (the knockdown's getup anim)
		downed->client->ps.forceHandExtend = HANDEXTEND_KNOCKDOWN;
		downed->client->ps.forceDodgeAnim = 1;
		downed->client->ps.forceHandExtendTime = level.time + 1000;
		if (g_missionReviveMax.integer > 0)
		{
			Com_sprintf(count, sizeof count, revives >= g_missionReviveMax.integer
				? S_COLOR_WHITE "Revive %i of %i: his last one.\n" : S_COLOR_WHITE "Revive %i of %i.\n",
				revives, g_missionReviveMax.integer);
		}
		if (downed->NPC)
		{
			downed->flags &= ~FL_NOTARGET; // (G_MissionClearDown cleared it already; to be sure)
		}
		trap->SendServerCommand(-1, va("cp \"%s" S_COLOR_GREEN " revived %s" S_COLOR_GREEN ".\n%s\"",
			ent->client->pers.netname, G_MissionDownName(downed), count));
		if (ent->s.number < MAX_CLIENTS)
		{
			missionReviveUseHeld[ent->s.number] = qtrue; // (no talk menu until he lets go of USE)
		}
		return;
	}
	// (the bar runs down on both screens: G_MissionReviveBar.) Kneeling at him and working on him (2026-12-12, Jace):
	// BOTH_CONSOLE1 on the upper body, BOTH_CROUCH1IDLE on the legs, held while he revives - the console anim's hold
	// keeps him in place (pmove: stiffenedUp); when he lets go the holds run out and he stands up as usual
	ucmd->forwardmove = 0;
	ucmd->rightmove = 0;
	ucmd->upmove = 0;
	if (ent->client->ps.legsAnim != BOTH_CROUCH1IDLE)
	{
		G_SetAnim(ent, NULL, SETANIM_LEGS, BOTH_CROUCH1IDLE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 100);
	}
	if (ent->client->ps.torsoAnim != BOTH_CONSOLE1)
	{
		G_SetAnim(ent, NULL, SETANIM_TORSO, BOTH_CONSOLE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 100);
	}
	if (ent->client->ps.legsAnim == BOTH_CROUCH1IDLE && ent->client->ps.legsTimer < 200)
	{
		ent->client->ps.legsTimer = 200;
	}
	if (ent->client->ps.torsoAnim == BOTH_CONSOLE1 && ent->client->ps.torsoTimer < 200)
	{
		ent->client->ps.torsoTimer = 200;
	}
}
#endif
