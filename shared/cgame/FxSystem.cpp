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

#ifdef SP_GAME
#include "cgame/common_headers.h"

#if !defined(FX_SCHEDULER_H_INC)
#include "cgame/FxScheduler.h"
#endif

#include "cgame/cg_media.h"	//for cgs.model_draw for G2

extern vmCvar_t fx_debug;
extern vmCvar_t fx_freeze;
extern vmCvar_t fx_optimizedParticles;

extern void CG_ExplosionEffects(vec3_t origin, float intensity, int radius, int time);

// Stuff for the FxHelper
//------------------------------------------------------
void SFxHelper::Init()
{
	mTime = 0;
#else
#include "client/client.h"
#include "client/cl_cgameapi.h"
#include "cgame/FxScheduler.h"
#include "ghoul2/G2.h"

cvar_t* fx_debug;
#ifdef _DEBUG
cvar_t* fx_freeze;
#endif
cvar_t* fx_countScale;
cvar_t* fx_nearCull;
cvar_t* fx_optimizedParticles;

constexpr auto DEFAULT_EXPLOSION_RADIUS = 512;

// Stuff for the FxHelper
//------------------------------------------------------
SFxHelper::SFxHelper() :
	mTime(0),
	mOldTime(0),
	mFrameTime(0),
	mTimeFrozen(false),
	mRealTime(0),
	refdef(nullptr)
{}

void SFxHelper::ReInit(refdef_t* pRefdef)
{
	mTime = 0;
	mOldTime = 0;
	mFrameTime = 0;
	mTimeFrozen = false;
	refdef = pRefdef;
#endif
}

//------------------------------------------------------
void SFxHelper::Print(const char* msg, ...)
{
#ifdef SP_GAME
#ifndef FINAL_BUILD

	va_list		argptr;
	char		text[1024];

	va_start(argptr, msg);
	Q_vsnprintf(text, sizeof(text), msg, argptr);
	va_end(argptr);

	gi.Printf(text);

#endif
}

//------------------------------------------------------
void SFxHelper::AdjustTime(int frametime)
{
	if (fx_freeze.integer || frametime <= 0)
	{
		// Allow no time progression when we are paused.
		mFrameTime = 0;
		mFloatFrameTime = 0.0f;
	}
	else
	{
		if (!cg_paused.integer)
		{
			if (frametime > 300) // hack for returning from paused and time bursts
			{
				frametime = 300;
			}

			mFrameTime = frametime;
			mFloatFrameTime = mFrameTime * 0.001f;
			mTime += mFrameTime;
		}
	}
}

//------------------------------------------------------
int SFxHelper::OpenFile(const char* file, fileHandle_t* fh, int mode)
{
	return cgi_FS_FOpenFile(file, fh, FS_READ);
}

//------------------------------------------------------
int SFxHelper::ReadFile(void* data, const int len, const fileHandle_t fh)
{
	return cgi_FS_Read(data, len, fh);
}

//------------------------------------------------------
void SFxHelper::CloseFile(const fileHandle_t fh)
{
	cgi_FS_FCloseFile(fh);
}

//------------------------------------------------------
void SFxHelper::PlaySound(const vec3_t org, const int entityNum, const int entchannel, const int sfxHandle)
{
	cgi_S_StartSound(org, entityNum, entchannel, sfxHandle);
}

//------------------------------------------------------
void SFxHelper::PlayLocalSound(const int sfxHandle, const int channelNum)
{
	cgi_S_StartLocalSound(sfxHandle, channelNum);
}

//------------------------------------------------------
void SFxHelper::Trace(trace_t* tr, vec3_t start, vec3_t min, vec3_t max,
	vec3_t end, const int skipEntNum, const int flags)
{
	CG_Trace(tr, start, min, max, end, skipEntNum, flags);
}

void SFxHelper::G2Trace(trace_t* tr, vec3_t start, vec3_t min, vec3_t max,
	vec3_t end, const int skipEntNum, const int flags)
{
	//CG_Trace( tr, start, min, max, end, skipEntNum, flags, G2_COLLIDE );
	gi.trace(tr, start, nullptr, nullptr, end, skipEntNum, flags, G2_COLLIDE, 0);
}

//------------------------------------------------------
void SFxHelper::AddFxToScene(const refEntity_t* ent)
{
	cgi_R_AddRefEntityToScene(ent);
}

//------------------------------------------------------
int SFxHelper::RegisterShader(const gsl::cstring_view& shader)
{
	// TODO: it would be nice to change the ABI here to allow for passing of string views
	return cgi_R_RegisterShader(std::string(shader.begin(), shader.end()).c_str());
}

//------------------------------------------------------
int SFxHelper::RegisterSound(const gsl::cstring_view& sound)
{
	// TODO: it would be nice to change the ABI here to allow for passing of string views
	return cgi_S_RegisterSound(std::string(sound.begin(), sound.end()).c_str());
}

//------------------------------------------------------
int SFxHelper::RegisterModel(const gsl::cstring_view& model)
{
	return cgi_R_RegisterModel(std::string(model.begin(), model.end()).c_str());
}

//------------------------------------------------------
void SFxHelper::AddLightToScene(vec3_t org, const float radius, const float red, const float green, const float blue)
{
	cgi_R_AddLightToScene(org, radius, red, green, blue);
}

//------------------------------------------------------
void SFxHelper::AddPolyToScene(const int shader, const int count, const polyVert_t* verts)
{
	cgi_R_AddPolyToScene(shader, count, verts);
}
#else
	va_list argptr;
	char text[1024];

	va_start(argptr, msg);
	Q_vsnprintf(text, sizeof text, msg, argptr);
	va_end(argptr);

	Com_DPrintf(text);
}

