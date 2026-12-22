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

// cg_view.c -- setup all the parameters (position, angle, etc)
// for a 3D rendering
#include "cg_local.h"
#include "game/bg_saga.h"

#define MASK_CAMERACLIP (MASK_SOLID|CONTENTS_PLAYERCLIP)
#define CAMERA_SIZE	4

#define LONG_LEAP_CAMERA_RANGE	70.0f	// force long leap: this much further back
#define LONG_LEAP_CAMERA_DROP	16.0f	// and aimed this much lower (the body, not above the head)
#define LONG_LEAP_CAMERA_SPEED	4.0f	// easing in and out: 1 / 4 s

/*
===============
CG_LongLeapCameraBlend

0..1: how far the third person camera has eased into the force long leap view (the leap and its landing slide).
In the flying pose the body lies below the usual (head height) camera, so the camera moves back and aims lower.
===============
*/
static float CG_LongLeapCameraBlend(void)
{
	static float blend = 0.0f;
	static int lastTime = 0;
	const int anim = cg.predictedPlayerState.legsAnim;
	const qboolean leaping = (qboolean)(cg.renderingThirdPerson
		&& (anim == BOTH_FORCELONGLEAP_START || anim == BOTH_FORCELONGLEAP_ATTACK || anim == BOTH_FORCELONGLEAP_ATTACK2
			|| anim == BOTH_FORCELONGLEAP_LAND || anim == BOTH_FORCELONGLEAP_LAND2
			|| anim == BOTH_FORCEJUMPDASH_START || anim == BOTH_FORCEJUMPDASH_ATTACK || anim == BOTH_FORCEJUMPDASH_LAND));

	if (cg.time != lastTime)
	{
		float step = (cg.time - lastTime) * 0.001f * LONG_LEAP_CAMERA_SPEED;

		if (step < 0.0f || step > 1.0f)
		{// map change, pause
			step = 1.0f;
		}
		lastTime = cg.time;
		blend += leaping ? step : -step;
		if (blend < 0.0f)
		{
			blend = 0.0f;
		}
		else if (blend > 1.0f)
		{
			blend = 1.0f;
		}
	}
	return blend;
}

#define MEDITATE_CAMERA_RETURN	6.0f	// after meditating the camera swings back behind the player in about 1 / 6 s

/*
===============
CG_MeditateCameraOrbit

While meditating (the meditate anims, not their ends) the mouse orbits the third person camera around the player:
pmove holds the view angles there (the body keeps facing), so the orbit is the mouse movement since the meditation
began, read from the user commands. Afterwards the camera swings back behind the player.
The same while spectating and following a player in third person (PMF_FOLLOW): the view angles are the followed
player's, so the spectator's own mouse orbits the camera around him (and the orbit stays while following, also when
switching to the next player). When the follow ends the camera swings back as after meditating.
===============
*/
static void CG_MeditateCameraOrbit(float* yaw, float* pitch)
{
	static qboolean active = qfalse;
	static short startYaw, startPitch;
	static float orbitYaw = 0.0f, orbitPitch = 0.0f;
	static int lastTime = 0;
	const int anim = cg.predictedPlayerState.legsAnim;
	const qboolean following = (qboolean)(cg.renderingThirdPerson && cg.snap
		&& cg.snap->ps.pm_flags & PMF_FOLLOW); // spectator following a player
	const qboolean meditating = (qboolean)(following || cg.renderingThirdPerson
		&& cg.predictedPlayerState.stats[STAT_HEALTH] > 0
		&& (anim == BOTH_MEDITATE || anim == BOTH_MEDITATE1 || anim == BOTH_MEDITATE_SABER));
	usercmd_t cmd = { 0 };

	trap->GetUserCmd(trap->GetCurrentCmdNumber(), &cmd);

	if (meditating)
	{
		if (!active)
		{
			active = qtrue;
			startYaw = (short)(cmd.angles[YAW] - ANGLE2SHORT(orbitYaw));
			startPitch = (short)(cmd.angles[PITCH] - ANGLE2SHORT(orbitPitch));
		}
		orbitYaw = SHORT2ANGLE((short)(cmd.angles[YAW] - startYaw));
		orbitPitch = SHORT2ANGLE((short)(cmd.angles[PITCH] - startPitch));
		// keep the camera between below the chin and above the head
		if (orbitPitch + cg.predictedPlayerState.viewangles[PITCH] > 70.0f)
		{
			orbitPitch = 70.0f - cg.predictedPlayerState.viewangles[PITCH];
			startPitch = (short)(cmd.angles[PITCH] - ANGLE2SHORT(orbitPitch));
		}
		else if (orbitPitch + cg.predictedPlayerState.viewangles[PITCH] < -60.0f)
		{
			orbitPitch = -60.0f - cg.predictedPlayerState.viewangles[PITCH];
			startPitch = (short)(cmd.angles[PITCH] - ANGLE2SHORT(orbitPitch));
		}
	}
	else
	{
		float step = (cg.time - lastTime) * 0.001f * MEDITATE_CAMERA_RETURN;

		if (step < 0.0f || step > 1.0f)
		{// map change, pause
			step = 1.0f;
		}
		active = qfalse;
		orbitYaw = AngleNormalize180(orbitYaw);
		orbitYaw -= orbitYaw * step;
		orbitPitch -= orbitPitch * step;
		if (fabs(orbitYaw) < 0.1f && fabs(orbitPitch) < 0.1f)
		{
			orbitYaw = orbitPitch = 0.0f;
		}
	}
	lastTime = cg.time;

	*yaw += orbitYaw;
	*pitch += orbitPitch;
}

/*
=============================================================================

  MODEL TESTING

The viewthing and gun positioning tools from Q2 have been integrated and
enhanced into a single model testing facility.

Model viewing can begin with either "testmodel <modelname>" or "testgun <modelname>".

The names must be the full pathname after the basedir, like
"models/weapons/v_launch/tris.md3" or "players/male/tris.md3"

Testmodel will create a fake entity 100 units in front of the current view
position, directly facing the viewer.  It will remain immobile, so you can
move around it to view it from different angles.

Testgun will cause the model to follow the player around and supress the real
view weapon model.  The default frame 0 of most guns is completely off screen,
so you will probably have to cycle a couple frames to see it.

"nextframe", "prevframe", "nextskin", and "prevskin" commands will change the
frame or skin of the testmodel.  These are bound to F5, F6, F7, and F8 in
q3default.cfg.

If a gun is being tested, the "gun_x", "gun_y", and "gun_z" variables will let
you adjust the positioning.

Note that none of the model testing features update while the game is paused, so
it may be convenient to test with deathmatch set to 1 so that bringing down the
console doesn't pause the game.

=============================================================================
*/

/*
=================
CG_TestModel_f

Creates an entity in front of the current position, which
can then be moved around
=================
*/
void CG_TestModel_f(void)
{
	vec3_t angles = { 0 };

	memset(&cg.testModelEntity, 0, sizeof cg.testModelEntity);
	if (trap->Cmd_Argc() < 2)
	{
		return;
	}

	Q_strncpyz(cg.testModelName, CG_Argv(1), MAX_QPATH);
	cg.testModelEntity.hModel = trap->R_RegisterModel(cg.testModelName);

	if (trap->Cmd_Argc() == 3)
	{
		cg.testModelEntity.backlerp = atof(CG_Argv(2));
		cg.testModelEntity.frame = 1;
		cg.testModelEntity.oldframe = 0;
	}
	if (!cg.testModelEntity.hModel)
	{
		trap->Print("Can't register model\n");
		return;
	}

	VectorMA(cg.refdef.vieworg, 100, cg.refdef.viewaxis[0], cg.testModelEntity.origin);

	angles[PITCH] = 0;
	angles[YAW] = 180 + cg.refdef.viewangles[1];
	angles[ROLL] = 0;

	AnglesToAxis(angles, cg.testModelEntity.axis);
	cg.testGun = qfalse;
}

/*
=================
CG_TestGun_f

Replaces the current view weapon with the given model
=================
*/
void CG_TestGun_f(void)
{
	CG_TestModel_f();
	cg.testGun = qtrue;
	cg.testModelEntity.renderfx = RF_DEPTHHACK | RF_FIRST_PERSON;
}

void CG_TestModelNextFrame_f(void)
{
	cg.testModelEntity.frame++;
	trap->Print("frame %i\n", cg.testModelEntity.frame);
}

void CG_TestModelPrevFrame_f(void)
{
	cg.testModelEntity.frame--;
	if (cg.testModelEntity.frame < 0)
	{
		cg.testModelEntity.frame = 0;
	}
	trap->Print("frame %i\n", cg.testModelEntity.frame);
}

void CG_TestModelNextSkin_f(void)
{
	cg.testModelEntity.skinNum++;
	trap->Print("skin %i\n", cg.testModelEntity.skinNum);
}

void CG_TestModelPrevSkin_f(void)
{
	cg.testModelEntity.skinNum--;
	if (cg.testModelEntity.skinNum < 0)
	{
		cg.testModelEntity.skinNum = 0;
	}
	trap->Print("skin %i\n", cg.testModelEntity.skinNum);
}

static void CG_AddTestModel(void)
{
	// re-register the model, because the level may have changed
	cg.testModelEntity.hModel = trap->R_RegisterModel(cg.testModelName);
	if (!cg.testModelEntity.hModel)
	{
		trap->Print("Can't register model\n");
		return;
	}

	// if testing a gun, set the origin reletive to the view origin
	if (cg.testGun)
	{
		VectorCopy(cg.refdef.vieworg, cg.testModelEntity.origin);
		VectorCopy(cg.refdef.viewaxis[0], cg.testModelEntity.axis[0]);
		VectorCopy(cg.refdef.viewaxis[1], cg.testModelEntity.axis[1]);
		VectorCopy(cg.refdef.viewaxis[2], cg.testModelEntity.axis[2]);

		// allow the position to be adjusted
		for (int i = 0; i < 3; i++)
		{
			cg.testModelEntity.origin[i] += cg.refdef.viewaxis[0][i] * cg_gunX.value;
			cg.testModelEntity.origin[i] += cg.refdef.viewaxis[1][i] * cg_gunY.value;
			cg.testModelEntity.origin[i] += cg.refdef.viewaxis[2][i] * cg_gunZ.value;
		}
	}

	trap->R_AddRefEntityToScene(&cg.testModelEntity);
}

//============================================================================

/*
=================
CG_CalcVrect

Sets the coordinates of the rendered window
=================
*/
void CG_CalcVrect(void)
{
	int size = 0;

	// the intermission should allways be full screen
	if (cg.snap->ps.pm_type == PM_INTERMISSION)
	{
		size = 100;
	}
	else
	{
		// bound normal viewsize
		if (cg_viewsize.integer < 30)
		{
			trap->Cvar_Set("cg_viewsize", "30");
			trap->Cvar_Update(&cg_viewsize);
			size = 30;
		}
		else if (cg_viewsize.integer > 100)
		{
			trap->Cvar_Set("cg_viewsize", "100");
			trap->Cvar_Update(&cg_viewsize);
			size = 100;
		}
		else
		{
			size = cg_viewsize.integer;
		}
	}
	cg.refdef.width = cgs.glconfig.vidWidth * size / 100;
	cg.refdef.width &= ~1;

	cg.refdef.height = cgs.glconfig.vidHeight * size / 100;
	cg.refdef.height &= ~1;

	cg.refdef.x = (cgs.glconfig.vidWidth - cg.refdef.width) / 2;
	cg.refdef.y = (cgs.glconfig.vidHeight - cg.refdef.height) / 2;
}

//==============================================================================

//==============================================================================
//==============================================================================
// this causes a compiler bug on mac MrC compiler
static void CG_StepOffset(void)
{
	// smooth out stair climbing
	const int timeDelta = cg.time - cg.stepTime;
	if (timeDelta < STEP_TIME)
	{
		cg.refdef.vieworg[2] -= cg.stepChange
			* (STEP_TIME - timeDelta) / STEP_TIME;
	}
}

#define CAMERA_DAMP_INTERVAL	50

static vec3_t cameramins = { -CAMERA_SIZE, -CAMERA_SIZE, -CAMERA_SIZE };
static vec3_t cameramaxs = { CAMERA_SIZE, CAMERA_SIZE, CAMERA_SIZE };
vec3_t camerafwd, cameraup;

vec3_t cameraFocusAngles, cameraFocusLoc;
// kjk Q-0016: how far the aim point was pulled in by a wall or ceiling this frame
static vec3_t cameraTargetClip;
vec3_t cameraIdealTarget, cameraIdealLoc;
vec3_t cameraCurTarget = { 0, 0, 0 }, cameraCurLoc = { 0, 0, 0 };
vec3_t cameraOldLoc = { 0, 0, 0 }, cameraNewLoc = { 0, 0, 0 };
int cameraLastFrame = 0;

float cameraLastYaw = 0;
float cameraStiffFactor = 0.0f;

/*
===============
Notes on the camera viewpoint in and out...

cg.refdef.vieworg
--at the start of the function holds the player actor's origin (center of player model).
--it is set to the final view location of the camera at the end of the camera code.
cg.refdef.viewangles
--at the start holds the client's view angles
--it is set to the final view angle of the camera at the end of the camera code.

===============
*/

extern qboolean gCGHasFallVector;
extern vec3_t gCGFallVector;

/*
===============
Cinematic camera blends (from MovieDuels SP): the gunner aim camera (CF_AIMINGGUN) and the saber lock camera
(CF_SABERLOCKING). Each blend goes from 0 = normal third-person camera to 1 = cinematic camera over
CAMERA_BLEND_MS (eased in and out) instead of switching in one frame. The camera is not damped while a blend
is above 0: the blend already eases it, and damping on top made it trail behind and then snap into place.
===============
*/
// CAMERA_BLEND_MS and the aiming camera's angle, pitch, shoulder, vert and range: bg_public.h (the game rebuilds the
// camera for the aim of a player's guns, g_aimConverge)
#define AIM_CAMERA_FOV			60.0f	// closer FOV
#define AIM_CAMERA_ALPHA		1.0f	// fully visible player

// the saber lock camera: the same as SP's (cg_view.cpp cameraBlendFields, 2026-11-09, DH: the MP one was not the same):
// it swings 40.5 to the side and looks down a little, closer and with a narrow FOV (MP had angle 0, pitch 0, side -25.5,
// the normal range and cg_saberlockfov 60). cg_saberlockfov still sets the undersized gunner camera's FOV.
#define SABERLOCK_CAMERA_ANGLE	40.5f
#define SABERLOCK_CAMERA_PITCH	-11.25f
#define SABERLOCK_CAMERA_HORZ	-12.5f
#define SABERLOCK_CAMERA_VERT	-15.5f
#define SABERLOCK_CAMERA_RANGE	82.5f
#define SABERLOCK_CAMERA_FOV	40.5f

// Force Grasp camera (Jace 2026-11-05): a side view like the saber lock's, but pulled back with the normal FOV so the
// player and everyone held (lifted) can be seen
#define GRASP_CAMERA_ANGLE		25.0f
#define GRASP_CAMERA_PITCH		0.0f
#define GRASP_CAMERA_HORZ		-10.0f
#define GRASP_CAMERA_VERT		12.0f
#define GRASP_CAMERA_RANGE		140.0f	// the FOV stays cg_fov

static float cg_aimBlend = 0.0f;
static float cg_saberLockBlend = 0.0f;
static float cg_graspBlend = 0.0f;
static int cg_cameraBlendLastTime = 0;

static float CG_StepCameraBlend(float blend, const qboolean wanted, const float step)
{
	if (wanted)
	{
		blend += step;
		if (blend > 1.0f)
		{
			blend = 1.0f;
		}
		else if (blend <= 0.0f)
		{
			blend = 0.001f; // start blending on the first frame
		}
	}
	else
	{
		blend -= step;
		if (blend < 0.0f)
		{
			blend = 0.0f;
		}
	}
	return blend;
}

static void CG_UpdateCameraBlends(void)
{
	// clamp the step so a time jump (map load, pause) doesn't skip the blend
	int msec = cg.time - cg_cameraBlendLastTime;
	if (msec < 0 || msec > 100)
	{
		msec = 0;
	}
	cg_cameraBlendLastTime = cg.time;
	const float step = msec / CAMERA_BLEND_MS;
	const qboolean can_blend = cg.predictedPlayerState.stats[STAT_HEALTH] > 0 && !cg.predictedPlayerState.m_iVehicleNum;

	if (!cg.renderingThirdPerson || !g_AimingCinematicCamera.integer)
	{
		cg_aimBlend = 0.0f; // first person or camera option off: no blending
	}
	else
	{
		cg_aimBlend = CG_StepCameraBlend(cg_aimBlend,
			can_blend && cg.predictedPlayerState.communicatingflags & (1 << CF_AIMINGGUN), step);
	}

	if (!cg.renderingThirdPerson || !g_saberLockCinematicCamera.integer)
	{
		cg_saberLockBlend = 0.0f;
	}
	else
	{
		cg_saberLockBlend = CG_StepCameraBlend(cg_saberLockBlend,
			can_blend && cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING), step);
	}

	// Force Grasp camera: while the player holds someone with Force Grasp (same option as the saber lock camera)
	if (!cg.renderingThirdPerson || !g_saberLockCinematicCamera.integer)
	{
		cg_graspBlend = 0.0f;
	}
	else
	{
		cg_graspBlend = CG_StepCameraBlend(cg_graspBlend, can_blend && !(cg.predictedPlayerState.communicatingflags
			& (1 << CF_SABERLOCKING)) && cg.predictedPlayerState.fd.forcePowersActive & (1 << FP_GRASP), step);
	}
}

static qboolean CG_CameraBlending(void)
{
	return cg_aimBlend > 0.0f || cg_saberLockBlend > 0.0f || cg_graspBlend > 0.0f;
}

static float CG_CameraBlendEase(const float blend)
{
	return blend * blend * (3.0f - 2.0f * blend); // smoothstep: eases in and out
}

// from the normal camera value to the aiming camera value
static float CG_AimBlendValue(const float normal, const float aimed)
{
	return normal + (aimed - normal) * CG_CameraBlendEase(cg_aimBlend);
}

// from the (normal or aiming) camera value to the saber lock camera value
static float CG_SaberLockBlendValue(const float value, const float locked)
{
	return value + (locked - value) * CG_CameraBlendEase(cg_saberLockBlend);
}

// from the (normal / aiming / saber lock) camera value to the Force Grasp camera value
static float CG_GraspBlendValue(const float value, const float grasp)
{
	return value + (grasp - value) * CG_CameraBlendEase(cg_graspBlend);
}

// the player's own third-person alpha (cg_players.c)
float CG_CameraBlendAlpha(const float alpha)
{
	return CG_AimBlendValue(alpha, AIM_CAMERA_ALPHA);
}

float CG_PredictedHalfWidth(void);

// The aiming camera's sideways offset (viewaxis[1] points left, so negative = over the right shoulder):
// cg_aimShoulder x AIM_CAMERA_SHOULDER, scaled by the player's size (bbox half width against a normal 15, stand
// height against 40, model scale) so a big model gets a bigger shift. cg_aimShoulder 0 = the old centred camera.
static float CG_AimShoulderOffset(const float normal)
{
	return BG_AimShoulderOffset(normal, cg_aimShoulder.value, CG_PredictedHalfWidth(),
		cg.predictedPlayerState.standheight, cg.predictedPlayerState.iModelScale); // the game's the same (2026-12-21)
}

// (SP cg_view.cpp, DH 2026-12-02) Third person: a step up moves the box at once and the camera's target with it. In MP
// only the first-person view smooths a step (CG_StepOffset); up a flight of 16-unit steps the third-person picture
// jolted with every step - and since the foot IK holds the figure's pelvis back at a step, the figure bobbed in the
// picture. The part of a rise that no upward speed explains (on world ground) is taken off the camera's target and
// given back at 0.55 times his speed over the ground (at least 40 units a second); at most 32 units.
//   cg_thirdPersonStepSmooth 1 (0 = as before; +2 = a line per frame)
static float CG_ThirdPersonStepHold(void)
{
	static float hold = 0.0f, last_z = 0.0f;
	static int last_time = 0;
	if (cg.time == last_time)
	{
		return cg_thirdPersonStepSmooth.integer & 1 ? hold : 0.0f; // asked again in the same frame
	}
	const playerState_t* ps = &cg.predictedPlayerState;
	const int dt = cg.time - last_time;
	float rise = 0.0f;
	if (!cg_thirdPersonStepSmooth.integer || last_time == 0 || dt <= 0 || dt > 200 || ps->pm_type != PM_NORMAL)
	{
		hold = 0.0f;
	}
	else
	{
		const float seconds = (float)dt * 0.001f;
		rise = ps->origin[2] - last_z - ps->velocity[2] * seconds;
		if (ps->groundEntityNum == ENTITYNUM_WORLD && rise > 0.5f && rise < 24.0f)
		{
			hold += rise;
			if (hold > 32.0f)
			{
				hold = 32.0f;
			}
		}
		// given back at 0.55 times his speed over the ground, at least 40 units a second
		float back = sqrtf(ps->velocity[0] * ps->velocity[0] + ps->velocity[1] * ps->velocity[1]) * 0.55f;
		if (back < 40.0f)
		{
			back = 40.0f;
		}
		hold -= back * seconds;
		if (hold < 0.0f)
		{
			hold = 0.0f;
		}
	}
	last_z = ps->origin[2];
	last_time = cg.time;
	if (cg_thirdPersonStepSmooth.integer & 2)
	{
		Com_Printf("KAMSTUFE t %d z %.1f rise %.1f hold %.1f on %d\n", cg.time, ps->origin[2], rise, hold, cg_thirdPersonStepSmooth.integer & 1);
	}
	return cg_thirdPersonStepSmooth.integer & 1 ? hold : 0.0f;
}

