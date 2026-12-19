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

// g_weapon.c
// perform the server side effects of a weapon firing

#include "g_local.h"
#include "g_functions.h"
#include "anims.h"
#include "b_local.h"
#include "wp_saber.h"
#include "g_vehicles.h"
#include "w_local.h"
#include "../cgame/cg_local.h"

vec3_t forward_vec, vright_vec, up;
vec3_t muzzle;
vec3_t muzzle2;

gentity_t* ent_list[MAX_GENTITIES];
extern qboolean PM_RunningAnim(int anim);
extern qboolean PM_WalkingAnim(int anim);
extern qboolean PM_InKnockDown(const playerState_t* ps);
extern Vehicle_t* G_IsRidingVehicle(const gentity_t* pEnt);
extern qboolean WalkCheck(const gentity_t* self);
extern qboolean PM_ReloadAnim(int anim);
extern qboolean PM_WeponRestAnim(int anim);
extern int fire_deley_time();
extern qboolean IsHoldingReloadableGun(const gentity_t* ent);

// some naughty little things that are used cg side
int g_rocketLockEntNum = ENTITYNUM_NONE;
int g_rocketLockTime = 0;
int g_rocketSlackTime = 0;

// Weapon Helper Functions
float weaponSpeed[WP_NUM_WEAPONS][2] =
{
	{ 0, 0 }, //WP_NONE,
	{ 0, 0 },
	//WP_SABER,				 // NOTE: lots of code assumes this is the first weapon (... which is crap) so be careful -Ste.
	{ BRYAR_PISTOL_VEL,BRYAR_PISTOL_VEL }, //WP_BLASTER_PISTOL,
	{ BLASTER_VELOCITY,BLASTER_VELOCITY }, //WP_BLASTER,
	{ Q3_INFINITE,Q3_INFINITE }, //WP_DISRUPTOR,
	{ BOWCASTER_VELOCITY,BOWCASTER_VELOCITY }, //WP_BOWCASTER,
	{ REPEATER_VELOCITY,REPEATER_ALT_VELOCITY }, //WP_REPEATER,
	{ DEMP2_VELOCITY,DEMP2_ALT_RANGE }, //WP_DEMP2,
	{ FLECHETTE_VEL,FLECHETTE_MINE_VEL }, //WP_FLECHETTE,
	{ ROCKET_VELOCITY,ROCKET_ALT_VELOCITY }, //WP_ROCKET_LAUNCHER,
	{ TD_VELOCITY,TD_ALT_VELOCITY }, //WP_THERMAL,
	{ 0, 0 }, //WP_TRIP_MINE,
	{ 0, 0 }, //WP_DET_PACK,
	{ CONC_VELOCITY,Q3_INFINITE }, //WP_CONCUSSION,
	{ 0, 0 }, //WP_MELEE,			// Any ol' melee attack
	{ 0, 0 }, //WP_STUN_BATON,
	{ BRYAR_PISTOL_VEL,BRYAR_PISTOL_VEL }, //WP_BRYAR_PISTOL,
	{ BRYAR_PISTOL_VEL,BRYAR_PISTOL_VEL }, //WP_SBD_PISTOL,
	{ CLONECOMMANDO_VELOCITY, CLONECOMMANDO_VELOCITY }, // WP_WRIST_BLASTER
	{ EMPLACED_VEL,EMPLACED_VEL }, //WP_EMPLACED_GUN,
	{ BLASTER_VELOCITY, BLASTER_VELOCITY }, // WP_DROIDEKA
	{ BRYAR_PISTOL_VEL,BRYAR_PISTOL_VEL }, //WP_BOT_LASER,		// Probe droid	- Laser blast
	{ 0, 0 }, //WP_TURRET,			// turret guns
	{ ATST_MAIN_VEL,ATST_MAIN_VEL }, //WP_ATST_MAIN,
	{ ATST_SIDE_MAIN_VELOCITY,ATST_SIDE_ALT_NPC_VELOCITY }, //WP_ATST_SIDE,
	{ EMPLACED_VEL,EMPLACED_VEL }, //WP_TIE_FIGHTER,
	{ EMPLACED_VEL,REPEATER_ALT_VELOCITY }, //WP_RAPID_FIRE_CONC,
	{ BRYAR_PISTOL_VEL,BRYAR_PISTOL_VEL }, //WP_JAWA,
	{ TUSKEN_RIFLE_VEL,TUSKEN_RIFLE_VEL }, //WP_TUSKEN_RIFLE,
	{ 0, 0 }, //WP_TUSKEN_STAFF,
	{ 0, 0 }, //WP_SCEPTER,
	{ 0, 0 }, //WP_NOGHRI_STICK,
	{ Z6_ROTARY_CANNON_VELOCITY, Z6_ROTARY_CANNON_VELOCITY }, //WP_Z6_ROTARY_CANNON,
};

float WP_SpeedOfMissileForWeapon(const int wp, const qboolean alt_fire)
{
	if (alt_fire)
	{
		return weaponSpeed[wp][1];
	}
	return weaponSpeed[wp][0];
}

//-----------------------------------------------------------------------------
void WP_TraceSetStart(const gentity_t* ent, vec3_t start)
//-----------------------------------------------------------------------------
{
	//make sure our start point isn't on the other side of a wall
	trace_t tr;
	vec3_t ent_mins = {}, newstart = {};
	vec3_t ent_maxs = {};

	VectorSet(ent_maxs, 5, 5, 5);
	VectorScale(ent_maxs, -1, ent_mins);

	if (!ent->client)
	{
		return;
	}

	VectorCopy(ent->currentOrigin, newstart);
	newstart[2] = start[2]; // force newstart to be on the same plane as the muzzle ( start )

	gi.trace(&tr, newstart, ent_mins, ent_maxs, start, ent->s.number, MASK_SOLID | CONTENTS_SHOTCLIP,
		static_cast<EG2_Collision>(0), 0);

	if (tr.startsolid || tr.allsolid)
	{
		// there is a problem here..
		return;
	}

	if (tr.fraction < 1.0f)
	{
		VectorCopy(tr.endpos, start);
	}
}

//-----------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------------
// Weapon variants (2026-10-31, DH: every gunner NPC its own gun, the SJE guns; see weapons.h)
// ---------------------------------------------------------------------------------------------------------------
extern cvar_t* g_weaponVariants;
extern void G_CreateG2AttachedWeaponModel(gentity_t* ent, const char* ps_weapon_model, int bolt_num, int weapon_num);

// the means of death a base weapon's shots do (so a variant only scales its own gun's damage)
static bool WV_ModOfWeapon(const int weapon, const int mod)
{
	switch (weapon)
	{
	case WP_BLASTER_PISTOL:
		return mod == MOD_BRYAR || mod == MOD_BRYAR_ALT;
	case WP_BLASTER:
		return mod == MOD_BLASTER || mod == MOD_BLASTER_ALT;
	case WP_DISRUPTOR:
		return mod == MOD_DISRUPTOR || mod == MOD_SNIPER;
	case WP_BOWCASTER:
		return mod == MOD_BOWCASTER || mod == MOD_BOWCASTER_ALT;
	case WP_REPEATER:
		return mod == MOD_REPEATER || mod == MOD_REPEATER_ALT;
	case WP_DEMP2:
		return mod == MOD_DEMP2 || mod == MOD_DEMP2_ALT;
	case WP_FLECHETTE:
		return mod == MOD_FLECHETTE || mod == MOD_FLECHETTE_ALT;
	case WP_ROCKET_LAUNCHER:
		return mod == MOD_ROCKET || mod == MOD_ROCKET_ALT;
	case WP_CONCUSSION:
		return mod == MOD_CONC || mod == MOD_CONC_ALT;
	default:
		return qfalse;
	}
}

static bool WV_IsAltMod(const int mod)
{
	return mod == MOD_BRYAR_ALT || mod == MOD_BLASTER_ALT || mod == MOD_SNIPER || mod == MOD_BOWCASTER_ALT
		|| mod == MOD_REPEATER_ALT || mod == MOD_DEMP2_ALT || mod == MOD_FLECHETTE_ALT || mod == MOD_ROCKET_ALT
		|| mod == MOD_CONC_ALT;
}

// G_Damage: a shot from a variant gun does the variant's share of the base weapon's damage
int G_WeaponVariantDamage(const gentity_t* inflictor, const gentity_t* attacker, const int damage, const int mod)
{
	const weaponVariant_t* wv = nullptr;

	if (damage <= 0)
	{
		return damage;
	}
	if (inflictor && inflictor->s.eType == ET_MISSILE && inflictor->s.weaponVariant)
	{
		wv = BG_GetWeaponVariant(inflictor->s.weaponVariant, inflictor->s.weapon); // a shot: the variant it was fired with
	}
	else if (attacker && attacker->client && (!inflictor || inflictor == attacker))
	{
		wv = BG_GetWeaponVariant(attacker->client->ps.weaponVariant, attacker->client->ps.weapon); // an instant hit
	}
	if (!wv || !WV_ModOfWeapon(wv->baseWeapon, mod))
	{
		return damage;
	}
	const int d = static_cast<int>(damage * wv->fire[WV_IsAltMod(mod) ? 1 : 0].damageScale + 0.5f);
	return d < 1 ? 1 : d;
}

static unsigned WV_NameHash(const char* name)
{
	unsigned h = 5381;

	if (!name)
	{
		return 0;
	}
	while (*name)
	{
		const unsigned char c = static_cast<unsigned char>(*name);
		h = h * 33 + static_cast<unsigned>(c >= 'A' && c <= 'Z' ? c + 32 : c);
		name++;
	}
	return h;
}

// stormtroopers keep the stock gun (2026-11-10, DH): the stormtrooper NPC types never get a weapon variant, so plain
// troopers carry the stock E-11 and officers / commanders / snipers / rocket troopers the stock version of their own
// gun. Matched by NPC type, not class: CLASS_STORMTROOPER is also used by mercs, Lando, droids and others.
// A "_nina" suffix counts as the same type.
// droids keep their stock guns too, never a variant (JKG) gun (Jace 2026-12-17)
static qboolean WV_IsDroidClass(const int npc_class)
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

static qboolean WV_IsStormtrooper(const gentity_t* ent)
{
	static const char* const st_types[] = {
		"stormtrooper", "stormtrooper2", "stormtrooper_blue", "stormtrooper_red",
		"snowtrooper", "snowtrooper2", "elitetrooper", "elitetrooper2",
		"stofficer", "stofficer2", "stofficeralt", "stcommander", "etofficer", "etcommander",
		"st_sniper", "sniper_stormtrooper", "rockettrooper", "rockettrooper_ver1",
		"jan", "jan2", "janjk2" // Jan Ors keeps her own gun too (Jace 2026-12-12)
	};
	if (!ent->NPC_type || !ent->NPC_type[0])
	{
		return qfalse;
	}
	char type[64] = {};
	Q_strncpyz(type, ent->NPC_type, sizeof type);
	const size_t len = strlen(type);
	if (len > 5 && !Q_stricmp(type + len - 5, "_nina"))
	{
		type[len - 5] = '\0';
	}
	for (const char* const st : st_types)
	{
		if (!Q_stricmp(type, st))
		{
			return qtrue;
		}
	}
	return qfalse;
}

// the least used variant of this base weapon among the living; ties go by the NPC type (and entity number)
static int WV_PickVariant(const gentity_t* self, const int weapon)
{
	static int used[MAX_WEAPON_VARIANTS];
	int candidates[MAX_WEAPON_VARIANTS] = {};
	int num_candidates = 0;
	int least = 0x7fffffff;
	const int family = BG_WeaponVariantFamily(weapon);

	memset(used, 0, sizeof used);
	for (int i = 0; i < globals.num_entities; i++)
	{
		if (!PInUse(i))
		{
			continue;
		}
		const gentity_t* other = &g_entities[i];

		if (other == self || !other->client || other->health <= 0)
		{
			continue; // a dead NPC's gun is free again
		}
		if (other->client->ps.weaponVariant > 0 && other->client->ps.weaponVariant < bgNumWeaponVariants)
		{
			used[other->client->ps.weaponVariant]++;
		}
	}

	for (int v = 1; v < bgNumWeaponVariants; v++)
	{
		if (bgWeaponVariants[v].baseWeapon != family || !bgWeaponVariants[v].npcUse)
		{
			continue;
		}
		if (used[v] < least)
		{
			least = used[v];
			num_candidates = 0;
		}
		if (used[v] == least)
		{
			candidates[num_candidates++] = v;
		}
	}
	if (!num_candidates)
	{
		return 0;
	}
	return candidates[(WV_NameHash(self->NPC_type) + static_cast<unsigned>(self->s.number) * 7u) % static_cast<unsigned>(num_candidates)];
}

// ---------------------------------------------------------------------------------------------------------------
// Personal shields (2026-11-16, DH; from Jedi Knight Galaxies, see weapons.h / ext_data/sje_shields.dat)
// ---------------------------------------------------------------------------------------------------------------
extern cvar_t* g_npcShields;
extern Vehicle_t* G_IsRidingVehicle(const gentity_t* pEnt);

// what a shield stops: guns and explosions (not sabers, melee, Force powers, falls, the environment, fire / gas ticks)
static qboolean G_PersonalShieldBlocks(const int mod)
{
	switch (mod)
	{
	case MOD_BRYAR:
	case MOD_BRYAR_ALT:
	case MOD_BLASTER:
	case MOD_BLASTER_ALT:
	case MOD_DISRUPTOR:
	case MOD_SNIPER:
	case MOD_BOWCASTER:
	case MOD_BOWCASTER_ALT:
	case MOD_REPEATER:
	case MOD_REPEATER_ALT:
	case MOD_DEMP2:
	case MOD_DEMP2_ALT:
	case MOD_FLECHETTE:
	case MOD_FLECHETTE_ALT:
	case MOD_ROCKET:
	case MOD_ROCKET_ALT:
	case MOD_CONC:
	case MOD_CONC_ALT:
	case MOD_THERMAL:
	case MOD_THERMAL_ALT:
	case MOD_DETPACK:
	case MOD_LASERTRIP:
	case MOD_LASERTRIP_ALT:
	case MOD_SEEKER:
	case MOD_EMPLACED:
	case MOD_EXPLOSIVE:
	case MOD_EXPLOSIVE_SPLASH:
	case MOD_ENERGY:
	case MOD_ENERGY_SPLASH:
	case MOD_HEADSHOT:
	case MOD_BODYSHOT:
	case MOD_PISTOL:
	case MOD_PISTOL_ALT:
	case MOD_Z6_ROTARY_CANNON:
		return qtrue;
	default:
		return qfalse;
	}
}

