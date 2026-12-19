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

#include "g_local.h"
#include "b_local.h"
#include "g_functions.h"
#include "anims.h"
#include "objectives.h"
#include "../cgame/cg_local.h"
#include "wp_saber.h"
#include "g_vehicles.h"
#include "Q3_Interface.h"
#include "g_navigator.h"
#include "weapons.h"
#include <vector>

constexpr auto TURN_OFF = 0x00000100;
extern cvar_t* g_DebugSaberCombat;
extern qboolean Rosh_TwinPresent();
extern void G_CheckCharmed(gentity_t* self);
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
extern void G_AddVoiceEvent(const gentity_t* self, int event, int speak_debounce_time);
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
extern qboolean PM_InKnockDown(const playerState_t* ps);
extern qboolean PM_InRoll(const playerState_t* ps);
extern qboolean PM_SpinningAnim(int anim);
extern qboolean PM_RunningAnim(int anim);
extern int PM_PowerLevelForSaberAnim(const playerState_t* ps, int saberNum = 0);
extern qboolean PM_SaberInSpecialAttack(int anim);
extern qboolean PM_SpinningSaberAnim(int anim);
extern qboolean PM_FlippingAnim(int anim);
extern qboolean PM_InSpecialJump(int anim);
extern qboolean PM_RollingAnim(int anim);
extern qboolean PM_InAnimForSaberMove(int anim, int saberMove);
extern qboolean PM_SaberInStart(int move);
extern qboolean PM_SaberInReturn(int move);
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
void AddFatigueHurtBonus(const gentity_t* attacker, const gentity_t* victim, int mod);
void AddFatigueHurtBonusMax(const gentity_t* attacker, const gentity_t* victim, int mod);
extern qboolean G_ControlledByPlayer(const gentity_t* self);
extern void Jetpack_Off(const gentity_t* ent);
extern void WP_BlockPointsRegenerate(const gentity_t* self, const int override_amt);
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
extern void G_LetGoOfLedge(const gentity_t* ent);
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

static int WeaponRemovalTime()
{
	int time = 0;

	if (g_WeaponRemovalTime->integer <= 0)
	{
		time = Q3_INFINITE;
	}
	else
	{
		time = g_WeaponRemovalTime->integer * 1000;
	}

	return time;
}

