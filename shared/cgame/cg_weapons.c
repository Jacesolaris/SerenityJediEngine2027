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
#include "cgame/cgi_names.h"

#ifdef SP_GAME
#include "cgame/cg_headers.h"

#include "cgame/cg_media.h"
#include "cgame/FxScheduler.h"
#include "game/wp_saber.h"
#include "game/g_vehicles.h"

#include "game/anims.h"

extern vmCvar_t cg_com_outcast;
extern vmCvar_t cg_weaponBob;
extern vmCvar_t cg_fallingBob;

extern vmCvar_t cg_gunMomentumDamp;
extern vmCvar_t cg_gunMomentumFall;
extern vmCvar_t cg_gunMomentumEnable;
extern vmCvar_t cg_gunMomentumInterval;
extern vmCvar_t cg_SpinningBarrels;
extern void G_StartNextItemEffect(gentity_t* ent, int me_flags = 0, int length = 1000, float time_scale = 0.0f, int spin_time = 0);
extern qboolean PM_ReloadAnim(int anim);
extern void FX_DEMP2_ProjectileThink(centity_t* cent, const weaponInfo_s* weapon);
extern void G_SoundOnEnt(const gentity_t* ent, soundChannel_t channel, const char* sound_path);
const char* CG_DisplayBoxedText(int iBoxX, int iBoxY, int iBoxWidth, int iBoxHeight, const char* psText, int iFontHandle, float fScale, const vec4_t v4Color);
extern int fire_deley_time();
extern vmCvar_t cg_com_rend2;

/*
==========================
CG_GrappleTrail
==========================
*/
void CG_GrappleTrail(centity_t* ent, const weaponInfo_t* wi)
{
	vec3_t origin = {};
	vec3_t forward = {}, up = {};
	refEntity_t beam = {};

	const entityState_t* es = &ent->currentState;

	EvaluateTrajectory(&es->pos, cg.time, origin);
	ent->trailTime = cg.time;

	memset(&beam, 0, sizeof beam);

	//FIXME adjust for muzzle position
	VectorCopy(cg_entities[ent->currentState.otherEntityNum].lerpOrigin, beam.origin);
	beam.origin[2] += 26;

	AngleVectors(cg_entities[ent->currentState.otherEntityNum].lerpAngles, forward, nullptr, up);
	VectorMA(beam.origin, -6, up, beam.origin);
	VectorCopy(origin, beam.oldorigin);

	if (Distance(beam.origin, beam.oldorigin) < 64)
		return; // Don't draw if close

	beam.reType = RT_ELECTRICITY;
	beam.customShader = cgs.media.electricBodyShader;

	AxisClear(beam.axis);
	beam.shaderRGBA[0] = 0xff;
	beam.shaderRGBA[1] = 0xff;
	beam.shaderRGBA[2] = 0xff;
	beam.shaderRGBA[3] = 0xff;
	cgi_R_AddRefEntityToScene(&beam);
}

static void CG_StunTrail(centity_t* ent, const weaponInfo_t* wi)
{
	vec3_t origin = {};
	vec3_t forward = {}, up = {};
	refEntity_t beam = {};

	const entityState_t* es = &ent->currentState;

	EvaluateTrajectory(&es->pos, cg.time, origin);
	ent->trailTime = cg.time;

	memset(&beam, 0, sizeof beam);

	//FIXME adjust for muzzle position
	VectorCopy(cg_entities[ent->currentState.otherEntityNum].lerpOrigin, beam.origin);
	beam.origin[2] += 26;

	AngleVectors(cg_entities[ent->currentState.otherEntityNum].lerpAngles, forward, nullptr, up);
	VectorMA(beam.origin, -6, up, beam.origin);
	VectorCopy(origin, beam.oldorigin);

	if (Distance(beam.origin, beam.oldorigin) < 64)
		return; // Don't draw if close

	beam.reType = RT_LIGHTNING;
	beam.customShader = cgs.media.electricBodyShader;

	AxisClear(beam.axis);
	beam.shaderRGBA[0] = 0xff;
	beam.shaderRGBA[1] = 0xff;
	beam.shaderRGBA[2] = 0xff;
	beam.shaderRGBA[3] = 0xff;
	cgi_R_AddRefEntityToScene(&beam);
}
#else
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

// cg_weapons.c -- events and effects dealing with weapons
#include "cgame/cg_local.h"
#include "ui/ui_shared.h"	// key numbers, text styles (the weapon wheel)
#include "cgame/fx_local.h"
#include "ghoul2/G2.h"
#include <assert.h>
#include <game\bg_vehicles.h>
#include <qcommon\q_color.h>
#include <stdlib.h>
#include <math.h>
#include <game\anims.h>
#include <qcommon\q_shared.h>
#include <qcommon\q_math.h>
#include <rd-common\tr_types.h>
#include <qcommon\q_platform.h>
#include <game\bg_public.h>
#include <game\bg_weapons.h>
#include <qcommon\q_string.h>
#include <string.h>

extern qboolean PM_ReloadAnim(int anim);
#endif
/*
===============
CG_LightningBolt

Origin will be the exact tag point, which is slightly
different than the muzzle point used for determining hits.
The cent should be the non-predicted cent if it is from the player,
so the endpoint will reflect the simulated strike (lagging the predicted
angle)
===============
*/
static void CG_LightningBolt(const centity_t* cent)
{
	refEntity_t beam = SHR_ZERO;

	//Must be a duration weapon that continuously generates an effect.
	if (cent->currentState.weapon == WP_DEMP2 && cent->currentState.eFlags & EF_ALT_FIRING)
	{
		/*nothing*/
	}
	else
	{
		return;
	}

	memset(&beam, 0, sizeof beam);
}

/*
========================
CG_AddWeaponWithPowerups
========================
*/
static void CG_AddWeaponWithPowerups(refEntity_t* gun)
{
	// add powerup effects
	cgi_R_AddRefEntityToScene(gun);

	if (cg.predictedPlayerState.electrifyTime > cg.time)
	{
		//add electrocution shell
		const int pre_shader = gun->customShader;
		if (rand() & 1)
		{
			gun->customShader = cgs.media.electricBodyShader;
		}
		else
		{
			gun->customShader = cgs.media.electricBody2Shader;
		}
		cgi_R_AddRefEntityToScene(gun);
		gun->customShader = pre_shader; //set back just to be safe
	}
}

#ifdef SP_GAME
/*
=================
CG_RegisterWeapon

The server says this item is used on this level
=================
*/
void CG_RegisterWeapon(const int weapon_num)
{
	gitem_t* item = nullptr, * ammo = nullptr;
	char path[MAX_QPATH] = {};
	vec3_t mins = {}, maxs = {};
	int i = 0;

	weaponInfo_t* weaponInfo = &cg_weapons[weapon_num];

	// error checking
	if (weapon_num == 0)
	{
		return;
	}

	if (weaponInfo->registered)
	{
		return;
	}

	// clear out the memory we use
	memset(weaponInfo, 0, sizeof * weaponInfo);
	weaponInfo->registered = qtrue;

	// find the weapon in the item list
	for (item = bg_itemlist + 1; item->classname; item++)
	{
		if (item->giType == IT_WEAPON && item->giTag == weapon_num)
		{
			weaponInfo->item = item;
			break;
		}
	}
	// if we couldn't find which weapon this is, give us an error
	if (!item->classname)
	{
		CG_Error("Couldn't find item for weapon %s\nNeed to update Items.dat!", weaponData[weapon_num].classname);
	}
	CG_RegisterItemVisuals(item - bg_itemlist);

	// set up in view weapon model
	weaponInfo->weaponModel = cgi_R_RegisterModel(weaponData[weapon_num].weaponMdl);
	{
		//in case the weaponmodel isn't _w, precache the _w.glm
		char weaponModel[64] = {};

		Q_strncpyz(weaponModel, weaponData[weapon_num].weaponMdl, sizeof weaponModel);
		if (char* spot = strstr(weaponModel, ".md3"))
		{
			*spot = 0;
			spot = strstr(weaponModel, "_w");
			//i'm using the in view weapon array instead of scanning the item list, so put the _w back on
			if (!spot)
			{
				Q_strcat(weaponModel, sizeof weaponModel, "_w");
			}
			Q_strcat(weaponModel, sizeof weaponModel, ".glm"); //and change to ghoul2
		}
		gi.G2API_PrecacheGhoul2Model(weaponModel); // correct way is item->world_model
	}

	if (weaponInfo->weaponModel == 0)
	{
		CG_Error("Couldn't find weapon model %s for weapon %s\n", weaponData[weapon_num].weaponMdl,
			weaponData[weapon_num].classname);
		return;
	}

	// calc midpoint for rotation
	cgi_R_ModelBounds(weaponInfo->weaponModel, mins, maxs);
	for (i = 0; i < 3; i++)
	{
		weaponInfo->weaponMidpoint[i] = mins[i] + 0.5 * (maxs[i] - mins[i]);
	}

	// setup the shader we will use for the icon
	if (weaponData[weapon_num].weaponIcon[0])
	{
		weaponInfo->weaponIcon = cgi_R_RegisterShaderNoMip(weaponData[weapon_num].weaponIcon);
		weaponInfo->weaponIconNoAmmo = cgi_R_RegisterShaderNoMip(va("%s_na", weaponData[weapon_num].weaponIcon));
	}

	for (ammo = bg_itemlist + 1; ammo->classname; ammo++)
	{
		if (ammo->giType == IT_AMMO && ammo->giTag == weaponData[weapon_num].ammoIndex)
		{
			break;
		}
	}

	if (ammo->classname && ammo->world_model)
	{
		weaponInfo->ammoModel = cgi_R_RegisterModel(ammo->world_model);
	}

	for (i = 0; i < weaponData[weapon_num].numBarrels; i++)
	{
		Q_strncpyz(path, weaponData[weapon_num].weaponMdl, sizeof path);
		COM_StripExtension(path, path, sizeof path);
		if (i)
		{
			Q_strcat(path, sizeof path, va("_barrel%d.md3", i + 1));
		}
		else
			Q_strcat(path, sizeof path, "_barrel.md3");
		weaponInfo->barrelModel[i] = cgi_R_RegisterModel(path);
	}

	// set up the world model for the weapon
	weaponInfo->weaponWorldModel = cgi_R_RegisterModel(item->world_model);
	if (!weaponInfo->weaponWorldModel)
	{
		weaponInfo->weaponWorldModel = weaponInfo->weaponModel;
	}

	// set up the hand that holds the in view weapon - assuming we have one
	Q_strncpyz(path, weaponData[weapon_num].weaponMdl, sizeof path);
	COM_StripExtension(path, path, sizeof path);
	Q_strcat(path, sizeof path, "_hand.md3");
	weaponInfo->handsModel = cgi_R_RegisterModel(path);

	if (!weaponInfo->handsModel)
	{
		weaponInfo->handsModel = cgi_R_RegisterModel("models/weapons2/briar_pistol/briar_pistol_hand.md3");
	}

	// register the sounds for the weapon
	if (weaponData[weapon_num].firingSnd[0])
	{
		weaponInfo->firingSound = cgi_S_RegisterSound(weaponData[weapon_num].firingSnd);
	}
	if (weaponData[weapon_num].altFiringSnd[0])
	{
		weaponInfo->altFiringSound = cgi_S_RegisterSound(weaponData[weapon_num].altFiringSnd);
	}
	if (weaponData[weapon_num].stopSnd[0])
	{
		weaponInfo->stopSound = cgi_S_RegisterSound(weaponData[weapon_num].stopSnd);
	}
	if (weaponData[weapon_num].chargeSnd[0])
	{
		weaponInfo->chargeSound = cgi_S_RegisterSound(weaponData[weapon_num].chargeSnd);
	}
	if (weaponData[weapon_num].altChargeSnd[0])
	{
		weaponInfo->altChargeSound = cgi_S_RegisterSound(weaponData[weapon_num].altChargeSnd);
	}
	if (weaponData[weapon_num].selectSnd[0])
	{
		weaponInfo->selectSound = cgi_S_RegisterSound(weaponData[weapon_num].selectSnd);
	}

	// give us missile models if we should
	if (weaponData[weapon_num].missileMdl[0])
	{
		weaponInfo->missileModel = cgi_R_RegisterModel(weaponData[weapon_num].missileMdl);
	}
	if (weaponData[weapon_num].alt_missileMdl[0])
	{
		weaponInfo->alt_missileModel = cgi_R_RegisterModel(weaponData[weapon_num].alt_missileMdl);
	}
	if (weaponData[weapon_num].missileSound[0])
	{
		weaponInfo->missileSound = cgi_S_RegisterSound(weaponData[weapon_num].missileSound);
	}
	if (weaponData[weapon_num].alt_missileSound[0])
	{
		weaponInfo->alt_missileSound = cgi_S_RegisterSound(weaponData[weapon_num].alt_missileSound);
	}
	if (weaponData[weapon_num].missilehit_sound[0])
	{
		weaponInfo->missilehit_sound = cgi_S_RegisterSound(weaponData[weapon_num].missilehit_sound);
	}
	if (weaponData[weapon_num].altmissilehit_sound[0])
	{
		weaponInfo->altmissilehit_sound = cgi_S_RegisterSound(weaponData[weapon_num].altmissilehit_sound);
	}
	if (weaponData[weapon_num].mMuzzleEffect[0])
	{
		weaponData[weapon_num].mMuzzleEffectID = theFxScheduler.RegisterEffect(weaponData[weapon_num].mMuzzleEffect);
	}
	if (weaponData[weapon_num].mAltMuzzleEffect[0])
	{
		weaponData[weapon_num].mAltMuzzleEffectID = theFxScheduler.RegisterEffect(weaponData[weapon_num].mAltMuzzleEffect);
	}
	if (weaponData[weapon_num].mOverloadMuzzleEffect[0])
	{
		weaponData[weapon_num].mOverloadMuzzleEffectID = theFxScheduler.RegisterEffect(weaponData[weapon_num].mOverloadMuzzleEffect);
	}

	//fixme: don't really need to copy these, should just use directly
	// give ourselves the functions if we can
	if (weaponData[weapon_num].func)
	{
		weaponInfo->missileTrailFunc = static_cast<void(*)(centity_s*, const weaponInfo_s*)>(weaponData[weapon_num].
			func);
	}
	if (weaponData[weapon_num].altfunc)
	{
		weaponInfo->alt_missileTrailFunc = static_cast<void(*)(centity_s*, const weaponInfo_s*)>(weaponData[weapon_num].
			altfunc);
	}

	switch (weapon_num) //extra client only stuff
	{
	case WP_SABER:
		//saber/force FX
		theFxScheduler.RegisterEffect("sparks/spark_nosnd");
		theFxScheduler.RegisterEffect("sparks/blood_sparks2");
		theFxScheduler.RegisterEffect("sparks/spark");
		theFxScheduler.RegisterEffect("force/force_touch");
		theFxScheduler.RegisterEffect("saber/saber_block");
		theFxScheduler.RegisterEffect("saber/saber_cut");
		theFxScheduler.RegisterEffect("saber/saber_cut_droid");
		theFxScheduler.RegisterEffect("saber/saber_touch_droid");
		theFxScheduler.RegisterEffect("saber/saber_friction");
		theFxScheduler.RegisterEffect("saber/saber_goodparry");
		theFxScheduler.RegisterEffect("saber/saber_badparry");
		theFxScheduler.RegisterEffect("saber/saber_bodyhit");
		theFxScheduler.RegisterEffect("saber/saber_deflect");
		theFxScheduler.RegisterEffect("saber/saber_Lightninghit");
		theFxScheduler.RegisterEffect("saber/saber_lock");
		theFxScheduler.RegisterEffect("saber/limb_bolton");
		theFxScheduler.RegisterEffect("saber/fizz");
		theFxScheduler.RegisterEffect("saber/boil");

		cgs.effects.forceHeal = theFxScheduler.RegisterEffect("force/heal");
		cgs.effects.forceInvincibility = theFxScheduler.RegisterEffect("force/invin");
		cgs.effects.forceConfusion = theFxScheduler.RegisterEffect("force/confusion");
		cgs.effects.forceLightning = theFxScheduler.RegisterEffect("force/lightning");
		cgs.effects.forceLightningWide = theFxScheduler.RegisterEffect("force/lightningwide");
		cgs.effects.redlightningwide = theFxScheduler.RegisterEffect("force/redlightningwide");
		cgs.effects.redlightning = theFxScheduler.RegisterEffect("force/redlightning");
		cgs.effects.greenlightningwide = theFxScheduler.RegisterEffect("force/greenlightningwide");
		cgs.effects.greenlightning = theFxScheduler.RegisterEffect("force/greenlightning");
		cgs.effects.purplelightningwide = theFxScheduler.RegisterEffect("force/purplelightningwide");
		cgs.effects.purplelightning = theFxScheduler.RegisterEffect("force/purplelightning");

		cgs.effects.yellowlightningwide = theFxScheduler.RegisterEffect("force/yellowlightningwide");
		cgs.effects.yellowlightning = theFxScheduler.RegisterEffect("force/yellowlightning");
		//new Jedi Academy force power effects
		cgs.effects.forceDrain = theFxScheduler.RegisterEffect("mp/drain");
		cgs.effects.forceDrainWide = theFxScheduler.RegisterEffect("mp/drainwide");
		cgs.effects.forceDrained = theFxScheduler.RegisterEffect("mp/drainhit");

		cgs.effects.mDisruptorDeathSmoke = theFxScheduler.RegisterEffect("disruptor/death_smoke");

		cgs.effects.destructionProjectile = theFxScheduler.RegisterEffect("destruction/shot");
		cgs.effects.destructionHit = theFxScheduler.RegisterEffect("destruction/explosion");
		cgs.media.destructionSound = cgi_S_RegisterSound("sound/weapons/concussion/missileloop.wav");

		cgs.effects.blastProjectile = theFxScheduler.RegisterEffect("repeater/alt_projectile");
		cgs.effects.blastHit = theFxScheduler.RegisterEffect("force/blast");
		cgs.media.blastSound = cgi_S_RegisterSound("sound/weapons/force/absorbloop.wav");

		cgs.effects.strikeProjectile = theFxScheduler.RegisterEffect("env/huge_lightning");
		cgs.effects.strikeHit = theFxScheduler.RegisterEffect("env/small_fire_blue");
		cgs.media.strikeSound = cgi_S_RegisterSound("sound/weapons/explosions/explode5.wav");

		//saber sounds
		cgi_S_RegisterSound("sound/weapons/saber/saberonquick.mp3");
		cgi_S_RegisterSound("sound/weapons/saber/saberspinoff.mp3");
		cgi_S_RegisterSound("sound/weapons/saber/saberoffquick.mp3");
		cgi_S_RegisterSound("sound/weapons/saber/saberoff.mp3");
		cgi_S_RegisterSound("sound/weapons/saber/saberoff2.mp3");
		cgi_S_RegisterSound("sound/weapons/saber/saberoff3.mp3");
		cgi_S_RegisterSound("sound/weapons/saber/saberoff6.mp3");

		cgi_S_RegisterSound("sound/weapons/saber/lightning1.mp3");
		cgi_S_RegisterSound("sound/weapons/saber/lightning2.mp3");
		cgi_S_RegisterSound("sound/weapons/saber/lightning3.mp3");

		cgi_S_RegisterSound("sound/weapons/saber/saberlockstart.mp3");
		cgi_S_RegisterSound("sound/weapons/saber/saberlockend.mp3");

		for (i = 1; i < 5; i++)
		{
			cgi_S_RegisterSound(va("sound/weapons/saber/saber_locking_start%d.mp3", i));
		}

		for (i = 1; i < 5; i++)
		{
			cgi_S_RegisterSound(va("sound/weapons/saber/saber_locking_end%d.mp3wav", i));
		}

		for (i = 1; i < 6; i++)
		{
			cgi_S_RegisterSound(va("sound/weapons/saber/saberbounce%d.wav", i));
		}
		for (i = 1; i < 15; i++)
		{
			cgi_S_RegisterSound(va("sound/weapons/saber/saberhit%d.mp3", i));
		}
		for (i = 1; i < 4; i++)
		{
			cgi_S_RegisterSound(va("sound/weapons/saber/saberhitwall%d.wav", i));
		}
		for (i = 1; i < 18; i++)
		{
			cgi_S_RegisterSound(va("sound/weapons/saber/saberkill%d.mp3", i));
		}
		for (i = 1; i < 12; i++)
		{
			cgi_S_RegisterSound(va("sound/weapons/saber/saberstabdown%d.mp3", i));
		}
		for (i = 1; i < 5; i++)
		{
			cgi_S_RegisterSound(va("sound/weapons/saber/saberhit_droid%d.mp3", i));
		}
		for (i = 1; i < 18; i++)
		{
			cgi_S_RegisterSound(va("sound/weapons/saber/saberstrikewall%d.mp3", i));
		}
		for (i = 1; i < 90; i++)
		{
			cgi_S_RegisterSound(va("sound/weapons/saber/saberblock%d.mp3", i));
		}
		for (i = 1; i < 30; i++)
		{
			cgi_S_RegisterSound(va("sound/weapons/saber/classicblock%d.mp3", i));
		}
		for (i = 1; i < 10; i++)
		{
			cgi_S_RegisterSound(va("sound/weapons/saber/saberlock%d.mp3", i));
		}

		for (i = 1; i < 8; i++)
		{
			cgi_S_RegisterSound(va("sound/weapons/saber/saberhum%d.wav", i));
		}

		for (i = 1; i < 11; i++)
		{
			cgi_S_RegisterSound(va("sound/weapons/saber/saberhup%d.wav", i));
		}
		for (i = 1; i < 4; i++)
		{
			cgi_S_RegisterSound(va("sound/weapons/saber/saberspin%d.wav", i));
		}
		for (i = 1; i < 4; i++)
		{
			cgi_S_RegisterSound(va("sound/weapons/saber/saberknock%d.mp3", i));
		}
		cgi_S_RegisterSound("sound/weapons/saber/saber_catch.mp3");
		cgi_S_RegisterSound("sound/weapons/saber/sabercatch.mp3");
		for (i = 1; i < 4; i++)
		{
			cgi_S_RegisterSound(va("sound/weapons/saber/bounce%d.wav", i));
		}
		for (i = 1; i < 4; i++)
		{
			cgi_S_RegisterSound(va("sound/weapons/saber/saber_goodparry%d.mp3", i));
		}
		for (i = 1; i < 4; i++)
		{
			cgi_S_RegisterSound(va("sound/weapons/saber/saber_perfectblock%d.mp3", i));
		}
		cgi_S_RegisterSound("sound/weapons/saber/hitwater.wav");
		cgi_S_RegisterSound("sound/weapons/saber/boiling.wav");
		for (i = 1; i < 4; i++)
		{
			cgi_S_RegisterSound(va("sound/weapons/saber/rainfizz%d.wav", i));
		}
		cgi_S_RegisterSound("sound/movers/objects/saber_slam");

		//force sounds
		cgi_S_RegisterSound("sound/weapons/force/heal.mp3");
		cgi_S_RegisterSound("sound/weapons/force/speed.mp3");
		cgi_S_RegisterSound("sound/weapons/force/dash.mp3");
		cgi_S_RegisterSound("sound/weapons/force/speedloop.mp3");
		cgi_S_RegisterSound("sound/weapons/force/destruction.mp3");
		for (i = 1; i < 5; i++)
		{
			cgi_S_RegisterSound(va("sound/weapons/force/heal%d.mp3", i));
			cgi_S_RegisterSound(va("sound/weapons/force/heal%d_m.mp3", i));
			cgi_S_RegisterSound(va("sound/weapons/force/heal%d_f.mp3", i));
		}
		cgi_S_RegisterSound("sound/weapons/force/lightning.mp3");
		cgi_S_RegisterSound("sound/weapons/force/lightning2.wav");
		cgi_S_RegisterSound("sound/weapons/force/lightning3.mp3");
		cgi_S_RegisterSound("sound/weapons/force/strike.wav");
		for (i = 1; i < 4; i++)
		{
			cgi_S_RegisterSound(va("sound/weapons/force/lightninghit%d.wav", i));
		}
		cgi_S_RegisterSound("sound/weapons/force/push.mp3");
		cgi_S_RegisterSound("sound/weapons/force/pushed.mp3");
		cgi_S_RegisterSound("sound/weapons/force/pushlow.mp3");
		cgi_S_RegisterSound("sound/weapons/force/pushhard.mp3");
		cgi_S_RegisterSound("sound/weapons/force/pushyoda.mp3");
		cgi_S_RegisterSound("sound/weapons/force/repulsepush.wav");
		cgi_S_RegisterSound("sound/weapons/force/pull.wav");
		cgi_S_RegisterSound("sound/weapons/force/jump.mp3");
		cgi_S_RegisterSound("sound/weapons/force/jumpsmall.mp3");
		cgi_S_RegisterSound("sound/weapons/force/jumpbuild.mp3");
		cgi_S_RegisterSound("sound/weapons/force/grab.mp3");
		cgi_S_RegisterSound("sound/weapons/force/grip.mp3");
		cgi_S_RegisterSound("sound/weapons/force/griploop.wav");
		cgi_S_RegisterSound("sound/weapons/force/force_grasp.mp3");
		//new Jedi Academy force sounds
		cgi_S_RegisterSound("sound/weapons/force/absorb.mp3");
		cgi_S_RegisterSound("sound/weapons/force/absorbhit.mp3");
		cgi_S_RegisterSound("sound/weapons/force/absorbloop.mp3");
		cgi_S_RegisterSound("sound/weapons/force/protect.mp3");
		cgi_S_RegisterSound("sound/weapons/force/protecthit.mp3");
		cgi_S_RegisterSound("sound/weapons/force/protectloop.mp3");
		cgi_S_RegisterSound("sound/weapons/force/rage.mp3");
		cgi_S_RegisterSound("sound/weapons/force/ragehit.mp3");
		cgi_S_RegisterSound("sound/weapons/force/rageloop.mp3");
		cgi_S_RegisterSound("sound/weapons/force/see.mp3");
		cgi_S_RegisterSound("sound/weapons/force/seeloop.mp3");
		cgi_S_RegisterSound("sound/weapons/force/drain.mp3");
		cgi_S_RegisterSound("sound/weapons/force/drained.mp3");
		cgi_S_RegisterSound("sound/weapons/force/ForceStasis.mp3");
		cgi_S_RegisterSound("sound/weapons/force/repulsecharge.mp3");
		cgi_S_RegisterSound("sound/weapons/force/repulseloop.wav");
		cgi_S_RegisterSound("sound/weapons/force/DarkStasis.mp3");
		cgi_S_RegisterSound("sound/weapons/force/DarkStasis1.mp3");
		cgi_S_RegisterSound("sound/weapons/force/DarkStasis2.mp3");
		cgi_S_RegisterSound("sound/weapons/force/DarkStasis3.mp3");
		cgi_S_RegisterSound("sound/weapons/force/Darkstasisloop.wav");

		cgi_S_RegisterSound("sound/weapons/force/fear.mp3");
		cgi_S_RegisterSound("sound/weapons/force/fearfail.mp3");
		//force graphics
		cgs.media.playerShieldDamage = cgi_R_RegisterShader("gfx/misc/personalshield");
		cgs.media.forceShell = cgi_R_RegisterShader("powerups/forceshell");
		cgs.media.sightShell = cgi_R_RegisterShader("powerups/sightshell");
		cgi_R_RegisterShader("gfx/2d/jsense");
		cgi_R_RegisterShader("gfx/2d/dmgsense");
		cgi_R_RegisterShader("gfx/2d/cloaksense");
		cgi_R_RegisterShader("gfx/2d/firesense");
		cgi_R_RegisterShader("gfx/2d/stasissense");
		//force effects - FIXME: only if someone has these powers?
		theFxScheduler.RegisterEffect("force/rage2");
		theFxScheduler.RegisterEffect("force/heal2");
		theFxScheduler.RegisterEffect("force/drain_hand");

		//saber graphics
		cgs.media.saberBlurShader = cgi_R_RegisterShader("gfx/effects/sabers/saberBlur");
		cgs.media.swordTrailShader = cgi_R_RegisterShader("gfx/effects/sabers/swordTrail");
		cgs.media.yellowDroppedSaberShader = cgi_R_RegisterShader("gfx/effects/yellow_glow");
		cgi_R_RegisterShader("gfx/effects/saberDamageGlow");
		cgi_R_RegisterShader("gfx/effects/solidWhite_cull");
		cgi_R_RegisterShader("gfx/effects/forcePush");
		cgi_R_RegisterShader("gfx/effects/saberFlare");
		cgs.media.redSaberGlowShader = cgi_R_RegisterShader("gfx/effects/sabers/red_glow");
		cgs.media.redSaberCoreShader = cgi_R_RegisterShader("gfx/effects/sabers/red_line");
		cgs.media.orangeSaberGlowShader = cgi_R_RegisterShader("gfx/effects/sabers/orange_glow");
		cgs.media.orangeSaberCoreShader = cgi_R_RegisterShader("gfx/effects/sabers/orange_line");
		cgs.media.yellowSaberGlowShader = cgi_R_RegisterShader("gfx/effects/sabers/yellow_glow");
		cgs.media.yellowSaberCoreShader = cgi_R_RegisterShader("gfx/effects/sabers/yellow_line");
		cgs.media.greenSaberGlowShader = cgi_R_RegisterShader("gfx/effects/sabers/green_glow");
		cgs.media.greenSaberCoreShader = cgi_R_RegisterShader("gfx/effects/sabers/green_line");
		cgs.media.blueSaberGlowShader = cgi_R_RegisterShader("gfx/effects/sabers/blue_glow");
		cgs.media.blueSaberCoreShader = cgi_R_RegisterShader("gfx/effects/sabers/blue_line");
		cgs.media.purpleSaberGlowShader = cgi_R_RegisterShader("gfx/effects/sabers/purple_glow");
		cgs.media.purpleSaberCoreShader = cgi_R_RegisterShader("gfx/effects/sabers/purple_line");
		cgs.media.saberSolidCoreShader = cgi_R_RegisterShader("gfx/effects/sabers/solidcore_mask");
		cgs.media.saberSolidCoreHotShader = cgi_R_RegisterShader("gfx/effects/sabers/solidcore_hot");
		cgs.media.sfxSaberTrailShader = cgi_R_RegisterShader("gfx/effects/sabers/saber_trail");
		cgs.media.sfxSaberBladeShader = cgi_R_RegisterShader("gfx/effects/sabers/saber_blade");
		cgs.media.sfxSaberBlade2Shader = cgi_R_RegisterShader("gfx/effects/sabers/saber_blade_rgb");
		cgs.media.sfxSaberEndShader = cgi_R_RegisterShader("gfx/effects/sabers/saber_end");
		cgs.media.sfxSaberEnd2Shader = cgi_R_RegisterShader("gfx/effects/sabers/saber_end_rgb");
		cgs.media.rgbSaberGlowShader = cgi_R_RegisterShader("gfx/effects/sabers/rgb_glow");
		cgs.media.rgbSaberCoreShader = cgi_R_RegisterShader("gfx/effects/sabers/rgb_line");
		cgs.media.rgbSaberCore2Shader = cgi_R_RegisterShader("gfx/effects/sabers/rgb_core");
		cgs.media.blackSaberGlowShader = cgi_R_RegisterShader("gfx/effects/sabers/black_glow");
		cgs.media.blackSaberCoreShader = cgi_R_RegisterShader("gfx/effects/sabers/black_blade");
		cgs.media.blackSaberTrail = cgi_R_RegisterShader("gfx/effects/sabers/blacksaberBlur");
		cgs.media.blackSaberBlurShader = cgi_R_RegisterShader("gfx/effects/sabers/blackSaberBlur");
		cgs.media.redIgniteFlare = cgi_R_RegisterShader("gfx/effects/sabers/red_ignite_flare");
		cgs.media.greenIgniteFlare = cgi_R_RegisterShader("gfx/effects/sabers/green_ignite_flare");
		cgs.media.purpleIgniteFlare = cgi_R_RegisterShader("gfx/effects/sabers/purple_ignite_flare");
		cgs.media.blueIgniteFlare = cgi_R_RegisterShader("gfx/effects/sabers/blue_ignite_flare");
		cgs.media.orangeIgniteFlare = cgi_R_RegisterShader("gfx/effects/sabers/orange_ignite_flare");
		cgs.media.yellowIgniteFlare = cgi_R_RegisterShader("gfx/effects/sabers/yellow_ignite_flare");
		cgs.media.limeSaberGlowShader = cgi_R_RegisterShader("gfx/effects/sabers/lime_glow");
		cgs.media.limeSaberCoreShader = cgi_R_RegisterShader("gfx/effects/sabers/lime_line");
		//TFA Sabers
		cgs.media.rgbTFASaberCoreShader = cgi_R_RegisterShader("gfx/effects/TFASabers/blade_TFA");

		cgs.media.unstableBlurShader = cgi_R_RegisterShader("gfx/effects/TFASabers/trail_unstable");
		//cgs.media.unstableRedSaberCoreShader = cgi_R_RegisterShader("gfx/effects/sabers/unstable_red_line");
		cgs.media.unstableRedSaberCoreShader = cgi_R_RegisterShader("gfx/effects/TFASabers/blade_TFA");

		//Original Trilogy Sabers
		cgs.media.otSaberCoreShader = cgi_R_RegisterShader("gfx/effects/OTsabers/ot_saberCore");
		cgs.media.redOTGlowShader = cgi_R_RegisterShader("gfx/effects/OTsabers/ot_redGlow");
		cgs.media.orangeOTGlowShader = cgi_R_RegisterShader("gfx/effects/OTsabers/ot_orangeGlow");
		cgs.media.yellowOTGlowShader = cgi_R_RegisterShader("gfx/effects/OTsabers/ot_yellowGlow");
		cgs.media.greenOTGlowShader = cgi_R_RegisterShader("gfx/effects/OTsabers/ot_greenGlow");
		cgs.media.blueOTGlowShader = cgi_R_RegisterShader("gfx/effects/OTsabers/ot_blueGlow");
		cgs.media.purpleOTGlowShader = cgi_R_RegisterShader("gfx/effects/OTsabers/ot_purpleGlow");

		//Episode I Sabers
		cgs.media.ep1SaberCoreShader = cgi_R_RegisterShader("gfx/effects/Ep1Sabers/saber_core");
		cgs.media.redEp1GlowShader = cgi_R_RegisterShader("gfx/effects/Ep1Sabers/red_glowa");
		cgs.media.orangeEp1GlowShader = cgi_R_RegisterShader("gfx/effects/Ep1Sabers/orange_glowa");
		cgs.media.yellowEp1GlowShader = cgi_R_RegisterShader("gfx/effects/Ep1Sabers/yellow_glowa");
		cgs.media.greenEp1GlowShader = cgi_R_RegisterShader("gfx/effects/Ep1Sabers/green_glowa");
		cgs.media.blueEp1GlowShader = cgi_R_RegisterShader("gfx/effects/Ep1Sabers/blue_glowa");
		cgs.media.purpleEp1GlowShader = cgi_R_RegisterShader("gfx/effects/Ep1Sabers/purple_glowa");
		//Episode II Sabers
		cgs.media.ep2SaberCoreShader = cgi_R_RegisterShader("gfx/effects/Ep2Sabers/saber_core");
		cgs.media.whiteIgniteFlare = cgi_R_RegisterShader("gfx/effects/Ep2Sabers/white_ignite_flare");
		cgs.media.blackIgniteFlare = cgi_R_RegisterShader("gfx/effects/Ep3Sabers/black_ignite_flare");
		cgs.media.redEp2GlowShader = cgi_R_RegisterShader("gfx/effects/Ep2Sabers/red_glowa");
		cgs.media.orangeEp2GlowShader = cgi_R_RegisterShader("gfx/effects/Ep2Sabers/orange_glowa");
		cgs.media.yellowEp2GlowShader = cgi_R_RegisterShader("gfx/effects/Ep2Sabers/yellow_glowa");
		cgs.media.greenEp2GlowShader = cgi_R_RegisterShader("gfx/effects/Ep2Sabers/green_glowa");
		cgs.media.blueEp2GlowShader = cgi_R_RegisterShader("gfx/effects/Ep2Sabers/blue_glowa");
		cgs.media.purpleEp2GlowShader = cgi_R_RegisterShader("gfx/effects/Ep2Sabers/purple_glowa");
		//Episode III Sabers
		cgs.media.ep3SaberCoreShader = cgi_R_RegisterShader("gfx/effects/Ep3Sabers/saber_core");
		cgs.media.whiteIgniteFlare02 = cgi_R_RegisterShader("gfx/effects/Ep3Sabers/white_ignite_flare");
		cgs.media.blackIgniteFlare02 = cgi_R_RegisterShader("gfx/effects/Ep3Sabers/black_ignite_flare");
		cgs.media.redEp3GlowShader = cgi_R_RegisterShader("gfx/effects/Ep3Sabers/red_glowa");
		cgs.media.orangeEp3GlowShader = cgi_R_RegisterShader("gfx/effects/Ep3Sabers/orange_glowa");
		cgs.media.yellowEp3GlowShader = cgi_R_RegisterShader("gfx/effects/Ep3Sabers/yellow_glowa");
		cgs.media.greenEp3GlowShader = cgi_R_RegisterShader("gfx/effects/Ep3Sabers/green_glowa");
		cgs.media.blueEp3GlowShader = cgi_R_RegisterShader("gfx/effects/Ep3Sabers/blue_glowa");
		cgs.media.purpleEp3GlowShader = cgi_R_RegisterShader("gfx/effects/Ep3Sabers/purple_glowa");

		cgs.media.forceCoronaShader = cgi_R_RegisterShaderNoMip("gfx/hud/force_swirl");

		//new Jedi Academy force graphics
		cgs.media.drainShader = cgi_R_RegisterShader("gfx/misc/redLine");

		//for grip slamming into walls
		theFxScheduler.RegisterEffect("env/impact_dustonly");
		cgi_S_RegisterSound("sound/weapons/melee/punch1.mp3");
		cgi_S_RegisterSound("sound/weapons/melee/punch2.mp3");
		cgi_S_RegisterSound("sound/weapons/melee/punch3.mp3");
		cgi_S_RegisterSound("sound/weapons/melee/punch4.mp3");

		//For kicks with saber staff...
		theFxScheduler.RegisterEffect("melee/kick_impact");

		//Kothos beam
		cgi_R_RegisterShader("gfx/misc/dr1");
		break;

	case WP_SBD_PISTOL: //SBD WEAPON
		cgs.effects.briar_pistolShotEffect = theFxScheduler.RegisterEffect("briar_pistol/shot");
		cgs.effects.briar_pistolNPCShotEffect = theFxScheduler.RegisterEffect("briar_pistol/npcshot");
		cgs.effects.briar_pistolPowerupShotEffect = theFxScheduler.RegisterEffect("briar_pistol/crackleShot");
		cgs.effects.briar_pistolWallImpactEffect = theFxScheduler.RegisterEffect("briar_pistol/wall_impact");
		cgs.effects.briar_pistolWallImpactEffect2 = theFxScheduler.RegisterEffect("briar_pistol/wall_impact2");
		cgs.effects.briar_pistolWallImpactEffect3 = theFxScheduler.RegisterEffect("briar_pistol/wall_impact3");
		cgs.effects.briar_pistolFleshImpactEffect = theFxScheduler.RegisterEffect("briar_pistol/flesh_impact");
		cgs.effects.briar_pistolDroidImpactEffect = theFxScheduler.RegisterEffect("briar_pistol/droid_impact");
		// Note....these are temp shared effects
		theFxScheduler.RegisterEffect("briar_pistol/deflectblock");
		theFxScheduler.RegisterEffect("briar_pistol/deflect");
		theFxScheduler.RegisterEffect("blaster/smoke_bolton"); // note: this will be called game side
		break;
	case WP_BRYAR_PISTOL: //KYLE WEAPON
		cgs.effects.bryaroldShotEffect = theFxScheduler.RegisterEffect("bryar_old/shot");
		theFxScheduler.RegisterEffect("bryar_old/NPCshot");
		cgs.effects.bryaroldPowerupShotEffect = theFxScheduler.RegisterEffect("bryar_old/crackleShot");
		cgs.effects.bryaroldWallImpactEffect = theFxScheduler.RegisterEffect("bryar_old/wall_impact");
		cgs.effects.bryaroldWallImpactEffect2 = theFxScheduler.RegisterEffect("bryar_old/wall_impact2");
		cgs.effects.bryaroldWallImpactEffect3 = theFxScheduler.RegisterEffect("bryar_old/wall_impact3");
		cgs.effects.bryaroldFleshImpactEffect = theFxScheduler.RegisterEffect("bryar_old/flesh_impact");

		// Note....these are temp shared effects
		theFxScheduler.RegisterEffect("blaster/deflect");
		theFxScheduler.RegisterEffect("blaster/smoke_bolton"); // note: this will be called game side
		break;
	case WP_BLASTER_PISTOL: // enemy version
	case WP_JAWA:
		cgs.effects.bryarShotEffect = theFxScheduler.RegisterEffect("bryar/shot");
		theFxScheduler.RegisterEffect("bryar/NPCshot");
		cgs.effects.bryarPowerupShotEffect = theFxScheduler.RegisterEffect("bryar/crackleShot");
		cgs.effects.bryarWallImpactEffect = theFxScheduler.RegisterEffect("bryar/wall_impact");
		cgs.effects.bryarWallImpactEffect2 = theFxScheduler.RegisterEffect("bryar/wall_impact2");
		cgs.effects.bryarWallImpactEffect3 = theFxScheduler.RegisterEffect("bryar/wall_impact3");
		cgs.effects.bryarFleshImpactEffect = theFxScheduler.RegisterEffect("bryar/flesh_impact");

		// Note....these are temp shared effects
		theFxScheduler.RegisterEffect("blaster/deflect");
		theFxScheduler.RegisterEffect("blaster/smoke_bolton"); // note: this will be called game side
		break;

	case WP_BLASTER:
	case WP_DROIDEKA:
		cgs.effects.blasterShotEffect = theFxScheduler.RegisterEffect("blaster/shot");
		theFxScheduler.RegisterEffect("blaster/NPCshot");
		cgs.effects.DroidekaShotEffect = theFxScheduler.RegisterEffect("droideka/shot");
		theFxScheduler.RegisterEffect("droideka/shotnpc");
		cgs.effects.blasterWallImpactEffect = theFxScheduler.RegisterEffect("blaster/wall_impact");
		cgs.effects.blasterFleshImpactEffect = theFxScheduler.RegisterEffect("blaster/flesh_impact");
		cgs.effects.blasterDroidImpactEffect = theFxScheduler.RegisterEffect("blaster/droid_impact");
		theFxScheduler.RegisterEffect("blaster/deflect");
		theFxScheduler.RegisterEffect("blaster/deflect_passthrough");
		theFxScheduler.RegisterEffect("blaster/smoke_bolton"); // note: this will be called game side
		break;

	case WP_DISRUPTOR:
		theFxScheduler.RegisterEffect("disruptor/wall_impact");
		theFxScheduler.RegisterEffect("disruptor/flesh_impact");
		theFxScheduler.RegisterEffect("disruptor/alt_miss");
		theFxScheduler.RegisterEffect("disruptor/alt_hit");
		theFxScheduler.RegisterEffect("disruptor/line_cap");
		theFxScheduler.RegisterEffect("disruptor/death_smoke");

		cgi_R_RegisterShader("gfx/effects/redLine");
		cgi_R_RegisterShader("gfx/misc/whiteline2");
		cgi_R_RegisterShader("gfx/effects/smokeTrail");
		cgi_R_RegisterShader("gfx/effects/burn");

		cgi_R_RegisterShaderNoMip("gfx/2d/crop_charge");

		// zoom sounds
		cgi_S_RegisterSound("sound/weapons/disruptor/zoomstart.wav");
		cgi_S_RegisterSound("sound/weapons/disruptor/zoomend.wav");
		cgs.media.disruptorZoomLoop = cgi_S_RegisterSound("sound/weapons/disruptor/zoomloop.wav");

		// Disruptor gun zoom interface
		cgs.media.disruptorMask = cgi_R_RegisterShader("gfx/2d/cropCircle2");
		cgs.media.disruptorInsert = cgi_R_RegisterShader("gfx/2d/cropCircle");
		cgs.media.disruptorLight = cgi_R_RegisterShader("gfx/2d/cropCircleGlow");
		cgs.media.disruptorInsertTick = cgi_R_RegisterShader("gfx/2d/insertTick");
		break;

	case WP_BOWCASTER:
		cgs.effects.bowcasterShotEffect = theFxScheduler.RegisterEffect("bowcaster/shot");
		cgs.effects.bowcasterBounceEffect = theFxScheduler.RegisterEffect("bowcaster/bounce_wall");
		cgs.effects.bowcasterImpactEffect = theFxScheduler.RegisterEffect("bowcaster/explosion");
		theFxScheduler.RegisterEffect("bowcaster/deflect");
		break;

	case WP_WRIST_BLASTER:
	case WP_REPEATER:
	case WP_Z6_ROTARY_CANNON:
		theFxScheduler.RegisterEffect("repeater/muzzle_smoke");
		theFxScheduler.RegisterEffect("repeater/projectile");
		theFxScheduler.RegisterEffect("repeater/alt_projectile");
		theFxScheduler.RegisterEffect("repeater/wall_impact");
		theFxScheduler.RegisterEffect("repeater/concussion");

		cgs.effects.cloneShotEffect = theFxScheduler.RegisterEffect("clone/projectile");
		cgs.effects.cloneWallImpactEffect = theFxScheduler.RegisterEffect("clone/wall_impact");
		cgs.effects.cloneFleshImpactEffect = theFxScheduler.RegisterEffect("clone/flesh_impact");
		cgs.effects.repeaterProjectileEffect = theFxScheduler.RegisterEffect("repeater/projectile");
		cgs.effects.repeaterAltProjectileEffect = theFxScheduler.RegisterEffect("repeater/alt_projectile");
		cgs.effects.repeaterWallImpactEffect = theFxScheduler.RegisterEffect("repeater/wall_impact");
		cgs.effects.repeaterFleshImpactEffect = theFxScheduler.RegisterEffect("repeater/flesh_impact");
		cgs.effects.repeaterAltWallImpactEffect = theFxScheduler.RegisterEffect("repeater/concussion");
		break;

	case WP_DEMP2:
		theFxScheduler.RegisterEffect("demp2/projectile");
		theFxScheduler.RegisterEffect("demp2/wall_impact");
		theFxScheduler.RegisterEffect("demp2/flesh_impact");
		theFxScheduler.RegisterEffect("demp2/altDetonate");
		cgi_R_RegisterModel("models/items/sphere.md3");
		cgi_R_RegisterShader("gfx/effects/demp2shell");
		cgs.effects.demp2ProjectileEffect = theFxScheduler.RegisterEffect("demp2/projectile");
		cgs.effects.demp2WallImpactEffect = theFxScheduler.RegisterEffect("demp2/wall_impact");
		cgs.effects.demp2FleshImpactEffect = theFxScheduler.RegisterEffect("demp2/flesh_impact");
		break;

	case WP_ATST_MAIN:
		theFxScheduler.RegisterEffect("atst/shot");
		theFxScheduler.RegisterEffect("atst/wall_impact");
		theFxScheduler.RegisterEffect("atst/flesh_impact");
		theFxScheduler.RegisterEffect("atst/droid_impact");
		break;

	case WP_ATST_SIDE:
		// For the ALT fire
		theFxScheduler.RegisterEffect("atst/side_alt_shot");
		theFxScheduler.RegisterEffect("atst/side_alt_explosion");

		// For the regular fire
		theFxScheduler.RegisterEffect("atst/side_main_shot");
		theFxScheduler.RegisterEffect("atst/side_main_impact");
		break;

	case WP_FLECHETTE:
		cgs.effects.flechetteShotEffect = theFxScheduler.RegisterEffect("flechette/shot");
		cgs.effects.flechetteAltShotEffect = theFxScheduler.RegisterEffect("flechette/alt_shot");
		cgs.effects.flechetteShotDeathEffect = theFxScheduler.RegisterEffect("flechette/wall_impact"); // shot death
		cgs.effects.flechetteFleshImpactEffect = theFxScheduler.RegisterEffect("flechette/flesh_impact");
		cgs.effects.flechetteRicochetEffect = theFxScheduler.RegisterEffect("flechette/ricochet");

		theFxScheduler.RegisterEffect("flechette/alt_blow");
		break;

	case WP_ROCKET_LAUNCHER:
		theFxScheduler.RegisterEffect("rocket/shot");
		theFxScheduler.RegisterEffect("rocket/explosion");

		cgi_R_RegisterShaderNoMip("gfx/2d/wedge");
		cgi_R_RegisterShaderNoMip("gfx/2d/lock");

		cgi_S_RegisterSound("sound/weapons/rocket/lock.wav");
		cgi_S_RegisterSound("sound/weapons/rocket/tick.wav");
		break;

	case WP_CONCUSSION:
		//Primary
		theFxScheduler.RegisterEffect("concussion/shot");
		theFxScheduler.RegisterEffect("concussion/explosion");
		//Alt
		theFxScheduler.RegisterEffect("concussion/alt_miss");
		theFxScheduler.RegisterEffect("concussion/alt_hit");
		theFxScheduler.RegisterEffect("concussion/alt_ring");
		//not used (eventually)?
		cgi_R_RegisterShader("gfx/effects/blueLine");
		cgi_R_RegisterShader("gfx/misc/whiteline2");
		break;

	case WP_THERMAL:
		cgs.media.grenadeBounce1 = cgi_S_RegisterSound("sound/weapons/thermal/bounce1.wav");
		cgs.media.grenadeBounce2 = cgi_S_RegisterSound("sound/weapons/thermal/bounce2.wav");

		cgi_S_RegisterSound("sound/weapons/thermal/thermloop.wav");
		cgi_S_RegisterSound("sound/weapons/thermal/warning.wav");
		theFxScheduler.RegisterEffect("thermal/explosion");
		theFxScheduler.RegisterEffect("thermal/shockwave");
		break;

	case WP_TRIP_MINE:
		theFxScheduler.RegisterEffect("tripMine/explosion");
		theFxScheduler.RegisterEffect("tripMine/laser");
		theFxScheduler.RegisterEffect("tripMine/laserImpactGlow");
		theFxScheduler.RegisterEffect("tripMine/glowBit");

		cgs.effects.tripminelaser = theFxScheduler.RegisterEffect("tripMine/laser");
		cgs.effects.tripminelaserImpactGlow = theFxScheduler.RegisterEffect("tripMine/laserImpactGlow");
		cgs.effects.tripmineglowBit = theFxScheduler.RegisterEffect("tripMine/glowBit");

		cgs.media.tripMineStickSound = cgi_S_RegisterSound("sound/weapons/laser_trap/stick.wav");
		cgi_S_RegisterSound("sound/weapons/laser_trap/warning.wav");
		cgi_S_RegisterSound("sound/weapons/laser_trap/hum_loop.wav");
		cgs.media.tripMineBeamSound = cgi_S_RegisterSound("sound/weapons/laser_trap/trip_beam.wav");
		break;

	case WP_DET_PACK:
		theFxScheduler.RegisterEffect("detpack/explosion.efx");

		cgs.media.detPackStickSound = cgi_S_RegisterSound("sound/weapons/detpack/stick.wav");
		cgi_R_RegisterModel("models/weapons2/detpack/detpack.md3");
		cgi_S_RegisterSound("sound/weapons/detpack/warning.wav");
		cgi_S_RegisterSound("sound/weapons/explosions/explode5.wav");
		break;

	case WP_EMPLACED_GUN:
		theFxScheduler.RegisterEffect("emplaced/shot");
		theFxScheduler.RegisterEffect("emplaced/shotNPC");
		theFxScheduler.RegisterEffect("emplaced/wall_impact");
		//E-Web, too, can't tell here which one you wanted, so...
		theFxScheduler.RegisterEffect("eweb/shot");
		theFxScheduler.RegisterEffect("eweb/shotNPC");
		theFxScheduler.RegisterEffect("eweb/wall_impact");
		theFxScheduler.RegisterEffect("eweb/flesh_impact");

		cgi_R_RegisterShader("models/map_objects/imp_mine/turret_chair_dmg");
		cgi_R_RegisterShader("models/map_objects/imp_mine/turret_chair_on");

		cgs.media.emplacedHealthBarShader = cgi_R_RegisterShaderNoMip("gfx/hud/health_frame");
		cgs.media.atstHealthBarShader = cgi_R_RegisterShaderNoMip("gfx/hud/health_frame");
		cgs.media.ladyLuckHealthShader = cgi_R_RegisterShaderNoMip("gfx/hud/ladyluck_health_frame");
		cgs.media.turretComputerOverlayShader = cgi_R_RegisterShaderNoMip("gfx/hud/generic_target");
		cgs.media.turretCrossHairShader = cgi_R_RegisterShaderNoMip("gfx/2d/panel_crosshair");
		break;

	case WP_MELEE:
		theFxScheduler.RegisterEffect("melee/punch_impact");
		theFxScheduler.RegisterEffect("melee/kick_impact");
		cgi_S_RegisterSound("sound/weapons/melee/punch1.mp3");
		cgi_S_RegisterSound("sound/weapons/melee/punch2.mp3");
		cgi_S_RegisterSound("sound/weapons/melee/punch3.mp3");
		cgi_S_RegisterSound("sound/weapons/melee/punch4.mp3");

		theFxScheduler.RegisterEffect("blaster/flesh_impact");
		theFxScheduler.RegisterEffect("impacts/droid_impact1");

		if (weapon_num == WP_MELEE)
		{
			//grapple hook
			MAKERGB(weaponInfo->flashDlightColor, 0.6f, 0.6f, 1.0f);
			MAKERGB(weaponInfo->missileDlightColor, 1, 0.75f, 0.6f);
			weaponInfo->missileModel = cgi_R_RegisterModel("models/items/hook.md3");
			weaponInfo->missileSound = cgi_S_RegisterSound("sound/weapons/grapple/hookfire.wav");
			weaponInfo->missileTrailFunc = CG_GrappleTrail;
			weaponInfo->missileDlight = 200;
			weaponInfo->wiTrailTime = 600;
			weaponInfo->trailRadius = 64;
		}
		break;
	case WP_TUSKEN_STAFF:
		//TEMP
		theFxScheduler.RegisterEffect("melee/punch_impact");
		theFxScheduler.RegisterEffect("melee/kick_impact");
		cgi_S_RegisterSound("sound/weapons/melee/punch1.mp3");
		cgi_S_RegisterSound("sound/weapons/melee/punch2.mp3");
		cgi_S_RegisterSound("sound/weapons/melee/punch3.mp3");
		cgi_S_RegisterSound("sound/weapons/melee/punch4.mp3");
		break;

	case WP_STUN_BATON:
		cgi_R_RegisterShader("gfx/effects/stunPass");
		theFxScheduler.RegisterEffect("stunBaton/flesh_impact");
		theFxScheduler.RegisterEffect("impacts/droid_impact1");
		cgi_S_RegisterSound("sound/weapons/baton/idle.wav");
		cgi_S_RegisterSound("sound/weapons/baton/idle.wav");
		cgi_S_RegisterSound("sound/weapons/concussion/idle_lp.wav");
		cgi_S_RegisterSound("sound/weapons/noghri/fire.mp3");
		MAKERGB(weaponInfo->flashDlightColor, 0.6f, 0.6f, 1.0f);
		MAKERGB(weaponInfo->missileDlightColor, 1, 0.75f, 0.6f);
		weaponInfo->missileModel = cgi_R_RegisterModel("models/weapons2/golan_arms/projectileMain.md3");
		weaponInfo->alt_missileModel = cgi_R_RegisterModel("models/weapons2/golan_arms/projectileMain.md3");
		if (cg_com_rend2.integer == 0) //rend2 is off
		{
			weaponInfo->missileTrailFunc = CG_StunTrail;
		}
		break;

	case WP_TURRET:
		theFxScheduler.RegisterEffect("turret/shot");
		theFxScheduler.RegisterEffect("turret/wall_impact");
		theFxScheduler.RegisterEffect("turret/flesh_impact");
		break;

	case WP_TUSKEN_RIFLE:
		//melee
		theFxScheduler.RegisterEffect("melee/punch_impact");
		cgi_S_RegisterSound("sound/weapons/melee/punch1.mp3");
		cgi_S_RegisterSound("sound/weapons/melee/punch2.mp3");
		cgi_S_RegisterSound("sound/weapons/melee/punch3.mp3");
		cgi_S_RegisterSound("sound/weapons/melee/punch4.mp3");
		//fire
		theFxScheduler.RegisterEffect("tusken/shot");
		theFxScheduler.RegisterEffect("tusken/hit");
		theFxScheduler.RegisterEffect("tusken/hitwall");

		break;

	case WP_SCEPTER:
		// Register scepter effects and sounds so clients play the loop/warmup
		theFxScheduler.RegisterEffect("scepter/beam_warmup.efx");
		theFxScheduler.RegisterEffect("scepter/beam.efx");
		theFxScheduler.RegisterEffect("scepter/slam_warmup.efx");
		theFxScheduler.RegisterEffect("scepter/slam.efx");
		theFxScheduler.RegisterEffect("scepter/impact.efx");
		cgi_S_RegisterSound("sound/weapons/scepter/loop.wav");
		cgi_S_RegisterSound("sound/weapons/scepter/slam_warmup.wav");
		cgi_S_RegisterSound("sound/weapons/scepter/beam_warmup.wav");
		cgi_S_RegisterSound("sound/weapons/scepter/recharge.wav");
		break;

	case WP_NOGHRI_STICK:
		//fire
		theFxScheduler.RegisterEffect("noghri_stick/shot");
		theFxScheduler.RegisterEffect("noghri_stick/flesh_impact");
		//explosion
		theFxScheduler.RegisterEffect("noghri_stick/gas_cloud");
		//cgi_S_RegisterSound("sound/weapons/noghri/smoke.wav");
		break;

	case WP_TIE_FIGHTER:
		theFxScheduler.RegisterEffect("ships/imp_blastershot");
		break;
	default:;
	}
}

/*
=================
CG_RegisterItemVisuals

The server says this item is used on this level
=================
*/
void CG_RegisterItemVisuals(const int itemNum)
{
	itemInfo_t* itemInfo = &cg_items[itemNum];
	if (itemInfo->registered)
	{
		return;
	}

	const gitem_t* item = &bg_itemlist[itemNum];

	memset(itemInfo, 0, sizeof * itemInfo);
	itemInfo->registered = qtrue;

	itemInfo->models = cgi_R_RegisterModel(item->world_model);

	if (item->icon && item->icon[0])
	{
		itemInfo->icon = cgi_R_RegisterShaderNoMip(item->icon);
	}
	else
	{
		itemInfo->icon = -1;
	}

	if (item->giType == IT_WEAPON)
	{
		CG_RegisterWeapon(item->giTag);
	}

	// some ammo types are actually the weapon, like in the case of explosives
	if (item->giType == IT_AMMO)
	{
		switch (item->giTag)
		{
		case AMMO_THERMAL:
			CG_RegisterWeapon(WP_THERMAL);
			break;
		case AMMO_TRIPMINE:
			CG_RegisterWeapon(WP_TRIP_MINE);
			break;
		case AMMO_DETPACK:
			CG_RegisterWeapon(WP_DET_PACK);
			break;
		default:;
		}
	}

	if (item->giType == IT_HOLDABLE)
	{
		// This should be set up to actually work.
		switch (item->giTag)
		{
		case INV_SEEKER:
			cgi_S_RegisterSound("sound/chars/seeker/misc/fire.wav");
			cgi_S_RegisterSound("sound/chars/seeker/misc/hiss.wav");
			theFxScheduler.RegisterEffect("env/small_explode");

			CG_RegisterWeapon(WP_BLASTER);
			break;

		case INV_SENTRY:
			CG_RegisterWeapon(WP_TURRET);
			cgi_S_RegisterSound("sound/player/use_sentry");
			break;

		case INV_ELECTROBINOCULARS:
			// Binocular interface
			cgs.media.binocularCircle = cgi_R_RegisterShader("gfx/2d/binCircle");
			cgs.media.binocularMask = cgi_R_RegisterShader("gfx/2d/binMask");
			cgs.media.binocularArrow = cgi_R_RegisterShader("gfx/2d/binSideArrow");
			cgs.media.binocularTri = cgi_R_RegisterShader("gfx/2d/binTopTri");
			cgs.media.binocularStatic = cgi_R_RegisterShader("gfx/2d/binocularWindow");
			cgs.media.binocularOverlay = cgi_R_RegisterShader("gfx/2d/binocularNumOverlay");
			break;

		case INV_LIGHTAMP_GOGGLES:
			// LA Goggles Shaders
			cgs.media.laGogglesStatic = cgi_R_RegisterShader("gfx/2d/lagogglesWindow");
			cgs.media.laGogglesMask = cgi_R_RegisterShader("gfx/2d/amp_mask");
			cgs.media.laGogglesSideBit = cgi_R_RegisterShader("gfx/2d/side_bit");
			cgs.media.laGogglesBracket = cgi_R_RegisterShader("gfx/2d/bracket");
			cgs.media.laGogglesArrow = cgi_R_RegisterShader("gfx/2d/bracket2");
			break;

		case INV_BACTA_CANISTER:
			for (int i = 1; i < 5; i++)
			{
				cgi_S_RegisterSound(va("sound/weapons/force/heal%d.mp3", i));
				cgi_S_RegisterSound(va("sound/weapons/force/heal%d_m.mp3", i));
				cgi_S_RegisterSound(va("sound/weapons/force/heal%d_f.mp3", i));
			}
			break;

		case INV_BARRIER:
			cgi_S_RegisterSound("sound/barrier/barrier_on.mp3");
			cgi_S_RegisterSound("sound/barrier/barrier_loop.wav");
			cgi_S_RegisterSound("sound/barrier/barrier_off.mp3");
			break;
		default:;
		}
	}
}

/*
========================================================================================

VIEW WEAPON

========================================================================================
*/

/*
=================
CG_MapTorsoToWeaponFrame

animations MUST match the defined pattern!
the weapon hand animation has 3 anims,
	6 frames of attack
	4 frames of drop
	5 frames of raise

  if the torso anim does not match these lengths, it will not animate correctly!
=================
*/
extern qboolean ValidAnimFileIndex(int index);

static int CG_MapTorsoToWeaponFrame(const clientInfo_t* ci, const int frame, const int animNum, int weaponNum, int firing)
{
	// we should use the animNum to map a weapon frame instead of relying on the torso frame
	if (!ValidAnimFileIndex(ci->animFileIndex))
	{
		return 0;
	}
	const animation_t* animations = level.knownAnimFileSets[ci->animFileIndex].animations;
	int ret = 0;

	switch (animNum)
	{
	case TORSO_WEAPONREADY2_JANGO:
	case TORSO_WEAPONREADY2_CLO:
	case TORSO_WEAPONREADY3_BDROID:
	case TORSO_WEAPONREADY2_MD9:
	case TORSO_WEAPONREADY1:
	case TORSO_WEAPONREADY2:
	case TORSO_WEAPONREADY3:
	case TORSO_WEAPONREADY4:
	case TORSO_WEAPONREADY10:
		ret = 0;
		break;
#else
/*
Ghoul2 Insert End
*/

/*
=================
CG_RegisterItemVisuals

The server says this item is used on this level
=================
*/
void CG_RegisterItemVisuals(const int itemNum)
{
	if (itemNum < 0 || itemNum >= bg_numItems)
	{
		trap->Error(ERR_DROP, "CG_RegisterItemVisuals: itemNum %d out of range [0-%d]", itemNum, bg_numItems - 1);
	}

	itemInfo_t* itemInfo = &cg_items[itemNum];
	if (itemInfo->registered)
	{
		return;
	}

	const gitem_t* item = &bg_itemlist[itemNum];

	memset(itemInfo, 0, sizeof * itemInfo);
	itemInfo->registered = qtrue;

	if (item->giType == IT_TEAM &&
		(item->giTag == PW_REDFLAG || item->giTag == PW_BLUEFLAG) &&
		cgs.gametype == GT_CTY)
	{
		//in CTY the flag model is different
		itemInfo->models[0] = trap->R_RegisterModel(item->world_model[1]);
	}
	else if (item->giType == IT_WEAPON &&
		(item->giTag == WP_THERMAL || item->giTag == WP_TRIP_MINE || item->giTag == WP_DET_PACK))
	{
		itemInfo->models[0] = trap->R_RegisterModel(item->world_model[1]);
	}
	else
	{
		itemInfo->models[0] = trap->R_RegisterModel(item->world_model[0]);
	}
	/*
	Ghoul2 Insert Start
	*/
	if (!Q_stricmp(&item->world_model[0][strlen(item->world_model[0]) - 4], ".glm"))
	{
		const int handle = trap->G2API_InitGhoul2Model(&itemInfo->g2Models[0], item->world_model[0], 0, 0, 0, 0, 0);
		if (handle < 0)
		{
			itemInfo->g2Models[0] = NULL;
		}
		else
		{
			itemInfo->radius[0] = 60;
		}
	}
	/*
	Ghoul2 Insert End
	*/
	if (item->icon)
	{
		if (item->giType == IT_HEALTH)
		{
			//medpack gets nomip'd by the ui or something I guess.
			itemInfo->icon = trap->R_RegisterShaderNoMip(item->icon);
		}
		else
		{
			itemInfo->icon = trap->R_RegisterShader(item->icon);
		}
	}
	else
	{
		itemInfo->icon = 0;
	}

	if (item->giType == IT_WEAPON)
	{
		CG_RegisterWeapon(item->giTag);
	}

	//
	// powerups have an accompanying ring or sphere
	//
	if (item->giType == IT_POWERUP || item->giType == IT_HEALTH ||
		item->giType == IT_ARMOR || item->giType == IT_HOLDABLE)
	{
		if (item->world_model[1])
		{
			itemInfo->models[1] = trap->R_RegisterModel(item->world_model[1]);
		}
	}
}

/*
========================================================================================

VIEW WEAPON

========================================================================================
*/

#define WEAPON_FORCE_BUSY_HOLSTER

#ifdef WEAPON_FORCE_BUSY_HOLSTER
//rww - this was done as a last resort. Forgive me.
static int cgWeapFrame = 0;
static int cgWeapFrameTime = 0;
#endif

/*
=================
CG_MapTorsoToWeaponFrame

=================
*/
static int CG_MapTorsoToWeaponFrame(const int frame, const int animNum)
{
	const animation_t* animations = bgHumanoidAnimations;
#ifdef WEAPON_FORCE_BUSY_HOLSTER
	if (cg.snap->ps.forceHandExtend != HANDEXTEND_NONE || cgWeapFrameTime > cg.time)
	{
		// the reason for the after delay is so that it doesn't snap the weapon frame to the "idle" (0) frame for a very quick moment
		if (cgWeapFrame < 6)
		{
			cgWeapFrame = 6;
			cgWeapFrameTime = cg.time + 10;
		}

		else if (cgWeapFrameTime < cg.time && cgWeapFrame < 10)
		{
			cgWeapFrame++;
			cgWeapFrameTime = cg.time + 10;
		}

		else if (cg.snap->ps.forceHandExtend != HANDEXTEND_NONE && cgWeapFrame == 10)
			cgWeapFrameTime = cg.time + 100;

		return cgWeapFrame;
	}
	cgWeapFrame = 0;
	cgWeapFrameTime = 0;
#endif

	switch (animNum)
	{
#endif

	case TORSO_DROPWEAP1:
		if (frame >= animations[animNum].firstFrame && frame < animations[animNum].firstFrame + 5)
		{
#ifdef SP_GAME
			ret = frame - animations[animNum].firstFrame + 6;
#else
			return frame - animations[animNum].firstFrame + 6;
#endif
		}
		break;

	case TORSO_RAISEWEAP1:
		if (frame >= animations[animNum].firstFrame && frame < animations[animNum].firstFrame + 4)
		{
#ifdef SP_GAME
			ret = frame - animations[animNum].firstFrame + 6 + 5;
#else
			return frame - animations[animNum].firstFrame + 6 + 4;
#endif
		}
		break;

	case BOTH_ATTACK2_JANGO:
	case BOTH_ATTACK2_CLO:
	case BOTH_ATTACK3_BDROID:
	case BOTH_ATTACK_DUAL_JANGO:
	case BOTH_ATTACK_FP_JANGO:
	case BOTH_ATTACK2_MD9:
	case BOTH_ATTACK1:
	case BOTH_ATTACK2:
	case BOTH_ATTACK3:
	case BOTH_ATTACK4:
#ifndef SP_GAME
	case BOTH_ATTACK10:
#endif
	case BOTH_ATTACK_FP:
	case BOTH_ATTACK_DUAL:
#ifndef SP_GAME
	case BOTH_THERMAL_THROW:
#endif
		if (frame >= animations[animNum].firstFrame && frame < animations[animNum].firstFrame + 6)
		{
#ifdef SP_GAME
			ret = 1 + (frame - animations[animNum].firstFrame);
		}
		break;
	default:
		break;
	}

	return ret;
}

/*
======================
CG_MachinegunSpinAngle
======================
*/
constexpr auto SPIN_SPEED = 0.9f;
constexpr auto COAST_TIME = 1000;

float CG_MachinegunSpinAngle(centity_t* cent)
{
#else
			return 1 + (frame - animations[animNum].firstFrame);
		}

		break;
	default:;
	}
	return -1;
}

/*
======================
CG_MachinegunSpinAngle
======================
*/

#define     SPIN_SPEED  0.9f
#define     COAST_TIME  1000

static float CG_MachinegunSpinAngle(centity_t* cent)
{
#endif
	float angle = 0.0f;
	int   delta = 0;

	// -----------------------------------------------------------------
	// Safety: never dereference cent if it's NULL
	// -----------------------------------------------------------------
	if (cent == NULL)
	{
		return 0.0f;
	}

	delta = cg.time - cent->pe.barrelTime;

	// -----------------------------------------------------------------
	// Spinning / coasting logic
	// -----------------------------------------------------------------

	if (cent->pe.barrelSpinning == qtrue)
	{
		// Constant spin speed
		angle = cent->pe.barrelAngle + ((float)delta * SPIN_SPEED);
	}
	else
	{
		// Coasting down
		if (delta > COAST_TIME)
		{
			delta = COAST_TIME;
		}

		const float t = (float)(COAST_TIME - delta) / (float)COAST_TIME;
		const float speed = 0.5f * (SPIN_SPEED + (t * SPIN_SPEED));

		angle = cent->pe.barrelAngle + ((float)delta * speed);
	}

	// -----------------------------------------------------------------
	// State change detection: EF_FIRING drives barrelSpinning
	// Use predicted player state for the local client so the viewmodel
	// barrel responds immediately to player input.
	// -----------------------------------------------------------------
	{
		qboolean firingNow = qfalse;

		if (cg.snap != NULL &&
			cent->currentState.number == cg.predictedPlayerState.clientNum)
		{
			// Local player: use predicted state
			firingNow =
				(((cg.predictedPlayerState.eFlags & EF_FIRING) != 0 ||
					(cg.predictedPlayerState.eFlags & EF_ALT_FIRING) != 0)
					? qtrue : qfalse);
		}
		else
		{
			// Remote players: use server state
			firingNow =
				(((cent->currentState.eFlags & EF_FIRING) != 0 ||
					(cent->currentState.eFlags & EF_ALT_FIRING) != 0)
					? qtrue : qfalse);
		}

		// Transition: start or stop spinning
		if (cent->pe.barrelSpinning != (firingNow != 0))
		{
			cent->pe.barrelTime = cg.time;
			cent->pe.barrelAngle = AngleNormalize360(angle);
			cent->pe.barrelSpinning = (firingNow != 0);

			// Play spin-up sound for Z6
			if (firingNow == qtrue &&
				(cent->currentState.weapon == WP_Z6_ROTARY_CANNON ||
					(cg.snap != NULL && cg.snap->ps.weapon == WP_Z6_ROTARY_CANNON)))
			{
				cgi_S_StartSound(
					NULL,
					cent->currentState.number,
					CHAN_WEAPON,
					cgi_S_RegisterSound("sound/weapons/z6/spinny.wav"));
			}
		}
	}

	return angle;
}

/*
==============
CG_CalculateWeaponPosition
==============
*/
static void CG_CalculateWeaponPosition(vec3_t origin, vec3_t angles)
{
	float scale = 0.0f;

	VectorCopy(cg.refdef.vieworg, origin);
#ifdef SP_GAME
	VectorCopy(cg.refdefViewAngles, angles);
#else
	VectorCopy(cg.refdef.viewangles, angles);
#endif

	// on odd legs, invert some angles
	if (cg.bobcycle & 1)
	{
		scale = -cg.xyspeed;
	}
	else
	{
		scale = cg.xyspeed;
	}

	if (cg_weaponBob.value)
	{
		// gun angles from bobbing
		angles[ROLL] += scale * cg.bobfracsin * 0.0075;
		angles[YAW] += scale * cg.bobfracsin * 0.01;
		angles[PITCH] += cg.xyspeed * cg.bobfracsin * 0.0075;
	}

	if (cg_fallingBob.value)
	{
		// drop the weapon when landing
		int delta = cg.time - cg.landTime;

		if (delta < LAND_DEFLECT_TIME)
		{
			origin[2] += cg.landChange * 0.25 * delta / LAND_DEFLECT_TIME;
		}
		else if (delta < LAND_DEFLECT_TIME + LAND_RETURN_TIME)
		{
#ifdef SP_GAME
			origin[2] += cg.landChange * 0.25 *
				(static_cast<double>(LAND_DEFLECT_TIME) + LAND_RETURN_TIME - delta) / LAND_RETURN_TIME;
#else
			origin[2] += cg.landChange * 0.25 *
				(LAND_DEFLECT_TIME + LAND_RETURN_TIME - delta) / LAND_RETURN_TIME;
#endif
		}
	}

#if 0
	// drop the weapon when stair climbing
	delta = cg.time - cg.stepTime;
	if (delta < STEP_TIME / 2) {
		origin[2] -= cg.stepChange * 0.25 * delta / (STEP_TIME / 2);
	}
	else if (delta < STEP_TIME) {
		origin[2] -= cg.stepChange * 0.25 * (STEP_TIME - delta) / (STEP_TIME / 2);
	}
#endif

	if (cg_weaponBob.value)
	{
		// idle drift
#ifdef SP_GAME
		scale = 40;
#else
		scale = cg.xyspeed + 40;
#endif
		const float fracsin = sin(cg.time * 0.001);
		angles[ROLL] += scale * fracsin * 0.01;
		angles[YAW] += scale * fracsin * 0.01;
#ifdef SP_GAME
		angles[PITCH] += scale * 0.5f * fracsin * 0.01;
	}

	if (cg_gunMomentumEnable.integer)
	{
		// sway viewmodel when changing viewangles
		static vec3_t previousAngles = { 0, 0, 0 };
		static int previousTime = 0;

		vec3_t deltaAngles = {};
		AnglesSubtract(angles, previousAngles, deltaAngles);
#else
		angles[PITCH] += scale * fracsin * 0.01;
	}

	if (cg_gunMomentumEnable.integer)
	{
		// sway viewmodel when changing viewangles
		static vec3_t previous_angles = { 0, 0, 0 };
		static int previous_time = 0;

		vec3_t deltaAngles = { 0 };
		AnglesSubtract(angles, previous_angles, deltaAngles);
#endif
		VectorScale(deltaAngles, 1.0f, deltaAngles);

#ifdef SP_GAME
		const double dampTime = static_cast<double>(static_cast<double>(cg.time) - previousTime) * (1.0 / static_cast<double>(
			cg_gunMomentumInterval.integer));
		const double dampRatio = std::pow(std::abs(static_cast<double>(cg_gunMomentumDamp.value)), dampTime);
		VectorMA(previousAngles, dampRatio, deltaAngles, angles);
		VectorCopy(angles, previousAngles);
		previousTime = cg.time;

		// move viewmodel downwards when jumping etc
		static float previousOriginZ = 0.0f;
		const float deltaZ = origin[2] - previousOriginZ;
#else
		const double dampTime = (double)((double)cg.time - previous_time) * (1.0 / (double)cg_gunMomentumInterval.integer);
		const double dampRatio = ((double)cg_gunMomentumDamp.value, dampTime);
		VectorMA(previous_angles, dampRatio, deltaAngles, angles);
		VectorCopy(angles, previous_angles);
		previous_time = cg.time;

		// move viewmodel downwards when jumping etc
		static float previous_origin_z = 0.0f;
		const float deltaZ = origin[2] - previous_origin_z;
#endif
		if (deltaZ > 0.0f)
		{
			origin[2] = origin[2] - deltaZ * cg_gunMomentumFall.value;
		}
#ifdef SP_GAME
		previousOriginZ = origin[2];
#else
		previous_origin_z = origin[2];
#endif
	}
}

/*
Ghoul2 Insert Start
*/
// set up the appropriate ghoul2 info to a refent
static void CG_SetGhoul2InfoRef(refEntity_t* ent, const refEntity_t* s1)
{
	ent->ghoul2 = s1->ghoul2;
	VectorCopy(s1->modelScale, ent->modelScale);
	ent->radius = s1->radius;
	VectorCopy(s1->angles, ent->angles);
}

#ifdef SP_GAME
//--------------------------------------------------------------------------
static void CG_DoMuzzleFlash(centity_t* cent, vec3_t org, vec3_t dir, const weaponData_t* wData)
{
	// Handle muzzle flashes, really this could just be a qboolean instead of a time.......
	if (cent->muzzleFlashTime > 0)
	{
		cent->muzzleFlashTime = 0;
		const char* effect = nullptr;

		// Try and get a default muzzle so we have one to fall back on
		if (wData->mMuzzleEffect[0])
		{
			effect = &wData->mMuzzleEffect[0];
		}

		if (cent->alt_fire)
		{
			// We're alt-firing, so see if we need to override with a custom alt-fire effect
			if (wData->mAltMuzzleEffect[0])
			{
				effect = &wData->mAltMuzzleEffect[0];
			}
		}
		{
			const char* variant_fx = CG_WeaponVariantMuzzleFx(&cent->currentState, cent->alt_fire); // an SJE gun's own (2026-10-31)
			if (variant_fx)
			{
				effect = variant_fx;
			}
		}

		if (effect && effect[0]) // "" = an SJE gun whose own flash is missing: no stock flash (2026-11-26)
		{
			if (cent->gent && cent->gent->NPC || cg.renderingThirdPerson)
			{
				theFxScheduler.PlayEffect(effect, org, dir);
			}
			else
			{
				// We got an effect and we're firing, so let 'er rip.
				theFxScheduler.PlayEffect(effect, cent->currentState.clientNum);
			}
		}
	}
	else
	{
		//
	}

	if (!in_camera && cent->muzzleOverheatTime > 0)
	{
		const char* effect = nullptr;
		if (wData->mOverloadMuzzleEffect[0])
		{
			effect = &wData->mOverloadMuzzleEffect[0];
		}

		if (effect)
		{
			if (cent->gent && cent->gent->NPC || cg.renderingThirdPerson)
			{
				theFxScheduler.PlayEffect(effect, org, dir);
			}
			else
			{
				// We got an effect and we're firing, so let 'er rip.
				theFxScheduler.PlayEffect(effect, cent->currentState.clientNum);
			}
		}
		cent->muzzleOverheatTime = 0;
	}
}

/*
==============
CG_AddViewWeapon

Add the weapon, and flash for the player's view
==============
*/
extern int PM_TorsoAnimForFrame(gentity_t* ent, int torso_frame);
extern float CG_ForceSpeedFOV();
void CG_AddViewWeaponDuals(playerState_t* ps);
qboolean CG_WeaponVariantView(const playerState_t* ps, qhandle_t* gun, qhandle_t* hands, const qhandle_t** barrels,
	int* num_barrels, vec3_t gun_pos);
void CG_AddViewWeaponWithCounter(refEntity_t* gun, const playerState_t* ps);

void CG_AddViewWeapon(playerState_t* ps)
{
	refEntity_t barrel = {};
	refEntity_t hand = {};
	refEntity_t flash = {};
	vec3_t angles = {};
	const weaponInfo_t* weapon = nullptr;
	weaponData_t* w_data = nullptr;
	centity_t* cent = nullptr;
	float fov_offset = 0.0f, lean_offset = 0.0f;
	const qboolean doing_dash_action = cg.predictedPlayerState.communicatingflags & 1 << CF_DASHING ? qtrue : qfalse;

	if (cg.renderingThirdPerson && !cg_trueguns.integer && !cg.zoomMode && (ps->eFlags & EF2_DUAL_WEAPONS || ps->weapon == WP_DROIDEKA))
	{
		vec3_t origin = {};
		cent = &cg_entities[ps->clientNum];
		// special hack for lightning guns...
		VectorCopy(cg.refdef.vieworg, origin);
		VectorMA(origin, -10, cg.refdef.viewaxis[2], origin);
		VectorMA(origin, 16, cg.refdef.viewaxis[0], origin);

		// We should still do muzzle flashes though...
		CG_RegisterWeapon(ps->weapon);
		weapon = &cg_weapons[ps->weapon];
		w_data = &weaponData[ps->weapon];

		// Not doing regular flashes
		if (!(ps->eFlags & EF2_DUAL_WEAPONS) && ps->weapon != WP_DROIDEKA)
		{
			CG_DoMuzzleFlash(cent, origin, cg.refdef.viewaxis[0], w_data);
		}

		// If we don't update this, the muzzle flash point won't even be updated properly
		VectorCopy(origin, cent->gent->client->renderInfo.muzzlePointOld);
		VectorCopy(cg.refdef.viewaxis[0], cent->gent->client->renderInfo.muzzleDirOld);

		cent->gent->client->renderInfo.mPCalcTime = cg.time;
		return;
	}

	// no gun if in third person view
	if (cg.renderingThirdPerson)
	{
		return;
	}

	// Hide gun if disabled or using trueguns (but not for Z6 - we handle it specially)
	/*if ((!cg_drawGun.integer ||
		cg.zoomMode ||
		cg_trueguns.integer ||
		ps->weapon == WP_SABER ||
		ps->weapon == WP_MELEE)
		&& !(ps->weapon == WP_REPEATER && !cg_trueguns.integer && cg_SpinningBarrels.integer))
	{
		if (ps->eFlags & EF_FIRING)
		{
			vec3_t origin;
			VectorCopy(cg.refdef.vieworg, origin);
			VectorMA(origin, -8, cg.refdef.viewaxis[2], origin);
			CG_LightningBolt(&cg_entities[ps->clientNum]);
		}
		return;
	}*/

	if (cg_trueguns.integer && !cg.zoomMode)
	{
		return;
	}

	if (ps->pm_type == PM_INTERMISSION)
	{
		return;
	}

	cent = &cg_entities[ps->clientNum];

	if (ps->eFlags & EF_LOCKED_TO_WEAPON)
	{
		return;
	}

	if (!cent->gent || !cent->gent->client)
	{
		return; // drawn from the player's own entity, used unchecked further down
	}

	if (cent->gent && cent->gent->client && cent->gent->client->ps.forcePowersActive & 1 << FP_LIGHTNING_STRIKE && CG_ContinuousFxReady(cent->currentState.number, CFX_VIEW_LIGHTNING_STRIKE))
	{
		//doing the electrocuting
		vec3_t temp = {};

		VectorCopy(cent->gent->client->renderInfo.handLPoint, temp);
		VectorMA(temp, -5, cg.refdef.viewaxis[0], temp);
		if (cent->gent->client->ps.forcePowerLevel[FP_LIGHTNING_STRIKE] > FORCE_LEVEL_2)
		{
			//arc
			theFxScheduler.PlayEffect(cgs.effects.yellowlightningwide, temp, cg.refdef.viewaxis);
		}
		else
		{
			//line
			theFxScheduler.PlayEffect(cgs.effects.yellowlightning, temp, cg.refdef.viewaxis[0]);
		}
	}

	if (cent->gent && cent->gent->client && cent->gent->client->ps.forcePowersActive & 1 << FP_LIGHTNING && CG_ContinuousFxReady(cent->currentState.number, CFX_VIEW_LIGHTNING))
	{
		//doing the electrocuting
		vec3_t temp = {};

		VectorCopy(cent->gent->client->renderInfo.handLPoint, temp);
		VectorMA(temp, -5, cg.refdef.viewaxis[0], temp);

		if (cent->gent->client->ps.forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_2)
		{
			//arc
			if (cent->gent && cent->gent->client->NPC_class == CLASS_DESANN)
			{
				if (cg_com_outcast.integer == 2) //jko version
				{
					theFxScheduler.PlayEffect(cgs.effects.redlightningwide, temp, cg.refdef.viewaxis);
				}
				else
				{
					theFxScheduler.PlayEffect(cgs.effects.forceLightningWide, temp, cg.refdef.viewaxis);
				}
			}
			else if (cent->gent->client->NPC_class == CLASS_ALORA)
			{
				if (cg_com_outcast.integer == 2) //jko version
				{
					theFxScheduler.PlayEffect(cgs.effects.purplelightningwide, temp, cg.refdef.viewaxis);
				}
				else
				{
					theFxScheduler.PlayEffect(cgs.effects.forceLightningWide, temp, cg.refdef.viewaxis);
				}
			}
			else if (cent->gent->client->NPC_class == CLASS_TAVION)
			{
				if (cg_com_outcast.integer == 2) //jko version
				{
					theFxScheduler.PlayEffect(cgs.effects.purplelightningwide, temp, cg.refdef.viewaxis);
				}
				else
				{
					theFxScheduler.PlayEffect(cgs.effects.forceLightningWide, temp, cg.refdef.viewaxis);
				}
			}
			else if (cent->gent->client->NPC_class == CLASS_KYLE || (cg_com_outcast.integer == 1 || cg_com_outcast.integer == 4) && cent->gent->client->
				NPC_class == CLASS_PLAYER)
			{
				theFxScheduler.PlayEffect(cgs.effects.yellowlightningwide, temp, cg.refdef.viewaxis);
			}
			else if (cent->gent->client->NPC_class == CLASS_SHADOWTROOPER)
			{
				theFxScheduler.PlayEffect(cgs.effects.greenlightningwide, temp, cg.refdef.viewaxis);
			}
			else
			{
				theFxScheduler.PlayEffect(cgs.effects.forceLightningWide, temp, cg.refdef.viewaxis);
			}
		}
		else
		{
			//line
			if (cent->gent->client->NPC_class == CLASS_DESANN)
			{
				if (cg_com_outcast.integer == 2) //jko version
				{
					theFxScheduler.PlayEffect(cgs.effects.redlightning, temp, cg.refdef.viewaxis);
				}
				else
				{
					theFxScheduler.PlayEffect(cgs.effects.forceLightning, temp, cg.refdef.viewaxis);
				}
			}
			else if (cent->gent->client->NPC_class == CLASS_ALORA)
			{
				if (cg_com_outcast.integer == 2) //jko version
				{
					theFxScheduler.PlayEffect(cgs.effects.purplelightning, temp, cg.refdef.viewaxis);
				}
				else
				{
					theFxScheduler.PlayEffect(cgs.effects.forceLightning, temp, cg.refdef.viewaxis);
				}
			}
			else if (cent->gent->client->NPC_class == CLASS_TAVION)
			{
				if (cg_com_outcast.integer == 2) //jko version
				{
					theFxScheduler.PlayEffect(cgs.effects.purplelightning, temp, cg.refdef.viewaxis);
				}
				else
				{
					theFxScheduler.PlayEffect(cgs.effects.forceLightning, temp, cg.refdef.viewaxis);
				}
			}
			else if (cent->gent->client->NPC_class == CLASS_KYLE || (cg_com_outcast.integer == 1 || cg_com_outcast.integer == 4) && cent->gent->client->
				NPC_class == CLASS_PLAYER)
			{
				theFxScheduler.PlayEffect(cgs.effects.yellowlightning, temp, cg.refdef.viewaxis);
			}
			else if (cent->gent->client->NPC_class == CLASS_SHADOWTROOPER)
			{
				theFxScheduler.PlayEffect(cgs.effects.greenlightning, temp, cg.refdef.viewaxis);
			}
			else
			{
				theFxScheduler.PlayEffect(cgs.effects.forceLightning, temp, cg.refdef.viewaxis);
			}
		}
	}

	if (cent->gent && cent->gent->client && cent->gent->client->ps.forcePowersActive & 1 << FP_DRAIN && CG_ContinuousFxReady(cent->currentState.number, CFX_VIEW_DRAIN))
	{
		//doing the draining
		vec3_t temp = {};

		VectorCopy(cent->gent->client->renderInfo.handLPoint, temp);
		VectorMA(temp, -5, cg.refdef.viewaxis[0], temp);
		if (cent->gent->client->ps.forcePowerLevel[FP_DRAIN] > FORCE_LEVEL_2)
		{
			//arc
			theFxScheduler.PlayEffect(cgs.effects.forceDrainWide, temp, cg.refdef.viewaxis);
		}
		else
		{
			//line
			theFxScheduler.PlayEffect(cgs.effects.forceDrain, temp, cg.refdef.viewaxis[0]);
		}
	}

	// allow the gun to be completely removed
	if (!cg_drawGun.integer || cg.zoomMode)
	{
		vec3_t origin = {};

		// special hack for lightning guns...
		VectorCopy(cg.refdef.vieworg, origin);
		VectorMA(origin, -10, cg.refdef.viewaxis[2], origin);
		VectorMA(origin, 16, cg.refdef.viewaxis[0], origin);

		// We should still do muzzle flashes though...
		CG_RegisterWeapon(ps->weapon);
		weapon = &cg_weapons[ps->weapon];
		w_data = &weaponData[ps->weapon];

		if (!(ps->eFlags & EF2_DUAL_WEAPONS) && ps->weapon != WP_DROIDEKA)
		{
			CG_DoMuzzleFlash(cent, origin, cg.refdef.viewaxis[0], w_data);
		}

		// If we don't update this, the muzzle flash point won't even be updated properly
		VectorCopy(origin, cent->gent->client->renderInfo.muzzlePoint);
		VectorCopy(cg.refdef.viewaxis[0], cent->gent->client->renderInfo.muzzleDir);

		cent->gent->client->renderInfo.mPCalcTime = cg.time;
		return;
	}

	// drop gun lower at higher fov
	float actualFOV = 0.0f;

	if (!doing_dash_action && cg.snap->ps.forcePowersActive & 1 << FP_SPEED && player->client->ps.forcePowerDuration[
		FP_SPEED]) //cg.renderingThirdPerson &&
	{
		actualFOV = CG_ForceSpeedFOV();
	}
	else
	{
		if (cg.overrides.active & CG_OVERRIDE_FOV)
		{
			actualFOV = cg.overrides.fov;
		}
		else
		{
			actualFOV = cg_fovViewmodel.integer ? cg_fovViewmodel.value : cg_fov.value;
		}
	}

	if (cg_fovViewmodelAdjust.integer && actualFOV > 90)
	{
		fov_offset = -0.1 * (actualFOV - 80);
	}
	else
	{
		fov_offset = 0;
	}

	if (ps->leanofs != 0)
	{
		//add leaning offset
		lean_offset = ps->leanofs * 0.25f;
		fov_offset += abs(ps->leanofs) * -0.1f;
	}
	else
	{
		lean_offset = 0;
	}

	CG_RegisterWeapon(ps->weapon);
	weapon = &cg_weapons[ps->weapon];
	w_data = &weaponData[ps->weapon];

	// an SJE gun's own first-person model (2026-11-16, from Jedi Knight Galaxies): same md3 layout as the stock guns,
	// so it only swaps the models; it sits where its file says (gunposition) unless cg_gunX/Y/Z are set
	weaponInfo_t variant_view = {};
	int num_barrels = w_data->numBarrels;
	vec3_t gun_offset = { cg_gun_x.value, cg_gun_y.value, cg_gun_z.value };
	{
		qhandle_t v_gun = 0, v_hands = 0;
		const qhandle_t* v_barrels = nullptr;
		int v_num_barrels = 0;
		vec3_t v_pos = {};

		if (CG_WeaponVariantView(ps, &v_gun, &v_hands, &v_barrels, &v_num_barrels, v_pos))
		{
			variant_view = *weapon;
			variant_view.weaponModel = v_gun;
			variant_view.handsModel = v_hands;
			for (int i = 0; i < 4; i++)
			{
				variant_view.barrelModel[i] = i < v_num_barrels ? v_barrels[i] : 0;
			}
			num_barrels = v_num_barrels;
			weapon = &variant_view;
			if (!cg_gun_x.value && !cg_gun_y.value && !cg_gun_z.value)
			{
				VectorCopy(v_pos, gun_offset);
			}
		}
	}

	memset(&hand, 0, sizeof hand);

	if (ps->weapon == WP_STUN_BATON || ps->weapon == WP_CONCUSSION)
	{
		if (ps->weapon == WP_STUN_BATON && cent->currentState.eFlags & EF_ALT_FIRING)
		{
			cgi_S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, vec3_origin, weapon->altChargeSound);
		}
		else
		{
			cgi_S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, vec3_origin, weapon->firingSound);
		}
	}

	// set up gun position
	CG_CalculateWeaponPosition(hand.origin, angles);

	vec3_t extraOffset{};
	extraOffset[0] = extraOffset[1] = extraOffset[2] = 0.0f;

	if (ps->weapon == WP_TUSKEN_RIFLE || ps->weapon == WP_NOGHRI_STICK || ps->weapon == WP_TUSKEN_STAFF)
	{
		extraOffset[0] = 2;
		extraOffset[1] = -3;
		extraOffset[2] = -6;
	}

	VectorMA(hand.origin, gun_offset[0] + extraOffset[0], cg.refdef.viewaxis[0], hand.origin);
	VectorMA(hand.origin, gun_offset[1] + lean_offset + extraOffset[1], cg.refdef.viewaxis[1], hand.origin);
	VectorMA(hand.origin, gun_offset[2] + fov_offset + extraOffset[2], cg.refdef.viewaxis[2], hand.origin);

	AnglesToAxis(angles, hand.axis);

	if (cg_fovViewmodel.integer)
	{
		float fracDistFOV = tanf(cg_fov.value * (M_PI / 180) * 0.5f);
		float fracWeapFOV = 1.0f / fracDistFOV * tanf(actualFOV * (M_PI / 180) * 0.5f);
		VectorScale(hand.axis[0], fracWeapFOV, hand.axis[0]);
	}

	// map torso animations to weapon animations
#ifndef FINAL_BUILD
	if (cg_gun_frame.integer)
	{
		// development tool
		hand.frame = hand.oldframe = cg_gun_frame.integer;
		hand.backlerp = 0;
	}
	else
#endif
	{
		// get clientinfo for animation map
		const clientInfo_t* ci = &cent->gent->client->clientInfo;

		int torso_anim = cent->gent->client->ps.torsoAnim; //pe.torso.animationNumber;
		float currentFrame = 0.0f;
		int startFrame = 0, endFrame = 0, flags = 0;
		float animSpeed = 0.0f;
		if (cent->gent->lowerLumbarBone >= 0 && gi.G2API_GetBoneAnimIndex(
			&cent->gent->ghoul2[cent->gent->playerModel], cent->gent->lowerLumbarBone, cg.time, &currentFrame,
			&startFrame, &endFrame, &flags, &animSpeed, nullptr))
		{
			hand.oldframe = CG_MapTorsoToWeaponFrame(ci, floor(currentFrame), torso_anim, cent->currentState.weapon,
				cent->currentState.eFlags & EF_FIRING);
			hand.frame = CG_MapTorsoToWeaponFrame(ci, ceil(currentFrame), torso_anim, cent->currentState.weapon,
				cent->currentState.eFlags & EF_FIRING);
			hand.backlerp = 1.0f - (currentFrame - floor(currentFrame));
			if (cg_debugAnim.integer == 1 && cent->currentState.clientNum == 0)
			{
				Com_Printf("Torso frame %d to %d makes Weapon frame %d to %d\n", cent->pe.torso.oldFrame,
					cent->pe.torso.frame, hand.oldframe, hand.frame);
			}
		}
		else
		{
			hand.oldframe = 0;
			hand.frame = 0;
			hand.backlerp = 0.0f;
		}
	}

	// add the weapon(s)
	int numSabers = 1;
	if (cent->gent->client->ps.dualSabers)
	{
		numSabers = 2;
	}
	for (int saberNum = 0; saberNum < numSabers; saberNum++)
	{
		refEntity_t gun = {};

		gun.hModel = weapon->weaponModel;
		if (!gun.hModel)
		{
			return;
		}

		AnglesToAxis(angles, gun.axis);

		CG_PositionEntityOnTag(&gun, &hand, weapon->handsModel, "tag_weapon");

		gun.renderfx = RF_DEPTHHACK | RF_FIRST_PERSON;

		if (cent->gent && cent->gent->client && cent->currentState.weapon == WP_SABER)
		{
			for (int bladeNum = 0; bladeNum < cent->gent->client->ps.saber[saberNum].numBlades; bladeNum++)
			{
				vec3_t axis_[3] = {};
				vec3_t org_ = {};
				CG_GetTagWorldPosition(&gun, "tag_flash", org_, axis_);

				//loop this and do for both blades
				if (cent->gent->client->ps.saber[0].blade[0].active && cent->gent->client->ps.saber[0].blade[0].length <
					cent->gent->client->ps.saber[0].blade[0].lengthMax)
				{
					cent->gent->client->ps.saber[0].blade[0].length += cg.frametime * 0.03;
					if (cent->gent->client->ps.saber[0].blade[0].length > cent->gent->client->ps.saber[0].blade[0].
						lengthMax)
					{
						cent->gent->client->ps.saber[0].blade[0].length = cent->gent->client->ps.saber[0].blade[0].
							lengthMax;
					}
				}
				if (saberNum == 0 && bladeNum == 0)
				{
					VectorCopy(axis_[0], cent->gent->client->renderInfo.muzzleDir);
				}
				else
				{
					//need these points stored here when in 1st person saber
					VectorCopy(org_, cent->gent->client->ps.saber[saberNum].blade[bladeNum].muzzlePoint);
				}
				VectorCopy(axis_[0], cent->gent->client->ps.saber[saberNum].blade[bladeNum].muzzleDir);
			}
		}
		//---------
		CG_AddViewWeaponWithCounter(&gun, ps); // an SJE gun's ammo counter (2026-11-16)

		// add the spinning barrel[s]
		for (int i = 0; i < num_barrels; i++)
		{
			memset(&barrel, 0, sizeof barrel);
			barrel.hModel = weapon->barrelModel[i];
			barrel.renderfx = gun.renderfx;

			angles[YAW] = 0;
			angles[PITCH] = 0;

			if (cg_SpinningBarrels.integer && ps->weapon == WP_Z6_ROTARY_CANNON)
			{
				angles[ROLL] = CG_MachinegunSpinAngle(cent);
			}
			else
			{
				angles[ROLL] = 0;
			}
			AnglesToAxis(angles, barrel.axis);
			if (!i)
			{
				CG_PositionRotatedEntityOnTag(&barrel, &hand, weapon->handsModel, "tag_barrel", nullptr);
			}
			else
			{
				CG_PositionRotatedEntityOnTag(&barrel, &hand, weapon->handsModel, va("tag_barrel%d", i + 1), nullptr);
			}
			cgi_R_AddRefEntityToScene(&barrel);
		}

		memset(&flash, 0, sizeof flash);

		// Seems like we should always do this in case we have an animating muzzle flash....that way we can always store the correct muzzle dir, etc.
		CG_PositionEntityOnTag(&flash, &gun, gun.hModel, "tag_flash");

		if (!(ps->eFlags & EF2_DUAL_WEAPONS) && ps->weapon != WP_DROIDEKA)
		{
			CG_DoMuzzleFlash(cent, flash.origin, flash.axis[0], w_data);
		}

		if (cent->gent && cent->gent->client)
		{
			if (saberNum == 0)
			{
				VectorCopy(flash.origin, cent->gent->client->renderInfo.muzzlePoint);
				VectorCopy(flash.axis[0], cent->gent->client->renderInfo.muzzleDir);
			}
			cent->gent->client->renderInfo.mPCalcTime = cg.time;
		}
	}

	// Do special charge bits
	//-----------------------
	if (ps->weaponstate == WEAPON_CHARGING_ALT && ps->weapon == WP_BRYAR_PISTOL
		|| ps->weaponstate == WEAPON_CHARGING_ALT && ps->weapon == WP_BLASTER_PISTOL
		|| ps->weaponstate == WEAPON_CHARGING_ALT && ps->weapon == WP_SBD_PISTOL
		|| ps->weapon == WP_BOWCASTER && ps->weaponstate == WEAPON_CHARGING
		|| ps->weapon == WP_DEMP2 && ps->weaponstate == WEAPON_CHARGING_ALT)
	{
		int shader = 0;
		float val = 0.0f, scale = 1.0f;
		vec3_t white = { 1.0f, 1.0f, 1.0f };

		if (ps->weapon == WP_BRYAR_PISTOL || ps->weapon == WP_BLASTER_PISTOL || ps->weapon == WP_SBD_PISTOL)
		{
			// Hardcoded max charge time of 1 second
			val = (cg.time - ps->weaponChargeTime) * 0.001f;
			shader = cgi_R_RegisterShader("gfx/effects/bryarFrontFlash");
		}
		else if (ps->weapon == WP_BOWCASTER)
		{
			// Hardcoded max charge time of 1 second
			val = (cg.time - ps->weaponChargeTime) * 0.001f;
			shader = cgi_R_RegisterShader("gfx/effects/greenFrontFlash");
		}
		else if (ps->weapon == WP_DEMP2)
		{
			// Hard coded max charge time of 1 second
			val = (cg.time - ps->weaponChargeTime) * 0.001f;
			shader = cgi_R_RegisterShader("gfx/misc/lightningFlash");
			scale = 1.75f;
		}

		if (val < 0.0f)
		{
			val = 0.0f;
		}
		else if (val > 1.0f)
		{
			val = 1.0f;
			CGCam_Shake(0.1f, 100);
		}
		else
		{
			CGCam_Shake(val * val * 0.3f, 100);
		}

		val += Q_flrand(0.0f, 1.0f) * 0.5f;

		FX_AddSprite(flash.origin, nullptr, nullptr, 3.0f * val * scale, 0.7f, 0.7f, white, white, Q_flrand(0.0f, 1.0f) * 360,
			0.0f, 1.0f, shader, FX_USE_ALPHA | FX_DEPTH_HACK);
	}

	// Check if the heavy repeater is finishing up a sustained burst
	//-------------------------------
	if (ps->weapon == WP_REPEATER && ps->weaponstate == WEAPON_FIRING)
	{
		if (cent->gent && cent->gent->client && cent->gent->client->ps.weaponstate != WEAPON_FIRING)
		{
			int ct = 0;

			// the more continuous shots we've got, the more smoke we spawn
			if (cent->gent->client->ps.weaponShotCount > 60)
			{
				ct = 5;
			}
			else if (cent->gent->client->ps.weaponShotCount > 35)
			{
				ct = 3;
			}
			else if (cent->gent->client->ps.weaponShotCount > 15)
			{
				ct = 1;
			}

			for (int i = 0; i < ct; i++)
			{
				theFxScheduler.PlayEffect("repeater/muzzle_smoke", cent->currentState.clientNum);
			}

			cent->gent->client->ps.weaponShotCount = 0;
		}
	}

	if (ps->eFlags & EF2_DUAL_WEAPONS || ps->weapon == WP_DROIDEKA)
	{
		if (cg.time - cent->muzzleFlashTimeR <= MUZZLE_FLASH_TIME - 10)
		{
			if (cent->currentState.eFlags & EF_FIRING)
			{
				theFxScheduler.PlayEffect(weaponData[cent->gent->client->ps.weapon].mMuzzleEffect,
					cent->gent->client->renderInfo.muzzlePoint,
					cent->gent->client->renderInfo.muzzleDir);
			}

			if (cent->currentState.eFlags & EF_ALT_FIRING)
			{
				theFxScheduler.PlayEffect(weaponData[cent->gent->client->ps.weapon].mAltMuzzleEffect,
					cent->gent->client->renderInfo.muzzlePoint,
					cent->gent->client->renderInfo.muzzleDir);
			}

			cent->muzzleFlashTimeR = 0;
		}

		if (!in_camera && cent->muzzleOverheatTime > 0)
		{
			theFxScheduler.PlayEffect(weaponData[cent->gent->client->ps.weapon].mOverloadMuzzleEffect,
				cent->gent->client->renderInfo.muzzlePoint,
				cent->gent->client->renderInfo.muzzleDir);
			cent->muzzleOverheatTime = 0;
		}
		CG_AddViewWeaponDuals(ps);
	}
}

void CG_AddViewWeaponDuals(playerState_t* ps)
{
	refEntity_t barrel = {};
	refEntity_t hand = {};
	refEntity_t flash = {};
	vec3_t angles = {};
	const weaponInfo_t* weapon = nullptr;
	weaponData_t* wData = nullptr;
	centity_t* cent = nullptr;
	float fovOffset = 0.0f, leanOffset = 0.0f;
	const qboolean doing_dash_action = cg.predictedPlayerState.communicatingflags & 1 << CF_DASHING ? qtrue : qfalse;

	// no gun if in third person view
	if (cg.renderingThirdPerson)
	{
		return;
	}

	if (cg_trueguns.integer && !cg.zoomMode)
	{
		return;
	}

	if (ps->pm_type == PM_INTERMISSION)
	{
		return;
	}

	cent = &cg_entities[ps->clientNum];

	if (ps->eFlags & EF_LOCKED_TO_WEAPON)
	{
		return;
	}

	if (!cent->gent || !cent->gent->client)
	{
		return; // drawn from the player's own entity, used unchecked further down
	}

	if (cent->gent && cent->gent->client && cent->gent->client->ps.forcePowersActive & 1 << FP_LIGHTNING && CG_ContinuousFxReady(cent->currentState.number, CFX_VIEW_LIGHTNING))
	{
		//doing the electrocuting
		vec3_t temp = {};

		VectorCopy(cent->gent->client->renderInfo.handLPoint, temp);
		VectorMA(temp, -5, cg.refdef.viewaxis[0], temp);

		if (cent->gent->client->ps.forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_2)
		{
			//arc
			if (cent->gent->client->NPC_class == CLASS_DESANN)
			{
				if (cg_com_outcast.integer == 2) //jko version
				{
					theFxScheduler.PlayEffect(cgs.effects.redlightningwide, temp, cg.refdef.viewaxis);
				}
				else
				{
					theFxScheduler.PlayEffect(cgs.effects.forceLightningWide, temp, cg.refdef.viewaxis);
				}
			}
			else if (cent->gent->client->NPC_class == CLASS_ALORA)
			{
				if (cg_com_outcast.integer == 2) //jko version
				{
					theFxScheduler.PlayEffect(cgs.effects.purplelightningwide, temp, cg.refdef.viewaxis);
				}
				else
				{
					theFxScheduler.PlayEffect(cgs.effects.forceLightningWide, temp, cg.refdef.viewaxis);
				}
			}
			else if (cent->gent->client->NPC_class == CLASS_TAVION)
			{
				if (cg_com_outcast.integer == 2) //jko version
				{
					theFxScheduler.PlayEffect(cgs.effects.purplelightningwide, temp, cg.refdef.viewaxis);
				}
				else
				{
					theFxScheduler.PlayEffect(cgs.effects.forceLightningWide, temp, cg.refdef.viewaxis);
				}
			}
			else if (cent->gent->client->NPC_class == CLASS_KYLE || (cg_com_outcast.integer == 1 || cg_com_outcast.integer == 4) && cent->gent->client->
				NPC_class == CLASS_PLAYER)
			{
				theFxScheduler.PlayEffect(cgs.effects.yellowlightningwide, temp, cg.refdef.viewaxis);
			}
			else if (cent->gent->client->NPC_class == CLASS_SHADOWTROOPER)
			{
				theFxScheduler.PlayEffect(cgs.effects.greenlightningwide, temp, cg.refdef.viewaxis);
			}
			else
			{
				theFxScheduler.PlayEffect(cgs.effects.forceLightningWide, temp, cg.refdef.viewaxis);
			}
		}
		else
		{
			//line
			if (cent->gent->client->NPC_class == CLASS_DESANN)
			{
				if (cg_com_outcast.integer == 2) //jko version
				{
					theFxScheduler.PlayEffect(cgs.effects.redlightning, temp, cg.refdef.viewaxis);
				}
				else
				{
					theFxScheduler.PlayEffect(cgs.effects.forceLightning, temp, cg.refdef.viewaxis);
				}
			}
			else if (cent->gent->client->NPC_class == CLASS_ALORA)
			{
				if (cg_com_outcast.integer == 2) //jko version
				{
					theFxScheduler.PlayEffect(cgs.effects.purplelightning, temp, cg.refdef.viewaxis);
				}
				else
				{
					theFxScheduler.PlayEffect(cgs.effects.forceLightning, temp, cg.refdef.viewaxis);
				}
			}
			else if (cent->gent->client->NPC_class == CLASS_TAVION)
			{
				if (cg_com_outcast.integer == 2) //jko version
				{
					theFxScheduler.PlayEffect(cgs.effects.purplelightning, temp, cg.refdef.viewaxis);
				}
				else
				{
					theFxScheduler.PlayEffect(cgs.effects.forceLightning, temp, cg.refdef.viewaxis);
				}
			}
			else if (cent->gent->client->NPC_class == CLASS_KYLE || (cg_com_outcast.integer == 1 || cg_com_outcast.integer == 4) && cent->gent->client->
				NPC_class == CLASS_PLAYER)
			{
				theFxScheduler.PlayEffect(cgs.effects.yellowlightning, temp, cg.refdef.viewaxis);
			}
			else if (cent->gent->client->NPC_class == CLASS_SHADOWTROOPER)
			{
				theFxScheduler.PlayEffect(cgs.effects.greenlightning, temp, cg.refdef.viewaxis);
			}
			else
			{
				theFxScheduler.PlayEffect(cgs.effects.forceLightning, temp, cg.refdef.viewaxis);
			}
		}
	}

	if (cent->gent && cent->gent->client && cent->gent->client->ps.forcePowersActive & 1 << FP_DRAIN && CG_ContinuousFxReady(cent->currentState.number, CFX_VIEW_DRAIN))
	{
		//doing the draining
		vec3_t temp = {};

		VectorCopy(cent->gent->client->renderInfo.handLPoint, temp);
		VectorMA(temp, -5, cg.refdef.viewaxis[0], temp);
		if (cent->gent->client->ps.forcePowerLevel[FP_DRAIN] > FORCE_LEVEL_2)
		{
			//arc
			theFxScheduler.PlayEffect(cgs.effects.forceDrainWide, temp, cg.refdef.viewaxis);
		}
		else
		{
			//line
			theFxScheduler.PlayEffect(cgs.effects.forceDrain, temp, cg.refdef.viewaxis[0]);
		}
	}

	// allow the gun to be completely removed
	if (!cg_drawGun.integer || cg.zoomMode)
	{
		vec3_t origin = {};

		// special hack for lightning guns...
		VectorCopy(cg.refdef.vieworg, origin);
		VectorMA(origin, -10, cg.refdef.viewaxis[2], origin);
		VectorMA(origin, 16, cg.refdef.viewaxis[0], origin);

		// We should still do muzzle flashes though...
		CG_RegisterWeapon(ps->weapon);
		weapon = &cg_weapons[ps->weapon];
		wData = &weaponData[ps->weapon];

		// If we don't update this, the muzzle flash point won't even be updated properly
		VectorCopy(origin, cent->gent->client->renderInfo.muzzlePointOld);
		VectorCopy(cg.refdef.viewaxis[0], cent->gent->client->renderInfo.muzzleDirOld);

		cent->gent->client->renderInfo.mPCalcTime = cg.time;
		return;
	}

	// drop gun lower at higher fov
	float actualFOV = 0.0f;

	if (!doing_dash_action && cg.snap->ps.forcePowersActive & 1 << FP_SPEED && player->client->ps.forcePowerDuration[
		FP_SPEED]) //cg.renderingThirdPerson &&
	{
		actualFOV = CG_ForceSpeedFOV();
	}
	else
	{
		if (cg.overrides.active & CG_OVERRIDE_FOV)
		{
			actualFOV = cg.overrides.fov;
		}
		else
		{
			actualFOV = cg_fovViewmodel.integer ? cg_fovViewmodel.value : cg_fov.value;
		}
	}

	if (cg_fovViewmodelAdjust.integer && actualFOV > 90)
	{
		fovOffset = -0.1 * (actualFOV - 80);
	}
	else
	{
		fovOffset = 0;
	}

	if (ps->leanofs != 0)
	{
		//add leaning offset
		leanOffset = ps->leanofs * 0.25f;
		fovOffset += abs(ps->leanofs) * -0.1f;
	}
	else
	{
		leanOffset = 0;
	}

	CG_RegisterWeapon(ps->weapon);
	weapon = &cg_weapons[ps->weapon];
	wData = &weaponData[ps->weapon];

	memset(&hand, 0, sizeof hand);

	if (ps->weapon == WP_STUN_BATON || ps->weapon == WP_CONCUSSION)
	{
		if (ps->weapon == WP_STUN_BATON && cent->currentState.eFlags & EF_ALT_FIRING)
		{
			cgi_S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, vec3_origin, weapon->altChargeSound);
		}
		else
		{
			cgi_S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, vec3_origin, weapon->firingSound);
		}
	}

	// set up gun position
	CG_CalculateWeaponPosition(hand.origin, angles);

	vec3_t extraOffset{};
	extraOffset[0] = extraOffset[1] = extraOffset[2] = 0.0f;

	if (ps->weapon == WP_TUSKEN_RIFLE || ps->weapon == WP_NOGHRI_STICK || ps->weapon == WP_TUSKEN_STAFF)
	{
		extraOffset[0] = 2;
		extraOffset[1] = -3;
		extraOffset[2] = -6;
	}

	VectorMA(hand.origin, cg_gun_x.value + extraOffset[0], cg.refdef.viewaxis[0], hand.origin);
	VectorMA(hand.origin, cg_gun_y.value + leanOffset + extraOffset[1] + 9, cg.refdef.viewaxis[1], hand.origin);
	VectorMA(hand.origin, cg_gun_z.value + fovOffset + extraOffset[2], cg.refdef.viewaxis[2], hand.origin);

	AnglesToAxis(angles, hand.axis);

	if (cg_fovViewmodel.integer)
	{
		float fracDistFOV = tanf(cg_fov.value * (M_PI / 180) * 0.5f);
		float fracWeapFOV = 1.0f / fracDistFOV * tanf(actualFOV * (M_PI / 180) * 0.5f);
		VectorScale(hand.axis[0], fracWeapFOV, hand.axis[0]);
	}

	// map torso animations to weapon animations
#ifndef FINAL_BUILD
	if (cg_gun_frame.integer)
	{
		// development tool
		hand.frame = hand.oldframe = cg_gun_frame.integer;
		hand.backlerp = 0;
	}
	else
#endif
	{
		// get clientinfo for animation map
		const clientInfo_t* ci = &cent->gent->client->clientInfo;

		int torsoAnim = cent->gent->client->ps.torsoAnim; //pe.torso.animationNumber;
		float currentFrame = 0.0f;
		int startFrame = 0, endFrame = 0, flags = 0;
		float animSpeed = 0.0f;
		if (cent->gent->lowerLumbarBone >= 0 && gi.G2API_GetBoneAnimIndex(
			&cent->gent->ghoul2[cent->gent->playerModel], cent->gent->lowerLumbarBone, cg.time, &currentFrame,
			&startFrame, &endFrame, &flags, &animSpeed, nullptr))
		{
			hand.oldframe = CG_MapTorsoToWeaponFrame(ci, floor(currentFrame), torsoAnim, cent->currentState.weapon,
				cent->currentState.eFlags & EF_FIRING);
			hand.frame = CG_MapTorsoToWeaponFrame(ci, ceil(currentFrame), torsoAnim, cent->currentState.weapon,
				cent->currentState.eFlags & EF_FIRING);
			hand.backlerp = 1.0f - (currentFrame - floor(currentFrame));
			if (cg_debugAnim.integer == 1 && cent->currentState.clientNum == 0)
			{
				Com_Printf("Torso frame %d to %d makes Weapon frame %d to %d\n", cent->pe.torso.oldFrame,
					cent->pe.torso.frame, hand.oldframe, hand.frame);
			}
		}
		else
		{
			hand.oldframe = 0;
			hand.frame = 0;
			hand.backlerp = 0.0f;
		}
	}

	// add the weapon(s)
	int numSabers = 1;
	if (cent->gent->client->ps.dualSabers)
	{
		numSabers = 2;
	}
	for (int saberNum = 0; saberNum < numSabers; saberNum++)
	{
		refEntity_t gun = {};

		gun.hModel = weapon->weaponModel;
		if (!gun.hModel)
		{
			return;
		}

		AnglesToAxis(angles, gun.axis);
		CG_PositionEntityOnTag(&gun, &hand, weapon->handsModel, "tag_weapon");

		gun.renderfx = RF_DEPTHHACK | RF_FIRST_PERSON;

		if (cent->gent && cent->gent->client && cent->currentState.weapon == WP_SABER)
		{
			for (int bladeNum = 0; bladeNum < cent->gent->client->ps.saber[saberNum].numBlades; bladeNum++)
			{
				vec3_t axis_[3] = {};
				vec3_t org_ = {};
				//FIXME: need to get from tag_flash2 for saberstaff's second blade?
				CG_GetTagWorldPosition(&gun, "tag_flash", org_, axis_);
				//loop this and do for both blades
				if (cent->gent->client->ps.saber[0].blade[0].active && cent->gent->client->ps.saber[0].blade[0].length <
					cent->gent->client->ps.saber[0].blade[0].lengthMax)
				{
					cent->gent->client->ps.saber[0].blade[0].length += cg.frametime * 0.03;
					if (cent->gent->client->ps.saber[0].blade[0].length > cent->gent->client->ps.saber[0].blade[0].
						lengthMax)
					{
						cent->gent->client->ps.saber[0].blade[0].length = cent->gent->client->ps.saber[0].blade[0].
							lengthMax;
					}
				}
				if (saberNum == 0 && bladeNum == 0)
				{
					VectorCopy(axis_[0], cent->gent->client->renderInfo.muzzleDir);
				}
				else
				{
					//need these points stored here when in 1st person saber
					VectorCopy(org_, cent->gent->client->ps.saber[saberNum].blade[bladeNum].muzzlePoint);
				}
				VectorCopy(axis_[0], cent->gent->client->ps.saber[saberNum].blade[bladeNum].muzzleDir);
			}
		}
		//---------
		cgi_R_AddRefEntityToScene(&gun);

		// add the spinning barrel[s]
		for (int i = 0; i < wData->numBarrels; i++)
		{
			memset(&barrel, 0, sizeof barrel);
			barrel.hModel = weapon->barrelModel[i];
			barrel.renderfx = gun.renderfx;

			angles[YAW] = 0;
			angles[PITCH] = 0;

			if (cg_SpinningBarrels.integer && ps->weapon == WP_Z6_ROTARY_CANNON)
			{
				angles[ROLL] = CG_MachinegunSpinAngle(cent);
			}
			else if (cg_SpinningBarrels.integer && ps->weapon == WP_STUN_BATON)
			{
				angles[ROLL] = CG_MachinegunSpinAngle(cent);
			}
			else
			{
				angles[ROLL] = 0;
			}
			AnglesToAxis(angles, barrel.axis);
			if (!i)
			{
				CG_PositionRotatedEntityOnTag(&barrel, &hand, weapon->handsModel, "tag_barrel", nullptr);
			}
			else
			{
				CG_PositionRotatedEntityOnTag(&barrel, &hand, weapon->handsModel, va("tag_barrel%d", i + 1), nullptr);
			}
			cgi_R_AddRefEntityToScene(&barrel);
		}

		memset(&flash, 0, sizeof flash);

		// Seems like we should always do this in case we have an animating muzzle flash....that way we can always store the correct muzzle dir, etc.
		CG_PositionEntityOnTag(&flash, &gun, gun.hModel, "tag_flash");

		if (cent->gent && cent->gent->client)
		{
			if (saberNum == 0)
			{
				VectorCopy(flash.origin, cent->gent->client->renderInfo.muzzlePointOld);
				VectorCopy(flash.axis[0], cent->gent->client->renderInfo.muzzleDirOld);
			}
			cent->gent->client->renderInfo.mPCalcTime = cg.time;
		}
	}

	// Do special charge bits
	//-----------------------
	if (ps->weaponstate == WEAPON_CHARGING_ALT && ps->weapon == WP_BRYAR_PISTOL
		|| ps->weaponstate == WEAPON_CHARGING_ALT && ps->weapon == WP_BLASTER_PISTOL
		|| ps->weaponstate == WEAPON_CHARGING_ALT && ps->weapon == WP_SBD_PISTOL
		|| ps->weapon == WP_BOWCASTER && ps->weaponstate == WEAPON_CHARGING
		|| ps->weapon == WP_DEMP2 && ps->weaponstate == WEAPON_CHARGING_ALT)
	{
		int shader = 0;
		float val = 0.0f, scale = 1.0f;
		vec3_t white = { 1.0f, 1.0f, 1.0f };

		if (ps->weapon == WP_BRYAR_PISTOL || ps->weapon == WP_BLASTER_PISTOL || ps->weapon == WP_SBD_PISTOL)
		{
			// Hardcoded max charge time of 1 second
			val = (cg.time - ps->weaponChargeTime) * 0.001f;
			shader = cgi_R_RegisterShader("gfx/effects/bryarFrontFlash");
		}
		else if (ps->weapon == WP_BOWCASTER)
		{
			// Hardcoded max charge time of 1 second
			val = (cg.time - ps->weaponChargeTime) * 0.001f;
			shader = cgi_R_RegisterShader("gfx/effects/greenFrontFlash");
		}
		else if (ps->weapon == WP_DEMP2)
		{
			// Hardcoded max charge time of 1 second
			val = (cg.time - ps->weaponChargeTime) * 0.001f;
			shader = cgi_R_RegisterShader("gfx/misc/lightningFlash");
			scale = 1.75f;
		}

		if (val < 0.0f)
		{
			val = 0.0f;
		}
		else if (val > 1.0f)
		{
			val = 1.0f;
			CGCam_Shake(0.1f, 100);
		}
		else
		{
			CGCam_Shake(val * val * 0.3f, 100);
		}

		val += Q_flrand(0.0f, 1.0f) * 0.5f;

		FX_AddSprite(flash.origin, nullptr, nullptr, 3.0f * val * scale, 0.7f, 0.7f, white, white, Q_flrand(0.0f, 1.0f) * 360,
			0.0f, 1.0f, shader, FX_USE_ALPHA | FX_DEPTH_HACK);
	}

	// Check if the heavy repeater is finishing up a sustained burst
	//-------------------------------
	if (ps->weapon == WP_REPEATER && ps->weaponstate == WEAPON_FIRING)
	{
		if (cent->gent && cent->gent->client && cent->gent->client->ps.weaponstate != WEAPON_FIRING)
		{
			int ct = 0;

			// the more continuous shots we've got, the more smoke we spawn
			if (cent->gent->client->ps.weaponShotCount > 60)
			{
				ct = 5;
			}
			else if (cent->gent->client->ps.weaponShotCount > 35)
			{
				ct = 3;
			}
			else if (cent->gent->client->ps.weaponShotCount > 15)
			{
				ct = 1;
			}

			for (int i = 0; i < ct; i++)
			{
				theFxScheduler.PlayEffect("repeater/muzzle_smoke", cent->currentState.clientNum);
			}

			cent->gent->client->ps.weaponShotCount = 0;
		}
	}

	if (cg.time - cent->muzzleFlashTimeL <= MUZZLE_FLASH_TIME - 10)
	{
		if (cent->currentState.eFlags & EF_FIRING)
		{
			theFxScheduler.PlayEffect(weaponData[cent->gent->client->ps.weapon].mMuzzleEffect,
				cent->gent->client->renderInfo.muzzlePointOld,
				cent->gent->client->renderInfo.muzzleDirOld);
		}

		if (cent->currentState.eFlags & EF_ALT_FIRING)
		{
			theFxScheduler.PlayEffect(weaponData[cent->gent->client->ps.weapon].mAltMuzzleEffect,
				cent->gent->client->renderInfo.muzzlePointOld,
				cent->gent->client->renderInfo.muzzleDirOld);
		}

		cent->muzzleFlashTimeL = 0;
	}

	if (!in_camera && cent->muzzleOverheatTime > 0)
	{
		theFxScheduler.PlayEffect(weaponData[cent->gent->client->ps.weapon].mOverloadMuzzleEffect,
			cent->gent->client->renderInfo.muzzlePoint,
			cent->gent->client->renderInfo.muzzleDir);
		cent->muzzleOverheatTime = 0;
	}
}

/*
==============================================================================

WEAPON SELECTION

==============================================================================
*/

/*
===================
CG_WeaponCheck
===================
*/
int CG_WeaponCheck(const int weapon_index)
{
	if (weapon_index == WP_SABER || weapon_index == WP_STUN_BATON)
	{
		return qtrue;
	}

	int value = weaponData[weapon_index].energyPerShot < weaponData[weapon_index].altEnergyPerShot
		? weaponData[weapon_index].energyPerShot
		: weaponData[weapon_index].altEnergyPerShot;

	if (!cg.snap)
	{
		return qfalse;
	}

	// check how much energy(ammo) it takes to fire this weapon against how much ammo we have
	if (value > cg.snap->ps.ammo[weaponData[weapon_index].ammoIndex])
	{
		value = qfalse;
	}
	else
	{
		value = qtrue;
	}

	return value;
}

int cgi_UI_GetItemText(char* menuFile, char* itemName, char* text);

const char* weaponDesc[WP_NUM_WEAPONS - 1] =
{
	"SABER_DESC",
	"NEW_BLASTER_PISTOL_DESC",
	"BLASTER_RIFLE_DESC",
	"DISRUPTOR_RIFLE_DESC",
	"BOWCASTER_DESC",
	"HEAVYREPEATER_DESC",
	"DEMP2_DESC",
	"FLECHETTE_DESC",
	"MERR_SONN_DESC",
	"THERMAL_DETONATOR_DESC",
	"TRIP_MINE_DESC",
	"DET_PACK_DESC",
	"CONCUSSION_DESC",
	"MELEE_DESC",
	"ATST_MAIN_DESC",
	"ATST_SIDE_DESC",
	"STUN_BATON_DESC",
	"BLASTER_PISTOL_DESC",
	"SBD_PISTOL_DESC",
	"WRIST_DESC",
	"EMPLACED_GUN_DESC",
	"DROIDEKA_DESC",
	"BOT_LASER_DESC",
	"TURRET_DESC",
	"TIE_FIGHTER_DESC",
	"RAPID_CONCUSSION_DESC",
	"JAWA_DESC",
	"TUSKEN_RIFLE_DESC",
	"TUSKEN_STAFF_DESC",
	"SCEPTER_DESC",
	"NOGHRI_STICK_DESC",
	"Z6_ROTARY_DESC", // spmod.str INGAME_Z6_ROTARY_DESC
};

/*
===================
CG_DrawDataPadWeaponSelect

Allows user to cycle through the various weapons currently owned and view the description
===================
*/
void CG_DrawDataPadWeaponSelect()
{
	int i = 0;
	int sideLeftIconCnt = 0, sideRightIconCnt = 0;
	int iconCnt = 0;
	vec4_t calc_color = {};
	char text[1024] = { 0 };
	constexpr vec4_t textColor = { .875f, .718f, .121f, 1.0f };

	// showing weapon select clears pickup item display, but not the blend blob
	cg.itemPickupTime = 0;

	const int bits = cg.snap->ps.stats[STAT_WEAPONS];

	// count the number of weapons owned
	int count = 0;
	for (i = 1; i < 16; i++)
	{
		if (bits & 1 << i)
		{
			count++;
		}
	}

	if (count == 0) // If no weapons, don't display
	{
		return;
	}

	constexpr int sideMax = 0; // Max number of icons on the side

	// Calculate how many icons will appear to either side of the center one
	const int holdCount = count - 1; // -1 for the center icon
	if (holdCount == 0) // No icons to either side
	{
		sideLeftIconCnt = 0;
		sideRightIconCnt = 0;
	}
	else if (count > 2 * sideMax) // Go to the max on each side
	{
		sideLeftIconCnt = sideMax;
		sideRightIconCnt = sideMax;
	}
	else // Less than max, so do the calc
	{
		sideLeftIconCnt = holdCount / 2;
		sideRightIconCnt = holdCount - sideLeftIconCnt;
	}

	// This seems to be a problem is datapad comes up too early
	if (cg.DataPadWeaponSelect < FIRST_WEAPON)
	{
		cg.DataPadWeaponSelect = WP_MELEE;
	}
	else if (cg.DataPadWeaponSelect > MAX_PLAYER_WEAPONS && cg.DataPadWeaponSelect != WP_Z6_ROTARY_CANNON)
	{
		cg.DataPadWeaponSelect = MAX_PLAYER_WEAPONS;
	}

	i = cg.DataPadWeaponSelect - 1;
	if (i < 1)
	{
		i = 13;
	}

	constexpr int smallIconSize = 22;
	constexpr int bigIconSize = 45;
	constexpr int pad = 8;

	int x = 320;
	int y = 300;

	// Background
	memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
	calc_color[3] = .60f;
	cgi_R_SetColor(calc_color);

	// Left side ICONS
	cgi_R_SetColor(calc_color);
	// Work backwards from current icon
	int holdX = x - (bigIconSize / 2 + pad + smallIconSize);

	for (iconCnt = 1; iconCnt < sideLeftIconCnt + 1; i--)
	{
		if (i < 1)
		{
			i = 13;
		}

		if (!(bits & 1 << i)) // Does he have this weapon?
		{
			continue;
		}

		++iconCnt; // Good icon

		if (weaponData[i].weaponIcon[0])
		{
			CG_RegisterWeapon(i);
			const weaponInfo_t* weaponInfo = &cg_weapons[i];

			if (!CG_WeaponCheck(i))
			{
				CG_DrawPic(holdX, y + 10, smallIconSize, smallIconSize, weaponInfo->weaponIconNoAmmo);
			}
			else
			{
				CG_DrawPic(holdX, y + 10, smallIconSize, smallIconSize, weaponInfo->weaponIcon);
			}

			holdX -= smallIconSize + pad;
		}
	}

	// Current Center Icon
	//height = bigIconSize * cg.iconHUDPercent;
	cgi_R_SetColor(nullptr);

	if (weaponData[cg.DataPadWeaponSelect].weaponIcon[0])
	{
		CG_RegisterWeapon(cg.DataPadWeaponSelect);
		const weaponInfo_t* weaponInfo = &cg_weapons[cg.DataPadWeaponSelect];

		if (!CG_WeaponCheck(cg.DataPadWeaponSelect))
		{
			CG_DrawPic(x - bigIconSize / 2.0f, y - (bigIconSize - smallIconSize) / 2.0f + 10, bigIconSize, bigIconSize,
				weaponInfo->weaponIconNoAmmo);
		}
		else
		{
			CG_DrawPic(x - bigIconSize / 2.0f, y - (bigIconSize - smallIconSize) / 2.0f + 10, bigIconSize, bigIconSize,
				weaponInfo->weaponIcon);
		}
	}

	i = cg.DataPadWeaponSelect + 1;
	if (i > 13)
	{
		i = 1;
	}

	// Right side ICONS
	// Work forwards from current icon
	cgi_R_SetColor(calc_color);
	holdX = x + bigIconSize / 2 + pad;
	//height = smallIconSize * cg.iconHUDPercent;
	for (iconCnt = 1; iconCnt < sideRightIconCnt + 1; i++)
	{
		if (i > 13)
		{
			i = 1;
		}

		if (!(bits & 1 << i)) // Does he have this weapon?
		{
			continue;
		}

		++iconCnt; // Good icon

		if (weaponData[i].weaponIcon[0])
		{
			CG_RegisterWeapon(i);
			const weaponInfo_t* weaponInfo = &cg_weapons[i];
			// No ammo for this weapon?
			if (!CG_WeaponCheck(i))
			{
				CG_DrawPic(holdX, y + 10, smallIconSize, smallIconSize, weaponInfo->weaponIconNoAmmo);
			}
			else
			{
				CG_DrawPic(holdX, y + 10, smallIconSize, smallIconSize, weaponInfo->weaponIcon);
			}

			holdX += smallIconSize + pad;
		}
	}

	// draw the weapon description
	x = 40;
	y = 70;

	if (!cgi_SP_GetStringTextString(va("SP_INGAME_%s", weaponDesc[cg.DataPadWeaponSelect - 1]), text, sizeof text))
	{
		cgi_SP_GetStringTextString(va("SPMOD_INGAME_%s", weaponDesc[cg.DataPadWeaponSelect - 1]), text, sizeof text);
	}

	if (text[0])
	{
		CG_DisplayBoxedText(70, 50, 500, 300, text,
			cgs.media.qhFontSmall,
			0.7f,
			textColor
		);
	}

	cgi_R_SetColor(nullptr);
}

/*
===================
CG_DrawDataPadIconBackground

Draw the proper background graphic for the icons being displayed on the datapad
===================
*/
void CG_DrawDataPadIconBackground(const int backgroundType)
{
	qhandle_t background = 0;

	constexpr int x2 = 0;
	constexpr int y2 = 295;

	if (backgroundType == ICON_INVENTORY) // Display inventory background?
	{
		background = cgs.media.inventoryIconBackground;
	}
	else if (backgroundType == ICON_WEAPONS) // Display weapon background?
	{
		background = cgs.media.weaponIconBackground;
	}
	else // Display force background?
	{
		background = cgs.media.forceIconBackground;
	}

	constexpr int prongLeftX = x2 + 97;
	constexpr int prongRightX = x2 + 544;

	cgi_R_SetColor(colorTable[CT_WHITE]);
	constexpr int height = static_cast<int>(60.0f);
	CG_DrawPic(x2 + 110, y2 + 30, 410, -height, background); // Top half
	CG_DrawPic(x2 + 110, y2 + 30 - 2, 410, height, background); // Bottom half

	// And now for the prongs
	if (backgroundType == ICON_INVENTORY)
	{
		cgs.media.currentDataPadIconBackground = ICON_INVENTORY;
		background = cgs.media.inventoryProngsOn;
	}
	else if (backgroundType == ICON_WEAPONS)
	{
		cgs.media.currentDataPadIconBackground = ICON_WEAPONS;
		background = cgs.media.weaponProngsOn;
	}
	else
	{
		cgs.media.currentDataPadIconBackground = ICON_FORCE;
		background = cgs.media.forceProngsOn;
	}

	// Side Prongs
	cgi_R_SetColor(colorTable[CT_WHITE]);
	constexpr int xAdd = 8;
	CG_DrawPic(prongLeftX + xAdd, y2 - 10, 40, 80, background);
	CG_DrawPic(prongRightX - xAdd, y2 - 10, -40, 80, background);
}

/*
===============
SetWeaponSelectTime
===============
*/
void SetWeaponSelectTime()
{
	if (cg.inventorySelectTime + WEAPON_SELECT_TIME > cg.time ||
		// The Inventory HUD was currently active to just swap it out with Force HUD
		cg.forcepowerSelectTime + WEAPON_SELECT_TIME > cg.time)
		// The Force HUD was currently active to just swap it out with Force HUD
	{
		cg.inventorySelectTime = 0;
		cg.forcepowerSelectTime = 0;
		cg.weaponSelectTime = cg.time + 130.0f;
	}
	else
	{
		cg.weaponSelectTime = cg.time;
	}
}

// the look (weapon variant) the player has on this weapon: the gun in hand, else the one he owns and uses on it (the
// shop, g_pazaak.cpp); 0 = the stock gun. The weapon bar shows its icon and name (2026-10-31)
extern int G_Shop_HolsterLook(const gentity_t* ent, int weapon);

static int CG_PlayerWeaponLook(const int weapon)
{
	const gentity_t* player = &g_entities[0];
	if (!player->client)
	{
		return 0;
	}
	if (BG_GetWeaponVariant(player->client->ps.weaponVariant, weapon))
	{
		return player->client->ps.weaponVariant;
	}
	return G_Shop_HolsterLook(player, weapon);
}

/*
===================
CG_DrawWeaponSelect
===================
*/
extern Vehicle_t* G_IsRidingVehicle(const gentity_t* pEnt);
extern bool G_IsRidingTurboVehicle(const gentity_t* ent);

// The weapon cycle order (next / prev weapon and the select bar): the concussion rifle between the flechette and the
// rocket launcher, melee after the det pack, the Z-6 (index 32, beyond MAX_PLAYER_WEAPONS) after the repeater.
static int CG_NextWeaponInCycle(int weapon)
{
	switch (weapon)
	{
	case WP_FLECHETTE:
		weapon = WP_CONCUSSION;
		break;
	case WP_CONCUSSION:
		weapon = WP_ROCKET_LAUNCHER;
		break;
	case WP_DET_PACK:
		weapon = WP_MELEE;
		break;
	case WP_REPEATER:
		weapon = WP_Z6_ROTARY_CANNON;
		break;
	case WP_Z6_ROTARY_CANNON:
		weapon = WP_DEMP2;
		break;
	default:
		weapon++;
		break;
	}
	if (weapon < FIRST_WEAPON || weapon > MAX_PLAYER_WEAPONS && weapon != WP_Z6_ROTARY_CANNON)
	{
		weapon = FIRST_WEAPON;
	}
	return weapon;
}

static int CG_PrevWeaponInCycle(int weapon)
{
	switch (weapon)
	{
	case WP_ROCKET_LAUNCHER:
		weapon = WP_CONCUSSION;
		break;
	case WP_CONCUSSION:
		weapon = WP_FLECHETTE;
		break;
	case WP_MELEE:
		weapon = WP_DET_PACK;
		break;
	case WP_DEMP2:
		weapon = WP_Z6_ROTARY_CANNON;
		break;
	case WP_Z6_ROTARY_CANNON:
		weapon = WP_REPEATER;
		break;
	default:
		weapon--;
		break;
	}
	if (weapon < FIRST_WEAPON || weapon > MAX_PLAYER_WEAPONS && weapon != WP_Z6_ROTARY_CANNON)
	{
		weapon = MAX_PLAYER_WEAPONS;
	}
	return weapon;
}

void CG_DrawWeaponSelect()
{
	int i = 0;
	int smallIconSize = 0, bigIconSize = 0;
	int x2 = 0, y2 = 0, w2 = 0, h2 = 0;
	int sideLeftIconCnt = 0, sideRightIconCnt = 0;
	int sideMax = 0, iconCnt = 0;
	vec4_t calc_color = {};
	constexpr vec4_t textColor = { .875f, .718f, .121f, 1.0f };
	constexpr int yOffset = 0;

	if (cg.weaponSelectTime + WEAPON_SELECT_TIME < cg.time) // Time is up for the HUD to display
	{
		return;
	}

	// don't display if dead
	if (cg.predictedPlayerState.stats[STAT_HEALTH] <= 0)
	{
		return;
	}

	cg.iconSelectTime = cg.weaponSelectTime;

	// showing weapon select clears pickup item display, but not the blend blob
	//cg.itemPickupTime = 0;

	// count the number of weapons owned
	int count = 0;
	const bool is_on_veh = G_IsRidingVehicle(cg_entities[0].gent) != nullptr;

	if (!is_on_veh && BG_HasWeapon(&cg.snap->ps, WP_Z6_ROTARY_CANNON) && playerUsableWeapons[WP_Z6_ROTARY_CANNON])
	{
		count++;
	}

	for (i = 1; i < MAX_PLAYER_WEAPONS; i++)
	{
		if (BG_HasWeapon(&cg.snap->ps, i) && playerUsableWeapons[i] &&
			(!is_on_veh //PM_WeaponOkOnVehicle
				|| i == WP_NONE
				|| i == WP_SABER
				//
				|| i == WP_BLASTER_PISTOL
				|| i == WP_BLASTER
				|| i == WP_BRYAR_PISTOL
				|| i == WP_BOWCASTER
				|| i == WP_REPEATER
				|| i == WP_DEMP2
				|| i == WP_FLECHETTE))
		{
			count++;
		}
	}

	if (count == 0) // If no weapons, don't display
	{
		return;
	}

	if (is_on_veh) //PM_WeaponOkOnVehicle
	{
		sideMax = 1; // Max number of icons on the side
	}
	else
	{
		sideMax = 3; // Max number of icons on the side
	}

	// Calculate how many icons will appear to either side of the center one
	const int holdCount = count - 1; // -1 for the center icon
	if (holdCount == 0) // No icons to either side
	{
		sideLeftIconCnt = 0;
		sideRightIconCnt = 0;
	}
	else if (count > 2 * sideMax) // Go to the max on each side
	{
		sideLeftIconCnt = sideMax;
		sideRightIconCnt = sideMax;
	}
	else // Less than max, so do the calc
	{
		sideLeftIconCnt = holdCount / 2;
		sideRightIconCnt = holdCount - sideLeftIconCnt;
	}

	i = CG_PrevWeaponInCycle(cg.weaponSelect);

	if (is_on_veh) //PM_WeaponOkOnVehicle
	{
		smallIconSize = 11;
		bigIconSize = 22.5;
	}
	else
	{
		smallIconSize = 22;
		bigIconSize = 45;
	}

	constexpr int pad = 12;

	if (!cgi_UI_GetMenuInfo("weaponselecthud", &x2, &y2, &w2, &h2))
	{
		return;
	}
	constexpr int x = 320;
	constexpr int y = 410;

	// Background
	memcpy(calc_color, colorTable[CT_WHITE], sizeof(vec4_t));
	calc_color[3] = .60f;
	cgi_R_SetColor(calc_color);

	// Left side ICONS
	cgi_R_SetColor(calc_color);
	// Work backwards from current icon
	int holdX = x - (bigIconSize / 2 + pad + smallIconSize);
	//height = smallIconSize * cg.iconHUDPercent;
	for (iconCnt = 1; iconCnt < sideLeftIconCnt + 1; i = CG_PrevWeaponInCycle(i))
	{
		if (!BG_HasWeapon(&cg.snap->ps, i)) // Does he have this weapon?
		{
			continue;
		}
		if (is_on_veh)
		{
			if (i != WP_NONE &&
				i != WP_SABER &&
				//
				i != WP_BLASTER_PISTOL &&
				i != WP_BLASTER &&
				i != WP_BRYAR_PISTOL &&
				i != WP_BOWCASTER &&
				i != WP_REPEATER &&
				i != WP_DEMP2 &&
				i != WP_FLECHETTE)
			{
				continue; // Don't draw anything else if on a vehicle
			}
		}

		++iconCnt; // Good icon

		if (weaponData[i].weaponIcon[0])
		{
			CG_RegisterWeapon(i);
			const weaponInfo_t* weaponInfo = &cg_weapons[i];

			if (is_on_veh) //PM_WeaponOkOnVehicle
			{
				if (!CG_WeaponCheck(i))
				{
					CG_DrawPic(holdX, y + yOffset, smallIconSize, smallIconSize, weaponInfo->weaponIconNoAmmo);
				}
				else
				{
					CG_DrawPic(holdX, y + yOffset, smallIconSize, smallIconSize, CG_WeaponVariantIcon(i, weaponInfo->weaponIcon));
				}
			}
			else
			{
				if (!CG_WeaponCheck(i))
				{
					CG_DrawPic(holdX, y + 10 + yOffset, smallIconSize, smallIconSize, weaponInfo->weaponIconNoAmmo);
				}
				else
				{
					CG_DrawPic(holdX, y + 10 + yOffset, smallIconSize, smallIconSize, CG_WeaponVariantIcon(i, weaponInfo->weaponIcon));
				}
			}

			holdX -= smallIconSize + pad;
		}
	}

	// Current Center Icon
	//height = bigIconSize * cg.iconHUDPercent;
	cgi_R_SetColor(nullptr);
	if (weaponData[cg.weaponSelect].weaponIcon[0])
	{
		CG_RegisterWeapon(cg.weaponSelect);
		const weaponInfo_t* weaponInfo = &cg_weapons[cg.weaponSelect];

		if (is_on_veh) //PM_WeaponOkOnVehicle
		{
			if (!CG_WeaponCheck(cg.weaponSelect))
			{
				CG_DrawPic(x - bigIconSize / static_cast<float>(2), y - (static_cast<float>(bigIconSize) - smallIconSize) / 2 + yOffset, bigIconSize,
					bigIconSize, weaponInfo->weaponIconNoAmmo);
			}
			else
			{
				CG_DrawPic(x - bigIconSize / static_cast<float>(2), y - (static_cast<float>(bigIconSize) - smallIconSize) / 2 + yOffset, bigIconSize,
					bigIconSize, CG_WeaponVariantIcon(cg.weaponSelect, weaponInfo->weaponIcon));
			}
		}
		else
		{
			if (!CG_WeaponCheck(cg.weaponSelect))
			{
				CG_DrawPic(x - bigIconSize / static_cast<float>(2), y - (static_cast<float>(bigIconSize) - smallIconSize) / 2 + 10 + yOffset, bigIconSize,
					bigIconSize, weaponInfo->weaponIconNoAmmo);
			}
			else
			{
				CG_DrawPic(x - bigIconSize / static_cast<float>(2), y - (static_cast<float>(bigIconSize) - smallIconSize) / 2 + 10 + yOffset, bigIconSize,
					bigIconSize, CG_WeaponVariantIcon(cg.weaponSelect, weaponInfo->weaponIcon));
			}
		}
	}

	i = CG_NextWeaponInCycle(cg.weaponSelect);

	// Right side ICONS
	// Work forwards from current icon
	cgi_R_SetColor(calc_color);
	holdX = x + bigIconSize / 2 + pad;
	//height = smallIconSize * cg.iconHUDPercent;
	for (iconCnt = 1; iconCnt < sideRightIconCnt + 1; i = CG_NextWeaponInCycle(i))
	{
		if (!BG_HasWeapon(&cg.snap->ps, i)) // Does he have this weapon?
		{
			continue;
		}
		if (is_on_veh)
		{
			if (i != WP_NONE &&
				i != WP_SABER &&
				//
				i != WP_BLASTER_PISTOL &&
				i != WP_BLASTER &&
				i != WP_BRYAR_PISTOL &&
				i != WP_BOWCASTER &&
				i != WP_REPEATER &&
				i != WP_DEMP2 &&
				i != WP_FLECHETTE)
			{
				continue; // Don't draw anything else if on a vehicle
			}
		}

		++iconCnt; // Good icon

		if (weaponData[i].weaponIcon[0])
		{
			CG_RegisterWeapon(i);
			const weaponInfo_t* weaponInfo = &cg_weapons[i];
			// No ammo for this weapon?

			if (is_on_veh) //PM_WeaponOkOnVehicle
			{
				if (!CG_WeaponCheck(i))
				{
					CG_DrawPic(holdX, y + yOffset, smallIconSize, smallIconSize, weaponInfo->weaponIconNoAmmo);
				}
				else
				{
					CG_DrawPic(holdX, y + yOffset, smallIconSize, smallIconSize, CG_WeaponVariantIcon(i, weaponInfo->weaponIcon));
				}
			}
			else
			{
				if (!CG_WeaponCheck(i))
				{
					CG_DrawPic(holdX, y + 10 + yOffset, smallIconSize, smallIconSize, weaponInfo->weaponIconNoAmmo);
				}
				else
				{
					CG_DrawPic(holdX, y + 10 + yOffset, smallIconSize, smallIconSize, CG_WeaponVariantIcon(i, weaponInfo->weaponIcon));
				}
			}

			holdX += smallIconSize + pad;
		}
	}

	const gitem_t* item = cg_weapons[cg.weaponSelect].item;

	// draw the selected name
	if (item && item->classname && item->classname[0])
	{
		if (is_on_veh) //PM_WeaponOkOnVehicle
		{
			//
		}
		else
		{
			char text[1024] = {};
			const weaponVariant_t* wv = BG_GetWeaponVariant(CG_PlayerWeaponLook(cg.weaponSelect), cg.weaponSelect);

			if (wv && wv->displayName[0])
			{
				// an SJE gun: its own name (2026-10-31)
				Q_strncpyz(text, wv->displayName, sizeof text);
				const int w = cgi_R_Font_StrLenPixels(text, cgs.media.qhFontSmall, 1.0f);
				const int ox = (SCREEN_WIDTH - w) / 2;
				cgi_R_Font_DrawString(ox, SCREEN_HEIGHT - 24 + yOffset, text, textColor, cgs.media.qhFontSmall, -1,
					1.0f);
			}
			else if (cgi_SP_GetStringTextString(va("SP_INGAME_%s", item->classname), text, sizeof text))
			{
				const int w = cgi_R_Font_StrLenPixels(text, cgs.media.qhFontSmall, 1.0f);
				const int ox = (SCREEN_WIDTH - w) / 2;
				cgi_R_Font_DrawString(ox, SCREEN_HEIGHT - 24 + yOffset, text, textColor, cgs.media.qhFontSmall, -1,
					1.0f);
			}
		}
	}

	cgi_R_SetColor(nullptr);
}

/*
===============
CG_WeaponSelectable
===============
*/
static qboolean CG_WeaponSelectable(int i, const int original, const qboolean dpMode)
{
	if (i < 0 || i >= WP_NUM_WEAPONS || i > MAX_PLAYER_WEAPONS && i != WP_Z6_ROTARY_CANNON || !playerUsableWeapons[i])
	{
#ifndef FINAL_BUILD
		Com_Printf("CG_WeaponSelectable() passed illegal index of %d!\n", i);
#endif
		return qfalse;
	}

	if (cg.weaponSelectTime + 200 > cg.time)
	{
		//TEMP standard weapon cycle debounce for E3 because G2 can't keep up with fast weapon changes
		return qfalse;
	}

	//FIXME: this doesn't work below, can still cycle too fast!
	if (original == WP_SABER && cg.weaponSelectTime + 500 > cg.time)
	{
		//when switch to lightsaber, have to stay there for at least half a second!
		return qfalse;
	}

	if (G_IsRidingVehicle(cg_entities[0].gent))
	{
		//PM_WeaponOkOnVehicle
		if (G_IsRidingTurboVehicle(cg_entities[0].gent) ||
			i != WP_NONE &&
			i != WP_SABER &&
			//
			i != WP_BLASTER_PISTOL &&
			i != WP_BLASTER &&
			i != WP_BRYAR_PISTOL &&
			i != WP_BOWCASTER &&
			i != WP_REPEATER &&
			i != WP_DEMP2 &&
			i != WP_FLECHETTE)
		{
			return qfalse;
		}
	}

	if (weaponData[i].ammoIndex != AMMO_NONE && !dpMode)
	{
		//weapon uses ammo, see if we have any
		const int usage_for_weap = weaponData[i].energyPerShot < weaponData[i].altEnergyPerShot
			? weaponData[i].energyPerShot
			: weaponData[i].altEnergyPerShot;

		if (cg.snap->ps.ammo[weaponData[i].ammoIndex] - usage_for_weap < 0)
		{
			if (i != WP_DET_PACK)
				// detpack can be switched to...should possibly check if there are any stuck to a wall somewhere?
			{
				// This weapon doesn't have enough ammo to shoot either the main or the alt-fire
				return qfalse;
			}
		}
	}

	if (!BG_HasWeapon(&cg.snap->ps, i))
	{
		// Don't have this weapon to start with.
		return qfalse;
	}

	return qtrue;
}

static void CG_ToggleATSTWeapon()
{
	if (cg.weaponSelect == WP_ATST_MAIN)
	{
		cg.weaponSelect = WP_ATST_SIDE;
	}
	else
	{
		cg.weaponSelect = WP_ATST_MAIN;
	}
	SetWeaponSelectTime();
}

extern qboolean Q3_TaskIDPending(const gentity_t* ent, taskID_t taskType);

void CG_PlayerLockedWeaponSpeech(const int jumping)
{
	if (!in_camera)
	{
		static int speechDebounceTime = 0;
		//not in a cinematic
		if (speechDebounceTime < cg.time)
		{
			//spoke more than 3 seconds ago
			if (!Q3_TaskIDPending(&g_entities[0], TID_CHAN_VOICE))
			{
				//not waiting on a scripted sound to finish
				if (!jumping)
				{ // not jumping
					if (Q_flrand(0.0f, 1.0f) > 0.5)
					{
						if (!Q_stricmp(player->model, "kyle") ||
							!Q_stricmp(player->model, "Kyle2") ||
							!Q_stricmp(player->model, "Kyle_JKA") ||
							!Q_stricmp(player->model, "kyleJK2") ||
							!Q_stricmp(player->model, "Kyledf") ||
							!Q_stricmp(player->model, "Kyle_MOD") ||
							!Q_stricmp(player->model, "df2_kyle") && cg_com_outcast.integer == 1)
						{ // Kyle
							G_SoundOnEnt(player, CHAN_VOICE, va("sound/chars/kyle/09kyk015.wav"));
						}
					}
					else
					{
						if (!Q_stricmp(player->model, "kyle") ||
							!Q_stricmp(player->model, "Kyle2") ||
							!Q_stricmp(player->model, "Kyle_JKA") ||
							!Q_stricmp(player->model, "kyleJK2") ||
							!Q_stricmp(player->model, "Kyledf") ||
							!Q_stricmp(player->model, "Kyle_MOD") ||
							!Q_stricmp(player->model, "df2_kyle") &&
							cg_com_outcast.integer == 1)
						{
							G_SoundOnEnt(player, CHAN_VOICE, va("sound/chars/kyle/09kyk016.wav"));
						}
					}
				}
				else
				{ // jumping
					if (!Q_stricmp(player->model, "kyle") ||
						!Q_stricmp(player->model, "Kyle2") ||
						!Q_stricmp(player->model, "Kyle_JKA") ||
						!Q_stricmp(player->model, "kyleJK2") ||
						!Q_stricmp(player->model, "Kyledf") ||
						!Q_stricmp(player->model, "Kyle_MOD") ||
						!Q_stricmp(player->model, "df2_kyle") &&
						cg_com_outcast.integer == 1)
					{
						G_SoundOnEnt(player, CHAN_VOICE, va("sound/chars/kyle/16kyk007.wav"));
					}
				}
				speechDebounceTime = cg.time + 3000;
			}
		}
	}
}

/*
===============
CG_NextWeapon_f
===============
*/
void CG_NextWeapon_f()
{
	if (CG_MDWheel_SwitchRing())
	{
		return; // the mouse wheel switches the weapon / force wheel's rings
	}

	if (!cg.snap)
	{
		return;
	}

	if (g_entities[0].flags & FL_LOCK_PLAYER_WEAPONS)
	{
		CG_PlayerLockedWeaponSpeech(qfalse);
		return;
	}

	if (g_entities[0].client && g_entities[0].client->NPC_class == CLASS_SBD)
	{
		return;
	}

	if (cg_entities[0].gent->s.weapon == WP_DROIDEKA)
	{
		return;
	}

	if (g_entities[0].client && g_entities[0].client->NPC_class == CLASS_DROIDEKA)
	{
		return;
	}

	if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK)
	{
		return;
	}

	if (g_entities[0].client && g_entities[0].client->NPC_class == CLASS_ATST)
	{
		CG_ToggleATSTWeapon();
		return;
	}

	if (g_entities[0].client && g_entities[0].client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_TWELVE)
	{
		NPC_SetAnim(cg_entities[0].gent, SETANIM_TORSO, BOTH_RELOADFAIL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		G_SoundOnEnt(cg_entities[0].gent, CHAN_WEAPON, "sound/weapons/reloadfail.mp3");
		G_SoundOnEnt(cg_entities[0].gent, CHAN_VOICE_ATTEN, "*pain25.wav");
		G_Damage(cg_entities[0].gent, nullptr, nullptr, nullptr, cg_entities[0].gent->currentOrigin, 2, DAMAGE_NO_ARMOR, MOD_LAVA);
		cg_entities[0].gent->reloadTime = level.time + fire_deley_time();
		return;
	}

	if (cg.snap->ps.eFlags & EF_FORCE_DRAINED)
	{
		// can't do any sort of weapon switching when being drained
		return;
	}

	if (cg.snap->ps.eFlags & EF_FORCE_GRIPPED)
	{
		// can't do any sort of weapon switching when being gripped
		return;
	}

	if (cg.snap->ps.eFlags & EF_FORCE_GRASPED)
	{
		// can't do any sort of weapon switching when being gripped
		return;
	}

	if (cg.snap->ps.eFlags & EF_LOCKED_TO_WEAPON)
	{
		// can't do any sort of weapon switching when in the emplaced gun
		return;
	}

	if (cg.snap->ps.pm_flags & PMF_STUCK_TO_WALL)
	{
		return;
	}

	if (cg.snap->ps.viewEntity)
	{
		// yeah, probably need a better check here
		if (g_entities[cg.snap->ps.viewEntity].client && (g_entities[cg.snap->ps.viewEntity].client->NPC_class ==
			CLASS_R5D2
			|| g_entities[cg.snap->ps.viewEntity].client->NPC_class == CLASS_R2D2
			|| g_entities[cg.snap->ps.viewEntity].client->NPC_class == CLASS_MOUSE))
		{
			return;
		}
	}

	const int original = cg.weaponSelect;

	constexpr int first_vehicle_weapon = FIRST_VEHICLEWEAPON;

	if (G_IsRidingVehicle(&g_entities[cg.snap->ps.viewEntity])) //PM_WeaponOkOnVehicle
	{
		if (cg.weaponSelect < first_vehicle_weapon || cg.weaponSelect >= WP_NUM_WEAPONS)
		{
			cg.weaponSelect = first_vehicle_weapon;
		}
	}

	for (int i = 0; i <= MAX_PLAYER_WEAPONS + 1; i++) // + 1: the Z-6
	{
		// the cycle order: concussion before the rocket launcher, melee after the det pack, the Z-6 after the repeater
		cg.weaponSelect = CG_NextWeaponInCycle(cg.weaponSelect);

		if (CG_WeaponSelectable(cg.weaponSelect, original, qfalse))
		{
			G_StartNextItemEffect(cg_entities[0].gent, MEF_NO_SPIN, 700, 0.3f, 0);
			SetWeaponSelectTime();
			return;
		}
	}

	cg.weaponSelect = original;
}

/*
===============
CG_DPNextWeapon_f
===============
*/
void CG_DPNextWeapon_f()
{
	if (!cg.snap)
	{
		return;
	}

	const int original = cg.DataPadWeaponSelect;

	for (int i = 0; i <= MAX_PLAYER_WEAPONS + 1; i++) // + 1: the Z-6
	{
		cg.DataPadWeaponSelect = CG_NextWeaponInCycle(cg.DataPadWeaponSelect);

		if (CG_WeaponSelectable(cg.DataPadWeaponSelect, original, qtrue))
		{
			return;
		}
	}

	cg.DataPadWeaponSelect = original;
}

/*
===============
CG_DPPrevWeapon_f
===============
*/
void CG_DPPrevWeapon_f()
{
	if (!cg.snap)
	{
		return;
	}

	const int original = cg.DataPadWeaponSelect;

	for (int i = 0; i <= MAX_PLAYER_WEAPONS + 1; i++) // + 1: the Z-6
	{
		cg.DataPadWeaponSelect = CG_PrevWeaponInCycle(cg.DataPadWeaponSelect);

		if (CG_WeaponSelectable(cg.DataPadWeaponSelect, original, qtrue))
		{
			return;
		}
	}

	cg.DataPadWeaponSelect = original;
}

/*
===============
CG_PrevWeapon_f
===============
*/
void CG_PrevWeapon_f()
{
	if (CG_MDWheel_SwitchRing())
	{
		return; // the mouse wheel switches the weapon / force wheel's rings
	}

	if (!cg.snap)
	{
		return;
	}

	if (g_entities[0].flags & FL_LOCK_PLAYER_WEAPONS)
	{
		CG_PlayerLockedWeaponSpeech(qfalse);
		return;
	}

	if (g_entities[0].client && g_entities[0].client->NPC_class == CLASS_SBD)
	{
		return;
	}

	if (cg_entities[0].gent->s.weapon == WP_DROIDEKA)
	{
		return;
	}

	if (g_entities[0].client && g_entities[0].client->NPC_class == CLASS_DROIDEKA)
	{
		return;
	}

	if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK)
	{
		return;
	}

	if (g_entities[0].client && g_entities[0].client->NPC_class == CLASS_ATST)
	{
		CG_ToggleATSTWeapon();
		return;
	}

	if (g_entities[0].client && g_entities[0].client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_TWELVE)
	{
		NPC_SetAnim(cg_entities[0].gent, SETANIM_TORSO, BOTH_RELOADFAIL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		G_SoundOnEnt(cg_entities[0].gent, CHAN_WEAPON, "sound/weapons/reloadfail.mp3");
		G_SoundOnEnt(cg_entities[0].gent, CHAN_VOICE_ATTEN, "*pain25.wav");
		G_Damage(cg_entities[0].gent, nullptr, nullptr, nullptr, cg_entities[0].gent->currentOrigin, 2, DAMAGE_NO_ARMOR, MOD_LAVA);
		cg_entities[0].gent->reloadTime = level.time + fire_deley_time();
		return;
	}

	if (cg.snap->ps.eFlags & EF_FORCE_DRAINED)
	{
		// can't do any sort of weapon switching when being drained
		return;
	}

	if (cg.snap->ps.eFlags & EF_FORCE_GRIPPED)
	{
		// can't do any sort of weapon switching when being gripped
		return;
	}

	if (cg.snap->ps.eFlags & EF_FORCE_GRASPED)
	{
		// can't do any sort of weapon switching when being gripped
		return;
	}

	if (cg.snap->ps.eFlags & EF_LOCKED_TO_WEAPON)
	{
		// can't do any sort of weapon switching when in the emplaced gun
		return;
	}

	if (cg.snap->ps.pm_flags & PMF_STUCK_TO_WALL)
	{
		return;
	}

	if (cg.snap->ps.viewEntity)
	{
		// yeah, probably need a better check here
		if (g_entities[cg.snap->ps.viewEntity].client && (g_entities[cg.snap->ps.viewEntity].client->NPC_class ==
			CLASS_R5D2
			|| g_entities[cg.snap->ps.viewEntity].client->NPC_class == CLASS_R2D2
			|| g_entities[cg.snap->ps.viewEntity].client->NPC_class == CLASS_MOUSE))
		{
			return;
		}
	}

	const int original = cg.weaponSelect;

	constexpr int first_vehicle_weapon = FIRST_VEHICLEWEAPON;

	if (G_IsRidingVehicle(&g_entities[cg.snap->ps.viewEntity])) //PM_WeaponOkOnVehicle
	{
		if (cg.weaponSelect < first_vehicle_weapon || cg.weaponSelect >= WP_NUM_WEAPONS)
		{
			cg.weaponSelect = first_vehicle_weapon;
		}
	}

	for (int i = 0; i <= MAX_PLAYER_WEAPONS + 1; i++) // + 1: the Z-6
	{
		// the cycle order: concussion before the rocket launcher, melee after the det pack, the Z-6 after the repeater
		cg.weaponSelect = CG_PrevWeaponInCycle(cg.weaponSelect);

		if (CG_WeaponSelectable(cg.weaponSelect, original, qfalse))
		{
			G_StartNextItemEffect(cg_entities[0].gent, MEF_NO_SPIN, 700, 0.3f, 0);
			SetWeaponSelectTime();
			return;
		}
	}

	cg.weaponSelect = original;
}

/*
void CG_ChangeWeapon( int num )

  Meant to be called from the normal game, so checks the game-side weapon inventory data
*/
void CG_ChangeWeapon(const int num)
{
	const gentity_t* player = &g_entities[0];

	if (num < WP_NONE || num >= WP_NUM_WEAPONS)
	{
		return;
	}

	if (g_entities[0].client && g_entities[0].client->NPC_class == CLASS_SBD)
	{
		return;
	}

	if (cg_entities[0].gent->s.weapon == WP_DROIDEKA)
	{
		return;
	}

	if (g_entities[0].client && g_entities[0].client->NPC_class == CLASS_DROIDEKA)
	{
		return;
	}

	if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK)
	{
		return;
	}

	if (g_entities[0].client && g_entities[0].client->NPC_class == CLASS_ATST)
	{
		CG_ToggleATSTWeapon();
		return;
	}

	if (g_entities[0].client && g_entities[0].client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_TWELVE)
	{
		NPC_SetAnim(cg_entities[0].gent, SETANIM_TORSO, BOTH_RELOADFAIL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		G_SoundOnEnt(cg_entities[0].gent, CHAN_WEAPON, "sound/weapons/reloadfail.mp3");
		G_SoundOnEnt(cg_entities[0].gent, CHAN_VOICE_ATTEN, "*pain25.wav");
		G_Damage(cg_entities[0].gent, nullptr, nullptr, nullptr, cg_entities[0].gent->currentOrigin, 2, DAMAGE_NO_ARMOR, MOD_LAVA);
		cg_entities[0].gent->reloadTime = level.time + fire_deley_time();
		return;
	}

	if (cg.predictedPlayerState.eFlags & EF_FORCE_DRAINED)
	{
		// can't do any sort of weapon switching when being drained
		return;
	}

	if (cg.predictedPlayerState.eFlags & EF_FORCE_GRIPPED)
	{
		// can't do any sort of weapon switching when being gripped
		return;
	}

	if (cg.predictedPlayerState.eFlags & EF_FORCE_GRASPED)
	{
		// can't do any sort of weapon switching when being gripped
		return;
	}

	if (cg.predictedPlayerState.eFlags & EF_LOCKED_TO_WEAPON)
	{
		// can't do any sort of weapon switching when in the emplaced gun
		return;
	}

	if (player->flags & FL_LOCK_PLAYER_WEAPONS)
	{
		CG_PlayerLockedWeaponSpeech(qfalse);
		return;
	}

	if (player->client != nullptr && !BG_HasWeapon(&player->client->ps, num))
	{
		return; // don't have the weapon
	}

	if (cg.predictedPlayerState.pm_flags & PMF_STUCK_TO_WALL)
	{
		return;
	}

	// because we don't have an empty hand model for the thermal, don't allow selecting that weapon if it has no ammo
	if (num == WP_THERMAL)
	{
		if (cg.snap && cg.snap->ps.ammo[AMMO_THERMAL] <= 0)
		{
			return;
		}
	}

	// because we don't have an empty hand model for the thermal, don't allow selecting that weapon if it has no ammo
	if (num == WP_TRIP_MINE)
	{
		if (cg.snap && cg.snap->ps.ammo[AMMO_TRIPMINE] <= 0)
		{
			return;
		}
	}

	SetWeaponSelectTime();
	cg.weaponSelect = num;
}

/*
===============
CG_Weapon_f
===============
*/
extern void G_SetWeapon(gentity_t* self, int wp);

void CG_Weapon_f()
{
	if (cg.weaponSelectTime + 200 > cg.time)
	{
		return;
	}

	if (!cg.snap)
	{
		return;
	}

	if (g_entities[0].flags & FL_LOCK_PLAYER_WEAPONS)
	{
		CG_PlayerLockedWeaponSpeech(qfalse);
		return;
	}

	if (g_entities[0].client && g_entities[0].client->NPC_class == CLASS_SBD)
	{
		return;
	}

	if (cg_entities[0].gent->s.weapon == WP_DROIDEKA)
	{
		return;
	}

	if (g_entities[0].client && g_entities[0].client->NPC_class == CLASS_DROIDEKA)
	{
#else
const cgWeaponVariant_t* CG_WeaponVariant(const int variant, const int weapon);

// An SJE gun (weapon variant, 2026-10-31): its *flash tag lies at another angle than the stock guns' (the flash went out
// sideways), so the flash points along the holder's aim, as the original gun code does (AnglesToAxis(cent->lerpAngles))
static void CG_WeaponVariantFlashDir(const centity_t* cent, vec3_t flashdir)
{
	if (CG_WeaponVariant(cent->currentState.weaponVariant, cent->currentState.weapon))
	{
		AngleVectors(cent->lerpAngles, flashdir, NULL, NULL);
	}
}
void CG_WeaponVariantMuzzleFx(const entityState_t* es, fxHandle_t* muzzle_fx, fxHandle_t* alt_muzzle_fx);

/*
=============
CG_AddPlayerWeapon

Used for both the view weapon (ps is valid) and the world model other character models (ps is NULL)
The main player will have this called for BOTH cases, so effects like light and
sound should only be done on the world model case.
=============
*/
// Draws a player's weapon (dual-capable version).
// - Handles first-person and third-person
// - Handles muzzle flashes, charge glows, and overload FX
// - Uses leftweap to select the correct Ghoul2 weapon model (1 = right, 2 = left)
void cg_add_player_weaponduals(refEntity_t* parent,
	playerState_t* ps,
	centity_t* cent,
	vec3_t new_angles,
	qboolean third_person,
	qboolean leftweap)
{
	refEntity_t   gun = { 0 };
	refEntity_t   barrel = { 0 };
	refEntity_t   flash = { 0 };
	weapon_t      weapon_num = WP_NONE;
	weaponInfo_t* weapon = NULL;
	centity_t* non_predicted_cent = NULL;

	weapon_num = cent->currentState.weapon;

	// Emplaced gun handled elsewhere
	if (weapon_num == WP_EMPLACED_GUN)
	{
		return;
	}

	// Don't draw weapon for local spectator
	if (cg.predictedPlayerState.pm_type == PM_SPECTATOR &&
		cent->currentState.number == cg.predictedPlayerState.clientNum)
	{
		return;
	}

	CG_RegisterWeapon(weapon_num);
	weapon = &cg_weapons[weapon_num];

	memset(&gun, 0, sizeof(gun));

	//
	// FIRST-PERSON PATH (viewmodel)
	//
	// World weapons are handled by Ghoul2 on the server; this block is only for
	// first-person rendering of the local player's weapon.
	//
	if (!third_person)
	{
		vec3_t angles = { 0.0f, 0.0f, 0.0f };

		// Basic render setup
		VectorCopy(parent->lightingOrigin, gun.lightingOrigin);
		gun.shadowPlane = parent->shadowPlane;
		gun.renderfx = parent->renderfx;

		// Choose view model vs world model depending on whether this is the local player
		if (ps)
		{
			// Local player in first person
			gun.hModel = weapon->viewModel;
		}
		else
		{
			// Non-local entity in first person (rare)
			gun.hModel = weapon->weaponModel;
		}

		if (!gun.hModel)
		{
			return;
		}

		// Non-local players: handle looping weapon sounds
		if (!ps)
		{
			cent->pe.lightningFiring = qfalse;

			if ((cent->currentState.eFlags & EF_FIRING) && weapon->firingSound)
			{
				trap->S_AddLoopingSound(cent->currentState.number,
					cent->lerpOrigin,
					vec3_origin,
					weapon->firingSound);
				cent->pe.lightningFiring = qtrue;
			}
			else if (weapon->readySound)
			{
				trap->S_AddLoopingSound(cent->currentState.number,
					cent->lerpOrigin,
					vec3_origin,
					weapon->readySound);
			}
		}

		// Position the gun on the player's hand tag
		CG_PositionEntityOnTag(&gun, parent, parent->hModel, "tag_weapon");

		// Don't draw if mind-tricked from this client's POV
		if (!CG_IsMindTricked(cent->currentState.trickedentindex,
			cent->currentState.trickedentindex2,
			cent->currentState.trickedentindex3,
			cent->currentState.trickedentindex4,
			cg.snap->ps.clientNum))
		{
			CG_AddWeaponWithPowerups(&gun);
		}

		//
		// First-person barrels (stun baton special case, otherwise generic barrel)
		//
		if (weapon_num == WP_STUN_BATON)
		{
			// Stun baton has three barrel pieces
			for (int i = 0; i < 3; i++)
			{
				memset(&barrel, 0, sizeof(barrel));
				VectorCopy(parent->lightingOrigin, barrel.lightingOrigin);
				barrel.shadowPlane = parent->shadowPlane;
				barrel.renderfx = parent->renderfx;

				if (i == 0)
				{
					barrel.hModel = trap->R_RegisterModel("models/weapons2/stun_baton/baton_barrel.md3");
				}
				else if (i == 1)
				{
					barrel.hModel = trap->R_RegisterModel("models/weapons2/stun_baton/baton_barrel2.md3");
				}
				else
				{
					barrel.hModel = trap->R_RegisterModel("models/weapons2/stun_baton/baton_barrel3.md3");
				}

				vec3_t angles = { 0 };
				angles[YAW] = 0.0f;
				angles[PITCH] = 0.0f;
				angles[ROLL] = 0.0f;

				AnglesToAxis(angles, barrel.axis);

				if (i == 0)
				{
					CG_PositionRotatedEntityOnTag(&barrel, parent, weapon->handsModel, "tag_barrel");
				}
				else if (i == 1)
				{
					CG_PositionRotatedEntityOnTag(&barrel, parent, weapon->handsModel, "tag_barrel2");
				}
				else
				{
					CG_PositionRotatedEntityOnTag(&barrel, parent, weapon->handsModel, "tag_barrel3");
				}

				CG_AddWeaponWithPowerups(&barrel);
			}
		}
		else
		{
			// Generic spinning barrel (e.g. repeater)
			if (weapon->barrelModel)
			{
				memset(&barrel, 0, sizeof(barrel));
				VectorCopy(parent->lightingOrigin, barrel.lightingOrigin);
				barrel.shadowPlane = parent->shadowPlane;
				barrel.renderfx = parent->renderfx;
				barrel.hModel = weapon->barrelModel;

				vec3_t angles = { 0 };
				angles[YAW] = 0.0f;
				angles[PITCH] = 0.0f;

				if (cg_SpinningBarrels.integer && weapon_num == WP_Z6_ROTARY_CANNON)
				{
					angles[ROLL] = CG_MachinegunSpinAngle(cent);
				}
				else
				{
					angles[ROLL] = 0.0f;
				}

				AnglesToAxis(angles, barrel.axis);

				CG_PositionRotatedEntityOnTag(&barrel, parent, weapon->handsModel, "tag_barrel");
				CG_AddWeaponWithPowerups(&barrel);
			}
		}
	}

	//
	// Common flash entity (used for first-person charge FX origin)
	//
	memset(&flash, 0, sizeof(flash));
	CG_PositionEntityOnTag(&flash, &gun, gun.hModel, "tag_flash");
	VectorCopy(flash.origin, cg.lastFPFlashPoint);

	//
	// SPECIAL CHARGE GLOW (bryar, bowcaster, DEMP2)
	//
	if ((ps ||
		cg.renderingThirdPerson ||
		cg.predictedPlayerState.clientNum != cent->currentState.number ||
		cg_trueguns.integer) &&
		(
			(cent->currentState.model_index2 == WEAPON_CHARGING_ALT &&
				(cent->currentState.weapon == WP_BRYAR_PISTOL ||
					cent->currentState.weapon == WP_BRYAR_OLD)) ||
			(cent->currentState.weapon == WP_BOWCASTER &&
				cent->currentState.model_index2 == WEAPON_CHARGING) ||
			(cent->currentState.weapon == WP_DEMP2 &&
				cent->currentState.model_index2 == WEAPON_CHARGING_ALT)
			))
	{
		int   shader = 0;
		float val = 0.0f;
		float scale = 1.0f;

		addspriteArgStruct_t fxSArgs = { 0 };
		memset(&fxSArgs, 0, sizeof(fxSArgs));

		vec3_t flashorigin = { 0 };
		vec3_t flashdir = { 0 };

		if (!third_person)
		{
			// First-person: use the viewmodel flash tag
			VectorCopy(flash.origin, flashorigin);
			VectorCopy(flash.axis[0], flashdir);
		}
		else
		{
			// Third-person: use the correct Ghoul2 weapon model (1 = right, 2 = left)
			int        wpmdlidx = leftweap ? 2 : 1;
			mdxaBone_t boltMatrix = { 0 };

			if (!trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, wpmdlidx))
			{
				// No weapon model on this index; nothing to do
				return;
			}

			if (!trap->G2API_GetBoltMatrix(cent->ghoul2,
				wpmdlidx,
				0,
				&boltMatrix,
				new_angles,
				cent->lerpOrigin,
				cg.time,
				cgs.game_models,
				cent->modelScale))
			{
				// Couldn't find bolt point
				return;
			}

			BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, flashorigin);
			BG_GiveMeVectorFromMatrix(&boltMatrix, POSITIVE_X, flashdir);
			CG_WeaponVariantFlashDir(cent, flashdir);
		}

		// Charge timing based on constantLight (server sets this when charge starts)
		if (cent->currentState.weapon == WP_BRYAR_PISTOL ||
			cent->currentState.weapon == WP_BRYAR_OLD)
		{
			if (cent->currentState.generic1 <= 0)
			{
				return; // no charge, no glow
			}

			float charge = cent->currentState.generic1 / (float)5;

			if (charge < 0.0f) charge = 0.0f;
			if (charge > 1.0f) charge = 1.0f;

			val = charge;
			shader = cgs.media.bryarFrontFlash;
		}
		else if (cent->currentState.weapon == WP_BOWCASTER)
		{
			val = (cg.time - cent->currentState.constantLight) * 0.001f;
			shader = cgs.media.greenFrontFlash;
		}
		else if (cent->currentState.weapon == WP_DEMP2)
		{
			val = (cg.time - cent->currentState.constantLight) * 0.001f;
			shader = cgs.media.lightningFlash;
			scale = 1.75f;
		}

		// Clamp and apply camera shake for local player
		if (val < 0.0f)
		{
			val = 0.0f;
		}
		else if (val > 1.0f)
		{
			val = 1.0f;

			if (ps && cent->currentState.number == ps->clientNum)
			{
				CGCam_Shake(0.2f, 100);
			}
		}
		else
		{
			if (ps && cent->currentState.number == ps->clientNum)
			{
				CGCam_Shake(val * val * 0.6f, 100);
			}
		}

		// Add a bit of randomization
		val += Q_flrand(0.0f, 1.0f) * 0.5f;

		// Build sprite FX args
		VectorCopy(flashorigin, fxSArgs.origin);
		VectorClear(fxSArgs.vel);
		VectorClear(fxSArgs.accel);
		fxSArgs.scale = 3.0f * val * scale;
		fxSArgs.dscale = 0.0f;
		fxSArgs.sAlpha = 0.7f;
		fxSArgs.eAlpha = 0.7f;
		fxSArgs.rotation = Q_flrand(0.0f, 1.0f) * 360.0f;
		fxSArgs.bounce = 0.0f;
		fxSArgs.life = 1.0f;
		fxSArgs.shader = shader;
		fxSArgs.flags = 0x08000000; // FX_USE_ALPHA | FX_DEPTH_HACK equivalent in this context

		trap->FX_AddSprite(&fxSArgs);
	}

	//
	// Choose the non-predicted cent for lightning bolt, etc.
	//
	non_predicted_cent = &cg_entities[cent->currentState.clientNum];

	// If this isn't the real client index (e.g. fake podium player), fall back to cent
	if (non_predicted_cent - cg_entities != cent->currentState.clientNum)
	{
		non_predicted_cent = cent;
	}

	//
	// MUZZLE FLASH TIMING
	//
	if (weapon_num == WP_DEMP2 &&
		(non_predicted_cent->currentState.eFlags & EF_FIRING))
	{
		// Continuous flash for DEMP2 handled elsewhere
	}
	else
	{
		// Impulse flash: bail if outside muzzle flash window
		if (cg.time - cent->muzzleFlashTime > MUZZLE_FLASH_TIME)
		{
			return;
		}
	}

	//
	// WORLD / THIRD-PERSON MUZZLE FLASH & OVERHEAT FX
	//
	if (ps ||
		cg.renderingThirdPerson ||
		cg_trueguns.integer ||
		cent->currentState.number != cg.predictedPlayerState.clientNum)
	{
		vec3_t     flashorigin = { 0 };
		vec3_t     flashdir = { 0 };
		refEntity_t ref_entity_s = { 0 };
		int        wpmdlidx = leftweap ? 2 : 1;

		memset(&ref_entity_s, 0, sizeof(ref_entity_s));

		if (!third_person)
		{
			// First-person: use the viewmodel flash tag
			CG_PositionEntityOnTag(&ref_entity_s, &gun, gun.hModel, "tag_flash");
			VectorCopy(ref_entity_s.origin, flashorigin);
			VectorCopy(ref_entity_s.axis[0], flashdir);
		}
		else
		{
			// Third-person: use the correct Ghoul2 weapon model (1 = right, 2 = left)
			mdxaBone_t boltMatrix = { 0 };

			if (!trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, wpmdlidx))
			{
				return;
			}

			if (!trap->G2API_GetBoltMatrix(cent->ghoul2,
				wpmdlidx,
				0,
				&boltMatrix,
				new_angles,
				cent->lerpOrigin,
				cg.time,
				cgs.game_models,
				cent->modelScale))
			{
				return;
			}

			BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, flashorigin);
			BG_GiveMeVectorFromMatrix(&boltMatrix, POSITIVE_X, flashdir);
			CG_WeaponVariantFlashDir(cent, flashdir);
		}

		//
		// Muzzle flash FX (normal or alt)
		//
		if (cg.time - cent->muzzleFlashTime <= MUZZLE_FLASH_TIME + 10 &&
			cent->currentState.weapon != WP_DISRUPTOR)
		{
			// weapon variants (2026-10-31): an SJE gun's own muzzle flash
			fxHandle_t muzzle_fx = weapon->muzzleEffect;
			fxHandle_t alt_muzzle_fx = weapon->altMuzzleEffect;
			CG_WeaponVariantMuzzleFx(&cent->currentState, &muzzle_fx, &alt_muzzle_fx);

			if (cent->currentState.eFlags & EF_ALT_FIRING)
			{
				// Alt fire muzzle effect
				if (alt_muzzle_fx)
				{
					if (!third_person)
					{
						trap->FX_PlayEntityEffectID(alt_muzzle_fx,
							flashorigin,
							ref_entity_s.axis,
							-1, -1, -1, -1);
					}
					else
					{
						trap->FX_PlayEffectID(alt_muzzle_fx,
							flashorigin,
							flashdir,
							-1, -1, qfalse);
					}
				}
			}
			else
			{
				// Regular fire muzzle effect
				if (muzzle_fx)
				{
					if (!third_person)
					{
						trap->FX_PlayEntityEffectID(muzzle_fx,
							flashorigin,
							ref_entity_s.axis,
							-1, -1, -1, -1);
					}
					else
					{
						trap->FX_PlayEffectID(muzzle_fx,
							flashorigin,
							flashdir,
							-1, -1, qfalse);
					}
				}
			}
		}

		//
		// Overheat muzzle FX (different variants per weapon)
		//
		if (cg.time - cent->muzzleOverheatTime <= MUZZLE_FLASH_TIME + 10)
		{
			if (weapon_num == WP_REPEATER ||
				weapon_num == WP_Z6_ROTARY_CANNON ||
				weapon_num == WP_FLECHETTE ||
				weapon_num == WP_DISRUPTOR ||
				weapon_num == WP_CONCUSSION)
			{
				if (weapon->mOverloadMuzzleEffect3)
				{
					if (!third_person)
					{
						trap->FX_PlayEntityEffectID(weapon->mOverloadMuzzleEffect3,
							flashorigin,
							ref_entity_s.axis,
							-1, -1, -1, -1);
					}
					else
					{
						trap->FX_PlayEffectID(weapon->mOverloadMuzzleEffect3,
							flashorigin,
							flashdir,
							-1, -1, qfalse);
					}
				}
			}
			else if (weapon_num == WP_BOWCASTER ||
				weapon_num == WP_BRYAR_PISTOL ||
				weapon_num == WP_BRYAR_OLD ||
				weapon_num == WP_ROCKET_LAUNCHER)
			{
				if (weapon->mOverloadMuzzleEffect2)
				{
					if (!third_person)
					{
						trap->FX_PlayEntityEffectID(weapon->mOverloadMuzzleEffect2,
							flashorigin,
							ref_entity_s.axis,
							-1, -1, -1, -1);
					}
					else
					{
						trap->FX_PlayEffectID(weapon->mOverloadMuzzleEffect2,
							flashorigin,
							flashdir,
							-1, -1, qfalse);
					}
				}
			}
			else
			{
				if (weapon->mOverloadMuzzleEffect)
				{
					if (!third_person)
					{
						trap->FX_PlayEntityEffectID(weapon->mOverloadMuzzleEffect,
							flashorigin,
							ref_entity_s.axis,
							-1, -1, -1, -1);
					}
					else
					{
						trap->FX_PlayEffectID(weapon->mOverloadMuzzleEffect,
							flashorigin,
							flashdir,
							-1, -1, qfalse);
					}
				}
			}
		}

		//
		// Lightning bolt and dynamic light
		//
		CG_LightningBolt(non_predicted_cent);

		if (weapon->flashDlightColor[0] ||
			weapon->flashDlightColor[1] ||
			weapon->flashDlightColor[2])
		{
			trap->R_AddLightToScene(flashorigin,
				300.0f + (rand() & 31),
				weapon->flashDlightColor[0],
				weapon->flashDlightColor[1],
				weapon->flashDlightColor[2]);
		}
	}
}

// The Z6 rotary cannon in the hand of a player (models/weapons2/z6_rotary/model.glm, CG_InitG2Weapons): its barrel bone
// spins while he fires and coasts down after. With these orientations YAW turns it around the length of the barrels.
static void CG_Z6SpinBarrel(centity_t* cent)
{
	vec3_t angles = { 0.0f, 0.0f, 0.0f };

	if (cent->currentState.weapon != WP_Z6_ROTARY_CANNON || !cent->ghoul2
		|| !trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, 1))
	{
		return;
	}
	angles[YAW] = cg_SpinningBarrels.integer ? CG_MachinegunSpinAngle(cent) : 0.0f;
	trap->G2API_SetBoneAngles(cent->ghoul2, 1, "bone_barrel", angles, BONE_ANGLES_POSTMULT, POSITIVE_X, NEGATIVE_Y,
		NEGATIVE_Z, cgs.game_models, 0, cg.time);
}
const cgWeaponVariant_t* CG_WeaponVariantView(const playerState_t* ps);
static void CG_AddViewWeaponCounter(refEntity_t* gun, const cgWeaponVariant_t* cwv, const int ammo, const qboolean reloading);

void CG_AddPlayerWeapon(refEntity_t* parent, playerState_t* ps, centity_t* cent, vec3_t new_angles, qboolean third_person)
{
	if (third_person)
	{
		CG_Z6SpinBarrel(cent);
	}
	refEntity_t gun = { 0 };
	refEntity_t barrel = { 0 };
	weapon_t weapon_num = WP_NONE;
	weaponInfo_t* weapon = NULL;
	centity_t* non_predicted_cent = NULL;
	refEntity_t flash = { 0 };
	const cgWeaponVariant_t* variant_view = NULL;

	weapon_num = cent->currentState.weapon;

	if (cent->currentState.weapon == WP_EMPLACED_GUN)
	{
		return;
	}

	if (cg.predictedPlayerState.pm_type == PM_SPECTATOR &&
		cent->currentState.number == cg.predictedPlayerState.clientNum)
	{
		//spectator mode, don't draw it...
		return;
	}

	CG_RegisterWeapon(weapon_num);
	weapon = &cg_weapons[weapon_num];
	memset(&gun, 0, sizeof gun);

	// only do this if we are in first person, since world weapons are now handled on the server by Ghoul2
	if (!third_person)
	{
		vec3_t angles = { 0, 0, 0 };
		// add the weapon
		VectorCopy(parent->lightingOrigin, gun.lightingOrigin);
		gun.shadowPlane = parent->shadowPlane;
		gun.renderfx = parent->renderfx;

		// an SJE gun's own first-person model (2026-11-16): CG_AddViewWeapon put its hand (tag) model in the parent
		variant_view = ps ? CG_WeaponVariantView(ps) : NULL;
		if (variant_view && parent->hModel != variant_view->viewHands)
		{
			variant_view = NULL;
		}

		if (variant_view)
		{
			gun.hModel = variant_view->viewModel;
		}
		else if (ps)
		{
			// this player, in first person view
			gun.hModel = weapon->viewModel;
		}
		else
		{
			gun.hModel = weapon->weaponModel;
		}
		if (!gun.hModel)
		{
			return;
		}

		if (!ps)
		{
			// add weapon ready sound
			cent->pe.lightningFiring = qfalse;
			if (cent->currentState.eFlags & EF_FIRING && weapon->firingSound)
			{
				// lightning gun and gauntlet make a different sound when fire is held down
				trap->S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, vec3_origin, weapon->firingSound);
				cent->pe.lightningFiring = qtrue;
			}
			else if (weapon->readySound)
			{
				trap->S_AddLoopingSound(cent->currentState.number, cent->lerpOrigin, vec3_origin, weapon->readySound);
			}
		}

		CG_PositionEntityOnTag(&gun, parent, parent->hModel, "tag_weapon");

		if (!CG_IsMindTricked(cent->currentState.trickedentindex,
			cent->currentState.trickedentindex2,
			cent->currentState.trickedentindex3,
			cent->currentState.trickedentindex4,
			cg.snap->ps.clientNum))
		{
			if (variant_view && variant_view->numViewDigits && cg_gunCounters.integer && ps)
			{
				// an SJE gun's ammo counter (2026-11-16): the gun without its digits, then each digit (CG_AddViewWeaponCounter)
				const weaponData_t* w = &weaponData[weapon_num];
				const int per_shot = w->energyPerShot > 0 ? w->energyPerShot : 1;
				const int ammo = w->ammoIndex >= 0 && w->ammoIndex < AMMO_MAX ? ps->ammo[w->ammoIndex] / per_shot : 0;

				gun.customSkin = variant_view->viewSkinMain;
				gun.renderfx |= RF_SETANIMINDEX;
				gun.skinNum = 0;
				CG_AddWeaponWithPowerups(&gun);
				CG_AddViewWeaponCounter(&gun, variant_view, ammo, qfalse);
			}
			else
			{
				CG_AddWeaponWithPowerups(&gun);
			}
			//don't draw the weapon if the player is invisible
		}

		if (variant_view)
		{
			// the SJE gun's arms and moving parts, on the hand model's tag_barrel .. tag_barrel4
			int i = 0;

			for (i = 0; i < variant_view->numViewBarrels; i++)
			{
				memset(&barrel, 0, sizeof barrel);
				VectorCopy(parent->lightingOrigin, barrel.lightingOrigin);
				barrel.shadowPlane = parent->shadowPlane;
				barrel.renderfx = parent->renderfx;
				barrel.hModel = variant_view->viewBarrels[i];
				VectorClear(angles);
				AnglesToAxis(angles, barrel.axis);
				CG_PositionRotatedEntityOnTag(&barrel, parent, variant_view->viewHands, i ? va("tag_barrel%d", i + 1) : "tag_barrel");
				CG_AddWeaponWithPowerups(&barrel);
			}
		}
		else if (weapon_num == WP_STUN_BATON)
		{
			int i = 0;

			while (i < 3)
			{
				memset(&barrel, 0, sizeof barrel);
				VectorCopy(parent->lightingOrigin, barrel.lightingOrigin);
				barrel.shadowPlane = parent->shadowPlane;
				barrel.renderfx = parent->renderfx;

				if (i == 0)
				{
					barrel.hModel = trap->R_RegisterModel("models/weapons2/stun_baton/baton_barrel.md3");
				}
				else if (i == 1)
				{
					barrel.hModel = trap->R_RegisterModel("models/weapons2/stun_baton/baton_barrel2.md3");
				}
				else
				{
					barrel.hModel = trap->R_RegisterModel("models/weapons2/stun_baton/baton_barrel3.md3");
				}
				angles[YAW] = 0;
				angles[PITCH] = 0;
				angles[ROLL] = 0;

				AnglesToAxis(angles, barrel.axis);

				if (i == 0)
				{
					CG_PositionRotatedEntityOnTag(&barrel, parent, weapon->handsModel, "tag_barrel");
				}
				else if (i == 1)
				{
					CG_PositionRotatedEntityOnTag(&barrel, parent, weapon->handsModel, "tag_barrel2");
				}
				else
				{
					CG_PositionRotatedEntityOnTag(&barrel, parent, weapon->handsModel, "tag_barrel3");
				}
				CG_AddWeaponWithPowerups(&barrel);

				i++;
			}
		}
		else
		{
			// add the spinning barrel[s]
			if (weapon->barrelModel)
			{
				memset(&barrel, 0, sizeof barrel);
				VectorCopy(parent->lightingOrigin, barrel.lightingOrigin);
				barrel.shadowPlane = parent->shadowPlane;
				barrel.renderfx = parent->renderfx;
				barrel.hModel = weapon->barrelModel;

				angles[YAW] = 0;
				angles[PITCH] = 0;

				if (cg_SpinningBarrels.integer && cent->currentState.weapon == WP_Z6_ROTARY_CANNON)
				{
					angles[ROLL] = CG_MachinegunSpinAngle(cent);
				}
				else if (cg_SpinningBarrels.integer && cent->currentState.weapon == WP_STUN_BATON)
				{
					angles[ROLL] = CG_MachinegunSpinAngle(cent);
				}
				else
				{
					angles[ROLL] = 0;
				}
				AnglesToAxis(angles, barrel.axis);

				CG_PositionRotatedEntityOnTag(&barrel, parent, weapon->handsModel, "tag_barrel");

				CG_AddWeaponWithPowerups(&barrel);
			}
		}
	}

	memset(&flash, 0, sizeof flash);
	CG_PositionEntityOnTag(&flash, &gun, gun.hModel, "tag_flash");

	VectorCopy(flash.origin, cg.lastFPFlashPoint);

	// Do special charge bits
	//-----------------------
	if ((ps || cg.renderingThirdPerson || cg.predictedPlayerState.clientNum != cent->currentState.number || cg_trueguns
		.
		integer) &&
		(cent->currentState.model_index2 == WEAPON_CHARGING_ALT && cent->currentState.weapon == WP_BRYAR_PISTOL ||
			cent->currentState.model_index2 == WEAPON_CHARGING_ALT && cent->currentState.weapon == WP_BRYAR_OLD ||
			cent->currentState.weapon == WP_BOWCASTER && cent->currentState.model_index2 == WEAPON_CHARGING ||
			cent->currentState.weapon == WP_DEMP2 && cent->currentState.model_index2 == WEAPON_CHARGING_ALT))
	{
		int shader = 0;
		float val = 0.0f;
		float scale = 1.0f;
		addspriteArgStruct_t fxSArgs = { 0 };
		memset(&fxSArgs, 0, sizeof(fxSArgs));
		vec3_t flashorigin = { 0 }, flashdir = { 0 };

		if (!third_person)
		{
			VectorCopy(flash.origin, flashorigin);
			VectorCopy(flash.axis[0], flashdir);
		}
		else
		{
			mdxaBone_t boltMatrix = { 0 };

			if (!trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, 1))
			{
				//it's quite possible that we may have have no weapon model and be in a valid state, so return here if this is the case
				return;
			}

			// go away and get me the bolt position for this frame please
			if (!trap->G2API_GetBoltMatrix(cent->ghoul2, 1, 0, &boltMatrix, new_angles, cent->lerpOrigin, cg.time,
				cgs.game_models, cent->modelScale))
			{
				// Couldn't find bolt point.
				return;
			}

			BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, flashorigin);
			BG_GiveMeVectorFromMatrix(&boltMatrix, POSITIVE_X, flashdir);
			CG_WeaponVariantFlashDir(cent, flashdir);
		}

		if (cent->currentState.weapon == WP_BRYAR_PISTOL ||
			cent->currentState.weapon == WP_BRYAR_OLD)
		{
			// Hardcoded max charge time of 1 second
			val = (cg.time - cent->currentState.constantLight) * 0.001f;
			shader = cgs.media.bryarFrontFlash;
		}
		else if (cent->currentState.weapon == WP_BOWCASTER)
		{
			// Hardcoded max charge time of 1 second
			val = (cg.time - cent->currentState.constantLight) * 0.001f;
			shader = cgs.media.greenFrontFlash;
		}
		else if (cent->currentState.weapon == WP_DEMP2)
		{
			val = (cg.time - cent->currentState.constantLight) * 0.001f;
			shader = cgs.media.lightningFlash;
			scale = 1.75f;
		}

		if (val < 0.0f)
		{
			val = 0.0f;
		}
		else if (val > 1.0f)
		{
			val = 1.0f;
			if (ps && cent->currentState.number == ps->clientNum)
			{
				CGCam_Shake(/*0.1f*/0.2f, 100);
			}
		}
		else
		{
			if (ps && cent->currentState.number == ps->clientNum)
			{
				CGCam_Shake(val * val * /*0.3f*/0.6f, 100);
			}
		}

		val += Q_flrand(0.0f, 1.0f) * 0.5f;

		VectorCopy(flashorigin, fxSArgs.origin);
		VectorClear(fxSArgs.vel);
		VectorClear(fxSArgs.accel);
		fxSArgs.scale = 3.0f * val * scale;
		fxSArgs.dscale = 0.0f;
		fxSArgs.sAlpha = 0.7f;
		fxSArgs.eAlpha = 0.7f;
		fxSArgs.rotation = Q_flrand(0.0f, 1.0f) * 360;
		fxSArgs.bounce = 0.0f;
		fxSArgs.life = 1.0f;
		fxSArgs.shader = shader;
		fxSArgs.flags = 0x08000000;

		//FX_AddSprite( flash.origin, NULL, NULL, 3.0f * val, 0.0f, 0.7f, 0.7f, WHITE, WHITE, Q_flrand(0.0f, 1.0f) * 360, 0.0f, 1.0f, shader, FX_USE_ALPHA );
		trap->FX_AddSprite(&fxSArgs);
	}

	// make sure we aren't looking at cg.predictedPlayerEntity for LG
	non_predicted_cent = &cg_entities[cent->currentState.clientNum];

	// if the index of the nonPredictedCent is not the same as the clientNum
	// then this is a fake player (like on teh single player podiums), so
	// go ahead and use the cent
	if (non_predicted_cent - cg_entities != cent->currentState.clientNum)
	{
		non_predicted_cent = cent;
	}

	// add the flash
	if (weapon_num == WP_DEMP2
		&& non_predicted_cent->currentState.eFlags & EF_FIRING)
	{
		// continuous flash
	}
	else
	{
		// impulse flash
		if (cg.time - cent->muzzleFlashTime > MUZZLE_FLASH_TIME)
		{
			return;
		}
		/*if (cg.time - cent->muzzleOverheatTime > MUZZLE_FLASH_TIME)
		{
			return;
		}*/
	}

	if (ps || cg.renderingThirdPerson || cg_trueguns.integer
		|| cent->currentState.number != cg.predictedPlayerState.clientNum)
	{
		// Make sure we don't do the thirdperson model effects for the local player if we're in first person
		vec3_t flashorigin = { 0 }, flashdir = { 0 };
		refEntity_t ref_entity_s = { 0 };

		if (!third_person)
		{
			CG_PositionEntityOnTag(&ref_entity_s, &gun, gun.hModel, "tag_flash");
			VectorCopy(ref_entity_s.origin, flashorigin);
			VectorCopy(ref_entity_s.axis[0], flashdir);
		}
		else
		{
			mdxaBone_t boltMatrix = { 0 };

			if (!trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, 1))
			{
				//it's quite possible that we may have have no weapon model and be in a valid state, so return here if this is the case
				return;
			}

			// go away and get me the bolt position for this frame please
			if (!trap->G2API_GetBoltMatrix(cent->ghoul2, 1, 0, &boltMatrix, new_angles, cent->lerpOrigin, cg.time,
				cgs.game_models, cent->modelScale))
			{
				// Couldn't find bolt point.
				return;
			}

			BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, flashorigin);
			BG_GiveMeVectorFromMatrix(&boltMatrix, POSITIVE_X, flashdir);
			CG_WeaponVariantFlashDir(cent, flashdir);
		}

		if (cg.time - cent->muzzleFlashTime <= MUZZLE_FLASH_TIME + 10 && cent->currentState.weapon != WP_DISRUPTOR)
		{
			// weapon variants (2026-10-31): an SJE gun's own muzzle flash
			fxHandle_t muzzle_fx = weapon->muzzleEffect;
			fxHandle_t alt_muzzle_fx = weapon->altMuzzleEffect;
			CG_WeaponVariantMuzzleFx(&cent->currentState, &muzzle_fx, &alt_muzzle_fx);

			// Handle muzzle flashes
			if (cent->currentState.eFlags & EF_ALT_FIRING)
			{
				// Check the alt firing first.
				if (alt_muzzle_fx)
				{
					if (!third_person)
					{
						trap->FX_PlayEntityEffectID(alt_muzzle_fx, flashorigin, ref_entity_s.axis, -1, -1, -1,
							-1);
					}
					else
					{
						trap->FX_PlayEffectID(alt_muzzle_fx, flashorigin, flashdir, -1, -1, qfalse);
					}
				}
			}
			else
			{
				// Regular firing
				if (muzzle_fx)
				{
					if (!third_person)
					{
						trap->FX_PlayEntityEffectID(muzzle_fx, flashorigin, ref_entity_s.axis, -1, -1, -1, -1);
					}
					else
					{
						trap->FX_PlayEffectID(muzzle_fx, flashorigin, flashdir, -1, -1, qfalse);
					}
				}
			}
		}

		if (cg.time - cent->muzzleOverheatTime <= MUZZLE_FLASH_TIME + 10)
		{
			if (cent->currentState.weapon == WP_REPEATER ||
				cent->currentState.weapon == WP_Z6_ROTARY_CANNON ||
				cent->currentState.weapon == WP_FLECHETTE ||
				cent->currentState.weapon == WP_DISRUPTOR ||
				cent->currentState.weapon == WP_CONCUSSION)
			{
				if (weapon->mOverloadMuzzleEffect3)
				{
					if (!third_person)
					{
						trap->FX_PlayEntityEffectID(weapon->mOverloadMuzzleEffect3, flashorigin, ref_entity_s.axis, -1, -1, -1, -1);
					}
					else
					{
						trap->FX_PlayEffectID(weapon->mOverloadMuzzleEffect3, flashorigin, flashdir, -1, -1, qfalse);
					}
				}
			}
			else if (cent->currentState.weapon == WP_BOWCASTER ||
				cent->currentState.weapon == WP_BRYAR_PISTOL ||
				cent->currentState.weapon == WP_BRYAR_OLD ||
				cent->currentState.weapon == WP_ROCKET_LAUNCHER)
			{
				if (weapon->mOverloadMuzzleEffect2)
				{
					if (!third_person)
					{
						trap->FX_PlayEntityEffectID(weapon->mOverloadMuzzleEffect2, flashorigin, ref_entity_s.axis, -1, -1, -1, -1);
					}
					else
					{
						trap->FX_PlayEffectID(weapon->mOverloadMuzzleEffect2, flashorigin, flashdir, -1, -1, qfalse);
					}
				}
			}
			else
			{
				if (weapon->mOverloadMuzzleEffect)
				{
					if (!third_person)
					{
						trap->FX_PlayEntityEffectID(weapon->mOverloadMuzzleEffect, flashorigin, ref_entity_s.axis, -1, -1, -1, -1);
					}
					else
					{
						trap->FX_PlayEffectID(weapon->mOverloadMuzzleEffect, flashorigin, flashdir, -1, -1, qfalse);
					}
				}
			}
		}

		// add lightning bolt
		CG_LightningBolt(non_predicted_cent);

		if (weapon->flashDlightColor[0] || weapon->flashDlightColor[1] || weapon->flashDlightColor[2])
		{
			trap->R_AddLightToScene(flashorigin, 300 + (rand() & 31), weapon->flashDlightColor[0],
				weapon->flashDlightColor[1], weapon->flashDlightColor[2]);
		}
	}
}

/*
==============
CG_AddViewWeapon

Add the weapon, and flash for the player's view
==============
*/
void CG_AddViewWeapon(playerState_t* ps)
{
	refEntity_t hand = { 0 };
	centity_t* cent = NULL;
	clientInfo_t* ci = NULL;
	float fov_offset = 0.0f;
	vec3_t angles = { 0 };
	weaponInfo_t* weapon = NULL;
	float cgFov = 0.0f;

	// Determine FOV for viewmodel
	if (!cg.renderingThirdPerson &&
		(cg_trueguns.integer || ps->weapon == WP_SABER || ps->weapon == WP_MELEE) &&
		cg_truefov.value &&
		ps->pm_type != PM_SPECTATOR &&
		ps->pm_type != PM_INTERMISSION)
	{
		cgFov = cg_truefov.value;
	}
	else
	{
		cgFov = cg_fov.value;
	}

	if (cgFov < 1) cgFov = 1;
	if (cgFov > 180) cgFov = 180;

	// No gun in spectator or intermission
	if (ps->persistant[PERS_TEAM] == TEAM_SPECTATOR ||
		ps->pm_type == PM_INTERMISSION)
	{
		return;
	}

	// No gun in third person
	if (cg.renderingThirdPerson)
	{
		return;
	}

	// SJE: no view weapon for a model without hands (creature / droid models: R2-D2, gonk...)
	if (ps->clientNum >= 0 && ps->clientNum < MAX_CLIENTS && cgs.clientinfo[ps->clientNum].noHandBolt)
	{
		return;
	}

	// Hide gun if disabled or using trueguns (but not for Z6 - we handle it specially)
	if ((!cg_drawGun.integer ||
		ps->zoomMode ||
		cg_trueguns.integer ||
		ps->weapon == WP_SABER ||
		ps->weapon == WP_MELEE)
		/*&& !(ps->weapon == WP_REPEATER && !cg_trueguns.integer && cg_SpinningBarrels.integer)*/)
	{
		if (ps->eFlags & EF_FIRING)
		{
			vec3_t origin = { 0 };
			VectorCopy(cg.refdef.vieworg, origin);
			VectorMA(origin, -8, cg.refdef.viewaxis[2], origin);
			CG_LightningBolt(&cg_entities[ps->clientNum]);
		}
		return;
	}

	if (cg.testGun)
	{
		return;
	}

	// FOV offset for viewmodel
	if (cg_fovViewmodelAdjust.integer && cgFov > 90)
	{
		fov_offset = -0.2f * (cgFov - 90);
	}
	else
	{
		fov_offset = 0;
	}

	cent = &cg_entities[cg.predictedPlayerState.clientNum];
	CG_RegisterWeapon(ps->weapon);
	weapon = &cg_weapons[ps->weapon];

	//
	// Build base "hand" entity (right-hand weapon)
	//
	memset(&hand, 0, sizeof(hand));

	CG_CalculateWeaponPosition(hand.origin, angles);

	{
		// an SJE gun's own first-person model (2026-11-16) sits where its file says unless cg_gunX/Y/Z are set
		const cgWeaponVariant_t* variant_view = (ps->eFlags & EF3_DUAL_WEAPONS && ps->weapon == WP_BRYAR_PISTOL) ? NULL : CG_WeaponVariantView(ps);
		vec3_t gun_offset = { 0 };

		VectorSet(gun_offset, cg_gunX.value, cg_gunY.value, cg_gunZ.value);
		if (variant_view && !cg_gunX.value && !cg_gunY.value && !cg_gunZ.value)
		{
			const weaponVariant_t* wv = BG_GetWeaponVariant(ps->weaponVariant, ps->weapon);
			if (wv)
			{
				VectorCopy(wv->gunPosition, gun_offset);
			}
		}
		VectorMA(hand.origin, gun_offset[0], cg.refdef.viewaxis[0], hand.origin);
		VectorMA(hand.origin, gun_offset[1], cg.refdef.viewaxis[1], hand.origin);
		VectorMA(hand.origin, gun_offset[2] + fov_offset, cg.refdef.viewaxis[2], hand.origin);
	}

	AnglesToAxis(angles, hand.axis);

	if (cg_fovViewmodel.integer)
	{
		float frac_dist_fov = tanf(cg_fov.value * (M_PI / 180) * 0.5f);
		float frac_weap_fov = 1.0f / frac_dist_fov * tanf(cg_fovViewmodel.value * (M_PI / 180) * 0.5f);
		VectorScale(hand.axis[0], frac_weap_fov, hand.axis[0]);
	}

	// Animation mapping
	{
		float currentFrame = 0.0f;

		if (cent->currentState.eType == ET_NPC)
		{
			if (!cent->npcClient)
			{
				return;
			}
			ci = cent->npcClient;
		}
		else
		{
			ci = &cgs.clientinfo[cent->currentState.clientNum];
		}

		trap->G2API_GetBoneFrame(cent->ghoul2, "lower_lumbar", cg.time, &currentFrame, cgs.game_models, 0);

		hand.frame = CG_MapTorsoToWeaponFrame(ceil(currentFrame), ps->torsoAnim);
		hand.oldframe = CG_MapTorsoToWeaponFrame(floor(currentFrame), ps->torsoAnim);
		hand.backlerp = 1.0f - (currentFrame - floor(currentFrame));

		if (hand.frame == -1)
		{
			hand.frame = hand.oldframe = 0;
			hand.backlerp = 0;
		}
		else if (hand.oldframe == -1)
		{
			hand.oldframe = hand.frame;
			hand.backlerp = 0;
		}
	}

	hand.hModel = weapon->handsModel;
	hand.renderfx = RF_DEPTHHACK | RF_FIRST_PERSON;
	if (!(ps->eFlags & EF3_DUAL_WEAPONS && ps->weapon == WP_BRYAR_PISTOL) && CG_WeaponVariantView(ps))
	{
		hand.hModel = CG_WeaponVariantView(ps)->viewHands; // the tags of the SJE gun's own view model (2026-11-16)
	}

	//
	// SINGLE WEAPON PATH
	//
	if (!(ps->eFlags & EF3_DUAL_WEAPONS) || ps->weapon != WP_BRYAR_PISTOL)
	{
		CG_AddPlayerWeapon(&hand, ps, cent, angles, qfalse);
		return;
	}

	//
	// DUAL WEAPON PATH
	//

	//
	// RIGHT-HAND WEAPON (Ghoul2 index 1)
	//
	cg_add_player_weaponduals(
		&hand,
		ps,
		cent,
		angles,
		qfalse,     // first-person
		qfalse      // right-hand
	);

	//
	// LEFT-HAND WEAPON (Ghoul2 index 2)
	//
	{
		refEntity_t leftHand = hand;
		vec3_t leftAngles = { 0 };

		// Offset the left-hand weapon slightly
		leftHand.origin[1] -= 2.0f;
		leftHand.origin[2] -= 0.5f;

		VectorCopy(angles, leftAngles);
		leftAngles[YAW] += 20.0f;
		leftAngles[ROLL] += 20.0f;

		AnglesToAxis(leftAngles, leftHand.axis);

		if (cg_fovViewmodel.integer)
		{
			float frac_dist_fov = tanf(cg_fov.value * (M_PI / 180) * 0.5f);
			float frac_weap_fov = 1.0f / frac_dist_fov * tanf(cg_fovViewmodel.value * (M_PI / 180) * 0.5f);
			VectorScale(leftHand.axis[0], frac_weap_fov, leftHand.axis[0]);
		}

		cg_add_player_weaponduals(
			&leftHand,
			ps,
			cent,
			leftAngles,
			qfalse,    // first-person
			qtrue      // left-hand
		);
	}
}

/*
==============================================================================

WEAPON SELECTION

==============================================================================
*/
#define ICON_WEAPONS	0
#define ICON_FORCE		1
#define ICON_INVENTORY	2

void CG_DrawIconBackground(void)
{
	int height = 0, x_add = 0, t = 0;
	const float in_time = cg.invenSelectTime + WEAPON_SELECT_TIME;
	const float wp_time = cg.weaponSelectTime + WEAPON_SELECT_TIME;
	const float fp_time = cg.forceSelectTime + WEAPON_SELECT_TIME;
	int draw_type = 0;
	int prongs_on = 0;

	// don't display if dead
	if (cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		return;
	}

	if (cg.predictedPlayerState.pm_type == PM_SPECTATOR)
	{
		return;
	}

	if (cg_hudFiles.integer)
	{
		//simple hud
		return;
	}

	if (cg.predictedPlayerState.pm_flags & PMF_FOLLOW || cg.predictedPlayerState.persistant[PERS_TEAM] ==
		TEAM_SPECTATOR)
	{
		return;
	}

	if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING) && g_saberLockCinematicCamera.integer)
	{
		return;
	}

	if (cg.predictedPlayerState.m_iVehicleNum)
	{
		//I'm in a vehicle
		return;
	}

	const int x2 = 30;
	const int y2 = SCREEN_HEIGHT - 70;

	int prong_left_x = x2 + 37;
	int prong_right_x = x2 + 544;

	if (in_time > wp_time)
	{
		draw_type = cgs.media.inventoryIconBackground;
		prongs_on = cgs.media.inventoryProngsOn;
		cg.iconSelectTime = cg.invenSelectTime;
	}
	else
	{
		draw_type = cgs.media.weaponIconBackground;
		prongs_on = cgs.media.weaponProngsOn;
		cg.iconSelectTime = cg.weaponSelectTime;
	}

	if (fp_time > in_time && fp_time > wp_time)
	{
		draw_type = cgs.media.forceIconBackground;
		prongs_on = cgs.media.forceProngsOn;
		cg.iconSelectTime = cg.forceSelectTime;
	}

	if (cg.iconSelectTime + WEAPON_SELECT_TIME < cg.time) // Time is up for the HUD to display
	{
		if (cg.iconHUDActive) // The time is up, but we still need to move the prongs back to their original position
		{
			t = cg.time - (cg.iconSelectTime + WEAPON_SELECT_TIME);
			cg.iconHUDPercent = t / 130.0f;
			cg.iconHUDPercent = 1 - cg.iconHUDPercent;

			if (cg.iconHUDPercent < 0)
			{
				cg.iconHUDActive = qfalse;
				cg.iconHUDPercent = 0;
			}

			x_add = 8 * cg.iconHUDPercent;

			height = (int)(60.0f * cg.iconHUDPercent);
			CG_DrawPic(x2 + 60, y2 + 30, 460, -height, draw_type); // Top half
			CG_DrawPic(x2 + 60, y2 + 30 - 2, 460, height, draw_type); // Bottom half
		}
		else
		{
			x_add = 0;
		}

		// don't display if dead
		if (cg.snap->ps.stats[STAT_HEALTH] >= 0)
		{
			trap->R_SetColor(colorTable[CT_WHITE]);
			CG_DrawPic(prong_left_x + x_add, y2 - 10, 40, 80, cgs.media.weaponProngsOff);
			CG_DrawPic(prong_right_x - x_add, y2 - 10, -40, 80, cgs.media.weaponProngsOff);
		}

		return;
	}
	prong_left_x = x2 + 37;
	prong_right_x = x2 + 544;

	if (!cg.iconHUDActive)
	{
		t = cg.time - cg.iconSelectTime;
		cg.iconHUDPercent = t / 130.0f;

		// Calc how far into opening sequence we are
		if (cg.iconHUDPercent > 1)
		{
			cg.iconHUDActive = qtrue;
			cg.iconHUDPercent = 1;
		}
		else if (cg.iconHUDPercent < 0)
		{
			cg.iconHUDPercent = 0;
		}
	}
	else
	{
		cg.iconHUDPercent = 1;
	}

	trap->R_SetColor(colorTable[CT_WHITE]);
	height = (int)(60.0f * cg.iconHUDPercent);
	CG_DrawPic(x2 + 60, y2 + 30, 460, -height, draw_type); // Top half
	CG_DrawPic(x2 + 60, y2 + 30 - 2, 460, height, draw_type); // Bottom half

	// And now for the prongs
	cgs.media.currentBackground = ICON_WEAPONS;
	const qhandle_t background = prongs_on;

	// Side Prongs
	trap->R_SetColor(colorTable[CT_WHITE]);
	x_add = 8 * cg.iconHUDPercent;
	CG_DrawPic(prong_left_x + x_add, y2 - 10, 40, 80, background);
	CG_DrawPic(prong_right_x - x_add, y2 - 10, -40, 80, background);
}

qboolean CG_WeaponCheck(const int weapon_index)
{
	if (cg.snap->ps.ammo[weaponData[weapon_index].ammoIndex] < weaponData[weapon_index].energyPerShot &&
		cg.snap->ps.ammo[weaponData[weapon_index].ammoIndex] < weaponData[weapon_index].altEnergyPerShot)
	{
		return qfalse;
	}

	return qtrue;
}

/*
===================
CG_DrawWeaponSelect
===================
*/
int CG_LocalWeaponLook(int weapon);
qhandle_t CG_WeaponVariantIcon(const int variant, const int weapon);

// the weapon bar icon and name: an SJE gun's own when the player holds a weapon variant of it, or owns and uses one on
// that weapon (the shop, "wvlooks") (2026-10-31)
static qhandle_t CG_WeaponSelectIcon(const int weapon)
{
	const qhandle_t icon = cg.snap ? CG_WeaponVariantIcon(CG_LocalWeaponLook(weapon), weapon) : 0;
	return icon ? icon : cgs.media.weaponIcons[weapon];
}
static qboolean CG_WeaponSelectable(const int i);

void CG_DrawWeaponSelect(void)
{
	int i = 0;
	int sideLeftIconCnt = 0, sideRightIconCnt = 0;
	int iconCnt = 0;
	const int yOffset = 0;

	if (cg.predictedPlayerState.emplacedIndex)
	{
		//can't cycle when on a weapon
		cg.weaponSelectTime = 0;
	}

	if (cg.weaponSelectTime + WEAPON_SELECT_TIME < cg.time) // Time is up for the HUD to display
	{
		return;
	}

	// don't display if dead
	if (cg.predictedPlayerState.stats[STAT_HEALTH] <= 0)
	{
		return;
	}

	if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING) && g_saberLockCinematicCamera.integer)
	{
		return;
	}

	// showing weapon select clears pickup item display, but not the blend blob
	cg.itemPickupTime = 0;

	// count the number of weapons owned
	int count = 0;

	if (!CG_WeaponSelectable(cg.weaponSelect) &&
		(cg.weaponSelect == WP_THERMAL || cg.weaponSelect == WP_TRIP_MINE))
	{
		//display this weapon that we don't actually "have" as un highlighted until it's deselected
		//since it's selected we must increase the count to display the proper number of valid selectable weapons
		count++;
	}

	for (i = 1; i < WP_NUM_WEAPONS; i++)
	{
		if (BG_HasWeapon(cg.predictedPlayerState.stats, i))
		{
			if (CG_WeaponSelectable(i) ||
				i != WP_THERMAL && i != WP_TRIP_MINE)
			{
				count++;
			}
		}
	}

	if (count == 0) // If no weapons, don't display
	{
		return;
	}

	const int sideMax = 3; // Max number of icons on the side

	// Calculate how many icons will appear to either side of the center one
	const int holdCount = count - 1; // -1 for the center icon
	if (holdCount == 0) // No icons to either side
	{
		sideLeftIconCnt = 0;
		sideRightIconCnt = 0;
	}
	else if (count > 2 * sideMax) // Go to the max on each side
	{
		sideLeftIconCnt = sideMax;
		sideRightIconCnt = sideMax;
	}
	else // Less than max, so do the calc
	{
		sideLeftIconCnt = holdCount / 2;
		sideRightIconCnt = holdCount - sideLeftIconCnt;
	}

	if (cg.weaponSelect == WP_CONCUSSION)
	{
		i = WP_FLECHETTE;
	}
	else
	{
		i = cg.weaponSelect - 1;
	}
	if (i < 1)
	{
		i = LAST_USEABLE_WEAPON;
	}

	const int smallIconSize = 22;
	const int bigIconSize = 45;
	const int pad = 12;

	const int x = 320;
	const int y = 410;

	// Left side ICONS
	trap->R_SetColor(colorTable[CT_WHITE]);
	// Work backwards from current icon
	int holdX = x - (bigIconSize / 2 + pad + smallIconSize);
	//	height = smallIconSize * 1;//cg.iconHUDPercent;
	qboolean drew_conc = qfalse;

	for (iconCnt = 1; iconCnt < sideLeftIconCnt + 1; i--)
	{
		if (i == WP_CONCUSSION)
		{
			i--;
		}
		else if (i == WP_FLECHETTE && !drew_conc && cg.weaponSelect != WP_CONCUSSION)
		{
			i = WP_CONCUSSION;
		}
		if (i < 1)
		{
			//i = 13;
			//...don't ever do this.
			i = LAST_USEABLE_WEAPON;
		}

		if (!BG_HasWeapon(cg.predictedPlayerState.stats, i)) // Does he have this weapon?
		{
			if (i == WP_CONCUSSION)
			{
				drew_conc = qtrue;
				i = WP_ROCKET_LAUNCHER;
			}
			continue;
		}

		if (!CG_WeaponSelectable(i) &&
			(i == WP_THERMAL || i == WP_TRIP_MINE))
		{
			//Don't show thermal and tripmine when out of them
			continue;
		}

		++iconCnt; // Good icon

		if (cgs.media.weaponIcons[i])
		{
			//	weaponInfo_t	*weaponInfo;
			CG_RegisterWeapon(i);
			//	weaponInfo = &cg_weapons[i];

			trap->R_SetColor(colorTable[CT_WHITE]);
			if (!CG_WeaponCheck(i))
			{
				CG_DrawPic(holdX, y + 10 + yOffset, smallIconSize, smallIconSize, /*weaponInfo->weaponIconNoAmmo*/
					cgs.media.weaponIcons_NA[i]);
			}
			else
			{
				CG_DrawPic(holdX, y + 10 + yOffset, smallIconSize, smallIconSize, /*weaponInfo->weaponIcon*/
					CG_WeaponSelectIcon(i));
			}

			holdX -= smallIconSize + pad;
		}
		if (i == WP_CONCUSSION)
		{
			drew_conc = qtrue;
			i = WP_ROCKET_LAUNCHER;
		}
	}

	// Current Center Icon
	//	height = bigIconSize * cg.iconHUDPercent;
	if (cgs.media.weaponIcons[cg.weaponSelect])
	{
		//	weaponInfo_t	*weaponInfo;
		CG_RegisterWeapon(cg.weaponSelect);
		//	weaponInfo = &cg_weapons[cg.weaponSelect];

		trap->R_SetColor(colorTable[CT_WHITE]);
		if (!CG_WeaponCheck(cg.weaponSelect))
		{
			CG_DrawPic(x - bigIconSize / 2.0f, y - (bigIconSize - smallIconSize) / 2.0f + 10 + yOffset, bigIconSize,
				bigIconSize, cgs.media.weaponIcons_NA[cg.weaponSelect]);
		}
		else
		{
			CG_DrawPic(x - bigIconSize / 2.0f, y - (bigIconSize - smallIconSize) / 2.0f + 10 + yOffset, bigIconSize,
				bigIconSize, CG_WeaponSelectIcon(cg.weaponSelect));
		}
	}

	if (cg.weaponSelect == WP_CONCUSSION)
	{
		i = WP_ROCKET_LAUNCHER;
	}
	else
	{
		i = cg.weaponSelect + 1;
	}
	if (i > LAST_USEABLE_WEAPON)
	{
		i = 1;
	}

	// Right side ICONS
	// Work forwards from current icon
	holdX = x + bigIconSize / 2 + pad;
	//	height = smallIconSize * cg.iconHUDPercent;
	for (iconCnt = 1; iconCnt < sideRightIconCnt + 1; i++)
	{
		if (i == WP_CONCUSSION)
		{
			i++;
		}
		else if (i == WP_ROCKET_LAUNCHER && !drew_conc && cg.weaponSelect != WP_CONCUSSION)
		{
			i = WP_CONCUSSION;
		}
		if (i > LAST_USEABLE_WEAPON)
		{
			i = 1;
		}

		if (!BG_HasWeapon(cg.predictedPlayerState.stats, i)) // Does he have this weapon?
		{
			if (i == WP_CONCUSSION)
			{
				drew_conc = qtrue;
				i = WP_FLECHETTE;
			}
			continue;
		}

		if (!CG_WeaponSelectable(i) &&
			(i == WP_THERMAL || i == WP_TRIP_MINE))
		{
			//Don't show thermal and tripmine when out of them
			continue;
		}

		++iconCnt; // Good icon

		if (cgs.media.weaponIcons[i])
		{
			CG_RegisterWeapon(i);
			// No ammo for this weapon?
			trap->R_SetColor(colorTable[CT_WHITE]);
			if (!CG_WeaponCheck(i))
			{
				CG_DrawPic(holdX, y + 10 + yOffset, smallIconSize, smallIconSize, cgs.media.weaponIcons_NA[i]);
			}
			else
			{
				CG_DrawPic(holdX, y + 10 + yOffset, smallIconSize, smallIconSize, cgs.media.weaponIcons[i]);
			}

			holdX += smallIconSize + pad;
		}
		if (i == WP_CONCUSSION)
		{
			drew_conc = qtrue;
			i = WP_FLECHETTE;
		}
	}

	// draw the selected name
	if (cg_weapons[cg.weaponSelect].item)
	{
		vec4_t text_color = { .875f, .718f, .121f, 1.0f };
		char text[1024] = { 0 };
		char upper_key[1024] = { 0 };

		const weaponVariant_t* wv = cg.snap ? BG_GetWeaponVariant(CG_LocalWeaponLook(cg.weaponSelect), cg.weaponSelect) : NULL;

		strcpy(upper_key, cg_weapons[cg.weaponSelect].item->classname);

		if (wv && wv->displayName[0])
		{
			// an SJE gun: its own name
			CG_DrawProportionalString(320, y + 45 + yOffset, wv->displayName, UI_CENTER | UI_SMALLFONT, text_color);
		}
		else if (trap->SE_GetStringTextString(va("SP_INGAME_%s", Q_strupr(upper_key)), text, sizeof text))
		{
			CG_DrawProportionalString(320, y + 45 + yOffset, text, UI_CENTER | UI_SMALLFONT, text_color);
		}
		else
		{
			CG_DrawProportionalString(320, y + 45 + yOffset, cg_weapons[cg.weaponSelect].item->classname,
				UI_CENTER | UI_SMALLFONT, text_color);
		}
	}

	trap->R_SetColor(NULL);
}

/*
===============
CG_WeaponSelectable
===============
*/
static qboolean CG_WeaponSelectable(const int i)
{
	if (!i)
	{
		return qfalse;
	}

	if (cg.predictedPlayerState.ammo[weaponData[i].ammoIndex] < weaponData[i].energyPerShot &&
		cg.predictedPlayerState.ammo[weaponData[i].ammoIndex] < weaponData[i].altEnergyPerShot)
	{
		return qfalse;
	}

	if (i == WP_DET_PACK && cg.predictedPlayerState.ammo[weaponData[i].ammoIndex] < 1 &&
		!cg.predictedPlayerState.hasDetPackPlanted)
	{
		return qfalse;
	}

	if (!(BG_HasWeapon(cg.predictedPlayerState.stats, i)))
	{
		return qfalse;
	}

	return qtrue;
}

static qboolean IsCyclingReloadableGun(const int weap)
{
	switch (weap)
	{
	case WP_BRYAR_OLD:
	case WP_BLASTER:
	case WP_DISRUPTOR:
	case WP_BOWCASTER:
	case WP_REPEATER:
	case WP_Z6_ROTARY_CANNON:
	case WP_DEMP2:
	case WP_FLECHETTE:
	case WP_ROCKET_LAUNCHER:
	case WP_CONCUSSION:
	case WP_BRYAR_PISTOL:
		return qtrue;
	default:;
	}
	return qfalse;
}

static void CG_CycleWeaponFail(void)
{
	// Only run for reloadable guns
	if (!IsCyclingReloadableGun(cg.snap->ps.weapon))
		return;

	// Play a local fail sound
	trap->S_StartLocalSound(
		trap->S_RegisterSound("sound/weapons/reloadfail.mp3"),
		CHAN_LOCAL
	);
}
qboolean CG_MDWheel_SwitchRing(void);

/*
===============
CG_NextWeapon_f
===============
*/
void CG_NextWeapon_f(void)
{
	int i = 0;
	const int original = cg.weaponSelect;

	if (CG_MDWheel_SwitchRing())
	{
		return; // the mouse wheel switches the wheel's rings while it is open (MD9 2026-12-10)
	}
	if (!cg.snap)
	{
		return;
	}

	if (cg.snap->ps.pm_flags & PMF_FOLLOW)
	{
		return;
	}

	if (cg.predictedPlayerState.pm_type == PM_SPECTATOR)
	{
		return;
	}

	if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK)
	{
		return;
	}

	if (cg.snap->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_TWELVE)
	{
		clientInfo_t* ci = &cgs.clientinfo[cg.snap->ps.clientNum];

		if (ci->botSkill == -1)   // real human player
		{
			CG_CycleWeaponFail();
		}
		return;
	}

	if (cg.snap->ps.emplacedIndex)
	{
		return;
	}

	if (cg.snap->ps.pm_flags & PMF_STUCK_TO_WALL)
	{
		return;
	}

	cg.weaponSelectTime = cg.time;

	for (i = 0; i < WP_NUM_WEAPONS; i++)
	{
		if (cg.weaponSelect == WP_FLECHETTE)
		{
			cg.weaponSelect = WP_CONCUSSION;
		}
		else if (cg.weaponSelect == WP_CONCUSSION)
		{
			cg.weaponSelect = WP_ROCKET_LAUNCHER;
		}
		else if (cg.weaponSelect == WP_DET_PACK)
		{
			cg.weaponSelect = WP_CONCUSSION + 1; // the weapons after the concussion (droideka, Z-6, noghri stick, bryar old); the concussion was visited after the flechette
		}
		else
		{
			cg.weaponSelect++;
		}
		if (cg.weaponSelect == WP_NUM_WEAPONS)
		{
			cg.weaponSelect = 0;
		}
		if (CG_WeaponSelectable(cg.weaponSelect))
		{
			break;
		}
	}
	if (i == WP_NUM_WEAPONS)
	{
		cg.weaponSelect = original;
	}
	else
	{
		trap->S_MuteSound(cg.snap->ps.clientNum, CHAN_WEAPON);
	}
}

/*
===============
CG_PrevWeapon_f
===============
*/
void CG_PrevWeapon_f(void)
{
	int i = 0;
	const int original = cg.weaponSelect;

	if (CG_MDWheel_SwitchRing())
	{
		return; // the mouse wheel switches the wheel's rings while it is open (MD9 2026-12-10)
	}
	if (!cg.snap)
	{
		return;
	}

	if (cg.snap->ps.pm_flags & PMF_FOLLOW)
	{
		return;
	}

	if (cg.predictedPlayerState.pm_type == PM_SPECTATOR)
	{
		return;
	}

	if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK)
	{
		return;
	}

	if (cg.snap->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_TWELVE)
	{
		clientInfo_t* ci = &cgs.clientinfo[cg.snap->ps.clientNum];

		if (ci->botSkill == -1)   // real human player
		{
			CG_CycleWeaponFail();
		}
		return;
	}

	if (cg.snap->ps.emplacedIndex)
	{
		return;
	}

	if (cg.snap->ps.pm_flags & PMF_STUCK_TO_WALL)
	{
		return;
	}

	cg.weaponSelectTime = cg.time;

	for (i = 0; i < WP_NUM_WEAPONS; i++)
	{
		if (cg.weaponSelect == WP_ROCKET_LAUNCHER)
		{
			cg.weaponSelect = WP_CONCUSSION;
		}
		else if (cg.weaponSelect == WP_CONCUSSION)
		{
			cg.weaponSelect = WP_FLECHETTE;
		}
		else if (cg.weaponSelect == WP_CONCUSSION + 1) // back over the concussion (visited before the flechette)
		{
			cg.weaponSelect = WP_DET_PACK;
		}
		else
		{
			cg.weaponSelect--;
		}
		if (cg.weaponSelect == -1)
		{
			cg.weaponSelect = WP_NUM_WEAPONS - 1;
		}
		if (CG_WeaponSelectable(cg.weaponSelect))
		{
			break;
		}
	}
	if (i == WP_NUM_WEAPONS)
	{
		cg.weaponSelect = original;
	}
	else
	{
		trap->S_MuteSound(cg.snap->ps.clientNum, CHAN_WEAPON);
	}
}

/*
===============
CG_Weapon_f
===============
*/
void CG_Weapon_f(void)
{
	if (!cg.snap)
	{
		return;
	}
	if (cg.snap->ps.pm_flags & PMF_FOLLOW)
	{
		return;
	}

	if (cg.snap->ps.emplacedIndex)
	{
		return;
	}

	if (cg.snap->ps.weapon == WP_BRYAR_OLD)
	{
#endif
		return;
	}

	if (cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK)
	{
		return;
	}

#ifdef SP_GAME
	if (g_entities[0].client && g_entities[0].client->NPC_class == CLASS_ATST)
	{
		CG_ToggleATSTWeapon();
		return;
	}

	if (g_entities[0].client && g_entities[0].client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_TWELVE)
	{
		NPC_SetAnim(cg_entities[0].gent, SETANIM_TORSO, BOTH_RELOADFAIL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		G_SoundOnEnt(cg_entities[0].gent, CHAN_WEAPON, "sound/weapons/reloadfail.mp3");
		G_SoundOnEnt(cg_entities[0].gent, CHAN_VOICE_ATTEN, "*pain25.wav");
		G_Damage(cg_entities[0].gent, nullptr, nullptr, nullptr, cg_entities[0].gent->currentOrigin, 2, DAMAGE_NO_ARMOR, MOD_LAVA);
		cg_entities[0].gent->reloadTime = level.time + fire_deley_time();
		return;
	}

	if (cg.snap->ps.eFlags & EF_FORCE_GRIPPED)
	{
		// can't do any sort of weapon switching when being gripped
		return;
	}

	if (cg.snap->ps.eFlags & EF_FORCE_GRASPED)
	{
		// can't do any sort of weapon switching when being gripped
		return;
	}

	if (cg.snap->ps.eFlags & EF_FORCE_DRAINED)
	{
		// can't do any sort of weapon switching when being drained
		return;
	}

	if (cg.snap->ps.viewEntity)
	{
		// yeah, probably need a better check here
		if (g_entities[cg.snap->ps.viewEntity].client && (g_entities[cg.snap->ps.viewEntity].client->NPC_class ==
			CLASS_R5D2
			|| g_entities[cg.snap->ps.viewEntity].client->NPC_class == CLASS_R2D2
			|| g_entities[cg.snap->ps.viewEntity].client->NPC_class == CLASS_MOUSE))
		{
			return;
		}
	}

	int num = atoi(CG_Argv(1));

	if (num < WP_NONE || num >= WP_NUM_WEAPONS)
	{
		return;
	}

	if (num == WP_SABER)
	{
		//lightsaber
		if (!(cg.snap->ps.stats[STAT_WEAPONS] & 1 << num))
		{
			//don't have saber, try melee
			num = WP_MELEE;
		}
		else if (num == cg.snap->ps.weapon)
		{
			//already have it up, let's try to toggle it
			if (!in_camera && !(cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK))
			{
				//player can't activate/deactivate saber when in a cinematic
				//can't toggle it if not holding it and not controlling it or dead
				if (cg.predictedPlayerState.stats[STAT_HEALTH] > 0
					&& (!cg_entities[0].gent->client->ps.saberInFlight ||
						g_entities[cg_entities[0].gent->client->ps.saberEntityNum].s.pos.trType == TR_LINEAR))
				{
					//it's either in-hand or it's under telekinetic control
					if (cg_entities[0].gent->client->ps.SaberActive())
					{
						//a saber is on
						if (cg_entities[0].gent->client->ps.dualSabers
							&& cg_entities[0].gent->client->ps.saber[1].Active())
						{
							//2nd saber is on, turn it off, too
							if (G_IsRidingVehicle(cg_entities[0].gent))
							{
								//PM_WeaponOkOnVehicle
								CG_RegisterWeapon(WP_NONE);
								G_SetWeapon(&g_entities[0], WP_NONE);
							}
							else
							{
								CG_RegisterWeapon(WP_MELEE);
								G_SetWeapon(&g_entities[0], WP_MELEE);
							}
						}
						if (G_IsRidingVehicle(cg_entities[0].gent))
						{
							//PM_WeaponOkOnVehicle
							CG_RegisterWeapon(WP_NONE);
							G_SetWeapon(&g_entities[0], WP_NONE);
							num = WP_NONE;
						}
						else
						{
							CG_RegisterWeapon(WP_MELEE);
							G_SetWeapon(&g_entities[0], WP_MELEE);
							num = WP_MELEE;
						}
						if (cg_entities[0].gent->client->ps.saberInFlight)
						{
							//play it on the saber
							cgi_S_UpdateEntityPosition(cg_entities[0].gent->client->ps.saberEntityNum,
								g_entities[cg_entities[0].gent->client->ps.saberEntityNum].
								currentOrigin);
							cgi_S_StartSound(nullptr, cg_entities[0].gent->client->ps.saberEntityNum, CHAN_AUTO,
								cgs.sound_precache[cg_entities[0].gent->client->ps.saber[0].soundOff]);
						}
						else
						{
							cgi_S_StartSound(nullptr, cg.snap->ps.clientNum, CHAN_AUTO,
								cgs.sound_precache[cg_entities[0].gent->client->ps.saber[0].soundOff]);
						}
					}
					else
					{
						//turn them both on
						cg_entities[0].gent->client->ps.SaberActivate();
						//if we'd holstered the second saber, best make sure it's in the left hand!
						if (cg_entities[0].gent->client->ps.dualSabers)
						{
							G_RemoveHolsterModels(cg_entities[0].gent);
							WP_SaberAddG2SaberModels(cg_entities[0].gent, qtrue);
						}
					}
				}
			}
		}
	}
	else if (num >= WP_THERMAL && num <= WP_DET_PACK) // these weapons cycle
	{
#else
	if (cg.snap->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_TWELVE)
	{
		return;
	}

	if (cg.snap->ps.pm_flags & PMF_STUCK_TO_WALL)
	{
		return;
	}

	int num = atoi(CG_Argv(1));

	if (num < 1 || num > LAST_USEABLE_WEAPON)
	{
		return;
	}

	if (num == 1 && cg.snap->ps.weapon == WP_SABER
		&& !(cg.predictedPlayerState.ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK))
	{
		if (cg.snap->ps.weaponTime < 1)
		{
			// SP: while any blade is on, the saber key takes the fists - also with only one of two sabers lit, or one of
			// a staff's blades (saberHolstered 1; here that turned the other blade off as well). All off: both on.
			if (cg.snap->ps.saberHolstered != 2 && CG_WeaponSelectable(WP_MELEE))
			{
				num = WP_MELEE;

				cg.weaponSelectTime = cg.time;

				if (cg.weaponSelect != num)
				{
					trap->S_MuteSound(cg.snap->ps.clientNum, CHAN_WEAPON);
				}

				cg.weaponSelect = num;
			}
			else
			{
				trap->SendConsoleCommand("sv_saberswitch\n");
			}
		}
		return;
	}

	//rww - hack to make weapon numbers same as single player
	if (num > WP_STUN_BATON)
	{
		//num++;
		num += 2; //I suppose this is getting kind of crazy, what with the wp_melee in there too now.
	}
	else
	{
		if (BG_HasWeapon(cg.snap->ps.stats, WP_SABER))
		{
			num = WP_SABER;
		}
		else
		{
			num = WP_MELEE;
		}
	}

	if (num > LAST_USEABLE_WEAPON + 1)
	{
		//other weapons are off limits due to not actually being weapon weapons
		return;
	}

	if (num >= WP_THERMAL && num <= WP_DET_PACK)
	{
#endif
		int weap = 0, i = 0;

		if (cg.snap->ps.weapon >= WP_THERMAL && cg.snap->ps.weapon <= WP_DET_PACK)
		{
			// already in cycle range so start with next cycle item
			weap = cg.snap->ps.weapon + 1;
		}
		else
		{
			// not in cycle range, so start with thermal detonator
			weap = WP_THERMAL;
		}

		// prevent an endless loop
		while (i <= 4)
		{
			if (weap > WP_DET_PACK)
			{
				weap = WP_THERMAL;
			}

#ifdef SP_GAME
			if (cg.snap->ps.ammo[weaponData[weap].ammoIndex] > 0 || weap == WP_DET_PACK)
			{
				if (CG_WeaponSelectable(weap, cg.snap->ps.weapon, qfalse))
				{
					num = weap;
					break;
				}
			}

			weap++;
			i++;
		}
	}
	else if (num == WP_BLASTER_PISTOL || num == WP_BRYAR_PISTOL)
	{
		int i = 0;

		int weap = cg.snap->ps.weapon;

		while (i < 2)
		{
			if (weap == WP_BLASTER_PISTOL)
			{
				weap = WP_BRYAR_PISTOL;
			}
			else if (weap == WP_BRYAR_PISTOL)
			{
				weap = WP_BLASTER_PISTOL;
			}
			else
			{
				weap = num;
			}

			if (cg.snap->ps.ammo[weaponData[weap].ammoIndex] > 0)
			{
				if (CG_WeaponSelectable(weap, cg.snap->ps.weapon, qfalse))
				{
					num = weap;
					break;
				}
			}
			i++;
		}
	}

	if (!CG_WeaponSelectable(num, cg.snap->ps.weapon, qfalse))
	{
		return;
	}

	SetWeaponSelectTime();
	cg.weaponSelect = num;
}

/*
===================
CG_OutOfAmmoChange

The current weapon has just run out of ammo
===================
*/
void CG_OutOfAmmoChange()
{
	int i = 0;

	if (cg.weaponSelectTime + 200 > cg.time)
		return;

	if (g_entities[0].client && g_entities[0].client->NPC_class == CLASS_ATST)
	{
		CG_ToggleATSTWeapon();
		return;
	}

	const int original = cg.weaponSelect;

	for (i = WP_ROCKET_LAUNCHER; i > 0; i--)
	{
		// We don't want the emplaced, melee, or explosive devices here
		if (original != i && CG_WeaponSelectable(i, original, qfalse))
		{
			SetWeaponSelectTime();
			cg.weaponSelect = i;
			break;
		}
	}

	if (cg_autoswitch.integer != 1)
	{
		// didn't have that, so try these. Start with thermal...
		for (i = WP_THERMAL; i <= WP_DET_PACK; i++)
		{
			// We don't want the emplaced, or melee here
			if (original != i && CG_WeaponSelectable(i, original, qfalse))
			{
				if (i == WP_DET_PACK && cg.snap->ps.ammo[weaponData[i].ammoIndex] <= 0)
				{
					// crap, no point in switching to this
				}
				else
				{
					SetWeaponSelectTime();
					cg.weaponSelect = i;
					break;
				}
			}
		}
	}

	// try stun baton as a last ditch effort
	if (CG_WeaponSelectable(WP_MELEE, original, qfalse))
	{
		SetWeaponSelectTime();
		cg.weaponSelect = WP_MELEE;
	}
}

/*
===================================================================================================

WEAPON EVENTS

===================================================================================================
*/

/*
================
CG_FireWeapon

Caused by an EV_FIRE_WEAPON event
================
*/
extern qboolean PM_WeponRestAnim(int anim);
extern qboolean PM_RunningAnim(int anim);

// ---------------------------------------------------------------------------------------------------------------
// Weapon variants (2026-10-31, DH: every gunner NPC its own gun, the SJE guns; see weapons.h). The game puts the
// variant's gun model in the hand (G_CreateG2AttachedWeaponModel); here: sounds, muzzle flash, shot, impacts and the
// HUD icon. Effects are played by name (the FX scheduler registers them), sounds and models are cached here.
// ---------------------------------------------------------------------------------------------------------------
typedef struct cgWeaponVariantSP_s
{
	qboolean registered;
	qhandle_t icon;
	sfxHandle_t sounds[2][MAX_WEAPON_VARIANT_SOUNDS];
	int numSounds[2];
	qhandle_t shotModel[2];
	sfxHandle_t shotSound[2];
	// the effects, registered with the rest (the by-name PlayEffect never registers: unregistered ones played nothing,
	// so an SJE gun had no shot and no impact in SP); 0 = the file is missing, the stock effect plays instead
	int muzzleFx[2];
	int shotFx[2];
	int missFx[2];
	int hitFx[2];
	// first person (2026-11-16): the gun's own view model, 0 = the base weapon's
	qboolean viewRegistered; // only on first use: all 80 guns' view models (up to 6 md3s each) would fill the renderer's model table
	qhandle_t viewModel;
	qhandle_t viewHands;
	qhandle_t viewBarrels[4];
	int numViewBarrels;
	qhandle_t viewSkinMain; // ammo counter skins (2026-11-16)
	qhandle_t viewDigitSkin[3];
	int numViewDigits;
} cgWeaponVariantSP_t;

static cgWeaponVariantSP_t cg_weaponVariants[MAX_WEAPON_VARIANTS];

// map load / vid_restart (with the cg_weapons reset): model handles from the last level are not valid any more
void CG_ClearWeaponVariantMedia()
{
	memset(cg_weaponVariants, 0, sizeof cg_weaponVariants);
}

// the view model files: <name>.md3, <name>_hand.md3 (the tags), <name>_barrel.md3 .. _barrel4.md3 (arms, moving parts)
static void CG_RegisterWeaponVariantView(cgWeaponVariantSP_t* cwv, const weaponVariant_t* wv)
{
	char stem[MAX_QPATH] = {};

	if (!wv->viewModel[0])
	{
		return;
	}
	COM_StripExtension(wv->viewModel, stem, sizeof stem);
	cwv->viewModel = cgi_R_RegisterModel(wv->viewModel);
	cwv->viewHands = cgi_R_RegisterModel(va("%s_hand.md3", stem));
	if (!cwv->viewModel || !cwv->viewHands)
	{
		Com_Printf(S_COLOR_YELLOW "WARNING: weapon variant %s: can't load view model %s\n", wv->name, wv->viewModel);
		cwv->viewModel = cwv->viewHands = 0;
		return;
	}
	for (int i = 0; i < 4; i++)
	{
		const qhandle_t barrel = cgi_R_RegisterModel(i ? va("%s_barrel%d.md3", stem, i + 1) : va("%s_barrel.md3", stem));
		if (!barrel)
		{
			break;
		}
		cwv->viewBarrels[cwv->numViewBarrels++] = barrel;
	}
	if (wv->viewDigits > 0)
	{
		cwv->viewSkinMain = cgi_R_RegisterSkin(va("%s_claude_main.skin", stem));
		for (int d = 0; d < wv->viewDigits && d < 3 && cwv->viewSkinMain; d++)
		{
			cwv->viewDigitSkin[d] = cgi_R_RegisterSkin(va("%s_claude_d%d.skin", stem, d + 1));
			cwv->numViewDigits = d + 1;
		}
	}
}

// Ammo counters (2026-11-16, after JKG jkg_wpindicators.cpp, without its renderer call): the gun is drawn with a skin
// that hides its counter digits and every animated texture on it held at frame 0 (the fire mode screen); each digit
// is then drawn again on its own (a skin with only that digit) with RF_SETANIMINDEX / skinNum = the digit's frame:
// 0-9, 10 = blank (leading zeros), 11 = the reload sign
static void CG_AddViewWeaponCounter(refEntity_t* gun, const cgWeaponVariantSP_t* cwv, const int ammo, const qboolean reloading)
{
#else
			if (CG_WeaponSelectable(weap))
			{
				num = weap;
				break;
			}

			weap++;
			i++;
		}
	}

	if (!CG_WeaponSelectable(num))
	{
		return;
	}

	cg.weaponSelectTime = cg.time;

	if (!(BG_HasWeapon(cg.snap->ps.stats, num)))
	{
		if (num == WP_SABER)
		{
			//don't have saber, try melee on the same slot
			num = WP_MELEE;

			if (!(BG_HasWeapon(cg.snap->ps.stats, num)))
			{
				return;
			}
		}
		else
		{
			return; // don't have the weapon
		}
	}

	if (cg.weaponSelect != num)
	{
		trap->S_MuteSound(cg.snap->ps.clientNum, CHAN_WEAPON);
	}

	cg.weaponSelect = num;
}

//Version of the above which doesn't add +2 to a weapon.  The above can't
//triger WP_MELEE or WP_STUN_BATON.  Derogatory comments go here.
void CG_WeaponClean_f(void)
{
	if (!cg.snap)
	{
		return;
	}
	if (cg.snap->ps.pm_flags & PMF_FOLLOW)
	{
		return;
	}

	if (cg.snap->ps.emplacedIndex)
	{
		return;
	}

	int num = atoi(CG_Argv(1));

	if (num < 1 || num > LAST_USEABLE_WEAPON)
	{
		return;
	}

	if (cg.snap->ps.pm_flags & PMF_STUCK_TO_WALL)
	{
		return;
	}

	if (num == 1 && cg.snap->ps.weapon == WP_SABER)
	{
		if (cg.snap->ps.weaponTime < 1)
		{
			trap->SendConsoleCommand("sv_saberswitch\n");
		}
		return;
	}

	if (num == WP_STUN_BATON)
	{
		if (BG_HasWeapon(cg.snap->ps.stats, WP_SABER))
		{
			num = WP_SABER;
		}
		else
		{
			num = WP_MELEE;
		}
	}

	if (num > LAST_USEABLE_WEAPON + 1)
	{
		//other weapons are off limits due to not actually being weapon weapons
		return;
	}

	if (num >= WP_THERMAL && num <= WP_DET_PACK)
	{
		int weap = 0, i = 0;

		if (cg.snap->ps.weapon >= WP_THERMAL &&
			cg.snap->ps.weapon <= WP_DET_PACK)
		{
			// already in cycle range so start with next cycle item
			weap = cg.snap->ps.weapon + 1;
		}
		else
		{
			// not in cycle range, so start with thermal detonator
			weap = WP_THERMAL;
		}

		// prevent an endless loop
		while (i <= 4)
		{
			if (weap > WP_DET_PACK)
			{
				weap = WP_THERMAL;
			}

			if (CG_WeaponSelectable(weap))
			{
				num = weap;
				break;
			}

			weap++;
			i++;
		}
	}

	if (!CG_WeaponSelectable(num))
	{
		return;
	}

	cg.weaponSelectTime = cg.time;

	if (!(BG_HasWeapon(cg.snap->ps.stats, num)))
	{
		if (num == WP_SABER)
		{
			//don't have saber, try melee on the same slot
			num = WP_MELEE;

			if (!(BG_HasWeapon(cg.snap->ps.stats, num)))
			{
				return;
			}
		}
		else
		{
			return; // don't have the weapon
		}
	}

	if (cg.weaponSelect != num)
	{
		trap->S_MuteSound(cg.snap->ps.clientNum, CHAN_WEAPON);
	}

	cg.weaponSelect = num;
}

/*
===================
CG_OutOfAmmoChange

The current weapon has just run out of ammo
===================
*/
void CG_OutOfAmmoChange(const int old_weapon)
{
	cg.weaponSelectTime = cg.time;

	for (int i = LAST_USEABLE_WEAPON; i > 0; i--) //We don't want the emplaced or turret
	{
		if (CG_WeaponSelectable(i))
		{
			if (cg_autoSwitch.integer != 1 || i != WP_TRIP_MINE && i != WP_DET_PACK && i != WP_THERMAL && i !=
				WP_ROCKET_LAUNCHER)
			{
				if (i != old_weapon)
				{
					//don't even do anything if we're just selecting the weapon we already have/had
					cg.weaponSelect = i;
					break;
				}
			}
		}
	}

	trap->S_MuteSound(cg.snap->ps.clientNum, CHAN_WEAPON);
}

// Ammo counters (2026-11-16, after JKG jkg_wpindicators.cpp, without its renderer call): the gun is drawn with a skin
// that hides its counter digits and every animated texture on it held at frame 0 (the fire mode screen); each digit
// is then drawn again on its own (a skin with only that digit) with RF_SETANIMINDEX / skinNum = the digit's frame:
// 0-9, 10 = blank (leading zeros), 11 = the reload sign
static void CG_AddViewWeaponCounter(refEntity_t* gun, const cgWeaponVariant_t* cwv, const int ammo, const qboolean reloading)
{
#endif
	// a gun with fewer digits shows its top number while the pool holds more (SJE guns draw from the ammo pool)
	const int top = cwv->numViewDigits >= 3 ? 999 : cwv->numViewDigits == 2 ? 99 : 9;
	int frames[3] = { 0 }, d = 0, n = ammo < 0 ? 0 : ammo > top ? top : ammo;

	frames[0] = n % 10;
	frames[1] = n >= 10 ? n / 10 % 10 : 10;
	frames[2] = n >= 100 ? n / 100 : 10;
	for (d = 0; d < cwv->numViewDigits; d++)
	{
		refEntity_t digit = *gun;

		if (!cwv->viewDigitSkin[d])
		{
			continue;
		}
		digit.customSkin = cwv->viewDigitSkin[d];
		digit.renderfx |= RF_SETANIMINDEX;
		digit.skinNum = reloading ? 11 : frames[d];
		cgi_R_AddRefEntityToScene(&digit);
	}
}

#ifdef SP_GAME
static const cgWeaponVariantSP_t* CG_WeaponVariantMedia(const int variant, const int weapon, const weaponVariant_t** wv_out)
{
	const weaponVariant_t* wv = BG_GetWeaponVariant(variant, weapon);

	if (!wv)
	{
		return nullptr;
	}
	cgWeaponVariantSP_t* cwv = &cg_weaponVariants[variant];
	if (!cwv->registered)
	{
		memset(cwv, 0, sizeof * cwv);
		cwv->registered = qtrue;
		cwv->icon = wv->icon[0] ? cgi_R_RegisterShaderNoMip(wv->icon) : 0;
		for (int f = 0; f < 2; f++)
		{
			for (int i = 0; i < wv->fire[f].numSounds; i++)
			{
				const sfxHandle_t sfx = cgi_S_RegisterSound(wv->fire[f].sound[i]);
				if (sfx)
				{
					cwv->sounds[f][cwv->numSounds[f]++] = sfx;
				}
			}
			cwv->shotModel[f] = wv->fire[f].shotModel[0] ? cgi_R_RegisterModel(wv->fire[f].shotModel) : 0;
			cwv->shotSound[f] = wv->fire[f].shotSound[0] ? cgi_S_RegisterSound(wv->fire[f].shotSound) : 0;
			cwv->muzzleFx[f] = wv->fire[f].muzzleFx[0] ? theFxScheduler.RegisterEffect(wv->fire[f].muzzleFx) : 0;
			cwv->shotFx[f] = wv->fire[f].shotFx[0] ? theFxScheduler.RegisterEffect(wv->fire[f].shotFx) : 0;
			cwv->missFx[f] = wv->fire[f].missFx[0] ? theFxScheduler.RegisterEffect(wv->fire[f].missFx) : 0;
			cwv->hitFx[f] = wv->fire[f].hitFx[0] ? theFxScheduler.RegisterEffect(wv->fire[f].hitFx) : 0;
			if (wv->fire[f].muzzleFx[0] && !cwv->muzzleFx[f])
			{
				// (2026-11-26) say so: without it the gun has no muzzle flash
				Com_Printf(S_COLOR_YELLOW "WARNING: weapon variant %s: can't load effect %s\n", wv->name, wv->fire[f].muzzleFx);
			}
			if (wv->fire[f].shotFx[0] && !cwv->shotFx[f])
			{
				Com_Printf(S_COLOR_YELLOW "WARNING: weapon variant %s: can't load effect %s\n", wv->name, wv->fire[f].shotFx);
			}
		}
	}
	if (wv_out)
	{
		*wv_out = wv;
	}
	return cwv;
}

// First person (2026-11-16, DH: the SJE guns' own first-person models, from Jedi Knight Galaxies): the view model of
// the variant the player holds. qfalse = none (stock gun, no view model in the file, or cg_variantViewModels 0).
static const cgWeaponVariantSP_t* cg_viewCounter; // the gun in first person this frame (its ammo counter)

qboolean CG_WeaponVariantView(const playerState_t* ps, qhandle_t* gun, qhandle_t* hands, const qhandle_t** barrels,
	int* num_barrels, vec3_t gun_pos)
{
	cg_viewCounter = nullptr;
	const weaponVariant_t* wv = nullptr;

	if (!cg_variantViewModels.integer || !ps || ps->clientNum < 0 || ps->clientNum >= MAX_GENTITIES)
	{
		return qfalse;
	}
	// the snapshot's playerState doesn't carry weaponVariant (not a network field): read it from the entity
	const gentity_t* holder = &g_entities[ps->clientNum];
	if (!holder->client)
	{
		return qfalse;
	}
	cgWeaponVariantSP_t* cwv = const_cast<cgWeaponVariantSP_t*>(CG_WeaponVariantMedia(holder->client->ps.weaponVariant, ps->weapon, &wv));
	if (cwv && wv && !cwv->viewRegistered)
	{
		cwv->viewRegistered = qtrue;
		CG_RegisterWeaponVariantView(cwv, wv);
	}
	if (!cwv || !cwv->viewModel || !wv)
	{
		return qfalse;
	}
	*gun = cwv->viewModel;
	*hands = cwv->viewHands;
	*barrels = cwv->viewBarrels;
	*num_barrels = cwv->numViewBarrels;
	VectorCopy(wv->gunPosition, gun_pos);
	cg_viewCounter = cwv->numViewDigits && cg_gunCounters.integer ? cwv : nullptr;
	return qtrue;
}

// CG_AddViewWeapon: the gun (this frame's variant view) with its ammo counter
void CG_AddViewWeaponWithCounter(refEntity_t* gun, const playerState_t* ps)
{
	if (!cg_viewCounter)
	{
		cgi_R_AddRefEntityToScene(gun);
		return;
	}
	const weaponData_t* w = &weaponData[ps->weapon];
	const int per_shot = w->energyPerShot > 0 ? w->energyPerShot : 1;
	const int ammo = w->ammoIndex >= 0 && w->ammoIndex < AMMO_MAX ? ps->ammo[w->ammoIndex] / per_shot : 0;
	gun->customSkin = cg_viewCounter->viewSkinMain;
	gun->renderfx |= RF_SETANIMINDEX;
	gun->skinNum = 0;
	cgi_R_AddRefEntityToScene(gun);
	CG_AddViewWeaponCounter(gun, cg_viewCounter, ammo, ps->weaponstate == WEAPON_RELOADING ? qtrue : qfalse);
}

// ---------------------------------------------------------------------------------------------------------------
// Map load (2026-11-01, DH: the new guns' effects stuttered the first time they played, worst in rend2): register
// every weapon variant's effects, sounds, icon and models while the map loads instead of on first use.
// cg_precacheWeaponVariants 0 = the old way (each variant loads the first time someone holds or fires it).
// ---------------------------------------------------------------------------------------------------------------
void CG_PrecacheWeaponVariants()
{
	if (!cg_precacheWeaponVariants.integer)
	{
		return;
	}
	for (int v = 1; v < bgNumWeaponVariants; v++)
	{
		const weaponVariant_t* wv = &bgWeaponVariants[v];
		if (!CG_WeaponVariantMedia(v, wv->baseWeapon, nullptr))
		{
			continue;
		}
		if (wv->worldModel[0])
		{
			cgi_R_RegisterModel(wv->worldModel); // the game puts it in the hand (G_CreateG2AttachedWeaponModel)
		}
		CG_RegisterWeapon(wv->baseWeapon); // the base weapon's own media (trails, sounds the variant lacks)
	}
	// the grenade status effects the game plays by name (G_GrenadeBlast / G_GrenadeClientThink)
	static const char* const grenade_fx[] = {
		"thermal/explosion", "thermal/shockwave", "cryoban/explosion", "cryoban/stuck", "flash/faceflash",
		"smoke/smokegrenade", "player/fire", "player/poison", "force/heal", "explosives/burnmedium_fire"
	};
	for (const char* const fx : grenade_fx)
	{
		theFxScheduler.RegisterEffect(fx);
	}
}

const char* CG_WeaponVariantMuzzleFx(const entityState_t* es, const qboolean alt_fire)
{
	const weaponVariant_t* wv = nullptr;
	const cgWeaponVariantSP_t* cwv = CG_WeaponVariantMedia(es->weaponVariant, es->weapon, &wv); // registers its effects
	const int f = alt_fire ? 1 : 0;

	if (!cwv)
	{
		return nullptr; // not an SJE gun: the stock muzzle flash
	}
	if (!cwv->muzzleFx[f])
	{
		// 2026-11-26: in SP the stock gun's fire sound is part of its muzzle flash effect (blaster/muzzle_flash.efx), so
		// falling back to the stock flash played the stock gun's sound over this gun's own (CG_WeaponVariantFireSound).
		// A gun with its own fire sound gets no flash instead ("" = none); one without keeps the stock flash and sound.
		return cwv->numSounds[f] > 0 ? "" : nullptr;
	}
	return wv->fire[f].muzzleFx;
}

void CG_WeaponVariantFireSound(const centity_t* cent, const qboolean alt_fire)
{
	const cgWeaponVariantSP_t* cwv = CG_WeaponVariantMedia(cent->currentState.weaponVariant, cent->currentState.weapon, nullptr);
	const int f = alt_fire ? 1 : 0;

	if (cwv && cwv->numSounds[f] > 0)
	{
		cgi_S_StartSound(nullptr, cent->currentState.number, CHAN_WEAPON, cwv->sounds[f][rand() % cwv->numSounds[f]]);
	}
}
#else
static void CG_RegisterWeaponVariant(const int variant);

// ---------------------------------------------------------------------------------------------------------------
// Map load (2026-11-01, DH: the new guns' effects stuttered the first time they played, worst in rend2): register
// every weapon variant's models, effects, sounds and icon while the map loads instead of on first use.
// cg_precacheWeaponVariants 0 = the old way (each variant loads the first time someone holds or fires it).
// ---------------------------------------------------------------------------------------------------------------
void CG_PrecacheWeaponVariants(void)
{
	// the grenade status effects the game plays by name (G_GrenadeBlast / G_GrenadeClientThink)
	static const char* const grenade_fx[] = {
		"thermal/explosion", "thermal/shockwave", "cryoban/explosion", "cryoban/stuck", "flash/faceflash",
		"smoke/smokegrenade", "player/fire", "player/poison", "force/heal", "explosives/burnmedium_fire"
	};
	int v = 0, i = 0;

	if (!cg_precacheWeaponVariants.integer)
	{
		return;
	}
	for (v = 1; v < bgNumWeaponVariants; v++)
	{
		if (BG_GetWeaponVariant(v, bgWeaponVariants[v].baseWeapon))
		{
			CG_RegisterWeaponVariant(v);
		}
	}
	for (i = 0; i < (int)ARRAY_LEN(grenade_fx); i++)
	{
		trap->FX_RegisterEffect(grenade_fx[i]);
	}
}
static qboolean CG_WeaponVariantFireSound(const entityState_t* es, qboolean alt_fire);

// CG_FireWeapon: the variant's own fire sound; qfalse = it has none, play the stock one
static qboolean CG_WeaponVariantFireSound(const entityState_t* cent, const qboolean alt_fire)
{
	const cgWeaponVariant_t* cwv = CG_WeaponVariant(cent->weaponVariant, cent->weapon);
	const int f = alt_fire ? 1 : 0;

	if (!cwv || cwv->numSounds[f] <= 0)
	{
		return qfalse;
	}
	trap->S_StartSound(NULL, cent->number, CHAN_WEAPON, cwv->sounds[f][rand() % cwv->numSounds[f]]);
	return qtrue;
}
#endif

// CG_Missile: a variant gun's shot flies with its own effect (and model / loop sound); qfalse = draw the stock shot
qboolean CG_WeaponVariantMissile(centity_t* cent)
{
	const entityState_t* s1 = &cent->currentState;
#ifdef SP_GAME
	const weaponVariant_t* wv = nullptr;
	const cgWeaponVariantSP_t* cwv = CG_WeaponVariantMedia(s1->weaponVariant, s1->weapon, &wv);
	const int f = cent->gent && cent->gent->alt_fire ? 1 : 0;
#else
	const cgWeaponVariant_t* cwv = CG_WeaponVariant(s1->weaponVariant, s1->weapon);
	const int f = (s1->eFlags & EF_ALT_FIRING) ? 1 : 0;
#endif
	vec3_t forward = { 0 };

	if (!cwv || (!cwv->shotFx[f] && !cwv->shotModel[f]))
	{
		return qfalse; // no shot effect of its own (or the file is missing): the stock shot
	}
	if (VectorNormalize2(s1->pos.trDelta, forward) == 0.0f)
	{
		forward[2] = 1.0f;
	}
	if (cwv->shotFx[f])
	{
#ifdef SP_GAME
		theFxScheduler.PlayEffect(cwv->shotFx[f], cent->lerpOrigin, forward);
#else
		trap->FX_PlayEffectID(cwv->shotFx[f], cent->lerpOrigin, forward, -1, -1, qfalse);
#endif
	}
	if (cwv->shotSound[f])
	{
		vec3_t velocity = { 0 };
#ifdef SP_GAME
		EvaluateTrajectoryDelta(&s1->pos, cg.time, velocity);
#else
		BG_EvaluateTrajectoryDelta(&s1->pos, cg.time, velocity);
#endif
		cgi_S_AddLoopingSound(s1->number, cent->lerpOrigin, velocity, cwv->shotSound[f]);
	}
	if (cwv->shotModel[f])
	{
		refEntity_t ent = SHR_ZERO;
#ifdef SP_GAME
		vec3_t angles = {};
#endif

		memset(&ent, 0, sizeof ent);
		VectorCopy(cent->lerpOrigin, ent.origin);
		VectorCopy(cent->lerpOrigin, ent.oldorigin);
		ent.hModel = cwv->shotModel[f];
		ent.renderfx = RF_NOSHADOW;
#ifdef SP_GAME
		vectoangles(forward, angles);
		if (s1->weapon == WP_THERMAL)
		{
#else
		vectoangles(forward, cent->lerpAngles);
		if (s1->weapon == WP_THERMAL)
		{
			// a thrown grenade (2026-11-16): it tumbles, and is drawn a bit bigger so it can be seen in the air
			int k = 0;
			vec3_t angles = { 0 };

			VectorCopy(cent->lerpAngles, angles);
#endif
			// a thrown grenade (2026-11-16): it tumbles, and is drawn a bit bigger so it can be seen in the air
			angles[PITCH] += (float)((cg.time + s1->number * 97) % 720) * 0.5f;
			angles[ROLL] += (float)((cg.time + s1->number * 53) % 1000) * 0.36f;
#ifdef SP_GAME
		}
		AnglesToAxis(angles, ent.axis);
		if (s1->weapon == WP_THERMAL)
		{
			for (int k = 0; k < 3; k++)
			{
#else
			AnglesToAxis(angles, ent.axis);
			for (k = 0; k < 3; k++)
			{
#endif
				VectorScale(ent.axis[k], 1.5f, ent.axis[k]);
			}
			ent.nonNormalizedAxes = qtrue;
		}
#ifndef SP_GAME
		else
		{
			AnglesToAxis(cent->lerpAngles, ent.axis);
		}
#endif
		cgi_R_AddRefEntityToScene(&ent);
	}
	if (s1->weapon == WP_THERMAL)
	{
		// the stock thermal's trail and light, which made it easy to follow in flight (2026-11-16)
		const weaponInfo_t* weapon = &cg_weapons[WP_THERMAL];
#ifdef SP_GAME
		const weaponData_t* w_data = &weaponData[WP_THERMAL];
#endif

		if (weapon->missileTrailFunc)
		{
			weapon->missileTrailFunc(cent, weapon);
		}
#ifdef SP_GAME
		if (w_data->missileDlight)
		{
			cgi_R_AddLightToScene(cent->lerpOrigin, w_data->missileDlight, w_data->missileDlightColor[0],
				w_data->missileDlightColor[1], w_data->missileDlightColor[2]);
#else
		if (weapon->missileDlight)
		{
			trap->R_AddLightToScene(cent->lerpOrigin, weapon->missileDlight, weapon->missileDlightColor[0],
				weapon->missileDlightColor[1], weapon->missileDlightColor[2]);
#endif
		}
		else
		{
			cgi_R_AddLightToScene(cent->lerpOrigin, 60, 1.0f, 0.3f, 0.2f); // a small red glow
		}
	}
	return qtrue;
}

#ifdef SP_GAME
qboolean CG_WeaponVariantImpact(const entityState_t* es, vec3_t origin, vec3_t dir, const qboolean hit_body, const qboolean alt_fire)
{
	const cgWeaponVariantSP_t* cwv = CG_WeaponVariantMedia(es->weaponVariant, es->weapon, nullptr);
	const int f = alt_fire ? 1 : 0;

	if (!cwv)
	{
		return qfalse;
	}
	const int fx = hit_body && cwv->hitFx[f] ? cwv->hitFx[f] : cwv->missFx[f];
	if (!fx)
	{
		return qfalse; // no impact of its own (or the file is missing): the stock impact
	}
	theFxScheduler.PlayEffect(fx, origin, dir);
	return qtrue;
}

// the weapon bar icon: an SJE gun's own icon when the player holds or owns a weapon variant of it (cheat or shop)
qhandle_t CG_WeaponVariantIcon(const int weapon, const qhandle_t stock_icon)
{
	if (!g_entities[0].client)
	{
		return stock_icon;
	}
	const cgWeaponVariantSP_t* cwv = CG_WeaponVariantMedia(CG_PlayerWeaponLook(weapon), weapon, nullptr);
	return cwv && cwv->icon ? cwv->icon : stock_icon;
}

void CG_FireWeapon(centity_t* cent, const qboolean alt_fire)
{
	const entityState_t* ent = &cent->currentState;

	if (ent->weapon == WP_NONE)
	{
		return;
	}

	if (cg_entities[0].gent->weaponfiredelaytime > level.time)
	{
		return;
	}

	if (PM_ReloadAnim(cent->currentState.torsoAnim) || PM_WeponRestAnim(cent->currentState.torsoAnim))
	{
		return;
	}

	if (ent->weapon == WP_DROIDEKA && PM_RunningAnim(cent->gent->client->ps.legsAnim))
	{
		return;
	}

	if (ent->weapon >= WP_NUM_WEAPONS)
	{
		CG_Error("CG_FireWeapon: ent->weapon >= WP_NUM_WEAPONS");
		return;
	}
	if (ent->weapon == WP_TUSKEN_RIFLE && cent->gent->client)
	{
		if (cent->gent->client->ps.torsoAnim == BOTH_TUSKENATTACK1 ||
			cent->gent->client->ps.torsoAnim == BOTH_TUSKENATTACK2 ||
			cent->gent->client->ps.torsoAnim == BOTH_TUSKENATTACK3 ||
			cent->gent->client->ps.torsoAnim == BOTH_TUSKENLUNGE1)
		{
			return;
		}
	}

	// mark the entity as muzzle flashing, so when it is added it will
	// append the flash to the weapon model
	cent->muzzleFlashTime = cg.time;

	if (cent->currentState.eFlags & EF2_DUAL_WEAPONS || ent->weapon == WP_DROIDEKA)
	{
		cent->muzzleFlashTimeR = cg.time;
		cent->muzzleFlashTimeL = cg.time;
	}

	if (g_entities[0].client && g_entities[0].client->ps.BlasterAttackChainCount >= BLASTERMISHAPLEVEL_OVERLOAD)
	{
		cent->muzzleOverheatTime = cg.time;
	}
	else
	{
		cent->muzzleOverheatTime = 0;
	}

	cent->alt_fire = alt_fire;

	CG_WeaponVariantFireSound(cent, alt_fire); // weapon variants (2026-10-31): an SJE gun's own fire sound

	if (ent->weapon == WP_SABER)
	{
		if (cent->pe.lightningFiring)
		{
		}
	}
}
#else
// the HUD icon of the gun in hand (the local player with a variant), 0 = the stock icon
qhandle_t CG_WeaponVariantIcon(const int variant, const int weapon)
{
	const cgWeaponVariant_t* cwv = CG_WeaponVariant(variant, weapon);
	return cwv ? cwv->icon : 0;
}

/*
===================================================================================================

WEAPON EVENTS

===================================================================================================
*/

void CG_GetClientWeaponMuzzleBoltPoint(const int cl_index, vec3_t to)
{
	mdxaBone_t boltMatrix = { 0 };

	if (cl_index < 0 || cl_index >= MAX_CLIENTS)
	{
		return;
	}

	centity_t* cent = &cg_entities[cl_index];

	if (!cent || !cent->ghoul2 || !trap->G2_HaveWeGhoul2Models(cent->ghoul2) ||
		!trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, 1))
	{
		return;
	}

	trap->G2API_GetBoltMatrix(cent->ghoul2, 1, 0, &boltMatrix, cent->turAngles, cent->lerpOrigin, cg.time,
		cgs.game_models, cent->modelScale);
	BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, to);
}

void CG_GetClientWeaponMuzzleBoltPointduals(const int cl_index, vec3_t to, const qboolean leftweap)
{
	mdxaBone_t boltMatrix = { 0 };

	// ---------------------------------------------------------
	// Select the correct ghoul2 model index:
	//   midx 1 = right pistol
	//   midx 2 = left pistol
	// ---------------------------------------------------------
	const int midx = (leftweap == qtrue) ? 2 : 1;

	// ---------------------------------------------------------
	// Validate client index
	// ---------------------------------------------------------
	if (cl_index < 0 || cl_index >= MAX_CLIENTS)
	{
		Com_Printf("CG_GetClientWeaponMuzzleBoltPointduals WARNING: invalid client index %d\n", cl_index);
		return;
	}

	centity_t* cent = &cg_entities[cl_index];

	// ---------------------------------------------------------
	// Validate centity and ghoul2
	// ---------------------------------------------------------
	if (!cent)
	{
		Com_Printf("CG_GetClientWeaponMuzzleBoltPointduals WARNING: cent NULL for client %d\n", cl_index);
		return;
	}

	if (!cent->ghoul2)
	{
		Com_Printf("CG_GetClientWeaponMuzzleBoltPointduals WARNING: ghoul2 NULL for client %d\n", cl_index);
		return;
	}

	if (!trap->G2_HaveWeGhoul2Models(cent->ghoul2))
	{
		Com_Printf("CG_GetClientWeaponMuzzleBoltPointduals WARNING: no ghoul2 models for client %d\n", cl_index);
		return;
	}

	// ---------------------------------------------------------
	// Ensure the correct pistol model is attached
	// (model index 1 = right pistol, 2 = left pistol)
	// ---------------------------------------------------------
	if (!trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, midx))
	{
		Com_Printf(
			"CG_GetClientWeaponMuzzleBoltPointduals WARNING: model index %d missing for client %d (dual pistol)\n",
			midx, cl_index);
		return;
	}

	// ---------------------------------------------------------
	// Retrieve bolt matrix
	// NOTE:
	//   Both pistols use bolt 0 ("*flash") inside their weapon model.
	//   The SetBoltInfo() call during initialization ensures correct mapping.
	// ---------------------------------------------------------
	qboolean gotMatrix = trap->G2API_GetBoltMatrix(
		cent->ghoul2,
		midx,
		0,                  // bolt index (always 0 for bryar pistols)
		&boltMatrix,
		cent->turAngles,
		cent->lerpOrigin,
		cg.time,
		cgs.game_models,
		cent->modelScale
	) ? qtrue : qfalse;

	if (gotMatrix == qfalse)
	{
		Com_Printf(
			"CG_GetClientWeaponMuzzleBoltPointduals WARNING: failed to get bolt matrix (model %d, client %d)\n",
			midx, cl_index);
		return;
	}

	// ---------------------------------------------------------
	// Extract muzzle position from bolt matrix
	// ---------------------------------------------------------
	BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, to);
}

/*
================
CG_FireWeapon

Caused by an EV_FIRE_WEAPON event
================
*/
extern qboolean PM_WeponRestAnim(int anim);

static qboolean CG_WeaponVariantFireSound(const entityState_t* es, qboolean alt_fire);

void CG_FireWeapon(centity_t* cent, const qboolean alt_fire)
{
	int c = 0;

	const entityState_t* ent = &cent->currentState;
	if (ent->weapon == WP_NONE)
	{
		return;
	}
	if (ent->weapon >= WP_NUM_WEAPONS)
	{
		trap->Error(ERR_DROP, "CG_FireWeapon: ent->weapon >= WP_NUM_WEAPONS");
		return;
	}

	if (ent->weaponfiredelaytime > cg.time)
	{
		return;
	}

	if (PM_ReloadAnim(cent->currentState.torsoAnim))
	{
		return;
	}

	if (PM_WeponRestAnim(cent->currentState.torsoAnim))
	{
		return;
	}

	if (cg.predictedPlayerState.frozenTime > cg.time)
	{
		return; //this entity is mind-tricking the current client, so don't render it
	}

	if (ent->userInt3 & (1 << FLAG_FROZEN))
	{
		return;
	}

	const weaponInfo_t* weap = &cg_weapons[ent->weapon];

	// mark the entity as muzzle flashing, so when it is added it will
	// append the flash to the weapon model
	cent->muzzleFlashTime = cg.time;

	if (cg.snap->ps.BlasterAttackChainCount > BLASTERMISHAPLEVEL_HEAVY)
	{
		cent->muzzleOverheatTime = cg.time;
	}

	if (cg.predictedPlayerState.clientNum == cent->currentState.number)
	{
		if (ent->weapon == WP_BRYAR_PISTOL && alt_fire ||
			ent->weapon == WP_BRYAR_OLD && alt_fire ||
			ent->weapon == WP_BOWCASTER && !alt_fire ||
			ent->weapon == WP_DEMP2 && alt_fire)
		{
			float val = (cg.time - cent->currentState.constantLight) * 0.001f;

			if (val > 3.0f)
			{
				val = 3.0f;
			}
			if (val < 0.2f)
			{
				val = 0.2f;
			}

			val *= 2;

			CGCam_Shake(val, 250);
		}
		else if (ent->weapon == WP_Z6_ROTARY_CANNON)
		{
			CGCam_Shake(flrand(0.2f, 0.5f), 150); // the Z-6: a light, steady rumble (as MovieDuels)
		}
		else if (ent->weapon == WP_ROCKET_LAUNCHER ||
			ent->weapon == WP_REPEATER && alt_fire ||
			ent->weapon == WP_FLECHETTE ||
			ent->weapon == WP_CONCUSSION && !alt_fire)
		{
			if (ent->weapon == WP_CONCUSSION)
			{
				if (!cg.renderingThirdPerson)
					//gives an advantage to being in 3rd person, but would look silly otherwise
				{
					//kick the view back
					cg.kick_angles[PITCH] = flrand(-10, -15);
					cg.kick_time = cg.time;
				}
			}
			else if (ent->weapon == WP_ROCKET_LAUNCHER)
			{
				CGCam_Shake(flrand(2, 3), 350);
			}
			else if (ent->weapon == WP_REPEATER)
			{
				CGCam_Shake(flrand(2, 3), 350);
			}
			else if (ent->weapon == WP_FLECHETTE)
			{
				if (alt_fire)
				{
					CGCam_Shake(flrand(2, 3), 350);
				}
				else
				{
					CGCam_Shake(1.5, 250);
				}
			}
		}
	}
	// lightning gun only does this this on initial press
	if (ent->weapon == WP_DEMP2)
	{
		if (cent->pe.lightningFiring)
		{
			return;
		}
	}

	// weapon variants (2026-10-31): an SJE gun's own fire sound
	if (CG_WeaponVariantFireSound(ent, alt_fire))
	{
		return;
	}

	// play a sound
	if (alt_fire)
	{
		// play a sound
		for (c = 0; c < 4; c++)
		{
			if (!weap->altFlashSound[c])
			{
				break;
			}
		}
		if (c > 0)
		{
			c = rand() % c;
			if (weap->altFlashSound[c])
			{
				trap->S_StartSound(NULL, ent->number, CHAN_WEAPON, weap->altFlashSound[c]);
			}
		}
	}
	else
	{
		// play a sound
		for (c = 0; c < 4; c++)
		{
			if (!weap->flashSound[c])
			{
				break;
			}
		}
		if (c > 0)
		{
			c = rand() % c;
			if (weap->flashSound[c])
			{
				trap->S_StartSound(NULL, ent->number, CHAN_WEAPON, weap->flashSound[c]);
			}
		}
	}
}
#endif

/*
=================
CG_BounceEffect

Caused by an EV_BOUNCE | EV_BOUNCE_HALF event
=================
*/
void CG_BounceEffect(const int weapon, vec3_t origin, vec3_t normal)
{
	switch (weapon)
	{
	case WP_THERMAL:
		if (rand() & 1)
		{
			cgi_S_StartSound(origin, ENTITYNUM_WORLD, CHAN_AUTO, cgs.media.grenadeBounce1);
		}
		else
		{
			cgi_S_StartSound(origin, ENTITYNUM_WORLD, CHAN_AUTO, cgs.media.grenadeBounce2);
		}
		break;

#ifdef SP_GAME
	case WP_BOWCASTER:
		theFxScheduler.PlayEffect(cgs.effects.bowcasterBounceEffect, origin, normal);
		break;

	case WP_FLECHETTE:
		theFxScheduler.PlayEffect(cgs.effects.flechetteRicochetEffect, origin, normal);
#else
	case WP_SABER:
		if (rand() & 1)
		{
			trap->S_StartSound(origin, ENTITYNUM_WORLD, CHAN_AUTO, cgs.media.saberBounce1);
		}
		else
		{
			trap->S_StartSound(origin, ENTITYNUM_WORLD, CHAN_AUTO, cgs.media.saberBounce2);
		}
		break;

	case WP_BOWCASTER:
		trap->FX_PlayEffectID(cgs.effects.bowcasterBounceEffect, origin, normal, -1, -1, qfalse);
		break;

	case WP_FLECHETTE:
		trap->FX_PlayEffectID(cgs.effects.flechetteRicochetEffect, origin, normal, -1, -1, qfalse);
#endif
		break;

	default:
		if (rand() & 1)
		{
			cgi_S_StartSound(origin, ENTITYNUM_WORLD, CHAN_AUTO, cgs.media.grenadeBounce1);
		}
		else
		{
			cgi_S_StartSound(origin, ENTITYNUM_WORLD, CHAN_AUTO, cgs.media.grenadeBounce2);
		}
		break;
	}
}

#ifdef SP_GAME
//----------------------------------------------------------------------
void CG_MissileStick(const centity_t* cent, const int weapon)
//----------------------------------------------------------------------
{
	sfxHandle_t snd = 0;

	switch (weapon)
	{
	case WP_FLECHETTE:
		snd = cgs.media.flechetteStickSound;
		break;

	case WP_DET_PACK:
		snd = cgs.media.detPackStickSound;
		break;

	case WP_TRIP_MINE:
		snd = cgs.media.tripMineStickSound;
		break;
	default:;
	}

	if (snd)
	{
		cgi_S_StartSound(nullptr, cent->currentState.number, CHAN_AUTO, snd);
	}
}

qboolean CG_VehicleWeaponImpact(centity_t* cent)
{
	//see if this is a missile entity that's owned by a vehicle and should do a special, overridden impact effect
	if (cent->currentState.otherentityNum2
		&& g_vehWeaponInfo[cent->currentState.otherentityNum2].iImpactFX)
	{
		//missile is from a special vehWeapon
		CG_PlayEffectID(g_vehWeaponInfo[cent->currentState.otherentityNum2].iImpactFX, cent->lerpOrigin,
			cent->gent->pos1);
		return qtrue;
	}
	return qfalse;
}

/*
=================
CG_MissileHitWall

Caused by an EV_MISSILE_MISS event, or directly by local bullet tracing
=================
*/
void cg_missile_hit_wall(const centity_t* cent, const int weapon, vec3_t origin, vec3_t dir, const qboolean alt_fire)
{
	int parm = 0;

	switch (weapon)
	{
	case WP_SBD_PISTOL: //SBD WEAPON
		if (alt_fire)
		{
			parm = 0;

			if (cent->gent)
			{
				parm += cent->gent->count;
			}

			FX_BryarsbdAltHitWall(origin, dir, parm);
		}
		else
		{
			FX_BryarsbdHitWall(origin, dir);
		}
		break;

	case WP_BRYAR_PISTOL:
	case WP_BLASTER_PISTOL:
	case WP_JAWA:
		if (alt_fire)
		{
			parm = 0;

			if (cent->gent)
			{
				parm += cent->gent->count;
			}

			FX_BryarAltHitWall(origin, dir, parm);
		}
		else
		{
			FX_BryarHitWall(origin, dir);
		}
		break;

	case WP_BLASTER:
	case WP_WRIST_BLASTER:
#else
qboolean CG_VehicleWeaponImpact(centity_t* cent)
{
	//see if this is a missile entity that's owned by a vehicle and should do a special, overridden impact effect
	if (cent->currentState.eFlags & EF_JETPACK_ACTIVE //hack so we know we're a vehicle Weapon shot
		&& cent->currentState.otherentityNum2
		&& g_vehWeaponInfo[cent->currentState.otherentityNum2].iImpactFX)
	{
		//missile is from a special vehWeapon
		vec3_t normal = { 0 };
		ByteToDir(cent->currentState.eventParm, normal);

		trap->FX_PlayEffectID(g_vehWeaponInfo[cent->currentState.otherentityNum2].iImpactFX, cent->lerpOrigin, normal,
			-1, -1, qfalse);
		return qtrue;
	}
	return qfalse;
}

/*
=================
CG_MissileHitWall

Caused by an EV_MISSILE_MISS event, or directly by local bullet tracing
=================
*/
void cg_missile_hit_wall(const int weapon, vec3_t origin, vec3_t dir, const qboolean alt_fire, const int charge,
	const int powerups)
{
	int parm = 0;
	vec3_t up = { 0, 0, 1 };

	switch (weapon)
	{
	case WP_BRYAR_PISTOL:
		if (alt_fire)
		{
			parm = charge;
			FX_BryarAltHitWall(origin, dir, parm);
		}
		else
		{
			FX_BryarHitWall(origin, dir);
		}
		break;

	case WP_CONCUSSION:
		if (powerups & 1 << PW_FORCE_PROJECTILE)
		{
			FX_DestructionHitWall(origin, dir);
		}
		else
		{
			FX_ConcussionHitWall(origin, dir);
		}
		break;

	case WP_BRYAR_OLD:
		if (alt_fire)
		{
			parm = charge;
			FX_BryarsbdAltHitWall(origin, dir, parm);
		}
		else
		{
			FX_BryarsbdHitWall(origin, dir);
		}
		break;

	case WP_TURRET:
		FX_TurretHitWall(origin, dir);
		break;

	case WP_BLASTER:
#endif
	case WP_DROIDEKA:
		FX_BlasterWeaponHitWall(origin, dir);
		break;

#ifdef SP_GAME
	case WP_BOWCASTER:
		FX_BowcasterHitWall(origin, dir);
		break;

	case WP_DISRUPTOR:
		if (cent->currentState.powerups & 1 << PW_FORCE_PROJECTILE)
		{
			FX_StrikeHitWall(origin, dir);
		}
		break;

	case WP_Z6_ROTARY_CANNON:
		FX_CloneWeaponHitWall(origin, dir);
#else
	case WP_Z6_ROTARY_CANNON:
		FX_CloneWeaponHitWall(origin, dir);
		break;

	case WP_NOGHRI_STICK:
		FX_NoghriShotWeaponHitWall(origin, dir);
		break;

	case WP_TUSKEN_RIFLE:
		FX_TuskenShotWeaponHitWall(origin, dir);
		break;

	case WP_DISRUPTOR:
		FX_DisruptorAltMiss(origin, dir);
		break;

	case WP_BOWCASTER:
		FX_BowcasterHitWall(origin, dir);
#endif
		break;

	case WP_REPEATER:
		if (alt_fire)
		{
			FX_RepeaterAltHitWall(origin, dir);
		}
		else
		{
			FX_RepeaterHitWall(origin, dir);
		}
		break;

	case WP_DEMP2:
		if (alt_fire)
		{
#ifndef SP_GAME
			trap->FX_PlayEffectID(cgs.effects.mAltDetonate, origin, dir, -1, -1, qfalse);
#endif
		}
		else
		{
			FX_DEMP2_HitWall(origin, dir);
		}
		break;

	case WP_FLECHETTE:
		if (alt_fire)
		{
#ifdef SP_GAME
			theFxScheduler.PlayEffect("flechette/alt_blow", origin, dir);
#else
			FX_FlechetteWeaponalt_blow(origin, dir);
#endif
		}
		else
		{
			FX_FlechetteWeaponHitWall(origin, dir);
		}
		break;

	case WP_ROCKET_LAUNCHER:
#ifdef SP_GAME
		if (cent->currentState.powerups & 1 << PW_FORCE_PROJECTILE)
		{
			FX_BlastHitWall(origin, dir);
		}
		else
		{
			FX_RocketHitWall(origin, dir);
		}
		break;

	case WP_CONCUSSION:
		if (cent->currentState.powerups & 1 << PW_FORCE_PROJECTILE)
		{
			FX_DestructionHitWall(origin, dir);
		}
		else
		{
			FX_ConcHitWall(origin, dir);
		}
		break;

	case WP_THERMAL:
		theFxScheduler.PlayEffect("thermal/explosion", origin, dir);
		theFxScheduler.PlayEffect("thermal/shockwave", origin);
		break;

	case WP_EMPLACED_GUN:
		FX_EmplacedHitWall(origin, dir, static_cast<qboolean>(cent->gent && cent->gent->alt_fire));
		break;

	case WP_ATST_MAIN:
		FX_ATSTMainHitWall(origin, dir);
		break;

	case WP_ATST_SIDE:
		if (alt_fire)
		{
			theFxScheduler.PlayEffect("atst/side_alt_explosion", origin, dir);
		}
		else
		{
			theFxScheduler.PlayEffect("atst/side_main_impact", origin, dir);
		}
		break;

	case WP_TRIP_MINE:
		theFxScheduler.PlayEffect("tripmine/explosion", origin, dir);
		break;

	case WP_DET_PACK:
		theFxScheduler.PlayEffect("detpack/explosion", origin, dir);
		break;

	case WP_TURRET:
		theFxScheduler.PlayEffect("turret/wall_impact", origin, dir);
		break;

	case WP_TUSKEN_RIFLE:
		FX_TuskenShotWeaponHitWall(origin, dir);
		break;

	case WP_NOGHRI_STICK:
		FX_NoghriShotWeaponHitWall(origin, dir);
		break;
	default:;
	}
}

/*
-------------------------
cg_missile_hit_player
-------------------------
*/

void cg_missile_hit_player(const centity_t* cent, const int weapon, vec3_t origin, vec3_t dir, const qboolean alt_fire)
{
	gentity_t* other = nullptr;
	qboolean humanoid = qtrue;

	if (cent->gent)
	{
		other = &g_entities[cent->gent->s.otherEntityNum];

		if (other->client)
		{
			const class_t npc_class = other->client->NPC_class;
			// check for all droids, maybe check for certain monsters if they're considered non-humanoid..?
			if (npc_class == CLASS_ATST || npc_class == CLASS_GONK ||
				npc_class == CLASS_INTERROGATOR || npc_class == CLASS_MARK1 ||
				npc_class == CLASS_MARK2 || npc_class == CLASS_MOUSE ||
				npc_class == CLASS_PROBE || npc_class == CLASS_PROTOCOL ||
				npc_class == CLASS_R2D2 || npc_class == CLASS_R5D2 ||
				npc_class == CLASS_SEEKER || npc_class == CLASS_SENTRY ||
				npc_class == CLASS_SBD || npc_class == CLASS_BATTLEDROID ||
				npc_class == CLASS_DROIDEKA || npc_class == CLASS_OBJECT ||
				npc_class == CLASS_ASSASSIN_DROID || npc_class == CLASS_SABER_DROID)
			{
				// special droid only behaviors
				humanoid = qfalse;
			}
		}
	}

	switch (weapon)
	{
	case WP_SBD_PISTOL: //SBD WEAPON
		if (alt_fire)
		{
			FX_BryarsbdAltHitPlayer(other, origin, dir, humanoid);
		}
		else
		{
			FX_BryarsbdHitPlayer(other, origin, dir, humanoid);
		}
		break;
	case WP_BRYAR_PISTOL:
	case WP_BLASTER_PISTOL:
	case WP_JAWA:
		if (alt_fire)
		{
			FX_BryarAltHitPlayer(other, origin, dir, humanoid);
		}
		else
		{
			FX_BryarHitPlayer(other, origin, dir, humanoid);
		}
		break;

	case WP_BLASTER:
	case WP_WRIST_BLASTER:
	case WP_DROIDEKA:
		FX_BlasterWeaponHitPlayer(other, origin, dir, humanoid);
		break;

	case WP_BOWCASTER:
		FX_BowcasterHitPlayer(other, origin, dir, humanoid);
		break;

	case WP_DISRUPTOR:
		if (cent->currentState.powerups & 1 << PW_FORCE_PROJECTILE)
		{
			FX_StrikeHitPlayer(origin, dir);
		}
		break;

	case WP_Z6_ROTARY_CANNON:
		FX_CloneWeaponHitPlayer(other, origin, dir, humanoid);
		break;

	case WP_REPEATER:
		if (alt_fire)
		{
			FX_RepeaterAltHitPlayer(other, origin, dir, humanoid);
		}
		else
		{
			FX_RepeaterHitPlayer(other, origin, dir, humanoid);
		}
		break;

	case WP_DEMP2:
		if (!alt_fire)
		{
			FX_DEMP2_HitPlayer(other, origin, dir, humanoid);
		}

		// Do a full body effect here for some more feedback
		if (other && other->client)
		{
			other->s.powerups |= 1 << PW_SHOCKED;
			other->client->ps.powerups[PW_SHOCKED] = cg.time + 1000;
		}
		break;

	case WP_FLECHETTE:
		if (alt_fire)
		{
			theFxScheduler.PlayEffect("flechette/alt_blow", origin, dir);
		}
		else
		{
			FX_FlechetteWeaponHitPlayer(other, origin, dir, humanoid);
		}
		break;

	case WP_ROCKET_LAUNCHER:
		if (cent->currentState.powerups & 1 << PW_FORCE_PROJECTILE)
		{
			FX_BlastHitPlayer(origin, dir);
		}
		else
		{
			FX_RocketHitPlayer(origin, dir, humanoid);
		}
		break;

	case WP_CONCUSSION:
		if (cent->currentState.powerups & 1 << PW_FORCE_PROJECTILE)
		{
			FX_DestructionHitPlayer(other, origin, dir, humanoid);
		}
		else
		{
			FX_ConcHitPlayer(other, origin, dir, humanoid);
		}
		break;

	case WP_THERMAL:
		theFxScheduler.PlayEffect("thermal/explosion", origin, dir);
		theFxScheduler.PlayEffect("thermal/shockwave", origin);
		break;

	case WP_EMPLACED_GUN:
		FX_EmplacedHitPlayer(other, origin, dir, static_cast<qboolean>(cent->gent && cent->gent->alt_fire));
		break;

	case WP_TRIP_MINE:
		theFxScheduler.PlayEffect("tripmine/explosion", origin, dir);
		break;

	case WP_DET_PACK:
		theFxScheduler.PlayEffect("detpack/explosion", origin, dir);
		break;

	case WP_TURRET:
		theFxScheduler.PlayEffect("turret/flesh_impact", origin, dir);
		break;

	case WP_ATST_MAIN:
		FX_EmplacedHitWall(origin, dir, qfalse);
		break;

	case WP_ATST_SIDE:
		if (alt_fire)
		{
			theFxScheduler.PlayEffect("atst/side_alt_explosion", origin, dir);
		}
		else
		{
			theFxScheduler.PlayEffect("atst/side_main_impact", origin, dir);
		}
		break;
	case WP_TUSKEN_RIFLE:
		FX_TuskenShotWeaponHitPlayer(other, origin, dir, humanoid);
		break;

	case WP_NOGHRI_STICK:
		FX_NoghriShotWeaponHitPlayer(other, origin, dir, humanoid);
		break;
	default:;
	}
}
#else
		FX_RocketHitWall(origin, dir);
		break;

	case WP_THERMAL:
		trap->FX_PlayEffectID(cgs.effects.thermalExplosionEffect, origin, dir, -1, -1, qfalse);
		trap->FX_PlayEffectID(cgs.effects.thermalShockwaveEffect, origin, up, -1, -1, qfalse);
		break;

	case WP_EMPLACED_GUN:
		FX_EwebWeaponHitWall(origin, dir);
		break;

	case WP_ATST_MAIN:
	case WP_ATST_SIDE:
		FX_ATSTHitWall(weapon, origin, dir, alt_fire); // SP's AT-ST weapons (fx_atst.c, 2026-12-11)
		break;
	default:;
	}
}

/*
=================
cg_missile_hit_player
=================
*/
void cg_missile_hit_player(const int weapon, vec3_t origin, vec3_t dir, const qboolean alt_fire,
	const int powerups)
{
	const qboolean humanoid = qtrue;
	vec3_t up = { 0, 0, 1 };

	// some weapons will make an explosion with the blood, while
	// others will just make the blood
	switch (weapon)
	{
	case WP_BRYAR_PISTOL:
		if (alt_fire)
		{
			FX_BryarAltHitPlayer(origin, dir, humanoid);
		}
		else
		{
			FX_BryarHitPlayer(origin, dir, humanoid);
		}
		break;

	case WP_CONCUSSION:
		if (powerups & 1 << PW_FORCE_PROJECTILE)
		{
			FX_DestructionHitPlayer(origin, dir, humanoid);
		}
		else
		{
			FX_ConcussionHitPlayer(origin, dir, humanoid);
		}
		break;

	case WP_BRYAR_OLD:
		if (alt_fire)
		{
			FX_BryarAltHitPlayer(origin, dir, humanoid);
		}
		else
		{
			FX_BryarHitPlayer(origin, dir, humanoid);
		}
		break;

	case WP_TURRET:
		FX_TurretHitPlayer(origin, dir, humanoid);
		break;

	case WP_BLASTER:
	case WP_DROIDEKA:
		FX_BlasterWeaponHitPlayer(origin, dir, humanoid);
		break;

	case WP_Z6_ROTARY_CANNON:
		FX_CloneWeaponHitPlayer(origin, dir, humanoid);
		break;

	case WP_NOGHRI_STICK:
		FX_NoghriShotWeaponHitPlayer(origin, dir);
		break;

	case WP_TUSKEN_RIFLE:
		FX_TuskenShotWeaponHitPlayer(origin, dir);
		break;

	case WP_DISRUPTOR:
		FX_DisruptorAltHit(origin, dir);
		break;

	case WP_BOWCASTER:
		FX_BowcasterHitPlayer(origin, dir, humanoid);
		break;

	case WP_REPEATER:
		if (alt_fire)
		{
			FX_RepeaterAltHitPlayer(origin, dir, humanoid);
		}
		else
		{
			FX_RepeaterHitPlayer(origin, dir, humanoid);
		}
		break;

	case WP_DEMP2:
		if (alt_fire)
		{
			trap->FX_PlayEffectID(cgs.effects.mAltDetonate, origin, dir, -1, -1, qfalse);
		}
		else
		{
			FX_DEMP2_HitPlayer(origin, dir, humanoid);
		}
		break;

	case WP_FLECHETTE:
		FX_FlechetteWeaponHitPlayer(origin, dir, humanoid);
		break;

	case WP_ROCKET_LAUNCHER:
		FX_RocketHitPlayer(origin, dir, humanoid);
		break;

	case WP_THERMAL:
		trap->FX_PlayEffectID(cgs.effects.thermalExplosionEffect, origin, dir, -1, -1, qfalse);
		trap->FX_PlayEffectID(cgs.effects.thermalShockwaveEffect, origin, up, -1, -1, qfalse);
		break;
	case WP_EMPLACED_GUN:
		FX_EwebWeaponHitPlayer(origin, dir, humanoid);
		break;

	case WP_ATST_MAIN:
	case WP_ATST_SIDE:
		FX_ATSTHitPlayer(weapon, origin, dir, humanoid, alt_fire);
		break;

	default:
		break;
	}
}

/*
============================================================================

BULLETS

============================================================================
*/

/*
======================
CG_CalcmuzzlePoint
======================
*/
qboolean CG_CalcmuzzlePoint(const int entityNum, vec3_t muzzle)
{
	vec3_t forward = { 0 };

	if (entityNum == cg.snap->ps.clientNum)
	{
		vec3_t gunpoint = { 0 };
		vec3_t right = { 0 };
		//I'm not exactly sure why we'd be rendering someone else's crosshair, but hey.
		const int weapontype = cg.snap->ps.weapon;
		vec3_t weapon_muzzle = { 0 };
		const centity_t* pEnt = &cg_entities[cg.predictedPlayerState.clientNum];

		VectorCopy(WP_muzzlePoint[weapontype], weapon_muzzle);

		if (weapontype == WP_DISRUPTOR || weapontype == WP_STUN_BATON || weapontype == WP_MELEE || weapontype ==
			WP_SABER)
		{
			VectorClear(weapon_muzzle);
		}

		if (cg.renderingThirdPerson)
		{
			VectorCopy(pEnt->lerpOrigin, gunpoint);
			AngleVectors(pEnt->lerpAngles, forward, right, NULL);
		}
		else
		{
			VectorCopy(cg.refdef.vieworg, gunpoint);
			AngleVectors(cg.refdef.viewangles, forward, right, NULL);
		}

		if (weapontype == WP_EMPLACED_GUN && cg.snap->ps.emplacedIndex)
		{
			const centity_t* gun_ent = &cg_entities[cg.snap->ps.emplacedIndex];

			if (gun_ent)
			{
				vec3_t pitch_constraint = { 0 };

				VectorCopy(gun_ent->lerpOrigin, gunpoint);
				gunpoint[2] += 46;

				if (cg.renderingThirdPerson)
				{
					VectorCopy(pEnt->lerpAngles, pitch_constraint);
				}
				else
				{
					VectorCopy(cg.refdef.viewangles, pitch_constraint);
				}

				if (pitch_constraint[PITCH] > 40)
				{
					pitch_constraint[PITCH] = 40;
				}
				AngleVectors(pitch_constraint, forward, right, NULL);
			}
		}

		VectorCopy(gunpoint, muzzle);

		VectorMA(muzzle, weapon_muzzle[0], forward, muzzle);
		VectorMA(muzzle, weapon_muzzle[1], right, muzzle);

		if (weapontype == WP_EMPLACED_GUN && cg.snap->ps.emplacedIndex)
		{
			//Do nothing
		}
		else if (cg.renderingThirdPerson)
		{
			muzzle[2] += cg.snap->ps.viewheight + weapon_muzzle[2];
		}
		else
		{
			muzzle[2] += weapon_muzzle[2];
		}

		return qtrue;
	}

	const centity_t* cent = &cg_entities[entityNum];
	if (!cent->currentValid)
	{
		return qfalse;
	}

	VectorCopy(cent->currentState.pos.trBase, muzzle);

	AngleVectors(cent->currentState.apos.trBase, forward, NULL, NULL);
	const int anim = cent->currentState.legsAnim;
	if (anim == BOTH_CROUCH1WALK || anim == BOTH_CROUCH1IDLE)
	{
		muzzle[2] += CROUCH_VIEWHEIGHT;
	}
	else
	{
		muzzle[2] += DEFAULT_VIEWHEIGHT;
	}

	VectorMA(muzzle, 14, forward, muzzle);

	return qtrue;
}

// ---------------------------------------------------------------------------------------------------------------
// Weapon variants (2026-10-31, DH: every gunner bot and NPC its own gun, the SJE guns; see bg_weapons.h). Each
// variant's models, sounds and effects are registered the first time someone holds or fires it.
// ---------------------------------------------------------------------------------------------------------------
static cgWeaponVariant_t cg_weaponVariants[MAX_WEAPON_VARIANTS];

static void CG_RegisterWeaponVariant(const int variant)
{
	cgWeaponVariant_t* cwv = &cg_weaponVariants[variant];
	const weaponVariant_t* wv = &bgWeaponVariants[variant];

	if (cwv->registered)
	{
		return;
	}
	memset(cwv, 0, sizeof * cwv);
	cwv->registered = qtrue;

	CG_RegisterWeapon(wv->baseWeapon); // the base weapon's own media (projectile trails, sounds the variant lacks)

	trap->G2API_InitGhoul2Model(&cwv->g2, wv->worldModel, 0, 0, 0, 0, 0);
	if (cwv->g2)
	{
		trap->G2API_SetBoltInfo(cwv->g2, 0, 0);
		trap->G2API_AddBolt(cwv->g2, 0, "*flash");
	}
	else
	{
		Com_Printf(S_COLOR_YELLOW "WARNING: weapon variant %s: can't load %s\n", wv->name, wv->worldModel);
	}
	trap->G2API_InitGhoul2Model(&cwv->g2Holster, wv->worldModel, 0, 0, 0, 0, 0);

	if (wv->icon[0])
	{
		cwv->icon = trap->R_RegisterShaderNoMip(wv->icon);
	}
	if (wv->selectSound[0])
	{
		cwv->selectSound = trap->S_RegisterSound(wv->selectSound);
	}
	for (int f = 0; f < 2; f++)
	{
		const weaponVariantFire_t* fire = &wv->fire[f];

		for (int i = 0; i < fire->numSounds; i++)
		{
			const sfxHandle_t sfx = trap->S_RegisterSound(fire->sound[i]);
			if (sfx)
			{
				cwv->sounds[f][cwv->numSounds[f]++] = sfx;
			}
		}
		cwv->muzzleFx[f] = fire->muzzleFx[0] ? trap->FX_RegisterEffect(fire->muzzleFx) : 0;
		cwv->shotFx[f] = fire->shotFx[0] ? trap->FX_RegisterEffect(fire->shotFx) : 0;
		cwv->missFx[f] = fire->missFx[0] ? trap->FX_RegisterEffect(fire->missFx) : 0;
		cwv->hitFx[f] = fire->hitFx[0] ? trap->FX_RegisterEffect(fire->hitFx) : 0;
		cwv->shotModel[f] = fire->shotModel[0] ? trap->R_RegisterModel(fire->shotModel) : 0;
		cwv->shotSound[f] = fire->shotSound[0] ? trap->S_RegisterSound(fire->shotSound) : 0;
	}
}

// First person (2026-11-16, DH: the SJE guns' own first-person models, from Jedi Knight Galaxies): the variant the
// local player holds when it has a view model (and cg_variantViewModels is on), else NULL = the base weapon's
const cgWeaponVariant_t* CG_WeaponVariantView(const playerState_t* ps)
{
	const cgWeaponVariant_t* cwv = NULL;

	if (!ps || !cg_variantViewModels.integer)
	{
		return NULL;
	}
	cwv = CG_WeaponVariant(ps->weaponVariant, ps->weapon);
	if (cwv && !cwv->viewRegistered)
	{
		// only on first use: all the guns' view models (up to 6 md3s each) would fill the renderer's model table
		cgWeaponVariant_t* w = (cgWeaponVariant_t*)cwv;
		const weaponVariant_t* wv = &bgWeaponVariants[ps->weaponVariant];

		w->viewRegistered = qtrue;
		// first person (2026-11-16): <name>.md3, <name>_hand.md3 (the tags), <name>_barrel.md3 .. _barrel4.md3 (arms, parts)
		if (wv->viewModel[0])
		{
			char stem[MAX_QPATH] = { 0 };
			int i = 0;

			COM_StripExtension(wv->viewModel, stem, sizeof stem);
			w->viewModel = trap->R_RegisterModel(wv->viewModel);
			w->viewHands = trap->R_RegisterModel(va("%s_hand.md3", stem));
			if (!w->viewModel || !w->viewHands)
			{
				Com_Printf(S_COLOR_YELLOW "WARNING: weapon variant %s: can't load view model %s\n", wv->name, wv->viewModel);
				w->viewModel = w->viewHands = 0;
			}
			else
			{
				for (i = 0; i < 4; i++)
				{
					const qhandle_t barrel = trap->R_RegisterModel(i ? va("%s_barrel%d.md3", stem, i + 1) : va("%s_barrel.md3", stem));
					if (!barrel)
					{
						break;
					}
					w->viewBarrels[w->numViewBarrels++] = barrel;
				}
				if (wv->viewDigits > 0)
				{
					w->viewSkinMain = trap->R_RegisterSkin(va("%s_claude_main.skin", stem));
					for (i = 0; i < wv->viewDigits && i < 3 && w->viewSkinMain; i++)
					{
						w->viewDigitSkin[i] = trap->R_RegisterSkin(va("%s_claude_d%d.skin", stem, i + 1));
						w->numViewDigits = i + 1;
					}
				}
			}
		}
	}
	if (cg_variantViewModels.integer > 1)
	{
		static int last;
		if (cg.time > last + 1000)
		{
			last = cg.time;
			Com_Printf("variant view: weapon %i variant %i cwv %p model %i hands %i barrels %i\n", ps->weapon, ps->weaponVariant, (const void*)cwv, cwv ? cwv->viewModel : -1, cwv ? cwv->viewHands : -1, cwv ? cwv->numViewBarrels : -1);
		}
	}
	return cwv && cwv->viewModel ? cwv : NULL;
}

// The gun looks each human player uses per weapon (the shop, 2026-10-31; "wvlooks" from g_pazaak.c): his holstered
// guns show them (CG_WeaponVariantG2)
static unsigned char cg_weaponLooks[MAX_CLIENTS][WP_NUM_WEAPONS];

void CG_SetWeaponLooks(const int clientNum, const char* hex)
{
	int w = 0;
	if (clientNum < 0 || clientNum >= MAX_CLIENTS)
	{
		return;
	}
	memset(cg_weaponLooks[clientNum], 0, sizeof(cg_weaponLooks[clientNum]));
	for (w = 0; hex && w < WP_NUM_WEAPONS && hex[w * 2] && hex[w * 2 + 1]; w++)
	{
		const char pair[3] = { hex[w * 2], hex[w * 2 + 1], 0 };
		cg_weaponLooks[clientNum][w] = (unsigned char)strtol(pair, NULL, 16);
	}
}

// the look the local player has on this weapon: the gun in hand, else the one he uses on it (wvlooks); 0 = stock
int CG_LocalWeaponLook(const int weapon)
{
	int family = 0, look = 0;
	if (!cg.snap || weapon <= WP_NONE || weapon >= WP_NUM_WEAPONS)
	{
		return 0;
	}
	if (BG_GetWeaponVariant(cg.snap->ps.weaponVariant, weapon))
	{
		return cg.snap->ps.weaponVariant;
	}
	family = BG_WeaponVariantFamily(weapon);
	look = family > WP_NONE && family < WP_NUM_WEAPONS && cg.snap->ps.clientNum >= 0 && cg.snap->ps.clientNum < MAX_CLIENTS
		? cg_weaponLooks[cg.snap->ps.clientNum][family] : 0;
	return BG_GetWeaponVariant(look, weapon) ? look : 0;
}

// the variant an entity holds for this weapon (registered on first use), NULL = the stock weapon
const cgWeaponVariant_t* CG_WeaponVariant(const int variant, const int weapon)
{
	if (!BG_GetWeaponVariant(variant, weapon))
	{
		return NULL;
	}
	CG_RegisterWeaponVariant(variant);
	return &cg_weaponVariants[variant];
}

static void CG_ShutDownWeaponVariants(void)
{
	for (int i = 0; i < MAX_WEAPON_VARIANTS; i++)
	{
		if (cg_weaponVariants[i].g2)
		{
			trap->G2API_CleanGhoul2Models(&cg_weaponVariants[i].g2);
		}
		if (cg_weaponVariants[i].g2Holster)
		{
			trap->G2API_CleanGhoul2Models(&cg_weaponVariants[i].g2Holster);
		}
	}
	memset(cg_weaponVariants, 0, sizeof cg_weaponVariants);
	memset(cg_weaponLooks, 0, sizeof cg_weaponLooks);
}

void CG_WeaponVariantMuzzleFx(const entityState_t* es, fxHandle_t* muzzle_fx, fxHandle_t* alt_muzzle_fx)
{
	const cgWeaponVariant_t* cwv = CG_WeaponVariant(es->weaponVariant, es->weapon);

	if (!cwv)
	{
		return;
	}
	if (cwv->muzzleFx[0])
	{
		*muzzle_fx = cwv->muzzleFx[0];
	}
	if (cwv->muzzleFx[1])
	{
		*alt_muzzle_fx = cwv->muzzleFx[1];
	}
}

// EV_MISSILE_HIT / EV_MISSILE_MISS: a variant gun's own impact effect; qfalse = play the stock one
qboolean CG_WeaponVariantImpact(const entityState_t* es, vec3_t origin, vec3_t dir, const qboolean hit_body, const qboolean alt_fire)
{
	const cgWeaponVariant_t* cwv = CG_WeaponVariant(es->weaponVariant, es->weapon);
	const int f = alt_fire ? 1 : 0;
	fxHandle_t fx = 0;

	if (!cwv)
	{
		return qfalse;
	}
	fx = hit_body ? cwv->hitFx[f] : cwv->missFx[f];
	if (!fx && hit_body)
	{
		fx = cwv->missFx[f]; // no body impact: the wall one
	}
	if (!fx)
	{
		return qfalse;
	}
	trap->FX_PlayEffectID(fx, origin, dir, -1, -1, qfalse);
	return qtrue;
}

static void* CG_WeaponVariantG2(const centity_t* cent, const int weapon, const qboolean holster)
{
	const cgWeaponVariant_t* cwv = NULL;

	if (cent->currentState.eType != ET_PLAYER && cent->currentState.eType != ET_NPC)
	{
		return NULL;
	}
	cwv = NULL;
	if (holster && cent->currentState.number >= 0 && cent->currentState.number < MAX_CLIENTS && weapon > WP_NONE
		&& weapon < WP_NUM_WEAPONS)
	{
		// a holstered gun of a player: the look he uses on that weapon (the shop)
		const int family = BG_WeaponVariantFamily(weapon);
		if (family > WP_NONE && family < WP_NUM_WEAPONS)
		{
			cwv = CG_WeaponVariant(cg_weaponLooks[cent->currentState.number][family], weapon);
		}
	}
	if (!cwv)
	{
		cwv = CG_WeaponVariant(cent->currentState.weaponVariant, weapon);
	}
	if (!cwv)
	{
		return NULL;
	}
	return holster ? cwv->g2Holster : cwv->g2;
}

// create one instance of all the weapons we are going to use so we can just copy this info into each clients gun ghoul2 object in fast way
static void* g2WeaponInstances[WP_NUM_WEAPONS];
static void* g2WeaponInstances2[WP_NUM_WEAPONS];
void* g2HolsterWeaponInstances[WP_NUM_WEAPONS];

void CG_InitG2Weapons(void)
{
	int i = 0;
	memset(g2WeaponInstances, 0, sizeof g2WeaponInstances);
	memset(g2WeaponInstances2, 0, sizeof g2WeaponInstances2);

	for (gitem_t* item = bg_itemlist + 1; item->classname; item++)
	{
		if (item->giType == IT_WEAPON)
		{
			assert(item->giTag < WP_NUM_WEAPONS);

			// initialise model
			// (the Z6 rotary cannon in the hand: its model with a barrel bone, which CG_Z6SpinBarrel spins,
			// instead of rotary_cannon_w.glm, whose barrels are fixed to the gun)
			const char* hand_model = !Q_stricmp(item->world_model[0], "models/weapons2/z6_rotary/rotary_cannon_w.glm")
				? "models/weapons2/z6_rotary/model.glm" : item->world_model[0];
			trap->G2API_InitGhoul2Model(&g2WeaponInstances[item->giTag], hand_model, 0, 0, 0, 0, 0);
			trap->G2API_InitGhoul2Model(&g2WeaponInstances2[item->giTag], hand_model, 0, 0, 0, 0, 0);
			trap->G2API_InitGhoul2Model(&g2HolsterWeaponInstances[item->giTag], item->world_model[0], 0, 0, 0, 0, 0);

			if (g2WeaponInstances[item->giTag])
			{
				trap->G2API_SetBoltInfo(g2WeaponInstances[item->giTag], 0, 0);
				// now set up the gun bolt on it
				if (item->giTag == WP_SABER)
				{
					trap->G2API_AddBolt(g2WeaponInstances[item->giTag], 0, "*blade1");
				}
				else
				{
					trap->G2API_AddBolt(g2WeaponInstances[item->giTag], 0, "*flash");
				}
				i++;
			}

			if (g2WeaponInstances2[item->giTag])
			{
				trap->G2API_SetBoltInfo(g2WeaponInstances2[item->giTag], 0, 1);
				// now set up the gun bolt on it
				if (item->giTag == WP_SABER)
				{
					trap->G2API_AddBolt(g2WeaponInstances2[item->giTag], 0, "*blade1");
				}
				else
				{
					trap->G2API_AddBolt(g2WeaponInstances2[item->giTag], 0, "*flash");
				}
				i++;
			}

			i++; // (no stop at MAX_WEAPONS: this counts instances, not weapons, and there are more than 32 weapons)
		}
	}
}

void CG_ShutDownG2Weapons(void)
{
	for (int i = 0; i < WP_NUM_WEAPONS; i++)
	{
		trap->G2API_CleanGhoul2Models(&g2WeaponInstances[i]);
		trap->G2API_CleanGhoul2Models(&g2WeaponInstances2[i]);
		trap->G2API_CleanGhoul2Models(&g2HolsterWeaponInstances[i]);
	}
	CG_ShutDownWeaponVariants();
	CG_ScepterShutdown();
}

void* CG_G2WeaponInstance(const centity_t* cent, const int weapon)
{
	const clientInfo_t* ci = NULL;

	if (weapon != WP_SABER)
	{
		void* variant_g2 = CG_WeaponVariantG2(cent, weapon, qfalse); // an SJE gun (weapon variant, 2026-10-31)
		return variant_g2 ? variant_g2 : g2WeaponInstances[weapon];
	}

	if (cent->currentState.eType != ET_PLAYER &&
		cent->currentState.eType != ET_NPC)
	{
		return g2WeaponInstances[weapon];
	}

	if (cent->currentState.eType == ET_NPC)
	{
		ci = cent->npcClient;
	}
	else
	{
		ci = &cgs.clientinfo[cent->currentState.number];
	}

	if (!ci)
	{
		return g2WeaponInstances[weapon];
	}

	//Try to return the custom saber instance if we can.
	if (ci->saber[0].model[0] &&
		ci->ghoul2Weapons[0])
	{
		return ci->ghoul2Weapons[0];
	}

	//If no custom then just use the default.
	return g2WeaponInstances[weapon];
}

void* CG_G2WeaponInstance2(const centity_t* cent, const int weapon)
{
	const clientInfo_t* ci = NULL;

	if (weapon != WP_SABER)
	{
		return g2WeaponInstances2[weapon];
	}

	if (cent->currentState.eType != ET_PLAYER &&
		cent->currentState.eType != ET_NPC)
	{
		return g2WeaponInstances2[weapon];
	}

	if (cent->currentState.eType == ET_NPC)
	{
		ci = cent->npcClient;
	}
	else
	{
		ci = &cgs.clientinfo[cent->currentState.number];
	}

	if (!ci)
	{
		return g2WeaponInstances2[weapon];
	}

	//Try to return the custom saber instance if we can.
	if (ci->saber[0].model[0] &&
		ci->ghoul2Weapons[0])
	{
		return ci->ghoul2Weapons[0];
	}

	//If no custom then just use the default.
	return g2WeaponInstances2[weapon];
}

void* CG_G2HolsterWeaponInstance(const centity_t* cent, const int weapon, const qboolean second_saber)
{
	const clientInfo_t* ci = NULL;

	if (weapon != WP_SABER)
	{
		void* variant_g2 = CG_WeaponVariantG2(cent, weapon, qtrue); // an SJE gun (weapon variant, 2026-10-31)
		return variant_g2 ? variant_g2 : g2HolsterWeaponInstances[weapon];
	}

	if (cent->currentState.eType != ET_PLAYER &&
		cent->currentState.eType != ET_NPC)
	{
		return g2HolsterWeaponInstances[weapon];
	}

	if (cent->currentState.eType == ET_NPC)
	{
		ci = cent->npcClient;
	}
	else
	{
		ci = &cgs.clientinfo[cent->currentState.number];
	}

	if (!ci)
	{
		return g2HolsterWeaponInstances[weapon];
	}

	//Try to return the custom saber instance if we can.
	if (second_saber)
	{
		//return second_saber instance
		if (ci->saber[1].model[0] &&
			ci->ghoul2HolsterWeapons[1])
		{
			return ci->ghoul2HolsterWeapons[1];
		}
	}
	else
	{
		//return first saber instance
		if (ci->saber[0].model[0] &&
			ci->ghoul2HolsterWeapons[0])
		{
			return ci->ghoul2HolsterWeapons[0];
		}
	}

	//If no custom then just use the default.
	return g2HolsterWeaponInstances[weapon];
}

// A gun bolted to a holster tag on the player model (cg_players.c CG_VisualWeaponsUpdate, 2026-11-18): the look he
// uses on that weapon (the shop), else the gun's own model
void* CG_G2HolsterBoltInstance(const centity_t* cent, const int weapon)
{
	void* variant_g2 = weapon != WP_SABER ? CG_WeaponVariantG2(cent, weapon, qtrue) : NULL;
	return variant_g2 ? variant_g2 : CG_G2WeaponInstance(cent, weapon);
}

// what ghoul2 model do we want to copy ?
void CG_CopyG2WeaponInstance(const centity_t* cent, const int weapon_num, void* to_ghoul2)
{
	void* weapG2 = NULL;
	qboolean hasWeaponInstance = qfalse;

	if (cent == NULL)
	{
		trap->Print("CG_CopyG2WeaponInstance: cent is NULL\n");
		return;
	}

	if (weapon_num < 0 || weapon_num >= WP_NUM_WEAPONS)
	{
		trap->Print("CG_CopyG2WeaponInstance: invalid weapon_num %d\n", weapon_num);
		return;
	}

	weapG2 = CG_G2WeaponInstance(cent, weapon_num /*-1*/);
	if (weapG2 != NULL)
	{
		hasWeaponInstance = qtrue;
	}

	if (cent->currentState.eType != ET_NPC && cent->currentState.number >= 0 && cent->currentState.number < MAX_CLIENTS &&
		cgs.clientinfo[cent->currentState.number].noHandBolt)
	{
		// SJE: a creature / droid model without a right hand (R2-D2's stun arm is inside the body, the wampa and
		// rancor fight with claws): no weapon model; bolt 0 would be some other tag on these skeletons
		hasWeaponInstance = qfalse;
		if (trap->G2API_HasGhoul2ModelOnIndex(&to_ghoul2, 2))
		{
			trap->G2API_RemoveGhoul2Model(&to_ghoul2, 2);
		}
	}

	if (hasWeaponInstance == qtrue)
	{
		if (weapon_num == WP_SABER)
		{
			clientInfo_t* ci = NULL;

			if (cent->currentState.eType == ET_NPC)
			{
				ci = cent->npcClient;
			}
			else if (cent->currentState.number >= 0 && cent->currentState.number < MAX_CLIENTS)
			{
				ci = &cgs.clientinfo[cent->currentState.number];
			}

			if (ci == NULL)
			{
				trap->G2API_CopySpecificGhoul2Model(weapG2, 0, to_ghoul2, 1);
			}
			else
			{
				int i = 0;

				// Try both the left hand saber and the right hand saber
				while (i < MAX_SABERS)
				{
					if (ci->saber[i].model[0] != '\0' &&
						ci->ghoul2Weapons[i] != NULL)
					{
						trap->G2API_CopySpecificGhoul2Model(ci->ghoul2Weapons[i], 0, to_ghoul2, i + 1);
					}
					else if (ci->ghoul2Weapons[i] != NULL)
					{
						qboolean g2HasSecondSaber = qfalse;

						g2HasSecondSaber = (trap->G2API_HasGhoul2ModelOnIndex(&to_ghoul2, 2) != 0 ? qtrue : qfalse);
						if (g2HasSecondSaber == qtrue)
						{
							// remove it now since we're switching away from sabers
							trap->G2API_RemoveGhoul2Model(&to_ghoul2, 2);
						}

						trap->G2API_CleanGhoul2Models(&ci->ghoul2Weapons[i]);
					}

					i++;
				}
			}
		}
		else
		{
			qboolean g2_has_second_saber = qfalse;

			g2_has_second_saber = (trap->G2API_HasGhoul2ModelOnIndex(&to_ghoul2, 2) != 0 ? qtrue : qfalse);
			if (g2_has_second_saber == qtrue)
			{
				// remove it now since we're switching away from sabers
				trap->G2API_RemoveGhoul2Model(&to_ghoul2, 2);
			}

			if (weapon_num == WP_EMPLACED_GUN)
			{
				// a bit of a hack to remove gun model when using an emplaced weap
				qboolean hasIndex1 = qfalse;

				hasIndex1 = (trap->G2API_HasGhoul2ModelOnIndex(&to_ghoul2, 1) != 0 ? qtrue : qfalse);
				if (hasIndex1 == qtrue)
				{
					trap->G2API_RemoveGhoul2Model(&to_ghoul2, 1);
				}
			}
			else if (weapon_num == WP_MELEE)
			{
				// don't want a weapon on the model for this one
				qboolean hasIndex1 = qfalse;

				hasIndex1 = (trap->G2API_HasGhoul2ModelOnIndex(&to_ghoul2, 1) != 0 ? qtrue : qfalse);
				if (hasIndex1 == qtrue)
				{
					trap->G2API_RemoveGhoul2Model(&to_ghoul2, 1);
				}
			}
			else
			{
				trap->G2API_CopySpecificGhoul2Model(weapG2, 0, to_ghoul2, 1);

				if ((cent->currentState.eFlags & EF3_DUAL_WEAPONS) &&
					weapon_num == WP_BRYAR_PISTOL) // the weapon being copied: the snapshot can still say pistol after a switch
				{
					void* weapG2_2 = CG_G2WeaponInstance2(cent, weapon_num);
					if (weapG2_2 != NULL)
					{
						trap->G2API_CopySpecificGhoul2Model(weapG2_2, 0, to_ghoul2, 2);
					}
				}
			}
		}
	}
	else
	{
		qboolean hasIndex1 = qfalse;

		hasIndex1 = (trap->G2API_HasGhoul2ModelOnIndex(&to_ghoul2, 1) != 0 ? qtrue : qfalse);
		if (hasIndex1 == qtrue)
		{
			trap->G2API_RemoveGhoul2Model(&to_ghoul2, 1);
		}
	}
}

void CG_CheckPlayerG2Weapons(const playerState_t* ps, centity_t* cent)
{
	qboolean isFollow = qfalse;
	qboolean isNPC = qfalse;
	qboolean isDead = qfalse;
	qboolean hasTorsoBolt = qfalse;
	qboolean isSpectator = qfalse;
	qboolean needsUpdate = qfalse;

	if (ps == NULL)
	{
		trap->Print("CG_CheckPlayerG2Weapons: ps is NULL\n");
		return;
	}

	if (cent == NULL)
	{
		trap->Print("CG_CheckPlayerG2Weapons: cent is NULL\n");
		return;
	}

	isFollow = ((ps->pm_flags & PMF_FOLLOW) != 0 ? qtrue : qfalse);
	if (isFollow == qtrue)
	{
		return;
	}

	isNPC = (cent->currentState.eType == ET_NPC ? qtrue : qfalse);
	if (isNPC == qtrue)
	{
		trap->Print("CG_CheckPlayerG2Weapons: cent is NPC, skipping\n");
		return;
	}

	isDead = ((cent->currentState.eFlags & EF_DEAD) != 0 ? qtrue : qfalse);
	if (isDead == qtrue)
	{
		// no updating weapons when dead
		cent->ghoul2weapon = NULL;
		cent->ghoul2weapon2 = NULL;
		return;
	}

	hasTorsoBolt = (cent->torsoBolt != 0 ? qtrue : qfalse);
	if (hasTorsoBolt == qtrue)
	{
		// got our limb cut off, no updating weapons until it's restored
		cent->ghoul2weapon = NULL;
		cent->ghoul2weapon2 = NULL;
		return;
	}

	if (ps->clientNum < 0 || ps->clientNum >= MAX_CLIENTS)
	{
		trap->Print("CG_CheckPlayerG2Weapons: invalid ps->clientNum %d\n", ps->clientNum);
		return;
	}

	isSpectator = ((cgs.clientinfo[ps->clientNum].team == TEAM_SPECTATOR) ||
		(ps->persistant[PERS_TEAM] == TEAM_SPECTATOR) ? qtrue : qfalse);
	if (isSpectator == qtrue)
	{
		cent->ghoul2weapon = NULL;
		cent->ghoul2weapon2 = NULL;
		cg_entities[ps->clientNum].ghoul2weapon = NULL;
		cg_entities[ps->clientNum].ghoul2weapon2 = NULL;

		cent->weapon = 0;
		cg_entities[ps->clientNum].weapon = 0;
		return;
	}

	// Determine if we need to update the weapon models
	if (cent->ghoul2 != NULL &&
		ps->clientNum == cent->currentState.number)
	{
		void* curWeapG2 = CG_G2WeaponInstance(cent, ps->weapon);
		void* curWeapG2_2 = CG_G2WeaponInstance2(cent, ps->weapon); // the predicted weapon, as the update below uses

		qboolean dualFlagSet = (((cent->currentState.eFlags & EF3_DUAL_WEAPONS) != 0) ? qtrue : qfalse);
		qboolean isSaberWeapon = (cent->currentState.weapon == WP_SABER ? qtrue : qfalse);
		qboolean hasSecondWeap = (cent->ghoul2weapon2 != NULL ? qtrue : qfalse);

		qboolean weaponChanged = (cent->ghoul2weapon != curWeapG2 ? qtrue : qfalse);
		qboolean dualWeapNeeded = (dualFlagSet == qtrue && isSaberWeapon == qfalse && ps->weapon == WP_BRYAR_PISTOL ? qtrue : qfalse);
		qboolean dualWeapActive = (curWeapG2_2 != NULL ? qtrue : qfalse);
		qboolean dualMismatch = qfalse;
		qboolean extraDualActive = qfalse;

		// dualMismatch: we need a second weapon but current instance doesn't match
		if (dualWeapNeeded == qtrue && dualWeapActive == qtrue && cent->ghoul2weapon2 != curWeapG2_2)
		{
			dualMismatch = qtrue;
		}

		// extraDualActive: we have a second weapon but shouldn't (no dual flag or saber)
		if (hasSecondWeap == qtrue &&
			(dualFlagSet == qfalse || isSaberWeapon == qtrue))
		{
			extraDualActive = qtrue;
		}

		// a second gun left on the model: switching away from the dual pistols while the snapshot still had the dual flag
		// copied the new weapon's second instance too (dual blasters), and nothing removed it afterwards
		if (ps->weapon != WP_SABER && dualWeapNeeded == qfalse &&
			trap->G2API_HasGhoul2ModelOnIndex(&cent->ghoul2, 2))
		{
			extraDualActive = qtrue;
		}

		if (weaponChanged == qtrue || dualMismatch == qtrue || extraDualActive == qtrue)
		{
			needsUpdate = qtrue;
		}
	}

	if (needsUpdate == qtrue)
	{
		// Copy weapon models into the player ghoul2
		CG_CopyG2WeaponInstance(cent, ps->weapon, cent->ghoul2);
		cent->ghoul2weapon = CG_G2WeaponInstance(cent, ps->weapon);

		if (((cent->currentState.eFlags & EF3_DUAL_WEAPONS) != 0) &&
			ps->weapon == WP_BRYAR_PISTOL)
		{
			cent->ghoul2weapon2 = CG_G2WeaponInstance2(cent, ps->weapon);
		}
		else
		{
			cent->ghoul2weapon2 = NULL;
		}

		// Saber sound transitions
		if (cent->weapon == WP_SABER &&
			cent->weapon != ps->weapon &&
			ps->saberHolstered == qfalse)
		{
			// switching away from the saber
			if (cgs.clientinfo[ps->clientNum].saber[0].soundOff &&
				ps->saberHolstered == qfalse)
			{
				trap->S_StartSound(cent->lerpOrigin,
					cent->currentState.number,
					CHAN_AUTO,
					cgs.clientinfo[ps->clientNum].saber[0].soundOff);
			}

			if (cgs.clientinfo[ps->clientNum].saber[1].soundOff &&
				cgs.clientinfo[ps->clientNum].saber[1].model[0] &&
				ps->saberHolstered == qfalse)
			{
				trap->S_StartSound(cent->lerpOrigin,
					cent->currentState.number,
					CHAN_AUTO,
					cgs.clientinfo[ps->clientNum].saber[1].soundOff);
			}
		}
		else if (ps->weapon == WP_SABER &&
			cent->weapon != ps->weapon &&
			cent->saberWasInFlight == qfalse)
		{
			// switching to the saber
			if (cgs.clientinfo[ps->clientNum].saber[0].soundOn)
			{
				trap->S_StartSound(cent->lerpOrigin,
					cent->currentState.number,
					CHAN_AUTO,
					cgs.clientinfo[ps->clientNum].saber[0].soundOn);
			}

			if (cgs.clientinfo[ps->clientNum].saber[1].soundOn)
			{
				trap->S_StartSound(cent->lerpOrigin,
					cent->currentState.number,
					CHAN_AUTO,
					cgs.clientinfo[ps->clientNum].saber[1].soundOn);
			}

			BG_SI_SetDesiredLength(&cgs.clientinfo[ps->clientNum].saber[0], 0, -1);
			BG_SI_SetDesiredLength(&cgs.clientinfo[ps->clientNum].saber[1], 0, -1);
		}

		cent->weapon = ps->weapon;
	}
}

/*
===============================================================================
MovieDuels weapon / force wheel (MD team request)

Press the "Weapon Wheel" key (or "Force Wheel"): a radial overlay of the weapons the player carries, or (weapnext /
weapprev, the mouse wheel) the force powers he knows. As MD SP (cg_main.cpp) it does not take the keys: he keeps
moving, jumping, using the force. The mouse turn moves its pointer (the view turns only a little and is given back on
close); the key again or attack takes the pointed one, alt attack toggles a gun's "On Person" (cg_holsterHide). His
attack / alt attack are the wheel's while it is open and until let go after it closed. The server learns that from
his moves themselves (the top bits of the usercmd's weapon byte, CG_MDWheel_CmdFlags; bg_misc.c BG_MDWheel_UserCmd
takes them out of the move there and in the prediction), not from a client command: a dedicated server ignores a
client's second command within a second (sv_floodProtect). No slowdown in MP (the server's time is everyone's). The
key's old bind ("ui_openmenu ingameWeaponWheelMenu") opens this wheel too (CG_IncomingConsoleCommand).
===============================================================================
*/
#define MDW_MAX_ITEMS	40
#define MDW_PANEL		240.0f	// half size of the slice scene (virtual 480-high units, kept round on wide screens)
// the panel: a round, square crop of the MD team's art (WeaponWheelPanel.tga, 2048x1024, made for a stretched 16:9
// screen), glow and all: gfx/menus/weaponwheel/WeaponWheelPanelRound.tga (1024x1024, Claude_Edits pk3). Its gold rim's
// inner edge is 0.789 of its half size (284 / 360); that edge goes at MDW_ART_RIM, as the old art's rim
#define MDW_ART_RIM		181.0f
#define MDW_ART_HALF	(MDW_ART_RIM * 360.0f / 284.0f)
#define MDW_RIM			180.0f	// the slices reach the gold rim
#define MDW_INNER		106.0f	// the slices start here (inside it: the names)
#define MDW_RADIUS		146.0f	// the icon ring
#define MDW_ICON		28.0f
#define MDW_ICON_HOVER	38.0f
#define MDW_DEADZONE	30.0f	// pointer this close to the centre = nothing picked
#define MDW_POINTER_MAX	175.0f
#define MDW_SCENE_DIST	100.0f	// the slice polygons: a small 3D scene in front of a 90 degree camera
#define MDW_SENSITIVITY		0.15f	// the mouse sensitivity while the wheel is open (as SP)
#define MDW_POINTER_SCALE	20.0f	// pointer units per degree of that (reduced) turn (as SP)

// the wheel's bits sit above every weapon number in the usercmd's weapon byte
typedef char mdWheelWeaponsFit[WP_NUM_WEAPONS <= MDWHEEL_CMD_OPEN ? 1 : -1];

extern char* showPowersName[];

static struct
{
	qboolean open;
	int ring;		// 0 weapons, 1 force powers
	int holdKey;	// the key that opened the wheel (-1 none): a toggle key pressed again takes the pick, as MD SP
	qboolean keyLetGo;	// that key was let go since the wheel opened (its auto-repeat must not count as the second press)
	float px, py;	// the pointer, relative to the centre
	int hover;		// index in items[], -1 none
	int items[MDW_MAX_ITEMS];
	qboolean avail[MDW_MAX_ITEMS];	// carried / known (the others are shown faded and can't be picked)
	int numItems;
	qboolean fresh;		// opened since the last frame: the angles below not read yet
	int openAngles[3];	// the usercmd angles of the last move before it opened: the view is given back on close
	int lastAngles[3];
	int lastButtons;
	qboolean blockButtons;	// attack / alt attack belong to the wheel (also the press that closed it, until let go)
	qhandle_t panelShader, sliceShader;
	sfxHandle_t clickSound;
	qboolean forceLevelsKnown;	// the server told his force levels (CG_MDWheel_ForceLevels_f)
	int forceLevels[NUM_FORCE_POWERS];
	int forceLevelsAsked;		// cg.time when they may be asked for again (CG_MDWheel_Open)
} mdWheel;

// the server command "mdfplv <one digit per force power>" (g_active.c G_MDWheel_SendForceLevels): his force levels, for
// "Level: N" - the snapshots carry only levitation's, sight's and speed's
void CG_MDWheel_ForceLevels_f(void)
{
	const char* levels = CG_Argv(1);

	for (int i = 0; i < NUM_FORCE_POWERS; i++)
	{
		mdWheel.forceLevels[i] = levels[0] >= '0' && levels[0] <= '9' ? levels[0] - '0' : 0;
		if (levels[0])
		{
			levels++;
		}
	}
	mdWheel.forceLevelsKnown = qtrue;
}

// a force power's level: the server's (above), else the snapshot's
static int CG_MDWheel_ForceLevel(const int fp)
{
	if (fp < 0 || fp >= NUM_FORCE_POWERS)
	{
		return 0;
	}
	return mdWheel.forceLevelsKnown ? mdWheel.forceLevels[fp] : cg.predictedPlayerState.fd.forcePowerLevel[fp];
}

// the same for the datapad (cg_newDraw.c): the level of one of the powers of the player he sees. known: qfalse when only the
// snapshot's three are there yet - the server is asked then
int CG_ForcePowerLevel(const int fp, qboolean* known)
{
	const qboolean own = cg.snap && cg.snap->ps.clientNum == cg.clientNum ? qtrue : qfalse;

	if (own && !mdWheel.forceLevelsKnown && cg.time >= mdWheel.forceLevelsAsked)
	{
		trap->SendClientCommand("mdfplv");
		mdWheel.forceLevelsAsked = cg.time + 3000;
	}
	if (known)
	{
		*known = own && mdWheel.forceLevelsKnown ? qtrue : qfalse;
	}
	if (own || !cg.snap || fp < 0 || fp >= NUM_FORCE_POWERS)
	{
		return CG_MDWheel_ForceLevel(fp);
	}
	return cg.snap->ps.fd.forcePowerLevel[fp];
}

// a force power with a slot on the wheel: the passive ones are never selected (as ForcePower_Valid, cg_draw.c)
static qboolean CG_MDWheel_ForceSlot(const int fp)
{
	return fp >= 0 && fp < NUM_FORCE_POWERS && fp != FP_LEVITATION && fp != FP_SABER_OFFENSE && fp != FP_SABER_DEFENSE
		&& fp != FP_SABERTHROW ? qtrue : qfalse;
}

// SJE MP: the weapons on the wheel run from the stun baton to LAST_USEABLE_WEAPON (the emplaced gun / turret never)
#define MDW_FIRST_WEAPON	WP_STUN_BATON
#define MDW_LAST_WEAPON		LAST_USEABLE_WEAPON

// the weapons any player can carry: always on the wheel, faded when he doesn't carry them. The droideka's (NPC class
// weapon) and the old bryar are there only while he has them
static qboolean CG_MDWheel_PlayerWeapon(const int weapon)
{
	return weapon >= MDW_FIRST_WEAPON && weapon <= MDW_LAST_WEAPON && weapon != WP_DROIDEKA
		&& weapon != WP_BRYAR_OLD ? qtrue : qfalse;
}

// the weapon ring by type (as MD, SJE MP weapons), clockwise from the top: 0 saber and melee, 1 pistols, 2 rifles,
// 3 heavy weapons, 4 explosives
static int CG_MDWheel_WeaponGroup(const int weapon)
{
	switch (weapon)
	{
	case WP_SABER:
	case WP_MELEE:
	case WP_STUN_BATON:
	case WP_TUSKEN_STAFF:
	case WP_NOGHRI_STICK:
		return 0;
	case WP_BRYAR_PISTOL:
	case WP_BRYAR_OLD:
		return 1;
	case WP_BLASTER:
	case WP_DISRUPTOR:
	case WP_BOWCASTER:
	case WP_TUSKEN_RIFLE:
		return 2;
	case WP_THERMAL:
	case WP_TRIP_MINE:
	case WP_DET_PACK:
		return 4;
	default:
		return 3; // repeater, DEMP2, flechette, rocket launcher, concussion, Z-6, droideka
	}
}

// in a type the weapons follow MD SP's weapon numbers (the saber, the classic guns, melee before the stun baton, the
// tusken rifle after the bowcaster, then the new guns), as MD9's wheel (2026-12-10); SJE MP's weapons
static const int mdWheelWeaponOrder[] =
{
	WP_SABER, WP_BRYAR_PISTOL, WP_BLASTER, WP_DISRUPTOR, WP_BOWCASTER, WP_REPEATER, WP_DEMP2, WP_FLECHETTE,
	WP_ROCKET_LAUNCHER, WP_THERMAL, WP_TRIP_MINE, WP_DET_PACK, WP_CONCUSSION, WP_MELEE, WP_STUN_BATON, WP_BRYAR_OLD,
	WP_DROIDEKA, WP_TUSKEN_RIFLE, WP_TUSKEN_STAFF, WP_NOGHRI_STICK, WP_Z6_ROTARY_CANNON
};
// every wheel weapon once (a new one must go in there too)
typedef char mdWheelWeaponOrderComplete[ARRAY_LEN(mdWheelWeaponOrder) == MDW_LAST_WEAPON - MDW_FIRST_WEAPON + 1 ? 1 : -1];

// the force ring (as MD): neutral powers across the top, light side down the right, dark side down the left; SJE MP
// force powers
static const int mdWheelForceOrder[] =
{
	FP_ABSORB, FP_HEAL, FP_TEAM_HEAL, FP_PROTECT, FP_TELEPATHY, FP_LIGHTNING_STRIKE, FP_BLAST, FP_BLINDING, FP_PROJECTION,
	FP_STASIS, FP_SPEED, FP_PUSH, FP_PULL, FP_SEE, FP_GRASP, FP_REPULSE,
	FP_DRAIN, FP_LIGHTNING, FP_RAGE, FP_TEAM_FORCE, FP_GRIP, FP_DESTRUCTION, FP_FEAR, FP_DEADLYSIGHT, FP_INSANITY,
	FP_DARK_STASIS
};

// 0 neutral, 1 light, 2 dark (as the icon colours)
static int CG_MDWheel_ForceSide(const int fp)
{
	switch (fp)
	{
	case FP_ABSORB:
	case FP_HEAL:
	case FP_TEAM_HEAL:
	case FP_PROTECT:
	case FP_TELEPATHY:
	case FP_LIGHTNING_STRIKE:
	case FP_BLAST:
	case FP_BLINDING:
	case FP_PROJECTION:
		return 1;
	case FP_DRAIN:
	case FP_LIGHTNING:
	case FP_RAGE:
	case FP_TEAM_FORCE:
	case FP_GRIP:
	case FP_DESTRUCTION:
	case FP_FEAR:
	case FP_DEADLYSIGHT:
	case FP_INSANITY:
	case FP_DARK_STASIS:
		return 2;
	default:
		return 0;
	}
}

static void CG_MDWheel_AddItem(const int item, const qboolean avail)
{
	if (mdWheel.numItems < MDW_MAX_ITEMS)
	{
		mdWheel.avail[mdWheel.numItems] = avail;
		mdWheel.items[mdWheel.numItems++] = item;
	}
}

static void CG_MDWheel_AddWeapon(const int weapon)
{
	const qboolean owned = BG_HasWeapon(cg.predictedPlayerState.stats, weapon) ? qtrue : qfalse;
	if (owned || CG_MDWheel_PlayerWeapon(weapon))
	{
		CG_MDWheel_AddItem(weapon, owned);
	}
}

static void CG_MDWheel_AddForce(const int fp)
{
	CG_MDWheel_AddItem(fp, cg.snap->ps.fd.forcePowersKnown & 1 << fp ? qtrue : qfalse);
}

// every slot in a fixed place: all player weapons / all selectable force powers, carried / known or not.
// Slot 0 is straight up, the others follow clockwise
static void CG_MDWheel_BuildItems(void)
{
	mdWheel.numItems = 0;
	if (mdWheel.ring == 0)
	{
		// by type; in a type in SP's weapon order (the saber first: straight up)
		for (int group = 0; group <= 4; group++)
		{
			for (int i = 0; i < (int)ARRAY_LEN(mdWheelWeaponOrder); i++)
			{
				if (CG_MDWheel_WeaponGroup(mdWheelWeaponOrder[i]) == group)
				{
					CG_MDWheel_AddWeapon(mdWheelWeaponOrder[i]);
				}
			}
		}
	}
	else
	{
		int side[3][NUM_FORCE_POWERS] = { 0 };
		int count[3] = { 0, 0, 0 };
		for (int i = 0; i < (int)ARRAY_LEN(mdWheelForceOrder); i++)
		{
			const int fp = mdWheelForceOrder[i];
			if (CG_MDWheel_ForceSlot(fp))
			{
				const int s = CG_MDWheel_ForceSide(fp);
				side[s][count[s]++] = fp;
			}
		}
		// the middle neutral power straight up, the rest of them on to the right; the light side down the right; the
		// dark side up the left (its first power at the top); the first neutral powers back to the top
		const int mid = count[0] / 2;
		for (int k = mid; k < count[0]; k++)
		{
			CG_MDWheel_AddForce(side[0][k]);
		}
		for (int k = 0; k < count[1]; k++)
		{
			CG_MDWheel_AddForce(side[1][k]);
		}
		for (int k = count[2] - 1; k >= 0; k--)
		{
			CG_MDWheel_AddForce(side[2][k]);
		}
		for (int k = 0; k < mid; k++)
		{
			CG_MDWheel_AddForce(side[0][k]);
		}
	}
}

static void CG_MDWheel_UpdateHover(void)
{
	mdWheel.hover = -1;
	if (mdWheel.numItems <= 0 || mdWheel.px * mdWheel.px + mdWheel.py * mdWheel.py < MDW_DEADZONE * MDW_DEADZONE)
	{
		return;
	}
	// clockwise from straight up, item 0 at the top
	float a = atan2f(mdWheel.px, -mdWheel.py);
	if (a < 0.0f)
	{
		a += 2.0f * (float)M_PI;
	}
	const float step = 2.0f * (float)M_PI / (float)mdWheel.numItems;
	mdWheel.hover = (int)((a + step * 0.5f) / step) % mdWheel.numItems;
}

// (a menu or the console over it doesn't close it, as SP: it is there again when they go)
// Not in a cutscene or through another entity's eyes (a droid he steers, a security camera), as SP (in_camera,
// ps.viewEntity): CG_Draw2D draws neither the HUD nor the wheel then, so it was open unseen and took the attack presses.
// The move types as SP's "pm_type != PM_NORMAL": MP's jetpack (PM_JETPACK) and a gripped player (PM_FLOAT) are
// PM_NORMAL in SP, so only noclip, freeze, spectator and the intermissions keep it shut
extern qboolean CG_InServerCamera(void);
extern qboolean CG_InATST(void);
static qboolean CG_MDWheel_CanOpen(void)
{
	const int pmType = cg.predictedPlayerState.pm_type;
	int botClass;

	if (!cg.snap || cg.demoPlayback || cg.snap->ps.pm_flags & PMF_FOLLOW || cg.snap->ps.emplacedIndex
		|| (pmType != PM_NORMAL && pmType != PM_JETPACK && pmType != PM_FLOAT)
		|| cg.predictedPlayerState.stats[STAT_HEALTH] <= 0 || CG_InServerCamera() || CG_ViewEntityNum())
	{
		return qfalse;
	}
	botClass = cg_entities[cg.snap->ps.clientNum].currentState.botclass;
	if (botClass == BCLASS_SBD || botClass == BCLASS_DROIDEKA || CG_InATST()
		|| cg_entities[cg.snap->ps.clientNum].currentState.NPC_class == CLASS_ATST)
	{
		return qfalse;
	}
	return qtrue;
}

static void CG_MDWheel_GetCmd(usercmd_t* cmd)
{
	memset(cmd, 0, sizeof * cmd);
	trap->GetUserCmd(trap->GetCurrentCmdNumber(), cmd);
}

// the wheel's state for the server, in every move from the next one on (cg_view.c, the weapon of SetUserCmdValue):
// open, and whether attack / alt attack are the wheel's. The server and the prediction take it out of the move again
// (bg_misc.c BG_MDWheel_UserCmd), so both drop the same presses; the server gives the view's pitch back when it closes
int CG_MDWheel_CmdFlags(void)
{
	return (mdWheel.open ? MDWHEEL_CMD_OPEN : 0) | (mdWheel.blockButtons ? MDWHEEL_CMD_BUTTONS : 0);
}

static void CG_MDWheel_PickWeapon(const int num)
{
	// the checks of the weapon commands (CG_WeaponClean_f)
	if (cg.snap->ps.pm_flags & PMF_STUCK_TO_WALL || cg.snap->ps.emplacedIndex)
	{
		return;
	}
	if (!BG_HasWeapon(cg.snap->ps.stats, num) || !CG_WeaponSelectable(num))
	{
		return;
	}
	cg.weaponSelectTime = cg.time;
	if (cg.weaponSelect != num)
	{
		trap->S_MuteSound(cg.snap->ps.clientNum, CHAN_WEAPON);
	}
	cg.weaponSelect = num;
}

static void CG_MDWheel_Close(const qboolean pick)
{
	if (!mdWheel.open)
	{
		return;
	}
	mdWheel.open = qfalse;
	if (pick && cg.snap && mdWheel.hover >= 0 && mdWheel.hover < mdWheel.numItems && mdWheel.avail[mdWheel.hover])
	{
		const int item = mdWheel.items[mdWheel.hover];
		if (mdWheel.ring == 0)
		{
			CG_MDWheel_PickWeapon(item);
		}
		else if (cg.snap->ps.fd.forcePowersKnown & 1 << item)
		{
			cg.forceSelect = item;
			cg.forceSelectTime = cg.time;
		}
	}

	// the view where it was when the wheel opened (as SP): the yaw here (the engine's forced view angle; it takes the
	// world yaw), the pitch by the server (the client has no way to set it; g_active.c G_MDWheel_Move). Not when he
	// died or became a spectator: the spawn / the camera sets his view
	if (!mdWheel.fresh && cg.snap && cg.predictedPlayerState.stats[STAT_HEALTH] > 0
		&& cg.predictedPlayerState.pm_type != PM_SPECTATOR && cg.predictedPlayerState.pm_type != PM_INTERMISSION)
	{
		vec3_t angles;

		VectorCopy(cg.predictedPlayerState.viewangles, angles);
		angles[YAW] = AngleNormalize360(SHORT2ANGLE(mdWheel.openAngles[YAW]) + SHORT2ANGLE(cg.snap->ps.delta_angles[YAW]));
		trap->SetClientForceAngle(cg.time + 1000, angles);
	}
}

static void CG_MDWheel_Open(const int holdKey, const int ring)
{
	if (mdWheel.open || !CG_MDWheel_CanOpen())
	{
		return;
	}
	if (!mdWheel.panelShader)
	{
		// the MD team's panel art and the slice shader (shaders/md_weaponwheel.shader, MD Claude pk3)
		mdWheel.panelShader = trap->R_RegisterShaderNoMip("gfx/menus/weaponwheel/WeaponWheelPanelRound");
		mdWheel.sliceShader = trap->R_RegisterShaderNoMip("gfx/menus/weaponwheel/slice");
		mdWheel.clickSound = trap->S_RegisterSound("sound/interface/button1.wav");
	}
	// his force levels: the server sends them when they change; a cgame started again (vid_restart) has missed them, so it
	// asks (not more often: a dedicated server ignores a second client command within a second, sv_floodProtect)
	if (!mdWheel.forceLevelsKnown && cg.time >= mdWheel.forceLevelsAsked)
	{
		trap->SendClientCommand("mdfplv");
		mdWheel.forceLevelsAsked = cg.time + 3000;
	}
	// its angles / buttons from the move made this frame (CG_MDWheel_Frame): the last one without the wheel's bits, the
	// server takes the pitch from the same move
	mdWheel.fresh = qtrue;
	mdWheel.open = qtrue;
	mdWheel.ring = ring;
	mdWheel.holdKey = holdKey;
	mdWheel.keyLetGo = qfalse;
	mdWheel.px = mdWheel.py = 0.0f;
	mdWheel.hover = -1;
	mdWheel.blockButtons = qtrue;
}

// the same key (letters in either case: a bind names the capital, the key sends the small letter)
static qboolean CG_MDWheel_SameKey(const int a, const int b)
{
	if (a <= 0 || b <= 0)
	{
		return qfalse;
	}
	return a == b || (a < 128 && b < 128 && tolower(a) == tolower(b)) ? qtrue : qfalse;
}

// a wheel key pressed: as MD SP's wheel keys (the "uimenu ingame...wheelMenu" binds) a press opens it and the next
// press of a wheel key takes the pick. Held down, the key's auto-repeat comes as more presses: they don't count until
// it was let go once
static void CG_MDWheel_KeyPress(const int key, const int ring)
{
	if (!mdWheel.open)
	{
		CG_MDWheel_Open(key, ring);
	}
	else if (mdWheel.keyLetGo || !CG_MDWheel_SameKey(key, mdWheel.holdKey))
	{
		CG_MDWheel_Close(qtrue);
	}
}

// "+md_wheel" / "-md_wheel" (the Controls row "Weapon Wheel"; a key's +command passes its key number), as SP's: held
// open, the pick on letting go (DH 2026-12-10). Pressed while the wheel is open already (another key opened it) it does
// nothing, and letting it go takes the pick, as SP
void CG_MDWheel_Down_f(void)
{
	if (!mdWheel.open)
	{
		CG_MDWheel_Open(trap->Cmd_Argc() > 1 ? atoi(CG_Argv(1)) : -1, 0);
	}
}

void CG_MDWheel_Up_f(void)
{
	CG_MDWheel_Close(qtrue);
}

// "+md_forcewheel" / "-md_forcewheel" (the Controls row "Force Wheel", MP's own) and "md_wheel_open" (what an old
// "ui_openmenu ingameWeaponWheelMenu" bind is turned into, CG_IncomingConsoleCommand) stay toggles, as SP's wheel menu
// binds: the wheel stays open when the key is let go (DH 2026-10-13: "the same as the sp system")
void CG_MDWheel_ForceDown_f(void)
{
	CG_MDWheel_KeyPress(trap->Cmd_Argc() > 1 ? atoi(CG_Argv(1)) : -1, 1);
}

void CG_MDWheel_ForceUp_f(void)
{
	if (mdWheel.open && trap->Cmd_Argc() > 1 && CG_MDWheel_SameKey(atoi(CG_Argv(1)), mdWheel.holdKey))
	{
		mdWheel.keyLetGo = qtrue;
	}
}

void CG_MDWheel_Open_f(void)
{
	CG_MDWheel_KeyPress(trap->Key_GetKey("ui_openmenu ingameWeaponWheelMenu"), 0);
}

// weapnext / weapprev (the mouse wheel) switch the rings while the wheel is open (as SP)
qboolean CG_MDWheel_SwitchRing(void)
{
	if (!mdWheel.open)
	{
		return qfalse;
	}
	mdWheel.ring ^= 1;
	mdWheel.hover = -1;
	trap->S_StartLocalSound(mdWheel.clickSound, CHAN_LOCAL_SOUND);
	return qtrue;
}

// the mouse sensitivity scale while the wheel is open (cg_view.c, SetUserCmdValue)
float CG_MDWheel_SensitivityScale(void)
{
	return mdWheel.open ? MDW_SENSITIVITY : 1.0f;
}

// a new map / the cgame closing (vid_restart too): the wheel is gone
void CG_MDWheel_Reset(void)
{
	mdWheel.open = qfalse;
	mdWheel.fresh = qfalse;
	mdWheel.blockButtons = qfalse;
	mdWheel.forceLevelsKnown = qfalse;
	mdWheel.forceLevelsAsked = 0;
	mdWheel.panelShader = 0; // registered again (a vid_restart can change the renderer's handles)
}

static void CG_MDWheel_ToggleOnPerson(const int weapon)
{
	// grenades / mines / det packs are never drawn on the body (as the old wheel)
	if (weapon <= WP_NONE || weapon == WP_MELEE || weapon == WP_SABER || weapon >= 32 ||
		weapon == WP_THERMAL || weapon == WP_TRIP_MINE || weapon == WP_DET_PACK)
	{
		return;
	}
	const unsigned int mask = (unsigned int)strtoul(cg_holsterHide.string, NULL, 16) ^ 1u << weapon;
	trap->Cvar_Set("cg_holsterHide", mask ? va("%x", mask) : "");
	trap->Cvar_Update(&cg_holsterHide);
	trap->S_StartLocalSound(mdWheel.clickSound, CHAN_LOCAL_SOUND);
}

// every frame, before the usercmd values are sent (cg_view.c): the turn moves the pointer, the attack buttons pick /
// toggle On Person (as SP's CG_MDWheel_Frame)
void CG_MDWheel_Frame(void)
{
	usercmd_t cmd;

	if (!mdWheel.open)
	{
		if (mdWheel.blockButtons)
		{
			// the attack press that closed the wheel doesn't fire: the buttons stay the wheel's until let go
			CG_MDWheel_GetCmd(&cmd);
			if (!(cmd.buttons & (BUTTON_ATTACK | BUTTON_ALT_ATTACK)))
			{
				mdWheel.blockButtons = qfalse;
			}
		}
		return;
	}
	if (!CG_MDWheel_CanOpen())
	{
		CG_MDWheel_Close(qfalse);
		return;
	}

	CG_MDWheel_GetCmd(&cmd);
	if (mdWheel.fresh)
	{
		mdWheel.fresh = qfalse;
		for (int i = 0; i < 3; i++)
		{
			mdWheel.openAngles[i] = mdWheel.lastAngles[i] = cmd.angles[i];
		}
		mdWheel.lastButtons = cmd.buttons;
	}

	// the wheel key let go (the "-" command doesn't come when a menu took the key)
	if (mdWheel.holdKey > 0 && !trap->Key_IsDown(mdWheel.holdKey))
	{
		mdWheel.keyLetGo = qtrue;
	}

	mdWheel.px -= AngleSubtract(SHORT2ANGLE(cmd.angles[YAW]), SHORT2ANGLE(mdWheel.lastAngles[YAW])) * MDW_POINTER_SCALE;
	mdWheel.py += AngleSubtract(SHORT2ANGLE(cmd.angles[PITCH]), SHORT2ANGLE(mdWheel.lastAngles[PITCH])) * MDW_POINTER_SCALE;
	for (int i = 0; i < 3; i++)
	{
		mdWheel.lastAngles[i] = cmd.angles[i];
	}
	const float d = sqrtf(mdWheel.px * mdWheel.px + mdWheel.py * mdWheel.py);
	if (d > MDW_POINTER_MAX)
	{
		mdWheel.px *= MDW_POINTER_MAX / d;
		mdWheel.py *= MDW_POINTER_MAX / d;
	}

	CG_MDWheel_BuildItems();
	CG_MDWheel_UpdateHover();

	const int pressed = cmd.buttons & ~mdWheel.lastButtons;
	mdWheel.lastButtons = cmd.buttons;
	if (pressed & BUTTON_ATTACK)
	{
		CG_MDWheel_Close(qtrue);
	}
	else if (pressed & BUTTON_ALT_ATTACK && mdWheel.ring == 0 && mdWheel.hover >= 0 && mdWheel.hover < mdWheel.numItems
		&& mdWheel.avail[mdWheel.hover])
	{
		CG_MDWheel_ToggleOnPerson(mdWheel.items[mdWheel.hover]);
	}
}

// the weapon's name as SP's wheel shows it: SP's string (sp_ingame.str, loaded in MP too) of SP's item for that weapon.
// MP's own names (MD_MP_GAME) only where SP has none; the new guns' MP item names ("battledroid", "Westar_if") have no
// string at all
static const char* CG_MDWheel_WeaponName(const int weapon)
{
	static const char* spName[WP_NUM_WEAPONS] =
	{
		NULL, "WEAPON_STUN_BATON", "WEAPON_MELEE", "WEAPON_SABER", "WEAPON_BLASTER_PISTOL", "WEAPON_BLASTER",
		"WEAPON_DISRUPTOR", "WEAPON_BOWCASTER", "WEAPON_REPEATER", "WEAPON_DEMP2", "WEAPON_FLECHETTE",
		"WEAPON_ROCKET_LAUNCHER", "WEAPON_THERMAL", "WEAPON_TRIP_MINE", "WEAPON_DET_PACK", "WEAPON_CONCUSSION_RIFLE",
		NULL /* droideka */, "WEAPON_Z6ROTARYCANNON", "WEAPON_NOGHRI_STICK", "WEAPON_TUSKEN_RIFLE", "WEAPON_TUSKEN_STAFF",
		"WEAPON_BRYAR_PISTOL" /* the old bryar: SP's bryar pistol */, NULL, NULL, NULL /* AT-ST main */, NULL /* AT-ST side */
	};
	static char text[256];
	char key[256] = { 0 };

	if (weapon <= WP_NONE || weapon >= WP_NUM_WEAPONS || !cg_weapons[weapon].item)
	{
		return "";
	}
	if (spName[weapon] && (trap->SE_GetStringTextString(va("SP_INGAME_%s", spName[weapon]), text, sizeof text)
		|| trap->SE_GetStringTextString(va("MD_MP_GAME_%s", spName[weapon]), text, sizeof text)))
	{
		return text;
	}
	Q_strncpyz(key, cg_weapons[weapon].item->classname, sizeof key);
	if (trap->SE_GetStringTextString(va("MD_MP_GAME_%s", Q_strupr(key)), text, sizeof text))
	{
		return text;
	}
	return cg_weapons[weapon].item->classname;
}
// one name (or none) for every weapon
typedef char mdWheelWeaponNamesComplete[WP_NUM_WEAPONS == 26 ? 1 : -1]; // SJE MP's 26 weapon numbers

static const char* CG_MDWheel_ForceName(const int fp)
{
	static char text[256];

	if (!showPowersName[fp])
	{
		return "";
	}
	if (trap->SE_GetStringTextString(va("MD_MP_GAME_%s", showPowersName[fp]), text, sizeof text)
		|| trap->SE_GetStringTextString(va("SP_INGAME_%s", showPowersName[fp]), text, sizeof text)
		|| trap->SE_GetStringTextString(showPowersName[fp], text, sizeof text)) // DARKSTASIS_NAME
	{
		return text;
	}
	return showPowersName[fp];
}

int MenuFontToHandle(int i_menu_font); // cg_draw.c

static void CG_MDWheel_CenterText(const float y, float scale, vec4_t color, const char* text, const float ax)
{
	if (text && text[0])
	{
		// long names are scaled down to stay inside the inner ring (menu font, as MD8 / SP, 2026-11-05)
		const qhandle_t font = cgs.media.qhFontMenu ? cgs.media.qhFontMenu : MenuFontToHandle(FONT_SMALL);
		const float maxWidth = 190.0f * ax;
		const float originalScale = scale;
		float width = 0;

		if (!cgs.media.qhFontMenu)
		{// no albertus_bold: the small font at about the old size
			scale *= 4.0f;
		}
		width = (float)trap->R_Font_StrLenPixels(text, font, scale);
		if (width > maxWidth)
		{
			scale *= maxWidth / width;
			width = (float)trap->R_Font_StrLenPixels(text, font, scale);
		}
		{
			// Move scaled-down text slightly lower to maintain visual centring.
			const float scaleDifference = cgs.media.qhFontMenu ? originalScale - scale : 0.0f;
			const float adjustedY = y + scaleDifference * 70.0f;

			trap->R_Font_DrawString((int)(320.0f - width * 0.5f), (int)adjustedY, text, color, font, -1,
				scale);
		}
	}
}

// a point of the wheel (x right, y up, virtual 480-high units from the centre) in the slice scene
static void CG_MDWheel_VertXY(polyVert_t* v, const float x, const float y, const vec4_t c)
{
	const float k = MDW_SCENE_DIST / MDW_PANEL;
	v->xyz[0] = MDW_SCENE_DIST;
	v->xyz[1] = -x * k;
	v->xyz[2] = y * k;
	v->st[0] = v->st[1] = 0.0f;
	for (int i = 0; i < 4; i++)
	{
		v->modulate[i] = (byte)(Com_Clamp(0.0f, 1.0f, c[i]) * 255.0f);
	}
}

// radius r at angle a (radians, clockwise from straight up)
static void CG_MDWheel_Vert(polyVert_t* v, const float r, const float a, const vec4_t c)
{
	CG_MDWheel_VertXY(v, sinf(a) * r, cosf(a) * r, c);
}

// a ring sector from angle a0 to a1, radius r0 (colour c0) to r1 (c1): the colours blend across it
static void CG_MDWheel_Sector(const float r0, const float r1, const float a0, const float a1, const vec4_t c0,
	const vec4_t c1)
{
	const float maxStep = 1.0f * (float)M_PI / 180.0f; // 1 degree: smooth arcs
	int steps = (int)ceilf(fabsf(a1 - a0) / maxStep);
	if (steps < 1)
	{
		steps = 1;
	}
	for (int s = 0; s < steps; s++)
	{
		polyVert_t v[4] = { 0 };
		const float s0 = a0 + (a1 - a0) * (float)s / (float)steps;
		const float s1 = a0 + (a1 - a0) * (float)(s + 1) / (float)steps;
		CG_MDWheel_Vert(&v[0], r0, s0, c0);
		CG_MDWheel_Vert(&v[1], r1, s0, c1);
		CG_MDWheel_Vert(&v[2], r1, s1, c1);
		CG_MDWheel_Vert(&v[3], r0, s1, c0);
		trap->R_AddPolysToScene(mdWheel.sliceShader, 4, v, 1);
	}
}

// a straight line out from the centre at angle a, from r0 to r1, w wide
static void CG_MDWheel_Spoke(const float a, const float r0, const float r1, const float w, const vec4_t c)
{
	polyVert_t v[4] = { 0 };
	const float sx = sinf(a), sy = cosf(a);
	const float tx = sy * w * 0.5f, ty = -sx * w * 0.5f; // across the line
	CG_MDWheel_VertXY(&v[0], sx * r0 - tx, sy * r0 - ty, c);
	CG_MDWheel_VertXY(&v[1], sx * r1 - tx, sy * r1 - ty, c);
	CG_MDWheel_VertXY(&v[2], sx * r1 + tx, sy * r1 + ty, c);
	CG_MDWheel_VertXY(&v[3], sx * r0 + tx, sy * r0 + ty, c);
	trap->R_AddPolysToScene(mdWheel.sliceShader, 4, v, 1);
}

// the colour c with no alpha
static void CG_MDWheel_Clear(vec4_t out, const vec4_t c)
{
	out[0] = c[0];
	out[1] = c[1];
	out[2] = c[2];
	out[3] = 0.0f;
}

// a line out from the centre with soft sides: a solid core w wide and f either side fading to nothing (no jagged edges)
static void CG_MDWheel_SoftSpoke(const float a, const float r0, const float r1, const float w, const float f,
	const vec4_t c)
{
	const float sx = sinf(a), sy = cosf(a);
	const float nx = sy, ny = -sx; // across the line
	vec4_t clear = { 0 };
	CG_MDWheel_Clear(clear, c);
	CG_MDWheel_Spoke(a, r0, r1, w, c);
	for (int side = -1; side <= 1; side += 2)
	{
		polyVert_t v[4] = { 0 };
		const float o0 = (float)side * w * 0.5f, o1 = (float)side * (w * 0.5f + f);
		CG_MDWheel_VertXY(&v[0], sx * r0 + nx * o0, sy * r0 + ny * o0, c);
		CG_MDWheel_VertXY(&v[1], sx * r1 + nx * o0, sy * r1 + ny * o0, c);
		CG_MDWheel_VertXY(&v[2], sx * r1 + nx * o1, sy * r1 + ny * o1, clear);
		CG_MDWheel_VertXY(&v[3], sx * r0 + nx * o1, sy * r0 + ny * o1, clear);
		trap->R_AddPolysToScene(mdWheel.sliceShader, 4, v, 1);
	}
}

// a ring band from r0 to r1 with soft edges: f inside and outside fading to nothing
static void CG_MDWheel_SoftArc(const float r0, const float r1, const float f, const float a0, const float a1,
	const vec4_t c)
{
	vec4_t clear = { 0 };
	CG_MDWheel_Clear(clear, c);
	CG_MDWheel_Sector(r0, r1, a0, a1, c, c);
	CG_MDWheel_Sector(r0 - f, r0, a0, a1, clear, c);
	CG_MDWheel_Sector(r1, r1 + f, a0, a1, c, clear);
}

// slot n's slice (Outer Worlds style): a soft gradient getting stronger towards the rim, a brighter band along the rim,
// and soft edges
static void CG_MDWheel_Slice(const int n, const vec3_t rgb, const float alphaIn, const float alphaOut,
	const float edgeAlpha)
{
	const float band = 14.0f; // the brighter band inside the rim
	const float step = 2.0f * (float)M_PI / (float)mdWheel.numItems;
	const float a0 = ((float)n - 0.5f) * step, a1 = ((float)n + 0.5f) * step;
	vec4_t cIn = { 0 }, cOut = { 0 }, cBand = { 0 }, cEdge = { 0 };

	VectorCopy(rgb, cIn);
	VectorCopy(rgb, cOut);
	VectorCopy(rgb, cBand);
	VectorCopy(rgb, cEdge);
	cIn[3] = alphaIn;
	cOut[3] = alphaOut;
	cBand[3] = alphaOut + (edgeAlpha - alphaOut) * 0.4f;
	cEdge[3] = edgeAlpha;
	CG_MDWheel_Sector(MDW_INNER, MDW_RIM - band, a0, a1, cIn, cOut);
	CG_MDWheel_Sector(MDW_RIM - band, MDW_RIM, a0, a1, cOut, cBand);
	if (edgeAlpha > 0.0f)
	{
		CG_MDWheel_SoftArc(MDW_RIM - 2.4f, MDW_RIM, 0.9f, a0, a1, cEdge); // along the rim
		CG_MDWheel_SoftArc(MDW_INNER, MDW_INNER + 1.2f, 0.9f, a0, a1, cEdge); // the inner end
		if (mdWheel.numItems > 1)
		{
			CG_MDWheel_SoftSpoke(a0, MDW_INNER, MDW_RIM, 1.2f, 0.9f, cEdge);
			CG_MDWheel_SoftSpoke(a1, MDW_INNER, MDW_RIM, 1.2f, 0.9f, cEdge);
		}
	}
}

// the dividers and the slices, drawn as polygons in a small scene over the panel (square in pixels: round anywhere)
static void CG_MDWheel_DrawSlices(const int current)
{
	// the panel's gold rim, #ab7e2e (MD team 2026-10-29)
	static const vec3_t rim = { 171.0f / 255.0f, 126.0f / 255.0f, 46.0f / 255.0f };
	static const vec3_t greyRgb = { 0.62f, 0.62f, 0.62f };
	static const vec4_t divider = { 171.0f / 255.0f, 126.0f / 255.0f, 46.0f / 255.0f, 0.5f };
	refdef_t rd = { 0 };

	if (!mdWheel.sliceShader || mdWheel.numItems <= 0 || cgs.glconfig.vidHeight <= 0)
	{
		return;
	}
	trap->R_ClearScene();
	if (mdWheel.numItems > 1)
	{
		const float step = 2.0f * (float)M_PI / (float)mdWheel.numItems;
		for (int n = 0; n < mdWheel.numItems; n++)
		{
			CG_MDWheel_SoftSpoke(((float)n + 0.5f) * step, MDW_INNER, MDW_RIM, 0.7f, 0.8f, divider);
		}
	}
	for (int n = 0; n < mdWheel.numItems; n++)
	{
		if (mdWheel.items[n] == current && mdWheel.avail[n] && n != mdWheel.hover)
		{
			CG_MDWheel_Slice(n, rim, 0.03f, 0.2f, 0.55f); // the one in hand: a fainter slice
		}
	}
	if (mdWheel.hover >= 0 && mdWheel.hover < mdWheel.numItems)
	{
		if (mdWheel.avail[mdWheel.hover])
		{
			CG_MDWheel_Slice(mdWheel.hover, rim, 0.08f, 0.55f, 1.0f);
		}
		else
		{
			CG_MDWheel_Slice(mdWheel.hover, greyRgb, 0.03f, 0.2f, 0.45f); // can't be picked
		}
	}

	memset(&rd, 0, sizeof rd);
	rd.rdflags = RDF_NOWORLDMODEL;
	AxisClear(rd.viewaxis);
	rd.fov_x = rd.fov_y = 90.0f;
	rd.width = rd.height = (int)(2.0f * MDW_PANEL * (float)cgs.glconfig.vidHeight / 480.0f);
	rd.x = (cgs.glconfig.vidWidth - rd.width) / 2;
	rd.y = (cgs.glconfig.vidHeight - rd.height) / 2;
	rd.time = cg.time;
	trap->R_RenderScene(&rd);
}

// a soft dark disc (radius r, centre x, y in wheel units, y up) over an icon
static void CG_MDWheel_DarkDisc(const float x, const float y, const float r, const float alpha)
{
	const int steps = 32;
	vec4_t dark = { 0.0f, 0.0f, 0.0f, 0.0f };
	vec4_t clear = { 0.0f, 0.0f, 0.0f, 0.0f };
	dark[3] = alpha;
	for (int i = 0; i < steps; i++)
	{
		const float a0 = 2.0f * (float)M_PI * (float)(i) / (float)(steps), a1 = 2.0f * (float)M_PI * (float)(i + 1) / (float)(steps);
		polyVert_t v[4] = { 0 };
		// the solid middle
		CG_MDWheel_VertXY(&v[0], x, y, dark);
		CG_MDWheel_VertXY(&v[1], x + sinf(a0) * r * 0.85f, y + cosf(a0) * r * 0.85f, dark);
		CG_MDWheel_VertXY(&v[2], x + sinf(a1) * r * 0.85f, y + cosf(a1) * r * 0.85f, dark);
		trap->R_AddPolysToScene(mdWheel.sliceShader, 3, v, 1);
		// the soft edge
		CG_MDWheel_VertXY(&v[0], x + sinf(a0) * r * 0.85f, y + cosf(a0) * r * 0.85f, dark);
		CG_MDWheel_VertXY(&v[1], x + sinf(a0) * r * 1.05f, y + cosf(a0) * r * 1.05f, clear);
		CG_MDWheel_VertXY(&v[2], x + sinf(a1) * r * 1.05f, y + cosf(a1) * r * 1.05f, clear);
		trap->R_AddPolysToScene(mdWheel.sliceShader, 3, v, 1);
		CG_MDWheel_VertXY(&v[0], x + sinf(a0) * r * 0.85f, y + cosf(a0) * r * 0.85f, dark);
		CG_MDWheel_VertXY(&v[1], x + sinf(a1) * r * 1.05f, y + cosf(a1) * r * 1.05f, clear);
		CG_MDWheel_VertXY(&v[2], x + sinf(a1) * r * 0.85f, y + cosf(a1) * r * 0.85f, dark);
		trap->R_AddPolysToScene(mdWheel.sliceShader, 3, v, 1);
	}
}

extern qhandle_t cg_forceIconsOff[NUM_FORCE_POWERS]; // cg_main.c

// a force power not known is drawn with its dimmed copy (gfx/menus/weaponwheel/off/<icon>, shaders/md_wheelicons.shader:
// the same picture, but it takes the draw colour), as SP's wheel. Only when that shader is missing does the dark disc
// below go over it: the disc is round and the icons' corners stuck out of it (white dots, Jace 2026-11-05)
static qboolean CG_MDWheel_OffIcon(const int n)
{
	const int power = mdWheel.ring == 1 && n >= 0 && n < mdWheel.numItems ? mdWheel.items[n] : -1;
	return power >= 0 && power < NUM_FORCE_POWERS && cg_forceIconsOff[power] ? qtrue : qfalse;
}

// the force powers not known, greyed out as the weapons not carried: their icons' shaders ignore the draw colour (they
// stayed bright), so a dark disc goes over each, drawn after the icons (Jace 2026-10-29)
static void CG_MDWheel_GreyUnknownForce(const float iconSize)
{
	int dark = 0;
	if (mdWheel.ring != 1 || !mdWheel.sliceShader || mdWheel.numItems <= 0 || cgs.glconfig.vidHeight <= 0)
	{
		return;
	}
	trap->R_ClearScene();
	for (int n = 0; n < mdWheel.numItems; n++)
	{
		if (mdWheel.avail[n] || CG_MDWheel_OffIcon(n))
		{
			continue;
		}
		const float a = 2.0f * (float)M_PI * (float)(n) / (float)(mdWheel.numItems);
		const float size = n == mdWheel.hover ? iconSize * MDW_ICON_HOVER / MDW_ICON : iconSize;
		CG_MDWheel_DarkDisc(sinf(a) * MDW_RADIUS, cosf(a) * MDW_RADIUS, size * 0.5f, 0.68f);
		dark++;
	}
	if (!dark)
	{
		return;
	}
	refdef_t rd = { 0 };
	memset(&rd, 0, sizeof rd);
	rd.rdflags = RDF_NOWORLDMODEL;
	AxisClear(rd.viewaxis);
	rd.fov_x = rd.fov_y = 90.0f;
	rd.width = rd.height = (int)(2.0f * MDW_PANEL * (float)(cgs.glconfig.vidHeight) / 480.0f);
	rd.x = (cgs.glconfig.vidWidth - rd.width) / 2;
	rd.y = (cgs.glconfig.vidHeight - rd.height) / 2;
	rd.time = cg.time;
	trap->R_RenderScene(&rd);
}

void CG_DrawMDWheel(void)
{
	static vec4_t dim = { 0.0f, 0.0f, 0.0f, 0.35f };
	static vec4_t gold = { 0.875f, 0.718f, 0.121f, 1.0f };
	static vec4_t white = { 1.0f, 1.0f, 1.0f, 1.0f };
	static vec4_t grey = { 0.7f, 0.7f, 0.7f, 0.9f };
	static vec4_t greyed = { 0.5f, 0.5f, 0.5f, 0.85f };

	// (CG_MDWheel_Frame closes it when he dies; a menu or the console over it doesn't, as SP)
	if (!mdWheel.open || mdWheel.fresh)
	{
		return;
	}

	CG_MDWheel_BuildItems();
	CG_MDWheel_UpdateHover();

	// the 640x480 screen is stretched to the window: squeeze x to keep the wheel round
	const float ax = cgs.glconfig.vidWidth > 0 && cgs.glconfig.vidHeight > 0
		? (float)cgs.glconfig.vidHeight * 640.0f / ((float)cgs.glconfig.vidWidth * 480.0f) : 1.0f;
	const float mx = 320.0f, my = 240.0f;
	const unsigned int hidden = (unsigned int)strtoul(cg_holsterHide.string, NULL, 16);
	const int current = mdWheel.ring == 0 ? cg.weaponSelect : cg.forceSelect;
	// the icons get smaller when many share the ring
	const float slotArc = mdWheel.numItems > 0 ? 2.0f * (float)M_PI * MDW_RADIUS / (float)mdWheel.numItems : MDW_ICON;
	const float iconSize = slotArc * 0.82f < MDW_ICON ? slotArc * 0.82f : MDW_ICON;

	CG_FillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, dim);
	trap->R_SetColor(NULL);
	CG_DrawPic(mx - MDW_ART_HALF * ax, my - MDW_ART_HALF, 2.0f * MDW_ART_HALF * ax, 2.0f * MDW_ART_HALF, mdWheel.panelShader);
	CG_MDWheel_DrawSlices(current);

	for (int n = 0; n < mdWheel.numItems; n++)
	{
		const int item = mdWheel.items[n];
		const float a = 2.0f * (float)M_PI * (float)n / (float)mdWheel.numItems;
		const float size = n == mdWheel.hover ? iconSize * MDW_ICON_HOVER / MDW_ICON : iconSize;
		const float x = mx + sinf(a) * MDW_RADIUS * ax, y = my - cosf(a) * MDW_RADIUS;
		qhandle_t icon = 0;
		vec4_t color = { 1.0f, 1.0f, 1.0f, 1.0f };

		if (mdWheel.ring == 0)
		{
			CG_RegisterWeapon(item);
			const qboolean usable = mdWheel.avail[n] && CG_WeaponSelectable(item) && CG_WeaponCheck(item);
			icon = usable || !mdWheel.avail[n] ? cgs.media.weaponIcons[item] : cgs.media.weaponIcons_NA[item];
			if (!mdWheel.avail[n])
			{
				color[3] = 0.25f; // not carried
			}
			else if (!usable)
			{
				color[3] = 0.5f;
			}
			// MD 2026-11-06: no red tint on a weapon whose holster is off (the Holster text says it)
		}
		else
		{
			icon = cgs.media.forcePowerIcons[item];
			if (!mdWheel.avail[n])
			{
				// not known: faded as a weapon not carried, with the icon's dimmed copy (it takes the colour; the
				// normal icon's shader ignores it), as SP
				if (CG_MDWheel_OffIcon(n))
				{
					icon = cg_forceIconsOff[item];
					color[0] = color[1] = color[2] = 0.6f;
					color[3] = 0.45f;
				}
				else
				{
					color[0] = color[1] = color[2] = 0.45f;
					color[3] = 0.4f;
				}
			}
		}

		if (icon)
		{
			trap->R_SetColor(color);
			CG_DrawPic(x - size * 0.5f * ax, y - size * 0.5f, size * ax, size, icon);
		}
	}
	trap->R_SetColor(NULL);
	CG_MDWheel_GreyUnknownForce(iconSize);

	// the centre: ring name, the pointed item, its ammo / On Person (or why it can't be picked), the controls
	CG_MDWheel_CenterText(my - 86.0f, 0.15f, gold, mdWheel.ring == 0 ? "WEAPONS" : "FORCE POWERS", ax);
	if (mdWheel.numItems == 0)
	{
		CG_MDWheel_CenterText(my - 26.0f, 0.15f, grey, mdWheel.ring == 0 ? "No Weapons" : "No Force Powers", ax);
	}
	else if (mdWheel.hover >= 0)
	{
		const int item = mdWheel.items[mdWheel.hover];
		const qboolean avail = mdWheel.avail[mdWheel.hover];
		if (mdWheel.ring == 0)
		{
			CG_MDWheel_CenterText(my - 26.0f, 0.15f, avail ? white : greyed, CG_MDWheel_WeaponName(item), ax);
			if (!avail)
			{
				CG_MDWheel_CenterText(my - 2.0f, 0.13f, greyed, "Not Carried", ax);
			}
			else
			{
				if (weaponData[item].ammoIndex != AMMO_NONE)
				{
					CG_MDWheel_CenterText(my - 2.0f, 0.13f, grey,
						va("Ammo: %d", cg.predictedPlayerState.ammo[weaponData[item].ammoIndex]), ax);
				}
				// (the holster mask has 32 bits: the SBD's arm, weapon 32, has no On Person - CG_MDWheel_ToggleOnPerson)
				if (item != WP_MELEE && item != WP_SABER && item != WP_THERMAL && item != WP_TRIP_MINE && item != WP_DET_PACK
					&& item < 32)
				{
					CG_MDWheel_CenterText(my + 20.0f, 0.13f, grey,
						hidden & 1u << item ? "Holster: Disabled" : "Holster: Enabled", ax);
				}
			}
		}
		else
		{
			CG_MDWheel_CenterText(my - 26.0f, 0.15f, avail ? white : greyed, CG_MDWheel_ForceName(item), ax);
			if (!avail)
			{
				CG_MDWheel_CenterText(my - 2.0f, 0.13f, greyed, "Not Known", ax);
			}
			else
			{
				CG_MDWheel_CenterText(my - 2.0f, 0.13f, grey, va("Level: %d", CG_MDWheel_ForceLevel(item)), ax);
			}
		}
	}
	CG_MDWheel_CenterText(my + 56.0f, 0.11f, grey, mdWheel.ring == 0 ? "Mouse Wheel: Force Powers" : "Mouse Wheel: Weapons", ax);
	if (mdWheel.ring == 0)
	{
		CG_MDWheel_CenterText(my + 70.0f, 0.11f, grey, "Alt Attack: Holster", ax);
	}

	// the pointer
	CG_FillRect(mx + mdWheel.px * ax - 2.0f * ax, my + mdWheel.py - 2.0f, 4.0f * ax, 4.0f, white);
}
#endif
