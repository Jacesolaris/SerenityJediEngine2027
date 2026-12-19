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

// g_misc.c

#include "g_local.h"
#include "g_things.h"
#include "ghoul2/G2.h"

#include "ai_main.h" //for the g2animents

#define HOLOCRON_RESPAWN_TIME 30000
#define MAX_AMMO_GIVE 2
#define STATION_RECHARGE_TIME 100

void HolocronThink(gentity_t* ent);

/*QUAKED func_group (0 0 0) ?
Used to group brushes together just for editor convenience.  They are turned into normal brushes by the utilities.
*/

/*QUAKED info_camp (0 0.5 0) (-4 -4 -4) (4 4 4)
Used as a positional target for calculations in the utilities (spotlights, etc), but removed during gameplay.
*/
void SP_info_camp(gentity_t* self)
{
	G_SetOrigin(self, self->s.origin);
}

/*QUAKED info_null (0 0.5 0) (-4 -4 -4) (4 4 4)
Used as a positional target for calculations in the utilities (spotlights, etc), but removed during gameplay.
*/
void SP_info_null(gentity_t* self)
{
	if (self->spawnflags & 1)
	{
		//only used as a light target, so bugger off
		G_FreeEntity(self);
		return;
	}
	//FIXME: store targetname and vector (origin) in a list for further reference... remove after 1st second of game?
	G_SetOrigin(self, self->s.origin);
	self->think = G_FreeEntity; //this is different from SP I guess
	//self->e_ThinkFunc = thinkF_G_FreeEntity;

	//Give other ents time to link
	self->nextthink = level.time + START_TIME_REMOVE_ENTS;
}

/*QUAKED info_notnull (0 0.5 0) (-4 -4 -4) (4 4 4)
Used as a positional target for in-game calculation, like jumppad targets.
target_position does the same thing
*/
void SP_info_notnull(gentity_t* self)
{
	G_SetOrigin(self, self->s.origin);
}

/*QUAKED lightJunior (0 0.7 0.3) (-8 -8 -8) (8 8 8) nonlinear angle negative_spot negative_point
Non-displayed light that only affects dynamic game models, but does not contribute to lightmaps
"light" overrides the default 300 intensity.
Nonlinear checkbox gives inverse square falloff instead of linear
Angle adds light:surface angle calculations (only valid for "Linear" lights) (wolf)
Lights pointed at a target will be spotlights.
"radius" overrides the default 64 unit radius of a spotlight at the target point.
"fade" falloff/radius adjustment value. multiply the run of the slope by "fade" (1.0f default) (only valid for "Linear" lights) (wolf)
*/

/*QUAKED light (0 1 0) (-8 -8 -8) (8 8 8) linear noIncidence START_OFF
Non-displayed light.
"light" overrides the default 300 intensity. - affects size
a negative "light" will subtract the light's color
'Linear' checkbox gives linear falloff instead of inverse square
'noIncidence' checkbox makes lighting smoother
Lights pointed at a target will be spotlights.
"radius" overrides the default 64 unit radius of a spotlight at the target point.
"scale" multiplier for the light intensity - does not affect size (default 1)
		greater than 1 is brighter, between 0 and 1 is dimmer.
"color" sets the light's color
"targetname" to indicate a switchable light - NOTE that all lights with the same targetname will be grouped together and act as one light (ie: don't mix colors, styles or start_off flag)
"style" to specify a specify light style, even for switchable lights!
"style_off" light style to use when switched off (Only for switchable lights)

   1 FLICKER (first variety)
   2 SLOW STRONG PULSE
   3 CANDLE (first variety)
   4 FAST STROBE
   5 GENTLE PULSE 1
   6 FLICKER (second variety)
   7 CANDLE (second variety)
   8 CANDLE (third variety)
   9 SLOW STROBE (fourth variety)
   10 FLUORESCENT FLICKER
   11 SLOW PULSE NOT FADE TO BLACK
   12 FAST PULSE FOR JEREMY
   13 Test Blending
*/
static void misc_lightstyle_set(const gentity_t* ent)
{
	const int mLightStyle = ent->count;
	const int mLightSwitchStyle = ent->bounceCount;
	const int mLightOffStyle = ent->fly_sound_debounce_time;
	if (!ent->alt_fire)
	{
		//turn off
		if (mLightOffStyle) //i have a light style i'd like to use when off
		{
			char lightstyle[32] = { 0 };
			trap->GetConfigstring(CS_LIGHT_STYLES + mLightOffStyle * 3 + 0, lightstyle, 32);
			trap->SetConfigstring(CS_LIGHT_STYLES + mLightStyle * 3 + 0, lightstyle);

			trap->GetConfigstring(CS_LIGHT_STYLES + mLightOffStyle * 3 + 1, lightstyle, 32);
			trap->SetConfigstring(CS_LIGHT_STYLES + mLightStyle * 3 + 1, lightstyle);

			trap->GetConfigstring(CS_LIGHT_STYLES + mLightOffStyle * 3 + 2, lightstyle, 32);
			trap->SetConfigstring(CS_LIGHT_STYLES + mLightStyle * 3 + 2, lightstyle);
		}
		else
		{
			trap->SetConfigstring(CS_LIGHT_STYLES + mLightStyle * 3 + 0, "a");
			trap->SetConfigstring(CS_LIGHT_STYLES + mLightStyle * 3 + 1, "a");
			trap->SetConfigstring(CS_LIGHT_STYLES + mLightStyle * 3 + 2, "a");
		}
	}
	else
	{
		//Turn myself on now
		if (mLightSwitchStyle) //i have a light style i'd like to use when on
		{
			char lightstyle[32] = { 0 };
			trap->GetConfigstring(CS_LIGHT_STYLES + mLightSwitchStyle * 3 + 0, lightstyle, 32);
			trap->SetConfigstring(CS_LIGHT_STYLES + mLightStyle * 3 + 0, lightstyle);

			trap->GetConfigstring(CS_LIGHT_STYLES + mLightSwitchStyle * 3 + 1, lightstyle, 32);
			trap->SetConfigstring(CS_LIGHT_STYLES + mLightStyle * 3 + 1, lightstyle);

			trap->GetConfigstring(CS_LIGHT_STYLES + mLightSwitchStyle * 3 + 2, lightstyle, 32);
			trap->SetConfigstring(CS_LIGHT_STYLES + mLightStyle * 3 + 2, lightstyle);
		}
		else
		{
			trap->SetConfigstring(CS_LIGHT_STYLES + mLightStyle * 3 + 0, "z");
			trap->SetConfigstring(CS_LIGHT_STYLES + mLightStyle * 3 + 1, "z");
			trap->SetConfigstring(CS_LIGHT_STYLES + mLightStyle * 3 + 2, "z");
		}
	}
}

void misc_dlight_use(gentity_t* ent, gentity_t* other, gentity_t* activator)
{
	G_ActivateBehavior(ent, BSET_USE);

	ent->alt_fire = !ent->alt_fire; //toggle
	misc_lightstyle_set(ent);
}

void SP_light(gentity_t* self)
{
	if (!self->targetname)
	{
		//if i don't have a light style switch, the i go away
		G_FreeEntity(self);
		return;
	}

	G_SpawnInt("style", "0", &self->count);
	G_SpawnInt("switch_style", "0", &self->bounceCount);
	G_SpawnInt("style_off", "0", &self->fly_sound_debounce_time);
	G_SetOrigin(self, self->s.origin);
	trap->LinkEntity((sharedEntity_t*)self);

	self->use = misc_dlight_use;

	self->s.eType = ET_GENERAL;
	self->alt_fire = qfalse;
	self->r.svFlags |= SVF_NOCLIENT;

	if (!(self->spawnflags & 4))
	{
		//turn myself on now
		self->alt_fire = qtrue;
	}
	misc_lightstyle_set(self);
}

/*
=================================================================================

TELEPORTERS

=================================================================================
*/

void TeleportPlayer(gentity_t* player, vec3_t origin, vec3_t angles)
{
	qboolean isNPC = qfalse;
	if (player->s.eType == ET_NPC)
	{
		isNPC = qtrue;
	}

	const qboolean noAngles = angles[0] > 999999.0 ? qtrue : qfalse;
	// Missions: as SP's TeleportPlayer - he stands still where he comes out (MP throws him out at 400 units a second
	// and holds his keys for 160 ms: md_arena1-3 put the player and the NPCs of the next wave on small platforms), and
	// there is no teleport flash and sound (SP has none).
	const qboolean asSP = level.gametype == GT_SINGLE_PLAYER ? qtrue : qfalse;

	// use temp events at source and destination to prevent the effect
	// from getting dropped by a second player event
	if (player->client->sess.sessionTeam != TEAM_SPECTATOR && !asSP)
	{
		gentity_t* tent = G_TempEntity(player->client->ps.origin, EV_PLAYER_TELEPORT_OUT);
		tent->s.clientNum = player->s.clientNum;

		tent = G_TempEntity(origin, EV_PLAYER_TELEPORT_IN);
		tent->s.clientNum = player->s.clientNum;
	}

	// unlink to make sure it can't possibly interfere with G_KillBox
	trap->UnlinkEntity((sharedEntity_t*)player);

	VectorCopy(origin, player->client->ps.origin);
	player->client->ps.origin[2] += 1;

	// spit the player out
	if (asSP)
	{
		VectorClear(player->client->ps.velocity);
		if (!noAngles)
		{
			SetClientViewAngle(player, angles);
		}
	}
	else if (!noAngles)
	{
		AngleVectors(angles, player->client->ps.velocity, NULL, NULL);
		VectorScale(player->client->ps.velocity, 400, player->client->ps.velocity);
		player->client->ps.pm_time = 160; // hold time
		player->client->ps.pm_flags |= PMF_TIME_KNOCKBACK;

		// set angles
		SetClientViewAngle(player, angles);
	}

	// toggle the teleport bit so the client knows to not lerp
	player->client->ps.eFlags ^= EF_TELEPORT_BIT;

	// kill anything at the destination
	if (player->client->sess.sessionTeam != TEAM_SPECTATOR)
	{
		g_kill_box(player);
	}

	// save results of pmove
	BG_PlayerStateToEntityState(&player->client->ps, &player->s, qtrue);
	if (isNPC)
	{
		player->s.eType = ET_NPC;
	}

	// use the precise origin for linking
	VectorCopy(player->client->ps.origin, player->r.currentOrigin);

	if (player->client->sess.sessionTeam != TEAM_SPECTATOR)
	{
		trap->LinkEntity((sharedEntity_t*)player);
	}
}

/*QUAKED misc_teleporter_dest (1 0 0) (-32 -32 -24) (32 32 -16)
Point teleporters at these.
Now that we don't have teleport destination pads, this is just
an info_notnull
*/
void SP_misc_teleporter_dest(gentity_t* ent)
{
	if (ent->spawnflags & 4)
	{
		return;
	}

	G_SetOrigin(ent, ent->s.origin);

	trap->LinkEntity((sharedEntity_t*)ent);
}

//===========================================================

/*QUAKED misc_model (1 0 0) (-16 -16 -16) (16 16 16)
"model"		arbitrary .md3 or .ase file to display
turns into map triangles - not solid
*/
void SP_misc_model(gentity_t* ent)
{
	G_FreeEntity(ent);
}

/*QUAKED misc_model_static (1 0 0) (-16 -16 0) (16 16 16)
"model"		arbitrary .md3 file to display
"zoffset"	units to offset vertical culling position by, can be
			negative or positive. This does not affect the actual
			position of the model, only the culling position. Use
			it for models with stupid origins that go below the
			ground and whatnot.
"modelscale" scale on all axis
"modelscale_vec" scale difference axis

loaded as a model in the renderer - does not take up precious
bsp space!
*/

#define MAX_MISC_ENTS	2000

typedef struct cgMiscEntData_s
{
	char model[MAX_QPATH];
	qhandle_t hModel;
	vec3_t origin;
	vec3_t angles;
	vec3_t scale;
	float radius;
	float zOffset; //some models need a z offset for culling, because of stupid wrong model origins
} cgMiscEntData_t;

static cgMiscEntData_t MiscEnts[MAX_MISC_ENTS]; //statically allocated for now.
extern int g_mapStaticNumber; // g_spawn.c: its number in the clients' list (-1: none of the map's own)
static int NumMiscEnts = 0;

void CG_CreateMiscEntFromGent(const gentity_t* ent, const vec3_t scale, const float zOff)
{
	//store the model data
	if (NumMiscEnts == MAX_MISC_ENTS)
	{
		Com_Error(ERR_DROP, "Maximum misc_model_static reached (%d)\n", MAX_MISC_ENTS);
		return;
	}

	if (!ent || !ent->model || !ent->model[0])
	{
		Com_Error(ERR_DROP, "misc_model_static with no model.");
		return;
	}
	const size_t len = strlen(ent->model);
	if (len < 4 || Q_stricmp(&ent->model[len - 4], ".md3") != 0)
	{
		Com_Error(ERR_DROP, "misc_model_static model(%s) is not an md3.", ent->model);
		return;
	}
	cgMiscEntData_t* MiscEnt = &MiscEnts[NumMiscEnts++];
	memset(MiscEnt, 0, sizeof * MiscEnt);

	strcpy(MiscEnt->model, ent->model);
	VectorCopy(ent->s.angles, MiscEnt->angles);
	VectorCopy(scale, MiscEnt->scale);
	VectorCopy(ent->s.origin, MiscEnt->origin);
	MiscEnt->zOffset = zOff;
}

/*
===========================
SP_misc_model_static

Spawns a static misc_model entity with optional scaling
and z-offset. Used for static map decorations.

Behaviour preserved:
- Reads modelscale_vec or modelscale.
- Applies zoffset.
- Requires a valid model key.
- Creates a client-side misc entity and frees the server entity.
===========================
*/
void SP_misc_model_static(gentity_t* ent)
{
	char* value = NULL;
	float tempScale = 0.0f;
	float zOff = 0.0f;
	vec3_t scale = { 0 };
	qboolean hasVecScale = qfalse;

	/* Validate entity */
	if (ent == NULL)
	{
		Com_Printf("SP_misc_model_static: NULL ent\n");
		return;
	}

	/* Default scale */
	scale[0] = 1.0f;
	scale[1] = 1.0f;
	scale[2] = 1.0f;

	/* Read vector scale */
	G_SpawnString("modelscale_vec", "1 1 1", &value);
	if (value != NULL)
	{
		int count = sscanf(value, "%f %f %f", &scale[0], &scale[1], &scale[2]);
		if (count == 3)
		{
			hasVecScale = qtrue;
		}
		else
		{
			Com_Printf("SP_misc_model_static: invalid modelscale_vec '%s'\n", value);
		}
	}

	/* Read uniform scale */
	G_SpawnFloat("modelscale", "0", &tempScale);
	if (tempScale != 0.0f)
	{
		scale[0] = tempScale;
		scale[1] = tempScale;
		scale[2] = tempScale;
	}

	/* Read z-offset */
	G_SpawnFloat("zoffset", "0", &zOff);

	/* Validate model */
	if (ent->model == NULL)
	{
		Com_Printf("SP_misc_model_static at %s without a model key\n",
			vtos(ent->s.origin));
		G_FreeEntity(ent);
		return;
	}

	/* Create client-side misc entity */
	CG_CreateMiscEntFromGent(ent, scale, zOff);

	/* A crate or barrel of them can become a thing (g_things.c) */
	G_ThingStaticAdd(ent, scale, g_mapStaticNumber);

	/* Remove server entity */
	G_FreeEntity(ent);
}

extern void misc_model_breakable_die(gentity_t* self, const gentity_t* inflictor, gentity_t* attacker, int damage,
	int meansOfDeath);

void misc_use(gentity_t* self, const gentity_t* other, gentity_t* activator)
{
	misc_model_breakable_die(self, other, activator, 100, MOD_UNKNOWN);
}

void SP_misc_exploding_crate(gentity_t* ent)
{
	G_SpawnInt("health", "40", &ent->health);
	G_SpawnInt("splashRadius", "128", &ent->splashRadius);
	G_SpawnInt("splashDamage", "50", &ent->splashDamage);

	ent->s.modelIndex = G_model_index("models/map_objects/nar_shaddar/crate_xplode.md3");
	G_SoundIndex("sound/weapons/explosions/cargoexplode.wav");
	G_EffectIndex("chunks/metalexplode");

	VectorSet(ent->r.mins, -24, -24, 0);
	VectorSet(ent->r.maxs, 24, 24, 64);

	ent->r.contents = CONTENTS_SOLID | CONTENTS_OPAQUE | CONTENTS_BODY | CONTENTS_MONSTERCLIP | CONTENTS_BOTCLIP;
	//CONTENTS_SOLID;
	ent->takedamage = qtrue;

	G_SetOrigin(ent, ent->s.origin);
	VectorCopy(ent->s.angles, ent->s.apos.trBase);
	trap->LinkEntity((sharedEntity_t*)ent);

	if (ent->targetname)
	{
		ent->use = misc_use;
	}

	ent->material = MAT_CRATE1;
	ent->die = misc_model_breakable_die; //ExplodeDeath;
}

//blast out small jet of frame when hurt.  This flame will hurt new by entities
void GasBurst(gentity_t* self, gentity_t* attacker, int damage)
{
	vec3_t pt = { 0 };

	VectorCopy(self->r.currentOrigin, pt);
	pt[2] += 46;

	G_PlayEffectID(G_EffectIndex("env/mini_flamejet"), pt, self->r.currentAngles);

	// do some damage to anything that may be standing on top of it when it bursts into flame
	pt[2] += 32;
	g_radius_damage(pt, self, 32, 32, self, self, MOD_BURNING); // a flame jet: sets them alight (burning)

	//  only get one burst
	self->pain = NULL;
}

//very rarely fire off a jet of gas
void gas_random_jet(gentity_t* self)
{
	vec3_t pt = { 0 };

	VectorCopy(self->r.currentOrigin, pt);
	pt[2] += 50;

	G_PlayEffectID(G_EffectIndex("env/mini_gasjet"), pt, self->r.currentAngles);

	self->nextthink = level.time + randoms() * 16000 + 12000; // do this rarely
}

void SP_misc_gas_tank(gentity_t* ent)
{
	G_SpawnInt("health", "20", &ent->health);
	G_SpawnInt("splashRadius", "48", &ent->splashRadius);
	G_SpawnInt("splashDamage", "32", &ent->splashDamage);

	ent->s.modelIndex = G_model_index("models/map_objects/imp_mine/tank.md3");
	G_SoundIndex("sound/weapons/explosions/cargoexplode.wav");
	G_EffectIndex("chunks/metalexplode");
	G_EffectIndex("env/mini_flamejet");
	G_EffectIndex("env/mini_gasjet");

	VectorSet(ent->r.mins, -4, -4, 0);
	VectorSet(ent->r.maxs, 4, 4, 40);

	ent->r.contents = CONTENTS_SOLID;
	ent->takedamage = qtrue;

	G_SetOrigin(ent, ent->s.origin);
	VectorCopy(ent->s.angles, ent->s.apos.trBase);
	trap->LinkEntity((sharedEntity_t*)ent);

	ent->pain = GasBurst;

	if (ent->targetname)
	{
		ent->use = misc_use;
	}

	ent->material = MAT_METAL3;

	ent->die = misc_model_breakable_die;

	ent->think = gas_random_jet;
	ent->nextthink = level.time + randoms() * 12000 + 6000; // do this rarely
}

//------------------------------------------------------------
void CrystalCratePain(gentity_t* self, gentity_t* attacker, int damage)
{
	vec3_t pt = { 0 };

	VectorCopy(self->r.currentOrigin, pt);
	pt[2] += 36;

	G_PlayEffectID(G_EffectIndex("env/crystal_crate"), pt, self->r.currentAngles);

	// do some damage, heh
	pt[2] += 32;

	g_radius_damage(pt, self, 16, 32, self, self, MOD_UNKNOWN);
}

//------------------------------------------------------------
void SP_misc_crystal_crate(gentity_t* ent)
{
	G_SpawnInt("health", "80", &ent->health);
	G_SpawnInt("splashRadius", "80", &ent->splashRadius);
	G_SpawnInt("splashDamage", "40", &ent->splashDamage);

	ent->s.modelIndex = G_model_index("models/map_objects/imp_mine/crate_open.md3");
	G_EffectIndex("thermal/explosion"); // FIXME: temp
	G_EffectIndex("env/crystal_crate");
	G_SoundIndex("sound/weapons/explosions/cargoexplode.wav");

	VectorSet(ent->mins, -34, -34, 0);
	VectorSet(ent->maxs, 34, 34, 44);

	//Blocks movement
	ent->r.contents = CONTENTS_SOLID | CONTENTS_OPAQUE | CONTENTS_BODY | CONTENTS_MONSTERCLIP | CONTENTS_BOTCLIP;
	//Was CONTENTS_SOLID, but only architecture should be this

	if (ent->spawnflags & 1) // non-solid
	{
		// Override earlier contents flag...
		//Can only be shot
		ent->r.contents = CONTENTS_SHOTCLIP;
	}

	ent->takedamage = qtrue;

	G_SetOrigin(ent, ent->s.origin);
	VectorCopy(ent->s.angles, ent->s.apos.trBase);
	trap->LinkEntity((sharedEntity_t*)ent);

	ent->pain = CrystalCratePain;

	if (ent->targetname)
	{
		ent->use = misc_use;
	}

	ent->material = MAT_CRATE2;

	ent->die = misc_model_breakable_die;
}

/*QUAKED misc_G2model (1 0 0) (-16 -16 -16) (16 16 16)
"model"		arbitrary .glm file to display
*/
void SP_misc_G2model(gentity_t* ent)
{
#if 0
	char name1[200] = "models/players/kyle/modelmp.glm";
	trap->G2API_InitGhoul2Model(&ent->s, name1, G_model_index(name1), 0, 0, 0, 0);
	trap->G2API_SetBoneAnim(ent->s.ghoul2, 0, "model_root", 0, 12, BONE_ANIM_OVERRIDE_LOOP, 1.0f, level.time, -1, -1);
	ent->s.radius = 150;
	//	VectorSet (ent->r.mins, -16, -16, -16);
	//	VectorSet (ent->r.maxs, 16, 16, 16);
	trap->LinkEntity((sharedEntity_t*)ent);

	G_SetOrigin(ent, ent->s.origin);
	VectorCopy(ent->s.angles, ent->s.apos.trBase);
#else
	G_FreeEntity(ent);
#endif
}

//===========================================================

void locateCamera(gentity_t* ent)
{
	vec3_t dir = { 0 };

	gentity_t* owner = G_PickTarget(ent->target);
	if (!owner)
	{
		trap->Print("Couldn't find target for misc_partal_surface\n");
		G_FreeEntity(ent);
		return;
	}
	ent->r.ownerNum = owner->s.number;

	// frame holds the rotate speed
	if (owner->spawnflags & 1)
	{
		ent->s.frame = 25;
	}
	else if (owner->spawnflags & 2)
	{
		ent->s.frame = 75;
	}

	// swing camera ?
	if (owner->spawnflags & 4)
	{
		// set to 0 for no rotation at all
		ent->s.powerups = 0;
	}
	else
	{
		ent->s.powerups = 1;
	}

	// clientNum holds the rotate offset
	ent->s.clientNum = owner->s.clientNum;

	VectorCopy(owner->s.origin, ent->s.origin2);

	// see if the portal_camera has a target
	const gentity_t* target = G_PickTarget(owner->target);
	if (target)
	{
		VectorSubtract(target->s.origin, owner->s.origin, dir);
		VectorNormalize(dir);
	}
	else
	{
		G_SetMovedir(owner->s.angles, dir);
	}

	ent->s.eventParm = DirToByte(dir);
}

/*QUAKED misc_portal_surface (0 0 1) (-8 -8 -8) (8 8 8)
The portal surface nearest this entity will show a view from the targeted misc_portal_camera, or a mirror view if untargeted.
This must be within 64 world units of the surface!
*/
void SP_misc_portal_surface(gentity_t* ent)
{
	VectorClear(ent->r.mins);
	VectorClear(ent->r.maxs);
	trap->LinkEntity((sharedEntity_t*)ent);

	ent->r.svFlags = SVF_PORTAL;
	ent->s.eType = ET_PORTAL;

	if (!ent->target)
	{
		VectorCopy(ent->s.origin, ent->s.origin2);
	}
	else
	{
		ent->think = locateCamera;
		ent->nextthink = level.time + 100;
	}
}

/*QUAKED misc_portal_camera (0 0 1) (-8 -8 -8) (8 8 8) slowrotate fastrotate noswing
The target for a misc_portal_director.  You can set either angles or target another entity to determine the direction of view.
"roll" an angle modifier to orient the camera around the target vector;
*/
void SP_misc_portal_camera(gentity_t* ent)
{
	float roll = 0.0f;

	VectorClear(ent->r.mins);
	VectorClear(ent->r.maxs);
	trap->LinkEntity((sharedEntity_t*)ent);

	G_SpawnFloat("roll", "0", &roll);

	ent->s.clientNum = roll / 360.0 * 256;
}

/*QUAKED misc_bsp (1 0 0) (-16 -16 -16) (16 16 16)
"bspmodel"		arbitrary .bsp file to display
*/
void SP_misc_bsp(gentity_t* ent)
{
	char temp[MAX_QPATH] = { 0 };
	char* out = NULL;
	float newAngle = 0.0f;
	int tempint = 0;

	G_SpawnFloat("angle", "0", &newAngle);
	if (newAngle != 0.0)
	{
		ent->s.angles[1] = newAngle;
	}
	// don't support rotation any other way
	ent->s.angles[0] = 0.0;
	ent->s.angles[2] = 0.0;

	G_SpawnString("bspmodel", "", &out);

	ent->s.eFlags = EF_PERMANENT;

	// Mainly for debugging
	G_SpawnInt("spacing", "0", &tempint);
	ent->s.time2 = tempint;
	G_SpawnInt("flatten", "0", &tempint);
	ent->s.time = tempint;

	Com_sprintf(temp, MAX_QPATH, "#%s", out);
	trap->SetBrushModel((sharedEntity_t*)ent, temp); // SV_SetBrushModel -- sets mins and maxs
	G_BSPIndex(temp);

	level.mNumBSPInstances++;
	Com_sprintf(temp, MAX_QPATH, "%d-", level.mNumBSPInstances);
	VectorCopy(ent->s.origin, level.mOriginAdjust);
	level.mRotationAdjust = ent->s.angles[1];
	level.mTargetAdjust = temp;
	//level.hasBspInstances = qtrue; //rww - also not referenced anywhere.
	level.mBSPInstanceDepth++;
	/*
	G_SpawnString("filter", "", &out);
	strcpy(level.mFilter, out);
	*/
	G_SpawnString("teamfilter", "", &out);
	strcpy(level.mTeamFilter, out);

	VectorCopy(ent->s.origin, ent->s.pos.trBase);
	VectorCopy(ent->s.origin, ent->r.currentOrigin);
	VectorCopy(ent->s.angles, ent->s.apos.trBase);
	VectorCopy(ent->s.angles, ent->r.currentAngles);

	ent->s.eType = ET_MOVER;

	trap->LinkEntity((sharedEntity_t*)ent);

	trap->SetActiveSubBSP(ent->s.modelIndex);
	G_SpawnEntitiesFromString(qtrue);
	trap->SetActiveSubBSP(-1);

	level.mBSPInstanceDepth--;
	//level.mFilter[0] = level.mTeamFilter[0] = 0;
	level.mTeamFilter[0] = 0;

	/*
	if ( g_debugRMG.integer )
	{
		G_SpawnDebugCylinder ( ent->s.origin, ent->s.time2, &g_entities[0], 2000, COLOR_WHITE );

		if ( ent->s.time )
		{
			G_SpawnDebugCylinder ( ent->s.origin, ent->s.time, &g_entities[0], 2000, COLOR_RED );
		}
	}
	*/
}