extern cvar_t* g_AllowWeaponDropping;
extern gentity_t* WP_DropThermal(gentity_t* ent);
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
		self->s.weapon = WP_NONE;

		if (weapon == WP_THERMAL &&
			client->ps.torsoAnim == BOTH_ATTACK10)
		{
			client->ps.weaponChargeTime = level.time - FRAMETIME;
			dropped = WP_DropThermal(self);
		}
		else
		{
			item = FindItemForWeapon(static_cast<weapon_t>(weapon));
		}

		if (item != nullptr && dropped == nullptr)
		{
			dropped = Drop_Item(self, item, 0, qtrue);
			// the shop (2026-10-31): the gun keeps its look (weapon variant); the player who picks it up owns it
			dropped->s.weaponVariant = BG_GetWeaponVariant(client->ps.weaponVariant, weapon) ? client->ps.weaponVariant : 0;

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

			dropped->TimeOfWeaponDrop = level.time + WeaponRemovalTime();
		}
	}
	else if (client->NPC_class == CLASS_MARK1)
	{
		item = (Q_irand(1, 2) > 1)
			? FindItemForAmmo(AMMO_METAL_BOLTS)
			: FindItemForAmmo(AMMO_BLASTER);

		Drop_Item(self, item, 0, qtrue);
	}
	else if (client->NPC_class == CLASS_MARK2)
	{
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

void ObjectDie(gentity_t* self, gentity_t* attacker)
{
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

/*
-------------------------
G_AlertTeam
-------------------------
*/

void G_AlertTeam(const gentity_t* victim, gentity_t* attacker, const float radius, const float sound_dist)
{
	gentity_t* radius_ents[128] = {};
	vec3_t mins{}, maxs{};
	int i = 0;
	const float snd_dist_sq = sound_dist * sound_dist;

	if (attacker == nullptr || attacker->client == nullptr)
		return;

	//Setup the bbox to search in
	for (i = 0; i < 3; i++)
	{
		mins[i] = victim->currentOrigin[i] - radius;
		maxs[i] = victim->currentOrigin[i] + radius;
	}

	//Get the number of entities in a given space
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
				//not even potentially visible/hearable
				continue;
			}
			//NOTE: this allows sound alerts to still go through doors/PVS if the teammate is within 128 of the victim...
			if (sound_dist <= 0 || dist_sq > snd_dist_sq)
			{
				//out of sound range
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

/*
----------------------------------------
DeathFX

Applies appropriate special effects that occur while the entity is dying
Not to be confused with NPC_RemoveBodyEffects (NPC.cpp), which only applies effect when removing the body
----------------------------------------
*/
extern qboolean Jedi_CultistDestroyer(const gentity_t* self);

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
		//destroyer
		AngleVectors(ent->currentAngles, nullptr, right, nullptr);
		VectorMA(ent->currentOrigin, 10, right, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
		VectorMA(effect_pos, -20, right, effect_pos);
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/cultist1/misc/anger1");
	}

	switch (ent->client->NPC_class)
	{
	case CLASS_MOUSE:
		VectorCopy(ent->currentOrigin, effect_pos);
		effect_pos[2] -= 20;
		G_PlayEffect("env/small_explode", effect_pos);
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/mouse/misc/death1");
		break;

	case CLASS_PROBE:
		VectorCopy(ent->currentOrigin, effect_pos);
		effect_pos[2] += 50;
		G_PlayEffect("explosions/probeexplosion1", effect_pos);
		G_SpawnProbeWreck(ent); // SJE probe wreck (2026-10-16)
		break;

	case CLASS_ATST:
		AngleVectors(ent->currentAngles, nullptr, right, nullptr);
		VectorMA(ent->currentOrigin, 20, right, effect_pos);
		effect_pos[2] += 180;
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
		VectorMA(effect_pos, -40, right, effect_pos);
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
		break;

	case CLASS_SEEKER:
	case CLASS_REMOTE:
		G_PlayEffect("env/small_explode", ent->currentOrigin);
		break;

	case CLASS_GONK:
		VectorCopy(ent->currentOrigin, effect_pos);
		effect_pos[2] -= 5;
		G_SoundOnEnt(ent, CHAN_AUTO, va("sound/chars/gonk/misc/death%d.wav", Q_irand(1, 3)));
		G_PlayEffect("env/med_explode", effect_pos);
		break;

		// should list all remaining droids here, hope I didn't miss any
	case CLASS_R2D2:
		VectorCopy(ent->currentOrigin, effect_pos);
		effect_pos[2] -= 10;
		G_PlayEffect("env/med_explode", effect_pos);
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/mark2/misc/mark2_explo");
		break;

	case CLASS_PROTOCOL: //??
	case CLASS_R5D2:
		VectorCopy(ent->currentOrigin, effect_pos);
		effect_pos[2] -= 10;
		G_PlayEffect("env/med_explode", effect_pos);
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/mark2/misc/mark2_explo");
		break;

	case CLASS_MARK2:
		VectorCopy(ent->currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/mark2/misc/mark2_explo");
		break;

	case CLASS_INTERROGATOR:
		VectorCopy(ent->currentOrigin, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/interrogator/misc/int_droid_explo");
		break;

	case CLASS_MARK1:
		AngleVectors(ent->currentAngles, nullptr, right, nullptr);
		VectorMA(ent->currentOrigin, 10, right, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
		VectorMA(effect_pos, -20, right, effect_pos);
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
		VectorMA(effect_pos, -20, right, effect_pos);
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/mark1/misc/mark1_explo");
		break;

	case CLASS_SENTRY:
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/sentry/misc/sentry_explo");
		VectorCopy(ent->currentOrigin, effect_pos);
		G_PlayEffect("env/med_explode", effect_pos);
		break;

	case CLASS_ROCKETTROOPER:
		AngleVectors(ent->currentAngles, nullptr, right, nullptr);
		VectorMA(ent->currentOrigin, 10, right, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
		VectorMA(effect_pos, -20, right, effect_pos);
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
		VectorMA(effect_pos, -20, right, effect_pos);
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/mark1/misc/mark1_explo");
		break;

	case CLASS_BOBAFETT:
	case CLASS_MANDO:
		AngleVectors(ent->currentAngles, nullptr, right, nullptr);
		VectorMA(ent->currentOrigin, 10, right, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
		VectorMA(effect_pos, -20, right, effect_pos);
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/mark1/misc/mark1_explo");
		break;

	case CLASS_SBD:
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/SBD/misc/death2");
		AngleVectors(ent->currentAngles, nullptr, right, nullptr);
		VectorMA(ent->currentOrigin, 10, right, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
		VectorMA(effect_pos, -20, right, effect_pos);
		break;

	case CLASS_BATTLEDROID:
		VectorCopy(ent->currentOrigin, effect_pos);
		G_PlayEffect("env/small_explode2", effect_pos);
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/battledroid/misc/death2");
		break;

	case CLASS_GALAKMECH:
	case CLASS_ASSASSIN_DROID:
	case CLASS_HAZARD_TROOPER:
		AngleVectors(ent->currentAngles, nullptr, right, nullptr);
		VectorMA(ent->currentOrigin, 10, right, effect_pos);
		effect_pos[2] -= 15;
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
		VectorMA(effect_pos, -20, right, effect_pos);
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
		VectorMA(effect_pos, -20, right, effect_pos);
		G_PlayEffect("explosions/droidexplosion1", effect_pos);
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/mark1/misc/mark1_explo");
		break;

	case CLASS_DROIDEKA:
		VectorCopy(ent->currentOrigin, effect_pos);
		G_PlayEffect("env/small_explode", effect_pos);
		G_SoundOnEnt(ent, CHAN_AUTO, "sound/chars/droideka/foldin");
		break;

	case CLASS_DESANN:
	case CLASS_VADER:
	case CLASS_SITHLORD:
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
	vec3_t point = {}, point_dir = {};
	vec3_t forward = {}, right = {}, up = {};
	vec3_t tangles = {}, tcenter = {};
	int vertical = 0, Forward = 0, lateral = 0;

	// get target forward, right and up
	if (target->client)
	{
		// ignore player's pitch and roll
		VectorSet(tangles, 0, target->currentAngles[YAW], 0);
	}

	AngleVectors(tangles, forward, right, up);

	// get center of target
	VectorAdd(target->absmin, target->absmax, tcenter);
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
	VectorSubtract(tip, tip_old, move);
	if (owner && owner->client)
	{
		VectorMA(move, -0.05f, owner->client->ps.velocity, move); // against its owner: carried along is not swung
	}
	const float way = VectorLength(move);
	if (way < 12.0f || way > 400.0f)
	{
		return; // slower than 240 units/s; or no old place yet
	}
	static gentity_t* sweep_list[MAX_GENTITIES];
	vec3_t mins = {}, maxs = {}, blade = {};
	for (int i = 0; i < 3; i++)
	{
		mins[i] = (base[i] < tip[i] ? base[i] : tip[i]) - 12.0f;
		maxs[i] = (base[i] > tip[i] ? base[i] : tip[i]) + 12.0f;
	}
	VectorSubtract(tip, base, blade);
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
		VectorSubtract(limb->currentOrigin, base, to);
		float t = blade_sq > 0.0f ? DotProduct(to, blade) / blade_sq : 0.0f;
		t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
		VectorMA(base, t, blade, near_pt);
		if (Distance(near_pt, limb->currentOrigin) > 8.0f + limb->maxs[0])
		{
			continue;
		}
		vec3_t add = {};
		float speed = way * 20.0f * 0.35f; // a third of the blade's speed there
		if (speed > 380.0f)
		{
			speed = 380.0f;
		}
		VectorScale(move, speed / way, add);
		add[2] += 80.0f;
		limb->fly_sound_debounce_time = level.time + 300;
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
				ent->nextthink = level.time + 500;
				return;
			}
			if (G_CorpseSeenByPlayer(ent))
			{
				ent->nextthink = level.time + 500; // only removed out of the player's view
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
				ent->nextthink = level.time + 500;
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

extern qboolean G_RagGripSwingPlace(const gentity_t * ent, vec3_t place); // g_main.cpp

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
	limb->clipmask = MASK_SOLID;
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
	vec3_t ab = {}, ap = {}, closest = {};
	VectorSubtract(b, a, ab);
	VectorSubtract(p, a, ap);
	const float len_sq = DotProduct(ab, ab);
	float t = len_sq > 0.001f ? DotProduct(ap, ab) / len_sq : 0.0f;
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

static qboolean G_SaberSliceExcluded(const gentity_t* ent)
{
	if (ent == s_noSliceDying)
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

// the cut table asks whether the body's skeleton has a bone
static int G_SaberSliceHasBone(void* ghl, const char* name)
{
	return gi.G2API_AddBolt(static_cast<CGhoul2Info*>(ghl), name) >= 0;
}

#include "g_limbbody.h" // the cut-off parts as bodies (g_limbBody)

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
		VectorSubtract(point, ent->client->ps.origin, d);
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
	piece->clipmask = MASK_SOLID;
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

// a pistol hit (G_IsPistolWeapon): G_DoGunDismemberment takes an arm or a hand, nothing else (DH 2026-10-31)
static qboolean s_gun_arms_only = qfalse;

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
	}
	return qfalse;
}

static int G_CheckSpecialDeathAnim(gentity_t* self)
{
	int death_anim = -1;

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
		death_anim = BOTH_DEATH_ROLL; //# Death anim from a roll
	}
	else if (PM_FlippingAnim(self->client->ps.legsAnim))
	{
		death_anim = BOTH_DEATH_FLIP; //# Death anim from a flip
	}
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
		switch (self->client->ps.legsAnim)
		{
		case BOTH_KNOCKDOWN1_MD9:
		case BOTH_KNOCKDOWN1:
			if (anim_length - self->client->ps.legsAnimTimer > 100)
			{
				//on our way down
				if (self->client->ps.legsAnimTimer > 600)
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
		case BOTH_PLAYER_PA_3_FLY:
		case BOTH_KNOCKDOWN2:
			if (anim_length - self->client->ps.legsAnimTimer > 700)
			{
				//on our way down
				if (self->client->ps.legsAnimTimer > 600)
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
			if (anim_length - self->client->ps.legsAnimTimer > 100)
			{
				//on our way down
				if (self->client->ps.legsAnimTimer > 1300)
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
		case BOTH_RELEASED:
			if (anim_length - self->client->ps.legsAnimTimer > 300)
			{
				//on our way down
				if (self->client->ps.legsAnimTimer > 350)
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
				vec3_t fwd = {};
				AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
				float thrown = DotProduct(fwd, self->client->ps.velocity);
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
		case BOTH_LK_DL_ST_T_SB_1_L:
			if (self->client->ps.legsAnimTimer < 750)
			{
				//flat
				death_anim = BOTH_DEATH_LYING_DN;
			}
			break;
		case BOTH_GETUP1:
			if (self->client->ps.legsAnimTimer < 350)
			{
				//standing up
			}
			else if (self->client->ps.legsAnimTimer < 800)
			{
				//crouching
				vec3_t fwd = {};
				AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
				float thrown = DotProduct(fwd, self->client->ps.velocity);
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
				if (anim_length - self->client->ps.legsAnimTimer > 450)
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
			if (self->client->ps.legsAnimTimer < 150)
			{
				//standing up
			}
			else if (self->client->ps.legsAnimTimer < 850)
			{
				//crouching
				vec3_t fwd = {};
				AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
				float thrown = DotProduct(fwd, self->client->ps.velocity);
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
				if (anim_length - self->client->ps.legsAnimTimer > 500)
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
			if (self->client->ps.legsAnimTimer < 250)
			{
				//standing up
			}
			else if (self->client->ps.legsAnimTimer < 600)
			{
				//crouching
				vec3_t fwd = {};
				AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
				float thrown = DotProduct(fwd, self->client->ps.velocity);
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
				if (anim_length - self->client->ps.legsAnimTimer > 150)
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
			if (self->client->ps.legsAnimTimer < 250)
			{
				//standing up
			}
			else if (self->client->ps.legsAnimTimer < 600)
			{
				//crouching
				vec3_t fwd = {};
				AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
				float thrown = DotProduct(fwd, self->client->ps.velocity);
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
				if (anim_length - self->client->ps.legsAnimTimer > 850)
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
			if (self->client->ps.legsAnimTimer > 850)
			{
				//lying down
				if (anim_length - self->client->ps.legsAnimTimer > 1500)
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
			if (self->client->ps.legsAnimTimer < 800)
			{
				//crouching
				vec3_t fwd = {};
				AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
				float thrown = DotProduct(fwd, self->client->ps.velocity);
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
				if (anim_length - self->client->ps.legsAnimTimer > 400)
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
			if (self->client->ps.legsAnimTimer < 800)
			{
				//crouching
				vec3_t fwd = {};
				AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
				float thrown = DotProduct(fwd, self->client->ps.velocity);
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
				if (anim_length - self->client->ps.legsAnimTimer > 150)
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
			if (self->client->ps.legsAnimTimer < 325)
			{
				//standing up
			}
			else if (self->client->ps.legsAnimTimer < 725)
			{
				//spinning up
				death_anim = BOTH_DEATH_SPIN_180; //# Death anim when facing backwards
			}
			else if (self->client->ps.legsAnimTimer < 900)
			{
				//crouching
				vec3_t fwd = {};
				AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
				float thrown = DotProduct(fwd, self->client->ps.velocity);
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
				if (anim_length - self->client->ps.legsAnimTimer > 50)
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
			if (self->client->ps.legsAnimTimer < 575)
			{
				//standing up
			}
			else if (self->client->ps.legsAnimTimer < 875)
			{
				//spinning up
				death_anim = BOTH_DEATH_SPIN_180; //# Death anim when facing backwards
			}
			else if (self->client->ps.legsAnimTimer < 900)
			{
				//crouching
				vec3_t fwd = {};
				AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
				float thrown = DotProduct(fwd, self->client->ps.velocity);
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
			if (self->client->ps.legsAnimTimer < 150)
			{
				//standing up
			}
			else if (self->client->ps.legsAnimTimer < 775)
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
			if (self->client->ps.legsAnimTimer < 325)
			{
				//standing up
			}
			else
			{
				//lying down
				if (anim_length - self->client->ps.legsAnimTimer > 150)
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
			if (self->client->ps.legsAnimTimer < 550)
			{
				//standing up
			}
			else if (self->client->ps.legsAnimTimer < 1025)
			{
				//kicking up
				death_anim = BOTH_DEATHBACKWARD2; //backflip
			}
			else
			{
				//lying down
				if (anim_length - self->client->ps.legsAnimTimer > 50)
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
			if (self->client->ps.legsAnimTimer < 225)
			{
				//standing up
			}
			else if (self->client->ps.legsAnimTimer < 425)
			{
				//crouching up
				vec3_t fwd = {};
				AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
				float thrown = DotProduct(fwd, self->client->ps.velocity);
				if (thrown < -150)
				{
					death_anim = BOTH_DEATHBACKWARD1; //# Death anim when crouched and thrown back
				}
				else
				{
					death_anim = BOTH_DEATH_CROUCHED; //# Death anim when crouched
				}
			}
			else if (self->client->ps.legsAnimTimer < 825)
			{
				//flipping up
				death_anim = BOTH_DEATHFORWARD3; //backflip
			}
			else
			{
				//lying down
				if (anim_length - self->client->ps.legsAnimTimer > 225)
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
			if (self->client->ps.legsAnimTimer < 275)
			{
				//standing up
			}
			else if (self->client->ps.legsAnimTimer < 750)
			{
				//flipping
				death_anim = BOTH_DEATH14;
			}
			else
			{
				//lying down
				if (anim_length - self->client->ps.legsAnimTimer > 100)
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
			if (self->client->ps.legsAnimTimer < 1200)
			{
				//standing
			}
			else
			{
				//lying down
				if (anim_length - self->client->ps.legsAnimTimer > 225)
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

static int G_PickDeathAnim(gentity_t* self, vec3_t point, const int damage, int hit_loc)
{
	//FIXME: play dead flop anims on body if in an appropriate _DEAD anim when this func is called
	int death_anim = -1;
	if (hit_loc == HL_NONE)
	{
		hit_loc = G_GetHitLocation(self, point); //self->hit_loc
	}
	//dead flops...if you are already playing a death animation, I guess it can just return directly
	switch (self->client->ps.legsAnim)
	{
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
	case BOTH_DEADFLOP2:
		return BOTH_DEADFLOP2;
	case BOTH_DEATH10: //#
	case BOTH_DEAD10:
	case BOTH_DEATH15: //#
	case BOTH_DEAD15:
	case BOTH_DEADFORWARD1: //# First thrown forward death finished pose
	case BOTH_DEADFORWARD2: //# Second thrown forward death finished pose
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
		return -2;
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
		return -2;
	default:;
	}
	// Not currently playing a death animation, so try and get an appropriate one now.
	if (death_anim == -1)
	{
		death_anim = G_CheckSpecialDeathAnim(self);

		if (death_anim == -1)
		{
			//base on hit_loc
			vec3_t fwd = {};
			AngleVectors(self->currentAngles, fwd, nullptr, nullptr);
			const float thrown = DotProduct(fwd, self->client->ps.velocity);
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
					if (!Q_irand(0, 1))
					{
						death_anim = BOTH_DEATH4; //back: forward
					}
					else
					{
						death_anim = BOTH_DEATH16; //same as 1
					}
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
					if (!Q_irand(0, 1))
					{
						death_anim = BOTH_DEATH4; //back: forward
					}
					else
					{
						death_anim = BOTH_DEATH16; //same as 1
					}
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
		if (death_anim == BOTH_DEADFLOP1
			|| death_anim == BOTH_DEADFLOP2)
		{
			//if don't have deadflop, don't do anything
			death_anim = -1;
		}
		else
		{
			// I guess we'll take what we can get.....
			death_anim = PM_PickAnim(self, BOTH_DEATH1, BOTH_DEATH25);
		}
	}

	return death_anim;
}

int G_CheckLedgeDive(gentity_t* self, const float check_dist, const vec3_t check_vel, const qboolean try_opposite,
	const qboolean try_perp)
{
	//		Intelligent Ledge-Diving Deaths:
	//		If I'm an NPC, check for nearby ledges and fall off it if possible
	//		How should/would/could this interact with knockback if we already have some?
	//		Ideally - apply knockback if there are no ledges or a ledge in that dir
	//		But if there is a ledge and it's not in the dir of my knockback, fall off the ledge instead
	if (!self || !self->client)
	{
		return 0;
	}

	vec3_t fall_forward_dir = {}, fall_right_dir = {};
	vec3_t angles = { 0 };
	int cliff_fall = 0;

	if (check_vel && !VectorCompare(check_vel, vec3_origin))
	{
		//already moving in a dir
		angles[1] = vectoyaw(self->client->ps.velocity);
		AngleVectors(angles, fall_forward_dir, fall_right_dir, nullptr);
	}
	else
	{
		//try forward first
		angles[1] = self->client->ps.viewangles[1];
		AngleVectors(angles, fall_forward_dir, fall_right_dir, nullptr);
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

// A gun head or body shot, set by G_Damage for player_die. The MOD stays the real weapon.
enum
{
	GUN_SHOT_NONE,
	GUN_SHOT_BODY,
	GUN_SHOT_HEAD,
	GUN_SHOT_ARMS // a pistol: an arm or a hand at the most, no head or body gibs (DH 2026-10-31)
};
static int s_die_gun_shot = GUN_SHOT_NONE;

// The MODs the head/body shot weapons fire. Force powers and other non-gun damage can have the attacker as the
// inflictor, so the weapon they hold doesn't make it a gun hit.
static qboolean G_IsGunMOD(const int mod)
{
	switch (mod)
	{
	case MOD_BLASTER:
	case MOD_BLASTER_ALT:
	case MOD_BOWCASTER:
	case MOD_BOWCASTER_ALT:
	case MOD_FLECHETTE:
	case MOD_FLECHETTE_ALT:
	case MOD_REPEATER:
	case MOD_REPEATER_ALT:
	case MOD_DISRUPTOR:
	case MOD_CONC:
	case MOD_CONC_ALT:
	case MOD_Z6_ROTARY_CANNON:
	case MOD_EMPLACED:
	case MOD_ENERGY:
	case MOD_BRYAR:
	case MOD_BRYAR_ALT:
	case MOD_PISTOL:
	case MOD_PISTOL_ALT:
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
	case WP_WRIST_BLASTER:
	case WP_DROIDEKA:
	case WP_JAWA:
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
	case WP_BLASTER_PISTOL:
	case WP_BRYAR_PISTOL:
	case WP_SBD_PISTOL:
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

qboolean G_RagDollDisallowedClass(const class_t npc_class)
{
	switch (npc_class)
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
/*
==================
player_die
==================
*/
// award streaks (DH 2026-10-25, g_awardStreaks 1; 0 = the old awards): every 4th kill in a row without dying plays
// "excellent", every 4th kill of a saber user with saber offense 3 or more (without dying) "impressive", and every 4th
// death in a row without a kill "humiliation". The cgame plays them when the counters change (cg_awardsounds 1).
#define AWARD_STREAK		4
#define AWARD_STREAKS_ON	(g_awardStreaks && g_awardStreaks->integer)
static int s_awardKills[MAX_CLIENTS];
static int s_awardSaberKills[MAX_CLIENTS];
static int s_awardDeaths[MAX_CLIENTS];

// award sounds are only for the player who earned them: NPCs never get one (Jace 2026-11-05)
static qboolean G_AwardHuman(const gentity_t* ent)
{
	return ent && ent->client && ent->s.number == 0 ? qtrue : qfalse;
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
	if (self->client->ps.weapon == WP_SABER && self->client->ps.forcePowerLevel[FP_SABER_OFFENSE] >= FORCE_LEVEL_3
		&& ++s_awardSaberKills[a] % AWARD_STREAK == 0 && G_AwardHuman(attacker))
	{
		attacker->client->ps.persistant[PERS_IMPRESSIVE_COUNT]++;
		attacker->client->rewardTime = level.time + REWARD_SPRITE_TIME;
	}
}

extern void G_Shop_Died(gentity_t* victim, gentity_t* attacker);

extern void G_DynDiffDeath(const gentity_t* self, const gentity_t* attacker); // wp_saberblocking.cpp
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
		if (!(droid_cut_stays->integer && self->saberSliceCount > 0
			&& (droid_class == CLASS_PROTOCOL || droid_class == CLASS_R2D2 || droid_class == CLASS_R5D2 || droid_class == CLASS_GONK
				|| droid_class == CLASS_MOUSE)))
		{
			DeathFX(self);
		}
	}

	// SJE probe wreck: the probe's own body goes behind its explosion, its burnt wreck model lies on the floor
	// (DH 2026-11-16: the intact body stayed floating above its wreck while the player looked at it). Hidden and
	// not solid now; DeadThink frees a hidden body once no death script runs. A probe that holds a key stays.
	if (self->client->NPC_class == CLASS_PROBE && !self->message)
	{
		self->takedamage = qfalse;
		self->client->ps.eFlags |= EF_NODRAW;
		self->s.eFlags |= EF_NODRAW;
		self->contents = 0;
		gi.linkentity(self);
	}
}

qboolean G_CheckForStrongAttackMomentum(const gentity_t* self)
{
	//see if our saber attack has too much momentum to be interrupted
	if (PM_PowerLevelForSaberAnim(&self->client->ps) > FORCE_LEVEL_2)
	{
		//strong attacks can't be interrupted
		if (PM_InAnimForSaberMove(self->client->ps.torsoAnim, self->client->ps.saberMove))
		{
			//our saberMove was not already interupted by some other anim (like pain)
			if (PM_SaberInStart(self->client->ps.saberMove))
			{
				const float anim_length = PM_AnimLength(self->client->clientInfo.animFileIndex,
					static_cast<animNumber_t>(self->client->ps.torsoAnim));
				if (anim_length - self->client->ps.torsoAnimTimer > 750)
				{
					//start anim is already 3/4 of a second into it, can't interrupt it now
					return qtrue;
				}
			}
			else if (PM_SaberInReturn(self->client->ps.saberMove))
			{
				if (self->client->ps.torsoAnimTimer > 750)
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

void PlayerPain(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, const vec3_t point, const int damage,
	const int mod,
	const int hit_loc)
{
	if (self->client->NPC_class == CLASS_ATST)
	{
		//different kind of pain checking altogether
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
	}
	else
	{
		// play an apropriate pain sound
		if (level.time > self->painDebounceTime && !(self->flags & FL_GODMODE))
		{
			//first time hit this frame and not in godmode
			self->client->ps.damageEvent++;
			if (!Q3_TaskIDPending(self, TID_CHAN_VOICE))
			{
				if (self->client->damage_blood)
				{
					//took damage myself, not just armor
					if (mod == MOD_GAS)
					{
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
		if (damage != -1 && (mod == MOD_MELEE || damage == 0 || Q_irand(0, 10) <= damage && self->client->
			damage_blood))
		{
			//-1 == don't play pain anim
			if (((mod == MOD_SABER || mod == MOD_MELEE) && self->client->damage_blood || mod == MOD_CRUSH) && (self->s
				.weapon == WP_SABER || self->s.weapon == WP_MELEE || cg.renderingThirdPerson))
				//FIXME: not only if using saber, but if in third person at all?  But then 1st/third person functionality is different...
			{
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
						//took a lot of damage in 1 hit //or took 2 hits in quick succession
						self->aimDebounceTime = level.time + self->client->ps.torsoAnimTimer;
						self->client->ps.pm_time = self->client->ps.torsoAnimTimer;
						self->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;
					}
					self->client->ps.weaponTime = self->client->ps.torsoAnimTimer;
					self->attackDebounceTime = level.time + self->client->ps.torsoAnimTimer;
				}
				self->painDebounceTime = level.time + self->client->ps.torsoAnimTimer;
			}
		}
	}
	if (mod != MOD_GAS && self->painDebounceTime <= level.time)
	{
		self->painDebounceTime = level.time + 700;
	}
}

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
				return static_cast<int>(static_cast<float>(damage) * 0.75f);
			}
			return 0;
		}

		// If The Shield Is Up, He Ignores These Damage Types
		//----------------------------------------------------
		if (mod == MOD_SABER || mod == MOD_FLECHETTE || mod == MOD_FLECHETTE_ALT || mod == MOD_DISRUPTOR || mod ==
			MOD_LIGHTNING_STRIKE)
		{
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
			save = ceil(static_cast<float>(damage) * ARMOR_PROTECTION);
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

	client->ps.stats[STAT_ARMOR] -= save;

	return save;
}

extern void NPC_SetPainEvent(gentity_t* self);
extern qboolean PM_FaceProtectAnim(int anim);
extern qboolean Boba_StopKnockdown(gentity_t* self, const gentity_t* pusher, const vec3_t push_dir,
	qboolean force_knockdown = qfalse);
extern qboolean Jedi_StopKnockdown(gentity_t* self, const vec3_t push_dir);

void G_Knockdown(gentity_t* self, gentity_t* attacker, const vec3_t push_dir, float strength, const qboolean breakSaberLock)
{
	if (!self || !self->client)
	{
		return;
	}

	if (self->client->ps.repulseChargeStart || self->client->ps.forcePowersActive & (1 << FP_DARK_STASIS | 1 << FP_PROJECTION))
	{
		return; // charging Force Repulse, Dark Stasis or Force Projection active: can't be knocked down
	}

	if (self->client->NPC_class == CLASS_ROCKETTROOPER)
	{
		return;
	}

	//already on the ground (a kick puts them in the knockdown anim before calling this): too late to dodge it,
	//or they would flip straight up off the floor
	const qboolean already_down = PM_InKnockDown(&self->client->ps);

	if (!already_down && Boba_StopKnockdown(self, attacker, push_dir))
	{
		return;
	}
	if (!already_down && Jedi_StopKnockdown(self, push_dir))
	{
		//They can sometimes backflip instead of be knocked down
		return;
	}
	if (PM_LockedAnim(self->client->ps.legsAnim))
	{
		//stuck doing something else
		return;
	}
	if (Rosh_BeingHealed(self))
	{
		return;
	}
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
		if (!self->s.number)
		{
			NPC_SetPainEvent(self);
		}
		else
		{
			GEntity_PainFunc(self, attacker, attacker, self->currentOrigin, 0, MOD_MELEE);
		}

		G_CheckLedgeDive(self, 72, push_dir, qfalse, qfalse);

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
		}

		if (!PM_RollingAnim(self->client->ps.legsAnim)
			&& !PM_InKnockDown(&self->client->ps))
		{
			int knock_anim = 0;
			if (!self->s.number && strength < 300)
			{
				//player only knocked down if pushed *hard*
				return;
			}
			if (PM_CrouchAnim(self->client->ps.legsAnim))
			{
				//crouched knockdown
				knock_anim = BOTH_KNOCKDOWN4;
			}
			else
			{
				//plain old knockdown
				vec3_t p_l_fwd = {};
				const vec3_t p_l_angles = { 0, self->client->ps.viewangles[YAW], 0 };
				AngleVectors(p_l_angles, p_l_fwd, nullptr, nullptr);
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
				self->client->ps.legsAnimTimer += add_time;
				self->client->ps.torsoAnimTimer += add_time;
			}
			else
			{
				//player holds extra long so you have more time to decide to do the quick getup
				if (PM_KnockDownAnim(self->client->ps.legsAnim))
				{
					if (!self->NPC)
					{
						self->client->ps.legsAnimTimer += PLAYER_KNOCKDOWN_HOLD_EXTRA_TIME;
						self->client->ps.torsoAnimTimer += PLAYER_KNOCKDOWN_HOLD_EXTRA_TIME;
					}
					else
					{
						self->client->ps.legsAnimTimer += NPC_KNOCKDOWN_HOLD_EXTRA_TIME;
						self->client->ps.torsoAnimTimer += NPC_KNOCKDOWN_HOLD_EXTRA_TIME;
					}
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

	//already on the ground: too late to dodge it (see G_Knockdown)
	const qboolean already_down = PM_InKnockDown(&self->client->ps);

	if (!already_down && Boba_StopKnockdown(self, attacker, push_dir, qfalse))
	{
		return;
	}
	if (!already_down && Jedi_StopKnockdown(self, push_dir))
	{
		//They can sometimes backflip instead of be knocked down
		return;
	}
	if (PM_LockedAnim(self->client->ps.legsAnim))
	{
		//stuck doing something else
		return;
	}
	if (Rosh_BeingHealed(self))
	{
		return;
	}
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
		NPC_SetPainEvent(self);
		G_CheckLedgeDive(self, 72, push_dir, qfalse, qfalse);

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
		}

		if (!PM_RollingAnim(self->client->ps.legsAnim)
			&& !PM_InKnockDown(&self->client->ps))
		{
			int knock_anim = 0;

			if (PM_CrouchAnim(self->client->ps.legsAnim))
			{
				//crouched knockdown
				knock_anim = BOTH_KNOCKDOWN4;
			}
			else
			{
				//plain old knockdown
				vec3_t p_l_fwd = {};
				const vec3_t p_l_angles = { 0, self->client->ps.viewangles[YAW], 0 };
				AngleVectors(p_l_angles, p_l_fwd, nullptr, nullptr);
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
				self->client->ps.legsAnimTimer += add_time;
				self->client->ps.torsoAnimTimer += add_time;
			}
			else
			{
				//player holds extra long so you have more time to decide to do the quick getup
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
		if (!cg.renderingThirdPerson || cg.zoomMode)
		{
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
	if (targ->physicsBounce > 0.0f)
	{
		mass = targ->physicsBounce;
	}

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

		VectorCopy(targ->currentOrigin, targ->s.pos.trBase);
		targ->s.pos.trTime = level.time;
	}

	// ---------------------------------------------------------
	// Knockback movement timer
	// ---------------------------------------------------------
	if (targ->client != nullptr &&
		targ->client->ps.pm_time == 0)
	{
		int t = static_cast<int>(knockback * 2.0f);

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
static int G_LocationDamage(const vec3_t point, const gentity_t* targ, int take)
{
	vec3_t bullet_path = {};
	vec3_t bullet_angle = {};

	// First things first.  If we're not damaging them, why are we here?
	if (!take)
	{
		return 0;
	}

	// Point[2] is the REAL world Z. We want Z relative to the clients feet

	// Where the feet are at [real Z]
	const int client_feet_z = targ->currentOrigin[2] + targ->mins[2];
	// How tall the client is [Relative Z]
	const int client_height = targ->maxs[2] - targ->mins[2];
	// Where the bullet struck [Relative Z]
	const int bullet_height = point[2] - client_feet_z;
	// Get a vector aiming from the client to the bullet hit
	VectorSubtract(targ->currentOrigin, point, bullet_path);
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
	vec3_t start = {}, end = {};
	trace_t tr;

	VectorMA(self->currentOrigin, check_dist, fall_check_dir, end);
	//Should have clip burshes masked out by now and have bbox resized to death size
	gi.trace(&tr, self->currentOrigin, self->mins, self->maxs, end, self->s.number, self->clipmask,
		static_cast<EG2_Collision>(0), 0);
	if (tr.allsolid || tr.startsolid)
	{
		return 0;
	}
	VectorCopy(tr.endpos, start);
	VectorCopy(start, end);
	end[2] -= 256;

	gi.trace(&tr, start, self->mins, self->maxs, end, self->s.number, self->clipmask, static_cast<EG2_Collision>(0), 0);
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
static void G_DeathImpulse(gentity_t* targ, const gentity_t* inflictor, const vec3_t dir, const int damage,
	const int dflags, const int mod)
{
	static cvar_t* g_deathImpulse = nullptr;
	float speed = 0.0f, lift = 0.0f;
	vec3_t d = {}, push = {};

	if (!g_deathImpulse)
	{
		g_deathImpulse = gi.cvar("g_deathImpulse", "1", CVAR_ARCHIVE);
	}
	if (!targ || !targ->client || g_deathImpulse->value <= 0.0f || G_IsRidingVehicle(targ)
		|| G_RagDollDisallowedClass(targ->client->NPC_class))
	{
		return;
	}
	switch (targ->client->NPC_class)
	{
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
		speed = 240.0f + 1.5f * damage; // explosions (softer, Jace 2026-11-04)
		if (speed > 380.0f) speed = 380.0f;
		lift = 170.0f;
		break;
	case MOD_SNIPER: case MOD_CONC_ALT: case MOD_BOWCASTER: case MOD_BOWCASTER_ALT: case MOD_FLECHETTE:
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
		VectorSubtract(targ->currentOrigin, inflictor->currentOrigin, d);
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
	VectorScale(d, speed * g_deathImpulse->value, push);
	push[2] = lift * g_deathImpulse->value;
	// Jace 2026-11-04: the throw replaces the knockback G_Damage already gave the body (it was added on top of it)
	targ->client->ps.velocity[0] = push[0];
	targ->client->ps.velocity[1] = push[1];
	if (targ->client->ps.velocity[2] < push[2])
	{
		targ->client->ps.velocity[2] = push[2];
	}
	targ->client->ps.groundEntityNum = ENTITYNUM_NONE;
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
					limb->clipmask = MASK_SOLID;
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

	// use the midpoint of the bounds instead of the origin, because
	// bmodels may have their origin at 0,0,0
	VectorAdd(targ->absmin, targ->absmax, midpoint);
	VectorScale(midpoint, 0.5, midpoint);

	VectorCopy(midpoint, dest);
	gi.trace(&tr, origin, vec3_origin, vec3_origin, dest, ENTITYNUM_NONE, MASK_SOLID, static_cast<EG2_Collision>(0), 0);
	if (tr.fraction == 1.0 && cant_hit_ent || tr.entityNum == targ->s.number)
		// if we also test the entityNum's we can bust up bbrushes better!
		return qtrue;

	// this should probably check in the plane of projection,
	// rather than in world coordinate, and also include Z
	VectorCopy(midpoint, dest);
	dest[0] += 15.0;
	dest[1] += 15.0;
	gi.trace(&tr, origin, vec3_origin, vec3_origin, dest, ENTITYNUM_NONE, MASK_SOLID, static_cast<EG2_Collision>(0), 0);
	if (tr.fraction == 1.0 && cant_hit_ent || tr.entityNum == targ->s.number)
		return qtrue;

	VectorCopy(midpoint, dest);
	dest[0] += 15.0;
	dest[1] -= 15.0;
	gi.trace(&tr, origin, vec3_origin, vec3_origin, dest, ENTITYNUM_NONE, MASK_SOLID, static_cast<EG2_Collision>(0), 0);
	if (tr.fraction == 1.0 && cant_hit_ent || tr.entityNum == targ->s.number)
		return qtrue;

	VectorCopy(midpoint, dest);
	dest[0] -= 15.0;
	dest[1] += 15.0;
	gi.trace(&tr, origin, vec3_origin, vec3_origin, dest, ENTITYNUM_NONE, MASK_SOLID, static_cast<EG2_Collision>(0), 0);
	if (tr.fraction == 1.0 && cant_hit_ent || tr.entityNum == targ->s.number)
		return qtrue;

	VectorCopy(midpoint, dest);
	dest[0] -= 15.0;
	dest[1] -= 15.0;
	gi.trace(&tr, origin, vec3_origin, vec3_origin, dest, ENTITYNUM_NONE, MASK_SOLID, static_cast<EG2_Collision>(0), 0);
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

void AddFatigueKillBonus(const gentity_t* attacker, const gentity_t* victim, const int means_of_death)
{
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
		WP_ForcePowerRegenerate(attacker, FATIGUE_HURTBONUSMAX);
	}
	else
	{
		//add bonus
		WP_BlockPointsRegenerate(attacker, FATIGUE_KILLBONUS);
		WP_ForcePowerRegenerate(attacker, FATIGUE_KILLBONUS);
	}

	if (attacker->client->ps.saberFatigueChainCount >= MISHAPLEVEL_HEAVY)
	{
		attacker->client->ps.saberFatigueChainCount = MISHAPLEVEL_MIN;
	}
}

void AddFatigueMeleeBonus(const gentity_t* attacker, const gentity_t* victim)
{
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

	if (attacker->client->ps.saberFatigueChainCount >= MISHAPLEVEL_HEAVY)
	{
		attacker->client->ps.saberFatigueChainCount = MISHAPLEVEL_MIN;
	}
}

void AddFatigueHurtBonus(const gentity_t* attacker, const gentity_t* victim, const int mod)
{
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
		//add bonus
		WP_BlockPointsRegenerate(attacker, FATIGUE_SMALLBONUS);
		WP_ForcePowerRegenerate(attacker, FATIGUE_DAMAGEBONUS);
	}
	else
	{
		//add bonus
		WP_BlockPointsRegenerate(attacker, FATIGUE_HURTBONUS);
		WP_ForcePowerRegenerate(attacker, FATIGUE_HURTBONUS);
	}

	if (attacker->client->ps.saberFatigueChainCount >= MISHAPLEVEL_HEAVY)
	{
		attacker->client->ps.saberFatigueChainCount = MISHAPLEVEL_MIN;
	}
}

void AddFatigueHurtBonusMax(const gentity_t* attacker, const gentity_t* victim, const int mod)
{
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
qboolean G_NPCIsMissionCritical(const gentity_t* ent)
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
			"jan", "jan2", "lando",
			"prisoner", "prisoner2", "prisoner3", "prisoner4", "prisoner5", "prisoner6", "prisoner7", "prisoner8",
			"elder", "elder2", "elder3", "elder4", "elder5", "elder6", "elder7", "elder8"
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