static const personalShield_t* G_PersonalShield(const gentity_t* ent)
{
	return ent && ent->shieldType > 0 && ent->shieldType < bgNumPersonalShields ? &bgPersonalShields[ent->shieldType] : nullptr;
}

// put a shield on (0 = take it off): full charge
void G_PersonalShieldEquip(gentity_t* ent, const int type)
{
	const personalShield_t* sh = nullptr;

	ent->shieldType = type > 0 && type < bgNumPersonalShields ? type : 0;
	sh = G_PersonalShield(ent);
	ent->shieldCharge = sh ? sh->capacity : 0;
	ent->shieldRecharging = 0;
	ent->shieldLastHit = 0;
	if (sh && sh->equipSound[0])
	{
		G_SoundOnEnt(ent, CHAN_AUTO, sh->equipSound);
	}
}

// G_Damage, before the health goes down: the shield takes what it can of a gun / explosion hit; returns what is left
int G_PersonalShieldAbsorb(gentity_t* targ, const gentity_t* inflictor, const int mod, int take, const int dflags, const vec3_t dir)
{
	const personalShield_t* sh = G_PersonalShield(targ);
	int absorbed = 0;

	if (!sh || take <= 0 || !targ->client || targ->health <= 0 || targ->shieldCharge <= 0 || inflictor == targ
		|| dflags & DAMAGE_NO_PROTECTION || !G_PersonalShieldBlocks(mod))
	{
		if (sh && take > 0 && targ->health > 0 && inflictor != targ && G_PersonalShieldBlocks(mod))
		{
			targ->shieldLastHit = level.time; // an empty shield still waits out its cooldown
			targ->shieldRecharging = 0;
		}
		return take;
	}
	absorbed = take < targ->shieldCharge ? take : targ->shieldCharge;
	targ->shieldCharge -= absorbed;
	targ->shieldLastHit = level.time;
	targ->shieldRecharging = 0;

	{
		// the shield shell flash (CG_PlayerShieldHit) and a hit sound
		gentity_t* ev = G_TempEntity(targ->currentOrigin, EV_SHIELD_HIT);
		vec3_t d = { 0, 0, 1 };

		if (dir && VectorLengthSquared(dir) > 0.0f)
		{
			VectorCopy(dir, d);
			VectorNormalize(d);
		}
		ev->s.otherEntityNum = targ->s.number;
		ev->s.eventParm = DirToByte(d);
		ev->s.time2 = absorbed;
		G_SoundOnEnt(targ, CHAN_AUTO, va("sound/weapons/shield/shieldhit%d.mp3", Q_irand(1, 6)));
	}
	if (targ->shieldCharge <= 0 && sh->brokenSound[0])
	{
		G_SoundOnEnt(targ, CHAN_AUTO, sh->brokenSound);
	}
	return take - absorbed;
}

// every think (G_WeaponVariantThink): recharging, NPCs' shields (g_npcShields)
void G_PersonalShieldThink(gentity_t* ent)
{
	gclient_t* cl = ent->client;
	const personalShield_t* sh = nullptr;

	if (!cl)
	{
		return;
	}
	if (!ent->shieldChecked && ent->health > 0)
	{
		// a gunner NPC wears one now and then (a saber user, a droid or a creature never)
		ent->shieldChecked = 1;
		if ((ent->NPC && ent->s.number != 0) && (g_npcShields ? g_npcShields->integer : 0) > 0 && bgNumPersonalShields > 1 && cl->ps.weapon != WP_SABER
			&& cl->ps.weapon > WP_NONE && !G_IsRidingVehicle(ent) && Q_irand(1, 100) <= (g_npcShields ? g_npcShields->integer : 0))
		{
			ent->shieldType = Q_irand(1, bgNumPersonalShields - 1);
			sh = G_PersonalShield(ent);
			ent->shieldCharge = sh ? sh->capacity : 0;
		}
	}
	sh = G_PersonalShield(ent);
	if (!sh)
	{
		return;
	}
	if (ent->health <= 0)
	{
		return;
	}
	if (ent->shieldCharge >= sh->capacity || level.time < ent->shieldLastHit + sh->cooldown)
	{
		return;
	}
	if (!ent->shieldRecharging)
	{
		ent->shieldRecharging = 1;
		ent->shieldNextRegen = level.time + sh->regen;
		if (sh->rechargeSound[0])
		{
			G_SoundOnEnt(ent, CHAN_AUTO, sh->rechargeSound);
		}
	}
	while (level.time >= ent->shieldNextRegen && ent->shieldCharge < sh->capacity)
	{
		ent->shieldCharge++;
		ent->shieldNextRegen += sh->regen;
	}
	if (ent->shieldCharge >= sh->capacity)
	{
		ent->shieldCharge = sh->capacity;
		ent->shieldRecharging = 0;
		if (sh->chargedSound[0])
		{
			G_SoundOnEnt(ent, CHAN_AUTO, sh->chargedSound);
		}
	}
}

// "shield": list the shields, "shield <id or number>" puts one on, "shield off" takes it off
void Cmd_PersonalShield_f(gentity_t* ent)
{
	char arg[64] = {};
	int type = 0;

	if (!ent || !ent->client)
	{
		return;
	}
	Q_strncpyz(arg, gi.argv(1), sizeof arg);
	if (!arg[0])
	{
		int i = 0;

		for (i = 1; i < bgNumPersonalShields; i++)
		{
			gi.Printf(va("%2i %-16s %s (%i)\n", i, bgPersonalShields[i].name, bgPersonalShields[i].displayName, bgPersonalShields[i].capacity));
		}
		gi.Printf(va("%i shields, now: %s\n", bgNumPersonalShields - 1, G_PersonalShield(ent) ? G_PersonalShield(ent)->name : "none"));
		return;
	}
	if (!Q_stricmp(arg, "off") || !Q_stricmp(arg, "none") || !Q_stricmp(arg, "0"))
	{
		G_PersonalShieldEquip(ent, 0);
		return;
	}
	type = BG_PersonalShieldByName(arg);
	if (!type)
	{
		type = atoi(arg);
	}
	if (type <= 0 || type >= bgNumPersonalShields)
	{
		gi.Printf("No such shield (\\shield lists them).\n");
		return;
	}
	G_PersonalShieldEquip(ent, type);
}

// every think, before the move (ClientThink_real): gunner NPCs get a variant of the gun in their hand, and the gun
// model in the hand becomes the variant's
extern void G_GrenadeClientThink(gentity_t* ent);
extern void G_Shop_PlayerThink(gentity_t* ent);

void G_WeaponVariantThink(gentity_t* ent)
{
	gclient_t* cl = ent->client;

	G_GrenadeClientThink(ent); // grenades (2026-10-31, wp_thermal.cpp): cooking in hand, burning / poisoned people
	G_PersonalShieldThink(ent); // personal shields (2026-11-16)
	if (cl && ent->s.number == 0)
	{
		G_Shop_PlayerThink(ent); // the shop (2026-10-31, g_pazaak.cpp): the player's owned gun looks
		if (cl->NPC_class == CLASS_SBD)
		{
			cl->ps.weaponVariant = 0; // (DH 2026-12-10) the SBD fires its own arm gun only, never a variant (JKG) gun
		}
		return;
	}

	if (!cl || !ent->NPC || ent->s.number == 0)
	{
		return; // NPCs only: the player gets one only from the weaponvariant cheat
	}

	const int old_variant = cl->ps.weaponVariant;
	const int weapon = cl->ps.weapon;

	if (!g_weaponVariants->integer || bgNumWeaponVariants <= 1
		|| weapon == WP_SABER || BG_HasWeapon(&cl->ps, WP_SABER) || cl->NPC_class == CLASS_VEHICLE
		|| WV_IsStormtrooper(ent) || cl->NPC_class == CLASS_BOBAFETT || cl->NPC_class == CLASS_MANDO
		|| cl->NPC_class == CLASS_SBD || WV_IsDroidClass(cl->NPC_class))
	{
		// nor droids (Jace 2026-12-17)
		// off, or a saber user (never, DH), or a vehicle, or a stormtrooper (stock guns, DH 2026-11-10); Boba / Mando: own guns + flamethrower (DH 2026-12-03)
		// the super battle droid: its base weapon only, never a variant (JKG) gun (DH 2026-12-10)
		cl->ps.weaponVariant = 0;
	}
	else if (old_variant && BG_GetWeaponVariant(old_variant, weapon))
	{
		return; // has one for this gun
	}
	else if (!BG_WeaponVariantCount(weapon) || weapon == WP_THERMAL)
	{
		// no variants for what's in hand (melee...), or a grenade (its type is picked when thrown, G_GrenadeVariant):
		// keep the old one for when the gun comes back
		return;
	}
	else
	{
		cl->ps.weaponVariant = WV_PickVariant(ent, weapon);
	}

	if (cl->ps.weaponVariant != old_variant && ent->weaponModel[0] > 0 && ent->ghoul2.size()
		&& weapon > WP_NONE && weapon != WP_SABER)
	{
		// the gun in the hand changes to the new variant's (or back to the stock one)
		gi.G2API_RemoveGhoul2Model(ent->ghoul2, ent->weaponModel[0]);
		ent->weaponModel[0] = -1;
		G_CreateG2AttachedWeaponModel(ent, weaponData[weapon].weaponMdl, ent->handRBolt, 0);
	}
}

gentity_t* CreateMissile(vec3_t org, vec3_t dir, const float vel, const int life, gentity_t* owner,
	const qboolean alt_fire)
	//-----------------------------------------------------------------------------
{
	gentity_t* missile = G_Spawn();

	missile->nextthink = level.time + life;
	missile->e_ThinkFunc = thinkF_G_FreeEntity;
	missile->s.eType = ET_MISSILE;
	missile->owner = owner;
	//lmo tag owner info into state for duel Nox
	missile->s.otherEntityNum = owner->s.number;

	const Vehicle_t* p_veh = G_IsRidingVehicle(owner);

	missile->alt_fire = alt_fire;

	missile->s.pos.trType = TR_LINEAR;
	missile->s.pos.trTime = level.time; // - 10;	// move a bit on the very first frame
	VectorCopy(org, missile->s.pos.trBase);
	{
		// weapon variants (2026-10-31): the shot carries the shooter's gun variant (its shot, impact effects and damage
		// scale, see G_WeaponVariantDamage) and flies at the variant's speed
		float speed = vel;
		const weaponVariant_t* wv = owner && owner->client
			? BG_GetWeaponVariant(owner->client->ps.weaponVariant, owner->client->ps.weapon) : nullptr;

		if (wv && !p_veh)
		{
			missile->s.weaponVariant = owner->client->ps.weaponVariant;
			speed *= wv->fire[alt_fire ? 1 : 0].speedScale;
		}
		VectorScale(dir, speed, missile->s.pos.trDelta);
	}
	if (p_veh)
	{
		missile->s.eFlags |= EF_USE_ANGLEDELTA;
		vectoangles(missile->s.pos.trDelta, missile->s.angles);
		VectorMA(missile->s.pos.trDelta, 2.0f, p_veh->m_pParentEntity->client->ps.velocity, missile->s.pos.trDelta);
	}

	VectorCopy(org, missile->currentOrigin);
	gi.linkentity(missile);

	return missile;
}

//-----------------------------------------------------------------------------
void WP_Stick(gentity_t* missile, const trace_t* trace, const float fudge_distance)
//-----------------------------------------------------------------------------
{
	vec3_t org = {}, ang = {};

	// not moving or rotating
	missile->s.pos.trType = TR_STATIONARY;
	VectorClear(missile->s.pos.trDelta);
	VectorClear(missile->s.apos.trDelta);

	// so we don't stick into the wall
	VectorMA(trace->endpos, fudge_distance, trace->plane.normal, org);
	G_SetOrigin(missile, org);

	vectoangles(trace->plane.normal, ang);
	G_SetAngles(missile, ang);

	// I guess explode death wants me as the normal?
	//	VectorCopy( trace->plane.normal, missile->pos1 );
	gi.linkentity(missile);
}

// This version shares is in the thinkFunc format
//-----------------------------------------------------------------------------
void WP_Explode(gentity_t* self)
//-----------------------------------------------------------------------------
{
	gentity_t* attacker = self;
	vec3_t forward_vec = { 0, 0, 1 };

	// stop chain reaction runaway loops
	self->takedamage = qfalse;

	self->s.loopSound = 0;

	if (!self->client)
	{
		AngleVectors(self->s.angles, forward_vec, nullptr, nullptr);
	}

	if (self->fxID > 0)
	{
		G_PlayEffect(self->fxID, self->currentOrigin, forward_vec);
	}

	if (self->owner)
	{
		attacker = self->owner;
	}
	else if (self->activator)
	{
		attacker = self->activator;
	}

	if (self->splashDamage > 0 && self->splashRadius > 0)
	{
		G_RadiusDamage(self->currentOrigin, attacker, self->splashDamage, self->splashRadius, nullptr,
			MOD_EXPLOSIVE_SPLASH);
	}

	if (self->target)
	{
		G_UseTargets(self, attacker);
	}

	G_SetOrigin(self, self->currentOrigin);

	self->nextthink = level.time + 50;
	self->e_ThinkFunc = thinkF_G_FreeEntity;
}

// We need to have a dieFunc, otherwise G_Damage won't actually make us die.  I could modify G_Damage, but that entails too many changes
//-----------------------------------------------------------------------------
void WP_ExplosiveDie(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int meansOfDeath,
	int dflags, int hit_loc)
	//-----------------------------------------------------------------------------
{
	self->enemy = attacker;

	if (attacker && !attacker->s.number)
	{
		// less damage when shot by player
		self->splashDamage /= 3;
		self->splashRadius /= 3;
	}

	self->s.eFlags &= ~EF_FIRING; // don't draw beam if we are dead

	WP_Explode(self);
}

bool WP_MissileTargetHint(gentity_t* shooter, vec3_t start, vec3_t out)
{
	return false;
}

int G_GetHitLocFromTrace(trace_t* trace, const int mod)
{
	int hit_loc = HL_NONE;
	for (auto& i : trace->G2CollisionMap)
	{
		if (i.mEntityNum == -1)
		{
			break;
		}

		CCollisionRecord& coll = i;
		if (coll.mFlags & G2_FRONTFACE)
		{
			G_GetHitLocFromSurfName(&g_entities[coll.mEntityNum],
				gi.G2API_GetSurfaceName(&g_entities[coll.mEntityNum].ghoul2[coll.mModelIndex],
					coll.mSurfaceIndex), &hit_loc, coll.mCollisionPosition,
				nullptr, nullptr, mod);
			//we only want the first "entrance wound", so break
			break;
		}
	}
	return hit_loc;
}