/*QUAKED terrain (1.0 1.0 1.0) ? NOVEHDMG

NOVEHDMG - don't damage vehicles upon impact with this terrain

Terrain entity
It will stretch to the full height of the brush

numPatches - integer number of patches to split the terrain brush into (default 200)
terxels - integer number of terxels on a patch side (default 4) (2 <= count <= 8)
seed - integer seed for random terrain generation (default 0)
textureScale - float scale of texture (default 0.005)
heightmap - name of heightmap data image to use, located in heightmaps/*.png. (must be PNG format)
terrainDef - defines how the game textures the terrain (file is base/ext_data/rmg/*.terrain - default is grassyhills)
instanceDef - defines which bsp instances appear
miscentDef - defines which client models spawn on the terrain (file is base/ext_data/rmg/*.miscents)
densityMap - how dense the client models are packed

*/
void AddSpawnField(const char* field, const char* value);
#define MAX_INSTANCE_TYPES		16

void SP_terrain(gentity_t* ent)
{
	G_FreeEntity(ent);
}

//rww - Called by skyportal entities. This will check through entities and flag them
//as portal ents if they are in the same pvs as a skyportal entity and pass
//a direct point trace check between origins. I really wanted to use an eFlag for
//flagging portal entities, but too many entities like to reset their eFlags.
//Note that this was not part of the original wolf sky portal stuff.
void G_PortalifyEntities(gentity_t* ent)
{
	int i = 0;

	while (i < MAX_GENTITIES)
	{
		gentity_t* scan = &g_entities[i];

		if (scan && scan->inuse && scan->s.number != ent->s.number && trap->InPVS(ent->s.origin, scan->r.currentOrigin))
		{
			trace_t tr = { 0 };

			trap->Trace(&tr, ent->s.origin, vec3_origin, vec3_origin, scan->r.currentOrigin, ent->s.number,
				CONTENTS_SOLID, qfalse, 0, 0);

			if (tr.fraction == 1.0 || tr.entityNum == scan->s.number && tr.entityNum != ENTITYNUM_NONE && tr.entityNum
				!= ENTITYNUM_WORLD)
			{
				if (!scan->client || scan->s.eType == ET_NPC)
				{
					//making a client a portal entity would be bad.
					scan->s.isPortalEnt = qtrue; //he's flagged now
				}
			}
		}

		i++;
	}

	ent->think = G_FreeEntity;
	//the portal entity is no longer needed because its information is stored in a config string.
	ent->nextthink = level.time;
}

/*QUAKED misc_skyportal_orient (.6 .7 .7) (-8 -8 0) (8 8 16)
point from which to orient the sky portal cam in relation
to the regular view position.

"modelscale"			the scale at which to scale positions
*/
void SP_misc_skyportal_orient(gentity_t* ent)
{
	G_FreeEntity(ent);
}

/*QUAKED misc_skyportal (.6 .7 .7) (-8 -8 0) (8 8 16)
"fov" for the skybox default is 80
To have the portal sky fogged, enter any of the following values:
"onlyfoghere" if non-0 allows you to set a global fog, but will only use that fog within this sky portal.

Also note that entities in the same PVS and visible (via point trace) from this
object will be flagged as portal entities. This means they will be sent and
updated from the server for every client every update regardless of where
they are, and they will essentially be added to the scene twice if the client
is in the same PVS as them (only once otherwise, but still once no matter
where the client is). In other words, don't go overboard with it or everything
will explode.
*/
void SP_misc_skyportal(gentity_t* ent)
{
	char* fov = NULL;
	vec3_t fogv = { 0 }; //----(SA)
	int fogn = 0; //----(SA)
	int fogf = 0; //----(SA)
	int isfog = 0; // (SA)

	G_SpawnString("fov", "80", &fov);
	const float fov_x = atof(fov);

	isfog += G_SpawnVector("fogcolor", "0 0 0", fogv);
	isfog += G_SpawnInt("fognear", "0", &fogn);
	isfog += G_SpawnInt("fogfar", "300", &fogf);

	trap->SetConfigstring(CS_SKYBOXORG, va("%.2f %.2f %.2f %.1f %i %.2f %.2f %.2f %i %i", ent->s.origin[0],
		ent->s.origin[1], ent->s.origin[2], fov_x, isfog, fogv[0], fogv[1], fogv[2],
		fogn, fogf));

	ent->think = G_PortalifyEntities;
	ent->nextthink = level.time + 1050; //give it some time first so that all other entities are spawned.
}

//HOLOCRON STUFF

/*
================
HolocronRespawn

Restore the holocron’s visible model after being picked up.
Vanilla JKA stores holocron modelIndex as (count - 128).
================
*/
static void HolocronRespawn(gentity_t* self)
{
	if (!self)
	{
		trap->Print("HolocronRespawn: NULL self\n");
		return;
	}

	// Restore the encoded holocron model index
	self->s.modelIndex = self->count - 128;
}

/*
================
HolocronPopOut

Apply a random velocity burst when a holocron pops out of a player.
This is vanilla behavior, preserved exactly.
================
*/
static void HolocronPopOut(gentity_t* self)
{
	if (!self)
	{
		trap->Print("HolocronPopOut: NULL self\n");
		return;
	}

	// Random X burst
	if (Q_irand(1, 10) < 5)
	{
		self->s.pos.trDelta[0] = 150 + Q_irand(1, 100);
	}
	else
	{
		self->s.pos.trDelta[0] = -150 - Q_irand(1, 100);
	}

	// Random Y burst
	if (Q_irand(1, 10) < 5)
	{
		self->s.pos.trDelta[1] = 150 + Q_irand(1, 100);
	}
	else
	{
		self->s.pos.trDelta[1] = -150 - Q_irand(1, 100);
	}

	// Always upward Z burst
	self->s.pos.trDelta[2] = 150 + Q_irand(1, 100);
}

/*
================
HolocronTouch

Main holocron pickup logic.
Supports:
- Full vanilla GT_HOLOCRON behavior
- Temporary holocron powers in all other gametypes
- Admin holocron system
================
*/
static void HolocronTouch(gentity_t* self, gentity_t* other, const trace_t* trace)
{
	int i = 0;
	int othercarrying = 0;
	float time_lowest = 0.0f;
	int index_lowest = -1;

	if (trace)
	{
		self->s.groundEntityNum = trace->entityNum;
	}

	// Must be a living player
	if (!other || !other->client || other->health < 1)
	{
		return;
	}

	// If modelIndex is zero, holocron is "inactive" (already picked up)
	if (self->s.modelIndex == 0)
	{
		return;
	}

	// Already carried by someone
	if (self->enemy)
	{
		return;
	}

	// Player already has this holocron
	if (other->client->ps.holocronsCarried[self->count])
	{
		return;
	}

	// Touch cooldown
	if (other->client->ps.holocronCantTouch == self->s.number &&
		other->client->ps.holocronCantTouchTime > level.time)
	{
		return;
	}

	/*
	============================================================
	CUSTOM RULES FOR NON-HOLOCRON GAMETYPES
	============================================================
	*/
	if (level.gametype != GT_HOLOCRON)
	{
		// Global cooldown
		if (other->client->ps.holocronGlobalCooldown > level.time)
		{
			return;
		}

		// Max carry = 1 (gift mode)
		if (othercarrying >= 1)
		{
			return;
		}
	}

	/*
	============================================================
	Count how many holocrons the player is carrying
	============================================================
	*/
	for (i = 0; i < NUM_FORCE_POWERS; i++)
	{
		if (other->client->ps.holocronsCarried[i])
		{
			othercarrying++;

			if (index_lowest == -1 ||
				other->client->ps.holocronsCarried[i] < time_lowest)
			{
				index_lowest = i;
				time_lowest = other->client->ps.holocronsCarried[i];
			}
		}
	}

	/*
	============================================================
	Auto-select the new force power if appropriate
	============================================================
	*/
	if (!(other->client->ps.fd.forcePowersActive &
		(1 << other->client->ps.fd.forcePowerSelected)))
	{
		if (self->count != FP_SABER_OFFENSE &&
			self->count != FP_SABER_DEFENSE &&
			self->count != FP_SABERTHROW &&
			self->count != FP_LEVITATION)
		{
			other->client->ps.fd.forcePowerSelected = self->count;
		}
	}

	/*
	============================================================
	Enforce g_maxHolocronCarry / g_maxHolocronGift
	============================================================
	*/
	if (level.gametype == GT_HOLOCRON)
	{
		if (g_maxHolocronCarry.integer &&
			othercarrying >= g_maxHolocronCarry.integer &&
			index_lowest != -1)
		{
			other->client->ps.holocronsCarried[index_lowest] = 0;
		}
	}
	else
	{
		if (g_maxHolocronGift.integer &&
			othercarrying >= g_maxHolocronGift.integer &&
			index_lowest != -1)
		{
			other->client->ps.holocronsCarried[index_lowest] = 0;
		}
	}

	/*
	============================================================
	Pickup event
	============================================================
	*/
	G_AddEvent(other, EV_ITEM_PICKUP, self->s.number);

	// Mark holocron as carried (timestamp)
	other->client->ps.holocronsCarried[self->count] = level.time;

	/*
	============================================================
	CUSTOM RULES FOR NON-HOLOCRON GAMETYPES
	============================================================
	*/
	if (level.gametype != GT_HOLOCRON)
	{
		int durationMs = g_holocronDuration.integer * 1000;

		// Mark this power as holocron-granted
		other->client->ps.holocronBits |= (1 << self->count);

		// Grant temporary force power
		other->client->ps.fd.forcePowersKnown |= (1 << self->count);
		other->client->ps.fd.forcePowerLevel[self->count] = FORCE_LEVEL_3;

		// Set expiration timer
		other->client->ps.holocronExpireTime = level.time + durationMs;
	}

	/*
	============================================================
	Finalize pickup
	============================================================
	*/
	self->s.modelIndex = 0;   // hide holocron
	self->enemy = other;      // mark carrier

	if (level.gametype == GT_HOLOCRON)
	{
		self->pos2[0] = 1;        // respawn flag
		self->pos2[1] = level.time + HOLOCRON_RESPAWN_TIME;
	}
	else
	{
		self->pos2[0] = 0;
		self->pos2[1] = 0;
	}
}

/*
================
HolocronThink

Per-frame holocron logic.

- In non-holocron gametypes:
	* Handles temporary holocron power expiration
	* Pops the holocron out of the player
	* Applies global cooldown
	* Auto-deletes holocron after 2 minutes if untouched

- In GT_HOLOCRON:
	* Preserves full vanilla behavior (death, drop, respawn)
================
*/
void HolocronThink(gentity_t* ent)
{
	if (!ent)
	{
		trap->Print("HolocronThink: NULL ent\n");
		return;
	}

	/*
	============================================================
	AUTO-DELETE (NON-HOLOCRON GAMETYPES ONLY)
	============================================================
	*/
	if (level.gametype != GT_HOLOCRON && ent->enemy == NULL)
	{
		const int lifetime = 60000; // 2 minutes

		if (ent->genericValue1 > 0 &&
			(level.time - ent->genericValue1) >= lifetime)
		{
			ent->inuse = qfalse;
			trap->UnlinkEntity((sharedEntity_t*)ent);
			return;
		}
	}

	/*
	============================================================
	NON-HOLOCRON GAMETYPES — TEMPORARY POWER EXPIRE LOGIC
	============================================================
	*/
	if (level.gametype != GT_HOLOCRON &&
		ent->enemy &&
		ent->enemy->client)
	{
		gclient_t* cl = ent->enemy->client;

		if (cl->ps.holocronExpireTime > 0 &&
			cl->ps.holocronExpireTime < level.time)
		{
			const int fp = ent->count;

			/*
			--------------------------------------------------------
			FORCEFULLY CLEAR ALL TRACES OF THIS POWER
			(Prevents Grip/Lightning/Rage from reattaching)
			--------------------------------------------------------
			*/

			// Stop any active channel
			if (cl->ps.fd.forcePowersActive & (1 << fp))
			{
				WP_ForcePowerStop(ent->enemy, fp);
			}

			// Hard clear all power state
			cl->ps.fd.forcePowersActive &= ~(1 << fp);
			cl->ps.fd.forcePowersKnown &= ~(1 << fp);
			cl->ps.fd.forcePowerLevel[fp] = FORCE_LEVEL_0;

			// Clear holocron flags
			cl->ps.holocronBits &= ~(1 << fp);
			cl->ps.holocronsCarried[fp] = 0;

			// Reset expire time so it cannot re-trigger
			cl->ps.holocronExpireTime = 0;

			/*
			--------------------------------------------------------
			POP OUT HOLOCRON
			--------------------------------------------------------
			*/
			HolocronRespawn(ent);

			VectorCopy(cl->ps.origin, ent->s.pos.trBase);
			VectorCopy(cl->ps.origin, ent->s.origin);
			VectorCopy(cl->ps.origin, ent->r.currentOrigin);

			HolocronPopOut(ent);

			// Reset world lifetime timer
			ent->genericValue1 = level.time;

			/*
			--------------------------------------------------------
			APPLY GLOBAL COOLDOWN
			--------------------------------------------------------
			*/
			{
				int cooldownMs = g_holocronCooldown.integer * 1000;
				cl->ps.holocronGlobalCooldown = level.time + cooldownMs;

				gentity_t* te = G_TempEntity(cl->ps.origin, EV_LOCALTIMER);
				te->s.time = level.time;
				te->s.time2 = cooldownMs;
				te->s.owner = cl->ps.clientNum;
			}

			// Detach holocron from player
			ent->enemy = NULL;

			goto justthink;
		}
	}

	/*
	============================================================
	VANILLA GT_HOLOCRON LOGIC
	============================================================
	*/
	if (ent->pos2[0] &&
		(!ent->enemy || !ent->enemy->client || ent->enemy->health < 1))
	{
		if (ent->enemy && ent->enemy->client)
		{
			HolocronRespawn(ent);

			VectorCopy(ent->enemy->client->ps.origin, ent->s.pos.trBase);
			VectorCopy(ent->enemy->client->ps.origin, ent->s.origin);
			VectorCopy(ent->enemy->client->ps.origin, ent->r.currentOrigin);

			HolocronPopOut(ent);
			ent->enemy->client->ps.holocronsCarried[ent->count] = 0;
			ent->enemy = NULL;

			goto justthink;
		}
	}
	else if (ent->pos2[0] &&
		ent->enemy &&
		ent->enemy->client)
	{
		ent->pos2[1] = level.time + HOLOCRON_RESPAWN_TIME;
	}

	if (ent->enemy && ent->enemy->client)
	{
		if (!ent->enemy->client->ps.holocronsCarried[ent->count])
		{
			ent->enemy->client->ps.holocronCantTouch = ent->s.number;
			ent->enemy->client->ps.holocronCantTouchTime = level.time + 5000;

			HolocronRespawn(ent);

			VectorCopy(ent->enemy->client->ps.origin, ent->s.pos.trBase);
			VectorCopy(ent->enemy->client->ps.origin, ent->s.origin);
			VectorCopy(ent->enemy->client->ps.origin, ent->r.currentOrigin);

			HolocronPopOut(ent);
			ent->enemy = NULL;

			goto justthink;
		}

		if (!ent->enemy->inuse ||
			(ent->enemy->client &&
				ent->enemy->client->ps.fallingToDeath))
		{
			if (ent->enemy->inuse && ent->enemy->client)
			{
				ent->enemy->client->ps.holocronBits &= ~(1 << ent->count);
				ent->enemy->client->ps.holocronsCarried[ent->count] = 0;
			}

			ent->enemy = NULL;
			HolocronRespawn(ent);

			VectorCopy(ent->s.origin2, ent->s.pos.trBase);
			VectorCopy(ent->s.origin2, ent->s.origin);
			VectorCopy(ent->s.origin2, ent->r.currentOrigin);

			ent->s.pos.trTime = level.time;
			ent->pos2[0] = 0;

			trap->LinkEntity((sharedEntity_t*)ent);

			goto justthink;
		}
	}

	/*
	============================================================
	GT_HOLOCRON RESPAWN TIMER
	============================================================
	*/
	if (level.gametype == GT_HOLOCRON)
	{
		if (ent->pos2[0] &&
			ent->pos2[1] < level.time)
		{
			VectorCopy(ent->s.origin2, ent->s.pos.trBase);
			VectorCopy(ent->s.origin2, ent->s.origin);
			VectorCopy(ent->s.origin2, ent->r.currentOrigin);

			ent->s.pos.trTime = level.time;
			ent->pos2[0] = 0;

			trap->LinkEntity((sharedEntity_t*)ent);
		}
	}

justthink:
	ent->nextthink = level.time + 50;

	if (ent->s.pos.trDelta[0] ||
		ent->s.pos.trDelta[1] ||
		ent->s.pos.trDelta[2])
	{
		G_RunObject(ent);
	}
}

/*
================
SP_misc_holocron

Canonical initializer for holocron entities.

Rules:
- Admins may spawn holocrons in ANY gametype.
- Normal players may only spawn holocrons in GT_HOLOCRON.
- Saber-only restrictions still apply.
- Initializes physics, bounding box, modelIndex, origin2, think/touch.
================
*/
void SP_misc_holocron(gentity_t* ent)
{
	vec3_t dest = { 0 };
	trace_t tr = { 0 };

	if (!ent)
	{
		trap->Print("SP_misc_holocron: NULL ent\n");
		return;
	}

	/*
	============================================================
	Admin override: allow holocrons in ANY gametype
	============================================================
	*/
	qboolean isAdmin = qfalse;
	if (ent->activator &&
		(ent->activator->r.svFlags & SVF_ADMIN))
	{
		isAdmin = qtrue;
	}

	/*
	============================================================
	Normal players: only allowed in GT_HOLOCRON
	============================================================
	*/
	if (level.gametype != GT_HOLOCRON && isAdmin == qfalse)
	{
		G_FreeEntity(ent);
		return;
	}

	/*
	============================================================
	Saber-only restrictions
	============================================================
	*/
	if (HasSetSaberOnly())
	{
		if (ent->count == FP_SABER_OFFENSE ||
			ent->count == FP_SABER_DEFENSE ||
			ent->count == FP_SABERTHROW)
		{
			G_FreeEntity(ent);
			return;
		}
	}

	/*
	============================================================
	Basic setup
	============================================================
	*/
	ent->s.isJediMaster = qtrue;

	VectorSet(ent->r.mins, -8, -8, -8);
	VectorSet(ent->r.maxs, 8, 8, 8);

	/*
	============================================================
	Drop holocron to the floor
	============================================================
	*/
	ent->s.origin[2] += 0.1f;
	ent->r.maxs[2] -= 0.1f;

	VectorSet(dest,
		ent->s.origin[0],
		ent->s.origin[1],
		ent->s.origin[2] - 4096);

	trap->Trace(&tr,
		ent->s.origin,
		ent->r.mins,
		ent->r.maxs,
		dest,
		ent->s.number,
		MASK_SOLID,
		qfalse,
		0,
		0);

	if (tr.startsolid)
	{
		trap->Print("SP_misc_holocron: startsolid at %s\n",
			vtos(ent->s.origin));
		G_FreeEntity(ent);
		return;
	}

	ent->r.maxs[2] += 0.1f;

	G_SetOrigin(ent, tr.endpos);

	/*
	============================================================
	Clamp holocron type
	============================================================
	*/
	if (ent->count < 0)
	{
		ent->count = 0;
	}
	else if (ent->count >= NUM_FORCE_POWERS)
	{
		ent->count = NUM_FORCE_POWERS - 1;
	}

	/*
	============================================================
	Holocron entity setup
	============================================================
	*/
	ent->enemy = NULL;
	ent->flags = FL_BOUNCE_HALF;

	ent->s.modelIndex = ent->count - 128;   // vanilla holocron encoding
	ent->s.eType = ET_HOLOCRON;

	ent->s.pos.trType = TR_GRAVITY;
	ent->s.pos.trTime = level.time;

	ent->r.contents = CONTENTS_TRIGGER;
	ent->clipmask = MASK_SOLID;

	/*
	============================================================
	Holocron color coding (vanilla)
	============================================================
	*/
	ent->s.trickedentindex4 = ent->count;

	if (force_power_dark_light[ent->count] == FORCE_DARKSIDE)
	{
		ent->s.trickedentindex3 = 1;
	}
	else if (force_power_dark_light[ent->count] == FORCE_LIGHTSIDE)
	{
		ent->s.trickedentindex3 = 2;
	}
	else
	{
		ent->s.trickedentindex3 = 3;
	}

	ent->physicsObject = qtrue;

	/*
	============================================================
	Remember spawn spot for respawn logic
	============================================================
	*/
	VectorCopy(ent->s.pos.trBase, ent->s.origin2);

	/*
	============================================================
	Touch + Think
	============================================================
	*/
	ent->touch = HolocronTouch;

	trap->LinkEntity((sharedEntity_t*)ent);

	ent->think = HolocronThink;
	ent->nextthink = level.time + 50;

	/*
	============================================================
	Auto-delete timer for non-holocron gametypes
	============================================================
	*/
	if (level.gametype != GT_HOLOCRON)
	{
		ent->genericValue1 = level.time;
	}
	else
	{
		ent->genericValue1 = 0;
	}
}

/*
================
HolocronInit

Canonical initializer for all holocron entities.
================
*/
static void HolocronInit(gentity_t* ent)
{
	if (!ent)
	{
		trap->Print("HolocronInit: NULL ent\n");
		return;
	}

	// Debug print instead of assert
	trap->Print("HolocronInit: Initializing holocron entity\n");

	// Use the canonical initializer
	SP_misc_holocron(ent);
}

/*
================
SP_Holocron

Spawn function for mapper-placed holocrons.
Simply forwards to HolocronInit().
================
*/
void SP_Holocron(gentity_t* ent)
{
	if (!ent)
	{
		trap->Print("SP_Holocron: NULL ent\n");
		return;
	}

	trap->Print("SP_Holocron: Spawning holocron entity\n");

	HolocronInit(ent);
}

qboolean holocrons_loaded = qfalse;
int number_of_holocronpositions = 0;

static holocrons_t holocrons[MAX_HOLOCRON_POSITIONS];

/*
================
Init_Holocron_Table

Clears the holocron position table.
================
*/
static void Init_Holocron_Table(void)
{
	memset(holocrons, 0, sizeof(holocrons));
	number_of_holocronpositions = 0;
	holocrons_loaded = qfalse;
}

/*
================
Holocron_Add

Adds a holocron spawn position in front of the player.

Rules:
- Admins may add holocrons in ANY gametype.
- Normal players may only add holocrons in GT_HOLOCRON.
- Maximum holocron positions enforced.
================
*/
extern void NPC_SetAnim(gentity_t* ent, int setAnimParts, int anim, int setAnimFlags);

