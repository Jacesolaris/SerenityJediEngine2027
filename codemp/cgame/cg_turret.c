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

#include "cg_local.h"
#include "qcommon/q_shared.h"
#include "ghoul2/G2.h"
#include "game/md_forcecrush.h"

extern int CG_ForceCrushSnaps(const centity_t* cent); // cg_players.c

//rww - The turret is heavily dependant on bone angles. We can't happily set that on the server, so it is done client-only.

void CreepToPosition(vec3_t ideal, vec3_t current)
{
	const float max_degree_switch = 90;
	int degrees_negative = 0;
	int degrees_positive = 0;
	int do_negative = 0;

	int angle_ideal = (int)ideal[YAW];
	int angle_current = (int)current[YAW];

	if (angle_ideal <= angle_current)
	{
		degrees_negative = angle_current - angle_ideal;

		degrees_positive = 360 - angle_current + angle_ideal;
	}
	else
	{
		degrees_negative = angle_current + (360 - angle_ideal);

		degrees_positive = angle_ideal - angle_current;
	}

	if (degrees_negative < degrees_positive)
	{
		do_negative = 1;
	}

	if (do_negative)
	{
		current[YAW] -= max_degree_switch;

		if (current[YAW] < ideal[YAW] && current[YAW] + max_degree_switch * 2 >= ideal[YAW])
		{
			current[YAW] = ideal[YAW];
		}

		if (current[YAW] < 0)
		{
			current[YAW] += 361;
		}
	}
	else
	{
		current[YAW] += max_degree_switch;

		if (current[YAW] > ideal[YAW] && current[YAW] - max_degree_switch * 2 <= ideal[YAW])
		{
			current[YAW] = ideal[YAW];
		}

		if (current[YAW] > 360)
		{
			current[YAW] -= 361;
		}
	}

	if (ideal[PITCH] < 0)
	{
		ideal[PITCH] += 360;
	}

	angle_ideal = (int)ideal[PITCH];
	angle_current = (int)current[PITCH];

	do_negative = 0;

	if (angle_ideal <= angle_current)
	{
		degrees_negative = angle_current - angle_ideal;

		degrees_positive = 360 - angle_current + angle_ideal;
	}
	else
	{
		degrees_negative = angle_current + (360 - angle_ideal);

		degrees_positive = angle_ideal - angle_current;
	}

	if (degrees_negative < degrees_positive)
	{
		do_negative = 1;
	}

	if (do_negative)
	{
		current[PITCH] -= max_degree_switch;

		if (current[PITCH] < ideal[PITCH] && current[PITCH] + max_degree_switch * 2 >= ideal[PITCH])
		{
			current[PITCH] = ideal[PITCH];
		}

		if (current[PITCH] < 0)
		{
			current[PITCH] += 361;
		}
	}
	else
	{
		current[PITCH] += max_degree_switch;

		if (current[PITCH] > ideal[PITCH] && current[PITCH] - max_degree_switch * 2 <= ideal[PITCH])
		{
			current[PITCH] = ideal[PITCH];
		}

		if (current[PITCH] > 360)
		{
			current[PITCH] -= 361;
		}
	}
}

