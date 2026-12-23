

#pragma once

#ifdef SP_GAME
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

//
// cg_camera.cpp

constexpr auto MAX_CAMERA_GROUP_SUBJECTS = 16;
constexpr auto MAX_ACCEL_PER_FRAME = 10.0f;
constexpr auto MAX_SHAKE_INTENSITY = 12.0f;
constexpr auto CAMERA_DEFAULT_FOV = 90.0f;
constexpr auto CAMERA_WIDESCREEN_FOV = 120.0f;
constexpr auto BAR_DURATION = 1000.0f;
constexpr auto BAR_RATIO = 48.0f;
constexpr auto MAX_BLOCKSHAKE_INTENSITY = 8.0f;

constexpr auto CAMERA_MOVING = 0x00000001;
constexpr auto CAMERA_PANNING = 0x00000002;
constexpr auto CAMERA_ZOOMING = 0x00000004;
constexpr auto CAMERA_BAR_FADING = 0x00000008;
constexpr auto CAMERA_FADING = 0x00000010;
constexpr auto CAMERA_FOLLOWING = 0x00000020;
constexpr auto CAMERA_TRACKING = 0x00000040;
constexpr auto CAMERA_ROFFING = 0x00000080;
constexpr auto CAMERA_SMOOTHING = 0x00000100;
constexpr auto CAMERA_CUT = 0x00000200;
constexpr auto CAMERA_ACCEL = 0x00000400;

// NOTE!! This structure is now saved out as part of the load/save game, so tell me if you put any pointers or
//	other goofy crap in... -Ste
//
using camera_t = struct camera_s
{
#else
//
// cg_camera.cpp

#define MAX_CAMERA_GROUP_SUBJECTS	16
#define MAX_ACCEL_PER_FRAME			10.0f
#define MAX_SHAKE_INTENSITY			12.0f
#define	CAMERA_DEFAULT_FOV			90.0f
#define CAMERA_WIDESCREEN_FOV		120.0f
#define	BAR_DURATION				1000.0f
#define BAR_RATIO					48.0f
#define MAX_BLOCKSHAKE_INTENSITY	8.0f

#define CAMERA_MOVING		0x00000001
#define CAMERA_PANNING		0x00000002
#define CAMERA_ZOOMING		0x00000004
#define	CAMERA_BAR_FADING	0x00000008
#define	CAMERA_FADING		0x00000010
#define	CAMERA_FOLLOWING	0x00000020
#define	CAMERA_TRACKING		0x00000040
#define CAMERA_ROFFING		0x00000080
#define CAMERA_SMOOTHING	0x00000100
#define CAMERA_CUT			0x00000200
#define CAMERA_ACCEL		0x00000400

// NOTE!! This structure is now saved out as part of the load/save game, so tell me if you put any pointers or
//	other goofy crap in... -Ste
//
typedef struct camera_s
{
#endif
	//Position / Facing information
	vec3_t origin;
	vec3_t angles;

	vec3_t origin2;
	vec3_t angles2;

	//Movement information
	float move_duration;
	float move_time;
	int move_type; //CMOVE_LINEAR, CMOVE_BEZIER

	//FOV information
	float FOV;
	float FOV2;
	float FOV_duration;
	float FOV_time;
	float FOV_vel;
	float FOV_acc;

	//Pan information
	float pan_time;
	float pan_duration;

#ifdef SP_GAME
	//Following information
	char cameraGroup[MAX_QPATH];
#else
	//Following information
	//an array of entity_nums
	int cameraGroup[MAX_CAMERA_GROUP_SUBJECTS];
#endif
	float cameraGroupZOfs;
	char cameraGroupTag[MAX_QPATH];
	vec3_t subjectPos;
	float subjectSpeed;
	float followSpeed;
	qboolean followInitLerp;
	float distance;
	qboolean distanceInitLerp;
	//int		aimEntNum;//FIXME: remove

	//Tracking information
	int trackEntNum;
	vec3_t trackToOrg;
	vec3_t moveDir;
	float speed;
	float initSpeed;
	float trackInitLerp;
	int nextTrackEntUpdateTime;

	//Cine-bar information
	float bar_alpha;
	float bar_alpha_source;
	float bar_alpha_dest;
	float bar_time;

	float bar_height_source;
	float bar_height_dest;
	float bar_height;

	vec4_t fade_color;
	vec4_t fade_source;
	vec4_t fade_dest;
	float fade_time;
	float fade_duration;

	//State information
	int info_state;

	//Shake information
	float shake_intensity;
	int shake_duration;
	int shake_start;

	//Smooth information
	float smooth_intensity;
	int smooth_duration;
	int smooth_start;
	vec3_t smooth_origin;
#ifdef SP_GAME
	bool smooth_active; // means smooth_origin and angles are valid
#else
	qboolean smooth_active; // means smooth_origin and angles are valid
#endif

	// ROFF information
	char sRoff[MAX_QPATH]; // name of a cached roff
	int roff_frame; // current frame in the roff data
	int next_roff_time; // time when it's ok to apply the next roff frame
#ifdef SP_GAME
};

extern bool in_camera;
extern camera_t client_camera;

void CGCam_Init();

void CGCam_Enable();
void CGCam_Disable();
#else
} camera_t;

extern qboolean in_camera;
extern camera_t client_camera;

void CGCam_Init(void);

void CGCam_Enable(void);
void CGCam_Disable(void);
#endif

void CGCam_SetPosition(vec3_t org);
void CGCam_SetAngles(vec3_t ang);
void CGCam_SetFOV(float FOV);

void CGCam_Zoom(float FOV, float duration);
void CGCam_Pan(vec3_t dest, vec3_t panDirection, float duration);
void CGCam_Move(vec3_t dest, float duration);
void CGCam_Fade(vec4_t source, vec4_t dest, float duration);

#ifdef SP_GAME
void CGCam_UpdateFade();

void CGCam_Update();
void CGCam_RenderScene();
void CGCam_DrawWideScreen();

void CGCam_Shake(float intensity, int duration);
#else
void CGCam_UpdateFade(void);

void CGCam_Update(void);
void CGCam_RenderScene(void);
void CGCam_DrawWideScreen(void);
#endif
void CGCam_UpdateShake(vec3_t origin, vec3_t angles);

#ifdef SP_GAME
void CGCam_Follow(const char* cameraGroup, float speed, float initLerp);
void CGCam_Track(const char* trackName, float speed, float initLerp);
#else
void CGCam_Follow(int cameraGroup[MAX_CAMERA_GROUP_SUBJECTS], float speed, float initLerp);
void CGCam_Track(int trackNum, float speed, float init_lerp);
#endif
void CGCam_Distance(float distance, float initLerp);
void CGCam_Roll(float dest, float duration);

void CGCam_StartRoff(const char* roff);

void CGCam_Smooth(float intensity, int duration);
void CGCam_UpdateSmooth(vec3_t origin);

#ifndef SP_GAME
void CGCam_SetRoll(float roll);
void CGCam_Zoom2(float FOV, float FOV2, float duration);
void CGCam_ZoomAccel(float initialFOV, float fovVelocity, float fovAccel, float duration);
void CGCam_SetFade(vec4_t dest);
#endif