void Holocron_Add(gentity_t* ent, const char* typeName)
{
	if (!ent)
	{
		if (g_debugHolocron.integer)
		{
			Com_Printf("Holocron_Add: NULL ent\n");
		}
		return;
	}

	/*
	============================================================
	Fallback: if UI didn't set a holocron, default to Push
	============================================================
	*/
	if (!typeName || !typeName[0])
	{
		typeName = "Push";
	}

	/*
	============================================================
	Admin check
	============================================================
	*/
	qboolean isAdmin = ((ent->r.svFlags & SVF_ADMIN) != 0) ? qtrue : qfalse;

	// Only admins can spawn holocrons in non-holocron gametypes
	if (!isAdmin && level.gametype != GT_HOLOCRON)
	{
		if (g_debugHolocron.integer)
		{
			Com_Printf("Holocron_Add: Not allowed in this gametype.\n");
		}
		return;
	}

	/*
	============================================================
	Enforce maximum holocron positions
	============================================================
	*/
	if (number_of_holocronpositions >= MAX_HOLOCRON_POSITIONS)
	{
		if (g_debugHolocron.integer)
		{
			Com_Printf("^3Warning: ^5Maximum holocron positions (%i) reached.\n",
				MAX_HOLOCRON_POSITIONS);
		}
		return;
	}

	/*
	============================================================
	Compute spawn position in front of the player
	============================================================
	*/
	vec3_t forward = { 0 };
	vec3_t spawnPos = { 0.0f, 0.0f, 0.0f };

	AngleVectors(ent->client->ps.viewangles, forward, NULL, NULL);

	const float distance = 128.0f;

	spawnPos[0] = ent->r.currentOrigin[0] + forward[0] * distance;
	spawnPos[1] = ent->r.currentOrigin[1] + forward[1] * distance;
	spawnPos[2] = ent->r.currentOrigin[2] + forward[2] * distance;

	// Always spawn holocrons above ground so they fall naturally
	spawnPos[2] += 128.0f;

	/*
	============================================================
	Map name → force power index
	============================================================
	*/
	int holocronType = -1;

	if (!Q_stricmp(typeName, "Push"))          holocronType = FP_PUSH;
	else if (!Q_stricmp(typeName, "Pull"))     holocronType = FP_PULL;
	else if (!Q_stricmp(typeName, "Speed"))    holocronType = FP_SPEED;
	else if (!Q_stricmp(typeName, "Grip"))     holocronType = FP_GRIP;
	else if (!Q_stricmp(typeName, "Lightning"))holocronType = FP_LIGHTNING;
	else if (!Q_stricmp(typeName, "Rage"))     holocronType = FP_RAGE;
	else if (!Q_stricmp(typeName, "Protect"))  holocronType = FP_PROTECT;
	else if (!Q_stricmp(typeName, "Absorb"))   holocronType = FP_ABSORB;
	else if (!Q_stricmp(typeName, "Heal"))     holocronType = FP_HEAL;
	else if (!Q_stricmp(typeName, "Sight"))    holocronType = FP_SEE;

	if (holocronType < 0 || holocronType >= NUM_FORCE_POWERS)
	{
		if (g_debugHolocron.integer)
		{
			Com_Printf("Holocron_Add: Unknown holocron type '%s'\n", typeName);
		}
		return;
	}

	/*
	============================================================
	Store position in the holocron list
	============================================================
	*/
	VectorCopy(spawnPos, holocrons[number_of_holocronpositions].origin);
	holocrons[number_of_holocronpositions].type = holocronType;
	holocrons[number_of_holocronpositions].inuse = qtrue;

	/*
	============================================================
	Create the actual world entity
	============================================================
	*/
	gentity_t* hc = Create_Holocron(ent, holocronType, spawnPos);

	// Create_Holocron already sets genericValue1 for auto-delete

	/*
	============================================================
	Play admin animation (if not spectating or following)
	============================================================
	*/
	if (ent->client->ps.pm_type != PM_SPECTATOR &&
		!(ent->client->ps.pm_flags & PMF_FOLLOW))
	{
		NPC_SetAnim(ent, SETANIM_TORSO, BOTH_BUTTON2,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}

	/*
	============================================================
	Debug print
	============================================================
	*/
	if (g_debugHolocron.integer)
	{
		Com_Printf("^5Holocron %i added and spawned at %f %f %f (type %i, %s)\n",
			number_of_holocronpositions,
			spawnPos[0], spawnPos[1], spawnPos[2],
			holocronType, typeName);
	}

	number_of_holocronpositions++;
}

/*
================
Holocron_Loadpositions

Loads holocron spawn positions from disk.

Format:
	<count> x1 y1 z1 x2 y2 z2 ...

Rules:
- Minimum count is 19 (vanilla JKA quirk preserved).
- Maximum count is MAX_HOLOCRON_POSITIONS.
================
*/
void Holocron_Loadpositions(void)
{
	char loadPath[MAX_QPATH] = { 0 };
	fileHandle_t f = 0;
	int len = 0;
	char* buf = NULL;
	int count = 0;

	// Always start clean
	Init_Holocron_Table();

	Com_sprintf(loadPath, sizeof(loadPath),
		"Account/holocron_positions/%s.hpf",
		level.rawmapname);

	len = trap->FS_Open(loadPath, &f, FS_READ);
	if (!f)
	{
		Com_Printf("^3Holocron load failed: file not found (%s)\n", loadPath);
		return;
	}

	if (len <= 0)
	{
		Com_Printf("^3Holocron load failed: empty file\n");
		trap->FS_Close(f);
		return;
	}

	buf = BG_TempAlloc(len + 1);
	if (!buf)
	{
		Com_Printf("^3Holocron load failed: allocation error\n");
		trap->FS_Close(f);
		return;
	}

	trap->FS_Read(buf, len, f);
	trap->FS_Close(f);
	buf[len] = '\0';

	/*
	============================================================
	Parse count
	============================================================
	*/
	char* token = strtok(buf, " ");
	if (!token)
	{
		Com_Printf("^3Holocron load failed: invalid format\n");
		BG_TempFree(len + 1);
		return;
	}

	number_of_holocronpositions = atoi(token);

	// Preserve vanilla rule: must be > 18
	if (number_of_holocronpositions <= 0 ||
		number_of_holocronpositions > MAX_HOLOCRON_POSITIONS)
	{
		Com_Printf("^3Holocron load failed: invalid count %i\n",
			number_of_holocronpositions);
		BG_TempFree(len + 1);
		return;
	}

	/*
	============================================================
	Parse positions
	============================================================
	*/
	for (count = 0; count < number_of_holocronpositions; count++)
	{
		char* x = strtok(NULL, " ");
		char* y = strtok(NULL, " ");
		char* z = strtok(NULL, " ");

		if (!x || !y || !z)
		{
			Com_Printf("^3Holocron load failed: insufficient coordinates\n");
			BG_TempFree(len + 1);
			return;
		}

		holocrons[count].origin[0] = (float)atof(x);
		holocrons[count].origin[1] = (float)atof(y);
		holocrons[count].origin[2] = (float)atof(z);

		holocrons[count].inuse = qfalse;
		holocrons[count].type = HC_RANDOM;
	}

	BG_TempFree(len + 1);

	holocrons_loaded = qtrue;

	Com_Printf("^5Holocron positions loaded: %i\n",
		number_of_holocronpositions);
}

/*
================
Holocron_Savepositions

Saves holocron spawn positions to disk.

Format:
	<count> x1 y1 z1 x2 y2 z2 ...

Notes:
- Only saves positions currently stored in the holocrons[] table.
- Does not modify holocrons_loaded.
================
*/
void Holocron_Savepositions(void)
{
	fileHandle_t f = 0;
	char savePath[MAX_QPATH] = { 0 };
	int i = 0;

	Com_sprintf(savePath, sizeof(savePath),
		"Account/holocron_positions/%s.hpf",
		level.rawmapname);

	trap->FS_Open(savePath, &f, FS_WRITE);
	if (!f)
	{
		Com_Printf("Holocron_Savepositions: failed to open %s\n", savePath);
		return;
	}

	/*
	============================================================
	Write count
	============================================================
	*/
	{
		char line[MAX_INFO_STRING] = { 0 };
		Com_sprintf(line, sizeof(line), "%i ", number_of_holocronpositions);
		trap->FS_Write(line, strlen(line), f);
	}

	/*
	============================================================
	Write positions
	============================================================
	*/
	for (i = 0; i < number_of_holocronpositions; i++)
	{
		char line[MAX_INFO_STRING] = { 0 };

		// Write with consistent float formatting
		Com_sprintf(line, sizeof(line), "%.3f %.3f %.3f ",
			holocrons[i].origin[0],
			holocrons[i].origin[1],
			holocrons[i].origin[2]);

		trap->FS_Write(line, strlen(line), f);
	}

	trap->FS_Close(f);

	Com_Printf("^5Saved %i holocron positions to %s\n",
		number_of_holocronpositions, savePath);
}

/*
================
Create_Holocron

Spawns a holocron entity at the given point.

- 'owner'  = the entity that created it (admin or NULL)
- 'type'   = the force power index
- 'origin' = world position

This function sets basic fields and then delegates
to SP_misc_holocron(), which performs full initialization.
================
*/
gentity_t* Create_Holocron(gentity_t* owner, int type, const vec3_t origin)
{
	gentity_t* ent = G_Spawn();

	if (!ent)
	{
		Com_Printf("Create_Holocron: Failed to spawn holocron entity\n");
		return NULL;
	}

	/*
	============================================================
	Set initial spawn position BEFORE calling SP_misc_holocron
	============================================================
	*/
	VectorCopy(origin, ent->s.origin);
	VectorCopy(origin, ent->r.currentOrigin);
	VectorCopy(origin, ent->s.pos.trBase);

	ent->classname = "holocron";
	ent->count = type;   // force power index

	/*
	============================================================
	CRITICAL: Pass spawner so SP_misc_holocron can detect admin
	============================================================
	*/
	ent->activator = owner;

	/*
	============================================================
	Canonical initializer (physics, bbox, modelIndex, touch, think)
	============================================================
	*/
	SP_misc_holocron(ent);

	/*
	============================================================
	Start lifetime timer for auto-delete in non-holocron gametypes
	============================================================
	*/
	if (level.gametype != GT_HOLOCRON)
	{
		ent->genericValue1 = level.time;
	}
	else
	{
		ent->genericValue1 = 0;
	}

	return ent;
}

/*
================
Create_Holocrons

Spawns holocrons at the positions loaded from disk.

Rules:
- Loads holocron positions from the .hpf file.
- Spawns one holocron for each holocron type.
- Team holocrons (heal/force) are disabled outside team modes.
- Ensures each holocron uses a unique spawn position.
================
*/
void Create_Holocrons(void)
{
	int type = 0;

	// Reset table and load saved positions
	Init_Holocron_Table();
	Holocron_Loadpositions();

	if (holocrons_loaded != qtrue)
	{
		return;
	}

	for (type = 0; type < NUM_HOLOCRON_TYPES; type++)
	{
		int choice = 0;

		/*
		============================================================
		Skip team holocrons in non-team gametypes
		============================================================
		*/
		if (level.gametype != GT_CTF &&
			level.gametype != GT_CTY &&
			level.gametype != GT_TEAM)
		{
			if (type == HC_TEAM_HEAL ||
				type == HC_TEAM_FORCE)
			{
				continue;
			}
		}

		/*
		============================================================
		Pick an unused holocron position
		============================================================
		*/
		do
		{
			choice = Q_irand(0, number_of_holocronpositions - 1);
		} while (holocrons[choice].inuse == qtrue);

		/*
		============================================================
		Spawn holocron at chosen position
		============================================================
		*/
		Create_Holocron(NULL, type, holocrons[choice].origin);
		holocrons[choice].inuse = qtrue;
	}
}

//end of add holocrons

/*
======================================================================

  SHOOTERS

======================================================================
*/

void Use_Shooter(gentity_t* ent, gentity_t* other, gentity_t* activator)
{
	vec3_t dir = { 0 };
	vec3_t up = { 0 }, right = { 0 };

	// see if we have a target
	if (ent->enemy)
	{
		VectorSubtract(ent->enemy->r.currentOrigin, ent->s.origin, dir);
		VectorNormalize(dir);
	}
	else
	{
		VectorCopy(ent->movedir, dir);
	}

	// randomize a bit
	PerpendicularVector(up, dir);
	CrossProduct(up, dir, right);

	float deg = Q_flrand(-1.0f, 1.0f) * ent->random;
	VectorMA(dir, deg, up, dir);

	deg = Q_flrand(-1.0f, 1.0f) * ent->random;
	VectorMA(dir, deg, right, dir);

	VectorNormalize(dir);

	switch (ent->s.weapon)
	{
	case WP_BLASTER:
		WP_FireBlasterMissile(ent, ent->s.origin, dir, qfalse);
		break;
	default:;
	}

	G_AddEvent(ent, EV_FIRE_WEAPON, 0);
}

static void InitShooter_Finish(gentity_t* ent)
{
	ent->enemy = G_PickTarget(ent->target);
	ent->think = 0;
	ent->nextthink = 0;
}

static void InitShooter(gentity_t* ent, const int weapon)
{
	ent->use = Use_Shooter;
	ent->s.weapon = weapon;

	RegisterItem(BG_FindItemForWeapon(weapon));

	G_SetMovedir(ent->s.angles, ent->movedir);

	if (!ent->random)
	{
		ent->random = 1.0;
	}
	ent->random = sin(M_PI * ent->random / 180);
	// target might be a moving object, so we can't set movedir for it
	if (ent->target)
	{
		ent->think = InitShooter_Finish;
		ent->nextthink = level.time + 500;
	}
	trap->LinkEntity((sharedEntity_t*)ent);
}

/*QUAKED shooter_blaster (1 0 0) (-16 -16 -16) (16 16 16)
Fires at either the target or the current direction.
"random" is the number of degrees of deviance from the taget. (1.0 default)
*/
void SP_shooter_blaster(gentity_t* ent)
{
	InitShooter(ent, WP_BLASTER);
}

static void check_recharge(gentity_t* ent)
{
	if (ent->fly_sound_debounce_time < level.time ||
		!ent->activator ||
		!ent->activator->client ||
		!(ent->activator->client->pers.cmd.buttons & BUTTON_USE))
	{
		if (ent->activator)
		{
			G_Sound(ent, CHAN_AUTO, ent->genericValue7);
		}
		ent->s.loopSound = 0;
		ent->s.loopIsSoundset = qfalse;
		ent->activator = NULL;
		ent->fly_sound_debounce_time = 0;
	}

	if (!ent->activator)
	{
		//don't recharge during use
		if (ent->genericValue8 < level.time)
		{
			if (ent->count < ent->genericValue4)
			{
				ent->count++;
			}
			ent->genericValue8 = level.time + ent->genericValue5;
		}
	}
	ent->s.health = ent->count; //the "health bar" is gonna be how full we are
	ent->nextthink = level.time;
}

/*
================
EnergyShieldStationSettings
================
*/
static void EnergyShieldStationSettings(gentity_t* ent)
{
	G_SpawnInt("count", "200", &ent->count);

	G_SpawnInt("chargerate", "0", &ent->genericValue5);

	if (!ent->genericValue5)
	{
		ent->genericValue5 = STATION_RECHARGE_TIME;
	}
}

// Stations (shield, ammo, health) and several players at once (DH 2026-12-13).
// The 100 ms between two portions - and the pause after "he is full" - were the station's own clock (setTime): whoever's
// use came first in a server frame got every portion, and a full player who kept USE held shut the station for the
// others. Each user has his own clock now; the station's is left for "ran dry".
static int s_stationUserTime[MAX_GENTITIES];
static int s_stationUserLevel = -1;

static qboolean G_StationUserDue(const gentity_t* user)
{
	if (s_stationUserLevel != level.startTime)
	{
		// a new map: the old clocks mean nothing
		memset(s_stationUserTime, 0, sizeof s_stationUserTime);
		s_stationUserLevel = level.startTime;
	}
	return s_stationUserTime[user->s.number] < level.time ? qtrue : qfalse;
}

static void G_StationUserWait(const gentity_t* user, const int msec)
{
	s_stationUserTime[user->s.number] = level.time + msec;
}

// someone else is drawing from this station right now (his last portion is less than half a second old): its sound
// and its clock are his
static qboolean G_StationBusyWithAnother(const gentity_t* self, const gentity_t* user)
{
	return self->activator && self->activator != user && self->fly_sound_debounce_time >= level.time ? qtrue : qfalse;
}

/*
================
shield_power_converter_use
================
*/
void shield_power_converter_use(gentity_t* self, const gentity_t* other, gentity_t* activator)
{
	int stop = 1;
	qboolean ranDry = qfalse;

	if (!activator || !activator->client)
	{
		return;
	}
	if (!G_StationUserDue(activator))
	{
		return;
	}

	if (level.gametype == GT_SIEGE
		&& other
		&& other->client
		&& other->client->siegeClass)
	{
		if (!bgSiegeClasses[other->client->siegeClass].maxarmor)
		{
			//can't use it!
			G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/interface/shieldcon_empty"));
			return;
		}
	}

	if (self->setTime < level.time)
	{
		int maxArmor = 0;
		if (!self->s.loopSound)
		{
			self->s.loopSound = G_SoundIndex("sound/interface/shieldcon_run");
			self->s.loopIsSoundset = qfalse;
		}
		G_StationUserWait(activator, 100); // (was the station's one clock, setTime: a second player at it got nothing)

		if (level.gametype == GT_SIEGE
			&& other
			&& other->client
			&& other->client->siegeClass != -1)
		{
			maxArmor = bgSiegeClasses[other->client->siegeClass].maxarmor;
		}
		else
		{
			maxArmor = activator->client->ps.stats[STAT_MAX_HEALTH];
		}
		const int dif = maxArmor - activator->client->ps.stats[STAT_ARMOR];

		if (dif > 0) // Already at full armor?
		{
			int add = 0;
			if (dif > MAX_AMMO_GIVE)
			{
				add = MAX_AMMO_GIVE;
			}
			else
			{
				add = dif;
			}

			if (self->count < add)
			{
				add = self->count;
				G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/interface/shieldcon_run.wav"));
			}

			if (!self->genericValue12)
			{
				self->count -= add;
			}
			if (self->count <= 0)
			{
				ranDry = qtrue;
			}
			stop = 0;

			self->fly_sound_debounce_time = level.time + 500;
			self->activator = activator;

			activator->client->ps.stats[STAT_ARMOR] += add;
		}
	}

	// (he is full while someone else still draws: the station's sound goes on for the other)
	if ((stop || self->count <= 0) && (ranDry || !G_StationBusyWithAnother(self, activator)))
	{
		if (self->s.loopSound && ranDry)
		{
			if (self->count <= 0)
			{
				G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/interface/shieldcon_empty.mp3"));
			}
			else
			{
				G_Sound(self, CHAN_AUTO, self->genericValue7);
			}
		}
		self->s.loopSound = 0;
		self->s.loopIsSoundset = qfalse;
		if (ranDry)
		{
			self->setTime = level.time + self->genericValue5 + 100;
		}
	}

	if (activator->client->ps.stats[STAT_ARMOR] > 0)
	{
		activator->client->ps.powerups[PW_BATTLESUIT] = Q3_INFINITE;
	}
}

static qboolean HasValidWeaponThatUsesAmmo(const gentity_t* ent, const int ammotype)
{
	switch (ammotype)
	{
	case AMMO_BLASTER:
		if (BG_HasWeapon(ent->client->ps.stats, WP_BLASTER))
			return qtrue;
		if (BG_HasWeapon(ent->client->ps.stats, WP_DROIDEKA))
			return qtrue;
		break;
	case AMMO_POWERCELL:
		if (BG_HasWeapon(ent->client->ps.stats, WP_DISRUPTOR))
			return qtrue;
		if (BG_HasWeapon(ent->client->ps.stats, WP_BOWCASTER))
			return qtrue;
		if (BG_HasWeapon(ent->client->ps.stats, WP_DEMP2))
			return qtrue;
		if (BG_HasWeapon(ent->client->ps.stats, WP_NOGHRI_STICK))
			return qtrue;
		if (BG_HasWeapon(ent->client->ps.stats, WP_TUSKEN_RIFLE))
			return qtrue;

		break;
	case AMMO_METAL_BOLTS:
		if (BG_HasWeapon(ent->client->ps.stats, WP_REPEATER))
			return qtrue;
		if (BG_HasWeapon(ent->client->ps.stats, WP_Z6_ROTARY_CANNON))
			return qtrue;
		if (BG_HasWeapon(ent->client->ps.stats, WP_FLECHETTE))
			return qtrue;
		if (BG_HasWeapon(ent->client->ps.stats, WP_CONCUSSION))
			return qtrue;

		break;
	case AMMO_ROCKETS:
		if (BG_HasWeapon(ent->client->ps.stats, WP_ROCKET_LAUNCHER))
			return qtrue;
		break;
	case AMMO_THERMAL:
		if (BG_HasWeapon(ent->client->ps.stats, WP_THERMAL) ||
			ent->client->ps.ammo[AMMO_THERMAL] > 0)
			return qtrue;
		break;
	case AMMO_TRIPMINE:
		if (BG_HasWeapon(ent->client->ps.stats, WP_TRIP_MINE) ||
			ent->client->ps.ammo[AMMO_TRIPMINE] > 0)
			return qtrue;
		break;
	case AMMO_DETPACK:
		if (BG_HasWeapon(ent->client->ps.stats, WP_DET_PACK) ||
			ent->client->ps.ammo[AMMO_DETPACK] > 0)
			return qtrue;
		break;
	default:
		break;
	}

	return qfalse;
}

//dispense generic ammo
extern void Add_Ammo3(const gentity_t* ent, int weapon, int count, int* stop, qboolean* gaveSome);

//dispense generic ammo
static void ammo_generic_power_converter_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	//int ammoType;
	int stop = 1;
	qboolean tried = qfalse;

	if (!activator || !activator->client)
	{
		return;
	}

	if (!G_StationUserDue(activator))
	{
		return; // his pause after "full" is not over
	}

	const qboolean others = G_StationBusyWithAnother(self, activator);

	if (self->setTime < level.time)
	{
		int add = 0;
		qboolean gaveSome = qfalse;

		if (!self->s.loopSound)
		{
			self->s.loopSound = G_SoundIndex("sound/interface/ammocon_run.wav");
			self->s.loopIsSoundset = qfalse;
		}
		//self->setTime = level.time + 100;
		tried = qtrue;
		if (!others)
		{
			self->fly_sound_debounce_time = level.time + 500;
			self->activator = activator;
		}
		for (int i = AMMO_BLASTER; i < AMMO_MAX; i++)
		{
			if (i == AMMO_EMPLACED) continue; // screw you emplaced

			if (!HasValidWeaponThatUsesAmmo(activator, i)) continue;

			if (activator->client->ps.eFlags & EF_DOUBLE_AMMO)
			{
				add = (double)ammoData[i].max * 2 * 0.05;
			}
			else
			{
				add = ammoData[i].max * 0.05;
			}

			if (add < 1) add = 1;

			Add_Ammo3(activator, i, add, &stop, &gaveSome);

			if (!self->genericValue12 && gaveSome)
			{
				int sub = add * 0.2;
				if (sub < 1)
				{
					sub = 1;
				}
				self->count -= sub;
				if (self->count <= 0)
				{
					self->count = 0;
					//stop = 1;
					break;
				}
			}
		}
	}

	if (stop && self->count > 0 && tried)
	{
		// he is full and the station is not empty: the pause after it is his own, not the station's (it shut the
		// station for everyone) - and while someone else draws, the station's sound goes on for the other
		if (!others)
		{
			if (self->s.loopSound)
			{
				G_Sound(self, CHAN_AUTO, self->genericValue7);
			}
			self->s.loopSound = 0;
			self->s.loopIsSoundset = qfalse;
		}
		G_StationUserWait(activator, self->genericValue5 + 100);
		return;
	}
	if (stop && others)
	{
		return;
	}

	if (stop || self->count <= 0)
	{
		if (self->s.loopSound && self->setTime < level.time)
		{
			if (self->count <= 0)
			{
				G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/interface/ammocon_empty.mp3"));
			}
			else
			{
				G_Sound(self, CHAN_AUTO, self->genericValue7);
			}
		}
		self->s.loopSound = 0;
		self->s.loopIsSoundset = qfalse;
		if (self->setTime < level.time)
		{
			self->setTime = level.time + self->genericValue5 + 100;
		}
	}
}

/*QUAKED misc_ammo_floor_unit (1 0 0) (-16 -16 0) (16 16 40)
model="/models/items/a_pwr_converter.md3"
Gives generic ammo when used

"count" - max charge value (default 200)
"chargerate" - rechage 1 point every this many milliseconds (default 2000)
"nodrain" - don't drain power from station if 1
*/
void SP_misc_ammo_floor_unit(gentity_t* ent)
{
	vec3_t dest = { 0 };
	trace_t tr = { 0 };

	VectorSet(ent->r.mins, -16, -16, 0);
	VectorSet(ent->r.maxs, 16, 16, 40);

	ent->s.origin[2] += 0.1f;
	ent->r.maxs[2] -= 0.1f;

	VectorSet(dest, ent->s.origin[0], ent->s.origin[1], ent->s.origin[2] - 4096);
	trap->Trace(&tr, ent->s.origin, ent->r.mins, ent->r.maxs, dest, ent->s.number, MASK_SOLID, qfalse, 0, 0);
	if (tr.startsolid)
	{
		trap->Print("SP_misc_ammo_floor_unit: misc_ammo_floor_unit startsolid at %s\n", vtos(ent->s.origin));
		G_FreeEntity(ent);
		return;
	}

	//add the 0.1 back after the trace
	ent->r.maxs[2] += 0.1f;

	// allow to ride movers
	ent->s.groundEntityNum = tr.entityNum;

	G_SetOrigin(ent, tr.endpos);

	if (!ent->health)
	{
		ent->health = 60;
	}

	if (!ent->model || !ent->model[0])
	{
		ent->model = "/models/items/a_pwr_converter.md3";
	}

	ent->s.modelIndex = G_model_index(ent->model);

	ent->s.eFlags = 0;
	ent->r.svFlags |= SVF_PLAYER_USABLE;
	ent->r.contents = CONTENTS_SOLID;
	ent->clipmask = MASK_SOLID;

	EnergyShieldStationSettings(ent);

	ent->genericValue4 = ent->count; //initial value
	ent->think = check_recharge;

	G_SpawnInt("nodrain", "0", &ent->genericValue12);

	if (!ent->genericValue12)
	{
		ent->s.maxhealth = ent->s.health = ent->count;
	}
	ent->s.shouldtarget = qtrue;
	ent->s.teamowner = 0;
	ent->s.owner = ENTITYNUM_NONE;

	ent->nextthink = level.time + 200; // + STATION_RECHARGE_TIME;

	ent->use = ammo_generic_power_converter_use;

	VectorCopy(ent->s.angles, ent->s.apos.trBase);
	trap->LinkEntity((sharedEntity_t*)ent);

	G_SoundIndex("sound/interface/ammocon_run");
	ent->genericValue7 = G_SoundIndex("sound/interface/ammocon_done");
	G_SoundIndex("sound/interface/ammocon_empty");

	ent->r.svFlags |= SVF_BROADCAST;
	ent->s.eFlags |= EF_RADAROBJECT;
	ent->s.eFlags |= EF_FORCE_VISIBLE;
	ent->s.genericenemyindex = G_IconIndex("gfx/mp/siegeicons/desert/weapon_recharge");
}

/*QUAKED misc_shield_floor_unit (1 0 0) (-16 -16 0) (16 16 40)
model="/models/items/a_shield_converter.md3"
Gives shield energy when used.

"count" - max charge value (default 50)
"chargerate" - rechage 1 point every this many milliseconds (default 3000)
"nodrain" - don't drain power from me
*/
void SP_misc_shield_floor_unit(gentity_t* ent)
{
	vec3_t dest = { 0 };
	trace_t tr = { 0 };

	if (level.gametype != GT_CTF &&
		level.gametype != GT_CTY &&
		level.gametype != GT_SIEGE &&
		level.gametype != GT_SINGLE_PLAYER)
	{
		G_FreeEntity(ent);
		return;
	}

	VectorSet(ent->r.mins, -16, -16, 0);
	VectorSet(ent->r.maxs, 16, 16, 40);

	ent->s.origin[2] += 0.1f;
	ent->r.maxs[2] -= 0.1f;

	VectorSet(dest, ent->s.origin[0], ent->s.origin[1], ent->s.origin[2] - 4096);
	trap->Trace(&tr, ent->s.origin, ent->r.mins, ent->r.maxs, dest, ent->s.number, MASK_SOLID, qfalse, 0, 0);
	if (tr.startsolid)
	{
		//trap->Print ("SP_misc_shield_floor_unit: misc_shield_floor_unit startsolid at %s\n", vtos(ent->s.origin));
		G_FreeEntity(ent);
		return;
	}

	//add the 0.1 back after the trace
	ent->r.maxs[2] += 0.1f;

	// allow to ride movers
	ent->s.groundEntityNum = tr.entityNum;

	G_SetOrigin(ent, tr.endpos);

	if (!ent->health)
	{
		ent->health = 60;
	}

	if (!ent->model || !ent->model[0])
	{
		ent->model = "/models/items/a_shield_converter.md3";
	}

	ent->s.modelIndex = G_model_index(ent->model);

	ent->s.eFlags = 0;
	ent->r.svFlags |= SVF_PLAYER_USABLE;
	ent->r.contents = CONTENTS_SOLID;
	ent->clipmask = MASK_SOLID;

	EnergyShieldStationSettings(ent);

	ent->genericValue4 = ent->count; //initial value
	ent->think = check_recharge;

	G_SpawnInt("nodrain", "0", &ent->genericValue12);

	if (!ent->genericValue12)
	{
		ent->s.maxhealth = ent->s.health = ent->count;
	}
	ent->s.shouldtarget = qtrue;
	ent->s.teamowner = 0;
	ent->s.owner = ENTITYNUM_NONE;

	ent->nextthink = level.time + 200; // + STATION_RECHARGE_TIME;

	ent->use = shield_power_converter_use;

	VectorCopy(ent->s.angles, ent->s.apos.trBase);
	trap->LinkEntity((sharedEntity_t*)ent);

	G_SoundIndex("sound/interface/shieldcon_run");
	ent->genericValue7 = G_SoundIndex("sound/interface/shieldcon_done");
	G_SoundIndex("sound/interface/shieldcon_empty");

	ent->r.svFlags |= SVF_BROADCAST;
	ent->s.eFlags |= EF_RADAROBJECT;
	ent->s.eFlags |= EF_FORCE_VISIBLE;
	ent->s.genericenemyindex = G_IconIndex("gfx/mp/siegeicons/desert/shield_recharge");
}

/*QUAKED misc_model_shield_power_converter (1 0 0) (-16 -16 -16) (16 16 16)
model="models/items/psd_big.md3"
Gives shield energy when used.

"count" - the amount of ammo given when used (default 200)
*/
//------------------------------------------------------------
void SP_misc_model_shield_power_converter(gentity_t* ent)
{
	if (!ent->health)
	{
		ent->health = 60;
	}

	VectorSet(ent->r.mins, -16, -16, -16);
	VectorSet(ent->r.maxs, 16, 16, 16);

	if (!ent->model)
		ent->model = "models/items/psd_sm.md3";

	ent->s.modelIndex = G_model_index(ent->model);

	ent->s.eFlags = 0;
	ent->r.svFlags |= SVF_PLAYER_USABLE;
	ent->r.contents = CONTENTS_SOLID;
	ent->clipmask = MASK_SOLID;

	EnergyShieldStationSettings(ent);

	ent->genericValue4 = ent->count; //initial value
	ent->think = check_recharge;

	ent->s.maxhealth = ent->s.health = ent->count;
	ent->s.shouldtarget = qtrue;
	ent->s.teamowner = 0;
	ent->s.owner = ENTITYNUM_NONE;

	ent->nextthink = level.time + 200; // + STATION_RECHARGE_TIME;

	ent->use = shield_power_converter_use;

	G_SetOrigin(ent, ent->s.origin);
	VectorCopy(ent->s.angles, ent->s.apos.trBase);
	trap->LinkEntity((sharedEntity_t*)ent);

	//G_SoundIndex("sound/movers/objects/useshieldstation.wav");

	ent->s.model_index2 = G_model_index("/models/items/psd_big.md3"); // Precache model
}

/*
================
EnergyAmmoShieldStationSettings
================
*/
static void EnergyAmmoStationSettings(gentity_t* ent)
{
	G_SpawnInt("count", "200", &ent->count);
}

/*
================
ammo_power_converter_use
================
*/
void ammo_power_converter_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	//	qboolean	overcharge; // ensiform - not used
	//	int			difBlaster,difPowerCell,difMetalBolts;
	int stop = 1;

	if (!activator || !activator->client)
	{
		return;
	}
	if (!G_StationUserDue(activator))
	{
		return; // his 100 ms between two portions are not over
	}


	if (!G_StationUserDue(activator))
	{
		return; // his 100 ms between two portions are not over
	}

	if (self->setTime < level.time)
	{
		//overcharge = qfalse; // ensiform - not rly used

		if (!self->s.loopSound)
		{
			self->s.loopSound = G_SoundIndex("sound/player/pickupshield.wav");
		}

		self->setTime = level.time + 100;

		if (self->count) // Has it got any power left?
		{
			int add = 0.0f;
			for (int i = AMMO_BLASTER; i < AMMO_MAX; i++)
			{
				if (i == AMMO_EMPLACED) continue; // screw you emplaced

				if (!HasValidWeaponThatUsesAmmo(activator, i)) continue;

				if (activator->client->ps.eFlags & EF_DOUBLE_AMMO)
				{
					add = (double)ammoData[i].max * 2 * 0.1;
				}
				else
				{
					add = ammoData[i].max * 0.1;
				}

				if (add < 1) add = 1;

				Add_Ammo3(activator, i, add, &stop, qfalse);
			}
			if (!self->genericValue12)
			{
				self->count -= add;
			}
			stop = 0;

			self->fly_sound_debounce_time = level.time + 500;
			self->activator = activator;
		}
	}

	if (stop)
	{
		self->s.loopSound = 0;
		self->s.loopIsSoundset = qfalse;
	}
}

