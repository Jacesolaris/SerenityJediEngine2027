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

#include "game/g_local.h"
#ifdef SP_GAME
#include "game/g_functions.h"
#include "game/g_items.h"
#include "game/wp_saber.h"
#include "cgame/cg_local.h"
#include "game/b_local.h"
#include <qcommon\q_color.h>
#include "game/ghoul2_shared.h"
#include <cassert>
#include <string.h>
#include <qcommon\q_platform.h>
#include <qcommon\q_shared.h>
#include "game/bg_public.h"
#include "game/statindex.h"
#include "game/weapons.h"
#else
#include "ghoul2/G2.h"
#include "qcommon/q_shared.h"
#endif
#include <qcommon\q_math.h>
#ifndef SP_GAME
#include <assert.h>
#include <string.h>
#endif
#include <qcommon\q_string.h>

#ifdef SP_GAME
#include "game/anims.h"
#include "game/teams.h"
#include "game/b_public.h"
#include "game/ai.h"
#include "game/surfaceflags.h"
#include "game/g_public.h"
#include <cgame\cg_camera.h>

extern qboolean missionInfo_Updated;
extern cvar_t* com_outcast;
extern void CG_ItemPickup(int itemNum, qboolean bHadItem);
extern void CrystalAmmoSettings(gentity_t* ent);
extern void ChangeWeapon(const gentity_t* ent, int new_weapon);
extern qboolean PM_InKnockDown(const playerState_t* ps);
extern qboolean PM_InGetUp(const playerState_t* ps);
extern void WP_SetSaber(gentity_t* ent, int saberNum, const char* saber_name);
extern void WP_RemoveSaber(gentity_t* ent, int saberNum);
extern void WP_SaberFallSound(const gentity_t* owner, const gentity_t* saber);
extern saber_colors_t TranslateSaberColor(const char* name);
extern void WP_ForcePowerDrain(const gentity_t* self, forcePowers_t force_power, int override_amt);

extern cvar_t* g_spskill;
extern cvar_t* g_sex;
extern cvar_t* g_saberPickuppableDroppedSabers;

constexpr auto MAX_BACTA_HEAL_AMOUNT = 25;

/*

  Items are any object that a player can touch to gain some effect.

  Pickup will return the number of seconds until they should respawn.

  all items should pop when dropped in lava or slime

  Respawnable items don't actually go away when picked up, they are
  just made invisible and untouchable.  This allows them to ride
  movers and respawn apropriately.
*/

// Item Spawn flags
constexpr auto ITMSF_SUSPEND = 1;
constexpr auto ITMSF_NOPLAYER = 2;
constexpr auto ITMSF_ALLOWNPC = 4;
constexpr auto ITMSF_NOTSOLID = 8;
constexpr auto ITMSF_VERTICAL = 16;
constexpr auto ITMSF_INVISIBLE = 32;
constexpr auto ITMSF_NOGLOW = 64;
constexpr auto ITMSF_USEPICKUP = 128;
constexpr auto ITMSF_STATIONARY = 2048;

//======================================================================

/*
===============
G_InventorySelectable
===============
*/
qboolean G_InventorySelectable(const int index, const gentity_t* other)
{
	if (other->client->ps.inventory[index])
	{
		return qtrue;
	}

	return qfalse;
}

extern qboolean INV_GoodieKeyGive(const gentity_t* target);
extern qboolean INV_SecurityKeyGive(const gentity_t* target, const char* keyname);

static int Pickup_Holdable(const gentity_t* ent, const gentity_t* other)
{
	other->client->ps.stats[STAT_ITEMS] |= 1 << ent->item->giTag;

	if (ent->item->giTag == INV_SECURITY_KEY)
	{
		//give the key
		//FIXME: temp message
		gi.SendServerCommand(0, "cp @SP_INGAME_YOU_TOOK_SECURITY_KEY");
		INV_SecurityKeyGive(other, ent->message);
	}
	else if (ent->item->giTag == INV_GOODIE_KEY)
	{
		//give the key
		//FIXME: temp message
		gi.SendServerCommand(0, "cp @SP_INGAME_YOU_TOOK_SUPPLY_KEY");
		INV_GoodieKeyGive(other);
	}
	else
	{
		// Picking up a normal item?
		other->client->ps.inventory[ent->item->giTag]++;
	}
	// Got a security key

	// Set the inventory select, just in case it hasn't
	const int original = cg.inventorySelect;
	for (int i = 0; i < INV_MAX; i++)
	{
		if (cg.inventorySelect < INV_ELECTROBINOCULARS || cg.inventorySelect >= INV_MAX)
		{
			cg.inventorySelect = INV_MAX - 1;
		}

		if (G_InventorySelectable(cg.inventorySelect, other))
		{
			return 60;
		}
		cg.inventorySelect++;
	}

	cg.inventorySelect = original;

	return 60;
}

