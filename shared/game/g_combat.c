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
/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///
///																																///
///																																///
///													SERENITY JEDI ENGINE														///
///										          LIGHTSABER COMBAT SYSTEM													    ///
///																																///
///						      System designed by Serenity and modded by JaceSolaris. (c) 2026 SJE   		                    ///
///								    https://www.moddb.com/mods/serenityjediengine-20											///
///																																///
/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///

// g_combat.c

#include "game/g_local.h"
#endif
/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///
///																																///
///																																///
///													SERENITY JEDI ENGINE														///
///										          LIGHTSABER COMBAT SYSTEM													    ///
///																																///
///						      System designed by Serenity and modded by JaceSolaris. (c) 2026 SJE   		                    ///
///								    https://www.moddb.com/mods/serenityjediengine-20											///
///																																///
/// /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// ///

// g_combat.c

#include "game/b_local.h"
#ifdef SP_GAME
#include "game/g_functions.h"
#include "game/anims.h"
#include "game/objectives.h"
#include "cgame/cg_local.h"
#include "game/wp_saber.h"
#include "game/g_vehicles.h"
#include "game/Q3_Interface.h"
#include "game/g_navigator.h"
#include "game/weapons.h"
#include <vector>

constexpr auto TURN_OFF = 0x00000100;
extern cvar_t* g_DebugSaberCombat;
extern qboolean Rosh_TwinPresent();
extern void G_CheckCharmed(gentity_t* self);
extern void G_CheckFeared(gentity_t* self);
extern qboolean Wampa_CheckDropVictim(gentity_t* self, qboolean exclude_me);
extern cvar_t* g_debugDamage;
extern cvar_t* g_awardStreaks;
extern qboolean stop_icarus;
extern cvar_t* g_dismemberment;
extern cvar_t* g_gundismemberment;
extern cvar_t* g_saberPickuppableDroppedSabers;
extern cvar_t* g_timescale;
extern cvar_t* d_slowmodeath;
extern gentity_t* player;
extern cvar_t* g_dismemberProbabilities;
extern cvar_t* com_outcast;
extern cvar_t* g_broadsword;
gentity_t* g_lastClientDamaged;
extern void Boba_FlyStop(gentity_t* self);
extern Vehicle_t* G_IsRidingVehicle(const gentity_t* pEnt);
extern void G_StartRoll(gentity_t* ent, int anim);
extern void WP_ForcePowerStart(gentity_t* self, forcePowers_t force_power, int override_amt);
extern int killPlayerTimer;
extern qboolean PM_SaberInNonIdleDamageMove(const playerState_t* ps);
extern void NPC_TempLookTarget(const gentity_t* self, int lookEntNum, int minLookTime, int maxLookTime);
#else
#include "game/bg_saga.h"
#include "game/g_dynmusic.h"
#include "game/bg_public.h"
#include "game/g_things.h"
#include "rd-common/tr_types.h" // saber slice helpers (SaberSlice_*)
#include "ghoul2/G2.h" // bone animation flags
#include "game/bg_sliceowned.h" // a saber cut's owners (BG_SliceOwnersDecide)

extern int G_ShipSurfaceForSurfName(const char* surfaceName);
extern qboolean G_FlyVehicleDestroySurface(gentity_t* veh, int surface);
extern void G_VehicleSetDamageLocFlags(gentity_t* veh, int impactDir, int deathPoint);
extern void G_VehUpdateShields(const gentity_t* targ);
extern void G_LetGoOfWall(const gentity_t* ent);
extern void BG_ClearRocketLock(playerState_t* ps);
void bot_damage_notification(const gclient_t* bot, gentity_t* attacker);
extern qboolean Jedi_StopKnockdown(gentity_t* self, const vec3_t push_dir);
extern qboolean Boba_StopKnockdown(gentity_t* self, const gentity_t* pusher, const vec3_t push_dir,
	qboolean force_knockdown);
#endif
extern void G_AddVoiceEvent(const gentity_t* self, int event, int speak_debounce_time);
#ifdef SP_GAME
extern qboolean PM_HasAnimation(const gentity_t* ent, int animation);
extern qboolean G_TeamEnemy(const gentity_t* self);
extern void CG_ChangeWeapon(int num);
extern void ChangeWeapon(const gentity_t* ent, int new_weapon);
extern void WP_ForcePowerDrain(const gentity_t* self, forcePowers_t force_power, int override_amt);
extern void G_SetEnemy(gentity_t* self, gentity_t* enemy);
extern void PM_SetLegsAnimTimer(gentity_t* ent, int* legsAnimTimer, int time);
extern void PM_SetTorsoAnimTimer(gentity_t* ent, int* torsoAnimTimer, int time);
extern int PM_PickAnim(const gentity_t* self, int minAnim, int maxAnim);
extern qboolean PM_InOnGroundAnim(playerState_t* ps);
extern void g_atst_check_pain(gentity_t* self, gentity_t* other, const vec3_t point, int damage, int mod, int hit_loc);
extern qboolean Jedi_WaitingAmbush(const gentity_t* self);
extern qboolean G_ClearViewEntity(gentity_t* ent);
extern qboolean PM_CrouchAnim(int anim);
#else
extern qboolean PM_LockedAnim(int anim);
extern qboolean PM_FaceProtectAnim(int anim);
extern void NPC_SetPainEvent(gentity_t* self);
#endif
extern qboolean PM_InKnockDown(const playerState_t* ps);
#ifdef SP_GAME
extern qboolean PM_InRoll(const playerState_t* ps);
extern qboolean PM_SpinningAnim(int anim);
extern qboolean PM_RunningAnim(int anim);
extern int PM_PowerLevelForSaberAnim(const playerState_t* ps, int saberNum = 0);
extern qboolean PM_SaberInSpecialAttack(int anim);
extern qboolean PM_SpinningSaberAnim(int anim);
extern qboolean PM_FlippingAnim(int anim);
extern qboolean PM_InSpecialJump(int anim);
extern qboolean PM_RollingAnim(int anim);
#else
extern qboolean PM_RollingAnim(int anim);
extern qboolean PM_CrouchAnim(int anim);
extern qboolean BG_KnockDownAnim(int anim);
extern void ScalePlayer(gentity_t* self, int scale);
#endif
extern qboolean PM_InAnimForSaberMove(int anim, int saberMove);
extern qboolean PM_SaberInStart(int move);
#ifndef SP_GAME
extern int PM_AnimLength(const animNumber_t anim);
#endif
extern qboolean PM_SaberInReturn(int move);
#ifdef SP_GAME
extern int PM_AnimLength(const int index, const animNumber_t anim);
extern qboolean PM_LockedAnim(int anim);
extern qboolean PM_KnockDownAnim(int anim);
extern void G_SpeechEvent(const gentity_t* self, int event);
extern qboolean Rosh_BeingHealed(const gentity_t* self);
extern void WP_ForcePowerRegenerate(const gentity_t* self, const int override_amt);
extern qboolean manual_saberblocking(const gentity_t* defender);
static int G_CheckForLedge(const gentity_t* self, vec3_t fall_check_dir, float check_dist);
static int G_CheckSpecialDeathAnim(gentity_t* self);
static void G_TrackWeaponUsage(const gentity_t* self, const gentity_t* inflictor, int add, int mod);
static qboolean G_Dismemberable(const gentity_t* self, int hit_loc);
extern gitem_t* FindItemForAmmo(ammo_t ammo);
extern void WP_RemoveSaber(gentity_t* ent, int saberNum);
#else
extern int pm_power_level_for_saber_anims(const playerState_t* ps);
#endif
void AddFatigueHurtBonus(const gentity_t* attacker, const gentity_t* victim, int mod);
void AddFatigueHurtBonusMax(const gentity_t* attacker, const gentity_t* victim, int mod);
#ifndef SP_GAME
extern void g_atst_check_pain(gentity_t* self, gentity_t* other, int damage);
qboolean PM_RunningAnim(int anim);
void ThrowSaberToAttacker(gentity_t* self, const gentity_t* attacker);
#endif
extern qboolean G_ControlledByPlayer(const gentity_t* self);
#ifdef SP_GAME
extern void Jetpack_Off(const gentity_t* ent);
#else
extern qboolean PM_SaberInNonIdleDamageMove(const playerState_t* ps, int AnimIndex);
extern void WP_ForcePowerRegenerate(const gentity_t* self, const int override_amt);
extern qboolean manual_saberblocking(const gentity_t* defender);
#endif
extern void WP_BlockPointsRegenerate(const gentity_t* self, const int override_amt);
#ifdef SP_GAME
extern qboolean NPC_IsJetpacking(const gentity_t* self);
void AddFatigueKillBonus(const gentity_t* attacker, const gentity_t* victim, const int means_of_death);
void NPC_SetAnim(gentity_t* ent, int setAnimParts, int anim, int setAnimFlags, int i_blend);
extern void AI_DeleteSelfFromGroup(const gentity_t* self);
extern void AI_GroupMemberKilled(const gentity_t* self);
extern qboolean FlyingCreature(const gentity_t* ent);
extern void G_DrivableATSTDie(gentity_t* self);
extern void jet_fly_stop(gentity_t* self);
extern void NPC_LeaveTroop(const gentity_t* actor);
extern void Rancor_DropVictim(gentity_t* self);
extern void Wampa_DropVictim(gentity_t* self);
extern void WP_StopForceHealEffects(const gentity_t* self);
qboolean NPC_IsNotDismemberable(const gentity_t* self);
qboolean G_GetRootSurfNameWithVariant(gentity_t* ent, const char* rootSurfName, char* return_surf_name,
	int return_size);
extern void G_LetGoOfWall(const gentity_t* ent);
#endif
extern void G_LetGoOfLedge(const gentity_t* ent);

#ifdef SP_GAME
extern void RemoveBarrier(gentity_t* ent);
extern void TurnBarrierOff(gentity_t* ent);
/*
============
AddScore

Adds score to both the client and his team
============
*/
void AddScore(const gentity_t* ent, const int score)
{
	if (!ent->client)
	{
		return;
	}
	// no scoring during pre-match warmup
	ent->client->ps.persistant[PERS_SCORE] += score;
}

/*
=================
TossClientItems

Toss the weapon and powerups for the killed player
=================
*/
extern cvar_t* g_WeaponRemovalTime;
#else
extern void SP_item_security_key(gentity_t* self);
#endif

/*
=================
TossClientItems

Toss the weapon and powerups for the killed player
=================
*/

static int WeaponRemovalTime()
{
	int time = 0;

	if (SHR_CVAR(g_WeaponRemovalTime).integer <= 0)
	{
		time = Q3_INFINITE;
	}
	else
	{
		time = SHR_CVAR(g_WeaponRemovalTime).integer * 1000;
	}

	return time;
}

#ifdef SP_GAME
extern cvar_t* g_AllowWeaponDropping;
#else
extern gitem_t* BG_FindItemForAmmo(const ammo_t ammo);
#endif
extern gentity_t* WP_DropThermal(gentity_t* ent);
#ifdef SP_GAME
extern qboolean WP_SaberLose(gentity_t* self, vec3_t throw_dir);

gentity_t* TossClientItems(gentity_t* self)
{
	// ---------------------------------------------------------
	// Safety: self and self->client must be valid
	// ---------------------------------------------------------
	if (self == nullptr || self->client == nullptr)
	{
		Com_Printf("TossClientItems: NULL self or client\n");
		return nullptr;
	}

	gentity_t* dropped = nullptr;
	gitem_t* item = nullptr;
	gclient_t* client = self->client;

	const char* info = CG_ConfigString(CS_SERVERINFO);
	const char* s = Info_ValueForKey(info, "mapname");

	// ---------------------------------------------------------
	// Global restrictions
	// ---------------------------------------------------------
	if (g_AllowWeaponDropping->integer == 0)
	{
		return nullptr;
	}

	if (strcmp(s, "md_ga_jedi") == 0 ||
		strcmp(s, "md_ga_sith") == 0 ||
		strcmp(s, "md_gb_sith") == 0 ||
		strcmp(s, "md_gb_jedi") == 0)
	{
		return nullptr;
#else
static void G_DropForceCrystal(gentity_t* self);

void TossClientItems(gentity_t* self)
{
	gitem_t* item = NULL;
	gentity_t* dropped = NULL;
	gclient_t* client = self->client;

	if (level.gametype == GT_SIEGE)
	{
		//just don't drop anything then
		return;
#endif
	}

	// ---------------------------------------------------------
	// NPC classes that never drop items
	// ---------------------------------------------------------
	if (client->NPC_class == CLASS_SEEKER ||
		client->NPC_class == CLASS_REMOTE ||
		client->NPC_class == CLASS_SABER_DROID ||
		client->NPC_class == CLASS_VEHICLE ||
		client->NPC_class == CLASS_ATST ||
		client->NPC_class == CLASS_SBD)
	{
#ifdef SP_GAME
		return nullptr;
	}

	// ---------------------------------------------------------
	// Weapon drop logic
	// ---------------------------------------------------------
	int weapon = self->s.weapon;

	if (weapon == WP_SABER)
	{
		// Right-hand saber
		if (self->weaponModel[0] < 0)
		{
			self->s.weapon = WP_NONE;
		}
		else if ((client->ps.saber[0].saberFlags & SFL_NOT_DISARMABLE) == 0 ||
			g_saberPickuppableDroppedSabers->integer != 0)
		{
			if (WP_SaberLose(self, nullptr) == qtrue)
			{
				self->s.weapon = WP_NONE;
			}
		}

		// Left-hand saber
		if (g_saberPickuppableDroppedSabers->integer != 0 &&
			self->weaponModel[1] >= 0)
		{
			if ((client->ps.saber[0].saberFlags & SFL_NOT_DISARMABLE) == 0 ||
				g_saberPickuppableDroppedSabers->integer != 0)
			{
				if (client->ps.saber[1].name &&
					client->ps.saber[1].name[0] != '\0')
				{
					if (G_DropSaberItem(client->ps.saber[1].name,
						client->ps.saber[1].blade[0].color,
						client->renderInfo.handLPoint,
						client->ps.velocity,
						self->currentAngles) != nullptr)
					{
						WP_RemoveSaber(self, 1);
					}
				}
			}
		}
	}
	else if (weapon == WP_STUN_BATON ||
		weapon == WP_MELEE ||
		weapon == WP_DROIDEKA)
	{
		// Never drop these
	}
	else if (weapon > WP_SABER &&
		weapon <= MAX_PLAYER_WEAPONS &&
		playerUsableWeapons[weapon] == qtrue)
	{
#else
		// these things are so small that they shouldn't bother throwing anything
		return;
	}
	G_DropForceCrystal(self);

	// drop the weapon if not a saber or enemy-only weapon
	int weapon = self->s.weapon;

	// make a special check to see if they are changing to a new
	// weapon that isn't the mg or gauntlet.  Without this, a client
	// can pick up a weapon, be killed, and not drop the weapon because
	// their weapon change hasn't completed yet and they are still holding the MG.
	if (weapon == WP_BRYAR_PISTOL)
	{
		if (client->ps.weaponstate == WEAPON_DROPPING)
		{
			weapon = client->pers.cmd.weapon;
		}
		if (!(BG_HasWeapon(client->ps.stats, weapon)))
		{
			weapon = WP_NONE;
		}
	}

	// For the body a respawning player leaves behind (CopyToBodyQue). Not on an NPC: his bolt2 is the model a script put in his
	// hand (Q3_SetHandModel), and until he counts as dead the clients took his weapon's number for a model's and hung whatever
	// model had that number in his hand. (2026-12-23)
	if (self->s.eType != ET_NPC)
	{
		self->s.bolt2 = weapon;
	}

	if (weapon == WP_SABER)
	{
		//
	}
	else if (weapon == WP_BRYAR_PISTOL)
	{
		//either drop the pistol and make the pickup only give ammo or drop ammo
	}
	else if (weapon == WP_STUN_BATON || weapon == WP_MELEE)
	{
		//never drop these
	}
	else if (weapon > WP_SABER && weapon <= MAX_PLAYER_WEAPONS)
	{
#endif
		self->s.weapon = WP_NONE;

		if (weapon == WP_THERMAL &&
			client->ps.torsoAnim == BOTH_ATTACK10)
		{
			//we were getting ready to throw the thermal, drop it!
			client->ps.weaponChargeTime = level.time - FRAMETIME; //so it just kind of drops it
			dropped = WP_DropThermal(self);
#ifdef SP_GAME
		}
		else
		{
			item = FindItemForWeapon(static_cast<weapon_t>(weapon));
		}

		if (item != nullptr && dropped == nullptr)
		{
			dropped = Drop_Item(self, item, 0, qtrue);
#else
			item = NULL;
		}
		else
		{
			// find the item type for this weapon
			item = BG_FindItemForWeapon(weapon);
		}
		if (item && !dropped)
		{
			//we have a weapon and we haven't already dropped it.
			//gentity_t* te; //temp entity used to tell the clients to remove the body's
			// spawn the item
			dropped = Drop_Item(self, item, 0);
#endif
			// the shop (2026-10-31): the gun keeps its look (weapon variant); the player who picks it up owns it
			dropped->s.weaponVariant = BG_GetWeaponVariant(client->ps.weaponVariant, weapon) ? client->ps.weaponVariant : 0;

#ifdef SP_GAME
			dropped->e_ThinkFunc = thinkF_NULL;
			dropped->nextthink = -1;

			if (self->s.number == 0)
			{
				dropped->count = 0;
			}
			else
			{
				switch (weapon)
				{
				case WP_BRYAR_PISTOL:
				case WP_SBD_PISTOL:
				case WP_BLASTER_PISTOL: dropped->count = 20; break;
				case WP_BLASTER:        dropped->count = 15; break;
				case WP_DISRUPTOR:      dropped->count = 20; break;
				case WP_BOWCASTER:      dropped->count = 5;  break;
				case WP_REPEATER:
				case WP_Z6_ROTARY_CANNON:
				case WP_WRIST_BLASTER:  dropped->count = 20; break;
				case WP_DEMP2:          dropped->count = 10; break;
				case WP_FLECHETTE:      dropped->count = 30; break;
				case WP_ROCKET_LAUNCHER:dropped->count = 3;  break;
				case WP_CONCUSSION:     dropped->count = 200; break;
				case WP_THERMAL:        dropped->count = 4;  break;
				case WP_TRIP_MINE:      dropped->count = 3;  break;
				case WP_DET_PACK:       dropped->count = 1;  break;
				case WP_STUN_BATON:     dropped->count = 20; break;
				default:                dropped->count = 0;  break;
				}
			}

			if (weapon != WP_THERMAL &&
				weapon != WP_TRIP_MINE &&
				weapon != WP_DET_PACK)
			{
				gi.G2API_InitGhoul2Model(dropped->ghoul2,
					item->world_model,
					G_ModelIndex(item->world_model),
					NULL_HANDLE, NULL_HANDLE,
					0, 0);
				dropped->s.radius = 10;
			}
#else
			//TEST: dropped items never go away
			dropped->think = NULL;
			dropped->nextthink = -1;
			//give it ammo based on how much ammo the entity had
			dropped->count = client->ps.ammo[weaponData[item->giTag].ammoIndex];
#endif

			dropped->TimeOfWeaponDrop = level.time + WeaponRemovalTime();

#ifndef SP_GAME
			client->ps.ammo[weaponData[item->giTag].ammoIndex] = 0;
#endif
			// tell all clients to remove the weapon model on this guy until he respawns
			/*te = G_TempEntity(vec3_origin, EV_DESTROY_WEAPON_MODEL);
			te->r.svFlags |= SVF_BROADCAST;
			te->s.eventParm = self->s.number;*/
		}
	}
	else if (client->NPC_class == CLASS_MARK1)
	{
#ifdef SP_GAME
		item = (Q_irand(1, 2) > 1)
			? FindItemForAmmo(AMMO_METAL_BOLTS)
			: FindItemForAmmo(AMMO_BLASTER);

		Drop_Item(self, item, 0, qtrue);
#else
		if (Q_irand(1, 2) > 1)
		{
			item = BG_FindItemForAmmo(AMMO_METAL_BOLTS);
		}
		else
		{
			item = BG_FindItemForAmmo(AMMO_BLASTER);
		}
		Drop_Item(self, item, 0);
#endif
	}
	else if (client->NPC_class == CLASS_MARK2)
	{
#ifdef SP_GAME
		item = (Q_irand(1, 2) > 1)
			? FindItemForAmmo(AMMO_METAL_BOLTS)
			: FindItemForAmmo(AMMO_POWERCELL);

		Drop_Item(self, item, 0, qtrue);
	}

	return dropped;
}

static void G_DropKey(gentity_t* self)
{
	//drop whatever security key I was holding
	gitem_t* item = nullptr;
	if (!Q_stricmp("goodie", self->message))
	{
		item = FindItemForInventory(INV_GOODIE_KEY);
	}
	else
	{
		item = FindItemForInventory(INV_SECURITY_KEY);
	}
	gentity_t* dropped = Drop_Item(self, item, 0, qtrue);
	//Don't throw the key
	VectorClear(dropped->s.pos.trDelta);
	dropped->message = self->message;
	self->message = nullptr;
}
#else
		if (Q_irand(1, 2) > 1)
		{
			item = BG_FindItemForAmmo(AMMO_METAL_BOLTS);
		}
		else
		{
			item = BG_FindItemForAmmo(AMMO_POWERCELL);
		}
		Drop_Item(self, item, 0);
	}

	// drop all the powerups if not in teamplay
	if (level.gametype != GT_TEAM && level.gametype != GT_SIEGE)
	{
		float angle = 45;
		for (int i = 1; i < PW_NUM_POWERUPS; i++)
		{
			if (client->ps.powerups[i] > level.time)
			{
				item = BG_FindItemForPowerup(i);
				if (!item)
				{
					continue;
				}
				gentity_t* drop = Drop_Item(self, item, angle);
				// decide how many seconds it has left
				drop->count = (client->ps.powerups[i] - level.time) / 1000;
				if (drop->count < 1)
				{
					drop->count = 1;
				}
				angle += 45;
			}
		}
	}
}

// A key carrier's key as a thing to pick up, lying where he was (Missions). SP drops it when he is killed with the
// sniper shot (player_die): his body may be gone then, and the key would go with it. Here it is also what is left
// when a dead carrier's body goes any other way before a player has taken the key from it (G_FreeEntity). (This
// stood here unused, and made the dead man himself into the key instead of the new entity.)
void G_DropKey(gentity_t* self)
{
	trace_t tr;
	vec3_t org, down;

	if (!self->message || !self->message[0])
	{
		return;
	}

	VectorCopy(self->client ? self->client->ps.origin : self->r.currentOrigin, org);
	VectorCopy(org, down);
	down[2] -= 4096.0f;
	trap->Trace(&tr, org, NULL, NULL, down, self->s.number, MASK_SOLID, qfalse, 0, 0);
	if (!tr.startsolid && !tr.allsolid && tr.fraction < 1.0f)
	{
		VectorCopy(tr.endpos, org);
		org[2] += 16.0f;
	}

	//drop whatever security key I was holding ("goodie" = a supply key, key_touch)
	gentity_t* dropped = G_Spawn();

	dropped->classname = "item_security_key";
	dropped->message = self->message;
	self->message = NULL;
	VectorCopy(org, dropped->s.origin);

	//set up the ent
	SP_item_security_key(dropped);
	G_SetOrigin(dropped, org);
	trap->LinkEntity((sharedEntity_t*)dropped);
}
#endif

void ObjectDie(gentity_t* self, gentity_t* attacker)
{
#ifdef SP_GAME
	if (self->target)
		G_UseTargets(self, attacker);

	//remove my script_targetname
	G_FreeEntity(self);
}

/*
==================
ExplodeDeath
==================
*/

void ExplodeDeath(gentity_t* self)
{
	vec3_t forward = {};

	self->takedamage = qfalse; //stop chain reaction runaway loops

	self->s.loopSound = 0;

	VectorCopy(self->currentOrigin, self->s.pos.trBase);

	AngleVectors(self->s.angles, forward, nullptr, nullptr); // FIXME: letting effect always shoot up?  Might be ok.

	if (self->fxID > 0)
	{
		G_PlayEffect(self->fxID, self->currentOrigin, forward);
	}

	if (self->splashDamage > 0 && self->splashRadius > 0)
	{
		gentity_t* attacker = self;
		if (self->owner)
		{
			attacker = self->owner;
		}
		G_RadiusDamage(self->currentOrigin, attacker, self->splashDamage, self->splashRadius,
			attacker, MOD_UNKNOWN);
	}

	ObjectDie(self, self);
}

void ExplodeDeath_Wait(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int meansOfDeath,
	int dflags, int hit_loc)
{
	self->e_DieFunc = dieF_NULL;
	self->nextthink = level.time + Q_irand(100, 500);
	self->e_ThinkFunc = thinkF_ExplodeDeath;
}

void ExplodeDeath(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int meansOfDeath, int dflags,
	int hit_loc)
{
	self->currentOrigin[2] += 16;
	// me bad for hacking this.  should either do it in the effect file or make a custom explode death??
	ExplodeDeath(self);
}

void GoExplodeDeath(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	G_ActivateBehavior(self, BSET_USE);

	self->targetname = nullptr; //Make sure this entity cannot be told to explode again (recursive death fix)

	ExplodeDeath(self);
}

qboolean G_ActivateBehavior(gentity_t* self, int bset);

static void G_CheckVictoryScript(gentity_t* self)
{
	if (!G_ActivateBehavior(self, BSET_VICTORY))
	{
		if (self->NPC && self->s.weapon == WP_SABER)
		{
			// Jedi taunt from within their AI
			self->NPC->blockedSpeechDebounceTime = 0;
			return;
		}

		if (self->client && self->client->NPC_class == CLASS_GALAKMECH)
		{
			self->wait = 1;
			TIMER_Set(self, "gloatTime", Q_irand(5000, 8000));

			// FIX: ensure NPC exists before dereferencing
			if (self->NPC)
			{
				self->NPC->blockedSpeechDebounceTime = 0;
			}

			return;
		}

		// Commander taunts
		if (self->NPC &&
			self->NPC->group &&
			self->NPC->group->commander &&
			self->NPC->group->commander->NPC &&
			self->NPC->group->commander->NPC->rank > self->NPC->rank &&
			!Q_irand(0, 2))
		{
			self->NPC->group->commander->NPC->greetingDebounceTime =
				level.time + Q_irand(2000, 5000);
		}
		else if (self->NPC)
		{
			self->NPC->greetingDebounceTime =
				level.time + Q_irand(2000, 5000);
		}
	}
}

qboolean OnSameTeam(const gentity_t* ent1, const gentity_t* ent2)
{
	if (ent1->s.number < MAX_CLIENTS
		&& ent1->client
		&& ent1->client->playerTeam == TEAM_FREE)
	{
		//evil player *has* no allies
		return qfalse;
	}
	if (ent2->s.number < MAX_CLIENTS
		&& ent2->client
		&& ent2->client->playerTeam == TEAM_FREE)
	{
		//evil player *has* no allies
		return qfalse;
	}
	if (!ent1->client || !ent2->client)
	{
		if (ent1->noDamageTeam)
		{
			if (ent2->client && ent2->client->playerTeam == ent1->noDamageTeam)
			{
				return qtrue;
			}
			if (ent2->noDamageTeam == ent1->noDamageTeam)
			{
				if (ent1->splashDamage && ent2->splashDamage && Q_stricmp("ambient_etherian_fliers", ent1->classname) !=
					0)
				{
					//Barrels, exploding breakables and mines will blow each other up
					return qfalse;
				}
				return qtrue;
			}
		}
		return qfalse;
	}

	return static_cast<qboolean>(ent1->client->playerTeam == ent2->client->playerTeam);
}
#else
	if (self->target)
	{
		G_UseTargets(self, attacker);
	}

	//remove my script_targetname
	G_FreeEntity(self);
}

static void G_CheckVictoryScript(gentity_t* self)
{
	if (self == NULL)
	{
		return;
	}

	// Analyzer-safe pointer
	gNPC_t* npc = self->NPC;

	if (!G_ActivateBehavior(self, BSET_VICTORY))
	{
		// Jedi taunt
		if (npc != NULL && self->s.weapon == WP_SABER)
		{
			npc->blockedSpeechDebounceTime = 0;
			return;
		}

		// Galak Mech special case
		if (self->client != NULL && self->client->NPC_class == CLASS_GALAKMECH)
		{
			self->wait = 1;
			TIMER_Set(self, "gloatTime", Q_irand(5000, 8000));

			if (npc != NULL)
			{
				npc->blockedSpeechDebounceTime = 0;
			}
			return;
		}

		// Group commander taunt
		if (npc != NULL &&
			npc->group != NULL &&
			npc->group->commander != NULL &&
			npc->group->commander->NPC != NULL &&
			npc->group->commander->NPC->rank > npc->rank &&
			!Q_irand(0, 2))
		{
			npc->group->commander->NPC->greetingDebounceTime =
				level.time + Q_irand(2000, 5000);

			G_AddVoiceEvent(
				npc->group->commander,
				Q_irand(EV_VICTORY1, EV_VICTORY3),
				2000
			);
		}
		else if (npc != NULL)
		{
			npc->greetingDebounceTime = level.time + Q_irand(2000, 5000);
			G_AddVoiceEvent(self, Q_irand(EV_VICTORY1, EV_VICTORY3), 2000);
		}
	}
}
#endif

/*
-------------------------
G_AlertTeam
-------------------------
*/

void G_AlertTeam(const gentity_t* victim, gentity_t* attacker, const float radius, const float sound_dist)
{
#ifdef SP_GAME
	gentity_t* radius_ents[128] = {};
	vec3_t mins{}, maxs{};
#else
	int radius_ents[128] = { 0 };
	vec3_t mins = { 0 }, maxs = { 0 };
#endif
	int i = 0;
	const float snd_dist_sq = sound_dist * sound_dist;

	if (attacker == NULL || attacker->client == NULL)
		return;

	//Setup the bbox to search in
	for (i = 0; i < 3; i++)
	{
		mins[i] = victim->SHR_currentOrigin[i] - radius;
		maxs[i] = victim->SHR_currentOrigin[i] + radius;
	}

	//Get the number of entities in a given space
#ifdef SP_GAME
	const int num_ents = gi.EntitiesInBox(mins, maxs, radius_ents, 128);

	//Cull this list
	for (i = 0; i < num_ents; i++)
	{
		if (!radius_ents[i])
			continue;
		//Validate clients
		if (radius_ents[i]->client == nullptr)
			continue;

		//only want NPCs
		if (radius_ents[i]->NPC == nullptr)
			continue;

		//Don't bother if they're ignoring enemies
		if (radius_ents[i]->svFlags & SVF_IGNORE_ENEMIES)
			continue;

		//This NPC specifically flagged to ignore alerts
		if (radius_ents[i]->NPC->scriptFlags & SCF_IGNORE_ALERTS)
			continue;

		//This NPC specifically flagged to ignore alerts
		if (!(radius_ents[i]->NPC->scriptFlags & SCF_LOOK_FOR_ENEMIES))
			continue;

		//this ent does not participate in group AI
		if (radius_ents[i]->NPC->scriptFlags & SCF_NO_GROUPS)
			continue;

		//Skip the requested avoid radius_ents[i] if present
		if (radius_ents[i] == victim)
			continue;

		//Skip the attacker
		if (radius_ents[i] == attacker)
			continue;

		//Must be on the same team
		if (radius_ents[i]->client->playerTeam != victim->client->playerTeam)
			continue;

		//Must be alive
		if (radius_ents[i]->health <= 0)
			continue;

		if (radius_ents[i]->enemy == nullptr)
		{
			//only do this if they're not already mad at someone
			const float dist_sq = DistanceSquared(radius_ents[i]->currentOrigin, victim->currentOrigin);
			if (dist_sq > 16384 /*128 squared*/ && !gi.inPVS(victim->currentOrigin, radius_ents[i]->currentOrigin))
			{
#else
	const int num_ents = trap->EntitiesInBox(mins, maxs, radius_ents, 128);

	//Cull this list
	for (i = 0; i < num_ents; i++)
	{
		gentity_t* check = &g_entities[radius_ents[i]];

		//Validate clients
		if (check->client == NULL)
			continue;

		//only want NPCs
		if (check->NPC == NULL)
			continue;

		if (check->NPC->scriptFlags & SCF_IGNORE_ENEMIES)
			continue;

		//This NPC specifically flagged to ignore alerts
		if (check->NPC->scriptFlags & SCF_IGNORE_ALERTS)
			continue;

		//This NPC specifically flagged to ignore alerts
		if (!(check->NPC->scriptFlags & SCF_LOOK_FOR_ENEMIES))
			continue;

		//this ent does not participate in group AI
		if (check->NPC->scriptFlags & SCF_NO_GROUPS)
			continue;

		//Skip the requested avoid check if present
		if (check == victim)
			continue;

		//Skip the attacker
		if (check == attacker)
			continue;

		//Must be on the same team
		if (check->client->playerTeam != victim->client->playerTeam)
			continue;

		//Must be alive
		if (check->health <= 0)
			continue;

		if (check->enemy == NULL)
		{
			//only do this if they're not already mad at someone
			const float dist_sq = DistanceSquared(check->r.currentOrigin, victim->r.currentOrigin);
			if (dist_sq > 16384 /*128 squared*/ && !trap->InPVS(victim->r.currentOrigin, check->r.currentOrigin))
			{
#endif
				//not even potentially visible/hearable
				continue;
			}
			//NOTE: this allows sound alerts to still go through doors/PVS if the teammate is within 128 of the victim...
			if (sound_dist <= 0 || dist_sq > snd_dist_sq)
			{
				//out of sound range
#ifdef SP_GAME
				if (!InFOV(victim, radius_ents[i], radius_ents[i]->NPC->stats.hfov, radius_ents[i]->NPC->stats.vfov)
					|| !NPC_ClearLOS(radius_ents[i], victim->currentOrigin))
				{
					//out of FOV or no LOS
					continue;
				}
			}

			//FIXME: This can have a nasty cascading effect if setup wrong...
			G_SetEnemy(radius_ents[i], attacker);
		}
	}
}

/*
-------------------------
G_DeathAlert
-------------------------
*/

constexpr auto DEATH_ALERT_RADIUS = 512;
constexpr auto DEATH_ALERT_SOUND_RADIUS = 512;

static void G_DeathAlert(const gentity_t* victim, gentity_t* attacker)
{
	G_AlertTeam(victim, attacker, DEATH_ALERT_RADIUS, DEATH_ALERT_SOUND_RADIUS);
}

// SJE probe wreck (2026-10-16): a destroyed probe droid leaves its burnt wreck (SJE's
// models/map_objects/imp_mine/probedestroyed.md3) on the floor below it, not solid, removed after
// g_corpseRemovalTime seconds like a body (0 = it stays). Nothing when there is no floor below (a pit, the sky).
constexpr auto PROBE_WRECK_MODEL = "models/map_objects/imp_mine/probedestroyed.md3";
extern cvar_t* g_corpseRemovalTime;

static void G_SpawnProbeWreck(const gentity_t* ent)
{
	trace_t tr;
	vec3_t start = {}, end = {};

	VectorCopy(ent->currentOrigin, start);
	start[2] += 16;
	VectorCopy(start, end);
	end[2] -= 1024;
	gi.trace(&tr, start, nullptr, nullptr, end, ent->s.number, MASK_SOLID, static_cast<EG2_Collision>(0), 0);
	if (tr.startsolid || tr.allsolid || tr.fraction >= 1.0f)
	{
		return;
	}

	gentity_t* wreck = G_Spawn();
	if (!wreck)
	{
		return;
	}
	wreck->classname = "probe_wreck";
	wreck->s.eType = ET_GENERAL;
	wreck->s.modelindex = G_ModelIndex(PROBE_WRECK_MODEL);
	VectorSet(wreck->mins, -24, -24, 0);
	VectorSet(wreck->maxs, 24, 24, 32);
	wreck->contents = 0;
	wreck->clipmask = 0;
	G_SetOrigin(wreck, tr.endpos);
	const vec3_t angles = { 0, ent->currentAngles[YAW], 0 };
	G_SetAngles(wreck, angles);
	if (g_corpseRemovalTime->integer > 0)
	{
		wreck->e_ThinkFunc = thinkF_G_FreeEntity;
		wreck->nextthink = level.time + g_corpseRemovalTime->integer * 1000;
	}
	gi.linkentity(wreck);
}
#else
				if (!InFOV(victim, check, check->NPC->stats.hfov, check->NPC->stats.vfov)
					|| !NPC_ClearLOS2(check, victim->r.currentOrigin))
				{
					//out of FOV or no LOS
					continue;
				}
			}

			//FIXME: This can have a nasty cascading effect if setup wrong...
			G_SetEnemy(check, attacker);
		}
	}
}
#endif

/*
----------------------------------------
DeathFX

Applies appropriate special effects that occur while the entity is dying
Not to be confused with NPC_RemoveBodyEffects (NPC.cpp), which only applies effect when removing the body
----------------------------------------
*/
extern qboolean Jedi_CultistDestroyer(const gentity_t* self);

#ifdef SP_GAME
void DeathFX(const gentity_t* ent)
{
	if (!ent || !ent->client)
	{
		return;
	}

	// team no longer indicates species/race.  NPC_class should be used to identify certain npc types
	vec3_t effect_pos = {}, right = {};

	if (Jedi_CultistDestroyer(NPC))
	{
#else
static int G_DeathFXClass(const gentity_t* ent);
static void G_SpawnProbeWreck(const gentity_t* ent);

void DeathFX(gentity_t* ent)
{
	vec3_t effect_pos = { 0 }, right = { 0 };
	vec3_t default_dir = { 0 };

	if (!ent || !ent->client)
		return;

	VectorSet(default_dir, 0, 0, 1);

	if (Jedi_CultistDestroyer(NPCS.NPC))
	{
#endif
		//destroyer
		AngleVectors(ent->SHR_currentAngles, NULL, right, NULL);
		VectorMA(ent->SHR_currentOrigin, 10, right, effect_pos);
		effect_pos[2] -= 15;
#ifdef SP_GAME
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
#else
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		VectorMA(effect_pos, -20, right, effect_pos);
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
#endif
		VectorMA(effect_pos, -20, right, effect_pos);
#ifdef SP_GAME
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/cultist1/misc/anger1");
	}

	switch (ent->client->NPC_class)
	{
#else
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/cultist1/misc/anger1"));
	}

	// team no longer indicates species/race.  NPC_class should be used to identify certain npc types
	switch (G_DeathFXClass(ent))
	{
#endif
	case CLASS_MOUSE:
		VectorCopy(ent->SHR_currentOrigin, effect_pos);
		effect_pos[2] -= 20;
#ifdef SP_GAME
		G_PlayEffect("env/small_explode", effect_pos);
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/mouse/misc/death1");
#else
		G_PlayEffectID(G_EffectIndex("env/small_explode"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/mouse/misc/death1"));
#endif
		break;

	case CLASS_PROBE:
		VectorCopy(ent->SHR_currentOrigin, effect_pos);
		effect_pos[2] += 50;
#ifdef SP_GAME
		G_PlayEffect("explosions/probeexplosion1", effect_pos);
#else
		G_PlayEffectID(G_EffectIndex("explosions/probeexplosion1"), effect_pos, default_dir);
#endif
		G_SpawnProbeWreck(ent); // SJE probe wreck (2026-10-16)
		break;

	case CLASS_ATST:
		AngleVectors(ent->SHR_currentAngles, NULL, right, NULL);
		VectorMA(ent->SHR_currentOrigin, 20, right, effect_pos);
		effect_pos[2] += 180;
#ifdef SP_GAME
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
#else
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
#endif
		VectorMA(effect_pos, -40, right, effect_pos);
#ifdef SP_GAME
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
#else
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
#endif
		break;

	case CLASS_SEEKER:
	case CLASS_REMOTE:
#ifdef SP_GAME
		G_PlayEffect("env/small_explode", ent->currentOrigin);
#else
		G_PlayEffectID(G_EffectIndex("env/small_explode"), ent->r.currentOrigin, default_dir);
#endif
		break;

	case CLASS_GONK:
		VectorCopy(ent->SHR_currentOrigin, effect_pos);
		effect_pos[2] -= 5;
#ifdef SP_GAME
		G_SoundOnEnt(ent, CHAN_AUTO, va("sound/chars/gonk/misc/death%d.wav", Q_irand(1, 3)));
		G_PlayEffect("env/med_explode", effect_pos);
#else
		G_Sound(ent, CHAN_AUTO, G_SoundIndex(va("sound/chars/gonk/misc/death%d.wav", Q_irand(1, 3))));
		G_PlayEffectID(G_EffectIndex("env/med_explode"), effect_pos, default_dir);
#endif
		break;

		// should list all remaining droids here, hope I didn't miss any
	case CLASS_R2D2:
		VectorCopy(ent->SHR_currentOrigin, effect_pos);
		effect_pos[2] -= 10;
#ifdef SP_GAME
		G_PlayEffect("env/med_explode", effect_pos);
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/mark2/misc/mark2_explo");
#else
		G_PlayEffectID(G_EffectIndex("env/med_explode"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/mark2/misc/mark2_explo"));
#endif
		break;

	case CLASS_PROTOCOL: //??
	case CLASS_R5D2:
		VectorCopy(ent->SHR_currentOrigin, effect_pos);
		effect_pos[2] -= 10;
#ifdef SP_GAME
		G_PlayEffect("env/med_explode", effect_pos);
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/mark2/misc/mark2_explo");
#else
		G_PlayEffectID(G_EffectIndex("env/med_explode"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/mark2/misc/mark2_explo"));
#endif
		break;

	case CLASS_MARK2:
		VectorCopy(ent->SHR_currentOrigin, effect_pos);
		effect_pos[2] -= 15;
#ifdef SP_GAME
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/mark2/misc/mark2_explo");
#else
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/mark2/misc/mark2_explo"));
#endif
		break;

	case CLASS_INTERROGATOR:
		VectorCopy(ent->SHR_currentOrigin, effect_pos);
		effect_pos[2] -= 15;
#ifdef SP_GAME
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/interrogator/misc/int_droid_explo");
#else
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/interrogator/misc/int_droid_explo"));
#endif
		break;

	case CLASS_MARK1:
		AngleVectors(ent->SHR_currentAngles, NULL, right, NULL);
		VectorMA(ent->SHR_currentOrigin, 10, right, effect_pos);
		effect_pos[2] -= 15;
#ifdef SP_GAME
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
#else
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
#endif
		VectorMA(effect_pos, -20, right, effect_pos);
#ifdef SP_GAME
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
#else
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
#endif
		VectorMA(effect_pos, -20, right, effect_pos);
#ifdef SP_GAME
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/mark1/misc/mark1_explo");
		break;

	case CLASS_SENTRY:
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/sentry/misc/sentry_explo");
#else
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/mark1/misc/mark1_explo"));
		break;

	case CLASS_SENTRY:
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/sentry/misc/sentry_explo"));
#endif
		VectorCopy(ent->SHR_currentOrigin, effect_pos);
#ifdef SP_GAME
		G_PlayEffect("env/med_explode", effect_pos);
#else
		G_PlayEffectID(G_EffectIndex("env/med_explode"), effect_pos, default_dir);
#endif
		break;

	case CLASS_ROCKETTROOPER:
		AngleVectors(ent->SHR_currentAngles, NULL, right, NULL);
		VectorMA(ent->SHR_currentOrigin, 10, right, effect_pos);
		effect_pos[2] -= 15;
#ifdef SP_GAME
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
#else
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
#endif
		VectorMA(effect_pos, -20, right, effect_pos);
#ifdef SP_GAME
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
#else
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
#endif
		VectorMA(effect_pos, -20, right, effect_pos);
#ifdef SP_GAME
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/mark1/misc/mark1_explo");
#else
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/mark1/misc/mark1_explo"));
#endif
		break;

	case CLASS_BOBAFETT:
	case CLASS_MANDO:
		AngleVectors(ent->SHR_currentAngles, NULL, right, NULL);
		VectorMA(ent->SHR_currentOrigin, 10, right, effect_pos);
		effect_pos[2] -= 15;
#ifdef SP_GAME
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
#else
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
#endif
		VectorMA(effect_pos, -20, right, effect_pos);
#ifdef SP_GAME
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/mark1/misc/mark1_explo");
		break;

	case CLASS_SBD:
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/SBD/misc/death2");
		AngleVectors(ent->currentAngles, nullptr, right, nullptr);
		VectorMA(ent->currentOrigin, 10, right, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
		VectorMA(effect_pos, -20, right, effect_pos);
#else
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		VectorMA(effect_pos, -20, right, effect_pos);
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/mark1/misc/mark1_explo"));
		break;

	case CLASS_SBD:
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/SBD/misc/death2"));
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		break;

	case CLASS_DROIDEKA:
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/battledroid/misc/death3"));
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
#endif
		break;

	case CLASS_BATTLEDROID:
		VectorCopy(ent->SHR_currentOrigin, effect_pos);
#ifdef SP_GAME
		G_PlayEffect("env/small_explode2", effect_pos);
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/battledroid/misc/death2");
#else
		G_PlayEffectID(G_EffectIndex("env/med_explode"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/battledroid/misc/death2"));
#endif
		break;

	case CLASS_GALAKMECH:
	case CLASS_ASSASSIN_DROID:
	case CLASS_HAZARD_TROOPER:
		AngleVectors(ent->SHR_currentAngles, NULL, right, NULL);
		VectorMA(ent->SHR_currentOrigin, 10, right, effect_pos);
		effect_pos[2] -= 15;
#ifdef SP_GAME
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
#else
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
#endif
		VectorMA(effect_pos, -20, right, effect_pos);
#ifdef SP_GAME
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
#else
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
#endif
		VectorMA(effect_pos, -20, right, effect_pos);
#ifdef SP_GAME
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/mark1/misc/mark1_explo");
		break;

	case CLASS_DROIDEKA:
		VectorCopy(ent->currentOrigin, effect_pos);
		G_PlayEffect("env/small_explode", effect_pos);
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/droideka/foldin");
#else
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/mark1/misc/mark1_explo"));
#endif
		break;

	case CLASS_DESANN:
	case CLASS_VADER:
	case CLASS_SITHLORD:
#ifdef SP_GAME
		AngleVectors(ent->currentAngles, nullptr, right, nullptr);
		VectorMA(ent->currentOrigin, 10, right, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffect("force/desannDeath", effect_pos);
		break;

	case CLASS_TAVION:
		AngleVectors(ent->currentAngles, nullptr, right, nullptr);
		VectorMA(ent->currentOrigin, 10, right, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffect("force/sithlorddeath", effect_pos);
		break;

	case CLASS_ALORA:
		AngleVectors(ent->currentAngles, nullptr, right, nullptr);
		VectorMA(ent->currentOrigin, 10, right, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffect("force/sithdeath", effect_pos);
		break;

	case CLASS_LUKE:
		AngleVectors(ent->currentAngles, nullptr, right, nullptr);
		VectorMA(ent->currentOrigin, 10, right, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffect("force/LukeDeath", effect_pos);
		break;

	case CLASS_SHADOWTROOPER:
		AngleVectors(ent->currentAngles, nullptr, right, nullptr);
		VectorMA(ent->currentOrigin, 10, right, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffect("force/LukeDeath", effect_pos);
		break;

	case CLASS_MORGANKATARN:
		AngleVectors(ent->currentAngles, nullptr, right, nullptr);
		VectorMA(ent->currentOrigin, 10, right, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffect("force/JediDeath", effect_pos);
		break;

	default:
		if (ent->s.number)
		{
			G_SoundOnEnt(ent, CHAN_AUTO, "sound/player/death.mp3");
		}
		break;
	}
}

static void G_SetMissionStatusText(const gentity_t* attacker, const int mod)
{
	if (statusTextIndex >= 0)
	{
		return;
	}

	if (mod == MOD_FALLING)
	{
		//fell to your death
		statusTextIndex = STAT_WATCHYOURSTEP;
	}
	else if (mod == MOD_CRUSH)
	{
		//crushed
		statusTextIndex = STAT_JUDGEMENTMUCHDESIRED;
	}
	else if (attacker && Q_stricmp("trigger_hurt", attacker->classname) == 0)
	{
		//Killed by something that should have been clearly dangerous
		//		statusTextIndex = Q_irand( IGT_JUDGEMENTDESIRED, IGT_JUDGEMENTMUCHDESIRED );
		statusTextIndex = STAT_JUDGEMENTMUCHDESIRED;
	}
	else if (attacker && attacker->s.number != 0 && attacker->client && attacker->client->playerTeam == TEAM_PLAYER)
	{
		//killed by a teammate
		statusTextIndex = STAT_INSUBORDINATION;
	}
}

void G_MakeTeamVulnerable()
{
	const gentity_t* self = &g_entities[0];
	if (!self->client)
	{
		return;
	}
	for (int i = 0; i < globals.num_entities; i++)
	{
		if (!PInUse(i))
			continue;
		gentity_t* ent = &g_entities[i];
		if (!ent->client)
		{
			continue;
		}
		if (ent->client->playerTeam != TEAM_PLAYER)
		{
			continue;
		}
		if (!(ent->flags & FL_UNDYING))
		{
			continue;
		}
		ent->flags &= ~FL_UNDYING;
		const int newhealth = Q_irand(5, 40);
		if (ent->health > newhealth)
		{
			ent->health = newhealth;
		}
	}
}

void G_StartMatrixEffect(const gentity_t* ent, const int me_flags = 0, const int length = 1000,
	const float time_scale = 0.0f, const int spin_time = 0)
{
	//FIXME: allow them to specify a different focal entity or point?
	if (g_timescale->value != 1.0 || in_camera)
	{
		//already in some slow-mo mode or in_camera
		return;
	}

	gentity_t* matrix = G_Spawn();
	if (matrix)
	{
		G_SetOrigin(matrix, ent->currentOrigin);
		gi.linkentity(matrix);
		matrix->s.otherEntityNum = ent->s.number;
		matrix->e_clThinkFunc = clThinkF_CG_MatrixEffect;
		matrix->s.eType = ET_THINKER;
		matrix->svFlags |= SVF_BROADCAST; // Broadcast to all clients
		matrix->s.time = level.time;
		matrix->s.eventParm = length;
		matrix->s.boltInfo = me_flags;
		matrix->s.time2 = spin_time;
		matrix->s.angles2[0] = time_scale;
	}
}

void G_StartStasisEffect(const gentity_t* ent, const int me_flags = 0, const int length = 1000,
	const float time_scale = 0.0f, const int spin_time = 0)
{
	if (g_timescale->value != 1.0 || in_camera)
	{
		//already in some slow-mo mode or in_camera
		return;
	}

	gentity_t* stasis = G_Spawn();
	if (stasis)
	{
		G_SetOrigin(stasis, ent->currentOrigin);
		gi.linkentity(stasis);
		stasis->s.otherEntityNum = ent->s.number;
		stasis->e_clThinkFunc = clThinkF_CG_StasisEffect;
		stasis->s.eType = ET_THINKER;
		stasis->svFlags |= SVF_BROADCAST; // Broadcast to all clients
		stasis->s.time = level.time;
		stasis->s.eventParm = length;
		stasis->s.boltInfo = me_flags;
		stasis->s.time2 = spin_time;
		stasis->s.angles2[0] = time_scale;
	}
}

static qhandle_t ItemActivateSound = 0;
extern cvar_t* g_IconBackgroundSlow;

void G_StartNextItemEffect(gentity_t* ent, const int me_flags = 0, const int length = 1000,
	const float time_scale = 0.0f, const int spin_time = 0)
{
	static qboolean registered = qfalse;

	if (!registered)
	{
		ItemActivateSound = G_SoundIndex("sound/effects/Iconbackground.mp3");
		registered = qtrue;
	}
	if (g_timescale->value != 1.0 || in_camera)
	{
		//already in some slow-mo mode or in_camera
		return;
	}

	if (!g_IconBackgroundSlow->integer)
	{
		//already in some slow-mo mode or in_camera
		return;
	}

	gentity_t* stasis = G_Spawn();
	if (stasis)
	{
		G_SetOrigin(stasis, ent->currentOrigin);
		gi.linkentity(stasis);
		stasis->s.otherEntityNum = ent->s.number;
		stasis->e_clThinkFunc = clThinkF_CG_StasisEffect;
		stasis->s.eType = ET_THINKER;
		stasis->svFlags |= SVF_BROADCAST; // Broadcast to all clients
		stasis->s.time = level.time;
		stasis->s.eventParm = length;
		stasis->s.boltInfo = me_flags;
		stasis->s.time2 = spin_time;
		stasis->s.angles2[0] = time_scale;
		G_AddEvent(ent, EV_GENERAL_SOUND, ItemActivateSound);
	}
}

static qboolean G_JediInRoom(vec3_t from)
{
	for (int i = 1; i < globals.num_entities; i++)
	{
		if (!PInUse(i))
		{
			continue;
		}
		const gentity_t* ent = &g_entities[i];
		if (!ent->NPC)
		{
			continue;
		}
		if (ent->health <= 0)
		{
			continue;
		}
		if (ent->s.eFlags & EF_NODRAW)
		{
			continue;
		}
		if (ent->s.weapon != WP_SABER)
		{
			continue;
		}
		if (!gi.inPVS(ent->currentOrigin, from))
		{
			continue;
		}
		return qtrue;
	}
	return qfalse;
}

extern qboolean WP_SaberWearHiltHit(gentity_t* ent, const char* surfName, saberType_t saberType);

qboolean G_GetHitLocFromSurfName(gentity_t* ent, const char* surfName, int* hit_loc, vec3_t point, vec3_t dir,
	vec3_t blade_dir, const int mod, const saberType_t saber_type)
{
	qboolean dismember = qfalse;

	*hit_loc = HL_NONE;

	if (!surfName || !surfName[0])
	{
		return qfalse;
	}

	if (!ent->client)
	{
		return qfalse;
	}

	if (ent->client
		&& (ent->client->NPC_class == CLASS_R2D2
			|| ent->client->NPC_class == CLASS_R5D2
			|| ent->client->NPC_class == CLASS_GONK
			|| ent->client->NPC_class == CLASS_MOUSE
			|| ent->client->NPC_class == CLASS_SEEKER
			|| ent->client->NPC_class == CLASS_INTERROGATOR
			|| ent->client->NPC_class == CLASS_SENTRY
			|| ent->client->NPC_class == CLASS_PROBE
			|| ent->client->NPC_class == CLASS_SBD
			|| ent->client->NPC_class == CLASS_DROIDEKA))
	{
		//we don't care about per-surface hit-locations or dismemberment for these guys
		return qfalse;
	}

	if (!Q_stricmp("md_dro_sn", ent->NPC_type)
		|| !Q_stricmp("md_dro_am", ent->NPC_type))
	{
		//we don't care about per-surface hit-locations or dismemberment for these guys
		return qfalse;
	}

	if (ent->client && ent->client->NPC_class == CLASS_ATST)
	{
		//FIXME: almost impossible to hit these... perhaps we should
		//		check for splashDamage and do radius damage to these parts?
		//		Or, if we ever get bbox G2 traces, that may fix it, too
		if (!Q_stricmp("head_light_blaster_cann", surfName))
		{
			*hit_loc = HL_ARM_LT;
		}
		else if (!Q_stricmp("head_concussion_charger", surfName))
		{
			*hit_loc = HL_ARM_RT;
		}
		return qfalse;
	}
	if (ent->client && ent->client->NPC_class == CLASS_MARK1)
	{
		if (!Q_stricmp("l_arm", surfName))
		{
			*hit_loc = HL_ARM_LT;
		}
		else if (!Q_stricmp("r_arm", surfName))
		{
			*hit_loc = HL_ARM_RT;
		}
		else if (!Q_stricmp("torso_front", surfName))
		{
			*hit_loc = HL_CHEST;
		}
		else if (!Q_stricmp("torso_tube1", surfName))
		{
			*hit_loc = HL_GENERIC1;
		}
		else if (!Q_stricmp("torso_tube2", surfName))
		{
			*hit_loc = HL_GENERIC2;
		}
		else if (!Q_stricmp("torso_tube3", surfName))
		{
			*hit_loc = HL_GENERIC3;
		}
		else if (!Q_stricmp("torso_tube4", surfName))
		{
			*hit_loc = HL_GENERIC4;
		}
		else if (!Q_stricmp("torso_tube5", surfName))
		{
			*hit_loc = HL_GENERIC5;
		}
		else if (!Q_stricmp("torso_tube6", surfName))
		{
			*hit_loc = HL_GENERIC6;
		}
		return qfalse;
	}
	if (ent->client && ent->client->NPC_class == CLASS_MARK2)
	{
		if (!Q_stricmp("torso_canister1", surfName))
		{
			*hit_loc = HL_GENERIC1;
		}
		else if (!Q_stricmp("torso_canister2", surfName))
		{
			*hit_loc = HL_GENERIC2;
		}
		else if (!Q_stricmp("torso_canister3", surfName))
		{
			*hit_loc = HL_GENERIC3;
		}
		return qfalse;
	}
	if (ent->client && ent->client->NPC_class == CLASS_GALAKMECH)
	{
		if (!Q_stricmp("torso_antenna", surfName) || !Q_stricmp("torso_antenna_base", surfName))
		{
			*hit_loc = HL_GENERIC1;
		}
		else if (!Q_stricmp("torso_shield", surfName))
		{
			*hit_loc = HL_GENERIC2;
		}
		else
		{
			*hit_loc = HL_CHEST;
		}
		return qfalse;
	}

	//FIXME: check the hit_loc and hitDir against the cap tag for the place
	//where the split will be- if the hit dir is roughly perpendicular to
	//the direction of the cap, then the split is allowed, otherwise we
	//hit it at the wrong angle and should not dismember...
	const int actual_time = cg.time ? cg.time : level.time;
	if (!Q_stricmpn("hips", surfName, 4))
	{
		//FIXME: test properly for legs
		*hit_loc = HL_WAIST;
		if (ent->client != nullptr && ent->ghoul2.size())
		{
			mdxaBone_t boltMatrix = {};
			vec3_t tag_org = {}, angles = {};

			VectorSet(angles, 0, ent->currentAngles[YAW], 0);
			if (ent->kneeLBolt >= 0)
			{
				gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, ent->kneeLBolt,
					&boltMatrix, angles, ent->currentOrigin,
					actual_time, nullptr, ent->s.modelScale);
				gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, tag_org);
				if (DistanceSquared(point, tag_org) < 100)
				{
					//actually hit the knee
					*hit_loc = HL_LEG_LT;
				}
			}
			if (*hit_loc == HL_WAIST)
			{
				if (ent->kneeRBolt >= 0)
				{
					gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, ent->kneeRBolt,
						&boltMatrix, angles, ent->currentOrigin,
						actual_time, nullptr, ent->s.modelScale);
					gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, tag_org);
					if (DistanceSquared(point, tag_org) < 100)
					{
						//actually hit the knee
						*hit_loc = HL_LEG_RT;
					}
				}
			}
		}
	}
	else if (!Q_stricmpn("torso", surfName, 5))
	{
		if (!ent->client)
		{
			*hit_loc = HL_CHEST;
		}
		else
		{
			vec3_t t_fwd = {}, t_rt = {}, t_up = {}, dirToImpact = {};
			AngleVectors(ent->client->renderInfo.torsoAngles, t_fwd, t_rt, t_up);
			VectorSubtract(point, ent->client->renderInfo.torsoPoint, dirToImpact);
			const float front_side = DotProduct(t_fwd, dirToImpact);
			const float right_side = DotProduct(t_rt, dirToImpact);
			const float up_side = DotProduct(t_up, dirToImpact);
			if (up_side < -10)
			{
				//hit at waist
				*hit_loc = HL_WAIST;
			}
			else
			{
				//hit on upper torso
				if (right_side > 4)
				{
					*hit_loc = HL_ARM_RT;
				}
				else if (right_side < -4)
				{
					*hit_loc = HL_ARM_LT;
				}
				else if (right_side > 2)
				{
					if (front_side > 0)
					{
						*hit_loc = HL_CHEST_RT;
					}
					else
					{
						*hit_loc = HL_BACK_RT;
					}
				}
				else if (right_side < -2)
				{
					if (front_side > 0)
					{
						*hit_loc = HL_CHEST_LT;
					}
					else
					{
						*hit_loc = HL_BACK_LT;
					}
				}
				else if (up_side > -3 && mod == MOD_SABER)
				{
					*hit_loc = HL_HEAD;
				}
				else if (front_side > 0)
				{
					*hit_loc = HL_CHEST;
				}
				else
				{
					*hit_loc = HL_BACK;
				}
			}
		}
	}
	else if (!Q_stricmpn("body", surfName, 5))
	{
		if (!ent->client)
		{
			*hit_loc = HL_CHEST;
		}
		else
		{
			vec3_t t_fwd = {}, t_rt = {}, t_up = {}, dirToImpact = {};
			AngleVectors(ent->client->renderInfo.torsoAngles, t_fwd, t_rt, t_up);
			VectorSubtract(point, ent->client->renderInfo.torsoPoint, dirToImpact);
			const float front_side = DotProduct(t_fwd, dirToImpact);
			const float right_side = DotProduct(t_rt, dirToImpact);
			const float up_side = DotProduct(t_up, dirToImpact);
			if (up_side < -10)
			{
				//hit at waist
				*hit_loc = HL_WAIST;
			}
			else
			{
				//hit on upper torso
				if (right_side > 4)
				{
					*hit_loc = HL_ARM_RT;
				}
				else if (right_side < -4)
				{
					*hit_loc = HL_ARM_LT;
				}
				else if (right_side > 2)
				{
					if (front_side > 0)
					{
						*hit_loc = HL_CHEST_RT;
					}
					else
					{
						*hit_loc = HL_BACK_RT;
					}
				}
				else if (right_side < -2)
				{
					if (front_side > 0)
					{
						*hit_loc = HL_CHEST_LT;
					}
					else
					{
						*hit_loc = HL_BACK_LT;
					}
				}
				else if (up_side > -3 && mod == MOD_SABER)
				{
					*hit_loc = HL_HEAD;
				}
				else if (front_side > 0)
				{
					*hit_loc = HL_CHEST;
				}
				else
				{
					*hit_loc = HL_BACK;
				}
			}
		}
	}
	else if (!Q_stricmpn("head", surfName, 4))
	{
		*hit_loc = HL_HEAD;
	}
	else if (!Q_stricmpn("r_arm", surfName, 5))
	{
		*hit_loc = HL_ARM_RT;
		if (ent->client != nullptr && ent->ghoul2.size())
		{
			mdxaBone_t boltMatrix = {};
			vec3_t angles = {};

			VectorSet(angles, 0, ent->currentAngles[YAW], 0);
			if (ent->handRBolt >= 0)
			{
				vec3_t tag_org = {};
				gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, ent->handRBolt,
					&boltMatrix, angles, ent->currentOrigin,
					actual_time, nullptr, ent->s.modelScale);
				gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, tag_org);
				if (DistanceSquared(point, tag_org) < 256)
				{
					//actually hit the hand
					*hit_loc = HL_HAND_RT;
				}
			}
		}
	}
	else if (!Q_stricmpn("l_arm", surfName, 5))
	{
		*hit_loc = HL_ARM_LT;
		if (ent->client != nullptr && ent->ghoul2.size())
		{
			mdxaBone_t boltMatrix = {};
			vec3_t angles = {};

			VectorSet(angles, 0, ent->currentAngles[YAW], 0);
			if (ent->handLBolt >= 0)
			{
				vec3_t tag_org = {};
				gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, ent->handLBolt,
					&boltMatrix, angles, ent->currentOrigin,
					actual_time, nullptr, ent->s.modelScale);
				gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, tag_org);
				if (DistanceSquared(point, tag_org) < 256)
				{
					//actually hit the hand
					*hit_loc = HL_HAND_LT;
				}
			}
		}
	}
	else if (!Q_stricmpn("r_leg", surfName, 5))
	{
		*hit_loc = HL_LEG_RT;
		if (ent->client != nullptr && ent->ghoul2.size())
		{
			mdxaBone_t boltMatrix = {};
			vec3_t angles = {};

			VectorSet(angles, 0, ent->currentAngles[YAW], 0);
			if (ent->footRBolt >= 0)
			{
				vec3_t tag_org = {};
				gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, ent->footRBolt,
					&boltMatrix, angles, ent->currentOrigin,
					actual_time, nullptr, ent->s.modelScale);
				gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, tag_org);
				if (DistanceSquared(point, tag_org) < 100)
				{
					//actually hit the foot
					*hit_loc = HL_FOOT_RT;
				}
			}
		}
	}
	else if (!Q_stricmpn("l_leg", surfName, 5))
	{
		*hit_loc = HL_LEG_LT;
		if (ent->client != nullptr && ent->ghoul2.size())
		{
			mdxaBone_t boltMatrix = {};
			vec3_t angles = {};

			VectorSet(angles, 0, ent->currentAngles[YAW], 0);
			if (ent->footLBolt >= 0)
			{
				vec3_t tag_org = {};
				gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, ent->footLBolt,
					&boltMatrix, angles, ent->currentOrigin,
					actual_time, nullptr, ent->s.modelScale);
				gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, tag_org);
				if (DistanceSquared(point, tag_org) < 100)
				{
					//actually hit the foot
					*hit_loc = HL_FOOT_LT;
				}
			}
		}
	}
	else if (mod == MOD_SABER && WP_SaberWearHiltHit(ent, surfName, saber_type))
	{
		//saber hit on a breakable staff's hilt: it wears down (wp_saberblocking.cpp)
		*hit_loc = HL_HAND_RT;
	}
	else if (!Q_stricmpn("r_hand", surfName, 6) || !Q_stricmpn("w_", surfName, 2))
	{
		//right hand or weapon
		//FIXME: if hit weapon, chance of breaking saber (if sabers.cfg entry shows it as breakable)
		//			if breaks, remove saber and replace with the 2 replacement sabers (preserve color, length, etc.)
		*hit_loc = HL_HAND_RT;
	}
	else if (!Q_stricmpn("l_hand", surfName, 6))
	{
		*hit_loc = HL_HAND_LT;
	}
	else if (ent->client && ent->client->ps.powerups[PW_GALAK_SHIELD] && !Q_stricmp("force_shield", surfName))
	{
		*hit_loc = HL_GENERIC2;
	}
#ifdef _DEBUG
	else
	{
		//Com_Printf("ERROR: surface %s `does not belong to any hitLocation!!!\n", surfName);
	}
#endif //_DEBUG

	if (g_dismemberProbabilities->value > 0.0f && !in_camera)
	{
		dismember = qtrue;
	}
	else if (ent->client &&
		(ent->client->NPC_class == CLASS_PROTOCOL ||
			ent->client->NPC_class == CLASS_ASSASSIN_DROID ||
			ent->client->NPC_class == CLASS_DROIDEKA ||
			ent->client->NPC_class == CLASS_SABER_DROID))
	{
		dismember = qtrue;
	}
	else if (g_dismemberProbabilities->value > 0.0f && !in_camera || ent->client && !ent->client->dismembered) // SJE: client can be NULL here
	{
		if (dir && (dir[0] || dir[1] || dir[2]) &&
			blade_dir && (blade_dir[0] || blade_dir[1] || blade_dir[2]))
		{
			//we care about direction (presumably for dismemberment)
			if (g_dismemberProbabilities->value <= 0.0f || G_Dismemberable(ent, *hit_loc))
			{
				//the probability let us continue
				const char* tag_name = nullptr;
				float aoa = 0.5f;
				//dir must be roughly perpendicular to the hit_loc's cap bolt
				switch (*hit_loc)
				{
				case HL_LEG_RT:
					tag_name = "*hips_cap_r_leg";
					break;
				case HL_LEG_LT:
					tag_name = "*hips_cap_l_leg";
					break;
				case HL_WAIST:
					tag_name = "*hips_cap_torso";
					aoa = 0.25f;
					break;
				case HL_CHEST_RT:
				case HL_ARM_RT:
				case HL_BACK_LT:
					tag_name = "*torso_cap_r_arm";
					break;
				case HL_CHEST_LT:
				case HL_ARM_LT:
				case HL_BACK_RT:
					tag_name = "*torso_cap_l_arm";
					break;
				case HL_HAND_RT:
					tag_name = "*r_arm_cap_r_hand";
					break;
				case HL_HAND_LT:
					tag_name = "*l_arm_cap_l_hand";
					break;
				case HL_HEAD:
					tag_name = "*torso_cap_head";
					aoa = 0.25f;
					break;
				case HL_CHEST:
				case HL_BACK:
				case HL_FOOT_RT:
				case HL_FOOT_LT:
				default:
					//no dismemberment possible with these, so no checks needed
					break;
				}
				if (tag_name)
				{
					const int tag_bolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], tag_name);
					if (tag_bolt != -1)
					{
						mdxaBone_t boltMatrix = {};
						vec3_t tag_org = {}, tag_dir = {}, angles = {};
						VectorSet(angles, 0, ent->currentAngles[YAW], 0);
						gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, tag_bolt,
							&boltMatrix, angles, ent->currentOrigin,
							actual_time, nullptr, ent->s.modelScale);
						gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, tag_org);
						gi.G2API_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_Y, tag_dir);
						if (DistanceSquared(point, tag_org) < 256)
						{
							//hit close
							float dot = DotProduct(dir, tag_dir);
							if (dot < aoa && dot > -aoa)
							{
								//hit roughly perpendicular
								dot = DotProduct(blade_dir, tag_dir);
								if (dot < aoa && dot > -aoa)
								{
									//blade was roughly perpendicular
									dismember = qtrue;
								}
							}
						}
					}
				}
			}
		}
	}
	return dismember;
}

int G_GetHitLocation(const gentity_t* target, const vec3_t ppoint)
{
#else
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/desannDeath"), effect_pos, default_dir);
		break;

	case CLASS_TAVION:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/sithlorddeath"), effect_pos, default_dir);
		break;

	case CLASS_ALORA:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/sithdeath"), effect_pos, default_dir);
		break;

	case CLASS_LUKE:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/LukeDeath"), effect_pos, default_dir);
		break;

	case CLASS_SHADOWTROOPER:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/LukeDeath"), effect_pos, default_dir);
		break;

	case CLASS_MORGANKATARN:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/JediDeath"), effect_pos, default_dir);
		break;

	default:
		if (!(ent->r.svFlags & SVF_BOT))
		{
			G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/player/death.mp3"));
		}
		break;
	}
}

qboolean G_HeavyMelee(const gentity_t* attacker)
{
	if (level.gametype == GT_SIEGE
		&& attacker
		&& attacker->client
		&& attacker->client->siegeClass != -1
		&& bgSiegeClasses[attacker->client->siegeClass].classflags & 1 << CFL_HEAVYMELEE)
	{
		return qtrue;
	}
	return qfalse;
}

int G_GetHitLocation(const gentity_t* target, vec3_t ppoint)
{
#endif
	vec3_t point = { 0 }, point_dir = { 0 };
	vec3_t forward = { 0 }, right = { 0 }, up = { 0 };
	vec3_t tangles = { 0 }, tcenter = { 0 };
	int vertical = 0, Forward = 0, lateral = 0;

	// get target forward, right and up
	if (target->client)
	{
		// ignore player's pitch and roll
		VectorSet(tangles, 0, target->SHR_currentAngles[YAW], 0);
	}

	AngleVectors(tangles, forward, right, up);

	// get center of target
	VectorAdd(target->SHR_absmin, target->SHR_absmax, tcenter);
	VectorScale(tcenter, 0.5, tcenter);

	// get impact point
	if (ppoint && !VectorCompare(ppoint, vec3_origin))
	{
		VectorCopy(ppoint, point);
	}
	else
	{
		return HL_NONE;
	}
	VectorSubtract(point, tcenter, point_dir);
	VectorNormalize(point_dir);

	//Get bottom to top (Vertical) position index
	const float udot = DotProduct(up, point_dir);
	if (udot > .800)
	{
		vertical = 4;
	}
	else if (udot > .400)
	{
		vertical = 3;
	}
	else if (udot > -.333)
	{
		vertical = 2;
	}
	else if (udot > -.666)
	{
		vertical = 1;
	}
	else
	{
		vertical = 0;
	}

	// Get back to front (forward) position index.
	const float fdot = DotProduct(forward, point_dir);
	if (fdot > .666)
	{
		Forward = 4;
	}
	else if (fdot > .333)
	{
		Forward = 3;
	}
	else if (fdot > -.333)
	{
		Forward = 2;
	}
	else if (fdot > -.666)
	{
		Forward = 1;
	}
	else
	{
		Forward = 0;
	}

	// Get left to right (lateral) position index.
	const float rdot = DotProduct(right, point_dir);
	if (rdot > .666)
	{
		lateral = 4;
	}
	else if (rdot > .333)
	{
		lateral = 3;
	}
	else if (rdot > -.333)
	{
		lateral = 2;
	}
	else if (rdot > -.666)
	{
		lateral = 1;
	}
	else
	{
		lateral = 0;
	}

	const int hit_loc = vertical * 25 + Forward * 5 + lateral;

	if (hit_loc <= 10)
	{
		// Feet.
		if (rdot > 0)
		{
			return HL_FOOT_RT;
		}
		return HL_FOOT_LT;
	}
	if (hit_loc <= 50)
	{
		// Legs.
		if (rdot > 0)
		{
			return HL_LEG_RT;
		}
		return HL_LEG_LT;
	}
	if (hit_loc == 56 || hit_loc == 60 || hit_loc == 61 || hit_loc == 65 || hit_loc == 66 || hit_loc == 70)
	{
		// Hands.
		if (rdot > 0)
		{
			return HL_HAND_RT;
		}
		return HL_HAND_LT;
	}
	if (hit_loc == 83 || hit_loc == 87 || hit_loc == 88 || hit_loc == 92 || hit_loc == 93 || hit_loc == 97)
	{
		// Arms.
		if (rdot > 0)
		{
			return HL_ARM_RT;
		}
		return HL_ARM_LT;
	}
	if (hit_loc >= 107 && hit_loc <= 109 || hit_loc >= 112 && hit_loc <= 114 || hit_loc >= 117 && hit_loc <= 119)
	{
		// Head.
		return HL_HEAD;
	}
	if (udot < 0.3)
	{
		return HL_WAIST;
	}
	if (fdot < 0)
	{
		if (rdot > 0.4)
		{
			return HL_BACK_RT;
		}
		if (rdot < -0.4)
		{
			return HL_BACK_LT;
		}
		if (fdot < 0)
		{
			return HL_BACK;
		}
	}
	else
	{
		if (rdot > 0.3)
		{
			return HL_CHEST_RT;
		}
		if (rdot < -0.3)
		{
			return HL_CHEST_LT;
		}
		if (fdot < 0)
		{
			return HL_CHEST;
		}
	}
	return HL_NONE;
}

#ifdef SP_GAME
int G_PickPainAnim(const gentity_t* self, const vec3_t point, int hit_loc = HL_NONE)
{
	if (hit_loc == HL_NONE)
	{
		hit_loc = G_GetHitLocation(self, point);
	}
	switch (hit_loc)
	{
	case HL_FOOT_RT:
		return BOTH_PAIN12;
	case HL_FOOT_LT:
		return -1;
	case HL_LEG_RT:
	{
		if (!Q_irand(0, 1))
		{
			return BOTH_PAIN11;
		}
		return BOTH_PAIN13;
	}
	case HL_LEG_LT:
		return BOTH_PAIN14;
	case HL_BACK_RT:
		return BOTH_PAIN7;
	case HL_BACK_LT:
		return Q_irand(BOTH_PAIN15, BOTH_PAIN16);
	case HL_BACK:
	{
		if (!Q_irand(0, 1))
		{
			return BOTH_PAIN1;
		}
		return BOTH_PAIN5;
	}
	case HL_CHEST_RT:
		return BOTH_PAIN3;
	case HL_CHEST_LT:
		return BOTH_PAIN2;
	case HL_WAIST:
	case HL_CHEST:
	{
		if (!Q_irand(0, 3))
		{
			return BOTH_PAIN6;
		}
		if (!Q_irand(0, 2))
		{
			return BOTH_PAIN8;
		}
		if (!Q_irand(0, 1))
		{
			return BOTH_PAIN17;
		}
		return BOTH_PAIN18;
	}
	case HL_ARM_RT:
	case HL_HAND_RT:
		return BOTH_PAIN9;
	case HL_ARM_LT:
	case HL_HAND_LT:
		return BOTH_PAIN10;
	case HL_HEAD:
		return BOTH_PAIN4;
	default:
		return -1;
	}
}

extern void G_BounceMissile(gentity_t* ent, trace_t* trace);

extern qboolean G_CorpseSeenByPlayer(const gentity_t* ent);

// (the parts as bodies: g_limbbody.h, included further down)
static qboolean LimbBody_Think(gentity_t* ent);
static int LimbBody_LookMs(const gentity_t* ent);
static qboolean LimbBody_Kick(gentity_t* ent, const vec3_t add);
static qboolean LimbBody_Has(const gentity_t* ent);

// DH 2026-11-30: cut-off body parts move like things, not like shrapnel (g_limbPhysics 1; 0 = as before). With the
// shrapnel bounce (G_BounceMissile) a part pushed away at 400 units/s lost three quarters of its speed at the first
// touch of the floor and stopped dead there, every part made the same flat hop, and in the air it only spun about the
// upright axis like a top. Now: a push throws it up and away, its own impact (a small bounce off the surface, friction
// along it), a slide on the floor that friction brakes, and a tumble about all three axes that goes with its speed and
// ends flat on the floor.
const float LIMB_RESTITUTION = 0.3f;        // part of the speed into a surface that comes back off it
const float LIMB_FRICTION = 0.55f;          // friction on a surface (x gravity = what brakes a slide)
const float LIMB_SLIDE_BOUNCE = 60.0f;      // on the floor with less bounce than this left: it slides
const float LIMB_SLIDE_START = 40.0f;       // ... if it is this fast along the floor; else it stops
const float LIMB_SLIDE_STOP = 25.0f;        // units/s under which a slide ends
const float LIMB_SPIN_MAX = 720.0f;         // degrees/s
const float LIMB_FLOP_RATE = 7.0f;          // 1/s: on the floor its pitch and roll go to flat at this rate
const float LIMB_WATER_DRAG = 3.0f;         // 1/s: what water takes of its speed
const float LIMB_WATER_LIFT = 0.8f;         // part of gravity the water carries (it sinks slowly)
// (whether a part slides is kept in its bounceCount: unused for a "limb" entity, and saved with it)

static cvar_t* G_LimbPhysicsCvar()
{
	static cvar_t* cv = nullptr;
	if (!cv)
	{
		cv = gi.cvar("g_limbPhysics", "1", CVAR_ARCHIVE);
	}
	return cv;
}

// the spin from here on: 'keep' of what it has, and a new part that goes with 'speed' (pitch most: end over end)
static void LimbSpin(gentity_t* ent, const float keep, const float speed)
{
	EvaluateTrajectory(&ent->s.apos, level.time, ent->currentAngles);
	const float part[3] = { 0.9f, 0.35f, 0.6f };
	for (int i = 0; i < 3; i++)
	{
		float rate = (ent->s.apos.trType == TR_LINEAR ? ent->s.apos.trDelta[i] * keep : 0.0f) + Q_flrand(-1.0f, 1.0f) * speed * part[i];
		if (rate > LIMB_SPIN_MAX)
		{
			rate = LIMB_SPIN_MAX;
		}
		else if (rate < -LIMB_SPIN_MAX)
		{
			rate = -LIMB_SPIN_MAX;
		}
		ent->s.apos.trDelta[i] = rate;
	}
	VectorCopy(ent->currentAngles, ent->s.apos.trBase);
	ent->s.apos.trTime = level.time;
	ent->s.apos.trType = TR_LINEAR;
}

// A saber slice piece (count -1) is the body's own model with the other side cut away: pitch 0 and roll 0 is UPRIGHT,
// as he stood - with the rule for limbs (roll to 0 or 180, any pitch) a cut-off upper body stood on the floor like a
// bust, and slid on upright when it was pushed. It LIES when its pitch or its roll is 90 degrees either way: the
// one of the two that is nearer goes there, the other stays as it is.
static void LimbLieAngles(const vec3_t ang, vec3_t lie)
{
	const float pitch = AngleNormalize180(ang[0]), roll = AngleNormalize180(ang[2]);
	VectorCopy(ang, lie);
	if (fabsf(90.0f - fabsf(pitch)) <= fabsf(90.0f - fabsf(roll)))
	{
		lie[0] = pitch < 0.0f ? -90.0f : 90.0f;
	}
	else
	{
		lie[2] = roll < 0.0f ? -90.0f : 90.0f;
	}
}

// on the floor it flops: its pitch and roll go to the pose it will lie in (quickly at first, then slower) - a slice
// piece to lying, a limb to the flat pose LimbThink turns a stopped limb to; 'yaw_keep' of its turn about the upright
// axis stays
static void LimbFlop(gentity_t* ent, const float yaw_keep)
{
	EvaluateTrajectory(&ent->s.apos, level.time, ent->currentAngles);
	const float yaw_rate = ent->s.apos.trType == TR_LINEAR ? ent->s.apos.trDelta[1] * yaw_keep : 0.0f;
	for (int i = 0; i < 3; i++)
	{
		ent->currentAngles[i] = AngleNormalize180(ent->currentAngles[i]);
	}
	VectorClear(ent->s.apos.trDelta);
	ent->s.apos.trDelta[1] = yaw_rate;
	if (ent->count == -1)
	{
		vec3_t lie = {};
		LimbLieAngles(ent->currentAngles, lie);
		ent->s.apos.trDelta[0] = AngleNormalize180(lie[0] - ent->currentAngles[0]) * LIMB_FLOP_RATE;
		ent->s.apos.trDelta[2] = AngleNormalize180(lie[2] - ent->currentAngles[2]) * LIMB_FLOP_RATE;
		VectorCopy(ent->currentAngles, ent->s.apos.trBase);
		ent->s.apos.trTime = level.time;
		ent->s.apos.trType = TR_LINEAR;
		return;
	}
	if (ent->s.angles2[0] != -1
		&& !(ent->owner && ent->owner->client && ent->owner->client->NPC_class == CLASS_PROTOCOL && ent->count == BOTH_DISMEMBER_TORSO1))
	{
		const float flat = ent->currentAngles[0] > 90.0f || ent->currentAngles[0] < -90.0f ? 180.0f : 0.0f;
		ent->s.apos.trDelta[0] = AngleNormalize180(flat - ent->currentAngles[0]) * LIMB_FLOP_RATE;
	}
	if (ent->s.angles2[2] != -1)
	{
		const float flat = ent->currentAngles[2] > 90.0f || ent->currentAngles[2] < -90.0f ? 180.0f : 0.0f;
		ent->s.apos.trDelta[2] = AngleNormalize180(flat - ent->currentAngles[2]) * LIMB_FLOP_RATE;
	}
	VectorCopy(ent->currentAngles, ent->s.apos.trBase);
	ent->s.apos.trTime = level.time;
	ent->s.apos.trType = TR_LINEAR;
}

// a part is about to be given a new spin: it starts from the pose it has NOW. (A push sets the start time and the rate
// of its turn but not the base: a part that had turned flat where it lay jumped back to the pose it had landed in.)
void G_LimbAngles(gentity_t* limb)
{
	if (!limb || !limb->classname || Q_stricmp("limb", limb->classname) != 0 || !G_LimbPhysicsCvar()->integer)
	{
		return;
	}
	EvaluateTrajectory(&limb->s.apos, level.time, limb->currentAngles);
	VectorCopy(limb->currentAngles, limb->s.apos.trBase);
}

// a part has just been given its speed: its tumble, and for a Force push or pull (by 'by') its weight and its arc
void G_LimbTumble(gentity_t* limb, const gentity_t* by)
{
	if (!limb || !G_LimbPhysicsCvar()->integer)
	{
		return;
	}
	float* v = limb->s.pos.trDelta;
	if (by)
	{
		// a trunk piece is heavy; no two parts fly alike
		const qboolean heavy = limb->maxs[0] >= 6.0f ? qtrue : qfalse;
		VectorScale(v, (heavy ? 0.65f : 1.0f) * Q_flrand(0.85f, 1.15f), v);
		// thrown up and away (it only skimmed the floor: 100 units/s up at 400 along)
		const float lift = heavy ? Q_flrand(0.2f, 0.35f) : Q_flrand(0.3f, 0.55f);
		float along = sqrtf(v[0] * v[0] + v[1] * v[1]);
		const float gravity = g_gravity->value;
		if (gravity > 0 && along > 1.0f)
		{
			const float to[2] = { by->currentOrigin[0] - limb->currentOrigin[0], by->currentOrigin[1] - limb->currentOrigin[1] };
			const float dist = sqrtf(to[0] * to[0] + to[1] * to[1]);
			if (dist > 1.0f && v[0] * to[0] + v[1] * to[1] > 0.7f * along * dist)
			{
				// a PULL: it comes down at his feet. (A pull is twice as fast as a push - 800 units/s: the part flew
				// past him, as far again and more.) How far it goes at this lift, for 1 unit/s along under 1 unit/s^2
				// of gravity: its arc, the hop of its bounce and its slide (LimbImpact, LimbSlideStep).
				const float hit = LIMB_FRICTION * (1.0f + LIMB_RESTITUTION) * lift;
				const float left1 = 1.0f - hit > 0.0f ? 1.0f - hit : 0.0f;
				const float left2 = left1 - hit * LIMB_RESTITUTION > 0.0f ? left1 - hit * LIMB_RESTITUTION : 0.0f;
				const float reach = 2.0f * lift + left1 * 2.0f * LIMB_RESTITUTION * lift + left2 * left2 / (2.0f * LIMB_FRICTION);
				const float most = sqrtf((dist > 70.0f ? dist - 40.0f : 30.0f) * gravity / reach);
				if (along > most)
				{
					v[0] *= most / along;
					v[1] *= most / along;
					along = most;
				}
				v[2] = along * lift;
			}
			else if (v[2] < along * lift)
			{
				v[2] = along * lift;
			}
		}
	}
	limb->bounceCount = 0;
	limb->pushDebounceTime = 0; // (LimbStuck starts over)
	if (LimbBody_Has(limb))
	{
		return; // a body makes its own tumble as it is set going (g_limbbody.h)
	}
	const float speed = VectorLength(v);
	LimbSpin(limb, 0.0f, speed > 120.0f ? speed : 120.0f);
	if (by && limb->count == -1)
	{
		// a slice piece goes over the way it is thrown, its top first (a piece that stands: pitch is its turn about
		// its own left, roll about its own front) - on top of the chance spin
		const float along = sqrtf(v[0] * v[0] + v[1] * v[1]);
		if (along > 1.0f)
		{
			const float turn = DEG2RAD(vectoyaw(v) - limb->currentAngles[1]);
			const float over = along * 0.6f;
			limb->s.apos.trDelta[0] += over * cosf(turn);
			limb->s.apos.trDelta[2] -= over * sinf(turn);
			for (int i = 0; i < 3; i += 2)
			{
				if (limb->s.apos.trDelta[i] > LIMB_SPIN_MAX)
				{
					limb->s.apos.trDelta[i] = LIMB_SPIN_MAX;
				}
				else if (limb->s.apos.trDelta[i] < -LIMB_SPIN_MAX)
				{
					limb->s.apos.trDelta[i] = -LIMB_SPIN_MAX;
				}
			}
		}
	}
}

// --- DH 2026-11-30, stage A: what an impact sounds and looks like (g_limbEffects 1; 0 = silent, no marks) ---
static cvar_t* G_LimbEffectsCvar()
{
	static cvar_t* cv = nullptr;
	if (!cv)
	{
		cv = gi.cvar("g_limbEffects", "1", CVAR_ARCHIVE);
	}
	return cv;
}

// only the living bleed (the classes CG_Limb gives blood to)
static qboolean LimbBleeds(const gentity_t* limb)
{
	if (!limb->owner || !limb->owner->inuse || !limb->owner->client)
	{
		return qfalse;
	}
	switch (limb->owner->client->NPC_class)
	{
	case CLASS_ATST:
	case CLASS_GONK:
	case CLASS_INTERROGATOR:
	case CLASS_MARK1:
	case CLASS_MARK2:
	case CLASS_MOUSE:
	case CLASS_PROBE:
	case CLASS_PROTOCOL:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_REMOTE:
	case CLASS_SEEKER:
	case CLASS_SENTRY:
	case CLASS_SBD:
	case CLASS_BATTLEDROID:
	case CLASS_DROIDEKA:
	case CLASS_OBJECT:
	case CLASS_ASSASSIN_DROID:
	case CLASS_SABER_DROID:
		return qfalse;
	default:
		return qtrue;
	}
}

// a part comes down hard ('into' = its speed into the surface): a thud, and a blood mark where it hit.
// (useDebounceTime = when this part may thud again: unused for a "limb" entity)
static void LimbThud(gentity_t* ent, const trace_t* trace, const float into)
{
	if (into < 150.0f || level.time < ent->useDebounceTime || !G_LimbEffectsCvar()->integer)
	{
		return;
	}
	ent->useDebounceTime = level.time + 400;
	static int s_thudTime = 0, s_thudCount = 0; // three at most in 100 ms: a heap of parts is one noise
	if (level.time - s_thudTime > 100 || level.time < s_thudTime)
	{
		s_thudTime = level.time;
		s_thudCount = 0;
	}
	if (s_thudCount++ < 3)
	{
		// (a small part: the light thud sound/effects/body_slam, the team's choice. It was
		// sound/weapons/impacts/flesh_impact - the sound of a shot hitting a body: "why is the cut off bodypart giving off
		// a blaster impact sound when dropped", 2026-12-02)
		G_SoundOnEnt(ent, CHAN_BODY, ent->maxs[0] >= 6.0f
			? va("sound/player/bodyfall_human%d.wav", Q_irand(1, 3))
			: va("sound/effects/body_slam%d.wav", Q_irand(1, 2)));
	}
	if (trace->plane.normal[2] > -0.5f && LimbBleeds(ent))
	{
		// (the game's own mark shader gfx/effects/bloodsplat; the effects blood/splat_* name images the game does not have)
		CG_ImpactMark(cgi_R_RegisterShader("gfx/effects/bloodsplat"), trace->endpos, trace->plane.normal, Q_flrand(0.0f, 360.0f),
			1.0f, 1.0f, 1.0f, 1.0f, qfalse, ent->maxs[0] >= 6.0f || into > 300.0f ? 9.0f : 5.0f, qfalse);
	}
}

static void LimbImpact(gentity_t* ent, const trace_t* trace)
{
	if (trace->startsolid || trace->allsolid || DotProduct(trace->plane.normal, trace->plane.normal) < 0.5f)
	{
		// stuck in the world: it stays where it is (the caller turns it flat)
		ent->bounceCount = 0;
		G_SetOrigin(ent, ent->currentOrigin);
		gi.linkentity(ent);
		return;
	}
	vec3_t v = {}, vt = {};
	EvaluateTrajectoryDelta(&ent->s.pos, level.time, v);
	const float vn = DotProduct(v, trace->plane.normal);
	VectorMA(v, -vn, trace->plane.normal, vt);
	const float into = vn < 0.0f ? -vn : 0.0f;
	const float bounce = into * LIMB_RESTITUTION;
	LimbThud(ent, trace, into);
	// friction of the impact: it takes as much of the speed along the surface as the part hits it hard
	float along = VectorLength(vt);
	if (along > 0.0f)
	{
		const float left = along - LIMB_FRICTION * (1.0f + LIMB_RESTITUTION) * into;
		VectorScale(vt, left > 0.0f ? left / along : 0.0f, vt);
		along = left > 0.0f ? left : 0.0f;
	}
	VectorAdd(trace->endpos, trace->plane.normal, ent->currentOrigin); // a unit off the surface
	VectorCopy(ent->currentOrigin, ent->s.pos.trBase);
	ent->s.pos.trTime = level.time;
	VectorCopy(trace->plane.normal, ent->pos1);
	if (trace->plane.normal[2] > 0.7f && bounce < LIMB_SLIDE_BOUNCE)
	{
		if (along > LIMB_SLIDE_START)
		{
			// it slides on, and flops flat as it goes
			const qboolean bump = ent->bounceCount && into < 40.0f ? qtrue : qfalse;
			VectorCopy(vt, ent->s.pos.trDelta);
			ent->s.pos.trType = TR_LINEAR;
			ent->bounceCount = 1;
			if (!bump)
			{
				// (a slide that only meets the next face of an uneven floor keeps its turn: a new chance spin at every
				// seam made it twitch)
				LimbSpin(ent, 0.5f, along);
			}
			LimbFlop(ent, 1.0f);
		}
		else
		{
			ent->bounceCount = 0;
			G_SetOrigin(ent, ent->currentOrigin); // it lies (the caller turns it flat)
		}
		gi.linkentity(ent);
		return;
	}
	VectorMA(vt, bounce, trace->plane.normal, ent->s.pos.trDelta);
	ent->s.pos.trType = TR_GRAVITY;
	ent->bounceCount = 0;
	LimbSpin(ent, 0.5f, VectorLength(ent->s.pos.trDelta) * 0.6f);
	gi.linkentity(ent);
}

// one think of a part that slides on the floor: friction; qtrue when the slide has just ended (it lies now)
static qboolean LimbSlideStep(gentity_t* ent)
{
	if (!ent->bounceCount)
	{
		return qfalse;
	}
	if (ent->s.pos.trType != TR_LINEAR || !G_LimbPhysicsCvar()->integer)
	{
		ent->bounceCount = 0; // pushed, gripped or thrown meanwhile
		return qfalse;
	}
	trace_t down;
	vec3_t below = {};
	VectorCopy(ent->currentOrigin, below);
	below[2] -= 6.0f;
	gi.trace(&down, ent->currentOrigin, ent->mins, ent->maxs, below, ent->owner ? ent->owner->s.number : ENTITYNUM_NONE,
		ent->clipmask, static_cast<EG2_Collision>(0), 0);
	VectorCopy(ent->currentOrigin, ent->s.pos.trBase);
	const float dt = (level.time - ent->s.pos.trTime) * 0.001f;
	ent->s.pos.trTime = level.time;
	if (down.fraction == 1.0f && !down.startsolid)
	{
		// the floor has ended under it: it falls on with the speed it has
		ent->bounceCount = 0;
		ent->s.pos.trType = TR_GRAVITY;
		return qfalse;
	}
	const float speed = VectorLength(ent->s.pos.trDelta);
	const float step = dt > 0.0f ? dt : 0.05f;
	float slower = speed - LIMB_FRICTION * (g_gravity->value > 100.0f ? g_gravity->value : 100.0f) * step;
	if (ent->waterlevel)
	{
		slower -= LIMB_WATER_DRAG * speed * step; // under water
	}
	if (slower < LIMB_SLIDE_STOP || speed < 1.0f)
	{
		ent->bounceCount = 0;
		G_SetOrigin(ent, ent->currentOrigin);
		gi.linkentity(ent);
		return qtrue;
	}
	VectorScale(ent->s.pos.trDelta, slower / speed, ent->s.pos.trDelta);
	if (!down.startsolid && down.plane.normal[2] > 0.7f)
	{
		// along the floor it lies on (a slope)
		VectorMA(ent->s.pos.trDelta, -DotProduct(ent->s.pos.trDelta, down.plane.normal), down.plane.normal, ent->s.pos.trDelta);
	}
	// it flops flat as it goes, its turn about the upright axis dies down with its speed
	LimbFlop(ent, slower / speed);
	return qfalse;
}

// water (lava, slime): it takes the part's speed and carries most of its weight - it sinks slowly; a splash where a
// fast part goes in. 'was' = where the part was a think ago.
static void LimbWater(gentity_t* ent, const vec3_t was)
{
	const qboolean in_water = gi.pointcontents(ent->currentOrigin, ent->s.number) & MASK_WATER ? qtrue : qfalse;
	if (in_water && !ent->waterlevel)
	{
		vec3_t v = {};
		EvaluateTrajectoryDelta(&ent->s.pos, level.time, v);
		if (VectorLength(v) > 100.0f)
		{
			trace_t surface;
			gi.trace(&surface, was, vec3_origin, vec3_origin, ent->currentOrigin, ent->s.number, MASK_WATER,
				static_cast<EG2_Collision>(0), 0);
			if (surface.fraction < 1.0f && !surface.startsolid)
			{
				vec3_t axis[3] = { { 0.0f, 0.0f, 1.0f },{ 0.0f, 1.0f, 0.0f },{ 1.0f, 0.0f, 0.0f } };
				G_PlayEffect(surface.contents & CONTENTS_LAVA ? "env/lava_splash" : surface.contents & CONTENTS_SLIME ? "env/acid_splash" : "env/water_impact",
					surface.endpos, axis);
			}
		}
	}
	ent->waterlevel = in_water ? 1 : 0;
	if (!in_water || ent->s.pos.trType != TR_GRAVITY)
	{
		return; // (a slide under water is braked in LimbSlideStep)
	}
	// the fall starts over from here with what the water has done to its speed since the last think
	vec3_t v = {};
	EvaluateTrajectoryDelta(&ent->s.pos, level.time, v);
	float dt = (level.time - ent->s.pos.trTime) * 0.001f;
	if (dt > 0.1f || dt <= 0.0f)
	{
		dt = 0.05f;
	}
	VectorScale(v, 1.0f - LIMB_WATER_DRAG * dt, v);
	v[2] += LIMB_WATER_LIFT * g_gravity->value * dt;
	VectorCopy(ent->currentOrigin, ent->s.pos.trBase);
	VectorCopy(v, ent->s.pos.trDelta);
	ent->s.pos.trTime = level.time;
}

// a moving part that gets nowhere: qtrue when it has just been stopped where it is - it has not come 4 units in half a
// second (wedged between two steep faces, hopping on the spot: it would never lie). And a part that has fallen for
// ten seconds without touching anything is out of the world: it goes.
// (pushDebounceTime = when it is looked at next, pos3 = where it was then: unused for a "limb" entity, saved with it)
static qboolean LimbStuck(gentity_t* ent)
{
	if (ent->s.pos.trType == TR_GRAVITY && !ent->waterlevel && level.time - ent->s.pos.trTime > 10000)
	{
		ent->e_ThinkFunc = thinkF_G_FreeEntity;
		return qfalse;
	}
	if (level.time < ent->pushDebounceTime)
	{
		return qfalse;
	}
	const qboolean stuck = ent->pushDebounceTime && DistanceSquared(ent->currentOrigin, ent->pos3) < 16.0f ? qtrue : qfalse;
	VectorCopy(ent->currentOrigin, ent->pos3);
	ent->pushDebounceTime = level.time + 500;
	if (!stuck)
	{
		return qfalse;
	}
	ent->bounceCount = 0;
	G_SetOrigin(ent, ent->currentOrigin);
	gi.linkentity(ent);
	return qtrue;
}

// a part that lies: is what it lies on still there? A lift that went down left it hanging in the air, one that came up
// swallowed it, a floor that broke away likewise. qtrue when it has just begun to fall or rides something that moves -
// this think is done then.
static qboolean LimbGround(gentity_t* ent)
{
	if (!G_LimbPhysicsCvar()->integer)
	{
		return qfalse;
	}
	const int pass = ent->owner ? ent->owner->s.number : ENTITYNUM_NONE;
	trace_t down;
	vec3_t below = {};
	VectorCopy(ent->currentOrigin, below);
	below[2] -= 4.0f;
	gi.trace(&down, ent->currentOrigin, ent->mins, ent->maxs, below, pass, ent->clipmask, static_cast<EG2_Collision>(0), 0);
	if (down.startsolid || down.allsolid)
	{
		// something has moved into it: onto its top, if that is within 48 units (else it is in the world for good)
		trace_t top;
		vec3_t above = {};
		VectorCopy(ent->currentOrigin, above);
		above[2] += 48.0f;
		gi.trace(&top, above, ent->mins, ent->maxs, ent->currentOrigin, pass, ent->clipmask, static_cast<EG2_Collision>(0), 0);
		if (top.startsolid || top.allsolid || top.fraction == 1.0f)
		{
			return qfalse;
		}
		top.endpos[2] += 1.0f;
		G_SetOrigin(ent, top.endpos);
		gi.linkentity(ent);
		ent->nextthink = level.time + 50;
		return qtrue;
	}
	if (down.fraction == 1.0f)
	{
		// nothing under it any more: it falls
		VectorCopy(ent->currentOrigin, ent->s.pos.trBase);
		VectorClear(ent->s.pos.trDelta);
		ent->s.pos.trTime = level.time;
		ent->s.pos.trType = TR_GRAVITY;
		ent->bounceCount = 0;
		ent->pushDebounceTime = 0;
		ent->nextthink = level.time + 50;
		return qtrue;
	}
	if (down.entityNum < ENTITYNUM_WORLD && g_entities[down.entityNum].inuse && g_entities[down.entityNum].s.pos.trType != TR_STATIONARY)
	{
		// on something that moves (a lift going down): it stays on it
		down.endpos[2] += 1.0f;
		G_SetOrigin(ent, down.endpos);
		gi.linkentity(ent);
		ent->nextthink = level.time + 50;
		return qtrue;
	}
	return qfalse;
}

// (for the cgame: is the parts' own physics on?)
qboolean G_LimbPhysicsOn()
{
	return G_LimbPhysicsCvar()->integer ? qtrue : qfalse;
}

// --- DH 2026-11-30, stage A: what else moves the parts (g_limbPhysics) ---
// a part gets a speed from outside (a blast, a blade, a foot): 'add' goes on top of the speed it has, it wakes if it
// lay. From where it is at this moment - its last think is up to 50 ms old - but not past what is in its way.
void G_LimbKick(gentity_t* limb, const vec3_t add)
{
	if (!limb || !limb->inuse || limb->client || limb->e_ThinkFunc != thinkF_LimbThink || !G_LimbPhysicsCvar()->integer)
	{
		return;
	}
	if (limb->s.pos.trType == TR_LINEAR && !limb->bounceCount)
	{
		return; // held in the grip
	}
	if (LimbBody_Kick(limb, add))
	{
		return; // a body in motion takes it by itself (g_limbBody)
	}
	vec3_t v = {}, now = {};
	VectorCopy(limb->currentOrigin, now);
	if (limb->s.pos.trType != TR_STATIONARY)
	{
		trace_t tr;
		EvaluateTrajectoryDelta(&limb->s.pos, level.time, v);
		EvaluateTrajectory(&limb->s.pos, level.time, now);
		gi.trace(&tr, limb->currentOrigin, limb->mins, limb->maxs, now, limb->owner ? limb->owner->s.number : ENTITYNUM_NONE,
			limb->clipmask, static_cast<EG2_Collision>(0), 0);
		VectorCopy(tr.endpos, now);
	}
	VectorAdd(v, add, v);
	VectorCopy(now, limb->currentOrigin);
	VectorCopy(now, limb->s.pos.trBase);
	VectorCopy(v, limb->s.pos.trDelta);
	limb->s.pos.trTime = level.time;
	limb->s.pos.trType = TR_GRAVITY;
	limb->nextthink = level.time + 50;
	gi.linkentity(limb);
	G_LimbTumble(limb, nullptr);
}

// an explosion - or a shot that lands next to them - throws the parts within 'radius': away from it and up, less the
// further they are, not through a wall. 'strength' = units/s right at its centre.
void G_LimbBlast(const vec3_t origin, const float radius, const float strength)
{
	if (radius < 8.0f || strength < 40.0f || !G_LimbPhysicsCvar()->integer)
	{
		return;
	}
	static gentity_t* blast_list[MAX_GENTITIES]; // (static: too big for the stack; nothing in here comes back in)
	vec3_t mins = {}, maxs = {};
	for (int i = 0; i < 3; i++)
	{
		mins[i] = origin[i] - radius;
		maxs[i] = origin[i] + radius;
	}
	const int count = gi.EntitiesInBox(mins, maxs, blast_list, MAX_GENTITIES);
	for (int i = 0; i < count; i++)
	{
		gentity_t* limb = blast_list[i];
		if (!limb || !limb->inuse || limb->client || limb->e_ThinkFunc != thinkF_LimbThink)
		{
			continue;
		}
		vec3_t dir = {};
		VectorSubtract(limb->currentOrigin, origin, dir);
		const float dist = VectorNormalize(dir);
		if (dist >= radius)
		{
			continue;
		}
		trace_t tr;
		gi.trace(&tr, origin, vec3_origin, vec3_origin, limb->currentOrigin, ENTITYNUM_NONE, MASK_SOLID, static_cast<EG2_Collision>(0), 0);
		if (tr.fraction < 1.0f && !tr.startsolid)
		{
			continue; // a wall between
		}
		const float push = strength * (1.0f - dist / radius) * (limb->maxs[0] >= 6.0f ? 0.65f : 1.0f) * Q_flrand(0.85f, 1.15f);
		if (push < 40.0f)
		{
			continue;
		}
		if (dist < 1.0f)
		{
			VectorSet(dir, 0.0f, 0.0f, 1.0f);
		}
		dir[2] += 0.5f; // up and away
		VectorNormalize(dir);
		vec3_t add = {};
		VectorScale(dir, push, add);
		G_LimbKick(limb, add);
	}
}

// a SWUNG blade throws the parts that lie or slide where it goes through, the way its tip moves. 'tip_old' = where the
// tip was 50 ms ago. Not a piece in flight: the one just cut off has its own way.
// (fly_sound_debounce_time = when a blade or a foot may move this part again: unused for a "limb" entity)
void G_LimbSaberSweep(const gentity_t* owner, const vec3_t base, const vec3_t tip, const vec3_t tip_old)
{
	if (!G_LimbPhysicsCvar()->integer)
	{
		return;
	}
	vec3_t move = {};
#else
static void LimbThink(gentity_t* ent);
void LimbThink(gentity_t* ent);
void G_LimbKickMP(gentity_t* limb, const vec3_t add);

// a SWUNG blade throws the parts that lie or slide where it goes through, the way its tip moves ('tip_old' = where the
// tip was 'dt' seconds ago). Not a part in flight: the one just cut off has its own way.
// (fly_sound_debounce_time = when a blade or a foot may move this part again)
void G_LimbSaberSweep(const gentity_t* owner, const vec3_t base, const vec3_t tip, const vec3_t tip_old, const float dt)
{
	static int sweep_list[MAX_GENTITIES];
	vec3_t move = { 0 }, mins = { 0 }, maxs = { 0 }, blade = { 0 };
	float way = 0.0f, blade_sq = 0.0f;
	int i, count;
	if (!g_limbPhysics.integer || dt <= 0.0f)
	{
		return;
	}
#endif
	VectorSubtract(tip, tip_old, move);
	if (owner && owner->client)
	{
#ifdef SP_GAME
		VectorMA(move, -0.05f, owner->client->ps.velocity, move); // against its owner: carried along is not swung
	}
	const float way = VectorLength(move);
	if (way < 12.0f || way > 400.0f)
	{
#else
		VectorMA(move, -dt, owner->client->ps.velocity, move); // against its owner: carried along is not swung
	}
	way = VectorLength(move);
	if (way < 240.0f * dt || way > 8000.0f * dt)
	{
#endif
		return; // slower than 240 units/s; or no old place yet
	}
#ifdef SP_GAME
	static gentity_t* sweep_list[MAX_GENTITIES];
	vec3_t mins = {}, maxs = {}, blade = {};
	for (int i = 0; i < 3; i++)
	{
#else
	for (i = 0; i < 3; i++)
	{
#endif
		mins[i] = (base[i] < tip[i] ? base[i] : tip[i]) - 12.0f;
		maxs[i] = (base[i] > tip[i] ? base[i] : tip[i]) + 12.0f;
	}
	VectorSubtract(tip, base, blade);
#ifdef SP_GAME
	const float blade_sq = DotProduct(blade, blade);
	const int count = gi.EntitiesInBox(mins, maxs, sweep_list, MAX_GENTITIES);
	for (int i = 0; i < count; i++)
	{
		gentity_t* limb = sweep_list[i];
		if (!limb || !limb->inuse || limb->client || limb->e_ThinkFunc != thinkF_LimbThink
			|| limb->s.pos.trType == TR_GRAVITY || limb->s.pos.trType == TR_LINEAR_STOP || level.time < limb->fly_sound_debounce_time)
		{
			continue;
		}
		// how near the blade it is
		vec3_t to = {}, near_pt = {};
#else
	blade_sq = DotProduct(blade, blade);
	count = trap->EntitiesInBox(mins, maxs, sweep_list, MAX_GENTITIES);
	for (i = 0; i < count; i++)
	{
		gentity_t* limb = &g_entities[sweep_list[i]];
		vec3_t to = { 0 }, near_pt = { 0 }, add = { 0 };
		float t = 0.0f, speed = 0.0f;
		if (!limb->inuse || limb->client || limb->think != LimbThink || (!limb->genericValue7 && !limb->genericValue8)
			|| level.time < limb->fly_sound_debounce_time)
		{
			continue;
		}
#endif
		// how near the blade it is
		VectorSubtract(limb->SHR_currentOrigin, base, to);
#ifdef SP_GAME
		float t = blade_sq > 0.0f ? DotProduct(to, blade) / blade_sq : 0.0f;
#else
		t = blade_sq > 0.0f ? DotProduct(to, blade) / blade_sq : 0.0f;
#endif
		t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
		VectorMA(base, t, blade, near_pt);
		if (Distance(near_pt, limb->SHR_currentOrigin) > 8.0f + limb->SHR_maxs[0])
		{
			continue;
		}
#ifdef SP_GAME
		vec3_t add = {};
		float speed = way * 20.0f * 0.35f; // a third of the blade's speed there
#else
		speed = way / dt * 0.35f; // a third of the blade's speed there
#endif
		if (speed > 380.0f)
		{
			speed = 380.0f;
		}
		VectorScale(move, speed / way, add);
		add[2] += 80.0f;
		limb->fly_sound_debounce_time = level.time + 300;
#ifdef SP_GAME
		G_LimbKick(limb, add);
	}
}

// someone who runs kicks the parts that lie at his feet along a little (a trunk piece is only nudged)
void G_LimbFeet(const gentity_t* ent)
{
	if (!ent || !ent->client || ent->health <= 0 || ent->client->ps.groundEntityNum == ENTITYNUM_NONE || !G_LimbPhysicsCvar()->integer)
	{
		return;
	}
	const float* v = ent->client->ps.velocity;
	if (v[0] * v[0] + v[1] * v[1] < 150.0f * 150.0f)
	{
		return;
	}
	static int s_feetTime[MAX_GENTITIES];
	const int n = ent->s.number;
	if (level.time >= s_feetTime[n] && level.time - s_feetTime[n] < 100)
	{
		return;
	}
	s_feetTime[n] = level.time;
	static gentity_t* feet_list[MAX_GENTITIES];
	vec3_t mins = {}, maxs = {};
	VectorSet(mins, ent->currentOrigin[0] - 18.0f, ent->currentOrigin[1] - 18.0f, ent->currentOrigin[2] + ent->mins[2] - 2.0f);
	VectorSet(maxs, ent->currentOrigin[0] + 18.0f, ent->currentOrigin[1] + 18.0f, ent->currentOrigin[2] + ent->mins[2] + 14.0f);
	const int count = gi.EntitiesInBox(mins, maxs, feet_list, MAX_GENTITIES);
	for (int i = 0; i < count; i++)
	{
		gentity_t* limb = feet_list[i];
		if (!limb || !limb->inuse || limb->client || limb->e_ThinkFunc != thinkF_LimbThink
			|| limb->s.pos.trType != TR_STATIONARY || level.time < limb->fly_sound_debounce_time)
		{
			continue;
		}
		const float part = (limb->maxs[0] >= 6.0f ? 0.3f : 0.65f) * Q_flrand(0.8f, 1.2f);
		vec3_t add = {};
		VectorSet(add, v[0] * part + Q_flrand(-40.0f, 40.0f), v[1] * part + Q_flrand(-40.0f, 40.0f), Q_flrand(40.0f, 90.0f));
		limb->fly_sound_debounce_time = level.time + 500;
		G_LimbKick(limb, add);
	}
}

extern qboolean G_SaberSlicePieceRagStart(gentity_t* piece);
void LimbThink(gentity_t* ent)
{
	//FIXME: just use object thinking?
	vec3_t origin = {};
	trace_t tr;

	// (a moving part thinks every 50 ms with g_limbPhysics: its slide is braked step by step)
	ent->nextthink = level.time + (G_LimbPhysicsCvar()->integer && ent->s.pos.trType != TR_STATIONARY ? 50 : FRAMETIME);
	if (ent->owner
		&& ent->owner->client
		&& ent->owner->client->ps.eFlags & EF_HELD_BY_RANCOR)
	{
		ent->e_ThinkFunc = thinkF_G_FreeEntity;
		return;
	}

	if (ent->enemy && level.time >= ent->attackDebounceTime)
	{
		//alert people that I am a piece of one of their friends
		// (once per 100 ms: a moving part thinks every 50 ms with g_limbPhysics; attackDebounceTime is unused for a limb)
		AddSightEvent(ent->enemy, ent->currentOrigin, 384, AEL_DISCOVERED);
		ent->attackDebounceTime = level.time + FRAMETIME;
	}

	if (LimbBody_Think(ent))
	{
		return; // it is a body in motion (g_limbBody)
	}
	if (ent->s.pos.trType == TR_STATIONARY)
	{
		//stopped
		if (!LimbBody_Has(ent) && !ent->splashDamage && LimbGround(ent))
		{
			return; // what it lay on has gone or moves (g_limbPhysics)
		}
		if (ent->count == -1 && level.time > ent->s.apos.trTime + ent->s.apos.trDuration)
		{
			// saber slice piece: stays as long as its body does and goes with it (corpse removal)
			if (ent->owner && ent->owner->inuse && ent->owner->client && ent->owner->health <= 0)
			{
				ent->nextthink = level.time + LimbBody_LookMs(ent);
				return;
			}
			if (G_CorpseSeenByPlayer(ent))
			{
				ent->nextthink = level.time + LimbBody_LookMs(ent); // only removed out of the player's view
				return;
			}
			ent->e_ThinkFunc = thinkF_G_FreeEntity;
			ent->nextthink = level.time + FRAMETIME;
			return;
		}
		if (level.time > ent->s.apos.trTime + ent->s.apos.trDuration)
		{
			// old limbs: wait 5-15 s (10-15 s for vehicle pilots), then go once the player can't see them
			if (!ent->painDebounceTime)
			{
				ent->painDebounceTime = level.time + (ent->owner && ent->owner->m_pVehicle ? Q_irand(10000, 15000) : Q_irand(5000, 15000));
			}
			if (level.time < ent->painDebounceTime || G_CorpseSeenByPlayer(ent))
			{
				ent->nextthink = level.time + LimbBody_LookMs(ent);
				return;
			}
			ent->nextthink = level.time + FRAMETIME;
			ent->e_ThinkFunc = thinkF_G_FreeEntity;
			//FIXME: these keep drawing for a frame or so after being freed?!  See them lerp to origin of world...
		}
		else
		{
			EvaluateTrajectory(&ent->s.apos, level.time, ent->currentAngles);
		}
		return;
	}

	// get current position
	EvaluateTrajectory(&ent->s.pos, level.time, origin);
	// get current angles
	EvaluateTrajectory(&ent->s.apos, level.time, ent->currentAngles);

	// trace a line from the previous position to the current position,
	// ignoring interactions with the missile owner
	gi.trace(&tr, ent->currentOrigin, ent->mins, ent->maxs, origin,
		ent->owner ? ent->owner->s.number : ENTITYNUM_NONE, ent->clipmask, static_cast<EG2_Collision>(0), 0);

	vec3_t limb_was = {};
	VectorCopy(ent->currentOrigin, limb_was);
	VectorCopy(tr.endpos, ent->currentOrigin);
	if (tr.startsolid)
	{
		tr.fraction = 0;
	}

	gi.linkentity(ent);

	qboolean limb_stuck = qfalse;
	if (G_LimbPhysicsCvar()->integer)
	{
		LimbWater(ent, limb_was);
		limb_stuck = LimbStuck(ent);
	}

	if (limb_stuck || tr.fraction != 1 || LimbSlideStep(ent))
	{
		if (!limb_stuck && tr.fraction != 1)
		{
			if (G_LimbPhysicsCvar()->integer)
			{
				LimbImpact(ent, &tr); // DH 2026-11-30: like a thing, not like shrapnel
			}
			else
			{
				G_BounceMissile(ent, &tr);
			}
		}
		if (ent->s.pos.trType == TR_STATIONARY)
		{
			//stopped, stop spinning
			//lay flat
			if (G_LimbPhysicsCvar()->integer)
			{
				// (after a tumble the angles are whole turns on: the flat pose below is chosen from the angle itself)
				for (float& a : ent->currentAngles)
				{
					a = AngleNormalize180(a);
				}
			}
			//pitch
			VectorCopy(ent->currentAngles, ent->s.apos.trBase);
			vec3_t flat_angles{};
			if (ent->s.angles2[0] == -1)
			{
				//any pitch is okay
				flat_angles[0] = ent->currentAngles[0];
			}
			else
			{
				//lay flat
				if (ent->owner
					&& ent->owner->client
					&& ent->owner->client->NPC_class == CLASS_PROTOCOL
					&& ent->count == BOTH_DISMEMBER_TORSO1)
				{
					if (ent->currentAngles[0] > 0 || ent->currentAngles[0] < -180)
					{
						flat_angles[0] = -90;
					}
					else
					{
						flat_angles[0] = 90;
					}
				}
				else
				{
					if (ent->currentAngles[0] > 90 || ent->currentAngles[0] < -90)
					{
						flat_angles[0] = 180;
					}
					else
					{
						flat_angles[0] = 0;
					}
				}
			}
			//yaw
			flat_angles[1] = ent->currentAngles[1];
			//roll
			if (ent->s.angles2[2] == -1)
			{
				//any roll is okay
				flat_angles[2] = ent->currentAngles[2];
			}
			else
			{
				if (ent->currentAngles[2] > 90 || ent->currentAngles[2] < -90)
				{
					flat_angles[2] = 180;
				}
				else
				{
					flat_angles[2] = 0;
				}
			}
			if (G_LimbPhysicsCvar()->integer && ent->count == -1)
			{
				// a saber slice piece comes to LIE (flat as above is upright for it: the body's own model)
				LimbLieAngles(ent->currentAngles, flat_angles);
			}
			VectorSubtract(flat_angles, ent->s.apos.trBase, ent->s.apos.trDelta);
			for (float& i : ent->s.apos.trDelta)
			{
				i = AngleNormalize180(i);
			}
			ent->s.apos.trTime = level.time;
			ent->s.apos.trDuration = 1000;
			ent->s.apos.trType = TR_LINEAR_STOP;
			if (G_LimbPhysicsCvar()->integer)
			{
				// it falls flat as fast as far it has to turn (a second for any angle before): 90 degrees in half a second
				const float most = fabsf(ent->s.apos.trDelta[0]) > fabsf(ent->s.apos.trDelta[2]) ? fabsf(ent->s.apos.trDelta[0]) : fabsf(ent->s.apos.trDelta[2]);
				const int flat_ms = 120 + static_cast<int>(most * 4.0f);
				if (flat_ms < 1000)
				{
					VectorScale(ent->s.apos.trDelta, 1000.0f / flat_ms, ent->s.apos.trDelta);
					ent->s.apos.trDuration = flat_ms;
				}
			}
			//VectorClear( ent->s.apos.trDelta );

			// SJE 2026-12-02: a saber cut piece ragdolls from here on, as it lies (no turn to lie flat)
			if (ent->count == -1)
			{
				VectorCopy(ent->currentAngles, ent->s.apos.trBase);
				VectorClear(ent->s.apos.trDelta);
				ent->s.apos.trTime = level.time;
				ent->s.apos.trDuration = 0;
				ent->s.apos.trType = TR_STATIONARY;
				if (!G_SaberSlicePieceRagStart(ent))
				{
					// no ragdoll (g_broadsword 0, a droid): lie flat as before
					VectorSubtract(flat_angles, ent->s.apos.trBase, ent->s.apos.trDelta);
					for (float& i : ent->s.apos.trDelta)
					{
						i = AngleNormalize180(i);
					}
					ent->s.apos.trDuration = 1000;
					ent->s.apos.trType = TR_LINEAR_STOP;
				}
			}
		}
	}
}

float hitLochealth_percentage[HL_MAX] =
{
	0.0f, //HL_NONE = 0,
	0.05f, //HL_FOOT_RT,
	0.05f, //HL_FOOT_LT,
	0.20f, //HL_LEG_RT,
	0.20f, //HL_LEG_LT,
	0.30f, //HL_WAIST,
	0.15f, //HL_BACK_RT,
	0.15f, //HL_BACK_LT,
	0.30f, //HL_BACK,
	0.15f, //HL_CHEST_RT,
	0.15f, //HL_CHEST_LT,
	0.30f, //HL_CHEST,
	0.05f, //HL_ARM_RT,
	0.05f, //HL_ARM_LT,
	0.01f, //HL_HAND_RT,
	0.01f, //HL_HAND_LT,
	0.10f, //HL_HEAD
	0.0f, //HL_GENERIC1,
	0.0f, //HL_GENERIC2,
	0.0f, //HL_GENERIC3,
	0.0f, //HL_GENERIC4,
	0.0f, //HL_GENERIC5,
	0.0f //HL_GENERIC6
};

const char* hitLocName[HL_MAX] =
{
	"none", //HL_NONE = 0,
	"right foot", //HL_FOOT_RT,
	"left foot", //HL_FOOT_LT,
	"right leg", //HL_LEG_RT,
	"left leg", //HL_LEG_LT,
	"waist", //HL_WAIST,
	"back right shoulder", //HL_BACK_RT,
	"back left shoulder", //HL_BACK_LT,
	"back", //HL_BACK,
	"front right shouler", //HL_CHEST_RT,
	"front left shoulder", //HL_CHEST_LT,
	"chest", //HL_CHEST,
	"right arm", //HL_ARM_RT,
	"left arm", //HL_ARM_LT,
	"right hand", //HL_HAND_RT,
	"left hand", //HL_HAND_LT,
	"head", //HL_HEAD
	"generic1", //HL_GENERIC1,
	"generic2", //HL_GENERIC2,
	"generic3", //HL_GENERIC3,
	"generic4", //HL_GENERIC4,
	"generic5", //HL_GENERIC5,
	"generic6" //HL_GENERIC6
};

static qboolean G_LimbLost(const gentity_t* ent, const int hit_loc)
{
	switch (hit_loc)
	{
	case HL_FOOT_RT:
		if (ent->locationDamage[HL_FOOT_RT] >= Q3_INFINITE)
		{
			return qtrue;
		}
		//NOTE: falls through
		[[fallthrough]];
	case HL_LEG_RT:
		//NOTE: feet fall through
		if (ent->locationDamage[HL_LEG_RT] >= Q3_INFINITE)
		{
			return qtrue;
		}
		return qfalse;

	case HL_FOOT_LT:
		if (ent->locationDamage[HL_FOOT_LT] >= Q3_INFINITE)
		{
			return qtrue;
		}
		//NOTE: falls through
		[[fallthrough]];
	case HL_LEG_LT:
		//NOTE: feet fall through
		if (ent->locationDamage[HL_LEG_LT] >= Q3_INFINITE)
		{
			return qtrue;
		}
		return qfalse;

	case HL_HAND_LT:
		if (ent->locationDamage[HL_HAND_LT] >= Q3_INFINITE)
		{
			return qtrue;
		}
		//NOTE: falls through
		[[fallthrough]];
	case HL_ARM_LT:
	case HL_CHEST_LT:
	case HL_BACK_RT:
		//NOTE: hand falls through
		if (ent->locationDamage[HL_ARM_LT] >= Q3_INFINITE
			|| ent->locationDamage[HL_CHEST_LT] >= Q3_INFINITE
			|| ent->locationDamage[HL_BACK_RT] >= Q3_INFINITE
			|| ent->locationDamage[HL_WAIST] >= Q3_INFINITE)
		{
			return qtrue;
		}
		return qfalse;

	case HL_HAND_RT:
		if (ent->locationDamage[HL_HAND_RT] >= Q3_INFINITE)
		{
			return qtrue;
		}
		//NOTE: falls through
		[[fallthrough]];
	case HL_ARM_RT:
	case HL_CHEST_RT:
	case HL_BACK_LT:
		//NOTE: hand falls through
		if (ent->locationDamage[HL_ARM_RT] >= Q3_INFINITE
			|| ent->locationDamage[HL_CHEST_RT] >= Q3_INFINITE
			|| ent->locationDamage[HL_BACK_LT] >= Q3_INFINITE
			|| ent->locationDamage[HL_WAIST] >= Q3_INFINITE)
		{
			return qtrue;
		}
		return qfalse;

	case HL_HEAD:
		if (ent->locationDamage[HL_HEAD] >= Q3_INFINITE)
		{
			return qtrue;
		}
		//NOTE: falls through
		[[fallthrough]];
	case HL_WAIST:
		//NOTE: head falls through
		if (ent->locationDamage[HL_WAIST] >= Q3_INFINITE)
		{
			return qtrue;
		}
		return qfalse;
	default:
		return static_cast<qboolean>(ent->locationDamage[hit_loc] >= Q3_INFINITE);
	}
}

extern qboolean G_GetRootSurfNameWithVariant(gentity_t* ent, const char* rootSurfName, char* return_surf_name, int return_size);

static void G_RemoveWeaponsWithLimbs(gentity_t* ent, gentity_t* limb, const int limb_anim)
{
	int check_anim = 0;

	for (int weapon_model_num = 0; weapon_model_num < MAX_INHAND_WEAPONS; weapon_model_num++)
	{
		if (ent->weaponModel[weapon_model_num] >= 0)
		{
			char handName[MAX_QPATH] = {};
			//have a weapon in this hand
			if (weapon_model_num == 0 && ent->client->ps.saberInFlight)
			{
				//this is the right-hand weapon and it's a saber in-flight (i.e.: not in-hand, so no need to worry about it)
				continue;
			}
			//otherwise, the corpse hasn't dropped their weapon
			switch (weapon_model_num)
			{
			case 0: //right hand
				check_anim = BOTH_DISMEMBER_RARM;
				G_GetRootSurfNameWithVariant(ent, "r_hand", handName, sizeof handName);
				break;
			case 1: //left hand
				check_anim = BOTH_DISMEMBER_LARM;
				G_GetRootSurfNameWithVariant(ent, "l_hand", handName, sizeof handName);
				break;
			default: //not handled/valid
				continue;
			}

			if (limb_anim == check_anim || limb_anim == BOTH_DISMEMBER_TORSO1) //either/both hands
			{
				//FIXME: is this first check needed with this lower one?
				if (!gi.G2API_GetSurfaceRenderStatus(&limb->ghoul2[0], handName))
				{
					//only copy the weapon over if the hand is actually on this limb...
					//copy it to limb
					if (ent->s.weapon != WP_NONE)
					{
						//only if they actually still have a weapon
						limb->s.weapon = ent->s.weapon;
						limb->weaponModel[weapon_model_num] = ent->weaponModel[weapon_model_num];
					} //else - weaponModel is not -1 but don't have a weapon?  Oops, somehow G2 model wasn't removed?
					//remove it on owner
					if (ent->weaponModel[weapon_model_num] > 0)
					{
						gi.G2API_RemoveGhoul2Model(ent->ghoul2, ent->weaponModel[weapon_model_num]);
						ent->weaponModel[weapon_model_num] = -1;
					}
					if (!ent->client->ps.saberInFlight)
					{
						//saberent isn't flying through the air, it's in-hand and attached to player
						if (ent->client->ps.saberEntityNum != ENTITYNUM_NONE && ent->client->ps.saberEntityNum > 0)
						{
							//remove the owner ent's saber model and entity
							if (g_entities[ent->client->ps.saberEntityNum].inuse)
							{
								G_FreeEntity(&g_entities[ent->client->ps.saberEntityNum]);
							}
							ent->client->ps.saberEntityNum = ENTITYNUM_NONE;
						}
					}
				}
				else
				{
					//the hand had already been removed
					if (ent->weaponModel[weapon_model_num] > 0)
					{
						//still a weapon associated with it, remove it from the limb
						gi.G2API_RemoveGhoul2Model(limb->ghoul2, ent->weaponModel[weapon_model_num]);
						limb->weaponModel[weapon_model_num] = -1;
					}
				}
			}
			else
			{
				//this weapon isn't affected by this dismemberment
				if (ent->weaponModel[weapon_model_num] > 0)
				{
					//but a weapon was copied over to the limb, so remove it
					gi.G2API_RemoveGhoul2Model(limb->ghoul2, ent->weaponModel[weapon_model_num]);
					limb->weaponModel[weapon_model_num] = -1;
				}
			}
		}
	}
}

extern qboolean G_RagGripSwingPlace(const gentity_t* ent, vec3_t place); // g_main.cpp

// DH 2026-12-02: a held body that swings is drawn where its ragdoll was put, not where its entity is (g_main.cpp,
// G_RagGripSwing) - in a swing up to a trunk's length or two from it -, and the game hits and cuts it where the entity
// is. What is cut off it begins as far from there as the body is drawn from its entity (it was drawn beside the body
// it came from).
static void G_HeldBodyToDrawn(const gentity_t* ent, vec3_t point)
{
	vec3_t place = {};
	VectorCopy(ent->currentOrigin, place);
	if (ent->client && G_RagGripSwingPlace(ent, place))
	{
		for (int k = 0; k < 3; k++)
		{
			point[k] += place[k] - ent->currentOrigin[k];
		}
	}
}

// DH 2026-12-02 (his word, to "at a cut through the trunk the legs stay in the grip - should the upper half stay
// instead?": "oben im Griff und unten fallen"): a held body that is cut through the trunk - the one who holds it (Force
// Grip, Force Grasp) holds the cut-off upper half from then on, and the body - pelvis and legs - is let go and falls.
// (The pelvis side of a cut is the body's entity and the grip holds the entity: it stayed with the legs.) The part is
// held as any part in the grip is: at the point of its trunk nearest to his aim, the rest hangs on it and swings
// (wp_saber.cpp WP_GripHoldLimb). g_gripKeepsTop 1 (0 = the legs stay).
static void G_HeldBodyGripToPiece(gentity_t* ent, gentity_t* piece)
{
	static cvar_t* cv = nullptr;
	if (!cv)
	{
		cv = gi.cvar("g_gripKeepsTop", "1", CVAR_ARCHIVE);
	}
	if (!cv->integer || !ent || !ent->client || !piece)
	{
		return;
	}
	qboolean handed = qfalse;
	for (int i = 0; i < globals.num_entities; i++)
	{
		gentity_t* holder = &g_entities[i];
		if (!holder->inuse || !holder->client || holder == ent || holder->client->ps.forceGripentity_num != ent->s.number
			|| !(holder->client->ps.forcePowersActive & (1 << FP_GRIP | 1 << FP_GRASP)))
		{
			continue;
		}
		holder->client->ps.forceGripentity_num = piece->s.number; // (held from his next frame on, as a part he took up)
		handed = qtrue;
	}
	if (!handed)
	{
		return;
	}
	// the body is let go, as the grip lets a body go (WP_ForcePowerStop)
	ent->client->ps.eFlags &= ~(EF_FORCE_GRIPPED | EF_FORCE_GRASPED);
	ent->s.eFlags &= ~(EF_FORCE_GRIPPED | EF_FORCE_GRASPED);
	ent->s.loopSound = 0;
	float vel = VectorNormalize(ent->client->ps.velocity);
	if (vel > 500.0f)
	{
		vel = 500.0f;
	}
	VectorScale(ent->client->ps.velocity, vel, ent->client->ps.velocity);
	// ... and falls limp. One who was alive in the grip until this cut has no ragdoll yet, and one begins only for a body
	// that is held, thrown or fast (g_main.cpp G_RagDoll): let go like this, the legs fell in the pose of the grip, came
	// down standing and played the death animation.
	{
		extern int g_deathImpulseRagTime[MAX_GENTITIES]; // g_main.cpp
		g_deathImpulseRagTime[ent->s.number] = level.time + 500;
	}
}

static qboolean G_Dismember(gentity_t* ent, vec3_t point,
	const char* limb_bone, const char* rotate_bone, const char* limb_name,
	const char* limb_cap_name, const char* stub_cap_name, const char* limb_tag_name,
	const char* stub_tag_name,
	const int limb_anim, const float limb_roll_base, const float limb_pitch_base,
	const int hit_loc)
{
	vec3_t dir = {}, new_point = {};
	const vec3_t limb_angles = { 0, ent->client->ps.legsYaw, 0 };
	trace_t trace;

	//make sure this limb hasn't been lopped off already!
	if (gi.G2API_GetSurfaceRenderStatus(&ent->ghoul2[ent->playerModel], limb_name) == 0x00000100)
	{
		//already lost this limb
		return qfalse;
	}

	//NOTE: only reason I have this next part is because G2API_GetSurfaceRenderStatus is *not* working
	if (G_LimbLost(ent, hit_loc))
	{
		//already lost this limb
		return qfalse;
	}

	//FIXME: when timescale is high, can sometimes cut off a surf that includes a surf that was already cut off
	VectorCopy(point, new_point);
	new_point[2] += 6;
	G_HeldBodyToDrawn(ent, new_point);
	gentity_t* limb = G_Spawn();
	G_SetOrigin(limb, new_point);
	VectorCopy(new_point, limb->s.pos.trBase);
	gi.G2API_CopyGhoul2Instance(ent->ghoul2, limb->ghoul2, 0);
	limb->playerModel = 0; //assumption!
	limb->craniumBone = ent->craniumBone;
	limb->cervicalBone = ent->cervicalBone;
	limb->thoracicBone = ent->thoracicBone;
	limb->upperLumbarBone = ent->upperLumbarBone;
	limb->lowerLumbarBone = ent->lowerLumbarBone;
	limb->hipsBone = ent->hipsBone;
	limb->rootBone = ent->rootBone;

	if (limb_tag_name)
	{
		//add smoke to cap tag
		const class_t npc_class = ent->client->NPC_class;

		if (npc_class != CLASS_ATST && npc_class != CLASS_GONK &&
			npc_class != CLASS_INTERROGATOR && npc_class != CLASS_MARK1 &&
			npc_class != CLASS_MARK2 && npc_class != CLASS_MOUSE &&
			npc_class != CLASS_PROBE && npc_class != CLASS_PROTOCOL &&
			npc_class != CLASS_R2D2 && npc_class != CLASS_R5D2 &&
			npc_class != CLASS_SEEKER && npc_class != CLASS_SENTRY &&
			npc_class != CLASS_SBD && npc_class != CLASS_BATTLEDROID &&
			npc_class != CLASS_DROIDEKA && npc_class != CLASS_OBJECT &&
			npc_class != CLASS_ASSASSIN_DROID && npc_class != CLASS_SABER_DROID)
		{
			//Only the humanoids bleed
			const int new_bolt = gi.G2API_AddBolt(&limb->ghoul2[limb->playerModel], limb_tag_name);

			if (new_bolt != -1)
			{
				G_PlayEffect(G_EffectIndex("saber/limb_bolton"), limb->playerModel, new_bolt, limb->s.number, new_point);
			}
		}
		else
		{//Only the humanoids bleed
			const int new_bolt = gi.G2API_AddBolt(&limb->ghoul2[limb->playerModel], limb_tag_name);

			if (new_bolt != -1)
			{
				G_PlayEffect(G_EffectIndex("env/small_fire"), limb->playerModel, new_bolt, limb->s.number, new_point);
			}
		}
	}
	gi.G2API_StopBoneAnimIndex(&limb->ghoul2[limb->playerModel], limb->hipsBone);

	gi.G2API_SetRootSurface(limb->ghoul2, limb->playerModel, limb_name);

	if (limb_bone && hit_loc == HL_WAIST && ent->client->NPC_class == CLASS_PROTOCOL)
	{
		//play the dismember anim on the limb?
		gi.G2API_StopBoneAnim(&limb->ghoul2[limb->playerModel], "model_root");
		gi.G2API_StopBoneAnim(&limb->ghoul2[limb->playerModel], "motion");
		gi.G2API_StopBoneAnim(&limb->ghoul2[limb->playerModel], "pelvis");
		gi.G2API_StopBoneAnim(&limb->ghoul2[limb->playerModel], "upper_lumbar");
		const animation_t* animations = level.knownAnimFileSets[ent->client->clientInfo.animFileIndex].animations;
		//play the proper dismember anim on the limb
		gi.G2API_SetBoneAnim(&limb->ghoul2[limb->playerModel], nullptr, animations[limb_anim].firstFrame,
			animations[limb_anim].numFrames + animations[limb_anim].firstFrame,
			BONE_ANIM_OVERRIDE_FREEZE, 1, cg.time, -1, -1);
	}
	if (rotate_bone)
	{
		// a model without that bone (saber droid, other droids) gave bolt -1: SetNewOrigin then threw "Bad bolt index
		// (-1) trying to SetNewOrigin" and the game stopped (DH 2026-11-12, item 354)
		const int limb_bolt = gi.G2API_AddBolt(&limb->ghoul2[0], rotate_bone);
		if (limb_bolt >= 0)
		{
			gi.G2API_SetNewOrigin(&limb->ghoul2[0], limb_bolt);
		}

		//now let's try to position the limb at the *exact* right spot
		const int new_bolt = gi.G2API_AddBolt(&ent->ghoul2[0], rotate_bone);
		if (new_bolt != -1)
		{
			const int actual_time = cg.time ? cg.time : level.time;
			mdxaBone_t boltMatrix = {};
			vec3_t angles = {};

			VectorSet(angles, 0, ent->currentAngles[YAW], 0);
			gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, new_bolt,
				&boltMatrix, angles, ent->currentOrigin,
				actual_time, nullptr, ent->s.modelScale);
			gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, limb->s.origin);
			G_SetOrigin(limb, limb->s.origin);
			VectorCopy(limb->s.origin, limb->s.pos.trBase);
		}
	}
	if (limb_cap_name)
	{
		//turn on caps
		gi.G2API_SetSurfaceOnOff(&limb->ghoul2[limb->playerModel], limb_cap_name, 0);
	}

	if (stub_tag_name)
	{
		//add smoke to cap surf, spawn effect
		//do it later
		limb->target = G_NewString(stub_tag_name);
	}
	if (limb_name)
	{
		limb->target2 = G_NewString(limb_name);
	}
	if (stub_cap_name)
	{
		//turn on caps
		limb->target3 = G_NewString(stub_cap_name);
	}
	limb->count = limb_anim;
	if (limb_anim == BOTH_DISMEMBER_TORSO1)
	{
		G_HeldBodyGripToPiece(ent, limb); // (DH 2026-12-02: the upper half stays in the grip) (MD9 PR #27)
	}
	limb->s.radius = 60;
	limb->classname = "limb";
	limb->owner = ent;
	limb->enemy = ent->enemy;

	//remove weapons/move them to limb (if applicable in this dismemberment)
	G_RemoveWeaponsWithLimbs(ent, limb, limb_anim);

	limb->e_clThinkFunc = clThinkF_CG_Limb;
	limb->e_ThinkFunc = thinkF_LimbThink;
	limb->nextthink = level.time + FRAMETIME;
	gi.linkentity(limb);
	//need size, contents, clipmask
	limb->svFlags = SVF_USE_CURRENT_ORIGIN;
	limb->clipmask = MASK_SOLID | CONTENTS_THINGBOX; // (CONTENTS_THINGBOX, 2026-12-22: it lies on a crate as a body does, it fell through)
	limb->contents = CONTENTS_CORPSE;
	VectorSet(limb->mins, -3.0f, -3.0f, -6.0f);
	VectorSet(limb->maxs, 3.0f, 3.0f, 6.0f);

	//make sure it doesn't start in solid
	gi.trace(&trace, limb->s.pos.trBase, limb->mins, limb->maxs, limb->s.pos.trBase, limb->s.number, limb->clipmask,
		static_cast<EG2_Collision>(0), 0);
	if (trace.startsolid)
	{
		limb->s.pos.trBase[2] -= limb->mins[2];
		gi.trace(&trace, limb->s.pos.trBase, limb->mins, limb->maxs, limb->s.pos.trBase, limb->s.number, limb->clipmask,
			static_cast<EG2_Collision>(0), 0);
		if (trace.startsolid)
		{
			limb->s.pos.trBase[2] += limb->mins[2];
			gi.trace(&trace, limb->s.pos.trBase, limb->mins, limb->maxs, limb->s.pos.trBase, limb->s.number,
				limb->clipmask, static_cast<EG2_Collision>(0), 0);
			if (trace.startsolid)
			{
				//stuck?  don't remove
				G_FreeEntity(limb);
				return qfalse;
			}
		}
	}

	//move it
	VectorCopy(limb->s.pos.trBase, limb->currentOrigin);
	gi.linkentity(limb);

	limb->s.eType = ET_THINKER; //ET_GENERAL;
	limb->physicsBounce = 0.2f;
	limb->s.pos.trType = TR_GRAVITY;
	limb->s.pos.trTime = level.time; // move a bit on the very first frame
	VectorSubtract(point, ent->currentOrigin, dir);
	VectorNormalize(dir);
	//no trDuration?
	//spin it
	//new way- try to preserve the exact angle and position of the limb as it was when attached
	VectorSet(limb->s.angles2, limb_pitch_base, 0, limb_roll_base);
	VectorCopy(limb_angles, limb->s.apos.trBase);

	limb->s.apos.trTime = level.time;
	limb->s.apos.trType = TR_LINEAR;
	VectorClear(limb->s.apos.trDelta);

	if (hit_loc == HL_HAND_RT || hit_loc == HL_HAND_LT)
	{
		//hands fly farther
		VectorMA(ent->client->ps.velocity, 200, dir, limb->s.pos.trDelta);
		//make it bounce some
		limb->s.eFlags |= EF_BOUNCE_HALF;
		limb->s.apos.trDelta[0] = Q_irand(-300, 300);
		limb->s.apos.trDelta[1] = Q_irand(-800, 800);
	}
	else if (limb_anim == BOTH_DISMEMBER_HEAD1
		|| limb_anim == BOTH_DISMEMBER_LARM
		|| limb_anim == BOTH_DISMEMBER_RARM)
	{
		//head and arms don't fly as far
		limb->s.eFlags |= EF_BOUNCE_SHRAPNEL;
		VectorMA(ent->client->ps.velocity, 150, dir, limb->s.pos.trDelta);
		limb->s.apos.trDelta[0] = Q_irand(-200, 200);
		limb->s.apos.trDelta[1] = Q_irand(-400, 400);
	}
	else
	{
		//everything else just kinda falls off
		limb->s.eFlags |= EF_BOUNCE_SHRAPNEL;
		VectorMA(ent->client->ps.velocity, 100, dir, limb->s.pos.trDelta);
		limb->s.apos.trDelta[0] = Q_irand(-100, 100);
		limb->s.apos.trDelta[1] = Q_irand(-200, 200);
	}

	//preserve scale so giants don't have tiny limbs
	VectorCopy(ent->s.modelScale, limb->s.modelScale);

	//mark ent as dismembered
	ent->locationDamage[hit_loc] = Q3_INFINITE; //mark this limb as gone
	ent->client->dismembered = true;

	//copy the custom RGB to the limb (for skin coloring)
	limb->startRGBA[0] = ent->client->renderInfo.customRGBA[0];
	limb->startRGBA[1] = ent->client->renderInfo.customRGBA[1];
	limb->startRGBA[2] = ent->client->renderInfo.customRGBA[2];

	return qtrue;
}

/*
==============================================================================
Saber slice (Jedi Survivor style cuts at the saber contact point)

A killing saber hit cuts the body along the plane the blade swept through,
exactly where it touched. The cut is tied to the nearest bone (anchor) so it
follows the body (animation, ragdoll). The body hides everything on the far
side of the plane; a copy of the body (the "piece") shows only that side and
is thrown off like a limb. The renderers do the cutting (RF_SABERSLICE, see
rd-common/tr_types.h and tr_saberslice.h); the cgame draws the glowing caps.

g_saberSlice 0 brings back the old limb dismemberment. Guns never use this.
==============================================================================
*/
static struct
{
	int victim = ENTITYNUM_NONE;
	int time = 0;
	vec3_t point = { 0, 0, 0 };
	vec3_t swing = { 0, 0, 0 };
	vec3_t blade = { 0, 0, 0 };
} s_saberSliceHit;

// wp_saber.cpp: remember the blade of a saber hit, just before G_Damage
void G_SaberSliceSetHit(const gentity_t* victim, const vec3_t point, const vec3_t swing_dir, const vec3_t blade_dir)
{
	if (!victim)
	{
		return;
	}
	s_saberSliceHit.victim = victim->s.number;
	s_saberSliceHit.time = level.time;
	VectorCopy(point, s_saberSliceHit.point);
	VectorCopy(swing_dir, s_saberSliceHit.swing);
	VectorCopy(blade_dir, s_saberSliceHit.blade);
}

static cvar_t* G_SaberSliceCvar()
{
	static cvar_t* cv = nullptr;
	if (!cv)
	{
		cv = gi.cvar("g_saberSlice", "1", CVAR_ARCHIVE);
	}
	return cv;
}

// DH 2026-12-03: g_saberSliceGone 1 - a part of the body an earlier cut took away is not cut again (0 = as before)
static cvar_t* G_SaberSliceGoneCvar()
{
	static cvar_t* cv = nullptr;
	if (!cv)
	{
		cv = gi.cvar("g_saberSliceGone", "1", CVAR_ARCHIVE);
	}
	return cv;
}

// bone position and matrix the way the game sees the body
static qboolean G_SaberSliceBoltMatrix(gentity_t* ent, const int bolt, mdxaBone_t* matrix)
{
	if (bolt < 0)
	{
		return qfalse;
	}
	// the yaw the cgame draws the body with (it writes ps.legsYaw every frame)
	const vec3_t angles = { 0, ent->client ? ent->client->ps.legsYaw : ent->currentAngles[YAW], 0 };
	vec3_t origin = {};
	VectorCopy(ent->currentOrigin, origin);
	if (ent->client && ent->s.modelScale[2] && ent->s.modelScale[2] != 1.0f)
	{
		origin[2] += 24 * (ent->s.modelScale[2] - 1); // the cgame draws scaled characters this much higher
	}
	gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, bolt, matrix, angles, origin,
		level.time, nullptr, ent->s.modelScale);
	return qtrue;
}

static qboolean G_SaberSliceBonePos(gentity_t* ent, const char* bone_name, vec3_t out)
{
	const int bolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], bone_name);
	mdxaBone_t matrix = {};
	if (!G_SaberSliceBoltMatrix(ent, bolt, &matrix))
	{
		return qfalse;
	}
	vec3_t pos = {};
	gi.G2API_GiveMeVectorFromMatrix(matrix, ORIGIN, pos);
	VectorCopy(pos, out);
	return qtrue;
}

static float G_SaberSliceSegmentDist(const vec3_t p, const vec3_t a, const vec3_t b, float* t_out)
{
#else
		G_LimbKickMP(limb, add);
	}
}

static float G_SaberSliceSegmentDist(const vec3_t p, const vec3_t a, const vec3_t b)
{
#endif
	vec3_t ab = { 0 }, ap = { 0 }, closest = { 0 };
	VectorSubtract(b, a, ab);
	VectorSubtract(p, a, ap);
	const float len_sq = DotProduct(ab, ab);
	float t = len_sq > 0.001f ? DotProduct(ap, ab) / len_sq : 0.0f;
#ifdef SP_GAME
	t = Com_Clamp(0.0f, 1.0f, t);
	VectorMA(a, t, ab, closest);
	if (t_out)
	{
		*t_out = t;
	}
	return Distance(p, closest);
}

// every skeleton is cut where the cut table (tr_types.h SaberSlice_Seg) knows its bones; not vehicles,
// the AT-ST or objects (DH 2026-10-31: saber cuts for every model)
// the wampa or rancor that died while holding a victim (player_die drops the victim before the death cut, so its count is
// already 0 there): no saber slice for it either
static const gentity_t* s_noSliceDying = nullptr;
struct NoSliceDyingGuard // restores s_noSliceDying when the function that set it returns
{
	const gentity_t* saved;
	explicit NoSliceDyingGuard(const gentity_t* ent) : saved(s_noSliceDying) { s_noSliceDying = ent; }
	~NoSliceDyingGuard() { s_noSliceDying = saved; }
	NoSliceDyingGuard(const NoSliceDyingGuard&) = delete;
	NoSliceDyingGuard& operator=(const NoSliceDyingGuard&) = delete;
};

#include "game/md_forcecrush.h"

static qboolean G_SaberSliceExcluded(const gentity_t* ent)
{
	if (ent == s_noSliceDying)
	{
		return qtrue;
	}
	// a droid without limbs that the Force crushed is drawn dented, on its side: a cut would not be where the blade was
	if (G_ForceCrushed(ent) && ForceCrush_BoxSide(ent->client->NPC_class))
	{
		return qtrue;
	}
	// no saber slice while a wampa or rancor holds someone: not the creature that holds a victim, not the one it holds;
	// they get the classic limb cuts (DH 2026-11-11)
	if (((ent->client->NPC_class == CLASS_WAMPA || ent->client->NPC_class == CLASS_RANCOR) && ent->count && ent->activator)
		|| ent->client->ps.eFlags & (EF_HELD_BY_WAMPA | EF_HELD_BY_RANCOR))
	{
		return qtrue;
	}
	switch (ent->client->NPC_class)
	{
	case CLASS_VEHICLE: case CLASS_ATST: case CLASS_OBJECT:
		return qtrue;
	default:
		return qfalse;
	}
}

// a droid is cut metal: hot metal cut face, sparks (DH 2026-10-31)
static qboolean G_SaberSliceIsMetal(const gentity_t* ent)
{
	switch (ent->client->NPC_class)
	{
	case CLASS_SBD: case CLASS_BATTLEDROID: case CLASS_GONK: case CLASS_INTERROGATOR: case CLASS_MARK1:
	case CLASS_MARK2: case CLASS_MOUSE: case CLASS_PROBE: case CLASS_PROTOCOL: case CLASS_R2D2: case CLASS_R5D2:
	case CLASS_SEEKER: case CLASS_REMOTE: case CLASS_SENTRY: case CLASS_DROIDEKA: case CLASS_ASSASSIN_DROID:
	case CLASS_SABER_DROID: case CLASS_GALAKMECH:
		return qtrue;
	default:
		return qfalse;
	}
}
#else
	if (t < 0.0f)
	{
		t = 0.0f;
	}
	else if (t > 1.0f)
	{
		t = 1.0f;
	}
	VectorMA(a, t, ab, closest);
	return Distance(p, closest);
}
#endif

// the cut table asks whether the body's skeleton has a bone
static int G_SaberSliceHasBone(void* ghl, const char* name)
{
#ifdef SP_GAME
	return gi.G2API_AddBolt(static_cast<CGhoul2Info*>(ghl), name) >= 0;
}

#include "game/g_limbbody.h" // the cut-off parts as bodies (g_limbBody)

/*
==============================================================================
Force Crush (2026-12-23, shared/game/md_forcecrush.h): the force grip crushes a droid instead of choking it
==============================================================================
*/
extern qboolean g_standard_humanoid(gentity_t* self);

struct forceCrush_t
{
	qboolean held; // in the grip of one who crushes it, or it died of that
	int snaps; // so many of its limbs gave way
	int from; // and before the last one did (let go: 'held' is over, but not its snaps)
	int last; // when the last one did
	int next; // when the next one does
	int health; // what it had when it was taken
	qboolean gun; // no droid, a turret or a portable sentry (G_ForceCrushGun)
};
static forceCrush_t s_forceCrush[MAX_GENTITIES];

void G_ForceCrushForget(const int num)
{
	if (num >= 0 && num < MAX_GENTITIES)
	{
		s_forceCrush[num] = {};
	}
}

qboolean G_ForceCrushing(const gentity_t* droid)
{
	return droid && droid->client && s_forceCrush[droid->s.number].held ? qtrue : qfalse;
}

// died of it: it stays lying as the wreck it is, no explosion on top
qboolean G_ForceCrushed(const gentity_t* droid)
{
	return G_ForceCrushing(droid) && droid->health <= 0 ? qtrue : qfalse;
}

// for the cgame: does its back give way with its limbs (md_forcecrush.h)?
qboolean G_ForceCrushBack(const gentity_t* droid, vec3_t back, vec3_t head)
{
	const forceCrush_t* c = &s_forceCrush[droid->s.number];
	if (!c->held || !c->snaps || !c->last)
	{
		return qfalse;
	}
	ForceCrush_Back(c->snaps, level.time - c->last, back, head);
	return qtrue;
}

// for the cgame: how a droid without limbs is drawn, dented or as the wreck on its side (md_forcecrush.h)
qboolean G_ForceCrushBox(const gentity_t* droid, vec3_t angles, vec3_t scale, float* up)
{
	const forceCrush_t* c = &s_forceCrush[droid->s.number];
	if (!c->last || !droid->client || !ForceCrush_BoxSide(droid->client->NPC_class)
		|| !c->held && level.time - c->last > FORCECRUSH_BLEND)
	{
		return qfalse;
	}
	*up = ForceCrush_Box(droid->client->NPC_class, c->from, c->snaps, level.time - c->last,
		droid->health > 0 ? -1 : level.time - droid->s.time, angles, scale);
	return qtrue;
}

// may self hold this one with Force Grasp? The droids the grip took before are held by everyone, the others (it could not take
// them at all) by the player. Not behind an energy shield, and not the seeker that flies with him. The flag of a closed sentry
// or a Mark II that lies down only means that shots bounce off its armour: the grasp takes it as it is (2026-12-25), the grip
// has to wait until it opens (G_ForceCrushable). A droid of his own side: by the grip's own rule, as people (ForceGrip: not
// while he has an enemy).
qboolean G_ForceGraspable(const gentity_t* self, const gentity_t* droid)
{
	if (!droid->client || !droid->NPC || !droid->s.number || droid->health <= 0 || G_ControlledByPlayer(droid)
		|| droid->flags & FL_SHIELDED && droid->client->NPC_class != CLASS_MARK1
			&& droid->client->NPC_class != CLASS_MARK2 && droid->client->NPC_class != CLASS_SENTRY
		|| droid->client->ps.powerups[PW_GALAK_SHIELD]
		|| droid->client->NPC_class == CLASS_PROBE && g_standard_humanoid(const_cast<gentity_t*>(droid))) // (VjunGuard: a man)
	{
		return qfalse;
	}
	if (droid->client->playerTeam == self->client->playerTeam
		&& (droid->client->NPC_class == CLASS_SEEKER || droid->client->NPC_class == CLASS_REMOTE))
	{
		return qfalse;
	}
	switch (droid->client->NPC_class)
	{
	case CLASS_BATTLEDROID:
	case CLASS_SBD:
		return qtrue;
	case CLASS_GONK:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_MARK1:
	case CLASS_MARK2:
	case CLASS_MOUSE:
	case CLASS_PROTOCOL:
	case CLASS_SABER_DROID:
	case CLASS_ASSASSIN_DROID:
	case CLASS_DROIDEKA:
	case CLASS_PROBE:
	case CLASS_SEEKER:
	case CLASS_REMOTE:
	case CLASS_SENTRY:
	case CLASS_INTERROGATOR:
		return !self->s.number || G_ControlledByPlayer(self) ? qtrue : qfalse;
	default:
		if (droid->playerModel < 0 || droid->playerModel >= droid->ghoul2.size()
			|| !ForceCrush_DroidModel(droid->ghoul2[droid->playerModel].mFileName))
		{
			return qfalse;
		}
		// (a saber user's class pushes a level 1 grip away, ForceGrip)
		return self->client->ps.forcePowerLevel[FP_GRIP] < FORCE_LEVEL_2
			&& (droid->client->NPC_class == CLASS_REBORN || droid->client->NPC_class == CLASS_SHADOWTROOPER) ? qfalse : qtrue;
	}
}

// may self crush this one? What the grasp may hold, but not while its armour is closed (the Mark I's flag only means that
// blaster shots bounce off).
qboolean G_ForceCrushable(const gentity_t* self, const gentity_t* droid)
{
	return droid->client && droid->flags & FL_SHIELDED && droid->client->NPC_class != CLASS_MARK1 ? qfalse
		: G_ForceGraspable(self, droid);
}

// bends the joints that give way with number 'snap' (all: every joint back to how it was)
static void G_ForceCrushPose(gentity_t* droid, const int snap, const qboolean back)
{
	if (droid->playerModel < 0 || droid->playerModel >= droid->ghoul2.size())
	{
		return;
	}
	CGhoul2Info* ghl = &droid->ghoul2[droid->playerModel];
	const qboolean limbs = SaberSlice_FindSeg(SABERSLICE_BONE_RTIBIA, G_SaberSliceHasBone, ghl)
		|| SaberSlice_FindSeg(SABERSLICE_BONE_EXTRA1, G_SaberSliceHasBone, ghl) ? qtrue : qfalse;
	const qboolean box = ForceCrush_BoxSide(droid->client->NPC_class) ? qtrue : qfalse;
	for (int i = 0; i < FORCECRUSH_JOINTS; i++)
	{
		const saberSliceSeg_t* seg = SaberSlice_FindSeg(forceCrushJoints[i].slot, G_SaberSliceHasBone, ghl);
		vec3_t bend = {};
		if (!seg || (forceCrushJoints[i].when ? box : limbs) || !ForceCrush_Bend(i, snap, bend)
			|| !back && forceCrushJoints[i].when && forceCrushJoints[i].when != snap)
		{
			continue;
		}
		if (back)
		{
			VectorClear(bend);
		}
		gi.G2API_SetBoneAngles(ghl, seg->bone, bend, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z, nullptr,
			FORCECRUSH_BLEND, level.time);
	}
}

void G_ForceCrushStart(gentity_t* droid)
{
	forceCrush_t* c = &s_forceCrush[droid->s.number];
	c->held = qtrue;
	c->snaps = c->from = 0;
	c->last = 0;
	c->next = level.time + FORCECRUSH_LIFT;
	c->health = droid->health;
	G_SoundOnEnt(droid, CHAN_BODY, "sound/movers/objects/walkway_creak.mp3");
}

// let go: one that still lives gets its limbs straight again
void G_ForceCrushEnd(gentity_t* droid)
{
	if (G_ForceCrushing(droid) && droid->health > 0)
	{
		forceCrush_t* c = &s_forceCrush[droid->s.number];
		G_ForceCrushPose(droid, FORCECRUSH_LIMBS, qtrue);
		c->held = qfalse;
		c->from = c->snaps;
		c->snaps = 0;
		c->last = c->last ? level.time : 0;
	}
}

// every frame it is held. qfalse: it is a wreck now
qboolean G_ForceCrushThink(gentity_t* self, gentity_t* droid, const int grip_level)
{
	forceCrush_t* c = &s_forceCrush[droid->s.number];

	if (droid->health <= 0)
	{
		return qfalse;
	}
	droid->painDebounceTime = level.time + 2000;
	if (g_standard_humanoid(droid) && grip_level > FORCE_LEVEL_1)
	{
		NPC_SetAnim(droid, SETANIM_BOTH, BOTH_SWIM_IDLE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD); // limp
	}
	if (level.time < c->next)
	{
		return qtrue;
	}
	c->last = level.time;
	c->next = level.time + ForceCrush_Time(grip_level);
	c->from = c->snaps++;

	// where: at the joint that gives way, on a droid without limbs anywhere on its body
	vec3_t spot = {}, out = { 0, 0, 1 };
	const saberSliceSeg_t* seg = nullptr;
	for (int i = 0; i < FORCECRUSH_JOINTS && !seg; i++)
	{
		if (forceCrushJoints[i].when == (c->snaps - 1) % FORCECRUSH_LIMBS + 1)
		{
			seg = SaberSlice_FindSeg(forceCrushJoints[i].slot, G_SaberSliceHasBone, &droid->ghoul2[droid->playerModel]);
		}
	}
	if (!seg || !G_SaberSliceBonePos(droid, seg->bone, spot))
	{
		VectorCopy(droid->currentOrigin, spot);
		spot[0] += Q_flrand(-0.6f, 0.6f) * droid->maxs[0];
		spot[1] += Q_flrand(-0.6f, 0.6f) * droid->maxs[1];
		spot[2] += Q_flrand(-0.3f, 0.6f) * droid->maxs[2];
	}
	VectorSubtract(spot, droid->currentOrigin, out);
	VectorNormalize(out);
	if (grip_level > FORCE_LEVEL_1)
	{
		G_PlayEffect(G_EffectIndex("force/crush_snap"), spot, out);
		G_ForceCrushPose(droid, c->snaps, qfalse);
	}
	else
	{
		c->last = 0; // (a weak grip bends nothing)
	}
	G_PlayEffect(G_EffectIndex("sparks/spark_exp_nosnd"), spot, out);
	G_SoundOnEnt(droid, CHAN_BODY, c->snaps & 1 ? "sound/movers/platforms/garbage_crush.mp3" : "sound/movers/objects/beamcreak.mp3");

	int damage = ForceCrush_Damage(c->health, grip_level);
	if (grip_level > FORCE_LEVEL_1 && c->snaps >= ForceCrush_Snaps(grip_level) && c->health <= FORCECRUSH_STRONG
		&& !(droid->flags & (FL_GODMODE | FL_UNDYING)))
	{
		// the last one: a wreck, whatever the difficulty and the place it hits take off the damage
		droid->health = 1;
		damage = 20;
	}
	G_Damage(droid, self, self, out, spot, damage, DAMAGE_NO_ARMOR | DAMAGE_NO_KNOCKBACK, MOD_CRUSH);
	return droid->inuse && droid->health > 0 ? qtrue : qfalse;
}

// --- The guns (g_turret.cpp G_ForceCrushGun): the grip wrenches one around where it hangs until it blows up. ---
extern qboolean G_ForceCrushGun(const gentity_t* self, const gentity_t* gun);
extern void G_ForceCrushGunPose(gentity_t* gun, int snaps);

static void ForceCrush_GunMiddle(const gentity_t* gun, vec3_t middle)
{
	for (int i = 0; i < 3; i++)
	{
		middle[i] = gun->currentOrigin[i] + (gun->mins[i] + gun->maxs[i]) * 0.5f;
	}
}

// is it in his reach, with nothing in between?
qboolean G_ForceCrushGunSeen(const gentity_t* self, const gentity_t* gun)
{
	vec3_t middle = {};
	trace_t tr;
	ForceCrush_GunMiddle(gun, middle);
	if (Distance(self->client->renderInfo.eyePoint, middle) > FORCECRUSH_GUN_DIST)
	{
		return qfalse;
	}
	gi.trace(&tr, self->client->renderInfo.eyePoint, vec3_origin, vec3_origin, middle, self->s.number, MASK_SHOT,
		static_cast<EG2_Collision>(0), 0);
	return tr.fraction == 1.0f || tr.entityNum == gun->s.number ? qtrue : qfalse;
}

// the gun he looks at, or the one nearest to his aim as long as there is nobody straight ahead and no enemy nearer to it
gentity_t* G_ForceCrushGunAim(const gentity_t* self)
{
	const float* eye = self->client->renderInfo.eyePoint;
	vec3_t forward = {}, end = {}, dir = {};
	trace_t tr;
	gentity_t* best = nullptr;
	float best_dot = FORCECRUSH_GUN_AIM;

	AngleVectors(self->client->ps.viewangles, forward, nullptr, nullptr);
	VectorMA(eye, FORCECRUSH_GUN_DIST, forward, end);
	gi.trace(&tr, eye, vec3_origin, vec3_origin, end, self->s.number, MASK_SHOT, static_cast<EG2_Collision>(0), 0);
	if (tr.fraction < 1.0f && tr.entityNum < ENTITYNUM_WORLD)
	{
		if (g_entities[tr.entityNum].client)
		{
			return nullptr;
		}
		if (G_ForceCrushGun(self, &g_entities[tr.entityNum]))
		{
			return &g_entities[tr.entityNum];
		}
	}
	if (self->enemy && self->enemy->client && self->enemy->health > 0)
	{
		VectorSubtract(self->enemy->client->renderInfo.torsoPoint, eye, dir);
		VectorNormalize(dir);
		if (DotProduct(dir, forward) > best_dot)
		{
			best_dot = DotProduct(dir, forward);
		}
	}
	for (int i = 1; i < globals.num_entities; i++)
	{
		gentity_t* ent = &g_entities[i];
		if (!PInUse(i) || ent->client || !G_ForceCrushGun(self, ent))
		{
			continue;
		}
		ForceCrush_GunMiddle(ent, dir);
		VectorSubtract(dir, eye, dir);
		VectorNormalize(dir);
		if (DotProduct(dir, forward) > best_dot && G_ForceCrushGunSeen(self, ent))
		{
			best_dot = DotProduct(dir, forward);
			best = ent;
		}
	}
	return best;
}

void G_ForceCrushGunStart(gentity_t* gun)
{
	forceCrush_t* c = &s_forceCrush[gun->s.number];
	*c = {};
	c->gun = qtrue;
	c->next = level.time + FORCECRUSH_LIFT;
	c->health = gun->health;
	// it stops turning
	EvaluateTrajectory(&gun->s.apos, level.time, gun->currentAngles);
	G_SetAngles(gun, gun->currentAngles);
	gun->s.loopSound = 0;
	G_Sound(gun, G_SoundIndex("sound/movers/objects/walkway_creak.mp3"));
}

qboolean G_ForceCrushingGun(const gentity_t* gun)
{
	return s_forceCrush[gun->s.number].gun;
}

// let go: qfalse, it was no gun. One that is still whole aims again.
qboolean G_ForceCrushGunEnd(gentity_t* gun)
{
	if (!G_ForceCrushingGun(gun) && (gun->client || gun->s.weapon != WP_TURRET || !gun->ghoul2.size())) // (or: from a savegame)
	{
		return qfalse;
	}
	G_ForceCrushForget(gun->s.number);
	if (gun->inuse && gun->health > 0)
	{
		G_ForceCrushGunPose(gun, 0);
	}
	return qtrue;
}

// every frame it is held. qfalse: it is gone
qboolean G_ForceCrushGunThink(gentity_t* self, gentity_t* gun, const int grip_level)
{
	forceCrush_t* c = &s_forceCrush[gun->s.number];
	vec3_t spot = {}, out = {};

	if (!gun->inuse || gun->health <= 0)
	{
		return qfalse;
	}
	if (gun->nextthink > 0 && gun->nextthink < level.time + 200)
	{
		gun->nextthink = level.time + 200; // it does not aim and shoot meanwhile
	}
	if (level.time < c->next)
	{
		return qtrue;
	}
	c->next = level.time + ForceCrush_Time(grip_level);
	c->snaps++;

	ForceCrush_GunMiddle(gun, spot);
	for (int i = 0; i < 3; i++)
	{
		spot[i] += Q_flrand(-0.4f, 0.4f) * (gun->maxs[i] - gun->mins[i]);
	}
	VectorSubtract(self->client->renderInfo.eyePoint, spot, out);
	VectorNormalize(out);
	if (grip_level > FORCE_LEVEL_1)
	{
		G_PlayEffect(G_EffectIndex("force/crush_snap"), spot, out);
		G_ForceCrushGunPose(gun, c->snaps);
	}
	G_Sound(gun, G_SoundIndex(c->snaps & 1 ? "sound/movers/platforms/garbage_crush.mp3" : "sound/movers/objects/beamcreak.mp3"));

	int damage = ForceCrush_Damage(c->health, grip_level);
	if (grip_level > FORCE_LEVEL_1 && c->snaps >= ForceCrush_Snaps(grip_level) && c->health <= FORCECRUSH_STRONG)
	{
		gun->health = 1; // the last one, as for the droids
		damage = 20;
	}
	G_Damage(gun, self, self, out, spot, damage, DAMAGE_NO_ARMOR | DAMAGE_NO_KNOCKBACK, MOD_CRUSH);
	return gun->inuse && gun->health > 0 ? qtrue : qfalse;
}

// g_main.cpp (the body's ragdoll): what cut 'cut' of 'ent' did to each of 'bones', by the cut's owners (g_limbbody.h "a
// cut's owners"): 0 it stays whole, 1 the plane itself cuts it, 2 it went with the piece, -1 the skeleton has no such
// bone. qfalse: that cut has no owners.
qboolean G_SaberSliceBoneModes(gentity_t* ent, const int cut, const char* const* bones, const int count, signed char* modes)
{
	unsigned long long bits = 0;
	if (!ent || cut < 0 || cut >= ent->saberSliceCount || cut >= MAX_SABER_SLICES || !ent->ghoul2.size() || ent->playerModel < 0
		|| !SaberSlice_OwnedFromFloats(&ent->saberSliceLocal[cut * 6 + 4], &bits))
	{
		return qfalse;
	}
	const mdxaHeader_t* gla = LimbBody_Gla(ent);
	static unsigned char mode[SLICE_MAX_BONES];
	if (!gla || !R_SliceModesOwned(gla, ent->saberSliceBone[cut], bits, SABERSLICE_OWNED_BITS, mode))
	{
		return qfalse;
	}
	// (the numbers of the bones asked for, kept per skeleton and list of names - this is asked every game frame for every
	// cut body in ragdoll. LimbBody_Gla's skeletons stay where they are for good.)
	constexpr int MOST_NAMES = 24;
	static struct
	{
		const mdxaHeader_t* gla;
		const char* const* bones;
		int count;
		short index[MOST_NAMES];
	} s_sliceBoneIndex[4];
	static int s_sliceBoneIndexNext = 0;
	const short* index = nullptr;
	for (const auto& known : s_sliceBoneIndex)
	{
		if (known.gla == gla && known.bones == bones && known.count == count)
		{
			index = known.index;
		}
	}
	if (!index)
	{
		if (count > MOST_NAMES)
		{
			return qfalse;
		}
		auto& fresh = s_sliceBoneIndex[s_sliceBoneIndexNext];
		s_sliceBoneIndexNext = (s_sliceBoneIndexNext + 1) % 4;
		fresh.gla = gla;
		fresh.bones = bones;
		fresh.count = count;
		for (int k = 0; k < count; k++)
		{
			fresh.index[k] = static_cast<short>(R_SliceFindBone(gla, bones[k]));
		}
		index = fresh.index;
	}
	for (int k = 0; k < count; k++)
	{
		modes[k] = index[k] >= 0 ? static_cast<signed char>(mode[index[k]]) : static_cast<signed char>(-1);
	}
	return qtrue;
}

// ---------------------------------------------------------------- what a cut body or piece still has
// DH 2026-12-03 (his report: "ich kann nicht vorhandene Teile danach ein Lichtschwert schnitt verpassen visuell. Obwohl
// da nichts mehr ist", and the thin dark strokes round the body he held up): a body and each of its pieces are the
// WHOLE model, and the renderer leaves out what the cuts took (tr_saberslice.h). What it leaves out is still there,
// unseen, where the skeleton holds it: the saber's trace hit it (the cut effect in the air, damage to the body), and a
// cut's glowing face was drawn on every entity that has the cut in its list - also on the body whose stump a later cut
// gave to a piece, and on a piece for its body's earlier cuts: a dark disc at an unseen bone, beside the body. Here:
// what an entity really has, by its cuts' owners (what it is drawn with, g_limbbody.h "a cut's owners"). Cuts without
// owners (an older save, g_saberSliceOwned 0) are not judged: all as before. g_saberSliceGone 0: all as before.

qboolean G_SaberSliceGoneOn()
{
	return G_SaberSliceGoneCvar()->integer ? qtrue : qfalse;
}

// is the flesh of skeleton bone 'bone' at 'p' (the part's own space) the part's - by every cut but 'skip_cut'?
static qboolean G_SaberSliceHasAt(const limbOwned_t* o, const int bone, const vec3_t p, const int skip_cut, const float tolerance)
{
	for (int k = 0; k < o->count; k++)
	{
		if (k == skip_cut)
		{
			continue;
		}
		const int mode = R_SliceFlag(o->mode[k], bone);
		if (mode == SLICE_PLANE)
		{
			// the plane itself cuts this bone's flesh: by the side the point is on
			if ((DotProduct(o->plane[k], p) - o->plane[k][3]) * o->sign[k] < -tolerance)
			{
				return qfalse;
			}
		}
		else if ((mode == SLICE_GONE) != (o->sign[k] > 0.0f))
		{
			return qfalse; // the cut-away side has it and the part is the other side - or the other way round
		}
	}
	return qtrue;
}

// an entity's cuts and the segments of its skeleton as they stand this game frame (the saber traces several times a frame)
struct sliceHas_t
{
	int ent;
	int time;
	int count;
	int newest; // the time of its newest cut (a new piece in the same entity slot is another entity)
	qboolean known;
	limbOwned_t owned;
	int segs;
	int bone[SABERSLICE_SLOT_COUNT]; // the segment's anchor bone in the skeleton
	vec3_t joint[SABERSLICE_SLOT_COUNT]; // (the part's own space)
	vec3_t child[SABERSLICE_SLOT_COUNT];
	float radius[SABERSLICE_SLOT_COUNT];
};

static const sliceHas_t* G_SaberSliceHas(gentity_t* ent)
{
	static sliceHas_t s_has[4];
	static int s_hasNext = 0;
	const int count = ent->saberSliceCount < MAX_SABER_SLICES ? ent->saberSliceCount : MAX_SABER_SLICES;
	const int newest = ent->saberSliceTime[count - 1];
	for (const auto& known : s_has)
	{
		if (known.ent == ent->s.number && known.time == level.time && known.count == ent->saberSliceCount && known.newest == newest)
		{
			return &known;
		}
	}
	sliceHas_t& h = s_has[s_hasNext];
	s_hasNext = (s_hasNext + 1) % 4;
	h.ent = ent->s.number;
	h.time = level.time;
	h.count = ent->saberSliceCount;
	h.newest = newest;
	h.segs = 0;
	h.known = LimbBody_Owned(ent, &h.owned);
	if (!h.known)
	{
		return &h;
	}
	const float scale = ent->s.modelScale[2] > 0.0f ? ent->s.modelScale[2] : 1.0f;
	for (int b = 0; b < SABERSLICE_SLOT_COUNT; b++)
	{
		const saberSliceSeg_t* seg = SaberSlice_FindSeg(b, G_SaberSliceHasBone, &ent->ghoul2[ent->playerModel]);
		const int bone = seg ? R_SliceFindBone(h.owned.gla, seg->bone) : -1;
		if (bone < 0 || !LimbBody_BonePos(ent, seg->bone, h.joint[h.segs]) || !LimbBody_BonePos(ent, seg->child, h.child[h.segs]))
		{
			continue;
		}
		h.bone[h.segs] = bone;
		h.radius[h.segs] = seg->radius * scale;
		h.segs++;
	}
	return &h;
}

// wp_saber.cpp: is there flesh of 'ent' where the saber's trace hit its model 'model_index' (a world point)? The bone a
// point's flesh follows is taken to be the cut table's segment nearest to it (its flesh radius off); the point is refused
// only when it lies clearly nearer a segment the body (or piece) no longer has than any it has - a hit on drawn flesh is
// not lost where the two are hard to tell apart.
qboolean G_SaberSliceFleshAt(gentity_t* ent, const int model_index, const vec3_t point)
{
	if (!ent || ent->saberSliceCount <= 0 || !G_SaberSliceGoneCvar()->integer || ent->playerModel < 0
		|| ent->playerModel >= ent->ghoul2.size() || model_index != ent->playerModel)
	{
		return qtrue;
	}
	const sliceHas_t* h = G_SaberSliceHas(ent);
	if (!h->known || h->segs <= 0)
	{
		return qtrue;
	}
	// into the part's own space, the model placed as the trace placed it (sv_world.cpp: a client by its legs' yaw at its
	// origin, anything else by its angles at its origin)
	vec3_t angles = {}, axis[3] = {}, d = {}, p = {};
	if (ent->client)
	{
		angles[YAW] = ent->client->ps.legsYaw;
		VectorSubtract(point, ent->svFlags & SVF_USE_CURRENT_ORIGIN ? ent->currentOrigin : ent->client->ps.origin, d);
	}
	else
	{
		VectorCopy(ent->currentAngles, angles);
		VectorSubtract(point, ent->currentOrigin, d);
	}
	AnglesToAxis(angles, axis);
	for (int k = 0; k < 3; k++)
	{
		p[k] = DotProduct(d, axis[k]);
	}
	const float scale = ent->s.modelScale[2] > 0.0f ? ent->s.modelScale[2] : 1.0f;
	float best_has = 99999.0f, best_gone = 99999.0f;
	for (int i = 0; i < h->segs; i++)
	{
		const float score = G_SaberSliceSegmentDist(p, h->joint[i], h->child[i], nullptr) - h->radius[i];
		float& best = G_SaberSliceHasAt(&h->owned, h->bone[i], p, -1, 1.5f * scale) ? best_has : best_gone;
		best = score < best ? score : best;
	}
	// refused: clearly nearer flesh it no longer has - or near no flesh of it at all (the radius trace's far points: on the
	// line through a triangle's plane, tens of units beside the body - the effect of such a hit hung in the air)
	return best_gone + 2.0f * scale < best_has || best_has > 12.0f * scale ? qfalse : qtrue;
}

// cg_players.cpp: which of the entity's cuts have their face on it (bit s: cut s), asked where the bone line crosses
// the cut - the middle of the face, where CG_SaberSliceDrawCap lays it. All bits when its cuts cannot be judged.
int G_SaberSliceFaces(gentity_t* ent)
{
	const int count = ent && ent->saberSliceCount > 0 ? (ent->saberSliceCount < MAX_SABER_SLICES ? ent->saberSliceCount : MAX_SABER_SLICES) : 0;
	const int all = (1 << count) - 1;
	if (count <= 0 || !G_SaberSliceGoneCvar()->integer || ent->playerModel < 0 || ent->playerModel >= ent->ghoul2.size())
	{
		return all;
	}
	// asked every frame the entity is drawn: kept a while (a face comes or goes with a new cut, hardly with the pose)
	static struct
	{
		int count;
		int newest;
		int time;
		int faces;
	} s_faces[MAX_GENTITIES];
	auto& known = s_faces[ent->s.number];
	const int newest = ent->saberSliceTime[count - 1];
	if (known.count == ent->saberSliceCount && known.newest == newest && level.time >= known.time && level.time < known.time + 500)
	{
		return known.faces;
	}
	known.count = ent->saberSliceCount;
	known.newest = newest;
	known.time = level.time;
	known.faces = all;
	static limbOwned_t s_owned;
	if (!LimbBody_Owned(ent, &s_owned) || s_owned.count != count)
	{
		return all;
	}
	int faces = 0;
	for (int s = 0; s < count; s++)
	{
		const saberSliceSeg_t* seg = SaberSlice_FindSeg(ent->saberSliceBone[s], G_SaberSliceHasBone, &ent->ghoul2[ent->playerModel]);
		const int bone = seg ? R_SliceFindBone(s_owned.gla, seg->bone) : -1;
		vec3_t joint = {}, child = {}, u = {}, center = {};
		if (bone < 0 || !LimbBody_BonePos(ent, seg->bone, joint) || !LimbBody_BonePos(ent, seg->child, child))
		{
			faces |= 1 << s;
			continue;
		}
		VectorSubtract(child, joint, u);
		const float len = VectorNormalize(u);
		const float* n = s_owned.plane[s];
		float nu = DotProduct(n, u);
		if (fabsf(nu) < 0.3f)
		{
			nu = nu < 0.0f ? -0.3f : 0.3f;
		}
		VectorMA(joint, Com_Clamp(-len, len * 2.0f, (n[3] - DotProduct(n, joint)) / nu), u, center);
		if (G_SaberSliceHasAt(&s_owned, bone, center, s, 1.0f))
		{
			faces |= 1 << s;
		}
	}
	known.faces = faces;
	return faces;
}

// a weapon in a hand that goes with the piece is taken off the body
static void G_SaberSliceDropHandWeapons(gentity_t* ent, const int bone, const vec3_t normal, const float dist)
{
	for (int hand = 0; hand < 2; hand++)
	{
		if (ent->weaponModel[hand] < 0)
		{
			continue;
		}
		if (hand == 0 && ent->client->ps.saberInFlight)
		{
			continue;
		}
		qboolean gone = qfalse;
		if (SaberSlice_IsTorso(bone))
		{
			// the arm goes with the side its shoulder is on
			vec3_t shoulder = {};
			gone = static_cast<qboolean>(G_SaberSliceBonePos(ent, hand == 0 ? "rclavical" : "lclavical", shoulder)
				&& DotProduct(normal, shoulder) - dist > 0.0f);
		}
		else if (hand == 0)
		{
			gone = static_cast<qboolean>(bone == SABERSLICE_BONE_RHUMERUS || bone == SABERSLICE_BONE_RRADIUS);
		}
		else
		{
			gone = static_cast<qboolean>(bone == SABERSLICE_BONE_LHUMERUS || bone == SABERSLICE_BONE_LRADIUS);
		}
		if (!gone)
		{
			continue;
		}
		if (ent->weaponModel[hand] > 0)
		{
			gi.G2API_RemoveGhoul2Model(ent->ghoul2, ent->weaponModel[hand]);
		}
		ent->weaponModel[hand] = -1;
		if (hand == 0 && ent->client->ps.saberEntityNum != ENTITYNUM_NONE && ent->client->ps.saberEntityNum > 0)
		{
			if (g_entities[ent->client->ps.saberEntityNum].inuse)
			{
				G_FreeEntity(&g_entities[ent->client->ps.saberEntityNum]);
			}
			ent->client->ps.saberEntityNum = ENTITYNUM_NONE;
		}
	}
}

// models whose saber hits never get humanoid hit surfaces (G_GetHitLocFromSurfName skips them), so no hit location
// and no DAMAGE_DISMEMBER: the SBD and droideka use humanoid-named GLAs (g_standard_humanoid says yes) but must still
// go to the saber cut on their own (DH 2026-10-31)
static qboolean G_SaberSliceNoHitSurfaces(const gentity_t* ent)
{
	if (!ent || !ent->client)
	{
		return qfalse;
	}
	switch (ent->client->NPC_class)
	{
	case CLASS_SBD: case CLASS_DROIDEKA: case CLASS_R2D2: case CLASS_R5D2: case CLASS_GONK: case CLASS_MOUSE:
	case CLASS_SEEKER: case CLASS_INTERROGATOR: case CLASS_SENTRY: case CLASS_PROBE:
		return qtrue;
	default:
		return qfalse;
	}
}

// DH 2026-12-02: when the newest piece of a saber cut was made (cg_ents.cpp draws a new piece by the game's state of it
// until a snapshot has it: CG_AddNewSlicePieces)
int g_saberSliceNewTime = 0;

/*
G_SaberSlice: cut ent at the last saber hit on it. Returns qfalse when it can't
(then the caller may use the old limb dismemberment).
*/
static qboolean G_SaberSlice(gentity_t* ent, const int hit_loc)
{
	if (!G_SaberSliceCvar()->integer || !ent || !ent->client || ent->playerModel < 0 || !ent->ghoul2.size())
	{
		return qfalse;
	}
	if (s_saberSliceHit.victim != ent->s.number || level.time - s_saberSliceHit.time > 150)
	{
		return qfalse; // no saber hit to take the blade from (e.g. a scripted dismemberment)
	}
	if (ent->saberSliceCount >= MAX_SABER_SLICES || ent->saberSliceInvert || G_SaberSliceExcluded(ent))
	{
		return qfalse;
	}

	// DH 2026-12-03 (his video 23:16: "ein Bein aufgehoben und ein Stueck vom Koerper ist mit aufgehoben worden"): a
	// segment an earlier cut took away is not cut again. The saber's trace hits the body's whole model, the cut-away side
	// too: a thrown saber that went on through where the leg or the upper body had been cut the stump a second time, and
	// the new piece was the thin slab between the two cuts - a loose dark shard beside the body that the grip could take.
	// Who has what is the cuts' own decision (their owners - what the body is drawn with).
	static limbOwned_t s_bodyHas;
	const qboolean body_has_known = ent->saberSliceCount > 0 && G_SaberSliceGoneCvar()->integer && LimbBody_Owned(ent, &s_bodyHas)
		? qtrue : qfalse;

	// pick the bone segment nearest the contact point (this skeleton's segments from the cut table)
	const float scale = ent->s.modelScale[2] > 0.0f ? ent->s.modelScale[2] : 1.0f;
	int best_bone = -1;
	const saberSliceSeg_t* best_seg = nullptr;
	float best_score = 9999.0f;
	vec3_t best_joint = {}, best_child = {};
	for (int b = 0; b < SABERSLICE_SLOT_COUNT; b++)
	{
		vec3_t joint = {}, child = {};
		const saberSliceSeg_t* seg = SaberSlice_FindSeg(b, G_SaberSliceHasBone, &ent->ghoul2[ent->playerModel]);
		if (!seg || !G_SaberSliceBonePos(ent, seg->bone, joint) || !G_SaberSliceBonePos(ent, seg->child, child))
		{
			continue;
		}
		qboolean already = qfalse;
		for (int i = 0; i < ent->saberSliceCount; i++)
		{
			if (ent->saberSliceBone[i] == b)
			{
				already = qtrue;
			}
		}
		if (already)
		{
			continue;
		}
		if (body_has_known && !LimbBody_OwnedJoint(ent, &s_bodyHas, seg->bone))
		{
			continue; // (it went with an earlier cut's piece)
		}
		const float score = G_SaberSliceSegmentDist(s_saberSliceHit.point, joint, child, nullptr) - seg->radius * scale;
		if (score < best_score)
		{
			best_score = score;
			best_bone = b;
			best_seg = seg;
			VectorCopy(joint, best_joint);
			VectorCopy(child, best_child);
		}
	}
	if (best_bone < 0 || !best_seg || best_score > 8.0f * scale)
	{
		return qfalse;
	}

	// the plane the blade swept through, turned towards the bone so a limb is never cut lengthwise
	vec3_t axis = {}, normal = {};
	VectorSubtract(best_child, best_joint, axis);
	const float seg_len = VectorNormalize(axis);
	if (seg_len < 1.0f)
	{
		return qfalse;
	}
	CrossProduct(s_saberSliceHit.blade, s_saberSliceHit.swing, normal);
	if (VectorNormalize(normal) < 0.001f)
	{
		VectorCopy(axis, normal);
	}
	if (DotProduct(normal, axis) < 0.0f)
	{
		VectorScale(normal, -1.0f, normal); // the cut away side is towards the child bone
	}
	const float min_cos = SaberSlice_IsTorso(best_bone) ? 0.5f : SaberSlice_IsNeck(best_bone) ? 0.6f : 0.7f;
	const float cos_a = DotProduct(normal, axis);
	if (cos_a < min_cos)
	{
		vec3_t perp = {};
		VectorMA(normal, -cos_a, axis, perp);
		if (VectorNormalize(perp) < 0.001f)
		{
			PerpendicularVector(perp, axis);
		}
		const float sin_max = sqrtf(1.0f - min_cos * min_cos);
		VectorScale(axis, min_cos, normal);
		VectorMA(normal, sin_max, perp, normal);
		VectorNormalize(normal);
	}

	// DH 2026-12-02: a droid on legs or wheels keeps the side it STANDS on. The child bone of an astromech's body is its
	// leg: the legs were cut away and its dome stood in the air where it had been (it has no death animation that
	// lays it down - nobody saw that while a dead droid exploded and was gone). The upper side is the piece now.
	if (normal[2] < -0.3f
		&& (ent->client->NPC_class == CLASS_R2D2 || ent->client->NPC_class == CLASS_R5D2 || ent->client->NPC_class == CLASS_GONK
			|| ent->client->NPC_class == CLASS_MOUSE))
	{
		VectorScale(normal, -1.0f, normal);
	}

	// through the contact point, but crossing the bone inside its segment
	float dist = DotProduct(normal, s_saberSliceHit.point);
	{
		const float n_joint = DotProduct(normal, best_joint);
		const float n_len = DotProduct(normal, axis) * seg_len;
		float t = n_len > 0.001f ? (dist - n_joint) / n_len : 0.5f;
		t = Com_Clamp(0.15f, 0.85f, t);
		dist = n_joint + t * n_len;
	}

	// store the cut in the anchor bone's space
	const int bolt = gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], best_seg->bone);
	gi.G2API_AddBolt(&ent->ghoul2[ent->playerModel], best_seg->child); // for the cgame's caps, before the copy
	mdxaBone_t bone_matrix = {};
	if (!G_SaberSliceBoltMatrix(ent, bolt, &bone_matrix))
	{
		return qfalse;
	}
	const float world_plane[4] = { normal[0], normal[1], normal[2], dist };
	float bone_plane[4] = {};
	SaberSlice_PlaneToBone(bone_matrix.matrix, world_plane, bone_plane);
	// DH 2026-12-02: who goes with the cut-away side is decided now, once, and kept with the cut (g_limbbody.h "a cut's
	// owners"): the body, this piece and every later piece of this body are drawn by it, and the pieces' bodies built
	float cut_owners[2] = {};
	LimbBody_CutOwners(ent, best_bone, world_plane, cut_owners);

	// the piece: a copy of the body that shows only the cut away side
	gentity_t* piece = G_Spawn();
	if (!piece)
	{
		return qfalse;
	}
	vec3_t cut_center = {};
	{
		const float n_joint = DotProduct(normal, best_joint);
		const float n_len = DotProduct(normal, axis) * seg_len;
		const float t = n_len > 0.001f ? (dist - n_joint) / n_len : 0.5f;
		VectorMA(best_joint, t * seg_len, axis, cut_center);
	}
	G_SetOrigin(piece, ent->currentOrigin);
	gi.G2API_CopyGhoul2Instance(ent->ghoul2, piece->ghoul2, 0);
	piece->playerModel = 0;
	piece->craniumBone = ent->craniumBone;
	piece->cervicalBone = ent->cervicalBone;
	piece->thoracicBone = ent->thoracicBone;
	piece->upperLumbarBone = ent->upperLumbarBone;
	piece->lowerLumbarBone = ent->lowerLumbarBone;
	piece->hipsBone = ent->hipsBone;
	piece->rootBone = ent->rootBone;

	// freeze the copy in the pose it had when it was cut, and turn it around the cut
	piece->motionBone = ent->motionBone;
	const int frozen_bones[] = { piece->rootBone, piece->motionBone, piece->lowerLumbarBone };
	for (const int frozen_bone : frozen_bones)
	{
		if (frozen_bone >= 0) // droids and creatures may not have them
		{
			gi.G2API_PauseBoneAnimIndex(&piece->ghoul2[piece->playerModel], frozen_bone, cg.time);
		}
	}
	if (bolt >= 0) // item 354: never a bad bolt index into SetNewOrigin
	{
		gi.G2API_SetNewOrigin(&piece->ghoul2[0], bolt);
	}
	{
		mdxaBone_t m = {};
		vec3_t pivot = {};
		G_SaberSliceBoltMatrix(ent, bolt, &m);
		gi.G2API_GiveMeVectorFromMatrix(m, ORIGIN, pivot);
		G_HeldBodyToDrawn(ent, pivot);
		G_SetOrigin(piece, pivot);
	}

	// copy the body's earlier cuts (same pose, same bone space), then add this one the other way round
	piece->saberSliceCount = 0;
	for (int i = 0; i < ent->saberSliceCount && piece->saberSliceCount < MAX_SABER_SLICES - 1; i++)
	{
		const int n = piece->saberSliceCount++;
		piece->saberSliceBone[n] = ent->saberSliceBone[i];
		piece->saberSliceBolt[n] = ent->saberSliceBolt[i];
		memcpy(&piece->saberSliceLocal[n * 6], &ent->saberSliceLocal[i * 6], sizeof(float) * 6);
		piece->saberSliceTime[n] = ent->saberSliceTime[i];
	}
	{
		const int n = piece->saberSliceCount++;
		piece->saberSliceBone[n] = best_bone;
		piece->saberSliceBolt[n] = bolt;
		memcpy(&piece->saberSliceLocal[n * 6], bone_plane, sizeof(float) * 4);
		memcpy(&piece->saberSliceLocal[n * 6 + 4], cut_owners, sizeof(cut_owners));
		piece->saberSliceTime[n] = level.time;
		piece->saberSliceInvert = 1 << n;
	}

	piece->classname = "limb";
	piece->owner = ent;
	piece->enemy = ent->enemy;
	piece->count = -1; // not a limb anim: CG_Limb must not strip the owner's weapons (G_SaberSliceDropHandWeapons does it)
	piece->s.radius = 60;
	piece->e_clThinkFunc = clThinkF_CG_Limb;
	piece->e_ThinkFunc = thinkF_LimbThink;
	piece->nextthink = level.time + FRAMETIME;
	piece->svFlags = SVF_USE_CURRENT_ORIGIN;
	piece->clipmask = MASK_SOLID | CONTENTS_THINGBOX; // (CONTENTS_THINGBOX, 2026-12-22: it lies on a crate as a body does, it fell through)
	piece->contents = CONTENTS_CORPSE;
	const float box = SaberSlice_IsTorso(best_bone) ? 6.0f : 3.0f;
	VectorSet(piece->mins, -box, -box, -box);
	VectorSet(piece->maxs, box, box, box);
	VectorCopy(ent->s.modelScale, piece->s.modelScale);
	piece->startRGBA[0] = ent->client->renderInfo.customRGBA[0];
	piece->startRGBA[1] = ent->client->renderInfo.customRGBA[1];
	piece->startRGBA[2] = ent->client->renderInfo.customRGBA[2];

	trace_t trace;
	gi.trace(&trace, piece->s.pos.trBase, piece->mins, piece->maxs, piece->s.pos.trBase, piece->s.number, piece->clipmask,
		static_cast<EG2_Collision>(0), 0);
	if (trace.startsolid)
	{
		// wedged in a wall: a small box always fits
		VectorSet(piece->mins, -2, -2, -2);
		VectorSet(piece->maxs, 2, 2, 2);
	}
	if (G_LimbPhysicsCvar()->integer)
	{
		// DH 2026-11-30: a piece starts on the body's side of a wall. The cut bone of someone who stands at a wall can
		// lie in it or behind it: the piece hung in the wall or fell down behind it.
		trace_t from_body;
		gi.trace(&from_body, ent->currentOrigin, piece->mins, piece->maxs, piece->s.pos.trBase, ent->s.number, piece->clipmask,
			static_cast<EG2_Collision>(0), 0);
		if ((from_body.startsolid || from_body.allsolid) && ent->enemy && ent->enemy->inuse)
		{
			// the body itself stands in it (hidden run tp_w6: a rebel with his origin on the face of the arena's gate):
			// from the one who cut him then
			gi.trace(&from_body, ent->enemy->currentOrigin, piece->mins, piece->maxs, piece->s.pos.trBase, ent->enemy->s.number,
				piece->clipmask, static_cast<EG2_Collision>(0), 0);
		}
		if (!from_body.startsolid && !from_body.allsolid && from_body.fraction < 1.0f)
		{
			VectorCopy(from_body.endpos, piece->s.pos.trBase);
		}
	}
	VectorCopy(piece->s.pos.trBase, piece->currentOrigin);

	piece->s.eType = ET_THINKER;
	piece->physicsBounce = 0.2f;
	piece->s.eFlags |= EF_BOUNCE_SHRAPNEL;
	piece->s.pos.trType = TR_GRAVITY;
	piece->s.pos.trTime = level.time;
	VectorSet(piece->s.angles2, -1, 0, 0); // any pitch is fine when it comes to rest
	const vec3_t piece_angles = { 0, ent->client->ps.legsYaw, 0 };
	VectorCopy(piece_angles, piece->s.apos.trBase);
	VectorCopy(piece_angles, piece->currentAngles);
	piece->s.apos.trTime = level.time;
	piece->s.apos.trType = TR_LINEAR;

	// thrown along the swing, a little up; the head and small limbs fly further
	vec3_t swing = {};
	VectorCopy(s_saberSliceHit.swing, swing);
	VectorNormalize(swing);
	const float push = SaberSlice_IsTorso(best_bone) ? 70.0f : 140.0f;
	VectorMA(ent->client->ps.velocity, push, swing, piece->s.pos.trDelta);
	VectorMA(piece->s.pos.trDelta, push * 0.35f, normal, piece->s.pos.trDelta);
	piece->s.pos.trDelta[2] += SaberSlice_IsTorso(best_bone) ? 30.0f : 60.0f;
	VectorClear(piece->s.apos.trDelta);
	const float spin = SaberSlice_IsTorso(best_bone) ? 60.0f : 300.0f;
	piece->s.apos.trDelta[0] = Q_flrand(-spin, spin);
	piece->s.apos.trDelta[1] = Q_flrand(-spin, spin);
	piece->s.apos.trDelta[2] = Q_flrand(-spin, spin) * 0.5f;
	gi.linkentity(piece);
	g_saberSliceNewTime = level.time;
	if (SaberSlice_IsTorso(best_bone))
	{
		G_HeldBodyGripToPiece(ent, piece); // (DH 2026-12-02: the upper half stays in the grip)
	}

	// the body: hide the cut away side
	{
		const int n = ent->saberSliceCount++;
		ent->saberSliceBone[n] = best_bone;
		ent->saberSliceBolt[n] = bolt;
		memcpy(&ent->saberSliceLocal[n * 6], bone_plane, sizeof(float) * 4);
		memcpy(&ent->saberSliceLocal[n * 6 + 4], cut_owners, sizeof(cut_owners));
		ent->saberSliceTime[n] = level.time;
	}
	G_SaberSliceDropHandWeapons(ent, best_bone, normal, dist);
	if (hit_loc >= 0 && hit_loc < HL_MAX)
	{
		ent->locationDamage[hit_loc] = Q3_INFINITE;
	}
	ent->client->dismembered = true;

	// sparks at the contact point, smoke from both cut faces
	G_PlayEffect(G_EffectIndex("saber/saber_cut"), cut_center, normal);
	G_PlayEffect(G_EffectIndex("sparks/spark_nosnd"), s_saberSliceHit.point, swing);
	{
		// a droid's cut faces spark (hot metal), everyone else's smoke
		const bool metal = G_SaberSliceIsMetal(ent) != qfalse;
		const int cut_fx = G_EffectIndex(metal ? "sparks/spark_nosnd" : "saber/limb_bolton");
		if (G_SaberSliceGoneCvar()->integer)
		{
			// from the faces themselves (DH 2026-12-03): the bolt is the anchor joint, and on the piece that joint is in
			// its unseen rest - the smoke hung beside the flying piece. Each face looks out of its own side.
			vec3_t piece_face = {};
			VectorScale(normal, -1.0f, piece_face);
			G_PlayEffect(cut_fx, cut_center, normal);
			G_PlayEffect(cut_fx, cut_center, piece_face);
		}
		else
		{
			G_PlayEffect(cut_fx, ent->playerModel, bolt, ent->s.number, cut_center);
			G_PlayEffect(cut_fx, piece->playerModel, bolt, piece->s.number, cut_center);
		}
	}

	// only one cut per hit
	s_saberSliceHit.victim = ENTITYNUM_NONE;
	return qtrue;
}

// the old limb cut, or the saber slice when it's on
// set while a wampa that held its attacker loses its arm (G_Damage, player_die): that is always the classic arm cut,
// never a saber slice at the last hit point (the slice cut the chest instead and the arm stayed on)
static qboolean s_wampaArmCut = qfalse;

static qboolean G_SaberSliceOrDismember(gentity_t* ent, vec3_t point,
	const char* limb_bone, const char* rotate_bone, const char* limb_name,
	const char* limb_cap_name, const char* stub_cap_name, const char* limb_tag_name,
	const char* stub_tag_name,
	const int limb_anim, const float limb_roll_base, const float limb_pitch_base,
	const int hit_loc)
{
	if (!s_wampaArmCut && G_SaberSliceCvar()->integer && ent->client && !G_SaberSliceExcluded(ent))
	{
		if (G_SaberSlice(ent, hit_loc))
		{
			return qtrue;
		}
		if (ent->saberSliceCount > 0)
		{
			return qfalse; // already sliced: never mix in the old limb cuts
		}
	}
	return G_Dismember(ent, point, limb_bone, rotate_bone, limb_name, limb_cap_name, stub_cap_name,
		limb_tag_name, stub_tag_name, limb_anim, limb_roll_base, limb_pitch_base, hit_loc);
}

static qboolean G_Dismemberable(const gentity_t* self, const int hit_loc)
{
	if (in_camera)
	{
		//cannot dismember me right now
		return qfalse;
	}
	if (self->client->dismembered)
	{
		//cannot dismember me right now
		return qfalse;
	}
	if (g_dismemberProbabilities->value > 0.0f)
	{
		//use the ent-specific dismemberProbabilities
		float dismember_prob = 0.0f;
		// check which part of the body it is. Then check the npc's probability
		// of that body part coming off, if it doesn't pass, return out.
		switch (hit_loc)
		{
		case HL_LEG_RT:
		case HL_LEG_LT:
			dismember_prob = self->client->dismemberProbLegs;
			break;
		case HL_WAIST:
			dismember_prob = self->client->dismemberProbWaist;
			break;
		case HL_BACK_RT:
		case HL_BACK_LT:
		case HL_CHEST_RT:
		case HL_CHEST_LT:
		case HL_ARM_RT:
		case HL_ARM_LT:
			dismember_prob = self->client->dismemberProbArms;
			break;
		case HL_HAND_RT:
		case HL_HAND_LT:
			dismember_prob = self->client->dismemberProbHands;
			break;
		case HL_HEAD:
			dismember_prob = self->client->dismemberProbHead;
			break;
		default:
			return qfalse;
		}
		//check probability of this happening on this npc
		if (floor(Q_flrand(1, 100) * g_dismemberProbabilities->value) > dismember_prob * 2.0f)
		{
			return qfalse;
		}
	}
	return qtrue;
}

constexpr auto MAX_VARIANTS = 8;

// Add any custom names you want here.
// You can extend this list without touching the logic.
static const char* g_handSuffixes[] =
{
	"_tcw",
	"_test",
	"_ccc",
	"_model",
	"_custom",
	"_alt",
	"_skin",
	"_rod",
	"_swo",
	"_ep2",
	"_robotic",
	"_glove",
	nullptr
};

/*
===============================
G_GetRootSurfNameWithVariant

Attempts to resolve a surface name by checking:
1. The base name (rootSurfName)
2. Custom suffixes (rootSurfName + suffix)
3. Legacy variants (rootSurfName + 'a'..'h')

Returns qtrue if a matching surface is found and writes it into returnSurfName.
===============================
*/
qboolean G_GetRootSurfNameWithVariant(gentity_t* ent, const char* rootSurfName, char* returnSurfName, const int returnSize)
{
	if (!ent || !rootSurfName || !returnSurfName)
	{
		Com_Printf(S_COLOR_RED "G_GetRootSurfNameWithVariant: invalid parameters\n" S_COLOR_WHITE);
		return qfalse;
	}

	// ---------------------------------------------------------
	// 1. Base name
	// ---------------------------------------------------------
	if (!gi.G2API_GetSurfaceRenderStatus(&ent->ghoul2[ent->playerModel], rootSurfName))
	{
		Q_strncpyz(returnSurfName, rootSurfName, returnSize);
		return qtrue;
	}

	// ---------------------------------------------------------
	// 2. Generic custom-hand support:
	//    If rootSurfName is "l_hand" or "r_hand",
	//    try rootSurfName + "_" which matches ANY custom hand name.
	// ---------------------------------------------------------
	if (!Q_stricmp(rootSurfName, "l_hand") || !Q_stricmp(rootSurfName, "r_hand"))
	{
		char prefixName[MAX_QPATH] = { 0 };
		Com_sprintf(prefixName, sizeof(prefixName), "%s_", rootSurfName);

		if (!gi.G2API_GetSurfaceRenderStatus(&ent->ghoul2[ent->playerModel], prefixName))
		{
			Q_strncpyz(returnSurfName, prefixName, returnSize);
			return qtrue;
		}
	}

	// ---------------------------------------------------------
	// 3. Custom suffixes (supports ANY hand name you add)
	// ---------------------------------------------------------
	for (int i = 0; g_handSuffixes[i] != nullptr; i++)
	{
		char testName[MAX_QPATH] = { 0 };
		Com_sprintf(testName, sizeof(testName), "%s%s", rootSurfName, g_handSuffixes[i]);

		if (!gi.G2API_GetSurfaceRenderStatus(&ent->ghoul2[ent->playerModel], testName))
		{
			Q_strncpyz(returnSurfName, testName, returnSize);
			return qtrue;
		}
	}

	// ---------------------------------------------------------
	// 4. Legacy variants (rootSurfName + 'a'..'h')
	// ---------------------------------------------------------
	for (int i = 0; i < MAX_VARIANTS; i++)
	{
		Com_sprintf(returnSurfName, returnSize, "%s%c", rootSurfName, 'a' + i);

		if (!gi.G2API_GetSurfaceRenderStatus(&ent->ghoul2[ent->playerModel], returnSurfName))
		{
			return qtrue;
		}
	}

	// ---------------------------------------------------------
	// Nothing found
	// ---------------------------------------------------------
	Q_strncpyz(returnSurfName, rootSurfName, returnSize);
	return qfalse;
}

extern qboolean g_standard_humanoid(gentity_t* self);

static qboolean G_DoDismembermentnormal(gentity_t* self, vec3_t point, const int mod, const int hit_loc,
	const qboolean force = qfalse)
{
	if (mod == MOD_SABER) //only lightsaber
	{
		//FIXME: don't do strcmps here
		if (g_standard_humanoid(self)
			&& (force || g_dismemberProbabilities->value > 0.0f))
		{
			//either it's a forced dismemberment or we're using probabilities (which are checked before this) or we've done enough damage to this location
			const char* limb_bone = nullptr, * rotate_bone = nullptr, * limb_tag_name = nullptr, * stub_tag_name = nullptr;
			int anim = -1;
			float limb_roll_base = 0, limb_pitch_base = 0;
			qboolean do_dismemberment = qfalse;
			char limb_name[MAX_QPATH] = {};
			char stub_name[MAX_QPATH] = {};
			char limb_cap_name[MAX_QPATH] = {};
			char stub_cap_name[MAX_QPATH] = {};

			switch (hit_loc) //self->hit_loc
			{
			case HL_LEG_RT:
				do_dismemberment = qtrue;
				limb_bone = "rtibia";
				rotate_bone = "rtalus";
				G_GetRootSurfNameWithVariant(self, "r_leg", limb_name, sizeof limb_name);
				G_GetRootSurfNameWithVariant(self, "hips", stub_name, sizeof stub_name);
				Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_hips", limb_name);
				Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_r_leg", stub_name);
				limb_tag_name = "*r_leg_cap_hips";
				stub_tag_name = "*hips_cap_r_leg";
				anim = BOTH_DISMEMBER_RLEG;
				limb_roll_base = 0;
				limb_pitch_base = 0;
				break;
			case HL_LEG_LT:
				do_dismemberment = qtrue;
				limb_bone = "ltibia";
				rotate_bone = "ltalus";
				G_GetRootSurfNameWithVariant(self, "l_leg", limb_name, sizeof limb_name);
				G_GetRootSurfNameWithVariant(self, "hips", stub_name, sizeof stub_name);
				Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_hips", limb_name);
				Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_l_leg", stub_name);
				limb_tag_name = "*l_leg_cap_hips";
				stub_tag_name = "*hips_cap_l_leg";
				anim = BOTH_DISMEMBER_LLEG;
				limb_roll_base = 0;
				limb_pitch_base = 0;
				break;
			case HL_WAIST:
				do_dismemberment = qtrue;
				limb_bone = "pelvis";
				rotate_bone = "thoracic";
				Q_strncpyz(limb_name, "torso", sizeof limb_name);
				Q_strncpyz(limb_cap_name, "torso_cap_hips", sizeof limb_cap_name);
				Q_strncpyz(stub_cap_name, "hips_cap_torso", sizeof stub_cap_name);
				limb_tag_name = "*torso_cap_hips";
				stub_tag_name = "*hips_cap_torso";
				anim = BOTH_DISMEMBER_TORSO1;
				limb_roll_base = 0;
				limb_pitch_base = 0;
				break;
			case HL_CHEST_RT:
			case HL_ARM_RT:
			case HL_BACK_RT:
				do_dismemberment = qtrue;
				limb_bone = "rhumerus";
				rotate_bone = "rradius";
				G_GetRootSurfNameWithVariant(self, "r_arm", limb_name, sizeof limb_name);
				G_GetRootSurfNameWithVariant(self, "torso", stub_name, sizeof stub_name);
				Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_torso", limb_name);
				Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_r_arm", stub_name);
				limb_tag_name = "*r_arm_cap_torso";
				stub_tag_name = "*torso_cap_r_arm";
				anim = BOTH_DISMEMBER_RARM;
				limb_roll_base = 0;
				limb_pitch_base = 0;
				break;
			case HL_CHEST_LT:
			case HL_ARM_LT:
			case HL_BACK_LT:
				do_dismemberment = qtrue;
				limb_bone = "lhumerus";
				rotate_bone = "lradius";
				G_GetRootSurfNameWithVariant(self, "l_arm", limb_name, sizeof limb_name);
				G_GetRootSurfNameWithVariant(self, "torso", stub_name, sizeof stub_name);
				Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_torso", limb_name);
				Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_l_arm", stub_name);
				limb_tag_name = "*l_arm_cap_torso";
				stub_tag_name = "*torso_cap_l_arm";
				anim = BOTH_DISMEMBER_LARM;
				limb_roll_base = 0;
				limb_pitch_base = 0;
				break;
			case HL_HAND_RT:
				do_dismemberment = qtrue;
				limb_bone = "rradiusX";
				rotate_bone = "rhand";
				G_GetRootSurfNameWithVariant(self, "r_hand", limb_name, sizeof limb_name);
				G_GetRootSurfNameWithVariant(self, "r_arm", stub_name, sizeof stub_name);
				Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_r_arm", limb_name);
				Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_r_hand", stub_name);
				limb_tag_name = "*r_hand_cap_r_arm";
				stub_tag_name = "*r_arm_cap_r_hand";
				anim = BOTH_DISMEMBER_RARM;
				limb_roll_base = 0;
				limb_pitch_base = 0;
				break;
			case HL_HAND_LT:
				do_dismemberment = qtrue;
				limb_bone = "lradiusX";
				rotate_bone = "lhand";
				G_GetRootSurfNameWithVariant(self, "l_hand", limb_name, sizeof limb_name);
				G_GetRootSurfNameWithVariant(self, "l_arm", stub_name, sizeof stub_name);
				Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_l_arm", limb_name);
				Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_l_hand", stub_name);
				limb_tag_name = "*l_hand_cap_l_arm";
				stub_tag_name = "*l_arm_cap_l_hand";
				anim = BOTH_DISMEMBER_LARM;
				limb_roll_base = 0;
				limb_pitch_base = 0;
				break;
			case HL_HEAD:
				do_dismemberment = qtrue;
				limb_bone = "cervical";
				rotate_bone = "cranium";
				Q_strncpyz(limb_name, "head", sizeof limb_name);
				Q_strncpyz(limb_cap_name, "head_cap_torso", sizeof limb_cap_name);
				Q_strncpyz(stub_cap_name, "torso_cap_head", sizeof stub_cap_name);
				limb_tag_name = "*head_cap_torso";
				stub_tag_name = "*torso_cap_head";
				anim = BOTH_DISMEMBER_HEAD1;
				limb_roll_base = -1;
				limb_pitch_base = -1;
				break;
			case HL_FOOT_RT:
			case HL_FOOT_LT:
			case HL_CHEST:
			case HL_BACK:
			default:
				break;
			}
			if (do_dismemberment)
			{
				return G_SaberSliceOrDismember(self, point, limb_bone, rotate_bone, limb_name, limb_cap_name, stub_cap_name,
					limb_tag_name,
					stub_tag_name, anim, limb_roll_base, limb_pitch_base, hit_loc);
			}
		}
	}
	return qfalse;
}

extern qboolean WP_SaberBodyNoCut(const gentity_t* body);

qboolean G_DoDismemberment(gentity_t* self, vec3_t point, const int mod, const int hit_loc,
	const qboolean force = qfalse)
{
	if (mod == MOD_SABER && WP_SaberBodyNoCut(self))
	{// a thrown saber sticks (or is stuck) in this body: a normal death, no saber cut or dismemberment (DH 2026-11-01)
		return qfalse;
	}
	if (mod == MOD_SABER) //only lightsaber
	{
		if (!g_standard_humanoid(self) || G_SaberSliceNoHitSurfaces(self))
		{
			// own skeleton (droids, creatures): the saber cuts it where the cut table knows its bones (DH 2026-10-31).
			// qfalse: no "lost the right hand" anim for these
			if (g_dismemberment->integer && G_SaberSliceCvar()->integer && self->client)
			{
				G_SaberSlice(self, hit_loc);
			}
			return qfalse;
		}
		// (MD 9 cce9d21, DH 2026-11-23) Saber Slice: the slice does not wait for a hit location. With saber damage Low /
		// Medium the saber code only passes one on when the classic test lets the blow through (the NPC's dismember chances,
		// the blade square to the limb's cap) - mostly it does not, the blow arrived here with HL_NONE and neither a slice
		// nor a limb cut was made. The slice cuts where the blade touched (G_SaberSliceSetHit, set just before the
		// damage), so such a blow goes straight to it.
		if (hit_loc == HL_NONE && g_dismemberment->integer > 0 && G_SaberSliceCvar()->integer && self->client
			&& !s_wampaArmCut && !G_SaberSliceExcluded(self))
		{
			return G_SaberSlice(self, hit_loc);
		}
		if (g_standard_humanoid(self)
			&& (force || g_dismemberProbabilities->value > 0.0f))
		{
			const char* limb_bone = nullptr, * rotate_bone = nullptr, * limb_tag_name = nullptr, * stub_tag_name = nullptr;
			int anim = -1;
			float limb_roll_base = 0, limb_pitch_base = 0;
			qboolean do_dismemberment = qfalse;
			char limb_name[MAX_QPATH] = {};
			char stub_name[MAX_QPATH] = {};
			char limb_cap_name[MAX_QPATH] = {};
			char stub_cap_name[MAX_QPATH] = {};

			// Saber Slice (2026-11-17): the cut goes where the blade hit, so with Saber Slice every Model Dismemberment
			// level above Off cuts the same body parts as High (Low / Medium only limit the Classic limb cuts)
			int dismember_level = g_dismemberment->integer;
			if (dismember_level > 0 && dismember_level < 3 && G_SaberSliceCvar()->integer && self->client
				&& !G_SaberSliceExcluded(self))
			{
				dismember_level = 3;
			}

			switch (hit_loc) //self->hit_loc
			{
			case HL_LEG_RT:
				if (dismember_level)
				{
					do_dismemberment = qtrue;
					limb_bone = "rtibia";
					rotate_bone = "rtalus";
					G_GetRootSurfNameWithVariant(self, "r_leg", limb_name, sizeof limb_name);
					G_GetRootSurfNameWithVariant(self, "hips", stub_name, sizeof stub_name);
					Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_hips", limb_name);
					Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_r_leg", stub_name);
					limb_tag_name = "*r_leg_cap_hips";
					stub_tag_name = "*hips_cap_r_leg";
					anim = BOTH_DISMEMBER_RLEG;
					limb_roll_base = 0;
					limb_pitch_base = 0;
				}
				break;
			case HL_LEG_LT:
				if (dismember_level)
				{
					do_dismemberment = qtrue;
					limb_bone = "ltibia";
					rotate_bone = "ltalus";
					G_GetRootSurfNameWithVariant(self, "l_leg", limb_name, sizeof limb_name);
					G_GetRootSurfNameWithVariant(self, "hips", stub_name, sizeof stub_name);
					Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_hips", limb_name);
					Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_l_leg", stub_name);
					limb_tag_name = "*l_leg_cap_hips";
					stub_tag_name = "*hips_cap_l_leg";
					anim = BOTH_DISMEMBER_LLEG;
					limb_roll_base = 0;
					limb_pitch_base = 0;
				}
				break;
			case HL_WAIST:
				if (dismember_level > 1 &&
					(!self->s.number || !self->message))
				{
					do_dismemberment = qtrue;
					limb_bone = "pelvis";
					rotate_bone = "thoracic";
					Q_strncpyz(limb_name, "torso", sizeof limb_name);
					Q_strncpyz(limb_cap_name, "torso_cap_hips", sizeof limb_cap_name);
					Q_strncpyz(stub_cap_name, "hips_cap_torso", sizeof stub_cap_name);
					limb_tag_name = "*torso_cap_hips";
					stub_tag_name = "*hips_cap_torso";
					anim = BOTH_DISMEMBER_TORSO1;
					limb_roll_base = 0;
					limb_pitch_base = 0;
				}
				break;
			case HL_CHEST_RT:
			case HL_ARM_RT:
			case HL_BACK_RT:
				if (dismember_level)
				{
					do_dismemberment = qtrue;
					limb_bone = "rhumerus";
					rotate_bone = "rradius";
					G_GetRootSurfNameWithVariant(self, "r_arm", limb_name, sizeof limb_name);
					G_GetRootSurfNameWithVariant(self, "torso", stub_name, sizeof stub_name);
					Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_torso", limb_name);
					Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_r_arm", stub_name);
					limb_tag_name = "*r_arm_cap_torso";
					stub_tag_name = "*torso_cap_r_arm";
					anim = BOTH_DISMEMBER_RARM;
					limb_roll_base = 0;
					limb_pitch_base = 0;
				}
				break;
			case HL_CHEST_LT:
			case HL_ARM_LT:
			case HL_BACK_LT:
				if (dismember_level &&
					(!self->s.number || !self->message))
				{
					//either the player or not carrying a key on my arm
					do_dismemberment = qtrue;
					limb_bone = "lhumerus";
					rotate_bone = "lradius";
					G_GetRootSurfNameWithVariant(self, "l_arm", limb_name, sizeof limb_name);
					G_GetRootSurfNameWithVariant(self, "torso", stub_name, sizeof stub_name);
					Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_torso", limb_name);
					Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_l_arm", stub_name);
					limb_tag_name = "*l_arm_cap_torso";
					stub_tag_name = "*torso_cap_l_arm";
					anim = BOTH_DISMEMBER_LARM;
					limb_roll_base = 0;
					limb_pitch_base = 0;
				}
				break;
			case HL_HAND_RT:
				if (dismember_level > 2)
				{
					do_dismemberment = qtrue;
					limb_bone = "rradiusX";
					rotate_bone = "rhand";
					G_GetRootSurfNameWithVariant(self, "r_hand", limb_name, sizeof limb_name);
					G_GetRootSurfNameWithVariant(self, "r_arm", stub_name, sizeof stub_name);
					Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_r_arm", limb_name);
					Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_r_hand", stub_name);
					limb_tag_name = "*r_hand_cap_r_arm";
					stub_tag_name = "*r_arm_cap_r_hand";
					anim = BOTH_DISMEMBER_RARM;
					limb_roll_base = 0;
					limb_pitch_base = 0;
				}
				break;
			case HL_HAND_LT:
				if (dismember_level)
				{
					do_dismemberment = qtrue;
					limb_bone = "lradiusX";
					rotate_bone = "lhand";
					G_GetRootSurfNameWithVariant(self, "l_hand", limb_name, sizeof limb_name);
					G_GetRootSurfNameWithVariant(self, "l_arm", stub_name, sizeof stub_name);
					Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_l_arm", limb_name);
					Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_l_hand", stub_name);
					limb_tag_name = "*l_hand_cap_l_arm";
					stub_tag_name = "*l_arm_cap_l_hand";
					anim = BOTH_DISMEMBER_LARM;
					limb_roll_base = 0;
					limb_pitch_base = 0;
				}
				break;
			case HL_HEAD:
				if (dismember_level)
				{
					do_dismemberment = qtrue;
					limb_bone = "cervical";
					rotate_bone = "cranium";
					Q_strncpyz(limb_name, "head", sizeof limb_name);
					Q_strncpyz(limb_cap_name, "head_cap_torso", sizeof limb_cap_name);
					Q_strncpyz(stub_cap_name, "torso_cap_head", sizeof stub_cap_name);
					limb_tag_name = "*head_cap_torso";
					stub_tag_name = "*torso_cap_head";
					anim = BOTH_DISMEMBER_HEAD1;
					limb_roll_base = -1;
					limb_pitch_base = -1;
				}
				break;
			case HL_FOOT_RT:
			case HL_FOOT_LT:
			case HL_CHEST:
			case HL_BACK:
			default:
				break;
			}
			if (do_dismemberment)
			{
				return G_SaberSliceOrDismember(self, point, limb_bone, rotate_bone, limb_name, limb_cap_name, stub_cap_name,
					limb_tag_name,
					stub_tag_name, anim, limb_roll_base, limb_pitch_base, hit_loc);
			}
		}
	}
	return qfalse;
}

qboolean G_DoDismembermentcin(gentity_t* self, vec3_t point, const int mod, const int hit_loc,
	const qboolean force = qfalse)
{
	if (mod == MOD_SABER) //only lightsaber
	{
		if (g_standard_humanoid(self)
			&& force)
		{
			const char* limb_bone = nullptr, * rotate_bone = nullptr, * limb_tag_name = nullptr, * stub_tag_name = nullptr;
			int anim = -1;
			float limb_roll_base = 0, limb_pitch_base = 0;
			qboolean do_dismemberment = qfalse;
			char limb_name[MAX_QPATH] = {};
			char stub_name[MAX_QPATH] = {};
			char limb_cap_name[MAX_QPATH] = {};
			char stub_cap_name[MAX_QPATH] = {};

			switch (hit_loc)
			{
			case HL_LEG_RT:
				do_dismemberment = qtrue;
				limb_bone = "rtibia";
				rotate_bone = "rtalus";
				G_GetRootSurfNameWithVariant(self, "r_leg", limb_name, sizeof limb_name);
				G_GetRootSurfNameWithVariant(self, "hips", stub_name, sizeof stub_name);
				Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_hips", limb_name);
				Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_r_leg", stub_name);
				limb_tag_name = "*r_leg_cap_hips";
				stub_tag_name = "*hips_cap_r_leg";
				anim = BOTH_DISMEMBER_RLEG;
				limb_roll_base = 0;
				limb_pitch_base = 0;
				break;
			case HL_LEG_LT:
				do_dismemberment = qtrue;
				limb_bone = "ltibia";
				rotate_bone = "ltalus";
				G_GetRootSurfNameWithVariant(self, "l_leg", limb_name, sizeof limb_name);
				G_GetRootSurfNameWithVariant(self, "hips", stub_name, sizeof stub_name);
				Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_hips", limb_name);
				Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_l_leg", stub_name);
				limb_tag_name = "*l_leg_cap_hips";
				stub_tag_name = "*hips_cap_l_leg";
				anim = BOTH_DISMEMBER_LLEG;
				limb_roll_base = 0;
				limb_pitch_base = 0;
				break;
			case HL_WAIST:
				do_dismemberment = qtrue;
				limb_bone = "pelvis";
				rotate_bone = "thoracic";
				Q_strncpyz(limb_name, "torso", sizeof limb_name);
				Q_strncpyz(limb_cap_name, "torso_cap_hips", sizeof limb_cap_name);
				Q_strncpyz(stub_cap_name, "hips_cap_torso", sizeof stub_cap_name);
				limb_tag_name = "*torso_cap_hips";
				stub_tag_name = "*hips_cap_torso";
				anim = BOTH_DISMEMBER_TORSO1;
				limb_roll_base = 0;
				limb_pitch_base = 0;
				break;
			case HL_CHEST_RT:
			case HL_ARM_RT:
			case HL_BACK_RT:
				do_dismemberment = qtrue;
				limb_bone = "rhumerus";
				rotate_bone = "rradius";
				G_GetRootSurfNameWithVariant(self, "r_arm", limb_name, sizeof limb_name);
				G_GetRootSurfNameWithVariant(self, "torso", stub_name, sizeof stub_name);
				Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_torso", limb_name);
				Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_r_arm", stub_name);
				limb_tag_name = "*r_arm_cap_torso";
				stub_tag_name = "*torso_cap_r_arm";
				anim = BOTH_DISMEMBER_RARM;
				limb_roll_base = 0;
				limb_pitch_base = 0;
				break;
			case HL_CHEST_LT:
			case HL_ARM_LT:
			case HL_BACK_LT:
				do_dismemberment = qtrue;
				limb_bone = "lhumerus";
				rotate_bone = "lradius";
				G_GetRootSurfNameWithVariant(self, "l_arm", limb_name, sizeof limb_name);
				G_GetRootSurfNameWithVariant(self, "torso", stub_name, sizeof stub_name);
				Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_torso", limb_name);
				Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_l_arm", stub_name);
				limb_tag_name = "*l_arm_cap_torso";
				stub_tag_name = "*torso_cap_l_arm";
				anim = BOTH_DISMEMBER_LARM;
				limb_roll_base = 0;
				limb_pitch_base = 0;
				break;
			case HL_HAND_RT:
				do_dismemberment = qtrue;
				limb_bone = "rradiusX";
				rotate_bone = "rhand";
				G_GetRootSurfNameWithVariant(self, "r_hand", limb_name, sizeof limb_name);
				G_GetRootSurfNameWithVariant(self, "r_arm", stub_name, sizeof stub_name);
				Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_r_arm", limb_name);
				Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_r_hand", stub_name);
				limb_tag_name = "*r_hand_cap_r_arm";
				stub_tag_name = "*r_arm_cap_r_hand";
				anim = BOTH_DISMEMBER_RARM;
				limb_roll_base = 0;
				limb_pitch_base = 0;
				break;
			case HL_HAND_LT:
				do_dismemberment = qtrue;
				limb_bone = "lradiusX";
				rotate_bone = "lhand";
				G_GetRootSurfNameWithVariant(self, "l_hand", limb_name, sizeof limb_name);
				G_GetRootSurfNameWithVariant(self, "l_arm", stub_name, sizeof stub_name);
				Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_l_arm", limb_name);
				Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_l_hand", stub_name);
				limb_tag_name = "*l_hand_cap_l_arm";
				stub_tag_name = "*l_arm_cap_l_hand";
				anim = BOTH_DISMEMBER_LARM;
				limb_roll_base = 0;
				limb_pitch_base = 0;
				break;
			case HL_HEAD:
				do_dismemberment = qtrue;
				limb_bone = "cervical";
				rotate_bone = "cranium";
				Q_strncpyz(limb_name, "head", sizeof limb_name);
				Q_strncpyz(limb_cap_name, "head_cap_torso", sizeof limb_cap_name);
				Q_strncpyz(stub_cap_name, "torso_cap_head", sizeof stub_cap_name);
				limb_tag_name = "*head_cap_torso";
				stub_tag_name = "*torso_cap_head";
				anim = BOTH_DISMEMBER_HEAD1;
				limb_roll_base = -1;
				limb_pitch_base = -1;
				break;
			case HL_FOOT_RT:
			case HL_FOOT_LT:
			case HL_CHEST:
			case HL_BACK:
			default:
				break;
			}
			if (do_dismemberment)
			{
				return G_SaberSliceOrDismember(self, point, limb_bone, rotate_bone, limb_name, limb_cap_name, stub_cap_name,
					limb_tag_name,
					stub_tag_name, anim, limb_roll_base, limb_pitch_base, hit_loc);
			}
		}
	}
	return qfalse;
}
#else
	return trap->G2API_AddBolt(((gentity_t*)ghl)->ghoul2, 0, name) >= 0;
}

int G_PickPainAnim(const gentity_t* self, vec3_t point, int hit_loc)
{
	if (hit_loc == HL_NONE)
	{
		hit_loc = G_GetHitLocation(self, point);
	}
	switch (hit_loc)
	{
	case HL_FOOT_RT:
		return BOTH_PAIN12;
	case HL_FOOT_LT:
		return -1;
	case HL_LEG_RT:
	{
		if (!Q_irand(0, 1))
		{
			return BOTH_PAIN11;
		}
		return BOTH_PAIN13;
	}
	case HL_LEG_LT:
		return BOTH_PAIN14;
	case HL_BACK_RT:
		return BOTH_PAIN7;
	case HL_BACK_LT:
		return Q_irand(BOTH_PAIN15, BOTH_PAIN16);
	case HL_BACK:
	{
		if (!Q_irand(0, 1))
		{
			return BOTH_PAIN1;
		}
		return BOTH_PAIN5;
	}
	case HL_CHEST_RT:
		return BOTH_PAIN3;
	case HL_CHEST_LT:
		return BOTH_PAIN2;
	case HL_WAIST:
	case HL_CHEST:
	{
		if (!Q_irand(0, 3))
		{
			return BOTH_PAIN6;
		}
		if (!Q_irand(0, 2))
		{
			return BOTH_PAIN8;
		}
		if (!Q_irand(0, 1))
		{
			return BOTH_PAIN17;
		}
		return BOTH_PAIN18;
	}
	case HL_ARM_RT:
	case HL_HAND_RT:
		return BOTH_PAIN9;
	case HL_ARM_LT:
	case HL_HAND_LT:
		return BOTH_PAIN10;
	case HL_HEAD:
		return BOTH_PAIN4;
	default:
		return -1;
	}
}
qboolean g_radius_damage(vec3_t origin, gentity_t* attacker, const float damage, float radius, const gentity_t* ignore, gentity_t* missile, const int mod);

void ExplodeDeath(gentity_t* self)
{
	vec3_t forward = { 0 };

	self->takedamage = qfalse; //stop chain reaction runaway loops

	self->s.loopSound = 0;
	self->s.loopIsSoundset = qfalse;

	VectorCopy(self->r.currentOrigin, self->s.pos.trBase);

	AngleVectors(self->s.angles, forward, NULL, NULL);

	if (self->splashDamage > 0 && self->splashRadius > 0)
	{
		gentity_t* attacker = self;
		if (self->parent)
		{
			attacker = self->parent;
		}
		g_radius_damage(self->r.currentOrigin, attacker, self->splashDamage, self->splashRadius, attacker, NULL,
			MOD_UNKNOWN);
	}

	ObjectDie(self, self);
}

void ExplodeDeath_Wait(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int meansOfDeath)
{
	self->die = NULL;
	self->takedamage = qfalse;
	self->nextthink = level.time + Q_irand(100, 500);
	self->think = ExplodeDeath;
}

void GoExplodeDeath(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	G_ActivateBehavior(self, BSET_USE);

	self->targetname = NULL; //Make sure this entity cannot be told to explode again (recursive death fix)

	ExplodeDeath(self);
}

/*
============
ScorePlum
============
*/
static void ScorePlum(const gentity_t* ent, vec3_t origin, const int score)
{
	gentity_t* plum = G_TempEntity(origin, EV_SCOREPLUM);
	// only send this temp entity to a single client
	plum->r.svFlags |= SVF_SINGLECLIENT;
	plum->r.singleClient = ent->s.number;
	//
	plum->s.otherEntityNum = ent->s.number;
	plum->s.time = score;
}

/*
============
AddScore

Adds score to both the client and his team.
Prevents score from dropping below 0.
============
*/
extern qboolean g_dontPenalizeTeam; // g_cmds.c

extern qboolean G_IsAmbientNPC(const gentity_t* ent); // NPC_spawn.c

void AddScore(const gentity_t* ent, const int score)
{
	// ----------------------------------------------------------------------
	// Safety: validate entity and client
	// ----------------------------------------------------------------------
	if (ent == NULL || ent->client == NULL)
	{
		Com_Printf("AddScore ERROR: ent or ent->client is NULL\n");
		return;
	}

	// ----------------------------------------------------------------------
	// No scoring during warmup
	// ----------------------------------------------------------------------
	if (level.warmupTime)
	{
		return;
	}

	// ----------------------------------------------------------------------
	// Apply score change, but clamp to minimum 0
	// ----------------------------------------------------------------------
	const int newScore = ent->client->ps.persistant[PERS_SCORE] + score;

	if (newScore < 0)
	{
		// Prevent negative score
		ent->client->ps.persistant[PERS_SCORE] = 0;
	}
	else
	{
		ent->client->ps.persistant[PERS_SCORE] = newScore;
	}

	// ----------------------------------------------------------------------
	// Team score update (only in team games)
	// ----------------------------------------------------------------------
	if (level.gametype == GT_TEAM && g_dontPenalizeTeam == qfalse)
	{
		const int team = ent->client->ps.persistant[PERS_TEAM];
		level.teamScores[team] += score;

		// Optional: clamp team score too (if desired)
		if (level.teamScores[team] < 0)
		{
			level.teamScores[team] = 0;
		}
	}

	// ----------------------------------------------------------------------
	// Recalculate ranks
	// ----------------------------------------------------------------------
	CalculateRanks();
}

/*
=================
TossClientItems

rww - Toss the weapon away from the player in the specified direction
=================
*/
void TossClientWeapon(gentity_t* self, vec3_t direction, const float speed)
{
	vec3_t vel = { 0 };
	const int weapon = self->s.weapon;

	if (level.gametype == GT_SIEGE)
	{
		//no dropping weaps
		return;
	}

	if (weapon <= WP_BRYAR_PISTOL)
	{
		//can't have this
		return;
	}

	if (weapon == WP_EMPLACED_GUN ||
		weapon == WP_TURRET)
	{
		return;
	}

	// find the item type for this weapon
	gitem_t* item = BG_FindItemForWeapon(weapon);

	const int ammo_sub = self->client->ps.ammo[weaponData[weapon].ammoIndex] - bg_itemlist[
		BG_GetItemIndexByTag(weapon, IT_WEAPON)].quantity;

	if (ammo_sub < 0)
	{
		int ammo_quan = item->quantity;
		ammo_quan -= -ammo_sub;

		if (ammo_quan <= 0)
		{
			//no ammo
			return;
		}
	}

	vel[0] = direction[0] * speed;
	vel[1] = direction[1] * speed;
	vel[2] = direction[2] * speed;

	gentity_t* launched = LaunchItem(item, self->client->ps.origin, vel);

	launched->s.generic1 = self->s.number;
	launched->s.powerups = level.time + 1500;
	launched->s.weaponVariant = BG_GetWeaponVariant(self->client->ps.weaponVariant, weapon) ? self->client->ps.weaponVariant : 0; // the shop (2026-10-31)

	launched->count = bg_itemlist[BG_GetItemIndexByTag(weapon, IT_WEAPON)].quantity;

	self->client->ps.ammo[weaponData[weapon].ammoIndex] -= bg_itemlist[BG_GetItemIndexByTag(weapon, IT_WEAPON)].
		quantity;

	if (self->client->ps.ammo[weaponData[weapon].ammoIndex] < 0)
	{
		launched->count -= -self->client->ps.ammo[weaponData[weapon].ammoIndex];
		self->client->ps.ammo[weaponData[weapon].ammoIndex] = 0;
	}

	if (self->client->ps.ammo[weaponData[weapon].ammoIndex] < 1 && weapon != WP_DET_PACK ||
		weapon != WP_THERMAL && weapon != WP_DET_PACK && weapon != WP_TRIP_MINE)
	{
		int i = 0;
		int weap = -1;

		BG_TakeWeapon(self->client->ps.stats, weapon);

		while (i < WP_NUM_WEAPONS)
		{
			if (BG_HasWeapon(self->client->ps.stats, i) && i != WP_NONE)
			{
				//this one's good
				weap = i;
				break;
			}
			i++;
		}

		if (weap != -1)
		{
			self->s.weapon = weap;
			self->client->ps.weapon = weap;
		}
		else
		{
			self->s.weapon = 0;
			self->client->ps.weapon = 0;
		}

		G_AddEvent(self, EV_NOAMMO, weapon);
	}
}

extern gitem_t* BG_FindItemForAmmo(const ammo_t ammo);
extern gentity_t* WP_DropThermal(gentity_t* ent);

// (2026-12-22, as SP player_die) a shadowtrooper - an NPC, or a bot of that class - drops a force crystal: the one who
// touches it has his Force full again (g_items.c Pickup_Ammo)
static void G_DropForceCrystal(gentity_t* self)
{
	qboolean shadow = qfalse;
	if (self->s.eType == ET_NPC)
	{
		shadow = self->client->NPC_class == CLASS_SHADOWTROOPER && self->NPC_type
			&& !Q_stricmpn("shadowtrooper", self->NPC_type, 13) ? qtrue : qfalse;
	}
	else if (self->r.svFlags & SVF_BOT)
	{
		shadow = self->client->pers.botclass == BCLASS_SHADOWTROOPER ? qtrue : qfalse;
	}
	gitem_t* item = shadow ? BG_FindItemForAmmo(AMMO_FORCE) : NULL;
	if (!item)
	{
		return;
	}
	gentity_t* crystal = Drop_Item(self, item, 0);
	if (crystal)
	{
		crystal->s.angles[PITCH] = crystal->s.angles[ROLL] = 0.0f; // (it stands: LaunchItem lays a gun on its side)
	}
}

// A gun head or body shot, set by G_Damage for player_die. The MOD stays the real weapon.
enum
{
	GUN_SHOT_NONE,
	GUN_SHOT_BODY,
	GUN_SHOT_HEAD,
	GUN_SHOT_ARMS // a pistol: an arm or a hand at the most, no head or body gibs (DH 2026-10-31)
};
static int s_die_gun_shot = GUN_SHOT_NONE;
static qboolean s_gun_dismember = qfalse; // G_CheckForDismemberment is cutting for a gun
#endif

// a pistol hit (G_IsPistolWeapon): G_DoGunDismemberment takes an arm or a hand, nothing else (DH 2026-10-31)
static qboolean s_gun_arms_only = qfalse; // ... for a pistol: an arm or a hand, nothing else (DH 2026-10-31)

#ifdef SP_GAME
// The gun MODs that also cut a body that is already dead (player_die). The repeater, disruptor (not the charged
// sniper shot, that one disintegrates) and concussion families carry 17 of the SJE weapon variants (2026-11-09).
static qboolean G_IsCorpseGunMOD(const int mod)
{
	switch (mod)
	{
	case MOD_BLASTER:
	case MOD_BLASTER_ALT:
	case MOD_BOWCASTER:
	case MOD_BOWCASTER_ALT:
	case MOD_FLECHETTE:
	case MOD_REPEATER:
	case MOD_REPEATER_ALT:
	case MOD_DISRUPTOR:
	case MOD_CONC:
	case MOD_CONC_ALT:
		return qtrue;
	default:
		return qfalse;
	}
}

static qboolean G_DoGunDismemberment(gentity_t* self, vec3_t point, const int mod, const int hit_loc, const qboolean gun_shot)
{
	if (gun_shot || G_IsCorpseGunMOD(mod))
	{
		if (g_gundismemberment->integer > 0 && g_standard_humanoid(self) && !NPC_IsNotDismemberable(self)
			&& g_dismemberProbabilities->value > 0.0f)
		{
			const char* limb_bone = nullptr, * rotate_bone = nullptr, * limb_tag_name = nullptr, * stub_tag_name = nullptr;
			int anim = -1;
			float limb_roll_base = 0, limb_pitch_base = 0;
			qboolean do_dismemberment = qfalse;
			char limb_name[MAX_QPATH] = {};
			char stub_name[MAX_QPATH] = {};
			char limb_cap_name[MAX_QPATH] = {};
			char stub_cap_name[MAX_QPATH] = {};

			switch (hit_loc)
			{
			case HL_LEG_RT:
				do_dismemberment = qtrue;
				limb_bone = "rtibia";
				rotate_bone = "rtalus";
				G_GetRootSurfNameWithVariant(self, "r_leg", limb_name, sizeof limb_name);
				G_GetRootSurfNameWithVariant(self, "hips", stub_name, sizeof stub_name);
				Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_hips", limb_name);
				Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_r_leg", stub_name);
				limb_tag_name = "*r_leg_cap_hips";
				stub_tag_name = "*hips_cap_r_leg";
				anim = BOTH_DISMEMBER_RLEG;
				limb_roll_base = 0;
				limb_pitch_base = 0;
				break;
			case HL_LEG_LT:
				do_dismemberment = qtrue;
				limb_bone = "ltibia";
				rotate_bone = "ltalus";
				G_GetRootSurfNameWithVariant(self, "l_leg", limb_name, sizeof limb_name);
				G_GetRootSurfNameWithVariant(self, "hips", stub_name, sizeof stub_name);
				Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_hips", limb_name);
				Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_l_leg", stub_name);
				limb_tag_name = "*l_leg_cap_hips";
				stub_tag_name = "*hips_cap_l_leg";
				anim = BOTH_DISMEMBER_LLEG;
				limb_roll_base = 0;
				limb_pitch_base = 0;
				break;
			case HL_WAIST:
				do_dismemberment = qtrue;
				limb_bone = "pelvis";
				rotate_bone = "thoracic";
				Q_strncpyz(limb_name, "torso", sizeof limb_name);
				Q_strncpyz(limb_cap_name, "torso_cap_hips", sizeof limb_cap_name);
				Q_strncpyz(stub_cap_name, "hips_cap_torso", sizeof stub_cap_name);
				limb_tag_name = "*torso_cap_hips";
				stub_tag_name = "*hips_cap_torso";
				anim = BOTH_DISMEMBER_TORSO1;
				limb_roll_base = 0;
				limb_pitch_base = 0;
				break;
				// a gun hit on the chest or back takes nothing, only arm and hand hits take arms
			case HL_ARM_RT:
				do_dismemberment = qtrue;
				limb_bone = "rhumerus";
				rotate_bone = "rradius";
				G_GetRootSurfNameWithVariant(self, "r_arm", limb_name, sizeof limb_name);
				G_GetRootSurfNameWithVariant(self, "torso", stub_name, sizeof stub_name);
				Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_torso", limb_name);
				Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_r_arm", stub_name);
				limb_tag_name = "*r_arm_cap_torso";
				stub_tag_name = "*torso_cap_r_arm";
				anim = BOTH_DISMEMBER_RARM;
				limb_roll_base = 0;
				limb_pitch_base = 0;
				break;
			case HL_ARM_LT:
				do_dismemberment = qtrue;
				limb_bone = "lhumerus";
				rotate_bone = "lradius";
				G_GetRootSurfNameWithVariant(self, "l_arm", limb_name, sizeof limb_name);
				G_GetRootSurfNameWithVariant(self, "torso", stub_name, sizeof stub_name);
				Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_torso", limb_name);
				Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_l_arm", stub_name);
				limb_tag_name = "*l_arm_cap_torso";
				stub_tag_name = "*torso_cap_l_arm";
				anim = BOTH_DISMEMBER_LARM;
				limb_roll_base = 0;
				limb_pitch_base = 0;
				break;
			case HL_HAND_RT:
				do_dismemberment = qtrue;
				limb_bone = "rradiusX";
				rotate_bone = "rhand";
				G_GetRootSurfNameWithVariant(self, "r_hand", limb_name, sizeof limb_name);
				G_GetRootSurfNameWithVariant(self, "r_arm", stub_name, sizeof stub_name);
				Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_r_arm", limb_name);
				Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_r_hand", stub_name);
				limb_tag_name = "*r_hand_cap_r_arm";
				stub_tag_name = "*r_arm_cap_r_hand";
				anim = BOTH_DISMEMBER_RARM;
				limb_roll_base = 0;
				limb_pitch_base = 0;
				break;
			case HL_HAND_LT:
				do_dismemberment = qtrue;
				limb_bone = "lradiusX";
				rotate_bone = "lhand";
				G_GetRootSurfNameWithVariant(self, "l_hand", limb_name, sizeof limb_name);
				G_GetRootSurfNameWithVariant(self, "l_arm", stub_name, sizeof stub_name);
				Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_l_arm", limb_name);
				Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_l_hand", stub_name);
				limb_tag_name = "*l_hand_cap_l_arm";
				stub_tag_name = "*l_arm_cap_l_hand";
				anim = BOTH_DISMEMBER_LARM;
				limb_roll_base = 0;
				limb_pitch_base = 0;
				break;
			case HL_HEAD:
				do_dismemberment = qtrue;
				limb_bone = "cervical";
				rotate_bone = "cranium";
				Q_strncpyz(limb_name, "head", sizeof limb_name);
				Q_strncpyz(limb_cap_name, "head_cap_torso", sizeof limb_cap_name);
				Q_strncpyz(stub_cap_name, "torso_cap_head", sizeof stub_cap_name);
				limb_tag_name = "*head_cap_torso";
				stub_tag_name = "*torso_cap_head";
				anim = BOTH_DISMEMBER_HEAD1;
				limb_roll_base = -1;
				limb_pitch_base = -1;
				break;
			case HL_FOOT_RT:
			case HL_FOOT_LT:
			case HL_CHEST:
			case HL_BACK:
			default:
				break;
			}
			if (s_gun_arms_only && hit_loc != HL_ARM_RT && hit_loc != HL_ARM_LT && hit_loc != HL_HAND_RT
				&& hit_loc != HL_HAND_LT)
			{
				do_dismemberment = qfalse; // a pistol takes an arm or a hand at the most
			}			if (do_dismemberment)
			{
				return G_Dismember(self, point, limb_bone, rotate_bone, limb_name, limb_cap_name, stub_cap_name,
					limb_tag_name,
					stub_tag_name, anim, limb_roll_base, limb_pitch_base, hit_loc);
			}
		}
	}
	return qfalse;
}

static qboolean G_DoExplosiveDismemberment(gentity_t* self, vec3_t point, const int mod, const int hit_loc)
{
	if (mod == MOD_ROCKET
		|| mod == MOD_ROCKET_ALT
		|| mod == MOD_THERMAL
		|| mod == MOD_THERMAL_ALT
		|| mod == MOD_DETPACK
		|| mod == MOD_LASERTRIP)
	{
		if (g_standard_humanoid(self) && !NPC_IsNotDismemberable(self)
			&& g_dismemberProbabilities->value > 0.0f)
		{
			const char* limb_bone = nullptr, * rotate_bone = nullptr, * limb_tag_name = nullptr, * stub_tag_name = nullptr;
			int anim = -1;
			float limb_roll_base = 0, limb_pitch_base = 0;
			qboolean do_dismemberment = qfalse;
			char limb_name[MAX_QPATH] = {};
			char stub_name[MAX_QPATH] = {};
			char limb_cap_name[MAX_QPATH] = {};
			char stub_cap_name[MAX_QPATH] = {};

			switch (hit_loc)
			{
			case HL_LEG_RT:
				do_dismemberment = qtrue;
				limb_bone = "rtibia";
				rotate_bone = "rtalus";
				G_GetRootSurfNameWithVariant(self, "r_leg", limb_name, sizeof limb_name);
				G_GetRootSurfNameWithVariant(self, "hips", stub_name, sizeof stub_name);
				Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_hips", limb_name);
				Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_r_leg", stub_name);
				limb_tag_name = "*r_leg_cap_hips";
				stub_tag_name = "*hips_cap_r_leg";
				anim = BOTH_DISMEMBER_RLEG;
				limb_roll_base = 0;
				limb_pitch_base = 0;
				break;
			case HL_LEG_LT:
				do_dismemberment = qtrue;
				limb_bone = "ltibia";
				rotate_bone = "ltalus";
				G_GetRootSurfNameWithVariant(self, "l_leg", limb_name, sizeof limb_name);
				G_GetRootSurfNameWithVariant(self, "hips", stub_name, sizeof stub_name);
				Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_hips", limb_name);
				Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_l_leg", stub_name);
				limb_tag_name = "*l_leg_cap_hips";
				stub_tag_name = "*hips_cap_l_leg";
				anim = BOTH_DISMEMBER_LLEG;
				limb_roll_base = 0;
				limb_pitch_base = 0;
				break;
			case HL_WAIST:
				do_dismemberment = qtrue;
				limb_bone = "pelvis";
				rotate_bone = "thoracic";
				Q_strncpyz(limb_name, "torso", sizeof limb_name);
				Q_strncpyz(limb_cap_name, "torso_cap_hips", sizeof limb_cap_name);
				Q_strncpyz(stub_cap_name, "hips_cap_torso", sizeof stub_cap_name);
				limb_tag_name = "*torso_cap_hips";
				stub_tag_name = "*hips_cap_torso";
				anim = BOTH_DISMEMBER_TORSO1;
				limb_roll_base = 0;
				limb_pitch_base = 0;
				break;
			case HL_CHEST_RT:
			case HL_ARM_RT:
			case HL_BACK_RT:
				do_dismemberment = qtrue;
				limb_bone = "rhumerus";
				rotate_bone = "rradius";
				G_GetRootSurfNameWithVariant(self, "r_arm", limb_name, sizeof limb_name);
				G_GetRootSurfNameWithVariant(self, "torso", stub_name, sizeof stub_name);
				Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_torso", limb_name);
				Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_r_arm", stub_name);
				limb_tag_name = "*r_arm_cap_torso";
				stub_tag_name = "*torso_cap_r_arm";
				anim = BOTH_DISMEMBER_RARM;
				limb_roll_base = 0;
				limb_pitch_base = 0;
				break;
			case HL_CHEST_LT:
			case HL_ARM_LT:
			case HL_BACK_LT:
				do_dismemberment = qtrue;
				limb_bone = "lhumerus";
				rotate_bone = "lradius";
				G_GetRootSurfNameWithVariant(self, "l_arm", limb_name, sizeof limb_name);
				G_GetRootSurfNameWithVariant(self, "torso", stub_name, sizeof stub_name);
				Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_torso", limb_name);
				Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_l_arm", stub_name);
				limb_tag_name = "*l_arm_cap_torso";
				stub_tag_name = "*torso_cap_l_arm";
				anim = BOTH_DISMEMBER_LARM;
				limb_roll_base = 0;
				limb_pitch_base = 0;
				break;
			case HL_HAND_RT:
				do_dismemberment = qtrue;
				limb_bone = "rradiusX";
				rotate_bone = "rhand";
				G_GetRootSurfNameWithVariant(self, "r_hand", limb_name, sizeof limb_name);
				G_GetRootSurfNameWithVariant(self, "r_arm", stub_name, sizeof stub_name);
				Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_r_arm", limb_name);
				Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_r_hand", stub_name);
				limb_tag_name = "*r_hand_cap_r_arm";
				stub_tag_name = "*r_arm_cap_r_hand";
				anim = BOTH_DISMEMBER_RARM;
				limb_roll_base = 0;
				limb_pitch_base = 0;
				break;
			case HL_HAND_LT:
				do_dismemberment = qtrue;
				limb_bone = "lradiusX";
				rotate_bone = "lhand";
				G_GetRootSurfNameWithVariant(self, "l_hand", limb_name, sizeof limb_name);
				G_GetRootSurfNameWithVariant(self, "l_arm", stub_name, sizeof stub_name);
				Com_sprintf(limb_cap_name, sizeof limb_cap_name, "%s_cap_l_arm", limb_name);
				Com_sprintf(stub_cap_name, sizeof stub_cap_name, "%s_cap_l_hand", stub_name);
				limb_tag_name = "*l_hand_cap_l_arm";
				stub_tag_name = "*l_arm_cap_l_hand";
				anim = BOTH_DISMEMBER_LARM;
				limb_roll_base = 0;
				limb_pitch_base = 0;
				break;
			case HL_HEAD:
				do_dismemberment = qtrue;
				limb_bone = "cervical";
				rotate_bone = "cranium";
				Q_strncpyz(limb_name, "head", sizeof limb_name);
				Q_strncpyz(limb_cap_name, "head_cap_torso", sizeof limb_cap_name);
				Q_strncpyz(stub_cap_name, "torso_cap_head", sizeof stub_cap_name);
				limb_tag_name = "*head_cap_torso";
				stub_tag_name = "*torso_cap_head";
				anim = BOTH_DISMEMBER_HEAD1;
				limb_roll_base = -1;
				limb_pitch_base = -1;
				break;
			case HL_FOOT_RT:
			case HL_FOOT_LT:
			case HL_CHEST:
			case HL_BACK:
			default:
				break;
			}
			if (do_dismemberment)
			{
				return G_Dismember(self, point, limb_bone, rotate_bone, limb_name, limb_cap_name, stub_cap_name,
					limb_tag_name,
					stub_tag_name, anim, limb_roll_base, limb_pitch_base, hit_loc);
			}
		}
#else
static void BodyRid(gentity_t* ent)
{
	trap->UnlinkEntity((sharedEntity_t*)ent);
	ent->physicsObject = qfalse;
}

/*
==================
body_die
==================
*/
void body_die(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, const int means_of_death)
{
	// NOTENOTE No gibbing right now, this is star wars.
	qboolean do_disint = qfalse;

	if (self->s.eType == ET_NPC)
	{
		//well, just rem it then, so long as it's done with its death anim and it's not a standard weapon.
		if (self->client && self->client->ps.torsoTimer <= 0 &&
			(means_of_death == MOD_UNKNOWN ||
				means_of_death == MOD_WATER ||
				means_of_death == MOD_SLIME ||
				means_of_death == MOD_LAVA ||
				means_of_death == MOD_BURNING ||
				means_of_death == MOD_GAS ||
				means_of_death == MOD_CRUSH ||
				means_of_death == MOD_TELEFRAG ||
				means_of_death == MOD_FALLING ||
				means_of_death == MOD_SUICIDE ||
				means_of_death == MOD_TARGET_LASER ||
				means_of_death == MOD_TRIGGER_HURT))
		{
			self->think = G_FreeEntity;
			self->nextthink = level.time;
		}
		return;
	}

	if (self->health < GIB_HEALTH + 1)
	{
		self->health = GIB_HEALTH + 1;

		if (self->client && level.time - self->client->respawnTime < 2000)
		{
			do_disint = qfalse;
		}
		else
		{
			do_disint = qtrue;
		}
	}

	if (self->client && self->client->ps.eFlags & EF_DISINTEGRATION)
	{
		return;
	}
	if (self->s.eFlags & EF_DISINTEGRATION)
	{
		return;
	}

	if (do_disint)
	{
		if (self->client)
		{
			self->client->ps.eFlags |= EF_DISINTEGRATION;
			VectorCopy(self->client->ps.origin, self->client->ps.lastHitLoc);
		}
		else
		{
			self->s.eFlags |= EF_DISINTEGRATION;
			VectorCopy(self->r.currentOrigin, self->s.origin2);

			//since it's the corpse entity, tell it to "remove" itself
			self->think = BodyRid;
			self->nextthink = level.time + 1000;
		}
	}
}

// these are just for logging, the client prints its own messages
char* modNames[MOD_MAX] = {
	"MOD_UNKNOWN",
	"MOD_STUN_BATON",
	"MOD_MELEE",
	"MOD_SABER",
	"MOD_BRYAR_PISTOL",
	"MOD_BRYAR_PISTOL_ALT",
	"MOD_BLASTER",
	"MOD_TURBLAST",
	"MOD_DISRUPTOR",
	"MOD_DISRUPTOR_SPLASH",
	"MOD_DISRUPTOR_SNIPER",
	"MOD_BOWCASTER",
	"MOD_REPEATER",
	"MOD_REPEATER_ALT",
	"MOD_REPEATER_ALT_SPLASH",
	"MOD_DEMP2",
	"MOD_DEMP2_ALT",
	"MOD_FLECHETTE",
	"MOD_FLECHETTE_ALT_SPLASH",
	"MOD_ROCKET",
	"MOD_ROCKET_SPLASH",
	"MOD_ROCKET_HOMING",
	"MOD_ROCKET_HOMING_SPLASH",
	"MOD_THERMAL",
	"MOD_THERMAL_SPLASH",
	"MOD_TRIP_MINE_SPLASH",
	"MOD_TIMED_MINE_SPLASH",
	"MOD_DET_PACK_SPLASH",
	"MOD_VEHICLE",
	"MOD_CONC",
	"MOD_CONC_ALT",
	"MOD_FORCE_DARK",
	"MOD_SENTRY",
	"MOD_WATER",
	"MOD_SLIME",
	"MOD_LAVA",
	"MOD_CRUSH",
	"MOD_TELEFRAG",
	"MOD_FALLING",
	"MOD_SUICIDE",
	"MOD_TARGET_LASER",
	"MOD_TRIGGER_HURT",
	"MOD_TEAM_CHANGE",
	"MOD_COLLISION",
	"MOD_VEH_EXPLOSION",
	"MOD_SEEKER",
	"MOD_ELECTROCUTE",
	"MOD_SPECTATE",
	"MOD_HEADSHOT",
	"MOD_BODYSHOT",
	"MOD_FORCE_LIGHTNING",
	"MOD_BURNING",
	"MOD_GAS",
	"MOD_Z6_ROTARY_CANNON"
};

/*
==================
CheckAlmostCapture
==================
*/
static void CheckAlmostCapture()
{
#if 0
	gentity_t* ent;
	vec3_t		dir;
	char* classname;

	// if this player was carrying a flag
	if (self->client->ps.powerups[PW_REDFLAG] ||
		self->client->ps.powerups[PW_BLUEFLAG] ||
		self->client->ps.powerups[PW_NEUTRALFLAG]) {
		// get the goal flag this player should have been going for
		if (level.gametype == GT_CTF || level.gametype == GT_CTY) {
			if (self->client->sess.sessionTeam == TEAM_BLUE) {
				classname = "team_CTF_blueflag";
			}
			else {
				classname = "team_CTF_redflag";
			}
		}
		else {
			if (self->client->sess.sessionTeam == TEAM_BLUE) {
				classname = "team_CTF_redflag";
			}
			else {
				classname = "team_CTF_blueflag";
			}
		}
		ent = NULL;
		do
		{
			ent = G_Find(ent, FOFS(classname), classname);
		} while (ent && (ent->flags & FL_DROPPED_ITEM));
		// if we found the destination flag and it's not picked up
		if (ent && !(ent->r.svFlags & SVF_NOCLIENT)) {
			// if the player was *very* close
			VectorSubtract(self->client->ps.origin, ent->s.origin, dir);
			if (VectorLength(dir) < 200) {
				self->client->ps.persistant[PERS_PLAYEREVENTS] ^= PLAYEREVENT_HOLYSHIT;
				if (attacker->client) {
					attacker->client->ps.persistant[PERS_PLAYEREVENTS] ^= PLAYEREVENT_HOLYSHIT;
				}
			}
		}
	}
#endif
}

static qboolean G_InKnockDown(const playerState_t* ps)
{
	switch (ps->legsAnim)
	{
	case BOTH_KNOCKDOWN1_MD9:
	case BOTH_KNOCKDOWN2_MD9:
	case BOTH_KNOCKDOWN3_MD9:
	case BOTH_KNOCKDOWN4_MD9:
	case BOTH_KNOCKDOWN1:
	case BOTH_KNOCKDOWN2:
	case BOTH_KNOCKDOWN3:
	case BOTH_KNOCKDOWN4:
	case BOTH_KNOCKDOWN5:
	case BOTH_SLAPDOWNRIGHT:
	case BOTH_SLAPDOWNLEFT:
	case BOTH_GETUP1:
	case BOTH_GETUP2:
	case BOTH_GETUP3:
	case BOTH_GETUP4:
	case BOTH_GETUP5:
	case BOTH_FORCE_GETUP_F1:
	case BOTH_FORCE_GETUP_F2:
	case BOTH_FORCE_GETUP_B1:
	case BOTH_FORCE_GETUP_B2:
	case BOTH_FORCE_GETUP_B3:
	case BOTH_FORCE_GETUP_B4:
	case BOTH_FORCE_GETUP_B5:
		return qtrue;
	default:;
#endif
	}
	return qfalse;
}

static int G_CheckSpecialDeathAnim(gentity_t* self)
{
	int death_anim = -1;

#ifdef SP_GAME
	if (self->client->ps.legsAnim == BOTH_GETUP_BROLL_L
		|| self->client->ps.legsAnim == BOTH_GETUP_BROLL_R)
	{
		//rolling away to the side on our back
		death_anim = BOTH_DEATH_LYING_UP;
	}
	else if (self->client->ps.legsAnim == BOTH_GETUP_FROLL_L
		|| self->client->ps.legsAnim == BOTH_GETUP_FROLL_R)
	{
		//rolling away to the side on our front
		death_anim = BOTH_DEATH_LYING_DN;
	}
	else if (self->client->ps.legsAnim == BOTH_GETUP_BROLL_F
		&& self->client->ps.legsAnimTimer > 350)
	{
		//kicking up
		death_anim = BOTH_DEATH_FALLING_UP;
	}
	else if (self->client->ps.legsAnim == BOTH_GETUP_BROLL_B
		&& self->client->ps.legsAnimTimer > 950)
	{
		//on back, rolling back to get up
		death_anim = BOTH_DEATH_LYING_UP;
	}
	else if (self->client->ps.legsAnim == BOTH_GETUP_BROLL_B
		&& self->client->ps.legsAnimTimer <= 950
		&& self->client->ps.legsAnimTimer > 250)
	{
		//flipping over backwards
		death_anim = BOTH_FALLDEATH1LAND;
	}
	else if (self->client->ps.legsAnim == BOTH_GETUP_FROLL_B
		&& self->client->ps.legsAnimTimer <= 1100
		&& self->client->ps.legsAnimTimer > 250)
	{
		//flipping over backwards
		death_anim = BOTH_FALLDEATH1LAND;
	}
	else if (PM_InRoll(&self->client->ps))
	{
#else
	if (BG_InRoll(&self->client->ps, self->client->ps.legsAnim))
	{
#endif
		death_anim = BOTH_DEATH_ROLL; //# Death anim from a roll
	}
	else if (PM_FlippingAnim(self->client->ps.legsAnim))
	{
		death_anim = BOTH_DEATH_FLIP; //# Death anim from a flip
	}
#ifdef SP_GAME
	else if (PM_SpinningAnim(self->client->ps.legsAnim))
	{
		float yaw_diff = AngleNormalize180(
			AngleNormalize180(self->client->renderInfo.torsoAngles[YAW]) - AngleNormalize180(
				self->client->ps.viewangles[YAW]));
		if (yaw_diff > 135 || yaw_diff < -135)
		{
			death_anim = BOTH_DEATH_SPIN_180; //# Death anim when facing backwards
		}
		else if (yaw_diff < -60)
		{
			death_anim = BOTH_DEATH_SPIN_90_R; //# Death anim when facing 90 degrees right
		}
		else if (yaw_diff > 60)
		{
			death_anim = BOTH_DEATH_SPIN_90_L; //# Death anim when facing 90 degrees left
		}
	}
	else if (PM_InKnockDown(&self->client->ps))
	{
		//since these happen a lot, let's handle them case by case
		int anim_length = PM_AnimLength(self->client->clientInfo.animFileIndex,
			static_cast<animNumber_t>(self->client->ps.legsAnim));
		if (self->s.number < MAX_CLIENTS)
		{
			switch (self->client->ps.legsAnim)
			{
			case BOTH_KNOCKDOWN1_MD9:
			case BOTH_KNOCKDOWN2_MD9:
			case BOTH_KNOCKDOWN3_MD9:
			case BOTH_KNOCKDOWN4_MD9:
			case BOTH_KNOCKDOWN1:
			case BOTH_KNOCKDOWN2:
			case BOTH_KNOCKDOWN3:
			case BOTH_KNOCKDOWN4:
			case BOTH_KNOCKDOWN5:
			case BOTH_SLAPDOWNRIGHT:
			case BOTH_SLAPDOWNLEFT:
				anim_length += PLAYER_KNOCKDOWN_HOLD_EXTRA_TIME;
				break;
			default:;
			}
		}
#else
	else if (G_InKnockDown(&self->client->ps))
	{
		//since these happen a lot, let's handle them case by case
		int anim_length = bgAllAnims[self->localAnimIndex].anims[self->client->ps.legsAnim].numFrames * fabs(
			bgHumanoidAnimations[self->client->ps.legsAnim].frameLerp);
#endif
		switch (self->client->ps.legsAnim)
		{
		case BOTH_KNOCKDOWN1_MD9:
		case BOTH_KNOCKDOWN1:
			if (anim_length - self->client->ps.SHR_legsAnimTimer > 100)
			{
				//on our way down
				if (self->client->ps.SHR_legsAnimTimer > 600)
				{
					//still partially up
					death_anim = BOTH_DEATH_FALLING_UP;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_UP;
				}
			}
			break;
		case BOTH_KNOCKDOWN2_MD9:
#ifdef SP_GAME
		case BOTH_PLAYER_PA_3_FLY:
#endif
		case BOTH_KNOCKDOWN2:
			if (anim_length - self->client->ps.SHR_legsAnimTimer > 700)
			{
				//on our way down
				if (self->client->ps.SHR_legsAnimTimer > 600)
				{
					//still partially up
					death_anim = BOTH_DEATH_FALLING_UP;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_UP;
				}
			}
			break;
		case BOTH_KNOCKDOWN3_MD9:
		case BOTH_KNOCKDOWN3:
			if (anim_length - self->client->ps.SHR_legsAnimTimer > 100)
			{
				//on our way down
				if (self->client->ps.SHR_legsAnimTimer > 1300)
				{
					//still partially up
					death_anim = BOTH_DEATH_FALLING_DN;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_DN;
				}
			}
			break;
		case BOTH_KNOCKDOWN4_MD9:
		case BOTH_KNOCKDOWN4:
#ifdef SP_GAME
		case BOTH_RELEASED:
#endif
			if (anim_length - self->client->ps.SHR_legsAnimTimer > 300)
			{
				//on our way down
				if (self->client->ps.SHR_legsAnimTimer > 350)
				{
					//still partially up
					death_anim = BOTH_DEATH_FALLING_UP;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_UP;
				}
			}
			else
			{
				//crouch death
				vec3_t fwd = { 0 };
#ifdef SP_GAME
				AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
				float thrown = DotProduct(fwd, self->client->ps.velocity);
#else
				float thrown = 0;

				AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
				thrown = DotProduct(fwd, self->client->ps.velocity);
#endif
				if (thrown < -150)
				{
					death_anim = BOTH_DEATHBACKWARD1; //# Death anim when crouched and thrown back
				}
				else
				{
					death_anim = BOTH_DEATH_CROUCHED; //# Death anim when crouched
				}
			}
			break;
		case BOTH_KNOCKDOWN5:
		case BOTH_SLAPDOWNRIGHT:
		case BOTH_SLAPDOWNLEFT:
#ifdef SP_GAME
		case BOTH_LK_DL_ST_T_SB_1_L:
#endif
			if (self->client->ps.SHR_legsAnimTimer < 750)
			{
				//flat
				death_anim = BOTH_DEATH_LYING_DN;
			}
			break;
		case BOTH_GETUP1:
			if (self->client->ps.SHR_legsAnimTimer < 350)
			{
				//standing up
			}
			else if (self->client->ps.SHR_legsAnimTimer < 800)
			{
				//crouching
				vec3_t fwd = { 0 };
#ifdef SP_GAME
				AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
				float thrown = DotProduct(fwd, self->client->ps.velocity);
#else
				float thrown = 0;

				AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
				thrown = DotProduct(fwd, self->client->ps.velocity);
#endif
				if (thrown < -150)
				{
					death_anim = BOTH_DEATHBACKWARD1; //# Death anim when crouched and thrown back
				}
				else
				{
					death_anim = BOTH_DEATH_CROUCHED; //# Death anim when crouched
				}
			}
			else
			{
				//lying down
				if (anim_length - self->client->ps.SHR_legsAnimTimer > 450)
				{
					//partially up
					death_anim = BOTH_DEATH_FALLING_UP;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_UP;
				}
			}
			break;
		case BOTH_GETUP2:
			if (self->client->ps.SHR_legsAnimTimer < 150)
			{
				//standing up
			}
			else if (self->client->ps.SHR_legsAnimTimer < 850)
			{
				//crouching
				vec3_t fwd = { 0 };
#ifdef SP_GAME
				AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
				float thrown = DotProduct(fwd, self->client->ps.velocity);
#else
				float thrown = 0;

				AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
				thrown = DotProduct(fwd, self->client->ps.velocity);
#endif
				if (thrown < -150)
				{
					death_anim = BOTH_DEATHBACKWARD1; //# Death anim when crouched and thrown back
				}
				else
				{
					death_anim = BOTH_DEATH_CROUCHED; //# Death anim when crouched
				}
			}
			else
			{
				//lying down
				if (anim_length - self->client->ps.SHR_legsAnimTimer > 500)
				{
					//partially up
					death_anim = BOTH_DEATH_FALLING_UP;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_UP;
				}
			}
			break;
		case BOTH_GETUP3:
			if (self->client->ps.SHR_legsAnimTimer < 250)
			{
				//standing up
			}
			else if (self->client->ps.SHR_legsAnimTimer < 600)
			{
				//crouching
				vec3_t fwd = { 0 };
#ifdef SP_GAME
				AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
				float thrown = DotProduct(fwd, self->client->ps.velocity);
#else
				float thrown = 0;
				AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
				thrown = DotProduct(fwd, self->client->ps.velocity);
#endif
				if (thrown < -150)
				{
					death_anim = BOTH_DEATHBACKWARD1; //# Death anim when crouched and thrown back
				}
				else
				{
					death_anim = BOTH_DEATH_CROUCHED; //# Death anim when crouched
				}
			}
			else
			{
				//lying down
				if (anim_length - self->client->ps.SHR_legsAnimTimer > 150)
				{
					//partially up
					death_anim = BOTH_DEATH_FALLING_DN;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_DN;
				}
			}
			break;
		case BOTH_GETUP4:
			if (self->client->ps.SHR_legsAnimTimer < 250)
			{
				//standing up
			}
			else if (self->client->ps.SHR_legsAnimTimer < 600)
			{
				//crouching
				vec3_t fwd = { 0 };
#ifdef SP_GAME
				AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
				float thrown = DotProduct(fwd, self->client->ps.velocity);
#else
				float thrown = 0;

				AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
				thrown = DotProduct(fwd, self->client->ps.velocity);
#endif
				if (thrown < -150)
				{
					death_anim = BOTH_DEATHBACKWARD1; //# Death anim when crouched and thrown back
				}
				else
				{
					death_anim = BOTH_DEATH_CROUCHED; //# Death anim when crouched
				}
			}
			else
			{
				//lying down
				if (anim_length - self->client->ps.SHR_legsAnimTimer > 850)
				{
					//partially up
					death_anim = BOTH_DEATH_FALLING_DN;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_UP;
				}
			}
			break;
		case BOTH_GETUP5:
			if (self->client->ps.SHR_legsAnimTimer > 850)
			{
				//lying down
				if (anim_length - self->client->ps.SHR_legsAnimTimer > 1500)
				{
					//partially up
					death_anim = BOTH_DEATH_FALLING_DN;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_DN;
				}
			}
			break;
		case BOTH_GETUP_CROUCH_B1:
			if (self->client->ps.SHR_legsAnimTimer < 800)
			{
				//crouching
				vec3_t fwd = { 0 };
#ifdef SP_GAME
				AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
				float thrown = DotProduct(fwd, self->client->ps.velocity);
#else
				float thrown = 0;

				AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
				thrown = DotProduct(fwd, self->client->ps.velocity);
#endif
				if (thrown < -150)
				{
					death_anim = BOTH_DEATHBACKWARD1; //# Death anim when crouched and thrown back
				}
				else
				{
					death_anim = BOTH_DEATH_CROUCHED; //# Death anim when crouched
				}
			}
			else
			{
				//lying down
				if (anim_length - self->client->ps.SHR_legsAnimTimer > 400)
				{
					//partially up
					death_anim = BOTH_DEATH_FALLING_UP;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_UP;
				}
			}
			break;
		case BOTH_GETUP_CROUCH_F1:
			if (self->client->ps.SHR_legsAnimTimer < 800)
			{
				//crouching
				vec3_t fwd = { 0 };
#ifdef SP_GAME
				AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
				float thrown = DotProduct(fwd, self->client->ps.velocity);
#else
				float thrown = 0;

				AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
				thrown = DotProduct(fwd, self->client->ps.velocity);
#endif
				if (thrown < -150)
				{
					death_anim = BOTH_DEATHBACKWARD1; //# Death anim when crouched and thrown back
				}
				else
				{
					death_anim = BOTH_DEATH_CROUCHED; //# Death anim when crouched
				}
			}
			else
			{
				//lying down
				if (anim_length - self->client->ps.SHR_legsAnimTimer > 150)
				{
					//partially up
					death_anim = BOTH_DEATH_FALLING_DN;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_DN;
				}
			}
			break;
		case BOTH_FORCE_GETUP_B1:
			if (self->client->ps.SHR_legsAnimTimer < 325)
			{
				//standing up
			}
			else if (self->client->ps.SHR_legsAnimTimer < 725)
			{
				//spinning up
				death_anim = BOTH_DEATH_SPIN_180; //# Death anim when facing backwards
			}
			else if (self->client->ps.SHR_legsAnimTimer < 900)
			{
				//crouching
				vec3_t fwd = { 0 };
#ifdef SP_GAME
				AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
				float thrown = DotProduct(fwd, self->client->ps.velocity);
#else
				float thrown = 0;

				AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
				thrown = DotProduct(fwd, self->client->ps.velocity);
#endif
				if (thrown < -150)
				{
					death_anim = BOTH_DEATHBACKWARD1; //# Death anim when crouched and thrown back
				}
				else
				{
					death_anim = BOTH_DEATH_CROUCHED; //# Death anim when crouched
				}
			}
			else
			{
				//lying down
				if (anim_length - self->client->ps.SHR_legsAnimTimer > 50)
				{
					//partially up
					death_anim = BOTH_DEATH_FALLING_UP;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_UP;
				}
			}
			break;
		case BOTH_FORCE_GETUP_B2:
			if (self->client->ps.SHR_legsAnimTimer < 575)
			{
				//standing up
			}
			else if (self->client->ps.SHR_legsAnimTimer < 875)
			{
				//spinning up
				death_anim = BOTH_DEATH_SPIN_180; //# Death anim when facing backwards
			}
			else if (self->client->ps.SHR_legsAnimTimer < 900)
			{
				//crouching
				vec3_t fwd = { 0 };
#ifdef SP_GAME
				AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
				float thrown = DotProduct(fwd, self->client->ps.velocity);
#else
				float thrown = 0;

				AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
				thrown = DotProduct(fwd, self->client->ps.velocity);
#endif
				if (thrown < -150)
				{
					death_anim = BOTH_DEATHBACKWARD1; //# Death anim when crouched and thrown back
				}
				else
				{
					death_anim = BOTH_DEATH_CROUCHED; //# Death anim when crouched
				}
			}
			else
			{
				//lying down
				//partially up
				death_anim = BOTH_DEATH_FALLING_UP;
			}
			break;
		case BOTH_FORCE_GETUP_B3:
			if (self->client->ps.SHR_legsAnimTimer < 150)
			{
				//standing up
			}
			else if (self->client->ps.SHR_legsAnimTimer < 775)
			{
				//flipping
				death_anim = BOTH_DEATHBACKWARD2; //backflip
			}
			else
			{
				//lying down
				//partially up
				death_anim = BOTH_DEATH_FALLING_UP;
			}
			break;
		case BOTH_FORCE_GETUP_B4:
			if (self->client->ps.SHR_legsAnimTimer < 325)
			{
				//standing up
			}
			else
			{
				//lying down
				if (anim_length - self->client->ps.SHR_legsAnimTimer > 150)
				{
					//partially up
					death_anim = BOTH_DEATH_FALLING_UP;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_UP;
				}
			}
			break;
		case BOTH_FORCE_GETUP_B5:
			if (self->client->ps.SHR_legsAnimTimer < 550)
			{
				//standing up
			}
			else if (self->client->ps.SHR_legsAnimTimer < 1025)
			{
				//kicking up
				death_anim = BOTH_DEATHBACKWARD2; //backflip
			}
			else
			{
				//lying down
				if (anim_length - self->client->ps.SHR_legsAnimTimer > 50)
				{
					//partially up
					death_anim = BOTH_DEATH_FALLING_UP;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_UP;
				}
			}
			break;
		case BOTH_FORCE_GETUP_B6:
			if (self->client->ps.SHR_legsAnimTimer < 225)
			{
				//standing up
			}
			else if (self->client->ps.SHR_legsAnimTimer < 425)
			{
				//crouching up
				vec3_t fwd = { 0 };
#ifdef SP_GAME
				AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
				float thrown = DotProduct(fwd, self->client->ps.velocity);
#else
				float thrown = 0;

				AngleVectors(self->client->ps.viewangles, fwd, NULL, NULL);
				thrown = DotProduct(fwd, self->client->ps.velocity);
#endif
				if (thrown < -150)
				{
					death_anim = BOTH_DEATHBACKWARD1; //# Death anim when crouched and thrown back
				}
				else
				{
					death_anim = BOTH_DEATH_CROUCHED; //# Death anim when crouched
				}
			}
			else if (self->client->ps.SHR_legsAnimTimer < 825)
			{
				//flipping up
				death_anim = BOTH_DEATHFORWARD3; //backflip
			}
			else
			{
				//lying down
				if (anim_length - self->client->ps.SHR_legsAnimTimer > 225)
				{
					//partially up
					death_anim = BOTH_DEATH_FALLING_UP;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_UP;
				}
			}
			break;
		case BOTH_FORCE_GETUP_F1:
			if (self->client->ps.SHR_legsAnimTimer < 275)
			{
				//standing up
			}
			else if (self->client->ps.SHR_legsAnimTimer < 750)
			{
				//flipping
				death_anim = BOTH_DEATH14;
			}
			else
			{
				//lying down
				if (anim_length - self->client->ps.SHR_legsAnimTimer > 100)
				{
					//partially up
					death_anim = BOTH_DEATH_FALLING_DN;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_DN;
				}
			}
			break;
		case BOTH_FORCE_GETUP_F2:
			if (self->client->ps.SHR_legsAnimTimer < 1200)
			{
				//standing
			}
			else
			{
				//lying down
				if (anim_length - self->client->ps.SHR_legsAnimTimer > 225)
				{
					//partially up
					death_anim = BOTH_DEATH_FALLING_DN;
				}
				else
				{
					//down
					death_anim = BOTH_DEATH_LYING_DN;
				}
			}
			break;
		default:;
		}
	}

#ifdef SP_GAME
	else if (PM_InOnGroundAnim(&self->client->ps))
	{
		if (AngleNormalize180(self->client->renderInfo.torsoAngles[PITCH]) < 0)
		{
			death_anim = BOTH_DEATH_LYING_UP; //# Death anim when lying on back
		}
		else
		{
			death_anim = BOTH_DEATH_LYING_DN; //# Death anim when lying on front
		}
	}
	else if (PM_CrouchAnim(self->client->ps.legsAnim))
	{
		vec3_t fwd = {};
		AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
		float thrown = DotProduct(fwd, self->client->ps.velocity);
		if (thrown < -200)
		{
			death_anim = BOTH_DEATHBACKWARD1; //# Death anim when crouched and thrown back
			if (self->client->ps.velocity[2] > 0 && self->client->ps.velocity[2] < 100)
			{
				self->client->ps.velocity[2] = 100;
			}
		}
		else
		{
			death_anim = BOTH_DEATH_CROUCHED; //# Death anim when crouched
		}
	}

	return death_anim;
}

extern qboolean PM_FinishedCurrentLegsAnim(gentity_t* self);
#else
	return death_anim;
}
#endif

static int G_PickDeathAnim(gentity_t* self, vec3_t point, const int damage, int hit_loc)
{
#ifdef SP_GAME
	//FIXME: play dead flop anims on body if in an appropriate _DEAD anim when this func is called
	int death_anim = -1;
#else
	if (self == NULL)
	{
		return BOTH_DEATH1; // fallback, should never happen
	}

	// Analyzer-safe guard
	gclient_t* cl = self->client;

	int death_anim = -1;
	int max_health = 60; // default for non-clients
	vec3_t obj_velocity = { 0, 0, 0 };

	if (cl != NULL)
	{
		max_health = cl->ps.stats[STAT_MAX_HEALTH];

		if (cl->inSpaceIndex && cl->inSpaceIndex != ENTITYNUM_NONE)
		{
			if (cl->ps.stats[STAT_HEALTH] > 50)
			{
				return BOTH_CHOKE4;
			}
			if (cl->ps.stats[STAT_HEALTH] > 30)
			{
				return BOTH_CHOKE3;
			}
			return BOTH_CHOKE1;
		}

		VectorCopy(cl->ps.velocity, obj_velocity);
	}
	else
	{
		VectorCopy(self->s.pos.trDelta, obj_velocity);
	}
#endif
	if (hit_loc == HL_NONE)
	{
		hit_loc = G_GetHitLocation(self, point); //self->hit_loc
	}

#ifdef SP_GAME
	//dead flops...if you are already playing a death animation, I guess it can just return directly
	switch (self->client->ps.legsAnim)
	{
#else
	// If already in a death animation, return -2
	if (cl != NULL)
	{
		switch (cl->ps.legsAnim)
		{
#endif
	case BOTH_DEATH1: //# First Death anim
	case BOTH_DEAD1:
	case BOTH_DEATH2: //# Second Death anim
	case BOTH_DEAD2:
	case BOTH_DEATH8: //#
	case BOTH_DEAD8:
	case BOTH_DEATH13: //#
	case BOTH_DEAD13:
	case BOTH_DEATH14: //#
	case BOTH_DEAD14:
	case BOTH_DEATH16: //#
	case BOTH_DEAD16:
	case BOTH_DEADBACKWARD1: //# First thrown backward death finished pose
	case BOTH_DEADBACKWARD2: //# Second thrown backward death finished pose
#ifdef SP_GAME
		if (PM_FinishedCurrentLegsAnim(self))
		{
			//done with the anim
			death_anim = BOTH_DEADFLOP2;
		}
		else
		{
			death_anim = -2;
		}
		return death_anim;
#else
			death_anim = -2;
			break;
#endif
	case BOTH_DEADFLOP2:
		return BOTH_DEADFLOP2;
	case BOTH_DEATH10: //#
	case BOTH_DEAD10:
	case BOTH_DEATH15: //#
	case BOTH_DEAD15:
	case BOTH_DEADFORWARD1: //# First thrown forward death finished pose
	case BOTH_DEADFORWARD2: //# Second thrown forward death finished pose
#ifdef SP_GAME
		if (PM_FinishedCurrentLegsAnim(self))
		{
			//done with the anim
			death_anim = BOTH_DEADFLOP1;
		}
		else
		{
			death_anim = -2;
		}
		return death_anim;
#else
			death_anim = -2;
			break;
#endif
	case BOTH_DEADFLOP1:
		return BOTH_DEADFLOP1;
	case BOTH_DEATH4_MD9:
	case BOTH_DEAD3: //# Third Death finished pose
	case BOTH_DEAD4: //# Fourth Death finished pose
	case BOTH_DEAD5: //# Fifth Death finished pose
	case BOTH_DEAD6: //# Sixth Death finished pose
	case BOTH_DEAD7: //# Seventh Death finished pose
	case BOTH_DEAD9: //#
	case BOTH_DEAD11: //#
	case BOTH_DEAD12: //#
	case BOTH_DEAD17: //#
	case BOTH_DEAD18: //#
	case BOTH_DEAD19: //#
	case BOTH_DEAD20: //#
	case BOTH_DEAD21: //#
	case BOTH_DEAD22: //#
	case BOTH_DEAD23: //#
	case BOTH_DEAD24: //#
	case BOTH_DEAD25: //#
	case BOTH_LYINGDEAD1: //# Killed lying down death finished pose
	case BOTH_STUMBLEDEAD1: //# Stumble forward death finished pose
	case BOTH_FALLDEAD1LAND: //# Fall forward and splat death finished pose
	case BOTH_DEATH3: //# Third Death anim
	case BOTH_DEATH4: //# Fourth Death anim
	case BOTH_DEATH5: //# Fifth Death anim
	case BOTH_DEATH6: //# Sixth Death anim
	case BOTH_DEATH7: //# Seventh Death anim
	case BOTH_DEATH9: //#
	case BOTH_DEATH11: //#
	case BOTH_DEATH12: //#
	case BOTH_DEATH17: //#
	case BOTH_DEATH18: //#
	case BOTH_DEATH19: //#
	case BOTH_DEATH20: //#
	case BOTH_DEATH21: //#
	case BOTH_DEATH22: //#
	case BOTH_DEATH23: //#
	case BOTH_DEATH24: //#
	case BOTH_DEATH25: //#
	case BOTH_DEATHFORWARD1: //# First Death in which they get thrown forward
	case BOTH_DEATHFORWARD2: //# Second Death in which they get thrown forward
	case BOTH_DEATHFORWARD3: //# Second Death in which they get thrown forward
	case BOTH_DEATHBACKWARD1: //# First Death in which they get thrown backward
	case BOTH_DEATHBACKWARD2: //# Second Death in which they get thrown backward
	case BOTH_DEATH1IDLE: //# Idle while close to death
	case BOTH_LYINGDEATH1: //# Death to play when killed lying down
	case BOTH_STUMBLEDEATH1: //# Stumble forward and fall face first death
	case BOTH_FALLDEATH1: //# Fall forward off a high cliff and splat death - start
	case BOTH_FALLDEATH1INAIR: //# Fall forward off a high cliff and splat death - loop
	case BOTH_FALLDEATH1LAND: //# Fall forward off a high cliff and splat death - hit bottom
#ifdef SP_GAME
		return -2;
#else
			death_anim = -2;
			break;
#endif
	case BOTH_DEATH_ROLL: //# Death anim from a roll
	case BOTH_DEATH_FLIP: //# Death anim from a flip
	case BOTH_DEATH_SPIN_90_R: //# Death anim when facing 90 degrees right
	case BOTH_DEATH_SPIN_90_L: //# Death anim when facing 90 degrees left
	case BOTH_DEATH_SPIN_180: //# Death anim when facing backwards
	case BOTH_DEATH_LYING_UP: //# Death anim when lying on back
	case BOTH_DEATH_LYING_DN: //# Death anim when lying on front
	case BOTH_DEATH_FALLING_DN: //# Death anim when falling on face
	case BOTH_DEATH_FALLING_UP: //# Death anim when falling on back
	case BOTH_DEATH_CROUCHED: //# Death anim when crouched
	case BOTH_RIGHTHANDCHOPPEDOFF:
#ifdef SP_GAME
		return -2;
	default:;
#else
			death_anim = -2;
			break;

		default:
			break;
		}
		if (death_anim == -1 && cl->NPC_class == CLASS_MARK1)
		{
			// (2026-12-23) as SP (Mark1_die): one of the two in which it goes down at once. It has others, there it staggers
			// about for up to six seconds
			return Q_irand(1, 10) > 5 ? BOTH_DEATH2 : BOTH_DEATH1;
		}
		if (death_anim == -1 && cl->NPC_class == CLASS_DROIDEKA)
		{
			return BOTH_DEATH1; // (2026-12-23) as SP
		}
#endif
	}
	// Not currently playing a death animation, so try and get an appropriate one now.
	if (death_anim == -1)
	{
		death_anim = G_CheckSpecialDeathAnim(self);

		if (death_anim == -1)
		{
			//base on hit_loc
			vec3_t fwd = { 0 };

#ifndef SP_GAME
			// Analyzer-safe pointer
			gclient_t* cl = self->client;

			// Guard: if somehow no client, bail out safely
			if (cl == NULL)
			{
				return BOTH_DEATH1; // fallback, should never happen
			}
#endif
			AngleVectors(self->SHR_currentAngles, fwd, NULL, NULL);

#ifdef SP_GAME
			const float thrown = DotProduct(fwd, self->client->ps.velocity);
#else
			const float thrown = DotProduct(fwd, cl->ps.velocity);
#endif
			//death anims
			switch (hit_loc)
			{
			case HL_FOOT_RT:
				if (!Q_irand(0, 2) && thrown < 250)
				{
					death_anim = BOTH_DEATH24; //right foot trips up, spin
				}
				else if (!Q_irand(0, 1))
				{
#ifdef SP_GAME
					if (!Q_irand(0, 1))
					{
						death_anim = BOTH_DEATH4; //back: forward
					}
					else
					{
						death_anim = BOTH_DEATH16; //same as 1
					}
#else
					death_anim = (!Q_irand(0, 1)) ? BOTH_DEATH4 : BOTH_DEATH16;
#endif
				}
				else
				{
					death_anim = BOTH_DEATH5; //same as 4
				}
				break;
			case HL_FOOT_LT:
				if (!Q_irand(0, 2) && thrown < 250)
				{
					death_anim = BOTH_DEATH25; //left foot trips up, spin
				}
				else if (!Q_irand(0, 1))
				{
#ifdef SP_GAME
					if (!Q_irand(0, 1))
					{
						death_anim = BOTH_DEATH4; //back: forward
					}
					else
					{
						death_anim = BOTH_DEATH16; //same as 1
					}
#else
					death_anim = (!Q_irand(0, 1)) ? BOTH_DEATH4 : BOTH_DEATH16;
#endif
				}
				else
				{
					death_anim = BOTH_DEATH5; //same as 4
				}
				break;
			case HL_LEG_RT:
				if (!Q_irand(0, 2) && thrown < 250)
				{
					death_anim = BOTH_DEATH3; //right leg collapse
				}
				else if (!Q_irand(0, 1))
				{
					death_anim = BOTH_DEATH5; //same as 4
				}
				else
				{
#ifdef SP_GAME
					if (!Q_irand(0, 1))
					{
						death_anim = BOTH_DEATH4; //back: forward
					}
					else
					{
						death_anim = BOTH_DEATH16; //same as 1
					}
#else
					death_anim = (!Q_irand(0, 1)) ? BOTH_DEATH4 : BOTH_DEATH16;
#endif
				}
				break;
			case HL_LEG_LT:
				if (!Q_irand(0, 2) && thrown < 250)
				{
					death_anim = BOTH_DEATH7; //left leg collapse
				}
				else if (!Q_irand(0, 1))
				{
					death_anim = BOTH_DEATH5; //same as 4
				}
				else
				{
#ifdef SP_GAME
					if (!Q_irand(0, 1))
					{
						death_anim = BOTH_DEATH4; //back: forward
					}
					else
					{
						death_anim = BOTH_DEATH16; //same as 1
					}
				}
				break;
			case HL_BACK:
				if (fabs(thrown) < 50 || fabs(thrown) < 200 && !Q_irand(0, 3))
				{
					if (Q_irand(0, 1))
					{
						death_anim = BOTH_DEATH17; //head/back: croak
					}
					else
					{
						death_anim = BOTH_DEATH10; //back: bend back, fall forward
					}
#else
					death_anim = (!Q_irand(0, 1)) ? BOTH_DEATH4 : BOTH_DEATH16;
				}
				break;

			case HL_BACK:
				if (fabs(thrown) < 50 || (fabs(thrown) < 200 && !Q_irand(0, 3)))
				{
					death_anim = (Q_irand(0, 1)) ? BOTH_DEATH17 : BOTH_DEATH10;
#endif
				}
				else
				{
					if (!Q_irand(0, 2))
					{
						death_anim = BOTH_DEATH4; //back: forward
					}
					else if (!Q_irand(0, 1))
					{
						death_anim = BOTH_DEATH5; //back: forward
					}
					else
					{
						death_anim = BOTH_DEATH16; //same as 1
					}
				}
				break;

#ifdef SP_GAME
			case HL_HAND_RT:
			case HL_CHEST_RT:
			case HL_ARM_RT:
			case HL_BACK_LT:
				if (damage <= self->max_health * 0.25 && Q_irand(0, 1) || fabs(thrown) < 200 && !Q_irand(0, 2) || !
					Q_irand(0, 10))
				{
					if (Q_irand(0, 1))
					{
						death_anim = BOTH_DEATH9; //chest right: snap, fall forward
					}
					else
					{
						death_anim = BOTH_DEATH20; //chest right: snap, fall forward
					}
				}
				else if (damage <= self->max_health * 0.5 && Q_irand(0, 1) || !Q_irand(0, 10))
				{
					death_anim = BOTH_DEATH3; //chest right: back
				}
				else if (damage <= self->max_health * 0.75 && Q_irand(0, 1) || !Q_irand(0, 10))
				{
					death_anim = BOTH_DEATH6; //chest right: spin
				}
				else
				{
					//TEMP HACK: play spinny deaths less often
					if (Q_irand(0, 1))
					{
						death_anim = BOTH_DEATH8; //chest right: spin high
					}
					else
					{
						switch (Q_irand(0, 3))
						{
						default:
						case 0:
							death_anim = BOTH_DEATH9; //chest right: snap, fall forward
							break;
						case 1:
							death_anim = BOTH_DEATH3; //chest right: back
							break;
						case 2:
							death_anim = BOTH_DEATH6; //chest right: spin
							break;
						case 3:
							death_anim = BOTH_DEATH20; //chest right: spin
							break;
						}
					}
				}
				break;
			case HL_CHEST_LT:
			case HL_ARM_LT:
			case HL_HAND_LT:
			case HL_BACK_RT:
				if (damage <= self->max_health * 0.25 && Q_irand(0, 1) || fabs(thrown) < 200 && !Q_irand(0, 2) || !
					Q_irand(0, 10))
				{
					if (Q_irand(0, 1))
					{
						death_anim = BOTH_DEATH11; //chest left: snap, fall forward
					}
					else
					{
						death_anim = BOTH_DEATH21; //chest left: snap, fall forward
					}
				}
				else if (damage <= self->max_health * 0.5 && Q_irand(0, 1) || !Q_irand(0, 10))
				{
					death_anim = BOTH_DEATH7; //chest left: back
				}
				else if (damage <= self->max_health * 0.75 && Q_irand(0, 1) || !Q_irand(0, 10))
				{
					death_anim = BOTH_DEATH12; //chest left: spin
				}
				else
				{
					//TEMP HACK: play spinny deaths less often
					if (Q_irand(0, 1))
					{
						death_anim = BOTH_DEATH14; //chest left: spin high
					}
					else
					{
						switch (Q_irand(0, 3))
						{
						default:
						case 0:
							death_anim = BOTH_DEATH11; //chest left: snap, fall forward
							break;
						case 1:
							death_anim = BOTH_DEATH7; //chest left: back
							break;
						case 2:
							death_anim = BOTH_DEATH12; //chest left: spin
							break;
						case 3:
							death_anim = BOTH_DEATH21; //chest left: spin
							break;
						}
					}
				}
				break;
			case HL_CHEST:
			case HL_WAIST:
				if (damage <= self->max_health * 0.25 && Q_irand(0, 1) || thrown > -50)
				{
					if (!Q_irand(0, 1))
					{
						death_anim = BOTH_DEATH18; //gut: fall right
					}
					else
					{
						death_anim = BOTH_DEATH19; //gut: fall left
					}
				}
				else if (damage <= self->max_health * 0.5 && !Q_irand(0, 1) || fabs(thrown) < 200 && !Q_irand(0, 3))
				{
					if (Q_irand(0, 2))
					{
						death_anim = BOTH_DEATH2; //chest: backward short
					}
					else if (Q_irand(0, 1))
					{
						death_anim = BOTH_DEATH22; //chest: backward short
					}
					else
					{
						death_anim = BOTH_DEATH23; //chest: backward short
					}
				}
				else if (thrown < -300 && Q_irand(0, 1))
				{
					if (Q_irand(0, 1))
					{
						death_anim = BOTH_DEATHBACKWARD1; //chest: fly back
					}
					else
					{
						death_anim = BOTH_DEATHBACKWARD2; //chest: flip back
					}
				}
				else if (thrown < -200 && Q_irand(0, 1))
				{
					death_anim = BOTH_DEATH15; //chest: roll backward
				}
				else
				{
					death_anim = BOTH_DEATH1; //chest: backward med
				}
				break;
			case HL_HEAD:
				if (damage <= self->max_health * 0.5 && Q_irand(0, 2))
				{
					death_anim = BOTH_DEATH17; //head/back: croak
				}
				else
				{
					if (Q_irand(0, 2))
					{
						death_anim = BOTH_DEATH13; //head: stumble, fall back
					}
					else
					{
						death_anim = BOTH_DEATH10; //head: stumble, fall back
					}
				}
				break;
			default:
				break;
			}
		}
	}

	// Validate.....
	if (death_anim == -1 || !PM_HasAnimation(self, death_anim))
	{
#else
				// … the rest of your cases remain unchanged …
			}
		}
	}

	if (death_anim == -2)
	{
		// (2026-12-15) already in a death anim (or SP's BOTH_RIGHTHANDCHOPPEDOFF): keep it - SP returns -2 there. The
		// validate step below took -2 for an anim the set lacks and picked a random death anim instead
		return death_anim;
	}

	// Validate.....
	if (death_anim == -1 || !BG_HasAnimation(self->localAnimIndex, death_anim))
	{
#endif
		if (death_anim == BOTH_DEADFLOP1
			|| death_anim == BOTH_DEADFLOP2)
		{
			//if don't have deadflop, don't do anything
			death_anim = -1;
		}
		else
		{
			// I guess we'll take what we can get.....
#ifdef SP_GAME
			death_anim = PM_PickAnim(self, BOTH_DEATH1, BOTH_DEATH25);
		}
	}

	return death_anim;
}
#else
			death_anim = PM_PickAnim(self->localAnimIndex, BOTH_DEATH1, BOTH_DEATH25);
		}
	}

	return death_anim;
}

static int G_CheckForLedge(const gentity_t* self, vec3_t fall_check_dir, float check_dist);
#endif

int G_CheckLedgeDive(gentity_t* self, const float check_dist, const vec3_t check_vel, const qboolean try_opposite,
	const qboolean try_perp)
{
#ifdef SP_GAME
	//		Intelligent Ledge-Diving Deaths:
	//		If I'm an NPC, check for nearby ledges and fall off it if possible
	//		How should/would/could this interact with knockback if we already have some?
	//		Ideally - apply knockback if there are no ledges or a ledge in that dir
	//		But if there is a ledge and it's not in the dir of my knockback, fall off the ledge instead
	if (!self || !self->client)
	{
		return 0;
	}
#endif
	//		Intelligent Ledge-Diving Deaths:
	//		If I'm an NPC, check for nearby ledges and fall off it if possible
	//		How should/would/could this interact with knockback if we already have some?
	//		Ideally - apply knockback if there are no ledges or a ledge in that dir
	//		But if there is a ledge and it's not in the dir of my knockback, fall off the ledge instead
	vec3_t fall_forward_dir = { 0 }, fall_right_dir = { 0 };
	vec3_t angles = { 0 };
	int cliff_fall = 0;

#ifndef SP_GAME
	VectorCopy(vec3_origin, angles);

	if (!self || !self->client)
	{
		return 0;
	}
#endif

	if (check_vel && !VectorCompare(check_vel, vec3_origin))
	{
		//already moving in a dir
		angles[1] = vectoyaw(self->client->ps.velocity);
		AngleVectors(angles, fall_forward_dir, fall_right_dir, NULL);
	}
	else
	{
		//try forward first
		angles[1] = self->client->ps.viewangles[1];
		AngleVectors(angles, fall_forward_dir, fall_right_dir, NULL);
	}
	VectorNormalize(fall_forward_dir);
	float fall_dist = G_CheckForLedge(self, fall_forward_dir, check_dist);
	if (fall_dist >= 128)
	{
		VectorClear(self->client->ps.velocity);
		G_Throw(self, fall_forward_dir, 85);
		self->client->ps.velocity[2] = 100;
		self->client->ps.groundEntityNum = ENTITYNUM_NONE;
	}
	else if (try_opposite)
	{
		VectorScale(fall_forward_dir, -1, fall_forward_dir);
		fall_dist = G_CheckForLedge(self, fall_forward_dir, check_dist);
		if (fall_dist >= 128)
		{
			VectorClear(self->client->ps.velocity);
			G_Throw(self, fall_forward_dir, 85);
			self->client->ps.velocity[2] = 100;
			self->client->ps.groundEntityNum = ENTITYNUM_NONE;
		}
	}
	if (!cliff_fall && try_perp)
	{
		//try sides
		VectorNormalize(fall_right_dir);
		fall_dist = G_CheckForLedge(self, fall_right_dir, check_dist);
		if (fall_dist >= 128)
		{
			VectorClear(self->client->ps.velocity);
			G_Throw(self, fall_right_dir, 85);
			self->client->ps.velocity[2] = 100;
		}
		else
		{
			VectorScale(fall_right_dir, -1, fall_right_dir);
			fall_dist = G_CheckForLedge(self, fall_right_dir, check_dist);
			if (fall_dist >= 128)
			{
				VectorClear(self->client->ps.velocity);
				G_Throw(self, fall_right_dir, 85);
				self->client->ps.velocity[2] = 100;
			}
		}
	}
	if (fall_dist >= 256)
	{
		cliff_fall = 2;
	}
	else if (fall_dist >= 128)
	{
		cliff_fall = 1;
	}
	return cliff_fall;
}

/*
==================
GibEntity
==================
*/
static void GibEntity(gentity_t* self)
{
	G_AddEvent(self, EV_GIB_PLAYER, 0);
}

#ifdef SP_GAME
// A gun head or body shot, set by G_Damage for player_die. The MOD stays the real weapon.
enum
{
	GUN_SHOT_NONE,
	GUN_SHOT_BODY,
	GUN_SHOT_HEAD,
	GUN_SHOT_ARMS // a pistol: an arm or a hand at the most, no head or body gibs (DH 2026-10-31)
};
static int s_die_gun_shot = GUN_SHOT_NONE;
#endif

// The MODs the head/body shot weapons fire. Force powers and other non-gun damage can have the attacker as the
// inflictor, so the weapon they hold doesn't make it a gun hit.
static qboolean G_IsGunMOD(const int mod)
{
	switch (mod)
	{
#ifdef SP_GAME
	case MOD_BLASTER:
	case MOD_BLASTER_ALT:
	case MOD_BOWCASTER:
	case MOD_BOWCASTER_ALT:
	case MOD_FLECHETTE:
	case MOD_FLECHETTE_ALT:
#else
	case MOD_BRYAR_PISTOL:
	case MOD_BRYAR_PISTOL_ALT:
	case MOD_BLASTER:
	case MOD_BOWCASTER:
	case MOD_FLECHETTE:
	case MOD_FLECHETTE_ALT_SPLASH:
#endif
	case MOD_REPEATER:
	case MOD_REPEATER_ALT:
	case MOD_DISRUPTOR:
	case MOD_CONC:
	case MOD_CONC_ALT:
	case MOD_Z6_ROTARY_CANNON:
#ifdef SP_GAME
	case MOD_EMPLACED:
	case MOD_ENERGY:
	case MOD_BRYAR:
	case MOD_BRYAR_ALT:
	case MOD_PISTOL:
	case MOD_PISTOL_ALT:
#else
	case MOD_TURBLAST:
	case MOD_TARGET_LASER:
	case MOD_VEHICLE:
	case MOD_SENTRY:
#endif
		return qtrue;
	default:
		return qfalse;
	}
}

// The weapons (the inflictor's s.weapon) whose killing shot takes a head or a limb. Every SJE weapon variant shares
// its base gun's number, so the repeater, disruptor and concussion entries cover those variants (2026-11-09).
static qboolean G_IsGunShotWeapon(const int weapon)
{
	switch (weapon)
	{
	case WP_BLASTER:
	case WP_BOWCASTER:
	case WP_REPEATER:
	case WP_DISRUPTOR:
	case WP_CONCUSSION:
	case WP_FLECHETTE:
	case WP_TUSKEN_RIFLE:
	case WP_TURRET:
	case WP_EMPLACED_GUN:
#ifdef SP_GAME
	case WP_WRIST_BLASTER:
	case WP_DROIDEKA:
	case WP_JAWA:
#else
	case WP_DROIDEKA:
#endif
	case WP_Z6_ROTARY_CANNON:
		return qtrue;
	default:
		return qfalse;
	}
}

// Pistols take an arm or a hand at the most, never a head, leg or the body, and no gibs (DH 2026-10-31).
// Same rule in SJE and MD 9, SP and MP. SJE pistol variants share their base pistol's weapon number.
static qboolean G_IsPistolWeapon(const int weapon)
{
	switch (weapon)
	{
#ifdef SP_GAME
	case WP_BLASTER_PISTOL:
	case WP_BRYAR_PISTOL:
	case WP_SBD_PISTOL:
#else
	case WP_BRYAR_PISTOL:
	case WP_BRYAR_OLD:
#endif
		return qtrue;
	default:
		return qfalse;
	}
}

static void GibEntity_Headshot(gentity_t* self)
{
	G_AddEvent(self, EV_GIB_PLAYER_HEADSHOT, 0);
	self->client->noHead = qtrue;
}

#ifdef SP_GAME
qboolean G_RagDollDisallowedClass(const class_t npc_class)
{
	switch (npc_class)
	{
	case CLASS_ATST:
	case CLASS_GONK:
#else
static gentity_t* G_GetJediMaster(void)
{
	int i = 0;

	while (i < MAX_CLIENTS)
	{
		gentity_t* ent = &g_entities[i];

		if (ent && ent->inuse && ent->client && ent->client->ps.isJediMaster)
		{
			return ent;
		}

		i++;
	}

	return NULL;
}

/*
-------------------------
G_DeathAlert
-------------------------
*/

#define	DEATH_ALERT_RADIUS			512
#define	DEATH_ALERT_SOUND_RADIUS	512

static void G_DeathAlert(const gentity_t* victim, gentity_t* attacker)
{
	G_AlertTeam(victim, attacker, DEATH_ALERT_RADIUS, DEATH_ALERT_SOUND_RADIUS);
}

/*
----------------------------------------
DeathFX

Applies appropriate special effects that occur while the entity is dying
Not to be confused with NPC_RemoveBodyEffects (NPC.cpp), which only applies effect when removing the body
----------------------------------------
*/

extern qboolean Jedi_CultistDestroyer(const gentity_t* self);

// SJE: the class whose death effects an entity gets: NPCs their NPC class; players and bots of a droid / creature
// botclass the matching SP NPC class (R2-D2 and the gonk explode as in SP), everyone else as before
static int G_DeathFXClass(const gentity_t* ent)
{
	if (ent->s.number < MAX_CLIENTS && level.gametype != GT_SIEGE)
	{
		const int npcClass = BG_ClassCreatureNPCClass(ent->client->pers.botclass);
		if (npcClass != CLASS_NONE)
		{
			return npcClass;
		}
		switch (ent->client->pers.botclass)
		{	// the small droids explode as their SP NPC class too (DH 2026-10-26)
		case BCLASS_MOUSE:
			return CLASS_MOUSE;
		case BCLASS_PROBE:
			return CLASS_PROBE;
		case BCLASS_SEEKER:
			return CLASS_SEEKER;
		case BCLASS_SENTRY:
			return CLASS_SENTRY;
		case BCLASS_INTERROGATOR:
			return CLASS_INTERROGATOR;
		case BCLASS_MARK1:
			return CLASS_MARK1;
		case BCLASS_MARK2:
			return CLASS_MARK2;
		default:
			break;
		}
	}
	return ent->client->NPC_class;
}

// droid bodies (DH 2026-10-26, g_droidBodyVanish 1; 0 = old): as SP's DeadThink, a player or bot of a small droid
// class (R2-D2, R5, gonk, mouse, probe, seeker, remote, sentry, interrogator, Mark I/II) explodes and its body is gone
// a moment later, behind the explosion, and leaves no corpse on respawn. Bigger droids keep their body, as in SP.
#define DROID_VANISH_DELAY	300

static qboolean G_DroidBodyVanishes(const gentity_t* ent)
{
	if (!g_droidBodyVanish.integer || !ent->client || ent->s.number >= MAX_CLIENTS)
	{
		return qfalse;
	}
	switch (G_DeathFXClass(ent))
	{
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_GONK:
	case CLASS_MOUSE:
	case CLASS_PROBE:
	case CLASS_SEEKER:
	case CLASS_REMOTE:
	case CLASS_SENTRY:
#endif
	case CLASS_INTERROGATOR:
	case CLASS_MARK1:
	case CLASS_MARK2:
#ifdef SP_GAME
	case CLASS_MOUSE:
	case CLASS_PROBE:
	case CLASS_PROTOCOL:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_SEEKER:
	case CLASS_SENTRY:
	case CLASS_SBD:
	case CLASS_DROIDEKA:
	case CLASS_OBJECT:
	case CLASS_ASSASSIN_DROID:
	case CLASS_SABER_DROID:
		return qtrue;

	default:
		return qfalse;
	}
}

extern qboolean G_RagDoll(gentity_t* ent, vec3_t forcedAngles);
#else
		return qtrue;
	default:
		return qfalse;
	}
}

// called every frame for a dead client (g_active.c): hides the droid once its time has come
void G_DroidVanishThink(gentity_t* ent)
{
	gclient_t* client = ent->client;

	if (!client || !client->droidVanishTime || level.time < client->droidVanishTime)
	{
		return;
	}
	client->droidVanishTime = 0;
	client->ps.eFlags |= EF_NODRAW;
	ent->s.eFlags |= EF_NODRAW;
	ent->r.contents = 0;
	ent->takedamage = qfalse;
	client->noCorpse = qtrue;
	trap->LinkEntity((sharedEntity_t*)ent);

	// saber cut pieces of this droid go with it (DH 2026-10-31)
	for (int i = MAX_CLIENTS; i < level.num_entities; i++)
	{
		gentity_t* piece = &g_entities[i];
		if (piece->inuse && piece->s.eType == ET_GENERAL && piece->s.weapon == G2_MODEL_PART
			&& piece->s.modelGhoul2 == G2_MODELPART_SLICE && piece->s.modelIndex == ent->s.number)
		{
			G_FreeEntity(piece);
		}
	}
}

// Probe wreck (2026-10-16): a destroyed probe droid leaves its burnt wreck (the
// models/map_objects/imp_mine/probedestroyed.md3) on the floor below it, not solid, removed after
// g_corpseRemovalTime seconds like a body (0 = it stays). Nothing when there is no floor below (a pit, the sky).
#define PROBE_WRECK_MODEL "models/map_objects/imp_mine/probedestroyed.md3"

static void G_SpawnProbeWreck(const gentity_t* ent)
{
	trace_t tr = { 0 };
	vec3_t start = { 0 }, end = { 0 }, angles = { 0 };
	gentity_t* wreck = NULL;

	VectorCopy(ent->r.currentOrigin, start);
	start[2] += 16;
	VectorCopy(start, end);
	end[2] -= 1024;
	trap->Trace(&tr, start, NULL, NULL, end, ent->s.number, MASK_SOLID, qfalse, 0, 0);
	if (tr.startsolid || tr.allsolid || tr.fraction >= 1.0f)
	{
		return;
	}

	wreck = G_Spawn();
	if (!wreck)
	{
		return;
	}
	wreck->classname = "probe_wreck";
	wreck->s.eType = ET_GENERAL;
	wreck->s.modelIndex = G_model_index(PROBE_WRECK_MODEL);
	VectorSet(wreck->r.mins, -24, -24, 0);
	VectorSet(wreck->r.maxs, 24, 24, 32);
	wreck->r.contents = 0;
	wreck->clipmask = 0;
	G_SetOrigin(wreck, tr.endpos);
	VectorSet(angles, 0, ent->r.currentAngles[YAW], 0);
	G_SetAngles(wreck, angles);
	if (g_corpseRemovalTime.integer > 0)
	{
		wreck->think = G_FreeEntity;
		wreck->nextthink = level.time + g_corpseRemovalTime.integer * 1000;
	}
	trap->LinkEntity((sharedEntity_t*)wreck);
}

static void death_fxextra(gentity_t* ent)
{
	vec3_t effect_pos = { 0 }, right = { 0 };
	vec3_t default_dir = { 0 };

	VectorSet(default_dir, 0, 0, 1);

	if (Jedi_CultistDestroyer(NPCS.NPC))
	{
		//destroyer
		AngleVectors(ent->r.currentAngles, NULL, right, NULL);
		VectorMA(ent->r.currentOrigin, 10, right, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		VectorMA(effect_pos, -20, right, effect_pos);
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		VectorMA(effect_pos, -20, right, effect_pos);
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/cultist1/misc/anger1"));
	}

	switch (G_DeathFXClass(ent))
	{
	case CLASS_BOBAFETT:
		AngleVectors(ent->r.currentAngles, NULL, right, NULL);
		VectorMA(ent->r.currentOrigin, 10, right, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		VectorMA(effect_pos, -20, right, effect_pos);
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		VectorMA(effect_pos, -20, right, effect_pos);
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/mark1/misc/mark1_explo"));
		break;

	case CLASS_MOUSE:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 20;
		G_PlayEffectID(G_EffectIndex("env/small_explode"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/mouse/misc/death1"));
		break;

	case CLASS_PROBE:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] += 50;
		G_PlayEffectID(G_EffectIndex("explosions/probeexplosion1"), effect_pos, default_dir);
		G_SpawnProbeWreck(ent); // probe wreck (2026-10-16)
		break;

	case CLASS_ATST:
		AngleVectors(ent->r.currentAngles, NULL, right, NULL);
		VectorMA(ent->r.currentOrigin, 20, right, effect_pos);
		effect_pos[2] += 180;
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		VectorMA(effect_pos, -40, right, effect_pos);
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		break;

	case CLASS_SEEKER:
	case CLASS_REMOTE:
		G_PlayEffectID(G_EffectIndex("env/small_explode"), ent->r.currentOrigin, default_dir);
		break;

	case CLASS_GONK:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 5;
		G_Sound(ent, CHAN_AUTO, G_SoundIndex(va("sound/chars/gonk/misc/death%d.wav", Q_irand(1, 3))));
		G_PlayEffectID(G_EffectIndex("env/med_explode"), effect_pos, default_dir);
		break;

	case CLASS_R2D2:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 10;
		G_PlayEffectID(G_EffectIndex("env/med_explode"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/mark2/misc/mark2_explo"));
		break;

	case CLASS_PROTOCOL:
	case CLASS_R5D2:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 10;
		G_PlayEffectID(G_EffectIndex("env/med_explode"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/mark2/misc/mark2_explo"));
		break;

	case CLASS_MARK2:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/mark2/misc/mark2_explo"));
		break;

	case CLASS_INTERROGATOR:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/interrogator/misc/int_droid_explo"));
		break;

	case CLASS_MARK1:
		AngleVectors(ent->r.currentAngles, NULL, right, NULL);
		VectorMA(ent->r.currentOrigin, 10, right, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		VectorMA(effect_pos, -20, right, effect_pos);
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		VectorMA(effect_pos, -20, right, effect_pos);
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/mark1/misc/mark1_explo"));
		break;

	case CLASS_SENTRY:
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/sentry/misc/sentry_explo"));
		VectorCopy(ent->r.currentOrigin, effect_pos);
		G_PlayEffectID(G_EffectIndex("env/med_explode"), effect_pos, default_dir);
		break;

	case CLASS_DESANN:
	case CLASS_VADER:
	case CLASS_SITHLORD:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/desannDeath"), effect_pos, default_dir);
		break;

	case CLASS_TAVION:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/sithlorddeath"), effect_pos, default_dir);
		break;

	case CLASS_ALORA:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/sithdeath"), effect_pos, default_dir);
		break;

	case CLASS_LUKE:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/LukeDeath"), effect_pos, default_dir);
		break;

	case CLASS_SHADOWTROOPER:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/LukeDeath"), effect_pos, default_dir);
		break;

	case CLASS_MORGANKATARN:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/JediDeath"), effect_pos, default_dir);
		break;

	default:
		break;
	}
	switch (ent->client->pers.botclass)
	{
	case BCLASS_BOBAFETT:
	case BCLASS_MANDOLORIAN:
	case BCLASS_MANDOLORIAN1:
	case BCLASS_MANDOLORIAN2:
		AngleVectors(ent->r.currentAngles, NULL, right, NULL);
		VectorMA(ent->r.currentOrigin, 10, right, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		VectorMA(effect_pos, -20, right, effect_pos);
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		VectorMA(effect_pos, -20, right, effect_pos);
		G_PlayEffectID(G_EffectIndex("explosions/droidexplosion1"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/mark1/misc/mark1_explo"));
		break;

	case BCLASS_BATTLEDROID:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 10;
		G_PlayEffectID(G_EffectIndex("env/med_explode"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/battledroid/misc/death2"));
		break;

	case BCLASS_GALAKMECH:
	case BCLASS_SBD:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 10;
		G_PlayEffectID(G_EffectIndex("env/med_explode"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/SBD/misc/death2"));
		break;

	case BCLASS_DROIDEKA:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 10;
		G_PlayEffectID(G_EffectIndex("env/med_explode"), effect_pos, default_dir);
		G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/chars/battledroid/misc/death3"));
		break;

	case BCLASS_DESANN:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/desannDeath"), effect_pos, default_dir);
		break;

	case BCLASS_TAVION:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/sithlorddeath"), effect_pos, default_dir);
		break;

	case BCLASS_ALORA:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/sithdeath"), effect_pos, default_dir);
		break;

	case BCLASS_LUKE:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/LukeDeath"), effect_pos, default_dir);
		break;

	case BCLASS_SHADOWTROOPER:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/LukeDeath"), effect_pos, default_dir);
		break;

	case BCLASS_MORGANKATARN:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/JediDeath"), effect_pos, default_dir);
		break;

	case BCLASS_UNSTABLESABER:
		VectorCopy(ent->r.currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffectID(G_EffectIndex("force/desannDeath"), effect_pos, default_dir);
		break;

	default:
		if (!(ent->r.svFlags & SVF_BOT))
		{
			G_Sound(ent, CHAN_AUTO, G_SoundIndex("sound/player/death.mp3"));
		}
		break;
	}
}

// the death effect player_die starts (DeathFX, or death_fxextra with g_deathfx in multiplayer games)
static void G_DeathFXForGametype(gentity_t* ent)
{
	if (level.gametype == GT_SINGLE_PLAYER)
	{
		// Start any necessary death fx for this entity
		DeathFX(ent);
	}
	else
	{
		// Start any necessary death fx for this entity
		if (g_deathfx.integer) //As requested by players and mattfiler
		{
			// Start any necessary death fx for this entity
			death_fxextra(ent);
		}
		else
		{
			DeathFX(ent);
		}
	}
}

// DH 2026-12-02 (his word for SP: "wenn man Droiden auseinander schneidet, dann verpuffen sie sofort", and for MP:
// "mach das alles"): a protocol droid, an astromech, a gonk or a mouse droid that a saber has cut apart STAYS - no
// death effect on top of the cut, its body is not gone. (Before: "cut, then explode", below.) g_droidCutStays 0 =
// as before.
static qboolean G_DroidCutStays(const gentity_t* ent)
{
	if (G_ForceCrushed(ent))
	{
		return qtrue; // (crushed by the Force: a wreck, 2026-12-23)
	}
	if (!g_droidCutStays.integer || !ent->client || ent->saberSliceCount <= 0)
	{
		return qfalse;
	}
	if (ent->s.number < MAX_CLIENTS && ent->saberSliceSpawn != ent->client->ps.persistant[PERS_SPAWN_COUNT])
	{
		return qfalse; // (the cuts of an earlier life)
	}
	switch (G_DeathFXClass(ent))
	{
	case CLASS_PROTOCOL:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_GONK:
	case CLASS_MOUSE:
		return qtrue;
	default:
		return qfalse;
	}
}

// a small droid cut by a saber (DH 2026-10-31: "cut, then explode"): the explosion follows the cut a moment later,
// then the droid and its pieces go (G_DroidVanishThink)
#define SABERSLICE_DROID_EXPLODE_DELAY	500

static void G_SaberSliceDroidExplodeThink(gentity_t* self)
{
	gentity_t* droid = &g_entities[self->s.otherEntityNum];
	if (droid->inuse && droid->client && droid->health <= 0
		&& droid->client->ps.persistant[PERS_SPAWN_COUNT] == self->genericValue1)
	{
		G_DeathFXForGametype(droid);
		droid->client->droidVanishTime = level.time + DROID_VANISH_DELAY;
	}
	G_FreeEntity(self);
}

static void G_SaberSliceDroidExplodeLater(gentity_t* droid)
{
	gentity_t* timer = G_Spawn();
	if (!timer)
	{
		G_DeathFXForGametype(droid);
		droid->client->droidVanishTime = level.time + DROID_VANISH_DELAY;
		return;
	}
	timer->classname = "saberslice_droid_explode";
	timer->r.svFlags |= SVF_NOCLIENT;
	timer->s.otherEntityNum = droid->s.number;
	timer->genericValue1 = droid->client->ps.persistant[PERS_SPAWN_COUNT];
	timer->think = G_SaberSliceDroidExplodeThink;
	timer->nextthink = level.time + SABERSLICE_DROID_EXPLODE_DELAY;
}

static void G_AddPowerDuelScore(const int team, const int score)
{
	int i = 0;

	while (i < MAX_CLIENTS)
	{
		const gentity_t* check = &g_entities[i];
		if (check->inuse && check->client &&
			check->client->pers.connected == CON_CONNECTED && !check->client->iAmALoser &&
			check->client->ps.stats[STAT_HEALTH] > 0 &&
			check->client->sess.sessionTeam != TEAM_SPECTATOR &&
			check->client->sess.duelTeam == team)
		{
			//found a living client on the specified team
			check->client->sess.wins += score;
			client_userinfo_changed(check->s.number);
		}
		i++;
	}
}

static void G_AddPowerDuelLoserScore(const int team, const int score)
{
	int i = 0;

	while (i < MAX_CLIENTS)
	{
		const gentity_t* check = &g_entities[i];
		if (check->inuse && check->client &&
			check->client->pers.connected == CON_CONNECTED &&
			(check->client->iAmALoser || check->client->ps.stats[STAT_HEALTH] <= 0 && check->client->sess.sessionTeam !=
				TEAM_SPECTATOR) &&
			check->client->sess.duelTeam == team)
		{
			//found a living client on the specified team
			check->client->sess.losses += score;
			client_userinfo_changed(check->s.number);
		}
		i++;
	}
}

extern qboolean g_noPDuelCheck;

static void G_BroadcastObit(gentity_t* self, const gentity_t* inflictor, const gentity_t* attacker, const int killer,
	const int means_of_death,
	const int was_in_vehicle, const qboolean was_jedi_master)
{
	// broadcast the death event to everyone
	// (only for a player: an NPC a script has removed is ET_INVISIBLE, not ET_NPC, until it is freed)
	if (self->s.number < MAX_CLIENTS && self->s.eType != ET_NPC && !g_noPDuelCheck)
	{
		gentity_t* ent = G_TempEntity(self->r.currentOrigin, EV_OBITUARY);
		ent->s.eventParm = means_of_death;
		ent->s.otherEntityNum = self->s.number;
		if (attacker)
		{
			ent->s.otherentityNum2 = attacker->s.number;
		}
		else
		{
			//???
			ent->s.otherentityNum2 = killer;
		}
		if (inflictor
			&& !Q_stricmp("vehicle_proj", inflictor->classname))
		{
			//a vehicle missile
			ent->s.eventParm = MOD_VEHICLE;
			//store index into g_vehWeaponInfo
			ent->s.weapon = inflictor->s.otherentityNum2 + 1;
			//store generic rocket or blaster type of missile
			ent->s.generic1 = inflictor->s.weapon;
		}
		if (was_in_vehicle && self->s.number < MAX_CLIENTS)
		{
			//target is in a vehicle, store the entnum
			ent->s.lookTarget = was_in_vehicle;
		}
		if (attacker)
		{
			if (attacker->s.m_iVehicleNum && attacker->s.number < MAX_CLIENTS)
			{
				//target is in a vehicle, store the entnum
				ent->s.brokenLimbs = attacker->s.m_iVehicleNum;
			}
			else if (ent->s.lookTarget
				&& !Q_stricmp("func_rotating", attacker->classname))
			{
				//my vehicle was killed by a func_rotating, probably an asteroid, so...
				ent->s.saberInFlight = qtrue;
			}
		}
		ent->r.svFlags = SVF_BROADCAST; // send to everyone
		ent->s.isJediMaster = was_jedi_master;
	}
}

/*
==================
player_die
==================
*/
extern stringID_table_t animTable[MAX_ANIMATIONS + 1];

extern void AI_DeleteSelfFromGroup(const gentity_t* self);
extern void AI_GroupMemberKilled(const gentity_t* self);
extern void Boba_FlyStop(gentity_t* self);
extern qboolean Boba_Class(const gentity_t* self); // AI_BobaFett.c
extern void RT_FlyStop(gentity_t* self);
extern qboolean Jedi_WaitingAmbush(const gentity_t* self);
void CheckExitRules(void);
extern void Rancor_DropVictim(gentity_t* self);
extern qboolean G_WampaHeldDeath(gentity_t* self, const gentity_t* attacker, int mod, qboolean dying);

extern qboolean g_dontFrickinCheck;
extern qboolean g_endPDuel;
extern qboolean g_noPDuelCheck;
extern void WP_saberReactivate(gentity_t* saberent, gentity_t* saber_owner);
extern void WP_saberBackToOwner(gentity_t* saberent);
void AddFatigueKillBonus(const gentity_t* attacker, const gentity_t* victim, const int means_of_death);
extern void BubbleShield_TurnOff(gentity_t* self);
void G_CheckForblowingup(gentity_t* ent, const gentity_t* enemy, int damage);

#define CORPSE_PUSH_TIME 5000 // ragdoll: set at the death; marks a body as pushable (no time limit since Jace 2026-11-04)

// a body that can be pushed, gripped and walked into: a dead client (player, bot, NPC) or the body que copy of a
// respawned player - for as long as it is there (Jace 2026-11-04: no more 5 s window, as SP)
qboolean G_CorpsePushable(const gentity_t* ent)
{
	if (!ent || !ent->inuse || !ent->corpsePushUntil)
	{
		return qfalse;
	}
	if (ent->client)
	{
		return ent->health <= 0 ? qtrue : qfalse;
	}
	return ent->s.eType == ET_BODY ? qtrue : qfalse;
}

// adds push to the body's velocity (the client ragdoll follows the body and takes its speed in the air)
void G_PushCorpse(gentity_t* ent, const vec3_t push)
{
	if (!G_CorpsePushable(ent))
	{
		return;
	}
	if (ent->client)
	{
		VectorAdd(ent->client->ps.velocity, push, ent->client->ps.velocity);
		if (push[2] > 0.0f)
		{
			ent->client->ps.groundEntityNum = ENTITYNUM_NONE;
		}
		ent->client->ps.eFlags |= EF_RAG;
		return;
	}
	// the body que copy is a physics object (G_RunItem): start a new arc from where it is
	{
		vec3_t vel = { 0 };
		if (ent->s.pos.trType == TR_STATIONARY)
		{
			VectorClear(vel);
		}
		else
		{
			BG_EvaluateTrajectoryDelta(&ent->s.pos, level.time, vel);
		}
		VectorAdd(vel, push, ent->s.pos.trDelta);
		VectorCopy(ent->r.currentOrigin, ent->s.pos.trBase);
		ent->s.pos.trTime = level.time;
		ent->s.pos.trType = TR_GRAVITY;
		ent->s.groundEntityNum = ENTITYNUM_NONE;
	}
}
// A crate that moves - thrown, pushed, carried, sliding - pushes a body as one who walks into it does, a little faster than
// itself, so that the body goes ahead of it (DH 2026-12-11: "die müssen besser auf die Kisten reagieren"). In the physics
// a crate goes through a body (no wall, Jolt_Obstacle): once in it, the body is stuck in the crate's box and cannot be
// pushed out - so it is pushed a step before, where the crate will be in CORPSE_THING_AHEAD seconds (G_ThingVelocity).
// qtrue: it comes into the box 'mins' 'maxs' (round the body), its speed on the floor in 'move'.
// (As single player g_main.cpp.)
#define CORPSE_THING_AHEAD 0.15f
#define CORPSE_THING_LOOK 96.0f // (a crate at 600 units / s, the most a push gives)

static qboolean G_CorpseThingAhead(const gentity_t* thing, const vec3_t mins, const vec3_t maxs, const gentity_t* corpse,
	vec3_t move)
{
	vec3_t to_body = { 0 }, vel = { 0 };
	int i = 0;
	if (thing->client || thing->s.eType == ET_ITEM || !G_ThingVelocity(thing, vel))
	{
		return qfalse;
	}
	VectorSet(move, vel[0], vel[1], 0.0f);
	for (i = 0; i < 2; i++)
	{
		to_body[i] = (corpse->r.absmin[i] + corpse->r.absmax[i] - thing->r.absmin[i] - thing->r.absmax[i]) * 0.5f;
	}
	if (DotProduct(move, to_body) <= 0.0f)
	{
		return qfalse; // (going away from it)
	}
	for (i = 0; i < 3; i++)
	{
		// its box now and where it will be, together
		const float ahead = vel[i] * CORPSE_THING_AHEAD;
		const float low = thing->r.absmin[i] + (ahead < 0.0f ? ahead : 0.0f);
		const float high = thing->r.absmax[i] + (ahead > 0.0f ? ahead : 0.0f);
		if (low > maxs[i] || high < mins[i])
		{
			return qfalse;
		}
	}
	return qtrue;
}
qboolean G_RagFalling(const gentity_t* ent);

// somebody walking or running into the body pushes it along (at most once per 100 ms) - and so does a crate that moves into
// it (DH 2026-12-11, G_CorpseThingAhead)

// somebody walking or running into the body pushes it along (at most once per 100 ms)
void G_CorpseTouchPush(gentity_t* corpse)
{
	// static: too big for the stack (C6262); filled by EntitiesInBox before it is read
	static int touch[MAX_GENTITIES];
	vec3_t mins = { 0 }, maxs = { 0 }, look_mins = { 0 }, look_maxs = { 0 }, cur = { 0 };
	int i = 0, num = 0;

	if (!G_CorpsePushable(corpse) && !G_RagFalling(corpse) || corpse->corpseTouchTime > level.time)
	{
		return;
	}
	VectorSet(mins, corpse->r.absmin[0] - 8, corpse->r.absmin[1] - 8, corpse->r.absmin[2]);
	VectorSet(maxs, corpse->r.absmax[0] + 8, corpse->r.absmax[1] + 8, corpse->r.absmax[2] + 8);
	// (a crate is looked for further out: G_CorpseThingAhead)
	VectorSet(look_mins, mins[0] - CORPSE_THING_LOOK, mins[1] - CORPSE_THING_LOOK, mins[2] - CORPSE_THING_LOOK);
	VectorSet(look_maxs, maxs[0] + CORPSE_THING_LOOK, maxs[1] + CORPSE_THING_LOOK, maxs[2]);
	if (corpse->client)
	{
		VectorCopy(corpse->client->ps.velocity, cur);
	}
	else if (corpse->s.pos.trType == TR_STATIONARY)
	{
		VectorClear(cur);
	}
	else
	{
		BG_EvaluateTrajectoryDelta(&corpse->s.pos, level.time, cur);
	}
	num = trap->EntitiesInBox(look_mins, look_maxs, touch, MAX_GENTITIES);
	for (i = 0; i < num; i++)
	{
		gentity_t* other = &g_entities[touch[i]];
		vec3_t move = { 0 }, push = { 0 };
		float speed = 0.0f, along = 0.6f; // (of his speed the body gets)

		if (other == corpse)
		{
			continue;
		}
		if (other->client && other->health > 0)
		{
			if (other->r.absmin[0] > maxs[0] || other->r.absmin[1] > maxs[1] || other->r.absmin[2] > maxs[2]
				|| other->r.absmax[0] < mins[0] || other->r.absmax[1] < mins[1] || other->r.absmax[2] < mins[2])
			{
				continue; // (not at it: only a crate is looked for further out)
			}
			VectorSet(move, other->client->ps.velocity[0], other->client->ps.velocity[1], 0.0f);
		}
		else if (G_CorpseThingAhead(other, mins, maxs, corpse, move))
		{
			along = 1.1f;
		}
		else
		{
			continue;
		}
		speed = VectorLength(move);
		if (speed < 60.0f)
		{
			continue;
		}
		if ((cur[0] * move[0] + cur[1] * move[1]) / speed >= speed * along)
		{
			continue; // already going along with him
		}
		VectorScale(move, along, push);
		// a crate's push: a body on the floor slides over it. (Lifted off it, as for one who walks into it, it is on the floor
		// again in the same pmove - and a landing stops it dead, PM_CrashLand: it did not move by a hair.)
		// a body on the floor slides over it, a bit, whoever pushes it - one who walks into it or a crate (DH 2026-12-11: "dass
		// die Leiche wirklich ein Stück mitrutscht"). Lifted off it, it was on the floor again in the same pmove, and a landing
		// stops it dead (PM_CrashLand): it did not move by a hair. (The body que copy is no client: it flies its arc.)
		push[2] = corpse->client && corpse->client->ps.groundEntityNum != ENTITYNUM_NONE ? 0.0f : 60.0f;
		if (corpse->client && G_RagFalling(corpse))
		{
			// one knocked down who lies as a ragdoll is pushed as a body (a crate that comes on does not go into him; MD9 e0f850c)
			VectorAdd(corpse->client->ps.velocity, push, corpse->client->ps.velocity);
			if (push[2] > 0.0f)
			{
				corpse->client->ps.groundEntityNum = ENTITYNUM_NONE;
			}
		}
		else
		{
			G_PushCorpse(corpse, push);
		}
		corpse->corpseTouchTime = level.time + 100;
		return;
	}
}

// force push / pull on the bodies in their ragdoll window: in the push arc (narrow for the aimed level 1 push), in
// reach and in sight - stronger with the force level, weaker with the distance
void G_ForceThrowCorpses(gentity_t* self, const qboolean pull, const int radius, const float arc)
{
	// static: too big for the stack (C6262); filled by EntitiesInBox before it is read
	static int list[MAX_GENTITIES];
	vec3_t eye = { 0 }, mins = { 0 }, maxs = { 0 };
	int i = 0, num = 0;
	const int level_ = self->client->ps.fd.forcePowerLevel[pull ? FP_PULL : FP_PUSH];
	const float strength = 250.0f + 150.0f * level_;

	VectorCopy(self->client->ps.origin, eye);
	eye[2] += self->client->ps.viewheight;
	for (i = 0; i < 3; i++)
	{
		mins[i] = eye[i] - radius;
		maxs[i] = eye[i] + radius;
	}
	num = trap->EntitiesInBox(mins, maxs, list, MAX_GENTITIES);
	for (i = 0; i < num; i++)
	{
		gentity_t* ent = &g_entities[list[i]];
		vec3_t dir = { 0 }, ang = { 0 }, push = { 0 };
		trace_t tr = { 0 };
		float dist = 0.0f, s = 0.0f;

		if (ent == self || !G_CorpsePushable(ent))
		{
			continue;
		}
		VectorSubtract(ent->r.currentOrigin, eye, dir);
		dist = VectorNormalize(dir);
		if (dist > radius)
		{
			continue;
		}
		vectoangles(dir, ang);
		if (!in_field_of_vision(self->client->ps.viewangles, arc > 0.0f ? arc : 30.0f, ang))
		{
			continue;
		}
		trap->Trace(&tr, eye, NULL, NULL, ent->r.currentOrigin, self->s.number, MASK_SOLID, qfalse, 0, 0);
		if (tr.fraction < 1.0f && tr.entityNum != ent->s.number)
		{
			continue;
		}
		s = strength * (1.0f - 0.5f * dist / radius);
		VectorScale(dir, pull ? -s : s, push);
		push[2] = pull ? 100.0f : 150.0f;
		G_PushCorpse(ent, push);
	}
}
#endif
/*
==================
player_die
==================
*/
// award streaks (DH 2026-10-25, g_awardStreaks 1; 0 = the old awards): every 4th kill in a row without dying plays
// "excellent", every 4th kill of a saber user with saber offense 3 or more (without dying) "impressive", and every 4th
// death in a row without a kill "humiliation". The cgame plays them when the counters change (cg_awardsounds 1).
#define AWARD_STREAK		4
#ifdef SP_GAME
#define AWARD_STREAKS_ON	(g_awardStreaks && g_awardStreaks->integer)
#else
#define AWARD_STREAKS_ON	(g_awardStreaks.integer != 0)
#endif
static int s_awardKills[MAX_CLIENTS];
static int s_awardSaberKills[MAX_CLIENTS];
static int s_awardDeaths[MAX_CLIENTS];

// award sounds are only for the player who earned them: NPCs never get one (Jace 2026-11-05)
// award sounds are only for the human player who earned them: bots and NPCs never get one (Jace 2026-11-05)
static qboolean G_AwardHuman(const gentity_t* ent)
{
#ifdef SP_GAME
	return ent && ent->client && ent->s.number == 0 ? qtrue : qfalse;
#else
	return ent && ent->client && ent->s.number < MAX_CLIENTS && ent->s.eType != ET_NPC && !(ent->r.svFlags & SVF_BOT)
		? qtrue : qfalse;
#endif
}

static void G_AwardStreaks(gentity_t* self, gentity_t* attacker)
{
	if (!AWARD_STREAKS_ON || !self->client)
	{
		return;
	}
	if (self->s.number < MAX_CLIENTS)
	{
		s_awardKills[self->s.number] = 0;
		s_awardSaberKills[self->s.number] = 0;
		if (++s_awardDeaths[self->s.number] % AWARD_STREAK == 0 && G_AwardHuman(self))
		{
			self->client->ps.persistant[PERS_GAUNTLET_FRAG_COUNT]++;
		}
	}
	if (!attacker || attacker == self || !attacker->client || attacker->s.number >= MAX_CLIENTS || OnSameTeam(self, attacker))
	{
		return;
	}
	const int a = attacker->s.number;

	s_awardDeaths[a] = 0;
	if (++s_awardKills[a] % AWARD_STREAK == 0 && G_AwardHuman(attacker))
	{
		attacker->client->ps.persistant[PERS_EXCELLENT_COUNT]++;
		attacker->client->rewardTime = level.time + REWARD_SPRITE_TIME;
	}
	if (self->client->ps.weapon == WP_SABER && self->client->ps.SHR_forcePowerLevel[FP_SABER_OFFENSE] >= FORCE_LEVEL_3
		&& ++s_awardSaberKills[a] % AWARD_STREAK == 0 && G_AwardHuman(attacker))
	{
		attacker->client->ps.persistant[PERS_IMPRESSIVE_COUNT]++;
		attacker->client->rewardTime = level.time + REWARD_SPRITE_TIME;
	}
}

#ifndef SP_GAME
#define RAGFALL_LEAST_MS 1200
#define RAGFALL_MOST_MS 4500
#define RAGFALL_SHOVE_MS 1500
#define RAGFALL_HOLD 1500
#define RAGFALL_STILL_MS 600
#define RAGFALL_STILL_SPEED 30.0f
#define RAGFALL_KNOCK_LEAST 600
#define RAGFALL_KNOCK_LEFT 300

typedef struct ragFall_s
{
	int start;
	int least;
	int life;
	float fallYaw;
	int restTime;
	qboolean restFaceUp;
	float restYaw;
	int pinned;
	vec3_t from;
	int still;
	int seen;
	vec3_t seenPelvis;
} ragFall_t;

static ragFall_t s_ragFall[MAX_GENTITIES];
static int s_ragFallAnimWas[MAX_GENTITIES];

void G_RagFallClear(void)
{
	memset(s_ragFall, 0, sizeof s_ragFall);
	memset(s_ragFallAnimWas, 0, sizeof s_ragFallAnimWas);
}

qboolean G_RagFalling(const gentity_t* ent)
{
	if (!ent || !ent->client || ent->s.number < 0 || ent->s.number >= MAX_GENTITIES)
	{
		return qfalse;
	}
	const ragFall_t* f = &s_ragFall[ent->s.number];
	return f->start && f->start <= level.time && f->life == ent->freetime ? qtrue : qfalse;
}

static qboolean G_RagFallBegin(gentity_t* ent, const int least)
{
	float speed;
	if (!ent || !ent->client || !ent->NPC || ent->health <= 0 || ent->s.number < MAX_CLIENTS
		|| ent->s.NPC_class == CLASS_VEHICLE || !BG_AnimSetIsHumanoid(ent->localAnimIndex)
		|| ent->client->ps.eFlags & (EF_RAG | EF_DEAD) || !PM_InKnockDown(&ent->client->ps))
	{
		return qfalse;
	}
	ragFall_t* f = &s_ragFall[ent->s.number];
	memset(f, 0, sizeof * f);
	f->start = level.time;
	f->least = least;
	f->life = ent->freetime;
	speed = sqrtf(ent->client->ps.velocity[0] * ent->client->ps.velocity[0]
		+ ent->client->ps.velocity[1] * ent->client->ps.velocity[1]);
	f->fallYaw = speed > 1.0f ? vectoyaw(ent->client->ps.velocity)
		: AngleNormalize360(ent->client->ps.viewangles[YAW] + 180.0f);
	VectorCopy(ent->client->ps.origin, f->from);
	ent->client->ps.eFlags |= EF_RAG;
	G_JoltRagNow(ent);
	return qtrue;
}

qboolean G_RagFallStart(gentity_t* ent)
{
	return g_thingRagFall.integer ? G_RagFallBegin(ent, RAGFALL_LEAST_MS) : qfalse;
}

extern int G_MinGetUpTime(playerState_t* ps);
extern qboolean PM_KnockDownAnim(int anim);

static void G_RagFallKnocked(gentity_t* ent, const int anim_was)
{
	playerState_t* ps = &ent->client->ps;
	if (!g_ragKnockdown.integer || ent->health <= 0 || !ent->NPC || ent->s.number < MAX_CLIENTS
		|| !PM_KnockDownAnim(ps->legsAnim) || PM_KnockDownAnim(anim_was)
		|| ps->legsTimer < RAGFALL_KNOCK_LEFT || ps->eFlags & (EF_RAG | EF_DEAD)
		|| trap->ICARUS_TaskIDPending((sharedEntity_t*)ent, TID_ANIM_LOWER)
		|| trap->ICARUS_TaskIDPending((sharedEntity_t*)ent, TID_ANIM_BOTH) || !G_JoltRagsOn())
	{
		return;
	}
	int least = ps->legsTimer - G_MinGetUpTime(ps);
	least = least < RAGFALL_KNOCK_LEAST ? RAGFALL_KNOCK_LEAST
		: least > RAGFALL_LEAST_MS ? RAGFALL_LEAST_MS : least;
	G_RagFallBegin(ent, least);
}

static void G_RagFallRest(const int n, const qboolean face_up, const float yaw)
{
	if (n < MAX_CLIENTS || n >= ENTITYNUM_WORLD || !G_RagFalling(&g_entities[n]))
	{
		return;
	}
	ragFall_t* f = &s_ragFall[n];
	if (f->restTime)
	{
		return;
	}
	f->restTime = level.time;
	f->restFaceUp = face_up;
	f->restYaw = AngleNormalize360(yaw);
}

void Cmd_RagRest_f(gentity_t* ent)
{
	char arg[MAX_TOKEN_CHARS] = { 0 };
	if (!ent || !ent->client || trap->Argc() < 4)
	{
		return;
	}
	trap->Argv(1, arg, sizeof arg);
	const int n = atoi(arg);
	trap->Argv(2, arg, sizeof arg);
	const qboolean face_up = atoi(arg) ? qtrue : qfalse;
	trap->Argv(3, arg, sizeof arg);
	G_RagFallRest(n, face_up, (float)atof(arg));
}

static void G_RagFallGetUp(gentity_t* ent)
{
	ragFall_t* f = &s_ragFall[ent->s.number];
	qboolean face_up = f->restTime ? f->restFaceUp : qfalse;
	float yaw = f->restTime ? f->restYaw : f->fallYaw;
	vec3_t angles = { 0.0f, 0.0f, 0.0f }, pelvis = { 0.0f, 0.0f, 0.0f }, chest = { 0.0f, 0.0f, 0.0f };
	vec3_t front = { 0.0f, 0.0f, 0.0f };
	const qboolean jolt = G_JoltRagLies(ent, pelvis, chest, front);
	if (jolt)
	{
		vec3_t head = { 0.0f, 0.0f, 0.0f };
		face_up = front[2] > 0.0f ? qtrue : qfalse;
		VectorSet(head, chest[0] - pelvis[0], chest[1] - pelvis[1], 0.0f);
		if (VectorNormalize(head) > 0.1f)
		{
			yaw = AngleNormalize360(vectoyaw(head) + (face_up ? 180.0f : 0.0f));
		}
		G_JoltRagRise(ent, f->start ? f->from : NULL);
	}
	const int getup_anim = face_up ? BOTH_KNOCKDOWN1 : BOTH_KNOCKDOWN3;
	angles[YAW] = yaw;
	SetClientViewAngle(ent, angles);
	if (ent->NPC)
	{
		ent->NPC->desiredYaw = ent->NPC->lockedDesiredYaw = yaw;
	}
	G_SetAnim(ent, NULL, SETANIM_BOTH, getup_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0);
	ent->client->ps.legsTimer = ent->client->ps.torsoTimer = 0;
	ent->client->ps.eFlags &= ~EF_RAG;
	if (jolt && ent->ghoul2 && ent->localAnimIndex >= 0 && ent->localAnimIndex < MAX_ANIM_FILES)
	{
		static const char* const root_bones[3] = { "model_root", "lower_lumbar", "Motion" };
		const animation_t* anim = &bgAllAnims[ent->localAnimIndex].anims[getup_anim];
		const int last = anim->firstFrame + (anim->numFrames > 0 ? anim->numFrames - 1 : 0);
		const int bolt = trap->G2API_AddBolt(ent->ghoul2, 0, "pelvis");
		mdxaBone_t m;
		vec3_t none = { 0.0f, 0.0f, 0.0f }, want = { 0.0f, 0.0f, 0.0f };
		for (int i = 0; i < 3; i++)
		{
			trap->G2API_SetBoneAnim(ent->ghoul2, 0, root_bones[i], last, last + 1,
				BONE_ANIM_OVERRIDE_FREEZE, 1.0f, level.time, (float)last, 0);
		}
		memset(&m, 0, sizeof m);
		if (bolt >= 0 && trap->G2API_GetBoltMatrix(ent->ghoul2, 0, bolt, &m, angles, none, level.time, NULL, ent->modelScale))
		{
			trace_t tr;
			VectorSet(want, pelvis[0] - m.matrix[0][3], pelvis[1] - m.matrix[1][3], ent->client->ps.origin[2]);
			memset(&tr, 0, sizeof tr);
			trap->Trace(&tr, ent->client->ps.origin, ent->r.mins, ent->r.maxs, want, ent->s.number,
				ent->clipmask ? ent->clipmask : MASK_PLAYERSOLID, qfalse, 0, 0);
			if (!tr.startsolid && !tr.allsolid)
			{
				VectorCopy(tr.endpos, ent->client->ps.origin);
				VectorCopy(tr.endpos, ent->r.currentOrigin);
				VectorCopy(tr.endpos, ent->s.pos.trBase);
				trap->LinkEntity((sharedEntity_t*)ent);
			}
		}
	}
	memset(f, 0, sizeof * f);
}

void G_RagFallFrame(gentity_t* ent)
{
	if (!ent || !ent->client || ent->s.number >= MAX_GENTITIES)
	{
		return;
	}
	ragFall_t* f = &s_ragFall[ent->s.number];
	const int anim_was = s_ragFallAnimWas[ent->s.number];
	s_ragFallAnimWas[ent->s.number] = ent->client->ps.legsAnim;
	if (!f->start)
	{
		G_RagFallKnocked(ent, anim_was);
		return;
	}
	if (!G_RagFalling(ent) || ent->health <= 0)
	{
		memset(f, 0, sizeof * f);
		return;
	}
	if (!(ent->client->ps.eFlags & EF_RAG) || !PM_InKnockDown(&ent->client->ps))
	{
		ent->client->ps.eFlags &= ~EF_RAG;
		G_JoltRagRise(ent, f->from);
		memset(f, 0, sizeof * f);
		return;
	}
	if (ent->client->ps.legsTimer < RAGFALL_HOLD)
	{
		ent->client->ps.legsTimer = RAGFALL_HOLD;
	}
	if (ent->client->ps.torsoTimer < RAGFALL_HOLD)
	{
		ent->client->ps.torsoTimer = RAGFALL_HOLD;
	}
	vec3_t stand_maxs = { ent->r.maxs[0], ent->r.maxs[1],
		ent->client->ps.standheight > 0 ? (float)ent->client->ps.standheight : (float)DEFAULT_MAXS_2 };
	if (G_ThingsPinning(ent, ent->r.mins, stand_maxs))
	{
		f->pinned = level.time;
	}
	const int down = level.time - (f->pinned > f->start ? f->pinned : f->start);
	if (G_JoltRagged(ent))
	{
		vec3_t pelvis = { 0.0f, 0.0f, 0.0f }, chest = { 0.0f, 0.0f, 0.0f }, front = { 0.0f, 0.0f, 0.0f };
		vec3_t at = { 0.0f, 0.0f, 0.0f }, lo = { 0.0f, 0.0f, 0.0f }, hi = { 0.0f, 0.0f, 0.0f };
		G_JoltRagLies(ent, pelvis, chest, front);
		if (f->seen && level.time > f->seen)
		{
			const float most = RAGFALL_STILL_SPEED * (float)(level.time - f->seen) * 0.001f;
			if (Distance(pelvis, f->seenPelvis) >= most)
			{
				f->still = 0;
			}
			else if (!f->still)
			{
				f->still = level.time;
			}
		}
		if (level.time > f->seen)
		{
			f->seen = level.time;
			VectorCopy(pelvis, f->seenPelvis);
		}
		if (down < RAGFALL_MOST_MS && (down < f->least || !f->still || level.time - f->still < RAGFALL_STILL_MS))
		{
			return;
		}
		if (!G_JoltRagStandAt(ent, f->from, at, lo, hi))
		{
			VectorCopy(ent->r.currentOrigin, at);
			VectorCopy(ent->r.mins, lo);
			VectorCopy(ent->r.maxs, hi);
		}
		hi[2] = stand_maxs[2];
		if (!G_ThingsShoveFrom(ent, at, lo, hi) && down < RAGFALL_MOST_MS + RAGFALL_SHOVE_MS)
		{
			return;
		}
		G_RagFallGetUp(ent);
		return;
	}
	if (down < f->least || (!f->restTime && down < RAGFALL_MOST_MS))
	{
		return;
	}
	const int ready = !f->restTime ? RAGFALL_MOST_MS
		: f->restTime - f->start > f->least ? f->restTime - f->start : f->least;
	if (!G_ThingsShoveFrom(ent, ent->r.currentOrigin, ent->r.mins, stand_maxs)
		&& down < ready + RAGFALL_SHOVE_MS)
	{
		return;
	}
	G_RagFallGetUp(ent);
}
#endif

extern void G_Shop_Died(gentity_t* victim, gentity_t* attacker);

#ifndef SP_GAME
void G_JoltRagDied(gentity_t* ent); // g_ragphys.c
#endif

extern void G_DynDiffDeath(const gentity_t* self, const gentity_t* attacker); // wp_saberblocking.cpp
#ifdef SP_GAME
void player_die(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, const int damage, const int means_of_death, const int dflags, const int hit_loc)
{
	G_DynDiffDeath(self, attacker); // g_dynamicDifficulty (2026-11-22)
	// a wampa or rancor dying with a victim in its hand: no saber slice on it in this death (s_noSliceDying, DH 2026-11-11)
	const NoSliceDyingGuard no_slice_dying(self->client && (self->client->NPC_class == CLASS_WAMPA || self->client->NPC_class == CLASS_RANCOR)
		&& self->count && self->activator ? self : s_noSliceDying);
	const int gun_shot = s_die_gun_shot;
	s_die_gun_shot = GUN_SHOT_NONE;
	int anim = 0;
	qboolean death_script = qfalse;
	qboolean last_in_group = qfalse;
	qboolean special_anim = qfalse;
	qboolean holding_saber = qfalse;
	int cliff_fall = 0;

	if (!self->client)
	{
		return; // only clients die here: self->client is used unchecked all through
	}

	if (self->client->hook)
	{
		// free it!
		Weapon_HookFree(self->client->hook);
	}

	if (self->client->stun)
	{
		// free it!
		Weapon_StunFree(self->client->stun);
	}

	if (self->client->ps.pm_type != PM_DEAD)
	{
		G_Shop_Died(self, attacker); // the shop (2026-10-31, g_pazaak.cpp): credits for the player's kills, the loss when he dies
	}

	if (self->client->ps.pm_type == PM_DEAD && (means_of_death != MOD_SNIPER || self->flags & FL_DISINTEGRATED))
	{
		//do dismemberment/twitching
		if (self->client->NPC_class == CLASS_MARK1)
		{
			DeathFX(self);
			self->takedamage = qfalse;
			self->client->ps.eFlags |= EF_NODRAW;
			self->contents = 0;
			self->e_ThinkFunc = thinkF_G_FreeEntity;
			self->nextthink = level.time + FRAMETIME;
		}
		else
		{
			anim = G_PickDeathAnim(self, self->pos1, damage, hit_loc);

			if (dflags & DAMAGE_DISMEMBER || means_of_death == MOD_SABER)
			{
				G_DoDismemberment(self, self->pos1, means_of_death, hit_loc);
			}
			else if (g_gundismemberment->integer > 0
				&& G_IsCorpseGunMOD(means_of_death)
				&& (!inflictor || !G_IsPistolWeapon(inflictor->s.weapon)) // pistols never cut a body that is already dead
				&& !NPC_IsNotDismemberable(self))
			{
				GibEntity(self);
				G_DoGunDismemberment(self, self->pos1, means_of_death, hit_loc, qfalse);
			}
			else if (means_of_death == MOD_ROCKET
				|| means_of_death == MOD_ROCKET_ALT
				|| means_of_death == MOD_THERMAL
				|| means_of_death == MOD_THERMAL_ALT
				|| means_of_death == MOD_DETPACK
				|| means_of_death == MOD_LASERTRIP)
			{
				GibEntity(self);
				G_DoExplosiveDismemberment(self, self->pos1, means_of_death, hit_loc);
			}
			if (anim >= 0)
			{
				NPC_SetAnim(self, SETANIM_BOTH, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_RESTART | SETANIM_FLAG_HOLD);
			}
		}
		return;
	}

	// If the entity is in a vehicle.
	if (self->client && self->client->NPC_class != CLASS_VEHICLE && self->s.m_iVehicleNum != 0)
	{
		Vehicle_t* p_veh = g_entities[self->s.m_iVehicleNum].m_pVehicle;
		if (p_veh)
		{
			if (p_veh->m_pOldPilot != self
				&& p_veh->m_pPilot != self)
			{
				//whaaa?  I'm not on this bike?  er....
#ifdef _DEBUG
				Com_Printf("How did we get to this point?");
#endif
			}
			else
			{
				// Get thrown out.
				p_veh->m_pVehicleInfo->Eject(p_veh, self, qtrue);

				// Now Send The Vehicle Flying To It's Death
				if (p_veh->m_pVehicleInfo->type == VH_SPEEDER && p_veh->m_pParentEntity && p_veh->m_pParentEntity->
					client)
				{
					gentity_t* parent = p_veh->m_pParentEntity;
					float cur_speed = VectorLength(parent->client->ps.velocity);

					// If Moving
					//-----------
					if (cur_speed > p_veh->m_pVehicleInfo->speedMax * 0.5f)
					{
						// Send The Bike Out Of Control
						//------------------------------
						p_veh->m_pVehicleInfo->StartDeathDelay(p_veh, 10000);
						p_veh->m_ulFlags |= VEH_OUTOFCONTROL;
						VectorScale(parent->client->ps.velocity, 1.25f, parent->pos3);

						// Try To Accelerate A Slowing Moving Vehicle To Full Speed
						//----------------------------------------------------------
						if (cur_speed < p_veh->m_pVehicleInfo->speedMax * 0.9f)
						{
							VectorNormalize(parent->pos3);
							if (fabsf(parent->pos3[2]) < 0.3f)
							{
								VectorScale(parent->pos3, p_veh->m_pVehicleInfo->speedMax * 1.25f, parent->pos3);
							}
							else
							{
								VectorClear(parent->pos3);
							}
						}

						// Throw The Pilot
						//----------------
						if (parent->pos3[0] || parent->pos3[1])
						{
							vec3_t throw_dir = {};

							VectorCopy(parent->client->ps.velocity, throw_dir);
							VectorNormalize(throw_dir);
							throw_dir[2] += 0.3f; // up a little

							self->client->noRagTime = -1; // no ragdoll for you
							cur_speed /= 10.0f;
							if (cur_speed < 50.0)
							{
								cur_speed = 50.0f;
							}
							if (throw_dir[2] < 0.0f)
							{
								throw_dir[2] = fabsf(throw_dir[2]);
							}
							if (fabsf(throw_dir[0]) < 0.2f)
							{
								throw_dir[0] = Q_flrand(-0.5f, 0.5f);
							}
							if (fabsf(throw_dir[1]) < 0.2f)
							{
								throw_dir[1] = Q_flrand(-0.5f, 0.5f);
							}
							G_Throw(self, throw_dir, cur_speed);
						}
					}
				}
			}
		}
#ifdef _DEBUG
		Com_Printf("Debug: player_die - vehicle index %d has no Vehicle_t\n", self->s.m_iVehicleNum);
#endif
	}
	if ((d_saberCombat->integer || g_DebugSaberCombat->integer) && attacker && attacker->client)
	{
		gi.Printf(S_COLOR_YELLOW"combatant %s died, killer anim = %s\n", self->targetname,
			animTable[attacker->client->ps.torsoAnim].name);
	}

	// Remove The Bubble Shield From The DROIDEKA
	if (self->client && (self->client->ps.powerups[PW_GALAK_SHIELD] || self->flags & FL_SHIELDED))
	{
		TurnBarrierOff(self);
	}

	if (self->NPC)
	{
		if (NAV::HasPath(self))
		{
			NAV::ClearPath(self);
		}
		if (self->NPC->troop)
		{
			NPC_LeaveTroop(self);
		}
		// STEER_TODO: Do we need to free the steer user too?

		//clear charmed
		G_CheckCharmed(self);
		G_CheckFeared(self);

		// Remove The Bubble Shield From The Assassin Droid
		if (self->client && (self->client->NPC_class == CLASS_ASSASSIN_DROID && self->flags & FL_SHIELDED))
		{
			self->flags &= ~FL_SHIELDED;
			self->client->ps.stats[STAT_ARMOR] = 0;
			self->client->ps.powerups[PW_GALAK_SHIELD] = 0;
			gi.G2API_SetSurfaceOnOff(&self->ghoul2[self->playerModel], "force_shield", TURN_OFF);
		}

		// Remove The Bubble Shield From The DROIDEKA
		if (self->client && (self->client->NPC_class == CLASS_DROIDEKA && self->flags & FL_SHIELDED))
		{
			self->flags &= ~FL_SHIELDED;
			self->client->ps.stats[STAT_ARMOR] = 0;
			self->client->ps.powerups[PW_GALAK_SHIELD] = 0;
			gi.G2API_SetSurfaceOnOff(&self->ghoul2[self->playerModel], "force_shield", TURN_OFF);
		}

		if (self->client && (self->client->NPC_class == CLASS_HOWLER))
		{
			G_StopEffect(G_EffectIndex("howler/sonic"), self->playerModel, self->genericBolt1, self->s.number);
		}

		if (self->client && Jedi_WaitingAmbush(self))
		{
			//ambushing trooper
			self->client->noclip = false;
		}
		NPC_FreeCombatPoint(self->NPC->combatPoint);
		if (self->NPC->group)
		{
			last_in_group = static_cast<qboolean>(self->NPC->group->numGroup < 2);
			AI_GroupMemberKilled(self);
			AI_DeleteSelfFromGroup(self);
		}

		if (self->NPC->tempGoal)
		{
			G_FreeEntity(self->NPC->tempGoal);
			self->NPC->tempGoal = nullptr;
		}
		if (self->s.eFlags & EF_LOCKED_TO_WEAPON)
		{
			// dumb, just get the NPC out of the chair
			extern void RunEmplacedWeapon(gentity_t * ent, usercmd_t * *ucmd);

			usercmd_t cmd = {}, * ad_cmd = nullptr;

			if (self->owner)
			{
				self->owner->s.frame = self->owner->startFrame = self->owner->endFrame = 0;
				self->owner->svFlags &= ~SVF_ANIMATING;
			}

			cmd.buttons |= BUTTON_USE;
			ad_cmd = &cmd;
			RunEmplacedWeapon(self, &ad_cmd);
		}

		if (self->client->NPC_class == CLASS_BOBAFETT
			|| self->client->NPC_class == CLASS_MANDO
			|| self->client->NPC_class == CLASS_ROCKETTROOPER)
		{
			if (self->client->moveType == MT_FLYSWIM || self->client->ps.groundEntityNum == ENTITYNUM_NONE)
			{
				jet_fly_stop(self);
			}
			if (self->client->jetPackOn)
			{
				//disable jetpack temporarily
				Jetpack_Off(self);
				client->jetPackToggleTime = level.time + Q_irand(3000, 10000);
			}
		}

		if (self->client->NPC_class == CLASS_ROCKETTROOPER)
		{
			self->client->ps.eFlags &= ~EF_SPOTLIGHT;
		}
		if (self->client->NPC_class == CLASS_SAND_CREATURE)
		{
			self->client->ps.eFlags &= ~EF_NODRAW;
			self->s.eFlags &= ~EF_NODRAW;
		}
		if (self->client->NPC_class == CLASS_RANCOR)
		{
			if (self->count)
			{
				Rancor_DropVictim(self);
			}
		}
		if (self->client->NPC_class == CLASS_WAMPA)
		{
			if (self->count)
			{
				if (self->activator && attacker == self->activator && means_of_death == MOD_SABER)
				{
					self->client->dismembered = false;
					s_wampaArmCut = qtrue;
					G_DoDismemberment(self, self->currentOrigin, MOD_SABER, HL_ARM_RT, qtrue);
					s_wampaArmCut = qfalse;
				}
				Wampa_DropVictim(self);
			}
		}
		if (self->NPC->aiFlags & NPCAI_HEAL_ROSH)
		{
			if (self->client->leader)
			{
				self->client->leader->flags &= ~FL_UNDYING;
				if (self->client->leader->client)
				{
					self->client->leader->client->ps.forcePowersKnown &= ~FORCE_POWERS_ROSH_FROM_TWINS;
				}
			}
		}
		if (self->client->ps.stats[STAT_WEAPONS] & 1 << WP_SCEPTER)
		{
			G_StopEffect(G_EffectIndex("scepter/beam_warmup.efx"), self->weaponModel[1], self->genericBolt1,
				self->s.number);
			G_StopEffect(G_EffectIndex("scepter/beam.efx"), self->weaponModel[1], self->genericBolt1, self->s.number);
			G_StopEffect(G_EffectIndex("scepter/slam_warmup.efx"), self->weaponModel[1], self->genericBolt1,
				self->s.number);
			self->s.loopSound = 0;
		}
	}
	if (attacker && attacker->NPC && attacker->NPC->group && attacker->NPC->group->enemy == self)
	{
		attacker->NPC->group->enemy = nullptr;
	}
	if (self->s.weapon == WP_SABER)
	{
		holding_saber = qtrue;
	}
	if (self->client && self->client->ps.saberEntityNum != ENTITYNUM_NONE && self->client->ps.saberEntityNum > 0)
	{
		if (self->client->ps.saberInFlight)
		{
			//just drop it
			self->client->ps.saber[0].Deactivate();
		}
		else
		{
			if (g_saberPickuppableDroppedSabers->integer)
			{
				//always drop your sabers
				TossClientItems(self);
				self->client->ps.weapon = self->s.weapon = WP_NONE;
			}
			else if ((hit_loc != HL_HAND_RT && hit_loc != HL_CHEST_RT && hit_loc != HL_ARM_RT && hit_loc != HL_BACK_LT
				|| self->client->dismembered
				|| means_of_death != MOD_SABER) //if might get hand cut off, leave saber in hand
				&& holding_saber
				&& (Q_irand(0, 1)
					|| means_of_death == MOD_EXPLOSIVE
					|| means_of_death == MOD_REPEATER_ALT
					|| means_of_death == MOD_FLECHETTE_ALT
					|| means_of_death == MOD_ROCKET
					|| means_of_death == MOD_ROCKET_ALT
					|| means_of_death == MOD_CONC
					|| means_of_death == MOD_CONC_ALT
					|| means_of_death == MOD_THERMAL
					|| means_of_death == MOD_THERMAL_ALT
					|| means_of_death == MOD_DETPACK
					|| means_of_death == MOD_LASERTRIP
					|| means_of_death == MOD_LASERTRIP_ALT
					|| means_of_death == MOD_MELEE
					|| means_of_death == MOD_FORCE_GRIP
					|| means_of_death == MOD_KNOCKOUT
					|| means_of_death == MOD_CRUSH
					|| means_of_death == MOD_IMPACT
					|| means_of_death == MOD_FALLING
					|| means_of_death == MOD_EXPLOSIVE_SPLASH
					|| means_of_death == MOD_DESTRUCTION))
			{
				//drop it
				TossClientItems(self);
				self->client->ps.weapon = self->s.weapon = WP_NONE;
			}
			else
			{
				//just free it
				if (g_entities[self->client->ps.saberEntityNum].inuse)
				{
					G_FreeEntity(&g_entities[self->client->ps.saberEntityNum]);
				}
				self->client->ps.saberEntityNum = ENTITYNUM_NONE;
			}
		}
	}
	if (self->client && self->client->NPC_class == CLASS_SHADOWTROOPER)
	{
		//drop a force crystal
		if (Q_stricmpn("shadowtrooper", self->NPC_type, 13) == 0)
		{
			gitem_t* item = FindItemForAmmo(AMMO_FORCE);
			Drop_Item(self, item, 0, qtrue);
		}
	}
	//Use any target we had
	if (means_of_death != MOD_KNOCKOUT)
	{
		G_UseTargets(self, self);
	}

	if (attacker)
	{
		if (attacker->client && !attacker->s.number)
		{
			if (self->client)
			{
				//killed a client
				if (self->client->playerTeam == TEAM_ENEMY
					|| self->client->playerTeam == TEAM_FREE
					|| (self->NPC && self->NPC->charmedTime > level.time || self->NPC && self->NPC->darkCharmedTime >
						level.time))
				{
					//killed an enemy
					attacker->client->sess.missionStats.enemiesKilled++;
				}
			}
			if (attacker != self)
			{
				G_TrackWeaponUsage(attacker, inflictor, 30, means_of_death);
			}
		}
		G_CheckVictoryScript(attacker);
		//player killing a jedi with a lightsaber spawns a matrix-effect entity
		if (d_slowmodeath->integer)
		{
			if (!self->s.number)
			{
				//what the hell, always do slow-mo when player dies
				//FIXME: don't do this when crushed to death?
				if (means_of_death == MOD_FALLING && self->client->ps.groundEntityNum == ENTITYNUM_NONE)
				{
					//falling to death, have not hit yet
					G_StartMatrixEffect(self, MEF_NO_VERTBOB | MEF_HIT_GROUND_STOP | MEF_MULTI_SPIN, 10000, 0.25f);
				}
				else if (means_of_death != MOD_CRUSH)
				{
					//for all deaths except being crushed
					G_StartMatrixEffect(self);
				}
			}
			else if (d_slowmodeath->integer < 4)
			{
				//any jedi killed by player-saber
				if (d_slowmodeath->integer < 3)
				{
					//must be the last jedi in the room
					if (!G_JediInRoom(attacker->currentOrigin))
					{
						last_in_group = qtrue;
					}
					else
					{
						last_in_group = qfalse;
					}
				}
				if (!attacker->s.number
					&& (holding_saber || self->client->NPC_class == CLASS_WAMPA)
					&& means_of_death == MOD_SABER
					&& attacker->client
					&& attacker->client->ps.weapon == WP_SABER
					&& !attacker->client->ps.saberInFlight
					//FIXME: if dualSabers, should still do slowmo if this killing blow was struck with the left-hand saber...
					&& (d_slowmodeath->integer > 2 || last_in_group))
					//either slow mo death level 3 (any jedi) or 2 and I was the last jedi in the room
				{
					//Matrix!
					if ((attacker->client->ps.torsoAnim == BOTH_A6_SABERPROTECT || attacker->client->ps.torsoAnim == BOTH_A6_SABERPROTECT_GRIEV) || attacker->client->ps.torsoAnim ==
						BOTH_GRIEVOUS_PROTECT || attacker->client->ps.torsoAnim == BOTH_GRIEVOUS_SPIN)
					{
						//don't override the range and vertbob
						G_StartMatrixEffect(self, MEF_NO_RANGEVAR | MEF_NO_VERTBOB);
					}
					else
					{
						G_StartMatrixEffect(self);
					}
				}
			}
			else
			{
				//all player-saber kills
				if (!attacker->s.number
					&& means_of_death == MOD_SABER
					&& attacker->client
					&& attacker->client->ps.weapon == WP_SABER
					&& !attacker->client->ps.saberInFlight
					&& (d_slowmodeath->integer > 4 || last_in_group || holding_saber || self->client->NPC_class ==
						CLASS_WAMPA))
					//either slow mo death level 5 (any enemy) or 4 and I was the last in my group or I'm a saber user
				{
					//Matrix!
					if ((attacker->client->ps.torsoAnim == BOTH_A6_SABERPROTECT || attacker->client->ps.torsoAnim == BOTH_A6_SABERPROTECT_GRIEV) || attacker->client->ps.torsoAnim ==
						BOTH_GRIEVOUS_PROTECT || attacker->client->ps.torsoAnim == BOTH_GRIEVOUS_SPIN)
					{
						//don't override the range and vertbob
						G_StartMatrixEffect(self, MEF_NO_RANGEVAR | MEF_NO_VERTBOB);
					}
					else
					{
						G_StartMatrixEffect(self);
					}
				}
			}
		}
	}

	self->enemy = attacker;
	self->client->renderInfo.lookTarget = ENTITYNUM_NONE;

	self->client->ps.persistant[PERS_KILLED]++;
	if (self->client->playerTeam == TEAM_PLAYER)
	{
		//FIXME: just HazTeam members in formation on away missions?
		//or more controlled- via deathscripts?
		// Don't count player
		if ((g_entities[0].inuse && g_entities[0].client) && (self->s.number != 0))
		{
			//add to the number of teammates lost
			g_entities[0].client->ps.persistant[PERS_TEAMMATES_KILLED]++;
		}
		else // Player died, fire off scoreboard soon
		{
			cg.missionStatusDeadTime = level.time + 1000; // Too long?? Too short??
			cg.zoomMode = 0; // turn off zooming when we die
		}
	}

	if (self->s.number == 0 && attacker)
	{
		G_MakeTeamVulnerable();
	}

	G_AwardStreaks(self, attacker);

	if (attacker && attacker->client)
	{
		if (self->s.number < MAX_CLIENTS)
		{
			//only remember real clients
			attacker->client->lastkilled_client = self->s.number;
		}

		if (self->s.number >= MAX_CLIENTS //not a player client
			&& self->client //an NPC client
			&& self->client->NPC_class != CLASS_VEHICLE //not a vehicle
			&& self->s.m_iVehicleNum) //a droid in a vehicle
		{
			//no credit for droid, you do get credit for the vehicle kill and the pilot (2 points)
		}
		else if (attacker == self || OnSameTeam(self, attacker))
		{
			AddScore(attacker, -1);
		}
		else
		{
			AddScore(attacker, 1);
			AddFatigueKillBonus(attacker, self, means_of_death);
		}

		if (!AWARD_STREAKS_ON && means_of_death == MOD_FORCE_LIGHTNING && (self->s.number < MAX_CLIENTS || G_ControlledByPlayer(self)))
		{
			// play humiliation on player (only a human player: bots and NPCs never get award sounds)
			if (G_AwardHuman(attacker))
			{
				attacker->client->ps.persistant[PERS_GAUNTLET_FRAG_COUNT]++;
				attacker->client->rewardTime = level.time + REWARD_SPRITE_TIME;
			}
			// also play humiliation on target
			if (G_AwardHuman(self))
			{
				self->client->ps.persistant[PERS_PLAYEREVENTS] ^= PLAYEREVENT_GAUNTLETREWARD;
			}
		}

		// check for two kills in a short amount of time
		// if this is close enough to the last kill, give a reward sound
		if (!AWARD_STREAKS_ON && level.time - attacker->client->lastKillTime < CARNAGE_REWARD_TIME && G_AwardHuman(attacker))
		{
			// play excellent on player
			attacker->client->ps.persistant[PERS_EXCELLENT_COUNT]++;

			// add the sprite over the player's head
			/*attacker->client->ps.eFlags &= ~(EF_AWARD_IMPRESSIVE | EF_AWARD_EXCELLENT | EF_AWARD_GAUNTLET | EF_AWARD_ASSIST | EF_AWARD_DEFEND | EF_AWARD_CAP);
			attacker->client->ps.eFlags |= EF_AWARD_EXCELLENT;*/
			attacker->client->rewardTime = level.time + REWARD_SPRITE_TIME;
		}
		attacker->client->lastKillTime = level.time;
	}
	else
	{
		AddScore(self, -1);
	}

	// if client is in a nodrop area, don't drop anything
	const int contents = gi.pointcontents(self->currentOrigin, -1);

	if (!holding_saber
		&& !(contents & CONTENTS_NODROP)
		&& means_of_death != MOD_SNIPER
		&& (!self->client || self->client->NPC_class != CLASS_GALAKMECH))
	{
		TossClientItems(self);
	}

	if (means_of_death == MOD_SNIPER)
	{
		//I was disintegrated
		if (self->message)
		{
			//I was holding a key
			//drop the key
			G_DropKey(self);
		}
	}

	if (holding_saber)
	{
		//never drop a lightsaber!
		if (self->client->ps.SaberActive())
		{
			self->client->ps.SaberDeactivate();
			G_SoundIndexOnEnt(self, CHAN_AUTO, self->client->ps.saber[0].soundOff);
		}
	}
	else if (self->s.weapon != WP_BRYAR_PISTOL && self->s.weapon != WP_SBD_PISTOL && self->s.weapon != WP_WRIST_BLASTER && self->s.weapon != WP_DROIDEKA)
	{
		//since player can't pick up bryar pistols, never drop those
		self->s.weapon = WP_NONE;
		G_RemoveWeaponModels(self);
	}

	self->s.powerups &= ~PW_REMOVE_AT_DEATH; //removes everything but electricity and force push

	if (!self->s.number)
	{
		//player
		self->contents = CONTENTS_CORPSE;
		self->maxs[2] = -8;
	}
	self->clipmask &= ~(CONTENTS_MONSTERCLIP | CONTENTS_BOTCLIP); //so dead NPC can fly off ledges

	//FACING==========================================================
	if (attacker && self->s.number == 0)
	{
		self->client->ps.stats[STAT_DEAD_YAW] = AngleNormalize180(self->client->ps.viewangles[YAW]);
	}
	self->currentAngles[PITCH] = 0;
	self->currentAngles[ROLL] = 0;
	if (self->NPC)
	{
		self->NPC->desiredYaw = 0;
		self->NPC->desiredPitch = 0;
		self->NPC->confusionTime = 0;
		self->NPC->charmedTime = 0;
		self->NPC->insanityTime = 0;
		self->NPC->darkCharmedTime = 0;
		if (self->ghoul2.size())
		{
			if (self->chestBolt != -1)
			{
				G_StopEffect("force/rage2", self->playerModel, self->chestBolt, self->s.number);
			}
			if (self->headBolt != -1)
			{
				G_StopEffect("force/confusion", self->playerModel, self->headBolt, self->s.number);
			}
			WP_StopForceHealEffects(self);
		}
	}
	self->client->ps.stasisTime = 0;
	self->client->ps.stasisJediTime = 0;
	self->client->ps.darkStasisTime = 0;
	VectorCopy(self->currentAngles, self->client->ps.viewangles);
	//Make sure the jetpack is turned off.
	Jetpack_Off(self);
	self->client->isHacking = 0;
	self->client->ps.hackingTime = 0;
	//FACING==========================================================
	if (player && player->client && player->client->ps.viewEntity == self->s.number)
	{
		//I was the player's viewentity and I died, kick him back to his normal view
		G_ClearViewEntity(player);
	}
	else if (!self->s.number && self->client->ps.viewEntity > 0 && self->client->ps.viewEntity < ENTITYNUM_NONE)
	{
		G_ClearViewEntity(self);
	}
	// 2026-11-10 (audit, harmless): removed a second copy of the else if above (it could never run)

	self->s.loopSound = 0;

	// remove powerups
	memset(self->client->ps.powerups, 0, sizeof self->client->ps.powerups);

	if (self->client->ps.eFlags & EF_HELD_BY_RANCOR
		|| self->client->ps.eFlags & EF_HELD_BY_SAND_CREATURE
		|| self->client->ps.eFlags & EF_HELD_BY_WAMPA)
	{
		//do nothing special here
	}
	else if (self->client->NPC_class == CLASS_MARK1)
	{
		Mark1_die(self, inflictor, attacker, damage, means_of_death, dflags, hit_loc);
	}
	else if (self->client->NPC_class == CLASS_INTERROGATOR)
	{
		Interrogator_die(self, inflictor, attacker, damage, means_of_death, dflags, hit_loc);
	}
	else if (self->client->NPC_class == CLASS_GALAKMECH)
	{
		//FIXME: need keyframed explosions?
		NPC_SetAnim(self, SETANIM_BOTH, BOTH_DEATH1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		G_AddEvent(self, Q_irand(EV_DEATH1, EV_DEATH3), self->health);
	}
	else if (self->client->NPC_class == CLASS_ATST)
	{
		//FIXME: need keyframed explosions
		if (!self->s.number)
		{
			G_DrivableATSTDie(self);
		}
		anim = PM_PickAnim(self, BOTH_DEATH1, BOTH_DEATH25); //initialize to good data
		if (anim != -1)
		{
			NPC_SetAnim(self, SETANIM_BOTH, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
	}
	else if (self->s.number && self->message && means_of_death != MOD_SNIPER)
	{
		//imp with a key on his arm
		//pick a death anim that leaves key visible
		switch (Q_irand(0, 3))
		{
		case 0:
			anim = BOTH_DEATH4;
			break;
		case 1:
			anim = BOTH_DEATH21;
			break;
		case 2:
			anim = BOTH_DEATH17;
			break;
		case 3:
		default:
			anim = BOTH_DEATH18;
			break;
		}
		//FIXME: verify we have this anim?
		NPC_SetAnim(self, SETANIM_BOTH, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		if (means_of_death == MOD_KNOCKOUT || means_of_death == MOD_MELEE)
		{
			G_AddEvent(self, EV_JUMP, 0);
		}
		else if (means_of_death == MOD_FORCE_DRAIN)
		{
			G_AddEvent(self, EV_WATER_DROWN, 0);
		}
		else if (means_of_death == MOD_GAS)
		{
			G_AddEvent(self, EV_WATER_DROWN, 0);
		}
		else
		{
			G_AddEvent(self, Q_irand(EV_DEATH1, EV_DEATH3), self->health);
		}
	}
	else if (means_of_death == MOD_FALLING || self->client->ps.legsAnim == BOTH_FALLDEATH1INAIR && self->client->ps.
		torsoAnim == BOTH_FALLDEATH1INAIR || self->client->ps.legsAnim == BOTH_FALLDEATH1 && self->client->ps.
		torsoAnim == BOTH_FALLDEATH1)
	{
		//FIXME: no good way to predict you're going to fall to your death... need falling bushes/triggers?
		if (self->client->ps.groundEntityNum == ENTITYNUM_NONE //in the air
			&& self->client->ps.velocity[2] < 0 //falling
			&& self->client->ps.legsAnim != BOTH_FALLDEATH1INAIR //not already in falling loop
			&& self->client->ps.torsoAnim != BOTH_FALLDEATH1INAIR) //not already in falling loop
		{
			NPC_SetAnim(self, SETANIM_BOTH, BOTH_FALLDEATH1INAIR, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			if (!self->NPC)
			{
				G_SoundOnEnt(self, CHAN_VOICE, "*falling1.wav"); //CHAN_VOICE_ATTEN
			}
			else if (!(self->NPC->aiFlags & NPCAI_DIE_ON_IMPACT))
			{
				G_SoundOnEnt(self, CHAN_VOICE, "*falling1.wav"); //CHAN_VOICE_ATTEN
				//so we don't do this again
				self->NPC->aiFlags |= NPCAI_DIE_ON_IMPACT;
				self->client->ps.friction = 1;
			}
		}
		else
		{
			int death_anim = BOTH_FALLDEATH1LAND;
			if (PM_InOnGroundAnim(&self->client->ps))
			{
				if (AngleNormalize180(self->client->renderInfo.torsoAngles[PITCH]) < 0)
				{
					death_anim = BOTH_DEATH_LYING_UP; //# Death anim when lying on back
				}
				else
				{
					death_anim = BOTH_DEATH_LYING_DN; //# Death anim when lying on front
				}
			}
			else if (PM_InKnockDown(&self->client->ps))
			{
				if (AngleNormalize180(self->client->renderInfo.torsoAngles[PITCH]) < 0)
				{
					death_anim = BOTH_DEATH_FALLING_UP; //# Death anim when falling on back
				}
				else
				{
					death_anim = BOTH_DEATH_FALLING_DN; //# Death anim when falling on face
				}
			}
			NPC_SetAnim(self, SETANIM_BOTH, death_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			//HMM: check for nodrop?
			G_SoundOnEnt(self, CHAN_BODY, "sound/player/fallsplat.wav");
			if (gi.VoiceVolume[self->s.number]
				&& self->NPC && self->NPC->aiFlags & NPCAI_DIE_ON_IMPACT)
			{
				//I was talking, so cut it off... with a jump sound?
				G_SoundOnEnt(self, CHAN_VOICE_ATTEN, "*pain100.wav");
			}
		}
	}
	else
	{
		// normal death
		anim = G_CheckSpecialDeathAnim(self);
		if (anim == -1)
		{
			if (PM_InOnGroundAnim(&self->client->ps) && PM_HasAnimation(self, BOTH_LYINGDEATH1))
			{
				//on ground, need different death anim
				anim = BOTH_LYINGDEATH1;
			}
			else if (means_of_death == MOD_TRIGGER_HURT && self->s.powerups & 1 << PW_SHOCKED)
			{
				//electrocuted
				anim = BOTH_DEATH17;
			}
			else if (means_of_death == MOD_WATER || means_of_death == MOD_GAS || means_of_death == MOD_FORCE_DRAIN)
			{
				//drowned
				anim = BOTH_DEATH17;
			}
			else if (means_of_death != MOD_SNIPER //disintegrates
				&& means_of_death != MOD_CONC_ALT) //does its own death throw
			{
				cliff_fall = G_CheckLedgeDive(self, 128, self->client->ps.velocity, qtrue, qfalse);
				if (cliff_fall == 2)
				{
					if (!FlyingCreature(self) && g_gravity->value > 0)
					{
						if (!self->NPC)
						{
							G_SoundOnEnt(self, CHAN_VOICE, "*falling1.wav"); //CHAN_VOICE_ATTEN
						}
						else if (!(self->NPC->aiFlags & NPCAI_DIE_ON_IMPACT))
						{
							G_SoundOnEnt(self, CHAN_VOICE, "*falling1.wav"); //CHAN_VOICE_ATTEN
							self->NPC->aiFlags |= NPCAI_DIE_ON_IMPACT;
							self->client->ps.friction = 0;
						}
					}
				}
				if (self->client->ps.pm_time > 0 && self->client->ps.pm_flags & PMF_TIME_KNOCKBACK && self->client->ps.
					velocity[2] > 0)
				{
					vec3_t throwdir = {}, forward = {};

					AngleVectors(self->currentAngles, forward, nullptr, nullptr);
					const float thrown = VectorNormalize2(self->client->ps.velocity, throwdir);
					const float dot = DotProduct(forward, throwdir);
					if (thrown > 100)
					{
						if (dot > 0.3)
						{
							//falling forward
							if (cliff_fall == 2 && PM_HasAnimation(self, BOTH_FALLDEATH1))
							{
								anim = BOTH_FALLDEATH1;
							}
							else
							{
								switch (Q_irand(0, 7))
								{
								case 0:
								case 1:
									anim = BOTH_DEATH4;
									break;
								case 2:
									anim = BOTH_DEATH16;
									break;
								case 3:
								case 4:
								case 5:
									anim = BOTH_DEATH5;
									break;
								case 6:
									anim = BOTH_DEATH8;
									break;
								case 7:
									anim = BOTH_DEATH14;
									break;
								default:;
								}
								if (PM_HasAnimation(self, anim))
								{
									self->client->ps.gravity *= 0.8;
									self->client->ps.friction = 0;
									if (self->client->ps.velocity[2] > 0 && self->client->ps.velocity[2] < 100)
									{
										self->client->ps.velocity[2] = 100;
									}
								}
								else
								{
									anim = -1;
								}
							}
						}
						else if (dot < -0.3)
						{
							if (thrown >= 250 && !Q_irand(0, 3))
							{
								if (Q_irand(0, 1))
								{
									anim = BOTH_DEATHBACKWARD1;
								}
								else
								{
									anim = BOTH_DEATHBACKWARD2;
								}
							}
							else
							{
								switch (Q_irand(0, 7))
								{
								case 0:
								case 1:
									anim = BOTH_DEATH1;
									break;
								case 2:
								case 3:
									anim = BOTH_DEATH2;
									break;
								case 4:
								case 5:
									anim = BOTH_DEATH22;
									break;
								case 6:
								case 7:
									anim = BOTH_DEATH23;
									break;
								default:;
								}
							}
							if (PM_HasAnimation(self, anim))
							{
								self->client->ps.gravity *= 0.8;
								self->client->ps.friction = 0;
								if (self->client->ps.velocity[2] > 0 && self->client->ps.velocity[2] < 100)
								{
									self->client->ps.velocity[2] = 100;
								}
							}
							else
							{
								anim = -1;
							}
						}
						else
						{
							//falling to one of the sides
							if (cliff_fall == 2 && PM_HasAnimation(self, BOTH_FALLDEATH1))
							{
								anim = BOTH_FALLDEATH1;
								if (self->client->ps.velocity[2] > 0 && self->client->ps.velocity[2] < 100)
								{
									self->client->ps.velocity[2] = 100;
								}
							}
						}
					}
				}
			}
		}
		else
		{
			special_anim = qtrue;
		}

		if (anim == -1)
		{
			if (means_of_death == MOD_ELECTROCUTE
				|| means_of_death == MOD_CRUSH && self->s.eFlags & EF_FORCE_GRIPPED
				|| means_of_death == MOD_FORCE_DRAIN && self->s.eFlags & EF_FORCE_DRAINED)
			{
				//electrocuted or choked to death
				anim = BOTH_DEATH17;
			}
			else
			{
				anim = G_PickDeathAnim(self, self->pos1, damage, hit_loc);
			}
		}
		if (anim == -1)
		{
			anim = PM_PickAnim(self, BOTH_DEATH1, BOTH_DEATH25); //initialize to good data
			//TEMP HACK: these spinny deaths should happen less often
			if ((anim == BOTH_DEATH8 || anim == BOTH_DEATH14) && Q_irand(0, 1))
			{
				anim = PM_PickAnim(self, BOTH_DEATH1, BOTH_DEATH25); //initialize to good data
			}
		}
		else if (!PM_HasAnimation(self, anim))
		{
			//crap, still missing an anim, so pick one that we do have
			anim = PM_PickAnim(self, BOTH_DEATH1, BOTH_DEATH25); //initialize to good data
		}

		if (means_of_death == MOD_KNOCKOUT)
		{
			//FIXME: knock-out sound, and don't remove me
			G_AddEvent(self, EV_JUMP, 0);
			G_UseTargets2(self, self, self->target2);
			G_AlertTeam(self, attacker, 512, 32);
			if (self->NPC)
			{
				//stick around for a while
				self->NPC->timeOfDeath = level.time + 10000;
			}
		}
		else if (means_of_death == MOD_GAS || means_of_death == MOD_FORCE_DRAIN)
		{
			G_AddEvent(self, EV_WATER_DROWN, 0);
			G_AlertTeam(self, attacker, 512, 32);
			if (self->NPC)
			{
				//stick around for a while
				self->NPC->timeOfDeath = level.time + 10000;
			}
		}
		else if (means_of_death == MOD_SNIPER)
		{
			vec3_t spot = {};

			VectorCopy(self->currentOrigin, spot);

			self->flags |= FL_DISINTEGRATED;
			self->svFlags |= SVF_BROADCAST;
			gentity_t* tent = G_TempEntity(spot, EV_DISINTEGRATION);
			tent->s.eventParm = PW_DISRUPTION;
			tent->svFlags |= SVF_BROADCAST;
			tent->owner = self;

			G_AlertTeam(self, attacker, 512, 88);

			if (self->playerModel >= 0)
			{
				// don't let 'em animate
				gi.G2API_PauseBoneAnimIndex(&self->ghoul2[self->playerModel], self->rootBone, cg.time);
				gi.G2API_PauseBoneAnimIndex(&self->ghoul2[self->playerModel], self->motionBone, cg.time);
				gi.G2API_PauseBoneAnimIndex(&self->ghoul2[self->playerModel], self->lowerLumbarBone, cg.time);
				anim = -1;
			}

			//not solid anymore
			self->contents = 0;
			self->maxs[2] = -8;

			if (self->NPC)
			{
				//need to pad deathtime some to stick around long enough for death effect to play
				self->NPC->timeOfDeath = level.time + 2000;
			}
		}
		else
		{
			if (hit_loc == HL_HEAD
				&& !(dflags & DAMAGE_RADIUS)
				&& means_of_death != MOD_REPEATER_ALT
				&& means_of_death != MOD_FLECHETTE_ALT
				&& means_of_death != MOD_ROCKET
				&& means_of_death != MOD_ROCKET_ALT
				&& means_of_death != MOD_CONC
				&& means_of_death != MOD_THERMAL
				&& means_of_death != MOD_THERMAL_ALT
				&& means_of_death != MOD_DETPACK
				&& means_of_death != MOD_LASERTRIP
				&& means_of_death != MOD_LASERTRIP_ALT
				&& means_of_death != MOD_EXPLOSIVE
				&& means_of_death != MOD_EXPLOSIVE_SPLASH
				&& means_of_death != MOD_DESTRUCTION)
			{
				//no sound when killed by headshot (explosions don't count)
				G_AlertTeam(self, attacker, 512, 0);
				if (gi.VoiceVolume[self->s.number])
				{
					//I was talking, so cut it off... with a jump sound?
					G_SoundOnEnt(self, CHAN_VOICE, "*jump1.wav");
				}
			}
			else
			{
				if (self->client->ps.eFlags & EF_FORCE_GRIPPED || self->client->ps.eFlags & EF_FORCE_DRAINED || self->
					client->ps.eFlags & EF_FORCE_GRASPED)
				{
					//killed while gripped - no loud scream
					G_AlertTeam(self, attacker, 512, 32);
				}
				else if (cliff_fall != 2)
				{
					if (means_of_death == MOD_KNOCKOUT || means_of_death == MOD_MELEE)
					{
						G_AddEvent(self, EV_JUMP, 0);
					}
					else if (means_of_death == MOD_GAS || means_of_death == MOD_FORCE_DRAIN)
					{
						G_AddEvent(self, EV_WATER_DROWN, 0);
					}
					else
					{
						G_AddEvent(self, Q_irand(EV_DEATH1, EV_DEATH3), self->health);
					}
					G_DeathAlert(self, attacker);
				}
				else
				{
					//screaming death is louder
					G_AlertTeam(self, attacker, 512, 1024);
				}
			}
		}

		if (attacker && attacker->s.number == 0)
		{
			//killed by player
			AddSightEvent(attacker, self->currentOrigin, 384, AEL_DISCOVERED, 10);
		}

		if (anim >= 0 && self->waterlevel >= 2)
		{	// dying in water: BOTH_DEATH19, then float and ragdoll (PM_WaterDeathFrame) (DH 2026-10-25)
			anim = BOTH_DEATH19;
		}
		if (anim >= 0) //can be -1 if it fails, -2 if it's already in a death anim
		{
			NPC_SetAnim(self, SETANIM_BOTH, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
	}

	//do any dismemberment if there's any to do...
	// an own skeleton (SBD, droids, creatures) never gets DAMAGE_DISMEMBER from the saber code (no humanoid hit
	// surfaces), so a killing saber blow on one always goes to the saber cut (DH 2026-10-31)
	// not a wampa / rancor that died holding a victim: it only loses the arm (G_Damage), not also the upper body here
	// (MD 9 cce9d21) ... and with Saber Slice on every killing saber blow does: at saber damage Low the blow carries
	// DAMAGE_DISMEMBER only when the classic limb test passed (see G_DoDismemberment)
	if (self != s_noSliceDying
		&& (dflags & DAMAGE_DISMEMBER || (means_of_death == MOD_SABER && (!g_standard_humanoid(self) || G_SaberSliceNoHitSurfaces(self)
			|| (g_dismemberment->integer > 0 && G_SaberSliceCvar()->integer))))
		&& G_DoDismemberment(self, self->pos1, means_of_death, hit_loc)
		&& !special_anim)
	{
		//we did dismemberment and our death anim is okay to override
		if (hit_loc == HL_HAND_RT && self->locationDamage[hit_loc] >= Q3_INFINITE && cliff_fall != 2 && self->client->ps
			.
			groundEntityNum != ENTITYNUM_NONE)
		{
			//just lost our right hand and we're on the ground, use the special anim
			NPC_SetAnim(self, SETANIM_BOTH, BOTH_RIGHTHANDCHOPPEDOFF, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
	}

	if (gun_shot == GUN_SHOT_BODY && !NPC_IsNotDismemberable(self))
	{
		GibEntity(self);
		G_DoGunDismemberment(self, self->pos1, means_of_death, hit_loc, qtrue);
	}
	else if (gun_shot == GUN_SHOT_HEAD && !NPC_IsNotDismemberable(self))
	{
		GibEntity_Headshot(self);
		G_DoGunDismemberment(self, self->pos1, means_of_death, hit_loc, qtrue);
	}
	else if (gun_shot == GUN_SHOT_ARMS && !NPC_IsNotDismemberable(self))
	{
		// a pistol: an arm or a hand at the most, no gibs
		s_gun_arms_only = qtrue;
		G_DoGunDismemberment(self, self->pos1, means_of_death, hit_loc, qtrue);
		s_gun_arms_only = qfalse;
		self->client->noHead = qfalse;
	}
	else
	{
		self->client->noHead = qfalse;
	}

	// don't allow player to respawn for a few seconds
	self->client->respawnTime = level.time + 2000;

	// rww - RAGDOLL_BEGIN
	if (g_broadsword->integer && !G_RagDollDisallowedClass(self->client->NPC_class))
	{
		// Clear anim timers so ragdoll can take over
		if (self->client != NULL &&
			(self->NPC == NULL || !g_standard_humanoid(self)))
		{
			PM_SetLegsAnimTimer(self, &self->client->ps.legsAnimTimer, -1);
			PM_SetTorsoAnimTimer(self, &self->client->ps.torsoAnimTimer, -1);
		}

		// ------------------------------------------------------------
		// NEW: Attempt to start ragdoll (server‑side authoritative)
		// ------------------------------------------------------------
		{
			vec3_t forcedAngles = {};
			VectorCopy(self->client->ps.viewangles, forcedAngles);

			if (G_RagDoll(self, forcedAngles) == qtrue)
			{
#ifdef _DEBUG
				//Com_Printf("Debug: Ragdoll started for %s\n", self->NPC_type);
#endif
			}
		}
	}
	else
	{
		// Not allowed to ragdoll: still clear timers so death anim plays correctly
		if (self->client != NULL)
		{
			PM_SetLegsAnimTimer(self, &self->client->ps.legsAnimTimer, -1);
			PM_SetTorsoAnimTimer(self, &self->client->ps.torsoAnimTimer, -1);
		}
	}
	// rww - RAGDOLL_END

	//Flying creatures should drop when killed
	//FIXME: This may screw up certain things that expect to float even while dead <?>
	self->svFlags &= ~SVF_CUSTOM_GRAVITY;

	self->client->ps.pm_type = PM_DEAD;
	self->client->ps.pm_flags &= ~PMF_STUCK_TO_WALL;
	//need to update STAT_HEALTH here because ClientThink_real for self may happen before STAT_HEALTH is updated from self->health and pmove will stomp death anim with a move anim
	self->client->ps.stats[STAT_HEALTH] = self->health;

	if (self->NPC)
	{
		//If an NPC, make sure we start running our scripts again- this gets set to infinite while we fall to our deaths
		self->NPC->nextBStateThink = level.time;
	}

	if (G_ActivateBehavior(self, BSET_DEATH))
	{
		death_script = qtrue;
	}

	if (self->NPC && self->NPC->scriptFlags & SCF_FFDEATH)
	{
		if (G_ActivateBehavior(self, BSET_FFDEATH))
		{
			//FIXME: should running this preclude running the normal deathscript?
			death_script = qtrue;
		}
		G_UseTargets2(self, self, self->target4);
	}

	if (!death_script && !(self->svFlags & SVF_KILLED_SELF))
	{
		//Should no longer run scripts
		//WARNING!!! DO NOT DO THIS WHILE RUNNING A SCRIPT, ICARUS WILL HANDLE IT, but it's bad
		Quake3Game()->FreeEntity(self);
	}

	// Free up any timers we may have on us.
	TIMER_Clear(self->s.number);

	// Set pending objectives to failed
	OBJ_SetPendingObjectives(self);

	gi.linkentity(self);

	self->bounceCount = -1; // This is a cheap hack for optimizing the pointcontents check in deadthink
	if (self->NPC)
	{
		self->NPC->timeOfDeath = level.time; //this will change - used for debouncing post-death events
		self->s.time = level.time; //this will not chage- this is actual time of death
	}

	// Start any necessary death fx for this entity
	// DH 2026-12-02 (MD9 PR #27): a protocol droid, an astromech, a gonk or a mouse droid that dies by a saber CUT does
	// not explode on top of it - the explosion went off right on the droid and hid the cut, and the two halves lie
	// there (the slice has its own sparks and hot cut faces). g_droidCutStays 0 = as before.
	{
		static cvar_t* droid_cut_stays = nullptr;
		if (!droid_cut_stays)
		{
			droid_cut_stays = gi.cvar("g_droidCutStays", "1", CVAR_ARCHIVE);
		}
		const class_t droid_class = self->client->NPC_class;
		if (!G_ForceCrushed(self) // (a crushed droid is a wreck, 2026-12-23)
			&& !(droid_cut_stays->integer && self->saberSliceCount > 0
			&& (droid_class == CLASS_PROTOCOL || droid_class == CLASS_R2D2 || droid_class == CLASS_R5D2 || droid_class == CLASS_GONK
				|| droid_class == CLASS_MOUSE)))
		{
			DeathFX(self);
		}
	}

	// SJE probe wreck: the probe's own body goes behind its explosion, its burnt wreck model lies on the floor
	// (DH 2026-11-16: the intact body stayed floating above its wreck while the player looked at it). Hidden and
	// not solid now; DeadThink frees a hidden body once no death script runs. A probe that holds a key stays.
	if (self->client->NPC_class == CLASS_PROBE && !self->message && !G_ForceCrushed(self))
	{
		self->takedamage = qfalse;
		self->client->ps.eFlags |= EF_NODRAW;
		self->s.eFlags |= EF_NODRAW;
		self->contents = 0;
		gi.linkentity(self);
	}
}
#else
qboolean G_SaberSliceHitPending(const gentity_t* victim);

extern qboolean in_camera;
extern qboolean G_MissionFastSkip(void); // g_ICARUScb.c
extern vmCvar_t d_slowmodeath;
extern vmCvar_t d_slowmoaction;

typedef struct
{
	qboolean active;
	int kind;
	int focus;
	int start;
	int length;
	int flags;
	float scale;
	float effectTime;
	float setScale;
	int setReal;
} gMatrixEffect_t;

static gMatrixEffect_t g_matrixEffect;

qboolean G_SlowMoPlayer(const gentity_t* ent)
{
	return ent && ent->client && ent->s.number >= 0 && ent->s.number < MAX_CLIENTS
		&& !(ent->r.svFlags & SVF_BOT) ? qtrue : qfalse;
}

extern qboolean G_MissionSolo(void); // g_ICARUScb.c
extern void G_MissionSlowMotionThink(void);

static qboolean G_MatrixEffectAllowed(void)
{
	char buf[32];

	trap->Cvar_VariableStringBuffer("timescale", buf, sizeof buf);
	if (g_matrixEffect.active || atof(buf) != 1.0f || in_camera || G_MissionFastSkip() || gDoSlowMoDuel
		|| level.intermissiontime)
	{
		return qfalse;
	}
	return G_MissionSolo(); // (2026-12-24, dennis) slow motion only in a SOLO mission, in no other game
}

static float G_MatrixRampScale(const int total, const int frame, const float effect_time, const qboolean multi_spin)
{
	const float step = frame / 8.0f;
	float real = 0.0f;

	for (int i = 0; i < 8; i++)
	{
		const float t = total + (i + 0.5f) * step;
		const float e = multi_spin ? fmodf(t, effect_time) : t;
		float s = e / effect_time;
		if (s < 0.01f)
		{
			s = 0.01f;
		}
		real += step / s;
	}
	const float scale = real > 0.0f ? frame / real : 1.0f;
	return scale < 0.01f ? 0.01f : scale > 1.0f ? 1.0f : scale;
}

void G_ResetMatrixEffect(void)
{
	if (g_matrixEffect.active)
	{
		trap->Cvar_Set("timescale", "1");
	}
	memset(&g_matrixEffect, 0, sizeof g_matrixEffect);
}

void G_StopMatrixEffect(void)
{
	if (!g_matrixEffect.active)
	{
		return;
	}
	g_matrixEffect.active = qfalse;
	trap->Cvar_Set("timescale", "1");
	gentity_t* te = G_TempEntity(vec3_origin, EV_MATRIX_EFFECT);
	te->r.svFlags |= SVF_BROADCAST;
	te->s.otherEntityNum = ENTITYNUM_NONE;
	te->s.time2 = 0;
}

void G_StopMatrixEffectFor(const gentity_t* ent)
{
	if (ent && g_matrixEffect.active && g_matrixEffect.focus == ent->s.number)
	{
		G_StopMatrixEffect();
	}
}

void G_RunMatrixEffect(void)
{
	G_MissionSlowMotionThink(); // (a script's slow motion)
	if (!g_matrixEffect.active)
	{
		return;
	}
	const gentity_t* focus = &g_entities[g_matrixEffect.focus];
	const int total = level.time - g_matrixEffect.start;
	qboolean stop = total > g_matrixEffect.length || in_camera || !G_MissionSolo() || G_MissionFastSkip() || level.intermissiontime
		|| !focus->inuse ? qtrue : qfalse;

	if (!stop && g_matrixEffect.flags & MEF_HIT_GROUND_STOP && focus->client)
	{
		if (focus->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			stop = qtrue;
		}
		else if (focus->client->NPC_class == CLASS_VEHICLE && focus->m_pVehicle
			&& !(focus->m_pVehicle->m_ulFlags & VEH_FLYING))
		{
			stop = qtrue;
		}
	}
	if (!stop && g_matrixEffect.flags & MEF_LOOK_AT_ENEMY && (!focus->lastEnemy || !focus->lastEnemy->inuse))
	{
		stop = qtrue;
	}
	if (stop)
	{
		G_StopMatrixEffect();
		return;
	}

	float scale;
	if (g_matrixEffect.scale)
	{
		scale = g_matrixEffect.scale;
	}
	else if (!(g_matrixEffect.flags & MEF_NO_TIMESCALE))
	{
		static const float steps[] = { 0.01f, 0.02f, 0.03f, 0.05f, 0.07f, 0.1f, 0.15f, 0.2f, 0.25f, 0.3f,
			0.4f, 0.5f, 0.6f, 0.7f, 0.8f, 0.9f, 1.0f };
		int frame = level.time - level.previousTime;
		if (frame <= 0)
		{
			frame = 50;
		}
		const float ramp = G_MatrixRampScale(total, frame, g_matrixEffect.effectTime,
			g_matrixEffect.flags & MEF_MULTI_SPIN ? qtrue : qfalse);
		scale = steps[0];
		for (int i = 1; i < (int)ARRAY_LEN(steps); i++)
		{
			if (fabsf(logf(steps[i] / ramp)) < fabsf(logf(scale / ramp)))
			{
				scale = steps[i];
			}
		}
	}
	else
	{
		return;
	}
	const int now = trap->Milliseconds();
	if (scale != g_matrixEffect.setScale && (!g_matrixEffect.setReal || now - g_matrixEffect.setReal >= 150))
	{
		g_matrixEffect.setScale = scale;
		g_matrixEffect.setReal = now;
		trap->Cvar_Set("timescale", va("%4.2f", scale));
	}
}

static void G_StartSlowMotion(const gentity_t* ent, const int kind, const int me_flags, const int length,
	const float time_scale, const int spin_time)
{
	if (!ent || !ent->inuse || !G_MatrixEffectAllowed())
	{
		return;
	}
	float effect_time = kind == MATRIX_KIND_MATRIX ? 1000.0f : kind == MATRIX_KIND_STASIS ? 25.0f : 100.0f;
	if (me_flags & MEF_MULTI_SPIN)
	{
		if (spin_time > 0)
		{
			effect_time = spin_time;
		}
	}
	else if (length && length != effect_time)
	{
		effect_time = length;
	}

	g_matrixEffect.active = qtrue;
	g_matrixEffect.kind = kind;
	g_matrixEffect.focus = ent->s.number;
	g_matrixEffect.start = level.time;
	g_matrixEffect.length = length;
	g_matrixEffect.flags = me_flags;
	g_matrixEffect.scale = time_scale;
	g_matrixEffect.effectTime = effect_time;
	g_matrixEffect.setScale = 1.0f;
	g_matrixEffect.setReal = 0;

	vec3_t origin;
	VectorCopy(ent->r.currentOrigin, origin);
	gentity_t* te = G_TempEntity(origin, EV_MATRIX_EFFECT);
	te->r.svFlags |= SVF_BROADCAST;
	te->s.otherEntityNum = ent->s.number;
	te->s.otherentityNum2 = ent->lastEnemy && ent->lastEnemy->inuse ? ent->lastEnemy->s.number : ENTITYNUM_NONE;
	te->s.time = level.time;
	te->s.time2 = length;
	te->s.generic1 = kind;
	te->s.angles2[0] = time_scale;
	te->s.angles2[1] = effect_time;
	te->s.angles2[2] = (float)me_flags;

	G_RunMatrixEffect();
}

void G_StartMatrixEffect(const gentity_t* ent, const int me_flags, const int length, const float time_scale,
	const int spin_time)
{
	G_StartSlowMotion(ent, MATRIX_KIND_MATRIX, me_flags, length, time_scale, spin_time);
}

void G_StartStasisEffect_FORCE_LEVEL_1(const gentity_t* ent, const int me_flags, const int length,
	const float time_scale, const int spin_time)
{
	G_StartSlowMotion(ent, MATRIX_KIND_STASIS, me_flags, length, time_scale, spin_time);
}

void G_StartStasisEffect_FORCE_LEVEL_2(const gentity_t* ent, const int me_flags, const int length,
	const float time_scale, const int spin_time)
{
	G_StartSlowMotion(ent, MATRIX_KIND_STASIS_LONG, me_flags, length, time_scale, spin_time);
}

static void G_DeathSlowMotion(const gentity_t* self, const gentity_t* attacker, const int means_of_death,
	const qboolean holding_saber)
{
	if (!d_slowmodeath.integer || !self->client)
	{
		return;
	}
	if (G_SlowMoPlayer(self))
	{
		if (means_of_death == MOD_FALLING && self->client->ps.groundEntityNum == ENTITYNUM_NONE)
		{
			G_StartMatrixEffect(self, MEF_NO_VERTBOB | MEF_HIT_GROUND_STOP | MEF_MULTI_SPIN, 10000, 0.25f, 0);
		}
		else if (means_of_death != MOD_CRUSH)
		{
			G_StartMatrixEffect(self, 0, 1000, 0.0f, 0);
		}
		return;
	}
	if (G_SlowMoPlayer(attacker) && holding_saber)
	{
		G_StartMatrixEffect(self, 0, 1000, 0.0f, 0);
	}
}
void G_Damage(gentity_t* targ, gentity_t* inflictor, gentity_t* attacker, vec3_t dir, vec3_t point, int damage, int dflags, int mod);
void G_CheckForDismemberment(gentity_t* ent, const gentity_t* enemy, vec3_t point, const int damage);

void player_die(gentity_t* self, const gentity_t* inflictor, gentity_t* attacker, const int damage, const int means_of_death)
{
	G_DynDiffDeath(self, attacker); // g_dynamicDifficulty (2026-11-22)
	const int gun_shot = s_die_gun_shot;
	s_die_gun_shot = GUN_SHOT_NONE;
	int killer = 0;
	int i = 0;
	char* killer_name = NULL, * obit = NULL;
	qboolean death_script = qfalse;
	char buf[512] = { 0 };

	if (!self->client)
	{
		return; // only clients die here: self->client is used unchecked all through
	}

	if (self->client->hook)
	{
		// free it!
		Weapon_HookFree(self->client->hook);
	}

	if (self->client->stun)
	{
		// free it!
		Weapon_StunFree(self->client->stun);
	}

	if (attacker->NPC && attacker->client->NPC_class == CLASS_SEEKER && means_of_death == MOD_SEEKER)
	{
		//attacker was a player's seeker item
		if (attacker->client->leader //has leader
			&& attacker->client->leader->client //leader is a client
			&& attacker->client->leader->client->remote == attacker) //has us as their remote.
		{
			//item has valid parent, make them the true attacker
			attacker = attacker->client->leader;
		}
	}

	if (self->client->ps.pm_type == PM_DEAD)
	{
		return;
	}

	if (level.intermissiontime)
	{
		return;
	}

	if (!attacker)
		return;

	G_Shop_Died(self, attacker); // the shop (2026-10-31, g_pazaak.c): credits for a player's kills, the loss when a player dies

	//check player stuff
	g_dontFrickinCheck = qfalse;

	if (level.gametype == GT_SINGLE_PLAYER && g_lms.integer == 1)
	{
		gentity_t* murderer = &g_entities[self->client->ps.otherKiller];
		murderer->liveExp++;
		if (murderer->liveExp >= g_liveExp.integer)
		{
			murderer->lives++;
			murderer->liveExp = 0;
#ifdef _DEBUG
			trap->Print("You now have %i lives.", murderer->lives);
#endif
		}
	}

	if (level.gametype == GT_POWERDUEL)
	{
		//don't want to wait til later in the frame if this is the case
		CheckExitRules();

		if (level.intermissiontime)
		{
			return;
		}
	}

	if (self->s.eType == ET_NPC &&
		self->s.NPC_class == CLASS_VEHICLE &&
		self->m_pVehicle &&
		!self->m_pVehicle->m_pVehicleInfo->explosionDelay &&
		(self->m_pVehicle->m_pPilot || self->m_pVehicle->m_iNumPassengers > 0 || self->m_pVehicle->m_pDroidUnit))
	{
		//kill everyone on board in the name of the attacker... if the vehicle has no death delay
		gentity_t* murderer = NULL;
		gentity_t* kill_ent = NULL;

		if (self->client->ps.otherKillerTime >= level.time)
		{
			//use the last attacker
			murderer = &g_entities[self->client->ps.otherKiller];
			if (!murderer->inuse || !murderer->client)
			{
				murderer = NULL;
			}
			else
			{
				if (murderer->s.number >= MAX_CLIENTS &&
					murderer->s.eType == ET_NPC &&
					murderer->s.NPC_class == CLASS_VEHICLE &&
					murderer->m_pVehicle &&
					murderer->m_pVehicle->m_pPilot)
				{
					gentity_t* murder_pilot = &g_entities[murderer->m_pVehicle->m_pPilot->s.number];
					if (murder_pilot->inuse && murder_pilot->client)
					{
						//give the pilot of the offending vehicle credit for the kill
						murderer = murder_pilot;
					}
				}
			}
		}
		else if (attacker && attacker->inuse && attacker->client)
		{
			if (attacker->s.number >= MAX_CLIENTS &&
				attacker->s.eType == ET_NPC &&
				attacker->s.NPC_class == CLASS_VEHICLE &&
				attacker->m_pVehicle &&
				attacker->m_pVehicle->m_pPilot)
			{
				//set vehicles pilot's killer as murderer
				murderer = &g_entities[attacker->m_pVehicle->m_pPilot->s.number];
				if (murderer->inuse && murderer->client && murderer->client->ps.otherKillerTime >= level.time)
				{
					murderer = &g_entities[murderer->client->ps.otherKiller];
					if (!murderer->inuse || !murderer->client)
					{
						murderer = NULL;
					}
				}
				else
				{
					murderer = NULL;
				}
			}
			else
			{
				murderer = &g_entities[attacker->s.number];
			}
		}
		else if (self->m_pVehicle->m_pPilot)
		{
			murderer = (gentity_t*)self->m_pVehicle->m_pPilot;
			if (!murderer->inuse || !murderer->client)
			{
				murderer = NULL;
			}
		}

		//no valid murderer.. just use self I guess
		if (!murderer)
		{
			murderer = self;
		}

		if (self->m_pVehicle->m_pVehicleInfo->hideRider)
		{
			//pilot is *inside* me, so kill him, too
			kill_ent = (gentity_t*)self->m_pVehicle->m_pPilot;
			if (kill_ent && kill_ent->inuse && kill_ent->client)
			{
				G_Damage(kill_ent, murderer, murderer, NULL, kill_ent->client->ps.origin, 99999, DAMAGE_NO_PROTECTION,
					MOD_BLASTER);
			}
			if (self->m_pVehicle->m_pVehicleInfo)
			{
				//FIXME: this wile got stuck in an endless loop, that's BAD!!  This method SUCKS (not initting "i", not incrementing it or using it directly, all sorts of badness), so I'm rewriting it
				//while (i < self->m_pVehicle->m_iNumPassengers)
				const int num_pass = self->m_pVehicle->m_iNumPassengers;
				for (i = 0; i < num_pass && self->m_pVehicle->m_iNumPassengers; i++)
				{
					//go through and eject the last passenger
					kill_ent = (gentity_t*)self->m_pVehicle->m_ppPassengers[self->m_pVehicle->m_iNumPassengers - 1];
					if (kill_ent)
					{
						self->m_pVehicle->m_pVehicleInfo->Eject(self->m_pVehicle, (bgEntity_t*)kill_ent, qtrue);
						if (kill_ent->inuse && kill_ent->client)
						{
							G_Damage(kill_ent, murderer, murderer, NULL, kill_ent->client->ps.origin, 99999,
								DAMAGE_NO_PROTECTION, MOD_BLASTER);
						}
					}
				}
			}
		}
		kill_ent = (gentity_t*)self->m_pVehicle->m_pDroidUnit;
		if (kill_ent && kill_ent->inuse && kill_ent->client)
		{
			kill_ent->flags &= ~FL_UNDYING;
			G_Damage(kill_ent, murderer, murderer, NULL, kill_ent->client->ps.origin, 99999, DAMAGE_NO_PROTECTION,
				MOD_BLASTER);
		}
	}

	self->client->ps.emplacedIndex = 0;

	G_BreakArm(self, 0); //unbreak anything we have broken
	self->client->ps.saberEntityNum = self->client->saberStoredIndex;
	//in case we died while our saber was knocked away.

	if (self->client->ps.weapon == WP_SABER && self->client->saberKnockedTime)
	{
		gentity_t* saberEnt = &g_entities[self->client->ps.saberEntityNum];
		self->client->saberKnockedTime = 0;
		WP_saberReactivate(saberEnt, self);
		saberEnt->r.contents = CONTENTS_LIGHTSABER;
		saberEnt->think = WP_saberBackToOwner;
		saberEnt->nextthink = level.time;
		G_RunObject(saberEnt);
	}

	self->client->bodyGrabIndex = ENTITYNUM_NONE;
	self->client->bodyGrabTime = 0;

	if (self->client->holdingObjectiveItem > 0)
	{
		//carrying a siege objective item - make sure it updates and removes itself from us now in case this is an instant death-respawn situation
		gentity_t* objective_item = &g_entities[self->client->holdingObjectiveItem];

		if (objective_item->inuse && objective_item->think)
		{
			objective_item->think(objective_item);
		}
	}

	if (self->client->inSpaceIndex && self->client->inSpaceIndex != ENTITYNUM_NONE ||
		self->client->ps.eFlags2 & EF2_SHIP_DEATH)
	{
		self->client->noCorpse = qtrue;
	}

	if (self->client->NPC_class != CLASS_VEHICLE
		&& self->client->ps.m_iVehicleNum)
	{
		//I'm riding a vehicle
		//tell it I'm getting off
		const gentity_t* veh = &g_entities[self->client->ps.m_iVehicleNum];

		if (veh->inuse && veh->client && veh->m_pVehicle)
		{
			veh->m_pVehicle->m_pVehicleInfo->Eject(veh->m_pVehicle, (bgEntity_t*)self, qtrue);

			if (veh->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
			{
				//go into "die in ship" mode with flag
				self->client->ps.eFlags2 |= EF2_SHIP_DEATH;

				//put me over where my vehicle exploded
				G_SetOrigin(self, veh->client->ps.origin);
				VectorCopy(veh->client->ps.origin, self->client->ps.origin);
			}
		}
		//droids throw heads if they haven't yet
		switch (self->client->NPC_class)
		{
		case CLASS_R2D2:
			if (!trap->G2API_GetSurfaceRenderStatus(self->ghoul2, 0, "head"))
			{
				vec3_t up = { 0 };
				AngleVectors(self->r.currentAngles, NULL, NULL, up);
				G_PlayEffectID(G_EffectIndex("chunks/r2d2head_veh"), self->r.currentOrigin, up);
			}
			break;

		case CLASS_R5D2:
			if (!trap->G2API_GetSurfaceRenderStatus(self->ghoul2, 0, "head"))
			{
				vec3_t up = { 0 };
				AngleVectors(self->r.currentAngles, NULL, NULL, up);
				G_PlayEffectID(G_EffectIndex("chunks/r5d2head_veh"), self->r.currentOrigin, up);
			}
			break;
		default:
			break;
		}
	}

	G_WampaHeldDeath(self, attacker, means_of_death, qtrue);
	if (self->NPC)
	{
		//turn off shielding for the assassin droids
		if (self->client && self->client->NPC_class == CLASS_ASSASSIN_DROID)
		{
			BubbleShield_TurnOff(self);
		}
		if (self->client && Jedi_WaitingAmbush(self))
		{
			//ambushing trooper
			self->client->noclip = qfalse;
		}
		NPC_FreeCombatPoint(self->NPC->combatPoint, qfalse);
		if (self->NPC->group)
		{
			//lastInGroup = (self->NPC->group->numGroup < 2);
			AI_GroupMemberKilled(self);
			AI_DeleteSelfFromGroup(self);
		}

		if (self->NPC->tempGoal)
		{
			G_FreeEntity(self->NPC->tempGoal);
			self->NPC->tempGoal = NULL;
		}
		//if this is a player's seeker droid, remove the item from their inv
		if (self->client && self->client->NPC_class == CLASS_SEEKER)
		{
			//this could be a player's seeker item
			if (self->client->leader //has leader
				&& self->client->leader->client //leader is a client
				&& self->client->leader->client->remote == self) //has us as their remote.
			{
				//yep, this is a player's seeker, switch the attacker entity pointer
				self->client->leader->client->ps.stats[STAT_HOLDABLE_ITEMS] &= ~(1 << HI_SEEKER);
			}
		}
		if (Boba_Class(self) && self->client->ps.eFlags2 & EF2_FLYING)
		{
			Boba_FlyStop(self);
		}
		else if (self->client->NPC_class == CLASS_ROCKETTROOPER && self->client->ps.eFlags2 & EF2_FLYING)
		{
			RT_FlyStop(self); // as SP (jet_fly_stop): shot down, he falls instead of hanging in the air
		}

		if (self->s.NPC_class == CLASS_RANCOR ||
			self->s.NPC_class == CLASS_WAMPA ||
			self->s.NPC_class == CLASS_SAND_CREATURE)
		{
			Rancor_DropVictim(self);
		}
	}

	if (self->r.svFlags & SVF_BOT)
	{
		if (self->client->pers.botclass == BCLASS_BOBAFETT
			|| self->client->pers.botclass == BCLASS_ROCKETTROOPER
			|| self->client->pers.botclass == BCLASS_MANDOLORIAN
			|| self->client->pers.botclass == BCLASS_MANDOLORIAN1
			|| self->client->pers.botclass == BCLASS_MANDOLORIAN2)
		{
			if (self->client->ps.eFlags2 & EF2_FLYING || self->client->ps.groundEntityNum == ENTITYNUM_NONE)
			{
				Boba_FlyStop(self);
			}
			if (self->client->jetPackOn)
			{
				//disable jetpack temporarily
				Jetpack_Off(self);
				self->client->jetPackToggleTime = level.time + Q_irand(3000, 10000);
			}
		}
	}

	if (attacker && attacker->NPC && attacker->NPC->group && attacker->NPC->group->enemy == self)
	{
		attacker->NPC->group->enemy = NULL;
	}

	//Cheap method until/if I decide to put fancier stuff in (e.g. sabers falling out of hand and slowly
	//holstering on death like sp)
	if (self->client->ps.weapon == WP_SABER &&
		!self->client->ps.saberHolstered &&
		self->client->ps.saberEntityNum)
	{
		if (!self->client->ps.saberInFlight &&
			self->client->saber[0].soundOff)
		{
			G_Sound(self, CHAN_AUTO, self->client->saber[0].soundOff);
		}
		if (self->client->saber[1].soundOff &&
			self->client->saber[1].model[0])
		{
			G_Sound(self, CHAN_AUTO, self->client->saber[1].soundOff);
		}
	}

	//Use any target we had
	G_UseTargets(self, self);

	G_DeathSlowMotion(self, attacker, means_of_death,
		self->s.weapon == WP_SABER || self->client->ps.weapon == WP_SABER);

	// (2026-12-24, dennis) slow motion only in a SOLO mission: so none at the end of a duel any more
	if (g_slowmoDuelEnd.integer && G_MissionSolo() &&
		(level.gametype == GT_DUEL ||
			level.gametype == GT_POWERDUEL) &&
		attacker && attacker->inuse &&
		attacker->client)
	{
		if (!gDoSlowMoDuel)
		{
			gDoSlowMoDuel = qtrue;
			gSlowMoDuelTime = level.time;
		}
	}

	//Make sure the jetpack is turned off.
	Jetpack_Off(self);

	self->client->ps.heldByClient = 0;
	self->client->beingThrown = 0;
	self->client->doingThrow = 0;
	BG_ClearRocketLock(&self->client->ps);
	self->client->isHacking = 0;
	self->client->ps.hackingTime = 0;

	if (inflictor && inflictor->activator && !inflictor->client && !attacker->client &&
		inflictor->activator->client && inflictor->activator->inuse &&
		inflictor->s.weapon == WP_TURRET)
	{
		attacker = inflictor->activator;
	}

	if (self->client && self->client->ps.isJediMaster)
	{
		death_script = qtrue;
	}

	//turn off flamethrower
	if (self->client)
	{
		self->client->flameTime = 0;
	}
	self->client->ps.PlayerEffectFlags &= ~(1 << PEF_FLAMING);
	self->client->ps.userInt3 &= ~(1 << FLAG_WRISTBLASTER);

	//this is set earlier since some of the previous function calls depend on this being
	//set for the g_spawn emergency entity override stuff.
	if (self->NPC)
	{
		self->NPC->timeOfDeath = level.time; //this will change - used for debouncing post-death events
	}
	//if he was charging or anything else, kill the sound
	G_MuteSound(self->s.number, CHAN_WEAPON);

	//FIXME: this may not be enough
	if (level.gametype == GT_SIEGE && means_of_death == MOD_TEAM_CHANGE)
		RemoveDetpacks(self);
	else
		BlowDetpacks(self); //blow detpacks if they're planted

	self->client->ps.fd.forceDeactivateAll = 1;

	if ((self == attacker || attacker && !attacker->client) &&
		(means_of_death == MOD_CRUSH || means_of_death == MOD_FALLING || means_of_death == MOD_TRIGGER_HURT ||
			means_of_death ==
			MOD_UNKNOWN) &&
		self->client->ps.otherKillerTime > level.time)
	{
		attacker = &g_entities[self->client->ps.otherKiller];
	}

	// check for an almost capture
	CheckAlmostCapture();

	self->client->ps.pm_type = PM_DEAD;
	self->client->ps.pm_flags &= ~PMF_STUCK_TO_WALL;
	// (2026-12-17) as SP's player_die: the health the pmove goes by follows. An NPC's is synced nowhere else (ClientEndFrame
	// runs for the players only), so an actor a script killed (kill, Q3_Kill: health 0 only) kept his old value and went
	// on as alive in the next pmove (pm_type back to PM_NORMAL): in the intro scenes a corpse stood up again (artus_mine)
	// or took the weapon pose on the torso (kejim_base).
	self->client->ps.stats[STAT_HEALTH] = self->health;

	if (attacker)
	{
		killer = attacker->s.number;
		if (attacker->client)
		{
			killer_name = attacker->client->pers.netname;
		}
		else
		{
			killer_name = "<non-client>";
		}
	}
	else
	{
		killer = ENTITYNUM_WORLD;
		killer_name = "<world>";
	}

	if (killer < 0 || killer >= MAX_CLIENTS)
	{
		killer = ENTITYNUM_WORLD;
		killer_name = "<world>";
	}

	if (means_of_death < 0 || means_of_death >= sizeof modNames / sizeof modNames[0])
	{
		obit = "<bad obituary>";
	}
	else
	{
		obit = modNames[means_of_death];
	}

	// log the victim and attacker's names with the method of death
	Com_sprintf(buf, sizeof buf, "Kill: %i %i %i: %s killed ", killer, self->s.number, means_of_death, killer_name);
	if (self->s.eType == ET_NPC)
	{
		// check for named NPCs
		if (self->targetname)
			Q_strcat(buf, sizeof buf, va("%s (%s) by %s\n", self->NPC_type, self->targetname, obit));
		else
			Q_strcat(buf, sizeof buf, va("%s by %s\n", self->NPC_type, obit));
	}
	else
		Q_strcat(buf, sizeof buf, va("%s by %s\n", self->client->pers.netname, obit));
	G_LogPrintf("%s", buf);

	if (g_austrian.integer
		&& level.gametype == GT_DUEL
		&& level.numPlayingClients >= 2)
	{
		const int spawn_time = level.clients[level.sortedClients[0]].respawnTime > level.clients[level.sortedClients[1]]
			.
			respawnTime
			? level.clients[level.sortedClients[0]].respawnTime
			: level.clients[level.sortedClients[1]].respawnTime;
		G_LogPrintf("Duel Kill Details:\n");
		G_LogPrintf("Kill Time: %d\n", level.time - spawn_time);
		G_LogPrintf("victim: %s, hits on enemy %d\n", self->client->pers.netname,
			self->client->ps.persistant[PERS_HITS]);
		if (attacker && attacker->client)
		{
			G_LogPrintf("killer: %s, hits on enemy %d, health: %d\n", attacker->client->pers.netname,
				attacker->client->ps.persistant[PERS_HITS], attacker->health);
			//also - if MOD_SABER, list the animation and saber style
			if (means_of_death == MOD_SABER)
			{
				G_LogPrintf("killer saber style: %d, killer saber anim %s\n", attacker->client->ps.fd.saberAnimLevel,
					animTable[attacker->client->ps.torsoAnim].name);
			}
		}
	}

	G_LogWeaponKill(killer, means_of_death);
	G_LogWeaponDeath(self->s.number, self->s.weapon);
	if (attacker && attacker->client && attacker->inuse)
	{
		G_LogWeaponFrag(killer, self->s.number);
	}

	// broadcast the death event to everyone
	// (only for a player: an NPC a script has removed is ET_INVISIBLE, not ET_NPC, until it is freed -
	// its obituary made every client leave with "CG_Obituary: target out of range")
	if (self->s.number < MAX_CLIENTS && self->s.eType != ET_NPC && !g_noPDuelCheck)
	{
		gentity_t* ent = G_TempEntity(self->r.currentOrigin, EV_OBITUARY);
		ent->s.eventParm = means_of_death;
		ent->s.otherEntityNum = self->s.number;
		ent->s.otherentityNum2 = killer;
		ent->r.svFlags = SVF_BROADCAST; // send to everyone
		ent->s.isJediMaster = death_script;
	}

	self->enemy = attacker;

	self->client->ps.persistant[PERS_KILLED]++;

	if (self == attacker)
	{
		self->client->ps.fd.suicides++;
	}

	G_AwardStreaks(self, attacker);

	if (attacker && attacker->client)
	{
		if (self->s.number < MAX_CLIENTS)
		{
			//only remember real clients
			attacker->client->lastkilled_client = self->s.number;
		}

		G_CheckVictoryScript(attacker);

		if (self->s.number >= MAX_CLIENTS //not a player client
			&& self->client //an NPC client
			&& self->client->NPC_class != CLASS_VEHICLE //not a vehicle
			&& self->s.m_iVehicleNum) //a droid in a vehicle
		{
			//no credit for droid, you do get credit for the vehicle kill and the pilot (2 points)
		}
		else if (means_of_death == MOD_COLLISION || means_of_death == MOD_VEH_EXPLOSION)
		{
			//no credit for veh-veh collisions?
		}
		else if (G_IsAmbientNPC(self))
		{
			// map life (2026-11-26, NPC_spawn.c: animals, droids, civilians from sje_ambient.dat): no score, so it does
			// not count towards the frag limit and nobody farms the mice
		}
		else if (attacker == self || OnSameTeam(self, attacker))
		{
			if (level.gametype == GT_DUEL)
			{
				//in duel, if you kill yourself, the person you are dueling against gets a kill for it
				int other_cl_num = -1;
				if (level.sortedClients[0] == self->s.number)
				{
					other_cl_num = level.sortedClients[1];
				}
				else if (level.sortedClients[1] == self->s.number)
				{
					other_cl_num = level.sortedClients[0];
				}

				if (other_cl_num >= 0 && other_cl_num < MAX_CLIENTS &&
					g_entities[other_cl_num].inuse && g_entities[other_cl_num].client &&
					other_cl_num != attacker->s.number)
				{
					AddScore(&g_entities[other_cl_num], 1);
				}
				else
				{
					AddScore(attacker, -1);
				}
			}
			else
			{
				AddScore(attacker, -1);
			}
			if (level.gametype == GT_JEDIMASTER)
			{
				if (self->client && self->client->ps.isJediMaster)
				{
					//killed ourself so return the saber to the original position
					//(to avoid people jumping off ledges and making the saber
					//unreachable for 60 seconds)
					ThrowSaberToAttacker(self, NULL);
					self->client->ps.isJediMaster = qfalse;
				}
			}
		}
		else
		{
			if (level.gametype == GT_JEDIMASTER)
			{
				if (attacker->client && attacker->client->ps.isJediMaster ||
					self->client && self->client->ps.isJediMaster)
				{
					AddScore(attacker, 1);
					AddFatigueKillBonus(attacker, self, means_of_death);

					if (self->client && self->client->ps.isJediMaster)
					{
						ThrowSaberToAttacker(self, attacker);
						self->client->ps.isJediMaster = qfalse;
					}
				}
				else
				{
					const gentity_t* jm_ent = G_GetJediMaster();

					if (jm_ent && jm_ent->client)
					{
						AddScore(jm_ent, 1);
						AddFatigueKillBonus(attacker, self, means_of_death);
					}
				}
			}
			else
			{
				AddScore(attacker, 1);
				AddFatigueKillBonus(attacker, self, means_of_death);
			}

			if (!AWARD_STREAKS_ON && means_of_death == MOD_FORCE_LIGHTNING && !(self->r.svFlags & SVF_BOT || self->s.eType == ET_NPC))
			{
				// play humiliation on player (only a human player: bots and NPCs never get award sounds)
				if (G_AwardHuman(attacker))
				{
					attacker->client->ps.persistant[PERS_GAUNTLET_FRAG_COUNT]++;
					attacker->client->rewardTime = level.time + REWARD_SPRITE_TIME;
				}
				// also play humiliation on target
				if (G_AwardHuman(self))
				{
					self->client->ps.persistant[PERS_PLAYEREVENTS] ^= PLAYEREVENT_GAUNTLETREWARD;
				}
			}

			// check for two kills in a short amount of time
			// if this is close enough to the last kill, give a reward sound
			if (!AWARD_STREAKS_ON && level.time - attacker->client->lastKillTime < CARNAGE_REWARD_TIME && G_AwardHuman(attacker))
			{
				// play excellent on player
				attacker->client->ps.persistant[PERS_EXCELLENT_COUNT]++;

				// add the sprite over the player's head
				/*attacker->client->ps.eFlags &= ~(EF_AWARD_IMPRESSIVE | EF_AWARD_EXCELLENT | EF_AWARD_GAUNTLET | EF_AWARD_ASSIST | EF_AWARD_DEFEND | EF_AWARD_CAP);
				attacker->client->ps.eFlags |= EF_AWARD_EXCELLENT;*/
				attacker->client->rewardTime = level.time + REWARD_SPRITE_TIME;
			}
			attacker->client->lastKillTime = level.time;
		}
	}
	else
	{
		if (self->client && self->client->ps.isJediMaster)
		{
			//killed ourself so return the saber to the original position
			//(to avoid people jumping off ledges and making the saber
			//unreachable for 60 seconds)
			ThrowSaberToAttacker(self, NULL);
			self->client->ps.isJediMaster = qfalse;
		}

		if (level.gametype == GT_DUEL)
		{
			//in duel, if you kill yourself, the person you are dueling against gets a kill for it
			int other_cl_num = -1;
			if (level.sortedClients[0] == self->s.number)
			{
				other_cl_num = level.sortedClients[1];
			}
			else if (level.sortedClients[1] == self->s.number)
			{
				other_cl_num = level.sortedClients[0];
			}

			if (other_cl_num >= 0 && other_cl_num < MAX_CLIENTS &&
				g_entities[other_cl_num].inuse && g_entities[other_cl_num].client &&
				other_cl_num != self->s.number)
			{
				AddScore(&g_entities[other_cl_num], 1);
			}
			else
			{
				AddScore(self, -1);
			}
		}
		else
		{
			AddScore(self, -1);
		}
	}

	// Add team bonuses
	Team_FragBonuses(self, attacker);

	self->s.powerups &= ~PW_REMOVE_AT_DEATH; //removes everything but electricity and force push

	// if I committed suicide, the flag does not fall, it returns.
	if (means_of_death == MOD_SUICIDE)
	{
		if (self->client->ps.powerups[PW_NEUTRALFLAG])
		{
			// only happens in One Flag CTF
			Team_ReturnFlag(TEAM_FREE);
			self->client->ps.powerups[PW_NEUTRALFLAG] = 0;
		}
		else if (self->client->ps.powerups[PW_REDFLAG])
		{
			// only happens in standard CTF
			Team_ReturnFlag(TEAM_RED);
			self->client->ps.powerups[PW_REDFLAG] = 0;
		}
		else if (self->client->ps.powerups[PW_BLUEFLAG])
		{
			// only happens in standard CTF
			Team_ReturnFlag(TEAM_BLUE);
			self->client->ps.powerups[PW_BLUEFLAG] = 0;
		}
	}

	const int contents = trap->PointContents(self->r.currentOrigin, -1);
	if (!(contents & CONTENTS_NODROP) && !self->client->ps.fallingToDeath || self->client->NPC_class != CLASS_GALAKMECH)
	{
		TossClientItems(self);
	}

	if (means_of_death == MOD_DISRUPTOR_SNIPER && self->s.eType == ET_NPC && self->message
		&& level.gametype == GT_SINGLE_PLAYER)
	{
		G_DropKey(self); // SP: a key carrier killed with the sniper shot drops his key
	}
	else
	{
		if (self->client->ps.powerups[PW_NEUTRALFLAG])
		{
			// only happens in One Flag CTF
			Team_ReturnFlag(TEAM_FREE);
			self->client->ps.powerups[PW_NEUTRALFLAG] = 0;
		}
		else if (self->client->ps.powerups[PW_REDFLAG])
		{
			// only happens in standard CTF
			Team_ReturnFlag(TEAM_RED);
			self->client->ps.powerups[PW_REDFLAG] = 0;
		}
		else if (self->client->ps.powerups[PW_BLUEFLAG])
		{
			// only happens in standard CTF
			Team_ReturnFlag(TEAM_BLUE);
			self->client->ps.powerups[PW_BLUEFLAG] = 0;
		}
	}

	if (MOD_TEAM_CHANGE == means_of_death)
	{
		// Give them back a point since they didn't really die.
		AddScore(self, 1);
	}
	else
	{
		Cmd_Score_f(self); // show scores
	}

	// ------------------------------------------------------------
	// Clear temporary holocron powers immediately on death
	// ------------------------------------------------------------
	if (level.gametype != GT_HOLOCRON)
	{
		int fp = 0;

		for (fp = 0; fp < NUM_FORCE_POWERS; fp++)
		{
			if (self->client->ps.holocronBits & (1 << fp))
			{
				// Stop active use
				if (self->client->ps.fd.forcePowersActive & (1 << fp))
				{
					WP_ForcePowerStop(self, fp);
				}

				// Remove holocron-granted knowledge and level
				self->client->ps.fd.forcePowerLevel[fp] = FORCE_LEVEL_0;
				self->client->ps.fd.forcePowersKnown &= ~(1 << fp);

				// Clear carried state
				self->client->ps.holocronsCarried[fp] = 0;
			}
		}

		// Clear all holocron state
		self->client->ps.holocronBits = 0;
		self->client->ps.holocronExpireTime = 0;

		// Apply a short cooldown after death
		self->client->ps.holocronGlobalCooldown = level.time + 2000;
	}

	if (MOD_SPECTATE == means_of_death)
	{
		if (g_spectate_keep_score.integer >= 1
			&& level.gametype != GT_DUEL
			&& level.gametype != GT_POWERDUEL
			&& level.gametype != GT_SIEGE)
		{
			AddScore(self, 1);
			self->client->sess.losses -= 1;
		}
	}

	// send updated scores to any clients that are following this one,
	// or they would get stale scoreboards
	for (i = 0; i < level.maxclients; i++)
	{
		const gclient_t* cl = &level.clients[i];
		if (cl->pers.connected != CON_CONNECTED)
		{
			continue;
		}
		if (cl->sess.sessionTeam != TEAM_SPECTATOR)
		{
			continue;
		}
		if (cl->sess.spectatorClient == self->s.number)
		{
			Cmd_Score_f(g_entities + i);
		}
	}

	self->takedamage = qtrue; // can still be gibbed

	self->s.weapon = WP_NONE;
	self->s.powerups = 0;
	if (self->s.eType != ET_NPC)
	{
		//handled differently for NPCs
		self->r.contents = CONTENTS_CORPSE;
	}
	self->client->ps.zoomMode = 0; // Turn off zooming when we die

	self->s.loopSound = 0;
	if (self->client->ps.eFlags2 & EF2_SCEPTER)
	{
		self->client->ps.loopSound = 0;
	}
	self->s.loopIsSoundset = qfalse;

	if (self->s.eType != ET_NPC)
	{
		//handled differently for NPCs
		self->r.maxs[2] = -8;
		//since a player died we need to play the death music if DMS is on
		SetDMSState(DM_DEATH);
	}

	// don't allow respawn until the death anim is done
	// g_forcerespawn may force spawning at some later time
	self->client->respawnTime = level.time + 1700;

	// ragdoll (as SJE SP): the body can be pushed for a while (G_PushCorpse sets EF_RAG when it is pushed).
	// EF_RAG is not set here: a ragdoll started from the standing pose sinks into the floor, so the death anim
	// plays first and the normal ragdoll check (CG_RagDoll) takes over once the body has dropped (as SJE MP)
	self->corpsePushUntil = level.time + CORPSE_PUSH_TIME;
	if (self->s.eType != ET_NPC)
	{
		// (a player's or bot's own scale, as ClientSpawn sets it. An NPC keeps its npc file "scale": this set it to
		// 100 % when it died - the wampa's corpse shrank, Yoda's grew; 2026-12-12, DH)
		ScalePlayer(self, self->client->pers.botmodelscale);
	}

	// remove powerups
	memset(self->client->ps.powerups, 0, sizeof self->client->ps.powerups);

	self->client->ps.stats[STAT_HOLDABLE_ITEMS] = 0;
	self->client->ps.stats[STAT_HOLDABLE_ITEM] = 0;

	{
		// normal death

		int anim = G_PickDeathAnim(self, self->pos1, damage, HL_NONE);

		if (anim >= 1 && self->client->NPC_class == CLASS_MARK1)
		{
			G_Sound(self, CHAN_AUTO, G_SoundIndex(va("sound/chars/mark1/misc/death%d.wav", Q_irand(1, 2)))); // (as SP)
		}

		if (anim >= 1 && self->waterlevel >= 2 && BG_HasAnimation(self->localAnimIndex, BOTH_DEATH19))
		{	// dying in water: BOTH_DEATH19, then float and ragdoll (BG_WaterDeathFrame) (DH 2026-10-25)
			anim = BOTH_DEATH19;
		}

		if (anim >= 1)
		{
			//Some droids don't have death anims
			// for the no-blood option, we need to prevent the health
			// from going to gib level
			if (self->health <= GIB_HEALTH)
			{
				self->health = GIB_HEALTH + 1;
			}

			self->client->respawnTime = level.time + 1000;
			//((self->client->animations[anim].numFrames*40)/(50.0f / self->client->animations[anim].frameLerp))+300;

			const int s_pm_type = self->client->ps.pm_type;
			self->client->ps.pm_type = PM_NORMAL; //don't want pm type interfering with our setanim calls.

			if (self->inuse)
			{
				//not disconnecting
				G_SetAnim(self, NULL, SETANIM_BOTH, anim,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART, 0);
				if (self->waterlevel >= 2)
				{	// dying in water: the death anim plays 25% slower (cg_players.c), then the body ragdolls and floats (DH 2026-10-25)
					self->client->ps.legsTimer = self->client->ps.legsTimer * 4 / 3;
					self->client->ps.torsoTimer = self->client->ps.torsoTimer * 4 / 3;
				}
			}

			self->client->ps.pm_type = s_pm_type;

			//if ((dflags&DAMAGE_DISMEMBER)
			//	&& G_DoDismemberment(self, self->pos1, meansOfDeath, damage, hit_loc))
			//{//we did dismemberment and our death anim is okay to override
			//	if (hit_loc == HL_HAND_RT && self->locationDamage[hit_loc] >= Q3_INFINITE && self->client->ps.groundEntityNum != ENTITYNUM_NONE)
			//	{//just lost our right hand and we're on the ground, use the special anim
			//		NPC_SetAnim(self, SETANIM_BOTH, BOTH_RIGHTHANDCHOPPEDOFF, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			//	}
			//}

			if (gun_shot != GUN_SHOT_NONE
				|| ((means_of_death == MOD_TURBLAST
					|| means_of_death == MOD_FLECHETTE_ALT_SPLASH
					|| means_of_death == MOD_CONC_ALT)
					&& g_gundismemberment.integer > 0))
			{
				//a gun; a direct flechette hit only cuts as a head or body shot, like every other gun
				if (gun_shot == GUN_SHOT_BODY)
				{
					GibEntity(self);
				}
				else if (gun_shot == GUN_SHOT_HEAD)
				{
					GibEntity_Headshot(self);
				}
				G_UpdateClientAnims(self, 1.0f);
				s_gun_dismember = qtrue;
				s_gun_arms_only = gun_shot == GUN_SHOT_ARMS ? qtrue : qfalse; // a pistol: no gibs, an arm or a hand at the most
				G_CheckForDismemberment(self, attacker, self->pos1, damage);
				s_gun_dismember = qfalse;
				s_gun_arms_only = qfalse;
			}
			else if (means_of_death == MOD_SABER
				|| means_of_death == MOD_THERMAL_SPLASH
				|| means_of_death == MOD_TRIP_MINE_SPLASH
				|| means_of_death == MOD_TIMED_MINE_SPLASH
				|| means_of_death == MOD_TELEFRAG
				|| means_of_death == MOD_CRUSH
				|| means_of_death == MOD_MELEE && G_HeavyMelee(attacker)) //saber or heavy melee (claws)
			{
				//update the anim on the actual skeleton (so bolt point will reflect the correct position) and then check for dismem
				// - but not for a saber cut (g_saberSlice): it is kept in its bone's frame, so it is taken in the pose the
				// players still see (the cgame starts the death animation later, with its own blend), as SP takes it
				if (!G_SaberSliceHitPending(self))
				{
					G_UpdateClientAnims(self, 1.0f);
				}
				G_CheckForDismemberment(self, attacker, self->pos1, damage);
			}
			else if (means_of_death == MOD_ROCKET
				|| means_of_death == MOD_ROCKET_SPLASH
				|| means_of_death == MOD_ROCKET_HOMING
				|| means_of_death == MOD_ROCKET_HOMING_SPLASH
				|| means_of_death == MOD_THERMAL
				|| means_of_death == MOD_DET_PACK_SPLASH)
			{
				G_UpdateClientAnims(self, 1.0f);
				G_CheckForblowingup(self, attacker, damage);
			}
			else
			{
				self->client->noHead = qfalse;
			}
		}

		// one of the three death cries, as in SP (2026-12-22: a counter of 0 - 2 was added on top. One death in three was
		// then no cry but the next event: the obituary, which told everyone that the first player had killed himself)
		if (death_script)
		{
			G_AddEvent(self, Q_irand(EV_DEATH1, EV_DEATH3), 1);
		}
		else
		{
			G_AddEvent(self, Q_irand(EV_DEATH1, EV_DEATH3), 0);
		}

		if (self != attacker)
		{
			//don't make NPCs want to murder you on respawn for killing yourself!
			G_DeathAlert(self, attacker);
		}

		// the body can still be gibbed
		if (!self->NPC)
		{
			//don't remove NPCs like this!
			self->die = body_die;
		}

		//It won't gib, it will disintegrate (because this is Star Wars).
		self->takedamage = qtrue;

		G_JoltRagDied(self); // (2026-12-22: his clients make no ragdoll of their own for him - g_ragphys.c)
	}

	if (self->NPC)
	{
		//If an NPC, make sure we start running our scripts again- this gets set to infinite while we fall to our deaths
		self->NPC->nextBStateThink = level.time;
	}

	if (G_ActivateBehavior(self, BSET_DEATH))
	{
		//deathScript = qtrue;
	}

	if (self->NPC && self->NPC->scriptFlags & SCF_FFDEATH)
	{
		if (G_ActivateBehavior(self, BSET_FFDEATH))
		{
			//FIXME: should running this preclude running the normal deathscript?
			//deathScript = qtrue;
		}
		G_UseTargets2(self, self, self->target4);
	}

	// Free up any timers we may have on us.
	TIMER_Clear2(self);

	trap->LinkEntity((sharedEntity_t*)self);

	if (G_DroidCutStays(self))
	{	// cut apart by a saber: it stays as it lies - no death effect, the body is not gone (DH 2026-12-02)
	}
	else if (G_DroidBodyVanishes(self) && self->saberSliceCount > 0
		&& self->saberSliceSpawn == self->client->ps.persistant[PERS_SPAWN_COUNT])
	{	// a small droid a saber cut: the cut shows first, then it explodes and goes, pieces too (DH 2026-10-31)
		G_SaberSliceDroidExplodeLater(self);
	}
	else
	{
		G_DeathFXForGametype(self);

		if (G_DroidBodyVanishes(self))
		{	// droid bodies: gone behind the explosion (G_DroidVanishThink)
			self->client->droidVanishTime = level.time + DROID_VANISH_DELAY;
		}
	}

	if (self->s.eType == ET_NPC && self->client->NPC_class == CLASS_PROBE && !self->message && !G_ForceCrushed(self))
	{	// probe wreck (SJE port, DH 2026-11-16): a probe NPC's own body goes behind its explosion, its burnt wreck
		// model (G_SpawnProbeWreck) lies on the floor; DeadThink frees the hidden body. A probe holding a key stays.
		self->takedamage = qfalse;
		self->client->ps.eFlags |= EF_NODRAW;
		self->s.eFlags |= EF_NODRAW;
		self->r.contents = 0;
		trap->LinkEntity((sharedEntity_t*)self);
	}

	if (level.gametype == GT_POWERDUEL && !g_noPDuelCheck)
	{
		//powerduel checks
		if (self->client->sess.duelTeam == DUELTEAM_LONE)
		{
			//automatically means a win as there is only one
			G_AddPowerDuelScore(DUELTEAM_DOUBLE, 1);
			G_AddPowerDuelLoserScore(DUELTEAM_LONE, 1);
			g_endPDuel = qtrue;
		}
		else if (self->client->sess.duelTeam == DUELTEAM_DOUBLE)
		{
			qboolean he_lives = qfalse;

			for (i = 0; i < MAX_CLIENTS; i++)
			{
				const gentity_t* check = &g_entities[i];
				if (check->inuse && check->client && check->s.number != self->s.number &&
					check->client->pers.connected == CON_CONNECTED && !check->client->iAmALoser &&
					check->client->ps.stats[STAT_HEALTH] > 0 &&
					check->client->sess.sessionTeam != TEAM_SPECTATOR &&
					check->client->sess.duelTeam == DUELTEAM_DOUBLE)
				{
					//still an active living paired duelist so it's not over yet.
					he_lives = qtrue;
					break;
				}
			}

			if (!he_lives)
			{
				//they're all dead, give the lone duelist the win.
				G_AddPowerDuelScore(DUELTEAM_LONE, 1);
				G_AddPowerDuelLoserScore(DUELTEAM_DOUBLE, 1);
				g_endPDuel = qtrue;
			}
		}
	}
}
#endif

qboolean G_CheckForStrongAttackMomentum(const gentity_t* self)
{
	//see if our saber attack has too much momentum to be interrupted
#ifdef SP_GAME
	if (PM_PowerLevelForSaberAnim(&self->client->ps) > FORCE_LEVEL_2)
	{
#else
	if (pm_power_level_for_saber_anims(&self->client->ps) > FORCE_LEVEL_2)
	{
#endif
		//strong attacks can't be interrupted
		if (PM_InAnimForSaberMove(self->client->ps.torsoAnim, self->client->ps.saberMove))
		{
			//our saberMove was not already interupted by some other anim (like pain)
			if (PM_SaberInStart(self->client->ps.saberMove))
			{
#ifdef SP_GAME
				const float anim_length = PM_AnimLength(self->client->clientInfo.animFileIndex,
					static_cast<animNumber_t>(self->client->ps.torsoAnim));
#else
				// the length out of the anim table this entity plays - not PM_AnimLength: that reads pm, and here (pain from
				// a hit, outside Pmove) pm still points at the stack copy of the last Pmove, long overwritten: the dedicated
				// server crashed on it (vjun1 12.12.2026, access violation reading pm->animations = 5)
				const animation_t* anims = G_EntAnims(self);
				const int torso_anim = self->client->ps.torsoAnim;
				const float anim_length = anims && torso_anim >= 0 && torso_anim < MAX_ANIMATIONS
					? (int)(anims[torso_anim].numFrames * fabs((float)anims[torso_anim].frameLerp)) : 0;
#endif
				if (anim_length - self->client->ps.SHR_torsoAnimTimer > 750)
				{
					//start anim is already 3/4 of a second into it, can't interrupt it now
					return qtrue;
				}
			}
			else if (PM_SaberInReturn(self->client->ps.saberMove))
			{
				if (self->client->ps.SHR_torsoAnimTimer > 750)
				{
					//still have a good amount of time left in the return anim, can't interrupt it
					return qtrue;
				}
			}
			else
			{
				//cannot interrupt actual transitions and attacks
				return qtrue;
			}
		}
	}
	return qfalse;
}

#ifdef SP_GAME
void PlayerPain(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, const vec3_t point, const int damage,
	const int mod,
	const int hit_loc)
{
#else
extern void G_SpeechEvent(const gentity_t* self, int event);

void PlayerPain(gentity_t* self, const int damage)
{
	gentity_t* other = g_entities;
#endif
	if (self->client->NPC_class == CLASS_ATST)
	{
		//different kind of pain checking altogether
#ifdef SP_GAME
		g_atst_check_pain(self, attacker, point, damage, mod, hit_loc);
		const int blaster_test = gi.G2API_GetSurfaceRenderStatus(&self->ghoul2[self->playerModel],
			"head_light_blaster_cann");
		const int charger_test = gi.G2API_GetSurfaceRenderStatus(&self->ghoul2[self->playerModel],
			"head_concussion_charger");
		if (blaster_test && charger_test)
		{
			//lost both side guns
			//take away that weapon
			self->client->ps.stats[STAT_WEAPONS] &= ~(1 << WP_ATST_SIDE);
			//switch to primary guns
			if (self->client->ps.weapon == WP_ATST_SIDE)
			{
				CG_ChangeWeapon(WP_ATST_MAIN);
			}
		}
#else
		g_atst_check_pain(self, other, damage);
#endif
	}
	else
	{
		// play an apropriate pain sound
		if (level.time > self->painDebounceTime && !(self->flags & FL_GODMODE))
		{
			//first time hit this frame and not in godmode
			self->client->ps.damageEvent++;
#ifdef SP_GAME
			if (!Q3_TaskIDPending(self, TID_CHAN_VOICE))
			{
				if (self->client->damage_blood)
				{
					//took damage myself, not just armor
					if (mod == MOD_GAS)
					{
#else
			if (!trap->ICARUS_TaskIDPending((sharedEntity_t*)self, TID_CHAN_VOICE) && self->client)
			{
				if (self->client->damage_blood)
				{
					//took damage myself, not just armor
					if (self->methodOfDeath == MOD_GAS)
					{
#endif
						//SIGH... because our choke sounds are inappropriately long, I have to debounce them in code!
						if (TIMER_Done(self, "gasChokeSound"))
						{
							TIMER_Set(self, "gasChokeSound", Q_irand(1000, 2000));
							G_SpeechEvent(self, Q_irand(EV_CHOKE1, EV_CHOKE3));
						}
						if (self->painDebounceTime <= level.time)
						{
							self->painDebounceTime = level.time + 50;
						}
					}
					else
					{
						G_AddEvent(self, EV_PAIN, self->health);
					}
				}
			}
		}
#ifdef SP_GAME
		if (damage != -1 && (mod == MOD_MELEE || damage == 0 || Q_irand(0, 10) <= damage && self->client->
			damage_blood))
		{
			//-1 == don't play pain anim
			if (((mod == MOD_SABER || mod == MOD_MELEE) && self->client->damage_blood || mod == MOD_CRUSH) && (self->s
				.weapon == WP_SABER || self->s.weapon == WP_MELEE || cg.renderingThirdPerson))
				//FIXME: not only if using saber, but if in third person at all?  But then 1st/third person functionality is different...
			{
#else
		if (damage != -1 && (self->methodOfDeath == MOD_MELEE || damage == 0 || Q_irand(0, 10) <= damage && self->client
			->damage_blood))
		{
			//-1 == don't play pain anim
			if (((self->methodOfDeath == MOD_SABER || self->methodOfDeath == MOD_MELEE) && self->client->damage_blood ||
				self->methodOfDeath == MOD_CRUSH) && (self->s.weapon == WP_SABER || self->s.weapon == WP_MELEE))
				//FIXME: not only if using saber, but if in third person at all?  But then 1st/third person functionality is different...
			{
#endif
				//FIXME: only strong-level saber attacks should make me play pain anim?
				if (!G_CheckForStrongAttackMomentum(self) && !PM_SpinningSaberAnim(self->client->ps.legsAnim)
					&& !PM_SaberInSpecialAttack(self->client->ps.torsoAnim)
					&& !PM_InKnockDown(&self->client->ps))
				{
					//strong attacks and spins cannot be interrupted by pain, no pain when in knockdown
					int parts = 0;
					if (self->client->ps.groundEntityNum != ENTITYNUM_NONE &&
						!PM_SpinningSaberAnim(self->client->ps.legsAnim) &&
						!PM_FlippingAnim(self->client->ps.legsAnim) &&
						!PM_InSpecialJump(self->client->ps.legsAnim) &&
						!PM_RollingAnim(self->client->ps.legsAnim) &&
						!PM_CrouchAnim(self->client->ps.legsAnim) &&
						!PM_RunningAnim(self->client->ps.legsAnim))
					{
						//if on a surface and not in a spin or flip, play full body pain
						parts = SETANIM_BOTH;
					}
					else
					{
						//play pain just in torso
						parts = SETANIM_TORSO;
					}
					if (self->painDebounceTime < level.time)
					{
						//temp HACK: these are the only 2 pain anims that look good when holding a saber
#ifdef SP_GAME
						NPC_SetAnim(self, parts, PM_PickAnim(self, BOTH_PAIN2, BOTH_PAIN3),
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						self->client->ps.saberMove = LS_READY; //don't finish whatever saber move you may have been in
						//WTF - insn't working
						if (self->health < 10 && d_slowmodeath->integer > 5)
						{
							G_StartMatrixEffect(self);
						}
					}
					if (parts == SETANIM_BOTH && damage > 30 || self->painDebounceTime > level.time && damage > 10)
					{
#else
						const int pain_anim = PM_PickAnim(self->localAnimIndex, BOTH_PAIN2, BOTH_PAIN3);
						if (pain_anim >= 0) // (-1: his model has none)
						{
							NPC_SetAnim(self, parts, pain_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						self->client->ps.saberMove = LS_READY; //don't finish whatever saber move you may have been in
					}
					if (parts == SETANIM_BOTH && (damage > 30 || self->painDebounceTime > level.time && damage > 10))
					{
#endif
						//took a lot of damage in 1 hit //or took 2 hits in quick succession
						self->aimDebounceTime = level.time + self->client->ps.SHR_torsoAnimTimer;
						self->client->ps.pm_time = self->client->ps.SHR_torsoAnimTimer;
#ifdef SP_GAME
						self->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
#endif
						//self->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
					}
					self->client->ps.weaponTime = self->client->ps.SHR_torsoAnimTimer;
					self->attackDebounceTime = level.time + self->client->ps.SHR_torsoAnimTimer;
				}
				self->painDebounceTime = level.time + self->client->ps.SHR_torsoAnimTimer;
			}
		}
	}
#ifdef SP_GAME
	if (mod != MOD_GAS && self->painDebounceTime <= level.time)
	{
#else
	if (self->methodOfDeath != MOD_GAS && self->painDebounceTime <= level.time)
	{
#endif
		self->painDebounceTime = level.time + 700;
	}
}

#ifndef SP_GAME
// g_missionSPShield (DH 2026-12-10): in this game shields stop damage as in SP - at half shield or less 40 % of a hit
// (SP's ARMOR_PROTECTION, code/game/bg_public.h) in place of MP's half. A mission (GT_SINGLE_PLAYER) with 1, any game
// with 2, never with 0. For every character, as SP's CheckArmor.
#define SP_ARMOR_PROTECTION 0.40

static qboolean G_SPShieldRule(void)
{
	return g_missionSPShield.integer > 0 && (g_missionSPShield.integer >= 2 || level.gametype == GT_SINGLE_PLAYER);
}
#endif

/*
================
CheckArmor
================
*/
static int CheckArmor(const gentity_t* ent, const int damage, const int dflags, const int mod)
{
	int save = 0;

	if (!damage)
		return 0;

	gclient_t* client = ent->client;

	if (!client)
		return 0;

	if (dflags & DAMAGE_NO_ARMOR)
	{
		// If this isn't a vehicle, leave.
		if (client->NPC_class != CLASS_VEHICLE)
		{
			return 0;
		}
	}

#ifdef SP_GAME
	if (client->NPC_class == CLASS_ASSASSIN_DROID || client->NPC_class == CLASS_DROIDEKA)
	{
		// The Assassin Always Completely Ignores These Damage Types
		//-----------------------------------------------------------
		if (mod == MOD_GAS || mod == MOD_IMPACT || mod == MOD_LAVA || mod == MOD_BURNING || mod == MOD_SLIME || mod ==
			MOD_WATER ||
			mod == MOD_FORCE_GRIP || mod == MOD_FORCE_DRAIN || mod == MOD_SEEKER || mod == MOD_MELEE ||
			mod == MOD_BOWCASTER || mod == MOD_BRYAR || mod == MOD_BRYAR_ALT || mod == MOD_BLASTER || mod ==
			MOD_BLASTER_ALT ||
			mod == MOD_SNIPER || mod == MOD_BOWCASTER || mod == MOD_BOWCASTER_ALT || mod == MOD_REPEATER || mod ==
			MOD_REPEATER_ALT || mod == MOD_Z6_ROTARY_CANNON ||
			mod == MOD_PISTOL || mod == MOD_PISTOL_ALT)
		{
			return damage;
		}

		// The Assassin Always Takes Half Of These Damage Types
		//------------------------------------------------------
		if (mod == MOD_GAS || mod == MOD_IMPACT || mod == MOD_LAVA || mod == MOD_SLIME || mod == MOD_WATER || mod ==
			MOD_BURNING)
		{
#else
	if (client->NPC_class == CLASS_ASSASSIN_DROID)
	{
		// The Assassin Always Completely Ignores These Damage Types
		//-----------------------------------------------------------
		if (mod == MOD_GAS || mod == MOD_BURNING || mod == MOD_LAVA || mod == MOD_SLIME || mod == MOD_WATER ||
			mod == MOD_SEEKER || mod == MOD_MELEE || mod == MOD_BOWCASTER || mod == MOD_BRYAR_PISTOL ||
			mod == MOD_BRYAR_PISTOL_ALT || mod == MOD_BLASTER || mod == MOD_DISRUPTOR_SNIPER ||
			mod == MOD_REPEATER || mod == MOD_REPEATER_ALT ||
			mod == MOD_Z6_ROTARY_CANNON || mod == MOD_FORCE_DARK) // (2026-12-23: these two, as SP - FORCE_DARK is its grip and drain)
		{
			return damage;
		}

		// The Assassin Always Takes Half Of These Damage Types
		//------------------------------------------------------
		if (mod == MOD_GAS || mod == MOD_LAVA || mod == MOD_SLIME || mod == MOD_WATER || mod == MOD_BURNING)
		{
#endif
			return damage / 2;
		}

		// If The Shield Is Not On, No Additional Protection
		//---------------------------------------------------
		if (!(ent->flags & FL_SHIELDED))
		{
			// He Does Ignore Half Saber Damage, Even Shield Down
			//----------------------------------------------------
			if (mod == MOD_SABER)
			{
				return (int)((float)(damage) * 0.75f);
			}
			return 0;
		}

		// If The Shield Is Up, He Ignores These Damage Types
		//----------------------------------------------------
#ifdef SP_GAME
		if (mod == MOD_SABER || mod == MOD_FLECHETTE || mod == MOD_FLECHETTE_ALT || mod == MOD_DISRUPTOR || mod ==
			MOD_LIGHTNING_STRIKE)
		{
#else
		if (mod == MOD_SABER || mod == MOD_FLECHETTE || mod == MOD_FLECHETTE_ALT_SPLASH || mod == MOD_DISRUPTOR ||
			mod == MOD_FORCE_LIGHTNING) // (2026-12-23: Lightning and Lightning Strike, as SP)
		{
#endif
			return damage;
		}

		// The Demp Completely Destroys The Shield
		//-----------------------------------------
		if (mod == MOD_DEMP2 || mod == MOD_DEMP2_ALT)
		{
			client->ps.stats[STAT_ARMOR] = 0;
			return 0;
		}

		// Otherwise, The Shield Absorbs As Much Damage As Possible
		//----------------------------------------------------------
		const int previous_armor = client->ps.stats[STAT_ARMOR];
		client->ps.stats[STAT_ARMOR] -= damage;
		if (client->ps.stats[STAT_ARMOR] < 0)
		{
			client->ps.stats[STAT_ARMOR] = 0;
		}
		return previous_armor - client->ps.stats[STAT_ARMOR];
	}

	if (client->NPC_class == CLASS_GALAKMECH)
	{
		//special case
		if (client->ps.stats[STAT_ARMOR] <= 0)
		{
			//no shields
			client->ps.powerups[PW_GALAK_SHIELD] = 0;
			return 0;
		}
		//shields take all the damage
		client->ps.stats[STAT_ARMOR] -= damage;
		if (client->ps.stats[STAT_ARMOR] <= 0)
		{
			client->ps.powerups[PW_GALAK_SHIELD] = 0;
			client->ps.stats[STAT_ARMOR] = 0;
		}
		return damage;
	}

#ifdef SP_GAME
	if (client->NPC_class == CLASS_VADER) // Vader takes half fire damage
	{
		if (mod == MOD_LAVA)
		{
			return damage / 2;
		}
	}

	if (G_ControlledByPlayer(ent) && ent->client->ps.powerups[PW_GALAK_SHIELD])
	{
		//special case
		if (client->ps.stats[STAT_ARMOR] <= 0)
		{
			//no shields
			client->ps.powerups[PW_GALAK_SHIELD] = 0;
			return 0;
		}
		//shields take all the damage
		client->ps.stats[STAT_ARMOR] -= damage;
		if (client->ps.stats[STAT_ARMOR] <= 0)
		{
			client->ps.powerups[PW_GALAK_SHIELD] = 0;
			client->ps.stats[STAT_ARMOR] = 0;
		}
		return damage;
	}
#else
	if (client->pers.botclass == BCLASS_VADER) // Vader takes half fire damage
	{
		if (mod == MOD_BURNING || mod == MOD_LAVA)
		{
			return damage / 2;
		}
	}

	if (client->NPC_class == CLASS_VEHICLE
		&& ent->m_pVehicle
		&& ent->client->ps.electrifyTime > level.time)
	{
		//ion-cannon has disabled this ship's shields, take damage on hull!
		return 0;
	}
#endif
	// armor
	const int count = client->ps.stats[STAT_ARMOR];

	// No damage to entity until armor is at less than 50% strength
	if (count > client->ps.stats[STAT_MAX_HEALTH] / 2) // MAX_HEALTH is considered max armor. Or so I'm told.
	{
		save = damage;
	}
	else
	{
		if (!ent->s.number && client->NPC_class == CLASS_ATST)
		{
			//player in ATST... armor takes *all* the damage
			save = damage;
		}
		else
		{
#ifdef SP_GAME
			save = ceil(static_cast<float>(damage) * ARMOR_PROTECTION);
#else
			save = ceil((float)damage * (G_SPShieldRule() ? SP_ARMOR_PROTECTION : ARMOR_PROTECTION));
#endif
		}
	}

	//Always round up
	if (damage == 1)
	{
		if (client->ps.stats[STAT_ARMOR] > 0)
			client->ps.stats[STAT_ARMOR] -= save;
		//WTF? returns false 0 if armor absorbs only 1 point of damage
		return 0;
	}

	if (save >= count)
		save = count;

	if (!save)
		return 0;

#ifdef SP_GAME
	client->ps.stats[STAT_ARMOR] -= save;

	return save;
}

extern void NPC_SetPainEvent(gentity_t* self);
extern qboolean PM_FaceProtectAnim(int anim);
extern qboolean Boba_StopKnockdown(gentity_t* self, const gentity_t* pusher, const vec3_t push_dir,
	qboolean force_knockdown = qfalse);
extern qboolean Jedi_StopKnockdown(gentity_t* self, const vec3_t push_dir);
#else
	if (dflags & DAMAGE_HALF_ARMOR_REDUCTION) // Armor isn't whittled so easily by sniper shots.
	{
		client->ps.stats[STAT_ARMOR] -= (int)(save * ARMOR_REDUCTION_FACTOR);
	}
	else
	{
		client->ps.stats[STAT_ARMOR] -= save;
	}

	return save;
}

void G_Knockdown(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, const qboolean breakSaberLock);
extern qboolean g_standard_humanoid(gentity_t* self);

/*
================
RaySphereIntersections
================
*/
static int RaySphereIntersections(vec3_t origin, const float radius, vec3_t point, vec3_t dir, vec3_t intersections[2])
{
	float t = 0.0f;

	//	| origin - (point + t * dir) | = radius
	//	a = dir[0]^2 + dir[1]^2 + dir[2]^2;
	//	b = 2 * (dir[0] * (point[0] - origin[0]) + dir[1] * (point[1] - origin[1]) + dir[2] * (point[2] - origin[2]));
	//	c = (point[0] - origin[0])^2 + (point[1] - origin[1])^2 + (point[2] - origin[2])^2 - radius^2;

	// normalize dir so a = 1
	VectorNormalize(dir);
	const float b = 2 * (dir[0] * (point[0] - origin[0]) + dir[1] * (point[1] - origin[1]) + dir[2] * (point[2] - origin
		[2]));
	const float c = (point[0] - origin[0]) * (point[0] - origin[0]) +
		(point[1] - origin[1]) * (point[1] - origin[1]) +
		(point[2] - origin[2]) * (point[2] - origin[2]) -
		radius * radius;

	const float d = b * b - 4 * c;
	if (d > 0)
	{
		t = (-b + sqrt(d)) / 2;
		VectorMA(point, t, dir, intersections[0]);
		t = (-b - sqrt(d)) / 2;
		VectorMA(point, t, dir, intersections[1]);
		return 2;
	}
	if (d == 0)
	{
		t = -b / 2;
		VectorMA(point, t, dir, intersections[0]);
		return 1;
	}
	return 0;
}

/*
===================================
rww - beginning of the majority of the dismemberment and location based damage code.
===================================
*/
char* hitLocName[HL_MAX] =
{
	"none", //HL_NONE = 0,
	"right foot", //HL_FOOT_RT,
	"left foot", //HL_FOOT_LT,
	"right leg", //HL_LEG_RT,
	"left leg", //HL_LEG_LT,
	"waist", //HL_WAIST,
	"back right shoulder", //HL_BACK_RT,
	"back left shoulder", //HL_BACK_LT,
	"back", //HL_BACK,
	"front right shouler", //HL_CHEST_RT,
	"front left shoulder", //HL_CHEST_LT,
	"chest", //HL_CHEST,
	"right arm", //HL_ARM_RT,
	"left arm", //HL_ARM_LT,
	"right hand", //HL_HAND_RT,
	"left hand", //HL_HAND_LT,
	"head", //HL_HEAD
	"generic1", //HL_GENERIC1,
	"generic2", //HL_GENERIC2,
	"generic3", //HL_GENERIC3,
	"generic4", //HL_GENERIC4,
	"generic5", //HL_GENERIC5,
	"generic6" //HL_GENERIC6
};

static void G_GetDismemberLoc(const gentity_t* self, vec3_t bolt_point, const int limb_type)
{
	//Just get the general area without using server-side ghoul2
	vec3_t fwd = { 0 }, right = { 0 }, up = { 0 };

	AngleVectors(self->r.currentAngles, fwd, right, up);

	VectorCopy(self->r.currentOrigin, bolt_point);

	switch (limb_type)
	{
	case G2_MODELPART_HEAD:
		bolt_point[0] += up[0] * 24;
		bolt_point[1] += up[1] * 24;
		bolt_point[2] += up[2] * 24;
		break;
	case G2_MODELPART_WAIST:
		bolt_point[0] += up[0] * 4;
		bolt_point[1] += up[1] * 4;
		bolt_point[2] += up[2] * 4;
		break;
	case G2_MODELPART_LARM:
		bolt_point[0] += up[0] * 18;
		bolt_point[1] += up[1] * 18;
		bolt_point[2] += up[2] * 18;

		bolt_point[0] -= right[0] * 10;
		bolt_point[1] -= right[1] * 10;
		bolt_point[2] -= right[2] * 10;
		break;
	case G2_MODELPART_RARM:
		bolt_point[0] += up[0] * 18;
		bolt_point[1] += up[1] * 18;
		bolt_point[2] += up[2] * 18;

		bolt_point[0] += right[0] * 10;
		bolt_point[1] += right[1] * 10;
		bolt_point[2] += right[2] * 10;
		break;
	case G2_MODELPART_RHAND:
		bolt_point[0] += up[0] * 8;
		bolt_point[1] += up[1] * 8;
		bolt_point[2] += up[2] * 8;

		bolt_point[0] += right[0] * 10;
		bolt_point[1] += right[1] * 10;
		bolt_point[2] += right[2] * 10;
		break;
	case G2_MODELPART_LLEG:
		bolt_point[0] -= up[0] * 4;
		bolt_point[1] -= up[1] * 4;
		bolt_point[2] -= up[2] * 4;

		bolt_point[0] -= right[0] * 10;
		bolt_point[1] -= right[1] * 10;
		bolt_point[2] -= right[2] * 10;
		break;
	case G2_MODELPART_RLEG:
		bolt_point[0] -= up[0] * 4;
		bolt_point[1] -= up[1] * 4;
		bolt_point[2] -= up[2] * 4;

		bolt_point[0] += right[0] * 10;
		bolt_point[1] += right[1] * 10;
		bolt_point[2] += right[2] * 10;
		break;
	default:
		break;
	}
}

// where the server's traces have the body (one that hangs in a grip: not at ps.origin, g_ragphys.c)
static void G_BodyModelPlace(const gentity_t* ent, vec3_t place)
{
	if (!G_JoltRagLedPlace(ent, place))
	{
		VectorCopy(ent->client->ps.origin, place);
	}
}

void G_GetDismemberBolt(gentity_t* self, vec3_t bolt_point, const int limbType) // (also g_ICARUScb.c)
{
	vec3_t properOrigin = { 0 }, properAngles = { 0 }, add_vel = { 0 };
	//matrix3_t legAxis;
	mdxaBone_t boltMatrix = { 0 };
	float f_v_speed = 0;
	const char* rotate_bone = NULL;

	switch (limbType)
	{
	case G2_MODELPART_HEAD:
		rotate_bone = "cranium";
		break;
	case G2_MODELPART_WAIST:
		if (BG_AnimSetIsHumanoidLike(self->localAnimIndex))
		{
			//humanoid
			rotate_bone = "thoracic";
		}
		else
		{
			rotate_bone = "pelvis";
		}
		break;
	case G2_MODELPART_LARM:
		rotate_bone = "lradius";
		break;
	case G2_MODELPART_RARM:
		rotate_bone = "rradius";
		break;
	case G2_MODELPART_RHAND:
		rotate_bone = "rhand";
		break;
	case G2_MODELPART_LHAND:
		rotate_bone = "lhand";
		break;
	case G2_MODELPART_LLEG:
		rotate_bone = "ltibia";
		break;
	case G2_MODELPART_RLEG:
		rotate_bone = "rtibia";
		break;
	default:
		rotate_bone = "rtibia";
		break;
	}

	const int use_bolt = trap->G2API_AddBolt(self->ghoul2, 0, rotate_bone);

	G_BodyModelPlace(self, properOrigin);
	VectorCopy(self->client->ps.viewangles, properAngles);

	//try to predict the origin based on velocity so it's more like what the client is seeing
	VectorCopy(self->client->ps.velocity, add_vel);
	VectorNormalize(add_vel);

	if (self->client->ps.velocity[0] < 0)
	{
		f_v_speed += -self->client->ps.velocity[0];
	}
	else
	{
		f_v_speed += self->client->ps.velocity[0];
	}
	if (self->client->ps.velocity[1] < 0)
	{
		f_v_speed += -self->client->ps.velocity[1];
	}
	else
	{
		f_v_speed += self->client->ps.velocity[1];
	}
	if (self->client->ps.velocity[2] < 0)
	{
		f_v_speed += -self->client->ps.velocity[2];
	}
	else
	{
		f_v_speed += self->client->ps.velocity[2];
	}

	f_v_speed *= G_JoltRagLed(self) ? 0.0f : 0.08f; // (a body that hangs in a grip is where it is)

	properOrigin[0] += add_vel[0] * f_v_speed;
	properOrigin[1] += add_vel[1] * f_v_speed;
	properOrigin[2] += add_vel[2] * f_v_speed;

	properAngles[0] = 0;
	properAngles[1] = self->client->ps.viewangles[YAW];
	properAngles[2] = 0;

	trap->G2API_GetBoltMatrix(self->ghoul2, 0, use_bolt, &boltMatrix, properAngles, properOrigin, level.time, NULL,
		self->modelScale);

	bolt_point[0] = boltMatrix.matrix[0][3];
	bolt_point[1] = boltMatrix.matrix[1][3];
	bolt_point[2] = boltMatrix.matrix[2][3];

	trap->G2API_GetBoltMatrix(self->ghoul2, 1, 0, &boltMatrix, properAngles, properOrigin, level.time, NULL,
		self->modelScale);

	if (self->client && limbType == G2_MODELPART_RHAND)
	{
		//Make some saber hit sparks over the severed wrist area
		vec3_t boltAngles = { 0 };

		boltAngles[0] = -boltMatrix.matrix[0][1];
		boltAngles[1] = -boltMatrix.matrix[1][1];
		boltAngles[2] = -boltMatrix.matrix[2][1];

		gentity_t* te = G_TempEntity(bolt_point, EV_SABER_BODY_HIT);
		te->s.otherEntityNum = self->s.number;
		te->s.otherentityNum2 = ENTITYNUM_NONE;
		te->s.weapon = 0; //saberNum
		te->s.legsAnim = 0; //bladeNum

		VectorCopy(bolt_point, te->s.origin);
		VectorCopy(boltAngles, te->s.angles);

		if (!te->s.angles[0] && !te->s.angles[1] && !te->s.angles[2])
		{
			//don't let it play with no direction
			te->s.angles[1] = 1;
		}

		te->s.eventParm = 16; //lots of sparks
	}
}

static void LimbTouch(gentity_t* self, gentity_t* other, trace_t* trace)
{}

// DH 2026-11-30 (g_limbPhysics, as in single player): a cut-off part lands, slides and comes to lie like a thing.
// ExPhys made it fall as through oil (its speed went down by a tenth every step, in the air too) and come back off
// the floor with MORE than it came in with (bounce 1.2 .. 1.4). Here epVelocity is the part's speed in units/s
// (genericValue6: taken over from ExPhys' units - per tenth of a second, at 20 steps a second), the map's gravity pulls
// it, off a surface it comes back with a third, friction takes as much of its speed along the surface as it hits it
// hard, on the floor it slides (genericValue8) and is braked, slow it lies (genericValue7 = when its ground is looked
// at next).
#define LIMB_MP_RESTITUTION 0.3f
#define LIMB_MP_FRICTION 0.55f
#define LIMB_MP_STEP 0.05f
// DH 2026-12-03 (as single player g_combat.cpp LimbSpin / LimbFlop / LimbWater / LimbStuck / LimbGround): a part tumbles
// about all three axes as it flies, flops flat as it slides, turns flat where it comes to lie, is slowed and carried by
// water, rides lifts, does not hop for ever between two steep faces and goes when it falls out of the world.
// (genericValue9 = when it is looked at for "gets nowhere" next, pos3 = where it was then; genericValue10 = when it last
// touched something or was set going; waterlevel = in water; attackDebounceTime = its next sight event)
#define LIMB_MP_SPIN_MAX 720.0f
#define LIMB_MP_FLOP_RATE 7.0f
#define LIMB_MP_WATER_DRAG 3.0f
#define LIMB_MP_WATER_LIFT 0.8f

// a trunk piece is heavy: a classic waist cut or a saber slice piece of the trunk (its box is 6)
static qboolean G_LimbHeavyMP(const gentity_t* ent)
{
	return ent->s.modelGhoul2 == G2_MODELPART_WAIST || (ent->s.modelGhoul2 == G2_MODELPART_SLICE && ent->r.maxs[0] >= 6.0f)
		? qtrue : qfalse;
}

// the spin from here on: 'keep' of what it has, and a new part that goes with 'speed' (pitch most: end over end)
static void G_LimbSpinMP(gentity_t* ent, const float keep, const float speed)
{
	static const float part[3] = { 0.9f, 0.35f, 0.6f };
	int i;
	BG_EvaluateTrajectory(&ent->s.apos, level.time, ent->r.currentAngles);
	for (i = 0; i < 3; i++)
	{
		float rate = (ent->s.apos.trType == TR_LINEAR ? ent->s.apos.trDelta[i] * keep : 0.0f) + Q_flrand(-1.0f, 1.0f) * speed * part[i];
		if (rate > LIMB_MP_SPIN_MAX)
		{
			rate = LIMB_MP_SPIN_MAX;
		}
		else if (rate < -LIMB_MP_SPIN_MAX)
		{
			rate = -LIMB_MP_SPIN_MAX;
		}
		ent->s.apos.trDelta[i] = rate;
	}
	VectorCopy(ent->r.currentAngles, ent->s.apos.trBase);
	ent->s.apos.trTime = level.time;
	ent->s.apos.trType = TR_LINEAR;
}

// the pose a part comes to lie in. A saber slice piece is the body's own model, pitch 0 and roll 0 is UPRIGHT: it lies
// when its pitch or its roll is 90 either way (the nearer of the two goes there). A head lies at any pitch and roll
// (single player: limb_pitch_base / limb_roll_base -1); any other limb flat: pitch and roll 0 or 180.
static void G_LimbFlatAnglesMP(const gentity_t* ent, const vec3_t ang, vec3_t flat)
{
	VectorCopy(ang, flat);
	if (ent->s.modelGhoul2 == G2_MODELPART_SLICE)
	{
		const float pitch = AngleNormalize180(ang[0]), roll = AngleNormalize180(ang[2]);
		if (fabsf(90.0f - fabsf(pitch)) <= fabsf(90.0f - fabsf(roll)))
		{
			flat[0] = pitch < 0.0f ? -90.0f : 90.0f;
		}
		else
		{
			flat[2] = roll < 0.0f ? -90.0f : 90.0f;
		}
		return;
	}
	if (ent->s.modelGhoul2 == G2_MODELPART_HEAD)
	{
		return;
	}
	flat[0] = ang[0] > 90.0f || ang[0] < -90.0f ? 180.0f : 0.0f;
	flat[2] = ang[2] > 90.0f || ang[2] < -90.0f ? 180.0f : 0.0f;
}

// on the floor it flops: pitch and roll go to the pose it will lie in; 'yaw_keep' of its turn about the upright axis stays
static void G_LimbFlopMP(gentity_t* ent, const float yaw_keep)
{
	const float yaw_rate = ent->s.apos.trType == TR_LINEAR ? ent->s.apos.trDelta[1] * yaw_keep : 0.0f;
	vec3_t flat = { 0 };
	int i;
	BG_EvaluateTrajectory(&ent->s.apos, level.time, ent->r.currentAngles);
	for (i = 0; i < 3; i++)
	{
		ent->r.currentAngles[i] = AngleNormalize180(ent->r.currentAngles[i]);
	}
	G_LimbFlatAnglesMP(ent, ent->r.currentAngles, flat);
	ent->s.apos.trDelta[0] = AngleNormalize180(flat[0] - ent->r.currentAngles[0]) * LIMB_MP_FLOP_RATE;
	ent->s.apos.trDelta[1] = yaw_rate;
	ent->s.apos.trDelta[2] = AngleNormalize180(flat[2] - ent->r.currentAngles[2]) * LIMB_MP_FLOP_RATE;
	VectorCopy(ent->r.currentAngles, ent->s.apos.trBase);
	ent->s.apos.trTime = level.time;
	ent->s.apos.trType = TR_LINEAR;
}

// it has come to lie: it turns flat, as fast as far it has to turn (90 degrees in half a second, a second at most)
static void G_LimbLayFlatMP(gentity_t* ent)
{
	vec3_t flat = { 0 };
	float most = 0.0f;
	int i, flat_ms = 0;
	BG_EvaluateTrajectory(&ent->s.apos, level.time, ent->r.currentAngles);
	for (i = 0; i < 3; i++)
	{
		ent->r.currentAngles[i] = AngleNormalize180(ent->r.currentAngles[i]);
	}
	G_LimbFlatAnglesMP(ent, ent->r.currentAngles, flat);
	VectorCopy(ent->r.currentAngles, ent->s.apos.trBase);
	for (i = 0; i < 3; i++)
	{
		ent->s.apos.trDelta[i] = AngleNormalize180(flat[i] - ent->r.currentAngles[i]);
	}
	ent->s.apos.trDelta[1] = 0.0f;
	ent->s.apos.trTime = level.time;
	ent->s.apos.trDuration = 1000;
	ent->s.apos.trType = TR_LINEAR_STOP;
	most = fabsf(ent->s.apos.trDelta[0]) > fabsf(ent->s.apos.trDelta[2]) ? fabsf(ent->s.apos.trDelta[0]) : fabsf(ent->s.apos.trDelta[2]);
	flat_ms = 120 + (int)(most * 4.0f);
	if (flat_ms < 1000)
	{
		VectorScale(ent->s.apos.trDelta, 1000.0f / flat_ms, ent->s.apos.trDelta);
		ent->s.apos.trDuration = flat_ms;
	}
}

static void G_LimbRestMP(gentity_t* ent, const int ground)
{
	VectorClear(ent->epVelocity);
	ent->epGravFactor = 0;
	ent->genericValue8 = 0;
	ent->genericValue7 = level.time + 100;
	ent->genericValue9 = 0;
	ent->s.groundEntityNum = ground;
	G_LimbLayFlatMP(ent);
}

// g_limbbody.c (g_limbBody): a part that moves as a body with its real shape
extern void G_LimbBodyStart(gentity_t* part, gentity_t* body, const char* anchor_bone, int slot, const float* bone_plane);
extern qboolean G_LimbBodyThink(gentity_t* ent, float* hardest_out, vec3_t hit_at, vec3_t hit_normal);
extern qboolean G_LimbBodyGoing(gentity_t* ent);
extern qboolean G_LimbBodyHas(const gentity_t* ent);

// a part has been set going (pushed, pulled, kicked, let go): its tumble starts over, "gets nowhere" is looked at anew
static void G_LimbSetGoingMP(gentity_t* ent)
{
	const float speed = VectorLength(ent->epVelocity);
	ent->genericValue6 = 1; // its speed is in units/s
	ent->genericValue7 = 0;
	ent->genericValue8 = 0;
	ent->genericValue9 = 0;
	ent->genericValue10 = level.time;
	ent->s.groundEntityNum = ENTITYNUM_NONE;
	if (G_LimbBodyGoing(ent))
	{
		return; // a body: it takes the speed at its next think, and tumbles by its own shape
	}
	G_LimbSpinMP(ent, 0.0f, speed > 120.0f ? speed : 120.0f);
}

// water (lava, slime): a splash where a fast part goes in; 'was' = where it was a step ago
static void G_LimbWaterMP(gentity_t* ent, const vec3_t was)
{
	const qboolean in_water = trap->PointContents(ent->r.currentOrigin, ent->s.number) & MASK_WATER ? qtrue : qfalse;
	if (in_water && !ent->waterlevel && VectorLength(ent->epVelocity) > 100.0f)
	{
		trace_t surface = { 0 };
		trap->Trace(&surface, was, NULL, NULL, ent->r.currentOrigin, ent->s.number, MASK_WATER, qfalse, 0, 0);
		if (surface.fraction < 1.0f && !surface.startsolid)
		{
			vec3_t up = { -90.0f, 0.0f, 0.0f };
			G_PlayEffectID(G_EffectIndex(surface.contents & CONTENTS_LAVA ? "env/lava_splash"
				: surface.contents & CONTENTS_SLIME ? "env/acid_splash" : "env/water_impact"), surface.endpos, up);
		}
	}
	ent->waterlevel = in_water ? 1 : 0;
}

// a part that lies: is what it lies on still there? qtrue = this think is done (it was lifted onto what moved into it,
// or rides something that moves); a part whose floor has gone falls (genericValue7 0)
static qboolean G_LimbGroundMP(gentity_t* ent)
{
	trace_t down = { 0 };
	vec3_t below = { 0 };
	VectorCopy(ent->r.currentOrigin, below);
	below[2] -= 4.0f;
	trap->Trace(&down, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, below, ent->s.number, ent->clipmask, qfalse, 0, 0);
	if (down.startsolid || down.allsolid)
	{
		// something has moved into it: onto its top, if that is within 48 units (else it is in the world for good)
		trace_t top = { 0 };
		vec3_t above = { 0 };
		VectorCopy(ent->r.currentOrigin, above);
		above[2] += 48.0f;
		trap->Trace(&top, above, ent->r.mins, ent->r.maxs, ent->r.currentOrigin, ent->s.number, ent->clipmask, qfalse, 0, 0);
		if (!top.startsolid && !top.allsolid && top.fraction < 1.0f)
		{
			top.endpos[2] += 1.0f;
			G_SetOrigin(ent, top.endpos);
			trap->LinkEntity((sharedEntity_t*)ent);
		}
		return qtrue;
	}
	if (down.fraction == 1.0f)
	{
		// nothing under it any more: it falls
		VectorClear(ent->epVelocity);
		ent->genericValue6 = 1;
		ent->genericValue7 = 0;
		ent->genericValue9 = 0;
		ent->genericValue10 = level.time;
		ent->s.groundEntityNum = ENTITYNUM_NONE;
		return qfalse;
	}
	if (down.entityNum < ENTITYNUM_WORLD && g_entities[down.entityNum].inuse && g_entities[down.entityNum].s.pos.trType != TR_STATIONARY)
	{
		// on something that moves (a lift going down): it stays on it
		down.endpos[2] += 1.0f;
		G_SetOrigin(ent, down.endpos);
		trap->LinkEntity((sharedEntity_t*)ent);
	}
	ent->s.groundEntityNum = down.entityNum;
	return qtrue;
}

// --- DH 2026-12-03, as single player stage A (g_combat.cpp LimbThud, G_LimbKick, G_LimbBlast, G_LimbSaberSweep,
// G_LimbFeet): what an impact sounds and looks like (g_limbEffects), and what else moves the parts (g_limbPhysics) ---
static void LimbThink(gentity_t* ent);

// only the living bleed (not droids, not things)
static qboolean G_LimbBleedsMP(const gentity_t* limb)
{
	const int num = limb->s.modelIndex >= 0 ? limb->s.modelIndex : limb->s.otherentityNum2;
	const gentity_t* owner = num >= 0 && num < ENTITYNUM_WORLD ? &g_entities[num] : NULL;
	if (!owner || !owner->inuse || !owner->client)
	{
		return qfalse;
	}
	switch (owner->client->NPC_class)
	{
	case CLASS_ATST:
	case CLASS_GONK:
	case CLASS_INTERROGATOR:
	case CLASS_MARK1:
	case CLASS_MARK2:
	case CLASS_MOUSE:
	case CLASS_PROBE:
	case CLASS_PROTOCOL:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_REMOTE:
	case CLASS_SEEKER:
	case CLASS_SENTRY:
	case CLASS_SBD:
	case CLASS_BATTLEDROID:
	case CLASS_DROIDEKA:
	case CLASS_OBJECT:
	case CLASS_ASSASSIN_DROID:
	case CLASS_SABER_DROID:
		return qfalse;
	default:
		return qtrue;
	}
}

// a part comes down hard ('into' = its speed into the surface): a thud (a trunk piece: a body's fall; a small part: the
// light body_slam - "why is the cut off bodypart giving off a blaster impact sound when dropped"), and a blood mark
// where it hit (the client draws it: EV_LIMB_MARK). useDebounceTime = when this part may thud again.
static void G_LimbThudMP(gentity_t* ent, const trace_t* trace, const float into)
{
	static int s_thudTime = 0, s_thudCount = 0; // three at most in 100 ms: a heap of parts is one noise
	const qboolean big = G_LimbHeavyMP(ent);
	if (into < 150.0f || level.time < ent->useDebounceTime || !g_limbEffects.integer)
	{
		return;
	}
	ent->useDebounceTime = level.time + 400;
	if (level.time - s_thudTime > 100 || level.time < s_thudTime)
	{
		s_thudTime = level.time;
		s_thudCount = 0;
	}
	if (s_thudCount++ < 3)
	{
		G_Sound(ent, CHAN_BODY, G_SoundIndex(big ? va("sound/player/bodyfall_human%d.wav", Q_irand(1, 3))
			: va("sound/effects/body_slam%d.wav", Q_irand(1, 2))));
	}
	if (trace->plane.normal[2] > -0.5f && G_LimbBleedsMP(ent))
	{
		vec3_t mark_pos;
		VectorCopy(trace->endpos, mark_pos); // G_TempEntity takes a non-const vec3_t (C4090)
		gentity_t* te = G_TempEntity(mark_pos, EV_LIMB_MARK);
		VectorCopy(trace->plane.normal, te->s.origin2);
		te->s.eventParm = big || into > 300.0f ? 9 : 5;
	}
}

// a part gets a speed from outside (a blast, a blade, a foot): 'add' goes on top of the speed it has, it wakes if it lay
void G_LimbKickMP(gentity_t* limb, const vec3_t add)
{
	if (!limb || !limb->inuse || limb->client || limb->think != LimbThink || !g_limbPhysics.integer)
	{
		return;
	}
	if (limb->genericValue2 > level.time)
	{
		return; // held in the grip
	}
	if (!limb->genericValue6)
	{
		VectorScale(limb->epVelocity, 2.0f, limb->epVelocity); // (still in ExPhys' units)
	}
	VectorAdd(limb->epVelocity, add, limb->epVelocity);
	G_LimbSetGoingMP(limb);
	if (limb->speed < level.time + 6000)
	{
		limb->speed = level.time + 6000; // it does not vanish in flight
	}
}

// an explosion - or a shot that lands next to them - throws the parts within 'radius': away from it and up, less the
// further they are, not through a wall. 'strength' = units/s right at its centre.
void G_LimbBlast(const vec3_t origin, const float radius, const float strength)
{
	static int blast_list[MAX_GENTITIES]; // (static: too big for the stack; nothing in here comes back in)
	vec3_t mins = { 0 }, maxs = { 0 };
	int i, count;
	if (radius < 8.0f || strength < 40.0f || !g_limbPhysics.integer)
	{
		return;
	}
	for (i = 0; i < 3; i++)
	{
		mins[i] = origin[i] - radius;
		maxs[i] = origin[i] + radius;
	}
	count = trap->EntitiesInBox(mins, maxs, blast_list, MAX_GENTITIES);
	for (i = 0; i < count; i++)
	{
		gentity_t* limb = &g_entities[blast_list[i]];
		trace_t tr = { 0 };
		vec3_t dir = { 0 }, add = { 0 };
		float dist = 0.0f, push = 0.0f;
		if (!limb->inuse || limb->client || limb->think != LimbThink)
		{
			continue;
		}
		VectorSubtract(limb->r.currentOrigin, origin, dir);
		dist = VectorNormalize(dir);
		if (dist >= radius)
		{
			continue;
		}
		trap->Trace(&tr, origin, NULL, NULL, limb->r.currentOrigin, ENTITYNUM_NONE, MASK_SOLID, qfalse, 0, 0);
		if (tr.fraction < 1.0f && !tr.startsolid)
		{
			continue; // a wall between
		}
		push = strength * (1.0f - dist / radius) * (G_LimbHeavyMP(limb) ? 0.65f : 1.0f) * Q_flrand(0.85f, 1.15f);
		if (push < 40.0f)
		{
			continue;
		}
		if (dist < 1.0f)
		{
			VectorSet(dir, 0.0f, 0.0f, 1.0f);
		}
		dir[2] += 0.5f; // up and away
		VectorNormalize(dir);
		VectorScale(dir, push, add);
		G_LimbKickMP(limb, add);
	}
}

// someone who runs kicks the parts that lie at his feet along a little (a trunk piece is only nudged)
void G_LimbFeet(const gentity_t* ent)
{
	static int s_feetTime[MAX_GENTITIES];
	static int feet_list[MAX_GENTITIES];
	const float* v = NULL;
	vec3_t mins = { 0 }, maxs = { 0 };
	int i, count, n;
	if (!ent || !ent->client || ent->health <= 0 || ent->client->ps.groundEntityNum == ENTITYNUM_NONE || !g_limbPhysics.integer)
	{
		return;
	}
	v = ent->client->ps.velocity;
	if (v[0] * v[0] + v[1] * v[1] < 150.0f * 150.0f)
	{
		return;
	}
	n = ent->s.number;
	if (level.time >= s_feetTime[n] && level.time - s_feetTime[n] < 100)
	{
		return;
	}
	s_feetTime[n] = level.time;
	VectorSet(mins, ent->r.currentOrigin[0] - 18.0f, ent->r.currentOrigin[1] - 18.0f, ent->r.currentOrigin[2] + ent->r.mins[2] - 2.0f);
	VectorSet(maxs, ent->r.currentOrigin[0] + 18.0f, ent->r.currentOrigin[1] + 18.0f, ent->r.currentOrigin[2] + ent->r.mins[2] + 14.0f);
	count = trap->EntitiesInBox(mins, maxs, feet_list, MAX_GENTITIES);
	for (i = 0; i < count; i++)
	{
		gentity_t* limb = &g_entities[feet_list[i]];
		vec3_t add = { 0 };
		float part = 0.0f;
		if (!limb->inuse || limb->client || limb->think != LimbThink || !limb->genericValue7 || level.time < limb->fly_sound_debounce_time)
		{
			continue;
		}
		part = (G_LimbHeavyMP(limb) ? 0.3f : 0.65f) * Q_flrand(0.8f, 1.2f);
		VectorSet(add, v[0] * part + Q_flrand(-40.0f, 40.0f), v[1] * part + Q_flrand(-40.0f, 40.0f), Q_flrand(40.0f, 90.0f));
		limb->fly_sound_debounce_time = level.time + 500;
		G_LimbKickMP(limb, add);
	}
}

// --- DH 2026-12-03, as single player (wp_saber.cpp WP_GripHoldLimb / WP_GripDropLimb): a part held by Force Grip or
// Force Grasp (w_force.c DoGripLimbMP). It is moved HERE, every frame it is held, with its own trace, while its own
// physics rests (genericValue2 = until when it counts as held, genericValue3 = the last frame it was moved). ---
qboolean G_LimbIsPartMP(const gentity_t* ent)
{
	return ent && ent->inuse && !ent->client && ent->think == LimbThink && ent->classname && !Q_stricmp(ent->classname, "playerlimb")
		? qtrue : qfalse;
}

// it comes to 'to' quickly (8 / s, at most 500 u/s); against a wall or the floor it is held there, not thrown on
void G_LimbHoldMP(gentity_t* limb, const vec3_t to)
{
	trace_t tr = { 0 };
	vec3_t vel = { 0 }, next = { 0 };
	float speed = 0.0f;
	int ms = level.time - limb->genericValue3, lift = 0;
	if (!G_LimbIsPartMP(limb) || ms == 0)
	{
		return;
	}
	if (ms < 0 || ms > 100)
	{
		ms = 50; // the first frame of this hold
	}
	limb->genericValue3 = level.time;
	VectorSubtract(to, limb->r.currentOrigin, vel);
	VectorScale(vel, 8.0f, vel);
	speed = VectorLength(vel);
	if (speed > 500.0f)
	{
		VectorScale(vel, 500.0f / speed, vel);
	}
	VectorMA(limb->r.currentOrigin, ms * 0.001f, vel, next);
	trap->Trace(&tr, limb->r.currentOrigin, limb->r.mins, limb->r.maxs, next, limb->s.number, limb->clipmask, qfalse, 0, 0);
	for (lift = 4; lift <= 16 && (tr.startsolid || tr.allsolid); lift += 4)
	{
		// (its box can sit in the floor where it lay: from where it is free)
		vec3_t from = { 0 };
		VectorCopy(limb->r.currentOrigin, from);
		from[2] += (float)lift;
		trap->Trace(&tr, from, limb->r.mins, limb->r.maxs, next, limb->s.number, limb->clipmask, qfalse, 0, 0);
	}
	if (!tr.startsolid && !tr.allsolid)
	{
		G_SetOrigin(limb, tr.endpos);
		trap->LinkEntity((sharedEntity_t*)limb);
	}
	if (tr.fraction < 1.0f)
	{
		VectorClear(vel);
	}
	VectorCopy(vel, limb->epVelocity); // what it flies on with when it is let go
	limb->genericValue2 = level.time + 200;
	limb->genericValue6 = 1;
	limb->genericValue7 = 0;
	limb->genericValue8 = 0;
	limb->genericValue9 = 0;
	limb->genericValue10 = level.time;
	limb->s.groundEntityNum = ENTITYNUM_NONE;
	if (limb->speed < level.time + 6000)
	{
		limb->speed = level.time + 6000; // it does not vanish in the grip
	}
}

// let go by either power: its own physics again, thrown where it was going, tumbling
void G_LimbDropMP(gentity_t* limb)
{
	if (!G_LimbIsPartMP(limb) || limb->genericValue2 <= 0)
	{
		return;
	}
	limb->genericValue2 = 0;
	limb->s.heldByClient = 0;
	G_LimbSetGoingMP(limb);
}

static void G_LimbPhysMP(gentity_t* ent)
{
	const float gravity = g_gravity.value > 0.0f ? g_gravity.value : 800.0f;
	trace_t tr = { 0 };
	vec3_t to = { 0 }, below = { 0 }, was = { 0 };

	if (!ent->genericValue6)
	{
		VectorScale(ent->epVelocity, 2.0f, ent->epVelocity);
		G_LimbSetGoingMP(ent); // (the cut's own speed, taken over from ExPhys' units: its first tumble)
	}
	if (ent->genericValue7)
	{
		// it lies: is what it lies on still there?
		if (level.time < ent->genericValue7)
		{
			return;
		}
		ent->genericValue7 = level.time + 100;
		if (G_LimbGroundMP(ent))
		{
			return;
		}
	}
	if (ent->s.groundEntityNum == ENTITYNUM_NONE && !ent->waterlevel && ent->genericValue10 && level.time - ent->genericValue10 > 10000)
	{
		// it has fallen for ten seconds without touching anything: out of the world
		ent->think = G_FreeEntity;
		ent->nextthink = level.time;
		return;
	}
	if (level.time >= ent->genericValue9)
	{
		// it gets nowhere (wedged between two steep faces, hopping on the spot): it stops where it is
		const qboolean stuck = ent->genericValue9 && DistanceSquared(ent->r.currentOrigin, ent->pos3) < 16.0f ? qtrue : qfalse;
		VectorCopy(ent->r.currentOrigin, ent->pos3);
		ent->genericValue9 = level.time + 500;
		if (stuck)
		{
			G_LimbRestMP(ent, ENTITYNUM_WORLD);
			return;
		}
	}
	VectorCopy(ent->r.currentOrigin, below);
	below[2] -= 2.0f;
	if (ent->genericValue8)
	{
		// it slides on the floor
		trap->Trace(&tr, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, below, ent->s.number, ent->clipmask, qfalse, 0, 0);
		if (tr.fraction == 1.0f && !tr.startsolid)
		{
			ent->genericValue8 = 0; // the floor has ended under it
			ent->genericValue10 = level.time;
			ent->s.groundEntityNum = ENTITYNUM_NONE;
		}
		else
		{
			float speed = 0.0f, slower = 0.0f;
			ent->epVelocity[2] = 0.0f;
			speed = VectorLength(ent->epVelocity);
			slower = speed - LIMB_MP_FRICTION * gravity * LIMB_MP_STEP;
			if (ent->waterlevel)
			{
				slower -= LIMB_MP_WATER_DRAG * speed * LIMB_MP_STEP; // under water
			}
			if (slower < 25.0f || speed < 1.0f)
			{
				G_LimbRestMP(ent, tr.entityNum);
				return;
			}
			VectorScale(ent->epVelocity, slower / speed, ent->epVelocity);
			if (!tr.startsolid && tr.plane.normal[2] > 0.7f)
			{
				// along the floor it lies on (a slope)
				VectorMA(ent->epVelocity, -DotProduct(ent->epVelocity, tr.plane.normal), tr.plane.normal, ent->epVelocity);
			}
			// it flops flat as it goes, its turn about the upright axis dies down with its speed
			G_LimbFlopMP(ent, slower / speed);
			ent->genericValue10 = level.time;
		}
	}
	if (!ent->genericValue8)
	{
		ent->epVelocity[2] -= gravity * LIMB_MP_STEP;
		if (ent->waterlevel)
		{
			// water takes its speed and carries most of its weight: it sinks slowly
			VectorScale(ent->epVelocity, 1.0f - LIMB_MP_WATER_DRAG * LIMB_MP_STEP, ent->epVelocity);
			ent->epVelocity[2] += LIMB_MP_WATER_LIFT * gravity * LIMB_MP_STEP;
		}
	}
	VectorCopy(ent->r.currentOrigin, was);
	VectorMA(ent->r.currentOrigin, LIMB_MP_STEP, ent->epVelocity, to);
	trap->Trace(&tr, ent->r.currentOrigin, ent->r.mins, ent->r.maxs, to, ent->s.number, ent->clipmask, qfalse, 0, 0);
	if (tr.startsolid || tr.allsolid)
	{
		// it sits in the world: 4 units up if that frees it, else it lies where it is
		vec3_t up = { 0 };
		trace_t tr2 = { 0 };
		VectorCopy(ent->r.currentOrigin, up);
		up[2] += 4.0f;
		trap->Trace(&tr2, up, ent->r.mins, ent->r.maxs, up, ent->s.number, ent->clipmask, qfalse, 0, 0);
		if (!tr2.startsolid && !tr2.allsolid)
		{
			G_SetOrigin(ent, up);
			trap->LinkEntity((sharedEntity_t*)ent);
			return;
		}
		G_LimbRestMP(ent, ENTITYNUM_WORLD);
		return;
	}
	G_SetOrigin(ent, tr.endpos);
	trap->LinkEntity((sharedEntity_t*)ent);
	G_LimbWaterMP(ent, was);
	if (tr.fraction < 1.0f)
	{
		vec3_t along = { 0 };
		float into = -DotProduct(ent->epVelocity, tr.plane.normal);
		float along_len = 0.0f, left = 0.0f, bounce = 0.0f;
		VectorMA(ent->epVelocity, into, tr.plane.normal, along);
		if (into < 0.0f)
		{
			into = 0.0f;
		}
		along_len = VectorLength(along);
		left = along_len - LIMB_MP_FRICTION * (1.0f + LIMB_MP_RESTITUTION) * into;
		if (along_len > 0.0f)
		{
			VectorScale(along, left > 0.0f ? left / along_len : 0.0f, along);
		}
		bounce = into * LIMB_MP_RESTITUTION;
		ent->genericValue10 = level.time;
		G_LimbThudMP(ent, &tr, into);
		if (ent->touch && tr.entityNum != ENTITYNUM_NONE)
		{
			ent->touch(ent, &g_entities[tr.entityNum], &tr);
		}
		if (tr.plane.normal[2] > 0.7f && bounce < 60.0f)
		{
			if (left > 40.0f)
			{
				// it slides on, and flops flat as it goes (a slide that only meets the next face of an uneven floor
				// keeps its turn: a new chance spin at every seam made it twitch)
				const qboolean bump = ent->genericValue8 && into < 40.0f ? qtrue : qfalse;
				VectorCopy(along, ent->epVelocity);
				ent->genericValue8 = 1;
				if (!bump)
				{
					G_LimbSpinMP(ent, 0.5f, left);
				}
				G_LimbFlopMP(ent, 1.0f);
			}
			else
			{
				G_LimbRestMP(ent, tr.entityNum);
			}
		}
		else
		{
			VectorMA(along, bounce, tr.plane.normal, ent->epVelocity);
			ent->genericValue8 = 0;
			G_LimbSpinMP(ent, 0.5f, VectorLength(ent->epVelocity) * 0.6f);
		}
	}
}

// Force push / pull on a cut-off part (w_force.c ForceThrow): thrown up and away, each part its own speed and arc; a
// pull so that its arc and its slide end 40 units before the puller. A trunk piece is heavy (single player G_LimbTumble:
// 0.65 of the speed, thrown flatter); a slice piece goes over the way it is thrown, its top first.
void G_LimbForceMP(const gentity_t* self, gentity_t* limb, const qboolean pull)
{
	const float gravity = g_gravity.value > 0.0f ? g_gravity.value : 800.0f;
	const qboolean heavy = G_LimbHeavyMP(limb);
	const float lift = heavy ? Q_flrand(0.2f, 0.35f) : Q_flrand(0.3f, 0.55f);
	vec3_t dir = { 0 };
	float dist = 0.0f, speed = Q_flrand(380.0f, 520.0f) * (heavy ? 0.65f : 1.0f);

	if (!self || !self->client || !limb || !g_limbPhysics.integer)
	{
		return;
	}
	VectorSubtract(limb->r.currentOrigin, self->client->ps.origin, dir);
	dir[2] = 0.0f;
	dist = VectorNormalize(dir);
	if (dist < 1.0f)
	{
		AngleVectors(self->client->ps.viewangles, dir, NULL, NULL);
		dir[2] = 0.0f;
		VectorNormalize(dir);
	}
	if (pull)
	{
		// how far it goes for 1 unit/s along under 1 unit/s^2: its arc, its bounce's hop, its slide (G_LimbPhysMP)
		const float hit = LIMB_MP_FRICTION * (1.0f + LIMB_MP_RESTITUTION) * lift;
		const float left1 = 1.0f - hit > 0.0f ? 1.0f - hit : 0.0f;
		const float left2 = left1 - hit * LIMB_MP_RESTITUTION > 0.0f ? left1 - hit * LIMB_MP_RESTITUTION : 0.0f;
		const float reach = 2.0f * lift + left1 * 2.0f * LIMB_MP_RESTITUTION * lift + left2 * left2 / (2.0f * LIMB_MP_FRICTION);
		const float most = sqrtf((dist > 70.0f ? dist - 40.0f : 30.0f) * gravity / reach);
		if (speed > most)
		{
			speed = most;
		}
		VectorScale(dir, -1.0f, dir);
	}
	VectorScale(dir, speed, limb->epVelocity);
	limb->epVelocity[2] = speed * lift;
	limb->epGravFactor = 0;
	G_LimbSetGoingMP(limb);
	if (limb->s.modelGhoul2 == G2_MODELPART_SLICE && !G_LimbBodyHas(limb)) // (a body goes over by its own launch: g_limbbody.c)
	{
		// over the way it is thrown (a piece that stands: pitch is its turn about its own left, roll about its front)
		const float turn = DEG2RAD(vectoyaw(dir) - limb->r.currentAngles[1]);
		const float over = speed * 0.6f;
		int i;
		limb->s.apos.trDelta[0] += over * cosf(turn);
		limb->s.apos.trDelta[2] -= over * sinf(turn);
		for (i = 0; i < 3; i += 2)
		{
			if (limb->s.apos.trDelta[i] > LIMB_MP_SPIN_MAX)
			{
				limb->s.apos.trDelta[i] = LIMB_MP_SPIN_MAX;
			}
			else if (limb->s.apos.trDelta[i] < -LIMB_MP_SPIN_MAX)
			{
				limb->s.apos.trDelta[i] = -LIMB_MP_SPIN_MAX;
			}
		}
	}
	if (limb->speed < level.time + 6000)
	{
		limb->speed = level.time + 6000; // it does not vanish in flight
	}
}

// a saber slice piece stays as long as its body lies there (single player: "goes with it", corpse removal) - the body
// it was cut from (modelIndex), dead, with the cuts of that life (genericValue1 = its saberSliceSpawn at the cut)
static qboolean G_LimbBodyStaysMP(const gentity_t* ent)
{
	const gentity_t* body = NULL;
	if (ent->s.modelGhoul2 != G2_MODELPART_SLICE || !g_limbPhysics.integer || ent->s.modelIndex < 0 || ent->s.modelIndex >= ENTITYNUM_WORLD)
	{
		return qfalse;
	}
	body = &g_entities[ent->s.modelIndex];
	return body->inuse && body->client && body->health <= 0 && body->saberSliceCount > 0 && body->saberSliceSpawn == ent->genericValue1
		? qtrue : qfalse;
}

void LimbThink(gentity_t* ent)
{
	float mass = 0.09f;
	float bounce = 1.3f;

	switch (ent->s.modelGhoul2)
	{
	case G2_MODELPART_HEAD:
		mass = 0.08f;
		bounce = 1.4f;
		break;
	case G2_MODELPART_WAIST:
		mass = 0.1f;
		bounce = 1.2f;
		break;
	case G2_MODELPART_LARM:
	case G2_MODELPART_RARM:
	case G2_MODELPART_RHAND:
	case G2_MODELPART_LLEG:
	case G2_MODELPART_RLEG:
	default:
		break;
	}

	if (ent->speed < level.time)
	{
		if (G_LimbBodyStaysMP(ent))
		{
			ent->speed = level.time + 500;
		}
		else
		{
			ent->think = G_FreeEntity;
			ent->nextthink = level.time;
			return;
		}
	}

	if (g_limbPhysics.integer && ent->enemy && ent->enemy->inuse && level.time >= ent->attackDebounceTime)
	{
		// alert people that I am a piece of one of their friends (as single player: once per 100 ms)
		AddSightEvent(ent->enemy, ent->r.currentOrigin, 384, AEL_DISCOVERED, 0.0f);
		ent->attackDebounceTime = level.time + 100;
	}

	if (ent->s.heldByClient && ent->genericValue2 <= level.time)
	{
		ent->s.heldByClient = 0; // the grip has ended (its holder let go or died): the clients see it free again
	}
	if (ent->genericValue5 <= level.time && ent->genericValue2 <= level.time) // (not while it is held in a grip: G_LimbHoldMP)
	{
		const float gravity = 3.0f;
		float hardest = 0.0f;
		vec3_t was = { 0 }, hit_at = { 0 }, hit_normal = { 0 };
		VectorCopy(ent->r.currentOrigin, was);
		//this will be every frame by standard, but we want to compensate in case sv_fps is not 20.
		if (G_LimbBodyThink(ent, &hardest, hit_at, hit_normal))
		{
			// DH 2026-12-04: a body with its real shape (g_limbbody.c, g_limbBody)
			if (ent->think != LimbThink)
			{
				return; // (it fell out of the world)
			}
			G_LimbWaterMP(ent, was);
			if (hardest >= 150.0f)
			{
				trace_t thud;
				memset(&thud, 0, sizeof thud);
				VectorCopy(hit_at, thud.endpos);
				VectorCopy(hit_normal, thud.plane.normal);
				thud.entityNum = ENTITYNUM_WORLD;
				G_LimbThudMP(ent, &thud, hardest);
			}
		}
		else if (g_limbPhysics.integer)
		{
			G_LimbPhysMP(ent); // DH 2026-11-30: like a thing, not a hop
		}
		else
		{
			G_RunExPhys(ent, gravity, mass, bounce, qtrue, NULL, 0);
		}
		ent->genericValue5 = level.time + 50;
	}

	ent->nextthink = level.time;
}

extern qboolean BG_GetRootSurfNameWithVariant(void* ghoul2, const char* rootSurfName, char* return_surf_name, int return_size);

/*
==========================
G_Dismember

Spawns a flying limb entity and hides the corresponding
surfaces on the source ghoul2 model.

- Assumes ent has a valid ghoul2 when dismembering
- Handles team color on the spawned limb
- Uses enemy saber motion to bias limb velocity when available
==========================
*/
// (2026-12-23) a cut has taken this limb, or the one it hangs on (SP G_Dismember: the surface's NODESCENDANTS flag, G_LimbLost).
// Not asked for by "is the surface off": a skin has the surface itself off when the arm it shows is one of the parts under it
// (anakin/ep2: r_arm off, r_arm_ep2 drawn), and such an arm could not be cut off at all
static qboolean G_LimbGone(const gentity_t* ent, const int limb_type)
{
	static const char* const chain[][3] =
	{
		{ "head", "torso", NULL },{ "torso", NULL, NULL },{ "l_arm", "torso", NULL },{ "r_arm", "torso", NULL },
		{ "r_hand", "r_arm", "torso" },{ "l_leg", NULL, NULL },{ "r_leg", NULL, NULL },{ "l_hand", "l_arm", "torso" },
	};
	const int limb = limb_type - G2_MODELPART_HEAD;

	if (limb < 0 || limb >= (int)ARRAY_LEN(chain))
	{
		return qfalse;
	}
	for (int i = 0; i < 3 && chain[limb][i]; i++)
	{
		for (int variant = -1; variant < 8; variant++) // (as BG_GetRootSurfNameWithVariant: the name, then with a to h)
		{
			const int off = trap->G2API_GetSurfaceRenderStatus(ent->ghoul2, 0,
				variant < 0 ? chain[limb][i] : va("%s%c", chain[limb][i], 'a' + variant));

			if (off != -1 && off & 0x00000100) // G2SURFACEFLAG_NODESCENDANTS
			{
				return qtrue;
			}
		}
	}
	return qfalse;
}

// DH 2026-12-03 (as single player 9782711): a held body that is cut through the trunk - whoever holds it (Force Grip,
// Force Grasp) holds the cut-off upper half from then on, as a part in the grip (w_force.c DoGripLimbMP), and the body
// - pelvis and legs - is let go and falls limp. (The pelvis side of a cut is the body's entity and the grip holds the
// entity: it stayed in the air with the legs and the upper half fell.) g_gripKeepsTop 0 = the legs stay, as before.
static void G_HeldBodyGripToPieceMP(const gentity_t* ent, const gentity_t* piece)
{
	qboolean handed = qfalse;
	float speed = 0.0f;
	int i;

	if (!g_gripKeepsTop.integer || !ent || !ent->client || !piece)
	{
		return;
	}
	for (i = 0; i < level.num_entities && i < ENTITYNUM_WORLD; i++)
	{
		gentity_t* holder = &g_entities[i];
		if (!holder->inuse || !holder->client || holder == ent
			|| holder->s.number >= MAX_CLIENTS || holder->r.svFlags & SVF_BOT)
		{
			continue; // (DH 2026-12-04: players only, as 8e07421 takes parts and bodies: an NPC or bot that holds him keeps
			// the body - dead now, its grip ends -; s.heldByClient has room for client numbers only)
		}
		if (holder->client->ps.fd.forcePowersActive & 1 << FP_GRIP && holder->client->ps.fd.forceGripentity_num == ent->s.number)
		{
			holder->client->ps.fd.forceGripentity_num = piece->s.number; // (held from his next frame on, as a part he took up)
			handed = qtrue;
		}
		if (holder->client->ps.fd.forcePowersActive & 1 << FP_GRASP && holder->client->graspEntityNum == ent->s.number + 1)
		{
			holder->client->graspEntityNum = piece->s.number + 1;
			handed = qtrue;
		}
	}
	if (!handed)
	{
		return;
	}
	// the body is let go, as the grip lets a body go (WP_ForcePowerStop: its own move again), and falls limp - one who was
	// alive in the grip until this cut has no ragdoll yet: it fell in the pose of the grip and came down standing
	ent->client->ps.forceGripChangeMovetype = PM_NORMAL;
	ent->client->ps.userInt3 &= ~(1 << FLAG_RAGHELD);
	ent->client->ps.eFlags |= EF_RAG;
	speed = VectorLength(ent->client->ps.velocity);
	if (speed > 500.0f)
	{
		VectorScale(ent->client->ps.velocity, 500.0f / speed, ent->client->ps.velocity);
	}
}

void G_Dismember(const gentity_t* ent, const gentity_t* enemy, vec3_t point, const int limb_type)
{
	vec3_t new_point = { 0 }, dir = { 0 }, vel = { 0 };
	char limb_name[MAX_QPATH] = { 0 };
	char stub_name[MAX_QPATH] = { 0 };
	char stub_cap_name[MAX_QPATH] = { 0 };

	int old_team = TEAM_FREE;

	// ------------------------------------------------------------
	// Safety: ent and ent->ghoul2 must exist
	// ------------------------------------------------------------
	if (ent == NULL)
	{
		Com_Printf("G_Dismember: ent is NULL\n");
		return;
	}

	if (ent->ghoul2 == NULL)
	{
		Com_Printf("G_Dismember: ent->ghoul2 is NULL for ent %d\n", ent->s.number);
		return;
	}

	// (2026-12-22) as SP (G_DoDismemberment) and as a saber hit here (G_CheckForDismemberment): only a humanoid loses a limb, and the
	// wampa his arm. A wampa or rancor that killed a howler or a tauntaun tore a limb off it as well: such a skeleton has not the
	// bone the limb turns around, and every client dropped to the menu ("Bad boltindex (-1) trying to SetNewOrigin")
	if (ent->client != NULL && !BG_AnimSetIsHumanoidLike(ent->localAnimIndex)
		&& ent->client->NPC_class != CLASS_PROTOCOL && ent->client->NPC_class != CLASS_WAMPA)
	{
		return;
	}

	if (ent->client != NULL)
	{
		old_team = ent->client->sess.sessionTeam;
	}

	// ------------------------------------------------------------
	// Resolve limb and stub surface names based on limb_type
	// ------------------------------------------------------------
	if (limb_type == G2_MODELPART_HEAD)
	{
		Q_strncpyz(limb_name, "head", sizeof(limb_name));
		Q_strncpyz(stub_cap_name, "torso_cap_head", sizeof(stub_cap_name));
	}
	else if (limb_type == G2_MODELPART_WAIST)
	{
		Q_strncpyz(limb_name, "torso", sizeof(limb_name));
		Q_strncpyz(stub_cap_name, "hips_cap_torso", sizeof(stub_cap_name));
	}
	else if (limb_type == G2_MODELPART_LARM)
	{
		BG_GetRootSurfNameWithVariant(ent->ghoul2, "l_arm", limb_name, sizeof(limb_name));
		BG_GetRootSurfNameWithVariant(ent->ghoul2, "torso", stub_name, sizeof(stub_name));
		Com_sprintf(stub_cap_name, sizeof(stub_cap_name), "%s_cap_l_arm", stub_name);
	}
	else if (limb_type == G2_MODELPART_RARM)
	{
		BG_GetRootSurfNameWithVariant(ent->ghoul2, "r_arm", limb_name, sizeof(limb_name));
		BG_GetRootSurfNameWithVariant(ent->ghoul2, "torso", stub_name, sizeof(stub_name));
		Com_sprintf(stub_cap_name, sizeof(stub_cap_name), "%s_cap_r_arm", stub_name);
	}
	else if (limb_type == G2_MODELPART_RHAND)
	{
		BG_GetRootSurfNameWithVariant(ent->ghoul2, "r_hand", limb_name, sizeof(limb_name));
		BG_GetRootSurfNameWithVariant(ent->ghoul2, "r_arm", stub_name, sizeof(stub_name));
		Com_sprintf(stub_cap_name, sizeof(stub_cap_name), "%s_cap_r_hand", stub_name);
	}
	else if (limb_type == G2_MODELPART_LHAND)
	{
		BG_GetRootSurfNameWithVariant(ent->ghoul2, "l_hand", limb_name, sizeof(limb_name));
		BG_GetRootSurfNameWithVariant(ent->ghoul2, "l_arm", stub_name, sizeof(stub_name));
		Com_sprintf(stub_cap_name, sizeof(stub_cap_name), "%s_cap_l_hand", stub_name);
	}
	else if (limb_type == G2_MODELPART_LLEG)
	{
		BG_GetRootSurfNameWithVariant(ent->ghoul2, "l_leg", limb_name, sizeof(limb_name));
		BG_GetRootSurfNameWithVariant(ent->ghoul2, "hips", stub_name, sizeof(stub_name));
		Com_sprintf(stub_cap_name, sizeof(stub_cap_name), "%s_cap_l_leg", stub_name);
	}
	else // 2026-11-10 (audit): the "else if (limb_type == G2_MODELPART_RLEG)" branch here was the same code; merged
	{
		// Default to right leg (matches client behaviour)
		BG_GetRootSurfNameWithVariant(ent->ghoul2, "r_leg", limb_name, sizeof(limb_name));
		BG_GetRootSurfNameWithVariant(ent->ghoul2, "hips", stub_name, sizeof(stub_name));
		Com_sprintf(stub_cap_name, sizeof(stub_cap_name), "%s_cap_r_leg", stub_name);
	}

	// If the limb is already gone, don't spawn another
	if (G_LimbGone(ent, limb_type) || trap->G2API_GetSurfaceRenderStatus(ent->ghoul2, 0, limb_name) == -1)
	{
		return;
	}

	// ------------------------------------------------------------
	// Spawn the limb entity
	// ------------------------------------------------------------
	VectorCopy(point, new_point);

	gentity_t* limb = G_Spawn();
	if (limb == NULL)
	{
		Com_Printf("G_Dismember: G_Spawn failed\n");
		return;
	}

	limb->classname = "playerlimb";

	G_SetOrigin(limb, new_point);
	VectorCopy(new_point, limb->s.pos.trBase);

	limb->think = LimbThink;
	limb->touch = LimbTouch;
	limb->speed = level.time + Q_irand(8000, 16000);
	limb->nextthink = level.time + FRAMETIME;

	limb->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	limb->clipmask = MASK_SOLID | CONTENTS_THINGBOX; // (CONTENTS_THINGBOX, 2026-12-22: it lies on a crate as a body does, it fell through)
	limb->r.contents = CONTENTS_TRIGGER;
	limb->physicsObject = qtrue;

	VectorSet(limb->r.mins, -6.0f, -6.0f, -3.0f);
	VectorSet(limb->r.maxs, 6.0f, 6.0f, 6.0f);

	limb->s.g2radius = 200;
	limb->s.eType = ET_GENERAL;
	limb->s.weapon = G2_MODEL_PART;
	limb->s.modelGhoul2 = limb_type;
	limb->s.modelIndex = ent->s.number;
	limb->s.iModelScale = ent->s.iModelScale; // (2026-12-22, as SP: a youngling's arm grew to a grown-up's the moment it was cut off)
	limb->enemy = ent->enemy; // its sight event (LimbThink): whoever killed one of theirs

	if (ent->client == NULL)
	{
		limb->s.modelIndex = -1;
		limb->s.otherentityNum2 = ent->s.number;
	}

	VectorClear(limb->s.apos.trDelta);

	if (ent->client != NULL)
	{
		VectorCopy(ent->client->ps.viewangles, limb->r.currentAngles);
		VectorCopy(ent->client->ps.viewangles, limb->s.apos.trBase);
	}
	else
	{
		VectorCopy(ent->r.currentAngles, limb->r.currentAngles);
		VectorCopy(ent->r.currentAngles, limb->s.apos.trBase);
	}

	// ------------------------------------------------------------
	// ExPhys setup and initial velocity
	// ------------------------------------------------------------
	limb->epGravFactor = 0;
	VectorClear(limb->epVelocity);

	VectorSubtract(point, ent->r.currentOrigin, dir);
	VectorNormalize(dir);

	if (ent->client != NULL)
	{
		VectorCopy(ent->client->ps.velocity, vel);
	}
	else
	{
		VectorCopy(ent->s.pos.trDelta, vel);
	}

	// (2026-12-23) one a cutscene's script cut off flies as far as in single player (G_Dismember: 200 units/s a hand, 150 an arm
	// or the head, 100 the rest; twice this): the camera looks where it comes to lie there
	const qboolean by_script = ent->client != NULL && ent->s.eType == ET_NPC
		&& ent->s.userInt1 & 1 << (limb_type - G2_MODELPART_HEAD + NPC_LIMBS_CUT_SHIFT) ? qtrue : qfalse;
	const float fly = !by_script ? 80.0f : limb_type == G2_MODELPART_RHAND || limb_type == G2_MODELPART_LHAND ? 100.0f
		: limb_type == G2_MODELPART_HEAD || limb_type == G2_MODELPART_LARM || limb_type == G2_MODELPART_RARM ? 75.0f : 50.0f;

	VectorMA(vel, fly, dir, limb->epVelocity);

	// (2026-12-20, Jace: "FP_BLAST at an NPC") the part of a body that is under way - knocked back or thrown by the blow
	// that killed him (G_DeathImpulse), falling - moves from its first frame on, as single player's part does (TR_GRAVITY
	// from the cut). With its first think FRAMETIME away it stood in the air for 100 ms where it was cut, and the rest
	// of the body flew on without it. The part of a body that stands keeps the old start.
	if (VectorLengthSquared(vel) > 150.0f * 150.0f)
	{
		limb->nextthink = level.time;
	}

	// Add some vertical velocity for head/waist
	if (!by_script && (limb_type == G2_MODELPART_HEAD ||
		limb_type == G2_MODELPART_WAIST))
	{
		limb->epVelocity[2] += 10.0f;
	}

	// ------------------------------------------------------------
	// Bias velocity using enemy saber motion if available
	// ------------------------------------------------------------
	if (enemy != NULL &&
		enemy->client != NULL &&
		ent != enemy &&
		ent->s.number != enemy->s.number &&
		enemy->client->ps.weapon == WP_SABER &&
		enemy->client->olderIsValid &&
		(level.time - enemy->client->lastSaberStorageTime) < 200)
	{
		vec3_t dif = { 0 };
		float  total_distance = 0.0f;
		const float dist_scale = 1.2f;

		// Scale down initial velocity (ExPhys vs Q3 units)
		VectorScale(limb->epVelocity, 0.4f, limb->epVelocity);

		VectorSubtract(enemy->client->lastSaberBase_Always,
			enemy->client->olderSaberBase, dif);
		total_distance = VectorNormalize(dif);

		VectorScale(dif, total_distance * dist_scale, dif);
		VectorAdd(limb->epVelocity, dif, limb->epVelocity);

		if (ent->client != NULL &&
			(ent->client->ps.torsoTimer > 0 ||
				!BG_InDeathAnim(ent->client->ps.torsoAnim)))
		{
			vec3_t pre_vel = { 0 };

			VectorCopy(limb->epVelocity, pre_vel);
			pre_vel[2] = 0.0f;
			total_distance = VectorNormalize(pre_vel);

			if (total_distance < 40.0f)
			{
				const float m_amt = 40.0f;

				limb->epVelocity[0] = pre_vel[0] * m_amt;
				limb->epVelocity[1] = pre_vel[1] * m_amt;
			}
		}
		else if (ent->client != NULL)
		{
			VectorScale(limb->epVelocity, 0.3f, limb->epVelocity);
		}
	}

	// ------------------------------------------------------------
	// Hide limb surfaces on NPCs server-side
	// ------------------------------------------------------------
	if (ent->client != NULL &&
		ent->s.eType == ET_NPC &&
		limb_name[0] &&
		stub_cap_name[0])
	{
		trap->G2API_SetSurfaceOnOff(ent->ghoul2, limb_name, 0x00000100);
		trap->G2API_SetSurfaceOnOff(ent->ghoul2, stub_cap_name, 0);
	}

	// ------------------------------------------------------------
	// Team / FFA color on the limb
	// ------------------------------------------------------------
	if (level.gametype >= GT_TEAM && ent->s.eType != ET_NPC)
	{
		switch (old_team)
		{
		case TEAM_BLUE:
			limb->s.customRGBA[0] = 0;
			limb->s.customRGBA[1] = 0;
			limb->s.customRGBA[2] = 255;
			break;

		case TEAM_RED:
			limb->s.customRGBA[0] = 255;
			limb->s.customRGBA[1] = 0;
			limb->s.customRGBA[2] = 0;
			break;

		default:
			limb->s.customRGBA[0] = ent->s.customRGBA[0];
			limb->s.customRGBA[1] = ent->s.customRGBA[1];
			limb->s.customRGBA[2] = ent->s.customRGBA[2];
			limb->s.customRGBA[3] = ent->s.customRGBA[3];
			break;
		}
	}
	else
	{
		limb->s.customRGBA[0] = ent->s.customRGBA[0];
		limb->s.customRGBA[1] = ent->s.customRGBA[1];
		limb->s.customRGBA[2] = ent->s.customRGBA[2];
		limb->s.customRGBA[3] = ent->s.customRGBA[3];
	}

	G_LimbBodyStart(limb, (gentity_t*)ent, NULL, -1, NULL); // (DH 2026-12-04: its points, from the body's skeleton as it is now)
	trap->LinkEntity((sharedEntity_t*)limb);
	G_JoltRagLimbCut(ent, limb_type); // (its ragdoll's part is gone: g_ragphys.c)
	if (limb_type == G2_MODELPART_WAIST)
	{
		G_HeldBodyGripToPieceMP(ent, limb); // (DH 2026-12-03: the upper half stays in the grip)
	}
}

void DismembermentTest(gentity_t* self)
{
	int sect = G2_MODELPART_HEAD;

	while (sect <= G2_MODELPART_RLEG)
	{
		vec3_t bolt_point = { 0 };
		G_GetDismemberBolt(self, bolt_point, sect);
		G_Dismember(self, self, bolt_point, sect);
		sect++;
	}
}

void DismembermentByNum(gentity_t* self, const int num)
{
	int sect = G2_MODELPART_HEAD;
	vec3_t bolt_point = { 0 };

	switch (num)
	{
	case 0:
		sect = G2_MODELPART_HEAD;
		break;
	case 1:
		sect = G2_MODELPART_WAIST;
		break;
	case 2:
		sect = G2_MODELPART_LARM;
		break;
	case 3:
		sect = G2_MODELPART_RARM;
		break;
	case 4:
		sect = G2_MODELPART_RHAND;
		break;
	case 5:
		sect = G2_MODELPART_LLEG;
		break;
	case 6:
		sect = G2_MODELPART_RLEG;
		break;
	default:
		break;
	}

	G_GetDismemberBolt(self, bolt_point, sect);
	G_Dismember(self, self, bolt_point, sect);
}

static int G_GetHitQuad(const gentity_t* self, vec3_t hitloc)
{
	vec3_t diff = { 0 }, fwdangles = { 0, 0, 0 }, right = { 0 };
	vec3_t cl_eye = { 0 };
	int hit_loc = 0;

	if (self->client)
	{
		G_BodyModelPlace(self, cl_eye);
		cl_eye[2] += self->client->ps.viewheight;
	}
	else
	{
		VectorCopy(self->s.pos.trBase, cl_eye);
		cl_eye[2] += 16;
	}

	VectorSubtract(hitloc, cl_eye, diff);
	diff[2] = 0;
	VectorNormalize(diff);

	if (self->client)
	{
		fwdangles[1] = self->client->ps.viewangles[1];
	}
	else
	{
		fwdangles[1] = self->s.apos.trBase[1];
	}
	// Ultimately we might care if the shot was ahead or behind, but for now, just quadrant is fine.
	AngleVectors(fwdangles, NULL, right, NULL);

	const float rightdot = DotProduct(right, diff);
	const float zdiff = hitloc[2] - cl_eye[2];

	if (zdiff > 0)
	{
		if (rightdot > 0.3)
		{
			hit_loc = G2_MODELPART_RARM;
		}
		else if (rightdot < -0.3)
		{
			hit_loc = G2_MODELPART_LARM;
		}
		else
		{
			hit_loc = G2_MODELPART_HEAD;
		}
	}
	else if (zdiff > -20)
	{
		if (rightdot > 0.1)
		{
			hit_loc = G2_MODELPART_RARM;
		}
		else if (rightdot < -0.1)
		{
			hit_loc = G2_MODELPART_LARM;
		}
		else
		{
			hit_loc = G2_MODELPART_HEAD;
		}
	}
	else
	{
		if (rightdot >= 0)
		{
			hit_loc = G2_MODELPART_RLEG;
		}
		else
		{
			hit_loc = G2_MODELPART_LLEG;
		}
	}

	return hit_loc;
}

int gGAvoidDismember = 0;

void UpdateClientRenderBolts(gentity_t* self, vec3_t render_origin, vec3_t render_angles);

qboolean G_GetHitLocFromSurfName(gentity_t* ent, const char* surfName, int* hit_loc, vec3_t point, vec3_t dir,
	vec3_t blade_dir, const int mod)
{
	qboolean dismember = qfalse;
	int knee_l_bolt = -1;
	int knee_r_bolt = -1;
	int hand_r_bolt = -1;
	int hand_l_bolt = -1;
	int foot_r_bolt = -1;
	int foot_l_bolt = -1;

	*hit_loc = HL_NONE;

	if (!surfName || !surfName[0])
	{
		return qfalse;
	}

	if (!ent->client)
	{
		return qfalse;
	}

	if (!point)
	{
		return qfalse;
	}

	if (ent->client
		&& (ent->client->NPC_class == CLASS_R2D2
			|| ent->client->NPC_class == CLASS_R5D2
			|| ent->client->NPC_class == CLASS_GONK
			|| ent->client->NPC_class == CLASS_MOUSE
			|| ent->client->NPC_class == CLASS_SEEKER
			|| ent->client->NPC_class == CLASS_INTERROGATOR
			|| ent->client->NPC_class == CLASS_SENTRY
			|| ent->client->NPC_class == CLASS_PROBE
			|| ent->client->NPC_class == CLASS_SBD
			|| ent->client->NPC_class == CLASS_DROIDEKA))
	{
		//we don't care about per-surface hit-locations or dismemberment for these guys
		return qfalse;
	}

	if (BG_AnimSetIsHumanoidLike(ent->localAnimIndex))
	{
		//humanoid
		hand_l_bolt = trap->G2API_AddBolt(ent->ghoul2, 0, "*l_hand");
		hand_r_bolt = trap->G2API_AddBolt(ent->ghoul2, 0, "*r_hand");
		knee_l_bolt = trap->G2API_AddBolt(ent->ghoul2, 0, "*hips_l_knee");
		knee_r_bolt = trap->G2API_AddBolt(ent->ghoul2, 0, "*hips_r_knee");
		foot_l_bolt = trap->G2API_AddBolt(ent->ghoul2, 0, "*l_leg_foot");
		foot_r_bolt = trap->G2API_AddBolt(ent->ghoul2, 0, "*r_leg_foot");
	}

	if (ent->client && ent->client->NPC_class == CLASS_ATST)
	{
		//FIXME: almost impossible to hit these... perhaps we should
		//		check for splashDamage and do radius damage to these parts?
		//		Or, if we ever get bbox G2 traces, that may fix it, too
		if (!Q_stricmp("head_light_blaster_cann", surfName))
		{
			*hit_loc = HL_ARM_LT;
		}
		else if (!Q_stricmp("head_concussion_charger", surfName))
		{
			*hit_loc = HL_ARM_RT;
		}
		return qfalse;
	}
	if (ent->client && ent->client->NPC_class == CLASS_MARK1)
	{
		if (!Q_stricmp("l_arm", surfName))
		{
			*hit_loc = HL_ARM_LT;
		}
		else if (!Q_stricmp("r_arm", surfName))
		{
			*hit_loc = HL_ARM_RT;
		}
		else if (!Q_stricmp("torso_front", surfName))
		{
			*hit_loc = HL_CHEST;
		}
		else if (!Q_stricmp("torso_tube1", surfName))
		{
			*hit_loc = HL_GENERIC1;
		}
		else if (!Q_stricmp("torso_tube2", surfName))
		{
			*hit_loc = HL_GENERIC2;
		}
		else if (!Q_stricmp("torso_tube3", surfName))
		{
			*hit_loc = HL_GENERIC3;
		}
		else if (!Q_stricmp("torso_tube4", surfName))
		{
			*hit_loc = HL_GENERIC4;
		}
		else if (!Q_stricmp("torso_tube5", surfName))
		{
			*hit_loc = HL_GENERIC5;
		}
		else if (!Q_stricmp("torso_tube6", surfName))
		{
			*hit_loc = HL_GENERIC6;
		}
		return qfalse;
	}
	if (ent->client && ent->client->NPC_class == CLASS_MARK2)
	{
		if (!Q_stricmp("torso_canister1", surfName))
		{
			*hit_loc = HL_GENERIC1;
		}
		else if (!Q_stricmp("torso_canister2", surfName))
		{
			*hit_loc = HL_GENERIC2;
		}
		else if (!Q_stricmp("torso_canister3", surfName))
		{
			*hit_loc = HL_GENERIC3;
		}
		return qfalse;
	}
	if (ent->client && ent->client->NPC_class == CLASS_GALAKMECH)
	{
		if (!Q_stricmp("torso_antenna", surfName) || !Q_stricmp("torso_antenna_base", surfName))
		{
			*hit_loc = HL_GENERIC1;
		}
		else if (!Q_stricmp("torso_shield", surfName))
		{
			*hit_loc = HL_GENERIC2;
		}
		else
		{
			*hit_loc = HL_CHEST;
		}
		return qfalse;
	}

	//FIXME: check the hit_loc and hitDir against the cap tag for the place
	//where the split will be- if the hit dir is roughly perpendicular to
	//the direction of the cap, then the split is allowed, otherwise we
	//hit it at the wrong angle and should not dismember...
	const int actual_time = level.time;
	if (!Q_strncmp("hips", surfName, 4))
	{
		//FIXME: test properly for legs
		*hit_loc = HL_WAIST;
		if (ent->client != NULL && ent->ghoul2)
		{
			mdxaBone_t boltMatrix = { 0 };
			vec3_t tagOrg = { 0 }, angles = { 0 };

			VectorSet(angles, 0, ent->r.currentAngles[YAW], 0);
			if (knee_l_bolt >= 0)
			{
				trap->G2API_GetBoltMatrix(ent->ghoul2, 0, knee_l_bolt,
					&boltMatrix, angles, ent->r.currentOrigin,
					actual_time, NULL, ent->modelScale);
				BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, tagOrg);
				if (DistanceSquared(point, tagOrg) < 100)
				{
					//actually hit the knee
					*hit_loc = HL_LEG_LT;
				}
			}
			if (*hit_loc == HL_WAIST)
			{
				if (knee_r_bolt >= 0)
				{
					trap->G2API_GetBoltMatrix(ent->ghoul2, 0, knee_r_bolt,
						&boltMatrix, angles, ent->r.currentOrigin,
						actual_time, NULL, ent->modelScale);
					BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, tagOrg);
					if (DistanceSquared(point, tagOrg) < 100)
					{
						//actually hit the knee
						*hit_loc = HL_LEG_RT;
					}
				}
			}
		}
	}
	else if (!Q_strncmp("torso", surfName, 5))
	{
		if (!ent->client)
		{
			*hit_loc = HL_CHEST;
		}
		else
		{
			vec3_t t_fwd = { 0 }, t_rt = { 0 }, t_up = { 0 }, dirToImpact = { 0 };
			AngleVectors(ent->client->renderInfo.torsoAngles, t_fwd, t_rt, t_up);

			if (ent->client->renderInfo.boltValidityTime != level.time)
			{
				vec3_t renderAng = { 0 }, place;

				renderAng[0] = 0;
				renderAng[1] = ent->client->ps.viewangles[YAW];
				renderAng[2] = 0;

				G_BodyModelPlace(ent, place);
				UpdateClientRenderBolts(ent, place, renderAng);
			}

			VectorSubtract(point, ent->client->renderInfo.torsoPoint, dirToImpact);
			const float front_side = DotProduct(t_fwd, dirToImpact);
			const float right_side = DotProduct(t_rt, dirToImpact);
			const float up_side = DotProduct(t_up, dirToImpact);
			if (up_side < -10)
			{
				//hit at waist
				*hit_loc = HL_WAIST;
			}
			else
			{
				//hit on upper torso
				if (right_side > 4)
				{
					*hit_loc = HL_ARM_RT;
				}
				else if (right_side < -4)
				{
					*hit_loc = HL_ARM_LT;
				}
				else if (right_side > 2)
				{
					if (front_side > 0)
					{
						*hit_loc = HL_CHEST_RT;
					}
					else
					{
						*hit_loc = HL_BACK_RT;
					}
				}
				else if (right_side < -2)
				{
					if (front_side > 0)
					{
						*hit_loc = HL_CHEST_LT;
					}
					else
					{
						*hit_loc = HL_BACK_LT;
					}
				}
				else if (up_side > -3 && mod == MOD_SABER)
				{
					*hit_loc = HL_HEAD;
				}
				else if (front_side > 0)
				{
					*hit_loc = HL_CHEST;
				}
				else
				{
					*hit_loc = HL_BACK;
				}
			}
		}
	}
	else if (!Q_strncmp("head", surfName, 4))
	{
		*hit_loc = HL_HEAD;
	}
	else if (!Q_strncmp("r_arm", surfName, 5))
	{
		*hit_loc = HL_ARM_RT;
		if (ent->client != NULL && ent->ghoul2)
		{
			mdxaBone_t boltMatrix = { 0 };
			vec3_t angles = { 0 };

			VectorSet(angles, 0, ent->r.currentAngles[YAW], 0);
			if (hand_r_bolt >= 0)
			{
				vec3_t tag_org = { 0 };
				trap->G2API_GetBoltMatrix(ent->ghoul2, 0, hand_r_bolt,
					&boltMatrix, angles, ent->r.currentOrigin,
					actual_time, NULL, ent->modelScale);
				BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, tag_org);
				if (DistanceSquared(point, tag_org) < 256)
				{
					//actually hit the hand
					*hit_loc = HL_HAND_RT;
				}
			}
		}
	}
	else if (!Q_strncmp("l_arm", surfName, 5))
	{
		*hit_loc = HL_ARM_LT;
		if (ent->client != NULL && ent->ghoul2)
		{
			mdxaBone_t boltMatrix = { 0 };
			vec3_t angles = { 0 };

			VectorSet(angles, 0, ent->r.currentAngles[YAW], 0);
			if (hand_l_bolt >= 0)
			{
				vec3_t tag_org = { 0 };
				trap->G2API_GetBoltMatrix(ent->ghoul2, 0, hand_l_bolt,
					&boltMatrix, angles, ent->r.currentOrigin,
					actual_time, NULL, ent->modelScale);
				BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, tag_org);
				if (DistanceSquared(point, tag_org) < 256)
				{
					//actually hit the hand
					*hit_loc = HL_HAND_LT;
				}
			}
		}
	}
	else if (!Q_strncmp("r_leg", surfName, 5))
	{
		*hit_loc = HL_LEG_RT;
		if (ent->client != NULL && ent->ghoul2)
		{
			mdxaBone_t boltMatrix = { 0 };
			vec3_t angles = { 0 };

			VectorSet(angles, 0, ent->r.currentAngles[YAW], 0);
			if (foot_r_bolt >= 0)
			{
				vec3_t tag_org = { 0 };
				trap->G2API_GetBoltMatrix(ent->ghoul2, 0, foot_r_bolt,
					&boltMatrix, angles, ent->r.currentOrigin,
					actual_time, NULL, ent->modelScale);
				BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, tag_org);
				if (DistanceSquared(point, tag_org) < 100)
				{
					//actually hit the foot
					*hit_loc = HL_FOOT_RT;
				}
			}
		}
	}
	else if (!Q_strncmp("l_leg", surfName, 5))
	{
		*hit_loc = HL_LEG_LT;
		if (ent->client != NULL && ent->ghoul2)
		{
			mdxaBone_t boltMatrix = { 0 };
			vec3_t angles = { 0 };

			VectorSet(angles, 0, ent->r.currentAngles[YAW], 0);
			if (foot_l_bolt >= 0)
			{
				vec3_t tag_org = { 0 };
				trap->G2API_GetBoltMatrix(ent->ghoul2, 0, foot_l_bolt,
					&boltMatrix, angles, ent->r.currentOrigin,
					actual_time, NULL, ent->modelScale);
				BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, tag_org);
				if (DistanceSquared(point, tag_org) < 100)
				{
					//actually hit the foot
					*hit_loc = HL_FOOT_LT;
				}
			}
		}
	}
	else if (!Q_strncmp("r_hand", surfName, 6) || !Q_strncmp("w_", surfName, 2))
	{
		//right hand or weapon
		*hit_loc = HL_HAND_RT;
	}
	else if (!Q_strncmp("l_hand", surfName, 6))
	{
		*hit_loc = HL_HAND_LT;
	}
	//added force_shield as a hit area
	else if (ent->flags & FL_SHIELDED && !Q_stricmp("force_shield", surfName))
	{
		*hit_loc = HL_GENERIC2;
	}

	if (g_dismember.integer == 100)
	{
		//full probability...
		if (ent->client && ent->client->NPC_class == CLASS_PROTOCOL)
		{
			dismember = qtrue;
		}
		else if (ent->client && ent->client->NPC_class == CLASS_ASSASSIN_DROID)
		{
			dismember = qtrue;
		}
		else if (ent->client && ent->client->NPC_class == CLASS_SABER_DROID)
		{
			dismember = qtrue;
		}
		else if (dir && (dir[0] || dir[1] || dir[2]) &&
			blade_dir && (blade_dir[0] || blade_dir[1] || blade_dir[2]))
		{
			//we care about direction (presumably for dismemberment)
			if (1) //Fix me?
			{
				//either we don't care about probabilities or the probability let us continue
				const char* tag_name = NULL;
				float aoa = 0.5f;
				//dir must be roughly perpendicular to the hit_loc's cap bolt
				switch (*hit_loc)
				{
				case HL_LEG_RT:
					tag_name = "*hips_cap_r_leg";
					break;
				case HL_LEG_LT:
					tag_name = "*hips_cap_l_leg";
					break;
				case HL_WAIST:
					tag_name = "*hips_cap_torso";
					aoa = 0.25f;
					break;
				case HL_CHEST_RT:
				case HL_ARM_RT:
				case HL_BACK_LT:
					tag_name = "*torso_cap_r_arm";
					break;
				case HL_CHEST_LT:
				case HL_ARM_LT:
				case HL_BACK_RT:
					tag_name = "*torso_cap_l_arm";
					break;
				case HL_HAND_RT:
					tag_name = "*r_arm_cap_r_hand";
					break;
				case HL_HAND_LT:
					tag_name = "*l_arm_cap_l_hand";
					break;
				case HL_HEAD:
					tag_name = "*torso_cap_head";
					aoa = 0.25f;
					break;
				case HL_CHEST:
				case HL_BACK:
				case HL_FOOT_RT:
				case HL_FOOT_LT:
				default:
					//no dismemberment possible with these, so no checks needed
					break;
				}
				if (tag_name)
				{
					const int tag_bolt = trap->G2API_AddBolt(ent->ghoul2, 0, tag_name);
					if (tag_bolt != -1)
					{
						mdxaBone_t boltMatrix = { 0 };
						vec3_t tag_org = { 0 }, tag_dir = { 0 }, angles = { 0 };

						VectorSet(angles, 0, ent->r.currentAngles[YAW], 0);
						trap->G2API_GetBoltMatrix(ent->ghoul2, 0, tag_bolt,
							&boltMatrix, angles, ent->r.currentOrigin,
							actual_time, NULL, ent->modelScale);
						BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, tag_org);
						BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_Y, tag_dir);
						if (DistanceSquared(point, tag_org) < 256)
						{
							//hit close
							float dot = DotProduct(dir, tag_dir);
							if (dot < aoa && dot > -aoa)
							{
								//hit roughly perpendicular
								dot = DotProduct(blade_dir, tag_dir);
								if (dot < aoa && dot > -aoa)
								{
									//blade was roughly perpendicular
									dismember = qtrue;
								}
							}
						}
					}
				}
			}
		}
		else
		{
			//hmm, no direction supplied.
			dismember = qtrue;
		}
	}
	return dismember;
}

/*
==============================================================================
Saber slice (Jedi Survivor style cuts at the saber contact point)

A killing saber hit cuts the body along the plane the blade swept through,
exactly where it touched. The cut is tied to the nearest bone (anchor) and
sent to the clients on the flying piece: an ET_GENERAL G2_MODEL_PART entity
with modelGhoul2 G2_MODELPART_SLICE, modelIndex = the body, generic1 = the
anchor bone, origin2 + angles2[0] = the plane in that bone's space,
angles2[1] + [2] = who goes with the cut-away side (G_SaberSliceOwners) and
frame = which of the body's cuts it is (+1). The cgame copies the body for
the piece and cuts both (cg_ents.c, cg_players.c).

g_saberSlice 0 brings back the old limb dismemberment. Guns never use this.
==============================================================================
*/
static struct
{
	int victim;
	int time;
	vec3_t point;
	vec3_t swing;
	vec3_t blade;
	float reach; // the point is on the blade, and the blade as wide as this for a hit
} s_saberSliceHit = { ENTITYNUM_NONE, 0,{ 0, 0, 0 },{ 0, 0, 0 },{ 0, 0, 0 }, 0 };

// w_saber.c: remember the blade of a saber hit, just before G_Damage
void G_SaberSliceSetHit(const gentity_t* victim, const vec3_t point, const vec3_t swing_dir, const vec3_t blade_dir, const float reach)
{
	if (!victim)
	{
		return;
	}
	s_saberSliceHit.victim = victim->s.number;
	s_saberSliceHit.time = level.time;
	VectorCopy(point, s_saberSliceHit.point);
	VectorCopy(swing_dir, s_saberSliceHit.swing);
	VectorCopy(blade_dir, s_saberSliceHit.blade);
	s_saberSliceHit.reach = reach;
}

// player_die: this victim was just hit by a saber that will cut it (G_SaberSlice), so its skeleton is not moved into
// the death animation before the cut is taken
qboolean G_SaberSliceHitPending(const gentity_t* victim)
{
	return g_saberSlice.integer && victim && s_saberSliceHit.victim == victim->s.number
		&& level.time - s_saberSliceHit.time <= 150 ? qtrue : qfalse;
}

// bone matrix the way the server traces the body (G_GetDismemberBolt, saber collision)
static qboolean G_SaberSliceBoltMatrix(const gentity_t* ent, const int bolt, mdxaBone_t* matrix)
{
	vec3_t angles = { 0 }, origin = { 0 };
	if (bolt < 0 || !ent->client)
	{
		return qfalse;
	}
	VectorSet(angles, 0, ent->client->ps.viewangles[YAW], 0);
	G_BodyModelPlace(ent, origin);
	trap->G2API_GetBoltMatrix(ent->ghoul2, 0, bolt, matrix, angles, origin, level.time, NULL, (float*)ent->modelScale);
	return qtrue;
}

static qboolean G_SaberSliceBonePos(const gentity_t* ent, const char* bone_name, vec3_t out)
{
	mdxaBone_t matrix = { 0 };
	const int bolt = trap->G2API_AddBolt(ent->ghoul2, 0, bone_name);
	if (!G_SaberSliceBoltMatrix(ent, bolt, &matrix))
	{
		return qfalse;
	}
	out[0] = matrix.matrix[0][3];
	out[1] = matrix.matrix[1][3];
	out[2] = matrix.matrix[2][3];
	return qtrue;
}

// a droid (NPC or bot) is cut metal: hot metal cut face, sparks (DH 2026-10-31)
static qboolean G_SaberSliceIsMetal(const gentity_t* ent)
{
	switch (ent->client->NPC_class)
	{
	case CLASS_SBD: case CLASS_BATTLEDROID: case CLASS_GONK: case CLASS_INTERROGATOR: case CLASS_MARK1:
	case CLASS_MARK2: case CLASS_MOUSE: case CLASS_PROBE: case CLASS_PROTOCOL: case CLASS_R2D2: case CLASS_R5D2:
	case CLASS_SEEKER: case CLASS_REMOTE: case CLASS_SENTRY: case CLASS_DROIDEKA: case CLASS_ASSASSIN_DROID:
	case CLASS_SABER_DROID: case CLASS_GALAKMECH:
		return qtrue;
	default:
		break;
	}
	// droid bots too (their NPC class isn't set)
	switch (ent->client->pers.botclass)
	{
	case BCLASS_SBD: case BCLASS_BATTLEDROID: case BCLASS_GONK: case BCLASS_INTERROGATOR: case BCLASS_MARK1:
	case BCLASS_MARK2: case BCLASS_MOUSE: case BCLASS_PROBE: case BCLASS_PROTOCOL: case BCLASS_R2D2: case BCLASS_R5D2:
	case BCLASS_SEEKER: case BCLASS_SENTRY: case BCLASS_DROIDEKA: case BCLASS_ASSASSIN_DROID: case BCLASS_SABER_DROID:
	case BCLASS_GALAKMECH:
		return qtrue;
	default:
		return qfalse;
	}
}

#include "game/md_forcecrush.h"

// every skeleton is cut where the cut table (tr_types.h SaberSlice_Seg) knows its bones; not vehicles,
// the AT-ST or objects (DH 2026-10-31: saber cuts for every model)
static qboolean G_SaberSliceExcluded(const gentity_t* ent)
{
	if (ent->s.eType == ET_NPC && ent->s.NPC_class == CLASS_VEHICLE)
	{
		return qtrue;
	}
	// a droid without limbs that the Force crushed is drawn dented, on its side: a cut would not be where the blade was
	if (G_ForceCrushed(ent) && ForceCrush_BoxSide(ent->client->NPC_class))
	{
		return qtrue;
	}
	if (ent->client->monsterHold || (ent->client->ps.eFlags2 & EF2_HELD_BY_MONSTER)
		|| ((ent->client->NPC_class == CLASS_RANCOR || ent->client->NPC_class == CLASS_WAMPA)
			&& ent->count && ent->activator))
	{
		return qtrue;
	}
	switch (ent->client->NPC_class)
	{
	case CLASS_VEHICLE: case CLASS_ATST: case CLASS_OBJECT:
		return qtrue;
	default:
		return ent->client->pers.botclass == BCLASS_OBJECT ? qtrue : qfalse;
	}
}

/*
==============================================================================
Force Crush (2026-12-23, shared/game/md_forcecrush.h): the force grip crushes a droid instead of choking it, as SP
(g_combat.cpp). The clients bend its joints (cg_players.c CG_ForceCrushPose), the server's own model here as well.
==============================================================================
*/
typedef struct
{
	qboolean held; // in the grip of one who crushes it, or it died of that
	int snaps; // so many of its limbs gave way
	int next; // when the next one does
	int health; // what it had when it was taken
	qboolean gun; // no droid, a turret or a portable sentry (G_ForceCrushGun)
} forceCrush_t;
static forceCrush_t s_forceCrush[MAX_GENTITIES];

void G_ForceCrushForget(const int num)
{
	if (num >= 0 && num < MAX_GENTITIES)
	{
		memset(&s_forceCrush[num], 0, sizeof s_forceCrush[num]);
	}
}

qboolean G_ForceCrushing(const gentity_t* droid)
{
	return droid && droid->client && s_forceCrush[droid->s.number].held;
}

// died of it: it stays lying as the wreck it is, no explosion on top
qboolean G_ForceCrushed(const gentity_t* droid)
{
	return G_ForceCrushing(droid) && droid->health <= 0 ? qtrue : qfalse;
}

// may self hold this one with Force Grasp? As SP: the droids the grip took there before by everyone, the other droids by
// players. Never a player, not behind an energy shield, not the seeker that flies with him. The flag of a closed sentry or a
// Mark II that lies down only means that shots bounce off its armour: the grasp takes it as it is (2026-12-25), the grip has
// to wait until it opens (G_ForceCrushable). A droid of his own side: by the grip's own rule, as people (g_friendlyFire).
qboolean G_ForceGraspable(const gentity_t* self, const gentity_t* droid)
{
	if (!droid->client || !droid->NPC || droid->s.number < MAX_CLIENTS || droid->health <= 0
		|| droid->flags & FL_SHIELDED && droid->client->NPC_class != CLASS_MARK1
			&& droid->client->NPC_class != CLASS_MARK2 && droid->client->NPC_class != CLASS_SENTRY
		|| droid->client->ps.powerups[PW_GALAK_SHIELD]
		|| droid->client->NPC_class == CLASS_PROBE && g_standard_humanoid((gentity_t*)droid)) // (VjunGuard: a man)
	{
		return qfalse;
	}
	if (droid->client->playerTeam == self->client->playerTeam && droid->client->playerTeam != NPCTEAM_FREE
		&& (droid->client->NPC_class == CLASS_SEEKER || droid->client->NPC_class == CLASS_REMOTE))
	{
		return qfalse;
	}
	switch (droid->client->NPC_class)
	{
	case CLASS_BATTLEDROID:
	case CLASS_SBD:
		return qtrue;
	case CLASS_GONK:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_MARK1:
	case CLASS_MARK2:
	case CLASS_MOUSE:
	case CLASS_PROTOCOL:
	case CLASS_SABER_DROID:
	case CLASS_ASSASSIN_DROID:
	case CLASS_DROIDEKA:
	case CLASS_PROBE:
	case CLASS_SEEKER:
	case CLASS_REMOTE:
	case CLASS_SENTRY:
	case CLASS_INTERROGATOR:
		return self->s.number < MAX_CLIENTS ? qtrue : qfalse;
	default:
		return ForceCrush_DroidModel(droid->client->modelname);
	}
}

// may self crush this one? What the grasp may hold, but not while its armour is closed (the Mark I's flag only means that
// blaster shots bounce off).
qboolean G_ForceCrushable(const gentity_t* self, const gentity_t* droid)
{
	return droid->client && droid->flags & FL_SHIELDED && droid->client->NPC_class != CLASS_MARK1 ? qfalse
		: G_ForceGraspable(self, droid);
}

// tells the clients how many of its limbs gave way: the angles of the bone that no skeleton has
static void G_ForceCrushSend(gentity_t* droid, const int snaps)
{
	int* const bones[4] = { &droid->s.boneIndex1, &droid->s.boneIndex2, &droid->s.boneIndex3, &droid->s.boneIndex4 };
	vec3_t* const angles[4] = { &droid->s.boneAngles1, &droid->s.boneAngles2, &droid->s.boneAngles3, &droid->s.boneAngles4 };
	const int index = G_BoneIndex(FORCECRUSH_BONE);
	int use = -1;

	for (int i = 0; i < 4; i++)
	{
		if (*bones[i] == index)
		{
			use = i;
			break;
		}
		if (!*bones[i] && use < 0)
		{
			use = i;
		}
	}
	if (use < 0)
	{
		use = 3; // (all four taken: an arm of it stops moving)
	}
	*bones[use] = index;
	VectorSet(*angles[use], (float)snaps, 0.0f, 0.0f);
	if (!droid->s.boneOrient)
	{
		droid->s.boneOrient = NEGATIVE_Z | NEGATIVE_Y << 3 | POSITIVE_X << 6;
	}
}

// bends the joints that give way with number 'snap' (back: every joint to how it was)
static void G_ForceCrushPose(gentity_t* droid, const int snap, const qboolean back)
{
	G_ForceCrushSend(droid, back ? 0 : snap);
	if (!droid->ghoul2)
	{
		return;
	}
	const qboolean limbs = SaberSlice_FindSeg(SABERSLICE_BONE_RTIBIA, G_SaberSliceHasBone, droid)
		|| SaberSlice_FindSeg(SABERSLICE_BONE_EXTRA1, G_SaberSliceHasBone, droid) ? qtrue : qfalse;
	const qboolean box = ForceCrush_BoxSide(droid->client->NPC_class) ? qtrue : qfalse;
	for (int i = 0; i < FORCECRUSH_JOINTS; i++)
	{
		const saberSliceSeg_t* seg = SaberSlice_FindSeg(forceCrushJoints[i].slot, G_SaberSliceHasBone, droid);
		vec3_t bend = { 0 };
		if (!seg || (forceCrushJoints[i].when ? box : limbs) || !ForceCrush_Bend(i, snap, bend)
			|| !back && forceCrushJoints[i].when && forceCrushJoints[i].when != snap)
		{
			continue;
		}
		if (back)
		{
			VectorClear(bend);
		}
		trap->G2API_SetBoneAngles(droid->ghoul2, 0, seg->bone, bend, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y, NEGATIVE_Z,
			NULL, FORCECRUSH_BLEND, level.time);
	}
}

void G_ForceCrushStart(gentity_t* droid)
{
	forceCrush_t* c = &s_forceCrush[droid->s.number];
	c->held = qtrue;
	c->snaps = 0;
	c->next = level.time + FORCECRUSH_LIFT;
	c->health = droid->health;
	G_Sound(droid, CHAN_BODY, G_SoundIndex("sound/movers/objects/walkway_creak.mp3"));
}

// let go: one that still lives gets its limbs straight again
void G_ForceCrushEnd(gentity_t* droid)
{
	if (G_ForceCrushing(droid) && droid->health > 0)
	{
		G_ForceCrushPose(droid, FORCECRUSH_LIMBS, qtrue);
		G_ForceCrushForget(droid->s.number);
	}
}

// every frame it is held. qfalse: it is a wreck now
qboolean G_ForceCrushThink(gentity_t* self, gentity_t* droid, const int grip_level)
{
	forceCrush_t* c = &s_forceCrush[droid->s.number];
	vec3_t spot = { 0 }, out = { 0 };
	const saberSliceSeg_t* seg = NULL;

	if (droid->health <= 0)
	{
		return qfalse;
	}
	droid->pain_debounce_time = level.time + 2000;
	if (g_standard_humanoid(droid) && grip_level > FORCE_LEVEL_1)
	{
		G_SetAnim(droid, NULL, SETANIM_BOTH, BOTH_SWIM_IDLE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD, 0); // limp
	}
	if (level.time < c->next)
	{
		return qtrue;
	}
	c->next = level.time + ForceCrush_Time(grip_level);
	c->snaps++;

	// where: at the joint that gives way, on a droid without limbs anywhere on its body
	for (int i = 0; i < FORCECRUSH_JOINTS && !seg && droid->ghoul2; i++)
	{
		if (forceCrushJoints[i].when == (c->snaps - 1) % FORCECRUSH_LIMBS + 1)
		{
			seg = SaberSlice_FindSeg(forceCrushJoints[i].slot, G_SaberSliceHasBone, droid);
		}
	}
	if (!seg || !G_SaberSliceBonePos(droid, seg->bone, spot))
	{
		VectorCopy(droid->r.currentOrigin, spot);
		spot[0] += Q_flrand(-0.6f, 0.6f) * droid->r.maxs[0];
		spot[1] += Q_flrand(-0.6f, 0.6f) * droid->r.maxs[1];
		spot[2] += Q_flrand(-0.3f, 0.6f) * droid->r.maxs[2];
	}
	VectorSubtract(spot, droid->r.currentOrigin, out);
	VectorNormalize(out);
	if (grip_level > FORCE_LEVEL_1)
	{
		G_PlayEffectID(G_EffectIndex("force/crush_snap"), spot, out);
		G_ForceCrushPose(droid, c->snaps, qfalse);
	}
	G_PlayEffectID(G_EffectIndex("sparks/spark_exp_nosnd"), spot, out);
	G_Sound(droid, CHAN_BODY, G_SoundIndex(c->snaps & 1 ? "sound/movers/platforms/garbage_crush.mp3"
		: "sound/movers/objects/beamcreak.mp3"));

	int damage = ForceCrush_Damage(c->health, grip_level);
	if (grip_level > FORCE_LEVEL_1 && c->snaps >= ForceCrush_Snaps(grip_level) && c->health <= FORCECRUSH_STRONG
		&& !(droid->flags & (FL_GODMODE | FL_UNDYING)))
	{
		// the last one: a wreck, whatever the difficulty and the place it hits take off the damage
		droid->health = 1;
		damage = 20;
	}
	G_Damage(droid, self, self, out, spot, damage, DAMAGE_NO_ARMOR | DAMAGE_NO_KNOCKBACK, MOD_FORCE_DARK);
	return droid->inuse && droid->health > 0 ? qtrue : qfalse;
}

// --- The guns (as SP): the grip wrenches a turret or a portable sentry around where it is until it blows up. ---
extern qboolean G_ForceCrushTurret(const gentity_t* self, const gentity_t* gun); // g_turret_G2.c
extern void G_ForceCrushTurretPose(gentity_t* gun, int snaps);
extern qboolean G_ForceCrushSentry(const gentity_t* self, const gentity_t* gun); // g_items.c

// players only
static qboolean G_ForceCrushGun(const gentity_t* self, const gentity_t* gun)
{
	return gun->inuse && !gun->client && gun->die && gun->health > 0 && gun->takedamage && self->s.number < MAX_CLIENTS
		&& (G_ForceCrushTurret(self, gun) || G_ForceCrushSentry(self, gun)) ? qtrue : qfalse;
}

static void ForceCrush_GunMiddle(const gentity_t* gun, vec3_t middle)
{
	for (int i = 0; i < 3; i++)
	{
		middle[i] = gun->r.currentOrigin[i] + (gun->r.mins[i] + gun->r.maxs[i]) * 0.5f;
	}
}

static void ForceCrush_Eye(const gentity_t* self, vec3_t eye)
{
	VectorCopy(self->client->ps.origin, eye);
	eye[2] += self->client->ps.viewheight;
}

// is it in his reach, with nothing in between?
qboolean G_ForceCrushGunSeen(const gentity_t* self, const gentity_t* gun)
{
	vec3_t eye = { 0 }, middle = { 0 };
	trace_t tr = { 0 };
	ForceCrush_Eye(self, eye);
	ForceCrush_GunMiddle(gun, middle);
	if (Distance(eye, middle) > FORCECRUSH_GUN_DIST)
	{
		return qfalse;
	}
	trap->Trace(&tr, eye, NULL, NULL, middle, self->s.number, MASK_SHOT, qfalse, 0, 0);
	return tr.fraction == 1.0f || tr.entityNum == gun->s.number ? qtrue : qfalse;
}

// the gun he looks at, or the one nearest to his aim as long as there is nobody straight ahead
gentity_t* G_ForceCrushGunAim(const gentity_t* self)
{
	vec3_t eye = { 0 }, forward = { 0 }, end = { 0 }, dir = { 0 };
	trace_t tr = { 0 };
	gentity_t* best = NULL;
	float best_dot = FORCECRUSH_GUN_AIM;

	if (self->s.number >= MAX_CLIENTS)
	{
		return NULL;
	}
	ForceCrush_Eye(self, eye);
	AngleVectors(self->client->ps.viewangles, forward, NULL, NULL);
	VectorMA(eye, FORCECRUSH_GUN_DIST, forward, end);
	trap->Trace(&tr, eye, NULL, NULL, end, self->s.number, MASK_SHOT, qfalse, 0, 0);
	if (tr.fraction < 1.0f && tr.entityNum < ENTITYNUM_WORLD)
	{
		if (g_entities[tr.entityNum].client)
		{
			return NULL;
		}
		if (G_ForceCrushGun(self, &g_entities[tr.entityNum]))
		{
			return &g_entities[tr.entityNum];
		}
	}
	for (int i = MAX_CLIENTS; i < level.num_entities; i++)
	{
		gentity_t* ent = &g_entities[i];
		if (!G_ForceCrushGun(self, ent))
		{
			continue;
		}
		ForceCrush_GunMiddle(ent, dir);
		VectorSubtract(dir, eye, dir);
		VectorNormalize(dir);
		if (DotProduct(dir, forward) > best_dot && G_ForceCrushGunSeen(self, ent))
		{
			best_dot = DotProduct(dir, forward);
			best = ent;
		}
	}
	return best;
}

static void G_ForceCrushGunPose(gentity_t* gun, const int snaps)
{
	if (gun->s.bolt1)
	{
		G_ForceCrushSend(gun, snaps); // a sentry: the clients aim it, they wrench it too (cg_turret.c)
	}
	else
	{
		G_ForceCrushTurretPose(gun, snaps);
	}
}

void G_ForceCrushGunStart(gentity_t* gun)
{
	forceCrush_t* c = &s_forceCrush[gun->s.number];
	memset(c, 0, sizeof *c);
	c->gun = qtrue;
	c->next = level.time + FORCECRUSH_LIFT;
	c->health = gun->health;
	if (!gun->s.bolt1)
	{
		// it stops turning
		BG_EvaluateTrajectory(&gun->s.apos, level.time, gun->r.currentAngles);
		G_SetAngles(gun, gun->r.currentAngles);
	}
	gun->s.loopSound = 0;
	G_Sound(gun, CHAN_BODY, G_SoundIndex("sound/movers/objects/walkway_creak.mp3"));
}

qboolean G_ForceCrushingGun(const gentity_t* gun)
{
	return s_forceCrush[gun->s.number].gun;
}

// let go: one that is still whole aims again
void G_ForceCrushGunEnd(gentity_t* gun)
{
	if (G_ForceCrushingGun(gun))
	{
		G_ForceCrushForget(gun->s.number);
		if (gun->inuse && gun->health > 0)
		{
			G_ForceCrushGunPose(gun, 0);
		}
	}
}

// every frame it is held. qfalse: it is gone
qboolean G_ForceCrushGunThink(gentity_t* self, gentity_t* gun, const int grip_level)
{
	forceCrush_t* c = &s_forceCrush[gun->s.number];
	vec3_t spot = { 0 }, out = { 0 };

	if (!gun->inuse || gun->health <= 0)
	{
		return qfalse;
	}
	if (gun->nextthink > 0 && gun->nextthink < level.time + 200)
	{
		gun->nextthink = level.time + 200; // it does not aim and shoot meanwhile
	}
	if (gun->s.bolt1)
	{
		gun->s.fireflag = 0;
	}
	if (level.time < c->next)
	{
		return qtrue;
	}
	c->next = level.time + ForceCrush_Time(grip_level);
	c->snaps++;

	ForceCrush_GunMiddle(gun, spot);
	for (int i = 0; i < 3; i++)
	{
		spot[i] += Q_flrand(-0.4f, 0.4f) * (gun->r.maxs[i] - gun->r.mins[i]);
	}
	ForceCrush_Eye(self, out);
	VectorSubtract(out, spot, out);
	VectorNormalize(out);
	if (grip_level > FORCE_LEVEL_1)
	{
		G_PlayEffectID(G_EffectIndex("force/crush_snap"), spot, out);
		G_ForceCrushGunPose(gun, c->snaps);
	}
	G_PlayEffectID(G_EffectIndex("sparks/spark_exp_nosnd"), spot, out);
	G_Sound(gun, CHAN_BODY, G_SoundIndex(c->snaps & 1 ? "sound/movers/platforms/garbage_crush.mp3"
		: "sound/movers/objects/beamcreak.mp3"));

	int damage = ForceCrush_Damage(c->health, grip_level);
	if (grip_level > FORCE_LEVEL_1 && c->snaps >= ForceCrush_Snaps(grip_level) && c->health <= FORCECRUSH_STRONG)
	{
		gun->health = 1; // the last one, as for the droids
		damage = 20;
	}
	G_Damage(gun, self, self, out, spot, damage, DAMAGE_NO_ARMOR | DAMAGE_NO_KNOCKBACK, MOD_FORCE_DARK);
	return gun->inuse && gun->health > 0 ? qtrue : qfalse;
}

/*
==============================================================================
What a cut body still has (DH 2026-12-03, as SP g_combat.cpp G_SaberSliceFleshAt)

His report: "ich kann nicht vorhandene Teile danach ein Lichtschwert schnitt verpassen visuell. Obwohl da nichts mehr
ist". The body is its WHOLE model and the clients leave out what its cuts took; what they leave out was still there for
the saber's trace (w_saber.c G_G2TraceCollide): the cut effect in the air, damage to the body. A body whose cuts have
their owners (G_SaberSliceOwners, kept in saberSliceGoneOwned) is judged by them, as single player does: what each cut
does to a segment's bone is what the clients draw (BG_SliceOwnedModes). Without owners (g_saberSliceOwned 0) each cut's
slot and plane decide (saberSliceGoneSlot / saberSliceGonePlane, as for the next cut in G_SaberSlice), close to the way
the renderers cut (tr_saberslice.h): the cut's own segment by the side of its plane, a limb's (or the neck's) later
segments went with its piece, and after a trunk cut the spine goes by the plane and every limb with the side its first
joint is on. The cgame judges a cut's face the same way (cg_players.c CG_SaberSliceFaces). g_saberSliceGone 0: as
before.
==============================================================================
*/
#define SLICEHAS_KEEP	0	// the cut leaves the segment to the body
#define SLICEHAS_PLANE	1	// the cut's plane decides, point by point
#define SLICEHAS_GONE	2	// the segment went with the cut's piece

// is 'later' on the same limb as 'slot', further out (a forearm after its upper arm)? By this skeleton's segments: one's
// child bone is the next one's anchor bone.
static qboolean G_SaberSliceLater(const saberSliceSeg_t* const* seg, const int slot, const int later)
{
	const saberSliceSeg_t* at = slot >= 0 && slot < SABERSLICE_SLOT_COUNT ? seg[slot] : NULL;
	for (int guard = 0; at && guard < 4; guard++)
	{
		const saberSliceSeg_t* next = NULL;
		for (int b = 0; b < SABERSLICE_SLOT_COUNT && !next; b++)
		{
			if (seg[b] && seg[b] != at && !SaberSlice_IsTorso(b) && !Q_stricmp(seg[b]->bone, at->child))
			{
				if (b == later)
				{
					return qtrue;
				}
				next = seg[b];
			}
		}
		at = next;
	}
	return qfalse;
}

// the first segment of the limb 'slot' is on (the upper arm for a forearm)
static int G_SaberSliceFirst(const saberSliceSeg_t* const* seg, int slot)
{
	for (int guard = 0; guard < 4; guard++)
	{
		int before = -1;
		for (int b = 0; b < SABERSLICE_SLOT_COUNT && before < 0; b++)
		{
			if (seg[b] && b != slot && !SaberSlice_IsTorso(b) && !SaberSlice_IsNeck(b) && !Q_stricmp(seg[b]->child, seg[slot]->bone))
			{
				before = b;
			}
		}
		if (before < 0)
		{
			break;
		}
		slot = before;
	}
	return slot;
}

// what the cut at 'cut_slot' (its plane in world space) leaves of the segment 'slot' (SLICEHAS_*)
static int G_SaberSliceRel(const gentity_t* ent, const saberSliceSeg_t* const* seg, const int cut_slot, const int slot, const float* plane)
{
	if (slot == cut_slot)
	{
		return SLICEHAS_PLANE;
	}
	if (SaberSlice_IsTorso(cut_slot))
	{
		vec3_t at = { 0 };
		if (SaberSlice_IsTorso(slot) || SaberSlice_IsNeck(slot))
		{
			return SLICEHAS_PLANE; // the whole spine is cut by the plane
		}
		// a limb goes with the side its first joint is on
		return G_SaberSliceBonePos(ent, seg[G_SaberSliceFirst(seg, slot)]->bone, at) && DotProduct(plane, at) - plane[3] > 0.0f
			? SLICEHAS_GONE : SLICEHAS_KEEP;
	}
	return G_SaberSliceLater(seg, cut_slot, slot) ? SLICEHAS_GONE : SLICEHAS_KEEP;
}

static qboolean G_SaberSliceOwnedModes(const gentity_t* ent, const char* const* bones, int count, signed char* modes);

// the body's cuts and segments as they stand this server frame (the saber traces several times a frame)
typedef struct
{
	int ent;
	int time;
	int count;
	int spawn;
	int segs;
	int cuts; // 0: the cuts cannot be judged (as before)
	vec3_t joint[SABERSLICE_SLOT_COUNT]; // world, as the saber's trace places the body
	vec3_t child[SABERSLICE_SLOT_COUNT];
	float radius[SABERSLICE_SLOT_COUNT];
	unsigned char rel[SABERSLICE_SLOT_COUNT][4]; // SLICEHAS_* of each cut for the segment
	float plane[4][4]; // each cut's plane (world)
} sliceHas_t;

static const sliceHas_t* G_SaberSliceHas(gentity_t* ent)
{
	static sliceHas_t s_has[4];
	static int s_has_next = 0;
	const saberSliceSeg_t* seg[SABERSLICE_SLOT_COUNT] = { NULL };
	const char* seg_bone[SABERSLICE_SLOT_COUNT] = { NULL };
	signed char owned[4][SABERSLICE_SLOT_COUNT] = { { 0 } };
	qboolean by_owners = qfalse;
	int cut_slot[4] = { 0 };
	sliceHas_t* h = NULL;
	const float scale = ent->modelScale[2] > 0.0f ? ent->modelScale[2] : 1.0f;

	for (int i = 0; i < 4; i++)
	{
		if (s_has[i].ent == ent->s.number && s_has[i].time == level.time && s_has[i].count == ent->saberSliceCount
			&& s_has[i].spawn == ent->saberSliceSpawn)
		{
			return &s_has[i];
		}
	}
	h = &s_has[s_has_next];
	s_has_next = (s_has_next + 1) % 4;
	h->ent = ent->s.number;
	h->time = level.time;
	h->count = ent->saberSliceCount;
	h->spawn = ent->saberSliceSpawn;
	h->segs = 0;
	h->cuts = 0;
	for (int b = 0; b < SABERSLICE_SLOT_COUNT; b++)
	{
		seg[b] = SaberSlice_FindSeg(b, G_SaberSliceHasBone, ent);
		seg_bone[b] = seg[b] ? seg[b]->bone : NULL;
	}
	// what each cut does to each segment's bone, by the cuts' owners (as single player LimbBody_Owned: all or none)
	by_owners = G_SaberSliceOwnedModes(ent, seg_bone, SABERSLICE_SLOT_COUNT, owned[0]);
	// each cut's plane; one that cannot be placed leaves the body unjudged
	for (int k = 0; k < ent->saberSliceCount && k < 4; k++)
	{
		const int slot = ent->saberSliceGoneSlot[k];
		mdxaBone_t m = { 0 };
		if (slot < 0 || slot >= SABERSLICE_SLOT_COUNT || !seg[slot]
			|| !G_SaberSliceBoltMatrix(ent, trap->G2API_AddBolt(ent->ghoul2, 0, seg[slot]->bone), &m)
			|| !SaberSlice_PlaneFromBone((const float(*)[4])m.matrix, ent->saberSliceGonePlane[k], h->plane[k]))
		{
			h->cuts = 0;
			return h;
		}
		cut_slot[k] = slot;
		h->cuts = k + 1;
	}
	for (int b = 0; b < SABERSLICE_SLOT_COUNT; b++)
	{
		const int i = h->segs;
		if (!seg[b] || !G_SaberSliceBonePos(ent, seg[b]->bone, h->joint[i]) || !G_SaberSliceBonePos(ent, seg[b]->child, h->child[i]))
		{
			continue;
		}
		h->radius[i] = seg[b]->radius * scale;
		for (int k = 0; k < h->cuts; k++)
		{
			if (by_owners)
			{
				h->rel[i][k] = owned[k][b] == BG_SLICEOWNED_GONE ? SLICEHAS_GONE : owned[k][b] == BG_SLICEOWNED_PLANE ? SLICEHAS_PLANE : SLICEHAS_KEEP;
				continue;
			}
			h->rel[i][k] = (unsigned char)G_SaberSliceRel(ent, seg, cut_slot[k], b, h->plane[k]);
		}
		h->segs++;
	}
	return h;
}

// w_saber.c: is there flesh of the cut body 'ent' where the saber's trace hit its model 'model_index' (a world point)?
// The point's flesh follows the segment of the cut table nearest to it (its flesh radius off); the point is refused only
// when it lies clearly nearer a segment the body no longer has than any it has - a hit on drawn flesh is not lost where
// the two are hard to tell apart.
qboolean G_SaberSliceFleshAt(gentity_t* ent, const int model_index, const vec3_t point)
{
	const sliceHas_t* h = NULL;
	float best_has = 99999.0f, best_gone = 99999.0f, scale = 1.0f;
	if (!g_saberSliceGone.integer || !ent || !ent->client || !ent->ghoul2 || ent->saberSliceCount <= 0 || model_index != 0
		|| ent->health > 0 || ent->saberSliceSpawn != ent->client->ps.persistant[PERS_SPAWN_COUNT])
	{
		return qtrue;
	}
	h = G_SaberSliceHas(ent);
	if (h->cuts <= 0 || h->segs <= 0)
	{
		return qtrue;
	}
	scale = ent->modelScale[2] > 0.0f ? ent->modelScale[2] : 1.0f;
	for (int i = 0; i < h->segs; i++)
	{
		const float score = G_SaberSliceSegmentDist(point, h->joint[i], h->child[i]) - h->radius[i];
		qboolean has = qtrue;
		for (int k = 0; k < h->cuts && has; k++)
		{
			// (the body keeps the negative side of each of its cuts)
			if (h->rel[i][k] == SLICEHAS_GONE
				|| (h->rel[i][k] == SLICEHAS_PLANE && DotProduct(h->plane[k], point) - h->plane[k][3] > 1.5f * scale))
			{
				has = qfalse;
			}
		}
		if (has)
		{
			best_has = score < best_has ? score : best_has;
		}
		else
		{
			best_gone = score < best_gone ? score : best_gone;
		}
	}
	// refused: clearly nearer flesh it no longer has - or near no flesh of it at all (the radius trace's far points: on the
	// line through a triangle's plane, tens of units beside the body - the effect of such a hit hung in the air)
	return best_gone + 2.0f * scale < best_has || best_has > 12.0f * scale ? qfalse : qtrue;
}

/*
A cut's owners (as single player 689b78e, g_limbbody.h LimbBody_CutOwners; rd-common/tr_types.h "A cut's OWNERS"): who
goes with the cut-away side of a cut is decided here, once, as it cuts, from the pose the server traces the body in -
with the renderers' own rules (bg_sliceowned.cpp). The two floats go to the clients on the cut's piece (angles2[1] and
[2]); the body and every piece draw by them, whatever pose they are in when a client first draws the cut.
g_saberSliceOwned 0: 0 0 (not decided) - each client's renderer decides as before.
*/
static int G_SaberSliceReadFile(const char* path, void* buffer, const int max_len)
{
	fileHandle_t file = 0;
	int len = trap->FS_Open(path, &file, FS_READ);
	if (!file)
	{
		return -1;
	}
	len = len > max_len ? max_len : len;
	if (len > 0)
	{
		trap->FS_Read(buffer, len, file);
	}
	trap->FS_Close(file);
	return len;
}

static qboolean G_SaberSliceJointPos(void* ctx, const char* bone, vec3_t out)
{
	return G_SaberSliceBonePos((const gentity_t*)ctx, bone, out);
}

static void G_SaberSliceOwners(const gentity_t* ent, const int slot, const float* world_plane, float* two)
{
	char gla[MAX_QPATH] = { 0 };
	vec3_t place;
	two[0] = two[1] = 0.0f;
	if (!g_saberSliceOwned.integer)
	{
		return;
	}
	trap->G2API_GetGLAName(ent->ghoul2, 0, gla);
	G_BodyModelPlace(ent, place);
	BG_SliceOwnersDecide(gla, G_SaberSliceReadFile, slot, world_plane, place,
		ent->modelScale[2] > 0.0f ? ent->modelScale[2] : 1.0f, G_SaberSliceJointPos, (void*)ent, two);
}

// by the body's cuts' owners (as single player LimbBody_Owned + G_SaberSliceBoneModes): what each of its cuts does to
// each of 'bones' (modes[cut * count + i], BG_SLICEOWNED_*, -1 no such bone). qfalse: a cut without owners (g_saberSliceOwned
// 0 when it was made) - the body is judged by the cuts' slots, as before
static qboolean G_SaberSliceOwnedModes(const gentity_t* ent, const char* const* bones, const int count, signed char* modes)
{
	char gla[MAX_QPATH] = { 0 };
	const int cuts = ent->saberSliceCount < 4 ? ent->saberSliceCount : 4;
	if (cuts <= 0 || !ent->ghoul2)
	{
		return qfalse;
	}
	trap->G2API_GetGLAName(ent->ghoul2, 0, gla);
	for (int k = 0; k < cuts; k++)
	{
		if (!BG_SliceOwnedModes(gla, G_SaberSliceReadFile, ent->saberSliceGoneSlot[k], ent->saberSliceGoneOwned[k], bones, count, modes + k * count))
		{
			return qfalse;
		}
	}
	return qtrue;
}

qboolean G_SaberSliceCutModes(const gentity_t* ent, const int cut, const char* const* bones, const int count,
	signed char* modes)
{
	char gla[MAX_QPATH] = { 0 };
	if (!ent || !ent->ghoul2 || cut < 0 || cut >= ent->saberSliceCount || cut >= 4
		|| ent->saberSliceGoneOwned[cut][0] == 0.0f)
	{
		return qfalse;
	}
	trap->G2API_GetGLAName(ent->ghoul2, 0, gla);
	return BG_SliceOwnedModes(gla, G_SaberSliceReadFile, ent->saberSliceGoneSlot[cut], ent->saberSliceGoneOwned[cut],
		bones, count, modes);
}

/*
G_SaberSlice: cut ent at the last saber hit on it. Returns qfalse when it can't
(then the caller may use the old limb dismemberment).
*/
static qboolean G_SaberSlice(gentity_t* ent, const gentity_t* enemy)
{
	if (!g_saberSlice.integer || !ent || !ent->client || !ent->ghoul2 || !trap->G2API_HaveWeGhoul2Models(ent->ghoul2))
	{
		return qfalse;
	}
	if (s_saberSliceHit.victim != ent->s.number || level.time - s_saberSliceHit.time > 150)
	{
		// no saber blade to take the plane from. 2026-11-10: no lasthurt_mod test any more (G_Damage only sets it for
		// standard humanoids, so droids and creatures were never cut in MP); G_Damage drops the saber hit instead when
		// something else hurts the body before it dies
		return qfalse;
	}
	if (G_SaberSliceExcluded(ent))
	{
		return qfalse;
	}
	if (ent->saberSliceSpawn != ent->client->ps.persistant[PERS_SPAWN_COUNT])
	{
		ent->saberSliceSpawn = ent->client->ps.persistant[PERS_SPAWN_COUNT];
		ent->saberSliceCount = 0;
		ent->saberSliceBones = 0;
	}
	if (ent->saberSliceCount >= MAX_SABER_SLICES - 1)
	{
		return qfalse; // the piece gets the body's cuts plus its own
	}

	// DH 2026-12-03 (as SP): a segment an earlier cut took away is not cut again - the saber's trace hits the body's whole
	// model, the cut-away side too, and a second cut through a stump made a piece of the thin slab between the two cuts.
	// Without owners an earlier cut's plane decides for its own limb's next segment, and for everything after a trunk or
	// neck cut; with them (all of its cuts: as single player) the cuts' owners decide - what the clients draw the body with.
	float gone_plane[4][4] = { { 0 } };
	const saberSliceSeg_t* gone_seg[4] = { NULL };
	int gone_slot[4] = { 0 };
	int gone_count = 0;
	const char* gone_bone[SABERSLICE_SLOT_COUNT] = { NULL };
	signed char gone_owned[4][SABERSLICE_SLOT_COUNT] = { { 0 } };
	qboolean gone_by_owners = qfalse;
	if (g_saberSliceGone.integer)
	{
		for (int i = 0; i < ent->saberSliceCount && i < 4; i++)
		{
			const saberSliceSeg_t* seg_k = SaberSlice_FindSeg(ent->saberSliceGoneSlot[i], G_SaberSliceHasBone, ent);
			mdxaBone_t m_k = { 0 };
			if (seg_k && G_SaberSliceBoltMatrix(ent, trap->G2API_AddBolt(ent->ghoul2, 0, seg_k->bone), &m_k)
				&& SaberSlice_PlaneFromBone((const float(*)[4])m_k.matrix, ent->saberSliceGonePlane[i], gone_plane[gone_count]))
			{
				gone_seg[gone_count] = seg_k;
				gone_slot[gone_count] = ent->saberSliceGoneSlot[i];
				gone_count++;
			}
		}
		if (gone_count > 0 && gone_count == (ent->saberSliceCount < 4 ? ent->saberSliceCount : 4))
		{
			for (int b = 0; b < SABERSLICE_SLOT_COUNT; b++)
			{
				const saberSliceSeg_t* seg_b = SaberSlice_FindSeg(b, G_SaberSliceHasBone, ent);
				gone_bone[b] = seg_b ? seg_b->bone : NULL;
			}
			gone_by_owners = G_SaberSliceOwnedModes(ent, gone_bone, SABERSLICE_SLOT_COUNT, gone_owned[0]);
		}
	}

	// pick the bone segment nearest the contact point (this skeleton's segments from the cut table)
	const float scale = ent->modelScale[2] > 0.0f ? ent->modelScale[2] : 1.0f;
	int best_bone = -1;
	const saberSliceSeg_t* best_seg = NULL;
	float best_score = 9999.0f;
	vec3_t best_joint = { 0 }, best_child = { 0 };
	for (int b = 0; b < SABERSLICE_SLOT_COUNT; b++)
	{
		vec3_t joint = { 0 }, child = { 0 };
		if (ent->saberSliceBones & 1 << b)
		{
			continue;
		}
		const saberSliceSeg_t* seg = SaberSlice_FindSeg(b, G_SaberSliceHasBone, ent);
		if (!seg || !G_SaberSliceBonePos(ent, seg->bone, joint) || !G_SaberSliceBonePos(ent, seg->child, child))
		{
			continue;
		}
		qboolean already = qfalse;
		for (int i = 0; i < gone_count && !already; i++)
		{
			if (gone_by_owners)
			{
				// (as single player LimbBody_OwnedJoint: the body is the negative side of each of its cuts)
				already = gone_owned[i][b] == BG_SLICEOWNED_GONE
					|| (gone_owned[i][b] == BG_SLICEOWNED_PLANE && DotProduct(gone_plane[i], joint) - gone_plane[i][3] > 1.0f) ? qtrue : qfalse;
				continue;
			}
			if ((SaberSlice_IsTorso(gone_slot[i]) || SaberSlice_IsNeck(gone_slot[i]) || !Q_stricmp(seg->bone, gone_seg[i]->child))
				&& DotProduct(gone_plane[i], joint) - gone_plane[i][3] > 1.0f)
			{
				already = qtrue; // (it went with that cut's piece)
			}
		}
		if (already)
		{
			continue;
		}
		const float score = G_SaberSliceSegmentDist(s_saberSliceHit.point, joint, child) - seg->radius * scale;
		if (score < best_score)
		{
			best_score = score;
			best_bone = b;
			best_seg = seg;
			VectorCopy(joint, best_joint);
			VectorCopy(child, best_child);
		}
	}
	// (the blade's hits are found nearly 10 units round it, and the point is on the blade: a fifth of the hits that kill
	// was "too far" from every bone and cut nothing. 2026-12-22)
	if (best_bone < 0 || !best_seg || best_score > 8.0f * scale + s_saberSliceHit.reach)
	{
		if (g_DebugSaberCombat.integer)
		{
			Com_Printf("Debug: saber slice on entity %d found no bone near the hit (slot %d, %.1f units off): old dismemberment\n",
				ent->s.number, best_bone, best_score);
		}
		return qfalse;
	}

	// the plane the blade swept through, turned towards the bone so a limb is never cut lengthwise
	vec3_t axis = { 0 }, normal = { 0 };
	VectorSubtract(best_child, best_joint, axis);
	const float seg_len = VectorNormalize(axis);
	if (seg_len < 1.0f)
	{
		return qfalse;
	}
	CrossProduct(s_saberSliceHit.blade, s_saberSliceHit.swing, normal);
	if (VectorNormalize(normal) < 0.001f)
	{
		VectorCopy(axis, normal);
	}
	if (DotProduct(normal, axis) < 0.0f)
	{
		VectorScale(normal, -1.0f, normal); // the cut away side is towards the child bone
	}
	{
		const float min_cos = SaberSlice_IsTorso(best_bone) ? 0.5f : SaberSlice_IsNeck(best_bone) ? 0.6f : 0.7f;
		const float cos_a = DotProduct(normal, axis);
		if (cos_a < min_cos)
		{
			vec3_t perp = { 0 };
			VectorMA(normal, -cos_a, axis, perp);
			if (VectorNormalize(perp) < 0.001f)
			{
				PerpendicularVector(perp, axis);
			}
			VectorScale(axis, min_cos, normal);
			VectorMA(normal, sqrtf(1.0f - min_cos * min_cos), perp, normal);
			VectorNormalize(normal);
		}
	}

	// DH 2026-12-02, as SP: a droid on legs or wheels keeps the side it STANDS on. The child bone of an astromech's body
	// is its leg: the legs were cut away and its dome stood in the air (it has no death animation that lays it down).
	// The upper side is the piece now.
	if (normal[2] < -0.3f && ent->client)
	{
		switch (G_DeathFXClass(ent))
		{
		case CLASS_R2D2:
		case CLASS_R5D2:
		case CLASS_GONK:
		case CLASS_MOUSE:
			VectorScale(normal, -1.0f, normal);
			break;
		default:
			break;
		}
	}

	// through the contact point, but crossing the bone inside its segment
	float dist = DotProduct(normal, s_saberSliceHit.point);
	vec3_t cut_center = { 0 };
	{
		const float n_joint = DotProduct(normal, best_joint);
		const float n_len = DotProduct(normal, axis) * seg_len;
		float t = n_len > 0.001f ? (dist - n_joint) / n_len : 0.5f;
		if (t < 0.15f)
		{
			t = 0.15f;
		}
		else if (t > 0.85f)
		{
			t = 0.85f;
		}
		dist = n_joint + t * n_len;
		VectorMA(best_joint, t * seg_len, axis, cut_center);
	}

	// store the cut in the anchor bone's space
	const int bolt = trap->G2API_AddBolt(ent->ghoul2, 0, best_seg->bone);
	mdxaBone_t bone_matrix = { 0 };
	if (!G_SaberSliceBoltMatrix(ent, bolt, &bone_matrix))
	{
		return qfalse;
	}
	const float world_plane[4] = { normal[0], normal[1], normal[2], dist };
	float bone_plane[4] = { 0 };
	SaberSlice_PlaneToBone((const float(*)[4])bone_matrix.matrix, world_plane, bone_plane);
	// who goes with the cut-away side: decided now, once, and sent with the cut (G_SaberSliceOwners)
	float cut_owners[2] = { 0 };
	G_SaberSliceOwners(ent, best_bone, world_plane, cut_owners);

	// the piece: the clients copy the body and cut both
	gentity_t* piece = G_Spawn();
	if (!piece)
	{
		return qfalse;
	}
	piece->classname = "playerlimb";
	G_SetOrigin(piece, best_joint); // the cgame turns the copy around the anchor bone (G2API_SetNewOrigin)
	piece->think = LimbThink;
	piece->touch = LimbTouch;
	piece->speed = level.time + Q_irand(8000, 16000);
	piece->nextthink = level.time + FRAMETIME;
	piece->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	piece->clipmask = MASK_SOLID | CONTENTS_THINGBOX; // (CONTENTS_THINGBOX, 2026-12-22: it lies on a crate as a body does, it fell through)
	piece->r.contents = CONTENTS_TRIGGER;
	piece->physicsObject = qtrue;
	{
		const float box = SaberSlice_IsTorso(best_bone) ? 6.0f : 3.0f;
		VectorSet(piece->r.mins, -box, -box, -box);
		VectorSet(piece->r.maxs, box, box, box);
	}
	piece->s.g2radius = 200;
	piece->s.eType = ET_GENERAL;
	piece->s.weapon = G2_MODEL_PART;
	piece->s.modelGhoul2 = G2_MODELPART_SLICE;
	piece->s.modelIndex = ent->s.number;
	piece->enemy = ent->enemy; // its sight event (LimbThink)
	piece->genericValue1 = ent->saberSliceSpawn; // the life of the body it was cut from (G_LimbBodyStaysMP)
	piece->s.generic1 = best_bone;
	piece->s.frame = ent->saberSliceCount + 1; // which of the body's cuts this is (+1; a client that sees the pieces only later takes them in this order)
	piece->startFrame = piece->endFrame = piece->s.frame; // (so G_Animate keeps it)
	piece->s.time = level.time; // when it was cut, 2026-12-22: a client that sees it only later does not see it glow and smoke afresh
	VectorCopy(bone_plane, piece->s.origin2);
	piece->s.angles2[0] = bone_plane[3];
	piece->s.angles2[1] = cut_owners[0];
	piece->s.angles2[2] = cut_owners[1];
	piece->s.iModelScale = ent->s.iModelScale;
	piece->s.customRGBA[0] = ent->s.customRGBA[0];
	piece->s.customRGBA[1] = ent->s.customRGBA[1];
	piece->s.customRGBA[2] = ent->s.customRGBA[2];
	piece->s.customRGBA[3] = ent->s.customRGBA[3];
	VectorSet(piece->r.currentAngles, 0, ent->client->ps.viewangles[YAW], 0);
	VectorCopy(piece->r.currentAngles, piece->s.apos.trBase);
	VectorClear(piece->s.apos.trDelta);

	// thrown along the swing (ExPhys units, like the old limbs), a little up
	{
		vec3_t swing = { 0 };
		VectorCopy(s_saberSliceHit.swing, swing);
		VectorNormalize(swing);
		piece->epGravFactor = 0;
		VectorScale(ent->client->ps.velocity, 0.4f, piece->epVelocity);
		VectorMA(piece->epVelocity, SaberSlice_IsTorso(best_bone) ? 25.0f : 50.0f, swing, piece->epVelocity);
		VectorMA(piece->epVelocity, 12.0f, normal, piece->epVelocity);
		piece->epVelocity[2] += SaberSlice_IsTorso(best_bone) ? 8.0f : 18.0f;
	}
	{
		trace_t trace = { 0 };
		trap->Trace(&trace, piece->r.currentOrigin, piece->r.mins, piece->r.maxs, piece->r.currentOrigin, piece->s.number,
			piece->clipmask, qfalse, 0, 0);
		if (trace.startsolid)
		{
			VectorSet(piece->r.mins, -2, -2, -2);
			VectorSet(piece->r.maxs, 2, 2, 2);
		}
	}
	G_LimbBodyStart(piece, ent, best_seg->bone, best_bone, bone_plane); // (DH 2026-12-04: its points, before this cut counts as the body's)
	trap->LinkEntity((sharedEntity_t*)piece);
	if (SaberSlice_IsTorso(best_bone))
	{
		G_HeldBodyGripToPieceMP(ent, piece); // (DH 2026-12-03: the upper half stays in the grip)
	}

	if (ent->saberSliceCount >= 0 && ent->saberSliceCount < 4)
	{
		ent->saberSliceGoneSlot[ent->saberSliceCount] = best_bone;
		memcpy(ent->saberSliceGonePlane[ent->saberSliceCount], bone_plane, sizeof(bone_plane));
		ent->saberSliceGoneOwned[ent->saberSliceCount][0] = cut_owners[0];
		ent->saberSliceGoneOwned[ent->saberSliceCount][1] = cut_owners[1];
	}
	ent->saberSliceCount++;
	ent->saberSliceBones |= 1 << best_bone;

	// sparks where the blade went through
	{
		gentity_t* te = G_TempEntity(cut_center, EV_SABER_BODY_HIT);
		te->s.otherEntityNum = ent->s.number;
		te->s.otherentityNum2 = enemy ? enemy->s.number : ENTITYNUM_NONE;
		te->s.weapon = 0; //saberNum
		te->s.legsAnim = 0; //bladeNum
		VectorCopy(cut_center, te->s.origin);
		VectorCopy(normal, te->s.angles);
		te->s.eventParm = 16; //lots of sparks
	}

	// only one cut per hit
	s_saberSliceHit.victim = ENTITYNUM_NONE;
	return qtrue;
}

extern qboolean WP_SaberBodyNoCut(const gentity_t* body);

void G_CheckForDismemberment(gentity_t* ent, const gentity_t* enemy, vec3_t point, const int damage)
{
	int hit_loc = -1;
	int hit_loc_use = 0;
	vec3_t bolt_point = { 0 };
	const int dismember = g_dismember.integer;

	if (WP_SaberBodyNoCut(ent))
	{// a thrown saber sticks (or is stuck) in this body: a normal death, no saber cut or dismemberment (DH 2026-11-01)
		return;
	}

	if (!ent->ghoul2 || !trap->G2API_HaveWeGhoul2Models(ent->ghoul2))
	{// no skeleton to take bolts from (an entity killed without a ghoul2 instance)
		return;
	}

	if (!dismember)
	{
		return;
	}

	if (gGAvoidDismember == 1)
	{
		return;
	}

	// Saber Slice (2026-11-17): a killing saber blow always cuts where the blade hit, whatever the Model Dismemberment
	// level (Low / Medium only make the Classic limb cuts rarer); Off still turns it off
	const qboolean saber_slice_hit = g_saberSlice.integer && !s_gun_dismember
		&& s_saberSliceHit.victim == ent->s.number && level.time - s_saberSliceHit.time <= 150 ? qtrue : qfalse;

	if (gGAvoidDismember != 2 && !s_gun_dismember && !saber_slice_hit) // a gun kill always cuts, as in SP; g_dismember 0 still turns it off (2026-11-09)
	{
		//this means do the dismemberment regardless of randomness and damage
		if (Q_irand(0, 100) > dismember)
		{
			return;
		}

		if (damage < 5)
		{
			return;
		}
	}

	if (!BG_AnimSetIsHumanoidLike(ent->localAnimIndex))
	{
		// own skeleton (droids, creatures): a saber cuts it where the cut table knows its bones (DH 2026-10-31)
		if (!s_gun_dismember)
		{
			G_SaberSlice(ent, enemy);
		}

		if (!ent->NPC)
		{
			return;
		}

		if (ent->client->NPC_class != CLASS_PROTOCOL)
		{
			//this is the only non-humanoid allowed to do dismemberment.
			return;
		}
	}

	if (gGAvoidDismember == 2)
	{
		hit_loc = HL_HAND_RT;
	}
	else
	{
		if (d_saberGhoul2Collision.integer && ent->client && ent->client->g2LastSurfaceTime == level.time)
		{
			char hit_surface[MAX_QPATH] = { 0 };

			trap->G2API_GetSurfaceName(ent->ghoul2, ent->client->g2LastSurfaceHit, 0, hit_surface);

			if (hit_surface[0])
			{
				G_GetHitLocFromSurfName(ent, hit_surface, &hit_loc, point, vec3_origin, vec3_origin, MOD_UNKNOWN);
			}
		}

		if (hit_loc == -1)
		{
			hit_loc = G_GetHitLocation(ent, point);
		}
	}

	switch (hit_loc)
	{
	case HL_FOOT_RT:
	case HL_LEG_RT:
		hit_loc_use = G2_MODELPART_RLEG;
		break;
	case HL_FOOT_LT:
	case HL_LEG_LT:
		hit_loc_use = G2_MODELPART_LLEG;
		break;
	case HL_WAIST:
		hit_loc_use = G2_MODELPART_WAIST;
		break;
	case HL_ARM_RT:
		hit_loc_use = G2_MODELPART_RARM;
		break;
	case HL_HAND_RT:
		hit_loc_use = G2_MODELPART_RHAND;
		break;
	case HL_ARM_LT:
	case HL_HAND_LT:
		hit_loc_use = G2_MODELPART_LARM;
		break;
	case HL_HEAD:
		hit_loc_use = G2_MODELPART_HEAD;
		break;
	default:
		if (s_gun_dismember)
		{
			return; // a gun hit on the chest or back takes nothing, only arm and hand hits take arms
		}
		hit_loc_use = G_GetHitQuad(ent, point);
		break;
	}

	if (hit_loc_use == -1)
	{
		return;
	}

	if (s_gun_arms_only && hit_loc_use != G2_MODELPART_RARM && hit_loc_use != G2_MODELPART_RHAND
		&& hit_loc_use != G2_MODELPART_LARM)
	{
		return; // a pistol takes an arm or a hand at the most
	}

	// a saber hit cuts at the blade's contact point (guns and claws keep the old limbs)
	if (G_SaberSlice(ent, enemy))
	{
		return;
	}
	if (g_saberSlice.integer && ent->saberSliceCount > 0 && ent->client
		&& ent->saberSliceSpawn == ent->client->ps.persistant[PERS_SPAWN_COUNT]
		&& s_saberSliceHit.victim == ent->s.number && level.time - s_saberSliceHit.time <= 150)
	{
		return; // already sliced by a saber: never mix in the old limb cuts
	}

	if (ent->client)
	{
		G_GetDismemberBolt(ent, bolt_point, hit_loc_use);
		if (g_austrian.integer
			&& (level.gametype == GT_DUEL || level.gametype == GT_POWERDUEL))
		{
			G_LogPrintf("Duel Dismemberment: %s dismembered at %s\n", ent->client->pers.netname, hitLocName[hit_loc]);
		}
	}
	else
	{
		G_GetDismemberLoc(ent, bolt_point, hit_loc_use);
	}
	G_Dismember(ent, enemy, bolt_point, hit_loc_use);
}

// (2026-12-14) SP PM_SaberLockBreak: against a boss, sub-boss, shadowtrooper or jedi master NPC 4 super breaks in 5 are
// normal breaks (bg_saber.c PM_SaberLockBreak, server only)
qboolean G_SaberLockBossResistsSuperBreak(const int loser_num)
{
	if (loser_num < 0 || loser_num >= ENTITYNUM_WORLD)
	{
		return qfalse;
	}
	const gentity_t* loser = &g_entities[loser_num];

	if (!loser->inuse || !loser->client || !loser->NPC)
	{
		return qfalse;
	}
	if (loser->NPC->aiFlags & NPCAI_BOSS_CHARACTER || loser->NPC->aiFlags & NPCAI_SUBBOSS_CHARACTER
		|| loser->client->NPC_class == CLASS_SHADOWTROOPER || loser->client->NPC_class == CLASS_JEDIMASTER)
	{
		return Q_irand(0, 4) ? qtrue : qfalse;
	}
	return qfalse;
}

// (2026-12-14) SP PM_SaberLockBreak (bg_pmove.cpp): a normal win of a single vs. single saber lock may cut off the
// loser's sword hand - he plays BOTH_RIGHTHANDCHOPPEDOFF and dies (no disarm then). Only with g_allowSuperSaberLockBreaks
// on, when the winner's saber offense beats Q_irand(1, 2), the loser is an NPC (Kyle, Luke, Yoda, Tavion, Alora, Vader
// and Desann only at 50 health or less) or a player at 10 health or less, and Q_irand(0, 25) is below the victory
// strength (above 3). Called by the server's pmove (bg_saber.c PM_SaberLockBreak). SP's slow motion for the player is
// left out (MP has no time of its own per player); the camera shake is kept.
qboolean G_SaberLockHandChop(const int winner_num, const int loser_num, const int victory_strength,
	const qboolean single_vs_single)
{
	vec3_t hand_point = { 0 };
	vec3_t throw_dir = { 0, 0, 350 };

	if (!single_vs_single || victory_strength <= 3
		|| winner_num < 0 || winner_num >= ENTITYNUM_WORLD || loser_num < 0 || loser_num >= ENTITYNUM_WORLD)
	{
		return qfalse;
	}
	gentity_t* winner = &g_entities[winner_num];
	gentity_t* loser = &g_entities[loser_num];

	if (!winner->inuse || !winner->client || !loser->inuse || !loser->client || !loser->ghoul2 || loser->health <= 0)
	{
		return qfalse;
	}
	if (Q_irand(FORCE_LEVEL_1, FORCE_LEVEL_2) >= winner->client->ps.fd.forcePowerLevel[FP_SABER_OFFENSE])
	{
		return qfalse;
	}
	if (loser->NPC)
	{
		const int npc_class = loser->client->NPC_class;

		if ((npc_class == CLASS_KYLE || npc_class == CLASS_LUKE || npc_class == CLASS_YODA || npc_class == CLASS_TAVION
			|| npc_class == CLASS_ALORA || npc_class == CLASS_VADER || npc_class == CLASS_DESANN) && loser->health > 50)
		{
			return qfalse;
		}
	}
	else if (loser->health > 10)
	{
		return qfalse;
	}
	if (Q_irand(0, 25) >= victory_strength)
	{
		return qfalse;
	}

	NPC_SetAnim(loser, SETANIM_BOTH, BOTH_RIGHTHANDCHOPPEDOFF, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	loser->client->dismembered = qfalse;
	G_GetDismemberBolt(loser, hand_point, G2_MODELPART_RHAND);
	G_Dismember(loser, winner, hand_point, G2_MODELPART_RHAND);
	G_Damage(loser, winner, winner, throw_dir, hand_point, loser->health >= 1000 ? loser->health + 1000 : loser->health + 10,
		DAMAGE_NO_PROTECTION | DAMAGE_NO_ARMOR | DAMAGE_NO_KNOCKBACK | DAMAGE_NO_HIT_LOC, MOD_SABER);

	if (!winner->NPC && !(winner->r.svFlags & SVF_BOT))
	{
		CGCam_BlockShakeMP(winner->r.currentOrigin, winner, 0.45f, 100);
	}
	if (loser->NPC && loser->health > 1)
	{
		loser->client->AmputateDamage = loser->health > 100 ? 200 : 20;
		loser->client->AmputateTime = level.time + 1000;
	}
	return qtrue;
}

void G_CheckForblowingup(gentity_t* ent, const gentity_t* enemy, const int damage)
{
	vec3_t bolt_point = { 0 };
	const int dismember = g_dismember.integer;

	if (!ent->ghoul2 || !trap->G2API_HaveWeGhoul2Models(ent->ghoul2))
	{// no skeleton to take bolts from (an entity killed without a ghoul2 instance)
		return;
	}

	if (!BG_AnimSetIsHumanoidLike(ent->localAnimIndex))
	{
		if (!ent->NPC)
		{
			return;
		}

		if (ent->client->NPC_class != CLASS_PROTOCOL)
		{
			//this is the only non-humanoid allowed to do dismemberment.
			return;
		}
	}

	if (!dismember)
	{
		return;
	}

	if (gGAvoidDismember == 1)
	{
		return;
	}

	if (gGAvoidDismember != 2)
	{
		//this means do the dismemberment regardless of randomness and damage
		if (Q_irand(0, 100) > dismember)
		{
			return;
		}

		if (damage < 5)
		{
			return;
		}
	}
	G_GetDismemberBolt(ent, bolt_point, G2_MODELPART_HEAD);
	G_Dismember(ent, enemy, bolt_point, G2_MODELPART_HEAD);
	G_GetDismemberBolt(ent, bolt_point, G2_MODELPART_LARM);
	G_Dismember(ent, enemy, bolt_point, G2_MODELPART_LARM);
	G_GetDismemberBolt(ent, bolt_point, G2_MODELPART_RARM);
	G_Dismember(ent, enemy, bolt_point, G2_MODELPART_RARM);
	G_GetDismemberBolt(ent, bolt_point, G2_MODELPART_LLEG);
	G_Dismember(ent, enemy, bolt_point, G2_MODELPART_LLEG);
	G_GetDismemberBolt(ent, bolt_point, G2_MODELPART_RLEG);
	G_Dismember(ent, enemy, bolt_point, G2_MODELPART_RLEG);
	G_GetDismemberBolt(ent, bolt_point, G2_MODELPART_WAIST);
	G_Dismember(ent, enemy, bolt_point, G2_MODELPART_WAIST);
}

static void G_LocationBasedDamageModifier(gentity_t* ent, vec3_t point, const int mod, const int dflags, int* damage)
{
	int hit_loc = -1;

	if (!g_locationBasedDamage.integer)
	{
		//then leave it alone
		return;
	}

	if (dflags & DAMAGE_NO_HIT_LOC)
	{
		//then leave it alone
		return;
	}

	if (mod == MOD_SABER && *damage <= 1)
	{
		//don't bother for idle damage
		return;
	}

	if (!point)
	{
		return;
	}

	if (ent->client && ent->client->NPC_class == CLASS_VEHICLE)
	{
		//no location-based damage on vehicles
		return;
	}

	if (d_saberGhoul2Collision.integer && ent->client && ent->client->g2LastSurfaceTime == level.time && mod ==
		MOD_SABER ||
		//using ghoul2 collision? Then if the mod is a saber we should have surface data from the last hit (unless thrown).
		d_projectileGhoul2Collision.integer && ent->client && ent->client->g2LastSurfaceTime == level.time)
		//It's safe to assume we died from the projectile that just set our surface index. So, go ahead and use that as the surf I guess.
	{
		char hit_surface[MAX_QPATH] = { 0 };

		trap->G2API_GetSurfaceName(ent->ghoul2, ent->client->g2LastSurfaceHit, 0, hit_surface);

		if (hit_surface[0])
		{
			G_GetHitLocFromSurfName(ent, hit_surface, &hit_loc, point, vec3_origin, vec3_origin, MOD_UNKNOWN);
		}
	}

	if (hit_loc == -1)
	{
		hit_loc = G_GetHitLocation(ent, point);
	}

	switch (hit_loc)
	{
	case HL_FOOT_RT:
	case HL_FOOT_LT:
		*damage *= 0.5;
		break;
	case HL_LEG_RT:
	case HL_LEG_LT:
		*damage *= 0.7;
		break;
	case HL_WAIST:
	case HL_BACK_RT:
	case HL_BACK_LT:
	case HL_BACK:
	case HL_CHEST_RT:
	case HL_CHEST_LT:
	case HL_CHEST:
		break; //normal damage
	case HL_ARM_RT:
	case HL_ARM_LT:
		*damage *= 0.85;
		break;
	case HL_HAND_RT:
	case HL_HAND_LT:
		*damage *= 0.6;
		break;
	case HL_HEAD:
		*damage *= 1.3;
		break;
	default:
		break; //do nothing then
	}
}

/*
Missions: a hit does what SP's does to that part of the body (2026-12-23). SP has two rules, both after the armor and for
everybody who is hit, by a blade too: the part of the model that was hit (damageModifier: G_MissionBodyPartDamage) and, for
humanoids, how high the hit is (G_LocationDamage). MP's own rule (G_LocationBasedDamageModifier: other factors, before the
armor, explosives too) stays for the other game types.
*/
extern qboolean G_IsMission(void); // g_ICARUScb.c

// SP G_NonLocationSpecificDamage: what does not care where it hits
static qboolean G_MissionNoHitPlace(const gentity_t* inflictor, const int mod)
{
	switch (mod)
	{
	case MOD_MELEE:
	case MOD_REPEATER_ALT:
	case MOD_REPEATER_ALT_SPLASH:
	case MOD_FLECHETTE_ALT_SPLASH:
	case MOD_ROCKET:
	case MOD_ROCKET_SPLASH:
	case MOD_ROCKET_HOMING:
	case MOD_ROCKET_HOMING_SPLASH:
	case MOD_THERMAL:
	case MOD_THERMAL_SPLASH:
	case MOD_TRIP_MINE_SPLASH:
	case MOD_TIMED_MINE_SPLASH:
	case MOD_DET_PACK_SPLASH:
	case MOD_CONC:
	case MOD_CRUSH:
	case MOD_VEH_EXPLOSION:
		return qtrue;
	case MOD_VEHICLE:
		// (a ship's rockets: MOD_ROCKET in SP, its guns count as emplaced ones)
		return inflictor && inflictor->s.weapon == WP_ROCKET_LAUNCHER ? qtrue : qfalse;
	default:
		return qfalse;
	}
}

// the place on the model this hit's trace found, HL_NONE for all damage SP gives no place: splash, fire, falls, ...
static int G_MissionHitPlace(gentity_t* targ, const gentity_t* inflictor, vec3_t point, const int dflags, const int mod)
{
	int hit_loc = HL_NONE;
	char hit_surface[MAX_QPATH] = { 0 };

	if (!targ->client || !point || dflags & DAMAGE_RADIUS)
	{
		return HL_NONE;
	}
	if (mod != MOD_SABER && mod != MOD_DISRUPTOR && mod != MOD_DISRUPTOR_SNIPER && mod != MOD_CONC_ALT
		&& (!inflictor || inflictor->s.eType != ET_MISSILE))
	{
		return HL_NONE;
	}
	// SP G_GetHitLocFromSurfName knows no places on these
	if (targ->client->NPC_class == CLASS_PROJECTION
		|| targ->NPC_type && (!Q_stricmp("md_grie_egg", targ->NPC_type)
			|| !Q_stricmp("md_grie2_egg", targ->NPC_type)
			|| !Q_stricmp("md_grie3_egg", targ->NPC_type)
			|| !Q_stricmp("md_grie4_egg", targ->NPC_type)
			|| !Q_stricmp("md_grievous", targ->NPC_type)
			|| !Q_stricmp("md_grievous4", targ->NPC_type)
			|| !Q_stricmp("md_grievous_robed", targ->NPC_type)
			|| !Q_stricmp("md_dro_am", targ->NPC_type)))
	{
		return HL_NONE;
	}
	if (targ->client->g2LastSurfaceTime != level.time)
	{
		// (a thrown saber that found the box, not the model: no place and all of its damage, as in SP. By the height of
		// the point a wampa was hit in the foot, a quarter)
		return HL_NONE;
	}
	trap->G2API_GetSurfaceName(targ->ghoul2, targ->client->g2LastSurfaceHit, targ->client->g2LastSurfaceModel, hit_surface);
	if (hit_surface[0])
	{
		G_GetHitLocFromSurfName(targ, hit_surface, &hit_loc, point, vec3_origin, vec3_origin, MOD_UNKNOWN);
	}
	return hit_loc;
}

// SP's damageModifier
static int G_MissionBodyPartDamage(gentity_t* targ, const gentity_t* inflictor, vec3_t point, const int dflags, const int mod,
	const int take)
{
	float part = 1.0f;

	if (take <= 0 || G_MissionNoHitPlace(inflictor, mod))
	{
		return take;
	}
	switch (G_MissionHitPlace(targ, inflictor, point, dflags, mod))
	{
	case HL_FOOT_RT:
	case HL_FOOT_LT:
	case HL_HAND_RT:
	case HL_HAND_LT:
		part = 0.25f;
		break;
	case HL_ARM_RT:
	case HL_ARM_LT:
		part = 0.5f;
		break;
	case HL_LEG_RT:
	case HL_LEG_LT:
		part = 0.75f;
		break;
	default:
		break;
	}
	return (int)ceilf((float)take * part);
}

// SP NPC_IsNotDismemberable: for these the height of the hit counts nothing
static qboolean G_MissionNoHeightDamage(const gentity_t* targ)
{
	switch (targ->client->NPC_class)
	{
	case CLASS_ATST:
	case CLASS_HOWLER:
	case CLASS_RANCOR:
	case CLASS_SAND_CREATURE:
	case CLASS_WAMPA:
	case CLASS_INTERROGATOR:
	case CLASS_MARK1:
	case CLASS_MARK2:
	case CLASS_GALAKMECH:
	case CLASS_MINEMONSTER:
	case CLASS_MOUSE:
	case CLASS_PROBE:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_REMOTE:
	case CLASS_SEEKER:
	case CLASS_SENTRY:
	case CLASS_ROCKETTROOPER:
	case CLASS_ASSASSIN_DROID:
	case CLASS_HAZARD_TROOPER:
	case CLASS_VEHICLE:
	case CLASS_DROIDEKA:
	case CLASS_SBD:
	case CLASS_PROJECTION:
		return qtrue;
	default:
		return qfalse;
	}
}

// SP G_LocationDamage's factors, with lasthurt_location set (by G_LocationDamage below); like there the menu's "weapon
// dismemberment" turns them off
static int G_MissionHeightDamage(const gentity_t* targ, int take)
{
	const int location = targ->client->lasthurt_location;

	if (g_gundismemberment.integer <= 0)
	{
		return take;
	}
	switch (location & ~(LOCATION_BACK | LOCATION_LEFT | LOCATION_RIGHT | LOCATION_FRONT))
	{
	case LOCATION_HEAD:
		take *= 1.8f;
		break;
	case LOCATION_FACE:
		take *= location & LOCATION_FRONT ? 2.0f : 1.6f;
		break;
	case LOCATION_SHOULDER:
		take *= location & (LOCATION_FRONT | LOCATION_BACK) ? 1.1f : 1.0f;
		break;
	case LOCATION_CHEST:
		take *= location & (LOCATION_FRONT | LOCATION_BACK) ? 1.2f : 1.1f;
		break;
	case LOCATION_STOMACH:
		take *= 1.1f;
		break;
	case LOCATION_GROIN:
		take *= location & LOCATION_FRONT ? 1.1f : 1.0f;
		break;
	case LOCATION_LEG:
		take *= 0.8f;
		break;
	case LOCATION_FOOT:
		take *= 0.7f;
		break;
	default:
		break;
	}
	return take;
}

/*
===================================
rww - end dismemberment/lbd
===================================
*/

qboolean G_ThereIsAMaster(void)
{
	int i = 0;

	while (i < MAX_CLIENTS)
	{
		const gentity_t* ent = &g_entities[i];

		if (ent && ent->client && ent->client->ps.isJediMaster)
		{
			return qtrue;
		}

		i++;
	}

	return qfalse;
}

extern qboolean Rosh_BeingHealed(const gentity_t* self);
#endif

void G_Knockdown(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, const qboolean breakSaberLock)
{
	if (!self || !self->client)
	{
		return;
	}

#ifdef SP_GAME
	if (self->client->ps.repulseChargeStart || self->client->ps.forcePowersActive & (1 << FP_DARK_STASIS | 1 << FP_PROJECTION))
	{
#else
	if (self->client->repulseChargeStart || self->client->ps.fd.forcePowersActive & (1 << FP_DARK_STASIS | 1 << FP_PROJECTION))
	{
#endif
		return; // charging Force Repulse, Dark Stasis or Force Projection active: can't be knocked down
	}

	if (self->client->NPC_class == CLASS_ROCKETTROOPER)
	{
		return;
	}

#ifdef SP_GAME
	//already on the ground (a kick puts them in the knockdown anim before calling this): too late to dodge it,
	//or they would flip straight up off the floor
	const qboolean already_down = PM_InKnockDown(&self->client->ps);

	if (!already_down && Boba_StopKnockdown(self, attacker, push_dir))
	{
		return;
	}
	if (!already_down && Jedi_StopKnockdown(self, push_dir))
	{
#else
	if (Boba_StopKnockdown(self, attacker, push_dir, qfalse))
	{
		return;
	}
	if (Jedi_StopKnockdown(self, push_dir))
	{
#endif
		//They can sometimes backflip instead of be knocked down
		return;
	}
	if (PM_LockedAnim(self->client->ps.legsAnim))
	{
		//stuck doing something else
		return;
	}
#ifdef SP_GAME
	if (Rosh_BeingHealed(self))
	{
		return;
	}
	if (PM_FaceProtectAnim(self->client->ps.torsoAnim))
	{
#else
	if (PM_FaceProtectAnim(self->client->ps.torsoAnim))
	{
		//Protect face against lightning and fire
		return;
	}
	if (Rosh_BeingHealed(self))
	{
#endif
		//Protect face against lightning and fire
		return;
	}
	strength *= 3;

	//break out of a saberLock?
	if (self->client->ps.saberLockTime > level.time)
	{
		if (breakSaberLock)
		{
			self->client->ps.saberLockTime = 0;
			self->client->ps.saberLockEnemy = ENTITYNUM_NONE;
		}
		else
		{
			return;
		}
	}

	if (self->health > 0)
	{
#ifdef SP_GAME
		if (!self->s.number)
		{
			NPC_SetPainEvent(self);
		}
		else
		{
			GEntity_PainFunc(self, attacker, attacker, self->currentOrigin, 0, MOD_MELEE);
#else
		//racc - make a pain noise whenever you're knocked down.
		if (self->s.number < MAX_CLIENTS)
		{
			NPC_SetPainEvent(self);
		}
		else
		{
			//npc
			NPC_Pain(self, attacker, 0);
#endif
		}

		//racc - check to see if an NPC should get conventently kicked off a nearby cliff.
		G_CheckLedgeDive(self, 72, push_dir, qfalse, qfalse);

#ifdef SP_GAME
		if (self->client->ps.SaberActive())
		{
			if (self->client->ps.saber[1].Active())
			{
				//turn off second saber
				G_Sound(self, self->client->ps.saber[1].soundOff);
			}
			else if (self->client->ps.saber[0].Active())
			{
				//turn off first
				G_Sound(self, self->client->ps.saber[0].soundOff);
			}
			self->client->ps.SaberDeactivate();
#else
		if (!self->client->ps.saberHolstered)
		{
			if (self->client->saber[0].soundOff)
			{
				G_Sound(self, CHAN_WEAPON, self->client->saber[0].soundOff);
			}
			if (self->client->saber[1].soundOff)
			{
				G_Sound(self, CHAN_WEAPON, self->client->saber[1].soundOff);
			}
			self->client->ps.saberHolstered = 2;
#endif
		}

		if (!PM_RollingAnim(self->client->ps.legsAnim)
			&& !PM_InKnockDown(&self->client->ps))
		{
			int knock_anim = 0; //default knockdown
#ifdef SP_GAME
			if (!self->s.number && strength < 300)
			{
				//player only knocked down if pushed *hard*
				return;
			}
#endif
			if (PM_CrouchAnim(self->client->ps.legsAnim))
			{
				//crouched knockdown
				knock_anim = BOTH_KNOCKDOWN4;
			}
			else
			{
				//plain old knockdown
#ifdef SP_GAME
				vec3_t p_l_fwd = {};
				const vec3_t p_l_angles = { 0, self->client->ps.viewangles[YAW], 0 };
				AngleVectors(p_l_angles, p_l_fwd, nullptr, nullptr);
#else
				vec3_t p_l_fwd = { 0 }, pLAngles = { 0 };
				VectorSet(pLAngles, 0, self->client->ps.viewangles[YAW], 0);
				AngleVectors(pLAngles, p_l_fwd, NULL, NULL);
#endif
				if (DotProduct(p_l_fwd, push_dir) > 0.2f)
				{
					//pushing him from behind
					knock_anim = BOTH_KNOCKDOWN3;
				}
				else
				{
					//pushing him from front
					knock_anim = BOTH_KNOCKDOWN1;
				}
			}
			if (knock_anim == BOTH_KNOCKDOWN1 && strength > 100)
			{
				//push *hard*
				knock_anim = BOTH_KNOCKDOWN2;
			}
			NPC_SetAnim(self, SETANIM_BOTH, knock_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

			if (self->s.number >= MAX_CLIENTS)
			{
				//randomize getup times
				const int add_time = Q_irand(-200, 200);
				self->client->ps.SHR_legsAnimTimer += add_time;
				self->client->ps.SHR_torsoAnimTimer += add_time;
			}
			else
			{
				//player holds extra long so you have more time to decide to do the quick getup
#ifdef SP_GAME
				if (PM_KnockDownAnim(self->client->ps.legsAnim))
				{
					if (!self->NPC)
					{
#else
				if (BG_KnockDownAnim(self->client->ps.legsAnim))
				{
					if (!(self->r.svFlags & SVF_BOT))
					{
#endif
						self->client->ps.SHR_legsAnimTimer += PLAYER_KNOCKDOWN_HOLD_EXTRA_TIME;
						self->client->ps.SHR_torsoAnimTimer += PLAYER_KNOCKDOWN_HOLD_EXTRA_TIME;
					}
#ifdef SP_GAME
					else
					{
#else
					else if (self->NPC)
					{
#endif
						self->client->ps.SHR_legsAnimTimer += NPC_KNOCKDOWN_HOLD_EXTRA_TIME;
						self->client->ps.SHR_torsoAnimTimer += NPC_KNOCKDOWN_HOLD_EXTRA_TIME;
					}
#ifndef SP_GAME
					else
					{
						self->client->ps.legsTimer += BOT_KNOCKDOWN_HOLD_EXTRA_TIME;
						self->client->ps.torsoTimer += BOT_KNOCKDOWN_HOLD_EXTRA_TIME;
					}
#endif
				}
			}
			if (attacker->NPC && attacker->enemy == self)
			{
				//pushed pushed down his enemy
				G_AddVoiceEvent(attacker, Q_irand(EV_GLOAT1, EV_GLOAT3), 3000);
				attacker->NPC->blockedSpeechDebounceTime = level.time + 3000;
			}
		}
	}
}

void G_KnockOver(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, const qboolean breakSaberLock)
{
	if (!self || !self->client)
	{
		return;
	}

	if (self->client->NPC_class == CLASS_ROCKETTROOPER)
	{
		return;
	}

#ifdef SP_GAME
	//already on the ground: too late to dodge it (see G_Knockdown)
	const qboolean already_down = PM_InKnockDown(&self->client->ps);

	if (!already_down && Boba_StopKnockdown(self, attacker, push_dir, qfalse))
	{
		return;
	}
	if (!already_down && Jedi_StopKnockdown(self, push_dir))
	{
#else
	if (Boba_StopKnockdown(self, attacker, push_dir, qfalse))
	{
		return;
	}
	if (Jedi_StopKnockdown(self, push_dir))
	{
#endif
		//They can sometimes backflip instead of be knocked down
		return;
	}
	if (PM_LockedAnim(self->client->ps.legsAnim))
	{
		//stuck doing something else
		return;
	}
#ifdef SP_GAME
	if (Rosh_BeingHealed(self))
	{
		return;
	}
#endif
	if (PM_FaceProtectAnim(self->client->ps.torsoAnim))
	{
		//Protect face against lightning and fire
		return;
	}
	strength *= 3;

	//break out of a saberLock?
	if (self->client->ps.saberLockTime > level.time)
	{
		if (breakSaberLock)
		{
			self->client->ps.saberLockTime = 0;
			self->client->ps.saberLockEnemy = ENTITYNUM_NONE;
		}
		else
		{
			return;
		}
	}

	if (self->health > 0)
	{
#ifdef SP_GAME
		NPC_SetPainEvent(self);
#else
		if (self->s.number < MAX_CLIENTS)
		{
			NPC_SetPainEvent(self);
		}
		else
		{
			//npc
			NPC_Pain(self, attacker, 0);
		}
#endif
		G_CheckLedgeDive(self, 72, push_dir, qfalse, qfalse);

#ifdef SP_GAME
		if (self->client->ps.SaberActive())
		{
			if (self->client->ps.saber[1].Active())
			{
				//turn off second saber
				G_Sound(self, self->client->ps.saber[1].soundOff);
			}
			else if (self->client->ps.saber[0].Active())
			{
				//turn off first
				G_Sound(self, self->client->ps.saber[0].soundOff);
			}
			self->client->ps.SaberDeactivate();
#else
		if (!self->client->ps.saberHolstered)
		{
			if (self->client->saber[0].soundOff)
			{
				G_Sound(self, CHAN_WEAPON, self->client->saber[0].soundOff);
			}
			if (self->client->saber[1].soundOff)
			{
				G_Sound(self, CHAN_WEAPON, self->client->saber[1].soundOff);
			}
			self->client->ps.saberHolstered = 2;
#endif
		}

		if (!PM_RollingAnim(self->client->ps.legsAnim)
			&& !PM_InKnockDown(&self->client->ps))
		{
			int knock_anim = 0; //default knockdown

			if (PM_CrouchAnim(self->client->ps.legsAnim))
			{
				//crouched knockdown
				knock_anim = BOTH_KNOCKDOWN4;
			}
			else
			{
				//plain old knockdown
#ifdef SP_GAME
				vec3_t p_l_fwd = {};
				const vec3_t p_l_angles = { 0, self->client->ps.viewangles[YAW], 0 };
				AngleVectors(p_l_angles, p_l_fwd, nullptr, nullptr);
#else
				vec3_t p_l_fwd = { 0 }, pLAngles = { 0 };
				VectorSet(pLAngles, 0, self->client->ps.viewangles[YAW], 0);
				AngleVectors(pLAngles, p_l_fwd, NULL, NULL);
#endif
				if (DotProduct(p_l_fwd, push_dir) > 0.2f)
				{
					//pushing him from behind
					knock_anim = BOTH_KNOCKDOWN3;
				}
				else
				{
					//pushing him from front
					knock_anim = BOTH_KNOCKDOWN1;
				}
			}
			if (knock_anim == BOTH_KNOCKDOWN1 && strength > 100)
			{
				//push *hard*
				knock_anim = BOTH_KNOCKDOWN2;
			}
			NPC_SetAnim(self, SETANIM_BOTH, knock_anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);

			if (self->s.number >= MAX_CLIENTS)
			{
				//randomize getup times
				const int add_time = Q_irand(-200, 200);
				self->client->ps.SHR_legsAnimTimer += add_time;
				self->client->ps.SHR_torsoAnimTimer += add_time;
			}
			else
			{
				//player holds extra long so you have more time to decide to do the quick getup
#ifdef SP_GAME
				if (PM_KnockDownAnim(self->client->ps.legsAnim))
				{
					if (!self->NPC)
					{
						self->client->ps.legsAnimTimer += PLAYER_KNOCKOVER_HOLD_EXTRA_TIME;
						self->client->ps.torsoAnimTimer += PLAYER_KNOCKOVER_HOLD_EXTRA_TIME;
					}
					else
					{
						self->client->ps.legsAnimTimer += NPC_KNOCKOVER_HOLD_EXTRA_TIME;
						self->client->ps.torsoAnimTimer += NPC_KNOCKOVER_HOLD_EXTRA_TIME;
					}
#else
				if (BG_KnockDownAnim(self->client->ps.legsAnim))
				{
					self->client->ps.legsTimer += BOT_KNOCKOVER_HOLD_EXTRA_TIME;
					self->client->ps.torsoTimer += BOT_KNOCKOVER_HOLD_EXTRA_TIME;
#endif
				}
			}
			if (attacker->NPC && attacker->enemy == self)
			{
				//pushed pushed down his enemy
				G_AddVoiceEvent(attacker, Q_irand(EV_GLOAT1, EV_GLOAT3), 3000);
				attacker->NPC->blockedSpeechDebounceTime = level.time + 3000;
			}
		}
	}
}

static void G_CheckKnockdown(gentity_t* targ, gentity_t* attacker, vec3_t new_dir, const int dflags, const int mod)
{
	if (!targ || !attacker)
	{
		return;
	}
	if (!(dflags & DAMAGE_RADIUS))
	{
		//not inherently explosive damage, check mod
#ifdef SP_GAME
		if (mod != MOD_REPEATER_ALT
			&& mod != MOD_FLECHETTE_ALT
			&& mod != MOD_ROCKET
			&& mod != MOD_ROCKET_ALT
			&& mod != MOD_CONC
			&& mod != MOD_CONC_ALT
			&& mod != MOD_THERMAL
			&& mod != MOD_THERMAL_ALT
			&& mod != MOD_DETPACK
			&& mod != MOD_LASERTRIP
			&& mod != MOD_LASERTRIP_ALT
			&& mod != MOD_EXPLOSIVE
			&& mod != MOD_EXPLOSIVE_SPLASH
			&& mod != MOD_DESTRUCTION)
		{
#else
		if (mod != MOD_REPEATER_ALT
			&& mod != MOD_FLECHETTE_ALT_SPLASH
			&& mod != MOD_ROCKET
			&& mod != MOD_ROCKET_HOMING
			&& mod != MOD_CONC
			&& mod != MOD_CONC_ALT
			&& mod != MOD_THERMAL
			&& mod != MOD_DET_PACK_SPLASH
			&& mod != MOD_TRIP_MINE_SPLASH
			&& mod != MOD_VEH_EXPLOSION)
		{
#endif
			return;
		}
	}

	if (!targ->client || targ->client->NPC_class == CLASS_PROTOCOL || !g_standard_humanoid(targ))
	{
		return;
	}

	if (targ->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		//already in air
		return;
	}

	if (!targ->s.number)
	{
		//player less likely to be knocked down
#ifdef SP_GAME
		if (!g_spskill->integer)
		{
			//never in easy
			return;
		}
		if (!cg.renderingThirdPerson || cg.zoomMode)
		{
			//never if not in chase camera view (so more likely with saber out)
			return;
		}
		if (g_spskill->integer == 1)
		{
			//33% chance on medium
			if (Q_irand(0, 2))
			{
				return;
			}
		}
		else
		{
			//50% chance on hard
			if (Q_irand(0, 1))
			{
				return;
			}
		}
	}
#else
		if (targ->client->ps.zoomMode)
		{
			//never if not in chase camera view (so more likely with saber out)
			return;
		}
		if (Q_irand(0, 1))
		{
			return;
		}
	}
#endif

	const float strength = VectorLength(targ->client->ps.velocity);
	if (targ->client->ps.velocity[2] > 100 && strength > Q_irand(150, 350)) //600 ) )
	{
		//explosive concussion possibly do a knockdown?
		G_Knockdown(targ, attacker, new_dir, strength, qtrue);
	}
}

static void G_CheckLightningKnockdown(gentity_t* targ, gentity_t* attacker, vec3_t new_dir, const int dflags, const int mod)
{
	if (!targ || !attacker)
	{
		return;
	}
	if (!(dflags & DAMAGE_RADIUS))
	{
		//not inherently explosive damage, check mod
#ifdef SP_GAME
		if (mod != MOD_REPEATER_ALT
			&& mod != MOD_FLECHETTE_ALT
			&& mod != MOD_ROCKET
			&& mod != MOD_ROCKET_ALT
			&& mod != MOD_CONC
			&& mod != MOD_CONC_ALT
			&& mod != MOD_THERMAL
			&& mod != MOD_THERMAL_ALT
			&& mod != MOD_DETPACK
			&& mod != MOD_LASERTRIP
			&& mod != MOD_LASERTRIP_ALT
			&& mod != MOD_EXPLOSIVE
			&& mod != MOD_EXPLOSIVE_SPLASH
			&& mod != MOD_DESTRUCTION)
		{
#else
		if (mod != MOD_REPEATER_ALT
			&& mod != MOD_FLECHETTE_ALT_SPLASH
			&& mod != MOD_ROCKET
			&& mod != MOD_ROCKET_HOMING
			&& mod != MOD_CONC
			&& mod != MOD_CONC_ALT
			&& mod != MOD_THERMAL
			&& mod != MOD_DET_PACK_SPLASH
			&& mod != MOD_TRIP_MINE_SPLASH
			&& mod != MOD_VEH_EXPLOSION)
		{
#endif
			return;
		}
	}

	if (!targ->client || targ->client->NPC_class == CLASS_PROTOCOL || !g_standard_humanoid(targ))
	{
		return;
	}

	if (targ->client->ps.groundEntityNum == ENTITYNUM_NONE)
	{
		//already in air
		return;
	}

	if (!targ->s.number)
	{
		//player less likely to be knocked down
#ifdef SP_GAME
		if (!cg.renderingThirdPerson || cg.zoomMode)
		{
#else
		if (targ->client->ps.zoomMode)
		{
#endif
			//never if not in chase camera view (so more likely with saber out)
			return;
		}
		if (Q_irand(0, 1))
		{
			return;
		}
	}

	const float strength = VectorLength(targ->client->ps.velocity);

	if (targ->client->ps.velocity[2] > 100 && strength > Q_irand(50, 100))
	{
		//explosive concussion possibly do a knockdown?
		G_Knockdown(targ, attacker, new_dir, strength, qtrue);
	}
}

void G_ApplyKnockback(gentity_t* targ, vec3_t new_dir, float knockback)
{
#ifdef SP_GAME
	// ---------------------------------------------------------
	// Safety: targ must be valid
	// ---------------------------------------------------------
	if (targ == nullptr)
	{
		Com_Printf("G_ApplyKnockback: NULL targ\n");
		return;
	}

	vec3_t kvel = {};
	float mass = 200.0f;

	// ---------------------------------------------------------
	// Large NPCs never get thrown
	// ---------------------------------------------------------
	if (targ->client != nullptr &&
		(targ->client->NPC_class == CLASS_ATST ||
			targ->client->NPC_class == CLASS_RANCOR ||
			targ->client->NPC_class == CLASS_SAND_CREATURE ||
			targ->client->NPC_class == CLASS_WAMPA))
	{
#else
	vec3_t kvel = { 0 };
	float mass = 0.0f;

	// FIX: prevent NULL dereference warning C6011
	if (targ == NULL)
	{
		return;
	}

	if (targ->client &&
		(targ->client->NPC_class == CLASS_ATST ||
			targ->client->NPC_class == CLASS_RANCOR ||
			targ->client->NPC_class == CLASS_SAND_CREATURE ||
			targ->client->NPC_class == CLASS_WAMPA))
	{
#endif
		// too large to ever throw
		return;
	}

	// ---------------------------------------------------------
	// TEMP TEST: force upward bias
	// ---------------------------------------------------------
	if (new_dir[2] <= 0.0f)
	{
		new_dir[2] += (0.0f - new_dir[2]) * 1.2f;
	}

	knockback *= 2.0f;

	if (knockback > 120.0f)
	{
		knockback = 120.0f;
	}

	// ---------------------------------------------------------
	// Mass override
	// ---------------------------------------------------------
	if (targ->physicsBounce > 0.0f) // override the mass
	{
		mass = targ->physicsBounce;
	}

#ifdef SP_GAME
	// ---------------------------------------------------------
	// Compute knockback velocity
	// ---------------------------------------------------------
	if (g_gravity->value > 0.0f)
	{
		VectorScale(new_dir,
			(g_knockback->value * knockback / mass) * 0.8f,
			kvel);

		kvel[2] = new_dir[2] *
			((g_knockback->value * knockback) / (mass * 1.5f)) +
			20.0f;
	}
	else
	{
		VectorScale(new_dir,
			(g_knockback->value * knockback / mass),
			kvel);
	}

	// ---------------------------------------------------------
	// Apply velocity to client or physics object
	// ---------------------------------------------------------
	if (targ->client != nullptr)
	{
#else
	else
	{
		mass = 200.0f;
	}

	if (g_gravity.value > 0.0f)
	{
		VectorScale(new_dir, g_knockback.value * knockback / mass * 0.8f, kvel);
		// as SP (2026-12-21), it was mass * 1.5 the other way round and without the little hop
		kvel[2] = new_dir[2] * (g_knockback.value * knockback) / (mass * 1.5f) + 20.0f;
	}
	else
	{
		VectorScale(new_dir, g_knockback.value * knockback / mass, kvel);
	}

	if (targ->client)
	{
#endif
		VectorAdd(targ->client->ps.velocity,
			kvel,
			targ->client->ps.velocity);
	}
	else if (targ->s.pos.trType != TR_STATIONARY &&
		targ->s.pos.trType != TR_LINEAR_STOP &&
		targ->s.pos.trType != TR_NONLINEAR_STOP)
	{
		VectorAdd(targ->s.pos.trDelta,
			kvel,
			targ->s.pos.trDelta);

		VectorCopy(targ->SHR_currentOrigin, targ->s.pos.trBase);
		targ->s.pos.trTime = level.time;
	}

#ifdef SP_GAME
	// ---------------------------------------------------------
	// Knockback movement timer
	// ---------------------------------------------------------
	if (targ->client != nullptr &&
		targ->client->ps.pm_time == 0)
	{
#else
	// set the timer so that the other client can't cancel out the movement immediately
	if (targ->client && targ->client->ps.pm_time == 0)
	{
#endif
		int t = (int)(knockback * 2.0f);

		if (t < 50)
		{
			t = 50;
		}
		if (t > 200)
		{
			t = 200;
		}

		targ->client->ps.pm_time = t;
		targ->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
	}
}

/*
============
G_LocationDamage
============
*/
#ifdef SP_GAME
static int G_LocationDamage(const vec3_t point, const gentity_t* targ, int take)
{
#else
static int G_LocationDamage(vec3_t point, const gentity_t* targ, int take)
{
#endif
	vec3_t bullet_path = { 0 };
	vec3_t bullet_angle = { 0 };

	// First things first.  If we're not damaging them, why are we here?
	if (!take)
	{
		return 0;
	}

	// Point[2] is the REAL world Z. We want Z relative to the clients feet

	// Where the feet are at [real Z]
	const int client_feet_z = targ->SHR_currentOrigin[2] + targ->SHR_mins[2];
	// How tall the client is [Relative Z]
	const int client_height = targ->SHR_maxs[2] - targ->SHR_mins[2];
	// Where the bullet struck [Relative Z]
	const int bullet_height = point[2] - client_feet_z;
	// Get a vector aiming from the client to the bullet hit
	VectorSubtract(targ->SHR_currentOrigin, point, bullet_path);
	// Convert it into PITCH, ROLL, YAW
	vectoangles(bullet_path, bullet_angle);
	const int client_rotation = targ->client->ps.viewangles[YAW];
	const int bullet_rotation = bullet_angle[YAW];
	int impact_rotation = abs(client_rotation - bullet_rotation);
	impact_rotation += 45; // just to make it easier to work with
	impact_rotation = impact_rotation % 360; // Keep it in the 0-359 range

	if (impact_rotation < 90)
	{
		targ->client->lasthurt_location = LOCATION_BACK;
	}
	else if (impact_rotation < 180)
	{
		targ->client->lasthurt_location = LOCATION_RIGHT;
	}
	else if (impact_rotation < 270)
	{
		targ->client->lasthurt_location = LOCATION_FRONT;
	}
	else if (impact_rotation < 360)
	{
		targ->client->lasthurt_location = LOCATION_LEFT;
	}
	else
	{
		targ->client->lasthurt_location = LOCATION_NONE;
	}
	// The upper body never changes height, just distance from the feet
	if (bullet_height > client_height - 2)
	{
		targ->client->lasthurt_location |= LOCATION_HEAD;
	}
	else if (bullet_height > client_height - 8)
	{
		targ->client->lasthurt_location |= LOCATION_FACE;
	}
	else if (bullet_height > client_height - 10)
	{
		targ->client->lasthurt_location |= LOCATION_SHOULDER;
	}
	else if (bullet_height > client_height - 16)
	{
		targ->client->lasthurt_location |= LOCATION_CHEST;
	}
	else if (bullet_height > client_height - 26)
	{
		targ->client->lasthurt_location |= LOCATION_STOMACH;
	}
	else if (bullet_height > client_height - 29)
	{
		targ->client->lasthurt_location |= LOCATION_GROIN;
	}
	else if (bullet_height < 4)
	{
		targ->client->lasthurt_location |= LOCATION_FOOT;
	}
	else
	{
		// The leg is the only thing that changes size when you duck,
		// so we check for every other parts RELATIVE location, and
		// whats left over must be the leg.
		targ->client->lasthurt_location |= LOCATION_LEG;
	}

#ifndef SP_GAME
	if (G_IsMission())
	{
		return G_MissionHeightDamage(targ, take);
	}

#endif
	// Check the location ignoring the rotation info
	switch (targ->client->lasthurt_location & ~(LOCATION_BACK | LOCATION_LEFT | LOCATION_RIGHT | LOCATION_FRONT))
	{
	case LOCATION_HEAD:
		take *= 2.8;
		break;
	case LOCATION_FACE:
		if (targ->client->lasthurt_location & LOCATION_FRONT)
			take *= 5.0; // Faceshots REALLY suck
		else
			take *= 2.8;
		break;
	case LOCATION_SHOULDER:
		if (targ->client->lasthurt_location & (LOCATION_FRONT | LOCATION_BACK))
			take *= 2.4; // Throat or nape of neck
		else
			take *= 2.1; // Shoulders
		break;
	case LOCATION_CHEST:
		if (targ->client->lasthurt_location & (LOCATION_FRONT | LOCATION_BACK))
			take *= 3.3; // Belly or back
		else
			take *= 2.8; // Arms
		break;
	case LOCATION_STOMACH:
		take *= 3;
		break;
	case LOCATION_GROIN:
		if (targ->client->lasthurt_location & LOCATION_FRONT)
			take *= 3; // Groin shot
		break;
	case LOCATION_LEG:
		take *= 2;
		break;
	case LOCATION_FOOT:
		take *= 1.5;
		break;
	default:;
	}
	return take;
}

static int G_CheckForLedge(const gentity_t* self, vec3_t fall_check_dir, const float check_dist)
{
	//racc - this function checks to see if there is a ledge/cliff/empty in fallCheckDir @ checkDist away from the player.
	//This also checks to see if there's a clear path between the player and the point from which the fall check is made.
	//Returns the length of the drop.
	vec3_t start = { 0 }, end = { 0 };
#ifdef SP_GAME
	trace_t tr;
#else
	trace_t tr = { 0 };
#endif

	VectorMA(self->SHR_currentOrigin, check_dist, fall_check_dir, end);
	//Should have clip burshes masked out by now and have bbox resized to death size
	SHR_Trace(&tr, self->SHR_currentOrigin, self->SHR_mins, self->SHR_maxs, end, self->s.number, self->clipmask);
	if (tr.allsolid || tr.startsolid)
	{
		return 0;
	}
	VectorCopy(tr.endpos, start);
	VectorCopy(start, end);
	end[2] -= 256;

	SHR_Trace(&tr, start, self->SHR_mins, self->SHR_maxs, end, self->s.number, self->clipmask);
	if (tr.allsolid || tr.startsolid)
	{
		return 0;
	}
	if (tr.fraction >= 1.0)
	{
		return start[2] - tr.endpos[2];
	}
	return 0;
}

#ifdef SP_GAME
static void G_FriendlyFireReaction(const gentity_t* self, const gentity_t* other, const int dflags)
{
	if (!player->client->ps.viewEntity || other->s.number != player->client->ps.viewEntity)
	{
		//hit by a teammate
		if (other != self->enemy && self != other->enemy)
		{
			//we weren't already enemies
			if (self->enemy || other->enemy || other->s.number && other->s.number != player->client->ps.viewEntity)
			{
				//if one of us actually has an enemy already, it's okay, just an accident OR wasn't hit by player or someone controlled by player OR player hit ally and didn't get 25% chance of getting mad (FIXME:accumulate anger+base on diff?)
				return;
			}
			if (self->NPC && !other->s.number) //should be assumed, but...
			{
				//dammit, stop that!
				if (!(dflags & DAMAGE_RADIUS))
				{
					if (self->NPC->ffireDebounce < level.time)
					{
						self->NPC->ffireCount++;
						self->NPC->ffireDebounce = level.time + 500;
					}
				}
			}
		}
	}
}

float damageModifier[HL_MAX] =
{
	1.0f, //HL_NONE,
	0.25f, //HL_FOOT_RT,
	0.25f, //HL_FOOT_LT,
	0.75f, //HL_LEG_RT,
	0.75f, //HL_LEG_LT,
	1.0f, //HL_WAIST,
	1.0f, //HL_BACK_RT,
	1.0f, //HL_BACK_LT,
	1.0f, //HL_BACK,
	1.0f, //HL_CHEST_RT,
	1.0f, //HL_CHEST_LT,
	1.0f, //HL_CHEST,
	0.5f, //HL_ARM_RT,
	0.5f, //HL_ARM_LT,
	0.25f, //HL_HAND_RT,
	0.25f, //HL_HAND_LT,
	2.0f, //HL_HEAD,
	1.0f, //HL_GENERIC1,
	1.0f, //HL_GENERIC2,
	1.0f, //HL_GENERIC3,
	1.0f, //HL_GENERIC4,
	1.0f, //HL_GENERIC5,
	1.0f, //HL_GENERIC6,
};

void G_TrackWeaponUsage(const gentity_t* self, const gentity_t* inflictor, const int add, const int mod)
{
	if (!self || !self->client || self->s.number)
	{
		//player only
		return;
	}
	int weapon = WP_NONE;
	//FIXME: need to check the MOD to find out what weapon (if *any*) actually did the killing
	if (inflictor && !inflictor->client && mod != MOD_SABER && inflictor->lastEnemy && inflictor->lastEnemy != self)
	{
		//a missile that was reflected, ie: not owned by me originally
		if (inflictor->owner == self && self->s.weapon == WP_SABER)
		{
			//we reflected it
			weapon = WP_SABER;
		}
	}
	if (weapon == WP_NONE)
	{
		switch (mod)
		{
		case MOD_SABER:
			weapon = WP_SABER;
			break;
		case MOD_BRYAR:
		case MOD_BRYAR_ALT:
			weapon = WP_BLASTER_PISTOL;
			break;
		case MOD_PISTOL:
		case MOD_PISTOL_ALT:
			weapon = WP_BRYAR_PISTOL;
			break;
		case MOD_BLASTER:
		case MOD_BLASTER_ALT:
			weapon = WP_BLASTER;
			break;
		case MOD_DISRUPTOR:
		case MOD_SNIPER:
			weapon = WP_DISRUPTOR;
			break;
		case MOD_BOWCASTER:
		case MOD_BOWCASTER_ALT:
			weapon = WP_BOWCASTER;
			break;
		case MOD_REPEATER:
		case MOD_REPEATER_ALT:
			weapon = WP_REPEATER;
			break;
		case MOD_Z6_ROTARY_CANNON:
			weapon = WP_Z6_ROTARY_CANNON;
			break;
		case MOD_DEMP2:
		case MOD_DEMP2_ALT:
			weapon = WP_DEMP2;
			break;
		case MOD_FLECHETTE:
		case MOD_FLECHETTE_ALT:
			weapon = WP_FLECHETTE;
			break;
		case MOD_ROCKET:
		case MOD_ROCKET_ALT:
			weapon = WP_ROCKET_LAUNCHER;
			break;
		case MOD_CONC:
		case MOD_CONC_ALT:
			weapon = WP_CONCUSSION;
			break;
		case MOD_THERMAL:
		case MOD_THERMAL_ALT:
			weapon = WP_THERMAL;
			break;
		case MOD_DETPACK:
			weapon = WP_DET_PACK;
			break;
		case MOD_LASERTRIP:
		case MOD_LASERTRIP_ALT:
			weapon = WP_TRIP_MINE;
			break;
		case MOD_MELEE:
			if (self->s.weapon == WP_STUN_BATON)
			{
				weapon = WP_STUN_BATON;
			}
			else if (self->s.weapon == WP_MELEE)
			{
				weapon = WP_MELEE;
			}
			break;
		default:;
		}
	}
	if (weapon != WP_NONE && weapon < MISSION_STATS_WEAPONS)
	{
		self->client->sess.missionStats.weaponUsed[weapon] += add;
	}
}

static qboolean G_NonLocationSpecificDamage(const int means_of_death)
{
	if (means_of_death == MOD_EXPLOSIVE
		|| means_of_death == MOD_REPEATER_ALT
		|| means_of_death == MOD_FLECHETTE_ALT
		|| means_of_death == MOD_ROCKET
		|| means_of_death == MOD_ROCKET_ALT
		|| means_of_death == MOD_CONC
		|| means_of_death == MOD_THERMAL
		|| means_of_death == MOD_THERMAL_ALT
		|| means_of_death == MOD_DETPACK
		|| means_of_death == MOD_LASERTRIP
		|| means_of_death == MOD_LASERTRIP_ALT
		|| means_of_death == MOD_MELEE
		|| means_of_death == MOD_FORCE_GRIP
		|| means_of_death == MOD_KNOCKOUT
		|| means_of_death == MOD_CRUSH
		|| means_of_death == MOD_EXPLOSIVE_SPLASH
		|| means_of_death == MOD_DESTRUCTION)
	{
		return qtrue;
	}
	return qfalse;
}

static qboolean G_ImmuneToGas(const gentity_t* ent)
{
	if (!ent || !ent->client)
	{
		//only effects living clients
		return qtrue;
	}
	if (ent->s.weapon == WP_NOGHRI_STICK //assumes user is immune
		|| ent->client->NPC_class == CLASS_ATST
		|| ent->client->NPC_class == CLASS_GONK
		|| ent->client->NPC_class == CLASS_SAND_CREATURE
		|| ent->client->NPC_class == CLASS_INTERROGATOR
		|| ent->client->NPC_class == CLASS_MARK1
		|| ent->client->NPC_class == CLASS_MARK2
		|| ent->client->NPC_class == CLASS_GALAKMECH
		|| ent->client->NPC_class == CLASS_MOUSE
		|| ent->client->NPC_class == CLASS_PROBE // droid
		|| ent->client->NPC_class == CLASS_PROTOCOL // droid
		|| ent->client->NPC_class == CLASS_R2D2 // droid
		|| ent->client->NPC_class == CLASS_R5D2 // droid
		|| ent->client->NPC_class == CLASS_REMOTE
		|| ent->client->NPC_class == CLASS_SEEKER // droid
		|| ent->client->NPC_class == CLASS_SENTRY
		|| ent->client->NPC_class == CLASS_SWAMPTROOPER
		|| ent->client->NPC_class == CLASS_TUSKEN
		|| ent->client->NPC_class == CLASS_CLONETROOPER
		|| ent->client->NPC_class == CLASS_BOBAFETT
		|| ent->client->NPC_class == CLASS_ROCKETTROOPER
		|| ent->client->NPC_class == CLASS_SABER_DROID
		|| ent->client->NPC_class == CLASS_ASSASSIN_DROID
		|| ent->client->NPC_class == CLASS_DROIDEKA
		|| ent->client->NPC_class == CLASS_HAZARD_TROOPER
		|| ent->client->NPC_class == CLASS_SBD
		|| ent->client->NPC_class == CLASS_VEHICLE
		|| ent->client->NPC_class == CLASS_MANDO)
	{
		return qtrue;
	}
	return qfalse;
}

static qboolean G_IsJediClass(const gclient_t* client)
{
	if (!client)
	{
		return qfalse;
	}
	switch (client->NPC_class)
	{
	case CLASS_ALORA:
	case CLASS_DESANN:
	case CLASS_VADER:
	case CLASS_SITHLORD:
	case CLASS_JEDI:
	case CLASS_KYLE:
	case CLASS_LUKE:
	case CLASS_REBORN:
	case CLASS_SHADOWTROOPER:
	case CLASS_TAVION:
	case CLASS_YODA:
		return qtrue;
	default:
		return qfalse;
	}
}

qboolean NPC_IsNotDismemberable(const gentity_t* self)
{
	switch (self->client->NPC_class)
	{
	case CLASS_ATST:
	case CLASS_HOWLER:
	case CLASS_RANCOR:
	case CLASS_SAND_CREATURE:
	case CLASS_WAMPA:
	case CLASS_INTERROGATOR:
	case CLASS_MARK1:
	case CLASS_MARK2:
	case CLASS_GALAKMECH:
	case CLASS_MINEMONSTER:
	case CLASS_MOUSE:
	case CLASS_PROBE:
		//case CLASS_PROTOCOL:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_REMOTE:
	case CLASS_SEEKER:
	case CLASS_SENTRY:
	case CLASS_ROCKETTROOPER:
	case CLASS_ASSASSIN_DROID:
	case CLASS_HAZARD_TROOPER:
	case CLASS_VEHICLE:
	case CLASS_DROIDEKA:
	case CLASS_SBD:
		//case CLASS_BATTLEDROID:
		return qtrue;
	default:
		break;
	}

	return qfalse;
}

/*
============
T_Damage

targ		entity that is being damaged
inflictor	entity that is causing the damage
attacker	entity that caused the inflictor to damage targ
	example: targ=monster, inflictor=rocket, attacker=player

dir			direction of the attack for knockback
point		point at which the damage is being inflicted, used for headshots
damage		amount of damage being inflicted
knockback	force to be applied against targ as a result of the damage

inflictor, attacker, dir, and point can be NULL for environmental effects

dflags		these flags are used to control how T_Damage works
	DAMAGE_RADIUS			damage was indirect (from a nearby explosion)
	DAMAGE_NO_ARMOR			armor does not protect from this damage
	DAMAGE_NO_KNOCKBACK		do not affect velocity, just view angles
	DAMAGE_NO_PROTECTION	kills godmode, armor, everything
	DAMAGE_NO_HIT_LOC		Damage not based on hit location
============
*/
extern void G_SetOnFire(gentity_t* self, gentity_t* attacker); // wp_saber.cpp (burning)
extern void G_WeaponVariantHitFreeze(gentity_t* targ, const gentity_t* inflictor); // wp_thermal.cpp (carbonite, 2026-11-16)
extern int G_PersonalShieldAbsorb(gentity_t* targ, const gentity_t* inflictor, int mod, int take, int dflags, const vec3_t dir); // g_weapon.cpp (2026-11-16)

// Impact-driven deaths (Jace 2026-11-04): the killing blow throws the body along the hit, as hard as the weapon hits.
// Explosions throw it high and far, heavy shots and kicks knock it back; plain blaster bolts and the saber don't
// (their death anims play: saber kills never throw, Jace). Strong enough to start the ragdoll in the air. g_deathImpulse scales it
// (1 = default, 0 = off). Big creatures, vehicles and droids keep their death anims.
extern int g_deathImpulseRagTime[MAX_GENTITIES]; // g_main.cpp (Jace 2026-11-04)
#else
static void G_ApplyVehicleOtherKiller(const gentity_t* targ, const gentity_t* inflictor, const gentity_t* attacker,
	const int mod,
	const qboolean vehicle_dying)
{
	if (targ && targ->client && attacker)
	{
		if (targ->client->ps.otherKillerDebounceTime > level.time)
		{
			//wait a minute, I already have a last damager
			if (targ->health < 0
				|| targ->m_pVehicle && targ->m_pVehicle->m_iRemovedSurfaces)
			{
				//already dying?  don't let credit transfer to anyone else
				return;
			}
			//otherwise, still alive, so, fine, use this damager...
		}

		targ->client->ps.otherKiller = attacker->s.number;
		targ->client->ps.otherKillerTime = level.time + 25000;
		targ->client->ps.otherKillerDebounceTime = level.time + 25000;
		targ->client->otherKillerMOD = mod;
		if (inflictor && !Q_stricmp("vehicle_proj", inflictor->classname))
		{
			targ->client->otherKillerVehWeapon = inflictor->s.otherentityNum2 + 1;
			targ->client->otherKillerWeaponType = inflictor->s.weapon;
		}
		else
		{
			targ->client->otherKillerVehWeapon = 0;
			targ->client->otherKillerWeaponType = WP_NONE;
		}
		if (vehicle_dying)
		{
			//propogate otherkiller down to pilot and passengers so that proper credit is given if they suicide or eject...
			if (targ->m_pVehicle)
			{
				if (targ->m_pVehicle->m_pPilot)
				{
					const gentity_t* pilot = &g_entities[targ->m_pVehicle->m_pPilot->s.number];
					if (pilot->client)
					{
						pilot->client->ps.otherKiller = targ->client->ps.otherKiller;
						pilot->client->ps.otherKillerTime = targ->client->ps.otherKillerTime;
						pilot->client->ps.otherKillerDebounceTime = targ->client->ps.otherKillerDebounceTime;
						pilot->client->otherKillerMOD = targ->client->otherKillerMOD;
						pilot->client->otherKillerVehWeapon = targ->client->otherKillerVehWeapon;
						pilot->client->otherKillerWeaponType = targ->client->otherKillerWeaponType;
					}
				}
				for (int passNum = 0; passNum < targ->m_pVehicle->m_iNumPassengers; passNum++)
				{
					const gentity_t* pass = &g_entities[targ->m_pVehicle->m_ppPassengers[passNum]->s.number];
					if (pass->client)
					{
						pass->client->ps.otherKiller = targ->client->ps.otherKiller;
						pass->client->ps.otherKillerTime = targ->client->ps.otherKillerTime;
						pass->client->ps.otherKillerDebounceTime = targ->client->ps.otherKillerDebounceTime;
						pass->client->otherKillerMOD = targ->client->otherKillerMOD;
						pass->client->otherKillerVehWeapon = targ->client->otherKillerVehWeapon;
						pass->client->otherKillerWeaponType = targ->client->otherKillerWeaponType;
					}
				}
			}
		}
	}
}

/*
============
G_Damage

targ		entity that is being damaged
inflictor	entity that is causing the damage
attacker	entity that caused the inflictor to damage targ
	example: targ=monster, inflictor=rocket, attacker=player

dir			direction of the attack for knockback
point		point at which the damage is being inflicted, used for headshots
damage		amount of damage being inflicted
knockback	force to be applied against targ as a result of the damage

inflictor, attacker, dir, and point can be NULL for environmental effects

dflags		these flags are used to control how G_Damage works
	DAMAGE_RADIUS			damage was indirect (from a nearby explosion)
	DAMAGE_NO_ARMOR			armor does not protect from this damage
	DAMAGE_NO_KNOCKBACK		do not affect velocity, just view angles
	DAMAGE_NO_PROTECTION	kills godmode, armor, everything
	DAMAGE_HALF_ABSORB		half shields, half health
	DAMAGE_HALF_ARMOR_REDUCTION		Any damage that shields incur is halved
============
*/
extern qboolean gSiegeRoundBegun;

int gPainMOD = 0;
int gPainHitLoc = -1;
vec3_t gPainPoint;

extern void AnimateStun(gentity_t* self, gentity_t* inflictor, vec3_t impact);

extern void G_SetOnFire(gentity_t* self, gentity_t* attacker); // w_saber.c (burning)
extern void G_WeaponVariantHitFreeze(gentity_t* targ, const gentity_t* inflictor); // g_weapon.c (carbonite, 2026-11-16)
extern int G_PersonalShieldAbsorb(gentity_t* targ, const gentity_t* inflictor, int mod, int take, int dflags, const vec3_t dir); // g_weapon.c (2026-11-16)

// as SP's G_ImmuneToGas: whoever holds the noghri stick (its own gas), droids, machines and the armoured or masked
static qboolean G_ImmuneToGas(const gentity_t* ent)
{
	if (!ent->client)
	{
		return qtrue; // only affects living clients
	}
	if (ent->client->ps.weapon == WP_NOGHRI_STICK)
	{
		return qtrue;
	}
	switch (ent->client->NPC_class)
	{
	case CLASS_ATST:
	case CLASS_GONK:
	case CLASS_SAND_CREATURE:
	case CLASS_INTERROGATOR:
	case CLASS_MARK1:
	case CLASS_MARK2:
	case CLASS_GALAKMECH:
	case CLASS_MOUSE:
	case CLASS_PROBE:
	case CLASS_PROTOCOL:
	case CLASS_R2D2:
	case CLASS_R5D2:
	case CLASS_REMOTE:
	case CLASS_SEEKER:
	case CLASS_SENTRY:
	case CLASS_SWAMPTROOPER:
	case CLASS_TUSKEN:
	case CLASS_CLONETROOPER:
	case CLASS_BOBAFETT:
	case CLASS_ROCKETTROOPER:
	case CLASS_SABER_DROID:
	case CLASS_ASSASSIN_DROID:
	case CLASS_DROIDEKA:
	case CLASS_HAZARD_TROOPER:
	case CLASS_SBD:
	case CLASS_VEHICLE:
	case CLASS_MANDO:
		return qtrue;
	default:
		break;
	}
	if (ent->s.number < MAX_CLIENTS)
	{
		// players and bots: the same, by their class
		switch (ent->client->pers.botclass)
		{
		case BCLASS_GONK:
		case BCLASS_MOUSE:
		case BCLASS_PROTOCOL:
		case BCLASS_R2D2:
		case BCLASS_R5D2:
		case BCLASS_GALAKMECH:
		case BCLASS_SWAMPTROOPER:
		case BCLASS_TUSKEN_RAIDER:
		case BCLASS_TUSKEN_SNIPER:
		case BCLASS_CLONETROOPER:
		case BCLASS_BOBAFETT:
		case BCLASS_MANDOLORIAN:
		case BCLASS_MANDOLORIAN1:
		case BCLASS_MANDOLORIAN2:
		case BCLASS_ROCKETTROOPER:
		case BCLASS_SABER_DROID:
		case BCLASS_ASSASSIN_DROID:
		case BCLASS_DROIDEKA:
		case BCLASS_HAZARDTROOPER:
		case BCLASS_SBD:
			return qtrue;
		default:
			break;
		}
	}
	return qfalse;
}
#endif

// Impact-driven deaths (Jace 2026-11-04): the killing blow throws the body along the hit, as hard as the weapon hits.
// Explosions throw it high and far, heavy shots and kicks knock it back; plain blaster bolts and the saber don't
// (their death anims play: saber kills never throw, Jace). Strong enough to start the ragdoll in the air. g_deathImpulse scales it
// (1 = default, 0 = off). Big creatures, vehicles and droids keep their death anims.
static void G_DeathImpulse(gentity_t* targ, const gentity_t* inflictor, const vec3_t dir, const int damage,
	const int dflags, const int mod)
{
#ifdef SP_GAME
	static cvar_t* g_deathImpulse = nullptr;
#endif
	float speed = 0.0f, lift = 0.0f;
	vec3_t d = { 0 }, push = { 0 };

#ifdef SP_GAME
	if (!g_deathImpulse)
	{
		g_deathImpulse = gi.cvar("g_deathImpulse", "1", CVAR_ARCHIVE);
	}
	if (!targ || !targ->client || g_deathImpulse->value <= 0.0f || G_IsRidingVehicle(targ)
		|| G_RagDollDisallowedClass(targ->client->NPC_class))
	{
#else
	if (!targ || !targ->client || g_deathImpulse.value <= 0.0f || targ->client->ps.m_iVehicleNum)
	{
#endif
		return;
	}
	switch (targ->client->NPC_class)
	{
#ifdef SP_GAME
	case CLASS_VEHICLE: case CLASS_RANCOR: case CLASS_WAMPA: case CLASS_SAND_CREATURE: case CLASS_REMOTE:
	case CLASS_GALAKMECH:
		return;
	default:
		break;
	}
	switch (mod)
	{
	case MOD_ROCKET: case MOD_ROCKET_ALT: case MOD_THERMAL: case MOD_THERMAL_ALT: case MOD_DETPACK:
	case MOD_LASERTRIP: case MOD_LASERTRIP_ALT: case MOD_CONC: case MOD_REPEATER_ALT: case MOD_FLECHETTE_ALT:
	case MOD_EXPLOSIVE: case MOD_EXPLOSIVE_SPLASH: case MOD_ENERGY_SPLASH:
#else
	case CLASS_VEHICLE: case CLASS_ATST: case CLASS_RANCOR: case CLASS_WAMPA: case CLASS_SAND_CREATURE:
	case CLASS_GONK: case CLASS_MOUSE: case CLASS_PROBE: case CLASS_PROTOCOL: case CLASS_R2D2: case CLASS_R5D2:
	case CLASS_SEEKER: case CLASS_SENTRY: case CLASS_INTERROGATOR: case CLASS_MARK1: case CLASS_MARK2:
	case CLASS_REMOTE: case CLASS_GALAKMECH:
		return;
	default:
		break;
	}
	switch (mod)
	{
	case MOD_ROCKET: case MOD_ROCKET_SPLASH: case MOD_ROCKET_HOMING: case MOD_ROCKET_HOMING_SPLASH:
	case MOD_THERMAL: case MOD_THERMAL_SPLASH: case MOD_TRIP_MINE_SPLASH: case MOD_TIMED_MINE_SPLASH:
	case MOD_DET_PACK_SPLASH: case MOD_CONC: case MOD_REPEATER_ALT: case MOD_REPEATER_ALT_SPLASH:
	case MOD_FLECHETTE_ALT_SPLASH: case MOD_VEH_EXPLOSION:
#endif
		speed = 240.0f + 1.5f * damage; // explosions (softer, Jace 2026-11-04)
		if (speed > 380.0f) speed = 380.0f;
		lift = 170.0f;
		break;
#ifdef SP_GAME
	case MOD_SNIPER: case MOD_CONC_ALT: case MOD_BOWCASTER: case MOD_BOWCASTER_ALT: case MOD_FLECHETTE:
#else
	case MOD_DISRUPTOR_SNIPER: case MOD_CONC_ALT: case MOD_BOWCASTER: case MOD_FLECHETTE:
#endif
		speed = 260.0f; // heavy shots
		lift = 100.0f;
		break;
	case MOD_MELEE:
		if (damage >= 15) { speed = 240.0f; lift = 90.0f; } // kicks, not punches
		break;
	default:
		break;
	}
	if (dflags & DAMAGE_EXTRA_KNOCKBACK && speed < 280.0f)
	{
		speed = 280.0f;
		lift = lift < 110.0f ? 110.0f : lift;
	}
	if (speed <= 0.0f)
	{
		return;
	}
	if (dir && VectorLengthSquared(dir) > 0.0f)
	{
		VectorCopy(dir, d);
	}
	else if (inflictor && inflictor != targ)
	{
		VectorSubtract(targ->SHR_currentOrigin, inflictor->SHR_currentOrigin, d);
	}
	else
	{
		return;
	}
	d[2] = 0.0f;
	if (VectorNormalize(d) <= 0.0f)
	{
		VectorClear(d); // straight below / above: lift only
	}
#ifdef SP_GAME
	VectorScale(d, speed * g_deathImpulse->value, push);
	push[2] = lift * g_deathImpulse->value;
#else
	VectorScale(d, speed * g_deathImpulse.value, push);
	push[2] = lift * g_deathImpulse.value;
	if (targ->corpsePushUntil <= level.time)
	{
		targ->corpsePushUntil = level.time + CORPSE_PUSH_TIME;
	}
	if (!G_CorpsePushable(targ))
	{
		return;
	}
#endif
	// Jace 2026-11-04: the throw replaces the knockback G_Damage already gave the body (it was added on top of it)
	targ->client->ps.velocity[0] = push[0];
	targ->client->ps.velocity[1] = push[1];
	if (targ->client->ps.velocity[2] < push[2])
	{
		targ->client->ps.velocity[2] = push[2];
	}
	targ->client->ps.groundEntityNum = ENTITYNUM_NONE;
#ifdef SP_GAME
	g_deathImpulseRagTime[targ->s.number] = level.time + 500; // G_RagDoll starts the ragdoll (it is slower than 400 now)
}

qboolean G_NPCDownInstead(gentity_t* targ, int mod); // (below, 2026-12-17)
void G_Damage(gentity_t* targ, gentity_t* inflictor, gentity_t* attacker, const vec3_t dir, const vec3_t point, int damage, int dflags, int mod, int hit_loc)
{
	gclient_t* client = nullptr;
	int take = 0;
	int asave = 0;
	int knockback = 0;
	vec3_t new_dir = {};
	qboolean already_dead = qfalse;
	float shield_absorbed = 0;

	if (!targ)
	{
		return; // targ is used unchecked below (targ->takedamage)
	}

	if (targ->client && (targ->client->ps.repulseChargeStart || targ->client->ps.forcePowersActive & (1 << FP_DARK_STASIS | 1 << FP_PROJECTION)) && mod != MOD_TRIGGER_HURT && mod != MOD_SUICIDE
		&& mod != MOD_CRUSH)
	{
		return; // charging Force Repulse (2026-10-12), Dark Stasis (2026-10-27) or Force Projection (2026-11-09) active: invincible, no knockback, DH
	}

	if (mod == MOD_SABER && targ && targ->client && targ->client->ps.stats[STAT_SABER_BREAK_SAFE] > level.time)
	{
		// just had the saber staff break (stagger / knockdown): half saber damage
		damage = (damage + 1) / 2;
	}

	// weapon variants (2026-10-31): an SJE gun does its own share of its base weapon's damage
	damage = G_WeaponVariantDamage(inflictor, attacker, damage, mod);

	if (!targ->takedamage)
	{
		if (targ->client //client
			&& targ->client->NPC_class == CLASS_SAND_CREATURE //sand creature
			&& targ->activator //something in our mouth
			&& targ->activator == inflictor) //inflictor of damage is the thing in our mouth
		{
			//being damaged by the thing in our mouth, allow the damage
		}
		else
		{
			return;
		}
	}

	if ((mod == MOD_BRYAR_ALT || mod == MOD_SEEKER || mod == MOD_DEMP2) && targ && targ->inuse && targ->client)
	{
		//it acts like a stun hit
		int stun_damage = static_cast<float>(inflictor->s.generic1) / BRYAR_MAX_CHARGE * 7;

		WP_ForcePowerDrain(targ, FP_ABSORB, 20);

		targ->client->ps.saberFatigueChainCount += stun_damage;

		// I guess always do 10 points of damage...feel free to tweak as needed
		if (damage < 5)
		{
			//ignore piddly little damage
			damage = 0;
		}
		else if (damage >= 25)
		{
			damage = 25;
		}

		if (targ->client->ps.saberFatigueChainCount >= MISHAPLEVEL_HEAVY || targ->client->ps.forcePower < 50)
		{
			//knockdown
			G_Knockdown(targ, attacker, dir, 50, qtrue);
		}
		else if (targ->client->ps.saberFatigueChainCount >= MISHAPLEVEL_LIGHT && !PM_InKnockDown(&targ->client->ps))
		{
			//stumble
			AnimateStun(targ, attacker);
		}
		else
		{
			if (!PM_InKnockDown(&targ->client->ps))
			{
				NPC_SetAnim(targ, SETANIM_TORSO, BOTH_SONICPAIN_HOLD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				targ->client->ps.torsoAnimTimer += 100;
				targ->client->ps.weaponTime = targ->client->ps.torsoAnimTimer;
			}
		}

		if (targ->client->ps.powerups[PW_SHOCKED] < level.time + 100)
		{
			// ... do the effect for a split second for some more feedback
			targ->s.powerups |= 1 << PW_SHOCKED;
			targ->client->ps.powerups[PW_SHOCKED] = level.time + 3000;
		}

		if (targ->client->ps.powerups[PW_SHOCKED] > level.time + 100)
		{
			targ->client->stunDamage = 9;
			targ->client->stunTime = level.time + 1000;

			gentity_t* tent = G_TempEntity(targ->currentOrigin, EV_STUNNED);
			tent->owner = targ;
		}
		// (Jace 2026-11-04) the stun hit still does its damage (the 5 - 25 above): it returned here, so the DEMP2 (and
		// every DEMP2-based SJE gun: the ion / pulse guns), the charged pistol and the seeker did no damage at all
		if (damage <= 0)
		{
			return;
		}
	}

	if (targ->health <= 0 && !targ->client)
	{
		// allow corpses to be disintegrated
		if (mod != MOD_SNIPER || targ->flags & FL_DISINTEGRATED)
			return;
	}

	// if we are the player and we are locked to an emplaced gun, we have to reroute damage to the gun....sigh.
	if (targ->s.eFlags & EF_LOCKED_TO_WEAPON
		&& targ->s.number == 0
		&& targ->owner
		&& !targ->owner->bounceCount //not an EWeb
		&& !(targ->owner->flags & FL_GODMODE))
	{
		// swapping the gun into our place to absorb our damage
		targ = targ->owner;
	}

	if (targ->flags & FL_DINDJARIN
		&& mod != MOD_SABER
		&& mod != MOD_REPEATER_ALT
		&& mod != MOD_FLECHETTE_ALT
		&& mod != MOD_ROCKET
		&& mod != MOD_ROCKET_ALT
		&& mod != WP_NOGHRI_STICK
		&& mod != MOD_CONC_ALT
		&& mod != MOD_THERMAL
		&& mod != MOD_THERMAL_ALT
		&& mod != MOD_DEMP2
		&& mod != MOD_DEMP2_ALT
		&& mod != MOD_EXPLOSIVE
		&& mod != MOD_DETPACK
		&& mod != MOD_LASERTRIP
		&& mod != MOD_LASERTRIP_ALT
		&& mod != MOD_FORCE_GRIP
		&& mod != MOD_FORCE_LIGHTNING
		&& mod != MOD_FORCE_DRAIN
		&& mod != MOD_SEEKER
		&& mod != MOD_CONC)
	{
		if (damage < 10)
		{//ignore piddly little damage
			damage = 5;
		}
		else if (damage >= 10)
		{
			const int choice = Q_irand(0, 3);

			switch (choice)
			{
			case 0:
				damage = ceil(static_cast<float>(damage) * 0.25f);
				break;
			case 1:
			default:
				damage = ceil(static_cast<float>(damage) * 0.50f);
				break;
			case 2:
				damage = ceil(static_cast<float>(damage) * 0.75f);
				break;
			case 3:
				damage = ceil(static_cast<float>(damage) * 0.95f);
				break;
			}
		}
	}

	if (targ->flags & FL_SHIELDED && mod != MOD_SABER && !targ->client)
	{
		//magnetically protected, this thing can only be damaged by lightsabers
		return;
	}

	if (targ->flags & FL_DMG_BY_SABER_ONLY && mod != MOD_SABER)
	{
		//can only be damaged by lightsabers (but no shield... yeah, it's redundant, but whattayagonnado?)
		return;
	}

	if (targ->flags & FL_DMG_BY_HEAVY_WEAP_ONLY && !(dflags & DAMAGE_HEAVY_WEAP_CLASS))
	{
		// can only be damaged by an heavy type weapon...but impacting missile was in the heavy weap class...so we just aren't taking damage from this missile
		return;
	}

	if (targ->svFlags & SVF_BBRUSH
		|| !targ->client && Q_stricmp("misc_model_breakable", targ->classname) == 0)
		//FIXME: flag misc_model_breakables?
	{
		//breakable brush or misc_model_breakable
		if (targ->NPC_targetname)
		{
			//only a certain attacker can destroy this
			if (!attacker
				|| !attacker->targetname
				|| Q_stricmp(targ->NPC_targetname, attacker->targetname) != 0)
			{
				//and it's not this one, do nothing
				return;
			}
		}
	}

	if (targ->client && targ->client->NPC_class == CLASS_ATST)
	{
		// extra checks can be done here
		if (mod == MOD_SNIPER
			|| mod == MOD_DISRUPTOR
			|| mod == MOD_CONC_ALT)
		{
			// disruptor does not hurt an atst
			return;
		}
	}
	if (targ->client
		&& targ->client->NPC_class == CLASS_RANCOR
		&& (!attacker || !attacker->client || attacker->client->NPC_class != CLASS_RANCOR))
	{
		// I guess always do 10 points of damage...feel free to tweak as needed
		if (damage < 10)
		{
			//ignore piddly little damage
			damage = 0;
		}
		else if (damage >= 10)
		{
			damage = 10;
		}
	}
	else if (mod == MOD_SABER)
	{
		//sabers do less damage to mark1's and atst's, and to hazard troopers and assassin droids
		if (targ->client)
		{
			if (targ->client->NPC_class == CLASS_ATST
				|| targ->client->NPC_class == CLASS_MARK1)
			{
				// I guess always do 5 points of damage...feel free to tweak as needed
				if (damage > 5)
				{
					damage = 5;
				}
			}
		}
	}

	if (targ && targ->client && targ->client->NPC_class == CLASS_VADER) // Vader takes half fire damage
	{
		if (mod == MOD_LAVA)
		{
			damage = ceil(damage * 0.50f);
		}
	}

	if (!inflictor)
	{
		inflictor = &g_entities[ENTITYNUM_WORLD];
	}
	if (!attacker)
	{
		attacker = &g_entities[ENTITYNUM_WORLD];
	}

	client = targ->client;

	if (client)
	{
		if (client->noclip && !targ->s.number)
		{
			return;
		}
	}

	if (mod == MOD_GAS)
	{
		//certain NPCs are immune
		if (G_ImmuneToGas(targ))
		{
			//immune
			return;
		}
		dflags |= DAMAGE_NO_ARMOR;
	}
	if (dflags & DAMAGE_NO_DAMAGE)
	{
		damage = 0;
	}

	if (dir == nullptr)
	{
		dflags |= DAMAGE_NO_KNOCKBACK;
	}
	else
	{
		VectorNormalize2(dir, new_dir);
	}

	if (targ->s.number != 0)
	{
		//not the player
		if (targ->flags & FL_GODMODE || targ->flags & FL_UNDYING)
		{
			//have god or undying on, so ignore no protection flag
			dflags &= ~DAMAGE_NO_PROTECTION;
		}
	}

	if (client && PM_InOnGroundAnim(&client->ps))
	{
		dflags |= DAMAGE_NO_KNOCKBACK;
	}
	if (!attacker->s.number && targ->client && attacker->client && targ->client->playerTeam == attacker->client->
		playerTeam)
	{
		//player doesn't do knockback against allies unless he kills them
		dflags |= DAMAGE_DEATH_KNOCKBACK;
	}

	if (targ->client && (mod == MOD_DEMP2 || mod == MOD_DEMP2_ALT))
	{
		TIMER_Set(targ, "DEMP2_StunTime", Q_irand(1000, 2000));
	}

	if (client &&
		(mod == MOD_DEMP2 || mod == MOD_DEMP2_ALT) &&
		(client->NPC_class == CLASS_SABER_DROID ||
			client->NPC_class == CLASS_ASSASSIN_DROID ||
			client->NPC_class == CLASS_DROIDEKA ||
			client->NPC_class == CLASS_SBD ||
			client->NPC_class == CLASS_GONK ||
			client->NPC_class == CLASS_MOUSE ||
			client->NPC_class == CLASS_PROBE ||
			client->NPC_class == CLASS_PROTOCOL ||
			client->NPC_class == CLASS_R2D2 ||
			client->NPC_class == CLASS_R5D2 ||
			client->NPC_class == CLASS_SEEKER ||
			client->NPC_class == CLASS_INTERROGATOR))
	{
		damage *= 7;
	}

	if (client && client->NPC_class == CLASS_HAZARD_TROOPER)
	{
		if (mod == MOD_SABER
			&& damage > 0
			&& !(dflags & DAMAGE_NO_PROTECTION))
		{
			damage /= 10;
		}
	}

	if (client
		&& client->NPC_class == CLASS_GALAKMECH
		&& !(dflags & DAMAGE_NO_PROTECTION))
	{
		//hit Galak
		if (client->ps.stats[STAT_ARMOR] > 0)
		{
			//shields are up
			dflags &= ~DAMAGE_NO_ARMOR; //always affect armor
			if (mod == MOD_ELECTROCUTE
				|| mod == MOD_DEMP2
				|| mod == MOD_DEMP2_ALT)
			{
				//shield protects us from this
				damage = 0;
			}
		}
		else
		{
			//shields down
			if (mod == MOD_MELEE
				|| mod == MOD_CRUSH && attacker && attacker->client)
			{
				//Galak takes no impact damage
				return;
			}
			if (dflags & DAMAGE_RADIUS
				|| mod == MOD_REPEATER_ALT
				|| mod == MOD_FLECHETTE_ALT
				|| mod == MOD_ROCKET
				|| mod == MOD_ROCKET_ALT
				|| mod == MOD_CONC
				|| mod == MOD_THERMAL
				|| mod == MOD_THERMAL_ALT
				|| mod == MOD_DETPACK
				|| mod == MOD_LASERTRIP
				|| mod == MOD_LASERTRIP_ALT
				|| mod == MOD_EXPLOSIVE_SPLASH
				|| mod == MOD_ENERGY_SPLASH
				|| mod == MOD_SABER
				|| mod == MOD_DESTRUCTION)
			{
				//galak without shields takes quarter damage from explosives and lightsaber
				damage = ceil(static_cast<float>(damage) / 4.0f);
			}
		}
	}

	if (mod == MOD_DEMP2 || mod == MOD_DEMP2_ALT)
	{
		if (client)
		{
			if (client->NPC_class == CLASS_BOBAFETT || client->NPC_class == CLASS_MANDO)
			{
				// DEMP2 also disables npc jetpack
				Boba_FlyStop(targ);
			}
			if (client->jetPackOn)
			{
				//disable jetpack temporarily
				Jetpack_Off(targ);
				client->jetPackToggleTime = level.time + Q_irand(3000, 10000);
			}
			if (client->NPC_class == CLASS_PROTOCOL || client->NPC_class == CLASS_SEEKER ||
				client->NPC_class == CLASS_R2D2 || client->NPC_class == CLASS_R5D2 ||
				client->NPC_class == CLASS_MOUSE || client->NPC_class == CLASS_GONK)
			{
				// DEMP2 does more damage to these guys.
				damage *= 2;
			}
			else if (client->NPC_class == CLASS_PROBE
				|| client->NPC_class == CLASS_INTERROGATOR
				|| client->NPC_class == CLASS_MARK1
				|| client->NPC_class == CLASS_MARK2
				|| client->NPC_class == CLASS_SENTRY
				|| client->NPC_class == CLASS_ATST
				|| client->NPC_class == CLASS_SBD
				|| client->NPC_class == CLASS_BATTLEDROID
				|| client->NPC_class == CLASS_DROIDEKA)
			{
				// DEMP2 does way more damage to these guys.
				damage *= 5;
			}
		}
		else if (targ->s.weapon == WP_TURRET)
		{
			damage *= 6; // more damage to turret things
		}
	}

	if (targ->s.number >= MAX_CLIENTS && mod == MOD_DESTRUCTION) //Destruction should do less damage to enemies
	{
		if (targ->s.weapon == WP_SABER || G_IsJediClass(client))
		{
			if (client)
			{
				switch (client->ps.forcePowerLevel[FP_SABER_DEFENSE])
				{
				case FORCE_LEVEL_5:
					damage *= 0.2;
					break;
				case FORCE_LEVEL_4:
				case FORCE_LEVEL_3:
					damage *= 0.4;
					break;
				case FORCE_LEVEL_2:
					damage *= 0.6;
					break;
				case FORCE_LEVEL_1:
					damage *= 0.8;
					break;
				default:
					break;
				}
			}
		}
	}

	if (targ
		&& targ->client
		&& !(dflags & DAMAGE_NO_PROTECTION)
		&& !(dflags & DAMAGE_DIE_ON_IMPACT))
		//falling to you death ignores force protect and force rage (but obeys godmode and undying flags)
	{
		//force protections
		//rage
		if (targ->client->ps.forcePowersActive & 1 << FP_RAGE)
		{
			damage = floor(
				static_cast<float>(damage) / static_cast<float>(targ->client->ps.forcePowerLevel[FP_RAGE] * 2));
		}
		//protect
		if (targ->client->ps.forcePowersActive & 1 << FP_PROTECT)
		{
			//New way: just cut all physical damage by force level
			if (mod == MOD_FALLING
				&& targ->NPC
				&& targ->NPC->aiFlags & NPCAI_DIE_ON_IMPACT)
			{
				//if falling to your death, protect can't save you
			}
			else
			{
				qboolean do_sound = qfalse;
				switch (mod)
				{
				case MOD_CRUSH:
					if (attacker && attacker->client)
					{
						//need to still be crushed by AT-ST
						break;
					}
					[[fallthrough]];
				case MOD_REPEATER_ALT:
				case MOD_FLECHETTE_ALT:
				case MOD_ROCKET:
				case MOD_ROCKET_ALT:
				case MOD_CONC:
				case MOD_THERMAL:
				case MOD_THERMAL_ALT:
				case MOD_DETPACK:
				case MOD_LASERTRIP:
				case MOD_LASERTRIP_ALT:
				case MOD_EMPLACED:
				case MOD_EXPLOSIVE:
				case MOD_EXPLOSIVE_SPLASH:
				case MOD_SABER:
				case MOD_DISRUPTOR:
				case MOD_SNIPER:
				case MOD_CONC_ALT:
				case MOD_BOWCASTER:
				case MOD_BOWCASTER_ALT:
				case MOD_DEMP2:
				case MOD_DEMP2_ALT:
				case MOD_ENERGY:
				case MOD_ENERGY_SPLASH:
				case MOD_ELECTROCUTE:
				case MOD_BRYAR:
				case MOD_BRYAR_ALT:
				case MOD_BLASTER:
				case MOD_BLASTER_ALT:
				case MOD_REPEATER:
				case MOD_Z6_ROTARY_CANNON:
				case MOD_FLECHETTE:
				case MOD_WATER:
				case MOD_SLIME:
				case MOD_LAVA:
				case MOD_BURNING:
				case MOD_FALLING:
				case MOD_MELEE:
				case MOD_PISTOL:
				case MOD_PISTOL_ALT:
				case MOD_LIGHTNING_STRIKE:
					do_sound = static_cast<qboolean>(Q_irand(0, 4) == 0);
					switch (targ->client->ps.forcePowerLevel[FP_PROTECT])
					{
					case FORCE_LEVEL_4:
						//je suis invincible!!!
						if (targ->client
							&& attacker->client
							&& targ->client->playerTeam == attacker->client->playerTeam
							&& (!targ->NPC || !targ->NPC->charmedTime && !targ->NPC->darkCharmedTime))
						{
							//complain, but don't turn on them
							G_FriendlyFireReaction(targ, attacker, dflags);
						}
						return;
					case FORCE_LEVEL_3:
						//one-tenth damage
						if (damage <= 1)
						{
							damage = 0;
						}
						else
						{
							damage = ceil(static_cast<float>(damage) * 0.25f); //was 0.1f);
						}
						break;
					case FORCE_LEVEL_2:
						//half damage
						if (damage <= 1)
						{
							damage = 0;
						}
						else
						{
							damage = ceil(static_cast<float>(damage) * 0.5f);
						}
						break;
					case FORCE_LEVEL_1:
						//three-quarters damage
						if (damage <= 1)
						{
							damage = 0;
						}
						else
						{
							damage = ceil(static_cast<float>(damage) * 0.75f);
						}
						break;
					default:;
					}
					break;
				default:;
				}
				if (do_sound)
				{
					//make protect sound
					G_SoundOnEnt(targ, CHAN_ITEM, "sound/weapons/force/protecthit.wav");
				}
			}
		}
		//absorb

		if (targ->client->ps.forcePowersActive & 1 << FP_ABSORB)
		{
			if (mod == MOD_DESTRUCTION)
			{
				switch (targ->client->ps.forcePowerLevel[FP_ABSORB])
				{
				case FORCE_LEVEL_1:
					damage *= 0.5f;
					break;
				case FORCE_LEVEL_2:
					damage *= 0.25f;
					break;
				case FORCE_LEVEL_3:
				case FORCE_LEVEL_4:
				case FORCE_LEVEL_5:
					damage *= 0.1f;
					break;
				default:
					damage = 0;
					break;
				}
			}
		}
	}

	knockback = damage;

	//Attempt to apply extra knockback
	if (dflags & DAMAGE_EXTRA_KNOCKBACK)
	{
		knockback *= 8;
	}

	if (knockback > 200)
	{
		knockback = 200;
	}

	if (targ->client &&
		(targ->client->ps.forcePowersActive & (1 << FP_PROTECT)) &&
		targ->client->ps.forcePowerLevel[FP_PROTECT] == FORCE_LEVEL_3)
	{
		//pretend there was no damage?
		knockback = 0;
	}
	else if (mod == MOD_CRUSH)
	{
		knockback = 0;
	}
	else if (targ->flags & FL_NO_KNOCKBACK)
	{
		knockback = 0;
	}
	else if (targ->NPC && targ->NPC->jumpState == JS_JUMPING)
	{
		knockback = 0;
	}
	else if (attacker->s.number >= MAX_CLIENTS //an NPC fired
		&& attacker->client
		&& targ->client //hit a client
		&& targ->client->playerTeam == attacker->client->playerTeam) //on same team
	{
		//crap, ignore knockback
		knockback = 0;
	}
	else if (dflags & DAMAGE_NO_KNOCKBACK)
	{
		knockback = 0;
	}
	else if (dflags & DAMAGE_LIGHNING_KNOCKBACK)
	{
		knockback *= 0.2;
		G_CheckLightningKnockdown(targ, attacker, new_dir, dflags, mod);
	}
	else if (mod == MOD_ROCKET || mod == MOD_ROCKET_ALT)
	{
		knockback *= 3.5;
	}

	if (dflags & DAMAGE_SABER_KNOCKBACK1)
	{
		if (attacker && attacker->client)
		{
			knockback *= attacker->client->ps.saber[0].knockbackScale;
		}
	}
	if (dflags & DAMAGE_SABER_KNOCKBACK1_B2)
	{
		if (attacker && attacker->client)
		{
			knockback *= attacker->client->ps.saber[0].knockbackScale2;
		}
	}
	if (dflags & DAMAGE_SABER_KNOCKBACK2)
	{
		if (attacker && attacker->client)
		{
			knockback *= attacker->client->ps.saber[1].knockbackScale;
		}
	}
	if (dflags & DAMAGE_SABER_KNOCKBACK2_B2)
	{
		if (attacker && attacker->client)
		{
			knockback *= attacker->client->ps.saber[1].knockbackScale2;
		}
	}
	// figure momentum add, even if the damage won't be taken
	if (knockback && !(dflags & DAMAGE_DEATH_KNOCKBACK))
	{
		G_ApplyKnockback(targ, new_dir, knockback);
		G_CheckKnockdown(targ, attacker, new_dir, dflags, mod);
	}

	// check for godmode, completely getting out of the damage
	if ((targ->flags & FL_GODMODE || targ->client && targ->client->ps.powerups[PW_INVINCIBLE] > level.time)
		&& !(dflags & DAMAGE_NO_PROTECTION))
	{
		if (targ->client
			&& attacker->client
			&& targ->client->playerTeam == attacker->client->playerTeam
			&& (!targ->NPC || !targ->NPC->charmedTime && !targ->NPC->darkCharmedTime))
		{
			//complain, but don't turn on them
			G_FriendlyFireReaction(targ, attacker, dflags);
		}
		return;
	}

	// Check for team damage
	/*
	if ( targ != attacker && !(dflags&DAMAGE_IGNORE_TEAM) && OnSameTeam (targ, attacker)  )
	{//on same team
		if ( !targ->client )
		{//a non-player object should never take damage from an ent on the same team
			return;
		}

		if ( attacker->client && attacker->client->playerTeam == targ->noDamageTeam )
		{//NPC or player shot an object on his own team
			return;
		}

		if ( attacker->s.number != 0 && targ->s.number != 0 &&//player not involved in any way in this exchange
			attacker->client && targ->client &&//two NPCs
			attacker->client->playerTeam == targ->client->playerTeam ) //on the same team
		{//NPCs on same team don't hurt each other
			return;
		}

		if ( targ->s.number == 0 &&//player was hit
			attacker->client && targ->client &&//by an NPC
			attacker->client->playerTeam == TEAM_PLAYER ) //on the same team
		{
			if ( attacker->enemy != targ )//by accident
			{//do no damage, no armor loss, no reaction, run no scripts
				return;
			}
		}
	}
	*/

	// add to the attacker's hit counter
	if (attacker->client && targ != attacker && targ->health > 0)
	{
		if (OnSameTeam(targ, attacker))
		{
			//			attacker->client->ps.persistant[PERS_HITS] -= damage;
		}
		else
		{
			//			attacker->client->ps.persistant[PERS_HITS] += damage;
		}
	}

	take = damage;

	if (client)
	{
		//don't lose armor if on same team
		// save some from armor
		asave = CheckArmor(targ, take, dflags, mod);

		if (asave)
		{
			shield_absorbed = asave;
		}

		if (targ->client->NPC_class != CLASS_VEHICLE)
		{
			//vehicles don't have personal shields
			if (mod == MOD_DEMP2
				|| mod == MOD_DEMP2_ALT
				|| mod == MOD_CONC
				|| mod == MOD_CONC_ALT
				|| mod == MOD_ENERGY
				|| mod == MOD_ENERGY_SPLASH)
			{
				targ->client->ps.powerups[PW_BATTLESUIT] = level.time + ARMOR_EFFECT_TIME;
			}

			if (targ->client->ps.stats[STAT_ARMOR] <= 0)
			{
				//all out of armor
				//remove Galak's shield
				targ->client->ps.powerups[PW_BATTLESUIT] = 0;
			}
		}

		if (mod == MOD_SLIME || mod == MOD_LAVA || mod == MOD_BURNING)
		{
			// Hazard Troopers Don't Mind Acid Rain
			if (targ->client->NPC_class == CLASS_HAZARD_TROOPER
				&& !(dflags & DAMAGE_NO_PROTECTION))
			{
				take = 0;
			}

			if (mod == MOD_SLIME)
			{
				trace_t test_trace;
				vec3_t test_direction{};
				vec3_t test_start_pos = {};
				vec3_t test_end_pos = {};

				test_direction[0] = Q_flrand(0.0f, 1.0f) * 0.5f - 0.25f;
				test_direction[1] = Q_flrand(0.0f, 1.0f) * 0.5f - 0.25f;
				test_direction[2] = 1.0f;
				VectorMA(targ->currentOrigin, 60.0f, test_direction, test_start_pos);
				VectorCopy(targ->currentOrigin, test_end_pos);
				test_end_pos[0] += Q_flrand(0.0f, 1.0f) * 8.0f - 4.0f;
				test_end_pos[1] += Q_flrand(0.0f, 1.0f) * 8.0f - 4.0f;
				test_end_pos[2] += Q_flrand(0.0f, 1.0f) * 8.0f;

				gi.trace(&test_trace, test_start_pos, nullptr, nullptr, test_end_pos, ENTITYNUM_NONE, MASK_SHOT,
					G2_COLLIDE,
					0);

				if (!test_trace.startsolid &&
					!test_trace.allsolid &&
					test_trace.entityNum == targ->s.number &&
					test_trace.G2CollisionMap[0].mEntityNum != -1)
				{
					G_PlayEffect("world/acid_fizz", test_trace.G2CollisionMap[0].mCollisionPosition);
				}

				float chanceOfFizz = gi.WE_GetChanceOfSaberFizz();
				TIMER_Set(targ, "AcidPainDebounce", 200 + 10000.0f * Q_flrand(0.0f, 1.0f) * chanceOfFizz);
				hit_loc = HL_CHEST;
			}
		}

		take -= asave;

		if (targ->client->NPC_class == CLASS_VEHICLE)
		{
			if (targ->m_pVehicle->m_pVehicleInfo->type == VH_ANIMAL)
			{
				//((CVehicleNPC *)targ->NPC)->m_ulFlags |= CVehicleNPC::VEH_BUCKING;
			}

			if (damage > 0 && // Actually took some damage
				mod != MOD_SABER && // and damage didn't come from a saber
				targ->m_pVehicle->m_pVehicleInfo->type == VH_SPEEDER && // and is a speeder
				attacker && // and there is an attacker
				attacker->client && // who is a client
				attacker->s.number < MAX_CLIENTS && // who is the player
				G_IsRidingVehicle(attacker)) // who is riding a bike

			{
				vec3_t veh_fwd = {};
				vec3_t actor_fwd = {};
				AngleVectors(targ->currentAngles, actor_fwd, nullptr, nullptr);

				Vehicle_t* p_veh = G_IsRidingVehicle(attacker);
				VectorCopy(p_veh->m_pParentEntity->client->ps.velocity, veh_fwd);
				VectorNormalize(veh_fwd);

				if (DotProduct(veh_fwd, actor_fwd) > 0.5)
				{
					damage *= 10.0f;
				}
			}

			if (damage > 0 && // Actually took some damage
				mod == MOD_SABER && // If Attacked By A Saber
				targ->m_pVehicle->m_pVehicleInfo->type == VH_SPEEDER && // and is a speeder
				!(targ->m_pVehicle->m_ulFlags & VEH_OUTOFCONTROL) && // and is not already spinning
				targ->client->ps.speed > 30.0f && // and is moving
				(attacker == inflictor || Q_irand(0, 30) == 0))
				// and EITHER saber is held, or 1 in 30 chance of hitting when thrown

			{
				Vehicle_t* p_veh = targ->m_pVehicle;
				gentity_t* parent = p_veh->m_pParentEntity;
				float cur_speed = VectorLength(parent->client->ps.velocity);
				p_veh->m_iArmor = 0; // Remove all remaining Armor
				p_veh->m_pVehicleInfo->StartDeathDelay(p_veh, 10000);
				p_veh->m_ulFlags |= VEH_OUTOFCONTROL | VEH_SPINNING;
				VectorScale(parent->client->ps.velocity, 1.25f, parent->pos3);
				if (cur_speed < p_veh->m_pVehicleInfo->speedMax)
				{
					VectorNormalize(parent->pos3);
					if (cur_speed < p_veh->m_pVehicleInfo->speedMax)
					{
						VectorNormalize(parent->pos3);
						if (fabsf(parent->pos3[2]) < 0.25f)
						{
							VectorScale(parent->pos3, p_veh->m_pVehicleInfo->speedMax * 1.25f, parent->pos3);
						}
						else
						{
							VectorScale(parent->client->ps.velocity, 1.25f, parent->pos3);
						}
					}
				}
				if (attacker == inflictor && (!G_IsRidingVehicle(attacker) || Q_irand(0, 3) == 0))
				{
					attacker->lastEnemy = targ;
					G_StartMatrixEffect(attacker, MEF_LOOK_AT_ENEMY | MEF_NO_RANGEVAR | MEF_NO_VERTBOB | MEF_NO_SPIN,
						1000);
					if (!G_IsRidingVehicle(attacker))
					{
						G_StartRoll(attacker, Q_irand(0, 1) == 0 ? BOTH_ROLL_L : BOTH_ROLL_R);
					}
				}

				if (targ->m_pVehicle->m_pPilot && targ->m_pVehicle->m_pPilot->s.number >= MAX_CLIENTS)
				{
					G_SoundOnEnt(targ->m_pVehicle->m_pPilot, CHAN_VOICE, "*falling1.wav");
				}

				// DISMEMBER THE FRONT PART OF THE MODEL
				{
					trace_t trace;

					gentity_t* limb = G_Spawn();

					// Setup Basic Limb Entity Properties
					//------------------------------------
					limb->s.radius = 60;
					limb->s.eType = ET_THINKER;
					limb->s.eFlags |= EF_BOUNCE_HALF;
					limb->classname = "limb";
					limb->owner = targ;
					limb->enemy = targ->enemy;
					limb->svFlags = SVF_USE_CURRENT_ORIGIN;
					limb->playerModel = 0;
					limb->clipmask = MASK_SOLID | CONTENTS_THINGBOX;
					limb->contents = CONTENTS_CORPSE;
					limb->e_clThinkFunc = clThinkF_CG_Limb;
					limb->e_ThinkFunc = thinkF_LimbThink;
					limb->nextthink = level.time + FRAMETIME;
					limb->physicsBounce = 0.2f;
					limb->craniumBone = targ->craniumBone;
					limb->cervicalBone = targ->cervicalBone;
					limb->thoracicBone = targ->thoracicBone;
					limb->upperLumbarBone = targ->upperLumbarBone;
					limb->lowerLumbarBone = targ->lowerLumbarBone;
					limb->hipsBone = targ->hipsBone;
					limb->rootBone = targ->rootBone;

					// Calculate The Location Of The New Limb
					//----------------------------------------
					G_SetOrigin(limb, targ->currentOrigin);

					VectorCopy(targ->currentOrigin, limb->s.pos.trBase);
					VectorSet(limb->mins, -3.0f, -3.0f, -6.0f);
					VectorSet(limb->maxs, 3.0f, 3.0f, 6.0f);
					VectorCopy(targ->s.modelScale, limb->s.modelScale);

					//copy the g2 instance of the victim into the limb
					//-------------------------------------------------
					gi.G2API_CopyGhoul2Instance(targ->ghoul2, limb->ghoul2, -1);
					gi.G2API_SetRootSurface(limb->ghoul2, limb->playerModel, "lfront");
					gi.G2API_SetSurfaceOnOff(&targ->ghoul2[targ->playerModel], "lfront", TURN_OFF);
					animation_t* animations = level.knownAnimFileSets[targ->client->clientInfo.animFileIndex].
						animations;

					//play the proper dismember anim on the limb
					gi.G2API_SetBoneAnim(&limb->ghoul2[limb->playerModel], nullptr,
						animations[BOTH_A1_BL_TR].firstFrame,
						animations[BOTH_A1_BL_TR].numFrames + animations[BOTH_A1_BL_TR].firstFrame,
						BONE_ANIM_OVERRIDE_FREEZE, 1, level.time, -1, -1);

					// Check For Start In Solid
					//--------------------------
					gi.linkentity(limb);
					gi.trace(&trace, limb->s.pos.trBase, limb->mins, limb->maxs, limb->s.pos.trBase, limb->s.number,
						limb->clipmask, static_cast<EG2_Collision>(0), 0);
					if (trace.startsolid)
					{
						limb->s.pos.trBase[2] -= limb->mins[2];
						gi.trace(&trace, limb->s.pos.trBase, limb->mins, limb->maxs, limb->s.pos.trBase, limb->s.number,
							limb->clipmask, static_cast<EG2_Collision>(0), 0);
						if (trace.startsolid)
						{
							limb->s.pos.trBase[2] += limb->mins[2];
							gi.trace(&trace, limb->s.pos.trBase, limb->mins, limb->maxs, limb->s.pos.trBase,
								limb->s.number, limb->clipmask, static_cast<EG2_Collision>(0), 0);
						}
					}

					// If Started In Solid, Remove
					//-----------------------------
					if (trace.startsolid)
					{
						G_FreeEntity(limb);
					}

					// Otherwise, Send It Flying
					//---------------------------
					else
					{
						VectorCopy(limb->s.pos.trBase, limb->currentOrigin);
						VectorScale(targ->client->ps.velocity, 1.0f, limb->s.pos.trDelta);
						limb->s.pos.trType = TR_GRAVITY;
						limb->s.pos.trTime = level.time;

						VectorCopy(targ->currentAngles, limb->s.apos.trBase);
						VectorClear(limb->s.apos.trDelta);
						limb->s.apos.trTime = level.time;
						limb->s.apos.trType = TR_LINEAR;
						limb->s.apos.trDelta[0] = Q_irand(-300, 300);
						limb->s.apos.trDelta[1] = Q_irand(-800, 800);

						gi.linkentity(limb);
					}
				}
			}

			targ->m_pVehicle->m_iShields = targ->client->ps.stats[STAT_ARMOR];
			targ->m_pVehicle->m_iArmor -= take;
			if (targ->m_pVehicle->m_iArmor < 0)
			{
				targ->m_pVehicle->m_iArmor = 0;
			}
			if (targ->m_pVehicle->m_iArmor <= 0
				&& targ->m_pVehicle->m_pVehicleInfo->type != VH_ANIMAL)
			{
				//vehicle all out of armor
				Vehicle_t* p_veh = targ->m_pVehicle;
				if (dflags & DAMAGE_IMPACT_DIE)
				{
					// kill it now
					p_veh->m_pVehicleInfo->StartDeathDelay(p_veh, -1/* -1 causes instant death */);
				}
				else
				{
					if (p_veh->m_iDieTime == 0)
					{
						//just start the flaming effect and explosion delay, if it's not going already...
						p_veh->m_pVehicleInfo->StartDeathDelay(p_veh, Q_irand(4000, 5500));
					}
				}
			}
			else if (targ->m_pVehicle->m_pVehicleInfo->type != VH_ANIMAL)
			{
				take = 0;
			}
		}
	}
	if (!(dflags & DAMAGE_NO_HIT_LOC) || !(dflags & DAMAGE_RADIUS))
	{
		if (!G_NonLocationSpecificDamage(mod))
		{
			//certain kinds of damage don't care about hitlocation
			take = ceil(static_cast<float>(take) * damageModifier[hit_loc]);
		}
	}

	if (g_debugDamage->integer)
	{
		gi.Printf("[%d]client:%i health:%i damage:%i armor:%i hitloc:%s\n", level.time, targ->s.number, targ->health,
			take, asave, hitLocName[hit_loc]);
	}

	// add to the damage inflicted on a player this frame
	// the total will be turned into screen blends and view angle kicks
	// at the end of the frame
	if (client)
	{
		client->ps.persistant[PERS_ATTACKER] = attacker->s.number; //attack can be the world ent
		client->damage_armor += asave;
		client->damage_blood += take;
		if (dir)
		{
			//can't check newdir since it's local, newdir is dir normalized
			VectorCopy(new_dir, client->damage_from);
			client->damage_fromWorld = false;
		}
		else
		{
			VectorCopy(targ->currentOrigin, client->damage_from);
			client->damage_fromWorld = true;
		}
	}

	if (targ->client && g_standard_humanoid(targ) && !NPC_IsNotDismemberable(targ))
	{
		// set the last client who damaged the target
		targ->client->lasthurt_client = attacker->s.number;
		targ->client->lasthurt_mod = mod;
		// Modify the damage for location damage
		if (point && targ && targ->health > 0 && attacker && take)
		{
			take = G_LocationDamage(point, targ, take);
		}
		else
		{
			targ->client->lasthurt_location = LOCATION_NONE;
		}
	}

	int gun_shot = GUN_SHOT_NONE;

	// point can be NULL (e.g. G_KillBox telefrag damage) - the head shot code below reads point[2]
	if (g_gundismemberment->integer > 0 && G_IsGunMOD(mod) && point && targ->client && attacker->client && targ->health > 0 &&
		g_standard_humanoid(targ) && !NPC_IsNotDismemberable(targ))
	{
		// do head shots; a pistol takes an arm or a hand at the most
		const qboolean pistol_shot = G_IsPistolWeapon(inflictor->s.weapon);
		if (pistol_shot || G_IsGunShotWeapon(inflictor->s.weapon))
		{
			float targ_maxs2 = 0.0f;
			int height = 0;
			float z_rel = 0.0f;
			float z_ratio = 0.0f;

			targ_maxs2 = targ->maxs[2];

			// handling crouching
			if (targ->client->ps.pm_flags & PMF_DUCKED)
			{
				height = (fabs(targ->mins[2]) + targ_maxs2) * 0.75f;
			}
			else
			{
				height = fabs(targ->mins[2]) + targ_maxs2;
			}

			z_rel = point[2] - targ->currentOrigin[2] + fabs(targ->mins[2]);
			z_ratio = z_rel / height;

			// gun_shot is only used by player_die, so it only cuts when this shot kills. The old "only below 25% health
			// before the shot" rule stopped every one-shot kill from cutting (2026-11-09).
			if (pistol_shot)
			{
				gun_shot = GUN_SHOT_ARMS;
			}
			else if (z_ratio > 0.90f)
			{
				gun_shot = GUN_SHOT_HEAD;
			}
			else
			{
				gun_shot = GUN_SHOT_BODY;
			}
		}
	}

	if ((mod == MOD_DEMP2
		|| mod == MOD_DEMP2_ALT
		|| mod == MOD_CONC
		|| mod == MOD_CONC_ALT
		|| mod == MOD_ENERGY
		|| mod == MOD_ENERGY_SPLASH) && shield_absorbed)
	{
		gentity_t* ev_ent = nullptr;
		vec3_t vec3 = {};
		// Send off an event to show a shield shell on the player, pointing in the right direction.
		ev_ent = G_TempEntity(targ->currentOrigin, EV_SHIELD_HIT);
		ev_ent->s.otherEntityNum = targ->s.number;
		ev_ent->s.eventParm = DirToByte(vec3);
		ev_ent->s.time2 = shield_absorbed;
	}

	// do the damage
	if (targ->health <= 0)
	{
		already_dead = qtrue;
	}

	// Undying If:
	//--------------------------------------------------------------------------
	auto targ_undying = static_cast<qboolean>(!already_dead &&
		!(dflags & DAMAGE_NO_PROTECTION) &&
		(targ->flags & FL_UNDYING ||
			dflags & DAMAGE_NO_KILL ||
			targ->client &&
			targ->client->ps.forcePowersActive & 1 << FP_RAGE &&
			!(dflags & DAMAGE_NO_PROTECTION) &&
			!(dflags & DAMAGE_DIE_ON_IMPACT)));

	// a wampa killed while it holds a victim drops him here, before it dies: no saber slice on it until this damage is done
	const NoSliceDyingGuard no_slice_wampa(targ->client && targ->client->NPC_class == CLASS_WAMPA && targ->count && targ->activator
		&& take >= targ->health ? targ : s_noSliceDying);
	if (targ->client
		&& targ->client->NPC_class == CLASS_WAMPA
		&& targ->count
		&& take >= targ->health)
	{
		//wampa holding someone, don't die unless you can release them!
		qboolean remove_arm = qfalse;
		if (targ->activator
			&& attacker == targ->activator
			&& mod == MOD_SABER)
		{
			remove_arm = qtrue;
		}
		if (Wampa_CheckDropVictim(targ, qtrue))
		{
			//released our victim
			if (remove_arm)
			{
				targ->client->dismembered = false;
				//FIXME: the limb should just disappear, cuz I ate it
				s_wampaArmCut = qtrue;
				G_DoDismembermentnormal(targ, targ->currentOrigin, MOD_SABER, HL_ARM_RT, qtrue);
				s_wampaArmCut = qfalse;
			}
		}
		else
		{
			//couldn't release him
			targ_undying = qtrue;
		}
	}

	if (attacker && attacker->client && !attacker->s.number)
	{
		if (!already_dead)
		{
			int add = 0;
			if (take > targ->health)
			{
				add = targ->health;
			}
			else
			{
				add = take;
			}
			add += asave;
			add = ceil(add / 10.0f);
			if (attacker != targ)
			{
				G_TrackWeaponUsage(attacker, inflictor, add, mod);
			}
		}
	}

	// burning (wp_saber.cpp): flame damage sets a character on fire - any MOD_BURNING except the fire's own ticks,
	// which come from the burning character itself (inflictor == targ)
	if (take > 0 && mod == MOD_BURNING && inflictor != targ && targ->client && targ->health > 0)
	{
		G_SetOnFire(targ, attacker);
	}
	// personal shields (2026-11-16, g_weapon.cpp): a worn shield takes gun / explosion damage first
	take = G_PersonalShieldAbsorb(targ, inflictor, mod, take, dflags, dir);

	// carbonite (2026-11-16, wp_thermal.cpp): a "hitfreeze" gun (the carbonite rifle) freezes whoever it hurts
	if (take > 0 && inflictor && inflictor != targ && targ->client && targ->health > 0)
	{
		G_WeaponVariantHitFreeze(targ, inflictor);
	}

	if (take || dflags & DAMAGE_NO_DAMAGE)
	{
		if (!targ->client || !attacker->client)
		{
			targ->health = targ->health - take;

			if (targ->health < 0)
			{
				targ->health = 0;
			}
			if (targ_undying)
			{
				if (targ->health < 1)
				{
					G_ActivateBehavior(targ, BSET_DEATH);
					targ->health = 1;
				}
			}
		}
		else
		{
			//two clients
			team_t targ_team = TEAM_FREE;
			team_t attacker_team = TEAM_FREE;

			if (player->client->ps.viewEntity && targ->s.number == player->client->ps.viewEntity)
			{
				targ_team = player->client->playerTeam;
			}
			else if (targ->client)
			{
				targ_team = targ->client->playerTeam;
			}
			else
			{
				targ_team = targ->noDamageTeam;
			}
			if (player->client->ps.viewEntity && attacker->s.number == player->client->ps.viewEntity)
			{
				attacker_team = player->client->playerTeam;
			}
			else if (attacker->client)
			{
				attacker_team = attacker->client->playerTeam;
			}
			else
			{
				attacker_team = attacker->noDamageTeam;
			}

			if (targ_team != attacker_team || targ_team == TEAM_SOLO
				|| targ->s.number < MAX_CLIENTS && targ_team == TEAM_FREE //evil player hit
				|| attacker && attacker->s.number < MAX_CLIENTS && attacker_team == TEAM_FREE) //evil player attacked
			{
				//on opposite team
				if (targ->client && targ->health > 0 && attacker && attacker->client && mod != MOD_FORCE_LIGHTNING)
				{
					//targ is creature and attacker is creature
					if (take > targ->health)
					{
						//damage is greated than target's health, only give experience for damage used to kill victim
						if (PM_SaberInNonIdleDamageMove(&attacker->client->ps))
						{
							//self is attacking
							AddFatigueHurtBonusMax(attacker, targ, mod);
						}
					}
					else
					{
						if (PM_SaberInNonIdleDamageMove(&attacker->client->ps))
						{
							//self is attacking
							AddFatigueHurtBonus(attacker, targ, mod);
						}
					}
				}

				targ->health = targ->health - take;

				//MCG - Falling should never kill player- only if a trigger_hurt does so.
				if (mod == MOD_FALLING && targ->s.number == 0 && targ->health < 1)
				{
					targ->health = 1;
				}
				else if (targ->health < 0)
				{
					targ->health = 0;
				}

				if (targ_undying)
				{
					if (targ->health < 1)
					{
						if (targ->NPC == nullptr || !(targ->NPC->aiFlags & NPCAI_ROSH) || !Rosh_TwinPresent())
						{
							//NOTE: Rosh won't run his deathscript until he doesn't have the twins to heal him
							targ->client->dismembered = qtrue;
							G_ActivateBehavior(targ, BSET_DEATH);
						}
						targ->health = 1;
					}
				}
				else if (targ->health < 1 && attacker->client)
				{
					// The player or NPC just killed an enemy so increment the kills counter
					attacker->client->ps.persistant[PERS_ENEMIES_KILLED]++;
				}
			}
			else if (targ_team == TEAM_PLAYER && targ->s.number == 0 || targ_team == TEAM_PLAYER && attacker ==
				player || targ_team == TEAM_SOLO)
			{
				//on the same team, and target is an ally
				qboolean take_damage = qtrue;
				qboolean yell_at_attacker = qtrue;

				//1) player doesn't take damage from teammates unless they're angry at him
				if (targ->s.number == 0)
				{
					//the player
					if (attacker->enemy != targ && attacker != targ)
					{
						//an NPC shot the player by accident
						take_damage = qfalse;
					}
				}
				else
				{
					//an NPC
					if (dflags & DAMAGE_RADIUS && !(dflags & DAMAGE_IGNORE_TEAM))
					{
						//An NPC got hit by player and this is during combat or it was slash damage
						//NOTE: though it's not realistic to have teammates not take splash damage,
						//		even when not in combat, it feels really bad to have them able to
						//		actually be killed by the player's splash damage
						take_damage = qfalse;
					}

					if (dflags & DAMAGE_RADIUS)
					{
						//you're fighting and it's just radius damage, so don't even mention it
						yell_at_attacker = qfalse;
					}
				}

				if (take_damage)
				{
					if (targ->client && targ->health > 0 && attacker && attacker->client && mod != MOD_FORCE_LIGHTNING)
					{
						//targ is creature and attacker is creature
						if (take > targ->health)
						{
							//damage is greated than target's health, only give experience for damage used to kill victim
							if (PM_SaberInNonIdleDamageMove(&attacker->client->ps))
							{
								//self is attacking
								AddFatigueHurtBonusMax(attacker, targ, mod);
							}
						}
						else
						{
							if (PM_SaberInNonIdleDamageMove(&attacker->client->ps))
							{
								//self is attacking
								AddFatigueHurtBonus(attacker, targ, mod);
							}
						}
					}

					targ->health = targ->health - take;

					if (!already_dead && ((targ->flags & FL_UNDYING || targ->client->ps.forcePowersActive & 1 <<
						FP_RAGE) && !(dflags & DAMAGE_NO_PROTECTION) && attacker->s.number != 0 || dflags &
						DAMAGE_NO_KILL))
					{
						//guy is marked undying and we're not the player or we're in combat
						if (targ->health < 1)
						{
							G_ActivateBehavior(targ, BSET_DEATH);

							targ->health = 1;
						}
					}
					else if (!already_dead && ((targ->flags & FL_UNDYING || targ->client->ps.forcePowersActive & 1 <<
						FP_RAGE) && !(dflags & DAMAGE_NO_PROTECTION) && !attacker->s.number && !targ->s.number ||
						dflags
						& DAMAGE_NO_KILL))
					{
						// player is undying and he's attacking himself, don't let him die
						if (targ->health < 1)
						{
							G_ActivateBehavior(targ, BSET_DEATH);

							targ->health = 1;
						}
					}
					else if (targ->health < 0)
					{
						targ->health = 0;
						if (attacker->s.number == 0 && targ->NPC)
						{
							targ->NPC->scriptFlags |= SCF_FFDEATH;
						}
					}
				}

				if (yell_at_attacker)
				{
					if (!targ->NPC || !targ->NPC->charmedTime && !targ->NPC->darkCharmedTime)
					{
						G_FriendlyFireReaction(targ, attacker, dflags);
					}
				}
			}
			else
			{
			}
		}

		// (2026-12-17) a mission NPC is knocked down instead of killed, and can be revived (G_NPCDownInstead)
		if (!already_dead && targ->health <= 0 && targ->NPC && G_NPCDownInstead(targ, mod))
		{
			targ->health = 1;
		}

		if (targ->client)
		{
			targ->client->ps.stats[STAT_HEALTH] = targ->health;
			g_lastClientDamaged = targ;
		}

		//TEMP HACK FOR PLAYER LOOK AT ENEMY CODE
		//FIXME: move this to a player pain func?
		if (targ->s.number == 0)
		{
			if (!targ->enemy //player does not have an enemy yet
				|| targ->enemy->s.weapon != WP_SABER //or player's enemy is not a jedi
				|| attacker->s.weapon == WP_SABER) //and attacker is a jedi
				//keep enemy jedi over shooters
			{
				if (attacker->enemy == targ || !OnSameTeam(targ, attacker))
				{
					//don't set player's enemy to teammates that hit him by accident
					targ->enemy = attacker;
				}
				NPC_SetLookTarget(targ, attacker->s.number, level.time + 1000);
			}
		}
		else if (attacker->s.number == 0 && (!targ->NPC || !targ->NPC->timeOfDeath) && (mod == MOD_SABER || attacker->s.
			weapon != WP_SABER || !attacker->enemy || attacker->enemy->s.weapon != WP_SABER))
			//keep enemy jedi over shooters
		{
			//this looks dumb when they're on the ground and you keep hitting them, so only do this when first kill them
			if (!OnSameTeam(targ, attacker))
			{
				//don't set player's enemy to teammates that he hits by accident
				attacker->enemy = targ;
			}
			NPC_SetLookTarget(attacker, targ->s.number, level.time + 1000);
		}
		//TEMP HACK FOR PLAYER LOOK AT ENEMY CODE

		//add up the damage to the location
		if (targ->client)
		{
			if (targ->locationDamage[hit_loc] < Q3_INFINITE)
			{
				targ->locationDamage[hit_loc] += take;
			}
		}

		if (targ->health > 0 && targ->NPC && targ->NPC->surrenderTime > level.time)
		{
			//he was surrendering, goes down with one hit
			if (!targ->client || targ->client->NPC_class != CLASS_BOBAFETT && targ->client->NPC_class != CLASS_MANDO)
			{
				targ->health = 0;
			}
		}

		if (targ->health <= 0)
		{
			if (knockback && dflags & DAMAGE_DEATH_KNOCKBACK)
			{
				//only do knockback on death
				if (mod == MOD_BLASTER)
				{
					//special case because this is shotgun-ish damage, we need to multiply the knockback
					knockback *= 8;
				}
				else if (mod == MOD_FLECHETTE || mod == MOD_BOWCASTER || mod == MOD_BOWCASTER_ALT)
				{
					//special case because this is shotgun-ish damage, we need to multiply the knockback
					knockback *= 12;
				}
				else if (mod == MOD_CONC || mod == MOD_CONC_ALT)
				{
					//special case because this is shotgun-ish damage, we need to multiply the knockback
					knockback *= 16;
				}
				else
				{
					knockback *= 4;
				}
				G_ApplyKnockback(targ, new_dir, knockback);
			}

			if (targ->health < -999)
				targ->health = -999;

			// If we are a breaking glass brush, store the damage point so we can do cool things with it.
			if (targ->svFlags & SVF_GLASS_BRUSH)
			{
				VectorCopy(point, targ->pos1);
				VectorCopy(dir, targ->pos2);
			}
			if (targ->client)
			{
				//HACK
				if (point)
				{
					VectorCopy(point, targ->pos1);
				}
				else
				{
					VectorCopy(targ->currentOrigin, targ->pos1);
				}
			}
			if (!already_dead && !targ->enemy)
			{
				//just killed and didn't have an enemy before
				targ->enemy = attacker;
			}

			if (!already_dead && g_developer && g_developer->integer && targ->client
				&& targ->client->NPC_class == CLASS_VEHICLE && targ->m_pVehicle && targ->m_pVehicle->m_pPilot
				&& targ->m_pVehicle->m_pPilot->classname
				&& !Q_stricmp(targ->m_pVehicle->m_pPilot->classname, "fighter_pilot"))
			{
				// an AI fighter (AI_Fighter.cpp) is lost: what got it
				const gentity_t* pilot = targ->m_pVehicle->m_pPilot;
				gi.Printf("fighter AI: %s %d destroyed by %s %d (%s) mod %d at %s, %.0f from home, %.1f s after boarding, speed %.0f\n",
					targ->NPC_type, targ->s.number,
					attacker && attacker->classname ? attacker->classname : "?", attacker ? attacker->s.number : -1,
					attacker && attacker->NPC_type ? attacker->NPC_type : "", mod, vtos(targ->currentOrigin),
					Distance(targ->currentOrigin, pilot->pos4), (level.time - pilot->painDebounceTime) / 1000.0f,
					VectorLength(targ->client->ps.velocity));
			}

			s_die_gun_shot = gun_shot;
			GEntity_DieFunc(targ, inflictor, attacker, take, mod, dflags, hit_loc);
			s_die_gun_shot = GUN_SHOT_NONE;
			if (!already_dead)
			{
				G_DeathImpulse(targ, inflictor, dir, take, dflags, mod); // impact-driven death (2026-11-04)
			}
		}
		else
		{
			GEntity_PainFunc(targ, inflictor, attacker, point, take, mod, hit_loc);

			if (targ->s.number == 0)
			{
				//player run painscript
				G_ActivateBehavior(targ, BSET_PAIN);
				if (targ->health <= 25)
				{
					G_ActivateBehavior(targ, BSET_FLEE);
				}
			}
		}
	}
}

/*
============
CanDamage

Returns qtrue if the inflictor can directly damage the target.  Used for
explosions and melee attacks.
============
*/
qboolean CanDamage(const gentity_t* targ, const vec3_t origin)
{
	vec3_t dest = {};
	trace_t tr;
	vec3_t midpoint = {};
	qboolean cant_hit_ent = qtrue;

	if (targ->contents & MASK_SOLID)
	{
		//can hit it
		if (targ->s.solid == SOLID_BMODEL)
		{
			//but only if it's a brushmodel
			cant_hit_ent = qfalse;
		}
	}
#else
	targ->client->ps.eFlags |= EF_RAG; // the client ragdoll starts
}

void G_Damage(gentity_t* targ, gentity_t* inflictor, gentity_t* attacker, vec3_t dir, vec3_t point, int damage,
	int dflags, int mod)
{
	gclient_t* client = NULL;
	int take = 0;
	int asave = 0;
	int knockback = 0;
	float shield_absorbed = 0;
	vec3_t new_dir = { 0 };

	if (!targ)
		return;

	if (mod != MOD_SABER && s_saberSliceHit.victim == targ->s.number)
	{
		// 2026-11-10: something other than a saber hurts the body just after a saber hit: a kill now is not a saber
		// kill, so no saber slice (replaces the lasthurt_mod test in G_SaberSlice)
		s_saberSliceHit.victim = ENTITYNUM_NONE;
	}

	if (targ->client && (targ->client->repulseChargeStart || targ->client->ps.fd.forcePowersActive & (1 << FP_DARK_STASIS | 1 << FP_PROJECTION)) && mod != MOD_TRIGGER_HURT && mod != MOD_SUICIDE
		&& mod != MOD_CRUSH && mod != MOD_TELEFRAG)
	{
		return; // charging Force Repulse (2026-10-12) or Dark Stasis active (2026-10-27): invincible, no knockback, DH
	}

	if (mod == MOD_GAS && G_ImmuneToGas(targ))
	{
		return;
	}

	if (mod == MOD_SABER && targ->client && targ->client->saberBreakSafeTime > level.time)
	{
		// breakable saber staffs: saber damage is halved for a moment after the staff breaks
		damage = (damage + 1) / 2;
	}

	// weapon variants (2026-10-31): an SJE gun does its own share of its base weapon's damage
	damage = G_WeaponVariantDamage(inflictor, attacker, damage, mod);

	// Jace 2026-12-01: the saber does not push bodies (as SP, where saber damage is always DAMAGE_NO_KNOCKBACK):
	// every frame of a swing through a corpse added at least 150 and threw it across the room
	if (dir && damage > 0 && mod != MOD_SABER && !(dflags & DAMAGE_NO_KNOCKBACK) && G_CorpsePushable(targ))
	{// ragdoll: hits push the body (shots, explosions, kicks)
		vec3_t push = { 0 };
		const float strength = damage * 6.0f < 150.0f ? 150.0f : damage * 6.0f > 450.0f ? 450.0f : damage * 6.0f;
		VectorNormalize2(dir, push);
		VectorScale(push, strength, push);
		push[2] += strength * 0.3f;
		G_PushCorpse(targ, push);
	}

	if (targ && targ->damageRedirect)
	{
		G_Damage(&g_entities[targ->damageRedirectTo], inflictor, attacker, dir, point, damage, dflags, mod);
		return;
	}

	if (mod == MOD_DEMP2 && targ && targ->inuse && targ->client)
	{
		if (targ->client->ps.electrifyTime < level.time)
		{
			//electrocution effect
			if (targ->s.eType == ET_NPC && targ->s.NPC_class == CLASS_VEHICLE &&
				targ->m_pVehicle && (targ->m_pVehicle->m_pVehicleInfo->type == VH_SPEEDER || targ->m_pVehicle->
					m_pVehicleInfo->type == VH_WALKER))
			{
				//do some extra stuff to speeders/walkers
				targ->client->ps.electrifyTime = level.time + Q_irand(3000, 4000);
			}
			else if (targ->s.NPC_class != CLASS_VEHICLE
				|| targ->m_pVehicle && targ->m_pVehicle->m_pVehicleInfo->type != VH_FIGHTER)
			{
				//don't do this to fighters
				targ->client->ps.electrifyTime = level.time + Q_irand(300, 800);
			}
		}
	}

	if (G_SiegeMissionRules() && // SJE (2026-10-16): also siege missions in Team FFA
		!gSiegeRoundBegun)
	{
		//nothing can be damaged til the round starts.
		return;
	}

	if (!targ->takedamage)
	{
		return;
	}

	if (G_MissionFastSkip() && !(dflags & DAMAGE_NO_PROTECTION) && mod != MOD_FALLING
		&& (targ->s.number < MAX_CLIENTS && targ->client
			|| targ->s.eType == ET_NPC && targ->s.NPC_class == CLASS_VEHICLE && targ->m_pVehicle && targ->m_pVehicle->m_pPilot))
	{
		return; // (Missions: a cutscene runs on fast in co-op, the players are held behind a black screen, g_ICARUScb.c)
	}

	if (G_MissionSceneActorSafe(targ, attacker))
	{
		return; // (Missions: an actor of a cutscene that goes on without its camera, g_ICARUScb.c)
	}

	if (targ->flags & FL_SHIELDED && mod != MOD_SABER && !targ->client)
	{
		//magnetically protected, this thing can only be damaged by lightsabers
		return;
	}

	if ((mod == MOD_BRYAR_PISTOL_ALT || mod == MOD_SEEKER || mod == MOD_DEMP2) && targ && targ->inuse && targ->client)
	{
		//it acts like a stun hit
		int stun_damage = (float)inflictor->s.generic1 / BRYAR_MAX_CHARGE * 7;

		WP_ForcePowerDrain(&targ->client->ps, FP_ABSORB, 20);

		targ->client->ps.saberFatigueChainCount += stun_damage;

		// I guess always do 10 points of damage...feel free to tweak as needed
		if (damage < 5)
		{
			//ignore piddly little damage
			damage = 0;
		}
		else if (damage >= 25)
		{
			damage = 25;
		}

		if (targ->client->ps.saberFatigueChainCount >= MISHAPLEVEL_HEAVY || targ->client->ps.fd.forcePower < 50)
		{
			//knockdown
			G_Knockdown(targ, attacker, dir, 50, qtrue);
		}
		else if (targ->client->ps.saberFatigueChainCount >= MISHAPLEVEL_LIGHT && !PM_InKnockDown(&targ->client->ps))
		{
			//stumble
			AnimateStun(targ, attacker, point);
		}
		else
		{
			if (!PM_InKnockDown(&targ->client->ps))
			{
				G_SetAnim(targ, NULL, SETANIM_TORSO, BOTH_SONICPAIN_HOLD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD,
					100);
				targ->client->ps.torsoTimer += 100;
				targ->client->ps.weaponTime = targ->client->ps.torsoTimer;
			}
		}

		if (targ->client->ps.electrifyTime < level.time + 100)
		{
			// ... do the effect for a split second for some more feedback
			targ->client->ps.electrifyTime = level.time + 3000;
		}

		if (targ->client->ps.electrifyTime > level.time + 100 && !(targ->s.eType == ET_NPC || targ->r.svFlags &
			SVF_BOT))
		{
			gentity_t* tent = NULL;
			targ->client->stunDamage = 9;
			targ->client->stunTime = level.time + 1000;

			tent = G_TempEntity(targ->r.currentOrigin, EV_STUNNED);
			tent->owner = targ;
			tent->s.owner = targ->s.number; // the cgame starts the stunned view for this client only (it reads s.owner)
		}
		// (Jace 2026-11-04) the stun hit still does its damage (the 5 - 25 above): it returned here, so the DEMP2,
		// the charged pistol and the seeker did no damage at all to a character
		if (damage <= 0)
		{
			return;
		}
	}

	if (targ->flags & FL_DMG_BY_SABER_ONLY && mod != MOD_SABER)
	{
		//saber-only damage
		return;
	}

	if (targ->flags & FL_DINDJARIN
		&& mod != MOD_SABER
		&& mod != MOD_REPEATER_ALT
		&& mod != MOD_FLECHETTE_ALT_SPLASH
		&& mod != MOD_ROCKET
		&& mod != MOD_ROCKET_SPLASH
		&& mod != MOD_CONC_ALT
		&& mod != MOD_THERMAL
		&& mod != MOD_THERMAL_SPLASH
		&& mod != MOD_DEMP2
		&& mod != MOD_DEMP2_ALT
		&& mod != MOD_DET_PACK_SPLASH
		&& mod != MOD_TRIP_MINE_SPLASH
		&& mod != MOD_FORCE_LIGHTNING
		&& mod != MOD_FORCE_DARK
		&& mod != MOD_SEEKER
		&& mod != MOD_CONC)
	{
		if (damage < 10)
		{//ignore piddly little damage
			damage = 5;
		}
		else if (damage >= 10)
		{
			const int choice = Q_irand(0, 3);

			switch (choice)
			{
			case 0:
				damage = ceil(damage * 0.25f);
				break;
			case 1:
			default:
				damage = ceil(damage * 0.50f);
				break;
			case 2:
				damage = ceil(damage * 0.75f);
				break;
			case 3:
				damage = ceil(damage * 0.95f);
				break;
			}
		}
	}

	if (targ->client)
	{
		//don't take damage when in a walker, or fighter
		//unless the walker/fighter is dead!!! -rww
		if (targ->client->ps.clientNum < MAX_CLIENTS && targ->client->ps.m_iVehicleNum)
		{
			gentity_t* veh = &g_entities[targ->client->ps.m_iVehicleNum];
			if (veh->m_pVehicle && veh->health > 0)
			{
				if (veh->m_pVehicle->m_pVehicleInfo->type == VH_WALKER ||
					veh->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
				{
					if (!(dflags & DAMAGE_NO_PROTECTION))
					{
						return;
					}
				}
			}
		}
	}

	if (level.gametype == GT_SINGLE_PLAYER && !targ->client && targ->NPC_targetname && targ->NPC_targetname[0]
		&& (targ->flags & FL_BBRUSH || (targ->classname && !Q_stricmp("misc_model_breakable", targ->classname))))
	{
		// Missions, as SP (g_combat.cpp G_Damage): a breakable brush or model with an "NPC_targetname" can only be
		// destroyed by the one of that name. t3_stamp's crates and walls (135, most with 1 health) are the rancor's
		// ("beast") to smash - here a player broke them with anything, even by landing on one (DH 2026-12-13).
		if (!attacker || !attacker->targetname || Q_stricmp(targ->NPC_targetname, attacker->targetname) != 0)
		{
			return;
		}
	}

	if (targ->flags & FL_DMG_BY_HEAVY_WEAP_ONLY)
	{
		//only take damage from explosives and such
		if (mod != MOD_REPEATER_ALT &&
			mod != MOD_ROCKET &&
			mod != MOD_FLECHETTE_ALT_SPLASH &&
			mod != MOD_ROCKET_HOMING &&
			mod != MOD_THERMAL &&
			mod != MOD_THERMAL_SPLASH &&
			mod != MOD_TRIP_MINE_SPLASH &&
			mod != MOD_TIMED_MINE_SPLASH &&
			mod != MOD_DET_PACK_SPLASH &&
			mod != MOD_VEHICLE &&
			mod != MOD_CONC &&
			mod != MOD_CONC_ALT &&
			mod != MOD_SABER &&
			mod != MOD_TURBLAST &&
			mod != MOD_TARGET_LASER &&
			mod != MOD_SUICIDE &&
			mod != MOD_FALLING &&
			mod != MOD_CRUSH &&
			mod != MOD_TELEFRAG &&
			mod != MOD_COLLISION &&
			mod != MOD_VEH_EXPLOSION &&
			mod != MOD_TRIGGER_HURT)
		{
			if (mod != MOD_MELEE || !G_HeavyMelee(attacker))
			{
				//let classes with heavy melee ability damage heavy wpn dmg doors with fists
				return;
			}
		}
	}

	// (Missions, 2026-12-10: not there - SP has no such rule. kejim_post's computer columns are breakables whose
	//  "paintarget" switches their shield on when they are hit; with the pistol of the mission's start nothing happened.)
	if (targ->flags & FL_BBRUSH && level.gametype != GT_SINGLE_PLAYER)
	{
		if (mod == MOD_DEMP2 ||
			mod == MOD_DEMP2_ALT ||
			mod == MOD_BRYAR_PISTOL ||
			mod == MOD_BRYAR_PISTOL_ALT ||
			mod == MOD_MELEE)
		{
			//these don't damage bbrushes.. ever
			if (mod != MOD_MELEE || !G_HeavyMelee(attacker))
			{
				//let classes with heavy melee ability damage breakable brushes with fists
				return;
			}
		}
	}

	if (targ && targ->client && targ->client->pers.botclass == BCLASS_VADER) // Vader takes half fire damage
	{
		if (mod == MOD_BURNING || mod == MOD_LAVA)
		{
			damage = ceil(damage * 0.50f);
		}
	}

	if (targ && targ->client && targ->client->NPC_class == CLASS_HAZARD_TROOPER && mod == MOD_SABER && damage > 0
		&& !(dflags & DAMAGE_NO_PROTECTION))
	{
		damage /= 10;
	}

	if (targ && targ->client && targ->client->ps.duelInProgress)
	{
		if (attacker && attacker->client && attacker->s.number != targ->client->ps.duelIndex)
		{
			return;
		}
		if (attacker && attacker->client && mod != MOD_SABER)
		{
			return;
		}
	}
	if (attacker && attacker->client && attacker->client->ps.duelInProgress)
	{
		if (targ && targ->client && targ->s.number != attacker->client->ps.duelIndex)
		{
			return;
		}
		if (targ && targ->client && mod != MOD_SABER)
		{
			return;
		}
	}

	if (!(dflags & DAMAGE_NO_PROTECTION))
	{
		//rage overridden by no_protection
		if (targ && targ->client && targ->client->ps.fd.forcePowersActive & 1 << FP_RAGE)
		{
			damage *= 0.5;
		}
	}

	if (targ && targ->client && targ->client->ps.powerups[PW_SPHERESHIELDED])
	{
		return;
	}

	if (dflags & DAMAGE_NO_DAMAGE)
	{
		damage = 0;
	}

	// the intermission has already been qualified for, so don't
	// allow any extra scoring
	if (level.intermissionQueued)
	{
		return;
	}
	if (!inflictor)
	{
		inflictor = &g_entities[ENTITYNUM_WORLD];
	}
	if (!attacker)
	{
		attacker = &g_entities[ENTITYNUM_WORLD];
	}

	// shootable doors / buttons don't actually have any health

	//if genericValue4 == 1 then it's glass or a breakable and those do have health
	if (targ->s.eType == ET_MOVER && targ->genericValue4 != 1)
	{
		if (targ->use && targ->moverState == MOVER_POS1)
		{
			GlobalUse(targ, inflictor, attacker);
		}
		return;
	}
	// reduce damage by the attacker's handicap value
	// unless they are rocket jumping
	if (attacker->client
		&& attacker != targ
		&& attacker->s.eType == ET_PLAYER
		&& level.gametype != GT_SIEGE)
	{
		int max = 0;
		max = attacker->client->ps.stats[STAT_MAX_HEALTH];
		damage = damage * max / 100;
	}

	if (!(dflags & DAMAGE_NO_HIT_LOC) && !G_IsMission()) // (missions: SP's rules, below the armor)
	{
		//see if we should modify it by damage location
		if (targ->inuse && (targ->client || targ->s.eType == ET_NPC) &&
			attacker->inuse && (attacker->client || attacker->s.eType == ET_NPC))
		{
			//check for location based damage stuff.
			G_LocationBasedDamageModifier(targ, point, mod, dflags, &damage);
		}
	}

	// SP's AT-ST (an NPC of SP's class CLASS_ATST, e.g. "atst"; MP's own walkers are vehicles): the disruptor, also its
	// sniper shot, and the concussion rifle's alt fire do not hurt it (SP g_combat.cpp G_Damage)
	if (targ->client && targ->client->NPC_class == CLASS_ATST
		&& (mod == MOD_DISRUPTOR || mod == MOD_DISRUPTOR_SNIPER || mod == MOD_CONC_ALT))
	{
		return;
	}

	if (targ->client
		&& targ->client->NPC_class == CLASS_RANCOR
		&& (!attacker || !attacker->client || attacker->client->NPC_class != CLASS_RANCOR))
	{
		// I guess always do 10 points of damage...feel free to tweak as needed
		if (damage < 10)
		{
			//ignore piddly little damage
			damage = 0;
		}
		else if (damage >= 10)
		{
			damage = 10;
		}
	}
	else if (mod == MOD_SABER && targ->client
		&& (targ->client->NPC_class == CLASS_ATST || targ->client->NPC_class == CLASS_MARK1))
	{
		// as SP: a saber does at most 5 points of damage to an AT-ST or a Mark I droid. (Jace 2026-12-17) the Mark I up
		// to 25: at 5 a hit, with MP's one saber hit per victim every few frames, it was near unkillable with sabers
		const int saber_cap = targ->client->NPC_class == CLASS_MARK1 ? 25 : 5;
		if (damage > saber_cap)
		{
			damage = saber_cap;
		}
	}

	client = targ->client;

	if (client)
	{
		if (client->noclip)
		{
			return;
		}
	}

	if (!dir)
	{
		dflags |= DAMAGE_NO_KNOCKBACK;
	}
	else
	{
		VectorNormalize(dir);
	}

	knockback = damage;

	//Attempt to apply extra knockback
	if (dflags & DAMAGE_EXTRA_KNOCKBACK)
	{
		knockback *= 8;
	}

	if (knockback > 200)
	{
		knockback = 200;
	}

	if (targ->client &&
		(targ->client->ps.fd.forcePowersActive & (1 << FP_PROTECT)) &&
		targ->client->ps.fd.forcePowerLevel[FP_PROTECT] == FORCE_LEVEL_3)

	{
		//pretend there was no damage?
		knockback = 0;
	}
	else if (mod == MOD_CRUSH)
	{
		knockback = 0;
	}
	else if (targ->flags & FL_NO_KNOCKBACK)
	{
		knockback = 0;
	}
	else if (targ->NPC && targ->NPC->jumpState == JS_JUMPING)
	{
		knockback = 0;
	}
	else if (attacker->s.number >= MAX_CLIENTS //an NPC fired
		&& attacker->client
		&& targ->client //hit a client
		&& targ->client->playerTeam == attacker->client->playerTeam) //on same team
	{
		//crap, ignore knockback
		knockback = 0;
	}
	else if (dflags & DAMAGE_NO_KNOCKBACK)
	{
		knockback = 0;
	}
	else if (dflags & DAMAGE_LIGHNING_KNOCKBACK)
	{
		knockback *= 0.2;
		G_CheckLightningKnockdown(targ, attacker, new_dir, dflags, mod);
	}
	else if (mod == MOD_ROCKET || mod == MOD_ROCKET_SPLASH)
	{
		knockback *= 3.5;
	}

	// (2026-12-21) a shot marked DAMAGE_DEATH_KNOCKBACK does not push the living, as in SP: it pushes whoever it kills, below.
	// Every bolt shoved its target about and lifted it off the ground; in a kata the legs went into the jump and then stood
	// still while the arms went on with it, and he could not move until it was over. G_Missile_Impact does not hand the flags
	// of the missile on, so ask the missile too. Its blast (DAMAGE_RADIUS) still pushes, as in SP, and so does the hit of a
	// missile that explodes (rocket, concussion), but not out of a kata.
	qboolean no_push = qfalse;

	if (targ->client && targ->health > 0)
	{
		const qboolean missile = !(dflags & DAMAGE_RADIUS) && inflictor && !inflictor->client ? qtrue : qfalse;

		if (dflags & DAMAGE_DEATH_KNOCKBACK || missile && inflictor->dflags & DAMAGE_DEATH_KNOCKBACK)
		{
			no_push = !(missile && inflictor->splashDamage > 0)
				|| PM_SaberInKata(targ->client->ps.saberMove)
				|| PM_InKataAnim(targ->client->ps.torsoAnim)
				|| PM_InKataAnim(targ->client->ps.legsAnim) ? qtrue : qfalse;
		}
	}

	if (knockback && targ->client && !no_push)
	{
		vec3_t kvel = { 0 };
		float mass = 0.0f;

		mass = 200;

		if (mod == MOD_SABER)
		{
			float saber_knockback_scale = g_saberDmgVelocityScale.value;
			if (dflags & DAMAGE_SABER_KNOCKBACK1 || dflags & DAMAGE_SABER_KNOCKBACK2)
			{
				//saber does knockback, scale it by the right number
				if (!saber_knockback_scale)
				{
					saber_knockback_scale = 1.0f;
				}
				if (attacker
					&& attacker->client)
				{
					if (dflags & DAMAGE_SABER_KNOCKBACK1)
					{
						if (attacker && attacker->client)
						{
							saber_knockback_scale *= attacker->client->saber[0].knockbackScale;
						}
					}
					if (dflags & DAMAGE_SABER_KNOCKBACK1_B2)
					{
						if (attacker && attacker->client)
						{
							saber_knockback_scale *= attacker->client->saber[0].knockbackScale2;
						}
					}
					if (dflags & DAMAGE_SABER_KNOCKBACK2)
					{
						if (attacker && attacker->client)
						{
							saber_knockback_scale *= attacker->client->saber[1].knockbackScale;
						}
					}
					if (dflags & DAMAGE_SABER_KNOCKBACK2_B2)
					{
						if (attacker && attacker->client)
						{
							saber_knockback_scale *= attacker->client->saber[1].knockbackScale2;
						}
					}
				}
			}
			VectorScale(dir, g_knockback.value * (float)knockback / mass * saber_knockback_scale, kvel);
		}
		else
		{
			VectorScale(dir, g_knockback.value * (float)knockback / mass, kvel);
			G_CheckKnockdown(targ, attacker, new_dir, dflags, mod);
		}
		VectorAdd(targ->client->ps.velocity, kvel, targ->client->ps.velocity);

		if (attacker && attacker->client && attacker != targ)
		{
			float dur = 5000;
			float dur2 = 100;
			if (targ->client && targ->s.eType == ET_NPC && targ->s.NPC_class == CLASS_VEHICLE)
			{
				dur = 25000;
				dur2 = 25000;
			}
			targ->client->ps.otherKiller = attacker->s.number;
			targ->client->ps.otherKillerTime = level.time + dur;
			targ->client->ps.otherKillerDebounceTime = level.time + dur2;
		}
		// set the timer so that the other client can't cancel
		// out the movement immediately
		if (!targ->client->ps.pm_time && (g_saberDmgVelocityScale.integer || mod != MOD_SABER || dflags &
			DAMAGE_SABER_KNOCKBACK1 || dflags & DAMAGE_SABER_KNOCKBACK2 || dflags & DAMAGE_SABER_KNOCKBACK1_B2 || dflags
			& DAMAGE_SABER_KNOCKBACK2_B2))
		{
			int t = 0;

			t = knockback = 0;
			if (t < 50)
			{
				t = 50;
			}
			if (t > 200)
			{
				t = 50;
			}
			targ->client->ps.pm_time = t;
			targ->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
		}
	}
	else if (targ->client && targ->s.eType == ET_NPC && targ->s.NPC_class == CLASS_VEHICLE && attacker != targ)
	{
		targ->client->ps.otherKiller = attacker->s.number;
		targ->client->ps.otherKillerTime = level.time + 25000;
		targ->client->ps.otherKillerDebounceTime = level.time + 25000;
	}
	else if (knockback && targ->client && attacker && attacker->client && attacker != targ)
	{
		// not pushed, but shot: a fall in the next seconds is still his
		targ->client->ps.otherKiller = attacker->s.number;
		targ->client->ps.otherKillerTime = level.time + 5000;
		targ->client->ps.otherKillerDebounceTime = level.time + 100;
	}

	if ((g_jediVmerc.integer || level.gametype == GT_SIEGE)
		&& client)
	{
		//less explosive damage for jedi, more saber damage for non-jedi
		if (client->ps.trueJedi
			|| level.gametype == GT_SIEGE && client->ps.weapon == WP_SABER)
		{
			//if the target is a trueJedi, reduce splash and explosive damage to 1/2
			switch (mod)
			{
			case MOD_REPEATER_ALT:
			case MOD_REPEATER_ALT_SPLASH:
			case MOD_DEMP2_ALT:
			case MOD_FLECHETTE_ALT_SPLASH:
			case MOD_ROCKET:
			case MOD_ROCKET_SPLASH:
			case MOD_ROCKET_HOMING:
			case MOD_ROCKET_HOMING_SPLASH:
			case MOD_THERMAL:
			case MOD_THERMAL_SPLASH:
			case MOD_TRIP_MINE_SPLASH:
			case MOD_TIMED_MINE_SPLASH:
			case MOD_DET_PACK_SPLASH:
				damage *= 0.75;
				break;
			default:;
			}
		}
		else if ((client->ps.trueNonJedi || level.gametype == GT_SIEGE && client->ps.weapon != WP_SABER)
			&& mod == MOD_SABER)
		{
			//if the target is a trueNonJedi, take more saber damage... combined with the 1.5 in the w_saber stuff, this is 6 times damage!
			if (damage < 100)
			{
				damage *= 4;
				if (damage > 100)
				{
					damage = 100;
				}
			}
		}
	}

	if (attacker->client && targ->client && level.gametype == GT_SIEGE &&
		targ->client->siegeClass != -1 && bgSiegeClasses[targ->client->siegeClass].classflags & 1 <<
		CFL_STRONGAGAINSTPHYSICAL)
	{
		//this class is flagged to take less damage from physical attacks.
		//For now I'm just decreasing against any client-based attack, this can be changed later I guess.
		damage *= 0.5;
	}

	// Galak's mech: shields absorb hits and prevent electrocution/DEMP; without shields it resists impacts
	// and takes quarter damage from explosives and saber strikes, as in SP.
	if (targ && targ->client && targ->client->NPC_class == CLASS_GALAKMECH && !(dflags & DAMAGE_NO_PROTECTION))
	{
		if (targ->client->ps.stats[STAT_ARMOR] > 0)
		{
			dflags &= ~DAMAGE_NO_ARMOR;
			if (mod == MOD_ELECTROCUTE || mod == MOD_DEMP2 || mod == MOD_DEMP2_ALT)
			{
				damage = 0;
			}
		}
		else
		{
			if (mod == MOD_MELEE || (mod == MOD_CRUSH && attacker && attacker->client))
			{
				return;
			}
			if ((dflags & DAMAGE_RADIUS)
				|| mod == MOD_REPEATER_ALT || mod == MOD_REPEATER_ALT_SPLASH
				|| mod == MOD_FLECHETTE_ALT_SPLASH
				|| mod == MOD_ROCKET || mod == MOD_ROCKET_SPLASH || mod == MOD_ROCKET_HOMING || mod == MOD_ROCKET_HOMING_SPLASH
				|| mod == MOD_CONC
				|| mod == MOD_THERMAL || mod == MOD_THERMAL_SPLASH
				|| mod == MOD_DET_PACK_SPLASH || mod == MOD_TRIP_MINE_SPLASH || mod == MOD_TIMED_MINE_SPLASH
				|| mod == MOD_SABER)
			{
				damage = (int)ceil((float)damage / 4.0f);
			}
		}
	}

	if (targ->s.eType == ET_NPC && targ->flags & FL_GODMODE)
	{
		// an NPC a script has made invincible (SET_INVINCIBLE): as in SP nothing gets through, not even damage that
		// asks for no protection (SP: "have god or undying on, so ignore no protection flag")
		dflags &= ~DAMAGE_NO_PROTECTION;
	}

	// check for completely getting out of the damage
	if ((targ->flags & FL_GODMODE || targ->client && targ->client->ps.powerups[PW_INVINCIBLE] > level.time)
		&& !(dflags & DAMAGE_NO_PROTECTION))
	{
		// if TF_NO_FRIENDLY_FIRE is set, don't do damage to the target
		// if the attacker was on the same team
		if (targ != attacker)
		{
			if (OnSameTeam(targ, attacker))
			{
				if (!g_friendlyFire.integer)
				{
					return;
				}
			}
			else if (attacker && attacker->inuse &&
				!attacker->client && attacker->activator &&
				targ != attacker->activator &&
				attacker->activator->inuse && attacker->activator->client)
			{
				//emplaced guns don't hurt teammates of user
				if (OnSameTeam(targ, attacker->activator))
				{
					if (!g_friendlyFire.integer)
					{
						return;
					}
				}
			}
			else if (targ->inuse && targ->client &&
				level.gametype >= GT_TEAM &&
				attacker->s.number >= MAX_CLIENTS &&
				attacker->alliedTeam &&
				targ->client->sess.sessionTeam == attacker->alliedTeam &&
				!g_friendlyFire.integer)
			{
				//things allied with my team shouldn't hurt me.. I guess
				return;
			}
		}

		if (level.gametype == GT_JEDIMASTER && !g_friendlyFire.integer &&
			targ && targ->client && attacker && attacker->client &&
			targ != attacker && !targ->client->ps.isJediMaster && !attacker->client->ps.isJediMaster &&
			G_ThereIsAMaster())
		{
			return;
		}

		if (targ->s.number >= MAX_CLIENTS && targ->client
			&& targ->s.shouldtarget && targ->s.teamowner &&
			attacker && attacker->inuse && attacker->client && targ->s.owner >= 0 && targ->s.owner < MAX_CLIENTS)
		{
			gentity_t* targown = &g_entities[targ->s.owner];

			if (targown && targown->inuse && targown->client && OnSameTeam(targown, attacker))
			{
				if (!g_friendlyFire.integer)
				{
					return;
				}
			}
		}

		// check for godmode (NPCs too, as in SP: only scripts and the AI give it to them. It used to leave NPCs out, so
		// a script's SET_INVINCIBLE never protected one)
		if (targ->flags & FL_GODMODE)
		{
			return;
		}

		if (targ && targ->client && targ->client->ps.eFlags & EF_INVULNERABLE &&
			attacker && attacker->client && targ != attacker)
		{
			if (targ->client->invulnerableTimer <= level.time)
			{
				targ->client->ps.eFlags &= ~EF_INVULNERABLE;
			}
			else
			{
				return;
			}
		}
	}

	//NOTE: non-client objects hitting clients (and clients hitting clients) purposely doesn't obey this team no dmg (for emplaced guns)
	if (attacker && !targ->client)
	{
		//attacker hit a non-client
		if (G_SiegeMissionRules() && // SJE (2026-10-16): objectives a team can't damage, also in Team FFA missions
			!g_ff_objectives.integer)
		{
			//in siege mode (and...?)
			if (targ->teamnodmg)
			{
				//targ shouldn't take damage from a certain team
				if (attacker->client)
				{
					//a client hit a non-client object
					if (targ->teamnodmg == attacker->client->sess.sessionTeam)
					{
						return;
					}
				}
				else if (attacker->teamnodmg)
				{
					//a non-client hit a non-client object
					//FIXME: maybe check alliedTeam instead?
					if (targ->teamnodmg == attacker->teamnodmg)
					{
						if (attacker->activator &&
							attacker->activator->inuse &&
							attacker->activator->s.number < MAX_CLIENTS &&
							attacker->activator->client &&
							attacker->activator->client->sess.sessionTeam != targ->teamnodmg)
						{
							//uh, let them damage it I guess.
						}
						else
						{
							return;
						}
					}
				}
			}
		}
	}
	// battle suit protects from all radius damage (but takes knockback)
	// and protects 50% against all damage
	// Not in a mission (the team, 2026-12-13): every shield pickup turns the suit on for good (g_items.c Pickup_Armor,
	// "make sure that the shield effect is on"), so a player who ever took a shield got no damage from any explosion,
	// grenade, rocket or fire trap and half of everything else. SP has no suit; the other game types keep the rule.
	if (client && client->ps.powerups[PW_BATTLESUIT] && level.gametype != GT_SINGLE_PLAYER)
	{
		G_AddEvent(targ, EV_POWERUP_BATTLESUIT, 0);
		// A map's falling death is no fall onto the ground: a trigger_hurt that kills as MOD_FALLING (an SP map's pit in a
		// mission, g_trigger.c hurt_touch_sp) kills with the suit on too. Every shield pickup turns the suit on for good
		// (g_items.c Pickup_Armor), so a player with any shield left fell into bespin_undercity's and t2_dpred's pits and
		// stood at the bottom, alive and stuck (the team, 2026-12-13).
		const qboolean deathPit = mod == MOD_FALLING && attacker && !attacker->client && attacker->classname
			&& (!Q_stricmp(attacker->classname, "trigger_hurt")
				|| !Q_stricmp(attacker->classname, "target_kill")) ? qtrue : qfalse; // (ns_hideout's pit)
		if (!deathPit && (dflags & DAMAGE_RADIUS || mod == MOD_FALLING))
		{
			return;
		}
		damage *= 0.5;
	}

	// add to the attacker's hit counter (if the target isn't a general entity like a proxy mine)
	if (attacker->client && targ != attacker && targ->health > 0
		&& targ->s.eType != ET_MISSILE
		&& targ->s.eType != ET_GENERAL
		&& client)
	{
		if (OnSameTeam(targ, attacker))
		{
			attacker->client->ps.persistant[PERS_HITS]--;
		}
		else
		{
			attacker->client->ps.persistant[PERS_HITS]++;
		}
		attacker->client->ps.persistant[PERS_ATTACKEE_ARMOR] = targ->health << 8 | client->ps.stats[STAT_ARMOR];
	}

	// always give half damage if hurting self... but not in siege.  Heavy weapons need a counter.
	// calculated after knockback, so rocket jumping works
	if (targ == attacker && !(dflags & DAMAGE_NO_SELF_PROTECTION))
	{
		if (level.gametype == GT_SIEGE)
		{
			damage *= 1.5;
		}
		else
		{
			damage *= 0.5;
		}
	}

	if (damage < 1)
	{
		damage = 1;
	}
	//store the attacker as the potential killer in case we die by other means
	if (targ->client && attacker && attacker != targ)
	{
		if (targ->s.eType == ET_NPC && targ->s.NPC_class == CLASS_VEHICLE)
		{
			//vehicle
			G_ApplyVehicleOtherKiller(targ, inflictor, attacker, mod, qfalse);
		}
		else
		{
			//other client
			targ->client->ps.otherKiller = attacker->s.number;
			targ->client->ps.otherKillerTime = level.time + 5000;
			targ->client->ps.otherKillerDebounceTime = level.time + 100;
			targ->client->otherKillerMOD = mod;
			targ->client->otherKillerVehWeapon = 0;
			targ->client->otherKillerWeaponType = WP_NONE;
		}
	}
	take = damage;

	// save some from armor
	asave = CheckArmor(targ, take, dflags, mod);

	if (asave)
	{
		shield_absorbed = asave;
	}

	take -= asave;
	if (targ->client)
	{
		//update vehicle shields and armor, check for explode
		if (targ->client->NPC_class == CLASS_VEHICLE &&
			targ->m_pVehicle)
		{
			//FIXME: should be in its own function in g_vehicles.c now, too big to be here
			int surface = -1;
			if (attacker)
			{
				//so we know the last guy who shot at us
				targ->enemy = attacker;
			}

			if (targ->m_pVehicle->m_pVehicleInfo->type == VH_ANIMAL)
			{
				//((CVehicleNPC *)targ->NPC)->m_ulFlags |= CVehicleNPC::VEH_BUCKING;
			}

			targ->m_pVehicle->m_iShields = targ->client->ps.stats[STAT_ARMOR];
			G_VehUpdateShields(targ);
			targ->m_pVehicle->m_iArmor -= take;
			if (targ->m_pVehicle->m_iArmor <= 0)
			{
				targ->s.eFlags |= EF_DEAD;
				targ->client->ps.eFlags |= EF_DEAD;
				targ->m_pVehicle->m_iArmor = 0;
			}
			if (targ->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
			{
				//get the last surf that was hit
				if (targ->client && targ->client->g2LastSurfaceTime == level.time)
				{
					char hit_surface[MAX_QPATH] = { 0 };

					trap->G2API_GetSurfaceName(targ->ghoul2, targ->client->g2LastSurfaceHit, 0, hit_surface);

					if (hit_surface[0])
					{
						surface = G_ShipSurfaceForSurfName(&hit_surface[0]);

						if (take && surface > 0)
						{
							//hit a certain part of the ship
							int death_point = 0;

							targ->locationDamage[surface] += take;

							switch (surface)
							{
							case SHIPSURF_FRONT:
								death_point = targ->m_pVehicle->m_pVehicleInfo->health_front;
								break;
							case SHIPSURF_BACK:
								death_point = targ->m_pVehicle->m_pVehicleInfo->health_back;
								break;
							case SHIPSURF_RIGHT:
								death_point = targ->m_pVehicle->m_pVehicleInfo->health_right;
								break;
							case SHIPSURF_LEFT:
								death_point = targ->m_pVehicle->m_pVehicleInfo->health_left;
								break;
							default:
								break;
							}

							//presume 0 means it wasn't set and so it should never die.
							if (death_point)
							{
								if (targ->locationDamage[surface] >= death_point)
								{
									//this area of the ship is now dead
									qboolean wasDying = targ->m_pVehicle->m_iRemovedSurfaces != 0;
									if (G_FlyVehicleDestroySurface(targ, surface))
									{
										//actually took off a surface
										G_VehicleSetDamageLocFlags(targ, surface, death_point);
										if (!wasDying)
										{
											//always take credit for kill if they were healthy before
											targ->client->ps.otherKillerDebounceTime = 0;
										}
										G_ApplyVehicleOtherKiller(targ, inflictor, attacker, mod, qtrue);
									}
								}
								else
								{
									G_VehicleSetDamageLocFlags(targ, surface, death_point);
								}
							}
						}
					}
				}
			}
			if (targ->m_pVehicle->m_pVehicleInfo->type != VH_ANIMAL)
			{
				if (attacker
					&& targ != attacker
					&& point
					&& !VectorCompare(targ->client->ps.origin, point)
					&& targ->m_pVehicle->m_LandTrace.fraction >= 1.0f)
				{
					//just took a hit, knock us around
					vec3_t v_up = { 0 }, impact_dir = { 0 };
					float impact_strength = damage / 200.0f * 10.0f;
					float dot = 0.0f;
					if (impact_strength > 10.0f)
					{
						impact_strength = 10.0f;
					}
					//pitch or roll us based on where we were hit
					AngleVectors(targ->m_pVehicle->m_vOrientation, NULL, NULL, v_up);
					VectorSubtract(point, targ->r.currentOrigin, impact_dir);
					VectorNormalize(impact_dir);
					if (surface <= 0)
					{
						//no surf guess where we were hit, then
						vec3_t v_fwd = { 0 }, v_right = { 0 };
						AngleVectors(targ->m_pVehicle->m_vOrientation, v_fwd, v_right, v_up);
						dot = DotProduct(v_right, impact_dir);
						if (dot > 0.4f)
						{
							surface = SHIPSURF_RIGHT;
						}
						else if (dot < -0.4f)
						{
							surface = SHIPSURF_LEFT;
						}
						else
						{
							dot = DotProduct(v_fwd, impact_dir);
							if (dot > 0.0f)
							{
								surface = SHIPSURF_FRONT;
							}
							else
							{
								surface = SHIPSURF_BACK;
							}
						}
					}
					switch (surface)
					{
					case SHIPSURF_FRONT:
						dot = DotProduct(v_up, impact_dir);
						if (dot > 0)
						{
							targ->m_pVehicle->m_vOrientation[PITCH] += impact_strength;
						}
						else
						{
							targ->m_pVehicle->m_vOrientation[PITCH] -= impact_strength;
						}
						break;
					case SHIPSURF_BACK:
						dot = DotProduct(v_up, impact_dir);
						if (dot > 0)
						{
							targ->m_pVehicle->m_vOrientation[PITCH] -= impact_strength;
						}
						else
						{
							targ->m_pVehicle->m_vOrientation[PITCH] += impact_strength;
						}
						break;
					case SHIPSURF_RIGHT:
						dot = DotProduct(v_up, impact_dir);
						if (dot > 0)
						{
							targ->m_pVehicle->m_vOrientation[ROLL] -= impact_strength;
						}
						else
						{
							targ->m_pVehicle->m_vOrientation[ROLL] += impact_strength;
						}
						break;
					case SHIPSURF_LEFT:
						dot = DotProduct(v_up, impact_dir);
						if (dot > 0)
						{
							targ->m_pVehicle->m_vOrientation[ROLL] += impact_strength;
						}
						else
						{
							targ->m_pVehicle->m_vOrientation[ROLL] -= impact_strength;
						}
						break;
					default:;
					}
				}
			}
		}
	}

	if (targ->NPC && client && (mod == MOD_DEMP2 || mod == MOD_DEMP2_ALT))
	{
		//NPCs get stunned by demps
		if (client->NPC_class == CLASS_SABER_DROID ||
			client->NPC_class == CLASS_ASSASSIN_DROID ||
			client->NPC_class == CLASS_GONK ||
			client->NPC_class == CLASS_MOUSE ||
			client->NPC_class == CLASS_PROBE ||
			client->NPC_class == CLASS_PROTOCOL ||
			client->NPC_class == CLASS_R2D2 ||
			client->NPC_class == CLASS_R5D2 ||
			client->NPC_class == CLASS_SEEKER ||
			client->NPC_class == CLASS_INTERROGATOR)
		{
			//these NPC_types take way more damage from demps
			take *= 7;
		}
		TIMER_Set(targ, "DEMP2_StunTime", Q_irand(1000, 2000));
	}
	if (mod == MOD_DEMP2 || mod == MOD_DEMP2_ALT)
	{
		if (client)
		{
			if (client->NPC_class == CLASS_VEHICLE
				&& targ->m_pVehicle
				&& targ->m_pVehicle->m_pVehicleInfo
				&& targ->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
			{
				//all damage goes into the disruption of shields and systems
				take = 0;
			}
			else
			{
				if (client->jetPackOn)
				{
					//disable jetpack temporarily
					Jetpack_Off(targ);
					client->jetPackToggleTime = level.time + Q_irand(3000, 10000);
				}

				if (Boba_Class(targ))
				{
					// DEMP2 also disables npc jetpack
					Boba_FlyStop(targ);
				}

				if (client->pers.botclass == BCLASS_BOBAFETT
					|| client->pers.botclass == BCLASS_ROCKETTROOPER
					|| client->pers.botclass == BCLASS_MANDOLORIAN
					|| client->pers.botclass == BCLASS_MANDOLORIAN1
					|| client->pers.botclass == BCLASS_MANDOLORIAN2)
				{
					// DEMP2 also disables npc jetpack
					Boba_FlyStop(targ);
				}

				if (client->botclass == BCLASS_PROTOCOL || client->botclass == BCLASS_SEEKER ||
					client->botclass == BCLASS_R2D2 || client->botclass == BCLASS_R5D2 ||
					client->botclass == BCLASS_MOUSE || client->botclass == BCLASS_GONK)
				{
					// DEMP2 does more damage to these guys.
					take *= 2;
				}
				else if (client->botclass == BCLASS_PROBE || client->botclass == BCLASS_INTERROGATOR ||
					client->botclass == BCLASS_MARK1 || client->botclass == BCLASS_MARK2 ||
					client->botclass == BCLASS_SENTRY || client->botclass == BCLASS_SBD ||
					client->botclass == BCLASS_BATTLEDROID || client->botclass == BCLASS_DROIDEKA)
				{
					// DEMP2 does way more damage to these guys.
					take *= 5;
				}
				else if (client->NPC_class == CLASS_PROTOCOL || client->NPC_class == CLASS_SEEKER ||
					client->NPC_class == CLASS_R2D2 || client->NPC_class == CLASS_R5D2 ||
					client->NPC_class == CLASS_MOUSE || client->NPC_class == CLASS_GONK)
				{
					// DEMP2 does more damage to these guys.
					take *= 2;
				}
				else if (client->NPC_class == CLASS_PROBE || client->NPC_class == CLASS_INTERROGATOR ||
					client->NPC_class == CLASS_MARK1 || client->NPC_class == CLASS_MARK2 ||
					client->NPC_class == CLASS_SENTRY || client->NPC_class == CLASS_ATST)
				{
					// DEMP2 does way more damage to these guys.
					take *= 5;
				}
				else
				{
					if (take > 0)
					{
						take /= 3;
						if (take < 1)
						{
							take = 1;
						}
					}
				}
			}
		}
	}

	if ((mod == MOD_SLIME || mod == MOD_LAVA) && targ->client)
	{
		// Hazard Troopers Don't Mind Acid Rain
		if (targ->client->NPC_class == CLASS_HAZARD_TROOPER && !(dflags & DAMAGE_NO_PROTECTION))
		{
			take = 0;
		}

		// acid rain (MOD_SLIME while standing outside): the SP fizz effect and the acid pain timer are done by
		// G_WeatherDamageCheck in g_weather.c, which deals the damage (as MD9, 2026-12-11). Doing them here would also fizz
		// liquid slime damage.
	}

	if (G_IsMission())
	{
		take = G_MissionBodyPartDamage(targ, inflictor, point, dflags, mod, take);
	}

	if (g_debugDamage.integer)
	{
		trap->Print("%i: client:%i health:%i damage:%i armor:%i\n", level.time, targ->s.number, targ->health, take,
			asave);
	}

	// add to the damage inflicted on a player this frame
	// the total will be turned into screen blends and view angle kicks
	// at the end of the frame
	if (client)
	{
		if (attacker)
		{
			client->ps.persistant[PERS_ATTACKER] = attacker->s.number;
		}
		else
		{
			client->ps.persistant[PERS_ATTACKER] = ENTITYNUM_WORLD;
		}
		client->damage_armor += asave;
		client->damage_blood += take;
		client->damage_knockback += knockback;
		if (dir)
		{
			VectorCopy(dir, client->damage_from);
			client->damage_fromWorld = qfalse;
		}
		else
		{
			VectorCopy(targ->r.currentOrigin, client->damage_from);
			client->damage_fromWorld = qtrue;
		}

		if (attacker && attacker->client)
		{
			bot_damage_notification(client, attacker);
		}
		else if (inflictor && inflictor->client)
		{
			bot_damage_notification(client, inflictor);
		}
	}

	// See if it's the player hurting the enemy flag carrier
	if (level.gametype == GT_CTF || level.gametype == GT_CTY)
	{
		Team_CheckHurtCarrier(targ, attacker);
	}

	if (targ->client && g_standard_humanoid(targ))
	{
		// set the last client who damaged the target
		targ->client->lasthurt_client = attacker->s.number;
		targ->client->lasthurt_mod = mod;
		// Modify the damage for location damage. 2026-11-10: this block never ran in MP (g_standard_humanoid was always
		// false, g_client.c), so MP damage was tuned without it: g_spLocationDamage 1 turns on the SP multipliers (on top of g_locationBasedDamage)
		// (2026-12-23) missions: always, with SP's present factors and exceptions (G_MissionHeightDamage)
		if ((G_IsMission() ? !G_MissionNoHeightDamage(targ) : g_spLocationDamage.integer)
			&& point && targ && targ->health > 0 && attacker && take)
		{
			take = G_LocationDamage(point, targ, take);
		}
		else if (!g_spLocationDamage.integer)
		{
			targ->client->lasthurt_location = LOCATION_NONE;
		}
		else
		{
			targ->client->lasthurt_location = LOCATION_NONE;
		}
	}

	int gun_shot = GUN_SHOT_NONE;

	// SJE: point can be NULL (e.g. G_KillBox telefrag damage) - the head shot code below reads point[2] (SP already guards this)
	if (g_gundismemberment.integer > 0 && G_IsGunMOD(mod) && point && targ->client && attacker->client && targ->health > 0 && g_standard_humanoid(targ))
	{
		//do head shots: the SP list, for the weapons MP has; a pistol takes an arm or a hand at the most
		const qboolean pistol_shot = G_IsPistolWeapon(inflictor->s.weapon);
		if (pistol_shot || G_IsGunShotWeapon(inflictor->s.weapon))
		{
			float z_rel = 0.0f;
			int height = 0;
			float z_ratio = 0.0f;
			float targ_maxs2 = 0.0f;
			targ_maxs2 = targ->r.maxs[2];
			// handling crouching
			if (targ->client->ps.pm_flags & PMF_DUCKED)
			{
				height = (fabs(targ->r.mins[2]) + targ_maxs2) * 0.75;
			}
			else
			{
				height = fabs(targ->r.mins[2]) + targ_maxs2;
			}
			// project the z component of point
			// onto the z component of the model's origin
			// this results in the z component from the origin at 0
			z_rel = point[2] - targ->r.currentOrigin[2] + fabs(targ->r.mins[2]);
			z_ratio = z_rel / height;

			// gun_shot is only used by player_die, so it only cuts when this shot kills. The old "only below 25% health
			// before the shot" rule stopped every one-shot kill from cutting (2026-11-09).
			if (pistol_shot)
			{
				gun_shot = GUN_SHOT_ARMS;
			}
			else if (z_ratio > 0.90f)
			{
				gun_shot = GUN_SHOT_HEAD;
			}
			else
			{
				gun_shot = GUN_SHOT_BODY;
			}
		}
	}

	if (!(dflags & DAMAGE_NO_PROTECTION))
	{
		//protect overridden by no_protection
		if (take && targ->client && targ->client->ps.fd.forcePowersActive & 1 << FP_PROTECT)
		{
			if (targ->client->ps.fd.forcePower)
			{
				float hamt = 0;
				float famt = 0;
				int subamt = 0;
				int maxtake = take;

				if (targ->client->forcePowerSoundDebounce < level.time)
				{
					G_PreDefSound(targ->client->ps.origin, PDSOUND_PROTECTHIT);
					targ->client->forcePowerSoundDebounce = level.time + 400;
				}

				if (targ->client->ps.fd.forcePowerLevel[FP_PROTECT] == FORCE_LEVEL_1)
				{
					famt = 1;
					hamt = 0.40f;

					if (maxtake > 100)
					{
						maxtake = 100;
					}
				}
				else if (targ->client->ps.fd.forcePowerLevel[FP_PROTECT] == FORCE_LEVEL_2)
				{
					famt = 0.5f;
					hamt = 0.60f;

					if (maxtake > 200)
					{
						maxtake = 200;
					}
				}
				else if (targ->client->ps.fd.forcePowerLevel[FP_PROTECT] == FORCE_LEVEL_3)
				{
					famt = 0.25f;
					hamt = 0.80f;

					if (maxtake > 400)
					{
						maxtake = 400;
					}
				}

				if (!targ->client->ps.powerups[PW_FORCE_BOON])
				{
					targ->client->ps.fd.forcePower -= maxtake * famt;
				}
				else
				{
					targ->client->ps.fd.forcePower -= maxtake * famt / 2;
				}
				subamt = maxtake * hamt + (take - maxtake);
				if (targ->client->ps.fd.forcePower < 0)
				{
					subamt += targ->client->ps.fd.forcePower;
					targ->client->ps.fd.forcePower = 0;
				}
				if (subamt)
				{
					take -= subamt;

					if (take < 0)
					{
						take = 0;
					}
				}
			}
		}
	}

	if (shield_absorbed && inflictor->s.weapon == WP_DISRUPTOR)
	{
		if (targ->client && targ->s.weapon != WP_SABER)
		{
			gentity_t* ev_ent = NULL;
			// Send off an event to show a shield shell on the player, pointing in the right direction.
			ev_ent = G_TempEntity(targ->r.currentOrigin, EV_SHIELD_HIT);
			ev_ent->s.otherEntityNum = targ->s.number;
			ev_ent->s.eventParm = DirToByte(dir);
			ev_ent->s.time2 = shield_absorbed;
		}
	}

	// do the damage
	if (take)
	{
		if (targ->client && targ->s.number < MAX_CLIENTS &&
			(mod == MOD_DEMP2 || mod == MOD_DEMP2_ALT))
		{
			//uh.. shock them or something. what the hell, I don't know.
			if (targ->client->ps.weaponTime <= 0)
			{
				//yeah, we were supposed to be beta a week ago, I don't feel like
				//breaking the game so I'm gonna be safe and only do this only
				//if your weapon is not busy
				targ->client->ps.weaponTime = 2000;
				targ->client->ps.electrifyTime = level.time + 2000;
				if (targ->client->ps.weaponstate == WEAPON_CHARGING ||
					targ->client->ps.weaponstate == WEAPON_CHARGING_ALT)
				{
					targ->client->ps.weaponstate = WEAPON_READY;
				}
			}
		}

		if (!(dflags & DAMAGE_NO_PROTECTION))
		{
			//rage overridden by no_protection
			if (targ->client && targ->client->ps.fd.forcePowersActive & 1 << FP_RAGE && (inflictor->client || attacker->
				client))
			{
				take /= targ->client->ps.fd.forcePowerLevel[FP_RAGE] + 1;
			}
		}

		if (targ->client && targ->health > 0 && attacker && attacker->client && mod != MOD_FORCE_LIGHTNING)
		{
			//targ is creature and attacker is creature
			if (take > targ->health)
			{
				//damage is greated than target's health, only give experience for damage used to kill victim
				if (PM_SaberInNonIdleDamageMove(&attacker->client->ps, attacker->localAnimIndex))
				{
					//self is attacking
					AddFatigueHurtBonusMax(attacker, targ, mod);
				}
			}
			else
			{
				if (PM_SaberInNonIdleDamageMove(&attacker->client->ps, attacker->localAnimIndex))
				{
					//self is attacking
					AddFatigueHurtBonus(attacker, targ, mod);
				}
			}
		}

		// burning (w_saber.c): flame damage sets a character on fire - any MOD_BURNING except the fire's own ticks,
		// which come from the burning character itself (inflictor == targ)
		if (take > 0 && mod == MOD_BURNING && inflictor != targ && targ->client && targ->health > 0)
		{
			G_SetOnFire(targ, attacker);
		}
		// personal shields (2026-11-16, g_weapon.c): a worn shield takes gun / explosion damage first
		take = G_PersonalShieldAbsorb(targ, inflictor, mod, take, dflags, dir);

		// carbonite (2026-11-16, g_weapon.c): a "hitfreeze" gun (the carbonite rifle) freezes whoever it hurts
		if (take > 0 && inflictor && inflictor != targ && targ->client && targ->health > 0)
		{
			G_WeaponVariantHitFreeze(targ, inflictor);
		}

		if (take > 0 && targ->health > 0 && take >= targ->health && targ->client && targ->client->monsterHold)
		{
			if (!G_WampaHeldDeath(targ, attacker, mod, qfalse))
			{
				take = targ->health - 1;
			}
			else if (s_saberSliceHit.victim == targ->s.number)
			{
				s_saberSliceHit.victim = ENTITYNUM_NONE;
			}
		}

		const qboolean alive_before = targ->health > 0 ? qtrue : qfalse;	// (the death script below)
		targ->health = targ->health - take;

		if (targ->flags & FL_UNDYING)
		{
			//take damage down to 1, but never die
			if (targ->health < 1)
			{
				//trigger death script (this flag is normally used for NPC bosses who you want to lose, but not die onscreen before the script is run.
				G_ActivateBehavior(targ, BSET_DEATH);
				targ->health = 1;
			}
		}

		if (targ->client)
		{
			targ->client->ps.stats[STAT_HEALTH] = targ->health;
		}

		if (!(dflags & DAMAGE_NO_PROTECTION))
		{
			//rage overridden by no_protection
			if (targ->client && targ->client->ps.fd.forcePowersActive & 1 << FP_RAGE && (inflictor->client || attacker->
				client))
			{
				if (targ->health <= 0)
				{
					targ->health = 1;
				}
				if (targ->client->ps.stats[STAT_HEALTH] <= 0)
				{
					targ->client->ps.stats[STAT_HEALTH] = 1;
				}
			}
		}

		// Missions: a lethal hit puts a player down instead while a teammate is up (g_target.c G_MissionDownPlayer)
		if (targ->health <= 0 && targ->client && G_MissionDownPlayer(targ, mod))
		{
			targ->health = 1;
			targ->client->ps.stats[STAT_HEALTH] = 1;
		}

		// as SP (G_Damage "player look at enemy"): a player hit by an NPC, or hitting one, has it as his enemy - keeping a
		// saber user over a shooter, never one of his own team. NPCs read it: a civilian or a beaten trooper surrenders
		// when the one he fears is after HIM (NPC_CheckSurrender: enemy->enemy == NPC). MP set it only when a player's
		// saber deflected a shot. Players among themselves: no.
		if (targ->client && attacker && attacker->client && targ != attacker)
		{
			if (targ->s.number < MAX_CLIENTS && attacker->NPC)
			{
				if (!targ->enemy || targ->enemy->s.weapon != WP_SABER || attacker->s.weapon == WP_SABER)
				{
					if (attacker->enemy == targ || attacker->client->playerTeam != targ->client->playerTeam)
					{
						targ->enemy = attacker;
					}
				}
			}
			else if (attacker->s.number < MAX_CLIENTS && targ->NPC && !targ->NPC->timeOfDeath
				&& (mod == MOD_SABER || attacker->s.weapon != WP_SABER || !attacker->enemy || attacker->enemy->s.weapon != WP_SABER)
				&& targ->client->playerTeam != attacker->client->playerTeam)
			{
				attacker->enemy = targ;
			}
		}

		// as SP: an NPC who is surrendering (NPC_Surrender) goes down with one hit - not Boba Fett or Jango (SP also
		// leaves out its Mandalorian class, which MP does not have)
		if (targ->health > 0 && targ->NPC && targ->NPC->surrenderTime > level.time && targ->client
			&& targ->client->NPC_class != CLASS_BOBAFETT && targ->client->NPC_class != CLASS_JANGO
			&& targ->client->NPC_class != CLASS_JANGODUAL)
		{
			targ->health = 0;
			targ->client->ps.stats[STAT_HEALTH] = 0;
		}

		//We want to go ahead and set gPainHitLoc regardless of if we have a pain func,
		//so we can adjust the location damage too.
		if (targ->client && targ->ghoul2 && targ->client->g2LastSurfaceTime == level.time)
		{
			//We updated the hit surface this frame, so it's valid.
			char hit_surface[MAX_QPATH] = { 0 };

			trap->G2API_GetSurfaceName(targ->ghoul2, targ->client->g2LastSurfaceHit, 0, hit_surface);

			if (hit_surface[0])
			{
				G_GetHitLocFromSurfName(targ, hit_surface, &gPainHitLoc, point, dir, vec3_origin, mod);
			}
			else
			{
				gPainHitLoc = -1;
			}

			if (gPainHitLoc < HL_MAX && gPainHitLoc >= 0 && targ->locationDamage[gPainHitLoc] < Q3_INFINITE &&
				(targ->s.eType == ET_PLAYER || targ->s.NPC_class != CLASS_VEHICLE))
			{
				targ->locationDamage[gPainHitLoc] += take;

				if (g_armBreakage.integer && !targ->client->ps.brokenLimbs &&
					targ->client->ps.stats[STAT_HEALTH] > 0 && targ->health > 0 &&
					!(targ->s.eFlags & EF_DEAD))
				{
					//check for breakage
					if (targ->locationDamage[HL_ARM_RT] + targ->locationDamage[HL_HAND_RT] >= 80)
					{
						G_BreakArm(targ, BROKENLIMB_RARM);
					}
					else if (targ->locationDamage[HL_ARM_LT] + targ->locationDamage[HL_HAND_LT] >= 80)
					{
						G_BreakArm(targ, BROKENLIMB_LARM);
					}
				}
			}
		}
		else
		{
			gPainHitLoc = -1;
		}

		if (targ->maxHealth)
		{
			//if this is non-zero this guy should be updated his s.health to send to the client
			G_ScaleNetHealth(targ);
		}

		if (targ->health <= 0)
		{
			if (knockback && (no_push || !targ->client && dflags & DAMAGE_DEATH_KNOCKBACK))
			{
				//only do knockback on death
				if (mod == MOD_BLASTER)
				{
					//special case because this is shotgun-ish damage, we need to multiply the knockback
					knockback *= 8;
				}
				else if (mod == MOD_FLECHETTE || mod == MOD_BOWCASTER)
				{
					//special case because this is shotgun-ish damage, we need to multiply the knockback
					knockback *= 12;
				}
				else if (mod == MOD_CONC || mod == MOD_CONC_ALT)
				{
					//special case because this is shotgun-ish damage, we need to multiply the knockback
					knockback *= 16;
				}
				else
				{
					knockback *= 4;
				}
				G_ApplyKnockback(targ, new_dir, knockback);
			}
			if (client)
			{
				targ->flags |= FL_NO_KNOCKBACK;

				if (point)
				{
					VectorCopy(point, targ->pos1);
				}
				else
				{
					VectorCopy(targ->client->ps.origin, targ->pos1);
				}
			}
			else if (targ->s.eType == ET_NPC)
			{
				//g2animent
				VectorCopy(point, targ->pos1);
			}

			if (targ->health < -999)
				targ->health = -999;

			// If we are a breaking glass brush, store the damage point so we can do cool things with it.
			if (targ->r.svFlags & SVF_GLASS_BRUSH)
			{
				VectorCopy(point, targ->pos1);
				if (dir)
				{
					VectorCopy(dir, targ->pos2);
				}
				else
				{
					VectorClear(targ->pos2);
				}
			}

			if (targ->s.eType == ET_NPC &&
				targ->client &&
				targ->s.eFlags & EF_DEAD)
			{
				//an NPC that's already dead. Maybe we can cut some more limbs off!
				if ((mod == MOD_SABER || mod == MOD_MELEE && G_HeavyMelee(attacker)) //saber or heavy melee (claws)
					&& take > 2
					&& !(dflags & DAMAGE_NO_DISMEMBER))
				{
					G_CheckForDismemberment(targ, attacker, targ->pos1, take);
				}
			}

			targ->enemy = attacker;
			if (targ->classname && !Q_stricmp(targ->classname, "fighter_pilot")
				&& trap->Cvar_VariableIntegerValue("developer"))
			{
				// an AI pilot (ai_fighter.c) killed himself: what got him
				Com_Printf("fighter AI: pilot %s %d killed by %s %d mod %d at %s (in vehicle %d)\n", targ->NPC_type,
					targ->s.number, attacker && attacker->classname ? attacker->classname : "?",
					attacker ? attacker->s.number : -1, mod, vtos(targ->r.currentOrigin),
					targ->client ? targ->client->ps.m_iVehicleNum : -1);
			}
			if (targ->client && targ->client->NPC_class == CLASS_VEHICLE && targ->m_pVehicle
				&& targ->m_pVehicle->m_pPilot && trap->Cvar_VariableIntegerValue("developer"))
			{
				// an AI pilot's ship (ai_fighter.c) is lost: what got it
				const gentity_t* pilot = (const gentity_t*)targ->m_pVehicle->m_pPilot;
				if (pilot->classname && !Q_stricmp(pilot->classname, "fighter_pilot"))
				{
					Com_Printf("fighter AI: %s %d destroyed by %s %d (%s) mod %d at %s, %.1f s after boarding, speed %.0f\n",
						targ->NPC_type, targ->s.number, attacker && attacker->classname ? attacker->classname : "?",
						attacker ? attacker->s.number : -1, attacker && attacker->NPC_type ? attacker->NPC_type : "", mod,
						vtos(targ->r.currentOrigin), (level.time - pilot->painDebounceTime) / 1000.0f,
						VectorLength(targ->client->ps.velocity));
				}
			}
			s_die_gun_shot = gun_shot;
			{
				extern int g_deathScriptEnt;	// (shared/game/NPC_utils.c G_ActivateBehavior)
				const qboolean killed_now = targ->client && targ->client->ps.pm_type != PM_DEAD ? qtrue : qfalse;
				g_deathScriptEnt = -1;
				targ->die(targ, inflictor, attacker, take, mod);
				if (killed_now)
				{
					G_DeathImpulse(targ, inflictor, dir, take, dflags, mod); // impact-driven death (2026-11-04)
				}
				s_die_gun_shot = GUN_SHOT_NONE;
				// the death script once, as SP (which runs it only from the die functions): not again when the die
				// function ran it already (player_die - an NPC's death script ran twice: lando_death said "mission
				// failed" twice), and not for a hit on a corpse or wreck (every shot at dead Lando ran it once more; a
				// death script that counts counted on). 2026-12-10
				if (alive_before && targ->inuse && g_deathScriptEnt != targ->s.number)
				{
					G_ActivateBehavior(targ, BSET_DEATH);
				}
			}
			return;
		}
		if (targ->pain)
		{
			if (targ->s.eType != ET_NPC || mod != MOD_SABER || take > 1)
			{
				//don't even notify NPCs of pain if it's just idle saber damage
				gPainMOD = mod;
				if (point)
				{
					VectorCopy(point, gPainPoint);
				}
				else
				{
					VectorCopy(targ->r.currentOrigin, gPainPoint);
				}
				targ->pain(targ, attacker, take);
			}
		}

		G_LogWeaponDamage(attacker->s.number, mod, take);
	}
}

void G_DamageFromKiller(gentity_t* pEnt, const gentity_t* p_veh_ent, gentity_t* attacker, vec3_t org, const int damage,
	const int dflags,
	int mod)
{
	gentity_t* killer = attacker, * inflictor = attacker;
	qboolean temp_inflictor = qfalse;
	if (!pEnt || !p_veh_ent || !p_veh_ent->client)
	{
		return;
	}
	if (p_veh_ent->client->ps.otherKiller < ENTITYNUM_WORLD &&
		p_veh_ent->client->ps.otherKillerTime > level.time)
	{
		gentity_t* potentialKiller = &g_entities[p_veh_ent->client->ps.otherKiller];

		if (potentialKiller->inuse)
		{
			//he's valid I guess
			killer = potentialKiller;
			mod = p_veh_ent->client->otherKillerMOD;
			inflictor = killer;
			if (p_veh_ent->client->otherKillerVehWeapon > 0)
			{
				inflictor = G_Spawn();
				if (inflictor)
				{
					//fake up the inflictor
					temp_inflictor = qtrue;
					inflictor->classname = "vehicle_proj";
					inflictor->s.otherentityNum2 = p_veh_ent->client->otherKillerVehWeapon - 1;
					inflictor->s.weapon = p_veh_ent->client->otherKillerWeaponType;
				}
			}
		}
	}
	if (killer && killer->s.eType == ET_NPC && killer->s.NPC_class == CLASS_VEHICLE && killer->m_pVehicle && killer->
		m_pVehicle->m_pPilot)
	{
		killer = (gentity_t*)killer->m_pVehicle->m_pPilot;
	}
	G_Damage(pEnt, inflictor, killer, NULL, org, damage, dflags, mod);
	if (temp_inflictor)
	{
		G_FreeEntity(inflictor);
	}
}

/*
============
CanDamage

Returns qtrue if the inflictor can directly damage the target.  Used for
explosions and melee attacks.
============
*/
qboolean CanDamage(const gentity_t* targ, vec3_t origin)
{
	vec3_t dest = { 0 };
	trace_t tr = { 0 };
	vec3_t midpoint = { 0 };
#endif

	// use the midpoint of the bounds instead of the origin, because
	// bmodels may have their origin at 0,0,0
	VectorAdd(targ->SHR_absmin, targ->SHR_absmax, midpoint);
	VectorScale(midpoint, 0.5, midpoint);

	VectorCopy(midpoint, dest);
	SHR_Trace(&tr, origin, vec3_origin, vec3_origin, dest, ENTITYNUM_NONE, MASK_SOLID);
#ifdef SP_GAME
	if (tr.fraction == 1.0 && cant_hit_ent || tr.entityNum == targ->s.number)
		// if we also test the entityNum's we can bust up bbrushes better!
		return qtrue;
#else
	if (tr.fraction == 1.0 || tr.entityNum == targ->s.number)
		return qtrue;
#endif

	// this should probably check in the plane of projection,
	// rather than in world coordinate, and also include Z
	VectorCopy(midpoint, dest);
	dest[0] += 15.0;
	dest[1] += 15.0;
	SHR_Trace(&tr, origin, vec3_origin, vec3_origin, dest, ENTITYNUM_NONE, MASK_SOLID);
#ifdef SP_GAME
	if (tr.fraction == 1.0 && cant_hit_ent || tr.entityNum == targ->s.number)
		return qtrue;
#else
	if (tr.fraction == 1.0)
		return qtrue;
#endif

	VectorCopy(midpoint, dest);
	dest[0] += 15.0;
	dest[1] -= 15.0;
	SHR_Trace(&tr, origin, vec3_origin, vec3_origin, dest, ENTITYNUM_NONE, MASK_SOLID);
#ifdef SP_GAME
	if (tr.fraction == 1.0 && cant_hit_ent || tr.entityNum == targ->s.number)
		return qtrue;
#else
	if (tr.fraction == 1.0)
		return qtrue;
#endif

	VectorCopy(midpoint, dest);
	dest[0] -= 15.0;
	dest[1] += 15.0;
	SHR_Trace(&tr, origin, vec3_origin, vec3_origin, dest, ENTITYNUM_NONE, MASK_SOLID);
#ifdef SP_GAME
	if (tr.fraction == 1.0 && cant_hit_ent || tr.entityNum == targ->s.number)
		return qtrue;
#else
	if (tr.fraction == 1.0)
		return qtrue;
#endif

	VectorCopy(midpoint, dest);
	dest[0] -= 15.0;
	dest[1] -= 15.0;
	SHR_Trace(&tr, origin, vec3_origin, vec3_origin, dest, ENTITYNUM_NONE, MASK_SOLID);
#ifdef SP_GAME
	if (tr.fraction == 1.0 && cant_hit_ent || tr.entityNum == targ->s.number)
		return qtrue;

	return qfalse;
}

extern void Do_DustFallNear(const vec3_t origin, int dustcount);
extern void G_GetMassAndVelocityForEnt(const gentity_t* ent, float* mass, vec3_t velocity);
extern void CG_ClothMapBlast(const vec3_t origin, float damage, float radius, int mod);
// SJE cg_clothMapExplosion: set by G_MissileImpacted for a missile whose own blast the cgame sends from its impact event
// (CG_ClothBlast); the next G_RadiusDamage takes it back and leaves the cloth to the cgame (not blown twice)
qboolean g_clothBlastByCgame = qfalse;
/*
============
G_RadiusDamage
============
*/void G_RadiusDamage(const vec3_t origin, gentity_t* attacker, const float damage, float radius, const gentity_t* ignore, const int mod)
{
	// SJE cg_clothMapExplosion: an explosion of the map's (a crate, a barrel, a breakable, an effect that does damage)
	// blows the capes and robes near it (cg_event.cpp CG_ClothMapBlast). Taken back at once: an explosion this one sets
	// off (a chain of crates) is the map's again.
	if (g_clothBlastByCgame)
	{
		g_clothBlastByCgame = qfalse;
	}
	else
	{
		CG_ClothMapBlast(origin, damage, radius, mod);
	}
	// DH 2026-11-30: an explosion throws the cut-off body parts near it (g_limbPhysics) (MD9 PR #27)
	if (mod != MOD_GAS && mod != MOD_BURNING && mod != MOD_LAVA && mod != MOD_DEMP2 && mod != MOD_DEMP2_ALT && damage >= 5.0f && radius >= 24.0f)
	{
		G_LimbBlast(origin, radius, damage * 6.0f > 900.0f ? 900.0f : damage * 6.0f);
	}
	// ---------------------------------------------------------
	// Static array avoids stack overflow (fixes C6262)
	// ---------------------------------------------------------
	static gentity_t* entity_list[MAX_GENTITIES];

	vec3_t mins{};
	vec3_t maxs{};
	vec3_t v{};
	vec3_t dir = {};

	int dflags = DAMAGE_RADIUS;

	if (radius < 1.0f)
	{
		radius = 1.0f;
	}

	// ---------------------------------------------------------
	// Compute bounding box
	// ---------------------------------------------------------
	for (int i = 0; i < 3; i++)
	{
		mins[i] = origin[i] - radius;
		maxs[i] = origin[i] + radius;
	}

	// ---------------------------------------------------------
	// Special explosion effects
	// ---------------------------------------------------------
	if (mod == MOD_ROCKET)
	{
		Do_DustFallNear(origin, 10);
	}

	if (mod == MOD_GAS)
	{
		dflags |= DAMAGE_NO_KNOCKBACK;
	}

	// Explosions wake nearby map statics and throw blastable props unless knockback is disabled.
	extern void G_ThingBlast(gentity_t * ent, const vec3_t origin, float points);
	extern void G_ThingStaticsBlast(const vec3_t origin, float radius);
	extern qboolean G_ThingBlastable(const gentity_t * ent);
	const qboolean blast_things = dflags & DAMAGE_NO_KNOCKBACK ? qfalse : qtrue;
	if (blast_things)
	{
		G_ThingStaticsBlast(origin, radius);
	}

	const int num_listed_entities = gi.EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);
	const std::vector<gentity_t*> entities(entity_list, entity_list + num_listed_entities);

	for (int e = 0; e < num_listed_entities; e++)
	{
		gentity_t* ent = entities[e];

		if (ent == nullptr)
		{
			continue;
		}
		if (ent == ignore)
		{
			continue;
		}
		const qboolean thing_only = !ent->takedamage && blast_things && G_ThingBlastable(ent) ? qtrue : qfalse;
		if (!ent->takedamage && !thing_only)
		{
			continue;
		}
		if (ent->contents == 0)
		{
			continue;
		}

		// ---------------------------------------------------------
		// Distance from bounding box
		// ---------------------------------------------------------
		for (int i = 0; i < 3; i++)
		{
			if (origin[i] < ent->absmin[i])
			{
				v[i] = ent->absmin[i] - origin[i];
			}
			else if (origin[i] > ent->absmax[i])
			{
				v[i] = origin[i] - ent->absmax[i];
			}
			else
			{
				v[i] = 0.0f;
			}
		}

		const float dist = VectorLength(v);
		if (dist >= radius)
		{
			continue;
		}

		float points = damage * (1.0f - dist / radius);

		// ---------------------------------------------------------
		// Vehicle damage reduction when moving away
		// ---------------------------------------------------------
		if (ent->client != nullptr &&
			(ent->client->NPC_class == CLASS_VEHICLE || G_IsRidingVehicle(ent)))
		{
			const gentity_t* bike = (G_IsRidingVehicle(ent) && ent->owner != nullptr)
				? ent->owner
				: ent;

			vec3_t veh_move_direction = {};
			float mass = 0.0f;

			G_GetMassAndVelocityForEnt(bike, &mass, veh_move_direction);

			const float veh_move_speed = VectorNormalize(veh_move_direction);

			if (veh_move_speed > 300.0f)
			{
				vec3_t explosion_direction = {};
				VectorSubtract(bike->currentOrigin, origin, explosion_direction);
				VectorNormalize(explosion_direction);

				const float similarity = DotProduct(veh_move_direction, explosion_direction);

				if (similarity > 0.0f)
				{
					points *= (1.0f - similarity);
				}
			}
		}

		if (thing_only)
		{
			if (CanDamage(ent, origin) == qtrue)
			{
				G_ThingBlast(ent, origin, points);
			}
			continue;
		}

		// ---------------------------------------------------------
		// Apply damage if visible
		// ---------------------------------------------------------
		if (CanDamage(ent, origin) == qtrue)
		{
			if (ent->svFlags & (SVF_GLASS_BRUSH | SVF_BBRUSH))
			{
				VectorAdd(ent->absmin, ent->absmax, v);
				VectorScale(v, 0.5f, v);
			}
			else
			{
				VectorCopy(ent->currentOrigin, v);
			}

			VectorSubtract(v, origin, dir);
			dir[2] += 24.0f;

			if (ent->svFlags & SVF_GLASS_BRUSH)
			{
				if (points > 1.0f)
				{
					if (points > 6.0f)
					{
						VectorScale(dir, 6.0f, dir);
					}
					else
					{
						VectorScale(dir, points, dir);
					}
				}

				ent->splashRadius = radius;
			}

			G_Damage(ent, nullptr, attacker, dir, origin, static_cast<int>(points), dflags, mod);
			if (blast_things)
			{
				G_ThingBlast(ent, origin, points);
			}
		}
	}
}

constexpr auto FATIGUE_SMALLBONUS = 5; //the FP bonus you get for killing another player;
constexpr auto FATIGUE_DAMAGEBONUS = 10; //the FP bonus you get for killing another player;
constexpr auto FATIGUE_HURTBONUS = 15; //the FP bonus you get for killing another player;
constexpr auto FATIGUE_HURTBONUSMAX = 20; //the FP bonus you get for killing another player;
constexpr auto FATIGUE_KILLBONUS = 25; //the FP bonus you get for killing another player;
#else
	if (tr.fraction == 1.0)
		return qtrue;

	return qfalse;
}

/*
============
G_RadiusDamage
============
*/
qboolean G_DoDodge(gentity_t* self, gentity_t* shooter, vec3_t impactPoint, int hit_loc, int* dmg, int mod);

void Do_DustFallNear(const vec3_t origin, const int dustcount)
{
	trace_t test_trace = { 0 };
	vec3_t test_direction = { 0 };
	vec3_t test_start_pos = { 0 };

	VectorCopy(origin, test_start_pos);
	for (int i = 0; i < dustcount; i++)
	{
		vec3_t test_end_pos = { 0 };
		test_direction[0] = Q_flrand(0.0f, 1.0f) * 2.0f - 1.0f;
		test_direction[1] = Q_flrand(0.0f, 1.0f) * 2.0f - 1.0f;
		test_direction[2] = 1.0f;

		VectorMA(origin, 1000.0f, test_direction, test_end_pos);

		trap->Trace(&test_trace, origin, NULL, NULL, test_end_pos, ENTITYNUM_NONE, MASK_SHOT, qfalse, 0, 0);

		if (!test_trace.startsolid &&
			!test_trace.allsolid &&
			test_trace.fraction > 0.1f &&
			test_trace.fraction < 0.9f)
		{
			G_PlayEffectID(G_EffectIndex("chunks/dustFall"), test_trace.endpos, test_trace.plane.normal);
		}
	}
}

extern void G_ThingBlast(gentity_t* ent, const vec3_t origin, float points);
extern void G_ThingStaticsBlast(const vec3_t origin, float radius);
extern qboolean G_ThingBlastable(const gentity_t* ent);

qboolean g_radius_damage(vec3_t origin, gentity_t* attacker, const float damage, float radius, const gentity_t* ignore,
	gentity_t* missile, const int mod)
{
	// SJE cg_clothMapExplosion: a map explosion blows the capes and robes near it (G_ClothMapBlast), unless it is a
	// missile's whose impact event already does (g_clothBlastByCgame, taken back at once: a chain it sets off is the map's)
	if (g_clothBlastByCgame)
	{
		g_clothBlastByCgame = qfalse;
	}
	else
	{
		G_ClothMapBlast(origin, damage, radius, mod);
	}
	static int entity_list[MAX_GENTITIES];
	int* entity_snapshot = NULL;
	vec3_t mins = { 0 };
	vec3_t maxs = { 0 };
	vec3_t v = { 0 };
	vec3_t dir = { 0 };
	int i = 0;
	qboolean hit_client = qfalse;
	int dodge_dmg = 0;

	//oh well.. maybe sometime? I am trying to cut down on tempent use.

	if (radius < 1)
	{
		radius = 1;
	}

	for (i = 0; i < 3; i++)
	{
		mins[i] = origin[i] - radius;
		maxs[i] = origin[i] + radius;
	}

	if (mod == MOD_ROCKET)
	{
		Do_DustFallNear(origin, 10);
	}
	// DH 2026-12-03 (as single player): an explosion throws the cut-off body parts near it (g_limbPhysics)
	if (mod != MOD_GAS && mod != MOD_BURNING && mod != MOD_LAVA && mod != MOD_DEMP2 && mod != MOD_DEMP2_ALT && damage >= 5.0f && radius >= 24.0f)
	{
		G_LimbBlast(origin, radius, damage * 6.0f > 900.0f ? 900.0f : damage * 6.0f);
	}
	// The team 2026-12-13, "explosive knockback" for the crates (as single player): an explosion throws what the thing
	// physics can move (g_thingPhysics 2), whether it takes damage or not - and the map's own crates it reaches become
	// things first. (g_things.c. Not what has no knockback: gas.)
	const qboolean blast_things = mod != MOD_GAS ? qtrue : qfalse;
	if (blast_things)
	{
		G_ThingStaticsBlast(origin, radius);
	}

	const int num_listed_entities = trap->EntitiesInBox(mins, maxs, entity_list, MAX_GENTITIES);
	if (num_listed_entities < 0 || num_listed_entities > MAX_GENTITIES)
	{
		Com_Error(ERR_DROP, "g_radius_damage: invalid entity count %d\n", num_listed_entities);
		return qfalse;
	}
	if (!num_listed_entities)
	{
		return hit_client;
	}
	entity_snapshot = (int*)malloc(sizeof entity_list);
	if (!entity_snapshot)
	{
		Com_Error(ERR_DROP, "g_radius_damage: failed to allocate entity snapshot\n");
		return qfalse;
	}
	memcpy(entity_snapshot, entity_list, sizeof entity_list);

	for (int e = 0; e < num_listed_entities; e++)
	{
		const int entity_num = entity_snapshot[e];
		if (entity_num < 0 || entity_num >= MAX_GENTITIES)
		{
			free(entity_snapshot);
			Com_Error(ERR_DROP, "g_radius_damage: invalid entity number %d\n", entity_num);
			return qfalse;
		}
		gentity_t* ent = &g_entities[entity_num];

		if (ent == ignore)
			continue;
		const qboolean thing_only = !ent->takedamage && blast_things && G_ThingBlastable(ent) ? qtrue : qfalse;
		if (!ent->takedamage && !thing_only)
			continue;

		// find the distance from the edge of the bounding box
		for (i = 0; i < 3; i++)
		{
			if (origin[i] < ent->r.absmin[i])
			{
				v[i] = ent->r.absmin[i] - origin[i];
			}
			else if (origin[i] > ent->r.absmax[i])
			{
				v[i] = origin[i] - ent->r.absmax[i];
			}
			else
			{
				v[i] = 0;
			}
		}

		const float dist = VectorLength(v);
		if (dist >= radius)
		{
			continue;
		}

		float points = damage * (1.0 - dist / radius);
		dodge_dmg = (int)points;

		if (thing_only)
		{
			if (CanDamage(ent, origin))
			{
				G_ThingBlast(ent, origin, points);
			}
			continue;
		}

		if (CanDamage(ent, origin) && !G_DoDodge(ent, attacker, origin, -1, &dodge_dmg, mod))
		{
			points = (float)dodge_dmg;

			if (LogAccuracyHit(ent, attacker))
			{
				hit_client = qtrue;
			}
			VectorSubtract(ent->r.currentOrigin, origin, dir);
			// push the center of mass higher than the origin so players
			// get knocked into the air more
			dir[2] += 24;
			if (attacker && attacker->inuse && attacker->client &&
				attacker->s.eType == ET_NPC && attacker->s.NPC_class == CLASS_VEHICLE &&
				attacker->m_pVehicle && attacker->m_pVehicle->m_pPilot)
			{
				//say my pilot did it.
				G_Damage(ent, missile, (gentity_t*)attacker->m_pVehicle->m_pPilot, dir, origin, (int)points,
					DAMAGE_RADIUS, mod);
			}
			else
			{
				if (mod == MOD_GAS)
				{
					G_Damage(ent, missile, attacker, dir, origin, (int)points, DAMAGE_RADIUS | DAMAGE_NO_KNOCKBACK,
						mod);
				}
				else
				{
					G_Damage(ent, missile, attacker, dir, origin, (int)points, DAMAGE_RADIUS, mod);
				}
			}
			if (blast_things)
			{
				G_ThingBlast(ent, origin, points);
			}
		}
	}

	free(entity_snapshot);
	return hit_client;
}
#define FATIGUE_KILLBONUS 10 //the bonus you get for killing another player;
#define FATIGUE_DAMAGEBONUS 5 //the FP bonus you get for killing another player
#define FATIGUE_HURTBONUSMAX 5 //the FP bonus you get for killing another player
#define FATIGUE_HURTBONUS 3 //the FP bonus you get for killing another player
#define FATIGUE_SMALLBONUS 2 //the FP bonus you get for killing another player
#endif

void AddFatigueKillBonus(const gentity_t* attacker, const gentity_t* victim, const int means_of_death)
{
#ifdef SP_GAME
	//get a small bonus for killing an enemy
	if (!attacker || !attacker->client || !victim || !victim->client)
	{
		return;
	}

	if (victim->s.weapon == WP_TURRET ||
		victim->s.weapon == WP_ATST_MAIN ||
		victim->s.weapon == WP_ATST_SIDE ||
		victim->s.weapon == WP_EMPLACED_GUN ||
		victim->s.weapon == WP_BOT_LASER ||
		victim->s.weapon == WP_TIE_FIGHTER ||
		victim->s.weapon == WP_RAPID_FIRE_CONC)
	{
		return;
	}

	if (means_of_death == MOD_CRUSH || means_of_death == MOD_FORCE_GRIP || means_of_death == MOD_FORCE_LIGHTNING ||
		means_of_death == MOD_LIGHTNING_STRIKE || means_of_death == MOD_FORCE_DRAIN)
	{
		return;
	}

	if (manual_saberblocking(attacker) && (attacker->s.number < MAX_CLIENTS || G_ControlledByPlayer(attacker)))
		//DONT GET THIS BONUS IF YOUR A BLOCK SPAMMER
	{
		//add bonus
		WP_BlockPointsRegenerate(attacker, FATIGUE_SMALLBONUS);
#else
	// Validate attacker and victim
	if (attacker == NULL ||
		attacker->client == NULL ||
		victim == NULL ||
		victim->client == NULL)
	{
		return;
	}

	// Ignore turret/vehicle weapons
	if (victim->s.weapon == WP_TURRET ||
		victim->s.weapon == WP_EMPLACED_GUN)
	{
		return;
	}

	// Ignore non‑saber kills
	if (means_of_death == MOD_CRUSH ||
		means_of_death == MOD_FORCE_DARK)
	{
		return;
	}

	// BLOCK‑SPAMMER CHECK

	if (manual_saberblocking(attacker) != 0 &&
		(attacker->s.number < MAX_CLIENTS || G_ControlledByPlayer(attacker) != 0))
	{
		// Reduced bonus
		WP_BlockPointsRegenerate(attacker, FATIGUE_HURTBONUSMAX);
#endif
		WP_ForcePowerRegenerate(attacker, FATIGUE_HURTBONUSMAX);
	}
	else
	{
		//add bonus
		WP_BlockPointsRegenerate(attacker, FATIGUE_KILLBONUS);
		WP_ForcePowerRegenerate(attacker, FATIGUE_KILLBONUS);
	}

	// Reset fatigue chain if too high
	if (attacker->client->ps.saberFatigueChainCount >= MISHAPLEVEL_HEAVY)
	{
		attacker->client->ps.saberFatigueChainCount = MISHAPLEVEL_MIN;
	}
}

void AddFatigueMeleeBonus(const gentity_t* attacker, const gentity_t* victim)
{
#ifdef SP_GAME
	//get a small bonus for killing an enemy
	if (!attacker || !attacker->client || !victim || !victim->client)
	{
		return;
	}

	if (victim->s.weapon == WP_TURRET ||
		victim->s.weapon == WP_ATST_MAIN ||
		victim->s.weapon == WP_ATST_SIDE ||
		victim->s.weapon == WP_EMPLACED_GUN ||
		victim->s.weapon == WP_BOT_LASER ||
		victim->s.weapon == WP_TIE_FIGHTER ||
		victim->s.weapon == WP_RAPID_FIRE_CONC)
	{
		return;
	}

	//add bonus
	WP_BlockPointsRegenerate(attacker, FATIGUE_DAMAGEBONUS);
	WP_ForcePowerRegenerate(attacker, FATIGUE_DAMAGEBONUS);
#else
	// Validate attacker and victim
	if (attacker == NULL ||
		attacker->client == NULL ||
		victim == NULL ||
		victim->client == NULL)
	{
		return;
	}

	// Ignore turret/vehicle weapons
	if (victim->s.weapon == WP_TURRET ||
		victim->s.weapon == WP_EMPLACED_GUN)
	{
		return;
	}

	// Apply melee bonus
	WP_BlockPointsRegenerate(attacker, FATIGUE_HURTBONUS);
	WP_ForcePowerRegenerate(attacker, FATIGUE_HURTBONUS);
#endif

	// Reset fatigue chain if too high
	if (attacker->client->ps.saberFatigueChainCount >= MISHAPLEVEL_HEAVY)
	{
		attacker->client->ps.saberFatigueChainCount = MISHAPLEVEL_MIN;
	}
}

void AddFatigueHurtBonus(const gentity_t* attacker, const gentity_t* victim, const int mod)
{
#ifdef SP_GAME
	//get a small bonus for killing an enemy
	if (!attacker || !attacker->client || !victim || !victim->client)
	{
		return;
	}

	if (victim->s.weapon == WP_TURRET ||
		victim->s.weapon == WP_ATST_MAIN ||
		victim->s.weapon == WP_ATST_SIDE ||
		victim->s.weapon == WP_EMPLACED_GUN ||
		victim->s.weapon == WP_BOT_LASER ||
		victim->s.weapon == WP_TIE_FIGHTER ||
		victim->s.weapon == WP_RAPID_FIRE_CONC)
	{
		return;
	}

	if (mod == MOD_CRUSH || mod == MOD_FORCE_GRIP || mod == MOD_FORCE_LIGHTNING || mod == MOD_LIGHTNING_STRIKE || mod ==
		MOD_FORCE_DRAIN)
	{
		return;
	}

	if (manual_saberblocking(attacker) && (attacker->s.number < MAX_CLIENTS || G_ControlledByPlayer(attacker)))
		//DONT GET THIS BONUS IF YOUR A BLOCK SPAMMER
	{
#else
	// Validate attacker and victim
	if (attacker == NULL ||
		attacker->client == NULL ||
		victim == NULL ||
		victim->client == NULL)
	{
		return;
	}

	// Ignore non‑saber damage types
	if (mod == MOD_CRUSH ||
		mod == MOD_FORCE_DARK)
	{
		return;
	}

	// Ignore turret/vehicle weapons
	if (victim->s.weapon == WP_TURRET ||
		victim->s.weapon == WP_EMPLACED_GUN)
	{
		return;
	}

	// BLOCK‑SPAMMER CHECK
	if (manual_saberblocking(attacker) != 0 &&
		(attacker->s.number < MAX_CLIENTS || G_ControlledByPlayer(attacker) != 0))
	{
#endif
		//add bonus
		WP_BlockPointsRegenerate(attacker, FATIGUE_SMALLBONUS);
#ifdef SP_GAME
		WP_ForcePowerRegenerate(attacker, FATIGUE_DAMAGEBONUS);
#else
		WP_ForcePowerRegenerate(attacker, FATIGUE_SMALLBONUS);
#endif
	}
	else
	{
		//add bonus
		WP_BlockPointsRegenerate(attacker, FATIGUE_HURTBONUS);
		WP_ForcePowerRegenerate(attacker, FATIGUE_HURTBONUS);
	}

	// Reset fatigue chain if too high
	if (attacker->client->ps.saberFatigueChainCount >= MISHAPLEVEL_HEAVY)
	{
		attacker->client->ps.saberFatigueChainCount = MISHAPLEVEL_MIN;
	}
}

void AddFatigueHurtBonusMax(const gentity_t* attacker, const gentity_t* victim, const int mod)
{
#ifdef SP_GAME
	//get a small bonus for killing an enemy
	if (!attacker || !attacker->client || !victim || !victim->client)
	{
		return;
	}

	if (victim->s.weapon == WP_TURRET ||
		victim->s.weapon == WP_ATST_MAIN ||
		victim->s.weapon == WP_ATST_SIDE ||
		victim->s.weapon == WP_EMPLACED_GUN ||
		victim->s.weapon == WP_BOT_LASER ||
		victim->s.weapon == WP_TIE_FIGHTER ||
		victim->s.weapon == WP_RAPID_FIRE_CONC)
	{
		return;
	}

	if (mod == MOD_CRUSH || mod == MOD_FORCE_GRIP || mod == MOD_FORCE_LIGHTNING || mod == MOD_LIGHTNING_STRIKE || mod ==
		MOD_FORCE_DRAIN)
	{
		return;
	}

	if (manual_saberblocking(attacker) && (attacker->s.number < MAX_CLIENTS || G_ControlledByPlayer(attacker)))
		//DONT GET THIS BONUS IF YOUR A BLOCK SPAMMER
	{
#else
	// Validate attacker and victim
	if (attacker == NULL ||
		attacker->client == NULL ||
		victim == NULL ||
		victim->client == NULL)
	{
		return;
	}

	// Ignore non‑saber damage types
	if (mod == MOD_CRUSH ||
		mod == MOD_FORCE_DARK)
	{
		return;
	}

	// Ignore turret/vehicle weapons
	if (victim->s.weapon == WP_TURRET ||
		victim->s.weapon == WP_EMPLACED_GUN)
	{
		return;
	}

	// BLOCK‑SPAMMER CHECK
	if (manual_saberblocking(attacker) != 0 &&
		(attacker->s.number < MAX_CLIENTS || G_ControlledByPlayer(attacker) != 0))
	{
#endif
		//add bonus
		WP_BlockPointsRegenerate(attacker, FATIGUE_SMALLBONUS);
		WP_ForcePowerRegenerate(attacker, FATIGUE_SMALLBONUS);
	}
	else
	{
		//add bonus
		WP_BlockPointsRegenerate(attacker, FATIGUE_HURTBONUSMAX);
		WP_ForcePowerRegenerate(attacker, FATIGUE_HURTBONUSMAX);
	}

	// Reset fatigue chain if too high
	if (attacker->client->ps.saberFatigueChainCount >= MISHAPLEVEL_HEAVY)
	{
		attacker->client->ps.saberFatigueChainCount = MISHAPLEVEL_MIN;
	}
}

void AddNPCBlockPointBonus(const gentity_t* self)
{
	//get a small bonus
	//add bonus
	WP_BlockPointsRegenerate(self, FATIGUE_HURTBONUS);
	WP_ForcePowerRegenerate(self, FATIGUE_HURTBONUSMAX);

	if (self->client->ps.saberFatigueChainCount >= MISHAPLEVEL_TEN)
	{
		self->client->ps.saberFatigueChainCount = MISHAPLEVEL_LIGHT;
	}
}

#ifdef SP_GAME
/*
============================================================================
Mission NPCs knocked down instead of killed (2026-12-17, Jace; MP's downed / revive for players, g_target.c)

The NPCs a mission fails without (escorts, those you defend - the list below, SJE's FL_GODMODE list in NPC_stats.cpp)
are put down by a lethal hit instead of dying: they lie there at 1 health, enemies leave them, and the player who holds
USE next to one for 3 s revives it with 40 % of its health. Unhelped for 60 s it dies; revived g_missionReviveMax (3)
times in its life, the next lethal hit kills it - and the mission fails as before. Drowning, lava, crushers and falls
still kill. A pulsing symbol is over each one that is down (cg_draw.cpp CG_DrawDownedNPCs).
g_missionNPCRevive 0: as before.
============================================================================
*/
#define NPC_DOWN_BLEED		60000	// ms down before it dies
#define NPC_DOWN_REVIVE		3000	// ms of USE held next to it
#define NPC_DOWN_RANGE		96.0f	// how close the player must be

typedef struct
{
	const void* npc;	// the NPC this is for (its NPC_t): the slot's next NPC is not down
	int downTime;		// level.time it went down, 0 = up
	int revives;		// times revived in this life
	int reviveWork;		// ms of USE the player has held next to it
	int lastWork;		// level.time he last worked on it
	int nextNote;
} npcDown_t;

static npcDown_t s_npcDown[MAX_GENTITIES];
extern cvar_t* com_outcast;

static qboolean G_NPCReviveOn()
{
	static cvar_t* revive = nullptr;
	if (!revive)
	{
		revive = gi.cvar("g_missionNPCRevive", "1", CVAR_ARCHIVE);
	}
	return revive && revive->integer ? qtrue : qfalse;
}

static int G_NPCReviveMax()
{
	static cvar_t* max = nullptr;
	if (!max)
	{
		max = gi.cvar("g_missionReviveMax", "3", CVAR_ARCHIVE);
	}
	return max ? max->integer : 3;
}

// the NPCs a mission fails without (as SJE's FL_GODMODE list in NPC_stats.cpp)
static qboolean G_NPCIsMissionCritical(const gentity_t* ent)
{
	if (!ent || !ent->NPC || !ent->client || !ent->NPC_type || ent->client->playerTeam != TEAM_PLAYER)
	{
		return qfalse;
	}
	if (!Q_stricmp("rosh_penin_noforce", ent->NPC_type) || !Q_stricmp("chewie", ent->NPC_type)
		|| !Q_stricmp("chewie2", ent->NPC_type))
	{
		return qtrue;
	}
	if (com_outcast && com_outcast->integer == 1)
	{
		static const char* const outcast[] = {
			"jan", "jan2", "JanJK2", "lando",
			"prisoner", "prisoner2", "prisoner3", "prisoner4", "prisoner5", "prisoner6", "prisoner7", "prisoner8",
			"elder", "elder2", "elder3", "elder4", "elder5", "elder6", "elder7", "elder8", "LukeJK2"
		};
		for (const char* name : outcast)
		{
			if (!Q_stricmp(name, ent->NPC_type))
			{
				return qtrue;
			}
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
	}
	return qfalse;
}

// NPC_stats.cpp: SJE made these NPCs FL_GODMODE; with the revive they can be hurt (and put down) instead
qboolean G_NPCCriticalUsesRevive()
{
	return G_NPCReviveOn();
}

static npcDown_t* G_NPCDownSlot(const gentity_t* ent)
{
	if (!ent || ent->s.number <= 0 || ent->s.number >= MAX_GENTITIES || !ent->NPC)
	{
		return nullptr;
	}
	npcDown_t* d = &s_npcDown[ent->s.number];
	if (d->npc != ent->NPC)
	{
		memset(d, 0, sizeof * d);
		d->npc = ent->NPC;
	}
	return d;
}

static const char* G_NPCDownName(const gentity_t* ent)
{
	return ent->fullName && ent->fullName[0] ? ent->fullName : ent->NPC_type ? ent->NPC_type : "";
}

static const char* G_NPCDownHim(const gentity_t* ent)
{
	return ent->client->NPC_class == CLASS_JAN || ent->NPC_type && !Q_stricmpn(ent->NPC_type, "jan", 3) ? "her" : "him";
}

// cgame: the level.time this entity went down, 0 = not down
int G_NPCDownedTime(const int entNum)
{
	if (entNum <= 0 || entNum >= MAX_GENTITIES)
	{
		return 0;
	}
	const gentity_t* ent = &g_entities[entNum];
	if (!ent->inuse || !ent->NPC || !ent->client || ent->health <= 0 || s_npcDown[entNum].npc != ent->NPC)
	{
		return 0;
	}
	return s_npcDown[entNum].downTime;
}

// G_FreeEntity: the slot's next one is not down
void G_NPCForgetDown(const int entNum)
{
	if (entNum > 0 && entNum < MAX_GENTITIES)
	{
		memset(&s_npcDown[entNum], 0, sizeof s_npcDown[entNum]);
	}
}

/*
(2026-12-23) The saved game: who is down was only in s_npcDown, which is not saved. Saved while he lay there, he came
back on his feet with his 1 health and FL_NOTARGET, for good. WriteLevel puts it into two free bytes of his client,
ReadLevel takes it from there: he lies there again, with the seconds he had left.
*/
void G_NPCDownSave()
{
	for (int i = 1; i < globals.num_entities && i < MAX_GENTITIES; i++)
	{
		const gentity_t* ent = &g_entities[i];
		if (!ent->inuse || !ent->NPC || !ent->client)
		{
			continue;
		}
		const npcDown_t* d = &s_npcDown[i];
		const qboolean his = d->npc == ent->NPC ? qtrue : qfalse;
		int seconds = 0;
		if (G_NPCDownedTime(i))
		{
			seconds = (NPC_DOWN_BLEED - (level.time - d->downTime) + 999) / 1000;
			seconds = seconds < 1 ? 1 : seconds;
		}
		ent->client->downSeconds = seconds;
		ent->client->downRevives = !his ? 0 : d->revives > 100 ? 100 : d->revives;
	}
}

void G_NPCDownLoad()
{
	memset(s_npcDown, 0, sizeof s_npcDown);
	for (int i = 1; i < globals.num_entities && i < MAX_GENTITIES; i++)
	{
		const gentity_t* ent = &g_entities[i];
		if (!ent->inuse || !ent->NPC || !ent->client || ent->client->downSeconds <= 0 && ent->client->downRevives <= 0)
		{
			continue;
		}
		npcDown_t* d = G_NPCDownSlot(ent);
		if (!d)
		{
			continue;
		}
		d->revives = ent->client->downRevives > 0 ? ent->client->downRevives : 0;
		if (ent->client->downSeconds > 0 && ent->health > 0)
		{
			d->downTime = level.time - (NPC_DOWN_BLEED - ent->client->downSeconds * 1000);
			d->downTime = d->downTime ? d->downTime : 1;
		}
	}
}

// G_Damage, when a hit would kill targ: qtrue = it is down at 1 health instead
qboolean G_NPCDownInstead(gentity_t* targ, const int mod)
{
	if (!G_NPCReviveOn() || !G_NPCIsMissionCritical(targ))
	{
		return qfalse;
	}
	npcDown_t* d = G_NPCDownSlot(targ);
	if (!d)
	{
		return qfalse;
	}
	if (d->downTime)
	{
		return qtrue; // already down: damage doesn't finish it
	}
	if (G_NPCReviveMax() > 0 && d->revives >= G_NPCReviveMax())
	{
		return qfalse; // revived as often as one life allows
	}
	switch (mod)
	{
	case MOD_WATER:
	case MOD_SLIME:
	case MOD_LAVA:
	case MOD_CRUSH:
	case MOD_FALLING:
	case MOD_TRIGGER_HURT:
		return qfalse;
	default:
		break;
	}
	d->downTime = level.time;
	d->reviveWork = 0;
	d->lastWork = 0;
	d->nextNote = level.time + 10000;
	targ->flags |= FL_NOTARGET;
	targ->enemy = nullptr;
	for (int i = 1; i < globals.num_entities; i++)
	{
		gentity_t* other = &g_entities[i];
		if (other->inuse && other->NPC && other->enemy == targ)
		{
			other->enemy = nullptr; // its attackers leave it
		}
	}
	NPC_SetAnim(targ, SETANIM_BOTH, BOTH_KNOCKDOWN1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	gi.SendServerCommand(0, "cp \"%s" S_COLOR_RED " is down!\n" S_COLOR_WHITE "Stand next to %s and hold USE to revive.\n\"",
		G_NPCDownName(targ), G_NPCDownHim(targ));
	return qtrue;
}

// NPC_Think: qtrue = it is down and lies there (its AI and scripts rest) until revived or bled out
qboolean G_NPCDownThink(gentity_t* npc)
{
	if (!npc || npc->s.number <= 0 || npc->s.number >= MAX_GENTITIES || !npc->NPC || !npc->client
		|| s_npcDown[npc->s.number].npc != npc->NPC || !s_npcDown[npc->s.number].downTime)
	{
		return qfalse;
	}
	npcDown_t* d = &s_npcDown[npc->s.number];
	if (npc->health <= 0)
	{
		d->downTime = 0;
		npc->flags &= ~FL_NOTARGET;
		return qfalse;
	}
	if (level.time - d->downTime > NPC_DOWN_BLEED)
	{
		gi.SendServerCommand(0, "cp \"%s" S_COLOR_RED " was not revived in time.\n\"", G_NPCDownName(npc));
		d->downTime = 0;
		d->revives = G_NPCReviveMax() > 0 ? G_NPCReviveMax() : 1000; // (no going down again)
		npc->flags &= ~(FL_NOTARGET | FL_GODMODE | FL_UNDYING);
		G_Damage(npc, nullptr, nullptr, nullptr, nullptr, npc->health + 1000, DAMAGE_NO_PROTECTION, MOD_UNKNOWN);
		return qtrue;
	}
	npc->health = 1;
	npc->client->ps.stats[STAT_HEALTH] = 1;
	npc->client->ps.velocity[0] = npc->client->ps.velocity[1] = 0;
	npc->enemy = nullptr;
	if (npc->client->ps.legsAnim != BOTH_KNOCKDOWN1)
	{
		NPC_SetAnim(npc, SETANIM_BOTH, BOTH_KNOCKDOWN1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}
	// held on its last frame (lying) while it is down
	if (npc->client->ps.legsAnimTimer < 500)
	{
		npc->client->ps.legsAnimTimer = 500;
	}
	if (npc->client->ps.torsoAnimTimer < 500)
	{
		npc->client->ps.torsoAnimTimer = 500;
	}
	if (level.time >= d->nextNote && (!d->lastWork || level.time - d->lastWork > 250))
	{
		d->nextNote = level.time + 10000;
		gi.SendServerCommand(0, "cp \"%s" S_COLOR_RED " is down (%i s).\n" S_COLOR_WHITE "Hold USE next to %s to revive.\n\"",
			G_NPCDownName(npc), (NPC_DOWN_BLEED - (level.time - d->downTime) + 999) / 1000, G_NPCDownHim(npc));
	}
	return qtrue;
}

// ClientThink, the player: holding USE next to a downed mission NPC revives it
void G_NPCReviveThink(gentity_t* player, usercmd_t* ucmd)
{
	if (!player || !player->client || player->health <= 0 || !(ucmd->buttons & BUTTON_USE))
	{
		return;
	}
	gentity_t* target = nullptr;
	float best = NPC_DOWN_RANGE;
	for (int i = 1; i < globals.num_entities; i++)
	{
		gentity_t* other = &g_entities[i];
		if (!G_NPCDownedTime(i))
		{
			continue;
		}
		const float dist = Distance(player->currentOrigin, other->currentOrigin);
		if (dist < best)
		{
			best = dist;
			target = other;
		}
	}
	if (!target)
	{
		return;
	}
	npcDown_t* d = &s_npcDown[target->s.number];
	const int frame = level.time - d->lastWork;
	if (!d->lastWork || frame > 250)
	{
		d->reviveWork = 0; // (let go: from the start)
	}
	else if (frame > 0)
	{
		d->reviveWork += frame;
	}
	d->lastWork = level.time;

	if (d->reviveWork >= NPC_DOWN_REVIVE)
	{
		int health = target->client->ps.stats[STAT_MAX_HEALTH] * 40 / 100 > 0 ? target->client->ps.stats[STAT_MAX_HEALTH] * 40 / 100 : 1;
		d->downTime = 0;
		d->reviveWork = 0;
		d->lastWork = 0;
		d->revives++;
		target->flags &= ~FL_NOTARGET;
		target->health = health;
		target->client->ps.stats[STAT_HEALTH] = health;
		NPC_SetAnim(target, SETANIM_BOTH, BOTH_GETUP1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		if (G_NPCReviveMax() > 0)
		{
			gi.SendServerCommand(0, d->revives >= G_NPCReviveMax()
				? "cp \"%s" S_COLOR_GREEN " revived.\n" S_COLOR_WHITE "Revive %i of %i: the last one.\n\""
				: "cp \"%s" S_COLOR_GREEN " revived.\n" S_COLOR_WHITE "Revive %i of %i.\n\"",
				G_NPCDownName(target), d->revives, G_NPCReviveMax());
		}
		else
		{
			gi.SendServerCommand(0, "cp \"%s" S_COLOR_GREEN " revived.\n\"", G_NPCDownName(target));
		}
		return;
	}
	// kneeling at it and working on it, as MP's revive: no moving while he does
	ucmd->forwardmove = 0;
	ucmd->rightmove = 0;
	ucmd->upmove = 0;
	if (player->client->ps.legsAnim != BOTH_CROUCH1IDLE || player->client->ps.legsAnimTimer < 200)
	{
		NPC_SetAnim(player, SETANIM_LEGS, BOTH_CROUCH1IDLE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		player->client->ps.legsAnimTimer = 300;
	}
	if (player->client->ps.torsoAnim != BOTH_CONSOLE1 || player->client->ps.torsoAnimTimer < 200)
	{
		NPC_SetAnim(player, SETANIM_TORSO, BOTH_CONSOLE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		player->client->ps.torsoAnimTimer = 300;
	}
	{
		static int nextBar;
		if (level.time >= nextBar || d->reviveWork < 60)
		{
			char bar[32] = { 0 };
			const int filled = d->reviveWork * 20 / NPC_DOWN_REVIVE;
			for (int i = 0; i < 20; i++)
			{
				bar[i] = i < filled ? '|' : '.';
			}
			nextBar = level.time + 150;
			gi.SendServerCommand(0, "cp \"Reviving %s" S_COLOR_WHITE "\n" S_COLOR_GREEN "%s\n\"", G_NPCDownName(target), bar);
		}
	}
}
#else
void G_DodgeDrain(const gentity_t* victim, const gentity_t* attacker, int amount)
{
	if (victim == NULL)
	{
		return;
	}

	// Analyzer-safe pointer
	gclient_t* client = victim->client;

	// If somehow no client, bail safely
	if (client == NULL)
	{
		return;
	}

	// Friendly fire disabled
	if (!g_friendlyFire.integer && OnSameTeam(victim, attacker))
	{
		return;
	}

	// Godmode
	if (victim->flags & FL_GODMODE)
	{
		return;
	}

	// Protect halves DP drain
	if (client->ps.fd.forcePowersActive & (1 << FP_PROTECT))
	{
		amount /= 2;
		if (amount < 1)
		{
			amount = 1;
		}
	}

	// Apply DP drain
	client->ps.stats[STAT_DODGE] -= amount;

	// DFA bonus mishap
	if (attacker != NULL &&
		attacker->client != NULL &&
		attacker->client->ps.torsoAnim == saberMoveData[16].animToUse)
	{
		client->ps.saberFatigueChainCount += MISHAPLEVEL_OVERLOAD;
	}

	// Clamp
	if (client->ps.stats[STAT_DODGE] < 0)
	{
		client->ps.stats[STAT_DODGE] = 0;
	}
}
#endif