//---------------------------------------------------------
void AddLeanOfs(const gentity_t* const ent, vec3_t point)
//---------------------------------------------------------
{
	if (ent->client)
	{
		if (ent->client->ps.leanofs)
		{
			vec3_t right = {};
			//add leaning offset
			AngleVectors(ent->client->ps.viewangles, nullptr, right, nullptr);
			VectorMA(point, static_cast<float>(ent->client->ps.leanofs), right, point);
		}
	}
}

//---------------------------------------------------------
void SubtractLeanOfs(const gentity_t* ent, vec3_t point)
//---------------------------------------------------------
{
	if (ent->client)
	{
		if (ent->client->ps.leanofs)
		{
			vec3_t right = {};
			//add leaning offset
			AngleVectors(ent->client->ps.viewangles, nullptr, right, nullptr);
			VectorMA(point, ent->client->ps.leanofs * -1, right, point);
		}
	}
}

//---------------------------------------------------------
void ViewHeightFix(const gentity_t* const ent)
//---------------------------------------------------------
{
	//FIXME: this is hacky and doesn't need to be here.  Was only put here to make up
	//for the times a crouch anim would be used but not actually crouching.
	//When we start calcing eyepos (SPOT_HEAD) from the tag_eyes, we won't need
	//this (or viewheight at all?)
	if (!ent)
		return;

	if (!ent->client || !ent->NPC)
		return;

	if (ent->client->ps.stats[STAT_HEALTH] <= 0)
		return; //dead

	if (ent->client->ps.legsAnim == BOTH_CROUCH1IDLE || ent->client->ps.legsAnim == BOTH_CROUCH1 || ent->client->ps.
		legsAnim == BOTH_CROUCH1WALK)
	{
		if (ent->client->ps.viewheight != ent->client->crouchheight + STANDARD_VIEWHEIGHT_OFFSET)
			ent->client->ps.viewheight = ent->client->crouchheight + STANDARD_VIEWHEIGHT_OFFSET;
	}
	else
	{
		if (ent->client->ps.viewheight != ent->client->standheight + STANDARD_VIEWHEIGHT_OFFSET)
			ent->client->ps.viewheight = ent->client->standheight + STANDARD_VIEWHEIGHT_OFFSET;
	}
}

qboolean W_AccuracyLoggableWeapon(const int weapon, const qboolean alt_fire, const int mod)
{
	if (mod != MOD_UNKNOWN)
	{
		switch (mod)
		{
			//standard weapons
		case MOD_PISTOL:
		case MOD_PISTOL_ALT:
		case MOD_BRYAR:
		case MOD_BRYAR_ALT:
		case MOD_BLASTER:
		case MOD_BLASTER_ALT:
		case MOD_DISRUPTOR:
		case MOD_SNIPER:
		case MOD_BOWCASTER:
		case MOD_BOWCASTER_ALT:
		case MOD_ROCKET:
		case MOD_ROCKET_ALT:
		case MOD_CONC:
		case MOD_CONC_ALT:
			return qtrue;
			//non-alt standard
		case MOD_REPEATER:
		case MOD_Z6_ROTARY_CANNON:
		case MOD_DEMP2:
		case MOD_FLECHETTE:
			return qtrue;
			//emplaced gun
		case MOD_EMPLACED:
			return qtrue;
			//atst
		case MOD_ENERGY:
		case MOD_EXPLOSIVE:
			if (weapon == WP_ATST_MAIN || weapon == WP_ATST_SIDE)
			{
				return qtrue;
			}
			break;
		default:;
		}
	}
	else if (weapon != WP_NONE)
	{
		switch (weapon)
		{
		case WP_BRYAR_PISTOL:
		case WP_SBD_PISTOL:
		case WP_WRIST_BLASTER:
		case WP_BLASTER_PISTOL:
		case WP_BLASTER:
		case WP_DISRUPTOR:
		case WP_BOWCASTER:
		case WP_ROCKET_LAUNCHER:
		case WP_CONCUSSION:
		case WP_Z6_ROTARY_CANNON:
		case WP_DROIDEKA:
			return qtrue;
			//non-alt standard
		case WP_REPEATER:
		case WP_DEMP2:
		case WP_FLECHETTE:
			if (!alt_fire)
			{
				return qtrue;
			}
			break;
			//emplaced gun
		case WP_EMPLACED_GUN:
			return qtrue;
			//atst
		case WP_ATST_MAIN:
		case WP_ATST_SIDE:
			return qtrue;
		default:;
		}
	}
	return qfalse;
}

/*
===============
LogAccuracyHit
===============
*/
qboolean LogAccuracyHit(const gentity_t* target, const gentity_t* attacker)
{
	if (!target->takedamage)
	{
		return qfalse;
	}

	if (target == attacker)
	{
		return qfalse;
	}

	if (!target->client)
	{
		return qfalse;
	}

	if (!attacker->client)
	{
		return qfalse;
	}

	if (target->client->ps.stats[STAT_HEALTH] <= 0)
	{
		return qfalse;
	}

	if (OnSameTeam(target, attacker))
	{
		return qfalse;
	}

	return qtrue;
}

static void calcmuzzlePoint2(const gentity_t* const ent, vec3_t muzzlePoint, const float lead_in)
{
	if (!lead_in)
	{
		//Not players or melee
		if (ent->client)
		{
			if (ent->client->renderInfo.mPCalcTime >= level.time - FRAMETIME * 2)
			{
				//Our muzz point was calced no more than 2 frames ago
				VectorCopy(ent->client->renderInfo.muzzlePointOld, muzzlePoint);
			}
		}
	}
}

//---------------------------------------------------------
void calcmuzzlePoint(gentity_t* const ent, vec3_t forward_vec, vec3_t muzzlePoint, const float lead_in)
{
	// SAFETY FIX: ent or ent->client may be NULL in edge cases (bad spawns, script errors)
	if (ent == NULL || ent->client == NULL)
	{
		Com_Printf(S_COLOR_YELLOW "calcmuzzlePoint: NULL ent or ent->client\n");
		if (ent)
		{
			VectorCopy(ent->currentOrigin, muzzlePoint);
		}
		else
		{
			muzzlePoint[0] = muzzlePoint[1] = muzzlePoint[2] = 0.0f;
		}
		return;
	}

	vec3_t org = {};
	mdxaBone_t boltMatrix = {};

	if (!lead_in)
	{
		if (ent->client)
		{
			if (ent->client->renderInfo.mPCalcTime >= level.time - FRAMETIME * 2)
			{
				VectorCopy(ent->client->renderInfo.muzzlePoint, muzzlePoint);
				return;
			}
		}
	}

	VectorCopy(ent->currentOrigin, muzzlePoint);

	switch (ent->s.weapon)
	{
	case WP_BRYAR_PISTOL:
	case WP_BLASTER_PISTOL:
	case WP_SBD_PISTOL:
		ViewHeightFix(ent);
		muzzlePoint[2] += ent->client->ps.viewheight;
		muzzlePoint[2] -= 16;
		VectorMA(muzzlePoint, 28, forward_vec, muzzlePoint);
		VectorMA(muzzlePoint, 6, vright_vec, muzzlePoint);
		break;

	case WP_DROIDEKA:
		ViewHeightFix(ent);
		muzzlePoint[2] += ent->client->ps.viewheight;
		muzzlePoint[2] -= 1;
		if (ent->s.number == 0)
			VectorMA(muzzlePoint, 12, forward_vec, muzzlePoint);
		else
			VectorMA(muzzlePoint, 2, forward_vec, muzzlePoint);
		VectorMA(muzzlePoint, 1, vright_vec, muzzlePoint);
		break;

	case WP_ROCKET_LAUNCHER:
	case WP_CONCUSSION:
	case WP_THERMAL:
		ViewHeightFix(ent);
		muzzlePoint[2] += ent->client->ps.viewheight;
		muzzlePoint[2] -= 2;
		break;

	case WP_BLASTER:
	case WP_Z6_ROTARY_CANNON: // as MovieDuels (rifle muzzle height)
		ViewHeightFix(ent);
		muzzlePoint[2] += ent->client->ps.viewheight;
		muzzlePoint[2] -= 1;
		if (ent->s.number == 0)
			VectorMA(muzzlePoint, 12, forward_vec, muzzlePoint);
		else
			VectorMA(muzzlePoint, 2, forward_vec, muzzlePoint);
		VectorMA(muzzlePoint, 1, vright_vec, muzzlePoint);
		break;

	case WP_WRIST_BLASTER:
		ViewHeightFix(ent);
		muzzlePoint[2] += ent->client->ps.viewheight;
		muzzlePoint[2] -= 1;
		if (ent->s.number == 0)
			VectorMA(muzzlePoint, 12, forward_vec, muzzlePoint);
		else
			VectorMA(muzzlePoint, 2, forward_vec, muzzlePoint);
		VectorMA(muzzlePoint, 1, vright_vec, muzzlePoint);
		break;

	case WP_SABER:
		if (ent->NPC != NULL &&
			((ent->client->ps.torsoAnim == TORSO_WEAPONREADY2 || ent->client->ps.torsoAnim == TORSO_WEAPONREADY2_CLO || ent->client->ps.torsoAnim == TORSO_WEAPONREADY2_JANGO) ||
				(ent->client->ps.torsoAnim == BOTH_ATTACK2 || ent->client->ps.torsoAnim == BOTH_ATTACK2_CLO || ent->client->ps.torsoAnim == BOTH_ATTACK2_JANGO)))
		{
			ViewHeightFix(ent);
			muzzlePoint[2] += ent->client->ps.viewheight;
		}
		else
		{
			muzzlePoint[2] += 16;
		}
		VectorMA(muzzlePoint, 8, forward_vec, muzzlePoint);
		VectorMA(muzzlePoint, 16, vright_vec, muzzlePoint);
		break;

	case WP_BOT_LASER:
		muzzlePoint[2] -= 16;
		break;

	case WP_ATST_MAIN:
		if (ent->count > 0)
		{
			ent->count = 0;
			gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel,
				ent->handLBolt,
				&boltMatrix, ent->s.angles, ent->s.origin,
				cg.time ? cg.time : level.time,
				NULL, ent->s.modelScale);
		}
		else
		{
			ent->count = 1;
			gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel,
				ent->handRBolt,
				&boltMatrix, ent->s.angles, ent->s.origin,
				cg.time ? cg.time : level.time,
				NULL, ent->s.modelScale);
		}

		gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, org);
		VectorCopy(org, muzzlePoint);
		break;

	default:
		break;
	}

	AddLeanOfs(ent, muzzlePoint);
}

// Muzzle point table...
vec3_t WP_muzzlePoint[WP_NUM_WEAPONS] =
{
	//	Fwd,	right,	up.
	{ 0, 0, 0 }, // WP_NONE,
	{ 8, 16, 0 }, // WP_SABER,
	{ 12, 6, -6 }, // WP_BLASTER_PISTOL,
	{ 12, 6, -6 }, // WP_BLASTER,
	{ 12, 6, -6 }, // WP_DISRUPTOR,
	{ 12, 2, -6 }, // WP_BOWCASTER,
	{ 12, 4.5, -6 }, // WP_REPEATER,
	{ 12, 6, -6 }, // WP_DEMP2,
	{ 12, 6, -6 }, // WP_FLECHETTE,
	{ 12, 8, -4 }, // WP_ROCKET_LAUNCHER,
	{ 12, 0, -4 }, // WP_THERMAL,
	{ 12, 0, -10 }, // WP_TRIP_MINE,
	{ 12, 0, -4 }, // WP_DET_PACK,
	{ 12, 8, -4 }, // WP_CONCUSSION,
	{ 0, 8, 0 }, // WP_MELEE,
	{ 0, 0, 0 }, // WP_ATST_MAIN,
	{ 0, 0, 0 }, // WP_ATST_SIDE,
	{ 0, 8, 0 }, // WP_STUN_BATON,
	{ 12, 6, -6 }, // WP_BRYAR_PISTOL,
	{ 12, 6, -6 }, // WP_SBD_PISTOL,
	{ 12, 6, -6 }, // WP_WRIST_BLASTER,
	{ 12, 6, -6 }, // WP_DROIDEKA,
};

static void WP_RocketLock(const gentity_t* ent, const float lockDist)
{
	// Not really a charge weapon, but we still want to delay fire until the button comes up so that we can
	//	implement our alt-fire locking stuff
	vec3_t ang = {};
	trace_t tr;

	vec3_t muzzleOffPoint = {}, muzzlePoint = {}, forward_vec = {}, right = {}, up = {};

	AngleVectors(ent->client->ps.viewangles, forward_vec, right, up);

	AngleVectors(ent->client->ps.viewangles, ang, nullptr, nullptr);

	VectorCopy(ent->client->ps.origin, muzzlePoint);
	VectorCopy(WP_muzzlePoint[WP_ROCKET_LAUNCHER], muzzleOffPoint);

	VectorMA(muzzlePoint, muzzleOffPoint[0], forward_vec, muzzlePoint);
	VectorMA(muzzlePoint, muzzleOffPoint[1], right, muzzlePoint);
	muzzlePoint[2] += ent->client->ps.viewheight + muzzleOffPoint[2];

	ang[0] = muzzlePoint[0] + ang[0] * lockDist;
	ang[1] = muzzlePoint[1] + ang[1] * lockDist;
	ang[2] = muzzlePoint[2] + ang[2] * lockDist;

	gi.trace(&tr, muzzlePoint, nullptr, nullptr, ang, ent->client->ps.clientNum, MASK_PLAYERSOLID,
		static_cast<EG2_Collision>(0), 0);

	if (tr.fraction != 1 && tr.entityNum < ENTITYNUM_NONE && tr.entityNum != ent->client->ps.clientNum)
	{
		const gentity_t* bgEnt = &g_entities[tr.entityNum];
		if (bgEnt && bgEnt->s.powerups & PW_CLOAKED)
		{
			ent->client->rocketLockIndex = ENTITYNUM_NONE;
			ent->client->rocketLockTime = 0;
		}
		else if (bgEnt && bgEnt->s.eType == ET_PLAYER)
		{
			if (ent->client->rocketLockIndex == ENTITYNUM_NONE)
			{
				ent->client->rocketLockIndex = tr.entityNum;
				ent->client->rocketLockTime = level.time;
			}
			else if (ent->client->rocketLockIndex != tr.entityNum && ent->client->rocketTargetTime < level.time)
			{
				ent->client->rocketLockIndex = tr.entityNum;
				ent->client->rocketLockTime = level.time;
			}
			else if (ent->client->rocketLockIndex == tr.entityNum)
			{
				if (ent->client->rocketLockTime == -1)
				{
					ent->client->rocketLockTime = ent->client->rocketLastValidTime;
				}
			}

			if (ent->client->rocketLockIndex == tr.entityNum)
			{
				ent->client->rocketTargetTime = level.time + 500;
			}
		}
	}
	else if (ent->client->rocketTargetTime < level.time)
	{
		ent->client->rocketLockIndex = ENTITYNUM_NONE;
		ent->client->rocketLockTime = 0;
	}
	else
	{
		if (ent->client->rocketLockTime != -1)
		{
			ent->client->rocketLastValidTime = ent->client->rocketLockTime;
		}
		ent->client->rocketLockTime = -1;
	}
}