#if 0
void ammo_power_converter_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	int			add = 0.0f;//,highest;
	qboolean	overcharge;
	int			stop = 1;

	if (!activator || !activator->client)
	{
		return;
	}

	if (self->setTime < level.time)
	{
		overcharge = qfalse;

		if (!self->s.loopSound)
		{
			self->s.loopSound = G_SoundIndex("sound/player/pickupshield.wav");
		}

		G_StationUserWait(activator, 100); // (was the station's one clock, setTime: a second player at it got nothing)

		if (self->count)	// Has it got any power left?
		{
			int i = AMMO_BLASTER;
			while (i < AMMO_MAX)
			{
				add = ammoData[i].max * 0.1;
				if (add < 1)
				{
					add = 1;
				}
				if (activator->client->ps.ammo[i] < ammoData[i].max)
				{
					activator->client->ps.ammo[i] += add;
					if (activator->client->ps.ammo[i] > ammoData[i].max)
					{
						activator->client->ps.ammo[i] = ammoData[i].max;
					}
				}
				i++;
			}
			if (!self->genericValue12)
			{
				self->count -= add;
			}
			stop = 0;

			self->fly_sound_debounce_time = level.time + 500;
			self->activator = activator;
		}
	}

	if (stop && !G_StationBusyWithAnother(self, activator)) // (full while someone else draws: the sound goes on for him)
	{
		self->s.loopSound = 0;
		self->s.loopIsSoundset = qfalse;
	}
}
#endif

/*QUAKED misc_model_ammo_power_converter (1 0 0) (-16 -16 -16) (16 16 16)
model="models/items/power_converter.md3"
Gives ammo energy when used.

"count" - the amount of ammo given when used (default 200)
"nodrain" - don't drain power from me
*/
//------------------------------------------------------------
void SP_misc_model_ammo_power_converter(gentity_t* ent)
{
	if (!ent->health)
	{
		ent->health = 60;
	}

	VectorSet(ent->r.mins, -16, -16, -16);
	VectorSet(ent->r.maxs, 16, 16, 16);

	ent->s.modelIndex = G_model_index(ent->model);

	ent->s.eFlags = 0;
	ent->r.svFlags |= SVF_PLAYER_USABLE;
	ent->r.contents = CONTENTS_SOLID;
	ent->clipmask = MASK_SOLID;

	G_SpawnInt("nodrain", "0", &ent->genericValue12);
	ent->use = ammo_power_converter_use;

	EnergyAmmoStationSettings(ent);

	ent->genericValue4 = ent->count; //initial value
	ent->think = check_recharge;

	if (!ent->genericValue12)
	{
		ent->s.maxhealth = ent->s.health = ent->count;
	}
	ent->s.shouldtarget = qtrue;
	ent->s.teamowner = 0;
	ent->s.owner = ENTITYNUM_NONE;

	ent->nextthink = level.time + 200; // + STATION_RECHARGE_TIME;

	G_SetOrigin(ent, ent->s.origin);
	VectorCopy(ent->s.angles, ent->s.apos.trBase);
	trap->LinkEntity((sharedEntity_t*)ent);

	//G_SoundIndex("sound/movers/objects/useshieldstation.wav");
}

/*
================
EnergyHealthStationSettings
================
*/
static void EnergyHealthStationSettings(gentity_t* ent)
{
	G_SpawnInt("count", "200", &ent->count);
}

/*
================
health_power_converter_use
================
*/
static void health_power_converter_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	int stop = 1;

	if (!activator || !activator->client)
	{
		return;
	}

	if (!G_StationUserDue(activator))
	{
		return; // his 100 ms between two portions are not over
	}

	if (self->setTime < level.time)
	{
		if (!self->s.loopSound)
		{
			self->s.loopSound = G_SoundIndex("sound/player/pickuphealth.wav");
		}
		G_StationUserWait(activator, 100); // (was the station's one clock, setTime: a second player at it got nothing)

		const int dif = activator->client->ps.stats[STAT_MAX_HEALTH] - activator->health;

		if (dif > 0) // Already at full armor?
		{
			int add = 0;
			if (dif > /*MAX_AMMO_GIVE*/5)
			{
				add = 5; //MAX_AMMO_GIVE;
			}
			else
			{
				add = dif;
			}

			if (self->count < add)
			{
				add = self->count;
			}

			//self->count -= add;
			stop = 0;

			self->fly_sound_debounce_time = level.time + 500;
			self->activator = activator;

			activator->health += add;
		}
	}

	if (stop && !G_StationBusyWithAnother(self, activator)) // (full while someone else draws: the sound goes on for him)
	{
		self->s.loopSound = 0;
		self->s.loopIsSoundset = qfalse;
	}
}

/*QUAKED misc_model_health_power_converter (1 0 0) (-16 -16 -16) (16 16 16)
model="models/items/power_converter.md3"
Gives ammo energy when used.

"count" - the amount of ammo given when used (default 200)
*/
//------------------------------------------------------------
void SP_misc_model_health_power_converter(gentity_t* ent)
{
	if (!ent->health)
	{
		ent->health = 60;
	}

	VectorSet(ent->r.mins, -16, -16, -16);
	VectorSet(ent->r.maxs, 16, 16, 16);

	if (!ent->model)
		ent->model = "models/items/power_converter.md3";

	ent->s.modelIndex = G_model_index(ent->model);

	ent->s.eFlags = 0;
	ent->r.svFlags |= SVF_PLAYER_USABLE;
	ent->r.contents = CONTENTS_SOLID;
	ent->clipmask = MASK_SOLID;

	ent->use = health_power_converter_use;

	EnergyHealthStationSettings(ent);

	ent->genericValue4 = ent->count; //initial value
	ent->think = check_recharge;

	//ent->s.maxhealth = ent->s.health = ent->count;
	ent->s.shouldtarget = qtrue;
	ent->s.teamowner = 0;
	ent->s.owner = ENTITYNUM_NONE;

	ent->nextthink = level.time + 200; // + STATION_RECHARGE_TIME;

	G_SetOrigin(ent, ent->s.origin);
	VectorCopy(ent->s.angles, ent->s.apos.trBase);
	trap->LinkEntity((sharedEntity_t*)ent);

	//G_SoundIndex("sound/movers/objects/useshieldstation.wav");
	G_SoundIndex("sound/player/pickuphealth.wav");
	ent->genericValue7 = G_SoundIndex("sound/interface/shieldcon_done");

	ent->r.svFlags |= SVF_BROADCAST;
	ent->s.eFlags |= EF_RADAROBJECT;
	ent->s.genericenemyindex = G_IconIndex("gfx/mp/siegeicons/desert/bacta");
}

#if 0 //damage box stuff
static void DmgBoxHit(gentity_t* self, gentity_t* other, trace_t* trace)
{
	return;
}

static void DmgBoxUpdateSelf(gentity_t* self)
{
	gentity_t* owner = &g_entities[self->r.ownerNum];

	if (!owner || !owner->client || !owner->inuse)
	{
		goto killMe;
	}

	if (self->damageRedirect == DAMAGEREDIRECT_HEAD &&
		owner->client->damageBoxHandle_Head != self->s.number)
	{
		goto killMe;
	}

	if (self->damageRedirect == DAMAGEREDIRECT_RLEG &&
		owner->client->damageBoxHandle_RLeg != self->s.number)
	{
		goto killMe;
	}

	if (self->damageRedirect == DAMAGEREDIRECT_LLEG &&
		owner->client->damageBoxHandle_LLeg != self->s.number)
	{
		goto killMe;
	}

	if (owner->health < 1)
	{
		goto killMe;
	}

	//G_TestLine(self->r.currentOrigin, owner->client->ps.origin, 0x0000ff, 100);

	trap->LinkEntity((sharedEntity_t*)self);

	self->nextthink = level.time;
	return;

killMe:
	self->think = G_FreeEntity;
	self->nextthink = level.time;
}

static void DmgBoxAbsorb_Die(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod)
{
	self->health = 1;
}

static void DmgBoxAbsorb_Pain(gentity_t* self, gentity_t* attacker, int damage)
{
	self->health = 1;
}

static gentity_t* CreateNewDamageBox(gentity_t* ent)
{
	gentity_t* dmgBox;

	//We do not want the client to have any real knowledge of the entity whatsoever. It will only
	//ever be used on the server.
	dmgBox = G_Spawn();
	dmgBox->classname = "dmg_box";

	dmgBox->r.svFlags = SVF_USE_CURRENT_ORIGIN;
	dmgBox->r.ownerNum = ent->s.number;

	dmgBox->clipmask = 0;
	dmgBox->r.contents = MASK_PLAYERSOLID;

	dmgBox->mass = 5000;

	dmgBox->s.eFlags |= EF_NODRAW;
	dmgBox->r.svFlags |= SVF_NOCLIENT;

	dmgBox->touch = DmgBoxHit;

	dmgBox->takedamage = qtrue;

	dmgBox->health = 1;

	dmgBox->pain = DmgBoxAbsorb_Pain;
	dmgBox->die = DmgBoxAbsorb_Die;

	dmgBox->think = DmgBoxUpdateSelf;
	dmgBox->nextthink = level.time + 50;

	return dmgBox;
}

static void ATST_ManageDamageBoxes(gentity_t* ent)
{
	vec3_t headOrg, lLegOrg, rLegOrg;
	vec3_t fwd, right, up, flatAngle;

	if (!ent->client->damageBoxHandle_Head)
	{
		gentity_t* dmgBox = CreateNewDamageBox(ent);

		if (dmgBox)
		{
			VectorSet(dmgBox->r.mins, ATST_MINS0, ATST_MINS1, ATST_MINS2);
			VectorSet(dmgBox->r.maxs, ATST_MAXS0, ATST_MAXS1, ATST_HEADSIZE);

			ent->client->damageBoxHandle_Head = dmgBox->s.number;
			dmgBox->damageRedirect = DAMAGEREDIRECT_HEAD;
			dmgBox->damageRedirectTo = ent->s.number;
		}
	}
	if (!ent->client->damageBoxHandle_RLeg)
	{
		gentity_t* dmgBox = CreateNewDamageBox(ent);

		if (dmgBox)
		{
			VectorSet(dmgBox->r.mins, ATST_MINS0 / 4, ATST_MINS1 / 4, ATST_MINS2);
			VectorSet(dmgBox->r.maxs, ATST_MAXS0 / 4, ATST_MAXS1 / 4, ATST_MAXS2 - ATST_HEADSIZE);

			ent->client->damageBoxHandle_RLeg = dmgBox->s.number;
			dmgBox->damageRedirect = DAMAGEREDIRECT_RLEG;
			dmgBox->damageRedirectTo = ent->s.number;
		}
	}
	if (!ent->client->damageBoxHandle_LLeg)
	{
		gentity_t* dmgBox = CreateNewDamageBox(ent);

		if (dmgBox)
		{
			VectorSet(dmgBox->r.mins, ATST_MINS0 / 4, ATST_MINS1 / 4, ATST_MINS2);
			VectorSet(dmgBox->r.maxs, ATST_MAXS0 / 4, ATST_MAXS1 / 4, ATST_MAXS2 - ATST_HEADSIZE);

			ent->client->damageBoxHandle_LLeg = dmgBox->s.number;
			dmgBox->damageRedirect = DAMAGEREDIRECT_LLEG;
			dmgBox->damageRedirectTo = ent->s.number;
		}
	}

	if (!ent->client->damageBoxHandle_Head ||
		!ent->client->damageBoxHandle_LLeg ||
		!ent->client->damageBoxHandle_RLeg)
	{
		return;
	}

	VectorCopy(ent->client->ps.origin, headOrg);
	headOrg[2] += (ATST_MAXS2 - ATST_HEADSIZE);

	VectorCopy(ent->client->ps.viewangles, flatAngle);
	flatAngle[PITCH] = 0;
	flatAngle[ROLL] = 0;

	AngleVectors(flatAngle, fwd, right, up);

	VectorCopy(ent->client->ps.origin, lLegOrg);
	VectorCopy(ent->client->ps.origin, rLegOrg);

	lLegOrg[0] -= right[0] * 32;
	lLegOrg[1] -= right[1] * 32;
	lLegOrg[2] -= right[2] * 32;

	rLegOrg[0] += right[0] * 32;
	rLegOrg[1] += right[1] * 32;
	rLegOrg[2] += right[2] * 32;

	G_SetOrigin(&g_entities[ent->client->damageBoxHandle_Head], headOrg);
	G_SetOrigin(&g_entities[ent->client->damageBoxHandle_LLeg], lLegOrg);
	G_SetOrigin(&g_entities[ent->client->damageBoxHandle_RLeg], rLegOrg);
}

static int G_PlayerBecomeATST(gentity_t* ent)
{
	if (!ent || !ent->client)
	{
		return 0;
	}

	if (ent->client->ps.weaponTime > 0)
	{
		return 0;
	}

	if (ent->client->ps.forceHandExtend != HANDEXTEND_NONE)
	{
		return 0;
	}

	if (ent->client->ps.zoomMode)
	{
		return 0;
	}

	if (ent->client->ps.usingATST)
	{
		ent->client->ps.usingATST = qfalse;
		ent->client->ps.forceHandExtend = HANDEXTEND_WEAPONREADY;
	}
	else
	{
		ent->client->ps.usingATST = qtrue;
	}

	ent->client->ps.weaponTime = 1000;

	return 1;
}
#endif

//----------------------------------------------------------

/*QUAKED fx_runner (0 0 1) (-8 -8 -8) (8 8 8) STARTOFF ONESHOT DAMAGE
Runs the specified effect, can also be targeted at an info_notnull to orient the effect

	STARTOFF - effect starts off, toggles on/off when used
	ONESHOT - effect fires only when used
	DAMAGE - does radius damage around effect every "delay" milliseonds

	"fxFile" - name of the effect file to play
	"target" - direction to aim the effect in, otherwise defaults to up
	"target2" - uses its target2 when the fx gets triggered
	"delay"  - how often to call the effect, don't over-do this ( default 200 )
	"random" - random amount of time to add to delay, ( default 0, 200 = 0ms to 200ms )
	"splashRadius" - only works when damage is checked ( default 16 )
	"splashDamage" - only works when damage is checked ( default 5 )
	"soundset"	- bmodel set to use, plays start sound when toggled on, loop sound while on ( doesn't play on a oneshot), and a stop sound when turned off
*/
#define FX_RUNNER_RESERVED 0x800000
#define FX_ENT_RADIUS 32
extern int BMS_START;
extern int BMS_MID;
extern int BMS_END;
//----------------------------------------------------------
extern qboolean G_FxRunnerIsFire(const gentity_t* ent); // burning (w_saber.c)

void fx_runner_think(gentity_t* ent)
{
	BG_EvaluateTrajectory(&ent->s.pos, level.time, ent->r.currentOrigin);
	BG_EvaluateTrajectory(&ent->s.apos, level.time, ent->r.currentAngles);

	// call the effect with the desired position and orientation
	if (ent->s.isPortalEnt)
	{
		//		G_AddEvent( ent, EV_PLAY_PORTAL_EFFECT_ID, ent->genericValue5 );
	}
	else
	{
		//		G_AddEvent( ent, EV_PLAY_EFFECT_ID, ent->genericValue5 );
	}

	// start the fx on the client (continuous)
	ent->s.model_index2 = FX_STATE_CONTINUOUS;

	VectorCopy(ent->r.currentAngles, ent->s.angles);
	VectorCopy(ent->r.currentOrigin, ent->s.origin);

	ent->nextthink = level.time + ent->delay + Q_flrand(0.0f, 1.0f) * ent->random;

	if (ent->spawnflags & 4) // damage
	{
		// a fire effect burns (MOD_BURNING sets them alight - G_Damage)
		g_radius_damage(ent->r.currentOrigin, ent, ent->splashDamage, ent->splashRadius, ent, ent,
			G_FxRunnerIsFire(ent) ? MOD_BURNING : MOD_UNKNOWN);
	}

	if (ent->target2 && ent->target2[0])
	{
		// let our target know that we have spawned an effect
		G_UseTargets2(ent, ent, ent->target2);
	}

	if (!(ent->spawnflags & 2) && !ent->s.loopSound) // NOT ONESHOT...this is an assy thing to do
	{
		if (ent->soundSet && ent->soundSet[0])
		{
			ent->s.soundSetIndex = G_SoundSetIndex(ent->soundSet);
			ent->s.loopIsSoundset = qtrue;
			ent->s.loopSound = BMS_MID;
		}
	}
}

//----------------------------------------------------------
void fx_runner_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	if (self->s.isPortalEnt)
	{
		//rww - mark it as broadcast upon first use if it's within the area of a skyportal
		self->r.svFlags |= SVF_BROADCAST;
	}

	if (self->spawnflags & 2) // ONESHOT
	{
		// call the effect with the desired position and orientation, as a safety thing,
		//	make sure we aren't thinking at all.
		const int saveState = self->s.model_index2 + 1;

		fx_runner_think(self);
		self->nextthink = -1;
		// one shot indicator
		self->s.model_index2 = saveState;
		if (self->s.model_index2 > FX_STATE_ONE_SHOT_LIMIT)
		{
			self->s.model_index2 = FX_STATE_ONE_SHOT;
		}

		if (self->target2)
		{
			// let our target know that we have spawned an effect
			G_UseTargets2(self, self, self->target2);
		}

		if (self->soundSet && self->soundSet[0])
		{
			self->s.soundSetIndex = G_SoundSetIndex(self->soundSet);
			G_AddEvent(self, EV_BMODEL_SOUND, BMS_START);
		}
	}
	else
	{
		// ensure we are working with the right think function
		self->think = fx_runner_think;

		// toggle our state
		if (self->nextthink == -1)
		{
			// NOTE: we fire the effect immediately on use, the fx_runner_think func will set
			//	up the nextthink time.
			fx_runner_think(self);

			if (self->soundSet && self->soundSet[0])
			{
				self->s.soundSetIndex = G_SoundSetIndex(self->soundSet);
				G_AddEvent(self, EV_BMODEL_SOUND, BMS_START);
				self->s.loopSound = BMS_MID;
				self->s.loopIsSoundset = qtrue;
			}
		}
		else
		{
			// turn off for now
			self->nextthink = -1;

			// turn off fx on client
			self->s.model_index2 = FX_STATE_OFF;

			if (self->soundSet && self->soundSet[0])
			{
				self->s.soundSetIndex = G_SoundSetIndex(self->soundSet);
				G_AddEvent(self, EV_BMODEL_SOUND, BMS_END);
				self->s.loopSound = 0;
				self->s.loopIsSoundset = qfalse;
			}
		}
	}
}

//----------------------------------------------------------
void fx_runner_link(gentity_t* ent)
{
	if (ent->target && ent->target[0])
	{
		// try to use the target to override the orientation
		gentity_t* target = NULL;

		target = G_Find(target, FOFS(targetname), ent->target);

		if (!target)
		{
			// Bah, no good, dump a warning, but continue on and use the UP vector
			//Com_Printf("fx_runner_link: target specified but not found: %s\n", ent->target);
			//Com_Printf("  -assuming UP orientation.\n");
		}
		else
		{
			vec3_t dir = { 0 };
			// Our target is valid so let's override the default UP vector
			VectorSubtract(target->s.origin, ent->s.origin, dir);
			VectorNormalize(dir);
			vectoangles(dir, ent->s.angles);
		}
	}

	// don't really do anything with this right now other than do a check to warn the designers if the target2 is bogus
	if (ent->target2 && ent->target2[0])
	{
		gentity_t* target = NULL;

		target = G_Find(target, FOFS(targetname), ent->target2);

		if (!target)
		{
			// Target2 is bogus, but we can still continue
			Com_Printf("fx_runner_link: target2 was specified but is not valid: %s\n", ent->target2);
		}
	}

	G_SetAngles(ent, ent->s.angles);

	if (ent->spawnflags & 1 || ent->spawnflags & 2) // STARTOFF || ONESHOT
	{
		// We won't even consider thinking until we are used
		ent->nextthink = -1;
	}
	else
	{
		if (ent->soundSet && ent->soundSet[0])
		{
			ent->s.soundSetIndex = G_SoundSetIndex(ent->soundSet);
			ent->s.loopSound = BMS_MID;
			ent->s.loopIsSoundset = qtrue;
		}

		// Let's get to work right now!
		ent->think = fx_runner_think;
		ent->nextthink = level.time + 200; // wait a small bit, then start working
	}

	// make us useable if we can be targeted
	if (ent->targetname && ent->targetname[0])
	{
		ent->use = fx_runner_use;
	}
}

//----------------------------------------------------------
void SP_fx_runner(gentity_t* ent)
{
	char* fxFile = NULL;

	G_SpawnString("fxFile", "", &fxFile);
	// Get our defaults
	G_SpawnInt("delay", "200", &ent->delay);
	G_SpawnFloat("random", "0", &ent->random);
	G_SpawnInt("splashRadius", "16", &ent->splashRadius);
	G_SpawnInt("splashDamage", "5", &ent->splashDamage);

	if (!ent->s.angles[0] && !ent->s.angles[1] && !ent->s.angles[2])
	{
		// didn't have angles, so give us the default of up
		VectorSet(ent->s.angles, -90, 0, 0);
	}

	if (!fxFile || !fxFile[0])
	{
		Com_Printf(S_COLOR_RED"ERROR: fx_runner %s at %s has no fxFile specified\n", ent->targetname,
			vtos(ent->s.origin));
		G_FreeEntity(ent);
		return;
	}

	// Try and associate an effect file, unfortunately we won't know if this worked or not
	//	until the cgame trys to register it...
	ent->s.modelIndex = G_EffectIndex(fxFile);

	// important info transmitted
	ent->s.eType = ET_FX;
	ent->s.speed = ent->delay;
	ent->s.time = ent->random;
	ent->s.model_index2 = FX_STATE_OFF;

	// Give us a bit of time to spawn in the other entities, since we may have to target one of 'em
	ent->think = fx_runner_link;
	ent->nextthink = level.time + 400;

	// Save our position and link us up!
	G_SetOrigin(ent, ent->s.origin);

	VectorSet(ent->r.maxs, FX_ENT_RADIUS, FX_ENT_RADIUS, FX_ENT_RADIUS);
	VectorScale(ent->r.maxs, -1, ent->r.mins);

	trap->LinkEntity((sharedEntity_t*)ent);
}

/*QUAKED fx_explosion_trail (0 0 1) (-8 -8 -8) (8 8 8) GRAVITY
Ported from SP's g_fx.cpp (2026-11-18: kejim_post's "fireball" and "hall_trail" had no spawn function in MP).
When used, an explosion trail goes out from here at its target (or along its angles), playing its effect as it goes
and hurting what it passes, until it hits something.

  GRAVITY - the trail falls instead of going straight

  "fxFile" - the trail's effect ( default "env/exp_trail_comp" )
  "fxFile2" - an effect where it hits
  "model" - a model that goes with it
  "target" - the way it goes, required unless it has angles
  "targetname" - (required) it goes when used
  "speed" - its speed ( default 350 )
  "radius" - the damage radius around it as it goes ( default 128 )
  "damage" - the damage around it as it goes ( default 128 )
  "splashDamage" - the damage where it hits ( default 0 )
  "splashRadius" - that damage's radius ( default 0 )
*/
static void fx_explosion_trail_think(gentity_t* ent)
{
	vec3_t origin = { 0 };
	trace_t tr = { 0 };

	BG_EvaluateTrajectory(&ent->s.pos, level.time, origin);

	trap->Trace(&tr, ent->r.currentOrigin, vec3_origin, vec3_origin, origin,
		ent->parent ? ent->parent->s.number : ENTITYNUM_NONE, ent->clipmask, qfalse, 0, 0);

	if (tr.fraction < 1.0f)
	{
		// it hit something (never explodes on the sky). As SP, a trail that starts inside something and gets out of
		// it goes on: yavin_final's fire traps start in the middle of their brazier, they never showed and never
		// hurt (DH 2026-12-13).
		if (!(tr.surfaceFlags & SURF_NOIMPACT))
		{
			if (ent->splashDamage && ent->splashRadius)
			{
				g_radius_damage(tr.endpos, ent, ent->splashDamage, ent->splashRadius, ent, ent, MOD_UNKNOWN);
			}
			if (ent->genericValue6)
			{
				vec3_t ang = { 0 };

				vectoangles(tr.plane.normal, ang);
				G_PlayEffectID(ent->genericValue6, tr.endpos, ang);
			}
		}
		G_FreeEntity(ent);
		return;
	}

	if (ent->damage && ent->radius > 0)
	{
		g_radius_damage(origin, ent, ent->damage, ent->radius, ent, ent, MOD_UNKNOWN);
	}
	G_PlayEffectID(ent->genericValue5, origin, ent->r.currentAngles);

	VectorCopy(origin, ent->r.currentOrigin);
	ent->nextthink = level.time + 50;
	trap->LinkEntity((sharedEntity_t*)ent);
}

static void fx_explosion_trail_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	gentity_t* trail = G_Spawn();

	trail->classname = "fx_exp_trail";
	trail->parent = self;
	trail->s.eType = ET_GENERAL;
	trail->s.modelIndex = self->genericValue7;
	trail->spawnflags = self->spawnflags;

	G_SetOrigin(trail, self->r.currentOrigin);
	trail->s.pos.trType = self->spawnflags & 1 ? TR_GRAVITY : TR_LINEAR;
	trail->s.pos.trTime = level.time;
	VectorScale(self->movedir, self->speed, trail->s.pos.trDelta);

	vectoangles(self->movedir, trail->r.currentAngles);
	VectorCopy(trail->r.currentAngles, trail->s.angles);
	VectorCopy(trail->r.currentAngles, trail->s.apos.trBase);

	trail->radius = self->radius;
	trail->damage = self->damage;
	trail->splashDamage = self->splashDamage;
	trail->splashRadius = self->splashRadius;
	trail->genericValue5 = self->genericValue5;
	trail->genericValue6 = self->genericValue6;
	trail->clipmask = MASK_SHOT;

	trail->think = fx_explosion_trail_think;
	trail->nextthink = level.time + 50;
	trap->LinkEntity((sharedEntity_t*)trail);

	if (self->soundSet && self->soundSet[0])
	{
		// as SP (g_fx.cpp): the sound set's start sound from where the trail starts, its middle sound along with it
		// (yavin_final's "fireburst" - the traps were silent)
		self->s.soundSetIndex = G_SoundSetIndex(self->soundSet);
		G_AddEvent(self, EV_BMODEL_SOUND, BMS_START);
		trail->s.soundSetIndex = self->s.soundSetIndex;
		trail->s.loopSound = BMS_MID;
		trail->s.loopIsSoundset = qtrue;
	}
}

static void fx_explosion_trail_link(gentity_t* ent)
{
	// it only goes when used
	ent->use = fx_explosion_trail_use;

	if (ent->target)
	{
		// its target gives the way it goes
		const gentity_t* target = G_Find(NULL, FOFS(targetname), ent->target);

		if (!target)
		{
			Com_Printf(S_COLOR_RED"ERROR: fx_explosion_trail %s could not find target %s\n", ent->targetname,
				ent->target);
			G_FreeEntity(ent);
			return;
		}
		VectorSubtract(target->s.origin, ent->s.origin, ent->movedir);
		VectorNormalize(ent->movedir);
	}
	else
	{
		AngleVectors(ent->s.angles, ent->movedir, NULL, NULL);
	}
}

