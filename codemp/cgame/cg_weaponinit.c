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

//
// cg_weaponinit.c -- events and effects dealing with weapons
#include "cg_local.h"
#include "fx_local.h"
extern vmCvar_t cg_com_rend2;

/*
==========================
CG_GrappleTrail
==========================
*/
void CG_GrappleTrail(centity_t* ent, const weaponInfo_t* wi)
{
	vec3_t origin = { 0 };
	vec3_t forward = { 0 }, up = { 0 };
	refEntity_t beam = { 0 };

	const entityState_t* es = &ent->currentState;

	BG_EvaluateTrajectory(&es->pos, cg.time, origin);
	ent->trailTime = cg.time;

	memset(&beam, 0, sizeof beam);
	//FIXME adjust for muzzle position
	VectorCopy(cg_entities[ent->currentState.otherEntityNum].lerpOrigin, beam.origin);
	beam.origin[2] += 26;
	AngleVectors(cg_entities[ent->currentState.otherEntityNum].lerpAngles, forward, NULL, up);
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
	trap->R_AddRefEntityToScene(&beam);
}

static void CG_StunTrail(centity_t* ent, const weaponInfo_t* wi)
{
	vec3_t origin = { 0 };
	vec3_t forward = { 0 }, up = { 0 };
	refEntity_t beam = { 0 };

	const entityState_t* es = &ent->currentState;

	BG_EvaluateTrajectory(&es->pos, cg.time, origin);
	ent->trailTime = cg.time;

	memset(&beam, 0, sizeof beam);
	//FIXME adjust for muzzle position
	VectorCopy(cg_entities[ent->currentState.otherEntityNum].lerpOrigin, beam.origin);
	beam.origin[2] += 26;
	AngleVectors(cg_entities[ent->currentState.otherEntityNum].lerpAngles, forward, NULL, up);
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
	trap->R_AddRefEntityToScene(&beam);
}