constexpr auto VEH_HOMING_MISSILE_THINK_TIME = 100;

//(not static: the turrets of a ship fire through it too, g_vehicleTurret.cpp)
void WP_FireVehicleWeapon(gentity_t* ent, vec3_t start, vec3_t dir, const vehWeaponInfo_t* vehWeapon,
	const qboolean is_turret_weap)
{
	if (!vehWeapon)
	{
		//invalid vehicle weapon
		return;
	}
	if (vehWeapon->bIsProjectile)
	{
		//projectile entity
		vec3_t mins = {}, maxs = {};

		VectorSet(maxs, vehWeapon->fWidth / 2.0f, vehWeapon->fWidth / 2.0f, vehWeapon->fHeight / 2.0f);
		VectorScale(maxs, -1, mins);

		//make sure our start point isn't on the other side of a wall
		WP_TraceSetStart(ent, start);

		//QUERY: alt_fire true or not?  Does it matter?
		gentity_t* missile = CreateMissile(start, dir, vehWeapon->fSpeed, 10000, ent, qfalse);
		if (vehWeapon->bHasGravity)
		{
			//TESTME: is this all we need to do?
			missile->s.pos.trType = TR_GRAVITY;
		}

		missile->classname = "vehicle_proj";

		missile->damage = vehWeapon->iDamage;
		missile->splashDamage = vehWeapon->iSplashDamage;
		missile->splashRadius = vehWeapon->fSplashRadius;

		// HUGE HORRIBLE HACK
		if (ent->owner && ent->owner->s.number == 0)
		{
			//Should only be for speeders - mainly for t2_trip
			if (ent->m_pVehicle->m_pVehicleInfo && ent->m_pVehicle->m_pVehicleInfo->type == VH_SPEEDER)
			{
				missile->damage *= 20.0f;
				missile->splashDamage *= 20.0f;
				missile->splashRadius *= 20.0f;
			}
		}

		//FIXME: externalize some of these properties?
		// a ship's guns count as heavy weapons, as in MP (MOD_VEHICLE): what only those can hurt (FL_DMG_BY_HEAVY_WEAP_ONLY,
		// e.g. the reactor, shield domes and comm array of mp/siege_destroyer2) took no damage from them
		missile->dflags = DAMAGE_DEATH_KNOCKBACK | DAMAGE_EXTRA_KNOCKBACK | DAMAGE_HEAVY_WEAP_CLASS;
		missile->clipmask = MASK_SHOT;
		//Maybe by checking flags...?
		if (vehWeapon->bSaberBlockable)
		{
			missile->clipmask |= CONTENTS_LIGHTSABER;
		}

		missile->s.weapon = WP_BLASTER; //does this really matter?

		// Make it easier to hit things
		VectorCopy(mins, missile->mins);
		VectorCopy(maxs, missile->maxs);
		//some slightly different stuff for things with bboxes
		if (vehWeapon->fWidth || vehWeapon->fHeight)
		{
			//we assume it's a rocket-like thing
			missile->methodOfDeath = MOD_ROCKET;
			missile->splashMethodOfDeath = MOD_ROCKET; // ?SPLASH;

			// we don't want it to ever bounce
			missile->bounceCount = 0;

			missile->mass = 10;
		}
		else
		{
			//a blaster-laser-like thing
			missile->s.weapon = WP_BLASTER; //does this really matter?
			missile->methodOfDeath = MOD_EMPLACED; //MOD_TURBLAST; //count as a heavy weap
			missile->splashMethodOfDeath = MOD_EMPLACED; //MOD_TURBLAST;// ?SPLASH;
			// we don't want it to bounce forever
			missile->bounceCount = 8;
		}

		if (vehWeapon->iHealth)
		{
			//the missile can take damage
		}

		//set veh as cgame side owner for purpose of fx overrides
		//(a turret's shot stays the ship's own, as in MP: a missile passes through its owner, and the turrets sit on the
		//hull - owned by the pilot, their shots hit the ship they came from)
		if (ent->m_pVehicle && ent->m_pVehicle->m_pPilot && !is_turret_weap)
		{
			missile->owner = ent->m_pVehicle->m_pPilot;
		}
		else
		{
			missile->owner = ent;
		}
		missile->s.otherEntityNum = ent->s.number;
		missile->s.otherentityNum2 = vehWeapon - &g_vehWeaponInfo[0];

		if (vehWeapon->iLifeTime)
		{
			//expire after a time
			if (vehWeapon->bExplodeOnExpire)
			{
				//blow up when your lifetime is up
				missile->e_ThinkFunc = thinkF_WP_Explode; //FIXME: custom func?
			}
			else
			{
				//just remove yourself
				missile->e_ThinkFunc = thinkF_G_FreeEntity; //FIXME: custom func?
			}
			missile->nextthink = level.time + vehWeapon->iLifeTime;
		}
		if (vehWeapon->fHoming)
		{
			//homing missile
			//crap, we need to set up the homing stuff like it is in MP...
			WP_RocketLock(ent, 16384);
			if (ent->client && ent->client->rocketLockIndex != ENTITYNUM_NONE)
			{
				int dif = 0;
				float rTime = ent->client->rocketLockTime;

				if (rTime == -1)
				{
					rTime = ent->client->rocketLastValidTime;
				}

				if (!vehWeapon->iLockOnTime)
				{
					//no minimum lock-on time
					dif = 10; //guaranteed lock-on
				}
				else
				{
					const float lockTimeInterval = vehWeapon->iLockOnTime / 16.0f;
					dif = (level.time - rTime) / lockTimeInterval;
				}

				if (dif < 0)
				{
					dif = 0;
				}

				//It's 10 even though it locks client-side at 8, because we want them to have a sturdy lock first, and because there's a slight difference in time between server and client
				if (dif >= 10 && rTime != -1)
				{
					missile->enemy = &g_entities[ent->client->rocketLockIndex];

					if (missile->enemy && missile->enemy->client && missile->enemy->health > 0 && !OnSameTeam(
						ent, missile->enemy))
					{
						//if enemy became invalid, died, or is on the same team, then don't seek it
						missile->spawnflags |= 1; //just to let it know it should be faster... FIXME: EXTERNALIZE
						missile->speed = vehWeapon->fSpeed;
						missile->angle = vehWeapon->fHoming;
						if (vehWeapon->iLifeTime)
						{
							//expire after a time
							missile->disconnectDebounceTime = level.time + vehWeapon->iLifeTime;
							missile->lockCount = static_cast<int>(vehWeapon->bExplodeOnExpire);
						}
						missile->e_ThinkFunc = thinkF_rocketThink;
						missile->nextthink = level.time + VEH_HOMING_MISSILE_THINK_TIME;
						missile->s.eFlags2 |= EF2_RADAROBJECT;
					}
				}

				ent->client->rocketLockIndex = ENTITYNUM_NONE;
				ent->client->rocketLockTime = 0;
				ent->client->rocketTargetTime = 0;

				VectorCopy(dir, missile->movedir);
				missile->random = 1.0f; //FIXME: externalize?
			}
		}
	}
	else
	{
		//traceline
		//FIXME: implement
	}
}

static void WP_VehLeadCrosshairVeh(const gentity_t* camtrace_ent, vec3_t new_end, const vec3_t dir, const vec3_t shot_start,
	vec3_t shot_dir)
{
	if (g_vehAutoAimLead->integer)
	{
		if (camtrace_ent
			&& camtrace_ent->client
			&& camtrace_ent->client->NPC_class == CLASS_VEHICLE)
		{
			//if the crosshair is on a vehicle, lead it
			const float distAdjust = DotProduct(camtrace_ent->client->ps.velocity, dir);
			if (distAdjust > 500 || DistanceSquared(camtrace_ent->client->ps.origin, shot_start) > 7000000)
			{
				vec3_t predShotDir = {};
				vec3_t predPos = {};
				//moving away from me at a decent speed and/or more than @2600 units away from me
				VectorMA(new_end, distAdjust, dir, predPos);
				VectorSubtract(predPos, shot_start, predShotDir);
				VectorNormalize(predShotDir);
				const float dot = DotProduct(predShotDir, shot_dir);
				if (dot >= 0.75f)
				{
					//if the new aim vector is no more than 23 degrees off the original one, go ahead and adjust the aim
					VectorCopy(predPos, new_end);
				}
			}
		}
	}
	VectorSubtract(new_end, shot_start, shot_dir);
	VectorNormalize(shot_dir);
}

static qboolean WP_VehCheckTraceFromCamPos(gentity_t* ent, const vec3_t shot_start, vec3_t shot_dir)
{
	//FIXME: only if dynamicCrosshair and dynamicCrosshairPrecision is on!
	//if (!ent
	//	|| !ent->m_pVehicle
	//	|| !ent->m_pVehicle->m_pVehicleInfo
	//	|| !ent->m_pVehicle->m_pPilot//not being driven
	//	|| !((gentity_t*)ent->m_pVehicle->m_pPilot)->client//not being driven by a client...?!!!
	//	|| (ent->m_pVehicle->m_pPilot->s.number >= MAX_CLIENTS))//being driven, but not by a real client, no need to worry about crosshair
	//{
	//	return qfalse;
	//}
	//if ((ent->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER && g_cullDistance > MAX_XHAIR_DIST_ACCURACY)
	//	|| ent->m_pVehicle->m_pVehicleInfo->type == VH_WALKER)
	//{
	//	FIRST: simulate the normal crosshair trace from the center of the veh straight forward
	//	trace_t trace;
	//	vec3_t	dir, start, end;
	//	if (ent->m_pVehicle->m_pVehicleInfo->type == VH_WALKER)
	//	{//for some reason, the walker always draws the crosshair out from from the first muzzle point
	//		AngleVectors(ent->client->ps.viewangles, dir, NULL, NULL);
	//		VectorCopy(ent->r.currentOrigin, start);
	//		start[2] += ent->m_pVehicle->m_pVehicleInfo->height - DEFAULT_MINS_2 - 48;
	//	}
	//	else
	//	{
	//		vec3_t ang;
	//		if (ent->m_pVehicle->m_pVehicleInfo->type == VH_SPEEDER)
	//		{
	//			VectorSet(ang, 0.0f, ent->m_pVehicle->m_vOrientation[1], 0.0f);
	//		}
	//		else
	//		{
	//			VectorCopy(ent->m_pVehicle->m_vOrientation, ang);
	//		}
	//		AngleVectors(ang, dir, NULL, NULL);
	//		VectorCopy(ent->r.currentOrigin, start);
	//	}
	//	VectorMA(start, g_cullDistance, dir, end);
	//	trap->Trace(&trace, start, vec3_origin, vec3_origin, end, ent->s.number, CONTENTS_SOLID | CONTENTS_BODY, qfalse, 0, 0);

	//	if (ent->m_pVehicle->m_pVehicleInfo->type == VH_WALKER)
	//	{//just use the result of that one trace since walkers don't do the extra trace
	//		VectorSubtract(trace.endpos, shotStart, shotDir);
	//		VectorNormalize(shotDir);
	//		return qtrue;
	//	}
	//	else
	//	{//NOW do the trace from the camPos and compare with above trace
	//		trace_t	extraTrace;
	//		vec3_t	newEnd;
	//		int camtrace_entNum = BG_VehTraceFromCamPos(&extraTrace, (bgEntity_t *)ent, ent->r.currentOrigin, shotStart, end, newEnd, shotDir, (trace.fraction*g_cullDistance));
	//		if (camtrace_entNum)
	//		{
	//			WP_VehLeadCrosshairVeh(&g_entities[camtrace_entNum - 1], newEnd, dir, shotStart, shotDir);
	//			return qtrue;
	//		}
	//	}
	//}
	return qfalse;
}

//---------------------------------------------------------
// The muzzle points of a vehicle are worked out in cgame (CG_Player) while it is drawn: a ship an NPC flies far
// from the player (AI_Fighter.cpp) may not be, so for those they are worked out here, from its model.
static void G_VehicleUpdateMuzzles(gentity_t* ent)
//---------------------------------------------------------
{
	Vehicle_t* p_veh = ent->m_pVehicle;
	if (!ent->ghoul2.size() || ent->playerModel < 0)
	{
		return;
	}
	for (int i = 0; i < MAX_VEHICLE_MUZZLES; i++)
	{
		if (p_veh->m_iMuzzleTag[i] == -1)
		{
			break;
		}
		mdxaBone_t matrix = {};
		gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, p_veh->m_iMuzzleTag[i], &matrix, p_veh->m_vOrientation,
			ent->currentOrigin, cg.time ? cg.time : level.time, nullptr, ent->s.modelScale);
		gi.G2API_GiveMeVectorFromMatrix(matrix, ORIGIN, p_veh->m_Muzzles[i].m_vMuzzlePos);
		gi.G2API_GiveMeVectorFromMatrix(matrix, NEGATIVE_Y, p_veh->m_Muzzles[i].m_vMuzzleDir);
	}
}