void SP_fx_explosion_trail(gentity_t* ent)
{
	char* fx_file = NULL;
	char* fx_file2 = NULL;

	// it has to be used, or it never goes
	if (!ent->targetname)
	{
		Com_Printf(S_COLOR_RED"ERROR: fx_explosion_trail at %s has no targetname specified\n", vtos(ent->s.origin));
		G_FreeEntity(ent);
		return;
	}

	G_SpawnString("fxFile", "env/exp_trail_comp", &fx_file);
	G_SpawnString("fxFile2", "", &fx_file2);
	G_SpawnInt("damage", "128", &ent->damage);
	G_SpawnFloat("radius", "128", &ent->radius);
	G_SpawnFloat("speed", "350", &ent->speed);
	G_SpawnInt("splashDamage", "0", &ent->splashDamage);
	G_SpawnInt("splashRadius", "0", &ent->splashRadius);

	ent->genericValue5 = G_EffectIndex(fx_file);
	ent->genericValue6 = fx_file2 && fx_file2[0] ? G_EffectIndex(fx_file2) : 0;
	ent->genericValue7 = ent->model && ent->model[0] ? G_model_index(ent->model) : 0;

	// time for the other entities to spawn, it may aim at one of them
	ent->think = fx_explosion_trail_link;
	ent->nextthink = level.time + 500;

	G_SetOrigin(ent, ent->s.origin);
	VectorSet(ent->r.maxs, FX_ENT_RADIUS, FX_ENT_RADIUS, FX_ENT_RADIUS);
	VectorScale(ent->r.maxs, -1, ent->r.mins);
	trap->LinkEntity((sharedEntity_t*)ent);
}

/*QUAKED fx_wind (0 .5 .8) (-16 -16 -16) (16 16 16) NORMAL CONSTANT GUSTING SWIRLING x  FOG LIGHT_FOG
Generates global wind forces

NORMAL    creates a random light global wind
CONSTANT  forces all wind to go in a specified direction
GUSTING   causes random gusts of wind
SWIRLING  causes random swirls of wind

"angles" the direction for constant wind
"speed"  the speed for constant wind
*/
void SP_CreateWind(gentity_t* ent)
{
	// Normal Wind
	//-------------
	if (ent->spawnflags & 1)
	{
		G_EffectIndex("*wind");
	}

	// Constant Wind
	//---------------
	if (ent->spawnflags & 2)
	{
		char temp[256] = { 0 };
		vec3_t windDir = { 0 };
		AngleVectors(ent->s.angles, windDir, 0, 0);
		G_SpawnFloat("speed", "500", &ent->speed);
		VectorScale(windDir, ent->speed, windDir);

		Com_sprintf(temp, sizeof temp, "*constantwind ( %f %f %f )", windDir[0], windDir[1], windDir[2]);
		G_EffectIndex(temp);
	}

	// Gusting Wind
	//--------------
	if (ent->spawnflags & 4)
	{
		G_EffectIndex("*gustingwind");
	}

	// Swirling Wind
	//---------------
	/*if ( ent->spawnflags & 8 )
	{
		G_EffectIndex( "*swirlingwind" );
	}*/

	// MISTY FOG
	//===========
	if (ent->spawnflags & 32)
	{
		G_EffectIndex("*fog");
	}

	// MISTY FOG
	//===========
	if (ent->spawnflags & 64)
	{
		G_EffectIndex("*light_fog");
	}
}

/*QUAKED fx_wind_zone (0 .5 .8) ?  Creates a constant wind in a local area
Generates local wind forces (as SP: the clients' weather gets "windzone ( mins ) ( maxs ) ( velocity )", a wind in the
brush's box only - cloth, weather particles and the wind brace feel it where they are)

"angles" the direction for constant wind
"speed"  the speed for constant wind
*/
void SP_CreateWindZone(gentity_t* ent)
{
	trap->SetBrushModel((sharedEntity_t*)ent, ent->model);

	vec3_t windDir = { 0 };
	AngleVectors(ent->s.angles, windDir, NULL, NULL);
	G_SpawnFloat("speed", "500", &ent->speed);
	VectorScale(windDir, ent->speed, windDir);

	char temp[256] = { 0 };
	Com_sprintf(temp, sizeof temp, "*windzone ( %.0f %.0f %.0f ) ( %.0f %.0f %.0f ) ( %.1f %.1f %.1f )",
		ent->r.mins[0], ent->r.mins[1], ent->r.mins[2], ent->r.maxs[0], ent->r.maxs[1], ent->r.maxs[2],
		windDir[0], windDir[1], windDir[2]);
	G_EffectIndex(temp);
}

/*QUAKED fx_spacedust (1 0 0) (-16 -16 -16) (16 16 16)
This world effect will spawn space dust globally into the level.

"count" the number of snow particles (default of 1000)
*/
//----------------------------------------------------------
void SP_CreateSpaceDust(gentity_t* ent)
{
	G_EffectIndex(va("*spacedust %i", ent->count));
}

/*QUAKED fx_snow (1 0 0) (-16 -16 -16) (16 16 16)
This world effect will spawn snow globally into the level.

"count" the number of snow particles (default of 1000)
*/
//----------------------------------------------------------
void SP_CreateSnow(gentity_t* ent)
{
	G_EffectIndex("*snow");
	G_EffectIndex("*fog");
	G_EffectIndex("*constantwind ( 100 100 -100 )");
}

void SP_CreateLava(gentity_t* ent)
{
	G_EffectIndex("*lava");
	G_EffectIndex("*fog");
	G_EffectIndex("*constantwind ( 100 100 -100 )");
}

/*QUAKED fx_rain (1 0 0) (-16 -16 -16) (16 16 16) LIGHT MEDIUM HEAVY ACID x MISTY_FOG
This world effect will spawn rain globally into the level.

LIGHT   create light drizzle
MEDIUM  create average medium rain
HEAVY   create heavy downpour (with fog)
ACID    create acid rain

MISTY_FOG      causes clouds of misty fog to float through the level
*/
/*
Missions: the lightning and thunder of an SP map's storm (fx_rain LIGHTNING 64, which HEAVY sets), as SP's
fx_rain_think: every 1 s - "flashdelay" near a player who is outside, maybe distant thunder, maybe a bolt of lightning
in the sky with close thunder ("chanceeffect", "chancesound", "chanceflicker": one in so many). SP also flashes the
sky's fog with "flashcolor" - MP's renderers cannot do that; a flicker still brings its thunder.
*/
static void fx_rain_think(gentity_t* ent)
{
	gentity_t* outside[MAX_CLIENTS] = { 0 };
	vec3_t dir = { 0 }, pos = { 0 };
	int n = 0;

	ent->nextthink = level.time + Q_irand(1000, ent->delay > 1000 ? ent->delay : 1000);
	for (int i = 0; i < level.maxclients && n < MAX_CLIENTS; i++)
	{
		gentity_t* pl = &g_entities[i];
		if (pl->inuse && pl->client && pl->client->pers.connected == CON_CONNECTED
			&& pl->client->sess.sessionTeam != TEAM_SPECTATOR && pl->health > 0
			&& BG_WeatherPointOutside(pl->r.currentOrigin, i))
		{
			outside[n++] = pl;
		}
	}
	if (!n)
	{
		return;
	}
	gentity_t* pl = outside[Q_irand(0, n - 1)];

	dir[0] = Q_flrand(-1.0f, 1.0f);
	dir[1] = Q_flrand(-1.0f, 1.0f);
	const qboolean play_effect = Q_irand(1, ent->aimDebounceTime) == 1 ? qtrue : qfalse;
	const qboolean play_flicker = Q_irand(1, ent->attackDebounceTime) == 1 ? qtrue : qfalse;
	const qboolean play_sound = play_effect || play_flicker || Q_irand(1, ent->genericValue5) == 1 ? qtrue : qfalse;

	if (play_sound && !play_effect)
	{
		VectorMA(pl->r.currentOrigin, 250.0f, dir, pos);
		G_SoundAtLoc(pos, CHAN_AUTO, G_SoundIndex(va("sound/ambience/thunder%d", Q_irand(1, 4))));
	}
	if (play_effect)
	{
		VectorMA(pl->r.currentOrigin, 400.0f, dir, pos);
		if (play_sound)
		{
			G_Sound(pl, CHAN_AUTO, G_SoundIndex(va("sound/ambience/thunder_close%d", Q_irand(1, 2))));
		}
		pos[2] += Q_flrand(600.0f, 1000.0f); // up into the sky
		VectorSet(dir, 0.0f, 0.0f, -1.0f);
		gentity_t* te = G_PlayEffectID(G_EffectIndex("env/huge_lightning"), pos, dir);
		if (te)
		{
			te->r.svFlags |= SVF_BROADCAST; // (up in the sky it may be outside every player's view)
		}
		ent->nextthink = level.time + Q_irand(100, 200);
	}
}

//----------------------------------------------------------
void SP_CreateRain(gentity_t* ent)
{
	// Missions (2026-12-10): an SP map's rain as SP has it (SP g_fx.cpp SP_CreateRain). MP had no outside shake
	// (t1_rail's storm on the train), no lightning (HEAVY brings it) and made a plain fx_rain medium rain, where SP
	// has light rain with wind (yavin_swamp). Other game types keep MP's own rain.
	const qboolean asSP = level.gametype == GT_SINGLE_PLAYER ? qtrue : qfalse;

	if (ent->spawnflags == 0)
	{
		if (asSP)
		{
			G_EffectIndex("*lightrain");
			G_EffectIndex("*wind");
		}
		else
		{
			G_EffectIndex("*rain");
		}
		return;
	}

	// Different Types Of Rain
	//-------------------------
	if (ent->spawnflags & 1)
	{
		G_EffectIndex("*lightrain");
	}
	else if (ent->spawnflags & 2)
	{
		G_EffectIndex("*rain");
	}
	else if (ent->spawnflags & 4)
	{
		G_EffectIndex("*heavyrain");

		// Automatically Get Heavy Fog
		//-----------------------------
		G_EffectIndex("*heavyrainfog");

		if (asSP)
		{
			ent->spawnflags |= 64; // and lightning, as SP
		}
	}
	else if (ent->spawnflags & 8)
	{
		G_EffectIndex("world/acid_fizz");
		G_EffectIndex("*acidrain");
	}

	// OUTSIDE SHAKE: the view shakes while the player is outside (cg_view.c, bg_weather.c outsideShake)
	//===============
	if (asSP && ent->spawnflags & 16)
	{
		G_EffectIndex("*outsideShake");
	}

	// MISTY FOG
	//===========
	if (ent->spawnflags & 32)
	{
		G_EffectIndex("*fog");
	}

	// LIGHTNING
	//===========
	if (asSP && ent->spawnflags & 64)
	{
		for (int i = 1; i <= 4; i++)
		{
			G_SoundIndex(va("sound/ambience/thunder%d", i));
		}
		G_SoundIndex("sound/ambience/thunder_close1");
		G_SoundIndex("sound/ambience/thunder_close2");
		G_EffectIndex("env/huge_lightning");
		G_SpawnInt("flashdelay", "12000", &ent->delay);
		G_SpawnInt("chanceflicker", "2", &ent->attackDebounceTime);
		G_SpawnInt("chancesound", "3", &ent->genericValue5); // (SP: pushDebounceTime)
		G_SpawnInt("chanceeffect", "4", &ent->aimDebounceTime);
		ent->think = fx_rain_think;
		ent->nextthink = level.time + Q_irand(4000, 8000);
	}
}

//----------------------------------------------------------
void SP_CreateWeather(gentity_t* ent)
{
	if (Q_stricmp(ent->message, "rain") == 0)
		G_EffectIndex(va("*rain init 500"));
	else if (Q_stricmp(ent->message, "spacedust") == 0)
		G_EffectIndex(va("*spacedust 1000"));
	else
		G_EffectIndex(va("*%s", ent->message));
}

qboolean gEscaping = qfalse;
int gEscapeTime = 0;

static void Use_Target_Screenshake(gentity_t* ent, gentity_t* other, gentity_t* activator)
{
	qboolean bGlobal = qfalse;

	if (ent->genericValue6)
	{
		bGlobal = qtrue;
	}

	G_ScreenShake(ent->s.origin, NULL, ent->speed, ent->genericValue5, bGlobal);
}

void SP_target_screenshake(gentity_t* ent)
{
	G_SpawnFloat("intensity", "10", &ent->speed);
	//intensity of the shake
	G_SpawnInt("duration", "800", &ent->genericValue5);
	//duration of the shake
	G_SpawnInt("globalshake", "1", &ent->genericValue6);
	//non-0 if shake should be global (all clients). Otherwise, only in the PVS.

	ent->use = Use_Target_Screenshake;
}

void LogExit(const char* string);

static void Use_Target_Escapetrig(const gentity_t* ent, gentity_t* other, const gentity_t* activator)
{
	if (!ent->genericValue6)
	{
		gEscaping = qtrue;
		gEscapeTime = level.time + ent->genericValue5;
	}
	else if (gEscaping)
	{
		int i = 0;
		gEscaping = qfalse;
		while (i < MAX_CLIENTS)
		{
			//all of the survivors get 100 points!
			if (g_entities[i].inuse && g_entities[i].client && g_entities[i].health > 0 &&
				g_entities[i].client->sess.sessionTeam != TEAM_SPECTATOR &&
				!(g_entities[i].client->ps.pm_flags & PMF_FOLLOW))
			{
				AddScore(&g_entities[i], 100);
			}
			i++;
		}
		if (activator && activator->inuse && activator->client)
		{
			//the one who escaped gets 500
			AddScore(activator, 500);
		}

		LogExit("Escaped!");
	}
}

void SP_target_escapetrig(gentity_t* ent)
{
	if (level.gametype != GT_SINGLE_PLAYER)
	{
		G_FreeEntity(ent);
		return;
	}

	G_SpawnInt("escapetime", "60000", &ent->genericValue5);
	//time given (in ms) for the escape
	G_SpawnInt("escapegoal", "0", &ent->genericValue6);
	//if non-0, when used, will end an ongoing escape instead of start it

	ent->use = Use_Target_Escapetrig;
}

/*QUAKED misc_maglock (0 .5 .8) (-8 -8 -8) (8 8 8) x x x x x x x x
Place facing a door (using the angle, not a targetname) and it will lock that door.  Can only be destroyed by lightsaber and will automatically unlock the door it's attached to

NOTE: place these half-way in the door to make it flush with the door's surface.

"target"	thing to use when destoryed (not doors - it automatically unlocks the door it was angled at)
"health"	default is 10
*/
static void maglock_die(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod)
{
	//unlock our door if we're the last lock pointed at the door
	if (self->activator)
	{
		self->activator->lockCount--;
		if (!self->activator->lockCount)
		{
			self->activator->flags &= ~FL_INACTIVE;
		}
	}

	//use targets
	G_UseTargets(self, attacker);
	//die
	//rwwFIXMEFIXME - weap expl func
	//	WP_Explode( self );
}

// A lock the saber breaks (2026-12-12, DH: on ns_hideout the lock could not be destroyed): as SP's (g_misc.cpp
// maglock_die -> WP_Explode) it unlocks its door, explodes and is gone. maglock_die alone left it on the opened door.
static void maglock_break(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod)
{
	vec3_t dir = { 0 };

	maglock_die(self, inflictor, attacker, damage, mod);
	self->takedamage = qfalse;
	AngleVectors(self->s.angles, dir, NULL, NULL);
	G_PlayEffectID(self->genericValue1, self->r.currentOrigin, dir);
	self->think = G_FreeEntity;
	self->nextthink = level.time + 50;
}

void maglock_link(gentity_t* self);
gentity_t* G_FindDoorTrigger(const gentity_t* ent);

void SP_misc_maglock(gentity_t* self)
{
	//NOTE: May have to make these only work on doors that are either untargeted
	//		or are targeted by a trigger, not doors fired off by scripts, counters
	//		or other such things?
	self->s.modelIndex = G_model_index("models/map_objects/imp_detention/door_lock.md3");
	self->genericValue1 = G_EffectIndex("maglock/explosion");

	G_SetOrigin(self, self->s.origin);

	self->think = maglock_link;
	//FIXME: for some reason, when you re-load a level, these fail to find their doors...?  Random?  Testing an additional 200ms after the START_TIME_FIND_LINKS
	self->nextthink = level.time + START_TIME_FIND_LINKS + 200;
	//START_TIME_FIND_LINKS;//because we need to let the doors link up and spawn their triggers first!
}

void maglock_link(gentity_t* self)
{
	//find what we're supposed to be attached to
	vec3_t forward = { 0 }, start = { 0 }, end = { 0 };
	trace_t trace = { 0 };

	AngleVectors(self->s.angles, forward, NULL, NULL);
	VectorMA(self->s.origin, 128, forward, end);
	VectorMA(self->s.origin, -4, forward, start);

	trap->Trace(&trace, start, vec3_origin, vec3_origin, end, self->s.number, MASK_SHOT, qfalse, 0, 0);

	if (trace.allsolid || trace.startsolid)
	{
		Com_Error(ERR_DROP, "misc_maglock at %s in solid\n", vtos(self->s.origin));
		G_FreeEntity(self);
		return;
	}
	if (trace.fraction == 1.0)
	{
		self->think = maglock_link;
		self->nextthink = level.time + 100;
		/*
		Com_Error( ERR_DROP,"misc_maglock at %s pointed at no surface\n", vtos(self->s.origin) );
		G_FreeEntity( self );
		*/
		return;
	}
	gentity_t* traceEnt = &g_entities[trace.entityNum];
	if (trace.entityNum >= ENTITYNUM_WORLD || !traceEnt || Q_stricmp("func_door", traceEnt->classname))
	{
		self->think = maglock_link;
		self->nextthink = level.time + 100;
		//Com_Error( ERR_DROP,"misc_maglock at %s not pointed at a door\n", vtos(self->s.origin) );
		//G_FreeEntity( self );
		return;
	}

	//check the traceEnt, make sure it's a door and give it a lockCount and deactivate it
	//find the trigger for the door
	self->activator = G_FindDoorTrigger(traceEnt);
	if (!self->activator)
	{
		self->activator = traceEnt;
	}
	self->activator->lockCount++;
	self->activator->flags |= FL_INACTIVE;

	//now position and orient it
	vectoangles(trace.plane.normal, end);
	G_SetOrigin(self, trace.endpos);
	G_SetAngles(self, end);

	//make it hittable
	//FIXME: if rotated/inclined this bbox may be off... but okay if we're a ghoul model?
	//self->s.modelIndex = G_model_index( "models/map_objects/imp_detention/door_lock.md3" );
	VectorSet(self->r.mins, -8, -8, -8);
	VectorSet(self->r.maxs, 8, 8, 8);
	self->r.contents = CONTENTS_CORPSE;

	//make it destroyable
	self->flags |= FL_SHIELDED; //only damagable by lightsabers
	self->takedamage = qtrue;
	self->health = 10;
	self->die = maglock_break;
	//self->fxID = G_EffectIndex( "maglock/explosion" );

	trap->LinkEntity((sharedEntity_t*)self);

	// SJE (2026-10-16): mission maglocks stay in siege missions in Team FFA; and in Missions (2026-12-12), as in SP
	if (!G_SiegeMissionRules() && level.gametype != GT_SINGLE_PLAYER)
	{// Screw maglocks in non-siege games. Trigger it on map load...
		maglock_die(self, self, self, 10000, MOD_SABER);
		trap->Print("Destroyed a siege/sp maglock.\n");
		return;
	}
}

static void faller_touch(gentity_t* self, gentity_t* other, trace_t* trace)
{
	if (self->epVelocity[2] < -100 && self->genericValue7 < level.time)
	{
		const int r = Q_irand(1, 3);

		if (r == 1)
		{
			self->genericValue11 = G_SoundIndex("sound/chars/stofficer1/misc/pain25");
		}
		else if (r == 2)
		{
			self->genericValue11 = G_SoundIndex("sound/chars/stofficer1/misc/pain50");
		}
		else
		{
			self->genericValue11 = G_SoundIndex("sound/chars/stofficer1/misc/pain75");
		}

		G_EntitySound(self, CHAN_VOICE, self->genericValue11);
		G_EntitySound(self, CHAN_AUTO, self->genericValue10);

		self->genericValue6 = level.time + 3000;

		self->genericValue7 = level.time + 200;
	}
}

static void faller_think(gentity_t* ent)
{
	const float gravity = 3.0f;
	const float mass = 0.09f;
	const float bounce = 1.1f;

	if (ent->genericValue6 < level.time)
	{
		ent->think = G_FreeEntity;
		ent->nextthink = level.time;
		return;
	}

	if (ent->epVelocity[2] < -100)
	{
		if (!ent->genericValue8)
		{
			G_EntitySound(ent, CHAN_VOICE, ent->genericValue9);
			ent->genericValue8 = 1;
		}
	}
	else
	{
		ent->genericValue8 = 0;
	}

	G_RunExPhys(ent, gravity, mass, bounce, qtrue, NULL, 0);
	VectorScale(ent->epVelocity, 10.0f, ent->s.pos.trDelta);
	ent->nextthink = level.time + 25;
}

static void misc_faller_create(gentity_t* ent, gentity_t* other, gentity_t* activator)
{
	gentity_t* faller = G_Spawn();

	faller->genericValue10 = G_SoundIndex("sound/player/fallsplat");
	faller->genericValue9 = G_SoundIndex("sound/chars/stofficer1/misc/falling1");
	faller->genericValue8 = 0;
	faller->genericValue7 = 0;

	faller->genericValue6 = level.time + 15000;

	G_SetOrigin(faller, ent->s.origin);

	faller->s.modelGhoul2 = 1;
	faller->s.modelIndex = G_model_index("models/players/stormtrooper/model.glm");
	faller->s.g2radius = 100;

	faller->s.customRGBA[0] = Q_irand(1, 255);
	faller->s.customRGBA[1] = Q_irand(1, 255);
	faller->s.customRGBA[2] = Q_irand(1, 255);
	faller->s.customRGBA[3] = 255;

	VectorSet(faller->r.mins, -15, -15, DEFAULT_MINS_2);
	VectorSet(faller->r.maxs, 15, 15, DEFAULT_MAXS_2);

	faller->clipmask = MASK_PLAYERSOLID;
	faller->r.contents = MASK_PLAYERSOLID;

	faller->s.eFlags = EF_RAG | EF_CLIENTSMOOTH;

	faller->think = faller_think;
	faller->nextthink = level.time;

	faller->touch = faller_touch;

	faller->epVelocity[0] = flrand(-256.0f, 256.0f);
	faller->epVelocity[1] = flrand(-256.0f, 256.0f);

	trap->LinkEntity((sharedEntity_t*)faller);
}

static void misc_faller_think(gentity_t* ent)
{
	misc_faller_create(ent, ent, ent);
	ent->nextthink = level.time + ent->genericValue1 + Q_irand(0, ent->genericValue2);
}

/*QUAKED misc_faller (1 0 0) (-8 -8 -8) (8 8 8)
Falling stormtrooper - spawned every interval+random fudgefactor,
or if specified, when used.

targetname	- if specified, will only spawn when used
interval	- spawn every so often (milliseconds)
fudgefactor	- milliseconds between 0 and this number randomly added to interval
*/
void SP_misc_faller(gentity_t* ent)
{
	G_model_index("models/players/stormtrooper/model.glm");
	G_SoundIndex("sound/chars/stofficer1/misc/pain25");
	G_SoundIndex("sound/chars/stofficer1/misc/pain50");
	G_SoundIndex("sound/chars/stofficer1/misc/pain75");
	G_SoundIndex("sound/chars/stofficer1/misc/falling1");
	G_SoundIndex("sound/player/fallsplat");

	G_SpawnInt("interval", "500", &ent->genericValue1);
	G_SpawnInt("fudgefactor", "0", &ent->genericValue2);

	if (!ent->targetname || !ent->targetname[0])
	{
		ent->think = misc_faller_think;
		ent->nextthink = level.time + ent->genericValue1 + Q_irand(0, ent->genericValue2);
	}
	else
	{
		ent->use = misc_faller_create;
	}
}

//rww - ref tag stuff ported from SP (and C-ified)
#define	TAG_GENERIC_NAME	"__WORLD__"	//If a designer chooses this name, cut a finger off as an example to the others

//MAX_TAG_OWNERS is 16 for now in order to not use too much VM memory.
//Each tag owner has preallocated space for tags up to MAX_TAGS.
//As is this means 16*256 sizeof(reference_tag_t)'s in addition to name+inuse*16.
#define MAX_TAGS 256
#define MAX_TAG_OWNERS 16

//Maybe I should use my trap->TrueMalloc/trap->TrueFree stuff with this.
//But I am not yet confident that it can be used without exploding at some point.

typedef struct tagOwner_s
{
	char name[MAX_REFNAME];
	reference_tag_t tags[MAX_TAGS];
	qboolean inuse;
} tagOwner_t;

tagOwner_t refTagOwnerMap[MAX_TAG_OWNERS];

static tagOwner_t* FirstFreeTagOwner(void)
{
	int i = 0;

	while (i < MAX_TAG_OWNERS)
	{
		if (!refTagOwnerMap[i].inuse)
		{
			return &refTagOwnerMap[i];
		}
		i++;
	}

	Com_Printf("WARNING: MAX_TAG_OWNERS (%i) REF TAG LIMIT HIT\n", MAX_TAG_OWNERS);
	return NULL;
}

static reference_tag_t* FirstFreeRefTag(tagOwner_t* tagOwner)
{
	int i = 0;

	assert(tagOwner);

	while (i < MAX_TAGS)
	{
		if (!tagOwner->tags[i].inuse)
		{
			return &tagOwner->tags[i];
		}
		i++;
	}

	Com_Printf("WARNING: MAX_TAGS (%i) REF TAG LIMIT HIT\n", MAX_TAGS);
	return NULL;
}

/*
-------------------------
TAG_Init
-------------------------
*/

void TAG_Init(void)
{
	int i = 0;
	int x = 0;

	while (i < MAX_TAG_OWNERS)
	{
		while (x < MAX_TAGS)
		{
			memset(&refTagOwnerMap[i].tags[x], 0, sizeof refTagOwnerMap[i].tags[x]);
			x++;
		}
		memset(&refTagOwnerMap[i], 0, sizeof refTagOwnerMap[i]);
		i++;
	}
}

/*
-------------------------
TAG_FindOwner
-------------------------
*/

static tagOwner_t* TAG_FindOwner(const char* owner)
{
	int i = 0;

	while (i < MAX_TAG_OWNERS)
	{
		if (refTagOwnerMap[i].inuse && !Q_stricmp(refTagOwnerMap[i].name, owner))
		{
			return &refTagOwnerMap[i];
		}
		i++;
	}

	return NULL;
}

/*
-------------------------
TAG_Find
-------------------------
*/

reference_tag_t* TAG_Find(const char* owner, const char* name)
{
	tagOwner_t* tagOwner = NULL;
	int i = 0;

	if (owner && owner[0])
	{
		tagOwner = TAG_FindOwner(owner);
	}
	if (!tagOwner)
	{
		tagOwner = TAG_FindOwner(TAG_GENERIC_NAME);
	}

	//Not found...
	if (!tagOwner)
	{
		tagOwner = TAG_FindOwner(TAG_GENERIC_NAME);

		if (!tagOwner)
		{
			return NULL;
		}
	}

	while (i < MAX_TAGS)
	{
		if (tagOwner->tags[i].inuse && !Q_stricmp(tagOwner->tags[i].name, name))
		{
			return &tagOwner->tags[i];
		}
		i++;
	}

	//Try the generic owner instead
	tagOwner = TAG_FindOwner(TAG_GENERIC_NAME);

	if (!tagOwner)
	{
		return NULL;
	}

	i = 0;
	while (i < MAX_TAGS)
	{
		if (tagOwner->tags[i].inuse && !Q_stricmp(tagOwner->tags[i].name, name))
		{
			return &tagOwner->tags[i];
		}
		i++;
	}

	return NULL;
}

/*
-------------------------
TAG_Add
-------------------------
*/

