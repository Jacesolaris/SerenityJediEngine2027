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

#include "cgame/cgi_names.h"

// cg_playerstate.c -- this file acts on changes in a new playerState_t
// With normal play, this will be done after local prediction, but when
// following another player or playing back a demo, it will be checked
// when the snapshot transitions like all the other entities

#ifdef SP_GAME
#include "cgame/cg_media.h"

/*
==============
CG_CheckAmmo

If the ammo has gone low enough to generate the warning, play a sound
==============
*/
static void CG_CheckAmmo()
{
	int total = 0;
	int previous = 0;

#if 0

	// see about how many seconds of ammo we have remaining
	weapons = cg.snap->ps.stats[STAT_WEAPONS];
	total = 0;

	for (i = WP_SABER; i < WP_NUM_WEAPONS i++)
	{
		if (!(weapons & (1 << i)))
			continue;

		if (total >= 5000)
		{
			cg.lowAmmoWarning = 0;
			return;
		}
	}
#endif

	// Don't bother drawing the ammo warning when have no weapon selected
	if (cg.weaponSelect == WP_NONE)
	{
		return;
	}

	total = cg.snap->ps.ammo[weaponData[cg.weaponSelect].ammoIndex];

	if (total > weaponData[cg.weaponSelect].ammoLow) // Low on ammo?
	{
		cg.lowAmmoWarning = 0;
		return;
	}

	previous = cg.lowAmmoWarning;

	if (!total)
	{
		cg.lowAmmoWarning = 2;
	}
	else // Got a little left
	{
		cg.lowAmmoWarning = 1;
	}

	// play a sound on transitions
	if (cg.lowAmmoWarning != previous)
	{
		cgi_S_StartLocalSound(cgs.media.noAmmoSound, CHAN_LOCAL_SOUND);
	}
#else
#include "cgame/cg_local.h"

/*
==============
CG_CheckAmmo

If the ammo has gone low enough to generate the warning, play a sound
==============
*/
static void CG_CheckAmmo(void)
{
#if 0
	int		i;
	int		total;
	int		previous;
	int		weapons;

	// see about how many seconds of ammo we have remaining
	weapons = cg.snap->ps.stats[STAT_WEAPONS];
	total = 0;
	for (i = WP_BRYAR_PISTOL; i < WP_NUM_WEAPONS; i++) {
		if (!(WP_MASK_HAS(weapons, i))) {
			continue;
		}
		switch (i)
		{
		case WP_BRYAR_PISTOL:
		case WP_CONCUSSION:
		case WP_BRYAR_OLD:
		case WP_BLASTER:
		case WP_DISRUPTOR:
		case WP_BOWCASTER:
		case WP_REPEATER:
		case WP_Z6_ROTARY_CANNON:
		case WP_NOGHRI_STICK:
		case WP_TUSKEN_RIFLE:
		case WP_DEMP2:
		case WP_FLECHETTE:
		case WP_ROCKET_LAUNCHER:
		case WP_THERMAL:
		case WP_TRIP_MINE:
		case WP_DET_PACK:
		case WP_EMPLACED_GUN:
			total += cg.snap->ps.ammo[weaponData[i].ammoIndex] * 1000;
			break;
		default:
			total += cg.snap->ps.ammo[weaponData[i].ammoIndex] * 200;
			break;
		}
		if (total >= 5000) {
			cg.lowAmmoWarning = 0;
			return;
		}
	}

	previous = cg.lowAmmoWarning;

	if (total == 0) {
		cg.lowAmmoWarning = 2;
	}
	else {
		cg.lowAmmoWarning = 1;
	}

	if (cg.snap->ps.weapon == WP_SABER)
	{
		cg.lowAmmoWarning = 0;
	}

	// play a sound on transitions
	if (cg.lowAmmoWarning != previous) {
		trap->S_StartLocalSound(cgs.media.noAmmoSound, CHAN_LOCAL_SOUND);
	}
#endif
#endif
	//disabled silly ammo warning stuff for now
}

/*
==============
CG_DamageFeedback
==============
*/
static void CG_DamageFeedback(const int yaw_byte, const int pitch_byte, const int damage)
{
	float scale = 0.0f;

#ifndef SP_GAME
	// show the attacking player's head and name in corner
	cg.attackerTime = cg.time;
#endif

	//FIXME: Based on MOD, do different kinds of damage effects,
	//		for example, Borg damage could progressively tint screen green and raise FOV?

	// the lower on health you are, the greater the view kick will be
	const int health = cg.snap->ps.stats[STAT_HEALTH];
	if (health < 40)
	{
		scale = 1;
	}
	else
	{
		scale = 40.0 / health;
	}
	float kick = damage * scale;

	if (kick < 5)
		kick = 5;
	if (kick > 10)
		kick = 10;

	// if yaw and pitch are both 255, make the damage always centered (falling, etc)
	if (yaw_byte == 255 && pitch_byte == 255)
	{
		cg.damageX = 0;
		cg.damageY = 0;
		cg.v_dmg_roll = 0;
		cg.v_dmg_pitch = -kick;
	}
	else
	{
#ifdef SP_GAME
		vec3_t angles{};
#else
		vec3_t angles = { 0 };
#endif
		vec3_t dir = { 0 };
		// positional
		const float pitch = pitch_byte / 255.0 * 360;
		const float yaw = yaw_byte / 255.0 * 360;

		angles[PITCH] = pitch;
		angles[YAW] = yaw;
		angles[ROLL] = 0;

		AngleVectors(angles, dir, NULL, NULL);
		VectorSubtract(vec3_origin, dir, dir);

		float front = DotProduct(dir, cg.refdef.viewaxis[0]);
		const float left = DotProduct(dir, cg.refdef.viewaxis[1]);
		const float up = DotProduct(dir, cg.refdef.viewaxis[2]);

		dir[0] = front;
		dir[1] = left;
		dir[2] = 0;
		float dist = VectorLength(dir);
		if (dist < 0.1)
		{
			dist = 0.1f;
		}

		cg.v_dmg_roll = kick * left;

		cg.v_dmg_pitch = -kick * front;

		if (front <= 0.1)
		{
			front = 0.1f;
		}
		cg.damageX = -left / front;
		cg.damageY = up / dist;
	}

	// clamp the position
	if (cg.damageX > 1.0)
	{
		cg.damageX = 1.0;
	}
	if (cg.damageX < -1.0)
	{
		cg.damageX = -1.0;
	}

	if (cg.damageY > 1.0)
	{
		cg.damageY = 1.0;
	}
	if (cg.damageY < -1.0)
	{
		cg.damageY = -1.0;
	}

	// don't let the screen flashes vary as much
	if (kick > 10)
	{
		kick = 10;
	}
	cg.damageValue = kick;
	cg.v_dmg_time = cg.time + DAMAGE_TIME;
	cg.damageTime = cg.snap->serverTime;
}

/*
================
CG_Respawn

A respawn happened this snapshot
================
*/
#ifdef SP_GAME
void CG_Respawn()
{
	// no error decay on player movement
	cg.thisFrameTeleport = qtrue;

	// display weapons available
	SetWeaponSelectTime();

	// select the weapon the server says we are using
	if (cg.snap->ps.weapon)
		cg.weaponSelect = cg.snap->ps.weapon;
}

/*
==============
CG_CheckPlayerstateEvents

==============
*/
static void CG_CheckPlayerstateEvents(playerState_t* ps, playerState_t* ops)
{
	int event = 0;
	centity_t* cent = nullptr;

#if 0
	if (ps->externalEvent && ps->externalEvent != ops->externalEvent)
	{
		cent = &cg_entities[ps->clientNum];
		cent->currentState.event = ps->externalEvent;
		cent->currentState.eventParm = ps->externalEventParm;
		CG_EntityEvent(cent, cent->lerpOrigin);
	}
#endif

	for (int i = ps->eventSequence - MAX_PS_EVENTS; i < ps->eventSequence; i++)
	{
		if (ps->events[i & MAX_PS_EVENTS - 1] != ops->events[i & MAX_PS_EVENTS - 1]
			|| i >= ops->eventSequence)
		{
			event = ps->events[i & MAX_PS_EVENTS - 1];

			cent = &cg_entities[ps->clientNum];
#else
void CG_Respawn(void)
{
	// no error decay on player movement
	cg.thisFrameTeleport = qtrue;

	// display weapons available
	cg.weaponSelectTime = cg.time;

	// select the weapon the server says we are using
	cg.weaponSelect = cg.snap->ps.weapon;
}

/*
==============
CG_CheckPlayerstateEvents
==============
*/
static void CG_CheckPlayerstateEvents(const playerState_t* ps, const playerState_t* ops)
{
	centity_t* cent = NULL;

	if (ps->externalEvent && ps->externalEvent != ops->externalEvent)
	{
		cent = &cg_entities[ps->clientNum];
		cent->currentState.event = ps->externalEvent;
		cent->currentState.eventParm = CG_EventParmFromNet(ps->externalEvent, ps->externalEventParm);
		CG_EntityEvent(cent, cent->lerpOrigin);
	}

	cent = &cg_entities[ps->clientNum];
	// go through the predictable events buffer
	for (int i = ps->eventSequence - MAX_PS_EVENTS; i < ps->eventSequence; i++)
	{
		// if we have a new predictable event
		if (i >= ops->eventSequence
			// or the server told us to play another event instead of a predicted event we already issued
			// or something the server told us changed our prediction causing a different event
			|| i > ops->eventSequence - MAX_PS_EVENTS && ps->events[i & MAX_PS_EVENTS - 1] != ops->events[i &
			MAX_PS_EVENTS - 1])
		{
			const int event = ps->events[i & MAX_PS_EVENTS - 1];
#endif
			cent->currentState.event = event;
			cent->currentState.eventParm = ps->eventParms[i & MAX_PS_EVENTS - 1];
			CG_EntityEvent(cent, cent->lerpOrigin);

#ifdef SP_GAME
		}
	}
}

/*
==================
CG_CheckLocalSounds
==================
*/
void CG_PainEvent(centity_t* cent, int health);
#else
			cg.predictableEvents[i & MAX_PREDICTED_EVENTS - 1] = event;

			cg.eventSequence++;
		}
	}
}

/*
==================
CG_CheckChangedPredictableEvents
==================
*/
void CG_CheckChangedPredictableEvents(const playerState_t* ps)
{
	centity_t* cent = &cg_entities[ps->clientNum];
	for (int i = ps->eventSequence - MAX_PS_EVENTS; i < ps->eventSequence; i++)
	{
		//
		if (i >= cg.eventSequence)
		{
			continue;
		}
		// if this event is not further back in than the maximum predictable events we remember
		if (i > cg.eventSequence - MAX_PREDICTED_EVENTS)
		{
			// if the new playerstate event is different from a previously predicted one
			if (ps->events[i & MAX_PS_EVENTS - 1] != cg.predictableEvents[i & MAX_PREDICTED_EVENTS - 1])
			{
				const int event = ps->events[i & MAX_PS_EVENTS - 1];
				cent->currentState.event = event;
				cent->currentState.eventParm = ps->eventParms[i & MAX_PS_EVENTS - 1];
				CG_EntityEvent(cent, cent->lerpOrigin);

				cg.predictableEvents[i & MAX_PREDICTED_EVENTS - 1] = event;

				if (cg_showMiss.integer)
				{
					trap->Print("WARNING: changed predicted event\n");
				}
			}
		}
	}
}

int cgAnnouncerTime = 0; //to prevent announce sounds from playing on top of each other
#endif

/*
==================
CG_CheckLocalSounds
==================
*/
static void CG_CheckLocalSounds(const playerState_t* ps, const playerState_t* ops)
{
#ifndef SP_GAME
	// don't play the sounds if the player just changed teams
	if (ps->persistant[PERS_TEAM] != ops->persistant[PERS_TEAM])
	{
		return;
	}
#endif
	// hit changes
	if (ps->persistant[PERS_HITS] > ops->persistant[PERS_HITS])
	{
		//cgi_S_StartLocalSound(cgs.media.hitsound, CHAN_LOCAL_SOUND);
	}
	else if (ps->persistant[PERS_HITS] < ops->persistant[PERS_HITS])
	{
		//cgi_S_StartLocalSound(cgs.media.hitTeamSound, CHAN_LOCAL_SOUND);
	}

	// health changes of more than -3 should make pain sounds
	if (ps->stats[STAT_HEALTH] < ops->stats[STAT_HEALTH] - 3)
	{
		if (ps->stats[STAT_HEALTH] > 0)
		{
#ifdef SP_GAME
			CG_PainEvent(&cg_entities[ps->clientNum], ps->stats[STAT_HEALTH]);
		}
	}

	if (cg_awardsounds.integer)
	{
#else
			CG_PainEvent(&cg_entities[cg.predictedPlayerState.clientNum], ps->stats[STAT_HEALTH]);
		}
	}

	// if we are going into the intermission, don't start any voices
	if (cg.intermissionStarted || cg.snap && cg.snap->ps.pm_type == PM_INTERMISSION)
	{
		return;
	}

	// award sounds only for this player's own awards: not while following (spectating) someone else (Jace 2026-11-05)
	if (cg_awardsounds.integer && ps->clientNum == cg.clientNum && !(ps->pm_flags & PMF_FOLLOW))
	{
#endif
		if (ps->persistant[PERS_EXCELLENT_COUNT] != ops->persistant[PERS_EXCELLENT_COUNT])
		{
#ifdef SP_GAME
			cgi_S_StartLocalSound(cgs.media.excellentSound, CHAN_ANNOUNCER);
#else
			CG_AddBufferedSound(cgs.media.excellentSound);
#endif
		}
		if (ps->persistant[PERS_GAUNTLET_FRAG_COUNT] != ops->persistant[PERS_GAUNTLET_FRAG_COUNT])
		{
#ifdef SP_GAME
			cgi_S_StartLocalSound(cgs.media.humiliationSound, CHAN_ANNOUNCER);
#else
			CG_AddBufferedSound(cgs.media.humiliationSound);
#endif
		}
		if (ps->persistant[PERS_IMPRESSIVE_COUNT] != ops->persistant[PERS_IMPRESSIVE_COUNT])
		{
#ifdef SP_GAME
			cgi_S_StartLocalSound(cgs.media.impressiveSound, CHAN_ANNOUNCER);
#else
			CG_AddBufferedSound(cgs.media.impressiveSound);
#endif
		}
		if (ps->persistant[PERS_PLAYEREVENTS] != ops->persistant[PERS_PLAYEREVENTS])
		{
			if ((ps->persistant[PERS_PLAYEREVENTS] & PLAYEREVENT_DENIEDREWARD) != (ops->persistant[PERS_PLAYEREVENTS] &
				PLAYEREVENT_DENIEDREWARD))
			{
				cgi_S_StartLocalSound(cgs.media.deniedSound, CHAN_ANNOUNCER);
			}
			else if ((ps->persistant[PERS_PLAYEREVENTS] & PLAYEREVENT_GAUNTLETREWARD) != (ops->persistant[
				PERS_PLAYEREVENTS] & PLAYEREVENT_GAUNTLETREWARD))
			{
				cgi_S_StartLocalSound(cgs.media.humiliationSound, CHAN_ANNOUNCER);
			}
		}
	}

#ifdef SP_GAME
}

