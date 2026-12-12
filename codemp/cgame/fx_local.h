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

#pragma once

//
// fx_*.c
//

// NOTENOTE This is not the best, DO NOT CHANGE THESE!
#define	FX_SIZE_LINEAR		0x00000100

// Bryar
void FX_BryarProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon);
void FX_BryarAltProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon);
void FX_BryarHitWall(vec3_t origin, vec3_t normal);
void FX_BryarAltHitWall(vec3_t origin, vec3_t normal, int power);
void FX_BryarHitPlayer(vec3_t origin, vec3_t normal, qboolean humanoid);
void FX_BryarAltHitPlayer(vec3_t origin, vec3_t normal, qboolean humanoid);

void FX_SbdProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon);

// Blaster
void FX_BlasterProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon);
void FX_BlasterAltFireThink(centity_t* cent, const struct weaponInfo_s* weapon);
void FX_BlasterWeaponHitWall(vec3_t origin, vec3_t normal);
void FX_BlasterWeaponHitPlayer(vec3_t origin, vec3_t normal, qboolean humanoid);
void FX_DroidekaProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon);
void FX_CloneProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon); // the Z-6 rotary cannon's bolts (from MovieDuels)
void FX_CloneWeaponHitWall(vec3_t origin, vec3_t normal);
void FX_CloneWeaponHitPlayer(vec3_t origin, vec3_t normal, qboolean humanoid);
void FX_NoghriShotProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon); // the noghri stick's darts (from SJE SP)
void FX_NoghriShotWeaponHitWall(vec3_t origin, vec3_t normal);
void FX_NoghriShotWeaponHitPlayer(vec3_t origin, vec3_t normal);
void FX_TuskenShotProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon); // the tusken rifle's shot (from SJE SP)
void FX_TuskenShotWeaponHitWall(vec3_t origin, vec3_t normal);
void FX_TuskenShotWeaponHitPlayer(vec3_t origin, vec3_t normal);

void FX_EwebProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon);
void FX_EwebAltFireThink(centity_t* cent, const struct weaponInfo_s* weapon);
void FX_EwebWeaponHitWall(vec3_t origin, vec3_t normal);
void FX_EwebWeaponHitPlayer(vec3_t origin, vec3_t normal, qboolean humanoid);

// Disruptor
void FX_DisruptorMainShot(vec3_t start, vec3_t end);
void FX_DisruptorAltShot(vec3_t start, vec3_t end, qboolean full_charge);
void FX_DisruptorAltMiss(vec3_t origin, vec3_t normal);
void FX_DisruptorAltHit(vec3_t origin, vec3_t normal);
void FX_DisruptorHitWall(vec3_t origin, vec3_t normal);
void FX_DisruptorHitPlayer(vec3_t origin, vec3_t normal, qboolean humanoid);

// Bowcaster
void FX_BowcasterProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon);
void FX_BowcasterAltProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon);
void FX_BowcasterHitWall(vec3_t origin, vec3_t normal);
void FX_BowcasterHitPlayer(vec3_t origin, vec3_t normal, qboolean humanoid);

// Heavy Repeater
void FX_RepeaterProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon);
void FX_RepeaterAltProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon);
void FX_RepeaterHitWall(vec3_t origin, vec3_t normal);
void FX_RepeaterAltHitWall(vec3_t origin, vec3_t normal);
void FX_RepeaterHitPlayer(vec3_t origin, vec3_t normal, qboolean humanoid);
void FX_RepeaterAltHitPlayer(vec3_t origin, vec3_t normal, qboolean humanoid);

// DEMP2
void FX_DEMP2_ProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon);
void FX_DEMP2_HitWall(vec3_t origin, vec3_t normal);
void FX_DEMP2_HitPlayer(vec3_t origin, vec3_t normal, qboolean humanoid);
void FX_DEMP2_AltDetonate(vec3_t org, float size);

// Golan Arms Flechette
void FX_FlechetteProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon);
void FX_FlechetteWeaponHitWall(vec3_t origin, vec3_t normal);
void FX_FlechetteWeaponalt_blow(vec3_t origin, vec3_t normal);
void FX_FlechetteWeaponHitPlayer(vec3_t origin, vec3_t normal, qboolean humanoid);
void FX_FlechetteAltProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon);

// Personal Rocket Launcher
void FX_RocketProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon);
void FX_RocketAltProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon);
void FX_RocketHitWall(vec3_t origin, vec3_t normal);
void FX_RocketHitPlayer(vec3_t origin, vec3_t normal, qboolean humanoid);

// SP's AT-ST weapons (fx_atst.c, 2026-12-11)
void FX_ATSTRegister(int weapon);
void FX_ATSTMainProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon);
void FX_ATSTSideMainProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon);
void FX_ATSTSideAltProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon);
void FX_ATSTHitWall(int weapon, vec3_t origin, vec3_t normal, qboolean alt_fire);
void FX_ATSTHitPlayer(int weapon, vec3_t origin, vec3_t normal, qboolean humanoid, qboolean alt_fire);