reference_tag_t* TAG_Add(const char* name, const char* owner, vec3_t origin, vec3_t angles, const int radius,
	const int flags)
{
	//Make sure this tag's name isn't alread in use
	if (TAG_Find(owner, name))
	{
		Com_Printf(S_COLOR_RED"Duplicate tag name \"%s\"\n", name);
		return NULL;
	}

	//Attempt to add this to the owner's list
	if (!owner || !owner[0])
	{
		//If the owner isn't found, use the generic world name
		owner = TAG_GENERIC_NAME;
	}

	tagOwner_t* tagOwner = TAG_FindOwner(owner);

	if (!tagOwner)
	{
		//Create a new owner list
		tagOwner = FirstFreeTagOwner(); //new	tagOwner_t;

		if (!tagOwner)
		{
			assert(0);
			return 0;
		}
	}

	//This is actually reverse order of how SP does it because of the way we're storing/allocating.
	//Now that we have the owner, we want to get the first free reftag on the owner itself.
	reference_tag_t* tag = FirstFreeRefTag(tagOwner);

	if (!tag)
	{
		assert(0);
		return NULL;
	}

	//Copy the information
	VectorCopy(origin, tag->origin);
	VectorCopy(angles, tag->angles);
	tag->radius = radius;
	tag->flags = flags;

	if (!name || !name[0])
	{
		Com_Printf(S_COLOR_RED"ERROR: Nameless ref_tag found at (%i %i %i)\n", (int)origin[0], (int)origin[1],
			(int)origin[2]);
		return NULL;
	}

	//Copy the name
	Q_strncpyz(tagOwner->name, owner, MAX_REFNAME);
	Q_strlwr(tagOwner->name); //NOTENOTE: For case insensitive searches on a map

	//Copy the name
	Q_strncpyz(tag->name, name, MAX_REFNAME);
	Q_strlwr(tag->name); //NOTENOTE: For case insensitive searches on a map

	tagOwner->inuse = qtrue;
	tag->inuse = qtrue;

	return tag;
}

/*
-------------------------
TAG_GetOrigin
-------------------------
*/

int TAG_GetOrigin(const char* owner, const char* name, vec3_t origin)
{
	const reference_tag_t* tag = TAG_Find(owner, name);

	if (!tag)
	{
		VectorClear(origin);
		return 0;
	}

	VectorCopy(tag->origin, origin);

	return 1;
}

/*
-------------------------
TAG_GetOrigin2
Had to get rid of that damn assert for dev
-------------------------
*/

int TAG_GetOrigin2(const char* owner, const char* name, vec3_t origin)
{
	const reference_tag_t* tag = TAG_Find(owner, name);

	if (tag == NULL)
	{
		return 0;
	}

	VectorCopy(tag->origin, origin);

	return 1;
}

/*
-------------------------
TAG_GetAngles
-------------------------
*/

int TAG_GetAngles(const char* owner, const char* name, vec3_t angles)
{
	const reference_tag_t* tag = TAG_Find(owner, name);

	if (!tag)
	{
		assert(0);
		return 0;
	}

	VectorCopy(tag->angles, angles);

	return 1;
}

/*
-------------------------
TAG_GetRadius
-------------------------
*/

int TAG_GetRadius(const char* owner, const char* name)
{
	const reference_tag_t* tag = TAG_Find(owner, name);

	if (!tag)
	{
		assert(0);
		return 0;
	}

	return tag->radius;
}

/*
-------------------------
TAG_GetFlags
-------------------------
*/

int TAG_GetFlags(const char* owner, const char* name)
{
	const reference_tag_t* tag = TAG_Find(owner, name);

	if (!tag)
	{
		assert(0);
		return 0;
	}

	return tag->flags;
}

/*
==============================================================================

Spawn functions

==============================================================================
*/

/*QUAKED ref_tag_huge (0.5 0.5 1) (-128 -128 -128) (128 128 128)
SAME AS ref_tag, JUST BIGGER SO YOU CAN SEE THEM IN EDITOR ON HUGE MAPS!

Reference tags which can be positioned throughout the level.
These tags can later be refered to by the scripting system
so that their origins and angles can be referred to.

If you set angles on the tag, these will be retained.

If you target a ref_tag at an entity, that will set the ref_tag's
angles toward that entity.

If you set the ref_tag's ownername to the ownername of an entity,
it makes that entity is the owner of the ref_tag.  This means
that the owner, and only the owner, may refer to that tag.

Tags may not have the same name as another tag with the same
owner.  However, tags with different owners may have the same
name as one another.  In this way, scripts can generically
refer to tags by name, and their owners will automatically
specifiy which tag is being referred to.

targetname	- the name of this tag
ownername	- the owner of this tag
target		- use to point the tag at something for angles
*/

/*QUAKED ref_tag (0.5 0.5 1) (-8 -8 -8) (8 8 8)

Reference tags which can be positioned throughout the level.
These tags can later be refered to by the scripting system
so that their origins and angles can be referred to.

If you set angles on the tag, these will be retained.

If you target a ref_tag at an entity, that will set the ref_tag's
angles toward that entity.

If you set the ref_tag's ownername to the ownername of an entity,
it makes that entity is the owner of the ref_tag.  This means
that the owner, and only the owner, may refer to that tag.

Tags may not have the same name as another tag with the same
owner.  However, tags with different owners may have the same
name as one another.  In this way, scripts can generically
refer to tags by name, and their owners will automatically
specifiy which tag is being referred to.

targetname	- the name of this tag
ownername	- the owner of this tag
target		- use to point the tag at something for angles
*/

void ref_link(gentity_t* ent)
{
	if (ent->target)
	{
		//TODO: Find the target and set our angles to that direction
		const gentity_t* target = G_Find(NULL, FOFS(targetname), ent->target);

		if (target)
		{
			vec3_t dir = { 0 };
			//Find the direction to the target
			VectorSubtract(target->s.origin, ent->s.origin, dir);
			VectorNormalize(dir);
			vectoangles(dir, ent->s.angles);

			//FIXME: Does pitch get flipped?
		}
		else
		{
			Com_Printf(S_COLOR_RED"ERROR: ref_tag (%s) has invalid target (%s)\n", ent->targetname, ent->target);
		}
	}

	//Add the tag
	TAG_Add(ent->targetname, ent->ownername, ent->s.origin, ent->s.angles, 16, 0);

	//Delete immediately, cannot be refered to as an entity again
	//NOTE: this means if you wanted to link them in a chain for, say, a path, you can't
	G_FreeEntity(ent);
}

void SP_reference_tag(gentity_t* ent)
{
	if (ent->target)
	{
		//Init cannot occur until all entities have been spawned
		ent->think = ref_link;
		ent->nextthink = level.time + START_TIME_LINK_ENTS;
	}
	else
	{
		ref_link(ent);
	}
}

//kind of hacky, but we have to do this with no dynamic allocation
#define MAX_SHOOTERS		16

typedef struct shooterClient_s
{
	gclient_t cl;
	qboolean inuse;
} shooterClient_t;

static shooterClient_t g_shooterClients[MAX_SHOOTERS];
static qboolean g_shooterClientInit = qfalse;

static gclient_t* G_ClientForShooter(void)
{
	int i = 0;

	if (!g_shooterClientInit)
	{
		//in theory it should be initialized to 0 on the stack, but just in case.
		memset(g_shooterClients, 0, sizeof(shooterClient_t) * MAX_SHOOTERS);
		g_shooterClientInit = qtrue;
	}

	while (i < MAX_SHOOTERS)
	{
		if (!g_shooterClients[i].inuse)
		{
			return &g_shooterClients[i].cl;
		}
		i++;
	}

	Com_Error(ERR_DROP, "No free shooter clients - hit MAX_SHOOTERS");
	return NULL;
}

static void G_FreeClientForShooter(const gclient_t* cl)
{
	int i = 0;
	while (i < MAX_SHOOTERS)
	{
		if (&g_shooterClients[i].cl == cl)
		{
			g_shooterClients[i].inuse = qfalse;
			return;
		}
		i++;
	}
}

void misc_weapon_shooter_fire(gentity_t* self)
{
	FireWeapon(self, self->spawnflags & 1);
	if (self->spawnflags & 2)
	{
		//repeat
		self->think = misc_weapon_shooter_fire;

		if (self->random)
		{
			self->nextthink = level.time + self->wait + (int)(randoms() * self->random);
		}
		else
		{
			self->nextthink = level.time + self->wait;
		}
	}
}

void misc_weapon_shooter_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	if (self->think == misc_weapon_shooter_fire)
	{
		//repeating fire, stop
		self->nextthink = 0;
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
		gentity_t* targ = G_Find(NULL, FOFS(targetname), self->target);
		if (targ)
		{
			self->enemy = targ;
			VectorSubtract(targ->r.currentOrigin, self->r.currentOrigin, self->client->renderInfo.muzzleDir);
			VectorCopy(targ->r.currentOrigin, self->pos1);
			vectoangles(self->client->renderInfo.muzzleDir, self->client->ps.viewangles);
			SetClientViewAngle(self, self->client->ps.viewangles);
			self->nextthink = level.time + FRAMETIME;
		}
		else
		{
			self->enemy = NULL;
		}
	}
}

extern stringID_table_t WPTable[];

void SP_misc_weapon_shooter(gentity_t* self)
{
	char* s = NULL;

	//alloc a client just for the weapon code to use
	self->client = G_ClientForShooter(); //(gclient_s *)trap->Malloc(sizeof(gclient_s), TAG_G_ALLOC, qtrue);

	G_SpawnString("weapon", "", &s);

	//set weapon
	self->s.weapon = self->client->ps.weapon = WP_BLASTER;
	if (s && s[0])
	{
		//use a different weapon
		//added sanity check to prevent a -1 weapon being set
		const int newWeap = GetIDForString(WPTable, s);

		if (newWeap != -1)
		{
			self->s.weapon = self->client->ps.weapon = newWeap;
		}
	}

	RegisterItem(BG_FindItemForWeapon(self->s.weapon));

	//set where our muzzle is
	VectorCopy(self->s.origin, self->client->renderInfo.muzzlePoint);

	//set up to link
	if (self->target)
	{
		self->think = misc_weapon_shooter_aim;
		self->nextthink = level.time + START_TIME_LINK_ENTS;
	}
	else
	{
		//just set aim angles
		VectorCopy(self->s.angles, self->client->ps.viewangles);
		AngleVectors(self->s.angles, self->client->renderInfo.muzzleDir, NULL, NULL);
	}

	//set up to fire when used
	self->use = misc_weapon_shooter_use;

	if (!self->wait)
	{
		self->wait = 500;
	}
}

/*QUAKED misc_weather_zone (0 .5 .8) ?
Determines a region to check for weather contents - will significantly reduce load time
*/
void SP_misc_weather_zone(gentity_t* ent)
{
	G_FreeEntity(ent);
}

void SP_misc_cubemap(gentity_t* ent)
{
	G_FreeEntity(ent);
}

/*QUAKED misc_trip_mine (0.2 0.8 0.2) (-4 -4 -4) (4 4 4) START_ON BROADCAST START_OFF
Place in a map and point the angles at whatever surface you want it to attach to.

START_ON - If you give it a targetname to make it toggle-able, but want it to start on, set this flag
BROADCAST - ONLY USE THIS IF YOU HAVE TO!  causes the trip wire and loop sound to always happen, use this if the beam drops out in certain situations
START_OFF - If you give it a targetname, it will start completely off (laser AND base unit)  until used.

The trip mine will attach to that surface and fire it's beam away from the surface at an angle perpendicular to it.

targetname - starts off, when used, turns on (toggles)

FIXME: sometimes we want these to not be shootable... maybe just put them behind a force field?
*/
void CreateLaserTrap(gentity_t* laser_trap, vec3_t start, gentity_t* owner);
void laserTrapStick(gentity_t* ent, vec3_t endpos, vec3_t normal);
gitem_t* BG_FindItemForAmmo(const ammo_t ammo);

extern void G_MapTripMineSpawn(gentity_t* ent);

void SP_misc_trip_mine(gentity_t* ent)
{
	//pre load the tripmine effects.
	RegisterItem(BG_FindItemForWeapon(WP_TRIP_MINE));

	// the map entity itself becomes the mine, as in SP: on the surface it points at; with a targetname off at the
	// start (START_ON: on, START_OFF: hidden) and turned on and off by being used (g_weapon.c G_MapTripMineSpawn)
	G_MapTripMineSpawn(ent);
}

#define RACK_BLASTER	1
#define RACK_REPEATER	2
#define RACK_ROCKET		4

// A gun or ammo rack's body (2026-12-12, DH: on t2_dpred players walked into the wall racks). As SP's (g_misc_model.cpp)
// it had none, only a point at its origin, which a player passes 15 units to the side of. Now the model's size
// (weaponsrack / weaponsrung.md3: 32 wide, 47 high), square because that is all MP's client can predict (SV_LinkEntity),
// and CONTENTS_BODY: the client predicts it (SOLID or BODY), and G_TryUseWeaponItem's clear-sight trace (MASK_SOLID)
// still reaches the guns that sit in it.
static void G_SetRackBody(gentity_t* ent)
{
	VectorSet(ent->r.mins, -16.0f, -16.0f, 0.0f);
	VectorSet(ent->r.maxs, 16.0f, 16.0f, 47.0f);
}

static void GunRackAddItem(gitem_t* gun, vec3_t org, vec3_t angs, const float ffwd, const float fright, const float fup)
{
	vec3_t fwd = { 0 }, right = { 0 };
	gentity_t* it_ent = G_Spawn();
	qboolean rotate = qtrue;
	const int skill = trap->Cvar_VariableIntegerValue("g_npcspskill");

	AngleVectors(angs, fwd, right, NULL);

	if (it_ent && gun)
	{
		// Set base ammo per type
		if (gun->giType == IT_WEAPON)
		{
			switch (gun->giTag)
			{
			case WP_BLASTER:
				it_ent->count = 15;
				break;
			case WP_REPEATER:
				it_ent->count = 100;
				break;
			case WP_ROCKET_LAUNCHER:
				it_ent->count = 4;
				break;
			default:;
			}
		}
		else
		{
			rotate = qfalse;

			// must deliberately make it small, or else the objects will spawn inside of each other.
			VectorSet(it_ent->r.maxs, 6.75f, 6.75f, 6.75f);
			VectorScale(it_ent->r.maxs, -1, it_ent->r.mins);
		}

		it_ent->spawnflags |= 1; //ITMSF_SUSPEND
		it_ent->classname = G_NewString(gun->classname); //copy it so it can be freed safely
		G_SpawnItem(it_ent, gun);

		if (!it_ent->item)
		{
			//this occurs when this particular weapon has been disabled in this game.
			//The entity has already been freed so just quit.
			return;
		}

		// FinishSpawningItem handles everything, so clear the thinkFunc that was set in G_SpawnItem
		FinishSpawningItem(it_ent);

		if (gun->giType == IT_AMMO)
		{
			if (gun->giTag == AMMO_BLASTER) // I guess this just has to use different logic??
			{
				if (skill >= 2)
				{
					it_ent->count += 10; // give more on higher difficulty because there will be more/harder enemies?
				}
			}
			else
			{
				// scale ammo based on skill
				switch (skill)
				{
				case 0: // do default
					break;
				case 1:
					it_ent->count *= 0.75f;
					break;
				case 2:
					it_ent->count *= 0.5f;
					break;
				default:;
				}
			}
		}
		else if (gun->giType == IT_WEAPON)
		{
			//count as dropped weapon to prevent the magical respawn effects
			it_ent->s.eFlags |= EF_DROPPEDWEAPON;
			// ...but it stays on the rack (2026-12-12): G_RunItem took a dropped weapon (FL_DROPPED_ITEM, below) away one
			// second into the map with g_remove_unused_weapons, so every rack stood empty. SP never removes them.
			it_ent->TimeOfWeaponDrop = INT_MAX;
		}

		it_ent->nextthink = 0;

		VectorCopy(org, it_ent->s.origin);
		VectorMA(it_ent->s.origin, fright, right, it_ent->s.origin);
		VectorMA(it_ent->s.origin, ffwd, fwd, it_ent->s.origin);
		it_ent->s.origin[2] += fup;

		if (gun->giType == IT_WEAPON)
		{
			//guns need to be up a little bit more
			it_ent->s.origin[2] += 10;
		}

		VectorCopy(angs, it_ent->s.angles);

		// by doing this, we can force the amount of ammo we desire onto the weapon for when it gets picked-up
		it_ent->flags |= FL_DROPPED_ITEM;
		it_ent->physicsBounce = 0.1f;

		for (int t = 0; t < 3; t++)
		{
			if (rotate)
			{
				if (t == YAW)
				{
					it_ent->s.angles[t] = AngleNormalize180(it_ent->s.angles[t] + 180 + randoms() * 14);
				}
				else if (t == PITCH && gun->giType == IT_WEAPON)
				{
					it_ent->s.angles[t] = AngleNormalize180(it_ent->s.angles[t] + randoms() * 4 - 75);
				}
				else
				{
					it_ent->s.angles[t] = AngleNormalize180(it_ent->s.angles[t] + randoms() * 4);
				}
			}
			else
			{
				if (t == YAW)
				{
					it_ent->s.angles[t] = AngleNormalize180(it_ent->s.angles[t] + 90 + randoms() * 4);
				}
			}
		}

		G_SetAngles(it_ent, it_ent->s.angles);
		G_SetOrigin(it_ent, it_ent->s.origin);
		trap->LinkEntity((sharedEntity_t*)it_ent);
	}
}

/*QUAKED misc_model_gun_rack (1 0 0.25) (-14 -14 -4) (14 14 30) BLASTER REPEATER ROCKET
model="models/map_objects/kejim/weaponsrack.md3"

NOTE: can mix and match these spawnflags to get multi-weapon racks.  If only one type is checked the rack will be full of those weapons
BLASTER - Puts one or more blaster guns on the rack.
REPEATER - Puts one or more repeater guns on the rack.
ROCKET - Puts one or more rocket launchers on the rack.
*/
void SP_misc_model_gun_rack(gentity_t* ent)
{
	gitem_t* blaster = NULL, * repeater = NULL, * rocket = NULL;
	int ct = 0;
	float ofz[3] = { 0 };
	gitem_t* itemList[3] = { 0 };

	// If BLASTER is checked...or nothing is checked then we'll do blasters
	if (ent->spawnflags & RACK_BLASTER || !(ent->spawnflags & (RACK_BLASTER | RACK_REPEATER | RACK_ROCKET)))
	{
		blaster = BG_FindItemForWeapon(WP_BLASTER);
	}

	if (ent->spawnflags & RACK_REPEATER)
	{
		repeater = BG_FindItemForWeapon(WP_REPEATER);
	}

	if (ent->spawnflags & RACK_ROCKET)
	{
		rocket = BG_FindItemForWeapon(WP_ROCKET_LAUNCHER);
	}

	//---------weapon types
	if (blaster)
	{
		ofz[ct] = 23.0f;
		itemList[ct++] = blaster;
	}

	if (repeater)
	{
		ofz[ct] = 24.5f;
		itemList[ct++] = repeater;
	}

	if (rocket)
	{
		ofz[ct] = 25.5f;
		itemList[ct++] = rocket;
	}

	if (ct) //..should always have at least one item on their, but just being safe
	{
		for (; ct < 3; ct++)
		{
			ofz[ct] = ofz[0];
			itemList[ct] = itemList[0]; // first weapon ALWAYS propagates to fill up the shelf
		}
	}

	// now actually add the items to the shelf...validate that we have a list to add
	if (ct)
	{
		for (int i = 0; i < ct; i++)
		{
			GunRackAddItem(itemList[i], ent->s.origin, ent->s.angles, randoms() * 2, (i - 1) * 9 + randoms() * 2,
				ofz[i]);
		}
	}

	ent->s.modelIndex = G_model_index("models/map_objects/kejim/weaponsrack.md3");

	G_SetOrigin(ent, ent->s.origin);
	G_SetAngles(ent, ent->s.angles);

	G_SetRackBody(ent);
	ent->r.contents = CONTENTS_BODY; // (SP: SOLID)
	ent->s.eFlags |= EF_RADAROBJECT;
	ent->s.genericenemyindex = G_IconIndex("gfx/mp/siegeicons/desert/weapon_recharge");

	trap->LinkEntity((sharedEntity_t*)ent);
}

#define RACK_METAL_BOLTS	2
#define RACK_ROCKETS		4
#define RACK_WEAPONS		8
#define RACK_HEALTH			16
#define RACK_PWR_CELL		32
#define RACK_NO_FILL		64
// AMMO RACK!!
static void spawn_rack_goods(gentity_t* ent)
{
	gitem_t* blaster = NULL, * metal_bolts = NULL, * rockets = NULL, * it = NULL;
	gitem_t* am_blaster = NULL, * am_metal_bolts = NULL, * am_rockets = NULL, * am_pwr_cell = NULL;
	gitem_t* health = NULL;
	int pos = 0, ct = 0;
	gitem_t* itemList[4] = { 0 };
	// allocating 4, but we only use 3.  done so I don't have to validate that the array isn't full before I add another

	trap->UnlinkEntity((sharedEntity_t*)ent);

	// If BLASTER is checked...or nothing is checked then we'll do blasters
	if (ent->spawnflags & RACK_BLASTER || !(ent->spawnflags & (RACK_BLASTER | RACK_METAL_BOLTS | RACK_ROCKETS |
		RACK_PWR_CELL)))
	{
		if (ent->spawnflags & RACK_WEAPONS)
		{
			blaster = BG_FindItemForWeapon(WP_BLASTER);
		}
		am_blaster = BG_FindItemForAmmo(AMMO_BLASTER);
	}

	if (ent->spawnflags & RACK_METAL_BOLTS)
	{
		if (ent->spawnflags & RACK_WEAPONS)
		{
			metal_bolts = BG_FindItemForWeapon(WP_REPEATER);
		}
		am_metal_bolts = BG_FindItemForAmmo(AMMO_METAL_BOLTS);
	}

	if (ent->spawnflags & RACK_ROCKETS)
	{
		if (ent->spawnflags & RACK_WEAPONS)
		{
			rockets = BG_FindItemForWeapon(WP_ROCKET_LAUNCHER);
		}
		am_rockets = BG_FindItemForAmmo(AMMO_ROCKETS);
	}

	if (ent->spawnflags & RACK_PWR_CELL)
	{
		am_pwr_cell = BG_FindItemForAmmo(AMMO_POWERCELL);
	}

	if (ent->spawnflags & RACK_HEALTH)
	{
		health = BG_FindItem("item_medpak_instant");
		RegisterItem(health);
	}

	//---------Ammo types
	if (am_blaster)
	{
		itemList[ct++] = am_blaster;
	}

	if (am_metal_bolts)
	{
		itemList[ct++] = am_metal_bolts;
	}

	if (am_pwr_cell)
	{
		itemList[ct++] = am_pwr_cell;
	}

	if (am_rockets)
	{
		itemList[ct++] = am_rockets;
	}

	if (!(ent->spawnflags & RACK_NO_FILL) && ct)
		//double negative..should always have at least one item on there, but just being safe
	{
		for (; ct < 3; ct++)
		{
			itemList[ct] = itemList[0]; // first item ALWAYS propagates to fill up the shelf
		}
	}

	// now actually add the items to the shelf...validate that we have a list to add
	if (ct)
	{
		for (int i = 0; i < ct; i++)
		{
			GunRackAddItem(itemList[i], ent->s.origin, ent->s.angles, randoms() * 0.5f, (i - 1) * 8, 7.0f);
		}
	}

	// -----Weapon option
	if (ent->spawnflags & RACK_WEAPONS)
	{
		float v_off = 0;
		if (!(ent->spawnflags & (RACK_BLASTER | RACK_METAL_BOLTS | RACK_ROCKETS | RACK_PWR_CELL)))
		{
			// nothing was selected, so we assume blaster pack
			it = blaster;
		}
		else
		{
			// if weapon is checked...and so are one or more ammo types, then pick a random weapon to display..always give weaker weapons first
			if (blaster)
			{
				it = blaster;
				v_off = 25.5f;
			}
			else if (metal_bolts)
			{
				it = metal_bolts;
				v_off = 27.0f;
			}
			else if (rockets)
			{
				it = rockets;
				v_off = 28.0f;
			}
		}

		if (it)
		{
			// since we may have to put up a health pack on the shelf, we should know where we randomly put
			//	the gun so we don't put the pack on the same spot..so pick either the left or right side
			pos = randoms() > .5 ? -1 : 1;

			GunRackAddItem(it, ent->s.origin, ent->s.angles, randoms() * 2, (randoms() * 6 + 4) * pos, v_off);
		}
	}

	// ------Medpack
	if (ent->spawnflags & RACK_HEALTH && health)
	{
		if (!pos)
		{
			// we haven't picked a side already...
			pos = randoms() > .5 ? -1 : 1;
		}
		else
		{
			// switch to the opposite side
			pos *= -1;
		}

		GunRackAddItem(health, ent->s.origin, ent->s.angles, randoms() * 0.5f, (randoms() * 4 + 4) * pos, 24);
	}

	ent->s.modelIndex = G_model_index("models/map_objects/kejim/weaponsrung.md3");

	G_SetOrigin(ent, ent->s.origin);
	G_SetAngles(ent, ent->s.angles);

	trap->LinkEntity((sharedEntity_t*)ent);
}

/*QUAKED misc_model_ammo_rack (1 0 0.25) (-14 -14 -4) (14 14 30) BLASTER METAL_BOLTS ROCKETS WEAPON HEALTH PWR_CELL NO_FILL
model="models/map_objects/kejim/weaponsrung.md3"

NOTE: can mix and match these spawnflags to get multi-ammo racks.  If only one type is checked the rack will be full of that ammo.  Only three ammo packs max can be displayed.

BLASTER - Adds one or more ammo packs that are compatible with Blasters and the Bryar pistol.
METAL_BOLTS - Adds one or more metal bolt ammo packs that are compatible with the heavy repeater and the flechette gun
ROCKETS - Puts one or more rocket packs on a rack.
WEAPON - adds a weapon matching a selected ammo type to the rack.
HEALTH - adds a health pack to the top shelf of the ammo rack
PWR_CELL - Adds one or more power cell packs that are compatible with the Disuptor, bowcaster, and demp2
NO_FILL - Only puts selected ammo on the rack, it never fills up all three slots if only one or two items were checked
*/

void SP_misc_model_ammo_rack(gentity_t* ent)
{
	// If BLASTER is checked...or nothing is checked then we'll do blasters
	if (ent->spawnflags & RACK_BLASTER || !(ent->spawnflags & (RACK_BLASTER | RACK_METAL_BOLTS | RACK_ROCKETS |
		RACK_PWR_CELL)))
	{
		if (ent->spawnflags & RACK_WEAPONS)
		{
			RegisterItem(BG_FindItemForWeapon(WP_BLASTER));
		}
		RegisterItem(BG_FindItemForAmmo(AMMO_BLASTER));
	}

	if (ent->spawnflags & RACK_METAL_BOLTS)
	{
		if (ent->spawnflags & RACK_WEAPONS)
		{
			RegisterItem(BG_FindItemForWeapon(WP_REPEATER));
		}
		RegisterItem(BG_FindItemForAmmo(AMMO_METAL_BOLTS));
	}

	if (ent->spawnflags & RACK_ROCKETS)
	{
		if (ent->spawnflags & RACK_WEAPONS)
		{
			RegisterItem(BG_FindItemForWeapon(WP_ROCKET_LAUNCHER));
		}
		RegisterItem(BG_FindItemForAmmo(AMMO_ROCKETS));
	}

	if (ent->spawnflags & RACK_PWR_CELL)
	{
		RegisterItem(BG_FindItemForAmmo(AMMO_POWERCELL));
	}

	if (ent->spawnflags & RACK_HEALTH)
	{
		RegisterItem(BG_FindItem("item_medpak_instant"));
	}

	ent->think = spawn_rack_goods;
	ent->nextthink = level.time + 100;

	G_SetOrigin(ent, ent->s.origin);
	G_SetAngles(ent, ent->s.angles);

	G_SetRackBody(ent);
	ent->r.contents = CONTENTS_SHOTCLIP | CONTENTS_PLAYERCLIP | CONTENTS_MONSTERCLIP | CONTENTS_BOTCLIP | CONTENTS_BODY;
	//CONTENTS_SOLID;//so use traces can go through them
	ent->s.eFlags |= EF_RADAROBJECT;
	ent->s.genericenemyindex = G_IconIndex("gfx/mp/siegeicons/desert/weapon_recharge");

	trap->LinkEntity((sharedEntity_t*)ent);
}

#define DROP_MEDPACK	1
#define DROP_SHIELDS	2
#define DROP_BACTA		4
#define DROP_BATTERIES	8
/*
-------------------------
misc_camera: a security camera a player looks through (ported from SP, g_misc.cpp)

As SP the camera becomes the view entity of the player who uses it (ps.viewEntity, G_SetViewEntity in g_active.c): his
own picture only. Every player looks through the camera he chose, or through none, goes on to the next one (target2)
and comes back by himself. (Until 2026-12-09 the one cutscene camera showed it: one player used a console and every
player's picture went to the camera, all of them held as in a cutscene, and a camera that had been looked through
stayed invisible afterwards.)

A move key or block gives him his own view back, the use key goes on to the next camera. That is asked with each of
his commands (G_MiscCameraPlayerCmd; SP's camera_aim asked the one player's keys every 100 ms).
-------------------------
*/

