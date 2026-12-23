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

// Bowcaster Weapon

#ifdef SP_GAME
#include "cgame/cg_headers.h"

#include "cgame/cg_media.h"
#include "cgame/FxScheduler.h"

/*
---------------------------
FX_BowcasterProjectileThink
---------------------------
*/

void FX_BowcasterProjectileThink(centity_t* cent, const weaponInfo_s* weapon)
{
	vec3_t forward = {};

	if (VectorNormalize2(cent->gent->s.pos.trDelta, forward) == 0.0f)
	{
#else
#include "cgame/cg_local.h"

void FX_ShotTailScale(const centity_t* cent, vec3_t forward); // fx_blaster.c: a fresh shot's short tail (as SP)

/*
---------------------------
FX_BowcasterProjectileThink
---------------------------
*/

void FX_BowcasterProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon)
{
	vec3_t forward = { 0 };
#endif
		if (VectorNormalize2(cent->currentState.pos.trDelta, forward) == 0.0f)
		{
			forward[2] = 1.0f;
		}
#ifdef SP_GAME
	}

	// hack the scale of the forward vector if we were just fired or bounced...this will shorten up the tail for a split second so tails don't clip so harshly
	int dif = cg.time - cent->gent->s.pos.trTime;

	if (dif < 75)
	{
		if (dif < 0)
		{
			dif = 0;
		}

		const float scale = dif / 75.0f * 0.95f + 0.05f;

		VectorScale(forward, scale, forward);
	}

	theFxScheduler.PlayEffect(cgs.effects.bowcasterShotEffect, cent->lerpOrigin, forward);
#else
	FX_ShotTailScale(cent, forward);

	trap->FX_PlayEffectID(cgs.effects.bowcasterShotEffect, cent->lerpOrigin, forward, -1, -1, qfalse);
#endif
}

/*
---------------------------
FX_BowcasterHitWall
---------------------------
*/

void FX_BowcasterHitWall(vec3_t origin, vec3_t normal)
{
#ifdef SP_GAME
	theFxScheduler.PlayEffect(cgs.effects.bowcasterImpactEffect, origin, normal);
}

/*
---------------------------
FX_BowcasterHitPlayer
---------------------------
*/

void FX_BowcasterHitPlayer(gentity_t* hit, vec3_t origin, vec3_t normal, const qboolean humanoid)
{
	if (humanoid)
	{
		if (hit && hit->client && hit->ghoul2.size())
		{
			CG_AddGhoul2Mark(cgs.media.bdecal_bodyburn1, flrand(3.5, 4.0), origin, normal, hit->s.number,
				hit->client->ps.origin, hit->client->renderInfo.legsYaw, hit->ghoul2, hit->s.modelScale,
				Q_irand(10000, 13000));
		}
		theFxScheduler.PlayEffect(cgs.effects.blasterFleshImpactEffect, origin, normal);
	}
	else
	{
		theFxScheduler.PlayEffect(cgs.effects.blasterDroidImpactEffect, origin, normal);
	}
}
#else
	trap->FX_PlayEffectID(cgs.effects.bowcasterImpactEffect, origin, normal, -1, -1, qfalse);
}

/*
---------------------------
FX_BowcasterHitPlayer
---------------------------
*/

void FX_BowcasterHitPlayer(vec3_t origin, vec3_t normal, const qboolean humanoid)
{
	if (humanoid)
	{
		trap->FX_PlayEffectID(cgs.effects.blasterFleshImpactEffect, origin, normal, -1, -1, qfalse);
	}
	else
	{
		trap->FX_PlayEffectID(cgs.effects.blasterDroidImpactEffect, origin, normal, -1, -1, qfalse);
	}
}

/*
------------------------------
FX_BowcasterAltProjectileThink
------------------------------
*/

void FX_BowcasterAltProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon)
{
	vec3_t forward = { 0 };

	if (VectorNormalize2(cent->currentState.pos.trDelta, forward) == 0.0f)
	{
		forward[2] = 1.0f;
	}
	FX_ShotTailScale(cent, forward);

	trap->FX_PlayEffectID(cgs.effects.bowcasterShotEffect, cent->lerpOrigin, forward, -1, -1, qfalse);
}
#endif