//======================================================================
int Add_Ammo2(const gentity_t* ent, const int ammoType, const int count)
{
	if (ammoType != AMMO_FORCE)
	{
		ent->client->ps.ammo[ammoType] += count;

		// since the ammo is the weapon in this case, picking up ammo should actually give you the weapon
		switch (ammoType)
		{
		case AMMO_THERMAL:
			ent->client->ps.stats[STAT_WEAPONS] |= 1 << WP_THERMAL;
			break;
		case AMMO_DETPACK:
			ent->client->ps.stats[STAT_WEAPONS] |= 1 << WP_DET_PACK;
			break;
		case AMMO_TRIPMINE:
			ent->client->ps.stats[STAT_WEAPONS] |= 1 << WP_TRIP_MINE;
			break;
		default:;
		}

		if (ent->client->ps.ammo[ammoType] > ammoData[ammoType].max)
		{
			ent->client->ps.ammo[ammoType] = ammoData[ammoType].max;
			return qfalse;
		}
	}
	else
	{
		if (ent->client->ps.forcePower >= ammoData[ammoType].max)
		{
			//if have full force, just get 25 extra per crystal
			ent->client->ps.forcePower += 25;
		}
		else
		{
			//else if don't have full charge, give full amount, up to max + 25
			ent->client->ps.forcePower += count;
			if (ent->client->ps.forcePower >= ammoData[ammoType].max + 25)
			{
				//cap at max + 25
				ent->client->ps.forcePower = ammoData[ammoType].max + 25;
			}
		}

		if (ent->client->ps.forcePower >= ammoData[ammoType].max * 2)
		{
			//always cap at twice a full charge
			ent->client->ps.forcePower = ammoData[ammoType].max * 2;
			return qfalse; // can't hold any more
		}
	}
	return qtrue;
#else
/*

  Items are any object that a player can touch to gain some effect.

  Pickup will return the number of seconds until they should respawn.

  all items should pop when dropped in lava or slime

  Respawnable items don't actually go away when picked up, they are
  just made invisible and untouchable.  This allows them to ride
  movers and respawn appropriately.
*/

#define	RESPAWN_ARMOR		20
#define	RESPAWN_TEAM_WEAPON	30
#define	RESPAWN_HEALTH		30
#define	RESPAWN_AMMO		40
#define	RESPAWN_HOLDABLE	60
#define	RESPAWN_MEGAHEALTH	120
#define	RESPAWN_POWERUP		120

// Item Spawn flags
#define ITMSF_SUSPEND		1
#define ITMSF_NOPLAYER		2
#define ITMSF_ALLOWNPC		4
#define ITMSF_NOTSOLID		8
#define ITMSF_VERTICAL		16
#define ITMSF_INVISIBLE		32
#define ITMSF_NOGLOW		64 // (as SP)

extern gentity_t* droppedRedFlag;
extern gentity_t* droppedBlueFlag;
qboolean AllForceDisabled(int force);
extern void Player_CheckBurn(const gentity_t* self);
extern void player_Burn(const gentity_t* self);

//======================================================================
#define MAX_MEDPACK_HEAL_AMOUNT		25
#define MAX_MEDPACK_BIG_HEAL_AMOUNT	50
#define MAX_SENTRY_DISTANCE			256
extern void NPC_SetAnim(gentity_t* ent, int setAnimParts, int anim, int setAnimFlags);

// For more than four players, adjust the respawn times, up to 1/4.
static int adjustRespawnTime(const float preRespawnTime, const int itemType, const int itemTag)
{
	float respawnTime = preRespawnTime;

	if (itemType == IT_WEAPON)
	{
		if (itemTag == WP_THERMAL ||
			itemTag == WP_TRIP_MINE ||
			itemTag == WP_DET_PACK)
		{
			//special case for these, use ammo respawn rate
			respawnTime = RESPAWN_AMMO;
		}
	}

	if (!g_adaptRespawn.integer)
	{
		return (int)respawnTime;
	}

	if (level.numPlayingClients > 4)
	{
		// Start scaling the respawn times.
		if (level.numPlayingClients > 32)
		{
			// 1/4 time minimum.
			respawnTime *= 0.25;
		}
		else if (level.numPlayingClients > 12)
		{
			// From 12-32, scale from 0.5 to 0.25;
			respawnTime *= 20.0 / (float)(level.numPlayingClients + 8);
		}
		else
		{
			// From 4-12, scale from 1.0 to 0.5;
			respawnTime *= 8.0f / (float)(level.numPlayingClients + 4);
		}
	}

	if (respawnTime < 1.0)
	{
		// No matter what, don't go lower than 1 second, or the pickups become very noisy!
		respawnTime = 1.0;
	}

	return (int)respawnTime;
}

#define SHIELD_HEALTH				250
#define SHIELD_HEALTH_DEC			10		// 25 seconds
#define MAX_SHIELD_HEIGHT			254
#define MAX_SHIELD_HALFWIDTH		255
#define SHIELD_HALFTHICKNESS		4
#define SHIELD_PLACEDIST			64

#define SHIELD_SIEGE_HEALTH			2000
#define SHIELD_SIEGE_HEALTH_DEC		(SHIELD_SIEGE_HEALTH/25)	// still 25 seconds.

static qhandle_t shieldLoopSound = 0;
static qhandle_t shieldAttachSound = 0;
static qhandle_t shieldActivateSound = 0;
static qhandle_t shieldDeactivateSound = 0;
static qhandle_t shieldDamageSound = 0;

static void ShieldRemove(gentity_t* self)
{
	self->parent->forceFieldThink = level.time + 30000;
	self->think = G_FreeEntity;
	self->nextthink = level.time + 100;

	// Play kill sound...
	G_AddEvent(self, EV_GENERAL_SOUND, shieldDeactivateSound);
	self->s.loopSound = 0;
	self->s.loopIsSoundset = qfalse;
}

// Count down the health of the shield.
static void ShieldThink(gentity_t* self)
{
	self->s.trickedentindex = 0;

	if (level.gametype == GT_SIEGE || level.gametype == GT_CTF)
	{
		self->health -= SHIELD_SIEGE_HEALTH_DEC;
	}
	else
	{
		self->health -= SHIELD_HEALTH_DEC;
	}
	self->nextthink = level.time + 1000;

	if (self->health <= 0)
	{
		ShieldRemove(self);
	}
}

// The shield was damaged to below zero health.
static void ShieldDie(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod)
{
	// Play damaging sound...
	G_AddEvent(self, EV_GENERAL_SOUND, shieldDamageSound);

	ShieldRemove(self);
}

// The shield had damage done to it.  Make it flicker.
static void ShieldPain(gentity_t* self, gentity_t* attacker, int damage)
{
	// Set the itemplaceholder flag to indicate the the shield drawing that the shield pain should be drawn.
	self->think = ShieldThink;
	self->nextthink = level.time + 400;

	// Play damaging sound...
	G_AddEvent(self, EV_GENERAL_SOUND, shieldDamageSound);

	self->s.trickedentindex = 1;
}

// Try to turn the shield back on after a delay.
static void ShieldGoSolid(gentity_t* self)
{
	trace_t tr = { 0 };

	// see if we're valid
	self->health--;
	if (self->health <= 0)
	{
		ShieldRemove(self);
		return;
	}

	trap->Trace(&tr, self->r.currentOrigin, self->r.mins, self->r.maxs, self->r.currentOrigin, self->s.number,
		CONTENTS_BODY, qfalse, 0, 0);
	if (tr.startsolid)
	{
		// gah, we can't activate yet
		self->nextthink = level.time + 200;
		self->think = ShieldGoSolid;
		trap->LinkEntity((sharedEntity_t*)self);
	}
	else
	{
		// get hard... huh-huh...
		self->s.eFlags &= ~EF_NODRAW;

		self->r.contents = CONTENTS_SOLID;
		self->nextthink = level.time + 1000;
		self->think = ShieldThink;
		self->takedamage = qtrue;
		trap->LinkEntity((sharedEntity_t*)self);

		// Play raising sound...
		G_AddEvent(self, EV_GENERAL_SOUND, shieldActivateSound);
		self->s.loopSound = shieldLoopSound;
		self->s.loopIsSoundset = qfalse;
	}
}

// Turn the shield off to allow a friend to pass through.
static void ShieldGoNotSolid(gentity_t* self)
{
	// make the shield non-solid very briefly
	self->r.contents = 0;
	self->s.eFlags |= EF_NODRAW;
	// nextthink needs to have a large enough interval to avoid excess accumulation of Activate messages
	self->nextthink = level.time + 200;
	self->think = ShieldGoSolid;
	self->takedamage = qfalse;
	trap->LinkEntity((sharedEntity_t*)self);

	// Play kill sound...
	G_AddEvent(self, EV_GENERAL_SOUND, shieldDeactivateSound);
	self->s.loopSound = 0;
	self->s.loopIsSoundset = qfalse;
}

// tests if ent has other as ally
qboolean sje_is_ally(const gentity_t* ent, const gentity_t* other)
{
	if (ent && other && !ent->NPC && !other->NPC && ent != other && ent->client && other->client && other->client->pers.
		connected == CON_CONNECTED)
	{
		if (other->s.number > 15 && ent->client->sess.ally2 & 1 << (other->s.number - 16))
		{
			return qtrue;
		}
		if (ent->client->sess.ally1 & 1 << other->s.number)
		{
			return qtrue;
		}
	}

	return qfalse;
}

// counts how many allies this player has
int sje_number_of_allies(const gentity_t* ent)
{
	int number_of_allies = 0;

	for (int i = 0; i < level.maxclients; i++)
	{
		const gentity_t* allied_player = &g_entities[i];

		if (sje_is_ally(ent, allied_player) == qtrue && allied_player->client->sess.sessionTeam != TEAM_SPECTATOR)
			number_of_allies++;
	}

	return number_of_allies;
}

extern void G_Knockdown(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, const qboolean breakSaberLock);
// Somebody (a player) has touched the shield.  See if it is a "friend".
static void ShieldTouch(gentity_t* self, gentity_t* other, trace_t* trace)
{
	vec3_t tempDir = { 0 }, stunDir = { 0 };

	if (level.gametype >= GT_TEAM)
	{
		// let teammates through
		// compare the parent's team to the "other's" team
		if (self->parent && self->parent->client && other->client)
		{
			if (OnSameTeam(self->parent, other))
			{
				ShieldGoNotSolid(self);
				return;
			}
			if (self->parent && self->parent->client && sje_is_ally(self->parent, other) == qtrue)
			{
				// allies can pass through the force field
				ShieldGoNotSolid(self);
				return;
			}
		}
	}
	else
	{
		//let the person who dropped the shield through
		if (self->parent && self->parent->s.number == other->s.number)
		{
			ShieldGoNotSolid(self);
			return;
		}
	}

	if (!other->client)
	{
		//can't knock over non-clients
		return;
	}

	//player touched the shield, knock them on their ass.
	if (self->s.time2 & 1 << 24)
	{
		//shield on xaxis
		VectorSet(stunDir, 0, 1, 0);
	}
	else
	{
		VectorSet(stunDir, 1, 0, 0);
	}

	VectorSubtract(self->r.currentOrigin, other->client->ps.origin, tempDir);

	if (DotProduct(tempDir, stunDir) > 0)
	{
		//stun the player away from the shield
		VectorScale(stunDir, -1, stunDir);
	}

	stunDir[2] = 0.5; //bump the kickback up into the air a bit.
	G_Throw(other, stunDir, 75);
	G_Knockdown(other, self, stunDir, 300, qtrue);
}

// After a short delay, create the shield by expanding in all directions.
static void CreateShield(gentity_t* ent)
{
	trace_t tr = { 0 };
	vec3_t mins = { 0 }, maxs = { 0 }, end = { 0 }, posTraceEnd = { 0 }, negTraceEnd = { 0 }, start = { 0 };
	qboolean xaxis = qfalse;

	// trace upward to find height of shield
	VectorCopy(ent->r.currentOrigin, end);
	end[2] += MAX_SHIELD_HEIGHT;
	trap->Trace(&tr, ent->r.currentOrigin, NULL, NULL, end, ent->s.number, MASK_SHOT, qfalse, 0, 0);
	const int height = (int)(MAX_SHIELD_HEIGHT * tr.fraction);

	// use angles to find the proper axis along which to align the shield
	VectorSet(mins, -SHIELD_HALFTHICKNESS, -SHIELD_HALFTHICKNESS, 0);
	VectorSet(maxs, SHIELD_HALFTHICKNESS, SHIELD_HALFTHICKNESS, height);
	VectorCopy(ent->r.currentOrigin, posTraceEnd);
	VectorCopy(ent->r.currentOrigin, negTraceEnd);

	if ((int)ent->s.angles[YAW] == 0) // shield runs along y-axis
	{
		posTraceEnd[1] += MAX_SHIELD_HALFWIDTH;
		negTraceEnd[1] -= MAX_SHIELD_HALFWIDTH;
		xaxis = qfalse;
	}
	else // shield runs along x-axis
	{
		posTraceEnd[0] += MAX_SHIELD_HALFWIDTH;
		negTraceEnd[0] -= MAX_SHIELD_HALFWIDTH;
		xaxis = qtrue;
	}

	// trace horizontally to find extend of shield
	// positive trace
	VectorCopy(ent->r.currentOrigin, start);
	start[2] += height >> 1;
	trap->Trace(&tr, start, 0, 0, posTraceEnd, ent->s.number, MASK_SHOT, qfalse, 0, 0);
	const int posWidth = MAX_SHIELD_HALFWIDTH * tr.fraction;
	// negative trace
	trap->Trace(&tr, start, 0, 0, negTraceEnd, ent->s.number, MASK_SHOT, qfalse, 0, 0);
	const int negWidth = MAX_SHIELD_HALFWIDTH * tr.fraction;

	// kef -- monkey with dimensions and place origin in center
	const int half_width = (posWidth + negWidth) >> 1;
	if (xaxis)
	{
		ent->r.currentOrigin[0] = ent->r.currentOrigin[0] - negWidth + half_width;
	}
	else
	{
		ent->r.currentOrigin[1] = ent->r.currentOrigin[1] - negWidth + half_width;
	}
	ent->r.currentOrigin[2] += height >> 1;

	// set entity's mins and maxs to new values, make it solid, and link it
	if (xaxis)
	{
		VectorSet(ent->r.mins, -half_width, -SHIELD_HALFTHICKNESS, -(height >> 1));
		VectorSet(ent->r.maxs, half_width, SHIELD_HALFTHICKNESS, height >> 1);
	}
	else
	{
		VectorSet(ent->r.mins, -SHIELD_HALFTHICKNESS, -half_width, -(height >> 1));
		VectorSet(ent->r.maxs, SHIELD_HALFTHICKNESS, half_width, height);
	}
	ent->clipmask = MASK_SHOT;

	// Information for shield rendering.

	//	xaxis - 1 bit
	//	height - 0-254 8 bits
	//	posWidth - 0-255 8 bits
	//  negWidth - 0 - 255 8 bits

	const int paramData = xaxis << 24 | height << 16 | posWidth << 8 | negWidth;
	ent->s.time2 = paramData;

	if (level.gametype == GT_SIEGE || level.gametype == GT_CTF)
	{
		ent->health = ceil((float)(SHIELD_SIEGE_HEALTH * 1));
	}
	else
	{
		ent->health = ceil((float)(SHIELD_HEALTH * 1));
	}

	ent->s.time = ent->health; //???
	ent->pain = ShieldPain;
	ent->die = ShieldDie;
	ent->touch = ShieldTouch;

	// see if we're valid
	trap->Trace(&tr, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, ent->r.currentOrigin, ent->s.number, CONTENTS_BODY,
		qfalse, 0, 0);

	if (tr.startsolid)
	{
		// Something in the way!
		// make the shield non-solid very briefly
		ent->r.contents = 0;
		ent->s.eFlags |= EF_NODRAW;
		// nextthink needs to have a large enough interval to avoid excess accumulation of Activate messages
		ent->nextthink = level.time + 200;
		ent->think = ShieldGoSolid;
		ent->takedamage = qfalse;
		trap->LinkEntity((sharedEntity_t*)ent);
	}
	else
	{
		// Get solid.
		ent->r.contents = CONTENTS_PLAYERCLIP | CONTENTS_SHOTCLIP; //CONTENTS_SOLID;

		ent->nextthink = level.time;
		ent->think = ShieldThink;

		ent->takedamage = qtrue;
		trap->LinkEntity((sharedEntity_t*)ent);

		// Play raising sound...
		G_AddEvent(ent, EV_GENERAL_SOUND, shieldActivateSound);
		ent->s.loopSound = shieldLoopSound;
		ent->s.loopIsSoundset = qfalse;
	}

	ShieldGoSolid(ent);
}

static qboolean PlaceShield(gentity_t* playerent)
{
	static const gitem_t* shieldItem = NULL;
	trace_t tr = { 0 };
	vec3_t fwd = { 0 }, dest = { 0 };
	const vec3_t maxs = { 4, 4, 4 };
	const vec3_t mins = { -4, -4, 0 };
	static qboolean registered = qfalse;

	if (!registered)
	{
		shieldLoopSound = G_SoundIndex("sound/movers/doors/forcefield_lp.wav");
		shieldAttachSound = G_SoundIndex("sound/weapons/detpack/stick.wav");
		shieldActivateSound = G_SoundIndex("sound/movers/doors/forcefield_on.wav");
		shieldDeactivateSound = G_SoundIndex("sound/movers/doors/forcefield_off.wav");
		shieldDamageSound = G_SoundIndex("sound/effects/bumpfield.wav");
		shieldItem = BG_FindItemForHoldable(HI_SHIELD);
		registered = qtrue;
	}

	// can we place this in front of us?
	AngleVectors(playerent->client->ps.viewangles, fwd, NULL, NULL);
	fwd[2] = 0;
	VectorMA(playerent->client->ps.origin, SHIELD_PLACEDIST, fwd, dest);
	trap->Trace(&tr, playerent->client->ps.origin, mins, maxs, dest, playerent->s.number, MASK_SHOT, qfalse, 0, 0);
	if (tr.fraction > 0.9)
	{
		vec3_t pos = { 0 };
		//room in front
		VectorCopy(tr.endpos, pos);
		// drop to floor
		VectorSet(dest, pos[0], pos[1], pos[2] - 4096);
		trap->Trace(&tr, pos, mins, maxs, dest, playerent->s.number, MASK_SOLID, qfalse, 0, 0);
		if (!tr.startsolid && !tr.allsolid)
		{
			// got enough room so place the portable shield
			gentity_t* shield = G_Spawn();

			// Figure out what direction the shield is facing.
			if (fabs(fwd[0]) > fabs(fwd[1]))
			{
				// shield is north/south, facing east.
				shield->s.angles[YAW] = 0;
			}
			else
			{
				// shield is along the east/west axis, facing north
				shield->s.angles[YAW] = 90;
			}
			shield->think = CreateShield;
			shield->nextthink = level.time + 500; // power up after .5 seconds
			shield->parent = playerent;

			// Set team number.
			shield->s.otherentityNum2 = playerent->client->sess.sessionTeam;

			shield->s.eType = ET_SPECIAL;
			shield->s.modelIndex = HI_SHIELD; // this'll be used in CG_Useable() for rendering.
			shield->classname = shieldItem->classname;

			shield->r.contents = CONTENTS_TRIGGER;

			shield->touch = 0;
			// using an item causes it to respawn
			shield->use = 0; //Use_Item;

			// allow to ride movers
			shield->s.groundEntityNum = tr.entityNum;

			G_SetOrigin(shield, tr.endpos);

			shield->s.eFlags &= ~EF_NODRAW;
			shield->r.svFlags &= ~SVF_NOCLIENT;
			shield->s.otherEntityNum = playerent->s.number; //mark owner info for duel

			trap->LinkEntity((sharedEntity_t*)shield);

			shield->s.owner = playerent->s.number;
			shield->s.shouldtarget = qtrue;
			if (level.gametype >= GT_TEAM)
			{
				shield->s.teamowner = playerent->client->sess.sessionTeam;
			}
			else
			{
				shield->s.teamowner = 16;
			}

			// Play placing sound...
			G_AddEvent(shield, EV_GENERAL_SOUND, shieldAttachSound);
			NPC_SetAnim(playerent, SETANIM_TORSO, BOTH_INV_USE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

			return qtrue;
		}
	}
	// no room
	return qfalse;
}

void ItemUse_Binoculars(const gentity_t* ent)
{
	if (!ent || !ent->client)
	{
		return;
	}

	if (ent->client->ps.weaponstate != WEAPON_READY)
	{
		//So we can't fool it and reactivate while switching to the saber or something.
		return;
	}

	if (PM_InLedgeMove(ent->client->ps.legsAnim))
	{
		//No binocs while hanging!
		return;
	}

	if (level.laGogglesMap)
	{
		// Missions on a Jedi Outcast map (item 750): this item is the light amp goggles, as SP's inventory there
		G_MissionToggleGoggles(ent);
		return;
	}

	if (ent->client->ps.zoomMode == 0) // not zoomed or currently zoomed with the disruptor
	{
		ent->client->ps.zoomMode = 2;
		ent->client->ps.zoomLocked = qfalse;
		ent->client->ps.zoomFov = 40.0f;
	}
	else if (ent->client->ps.zoomMode == 2)
	{
		ent->client->ps.zoomMode = 0;
		ent->client->ps.zoomTime = level.time;
	}
}

void ItemUse_Shield(gentity_t* ent)
{
	PlaceShield(ent);
}

//--------------------------
// PERSONAL ASSAULT SENTRY
//--------------------------

#define PAS_DAMAGE	2

static void SentryTouch(gentity_t* ent, gentity_t* other, trace_t* trace)
{}

extern qboolean PM_CrouchAnim(int anim);
extern qboolean PM_InKnockDown(const playerState_t* ps);

//----------------------------------------------------------------
static void pas_fire(gentity_t* ent)
//----------------------------------------------------------------
{
	vec3_t fwd = { 0 }, myOrg = { 0 }, enOrg = { 0 };

	VectorCopy(ent->r.currentOrigin, myOrg);
	myOrg[2] += 24;

	VectorCopy(ent->enemy->client->ps.origin, enOrg);
	enOrg[2] += 24;

	VectorSubtract(enOrg, myOrg, fwd);
	VectorNormalize(fwd);

	myOrg[0] += fwd[0] * 16;
	myOrg[1] += fwd[1] * 16;

	if (PM_CrouchAnim(ent->enemy->s.legsAnim))
	{
		myOrg[2] += fwd[2] - 10;
	}
	else if (PM_InKnockDown(ent->enemy->playerState))
	{
	}
	else
	{
		myOrg[2] += fwd[2] * 16;
	}

	WP_FireTurretMissile(&g_entities[ent->genericValue3], myOrg, fwd, qfalse, 10, 2300, MOD_SENTRY, ent);

	G_RunObject(ent);
}

#define TURRET_RADIUS 800

//-----------------------------------------------------
static qboolean pas_find_enemies(gentity_t* self)
//-----------------------------------------------------
{
	qboolean found = qfalse;
	float bestDist = TURRET_RADIUS * TURRET_RADIUS;
	vec3_t org2 = { 0 };

	// FIX: move large array off the stack
	static gentity_t* entity_list[MAX_GENTITIES];

	trace_t tr = { 0 };

	if (self->aimDebounceTime > level.time)
	{
		if (self->painDebounceTime < level.time)
		{
			G_Sound(self, CHAN_BODY, G_SoundIndex("sound/chars/turret/ping.wav"));
			self->painDebounceTime = level.time + 1000;
		}
	}

	VectorCopy(self->s.pos.trBase, org2);

	const int count = G_RadiusList(org2, TURRET_RADIUS, self, qtrue, entity_list);

	for (int i = 0; i < count; i++)
	{
		vec3_t org = { 0 };
		gentity_t* target = entity_list[i];

		if (!target->client)
		{
			continue;
		}
		if (target == self || !target->takedamage || target->health <= 0 || target->flags & FL_NOTARGET)
		{
			continue;
		}
		if (self->alliedTeam && target->client->sess.sessionTeam == self->alliedTeam)
		{
			continue;
		}
		if (self->genericValue3 == target->s.number)
		{
			continue;
		}
		if (self->s.NPC_class == CLASS_SEEKER)
		{
			continue;
		}
		if (target->r.ownerNum == self->genericValue3)
		{
			continue;
		}
		if (!trap->InPVS(org2, target->r.currentOrigin))
		{
			continue;
		}

		if (target->s.eType == ET_NPC &&
			target->s.NPC_class == CLASS_VEHICLE)
		{
			continue;
		}
		if (self->parent && sje_is_ally(self->parent, target) == qtrue)
		{
			continue;
		}

		if (target->client)
		{
			if (target->NPC &&
				(int)target->client->playerTeam == G_MissionSideTeam() && // (NPCTEAM_PLAYER outside the missions)
				(int)target->client->enemyTeam == G_MissionSideEnemy())
			{
				continue;
			}
			VectorCopy(target->client->ps.origin, org);
		}
		else
		{
			VectorCopy(target->r.currentOrigin, org);
		}

		trap->Trace(&tr, org2, NULL, NULL, org, self->s.number, MASK_SHOT, qfalse, 0, 0);

		if (!tr.allsolid && !tr.startsolid &&
			(tr.fraction == 1.0f || tr.entityNum == target->s.number))
		{
			vec3_t enemyDir = { 0 };
			VectorSubtract(target->r.currentOrigin, self->r.currentOrigin, enemyDir);
			const float enemyDist = VectorLengthSquared(enemyDir);

			if (enemyDist < bestDist)
			{
				if (self->attackDebounceTime + 100 < level.time)
				{
					G_Sound(self, CHAN_BODY, G_SoundIndex("sound/chars/turret/startup.wav"));
					self->attackDebounceTime = level.time + 900 + Q_flrand(0.0f, 1.0f) * 200;
				}

				G_SetEnemy(self, target);
				bestDist = enemyDist;
				found = qtrue;
			}
		}
	}

	return found;
}

//---------------------------------
static void pas_adjust_enemy(gentity_t* ent)
//---------------------------------
{
	trace_t tr = { 0 };
	qboolean keep = qtrue;

	if (ent->enemy->health <= 0)
	{
		keep = qfalse;
	}
	else
	{
		vec3_t org = { 0 }, org2 = { 0 };

		VectorCopy(ent->s.pos.trBase, org2);

		if (ent->enemy->client)
		{
			VectorCopy(ent->enemy->client->ps.origin, org);
			org[2] -= 15;
		}
		else
		{
			VectorCopy(ent->enemy->r.currentOrigin, org);
		}

		trap->Trace(&tr, org2, NULL, NULL, org, ent->s.number, MASK_SHOT, qfalse, 0, 0);

		if (tr.allsolid || tr.startsolid || tr.fraction < 0.9f || tr.entityNum == ent->s.number)
		{
			if (tr.entityNum != ent->enemy->s.number)
			{
				// trace failed
				keep = qfalse;
			}
		}
	}

	if (keep)
	{
		//ent->bounceCount = level.time + 500 + Q_flrand(0.0f, 1.0f) * 150;
	}
	else if (ent->bounceCount < level.time && ent->enemy) // don't ping pong on and off
	{
		ent->enemy = NULL;
		// shut-down sound
		G_Sound(ent, CHAN_BODY, G_SoundIndex("sound/chars/turret/shutdown.wav"));

		ent->bounceCount = level.time + 500 + Q_flrand(0.0f, 1.0f) * 150;

		// make turret play ping sound for 5 seconds
		ent->aimDebounceTime = level.time + 5000;
	}
}

#define TURRET_DEATH_DELAY 2000
#define TURRET_LIFETIME 100000

void turret_die(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod);

static void sentryExpire(gentity_t* self)
{
	turret_die(self, self, self, 1000, MOD_UNKNOWN);
}

//---------------------------------
// Turret think function (PAS turret)
//---------------------------------
void pas_think(gentity_t* ent)
{
	// NOTE: MAX_GENTITIES is large; using static storage avoids huge stack usage.
	static int iEntityList[MAX_GENTITIES];

	vec3_t frontAngles = { 0 };
	vec3_t backAngles = { 0 };
	vec3_t testMins = { 0, 0, 0 };
	vec3_t testMaxs = { 0, 0, 0 };

	int i = 0;
	qboolean clTrapped = qfalse;
	int num_listed_entities = 0;

	// ---------------------------------------------------------
	// BUILD TEST BOUNDS AROUND THE TURRET
	// ---------------------------------------------------------
	testMins[0] = ent->r.currentOrigin[0] + ent->r.mins[0] + 4.0f;
	testMins[1] = ent->r.currentOrigin[1] + ent->r.mins[1] + 4.0f;
	testMins[2] = ent->r.currentOrigin[2] + ent->r.mins[2] + 4.0f;

	testMaxs[0] = ent->r.currentOrigin[0] + ent->r.maxs[0] - 4.0f;
	testMaxs[1] = ent->r.currentOrigin[1] + ent->r.maxs[1] - 4.0f;
	testMaxs[2] = ent->r.currentOrigin[2] + ent->r.maxs[2] - 4.0f;

	// Find entities inside the turret bounds
	num_listed_entities = trap->EntitiesInBox(testMins, testMaxs, iEntityList, MAX_GENTITIES);

	// ---------------------------------------------------------
	// CHECK IF A CLIENT IS TRAPPED INSIDE THE TURRET
	// ---------------------------------------------------------
	while (i < num_listed_entities)
	{
		if (iEntityList[i] < MAX_CLIENTS)
		{
			// Client stuck inside me: go nonsolid.
			const int clNum = iEntityList[i];

			num_listed_entities = trap->EntitiesInBox(g_entities[clNum].r.absmin,
				g_entities[clNum].r.absmax,
				iEntityList,
				MAX_GENTITIES);

			i = 0;
			while (i < num_listed_entities)
			{
				if (iEntityList[i] == ent->s.number)
				{
					clTrapped = qtrue;
					break;
				}
				i++;
			}
			break;
		}

		i++;
	}

	if (clTrapped)
	{
		// Make turret nonsolid while a client is trapped inside
		ent->r.contents = 0;
		ent->s.fireflag = 0;
		ent->nextthink = level.time + FRAMETIME;
		return;
	}

	// No client trapped: turret is solid
	ent->r.contents = CONTENTS_SOLID;

	// ---------------------------------------------------------
	// OWNER / TEAM VALIDATION
	// ---------------------------------------------------------
	if (!g_entities[ent->genericValue3].inuse
		|| !g_entities[ent->genericValue3].client
		|| g_entities[ent->genericValue3].client->sess.sessionTeam != ent->genericValue2)
	{
		// Owner invalid or wrong team: remove turret
		ent->think = G_FreeEntity;
		ent->nextthink = level.time;
		return;
	}

	// ---------------------------------------------------------
	// INITIAL DAMAGE FLAG SETUP
	// ---------------------------------------------------------
	if (!ent->damage)
	{
		ent->damage = 1;
		ent->nextthink = level.time + FRAMETIME;
		return;
	}

	// ---------------------------------------------------------
	// LIFETIME CHECK
	// ---------------------------------------------------------
	if (ent->genericValue8 + TURRET_LIFETIME < level.time)
	{
		G_Sound(ent, CHAN_BODY, G_SoundIndex("sound/chars/turret/shutdown.wav"));
		ent->s.bolt2 = ENTITYNUM_NONE;
		ent->s.fireflag = 2;

		ent->think = sentryExpire;
		ent->nextthink = level.time + TURRET_DEATH_DELAY;
		return;
	}

	// Default next think
	ent->nextthink = level.time + FRAMETIME;

	// ---------------------------------------------------------
	// ENEMY VALIDATION / ACQUISITION
	// ---------------------------------------------------------
	if (ent->enemy)
	{
		// Make sure that the enemy is still valid
		pas_adjust_enemy(ent);
	}

	if (ent->enemy)
	{
		if (!ent->enemy->client)
		{
			ent->enemy = NULL;
		}
		else if (ent->enemy->s.number == ent->s.number)
		{
			ent->enemy = NULL;
		}
		else if (ent->enemy->health < 1)
		{
			ent->enemy = NULL;
		}
	}

	if (!ent->enemy)
	{
		pas_find_enemies(ent);
	}

	if (ent->enemy)
	{
		ent->s.bolt2 = ent->enemy->s.number;
	}
	else
	{
		ent->s.bolt2 = ENTITYNUM_NONE;
	}

	// ---------------------------------------------------------
	// AIM / ROTATION LOGIC
	// ---------------------------------------------------------
	qboolean moved = qfalse;
	float diff_yaw = 0.0f;
	float diffPitch = 0.0f;

	ent->speed = AngleNormalize360(ent->speed);
	ent->random = AngleNormalize360(ent->random);

	if (ent->enemy)
	{
		vec3_t desiredAngles = { 0 };
		vec3_t org = { 0 };
		vec3_t enemyDir = { 0 };

		// Aim at enemy
		if (ent->enemy->client)
		{
			VectorCopy(ent->enemy->client->ps.origin, org);
		}
		else
		{
			VectorCopy(ent->enemy->r.currentOrigin, org);
		}

		VectorSubtract(org, ent->r.currentOrigin, enemyDir);
		vectoangles(enemyDir, desiredAngles);

		diff_yaw = AngleSubtract(ent->speed, desiredAngles[YAW]);
		diffPitch = AngleSubtract(ent->random, desiredAngles[PITCH]);
	}
	else
	{
		// No enemy: sweep back and forth as if searching
		diff_yaw = sinf(level.time * 0.0001f + ent->count) * 2.0f;
	}

	if (fabsf(diff_yaw) > 0.25f)
	{
		moved = qtrue;

		if (fabsf(diff_yaw) > 10.0f)
		{
			// Cap max yaw speed
			ent->speed += (diff_yaw > 0.0f) ? -10.0f : 10.0f;
		}
		else
		{
			// Small enough: directly correct
			ent->speed -= diff_yaw;
		}
	}

	if (fabsf(diffPitch) > 0.25f)
	{
		moved = qtrue;

		if (fabsf(diffPitch) > 4.0f)
		{
			// Cap max pitch speed
			ent->random += (diffPitch > 0.0f) ? -4.0f : 4.0f;
		}
		else
		{
			// Small enough: directly correct
			ent->random -= diffPitch;
		}
	}

	// The bone axes are messed up, so hence some dumbness here
	VectorSet(frontAngles, -ent->random, 0.0f, 0.0f);
	VectorSet(backAngles, 0.0f, 0.0f, ent->speed);

	if (moved)
	{
		// Optional: play movement sound if desired
		// ent->s.loopSound = G_SoundIndex("sound/chars/turret/move.wav");
	}
	else
	{
		ent->s.loopSound = 0;
		ent->s.loopIsSoundset = qfalse;
	}

	// ---------------------------------------------------------
	// FIRING LOGIC / LIFETIME COUNTDOWN
	// ---------------------------------------------------------
	if (ent->enemy && ent->attackDebounceTime < level.time)
	{
		ent->count--;

		if (ent->count)
		{
			pas_fire(ent);
			ent->s.fireflag = 1;
			ent->attackDebounceTime = level.time + 200;
		}
		else
		{
			G_Sound(ent, CHAN_BODY, G_SoundIndex("sound/chars/turret/shutdown.wav"));
			ent->s.bolt2 = ENTITYNUM_NONE;
			ent->s.fireflag = 2;

			ent->think = sentryExpire;
			ent->nextthink = level.time + TURRET_DEATH_DELAY;
		}
	}
	else
	{
		ent->s.fireflag = 0;
	}
}

//------------------------------------------------------------------------------------------------------------
void turret_die(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod)
//------------------------------------------------------------------------------------------------------------
{
	gentity_t* owner = &g_entities[self->genericValue3];
	self->think = 0; //NULL;
	self->use = 0; //NULL;

	if (self->target)
	{
		G_UseTargets(self, attacker);
	}

	if (!g_entities[self->genericValue3].inuse || !g_entities[self->genericValue3].client)
	{
		G_FreeEntity(self);
		return;
	}

	// clear my data
	self->die = 0; //NULL;
	self->takedamage = qfalse;
	self->health = 0;

	// hack the effect angle so that explode death can orient the effect properly
	VectorSet(self->s.angles, 0, 0, 1);

	G_PlayEffect(EFFECT_EXPLOSION_PAS, self->s.pos.trBase, self->s.angles);
	g_radius_damage(self->s.pos.trBase, &g_entities[self->genericValue3], 30, 256, self, self, MOD_UNKNOWN);
	G_FreeEntity(self);
	if (owner->client->ps.fd.forcePowerLevel[FP_SEE] == FORCE_LEVEL_0)
	{
		owner->sentryDeadThink = level.time + 30000;
	}
}

static void turret_free(gentity_t* self)
{
	if (!g_entities[self->genericValue3].inuse || !g_entities[self->genericValue3].client)
	{
		G_FreeEntity(self);
		return;
	}

	g_entities[self->genericValue3].client->ps.fd.sentryDeployed = qfalse;

	G_FreeEntity(self);
}

//------------------------------------------------------------------------
// Map-placed misc_sentry_turret (SP / JKO missions, 2026-11-19)
//------------------------------------------------------------------------
// The map's misc_sentry_turret went to SP_PAS, the code for the sentry a player deploys: no model was set (it was
// invisible), client 0 was taken as its owner (it never shot him and was removed when he was not on the server or not
// on team 0), it ran out after 100 seconds and it shot the enemy NPCs it was placed to help (bespin_platform,
// cairn_assembly, cairn_reactor, doom_comm, yavin_canyon). This is SP's sentry (g_turret.cpp SP_PAS): START_OFF (1),
// use toggles it, radius (512), count (shots, -1 = endless, 150), health (50), splashDamage / splashRadius when it
// blows up, target (used when destroyed), target2 (used when it takes an enemy) and team, the NPC team it leaves alone
// ("enemy" / "player" / "neutral"; mission players are the player team). The client draws it as it does the
// deployed one (cg_turret.c: s.bolt1 = 1, s.bolt2 = its enemy, s.fireflag).
#define MAPSENTRY_START_OFF	1
#define MAPSENTRY_DAMAGE	2		// SP's PAS_DAMAGE
#define MAPSENTRY_DELAY	400		// ms between shots (SP's delay)
#define MAPSENTRY_SPEED	900		// SP's bolt speed

static int MapSentry_NPCTeam(const gentity_t* ent)
{
	return ent->NPC ? (int)ent->client->playerTeam : G_MissionSideTeam();
}

static void MapSentry_AimPoint(const gentity_t* target, vec3_t org, const float drop)
{
	if (target->client)
	{
		VectorCopy(target->client->ps.origin, org);
		org[2] += target->client->ps.viewheight - drop;
	}
	else
	{
		VectorCopy(target->r.currentOrigin, org);
	}
}

static qboolean MapSentry_CanTarget(const gentity_t* self, const gentity_t* target)
{
	if (!target || !target->inuse || !target->client || target == self)
	{
		return qfalse;
	}
	if (!target->takedamage || target->health <= 0 || target->flags & FL_NOTARGET)
	{
		return qfalse;
	}
	if (!target->NPC && (target->client->sess.sessionTeam == TEAM_SPECTATOR
		|| target->client->tempSpectate >= level.time || target->client->ps.pm_type == PM_SPECTATOR))
	{
		return qfalse;
	}
	if (target->s.eType == ET_NPC && target->s.NPC_class == CLASS_VEHICLE)
	{
		return qfalse;
	}
	if (MapSentry_NPCTeam(target) == self->genericValue11)
	{
		return qfalse;
	}
	return qtrue;
}

static qboolean MapSentry_CanSee(const gentity_t* self, const gentity_t* target)
{
	vec3_t eye = { 0 }, org = { 0 };
	trace_t tr = { 0 };

	VectorCopy(self->r.currentOrigin, eye);
	eye[2] += 20;
	MapSentry_AimPoint(target, org, 15);
	trap->Trace(&tr, eye, NULL, NULL, org, self->s.number, MASK_SHOT, qfalse, 0, 0);
	return !tr.allsolid && !tr.startsolid && (tr.fraction == 1.0f || tr.entityNum == target->s.number) ? qtrue : qfalse;
}

static void MapSentry_FindEnemy(gentity_t* self)
{
	static gentity_t* entity_list[MAX_GENTITIES];
	float best_dist = self->radius * self->radius;
	gentity_t* best = NULL;
	vec3_t eye = { 0 };

	if (self->aimDebounceTime > level.time && self->painDebounceTime < level.time)
	{
		G_Sound(self, CHAN_BODY, G_SoundIndex("sound/chars/turret/ping.wav"));
		self->painDebounceTime = level.time + 1000;
	}

	VectorCopy(self->r.currentOrigin, eye);
	eye[2] += 20;

	const int count = G_RadiusList(eye, self->radius, self, qtrue, entity_list);

	for (int i = 0; i < count; i++)
	{
		gentity_t* target = entity_list[i];
		vec3_t dir = { 0 };

		if (!MapSentry_CanTarget(self, target) || !trap->InPVS(eye, target->r.currentOrigin)
			|| !MapSentry_CanSee(self, target))
		{
			continue;
		}
		VectorSubtract(target->r.currentOrigin, self->r.currentOrigin, dir);
		if (VectorLengthSquared(dir) < best_dist)
		{
			best_dist = VectorLengthSquared(dir);
			best = target;
		}
	}

	if (!best)
	{
		return;
	}
	if (self->attackDebounceTime + 2000 < level.time)
	{
		G_Sound(self, CHAN_BODY, G_SoundIndex("sound/chars/turret/startup.wav"));
		self->attackDebounceTime = level.time + 900 + Q_flrand(0.0f, 1.0f) * 200;
	}
	G_SetEnemy(self, best);
	if (VALIDSTRING(self->target2))
	{
		G_UseTargets2(self, self, self->target2);
	}
}

static void MapSentry_Fire(gentity_t* self)
{
	vec3_t muzzle = { 0 }, org = { 0 }, fwd = { 0 };

	VectorCopy(self->r.currentOrigin, muzzle);
	muzzle[2] += 20;
	MapSentry_AimPoint(self->enemy, org, 20);
	VectorSubtract(org, muzzle, fwd);
	VectorNormalize(fwd);
	VectorMA(muzzle, 12, fwd, muzzle);

	WP_FireTurretMissile(self, muzzle, fwd, qfalse, MAPSENTRY_DAMAGE, MAPSENTRY_SPEED, MOD_SENTRY, self);
}

static void MapSentry_Think(gentity_t* self)
{
	self->nextthink = level.time + FRAMETIME;

	if (!self->damage)
	{
		// the unfolding animation (the client plays it), then to work
		self->damage = 1;
		self->nextthink = level.time + 1200;
		return;
	}
	if (!self->count)
	{
		// out of shots
		self->enemy = NULL;
		self->s.bolt2 = ENTITYNUM_NONE;
		self->s.fireflag = 0;
		self->nextthink = 0;
		return;
	}

	if (self->enemy)
	{
		if (!MapSentry_CanTarget(self, self->enemy) || !MapSentry_CanSee(self, self->enemy))
		{
			if (self->bounceCount < level.time)
			{
				// lost him (don't ping pong on and off)
				self->enemy = NULL;
				G_Sound(self, CHAN_BODY, G_SoundIndex("sound/chars/turret/shutdown.wav"));
				self->aimDebounceTime = level.time + 5000; // the ping sound for 5 seconds
			}
		}
		else
		{
			self->bounceCount = level.time + 500 + Q_flrand(0.0f, 1.0f) * 150;
		}
	}
	if (!self->enemy)
	{
		MapSentry_FindEnemy(self);
	}

	self->s.bolt2 = self->enemy ? self->enemy->s.number : ENTITYNUM_NONE;
	self->s.fireflag = 0;

	if (self->enemy && self->attackDebounceTime < level.time && Q_flrand(0.0f, 1.0f) > 0.4f)
	{
		self->count--;
		if (self->count)
		{
			MapSentry_Fire(self);
			self->s.fireflag = 1;
			self->attackDebounceTime = level.time + MAPSENTRY_DELAY;
		}
		else
		{
			G_Sound(self, CHAN_BODY, G_SoundIndex("sound/chars/turret/shutdown.wav"));
			self->enemy = NULL;
			self->s.bolt2 = ENTITYNUM_NONE;
			self->nextthink = 0;
		}
	}
}

static void MapSentry_Use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	// toggle on and off
	self->spawnflags ^= MAPSENTRY_START_OFF;

	if (self->spawnflags & MAPSENTRY_START_OFF)
	{
		self->think = NULL;
		self->nextthink = 0;
		self->enemy = NULL;
		self->s.bolt2 = ENTITYNUM_NONE;
		self->s.fireflag = 0;
	}
	else
	{
		self->think = MapSentry_Think;
		self->nextthink = level.time + 50;
	}
}

static void MapSentry_Die(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod)
{
	vec3_t up = { 0, 0, 1 };

	self->think = NULL;
	self->use = NULL;
	self->die = NULL;
	self->takedamage = qfalse;
	self->health = 0;

	if (self->target)
	{
		G_UseTargets(self, attacker);
	}

	G_PlayEffect(EFFECT_EXPLOSION_PAS, self->r.currentOrigin, up);
	if (self->splashDamage > 0 && self->splashRadius > 0)
	{
		g_radius_damage(self->r.currentOrigin, attacker, self->splashDamage, self->splashRadius, self, self,
			MOD_UNKNOWN);
	}
	G_FreeEntity(self);
}
// Force Crush (2026-12-23, g_combat.c): may he crush this portable sentry? Not his own or his team's, nor one that a map gave
// to the players' side.
qboolean G_ForceCrushSentry(const gentity_t* self, const gentity_t* gun)
{
	if (gun->die == turret_die)
	{
		const gentity_t* owner = &g_entities[gun->genericValue3];
		return owner != self && (g_friendlyFire.integer || !owner->inuse || !owner->client || !OnSameTeam(self, owner))
			? qtrue : qfalse;
	}
	return gun->die == MapSentry_Die && gun->genericValue11 != G_MissionSideTeam() ? qtrue : qfalse;
}

void RegisterItem(const gitem_t* item);

void SP_misc_sentry_turret(gentity_t* base)
{
	G_SetOrigin(base, base->s.origin);
	G_SetAngles(base, base->s.angles);

	base->s.modelIndex = G_model_index("models/items/psgun.glm");
	base->s.modelGhoul2 = 1;
	base->s.g2radius = 30;
	base->s.eType = ET_GENERAL;
	base->s.weapon = WP_TURRET; // the client registers the turret weapon's effects for it
	base->s.bolt1 = 1; // a turret (the client aims it, cg_turret.c)
	base->s.bolt2 = ENTITYNUM_NONE; // its enemy
	base->s.fireflag = 0;
	base->s.shouldtarget = qtrue;
	base->s.owner = ENTITYNUM_NONE;
	base->s.otherEntityNum = ENTITYNUM_NONE;
	base->r.ownerNum = ENTITYNUM_NONE;

	if (!base->radius)
	{
		base->radius = 512;
	}
	if (!base->count)
	{
		base->count = 150;
	}
	if (!base->health)
	{
		base->health = 50;
	}
	base->maxHealth = base->health;
	G_SpawnInt("splashDamage", "0", &base->splashDamage);
	G_SpawnInt("splashRadius", "0", &base->splashRadius);

	// the NPC team it does not shoot (not a mover team: G_FindTeams would chain every "enemy" sentry together)
	base->genericValue11 = NPCTEAM_NEUTRAL;
	if (base->team && base->team[0])
	{
		const int t = G_NPCTeamForName(base->team);
		if (t >= 0)
		{
			base->genericValue11 = t;
		}
	}
	base->team = NULL;

	base->damage = 0; // the unfolding animation flag
	base->attackDebounceTime = 0;
	base->bounceCount = 0;

	base->r.contents = CONTENTS_SOLID;
	base->s.solid = 2;
	base->clipmask = MASK_SOLID;
	VectorSet(base->r.mins, -8, -8, 0);
	VectorSet(base->r.maxs, 8, 8, 18);

	base->takedamage = qtrue;
	base->die = MapSentry_Die;
	base->use = MapSentry_Use;

	RegisterItem(BG_FindItemForWeapon(WP_TURRET));
	G_SoundIndex("sound/chars/turret/ping.wav");
	G_SoundIndex("sound/chars/turret/startup.wav");
	G_SoundIndex("sound/chars/turret/shutdown.wav");

	if (!(base->spawnflags & MAPSENTRY_START_OFF))
	{
		base->think = MapSentry_Think;
		base->nextthink = level.time + 1000;
	}

	trap->LinkEntity((sharedEntity_t*)base);
}

#define TURRET_AMMO_COUNT 40

//---------------------------------
void SP_PAS(gentity_t* base)
//---------------------------------
{
	if (base->count == 0)
	{
		// give ammo
		base->count = TURRET_AMMO_COUNT;
	}

	base->s.bolt1 = 1; //This is a sort of hack to indicate that this model needs special turret things done to it
	base->s.bolt2 = ENTITYNUM_NONE; //store our current enemy index

	base->damage = 0; // start animation flag

	VectorSet(base->r.mins, -8, -8, 0);
	VectorSet(base->r.maxs, 8, 8, 24);

	G_RunObject(base);

	base->think = pas_think;
	base->nextthink = level.time + FRAMETIME;

	if (!base->health)
	{
		base->health = 50;
	}

	base->takedamage = qtrue;
	base->die = turret_die;

	base->physicsObject = qtrue;

	G_Sound(base, CHAN_BODY, G_SoundIndex("sound/chars/turret/startup.wav"));
}

//------------------------------------------------------------------------
void ItemUse_Sentry(gentity_t* ent)
//------------------------------------------------------------------------
{
	vec3_t fwd = { 0 }, fwdorg = { 0 };
	vec3_t yawonly = { 0 };
	vec3_t mins = { 0 }, maxs = { 0 };

	if (!ent || !ent->client)
	{
		return;
	}

	VectorSet(mins, -8, -8, 0);
	VectorSet(maxs, 8, 8, 24);

	yawonly[ROLL] = 0;
	yawonly[PITCH] = 0;
	yawonly[YAW] = ent->client->ps.viewangles[YAW];

	AngleVectors(yawonly, fwd, NULL, NULL);

	fwdorg[0] = ent->client->ps.origin[0] + fwd[0] * 64;
	fwdorg[1] = ent->client->ps.origin[1] + fwd[1] * 64;
	fwdorg[2] = ent->client->ps.origin[2] + fwd[2] * 64;

	gentity_t* sentry = G_Spawn();

	sentry->classname = "sentryGun";
	sentry->s.modelIndex = G_model_index("models/items/psgun.glm"); //replace ASAP

	sentry->s.g2radius = 30.0f;
	sentry->s.modelGhoul2 = 1;

	G_SetOrigin(sentry, fwdorg);
	sentry->parent = ent;
	sentry->r.contents = CONTENTS_SOLID;
	sentry->s.solid = 2;
	sentry->clipmask = MASK_SOLID;
	VectorCopy(mins, sentry->r.mins);
	VectorCopy(maxs, sentry->r.maxs);
	sentry->genericValue3 = ent->s.number;
	sentry->genericValue2 = ent->client->sess.sessionTeam; //so we can remove ourself if our owner changes teams
	sentry->genericValue15 = HI_SENTRY_GUN;
	sentry->r.absmin[0] = sentry->s.pos.trBase[0] + sentry->r.mins[0];
	sentry->r.absmin[1] = sentry->s.pos.trBase[1] + sentry->r.mins[1];
	sentry->r.absmin[2] = sentry->s.pos.trBase[2] + sentry->r.mins[2];
	sentry->r.absmax[0] = sentry->s.pos.trBase[0] + sentry->r.maxs[0];
	sentry->r.absmax[1] = sentry->s.pos.trBase[1] + sentry->r.maxs[1];
	sentry->r.absmax[2] = sentry->s.pos.trBase[2] + sentry->r.maxs[2];
	sentry->s.eType = ET_GENERAL;
	sentry->s.pos.trType = TR_GRAVITY; //STATIONARY;
	sentry->s.pos.trTime = level.time;
	sentry->touch = SentryTouch;
	sentry->nextthink = level.time;
	sentry->genericValue4 = ENTITYNUM_NONE; //genericValue4 used as enemy index

	sentry->genericValue5 = 1000;

	sentry->genericValue8 = level.time;

	sentry->alliedTeam = ent->client->sess.sessionTeam;

	ent->client->ps.fd.sentryDeployed = qtrue;

	trap->LinkEntity((sharedEntity_t*)sentry);

	sentry->s.owner = ent->s.number;
	sentry->s.otherEntityNum = ent->s.number; // mark owner info for duel
	sentry->s.weapon = WP_TURRET; //so I can identify the entity as sentry gun client side
	sentry->s.shouldtarget = qtrue;
	if (level.gametype >= GT_TEAM)
	{
		sentry->s.teamowner = ent->client->sess.sessionTeam;
	}
	else
	{
		sentry->s.teamowner = 16;
	}
	NPC_SetAnim(ent, SETANIM_TORSO, BOTH_INV_USE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

	SP_PAS(sentry);
}

//------------------------------------------------------------------------
void ItemUse_Sentry2(gentity_t* ent)
//------------------------------------------------------------------------
{
	vec3_t fwd = { 0 }, fwdorg = { 0 };
	vec3_t yawonly = { 0 };
	vec3_t mins = { 0 }, maxs = { 0 };

	if (!ent || !ent->client)
	{
		return;
	}

	VectorSet(mins, -8, -8, 0);
	VectorSet(maxs, 8, 8, 24);

	yawonly[ROLL] = 0;
	yawonly[PITCH] = 0;
	yawonly[YAW] = ent->client->ps.viewangles[YAW];

	AngleVectors(yawonly, fwd, NULL, NULL);

	fwdorg[0] = ent->client->ps.origin[0] + fwd[0] * 64;
	fwdorg[1] = ent->client->ps.origin[1] + fwd[1] * 64;
	fwdorg[2] = ent->client->ps.origin[2] + fwd[2] * 64;

	gentity_t* sentry = G_Spawn();

	sentry->classname = "sentryGun";
	sentry->s.modelIndex = G_model_index("models/items/psgun.glm"); //replace ASAP

	sentry->s.g2radius = 30.0f;
	sentry->s.modelGhoul2 = 1;

	G_SetOrigin(sentry, fwdorg);
	sentry->parent = ent;
	sentry->r.contents = CONTENTS_SOLID;
	sentry->s.solid = 2;
	sentry->clipmask = MASK_SOLID;
	VectorCopy(mins, sentry->r.mins);
	VectorCopy(maxs, sentry->r.maxs);
	sentry->genericValue3 = ent->s.number;
	sentry->genericValue2 = ent->client->sess.sessionTeam; //so we can remove ourself if our owner changes teams
	sentry->genericValue15 = HI_SENTRY_GUN;
	sentry->r.absmin[0] = sentry->s.pos.trBase[0] + sentry->r.mins[0];
	sentry->r.absmin[1] = sentry->s.pos.trBase[1] + sentry->r.mins[1];
	sentry->r.absmin[2] = sentry->s.pos.trBase[2] + sentry->r.mins[2];
	sentry->r.absmax[0] = sentry->s.pos.trBase[0] + sentry->r.maxs[0];
	sentry->r.absmax[1] = sentry->s.pos.trBase[1] + sentry->r.maxs[1];
	sentry->r.absmax[2] = sentry->s.pos.trBase[2] + sentry->r.maxs[2];
	sentry->s.eType = ET_GENERAL;
	sentry->s.pos.trType = TR_GRAVITY; //STATIONARY;
	sentry->s.pos.trTime = level.time;
	sentry->touch = SentryTouch;
	sentry->nextthink = level.time;
	sentry->genericValue4 = ENTITYNUM_NONE; //genericValue4 used as enemy index

	sentry->genericValue5 = 1000;

	sentry->genericValue8 = level.time;

	sentry->alliedTeam = ent->client->sess.sessionTeam;

	trap->LinkEntity((sharedEntity_t*)sentry);

	sentry->parent->sentryDeadThink = 0;

	sentry->s.owner = ent->s.number;
	sentry->s.shouldtarget = qtrue;
	if (level.gametype >= GT_TEAM)
	{
		sentry->s.teamowner = ent->client->sess.sessionTeam;
	}
	else
	{
		sentry->s.teamowner = 16;
	}

	SP_PAS(sentry);
}

extern gentity_t* NPC_SpawnType(const gentity_t* ent, const char* npc_type, const char* targetname, qboolean isVehicle);
extern void NPC_SetMoveGoal(const gentity_t* ent, vec3_t point, int radius, qboolean isNavGoal, int combatPoint, gentity_t* targetEnt);
gentity_t* ViewTarget(const gentity_t* ent, int length, vec3_t* target, cplane_t* plane);

void ItemUse_Seeker(gentity_t* ent)
{
	if (level.gametype == GT_SIEGE && d_siegeSeekerNPC.integer)
	{
		//actualy spawn a remote NPC
		gentity_t* remote = NPC_SpawnType(ent, "remote", NULL, qfalse);

		if (remote && remote->client)
		{
			//set it to my team
			remote->s.owner = remote->r.ownerNum = ent->s.number;
			remote->activator = ent;
			if (ent->client->sess.sessionTeam == TEAM_BLUE)
			{
				remote->client->playerTeam = NPCTEAM_PLAYER;
			}
			else if (ent->client->sess.sessionTeam == TEAM_RED)
			{
				remote->client->playerTeam = NPCTEAM_ENEMY;
			}
			else
			{
				remote->client->playerTeam = NPCTEAM_NEUTRAL;
			}
		}
	}
	else
	{
		ent->client->ps.eFlags |= EF_SEEKERDRONE;
		ent->client->ps.droneExistTime = level.time + 30000;
		ent->client->ps.droneFireTime = level.time + 1500;
		NPC_SetAnim(ent, SETANIM_TORSO, TORSO_HANDSIGNAL3, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}
}

void ItemUse_ATST(gentity_t* ent)
{
	gentity_t* decca = NPC_SpawnType(ent, "ATST_vehicle", NULL, qtrue);

	if (decca && decca->client)
	{
		NPC_SetAnim(ent, SETANIM_TORSO, BOTH_INV_USE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		G_Sound(ent, CHAN_BODY, G_SoundIndex("sound/chars/atst/atst_hatch_open.mp3"));
	}
}

void ItemUse_Rancor(gentity_t* ent)
{
	gentity_t* rancor = NPC_SpawnType(ent, "rancor", NULL, qtrue);

	if (rancor && rancor->client)
	{
		NPC_SetAnim(ent, SETANIM_TORSO, BOTH_INV_USE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		G_Sound(ent, CHAN_BODY, G_SoundIndex("sound/chars/rancor/rancor_roar_02.mp3"));
	}
}

void ItemUse_Decca(gentity_t* ent)
{
	gentity_t* decca = NPC_SpawnType(ent, "droideka_veh", NULL, qtrue);

	if (decca && decca->client)
	{
		NPC_SetAnim(ent, SETANIM_TORSO, BOTH_INV_USE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		G_Sound(ent, CHAN_BODY, G_SoundIndex("sound/chars/droideka/foldout.mp3"));
	}
}

void ItemUse_Swoop(gentity_t* ent)
{
	gentity_t* swoop = NPC_SpawnType(ent, "swoop_mp", NULL, qtrue);

	if (swoop && swoop->client)
	{
		NPC_SetAnim(ent, SETANIM_TORSO, BOTH_INV_USE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		G_Sound(ent, CHAN_BODY, G_SoundIndex("sound/vehicles/swoop/on.mp3"));
	}
}

static void MedPackGive(gentity_t* ent, const int amount)
{
	if (!ent || !ent->client)
	{
		return;
	}
	if (ent->client->ps.duelInProgress)
	{
		return;
	}

	if (ent->health <= 0 ||
		ent->client->ps.stats[STAT_HEALTH] <= 0 ||
		ent->client->ps.eFlags & EF_DEAD)
	{
		return;
	}

	if (ent->health >= ent->client->ps.stats[STAT_MAX_HEALTH])
	{
		return;
	}

	ent->health += amount;
	NPC_SetAnim(ent, SETANIM_TORSO, BOTH_FORCEHEAL_QUICK, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

	if (ent->health > ent->client->ps.stats[STAT_MAX_HEALTH])
	{
		ent->health = ent->client->ps.stats[STAT_MAX_HEALTH];
	}
}

void ItemUse_MedPack_Big(gentity_t* ent)
{
	MedPackGive(ent, MAX_MEDPACK_BIG_HEAL_AMOUNT);
}

void ItemUse_MedPack(gentity_t* ent)
{
	MedPackGive(ent, MAX_MEDPACK_HEAL_AMOUNT);
}

#define JETPACK_TOGGLE_TIME			1000

void Jetpack_Off(const gentity_t* ent)
{
	//create effects?
	assert(ent && ent->client);

	if (!ent->client->jetPackOn)
	{
		//aready off
		return;
	}
	if (!PM_InKnockDown(&ent->client->ps))
	{
		if (ent->client->ps.eFlags & EF3_DUAL_WEAPONS)
		{
			ent->client->ps.torsoAnim = WeaponReadyAnim2[ent->client->ps.weapon];
			ent->client->ps.legsAnim = WeaponReadyAnim2[ent->client->ps.weapon];
		}
		else
		{
			ent->client->ps.torsoAnim = WeaponReadyAnim[ent->client->ps.weapon];
			ent->client->ps.legsAnim = WeaponReadyAnim[ent->client->ps.weapon];
		}
	}

	ent->client->jetPackOn = qfalse;
	// SJE 2026-12-03: the jetpack-off sound when it shuts off (landing, out of fuel, toggled off), as SP's Boba_FlyStop
	G_Sound((gentity_t*)ent, CHAN_ITEM, G_SoundIndex("sound/chars/boba/bf_land.wav"));
}

#define JETPACK_IGNITE_THRUST 300.0f

void Jetpack_On(gentity_t* ent)
{
	//create effects?
	assert(ent && ent->client);

	if (ent->client->jetPackOn)
	{
		//aready on
		return;
	}

	if (ent->client->ps.fd.forceGripBeingGripped >= level.time)
	{
		//can't turn on during grip interval
		return;
	}

	if (ent->client->ps.fallingToDeath)
	{
		//too late!
		return;
	}

	G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/jetpack/ignite.wav"));

	ent->client->jetPackOn = qtrue;

	// upward thrust on ignition (as MD and SP): the jetpack kicks in with a jolt instead of just stopping the fall
	// The lift is exactly the ignition thrust and the ground speed no more than a run: the flight has no gravity and
	// only SP's light jetpack friction, so a force jump's speed (the jetpack users have Force Jump 3) carried into it
	// threw the player across the map.
	ent->client->ps.velocity[2] = JETPACK_IGNITE_THRUST;
	{
		const float maxRun = ent->client->ps.speed > 0 ? (float)ent->client->ps.speed : 250.0f;
		const float groundSpeed = sqrt(ent->client->ps.velocity[0] * ent->client->ps.velocity[0]
			+ ent->client->ps.velocity[1] * ent->client->ps.velocity[1]);

		if (groundSpeed > maxRun)
		{
			ent->client->ps.velocity[0] *= maxRun / groundSpeed;
			ent->client->ps.velocity[1] *= maxRun / groundSpeed;
		}
	}
}

#define FLAMETHROWER_RADIUS 200
#define FLAMETHROWER_DAMAGE 2

//-----------------------------------------------------------------------------
// Flamethrower_Fire
//
// Area/cone-based flamethrower damage in front of the firing player.
// - Uses a box query to collect nearby entities.
// - Filters by cone (dot product), distance, PVS, and LOS.
// - Applies low, continuous damage and burn/throw reactions.
// - Uses static buffers to avoid excessive stack usage.
//-----------------------------------------------------------------------------
extern void QDECL G_Printf(const char* msg, ...);

void Flamethrower_Fire(gentity_t* self)
{
	static int        s_entityIndexList[MAX_GENTITIES];
	static gentity_t* s_entityList[MAX_GENTITIES];
	static trace_t    s_tr;

	vec3_t forward = { 0 };
	vec3_t center = { 0 };
	vec3_t mins = { 0 };
	vec3_t maxs = { 0 };
	vec3_t v = { 0 };
	vec3_t size = { 0 };
	vec3_t ent_org = { 0 };
	vec3_t dir = { 0 };

	float radius = 0.0f;
	int   num_listed_entities = 0;
	int   i = 0;
	int   e = 0;

	if (self == NULL || self->client == NULL)
	{
		G_Printf("Flamethrower_Fire: called with invalid self or missing client\n");
		return;
	}

	radius = FLAMETHROWER_RADIUS;

	// Direction the player is looking
	AngleVectors(self->client->ps.viewangles, forward, NULL, NULL);
	VectorNormalize(forward);

	// Center of the search volume (player origin)
	VectorCopy(self->client->ps.origin, center);

	// Build an AABB around the player for the initial entity query
	for (i = 0; i < 3; i++)
	{
		mins[i] = center[i] - radius;
		maxs[i] = center[i] + radius;
	}

	// Collect entities in the box
	num_listed_entities = trap->EntitiesInBox(mins, maxs, s_entityIndexList, MAX_GENTITIES);
	if (num_listed_entities <= 0)
	{
		return;
	}
	if (num_listed_entities > MAX_GENTITIES)
	{
		num_listed_entities = MAX_GENTITIES;
	}

	// Resolve indices to gentity_t pointers (with bounds safety)
	for (i = 0; i < num_listed_entities; i++)
	{
		int entNum = s_entityIndexList[i];

		if (entNum < 0 || entNum >= level.num_entities)
		{
			s_entityList[i] = NULL;
		}
		else
		{
			s_entityList[i] = &g_entities[entNum];
		}
	}

	// Process each candidate entity
	for (e = 0; e < num_listed_entities; e++)
	{
		gentity_t* traceEnt = NULL;
		float      dot = 0.0f;
		float      dist = 0.0f;
		int        damage = 0;

		traceEnt = s_entityList[e];

		if (traceEnt == NULL)
		{
			continue;
		}
		if (traceEnt == self)
		{
			continue;
		}
		if (!traceEnt->inuse)
		{
			continue;
		}
		if (!traceEnt->takedamage)
		{
			continue;
		}
		if (!g_friendlyFire.integer && OnSameTeam(self, traceEnt))
		{
			continue;
		}

		// Compute closest distance from center to the entity's bounding box
		for (i = 0; i < 3; i++)
		{
			if (center[i] < traceEnt->r.absmin[i])
			{
				v[i] = traceEnt->r.absmin[i] - center[i];
			}
			else if (center[i] > traceEnt->r.absmax[i])
			{
				v[i] = center[i] - traceEnt->r.absmax[i];
			}
			else
			{
				v[i] = 0.0f;
			}
		}

		// Entity center
		VectorSubtract(traceEnt->r.absmax, traceEnt->r.absmin, size);
		VectorMA(traceEnt->r.absmin, 0.5f, size, ent_org);

		// Check cone: must be in front of the player
		VectorSubtract(ent_org, center, dir);
		VectorNormalize(dir);
		dot = DotProduct(dir, forward);
		if (dot < 0.5f)
		{
			continue;
		}

		// Check radial distance
		dist = VectorLength(v);
		if (dist >= radius)
		{
			continue;
		}

		// Must be in PVS (unless bmodel)
		if (!traceEnt->r.bmodel && !trap->InPVS(ent_org, self->client->ps.origin))
		{
			continue;
		}

		// LOS trace from player to entity center
		trap->Trace(&s_tr,
			self->client->ps.origin,
			vec3_origin,
			vec3_origin,
			ent_org,
			self->s.number,
			MASK_SHOT,
			qfalse,
			0,
			0);

		// Blocked by something else
		if (s_tr.fraction < 1.0f && s_tr.entityNum != traceEnt->s.number)
		{
			continue;
		}

		// Apply damage and reactions
		if (s_tr.entityNum < ENTITYNUM_WORLD && traceEnt->takedamage)
		{
			damage = FLAMETHROWER_DAMAGE;

			G_Damage(traceEnt,
				self,
				self,
				dir,
				s_tr.endpos,
				damage,
				DAMAGE_NO_ARMOR | DAMAGE_NO_KNOCKBACK | DAMAGE_IGNORE_TEAM,
				MOD_BURNING);

			if (traceEnt->health > 0)
			{
				// Small push from the flame
				G_Throw(traceEnt, dir, 30);

				if (traceEnt->client != NULL)
				{
					// Impact FX and flinch animation
					G_PlayBoltedEffect(G_EffectIndex("flamethrower/flame_impact"), traceEnt, "thoracic");
					NPC_SetAnim(traceEnt,
						SETANIM_TORSO,
						BOTH_FACEPROTECT,
						SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}

				// Apply burning state
				player_Burn(traceEnt);
			}
		}
		else
		{
			// Maintain/clear burn state on non-direct-hit cases
			Player_CheckBurn(traceEnt);
		}
	}
}

extern qboolean G_ControlledByPlayer(const gentity_t* self);
void ItemUse_FlameThrower(const gentity_t* ent)
{
	if (ent->client->ps.jetpackFuel < 15)
	{//can't use flamethrower
		return;
	}

	if (PM_InLedgeMove(ent->client->ps.legsAnim))
	{
		//can't use flamethrower while in ledgegrab
		return;
	}

	if (ent->client->ps.weapon == WP_SABER)
	{
		//can't use flamethrower with saber
		return;
	}

	ent->client->flameTime = level.time + 300;
}

#define CLOAK_TOGGLE_TIME			1000
extern void Jedi_Cloak(gentity_t* self);
extern void player_Cloak(gentity_t* self);
extern void Jedi_Decloak(gentity_t* self);

#define SPHERESHIELD_TOGGLE_TIME			1000
#define OVERLOAD_TOGGLE_TIME			1000

extern void Sphereshield_On(gentity_t* self);
extern void Sphereshield_Off(gentity_t* self);
void ItemUse_UseSphereshield(gentity_t* ent)
{
	assert(ent && ent->client);

	if (ent->client->sphereshieldToggleTime >= level.time)
	{
		return;
	}

	if (ent->health <= 0 ||
		ent->client->ps.stats[STAT_HEALTH] <= 0 ||
		(ent->client->ps.eFlags & EF_DEAD) ||
		ent->client->ps.pm_type == PM_DEAD)
	{ //can't use it when dead under any circumstances.
		return;
	}

	if (!ent->client->ps.powerups[PW_SPHERESHIELDED] &&
		ent->client->ps.cloakFuel < 5)
	{ //too low on fuel to start it up
		return;
	}

	if (ent->client->ps.powerups[PW_SPHERESHIELDED])
	{//decloak
		Sphereshield_Off(ent);
	}
	else
	{//cloak
		Sphereshield_On(ent);
	}

	ent->client->sphereshieldToggleTime = level.time + SPHERESHIELD_TOGGLE_TIME;
}

#define TOSSED_ITEM_STAY_PERIOD			20000
#define TOSSED_ITEM_OWNER_NOTOUCH_DUR	1000

static void SpecialItemThink(gentity_t* ent)
{
	const float gravity = 3.0f;
	const float mass = 0.09f;
	const float bounce = 1.1f;

	if (ent->genericValue5 < level.time)
	{
		ent->think = G_FreeEntity;
		ent->nextthink = level.time;
		return;
	}

	G_RunExPhys(ent, gravity, mass, bounce, qfalse, NULL, 0);
	VectorCopy(ent->r.currentOrigin, ent->s.origin);
	ent->nextthink = level.time + 50;
}
void Touch_Item(gentity_t* ent, gentity_t* other, trace_t* trace);

static void G_SpecialSpawnItem(gentity_t* ent, gitem_t* item)
{
	RegisterItem(item);
	ent->item = item;

	//go away if no one wants me
	ent->genericValue5 = level.time + TOSSED_ITEM_STAY_PERIOD;
	ent->think = SpecialItemThink;
	ent->nextthink = level.time + 50;
	ent->clipmask = MASK_SOLID;

	ent->physicsBounce = 0.50f; // items are bouncy
	VectorSet(ent->r.mins, -8, -8, -0);
	VectorSet(ent->r.maxs, 8, 8, 16);

	ent->s.eType = ET_ITEM;
	ent->s.modelIndex = ent->item - bg_itemlist; // store item number in modelIndex

	ent->r.contents = CONTENTS_TRIGGER;
	ent->touch = Touch_Item;

	//can't touch owner for x seconds
	ent->genericValue11 = ent->r.ownerNum;
	ent->genericValue10 = level.time + TOSSED_ITEM_OWNER_NOTOUCH_DUR;

	//so we know to remove when picked up, not respawn
	ent->genericValue9 = 1;

	//kind of a lame value to use, but oh well. This means don't
	//pick up this item clientside with prediction, because we
	//aren't sending over all the data necessary for the player
	//to know if he can.
	ent->s.brokenLimbs = 1;

	//since it uses my server-only physics
	ent->s.eFlags |= EF_CLIENTSMOOTH;
}

#define DISP_HEALTH_ITEM		"item_medpak_instant"
#define DISP_AMMO_ITEM			"ammo_all"

void G_PrecacheDispensers(void)
{
	const gitem_t* item = BG_FindItem(DISP_HEALTH_ITEM);
	if (item)
	{
		RegisterItem(item);
	}

	item = BG_FindItem(DISP_AMMO_ITEM);
	if (item)
	{
		RegisterItem(item);
	}
}

void G_LoadDispensers(void)
{
	const gitem_t* item = BG_FindItem(DISP_HEALTH_ITEM);
	if (item)
	{
		RegisterItem(item);
	}

	item = BG_FindItem(DISP_AMMO_ITEM);
	if (item)
	{
		RegisterItem(item);
	}
}

void ItemUse_UseDisp(gentity_t* ent, int type)
{
	gitem_t* item = NULL;

	if (!ent->client ||
		ent->client->tossableItemDebounce > level.time)
	{
		//can't use it again yet
		return;
	}

	if (ent->client->ps.weaponTime > 0 ||
		ent->client->ps.forceHandExtend != HANDEXTEND_NONE)
	{
		//busy doing something else
		return;
	}

	ent->client->tossableItemDebounce = level.time + TOSS_DEBOUNCE_TIME;

	if (type == HI_HEALTHDISP)
	{
		item = BG_FindItem(DISP_HEALTH_ITEM);
	}
	else
	{
		item = BG_FindItem(DISP_AMMO_ITEM);
	}

	if (item)
	{
		vec3_t fwd = { 0 }, pos = { 0 };

		gentity_t* eItem = G_Spawn();
		eItem->r.ownerNum = ent->s.number;
		eItem->classname = item->classname;

		VectorCopy(ent->client->ps.origin, pos);
		pos[2] += ent->client->ps.viewheight;

		G_SetOrigin(eItem, pos);
		VectorCopy(eItem->r.currentOrigin, eItem->s.origin);
		trap->LinkEntity((sharedEntity_t*)eItem);

		G_SpecialSpawnItem(eItem, item);

		AngleVectors(ent->client->ps.viewangles, fwd, NULL, NULL);
		VectorScale(fwd, 128.0f, eItem->epVelocity);
		eItem->epVelocity[2] = 16.0f;

		NPC_SetAnim(ent, SETANIM_TORSO, BOTH_BUTTON2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

		gentity_t* te = G_TempEntity(ent->client->ps.origin, EV_LOCALTIMER);
		te->s.time = level.time;
		te->s.time2 = TOSS_DEBOUNCE_TIME;
		te->s.owner = ent->client->ps.clientNum;
	}
}

//===============================================
//Portable E-Web -rww
//===============================================
//put the e-web away/remove it from the owner
static qboolean EWebIsMapEWeb(const gentity_t* eweb);
static void MapEWebRelease(gentity_t* eweb);

static void EWebDisattach(const gentity_t* owner, gentity_t* eweb)
{
	if (EWebIsMapEWeb(eweb))
	{
		MapEWebRelease(eweb); // a map's e-web stays where it is
		return;
	}
	owner->client->ewebIndex = 0;
	owner->client->ps.emplacedIndex = 0;
	if (owner->health > 0)
	{
		owner->client->ps.stats[STAT_WEAPONS] = eweb->genericValue11;
		owner->client->ps.stats[STAT_WEAPONS2] = eweb->genericValue12;
	}
	else
	{
		BG_ClearWeapons(owner->client->ps.stats);
	}
	eweb->think = G_FreeEntity;
	eweb->nextthink = level.time;
}

//precache misc e-web assets
void EWebPrecache(void)
{
	RegisterItem(BG_FindItemForWeapon(WP_TURRET));
	G_EffectIndex("detpack/explosion.efx");
	G_EffectIndex("turret/muzzle_flash.efx");
}

//e-web death
#define EWEB_DEATH_RADIUS		128
#define EWEB_DEATH_DMG			90

extern void BG_CycleInven(playerState_t* ps, int direction); //bg_misc.c

static void EWebDie(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod)
{
	vec3_t fx_dir = { 0 };

	g_radius_damage(self->r.currentOrigin, self, EWEB_DEATH_DMG, EWEB_DEATH_RADIUS, self, self, MOD_SUICIDE);

	VectorSet(fx_dir, 1.0f, 0.0f, 0.0f);
	G_PlayEffect(EFFECT_EXPLOSION_DETPACK, self->r.currentOrigin, fx_dir);

	if (self->r.ownerNum != ENTITYNUM_NONE)
	{
		const gentity_t* owner = &g_entities[self->r.ownerNum];

		if (owner->inuse && owner->client)
		{
			EWebDisattach(owner, self);

			//make sure it resets next time we spawn one in case we someone obtain one before death
			owner->client->ewebHealth = -1;

			//take it away from him, it is gone forever.
			owner->client->ps.stats[STAT_HOLDABLE_ITEMS] &= ~(1 << HI_EWEB);

			if (owner->client->ps.stats[STAT_HOLDABLE_ITEM] > 0 &&
				bg_itemlist[owner->client->ps.stats[STAT_HOLDABLE_ITEM]].giType == IT_HOLDABLE &&
				bg_itemlist[owner->client->ps.stats[STAT_HOLDABLE_ITEM]].giTag == HI_EWEB)
			{
				//he has it selected so deselect it and select the first thing available
				owner->client->ps.stats[STAT_HOLDABLE_ITEM] = 0;
				BG_CycleInven(&owner->client->ps, 1);
			}
		}
	}
}

//e-web pain
static void EWebPain(const gentity_t* self, gentity_t* attacker, int damage)
{
	//update the owner's health status of me
	if (self->r.ownerNum != ENTITYNUM_NONE)
	{
		const gentity_t* owner = &g_entities[self->r.ownerNum];

		if (owner->inuse && owner->client)
		{
			owner->client->ewebHealth = self->health;
		}
	}
}

//special routine for tracking angles between client and server
static void EWeb_SetBoneAngles(gentity_t* ent, const char* bone, vec3_t angles)
{
	int* thebone = &ent->s.boneIndex1;
	int* firstFree = NULL;
	int i = 0;
	const int boneIndex = G_BoneIndex(bone);
	vec3_t* boneVector = &ent->s.boneAngles1;
	vec3_t* freeBoneVec = NULL;

	while (thebone)
	{
		if (!*thebone && !firstFree)
		{
			//if the value is 0 then this index is clear, we can use it if we don't find the bone we want already existing.
			firstFree = thebone;
			freeBoneVec = boneVector;
		}
		else if (*thebone)
		{
			if (*thebone == boneIndex)
			{
				//this is it
				break;
			}
		}

		switch (i)
		{
		case 0:
			thebone = &ent->s.boneIndex2;
			boneVector = &ent->s.boneAngles2;
			break;
		case 1:
			thebone = &ent->s.boneIndex3;
			boneVector = &ent->s.boneAngles3;
			break;
		case 2:
			thebone = &ent->s.boneIndex4;
			boneVector = &ent->s.boneAngles4;
			break;
		default:
			thebone = NULL;
			boneVector = NULL;
			break;
		}

		i++;
	}

	if (!thebone)
	{
		//didn't find it, create it
		if (!firstFree)
		{
			//no free bones.. can't do a thing then.
			Com_Printf("WARNING: E-Web has no free bone indexes\n");
			return;
		}

		thebone = firstFree;

		*thebone = boneIndex;
		boneVector = freeBoneVec;
	}

	//If we got here then we have a vector and an index.

	//Copy the angles over the vector in the entitystate, so we can use the corresponding index
	//to set the bone angles on the client.
	VectorCopy(angles, *boneVector);

	//Now set the angles on our server instance if we have one.

	if (!ent->ghoul2)
	{
		return;
	}

	const int flags = BONE_ANGLES_POSTMULT;
	const int up = POSITIVE_Y;
	const int right = NEGATIVE_Z;
	const int forward = NEGATIVE_X;

	//first 3 bits is forward, second 3 bits is right, third 3 bits is up
	ent->s.boneOrient = forward | right << 3 | up << 6;

	trap->G2API_SetBoneAngles(ent->ghoul2,
		0,
		bone,
		angles,
		flags,
		up,
		right,
		forward,
		NULL,
		100,
		level.time);
}

//start an animation on model_root both server side and client side
static void EWeb_SetBoneAnim(gentity_t* eweb, const int startFrame, const int endFrame)
{
	//set info on the entity so it knows to start the anim on the client next snapshot.
	eweb->s.eFlags |= EF_G2ANIMATING;

	if (eweb->s.torsoAnim == startFrame && eweb->s.legsAnim == endFrame)
	{
		//already playing this anim, let's flag it to restart
		eweb->s.torsoFlip = !eweb->s.torsoFlip;
	}
	else
	{
		eweb->s.torsoAnim = startFrame;
		eweb->s.legsAnim = endFrame;
	}

	//now set the animation on the server ghoul2 instance.
	assert(eweb->ghoul2);
	trap->G2API_SetBoneAnim(eweb->ghoul2, 0, "model_root", startFrame, endFrame,
		BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND, 1.0f, level.time, -1, 100);
}

//fire a shot off
#define EWEB_MISSILE_DAMAGE			20

static void EWebFire(gentity_t* owner, gentity_t* eweb)
{
	mdxaBone_t boltMatrix = { 0 };
	vec3_t p = { 0 }, d = { 0 }, bPoint = { 0 };

	if (eweb->genericValue10 == -1)
	{
		//oh no
		assert(!"Bad e-web bolt");
		return;
	}

	//get the muzzle point
	trap->G2API_GetBoltMatrix(eweb->ghoul2, 0, eweb->genericValue10, &boltMatrix, eweb->s.apos.trBase,
		eweb->r.currentOrigin, level.time, NULL, eweb->modelScale);
	BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, p);
	BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_Y, d);

	//Start the thing backwards into the bounding box so it can't start inside other solid things
	VectorMA(p, -16.0f, d, bPoint);

	//create the missile
	gentity_t* missile = CreateMissile(bPoint, d, 1200.0f, 10000, owner, qfalse);

	missile->classname = "generic_proj";
	missile->s.weapon = WP_TURRET;

	missile->damage = EWEB_MISSILE_DAMAGE;
	missile->dflags = DAMAGE_DEATH_KNOCKBACK;
	missile->methodOfDeath = MOD_TURBLAST;
	missile->clipmask = MASK_SHOT;

	//ignore the e-web entity
	missile->passThroughNum = eweb->s.number + 1;

	//times it can bounce before it dies
	missile->bounceCount = 8;

	//play the muzzle flash
	vectoangles(d, d);
	G_PlayEffectID(G_EffectIndex("turret/muzzle_flash.efx"), p, d);
}

//lock the owner into place relative to the cannon pos
static void EWebPositionUser(gentity_t* owner, gentity_t* eweb)
{
	mdxaBone_t boltMatrix = { 0 };
	vec3_t p = { 0 }, d = { 0 };
	trace_t tr = { 0 };

	trap->G2API_GetBoltMatrix(eweb->ghoul2, 0, eweb->genericValue9, &boltMatrix, eweb->s.apos.trBase,
		eweb->r.currentOrigin, level.time, NULL, eweb->modelScale);
	BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, p);
	BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_X, d);

	VectorMA(p, 32.0f, d, p);
	p[2] = eweb->r.currentOrigin[2];

	p[2] += 4.0f;

	trap->Trace(&tr, owner->client->ps.origin, owner->r.mins, owner->r.maxs, p, owner->s.number, MASK_PLAYERSOLID,
		qfalse, 0, 0);

	qboolean clear = !tr.startsolid && !tr.allsolid && tr.fraction == 1.0f ? qtrue : qfalse;

	if (!clear && EWebIsMapEWeb(eweb))
	{
		// a map e-web is walked up to from any side and someone may stand behind it: as SP (g_emplaced.cpp
		// EWebPositionUser) the spot behind it when that is free, else as far toward it as he gets, and he stays on the
		// gun (the way there from his side hit the gun's own box or the other player: let go of it after one frame,
		// 2026-12-12, hoth2)
		trap->Trace(&tr, p, owner->r.mins, owner->r.maxs, p, owner->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);
		if (tr.startsolid || tr.allsolid)
		{
			trap->Trace(&tr, owner->client->ps.origin, owner->r.mins, owner->r.maxs, p, owner->s.number,
				MASK_PLAYERSOLID, qfalse, 0, 0);
			if (tr.startsolid || tr.allsolid)
			{
				return; // no room to move at all: where he is
			}
			VectorCopy(tr.endpos, p);
		}
		clear = qtrue;
	}

	if (clear)
	{
		//all clear, we can move there
		vec3_t pDown = { 0 };

		VectorCopy(p, pDown);
		pDown[2] -= 7.0f;
		trap->Trace(&tr, p, owner->r.mins, owner->r.maxs, pDown, owner->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);

		if (!tr.startsolid && !tr.allsolid)
		{
			VectorSubtract(owner->client->ps.origin, tr.endpos, d);
			if (VectorLength(d) > 1.0f)
			{
				//we moved, do some animating
				vec3_t dAng = { 0 };
				int aFlags = SETANIM_FLAG_HOLD;

				vectoangles(d, dAng);
				dAng[YAW] = AngleSubtract(owner->client->ps.viewangles[YAW], dAng[YAW]);
				if (dAng[YAW] > 0.0f)
				{
					if (owner->client->ps.legsAnim == BOTH_STRAFE_RIGHT1)
					{
						//reset to change direction
						aFlags |= SETANIM_FLAG_OVERRIDE;
					}
					G_SetAnim(owner, &owner->client->pers.cmd, SETANIM_LEGS, BOTH_STRAFE_LEFT1, aFlags, 0);
				}
				else
				{
					if (owner->client->ps.legsAnim == BOTH_STRAFE_LEFT1)
					{
						//reset to change direction
						aFlags |= SETANIM_FLAG_OVERRIDE;
					}
					G_SetAnim(owner, &owner->client->pers.cmd, SETANIM_LEGS, BOTH_STRAFE_RIGHT1, aFlags, 0);
				}
			}
			else if (owner->client->ps.legsAnim == BOTH_STRAFE_RIGHT1 || owner->client->ps.legsAnim == BOTH_STRAFE_LEFT1)
			{
				//don't keep animating in place
				owner->client->ps.legsTimer = 0;
			}

			G_SetOrigin(owner, tr.endpos);
			VectorCopy(tr.endpos, owner->client->ps.origin);
		}
	}
	else
	{
		//can't move here.. stop using the thing I guess
		EWebDisattach(owner, eweb);
	}
}

//keep the bone angles updated based on the owner's look dir
static void EWebUpdateBoneAngles(gentity_t* owner, gentity_t* eweb)
{
	vec3_t yAng = { 0 };
	const float turnCap = 4.0f; //max degrees we can turn per update

	VectorClear(yAng);
	const float ideal = AngleSubtract(owner->client->ps.viewangles[YAW], eweb->s.angles[YAW]);
	float incr = AngleSubtract(ideal, eweb->angle);

	if (incr > turnCap)
	{
		incr = turnCap;
	}
	else if (incr < -turnCap)
	{
		incr = -turnCap;
	}

	eweb->angle += incr;

	yAng[0] = eweb->angle;
	EWeb_SetBoneAngles(eweb, "cannon_Yrot", yAng);

	EWebPositionUser(owner, eweb);
	if (!owner->client->ewebIndex)
	{
		//was removed during position function
		return;
	}

	VectorClear(yAng);
	yAng[2] = AngleSubtract(owner->client->ps.viewangles[PITCH], eweb->s.angles[PITCH]) * 0.8f;
	EWeb_SetBoneAngles(eweb, "cannon_Xrot", yAng);
}

//keep it updated
extern int BG_EmplacedView(vec3_t base_angles, vec3_t angles, float* new_yaw, float constraint); //bg_misc.c

static void EWebThink(gentity_t* self)
{
	qboolean killMe = qfalse;
	const float gravity = 3.0f;
	const float mass = 0.09f;
	const float bounce = 1.1f;

	if (self->r.ownerNum == ENTITYNUM_NONE)
	{
		killMe = qtrue;
	}
	else
	{
		gentity_t* owner = &g_entities[self->r.ownerNum];

		if (!owner->inuse || !owner->client || owner->client->pers.connected != CON_CONNECTED ||
			owner->client->ewebIndex != self->s.number || owner->health < 1)
		{
			killMe = qtrue;
		}
		else if (owner->client->ps.emplacedIndex != self->s.number)
		{
			//just go back to the inventory then
			EWebDisattach(owner, self);
			return;
		}

		if (!killMe)
		{
			float yaw = 0.0f;

			if (BG_EmplacedView(owner->client->ps.viewangles, self->s.angles, &yaw, self->s.origin2[0]))
			{
				owner->client->ps.viewangles[YAW] = yaw;
			}
			owner->client->ps.weapon = WP_EMPLACED_GUN;
			BG_SetOnlyWeapon(owner->client->ps.stats, WP_EMPLACED_GUN);

			if (self->genericValue8 < level.time)
			{
				//make sure the anim timer is done
				EWebUpdateBoneAngles(owner, self);
				if (!owner->client->ewebIndex)
				{
					//was removed during position function
					return;
				}

				if (owner->client->pers.cmd.buttons & BUTTON_ATTACK)
				{
					if (self->genericValue5 < level.time)
					{
						//we can fire another shot off
						EWebFire(owner, self);

						//cheap firing anim
						EWeb_SetBoneAnim(self, 2, 4);
						self->genericValue3 = 1;

						//set fire debounce time
						self->genericValue5 = level.time + 100;
					}
				}
				else if (self->genericValue5 < level.time && self->genericValue3)
				{
					//reset the anim back to non-firing
					EWeb_SetBoneAnim(self, 0, 1);
					self->genericValue3 = 0;
				}
			}
		}
	}

	if (killMe)
	{
		//something happened to the owner, let's explode
		EWebDie(self, self, self, 999, MOD_SUICIDE);
		return;
	}

	//run some physics on it real quick so it falls and stuff properly
	G_RunExPhys(self, gravity, mass, bounce, qfalse, NULL, 0);

	self->nextthink = level.time;
}

#define EWEB_HEALTH			200

//spawn and set up an e-web ent
static gentity_t* EWeb_Create(gentity_t* spawner)
{
	const char* modelName = "models/map_objects/hoth/eweb_model.glm";
	const int failSound = G_SoundIndex("sound/interface/shieldcon_empty");
	trace_t tr = { 0 };
	vec3_t fAng = { 0 }, fwd = { 0 }, pos = { 0 }, downPos = { 0 }, s = { 0 };
	vec3_t mins = { 0 }, maxs = { 0 };

	VectorSet(mins, -32, -32, -24);
	VectorSet(maxs, 32, 32, 24);

	VectorSet(fAng, 0, spawner->client->ps.viewangles[1], 0);
	AngleVectors(fAng, fwd, 0, 0);

	VectorCopy(spawner->client->ps.origin, s);
	//allow some fudge
	s[2] += 12.0f;

	VectorMA(s, 48.0f, fwd, pos);

	trap->Trace(&tr, s, mins, maxs, pos, spawner->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);

	if (tr.allsolid || tr.startsolid || tr.fraction != 1.0f)
	{
		//can't spawn here, we are in solid
		G_Sound(spawner, CHAN_AUTO, failSound);
		return NULL;
	}

	gentity_t* ent = G_Spawn();

	ent->clipmask = MASK_PLAYERSOLID;
	ent->r.contents = MASK_PLAYERSOLID;

	ent->physicsObject = qtrue;

	//for the sake of being able to differentiate client-side between this and an emplaced gun
	ent->s.weapon = WP_NONE;

	VectorCopy(pos, downPos);
	downPos[2] -= 18.0f;
	trap->Trace(&tr, pos, mins, maxs, downPos, spawner->s.number, MASK_PLAYERSOLID, qfalse, 0, 0);

	if (tr.startsolid || tr.allsolid || tr.fraction == 1.0f || tr.entityNum < ENTITYNUM_WORLD)
	{
		//didn't hit ground.
		G_FreeEntity(ent);
		G_Sound(spawner, CHAN_AUTO, failSound);
		return NULL;
	}

	VectorCopy(tr.endpos, pos);

	G_SetOrigin(ent, pos);

	VectorCopy(fAng, ent->s.apos.trBase);
	VectorCopy(fAng, ent->r.currentAngles);

	ent->s.owner = spawner->s.number;
	ent->s.teamowner = spawner->client->sess.sessionTeam;

	ent->takedamage = qtrue;

	if (spawner->client->ewebHealth <= 0)
	{
		//refresh the owner's e-web health if its last e-web did not exist or was killed
		spawner->client->ewebHealth = EWEB_HEALTH;
	}

	//resume health of last deployment
	ent->maxHealth = EWEB_HEALTH;
	ent->health = spawner->client->ewebHealth;
	G_ScaleNetHealth(ent);

	ent->die = EWebDie;
	ent->pain = EWebPain;

	ent->think = EWebThink;
	ent->nextthink = level.time;

	//set up the g2 model info
	ent->s.modelGhoul2 = 1;
	ent->s.g2radius = 128;
	ent->s.modelIndex = G_model_index((char*)modelName);

	trap->G2API_InitGhoul2Model(&ent->ghoul2, modelName, 0, 0, 0, 0, 0);

	if (!ent->ghoul2)
	{
		//should not happen, but just to be safe.
		G_FreeEntity(ent);
		return NULL;
	}

	//initialize bone angles
	EWeb_SetBoneAngles(ent, "cannon_Yrot", vec3_origin);
	EWeb_SetBoneAngles(ent, "cannon_Xrot", vec3_origin);

	ent->genericValue10 = trap->G2API_AddBolt(ent->ghoul2, 0, "*cannonflash"); //muzzle bolt
	ent->genericValue9 = trap->G2API_AddBolt(ent->ghoul2, 0, "cannon_Yrot");
	//for placing the owner relative to rotation

	//set the constraints for this guy as an emplaced weapon, and his constraint angles
	ent->s.origin2[0] = 360.0f; //360 degrees in either direction

	VectorCopy(fAng, ent->s.angles); //consider "angle 0" for constraint

	//angle of y rot bone
	ent->angle = 0.0f;

	ent->r.ownerNum = spawner->s.number;
	trap->LinkEntity((sharedEntity_t*)ent);

	//store off the owner's current weapons, we will be forcing him to use the "emplaced" weapon
	ent->genericValue11 = spawner->client->ps.stats[STAT_WEAPONS];
	ent->genericValue12 = spawner->client->ps.stats[STAT_WEAPONS2];

	//start the "unfolding" anim
	EWeb_SetBoneAnim(ent, 4, 20);
	//don't allow use until the anim is done playing (rough time estimate)
	ent->genericValue8 = level.time + 500;

	VectorCopy(mins, ent->r.mins);
	VectorCopy(maxs, ent->r.maxs);

	return ent;
}

#define EWEB_USE_DEBOUNCE		1000
//use the e-web
void ItemUse_UseEWeb(gentity_t* ent)
{
	if (ent->client->ewebTime > level.time)
	{
		//can't use again yet
		return;
	}

	if (ent->client->ps.weaponTime > 0 ||
		ent->client->ps.forceHandExtend != HANDEXTEND_NONE)
	{
		//busy doing something else
		return;
	}

	if (ent->client->ps.emplacedIndex && !ent->client->ewebIndex)
	{
		//using an emplaced gun already that isn't our own e-web
		return;
	}

	if (ent->client->ewebIndex)
	{
		//put it away
		EWebDisattach(ent, &g_entities[ent->client->ewebIndex]);
	}
	else
	{
		//create it
		const gentity_t* eweb = EWeb_Create(ent);

		if (eweb)
		{
			//if it's null the thing couldn't spawn (probably no room)
			ent->client->ewebIndex = eweb->s.number;
			ent->client->ps.emplacedIndex = eweb->s.number;
		}
	}

	ent->client->ewebTime = level.time + EWEB_USE_DEBOUNCE;
}

//===============================================
// emplaced_eweb: the SP maps' standing E-Web (2026-11-30, t1_fatal)
//===============================================
// It was spawned as an MP emplaced gun with the E-Web model: dropped to the floor with the gun's box, so the model's
// origin (at the gun, the tripod hangs 24 below) went under the floor and the legs were lost, and it was driven as a
// chair, which this model's bones (cannon_Yrot / cannon_Xrot) don't have. Now it uses the portable E-Web's aiming,
// firing and user placement above, but stays where the map put it (SP's box, no physics) and is left standing when
// the user gets off. Use key on / off, as SP. Spawnflags (SP): 1 INACTIVE, 4 INVULNERABLE.
#define MAPEWEB_INACTIVE		1
#define MAPEWEB_INVULNERABLE	4

static qboolean EWebIsMapEWeb(const gentity_t* eweb)
{
	return eweb && eweb->classname && !Q_stricmp(eweb->classname, "emplaced_eweb") ? qtrue : qfalse;
}

// put the user back on his feet with his own weapons; the e-web stays
static void MapEWebRelease(gentity_t* eweb)
{
	if (eweb->r.ownerNum != ENTITYNUM_NONE)
	{
		gentity_t* owner = &g_entities[eweb->r.ownerNum];

		if (owner->inuse && owner->client && owner->client->ewebIndex == eweb->s.number)
		{
			owner->client->ewebIndex = 0;
			owner->client->ps.emplacedIndex = 0;
			owner->client->ps.emplacedTime = level.time + 1000;
			if (owner->health > 0)
			{
				owner->client->ps.stats[STAT_WEAPONS] = eweb->genericValue11;
				owner->client->ps.stats[STAT_WEAPONS2] = eweb->genericValue12;
			}
			else
			{
				BG_ClearWeapons(owner->client->ps.stats);
			}
			if (eweb->genericValue7 > WP_NONE && eweb->genericValue7 < WP_NUM_WEAPONS && owner->health > 0)
			{
				owner->client->ps.weapon = eweb->genericValue7;
			}
			G_Sound(eweb, CHAN_AUTO, G_SoundIndex("sound/weapons/eweb/eweb_dismount.mp3"));
		}
	}
	eweb->r.ownerNum = ENTITYNUM_NONE;
	eweb->s.owner = ENTITYNUM_NONE;
	eweb->genericValue3 = 0;
	EWeb_SetBoneAnim(eweb, 0, 1);
}

static void MapEWebThink(gentity_t* self)
{
	self->nextthink = level.time;

	if (self->r.ownerNum == ENTITYNUM_NONE)
	{
		return;
	}

	gentity_t* owner = &g_entities[self->r.ownerNum];

	if (!owner->inuse || !owner->client || owner->health < 1 || self->health < 1
		|| owner->client->ewebIndex != self->s.number || owner->client->ps.emplacedIndex != self->s.number
		|| owner->s.number < MAX_CLIENTS && owner->client->pers.connected != CON_CONNECTED)
	{
		MapEWebRelease(self);
		return;
	}

	// use key again: get off (the press that got him on has to be let go first)
	if (!(owner->client->pers.cmd.buttons & BUTTON_USE))
	{
		self->genericValue1 = 0;
	}
	else if (!self->genericValue1)
	{
		MapEWebRelease(self);
		return;
	}

	float yaw = 0.0f;

	if (BG_EmplacedView(owner->client->ps.viewangles, self->s.angles, &yaw, self->s.origin2[0]))
	{
		owner->client->ps.viewangles[YAW] = yaw;
	}
	owner->client->ps.weapon = WP_EMPLACED_GUN;
	BG_SetOnlyWeapon(owner->client->ps.stats, WP_EMPLACED_GUN);

	EWebUpdateBoneAngles(owner, self);
	if (self->r.ownerNum == ENTITYNUM_NONE)
	{
		return; // no room to stand behind it: let go in the position function
	}

	if (owner->client->pers.cmd.buttons & BUTTON_ATTACK)
	{
		if (self->genericValue5 < level.time)
		{
			EWebFire(owner, self);
			EWeb_SetBoneAnim(self, 2, 4);
			self->genericValue3 = 1;
			self->genericValue5 = level.time + 100;
		}
	}
	else if (self->genericValue5 < level.time && self->genericValue3)
	{
		EWeb_SetBoneAnim(self, 0, 1);
		self->genericValue3 = 0;
	}
}

static void MapEWebUse(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	vec3_t v = { 0 };

	if (!activator || !activator->client || activator->health < 1 || self->health < 1
		|| self->flags & FL_INACTIVE || self->r.ownerNum != ENTITYNUM_NONE
		|| activator->client->ps.emplacedIndex || activator->client->ewebIndex
		|| activator->client->ps.emplacedTime > level.time
		|| activator->client->ps.m_iVehicleNum || activator->client->ps.isJediMaster)
	{
		return;
	}

	VectorSubtract(self->r.currentOrigin, activator->client->ps.origin, v);
	v[2] = 0.0f;
	if (VectorLength(v) > 80.0f)
	{
		return;
	}

	G_ActivateBehavior(self, BSET_USE);

	self->genericValue11 = activator->client->ps.stats[STAT_WEAPONS];
	self->genericValue12 = activator->client->ps.stats[STAT_WEAPONS2];
	self->genericValue7 = activator->client->ps.weapon;
	self->genericValue1 = 1; // the use key is still down
	self->r.ownerNum = activator->s.number;
	self->s.owner = activator->s.number;
	activator->client->ewebIndex = self->s.number;
	activator->client->ps.emplacedIndex = self->s.number;
	activator->client->ps.weapon = WP_EMPLACED_GUN;
	activator->client->ps.weaponstate = WEAPON_READY;
	BG_SetOnlyWeapon(activator->client->ps.stats, WP_EMPLACED_GUN);

	// aim from where the gun points now
	self->angle = 0.0f;
	G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/weapons/eweb/eweb_mount.mp3"));
}

static void MapEWebDie(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod)
{
	vec3_t fx_dir = { 0 };

	MapEWebRelease(self);
	VectorSet(fx_dir, 0.0f, 0.0f, 1.0f);
	G_PlayEffect(EFFECT_EXPLOSION_DETPACK, self->r.currentOrigin, fx_dir);
	if (self->splashDamage > 0 && self->splashRadius > 0)
	{
		g_radius_damage(self->r.currentOrigin, self, self->splashDamage, self->splashRadius, self, self, MOD_SUICIDE);
	}
	self->takedamage = qfalse;
	self->s.health = 0;
	G_ActivateBehavior(self, BSET_DEATH);
}

static void MapEWebPain(gentity_t* self, gentity_t* attacker, int damage)
{
	self->s.health = self->health;
	G_ActivateBehavior(self, BSET_PAIN);
}

void G_SpawnMapEWeb(gentity_t* ent)
{
	const char* modelName = "models/map_objects/hoth/eweb_model.glm";

	EWebPrecache();
	G_SoundIndex("sound/weapons/eweb/eweb_mount.mp3");
	G_SoundIndex("sound/weapons/eweb/eweb_dismount.mp3");

	// SP's box: the origin is at the gun, the tripod hangs below it (not dropped to the floor)
	VectorSet(ent->r.mins, -12, -12, -24);
	VectorSet(ent->r.maxs, 12, 12, 24);
	ent->r.contents = CONTENTS_SOLID;
	ent->clipmask = MASK_PLAYERSOLID;

	G_SpawnInt("health", "250", &ent->health);
	if (ent->health <= 0)
	{
		ent->health = 250;
	}
	ent->maxHealth = ent->health;
	G_ScaleNetHealth(ent);
	ent->takedamage = ent->spawnflags & MAPEWEB_INVULNERABLE ? qfalse : qtrue;
	G_SpawnInt("splashDamage", "40", &ent->splashDamage);
	G_SpawnInt("splashRadius", "100", &ent->splashRadius);
	if (ent->spawnflags & MAPEWEB_INACTIVE)
	{
		ent->flags |= FL_INACTIVE; // until a target_activate
	}

	ent->die = MapEWebDie;
	ent->pain = MapEWebPain;
	ent->use = MapEWebUse;
	ent->think = MapEWebThink;
	ent->nextthink = level.time + FRAMETIME;
	ent->r.svFlags |= SVF_PLAYER_USABLE;
	ent->r.ownerNum = ENTITYNUM_NONE;
	ent->s.owner = ENTITYNUM_NONE;

	// like the portable one: WP_NONE tells the cgame it is an e-web, not an emplaced gun
	ent->s.weapon = WP_NONE;
	ent->s.modelGhoul2 = 1;
	ent->s.g2radius = 128;
	ent->s.modelIndex = G_model_index((char*)modelName);
	trap->G2API_InitGhoul2Model(&ent->ghoul2, modelName, 0, 0, 0, 0, 0);
	if (ent->ghoul2)
	{
		EWeb_SetBoneAngles(ent, "cannon_Yrot", vec3_origin);
		EWeb_SetBoneAngles(ent, "cannon_Xrot", vec3_origin);
		ent->genericValue10 = trap->G2API_AddBolt(ent->ghoul2, 0, "*cannonflash"); // muzzle
		ent->genericValue9 = trap->G2API_AddBolt(ent->ghoul2, 0, "cannon_Yrot"); // to place the user
	}
	else
	{
		Com_Printf(S_COLOR_YELLOW "emplaced_eweb: can't load %s\n", modelName);
		ent->genericValue10 = -1;
		ent->genericValue9 = 0;
		ent->use = NULL;
	}

	ent->s.origin2[0] = 360.0f; // no turning limit
	ent->angle = 0.0f;

	G_SetOrigin(ent, ent->s.origin);
	VectorCopy(ent->s.angles, ent->s.apos.trBase);
	VectorCopy(ent->s.angles, ent->r.currentAngles);

	trap->LinkEntity((sharedEntity_t*)ent);
}

//===============================================
//End E-Web
//===============================================

static int Pickup_Powerup(const gentity_t* ent, const gentity_t* other)
{
	int quantity = 0;

	if (!other->client->ps.powerups[ent->item->giTag])
	{
		// round timing to seconds to make multiple powerup timers
		// count in sync
		other->client->ps.powerups[ent->item->giTag] =
			level.time - level.time % 1000;

		G_LogWeaponPowerup(other->s.number, ent->item->giTag);
	}

	if (ent->count)
	{
		quantity = ent->count;
	}
	else
	{
		quantity = ent->item->quantity;
	}

	other->client->ps.powerups[ent->item->giTag] += quantity * 1000;

	if (ent->item->giTag == PW_YSALAMIRI)
	{
		other->client->ps.powerups[PW_FORCE_ENLIGHTENED_LIGHT] = 0;
		other->client->ps.powerups[PW_FORCE_ENLIGHTENED_DARK] = 0;
		other->client->ps.powerups[PW_FORCE_BOON] = 0;
	}

	// give any nearby players a "denied" anti-reward
	for (int i = 0; i < level.maxclients; i++)
	{
		vec3_t delta = { 0 };
		vec3_t forward = { 0 };
		trace_t tr = { 0 };

		gclient_t* client = &level.clients[i];
		if (client == other->client)
		{
			continue;
		}
		if (client->pers.connected == CON_DISCONNECTED)
		{
			continue;
		}
		if (client->ps.stats[STAT_HEALTH] <= 0)
		{
			continue;
		}

		// if same team in team game, no sound
		// cannot use OnSameTeam as it expects to g_entities, not clients
		if (level.gametype >= GT_TEAM && other->client->sess.sessionTeam == client->sess.sessionTeam)
		{
			continue;
		}

		// if too far away, no sound
		VectorSubtract(ent->s.pos.trBase, client->ps.origin, delta);
		const float len = VectorNormalize(delta);
		if (len > 192)
		{
			continue;
		}

		// if not facing, no sound
		AngleVectors(client->ps.viewangles, forward, NULL, NULL);
		if (DotProduct(delta, forward) < 0.4)
		{
			continue;
		}

		// if not line of sight, no sound
		trap->Trace(&tr, client->ps.origin, NULL, NULL, ent->s.pos.trBase, ENTITYNUM_NONE, CONTENTS_SOLID, qfalse, 0,
			0);
		if (tr.fraction != 1.0)
		{
			continue;
		}

		// anti-reward
		client->ps.persistant[PERS_PLAYEREVENTS] ^= PLAYEREVENT_DENIEDREWARD;
	}
	return RESPAWN_POWERUP;
}

//======================================================================

static int Pickup_Holdable(const gentity_t* ent, const gentity_t* other)
{
	other->client->ps.stats[STAT_HOLDABLE_ITEM] = ent->item - bg_itemlist;

	other->client->ps.stats[STAT_HOLDABLE_ITEMS] |= 1 << ent->item->giTag;

	G_LogWeaponItem(other->s.number, ent->item->giTag);

	return adjustRespawnTime(RESPAWN_HOLDABLE, ent->item->giType, ent->item->giTag);
}

//======================================================================

void Add_Ammo3(const gentity_t* ent, const int weapon, const int count, int* stop, qboolean* gaveSome)
{
	// weapon is actually ammotype
	if (ent->client->ps.eFlags & EF_DOUBLE_AMMO)
	{
		if (ent->client->ps.ammo[weapon] < ammoData[weapon].max * 2)
		{
			*gaveSome = qtrue;
			ent->client->ps.ammo[weapon] += count;
			if (ent->client->ps.ammo[weapon] >= ammoData[weapon].max * 2)
			{
				ent->client->ps.ammo[weapon] = ammoData[weapon].max * 2;
			}
			else
			{
				*stop = 0;
			}
		}
	}
	else
	{
		if (ent->client->ps.ammo[weapon] < ammoData[weapon].max)
		{
			*gaveSome = qtrue;
			ent->client->ps.ammo[weapon] += count;
			if (ent->client->ps.ammo[weapon] >= ammoData[weapon].max)
			{
				ent->client->ps.ammo[weapon] = ammoData[weapon].max;
			}
			else
			{
				*stop = 0;
			}
		}
	}
#endif
}

//-------------------------------------------------------
void Add_Ammo(const gentity_t* ent, const int weapon, const int count)
{
#ifdef SP_GAME
	Add_Ammo2(ent, weaponData[weapon].ammoIndex, count);
#else
	if (ent->client->ps.eFlags & EF_DOUBLE_AMMO)
	{
		if (ent->client->ps.ammo[weapon] < ammoData[weapon].max * 2)
		{
			ent->client->ps.ammo[weapon] += count;
			if (ent->client->ps.ammo[weapon] >= ammoData[weapon].max * 2)
			{
				ent->client->ps.ammo[weapon] = ammoData[weapon].max * 2;
			}
		}
	}
	else
	{
		if (ent->client->ps.ammo[weapon] < ammoData[weapon].max)
		{
			ent->client->ps.ammo[weapon] += count;
			if (ent->client->ps.ammo[weapon] >= ammoData[weapon].max)
			{
				ent->client->ps.ammo[weapon] = ammoData[weapon].max;
			}
		}
	}
#endif
}

//-------------------------------------------------------
static int Pickup_Ammo(const gentity_t* ent, const gentity_t* other)
{
	int quantity = 0;

#ifndef SP_GAME
	if (ent->item->giTag == AMMO_FORCE)
	{
		// (2026-12-22) SP's force crystal: his Force is full again
		if (other->client->ps.fd.forcePower < other->client->ps.fd.forcePowerMax)
		{
			other->client->ps.fd.forcePower = other->client->ps.fd.forcePowerMax;
		}
		return adjustRespawnTime(RESPAWN_AMMO, ent->item->giType, ent->item->giTag);
	}
#endif

	if (ent->count)
	{
		quantity = ent->count;
	}
	else
	{
		quantity = ent->item->quantity;
	}

#ifdef SP_GAME
	Add_Ammo2(other, ent->item->giTag, quantity);

	return 30;
#else
	if (ent->item->giTag == -1)
	{
		//an ammo_all, give them a bit of everything
		if (level.gametype == GT_SIEGE)
			// complaints that siege tech's not giving enough ammo.  Does anything else use ammo all?
		{
			Add_Ammo(other, AMMO_BLASTER, 100);
			Add_Ammo(other, AMMO_POWERCELL, 100);
			Add_Ammo(other, AMMO_METAL_BOLTS, 100);
			Add_Ammo(other, AMMO_ROCKETS, 5);
			if (BG_HasWeapon(other->client->ps.stats, WP_DET_PACK))
			{
				Add_Ammo(other, AMMO_DETPACK, 2);
			}
			if (BG_HasWeapon(other->client->ps.stats, WP_THERMAL))
			{
				Add_Ammo(other, AMMO_THERMAL, 2);
			}
			if (BG_HasWeapon(other->client->ps.stats, WP_TRIP_MINE))
			{
				Add_Ammo(other, AMMO_TRIPMINE, 2);
			}
		}
		else
		{
			Add_Ammo(other, AMMO_BLASTER, 50);
			Add_Ammo(other, AMMO_POWERCELL, 50);
			Add_Ammo(other, AMMO_METAL_BOLTS, 50);
			Add_Ammo(other, AMMO_ROCKETS, 2);
		}
	}
	else
	{
		Add_Ammo(other, ent->item->giTag, quantity);
	}

	return adjustRespawnTime(RESPAWN_AMMO, ent->item->giType, ent->item->giTag);
#endif
}

//======================================================================
void Add_Batteries(gentity_t* ent, int* count)
{
	if (ent->client && ent->client->ps.batteryCharge < MAX_BATTERIES && *count)
	{
		if (*count + ent->client->ps.batteryCharge > MAX_BATTERIES)
		{
			// steal what we need, then leave the rest for later
			*count -= MAX_BATTERIES - ent->client->ps.batteryCharge;
			ent->client->ps.batteryCharge = MAX_BATTERIES;
		}
		else
		{
			// just drain all of the batteries
			ent->client->ps.batteryCharge += *count;
			*count = 0;
		}

		G_AddEvent(ent, EV_BATTERIES_CHARGED, 0);
	}
}

//-------------------------------------------------------
static int Pickup_Battery(const gentity_t* ent, gentity_t* other)
{
	int quantity = 0;

	if (ent->count)
	{
		quantity = ent->count;
	}
	else
	{
		quantity = ent->item->quantity;
	}

	// There may be some left over in quantity if the player is close to full, but with pickup items, this amount will just be lost
	Add_Batteries(other, &quantity);

	return 30;
}

#ifdef SP_GAME
//======================================================================

static void G_CopySaberItemValues(const gentity_t* pickUpSaber, gentity_t* oldSaber)
{
	if (oldSaber && pickUpSaber)
	{
		oldSaber->spawnflags = pickUpSaber->spawnflags;
		oldSaber->random = pickUpSaber->random;
		oldSaber->flags = pickUpSaber->flags;
	}
}

gentity_t* G_DropSaberItem(const char* saberType, const saber_colors_t saberColor, vec3_t saberPos, vec3_t saberVel,
	vec3_t saberAngles, const gentity_t* copySaber)
{
	//turn it into a pick-uppable item!
	gentity_t* newItem = nullptr;
	if (saberType
		&& saberType[0])
	{
		//have a valid string to use for saberType
		newItem = G_Spawn();
		if (newItem)
		{
			newItem->classname = G_NewString("weapon_saber");
			VectorCopy(saberPos, newItem->s.origin);
			G_SetOrigin(newItem, newItem->s.origin);
			VectorCopy(saberAngles, newItem->s.angles);
			G_SetAngles(newItem, newItem->s.angles);
			newItem->spawnflags = 128; /*ITMSF_USEPICKUP*/
			newItem->spawnflags |= 64; /*ITMSF_NOGLOW*/
			newItem->NPC_type = G_NewString(saberType); //saberType
			//FIXME: transfer per-blade color somehow?
			if (saberColor >= SABER_RGB)
			{
				char rgb_color[8] = {};
				Com_sprintf(rgb_color, 8, "x%02x%02x%02x", saberColor & 0xff, saberColor >> 8 & 0xff,
					saberColor >> 16 & 0xff);
				// Copy it: the entity keeps this string after this function returns.
				newItem->NPC_targetname = G_NewString(rgb_color);
			}
			else if (saberColor >= 0 && saberColor < SABER_RGB)
			{
				newItem->NPC_targetname = const_cast<char*>(saberColorStringForColor[saberColor]);
			}
			else
			{
				newItem->NPC_targetname = nullptr;
			}
			newItem->count = 1;
			newItem->flags = FL_DROPPED_ITEM;
			G_SpawnItem(newItem, FindItemForWeapon(WP_SABER));
			newItem->s.pos.trType = TR_GRAVITY;
			newItem->s.pos.trTime = level.time;
			VectorCopy(saberVel, newItem->s.pos.trDelta);
			//newItem->s.eFlags |= EF_BOUNCE_HALF;
			//copy some values from another saber, if provided:
			G_CopySaberItemValues(copySaber, newItem);
			//don't *think* about calling FinishSpawningItem, just do it!
			newItem->e_ThinkFunc = thinkF_NULL;
			newItem->nextthink = -1;
			FinishSpawningItem(newItem);
			newItem->delay = level.time + 500; //so you can't pick it back up right away
		}
	}
	return newItem;
}

extern void G_SetSabersFromCVars(gentity_t* ent);

static qboolean Pickup_Saber(gentity_t* self, qboolean hadSaber, gentity_t* pickUpSaber)
{
	//NOTE: loopAnim = saberSolo, alt_fire = saberLeftHand, NPC_type = saberType, NPC_targetname = saberColor
	qboolean foundIt = qfalse;

	if (!pickUpSaber || !self || !self->client)
	{
		return qfalse;
	}

	//G_RemoveWeaponModels( ent );//???
	if (Q_stricmp("player", pickUpSaber->NPC_type) == 0)
	{
		//"player" means use cvar info
		G_SetSabersFromCVars(self);
		foundIt = qtrue;
	}
	else
	{
		saberInfo_t newSaber = { nullptr };
		qboolean swapSabers = qfalse;

		if (self->client->ps.weapon == WP_SABER
			&& self->client->ps.weaponTime > 0)
		{
			//can't pick up a new saber while the old one is busy (also helps to work as a debouncer so you don't swap out sabers rapidly when touching more than one at a time)
			return qfalse;
		}

		if (pickUpSaber->count == 1
			&& g_saberPickuppableDroppedSabers->integer)
		{
			swapSabers = qtrue;
		}

		if (WP_SaberParseParms(pickUpSaber->NPC_type, &newSaber))
		{
			//successfully found a saber .sab entry to use
			int saberNum = 0;
			qboolean removeLeftSaber = qfalse;
			if (pickUpSaber->alt_fire)
			{
				//always go in the left hand
				if (!hadSaber)
				{
					//can't have a saber only in your left hand!
					return qfalse;
				}
				saberNum = 1;
				//just in case...
				removeLeftSaber = qtrue;
			}
			else if (!hadSaber)
			{
				//don't have a saber at all yet, put it in our right hand
				saberNum = 0;
				//just in case...
				removeLeftSaber = qtrue;
			}
			else if (pickUpSaber->loopAnim //only supposed to use this one saber when grab this pickup
				|| newSaber.saberFlags & SFL_TWO_HANDED //new saber is two-handed
				|| hadSaber && self->client->ps.saber[0].saberFlags & SFL_TWO_HANDED) //old saber is two-handed
			{
				//replace the old right-hand saber and remove the left hand one
				saberNum = 0;
				removeLeftSaber = qtrue;
			}
			else
			{
				//have, at least, a saber in our right hand and the new one could go in either left or right hand
				if (self->client->ps.dualSabers)
				{
					//I already have 2 sabers
					vec3_t dir2Saber = {}, rightDir = {};
					//to determine which one to replace, see which side of me it's on
					VectorSubtract(pickUpSaber->currentOrigin, self->currentOrigin, dir2Saber);
					dir2Saber[2] = 0;
					AngleVectors(self->currentAngles, nullptr, rightDir, nullptr);
					rightDir[2] = 0;
					if (DotProduct(rightDir, dir2Saber) > 0)
					{
						saberNum = 0;
					}
					else
					{
						saberNum = 1;
						//just in case...
						removeLeftSaber = qtrue;
					}
				}
				else
				{
					//just add it as a second saber
					saberNum = 1;
					//just in case...
					removeLeftSaber = qtrue;
				}
			}
			if (saberNum == 0)
			{
				//want to reach out with right hand
				if (self->client->ps.torsoAnim == BOTH_BUTTON_HOLD)
				{
					//but only if already playing the pickup with left hand anim...
					switch (self->client->ps.saberAnimLevel)
					{
					case SS_FAST:
					case SS_TAVION:
					case SS_MEDIUM:
					case SS_STRONG:
					case SS_DESANN:
					case SS_DUAL:
						NPC_SetAnim(self, SETANIM_TORSO, BOTH_SABERPULL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						break;
					case SS_BLASTER: // SS_BLASTER (2026-10-14)
						NPC_SetAnim(self, SETANIM_TORSO, BOTH_SABERPULL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						break;
					case SS_STAFF:
						NPC_SetAnim(self, SETANIM_TORSO, BOTH_SABERPULL_ALT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						break;
					default:;
					}
				}
				if (swapSabers)
				{
					//drop first one where the one we're picking up is
					G_DropSaberItem(self->client->ps.saber[saberNum].name,
						self->client->ps.saber[saberNum].blade[0].color, pickUpSaber->currentOrigin,
						vec3_origin, pickUpSaber->currentAngles, pickUpSaber);
					if (removeLeftSaber)
					{
						//drop other one at my origin
						G_DropSaberItem(self->client->ps.saber[1].name, self->client->ps.saber[1].blade[0].color,
							self->currentOrigin, vec3_origin, self->currentAngles, pickUpSaber);
					}
				}
			}
			else
			{
				if (swapSabers)
				{
					G_DropSaberItem(self->client->ps.saber[saberNum].name,
						self->client->ps.saber[saberNum].blade[0].color, pickUpSaber->currentOrigin,
						vec3_origin, pickUpSaber->currentAngles, pickUpSaber);
				}
			}
			if (removeLeftSaber)
			{
				WP_RemoveSaber(self, 1);
			}
			WP_SetSaber(self, saberNum, pickUpSaber->NPC_type);
			wp_saber_init_blade_data(self);
			if (self->client->ps.saber[saberNum].stylesLearned)
			{
				self->client->ps.saberStylesKnown |= self->client->ps.saber[saberNum].stylesLearned;
			}
			if (self->client->ps.saber[saberNum].singleBladeStyle)
			{
				self->client->ps.saberStylesKnown |= self->client->ps.saber[saberNum].singleBladeStyle;
			}
			if (pickUpSaber->NPC_targetname != nullptr)
			{
				//NPC_targetname = saberColor
				saber_colors_t saber_color = TranslateSaberColor(pickUpSaber->NPC_targetname);
				for (auto& bladeNum : self->client->ps.saber[saberNum].blade)
				{
					bladeNum.color = saber_color;
				}
			}
			if (self->client->ps.torsoAnim == BOTH_BUTTON_HOLD
				|| (self->client->ps.torsoAnim == BOTH_SABERPULL || self->client->ps.torsoAnim == BOTH_SABERPULL_MAUL || self->client->ps.torsoAnim == BOTH_SABERPULL_VADER || self->client->ps.torsoAnim == BOTH_SABERPULL_YODA)
				|| self->client->ps.torsoAnim == BOTH_SABERPULL_ALT)
			{
				//don't let them attack right away, force them to finish the anim
				self->client->ps.weaponTime = self->client->ps.torsoAnimTimer;
			}
			foundIt = qtrue;
		}
		WP_SaberFreeStrings(newSaber);
	}
	return foundIt;
}

extern void CG_ChangeWeapon(int num);
#endif

//======================================================================

extern void G_Shop_PickupWeapon(gentity_t* player, const gentity_t* item);

#ifdef SP_GAME
static int Pickup_Weapon(gentity_t* ent, gentity_t* other)
{
	int quantity = 0;
	qboolean hadWeapon = qfalse;

	// dropped items are always picked up
	if (ent->flags & FL_DROPPED_ITEM)
	{
		quantity = ent->count;
	}
	else
	{
		//wasn't dropped
		quantity = ent->item->quantity ? ent->item->quantity : 50;
	}

	// add the weapon
	if (BG_HasWeapon(&other->client->ps, ent->item->giTag))
	{
		hadWeapon = qtrue;
	}
	BG_GiveWeapon(&other->client->ps, ent->item->giTag);
	G_Shop_PickupWeapon(other, ent); // the shop (2026-10-31): a dropped gun's look is the player's now

	if (ent->item->giTag == WP_SABER && (!hadWeapon || ent->NPC_type != nullptr))
	{
		//didn't have a saber or it is specifying a certain kind of saber to use
		if (!Pickup_Saber(other, hadWeapon, ent))
		{
			return 0;
		}
	}

	if (other->s.number)
	{
		//NPC
		if (other->s.weapon == WP_NONE
			|| ent->item->giTag == WP_SABER)
		{
			//NPC with no weapon picked up a weapon, change to this weapon
			//FIXME: clear/set the alt-fire flag based on the picked up weapon and my class?
			other->client->ps.weapon = ent->item->giTag;
			other->client->ps.weaponstate = WEAPON_RAISING;
			ChangeWeapon(other, ent->item->giTag);
			if (ent->item->giTag == WP_SABER)
			{
				other->client->ps.SaberActivate();
				WP_SaberAddG2SaberModels(other);
				G_RemoveHolsterModels(ent);
			}
			else
			{
				G_CreateG2AttachedWeaponModel(other, weaponData[ent->item->giTag].weaponMdl, other->handRBolt, 0);
				//holster sabers
				wp_saber_add_holstered_g2_saber_models(ent);
			}
		}
	}
	if (ent->item->giTag == WP_SABER)
	{
		//picked up a saber
		if (other->s.weapon != WP_SABER)
		{
			//player picking up saber
			other->client->ps.weapon = WP_SABER;
			other->client->ps.weaponstate = WEAPON_RAISING;
			if (other->s.number < MAX_CLIENTS)
			{
				//make sure the cgame-side knows this
				CG_ChangeWeapon(WP_SABER);
			}
			else
			{
				//make sure the cgame-side knows this
				ChangeWeapon(other, WP_SABER);
			}
		}
		if (!other->client->ps.SaberActive())
		{
			//turn it/them on!
			other->client->ps.SaberActivate();
		}
	}

	if (quantity)
	{
		// Give ammo
		Add_Ammo(other, ent->item->giTag, quantity);
	}
	return 5;
}

//======================================================================

int ITM_AddHealth(gentity_t* ent, const int count)
{
	ent->health += count;

	if (ent->health > ent->client->ps.stats[STAT_MAX_HEALTH]) // Past max health
	{
		ent->health = ent->client->ps.stats[STAT_MAX_HEALTH];

		return qfalse;
	}

	return qtrue;
}
#else
extern qboolean G_MissionStoryGear(void);

static int Pickup_Weapon(const gentity_t* ent, gentity_t* other)
{
	int quantity = 0;
	// the ammo slot of the weapon (the respawn rule below used the weapon number as the ammo slot)
	int hadWeapon = (unsigned)ent->item->giTag < WP_NUM_WEAPONS ? weaponData[ent->item->giTag].ammoIndex : AMMO_NONE;
	if ((unsigned)hadWeapon >= AMMO_MAX)
	{
		hadWeapon = AMMO_NONE;
	}

	if (ent->count < 0)
	{
		quantity = 0; // None for you, sir!
	}
	else
	{
		if (ent->count)
		{
			quantity = ent->count;
		}
		else
		{
			quantity = ent->item->quantity;
		}

		// dropped items and teamplay weapons always have full ammo
		if (!(ent->flags & FL_DROPPED_ITEM) && level.gametype != GT_TEAM)
		{
			// respawning rules

			// New method:  If the player has less than half the minimum, give them the minimum, else add 1/2 the min.

			// drop the quantity if the already have over the minimum
			if (other->client->ps.ammo[hadWeapon] < quantity * 0.5)
			{
				quantity = quantity - other->client->ps.ammo[hadWeapon];
			}
			else
			{
				quantity = quantity * 0.5; // only add half the value.
			}
		}
	}

	// add the weapon
	BG_GiveWeapon(other->client->ps.stats, ent->item->giTag);

	G_AddEvent(other, EV_WEAPINVCHANGE, other->client->ps.stats[STAT_WEAPONS]);
	G_Shop_PickupWeapon(other, ent); // the shop (2026-10-31): a dropped gun's look is the player's now

	//Add_Ammo( other, ent->item->giTag, quantity );
	Add_Ammo(other, hadWeapon, quantity);

	G_LogWeaponPickup(other->s.number, ent->item->giTag);

	// Missions, the story's gear (Jace 2026-12-17): a saber picked up is every player's - SP's story was made for one
	// (t2_dpred: he wakes without it and finds it again), the others would go on without theirs. Who is dead has it
	// when he comes back (G_MissionStoryGearSave keeps his gear), who comes later gets a mate's
	if (ent->item->giTag == WP_SABER && level.gametype == GT_SINGLE_PLAYER && other->s.number < MAX_CLIENTS)
	{
		if (G_MissionStoryGear())
		{
			for (int i = 0; i < level.maxclients; i++)
			{
				gentity_t* mate = &g_entities[i];
				if (mate == other || !mate->inuse || !mate->client || mate->client->pers.connected != CON_CONNECTED
					|| mate->client->sess.sessionTeam == TEAM_SPECTATOR || BG_HasWeapon(mate->client->ps.stats, WP_SABER))
				{
					continue;
				}
				BG_GiveWeapon(mate->client->ps.stats, WP_SABER);
				G_AddEvent(mate, EV_WEAPINVCHANGE, mate->client->ps.stats[STAT_WEAPONS]);
			}
		}
	}

	// team deathmatch has slow weapon respawns
	if (level.gametype == GT_TEAM)
	{
		return adjustRespawnTime(RESPAWN_TEAM_WEAPON, ent->item->giType, ent->item->giTag);
	}

	return adjustRespawnTime(g_weaponRespawn.integer, ent->item->giType, ent->item->giTag);
}
#endif

//======================================================================

static int Pickup_Health(const gentity_t* ent, gentity_t* other)
{
#ifdef SP_GAME
	int quantity = 0;

	const int max = other->client->ps.stats[STAT_MAX_HEALTH];
#else
	int max = 0;
	int quantity = 0;

	// small and mega healths will go over the max
	if (ent->item->quantity != 5 && ent->item->quantity != 100)
	{
		max = other->client->ps.stats[STAT_MAX_HEALTH];
	}
	else
	{
		max = other->client->ps.stats[STAT_MAX_HEALTH] * 2;
	}
#endif

	if (ent->count)
	{
		quantity = ent->count;
	}
	else
	{
		quantity = ent->item->quantity;
	}

	other->health += quantity;

	if (other->health > max)
	{
		other->health = max;
	}

#ifdef SP_GAME
	if (ent->item->giTag == 100)
	{
		// mega health respawns slow
		return 120;
	}

	return 30;
}

//======================================================================

int ITM_AddArmor(const gentity_t* ent, const int count)
{
	ent->client->ps.stats[STAT_ARMOR] += count;

	if (ent->client->ps.stats[STAT_ARMOR] > ent->client->ps.stats[STAT_MAX_HEALTH])
	{
		ent->client->ps.stats[STAT_ARMOR] = ent->client->ps.stats[STAT_MAX_HEALTH];
		return qfalse;
	}

	return qtrue;
}
#else
	other->client->ps.stats[STAT_HEALTH] = other->health;

	if (ent->item->quantity == 100)
	{
		// mega health respawns slow
		return RESPAWN_MEGAHEALTH;
	}

	return adjustRespawnTime(RESPAWN_HEALTH, ent->item->giType, ent->item->giTag);
}
#endif

//======================================================================

static int Pickup_Armor(const gentity_t* ent, const gentity_t* other)
{
	// make sure that the shield effect is on
	other->client->ps.powerups[PW_BATTLESUIT] = Q3_INFINITE;

	other->client->ps.stats[STAT_ARMOR] += ent->item->quantity;
#ifdef SP_GAME
	if (other->client->ps.stats[STAT_ARMOR] > other->client->ps.stats[STAT_MAX_HEALTH])
	{
		other->client->ps.stats[STAT_ARMOR] = other->client->ps.stats[STAT_MAX_HEALTH];
	}

	return 30;
}

//======================================================================

static int Pickup_Holocron(const gentity_t* ent, const gentity_t* other)
{
	const int forcePower = ent->item->giTag;
	const int forceLevel = ent->count;
	// check if out of range
	if (forceLevel < 0 || forceLevel >= NUM_FORCE_POWER_LEVELS)
	{
		gi.Printf(" Pickup_Holocron : count %d not in valid range\n", forceLevel);
		return 1;
	}

	// don't pick up if already known AND your level is higher than pickup level
	if (other->client->ps.forcePowersKnown & 1 << forcePower)
	{
		//don't pickup if item is lower than current level
		if (other->client->ps.forcePowerLevel[forcePower] >= forceLevel)
		{
			return 1;
		}
	}

	other->client->ps.forcePowerLevel[forcePower] = forceLevel;
	other->client->ps.forcePowersKnown |= 1 << forcePower;

	missionInfo_Updated = qtrue; // Activate flashing text
	gi.cvar_set("cg_updatedDataPadForcePower1", va("%d", forcePower + 1)); // The +1 is offset in the print routine.
	cg_updatedDataPadForcePower1.integer = forcePower + 1;
	gi.cvar_set("cg_updatedDataPadForcePower2", "0"); // The +1 is offset in the print routine.
	cg_updatedDataPadForcePower2.integer = 0;
	gi.cvar_set("cg_updatedDataPadForcePower3", "0"); // The +1 is offset in the print routine.
	cg_updatedDataPadForcePower3.integer = 0;

	return 1;
}

//======================================================================

/*
===============
RespawnItem
===============
*/
void RespawnItem(gentity_t* ent)
{}
#else
	if (other->client->ps.stats[STAT_ARMOR] > other->client->ps.stats[STAT_MAX_HEALTH] * ent->item->giTag)
	{
		other->client->ps.stats[STAT_ARMOR] = other->client->ps.stats[STAT_MAX_HEALTH] * ent->item->giTag;
	}

	return adjustRespawnTime(RESPAWN_ARMOR, ent->item->giType, ent->item->giTag);
}

//======================================================================

/*
===============
RespawnItem
===============
*/
void RespawnItem(gentity_t* ent)
{
	// Safety: ent must never be NULL
	if (!ent)
	{
#ifdef _DEBUG
		Com_Printf("RespawnItem WARNING: ent was NULL\n");
#endif
		return;
	}

	// ---------------------------------------------------------
	// TEAMED ITEM RESPAWN LOGIC
	// ---------------------------------------------------------
	if (ent->team)
	{
		// A teamed entity MUST have a valid teammaster
		if (!ent->teammaster)
		{
#ifdef _DEBUG
			Com_Printf("RespawnItem WARNING: entity with team '%s' has NULL teammaster\n", ent->team);
#endif
			return; // safest behaviour: do not continue with invalid team
		}

		gentity_t* master = ent->teammaster;

		// Count team members safely
		int count = 0;
		gentity_t* scan = master;

		while (scan)
		{
			count++;
			scan = scan->teamchain;
		}

		// Prevent divide-by-zero and invalid team setups
		if (count <= 0)
		{
#ifdef _DEBUG
			Com_Printf("RespawnItem WARNING: team '%s' has zero members\n", ent->team);
#endif
			return;
		}

		// Choose a random teammate
		const int choice = rand() % count;

		scan = master;
		for (int i = 0; i < choice; i++)
		{
			scan = scan->teamchain;
		}

		// Use the randomly selected teammate as the respawn target
		ent = scan;
	}

	// ---------------------------------------------------------
	// PUSHABLE ITEMS: RESET POSITION TO ORIGINAL ORIGIN
	// ---------------------------------------------------------
	if (g_pushitems.integer)
	{
		VectorCopy(ent->origOrigin, ent->s.origin);
		VectorCopy(ent->origOrigin, ent->s.pos.trBase);
		VectorCopy(ent->origOrigin, ent->s.apos.trBase);
		VectorCopy(ent->origOrigin, ent->r.currentOrigin);
	}

	// ---------------------------------------------------------
	// MAKE ITEM VISIBLE + SOLID AGAIN
	// ---------------------------------------------------------
	ent->r.contents = CONTENTS_TRIGGER;
	ent->s.eFlags &= ~(EF_NODRAW | EF_ITEMPLACEHOLDER);
	ent->r.svFlags &= ~SVF_NOCLIENT;

	trap->LinkEntity((sharedEntity_t*)ent);

	// ---------------------------------------------------------
	// POWERUP RESPAWN SOUND (GLOBAL OR LOCAL)
	// ---------------------------------------------------------
	if (ent->item->giType == IT_POWERUP)
	{
		gentity_t* te = NULL;

		// If ent->speed is non-zero, sound is local; otherwise global
		if (ent->speed)
		{
			te = G_TempEntity(ent->s.pos.trBase, EV_GENERAL_SOUND);
		}
		else
		{
			te = G_TempEntity(ent->s.pos.trBase, EV_GLOBAL_SOUND);
		}

		te->s.eventParm = G_SoundIndex("sound/items/respawn1");
		te->r.svFlags |= SVF_BROADCAST;
	}

	// ---------------------------------------------------------
	// NORMAL RESPAWN SOUND (LOCAL ONLY)
	// ---------------------------------------------------------
	G_AddEvent(ent, EV_ITEM_RESPAWN, 0);

	// ---------------------------------------------------------
	// CLEAR THINK FUNCTION
	// ---------------------------------------------------------
	ent->nextthink = 0;
}
#endif

qboolean CheckItemCanBePickedUpByNPC(const gentity_t* item, const gentity_t* pickerupper)
{
	if (!item->item)
	{
		return qfalse;
	}
#ifdef SP_GAME
	if (item->item->giType == IT_HOLDABLE && item->item->giTag == INV_SECURITY_KEY)
	{
		return qfalse;
	}
	if (item->flags & FL_DROPPED_ITEM
		&& item->activator != &g_entities[0]
		&& pickerupper->s.number
		&& pickerupper->s.weapon == WP_NONE
		&& pickerupper->enemy
		&& pickerupper->painDebounceTime < level.time
		&& pickerupper->NPC && pickerupper->NPC->surrenderTime < level.time //not surrendering
		&& !(pickerupper->NPC->scriptFlags & SCF_FORCED_MARCH)) // not being forced to march
	{
#else
	if (item->item->giType == IT_HOLDABLE)
	{
		return qfalse;
	}
	if (item->flags & FL_DROPPED_ITEM
		&& !(item->activator && item->activator->s.number < MAX_CLIENTS) // (not dropped by a player; SP: the player)
		&& pickerupper->s.number
		&& pickerupper->s.weapon == WP_NONE
		&& pickerupper->enemy
		&& pickerupper->painDebounceTime < level.time
		&& pickerupper->NPC && pickerupper->NPC->surrenderTime < level.time //not surrendering
		&& !(pickerupper->NPC->scriptFlags & SCF_FORCED_MARCH)) //not being forced to march
	{
#endif
		//non-player, in combat, picking up a dropped item that does NOT belong to the player and it *not* a security key
		if (level.time - item->s.time < 3000) //was 5000
		{
			return qfalse;
		}
		return qtrue;
	}
	return qfalse;
}

#ifndef SP_GAME
void ResetItem(gentity_t* ent)
{
	VectorCopy(ent->origOrigin, ent->s.origin);
	VectorCopy(ent->origOrigin, ent->s.pos.trBase);
	VectorCopy(ent->origOrigin, ent->s.apos.trBase);
	VectorCopy(ent->origOrigin, ent->r.currentOrigin);

	trap->LinkEntity((sharedEntity_t*)ent);
}
#endif

qboolean G_CanPickUpWeapons(const gentity_t* other)
{
	if (!other || !other->client)
	{
		return qfalse;
	}
	switch (other->client->NPC_class)
	{
	case CLASS_ATST:
	case CLASS_GONK:
	case CLASS_MARK1:
	case CLASS_MARK2:
	case CLASS_MOUSE:
	case CLASS_PROBE:
	case CLASS_PROTOCOL:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_SEEKER:
	case CLASS_REMOTE:
	case CLASS_RANCOR:
	case CLASS_WAMPA:
	case CLASS_JAWA: //FIXME: in some cases it's okay?
	case CLASS_UGNAUGHT: //FIXME: in some cases it's okay?
	case CLASS_SENTRY:
		return qfalse;
	default:
		break;
	}
	return qtrue;
}

/*
===============
Touch_Item
===============
*/
#ifdef SP_GAME
extern cvar_t* g_timescale;
extern qboolean G_ControlledByPlayer(const gentity_t* self);

void Touch_Item(gentity_t* ent, gentity_t* other, trace_t* trace)
{
	int respawn = 0;

	if (!other->client)
	{
		return;
	}
	if (other->health < 1)
	{
		return;
	}

	if (other->client->ps.pm_time > 0)
	{
		//cant pick up when out of control
		return;
	}

	if (other->client->NPC_class == CLASS_SBD && ent->item->giType == IT_WEAPON)
	{
		return;
	}

	if (other->s.number < MAX_CLIENTS || G_ControlledByPlayer(other))
	{
		//only if player is holing use button
		if (ent->item->giTag == WP_SABER || ent->item->giTag == WP_BRYAR_PISTOL)
		{
			//
		}
		else
		{
			if (!(other->client->usercmd.buttons & BUTTON_USE))
			{
				//not holding use?
				return;
			}
			NPC_SetAnim(other, SETANIM_TORSO, BOTH_BUTTON2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
	}

	// NPCs can pick it up
	if (ent->spawnflags & ITMSF_ALLOWNPC && !other->s.number)
	{
		return;
	}

	// Players cannot pick it up
	if (ent->spawnflags & ITMSF_NOPLAYER && other->s.number)
	{
		return;
	}

	if (ent->noDamageTeam != TEAM_FREE && other->client->playerTeam != ent->noDamageTeam)
	{
		//only one team can pick it up
		return;
	}

	if (!G_CanPickUpWeapons(other))
	{
		//droids can't pick up items/weapons!
		return;
	}

	if (CheckItemCanBePickedUpByNPC(ent, other))
	{
		if (other->NPC && other->NPC->goalEntity && other->NPC->goalEntity == ent)
		{
			//they were running to pick me up, they did, so clear goal
			other->NPC->goalEntity = nullptr;
			other->NPC->squadState = SQUAD_STAND_AND_SHOOT;
			NPCInfo->tempBehavior = BS_DEFAULT;
			TIMER_Set(other, "flee", -1);
		}
		else
		{
			return;
		}
	}
	else if (!(ent->spawnflags & ITMSF_ALLOWNPC))
	{
		// NPCs cannot pick it up
		if (other->s.number != 0)
		{
			// Not the player?
			return;
		}
	}

	// the same pickup rules are used for client side and server side
	if (!BG_CanItemBeGrabbed(&ent->s, &other->client->ps))
	{
		return;
	}

	if (other->client)
	{
		if (other->client->ps.eFlags & EF_FORCE_GRIPPED || other->client->ps.eFlags & EF_FORCE_DRAINED || other->
			client->ps.eFlags & EF_FORCE_GRASPED)
		{
			//can't pick up anything while being gripped
			return;
		}
		if (PM_InKnockDown(&other->client->ps) && !PM_InGetUp(&other->client->ps))
		{
			//can't pick up while in a knockdown
			return;
		}
	}

	if (!ent->item)
	{
		//not an item!
		gi.Printf("Touch_Item: %s is not an item!\n", ent->classname);
		return;
	}

	if (ent->item->giType == IT_WEAPON
		&& ent->item->giTag == WP_SABER)
	{
		//a saber
		if (ent->delay > level.time)
		{
			//just picked it up, don't pick up again right away
			return;
		}
	}

	if (other->s.number < MAX_CLIENTS && ent->spawnflags & ITMSF_USEPICKUP)
	{
		//only if player is holing use button
		if (!(other->client->usercmd.buttons & BUTTON_USE))
		{
			//not holding use?
			return;
		}
	}

	qboolean bHadWeapon = qfalse;
	// call the item-specific pickup function
	switch (ent->item->giType)
	{
	case IT_WEAPON:
		if (other->NPC && other->s.weapon == WP_NONE)
		{
			//Make them duck and sit here for a few seconds
			const int pickUpTime = Q_irand(1000, 3000);
			TIMER_Set(other, "duck", pickUpTime);
			TIMER_Set(other, "roamTime", pickUpTime);
			TIMER_Set(other, "stick", pickUpTime);
			TIMER_Set(other, "verifyCP", pickUpTime);
			TIMER_Set(other, "attackDelay", 600);
		}
		if (BG_HasWeapon(&other->client->ps, ent->item->giTag))
		{
			bHadWeapon = qtrue;
		}
		respawn = Pickup_Weapon(ent, other);
		break;
	case IT_AMMO:
		respawn = Pickup_Ammo(ent, other);
		break;
	case IT_ARMOR:
		respawn = Pickup_Armor(ent, other);
		break;
	case IT_HEALTH:
		respawn = Pickup_Health(ent, other);
		break;
	case IT_HOLDABLE:
		respawn = Pickup_Holdable(ent, other);
		break;
	case IT_BATTERY:
		respawn = Pickup_Battery(ent, other);
		break;
	case IT_HOLOCRON:
		respawn = Pickup_Holocron(ent, other);
		break;
	default:
		return;
	}

	if (!respawn)
	{
		return;
	}

	// play the normal pickup sound
	if (!other->s.number && g_timescale->value < 1.0f)
	{
		//SIGH... with timescale on, you lose events left and right
		// but we're SP so we'll cheat
		cgi_S_StartSound(nullptr, other->s.number, CHAN_AUTO, cgi_S_RegisterSound(ent->item->pickup_sound));
		// show icon and name on status bar
		CG_ItemPickup(ent->s.modelindex, bHadWeapon);
	}
	else
	{
		if (bHadWeapon)
		{
			G_AddEvent(other, EV_ITEM_PICKUP, -ent->s.modelindex);
		}
		else
		{
			G_AddEvent(other, EV_ITEM_PICKUP, ent->s.modelindex);
		}
	}

	// fire item targets
	G_UseTargets(ent, other);

	if (ent->item->giType == IT_WEAPON
		&& ent->item->giTag == WP_SABER)
	{
		//a saber that was picked up
		if (ent->count < 0)
		{
			//infinite supply
			ent->delay = level.time + 500;
			return;
		}
		ent->count--;
		if (ent->count > 0)
		{
			//still have more to pick up
			ent->delay = level.time + 500;
			return;
		}
	}
	// wait of -1 will not respawn
	//	if ( ent->wait == -1 )
	{
		//why not just remove me?
		G_FreeEntity(ent);
	}
}

//======================================================================

/*
================
LaunchItem

Spawns an item and tosses it forward
================
*/
gentity_t* LaunchItem(gitem_t* item, const vec3_t origin, const vec3_t velocity, const char* target)
{
	gentity_t* dropped = G_Spawn();

	dropped->s.eType = ET_ITEM;
	dropped->s.modelindex = item - bg_itemlist; // store item number in modelindex
	dropped->s.modelindex2 = 1; // This is non-zero is it's a dropped item

	dropped->classname = G_NewString(item->classname); //copy it so it can be freed safely
	dropped->item = item;

	// try using the "correct" mins/maxs first
	VectorSet(dropped->mins, item->mins[0], item->mins[1], item->mins[2]);
	VectorSet(dropped->maxs, item->maxs[0], item->maxs[1], item->maxs[2]);

	if (!dropped->mins[0] && !dropped->mins[1] && !dropped->mins[2] &&
		(!dropped->maxs[0] && !dropped->maxs[1] && !dropped->maxs[2]))
	{
		VectorSet(dropped->maxs, ITEM_RADIUS, ITEM_RADIUS, ITEM_RADIUS);
		VectorScale(dropped->maxs, -1, dropped->mins);
	}

	dropped->contents = CONTENTS_TRIGGER | CONTENTS_ITEM;
	//CONTENTS_TRIGGER;//not CONTENTS_BODY for dropped items, don't need to ID them

	if (target && target[0])
	{
		dropped->target = G_NewString(target);
	}
	else
	{
		// if not targeting something, auto-remove after 30 seconds
		// only if it's NOT a security or goodie key
		if (dropped->item->giTag != INV_SECURITY_KEY)
		{
			dropped->e_ThinkFunc = thinkF_G_FreeEntity;
			dropped->nextthink = level.time + 30000;
		}

		if (dropped->item->giType == IT_AMMO && dropped->item->giTag == AMMO_FORCE)
		{
			dropped->nextthink = -1;
			dropped->e_ThinkFunc = thinkF_NULL;
		}
	}

	dropped->e_TouchFunc = touchF_Touch_Item;

	if (item->giType == IT_WEAPON)
	{
		// give weapon items zero pitch, a random yaw, and rolled onto their sides...but would be bad to do this for a bowcaster
		if (item->giTag != WP_BOWCASTER
			&& item->giTag != WP_THERMAL
			&& item->giTag != WP_TRIP_MINE
			&& item->giTag != WP_DET_PACK)
		{
			VectorSet(dropped->s.angles, 0, Q_flrand(-1.0f, 1.0f) * 180, 90.0f);
			G_SetAngles(dropped, dropped->s.angles);
		}
	}

	G_SetOrigin(dropped, origin);
	dropped->s.pos.trType = TR_GRAVITY;
	dropped->s.pos.trTime = level.time;
	VectorCopy(velocity, dropped->s.pos.trDelta);

	dropped->s.eFlags |= EF_BOUNCE_HALF;

	dropped->flags = FL_DROPPED_ITEM;

	gi.linkentity(dropped);

	return dropped;
}

/*
================
Drop_Item

Spawns an item and tosses it forward
================
*/
gentity_t* Drop_Item(gentity_t* ent, gitem_t* item, const float angle, const qboolean copytarget)
{
	gentity_t* dropped = nullptr;
#else
void Touch_Item(gentity_t* ent, gentity_t* other, trace_t* trace)
{
	int respawn = 0;

	if (ent->genericValue10 > level.time &&
		other &&
		other->s.number == ent->genericValue11)
	{
		//this is the ent that we don't want to be able to touch us for x seconds
		return;
	}

	//if (!(other->client->pers.cmd.buttons & BUTTON_USE) && (!other->s.number))
	//{//not holding use?
	//	return;
	//}

	if (ent->s.eFlags & EF_ITEMPLACEHOLDER)
	{
		return;
	}

	if (ent->s.eFlags & EF_NODRAW)
	{
		return;
	}

	if (ent->item->giType == IT_WEAPON &&
		ent->s.powerups &&
		ent->s.powerups < level.time)
	{
		ent->s.generic1 = 0;
		ent->s.powerups = 0;
	}

	if (!other->client)
		return;
	if (other->health < 1)
		return; // dead people can't pickup

	if (ent->item->giType == IT_POWERUP &&
		(ent->item->giTag == PW_FORCE_ENLIGHTENED_LIGHT || ent->item->giTag == PW_FORCE_ENLIGHTENED_DARK))
	{
		if (ent->item->giTag == PW_FORCE_ENLIGHTENED_LIGHT)
		{
			if (other->client->ps.fd.forceSide != FORCE_LIGHTSIDE)
			{
				return;
			}
		}
		else
		{
			if (other->client->ps.fd.forceSide != FORCE_DARKSIDE)
			{
				return;
			}
		}
	}

	// the same pickup rules are used for client side and server side
	if (!BG_CanItemBeGrabbed(level.gametype, &ent->s, &other->client->ps))
	{
		return;
	}

	if (other->client->NPC_class == CLASS_ATST ||
		other->client->NPC_class == CLASS_GONK ||
		other->client->NPC_class == CLASS_MARK1 ||
		other->client->NPC_class == CLASS_MARK2 ||
		other->client->NPC_class == CLASS_MOUSE ||
		other->client->NPC_class == CLASS_PROBE ||
		other->client->NPC_class == CLASS_PROTOCOL ||
		other->client->NPC_class == CLASS_R2D2 ||
		other->client->NPC_class == CLASS_R5D2 ||
		other->client->NPC_class == CLASS_SEEKER ||
		other->client->NPC_class == CLASS_REMOTE ||
		other->client->NPC_class == CLASS_RANCOR ||
		other->client->NPC_class == CLASS_WAMPA ||
		other->client->NPC_class == CLASS_SBD || //FIXME: in some cases it's okay?
		other->client->NPC_class == CLASS_UGNAUGHT || //FIXME: in some cases it's okay?
		other->client->NPC_class == CLASS_SENTRY)
	{
		//FIXME: some flag would be better
		//droids can't pick up items/weapons!
		return;
	}

	if (CheckItemCanBePickedUpByNPC(ent, other))
	{
		if (other->NPC && other->NPC->goalEntity && other->NPC->goalEntity->enemy == ent)
		{
			//they were running to pick me up, they did, so clear goal
			other->NPC->goalEntity = NULL;
			other->NPC->squadState = SQUAD_STAND_AND_SHOOT;
		}
	}
	else if (!(ent->spawnflags & ITMSF_ALLOWNPC))
	{
		// NPCs cannot pick it up
		if (other->s.eType == ET_NPC)
		{
			// Not the player?
			qboolean dontGo = qfalse;
			if (ent->item->giType == IT_AMMO &&
				ent->item->giTag == -1 &&
				other->s.NPC_class == CLASS_VEHICLE &&
				other->m_pVehicle &&
				other->m_pVehicle->m_pVehicleInfo->type == VH_WALKER)
			{
				//yeah, uh, atst gets healed by these things
				if (other->maxHealth &&
					other->health < other->maxHealth)
				{
					other->health += 80;
					if (other->health > other->maxHealth)
					{
						other->health = other->maxHealth;
					}
					G_ScaleNetHealth(other);
					dontGo = qtrue;
				}
			}

			if (!dontGo)
			{
				return;
			}
		}
	}

	// Missions: a player takes a gun with the use key, as SP (BG_ItemNeedsUse); bots and NPCs as before
	if (other->s.number < MAX_CLIENTS && !(other->r.svFlags & SVF_BOT) && BG_ItemNeedsUse(level.gametype, &ent->s))
	{
		if (!(other->client->pers.cmd.buttons & BUTTON_USE))
		{
			return; // not holding use
		}
		NPC_SetAnim(other, SETANIM_TORSO, BOTH_BUTTON2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}

	G_LogPrintf("Item: %i %s\n", other->s.number, ent->item->classname);

	qboolean bHadWeapon = other->client->pers.predictItemPickup;

	// call the item-specific pickup function
	switch (ent->item->giType)
	{
	case IT_WEAPON:
		respawn = Pickup_Weapon(ent, other);
		//		predict = qfalse;
		bHadWeapon = qtrue;
		break;
	case IT_AMMO:
		respawn = Pickup_Ammo(ent, other);
		if (ent->item->giTag == AMMO_THERMAL || ent->item->giTag == AMMO_TRIPMINE || ent->item->giTag == AMMO_DETPACK)
		{
			int weap_for_ammo = 0;

			if (ent->item->giTag == AMMO_THERMAL)
			{
				weap_for_ammo = WP_THERMAL;
			}
			else if (ent->item->giTag == AMMO_TRIPMINE)
			{
				weap_for_ammo = WP_TRIP_MINE;
			}
			else
			{
				weap_for_ammo = WP_DET_PACK;
			}

			if (other && other->client && other->client->ps.ammo[weaponData[weap_for_ammo].ammoIndex] > 0)
			{
				BG_GiveWeapon(other->client->ps.stats, weap_for_ammo);
				G_AddEvent(other, EV_WEAPINVCHANGE, other->client->ps.stats[STAT_WEAPONS]);
			}
		}
		//		predict = qfalse;
		bHadWeapon = qtrue;
		break;
	case IT_ARMOR:
		respawn = Pickup_Armor(ent, other);
		//		predict = qfalse;
		bHadWeapon = qtrue;
		break;
	case IT_HEALTH:
		respawn = Pickup_Health(ent, other);
		bHadWeapon = qtrue;
		break;
	case IT_POWERUP:
		respawn = Pickup_Powerup(ent, other);
		bHadWeapon = qfalse;
		break;
	case IT_TEAM:
		respawn = Pickup_Team(ent, other);
		break;
	case IT_HOLDABLE:
		respawn = Pickup_Holdable(ent, other);
		break;
	case IT_BATTERY:
		respawn = Pickup_Battery(ent, other);
		break;
	default:
		return;
	}

	if (!respawn)
	{
		return;
	}

	// play the normal pickup sound
	if (bHadWeapon)
	{
		if (other && other->client)
		{
			BG_AddPredictableEventToPlayerstate(EV_ITEM_PICKUP, ent->s.number, &other->client->ps);
		}
		else
		{
			G_AddPredictableEvent(other, EV_ITEM_PICKUP, ent->s.number);
		}
		if (!(ent->item->giType == IT_AMMO && ent->item->giTag == AMMO_FORCE)) // (the crystal is touched: no reaching for it in a saber fight)
		{
			NPC_SetAnim(other, SETANIM_TORSO, BOTH_BUTTON2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
	}
	else
	{
		G_AddEvent(other, EV_ITEM_PICKUP, ent->s.number);
		NPC_SetAnim(other, SETANIM_TORSO, BOTH_BUTTON2, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}

	// powerup pickups are global broadcasts
	if (/*ent->item->giType == IT_POWERUP ||*/ ent->item->giType == IT_TEAM)
	{
		// if we want the global sound to play
		if (!ent->speed)
		{
			gentity_t* te = G_TempEntity(ent->s.pos.trBase, EV_GLOBAL_ITEM_PICKUP);
			te->s.eventParm = ent->s.modelIndex;
			te->r.svFlags |= SVF_BROADCAST;
		}
		else
		{
			gentity_t* te = G_TempEntity(ent->s.pos.trBase, EV_GLOBAL_ITEM_PICKUP);
			te->s.eventParm = ent->s.modelIndex;
			// only send this temp entity to a single client
			te->r.svFlags |= SVF_SINGLECLIENT;
			te->r.singleClient = other->s.number;
		}
	}

	// fire item targets
	G_UseTargets(ent, other);

	// wait of -1 will not respawn
	if (ent->wait == -1)
	{
		ent->r.svFlags |= SVF_NOCLIENT;
		ent->s.eFlags |= EF_NODRAW;
		ent->r.contents = 0;
		ent->unlinkAfterEvent = qtrue;
		return;
	}

	// non zero wait overrides respawn time
	if (ent->wait)
	{
		respawn = ent->wait;
	}

	// random can be used to vary the respawn time
	if (ent->random)
	{
		respawn += Q_flrand(-1.0f, 1.0f) * ent->random;
		if (respawn < 1)
		{
			respawn = 1;
		}
	}

	// dropped items will not respawn
	if (ent->flags & FL_DROPPED_ITEM)
	{
		ent->freeAfterEvent = qtrue;
	}

	// picked up items still stay around, they just don't
	// draw anything.  This allows respawnable items
	// to be placed on movers.
	if (!(ent->flags & FL_DROPPED_ITEM) && (ent->item->giType == IT_WEAPON || ent->item->giType == IT_POWERUP))
	{
		ent->s.eFlags |= EF_ITEMPLACEHOLDER;
		ent->s.eFlags &= ~EF_NODRAW;
	}
	else
	{
		ent->s.eFlags |= EF_NODRAW;
		ent->r.svFlags |= SVF_NOCLIENT;
	}
	ent->r.contents = 0;

	if (ent->genericValue9)
	{
		//dropped item, should be removed when picked up
		ent->think = G_FreeEntity;
		ent->nextthink = level.time;
		return;
	}

	// ZOID
	// A negative respawn times means to never respawn this item (but don't
	// delete it).  This is used by items that are respawned by third party
	// events such as ctf flags
	if (respawn <= 0)
	{
		ent->nextthink = 0;
		ent->think = 0;
	}
	else
	{
		ent->nextthink = level.time + respawn * 1000;
		ent->think = RespawnItem;
	}
	trap->LinkEntity((sharedEntity_t*)ent);
}

//======================================================================

/*
================
LaunchItem

Spawns an item and tosses it forward
================
*/
gentity_t* LaunchItem(gitem_t* item, vec3_t origin, vec3_t velocity)
{
	gentity_t* dropped = G_Spawn();

	dropped->s.eType = ET_ITEM;
	dropped->s.modelIndex = item - bg_itemlist; // store item number in modelIndex
	if (dropped->s.modelIndex < 0)
	{
		dropped->s.modelIndex = 0;
	}
	dropped->s.model_index2 = 1; // This is non-zero is it's a dropped item

	dropped->classname = item->classname;
	dropped->item = item;
	VectorSet(dropped->r.mins, -ITEM_RADIUS, -ITEM_RADIUS, -ITEM_RADIUS);
	VectorSet(dropped->r.maxs, ITEM_RADIUS, ITEM_RADIUS, ITEM_RADIUS);

	dropped->r.contents = CONTENTS_TRIGGER;

	dropped->touch = Touch_Item;

	G_SetOrigin(dropped, origin);
	dropped->s.pos.trType = TR_GRAVITY;
	dropped->s.pos.trTime = level.time;
	VectorCopy(velocity, dropped->s.pos.trDelta);

	dropped->flags |= FL_BOUNCE_HALF;
	if ((level.gametype == GT_CTF || level.gametype == GT_CTY) && item->giType == IT_TEAM)
	{
		// Special case for CTF flags
		dropped->think = Team_DroppedFlagThink;
		dropped->nextthink = level.time + 30000;
		Team_CheckDroppedItem(dropped);

		//rww - so bots know
		if (dropped->item->giTag == PW_REDFLAG)
		{
			droppedRedFlag = dropped;
		}
		else if (dropped->item->giTag == PW_BLUEFLAG)
		{
			droppedBlueFlag = dropped;
		}
	}
	else
	{
		// auto-remove after 30 seconds
		dropped->think = G_FreeEntity;
		dropped->nextthink = level.time + 30000;
	}

	dropped->flags = FL_DROPPED_ITEM;

	if (item->giType == IT_WEAPON || item->giType == IT_POWERUP)
	{
		dropped->s.eFlags |= EF_DROPPEDWEAPON;
	}

	vectoangles(velocity, dropped->s.angles);
	dropped->s.angles[PITCH] = 0;

	if (item->giTag == WP_TRIP_MINE ||
		item->giTag == WP_DET_PACK)
	{
		dropped->s.angles[PITCH] = -90;
	}

	if (item->giTag != WP_BOWCASTER &&
		item->giTag != WP_DET_PACK &&
		item->giTag != WP_THERMAL)
	{
		dropped->s.angles[ROLL] = -90;
	}

	dropped->physicsObject = qtrue;

	trap->LinkEntity((sharedEntity_t*)dropped);

	return dropped;
}

/*
================
Drop_Item

Spawns an item and tosses it forward
================
*/
gentity_t* Drop_Item(gentity_t* ent, gitem_t* item, const float angle)
{
#endif
	vec3_t velocity = { 0 };
	vec3_t angles = { 0 };

	VectorCopy(ent->s.apos.trBase, angles);
	angles[YAW] += angle;
	angles[PITCH] = 0; // always forward

	AngleVectors(angles, velocity, NULL, NULL);
	VectorScale(velocity, 150, velocity);
	velocity[2] += 200 + Q_flrand(-1.0f, 1.0f) * 50;

#ifdef SP_GAME
	if (copytarget)
	{
		dropped = LaunchItem(item, ent->s.pos.trBase, velocity, ent->opentarget);
	}
	else
	{
		dropped = LaunchItem(item, ent->s.pos.trBase, velocity, nullptr);
	}

	dropped->activator = ent; //so we know who we belonged to so they can pick it back up later
	dropped->s.time = level.time; //mark this time so we aren't picked up instantly by the guy who dropped us
	return dropped;
#else
	return LaunchItem(item, ent->s.pos.trBase, velocity);
#endif
}

/*
================
Use_Item

Respawn the item
================
*/
void Use_Item(gentity_t* ent, gentity_t* other, gentity_t* activator)
{
#ifdef SP_GAME
	if (ent->svFlags & SVF_PLAYER_USABLE && other && !other->s.number)
	{
		//used directly by the player, pick me up
		if (ent->spawnflags & ITMSF_USEPICKUP)
		{
			//player has to be touching me and hit use to pick it up, so don't allow this
			if (!G_BoundsOverlap(ent->absmin, ent->absmax, other->absmin, other->absmax))
			{
				//not touching
				return;
			}
		}
		GEntity_TouchFunc(ent, other, nullptr);
	}
	else
	{
		//use me
		if (ent->spawnflags & 32) // invisible
		{
			// If it was invisible, first use makes it visible....
			ent->s.eFlags &= ~EF_NODRAW;
			ent->contents = CONTENTS_TRIGGER | CONTENTS_ITEM;

			ent->spawnflags &= ~32;
			return;
		}

		G_ActivateBehavior(ent, BSET_USE);
		RespawnItem(ent);
	}
}

//======================================================================

/*
================
FinishSpawningItem

Traces down to find where an item should rest, instead of letting them
free fall from their spawn points
================
*/
extern int delayedShutDown;
extern cvar_t* g_saber;
extern cvar_t* g_debugItems;
extern cvar_t* g_fixJOItems;
extern cvar_t* g_developer;

void FinishSpawningItem(gentity_t* ent)
{
	// ====================================================
	// Jedi Outcast branch (com_outcast > 1)
	// ====================================================
	if (com_outcast && com_outcast->integer == 1)
	{
		trace_t tr;
		vec3_t dest = {};

		// ------------------------------------------------
		// Debug cvars
		// ------------------------------------------------
		static int joItemWarnings = 0;
		const int JO_MAX_WARNINGS = 10;

		// (these were inverted: g_debugItems 0 drew the debug boxes, g_fixJOItems 1 turned the nudge off)
		const qboolean debugBoxes = g_debugItems->integer ? qtrue : qfalse;
		const qboolean autoNudge = g_fixJOItems->integer ? qtrue : qfalse;

		// ------------------------------------------------
		// Map exception list (JO maps with known bad placements)
		// ------------------------------------------------
		const char* map = level.mapname;

		qboolean mapException = (
			!Q_stricmp(map, "kejim_post")
			|| !Q_stricmp(map, "kejim_base")
			|| !Q_stricmp(map, "ns_streets")
			|| !Q_stricmp(map, "ns_hideout")
			|| !Q_stricmp(map, "yavin_trial")
			|| !Q_stricmp(map, "doom_comm")
			|| !Q_stricmp(map, "artus_mine")
			|| !Q_stricmp(map, "cairn_bay")
			) ? qtrue : qfalse;

		// ------------------------------------------------
		// 1. Resolve item definition
		// ------------------------------------------------
		gitem_t* item = nullptr;
		int itemNum = 1;

		for (gitem_t* it = bg_itemlist + 1; it->classname; ++it, ++itemNum)
		{
			if (!strcmp(it->classname, ent->classname))
			{
				item = it;
				break;
			}
		}

		if (!item)
		{
			gi.Printf(S_COLOR_RED "JO FinishSpawningItem: Unknown item '%s'\n",
				ent->classname);
			G_FreeEntity(ent);
			return;
		}

		ent->item = item;

		// ------------------------------------------------
		// 2. Bounding box: the item's own out of items.dat, as Jedi Outcast itself (2026-12-19; see 7.)
		// ------------------------------------------------
		VectorCopy(item->mins, ent->mins);
		VectorCopy(item->maxs, ent->maxs);
		if (VectorCompare(ent->mins, vec3_origin) && VectorCompare(ent->maxs, vec3_origin))
		{
			VectorSet(ent->mins, -ITEM_RADIUS, -ITEM_RADIUS, -2);
			VectorSet(ent->maxs, ITEM_RADIUS, ITEM_RADIUS, ITEM_RADIUS);
		}

		// ------------------------------------------------
		// 3. Quantity (ammo / battery)
		// ------------------------------------------------
		if (item->quantity &&
			(item->giType == IT_AMMO || item->giType == IT_BATTERY))
		{
			ent->count = item->quantity;
		}

		// ------------------------------------------------
		// 4. Model scale + radius
		// ------------------------------------------------
		ent->s.radius = 20;
		VectorSet(ent->s.modelScale, 1.0f, 1.0f, 1.0f);

		// ------------------------------------------------
		// 5. Init model
		// ------------------------------------------------
		gi.G2API_InitGhoul2Model(
			ent->ghoul2,
			item->world_model,
			G_ModelIndex(item->world_model),
			NULL_HANDLE, NULL_HANDLE,
			0, 0
		);

		// ------------------------------------------------
		// 6. Basic entity setup
		// ------------------------------------------------
		ent->s.eType = ET_ITEM;
		ent->s.modelindex = item - bg_itemlist;
		ent->s.modelindex2 = 0;

		ent->contents = CONTENTS_TRIGGER | CONTENTS_ITEM;
		ent->e_TouchFunc = touchF_Touch_Item;
		ent->e_UseFunc = useF_Use_Item;
		ent->svFlags |= SVF_PLAYER_USABLE;

		// ------------------------------------------------
		// 7. Drop or suspend
		// ------------------------------------------------
		// (2026-12-19) First as Jedi Outcast itself did it (its g_items.c): the item's own box, 1 unit over the map's
		// place, dropped to the floor. Raven built the maps for exactly that - the goodie crates of kejim_post slide a
		// bacta canister out on a shelf over the crate's opened door with nothing to spare. With one box of 24 x 24 x 12
		// for every item, 4 units up, the door held the canister back, the shelf went from under it and it stayed in
		// the crate, fallen over. Only an item that starts in solid the Outcast way gets that box, the 4 units and the
		// nudge (7A, 7B) as before.
		qboolean asOutcast = qfalse;
		{
			vec3_t start = {};
			VectorCopy(ent->s.origin, start);
			start[2] += 1;
			if (ent->spawnflags & ITMSF_SUSPEND)
			{
				VectorCopy(start, ent->s.origin);
				G_SetOrigin(ent, ent->s.origin);
				asOutcast = qtrue;
			}
			else
			{
				VectorSet(dest, start[0], start[1], MIN_WORLD_COORD);
				gi.trace(&tr, start, ent->mins, ent->maxs, dest, ent->s.number, MASK_SOLID | CONTENTS_PLAYERCLIP, G2_NOCOLLIDE, 0);
				if (!tr.startsolid)
				{
					VectorCopy(start, ent->s.origin);
					ent->s.groundEntityNum = tr.entityNum; // (it rides the mover it stands on)
					G_SetOrigin(ent, tr.endpos);
					asOutcast = qtrue;
				}
			}
		}

		if (asOutcast)
		{
			// (placed)
		}
		else
		{
			VectorSet(ent->mins, -12, -12, -4);
			VectorSet(ent->maxs, 12, 12, 8);
			ent->s.origin[2] += 4; // JO offset

			VectorSet(dest, ent->s.origin[0], ent->s.origin[1], MIN_WORLD_COORD);

			gi.trace(
				&tr,
				ent->s.origin,
				ent->mins,
				ent->maxs,
				dest,
				ent->s.number,
				MASK_SOLID,          // JO behavior (no playerclip)
				G2_NOCOLLIDE,
				0
			);

			// ------------------------------------------------
			// 7A. Auto-nudge for JO maps: some JO items sit slightly inside the floor or a wall.
			//     Try up to 24 units up, then small steps sideways (and a little up), and use the
			//     first spot that is clear.
			// ------------------------------------------------
			if (tr.startsolid && (autoNudge || mapException))
			{
				static const float side_dirs[8][2] = {
					{ 1, 0 },{ -1, 0 },{ 0, 1 },{ 0, -1 },
					{ 0.7071f, 0.7071f },{ 0.7071f, -0.7071f },{ -0.7071f, 0.7071f },{ -0.7071f, -0.7071f }
				};
				vec3_t nudged = {};
				qboolean found = qfalse;

				for (int up = 1; up <= 24 && !found; up++)
				{
					VectorCopy(ent->s.origin, nudged);
					nudged[2] += up;
					VectorSet(dest, nudged[0], nudged[1], MIN_WORLD_COORD);
					gi.trace(&tr, nudged, ent->mins, ent->maxs, dest, ent->s.number, MASK_SOLID, G2_NOCOLLIDE, 0);
					found = tr.startsolid ? qfalse : qtrue;
				}

				for (int dist = 4; dist <= 16 && !found; dist += 4)
				{
					for (int dir = 0; dir < 8 && !found; dir++)
					{
						for (int up = 0; up <= 8 && !found; up += 4)
						{
							VectorCopy(ent->s.origin, nudged);
							nudged[0] += side_dirs[dir][0] * dist;
							nudged[1] += side_dirs[dir][1] * dist;
							nudged[2] += up;
							VectorSet(dest, nudged[0], nudged[1], MIN_WORLD_COORD);
							gi.trace(&tr, nudged, ent->mins, ent->maxs, dest, ent->s.number, MASK_SOLID, G2_NOCOLLIDE, 0);
							found = tr.startsolid ? qfalse : qtrue;
						}
					}
				}

				if (found)
				{
					VectorCopy(nudged, ent->s.origin);
				}
			}

			// ------------------------------------------------
			// 7B. Final check: drop to the floor, or - if the item is still stuck - keep it where the
			//     map put it (hanging in place) instead of deleting it, so the pickup isn't lost.
			// ------------------------------------------------
			VectorSet(dest, ent->s.origin[0], ent->s.origin[1], MIN_WORLD_COORD);
			gi.trace(
				&tr,
				ent->s.origin,
				ent->mins,
				ent->maxs,
				dest,
				ent->s.number,
				MASK_SOLID,
				G2_NOCOLLIDE,
				0
			);

			if (tr.startsolid)
			{
				if (g_developer && g_developer->integer && joItemWarnings < JO_MAX_WARNINGS)
				{
					gi.Printf(S_COLOR_YELLOW
						"JO FinishSpawningItem: %s starts in solid at %s, left in place\n",
						ent->classname, vtos(ent->s.origin));

					joItemWarnings++;
				}

				G_SetOrigin(ent, ent->s.origin);
			}
			else
			{
				ent->s.groundEntityNum = tr.entityNum;
				G_SetOrigin(ent, tr.endpos);
			}
		}

		// ------------------------------------------------
		// 8. Spawnflags
		// ------------------------------------------------
		if (ent->spawnflags & ITMSF_INVISIBLE)
		{
			ent->s.eFlags |= EF_NODRAW;
			ent->contents = 0;
		}

		if (ent->spawnflags & ITMSF_NOTSOLID)
			ent->contents = 0;

		// ------------------------------------------------
		// 9. Debug: draw bounding boxes
		// ------------------------------------------------
		if (debugBoxes)
		{
			G_DebugBBox(ent->s.origin, ent->mins, ent->maxs, 2000, 1); // 1 = red, or whatever your CG_TestLine color index is
		}

		// ------------------------------------------------
		// 10. Link entity
		// ------------------------------------------------
		gi.linkentity(ent);
		return;
	}

	// ====================================================
	// Jedi Academy branch (original behavior)
	// ====================================================
	{
		trace_t tr;

		// 1. Resolve item definition
		gitem_t* item = nullptr;
		int itemNum = 1;

		for (gitem_t* it = bg_itemlist + 1; it->classname; ++it, ++itemNum)
		{
			if (!strcmp(it->classname, ent->classname))
			{
				item = it;
				break;
			}
		}

		if (!item)
		{
			gi.Printf(S_COLOR_RED "FinishSpawningItem: Unknown item '%s'\n",
				ent->classname);
			G_FreeEntity(ent);
			return;
		}

		ent->item = item;

		// 2. Bounding box
		VectorCopy(item->mins, ent->mins);
		VectorCopy(item->maxs, ent->maxs);

		const bool minsZero = VectorCompare(ent->mins, vec3_origin);
		const bool maxsZero = VectorCompare(ent->maxs, vec3_origin);

		if (minsZero && maxsZero)
		{
			VectorSet(ent->mins, -ITEM_RADIUS, -ITEM_RADIUS, -2);
			VectorSet(ent->maxs, ITEM_RADIUS, ITEM_RADIUS, ITEM_RADIUS);
		}

		// 3. Quantity
		if (item->quantity &&
			(item->giType == IT_AMMO || item->giType == IT_BATTERY))
		{
			ent->count = item->quantity;
		}

		// 4. Model scale + radius
		ent->s.radius = 20;
		VectorSet(ent->s.modelScale, 1.0f, 1.0f, 1.0f);

		// 5. Saber or generic model
		if (item->giType == IT_WEAPON &&
			item->giTag == WP_SABER &&
			ent->NPC_type && ent->NPC_type[0])
		{
			saberInfo_t saberInfo = {};

			const bool isPlayer = !Q_stricmp(ent->NPC_type, "player");
			const bool validPlayerSaber =
				g_saber->string && g_saber->string[0] &&
				Q_stricmp(g_saber->string, "none") &&
				Q_stricmp(g_saber->string, "NULL");

			if (isPlayer && validPlayerSaber)
			{
				WP_SaberParseParms(g_saber->string, &saberInfo);
				char customSkin[MAX_QPATH] = {};
				if (G_CustomSaberSkin(saberInfo.name, saberInfo.model, 0, customSkin, sizeof customSkin))
				{// the saber builder: the player's built hilt
					if (saberInfo.skin && gi.bIsFromZone(saberInfo.skin, TAG_G_ALLOC))
					{
						gi.Free(saberInfo.skin);
					}
					saberInfo.skin = G_NewString(customSkin);
				}
			}
			else
				WP_SaberParseParms(ent->NPC_type, &saberInfo);

			const int g2Model = gi.G2API_InitGhoul2Model(
				ent->ghoul2,
				saberInfo.model,
				G_ModelIndex(saberInfo.model),
				NULL_HANDLE, NULL_HANDLE,
				0, 0
			);
			if (saberInfo.skin && g2Model >= 0)
			{// the hilt's custom skin (a .sab customSkin or a built saber)
				const int saberSkin = gi.RE_RegisterSkin(saberInfo.skin);
				if (saberSkin)
				{
					gi.G2API_SetSkin(&ent->ghoul2[g2Model], G_SkinIndex(saberInfo.skin), saberSkin);
				}
			}

			WP_SaberFreeStrings(saberInfo);
		}
		else
		{
			gi.G2API_InitGhoul2Model(
				ent->ghoul2,
				item->world_model,
				G_ModelIndex(item->world_model),
				NULL_HANDLE, NULL_HANDLE,
				0, 0
			);
		}

		// 6. Basic entity setup
		ent->s.eType = ET_ITEM;
		ent->s.modelindex = item - bg_itemlist;
		ent->s.modelindex2 = 0;

		ent->contents = CONTENTS_TRIGGER | CONTENTS_ITEM;
		ent->e_TouchFunc = touchF_Touch_Item;
		ent->e_UseFunc = useF_Use_Item;
		ent->svFlags |= SVF_PLAYER_USABLE;

		// 7. Drop or suspend
		ent->s.origin[2] += 1;

		if (ent->spawnflags & ITMSF_SUSPEND ||
			ent->flags & FL_DROPPED_ITEM)
		{
			G_SetOrigin(ent, ent->s.origin);
		}
		else
		{
			vec3_t dest = {};
			VectorSet(dest, ent->s.origin[0], ent->s.origin[1], MIN_WORLD_COORD);

			gi.trace(
				&tr,
				ent->s.origin,
				ent->mins,
				ent->maxs,
				dest,
				ent->s.number,
				MASK_SOLID | CONTENTS_PLAYERCLIP,
				static_cast<EG2_Collision>(0),
				0
			);

			if (tr.startsolid)
			{
				if (g_entities[tr.entityNum].inuse)
				{
					gi.Printf(S_COLOR_RED
						"FinishSpawningItem WARNING: removing %s startsolid at %s (in a %s)\n",
						ent->classname, vtos(ent->s.origin),
						g_entities[tr.entityNum].classname);
				}
				else
				{
					gi.Printf(S_COLOR_RED
						"FinishSpawningItem WARNING: removing %s startsolid at %s\n",
						ent->classname, vtos(ent->s.origin));
				}

				// No assert — just warn and clean up
				// assert(!"item starting in solid");

				if (!g_entities[ENTITYNUM_WORLD].s.radius)
					delayedShutDown = level.time + 100;

				G_FreeEntity(ent);
				return;
			}

			ent->s.groundEntityNum = tr.entityNum;
			G_SetOrigin(ent, tr.endpos);
		}

		// 8. Spawnflags
		if (ent->spawnflags & ITMSF_INVISIBLE)
		{
			ent->s.eFlags |= EF_NODRAW;
			ent->contents = 0;
		}

		if (ent->spawnflags & ITMSF_NOTSOLID)
			ent->contents = 0;

		if (ent->spawnflags & ITMSF_STATIONARY)
			ent->flags |= FL_NO_KNOCKBACK;

		if (ent->flags & FL_DROPPED_ITEM)
		{
			ent->e_ThinkFunc = thinkF_G_FreeEntity;
			ent->nextthink = level.time + 30000;
		}

		// 9. Link entity
		gi.linkentity(ent);
	}
}

char itemRegistered[MAX_ITEMS + 1];

/*
==============
ClearRegisteredItems
==============
*/

extern void Player_CacheFromPrevLevel(); //GClient.cpp
void clear_registered_items()
{
	for (int i = 0; i < bg_numItems; i++)
	{
		itemRegistered[i] = '0';
	}
	itemRegistered[bg_numItems] = 0;

	//these are given in GClient, ClientSpawn(), but MUST be registered HERE, BEFORE cgame starts.

	if (com_outcast && com_outcast->integer == 0) //playing academy
	{
		RegisterItem(FindItemForWeapon(WP_MELEE)); //has no item

		RegisterItem(FindItemForInventory(INV_BACTA_CANISTER));
		RegisterItem(FindItemForInventory(INV_CLOAK));
		RegisterItem(FindItemForInventory(INV_SEEKER));
	}
	else if ((com_outcast && com_outcast->integer == 1) || (com_outcast && com_outcast->integer == 4)) //playing outcast
	{
		RegisterItem(FindItemForWeapon(WP_MELEE)); //has no item
		RegisterItem(FindItemForWeapon(WP_BRYAR_PISTOL));
		RegisterItem(FindItemForWeapon(WP_STUN_BATON));

		RegisterItem(FindItemForInventory(INV_ELECTROBINOCULARS));
		RegisterItem(FindItemForInventory(INV_BACTA_CANISTER));
		RegisterItem(FindItemForInventory(INV_SENTRY));
		RegisterItem(FindItemForInventory(INV_BARRIER));
		RegisterItem(FindItemForInventory(INV_CLOAK));
	}
	else
	{
		RegisterItem(FindItemForWeapon(WP_MELEE)); //has no item

		RegisterItem(FindItemForInventory(INV_ELECTROBINOCULARS));
		RegisterItem(FindItemForInventory(INV_BACTA_CANISTER));
		RegisterItem(FindItemForInventory(INV_SEEKER));
		RegisterItem(FindItemForInventory(INV_SENTRY));
		RegisterItem(FindItemForInventory(INV_CLOAK));
		RegisterItem(FindItemForInventory(INV_BARRIER));
	}

	Player_CacheFromPrevLevel(); //reads from transition carry-over;
}
#else
	RespawnItem(ent);
}

//======================================================================

/*
================
FinishSpawningItem

Traces down to find where an item should rest, instead of letting them
free fall from their spawn points
================
*/
void FinishSpawningItem(gentity_t* ent)
{
	trace_t tr = { 0 };

	if (level.gametype == GT_SIEGE)
	{
		//in siege remove all powerups
		if (ent->item->giType == IT_POWERUP)
		{
			G_FreeEntity(ent);
			return;
		}
	}

	if (level.gametype != GT_JEDIMASTER)
	{
		if (HasSetSaberOnly())
		{
			if (ent->item->giType == IT_AMMO)
			{
				G_FreeEntity(ent);
				return;
			}

			if (ent->item->giType == IT_HOLDABLE)
			{
				if (ent->item->giTag == HI_SEEKER ||
					ent->item->giTag == HI_SHIELD ||
					ent->item->giTag == HI_SENTRY_GUN)
				{
					G_FreeEntity(ent);
					return;
				}
			}
		}
	}
	else
	{
		//no powerups in jedi master
		if (ent->item->giType == IT_POWERUP)
		{
			G_FreeEntity(ent);
			return;
		}
	}

	if (level.gametype == GT_HOLOCRON)
	{
		if (ent->item->giType == IT_POWERUP)
		{
			if (ent->item->giTag == PW_FORCE_ENLIGHTENED_LIGHT ||
				ent->item->giTag == PW_FORCE_ENLIGHTENED_DARK)
			{
				G_FreeEntity(ent);
				return;
			}
		}
	}

	if (AllForceDisabled(g_forcePowerDisable.integer))
	{
		//if force powers disabled, don't add force powerups
		if (ent->item->giType == IT_POWERUP)
		{
			if (ent->item->giTag == PW_FORCE_ENLIGHTENED_LIGHT ||
				ent->item->giTag == PW_FORCE_ENLIGHTENED_DARK ||
				ent->item->giTag == PW_FORCE_BOON)
			{
				G_FreeEntity(ent);
				return;
			}
		}
	}

	if (level.gametype == GT_DUEL || level.gametype == GT_POWERDUEL)
	{
		if (ent->item->giType == IT_ARMOR ||
			ent->item->giType == IT_HEALTH ||
			ent->item->giType == IT_HOLDABLE && (ent->item->giTag == HI_MEDPAC || ent->item->giTag == HI_MEDPAC_BIG))
		{
			G_FreeEntity(ent);
			return;
		}
	}

	if (level.gametype != GT_CTF &&
		level.gametype != GT_CTY &&
		ent->item->giType == IT_TEAM)
	{
		int killMe = 0;

		switch (ent->item->giTag)
		{
		case PW_REDFLAG:
			killMe = 1;
			break;
		case PW_BLUEFLAG:
			killMe = 1;
			break;
		case PW_NEUTRALFLAG:
			killMe = 1;
			break;
		default:
			break;
		}

		if (killMe)
		{
			G_FreeEntity(ent);
			return;
		}
	}

	VectorSet(ent->r.mins, -8, -8, -0);
	VectorSet(ent->r.maxs, 8, 8, 16);

	ent->s.eType = ET_ITEM;
	ent->s.modelIndex = ent->item - bg_itemlist; // store item number in modelIndex
	ent->s.model_index2 = 0; // zero indicates this isn't a dropped item

	ent->r.contents = CONTENTS_TRIGGER;
	ent->touch = Touch_Item;
	// useing an item causes it to respawn
	ent->use = Use_Item;

	// create a Ghoul2 model if the world model is a glm
	/*	item = &bg_itemlist[ ent->s.modelIndex ];
		if (!Q_stricmp(&item->world_model[0][strlen(item->world_model[0]) - 4], ".glm"))
		{
			trap->G2API_InitGhoul2Model(&ent->s, item->world_model[0], G_model_index(item->world_model[0] ), 0, 0, 0, 0);
			ent->s.radius = 60;
		}
	*/
	if (ent->spawnflags & ITMSF_SUSPEND)
	{
		// suspended
		G_SetOrigin(ent, ent->s.origin);
	}
	else
	{
		vec3_t dest = { 0 };
		// drop to floor

		//if it is directly even with the floor it will return startsolid, so raise up by 0.1
		//and temporarily subtract 0.1 from the z maxs so that going up doesn't push into the ceiling
		ent->s.origin[2] += 0.1f;
		ent->r.maxs[2] -= 0.1f;

		VectorSet(dest, ent->s.origin[0], ent->s.origin[1], ent->s.origin[2] - 4096);
		trap->Trace(&tr, ent->s.origin, ent->r.mins, ent->r.maxs, dest, ent->s.number, MASK_SOLID, qfalse, 0, 0);
		if (tr.startsolid)
		{
			trap->Print("FinishSpawningItem: %s startsolid at %s\n", ent->classname, vtos(ent->s.origin));
			G_FreeEntity(ent);
			return;
		}

		//add the 0.1 back after the trace
		ent->r.maxs[2] += 0.1f;

		// allow to ride movers
		ent->s.groundEntityNum = tr.entityNum;

		G_SetOrigin(ent, tr.endpos);
	}

	if (level.gametype == GT_SINGLE_PLAYER && ent->spawnflags & ITMSF_NOGLOW)
	{
		ent->s.generic1 = 1; // (2026-12-22) it lies as the map laid it, as in SP: CG_Item
	}

	if (ent->spawnflags & ITMSF_VERTICAL)
	{
		ent->s.angles[PITCH] += 75;
		G_SetAngles(ent, ent->s.angles);
	}

	// team slaves and targeted items aren't present at start
	if (ent->flags & FL_TEAMSLAVE || ent->targetname)
	{
		ent->s.eFlags |= EF_NODRAW;
		ent->r.contents = 0;
		return;
	}

	// powerups don't spawn in for a while
	/*
	if ( ent->item->giType == IT_POWERUP ) {
		float	respawn;

		respawn = 45 + Q_flrand(-1.0f, 1.0f) * 15;
		ent->s.eFlags |= EF_NODRAW;
		ent->r.contents = 0;
		ent->nextthink = level.time + respawn * 1000;
		ent->think = RespawnItem;
		return;
	}
	*/

	trap->LinkEntity((sharedEntity_t*)ent);
}

qboolean itemRegistered[MAX_ITEMS];

/*
==================
G_CheckTeamItems
==================
*/
void G_CheckTeamItems(void)
{
	// Set up team stuff
	Team_InitGame();

	if (level.gametype == GT_CTF || level.gametype == GT_CTY)
	{
		// check for the two flags
		const gitem_t* item = BG_FindItem("team_CTF_redflag");
		if (!item || !itemRegistered[item - bg_itemlist])
		{
			trap->Print(S_COLOR_YELLOW "WARNING: No team_CTF_redflag in map\n");
		}
		item = BG_FindItem("team_CTF_blueflag");
		if (!item || !itemRegistered[item - bg_itemlist])
		{
			trap->Print(S_COLOR_YELLOW "WARNING: No team_CTF_blueflag in map\n");
		}
	}
}

extern gitem_t* BG_FindItemForAmmo(ammo_t ammo);

/*
==============
ClearRegisteredItems
==============
*/
void clear_registered_items(void)
{
	memset(itemRegistered, 0, sizeof itemRegistered);

	RegisterItem(BG_FindItemForAmmo(AMMO_FORCE)); // (2026-12-22) the force crystal a shadowtrooper drops

	// players always start with the base weapon
	RegisterItem(BG_FindItemForWeapon(WP_BRYAR_PISTOL));
	RegisterItem(BG_FindItemForWeapon(WP_STUN_BATON));
	RegisterItem(BG_FindItemForWeapon(WP_MELEE));
	RegisterItem(BG_FindItemForWeapon(WP_SABER));
	//addition possible starting weapons
	RegisterItem(BG_FindItemForWeapon(WP_BLASTER));
	RegisterItem(BG_FindItemForWeapon(WP_THERMAL));
	RegisterItem(BG_FindItemForWeapon(WP_ROCKET_LAUNCHER));
	RegisterItem(BG_FindItemForWeapon(WP_BOWCASTER));
	RegisterItem(BG_FindItemForWeapon(WP_REPEATER));
	RegisterItem(BG_FindItemForWeapon(WP_DISRUPTOR));
	RegisterItem(BG_FindItemForWeapon(WP_CONCUSSION));
	RegisterItem(BG_FindItemForWeapon(WP_DROIDEKA));
	RegisterItem(BG_FindItemForWeapon(WP_Z6_ROTARY_CANNON));
	RegisterItem(BG_FindItemForWeapon(WP_NOGHRI_STICK));
	RegisterItem(BG_FindItemForWeapon(WP_TUSKEN_RIFLE));
	RegisterItem(BG_FindItemForWeapon(WP_TUSKEN_STAFF));

	if (level.gametype == GT_SIEGE)
	{//kind of cheesy, maybe check if siege class with disp's is gonna be on this map too
		G_PrecacheDispensers();
	}
	else
	{
		G_LoadDispensers();
	}
}
#endif

/*
===============
RegisterItem

The item will be added to the precache list
===============
*/
void RegisterItem(const gitem_t* item)
{
	if (!item)
	{
#ifdef SP_GAME
		G_Error("RegisterItem: NULL");
	}
	itemRegistered[item - bg_itemlist] = '1';
	gi.SetConfigstring(CS_ITEMS, itemRegistered); //Write the needed items to a config string
}

/*
===============
SaveRegisteredItems

Write the needed items to a config string
so the client will know which ones to precache
===============
*/
void SaveRegisteredItems()
{
	gi.SetConfigstring(CS_ITEMS, itemRegistered);
}

/*
============
item_spawn_use

 if an item is given a targetname, it will be spawned in when used
============
*/
void item_spawn_use(gentity_t* self, gentity_t* other, gentity_t* activator)
//-----------------------------------------------------------------------------
{
	self->nextthink = level.time + 50;
	self->e_ThinkFunc = thinkF_FinishSpawningItem;
	// I could be fancy and add a count or something like that to be able to spawn the item numerous times...
	self->e_UseFunc = useF_NULL;
}

/*
============
G_SpawnItem

Sets the clipping size and plants the object on the floor.

Items can't be immediately dropped to floor, because they might
be on an entity that hasn't spawned yet.
============
*/
void G_SpawnItem(gentity_t* ent, gitem_t* item)
{
	G_SpawnFloat("random", "0", &ent->random);
	G_SpawnFloat("wait", "0", &ent->wait);

	RegisterItem(item);
	ent->item = item;

	// targetname indicates they want to spawn it later
	if (ent->targetname)
	{
		ent->e_UseFunc = useF_item_spawn_use;
	}
	else
	{
		// some movers spawn on the second frame, so delay item
		// spawns until the third frame so they can ride trains
		ent->nextthink = level.time + START_TIME_MOVERS_SPAWNED + 50;
		ent->e_ThinkFunc = thinkF_FinishSpawningItem;
	}

	ent->physicsBounce = 0.50f; // items are bouncy

	// Set a default infoString text color
	// NOTE: if we want to do cool cross-hair colors for items, we can just modify this, but for now, don't do it
	VectorSet(ent->startRGBA, 1.0f, 1.0f, 1.0f);

	if (ent->team && ent->team[0])
	{
		ent->noDamageTeam = static_cast<team_t>(GetIDForString(TeamTable, ent->team));
		if (ent->noDamageTeam == TEAM_FREE)
		{
			G_Error("team name %s not recognized\n", ent->team);
		}
	}

	if (ent->item
		&& ent->item->giType == IT_WEAPON
		&& ent->item->giTag == WP_SABER)
	{
		//weapon_saber item
		if (!ent->count)
		{
			//can only pick up once
			ent->count = 1;
		}
	}
	ent->team = nullptr;
}
#else
		trap->Error(ERR_DROP, "RegisterItem: NULL");
	}
	itemRegistered[item - bg_itemlist] = qtrue;
}

/*
===============
SaveRegisteredItems

Write the needed items to a config string
so the client will know which ones to precache
===============
*/
void SaveRegisteredItems(void)
{
	char string[MAX_ITEMS + 1] = { 0 };

	int count = 0;
	for (int i = 0; i < bg_numItems; i++)
	{
		if (itemRegistered[i])
		{
			count++;
			string[i] = '1';
		}
		else
		{
			string[i] = '0';
		}
	}
	string[bg_numItems] = 0;
	trap->SetConfigstring(CS_ITEMS, string);
}

/*
============
G_ItemDisabled
============
*/
static int G_ItemDisabled(const gitem_t* item)
{
	char name[128] = { 0 };

	Com_sprintf(name, sizeof name, "disable_%s", item->classname);
	return trap->Cvar_VariableIntegerValue(name);
}

//This function checks an ammo type against the disabled weapons list.
static qboolean G_AmmoDisabled(const int wDisable, const gitem_t* item)
{
	if (item->giType != IT_AMMO)
	{
		Com_Printf("Error: G_AmmoDisabled run for an non-ammo item.\n");
		return qfalse;
	}

	switch (item->giTag)
	{
	case AMMO_FORCE:
	case AMMO_EMPLACED:
		//never disable these since they aren't actually associated with a weapon
		return qfalse;
	case AMMO_BLASTER:
	{
		if (!(WP_MASK_HAS(wDisable, WP_BRYAR_PISTOL))
			|| !(WP_MASK_HAS(wDisable, WP_BLASTER))
			|| !(WP_MASK_HAS(wDisable, WP_BRYAR_OLD)))
		{
			return qfalse;
		}
		return qtrue;
	}
	case AMMO_POWERCELL:
	{
		if (!(WP_MASK_HAS(wDisable, WP_DISRUPTOR))
			|| !(WP_MASK_HAS(wDisable, WP_BOWCASTER))
			|| !(WP_MASK_HAS(wDisable, WP_DEMP2)))
		{
			return qfalse;
		}
		return qtrue;
	}
	case AMMO_METAL_BOLTS:
	{
		if (!(WP_MASK_HAS(wDisable, WP_REPEATER))
			|| !(WP_MASK_HAS(wDisable, WP_Z6_ROTARY_CANNON))
			|| !(WP_MASK_HAS(wDisable, WP_FLECHETTE)))
		{
			return qfalse;
		}
		return qtrue;
	}
	case AMMO_ROCKETS:
	{
		if (!(WP_MASK_HAS(wDisable, WP_ROCKET_LAUNCHER)))
		{
			return qfalse;
		}
		return qtrue;
	}
	case AMMO_THERMAL:
	{
		if (!(WP_MASK_HAS(wDisable, WP_THERMAL)))
		{
			return qfalse;
		}
		return qtrue;
	}
	case AMMO_TRIPMINE:
	{
		if (!(WP_MASK_HAS(wDisable, WP_THERMAL)))
		{
			return qfalse;
		}
		return qtrue;
	}
	case AMMO_DETPACK:
	{
		if (!(WP_MASK_HAS(wDisable, WP_THERMAL)))
		{
			return qfalse;
		}
		return qtrue;
	}
	default:
		Com_Printf("Error: G_AmmoDisabled couldn't find ammo type.\n");
		return qfalse;
	}
}

/*
============
G_SpawnItem

Sets the clipping size and plants the object on the floor.

Items can't be immediately dropped to floor, because they might
be on an entity that hasn't spawned yet.
============
*/
void G_SpawnItem(gentity_t* ent, gitem_t* item)
{
	int w_disable = 0;

	G_SpawnFloat("random", "0", &ent->random);
	G_SpawnFloat("wait", "0", &ent->wait);

	if (level.gametype == GT_DUEL || level.gametype == GT_POWERDUEL)
	{
		w_disable = g_duelWeaponDisable.integer;
	}
	else
	{
		w_disable = g_weaponDisable.integer;
	}

	if (item->giType == IT_WEAPON &&
		w_disable &&
		WP_MASK_HAS(w_disable, item->giTag))
	{
		G_FreeEntity(ent);
		return;
	}
	if (item->giType == IT_AMMO)
	{
		if (G_AmmoDisabled(w_disable, item))
		{
			//This ammo is disabled.
			G_FreeEntity(ent);
			return;
		}
	}

	RegisterItem(item);
	if (G_ItemDisabled(item))
		return;

	ent->item = item;
	// some movers spawn on the second frame, so delay item
	// spawns until the third frame so they can ride trains
	ent->nextthink = level.time + FRAMETIME * 2;
	ent->think = FinishSpawningItem;

	ent->physicsBounce = 0.50f; // items are bouncy

	if (item->giType == IT_POWERUP)
	{
		G_SoundIndex("sound/items/respawn1");
		G_SpawnFloat("noglobalsound", "0", &ent->speed);
	}
}
#endif

/*
================
G_BounceItem

================
*/
static void G_BounceItem(gentity_t* ent, trace_t* trace)
{
	vec3_t velocity = { 0 };
#ifdef SP_GAME
	qboolean droppedSaber = qtrue;

	if (ent->item
		&& ent->item->giType == IT_WEAPON
		&& ent->item->giTag == WP_SABER
		&& ent->flags & FL_DROPPED_ITEM)
	{
		droppedSaber = qtrue;
	}
#endif

	// reflect the velocity on the trace plane
	const int hitTime = level.previousTime + (level.time - level.previousTime) * trace->fraction;
#ifdef SP_GAME
	EvaluateTrajectoryDelta(&ent->s.pos, hitTime, velocity);
#else
	BG_EvaluateTrajectoryDelta(&ent->s.pos, hitTime, velocity);
#endif
	const float dot = DotProduct(velocity, trace->plane.normal);
	VectorMA(velocity, -2 * dot, trace->plane.normal, ent->s.pos.trDelta);

	// cut the velocity to keep from bouncing forever
	VectorScale(ent->s.pos.trDelta, ent->physicsBounce, ent->s.pos.trDelta);

#ifdef SP_GAME
	if (droppedSaber)
	{
		//a dropped saber item
		//FIXME: use NPC_type (as saberType) to get proper bounce sound?
		WP_SaberFallSound(nullptr, ent);
#else
	if (ent->s.weapon == WP_DET_PACK && ent->s.eType == ET_GENERAL && ent->physicsObject)
	{
		//detpacks only
		if (ent->touch)
		{
			ent->touch(ent, &g_entities[trace->entityNum], trace);
			return;
		}
#endif
	}

	// check for stop
	if (trace->plane.normal[2] > 0 && ent->s.pos.trDelta[2] < 40 || trace->startsolid)
	{
#ifndef SP_GAME
		trace->endpos[2] += 1.0; // make sure it is off ground
		SnapVector(trace->endpos);
#endif
		//stop
		G_SetOrigin(ent, trace->endpos);
		ent->s.groundEntityNum = trace->entityNum;
#ifdef SP_GAME
		if (droppedSaber)
		{
			//a dropped saber item
			//stop rotation
			VectorClear(ent->s.apos.trDelta);
			ent->currentAngles[PITCH] = SABER_PITCH_HACK;
			ent->currentAngles[ROLL] = 0;
			if (ent->NPC_type
				&& ent->NPC_type[0])
			{
				//we have a valid saber for this
				saberInfo_t saber = {};
				if (WP_SaberParseParms(ent->NPC_type, &saber))
				{
					if (saber.saberFlags & SFL_BOLT_TO_WRIST)
					{
						ent->currentAngles[PITCH] = 0;
					}
				}
			}
			pitch_roll_for_slope(ent, trace->plane.normal, ent->currentAngles, qtrue);
			G_SetAngles(ent, ent->currentAngles);
		}
		return;
	}
	//bounce
	if (droppedSaber)
	{
		//a dropped saber item
		//change rotation
		VectorCopy(ent->currentAngles, ent->s.apos.trBase);
		ent->s.apos.trType = TR_LINEAR;
		ent->s.apos.trTime = level.time;
		VectorSet(ent->s.apos.trDelta, Q_irand(-300, 300), Q_irand(-300, 300), Q_irand(-300, 300));
	}
#else
		return;
	}
#endif

	VectorAdd(ent->SHR_currentOrigin, trace->plane.normal, ent->SHR_currentOrigin);
	VectorCopy(ent->SHR_currentOrigin, ent->s.pos.trBase);
	ent->s.pos.trTime = level.time;

#ifndef SP_GAME
	if (ent->s.eType == ET_HOLOCRON ||
		ent->s.shouldtarget && ent->s.eType == ET_GENERAL && ent->physicsObject)
	{
		//holocrons and sentry guns
		if (ent->touch)
		{
			ent->touch(ent, &g_entities[trace->entityNum], trace);
		}
	}
#endif
}

/*
================
G_RunItem

================
*/

static void G_RemoveWeaponEffect(gentity_t* ent)
{
#ifndef SP_GAME
	vec3_t effectPos = { 0 }, defaultDir = { 0 };

	VectorSet(defaultDir, 0, 0, 1);
#endif
	if (ent->TimeOfWeaponDrop > level.time)
	{
		return;
	}
#ifdef SP_GAME
	G_PlayEffect("weapon/remove", ent->currentOrigin);
#else
	VectorCopy(ent->r.currentOrigin, effectPos);
	G_PlayEffectID(G_EffectIndex("weapon/remove"), effectPos, defaultDir);
#endif

	if (level.time >= 1000)
	{
		G_FreeEntity(ent);
	}
}

#ifdef SP_GAME
extern cvar_t* g_remove_unused_weapons;
#endif

void G_RunItem(gentity_t* ent)
{
	vec3_t origin = { 0 };
#ifdef SP_GAME
	trace_t tr;
#else
	trace_t tr = { 0 };
#endif
	int mask = 0;

	// if groundentity has been set to -1, it may have been pushed off an edge
	if (ent->s.groundEntityNum == ENTITYNUM_NONE)
	{
		if (ent->s.pos.trType != TR_GRAVITY)
		{
			ent->s.pos.trType = TR_GRAVITY;
			ent->s.pos.trTime = level.time;
		}
	}

	if (ent->s.pos.trType == TR_STATIONARY)
	{
		// check think function
		G_RunThink(ent);

#ifdef SP_GAME
		if (!g_gravity->value)
		{
			ent->s.pos.trType = TR_GRAVITY;
			ent->s.pos.trTime = level.time;
			ent->s.pos.trDelta[0] += Q_flrand(-1.0f, 1.0f) * 40.0f; // I dunno, just do this??
			ent->s.pos.trDelta[1] += Q_flrand(-1.0f, 1.0f) * 40.0f;
			ent->s.pos.trDelta[2] += Q_flrand(0.0f, 1.0f) * 20.0f;
		}
		else if (ent->flags & FL_DROPPED_ITEM
			&& ent->item
			&& ent->item->giType == IT_WEAPON
			&& ent->item->giTag == WP_SABER)
		{
			//a dropped saber item, check below, just in case
			int ignore = ENTITYNUM_NONE;
			if (ent->clipmask)
			{
				mask = ent->clipmask;
			}
			else
			{
				mask = MASK_SOLID | CONTENTS_PLAYERCLIP; //shouldn't be able to get anywhere player can't
			}
			if (ent->owner)
			{
				ignore = ent->owner->s.number;
			}
			else if (ent->activator)
			{
				ignore = ent->activator->s.number;
			}
			VectorSet(origin, ent->currentOrigin[0], ent->currentOrigin[1], ent->currentOrigin[2] - 1);
			gi.trace(&tr, ent->currentOrigin, ent->mins, ent->maxs, origin, ignore, mask, static_cast<EG2_Collision>(0),
				0);
			if (!tr.allsolid
				&& !tr.startsolid
				&& tr.fraction > 0.001f)
			{
				//wha?  fall....
				ent->s.pos.trType = TR_GRAVITY;
				ent->s.pos.trTime = level.time;
			}
		}
		else if (ent->flags & FL_DROPPED_ITEM && g_remove_unused_weapons->integer
			&& ent->item
			&& ent->item->giType == IT_WEAPON
			&& ent->item->giType != IT_AMMO
			&& ent->item->giTag != WP_SABER)
		{
			//a dropped weapon item,
			G_RemoveWeaponEffect(ent);
		}
		return;
	}

	// get current position
	EvaluateTrajectory(&ent->s.pos, level.time, origin);
	if (ent->s.apos.trType != TR_STATIONARY)
	{
		EvaluateTrajectory(&ent->s.apos, level.time, ent->currentAngles);
		G_SetAngles(ent, ent->currentAngles);
	}
#else
		if (ent->flags & FL_DROPPED_ITEM && g_remove_unused_weapons.integer
			&& ent->item
			&& ent->item->giType == IT_WEAPON
			&& ent->item->giType != IT_AMMO
			&& ent->item->giTag != WP_SABER)
		{
			//a dropped weapon item,
			G_RemoveWeaponEffect(ent);
		}
		return;
	}

	// get current position
	BG_EvaluateTrajectory(&ent->s.pos, level.time, origin);
#endif

	// trace a line from the previous position to the current position
	if (ent->clipmask)
	{
		mask = ent->clipmask;
	}
	else
	{
#ifdef SP_GAME
		mask = MASK_SOLID | CONTENTS_PLAYERCLIP; //shouldn't be able to get anywhere player can't
	}

	int ignore = ENTITYNUM_NONE;
	if (ent->owner)
	{
		ignore = ent->owner->s.number;
	}
	else if (ent->activator)
	{
		ignore = ent->activator->s.number;
	}
	gi.trace(&tr, ent->currentOrigin, ent->mins, ent->maxs, origin, ignore, mask, static_cast<EG2_Collision>(0), 0);
#else
		mask = MASK_PLAYERSOLID & ~CONTENTS_BODY; //MASK_SOLID;
	}
	trap->Trace(&tr, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, origin, ent->r.ownerNum, mask, qfalse, 0, 0);
#endif

	VectorCopy(tr.endpos, ent->SHR_currentOrigin);

	if (tr.startsolid)
	{
		tr.fraction = 0;
	}

	SHR_LinkEntity(ent); // FIXME: avoid this for stationary?

	// check think function
	G_RunThink(ent);

	if (tr.fraction == 1)
	{
#ifdef SP_GAME
		if (g_gravity->value <= 0)
		{
			if (ent->s.apos.trType != TR_LINEAR)
			{
				VectorCopy(ent->currentAngles, ent->s.apos.trBase);
				ent->s.apos.trType = TR_LINEAR;
				ent->s.apos.trDelta[1] = Q_flrand(-300, 300);
				ent->s.apos.trDelta[0] = Q_flrand(-10, 10);
				ent->s.apos.trDelta[2] = Q_flrand(-10, 10);
				ent->s.apos.trTime = level.time;
			}
		}
		//friction in zero-G
		if (!g_gravity->value)
		{
			constexpr float friction = 0.975f;
			VectorScale(ent->s.pos.trDelta, friction, ent->s.pos.trDelta);
			VectorCopy(ent->currentOrigin, ent->s.pos.trBase);
			ent->s.pos.trTime = level.time;
		}
#endif
		return;
	}

	// if it is in a nodrop volume, remove it
	const int contents = SHR_PointContents(ent->SHR_currentOrigin, -1);
	if (contents & CONTENTS_NODROP)
	{
#ifdef SP_GAME
		G_FreeEntity(ent);
		return;
	}

	if (!tr.startsolid)
	{
		G_BounceItem(ent, &tr);
	}
}

/*
================
ItemUse_Bacta

================
*/
void ItemUse_Bacta(gentity_t* ent)
{
	if (!ent || !ent->client)
	{
		return;
	}

	if (ent->health >= ent->client->ps.stats[STAT_MAX_HEALTH] || !ent->client->ps.inventory[INV_BACTA_CANISTER])
	{
		return;
	}

	ent->health += MAX_BACTA_HEAL_AMOUNT;

	if (ent->health > ent->client->ps.stats[STAT_MAX_HEALTH])
	{
		ent->health = ent->client->ps.stats[STAT_MAX_HEALTH];
	}

	ent->client->ps.inventory[INV_BACTA_CANISTER]--;

	if (!Q_stricmp("kyle", ent->client->clientInfo.customBasicSoundDir)
		|| !Q_stricmp("kyle2", ent->client->clientInfo.customBasicSoundDir)
		|| !Q_stricmp("Kyle_boss", ent->client->clientInfo.customBasicSoundDir)
		|| !Q_stricmp("KyleJK2", ent->client->clientInfo.customBasicSoundDir)
		|| !Q_stricmp("KyleJK2noforce", ent->client->clientInfo.customBasicSoundDir)
		|| !Q_stricmp("Kyle_JKA", ent->client->clientInfo.customBasicSoundDir)
		|| !Q_stricmp("Kyle_MOD", ent->client->clientInfo.customBasicSoundDir)
		|| !Q_stricmp("KylePlayer", ent->client->clientInfo.customBasicSoundDir)
		|| !Q_stricmp("md_kyle", ent->client->clientInfo.customBasicSoundDir)
		|| !Q_stricmp("md_kyle_df2_lvl1", ent->client->clientInfo.customBasicSoundDir)
		|| !Q_stricmp("md_kyle_df2_lvl2", ent->client->clientInfo.customBasicSoundDir)
		|| !Q_stricmp("md_kyle_df2_lvl3", ent->client->clientInfo.customBasicSoundDir)
		|| !Q_stricmp("md_kyle_df2_lvl4", ent->client->clientInfo.customBasicSoundDir)
		|| !Q_stricmp("md_kyle_df2_lvl5", ent->client->clientInfo.customBasicSoundDir)
		|| !Q_stricmp("md_kyle_df2_lvl6", ent->client->clientInfo.customBasicSoundDir)
		|| !Q_stricmp("md_kyle_alt", ent->client->clientInfo.customBasicSoundDir)
		|| !Q_stricmp("md_kyle_sj", ent->client->clientInfo.customBasicSoundDir)
		|| !Q_stricmp("md_kyle_jm", ent->client->clientInfo.customBasicSoundDir)
		|| !Q_stricmp("md_kyle_old", ent->client->clientInfo.customBasicSoundDir)
		|| !Q_stricmp("md_kyle_df2_coat", ent->client->clientInfo.customBasicSoundDir)
		|| !Q_stricmp("md_kyle_df2", ent->client->clientInfo.customBasicSoundDir)
		|| !Q_stricmp("md_kyle_df2ig", ent->client->clientInfo.customBasicSoundDir)
		|| !Q_stricmp("md_kyle_df2lowpoly", ent->client->clientInfo.customBasicSoundDir)
		|| !Q_stricmp("md_kyle_mots", ent->client->clientInfo.customBasicSoundDir)
		|| !Q_stricmp("md_kyle_emp", ent->client->clientInfo.customBasicSoundDir)
		|| !Q_stricmp("md_kyle_df1", ent->client->clientInfo.customBasicSoundDir)
		|| !Q_stricmp("md_kyle_officer", ent->client->clientInfo.customBasicSoundDir)
		|| !Q_stricmp("jedi_kyle", ent->client->clientInfo.customBasicSoundDir))
	{
		G_SoundOnEnt(ent, CHAN_VOICE, va("sound/weapons/force/heal%d.mp3", Q_irand(1, 4)));
	}
	else
	{
		G_SoundOnEnt(ent, CHAN_VOICE, va("sound/weapons/force/heal%d_%c.mp3", Q_irand(1, 4), g_sex->string[0]));
	}
	NPC_SetAnim(ent, SETANIM_TORSO, BOTH_FORCEHEAL_QUICK, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

	G_SoundOnEnt(ent, CHAN_ITEM, "sound/items/use_bacta2.wav");
}

constexpr auto CLOAK_TOGGLE_TIME = 1000;
extern void Self_CheckCloak(gentity_t* self);
extern void player_Decloak(gentity_t* self);

void ItemUse_UseCloak(gentity_t* ent)
{
#else
		if (ent->item && ent->item->giType == IT_TEAM)
		{
			Team_FreeEntity(ent);
		}
		else if (ent->genericValue15 == HI_SENTRY_GUN)
		{
			turret_free(ent);
		}
		else
		{
			G_FreeEntity(ent);
		}
		return;
	}

	G_BounceItem(ent, &tr);
}

void ItemUse_UseCloak(gentity_t* ent)
{
	assert(ent && ent->client);
#endif
	if (ent->client->cloakToggleTime >= level.time)
	{
		return;
	}

#ifdef SP_GAME
	if (!ent->client->ps.inventory[INV_CLOAK])
	{
		return;
	}

	if (ent->health <= 0 ||
		ent->client->ps.stats[STAT_HEALTH] <= 0 || ent->client->ps.pm_type == PM_DEAD)
	{
		//can't use it when dead under any circumstances.
		return;
	}

	if (ent->client->ps.cloakFuel <= 15)
	{
#else
	if (ent->health <= 0 ||
		ent->client->ps.stats[STAT_HEALTH] <= 0 ||
		ent->client->ps.eFlags & EF_DEAD ||
		ent->client->ps.pm_type == PM_DEAD)
	{
		//can't use it when dead under any circumstances.
		return;
	}

	if (!ent->client->ps.powerups[PW_CLOAKED] &&
		ent->client->ps.cloakFuel < 5)
	{
#endif
		//too low on fuel to start it up
		return;
	}

	if (ent->client->ps.powerups[PW_CLOAKED])
	{
		//decloak
#ifdef SP_GAME
		player_Decloak(ent);
	}
	else
	{
		//cloak
		if (ent->client->ps.cloakFuel > 15)
		{
			//using cloak, drain force
			Self_CheckCloak(ent);
#else
		Jedi_Decloak(ent);
	}
	else
	{
		//cloak
		if (ent->client->ps.cloakFuel > 15)
		{
			//cloak
			if (ent->r.svFlags & SVF_BOT)
			{
				if (ent->health > 0
					&& ent->painDebounceTime < level.time
					&& !ent->client->ps.saberInFlight
					&& !PM_SaberInAttack(ent->client->ps.saberMove)
					&& ent->client->ps.fd.forceGripBeingGripped < level.time
					&& !(ent->client->ps.communicatingflags & 1 << CF_CLOAK_CHARGE_RESTRICTION))
				{
					Jedi_Cloak(ent);
				}
			}
			else
			{
				player_Cloak(ent);
			}
#endif
		}
	}

	ent->client->cloakToggleTime = level.time + CLOAK_TOGGLE_TIME;
}

#ifdef SP_GAME
constexpr auto JETPACK_TOGGLE_TIME = 1000;

void Jetpack_Off(const gentity_t* ent)
{
	//create effects?
	assert(ent && ent->client);

	if (!ent || !ent->client)
		return;

	if (!ent->client->jetPackOn)
	{
		//already off
		return;
	}

	ent->client->jetPackOn = qfalse;
}

constexpr float JETPACK_IGNITE_THRUST = 300.0f;

void Jetpack_On(const gentity_t* ent)
{
	//create effects?
	assert(ent && ent->client);

	if (ent->client->jetPackOn)
	{
		//aready on
		return;
	}

	ent->client->jetPackOn = qtrue;

	// upward thrust on ignition (as MD): the jetpack kicks in with a jolt instead of just stopping the fall
	if (ent->client->ps.velocity[2] < JETPACK_IGNITE_THRUST)
	{
		ent->client->ps.velocity[2] = JETPACK_IGNITE_THRUST;
	}
}

void ItemUse_Jetpack(const gentity_t* ent)
{
#else
void ItemUse_Jetpack(gentity_t* ent)
{
#endif
	assert(ent && ent->client);

	if (ent->client->jetPackToggleTime >= level.time)
	{
		return;
	}

#ifdef SP_GAME
	if (PM_InLedgeMove(ent->client->ps.legsAnim))
	{
		//No while hanging!
		return;
	}

	if (ent->health <= 0 ||
		ent->client->ps.stats[STAT_HEALTH] <= 0 || ent->client->ps.pm_type == PM_DEAD)
	{
#else
	if (ent->health <= 0 ||
		ent->client->ps.stats[STAT_HEALTH] <= 0 ||
		ent->client->ps.eFlags & EF_DEAD ||
		ent->client->ps.pm_type == PM_DEAD)
	{
#endif
		//can't use it when dead under any circumstances.
		return;
	}

	if (!ent->client->jetPackOn && ent->client->ps.jetpackFuel < 5)
	{
		//too low on fuel to start it up
		return;
	}

	if (ent->client->jetPackOn)
	{
		Jetpack_Off(ent);
	}
	else
	{
#ifdef SP_GAME
		if (ent->client->ps.jetpackFuel > 5)
		{
			Jetpack_On(ent);
		}
	}
#else
		Jetpack_On(ent);
	}
#endif

	ent->client->jetPackToggleTime = level.time + JETPACK_TOGGLE_TIME;
}

#ifdef SP_GAME
/////////////////////////////////////////////////////////////////////////////////////////
constexpr auto TURN_ON = 0x00000000;
constexpr auto TURN_OFF = 0x00000100;

constexpr auto BARRIER_TOGGLE_TIME = 1000;
constexpr auto SHIELD_HEALTH_DEC = 10;

static qhandle_t shieldLoopSound = 0;
static qhandle_t shieldActivateSound = 0;
static qhandle_t shieldDeactivateSound = 0;
static qhandle_t DekashieldActivateSound = 0;
static qhandle_t DekashieldDeactivateSound = 0;

static qboolean he_has_gun(const gentity_t* ent)
{
	switch (ent->s.weapon)
	{
	case WP_MELEE:
	case WP_BLASTER_PISTOL:
	case WP_BLASTER:
	case WP_DISRUPTOR:
	case WP_BOWCASTER:
	case WP_REPEATER:
	case WP_Z6_ROTARY_CANNON:
	case WP_DEMP2:
	case WP_FLECHETTE:
	case WP_ROCKET_LAUNCHER:
	case WP_THERMAL:
	case WP_TRIP_MINE:
	case WP_DET_PACK:
	case WP_CONCUSSION:
	case WP_STUN_BATON:
	case WP_BRYAR_PISTOL:
	case WP_TUSKEN_RIFLE:
	case WP_SBD_PISTOL:
	case WP_DROIDEKA:
		return qtrue;
	default:;
	}
	return qfalse;
}

qboolean HeIsJedi(const gentity_t* ent)
{
	if (!ent || !ent->client)
	{
		return qfalse;
	}
	switch (ent->client->NPC_class)
	{
	case CLASS_SITHLORD:
	case CLASS_DESANN:
	case CLASS_VADER:
	case CLASS_JEDI:
	case CLASS_KYLE:
	case CLASS_LUKE:
	case CLASS_MORGANKATARN:
	case CLASS_REBORN:
	case CLASS_SHADOWTROOPER:
	case CLASS_TAVION:
	case CLASS_ALORA:
	case CLASS_YODA:
		// Is Jedi...
		return qtrue;
	default:
		// NOT Jedi...
		break;
	}

	return qfalse;
}

qboolean droideka_npc(const gentity_t* ent)
{
	if (!ent || !ent->client)
	{
		return qfalse;
	}

	if (ent->NPC
		&& ent->client->NPC_class == CLASS_DROIDEKA
		&& ent->s.weapon == WP_DROIDEKA
		&& ent->s.clientNum >= MAX_CLIENTS
		&& !G_ControlledByPlayer(ent))
	{
		return qtrue;
	}
	return qfalse;
}

void RemoveBarrier(gentity_t* ent)
{
	static qboolean registered = qfalse;

	if (!registered)
	{
		shieldDeactivateSound = G_SoundIndex("sound/barrier/barrier_off.mp3");
		DekashieldDeactivateSound = G_SoundIndex("sound/chars/droideka/shieldoff.mp3");
		registered = qtrue;
	}

	if (droideka_npc(ent))
	{
		return;
	}

	if (ent && ent->client)
	{
		if (ent->client->ps.powerups[PW_GALAK_SHIELD])
		{
			ent->s.loopSound = 0;
			ent->client->ps.powerups[PW_GALAK_SHIELD] = 0; //temp, for effect
			ent->flags &= ~FL_SHIELDED; //no more reflections
			if (ent->client->NPC_class == CLASS_DROIDEKA && ent->s.weapon == WP_DROIDEKA)
			{
				G_AddEvent(ent, EV_GENERAL_SOUND, DekashieldDeactivateSound);
				gi.G2API_SetSurfaceOnOff(&ent->ghoul2[ent->playerModel], "force_shield", TURN_OFF);
			}
			else
			{
				G_AddEvent(ent, EV_GENERAL_SOUND, shieldDeactivateSound);
				gi.G2API_SetSurfaceOnOff(&ent->ghoul2[ent->playerModel], "torso_shield_off", TURN_OFF);

				NPC_SetAnim(ent, SETANIM_TORSO, BOTH_FORCE_DRAIN_RELEASE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
		}
	}
}

void TurnBarrierOff(gentity_t* ent)
{
	if (droideka_npc(ent))
	{
		return;
	}

	ent->client->ps.powerups[PW_GALAK_SHIELD] = 0; //temp, for effect
	ent->flags &= ~FL_SHIELDED; //no more reflections
	if (ent->client->NPC_class == CLASS_DROIDEKA && ent->s.weapon == WP_DROIDEKA)
	{
		gi.G2API_SetSurfaceOnOff(&ent->ghoul2[ent->playerModel], "force_shield", TURN_OFF);
	}
	else
	{
		gi.G2API_SetSurfaceOnOff(&ent->ghoul2[ent->playerModel], "torso_shield_off", TURN_OFF);
	}
}

static void TurnBarrierON(gentity_t* ent)
{
	static qboolean registered = qfalse;

	if (!registered)
	{
		shieldLoopSound = G_SoundIndex("sound/barrier/barrier_loop.wav");
		registered = qtrue;
	}
	if (droideka_npc(ent))
	{
		return;
	}

	ent->client->ps.powerups[PW_GALAK_SHIELD] = Q3_INFINITE;
	ent->flags |= FL_SHIELDED; //reflect normal shots
	gi.G2API_SetSurfaceOnOff(&ent->ghoul2[ent->playerModel], "force_shield", TURN_ON);
	ent->s.loopSound = shieldLoopSound;
}

void barrier_update(gentity_t* ent);
static void PlaceBarrier(gentity_t* ent)
{
	static qboolean registered = qfalse;

	if (!registered)
	{
		shieldLoopSound = G_SoundIndex("sound/barrier/barrier_loop.wav");
		shieldActivateSound = G_SoundIndex("sound/barrier/barrier_on.mp3");
		DekashieldActivateSound = G_SoundIndex("sound/chars/droideka/shieldon.mp3");
		registered = qtrue;
	}
	if (droideka_npc(ent))
	{
		return;
	}

	if (ent && ent->client)
	{
		if (!ent->client->ps.powerups[PW_GALAK_SHIELD])
		{
			ent->client->ps.powerups[PW_GALAK_SHIELD] = Q3_INFINITE;
			ent->client->ps.BarrierFuel -= 15;
			ent->flags |= FL_SHIELDED; //reflect normal shots
			ent->fx_time = level.time;

			if (ent->client->NPC_class == CLASS_DROIDEKA && ent->s.weapon == WP_DROIDEKA)
			{
				gi.G2API_SetSurfaceOnOff(&ent->ghoul2[ent->playerModel], "force_shield", TURN_ON);
				G_AddEvent(ent, EV_GENERAL_SOUND, DekashieldActivateSound);
				barrier_update(ent);
			}
			else
			{
				gi.G2API_SetSurfaceOnOff(&ent->ghoul2[ent->playerModel], "torso_shield_off", TURN_ON);

				NPC_SetAnim(ent, SETANIM_TORSO, BOTH_ATTACK11, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				G_AddEvent(ent, EV_GENERAL_SOUND, shieldActivateSound);
			}
		}
		ent->s.loopSound = shieldLoopSound;
	}
}

void Ent_CheckBarrierIsAllowed(gentity_t* ent)
{
	if (ent && ent->client)
	{
		if (ent->health <= 0 ||
			!he_has_gun(ent) ||
			ent->client->ps.eFlags & EF_FORCE_GRIPPED ||
			ent->client->ps.eFlags & EF_FORCE_DRAINED ||
			ent->client->ps.eFlags & EF_FORCE_GRASPED ||
			ent->painDebounceTime > level.time)
		{
			RemoveBarrier(ent);
		}
		else if (ent->health > 0
			&& he_has_gun(ent)
			&& !(ent->client->ps.eFlags & EF_FORCE_GRIPPED)
			&& !(ent->client->ps.eFlags & EF_FORCE_DRAINED)
			&& !(ent->client->ps.eFlags & EF_FORCE_GRASPED)
			&& ent->painDebounceTime < level.time)
		{
			PlaceBarrier(ent);
		}
	}
}

void Ent_CheckBarrierIsAllowed_WithSaber(gentity_t* ent)
{
	if (ent && ent->client)
	{
		if (ent->client->ps.SaberActive())
		{
			RemoveBarrier(ent);
		}
		if (ent->health <= 0 ||
			ent->client->ps.eFlags & EF_FORCE_GRIPPED ||
			ent->client->ps.eFlags & EF_FORCE_DRAINED ||
			ent->client->ps.eFlags & EF_FORCE_GRASPED ||
			ent->painDebounceTime > level.time)
		{
			RemoveBarrier(ent);
		}
		else if (ent->health > 0
			&& !(ent->client->ps.eFlags & EF_FORCE_GRIPPED)
			&& !(ent->client->ps.eFlags & EF_FORCE_DRAINED)
			&& !(ent->client->ps.eFlags & EF_FORCE_GRASPED)
			&& ent->painDebounceTime < level.time)
		{
			PlaceBarrier(ent);
		}
	}
}

void ItemUse_Barrier(gentity_t* ent)
{
	if (!he_has_gun(ent))
	{
		return;
	}

	if (ent->client->BarrierToggleTime >= level.time)
	{
		return;
	}

	if (!ent->client->ps.inventory[INV_BARRIER])
	{
		return;
	}

	if (ent->health <= 0 || in_camera ||
		ent->client->ps.stats[STAT_HEALTH] <= 0 || ent->client->ps.pm_type == PM_DEAD)
	{
		//can't use it when dead under any circumstances.
		return;
	}

	if (ent->client->ps.BarrierFuel <= 15)
	{
		//too low on fuel to start it up
		return;
	}

	if (ent->client->ps.powerups[PW_GALAK_SHIELD] || ent->flags & FL_SHIELDED)
	{
		//decloak
		RemoveBarrier(ent);
	}
	else
	{
		//cloak
		if (ent->client->ps.BarrierFuel > 15)
		{
			Ent_CheckBarrierIsAllowed(ent);
		}
	}

	ent->client->BarrierToggleTime = level.time + BARRIER_TOGGLE_TIME;
}

void ItemUse_Barrier_with_saber(gentity_t* ent)
{
	if (ent->client->BarrierToggleTime >= level.time)
	{
		return;
	}

	if (!ent->client->ps.inventory[INV_BARRIER])
	{
		return;
	}

	if (ent->health <= 0 || in_camera ||
		ent->client->ps.stats[STAT_HEALTH] <= 0 || ent->client->ps.pm_type == PM_DEAD)
	{
		//can't use it when dead under any circumstances.
		return;
	}

	if (ent->client->ps.BarrierFuel <= 15)
	{
		//too low on fuel to start it up
		return;
	}
	if (ent->client->ps.BarrierFuel > 15)
	{
		Ent_CheckBarrierIsAllowed_WithSaber(ent);
	}

	ent->client->BarrierToggleTime = level.time + BARRIER_TOGGLE_TIME;
}

extern void G_KnockOver(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, const qboolean breakSaberLock);
static void barrier_push_ent(gentity_t* ent, gentity_t* pushed, vec3_t smack_dir)
{
	G_Damage(pushed, ent, ent, smack_dir, ent->currentOrigin, (g_spskill->integer + 1) * Q_irand(5, 10), DAMAGE_EXTRA_KNOCKBACK, MOD_ELECTROCUTE);
	//G_Throw(pushed, smack_dir, 10);
	G_KnockOver(pushed, ent, smack_dir, 25, qfalse);

	// Make Em Electric
	//------------------
	pushed->s.powerups |= 1 << PW_SHOCKED;
	if (pushed->client)
	{
		pushed->client->ps.powerups[PW_SHOCKED] = level.time + 3000;
	}
}

constexpr auto DROIDEKA_SHIELD_SIZE = 75;
static void barrier_shield_push_radius_ents(gentity_t* ent)
{
	gentity_t* radius_ents[128] = {};
	constexpr float radius = DROIDEKA_SHIELD_SIZE;
	vec3_t mins{}, maxs{};

	for (int i = 0; i < 3; i++)
	{
		mins[i] = ent->currentOrigin[i] - radius;
		maxs[i] = ent->currentOrigin[i] + radius;
	}

	const int num_ents = gi.EntitiesInBox(mins, maxs, radius_ents, 128);
	for (int ent_index = 0; ent_index < num_ents; ent_index++)
	{
		vec3_t smack_dir = {};
		// Only Clients
		//--------------
		if (!radius_ents[ent_index] || !radius_ents[ent_index]->client)
		{
			continue;
		}

		// Don't Push Away Other Assassin Droids
		//---------------------------------------
		if (radius_ents[ent_index]->client->NPC_class == ent->client->NPC_class)
		{
			continue;
		}

		// Should Have Already Pushed The Enemy If He Touched Us
		//-------------------------------------------------------
		if (ent->enemy && ent->enemy->touchedByPlayer == ent->enemy && radius_ents[ent_index] == ent->enemy)
		{
			continue;
		}

		// Do The Vector Distance Test
		//-----------------------------
		VectorSubtract(radius_ents[ent_index]->currentOrigin, ent->currentOrigin, smack_dir);
		const float smack_dist = VectorNormalize(smack_dir);
		if (smack_dist < radius)
		{
			barrier_push_ent(ent, radius_ents[ent_index], smack_dir);
		}
	}
}

void barrier_update(gentity_t* ent)
{
	// Shields Go When You Die
	//-------------------------
	if (ent->health <= 0)
	{
		if (ent->client->ps.powerups[PW_GALAK_SHIELD])
		{
			//decloak
			RemoveBarrier(ent);
		}
		return;
	}

	if (ent->client->ps.powerups[PW_GALAK_SHIELD])
	{
		barrier_shield_push_radius_ents(ent);
	}
}
/*
==========================================================================================
MP map entities in SP (2026-12-03)

An MP map loaded in SP spawned none of these ("is not a spawn function"). They now work as
in their MP modes (the gametype-only ones, info_jedimaster_start, CTF / siege, are dropped
quietly by G_CallSpawn instead):
  misc_holocron              - carry it for its power at level 3, dropped on death, returns to its spot
  item_force_enlighten_light - 25 s of every light / neutral power at level 3 (light side users)
  item_force_enlighten_dark  - 25 s of every dark / neutral power at level 3 (dark side users)
  item_force_boon            - 25 s of half force drain and faster regeneration
  item_ysalimari             - 25 s with no force: can't use it and can't be hit by it
  item_shield                - the MP portable force field wall, a new inventory item (INV_SHIELDWALL)
  item_medpac                - the bacta canister (MP's medpac is the same carried heal)

The boosts are added on top of the SP levels and taken off again: G_MPPowerupsUpdate (every
client frame) keeps the real levels in the gclient and puts them back when the boost ends,
before a save is written (WriteLevel) and on a load (the boosts are game-only, not saved).
==========================================================================================
*/

#define MP_POWERUP_DURATION		25000	// MP: the item quantity, 25 seconds
#define MP_POWERUP_RESPAWN		120000	// MP RESPAWN_POWERUP
#define MP_HOLDABLE_RESPAWN		60000	// MP RESPAWN_HOLDABLE
#define MP_HOLOCRON_RETURN		30000	// MP HOLOCRON_RESPAWN_TIME
#define MP_HOLOCRON_MAX_CARRY	3		// MP g_maxHolocronCarry

enum
{
	MPPU_NONE,
	MPPU_ENLIGHTEN_LIGHT,
	MPPU_ENLIGHTEN_DARK,
	MPPU_BOON,
	MPPU_YSALAMIRI,
	MPPU_SHIELD
};

// MP holocron "count" (the MP force power numbers) -> model; the cgame draws the carried ones
extern const char* const g_mpHolocronModels[MP_NUM_HOLOCRONS];
const char* const g_mpHolocronModels[MP_NUM_HOLOCRONS] =
{
	"models/map_objects/mp/lt_heal.md3", //FP_HEAL
	"models/map_objects/mp/force_jump.md3", //FP_LEVITATION
	"models/map_objects/mp/force_speed.md3", //FP_SPEED
	"models/map_objects/mp/force_push.md3", //FP_PUSH
	"models/map_objects/mp/force_pull.md3", //FP_PULL
	"models/map_objects/mp/lt_telepathy.md3", //FP_TELEPATHY
	"models/map_objects/mp/dk_grip.md3", //FP_GRIP
	"models/map_objects/mp/dk_lightning.md3", //FP_LIGHTNING
	"models/map_objects/mp/dk_rage.md3", //FP_RAGE
	"models/map_objects/mp/lt_protect.md3", //FP_PROTECT
	"models/map_objects/mp/lt_absorb.md3", //FP_ABSORB
	"models/map_objects/mp/lt_healother.md3", //FP_TEAM_HEAL
	"models/map_objects/mp/dk_powerother.md3", //FP_TEAM_FORCE
	"models/map_objects/mp/dk_drain.md3", //FP_DRAIN
	"models/map_objects/mp/force_sight.md3", //FP_SEE
	"models/map_objects/mp/saber_attack.md3", //FP_SABER_OFFENSE
	"models/map_objects/mp/saber_defend.md3", //FP_SABER_DEFENSE
	"models/map_objects/mp/saber_throw.md3" //FP_SABERTHROW
};

// the MP power numbers in SP's order (SP has no team heal / team force: they give heal / drain)
static const int mpToSPForcePower[MP_NUM_HOLOCRONS] =
{
	FP_HEAL, FP_LEVITATION, FP_SPEED, FP_PUSH, FP_PULL, FP_TELEPATHY, FP_GRIP, FP_LIGHTNING,
	FP_RAGE, FP_PROTECT, FP_ABSORB, FP_HEAL, FP_DRAIN, FP_DRAIN, FP_SEE,
	FP_SABER_OFFENSE, FP_SABER_DEFENSE, FP_SABERTHROW
};

extern int force_power_dark_light[NUM_FORCE_POWERS];
extern void WP_ForcePowerStop(gentity_t* self, forcePowers_t force_power);
extern void G_Knockdown(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength,
	qboolean breakSaberLock);
extern void G_Throw(gentity_t* targ, const vec3_t new_dir, float push);

void G_MPPowerupsClear(gclient_t* cl)
{
	if (!cl)
	{
		return;
	}
	cl->mpEnlightenTime = 0;
	cl->mpEnlightenSide = 0;
	cl->mpBoonTime = 0;
	cl->mpYsalTime = 0;
	memset(cl->mpHolocronsCarried, 0, sizeof cl->mpHolocronsCarried);
	cl->mpBoostActive = qfalse;
	cl->mpBaseKnown = 0;
	cl->mpAppliedKnown = 0;
	memset(cl->mpBaseLevel, 0, sizeof cl->mpBaseLevel);
	memset(cl->mpAppliedLevel, 0, sizeof cl->mpAppliedLevel);
}

qboolean G_MPHasYsalamiri(const gentity_t* ent)
{
	return ent && ent->client && ent->client->mpYsalTime > level.time ? qtrue : qfalse;
}

qboolean G_MPHasBoon(const gentity_t* ent)
{
	return ent && ent->client && ent->client->mpBoonTime > level.time ? qtrue : qfalse;
}

// a level the boost did not set is a real change (a level up, a script): keep it as the real level
static void G_MPAdoptChanges(gclient_t* cl)
{
	for (int i = 0; i < NUM_FORCE_POWERS; i++)
	{
		if (cl->ps.forcePowerLevel[i] != cl->mpAppliedLevel[i])
		{
			cl->mpBaseLevel[i] = cl->ps.forcePowerLevel[i];
		}
	}
	const int added = cl->ps.forcePowersKnown & ~cl->mpAppliedKnown;
	const int removed = cl->mpAppliedKnown & ~cl->ps.forcePowersKnown;
	cl->mpBaseKnown = (cl->mpBaseKnown | added) & ~removed;
}

static void G_MPRestoreBase(gentity_t* ent)
{
	gclient_t* cl = ent->client;

	if (!cl->mpBoostActive)
	{
		return;
	}
	G_MPAdoptChanges(cl);
	for (int i = 0; i < NUM_FORCE_POWERS; i++)
	{
		cl->ps.forcePowerLevel[i] = cl->mpBaseLevel[i];
	}
	cl->ps.forcePowersKnown = cl->mpBaseKnown;
	cl->mpBoostActive = qfalse;

	// a power it no longer has stops
	for (int i = 0; i < NUM_FORCE_POWERS; i++)
	{
		if (cl->ps.forcePowersActive & 1 << i
			&& (cl->ps.forcePowerLevel[i] <= 0 || !(cl->ps.forcePowersKnown & 1 << i)))
		{
			WP_ForcePowerStop(ent, static_cast<forcePowers_t>(i));
		}
	}
}

// the real levels back on every client, before a save is written (the boost goes back on next frame)
void G_MPPowerupsRestoreAll()
{
	for (int i = 0; i < globals.num_entities; i++)
	{
		gentity_t* ent = &g_entities[i];

		if (ent->inuse && ent->client)
		{
			G_MPRestoreBase(ent);
		}
	}
}

static int G_MPForceSide(const gclient_t* cl)
{
	int light = 0, dark = 0;

	for (int i = 0; i < NUM_FORCE_POWERS; i++)
	{
		if (!(cl->ps.forcePowersKnown & 1 << i))
		{
			continue;
		}
		const int lvl = cl->mpBoostActive ? cl->mpBaseLevel[i] : cl->ps.forcePowerLevel[i];
		if (force_power_dark_light[i] == FORCE_LIGHTSIDE)
		{
			light += lvl;
		}
		else if (force_power_dark_light[i] == FORCE_DARKSIDE)
		{
			dark += lvl;
		}
	}
	if (light > dark)
	{
		return FORCE_LIGHTSIDE;
	}
	if (dark > light)
	{
		return FORCE_DARKSIDE;
	}
	return 0; // no side yet: either enlightenment
}

// called every client frame (WP_ForcePowersUpdate)
void G_MPPowerupsUpdate(gentity_t* ent)
{
	if (!ent || !ent->client)
	{
		return;
	}
	gclient_t* cl = ent->client;

	if (ent->health <= 0)
	{
		// dead: the powerups go (the holocrons drop from their own think)
		G_MPRestoreBase(ent);
		cl->mpEnlightenTime = cl->mpBoonTime = cl->mpYsalTime = 0;
		return;
	}

	if (cl->mpEnlightenTime && cl->mpEnlightenTime <= level.time)
	{
		cl->mpEnlightenTime = 0;
	}
	if (cl->mpBoonTime && cl->mpBoonTime <= level.time)
	{
		cl->mpBoonTime = 0;
	}
	if (cl->mpYsalTime && cl->mpYsalTime <= level.time)
	{
		cl->mpYsalTime = 0;
	}

	int desired[NUM_FORCE_POWERS] = {};
	qboolean any = qfalse;

	if (cl->mpYsalTime)
	{
		// MP: the ysalamiri stops every power but jumping
		for (int i = 0; i < NUM_FORCE_POWERS; i++)
		{
			if (i != FP_LEVITATION && cl->ps.forcePowersActive & 1 << i)
			{
				WP_ForcePowerStop(ent, static_cast<forcePowers_t>(i));
			}
		}
	}
	else
	{
		if (cl->mpEnlightenTime)
		{
			for (int i = 0; i < MP_NUM_HOLOCRONS; i++)
			{
				const int fp = mpToSPForcePower[i];
				if (force_power_dark_light[fp] == 0 || force_power_dark_light[fp] == cl->mpEnlightenSide)
				{
					desired[fp] = FORCE_LEVEL_3;
					any = qtrue;
				}
			}
		}
		for (int i = 0; i < MP_NUM_HOLOCRONS; i++)
		{
			if (cl->mpHolocronsCarried[i])
			{
				desired[mpToSPForcePower[i]] = FORCE_LEVEL_3;
				any = qtrue;
			}
		}
	}

	if (!any)
	{
		G_MPRestoreBase(ent);
		return;
	}

	if (!cl->mpBoostActive)
	{
		for (int i = 0; i < NUM_FORCE_POWERS; i++)
		{
			cl->mpBaseLevel[i] = cl->ps.forcePowerLevel[i];
		}
		cl->mpBaseKnown = cl->ps.forcePowersKnown;
		cl->mpBoostActive = qtrue;
	}
	else
	{
		G_MPAdoptChanges(cl);
	}

	int known = cl->mpBaseKnown;
	for (int i = 0; i < NUM_FORCE_POWERS; i++)
	{
		int lvl = cl->mpBaseLevel[i];
		if (desired[i] > lvl)
		{
			lvl = desired[i];
		}
		if (desired[i] > 0)
		{
			known |= 1 << i;
		}
		cl->ps.forcePowerLevel[i] = cl->mpAppliedLevel[i] = lvl;
	}
	// a power the boost takes away again stops
	for (int i = 0; i < NUM_FORCE_POWERS; i++)
	{
		if (cl->ps.forcePowersActive & 1 << i && !(known & 1 << i))
		{
			WP_ForcePowerStop(ent, static_cast<forcePowers_t>(i));
		}
	}
	cl->ps.forcePowersKnown = cl->mpAppliedKnown = known;
}

static void G_MPCenterPrint(const gentity_t* other, const char* msg)
{
	if (other && other->s.number == 0)
	{
		gi.SendServerCommand(0, "cp \"%s\"", msg);
	}
}

// the player, or an NPC that can use the force (stormtroopers don't pick up holocrons)
static qboolean G_MPForceUser(const gentity_t* other)
{
	if (!other || !other->client || other->health <= 0)
	{
		return qfalse;
	}
	if (other->s.number == 0)
	{
		return qtrue;
	}
	if (other->client->NPC_class == CLASS_VEHICLE)
	{
		return qfalse;
	}
	return other->client->ps.forcePowersKnown ? qtrue : qfalse;
}

static void G_MPHide(gentity_t* ent)
{
	ent->svFlags |= SVF_NOCLIENT;
	ent->s.eFlags |= EF_NODRAW;
	ent->contents = 0;
	gi.linkentity(ent);
}

static void G_MPShow(gentity_t* ent)
{
	ent->svFlags &= ~SVF_NOCLIENT;
	ent->s.eFlags &= ~EF_NODRAW;
	ent->contents = CONTENTS_TRIGGER;
	gi.linkentity(ent);
}

static void G_MPSpin(gentity_t* ent, const float yawSpeed)
{
	VectorCopy(ent->s.angles, ent->s.apos.trBase);
	ent->s.apos.trType = TR_LINEAR;
	ent->s.apos.trTime = level.time;
	VectorClear(ent->s.apos.trDelta);
	ent->s.apos.trDelta[YAW] = yawSpeed;
}

// put an entity on the floor below origin (MP items/holocrons drop to the floor); qfalse if there is none
static qboolean G_MPDropToFloor(gentity_t* ent, const vec3_t origin, const float raise)
{
	trace_t tr;
	vec3_t start, dest;

	VectorCopy(origin, start);
	start[2] += 1;
	VectorCopy(origin, dest);
	dest[2] -= 2048;
	gi.trace(&tr, start, ent->mins, ent->maxs, dest, ent->s.number, MASK_SOLID, G2_NOCOLLIDE, 0);
	if (tr.allsolid || tr.fraction >= 1.0f)
	{
		return qfalse;
	}
	tr.endpos[2] += raise;
	G_SetOrigin(ent, tr.endpos);
	return qtrue;
}

// MP HolocronPopOut: out of the dead carrier in a random direction, onto the floor
static void G_MPPopOut(gentity_t* ent, const vec3_t from, const int returnTime)
{
	trace_t tr;
	vec3_t start, end;

	VectorCopy(from, start);
	start[2] += 24;
	VectorCopy(start, end);
	end[0] += Q_irand(0, 1) ? Q_irand(24, 64) : -Q_irand(24, 64);
	end[1] += Q_irand(0, 1) ? Q_irand(24, 64) : -Q_irand(24, 64);
	gi.trace(&tr, start, ent->mins, ent->maxs, end, ent->s.number, MASK_SOLID, G2_NOCOLLIDE, 0);
	if (tr.startsolid || tr.allsolid)
	{
		VectorCopy(from, tr.endpos);
	}

	G_MPShow(ent);
	if (!G_MPDropToFloor(ent, tr.endpos, 0))
	{
		// fell into a pit: straight back to its spot
		G_SetOrigin(ent, ent->pos1);
		ent->painDebounceTime = 0;
	}
	else
	{
		ent->painDebounceTime = level.time + returnTime;
	}
	G_MPSpin(ent, 90);
	gi.linkentity(ent);
}

static void G_MPReturnHome(gentity_t* ent)
{
	ent->enemy = nullptr;
	ent->painDebounceTime = 0;
	G_SetOrigin(ent, ent->pos1);
	G_MPShow(ent);
	G_MPSpin(ent, 90);
}

/*
------------------------------------------
Enlightenment / boon / ysalamiri / shield pickups
------------------------------------------
*/
void G_MPPickupThink(gentity_t* ent)
{
	// respawn
	G_MPShow(ent);
	G_MPSpin(ent, 90);
	ent->e_ThinkFunc = thinkF_NULL;
	ent->nextthink = 0;
}

void G_MPPickupTouch(gentity_t* ent, gentity_t* other, trace_t* trace)
{
	if (ent->svFlags & SVF_NOCLIENT || !other || !other->client || other->health <= 0)
	{
		return;
	}
	gclient_t* cl = other->client;
	const char* snd = nullptr;
	int respawn = MP_POWERUP_RESPAWN;

	switch (ent->count)
	{
	case MPPU_ENLIGHTEN_LIGHT:
	case MPPU_ENLIGHTEN_DARK:
	{
		if (!G_MPForceUser(other) || cl->mpYsalTime)
		{
			return;
		}
		const int want = ent->count == MPPU_ENLIGHTEN_LIGHT ? FORCE_LIGHTSIDE : FORCE_DARKSIDE;
		const int side = G_MPForceSide(cl);
		if (side && side != want)
		{
			// MP: only your own side's enlightenment
			return;
		}
		cl->mpEnlightenTime = level.time + MP_POWERUP_DURATION;
		cl->mpEnlightenSide = want;
		snd = "sound/player/enlightenment.wav";
		G_MPCenterPrint(other, want == FORCE_LIGHTSIDE ? "Force Enlightenment" : "Force Endarkenment");
		break;
	}
	case MPPU_BOON:
		if (!G_MPForceUser(other) || cl->mpYsalTime)
		{
			return;
		}
		cl->mpBoonTime = level.time + MP_POWERUP_DURATION;
		snd = "sound/player/boon.wav";
		G_MPCenterPrint(other, "Force Boon");
		break;
	case MPPU_YSALAMIRI:
		if (other->s.number != 0 && !other->NPC)
		{
			return;
		}
		// MP: the ysalamiri ends enlightenment and boon
		cl->mpYsalTime = level.time + MP_POWERUP_DURATION;
		cl->mpEnlightenTime = 0;
		cl->mpBoonTime = 0;
		snd = "sound/player/ysalimari.wav";
		G_MPCenterPrint(other, "Ysalamiri");
		break;
	case MPPU_SHIELD:
		if (other->s.number != 0 || cl->ps.inventory[INV_SHIELDWALL] > 0)
		{
			// MP: one carried at a time
			return;
		}
		cl->ps.inventory[INV_SHIELDWALL] = 1;
		cl->ps.stats[STAT_ITEMS] |= 1 << INV_SHIELDWALL;
		snd = "sound/weapons/w_pkup.wav";
		respawn = MP_HOLDABLE_RESPAWN;
		G_MPCenterPrint(other, "Portable Shield");
		break;
	default:
		return;
	}

	if (snd)
	{
		G_SoundOnEnt(other, CHAN_ITEM, snd);
	}
	G_MPHide(ent);
	ent->e_ThinkFunc = thinkF_G_MPPickupThink;
	ent->nextthink = level.time + respawn;
}

static void SP_MPPickup(gentity_t* ent, const int type, const char* model)
{
	ent->count = type;
	VectorSet(ent->mins, -16, -16, -16);
	VectorSet(ent->maxs, 16, 16, 16);
	if (!(ent->spawnflags & 1))
	{
		// MP ITMSF_SUSPEND (1) floats, everything else sits on the floor
		G_MPDropToFloor(ent, ent->s.origin, 0);
	}
	else
	{
		G_SetOrigin(ent, ent->s.origin);
	}
	VectorCopy(ent->currentOrigin, ent->pos1);

	ent->s.eType = ET_GENERAL;
	ent->s.modelindex = G_ModelIndex(model);
	ent->s.radius = 30;
	ent->contents = CONTENTS_TRIGGER;
	ent->clipmask = 0;
	ent->e_TouchFunc = touchF_G_MPPickupTouch;
	G_MPSpin(ent, 90);
	gi.linkentity(ent);
}

void SP_item_force_enlighten_light(gentity_t* ent)
{
	SP_MPPickup(ent, MPPU_ENLIGHTEN_LIGHT, "models/map_objects/mp/jedi_enlightenment.md3");
	G_SoundIndex("sound/player/enlightenment.wav");
}

void SP_item_force_enlighten_dark(gentity_t* ent)
{
	SP_MPPickup(ent, MPPU_ENLIGHTEN_DARK, "models/map_objects/mp/dk_enlightenment.md3");
	G_SoundIndex("sound/player/enlightenment.wav");
}

void SP_item_force_boon(gentity_t* ent)
{
	SP_MPPickup(ent, MPPU_BOON, "models/map_objects/mp/force_boon.md3");
	G_SoundIndex("sound/player/boon.wav");
}

void SP_item_ysalimari(gentity_t* ent)
{
	SP_MPPickup(ent, MPPU_YSALAMIRI, "models/map_objects/mp/ysalimari.md3");
	G_SoundIndex("sound/player/ysalimari.wav");
}

void SP_item_shield(gentity_t* ent)
{
	SP_MPPickup(ent, MPPU_SHIELD, "models/map_objects/mp/shield.md3");
	G_SoundIndex("sound/movers/doors/forcefield_lp.wav");
	G_SoundIndex("sound/weapons/detpack/stick.wav");
	G_SoundIndex("sound/movers/doors/forcefield_on.wav");
	G_SoundIndex("sound/movers/doors/forcefield_off.wav");
	G_SoundIndex("sound/effects/bumpfield.wav");
}

void SP_item_medpac(gentity_t* ent)
{
	// MP's medpac is the carried bacta: the SP bacta canister pickup
	gitem_t* item = &bg_itemlist[ITM_BACTA_PICKUP];

	if (!item->classname)
	{
		G_FreeEntity(ent);
		return;
	}
	ent->classname = item->classname;
	G_SpawnItem(ent, item);
}

/*
------------------------------------------
misc_holocron
------------------------------------------
*/
static int G_MPHolocronsCarried(const gclient_t* cl, int* oldest)
{
	int n = 0, oldestTime = 0;

	*oldest = -1;
	for (int i = 0; i < MP_NUM_HOLOCRONS; i++)
	{
		if (cl->mpHolocronsCarried[i])
		{
			n++;
			if (*oldest == -1 || cl->mpHolocronsCarried[i] < oldestTime)
			{
				*oldest = i;
				oldestTime = cl->mpHolocronsCarried[i];
			}
		}
	}
	return n;
}

void G_MPHolocronTouch(gentity_t* ent, gentity_t* other, trace_t* trace)
{
	if (ent->enemy || ent->svFlags & SVF_NOCLIENT || !G_MPForceUser(other))
	{
		return;
	}
	gclient_t* cl = other->client;

	if (cl->mpHolocronsCarried[ent->count])
	{
		return;
	}
	if (ent->activator == other && ent->aimDebounceTime > level.time)
	{
		// MP holocronCantTouch: the one just dropped for carrying too many
		return;
	}

	int oldest;
	if (G_MPHolocronsCarried(cl, &oldest) >= MP_HOLOCRON_MAX_CARRY && oldest != -1)
	{
		// MP g_maxHolocronCarry: the oldest one drops (its think pops it out)
		cl->mpHolocronsCarried[oldest] = 0;
	}

	cl->mpHolocronsCarried[ent->count] = level.time;
	ent->enemy = other;
	ent->painDebounceTime = 0;
	G_MPHide(ent);
	G_SoundOnEnt(other, CHAN_ITEM, "sound/player/holocron.wav");
}

void G_MPHolocronThink(gentity_t* ent)
{
	ent->nextthink = level.time + 100;

	gentity_t* carrier = ent->enemy;
	if (carrier)
	{
		if (!carrier->inuse || !carrier->client)
		{
			G_MPReturnHome(ent);
			return;
		}
		if (carrier->health <= 0 || !carrier->client->mpHolocronsCarried[ent->count])
		{
			// MP: dropped when the carrier dies, or when it was pushed out by a newer one
			const qboolean pushedOut = carrier->health > 0 ? qtrue : qfalse;
			carrier->client->mpHolocronsCarried[ent->count] = 0;
			ent->enemy = nullptr;
			if (pushedOut)
			{
				ent->activator = carrier;
				ent->aimDebounceTime = level.time + 5000;
			}
			G_MPPopOut(ent, carrier->currentOrigin, MP_HOLOCRON_RETURN);
		}
		return;
	}

	if (ent->painDebounceTime && ent->painDebounceTime < level.time)
	{
		// MP HOLOCRON_RESPAWN_TIME: nobody took it, back to its spot
		G_MPReturnHome(ent);
	}
}

void SP_misc_holocron(gentity_t* ent)
{
	if (ent->count < 0 || ent->count >= MP_NUM_HOLOCRONS)
	{
		gi.Printf(S_COLOR_YELLOW "misc_holocron with a bad count %d @(%s)\n", ent->count, vtos(ent->s.origin));
		G_FreeEntity(ent);
		return;
	}

	VectorSet(ent->mins, -8, -8, -8);
	VectorSet(ent->maxs, 8, 8, 8);
	if (!G_MPDropToFloor(ent, ent->s.origin, 0))
	{
		G_SetOrigin(ent, ent->s.origin);
	}
	VectorCopy(ent->currentOrigin, ent->pos1);

	ent->s.eType = ET_GENERAL;
	ent->s.modelindex = G_ModelIndex(g_mpHolocronModels[ent->count]);
	ent->s.radius = 20;
	ent->contents = CONTENTS_TRIGGER;
	ent->clipmask = 0;
	ent->enemy = nullptr;
	ent->e_TouchFunc = touchF_G_MPHolocronTouch;
	ent->e_ThinkFunc = thinkF_G_MPHolocronThink;
	ent->nextthink = level.time + 100;
	G_MPSpin(ent, 90);
	G_SoundIndex("sound/player/holocron.wav");
	gi.linkentity(ent);
}

/*
------------------------------------------
The MP portable shield (item_shield -> INV_SHIELDWALL)
------------------------------------------
*/
#define SHIELD_HEALTH			250
#define SHIELD_HEALTH_DEC		10		// 25 seconds
#define MAX_SHIELD_HEIGHT		254
#define MAX_SHIELD_HALFWIDTH	255
#define SHIELD_HALFTHICKNESS	4
#define SHIELD_PLACEDIST		64

enum
{
	SHIELDST_CREATE,
	SHIELDST_ON,
	SHIELDST_TRYSOLID
};

static void G_MPShieldRemove(gentity_t* self)
{
	G_AddEvent(self, EV_GENERAL_SOUND, G_SoundIndex("sound/movers/doors/forcefield_off.wav"));
	self->s.loopSound = 0;
	self->contents = 0;
	self->takedamage = qfalse;
	self->s.eFlags |= EF_NODRAW;
	self->e_ThinkFunc = thinkF_G_FreeEntity;
	self->nextthink = level.time + 100;
	gi.linkentity(self);
}

static void G_MPShieldGoSolid(gentity_t* self)
{
	trace_t tr;

	self->health--;
	if (self->health <= 0)
	{
		G_MPShieldRemove(self);
		return;
	}

	gi.trace(&tr, self->currentOrigin, self->mins, self->maxs, self->currentOrigin, self->s.number, CONTENTS_BODY,
		G2_NOCOLLIDE, 0);
	if (tr.startsolid)
	{
		// someone in the way: try again shortly
		self->count = SHIELDST_TRYSOLID;
		self->nextthink = level.time + 200;
		return;
	}

	self->s.eFlags &= ~EF_NODRAW;
	self->contents = CONTENTS_SOLID;
	self->takedamage = qtrue;
	self->count = SHIELDST_ON;
	self->nextthink = level.time + 1000;
	gi.linkentity(self);

	G_AddEvent(self, EV_GENERAL_SOUND, G_SoundIndex("sound/movers/doors/forcefield_on.wav"));
	self->s.loopSound = G_SoundIndex("sound/movers/doors/forcefield_lp.wav");
}

static void G_MPShieldGoNotSolid(gentity_t* self)
{
	// let a friend through
	self->contents = 0;
	self->s.eFlags |= EF_NODRAW;
	self->takedamage = qfalse;
	self->count = SHIELDST_TRYSOLID;
	self->nextthink = level.time + 200;
	gi.linkentity(self);

	G_AddEvent(self, EV_GENERAL_SOUND, G_SoundIndex("sound/movers/doors/forcefield_off.wav"));
	self->s.loopSound = 0;
}

static void G_MPShieldCreate(gentity_t* ent)
{
	trace_t tr;
	vec3_t mins, maxs, end, posEnd, negEnd, start;
	qboolean xaxis;

	// height
	VectorCopy(ent->currentOrigin, end);
	end[2] += MAX_SHIELD_HEIGHT;
	gi.trace(&tr, ent->currentOrigin, nullptr, nullptr, end, ent->s.number, MASK_SHOT, G2_NOCOLLIDE, 0);
	int height = static_cast<int>(MAX_SHIELD_HEIGHT * tr.fraction);
	if (height < 16)
	{
		G_MPShieldRemove(ent);
		return;
	}
	height &= ~1;

	VectorCopy(ent->currentOrigin, posEnd);
	VectorCopy(ent->currentOrigin, negEnd);
	if (static_cast<int>(ent->s.angles[YAW]) == 0)
	{
		// runs along the y axis
		posEnd[1] += MAX_SHIELD_HALFWIDTH;
		negEnd[1] -= MAX_SHIELD_HALFWIDTH;
		xaxis = qfalse;
	}
	else
	{
		posEnd[0] += MAX_SHIELD_HALFWIDTH;
		negEnd[0] -= MAX_SHIELD_HALFWIDTH;
		xaxis = qtrue;
	}

	VectorCopy(ent->currentOrigin, start);
	start[2] += height >> 1;
	posEnd[2] = negEnd[2] = start[2];
	gi.trace(&tr, start, nullptr, nullptr, posEnd, ent->s.number, MASK_SHOT, G2_NOCOLLIDE, 0);
	const int posWidth = static_cast<int>(MAX_SHIELD_HALFWIDTH * tr.fraction);
	gi.trace(&tr, start, nullptr, nullptr, negEnd, ent->s.number, MASK_SHOT, G2_NOCOLLIDE, 0);
	const int negWidth = static_cast<int>(MAX_SHIELD_HALFWIDTH * tr.fraction);
	const int halfWidth = (posWidth + negWidth) >> 1;

	// centre it
	vec3_t center;
	VectorCopy(start, center);
	if (xaxis)
	{
		center[0] = ent->currentOrigin[0] - negWidth + halfWidth;
		VectorSet(mins, -halfWidth, -SHIELD_HALFTHICKNESS, -(height >> 1));
		VectorSet(maxs, halfWidth, SHIELD_HALFTHICKNESS, height >> 1);
	}
	else
	{
		center[1] = ent->currentOrigin[1] - negWidth + halfWidth;
		VectorSet(mins, -SHIELD_HALFTHICKNESS, -halfWidth, -(height >> 1));
		VectorSet(maxs, SHIELD_HALFTHICKNESS, halfWidth, height >> 1);
	}
	VectorCopy(mins, ent->mins);
	VectorCopy(maxs, ent->maxs);
	G_SetOrigin(ent, center);
	ent->clipmask = MASK_SHOT;

	// for the cgame (CG_MPShieldWallThink): axis, height and half width
	ent->s.time2 = xaxis << 24 | (height & 255) << 16 | (halfWidth & 0xffff);
	ent->health = SHIELD_HEALTH;
	ent->max_health = SHIELD_HEALTH;
	ent->e_PainFunc = painF_G_MPShieldPain;
	ent->e_DieFunc = dieF_G_MPShieldDie;
	ent->e_TouchFunc = touchF_G_MPShieldTouch;
	ent->s.eFlags |= EF_NODRAW;
	ent->contents = 0;
	gi.linkentity(ent);

	G_MPShieldGoSolid(ent);
}

void G_MPShieldThink(gentity_t* self)
{
	self->s.frame = 0; // the damage flicker is over

	switch (self->count)
	{
	case SHIELDST_CREATE:
		G_MPShieldCreate(self);
		break;
	case SHIELDST_TRYSOLID:
		G_MPShieldGoSolid(self);
		break;
	default:
		// count down its life
		self->health -= SHIELD_HEALTH_DEC;
		self->nextthink = level.time + 1000;
		if (self->health <= 0)
		{
			G_MPShieldRemove(self);
		}
		break;
	}
}

void G_MPShieldPain(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, const vec3_t point, int damage,
	int mod, int hit_loc)
{
	// flicker
	self->s.frame = 1;
	self->count = SHIELDST_ON;
	self->nextthink = level.time + 400;
	G_AddEvent(self, EV_GENERAL_SOUND, G_SoundIndex("sound/effects/bumpfield.wav"));
}

void G_MPShieldDie(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod, int dflags,
	int hit_loc)
{
	G_MPShieldRemove(self);
}

void G_MPShieldTouch(gentity_t* self, gentity_t* other, trace_t* trace)
{
	if (!other || self->count != SHIELDST_ON)
	{
		return;
	}
	const gentity_t* owner = self->owner;

	if (owner && (other == owner
		|| other->client && owner->client && other->client->playerTeam == owner->client->playerTeam
		&& other->client->playerTeam != TEAM_FREE))
	{
		// the one who dropped it and his team walk through
		G_MPShieldGoNotSolid(self);
		return;
	}
	if (!other->client || other->health <= 0)
	{
		return;
	}

	// anyone else is knocked away from it
	vec3_t stunDir, tempDir;
	if (self->s.time2 >> 24 & 1)
	{
		VectorSet(stunDir, 0, 1, 0);
	}
	else
	{
		VectorSet(stunDir, 1, 0, 0);
	}
	VectorSubtract(self->currentOrigin, other->currentOrigin, tempDir);
	if (DotProduct(tempDir, stunDir) > 0)
	{
		VectorScale(stunDir, -1, stunDir);
	}
	stunDir[2] = 0.5f;
	G_Throw(other, stunDir, 75);
	G_Knockdown(other, self, stunDir, 300, qtrue);
}

// Cmd_UseInventory_f: put the shield down in front of him
qboolean G_MPPlaceShieldWall(gentity_t* playerent)
{
	trace_t tr;
	vec3_t fwd, dest;
	const vec3_t maxs = { 4, 4, 4 };
	const vec3_t mins = { -4, -4, 0 };

	AngleVectors(playerent->client->ps.viewangles, fwd, nullptr, nullptr);
	fwd[2] = 0;
	VectorNormalize(fwd);
	VectorMA(playerent->currentOrigin, SHIELD_PLACEDIST, fwd, dest);
	gi.trace(&tr, playerent->currentOrigin, mins, maxs, dest, playerent->s.number, MASK_SHOT, G2_NOCOLLIDE, 0);
	if (tr.fraction <= 0.9f)
	{
		return qfalse;
	}

	vec3_t pos;
	VectorCopy(tr.endpos, pos);
	VectorSet(dest, pos[0], pos[1], pos[2] - 4096);
	gi.trace(&tr, pos, mins, maxs, dest, playerent->s.number, MASK_SOLID, G2_NOCOLLIDE, 0);
	if (tr.startsolid || tr.allsolid)
	{
		return qfalse;
	}

	gentity_t* shield = G_Spawn();
	if (!shield)
	{
		return qfalse;
	}
	shield->classname = "item_shield_wall";
	shield->s.angles[YAW] = fabs(fwd[0]) > fabs(fwd[1]) ? 0 : 90;
	shield->owner = playerent;
	shield->s.otherentityNum2 = playerent->client->playerTeam == TEAM_ENEMY ? 1 : 0; // red / blue
	shield->s.eType = ET_THINKER;
	shield->e_clThinkFunc = clThinkF_CG_MPShieldWallThink;
	shield->s.eFlags |= EF_NODRAW;
	shield->contents = 0;
	VectorClear(shield->mins);
	VectorClear(shield->maxs);
	shield->count = SHIELDST_CREATE;
	shield->e_ThinkFunc = thinkF_G_MPShieldThink;
	shield->nextthink = level.time + 500; // MP: powers up after half a second
	G_SetOrigin(shield, tr.endpos);
	gi.linkentity(shield);

	G_AddEvent(shield, EV_GENERAL_SOUND, G_SoundIndex("sound/weapons/detpack/stick.wav"));
	NPC_SetAnim(playerent, SETANIM_TORSO, BOTH_INV_USE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	return qtrue;
}
#endif

// The map's weather file (Weather/<mapname>.cfg) is no longer exec'd here: G_WeatherLoadMapDefault (g_svcmds.c) reads it
// at map start and sets it as server weather configstrings, so every client and the weather damage get it.