// The camera's click for the one player who goes into or out of its view. (SP: G_Sound on the player, who hears himself
// at full volume. Here his ears are at the camera meanwhile, so it is played to him alone and from nowhere.)
static void camera_sound(const gentity_t* player, const int soundIndex)
{
	vec3_t at;
	VectorCopy(player->r.currentOrigin, at); // (G_TempEntity takes a non-const vector)
	gentity_t* te = G_TempEntity(at, EV_GLOBAL_SOUND);

	te->s.eventParm = soundIndex;
	te->r.svFlags |= SVF_BROADCAST | SVF_SINGLECLIENT;
	te->r.singleClient = player->s.number;
}

// he gets his own view back
static void camera_leave(gentity_t* self, gentity_t* player)
{
	G_UseTargets2(self, player, self->target4);
	G_ClearViewEntity(player);
	camera_sound(player, self->soundPos2);
}

static void camera_die(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod)
{
	vec3_t ang = { 0 };
	gentity_t* user = NULL;

	//I'm dead so boot the players out of the view if they're in it.
	for (int i = 0; i < level.maxclients; i++)
	{
		gentity_t* player = &g_entities[i];

		if (player->inuse && player->client && player->client->ps.viewEntity == self->s.number)
		{
			camera_leave(self, player);
			if (!user)
			{
				user = player;
			}
		}
	}

	// (SP: the player uses them. Here: one who looked through it, else the player who destroyed it, else the first)
	if (!user)
	{
		user = attacker && attacker->client && attacker->s.number < MAX_CLIENTS ? attacker : &g_entities[0];
	}
	G_UseTargets2(self, user, self->closetarget);

	VectorCopy(self->s.angles, ang);
	ang[0] = 180;
	G_PlayEffectID(G_EffectIndex("sparks/spark"), self->s.origin, ang);

	//bye! (a client that looks through it later shows the broken picture: it is not drawn anymore, cg_draw.c)
	self->takedamage = qfalse;
	self->r.contents = 0;
	self->s.eFlags |= EF_NODRAW;
	self->s.modelIndex = 0;
}

//ported from SP
extern void ICam_Move(vec3_t dest, float duration);
extern void ICam_Pan(vec3_t dest, vec3_t panDirection, float duration);
extern void ICam_Enable(void);

void camera_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	if (!activator || !activator->client || activator->s.number >= MAX_CLIENTS)
	{
		//really only usable by a player (SP: the player. Here: each one for himself)
		return;
	}
	self->painDebounceTime = level.time + self->wait * 1000; //FRAMETIME*5;//don't check for player buttons for 500 ms

	// FIXME: I guess we are allowing them to switch to a dead camera.  Maybe we should conditionally do this though?
	if (activator->client->ps.viewEntity == self->s.number)
	{
		//I'm already viewEntity, or I'm destroyed, find next
		gentity_t* next = NULL;
		if (self->target2 != NULL)
		{
			next = G_Find(NULL, FOFS(targetname), self->target2);
		}
		if (next)
		{
			//found another one
			if (next != self && !Q_stricmp("misc_camera", next->classname))
			{
				//make sure it's another camera
				camera_use(next, other, activator);
			}
		}
		else //if ( self->health > 0 )
		{
			//I was the last (only?) one, clear out the viewentity
			camera_leave(self, activator);
		}
	}
	else
	{
		//set me as view entity
		G_UseTargets2(self, activator, self->target3);
		G_SetViewEntity(activator, self);
		// (the use key that brought him here is still down: the next camera comes when he presses it again)
		activator->client->viewEntityKeysHeld |= 4;
		camera_sound(activator, self->soundPos1);
	}
}

// A player's command while he looks through this camera (g_active.c G_ViewEntityThink), as SP's camera_aim
void G_MiscCameraPlayerCmd(gentity_t* self, gentity_t* player, const usercmd_t* cmd)
{
	gclient_t* client = player->client;

	if (cmd->forwardmove || cmd->rightmove || cmd->upmove || cmd->buttons & BUTTON_BLOCK)
	{
		//player wants to back out of camera
		camera_leave(self, player);
		self->painDebounceTime = level.time + self->wait * 1000;
		//FRAMETIME*5;//don't check for player buttons for 500 ms
		return;
	}
	if (!(cmd->buttons & BUTTON_USE))
	{
		client->viewEntityKeysHeld &= ~4;
	}
	else if (!(client->viewEntityKeysHeld & 4) && self->painDebounceTime < level.time)
	{
		//player pressed use button, wants to cycle to next
		client->viewEntityKeysHeld |= 4;
		camera_use(self, player, player);
	}
}

static void camera_aim(gentity_t* self)
{
	self->nextthink = level.time + FRAMETIME;

	// (SP hides the camera here while the player looks through it and shows it again afterwards. Here the client that
	// looks through it leaves it out by itself, cg_ents.c: the other players still see it.)

	//update my aim
	if (self->target)
	{
		const gentity_t* targ = G_Find(NULL, FOFS(targetname), self->target);
		if (targ)
		{
			vec3_t angles = { 0 }, dir = { 0 };
			VectorSubtract(targ->r.currentOrigin, self->r.currentOrigin, dir);
			vectoangles(dir, angles);
			//FIXME: if a G2 model, do a bone override..???
			VectorCopy(self->r.currentAngles, self->s.apos.trBase);

			for (int i = 0; i < 3; i++)
			{
				angles[i] = AngleNormalize180(angles[i]);
				self->s.apos.trDelta[i] = AngleNormalize180((angles[i] - self->r.currentAngles[i]) * 10);
			}
			//VectorSubtract( angles, self->currentAngles, self->s.apos.trDelta );
			//VectorScale( self->s.apos.trDelta, 10, self->s.apos.trDelta );
			self->s.apos.trTime = level.time;
			self->s.apos.trDuration = FRAMETIME;
			VectorCopy(angles, self->r.currentAngles);

			if (DistanceSquared(self->r.currentAngles, self->pos1) > 0.01f)
				// if it moved at all, start a loop sound? not exactly the "bestest" solution
			{
				self->s.loopSound = G_SoundIndex("sound/movers/objects/cameramove_lp2");
			}
			else
			{
				self->s.loopSound = 0; // not moving so don't bother
			}

			VectorCopy(self->r.currentAngles, self->pos1);
			//G_SetAngles( self, angles );
		}
	}
}

void SP_misc_camera(gentity_t* self)
{
	gentity_t* base = G_Spawn();

	G_SpawnFloat("wait", "0.5", &self->wait);

	if (base)
	{
		//set things up so that the classname for the camera base has a classname
		base->classname = "misc_camera_base";
		base->s.modelIndex = G_model_index("models/map_objects/kejim/impcam_base.md3");
		VectorCopy(self->s.origin, base->s.origin);
		base->s.origin[2] += 16;
		G_SetOrigin(base, base->s.origin);
		G_SetAngles(base, self->s.angles);
		trap->LinkEntity((sharedEntity_t*)base);
	}
	self->s.modelIndex = G_model_index("models/map_objects/kejim/impcam.md3");
	self->soundPos1 = G_SoundIndex("sound/movers/camera_on.mp3");
	self->soundPos2 = G_SoundIndex("sound/movers/camera_off.mp3");
	G_SoundIndex("sound/movers/objects/cameramove_lp2");

	G_SetOrigin(self, self->s.origin);
	G_SetAngles(self, self->s.angles);
	self->s.apos.trType = TR_LINEAR_STOP; //TR_INTERPOLATE;//
	self->alt_fire = qtrue;
	VectorSet(self->r.mins, -8, -8, -12);
	VectorSet(self->r.maxs, 8, 8, 0);
	self->r.contents = CONTENTS_SOLID;
	trap->LinkEntity((sharedEntity_t*)self);

	if (self->spawnflags & 1) // VULNERABLE
	{
		self->takedamage = qtrue;
	}

	self->health = 10;
	self->die = camera_die;

	self->use = camera_use;

	self->think = camera_aim;
	self->nextthink = level.time + START_TIME_LINK_ENTS;
}

/*
-------------------------
misc_spotlight (SP's g_turret.cpp, 2026-11-19, DH: artus_mine's search lights were missing in MP)

MP had it as a security camera (camera_aim): no light, and using it (artus_mine's switch, "search_light") put the
player in its camera view. As SP: it keeps pointing at its target (a func_train going round), the client draws its
light cone and a light where it lands (EF_ALT_FIRING, s.angles2[0] = the beam's length, cg_ents.c), and a player in
that light (140 units) fires its target2. Using it turns it off or on.

  START_OFF - starts off
  targetname - toggles it on/off
  target - what it points at
  target2 - what to use when it finds a player
-------------------------
*/
static void spotlight_think(gentity_t* ent)
{
	vec3_t dir = { 0 }, end = { 0 };
	trace_t tr = { 0 };
	int i = 0;

	if (!ent->genericValue1 || !ent->enemy || !ent->enemy->inuse)
	{
		ent->s.eFlags &= ~EF_ALT_FIRING;
		return;
	}

	// the client draws the light cone
	ent->s.eFlags |= EF_ALT_FIRING;

	VectorSubtract(ent->enemy->r.currentOrigin, ent->r.currentOrigin, dir);
	VectorNormalize(dir);
	vectoangles(dir, ent->s.apos.trBase);
	ent->s.apos.trType = TR_INTERPOLATE;
	VectorCopy(ent->s.apos.trBase, ent->r.currentAngles);

	VectorMA(ent->r.currentOrigin, 2048, dir, end); // just pick some max trace distance
	trap->Trace(&tr, ent->r.currentOrigin, vec3_origin, vec3_origin, end, ent->s.number, CONTENTS_SOLID, qfalse, 0, 0);

	ent->radius = tr.fraction * 2048.0f;
	ent->s.angles2[0] = ent->radius;

	if (tr.fraction < 1.0f && ent->target2)
	{
		for (i = 0; i < MAX_CLIENTS; i++)
		{
			gentity_t* player = &g_entities[i];

			if (!player->inuse || !player->client || player->health <= 0
				|| player->client->sess.sessionTeam == TEAM_SPECTATOR)
			{
				continue;
			}
			if (DistanceSquared(tr.endpos, player->r.currentOrigin) < 140 * 140)
			{
				// found a player in the light
				G_UseTargets2(ent, player, ent->target2);
				break;
			}
		}
	}

	ent->nextthink = level.time + 50;
}

static void spotlight_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	if (!self->genericValue1)
	{
		self->genericValue1 = 1;
		self->think = spotlight_think;
		self->nextthink = level.time + FRAMETIME;
	}
	else
	{
		self->genericValue1 = 0;
		self->s.eFlags &= ~EF_ALT_FIRING;
	}
}

static void spotlight_link(gentity_t* ent)
{
	gentity_t* target = G_Find(NULL, FOFS(targetname), ent->target);

	if (!target)
	{
		Com_Printf(S_COLOR_RED "ERROR: spotlight_link: bogus target %s\n", ent->target);
		G_FreeEntity(ent);
		return;
	}

	ent->enemy = target;
	ent->think = spotlight_think;

	if (ent->spawnflags & 1)
	{
		// start off
		ent->genericValue1 = 0;
		ent->s.eFlags &= ~EF_ALT_FIRING;
	}
	else
	{
		ent->genericValue1 = 1;
		ent->nextthink = level.time + FRAMETIME;
	}
}

void SP_misc_spotlight(gentity_t* self)
{
	if (!self->target)
	{
		Com_Printf(S_COLOR_RED "ERROR: misc_spotlight must have a target\n");
		G_FreeEntity(self);
		return;
	}

	G_SetAngles(self, self->s.angles);
	G_SetOrigin(self, self->s.origin);

	self->s.modelIndex = G_model_index("models/map_objects/imp_mine/spotlight.md3");

	G_SpawnInt("health", "300", &self->health);

	// the light cone, drawn by the client
	G_EffectIndex("env/light_cone");

	VectorSet(self->r.mins, -10, -10, 0);
	VectorSet(self->r.maxs, 10, 10, 10);
	self->r.contents = CONTENTS_BODY;
	self->use = spotlight_use;

	// the thing it points at may not have spawned yet
	self->think = spotlight_link;
	self->nextthink = level.time + 100;

	trap->LinkEntity((sharedEntity_t*)self);
}

/*QUAKED misc_model_ghoul (1 0 0) (-16 -16 -37) (16 16 32)
SP's (2026-11-19: artus_mine's comlink on the table had no spawn function in MP): a ghoul2 model that sits there.
"model" - the .glm model
*/
void SP_misc_model_ghoul(gentity_t* ent)
{
	if (!ent->model || !ent->model[0])
	{
		Com_Printf(S_COLOR_RED "ERROR: misc_model_ghoul at %s has no model\n", vtos(ent->s.origin));
		G_FreeEntity(ent);
		return;
	}

	ent->s.modelIndex = G_model_index(ent->model);
	ent->s.modelGhoul2 = 1;
	ent->s.g2radius = 64;

	G_SetOrigin(ent, ent->s.origin);
	G_SetAngles(ent, ent->s.angles);
	VectorSet(ent->r.mins, -16, -16, -16);
	VectorSet(ent->r.maxs, 16, 16, 16);
	trap->LinkEntity((sharedEntity_t*)ent);
}

/*QUAKED fx_target_beam (1 0.5 0.5) (-8 -8 -8) (8 8 8) STARTOFF OPEN NO_KNOCKBACK ONE_SHOT NO_IMPACT
SP's (g_fx.cpp, 2026-11-19: kejim_base's laser grid, lasers_good / lasers_bad, had no spawn function in MP): a beam
from it to its target (an info_null or a moving entity) that damages what it hits each frame.
STARTOFF - must be used before it's on
OPEN - drawn all the way to the target, whatever the trace hits
NO_KNOCKBACK - its damage does no knockback
ONE_SHOT - fires once each time it is used
NO_IMPACT - no impact effect
"fxFile2" - the impact effect (default "env/targ_beam_impact")
"wait" - if always on, seconds between blasts (default / min one frame), -1 never again
"random" - seconds added to / taken from "wait"
"damage" - damage per frame
"target" - what it points at (you MUST have this)
SP draws it with an event each frame it fires. Here it is an ET_BEAM entity (s.generic1 = 1) the client draws while it
is firing (cg_ents.c CG_TargetBeam): s.time when it last fired, s.origin2 the end, s.angles2 the impact normal and
s.time2 the impact effect. Its damage is its own, not whoever switched it on (a player switching it would otherwise
make it harmless to his team mates).
*/
#define TARGET_BEAM_MARK	1

static void fx_target_beam_think(gentity_t* self);

static void fx_target_beam_set_debounce(gentity_t* self)
{
	const int rnd = (int)self->random;

	if (self->wait >= FRAMETIME)
	{
		self->attackDebounceTime = level.time + (int)self->wait + Q_irand(-rnd, rnd);
	}
	else if (self->wait < 0)
	{
		self->use = NULL;
	}
	else
	{
		self->attackDebounceTime = level.time + FRAMETIME + Q_irand(-rnd, rnd);
	}
}

static void fx_target_beam_fire(gentity_t* self)
{
	trace_t tr = { 0 };
	vec3_t dir = { 0 }, org = { 0 }, end = { 0 };

	if (self->enemy && self->enemy->inuse)
	{
		VectorCopy(self->enemy->r.currentOrigin, org);
	}
	else
	{
		// an info_null (gone after the first second): the point it was at
		self->enemy = NULL;
		VectorCopy(self->pos2, org);
	}

	VectorSubtract(org, self->r.currentOrigin, dir);
	VectorNormalize(dir);

	trap->Trace(&tr, self->r.currentOrigin, NULL, NULL, org, self->s.number, MASK_SHOT, qfalse, 0, 0);

	if (self->spawnflags & 2)
	{
		VectorCopy(org, end); // OPEN
	}
	else
	{
		VectorCopy(tr.endpos, end);
	}

	if (tr.fraction < 1.0f && tr.entityNum < ENTITYNUM_WORLD && self->damage)
	{
		gentity_t* victim = &g_entities[tr.entityNum];

		if (victim->inuse && victim->takedamage)
		{
			G_Damage(victim, self, self, dir, tr.endpos, self->damage, self->spawnflags & 4 ? DAMAGE_NO_KNOCKBACK : 0,
				MOD_UNKNOWN);
		}
	}

	VectorCopy(end, self->s.origin2);
	if (self->spawnflags & 2)
	{
		VectorScale(dir, -1, self->s.angles2);
	}
	else
	{
		VectorCopy(tr.plane.normal, self->s.angles2);
	}
	self->s.time = level.time;

	self->think = fx_target_beam_think;
	self->nextthink = level.time + FRAMETIME;
}

static void fx_target_beam_think(gentity_t* self)
{
	if (self->attackDebounceTime > level.time)
	{
		self->nextthink = level.time + FRAMETIME;
		return;
	}

	fx_target_beam_set_debounce(self);
	fx_target_beam_fire(self);
}

static void fx_target_beam_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	if (self->spawnflags & 8)
	{
		// ONE_SHOT
		fx_target_beam_fire(self);
		self->think = NULL;
		self->nextthink = 0;
	}
	else if (!self->think)
	{
		self->think = fx_target_beam_think;
		self->nextthink = level.time + 50;
	}
	else
	{
		self->think = NULL;
		self->nextthink = 0;
	}

	self->activator = activator;
}

static void fx_target_beam_link(gentity_t* self)
{
	gentity_t* target = self->target && self->target[0] ? G_Find(NULL, FOFS(targetname), self->target) : NULL;
	vec3_t dir = { 0 };

	if (!target)
	{
		Com_Printf("fx_target_beam at %s: unable to find target %s\n", vtos(self->s.origin), self->target ? self->target : "(none)");
		G_FreeEntity(self);
		return;
	}

	self->attackDebounceTime = level.time;

	if (!target->classname || Q_stricmp("info_null", target->classname))
	{
		self->enemy = target; // follows it
	}
	VectorCopy(target->r.currentOrigin, self->pos2);
	VectorCopy(target->r.currentOrigin, self->s.origin2);
	VectorSubtract(target->r.currentOrigin, self->r.currentOrigin, dir);
	VectorNormalize(dir);
	VectorCopy(dir, self->s.angles2);

	self->think = NULL;
	self->nextthink = 0;
	if (!(self->spawnflags & 1) && !(self->spawnflags & 8))
	{
		// on (not STARTOFF or ONE_SHOT)
		self->think = fx_target_beam_think;
		self->nextthink = level.time + FRAMETIME;
	}

	self->use = fx_target_beam_use;
	trap->LinkEntity((sharedEntity_t*)self);
}

void SP_fx_target_beam(gentity_t* ent)
{
	char* fx2 = NULL;

	G_SetOrigin(ent, ent->s.origin);

	ent->wait *= 1000;
	ent->random *= 1000;

	G_SpawnInt("damage", "0", &ent->damage);

	ent->s.eType = ET_BEAM;
	ent->s.generic1 = TARGET_BEAM_MARK;
	ent->s.time = 0;
	ent->s.time2 = 0;
	if (!(ent->spawnflags & 16))
	{
		G_SpawnString("fxFile2", "env/targ_beam_impact", &fx2);
		ent->s.time2 = G_EffectIndex(fx2);
	}

	ent->activator = ent;
	ent->r.contents = 0;
	VectorSet(ent->r.mins, -8, -8, -8);
	VectorSet(ent->r.maxs, 8, 8, 8);

	ent->think = fx_target_beam_link;
	ent->nextthink = level.time + START_TIME_LINK_ENTS;

	trap->LinkEntity((sharedEntity_t*)ent);
}

/*QUAKED fx_cloudlayer (1 0.3 0.5) (-8 -8 -8) (8 8 8) TUBE ALT
SP's (g_fx.cpp, 2026-11-19: bespin_undercity's clouds below had no spawn function in MP): a scalable scrolling cloud
layer.
TUBE - with a tube opening in the middle, must have an INNER radius also
ALT - a slightly different shader, good for two layers sort of close together
"radius" - outer radius (default 2048)
"random" - inner radius (default 128), only for TUBE
"wait" - curvature out to the edge (default 0): 1 = small up, 3 = up more, -1 = small down, -3 = down more
An ET_BEAM entity with s.generic1 2 the client draws (cg_ents.c CG_Clouds, the renderer's RT_CLOUDS): s.angles2 holds
radius, inner radius and curvature, s.time2 the TUBE / ALT flags. Sent to everyone (it is huge and well below them).
*/
void SP_fx_cloudlayer(gentity_t* ent)
{
	// this effect is never played, it just caches the shaders the cgame needs (as SP)
	G_EffectIndex("world/haze_cache");

	G_SpawnFloat("radius", "2048", &ent->radius);
	G_SpawnFloat("random", "128", &ent->random);
	G_SpawnFloat("wait", "0", &ent->wait);

	G_SetOrigin(ent, ent->s.origin);

	ent->s.eType = ET_BEAM;
	ent->s.generic1 = 2; // a cloud layer
	ent->s.angles2[0] = ent->radius;
	ent->s.angles2[1] = ent->random;
	ent->s.angles2[2] = ent->wait;
	ent->s.time2 = ent->spawnflags & 3;

	ent->r.contents = 0;
	ent->r.svFlags |= SVF_BROADCAST;
	VectorSet(ent->r.maxs, 200, 200, 200);
	VectorScale(ent->r.maxs, -1, ent->r.mins);

	trap->LinkEntity((sharedEntity_t*)ent);
}

/*QUAKED misc_model_welder (1 0 0) (-16 -16 -16) (16 16 16) START_OFF
SP's (2026-11-19: cairn_assembly's welding arm had no spawn function in MP).
model="models/map_objects/cairn/welder.md3"
When on, sparks and burns (10 within 45) at its *flash point every 200 ms.
START_OFF - starts off, using it toggles it on / off
The scripts swing it around with move (it becomes a mover, cg_ents.c CG_Mover draws its ghoul2 model); the *flash
point is found on the server's copy of the model.
*/
#define WELDER_START_OFF	1

static void welder_think(gentity_t* self)
{
	mdxaBone_t boltMatrix = { 0 };
	vec3_t org = { 0 }, dir = { 0 }, ang = { 0 };

	self->nextthink = level.time + 200;

	if (!self->ghoul2 || self->genericValue6 < 0)
	{
		return;
	}

	trap->G2API_GetBoltMatrix(self->ghoul2, 0, self->genericValue6, &boltMatrix, self->r.currentAngles,
		self->r.currentOrigin, level.time, NULL, self->modelScale);
	BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, org);

	// the sparks face inwards
	VectorSubtract(self->r.currentOrigin, org, dir);
	VectorNormalize(dir);
	vectoangles(dir, ang);

	G_Sound(self, CHAN_AUTO, self->noise_index);
	G_PlayEffectID(self->genericValue7, org, ang);
	g_radius_damage(org, self, 10, 45, self, self, MOD_UNKNOWN);
}

static void welder_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	// toggle on and off
	self->spawnflags ^= WELDER_START_OFF;

	if (self->spawnflags & WELDER_START_OFF)
	{
		self->nextthink = 0;
	}
	else
	{
		self->nextthink = level.time + FRAMETIME;
	}
}

void SP_misc_model_welder(gentity_t* ent)
{
	G_SetOrigin(ent, ent->s.origin);
	G_SetAngles(ent, ent->s.angles);

	ent->s.eType = ET_GENERAL;
	ent->s.modelIndex = G_model_index("models/map_objects/cairn/welder.glm");
	ent->s.modelGhoul2 = 1;
	ent->s.g2radius = 255; // its arm reaches about 352 from its origin (SP's 400 is more than the net field holds)
	VectorSet(ent->modelScale, 1, 1, 1);

	// it swings round its origin: the whole circle, for its PVS
	VectorSet(ent->r.mins, -384, -384, -16);
	VectorSet(ent->r.maxs, 384, 384, 64);
	ent->r.contents = 0;
	ent->takedamage = qfalse;

	ent->noise_index = G_SoundIndex("sound/movers/objects/welding.wav");
	ent->genericValue7 = G_EffectIndex("sparks/blueWeldSparks");

	trap->G2API_InitGhoul2Model(&ent->ghoul2, "models/map_objects/cairn/welder.glm", 0, 0, 0, 0, 0);
	ent->genericValue6 = ent->ghoul2 ? trap->G2API_AddBolt(ent->ghoul2, 0, "*flash") : -1;

	ent->use = welder_use;
	ent->think = welder_think;
	ent->nextthink = ent->spawnflags & WELDER_START_OFF ? 0 : level.time + 1000;

	trap->LinkEntity((sharedEntity_t*)ent);
}

/*QUAKED misc_model_jabba_cam (1 0 0) ( 0 -8 0) (60 8 16) EXTENDED
SP's (2026-11-19: ns_hideout's door camera had no spawn function in MP).
model="models/map_objects/nar_shaddar/jabacam.md3"
The eye camera that pops out of Jabba's front door.
EXTENDED - starts out
"targetname" - toggles it out / in
SP plays its glm's pop out animation; here it shows (out) or hides (in).
*/
static void jabba_cam_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	self->spawnflags ^= 1;

	if (self->spawnflags & 1)
	{
		self->s.eFlags &= ~EF_NODRAW;
	}
	else
	{
		self->s.eFlags |= EF_NODRAW;
	}
}

void SP_misc_model_jabba_cam(gentity_t* ent)
{
	G_SetOrigin(ent, ent->s.origin);
	G_SetAngles(ent, ent->s.angles);

	ent->s.eType = ET_GENERAL;
	if (ent->model && ent->model[0])
	{
		ent->s.modelIndex = G_model_index(ent->model);
	}
	else
	{
		ent->s.modelIndex = G_model_index("models/map_objects/nar_shaddar/jabacam/jabacam.glm");
		ent->s.modelGhoul2 = 1;
		ent->s.g2radius = 150;
	}

	VectorSet(ent->r.mins, -60, -8, 0);
	VectorSet(ent->r.maxs, 60, 8, 16);
	ent->r.contents = 0;
	ent->takedamage = qfalse;

	if (!(ent->spawnflags & 1))
	{
		ent->s.eFlags |= EF_NODRAW;
	}
	ent->use = jabba_cam_use;

	trap->LinkEntity((sharedEntity_t*)ent);
}

/*QUAKED misc_security_panel (0 .5 .8) (-8 -8 -8) (8 8 8) x x x x x x x INACTIVE
model="models/map_objects/kejim/sec_panel.md3"
A model that just sits there and opens when a player uses it and has right key

INACTIVE - Start off, has to be activated to be usable

"message"	name of the key player must have
"target"	thing to use when successfully opened
"target2"	thing to use when player uses the panel without the key
*/
// The players' keys (Missions). SP keeps them on its one player: up to five security keys, each with its name, and
// any number of supply ("goodie") keys. Here the players hold them together - whoever of them took a key, any of
// them opens with it. (Until 2026-12-09 the pool was a single name: on kejim_base, where four keys are out at once,
// every key taken threw the one before away. 2026-12-07: it had been 10 chars with the name strcpy'd in -
// t2_rancor's "prisonerKey1" ran over the end.)
#define KEYPOOL_MAX 5 // SP's MAX_SECURITY_KEYS
static char KeyPool[KEYPOOL_MAX][MAX_QPATH];
static int GoodieKeys = 0; // supply keys held

void INV_KeysReset(void)
{
	// a new map: no key comes along, as in SP
	memset(KeyPool, 0, sizeof KeyPool);
	GoodieKeys = 0;
}

qboolean INV_GoodieKeyGive(const gentity_t* target)
{
	if (!target || !target->client)
	{
		return qfalse;
	}
	GoodieKeys++;
	return qtrue;
}

qboolean INV_GoodieKeyTake(void)
{
	if (GoodieKeys > 0)
	{
		GoodieKeys--;
		return qtrue;
	}
	//had no keys
	return qfalse;
}