// (2026-12-08) The sand creature that has the local player in its mouth, or NULL. SP has camera rules of its own for
// this victim (cg_view.cpp, EF_HELD_BY_SAND_CREATURE): the view from in front of the creature, high above the sand,
// measured from the creature - its victim is pulled under the ground. MP had the rancor's rules only, so the camera
// stayed behind a player who went into the sand.
static const centity_t* CG_HeldBySandCreature(void)
{
	if (cg.snap
		&& cg.snap->ps.eFlags2 & EF2_HELD_BY_MONSTER
		&& cg.snap->ps.hasLookTarget
		&& cg.snap->ps.lookTarget >= 0 && cg.snap->ps.lookTarget < ENTITYNUM_WORLD
		&& cg_entities[cg.snap->ps.lookTarget].currentState.eType == ET_NPC
		&& cg_entities[cg.snap->ps.lookTarget].currentState.NPC_class == CLASS_SAND_CREATURE)
	{
		return &cg_entities[cg.snap->ps.lookTarget];
	}
	return NULL;
}

// The wampa holding the local player, or NULL. Its third-person camera follows SP's held-by-wampa view.
static const centity_t* CG_HeldByWampa(void)
{
	if (cg.snap
		&& cg.snap->ps.eFlags2 & EF2_HELD_BY_MONSTER
		&& cg.snap->ps.hasLookTarget
		&& cg.snap->ps.lookTarget >= 0 && cg.snap->ps.lookTarget < ENTITYNUM_WORLD)
	{
		const int num = cg.snap->ps.lookTarget;
		const centity_t* monster = &cg_entities[num];

		if (monster->currentState.eType == ET_NPC
			? monster->currentState.NPC_class == CLASS_WAMPA
			: num < MAX_CLIENTS && !Q_stricmpn(cgs.clientinfo[num].modelName, "wampa", 5))
		{
			return monster;
		}
	}
	return NULL;
}

static float CG_VehCamVertAdd(void);

/*
===============
CG_CalcTargetThirdPersonViewLocation

===============
*/
static void CG_CalcIdealThirdPersonViewTarget(void)
{
	// ----------------------------------------------------------------------
	// Initialize camera focus location
	// ----------------------------------------------------------------------
	if (gCGHasFallVector == qtrue && cg.snap->ps.stats[STAT_HEALTH] > 0)
	{
		VectorCopy(gCGFallVector, cameraFocusLoc);
	}
	else
	{
		VectorCopy(cg.refdef.vieworg, cameraFocusLoc);
	}

	// Add in the new viewheight (eye height)
	cameraFocusLoc[2] += cg.snap->ps.viewheight;
	if (gCGHasFallVector == qfalse || cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		cameraFocusLoc[2] -= CG_ThirdPersonStepHold(); // a step up comes into the picture smoothly (SP)
	}

	// Base ideal target starts at focus location
	VectorCopy(cameraFocusLoc, cameraIdealTarget);

	if (CG_HeldBySandCreature())
	{
		// as SP: look at a point high above the victim
		cameraIdealTarget[2] += 192;
		return;
	}
	if (CG_HeldByWampa())
	{
		cameraIdealTarget[2] -= 48;
		return;
	}

	// ----------------------------------------------------------------------
	// Local aiming offsets (MP does NOT have cg.overrides)
	// ----------------------------------------------------------------------
	float localAngleOffset = cg_thirdPersonAngle.value;
	float localPitchOffset = cg_thirdPersonPitchOffset.value;
	float localHorzOffset = cg_thirdPersonHorzOffset.value;
	float localVertOffset = cg_thirdPersonVertOffset.value;

	// ----------------------------------------------------------------------
	// Vehicle camera overrides
	// ----------------------------------------------------------------------
	if (cg.snap && cg.snap->ps.m_iVehicleNum)
	{
		const centity_t* veh = &cg_entities[cg.snap->ps.m_iVehicleNum];

		if (veh->m_pVehicle &&
			veh->m_pVehicle->m_pVehicleInfo->cameraOverride)
		{
			if (veh->m_pVehicle->m_pVehicleInfo->cameraPitchDependantVertOffset)
			{
				if (cg.snap->ps.viewangles[PITCH] > 0.0f)
				{
					localVertOffset = 130.0f + cg.predictedPlayerState.viewangles[PITCH] * -10.0f;
					if (localVertOffset < -170.0f)
					{
						localVertOffset = -170.0f;
					}
				}
				else if (cg.snap->ps.viewangles[PITCH] < 0.0f)
				{
					localVertOffset = 130.0f + cg.predictedPlayerState.viewangles[PITCH] * -5.0f;
					if (localVertOffset > 130.0f)
					{
						localVertOffset = 130.0f;
					}
				}
				else
				{
					localVertOffset = 30.0f;
				}
			}
			else
			{
				//(2026-12-14) + the player's camera preset (cg_vehCamPreset)
				localVertOffset = veh->m_pVehicle->m_pVehicleInfo->cameraVertOffset + CG_VehCamVertAdd();
			}
		}
		else if (veh->m_pVehicle &&
			veh->m_pVehicle->m_pVehicleInfo &&
			veh->m_pVehicle->m_pVehicleInfo->type == VH_ANIMAL)
		{
			localVertOffset = 0.0f;
		}
	}
	// ----------------------------------------------------------------------
	// Oversized / undersized gunner flags
	// ----------------------------------------------------------------------
	else if (cg.renderingThirdPerson == qtrue &&
		(cg.predictedPlayerState.communicatingflags & (1 << CF_OVERSIZEDGUNNER)))
	{
		localVertOffset = 30.0f;
	}
	else if (cg.renderingThirdPerson == qtrue &&
		(cg.predictedPlayerState.communicatingflags & (1 << CF_UNDERSIZEDGUNNER)))
	{
		localVertOffset = 0.0f;
	}
	// ----------------------------------------------------------------------
	// Saber lock / aiming cinematic camera (also while it blends in or out)
	// ----------------------------------------------------------------------
	else if (CG_CameraBlending())
	{
		localVertOffset = CG_GraspBlendValue(CG_SaberLockBlendValue(CG_AimBlendValue(
			localVertOffset - CG_LongLeapCameraBlend() * LONG_LEAP_CAMERA_DROP, AIM_CAMERA_VERT), SABERLOCK_CAMERA_VERT),
			GRASP_CAMERA_VERT);
		VectorCopy(cameraFocusLoc, cameraIdealTarget);
		cameraIdealTarget[2] += localVertOffset;
		return;
	}

	// ----------------------------------------------------------------------
	// Default vertical offset
	// ----------------------------------------------------------------------
	VectorCopy(cameraFocusLoc, cameraIdealTarget);
	cameraIdealTarget[2] += localVertOffset - CG_LongLeapCameraBlend() * LONG_LEAP_CAMERA_DROP;
}

// (2026-10-13) cg_fighterCamTight: the pilot of a fighter gets a closer chase camera (x this of the vehicle's
// cameraRange) that does not swing out sideways and back when strafing
#define FIGHTER_CAM_TIGHT_RANGE	0.8f
static qboolean CG_FighterCamTight(const centity_t* veh)
{
	return (qboolean)(cg_fighterCamTight.integer
		&& veh && veh->m_pVehicle && veh->m_pVehicle->m_pVehicleInfo
		&& veh->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER
		&& !cg.predictedPlayerState.generic1); //the pilot, not a passenger
}

// (2026-12-14) The vehicle camera, the same in SP (cg_view.cpp). The vehicle's own camera (.veh cameraRange,
// cameraVertOffset, cameraPitchOffset, cameraHorzOffset) stays the base, and on top of it:
//  - cg_vehCamPreset 1: the player's camera preset - its range against the normal one (80 .. 90 = the vehicle's range),
//    its height, pitch and side offset against the normal camera's; 0 = the vehicle's camera alone
//  - cg_vehCamDistance (the "vehcam" command steps it): x the range, 0.5 .. 3
//  - for the pilot (every vehicle with a speed, any controls): the chase camera pulls back and widens its view with speed,
//    more in a boost, with a short kick when the speed jumps (a spring arm), a small shake in a boost and a lean into
//    the vehicle's bank. cg_vehCamFx x all of it (0 = a still camera), cg_vehCamShake, cg_vehCamRoll (part of the bank).
// Per type: x cameraRange further back at top speed, + at boost speed, + kick; then degrees wider the same way.
// Walkers: none (slow, no boost).
static const float vehCamSpeederScales[6] = { 0.12f, 0.25f, 0.20f, 6.0f, 10.0f, 5.0f };
static const float vehCamAnimalScales[6] = { 0.08f, 0.15f, 0.12f, 4.0f, 8.0f, 3.0f };
static const float vehCamFighterScales[6] = { 0.10f, 0.25f, 0.20f, 4.0f, 10.0f, 5.0f };
#define VEH_CAM_SPEED_EASE	0.45f	// s: about how long the camera takes to follow a change of speed
#define VEH_CAM_BOOST_EASE	0.35f	// s: the same for the boost
#define VEH_CAM_ROLL_EASE	0.2f	// s: the same for the lean
static float vehCamSpeed = 0.0f, vehCamSpeedRate = 0.0f; // 0 .. 1: eased part of the top speed, and its rate (1/s)
static float vehCamBoost = 0.0f, vehCamBoostRate = 0.0f; // 0 .. 1: eased part of the way from top to boost speed
static float vehCamRoll = 0.0f, vehCamRollRate = 0.0f; // degrees: the eased lean
static int vehCamTime = 0;

extern qboolean BG_UnrestrainedPitchRoll(const playerState_t* ps, Vehicle_t* p_veh);
extern float BG_VehicleModernTurnRate(const Vehicle_t* p_veh, float speed);

// the vehicle the player rides, if it sets the camera (cameraOverride)
static const centity_t* CG_VehCamRide(void)
{
	const centity_t* veh;

	if (!cg.snap || !cg.predictedPlayerState.m_iVehicleNum)
	{
		return NULL;
	}
	veh = &cg_entities[cg.predictedPlayerState.m_iVehicleNum];
	if (!veh->m_pVehicle || !veh->m_pVehicle->m_pVehicleInfo || !veh->m_pVehicle->m_pVehicleInfo->cameraOverride)
	{
		return NULL;
	}
	return veh;
}

static const float* CG_VehCamScales(const vehicleInfo_t* info)
{
	switch (info->type)
	{
	case VH_SPEEDER:
		return vehCamSpeederScales;
	case VH_ANIMAL:
		return vehCamAnimalScales;
	case VH_FIGHTER:
		return vehCamFighterScales;
	default:
		return NULL;
	}
}

// the speed effects' scales while the player pilots the vehicle, else none
static const float* CG_VehCamPilotScales(void)
{
	const centity_t* veh = CG_VehCamRide();

	if (!veh || cg.predictedPlayerState.generic1) //a passenger
	{
		return NULL;
	}
	return CG_VehCamScales(veh->m_pVehicle->m_pVehicleInfo);
}

// a critically damped spring toward the target (no overshoot of its own); ease = about the time it takes
static float CG_VehCamEase(const float cur, const float target, float* rate, const float ease, const float dt)
{
	const float omega = 2.0f / ease;
	const float x = omega * dt;
	const float e = 1.0f / (1.0f + x + 0.48f * x * x + 0.235f * x * x * x);
	const float change = cur - target;
	const float step = (*rate + omega * change) * dt;
	*rate = (*rate - omega * step) * e;
	return target + (change + step) * e;
}

static void CG_VehCamUpdate(void)
{
	const centity_t* veh;
	float speedFrac = 0.0f, boostFrac = 0.0f, roll = 0.0f;
	const float dt = vehCamTime && cg.time > vehCamTime ? (cg.time - vehCamTime) * 0.001f : 0.0f;

	if (cg.time == vehCamTime)
	{
		return;
	}
	vehCamTime = cg.time;
	veh = CG_VehCamRide();
	if (veh)
	{
		const vehicleInfo_t* info = veh->m_pVehicle->m_pVehicleInfo;
		if (CG_VehCamPilotScales())
		{
			const float speed = cg.predictedVehicleState.speed;
			if (info->speedMax > 0.0f)
			{
				speedFrac = Com_Clamp(0.0f, 1.0f, speed / info->speedMax);
			}
			if (info->turboSpeed > info->speedMax)
			{
				boostFrac = Com_Clamp(0.0f, 1.0f, (speed - info->speedMax) / (info->turboSpeed - info->speedMax));
			}
		}
		// a part of the bank, by its sine: a ship on its side or upside down never turns the picture over
		roll = cg_vehCamRoll.value * RAD2DEG(sinf(DEG2RAD(veh->lerpAngles[ROLL])));
	}
	if (dt > 0.0f && dt < 0.5f)
	{
		vehCamSpeed = CG_VehCamEase(vehCamSpeed, speedFrac, &vehCamSpeedRate, VEH_CAM_SPEED_EASE, dt);
		vehCamBoost = CG_VehCamEase(vehCamBoost, boostFrac, &vehCamBoostRate, VEH_CAM_BOOST_EASE, dt);
		vehCamRoll = CG_VehCamEase(vehCamRoll, roll, &vehCamRollRate, VEH_CAM_ROLL_EASE, dt);
	}
	else
	{
		vehCamSpeed = speedFrac;
		vehCamBoost = boostFrac;
		vehCamRoll = roll;
		vehCamSpeedRate = vehCamBoostRate = vehCamRollRate = 0.0f;
	}
}

// the kick: from the springs' rate, so a jump of speed (a boost) pulls the camera out a little further at first
static float CG_VehCamPunch(void)
{
	return Com_Clamp(-0.5f, 1.0f, (vehCamSpeedRate + vehCamBoostRate) * 0.5f);
}

static float CG_VehCamFxScale(void)
{
	return Com_Clamp(0.0f, 2.0f, cg_vehCamFx.value);
}

// how far the player's preset moves a vehicle's camera: by its range against a normal 80 (x 1 .. 3)
static float CG_VehCamSizeScale(const centity_t* veh)
{
	return Com_Clamp(1.0f, 3.0f, veh->m_pVehicle->m_pVehicleInfo->cameraRange / 80.0f);
}

// x the vehicle's camera range: the player's preset and vehcam distance, the pilot's speed
static float CG_VehCamRangeScale(void)
{
	float scale;
	const float* k;

	CG_VehCamUpdate();
	if (!CG_VehCamRide())
	{
		return 1.0f;
	}
	scale = Com_Clamp(0.5f, 3.0f, cg_vehCamDistance.value);
	if (cg_vehCamPreset.integer)
	{
		// the preset's range against the normal one (80 .. 90 = x 1): Far 200 = x 1.61, Very Far 300 = x 2.06
		const float range = cg_thirdPersonRange.value;
		const float ratio = range > 90.0f ? range / 90.0f : range < 80.0f ? (range > 1.0f ? range / 80.0f : 0.0125f) : 1.0f;
		scale *= Com_Clamp(0.5f, 2.5f, powf(ratio, 0.6f));
	}
	k = CG_VehCamPilotScales();
	if (k)
	{
		scale *= 1.0f + CG_VehCamFxScale() * (k[0] * vehCamSpeed + k[1] * vehCamBoost + k[2] * CG_VehCamPunch());
	}
	return scale;
}

// degrees wider for the pilot's speed
static float CG_VehCamFov(void)
{
	const float* k;

	CG_VehCamUpdate();
	k = CG_VehCamPilotScales();
	if (!k)
	{
		return 0.0f;
	}
	return CG_VehCamFxScale() * (k[3] * vehCamSpeed + k[4] * vehCamBoost + k[5] * CG_VehCamPunch());
}

// the player's preset on the vehicle camera's height, side offset and pitch (cg_vehCamPreset)
static float CG_VehCamVertAdd(void)
{
	const centity_t* veh = CG_VehCamRide();

	if (!veh || !cg_vehCamPreset.integer)
	{
		return 0.0f;
	}
	return Com_Clamp(-80.0f, 80.0f, (cg_thirdPersonVertOffset.value - 16.0f) * CG_VehCamSizeScale(veh));
}

static float CG_VehCamHorzAdd(void)
{
	const centity_t* veh = CG_VehCamRide();

	if (!veh || !cg_vehCamPreset.integer)
	{
		return 0.0f;
	}
	return Com_Clamp(-80.0f, 80.0f, cg_thirdPersonHorzOffset.value * CG_VehCamSizeScale(veh));
}

static float CG_VehCamPitchAdd(void)
{
	if (!CG_VehCamRide() || !cg_vehCamPreset.integer)
	{
		return 0.0f;
	}
	return Com_Clamp(-20.0f, 20.0f, cg_thirdPersonPitchOffset.value);
}

// about -1 .. 1 from three sines (6.8, 11.3, 18 Hz): no beat the eye picks up
static float CG_VehCamWobble(const float t, const float seed)
{
	return 0.5f * sinf(t * 71.0f + seed) + 0.3f * sinf(t * 113.1f + seed * 2.3f) + 0.2f * sinf(t * 42.7f + seed * 0.7f);
}

// the lean into the bank and the boost's shake, on the final view angles (only the picture: the aim does not use them)
static void CG_VehCamTilt(vec3_t angles)
{
	const centity_t* veh;
	const float fx = CG_VehCamFxScale();

	CG_VehCamUpdate();
	veh = CG_VehCamRide();
	if (!veh || fx <= 0.0f)
	{
		return;
	}
	if (!BG_UnrestrainedPitchRoll(&cg.predictedPlayerState, veh->m_pVehicle))
	{
		// (a ship flown with bg_fighterAltControl rolls the view itself)
		angles[ROLL] += fx * vehCamRoll;
	}
	if (CG_VehCamPilotScales())
	{
		const float punch = CG_VehCamPunch();
		const float amp = Com_Clamp(0.0f, 2.0f, cg_vehCamShake.value) * fx
			* (0.25f * vehCamBoost + 0.6f * (punch > 0.0f ? punch : 0.0f)); // degrees
		if (amp > 0.001f)
		{
			const float t = (cg.time % 100000) * 0.001f;
			angles[PITCH] += amp * CG_VehCamWobble(t, 0.0f);
			angles[YAW] += 0.6f * amp * CG_VehCamWobble(t, 1.7f);
			angles[ROLL] += 1.2f * amp * CG_VehCamWobble(t, 3.1f);
		}
	}
}

// (2026-12-14) "vehcam": the vehicle camera's distance (cg_vehCamDistance) - steps normal, far, very far, close; or
// "vehcam <0.5 .. 3>". For a key: bind <key> vehcam
void CG_VehicleCam_f(void)
{
	static const float steps[4] = { 1.0f, 1.35f, 1.75f, 0.8f };
	static const char* names[4] = { "normal", "far", "very far", "close" };
	const char* name = "custom";
	float value;
	int i;

	if (trap->Cmd_Argc() > 1)
	{
		value = Com_Clamp(0.5f, 3.0f, (float)atof(CG_Argv(1)));
	}
	else
	{
		int nearest = 0;
		for (i = 1; i < 4; i++)
		{
			if (fabsf(steps[i] - cg_vehCamDistance.value) < fabsf(steps[nearest] - cg_vehCamDistance.value))
			{
				nearest = i;
			}
		}
		value = steps[(nearest + 1) % 4];
	}
	for (i = 0; i < 4; i++)
	{
		if (fabsf(steps[i] - value) < 0.001f)
		{
			name = names[i];
		}
	}
	trap->Cvar_Set("cg_vehCamDistance", va("%.2f", value));
	trap->Cvar_Update(&cg_vehCamDistance); // (a second "vehcam" in the same frame steps on from here)
	Com_Printf("Vehicle camera: %s (x%.2f)\n", name, value);
	CG_CenterPrint(va("Vehicle camera: %s", name), SCREEN_HEIGHT * 0.30, BIGCHAR_WIDTH);
}

// MP slow-motion camera event state.
static struct
{
	qboolean active;
	int kind;
	int focus;
	int enemy;
	int start;
	int length;
	int flags;
	float effectTime;
} cg_matrixEffect;

typedef struct
{
	qboolean ang, pof, rng;
	float angle, pitch, range;
} cgMatrixCam_t;

void CG_MatrixEffectEvent(const entityState_t* es)
{
	if (es->time2 <= 0)
	{
		cg_matrixEffect.active = qfalse;
		return;
	}
	cg_matrixEffect.active = qtrue;
	cg_matrixEffect.kind = es->generic1;
	cg_matrixEffect.focus = es->otherEntityNum;
	cg_matrixEffect.enemy = es->otherentityNum2;
	cg_matrixEffect.start = es->time;
	cg_matrixEffect.length = es->time2;
	cg_matrixEffect.flags = (int)es->angles2[2];
	cg_matrixEffect.effectTime = es->angles2[1] > 0.0f ? es->angles2[1] : 1000.0f;
}

