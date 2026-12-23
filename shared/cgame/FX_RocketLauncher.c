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

// Rocket Launcher Weapon
#ifdef SP_GAME
#include "cgame/cg_headers.h"

#include "cgame/cg_media.h"
#include "cgame/FxScheduler.h"

/*
---------------------------
FX_RocketProjectileThink
---------------------------
*/

void FX_RocketProjectileThink(centity_t* cent, const weaponInfo_s* weapon)
{
#else
#include "cgame/cg_local.h"

/*
---------------------------
FX_RocketProjectileThink
---------------------------
*/

void FX_RocketProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon)
{
#endif
	vec3_t forward = { 0 };

	if (VectorNormalize2(cent->currentState.pos.trDelta, forward) == 0.0f)
	{
		forward[2] = 1.0f;
	}

#ifdef SP_GAME
	theFxScheduler.PlayEffect("rocket/shot", cent->lerpOrigin, forward);
#else
	trap->FX_PlayEffectID(cgs.effects.rocketShotEffect, cent->lerpOrigin, forward, -1, -1, qfalse);
#endif
}

/*
---------------------------
FX_RocketHitWall
---------------------------
*/

void FX_RocketHitWall(vec3_t origin, vec3_t normal)
{
#ifdef SP_GAME
	theFxScheduler.PlayEffect("rocket/explosion", origin, normal);
#else
	trap->FX_PlayEffectID(cgs.effects.rocketExplosionEffect, origin, normal, -1, -1, qfalse);
#endif
}

/*
---------------------------
FX_RocketHitPlayer
---------------------------
*/

void FX_RocketHitPlayer(vec3_t origin, vec3_t normal, qboolean humanoid)
{
#ifdef SP_GAME
	theFxScheduler.PlayEffect("rocket/explosion", origin, normal);
}

/*
---------------------------
FX_RocketAltProjectileThink
---------------------------
*/

void FX_RocketAltProjectileThink(centity_t* cent, const weaponInfo_s* weapon)
{
#else
	trap->FX_PlayEffectID(cgs.effects.rocketExplosionEffect, origin, normal, -1, -1, qfalse);
}

/*
---------------------------
FX_RocketAltProjectileThink
---------------------------
*/

void FX_RocketAltProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon)
{
#endif
	vec3_t forward = { 0 };

	if (VectorNormalize2(cent->currentState.pos.trDelta, forward) == 0.0f)
	{
		forward[2] = 1.0f;
	}

#ifdef SP_GAME
	theFxScheduler.PlayEffect("rocket/shot", cent->lerpOrigin, forward);
}
#else
	trap->FX_PlayEffectID(cgs.effects.rocketShotEffect, cent->lerpOrigin, forward, -1, -1, qfalse);
}
#endif