//---------------------------------------------------------
static void FireVehicleWeapon(gentity_t* ent, const qboolean alt_fire)
//---------------------------------------------------------
{
	Vehicle_t* p_veh = ent->m_pVehicle;

	if (!p_veh)
	{
		return;
	}

	if (p_veh->m_pPilot && p_veh->m_pPilot->s.number >= MAX_CLIENTS)
	{
		G_VehicleUpdateMuzzles(ent);
	}

	if (p_veh->m_iRemovedSurfaces)
	{
		//can't fire when the thing is breaking apart
		return;
	}

	if (ent->owner && ent->owner->client && ent->owner->client->ps.weapon != WP_NONE)
	{
		return;
	}

	// TODO?: If possible (probably not enough time), it would be nice if secondary fire was actually a mode switch/toggle
	// so that, for instance, an x-wing can have 4-gun fire, or individual muzzle fire. If you wanted a different weapon, you
	// would actually have to press the 2 key or something like that (I doubt I'd get a graphic for it anyways though). -AReis

	// If this is not the alternate fire, fire a normal blaster shot...
	if (p_veh->m_pVehicleInfo &&
		(p_veh->m_pVehicleInfo->type != VH_FIGHTER || p_veh->m_ulFlags & VEH_WINGSOPEN))
		// NOTE: Wings open also denotes that it has already launched.
	{
		//fighters can only fire when wings are open
		int weapon_num = 0;
		qboolean linkedFiring = qfalse;

		if (!alt_fire)
		{
			weapon_num = 0;
		}
		else
		{
			weapon_num = 1;
		}

		const int vehweapon_index = p_veh->m_pVehicleInfo->weapon[weapon_num].ID;

		if (p_veh->weaponStatus[weapon_num].ammo <= 0)
		{
			//no ammo for this weapon
			if (p_veh->m_pPilot && p_veh->m_pPilot->s.number < MAX_CLIENTS)
			{
				// let the client know he's out of ammo
				//but only if one of the vehicle muzzles is actually ready to fire this weapon
				for (int i = 0; i < MAX_VEHICLE_MUZZLES; i++)
				{
					if (p_veh->m_pVehicleInfo->weapMuzzle[i] != vehweapon_index)
					{
						//this muzzle doesn't match the weapon we're trying to use
						continue;
					}
					if (p_veh->m_iMuzzleTag[i] != -1
						&& p_veh->m_Muzzles[i].m_iMuzzleWait < level.time)
					{
						//this one would have fired, send the no ammo message
						G_AddEvent(p_veh->m_pPilot, EV_NOAMMO, weapon_num);
						break;
					}
				}
			}
			return;
		}

		const int delay = p_veh->m_pVehicleInfo->weapon[weapon_num].delay;
		const qboolean aimCorrect = p_veh->m_pVehicleInfo->weapon[weapon_num].aimCorrect;
		if (p_veh->m_pVehicleInfo->weapon[weapon_num].linkable == 2 //always linked
			|| p_veh->m_pVehicleInfo->weapon[weapon_num].linkable == 1 //optionally linkable
			&& p_veh->weaponStatus[weapon_num].linked) //linked
		{
			//we're linking the primary or alternate weapons, so we'll do *all* the muzzles
			linkedFiring = qtrue;
		}

		if (vehweapon_index <= VEH_WEAPON_BASE || vehweapon_index >= MAX_VEH_WEAPONS)
		{
			//invalid vehicle weapon
			return;
		}
		int i = 0, numMuzzles = 0, numMuzzlesReady = 0, cumulativeDelay = 0, cumulativeAmmo = 0;
		qboolean sentAmmoWarning = qfalse;

		const vehWeaponInfo_t* vehWeapon = &g_vehWeaponInfo[vehweapon_index];

		if (p_veh->m_pVehicleInfo->weapon[weapon_num].linkable == 2)
		{
			//always linked weapons don't accumulate delay, just use specified delay
			cumulativeDelay = delay;
		}
		//find out how many we've got for this weapon
		for (i = 0; i < MAX_VEHICLE_MUZZLES; i++)
		{
			if (p_veh->m_pVehicleInfo->weapMuzzle[i] != vehweapon_index)
			{
				//this muzzle doesn't match the weapon we're trying to use
				continue;
			}
			if (p_veh->m_iMuzzleTag[i] != -1 && p_veh->m_Muzzles[i].m_iMuzzleWait < level.time)
			{
				numMuzzlesReady++;
			}
			if (p_veh->m_pVehicleInfo->weapMuzzle[p_veh->weaponStatus[weapon_num].nextMuzzle] != vehweapon_index)
			{
				//Our designated next muzzle for this weapon isn't valid for this weapon (happens when ships fire for the first time)
				//set the next to this one
				p_veh->weaponStatus[weapon_num].nextMuzzle = i;
			}
			if (linkedFiring)
			{
				cumulativeAmmo += vehWeapon->iAmmoPerShot;
				if (p_veh->m_pVehicleInfo->weapon[weapon_num].linkable != 2)
				{
					//always linked weapons don't accumulate delay, just use specified delay
					cumulativeDelay += delay;
				}
			}
			numMuzzles++;
		}

		if (linkedFiring)
		{
			//firing all muzzles at once
			if (numMuzzlesReady != numMuzzles)
			{
				//can't fire all linked muzzles yet
				return;
			}
			//can fire all linked muzzles, check ammo
			if (p_veh->weaponStatus[weapon_num].ammo < cumulativeAmmo)
			{
				//can't fire, not enough ammo
				if (p_veh->m_pPilot && p_veh->m_pPilot->s.number < MAX_CLIENTS)
				{
					// let the client know he's out of ammo
					G_AddEvent(p_veh->m_pPilot, EV_NOAMMO, weapon_num);
				}
				return;
			}
		}

		for (i = 0; i < MAX_VEHICLE_MUZZLES; i++)
		{
			if (p_veh->m_pVehicleInfo->weapMuzzle[i] != vehweapon_index)
			{
				//this muzzle doesn't match the weapon we're trying to use
				continue;
			}
			if (!linkedFiring
				&& i != p_veh->weaponStatus[weapon_num].nextMuzzle)
			{
				//we're only firing one muzzle and this isn't it
				continue;
			}

			// Fire this muzzle.
			if (p_veh->m_iMuzzleTag[i] != -1 && p_veh->m_Muzzles[i].m_iMuzzleWait < level.time)
			{
				if (p_veh->weaponStatus[weapon_num].ammo < vehWeapon->iAmmoPerShot)
				{
					//out of ammo!
					if (!sentAmmoWarning)
					{
						sentAmmoWarning = qtrue;
						if (p_veh->m_pPilot && p_veh->m_pPilot->s.number < MAX_CLIENTS)
						{
							// let the client know he's out of ammo
							G_AddEvent(p_veh->m_pPilot, EV_NOAMMO, weapon_num);
						}
					}
				}
				else
				{
					vec3_t dir = {};
					vec3_t start = {};
					//have enough ammo to shoot
					//do the firing
					//WP_CalcVehMuzzle(ent, i);
					VectorCopy(p_veh->m_Muzzles[i].m_vMuzzlePos, start);
					VectorCopy(p_veh->m_Muzzles[i].m_vMuzzleDir, dir);
					if (WP_VehCheckTraceFromCamPos(ent, start, dir))
					{
						//auto-aim at whatever crosshair would be over from camera's point of view (if closer)
					}
					else if (aimCorrect)
					{
						//auto-aim the missile at the crosshair if there's anything there
						trace_t trace;
						vec3_t end = {};
						vec3_t ang = {};
						vec3_t fixedDir = {};

						if (p_veh->m_pVehicleInfo->type == VH_SPEEDER)
						{
							VectorSet(ang, 0.0f, p_veh->m_vOrientation[1], 0.0f);
						}
						else
						{
							VectorCopy(p_veh->m_vOrientation, ang);
						}
						AngleVectors(ang, fixedDir, nullptr, nullptr);
						//VectorMA( ent->currentOrigin, 32768, dir, end );
						VectorMA(ent->currentOrigin, 8192, dir, end);
						gi.trace(&trace, ent->currentOrigin, vec3_origin, vec3_origin, end, ent->s.number, MASK_SHOT,
							static_cast<EG2_Collision>(0), 0);
						if (trace.fraction < 1.0f && !trace.allsolid && !trace.startsolid)
						{
							vec3_t newEnd = {};
							VectorCopy(trace.endpos, newEnd);
							WP_VehLeadCrosshairVeh(&g_entities[trace.entityNum], newEnd, fixedDir, start, dir);
						}
					}

					//play the weapon's muzzle effect if we have one
					//(on the muzzle's tag, as MP does, so that the firing sound goes with the ship)
					if (vehWeapon->iMuzzleFX)
					{
						G_PlayEffect(vehWeapon->iMuzzleFX, ent->playerModel, p_veh->m_iMuzzleTag[i], ent->s.number,
							p_veh->m_Muzzles[i].m_vMuzzlePos, 0, qtrue);
					}
					WP_FireVehicleWeapon(ent, start, dir, vehWeapon, qfalse);
				}

				if (linkedFiring)
				{
					//we're linking the weapon, so continue on and fire all appropriate muzzles
					continue;
				}
				//else just firing one
				//take the ammo, set the next muzzle and set the delay on it
				if (numMuzzles > 1)
				{
					//more than one, look for it
					int nextMuzzle = p_veh->weaponStatus[weapon_num].nextMuzzle;
					while (true)
					{
						nextMuzzle++;
						if (nextMuzzle >= MAX_VEHICLE_MUZZLES)
						{
							nextMuzzle = 0;
						}
						if (nextMuzzle == p_veh->weaponStatus[weapon_num].nextMuzzle)
						{
							//WTF?  Wrapped without finding another valid one!
							break;
						}
						if (p_veh->m_pVehicleInfo->weapMuzzle[nextMuzzle] == vehweapon_index)
						{
							//this is the next muzzle for this weapon
							p_veh->weaponStatus[weapon_num].nextMuzzle = nextMuzzle;
							break;
						}
					}
				} //else, just stay on the one we just fired
				//set the delay on the next muzzle
				p_veh->m_Muzzles[p_veh->weaponStatus[weapon_num].nextMuzzle].m_iMuzzleWait = level.time + delay;
				//take away the ammo
				p_veh->weaponStatus[weapon_num].ammo -= vehWeapon->iAmmoPerShot;
				//NOTE: in order to send the vehicle's ammo info to the client, we copy the ammo into the first 2 ammo slots on the vehicle NPC's client->ps.ammo array
				if (p_veh->m_pParentEntity && p_veh->m_pParentEntity->client)
				{
					p_veh->m_pParentEntity->client->ps.ammo[weapon_num] = p_veh->weaponStatus[weapon_num].ammo;
				}
				//done!
				//we'll get in here again next frame and try the next muzzle...
				//return;
				return;
			}
		}
		//we went through all the muzzles, so apply the cumulative delay and ammo cost
		if (cumulativeAmmo)
		{
			//taking ammo one shot at a time
			//take the ammo
			p_veh->weaponStatus[weapon_num].ammo -= cumulativeAmmo;
			//NOTE: in order to send the vehicle's ammo info to the client, we copy the ammo into the first 2 ammo slots on the vehicle NPC's client->ps.ammo array
			if (p_veh->m_pParentEntity && p_veh->m_pParentEntity->client)
			{
				p_veh->m_pParentEntity->client->ps.ammo[weapon_num] = p_veh->weaponStatus[weapon_num].ammo;
			}
		}
		if (cumulativeDelay)
		{
			//we linked muzzles so we need to apply the cumulative delay now, to each of the linked muzzles
			for (i = 0; i < MAX_VEHICLE_MUZZLES; i++)
			{
				if (p_veh->m_pVehicleInfo->weapMuzzle[i] != vehweapon_index)
				{
					//this muzzle doesn't match the weapon we're trying to use
					continue;
				}
				//apply the cumulative delay
				p_veh->m_Muzzles[i].m_iMuzzleWait = level.time + cumulativeDelay;
			}
		}
	}
}

static void WP_FireScepter(gentity_t* ent, qboolean alt_fire)
{
	//just a straight beam
	vec3_t start = {}, end = {};
	trace_t tr;
	constexpr float shot_range = 8192;
	qboolean render_impact = qtrue;

	VectorCopy(muzzle, start);
	WP_TraceSetStart(ent, start);

	WP_MissileTargetHint(ent, start, forward_vec);
	VectorMA(start, shot_range, forward_vec, end);

	gi.trace(&tr, start, nullptr, nullptr, end, ent->s.number, MASK_SHOT, G2_RETURNONHIT, 10);
	gentity_t* traceEnt = &g_entities[tr.entityNum];

	if (tr.surfaceFlags & SURF_NOIMPACT)
	{
		render_impact = qfalse;
	}

	// always render a shot beam, doing this the old way because I don't much feel like overriding the effect.
	gentity_t* tent = G_TempEntity(tr.endpos, EV_DISRUPTOR_MAIN_SHOT);
	tent->svFlags |= SVF_BROADCAST;
	VectorCopy(muzzle, tent->s.origin2);

	if (render_impact)
	{
		if (tr.entityNum < ENTITYNUM_WORLD && traceEnt->takedamage)
		{
			constexpr int damage = 1;
			// Create a simple impact type mark that doesn't last long in the world
			G_PlayEffect(G_EffectIndex("disruptor/flesh_impact"), tr.endpos, tr.plane.normal);

			const int hit_loc = G_GetHitLocFromTrace(&tr, MOD_DISRUPTOR);
			G_Damage(traceEnt, ent, ent, forward_vec, tr.endpos, damage, DAMAGE_EXTRA_KNOCKBACK, MOD_DISRUPTOR, hit_loc);
		}
		else
		{
			G_PlayEffect(G_EffectIndex("disruptor/wall_impact"), tr.endpos, tr.plane.normal);
		}
	}
}

extern qboolean G_ControlledByPlayer(const gentity_t* self);

static qboolean doesnot_drain_mishap(const gentity_t* ent)
{
	switch (ent->s.weapon)
	{
	case WP_STUN_BATON:
	case WP_MELEE:
	case WP_SABER:
	case WP_THERMAL:
	case WP_TRIP_MINE:
	case WP_DET_PACK:
	case WP_EMPLACED_GUN:
	case WP_ATST_MAIN:
	case WP_ATST_SIDE:
	case WP_SBD_PISTOL:
	case WP_WRIST_BLASTER:
	case WP_BOT_LASER:
	case WP_TURRET:
	case WP_TIE_FIGHTER:
	case WP_TUSKEN_STAFF:
	case WP_TUSKEN_RIFLE:
	case WP_SCEPTER:
	case WP_JAWA:
	case WP_NOGHRI_STICK:
	case WP_RAPID_FIRE_CONC:
		return qtrue;
	default:;
	}
	return qfalse;
}

static void G_AddBlasterAttackChainCount(const gentity_t* ent, int amount)
{
	if (ent->s.clientNum >= MAX_CLIENTS)
	{
		return;
	}

	if (!WalkCheck(ent))
	{
		if (amount > 0)
		{
			amount *= 2;
		}
		else
		{
			amount = amount * .5f;
		}
	}

	ent->client->ps.BlasterAttackChainCount += amount;

	if (ent->client->ps.BlasterAttackChainCount < BLASTERMISHAPLEVEL_NONE)
	{
		ent->client->ps.BlasterAttackChainCount = BLASTERMISHAPLEVEL_NONE;
	}
	else if (ent->client->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_MAX)
	{
		ent->client->ps.BlasterAttackChainCount = BLASTERMISHAPLEVEL_MAX;
	}
}