/*
===============
CG_TransitionPlayerState

===============
*/
void CG_TransitionPlayerState(playerState_t* ps, playerState_t* ops)
{
	// teleporting
	if ((ps->eFlags ^ ops->eFlags) & EF_TELEPORT_BIT)
	{
		cg.thisFrameTeleport = qtrue;
	}
	else
	{
		cg.thisFrameTeleport = qfalse;
	}
#else
	// timelimit warnings
	if (cgs.timelimit > 0 && cgAnnouncerTime < cg.time && cgs.gametype != GT_SINGLE_PLAYER)
	{
		const int msec = cg.time - cgs.levelStartTime;
		if (!(cg.timelimitWarnings & 4) && msec > (cgs.timelimit * 60 + 2) * 1000)
		{
			cg.timelimitWarnings |= 1 | 2 | 4;
			//trap->S_StartLocalSound( cgs.media.suddenDeathSound, CHAN_ANNOUNCER );
		}
		else if (!(cg.timelimitWarnings & 2) && msec > (cgs.timelimit - 1) * 60 * 1000)
		{
			cg.timelimitWarnings |= 1 | 2;
			trap->S_StartLocalSound(cgs.media.oneMinuteSound, CHAN_ANNOUNCER);
			cgAnnouncerTime = cg.time + 3000;
		}
		else if (cgs.timelimit > 5 && !(cg.timelimitWarnings & 1) && msec > (cgs.timelimit - 5) * 60 * 1000)
		{
			cg.timelimitWarnings |= 1;
			trap->S_StartLocalSound(cgs.media.fiveMinuteSound, CHAN_ANNOUNCER);
			cgAnnouncerTime = cg.time + 3000;
		}
	}

	// fraglimit warnings
	if (cgs.fraglimit > 0 && cgs.gametype < GT_CTF && cgs.gametype != GT_SINGLE_PLAYER
		&& cgs.gametype != GT_DUEL
		&& cgs.gametype != GT_POWERDUEL
		&& cgs.gametype != GT_SIEGE
		&& cgs.gametype != GT_SINGLE_PLAYER
		&& cgAnnouncerTime < cg.time)
	{
		int highScore = cgs.scores1;
		if (cgs.gametype == GT_TEAM && cgs.scores2 > highScore)
			highScore = cgs.scores2;

		if (!(cg.fraglimitWarnings & 4) && highScore == cgs.fraglimit - 1)
		{
			cg.fraglimitWarnings |= 1 | 2 | 4;
			CG_AddBufferedSound(cgs.media.oneFragSound);
			cgAnnouncerTime = cg.time + 3000;
		}
		else if (cgs.fraglimit > 2 && !(cg.fraglimitWarnings & 2) && highScore == cgs.fraglimit - 2)
		{
			cg.fraglimitWarnings |= 1 | 2;
			CG_AddBufferedSound(cgs.media.twoFragSound);
			cgAnnouncerTime = cg.time + 3000;
		}
		else if (cgs.fraglimit > 3 && !(cg.fraglimitWarnings & 1) && highScore == cgs.fraglimit - 3)
		{
			cg.fraglimitWarnings |= 1;
			CG_AddBufferedSound(cgs.media.threeFragSound);
			cgAnnouncerTime = cg.time + 3000;
		}
	}
}

