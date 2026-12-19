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

// this line must stay at top so the whole PCH thing works...
#include "cg_headers.h"
#include "q_profile.h"

#include "cg_media.h"
#include "FxScheduler.h"
#include "../game/wp_saber.h"
#include "../game/g_vehicles.h"
#include "cgame/cg_local.h"

// Cutscenes always use the normal camera (DH 2026-11-12, changelog 357): a scripted camera (in_camera), a misc_camera
// view or a script that locks the player. The saber lock, aiming and Force Grasp cameras switch off at once there, so a
// cutscene that starts half way through a saber lock is never seen through the saber lock camera.
extern bool in_camera;
extern qboolean player_locked;

static bool CG_InCutscene()
{
	if (in_camera || player_locked)
	{
		return true;
	}
	const int view_ent = cg.snap ? cg.snap->ps.viewEntity : 0;
	return view_ent > 0 && view_ent < ENTITYNUM_WORLD && g_entities[view_ent].classname
		&& !Q_stricmp("misc_camera", g_entities[view_ent].classname);
}

#define MASK_CAMERACLIP (MASK_SOLID)
constexpr auto CAMERA_SIZE = 4;

float cg_zoomFov;
extern qboolean CG_OnMovingPlat(const playerState_t* ps);
extern Vehicle_t* G_IsRidingVehicle(const gentity_t* pEnt);

extern int g_crosshairSameEntTime;
extern int g_crosshairEntNum;
extern cvar_t* g_vehicleModernControls;
extern cvar_t* g_speederTurnScale;
extern cvar_t* g_fighterTurnScale;

// (2026-12-14) The vehicle camera, the same in MP (cg_view.c). The vehicle's own camera (.veh cameraRange,
// cameraVertOffset, cameraPitchOffset, cameraHorzOffset) stays the base, and on top of it:
//  - cg_vehCamPreset 1: the player's camera preset - its range against the normal one (80 .. 90 = the vehicle's range),
//    its height, pitch and side offset against the normal camera's; 0 = the vehicle's camera alone
//  - cg_vehCamDistance (the "vehcam" command steps it): x the range, 0.5 .. 3
//  - for the pilot (every vehicle with a speed, any controls): the chase camera pulls back and widens its view with speed,
//    more in a boost, with a short kick when the speed jumps (a spring arm), a small shake in a boost and a lean into
//    the vehicle's bank. cg_vehCamFx x all of it (0 = a still camera), cg_vehCamShake, cg_vehCamRoll (part of the bank).
// Per type: x cameraRange further back at top speed, + at boost speed, + kick; then degrees wider the same way.
// Walkers: none (slow, no boost).
static constexpr float vehCamSpeederScales[6] = { 0.12f, 0.25f, 0.20f, 6.0f, 10.0f, 5.0f };
static constexpr float vehCamAnimalScales[6] = { 0.08f, 0.15f, 0.12f, 4.0f, 8.0f, 3.0f };
static constexpr float vehCamFighterScales[6] = { 0.10f, 0.25f, 0.20f, 4.0f, 10.0f, 5.0f };
constexpr float VEH_CAM_SPEED_EASE = 0.45f; // s: about how long the camera takes to follow a change of speed
constexpr float VEH_CAM_BOOST_EASE = 0.35f; // s: the same for the boost
constexpr float VEH_CAM_ROLL_EASE = 0.2f; // s: the same for the lean
static float vehCamSpeed = 0.0f, vehCamSpeedRate = 0.0f; // 0 .. 1: eased part of the top speed, and its rate (1/s)
static float vehCamBoost = 0.0f, vehCamBoostRate = 0.0f; // 0 .. 1: eased part of the way from top to boost speed
static float vehCamRoll = 0.0f, vehCamRollRate = 0.0f; // degrees: the eased lean
static int vehCamTime = 0;

// the vehicle the player rides, if it sets the camera (cameraOverride)
static const Vehicle_t* CG_VehCamRide()
{
	if (!g_entities[0].client)
	{
		return nullptr;
	}
	const Vehicle_t* p_veh = G_IsRidingVehicle(&g_entities[0]);
	if (!p_veh || !p_veh->m_pVehicleInfo || !p_veh->m_pVehicleInfo->cameraOverride || !p_veh->m_pParentEntity)
	{
		return nullptr;
	}
	return p_veh;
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
		return nullptr;
	}
}

