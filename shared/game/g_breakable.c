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
#include "cgame/cg_media.h"
#include "game/g_navigator.h"

//client side shortcut hacks from cg_local.h
extern void CG_MiscModelExplosion(vec3_t mins, vec3_t maxs, int size, material_t chunk_type);
extern void CG_Chunks(int owner, vec3_t origin, const vec3_t mins, const vec3_t maxs,
	float speed, int num_chunks, material_t chunk_type, int custom_chunk, float base_scale,
	int custom_sound = 0);
extern void G_SetEnemy(gentity_t* self, gentity_t* enemy);

extern gentity_t* G_CreateObject(gentity_t* owner, vec3_t origin, vec3_t angles, int modelIndex, int frame,
	trType_t tr_type, int effect_id);

extern qboolean player_locked;
extern void G_SoundAtSpot(vec3_t org, int sound_index, qboolean broadcast);
extern void G_SpawnModel2Scale(gentity_t* ent);

//---------------------------------------------------
static void CacheChunkEffects(const material_t material)
{
	switch (material)
	{
	case MAT_GLASS:
		G_EffectIndex("chunks/glassbreak");
		break;
	case MAT_GLASS_METAL:
		G_EffectIndex("chunks/glassbreak");
		G_EffectIndex("chunks/metalexplode");
		break;
	case MAT_ELECTRICAL:
	case MAT_ELEC_METAL:
		G_EffectIndex("chunks/sparkexplode");
		break;
	case MAT_METAL:
	case MAT_METAL2:
	case MAT_METAL3:
	case MAT_CRATE1:
	case MAT_CRATE2:
		G_EffectIndex("chunks/metalexplode");
		break;
	case MAT_GRATE1:
		G_EffectIndex("chunks/grateexplode");
		break;
	case MAT_DRK_STONE:
	case MAT_LT_STONE:
	case MAT_GREY_STONE:
	case MAT_WHITE_METAL: // what is this crap really supposed to be??
	case MAT_SNOWY_ROCK:
		G_EffectIndex("chunks/rockbreaklg");
		G_EffectIndex("chunks/rockbreakmed");
		break;
	case MAT_ROPE:
		G_EffectIndex("chunks/ropebreak");
		//		G_SoundIndex(); // FIXME: give it a sound
		break;
	default:
		break;
	}
}

//--------------------------------------
void funcBBrushDieGo(gentity_t* ent)
{
	vec3_t org = {}, dir = {}, up = {};
	gentity_t* attacker = ent->enemy;
	int size = 0;
	const material_t chunk_type = ent->material;

	// if a missile is stuck to us, blow it up so we don't look dumb
	// FIXME: flag me so I should know to do this check!
	for (auto& g_entitie : g_entities)
	{
		if (g_entitie.s.groundEntityNum == ent->s.number && g_entitie.s.eFlags & EF_MISSILE_STICK)
		{
			G_Damage(&g_entitie, ent, ent, nullptr, nullptr, 99999, 0, MOD_CRUSH); //?? MOD?
		}
	}

	//NOTE: MUST do this BEFORE clearing contents, or you may not open the area portal!!!
	gi.AdjustAreaPortalState(ent, qtrue);

	//So chunks don't get stuck inside me
	ent->s.solid = 0;
	ent->contents = 0;
	ent->clipmask = 0;
	gi.linkentity(ent);

	VectorSet(up, 0, 0, 1);

	if (ent->target && attacker != nullptr)
	{
		G_UseTargets(ent, attacker);
	}

	VectorSubtract(ent->absmax, ent->absmin, org); // size

	int num_chunks = Q_flrand(0.0f, 1.0f) * 6 + 18;

	// This formula really has no logical basis other than the fact that it seemed to be the closest to yielding the results that I wanted.
	// Volume is length * width * height...then break that volume down based on how many chunks we have
	float scale = sqrt(sqrt(org[0] * org[1] * org[2])) * 1.75f;

	if (scale > 48)
	{
		size = 2;
	}
	else if (scale > 24)
	{
		size = 1;
	}

	scale = scale / num_chunks;

	if (ent->radius > 0.0f)
	{
		// designer wants to scale number of chunks, helpful because the above scale code is far from perfect
		//	I do this after the scale calculation because it seems that the chunk size generally seems to be very close, it's just the number of chunks is a bit weak
		num_chunks *= ent->radius;
	}

	VectorMA(ent->absmin, 0.5, org, org);
	VectorAdd(ent->absmin, ent->absmax, org);
	VectorScale(org, 0.5f, org);

	if (attacker != nullptr && attacker->client)
	{
		VectorSubtract(org, attacker->currentOrigin, dir);
		VectorNormalize(dir);
	}
	else
	{
		VectorCopy(up, dir);
	}

	if (!(ent->spawnflags & 2048)) // NO_EXPLOSION
	{
		// we are allowed to explode
		CG_MiscModelExplosion(ent->absmin, ent->absmax, size, chunk_type);
	}
	if (ent->fxID)
	{
		// the map's own effect for it breaking ("playfx", MP maps)
		G_PlayEffect(ent->fxID, org, up);
	}
	if (ent->classname && !Q_stricmp(ent->classname, "func_rotating") && player && player->client)
	{
		// a breakable turning in space (the asteroids of mp/siege_destroyer2) goes with a big bang, heard far off: its
		// effect's own sound carries no farther than any other, and they are thousands of units away. It is played on
		// the way to it, nearer the player the farther it is (fainter, but from where it is), out to about 25000.
		vec3_t to_it = {}, spot = {};
		VectorSubtract(org, player->currentOrigin, to_it);
		const float dist = VectorNormalize(to_it);
		if (dist < 25000.0f)
		{
			VectorMA(player->currentOrigin, Q_min(dist, 200.0f + dist * 0.04f), to_it, spot);
			G_SoundAtSpot(spot, G_SoundIndex(va("sound/weapons/explosions/explosion_huge%d.mp3", Q_irand(1, 4))),
				qfalse);
		}
	}

	if (ent->splashDamage > 0 && ent->splashRadius > 0)
	{
		//explode
		AddSightEvent(attacker, org, 256, AEL_DISCOVERED, 100);
		AddSoundEvent(attacker, org, 128, AEL_DISCOVERED, qfalse, qtrue); //FIXME: am I on ground or not?
		G_RadiusDamage(org, ent, ent->splashDamage, ent->splashRadius, ent, MOD_UNKNOWN);

		gentity_t* te = G_TempEntity(org, EV_GENERAL_SOUND);
		te->s.eventParm = G_SoundIndex("sound/weapons/explosions/cargoexplode.wav");
	}
	else
	{
		//just break
		AddSightEvent(attacker, org, 128, AEL_DISCOVERED);
		AddSoundEvent(attacker, org, 64, AEL_SUSPICIOUS, qfalse, qtrue); //FIXME: am I on ground or not?
	}

	//FIXME: base numChunks off size?
	CG_Chunks(ent->s.number, org, ent->absmin, ent->absmax, 300, num_chunks, chunk_type, 0, scale, ent->noise_index);

	ent->e_ThinkFunc = thinkF_G_FreeEntity;
	ent->nextthink = level.time + 50;
}

void funcBBrushDie(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod, int dflags,
	int hit_loc)
{
	self->takedamage = qfalse; //stop chain reaction runaway loops

	G_SetEnemy(self, attacker);

	if (self->delay)
	{
		self->e_ThinkFunc = thinkF_funcBBrushDieGo;
		self->nextthink = level.time + floor(self->delay * 1000.0f);
		return;
	}

	funcBBrushDieGo(self);
}

void funcBBrushUse(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	G_ActivateBehavior(self, BSET_USE);
	if (self->spawnflags & 64)
	{
		//Using it doesn't break it, makes it use it's targets
		if (self->target && self->target[0])
		{
			G_UseTargets(self, activator);
		}
	}
	else
	{
		funcBBrushDie(self, other, activator, self->health, MOD_UNKNOWN);
	}
}

void funcBBrushPain(gentity_t* self, gentity_t* inflictor, const gentity_t* attacker, const vec3_t point, int damage,
	int mod,
	int hit_loc)
{
	if (self->painDebounceTime > level.time)
	{
		return;
	}

	if (self->paintarget)
	{
		G_UseTargets2(self, self->activator, self->paintarget);
	}

	G_ActivateBehavior(self, BSET_PAIN);

	if (self->material == MAT_DRK_STONE
		|| self->material == MAT_LT_STONE
		|| self->material == MAT_GREY_STONE
		|| self->material == MAT_SNOWY_ROCK)
	{
		vec3_t org = {}, dir = {};
		VectorSubtract(self->absmax, self->absmin, org); // size
		// This formula really has no logical basis other than the fact that it seemed to be the closest to yielding the results that I wanted.
		// Volume is length * width * height...then break that volume down based on how many chunks we have
		const float scale = VectorLength(org) / 100.0f;
		VectorMA(self->absmin, 0.5, org, org);
		VectorAdd(self->absmin, self->absmax, org);
		VectorScale(org, 0.5f, org);
		if (attacker != nullptr && attacker->client)
		{
			VectorSubtract(attacker->currentOrigin, org, dir);
			VectorNormalize(dir);
		}
		else
		{
			VectorSet(dir, 0, 0, 1);
		}
		CG_Chunks(self->s.number, org, self->absmin, self->absmax, 300, Q_irand(1, 3), self->material, 0, scale);
	}

	if (self->wait == -1)
	{
		self->e_PainFunc = painF_NULL;
		return;
	}

	self->painDebounceTime = level.time + self->wait;
}

static void InitBBrush(gentity_t* ent)
{
	float light = 0.0f;
	vec3_t color = {};

	VectorCopy(ent->s.origin, ent->pos1);

	gi.SetBrushModel(ent, ent->model);

	ent->e_DieFunc = dieF_funcBBrushDie;

	ent->svFlags |= SVF_BBRUSH;

	// if the "model2" key is set, use a seperate model
	// for drawing, but clip against the brushes
	if (ent->model2)
	{
		ent->s.modelindex2 = G_ModelIndex(ent->model2);
		G_SpawnModel2Scale(ent);
	}

	// if the "color" or "light" keys are set, setup constantLight
	const qboolean light_set = G_SpawnFloat("light", "100", &light);
	const qboolean color_set = G_SpawnVector("color", "1 1 1", color);
	if (light_set || color_set)
	{
		int r = color[0] * 255;
		if (r > 255)
		{
			r = 255;
		}
		int g = color[1] * 255;
		if (g > 255)
		{
			g = 255;
		}
		int b = color[2] * 255;
		if (b > 255)
		{
			b = 255;
		}
		int i = light / 4;
		if (i > 255)
		{
			i = 255;
		}
		ent->s.constantLight = r | g << 8 | b << 16 | i << 24;
	}

	if (ent->spawnflags & 128)
	{
		//Can be used by the player's BUTTON_USE
		ent->svFlags |= SVF_PLAYER_USABLE;
	}

	ent->s.eType = ET_MOVER;
	gi.linkentity(ent);

	ent->s.pos.trType = TR_STATIONARY;
	VectorCopy(ent->pos1, ent->s.pos.trBase);
}

