/*
===========================================================================
Copyright (C) 2026 SerenityJediEngine contributors

This file is part of the SerenityJediEngine source code.

SerenityJediEngine is free software; you can redistribute it and/or modify it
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

// SP's AT-ST weapons in MP (2026-12-11): the main cannons (WP_ATST_MAIN) and the side guns (WP_ATST_SIDE, alt fire the
// concussion rocket), with SP's effects (SJE SP cg_weapons.cpp CG_RegisterWeapon, FX_ATSTMain*, FX_ATSTSide*)

#include "cg_local.h"

static fxHandle_t atstMainShot, atstMainWallImpact, atstMainFleshImpact, atstMainDroidImpact;
static fxHandle_t atstSideMainShot, atstSideMainImpact, atstSideAltShot, atstSideAltExplosion;

void FX_ATSTRegister(const int weapon)
{
	if (weapon == WP_ATST_MAIN)
	{
		atstMainShot = trap->FX_RegisterEffect("atst/shot");
		atstMainWallImpact = trap->FX_RegisterEffect("atst/wall_impact");
		atstMainFleshImpact = trap->FX_RegisterEffect("atst/flesh_impact");
		atstMainDroidImpact = trap->FX_RegisterEffect("atst/droid_impact");
	}
	else if (weapon == WP_ATST_SIDE)
	{
		atstSideAltShot = trap->FX_RegisterEffect("atst/side_alt_shot");
		atstSideAltExplosion = trap->FX_RegisterEffect("atst/side_alt_explosion");
		atstSideMainShot = trap->FX_RegisterEffect("atst/side_main_shot");
		atstSideMainImpact = trap->FX_RegisterEffect("atst/side_main_impact");
	}
}

static void FX_ATSTShot(const centity_t* cent, const fxHandle_t fx)
{
	vec3_t forward = { 0 };

	if (VectorNormalize2(cent->currentState.pos.trDelta, forward) == 0.0f)
	{
		forward[2] = 1.0f;
	}
	trap->FX_PlayEffectID(fx, (float*)cent->lerpOrigin, forward, -1, -1, qfalse);
}

void FX_ATSTMainProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon)
{
	FX_ATSTShot(cent, atstMainShot);
}

void FX_ATSTSideMainProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon)
{
	FX_ATSTShot(cent, atstSideMainShot);
}

void FX_ATSTSideAltProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon)
{
	FX_ATSTShot(cent, atstSideAltShot);
}

void FX_ATSTHitWall(const int weapon, vec3_t origin, vec3_t normal, const qboolean alt_fire)
{
	if (weapon == WP_ATST_MAIN)
	{
		trap->FX_PlayEffectID(atstMainWallImpact, origin, normal, -1, -1, qfalse);
	}
	else
	{
		trap->FX_PlayEffectID(alt_fire ? atstSideAltExplosion : atstSideMainImpact, origin, normal, -1, -1, qfalse);
	}
}

void FX_ATSTHitPlayer(const int weapon, vec3_t origin, vec3_t normal, const qboolean humanoid, const qboolean alt_fire)
{
	if (weapon == WP_ATST_MAIN)
	{
		trap->FX_PlayEffectID(humanoid ? atstMainFleshImpact : atstMainDroidImpact, origin, normal, -1, -1, qfalse);
	}
	else
	{
		trap->FX_PlayEffectID(alt_fire ? atstSideAltExplosion : atstSideMainImpact, origin, normal, -1, -1, qfalse);
	}
}