static qboolean CG_MatrixCamera(cgMatrixCam_t* cam)
{
	memset(cam, 0, sizeof * cam);
	if (!cg_matrixEffect.active)
	{
		return qfalse;
	}
	const float total = (float)(cg.time - cg_matrixEffect.start);
	if (total > cg_matrixEffect.length || cg.intermissionStarted || total < 0.0f)
	{
		cg_matrixEffect.active = qfalse;
		return qfalse;
	}
	const float effect_time = cg_matrixEffect.effectTime;
	const int flags = cg_matrixEffect.flags;
	const float elapsed = flags & MEF_MULTI_SPIN ? fmodf(total, effect_time) : total;

	if (flags & MEF_LOOK_AT_ENEMY && cg_matrixEffect.enemy >= 0 && cg_matrixEffect.enemy < ENTITYNUM_WORLD
		&& cg_matrixEffect.focus >= 0 && cg_matrixEffect.focus < ENTITYNUM_WORLD)
	{
		vec3_t to_enemy, to_enemy_angles;
		const float half = effect_time / 2.0f;
		float x = 1.0f;
		VectorSubtract(cg_entities[cg_matrixEffect.focus].lerpOrigin, cg_entities[cg_matrixEffect.enemy].lerpOrigin, to_enemy);
		vectoangles(to_enemy, to_enemy_angles);
		cam->ang = qtrue;
		cam->angle = AngleNormalize180(to_enemy_angles[YAW] - cg_entities[cg_matrixEffect.focus].lerpAngles[YAW] + 145.0f);
		if (elapsed > half)
		{
			x -= (elapsed - half) / half;
		}
		cam->angle *= x;
	}
	if (cg_matrixEffect.kind != MATRIX_KIND_MATRIX)
	{
		return qtrue;
	}
	if (!(flags & MEF_NO_SPIN))
	{
		cam->ang = qtrue;
		cam->angle = 360.0f * elapsed / effect_time;
		if (flags & MEF_REVERSE_SPIN)
		{
			cam->angle *= -1.0f;
		}
	}
	if (!(flags & MEF_NO_VERTBOB))
	{
		cam->pof = qtrue;
		cam->pitch = cg_thirdPersonPitchOffset.value;
		if (elapsed < effect_time * 0.33f)
		{
			cam->pitch -= 30.0f * elapsed / (effect_time * 0.33f);
		}
		else if (elapsed > effect_time * 0.66f)
		{
			cam->pitch -= 30.0f * (effect_time - elapsed) / (effect_time * 0.33f);
		}
		else
		{
			cam->pitch -= 30.0f;
		}
	}
	if (!(flags & MEF_NO_RANGEVAR))
	{
		cam->rng = qtrue;
		cam->range = cg_thirdPersonRange.value;
		if (elapsed < effect_time * 0.33f)
		{
			cam->range += 80.0f * elapsed / (effect_time * 0.33f);
		}
		else if (elapsed > effect_time * 0.66f)
		{
			cam->range += 80.0f * (effect_time - elapsed) / (effect_time * 0.33f);
		}
		else
		{
			cam->range += 80.0f;
		}
	}
	return qtrue;
}

/*
===============
CG_CalcTargetThirdPersonViewLocation

===============
*/
static void CG_CalcIdealThirdPersonViewLocation(void)
{
	float thirdPersonRange = cg_thirdPersonRange.value;

	if (cg.snap && cg.snap->ps.m_iVehicleNum)
	{
		const centity_t* veh = &cg_entities[cg.snap->ps.m_iVehicleNum];
		if (veh->m_pVehicle &&
			veh->m_pVehicle->m_pVehicleInfo->cameraOverride)
		{
			//override the range with what the vehicle wants it to be
			thirdPersonRange = veh->m_pVehicle->m_pVehicleInfo->cameraRange;
			if (CG_FighterCamTight(veh))
			{
				//(2026-10-13) closer, and steady when strafing
				thirdPersonRange *= FIGHTER_CAM_TIGHT_RANGE;
			}
			else if (veh->playerState->hackingTime)
			{
				thirdPersonRange += fabs((float)veh->playerState->hackingTime / MAX_STRAFE_TIME) * 100.0f;
			}
		}
	}

	if (cg.snap
		&& cg.snap->ps.eFlags2 & EF2_HELD_BY_MONSTER
		&& cg.snap->ps.hasLookTarget
		&& cg_entities[cg.snap->ps.lookTarget].currentState.NPC_class == CLASS_RANCOR)
		//only possibility for now, may add Wampa and sand creature later
	{
		//stay back
		thirdPersonRange = 120.0f;
	}
	else if (CG_HeldBySandCreature())
	{
		// as SP: the camera stands in front of the creature, measured from the creature itself
		VectorMA(CG_HeldBySandCreature()->lerpOrigin, -180.0f, camerafwd, cameraIdealLoc);
		return;
	}
	else if (CG_HeldByWampa())
	{
		const float scale = CG_HeldByWampa()->modelScale[0] > 0.0f ? CG_HeldByWampa()->modelScale[0] : 1.0f;
		VectorMA(cameraIdealTarget, -120.0f * scale, camerafwd, cameraIdealLoc);
		return;
	}

	// force long leap: further back, so the whole (flying) body is seen
	thirdPersonRange += CG_LongLeapCameraBlend() * LONG_LEAP_CAMERA_RANGE;

	if (CG_CameraBlending())
	{
		thirdPersonRange = CG_GraspBlendValue(CG_SaberLockBlendValue(CG_AimBlendValue(thirdPersonRange, AIM_CAMERA_RANGE),
			SABERLOCK_CAMERA_RANGE), GRASP_CAMERA_RANGE);
	}

	//(2026-12-14) x the player's preset and vehcam distance, the pilot's chase camera pulls back with speed
	thirdPersonRange *= CG_VehCamRangeScale();
	{
		cgMatrixCam_t matrix_cam;
		if (CG_MatrixCamera(&matrix_cam) && matrix_cam.rng)
		{
			thirdPersonRange = matrix_cam.range;
		}
	}
	VectorMA(cameraIdealTarget, -thirdPersonRange, camerafwd, cameraIdealLoc);
}

static void CG_ResetThirdPersonViewDamp(void)
{
	trace_t trace = { 0 };

	// Cap the pitch within reasonable limits
	if (cameraFocusAngles[PITCH] > 89.0)
	{
		cameraFocusAngles[PITCH] = 89.0;
	}
	else if (cameraFocusAngles[PITCH] < -89.0)
	{
		cameraFocusAngles[PITCH] = -89.0;
	}

	AngleVectors(cameraFocusAngles, camerafwd, NULL, cameraup);

	// Set the cameraIdealTarget
	CG_CalcIdealThirdPersonViewTarget();

	// Set the cameraIdealLoc
	CG_CalcIdealThirdPersonViewLocation();

	// Now, we just set everything to the new positions.
	VectorCopy(cameraIdealLoc, cameraCurLoc);
	VectorCopy(cameraIdealTarget, cameraCurTarget);

	// First thing we do is trace from the first person viewpoint out to the new target location.
	CG_Trace(&trace, cameraFocusLoc, cameramins, cameramaxs, cameraCurTarget, cg.snap->ps.clientNum, MASK_CAMERACLIP);
	if (trace.fraction <= 1.0)
	{
		VectorCopy(trace.endpos, cameraCurTarget);
	}

	// Now we trace from the new target location to the new view location, to make sure there is nothing in the way.
	CG_Trace(&trace, cameraCurTarget, cameramins, cameramaxs, cameraCurLoc, cg.snap->ps.clientNum, MASK_CAMERACLIP);
	if (trace.fraction <= 1.0)
	{
		VectorCopy(trace.endpos, cameraCurLoc);
	}

	cameraLastFrame = cg.time;
	cameraLastYaw = cameraFocusAngles[YAW];
	cameraStiffFactor = 0.0f;
}

// This is called every frame.
static void CG_UpdateThirdPersonTargetDamp(void)
{
	trace_t trace = { 0 };

	// Set the cameraIdealTarget
	// Automatically get the ideal target, to avoid jittering.
	CG_CalcIdealThirdPersonViewTarget();

	if (cg.predictedVehicleState.hyperSpaceTime
		&& cg.time - cg.predictedVehicleState.hyperSpaceTime < HYPERSPACE_TIME)
	{
		//hyperspacing, no damp
		VectorCopy(cameraIdealTarget, cameraCurTarget);
	}
	else if (cg_thirdPersonTargetDamp.value >= 1.0 || cg.thisFrameTeleport || cg.predictedPlayerState.m_iVehicleNum
		|| CG_CameraBlending())
	{
		// No damping.
		VectorCopy(cameraIdealTarget, cameraCurTarget);
	}
	else if (cg_thirdPersonTargetDamp.value >= 0.0)
	{
		float ratio = 0.0f;
		vec3_t targetdiff = { 0 };
		// Calculate the difference from the current position to the new one.
		VectorSubtract(cameraIdealTarget, cameraCurTarget, targetdiff);

		// Now we calculate how much of the difference we cover in the time allotted.
		// The equation is (Damp)^(time)
		const float dampfactor = 1.0 - cg_thirdPersonTargetDamp.value;
		// We must exponent the amount LEFT rather than the amount bled off

		const float dtime = (float)(cg.time - cameraLastFrame) * (1.0 / (float)CAMERA_DAMP_INTERVAL);
		// Our dampfactor is geared towards a time interval equal to "1".

		// Note that since there are a finite number of "practical" delta millisecond values possible,
		// the ratio should be initialized into a chart ultimately.
		if (cg_smoothCamera.integer)
			ratio = powf(dampfactor, dtime);
		else
			ratio = Q_powf(dampfactor, dtime);

		// This value is how much distance is "left" from the ideal.
		VectorMA(cameraIdealTarget, -ratio, targetdiff, cameraCurTarget);
		/////////////////////////////////////////////////////////////////////////////////////////////////////////
	}

	// Now we trace to see if the new location is cool or not.

	// First thing we do is trace from the first person viewpoint out to the new target location.
	VectorClear(cameraTargetClip);
	// (held by a sand creature, as SP: from the creature's place - its victim may be under the ground, in solid)
	CG_Trace(&trace, CG_HeldBySandCreature() ? CG_HeldBySandCreature()->lerpOrigin : cameraFocusLoc, cameramins,
		cameramaxs, cameraCurTarget, cg.snap->ps.clientNum, MASK_CAMERACLIP);
	if (trace.fraction < 1.0)
	{
		VectorSubtract(trace.endpos, cameraCurTarget, cameraTargetClip);
		VectorCopy(trace.endpos, cameraCurTarget);
	}

	// Note that previously there was an upper limit to the number of physics traces that are done through the world
	// for the sake of camera collision, since it wasn't calced per frame.  Now it is calculated every frame.
	// This has the benefit that the camera is a lot smoother now (before it lerped between tested points),
	// however two full volume traces each frame is a bit scary to think about.
}

// This can be called every interval, at the user's discretion.
extern void CG_CalcEntityLerpPositions(centity_t* cent); //cg_ents.c
static void CG_UpdateThirdPersonCameraDamp(void)
{
	trace_t trace = { 0 };
	float thirdPersonCameraDamp = cg_thirdPersonCameraDamp.value;

	// Set the cameraIdealLoc
	CG_CalcIdealThirdPersonViewLocation();
	// kjk Q-0016: back off from the aim point as it is (under a low ceiling), not from where it would be
	// with nothing in the way, so the camera stays behind the player instead of being pulled into the back.
	VectorAdd(cameraIdealLoc, cameraTargetClip, cameraIdealLoc);

	// First thing we do is calculate the appropriate damping factor for the camera.
	float dampfactor = 0.0;
	if (cg.predictedVehicleState.hyperSpaceTime
		&& cg.time - cg.predictedVehicleState.hyperSpaceTime < HYPERSPACE_TIME)
	{
		//hyperspacing - don't damp camera
		dampfactor = 1.0f;
	}
	else if (CG_CameraBlending())
	{
		//saber lock / aiming camera: the blend eases it
		dampfactor = 1.0f;
	}
	else if (cg_thirdPersonCameraDamp.value != 0.0)
	{
		float dFactor = 0.0f;

		if (!cg.predictedPlayerState.m_iVehicleNum)
		{
			dFactor = cg_thirdPersonCameraDamp.value;
		}
		else
		{
			dFactor = 1.0f;
		}

		// Note that the camera pitch has already been capped off to 89.
		float pitch = Q_fabs(cameraFocusAngles[PITCH]);

		// The higher the pitch, the larger the factor, so as you look up, it damps a lot less.
		pitch /= 115.0;
		dampfactor = (1.0 - dFactor) * (pitch * pitch);

		dampfactor += dFactor;

		// Now we also multiply in the stiff factor, so that faster yaw changes are stiffer.
		if (cameraStiffFactor > 0.0f)
		{
			// The cameraStiffFactor is how much of the remaining damp below 1 should be shaved off, i.e. approach 1 as stiffening increases.
			dampfactor += (1.0 - dampfactor) * cameraStiffFactor;
		}
	}

	if (cg.renderingThirdPerson && cg.predictedPlayerState.communicatingflags & (1 << CF_OVERSIZEDGUNNER))
	{
		thirdPersonCameraDamp = 1;
	}

	if (cg.renderingThirdPerson && cg.predictedPlayerState.communicatingflags & (1 << CF_UNDERSIZEDGUNNER))
	{
		thirdPersonCameraDamp = 1;
	}

	if (cg.renderingThirdPerson && cg.predictedPlayerState.communicatingflags & (1 << CF_UNDERSIZEDJEDI))
	{
		thirdPersonCameraDamp = 1;
	}

	if (dampfactor >= 1.0 || cg.thisFrameTeleport)
	{
		// No damping.
		VectorCopy(cameraIdealLoc, cameraCurLoc);
	}
	else if (dampfactor >= 0.0)
	{
		float ratio = 0.0f;
		vec3_t locdiff = { 0 };
		// Calculate the difference from the current position to the new one.
		VectorSubtract(cameraIdealLoc, cameraCurLoc, locdiff);

		// Now we calculate how much of the difference we cover in the time allotted.
		// The equation is (Damp)^(time)
		dampfactor = 1.0 - dampfactor; // We must exponent the amount LEFT rather than the amount bled off

		const float dtime = (float)(cg.time - cameraLastFrame) * (1.0 / (float)CAMERA_DAMP_INTERVAL);
		// Our dampfactor is geared towards a time interval equal to "1".

		// Note that since there are a finite number of "practical" delta millisecond values possible,
		// the ratio should be initialized into a chart ultimately.
		if (cg_smoothCamera.integer)
			ratio = powf(dampfactor, dtime);
		else
			ratio = Q_powf(dampfactor, dtime);

		// This value is how much distance is "left" from the ideal.
		VectorMA(cameraIdealLoc, -ratio, locdiff, cameraCurLoc);
		/////////////////////////////////////////////////////////////////////////////////////////////////////////
	}

	// Now we trace from the new target location to the new view location, to make sure there is nothing in the way.
	// (held by a sand creature, as SP: from the creature's place)
	CG_Trace(&trace, CG_HeldBySandCreature() ? CG_HeldBySandCreature()->lerpOrigin : cameraCurTarget, cameramins,
		cameramaxs, cameraCurLoc, cg.snap->ps.clientNum, MASK_CAMERACLIP);

	if (trace.fraction < 1.0)
	{
		if (trace.entityNum < ENTITYNUM_WORLD &&
			cg_entities[trace.entityNum].currentState.solid == SOLID_BMODEL &&
			cg_entities[trace.entityNum].currentState.eType == ET_MOVER)
		{
			//get a different position for movers -rww
			centity_t* mover = &cg_entities[trace.entityNum];

			//this is absolutely hackiful, since we calc view values before we add packet ents and lerp,
			//if we hit a mover we want to update its lerp pos and force it when we do the trace against
			//it.
			if (mover->currentState.pos.trType != TR_STATIONARY &&
				mover->currentState.pos.trType != TR_LINEAR)
			{
				const int curTr = mover->currentState.pos.trType;
				vec3_t curTrB = { 0 };

				VectorCopy(mover->currentState.pos.trBase, curTrB);

				//calc lerporigin for this client frame
				CG_CalcEntityLerpPositions(mover);

				//force the calc'd lerp to be the base and say we are stationary so we don't try to extrapolate
				//out further.
				mover->currentState.pos.trType = TR_STATIONARY;
				VectorCopy(mover->lerpOrigin, mover->currentState.pos.trBase);

				//retrace
				CG_Trace(&trace, cameraCurTarget, cameramins, cameramaxs, cameraCurLoc, cg.snap->ps.clientNum,
					MASK_CAMERACLIP);

				//copy old data back in
				mover->currentState.pos.trType = (trType_t)curTr;
				VectorCopy(curTrB, mover->currentState.pos.trBase);
			}
			if (trace.fraction < 1.0f)
			{
				//still hit it, so take the proper trace endpos and use that.
				VectorCopy(trace.endpos, cameraCurLoc);
			}
		}
		else
		{
			VectorCopy(trace.endpos, cameraCurLoc);
		}
	}

	// Note that previously there was an upper limit to the number of physics traces that are done through the world
	// for the sake of camera collision, since it wasn't calced per frame.  Now it is calculated every frame.
	// This has the benefit that the camera is a lot smoother now (before it lerped between tested points),
	// however two full volume traces each frame is a bit scary to think about.
}

/*
===============`
CG_OffsetThirdPersonView

===============
*/
extern qboolean BG_UnrestrainedPitchRoll(const playerState_t* ps, Vehicle_t* p_veh);

static void CG_OffsetThirdPersonView(void)
{
	vec3_t diff = { 0 };

	float thirdPersonHorzOffset = cg_thirdPersonHorzOffset.value;
	float thirdPersonAlpha = cg_thirdPersonAlpha.value;
	float thirdPersonAngle = cg_thirdPersonAngle.value;
	float thirdPersonPitchOffset = cg_thirdPersonPitchOffset.value;
	float thirdPersonCameraDamp = cg_thirdPersonCameraDamp.value;
	float thirdPersonVertOffset = cg_thirdPersonVertOffset.value;
	float thirdPersonTargetDamp = cg_thirdPersonTargetDamp.value;
	float thirdPersonRange = cg_thirdPersonRange.value;

	if (cg.snap && cg.snap->ps.m_iVehicleNum)
	{
		const centity_t* veh = &cg_entities[cg.snap->ps.m_iVehicleNum];
		if (veh->m_pVehicle &&
			veh->m_pVehicle->m_pVehicleInfo->cameraOverride)
		{
			//override the range with what the vehicle wants it to be
			thirdPersonHorzOffset = veh->m_pVehicle->m_pVehicleInfo->cameraHorzOffset + CG_VehCamHorzAdd(); // (2026-12-14) + preset
			if (veh->playerState->hackingTime && !CG_FighterCamTight(veh)) // (2026-10-13) tight: no sideways swing
			{
				thirdPersonHorzOffset += (float)veh->playerState->hackingTime / MAX_STRAFE_TIME * -80.0f;
			}
		}
	}

	cameraStiffFactor = 0.0;

	// Set camera viewing direction.
	VectorCopy(cg.refdef.viewangles, cameraFocusAngles);

	// if dead, look at killer
	if (cg.snap
		&& cg.snap->ps.eFlags2 & EF2_HELD_BY_MONSTER
		&& cg.snap->ps.hasLookTarget
		&& cg_entities[cg.snap->ps.lookTarget].currentState.NPC_class == CLASS_RANCOR)
		//only possibility for now, may add Wampa and sand creature later
	{
		//being held
		const centity_t* monster = &cg_entities[cg.snap->ps.lookTarget];
		VectorSet(cameraFocusAngles, 0, AngleNormalize180(monster->lerpAngles[YAW] + 180), 0);
		//make the look angle the vector from his mouth to me
	}
	else if (CG_HeldBySandCreature())
	{
		// as SP: level, from in front of the creature
		VectorSet(cameraFocusAngles, 0, AngleNormalize180(CG_HeldBySandCreature()->lerpAngles[YAW] + 180), 0);
	}
	else if (cg.predictedPlayerState.stats[STAT_HEALTH] <= 0)
	{
		cgMatrixCam_t matrix_cam;
		cameraFocusAngles[YAW] = cg.snap->ps.stats[STAT_DEAD_YAW];
		if (CG_MatrixCamera(&matrix_cam))
		{
			cameraFocusAngles[YAW] += matrix_cam.ang ? matrix_cam.angle : cg_thirdPersonAngle.value;
		}
	}
	// Saber lock / aiming cinematic camera (also while it blends in or out)
	else if (CG_CameraBlending())
	{
		thirdPersonAngle = CG_GraspBlendValue(CG_SaberLockBlendValue(CG_AimBlendValue(thirdPersonAngle, AIM_CAMERA_ANGLE),
			SABERLOCK_CAMERA_ANGLE), GRASP_CAMERA_ANGLE);
		thirdPersonPitchOffset = CG_GraspBlendValue(CG_SaberLockBlendValue(CG_AimBlendValue(thirdPersonPitchOffset,
			AIM_CAMERA_PITCH), SABERLOCK_CAMERA_PITCH), GRASP_CAMERA_PITCH);

		cameraFocusAngles[YAW] += thirdPersonAngle;
		cameraFocusAngles[PITCH] += thirdPersonPitchOffset;
	}
	else
	{
		// Add in the third Person Angle.
		cgMatrixCam_t matrix_cam;
		CG_MatrixCamera(&matrix_cam);
		cameraFocusAngles[YAW] += matrix_cam.ang ? matrix_cam.angle : cg_thirdPersonAngle.value;
		CG_MeditateCameraOrbit(&cameraFocusAngles[YAW], &cameraFocusAngles[PITCH]);
		{
			float pitchOffset = matrix_cam.pof ? matrix_cam.pitch : cg_thirdPersonPitchOffset.value;
			if (cg.snap && cg.snap->ps.m_iVehicleNum)
			{
				const centity_t* veh = &cg_entities[cg.snap->ps.m_iVehicleNum];
				if (veh->m_pVehicle &&
					veh->m_pVehicle->m_pVehicleInfo->cameraOverride)
				{
					//override the range with what the vehicle wants it to be
					if (veh->m_pVehicle->m_pVehicleInfo->cameraPitchDependantVertOffset)
					{
						if (cg.snap->ps.viewangles[PITCH] > 0)
						{
							pitchOffset = cg.predictedPlayerState.viewangles[PITCH] * -0.75;
						}
						else if (cg.snap->ps.viewangles[PITCH] < 0)
						{
							pitchOffset = cg.predictedPlayerState.viewangles[PITCH] * -0.75;
						}
						else
						{
							pitchOffset = 0;
						}
					}
					else
					{
						pitchOffset = veh->m_pVehicle->m_pVehicleInfo->cameraPitchOffset + CG_VehCamPitchAdd(); // (2026-12-14) + preset
					}
				}
			}
			cameraFocusAngles[PITCH] += pitchOffset;
		}
	}

	// The next thing to do is to see if we need to calculate a new camera target location.

	// If we went back in time for some reason, or if we just started, reset the sample.
	if (cameraLastFrame == 0 || cameraLastFrame > cg.time)
	{
		CG_ResetThirdPersonViewDamp();
	}
	else
	{
		// Cap the pitch within reasonable limits
		if (cg.predictedPlayerState.m_iVehicleNum //in a vehicle
			&& BG_UnrestrainedPitchRoll(&cg.predictedPlayerState,
				cg_entities[cg.predictedPlayerState.m_iVehicleNum].m_pVehicle))
			//can roll/pitch without restriction
		{
			//no clamp on pitch
			//FIXME: when pitch >= 90 or <= -90, camera rotates oddly... need to CrossProduct not just vectoangles
		}
		else
		{
			if (cameraFocusAngles[PITCH] > 80.0)
			{
				cameraFocusAngles[PITCH] = 80.0;
			}
			else if (cameraFocusAngles[PITCH] < -80.0)
			{
				cameraFocusAngles[PITCH] = -80.0;
			}
		}

		AngleVectors(cameraFocusAngles, camerafwd, NULL, cameraup);

		float deltayaw = fabs(cameraFocusAngles[YAW] - cameraLastYaw);
		if (deltayaw > 180.0f)
		{
			// Normalize this angle so that it is between 0 and 180.
			deltayaw = fabs(deltayaw - 360.0f);
		}
		cameraStiffFactor = deltayaw / (float)(cg.time - cameraLastFrame);
		if (cameraStiffFactor < 1.0)
		{
			cameraStiffFactor = 0.0;
		}
		else if (cameraStiffFactor > 2.5)
		{
			cameraStiffFactor = 0.75;
		}
		else
		{
			// 1 to 2 scales from 0.0 to 0.5
			cameraStiffFactor = (cameraStiffFactor - 1.0f) * 0.5f;
		}
		cameraLastYaw = cameraFocusAngles[YAW];

		// Move the target to the new location.
		CG_UpdateThirdPersonTargetDamp();
		CG_UpdateThirdPersonCameraDamp();
	}

	// Now interestingly, the Quake method is to calculate a target focus point above the player, and point the camera at it.
	// We won't do that for now.

	// We must now take the angle taken from the camera target and location.
	VectorSubtract(cameraCurTarget, cameraCurLoc, diff);
	{
		const float dist = VectorNormalize(diff);
		//under normal circumstances, should never be 0.00000 and so on.
		if (!dist || (diff[0] == 0 || diff[1] == 0))
		{
			//must be hitting something, need some value to calc angles, so use cam forward
			VectorCopy(camerafwd, diff);
		}
	}
	vectoangles(diff, cg.refdef.viewangles);

	// Temp: just move the camera to the side a bit

	if (CG_CameraBlending())
	{
		//saber lock / aiming camera (first, so the shoulder shift works for every model: the oversized / undersized
		//gunner and undersized Jedi branches that came before it only applied cg_thirdPersonHorzOffset, as below)
		//the aiming camera's side offset from cg_aimCamHorzOffset, not the preset's cg_thirdPersonHorzOffset: the same on every
		//camera preset (DH 2026-11-04)
		thirdPersonHorzOffset = CG_GraspBlendValue(CG_SaberLockBlendValue(CG_AimBlendValue(thirdPersonHorzOffset,
			CG_AimShoulderOffset(cg_aimCamHorzOffset.value)), SABERLOCK_CAMERA_HORZ), GRASP_CAMERA_HORZ);
		AnglesToAxis(cg.refdef.viewangles, cg.refdef.viewaxis);
		{
			// the side shift came after the wall traces: trace it too, so the camera stops at a wall instead of in it
			vec3_t shifted = { 0 };
			trace_t trace = { 0 };
			VectorMA(cameraCurLoc, thirdPersonHorzOffset, cg.refdef.viewaxis[1], shifted);
			CG_Trace(&trace, cameraCurLoc, cameramins, cameramaxs, shifted, cg.predictedPlayerState.clientNum, MASK_CAMERACLIP);
			VectorCopy(trace.fraction < 1.0f ? trace.endpos : shifted, cameraCurLoc);
		}
	}
	else if (thirdPersonHorzOffset != 0.0f)
	{
		AnglesToAxis(cg.refdef.viewangles, cg.refdef.viewaxis);
		VectorMA(cameraCurLoc, thirdPersonHorzOffset, cg.refdef.viewaxis[1], cameraCurLoc);
	}

	// ...and of course we should copy the new view location to the proper spot too.
	VectorCopy(cameraCurLoc, cg.refdef.vieworg);

	cameraLastFrame = cg.time;
}