// the speed effects' scales while the player pilots the vehicle, else none
static const float* CG_VehCamPilotScales()
{
	const Vehicle_t* p_veh = CG_VehCamRide();
	if (!p_veh || p_veh->m_pPilot != &g_entities[0])
	{
		return nullptr;
	}
	return CG_VehCamScales(p_veh->m_pVehicleInfo);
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

static void CG_VehCamUpdate()
{
	if (cg.time == vehCamTime)
	{
		return;
	}
	const float dt = vehCamTime && cg.time > vehCamTime ? (cg.time - vehCamTime) * 0.001f : 0.0f;
	vehCamTime = cg.time;
	const Vehicle_t* p_veh = CG_VehCamRide();
	float speed_frac = 0.0f, boost_frac = 0.0f, roll = 0.0f;
	if (p_veh)
	{
		const vehicleInfo_t* info = p_veh->m_pVehicleInfo;
		if (CG_VehCamPilotScales() && p_veh->m_pParentEntity->client)
		{
			const float speed = p_veh->m_pParentEntity->client->ps.speed;
			if (info->speedMax > 0.0f)
			{
				speed_frac = Com_Clamp(0.0f, 1.0f, speed / info->speedMax);
			}
			if (info->turboSpeed > info->speedMax)
			{
				boost_frac = Com_Clamp(0.0f, 1.0f, (speed - info->speedMax) / (info->turboSpeed - info->speedMax));
			}
		}
		// a part of the bank, by its sine: a ship on its side or upside down never turns the picture over
		roll = cg_vehCamRoll.value * RAD2DEG(sinf(DEG2RAD(cg_entities[p_veh->m_pParentEntity->s.number].lerpAngles[ROLL])));
	}
	if (dt > 0.0f && dt < 0.5f)
	{
		vehCamSpeed = CG_VehCamEase(vehCamSpeed, speed_frac, &vehCamSpeedRate, VEH_CAM_SPEED_EASE, dt);
		vehCamBoost = CG_VehCamEase(vehCamBoost, boost_frac, &vehCamBoostRate, VEH_CAM_BOOST_EASE, dt);
		vehCamRoll = CG_VehCamEase(vehCamRoll, roll, &vehCamRollRate, VEH_CAM_ROLL_EASE, dt);
	}
	else
	{
		vehCamSpeed = speed_frac;
		vehCamBoost = boost_frac;
		vehCamRoll = roll;
		vehCamSpeedRate = vehCamBoostRate = vehCamRollRate = 0.0f;
	}
}

// the kick: from the springs' rate, so a jump of speed (a boost) pulls the camera out a little further at first
static float CG_VehCamPunch()
{
	return Com_Clamp(-0.5f, 1.0f, (vehCamSpeedRate + vehCamBoostRate) * 0.5f);
}

static float CG_VehCamFxScale()
{
	return Com_Clamp(0.0f, 2.0f, cg_vehCamFx.value);
}

// how far the player's preset moves a vehicle's camera: by its range against a normal 80 (x 1 .. 3)
static float CG_VehCamSizeScale(const Vehicle_t* p_veh)
{
	return Com_Clamp(1.0f, 3.0f, p_veh->m_pVehicleInfo->cameraRange / 80.0f);
}

// x the vehicle's camera range: the player's preset and vehcam distance, the pilot's speed
static float CG_VehCamRangeScale()
{
	CG_VehCamUpdate();
	if (!CG_VehCamRide())
	{
		return 1.0f;
	}
	float scale = Com_Clamp(0.5f, 3.0f, cg_vehCamDistance.value);
	if (cg_vehCamPreset.integer)
	{
		// the preset's range against the normal one (80 .. 90 = x 1): Far 150 = x 1.36, Very Far 250 = x 1.85
		const float range = cg_thirdPersonRange.value;
		const float ratio = range > 90.0f ? range / 90.0f : range < 80.0f ? (range > 1.0f ? range / 80.0f : 0.0125f) : 1.0f;
		scale *= Com_Clamp(0.5f, 2.5f, powf(ratio, 0.6f));
	}
	const float* k = CG_VehCamPilotScales();
	if (k)
	{
		scale *= 1.0f + CG_VehCamFxScale() * (k[0] * vehCamSpeed + k[1] * vehCamBoost + k[2] * CG_VehCamPunch());
	}
	return scale;
}

// degrees wider for the pilot's speed
static float CG_VehCamFov()
{
	CG_VehCamUpdate();
	const float* k = CG_VehCamPilotScales();
	if (!k)
	{
		return 0.0f;
	}
	return CG_VehCamFxScale() * (k[3] * vehCamSpeed + k[4] * vehCamBoost + k[5] * CG_VehCamPunch());
}

// the player's preset on the vehicle camera's height, side offset and pitch (cg_vehCamPreset)
static float CG_VehCamVertAdd()
{
	const Vehicle_t* p_veh = CG_VehCamRide();
	if (!p_veh || !cg_vehCamPreset.integer)
	{
		return 0.0f;
	}
	return Com_Clamp(-80.0f, 80.0f, (cg_thirdPersonVertOffset.value - 16.0f) * CG_VehCamSizeScale(p_veh));
}

static float CG_VehCamHorzAdd()
{
	const Vehicle_t* p_veh = CG_VehCamRide();
	if (!p_veh || !cg_vehCamPreset.integer)
	{
		return 0.0f;
	}
	return Com_Clamp(-80.0f, 80.0f, cg_thirdPersonHorzOffset.value * CG_VehCamSizeScale(p_veh));
}

static float CG_VehCamPitchAdd()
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
	CG_VehCamUpdate();
	const float fx = CG_VehCamFxScale();
	if (!CG_VehCamRide() || fx <= 0.0f)
	{
		return;
	}
	angles[ROLL] += fx * vehCamRoll;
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
void CG_VehicleCam_f()
{
	static constexpr float steps[4] = { 1.0f, 1.35f, 1.75f, 0.8f };
	static const char* names[4] = { "normal", "far", "very far", "close" };
	float value;
	if (cgi_Argc() > 1)
	{
		value = Com_Clamp(0.5f, 3.0f, static_cast<float>(atof(CG_Argv(1))));
	}
	else
	{
		int nearest = 0;
		for (int i = 1; i < 4; i++)
		{
			if (fabsf(steps[i] - cg_vehCamDistance.value) < fabsf(steps[nearest] - cg_vehCamDistance.value))
			{
				nearest = i;
			}
		}
		value = steps[(nearest + 1) % 4];
	}
	const char* name = "custom";
	for (int i = 0; i < 4; i++)
	{
		if (fabsf(steps[i] - value) < 0.001f)
		{
			name = names[i];
		}
	}
	cgi_Cvar_Set("cg_vehCamDistance", va("%.2f", value));
	cgi_Cvar_Update(&cg_vehCamDistance); // (a second "vehcam" in the same frame steps on from here)
	CG_Printf("Vehicle camera: %s (x%.2f)\n", name, value);
	CG_CenterPrint(va("Vehicle camera: %s", name), static_cast<int>(SCREEN_HEIGHT * 0.3f));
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
Ghoul2 Insert Start
*/

/*
=================
CG_TestModel_f

Creates an entity in front of the current position, which
can then be moved around
=================
*/
void CG_TestG2Model_f()
{
	vec3_t angles{};

	memset(&cg.testModelEntity, 0, sizeof cg.testModelEntity);
	const auto ghoul2 = new CGhoul2Info_v;
	cg.testModelEntity.ghoul2 = ghoul2;
	if (cgi_Argc() < 2)
	{
		return;
	}

	Q_strncpyz(cg.testModelName, CG_Argv(1), MAX_QPATH);
	cg.testModelEntity.hModel = cgi_R_RegisterModel(cg.testModelName);

	cg.testModel = gi.G2API_InitGhoul2Model(*cg.testModelEntity.ghoul2, cg.testModelName, cg.testModelEntity.hModel,
		NULL_HANDLE, NULL_HANDLE, 0, 0);
	cg.testModelEntity.radius = 100.0f;

	if (cgi_Argc() == 3)
	{
		cg.testModelEntity.backlerp = atof(CG_Argv(2));
		cg.testModelEntity.frame = 1;
		cg.testModelEntity.oldframe = 0;
	}
	if (!cg.testModelEntity.hModel)
	{
		CG_Printf("Can't register model\n");
		return;
	}

	VectorMA(cg.refdef.vieworg, 100, cg.refdef.viewaxis[0], cg.testModelEntity.origin);

	angles[PITCH] = 0;
	angles[YAW] = 180 + cg.refdefViewAngles[1];
	angles[ROLL] = 0;

	AnglesToAxis(angles, cg.testModelEntity.axis);
}

void CG_ListModelSurfaces_f()
{
	CGhoul2Info_v& ghoul2 = *cg.testModelEntity.ghoul2;

	gi.G2API_ListSurfaces(&ghoul2[cg.testModel]);
}

void CG_ListModelBones_f()
{
	// test to see if we got enough args
	if (cgi_Argc() < 2)
	{
		return;
	}
	CGhoul2Info_v& ghoul2 = *cg.testModelEntity.ghoul2;

	gi.G2API_ListBones(&ghoul2[cg.testModel], atoi(CG_Argv(1)));
}

void CG_TestModelSurfaceOnOff_f()
{
	// test to see if we got enough args
	if (cgi_Argc() < 3)
	{
		return;
	}
	CGhoul2Info_v& ghoul2 = *cg.testModelEntity.ghoul2;

	gi.G2API_SetSurfaceOnOff(&ghoul2[cg.testModel], CG_Argv(1), atoi(CG_Argv(2)));
}

void CG_TestModelSetAnglespre_f()
{
	vec3_t angles{};

	if (cgi_Argc() < 3)
	{
		return;
	}
	CGhoul2Info_v& ghoul2 = *cg.testModelEntity.ghoul2;

	angles[0] = atof(CG_Argv(2));
	angles[1] = atof(CG_Argv(3));
	angles[2] = atof(CG_Argv(4));
	gi.G2API_SetBoneAngles(&ghoul2[cg.testModel], CG_Argv(1), angles, BONE_ANGLES_PREMULT, POSITIVE_X, POSITIVE_Z,
		POSITIVE_Y, nullptr, 0, 0);
}

void CG_TestModelSetAnglespost_f()
{
	vec3_t angles{};

	if (cgi_Argc() < 3)
	{
		return;
	}
	CGhoul2Info_v& ghoul2 = *cg.testModelEntity.ghoul2;

	angles[0] = atof(CG_Argv(2));
	angles[1] = atof(CG_Argv(3));
	angles[2] = atof(CG_Argv(4));
	gi.G2API_SetBoneAngles(&ghoul2[cg.testModel], CG_Argv(1), angles, BONE_ANGLES_POSTMULT, POSITIVE_X, POSITIVE_Z,
		POSITIVE_Y, nullptr, 0, 0);
}

void CG_TestModelAnimate_f()
{
	char boneName[100] = {};
	CGhoul2Info_v& ghoul2 = *cg.testModelEntity.ghoul2;

	strcpy(boneName, CG_Argv(1));
	gi.G2API_SetBoneAnim(&ghoul2[cg.testModel], boneName, atoi(CG_Argv(2)), atoi(CG_Argv(3)), BONE_ANIM_OVERRIDE_LOOP,
		atof(CG_Argv(4)), cg.time, -1, -1);
}

/*
Ghoul2 Insert End
*/

/*
=================
CG_TestModel_f

Creates an entity in front of the current position, which
can then be moved around
=================
*/
void CG_TestModel_f()
{
	vec3_t angles{};

	memset(&cg.testModelEntity, 0, sizeof cg.testModelEntity);
	if (cgi_Argc() < 2)
	{
		return;
	}

	Q_strncpyz(cg.testModelName, CG_Argv(1), MAX_QPATH);
	cg.testModelEntity.hModel = cgi_R_RegisterModel(cg.testModelName);

	if (cgi_Argc() == 3)
	{
		cg.testModelEntity.backlerp = atof(CG_Argv(2));
		cg.testModelEntity.frame = 1;
		cg.testModelEntity.oldframe = 0;
	}
	if (!cg.testModelEntity.hModel)
	{
		CG_Printf("Can't register model\n");
		return;
	}

	VectorMA(cg.refdef.vieworg, 100, cg.refdef.viewaxis[0], cg.testModelEntity.origin);

	angles[PITCH] = 0;
	angles[YAW] = 180 + cg.refdefViewAngles[1];
	angles[ROLL] = 0;

	AnglesToAxis(angles, cg.testModelEntity.axis);
}

void CG_TestModelNextFrame_f()
{
	cg.testModelEntity.frame++;
	CG_Printf("frame %i\n", cg.testModelEntity.frame);
}

void CG_TestModelPrevFrame_f()
{
	cg.testModelEntity.frame--;
	if (cg.testModelEntity.frame < 0)
	{
		cg.testModelEntity.frame = 0;
	}
	CG_Printf("frame %i\n", cg.testModelEntity.frame);
}

void CG_TestModelNextSkin_f()
{
	cg.testModelEntity.skinNum++;
	CG_Printf("skin %i\n", cg.testModelEntity.skinNum);
}

void CG_TestModelPrevSkin_f()
{
	cg.testModelEntity.skinNum--;
	if (cg.testModelEntity.skinNum < 0)
	{
		cg.testModelEntity.skinNum = 0;
	}
	CG_Printf("skin %i\n", cg.testModelEntity.skinNum);
}

static void CG_AddTestModel()
{
	cgi_R_AddRefEntityToScene(&cg.testModelEntity);
}

//============================================================================

/*
=================
CG_CalcVrect

Sets the coordinates of the rendered window
=================
*/
void CG_CalcVrect()
{
	constexpr int size = 100;

	cg.refdef.width = static_cast<double>(cgs.glconfig.vidWidth) * size * 0.01;
	cg.refdef.width &= ~1;

	cg.refdef.height = static_cast<double>(cgs.glconfig.vidHeight) * size * 0.01;
	cg.refdef.height &= ~1;

	cg.refdef.x = (static_cast<double>(cgs.glconfig.vidWidth) - cg.refdef.width) * 0.5;
	cg.refdef.y = (static_cast<double>(cgs.glconfig.vidHeight) - cg.refdef.height) * 0.5;
}

//==============================================================================
//==============================================================================
constexpr auto CAMERA_DAMP_INTERVAL = 50;

constexpr auto CAMERA_CROUCH_NUDGE = 6;

static vec3_t cameramins = { -CAMERA_SIZE, -CAMERA_SIZE, -CAMERA_SIZE };
static vec3_t cameramaxs = { CAMERA_SIZE, CAMERA_SIZE, CAMERA_SIZE };
vec3_t camerafwd, cameraup, camerahorizdir;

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
cg.refdefViewAngles
--at the start holds the client's view angles
--it is set to the final view angle of the camera at the end of the camera code.

===============
*/

/*
===============
CG_CalcIdealThirdPersonViewTarget

===============
*/
#define LONG_LEAP_CAMERA_RANGE	70.0f	// force long leap: this much further back
#define LONG_LEAP_CAMERA_DROP	16.0f	// and aimed this much lower (the body, not above the head)
#define LONG_LEAP_CAMERA_SPEED	4.0f	// easing in and out: 1 / 4 s

extern cvar_t* g_longLeapCinematic;

/*
===============
CG_LongLeapCameraBlend

0..1: how far the third person camera has eased into the force long leap view (the leap and its landing slide).
In the flying pose the body lies below the usual (head height) camera, so the camera moves back and aims lower.
As MP; off with g_longLeapCinematic 1 (SP's spinning slow motion camera instead).
===============
*/
static float CG_LongLeapCameraBlend()
{
	static float blend = 0.0f;
	static int lastTime = 0;
	const int anim = cg.predictedPlayerState.legsAnim;
	const qboolean leaping = static_cast<qboolean>(cg.renderingThirdPerson
		&& !(g_longLeapCinematic && g_longLeapCinematic->integer)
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

// (DH 2026-12-02) Third person: a step up moves the box at once and the camera's target with it. At normal speed nothing
// smoothed that (cg.stepChange is only fed while timescale is under 1; cg_smoothPlayerPos spreads a step over three
// or four frames). Up a flight of 16-unit steps the picture jolted with every step - and since the foot IK holds
// the figure's pelvis back at a step, the figure bobbed in the picture ("die Kamera shaked so beim Hochlaufen", DH).
// The part of a rise that no upward speed explains (on world ground) is taken off the camera's target and given
// back at 0.55 times his speed over the ground (at least 40 units a second); at most 32 units.
//   cg_thirdPersonStepSmooth 1 (0 = as before; +2 = a line per frame)
static vmCvar_t cg_thirdPersonStepSmooth;

static float CG_ThirdPersonStepHold()
{
	static qboolean registered = qfalse;
	static float hold = 0.0f, last_z = 0.0f;
	static int last_time = 0;
	if (!registered)
	{
		cgi_Cvar_Register(&cg_thirdPersonStepSmooth, "cg_thirdPersonStepSmooth", "1", CVAR_ARCHIVE);
		registered = qtrue;
	}
	if (cg.time == last_time)
	{
		return cg_thirdPersonStepSmooth.integer & 1 ? hold : 0.0f; // asked again in the same frame
	}
	cgi_Cvar_Update(&cg_thirdPersonStepSmooth);
	const playerState_t* ps = &cg.predictedPlayerState;
	const int dt = cg.time - last_time;
	float rise = 0.0f;
	if (!cg_thirdPersonStepSmooth.integer || last_time == 0 || dt <= 0 || dt > 200 || in_camera || ps->pm_type != PM_NORMAL)
	{
		hold = 0.0f;
	}
	else
	{
		const float seconds = static_cast<float>(dt) * 0.001f;
		rise = ps->origin[2] - last_z - ps->velocity[2] * seconds;
		if (ps->groundEntityNum == ENTITYNUM_WORLD && rise > 0.5f && rise < 24.0f)
		{
			hold += rise;
			if (hold > 32.0f)
			{
				hold = 32.0f;
			}
		}
		// given back at 0.55 times his speed over the ground (a flight of stairs half as high as long: the camera
		// climbs it evenly, with no lag left over), at least 40 units a second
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

static void CG_CalcIdealThirdPersonViewTarget()
{
	// Ensure snapshot exists before dereferencing.
	if (cg.snap == NULL)
	{
		return;
	}
	// Initialize IdealTarget
	const auto uses_view_entity = static_cast<qboolean>(cg.snap->ps.viewEntity && cg.snap->ps.viewEntity < ENTITYNUM_WORLD);
	VectorCopy(cg.refdef.vieworg, cameraFocusLoc);

	if (uses_view_entity)
	{
		const gentity_t* gent = &g_entities[cg.snap->ps.viewEntity];

		if (gent->client &&
			(gent->client->NPC_class == CLASS_GONK
				|| gent->client->NPC_class == CLASS_INTERROGATOR
				|| gent->client->NPC_class == CLASS_SENTRY
				|| gent->client->NPC_class == CLASS_PROBE
				|| gent->client->NPC_class == CLASS_MOUSE
				|| gent->client->NPC_class == CLASS_R2D2
				|| gent->client->NPC_class == CLASS_R5D2))
		{
			// Droids use a generic offset
			cameraFocusLoc[2] += 4;
			VectorCopy(cameraFocusLoc, cameraIdealTarget);
			return;
		}

		if (gent->client && (gent->client->ps.pm_flags & PMF_DUCKED && gent->client->ps.groundEntityNum != ENTITYNUM_NONE))
		{// if the player is crouched and on the ground, nudge the camera down a bit so it doesn't clip into the ground
			cameraFocusLoc[2] -= CAMERA_CROUCH_NUDGE * 4;
		}

		if (cg.snap
			&& cg.snap->ps.eFlags & EF_MEDITATING)
		{
			cameraFocusLoc[2] -= CAMERA_CROUCH_NUDGE * 4;
		}
	}

	// Add in the new viewheight
	cameraFocusLoc[2] += cg.predictedPlayerState.viewheight;
	if (uses_view_entity == qfalse)
	{
		cameraFocusLoc[2] -= CG_ThirdPersonStepHold(); // (DH) a step up comes into the picture smoothly
	}
	if (cg.snap
		&& cg.snap->ps.eFlags & EF_HELD_BY_SAND_CREATURE)
	{
		VectorCopy(cameraFocusLoc, cameraIdealTarget);
		cameraIdealTarget[2] += 192;
	}
	else if (cg.snap
		&& cg.snap->ps.eFlags & EF_HELD_BY_WAMPA)
	{
		VectorCopy(cameraFocusLoc, cameraIdealTarget);
		cameraIdealTarget[2] -= 48;
	}
	else if (cg.overrides.active & CG_OVERRIDE_3RD_PERSON_VOF)
	{
		// Add in a vertical offset from the viewpoint, which puts the actual target above the head, regardless of angle.
		VectorCopy(cameraFocusLoc, cameraIdealTarget);
		//(2026-12-14) + the player's camera preset in a vehicle (cg_vehCamPreset)
		cameraIdealTarget[2] += cg.overrides.thirdPersonVertOffset + CG_VehCamVertAdd();
	}
	else if (cg.renderingThirdPerson && cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING) && cg_saberLockCinematicCamera.integer && !CG_InCutscene())
	{
		VectorCopy(cameraFocusLoc, cameraIdealTarget);
		cameraIdealTarget[2] -= 15.5f;
	}
	else if (cg.renderingThirdPerson &&
		(cg.predictedPlayerState.communicatingflags & (1 << CF_AIMINGGUN)) &&
		cg_AimingCinematicCamera.integer)
	{
		vec3_t forward = {};
		AngleVectors(cg.refdefViewAngles, forward, NULL, NULL);

		// Shorter forward distance so we don't zoom into the back of the head
		VectorMA(cameraFocusLoc, 64.0f, forward, cameraIdealTarget);
	}
	else
	{
		// Add in a vertical offset from the viewpoint, which puts the actual target above the head, regardless of angle.
		VectorCopy(cameraFocusLoc, cameraIdealTarget);
		cameraIdealTarget[2] += cg_thirdPersonVertOffset.value - CG_LongLeapCameraBlend() * LONG_LEAP_CAMERA_DROP;
	}

	// Now, if the player is crouching, do a little special tweak.  The problem is that the player's head is way out of his bbox.
	if (cg.predictedPlayerState.pm_flags & PMF_DUCKED && cg.predictedPlayerState.groundEntityNum != ENTITYNUM_NONE)
	{ // if the player is crouched and on the ground, nudge the camera up a bit so it doesn't clip into the ground
		vec3_t nudgepos = {};
		trace_t trace;

		VectorCopy(cameraFocusLoc, nudgepos);

		nudgepos[2] += CAMERA_CROUCH_NUDGE;

		CG_Trace(&trace, cameraFocusLoc, cameramins, cameramaxs, nudgepos,
			uses_view_entity ? cg.snap->ps.viewEntity : cg.predictedPlayerState.clientNum,
			MASK_CAMERACLIP);

		if (trace.fraction < 1.0f)
		{
			VectorCopy(trace.endpos, cameraFocusLoc);
		}
		else
		{
			VectorCopy(nudgepos, cameraFocusLoc);
		}
	}

	// Now, if the player is crouching, do a little special tweak.  The problem is that the player's head is way out of his bbox.
	if (cg.snap
		&& cg.snap->ps.eFlags & EF_MEDITATING)
	{
		// Nudge to focus location up a tad.
		vec3_t nudgepos = {};
		trace_t trace;

		VectorCopy(cameraFocusLoc, nudgepos);
		nudgepos[2] += CAMERA_CROUCH_NUDGE;
		CG_Trace(&trace, cameraFocusLoc, cameramins, cameramaxs, nudgepos,
			uses_view_entity ? cg.snap->ps.viewEntity : cg.predictedPlayerState.clientNum, MASK_CAMERACLIP);
		if (trace.fraction < 1.0)
		{
			VectorCopy(trace.endpos, cameraFocusLoc);
		}
		else
		{
			VectorCopy(nudgepos, cameraFocusLoc);
		}
	}
}

/*
===============
CG_CalcIdealThirdPersonViewLocation

===============
*/
static void CG_CalcIdealThirdPersonViewLocation()
{
	// Ensure snapshot exists before dereferencing.
	if (cg.snap == NULL)
	{
		return;
	}
	const qboolean doing_dash_action = cg.predictedPlayerState.communicatingflags & 1 << CF_DASHING ? qtrue : qfalse;

	// Override: explicit range
	if (cg.overrides.active & CG_OVERRIDE_3RD_PERSON_RNG)
	{
		//(2026-12-14) a vehicle: x the player's preset and vehcam distance, the pilot's chase camera pulls back with speed
		VectorMA(cameraIdealTarget, -cg.overrides.thirdPersonRange * CG_VehCamRangeScale(), camerafwd, cameraIdealLoc);
	}
	// Held by rancor
	else if ((cg.snap->ps.eFlags & EF_HELD_BY_RANCOR) &&
		cg_entities[cg.snap->ps.clientNum].gent &&
		cg_entities[cg.snap->ps.clientNum].gent->activator)
	{
		VectorMA(cameraIdealTarget,
			-180.0f * cg_entities[cg.snap->ps.clientNum].gent->activator->s.modelScale[0],
			camerafwd,
			cameraIdealLoc);
	}
	// Held by wampa
	else if ((cg.snap->ps.eFlags & EF_HELD_BY_WAMPA) &&
		cg_entities[cg.snap->ps.clientNum].gent &&
		cg_entities[cg.snap->ps.clientNum].gent->activator &&
		cg_entities[cg.snap->ps.clientNum].gent->activator->inuse)
	{
		VectorMA(cameraIdealTarget,
			-120.0f * cg_entities[cg.snap->ps.clientNum].gent->activator->s.modelScale[0],
			camerafwd,
			cameraIdealLoc);
	}
	// Held by sand creature
	else if ((cg.snap->ps.eFlags & EF_HELD_BY_SAND_CREATURE) &&
		cg_entities[cg.snap->ps.clientNum].gent &&
		cg_entities[cg.snap->ps.clientNum].gent->activator)
	{
		const int sandEnt =
			cg_entities[cg.snap->ps.clientNum].gent->activator->s.number;

		VectorMA(cg_entities[sandEnt].lerpOrigin,
			-180.0f,
			camerafwd,
			cameraIdealLoc);
	}
	else
	{
		VectorMA(cameraIdealTarget, -(cg_thirdPersonRange.value + CG_LongLeapCameraBlend() * LONG_LEAP_CAMERA_RANGE), camerafwd, cameraIdealLoc);
	}

	// Force speed camera modulation
	if (doing_dash_action == qfalse &&
		cg.renderingThirdPerson &&
		(cg.snap->ps.forcePowersActive & (1 << FP_SPEED)) &&
		player->client->ps.forcePowerDuration[FP_SPEED])
	{
		const float time_left =
			player->client->ps.forcePowerDuration[FP_SPEED] - cg.time;

		const float length =
			FORCE_SPEED_DURATION_FORCE_LEVEL_3 *
			forceSpeedValue[player->client->ps.forcePowerLevel[FP_SPEED]];

		const float amt =
			forceSpeedRangeMod[player->client->ps.forcePowerLevel[FP_SPEED]];

		if (time_left < 500.0f)
		{
			// Start going back
			VectorMA(cameraIdealLoc, (time_left / 500.0f) * amt, camerafwd, cameraIdealLoc);
		}
		else if ((length - time_left) < 1000.0f)
		{
			// Start zooming in
			VectorMA(cameraIdealLoc, ((length - time_left) / 1000.0f) * amt, camerafwd, cameraIdealLoc);
		}
		else
		{
			VectorMA(cameraIdealLoc, amt, camerafwd, cameraIdealLoc);
		}
	}
}

static void CG_ResetThirdPersonViewDamp()
{
	trace_t trace;

	// Cap the pitch within reasonable limits
	if (cameraFocusAngles[PITCH] > 89.0)
	{
		cameraFocusAngles[PITCH] = 89.0;
	}
	else if (cameraFocusAngles[PITCH] < -89.0)
	{
		cameraFocusAngles[PITCH] = -89.0;
	}

	AngleVectors(cameraFocusAngles, camerafwd, nullptr, cameraup);

	// Set the cameraIdealTarget
	CG_CalcIdealThirdPersonViewTarget();

	// Set the cameraIdealLoc
	CG_CalcIdealThirdPersonViewLocation();

	// Now, we just set everything to the new positions.
	VectorCopy(cameraIdealLoc, cameraCurLoc);
	VectorCopy(cameraIdealTarget, cameraCurTarget);

	// First thing we do is trace from the first person viewpoint out to the new target location.
	CG_Trace(&trace, cameraFocusLoc, cameramins, cameramaxs, cameraCurTarget, cg.predictedPlayerState.clientNum,
		MASK_CAMERACLIP);
	if (trace.fraction <= 1.0)
	{
		VectorCopy(trace.endpos, cameraCurTarget);
	}

	// Now we trace from the new target location to the new view location, to make sure there is nothing in the way.
	CG_Trace(&trace, cameraCurTarget, cameramins, cameramaxs, cameraCurLoc, cg.predictedPlayerState.clientNum,
		MASK_CAMERACLIP);
	if (trace.fraction <= 1.0)
	{
		VectorCopy(trace.endpos, cameraCurLoc);
	}

	cameraLastFrame = cg.time;
	cameraLastYaw = cameraFocusAngles[YAW];
	cameraStiffFactor = 0.0f;
}

// This is called every frame.
static void CG_UpdateThirdPersonTargetDamp()
{
	trace_t trace;

	// Set the cameraIdealTarget
	// Automatically get the ideal target, to avoid jittering.
	CG_CalcIdealThirdPersonViewTarget();

	const playerState_t* veh_ps = CG_MyVehiclePS(); // hyperspace time is on the vehicle (MP: predictedVehicleState)
	if (veh_ps && veh_ps->hyperSpaceTime
		&& cg.time - veh_ps->hyperSpaceTime < HYPERSPACE_TIME)
	{
		//hyperspacing, no damp
		VectorCopy(cameraIdealTarget, cameraCurTarget);
	}
	else if (CG_OnMovingPlat(&cg.snap->ps))
	{
		//if moving on a plat, camera is *tight*
		VectorCopy(cameraIdealTarget, cameraCurTarget);
	}
	else if (cg.thisFrameTeleport || cg.predictedPlayerState.m_iVehicleNum)
	{
		// No damping.
		VectorCopy(cameraIdealTarget, cameraCurTarget);
	}
	else if (cg.overrides.active & CG_OVERRIDE_3RD_PERSON_TDP)
	{
		if (cg.overrides.thirdPersonTargetDamp >= 1.0)
		{
			// No damping.
			VectorCopy(cameraIdealTarget, cameraCurTarget);
		}
		else
		{
			float ratio = 0.0f;
			vec3_t targetdiff = {};
			// Calculate the difference from the current position to the new one.
			VectorSubtract(cameraIdealTarget, cameraCurTarget, targetdiff);

			// Now we calculate how much of the difference we cover in the time allotted.
			// The equation is (Damp)^(time)
			const float dampfactor = 1.0 - cg.overrides.thirdPersonTargetDamp;
			// We must exponent the amount LEFT rather than the amount bled off
			const float dtime = static_cast<float>(cg.time - cameraLastFrame) * (1.0 / cg_timescale.value) * (1.0 /
				static_cast<float>(CAMERA_DAMP_INTERVAL)); // Our dampfactor is geared towards a time interval equal to "1".
			if (cg_smoothCamera.integer)
				ratio = powf(dampfactor, dtime);
			else
				ratio = Q_powf(dampfactor, dtime);

			// This value is how much distance is "left" from the ideal.
			VectorMA(cameraIdealTarget, -ratio, targetdiff, cameraCurTarget);
		}
	}
	else if (cg_thirdPersonTargetDamp.value >= 1.0)
	{
		// No damping.
		VectorCopy(cameraIdealTarget, cameraCurTarget);
	}
	else if (cg_thirdPersonTargetDamp.value >= 0.0)
	{
		float ratio = 0.0f;
		vec3_t targetdiff = {};
		// Calculate the difference from the current position to the new one.
		VectorSubtract(cameraIdealTarget, cameraCurTarget, targetdiff);

		// Now we calculate how much of the difference we cover in the time allotted.
		// The equation is (Damp)^(time)
		const float dampfactor = 1.0 - cg_thirdPersonTargetDamp.value;
		// We must exponent the amount LEFT rather than the amount bled off
		const float dtime = static_cast<float>(cg.time - cameraLastFrame) * (1.0 / cg_timescale.value) * (1.0 /
			static_cast<float>(CAMERA_DAMP_INTERVAL)); // Our dampfactor is geared towards a time interval equal to "1".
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
	if (cg.snap
		&& cg.snap->ps.eFlags & EF_HELD_BY_SAND_CREATURE
		&& cg_entities[cg.snap->ps.clientNum].gent->activator)
	{
		//if being held by a sand creature, trace from his actual origin, since we could be underground or otherwise in solid once he eats us
		CG_Trace(&trace, cg_entities[cg_entities[cg.snap->ps.clientNum].gent->activator->s.number].lerpOrigin,
			cameramins, cameramaxs, cameraCurTarget, cg.predictedPlayerState.clientNum, MASK_CAMERACLIP);
	}
	else
	{
		CG_Trace(&trace, cameraFocusLoc, cameramins, cameramaxs, cameraCurTarget, cg.predictedPlayerState.clientNum,
			MASK_CAMERACLIP);
	}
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
static int camWaterAdjust = 0;

static void CG_UpdateThirdPersonCameraDamp()
{
	trace_t trace;

	// Set the cameraIdealLoc
	CG_CalcIdealThirdPersonViewLocation();
	// kjk Q-0016: back off from the aim point as it is (under a low ceiling), not from where it would be
	// with nothing in the way, so the camera stays behind the player instead of being pulled into the back.
	VectorAdd(cameraIdealLoc, cameraTargetClip, cameraIdealLoc);

	// First thing we do is calculate the appropriate damping factor for the camera.
	float dampfactor = 0.0f;

	const playerState_t* veh_ps = CG_MyVehiclePS(); // hyperspace time is on the vehicle (MP: predictedVehicleState)
	if (veh_ps && veh_ps->hyperSpaceTime
		&& cg.time - veh_ps->hyperSpaceTime < HYPERSPACE_TIME)
	{
		//hyperspacing - don't damp camera
		dampfactor = 1.0f;
	}
	else if (cg.predictedPlayerState.m_iVehicleNum)
	{
		//in a vehicle the camera does not lag behind, as in MP (it fell back as far again as its range in a turbo)
		dampfactor = 1.0f;
	}
	else if (CG_OnMovingPlat(&cg.snap->ps))
	{
		//if moving on a plat, camera is *tight*
		dampfactor = 1.0f;
	}
	else if (cg.overrides.active & CG_OVERRIDE_3RD_PERSON_CDP)
	{
		if (cg.overrides.thirdPersonCameraDamp != 0.0f)
		{
			// Note that the camera pitch has already been capped off to 89.
			float pitch = Q_fabs(cameraFocusAngles[PITCH]);

			// The higher the pitch, the larger the factor, so as you look up, it damps a lot less.
			pitch /= 115.0f;
			dampfactor = (1.0 - cg.overrides.thirdPersonCameraDamp) * (pitch * pitch);

			dampfactor += cg.overrides.thirdPersonCameraDamp;
		}
	}
	else if (cg_thirdPersonCameraDamp.value != 0.0f)
	{
		// Note that the camera pitch has already been capped off to 89.
		float pitch = Q_fabs(cameraFocusAngles[PITCH]);

		// The higher the pitch, the larger the factor, so as you look up, it damps a lot less.
		pitch /= 115.0f;
		dampfactor = (1.0 - cg_thirdPersonCameraDamp.value) * (pitch * pitch);

		dampfactor += cg_thirdPersonCameraDamp.value;

		// Now we also multiply in the stiff factor, so that faster yaw changes are stiffer.
		if (cameraStiffFactor > 0.0f)
		{
			// The cameraStiffFactor is how much of the remaining damp below 1 should be shaved off, i.e. approach 1 as stiffening increases.
			dampfactor += (1.0 - dampfactor) * cameraStiffFactor;
		}
	}

	if (dampfactor >= 1.0)
	{
		// No damping.
		VectorCopy(cameraIdealLoc, cameraCurLoc);
	}
	else if (dampfactor >= 0.0)
	{
		float ratio = 0.0f;
		vec3_t locdiff = {};
		// Calculate the difference from the current position to the new one.
		VectorSubtract(cameraIdealLoc, cameraCurLoc, locdiff);

		// Now we calculate how much of the difference we cover in the time allotted.
		// The equation is (Damp)^(time)
		dampfactor = 1.0 - dampfactor; // We must exponent the amount LEFT rather than the amount bled off

		const float dtime = static_cast<float>(cg.time - cameraLastFrame) * (1.0 / cg_timescale.value) * (1.0 /
			static_cast<float>(CAMERA_DAMP_INTERVAL)); // Our dampfactor is geared towards a time interval equal to "1".

		if (cg_smoothCamera.integer)
			ratio = powf(dampfactor, dtime);
		else
			ratio = Q_powf(dampfactor, dtime);

		// This value is how much distance is "left" from the ideal.
		VectorMA(cameraIdealLoc, -ratio, locdiff, cameraCurLoc);
		/////////////////////////////////////////////////////////////////////////////////////////////////////////
	}

	// Now we trace from the first person viewpoint to the new view location, to make sure there is nothing in the way between the user and the camera...
	//	CG_Trace(&trace, cameraFocusLoc, cameramins, cameramaxs, cameraCurLoc, cg.predictedPlayerState.clientNum, MASK_CAMERACLIP);
	// (OLD) Now we trace from the new target location to the new view location, to make sure there is nothing in the way.
	if (cg.snap
		&& cg.snap->ps.eFlags & EF_HELD_BY_SAND_CREATURE
		&& cg_entities[cg.snap->ps.clientNum].gent->activator)
	{
		//if being held by a sand creature, trace from his actual origin, since we could be underground or otherwise in solid once he eats us
		CG_Trace(&trace, cg_entities[cg_entities[cg.snap->ps.clientNum].gent->activator->s.number].lerpOrigin,
			cameramins, cameramaxs, cameraCurLoc, cg.predictedPlayerState.clientNum, MASK_CAMERACLIP);
	}
	else
	{
		CG_Trace(&trace, cameraCurTarget, cameramins, cameramaxs, cameraCurLoc, cg.predictedPlayerState.clientNum,
			MASK_CAMERACLIP);
	}
	if (trace.fraction < 1.0f)
	{
		VectorCopy(trace.endpos, cameraCurLoc);
	}

	// Note that previously there was an upper limit to the number of physics traces that are done through the world
	// for the sake of camera collision, since it wasn't calced per frame.  Now it is calculated every frame.
	// This has the benefit that the camera is a lot smoother now (before it lerped between tested points),
	// however two full volume traces each frame is a bit scary to think about.
}

// Cinematic camera blends (from MovieDuels): the gunner aim camera (CF_AIMINGGUN) and the saber lock camera
// (CF_SABERLOCKING). Each blend goes from 0 = normal third-person camera to 1 = cinematic camera over
// CAMERA_BLEND_MS (eased in and out) instead of switching in one frame. The camera values are written into
// cg.overrides; the overrides that were there before (the game's own, e.g. a vehicle camera) are kept aside,
// used as the normal values, and put back when both blends are back at 0.
extern vmCvar_t cg_thirdPersonAlpha;
static constexpr float CAMERA_BLEND_MS = 250.0f;
static constexpr int CAMERA_BLEND_OVERRIDES = CG_OVERRIDE_3RD_PERSON_ANG | CG_OVERRIDE_3RD_PERSON_APH |
CG_OVERRIDE_3RD_PERSON_POF | CG_OVERRIDE_3RD_PERSON_HOF | CG_OVERRIDE_3RD_PERSON_VOF | CG_OVERRIDE_3RD_PERSON_CDP |
CG_OVERRIDE_3RD_PERSON_TDP | CG_OVERRIDE_3RD_PERSON_RNG | CG_OVERRIDE_FOV;

struct cameraBlendField_t
{
	int bit;
	float overrides_t::* field;
	const vmCvar_t* normal; // value without an override (nullptr: a damping, switched off during the blends)
	float aim; // aiming camera
	float lock; // saber lock camera
	bool lockSets; // false: the saber lock camera keeps this value
	float grasp; // Force Grasp camera (Jace 2026-11-05): pulled back, normal FOV, so the player and the held are seen
	bool graspSets; // false: the Force Grasp camera keeps this value
};

static const cameraBlendField_t cameraBlendFields[] =
{
	{ CG_OVERRIDE_3RD_PERSON_ANG, &overrides_t::thirdPersonAngle, &cg_thirdPersonAngle, 0.0f, 40.5f, true, 25.0f, true },
	{ CG_OVERRIDE_3RD_PERSON_APH, &overrides_t::thirdPersonAlpha, &cg_thirdPersonAlpha, 1.0f, 1.0f, false, 1.0f, false },
	{ CG_OVERRIDE_3RD_PERSON_POF, &overrides_t::thirdPersonPitchOffset, &cg_thirdPersonPitchOffset, 0.0f, -11.25f, true, 0.0f, false },
	{ CG_OVERRIDE_3RD_PERSON_HOF, &overrides_t::thirdPersonHorzOffset, &cg_thirdPersonHorzOffset, -20.0f, -12.5f, true, -10.0f, true },
	{ CG_OVERRIDE_3RD_PERSON_VOF, &overrides_t::thirdPersonVertOffset, &cg_thirdPersonVertOffset, 4.0f, -15.5f, true, 12.0f, true },
	// No damping during the whole blend: the blend already eases the camera. Blending the damping
	// too made the camera trail behind and then snap into place when it reached 1.
	{ CG_OVERRIDE_3RD_PERSON_CDP, &overrides_t::thirdPersonCameraDamp, nullptr, 1.0f, 1.0f, true, 1.0f, true },
	{ CG_OVERRIDE_3RD_PERSON_TDP, &overrides_t::thirdPersonTargetDamp, nullptr, 1.0f, 1.0f, true, 1.0f, true },
	{ CG_OVERRIDE_3RD_PERSON_RNG, &overrides_t::thirdPersonRange, &cg_thirdPersonRange, 50.0f, 82.5f, true, 140.0f, true },
	{ CG_OVERRIDE_FOV, &overrides_t::fov, &cg_fov, 60.0f, 40.5f, true, 0.0f, false },
};

static constexpr float AIM_CAMERA_SHOULDER = 24.0f; // right-shoulder shift of a normal-sized model (cg_aimShoulder 1)

// The aiming camera's sideways offset (viewaxis[1] points left, so negative = over the right shoulder):
// cg_aimShoulder x AIM_CAMERA_SHOULDER, scaled by the player's size (bbox half width and height against the default
// player bbox, model scale) so a big model gets a bigger shift. cg_aimShoulder 0 = the old centred camera.
static float CG_AimShoulderOffset(const float normal)
{
	if (cg_aimShoulder.value <= 0.0f)
	{
		return normal;
	}
	float scale = 1.0f;
	const gentity_t* player = cg.snap ? &g_entities[cg.snap->ps.clientNum] : nullptr;
	if (player && player->client && DEFAULT_MAXS_0 > 0.0f)
	{
		// the largest of: width and height against the default player bbox, model scale
		scale = Q_max(player->maxs[0] / DEFAULT_MAXS_0, player->maxs[2] / static_cast<float>(DEFAULT_MAXS_2));
		if (player->s.modelScale[2] > scale)
		{
			scale = player->s.modelScale[2];
		}
	}
	scale = Q_min(3.0f, Q_max(0.5f, scale));
	return normal - AIM_CAMERA_SHOULDER * cg_aimShoulder.value * scale;
}

static float cg_aimBlend = 0.0f;
static float cg_saberLockBlend = 0.0f;
static float cg_graspBlend = 0.0f;
static int cg_cameraBlendLastTime = 0;
static bool cg_cameraBlendOwned = false; // the blends have written into cg.overrides
static overrides_t cg_cameraBlendSaved; // the overrides without the blends
static overrides_t cg_cameraBlendWritten; // what the blends wrote last frame

static float CG_StepCameraBlend(float blend, const bool wanted, const float step)
{
	blend = wanted ? Q_min(1.0f, blend + step) : Q_max(0.0f, blend - step);
	if (wanted && blend <= 0.0f)
	{
		blend = 0.001f; // start blending on the first frame
	}
	return blend;
}

static float CG_CameraBlendEase(const float blend)
{
	return blend * blend * (3.0f - 2.0f * blend); // smoothstep: eases in and out
}

static float CG_CameraBlendLerp(const float normal, const float cinematic, const float s)
{
	return normal + (cinematic - normal) * s;
}

static bool CG_SaberLockCamera()
{
	if (CG_InCutscene())
	{
		return false; // a cutscene: normal camera, even if the saber lock is still running
	}
	if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING))
	{
		return true;
	}
	// an NPC the player controls has the lock in its own playerState
	const int view_ent = cg.snap ? cg.snap->ps.viewEntity : 0;
	return view_ent > 0 && view_ent < ENTITYNUM_WORLD && g_entities[view_ent].client
		&& g_entities[view_ent].client->ps.communicatingflags & (1 << CF_SABERLOCKING);
}

// the Force Grasp camera: while the player (or an NPC he controls) holds someone with Force Grasp (Jace 2026-11-05)
static bool CG_GraspCamera()
{
	if (CG_SaberLockCamera())
	{
		return false;
	}
	if (cg.predictedPlayerState.forcePowersActive & (1 << FP_GRASP))
	{
		return true;
	}
	const int view_ent = cg.snap ? cg.snap->ps.viewEntity : 0;
	return view_ent > 0 && view_ent < ENTITYNUM_WORLD && g_entities[view_ent].client
		&& g_entities[view_ent].client->ps.forcePowersActive & (1 << FP_GRASP);
}

// Whatever the game changed in the overrides since the blends last wrote them is what it wants without the blends.
static void CG_CameraBlendTakeGameChanges()
{
	for (const cameraBlendField_t& f : cameraBlendFields)
	{
		if ((cg.overrides.active ^ cg_cameraBlendWritten.active) & f.bit
			|| cg.overrides.*f.field != cg_cameraBlendWritten.*f.field)
		{
			cg_cameraBlendSaved.active = (cg_cameraBlendSaved.active & ~f.bit) | (cg.overrides.active & f.bit);
			cg_cameraBlendSaved.*f.field = cg.overrides.*f.field;
		}
	}
}

static void CG_UpdateCameraBlends()
{
	// clamp the step so a time jump (map or save load) doesn't skip the blend
	int msec = cg.time - cg_cameraBlendLastTime;
	if (msec < 0 || msec > 100)
	{
		msec = 0;
	}
	cg_cameraBlendLastTime = cg.time;
	const float step = msec / CAMERA_BLEND_MS;
	const bool can_blend = cg.predictedPlayerState.stats[STAT_HEALTH] > 0 && !cg.predictedPlayerState.m_iVehicleNum;

	if (!cg.renderingThirdPerson || !cg_AimingCinematicCamera.integer)
	{
		cg_aimBlend = 0.0f; // first person or camera option off: no blending
	}
	else
	{
		cg_aimBlend = CG_StepCameraBlend(cg_aimBlend,
			can_blend && cg.predictedPlayerState.communicatingflags & (1 << CF_AIMINGGUN), step);
	}

	if (!cg_saberLockCinematicCamera.integer)
	{
		cg_saberLockBlend = 0.0f;
	}
	else
	{
		cg_saberLockBlend = CG_StepCameraBlend(cg_saberLockBlend, can_blend && CG_SaberLockCamera(), step);
	}

	// Force Grasp camera (same option as the saber lock camera)
	if (!cg_saberLockCinematicCamera.integer)
	{
		cg_graspBlend = 0.0f;
	}
	else
	{
		cg_graspBlend = CG_StepCameraBlend(cg_graspBlend, can_blend && CG_GraspCamera(), step);
	}

	if (CG_InCutscene())
	{
		// a cutscene: straight back to the normal camera, no blend out (changelog 357)
		cg_aimBlend = 0.0f;
		cg_saberLockBlend = 0.0f;
		cg_graspBlend = 0.0f;
	}

	if (cg_aimBlend <= 0.0f && cg_saberLockBlend <= 0.0f && cg_graspBlend <= 0.0f)
	{
		if (cg_cameraBlendOwned)
		{
			// back to normal: put the overrides back as they were without the blends
			CG_CameraBlendTakeGameChanges();
			for (const cameraBlendField_t& f : cameraBlendFields)
			{
				cg.overrides.*f.field = cg_cameraBlendSaved.*f.field;
			}
			cg.overrides.active = (cg.overrides.active & ~CAMERA_BLEND_OVERRIDES) | (cg_cameraBlendSaved.active & CAMERA_BLEND_OVERRIDES);
			cg_cameraBlendOwned = false;
		}
		return;
	}

	if (!cg_cameraBlendOwned)
	{
		cg_cameraBlendSaved = cg.overrides;
		cg_cameraBlendOwned = true;
	}
	else
	{
		CG_CameraBlendTakeGameChanges();
	}

	// each value goes from the normal setting (0) to the aiming setting and then to the saber lock setting
	const float aim = CG_CameraBlendEase(cg_aimBlend);
	const float lock = CG_CameraBlendEase(cg_saberLockBlend);
	const float grasp = CG_CameraBlendEase(cg_graspBlend);
	for (const cameraBlendField_t& f : cameraBlendFields)
	{
		if (f.normal == nullptr)
		{
			cg.overrides.*f.field = f.aim;
		}
		else
		{
			float value = cg_cameraBlendSaved.active & f.bit ? cg_cameraBlendSaved.*f.field : f.normal->value;
			// the side shift: over the right shoulder, sized to the model (cg_aimShoulder), from cg_aimCamHorzOffset, not the
			// preset's cg_thirdPersonHorzOffset, so the aiming camera is the same on every camera preset (DH 2026-11-04)
			const float aim_value = f.bit == CG_OVERRIDE_3RD_PERSON_HOF ? CG_AimShoulderOffset(cg_aimCamHorzOffset.value) : f.aim;
			value = CG_CameraBlendLerp(value, aim_value, aim);
			if (f.lockSets)
			{
				value = CG_CameraBlendLerp(value, f.lock, lock);
			}
			if (f.graspSets)
			{
				value = CG_CameraBlendLerp(value, f.grasp, grasp);
			}
			cg.overrides.*f.field = value;
		}
	}
	cg.overrides.active |= CAMERA_BLEND_OVERRIDES;
	cg_cameraBlendWritten = cg.overrides;
}

/*
===============
CG_OffsetThirdPersonView

===============
*/
extern qboolean MatrixMode;

#define MEDITATE_CAMERA_RETURN	6.0f	// after meditating the camera swings back behind the player in about 1 / 6 s

/*
===============
CG_MeditateCameraOrbit

While meditating (the meditate anims, not their ends) the mouse orbits the third person camera around the player:
the game holds the view angles there (PM_LockAngles, the body keeps facing), so the orbit is the mouse movement since
the meditation began, read from the user commands. Afterwards the camera swings back behind the player. (As MP.)
===============
*/
extern qboolean CG_PlayerMeditating();

static void CG_MeditateCameraOrbit(float* yaw, float* pitch)
{
	static qboolean active = qfalse;
	static short startYaw, startPitch;
	static float orbitYaw = 0.0f, orbitPitch = 0.0f;
	static int lastTime = 0;
	// the game's meditate state (as CG_CheckModifyUCmd, cg_predict.cpp, which stops resetting the mouse input to the
	// held view at the same frame), not the snapshot's: else the camera snapped back when meditating ended
	const qboolean meditating = static_cast<qboolean>(cg.renderingThirdPerson && CG_PlayerMeditating());
	usercmd_t cmd = {};

	cgi_GetUserCmd(cgi_GetCurrentCmdNumber(), &cmd);

	if (meditating)
	{
		if (!active)
		{
			active = qtrue;
			startYaw = static_cast<short>(cmd.angles[YAW] - ANGLE2SHORT(orbitYaw));
			startPitch = static_cast<short>(cmd.angles[PITCH] - ANGLE2SHORT(orbitPitch));
		}
		orbitYaw = SHORT2ANGLE(static_cast<short>(cmd.angles[YAW] - startYaw));
		orbitPitch = SHORT2ANGLE(static_cast<short>(cmd.angles[PITCH] - startPitch));
		// keep the camera between below the chin and above the head
		if (orbitPitch + cg.predictedPlayerState.viewangles[PITCH] > 70.0f)
		{
			orbitPitch = 70.0f - cg.predictedPlayerState.viewangles[PITCH];
			startPitch = static_cast<short>(cmd.angles[PITCH] - ANGLE2SHORT(orbitPitch));
		}
		else if (orbitPitch + cg.predictedPlayerState.viewangles[PITCH] < -60.0f)
		{
			orbitPitch = -60.0f - cg.predictedPlayerState.viewangles[PITCH];
			startPitch = static_cast<short>(cmd.angles[PITCH] - ANGLE2SHORT(orbitPitch));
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

static void CG_OffsetThirdPersonView()
{
	// Ensure snapshot exists before dereferencing.
	if (cg.snap == NULL)
	{
		return;
	}

	vec3_t diff = {};

	CG_UpdateCameraBlends();

	camWaterAdjust = 0;
	cameraStiffFactor = 0.0f;

	// Set camera viewing direction.
	VectorCopy(cg.refdefViewAngles, cameraFocusAngles);

	// Held by rancor
	if ((cg.snap->ps.eFlags & EF_HELD_BY_RANCOR) &&
		cg_entities[cg.snap->ps.clientNum].gent &&
		cg_entities[cg.snap->ps.clientNum].gent->activator)
	{
		const centity_t* monster =
			&cg_entities[cg_entities[cg.snap->ps.clientNum].gent->activator->s.number];

		VectorSet(cameraFocusAngles,
			0,
			AngleNormalize180(monster->lerpAngles[YAW] + 180),
			0);
	}
	// Held by sand creature
	else if ((cg.snap->ps.eFlags & EF_HELD_BY_SAND_CREATURE) &&
		cg_entities[cg.snap->ps.clientNum].gent &&
		cg_entities[cg.snap->ps.clientNum].gent->activator)
	{
		const centity_t* monster =
			&cg_entities[cg_entities[cg.snap->ps.clientNum].gent->activator->s.number];

		VectorSet(cameraFocusAngles,
			0,
			AngleNormalize180(monster->lerpAngles[YAW] + 180),
			0);

		cameraFocusAngles[PITCH] = 0.0f;
	}
	// Riding vehicle
	else if (G_IsRidingVehicle(&g_entities[0]))
	{
		cameraFocusAngles[YAW] =
			cg_entities[g_entities[0].owner->s.number].lerpAngles[YAW];

		if (!(cg.snap->ps.eFlags & EF_NODRAW))
		{
			//(2026-12-14) open vehicle: follow the interpolated view yaw rather than the vehicle's turning lag
			cameraFocusAngles[YAW] = cg.predictedPlayerState.viewangles[YAW];
		}
		if (cg.overrides.active & CG_OVERRIDE_3RD_PERSON_ANG)
		{
			cameraFocusAngles[YAW] += cg.overrides.thirdPersonAngle;
		}
		else
		{
			cameraFocusAngles[YAW] += cg_thirdPersonAngle.value;
		}
		if (cg.overrides.active & CG_OVERRIDE_3RD_PERSON_POF)
		{
			cameraFocusAngles[PITCH] += cg.overrides.thirdPersonPitchOffset;
		}
		cameraFocusAngles[PITCH] += CG_VehCamPitchAdd();
	}
	// Dead
	else if (cg.predictedPlayerState.stats[STAT_HEALTH] <= 0)
	{
		if (MatrixMode)
		{
			if (cg.overrides.active & CG_OVERRIDE_3RD_PERSON_ANG)
			{
				cameraFocusAngles[YAW] += cg.overrides.thirdPersonAngle;
			}
			else
			{
				cameraFocusAngles[YAW] = cg.predictedPlayerState.stats[STAT_DEAD_YAW];
				cameraFocusAngles[YAW] += cg_thirdPersonAngle.value;
			}
		}
		else
		{
			cameraFocusAngles[YAW] = cg.predictedPlayerState.stats[STAT_DEAD_YAW];
		}
	}
	// Saber lock or aiming cinematic camera (also while it is still blending in or out)
	else if (cg.renderingThirdPerson && (cg_saberLockBlend > 0.0f || cg_aimBlend > 0.0f || cg_graspBlend > 0.0f))
	{
		cameraFocusAngles[YAW] += cg.overrides.thirdPersonAngle;
		cameraFocusAngles[PITCH] += cg.overrides.thirdPersonPitchOffset;
	}
	// Normal third‑person angle
	else
	{
		if (cg.overrides.active & CG_OVERRIDE_3RD_PERSON_ANG)
		{
			cameraFocusAngles[YAW] += cg.overrides.thirdPersonAngle;
		}
		else
		{
			cameraFocusAngles[YAW] += cg_thirdPersonAngle.value;
		}
		CG_MeditateCameraOrbit(&cameraFocusAngles[YAW], &cameraFocusAngles[PITCH]);

		if (cg.overrides.active & CG_OVERRIDE_3RD_PERSON_POF)
		{
			cameraFocusAngles[PITCH] += cg.overrides.thirdPersonPitchOffset;
		}
		else
		{
			cameraFocusAngles[PITCH] += cg_thirdPersonPitchOffset.value;
		}
	}

	// First‑person saber handling
	if ((cg.snap->ps.weapon == WP_SABER || cg.snap->ps.weapon == WP_MELEE) &&
		cg.renderingThirdPerson == qfalse)
	{
		vec3_t org = {}, view_dir = {};

		VectorCopy(cg_entities[0].gent->client->renderInfo.eyePoint, org);

		const float blend = 1.0f - fabs(cg.refdefViewAngles[PITCH]) / 90.0f;

		AngleVectors(cg.refdefViewAngles, view_dir, NULL, NULL);
		VectorMA(org, -8, view_dir, org);
		VectorScale(org, 1.0f - blend, org);
		VectorMA(org, blend, cg.refdef.vieworg, cg.refdef.vieworg);

		return;
	}

	// Reset dampers if time jumped
	if (cameraLastFrame == 0 || cameraLastFrame > cg.time)
	{
		CG_ResetThirdPersonViewDamp();
	}
	else
	{
		// Clamp pitch
		if (cameraFocusAngles[PITCH] > 89.0f)
		{
			cameraFocusAngles[PITCH] = 89.0f;
		}
		else if (cameraFocusAngles[PITCH] < -89.0f)
		{
			cameraFocusAngles[PITCH] = -89.0f;
		}

		AngleVectors(cameraFocusAngles, camerafwd, NULL, cameraup);

		float deltayaw = fabs(cameraFocusAngles[YAW] - cameraLastYaw);

		if (deltayaw > 180.0f)
		{
			deltayaw = fabs(deltayaw - 360.0f);
		}

		cameraStiffFactor =
			deltayaw / static_cast<float>(cg.time - cameraLastFrame);

		if (cameraStiffFactor < 1.0f)
		{
			cameraStiffFactor = 0.0f;
		}
		else if (cameraStiffFactor > 2.5f)
		{
			cameraStiffFactor = 0.75f;
		}
		else
		{
			cameraStiffFactor = (cameraStiffFactor - 1.0f) * 0.5f;
		}

		cameraLastYaw = cameraFocusAngles[YAW];

		CG_UpdateThirdPersonTargetDamp();
		CG_UpdateThirdPersonCameraDamp();
	}

	// Compute view angles from camera position
	VectorSubtract(cameraCurTarget, cameraCurLoc, diff);

	const float dist = VectorNormalize(diff);

	if (dist < 1.0f)
	{
		VectorCopy(camerafwd, diff);
	}

	vectoangles(diff, cg.refdefViewAngles);

	// Horizontal offset
	float horz = 0.0f;
	if (cg.overrides.active & CG_OVERRIDE_3RD_PERSON_HOF)
	{
		horz = cg.overrides.thirdPersonHorzOffset;
	}
	else if (CG_VehCamRide())
	{
		//(2026-12-14) a vehicle: its own side offset (.veh cameraHorzOffset) and the player's preset
		horz = CG_VehCamRide()->m_pVehicleInfo->cameraHorzOffset + CG_VehCamHorzAdd();
	}
	else
	{
		horz = cg_thirdPersonHorzOffset.value;
	}

	if (fabs(horz) > 0.0001f)
	{
		// build view axis from final view angles
		AnglesToAxis(cg.refdefViewAngles, cg.refdef.viewaxis);

		// desired camera location after applying horizontal offset
		vec3_t desiredCamLoc = {};
		VectorMA(cameraCurLoc, horz, cg.refdef.viewaxis[1], desiredCamLoc);

		// trace from the camera target to the desired location so we don't end inside walls
		trace_t trace;
		CG_Trace(&trace, cameraCurTarget, cameramins, cameramaxs, desiredCamLoc,
			cg.predictedPlayerState.clientNum, MASK_CAMERACLIP);

		if (trace.fraction < 1.0f)
		{
			// hit something — clamp camera to safe position
			VectorCopy(trace.endpos, cameraCurLoc);
		}
		else
		{
			// clear path — use desired location
			VectorCopy(desiredCamLoc, cameraCurLoc);
		}
	}

	// Pull the third-person camera back from open BSP space sealed off as outside the level.
	if (!gi.inPVS(cameraCurLoc, cameraCurTarget) && gi.inPVS(cameraCurTarget, cameraCurTarget))
	{
		vec3_t in_level = {}, cut_off = {}, mid = {}, back = {};
		VectorCopy(cameraCurTarget, in_level);
		VectorCopy(cameraCurLoc, cut_off);
		for (int i = 0; i < 10; i++)
		{
			VectorAdd(in_level, cut_off, mid);
			VectorScale(mid, 0.5f, mid);
			if (gi.inPVS(mid, cameraCurTarget))
			{
				VectorCopy(mid, in_level);
			}
			else
			{
				VectorCopy(mid, cut_off);
			}
		}
		VectorSubtract(cameraCurTarget, in_level, back);
		const float room = VectorNormalize(back);
		VectorMA(in_level, room < CAMERA_SIZE ? room : static_cast<float>(CAMERA_SIZE), back, cameraCurLoc);
	}

	// Copy final camera position
	VectorCopy(cameraCurLoc, cg.refdef.vieworg);

	// Water adjustment
	if (camWaterAdjust)
	{
		cg.refdef.vieworg[2] += camWaterAdjust;
	}

	cameraLastFrame = cg.time;
}

// this causes a compiler bug on mac MrC compiler
static void CG_StepOffset()
{
	// smooth out stair climbing
	const int timeDelta = cg.time - cg.stepTime;
	if (timeDelta < STEP_TIME)
	{
		cg.refdef.vieworg[2] -= cg.stepChange
			* (STEP_TIME - timeDelta) / STEP_TIME;
	}
}

/*
===============
CG_OffsetFirstPersonView

===============
*/
extern qboolean PM_InForceGetUp(const playerState_t* ps);
extern qboolean PM_InGetUp(const playerState_t* ps);
extern qboolean PM_InKnockDown(const playerState_t* ps);
extern int PM_AnimLength(const int index, const animNumber_t anim);

static void CG_OffsetFirstPersonView(const qboolean firstPersonSaber)
{
	float bob = 0.0f;
	float delta = 0.0f;
	float speed = 0.0f;
	float f = 0.0f;
	vec3_t predictedVelocity = {};
	int timeDelta = 0;

	if (cg.snap->ps.pm_type == PM_INTERMISSION)
	{
		return;
	}

	float* origin = cg.refdef.vieworg;
	float* angles = cg.refdefViewAngles;

	// if dead, fix the angle and don't add any kick
	if (cg.snap->ps.stats[STAT_HEALTH] <= 0)
	{
		angles[ROLL] = 40;
		angles[PITCH] = -15;
		angles[YAW] = cg.snap->ps.stats[STAT_DEAD_YAW];
		origin[2] += cg.predictedPlayerState.viewheight;
		return;
	}

	if (g_entities[0].client && PM_InKnockDown(&g_entities[0].client->ps))
	{
		float perc = 0.0f;
		const float anim_len = static_cast<float>(PM_AnimLength(g_entities[0].client->clientInfo.animFileIndex,
			static_cast<animNumber_t>(g_entities[0].client->ps.
				legsAnim)));
		if (PM_InGetUp(&g_entities[0].client->ps) || PM_InForceGetUp(&g_entities[0].client->ps))
		{
			//start righting the view
			perc = static_cast<float>(g_entities[0].client->ps.legsAnimTimer) / anim_len * 2;
		}
		else
		{
			//tilt the view
			perc = (anim_len - g_entities[0].client->ps.legsAnimTimer) / anim_len * 2;
		}
		if (perc > 1.0f)
		{
			perc = 1.0f;
		}
		angles[ROLL] = perc * 40;
		angles[PITCH] = perc * -15;
	}

	// add angles based on weapon kick
	int kickTime = cg.time - cg.kick_time;
	if (kickTime < 800)
	{
		//kicks are always 1 second long.  Deal with it.
		float kick_perc = 0.0f;
		if (kickTime <= 200)
		{
			//winding up
			kick_perc = kickTime / 200.0f;
		}
		else
		{
			//returning to normal
			kickTime = 800 - kickTime;
			kick_perc = kickTime / 600.0f;
		}
		VectorMA(angles, kick_perc, cg.kick_angles, angles);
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
	angles[PITCH] += delta * cg_runpitch.value;

	delta = DotProduct(predictedVelocity, cg.refdef.viewaxis[1]);
	angles[ROLL] -= delta * cg_runroll.value;

	// add angles based on bob

	// make sure the bob is visible even at low speeds
	speed = cg.xyspeed > 200 ? cg.xyspeed : 200;

	delta = cg.bobfracsin * cg_bobpitch.value * speed;

	if (cg.predictedPlayerState.pm_flags & PMF_DUCKED && cg.predictedPlayerState.groundEntityNum != ENTITYNUM_NONE)
	{// if crouching, accentuate the pitch
		delta *= 3.0f; // crouching
		angles[PITCH] += delta;
		delta = cg.bobfracsin * cg_bobroll.value * speed;
	}

	if (cg.predictedPlayerState.pm_flags & PMF_DUCKED && cg.predictedPlayerState.groundEntityNum != ENTITYNUM_NONE)
	{ // if crouching, accentuate the roll
		delta *= 3.0f; // crouching accentuates roll
	}

	if (cg.snap
		&& ((cg.snap->ps.eFlags & EF_MEDITATING) != 0))
	{
		delta *= 3; // meditating
		angles[PITCH] += delta;
		delta = cg.bobfracsin * cg_bobroll.value * speed;
	}

	if (cg.snap
		&& ((cg.snap->ps.eFlags & EF_MEDITATING) != 0))
	{
		delta *= 3; // meditating accentuates roll
	}

	if (cg.bobcycle & 1)
		delta = -delta;
	angles[ROLL] += delta;

	//===================================

	if (!firstPersonSaber) //First person saber
	{
		// add view height
		if (cg.snap->ps.viewEntity > 0 && cg.snap->ps.viewEntity < ENTITYNUM_WORLD)
		{
			if (&g_entities[cg.snap->ps.viewEntity] &&
				g_entities[cg.snap->ps.viewEntity].client &&
				g_entities[cg.snap->ps.viewEntity].client->ps.viewheight)
			{
				origin[2] += g_entities[cg.snap->ps.viewEntity].client->ps.viewheight;
			}
			else
			{
				origin[2] += 4; //???
			}
		}
		else
		{
			origin[2] += cg.predictedPlayerState.viewheight;
		}
	}

	// smooth out duck height changes
	timeDelta = cg.time - cg.duckTime;
	if (timeDelta < DUCK_TIME)
	{
		cg.refdef.vieworg[2] -= cg.duckChange * (DUCK_TIME - timeDelta) / DUCK_TIME;
	}

	// add bob height
	bob = cg.bobfracsin * cg.xyspeed * cg_bobup.value;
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

	if (cg.snap
		&& cg.snap->ps.leanofs != 0)
	{
		vec3_t right = {};
		//add leaning offset
		//FIXME: when crouching, this bounces up and down?!
		cg.refdefViewAngles[2] += static_cast<float>(cg.snap->ps.leanofs) / 2;
		AngleVectors(cg.refdefViewAngles, nullptr, right, nullptr);
		VectorMA(cg.refdef.vieworg, static_cast<float>(cg.snap->ps.leanofs), right, cg.refdef.vieworg);
	}

	// pivot the eye based on a neck length
#if 0
	{
#define	NECK_LENGTH		8
		vec3_t			forward, up;

		cg.refdef.vieworg[2] -= NECK_LENGTH;
		AngleVectors(cg.refdefViewAngles, forward, NULL, up);
		VectorMA(cg.refdef.vieworg, 3, forward, cg.refdef.vieworg);
		VectorMA(cg.refdef.vieworg, NECK_LENGTH, up, cg.refdef.vieworg);
	}
#endif
}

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
		constexpr float baseAspect = 0.75f; // 3/4
		const float aspect = static_cast<float>(cgs.glconfig.vidWidth) / static_cast<float>(cgs.glconfig.vidHeight);
		const float desiredFov = fov_x;

		fov_x = atan(tan(desiredFov * M_PI / 360.0f) * baseAspect * aspect) * 360.0f / M_PI;
	}

	const float x = cg.refdef.width / tan(fov_x / 360 * M_PI);
	float fov_y = atan2(cg.refdef.height, x);
	fov_y = fov_y * 360 / M_PI;

	cg.refdef.viewContents = 0;
	if (gi.totalMapContents() & (CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA))
	{
		cg.refdef.viewContents = CG_PointContents(cg.refdef.vieworg, -1);
	}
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

	// see if we are drugged by an interrogator.  We muck with the FOV here, a bit later, after viewangles are calc'ed, I muck with those too.
	if (cg.wonkyTime > 0 && cg.wonkyTime > cg.time)
	{
		const float perc = static_cast<float>(cg.wonkyTime - cg.time) / 10000.0f; // goes for 10 seconds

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
		else if (cg.snap->ps.forcePowersActive & 1 << FP_ABSORB)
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
		const float perc = static_cast<float>(cg.stunnedTime - cg.time) / 5000.0f; // goes for 5 seconds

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
		else if (cg.snap->ps.forcePowersActive & 1 << FP_ABSORB)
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

float CG_ForceSpeedFOV()
{
	float fov = 0.0f;
	const float time_left = player->client->ps.forcePowerDuration[FP_SPEED] - cg.time;
	const float length = FORCE_SPEED_DURATION_FORCE_LEVEL_3 * forceSpeedValue[player->client->ps.forcePowerLevel[
		FP_SPEED]];
	const float amt = forceSpeedFOVMod[player->client->ps.forcePowerLevel[FP_SPEED]];

	if (!cg.renderingThirdPerson && cg_truefov.value && (!cg.zoomMode && cg_trueguns.integer || cg.snap->ps.weapon ==
		WP_SABER || cg.snap->ps.weapon == WP_MELEE))
	{
		fov = cg_truefov.value;
	}
	else
	{
		fov = cg_fov.value;
	}
	if (time_left < 500)
	{
		//start going back
		fov = cg_fov.value + time_left / 500 * amt;
	}
	else if (length - time_left < 1000)
	{
		//start zooming in
		fov = cg_fov.value + (length - time_left) / 1000 * amt;
	}
	else
	{
		//stay at this FOV
		fov = cg_fov.value + amt;
	}
	return fov;
}

// ---------------------------------------------------------------------------------------------------------------
// Sprint camera (2026-10-31, DH; the ported sprint FOV): while sprinting the view widens by cg_sprintFov degrees, eased
// in and out over cg_sprintFovTime ms (the original: +20 over 300 ms). Not while zoomed, dead or in a cutscene. 0 = off.
// ---------------------------------------------------------------------------------------------------------------
static float cgSprintBlend = 0.0f;
static int cgSprintBlendTime = 0;

static float CG_SprintFovAdd()
{
	const playerState_t* ps = &cg.predictedPlayerState;
	qboolean sprinting = ps->PlayerEffectFlags & 1 << PEF_SPRINTING ? qtrue : qfalse;

	if (cg_sprintFov.value == 0.0f)
	{
		cgSprintBlend = 0.0f;
		return 0.0f;
	}
	if (in_camera || cg.zoomMode || ps->stats[STAT_HEALTH] <= 0)
	{
		sprinting = qfalse;
	}
	if (cgSprintBlendTime != cg.time)
	{
		float step = 1.0f;

		if (cg_sprintFovTime.value > 0.0f && cg.time > cgSprintBlendTime && cg.time - cgSprintBlendTime < 1000)
		{
			step = static_cast<float>(cg.time - cgSprintBlendTime) / cg_sprintFovTime.value;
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

/*
====================
CG_CalcFov

Fixed fov at intermissions, otherwise account for fov variable and zooms.
====================
*/
static qboolean CG_CalcFov()
{
	float fov_x = 0.0f;
	const qboolean doing_dash_action = cg.predictedPlayerState.communicatingflags & 1 << CF_DASHING ? qtrue : qfalse;

	if (cg.predictedPlayerState.pm_type == PM_INTERMISSION)
	{
		// if in intermission, use a fixed value
		fov_x = 80;
	}
	else if (cg.snap
		&& cg.snap->ps.viewEntity > 0
		&& cg.snap->ps.viewEntity < ENTITYNUM_WORLD
		&& (!cg.renderingThirdPerson || g_entities[cg.snap->ps.viewEntity].e_DieFunc == dieF_camera_die))
	{
		// if in entity camera view, use a special FOV
		if (&g_entities[cg.snap->ps.viewEntity] &&
			g_entities[cg.snap->ps.viewEntity].NPC)
		{
			//FIXME: looks bad when take over a jedi... but never really do that, do we?
			fov_x = g_entities[cg.snap->ps.viewEntity].NPC->stats.hfov;
			//sanity-cap?
			if (fov_x > 120)
			{
				fov_x = 120;
			}
			else if (fov_x < 10)
			{
				fov_x = 10;
			}
		}
		else
		{
			if (cg.overrides.active & CG_OVERRIDE_FOV)
			{
				fov_x = cg.overrides.fov;
			}
			else
			{
				fov_x = 120; //FIXME: read from the NPC's fov stats?
			}
		}
	}
	else if (!doing_dash_action && (!cg.zoomMode || cg.zoomMode > 2) && cg.snap->ps.forcePowersActive & 1 << FP_SPEED &&
		player->client->ps.forcePowerDuration[FP_SPEED]) //cg.renderingThirdPerson &&
	{
		fov_x = CG_ForceSpeedFOV();
	}
	else
	{
		// user selectable
		if (cg.overrides.active & CG_OVERRIDE_FOV)
		{
			fov_x = cg.overrides.fov;
		}
		else if (!cg.renderingThirdPerson && (cg_trueguns.integer || cg.predictedPlayerState.weapon == WP_SABER
			|| cg.predictedPlayerState.weapon == WP_MELEE) && cg_truefov.value)
		{
			fov_x = cg_truefov.value;
		}
		else
		{
			fov_x = cg_fov.value + CG_VehCamFov();
		}
		if (fov_x < 1)
		{
			fov_x = 1;
		}
		else if (fov_x > 160)
		{
			fov_x = 160;
		}

		// Disable zooming when in third person
		if (cg.zoomMode && cg.zoomMode < 3) // light amp goggles do none of the zoom silliness
		{
			if (!cg.zoomLocked)
			{
				if (cg.zoomMode == 1)
				{
					// binoculars zooming either in or out
					cg_zoomFov += cg.zoomDir * cg.frametime * 0.05f;
				}
				else
				{
					// disruptor zooming in faster
					cg_zoomFov -= cg.frametime * 0.075f;
				}

				// Clamp zoomFov
				const float actualFOV = cg.overrides.active & CG_OVERRIDE_FOV ? cg.overrides.fov : cg_fov.value;
				if (cg_zoomFov < MAX_ZOOM_FOV)
				{
					cg_zoomFov = MAX_ZOOM_FOV;
				}
				else if (cg_zoomFov > actualFOV)
				{
					cg_zoomFov = actualFOV;
				}
				else
				{
					//still zooming
					static int zoomSoundTime = 0;

					if (zoomSoundTime < cg.time)
					{
						sfxHandle_t snd = 0;

						if (cg.zoomMode == 1)
						{
							snd = cgs.media.zoomLoop;
						}
						else
						{
							snd = cgs.media.disruptorZoomLoop;
						}

						// huh?  This could probably just be added as a looping sound??
						cgi_S_StartSound(cg.refdef.vieworg, ENTITYNUM_WORLD, CHAN_LOCAL, snd);
						zoomSoundTime = cg.time + 150;
					}
				}
			}

			fov_x = cg_zoomFov;
		}
		else
		{
			const float f = (cg.time - cg.zoomTime) / ZOOM_OUT_TIME;
			// the zoom-out ease is for the first person view; back in third person it narrowed the
			// camera behind the player's head and then swung it out (closing the binoculars)
			if (f <= 1.0 && !cg.renderingThirdPerson)
			{
				fov_x = cg_zoomFov + f * (fov_x - cg_zoomFov);
			}

			// sprint camera (2026-10-31)
			fov_x += CG_SprintFovAdd();
			if (fov_x > 160)
			{
				fov_x = 160;
			}
		}
	}

	//	g_fov = fov_x;
	return CG_CalcFOVFromX(fov_x);
}

/*
===============
CG_DamageBlendBlob

===============
*/
static void CG_DamageBlendBlob()
{
	refEntity_t ent = {};

	if (!cg.damageValue)
	{
		return;
	}

	constexpr int max_time = DAMAGE_TIME;
	const int t = cg.time - cg.damageTime;
	if (t <= 0 || t >= max_time)
	{
		return;
	}

	memset(&ent, 0, sizeof ent);
	ent.reType = RT_SPRITE;
	ent.renderfx = RF_FIRST_PERSON;

	VectorMA(cg.refdef.vieworg, 8, cg.refdef.viewaxis[0], ent.origin);
	VectorMA(ent.origin, cg.damageX * -8, cg.refdef.viewaxis[1], ent.origin);
	VectorMA(ent.origin, cg.damageY * 8, cg.refdef.viewaxis[2], ent.origin);

	ent.radius = cg.damageValue * 3 * (1.0 - static_cast<float>(t) / max_time);
	ent.customShader = cgs.media.damageBlendBlobShader;
	ent.shaderRGBA[0] = 180 * (1.0 - static_cast<float>(t) / max_time);
	ent.shaderRGBA[1] = 50 * (1.0 - static_cast<float>(t) / max_time);
	ent.shaderRGBA[2] = 50 * (1.0 - static_cast<float>(t) / max_time);
	ent.shaderRGBA[3] = 255;

	cgi_R_AddRefEntityToScene(&ent);
}

/*
====================
CG_SaberClashFlare
====================
*/
extern int g_saberFlashTime;
extern vec3_t g_saberFlashPos;
extern qboolean CG_WorldCoordToScreenCoord(vec3_t world_coord, int* x, int* y);

void CG_SaberClashFlare()
{
	constexpr int max_time = 150;

	const int t = cg.time - g_saberFlashTime;

	if (t <= 0 || t >= max_time)
	{
		return;
	}

	if (cg.predictedPlayerState.communicatingflags & (1 << CF_SABERLOCKING))
	{
		return;
	}

	vec3_t dif = {};

	// Don't do clashes for things that are behind us
	VectorSubtract(g_saberFlashPos, cg.refdef.vieworg, dif);

	if (DotProduct(dif, cg.refdef.viewaxis[0]) < 0.2)
	{
		return;
	}

	trace_t tr;

	CG_Trace(&tr, cg.refdef.vieworg, nullptr, nullptr, g_saberFlashPos, -1, CONTENTS_SOLID);

	if (tr.fraction < 1.0f)
	{
		return;
	}

	vec4_t color = {}; // RGBA: R_SetColor reads 4 floats (was vec3_t: ASan stack overflow)
	int x = 0, y = 0;
	float len = VectorNormalize(dif);

	// clamp to a known range
	if (len > 800)
	{
		len = 800;
	}

	const float v = (1.0f - static_cast<float>(t) / max_time) * ((1.0f - len / 800.0f) * 2.0f + 0.35f);

	CG_WorldCoordToScreenCoord(g_saberFlashPos, &x, &y);

	VectorSet(color, 0.8f, 0.8f, 0.8f);
	color[3] = 1.0f;
	cgi_R_SetColor(color);

	CG_DrawPic(x - v * 300 * cgs.widthRatioCoef, y - v * 300, v * 600 * cgs.widthRatioCoef, v * 600, cgi_R_RegisterShader("gfx/effects/saberFlare"));
}

void CG_SaberBlockFlare()
{
	constexpr int max_time = 150;

	const int t = cg.time - g_saberFlashTime;

	if (t <= 0 || t >= max_time)
	{
		return;
	}

	vec3_t dif = {};

	// Don't do clashes for things that are behind us
	VectorSubtract(g_saberFlashPos, cg.refdef.vieworg, dif);

	if (DotProduct(dif, cg.refdef.viewaxis[0]) < 0.2)
	{
		return;
	}

	trace_t tr;

	CG_Trace(&tr, cg.refdef.vieworg, nullptr, nullptr, g_saberFlashPos, -1, CONTENTS_SOLID);

	if (tr.fraction < 1.0f)
	{
		return;
	}

	vec4_t color = {}; // RGBA: R_SetColor reads 4 floats (was vec3_t: ASan stack overflow)
	int x = 0, y = 0;
	float len = VectorNormalize(dif);

	// clamp to a known range
	if (len > 800)
	{
		len = 800;
	}

	const float v = (1.0f - static_cast<float>(t) / max_time) * ((1.0f - len / 800.0f) * 2.0f + 0.35f);

	CG_WorldCoordToScreenCoord(g_saberFlashPos, &x, &y);

	VectorSet(color, 0.8f, 0.8f, 0.8f);
	color[3] = 1.0f;
	cgi_R_SetColor(color);

	CG_DrawPic(x - v * 300 * cgs.widthRatioCoef, y - v * 300,
		v * 600 * cgs.widthRatioCoef, v * 600,
		cgi_R_RegisterShader("gfx/effects/BlockFlare"));
}

/*
===============
CG_WalkerViewOrigin

What the camera of a walker's pilot looks at. The pilot sits on the driver tag in the walker's head, and the head
rocks from side to side and up and down with every step: a camera that looks at the pilot rocks with it. It looks
at where the head is on average instead - the tag's place relative to the walker, smoothed over a good second.
A walker also goes up a step all at once, as anything that walks here does; the camera follows that over a moment
(as it does for a player on foot) instead of jumping with it.
===============
*/
constexpr auto WALKER_VIEW_SMOOTH_MSEC = 1200.0f;
constexpr auto WALKER_STEP_SMOOTH_MSEC = 140.0f;
constexpr auto WALKER_STEP_MAX = 48.0f; // a change in height beyond this is no step (a fall, a lift): follow at once

static void CG_WalkerViewOrigin(const centity_t* walker, const qboolean boarding, const vec3_t pilot_org, vec3_t view_org)
{
	static int last_walker = ENTITYNUM_NONE;
	static int last_time = 0;
	static vec3_t smoothed = { 0.0f, 0.0f, 0.0f }; // the pilot from the walker's origin: forward, right, up
	static float smoothed_height = 0.0f; // of the walker

	const vec3_t yaw_angles = { 0.0f, walker->lerpAngles[YAW], 0.0f };
	vec3_t fwd = {}, right = {}, delta = {}, local = {};

	AngleVectors(yaw_angles, fwd, right, nullptr);
	VectorSubtract(pilot_org, walker->lerpOrigin, delta);
	VectorSet(local, DotProduct(delta, fwd), DotProduct(delta, right), delta[2]);

	const int elapsed = cg.time - last_time;
	if (last_walker != walker->currentState.number || boarding || elapsed < 0 || elapsed > 500 || cg.thisFrameTeleport)
	{
		//getting in (the pilot is not on the tag yet), or a loaded game: start from where the pilot is
		VectorCopy(local, smoothed);
		smoothed_height = walker->lerpOrigin[2];
	}
	else
	{
		const float frac = 1.0f - expf(-static_cast<float>(elapsed) / WALKER_VIEW_SMOOTH_MSEC);
		for (int i = 0; i < 3; i++)
		{
			smoothed[i] += (local[i] - smoothed[i]) * frac;
		}

		if (fabsf(walker->lerpOrigin[2] - smoothed_height) > WALKER_STEP_MAX)
		{
			smoothed_height = walker->lerpOrigin[2];
		}
		else
		{
			smoothed_height += (walker->lerpOrigin[2] - smoothed_height)
				* (1.0f - expf(-static_cast<float>(elapsed) / WALKER_STEP_SMOOTH_MSEC));
		}
	}
	last_walker = walker->currentState.number;
	last_time = cg.time;

	VectorMA(walker->lerpOrigin, smoothed[0], fwd, view_org);
	VectorMA(view_org, smoothed[1], right, view_org);
	view_org[2] = smoothed_height + smoothed[2];
}

/*
===============
CG_CalcViewValues

Sets cg.refdef view values
===============
*/
static qboolean CG_CalcViewValues()
{
	playerState_t* ps = nullptr;
	//qboolean		viewEntIsHumanoid = qfalse;
	qboolean viewEntIsCam = qfalse;

	memset(&cg.refdef, 0, sizeof cg.refdef);

	// calculate size of 3D view
	CG_CalcVrect();

	if (cg.snap->ps.viewEntity != 0 && cg.snap->ps.viewEntity < ENTITYNUM_WORLD &&
		g_entities[cg.snap->ps.viewEntity].client)
	{
		ps = &g_entities[cg.snap->ps.viewEntity].client->ps;
		//viewEntIsHumanoid = qtrue;
	}
	else
	{
		ps = &cg.predictedPlayerState;
	}
#ifndef FINAL_BUILD
	trap_Com_SetOrgAngles(ps->origin, ps->viewangles);
#endif
	// intermission view
	if (ps->pm_type == PM_INTERMISSION)
	{
		VectorCopy(ps->origin, cg.refdef.vieworg);
		VectorCopy(ps->viewangles, cg.refdefViewAngles);
		AnglesToAxis(cg.refdefViewAngles, cg.refdef.viewaxis);
		return CG_CalcFov();
	}

	cg.bobcycle = (ps->bobCycle & 128) >> 7;
	cg.bobfracsin = fabs(sin((ps->bobCycle & 127) / 127.0 * M_PI));
	cg.xyspeed = sqrt(ps->velocity[0] * ps->velocity[0] + ps->velocity[1] * ps->velocity[1]);

	const Vehicle_t* riding = G_IsRidingVehicle(&g_entities[0]);
	if (riding && cg.snap->ps.weapon == WP_NONE)
	{
		if (riding->m_pVehicleInfo && riding->m_pVehicleInfo->type == VH_WALKER)
		{
			CG_WalkerViewOrigin(&cg_entities[g_entities[0].owner->s.number], static_cast<qboolean>(riding->m_iBoarding != 0),
				ps->origin, cg.refdef.vieworg);
		}
		else
		{
			VectorCopy(ps->origin, cg.refdef.vieworg);
		}
		VectorCopy(cg_entities[g_entities[0].owner->s.number].lerpAngles, cg.refdefViewAngles);
		if (!(ps->eFlags & EF_NODRAW))
		{
			//riding it, not *inside* it
			//let us look up & down
			// (2026-12-14) fully, as MP (was * 0.2f: SP's camera followed the look up / down only by a fifth)
			cg.refdefViewAngles[PITCH] = cg_entities[ps->clientNum].lerpAngles[PITCH];
		}
	}
	else if (cg.snap->ps.viewEntity > 0 && cg.snap->ps.viewEntity < ENTITYNUM_WORLD)
	{
		//in an entity camera view
		VectorCopy(cg_entities[cg.snap->ps.viewEntity].lerpOrigin, cg.refdef.vieworg);
		VectorCopy(cg_entities[cg.snap->ps.viewEntity].lerpAngles, cg.refdefViewAngles);
		if (!Q_stricmp("misc_camera", g_entities[cg.snap->ps.viewEntity].classname) || g_entities[cg.snap->ps.
			viewEntity].s.weapon == WP_TURRET)
		{
			viewEntIsCam = qtrue;
		}
	}
	else if (cg.renderingThirdPerson && !cg.zoomMode && cg.overrides.active & CG_OVERRIDE_3RD_PERSON_ENT)
	{
		//different center, same angle
		VectorCopy(cg_entities[cg.overrides.thirdPersonEntity].lerpOrigin, cg.refdef.vieworg);
		VectorCopy(ps->viewangles, cg.refdefViewAngles);
	}
	else
	{
		//player's center and angles
		VectorCopy(ps->origin, cg.refdef.vieworg);
		VectorCopy(ps->viewangles, cg.refdefViewAngles);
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

	if ((cg.renderingThirdPerson || cg.snap->ps.weapon == WP_SABER || cg.snap->ps.weapon == WP_MELEE)
		&& !cg.zoomMode
		&& !viewEntIsCam)
	{
		CG_OffsetThirdPersonView();
	}
	else
	{
		// offset for local bobbing and kicks
		CG_OffsetFirstPersonView(qfalse);
		const centity_t* playerCent = &cg_entities[0];
		if (playerCent && playerCent->gent && playerCent->gent->client)
		{
			VectorCopy(cg.refdef.vieworg, playerCent->gent->client->renderInfo.eyePoint);
			VectorCopy(cg.refdefViewAngles, playerCent->gent->client->renderInfo.eyeAngles);
			if (cg.snap->ps.viewEntity > 0 && cg.snap->ps.viewEntity < ENTITYNUM_WORLD)
			{
				//in an entity camera view
				if (cg_entities[cg.snap->ps.viewEntity].gent->client)
				{
					//looking through a client's eyes
					VectorCopy(cg.refdef.vieworg,
						cg_entities[cg.snap->ps.viewEntity].gent->client->renderInfo.eyePoint);
					VectorCopy(cg.refdefViewAngles,
						cg_entities[cg.snap->ps.viewEntity].gent->client->renderInfo.eyeAngles);
				}
				else
				{
					//looking through a regular ent's eyes
					VectorCopy(cg.refdef.vieworg, cg_entities[cg.snap->ps.viewEntity].lerpOrigin);
					VectorCopy(cg.refdefViewAngles, cg_entities[cg.snap->ps.viewEntity].lerpAngles);
				}
			}
			VectorCopy(playerCent->gent->client->renderInfo.eyePoint, playerCent->gent->client->renderInfo.headPoint);
			if (cg.snap->ps.viewEntity <= 0 || cg.snap->ps.viewEntity >= ENTITYNUM_WORLD)
			{
				//not in entity cam
				playerCent->gent->client->renderInfo.headPoint[2] -= 8;
			}
		}
	}

	// shake the camera if necessary
	CGCam_UpdateSmooth(cg.refdef.vieworg);
	CGCam_UpdateShake(cg.refdef.vieworg, cg.refdefViewAngles);

	// see if we are drugged by an interrogator.  We muck with the angles here, just a bit earlier, we mucked with the FOV
	if (cg.wonkyTime > 0 && cg.wonkyTime > cg.time)
	{
		const float perc = static_cast<float>(cg.wonkyTime - cg.time) / 10000.0f; // goes for 10 seconds

		if (cg.snap->ps.legsAnim == BOTH_MEDITATE
			|| cg.snap->ps.legsAnim == BOTH_MEDITATE1
			|| cg.snap->ps.legsAnim == BOTH_CROUCH1
			|| cg.snap->ps.legsAnim == BOTH_CROUCH2
			|| cg.snap->ps.legsAnim == BOTH_CROUCH3
			|| cg.snap->ps.legsAnim == BOTH_CROUCH4)
		{
			cg.refdefViewAngles[ROLL] += sin(cg.time * 0.0004f) * 7.0f * perc;
			cg.refdefViewAngles[PITCH] += 26.0f * perc + sin(cg.time * 0.0011f) * 3.0f * perc;
		}
		else if (cg.snap->ps.forcePowersActive & 1 << FP_ABSORB)
		{
			cg.refdefViewAngles[ROLL] += sin(cg.time * 0.0004f) * 5.0f * perc;
			cg.refdefViewAngles[PITCH] += 12.0f * perc + sin(cg.time * 0.0011f) * 3.0f * perc;
		}
		else
		{
			cg.refdefViewAngles[ROLL] += sin(cg.time * 0.0008f) * 27.0f * perc;
			cg.refdefViewAngles[PITCH] += 46.0f * perc + sin(cg.time * 0.0011f) * 6.0f * perc;
		}
	}

	if (cg.stunnedTime > 0 && cg.stunnedTime > cg.time)
	{
		const float perc = static_cast<float>(cg.stunnedTime - cg.time) / 5000.0f; // goes for 5 seconds

		if (cg.snap->ps.legsAnim == BOTH_MEDITATE
			|| cg.snap->ps.legsAnim == BOTH_MEDITATE1
			|| cg.snap->ps.legsAnim == BOTH_CROUCH1
			|| cg.snap->ps.legsAnim == BOTH_CROUCH2
			|| cg.snap->ps.legsAnim == BOTH_CROUCH3
			|| cg.snap->ps.legsAnim == BOTH_CROUCH4)
		{
			cg.refdefViewAngles[ROLL] += sin(cg.time * 0.0004f) * 7.0f * perc;
			cg.refdefViewAngles[PITCH] += 26.0f * perc + sin(cg.time * 0.0011f) * 3.0f * perc;
		}
		else if (cg.snap->ps.forcePowersActive & 1 << FP_ABSORB)
		{
			cg.refdefViewAngles[ROLL] += sin(cg.time * 0.0004f) * 5.0f * perc;
			cg.refdefViewAngles[PITCH] += 12.0f * perc + sin(cg.time * 0.0011f) * 3.0f * perc;
		}
		else
		{
			cg.refdefViewAngles[ROLL] += sin(cg.time * 0.0008f) * 27.0f * perc;
			cg.refdefViewAngles[PITCH] += 46.0f * perc + sin(cg.time * 0.0011f) * 6.0f * perc;
		}
	}

	//(2026-12-14) a vehicle: the lean into its bank and the boost's shake (cg_vehCamFx, cg_vehCamRoll, cg_vehCamShake)
	if (cg.renderingThirdPerson)
	{
		CG_VehCamTilt(cg.refdefViewAngles);
	}
	AnglesToAxis(cg.refdefViewAngles, cg.refdef.viewaxis);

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
static void CG_PowerupTimerSounds()
{
	// powerup timers going away
	for (const int time : cg.snap->ps.powerups)
	{
		if (time > 0 && time < cg.time)
		{
			//
		}
	}
}

/*
==============
CG_DrawSkyBoxPortal
==============
*/
extern void cgi_CM_SnapPVS(vec3_t origin, byte* buffer);

static void CG_DrawSkyBoxPortal(void)
{
	const char* cstr = CG_ConfigString(CS_SKYBOXORG);

	// No skybox present
	if (cstr == NULL || cstr[0] == '\0')
	{
		return;
	}

	// Backup current refdef
	const refdef_t backuprefdef = cg.refdef;

	// 3D skybox parallax (misc_skyportal_orient, see G_AppendSkyboxOrient): " ori x y z scale" at the end
	vec3_t skyOriPos = { 0.0f, 0.0f, 0.0f };
	float skyOriScale = 0.0f;
	const char* skyOri = strstr(cstr, " ori ");
	const qboolean haveSkyOri = (skyOri && sscanf(skyOri + 5, "%f %f %f %f", &skyOriPos[0], &skyOriPos[1],
		&skyOriPos[2], &skyOriScale) == 4 && skyOriScale != 0.0f) ? qtrue : qfalse;

	// Begin parsing
	COM_BeginParseSession();

	const char* token = NULL;

	// ---------------------------------------------------------
	// Helper lambda for safe token parsing
	// ---------------------------------------------------------
	auto ParseRequiredToken = [&](const char* errorMsg) -> const char*
		{
			token = COM_ParseExt(&cstr, qfalse);

			if (token == NULL || token[0] == '\0')
			{
				CG_Printf(errorMsg);
				COM_EndParseSession();
				cg.refdef = backuprefdef;
				return NULL;
			}
			return token;
		};

	// ---------------------------------------------------------
	// Parse vieworg X Y Z
	// ---------------------------------------------------------
	token = ParseRequiredToken("CG_DrawSkyBoxPortal: missing vieworg[0]\n");
	if (token == NULL) return;
	cg.refdef.vieworg[0] = static_cast<float>(atof(token));

	token = ParseRequiredToken("CG_DrawSkyBoxPortal: missing vieworg[1]\n");
	if (token == NULL) return;
	cg.refdef.vieworg[1] = static_cast<float>(atof(token));

	token = ParseRequiredToken("CG_DrawSkyBoxPortal: missing vieworg[2]\n");
	if (token == NULL) return;
	cg.refdef.vieworg[2] = static_cast<float>(atof(token));

	// ---------------------------------------------------------
	// Fog state
	// ---------------------------------------------------------
	token = ParseRequiredToken("CG_DrawSkyBoxPortal: missing fog state\n");
	if (token == NULL) return;

	const qboolean hasFog = (atoi(token) != 0) ? qtrue : qfalse;

	if (hasFog == qtrue)
	{
		// fog[0]
		if (ParseRequiredToken("CG_DrawSkyBoxPortal: missing fog[0]\n") == NULL) return;

		// fog[1]
		if (ParseRequiredToken("CG_DrawSkyBoxPortal: missing fog[1]\n") == NULL) return;

		// fog[2]
		if (ParseRequiredToken("CG_DrawSkyBoxPortal: missing fog[2]\n") == NULL) return;

		// Skip fog range + density (not used after first time)
		COM_ParseExt(&cstr, qfalse);
		COM_ParseExt(&cstr, qfalse);
	}

	COM_EndParseSession();

	// ---------------------------------------------------------
	// Render skybox portal
	// ---------------------------------------------------------
	if (cg.hyperspace == qfalse)
	{
		CG_AddPacketEntities(qtrue);
		theFxScheduler.AddScheduledEffects(qtrue);
	}

	cg.refdef.rdflags |= RDF_SKYBOXPORTAL;
	cg.refdef.rdflags |= RDF_DRAWSKYBOX;

	if (haveSkyOri)
	{
		// move the portal camera with the player, as MP's cgame does
		vec3_t dif = {};
		VectorSubtract(backuprefdef.vieworg, skyOriPos, dif);
		VectorMA(cg.refdef.vieworg, skyOriScale, dif, cg.refdef.vieworg);
	}

	cgi_CM_SnapPVS(cg.refdef.vieworg, cg.refdef.areamask);

	cgi_R_RenderScene(&cg.refdef);

	// Restore original refdef
	cg.refdef = backuprefdef;
}

//----------------------------
static void CG_RunEmplacedWeapon()
{
	const gentity_t* player = &g_entities[0],
		* gun = player->owner;

	// Override the camera when we are locked onto the gun.
	if (player
		&& gun
		&& !gun->bounceCount //not an eweb
		&& player->s.eFlags & EF_LOCKED_TO_WEAPON)
	{
		// don't let the player try and change this
		cg.renderingThirdPerson = qtrue;

		AnglesToAxis(cg.refdefViewAngles, cg.refdef.viewaxis);

		VectorCopy(gun->pos2, cg.refdef.vieworg);
		VectorMA(cg.refdef.vieworg, -20.0f, gun->pos3, cg.refdef.vieworg);
		if (cg.snap->ps.viewEntity <= 0 || cg.snap->ps.viewEntity >= ENTITYNUM_WORLD)
		{
			VectorMA(cg.refdef.vieworg, 35.0f, gun->pos4, cg.refdef.vieworg);
		}
	}
}

//=========================================================================

static qboolean Holding_Gun_And_Walking(const gentity_t* self)
{
	const qboolean holding_walking_button = (cg.predictedPlayerState.pm_flags & PMF_WALKING_HELD) ? qtrue : qfalse;

	if (holding_walking_button)
	{
		switch (self->client->ps.weapon)
		{
		case WP_MELEE:
		case WP_STUN_BATON:
		case WP_BLASTER_PISTOL:
		case WP_BLASTER:
		case WP_DISRUPTOR:
		case WP_BOWCASTER:
		case WP_REPEATER:
		case WP_Z6_ROTARY_CANNON:
		case WP_DEMP2:
		case WP_FLECHETTE:
		case WP_ROCKET_LAUNCHER:
		case WP_THERMAL:
		case WP_TRIP_MINE:
		case WP_DET_PACK:
		case WP_CONCUSSION:
		case WP_ATST_MAIN:
		case WP_ATST_SIDE:
		case WP_BRYAR_PISTOL:
		case WP_SBD_PISTOL:
		case WP_EMPLACED_GUN:
		case WP_BOT_LASER:
		case WP_TURRET:
		case WP_TIE_FIGHTER:
		case WP_RAPID_FIRE_CONC:
		case WP_JAWA:
		case WP_TUSKEN_RIFLE:
		case WP_TUSKEN_STAFF:
		case WP_SCEPTER:
		case WP_NOGHRI_STICK:
			// Is Gunner...
			return qtrue;
		default:
			// NOT Gunner...
			break;
		}
	}

	return qfalse;
}

static qboolean Holding_Gun_And_Walking_And_Blocking(const gentity_t* self)
{
	const qboolean holding_walking_button = (cg.predictedPlayerState.pm_flags & PMF_WALKING_HELD) ? qtrue : qfalse;
	const qboolean holding_block_button = (cg.predictedPlayerState.pm_flags & PMF_BLOCK_HELD) ? qtrue : qfalse;

	if (holding_block_button && holding_walking_button)
	{
		switch (self->client->ps.weapon)
		{
		case WP_MELEE:
		case WP_STUN_BATON:
		case WP_BLASTER_PISTOL:
		case WP_BLASTER:
		case WP_DISRUPTOR:
		case WP_BOWCASTER:
		case WP_REPEATER:
		case WP_Z6_ROTARY_CANNON:
		case WP_DEMP2:
		case WP_FLECHETTE:
		case WP_ROCKET_LAUNCHER:
		case WP_THERMAL:
		case WP_TRIP_MINE:
		case WP_DET_PACK:
		case WP_CONCUSSION:
		case WP_ATST_MAIN:
		case WP_ATST_SIDE:
		case WP_BRYAR_PISTOL:
		case WP_SBD_PISTOL:
		case WP_EMPLACED_GUN:
		case WP_BOT_LASER:
		case WP_TURRET:
		case WP_TIE_FIGHTER:
		case WP_RAPID_FIRE_CONC:
		case WP_JAWA:
		case WP_TUSKEN_RIFLE:
		case WP_TUSKEN_STAFF:
		case WP_SCEPTER:
		case WP_NOGHRI_STICK:
			// Is Gunner...
			return qtrue;
		default:
			// NOT Gunner...
			break;
		}
	}

	return qfalse;
}

static qboolean Holding_Saber_And_Its_Turned_Off(const gentity_t* self)
{
	const qboolean holding_walking_button = (cg.predictedPlayerState.pm_flags & PMF_WALKING_HELD) ? qtrue : qfalse;

	if (holding_walking_button)
	{
		if ((cg.snap->ps.weapon == WP_SABER) && (!cg.snap->ps.SaberActive()))
		{
			return qtrue;
		}
	}

	return qfalse;
}

static qboolean Holding_Saber_And_Its_Turned_On(const gentity_t* self)
{
	const qboolean holding_walking_button = (cg.predictedPlayerState.pm_flags & PMF_WALKING_HELD) ? qtrue : qfalse;

	if (holding_walking_button)
	{
		if ((cg.snap->ps.weapon == WP_SABER) && (cg.snap->ps.SaberActive()))
		{
			return qtrue;
		}
	}

	return qfalse;
}

/*
=================
CG_VehicleStickLook

How fast a stick turns the view in a vehicle, as a fraction of its speed on foot (cg_vehicleStickPitch/Yaw).
A stick is bound to the look keys, so it is either at rest or turning at full speed. To make small corrections
possible, a turn starts at a part of its speed and comes up to all of it over cg_vehicleStickEaseIn milliseconds.
=================
*/
constexpr auto STICK_EASE_START = 0.35f; // the part of its speed a turn starts at;
constexpr auto STICK_TURN_GAP = 120; // msec without turning after which the next turn is a new one;

static void CG_VehicleStickLook(float* pitch_scale, float* yaw_scale)
{
	static int last_angle[2] = { 0, 0 };
	static int turn_start[2] = { 0, 0 };
	static int turn_time[2] = { 0, 0 };
	const float full_speed[2] = { cg_vehicleStickPitch.value, cg_vehicleStickYaw.value };
	float* const scale[2] = { pitch_scale, yaw_scale };
	usercmd_t cmd = {};

	cgi_GetUserCmd(cgi_GetCurrentCmdNumber(), &cmd);

	for (int axis = PITCH; axis <= YAW; axis++)
	{
		float frac = 1.0f;

		if (cg.time < turn_time[axis])
		{
			//a new level, a loaded game: time started again
			turn_time[axis] = turn_start[axis] = 0;
		}
		if (cmd.angles[axis] != last_angle[axis])
		{
			//turning
			if (cg.time - turn_time[axis] > STICK_TURN_GAP)
			{
				turn_start[axis] = cg.time;
			}
			turn_time[axis] = cg.time;
			last_angle[axis] = cmd.angles[axis];
		}

		if (cg_vehicleStickEaseIn.value > 0.0f)
		{
			if (cg.time - turn_time[axis] > STICK_TURN_GAP)
			{
				frac = STICK_EASE_START;
			}
			else
			{
				float eased = static_cast<float>(cg.time - turn_start[axis]) / cg_vehicleStickEaseIn.value;
				if (eased > 1.0f)
				{
					eased = 1.0f;
				}
				frac = STICK_EASE_START + (1.0f - STICK_EASE_START) * eased;
			}
		}

		*scale[axis] = Com_Clamp(0.02f, 2.0f, full_speed[axis]) * frac;
	}
}

/*
=================
CG_DrawActiveFrame

Generates and draws a game scene and status information at the given time.
=================
*/
extern void CG_BuildSolidList();
extern void CG_ClearHealthBarEnts();
extern void CG_ClearBlockPointBarEnts();
extern cvar_t* in_joystick;
extern cvar_t* g_fighterArcade; // (2026-10-13) g_main.cpp
extern vec3_t serverViewOrg;
static qboolean cg_rangedFogging = qfalse; //so we know if we should go back to normal fog

void CG_DrawActiveFrame(const int serverTime, const stereoFrame_t stereoView)
{
	PROFILE_ZONE("cgame DrawActiveFrame");
	qboolean inwater = qfalse;

	cg.time = serverTime;

	// update cvars
	CG_UpdateCvars();

	// if we are only updating the screen as a loading
	// pacifier, don't even try to read snapshots
	if (cg.infoScreenText[0] != 0)
	{
		CG_DrawInformation();
		return;
	}

	CG_ClearHealthBarEnts();

	CG_ClearBlockPointBarEnts();

	CG_RunLightStyles();

	// any looped sounds will be respecified as entities
	// are added to the render list
	cgi_S_ClearLoopingSounds();

	// clear all the render lists
	cgi_R_ClearScene();

	{ PROFILE_ZONE("cgame: solid list"); CG_BuildSolidList(); }

	// set up cg.snap and possibly cg.nextSnap
	{ PROFILE_ZONE("cgame: snapshots"); CG_ProcessSnapshots(); }
	// if we haven't received any snapshots yet, all
	// we can draw is the information screen
	if (!cg.snap)
	{
		return;
	}

	// make sure the lagometer Sample and frame timing isn't done twice when in stereo
	if (stereoView != STEREO_RIGHT)
	{
		cg.frametime = cg.time - cg.oldTime;
		cg.oldTime = cg.time;
		CG_ClothWindZones();	// SJE cg_clothFans: the map's pushers blow mesh cloth (sent to the renderer when they change)
	}
	// Make sure the helper has the updated time
	theFxHelper.AdjustTime(cg.frametime);

	// let the client system know what our weapon and zoom settings are
	const int fpActive = cg_entities[0].gent->client->ps.forcePowersActive;
	const bool matrixMode = !!(fpActive & (1 << FP_SPEED | 1 << FP_RAGE));
	float speed = cg.refdef.fov_y / 75.0 * (matrixMode ? 1.0f : cg_timescale.value);

	static bool wasForceSpeed = false;
	const bool isForceSpeed = cg_entities[0].gent->client->ps.forcePowersActive & 1 << FP_SPEED ? true : false;
	if (isForceSpeed && !wasForceSpeed)
	{
		CGCam_Smooth(0.75f, 5000);
	}
	wasForceSpeed = isForceSpeed;

	float mPitchOverride = 0.0f;
	float mYawOverride = 0.0f;
	float keyPitchScale = 0.0f; // the look keys, which a stick is bound to (0 = five times the mouse override)
	float keyYawScale = 0.0f;

	if (cg.snap->ps.clientNum == 0 && cg_scaleVehicleSensitivity.integer)
	{ // Only scale the sensitivity for the local player, not bots or spectators
		//pointless check, but..
		if (cg_entities[0].gent != nullptr &&
			(cg_entities[0].gent->s.eFlags & EF_LOCKED_TO_WEAPON))
		{
			speed *= 0.25f;
		}
		if (cg_entities[0].gent != nullptr &&
			cg_entities[0].gent->s.eFlags & EF_IN_ATST)
		{
			mPitchOverride = 0.01f;
			mYawOverride = 0.0075f;
		}
		const Vehicle_t* p_veh = nullptr;

		// Mouse turns slower.
		// (2026-10-13) not with the responsive fighter flight (g_fighterArcade): the aim moves at the normal mouse / look
		// speed and the ship follows it at its own turn rate (FighterNPC.cpp), as MP
		if ((p_veh = G_IsRidingVehicle(&g_entities[0])) != nullptr
			&& !(p_veh->m_pVehicleInfo->type == VH_FIGHTER && g_fighterArcade && g_fighterArcade->integer))
		{
			if (p_veh->m_pVehicleInfo->mousePitch)
			{
				if (!in_joystick->integer)
				{
					mPitchOverride = p_veh->m_pVehicleInfo->mousePitch;
				}
				else
				{
					mPitchOverride = 0.08f;
				}
			}
			if (p_veh->m_pVehicleInfo->mouseYaw)
			{
				if (!in_joystick->integer)
				{
					mYawOverride = p_veh->m_pVehicleInfo->mouseYaw;
				}
				else
				{
					mYawOverride = 0.08f;
				}
			}
		}
	}

	// In a vehicle (or a JK2 AT-ST) the stick has a speed of its own: the mouse overrides above are not made for it.
	const float vehicle_pitch_override = mPitchOverride;
	const float vehicle_yaw_override = mYawOverride;
	const auto vehicle_look = static_cast<qboolean>(mPitchOverride != 0.0f || mYawOverride != 0.0f);

	// ---------------------------------------------------------
	// Precision mode for joystick: slow aim when WALK held
	// ---------------------------------------------------------

	if (cg.snap->ps.clientNum == 0 && (in_joystick->integer && cg_scaleJoystickSensitivity.integer))
	{
		if (Holding_Gun_And_Walking(&g_entities[0]))
		{
			mPitchOverride = 0.05f; //slow down the pitch
			mYawOverride = 0.05f; //slow down the yaw
		}
		if (Holding_Gun_And_Walking_And_Blocking(&g_entities[0]))
		{
			mPitchOverride = 0.025f; //slow down the pitch for aiming guns
			mYawOverride = 0.025f; //slow down the yaw  for aiming guns
		}
		if (Holding_Saber_And_Its_Turned_On(&g_entities[0]))
		{
			mPitchOverride = 0.10f; // faster up and downpitch for saber combat
			mYawOverride = 0.10f; // faster side to side yaw for saber dueling
		}
		if (Holding_Saber_And_Its_Turned_Off(&g_entities[0]))
		{
			mPitchOverride = 0.10f; //slow down the pitch
			mYawOverride = 0.10f; //slow down the yaw
		}
	}

	if (vehicle_look && in_joystick->integer
		&& mPitchOverride == vehicle_pitch_override && mYawOverride == vehicle_yaw_override) // no precision mode
	{
		CG_VehicleStickLook(&keyPitchScale, &keyYawScale);
		if (!mPitchOverride)
		{
			keyPitchScale = 0.0f;
		}
		if (!mYawOverride)
		{
			keyYawScale = 0.0f;
		}
	}

	// (2026-10-13) tell the client when the player pilots a fighter: there a controller flies it (cl_fighterPad)
	{
		static int lastFighterPilot = -1;
		const Vehicle_t* pilotVeh = g_entities[0].client != nullptr ? G_IsRidingVehicle(&g_entities[0]) : nullptr;
		const int fighterPilot = pilotVeh != nullptr && pilotVeh->m_pVehicleInfo != nullptr
			&& pilotVeh->m_pVehicleInfo->type == VH_FIGHTER && pilotVeh->m_pPilot == &g_entities[0] ? 1 : 0;

		if (fighterPilot != lastFighterPilot)
		{
			cgi_Cvar_Set("cl_fighterPilot", fighterPilot ? "1" : "0");
			lastFighterPilot = fighterPilot;
		}

		// (2026-12-03) and a ground vehicle (a swoop, a speeder bike, an animal): there a controller steers it (cl_speederPad)
		static int lastSpeederPilot = -1;
		const int speederPilot = pilotVeh != nullptr && pilotVeh->m_pVehicleInfo != nullptr
			&& (pilotVeh->m_pVehicleInfo->type == VH_SPEEDER || pilotVeh->m_pVehicleInfo->type == VH_ANIMAL)
			&& pilotVeh->m_pPilot == &g_entities[0] ? 1 : 0;

		if (speederPilot != lastSpeederPilot)
		{
			cgi_Cvar_Set("cl_speederPilot", speederPilot ? "1" : "0");
			lastSpeederPilot = speederPilot;
		}

		float rate = 0.0f;
		int flags = 0;
		if (g_vehicleModernControls && g_vehicleModernControls->integer && pilotVeh && pilotVeh->m_pPilot == &g_entities[0]
			&& pilotVeh->m_pParentEntity && pilotVeh->m_pParentEntity->client && pilotVeh->m_pVehicleInfo)
		{
			const vehicleInfo_t* info = pilotVeh->m_pVehicleInfo;
			const float speed = static_cast<float>(pilotVeh->m_pParentEntity->client->ps.speed);
			const float speedMax = info->speedMax > 1.0f ? info->speedMax : 1.0f;
			float topRate = 0.0f;
			float slowFactor = 1.0f;
			qboolean speedScaled = qfalse;
			switch (info->type)
			{
			case VH_SPEEDER:
				topRate = info->turningSpeed * 48.0f * (g_speederTurnScale ? g_speederTurnScale->value : 1.0f);
				slowFactor = 2.0f;
				speedScaled = qtrue;
				break;
			case VH_ANIMAL:
				topRate = info->turningSpeed * 32.0f;
				slowFactor = 1.5f;
				speedScaled = qtrue;
				break;
			case VH_WALKER:
				topRate = info->turningSpeed * 24.0f;
				break;
			case VH_FIGHTER:
				if (g_fighterArcade && g_fighterArcade->integer)
				{
					topRate = info->turningSpeed * (g_fighterTurnScale ? g_fighterTurnScale->value : 1.0f) * 12.0f;
					flags |= 2;
				}
				break;
			default:
				break;
			}
			if (info->turboSpeed > info->speedMax)
			{
				flags |= 1;
			}
			if (topRate > 0.0f)
			{
				float frac = fabsf(speed) / speedMax;
				if (frac > 1.0f) frac = 1.0f;
				rate = speedScaled ? topRate * (slowFactor + (1.0f - slowFactor) * frac) : topRate;
				if (speedScaled && fabsf(speed) > speedMax) rate *= sqrtf(speedMax / fabsf(speed));
				if (rate > 360.0f) rate = 360.0f;
			}
		}
		cgi_Cvar_Set("cl_vehiclePilot", va("%.2f %d", rate, flags));
	}

	// the weapon / force wheel: the mouse turn moves its pointer (a slower turn while it is open)
	CG_MDWheel_Frame();
	speed *= CG_MDWheel_SensitivityScale();

	cgi_SetUserCmdValue(cg.weaponSelect, speed, mPitchOverride, mYawOverride, keyPitchScale, keyYawScale);

	// this counter will be bumped for every valid scene we generate
	cg.clientFrame++;

	// update cg.predictedPlayerState
	{ PROFILE_ZONE("cgame: prediction"); CG_PredictPlayerState(); }

	if (cg.snap->ps.eFlags & EF_HELD_BY_SAND_CREATURE)
	{
		cg.zoomMode = 0;
	}

	// -------------------------------------------------------------------------
	// Decide on third‑person vs first‑person rendering.
	// -------------------------------------------------------------------------

	qboolean third_person = qfalse;

	// Base conditions for third person.
	if (cg_thirdPerson.integer != 0 ||
		cg.snap->ps.stats[STAT_HEALTH] <= 0 ||
		(cg.snap->ps.eFlags & EF_HELD_BY_SAND_CREATURE))
	{
		third_person = qtrue;
	}
	else
	{
		// NPC class‑based third person (ATST, DROIDEKA, etc.).
		if (g_entities[0].client != NULL)
		{
			if (g_entities[0].client->NPC_class == CLASS_ATST ||
				g_entities[0].client->NPC_class == CLASS_DROIDEKA)
			{
				third_person = qtrue;
			}
		}

		// Weapon‑based third person rules.
		if (third_person == qfalse)
		{
			const int weapon = cg.snap->ps.weapon;

			// Saber/melee in third person unless forced first‑person saber is active.
			if ((weapon == WP_SABER || weapon == WP_MELEE) && cg_fpls.integer == 0)
			{
				third_person = qtrue;
			}
			// Emplaced gun in third person unless locked to weapon.
			else if (weapon == WP_EMPLACED_GUN &&
				!(cg.snap->ps.eFlags & EF_LOCKED_TO_WEAPON))
			{
				third_person = qtrue;
			}
			// Tusken rifle / Noghri stick special attack third person when trueguns is off.
			else if (cg_trueguns.integer == 0 &&
				(weapon == WP_TUSKEN_RIFLE || weapon == WP_NOGHRI_STICK) &&
				BG_InAnimRange(cg.snap->ps.torsoAnim, BOTH_TUSKENATTACK1, BOTH_TUSKENATTACK3))
			{
				third_person = qtrue;
			}
		}
	}

	// Saber/melee inversion rules.
	if (cg_fpls.integer != 0 &&
		cg_trueinvertsaber.integer == 2 &&
		(cg.snap->ps.weapon == WP_SABER || cg.snap->ps.weapon == WP_MELEE))
	{
		// Force third person for sabers/melee if cg_trueinvertsaber == 2.
		third_person = qtrue;
	}
	else if (cg_fpls.integer != 0 &&
		cg_trueinvertsaber.integer == 1 &&
		cg_thirdPerson.integer == 0 &&
		(cg.snap->ps.weapon == WP_SABER || cg.snap->ps.weapon == WP_MELEE))
	{
		// Force third person when normally first person.
		third_person = qtrue;
	}
	else if (cg_fpls.integer != 0 &&
		cg_trueinvertsaber.integer == 1 &&
		cg_thirdPerson.integer != 0 &&
		(cg.snap->ps.weapon == WP_SABER || cg.snap->ps.weapon == WP_MELEE))
	{
		// Force first person when normally third person.
		third_person = qfalse;
	}

	// Zoomed characters should never do third person stuff.
	if (cg.zoomMode != 0)
	{
		third_person = qfalse;
	}

	cg.renderingThirdPerson = (third_person == qtrue) ? qtrue : qfalse;

	// -------------------------------------------------------------------------
	// Camera / view calculation.
	// -------------------------------------------------------------------------

	if (CG_InCutscene())
	{
		// the scripted camera and misc_camera views skip the third person camera code, so put the camera overrides
		// back to normal here (a cutscene that starts during a saber lock, changelog 357)
		CG_UpdateCameraBlends();
	}

	if (in_camera)
	{
		// The scripted camera takes over the view.
		CGCam_RenderScene();
	}
	else
	{
		// Finish any fading that was happening.
		CGCam_UpdateFade();

		// Build cg.refdef (view origin, angles, FOV, etc.).
		inwater = CG_CalcViewValues();
	}

	// Zoom‑based fog handling.
	if (cg.zoomMode != 0)
	{
		// Zooming with binoculars or sniper: set the fog range based on the zoom level.
		cg_rangedFogging = qtrue;
		// Smaller FOV means less fog between the view and cull distance.
		cgi_R_SetRangeFog(cg.refdef.fov_x * 64.0f);
	}
	else if (cg_rangedFogging == qtrue)
	{
		// Disable ranged fog when no longer zoomed.
		cg_rangedFogging = qfalse;
		cgi_R_SetRangeFog(0.0f);
	}

	cg.refdef.time = cg.time;

	CG_DrawSkyBoxPortal();

	// NOTE: this may completely override the camera
	CG_RunEmplacedWeapon();

	// first person blend blobs, done after AnglesToAxis
	if (!cg.renderingThirdPerson)
	{
		CG_DamageBlendBlob();
	}

	// build the render lists
	if (!cg.hyperspace)
	{
		{
			PROFILE_ZONE("cgame: packet entities (players and NPCs)");
			CG_AddPacketEntities(qfalse); // adter calcViewValues, so predicted player state is correct
		}
		{ PROFILE_ZONE("cgame: marks"); CG_AddMarks(); }
		{ PROFILE_ZONE("cgame: misc ents"); CG_DrawMiscEnts(); }
	}

	//check for opaque water
	// this game does not have opaque water
	if (0)
	{
		vec3_t	camTest = {};
		VectorCopy(cg.refdef.vieworg, camTest);
		camTest[2] += 6;
		if (!(CG_PointContents(camTest, 0) & CONTENTS_SOLID) && !gi.inPVS(cg.refdef.vieworg, camTest))
		{//crossed visible line into another room
			cg.refdef.vieworg[2] -= 6;
		}
		else
		{
			VectorCopy(cg.refdef.vieworg, camTest);
			camTest[2] -= 6;
			if (!(CG_PointContents(camTest, 0) & CONTENTS_SOLID) && !gi.inPVS(cg.refdef.vieworg, camTest))
			{
				cg.refdef.vieworg[2] += 6;
			}
		}
	}
	{//actual view org and server's view org don't match and aren't same PVS, rebuild the areamask
		//Com_Printf( S_COLOR_RED"%s != %s\n", vtos(cg.refdef.vieworg), vtos(cg.snap->ps.serverViewOrg) );
		cgi_CM_SnapPVS(cg.refdef.vieworg, cg.snap->areamask);
	}

	// Don't draw the in-view weapon when in camera mode
	if (!in_camera
		&& !cg_pano.integer
		&& cg.snap->ps.weapon != WP_SABER
		&& (cg.snap->ps.viewEntity == 0 || cg.snap->ps.viewEntity >= ENTITYNUM_WORLD))
	{
		CG_AddViewWeapon(&cg.predictedPlayerState);
	}
	else if (cg.snap->ps.viewEntity != 0 && cg.snap->ps.viewEntity < ENTITYNUM_WORLD)
	{
		if (g_entities[cg.snap->ps.viewEntity].client && g_entities[cg.snap->ps.viewEntity].NPC)
		{
			CG_AddViewWeapon(&g_entities[cg.snap->ps.viewEntity].client->ps);
		}
	}

	if (!cg.hyperspace && fx_freeze.integer < 2)
	{
		//Add all effects
		{ PROFILE_ZONE("cgame: effects (FX scheduler)"); theFxScheduler.AddScheduledEffects(false); }
	}

	// finish up the rest of the refdef
	if (cg.testModelEntity.hModel)
	{
		CG_AddTestModel();
	}

	if (!cg.hyperspace)
	{
		{
			PROFILE_ZONE("cgame: local entities");
			CG_AddLocalEntities();
		}
	}

	memcpy(cg.refdef.areamask, cg.snap->areamask, sizeof cg.refdef.areamask);

	// update audio positions
	//This is done from the vieworg to get origin for non-attenuated sounds
	cgi_S_UpdateAmbientSet(CG_ConfigString(CS_AMBIENT_SET), cg.refdef.vieworg);
	//NOTE: if we want to make you be able to hear far away sounds with electrobinoculars, add the hacked-in positional offset here (base on fov)

	cgi_S_Respatialize(cg.snap->ps.clientNum, cg.refdef.vieworg, cg.refdef.viewaxis, inwater);

	// warning sounds when powerup is wearing off
	CG_PowerupTimerSounds();

	if (cg_pano.integer)
	{
		// let's grab a panorama!
		cg.levelShot = qtrue; //hide the 2d
		VectorClear(cg.refdefViewAngles);
		cg.refdefViewAngles[YAW] = static_cast<float>(-360) * cg_pano.integer / cg_panoNumShots.integer; //choose angle
		AnglesToAxis(cg.refdefViewAngles, cg.refdef.viewaxis);
		{ PROFILE_ZONE("cgame: draw (scene + 2D)"); CG_DrawActive(stereoView); }
		cg.levelShot = qfalse;
	}
	else
	{
		// actually issue the rendering calls
		{ PROFILE_ZONE("cgame: draw (scene + 2D)"); CG_DrawActive(stereoView); }
	}
}

//Checks to see if the current camera position is valid based on the last known safe location.  If it's not safe, place
//the camera at the last position safe location
void CheckCameraLocation(vec3_t oldeye_origin)
{
	trace_t trace;

	CG_Trace(&trace, oldeye_origin, cameramins, cameramaxs, cg.refdef.vieworg, cg.snap->ps.clientNum, MASK_CAMERACLIP);
	if (trace.fraction <= 1.0)
	{
		VectorCopy(trace.endpos, cg.refdef.vieworg);
	}
}