void funcBBrushTouch(gentity_t* ent, gentity_t* other, trace_t* trace)
{}

/*QUAKED func_breakable (0 .8 .5) ? INVINCIBLE IMPACT CRUSHER THIN SABERONLY HEAVY_WEAP USE_NOT_BREAK PLAYER_USE NO_EXPLOSION
INVINCIBLE - can only be broken by being used
IMPACT - does damage on impact
CRUSHER - won't reverse movement when hit an obstacle
THIN - can be broken by impact damage, like glass
SABERONLY - only takes damage from sabers
HEAVY_WEAP - only takes damage by a heavy weapon, like an emplaced gun or AT-ST gun.
USE_NOT_BREAK - Using it doesn't make it break, still can be destroyed by damage
PLAYER_USE - Player can use it with the use button
NO_EXPLOSION - Does not play an explosion effect, though will still create chunks if specified

When destroyed, fires it's trigger and chunks and plays sound "noise" or sound for type if no noise specified

"targetname" entities with matching target will fire it
"paintarget" target to fire when hit (but not destroyed)
"wait"		how long minimum to wait between firing paintarget each time hit
"delay"		When killed or used, how long (in seconds) to wait before blowing up (none by default)
"model2"	.md3 model to also draw
"modelAngles" md3 model's angles <pitch yaw roll> (in addition to any rotation on the part of the brush entity itself)
"target"	all entities with a matching targetname will be used when this is destoryed
"health"	default is 10
"radius"  Chunk code tries to pick a good volume of chunks, but you can alter this to scale the number of spawned chunks. (default 1)  (.5) is half as many chunks, (2) is twice as many chunks
"NPC_targetname" - Only the NPC with this name can damage this
"forcevisible" - When you turn on force sight (any level), you can see these draw through the entire level...
"redCrosshair" - crosshair turns red when you look at this

Damage: default is none
"splashDamage" - damage to do
"splashRadius" - radius for above damage

"team" - This cannot take damage from members of this team:
	"player"
	"neutral"
	"enemy"

Don't know if these work:
"color"		constantLight color
"light"		constantLight radius

"material" - default is "0 - MAT_METAL" - choose from this list:
0 = MAT_METAL		(basic blue-grey scorched-DEFAULT)
1 = MAT_GLASS
2 = MAT_ELECTRICAL	(sparks only)
3 = MAT_ELEC_METAL	(METAL2 chunks and sparks)
4 =	MAT_DRK_STONE	(brown stone chunks)
5 =	MAT_LT_STONE	(tan stone chunks)
6 =	MAT_GLASS_METAL (glass and METAL2 chunks)
7 = MAT_METAL2		(electronic type of metal)
8 = MAT_NONE		(no chunks)
9 = MAT_GREY_STONE	(grey colored stone)
10 = MAT_METAL3		(METAL and METAL2 chunk combo)
11 = MAT_CRATE1		(yellow multi-colored crate chunks)
12 = MAT_GRATE1		(grate chunks--looks horrible right now)
13 = MAT_ROPE		(for yavin_trial, no chunks, just wispy bits )
14 = MAT_CRATE2		(red multi-colored crate chunks)
15 = MAT_WHITE_METAL (white angular chunks for Stu, NS_hideout )
16 = MAT_SNOWY_ROCK	 (mix of gray and brown rocks)

*/
void SP_func_breakable(gentity_t* self)
{
	if (!(self->spawnflags & 1))
	{
		if (!self->health)
		{
			self->health = 10;
		}
	}

	if (self->spawnflags & 16) // saber only
	{
		self->flags |= FL_DMG_BY_SABER_ONLY;
	}
	else if (self->spawnflags & 32) // heavy weap
	{
		self->flags |= FL_DMG_BY_HEAVY_WEAP_ONLY;
	}

	if (self->health)
	{
		self->takedamage = qtrue;
	}

	G_SoundIndex("sound/weapons/explosions/cargoexplode.wav"); //precaching
	G_SpawnFloat("radius", "1", &self->radius); // used to scale chunk code if desired by a designer

	// MP maps: "numchunks" scales the number of chunks as "radius" does, "playfx" is an effect played when it breaks
	float num_chunks = 1.0f;
	if (G_SpawnFloat("numchunks", "1", &num_chunks) && num_chunks > 0.0f)
	{
		self->radius *= num_chunks;
	}
	char* death_fx = nullptr;
	G_SpawnString("playfx", "", &death_fx);
	self->fxID = death_fx && death_fx[0] ? G_EffectIndex(death_fx) : 0;
	G_SpawnInt("material", "0", reinterpret_cast<int*>(&self->material));
	CacheChunkEffects(self->material);

	self->e_UseFunc = useF_funcBBrushUse;

	//if ( self->paintarget )
	{
		self->e_PainFunc = painF_funcBBrushPain;
	}

	self->e_TouchFunc = touchF_funcBBrushTouch;

	if (self->team && self->team[0])
	{
		self->noDamageTeam = static_cast<team_t>(GetIDForString(TeamTable, self->team));
		if (self->noDamageTeam == TEAM_FREE)
		{
			G_Error("team name %s not recognized\n", self->team);
		}
	}
	self->team = nullptr;
	if (!self->model)
	{
		G_Error("func_breakable with NULL model\n");
	}
	InitBBrush(self);

	char* s = nullptr;
	if (G_SpawnString("noise", "*NOSOUND*", &s))
	{
		char buffer[MAX_QPATH] = {};
		Q_strncpyz(buffer, s, sizeof buffer);
		COM_DefaultExtension(buffer, sizeof buffer, ".wav");
		self->noise_index = G_SoundIndex(buffer);
	}

	int forceVisible = 0;
	G_SpawnInt("forcevisible", "0", &forceVisible);
	if (forceVisible)
	{
		//can see these through walls with force sight, so must be broadcast
		if (VectorCompare(self->s.origin, vec3_origin))
		{
			//no origin brush
			self->svFlags |= SVF_BROADCAST;
		}
		self->s.eFlags |= EF_FORCE_VISIBLE;
	}

	int redCrosshair = 0;
	G_SpawnInt("redCrosshair", "0", &redCrosshair);
	if (redCrosshair)
	{
		//can see these through walls with force sight, so must be broadcast
		self->flags |= FL_RED_CROSSHAIR;
	}
}