void CG_GetVehicleCamPos(vec3_t camPos)
{
	VectorCopy(cg.refdef.vieworg, camPos);
}

/*
===============
CG_OffsetFirstPersonView

===============
*/
static void CG_OffsetFirstPersonView(void)
{
	float bob = 0.0f;
	float delta = 0.0f;
	float speed = 0.0f;
	float f = 0.0f;
	vec3_t predictedVelocity = { 0 };
	int timeDelta = 0;

	if (cg.snap->ps.pm_type == PM_INTERMISSION)
	{
		return;
	}

	float* origin = cg.refdef.vieworg;
	float* angles = cg.refdef.viewangles;

	// if dead, fix the angle and don't add any kick
	if (cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		angles[ROLL] = 40;
		angles[PITCH] = -15;
		angles[YAW] = cg.snap->ps.stats[STAT_DEAD_YAW];
		origin[2] += cg.predictedPlayerState.viewheight;
		return;
	}

	// add angles based on weapon kick
	int kickTime = cg.time - cg.kick_time;
	if (kickTime < 800)
	{
		//kicks are always 1 second long.  Deal with it.
		float kickPerc = 0.0f;
		if (kickTime <= 200)
		{
			//winding up
			kickPerc = kickTime / 200.0f;
		}
		else
		{
			//returning to normal
			kickTime = 800 - kickTime;
			kickPerc = kickTime / 600.0f;
		}
		VectorMA(angles, kickPerc, cg.kick_angles, angles);
	}
	// add angles based on damage kick
	if (cg.damageTime)
	{
		float ratio = cg.time - cg.damageTime;
		if (ratio < DAMAGE_DEFLECT_TIME)
		{
			ratio /= DAMAGE_DEFLECT_TIME;
			angles[PITCH] += ratio * cg.v_dmg_pitch;
			angles[ROLL] += ratio * cg.v_dmg_roll;
		}
		else
		{
			ratio = 1.0 - (ratio - DAMAGE_DEFLECT_TIME) / DAMAGE_RETURN_TIME;
			if (ratio > 0)
			{
				angles[PITCH] += ratio * cg.v_dmg_pitch;
				angles[ROLL] += ratio * cg.v_dmg_roll;
			}
		}
	}

	// add pitch based on fall kick
#if 0
	ratio = (cg.time - cg.landTime) / FALL_TIME;
	if (ratio < 0)
		ratio = 0;
	angles[PITCH] += ratio * cg.fall_value;
#endif

	// add angles based on velocity
	VectorCopy(cg.predictedPlayerState.velocity, predictedVelocity);

	delta = DotProduct(predictedVelocity, cg.refdef.viewaxis[0]);
	angles[PITCH] += delta * cg_runPitch.value;

	delta = DotProduct(predictedVelocity, cg.refdef.viewaxis[1]);
	angles[ROLL] -= delta * cg_runRoll.value;

	// add angles based on bob

	// make sure the bob is visible even at low speeds
	speed = cg.xyspeed > 200 ? cg.xyspeed : 200;

	delta = cg.bobfracsin * cg_bobPitch.value * speed;

	if (cg.predictedPlayerState.pm_flags & PMF_DUCKED && cg.predictedPlayerState.groundEntityNum != ENTITYNUM_NONE)
	{
		delta *= 3; // crouching
		angles[PITCH] += delta;
		delta = cg.bobfracsin * cg_bobRoll.value * speed;
	}

	if (cg.predictedPlayerState.pm_flags & PMF_DUCKED && cg.predictedPlayerState.groundEntityNum != ENTITYNUM_NONE)
	{
		delta *= 3; // crouching accentuates roll
	}

	if (cg.bobcycle & 1)
		delta = -delta;
	angles[ROLL] += delta;

	//===================================

	// add view height
	origin[2] += cg.predictedPlayerState.viewheight;

	// smooth out duck height changes
	timeDelta = cg.time - cg.duckTime;
	if (timeDelta < DUCK_TIME)
	{
		cg.refdef.vieworg[2] -= cg.duckChange
			* (DUCK_TIME - timeDelta) / DUCK_TIME;
	}

	// add bob height
	bob = cg.bobfracsin * cg.xyspeed * cg_bobUp.value;
	if (bob > 6)
	{
		bob = 6;
	}

	origin[2] += bob;

	// add fall height
	delta = cg.time - cg.landTime;
	if (delta < LAND_DEFLECT_TIME)
	{
		f = delta / LAND_DEFLECT_TIME;
		cg.refdef.vieworg[2] += cg.landChange * f;
	}
	else if (delta < LAND_DEFLECT_TIME + LAND_RETURN_TIME)
	{
		delta -= LAND_DEFLECT_TIME;
		f = 1.0 - delta / LAND_RETURN_TIME;
		cg.refdef.vieworg[2] += cg.landChange * f;
	}

	// add step offset
	CG_StepOffset();

	// add kick offset

	VectorAdd(origin, cg.kick_origin, origin);

	// pivot the eye based on a neck length
#if 0
	{
#define	NECK_LENGTH		8
		vec3_t			forward, up;

		cg.refdef.vieworg[2] -= NECK_LENGTH;
		AngleVectors(cg.refdef.viewangles, forward, NULL, up);
		VectorMA(cg.refdef.vieworg, 3, forward, cg.refdef.vieworg);
		VectorMA(cg.refdef.vieworg, NECK_LENGTH, up, cg.refdef.vieworg);
	}
#endif
}

static void CG_OffsetFighterView(void)
{
	vec3_t vehFwd = { 0 }, vehRight = { 0 }, vehUp = { 0 }, backDir = { 0 };
	vec3_t camOrg = { 0 }, camBackOrg = { 0 };
	float horzOffset = cg_thirdPersonHorzOffset.value;
	float vertOffset = cg_thirdPersonVertOffset.value;
	float pitchOffset = cg_thirdPersonPitchOffset.value;
	const float yawOffset = cg_thirdPersonAngle.value;
	float range = cg_thirdPersonRange.value;
	trace_t trace = { 0 };
	const centity_t* veh = &cg_entities[cg.predictedPlayerState.m_iVehicleNum];

	AngleVectors(cg.refdef.viewangles, vehFwd, vehRight, vehUp);

	if (veh->m_pVehicle &&
		veh->m_pVehicle->m_pVehicleInfo->cameraOverride)
	{
		//override the horizontal offset with what the vehicle wants it to be
		horzOffset = veh->m_pVehicle->m_pVehicleInfo->cameraHorzOffset;
		vertOffset = veh->m_pVehicle->m_pVehicleInfo->cameraVertOffset;
		//NOTE: no yaw offset?
		pitchOffset = veh->m_pVehicle->m_pVehicleInfo->cameraPitchOffset;
		range = veh->m_pVehicle->m_pVehicleInfo->cameraRange;
		if (CG_FighterCamTight(veh))
		{
			//(2026-10-13) closer, and steady when strafing
			range *= FIGHTER_CAM_TIGHT_RANGE;
		}
		else if (veh->playerState->hackingTime)
		{
			horzOffset += (float)veh->playerState->hackingTime / MAX_STRAFE_TIME * -80.0f;
			range += fabs((float)veh->playerState->hackingTime / MAX_STRAFE_TIME) * 100.0f;
		}
		//(2026-12-14) the player's preset and vehcam distance, the pilot's speed (as the chase camera)
		range *= CG_VehCamRangeScale();
		horzOffset += CG_VehCamHorzAdd();
		vertOffset += CG_VehCamVertAdd();
		pitchOffset += CG_VehCamPitchAdd();
	}

	//Set camera viewing position
	VectorMA(cg.refdef.vieworg, horzOffset, vehRight, camOrg);
	VectorMA(camOrg, vertOffset, vehUp, camOrg);

	//trace to that pos
	CG_Trace(&trace, cg.refdef.vieworg, cameramins, cameramaxs, camOrg, cg.snap->ps.clientNum, MASK_CAMERACLIP);
	if (trace.fraction < 1.0)
	{
		VectorCopy(trace.endpos, camOrg);
	}

	// Set camera viewing direction.
	cg.refdef.viewangles[YAW] += yawOffset;
	cg.refdef.viewangles[PITCH] += pitchOffset;

	//Now bring the cam back from that pos and angles at range
	AngleVectors(cg.refdef.viewangles, backDir, NULL, NULL);
	VectorScale(backDir, -1, backDir);

	VectorMA(camOrg, range, backDir, camBackOrg);

	//trace to that pos
	CG_Trace(&trace, camOrg, cameramins, cameramaxs, camBackOrg, cg.snap->ps.clientNum, MASK_CAMERACLIP);
	VectorCopy(trace.endpos, camOrg);

	//FIXME: do we need to smooth the org?
	// ...and of course we should copy the new view location to the proper spot too.
	VectorCopy(camOrg, cg.refdef.vieworg);
}

//======================================================================
/*
====================
CG_CalcFovFromX

Calcs Y FOV from given X FOV
====================
*/
qboolean CG_CalcFOVFromX(float fov_x)
{
	qboolean inwater = qfalse;

	if (cg_fovAspectAdjust.integer)
	{
		// Based on LordHavoc's code for Darkplaces
		// http://www.quakeworld.nu/forum/topic/53/what-does-your-qw-look-like/page/30
		const float baseAspect = 0.75f; // 3/4
		const float aspect = (float)cgs.glconfig.vidWidth / (float)cgs.glconfig.vidHeight;
		const float desiredFov = fov_x;

		fov_x = atan(tan(desiredFov * M_PI / 360.0f) * baseAspect * aspect) * 360.0f / M_PI;
	}

	const float x = cg.refdef.width / tan(fov_x / 360 * M_PI);
	float fov_y = atan2(cg.refdef.height, x);
	fov_y = fov_y * 360 / M_PI;

	// there's a problem with this, it only takes the leafbrushes into account, not the entity brushes,
	//	so if you give slime/water etc properties to a func_door area brush in order to move the whole water
	//	level up/down this doesn't take into account the door position, so warps the view the whole time
	//	whether the water is up or not. Fortunately there's only one slime area in Trek that you can be under,
	//	so lose it...
#if 0
	/*
	// warp if underwater
	contents = CG_PointContents( cg.refdef.vieworg, -1 );
	if ( contents & ( CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA ) ){
	phase = cg.time / 1000.0 * WAVE_FREQUENCY * M_PI * 2;
	v = WAVE_AMPLITUDE * sin( phase );
	fov_x += v;
	fov_y -= v;
	inwater = qtrue;
	}
	else {
	inwater = qfalse;
	}
	*/
#else
	inwater = qfalse;
#endif

	// see if we are drugged by an interrogator.  We muck with the FOV here, a bit later, after viewangles are calc'ed, I muck with those too.
	if (cg.wonkyTime > 0 && cg.wonkyTime > cg.time)
	{
		const float perc = (float)(cg.wonkyTime - cg.time) / 10000.0f; // goes for 10 seconds

		if (cg.snap->ps.legsAnim == BOTH_MEDITATE
			|| cg.snap->ps.legsAnim == BOTH_MEDITATE1
			|| cg.snap->ps.legsAnim == BOTH_CROUCH1
			|| cg.snap->ps.legsAnim == BOTH_CROUCH2
			|| cg.snap->ps.legsAnim == BOTH_CROUCH3
			|| cg.snap->ps.legsAnim == BOTH_CROUCH4
			|| cg.snap->ps.legsAnim == BOTH_CROUCH1IDLE
			|| cg.snap->ps.legsAnim == BOTH_STAND_TO_KNEEL
			|| cg.snap->ps.legsAnim == BOTH_KNEES2TO1)
		{
			fov_x += 25.0f * perc;
			fov_y -= cos(cg.time * 0.0008f) * 5.0f * perc;
		}
		else if (cg.snap->ps.fd.forcePowersActive & 1 << FP_ABSORB)
		{
			fov_x += 15.0f * perc;
			fov_y -= cos(cg.time * 0.0008f) * 2.0f * perc;
		}
		else
		{
			fov_x += 45.0f * perc;
			fov_y -= cos(cg.time * 0.0018f) * 15.0f * perc;
		}
	}

	if (cg.stunnedTime > 0 && cg.stunnedTime > cg.time)
	{
		const float perc = (float)(cg.stunnedTime - cg.time) / 5000.0f; // goes for 5 seconds

		if (cg.snap->ps.legsAnim == BOTH_MEDITATE
			|| cg.snap->ps.legsAnim == BOTH_MEDITATE1
			|| cg.snap->ps.legsAnim == BOTH_CROUCH1
			|| cg.snap->ps.legsAnim == BOTH_CROUCH2
			|| cg.snap->ps.legsAnim == BOTH_CROUCH3
			|| cg.snap->ps.legsAnim == BOTH_CROUCH4
			|| cg.snap->ps.legsAnim == BOTH_CROUCH1IDLE
			|| cg.snap->ps.legsAnim == BOTH_STAND_TO_KNEEL
			|| cg.snap->ps.legsAnim == BOTH_KNEES2TO1)
		{
			fov_x += 25.0f * perc;
			fov_y -= cos(cg.time * 0.0004f) * 5.0f * perc;
		}
		else if (cg.snap->ps.fd.forcePowersActive & 1 << FP_ABSORB)
		{
			fov_x += 15.0f * perc;
			fov_y -= cos(cg.time * 0.0004f) * 2.0f * perc;
		}
		else
		{
			fov_x += 35.0f * perc;
			fov_y -= cos(cg.time * 0.009f) * 10.0f * perc;
		}
	}

	// set it
	cg.refdef.fov_x = fov_x;
	cg.refdef.fov_y = fov_y;

	return inwater;
}

// ---------------------------------------------------------------------------------------------------------------
// Sprint camera (2026-10-31, DH; the ported sprint FOV): while sprinting the view widens by cg_sprintFov degrees, eased
// in and out over cg_sprintFovTime ms (the original: +20 over 300 ms). Not while zoomed, dead or spectating. 0 = off.
// ---------------------------------------------------------------------------------------------------------------
static float cgSprintBlend = 0.0f;
static int cgSprintBlendTime = 0;

static float CG_SprintFovAdd(void)
{
	const playerState_t* ps = &cg.predictedPlayerState;
	qboolean sprinting = (ps->PlayerEffectFlags & (1 << PEF_SPRINTING)) ? qtrue : qfalse;

	if (cg_sprintFov.value == 0.0f)
	{
		cgSprintBlend = 0.0f;
		return 0.0f;
	}
	if (ps->pm_type == PM_SPECTATOR || ps->pm_type == PM_INTERMISSION || ps->zoomMode || ps->stats[STAT_HEALTH] <= 0)
	{
		sprinting = qfalse;
	}
	if (cgSprintBlendTime != cg.time)
	{
		float step = 1.0f;

		if (cg_sprintFovTime.value > 0.0f && cg.time > cgSprintBlendTime && cg.time - cgSprintBlendTime < 1000)
		{
			step = (float)(cg.time - cgSprintBlendTime) / cg_sprintFovTime.value;
		}
		cgSprintBlend += sprinting ? step : -step;
		if (cgSprintBlend < 0.0f)
		{
			cgSprintBlend = 0.0f;
		}
		else if (cgSprintBlend > 1.0f)
		{
			cgSprintBlend = 1.0f;
		}
		cgSprintBlendTime = cg.time;
	}
	// smoothstep, so it eases in and out
	return cg_sprintFov.value * cgSprintBlend * cgSprintBlend * (3.0f - 2.0f * cgSprintBlend);
}

// SP's CG_ForceSpeedFOV: widen the view by Force Speed level, easing in and out like the single-player camera.
static const float cgSpeedFovMod[NUM_FORCE_POWER_LEVELS] = { 0.0f, 20.0f, 30.0f, 40.0f };
static const float cgSpeedFovLength[NUM_FORCE_POWER_LEVELS] = { 0.0f, 1500.0f, 2000.0f, 10000.0f };
static int cgSpeedFovStart = 0;
static int cgSpeedFovStop = 0;
static float cgSpeedFovLast = 0.0f;

static float CG_ForceSpeedFovAdd(void)
{
	const playerState_t* ps = &cg.predictedPlayerState;
	const int lvl = ps->fd.forcePowerLevel[FP_SPEED];

	if ((ps->fd.forcePowersActive & (1 << FP_SPEED)) && lvl > FORCE_LEVEL_0 && lvl < NUM_FORCE_POWER_LEVELS
		&& !ps->zoomMode && ps->stats[STAT_HEALTH] > 0 && ps->pm_type != PM_SPECTATOR && ps->pm_type != PM_INTERMISSION)
	{
		if (!cgSpeedFovStart || cgSpeedFovStart > cg.time)
		{
			cgSpeedFovStart = cg.time;
		}
		const float since = (float)(cg.time - cgSpeedFovStart);
		const float left = cgSpeedFovLength[lvl] - since;
		const float amt = cgSpeedFovMod[lvl];
		float add;
		if (left < 500.0f)
		{
			add = (left > 0.0f ? left : 0.0f) / 500.0f * amt;
		}
		else if (since < 1000.0f)
		{
			add = since / 1000.0f * amt;
		}
		else
		{
			add = amt;
		}
		cgSpeedFovLast = add;
		cgSpeedFovStop = cg.time;
		return add;
	}
	cgSpeedFovStart = 0;
	if (cgSpeedFovLast > 0.0f && cg.time >= cgSpeedFovStop && cg.time - cgSpeedFovStop < 500)
	{
		return cgSpeedFovLast * (1.0f - (float)(cg.time - cgSpeedFovStop) / 500.0f);
	}
	cgSpeedFovLast = 0.0f;
	return 0.0f;
}