// NPC gunners: shoot from the muzzle at the enemy's chest, instead of along the view angles.
// The view angles point from the NPC's eyes at the enemy's eyes. Fired from the gun, which is beside and below
// the eyes, that line passes just beside the enemy's head: even at point blank range a stormtrooper missed a
// target that stood still most of the time.
// The aim error is an angle, so the miss distance grows with the range: the closer the target, the more shots
// hit. It depends on the NPC's aim (currentAim: up to its "aim" stat, building up while it keeps a clear shot,
// dropping when it loses sight of the enemy) and on the skill level. The weapon's own spread comes on top.
constexpr float NPC_AIM_ERROR_BASE = 0.4f;      // degrees, with the best aim
constexpr float NPC_AIM_ERROR_PER_POINT = 0.3f; // degrees more for every point of aim below 6
constexpr float NPC_AIM_ERROR_MAX = 5.0f;       // degrees
constexpr float NPC_AIM_CORRECT_YAW = 20.0f;    // only correct the aim when already facing the enemy this closely
constexpr float NPC_AIM_CORRECT_PITCH = 45.0f;

extern cvar_t* g_aimConverge;
static qboolean WP_NPCAimsGun(const int weapon)
{
	switch (weapon)
	{
	case WP_NONE:
	case WP_SABER:
	case WP_MELEE:
	case WP_STUN_BATON:
	case WP_TUSKEN_STAFF:
	case WP_SCEPTER:
	case WP_THERMAL:
	case WP_TRIP_MINE:
	case WP_DET_PACK:
	case WP_DISRUPTOR: //snipers have their own aiming (AI_Sniper)
	case WP_ROCKET_LAUNCHER:
	case WP_CONCUSSION:
	case WP_RAPID_FIRE_CONC:
	case WP_ATST_MAIN:
	case WP_ATST_SIDE:
	case WP_EMPLACED_GUN:
	case WP_BOT_LASER:
	case WP_TURRET:
	case WP_TIE_FIGHTER:
		return qfalse;
	default:
		return qtrue;
	}
}

// Call after the muzzle point is known: replaces forward_vec (and vright_vec, up).
static void WP_NPCAimAtEnemy(const gentity_t* ent)
{
	if (!ent->NPC || !ent->enemy || ent->s.number < MAX_CLIENTS || G_ControlledByPlayer(ent) || !WP_NPCAimsGun(ent->s.weapon))
	{
		return;
	}

	const gentity_t* enemy = ent->enemy;
	vec3_t target = {};
	if (enemy->client)
	{
		//chest height: about two thirds up the body
		VectorCopy(enemy->currentOrigin, target);
		target[2] += enemy->mins[2] + (enemy->maxs[2] - enemy->mins[2]) * 0.65f;
	}
	else
	{
		VectorAdd(enemy->absmin, enemy->absmax, target);
		VectorScale(target, 0.5f, target);
	}

	vec3_t to_enemy = {}, aim_angles = {}, view_angles = {};
	VectorSubtract(target, muzzle, to_enemy);
	if (VectorNormalize(to_enemy) < 1.0f)
	{
		return;
	}
	vectoangles(to_enemy, aim_angles);
	vectoangles(forward_vec, view_angles);

	//this corrects the aim of an NPC that is facing its enemy: it does not let one hit what it is not looking at
	// (g_aimConverge: "facing" is judged from his EYES. From the muzzle, a gun held far from the eyes - another stance,
	// a gait clip - is more than the limit off at close range, and the shot then went along the view angles past the
	// enemy; DH 2026-12-01)
	vec3_t face_angles = {};
	VectorCopy(aim_angles, face_angles);
	if (g_aimConverge && g_aimConverge->integer && ent->client)
	{
		vec3_t from_eyes = {};
		VectorSubtract(target, ent->client->renderInfo.eyePoint, from_eyes);
		if (VectorNormalize(from_eyes) >= 1.0f)
		{
			vectoangles(from_eyes, face_angles);
		}
	}
	// (either line within the limits is "facing": the eyes' or, as before, the muzzle's - a figure without a head
	// bolt has its origin, its feet, as the eye point)
	if ((fabs(AngleDelta(face_angles[YAW], view_angles[YAW])) > NPC_AIM_CORRECT_YAW
		|| fabs(AngleDelta(face_angles[PITCH], view_angles[PITCH])) > NPC_AIM_CORRECT_PITCH)
		&& (fabs(AngleDelta(aim_angles[YAW], view_angles[YAW])) > NPC_AIM_CORRECT_YAW
			|| fabs(AngleDelta(aim_angles[PITCH], view_angles[PITCH])) > NPC_AIM_CORRECT_PITCH))
	{
		return;
	}

	float error = NPC_AIM_ERROR_BASE + static_cast<float>(6 - ent->NPC->currentAim) * NPC_AIM_ERROR_PER_POINT;
	if (g_spskill->integer == 0)
	{
		error *= 1.5f;
	}
	else if (g_spskill->integer >= 2)
	{
		error *= 0.75f;
	}
	if (error < NPC_AIM_ERROR_BASE * 0.75f)
	{
		error = NPC_AIM_ERROR_BASE * 0.75f;
	}
	else if (error > NPC_AIM_ERROR_MAX)
	{
		error = NPC_AIM_ERROR_MAX;
	}

	aim_angles[PITCH] += Q_flrand(-1.0f, 1.0f) * error;
	aim_angles[YAW] += Q_flrand(-1.0f, 1.0f) * error;
	AngleVectors(aim_angles, forward_vec, vright_vec, up);
}

extern void FireOverheatFail(gentity_t* ent);
//---------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------------
// A PLAYER'S SHOT GOES AT WHAT IS IN THE MIDDLE OF THE SCREEN (DH 2026-12-01; g_aimConverge 1, 0 = as before).
// FireWeapon starts a shot at the gun's muzzle in the pose of the moment and used to send it along the view angles:
// the camera's direction put on the muzzle. With the gun held lower, further to the side or in a gait clip the
// shot flew past what he aimed at by that offset, and the crosshair wandered with the gun. Now the point he aims at
// is found first (a ray through the middle of the screen), and the shot flies from the muzzle AT that point - so
// any animation can hold the gun as it likes. What follows in the weapon functions (spread for running, walking,
// the blaster mishap levels, alt fire ...) is added to this direction as it was to the view direction.
// ---------------------------------------------------------------------------------------------------------------
// The guns whose shots a PLAYER aims this way: the NPCs' list (WP_NPCAimsGun) and the three it leaves out because NPCs
// have their own aiming for them - for the player they fly / trace straight like the others.
static qboolean WP_PlayerAimsGun(const int weapon)
{
	switch (weapon)
	{
	case WP_DISRUPTOR:
	case WP_ROCKET_LAUNCHER:
	case WP_CONCUSSION:
	case WP_RAPID_FIRE_CONC:
		return qtrue;
	default:
		return WP_NPCAimsGun(weapon);
	}
}

extern bool in_camera;
constexpr float AIM_CONVERGE_RANGE = 8192.0f;
constexpr float AIM_CONVERGE_MIN_AHEAD = 48.0f; // a target nearer than this ahead of the muzzle: the view direction as before
constexpr float AIM_CONVERGE_MIN_DOT = 0.819f;  // the muzzle's line to the target more than 35 degrees off the view: as before

// The ray a player (or a figure he controls) aims with. qfalse: no convergence for this figure / gun right now.
// Used by FireWeapon and by the crosshair (cg_draw.cpp), so both always mean the same point.
qboolean WP_PlayerAimRay(const gentity_t* ent, vec3_t start, vec3_t dir)
{
	if (!g_aimConverge || !g_aimConverge->integer || !ent || !ent->client || in_camera)
	{
		return qfalse;
	}
	if (ent->s.number >= MAX_CLIENTS && !G_ControlledByPlayer(ent))
	{
		return qfalse; // NPCs: WP_NPCAimAtEnemy
	}
	if (!WP_PlayerAimsGun(ent->s.weapon) || G_IsRidingVehicle(ent))
	{
		return qfalse; // thrown / placed / locked-on things, the sniper scope, vehicles and turrets keep their own aim
	}
	vec3_t eye = {}, view_dir = {};
	VectorCopy(ent->client->renderInfo.eyePoint, eye);
	AngleVectors(ent->client->ps.viewangles, view_dir, nullptr, nullptr);
	VectorCopy(eye, start);
	VectorCopy(view_dir, dir);
	// the camera, when it is his own view: within 15 degrees of where he looks and no further than 400 units from his
	// eyes (a security camera, a remote view or a frame before the first picture is not)
	if (VectorLengthSquared(cg.refdef.viewaxis[0]) > 0.5f && DotProduct(cg.refdef.viewaxis[0], view_dir) > 0.966f
		&& DistanceSquared(cg.refdef.vieworg, eye) < 400.0f * 400.0f)
	{
		vec3_t to_eye = {};
		VectorCopy(cg.refdef.viewaxis[0], dir);
		VectorSubtract(eye, cg.refdef.vieworg, to_eye);
		// level with the figure: a third person camera is behind him, and what stands between it and him is not his target
		float level_with = DotProduct(to_eye, dir);
		if (level_with < 0.0f)
		{
			level_with = 0.0f;
		}
		VectorMA(cg.refdef.vieworg, level_with, dir, start);
		if (level_with > 0.0f)
		{
			// that point can sit in a low ceiling or a wall beside him: then from the camera itself, or from his eyes
			trace_t tr;
			gi.trace(&tr, start, vec3_origin, vec3_origin, start, ent->s.number, MASK_SOLID, static_cast<EG2_Collision>(0), 0);
			if (tr.startsolid || tr.allsolid)
			{
				VectorCopy(eye, start);
			}
		}
	}
	return qtrue;
}

// Call after the muzzle point is known (and muzzle2, where a second gun fires from its own): replaces forward_vec
// (and vright_vec, up) by the direction from the muzzle to what the player aims at.
static void WP_PlayerAimAtCrosshair(const gentity_t* ent)
{
	vec3_t start = {}, dir = {}, end = {}, from = {}, to_target = {}, aim_angles = {};
	if (!WP_PlayerAimRay(ent, start, dir))
	{
		return;
	}
	trace_t tr;
	VectorMA(start, AIM_CONVERGE_RANGE, dir, end);
	gi.trace(&tr, start, vec3_origin, vec3_origin, end, ent->s.number, MASK_SHOT, static_cast<EG2_Collision>(0), 0);
	if (tr.startsolid || tr.allsolid)
	{
		return;
	}
	VectorCopy(muzzle, from);
	if (!cg_trueguns.integer && !cg.renderingThirdPerson && ent->weaponModel[1] > 0 && DistanceSquared(muzzle, muzzle2) < 48.0f * 48.0f)
	{
		// first person with two guns: every other shot starts at muzzle2 with this same direction - aim from between them
		VectorAdd(muzzle, muzzle2, from);
		VectorScale(from, 0.5f, from);
	}
	VectorSubtract(tr.endpos, from, to_target);
	const float ahead = DotProduct(to_target, dir);
	if (ahead < AIM_CONVERGE_MIN_AHEAD || VectorNormalize(to_target) < 1.0f || DotProduct(to_target, dir) < AIM_CONVERGE_MIN_DOT)
	{
		return; // right at the muzzle or far off to the side of it: the view direction as before
	}
	vectoangles(to_target, aim_angles);
	AngleVectors(aim_angles, forward_vec, vright_vec, up);
}

// ---------------------------------------------------------------------------------------------------------------
// AI clips and reloads (2026-10-31, DH: enemies should stop to reload like real people; see weapons.h). Gunner NPCs
// count the shots of their clip (FireWeapon -> G_AIClipShot). When it is empty they reload for the gun's reload time:
// no firing (ps.weaponTime + shotTime), BOTH_RELOAD, the reload sound, a duck (the "duck" timer the gunner AI already
// obeys while standing) or a run to a cover combat point close by, and now and then a "cover me" callout.
// Clip sizes and reload times come from the weapon variant (the gun data) or the stock gun defaults (BG_WeaponClipShots).
// The reserve ammo stays as before (NPCs top it up). g_aiReload 0 = the old endless fire; g_aiClipScale x every clip.
// ---------------------------------------------------------------------------------------------------------------
extern cvar_t* g_aiReload;
extern cvar_t* g_aiClipScale;
extern qboolean PM_HasAnimation(const gentity_t* ent, int animation);
extern void G_AddVoiceEvent(const gentity_t* self, int event, int speak_debounce_time);

constexpr float AI_RELOAD_COVER_DIST = 384.0f; // only run to cover this close
static int aiReloadCalloutTime[TEAM_NUM_TEAMS]; // per team, so a whole squad doesn't shout at once

static qboolean G_AIUsesClips(const gentity_t* ent)
{
	if (!g_aiReload || !g_aiReload->integer || !ent || !ent->client || !ent->NPC)
	{
		return qfalse;
	}
	if (ent->s.number == 0 || G_ControlledByPlayer(ent) || G_IsRidingVehicle(ent))
	{
		return qfalse; // the player keeps the manual reload
	}
	switch (ent->client->NPC_class)
	{
	case CLASS_ATST:
	case CLASS_VEHICLE:
	case CLASS_DROIDEKA: // has its own reload
	case CLASS_GALAKMECH:
	case CLASS_MARK1:
	case CLASS_MARK2:
	case CLASS_PROBE:
	case CLASS_REMOTE:
	case CLASS_SEEKER:
	case CLASS_SENTRY:
	case CLASS_INTERROGATOR:
		return qfalse;
	default:
		break;
	}
	return BG_WeaponClipShots(ent->client->ps.weaponVariant, ent->client->ps.weapon) > 0 ? qtrue : qfalse;
}

static int G_AIClipSize(const gentity_t* ent)
{
	int clip = BG_WeaponClipShots(ent->client->ps.weaponVariant, ent->client->ps.weapon);

	if (g_aiClipScale && g_aiClipScale->value > 0.0f)
	{
		clip = static_cast<int>(clip * g_aiClipScale->value + 0.5f);
	}
	return clip < 1 ? 1 : clip;
}

extern void G_GunStancePlay(gentity_t * ent, int clip); // bg_pmove.cpp