void misc_model_breakable_pain(gentity_t* self, gentity_t* inflictor, gentity_t* other, const vec3_t point, int damage,
	int mod, int hit_loc)
{
#else
#define MDL_OTHER			0
#define MDL_ARMOR_HEALTH	1
#define MDL_AMMO			2

extern void G_MiscModelExplosion(vec3_t mins, vec3_t maxs, int size, material_t chunkType);
extern void G_SoundOnEnt(gentity_t* ent, soundChannel_t channel, const char* sound_path);
extern void G_Chunks(int owner, vec3_t origin, const vec3_t normal, const vec3_t mins, const vec3_t maxs,
	float speed, int numChunks, material_t chunkType, int customChunk, float baseScale);

//pain function for model_breakables
void misc_model_breakable_pain(gentity_t* self, gentity_t* attacker, int damage)
{
#endif
	if (self->health > 0)
	{
		// still alive, react to the pain
		if (self->paintarget)
		{
			G_UseTargets2(self, self->activator, self->paintarget);
		}

		// Don't do script if dead
		G_ActivateBehavior(self, BSET_PAIN);
	}
}

#ifdef SP_GAME
void misc_model_breakable_die(gentity_t* self, const gentity_t* inflictor, gentity_t* attacker, int damage,
	int meansOfDeath, int dflags, int hit_loc)
{
	// ---------------------------------------------------------
	// Safety: self must be valid before any dereference
	// ---------------------------------------------------------
	if (self == nullptr)
	{
		Com_Printf("misc_model_breakable_die: NULL self\n");
		return;
	}

	float size = 0.0f;
	vec3_t dir = {};
	vec3_t up = {};
	vec3_t dis = {};

	// Already killed? Die func removed → avoid recursion
	if (self->e_DieFunc == dieF_NULL)
	{
#else
void misc_model_breakable_die(gentity_t* self, const gentity_t* inflictor, gentity_t* attacker, int damage,
	int meansOfDeath)
{
	float size = 0;
	vec3_t dir = { 0 }, up = { 0 }, dis = { 0 };

	if (self->die == NULL) //i was probably already killed since my die func was removed
	{
#endif
#ifndef FINAL_BUILD
#ifdef SP_GAME
		gi.Printf(S_COLOR_YELLOW "Recursive misc_model_breakable_die. Use targets probably pointing back at self.\n");
#else
		G_Printf(S_COLOR_YELLOW"Recursive misc_model_breakable_die.  Use targets probably pointing back at self.\n");
#endif
#endif
		return; // cyclic target chain
	}

#ifdef SP_GAME
	// Stop animation
	self->s.frame = 0;
	self->startFrame = 0;
	self->endFrame = 0;
#else
	//Stop any scripts that are currently running (FLUSH)... ?
	//Turn off animation
	self->s.frame = self->startFrame = self->endFrame = 0;
#endif
	self->SHR_svFlags &= ~SVF_ANIMATING;

	// Mark as dead
	self->health = 0;

	// ---------------------------------------------------------
	// Chunk generation
	// ---------------------------------------------------------
	AngleVectors(self->s.apos.trBase, dir, NULL, NULL);
	VectorNormalize(dir);

#ifdef SP_GAME
	int numChunks = static_cast<int>(Q_flrand(0.0f, 1.0f) * 6.0f) + 20;
#else
	int numChunks = Q_flrand(0.0f, 1.0f) * 6 + 20;
#endif

	VectorSubtract(self->SHR_absmax, self->SHR_absmin, dis);

#ifdef SP_GAME
	// Volume-based scale approximation
	float scale = sqrtf(sqrtf(dis[0] * dis[1] * dis[2])) * 1.75f;

	if (scale > 48.0f)
	{
		size = 2.0f;
	}
	else if (scale > 24.0f)
	{
		size = 1.0f;
	}

	scale = scale / static_cast<float>(numChunks);

	if (self->radius > 0.0f)
	{
		// Designer scaling of chunk count
		numChunks = static_cast<int>(static_cast<float>(numChunks) * self->radius);
#else
	// This formula really has no logical basis other than the fact that it seemed to be the closest to yielding the results that I wanted.
	// Volume is length * width * height...then break that volume down based on how many chunks we have
	float scale = sqrt(sqrt(dis[0] * dis[1] * dis[2])) * 1.75f;

	if (scale > 48)
	{
		size = 2;
	}
	else if (scale > 24)
	{
		size = 1;
	}

	scale = scale / numChunks;

	if (self->radius > 0.0f)
	{
		// designer wants to scale number of chunks, helpful because the above scale code is far from perfect
		//	I do this after the scale calculation because it seems that the chunk size generally seems to be very close, it's just the number of chunks is a bit weak
		numChunks *= self->radius;
#endif
	}

	VectorAdd(self->SHR_absmax, self->SHR_absmin, dis);
	VectorScale(dis, 0.5f, dis);

#ifdef SP_GAME
	CG_Chunks(self->s.number, dis, self->absmin, self->absmax, 300, numChunks,
		self->material, self->s.modelindex3, scale);

	self->e_PainFunc = painF_NULL;
	self->e_DieFunc = dieF_NULL;
	self->takedamage = qfalse;

	// ---------------------------------------------------------
	// Make non-solid if spawnflags do not force solidity
	// ---------------------------------------------------------
	if ((self->spawnflags & 4) == 0)
	{
#else
	G_Chunks(self->s.number, dis, dir, self->r.absmin, self->r.absmax, 300, numChunks, self->material, 0, scale);

	self->pain = NULL;
	self->die = NULL;

	self->takedamage = qfalse;

	if (!(self->spawnflags & 4))
	{
#endif
		//We don't want to stay solid
		self->s.solid = 0;
		self->SHR_contents = 0;
		self->clipmask = 0;

#ifdef SP_GAME
		NAV::WayEdgesNowClear(self);
#endif
		SHR_LinkEntity(self);
	}

#ifdef SP_GAME
	VectorSet(up, 0.0f, 0.0f, 1.0f);

	// Use targets
	if (self->target != nullptr)
	{
		G_UseTargets(self, attacker);
	}

	// ---------------------------------------------------------
	// Explosion direction
	// ---------------------------------------------------------
	if (inflictor != nullptr && inflictor->client != nullptr)
	{
#else
	VectorSet(up, 0, 0, 1);

	if (self->target)
	{
		G_UseTargets(self, attacker);
	}

	if (inflictor->client)
	{
#endif
		VectorSubtract(self->SHR_currentOrigin, inflictor->SHR_currentOrigin, dir);
		VectorNormalize(dir);
	}
	else
	{
		VectorCopy(up, dir);
	}

#ifdef SP_GAME
	// ---------------------------------------------------------
	// Explosion / break logic
	// ---------------------------------------------------------
	if ((self->spawnflags & 2048) == 0) // NO_EXPLOSION
	{
#else
	if (!(self->spawnflags & 2048)) // NO_EXPLOSION
	{
#endif
		// Ok, we are allowed to explode, so do it now!
		if (self->splashDamage > 0 && self->splashRadius > 0)
		{
			// Explosive break
			vec3_t org = { 0 };
			AddSightEvent(attacker, self->SHR_currentOrigin, 256, AEL_DISCOVERED, 100);
			AddSoundEvent(attacker, self->SHR_currentOrigin, 128, AEL_DISCOVERED, qfalse, qtrue);
			//FIXME: am I on ground or not?
			// up the origin a little for the damage check, because several models have their origin on the ground, so they don't alwasy do damage, not the optimal solution...
			VectorCopy(self->SHR_currentOrigin, org);
#ifdef SP_GAME
			if (self->mins[2] > -4.0f)
			{
#else
			if (self->r.mins[2] > -4)
			{
#endif
				//origin is going to be below it or very very low in the model
				//center the origin
				org[2] = self->SHR_currentOrigin[2] + self->SHR_mins[2]
					+ (self->SHR_maxs[2] - self->SHR_mins[2]) / 2.0f;
			}

#ifdef SP_GAME
			G_RadiusDamage(org, self, self->splashDamage, self->splashRadius, self, MOD_UNKNOWN);

			if (self->model != nullptr &&
				(Q_stricmp("models/map_objects/ships/tie_fighter.md3", self->model) == 0 ||
					Q_stricmp("models/map_objects/ships/tie_bomber.md3", self->model) == 0))
			{
				// Tie fighter special explosion
				G_PlayEffect("explosions/fighter_explosion2", self->currentOrigin);
				G_Sound(self, G_SoundIndex("sound/weapons/tie_fighter/TIEexplode.wav"));
				self->s.loopSound = 0;
			}
			else
			{
				CG_MiscModelExplosion(self->absmin, self->absmax, size, self->material);
				G_Sound(self, G_SoundIndex("sound/weapons/explosions/cargoexplode.wav"));
				self->s.loopSound = 0;
			}
		}
		else
		{
			// Non-explosive break
			AddSightEvent(attacker, self->currentOrigin, 128, AEL_DISCOVERED);
#else
			g_radius_damage(org, self, self->splashDamage, self->splashRadius, self, self, MOD_UNKNOWN);

			if (self->model && (Q_stricmp("models/map_objects/ships/tie_fighter.md3", self->model) == 0 ||
				Q_stricmp("models/map_objects/ships/tie_bomber.md3", self->model) == 0))
			{
				//TEMP HACK for Tie Fighters- they're HUGE
				G_PlayEffect(G_EffectIndex("explosions/fighter_explosion2"), self->r.currentOrigin,
					self->r.currentAngles);
				G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/weapons/tie_fighter/TIEexplode.wav"));
				self->s.loopSound = 0;
			}
			else
			{
				G_MiscModelExplosion(self->r.absmin, self->r.absmax, size, self->material);
				G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/weapons/explosions/cargoexplode.wav"));
				self->s.loopSound = 0;
			}
		}
		else
		{
			//just break
			AddSightEvent(attacker, self->r.currentOrigin, 128, AEL_DISCOVERED, 0);
#endif
			AddSoundEvent(attacker, self->SHR_currentOrigin, 64, AEL_SUSPICIOUS, qfalse, qtrue);

#ifdef SP_GAME
			CG_MiscModelExplosion(self->absmin, self->absmax, size, self->material);
			G_Sound(self, G_SoundIndex("sound/weapons/explosions/cargoexplode.wav"));
		}
	}

	// ---------------------------------------------------------
	// Disable further thinking
	// ---------------------------------------------------------
	self->e_ThinkFunc = thinkF_NULL;
	self->nextthink = -1;

	// ---------------------------------------------------------
	// Swap to broken model or free entity
	// ---------------------------------------------------------
	if (self->s.modelindex2 != -1 && (self->spawnflags & 8) == 0)
	{
		self->svFlags |= SVF_BROKEN;
		self->s.modelindex = self->s.modelindex2;
#else
			//FIXME: am I on ground or not?
			// This is the default explosion
			G_MiscModelExplosion(self->r.absmin, self->r.absmax, size, self->material);
			G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/weapons/explosions/cargoexplode.wav"));
		}
	}

	self->think = NULL;
	self->nextthink = -1;

	if (self->s.model_index2 != -1 && !(self->spawnflags & 8))
	{
		//FIXME: modelIndex doesn't get set to -1 if the damage model doesn't exist
		self->r.svFlags |= SVF_BROKEN;
		self->s.modelIndex = self->s.model_index2;
#endif
		G_ActivateBehavior(self, BSET_DEATH);
	}
	else
	{
		G_FreeEntity(self);
	}
}

#ifndef SP_GAME
static void misc_model_breakable_touch(gentity_t* self, gentity_t* other, trace_t* trace)
{
	//touch function for model breakable.  doesn't actually do anything, but we need one to prevent crashs like the one on taspir2
}
#endif

static void misc_model_throw_at_target4(gentity_t* self, const gentity_t* activator)
{
	vec3_t push_dir = { 0 }, kvel = { 0 };
	float knockback = 200;
	float mass = self->mass;
	const gentity_t* target = G_Find(NULL, FOFS(targetname), self->target4);
	if (!target)
	{
		//nothing to throw ourselves at...
		return;
	}
	VectorSubtract(target->SHR_currentOrigin, self->SHR_currentOrigin, push_dir);
	knockback -= VectorNormalize(push_dir);
	if (knockback < 100)
	{
		knockback = 100;
	}
	VectorCopy(self->SHR_currentOrigin, self->s.pos.trBase);
	self->s.pos.trTime = level.time; // move a bit on the very first frame
	if (self->s.pos.trType != TR_INTERPOLATE)
	{
		//don't do this to rolling missiles
		self->s.pos.trType = TR_GRAVITY;
	}

	if (mass < 50)
	{
		//???
		mass = 50;
	}

	if (SHR_CVAR(g_gravity).value > 0)
	{
		VectorScale(push_dir, SHR_CVAR(g_knockback).value * knockback / mass * 0.8, kvel);
		kvel[2] = push_dir[2] * SHR_CVAR(g_knockback).value * knockback / mass * 1.5;
	}
	else
	{
		VectorScale(push_dir, SHR_CVAR(g_knockback).value * knockback / mass, kvel);
	}

	VectorAdd(self->s.pos.trDelta, kvel, self->s.pos.trDelta);
	if (SHR_CVAR(g_gravity).value > 0)
	{
		if (self->s.pos.trDelta[2] < knockback)
		{
			self->s.pos.trDelta[2] = knockback;
		}
	}
	//no trDuration?
#ifdef SP_GAME
	if (self->e_ThinkFunc != thinkF_G_RunObject)
	{
#else
	if (self->think != G_RunObject)
	{
#endif
		//objects spin themselves?
		//spin it
		//FIXME: messing with roll ruins the rotational center???
		self->s.apos.trTime = level.time;
		self->s.apos.trType = TR_LINEAR;
		VectorClear(self->s.apos.trDelta);
		self->s.apos.trDelta[1] = Q_irand(-800, 800);
	}

#ifdef SP_GAME
	self->forcePushTime = level.time + 600; // let the push effect last for 600 ms
	if (activator)
	{
		self->forcePuller = activator->s.number; //remember this regardless
	}
	else
	{
		self->forcePuller = 0;
	}
#endif
}

void misc_model_use(gentity_t* self, const gentity_t* other, gentity_t* activator)
{
	if (self->target4)
	{
		//throw me at my target!
		misc_model_throw_at_target4(self, activator);
		return;
	}

#ifdef SP_GAME
	if (self->health <= 0 && self->max_health > 0)
	{
#else
	if (self->health <= 0 && self->maxHealth > 0)
	{
#endif
		//used while broken fired target3
		G_UseTargets2(self, activator, self->target3);
		return;
	}

	// Become solid again.
	if (!self->count)
	{
		self->count = 1;
		self->activator = activator;
		self->SHR_svFlags &= ~SVF_NOCLIENT;
		self->s.eFlags &= ~EF_NODRAW;
	}

	G_ActivateBehavior(self, BSET_USE);
	//Don't explode if they've requested it to not
	if (self->spawnflags & 64)
	{
		//Usemodels toggling
		if (self->spawnflags & 32)
		{
#ifdef SP_GAME
			if (self->s.modelindex == self->sound1to2)
			{
				self->s.modelindex = self->sound2to1;
			}
			else
			{
				self->s.modelindex = self->sound1to2;
			}
		}

		return;
	}

	self->e_DieFunc = dieF_misc_model_breakable_die;
#else
			if (self->s.modelIndex == self->sound1to2)
			{
				self->s.modelIndex = self->sound2to1;
			}
			else
			{
				self->s.modelIndex = self->sound1to2;
			}
		}

		return;
	}

	self->die = misc_model_breakable_die;
#endif
	misc_model_breakable_die(self, other, activator, self->health, MOD_UNKNOWN);
}

#ifdef SP_GAME
constexpr auto MDL_OTHER = 0;
constexpr auto MDL_ARMOR_HEALTH = 1;
constexpr auto MDL_AMMO = 2;
#else
static void health_shutdown(gentity_t* self)
{
	if (!(self->s.eFlags & EF_ANIM_ONCE))
	{
		self->s.eFlags &= ~EF_ANIM_ALLFAST;
		self->s.eFlags |= EF_ANIM_ONCE;

		// Switch to and animate its used up model.
		if (!Q_stricmp(self->model, "models/mapobjects/stasis/plugin2.md3"))
		{
			self->s.modelIndex = self->s.model_index2;
		}
		else if (!Q_stricmp(self->model, "models/mapobjects/borg/plugin2.md3"))
		{
			self->s.modelIndex = self->s.model_index2;
		}
		else if (!Q_stricmp(self->model, "models/mapobjects/stasis/plugin2_floor.md3"))
		{
			self->s.modelIndex = self->s.model_index2;
		}
		else if (!Q_stricmp(self->model, "models/mapobjects/forge/panels.md3"))
		{
			self->s.modelIndex = self->s.model_index2;
		}

		trap->LinkEntity((sharedEntity_t*)self);
	}
}

//add amount number of health to given player
qboolean ITM_AddHealth(gentity_t* ent, const int amount)
{
	if (ent->health == ent->client->ps.stats[STAT_MAX_HEALTH])
	{
		//maxed out health as is
		return qfalse;
	}

	ent->health += amount;
	if (ent->health > ent->client->ps.stats[STAT_MAX_HEALTH])
		ent->health = ent->client->ps.stats[STAT_MAX_HEALTH];

	ent->client->ps.stats[STAT_HEALTH] = ent->health;
	return qtrue;
}

qboolean ITM_AddArmor(const gentity_t* ent, const int amount)
{
	if (ent->client->ps.stats[STAT_ARMOR] == ent->client->ps.stats[STAT_MAX_HEALTH])
	{
		//maxed out health as is
		return qfalse;
	}

	ent->client->ps.stats[STAT_ARMOR] += amount;
	if (ent->client->ps.stats[STAT_ARMOR] > ent->client->ps.stats[STAT_MAX_HEALTH])
		ent->client->ps.stats[STAT_ARMOR] = ent->client->ps.stats[STAT_MAX_HEALTH];

	return qtrue;
}

void health_use(gentity_t* self, gentity_t* other, gentity_t* activator);

void health_think(gentity_t* ent)
{
	// He's dead, Jim. Don't give him health
	if (ent->enemy->health < 1)
	{
		ent->count = 0;
		ent->think = NULL;
	}

	// Still has power to give
	if (ent->count > 0)
	{
		// For every 3 points of health, you get 1 point of armor
		// BUT!!! after health is filled up, you get the full energy going to armor

		int dif = ent->enemy->client->ps.stats[STAT_MAX_HEALTH] - ent->enemy->health;

		if (dif > 3)
		{
			dif = 3;
		}
		else if (dif < 0)
		{
			dif = 0;
		}

		if (dif > ent->count) // Can't give more than count
		{
			dif = ent->count;
		}

		if (ITM_AddHealth(ent->enemy, dif) && dif > 0)
		{
			ITM_AddArmor(ent->enemy, 1); // 1 armor for every 3 health

			ent->count -= dif;
			ent->nextthink = level.time + 10;
		}
		else // User has taken all health he can hold, see about giving it all to armor
		{
			dif = ent->enemy->client->ps.stats[STAT_MAX_HEALTH] -
				ent->enemy->client->ps.stats[STAT_ARMOR];

			if (dif > 3)
			{
				dif = 3;
			}
			else if (dif < 0)
			{
				dif = 0;
			}

			if (ent->count < dif) // Can't give more than count
			{
				dif = ent->count;
			}

			if (!ITM_AddArmor(ent->enemy, dif) || dif <= 0)
			{
				ent->use = health_use;
				ent->think = NULL;
			}
			else
			{
				ent->count -= dif;
				ent->nextthink = level.time + 10;
			}
		}
	}

	if (ent->count < 1)
	{
		health_shutdown(ent);
	}
}

void health_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	//FIXME: Heal entire team?  Or only those that are undying...?

	G_ActivateBehavior(self, BSET_USE);

	if (self->think != NULL)
	{
		self->think = NULL;
	}
	else
	{
		int dif = 0;
		if (other->client)
		{
			// He's dead, Jim. Don't give him health
			if (other->client->ps.stats[STAT_HEALTH] < 1)
			{
				dif = 1;
				self->count = 0;
			}
			else
			{
				// Health
				dif = other->client->ps.stats[STAT_MAX_HEALTH] - other->client->ps.stats[STAT_HEALTH];
				// Armor
				int dif2 = other->client->ps.stats[STAT_MAX_HEALTH] - other->client->ps.stats[STAT_ARMOR];
				int hold = dif2 - dif;
				if (hold > 0) // Need more armor than health
				{
					// Calculate total amount of station energy needed.
					hold = dif / 3; //	For every 3 points of health, you get 1 point of armor
					dif2 -= hold;
					dif2 += dif;

					dif = dif2;
				}
			}
		}
		else
		{
			// Being triggered to be used up
			dif = 1;
			self->count = 0;
		}

		// Does player already have full health and full armor?
		if (dif > 0)
		{
			if (dif >= self->count || self->count < 1) // use it all up?
			{
				health_shutdown(self);
			}
			// Use target when used
			if (self->spawnflags & 8)
			{
				G_UseTargets(self, activator);
			}

			self->use = NULL;
			self->enemy = other;
			self->think = health_think;
			self->nextthink = level.time + 50;
		}
		else
		{
			//G_Sound(self, G_SoundIndex("sound/weapons/noammo.wav") );
		}
	}
}

static void ammo_shutdown(gentity_t* self)
{
	if (!(self->s.eFlags & EF_ANIM_ONCE))
	{
		self->s.eFlags &= ~EF_ANIM_ALLFAST;
		self->s.eFlags |= EF_ANIM_ONCE;

		trap->LinkEntity((sharedEntity_t*)self);
	}
}

qboolean Add_Ammo2(const gentity_t* ent, const int ammotype, const int amount)
{
	if (ent->client->ps.ammo[ammotype] == ammoData[ammotype].max)
	{
		//ammo maxed
		return qfalse;
	}

	ent->client->ps.ammo[ammotype] += amount;

	if (ent->client->ps.ammo[ammotype] > ammoData[ammotype].max)
		ent->client->ps.ammo[ammotype] = ammoData[ammotype].max;

	return qtrue;
}

void ammo_use(gentity_t* self, gentity_t* other, gentity_t* activator);

void ammo_think(gentity_t* ent)
{
	// Still has ammo to give
	if (ent->count > 0 && ent->enemy)
	{
		int dif = ammoData[AMMO_BLASTER].max - ent->enemy->client->ps.ammo[AMMO_BLASTER];

		if (dif > 2)
		{
			dif = 2;
		}
		else if (dif < 0)
		{
			dif = 0;
		}

		if (ent->count < dif) // Can't give more than count
		{
			dif = ent->count;
		}

		// Give player ammo
		if (Add_Ammo2(ent->enemy, AMMO_BLASTER, dif) && dif != 0)
		{
			ent->count -= dif;
			ent->nextthink = level.time + 10;
		}
		else // User has taken all ammo he can hold
		{
			ent->use = ammo_use;
			ent->think = NULL;
		}
	}

	if (ent->count < 1)
	{
		ammo_shutdown(ent);
	}
}

void ammo_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	G_ActivateBehavior(self, BSET_USE);

	if (self->think != NULL)
	{
		if (self->use != NULL)
		{
			self->think = NULL;
		}
	}
	else
	{
		int dif = 0;
		if (other->client)
		{
			dif = ammoData[AMMO_BLASTER].max - other->client->ps.ammo[AMMO_BLASTER];
		}
		else
		{
			// Being triggered to be used up
			dif = 1;
			self->count = 0;
		}

		// Does player already have full ammo?
		if (dif > 0)
		{
			if (dif >= self->count || self->count < 1) // use it all up?
			{
				ammo_shutdown(self);
			}
		}
		else
		{
			//G_Sound(self, G_SoundIndex("sound/weapons/noammo.wav") );
		}
		// Use target when used
		if (self->spawnflags & 8)
		{
			G_UseTargets(self, activator);
		}

		self->use = NULL;
		G_SetEnemy(self, other);
		self->think = ammo_think;
		self->nextthink = level.time + 50;
	}
}
#endif

//initization for misc_model_breakable
static void misc_model_breakable_init(gentity_t* ent)
{
#ifdef SP_GAME
	constexpr int type = MDL_OTHER;

	if (!ent->model)
	{
		G_Error("no model set on %s at (%.1f %.1f %.1f)\n", ent->classname, ent->s.origin[0], ent->s.origin[1],
			ent->s.origin[2]);
	}
	//Main model
	ent->s.modelindex = ent->sound2to1 = G_ModelIndex(ent->model);
#else
	const int type = MDL_OTHER;

	if (!ent->model)
	{
		trap->Error(ERR_DROP, "no model set on %s at (%.1f %.1f %.1f)\n", ent->classname, ent->s.origin[0],
			ent->s.origin[1], ent->s.origin[2]);
	}
	//Main model
	ent->s.modelIndex = ent->sound2to1 = G_model_index(ent->model);
#endif

	if (ent->spawnflags & 1)
	{
		//Blocks movement
		ent->SHR_contents = CONTENTS_SOLID | CONTENTS_OPAQUE | CONTENTS_BODY | CONTENTS_MONSTERCLIP | CONTENTS_BOTCLIP;
#ifndef SP_GAME
		//Was CONTENTS_SOLID, but only architecture should be this
		ent->s.solid = 2; //SOLID_BBOX
		ent->clipmask = MASK_PLAYERSOLID;
#endif
		//Was CONTENTS_SOLID, but only architecture should be this
	}
	else if (ent->health)
	{
		//Can only be shot
		ent->SHR_contents = CONTENTS_SHOTCLIP;
	}

	if (type == MDL_OTHER)
	{
#ifdef SP_GAME
		ent->e_UseFunc = useF_misc_model_use;
#else
		ent->use = misc_model_use;
#endif
	}

	if (ent->health)
	{
		G_SoundIndex("sound/weapons/explosions/cargoexplode.wav");
#ifdef SP_GAME
		ent->max_health = ent->health;
		ent->takedamage = qtrue;
		ent->e_PainFunc = painF_misc_model_breakable_pain;
		ent->e_DieFunc = dieF_misc_model_breakable_die;
	}
}

void TieFighterThink(gentity_t* self)
{
	const gentity_t* player = &g_entities[0];
#else
		ent->maxHealth = ent->health;
		G_ScaleNetHealth(ent);
		ent->takedamage = qtrue;
		ent->pain = misc_model_breakable_pain;
		ent->die = misc_model_breakable_die;
	}

	ent->touch = misc_model_breakable_touch;
}

static gentity_t* TieBomber_NearestPlayer(const gentity_t* self, float* dist);

void TieFighterThink(gentity_t* self)
{
	// (SP: the player. Here the nearest living player, as for the TIE bomber below)
	float nearestDist = 0;
	const gentity_t* player = TieBomber_NearestPlayer(self, &nearestDist);
#endif

	if (self->health <= 0)
	{
		return;
	}

	self->nextthink = level.time + FRAMETIME;
	if (player)
	{
		vec3_t playerDir = { 0 }, fighterDir = { 0 }, fwd = { 0 }, rt = { 0 };

		//use player eyepoint
		VectorSubtract(player->SHR_currentOrigin, self->SHR_currentOrigin, playerDir);
		const float playerDist = VectorNormalize(playerDir);
		VectorSubtract(self->SHR_currentOrigin, self->SHR_lastOrigin, fighterDir);
		VectorCopy(self->SHR_currentOrigin, self->SHR_lastOrigin);
		float fighterSpeed = VectorNormalize(fighterDir) * 1000;
		AngleVectors(self->SHR_currentAngles, fwd, rt, NULL);

		if (fighterSpeed)
		{
			// Magic number fun!  Speed is used for banking, so modulate the speed by a sine wave
			fighterSpeed *= sin(100 * 0.003);

			// Clamp to prevent harsh rolling
			if (fighterSpeed > 10)
				fighterSpeed = 10;

			const float side = fighterSpeed * DotProduct(fighterDir, rt);
			self->s.apos.trBase[2] -= side;
		}

		//FIXME: bob up/down, strafe left/right some
		const float dot = DotProduct(playerDir, fighterDir);
		if (dot > 0)
		{
			//heading toward the player
			if (playerDist < 1024)
			{
				if (DotProduct(playerDir, fwd) > 0.7)
				{
					//facing the player
					if (self->attackDebounceTime < level.time)
					{
						gentity_t* bolt = G_Spawn();

						bolt->classname = "tie_proj";
						bolt->nextthink = level.time + 10000;
#ifdef SP_GAME
						bolt->e_ThinkFunc = thinkF_G_FreeEntity;
#else
						bolt->think = G_FreeEntity;
#endif
						bolt->s.eType = ET_MISSILE;
						bolt->s.weapon = WP_BLASTER;
						bolt->owner = self;
						bolt->damage = 30;
						bolt->dflags = DAMAGE_NO_KNOCKBACK;
						// Don't push them around, or else we are constantly re-aiming
						bolt->splashDamage = 0;
						bolt->splashRadius = 0;
#ifdef SP_GAME
						bolt->methodOfDeath = MOD_ENERGY; // ?
#else
						bolt->methodOfDeath = MOD_ELECTROCUTE; // ?
#endif
						bolt->clipmask = MASK_SHOT;

						bolt->s.pos.trType = TR_LINEAR;
						bolt->s.pos.trTime = level.time; // move a bit on the very first frame
						VectorCopy(self->SHR_currentOrigin, bolt->s.pos.trBase);
						VectorScale(fwd, 8000, bolt->s.pos.trDelta);
						SnapVector(bolt->s.pos.trDelta); // save net bandwidth
						VectorCopy(self->SHR_currentOrigin, bolt->SHR_currentOrigin);

						if (!Q_irand(0, 2))
						{
							G_SoundOnEnt(bolt, CHAN_VOICE, "sound/weapons/tie_fighter/tie_fire.wav");
						}
						else
						{
							G_SoundOnEnt(bolt, CHAN_VOICE,
								va("sound/weapons/tie_fighter/tie_fire%d.wav", Q_irand(2, 3)));
						}
						self->attackDebounceTime = level.time + Q_irand(300, 2000);
					}
				}
			}
		}

		if (playerDist < 1024) //512 )
		{
			//within range to start our sound
			if (dot > 0)
			{
				if (!self->fly_sound_debounce_time)
				{
					//start sound
					G_SoundOnEnt(self, CHAN_VOICE, va("sound/weapons/tie_fighter/tiepass%d.wav", Q_irand(1, 5)));
					self->fly_sound_debounce_time = 2000;
				}
				else
				{
					//sound already started
					self->fly_sound_debounce_time = -1;
				}
			}
		}
		else if (self->fly_sound_debounce_time < level.time)
		{
			self->fly_sound_debounce_time = 0;
		}
	}
}

#ifdef SP_GAME
void TieFighterUse(gentity_t* self, const gentity_t* other, const gentity_t* activator)
{
	if (!self || !other || !activator)
		return;

	vec3_t fwd = {}, rt = {};
	AngleVectors(self->currentAngles, fwd, rt, nullptr);

	gentity_t* bolt = G_Spawn();

	bolt->classname = "tie_proj";
	bolt->nextthink = level.time + 10000;
	bolt->e_ThinkFunc = thinkF_G_FreeEntity;
	bolt->s.eType = ET_MISSILE;
	bolt->s.weapon = WP_TIE_FIGHTER;
	bolt->owner = self;
	bolt->damage = 30;
	bolt->dflags = DAMAGE_NO_KNOCKBACK; // Don't push them around, or else we are constantly re-aiming
	bolt->splashDamage = 0;
	bolt->splashRadius = 0;
	bolt->methodOfDeath = MOD_ENERGY; // ?
	bolt->clipmask = MASK_SHOT;

	bolt->s.pos.trType = TR_LINEAR;
	bolt->s.pos.trTime = level.time; // move a bit on the very first frame
	VectorCopy(self->currentOrigin, bolt->s.pos.trBase);
	rt[2] += 2.0f;
	VectorMA(bolt->s.pos.trBase, -15.0, rt, bolt->s.pos.trBase);
	VectorScale(fwd, 3000, bolt->s.pos.trDelta);
	SnapVector(bolt->s.pos.trDelta); // save net bandwidth
	VectorCopy(self->currentOrigin, bolt->currentOrigin);

	bolt = G_Spawn();

	bolt->classname = "tie_proj";
	bolt->nextthink = level.time + 10000;
	bolt->e_ThinkFunc = thinkF_G_FreeEntity;
	bolt->s.eType = ET_MISSILE;
	bolt->s.weapon = WP_TIE_FIGHTER;
	bolt->owner = self;
	bolt->damage = 30;
	bolt->dflags = DAMAGE_NO_KNOCKBACK; // Don't push them around, or else we are constantly re-aiming
	bolt->splashDamage = 0;
	bolt->splashRadius = 0;
	bolt->methodOfDeath = MOD_ENERGY; // ?
	bolt->clipmask = MASK_SHOT;

	bolt->s.pos.trType = TR_LINEAR;
	bolt->s.pos.trTime = level.time; // move a bit on the very first frame
	VectorCopy(self->currentOrigin, bolt->s.pos.trBase);
	rt[2] -= 4.0f;
	VectorMA(bolt->s.pos.trBase, 15.0, rt, bolt->s.pos.trBase);
	VectorScale(fwd, 3000, bolt->s.pos.trDelta);
	SnapVector(bolt->s.pos.trDelta); // save net bandwidth
	VectorCopy(self->currentOrigin, bolt->currentOrigin);
}

void TouchTieBomb(gentity_t* self, gentity_t* other, trace_t* trace)
{
	// Stop the effect.
	G_StopEffect(G_EffectIndex("ships/tiebomber_bomb_falling"), self->playerModel,
		gi.G2API_AddBolt(&self->ghoul2[0], "model_root"), self->s.number);

	self->e_ThinkFunc = thinkF_G_FreeEntity;
	self->nextthink = level.time + FRAMETIME;
	G_PlayEffect(G_EffectIndex("ships/tiebomber_explosion2"), self->currentOrigin, self->currentAngles);
	G_RadiusDamage(self->currentOrigin, self, 900, 500, self, MOD_EXPLOSIVE_SPLASH);
}

constexpr auto MIN_PLAYER_DIST = 1600;

void TieBomberThink(gentity_t* self)
{
	// NOTE: Lerp2Angles will think this thinkfunc if the model is a misc_model_breakable. Watchout
	// for that in a script (try to just use ROFF's?).

	// Stop thinking, you're dead.
	if (self->health <= 0)
	{
		return;
	}

	// Needed every think...
	self->nextthink = level.time + FRAMETIME;

	const gentity_t* player = &g_entities[0];
	vec3_t playerDir = {};

	//use player eyepoint
	VectorSubtract(player->currentOrigin, self->currentOrigin, playerDir);
	const float playerDist = VectorNormalize(playerDir);

	// Time to attack?
	if (player->health > 0 && playerDist < MIN_PLAYER_DIST && self->attackDebounceTime < level.time)
	{
		// Doesn't matter what model gets loaded here, as long as it exists.
		// It's only used as a point on to which the falling effect for the bomb
		// can be attached to (kinda inefficient, I know).
		constexpr char name1[200] = "models/players/gonk/model.glm";
		gentity_t* bomb = G_CreateObject(self, self->s.pos.trBase, self->s.apos.trBase, 0, 0, TR_GRAVITY, 0);
		bomb->s.modelindex = G_ModelIndex(name1);
		gi.G2API_InitGhoul2Model(bomb->ghoul2, name1, bomb->s.modelindex, NULL_HANDLE, NULL_HANDLE, 0, 0);
		bomb->s.radius = 50;
		bomb->s.eFlags |= EF_NODRAW;

		// Make the bombs go forward in the bombers direction a little.
		vec3_t fwd = {}, rt = {};
		AngleVectors(self->currentAngles, fwd, rt, nullptr);
		rt[2] -= 0.5f;
		VectorMA(bomb->s.pos.trBase, -30.0, rt, bomb->s.pos.trBase);
		VectorScale(fwd, 300, bomb->s.pos.trDelta);
		SnapVector(bomb->s.pos.trDelta); // save net bandwidth

		// Start the effect.
		G_PlayEffect(G_EffectIndex("ships/tiebomber_bomb_falling"), bomb->playerModel,
			gi.G2API_AddBolt(&bomb->ghoul2[0], "model_root"), bomb->s.number, bomb->currentOrigin, 1000,
			qtrue);

		// Set the tie bomb to have a touch function, so when it hits the ground (or whatever), there's a nice 'boom'.
		bomb->e_TouchFunc = touchF_TouchTieBomb;

		self->attackDebounceTime = level.time + 1000;
	}
}
#else
// TIE bomber bombs, as SP's TieBomberThink / TouchTieBomb (vjun1). SP drops them on the one player; here on the
// nearest living player. SP bolts the looping falling effect to an invisible ghoul2 bomb; MP plays it at the bomb
// every frame instead (no model on the bomb).
#define TIE_BOMB_PLAYER_DIST	1600
#define TIE_BOMB_LIFE			10000

static void TouchTieBomb(gentity_t* self, gentity_t* other, trace_t* trace)
{
	vec3_t up = { 0, 0, 1 };

	(void)other;
	(void)trace;
	self->think = G_FreeEntity;
	self->nextthink = level.time + FRAMETIME;
	self->touch = NULL;
	G_PlayEffectID(G_EffectIndex("ships/tiebomber_explosion2"), self->r.currentOrigin, up);
	g_radius_damage(self->r.currentOrigin, self, 900, 500, self, NULL, MOD_UNKNOWN);
}

static void TieBomb_Think(gentity_t* self)
{
	vec3_t up = { 0, 0, 1 };

	if (self->genericValue5 < level.time)
	{
		//fell out of the world
		G_FreeEntity(self);
		return;
	}
	G_PlayEffectID(G_EffectIndex("ships/tiebomber_bomb_falling"), self->r.currentOrigin, up);
	G_RunObject(self); //sets nextthink; TouchTieBomb on impact
}

static gentity_t* TieBomber_NearestPlayer(const gentity_t* self, float* dist)
{
	gentity_t* best = NULL;
	float bestDist = 0;

	for (int i = 0; i < level.maxclients; i++)
	{
		gentity_t* pl = &g_entities[i];
		vec3_t dir;

		if (!pl->inuse || !pl->client || pl->client->pers.connected != CON_CONNECTED
			|| pl->client->sess.sessionTeam == TEAM_SPECTATOR || pl->health <= 0)
		{
			continue;
		}
		VectorSubtract(pl->r.currentOrigin, self->r.currentOrigin, dir);
		const float d = VectorLength(dir);
		if (!best || d < bestDist)
		{
			best = pl;
			bestDist = d;
		}
	}
	*dist = bestDist;
	return best;
}

void TieBomberThink(gentity_t* self)
{
	float playerDist = 0;

	// Stop thinking, you're dead.
	if (self->health <= 0)
	{
		return;
	}

	// Needed every think...
	self->nextthink = level.time + FRAMETIME;

	// Time to attack?
	if (TieBomber_NearestPlayer(self, &playerDist) && playerDist < TIE_BOMB_PLAYER_DIST
		&& self->attackDebounceTime < level.time)
	{
		vec3_t fwd, rt;
		gentity_t* bomb = G_Spawn();

		bomb->classname = "tie_bomb";
		bomb->s.eType = ET_GENERAL;
		bomb->r.svFlags |= SVF_NOCLIENT; //nothing to draw, the effect is the bomb
		bomb->parent = self; //the fall does not hit the bomber
		bomb->clipmask = MASK_SOLID;
		VectorSet(bomb->r.mins, -4, -4, -4);
		VectorSet(bomb->r.maxs, 4, 4, 4);
		G_SetOrigin(bomb, self->s.pos.trBase);
		G_SetAngles(bomb, self->s.apos.trBase);

		// Make the bombs go forward in the bombers direction a little.
		AngleVectors(self->r.currentAngles, fwd, rt, NULL);
		rt[2] -= 0.5f;
		VectorMA(bomb->s.pos.trBase, -30.0f, rt, bomb->s.pos.trBase);
		VectorCopy(bomb->s.pos.trBase, bomb->r.currentOrigin);
		bomb->s.pos.trType = TR_GRAVITY;
		bomb->s.pos.trTime = level.time;
		VectorScale(fwd, 300, bomb->s.pos.trDelta);
		SnapVector(bomb->s.pos.trDelta);

		bomb->think = TieBomb_Think;
		bomb->nextthink = level.time + FRAMETIME;
		bomb->genericValue5 = level.time + TIE_BOMB_LIFE;
		bomb->touch = TouchTieBomb;
		trap->LinkEntity((sharedEntity_t*)bomb);

		self->attackDebounceTime = level.time + 1000;
	}
}
#endif

void misc_model_breakable_gravity_init(gentity_t* ent, const qboolean dropToFloor)
{
#ifndef SP_GAME
	trace_t tr = { 0 };
#endif
	//G_SoundIndex( "sound/movers/objects/objectHurt.wav" );
	G_EffectIndex("melee/kick_impact");
	G_EffectIndex("melee/kick_impact_silent");
	//G_SoundIndex( "sound/weapons/melee/punch1.mp3" );
	//G_SoundIndex( "sound/weapons/melee/punch2.mp3" );
	//G_SoundIndex( "sound/weapons/melee/punch3.mp3" );
	//G_SoundIndex( "sound/weapons/melee/punch4.mp3" );
	G_SoundIndex("sound/movers/objects/objectHit.wav");
	G_SoundIndex("sound/movers/objects/objectHitHeavy.wav");
	G_SoundIndex("sound/movers/objects/objectBreak.wav");
	//FIXME: dust impact effect when hits ground?
	ent->s.eType = ET_GENERAL;
#ifdef SP_GAME
	ent->s.eFlags |= EF_BOUNCE_HALF;
#else
	ent->flags |= FL_BOUNCE_HALF;
#endif
	ent->clipmask = MASK_SOLID | CONTENTS_BODY | CONTENTS_MONSTERCLIP | CONTENTS_BOTCLIP; //?
	if (!ent->mass)
	{
		//not overridden by designer
		ent->mass = VectorLength(ent->SHR_maxs) + VectorLength(ent->SHR_mins);
	}
	ent->physicsBounce = ent->mass;
#ifdef SP_GAME
	//drop to floor
	trace_t tr;
#endif
	//drop to floor
	if (dropToFloor)
	{
		vec3_t bottom = { 0 };
		vec3_t top = { 0 };
		VectorCopy(ent->SHR_currentOrigin, top);
		top[2] += 1;
		VectorCopy(ent->SHR_currentOrigin, bottom);
		bottom[2] = MIN_WORLD_COORD;
		SHR_Trace(&tr, top, ent->SHR_mins, ent->SHR_maxs, bottom, ent->s.number, MASK_NPCSOLID);
		if (!tr.allsolid && !tr.startsolid && tr.fraction < 1.0)
		{
			G_SetOrigin(ent, tr.endpos);
			SHR_LinkEntity(ent);
		}
	}
	else
	{
		G_SetOrigin(ent, ent->SHR_currentOrigin);
		SHR_LinkEntity(ent);
	}
	//set up for object thinking
	if (VectorCompare(ent->s.pos.trDelta, vec3_origin))
	{
		//not moving
		ent->s.pos.trType = TR_STATIONARY;
	}
	else
	{
		ent->s.pos.trType = TR_GRAVITY;
	}
	VectorCopy(ent->SHR_currentOrigin, ent->s.pos.trBase);
	VectorClear(ent->s.pos.trDelta);
	ent->s.pos.trTime = level.time;
	if (VectorCompare(ent->s.apos.trDelta, vec3_origin))
	{
		//not moving
		ent->s.apos.trType = TR_STATIONARY;
	}
	else
	{
		ent->s.apos.trType = TR_LINEAR;
	}
	VectorCopy(ent->SHR_currentAngles, ent->s.apos.trBase);
	VectorClear(ent->s.apos.trDelta);
	ent->s.apos.trTime = level.time;
	ent->nextthink = level.time + FRAMETIME;
#ifdef SP_GAME
	ent->e_ThinkFunc = thinkF_G_RunObject;
}
#else
	ent->think = G_RunObject;
}

extern void CacheChunkEffects(material_t material);
extern stringID_table_t TeamTable[];
#endif

/*QUAKED misc_model_breakable (1 0 0) (-16 -16 -16) (16 16 16) SOLID AUTOANIMATE DEADSOLID NO_DMODEL NO_SMOKE USE_MODEL USE_NOT_BREAK PLAYER_USE NO_EXPLOSION START_OFF
SOLID - Movement is blocked by it, if not set, can still be broken by explosions and shots if it has health
AUTOANIMATE - Will cycle it's anim
DEADSOLID - Stay solid even when destroyed (in case damage model is rather large).
NO_DMODEL - Makes it NOT display a damage model when destroyed, even if one exists
USE_MODEL - When used, will toggle to it's usemodel (model + "_u1.md3")... this obviously does nothing if USE_NOT_BREAK is not checked
USE_NOT_BREAK - Using it, doesn't make it break, still can be destroyed by damage
PLAYER_USE - Player can use it with the use button
NO_EXPLOSION - By default, will explode when it dies...this is your override.
START_OFF - Will start off and will not appear until used.

"model"		arbitrary .md3 file to display
"modelscale"	"x" uniform scale
"modelscale_vec" "x y z" scale model in each axis - height, width and length - bbox will scale with it
"health"	how much health to have - default is zero (not breakable)  If you don't set the SOLID flag, but give it health, it can be shot but will not block NPCs or players from moving
"targetname" when used, dies and displays damagemodel (model + "_d1.md3"), if any (if not, removes itself)
"target" What to use when it dies
"target2" What to use when it's repaired
"target3" What to use when it's used while it's broken
"paintarget" target to fire when hit (but not destroyed)
"count"  the amount of armor/health/ammo given (default 50)
"radius"  Chunk code tries to pick a good volume of chunks, but you can alter this to scale the number of spawned chunks. (default 1)  (.5) is half as many chunks, (2) is twice as many chunks
"NPC_targetname" - Only the NPC with this name can damage this
"forcevisible" - When you turn on force sight (any level), you can see these draw through the entire level...
"redCrosshair" - crosshair turns red when you look at this

"gravity"	if set to 1, this will be affected by gravity
"throwtarget" if set (along with gravity), this thing, when used, will throw itself at the entity whose targetname matches this string
"mass"		if gravity is on, this determines how much damage this thing does when it hits someone.  Default is the size of the object from one corner to the other, that works very well.  Only override if this is an object whose mass should be very high or low for it's size (density)

Damage: default is none
"splashDamage" - damage to do (will make it explode on death)
"splashRadius" - radius for above damage

"team" - This cannot take damage from members of this team:
	"player"
	"neutral"
	"enemy"

"material" - default is "8 - MAT_NONE" - choose from this list:
0 = MAT_METAL		(grey metal)
1 = MAT_GLASS
2 = MAT_ELECTRICAL	(sparks only)
3 = MAT_ELEC_METAL	(METAL chunks and sparks)
4 =	MAT_DRK_STONE	(brown stone chunks)
5 =	MAT_LT_STONE	(tan stone chunks)
6 =	MAT_GLASS_METAL (glass and METAL chunks)
7 = MAT_METAL2		(blue/grey metal)
8 = MAT_NONE		(no chunks-DEFAULT)
9 = MAT_GREY_STONE	(grey colored stone)
10 = MAT_METAL3		(METAL and METAL2 chunk combo)
11 = MAT_CRATE1		(yellow multi-colored crate chunks)
12 = MAT_GRATE1		(grate chunks--looks horrible right now)
13 = MAT_ROPE		(for yavin_trial, no chunks, just wispy bits )
14 = MAT_CRATE2		(red multi-colored crate chunks)
15 = MAT_WHITE_METAL (white angular chunks for Stu, NS_hideout )
16 = MAT_SNOWY_ROCK	 (mix of gray and brown rocks)
*/
void SP_misc_model_breakable(gentity_t* ent)
{
	char damageModel[MAX_QPATH] = { 0 };
	char chunkModel[MAX_QPATH] = { 0 };
	char useModel[MAX_QPATH] = { 0 };

#ifdef SP_GAME
	// Chris F. requested default for misc_model_breakable to be NONE...so don't arbitrarily change this.
	G_SpawnInt("material", "8", reinterpret_cast<int*>(&ent->material));
#else
	float grav = 0;
	int forceVisible = 0;
	int redCrosshair = 0;

	G_SpawnInt("material", "8", (int*)&ent->material);
#endif
	G_SpawnFloat("radius", "1", &ent->radius); // used to scale chunk code if desired by a designer
#ifdef SP_GAME
	qboolean bHasScale = G_SpawnVector("modelscale_vec", "0 0 0", ent->s.modelScale);
#else
	qboolean bHasScale = G_SpawnVector("modelscale_vec", "0 0 0", ent->modelScale);
#endif
	if (!bHasScale)
	{
		float temp = 0.0f;
		G_SpawnFloat("modelscale", "0", &temp);
		if (temp != 0.0f)
		{
#ifdef SP_GAME
			ent->s.modelScale[0] = ent->s.modelScale[1] = ent->s.modelScale[2] = temp;
#else
			ent->modelScale[0] = ent->modelScale[1] = ent->modelScale[2] = temp;
#endif
			bHasScale = qtrue;
		}
	}

	if (!ent->model)
	{
		// must have a model
		Com_Printf(S_COLOR_RED"ERROR: misc_model_breakable at %s has no md3 model specified\n", vtos(ent->s.origin));

#ifdef SP_GAME
		ent->e_ThinkFunc = thinkF_G_FreeEntity;
#else
		ent->think = G_FreeEntity;
#endif
		ent->nextthink = level.time + FRAMETIME;

		return;
	}

	const int len = strlen(ent->model) - 4;

	if (ent->model[len] != '.') //we're expecting ".md3"
	{
		// if model is not md3, do not spawn the entity
		Com_Printf(S_COLOR_RED"ERROR: misc_model_breakable at %s has no md3 path specified\n", vtos(ent->s.origin));

#ifdef SP_GAME
		ent->e_ThinkFunc = thinkF_G_FreeEntity;
#else
		ent->think = G_FreeEntity;
#endif
		ent->nextthink = level.time + FRAMETIME;

		return;
	}

	CacheChunkEffects(ent->material);
	misc_model_breakable_init(ent);

	strncpy(damageModel, ent->model, sizeof damageModel);
	damageModel[len] = 0; //chop extension
	strncpy(chunkModel, damageModel, sizeof chunkModel);
	strncpy(useModel, damageModel, sizeof useModel);

	if (ent->takedamage)
	{
		//Dead/damaged model
		if (!(ent->spawnflags & 8))
		{
			//no dmodel
			strcat(damageModel, "_d1.md3");
#ifdef SP_GAME
			ent->s.modelindex2 = G_ModelIndex(damageModel);
		}

		//Chunk model
		strcat(chunkModel, "_c1.md3");
		ent->s.modelindex3 = G_ModelIndex(chunkModel);
#else
			ent->s.model_index2 = G_model_index(damageModel);
		}
#endif
	}

	//Use model
	if (ent->spawnflags & 32)
	{
		//has umodel
		strcat(useModel, "_u1.md3");
#ifdef SP_GAME
		ent->sound1to2 = G_ModelIndex(useModel);
	}
	if (!ent->mins[0] && !ent->mins[1] && !ent->mins[2])
	{
		VectorSet(ent->mins, -16, -16, -16);
	}
	if (!ent->maxs[0] && !ent->maxs[1] && !ent->maxs[2])
	{
		VectorSet(ent->maxs, 16, 16, 16);
	}
#else
		ent->sound1to2 = G_model_index(useModel);
	}

	G_SpawnVector("mins", "-16 -16 -16", ent->r.mins);
	G_SpawnVector("maxs", "16 16 16", ent->r.maxs);
#endif

	// Scale up the tie-bomber bbox a little.
	if (ent->model && Q_stricmp("models/map_objects/ships/tie_bomber.md3", ent->model) == 0)
	{
		VectorSet(ent->SHR_mins, -80, -80, -80);
		VectorSet(ent->SHR_maxs, 80, 80, 80);

		//ent->s.modelScale[ 0 ] = ent->s.modelScale[ 1 ] = ent->s.modelScale[ 2 ] *= 2.0f;
		//bHasScale = qtrue;
	}

	if (bHasScale)
	{
		//scale the x axis of the bbox up.
#ifdef SP_GAME
		ent->maxs[0] *= ent->s.modelScale[0]; //*scaleFactor;
		ent->mins[0] *= ent->s.modelScale[0]; //*scaleFactor;

		//scale the y axis of the bbox up.
		ent->maxs[1] *= ent->s.modelScale[1]; //*scaleFactor;
		ent->mins[1] *= ent->s.modelScale[1]; //*scaleFactor;

		//scale the z axis of the bbox up and adjust origin accordingly
		ent->maxs[2] *= ent->s.modelScale[2];
		const float oldMins2 = ent->mins[2];
		ent->mins[2] *= ent->s.modelScale[2];
#else
		ent->r.maxs[0] *= ent->modelScale[0]; //*scaleFactor;
		ent->r.mins[0] *= ent->modelScale[0]; //*scaleFactor;

		//scale the y axis of the bbox up.
		ent->r.maxs[1] *= ent->modelScale[1]; //*scaleFactor;
		ent->r.mins[1] *= ent->modelScale[1]; //*scaleFactor;

		//scale the z axis of the bbox up and adjust origin accordingly
		ent->r.maxs[2] *= ent->modelScale[2];
		const float oldMins2 = ent->r.mins[2];
		ent->r.mins[2] *= ent->modelScale[2];
#endif
		ent->s.origin[2] += oldMins2 - ent->SHR_mins[2];
	}

	if (ent->spawnflags & 2)
	{
		ent->s.eFlags |= EF_ANIM_ALLFAST;
	}

	G_SetOrigin(ent, ent->s.origin);
	G_SetAngles(ent, ent->s.angles);
	SHR_LinkEntity(ent);

	if (ent->spawnflags & 128)
	{
		//Can be used by the player's BUTTON_USE
		ent->SHR_svFlags |= SVF_PLAYER_USABLE;
	}

	if (ent->team && ent->team[0])
	{
#ifdef SP_GAME
		ent->noDamageTeam = static_cast<team_t>(GetIDForString(TeamTable, ent->team));
		if (ent->noDamageTeam == TEAM_FREE)
		{
			G_Error("team name %s not recognized\n", ent->team);
#else
		ent->teamnodmg = (team_t)GetIDForString(TeamTable, ent->team);
		if (ent->teamnodmg == TEAM_FREE)
		{
			trap->Error(ERR_DROP, "team name %s not recognized\n", ent->team);
#endif
		}
	}

	ent->team = NULL;

	//HACK
	if (ent->model && Q_stricmp("models/map_objects/ships/x_wing_nogear.md3", ent->model) == 0)
	{
		if (ent->splashDamage > 0 && ent->splashRadius > 0)
		{
			ent->s.loopSound = G_SoundIndex("sound/vehicles/x-wing/loop.wav");
#ifdef SP_GAME
			ent->s.eFlags |= EF_LESS_ATTEN;
#endif
		}
	}
	else if (ent->model && Q_stricmp("models/map_objects/ships/tie_fighter.md3", ent->model) == 0)
	{
		//run a think
		G_EffectIndex("explosions/fighter_explosion2");
		G_SoundIndex("sound/weapons/tie_fighter/tiepass1.wav");
		/*		G_SoundIndex( "sound/weapons/tie_fighter/tiepass2.wav" );
				G_SoundIndex( "sound/weapons/tie_fighter/tiepass3.wav" );
				G_SoundIndex( "sound/weapons/tie_fighter/tiepass4.wav" );
				G_SoundIndex( "sound/weapons/tie_fighter/tiepass5.wav" );*/
		G_SoundIndex("sound/weapons/tie_fighter/tie_fire.wav");
		/*		G_SoundIndex( "sound/weapons/tie_fighter/tie_fire2.wav" );
				G_SoundIndex( "sound/weapons/tie_fighter/tie_fire3.wav" );*/
		G_SoundIndex("sound/weapons/tie_fighter/TIEexplode.wav");
#ifdef SP_GAME
		RegisterItem(FindItemForWeapon(WP_TIE_FIGHTER));

		ent->s.eFlags |= EF_LESS_ATTEN;
#endif

		if (ent->splashDamage > 0 && ent->splashRadius > 0)
		{
#ifndef SP_GAME
			vec3_t color = { 0 };
#endif
			ent->s.loopSound = G_SoundIndex("sound/vehicles/tie-bomber/loop.wav");
#ifdef SP_GAME
			//ent->e_ThinkFunc = thinkF_TieFighterThink;
			//ent->e_UseFunc = thinkF_TieFighterThink;
			//ent->nextthink = level.time + FRAMETIME;
			ent->e_UseFunc = useF_TieFighterUse;

			vec3_t color{};

			// if the "color" or "light" keys are set, setup constantLight
			constexpr qboolean lightSet = qtrue; //G_SpawnFloat( "light", "100", &light );
#else
			const qboolean lightSet = qtrue;
#endif

			color[0] = 1;
			color[1] = 1;
			color[2] = 1;
			if (lightSet)
			{
#ifdef SP_GAME
				constexpr float light = 255;
#else
				const float light = 255;
#endif
				int r = color[0] * 255;
				if (r > 255)
				{
					r = 255;
				}
				int g = color[1] * 255;
				if (g > 255)
				{
					g = 255;
				}
				int b = color[2] * 255;
				if (b > 255)
				{
					b = 255;
				}
				int i = light / 4;
				if (i > 255)
				{
					i = 255;
				}
				ent->s.constantLight = r | g << 8 | b << 16 | i << 24;
			}
		}
	}
	else if (ent->model && Q_stricmp("models/map_objects/ships/tie_bomber.md3", ent->model) == 0)
	{
		G_EffectIndex("ships/tiebomber_bomb_falling");
		G_EffectIndex("ships/tiebomber_explosion2");
		G_EffectIndex("explosions/fighter_explosion2");
		G_SoundIndex("sound/weapons/tie_fighter/TIEexplode.wav");
#ifdef SP_GAME
		ent->e_ThinkFunc = thinkF_TieBomberThink;
#else
		ent->think = TieBomberThink;
#endif
		ent->nextthink = level.time + FRAMETIME;
		ent->attackDebounceTime = level.time + 1000;
		// We only take damage from a heavy weapon class missiles.
		ent->flags |= FL_DMG_BY_HEAVY_WEAP_ONLY;
		ent->s.loopSound = G_SoundIndex("sound/vehicles/tie-bomber/loop.wav");
#ifdef SP_GAME
		ent->s.eFlags |= EF_LESS_ATTEN;
	}

	float grav = 0;
#else
	}
#endif
	G_SpawnFloat("gravity", "0", &grav);
	if (grav)
	{
		//affected by gravity
		G_SetAngles(ent, ent->s.angles);
		G_SetOrigin(ent, ent->SHR_currentOrigin);
		G_SpawnString("throwtarget", NULL, &ent->target4); // used to throw itself at something
		misc_model_breakable_gravity_init(ent, qtrue);
	}

	// Start off.
	if (ent->spawnflags & 4096)
	{
#ifdef SP_GAME
		ent->spawnContents = ent->contents; // It Navs can temporarly turn it "on"
#endif
		ent->s.solid = 0;
		ent->SHR_contents = 0;
		ent->clipmask = 0;
		ent->SHR_svFlags |= SVF_NOCLIENT;
		ent->s.eFlags |= EF_NODRAW;
		ent->count = 0;
	}

#ifdef SP_GAME
	int forceVisible = 0;
#endif
	G_SpawnInt("forcevisible", "0", &forceVisible);
	if (forceVisible)
	{
		//can see these through walls with force sight, so must be broadcast
		if (VectorCompare(ent->s.origin, vec3_origin))
		{
			//no origin brush
			ent->SHR_svFlags |= SVF_BROADCAST;
		}
		ent->s.eFlags |= EF_FORCE_VISIBLE;
	}

#ifdef SP_GAME
	int redCrosshair = 0;
#endif
	G_SpawnInt("redCrosshair", "0", &redCrosshair);
	if (redCrosshair)
	{
		//can see these through walls with force sight, so must be broadcast
		ent->flags |= FL_RED_CROSSHAIR;
	}
}

#ifdef SP_GAME
//----------------------------------
//
// Breaking Glass Technology
//
//----------------------------------

// Really naughty cheating.  Put in an EVENT at some point...
extern void cgi_R_GetBModelVerts(int bmodelIndex, vec3_t* verts, vec3_t normal);
extern void CG_DoGlass(vec3_t verts[], vec3_t dmg_pt, vec3_t dmg_dir, float dmg_radius);
extern cgs_t cgs;

//-----------------------------------------------------
void funcGlassDie(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod, int dflags,
	int hit_loc)
{
	vec3_t verts[4] = {}, normal = {};

	// if a missile is stuck to us, blow it up so we don't look dumb....we could, alternately, just let the missile drop off??
	for (auto& g_entitie : g_entities)
	{
		if (g_entitie.s.groundEntityNum == self->s.number && g_entitie.s.eFlags & EF_MISSILE_STICK)
		{
			G_Damage(&g_entitie, self, self, nullptr, nullptr, 99999, 0, MOD_CRUSH); //?? MOD?
		}
	}

	// Really naughty cheating.  Put in an EVENT at some point...
	cgi_R_GetBModelVerts(cgs.inlineDrawModel[self->s.modelindex], verts, normal);
	CG_DoGlass(verts, self->pos1, self->pos2, self->splashRadius);

	self->takedamage = qfalse; //stop chain reaction runaway loops

	G_SetEnemy(self, self->enemy);

	//NOTE: MUST do this BEFORE clearing contents, or you may not open the area portal!!!
	gi.AdjustAreaPortalState(self, qtrue);

	//So chunks don't get stuck inside me
	self->s.solid = 0;
	self->contents = 0;
	self->clipmask = 0;
	gi.linkentity(self);

	if (self->target && attacker != nullptr)
	{
		G_UseTargets(self, attacker);
	}

	G_FreeEntity(self);
}

//-----------------------------------------------------
void funcGlassUse(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	vec3_t temp1 = {}, temp2 = {};

	// For now, we just break on use
	G_ActivateBehavior(self, BSET_USE);

	VectorAdd(self->mins, self->maxs, temp1);
	VectorScale(temp1, 0.5f, temp1);

	VectorAdd(other->mins, other->maxs, temp2);
	VectorScale(temp2, 0.5f, temp2);

	VectorSubtract(temp1, temp2, self->pos2);
	VectorCopy(temp1, self->pos1);

	VectorNormalize(self->pos2);
	VectorScale(self->pos2, 390, self->pos2);

	self->splashRadius = 40; // ?? some random number, maybe it's ok?

	funcGlassDie(self, other, activator, self->health, MOD_UNKNOWN);
}

//-----------------------------------------------------
/*QUAKED func_glass (0 .8 .5) ? INVINCIBLE
When destroyed, fires it's target, breaks into glass chunks and plays glass noise
For now, instantly breaks on impact

INVINCIBLE - can only be broken by being used

"targetname" entities with matching target will fire it
"target"	all entities with a matching targetname will be used when this is destroyed
"health"	default is 1
*/
//-----------------------------------------------------
void SP_func_glass(gentity_t* self)
{
	if (!(self->spawnflags & 1))
	{
		if (!self->health)
		{
			self->health = 1;
		}
	}

	if (self->health)
	{
		self->takedamage = qtrue;
	}

	self->e_UseFunc = useF_funcGlassUse;
	self->e_DieFunc = dieF_funcGlassDie;

	VectorCopy(self->s.origin, self->pos1);

	gi.SetBrushModel(self, self->model);
	self->svFlags |= SVF_GLASS_BRUSH | SVF_BBRUSH;
	self->material = MAT_GLASS;

	self->s.eType = ET_MOVER;

	self->s.pos.trType = TR_STATIONARY;
	VectorCopy(self->pos1, self->s.pos.trBase);

	G_SoundIndex("sound/effects/glassbreak1.wav");
	G_EffectIndex("misc/glass_impact");

	gi.linkentity(self);
}

qboolean G_EntIsBreakable(const int entityNum, const gentity_t* breaker)
{
	//breakable brush/model that can actually be broken
	if (entityNum < 0 || entityNum >= ENTITYNUM_WORLD)
	{
		return qfalse;
	}

	const gentity_t* ent = &g_entities[entityNum];
	if (!ent->takedamage)
	{
		return qfalse;
	}

	if (ent->NPC_targetname)
	{
		//only a specific entity can break this!
		if (!breaker
			|| !breaker->targetname
			|| Q_stricmp(ent->NPC_targetname, breaker->targetname) != 0)
		{
			//I'm not the one who can break it
			return qfalse;
		}
	}

	if (ent->svFlags & SVF_GLASS_BRUSH)
	{
		return qtrue;
	}
	if (ent->svFlags & SVF_BBRUSH)
	{
		return qtrue;
	}
	if (!Q_stricmp("misc_model_breakable", ent->classname))
	{
		return qtrue;
	}
	if (!Q_stricmp("misc_maglock", ent->classname))
	{
		return qtrue;
	}

	return qfalse;
}
#endif