/*
====================
CG_CalcFov

Fixed fov at intermissions, otherwise account for fov variable and zooms.
====================
*/
#define	WAVE_AMPLITUDE	1
#define	WAVE_FREQUENCY	0.4
float zoomFov; //this has to be global client-side

static int CG_CalcFov(void)
{
	float fov_x = 0.0f;
	int inwater = 0;
	float cgFov = 0.0f;

	float thirdPersonHorzOffset = cg_thirdPersonHorzOffset.value;
	float thirdPersonPitchOffset = cg_thirdPersonPitchOffset.value;
	float thirdPersonRange = cg_thirdPersonRange.value;

	if (!cg.renderingThirdPerson && (cg_trueguns.integer || cg.predictedPlayerState.weapon == WP_SABER
		|| cg.predictedPlayerState.weapon == WP_MELEE) && cg_truefov.value
		&& cg.predictedPlayerState.pm_type != PM_SPECTATOR
		&& cg.predictedPlayerState.pm_type != PM_INTERMISSION)
	{
		cgFov = cg_truefov.value;
	}
	else if (cg.renderingThirdPerson && cg.predictedPlayerState.communicatingflags & (1 << CF_OVERSIZEDGUNNER))
	{
		thirdPersonPitchOffset = 50.0f;
		thirdPersonRange = 100.0f;
		cgFov = cg_oversizedview.value;
	}
	else if (cg.renderingThirdPerson && cg.predictedPlayerState.communicatingflags & (1 << CF_UNDERSIZEDGUNNER))
	{
		thirdPersonPitchOffset = 10.0f;
		thirdPersonRange = 70.0f;
		cgFov = cg_saberlockfov.value;
	}
	else if (cg.renderingThirdPerson && cg.predictedPlayerState.communicatingflags & (1 << CF_UNDERSIZEDJEDI))
	{
		thirdPersonRange = 100.0f;
		cgFov = cg_oversizedview.value;
	}
	else if (cg.renderingThirdPerson && CG_CameraBlending())
	{
		//saber lock / aiming camera (also while it blends in or out)
		cgFov = CG_GraspBlendValue(CG_SaberLockBlendValue(CG_AimBlendValue(cg_fov.value, AIM_CAMERA_FOV), SABERLOCK_CAMERA_FOV),
			cg_fov.value);
	}
	else
	{
		//(2026-12-14) a vehicle's pilot: a little wider with speed, more in a boost (cg_vehCamFx)
		cgFov = cg_fov.value + CG_VehCamFov();
	}

	if (cgFov < 1)
	{
		cgFov = 1;
	}
	if (cgFov > 180)
	{
		cgFov = 180;
	}

	if (cg.predictedPlayerState.pm_type == PM_INTERMISSION)
	{
		// if in intermission, use a fixed value
		fov_x = 80; //90;
	}
	else
	{
		// user selectable
		if (cgs.dmflags & DF_FIXED_FOV)
		{
			// dmflag to prevent wide fov for all clients
			fov_x = 80; //90;
		}
		else
		{
			fov_x = cgFov;
			if (fov_x < 1)
			{
				fov_x = 1;
			}
			else if (fov_x > 160)
			{
				fov_x = 160;
			}
		}

		if (CG_ViewEntityNum())
		{
			// through an NPC's eyes (SP: the NPC's own field of view, at most 120 - what every droid of NPCs.cfg has)
			// or through a security camera (SP: 120); through a panel's gun 90 (SP: panel_turret_think, 2026-12-12)
			fov_x = cg_entities[cg.snap->ps.viewEntity].currentState.eType != ET_NPC
				&& cg_entities[cg.snap->ps.viewEntity].currentState.weapon == WP_TURRET ? 90 : 120;
		}

		if (cg.predictedPlayerState.zoomMode == 2)
		{
			//binoculars
			if (zoomFov > 40.0f)
			{
				zoomFov -= cg.frametime * 0.075f;

				if (zoomFov < 40.0f)
				{
					zoomFov = 40.0f;
				}
				else if (zoomFov > cgFov)
				{
					zoomFov = cgFov;
				}
			}

			fov_x = zoomFov;
		}
		else if (cg.predictedPlayerState.zoomMode)
		{
			if (!cg.predictedPlayerState.zoomLocked)
			{
				if (zoomFov > 50)
				{
					//Now starting out at nearly half zoomed in
					zoomFov = 50;
				}
				zoomFov -= cg.frametime * 0.035f; //0.075f;

				if (zoomFov < MAX_ZOOM_FOV)
				{
					zoomFov = MAX_ZOOM_FOV;
				}
				else if (zoomFov > cgFov)
				{
					zoomFov = cgFov;
				}
				else
				{
					// Still zooming
					static int zoomSoundTime = 0;

					if (zoomSoundTime < cg.time || zoomSoundTime > cg.time + 10000)
					{
						trap->S_StartSound(cg.refdef.vieworg, ENTITYNUM_WORLD, CHAN_LOCAL, cgs.media.disruptorZoomLoop);
						zoomSoundTime = cg.time + 300;
					}
				}
			}

			if (zoomFov < MAX_ZOOM_FOV)
			{
				zoomFov = 50; // hack to fix zoom during vid restart
			}
			fov_x = zoomFov;
		}
		else
		{
			zoomFov = 80;

			const float f = (cg.time - cg.predictedPlayerState.zoomTime) / ZOOM_OUT_TIME;
			if (f <= 1.0)
			{
				fov_x = cg.predictedPlayerState.zoomFov + f * (fov_x - cg.predictedPlayerState.zoomFov);
			}

			// Use the wider of the sprint and Force Speed camera offsets.
			{
				const float sprint_add = CG_SprintFovAdd();
				const float speed_add = CG_ForceSpeedFovAdd();
				fov_x += speed_add > sprint_add ? speed_add : sprint_add;
			}
			if (fov_x > 160)
			{
				fov_x = 160;
			}
		}
	}

	if (cg_fovAspectAdjust.integer)
	{
		// Based on LordHavoc's code for Darkplaces
		// http://www.quakeworld.nu/forum/topic/53/what-does-your-qw-look-like/page/30
		const float baseAspect = 0.75f; // 3/4
		const float aspect = (float)cgs.glconfig.vidWidth / (float)cgs.glconfig.vidHeight;
		const float desiredFov = fov_x;

		fov_x = atan(tan(desiredFov * M_PI / 360.0f) * baseAspect * aspect) * 360.0f / M_PI;
	}

	const float x = cg.refdef.width / tan(fov_x / 360 * M_PI);
	float fov_y = atan2(cg.refdef.height, x);
	fov_y = fov_y * 360 / M_PI;

	// warp if underwater
	cg.refdef.viewContents = CG_PointContents(cg.refdef.vieworg, -1);
	if (cg.refdef.viewContents & (CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA))
	{
		const float phase = cg.time / 1000.0 * WAVE_FREQUENCY * M_PI * 2;
		const float v = WAVE_AMPLITUDE * sin(phase);
		fov_x += v;
		fov_y -= v;
		inwater = qtrue;
	}
	else
	{
		inwater = qfalse;
	}

	// set it
	cg.refdef.fov_x = fov_x;
	cg.refdef.fov_y = fov_y;

	if (cg.predictedPlayerState.zoomMode)
	{
		cg.zoomSensitivity = zoomFov / cgFov;
	}
	else if (!cg.zoomed)
	{
		cg.zoomSensitivity = 1;
	}
	else
	{
		cg.zoomSensitivity = cg.refdef.fov_y / 75.0;
	}

	return inwater;
}

/*
===============
CG_DamageBlendBlob

===============
*/
static void CG_DamageBlendBlob(void)
{
	refEntity_t ent = { 0 };

	if (!cg.damageValue)
	{
		return;
	}

	const int maxTime = DAMAGE_TIME;
	const int t = cg.time - cg.damageTime;
	if (t <= 0 || t >= maxTime)
	{
		return;
	}

	memset(&ent, 0, sizeof ent);
	ent.reType = RT_SPRITE;
	ent.renderfx = RF_FIRST_PERSON;

	VectorMA(cg.refdef.vieworg, 8, cg.refdef.viewaxis[0], ent.origin);
	VectorMA(ent.origin, cg.damageX * -8, cg.refdef.viewaxis[1], ent.origin);
	VectorMA(ent.origin, cg.damageY * 8, cg.refdef.viewaxis[2], ent.origin);

	ent.radius = cg.damageValue * 3 * (1.0 - (float)t / maxTime);

	if (cg.snap->ps.damageType == 0)
	{
		//pure health
		ent.customShader = cgs.media.viewPainShader;
		ent.shaderRGBA[0] = 180 * (1.0 - (float)t / maxTime);
		ent.shaderRGBA[1] = 50 * (1.0 - (float)t / maxTime);
		ent.shaderRGBA[2] = 50 * (1.0 - (float)t / maxTime);
		ent.shaderRGBA[3] = 255;
	}
	else if (cg.snap->ps.damageType == 1)
	{
		//pure shields
		ent.customShader = cgs.media.viewPainShader_Shields;
		ent.shaderRGBA[0] = 50 * (1.0 - (float)t / maxTime);
		ent.shaderRGBA[1] = 180 * (1.0 - (float)t / maxTime);
		ent.shaderRGBA[2] = 50 * (1.0 - (float)t / maxTime);
		ent.shaderRGBA[3] = 255;
	}
	else
	{
		//shields and health
		ent.customShader = cgs.media.viewPainShader_ShieldsAndHealth;
		ent.shaderRGBA[0] = 180 * (1.0 - (float)t / maxTime);
		ent.shaderRGBA[1] = 180 * (1.0 - (float)t / maxTime);
		ent.shaderRGBA[2] = 50 * (1.0 - (float)t / maxTime);
		ent.shaderRGBA[3] = 255;
	}
	trap->R_AddRefEntityToScene(&ent);
}

int cg_actionCamLastTime = 0;
vec3_t cg_actionCamLastPos;

//action cam routine -rww
static qboolean CG_ThirdPersonActionCam(void)
{
	const centity_t* cent = &cg_entities[cg.snap->ps.clientNum];
	const clientInfo_t* ci = &cgs.clientinfo[cg.snap->ps.clientNum];
	trace_t tr = { 0 };
	vec3_t positionDir = { 0 };
	vec3_t desiredAngles = { 0 };
	vec3_t desiredPos = { 0 };
	vec3_t v = { 0 };
	const float smoothFactor = 0.1f * timescale.value;

	if (!cent->ghoul2)
	{
		//if we don't have a g2 instance this frame for whatever reason then do nothing
		return qfalse;
	}

	if (cent->currentState.weapon != WP_SABER)
	{
		//just being safe, should not ever happen
		return qfalse;
	}

	if (cg.time - ci->saber[0].blade[0].trail.lastTime > 300)
	{
		//too long since we last got the blade position
		return qfalse;
	}

	//get direction from base to ent origin
	VectorSubtract(ci->saber[0].blade[0].trail.base, cent->lerpOrigin, positionDir);
	VectorNormalize(positionDir);

	//position the cam based on the direction and saber position
	VectorMA(cent->lerpOrigin, cg_thirdPersonRange.value * 2, positionDir, desiredPos);

	//trace to the desired pos to see how far that way we can actually go before we hit something
	//the endpos will be valid for our desiredpos no matter what
	CG_Trace(&tr, cent->lerpOrigin, NULL, NULL, desiredPos, cent->currentState.number, MASK_SOLID);
	VectorCopy(tr.endpos, desiredPos);

	if (cg.time - cg_actionCamLastTime > 300)
	{
		//do a third person offset first and grab the initial point from that
		CG_OffsetThirdPersonView();
		VectorCopy(cg.refdef.vieworg, cg_actionCamLastPos);
	}

	cg_actionCamLastTime = cg.time;

	//lerp the vieworg to the desired pos from the last valid
	VectorSubtract(desiredPos, cg_actionCamLastPos, v);

	if (VectorLength(v) > 64.0f)
	{
		//don't bother moving yet if not far from the last pos
		for (int i = 0; i < 3; i++)
		{
			cg_actionCamLastPos[i] = cg_actionCamLastPos[i] + v[i] * smoothFactor;
			cg.refdef.vieworg[i] = cg_actionCamLastPos[i];
		}
	}
	else
	{
		VectorCopy(cg_actionCamLastPos, cg.refdef.vieworg);
	}

	//Make sure the point is alright
	CG_Trace(&tr, cent->lerpOrigin, NULL, NULL, cg.refdef.vieworg, cent->currentState.number, MASK_SOLID);
	VectorCopy(tr.endpos, cg.refdef.vieworg);

	VectorSubtract(cent->lerpOrigin, cg.refdef.vieworg, positionDir);
	vectoangles(positionDir, desiredAngles);

	//just set the angles for now
	VectorCopy(desiredAngles, cg.refdef.viewangles);
	return qtrue;
}

vec3_t cg_lastTurretViewAngles = { 0 };

static qboolean CG_CheckPassengerTurretView(void)
{
	if (cg.predictedPlayerState.m_iVehicleNum //in a vehicle
		&& cg.predictedPlayerState.generic1) //as a passenger
	{
		//passenger in a vehicle
		const centity_t* vehCent = &cg_entities[cg.predictedPlayerState.m_iVehicleNum];
		if (vehCent->m_pVehicle
			&& vehCent->m_pVehicle->m_pVehicleInfo
			&& vehCent->m_pVehicle->m_pVehicleInfo->maxPassengers)
		{
			//a vehicle capable of carrying passengers
			for (int turretNum = 0; turretNum < MAX_VEHICLE_TURRETS; turretNum++)
			{
				if (vehCent->m_pVehicle->m_pVehicleInfo->turret[turretNum].iAmmoMax)
				{
					// valid turret
					if (vehCent->m_pVehicle->m_pVehicleInfo->turret[turretNum].passengerNum == cg.predictedPlayerState.
						generic1)
					{
						//I control this turret
						//Ah, crap, just look around freely... below method is way too wiggy
						VectorCopy(cg.predictedPlayerState.origin, cg.refdef.vieworg);
						VectorCopy(cg.predictedPlayerState.viewangles, cg.refdef.viewangles);
						return qtrue;
					}
				}
			}
		}
	}
	return qfalse;
}

/*
===============
CG_CalcViewValues

Sets cg.refdef view values
===============
*/
void CG_EmplacedView(vec3_t angles);
extern void CGCam_UpdateSmooth(vec3_t origin);
extern void CGCam_UpdateShake(vec3_t origin, vec3_t angles);
extern qboolean in_camera;
extern qboolean CG_InServerCamera(void);
extern void CGCam_RenderScene(void);
void CGCam_UpdateFade(void);

/*
===============
CG_WalkerViewOrigin

What the camera of a walker's pilot looks at. The pilot sits on the driver tag in the walker's head, and the head
rocks from side to side and up and down with every step: a camera that looks at the pilot rocks with it. It looks
at where the head is on average instead - the tag's place relative to the walker, smoothed over a good second.
A walker also goes up a step all at once; the camera follows that over a moment instead of jumping with it.
(The same as in SP.)
===============
*/
#define WALKER_VIEW_SMOOTH_MSEC	1200.0f
#define WALKER_STEP_SMOOTH_MSEC	140.0f
#define WALKER_STEP_MAX			48.0f	// a change in height beyond this is no step (a fall, a lift): follow at once
#define WALKER_VIEW_JUMP		64.0f	// the pilot moved this far against the walker at once: he is getting in
#define WALKER_VIEW_RANGE		512.0f	// further than this from the walker, its position is not to be trusted

static void CG_WalkerViewOrigin(const int walker_num, const vec3_t walker_org, const float walker_yaw,
	const vec3_t pilot_org, vec3_t view_org)
{
	static int last_walker = ENTITYNUM_NONE;
	static int last_time = 0;
	static vec3_t smoothed = { 0.0f, 0.0f, 0.0f }; // the pilot from the walker's origin: forward, right, up
	static float smoothed_height = 0.0f; // of the walker
	vec3_t yaw_angles = { 0 }, fwd = { 0 }, right = { 0 }, delta = { 0 }, local = { 0 }, change = { 0 };
	const int elapsed = cg.time - last_time;

	VectorSubtract(pilot_org, walker_org, delta);
	if (VectorLength(delta) > WALKER_VIEW_RANGE)
	{
		last_walker = ENTITYNUM_NONE;
		VectorCopy(pilot_org, view_org);
		return;
	}

	VectorSet(yaw_angles, 0.0f, walker_yaw, 0.0f);
	AngleVectors(yaw_angles, fwd, right, NULL);
	VectorSet(local, DotProduct(delta, fwd), DotProduct(delta, right), delta[2]);
	VectorSubtract(local, smoothed, change);

	if (last_walker != walker_num || elapsed < 0 || elapsed > 500 || cg.thisFrameTeleport
		|| VectorLength(change) > WALKER_VIEW_JUMP)
	{
		//just got in, or a new map: start from where the pilot is
		VectorCopy(local, smoothed);
		smoothed_height = walker_org[2];
	}
	else
	{
		const float frac = 1.0f - expf(-(float)elapsed / WALKER_VIEW_SMOOTH_MSEC);
		int i = 0;

		for (i = 0; i < 3; i++)
		{
			smoothed[i] += (local[i] - smoothed[i]) * frac;
		}

		if (fabsf(walker_org[2] - smoothed_height) > WALKER_STEP_MAX)
		{
			smoothed_height = walker_org[2];
		}
		else
		{
			smoothed_height += (walker_org[2] - smoothed_height)
				* (1.0f - expf(-(float)elapsed / WALKER_STEP_SMOOTH_MSEC));
		}
	}
	last_walker = walker_num;
	last_time = cg.time;

	VectorMA(walker_org, smoothed[0], fwd, view_org);
	VectorMA(view_org, smoothed[1], right, view_org);
	view_org[2] = smoothed_height + smoothed[2];
}

/*
-------------------------
The view through another entity (ps.viewEntity: the script command SET_VIEWENTITY, a droid the player steers; as SP)

The server sends the entity and what can be seen from it. The view is at its eyes. An NPC turns by this player's
mouse: its view angles are his command angles plus the delta_angles of his own player state (the server keeps them the
same as the NPC's, g_active.c G_SetViewEntity), so the view follows the mouse at once, as his own view does.
-------------------------
*/
int CG_ViewEntityNum(void)
{
	if (cg.snap && cg.snap->ps.viewEntity > 0 && cg.snap->ps.viewEntity < ENTITYNUM_WORLD
		&& cg_entities[cg.snap->ps.viewEntity].currentValid && cg.snap->ps.pm_type != PM_INTERMISSION)
	{
		return cg.snap->ps.viewEntity;
	}
	return 0;
}

static void CG_ViewEntityView(void)
{
	const centity_t* cent = &cg_entities[cg.snap->ps.viewEntity];

	VectorCopy(cent->lerpOrigin, cg.refdef.vieworg);
	VectorCopy(cent->lerpAngles, cg.refdef.viewangles);

	if (cent->currentState.eType == ET_NPC)
	{
		const int solid = cent->currentState.solid;

		if (solid && solid != SOLID_BMODEL)
		{
			// its eyes: the top of its box and the usual offset (bg_pmove.c gives an NPC that view height; the box comes
			// packed in its entity state, as for the prediction's traces)
			cg.refdef.vieworg[2] += (float)((solid >> 16 & 255) - 32 + STANDARD_VIEWHEIGHT_OFFSET);
		}
		if (!cg.demoPlayback && !(cg.snap->ps.pm_flags & PMF_FOLLOW))
		{
			usercmd_t cmd = { 0 };

			trap->GetUserCmd(trap->GetCurrentCmdNumber(), &cmd);
			for (int i = 0; i < 3; i++)
			{
				// (bg_pmove.c PM_UpdateViewAngles)
				short temp = (short)(cmd.angles[i] + cg.snap->ps.delta_angles[i]);

				if (i == PITCH)
				{
					if (temp > 16000)
					{
						temp = 16000;
					}
					else if (temp < -16000)
					{
						temp = -16000;
					}
				}
				cg.refdef.viewangles[i] = SHORT2ANGLE(temp);
			}
		}
		cg.refdef.viewangles[ROLL] = 0;
	}
	AnglesToAxis(cg.refdef.viewangles, cg.refdef.viewaxis);
}

/*
Down in a mission and waiting for a revive (g_target.c G_MissionDownThink, FLAG_DOWNED): the body lies still - the
pmove holds his view angles (PM_AdjustAnglesForKnockdown) - but he may look around (the team, 2026-12-13). Only the
camera turns: what the mouse or the stick has turned since he went down is added to the camera's angles, never to the
player's. Up again (or dead), the camera swings back to where he looks.
*/
static void CG_DownedLook(void)
{
	static qboolean wasDown = qfalse;
	static float look[2] = { 0.0f, 0.0f }; // PITCH, YAW: the camera's offset from his held view angles
	static int lastAngles[2] = { 0, 0 };
	usercmd_t cmd;
	const qboolean isDown = cg.snap && !(cg.snap->ps.pm_flags & PMF_FOLLOW) && !cg.demoPlayback && !in_camera
		&& (cg.predictedPlayerState.userInt1 & USERINT1_DOWNED)
		&& cg.predictedPlayerState.stats[STAT_HEALTH] > 0 ? qtrue : qfalse;

	trap->GetUserCmd(trap->GetCurrentCmdNumber(), &cmd);
	if (isDown)
	{
		if (wasDown)
		{
			look[PITCH] += SHORT2ANGLE((short)(cmd.angles[PITCH] - lastAngles[PITCH]));
			look[YAW] = AngleNormalize180(look[YAW] + SHORT2ANGLE((short)(cmd.angles[YAW] - lastAngles[YAW])));
		}
		else
		{
			look[PITCH] = look[YAW] = 0.0f;
		}
		// (up and down as far as the third person camera goes)
		const float pitch = AngleNormalize180(cg.refdef.viewangles[PITCH]);
		if (pitch + look[PITCH] > 80.0f)
		{
			look[PITCH] = 80.0f - pitch;
		}
		else if (pitch + look[PITCH] < -80.0f)
		{
			look[PITCH] = -80.0f - pitch;
		}
	}
	else if (look[PITCH] || look[YAW])
	{
		// back to his own view in a moment
		const float keep = 1.0f - cg.frametime / 150.0f;
		if (keep <= 0.0f || fabsf(look[PITCH]) < 0.5f && fabsf(look[YAW]) < 0.5f)
		{
			look[PITCH] = look[YAW] = 0.0f;
		}
		else
		{
			look[PITCH] *= keep;
			look[YAW] *= keep;
		}
	}
	wasDown = isDown;
	lastAngles[PITCH] = cmd.angles[PITCH];
	lastAngles[YAW] = cmd.angles[YAW];
	cg.refdef.viewangles[PITCH] += look[PITCH];
	cg.refdef.viewangles[YAW] = AngleNormalize360(cg.refdef.viewangles[YAW] + look[YAW]);
}