static void G_AIStartReload(gentity_t* ent)
{
	gclient_t* client = ent->client;
	const int reload_time = BG_WeaponReloadTime(client->ps.weaponVariant, client->ps.weapon);

	ent->aiClipShots = 0;

	// no shooting until the reload is done
	if (client->ps.weaponTime < reload_time)
	{
		client->ps.weaponTime = reload_time;
	}
	client->ps.weaponstate = WEAPON_RELOADING;
	ent->NPC->shotTime = level.time + reload_time;

	// stop aiming down the gun
	client->ps.communicatingflags &= ~(1u << CF_AIMINGGUN);
	client->IsAiming = qfalse;

	if (PM_HasAnimation(ent, BOTH_RELOAD))
	{
		NPC_SetAnim(ent, SETANIM_TORSO, BOTH_RELOAD, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_RESTART);
	}
	{
		G_GunStancePlay(ent, 4); // GUNCLIP_RELOAD: standing in a gun stance, the weapon set's whole-body reload (g_gunStance)
	}
	G_SoundOnEnt(ent, CHAN_WEAPON, "sound/weapons/reload.mp3");

	// get down while reloading (the gunner AI crouches while this runs and it isn't moving)
	TIMER_Set(ent, "duck", reload_time);

	// cover close by (maps with combat points): run there while reloading
	if (ent->enemy && level.numCombatPoints > 0 && ent->NPC->combatPoint == -1)
	{
		vec3_t here = {};

		VectorCopy(ent->currentOrigin, here);
		SaveNPCGlobals();
		SetNPCGlobals(ent);

		const int cp = NPC_FindCombatPoint(ent->currentOrigin, ent->enemy->currentOrigin, here,
			CP_COVER | CP_AVOID_ENEMY | CP_HAS_ROUTE, 0, -1);

		if (cp != -1 && DistanceSquared(level.combatPoints[cp].origin, ent->currentOrigin) <
			AI_RELOAD_COVER_DIST * AI_RELOAD_COVER_DIST)
		{
			vec3_t cover = {};

			VectorCopy(level.combatPoints[cp].origin, cover);
			NPC_SetCombatPoint(cp);
			NPC_SetMoveGoal(ent, cover, 8, qtrue, cp);
			TIMER_Set(ent, "verifyCP", reload_time + 1000);
			TIMER_Set(ent, "roamTime", reload_time + 1000);
		}
		RestoreNPCGlobals();
	}

	// "cover me!" now and then
	const int team = client->playerTeam;
	if (team > TEAM_FREE && team < TEAM_NUM_TEAMS)
	{
		if (aiReloadCalloutTime[team] > level.time + 20000)
		{
			aiReloadCalloutTime[team] = 0; // a new level
		}
		if (aiReloadCalloutTime[team] < level.time && Q_irand(0, 1))
		{
			G_AddVoiceEvent(ent, Q_irand(EV_COVER1, EV_COVER5), 3000);
			aiReloadCalloutTime[team] = level.time + Q_irand(6000, 10000);
		}
	}
}

// a gunner NPC fired a shot: count it, reload when the clip is empty
static void G_AIClipShot(gentity_t* ent, const qboolean alt_fire)
{
	if (!G_AIUsesClips(ent))
	{
		return;
	}
	if (ent->aiClipWeapon != ent->client->ps.weapon)
	{
		ent->aiClipWeapon = ent->client->ps.weapon; // a fresh clip with a new gun
		ent->aiClipShots = 0;
	}

	int cost = 1;
	if (alt_fire)
	{
		// big alt shots use more of the clip
		const weaponData_t* wd = &weaponData[ent->client->ps.weapon];
		if (wd->energyPerShot > 0 && wd->altEnergyPerShot > wd->energyPerShot)
		{
			cost = wd->altEnergyPerShot / wd->energyPerShot;
			if (cost > 8)
			{
				cost = 8;
			}
		}
	}
	ent->aiClipShots += cost;

	if (ent->aiClipShots >= G_AIClipSize(ent))
	{
		G_AIStartReload(ent);
	}
}