//------------------------------------------------------
void SFxHelper::AdjustTime(int frametime)
{
#ifdef _DEBUG
	if (fx_freeze->integer || frametime <= 0)
#else
	if (frametime <= 0)
#endif
	{
		// Allow no time progression when we are paused.
		mFrameTime = 0;
		mRealTime = 0.0f;
	}
	else
	{
		mOldTime = mTime;
		mTime = frametime;
		mFrameTime = mTime - mOldTime;

		mRealTime = mFrameTime * 0.001f;

		/*		mFrameTime = frametime;
				mTime += mFrameTime;
				mRealTime = mFrameTime * 0.001f;*/

				//		mHalfRealTimeSq = mRealTime * mRealTime * 0.5f;
	}
}
#endif

//------------------------------------------------------
void SFxHelper::CameraShake(vec3_t origin, const float intensity, const int radius, const int time)
{
#ifdef SP_GAME
	CG_ExplosionEffects(origin, intensity, radius, time);
}

//------------------------------------------------------
int SFxHelper::GetOriginAxisFromBolt(
	const centity_t& cent,
	const int modelNum,
	const int boltNum,
	vec3_t origin,
	vec3_t axis[3])
{
	// If snapshot is too old, entity is no longer valid
	if ((cg.time - cent.snapShotTime) > 200)
	{
		// you were added more than 200ms ago, so I say you are no longer valid/in our snapshot.
		return 0;
	}

	// Validate game entity pointer
	if (cent.gent == NULL)
	{
		gi.Printf("SFxHelper::GetOriginAxisFromBolt: cent.gent is NULL for ent %d\n", cent.currentState.number);
		return 0;
	}

	// Validate ghoul2 handle
	if (cent.gent->ghoul2.IsValid() == qfalse)
	{
		gi.Printf("SFxHelper::GetOriginAxisFromBolt: ghoul2 invalid for ent %d\n", cent.currentState.number);
		return 0;
	}

	mdxaBone_t bolt_matrix = {};

	// Base angles from lerpAngles
	vec3_t G2Angles{};
	G2Angles[0] = cent.lerpAngles[0];
	G2Angles[1] = cent.lerpAngles[1];
	G2Angles[2] = cent.lerpAngles[2];

	// Players use renderAngles instead of lerpAngles
	if (cent.currentState.eType == ET_PLAYER)
	{
		VectorCopy(cent.renderAngles, G2Angles);

		// Vehicle pitch/roll correction for non-fighter, non-speeder vehicles
		if (cent.gent->s.m_iVehicleNum != 0 &&
			cent.gent->m_pVehicle != NULL &&
			cent.gent->m_pVehicle->m_pVehicleInfo != NULL &&
			cent.gent->m_pVehicle->m_pVehicleInfo->type != VH_FIGHTER &&
			cent.gent->m_pVehicle->m_pVehicleInfo->type != VH_SPEEDER)
		{
			G2Angles[PITCH] = 0.0f;
			G2Angles[ROLL] = 0.0f;
		}
	}

	// Get bolt matrix for this frame
	const int doesBoltExist = gi.G2API_GetBoltMatrix(
		cent.gent->ghoul2,
		modelNum,
		boltNum,
		&bolt_matrix,
		G2Angles,
		cent.lerpOrigin,
		cg.time,
		cgs.model_draw,
		cent.currentState.modelScale
	);

	if (doesBoltExist == 0)
	{
		gi.Printf(
			"SFxHelper::GetOriginAxisFromBolt: bolt %d not found on model %d for ent %d\n",
			boltNum, modelNum, cent.currentState.number);
		return 0;
	}

	// The exhaust effects of the ships were made for MP, where GetBoltMatrix hands the bolt out turned a quarter
	// (column 0 = -column 1, column 1 = column 0). Do the same on a ship's exhaust bolts, or its flames leave sideways,
	// and on its muzzle bolts (the muzzle flashes, played on them as in MP).
	const Vehicle_t* p_veh = cent.gent->m_pVehicle;
	if (p_veh && p_veh->m_pVehicleInfo && p_veh->m_pVehicleInfo->type == VH_FIGHTER
		&& cent.gent->client && cent.gent->client->NPC_class == CLASS_VEHICLE && modelNum == cent.gent->playerModel)
	{
		qboolean ship_bolt = qfalse;
		for (int i = 0; i < MAX_VEHICLE_EXHAUSTS && p_veh->m_iExhaustTag[i] != -1; i++)
		{
			if (p_veh->m_iExhaustTag[i] == boltNum)
			{
				ship_bolt = qtrue;
			}
		}
		for (int i = 0; i < MAX_VEHICLE_MUZZLES; i++)
		{
			if (p_veh->m_iMuzzleTag[i] != -1 && p_veh->m_iMuzzleTag[i] == boltNum)
			{
				ship_bolt = qtrue;
			}
		}
		if (ship_bolt)
		{
			for (auto& row : bolt_matrix.matrix)
			{
				const float temp = row[0];
				row[0] = -row[1];
				row[1] = temp;
			}
		}
	}
#else
	const auto data = reinterpret_cast<TCGCameraShake*>(cl.mSharedMemory);

	VectorCopy(origin, data->mOrigin);
	data->mIntensity = intensity;
	data->mRadius = radius;
	data->mTime = time;

	CGVM_CameraShake();
}

