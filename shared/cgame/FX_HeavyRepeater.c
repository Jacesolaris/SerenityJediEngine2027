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

// Heavy Repeater Weapon

#ifdef SP_GAME
#include "cgame/cg_headers.h"

#include "cgame/cg_media.h"
#include "cgame/FxScheduler.h"

/*
---------------------------
FX_RepeaterProjectileThink
---------------------------
*/

void FX_RepeaterProjectileThink(centity_t* cent, const weaponInfo_s* weapon)
{
#else
#include "cgame/cg_local.h"

void FX_ShotTailScale(const centity_t* cent, vec3_t forward); // fx_blaster.c: a fresh shot's short tail (as SP)

/*
---------------------------
FX_RepeaterProjectileThink
---------------------------
*/

void FX_RepeaterProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon)
{
#endif
	vec3_t forward = { 0 };

	if (VectorNormalize2(cent->currentState.pos.trDelta, forward) == 0.0f)
	{
		forward[2] = 1.0f;
	}

#ifdef SP_GAME
	theFxScheduler.PlayEffect(cgs.effects.repeaterProjectileEffect, cent->lerpOrigin, forward);
#else
	FX_ShotTailScale(cent, forward);

	trap->FX_PlayEffectID(cgs.effects.repeaterProjectileEffect, cent->lerpOrigin, forward, -1, -1, qfalse);
#endif
}

/*
------------------------
FX_RepeaterHitWall
------------------------
*/

void FX_RepeaterHitWall(vec3_t origin, vec3_t normal)
{
#ifdef SP_GAME
	theFxScheduler.PlayEffect(cgs.effects.repeaterWallImpactEffect, origin, normal);
}

/*
------------------------
FX_RepeaterHitPlayer
------------------------
*/

void FX_RepeaterHitPlayer(gentity_t* hit, vec3_t origin, vec3_t normal, const qboolean humanoid)
{
	if (humanoid)
	{
		if (hit && hit->client && hit->ghoul2.size())
		{
			CG_AddGhoul2Mark(cgs.media.bdecal_bodyburn1, flrand(3.5, 4.0), origin, normal, hit->s.number,
				hit->client->ps.origin, hit->client->renderInfo.legsYaw, hit->ghoul2, hit->s.modelScale,
				Q_irand(10000, 13000));
		}
		theFxScheduler.PlayEffect(cgs.effects.repeaterFleshImpactEffect, origin, normal);
	}
	else
	{
		theFxScheduler.PlayEffect(cgs.effects.blasterDroidImpactEffect, origin, normal);
	}
}

/*
------------------------------
FX_RepeaterAltProjectileThink
-----------------------------
*/

void FX_RepeaterAltProjectileThink(centity_t* cent, const weaponInfo_s* weapon)
{
#else
	trap->FX_PlayEffectID(cgs.effects.repeaterWallImpactEffect, origin, normal, -1, -1, qfalse);
}

/*
------------------------
FX_RepeaterHitPlayer
------------------------
*/

void FX_RepeaterHitPlayer(vec3_t origin, vec3_t normal, const qboolean humanoid)
{
	if (humanoid)
	{
		trap->FX_PlayEffectID(cgs.effects.repeaterFleshImpactEffect, origin, normal, -1, -1, qfalse);
	}
	else
	{
		trap->FX_PlayEffectID(cgs.effects.blasterDroidImpactEffect, origin, normal, -1, -1, qfalse);
	}
}

static void CG_DistortionOrb(centity_t* cent)
{
	refEntity_t ent = { 0 };
	vec3_t ang = { 0 };
	const float scale = 0.5f;

	if (!cg_renderToTextureFX.integer)
	{
		return;
	}
	memset(&ent, 0, sizeof ent);

	VectorCopy(cent->lerpOrigin, ent.origin);

	VectorSubtract(ent.origin, cg.refdef.vieworg, ent.axis[0]);
	const float vLen = VectorLength(ent.axis[0]);
	if (VectorNormalize(ent.axis[0]) <= 0.1f)
	{
		// Entity is right on vieworg.  quit.
		return;
	}

	//	VectorCopy(cg.refdef.viewaxis[2], ent.axis[2]);
	//	CrossProduct(ent.axis[0], ent.axis[2], ent.axis[1]);
	vectoangles(ent.axis[0], ang);
	ang[ROLL] = cent->trickAlpha;
	cent->trickAlpha += 16; //spin the half-sphere to give a "screwdriver" effect
	AnglesToAxis(ang, ent.axis);

	//radius must be a power of 2, and is the actual captured texture size
	if (vLen < 128)
	{
		ent.radius = 256;
	}
	else if (vLen < 256)
	{
		ent.radius = 128;
	}
	else if (vLen < 512)
	{
		ent.radius = 64;
	}
	else
	{
		ent.radius = 32;
	}

	VectorScale(ent.axis[0], scale, ent.axis[0]);
	VectorScale(ent.axis[1], scale, ent.axis[1]);
	VectorScale(ent.axis[2], -scale, ent.axis[2]);

	ent.hModel = cgs.media.halfShieldModel;
	ent.customShader = 0;

#if 1
	ent.renderfx = RF_DISTORTION | RF_RGB_TINT;

	//tint the whole thing a shade of blue
	ent.shaderRGBA[0] = 200.0f;
	ent.shaderRGBA[1] = 200.0f;
	ent.shaderRGBA[2] = 255.0f;
#else //no tint
	ent.renderfx = RF_DISTORTION;
#endif

	trap->R_AddRefEntityToScene(&ent);
}