extern void G_GunStanceReloadClip(gentity_t* ent); // bg_pmove.cpp
void FireWeapon(gentity_t* ent, const qboolean alt_fire)
//---------------------------------------------------------
{
	// SAFETY FIX: ent or ent->client may be NULL in edge cases (bad spawns, scripts, vehicles)
	if (ent == nullptr || ent->client == nullptr)
	{
		Com_Printf(S_COLOR_YELLOW "FireWeapon: NULL ent or ent->client\n");
		return;
	}

	float alert = 256;
	const Vehicle_t* p_veh = nullptr;

	// track shots taken for accuracy tracking.
	ent->client->ps.persistant[PERS_ACCURACY_SHOTS]++;

	if (PM_ReloadAnim(ent->client->ps.torsoAnim) || PM_WeponRestAnim(ent->client->ps.torsoAnim))
	{
		return;
	}

	if (ent->weaponfiredelaytime > level.time)
	{
		return;
	}

	if (ent->s.weapon == WP_DROIDEKA && PM_RunningAnim(ent->client->ps.legsAnim))
	{
		return;
	}

	if (ent && ent->client && ent->client->NPC_class == CLASS_DROIDEKA && PM_RunningAnim(ent->client->ps.legsAnim))
	{
		return;
	}

	if (ent && ent->client && ent->client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_FOURTEEN && IsHoldingReloadableGun(ent))
	{
		if (ent->s.number < MAX_CLIENTS || G_ControlledByPlayer(ent))
		{
			FireOverheatFail(ent);
			return;
		}
		else
		{
			if (ent->s.weapon == WP_DROIDEKA)
			{
				NPC_SetAnim(ent, SETANIM_TORSO, BOTH_RELOAD_DEKA, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			else
			{
				NPC_SetAnim(ent, SETANIM_TORSO, BOTH_RELOADFAIL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
			G_GunStanceReloadClip(ent); // standing in a gun stance: the set's whole-body fail clip (g_gunStance) (MD9 PR #27)
			G_SoundOnEnt(ent, CHAN_WEAPON, "sound/weapons/reloadfail.mp3");
			G_SoundOnEnt(ent, CHAN_VOICE_ATTEN, "*pain25.wav");
			G_Damage(ent, nullptr, nullptr, nullptr, ent->currentOrigin, 2, DAMAGE_NO_ARMOR, MOD_LAVA);
			ent->reloadTime = level.time + fire_deley_time();
			return;
		}
	}

	// If this is a vehicle, fire it's weapon and we're done.
	if (ent && ent->client && ent->client->NPC_class == CLASS_VEHICLE)
	{
		FireVehicleWeapon(ent, alt_fire);
		return;
	}

	// set aiming directions
	if (ent && ent->s.weapon == WP_DISRUPTOR && alt_fire)
	{
		if (ent->NPC)
		{
			//snipers must use the angles they actually did their shot trace with
			AngleVectors(ent->lastAngles, forward_vec, vright_vec, up);
		}
	}
	else if (ent && (ent->s.weapon == WP_ATST_SIDE || ent->s.weapon == WP_ATST_MAIN))
	{
		vec3_t muzzle1 = {};

		VectorCopy(ent->client->renderInfo.muzzlePoint, muzzle1);

		if (!ent->s.number)
		{
			//player driving an AT-ST
			//SIGH... because we can't anticipate alt-fire, must calc muzzle here and now
			mdxaBone_t boltMatrix = {};
			int bolt = 0;

			if (ent->client->ps.weapon == WP_ATST_MAIN)
			{
				//FIXME: alt_fire should fire both barrels, but slower?
				if (ent->alt_fire)
				{
					bolt = ent->handRBolt;
				}
				else
				{
					bolt = ent->handLBolt;
				}
			}
			else
			{
				// ATST SIDE weapons
				if (ent->alt_fire)
				{
					if (gi.G2API_GetSurfaceRenderStatus(&ent->ghoul2[ent->playerModel], "head_light_blaster_cann"))
					{
						//don't have it!
						return;
					}
					bolt = ent->genericBolt2;
				}
				else
				{
					if (gi.G2API_GetSurfaceRenderStatus(&ent->ghoul2[ent->playerModel], "head_concussion_charger"))
					{
						//don't have it!
						return;
					}
					bolt = ent->genericBolt1;
				}
			}

			vec3_t yaw_only_angles = { 0, ent->currentAngles[YAW], 0 };
			if (ent->currentAngles[YAW] != ent->client->ps.legsYaw)
			{
				yaw_only_angles[YAW] = ent->client->ps.legsYaw;
			}
			gi.G2API_GetBoltMatrix(ent->ghoul2, ent->playerModel, bolt, &boltMatrix, yaw_only_angles, ent->currentOrigin,
				cg.time ? cg.time : level.time, nullptr, ent->s.modelScale);

			// work the matrix axis stuff into the original axis and origins used.
			gi.G2API_GiveMeVectorFromMatrix(boltMatrix, ORIGIN, ent->client->renderInfo.muzzlePoint);
			gi.G2API_GiveMeVectorFromMatrix(boltMatrix, NEGATIVE_Y, ent->client->renderInfo.muzzleDir);
			ent->client->renderInfo.mPCalcTime = level.time;

			AngleVectors(ent->client->ps.viewangles, forward_vec, vright_vec, up);
		}
		else if (!ent->enemy)
		{
			//an NPC with no enemy to auto-aim at
			VectorCopy(ent->client->renderInfo.muzzleDir, forward_vec);
		}
		else
		{
			vec3_t angle_to_enemy1 = {};
			vec3_t enemy_org1 = {};
			vec3_t delta1 = {};
			//NPC, auto-aim at enemy
			CalcEntitySpot(ent->enemy, SPOT_HEAD, enemy_org1);

			VectorSubtract(enemy_org1, muzzle1, delta1);

			vectoangles(delta1, angle_to_enemy1);
			AngleVectors(angle_to_enemy1, forward_vec, vright_vec, up);
		}
	}
	else if (ent && ent->client && ent->s.weapon == WP_BOT_LASER && ent->enemy)
	{
		vec3_t delta1 = {}, enemy_org1 = {}, muzzle1 = {};
		vec3_t angle_to_enemy1 = {};

		CalcEntitySpot(ent->enemy, SPOT_HEAD, enemy_org1);
		CalcEntitySpot(ent, SPOT_WEAPON, muzzle1);

		VectorSubtract(enemy_org1, muzzle1, delta1);

		vectoangles(delta1, angle_to_enemy1);
		AngleVectors(angle_to_enemy1, forward_vec, vright_vec, up);
	}
	else
	{
		if ((p_veh = G_IsRidingVehicle(ent)) != nullptr) //riding a vehicle
		{
			//use our muzzleDir, can't use viewangles or vehicle m_vOrientation because we may be animated to shoot left or right...
			if (ent->s.eFlags & EF_NODRAW) //we're inside it
			{
				vec3_t aimAngles = {};
				VectorCopy(ent->client->renderInfo.muzzleDir, forward_vec);
				vectoangles(forward_vec, aimAngles);
				//we're only keeping the yaw
				aimAngles[PITCH] = ent->client->ps.viewangles[PITCH];
				aimAngles[ROLL] = 0;
				AngleVectors(aimAngles, forward_vec, vright_vec, up);
			}
			else
			{
				vec3_t actor_right = {};
				vec3_t actor_fwd = {};

				VectorCopy(ent->client->renderInfo.muzzlePoint, muzzle);
				AngleVectors(ent->currentAngles, actor_fwd, actor_right, nullptr);

				// Aiming Left
				//-------------
				if (ent->client->ps.torsoAnim == BOTH_VT_ATL_G || ent->client->ps.torsoAnim == BOTH_VS_ATL_G)
				{
					VectorScale(actor_right, -1.0f, forward_vec);
				}

				// Aiming Right
				//--------------
				else if (ent->client->ps.torsoAnim == BOTH_VT_ATR_G || ent->client->ps.torsoAnim == BOTH_VS_ATR_G)
				{
					VectorCopy(actor_right, forward_vec);
				}

				// Aiming Forward
				//----------------
				else
				{
					VectorCopy(actor_fwd, forward_vec);
				}

				// If We Have An Enemy, Fudge The Aim To Hit The Enemy
				if (ent->enemy)
				{
					vec3_t toEnemy = {};
					VectorSubtract(ent->enemy->currentOrigin, ent->currentOrigin, toEnemy);
					VectorNormalize(toEnemy);
					if (DotProduct(toEnemy, forward_vec) > 0.75f &&
						(ent->s.number == 0 && !Q_irand(0, 2) || // the player has a 1 in 3 chance
							ent->s.number != 0 && !Q_irand(0, 5))) // other guys have a 1 in 6 chance
					{
						VectorCopy(toEnemy, forward_vec);
					}
					else
					{
						forward_vec[0] += Q_flrand(-0.1f, 0.1f);
						forward_vec[1] += Q_flrand(-0.1f, 0.1f);
						forward_vec[2] += Q_flrand(-0.1f, 0.1f);
					}
				}
			}
		}
		else
		{
			AngleVectors(ent->client->ps.viewangles, forward_vec, vright_vec, up);
		}
	}

	ent->alt_fire = alt_fire;
	if (!p_veh)
	{
		if (ent->NPC && ent->NPC->scriptFlags & SCF_FIRE_WEAPON_NO_ANIM)
		{
			VectorCopy(ent->client->renderInfo.muzzlePoint, muzzle);
			VectorCopy(ent->client->renderInfo.muzzleDir, forward_vec);
			MakeNormalVectors(forward_vec, vright_vec, up);
		}
		else
		{
			calcmuzzlePoint(ent, forward_vec, muzzle, 0);
			WP_NPCAimAtEnemy(ent);

			if (!cg_trueguns.integer && !cg.renderingThirdPerson && ent->client->ps.eFlags & EF2_DUAL_WEAPONS)
			{
				calcmuzzlePoint2(ent, muzzle2, 0);
			}
			if (ent->s.weapon == WP_DROIDEKA)
			{
				calcmuzzlePoint2(ent, muzzle2, 0);
			}
			WP_PlayerAimAtCrosshair(ent); // the player's shot: from the muzzle at what is in the middle of the screen (g_aimConverge)

			if (!doesnot_drain_mishap(ent) && ent->client->ps.BlasterAttackChainCount <= BLASTERMISHAPLEVEL_FULL)
			{
				if (ent->s.weapon == WP_REPEATER)
				{
					ent->client->cloneFired++;

					if (ent->client->cloneFired == 2)
					{
						if (ent->client->usercmd.forwardmove == 0 && ent->client->usercmd.rightmove == 0)
						{
							G_AddBlasterAttackChainCount(ent, BLASTERMISHAPLEVEL_MIN);
						}
						else
						{
							G_AddBlasterAttackChainCount(ent, BLASTERMISHAPLEVEL_TWO);
						}

						ent->client->cloneFired = 0;
					}
				}
				else if (ent->s.weapon == WP_Z6_ROTARY_CANNON)
				{
					// the minigun builds fatigue every 4th shot (MovieDuels)
					ent->client->cloneFired++;

					if (ent->client->cloneFired >= 4)
					{
						G_AddBlasterAttackChainCount(ent, BLASTERMISHAPLEVEL_MIN);
						ent->client->cloneFired = 0;
					}
				}
				else if (ent->s.weapon == WP_DROIDEKA)
				{
					ent->client->DekaFired++;

					if (ent->client->DekaFired == 5)
					{
						G_AddBlasterAttackChainCount(ent, BLASTERMISHAPLEVEL_MIN);

						ent->client->DekaFired = 0;
					}
				}
				else if (ent->s.weapon == WP_DISRUPTOR)
				{
					G_AddBlasterAttackChainCount(ent, BLASTERMISHAPLEVEL_THREE);
				}
				else
				{
					ent->client->BoltsFired++;

					if (ent->client->BoltsFired == 2)
					{
						if (ent->client->usercmd.forwardmove == 0 && ent->client->usercmd.rightmove == 0)
						{
							G_AddBlasterAttackChainCount(ent, BLASTERMISHAPLEVEL_MIN);
						}
						else
						{
							G_AddBlasterAttackChainCount(ent, Q_irand(BLASTERMISHAPLEVEL_MIN, BLASTERMISHAPLEVEL_TWO)); // 1 was not enough
						}

						ent->client->BoltsFired = 0;
					}
				}
			}
		}
	}

	// fire the specific weapon
	switch (ent->s.weapon)
	{
		// Player weapons
		//-----------------
	case WP_SABER:
		return;

	case WP_SBD_PISTOL:
		WP_FireBryarsbdPistol(ent, alt_fire);
		break;
	case WP_BRYAR_PISTOL:
		WP_FireBryarPistolold(ent, alt_fire);
		break;
	case WP_BLASTER_PISTOL:
		if (!cg_trueguns.integer && !cg.renderingThirdPerson)
		{
			WP_FireBryarPistolDuals(ent, alt_fire, qfalse);

			if (ent->client->ps.eFlags & EF2_DUAL_WEAPONS)
			{
				WP_FireBryarPistolDuals(ent, alt_fire, qtrue);
			}
		}
		else
		{
			WP_FireBryarPistol(ent, alt_fire);
		}
		break;

	case WP_BLASTER:
		WP_FireBlaster(ent, alt_fire);
		break;

	case WP_TUSKEN_RIFLE:
		if (alt_fire)
		{
			WP_FireTuskenRifle(ent);
		}
		else
		{
			WP_Melee(ent);
		}
		break;

	case WP_DISRUPTOR:
		alert = 50; // if you want it to alert enemies, remove this
		WP_FireDisruptor(ent, alt_fire);
		break;

	case WP_BOWCASTER:
		WP_FireBowcaster(ent, alt_fire);
		break;

	case WP_REPEATER:
		WP_FireRepeater(ent, alt_fire);
		break;

	case WP_Z6_ROTARY_CANNON:
		WP_FireZ6RotaryCannon(ent);
		break;

	case WP_DEMP2:
		WP_FireDEMP2(ent, alt_fire);
		break;

	case WP_FLECHETTE:
		WP_FireFlechette(ent, alt_fire);
		break;

	case WP_ROCKET_LAUNCHER:
		WP_FireRocket(ent, alt_fire);
		break;

	case WP_CONCUSSION:
		WP_Concussion(ent, alt_fire);
		break;

	case WP_THERMAL:
		WP_FireThermalDetonator(ent, alt_fire);
		break;

	case WP_TRIP_MINE:
		alert = 0; // if you want it to alert enemies, remove this
		WP_PlaceLaserTrap(ent, alt_fire);
		break;

	case WP_DET_PACK:
		alert = 0; // if you want it to alert enemies, remove this
		WP_FireDetPack(ent, alt_fire);
		break;

	case WP_BOT_LASER:
		WP_BotLaser(ent);
		break;

	case WP_EMPLACED_GUN:
		// doesn't care about whether it's alt-fire or not.  We can do an alt-fire if needed
		WP_EmplacedFire(ent);
		break;

	case WP_MELEE:
		alert = 0; // if you want it to alert enemies, remove this
		if (!alt_fire)
		{
			WP_Melee(ent);
		}
		break;

	case WP_ATST_MAIN:
		WP_ATSTMainFire(ent);
		break;

	case WP_ATST_SIDE:

		// TEMP
		if (alt_fire)
		{
			WP_ATSTSideAltFire(ent);
		}
		else
		{
			WP_ATSTSideFire(ent);
		}
		break;

	case WP_TIE_FIGHTER:
		// TEMP
		WP_EmplacedFire(ent);
		break;

	case WP_RAPID_FIRE_CONC:
		// TEMP
		if (alt_fire)
		{
			WP_FireRepeater(ent, alt_fire);
		}
		else
		{
			WP_EmplacedFire(ent);
		}
		break;

	case WP_STUN_BATON:
		WP_FireStunBaton(ent, alt_fire);
		break;

	case WP_JAWA:
		WP_FireJawaPistol(ent, qfalse); // never an alt-fire?
		break;

	case WP_SCEPTER:
		WP_FireScepter(ent, alt_fire);
		break;

	case WP_NOGHRI_STICK:
		if (!alt_fire)
		{
			WP_FireNoghriStick(ent);
		}
		//else does melee attack/damage/func
		break;
	case WP_WRIST_BLASTER:
		WP_FireWristPistol(ent, alt_fire);
		break;

	case WP_DROIDEKA:
		if (!cg_trueguns.integer && !cg.renderingThirdPerson)
		{
			WP_FireDroidekaFPPistolDuals(ent, alt_fire, qtrue); // in first person // should never happen with deka
		}
		else
		{
			WP_FireDroidekaDualPistol(ent, alt_fire);
		}
		break;

	case WP_TUSKEN_STAFF:
	default:
		return;
	}

	G_AIClipShot(ent, alt_fire); // AI clips and reloads (2026-10-31)

	if (!ent->s.number)
	{
		if (ent->s.weapon == WP_FLECHETTE || ent->s.weapon == WP_BOWCASTER && !alt_fire)
		{
			//these can fire multiple shots, count them individually within the firing functions
		}
		else if (W_AccuracyLoggableWeapon(ent->s.weapon, alt_fire, MOD_UNKNOWN))
		{
			ent->client->sess.missionStats.shotsFired++;
		}
	}
	// We should probably just use this as a default behavior, in special cases, just set alert to false.
	if (ent->s.number == 0 && alert > 0)
	{
		if (ent->client->ps.groundEntityNum == ENTITYNUM_WORLD //FIXME: check for sand contents type?
			&& ent->s.weapon != WP_STUN_BATON
			&& ent->s.weapon != WP_MELEE
			&& ent->s.weapon != WP_TUSKEN_STAFF
			&& ent->s.weapon != WP_THERMAL
			&& ent->s.weapon != WP_TRIP_MINE
			&& ent->s.weapon != WP_DET_PACK)
		{
			//the vibration of the shot carries through your feet into the ground
			AddSoundEvent(ent, muzzle, alert, AEL_DISCOVERED, qfalse, qtrue);
		}
		else
		{
			//an in-air alert
			AddSoundEvent(ent, muzzle, alert, AEL_DISCOVERED);
		}
		AddSightEvent(ent, muzzle, alert * 2, AEL_DISCOVERED, 20);
	}
}

//NOTE: Emplaced gun moved to g_emplaced.cpp

/*QUAKED misc_weapon_shooter (1 0 0) (-8 -8 -8) (8 8 8) ALTFIRE TOGGLE
ALTFIRE - fire the alt-fire of the chosen weapon
TOGGLE - keep firing until used again (fires at intervals of "wait")

"wait" - debounce time between refires (defaults to 500)
"delay" - speed of WP_THERMAL (default is 900)
"random" - ranges from 0 to random, added to wait (defaults to 0)

"target" - what to aim at (will update aim every frame if it's a moving target)

"weapon" - specify the weapon to use (default is WP_BLASTER)
	WP_BRYAR_PISTOL
	WP_BLASTER
	WP_DISRUPTOR
	WP_BOWCASTER
	WP_REPEATER
	WP_DEMP2
	WP_FLECHETTE
	WP_ROCKET_LAUNCHER
	WP_CONCUSSION
	WP_THERMAL
	WP_TRIP_MINE
	WP_DET_PACK
	WP_STUN_BATON
	WP_EMPLACED_GUN
	WP_BOT_LASER
	WP_TURRET
	WP_ATST_MAIN
	WP_ATST_SIDE
	WP_TIE_FIGHTER
	WP_RAPID_FIRE_CONC
	WP_BLASTER_PISTOL
*/
void misc_weapon_shooter_fire(gentity_t* self)
{
	FireWeapon(self, static_cast<qboolean>((self->spawnflags & 1) != 0));
	if (self->spawnflags & 2)
	{
		//repeat
		self->e_ThinkFunc = thinkF_misc_weapon_shooter_fire;
		if (self->random)
		{
			self->nextthink = level.time + self->wait + static_cast<int>(Q_flrand(0.0f, 1.0f) * self->random);
		}
		else
		{
			self->nextthink = level.time + self->wait;
		}
	}
}

void misc_weapon_shooter_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	if (self->e_ThinkFunc == thinkF_misc_weapon_shooter_fire)
	{
		//repeating fire, stop
		self->e_ThinkFunc = thinkF_NULL;
		self->nextthink = -1;
		return;
	}
	//otherwise, fire
	misc_weapon_shooter_fire(self);
}

void misc_weapon_shooter_aim(gentity_t* self)
{
	//update my aim
	if (self->target)
	{
		gentity_t* targ = G_Find(nullptr, FOFS(targetname), self->target);
		if (targ)
		{
			self->enemy = targ;
			VectorSubtract(targ->currentOrigin, self->currentOrigin, self->client->renderInfo.muzzleDir);
			VectorCopy(targ->currentOrigin, self->pos1);
			vectoangles(self->client->renderInfo.muzzleDir, self->client->ps.viewangles);
			SetClientViewAngle(self, self->client->ps.viewangles);
			//FIXME: don't keep doing this unless target is a moving target?
			self->nextthink = level.time + FRAMETIME;
		}
		else
		{
			self->enemy = nullptr;
		}
	}
}

extern stringID_table_t WPTable[];

void SP_misc_weapon_shooter(gentity_t* self)
{
	//alloc a client just for the weapon code to use
	self->client = static_cast<gclient_t*>(gi.Malloc(sizeof(gclient_t), TAG_G_ALLOC, qtrue));

	//set weapon
	self->s.weapon = self->client->ps.weapon = WP_BLASTER;
	if (self->paintarget)
	{
		//use a different weapon
		self->s.weapon = self->client->ps.weapon = GetIDForString(WPTable, self->paintarget);
	}

	//set where our muzzle is
	VectorCopy(self->s.origin, self->client->renderInfo.muzzlePoint);
	//permanently updated
	self->client->renderInfo.mPCalcTime = Q3_INFINITE;

	//set up to link
	if (self->target)
	{
		self->e_ThinkFunc = thinkF_misc_weapon_shooter_aim;
		self->nextthink = level.time + START_TIME_LINK_ENTS;
	}
	else
	{
		//just set aim angles
		VectorCopy(self->s.angles, self->client->ps.viewangles);
		AngleVectors(self->s.angles, self->client->renderInfo.muzzleDir, nullptr, nullptr);
	}

	//set up to fire when used
	self->e_UseFunc = useF_misc_weapon_shooter_use;

	if (!self->wait)
	{
		self->wait = 500;
	}
}

/*
======================================================================

GRAPPLING HOOK

======================================================================
*/
extern gentity_t* fire_grapple(gentity_t* self, vec3_t start, vec3_t dir);
extern gentity_t* fire_stun(gentity_t* self, vec3_t start, vec3_t dir);

void Weapon_GrapplingHook_Fire(gentity_t* ent)
{
	vec3_t forward = {}, right = {}, vup = {};

	AngleVectors(ent->client->ps.viewangles, forward, right, vup);
	calcmuzzlePoint(ent, forward, muzzle, 0);
	if (!ent->client->fireHeld && !ent->client->hook)
	{
		fire_grapple(ent, muzzle, forward);
	}
	ent->client->fireHeld = qtrue;
}

void Weapon_AltStun_Fire(gentity_t* ent)
{
	vec3_t forward = {}, right = {}, vup = {};

	AngleVectors(ent->client->ps.viewangles, forward, right, vup);
	calcmuzzlePoint(ent, forward, muzzle, 0);
	if (!ent->client->stunHeld && !ent->client->stun)
	{
		fire_stun(ent, muzzle, forward);
		ent->client->ps.pm_flags &=
			~(PMF_BLOCK_HELD |
				PMF_KICK_HELD |
				PMF_DASH_HELD);
	}
	ent->client->stunHeld = qtrue;
}

void Weapon_HookFree(gentity_t* ent)
{
	ent->parent->client->fireHeld = qfalse;
	ent->parent->client->hookhasbeenfired = qfalse;
	ent->parent->client->hook = nullptr;
	ent->parent->client->ps.pm_flags &= ~PMF_GRAPPLE_PULL;
	G_FreeEntity(ent);
}

void Weapon_StunFree(gentity_t* ent)
{
	ent->parent->client->stunHeld = qfalse;
	ent->parent->client->stunhasbeenfired = qfalse;
	ent->parent->client->stun = nullptr;
	ent->parent->client->ps.pm_flags &= ~PMF_GRAPPLE_PULL;
	G_FreeEntity(ent);
}

void Weapon_HookThink(gentity_t* ent)
{
	if (ent->enemy)
	{
		vec3_t v{}, oldorigin = {};

		VectorCopy(ent->currentOrigin, oldorigin);
		v[0] = ent->enemy->currentOrigin[0] + (ent->enemy->mins[0] + ent->enemy->maxs[0]) * 0.5;
		v[1] = ent->enemy->currentOrigin[1] + (ent->enemy->mins[1] + ent->enemy->maxs[1]) * 0.5;
		v[2] = ent->enemy->currentOrigin[2] + (ent->enemy->mins[2] + ent->enemy->maxs[2]) * 0.5;
		SnapVectorTowards(v, oldorigin); // save net bandwidth

		G_SetOrigin(ent, v);
		ent->nextthink = level.time + 50; //continue to think if attached to an enemy!
	}

	VectorCopy(ent->currentOrigin, ent->parent->client->ps.lastHitLoc);
}

void Weapon_StunThink(gentity_t* ent)
{
	if (ent->enemy)
	{
		vec3_t v{}, oldorigin = {};

		VectorCopy(ent->currentOrigin, oldorigin);

		G_SetOrigin(ent, v);
		ent->nextthink = level.time + 50; //continue to think if attached to an enemy!
	}

	VectorCopy(ent->currentOrigin, ent->parent->client->ps.lastHitLoc);
}

/*
======================
SnapVectorTowards

Round a vector to integers for more efficient network
transmission, but make sure that it rounds towards a given point
rather than blindly truncating.  This prevents it from truncating
into a wall.
======================
*/
void SnapVectorTowards(vec3_t v, vec3_t to)
{
	for (int i = 0; i < 3; i++)
	{
		if (to[i] <= v[i])
		{
			v[i] = floorf(v[i]);
		}
		else
		{
			v[i] = ceilf(v[i]);
		}
	}
}