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
#include "g_functions.h"
#include "g_items.h"
#include "wp_saber.h"
#include "../cgame/cg_local.h"
#include "b_local.h"
#include <qcommon\q_color.h>
#include "ghoul2_shared.h"
#include <cassert>
#include <string.h>
#include <qcommon\q_platform.h>
#include <qcommon\q_shared.h>
#include "bg_public.h"
#include "statindex.h"
#include "weapons.h"
#include <qcommon\q_math.h>
#include <qcommon\q_string.h>
#include "anims.h"
#include "teams.h"
#include "b_public.h"
#include "ai.h"
#include "game/surfaceflags.h"
#include "g_public.h"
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
}

//-------------------------------------------------------
void Add_Ammo(const gentity_t* ent, const int weapon, const int count)
{
	Add_Ammo2(ent, weaponData[weapon].ammoIndex, count);
}

//-------------------------------------------------------
static int Pickup_Ammo(const gentity_t* ent, const gentity_t* other)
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

	Add_Ammo2(other, ent->item->giTag, quantity);

	return 30;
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

extern void G_Shop_PickupWeapon(gentity_t* player, const gentity_t* item);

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

static int Pickup_Health(const gentity_t* ent, gentity_t* other)
{
	int quantity = 0;

	const int max = other->client->ps.stats[STAT_MAX_HEALTH];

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

static int Pickup_Armor(const gentity_t* ent, const gentity_t* other)
{
	// make sure that the shield effect is on
	other->client->ps.powerups[PW_BATTLESUIT] = Q3_INFINITE;

	other->client->ps.stats[STAT_ARMOR] += ent->item->quantity;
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

qboolean CheckItemCanBePickedUpByNPC(const gentity_t* item, const gentity_t* pickerupper)
{
	if (!item->item)
	{
		return qfalse;
	}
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
		//non-player, in combat, picking up a dropped item that does NOT belong to the player and it *not* a security key
		if (level.time - item->s.time < 3000) //was 5000
		{
			return qfalse;
		}
		return qtrue;
	}
	return qfalse;
}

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
	vec3_t velocity = {};
	vec3_t angles = {};

	VectorCopy(ent->s.apos.trBase, angles);
	angles[YAW] += angle;
	angles[PITCH] = 0; // always forward

	AngleVectors(angles, velocity, nullptr, nullptr);
	VectorScale(velocity, 150, velocity);
	velocity[2] += 200 + Q_flrand(-1.0f, 1.0f) * 50;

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
}

/*
================
Use_Item

Respawn the item
================
*/
void Use_Item(gentity_t* ent, gentity_t* other, gentity_t* activator)
{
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

/*
================
G_BounceItem

================
*/
static void G_BounceItem(gentity_t* ent, trace_t* trace)
{
	vec3_t velocity = {};
	qboolean droppedSaber = qtrue;

	if (ent->item
		&& ent->item->giType == IT_WEAPON
		&& ent->item->giTag == WP_SABER
		&& ent->flags & FL_DROPPED_ITEM)
	{
		droppedSaber = qtrue;
	}

	// reflect the velocity on the trace plane
	const int hitTime = level.previousTime + (level.time - level.previousTime) * trace->fraction;
	EvaluateTrajectoryDelta(&ent->s.pos, hitTime, velocity);
	const float dot = DotProduct(velocity, trace->plane.normal);
	VectorMA(velocity, -2 * dot, trace->plane.normal, ent->s.pos.trDelta);

	// cut the velocity to keep from bouncing forever
	VectorScale(ent->s.pos.trDelta, ent->physicsBounce, ent->s.pos.trDelta);

	if (droppedSaber)
	{
		//a dropped saber item
		//FIXME: use NPC_type (as saberType) to get proper bounce sound?
		WP_SaberFallSound(nullptr, ent);
	}

	// check for stop
	if (trace->plane.normal[2] > 0 && ent->s.pos.trDelta[2] < 40 || trace->startsolid)
	{
		//stop
		G_SetOrigin(ent, trace->endpos);
		ent->s.groundEntityNum = trace->entityNum;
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

	VectorAdd(ent->currentOrigin, trace->plane.normal, ent->currentOrigin);
	VectorCopy(ent->currentOrigin, ent->s.pos.trBase);
	ent->s.pos.trTime = level.time;
}

/*
================
G_RunItem

================
*/

static void G_RemoveWeaponEffect(gentity_t* ent)
{
	if (ent->TimeOfWeaponDrop > level.time)
	{
		return;
	}
	G_PlayEffect("weapon/remove", ent->currentOrigin);

	if (level.time >= 1000)
	{
		G_FreeEntity(ent);
	}
}

extern cvar_t* g_remove_unused_weapons;

void G_RunItem(gentity_t* ent)
{
	vec3_t origin = {};
	trace_t tr;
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

	// trace a line from the previous position to the current position
	if (ent->clipmask)
	{
		mask = ent->clipmask;
	}
	else
	{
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

	VectorCopy(tr.endpos, ent->currentOrigin);

	if (tr.startsolid)
	{
		tr.fraction = 0;
	}

	gi.linkentity(ent); // FIXME: avoid this for stationary?

	// check think function
	G_RunThink(ent);

	if (tr.fraction == 1)
	{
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
		return;
	}

	// if it is in a nodrop volume, remove it
	const int contents = gi.pointcontents(ent->currentOrigin, -1);
	if (contents & CONTENTS_NODROP)
	{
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
	if (ent->client->cloakToggleTime >= level.time)
	{
		return;
	}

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
		//too low on fuel to start it up
		return;
	}

	if (ent->client->ps.powerups[PW_CLOAKED])
	{
		//decloak
		player_Decloak(ent);
	}
	else
	{
		//cloak
		if (ent->client->ps.cloakFuel > 15)
		{
			//using cloak, drain force
			Self_CheckCloak(ent);
		}
	}

	ent->client->cloakToggleTime = level.time + CLOAK_TOGGLE_TIME;
}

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
	assert(ent && ent->client);

	if (ent->client->jetPackToggleTime >= level.time)
	{
		return;
	}

	if (PM_InLedgeMove(ent->client->ps.legsAnim))
	{
		//No while hanging!
		return;
	}

	if (ent->health <= 0 ||
		ent->client->ps.stats[STAT_HEALTH] <= 0 || ent->client->ps.pm_type == PM_DEAD)
	{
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
		if (ent->client->ps.jetpackFuel > 5)
		{
			Jetpack_On(ent);
		}
	}

	ent->client->jetPackToggleTime = level.time + JETPACK_TOGGLE_TIME;
}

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