/*
------------------------------
FX_RepeaterAltProjectileThink
-----------------------------
*/

void FX_RepeaterAltProjectileThink(centity_t* cent, const struct weaponInfo_s* weapon)
{
#endif
	vec3_t forward = { 0 };

	if (VectorNormalize2(cent->currentState.pos.trDelta, forward) == 0.0f)
	{
		forward[2] = 1.0f;
	}

#ifdef SP_GAME
	theFxScheduler.PlayEffect(cgs.effects.repeaterAltProjectileEffect, cent->lerpOrigin, forward);
#else
	if (cg_repeaterOrb.integer)
	{
		CG_DistortionOrb(cent);
	}
	trap->FX_PlayEffectID(cgs.effects.repeaterAltProjectileEffect, cent->lerpOrigin, forward, -1, -1, qfalse);
#endif
}

/*
------------------------
FX_RepeaterAltHitWall
------------------------
*/

void FX_RepeaterAltHitWall(vec3_t origin, vec3_t normal)
{
#ifdef SP_GAME
	theFxScheduler.PlayEffect(cgs.effects.repeaterAltWallImpactEffect, origin, normal);
}

/*
------------------------
FX_RepeaterAltHitPlayer
------------------------
*/

void FX_RepeaterAltHitPlayer(gentity_t* hit, vec3_t origin, vec3_t normal, const qboolean humanoid)
{
	if (humanoid)
	{
		if (hit && hit->client && hit->ghoul2.size())
		{
			CG_AddGhoul2Mark(cgs.media.bdecal_bodyburn1, flrand(3.5, 4.0), origin, normal, hit->s.number,
				hit->client->ps.origin, hit->client->renderInfo.legsYaw, hit->ghoul2, hit->s.modelScale,
				Q_irand(10000, 13000));
		}
		theFxScheduler.PlayEffect(cgs.effects.repeaterAltWallImpactEffect, origin);
	}
	else
	{
		theFxScheduler.PlayEffect(cgs.effects.blasterDroidImpactEffect, origin, normal);
	}
}

void FX_CloneProjectileThink(centity_t* cent, const weaponInfo_s* weapon)
{
	vec3_t forward = {};

	if (cent->currentState.eFlags & EF_USE_ANGLEDELTA)
	{
		AngleVectors(cent->currentState.angles, forward, nullptr, nullptr);
	}
	else
	{
		if (VectorNormalize2(cent->gent->s.pos.trDelta, forward) == 0.0f)
		{
			if (VectorNormalize2(cent->currentState.pos.trDelta, forward) == 0.0f)
			{
				forward[2] = 1.0f;
			}
		}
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

	theFxScheduler.PlayEffect(cgs.effects.cloneShotEffect, cent->lerpOrigin, forward);
}
/*
-------------------------
FX_CloneWeaponHitWall / FX_CloneWeaponHitPlayer: the Z-6's bolt impacts (MovieDuels' clone impacts)
-------------------------
*/
void FX_CloneWeaponHitWall(vec3_t origin, vec3_t normal)
{
	theFxScheduler.PlayEffect(cgs.effects.cloneWallImpactEffect, origin, normal);
}

void FX_CloneWeaponHitPlayer(gentity_t* hit, vec3_t origin, vec3_t normal, const qboolean humanoid)
{
	if (hit && hit->client && hit->ghoul2.size())
	{
		CG_AddGhoul2Mark(humanoid ? cgs.media.bdecal_bodyburn1 : cgs.media.bdecal_burnmark1, flrand(3.5, 4.0), origin,
			normal, hit->s.number, hit->client->ps.origin, hit->client->renderInfo.legsYaw, hit->ghoul2,
			hit->s.modelScale, Q_irand(10000, 13000));
	}

	theFxScheduler.PlayEffect(cgs.effects.cloneFleshImpactEffect, origin, normal);
}
#else
	trap->FX_PlayEffectID(cgs.effects.repeaterAltWallImpactEffect, origin, normal, -1, -1, qfalse);
}

/*
------------------------
FX_RepeaterAltHitPlayer
------------------------
*/

void FX_RepeaterAltHitPlayer(vec3_t origin, vec3_t normal, const qboolean humanoid)
{
	if (humanoid)
	{
		trap->FX_PlayEffectID(cgs.effects.repeaterAltWallImpactEffect, origin, normal, -1, -1, qfalse);
	}
	else
	{
		trap->FX_PlayEffectID(cgs.effects.blasterDroidImpactEffect, origin, normal, -1, -1, qfalse);
	}
}
#endif