/*
=================
CG_RegisterWeapon

The server says this item is used on this level
=================
*/
void CG_RegisterWeapon(const int weapon_num)
{
	gitem_t* item = NULL, * ammo = NULL;
	char path[MAX_QPATH] = { 0 };
	vec3_t mins = { 0 }, maxs = { 0 };

	weaponInfo_t* weaponInfo = &cg_weapons[weapon_num];

	if (weapon_num == 0)
	{
		return;
	}

	if (weaponInfo->registered)
	{
		return;
	}

	memset(weaponInfo, 0, sizeof * weaponInfo);
	weaponInfo->registered = qtrue;

	for (item = bg_itemlist + 1; item->classname; item++)
	{
		if (item->giType == IT_WEAPON && item->giTag == weapon_num)
		{
			weaponInfo->item = item;
			break;
		}
	}
	if (!item->classname)
	{
		trap->Error(ERR_DROP, "Couldn't find weapon %i", weapon_num);
	}
	CG_RegisterItemVisuals(item - bg_itemlist);

	// load cmodel before model so filecache works
	weaponInfo->weaponModel = trap->R_RegisterModel(item->world_model[0]);
	// load in-view model also
	weaponInfo->viewModel = trap->R_RegisterModel(item->view_model);

	// calc midpoint for rotation
	trap->R_ModelBounds(weaponInfo->weaponModel, mins, maxs);
	for (int i = 0; i < 3; i++)
	{
		weaponInfo->weaponMidpoint[i] = mins[i] + 0.5 * (maxs[i] - mins[i]);
	}

	weaponInfo->weaponIcon = trap->R_RegisterShader(item->icon);
	weaponInfo->ammoIcon = trap->R_RegisterShader(item->icon);

	for (ammo = bg_itemlist + 1; ammo->classname; ammo++)
	{
		if (ammo->giType == IT_AMMO && ammo->giTag == weapon_num)
		{
			break;
		}
	}
	if (ammo->classname && ammo->world_model[0])
	{
		weaponInfo->ammoModel = trap->R_RegisterModel(ammo->world_model[0]);
	}

	weaponInfo->flashModel = 0;

	if (weapon_num == WP_DISRUPTOR ||
		weapon_num == WP_FLECHETTE ||
		weapon_num == WP_REPEATER ||
		weapon_num == WP_ROCKET_LAUNCHER ||
		weapon_num == WP_CONCUSSION ||
		weapon_num == WP_Z6_ROTARY_CANNON)
	{
		Q_strncpyz(path, item->view_model, sizeof path);
		COM_StripExtension(path, path, sizeof path);
		Q_strcat(path, sizeof path, "_barrel.md3");
		weaponInfo->barrelModel = trap->R_RegisterModel(path);
	}
	else if (weapon_num == WP_STUN_BATON)
	{
		//only weapon with more than 1 barrel..
		trap->R_RegisterModel("models/weapons2/stun_baton/baton_barrel.md3");
		trap->R_RegisterModel("models/weapons2/stun_baton/baton_barrel2.md3");
		trap->R_RegisterModel("models/weapons2/stun_baton/baton_barrel3.md3");
	}
	else
	{
		weaponInfo->barrelModel = 0;
	}

	if (weapon_num != WP_SABER)
	{
		Q_strncpyz(path, item->view_model, sizeof path);
		COM_StripExtension(path, path, sizeof path);
		Q_strcat(path, sizeof path, "_hand.md3");
		weaponInfo->handsModel = trap->R_RegisterModel(path);
	}
	else
	{
		weaponInfo->handsModel = 0;
	}

	switch (weapon_num)
	{
	case WP_STUN_BATON:
		trap->R_RegisterShader("gfx/effects/stunPass");
		trap->FX_RegisterEffect("stunBaton/flesh_impact");
		trap->FX_RegisterEffect("impacts/droid_impact1");
		trap->S_RegisterSound("sound/weapons/baton/idle.wav");
		trap->S_RegisterSound("sound/weapons/concussion/idle_lp.wav");
		weaponInfo->flashSound[0] = trap->S_RegisterSound("sound/weapons/baton/fire.mp3");
		weaponInfo->altFlashSound[0] = trap->S_RegisterSound("sound/weapons/noghri/fire.mp3");

		weaponInfo->missileModel = trap->R_RegisterModel("models/weapons2/golan_arms/projectileMain.md3");
		weaponInfo->altMissileModel = trap->R_RegisterModel("models/weapons2/golan_arms/projectileMain.md3");
		weaponInfo->muzzleEffect = trap->FX_RegisterEffect("stunbaton/muzzle_flash");
		weaponInfo->altMuzzleEffect = trap->FX_RegisterEffect("stunbaton/muzzle_flash");
		if (com_rend2.integer == 0) //rend2 is off
		{
			weaponInfo->missileTrailFunc = CG_StunTrail;
		}
		break;
	case WP_MELEE:
		trap->FX_RegisterEffect("melee/punch_impact");
		trap->FX_RegisterEffect("melee/kick_impact");
		trap->S_RegisterSound("sound/weapons/melee/punch1.mp3");
		trap->S_RegisterSound("sound/weapons/melee/punch2.mp3");
		trap->S_RegisterSound("sound/weapons/melee/punch3.mp3");
		trap->S_RegisterSound("sound/weapons/melee/punch4.mp3");

		trap->FX_RegisterEffect("blaster/flesh_impact");
		trap->FX_RegisterEffect("impacts/droid_impact1");

		if (weapon_num == WP_MELEE)
		{
			//grapple hook (no flash light: fists have no muzzle, every punch lit the room, 2026-12-22)
			MAKERGB(weaponInfo->missileDlightColor, 1, 0.75f, 0.6f);
			weaponInfo->missileModel = trap->R_RegisterModel("models/items/hook.md3");
			weaponInfo->missileSound = trap->S_RegisterSound("sound/weapons/grapple/hookfire.wav");
			weaponInfo->missileTrailFunc = CG_GrappleTrail;
			weaponInfo->missileDlight = 200;
			weaponInfo->wiTrailTime = 600;
			weaponInfo->trailRadius = 64;
		}
		break;
	case WP_SABER:
		// No flash light (2026-12-22): a swing sends the fire event too, so now and then a white light as from a muzzle
		// lit up the whole room for a moment, very bright in rend2. SP never adds such a light.
		weaponInfo->firingSound = trap->S_RegisterSound("sound/weapons/saber/saberhum1");
		weaponInfo->missileModel = trap->R_RegisterModel(DEFAULT_SABER_MODEL);
		break;

	case WP_CONCUSSION:
		weaponInfo->selectSound = trap->S_RegisterSound("sound/weapons/concussion/select.wav");

		weaponInfo->flashSound[0] = NULL_SOUND;
		weaponInfo->firingSound = NULL_SOUND;
		weaponInfo->chargeSound = NULL_SOUND;
		weaponInfo->muzzleEffect = trap->FX_RegisterEffect("concussion/muzzle_flash");
		weaponInfo->missileModel = NULL_HANDLE;
		weaponInfo->missileSound = trap->S_RegisterSound("sound/weapons/concussion/missileloop.wav");
		weaponInfo->missileDlight = 0;
		weaponInfo->missilehit_sound = NULL_SOUND;
		weaponInfo->missileTrailFunc = FX_ConcussionProjectileThink;

		weaponInfo->altFlashSound[0] = NULL_SOUND;
		weaponInfo->altFiringSound = NULL_SOUND;
		weaponInfo->altChargeSound = trap->S_RegisterSound("sound/weapons/bryar/altcharge.wav");
		weaponInfo->altMuzzleEffect = trap->FX_RegisterEffect("concussion/altmuzzle_flash");
		weaponInfo->altMissileModel = NULL_HANDLE;
		weaponInfo->altMissileSound = NULL_SOUND;
		weaponInfo->altMissileDlight = 0;
		weaponInfo->altMissilehit_sound = NULL_SOUND;
		weaponInfo->altMissileTrailFunc = FX_ConcussionProjectileThink;

		weaponInfo->mOverloadMuzzleEffect = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle");
		weaponInfo->mOverloadMuzzleEffect2 = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle2");
		weaponInfo->mOverloadMuzzleEffect3 = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle3");

		cgs.effects.disruptorAltMissEffect = trap->FX_RegisterEffect("disruptor/alt_miss");

		cgs.effects.concussionShotEffect = trap->FX_RegisterEffect("concussion/shot");
		cgs.effects.concussionImpactEffect = trap->FX_RegisterEffect("concussion/explosion");
		trap->R_RegisterShader("gfx/effects/blueLine");
		trap->R_RegisterShader("gfx/misc/whiteline2");
		//
		cgs.effects.destructionProjectile = trap->FX_RegisterEffect("destruction/shot");
		cgs.effects.destructionHit = trap->FX_RegisterEffect("destruction/explosion");

		break;

	case WP_BRYAR_PISTOL:
		weaponInfo->selectSound = trap->S_RegisterSound("sound/weapons/bryar/select.wav");

		weaponInfo->flashSound[0] = trap->S_RegisterSound("sound/weapons/bryar/fire.wav");
		weaponInfo->firingSound = NULL_SOUND;
		weaponInfo->chargeSound = NULL_SOUND;
		weaponInfo->muzzleEffect = trap->FX_RegisterEffect("bryar/muzzle_flash");
		weaponInfo->missileModel = NULL_HANDLE;
		weaponInfo->missileSound = trap->S_RegisterSound("sound/weapons/blaster/BlasterBoltLoop.wav");
		weaponInfo->missileDlight = 0;
		weaponInfo->missilehit_sound = NULL_SOUND;
		weaponInfo->missileTrailFunc = FX_BryarProjectileThink;

		weaponInfo->altFlashSound[0] = trap->S_RegisterSound("sound/weapons/bryar/alt_fire.wav");
		weaponInfo->altFiringSound = NULL_SOUND;
		weaponInfo->altChargeSound = trap->S_RegisterSound("sound/weapons/bryar/altcharge.wav");
		weaponInfo->altMuzzleEffect = trap->FX_RegisterEffect("bryar/altmuzzle_flash");
		weaponInfo->altMissileModel = NULL_HANDLE;
		weaponInfo->altMissileSound = trap->S_RegisterSound("sound/weapons/blaster/BlasterBoltLoop.wav");
		weaponInfo->altMissileDlight = 0;
		weaponInfo->altMissilehit_sound = NULL_SOUND;
		weaponInfo->altMissileTrailFunc = FX_BryarAltProjectileThink;

		weaponInfo->mOverloadMuzzleEffect = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle");
		weaponInfo->mOverloadMuzzleEffect2 = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle2");
		weaponInfo->mOverloadMuzzleEffect3 = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle3");

		cgs.effects.bryarShotEffect = trap->FX_RegisterEffect("bryar/shot");
		cgs.effects.bryarPowerupShotEffect = trap->FX_RegisterEffect("bryar/crackleShot");
		cgs.effects.bryarWallImpactEffect = trap->FX_RegisterEffect("bryar/wall_impact");
		cgs.effects.bryarWallImpactEffect2 = trap->FX_RegisterEffect("bryar/wall_impact2");
		cgs.effects.bryarWallImpactEffect3 = trap->FX_RegisterEffect("bryar/wall_impact3");
		cgs.effects.bryarFleshImpactEffect = trap->FX_RegisterEffect("bryar/flesh_impact");
		cgs.effects.bryarDroidImpactEffect = trap->FX_RegisterEffect("bryar/droid_impact");

		cgs.media.bryarFrontFlash = trap->R_RegisterShader("gfx/effects/bryarFrontFlash");

		// Note these are temp shared effects
		trap->FX_RegisterEffect("blaster/wall_impact.efx");
		trap->FX_RegisterEffect("blaster/flesh_impact.efx");

		break;
	case WP_BRYAR_OLD:
		weaponInfo->selectSound = trap->S_RegisterSound("sound/weapons/SBDarm/cannon_charge.wav");

		weaponInfo->flashSound[0] = trap->S_RegisterSound("sound/weapons/SBDarm/fire.wav");
		weaponInfo->firingSound = NULL_SOUND;
		weaponInfo->chargeSound = NULL_SOUND;
		weaponInfo->muzzleEffect = trap->FX_RegisterEffect("SBD/muzzle_flash");
		weaponInfo->missileModel = NULL_HANDLE;
		weaponInfo->missileSound = trap->S_RegisterSound("sound/weapons/blaster/BlasterBoltLoop.wav");
		weaponInfo->missileDlight = 0;
		weaponInfo->missilehit_sound = NULL_SOUND;
		weaponInfo->missileTrailFunc = FX_SbdProjectileThink;

		weaponInfo->altFlashSound[0] = trap->S_RegisterSound("sound/weapons/SBDarm/cannon_fire.mp3");
		weaponInfo->altFiringSound = NULL_SOUND;
		weaponInfo->altChargeSound = trap->S_RegisterSound("sound/weapons/SBDarm/cannon_charge.wav");
		weaponInfo->altMuzzleEffect = trap->FX_RegisterEffect("SBD/altmuzzle_flash");
		weaponInfo->altMissileSound = trap->S_RegisterSound("sound/weapons/blaster/BlasterBoltLoop.wav");
		weaponInfo->altMissileSound = NULL_SOUND;
		weaponInfo->altMissileDlight = 0;
		weaponInfo->altMissilehit_sound = NULL_SOUND;
		weaponInfo->altMissileTrailFunc = FX_SbdProjectileThink;

		weaponInfo->mOverloadMuzzleEffect = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle");
		weaponInfo->mOverloadMuzzleEffect2 = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle2");
		weaponInfo->mOverloadMuzzleEffect3 = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle3");

		cgs.effects.sbdShotEffect = trap->FX_RegisterEffect("SBD/shot");
		cgs.effects.bryarPowerupShotEffect = trap->FX_RegisterEffect("bryar/crackleShot");
		cgs.effects.sbdWallImpactEffect = trap->FX_RegisterEffect("SBD/wall_impact");
		cgs.effects.sbdWallImpactEffect2 = trap->FX_RegisterEffect("SBD/wall_impact2");
		cgs.effects.sbdWallImpactEffect3 = trap->FX_RegisterEffect("SBD/wall_impact3");
		cgs.effects.sbdFleshImpactEffect = trap->FX_RegisterEffect("SBD/flesh_impact");
		cgs.effects.sbdDroidImpactEffect = trap->FX_RegisterEffect("SBD/droid_impact");

		cgs.media.bryarFrontFlash = trap->R_RegisterShader("gfx/effects/bryarFrontFlash");

		// Note these are temp shared effects
		trap->FX_RegisterEffect("SBD/deflect.efx");
		trap->FX_RegisterEffect("blaster/wall_impact.efx");
		trap->FX_RegisterEffect("blaster/flesh_impact.efx");

		break;

	case WP_BLASTER:
		weaponInfo->selectSound = trap->S_RegisterSound("sound/weapons/blaster/select.wav");

		weaponInfo->flashSound[0] = trap->S_RegisterSound("sound/weapons/blaster/fire.wav");
		weaponInfo->firingSound = NULL_SOUND;
		weaponInfo->chargeSound = NULL_SOUND;
		weaponInfo->muzzleEffect = trap->FX_RegisterEffect("blaster/muzzle_flash");
		weaponInfo->missileModel = NULL_HANDLE;
		weaponInfo->missileSound = trap->S_RegisterSound("sound/weapons/blaster/BlasterBoltLoop.wav");
		weaponInfo->missileDlight = 0;
		weaponInfo->missilehit_sound = NULL_SOUND;
		weaponInfo->missileTrailFunc = FX_BlasterProjectileThink;

		weaponInfo->altFlashSound[0] = trap->S_RegisterSound("sound/weapons/blaster/alt_fire.wav");
		weaponInfo->altFiringSound = NULL_SOUND;
		weaponInfo->altChargeSound = NULL_SOUND;
		weaponInfo->altMuzzleEffect = trap->FX_RegisterEffect("blaster/altmuzzle_flash");
		weaponInfo->altMissileModel = NULL_HANDLE;
		weaponInfo->altMissileSound = trap->S_RegisterSound("sound/weapons/blaster/BlasterBoltLoop.wav");
		weaponInfo->altMissileDlight = 0;
		weaponInfo->altMissilehit_sound = NULL_SOUND;
		weaponInfo->altMissileTrailFunc = FX_BlasterProjectileThink;

		weaponInfo->mOverloadMuzzleEffect = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle");
		weaponInfo->mOverloadMuzzleEffect2 = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle2");
		weaponInfo->mOverloadMuzzleEffect3 = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle3");

		trap->FX_RegisterEffect("blaster/deflect");
		trap->FX_RegisterEffect("blaster/deflect_passthrough");
		cgs.effects.blasterShotEffect = trap->FX_RegisterEffect("blaster/shot");
		cgs.effects.blasterWallImpactEffect = trap->FX_RegisterEffect("blaster/wall_impact");
		cgs.effects.blasterFleshImpactEffect = trap->FX_RegisterEffect("blaster/flesh_impact");
		cgs.effects.blasterDroidImpactEffect = trap->FX_RegisterEffect("blaster/droid_impact");
		break;

	case WP_DROIDEKA: // the droideka's twin arm blasters (from MovieDuels SP)
		weaponInfo->selectSound = trap->S_RegisterSound("sound/weapons/bryar/select.wav");

		weaponInfo->flashSound[0] = NULL_SOUND; // the muzzle effect plays the droideka_laser fire sounds
		weaponInfo->firingSound = NULL_SOUND;
		weaponInfo->chargeSound = NULL_SOUND;
		weaponInfo->muzzleEffect = trap->FX_RegisterEffect("droideka/muzzle_flash");
		weaponInfo->missileModel = NULL_HANDLE;
		weaponInfo->missileSound = trap->S_RegisterSound("sound/weapons/blaster/BlasterBoltLoop.wav");
		weaponInfo->missileDlight = 0;
		weaponInfo->missilehit_sound = NULL_SOUND;
		weaponInfo->missileTrailFunc = FX_DroidekaProjectileThink;

		weaponInfo->altFlashSound[0] = NULL_SOUND;
		weaponInfo->altFiringSound = NULL_SOUND;
		weaponInfo->altChargeSound = NULL_SOUND;
		weaponInfo->altMuzzleEffect = trap->FX_RegisterEffect("droideka/muzzle_flash");
		weaponInfo->altMissileModel = NULL_HANDLE;
		weaponInfo->altMissileSound = trap->S_RegisterSound("sound/weapons/blaster/BlasterBoltLoop.wav");
		weaponInfo->altMissileDlight = 0;
		weaponInfo->altMissilehit_sound = NULL_SOUND;
		weaponInfo->altMissileTrailFunc = FX_DroidekaProjectileThink;

		weaponInfo->mOverloadMuzzleEffect = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle");

		trap->FX_RegisterEffect("blaster/deflect");
		trap->FX_RegisterEffect("blaster/deflect_passthrough");
		cgs.effects.droidekaShotEffect = trap->FX_RegisterEffect("droideka/shot");
		cgs.effects.blasterWallImpactEffect = trap->FX_RegisterEffect("blaster/wall_impact");
		cgs.effects.blasterFleshImpactEffect = trap->FX_RegisterEffect("blaster/flesh_impact");
		cgs.effects.blasterDroidImpactEffect = trap->FX_RegisterEffect("blaster/droid_impact");
		break;

	case WP_Z6_ROTARY_CANNON: // the Z-6 rotary cannon (from MovieDuels)
		weaponInfo->selectSound = trap->S_RegisterSound("sound/weapons/blaster/select.wav");

		weaponInfo->flashSound[0] = trap->S_RegisterSound("sound/weapons/z6/fire.mp3");
		weaponInfo->firingSound = NULL_SOUND;
		weaponInfo->chargeSound = NULL_SOUND;
		weaponInfo->muzzleEffect = trap->FX_RegisterEffect("z6/muzzle_flash");
		weaponInfo->missileModel = NULL_HANDLE;
		weaponInfo->missileSound = NULL_SOUND;
		weaponInfo->missileDlight = 0;
		weaponInfo->missilehit_sound = NULL_SOUND;
		weaponInfo->missileTrailFunc = FX_CloneProjectileThink;

		weaponInfo->mOverloadMuzzleEffect = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle");
		weaponInfo->mOverloadMuzzleEffect2 = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle2");
		weaponInfo->mOverloadMuzzleEffect3 = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle3");

		weaponInfo->altFlashSound[0] = trap->S_RegisterSound("sound/weapons/z6/fire.mp3");
		weaponInfo->altFiringSound = NULL_SOUND;
		weaponInfo->altChargeSound = NULL_SOUND;
		weaponInfo->altMuzzleEffect = trap->FX_RegisterEffect("z6/altmuzzle_flash");
		weaponInfo->altMissileModel = NULL_HANDLE;
		weaponInfo->altMissileSound = NULL_SOUND;
		weaponInfo->altMissileDlight = 0;
		weaponInfo->altMissilehit_sound = NULL_SOUND;
		weaponInfo->altMissileTrailFunc = FX_CloneProjectileThink;

		trap->S_RegisterSound("sound/weapons/z6/spinny.wav");
		cgs.effects.cloneShotEffect = trap->FX_RegisterEffect("clone/projectile");
		cgs.effects.cloneWallImpactEffect = trap->FX_RegisterEffect("clone/wall_impact");
		cgs.effects.cloneFleshImpactEffect = trap->FX_RegisterEffect("clone/flesh_impact");
		break;

	case WP_NOGHRI_STICK: // the noghri stick (from SJE SP)
		weaponInfo->selectSound = trap->S_RegisterSound("sound/weapons/blaster/select.wav");

		weaponInfo->flashSound[0] = NULL_SOUND; // the muzzle effect plays sound/weapons/noghri/fire.mp3
		weaponInfo->firingSound = NULL_SOUND;
		weaponInfo->chargeSound = NULL_SOUND;
		weaponInfo->muzzleEffect = trap->FX_RegisterEffect("noghri_stick/muzzle_flash");
		weaponInfo->missileModel = NULL_HANDLE;
		weaponInfo->missileSound = NULL_SOUND;
		weaponInfo->missileDlight = 0;
		weaponInfo->missilehit_sound = NULL_SOUND;
		weaponInfo->missileTrailFunc = FX_NoghriShotProjectileThink;

		// the alt fire is the stick swing: no shot, no flash
		weaponInfo->altFlashSound[0] = NULL_SOUND;
		weaponInfo->altFiringSound = NULL_SOUND;
		weaponInfo->altChargeSound = NULL_SOUND;
		weaponInfo->altMuzzleEffect = 0;
		weaponInfo->altMissileModel = NULL_HANDLE;
		weaponInfo->altMissileSound = NULL_SOUND;
		weaponInfo->altMissileDlight = 0;
		weaponInfo->altMissilehit_sound = NULL_SOUND;
		weaponInfo->altMissileTrailFunc = FX_NoghriShotProjectileThink;

		cgs.effects.noghriShotEffect = trap->FX_RegisterEffect("noghri_stick/shot");
		cgs.effects.noghriImpactEffect = trap->FX_RegisterEffect("noghri_stick/flesh_impact");
		trap->FX_RegisterEffect("noghri_stick/gas_cloud");
		trap->S_RegisterSound("sound/weapons/noghri/impact.mp3");
		for (int i = 1; i <= 4; i++)
		{
			trap->S_RegisterSound(va("sound/weapons/tusken_staff/stickhit%d.mp3", i));
		}
		break;

	case WP_TUSKEN_RIFLE: // the tusken rifle (from SJE SP)
		weaponInfo->selectSound = trap->S_RegisterSound("sound/weapons/disruptor/select.wav");

		// the primary fire is the shot
		weaponInfo->flashSound[0] = trap->S_RegisterSound("sound/weapons/tusken_rifle/fire_gun.wav");
		weaponInfo->firingSound = NULL_SOUND;
		weaponInfo->chargeSound = NULL_SOUND;
		weaponInfo->muzzleEffect = trap->FX_RegisterEffect("tusken/muzzle_flash");
		weaponInfo->missileModel = NULL_HANDLE;
		weaponInfo->missileSound = NULL_SOUND;
		weaponInfo->missileDlight = 50; // as SP
		VectorSet(weaponInfo->missileDlightColor, 1.0f, 0.75f, 0.25f);
		weaponInfo->missilehit_sound = NULL_SOUND;
		weaponInfo->missileTrailFunc = FX_TuskenShotProjectileThink;

		// the alt fire bashes with the butt: a whoosh, no shot
		for (int i = 0; i < 4; i++)
		{
			weaponInfo->altFlashSound[i] = trap->S_RegisterSound(va("sound/weapons/tusken_staff/swing%d.mp3", i + 1));
		}
		weaponInfo->altFiringSound = NULL_SOUND;
		weaponInfo->altChargeSound = NULL_SOUND;
		weaponInfo->altMuzzleEffect = 0;
		weaponInfo->altMissileModel = NULL_HANDLE;
		weaponInfo->altMissileSound = NULL_SOUND;
		weaponInfo->altMissileDlight = 0;
		weaponInfo->altMissilehit_sound = NULL_SOUND;
		weaponInfo->altMissileTrailFunc = FX_TuskenShotProjectileThink;

		cgs.effects.tuskenShotEffect = trap->FX_RegisterEffect("tusken/shot");
		cgs.effects.tuskenHitEffect = trap->FX_RegisterEffect("tusken/hit");
		cgs.effects.tuskenHitWallEffect = trap->FX_RegisterEffect("tusken/hitwall");
		for (int i = 1; i <= 4; i++)
		{
			trap->S_RegisterSound(va("sound/weapons/tusken_staff/stickhit%d.mp3", i));
		}
		break;

	case WP_TUSKEN_STAFF: // the tusken staff (from SJE SP): swings only
		weaponInfo->selectSound = trap->S_RegisterSound("sound/weapons/melee/select.wav");

		for (int i = 0; i < 4; i++)
		{
			weaponInfo->flashSound[i] = trap->S_RegisterSound(va("sound/weapons/tusken_staff/swing%d.mp3", i + 1));
			weaponInfo->altFlashSound[i] = weaponInfo->flashSound[i];
		}
		weaponInfo->firingSound = NULL_SOUND;
		weaponInfo->chargeSound = NULL_SOUND;
		weaponInfo->muzzleEffect = 0;
		weaponInfo->missileModel = NULL_HANDLE;
		weaponInfo->missileSound = NULL_SOUND;
		weaponInfo->missileDlight = 0;
		weaponInfo->missilehit_sound = NULL_SOUND;
		weaponInfo->missileTrailFunc = 0;
		weaponInfo->altFiringSound = NULL_SOUND;
		weaponInfo->altChargeSound = NULL_SOUND;
		weaponInfo->altMuzzleEffect = 0;
		weaponInfo->altMissileModel = NULL_HANDLE;
		weaponInfo->altMissileSound = NULL_SOUND;
		weaponInfo->altMissileDlight = 0;
		weaponInfo->altMissilehit_sound = NULL_SOUND;
		weaponInfo->altMissileTrailFunc = 0;
		for (int i = 1; i <= 4; i++)
		{
			trap->S_RegisterSound(va("sound/weapons/tusken_staff/stickhit%d.mp3", i));
		}
		break;

	case WP_ATST_MAIN: // SP's AT-ST weapons (fx_atst.c, 2026-12-11): SP's effects (their sounds), its emplaced muzzle flash; no flash sound, as SP's weapons.dat
		weaponInfo->muzzleEffect = trap->FX_RegisterEffect("emplaced/muzzle_flash");
		weaponInfo->missileTrailFunc = FX_ATSTMainProjectileThink;
		weaponInfo->altMuzzleEffect = weaponInfo->muzzleEffect;
		weaponInfo->altMissileTrailFunc = FX_ATSTMainProjectileThink;
		FX_ATSTRegister(WP_ATST_MAIN);
		break;

	case WP_ATST_SIDE:
		weaponInfo->muzzleEffect = trap->FX_RegisterEffect("emplaced/muzzle_flash");
		weaponInfo->missileTrailFunc = FX_ATSTSideMainProjectileThink;
		weaponInfo->altMuzzleEffect = weaponInfo->muzzleEffect;
		weaponInfo->altMissileModel = trap->R_RegisterModel("models/weapons2/merr_sonn/projectile.md3");
		weaponInfo->altMissileTrailFunc = FX_ATSTSideAltProjectileThink;
		FX_ATSTRegister(WP_ATST_SIDE);
		break;

	case WP_EMPLACED_GUN:
		weaponInfo->selectSound = trap->S_RegisterSound("sound/weapons/blaster/select.wav");

		weaponInfo->flashSound[0] = trap->S_RegisterSound("sound/weapons/eweb/eweb_fire.mp3");
		weaponInfo->firingSound = NULL_SOUND;
		weaponInfo->chargeSound = NULL_SOUND;
		weaponInfo->muzzleEffect = trap->FX_RegisterEffect("eweb/muzzle_flash");
		weaponInfo->missileModel = NULL_HANDLE;
		weaponInfo->missileSound = NULL_SOUND;
		weaponInfo->missileDlight = 0;
		weaponInfo->missilehit_sound = NULL_SOUND;
		weaponInfo->missileTrailFunc = FX_EwebProjectileThink;

		weaponInfo->altFlashSound[0] = trap->S_RegisterSound("sound/weapons/eweb/eweb_fire.mp3");
		weaponInfo->altFiringSound = NULL_SOUND;
		weaponInfo->altChargeSound = NULL_SOUND;
		weaponInfo->altMuzzleEffect = trap->FX_RegisterEffect("eweb/altmuzzle_flash");
		weaponInfo->altMissileModel = NULL_HANDLE;
		weaponInfo->altMissileSound = NULL_SOUND;
		weaponInfo->altMissileDlight = 0;
		weaponInfo->altMissilehit_sound = NULL_SOUND;
		weaponInfo->altMissileTrailFunc = FX_EwebProjectileThink;

		weaponInfo->mOverloadMuzzleEffect = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle");
		weaponInfo->mOverloadMuzzleEffect2 = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle2");
		weaponInfo->mOverloadMuzzleEffect3 = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle3");

		trap->FX_RegisterEffect("eweb/deflect");
		trap->FX_RegisterEffect("blaster/deflect_passthrough");
		cgs.effects.ewebShotEffect = trap->FX_RegisterEffect("eweb/shot");
		cgs.effects.ewebWallImpactEffect = trap->FX_RegisterEffect("eweb/wall_impact");
		cgs.effects.ewebFleshImpactEffect = trap->FX_RegisterEffect("eweb/flesh_impact");
		cgs.effects.ewebDroidImpactEffect = trap->FX_RegisterEffect("eweb/droid_impact");
		if (!cgs.effects.ewebDroidImpactEffect)
		{
			cgs.effects.ewebDroidImpactEffect = cgs.effects.ewebFleshImpactEffect; // (2026-12-23) in no pak: SP shows this one on droids too
		}
		break;

	case WP_DISRUPTOR:
		weaponInfo->selectSound = trap->S_RegisterSound("sound/weapons/disruptor/select.wav");

		weaponInfo->flashSound[0] = trap->S_RegisterSound("sound/weapons/disruptor/fire.wav");
		weaponInfo->firingSound = NULL_SOUND;
		weaponInfo->chargeSound = NULL_SOUND;
		weaponInfo->muzzleEffect = trap->FX_RegisterEffect("disruptor/muzzle_flash");
		weaponInfo->missileModel = NULL_HANDLE;
		weaponInfo->missileSound = NULL_SOUND;
		weaponInfo->missileDlight = 0;
		weaponInfo->missilehit_sound = NULL_SOUND;
		weaponInfo->missileTrailFunc = 0;

		weaponInfo->altFlashSound[0] = trap->S_RegisterSound("sound/weapons/disruptor/alt_fire.wav");
		weaponInfo->altFiringSound = NULL_SOUND;
		weaponInfo->altChargeSound = trap->S_RegisterSound("sound/weapons/disruptor/altCharge.wav");
		weaponInfo->altMuzzleEffect = trap->FX_RegisterEffect("disruptor/altmuzzle_flash");

		weaponInfo->mOverloadMuzzleEffect = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle");
		weaponInfo->mOverloadMuzzleEffect2 = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle2");
		weaponInfo->mOverloadMuzzleEffect3 = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle3");

		weaponInfo->altMissileModel = NULL_HANDLE;
		weaponInfo->altMissileSound = NULL_SOUND;
		weaponInfo->altMissileDlight = 0;
		weaponInfo->altMissilehit_sound = NULL_SOUND;
		weaponInfo->altMissileTrailFunc = 0;

		cgs.effects.disruptorRingsEffect = trap->FX_RegisterEffect("disruptor/rings");
		cgs.effects.disruptorProjectileEffect = trap->FX_RegisterEffect("disruptor/projectile");
		cgs.effects.disruptorWallImpactEffect = trap->FX_RegisterEffect("disruptor/wall_impact");
		cgs.effects.disruptorFleshImpactEffect = trap->FX_RegisterEffect("disruptor/flesh_impact");
		cgs.effects.disruptorAltMissEffect = trap->FX_RegisterEffect("disruptor/alt_miss");
		cgs.effects.disruptorAltHitEffect = trap->FX_RegisterEffect("disruptor/alt_hit");

		trap->R_RegisterShader("gfx/effects/redLine");
		trap->R_RegisterShader("gfx/misc/whiteline2");
		trap->R_RegisterShader("gfx/effects/smokeTrail");

		trap->S_RegisterSound("sound/weapons/disruptor/zoomstart.wav");
		trap->S_RegisterSound("sound/weapons/disruptor/zoomend.wav");

		// Disruptor gun zoom interface
		cgs.media.disruptorMask = trap->R_RegisterShader("gfx/2d/cropCircle2");
		cgs.media.disruptorInsert = trap->R_RegisterShader("gfx/2d/cropCircle");
		cgs.media.disruptorLight = trap->R_RegisterShader("gfx/2d/cropCircleGlow");
		cgs.media.disruptorInsertTick = trap->R_RegisterShader("gfx/2d/insertTick");
		cgs.media.disruptorChargeShader = trap->R_RegisterShaderNoMip("gfx/2d/crop_charge");

		cgs.media.disruptorZoomLoop = trap->S_RegisterSound("sound/weapons/disruptor/zoomloop.wav");
		break;

	case WP_BOWCASTER:
		weaponInfo->selectSound = trap->S_RegisterSound("sound/weapons/bowcaster/select.wav");

		weaponInfo->altFlashSound[0] = trap->S_RegisterSound("sound/weapons/bowcaster/fire.wav");
		weaponInfo->altFiringSound = NULL_SOUND;
		weaponInfo->altChargeSound = NULL_SOUND;
		weaponInfo->altMuzzleEffect = trap->FX_RegisterEffect("bowcaster/muzzle_flash");
		weaponInfo->altMissileModel = NULL_HANDLE;
		weaponInfo->altMissileSound = trap->S_RegisterSound("sound/weapons/blaster/BlasterBoltLoop.wav");
		weaponInfo->altMissileDlight = 0;
		weaponInfo->altMissilehit_sound = NULL_SOUND;
		weaponInfo->altMissileTrailFunc = FX_BowcasterProjectileThink;

		weaponInfo->flashSound[0] = trap->S_RegisterSound("sound/weapons/bowcaster/fire.wav");
		weaponInfo->firingSound = NULL_SOUND;
		weaponInfo->chargeSound = trap->S_RegisterSound("sound/weapons/bowcaster/altcharge.wav");
		weaponInfo->muzzleEffect = trap->FX_RegisterEffect("bowcaster/altmuzzle_flash");
		weaponInfo->missileModel = NULL_HANDLE;

		weaponInfo->missileSound = trap->S_RegisterSound("sound/weapons/blaster/BlasterBoltLoop.wav");
		weaponInfo->missileDlight = 0;
		weaponInfo->missilehit_sound = NULL_SOUND;
		weaponInfo->missileTrailFunc = FX_BowcasterAltProjectileThink;

		weaponInfo->mOverloadMuzzleEffect = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle");
		weaponInfo->mOverloadMuzzleEffect2 = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle2");
		weaponInfo->mOverloadMuzzleEffect3 = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle3");

		cgs.effects.bowcasterShotEffect = trap->FX_RegisterEffect("bowcaster/shot");
		cgs.effects.bowcasterImpactEffect = trap->FX_RegisterEffect("bowcaster/explosion");
		cgs.effects.bowcasterBounceEffect = trap->FX_RegisterEffect("bowcaster/bounce_wall");

		trap->FX_RegisterEffect("bowcaster/deflect");

		cgs.media.greenFrontFlash = trap->R_RegisterShader("gfx/effects/greenFrontFlash");
		break;

	case WP_REPEATER:
		weaponInfo->selectSound = trap->S_RegisterSound("sound/weapons/repeater/select.wav");

		weaponInfo->flashSound[0] = trap->S_RegisterSound("sound/weapons/repeater/fire.wav");
		weaponInfo->firingSound = NULL_SOUND;
		weaponInfo->chargeSound = NULL_SOUND;
		weaponInfo->muzzleEffect = trap->FX_RegisterEffect("repeater/muzzle_flash");
		weaponInfo->missileModel = NULL_HANDLE;
		weaponInfo->missileSound = NULL_SOUND;
		weaponInfo->missileDlight = 0;
		weaponInfo->missilehit_sound = NULL_SOUND;
		weaponInfo->missileTrailFunc = FX_RepeaterProjectileThink;

		weaponInfo->altFlashSound[0] = trap->S_RegisterSound("sound/weapons/repeater/alt_fire.wav");
		weaponInfo->altFiringSound = NULL_SOUND;
		weaponInfo->altChargeSound = NULL_SOUND;
		weaponInfo->altMuzzleEffect = trap->FX_RegisterEffect("repeater/altmuzzle_flash");
		weaponInfo->altMissileModel = NULL_HANDLE;
		weaponInfo->altMissileSound = NULL_SOUND;
		weaponInfo->altMissileDlight = 0;
		weaponInfo->altMissilehit_sound = NULL_SOUND;
		weaponInfo->altMissileTrailFunc = FX_RepeaterAltProjectileThink;

		weaponInfo->mOverloadMuzzleEffect = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle");
		weaponInfo->mOverloadMuzzleEffect2 = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle2");
		weaponInfo->mOverloadMuzzleEffect3 = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle3");

		cgs.effects.repeaterProjectileEffect = trap->FX_RegisterEffect("repeater/projectile");
		cgs.effects.repeaterAltProjectileEffect = trap->FX_RegisterEffect("repeater/alt_projectile");
		cgs.effects.repeaterWallImpactEffect = trap->FX_RegisterEffect("repeater/wall_impact");
		cgs.effects.repeaterFleshImpactEffect = trap->FX_RegisterEffect("repeater/flesh_impact");
		cgs.effects.repeaterAltWallImpactEffect = trap->FX_RegisterEffect("repeater/concussion");
		break;

	case WP_DEMP2:
		weaponInfo->selectSound = trap->S_RegisterSound("sound/weapons/demp2/select.wav");

		weaponInfo->flashSound[0] = trap->S_RegisterSound("sound/weapons/demp2/fire.wav");
		weaponInfo->firingSound = NULL_SOUND;
		weaponInfo->chargeSound = NULL_SOUND;
		weaponInfo->muzzleEffect = trap->FX_RegisterEffect("demp2/muzzle_flash");
		weaponInfo->missileModel = trap->R_RegisterModel("models/weapons2/golan_arms/projectileMain.md3");
		weaponInfo->missileSound = trap->S_RegisterSound("sound/weapons/blaster/BlasterBoltLoop.wav");
		weaponInfo->missileDlight = 0;
		weaponInfo->missilehit_sound = NULL_SOUND;
		weaponInfo->missileTrailFunc = FX_DEMP2_ProjectileThink;

		weaponInfo->altFlashSound[0] = trap->S_RegisterSound("sound/weapons/demp2/altfire.wav");
		weaponInfo->altFiringSound = NULL_SOUND;
		weaponInfo->altChargeSound = trap->S_RegisterSound("sound/weapons/demp2/altCharge.wav");
		weaponInfo->altMuzzleEffect = trap->FX_RegisterEffect("demp2/altmuzzle_flash");
		weaponInfo->altMissileModel = trap->R_RegisterModel("models/weapons2/golan_arms/projectileMain.md3");
		weaponInfo->altMissileSound = NULL_SOUND;
		weaponInfo->altMissileDlight = 0;
		weaponInfo->altMissilehit_sound = NULL_SOUND;
		weaponInfo->altMissileTrailFunc = 0;

		weaponInfo->mOverloadMuzzleEffect = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle");
		weaponInfo->mOverloadMuzzleEffect2 = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle2");
		weaponInfo->mOverloadMuzzleEffect3 = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle3");

		cgs.effects.demp2ProjectileEffect = trap->FX_RegisterEffect("demp2/projectile");
		cgs.effects.demp2WallImpactEffect = trap->FX_RegisterEffect("demp2/wall_impact");
		cgs.effects.demp2FleshImpactEffect = trap->FX_RegisterEffect("demp2/flesh_impact");

		cgs.media.demp2Shell = trap->R_RegisterModel("models/items/sphere.md3");
		cgs.media.demp2ShellShader = trap->R_RegisterShader("gfx/effects/demp2shell");

		cgs.media.lightningFlash = trap->R_RegisterShader("gfx/misc/lightningFlash");
		break;

	case WP_FLECHETTE:
		weaponInfo->selectSound = trap->S_RegisterSound("sound/weapons/flechette/select.wav");

		weaponInfo->flashSound[0] = trap->S_RegisterSound("sound/weapons/flechette/fire.wav");
		weaponInfo->firingSound = NULL_SOUND;
		weaponInfo->chargeSound = NULL_SOUND;
		weaponInfo->muzzleEffect = trap->FX_RegisterEffect("flechette/muzzle_flash");
		weaponInfo->missileModel = trap->R_RegisterModel("models/weapons2/golan_arms/projectileMain.md3");
		weaponInfo->missileSound = trap->S_RegisterSound("sound/weapons/blaster/BlasterBoltLoop.wav");
		weaponInfo->missileDlight = 0;
		weaponInfo->missilehit_sound = NULL_SOUND;
		weaponInfo->missileTrailFunc = FX_FlechetteProjectileThink;

		weaponInfo->altFlashSound[0] = trap->S_RegisterSound("sound/weapons/flechette/alt_fire.wav");
		weaponInfo->altFiringSound = NULL_SOUND;
		weaponInfo->altChargeSound = NULL_SOUND;
		weaponInfo->altMuzzleEffect = trap->FX_RegisterEffect("flechette/altmuzzle_flash");
		weaponInfo->altMissileModel = trap->R_RegisterModel("models/weapons2/golan_arms/projectile.md3");
		weaponInfo->altMissileSound = NULL_SOUND;
		weaponInfo->altMissileDlight = 0;
		weaponInfo->altMissilehit_sound = NULL_SOUND;
		weaponInfo->altMissileTrailFunc = FX_FlechetteAltProjectileThink;

		weaponInfo->mOverloadMuzzleEffect = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle");
		weaponInfo->mOverloadMuzzleEffect2 = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle2");
		weaponInfo->mOverloadMuzzleEffect3 = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle3");

		cgs.effects.flechetteShotEffect = trap->FX_RegisterEffect("flechette/shot");
		cgs.effects.flechetteAltShotEffect = trap->FX_RegisterEffect("flechette/alt_shot");
		cgs.effects.flechetteWallImpactEffect = trap->FX_RegisterEffect("flechette/wall_impact");
		cgs.effects.flechetteFleshImpactEffect = trap->FX_RegisterEffect("flechette/flesh_impact");
		cgs.effects.flechetteAltBlowEffect = trap->FX_RegisterEffect("flechette/alt_blow");
		cgs.effects.flechetteRicochetEffect = trap->FX_RegisterEffect("flechette/ricochet");
		break;

	case WP_ROCKET_LAUNCHER:
		weaponInfo->selectSound = trap->S_RegisterSound("sound/weapons/rocket/select.wav");

		weaponInfo->flashSound[0] = trap->S_RegisterSound("sound/weapons/rocket/fire.wav");
		weaponInfo->firingSound = NULL_SOUND;
		weaponInfo->chargeSound = NULL_SOUND;
		weaponInfo->muzzleEffect = trap->FX_RegisterEffect("rocket/muzzle_flash");
		//flash2 still looks crappy with the fx bolt stuff. Because the fx bolt stuff doesn't work entirely right.
		weaponInfo->missileModel = trap->R_RegisterModel("models/weapons2/merr_sonn/projectile.md3");
		weaponInfo->missileSound = trap->S_RegisterSound("sound/weapons/rocket/missileloop.wav");
		weaponInfo->missileDlight = 125;
		VectorSet(weaponInfo->missileDlightColor, 1.0, 1.0, 0.5);
		weaponInfo->missilehit_sound = NULL_SOUND;
		weaponInfo->missileTrailFunc = FX_RocketProjectileThink;

		weaponInfo->altFlashSound[0] = trap->S_RegisterSound("sound/weapons/rocket/alt_fire.wav");
		weaponInfo->altFiringSound = NULL_SOUND;
		weaponInfo->altChargeSound = NULL_SOUND;
		weaponInfo->altMuzzleEffect = trap->FX_RegisterEffect("rocket/altmuzzle_flash");
		weaponInfo->altMissileModel = trap->R_RegisterModel("models/weapons2/merr_sonn/projectile.md3");
		weaponInfo->altMissileSound = trap->S_RegisterSound("sound/weapons/rocket/missileloop.wav");
		weaponInfo->altMissileDlight = 125;
		VectorSet(weaponInfo->altMissileDlightColor, 1.0, 1.0, 0.5);
		weaponInfo->altMissilehit_sound = NULL_SOUND;
		weaponInfo->altMissileTrailFunc = FX_RocketAltProjectileThink;

		weaponInfo->mOverloadMuzzleEffect = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle");
		weaponInfo->mOverloadMuzzleEffect2 = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle2");
		weaponInfo->mOverloadMuzzleEffect3 = trap->FX_RegisterEffect("blaster/smokin_hot_muzzle3");

		cgs.effects.rocketShotEffect = trap->FX_RegisterEffect("rocket/shot");
		cgs.effects.rocketExplosionEffect = trap->FX_RegisterEffect("rocket/explosion");

		trap->R_RegisterShaderNoMip("gfx/2d/wedge");
		trap->R_RegisterShaderNoMip("gfx/2d/lock");

		trap->S_RegisterSound("sound/weapons/rocket/lock.wav");
		trap->S_RegisterSound("sound/weapons/rocket/tick.wav");
		break;

	case WP_THERMAL:
		weaponInfo->selectSound = trap->S_RegisterSound("sound/weapons/thermal/select.wav");

		weaponInfo->flashSound[0] = trap->S_RegisterSound("sound/weapons/thermal/fire.wav");
		weaponInfo->firingSound = NULL_SOUND;
		weaponInfo->chargeSound = trap->S_RegisterSound("sound/weapons/thermal/charge.wav");
		weaponInfo->muzzleEffect = NULL_FX;
		weaponInfo->missileModel = trap->R_RegisterModel("models/weapons2/thermal/thermal_proj.md3");
		weaponInfo->missileSound = NULL_SOUND;
		weaponInfo->missileDlight = 0;
		weaponInfo->missilehit_sound = NULL_SOUND;
		weaponInfo->missileTrailFunc = 0;

		weaponInfo->altFlashSound[0] = trap->S_RegisterSound("sound/weapons/thermal/fire.wav");
		weaponInfo->altFiringSound = NULL_SOUND;
		weaponInfo->altChargeSound = trap->S_RegisterSound("sound/weapons/thermal/charge.wav");
		weaponInfo->altMuzzleEffect = NULL_FX;
		weaponInfo->altMissileModel = trap->R_RegisterModel("models/weapons2/thermal/thermal_proj.md3");
		weaponInfo->altMissileSound = NULL_SOUND;
		weaponInfo->altMissileDlight = 0;
		weaponInfo->altMissilehit_sound = NULL_SOUND;
		weaponInfo->altMissileTrailFunc = 0;

		cgs.effects.thermalExplosionEffect = trap->FX_RegisterEffect("thermal/explosion");
		cgs.effects.thermalShockwaveEffect = trap->FX_RegisterEffect("thermal/shockwave");

		cgs.media.grenadeBounce1 = trap->S_RegisterSound("sound/weapons/thermal/bounce1.wav");
		cgs.media.grenadeBounce2 = trap->S_RegisterSound("sound/weapons/thermal/bounce2.wav");

		cgs.media.saberBounce1 = trap->S_RegisterSound("sound/weapons/saber/bounce1.wav");
		cgs.media.saberBounce2 = trap->S_RegisterSound("sound/weapons/saber/bounce2.wav");

		trap->S_RegisterSound("sound/weapons/thermal/thermloop.wav");
		trap->S_RegisterSound("sound/weapons/thermal/warning.wav");

		break;

	case WP_TRIP_MINE:
		weaponInfo->selectSound = trap->S_RegisterSound("sound/weapons/detpack/select.wav");

		weaponInfo->flashSound[0] = trap->S_RegisterSound("sound/weapons/laser_trap/fire.wav");
		weaponInfo->firingSound = NULL_SOUND;
		weaponInfo->chargeSound = NULL_SOUND;
		weaponInfo->muzzleEffect = NULL_FX;
		weaponInfo->missileModel = 0;
		weaponInfo->missileSound = NULL_SOUND;
		weaponInfo->missileDlight = 0;
		weaponInfo->missilehit_sound = NULL_SOUND;
		weaponInfo->missileTrailFunc = 0;

		weaponInfo->altFlashSound[0] = trap->S_RegisterSound("sound/weapons/laser_trap/fire.wav");
		weaponInfo->altFiringSound = NULL_SOUND;
		weaponInfo->altChargeSound = NULL_SOUND;
		weaponInfo->altMuzzleEffect = NULL_FX;
		weaponInfo->altMissileModel = 0;
		weaponInfo->altMissileSound = NULL_SOUND;
		weaponInfo->altMissileDlight = 0;
		weaponInfo->altMissilehit_sound = NULL_SOUND;
		weaponInfo->altMissileTrailFunc = 0;

		cgs.effects.tripmineLaserFX = trap->FX_RegisterEffect("tripMine/laserMP.efx");
		cgs.effects.tripmineGlowFX = trap->FX_RegisterEffect("tripMine/glowbit.efx");

		trap->FX_RegisterEffect("tripMine/explosion");
		// NOTENOTE temp stuff
		trap->S_RegisterSound("sound/weapons/laser_trap/stick.wav");
		trap->S_RegisterSound("sound/weapons/laser_trap/warning.wav");
		trap->S_RegisterSound("sound/weapons/laser_trap/hum_loop.wav");
		cgs.media.tripMineBeamSound = trap->S_RegisterSound("sound/weapons/laser_trap/trip_beam.wav");
		break;

	case WP_DET_PACK:
		weaponInfo->selectSound = trap->S_RegisterSound("sound/weapons/detpack/select.wav");

		weaponInfo->flashSound[0] = trap->S_RegisterSound("sound/weapons/detpack/fire.wav");
		weaponInfo->firingSound = NULL_SOUND;
		weaponInfo->chargeSound = NULL_SOUND;
		weaponInfo->muzzleEffect = NULL_FX;
		weaponInfo->missileModel = trap->R_RegisterModel("models/weapons2/detpack/det_pack.md3");
		weaponInfo->missileSound = NULL_SOUND;
		weaponInfo->missileDlight = 0;
		weaponInfo->missilehit_sound = NULL_SOUND;
		weaponInfo->missileTrailFunc = 0;

		weaponInfo->altFlashSound[0] = trap->S_RegisterSound("sound/weapons/detpack/fire.wav");
		weaponInfo->altFiringSound = NULL_SOUND;
		weaponInfo->altChargeSound = NULL_SOUND;
		weaponInfo->altMuzzleEffect = NULL_FX;
		weaponInfo->altMissileModel = trap->R_RegisterModel("models/weapons2/detpack/det_pack.md3");
		weaponInfo->altMissileSound = NULL_SOUND;
		weaponInfo->altMissileDlight = 0;
		weaponInfo->altMissilehit_sound = NULL_SOUND;
		weaponInfo->altMissileTrailFunc = 0;

		trap->R_RegisterModel("models/weapons2/detpack/det_pack.md3");
		trap->S_RegisterSound("sound/weapons/detpack/stick.wav");
		trap->S_RegisterSound("sound/weapons/detpack/warning.wav");
		trap->S_RegisterSound("sound/weapons/explosions/explode5.wav");
		break;
	case WP_TURRET:
		weaponInfo->flashSound[0] = NULL_SOUND;
		weaponInfo->firingSound = NULL_SOUND;
		weaponInfo->chargeSound = NULL_SOUND;
		weaponInfo->muzzleEffect = NULL_HANDLE;
		weaponInfo->missileModel = NULL_HANDLE;
		weaponInfo->missileSound = trap->S_RegisterSound("sound/weapons/blaster/BlasterBoltLoop.wav");
		weaponInfo->missileDlight = 0;
		weaponInfo->missilehit_sound = NULL_SOUND;
		weaponInfo->missileTrailFunc = FX_TurretProjectileThink;

		trap->FX_RegisterEffect("effects/blaster/wall_impact.efx");
		trap->FX_RegisterEffect("effects/blaster/flesh_impact.efx");
		break;

	default:
		MAKERGB(weaponInfo->flashDlightColor, 1, 1, 1);
		weaponInfo->flashSound[0] = trap->S_RegisterSound("sound/weapons/rocket/rocklf1a.wav");
		break;
	}
}