qboolean INV_SecurityKeyGive(const gentity_t* target, const char* keyname)
{
	if (!target || !target->client || !keyname)
	{
		return qfalse;
	}
	for (int i = 0; i < KEYPOOL_MAX; i++)
	{
		if (!KeyPool[i][0])
		{
			//fill in the first empty slot we find with this key
			Q_strncpyz(KeyPool[i], keyname, sizeof KeyPool[i]);
			return qtrue;
		}
	}
	//couldn't find an empty slot
	return qfalse;
}

qboolean INV_SecurityKeyCheck(const char* keyname)
{
	if (!keyname || !keyname[0])
	{
		return qfalse;
	}
	for (int i = 0; i < KEYPOOL_MAX; i++)
	{
		if (KeyPool[i][0] && !Q_stricmp(keyname, KeyPool[i]))
		{
			return qtrue;
		}
	}
	return qfalse;
}

// the players' keys, for a look from outside (missionents)
void INV_KeysPrint(void)
{
	trap->Print("keys: supply %i, security", GoodieKeys);
	for (int i = 0; i < KEYPOOL_MAX; i++)
	{
		if (KeyPool[i][0])
		{
			trap->Print(" \"%s\"", KeyPool[i]);
		}
	}
	trap->Print("\n");
}

// takes one key of that name away; without a name, every key
void INV_SecurityKeyTake(const char* keyname)
{
	for (int i = 0; i < KEYPOOL_MAX; i++)
	{
		if (!keyname)
		{
			KeyPool[i][0] = 0;
		}
		else if (KeyPool[i][0] && !Q_stricmp(keyname, KeyPool[i]))
		{
			KeyPool[i][0] = 0;
			return;
		}
	}
}

// (not a Mission: the panel as it was here - it opens when a player with the key walks into it)
static void panel_touch(gentity_t* self, gentity_t* other, trace_t* trace)
{
	if (self->genericValue1 < level.time)
	{
		if (INV_SecurityKeyCheck(self->message))
		{
			//we have the key to this door.
			//for now, just unlock when used
			G_UseTargets2(self, other, self->target);
			G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/movers/sec_panel_pass.mp3"));
		}
		else
		{
			//don't have the key.
			G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/movers/sec_panel_fail.mp3"));
		}

		self->genericValue1 = level.time + 5000; //don't use button for 5 seconds.
	}
}

// Missions: SP's security_panel_use. A player uses the panel: with its key it fires its targets, the key is used up
// and the panel is done; without, it says so and fires its target2.
static void security_panel_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	const qboolean human = activator && activator->client && activator->s.number < MAX_CLIENTS ? qtrue : qfalse;

	if (!activator)
	{
		return;
	}

	if (human && INV_SecurityKeyCheck(self->message))
	{
		//congrats!
		trap->SendServerCommand(-1, "cp @SP_INGAME_SECURITY_KEY_UNLOCKEDDOOR");
		//use targets
		G_UseTargets(self, activator);
		//take key
		INV_SecurityKeyTake(self->message);
		//play sound
		G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/movers/sec_panel_pass.mp3"));
		//unusable
		self->use = NULL;
	}
	else
	{
		if (self->genericValue1 > level.time)
		{
			return; // (the use key repeats while it is held: not the sound and the text ten times a second)
		}
		self->genericValue1 = level.time + 1000;

		//failure sound/display
		if (human)
		{
			trap->SendServerCommand(activator - g_entities, "cp @SP_INGAME_NEED_SECURITY_KEY");
		}
		G_UseTargets2(self, activator, self->target2);
		//play sound
		G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/movers/sec_panel_fail.mp3"));
	}
}

void SP_misc_security_panel(gentity_t* self)
{
	if (self->spawnflags & 128)
	{
		self->flags |= FL_INACTIVE;
	}

	//precashe sounds
	G_SoundIndex("sound/movers/sec_panel_pass.mp3");
	G_SoundIndex("sound/movers/sec_panel_fail.mp3");

	G_SetAngles(self, self->s.angles);
	self->s.modelIndex = G_model_index("models/map_objects/kejim/sec_panel.md3");
	self->r.svFlags |= SVF_PLAYER_USABLE;
	self->genericValue1 = 0; //set initial touch value.

	if (level.gametype == GT_SINGLE_PLAYER)
	{
		// As SP's: a solid panel on the wall that a player uses. (It opened by walking into it here, never took the
		// key, said nothing, and worked while it was still INACTIVE.)
		G_SetOrigin(self, self->s.origin);
		VectorSet(self->r.mins, -8, -8, -8);
		VectorSet(self->r.maxs, 8, 8, 8);
		self->r.contents = CONTENTS_SOLID;
		self->use = security_panel_use;
	}
	else
	{
		self->r.contents |= CONTENTS_TRIGGER;
		VectorSet(self->r.mins, -16, -16, -16);
		VectorSet(self->r.maxs, 16, 16, 16);
		self->touch = panel_touch;
	}

	trap->LinkEntity((sharedEntity_t*)self);
}

/*QUAKED item_security_key (.3 .3 1) (-8 -8 0) (8 8 16) suspended
message - used to differentiate one key from another.
*/
void Precashe_Key(void)
{
	//precashe the stuff for the key objects
	G_model_index("models/items/key.md3");
	G_SoundIndex("sound/weapons/key_pkup.wav");
}

static void key_touch(gentity_t* self, gentity_t* other, trace_t* trace)
{
	//touch code for keys
	if (!other || !other->client || other->s.number >= MAX_CLIENTS || other->health <= 0)
	{
		return;
	}

	//we got touched by a player.  Pick up with the key.
	if (self->message && !Q_stricmp("goodie", self->message))
	{
		// a supply key its carrier left behind (G_DropKey)
		INV_GoodieKeyGive(other);
		trap->SendServerCommand(-1, "cp @SP_INGAME_YOU_TOOK_SUPPLY_KEY");
	}
	else if (self->message)
	{
		if (!INV_SecurityKeyGive(other, self->message))
		{
			if (self->genericValue1 < level.time)
			{
				self->genericValue1 = level.time + 2000;
				trap->SendServerCommand(other - g_entities, "cp @SP_INGAME_CANT_CARRY_SECURITY_KEY");
			}
			return;
		}
		trap->SendServerCommand(-1, "cp @SP_INGAME_YOU_TOOK_SECURITY_KEY");
	}
	G_Sound(other, CHAN_AUTO, G_SoundIndex("sound/weapons/key_pkup.wav"));
	G_FreeEntity(self); //remove key from game.
}

void SP_item_security_key(gentity_t* self)
{
	//make sure all the nessicary key object data is precashed.
	Precashe_Key();

	G_SetAngles(self, self->s.angles);
	self->s.modelIndex = G_model_index("models/items/key.md3");
	self->r.svFlags |= SVF_PLAYER_USABLE;
	self->r.contents |= CONTENTS_TRIGGER;
	self->s.pos.trType = TR_LINEAR;
	self->s.eType = ET_GENERAL;
	VectorSet(self->r.mins, -16, -16, -16);
	VectorSet(self->r.maxs, 16, 16, 16);
	self->touch = key_touch;
	trap->LinkEntity((sharedEntity_t*)self);
}

void bomb_planted_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	if (self->count == 2)
	{
		self->s.eFlags &= ~EF_NODRAW;
		self->r.contents = CONTENTS_SOLID;
		self->clipmask = MASK_SOLID;
		self->count = 1;
		self->s.loopSound = self->noise_index;
	}
	else if (self->count == 1)
	{
		self->count = 0;
		// play disarm sound
		self->setTime = level.time + 1000; // extra debounce so that the sounds don't overlap too much
		G_Sound(self, CHAN_AUTO, G_SoundIndex("sound/weapons/overchargeend"));
		self->s.loopSound = 0;

		// this pauses the shader on one frame (more or less)
		self->s.eFlags |= EF_DISABLE_SHADER_ANIM;

		// this starts the animation for the model
		self->s.eFlags |= EF_ANIM_ONCE;
		self->s.frame = 0;

		//use targets
		G_UseTargets(self, activator);
	}
}

/*QUAKED misc_model_bomb_planted (1 0 0) (-16 -16 0) (16 16 70) x x x USETARGET
model="models/map_objects/factory/bomb_new_deact.md3"
Planted by evil men for evil purposes.

"health" - please don't shoot the thermonuclear device
"forcevisible" - When you turn on force sight (any level), you can see these draw through the entire level...
*/
//------------------------------------------------------------
void SP_misc_model_bomb_planted(gentity_t* ent)
{
	int forceVisible = 0;
	VectorSet(ent->r.mins, -16, -16, 0);
	VectorSet(ent->r.maxs, 16, 16, 70);

	ent->s.modelIndex = G_model_index("models/map_objects/factory/bomb_new_deact.md3"); // Precache model
	ent->s.model_index2 = G_model_index("models/map_objects/factory/bomb_new_deact.md3"); // Precache model
	ent->noise_index = G_SoundIndex("sound/interface/ammocon_run");

	ent->s.eFlags = 0;
	ent->r.svFlags |= SVF_PLAYER_USABLE;
	ent->r.contents = CONTENTS_SOLID;
	ent->clipmask = MASK_SOLID;

	G_SetOrigin(ent, ent->s.origin);
	VectorCopy(ent->s.angles, ent->s.apos.trBase);
	trap->LinkEntity((sharedEntity_t*)ent);

	ent->use = bomb_planted_use;

	G_SpawnInt("material", "4", (int*)&ent->material);

	ent->takedamage = qfalse;

	G_SoundIndex("sound/weapons/overchargeend");

	ent->s.loopSound = ent->noise_index;
	ent->count = 1;

	// If we have a targetname, we're are invisible until we are spawned in by being used.
	if (ent->targetname)
	{
		ent->s.eFlags = EF_NODRAW;
		ent->r.contents = 0;
		ent->clipmask = 0;
		ent->count = 2;
		ent->s.loopSound = 0;
	}

	G_SpawnInt("forcevisible", "0", &forceVisible);
	if (forceVisible)
	{
		//can see these through walls with force sight, so must be broadcast
		if (VectorCompare(ent->s.origin, vec3_origin))
		{
			//no origin brush
			ent->r.svFlags |= SVF_BROADCAST;
		}
		ent->s.eFlags |= EF_FORCE_VISIBLE;
	}
}

extern void beacon_think(gentity_t* ent);

static void beacon_deploy(gentity_t* ent)
{
	ent->think = beacon_think;
	ent->nextthink = level.time + FRAMETIME * 0.5f;

	ent->s.frame = 0;
	ent->startFrame = 0;
	ent->endFrame = 30;
	ent->loopAnim = qfalse;
}

void beacon_think(gentity_t* ent)
{
	ent->nextthink = level.time + FRAMETIME * 0.5f;

	// Deploy animation complete? Stop thinking and just animate signal forever.
	if (ent->s.frame == 30)
	{
		ent->think = NULL;
		ent->nextthink = -1;

		ent->startFrame = 31;
		ent->endFrame = 60;
		ent->loopAnim = qtrue;

		ent->s.loopSound = ent->noise_index;
	}
}

void beacon_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	// Every time it's used it will be toggled on or off.
	if (self->count == 0)
	{
		self->s.eFlags &= ~EF_NODRAW;
		self->r.contents = CONTENTS_SOLID;
		self->clipmask = MASK_SOLID;
		self->count = 1;
		self->r.svFlags = SVF_ANIMATING;
		beacon_deploy(self);
	}
	else
	{
		self->s.eFlags = EF_NODRAW;
		self->r.contents = 0;
		self->clipmask = 0;
		self->count = 0;
		self->s.loopSound = 0;
		self->r.svFlags = 0;
	}
}

/*QUAKED misc_model_beacon (1 0 0) (-16 -16 0) (16 16 24) x x x
model="models/map_objects/wedge/beacon.md3"
An animating beacon model.

"forcevisible" - When you turn on force sight (any level), you can see these draw through the entire level...
*/
//------------------------------------------------------------
void SP_misc_model_beacon(gentity_t* ent)
{
	int forceVisible = 0;
	VectorSet(ent->r.mins, -16, -16, 0);
	VectorSet(ent->r.maxs, 16, 16, 24);

	ent->s.modelIndex = G_model_index("models/map_objects/wedge/beacon.md3"); // Precache model
	ent->s.model_index2 = G_model_index("models/map_objects/wedge/beacon.md3"); // Precache model
	ent->noise_index = G_SoundIndex("sound/interface/ammocon_run");

	ent->s.eFlags = 0;
	ent->r.svFlags |= SVF_PLAYER_USABLE;
	ent->r.contents = CONTENTS_SOLID;
	ent->clipmask = MASK_SOLID;

	G_SetOrigin(ent, ent->s.origin);
	VectorCopy(ent->s.angles, ent->s.apos.trBase);
	trap->LinkEntity((sharedEntity_t*)ent);

	ent->use = beacon_use;

	G_SpawnInt("material", "4", (int*)&ent->material);

	ent->takedamage = qfalse;

	// If we have a targetname, we're are invisible until we are spawned in by being used.
	if (ent->targetname)
	{
		ent->s.eFlags = EF_NODRAW;
		ent->r.contents = 0;
		ent->clipmask = 0;
		ent->s.loopSound = 0;
		ent->count = 0;
	}
	else
	{
		ent->count = 1;
		beacon_deploy(ent);
	}

	G_SpawnInt("forcevisible", "0", &forceVisible);
	if (forceVisible)
	{
		//can see these through walls with force sight, so must be broadcast
		if (VectorCompare(ent->s.origin, vec3_origin))
		{
			//no origin brush
			ent->r.svFlags |= SVF_BROADCAST;
		}
		ent->s.eFlags |= EF_FORCE_VISIBLE;
	}
}

extern gentity_t* LaunchItem(gitem_t* item, vec3_t origin, vec3_t velocity);

static void misc_model_cargo_die(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod)
{
	vec3_t org = { 0 }, temp = { 0 };

	// copy these for later
	const int flags = self->spawnflags;
	VectorCopy(self->r.currentOrigin, org);

	// we already had spawn flags, but we don't care what they were...we just need to set up the flags we want for misc_model_breakable_die
	self->spawnflags = 8; // NO_DMODEL

	// pass through to get the effects and such
	misc_model_breakable_die(self, inflictor, attacker, damage, mod);

	// now that the model is broken, we can safely spawn these in it's place without them being in solid
	temp[2] = org[2] + 16;

	// annoying, but spawn each thing in its own little quadrant so that they don't end up on top of each other
	if (flags & DROP_MEDPACK)
	{
		gitem_t* health = BG_FindItem("item_medpak_instant");

		if (health)
		{
			temp[0] = org[0] + Q_flrand(-1.0f, 1.0f) * 8 + 16;
			temp[1] = org[1] + Q_flrand(-1.0f, 1.0f) * 8 + 16;

			LaunchItem(health, temp, vec3_origin);
		}
	}
	if (flags & DROP_SHIELDS)
	{
		gitem_t* shields = BG_FindItem("item_shield_sm_instant");

		if (shields)
		{
			temp[0] = org[0] + Q_flrand(-1.0f, 1.0f) * 8 - 16;
			temp[1] = org[1] + Q_flrand(-1.0f, 1.0f) * 8 + 16;

			LaunchItem(shields, temp, vec3_origin);
		}
	}

	if (flags & DROP_BACTA)
	{
		gitem_t* bacta = BG_FindItem("item_bacta");

		if (bacta)
		{
			temp[0] = org[0] + Q_flrand(-1.0f, 1.0f) * 8 - 16;
			temp[1] = org[1] + Q_flrand(-1.0f, 1.0f) * 8 - 16;

			LaunchItem(bacta, temp, vec3_origin);
		}
	}

	if (flags & DROP_BATTERIES)
	{
		gitem_t* batteries = BG_FindItem("item_battery");

		if (batteries)
		{
			temp[0] = org[0] + Q_flrand(-1.0f, 1.0f) * 8 + 16;
			temp[1] = org[1] + Q_flrand(-1.0f, 1.0f) * 8 - 16;

			LaunchItem(batteries, temp, vec3_origin);
		}
	}
}

//---------------------------------------------
// As SP's (g_misc_model.cpp, 2026-12-12): kejim_base / kejim_post's small cargo crates were invisible, not solid and
// could not be broken here - no model, never linked, and their spawnflags were thrown away (= 8) before the drop flags
// were read, so each one dropped a battery by the map's origin at the start. Now SP's crate: its model, the map's box
// (SP's "mins" / "maxs" keys), solid; broken by heavy weapons, it drops its items (misc_model_cargo_die).
void SP_misc_model_cargo_small(gentity_t* ent)
{
	G_SpawnInt("splashRadius", "96", &ent->splashRadius);
	G_SpawnInt("splashDamage", "1", &ent->splashDamage);

	if (ent->spawnflags & DROP_MEDPACK)
	{
		RegisterItem(BG_FindItem("item_medpak_instant"));
	}

	if (ent->spawnflags & DROP_SHIELDS)
	{
		RegisterItem(BG_FindItem("item_shield_sm_instant"));
	}

	if (ent->spawnflags & DROP_BACTA && BG_FindItem("item_bacta"))
	{
		RegisterItem(BG_FindItem("item_bacta"));
	}

	if (ent->spawnflags & DROP_BATTERIES && BG_FindItem("item_battery"))
	{
		RegisterItem(BG_FindItem("item_battery"));
	}

	G_SpawnInt("health", "25", &ent->health);

	// SP's SetMiscModelDefaults(ent, useF_NULL, "11", CONTENTS_SOLID | CONTENTS_OPAQUE | CONTENTS_BODY | CONTENTS_MONSTERCLIP | CONTENTS_BOTCLIP, 0, qtrue, qfalse);
	ent->s.modelIndex = G_model_index(ent->model);
	G_SpawnVector("mins", "-21 -21 0", ent->r.mins);
	G_SpawnVector("maxs", "21 21 73", ent->r.maxs);
	ent->r.contents = CONTENTS_SOLID | CONTENTS_OPAQUE | CONTENTS_BODY | CONTENTS_MONSTERCLIP | CONTENTS_BOTCLIP;
	ent->r.svFlags |= SVF_PLAYER_USABLE;
	G_SetOrigin(ent, ent->s.origin);
	G_SetAngles(ent, ent->s.angles);
	G_SpawnInt("material", "11", (int*)&ent->material);
	ent->maxHealth = ent->health;
	ent->takedamage = qtrue;
	ent->die = misc_model_cargo_die;
	ent->s.model_index2 = G_model_index("/models/map_objects/kejim/cargo_small.md3"); // Precache model

	// we only take damage from a heavy weapon class missile
	ent->flags |= FL_DMG_BY_HEAVY_WEAP_ONLY;

	ent->radius = 1.5f; // scale number of chunks spawned

	trap->LinkEntity((sharedEntity_t*)ent);
}
/*
============================================================================
Missions (co-op SP campaigns): SP-only entities the JA / JO maps use (Claude 2026-11-11)
============================================================================
*/

extern qboolean G_MissionStoryGear(void);

/*QUAKED holocron_force_push (0 0 1) (-8 -8 -8) (8 8 8)
JO force training (yavin_trial). Picked up by any player: every player in the game gets that force power at
"count" (default 1) if he has less, then the holocron fires its target(s) (yavin_trial opens the next area with
them) and is gone. Also holocron_force_pull, holocron_force_speed, holocron_force_levitation.
*/
static void holocron_force_touch(gentity_t* self, gentity_t* other, trace_t* trace)
{
	if (!other || !other->client || other->s.number >= MAX_CLIENTS || other->health <= 0
		|| other->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		return;
	}

	const int power = self->genericValue2;
	const int rank = self->genericValue3;
	for (int i = 0; i < level.maxclients; i++)
	{
		gentity_t* player = &g_entities[i];
		if (!player->inuse || !player->client || player->client->pers.connected != CON_CONNECTED
			|| player->client->sess.sessionTeam == TEAM_SPECTATOR)
		{
			continue;
		}
		player->client->ps.fd.forcePowersKnown |= 1 << power;
		if (player->client->ps.fd.forcePowerLevel[power] < rank)
		{
			player->client->ps.fd.forcePowerLevel[power] = rank;
		}
	}
	// (the story's gear, 2026-12-12: who comes into the map later has it too, g_ICARUScb.c G_MissionStoryGearSpawn)
	if (G_MissionStoryGear() && (!(level.missionStoryForceSet & 1 << power) || level.missionStoryForce[power] < rank))
	{
		level.missionStoryForce[power] = rank;
		level.missionStoryForceSet |= 1 << power;
	}

	G_Sound(other, CHAN_AUTO, G_SoundIndex("sound/player/holocronpickup.wav"));
	G_UseTargets(self, other);
	self->touch = NULL;
	G_FreeEntity(self);
}

static void holocron_force_spawn(gentity_t* self, const int power)
{
	self->genericValue2 = power;
	self->genericValue3 = self->count > 0 ? self->count : 1;
	if (self->genericValue3 > FORCE_LEVEL_3)
	{
		self->genericValue3 = FORCE_LEVEL_3;
	}

	G_SoundIndex("sound/player/holocronpickup.wav");
	G_SetOrigin(self, self->s.origin);

	// drawn as an MP holocron of that power (cgame ET_HOLOCRON), floating where the map put it
	self->s.eType = ET_HOLOCRON;
	self->s.modelIndex = power - 128;
	self->s.trickedentindex4 = power;
	self->s.trickedentindex3 = force_power_dark_light[power] == FORCE_DARKSIDE ? 1
		: force_power_dark_light[power] == FORCE_LIGHTSIDE ? 2 : 3;

	VectorSet(self->r.mins, -12, -12, -12);
	VectorSet(self->r.maxs, 12, 12, 12);
	self->r.contents = CONTENTS_TRIGGER;
	self->touch = holocron_force_touch;
	trap->LinkEntity((sharedEntity_t*)self);
}

void SP_holocron_force_push(gentity_t* self) { holocron_force_spawn(self, FP_PUSH); }
void SP_holocron_force_pull(gentity_t* self) { holocron_force_spawn(self, FP_PULL); }
void SP_holocron_force_speed(gentity_t* self) { holocron_force_spawn(self, FP_SPEED); }
void SP_holocron_force_levitation(gentity_t* self) { holocron_force_spawn(self, FP_LEVITATION); }

/*QUAKED misc_ion_cannon (1 0 0) (-280 -280 0) (280 280 640) START_OFF BURSTS SHIELDED
SP's huge ion cannon (JA hoth2, JO artus_topside), for Missions (Claude 2026-11-11). Same keys as SP:
START_OFF, BURSTS, SHIELDED; wait (1500, min 500), random (400), delay (6000, min 1000, BURSTS only), health (2000),
splashDamage / splashRadius; targetname toggles it, target fires when destroyed, target2 with each shot.
Only heavy weapons hurt it (and nothing when SHIELDED), as in SP. MP draws the model but not its firing animation.
*/
static void ion_cannon_think(gentity_t* self)
{
	if (self->spawnflags & 2)
	{
		if (self->count)
		{
			self->count--; // still bursts left
		}
		else
		{
			// burst over: wait delay, plus a random bit
			self->nextthink = level.time + self->delay + Q_flrand(-1.0f, 1.0f) * self->random;
			self->count = Q_irand(0, 5);
			return;
		}
	}

	if (self->genericValue5 && self->ghoul2 && self->genericValue6 >= 0)
	{
		mdxaBone_t boltMatrix = { 0 };
		vec3_t org = { 0 }, fwd = { 0 };

		trap->G2API_GetBoltMatrix(self->ghoul2, 0, self->genericValue6, &boltMatrix, self->r.currentAngles,
			self->r.currentOrigin, level.time, NULL, self->modelScale);
		BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, org);
		BG_GiveMeVectorFromMatrix(&boltMatrix, POSITIVE_Y, fwd);
		G_PlayEffectID(self->genericValue5, org, fwd);
	}

	if (self->target2)
	{
		G_UseTargets2(self, self, self->target2);
	}
	self->nextthink = level.time + self->wait + Q_flrand(-1.0f, 1.0f) * self->random;
}

static void ion_cannon_use(gentity_t* self, gentity_t* other, gentity_t* activator)
{
	// toggle
	if (!self->think)
	{
		self->think = ion_cannon_think;
		self->nextthink = level.time + FRAMETIME; // fires right on being used
	}
	else
	{
		self->think = NULL;
	}
}

static void ion_cannon_die(gentity_t* self, gentity_t* inflictor, gentity_t* attacker, int damage, int mod)
{
	vec3_t org = { 0 }, up = { 0, 0, 1 };

	// the damaged md3 in place of the ghoul2 model
	if (self->ghoul2)
	{
		trap->G2API_CleanGhoul2Models(&self->ghoul2);
	}
	self->s.modelGhoul2 = 0;
	self->s.modelIndex = self->genericValue7;

	self->think = NULL;
	self->use = NULL;
	if (self->target)
	{
		G_UseTargets(self, attacker);
	}
	self->die = NULL;
	self->takedamage = qfalse;
	self->health = 0;
	self->s.loopSound = 0;
	self->r.contents = 0;

	VectorCopy(self->r.currentOrigin, org);
	org[2] += 20;
	G_PlayEffectID(G_EffectIndex("env/ion_cannon_explosion"), org, up);
	if (self->splashDamage > 0 && self->splashRadius > 0)
	{
		g_radius_damage(self->r.currentOrigin, attacker, self->splashDamage, self->splashRadius, attacker, NULL, MOD_UNKNOWN);
	}
	trap->LinkEntity((sharedEntity_t*)self);
}

void SP_misc_ion_cannon(gentity_t* base)
{
	G_SetAngles(base, base->s.angles);
	G_SetOrigin(base, base->s.origin);

	base->s.modelIndex = G_model_index("models/map_objects/imp_mine/ion_cannon.glm");
	base->s.modelGhoul2 = 1;
	base->s.g2radius = 320;
	base->s.iModelScale = 200;
	VectorSet(base->modelScale, 2.0f, 2.0f, 2.0f);
	trap->G2API_InitGhoul2Model(&base->ghoul2, "models/map_objects/imp_mine/ion_cannon.glm", 0, 0, 0, 0, 0);
	base->genericValue6 = base->ghoul2 ? trap->G2API_AddBolt(base->ghoul2, 0, "*flash02") : -1;

	// damaged model (MP's entityState has no modelindex2)
	base->genericValue7 = G_model_index("models/map_objects/imp_mine/ion_cannon_damage.md3");

	base->use = ion_cannon_use;

	if (base->wait == 0.0f)
	{
		base->wait = 1500.0f;
	}
	else if (base->wait < 500.0f)
	{
		base->wait = 500.0f;
	}
	if (base->random == 0.0f)
	{
		base->random = 400.0f;
	}
	if (base->delay == 0)
	{
		base->delay = 6000;
	}
	else if (base->delay < 1000)
	{
		base->delay = 1000;
	}

	base->flags |= FL_DMG_BY_HEAVY_WEAP_ONLY;
	if (base->spawnflags & 4)
	{
		base->flags |= FL_SHIELDED;
	}

	G_SpawnInt("health", "2000", &base->health);
	base->die = ion_cannon_die;
	base->takedamage = qtrue;

	if (base->spawnflags & 1)
	{
		base->think = NULL; // START_OFF: waits to be used
	}
	else
	{
		base->think = ion_cannon_think;
		base->nextthink = level.time + base->wait + Q_flrand(-1.0f, 1.0f) * base->random;
	}
	if (base->spawnflags & 2)
	{
		base->count = Q_irand(0, 5);
	}

	base->genericValue5 = G_EffectIndex("env/ion_cannon");
	G_EffectIndex("env/ion_cannon_explosion");

	base->r.contents = CONTENTS_BODY;
	VectorSet(base->r.mins, -141.0f, -148.0f, 0.0f);
	VectorSet(base->r.maxs, 142.0f, 135.0f, 245.0f);
	trap->LinkEntity((sharedEntity_t*)base);
}

/*QUAKED misc_atst_drivable (1 0 0) (-40 -40 -24) (40 40 248)
SP's drivable AT-ST (JA t2_dpred, JO yavin_canyon / yavin_swamp), for Missions: MP's atst_vehicle (ext_data/vehicles)
stands there, for any player to climb into.
*/
extern void SP_NPC_Vehicle(gentity_t* self);
void SP_misc_atst_drivable(gentity_t* self)
{
	self->classname = "NPC_Vehicle";
	self->NPC_type = "atst_vehicle";
	SP_NPC_Vehicle(self);
}