static int CG_CalcViewValues(void)
{
	memset(&cg.refdef, 0, sizeof cg.refdef);

	// calculate size of 3D view
	CG_CalcVrect();

	playerState_t* ps = &cg.predictedPlayerState;

	// intermission view
	if (ps->pm_type == PM_INTERMISSION)
	{
		VectorCopy(ps->origin, cg.refdef.vieworg);
		VectorCopy(ps->viewangles, cg.refdef.viewangles);
		AnglesToAxis(cg.refdef.viewangles, cg.refdef.viewaxis);
		return CG_CalcFov();
	}

	if (CG_ViewEntityNum())
	{
		// through another entity's eyes
		CG_ViewEntityView();
		return CG_CalcFov();
	}

	cg.bobcycle = (ps->bobCycle & 128) >> 7;
	cg.bobfracsin = fabs(sin((ps->bobCycle & 127) / 127.0 * M_PI));
	cg.xyspeed = sqrt(ps->velocity[0] * ps->velocity[0] +
		ps->velocity[1] * ps->velocity[1]);

	if (cg.xyspeed > 270)
	{
		cg.xyspeed = 270;
	}

	const qboolean manningTurret = CG_CheckPassengerTurretView();
	if (!manningTurret)
	{
		//not manning a turret on a vehicle
		VectorCopy(ps->origin, cg.refdef.vieworg);
		if (cg.predictedPlayerState.m_iVehicleNum && !cg.predictedPlayerState.generic1)
		{
			//the pilot of a walker: not the rocking driver tag, but where it is on average
			const centity_t* walker = &cg_entities[cg.predictedPlayerState.m_iVehicleNum];
			if (walker->m_pVehicle && walker->m_pVehicle->m_pVehicleInfo
				&& walker->m_pVehicle->m_pVehicleInfo->type == VH_WALKER)
			{
				CG_WalkerViewOrigin(cg.predictedPlayerState.m_iVehicleNum, cg.predictedVehicleState.origin,
					cg.predictedVehicleState.viewangles[YAW], ps->origin, cg.refdef.vieworg);
			}
		}
#ifdef VEH_CONTROL_SCHEME_4
		if (cg.predictedPlayerState.m_iVehicleNum)//in a vehicle
		{
			Vehicle_t* p_veh = cg_entities[cg.predictedPlayerState.m_iVehicleNum].m_pVehicle;
			if (BG_UnrestrainedPitchRoll(&cg.predictedPlayerState, p_veh))//can roll/pitch without restriction
			{//use the vehicle's viewangles to render view!
				VectorCopy(cg.predictedVehicleState.viewangles, cg.refdef.viewangles);
			}
			else if (p_veh //valid vehicle data pointer
				&& p_veh->m_pVehicleInfo//valid vehicle info
				&& p_veh->m_pVehicleInfo->type == VH_FIGHTER)//fighter
			{
				VectorCopy(cg.predictedVehicleState.viewangles, cg.refdef.viewangles);
				cg.refdef.viewangles[PITCH] = AngleNormalize180(cg.refdef.viewangles[PITCH]);
			}
			else
			{
				VectorCopy(ps->viewangles, cg.refdef.viewangles);
			}
		}
#else// VEH_CONTROL_SCHEME_4
		if (cg.predictedPlayerState.m_iVehicleNum //in a vehicle
			&& BG_UnrestrainedPitchRoll(&cg.predictedPlayerState,
				cg_entities[cg.predictedPlayerState.m_iVehicleNum].m_pVehicle))
			//can roll/pitch without restriction
		{
			//use the vehicle's viewangles to render view!
			VectorCopy(cg.predictedVehicleState.viewangles, cg.refdef.viewangles);
		}
#endif// VEH_CONTROL_SCHEME_4
		else
		{
			VectorCopy(ps->viewangles, cg.refdef.viewangles);
		}
	}
	VectorCopy(cg.refdef.viewangles, cg_lastTurretViewAngles);
	CG_DownedLook();

	if (cg_cameraOrbit.integer)
	{
		if (cg.time > cg.nextOrbitTime)
		{
			cg.nextOrbitTime = cg.time + cg_cameraOrbitDelay.integer;
			cg_thirdPersonAngle.value += cg_cameraOrbit.value;
		}
	}
	// add error decay
	if (cg_errorDecay.value > 0)
	{
		const int t = cg.time - cg.predictedErrorTime;
		const float f = (cg_errorDecay.value - t) / cg_errorDecay.value;
		if (f > 0 && f < 1)
		{
			VectorMA(cg.refdef.vieworg, f, cg.predictedError, cg.refdef.vieworg);
		}
		else
		{
			cg.predictedErrorTime = 0;
		}
	}

	if (cg.snap->ps.weapon == WP_EMPLACED_GUN &&
		cg.snap->ps.emplacedIndex)
	{
		//constrain the view properly for emplaced guns
		CG_EmplacedView(cg_entities[cg.snap->ps.emplacedIndex].currentState.angles);
	}

	CG_UpdateCameraBlends();

	//if (!manningTurret)
	{
		if (cg.predictedPlayerState.m_iVehicleNum //in a vehicle
			&& BG_UnrestrainedPitchRoll(&cg.predictedPlayerState,
				cg_entities[cg.predictedPlayerState.m_iVehicleNum].m_pVehicle))
			//can roll/pitch without restriction
		{
			//use the vehicle's viewangles to render view!
			CG_OffsetFighterView();
		}
		else if (cg.renderingThirdPerson)
		{
			// back away from character
			if (cg_thirdPersonSpecialCam.integer &&
				PM_SaberInSpecial(cg.snap->ps.saberMove))
			{
				//the action cam
				if (!CG_ThirdPersonActionCam())
				{
					//couldn't do it for whatever reason, resort back to third person then
					CG_OffsetThirdPersonView();
				}
			}
			else
			{
				CG_OffsetThirdPersonView();
			}
		}
		else
		{
			// offset for local bobbing and kicks
			CG_OffsetFirstPersonView();
		}
	}
	// the server's weather shakes the view while the player is outside (SP: fx_rain's OUTSIDE_SHAKE, g_main.cpp
	// WE_IsShaking -> CGCam_Shake(0.45, 100) every frame; t1_rail's ride on the train in the storm), every 50 ms as SP
	{
		static int nextOutsideShake = 0;
		if (cgs.serverWeather.outsideShake && (cg.time >= nextOutsideShake || cg.time < nextOutsideShake - 1000)
			&& BG_WeatherPointOutside(cg.predictedPlayerState.origin, cg.predictedPlayerState.clientNum))
		{
			CGCam_Shake(0.45f, 100);
			nextOutsideShake = cg.time + 50;
		}
	}
	// shake the camera if necessary
	CGCam_UpdateSmooth(cg.refdef.vieworg);
	CGCam_UpdateShake(cg.refdef.vieworg, cg.refdef.viewangles);

	// see if we are drugged by an interrogator.  We muck with the angles here, just a bit earlier, we mucked with the FOV

	if (cg.wonkyTime > 0 && cg.wonkyTime > cg.time)
	{
		const float perc = (float)(cg.wonkyTime - cg.time) / 10000.0f; // goes for 10 seconds

		if (cg.snap->ps.legsAnim == BOTH_MEDITATE
			|| cg.snap->ps.legsAnim == BOTH_MEDITATE1
			|| cg.snap->ps.legsAnim == BOTH_CROUCH1
			|| cg.snap->ps.legsAnim == BOTH_CROUCH2
			|| cg.snap->ps.legsAnim == BOTH_CROUCH3
			|| cg.snap->ps.legsAnim == BOTH_CROUCH4
			|| cg.snap->ps.legsAnim == BOTH_CROUCH1IDLE
			|| cg.snap->ps.legsAnim == BOTH_STAND_TO_KNEEL
			|| cg.snap->ps.legsAnim == BOTH_KNEES2TO1)
		{
			cg.refdef.viewangles[ROLL] += sin(cg.time * 0.0004f) * 7.0f * perc;
			cg.refdef.viewangles[PITCH] += 26.0f * perc + sin(cg.time * 0.0011f) * 3.0f * perc;
		}
		else if (cg.snap->ps.fd.forcePowersActive & 1 << FP_ABSORB)
		{
			cg.refdef.viewangles[ROLL] += sin(cg.time * 0.0004f) * 5.0f * perc;
			cg.refdef.viewangles[PITCH] += 12.0f * perc + sin(cg.time * 0.0011f) * 3.0f * perc;
		}
		else
		{
			cg.refdef.viewangles[ROLL] += sin(cg.time * 0.0008f) * 27.0f * perc;
			cg.refdef.viewangles[PITCH] += 46.0f * perc + sin(cg.time * 0.0011f) * 6.0f * perc;
		}
	}

	if (cg.stunnedTime > 0 && cg.stunnedTime > cg.time)
	{
		const float perc = (float)(cg.stunnedTime - cg.time) / 5000.0f; // goes for 5 seconds

		if (cg.snap->ps.legsAnim == BOTH_MEDITATE
			|| cg.snap->ps.legsAnim == BOTH_MEDITATE1
			|| cg.snap->ps.legsAnim == BOTH_CROUCH1
			|| cg.snap->ps.legsAnim == BOTH_CROUCH2
			|| cg.snap->ps.legsAnim == BOTH_CROUCH3
			|| cg.snap->ps.legsAnim == BOTH_CROUCH4
			|| cg.snap->ps.legsAnim == BOTH_CROUCH1IDLE
			|| cg.snap->ps.legsAnim == BOTH_STAND_TO_KNEEL
			|| cg.snap->ps.legsAnim == BOTH_KNEES2TO1)
		{
			cg.refdef.viewangles[ROLL] += sin(cg.time * 0.0004f) * 7.0f * perc;
			cg.refdef.viewangles[PITCH] += 26.0f * perc + sin(cg.time * 0.0011f) * 3.0f * perc;
		}
		else if (cg.snap->ps.fd.forcePowersActive & 1 << FP_ABSORB)
		{
			cg.refdef.viewangles[ROLL] += sin(cg.time * 0.0004f) * 5.0f * perc;
			cg.refdef.viewangles[PITCH] += 12.0f * perc + sin(cg.time * 0.0011f) * 3.0f * perc;
		}
		else
		{
			cg.refdef.viewangles[ROLL] += sin(cg.time * 0.0008f) * 27.0f * perc;
			cg.refdef.viewangles[PITCH] += 46.0f * perc + sin(cg.time * 0.0011f) * 6.0f * perc;
		}
	}

	//(2026-12-14) a vehicle: the lean into its bank and the boost's shake (cg_vehCamFx, cg_vehCamRoll, cg_vehCamShake)
	if (cg.renderingThirdPerson)
	{
		CG_VehCamTilt(cg.refdef.viewangles);
	}

	// position eye relative to origin
	AnglesToAxis(cg.refdef.viewangles, cg.refdef.viewaxis);

	if (cg.hyperspace)
	{
		cg.refdef.rdflags |= RDF_NOWORLDMODEL | RDF_HYPERSPACE;
	}

	// field of view
	return CG_CalcFov();
}

/*
=====================
CG_PowerupTimerSounds
=====================
*/
static void CG_PowerupTimerSounds(void)
{
	// powerup timers going away
	for (int i = 0; i < MAX_POWERUPS; i++)
	{
		const int t = cg.snap->ps.powerups[i];
		if (t <= cg.time)
		{
			continue;
		}
		if (t - cg.time >= POWERUP_BLINKS * POWERUP_BLINK_TIME)
		{
			continue;
		}
		if ((t - cg.time) / POWERUP_BLINK_TIME != (t - cg.oldTime) / POWERUP_BLINK_TIME)
		{
			//trap->S_StartSound( NULL, cg.snap->ps.clientNum, CHAN_ITEM, cgs.media.wearOffSound );
		}
	}
}

/*
==============
CG_DrawSkyBoxPortal
==============
*/
extern qboolean cg_skyOri;
extern vec3_t cg_skyOriPos;
extern float cg_skyOriScale;
extern qboolean cg_noFogOutsidePortal;

static void CG_DrawSkyBoxPortal(const char* cstr)
{
	refdef_t backuprefdef = cg.refdef;

	COM_BeginParseSession("CG_DrawSkyBoxPortal");

	const char* token = COM_ParseExt(&cstr, qfalse);
	if (!token || !token[0])
	{
		trap->Error(ERR_DROP, "CG_DrawSkyBoxPortal: error parsing skybox configstring\n");
	}
	cg.refdef.vieworg[0] = atof(token);

	token = COM_ParseExt(&cstr, qfalse);
	if (!token || !token[0])
	{
		trap->Error(ERR_DROP, "CG_DrawSkyBoxPortal: error parsing skybox configstring\n");
	}
	cg.refdef.vieworg[1] = atof(token);

	token = COM_ParseExt(&cstr, qfalse);
	if (!token || !token[0])
	{
		trap->Error(ERR_DROP, "CG_DrawSkyBoxPortal: error parsing skybox configstring\n");
	}
	cg.refdef.vieworg[2] = atof(token);

	token = COM_ParseExt(&cstr, qfalse);
	if (!token || !token[0])
	{
		trap->Error(ERR_DROP, "CG_DrawSkyBoxPortal: error parsing skybox configstring\n");
	}
	float fov_x = atoi(token);

	if (!fov_x)
	{
		if (!cg.renderingThirdPerson && (cg_trueguns.integer || cg.predictedPlayerState.weapon == WP_SABER
			|| cg.predictedPlayerState.weapon == WP_MELEE) && cg_truefov.value
			&& cg.predictedPlayerState.pm_type != PM_SPECTATOR
			&& cg.predictedPlayerState.pm_type != PM_INTERMISSION)
		{
			fov_x = cg_truefov.value;
		}
		else
		{
			fov_x = cg_fov.value;
		}
	}

	// setup fog the first time, ignore this part of the configstring after that
	token = COM_ParseExt(&cstr, qfalse);
	if (!token || !token[0])
	{
		trap->Error(ERR_DROP, "CG_DrawSkyBoxPortal: error parsing skybox configstring.  No fog state\n");
	}

	if (cg.predictedPlayerState.pm_type == PM_INTERMISSION)
	{
		// if in intermission, use a fixed value
		if (!cg.renderingThirdPerson && (cg_trueguns.integer || cg.predictedPlayerState.weapon == WP_SABER
			|| cg.predictedPlayerState.weapon == WP_MELEE) && cg_truefov.value)
		{
			fov_x = cg_truefov.value;
		}
		else
		{
			fov_x = cg_fov.value;
		}
	}
	else
	{
		float f = 0.0f;
		if (!cg.renderingThirdPerson && (cg_trueguns.integer || cg.predictedPlayerState.weapon == WP_SABER
			|| cg.predictedPlayerState.weapon == WP_MELEE) && cg_truefov.value
			&& cg.predictedPlayerState.pm_type != PM_SPECTATOR
			&& cg.predictedPlayerState.pm_type != PM_INTERMISSION)
		{
			fov_x = cg_truefov.value;
		}
		else
		{
			fov_x = cg_fov.value;
		}
		if (fov_x < 1)
		{
			fov_x = 1;
		}
		else if (fov_x > 160)
		{
			fov_x = 160;
		}

		if (cg.predictedPlayerState.zoomMode)
		{
			fov_x = zoomFov;
		}

		// do smooth transitions for zooming
		if (cg.predictedPlayerState.zoomMode)
		{
			//zoomed/zooming in
			f = (cg.time - cg.zoomTime) / ZOOM_OUT_TIME;
			if (f > 1.0)
			{
				fov_x = zoomFov;
			}
			else
			{
				fov_x = fov_x + f * (zoomFov - fov_x);
			}
		}
		else
		{
			//zooming out
			f = (cg.time - cg.zoomTime) / ZOOM_OUT_TIME;
			if (f <= 1.0)
			{
				fov_x = zoomFov + f * (fov_x - zoomFov);
			}

			// sprint camera (2026-10-31): the sky portal widens with the main view
			fov_x += CG_SprintFovAdd();
			if (fov_x > 160)
			{
				fov_x = 160;
			}
		}
	}

	if (cg_fovAspectAdjust.integer) {
		// Based on LordHavoc's code for Darkplaces
		// http://www.quakeworld.nu/forum/topic/53/what-does-your-qw-look-like/page/30
		const float baseAspect = 0.75f; // 3/4
		const float aspect = (float)cgs.glconfig.vidWidth / (float)cgs.glconfig.vidHeight;
		const float desiredFov = fov_x;

		fov_x = atan(tan(desiredFov * M_PI / 360.0f) * baseAspect * aspect) * 360.0f / M_PI;
	}

	const float x = cg.refdef.width / tan(fov_x / 360 * M_PI);
	float fov_y = atan2(cg.refdef.height, x);
	fov_y = fov_y * 360 / M_PI;

	cg.refdef.fov_x = fov_x;
	cg.refdef.fov_y = fov_y;

	cg.refdef.rdflags |= RDF_SKYBOXPORTAL;
	cg.refdef.rdflags |= RDF_DRAWSKYBOX;

	cg.refdef.time = cg.time;

	if (!cg.hyperspace)
	{
		//rww - also had to add this to add effects being rendered in portal sky areas properly.
		trap->FX_AddScheduledEffects(qtrue);
	}

	CG_AddPacketEntities(qtrue); //rww - There was no proper way to put real entities inside the portal view before.
	//This will put specially flagged entities in the render.

	if (cg_skyOri)
	{
		//ok, we want to orient the sky refdef vieworg based on the normal vieworg's relation to the ori pos
		vec3_t dif = { 0 };

		VectorSubtract(backuprefdef.vieworg, cg_skyOriPos, dif);
		VectorScale(dif, cg_skyOriScale, dif);
		VectorAdd(cg.refdef.vieworg, dif, cg.refdef.vieworg);
	}

	if (cg_noFogOutsidePortal)
	{
		//make sure no fog flag is stripped first, and make sure it is set on the normal refdef
		cg.refdef.rdflags &= ~RDF_NOFOG;
		backuprefdef.rdflags |= RDF_NOFOG;
	}

	// draw the skybox
	trap->R_RenderScene(&cg.refdef);

	cg.refdef = backuprefdef;
}

/*
=====================
CG_AddBufferedSound
=====================
*/
void CG_AddBufferedSound(const sfxHandle_t sfx)
{
	if (!sfx)
		return;
	cg.soundBuffer[cg.soundBufferIn] = sfx;
	cg.soundBufferIn = (cg.soundBufferIn + 1) % MAX_SOUNDBUFFER;
	if (cg.soundBufferIn == cg.soundBufferOut)
	{
		cg.soundBufferOut++;
	}
}

/*
=====================
CG_PlayBufferedSounds
=====================
*/
static void CG_PlayBufferedSounds(void)
{
	if (cg.soundTime < cg.time)
	{
		if (cg.soundBufferOut != cg.soundBufferIn && cg.soundBuffer[cg.soundBufferOut])
		{
			trap->S_StartLocalSound(cg.soundBuffer[cg.soundBufferOut], CHAN_ANNOUNCER);
			cg.soundBuffer[cg.soundBufferOut] = 0;
			cg.soundBufferOut = (cg.soundBufferOut + 1) % MAX_SOUNDBUFFER;
			cg.soundTime = cg.time + 750;
		}
	}
}

static void CG_UpdateSoundTrackers()
{
	for (int num = 0; num < ENTITYNUM_NONE; num++)
	{
		centity_t* cent = &cg_entities[num];

		if (cent && cent->currentState.eFlags & EF_SOUNDTRACKER && cent->currentState.number == num)
			//make sure the thing is valid at least.
		{
			//keep sound for this entity updated in accordance with its attached entity at all times
			if (cg.snap && cent->currentState.trickedentindex == cg.snap->ps.clientNum)
			{
				//this is actually the player, so center the sound origin right on top of us
				VectorCopy(cg.refdef.vieworg, cent->lerpOrigin);
				trap->S_UpdateEntityPosition(cent->currentState.number, cent->lerpOrigin);
			}
			else
			{
				trap->S_UpdateEntityPosition(cent->currentState.number,
					cg_entities[cent->currentState.trickedentindex].lerpOrigin);
			}
		}

		if (cent->currentState.number == num)
		{
			//update all looping sounds..
			CG_S_UpdateLoopingSounds(num);
		}
	}
}

//=========================================================================

/*
================================
Screen Effect stuff starts here
================================
*/
#define	CAMERA_DEFAULT_FOV			90.0f
#define MAX_SHAKE_INTENSITY			12.0f

cgscreffects_t cgScreenEffects;