void TurretClientRun(centity_t* ent)
{
	static int crushed[MAX_GENTITIES]; // (2026-12-23) so many times the force grip wrenched it, as it is drawn
	const int num = ent->currentState.number;

	if (!ent->ghoul2)
	{
		trap->G2API_InitGhoul2Model(&ent->ghoul2, CG_ConfigString(CS_MODELS + ent->currentState.modelIndex), 0, 0, 0, 0,
			0);

		if (!ent->ghoul2)
		{
			//bad
			return;
		}

		ent->torsoBolt = trap->G2API_AddBolt(ent->ghoul2, 0, "*flash02");
		crushed[num] = 0;

		trap->G2API_SetBoneAngles(ent->ghoul2, 0, "bone_hinge", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_Y,
			POSITIVE_Z, POSITIVE_X, NULL, 100, cg.time);
		trap->G2API_SetBoneAngles(ent->ghoul2, 0, "bone_gback", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_Y,
			POSITIVE_Z, POSITIVE_X, NULL, 100, cg.time);
		trap->G2API_SetBoneAngles(ent->ghoul2, 0, "bone_barrel", vec3_origin, BONE_ANGLES_POSTMULT, POSITIVE_Y,
			POSITIVE_Z, POSITIVE_X, NULL, 100, cg.time);

		trap->G2API_SetBoneAnim(ent->ghoul2, 0, "model_root", 0, 11, BONE_ANIM_OVERRIDE_FREEZE, 0.8f, cg.time, 0, 0);

		ent->turAngles[ROLL] = 0;
		ent->turAngles[PITCH] = 90;
		ent->turAngles[YAW] = 0;

		const weaponInfo_t* weapon_info = &cg_weapons[WP_TURRET];

		if (!weapon_info->registered)
		{
			CG_RegisterWeapon(WP_TURRET);
		}
	}

	if (crushed[num] != CG_ForceCrushSnaps(ent))
	{
		crushed[num] = CG_ForceCrushSnaps(ent);
		for (int i = 0; i < FORCECRUSH_GUN_BONES; i++)
		{
			const qboolean hinge = !Q_stricmp("bone_hinge", forceCrushGuns[i].bone) ? qtrue : qfalse;
			vec3_t angles = { 0 };
			if (!forceCrushGuns[i].sentry)
			{
				continue;
			}
			ForceCrush_GunBend(i, crushed[num], angles);
			if (hinge)
			{
				VectorAdd(angles, ent->turAngles, angles); // (from where it aims, set as below)
			}
			trap->G2API_SetBoneAngles(ent->ghoul2, 0, forceCrushGuns[i].bone, angles, hinge ? BONE_ANGLES_REPLACE
				: BONE_ANGLES_POSTMULT, hinge ? NEGATIVE_Y : POSITIVE_Y, hinge ? NEGATIVE_Z : POSITIVE_Z,
				hinge ? NEGATIVE_X : POSITIVE_X, NULL, FORCECRUSH_BLEND, cg.time);
		}
	}
	if (crushed[num])
	{
		return; // it does not aim meanwhile
	}

	if (ent->currentState.fireflag == 2)
	{
		//I'm about to blow
		trap->G2API_SetBoneAngles(ent->ghoul2, 0, "bone_hinge", ent->turAngles, BONE_ANGLES_REPLACE, NEGATIVE_Y,
			NEGATIVE_Z, NEGATIVE_X, NULL, 100, cg.time);
		return;
	}
	if (ent->currentState.fireflag && ent->bolt4 != ent->currentState.fireflag)
	{
		vec3_t muzzle_org = { 0 }, muzzle_dir = { 0 };
		mdxaBone_t boltMatrix = { 0 };

		trap->G2API_GetBoltMatrix(ent->ghoul2, 0, ent->torsoBolt, &boltMatrix, /*ent->lerpAngles*/vec3_origin,
			ent->lerpOrigin, cg.time, cgs.game_models, ent->modelScale);
		BG_GiveMeVectorFromMatrix(&boltMatrix, ORIGIN, muzzle_org);
		BG_GiveMeVectorFromMatrix(&boltMatrix, NEGATIVE_X, muzzle_dir);

		trap->FX_PlayEffectID(cgs.effects.mTurretMuzzleFlash, muzzle_org, muzzle_dir, -1, -1, qfalse);

		ent->bolt4 = ent->currentState.fireflag;
	}
	else if (!ent->currentState.fireflag)
	{
		ent->bolt4 = 0;
	}

	if (ent->currentState.bolt2 != ENTITYNUM_NONE)
	{
		//turn toward the enemy
		const centity_t* enemy = &cg_entities[ent->currentState.bolt2];

		if (enemy)
		{
			vec3_t en_ang = { 0 };
			vec3_t en_pos = { 0 };

			VectorCopy(enemy->currentState.pos.trBase, en_pos);

			VectorSubtract(en_pos, ent->lerpOrigin, en_ang);
			VectorNormalize(en_ang);
			vectoangles(en_ang, en_ang);
			en_ang[ROLL] = 0;
			en_ang[PITCH] += 90;

			CreepToPosition(en_ang, ent->turAngles);
		}
	}
	else
	{
		vec3_t idleAng = { 0 };

		if (ent->turAngles[YAW] > 360)
		{
			ent->turAngles[YAW] -= 361;
		}

		if (!ent->dustTrailTime)
		{
			ent->dustTrailTime = cg.time;
		}

		float turn_amount = ((double)cg.time - ent->dustTrailTime) * 0.03;

		if (turn_amount > 360)
		{
			turn_amount = 360;
		}

		idleAng[PITCH] = 90;
		idleAng[ROLL] = 0;
		idleAng[YAW] = ent->turAngles[YAW] + turn_amount;
		ent->dustTrailTime = cg.time;

		CreepToPosition(idleAng, ent->turAngles);
	}

	if (cg.time < ent->frame_minus1_refreshed)
	{
		ent->frame_minus1_refreshed = cg.time;
		return;
	}

	ent->frame_minus1_refreshed = cg.time;
	trap->G2API_SetBoneAngles(ent->ghoul2, 0, "bone_hinge", ent->turAngles, BONE_ANGLES_REPLACE, NEGATIVE_Y, NEGATIVE_Z,
		NEGATIVE_X, NULL, 100, cg.time);
}