/*
===============
CG_TransitionPlayerState

===============
*/
void CG_TransitionPlayerState(const playerState_t* ps, playerState_t* ops)
{
#endif

	// check for changing follow mode
	if (ps->clientNum != ops->clientNum)
	{
		cg.thisFrameTeleport = qtrue;
		// make sure we don't get any unwanted transition effects
		*ops = *ps;
	}

	// damage events (player is getting wounded)
	if (ps->damageEvent != ops->damageEvent && ps->damageCount)
	{
		CG_DamageFeedback(ps->damageYaw, ps->damagePitch, ps->damageCount);
	}

	// respawning
	if (ps->persistant[PERS_SPAWN_COUNT] != ops->persistant[PERS_SPAWN_COUNT])
	{
		CG_Respawn();
	}

#ifdef SP_GAME
	CG_CheckLocalSounds(ps, ops);
#else
	if (cg.mapRestart)
	{
		CG_Respawn();
		cg.mapRestart = qfalse;
	}

	if (cg.snap->ps.pm_type != PM_INTERMISSION
		&& ps->persistant[PERS_TEAM] != TEAM_SPECTATOR)
	{
		CG_CheckLocalSounds(ps, ops);
	}
#endif

	// check for going low on ammo
	CG_CheckAmmo();

	// run events
	CG_CheckPlayerstateEvents(ps, ops);

	// smooth the ducking viewheight change
	if (ps->viewheight != ops->viewheight)
	{
#ifdef SP_GAME
		if (!cg.nextFrameTeleport)
		{
#endif
			//when we crouch/uncrouch in mid-air, our viewhieght doesn't actually change in
			//absolute world coordinates, just locally.
			cg.duckChange = ps->viewheight - ops->viewheight;
			cg.duckTime = cg.time;
		}

#ifdef SP_GAME
	}
}
#else
	// SJE 2026-12-02: smooth stepping down stairs (pmove PM_StepDown keeps the player on each step, so the view
	// drops a whole step at once) the way EV_STEP smooths stepping up: a drop of 4 .. a step while on the ground
	// both frames, steeper than any walkable slope (more down than along)
	if (!cg.thisFrameTeleport && ps->clientNum == ops->clientNum
		&& ps->groundEntityNum != ENTITYNUM_NONE && ops->groundEntityNum != ENTITYNUM_NONE
		&& !(cg.demoPlayback || cg.snap->ps.pm_flags & PMF_FOLLOW || cg_noPredict.integer
			|| g_synchronousClients.integer))
	{
		const float drop = ops->origin[2] - ps->origin[2];
		const float dx = ps->origin[0] - ops->origin[0];
		const float dy = ps->origin[1] - ops->origin[1];
		if (drop >= 4.0f && drop <= STEPSIZE + 1.0f && drop * drop > dx * dx + dy * dy)
		{
			const int delta = cg.time - cg.stepTime;
			const float old_step = delta < STEP_TIME ? cg.stepChange * (STEP_TIME - delta) / STEP_TIME : 0.0f;
			cg.stepChange = old_step - drop;
			if (cg.stepChange < -MAX_STEP_CHANGE)
			{
				cg.stepChange = -MAX_STEP_CHANGE;
			}
			cg.stepTime = cg.time;
		}
	}
}
#endif