static void CG_SE_UpdateMusic(void)
{
	if (cgScreenEffects.music_volume_multiplier < 0.1)
	{
		cgScreenEffects.music_volume_multiplier = 1.0;
		return;
	}

	if (cgScreenEffects.music_volume_time < cg.time)
	{
		if (cgScreenEffects.music_volume_multiplier != 1.0f || cgScreenEffects.music_volume_set)
		{
			char musMultStr[512] = { 0 };

			cgScreenEffects.music_volume_multiplier += 0.1f;
			if (cgScreenEffects.music_volume_multiplier > 1.0f)
			{
				cgScreenEffects.music_volume_multiplier = 1.0f;
			}

			Com_sprintf(musMultStr, sizeof musMultStr, "%f", cgScreenEffects.music_volume_multiplier);
			trap->Cvar_Set("s_musicMult", musMultStr);

			if (cgScreenEffects.music_volume_multiplier == 1.0f)
			{
				cgScreenEffects.music_volume_set = qfalse;
			}
			else
			{
				cgScreenEffects.music_volume_time = cg.time + 200;
			}
		}

		return;
	}

	if (!cgScreenEffects.music_volume_set)
	{
		//if the volume_time is >= cg.time, we should have a volume multiplier set
		char musMultStr[512] = { 0 };

		Com_sprintf(musMultStr, sizeof musMultStr, "%f", cgScreenEffects.music_volume_multiplier);
		trap->Cvar_Set("s_musicMult", musMultStr);
		cgScreenEffects.music_volume_set = qtrue;
	}
}

/*
=================
CG_CalcScreenEffects

Currently just for screen shaking (and music volume management)
=================
*/
static void CG_CalcScreenEffects(void)
{
	CG_SE_UpdateMusic();
}

void CG_DoCameraShake(vec3_t origin, const float intensity, const int radius, const int time)
{
	//FIXME: When exactly is the vieworg calculated in relation to the rest of the frame?s

	vec3_t dir = { 0 };

	VectorSubtract(cg.refdef.vieworg, origin, dir);
	const float dist = VectorNormalize(dir);

	//Use the dir to add kick to the explosion

	if (dist > radius)
		return;

	const float intensityScale = 1 - dist / (float)radius;
	const float realIntensity = intensity * intensityScale;

	CGCam_Shake(realIntensity, time);
}

void CGCam_SetMusicMult(float multiplier, const int duration)
{
	if (multiplier < 0.1f)
	{
		multiplier = 0.1f;
	}

	if (multiplier > 1.0f)
	{
		multiplier = 1.0f;
	}

	cgScreenEffects.music_volume_multiplier = multiplier;
	cgScreenEffects.music_volume_time = cg.time + duration;
	cgScreenEffects.music_volume_set = qfalse;
}

/*
================================
Screen Effect stuff ends here
================================
*/

/*
=================
CG_EmplacedView

Keep view reasonably constrained in relation to gun -rww
=================
*/
int BG_EmplacedView(vec3_t base_angles, vec3_t angles, float* new_yaw, float constraint);

void CG_EmplacedView(vec3_t angles)
{
	float yaw = 0.0f;

	int override = BG_EmplacedView(cg.refdef.viewangles, angles, &yaw,
		cg_entities[cg.snap->ps.emplacedIndex].currentState.origin2[0]);

	if (override)
	{
		cg.refdef.viewangles[YAW] = yaw;
		AnglesToAxis(cg.refdef.viewangles, cg.refdef.viewaxis);

		if (override == 2)
		{
			trap->SetClientForceAngle(cg.time + 5000, cg.refdef.viewangles);
		}
	}

	//we want to constrain the predicted player state viewangles as well
	override = BG_EmplacedView(cg.predictedPlayerState.viewangles, angles, &yaw,
		cg_entities[cg.snap->ps.emplacedIndex].currentState.origin2[0]);
	if (override)
	{
		cg.predictedPlayerState.viewangles[YAW] = yaw;
	}
}

//specially add cent's for automap
static void CG_AddRefentForAutoMap(const centity_t* cent)
{
	refEntity_t ent = { 0 };
	vec3_t flat = { 0 };

	if (cent->currentState.eFlags & EF_NODRAW)
	{
		return;
	}

	memset(&ent, 0, sizeof(refEntity_t));
	ent.reType = RT_MODEL;

	VectorCopy(cent->lerpAngles, flat);
	flat[PITCH] = flat[ROLL] = 0.0f;

	VectorCopy(cent->lerpOrigin, ent.origin);
	VectorCopy(flat, ent.angles);
	AnglesToAxis(flat, ent.axis);

	if (cent->ghoul2 &&
		(cent->currentState.eType == ET_PLAYER ||
			cent->currentState.eType == ET_NPC ||
			cent->currentState.modelGhoul2))
	{
		//using a ghoul2 model
		ent.ghoul2 = cent->ghoul2;
		ent.radius = cent->currentState.g2radius;

		if (!ent.radius)
		{
			ent.radius = 64.0f;
		}
	}
	else
	{
		//then assume a standard indexed model
		ent.hModel = cgs.game_models[cent->currentState.modelIndex];
	}

	trap->R_AddRefEntityToScene(&ent);
}

//add all entities that would be on the radar
static void CG_AddRadarAutomapEnts(void)
{
	int i = 0;

	//first add yourself
	CG_AddRefentForAutoMap(&cg_entities[cg.predictedPlayerState.clientNum]);

	while (i < cg.radarEntityCount)
	{
		CG_AddRefentForAutoMap(&cg_entities[cg.radarEntities[i]]);
		i++;
	}
}

/*
================
CG_DrawAutoMap

Draws the automap scene. -rww
================
*/
float cg_autoMapZoom = 512.0f;
float cg_autoMapZoomMainOffset = 0.0f;
vec3_t cg_autoMapAngle = { 90.0f, 0.0f, 0.0f };
autoMapInput_t cg_autoMapInput;
int cg_autoMapInputTime = 0;
#define	SIDEFRAME_WIDTH			16
#define	SIDEFRAME_HEIGHT		32