//------------------------------------------------------
qboolean SFxHelper::GetOriginAxisFromBolt(CGhoul2Info_v* pGhoul2, const int mEntNum, const int modelNum,
	const int boltNum, vec3_t /*out*/origin, vec3_t /*out*/axis[3])
{
	mdxaBone_t bolt_matrix;
	const auto data = reinterpret_cast<TCGGetBoltData*>(cl.mSharedMemory);
	data->mEntityNum = mEntNum;
	CGVM_GetLerpData(); //this func will zero out pitch and roll for players, and ride able vehicles

	//Fixme: optimize these VM calls away by storing

	// go away and get me the bolt position for this frame please
	const qboolean doesBoltExist = re->G2API_GetBoltMatrix(*pGhoul2, modelNum, boltNum,
		&bolt_matrix, data->mAngles, data->mOrigin,
		theFxHelper.mOldTime,
		nullptr, data->mScale);

	if (doesBoltExist)
	{
#endif

	// Extract origin from matrix
	origin[0] = bolt_matrix.matrix[0][3];
	origin[1] = bolt_matrix.matrix[1][3];
	origin[2] = bolt_matrix.matrix[2][3];

	// Extract axis (note: axis order matches original code)
	axis[1][0] = bolt_matrix.matrix[0][0];
	axis[1][1] = bolt_matrix.matrix[1][0];
	axis[1][2] = bolt_matrix.matrix[2][0];

	axis[0][0] = bolt_matrix.matrix[0][1];
	axis[0][1] = bolt_matrix.matrix[1][1];
	axis[0][2] = bolt_matrix.matrix[2][1];

	axis[2][0] = bolt_matrix.matrix[0][2];
	axis[2][1] = bolt_matrix.matrix[1][2];
	axis[2][2] = bolt_matrix.matrix[2][2];

#ifdef SP_GAME
	return doesBoltExist;
}
#else
	}
	return doesBoltExist;
}
#endif