static void CG_DrawAutoMap(void)
{
	refdef_t refdef = { 0 };
	trace_t tr = { 0 };
	vec3_t fwd = { 0 };
	int vWidth = 0, vHeight = 0;

	if (!r_autoMap.integer)
	{
		//don't do anything then
		return;
	}

	if (cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		//don't show when dead
		return;
	}

	if (cg.predictedPlayerState.pm_flags & PMF_FOLLOW || cg.predictedPlayerState.persistant[PERS_TEAM] ==
		TEAM_SPECTATOR)
	{
		//don't show when spec
		return;
	}

	const clientInfo_t* local = &cgs.clientinfo[cg.predictedPlayerState.clientNum];
	if (!local->infoValid)
	{
		//don't show if bad ci
		return;
	}

	if (cgs.gametype < GT_TEAM)
	{
		//don't show in non-team gametypes
		return;
	}

	if (cg_autoMapInputTime >= cg.time)
	{
		if (cg_autoMapInput.up)
		{
			cg_autoMapZoom -= cg_autoMapInput.up;
			if (cg_autoMapZoom < cg_autoMapZoomMainOffset + 64.0f)
			{
				cg_autoMapZoom = cg_autoMapZoomMainOffset + 64.0f;
			}
		}

		if (cg_autoMapInput.down)
		{
			cg_autoMapZoom += cg_autoMapInput.down;
			if (cg_autoMapZoom > cg_autoMapZoomMainOffset + 4096.0f)
			{
				cg_autoMapZoom = cg_autoMapZoomMainOffset + 4096.0f;
			}
		}

		if (cg_autoMapInput.yaw)
		{
			cg_autoMapAngle[YAW] += cg_autoMapInput.yaw;
		}

		if (cg_autoMapInput.pitch)
		{
			cg_autoMapAngle[PITCH] += cg_autoMapInput.pitch;
		}

		if (cg_autoMapInput.goToDefaults)
		{
			cg_autoMapZoom = 512.0f;
			VectorSet(cg_autoMapAngle, 90.0f, 0.0f, 0.0f);
		}
	}

	memset(&refdef, 0, sizeof refdef);

	refdef.rdflags = RDF_NOWORLDMODEL | RDF_AUTOMAP;

	VectorCopy(cg.predictedPlayerState.origin, refdef.vieworg);
	VectorCopy(cg_autoMapAngle, refdef.viewangles);

	//scale out in the direction of the view angles base on the zoom factor
	AngleVectors(refdef.viewangles, fwd, 0, 0);
	VectorMA(refdef.vieworg, -cg_autoMapZoom, fwd, refdef.vieworg);

	AnglesToAxis(refdef.viewangles, refdef.viewaxis);

	refdef.fov_x = 50;
	refdef.fov_y = 50;

	//guess this doesn't need to be done every frame, but eh
	trap->R_GetRealRes(&vWidth, &vHeight);

	//set scaling values so that the 640x480 will result at 1.0/1.0
	const float hScale = vWidth / 640.0f;
	const float vScale = vHeight / 480.0f;

	const float x = r_autoMapX.value;
	const float y = r_autoMapY.value;
	const float w = r_autoMapW.value;
	const float h = r_autoMapH.value;

	refdef.x = x * hScale;
	refdef.y = y * vScale;
	refdef.width = w * hScale;
	refdef.height = h * vScale;

	CG_DrawPic(x - SIDEFRAME_WIDTH, y, SIDEFRAME_WIDTH, h, cgs.media.wireframeAutomapFrame_left);
	CG_DrawPic(x + w, y, SIDEFRAME_WIDTH, h, cgs.media.wireframeAutomapFrame_right);
	CG_DrawPic(x - SIDEFRAME_WIDTH, y - SIDEFRAME_HEIGHT, w + SIDEFRAME_WIDTH * 2, SIDEFRAME_HEIGHT,
		cgs.media.wireframeAutomapFrame_top);
	CG_DrawPic(x - SIDEFRAME_WIDTH, y + h, w + SIDEFRAME_WIDTH * 2, SIDEFRAME_HEIGHT,
		cgs.media.wireframeAutomapFrame_bottom);

	refdef.time = cg.time;

	trap->R_ClearScene();
	CG_AddRadarAutomapEnts();

	if (cg.predictedPlayerState.m_iVehicleNum &&
		cg_entities[cg.predictedPlayerState.m_iVehicleNum].currentState.eType == ET_NPC &&
		cg_entities[cg.predictedPlayerState.m_iVehicleNum].currentState.NPC_class == CLASS_VEHICLE &&
		cg_entities[cg.predictedPlayerState.m_iVehicleNum].m_pVehicle &&
		cg_entities[cg.predictedPlayerState.m_iVehicleNum].m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
	{
		//constantly adjust to current height
		trap->R_AutomapElevationAdjustment(cg.predictedPlayerState.origin[2]);
	}
	else
	{
		vec3_t playerMaxs = { 0 };
		vec3_t playerMins = { 0 };
		//Trace down and set the ground elevation as the main automap elevation point
		VectorSet(playerMins, -15, -15, DEFAULT_MINS_2);
		VectorSet(playerMaxs, 15, 15, DEFAULT_MAXS_2);

		VectorCopy(cg.predictedPlayerState.origin, fwd);
		fwd[2] -= 4096.0f;
		CG_Trace(&tr, cg.predictedPlayerState.origin, playerMins, playerMaxs, fwd, cg.predictedPlayerState.clientNum,
			MASK_SOLID);

		if (!tr.startsolid && !tr.allsolid)
		{
			trap->R_AutomapElevationAdjustment(tr.endpos[2]);
		}
	}
	trap->R_RenderScene(&refdef);
}

//=========================================================================

/*
**  Frustum code
*/

// some culling bits
typedef struct plane_s
{
	vec3_t normal;
	float dist;
} plane_t;

static plane_t frustum[4];

//
//	CG_SetupFrustum
//
static void CG_SetupFrustum(void)
{
	float ang = cg.refdef.fov_x / 180 * M_PI * 0.5f;
	float xs = sin(ang);
	float xc = cos(ang);

	VectorScale(cg.refdef.viewaxis[0], xs, frustum[0].normal);
	VectorMA(frustum[0].normal, xc, cg.refdef.viewaxis[1], frustum[0].normal);

	VectorScale(cg.refdef.viewaxis[0], xs, frustum[1].normal);
	VectorMA(frustum[1].normal, -xc, cg.refdef.viewaxis[1], frustum[1].normal);

	ang = cg.refdef.fov_y / 180 * M_PI * 0.5f;
	xs = sin(ang);
	xc = cos(ang);

	VectorScale(cg.refdef.viewaxis[0], xs, frustum[2].normal);
	VectorMA(frustum[2].normal, xc, cg.refdef.viewaxis[2], frustum[2].normal);

	VectorScale(cg.refdef.viewaxis[0], xs, frustum[3].normal);
	VectorMA(frustum[3].normal, -xc, cg.refdef.viewaxis[2], frustum[3].normal);

	for (int i = 0; i < 4; i++)
	{
		frustum[i].dist = DotProduct(cg.refdef.vieworg, frustum[i].normal);
	}
}

//
//	CG_CullPoint - returns true if culled
//
static qboolean CG_CullPoint(vec3_t pt)
{
	// check against frustum planes
	for (int i = 0; i < 4; i++)
	{
		const plane_t* frust = &frustum[i];

		if (DotProduct(pt, frust->normal) - frust->dist < 0)
		{
			return qtrue;
		}
	}

	return qfalse;
}

qboolean CG_CullPointAndRadius(const vec3_t pt, const float radius)
{
	// check against frustum planes
	for (int i = 0; i < 4; i++)
	{
		const plane_t* frust = &frustum[i];

		if (DotProduct(pt, frust->normal) - frust->dist < -radius)
		{
			return qtrue;
		}
	}

	return qfalse;
}

//=========================================================================

static qboolean Holding_Gun_And_Walking(void)
{
	const qboolean holding_walking_button = (cg.predictedPlayerState.pm_flags & PMF_WALKING_HELD) ? qtrue : qfalse;
	const centity_t* cent = &cg_entities[cg.snap->ps.clientNum];

	if (holding_walking_button)
	{
		switch (cent->currentState.weapon)
		{
		case WP_MELEE:
		case WP_STUN_BATON:
		case WP_BRYAR_PISTOL:
		case WP_BLASTER:
		case WP_DISRUPTOR:
		case WP_BOWCASTER:
		case WP_REPEATER:
		case WP_Z6_ROTARY_CANNON:
		case WP_NOGHRI_STICK:
		case WP_TUSKEN_RIFLE:
		case WP_TUSKEN_STAFF:
		case WP_DEMP2:
		case WP_FLECHETTE:
		case WP_ROCKET_LAUNCHER:
		case WP_THERMAL:
		case WP_TRIP_MINE:
		case WP_DET_PACK:
		case WP_CONCUSSION:
		case WP_BRYAR_OLD:
		case WP_EMPLACED_GUN:
		case WP_TURRET:
			// Is Gunner...
			return qtrue;
		default:
			// NOT Gunner...
			break;
		}
	}

	return qfalse;
}

static qboolean Holding_Gun_And_Walking_And_Blocking(void)
{
	const qboolean holding_walking_button = (cg.predictedPlayerState.pm_flags & PMF_WALKING_HELD) ? qtrue : qfalse;
	const qboolean holding_block_button = (cg.predictedPlayerState.pm_flags & PMF_BLOCK_HELD) ? qtrue : qfalse;
	const centity_t* cent = &cg_entities[cg.snap->ps.clientNum];

	if (holding_block_button && holding_walking_button)
	{
		switch (cent->currentState.weapon)
		{
		case WP_MELEE:
		case WP_STUN_BATON:
		case WP_BRYAR_PISTOL:
		case WP_BLASTER:
		case WP_DISRUPTOR:
		case WP_BOWCASTER:
		case WP_REPEATER:
		case WP_Z6_ROTARY_CANNON:
		case WP_NOGHRI_STICK:
		case WP_TUSKEN_RIFLE:
		case WP_TUSKEN_STAFF:
		case WP_DEMP2:
		case WP_FLECHETTE:
		case WP_ROCKET_LAUNCHER:
		case WP_THERMAL:
		case WP_TRIP_MINE:
		case WP_DET_PACK:
		case WP_CONCUSSION:
		case WP_BRYAR_OLD:
		case WP_EMPLACED_GUN:
		case WP_TURRET:
			// Is Gunner...
			return qtrue;
		default:
			// NOT Gunner...
			break;
		}
	}

	return qfalse;
}

static qboolean Holding_Saber_And_Its_Turned_On(void)
{
	const qboolean holding_walking_button = (cg.predictedPlayerState.pm_flags & PMF_WALKING_HELD) ? qtrue : qfalse;

	if (holding_walking_button)
	{
		if ((cg.snap->ps.weapon == WP_SABER) && (!cg.snap->ps.saberHolstered)) // saber is active
		{
			return qtrue;
		}
	}

	return qfalse;
}

static qboolean Holding_Saber_And_Its_Turned_Off(void)
{
	const qboolean holding_walking_button = (cg.predictedPlayerState.pm_flags & PMF_WALKING_HELD) ? qtrue : qfalse;

	if (holding_walking_button)
	{
		if ((cg.snap->ps.weapon == WP_SABER) && (cg.snap->ps.saberHolstered)) // saber is off
		{
			return qtrue;
		}
	}

	return qfalse;
}

/*
=================
CG_DrawActiveFrame

Generates and draws a game scene and status information at the given time.
=================
*/
static qboolean cg_rangedFogging = qfalse; //so we know if we should go back to normal fog
float cg_linearFogOverride = 0.0f; //designer-specified override for linear fogging style

extern void BG_VehicleTurnRateForSpeed(const Vehicle_t* p_veh, float speed, float* mPitchOverride, float* mYawOverride);
extern qboolean PM_InKnockDown(const playerState_t* ps);

extern qboolean cgQueueLoad;
extern void CG_ActualLoadDeferredPlayers(void);
extern void CG_AutoLoadDeferredPlayers(void);

static int cg_siegeClassIndex = -2;
extern qboolean InCinematic;
extern int CinematicNum;
extern qhandle_t CinematicCrawlShader;
extern float CinematicCrawlTime;
extern int CinematicCrawlLast;
extern sfxHandle_t CinematicCrawlTheme;

/*
The opening text crawl (2026-12-20, Jace). In SP the video "video/jk0101_sw.roq" (kejim_post, yavin1) holds its last
picture, the stars, while the client draws the crawl over it and plays the theme (code/client/cl_cin.cpp: PlayCinematic,
CIN_AddTextCrawl). MP played the video only: the logo, then stars, over after 17 seconds. Here it is SP's crawl with
SP's numbers: it starts TC_DELAY after the video and all of it ends at TC_STOPTIME, fading over its last 2.5 seconds.
Its clock is real time at the game's time scale, as the video's own (cl_cin.cpp). USE or ATTACK skips it as any video.
*/
#define TC_PLANE_WIDTH	250
#define TC_PLANE_NEAR	90
#define TC_PLANE_FAR	715
#define TC_PLANE_TOP	0
#define TC_PLANE_BOTTOM	1100
#define TC_DELAY		9000
#define TC_STOPTIME		81000

static void CG_CinematicTextCrawl(const float ms)
{
	refdef_t refdef;
	polyVert_t verts[4];
	const float st_offset = (ms - TC_DELAY) * 0.000015f - 1.0f;
	float fade_down = 1.0f;

	memset(&refdef, 0, sizeof refdef);
	memset(verts, 0, sizeof verts);

	refdef.rdflags = RDF_NOWORLDMODEL;
	AxisClear(refdef.viewaxis);
	refdef.fov_x = 130;
	refdef.fov_y = 130;
	refdef.x = 0;
	refdef.y = -50;
	refdef.width = cgs.glconfig.vidWidth;
	refdef.height = cgs.glconfig.vidHeight * 2; // deliberately extend off the bottom of the screen
	refdef.time = 0;

	if (ms >= TC_STOPTIME - 2500)
	{
		fade_down = Com_Clamp(0.0f, 1.0f, (TC_STOPTIME - ms) / 2480.0f);
	}
	for (int i = 0; i < 4; i++)
	{
		const float colour = i >= 2 ? fade_down * 0.1f : fade_down; // (the far edge is dark: the text fades into the distance)

		verts[i].modulate[0] = (byte)(255 * colour); // gold
		verts[i].modulate[1] = (byte)(235 * colour);
		verts[i].modulate[2] = (byte)(127 * colour);
		verts[i].modulate[3] = (byte)(255 * fade_down);
	}

	VectorSet(verts[0].xyz, TC_PLANE_NEAR, -TC_PLANE_WIDTH, TC_PLANE_TOP);
	verts[0].st[0] = 1;
	verts[0].st[1] = 1 + st_offset;

	VectorSet(verts[1].xyz, TC_PLANE_NEAR, TC_PLANE_WIDTH, TC_PLANE_TOP);
	verts[1].st[0] = 0;
	verts[1].st[1] = 1 + st_offset;

	VectorSet(verts[2].xyz, TC_PLANE_FAR, TC_PLANE_WIDTH, TC_PLANE_BOTTOM);
	verts[2].st[0] = 0;
	verts[2].st[1] = 0 + st_offset;

	VectorSet(verts[3].xyz, TC_PLANE_FAR, -TC_PLANE_WIDTH, TC_PLANE_BOTTOM);
	verts[3].st[0] = 1;
	verts[3].st[1] = 0 + st_offset;

	trap->R_ClearScene();
	trap->R_AddPolysToScene(CinematicCrawlShader, 4, verts, 1);
	trap->R_RenderScene(&refdef);
}

// the video with the crawl is over or was skipped: the theme stops and the map's own music starts again
void CG_CinematicCrawlEnd(void)
{
	if (!CinematicCrawlShader)
	{
		return;
	}
	CinematicCrawlShader = 0;
	if (!CinematicCrawlTheme)
	{
		trap->S_MuteSound(cg.clientNum, CHAN_MUSIC); // (the theme is playing)
	}
	CinematicCrawlTheme = 0;
	CG_StartMusic(qtrue);
}

void CG_ClearHeadBarEnts(void);

// (2026-12-21) g_aimConverge: the server rebuilds my camera to aim my guns at the middle of my screen (g_weapon.c
// G_PlayerAimRay). It gets my view with a gun in hand (third or first person: with a saber or the fists it is always
// third, and zoomed always first, which the server knows) and my camera settings through the userinfo (cg_camView),
// sent only when they change: the view is taken only while a gun is in my hand (the saber in between changes nothing).
static void CG_UpdateCamView(void)
{
	static int gun_view = -1;
	const playerState_t* ps = &cg.predictedPlayerState;
	char info[128];

	if (cg.demoPlayback || !cg.snap)
	{
		return;
	}
	if (BG_PlayerAimsGun(ps->weapon) && !ps->zoomMode && !ps->m_iVehicleNum && !ps->emplacedIndex
		&& ps->stats[STAT_HEALTH] > 0 && ps->persistant[PERS_TEAM] != TEAM_SPECTATOR && ps->pm_type != PM_SPECTATOR
		&& !(cg.snap->ps.pm_flags & PMF_FOLLOW) && !in_camera && !CG_ViewEntityNum())
	{
		gun_view = cg.renderingThirdPerson ? 1 : 0;
	}
	else if (gun_view < 0)
	{
		gun_view = cg_thirdPerson.integer ? 1 : 0;
	}
	Com_sprintf(info, sizeof info, "%i %g %g %g %g %g %g %g %i", gun_view, cg_thirdPersonRange.value,
		cg_thirdPersonVertOffset.value, cg_thirdPersonHorzOffset.value, cg_thirdPersonAngle.value,
		cg_thirdPersonPitchOffset.value, cg_aimCamHorzOffset.value, cg_aimShoulder.value,
		g_AimingCinematicCamera.integer ? 1 : 0);
	if (strcmp(info, cg_camView.string))
	{
		trap->Cvar_Set("cg_camView", info);
		trap->Cvar_Update(&cg_camView);
	}
}

void CG_DrawActiveFrame(const int serverTime, const stereoFrame_t stereoView, const qboolean demoPlayback)
{
	const char* cstr = NULL;
	float mSensitivity = cg.zoomSensitivity;
	static centity_t* veh = NULL;
#ifdef VEH_CONTROL_SCHEME_4
	float mSensitivityOverride = 0.0f;
	qboolean bUseFighterPitch = qfalse;
	qboolean	isFighter = qfalse;
#endif
	qboolean inwater = qfalse;
	float mYawOverride = 0.0f;
	float mPitchOverride = 0.0f;

	if (cgQueueLoad)
	{
		//do this before you start messing around with adding ghoul2 ref ents and crap
		CG_ActualLoadDeferredPlayers();
		cgQueueLoad = qfalse;
	}
	else
	{
		CG_AutoLoadDeferredPlayers();
	}

	cg.time = serverTime;
	cg.demoPlayback = demoPlayback;

	CG_ClearHeadBarEnts(); // the bars over the heads: CG_Player adds this frame's (cg_draw.c)

	if (cg.snap && ui_myteam.integer != cg.snap->ps.persistant[PERS_TEAM])
	{
		trap->Cvar_Set("ui_myteam", va("%i", cg.snap->ps.persistant[PERS_TEAM]));
	}
	if (cgs.gametype == GT_SIEGE &&
		cg.snap &&
		cg_siegeClassIndex != cgs.clientinfo[cg.snap->ps.clientNum].siegeIndex)
	{
		cg_siegeClassIndex = cgs.clientinfo[cg.snap->ps.clientNum].siegeIndex;
		if (cg_siegeClassIndex == -1)
		{
			trap->Cvar_Set("ui_mySiegeClass", "<none>");
		}
		else
		{
			trap->Cvar_Set("ui_mySiegeClass", bgSiegeClasses[cg_siegeClassIndex].name);
		}
	}

	// update cvars
	CG_UpdateCvars();

	// if we are only updating the screen as a loading
	// pacifier, don't even try to read snapshots
	if (cg.infoScreenText[0] != 0)
	{
		CG_DrawInformation();
		return;
	}

	trap->FX_AdjustTime(cg.time);

	CG_RunLightStyles();

	// any looped sounds will be respecified as entities
	// are added to the render list
	trap->S_ClearLoopingSounds();

	// clear all the render lists
	trap->R_ClearScene();

	// set up cg.snap and possibly cg.nextSnap
	CG_ProcessSnapshots();

	trap->ROFF_UpdateEntities();

	// if we haven't received any snapshots yet, all
	// we can draw is the information screen
	if (!cg.snap || cg.snap->snapFlags & SNAPFLAG_NOT_ACTIVE)
	{
#if 0
		// Transition from zero to negative one on the snapshot timeout.
		// The reason we do this is because the first client frame is responsible for
		// some farily slow processing (such as weather) and we dont want to include
		// that processing time into our calculations
		if (!cg.snapshotTimeoutTime)
		{
			cg.snapshotTimeoutTime = -1;
		}
		// Transition the snapshot timeout time from -1 to the current time in
		// milliseconds which will start the timeout.
		else if (cg.snapshotTimeoutTime == -1)
		{
			cg.snapshotTimeoutTime = trap->Milliseconds();
		}

		// If we have been waiting too long then just error out
		if (cg.snapshotTimeoutTime > 0 && (trap->Milliseconds() - cg.snapshotTimeoutTime > cg_snapshotTimeout.integer * 1000))
		{
			Com_Error(ERR_DROP, CG_GetStringEdString("MP_SVGAME", "SNAPSHOT_TIMEOUT"));
			return;
		}
#endif
		CG_DrawInformation();
		return;
	}

	// the MD wheel (cg_weapons.c): its pointer from this frame's turn, its buttons; while it is open the turn is slow
	// and the moves carry its state (the weapon byte's top bits)
	CG_MDWheel_Frame();

	// let the client system know what our weapon and zoom settings are
	if (cg.snap && cg.snap->ps.saberLockTime > cg.time)
	{
		mSensitivity = 0.01f;
	}
	else if (cg.predictedPlayerState.weapon == WP_EMPLACED_GUN)
	{
		//lower sens for emplaced guns and vehicles
		mSensitivity = 0.2f;
	}
#ifdef VEH_CONTROL_SCHEME_4
	else if (cg.predictedPlayerState.m_iVehicleNum//in a vehicle
		&& !cg.predictedPlayerState.generic1)//not as a passenger
	{
		centity_t* cent = &cg_entities[cg.predictedPlayerState.m_iVehicleNum];
		if (cent->m_pVehicle
			&& cent->m_pVehicle->m_pVehicleInfo
			&& cent->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER)
		{
			BG_VehicleTurnRateForSpeed(cent->m_pVehicle, cent->currentState.speed, &mPitchOverride, &mYawOverride);
			//mSensitivityOverride = 5.0f;//old default value
			mSensitivityOverride = 0.0f;
			bUseFighterPitch = qtrue;
			trap->SetUserCmdValue(cg.weaponSelect | CG_MDWheel_CmdFlags(), mSensitivity * CG_MDWheel_SensitivityScale(), mPitchOverride, mYawOverride, mSensitivityOverride, cg.forceSelect, cg.itemSelect, bUseFighterPitch);
			isFighter = qtrue;
		}
	}

	if (!isFighter)
#endif //VEH_CONTROL_SCHEME_4
	{
		if (cg.predictedPlayerState.m_iVehicleNum)
		{
			veh = &cg_entities[cg.predictedPlayerState.m_iVehicleNum];
		}
		if (veh &&
			veh->currentState.eType == ET_NPC &&
			veh->currentState.NPC_class == CLASS_VEHICLE &&
			veh->m_pVehicle &&
			veh->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER &&
			bg_fighterAltControl.integer)
		{
			if (in_joystick.integer)
			{
				mPitchOverride = 0.08f;
				mYawOverride = 0.08f;
			}
			trap->SetUserCmdValue(cg.weaponSelect | CG_MDWheel_CmdFlags(), mSensitivity * CG_MDWheel_SensitivityScale(), mPitchOverride, mYawOverride, 0.0f, cg.forceSelect, cg.itemSelect, qtrue);
			veh = NULL;
			//this is done because I don't want an extra assign each frame because I am so perfect and super efficient.
		}
		else
		{
			// ---------------------------------------------------------
			// Precision mode for joystick: slow aim when WALK held
			//
			if ((in_joystick.integer && cg_scaleJoystickSensitivity.integer))
			{ // scale sensitivity based on joystick settings
				if (Holding_Gun_And_Walking())
				{
					mPitchOverride = 0.05f; //slow down the pitch
					mYawOverride = 0.05f; //slow down the yaw
				}
				if (Holding_Gun_And_Walking_And_Blocking())
				{
					mPitchOverride = 0.022f; //slow down the pitch for aiming guns
					mYawOverride = 0.022f; //slow down the yaw  for aiming guns
				}
				if (Holding_Saber_And_Its_Turned_On())
				{
					mPitchOverride = 0.07f; // faster up and downpitch for saber combat
					mYawOverride = 0.07f; // faster side to side yaw for saber dueling
				}
				if (Holding_Saber_And_Its_Turned_Off())
				{
					mPitchOverride = 0.07f; //slow down the pitch
					mYawOverride = 0.07f; //slow down the yaw
				}
			}

			trap->SetUserCmdValue(cg.weaponSelect | CG_MDWheel_CmdFlags(), mSensitivity * CG_MDWheel_SensitivityScale(), mPitchOverride, mYawOverride, 0.0f, cg.forceSelect, cg.itemSelect, qfalse);
		}
	}

	// (2026-10-13) tell the client when the player pilots a fighter: there a controller flies it (cl_fighterPad)
	{
		static int lastFighterPilot = -1;
		const centity_t* pilotVeh = cg.predictedPlayerState.m_iVehicleNum
			? &cg_entities[cg.predictedPlayerState.m_iVehicleNum] : NULL;
		const int fighterPilot = pilotVeh && pilotVeh->m_pVehicle && pilotVeh->m_pVehicle->m_pVehicleInfo
			&& pilotVeh->m_pVehicle->m_pVehicleInfo->type == VH_FIGHTER
			&& !cg.predictedPlayerState.generic1 ? 1 : 0;

		if (fighterPilot != lastFighterPilot)
		{
			trap->Cvar_Set("cl_fighterPilot", fighterPilot ? "1" : "0");
			lastFighterPilot = fighterPilot;
		}

		// (2026-12-03) and a ground vehicle (a swoop, a speeder bike, an animal): there a controller steers it (cl_speederPad)
		{
			static int lastSpeederPilot = -1;
			const int speederPilot = pilotVeh && pilotVeh->m_pVehicle && pilotVeh->m_pVehicle->m_pVehicleInfo
				&& (pilotVeh->m_pVehicle->m_pVehicleInfo->type == VH_SPEEDER
					|| pilotVeh->m_pVehicle->m_pVehicleInfo->type == VH_ANIMAL)
				&& !cg.predictedPlayerState.generic1 ? 1 : 0;

			if (speederPilot != lastSpeederPilot)
			{
				trap->Cvar_Set("cl_speederPilot", speederPilot ? "1" : "0");
				lastSpeederPilot = speederPilot;
			}
		}

		float rate = 0.0f;
		int flags = 0;
		if (pilotVeh && pilotVeh->m_pVehicle && pilotVeh->m_pVehicle->m_pVehicleInfo
			&& !cg.predictedPlayerState.generic1 && g_vehicleModernControls.integer)
		{
			const Vehicle_t* vehicle = pilotVeh->m_pVehicle;
			const float speed = (float)cg.predictedPlayerState.speed;
			rate = BG_VehicleModernTurnRate(vehicle, speed);
			if (vehicle->m_pVehicleInfo->turboSpeed > vehicle->m_pVehicleInfo->speedMax)
			{
				flags |= 1;
			}
			if (vehicle->m_pVehicleInfo->type == VH_FIGHTER)
			{
				flags |= 2;
			}
		}
		trap->Cvar_Set("cl_vehiclePilot", va("%.2f %d", rate, flags));
	}

	// this counter will be bumped for every valid scene we generate
	cg.clientFrame++;

	if (InCinematic)
	{
		usercmd_t cmd = { 0 };

		const int cmdNum = trap->GetCurrentCmdNumber();
		trap->GetUserCmd(cmdNum, &cmd);

		//button presses skip the cutscene.
		if (cmd.buttons & BUTTON_USE || cmd.buttons & BUTTON_ATTACK)
		{
			//do nothing so we will skip the cutscene later
		}
		else if (CinematicCrawlShader)
		{
			// (2026-12-20) the video with the text crawl: it holds its last picture, so it ends by the crawl's clock
			const int now = trap->Milliseconds();

			CinematicCrawlTime += (float)(now - CinematicCrawlLast) * timescale.value;
			CinematicCrawlLast = now;
			if (CinematicCrawlTime < TC_STOPTIME)
			{
				if (CinematicCrawlTheme && !(trap->Key_GetCatcher() & KEYCATCH_UI))
				{
					// (on a channel of its own, so that CG_CinematicCrawlEnd can stop it)
					trap->S_StartSound(NULL, cg.clientNum, CHAN_MUSIC, CinematicCrawlTheme);
					CinematicCrawlTheme = 0;
				}
				trap->CIN_RunCinematic(CinematicNum);
				trap->CIN_DrawCinematic(CinematicNum);
				if (CinematicCrawlTime >= TC_DELAY)
				{
					CG_CinematicTextCrawl(CinematicCrawlTime);
				}
				return;
			}
		}
		else if (trap->CIN_RunCinematic(CinematicNum))
		{
			//roq file running
			trap->CIN_DrawCinematic(CinematicNum);
			return;
		}

		//roq completed
		// (2026-12-20: stopped before its number is cleared. It stopped video 0 whatever was playing, so a skipped video
		// stayed open - and one that holds its last picture would never close)
		trap->CIN_StopCinematic(CinematicNum);
		CinematicNum = 0;
		InCinematic = qfalse;
		CG_CinematicCrawlEnd();
		trap->SendClientCommand("EndCinematic");
	}

	// update cg.predictedPlayerState
	CG_PredictPlayerState();

	// saber block target lock: turns the view to the locked enemy while block is held (g_saberTargetLock)
	CG_SaberTargetLock();
	// vehicle target lock: steers the vehicle to the locked enemy while block is held (g_vehicleTargetLock)
	CG_VehicleTargetLock();
	// gun target lock: pulls a gun's aim onto the enemy nearest the crosshair (g_gunTargetLock)
	CG_GunTargetLock();

	// decide on third person view
	cg.renderingThirdPerson = cg_thirdPerson.integer || cg.snap->ps.stats[STAT_HEALTH] <= 0;

	if (cg.snap->ps.stats[STAT_HEALTH] > 0)
	{
		if (cg.predictedPlayerState.weapon == WP_EMPLACED_GUN && cg.predictedPlayerState.emplacedIndex)
		{
			//force third person for e-web and emplaced use
			cg.renderingThirdPerson = 1;
		}
		else if (cg.predictedPlayerState.fallingToDeath || cg.predictedPlayerState.m_iVehicleNum
			|| cg.predictedPlayerState.weapon == WP_SABER || cg.predictedPlayerState.weapon == WP_MELEE)
		{
			cg.renderingThirdPerson = 1;
		}
		else if (cg.snap->ps.zoomMode)
		{
			//always force first person when zoomed
			cg.renderingThirdPerson = 0;
		}
	}

	if (cg.predictedPlayerState.pm_type == PM_SPECTATOR)
	{
		//always first person for spec
		cg.renderingThirdPerson = 0;
	}

	if (cg.snap->ps.persistant[PERS_TEAM] == TEAM_SPECTATOR)
	{
		cg.renderingThirdPerson = 0;
	}

	if (CG_HeldBySandCreature())
	{
		// as SP: its victim is always seen from outside (the server ends his zoom at the grab)
		cg.renderingThirdPerson = 1;
	}

	if (cg.snap->ps.pm_flags & PMF_FOLLOW && !cg.snap->ps.zoomMode)
	{
		//spectator following a player: always third person, so the mouse can orbit the camera around him
		//(CG_MeditateCameraOrbit), also with cg_thirdPerson 0 (a zoomed player is still seen through his scope)
		cg.renderingThirdPerson = 1;
	}

	if (CG_ViewEntityNum())
	{
		// through another entity's eyes (a droid he steers): his own body is drawn where it stands, as SP
		cg.renderingThirdPerson = 1;
	}

	CG_UpdateCamView(); // the server's aim of my guns (g_aimConverge, 2026-12-21)

	//cutscene camera renderer
	if (in_camera)
	{
		// The camera takes over the view
		CGCam_RenderScene();
		//build the cg.refdef
		inwater = CG_CalcFov();
	}
	else
	{
		//Finish any fading that was happening
		CGCam_UpdateFade();
		// build cg.refdef
		inwater = CG_CalcViewValues();
	}

	CG_SetupFrustum();

	if (cg_linearFogOverride)
	{
		trap->R_SetRangedFog(-cg_linearFogOverride);
	}
	else if (cg.predictedPlayerState.zoomMode)
	{
		//zooming with binoculars or sniper, set the fog range based on the zoom level -rww
		cg_rangedFogging = qtrue;
		//smaller the fov the less fog we have between the view and cull dist
		trap->R_SetRangedFog(cg.refdef.fov_x * 64.0f);
	}
	else if (cg_rangedFogging)
	{
		//disable it
		cg_rangedFogging = qfalse;
		trap->R_SetRangedFog(0.0f);
	}

	cstr = CG_ConfigString(CS_SKYBOXORG);

	if (cstr && cstr[0])
	{
		//we have a skyportal
		CG_DrawSkyBoxPortal(cstr);
	}

	CG_CalcScreenEffects();

	// first person blend blobs, done after AnglesToAxis
	if (!cg.renderingThirdPerson && cg.predictedPlayerState.pm_type != PM_SPECTATOR)
	{
		CG_DamageBlendBlob();
	}

	// build the render lists
	if (!cg.hyperspace)
	{
		CG_AddPacketEntities(qfalse); // adter calcViewValues, so predicted player state is correct
		CG_AddMarks();
	}
	if (!in_camera && !CG_InServerCamera() && !CG_ViewEntityNum()) // (no gun in a cutscene, nor through a droid's eyes)
	{
		CG_AddViewWeapon(&cg.predictedPlayerState);
	}
	if (cg.laGoggles && cg.snap && cg.snap->ps.stats[STAT_HEALTH] > 0 && cg.snap->ps.pm_type != PM_SPECTATOR
		&& cg.snap->ps.pm_type != PM_INTERMISSION)
	{
		// Missions, the light amp goggles (2026-12-13): SP's renderer draws the world full bright with them; MP's have
		// no such pass, so a wide greenish light at my eyes shows what is around me in the dark
		trap->R_AddLightToScene(cg.refdef.vieworg, 2200.0f, 0.55f, 1.0f, 0.55f);
	}

	if (!cg.hyperspace)
	{
		trap->FX_AddScheduledEffects(qfalse);
	}

	// add buffered sounds
	CG_PlayBufferedSounds();

	// finish up the rest of the refdef
	if (cg.testModelEntity.hModel)
	{
		CG_AddTestModel();
	}
	if (!cg.hyperspace)
	{
		CG_AddLocalEntities();
	}
	cg.refdef.time = cg.time;
	memcpy(cg.refdef.areamask, cg.snap->areamask, sizeof cg.refdef.areamask);

	// warning sounds when powerup is wearing off
	CG_PowerupTimerSounds();

	// if there are any entities flagged as sound trackers and attached to other entities, update their sound pos
	CG_UpdateSoundTrackers();

	if (gCGHasFallVector && cg.snap->ps.stats[STAT_HEALTH] > 0)
	{
		vec3_t lookAng = { 0 };

		VectorSubtract(cg.snap->ps.origin, cg.refdef.vieworg, lookAng);
		VectorNormalize(lookAng);
		vectoangles(lookAng, lookAng);

		VectorCopy(gCGFallVector, cg.refdef.vieworg);
		AnglesToAxis(lookAng, cg.refdef.viewaxis);
	}

	//This is done from the vieworg to get origin for non-attenuated sounds
	cstr = CG_ConfigString(CS_GLOBAL_AMBIENT_SET);

	if (cstr && cstr[0])
	{
		trap->S_UpdateAmbientSet(cstr, cg.refdef.vieworg);
	}

	// update audio positions
	trap->S_Respatialize(cg.snap->ps.clientNum, cg.refdef.vieworg, cg.refdef.viewaxis, inwater);

	// make sure the lagometerSample and frame timing isn't done twice when in stereo
	if (stereoView != STEREO_RIGHT)
	{
		cg.frametime = cg.time - cg.oldTime;
		if (cg.frametime < 0)
		{
			cg.frametime = 0;
		}
		cg.oldTime = cg.time;
		CG_AddLagometerFrameInfo();
	}
	if (timescale.value != cg_timescaleFadeEnd.value)
	{
		if (timescale.value < cg_timescaleFadeEnd.value)
		{
			timescale.value += cg_timescaleFadeSpeed.value * (float)cg.frametime / 1000;
			if (timescale.value > cg_timescaleFadeEnd.value)
				timescale.value = cg_timescaleFadeEnd.value;
		}
		else
		{
			timescale.value -= cg_timescaleFadeSpeed.value * (float)cg.frametime / 1000;
			if (timescale.value < cg_timescaleFadeEnd.value)
				timescale.value = cg_timescaleFadeEnd.value;
		}
		if (cg_timescaleFadeSpeed.value)
		{
			trap->Cvar_Set("timescale", va("%f", timescale.value));
		}
	}

	// actually issue the rendering calls
	CG_DrawActive(stereoView);

	CG_DrawAutoMap();

	if (cg_stats.integer)
	{
		trap->Print("cg.clientFrame:%i\n", cg.clientFrame);
	}
}

void CheckCameraLocation(vec3_t oldeye_origin)
{
	trace_t trace = { 0 };

	CG_Trace(&trace, oldeye_origin, cameramins, cameramaxs, cg.refdef.vieworg, cg.snap->ps.clientNum, MASK_CAMERACLIP);
	if (trace.fraction <= 1.0)
	{
		VectorCopy(trace.endpos, cg.refdef.vieworg);
	}
}