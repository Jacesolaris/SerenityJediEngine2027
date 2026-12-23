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
#include "q_profile.h"
#endif

#include "cgame/cg_media.h"

extern int drawnFx;
extern int mParticles;
extern int mOParticles;
extern int mLines;
extern int mTails;

extern vmCvar_t fx_expensivePhysics;

// Helper function
//-------------------------
static void ClampVec(vec3_t dat, byte* res)
{
	// clamp all vec values, then multiply the normalized values by 255 to maximize the result
	for (int i = 0; i < 3; i++)
	{
		int r = Q_ftol(dat[i] * 255.0f);

		if (r < 0)
		{
			r = 0;
		}
		else if (r > 255)
		{
			r = 255;
		}

		res[i] = static_cast<unsigned char>(r);
	}
}

static void GetOrigin(const int client_id, vec3_t org)
{
	if (client_id >= 0)
	{
		const centity_t* cent = &cg_entities[client_id];

		if (cent && cent->gent && cent->gent->client)
		{
			VectorCopy(cent->gent->client->renderInfo.muzzlePoint, org);
		}
	}
}

static void GetDir(const int client_id, vec3_t org)
{
	if (client_id >= 0)
	{
		const centity_t* cent = &cg_entities[client_id];

		if (cent && cent->gent && cent->gent->client)
		{
			VectorCopy(cent->gent->client->renderInfo.muzzleDir, org);
		}
	}
}

//--------------------------
//
// Base Effect Class
//
//--------------------------

//--------------------------
//
// Derived Particle Class
//
//--------------------------

void CParticle::Die()
{
#else
#include "client/client.h"
#include "client/cl_cgameapi.h"
#include "cgame/FxScheduler.h"
#include "qcommon/cm_public.h"

extern int drawnFx;

//--------------------------
//
// Base Effect Class
//
//--------------------------
CEffect::CEffect(void) : mNext(nullptr), mOrigin1{}, mTimeStart(0), mTimeEnd(0),
mFlags(0),
mMatImpactFX(MATIMPACTFX_NONE),
mMatImpactParm(-1), mMin{}, mMax{}, mImpactFxID(0), mDeathFxID(0),
mSoundRadius(-1),
mSoundVolume(-1)
{
	memset(&mRefEnt, 0, sizeof mRefEnt);
}

//--------------------------
//
// Derived Particle Class
//
//--------------------------

//----------------------------
void CParticle::Init(void)
{
	mRefEnt.radius = 0.0f;
	if (mFlags & FX_PLAYER_VIEW)
	{
		mOrigin1[0] = irand(0, 639);
		mOrigin1[1] = irand(0, 479);
	}
}

//----------------------------
void CParticle::Die(void)
{
#endif
	if (mFlags & FX_DEATH_RUNS_FX && !(mFlags & FX_KILL_ON_IMPACT))
	{
#ifdef SP_GAME
		vec3_t norm = {};

		// Man, this just seems so, like, uncool and stuff...
		VectorSet(norm, Q_flrand(-1.0f, 1.0f), Q_flrand(-1.0f, 1.0f), Q_flrand(-1.0f, 1.0f));
#else
		vec3_t norm;

		// Man, this just seems so, like, uncool and stuff...
		VectorSet(norm, flrand(-1.0f, 1.0f), flrand(-1.0f, 1.0f), flrand(-1.0f, 1.0f));
#endif
		VectorNormalize(norm);

		theFxScheduler.PlayEffect(mDeathFxID, mOrigin1, norm);
	}
}

//----------------------------
#ifdef SP_GAME
bool CParticle::Cull() const
{
	vec3_t dir = {};

	// Get the direction to the view
	VectorSubtract(mOrigin1, cg.refdef.vieworg, dir);

	// Check if it's behind the viewer
	if (DotProduct(cg.refdef.viewaxis[0], dir) < 0)
	{
		return true;
	}

	const float len = VectorLengthSquared(dir);

	// Can't be too close
	if (len < 16 * 16)
	{
		return true;
	}

	return false;
}

//----------------------------
void CParticle::Draw()
{
#else
bool CParticle::Cull(void)
{
	vec3_t dir;

	if (mFlags & FX_PLAYER_VIEW)
	{
		// this will be drawn as a 2D effect so don't cull it
		return false;
	}

	// Get the direction to the view
	VectorSubtract(mOrigin1, theFxHelper.refdef->vieworg, dir);

	// Check if it's behind the viewer
	if (DotProduct(theFxHelper.refdef->viewaxis[0], dir) < 0) // cg.cosHalfFOV * (len - mRadius) )
	{
		return true;
	}

	// don't cull if this is hacked to show up close to the inview wpn
	if (mFlags & FX_DEPTH_HACK)
	{
		return false;
	}
	// Can't be too close
	const float len = VectorLengthSquared(dir);
	if (len < fx_nearCull->value)
	{
		return true;
	}

	return false;
}

//----------------------------
void CParticle::Draw(void)
{
#endif
	if (mFlags & FX_DEPTH_HACK)
	{
		// Not sure if first person needs to be set, but it can't hurt?
		mRefEnt.renderfx |= RF_DEPTHHACK;
	}

#ifndef SP_GAME
	if (mFlags & FX_PLAYER_VIEW)
	{
		vec4_t color{};

		color[0] = mRefEnt.shaderRGBA[0] / 255.0;
		color[1] = mRefEnt.shaderRGBA[1] / 255.0;
		color[2] = mRefEnt.shaderRGBA[2] / 255.0;
		color[3] = mRefEnt.shaderRGBA[3] / 255.0;

		// add this 2D effect to the proper list. it will get drawn after the trap->RenderScene call
		theFxScheduler.Add2DEffect(mOrigin1[0], mOrigin1[1], mRefEnt.radius, mRefEnt.radius, color,
			mRefEnt.customShader);
	}
	else
	{
#endif

	// Add our refEntity to the scene
	VectorCopy(mOrigin1, mRefEnt.origin);
	theFxHelper.AddFxToScene(&mRefEnt);

#ifdef SP_GAME
	drawnFx++;
	mParticles++;
}

//----------------------------
// Update
//----------------------------
bool CParticle::Update()
{
#else
	}
	drawnFx++;
}

//----------------------------
// Update
//----------------------------
bool CParticle::Update(void)
{
#endif
	// Game pausing can cause dumb time things to happen, so kill the effect in this instance
	if (mTimeStart > theFxHelper.mTime)
	{
		return false;
	}

	if (mFlags & FX_RELATIVE)
	{
#ifdef SP_GAME
		if (mClientID < 0 || mClientID >= ENTITYNUM_WORLD)
		{
			// we are somehow not bolted even though the flag is on?
			return false;
		}

		vec3_t org = {};
		vec3_t ax[3] = {};

		// Get our current position and direction
		if (mModelNum >= 0 && mBoltNum >= 0) //bolt style
		{
			const centity_t& cent = cg_entities[mClientID];
			if (!cent.gent || !cent.gent->ghoul2.IsValid())
			{
				return false;
			}

			if (!theFxHelper.GetOriginAxisFromBolt(cent, mModelNum, mBoltNum, org, ax))
			{
				//could not get bolt
				return false;
			}
		}
		else
		{
			//fixme change this to bolt style...
			vec3_t dir = {}, ang = {};

			GetOrigin(mClientID, org);
			GetDir(mClientID, dir);

			vectoangles(dir, ang);
			AngleVectors(ang, ax[0], ax[1], ax[2]);
		}
		vec3_t realVel = {}, realAccel = {};
#else
		if (!re->G2API_IsGhoul2InfovValid(*mGhoul2))
		{
			// the thing we are bolted to is no longer valid, so we may as well just die.
			return false;
		}

		vec3_t org;
		matrix3_t ax;

		// Get our current position and direction
		if (!theFxHelper.GetOriginAxisFromBolt(mGhoul2, mEntNum, mModelNum, mBoltNum, org, ax))
		{
			//could not get bolt
			return false;
		}
		vec3_t realVel, realAccel;
#endif

		VectorMA(org, mOrgOffset[0], ax[0], org);
		VectorMA(org, mOrgOffset[1], ax[1], org);
		VectorMA(org, mOrgOffset[2], ax[2], org);

		const float time = (theFxHelper.mTime - mTimeStart) * 0.001f;
		// calc the real velocity and accel vectors
		VectorScale(ax[0], mVel[0], realVel);
		VectorMA(realVel, mVel[1], ax[1], realVel);
		VectorMA(realVel, mVel[2], ax[2], realVel);
#ifdef SP_GAME
		realVel[2] += 0.5f * mGravity * time;
#endif
		//realVel[2] += 0.5f * mGravity * time;

		VectorScale(ax[0], mAccel[0], realAccel);
		VectorMA(realAccel, mAccel[1], ax[1], realAccel);
		VectorMA(realAccel, mAccel[2], ax[2], realAccel);

		// Get our real velocity at the current time, taking into account the effects of acceleartion.  NOTE: not sure if this is even 100% correct math-wise
		VectorMA(realVel, time, realAccel, realVel);

		// Now move us to where we should be at the given time
		VectorMA(org, time, realVel, mOrigin1);
	}
	else if (mTimeStart < theFxHelper.mTime && UpdateOrigin() == false)
	{
		// we are marked for death
		return false;
	}

	if (!Cull())
	{
		// Only update these if the thing is visible.
		UpdateSize();
		UpdateRGB();
		UpdateAlpha();
		UpdateRotation();

		Draw();
	}

	return true;
}

//----------------------------
// Update Origin
//----------------------------
#ifdef SP_GAME
bool CParticle::UpdateOrigin()
{
	vec3_t new_origin{};
	//	float	ftime, time2;

	UpdateVelocity();

	// Calc the time differences
	//	ftime = theFxHelper.mFrameTime * 0.001f;
	//time2 = ftime * ftime * 0.5f;
	//	time2=0;

	// Predict the new position
	new_origin[0] = mOrigin1[0] + theFxHelper.mFloatFrameTime * mVel[0]; // + time2 * mVel[0];
	new_origin[1] = mOrigin1[1] + theFxHelper.mFloatFrameTime * mVel[1]; // + time2 * mVel[1];
	new_origin[2] = mOrigin1[2] + theFxHelper.mFloatFrameTime * mVel[2]; // + time2 * mVel[2];

	// Only perform physics if this object is tagged to do so
	if (mFlags & FX_APPLY_PHYSICS)
	{
		bool solid = false;

		if (mFlags & FX_EXPENSIVE_PHYSICS
			&& fx_expensivePhysics.integer)
		{
			solid = true; // by setting this to true, we force a real trace to happen
		}
		else
		{
			// if this returns solid, we need to do a trace
			PROFILE_ZONE("FX: particle contents check");
			solid = !!(CG_PointContents(new_origin, ENTITYNUM_WORLD) & (MASK_SHOT | CONTENTS_WATER));
		}

		if (solid)
		{
			trace_t trace;
			PROFILE_ZONE("FX: particle collision trace");
#else
bool CParticle::UpdateOrigin(void)
{
	vec3_t new_origin{};

	VectorMA(mVel, theFxHelper.mRealTime, mAccel, mVel);

	// Predict the new position
	new_origin[0] = mOrigin1[0] + theFxHelper.mRealTime * mVel[0]; // + (theFxHelper.mHalfRealTimeSq * mVel[0]);
	new_origin[1] = mOrigin1[1] + theFxHelper.mRealTime * mVel[1]; // + (theFxHelper.mHalfRealTimeSq * mVel[1]);
	new_origin[2] = mOrigin1[2] + theFxHelper.mRealTime * mVel[2]; // + (theFxHelper.mHalfRealTimeSq * mVel[2]);

	// Only perform physics if this object is tagged to do so
	if (mFlags & FX_APPLY_PHYSICS && !(mFlags & FX_PLAYER_VIEW))
	{
		// kjk Q-0076: usePhysics alone never collided in MP (blood sparks fell through floors); check the
		// point like SP does and trace when it lands in something solid.
		if (mFlags & FX_EXPENSIVE_PHYSICS || (CM_PointContents(new_origin, 0) & MASK_SOLID))
		{
			trace_t trace;
#endif

			if (mFlags & FX_USE_BBOX)
			{
				if (mFlags & FX_GHOUL2_TRACE)
				{
#ifdef SP_GAME
					PROFILE_ZONE("FX: trace bbox ghoul2");
					theFxHelper.G2Trace(&trace, mOrigin1, mMin, mMax, new_origin, ENTITYNUM_NONE,
						MASK_SHOT | CONTENTS_WATER);
				}
				else
				{
					PROFILE_ZONE("FX: trace bbox");
					theFxHelper.Trace(&trace, mOrigin1, mMin, mMax, new_origin, -1, MASK_SHOT | CONTENTS_WATER);
				}
			}
			else
			{
				if (mFlags & FX_GHOUL2_TRACE)
				{
					PROFILE_ZONE("FX: trace point ghoul2");
					theFxHelper.G2Trace(&trace, mOrigin1, nullptr, nullptr, new_origin, ENTITYNUM_NONE,
						MASK_SHOT | CONTENTS_WATER);
				}
				else
				{
					PROFILE_ZONE("FX: trace point");
					theFxHelper.Trace(&trace, mOrigin1, nullptr, nullptr, new_origin, -1, MASK_SHOT | CONTENTS_WATER);
				}
			}

			if (trace.startsolid || trace.allsolid || trace.fraction == 1.0)
			{
			}
			else
			{
#else
					theFxHelper.G2Trace(trace, mOrigin1, mMin, mMax, new_origin, -1, MASK_SOLID);
				}
				else
				{
					theFxHelper.Trace(trace, mOrigin1, mMin, mMax, new_origin, -1, MASK_SOLID);
				}
			}
			else
			{
				if (mFlags & FX_GHOUL2_TRACE)
				{
					theFxHelper.G2Trace(trace, mOrigin1, nullptr, nullptr, new_origin, -1, MASK_PLAYERSOLID);
				}
				else
				{
					theFxHelper.Trace(trace, mOrigin1, nullptr, nullptr, new_origin, -1, MASK_SOLID);
				}
			}

			// Hit something
			if (trace.startsolid || trace.allsolid)
			{
				VectorClear(mVel);
				VectorClear(mAccel);

				if (mFlags & FX_GHOUL2_TRACE && mFlags & FX_IMPACT_RUNS_FX)
				{
					static vec3_t bsNormal = { 0, 1, 0 };

					theFxScheduler.PlayEffect(mImpactFxID, trace.endpos, bsNormal);
				}

				mFlags &= ~(FX_APPLY_PHYSICS | FX_IMPACT_RUNS_FX);

				return true;
			}
			if (trace.fraction < 1.0f) //&& !trace.startsolid && !trace.allsolid )
			{
#endif
				// Hit something
				if (mFlags & FX_IMPACT_RUNS_FX && !(trace.surfaceFlags & SURF_NOIMPACT))
				{
					theFxScheduler.PlayEffect(mImpactFxID, trace.endpos, trace.plane.normal);
				}

#ifndef SP_GAME
				// may need to interact with the material type we hit
				theFxScheduler.MaterialImpact(&trace, this);
#endif

				if (mFlags & FX_KILL_ON_IMPACT)
				{
					// time to die
					return false;
				}

#ifdef SP_GAME
				VectorMA(mVel, theFxHelper.mFloatFrameTime * trace.fraction, mAccel, mVel);
#else
				VectorMA(mVel, theFxHelper.mRealTime * trace.fraction, mAccel, mVel);
#endif

				const float dot = DotProduct(mVel, trace.plane.normal);

#ifdef SP_GAME
				VectorMA(mVel, -2 * dot, trace.plane.normal, mVel);

				VectorScale(mVel, mElasticity, mVel);

				// If the velocity is too low, make it stop moving, rotating, and turn off physics to avoid
				//	doing expensive operations when they aren't needed
				if (trace.plane.normal[2] > 0 && mVel[2] < 4)
				{
#else
				VectorMA(mVel, -2.0f * dot, trace.plane.normal, mVel);

				VectorScale(mVel, mElasticity, mVel);
				mElasticity *= 0.5f;

				// If the velocity is too low, make it stop moving, rotating, and turn off physics to avoid
				//	doing expensive operations when they aren't needed
				//if ( trace.plane.normal[2] > 0.33f && mVel[2] < 10.0f )
				if (VectorLengthSquared(mVel) < 100.0f)
				{
#endif
					VectorClear(mVel);
					VectorClear(mAccel);

					mFlags &= ~(FX_APPLY_PHYSICS | FX_IMPACT_RUNS_FX);
				}

				// Set the origin to the exact impact point
#ifdef SP_GAME
				VectorCopy(trace.endpos, mOrigin1);
#else
				VectorMA(trace.endpos, 1.0f, trace.plane.normal, mOrigin1);
#endif
				return true;
			}
		}
	}

	// No physics were done to this object, move it
	VectorCopy(new_origin, mOrigin1);

#ifdef SP_GAME
	return true;
}

//----------------------------
// Update Size
//----------------------------
void CParticle::UpdateSize()
{
#else
	if (mFlags & FX_PLAYER_VIEW)
	{
		if (mOrigin1[0] < 0 || mOrigin1[0] > 639 || mOrigin1[1] < 0 || mOrigin1[1] > 479)
		{
			return false;
		}
	}

	return true;
}

//----------------------------
// Update Size
//----------------------------
void CParticle::UpdateSize(void)
{
#endif
	// completely biased towards start if it doesn't get overridden
	float perc1 = 1.0f, perc2 = 1.0f;

	if (mFlags & FX_SIZE_LINEAR)
	{
		// calculate element biasing
		perc1 = 1.0f - static_cast<float>(theFxHelper.mTime - mTimeStart)
			/ static_cast<float>(mTimeEnd - mTimeStart);
	}

	// We can combine FX_LINEAR with _either_ FX_NONLINEAR, FX_WAVE, or FX_CLAMP
	if ((mFlags & FX_SIZE_PARM_MASK) == FX_SIZE_NONLINEAR)
	{
		if (theFxHelper.mTime > mSizeParm)
		{
			// get percent done, using parm as the start of the non-linear fade
			perc2 = 1.0f - (theFxHelper.mTime - mSizeParm)
				/ (mTimeEnd - mSizeParm);
		}

		if (mFlags & FX_SIZE_LINEAR)
		{
			// do an even blend
			perc1 = perc1 * 0.5f + perc2 * 0.5f;
		}
		else
		{
			// just copy it over...sigh
			perc1 = perc2;
		}
	}
	else if ((mFlags & FX_SIZE_PARM_MASK) == FX_SIZE_WAVE)
	{
		// wave gen, with parm being the frequency multiplier
#ifdef SP_GAME
		perc1 = perc1 * cos((theFxHelper.mTime - mTimeStart) * mSizeParm);
#else
		perc1 = perc1 * cosf((theFxHelper.mTime - mTimeStart) * mSizeParm);
#endif
	}
	else if ((mFlags & FX_SIZE_PARM_MASK) == FX_SIZE_CLAMP)
	{
		if (theFxHelper.mTime < mSizeParm)
		{
			// get percent done, using parm as the start of the non-linear fade
			perc2 = (mSizeParm - theFxHelper.mTime)
				/ (mSizeParm - mTimeStart);
		}
		else
		{
			perc2 = 0.0f; // make it full size??
		}

		if (mFlags & FX_SIZE_LINEAR)
		{
			// do an even blend
			perc1 = perc1 * 0.5f + perc2 * 0.5f;
		}
		else
		{
			// just copy it over...sigh
			perc1 = perc2;
		}
	}

	// If needed, RAND can coexist with linear and either non-linear or wave.
	if (mFlags & FX_SIZE_RAND)
	{
		// Random simply modulates the existing value
#ifdef SP_GAME
		perc1 = Q_flrand(0.0f, 1.0f) * perc1;
#else
		perc1 = flrand(0.0f, perc1);
#endif
	}

	mRefEnt.radius = mSizeStart * perc1 + mSizeEnd * (1.0f - perc1);
}

#ifdef SP_GAME
//----------------------------
// Update RGB
//----------------------------
void CParticle::UpdateRGB()
{
	// completely biased towards start if it doesn't get overridden
	float perc1 = 1.0f, perc2 = 1.0f;
	vec3_t res = {};
#else
static void ClampRGB(const vec3_t in, byte* out)
{
	for (int i = 0; i < 3; i++)
	{
		int r = Q_ftol(in[i] * 255.0f);

		if (r < 0)
			r = 0;
		else if (r > 255)
			r = 255;

		out[i] = static_cast<byte>(r);
	}
}

//----------------------------
// Update RGB
//----------------------------
void CParticle::UpdateRGB(void)
{
	// completely biased towards start if it doesn't get overridden
	float perc1 = 1.0f, perc2 = 1.0f;
	vec3_t res;
#endif

	if (mFlags & FX_RGB_LINEAR)
	{
		// calculate element biasing
		perc1 = 1.0f - static_cast<float>(theFxHelper.mTime - mTimeStart)
			/ static_cast<float>(mTimeEnd - mTimeStart);
	}

	// We can combine FX_LINEAR with _either_ FX_NONLINEAR, FX_WAVE, or FX_CLAMP
	if ((mFlags & FX_RGB_PARM_MASK) == FX_RGB_NONLINEAR)
	{
		if (theFxHelper.mTime > mRGBParm)
		{
			// get percent done, using parm as the start of the non-linear fade
			perc2 = 1.0f - (theFxHelper.mTime - mRGBParm)
				/ (mTimeEnd - mRGBParm);
		}

		if (mFlags & FX_RGB_LINEAR)
		{
			// do an even blend
			perc1 = perc1 * 0.5f + perc2 * 0.5f;
		}
		else
		{
			// just copy it over...sigh
			perc1 = perc2;
		}
	}
	else if ((mFlags & FX_RGB_PARM_MASK) == FX_RGB_WAVE)
	{
		// wave gen, with parm being the frequency multiplier
#ifdef SP_GAME
		perc1 = perc1 * cos((theFxHelper.mTime - mTimeStart) * mRGBParm);
#else
		perc1 = perc1 * cosf((theFxHelper.mTime - mTimeStart) * mRGBParm);
#endif
	}
	else if ((mFlags & FX_RGB_PARM_MASK) == FX_RGB_CLAMP)
	{
		if (theFxHelper.mTime < mRGBParm)
		{
			// get percent done, using parm as the start of the non-linear fade
			perc2 = (mRGBParm - theFxHelper.mTime)
				/ (mRGBParm - mTimeStart);
		}
		else
		{
			perc2 = 0.0f; // make it full size??
		}

		if (mFlags & FX_RGB_LINEAR)
		{
			// do an even blend
			perc1 = perc1 * 0.5f + perc2 * 0.5f;
		}
		else
		{
			// just copy it over...sigh
			perc1 = perc2;
		}
	}

	// If needed, RAND can coexist with linear and either non-linear or wave.
	if (mFlags & FX_RGB_RAND)
	{
		// Random simply modulates the existing value
#ifdef SP_GAME
		perc1 = Q_flrand(0.0f, 1.0f) * perc1;
	}

	// Now get the correct color
	VectorScale(mRGBStart, perc1, res);
	VectorMA(res, 1.0f - perc1, mRGBEnd, mRefEnt.angles);
	// angles is a temp storage, will get clamped to a byte in the UpdateAlpha section
}

//----------------------------
// Update Alpha
//----------------------------
void CParticle::UpdateAlpha()
{
#else
		perc1 = flrand(0.0f, perc1);
	}

	// Now get the correct color
	VectorScale(mRGBStart, perc1, res);
	VectorMA(res, 1.0f - perc1, mRGBEnd, res);

	ClampRGB(res, reinterpret_cast<byte*>(&mRefEnt.shaderRGBA));
}

//----------------------------
// Update Alpha
//----------------------------
void CParticle::UpdateAlpha(void)
{
#endif
	// completely biased towards start if it doesn't get overridden
	float perc1 = 1.0f, perc2 = 1.0f;

	if (mFlags & FX_ALPHA_LINEAR)
	{
		// calculate element biasing
		perc1 = 1.0f - static_cast<float>(theFxHelper.mTime - mTimeStart)
			/ static_cast<float>(mTimeEnd - mTimeStart);
	}

	// We can combine FX_LINEAR with _either_ FX_NONLINEAR, FX_WAVE, or FX_CLAMP
	if ((mFlags & FX_ALPHA_PARM_MASK) == FX_ALPHA_NONLINEAR)
	{
		if (theFxHelper.mTime > mAlphaParm)
		{
			// get percent done, using parm as the start of the non-linear fade
			perc2 = 1.0f - (theFxHelper.mTime - mAlphaParm)
				/ (mTimeEnd - mAlphaParm);
		}

		if (mFlags & FX_ALPHA_LINEAR)
		{
			// do an even blend
			perc1 = perc1 * 0.5f + perc2 * 0.5f;
		}
		else
		{
			// just copy it over...sigh
			perc1 = perc2;
		}
	}
	else if ((mFlags & FX_ALPHA_PARM_MASK) == FX_ALPHA_WAVE)
	{
		// wave gen, with parm being the frequency multiplier
#ifdef SP_GAME
		perc1 = perc1 * cos((theFxHelper.mTime - mTimeStart) * mAlphaParm);
	}
	else if ((mFlags & FX_ALPHA_PARM_MASK) == FX_ALPHA_CLAMP)
	{
#else
		perc1 = perc1 * cosf((theFxHelper.mTime - mTimeStart) * mAlphaParm);
	}
	else if ((mFlags & FX_ALPHA_PARM_MASK) == FX_RGB_LINEAR)
	{
#endif
		if (theFxHelper.mTime < mAlphaParm)
		{
			// get percent done, using parm as the start of the non-linear fade
			perc2 = (mAlphaParm - theFxHelper.mTime)
				/ (mAlphaParm - mTimeStart);
		}
		else
		{
			perc2 = 0.0f; // make it full size??
		}

		if (mFlags & FX_ALPHA_LINEAR)
		{
			// do an even blend
			perc1 = perc1 * 0.5f + perc2 * 0.5f;
		}
		else
		{
			// just copy it over...sigh
			perc1 = perc2;
		}
	}

	perc1 = mAlphaStart * perc1 + mAlphaEnd * (1.0f - perc1);

	// We should be in the right range, but clamp to ensure
#ifdef SP_GAME
	if (perc1 < 0.0f)
	{
		perc1 = 0.0f;
	}
	else if (perc1 > 1.0f)
	{
		perc1 = 1.0f;
	}

	// If needed, RAND can coexist with linear and either non-linear or wave.
	if (mFlags & FX_ALPHA_RAND)
	{
		// Random simply modulates the existing value
		perc1 = Q_flrand(0.0f, 1.0f) * perc1;
	}

	if (mFlags & FX_USE_ALPHA)
	{
		// should use this when using art that has an alpha channel
		ClampVec(mRefEnt.angles, reinterpret_cast<byte*>(&mRefEnt.shaderRGBA));
		mRefEnt.shaderRGBA[3] = static_cast<byte>(perc1 * 0xff);
	}
	else
	{
		// Modulate the rgb fields by the alpha value to do the fade, works fine for additive blending
		VectorScale(mRefEnt.angles, perc1, mRefEnt.angles);
		ClampVec(mRefEnt.angles, reinterpret_cast<byte*>(&mRefEnt.shaderRGBA));
	}
}

//--------------------------------
//
// Derived Oriented Particle Class
//
//--------------------------------

//----------------------------
bool COrientedParticle::Cull() const
{
	vec3_t dir = {};

	// Get the direction to the view
	VectorSubtract(mOrigin1, cg.refdef.vieworg, dir);

	// Check if it's behind the viewer
	if (DotProduct(cg.refdef.viewaxis[0], dir) < 0)
	{
		return true;
	}

	const float len = VectorLengthSquared(dir);

	// Can't be too close
	if (len < 24 * 24)
	{
		return true;
	}

	return false;
}

//----------------------------
void COrientedParticle::Draw()
{
#else
	perc1 = Com_Clamp(0.0f, 1.0f, perc1);

	// If needed, RAND can coexist with linear and either non-linear or wave.
	if (mFlags & FX_ALPHA_RAND)
	{
		// Random simply modulates the existing value
		perc1 = flrand(0.0f, perc1);
	}

	const int alpha = Com_Clamp(0, 255, perc1 * 255.0f);
	if (mFlags & FX_USE_ALPHA)
	{
		// should use this when using art that has an alpha channel
		mRefEnt.shaderRGBA[3] = static_cast<byte>(alpha);
	}
	else
	{
		// Modulate the rgb fields by the alpha value to do the fade, works fine for additive blending
		mRefEnt.shaderRGBA[0] = static_cast<int>(mRefEnt.shaderRGBA[0]) * alpha >> 8;
		mRefEnt.shaderRGBA[1] = static_cast<int>(mRefEnt.shaderRGBA[1]) * alpha >> 8;
		mRefEnt.shaderRGBA[2] = static_cast<int>(mRefEnt.shaderRGBA[2]) * alpha >> 8;
	}
}

//--------------------------
void CParticle::UpdateRotation(void)
{
	mRefEnt.rotation += theFxHelper.mFrameTime * 0.01f * mRotationDelta;
	mRotationDelta *= 1.0f - theFxHelper.mFrameTime * 0.0007f; // decay rotationDelta
}

//--------------------------------
//
// Derived Oriented Particle Class
//
//--------------------------------
COrientedParticle::COrientedParticle(void) : mNormal{}
{
	mRefEnt.reType = RT_ORIENTED_QUAD;
}

//----------------------------
bool COrientedParticle::Cull(void)
{
	vec3_t dir;
	//	float	len;

	// Get the direction to the view
	VectorSubtract(mOrigin1, theFxHelper.refdef->vieworg, dir);

	// Check if it's behind the viewer
	if (DotProduct(theFxHelper.refdef->viewaxis[0], dir) < 0)
	{
		return true;
	}

	//	len = VectorLengthSquared( dir );

	// don't cull stuff that's associated with inview wpns
	if (mFlags & FX_DEPTH_HACK)
	{
		return false;
	}
	// Can't be too close
	//	if ( len < fx_nearCull->value * fx_nearCull->value)
	//	{
	//		return true;
	//	}

	return false;
}

//----------------------------
void COrientedParticle::Draw(void)
{
#endif
	if (mFlags & FX_DEPTH_HACK)
	{
		// Not sure if first person needs to be set
		mRefEnt.renderfx |= RF_DEPTHHACK;
	}

	// Add our refEntity to the scene
	VectorCopy(mOrigin1, mRefEnt.origin);
#ifdef SP_GAME
	VectorCopy(mNormal, mRefEnt.axis[0]);
#else
	if (!(mFlags & FX_RELATIVE))
	{
		VectorCopy(mNormal, mRefEnt.axis[0]);
		MakeNormalVectors(mRefEnt.axis[0], mRefEnt.axis[1], mRefEnt.axis[2]);
	}
#endif
	theFxHelper.AddFxToScene(&mRefEnt);

	drawnFx++;
#ifdef SP_GAME
	mOParticles++;
}

//----------------------------
// Update
//----------------------------
bool COrientedParticle::Update()
{
#else
}

//----------------------------
// Update
//----------------------------
bool COrientedParticle::Update(void)
{
#endif
	// Game pausing can cause dumb time things to happen, so kill the effect in this instance
	if (mTimeStart > theFxHelper.mTime)
	{
		return false;
	}

	if (mFlags & FX_RELATIVE)
	{
#ifdef SP_GAME
		if (mClientID < 0 || mClientID >= ENTITYNUM_WORLD)
		{
			// we are somehow not bolted even though the flag is on?
			return false;
		}

		vec3_t org = {};
		vec3_t ax[3] = {};

		// Get our current position and direction
		if (mModelNum >= 0 && mBoltNum >= 0) //bolt style
		{
			const centity_t& cent = cg_entities[mClientID];
			if (!cent.gent || !cent.gent->ghoul2.IsValid())
			{
				return false;
			}

			if (!theFxHelper.GetOriginAxisFromBolt(cent, mModelNum, mBoltNum, org, ax))
			{
				//could not get bolt
				return false;
			}
		}
		else
		{
			//fixme change this to bolt style...
			vec3_t dir = {}, ang = {};

			GetOrigin(mClientID, org);
			GetDir(mClientID, dir);

			vectoangles(dir, ang);
			AngleVectors(ang, ax[0], ax[1], ax[2]);
		}
		vec3_t realVel = {}, realAccel = {};
#else
		if (!re->G2API_IsGhoul2InfovValid(*mGhoul2))
		{
			// the thing we are bolted to is no longer valid, so we may as well just die.
			return false;
		}
		vec3_t org;
		matrix3_t ax;

		// Get our current position and direction
		if (!theFxHelper.GetOriginAxisFromBolt(mGhoul2, mEntNum, mModelNum, mBoltNum, org, ax))
		{
			//could not get bolt
			return false;
		}
		vec3_t realVel, realAccel;
#endif

		VectorMA(org, mOrgOffset[0], ax[0], org);
		VectorMA(org, mOrgOffset[1], ax[1], org);
		VectorMA(org, mOrgOffset[2], ax[2], org);

		const float time = (theFxHelper.mTime - mTimeStart) * 0.001f;
		// calc the real velocity and accel vectors
		VectorScale(ax[0], mVel[0], realVel);
		VectorMA(realVel, mVel[1], ax[1], realVel);
		VectorMA(realVel, mVel[2], ax[2], realVel);
#ifdef SP_GAME
		realVel[2] += 0.5f * mGravity * time;
#endif
		//		realVel[2] += 0.5f * mGravity * time;

		VectorScale(ax[0], mAccel[0], realAccel);
		VectorMA(realAccel, mAccel[1], ax[1], realAccel);
		VectorMA(realAccel, mAccel[2], ax[2], realAccel);

		// Get our real velocity at the current time, taking into account the effects of acceleartion.  NOTE: not sure if this is even 100% correct math-wise
		VectorMA(realVel, time, realAccel, realVel);

		// Now move us to where we should be at the given time
		VectorMA(org, time, realVel, mOrigin1);

		//use the normalOffset and add that to the actual normal of the bolt
		//NOTE: not tested!!!
#ifdef SP_GAME
		vec3_t boltAngles = {}, offsetAngles = {}, transformedAngles = {};
		vectoangles(ax[0], boltAngles);
		vectoangles(mNormalOffset, offsetAngles);
		VectorAdd(boltAngles, offsetAngles, transformedAngles);
		AngleVectors(transformedAngles, mNormal, nullptr, nullptr);
#else
		VectorCopy(ax[0], mRefEnt.axis[0]);
		VectorCopy(ax[1], mRefEnt.axis[1]);
		VectorCopy(ax[2], mRefEnt.axis[2]);

		//vec3_t	offsetAngles;
		//VectorSet( offsetAngles, 0, 90, 90 );

		matrix3_t offsetAxis;
		//NOTE: mNormal is actually PITCH YAW and ROLL offsets
		AnglesToAxis(mNormal, offsetAxis);
		MatrixMultiply(offsetAxis, ax, mRefEnt.axis);
#endif
	}
	else if (mTimeStart < theFxHelper.mTime && UpdateOrigin() == false)
	{
		// we are marked for death
		return false;
	}

	if (!Cull())
	{
		// Only update these if the thing is visible.
		UpdateSize();
		UpdateRGB();
		UpdateAlpha();
		UpdateRotation();

		Draw();
	}

	return true;
}

#ifdef SP_GAME
//----------------------------
//
// Derived Line Class
//
//----------------------------

//----------------------------
void CLine::Draw()
{
#else
//----------------------------
//
// Derived Line Class
//
//----------------------------
CLine::CLine(void) : mOrigin2{}
{
	mRefEnt.reType = RT_LINE;
}

//----------------------------
void CLine::Draw(void)
{
#endif
	if (mFlags & FX_DEPTH_HACK)
	{
		// Not sure if first person needs to be set, but it can't hurt?
		mRefEnt.renderfx |= RF_DEPTHHACK;
	}

	VectorCopy(mOrigin1, mRefEnt.origin);
	VectorCopy(mOrigin2, mRefEnt.oldorigin);

	theFxHelper.AddFxToScene(&mRefEnt);

	drawnFx++;
#ifdef SP_GAME
	mLines++;
}

//----------------------------
bool CLine::Update()
{
#else
}

//----------------------------
bool CLine::Update(void)
{
#endif
	// Game pausing can cause dumb time things to happen, so kill the effect in this instance
	if (mTimeStart > theFxHelper.mTime)
	{
		return false;
	}

	if (mFlags & FX_RELATIVE)
	{
#ifdef SP_GAME
		if (mClientID < 0 || mClientID >= ENTITYNUM_WORLD)
		{
			// we are somehow not bolted even though the flag is on?
			return false;
		}

		vec3_t ax[3] = {};
		// Get our current position and direction
		if (mModelNum >= 0 && mBoltNum >= 0) //bolt style
		{
			const centity_t& cent = cg_entities[mClientID];
			if (!cent.gent || !cent.gent->ghoul2.IsValid())
			{
				return false;
			}

			if (!theFxHelper.GetOriginAxisFromBolt(cent, mModelNum, mBoltNum, mOrigin1, ax))
			{
				//could not get bolt
				return false;
			}
		}
		else
		{
			//fixme change this to bolt style...
			// Get our current position and direction
			GetOrigin(mClientID, mOrigin1);
			GetDir(mClientID, ax[0]);
		}
#else
		if (!re->G2API_IsGhoul2InfovValid(*mGhoul2))
		{
			// the thing we are bolted to is no longer valid, so we may as well just die.
			return false;
		}

		matrix3_t ax;
		// Get our current position and direction
		if (!theFxHelper.GetOriginAxisFromBolt(mGhoul2, mEntNum, mModelNum, mBoltNum, mOrigin1, ax))
		{
			//could not get bolt
			return false;
		}
#endif

		VectorAdd(mOrigin1, mOrgOffset, mOrigin1); //add the offset to the bolt point

#ifdef SP_GAME
		trace_t trace;
		if (mFlags & FX_APPLY_PHYSICS)
		{
			vec3_t end = {};
			VectorMA(mOrigin1, 2048, ax[0], end);

			theFxHelper.Trace(&trace, mOrigin1, nullptr, nullptr, end, mClientID, MASK_SHOT);

			VectorCopy(trace.endpos, mOrigin2);

			if (mImpactFxID > 0)
			{
#else
		if (mFlags & FX_APPLY_PHYSICS)
		{
			// SP's traced line (the scepter beam, 2026-10-24): it runs from the bolt until it hits something, up to
			// 2048, and plays its impact effect there. MP never had this, so the line had no length. Along ax[0], as
			// in SP (the bolt matrices and the axis set-up are the same in both)
			vec3_t dir, end;
			trace_t trace;

			VectorCopy(ax[0], dir);
			VectorMA(mOrigin1, 2048.0f, dir, end);
			theFxHelper.Trace(trace, mOrigin1, nullptr, nullptr, end, mEntNum, MASK_SHOT);
			VectorCopy(trace.endpos, mOrigin2);

			if (mImpactFxID > 0 && trace.fraction < 1.0f)
			{
#endif
				theFxScheduler.PlayEffect(mImpactFxID, trace.endpos, trace.plane.normal);
			}
		}
		else
		{
			VectorMA(mOrigin1, mVel[0], ax[0], mOrigin2);
			VectorMA(mOrigin2, mVel[1], ax[1], mOrigin2);
			VectorMA(mOrigin2, mVel[2], ax[2], mOrigin2);
		}
	}

#ifndef SP_GAME
	if (!Cull())
	{
#endif
		// Only update these if the thing is visible.
	UpdateSize();
	UpdateRGB();
	UpdateAlpha();

	Draw();

#ifdef SP_GAME
	return true;
}

//----------------------------
//
// Derived Electricity Class
//
//----------------------------
void CElectricity::Initialize()
{
	mRefEnt.frame = Q_flrand(0.0f, 1.0f) * 1265536;
	mRefEnt.endTime = cg.time + (mTimeEnd - mTimeStart);
#else
	}

	return true;
}

//----------------------------
//
// Derived Electricity Class
//
//----------------------------
CElectricity::CElectricity(void) : mChaos(0)
{
	mRefEnt.reType = RT_ELECTRICITY;
}

//----------------------------
void CElectricity::Initialize(void)
{
	mRefEnt.frame = flrand(0.0f, 1.0f) * 1265536.0f;
	mRefEnt.axis[0][2] = theFxHelper.mTime + (mTimeEnd - mTimeStart); // endtime
#endif

	if (mFlags & FX_DEPTH_HACK)
	{
		mRefEnt.renderfx |= RF_DEPTHHACK;
	}

	if (mFlags & FX_BRANCH)
	{
		mRefEnt.renderfx |= RF_FORKED;
	}

	if (mFlags & FX_TAPER)
	{
		mRefEnt.renderfx |= RF_TAPERED;
	}

	if (mFlags & FX_GROW)
	{
		mRefEnt.renderfx |= RF_GROW;
	}
}

//----------------------------
#ifdef SP_GAME
void CElectricity::Draw()
{
#else
void CElectricity::Draw(void)
{
#endif
	VectorCopy(mOrigin1, mRefEnt.origin);
	VectorCopy(mOrigin2, mRefEnt.oldorigin);
#ifdef SP_GAME
	mRefEnt.angles[0] = mChaos;
	mRefEnt.angles[1] = mTimeEnd - mTimeStart;
#else
	mRefEnt.axis[0][0] = mChaos;
	mRefEnt.axis[0][1] = mTimeEnd - mTimeStart;
#endif

	theFxHelper.AddFxToScene(&mRefEnt);

	drawnFx++;
#ifdef SP_GAME
	mLines++; // NOT REALLY A LINE!
}

//----------------------------
bool CElectricity::Update()
{
#else
}

//----------------------------
bool CElectricity::Update(void)
{
#endif
	// Game pausing can cause dumb time things to happen, so kill the effect in this instance
	if (mTimeStart > theFxHelper.mTime)
	{
		return false;
	}

	//Handle Relative and Bolted Effects
	if (mFlags & FX_RELATIVE)
	{
#ifdef SP_GAME
		//add mOrgOffset to bolt position and store in mOrigin1
		if (mClientID < 0 || mClientID >= ENTITYNUM_WORLD)
		{
			// we are somehow not bolted even though the flag is on?
			return false;
		}

		vec3_t ax[3] = {};
		// Get our current position and direction
		if (mModelNum >= 0 && mBoltNum >= 0) //bolt style
		{
			const centity_t& cent = cg_entities[mClientID];
			if (!cent.gent || !cent.gent->ghoul2.IsValid())
			{
				return false;
			}

			if (!theFxHelper.GetOriginAxisFromBolt(cent, mModelNum, mBoltNum, mOrigin1, ax))
			{
				//could not get bolt
				return false;
			}
		}
		else
		{
			//fixme change this to bolt style...
			// Get our current position and direction
			GetOrigin(mClientID, mOrigin1);
			GetDir(mClientID, ax[0]);
		}
#else
		if (!re->G2API_IsGhoul2InfovValid(*mGhoul2))
		{
			// the thing we are bolted to is no longer valid, so we may as well just die.
			return false;
		}

		matrix3_t ax;
		// Get our current position and direction
		if (!theFxHelper.GetOriginAxisFromBolt(mGhoul2, mEntNum, mModelNum, mBoltNum, mOrigin1, ax))
		{
			//could not get bolt
			return false;
		}
#endif

		//add the offset to the bolt point
		VectorAdd(mOrigin1, mOrgOffset, mOrigin1); //add the offset to the bolt point

		//add the endpoint offset to the start to get the final offset
		VectorMA(mOrigin1, mVel[0], ax[0], mOrigin2);
		VectorMA(mOrigin2, mVel[1], ax[1], mOrigin2);
		VectorMA(mOrigin2, mVel[2], ax[2], mOrigin2);
	}

#ifndef SP_GAME
	if (!Cull())
	{
#endif
	//else just uses the static origin1 & origin2 as start and end
	UpdateSize();
	UpdateRGB();
	UpdateAlpha();

	Draw();

#ifdef SP_GAME
	return true;
}

//----------------------------
//
// Derived Tail Class
//
//----------------------------
bool CTail::Cull() const
{
	vec3_t dir = {};

	// Get the direction to the view
	VectorSubtract(mOrigin1, cg.refdef.vieworg, dir);

	// Check if it's behind the viewer
	if (DotProduct(cg.refdef.viewaxis[0], dir) < 0)
	{
		return true;
	}

	return false;
}

//----------------------------
void CTail::Draw()
{
#else
	}

	return true;
}

//----------------------------
//
// Derived Tail Class
//
//----------------------------
CTail::CTail(void) : mOldOrigin{}, mLengthStart(0), mLengthEnd(0), mLengthParm(0), mLength(0)
{
	mRefEnt.reType = RT_LINE;
}

//----------------------------
void CTail::Draw(void)
{
#endif
	if (mFlags & FX_DEPTH_HACK)
	{
		// Not sure if first person needs to be set
		mRefEnt.renderfx |= RF_DEPTHHACK;
	}

	VectorCopy(mOrigin1, mRefEnt.origin);

	theFxHelper.AddFxToScene(&mRefEnt);

	drawnFx++;
#ifdef SP_GAME
	mTails++;
}

//----------------------------
bool CTail::Update()
{
#else
}

//----------------------------
bool CTail::Update(void)
{
#endif
	// Game pausing can cause dumb time things to happen, so kill the effect in this instance
	if (mTimeStart > theFxHelper.mTime)
	{
		return false;
	}

#ifdef SP_GAME
	if (!fx_freeze.integer)
	{
		VectorCopy(mOrigin1, mOldOrigin);
	}

	if (mFlags & FX_RELATIVE)
	{
		if (mClientID < 0 || mClientID >= ENTITYNUM_WORLD)
		{
			// we are somehow not bolted even though the flag is on?
			return false;
		}

		vec3_t org = {};
		vec3_t ax[3] = {};
#else
	if (mFlags & FX_RELATIVE)
	{
		if (!re->G2API_IsGhoul2InfovValid(*mGhoul2))
		{
			// the thing we are bolted to is no longer valid, so we may as well just die.
			return false;
		}
		vec3_t org;
		matrix3_t ax;
#endif
		if (mModelNum >= 0 && mBoltNum >= 0) //bolt style
		{
#ifdef SP_GAME
			const centity_t& cent = cg_entities[mClientID];
			if (!cent.gent || !cent.gent->ghoul2.IsValid())
			{
				return false;
			}

			if (!theFxHelper.GetOriginAxisFromBolt(cent, mModelNum, mBoltNum, org, ax))
			{
				//could not get bolt
				return false;
			}
		}
		else
		{
			vec3_t dir = {};
			// Get our current position and direction
			GetOrigin(mClientID, org);
			GetDir(mClientID, dir);
			vec3_t ang = {};

			vectoangles(dir, ang);
			AngleVectors(ang, ax[0], ax[1], ax[2]);
		}

		vec3_t realVel = {}, realAccel = {};
#else
			if (!theFxHelper.GetOriginAxisFromBolt(mGhoul2, mEntNum, mModelNum, mBoltNum, org, ax))
			{
				//could not get bolt
				return false;
			}
		}

		vec3_t realVel, realAccel;
#endif

		VectorMA(org, mOrgOffset[0], ax[0], org);
		VectorMA(org, mOrgOffset[1], ax[1], org);
		VectorMA(org, mOrgOffset[2], ax[2], org);

		// calc the real velocity and accel vectors
		// FIXME: if you want right and up movement in addition to the forward movement, you'll have to convert dir into a set of perp. axes and do some extra work
		VectorScale(ax[0], mVel[0], realVel);
		VectorMA(realVel, mVel[1], ax[1], realVel);
		VectorMA(realVel, mVel[2], ax[2], realVel);

		VectorScale(ax[0], mAccel[0], realAccel);
		VectorMA(realAccel, mAccel[1], ax[1], realAccel);
		VectorMA(realAccel, mAccel[2], ax[2], realAccel);

		const float time = (theFxHelper.mTime - mTimeStart) * 0.001f;

		// Get our real velocity at the current time, taking into account the effects of acceleration.  NOTE: not sure if this is even 100% correct math-wise
		VectorMA(realVel, time, realAccel, realVel);

		// Now move us to where we should be at the given time
		VectorMA(org, time, realVel, mOrigin1);

		// Just calc an old point some time in the past, doesn't really matter when
		VectorMA(org, time - 0.003f, realVel, mOldOrigin);
	}
#ifdef SP_GAME
	else if (mTimeStart < theFxHelper.mTime && UpdateOrigin() == false)
	{
#else
#ifdef _DEBUG
	else if (!fx_freeze->integer)
#else
	else
#endif
	{
		VectorCopy(mOrigin1, mOldOrigin);
	}

	if (mTimeStart < theFxHelper.mTime && UpdateOrigin() == false)
	{
#endif
		// we are marked for death
		return false;
	}

	if (!Cull())
	{
		// Only update these if the thing is visible.
		UpdateSize();
		UpdateLength();
		UpdateRGB();
		UpdateAlpha();

		CalcNewEndpoint();

		Draw();
	}

	return true;
}

//----------------------------
#ifdef SP_GAME
void CTail::UpdateLength()
{
#else
void CTail::UpdateLength(void)
{
#endif
	// completely biased towards start if it doesn't get overridden
	float perc1 = 1.0f, perc2 = 1.0f;

	if (mFlags & FX_LENGTH_LINEAR)
	{
		// calculate element biasing
		perc1 = 1.0f - static_cast<float>(theFxHelper.mTime - mTimeStart)
			/ static_cast<float>(mTimeEnd - mTimeStart);
	}

	// We can combine FX_LINEAR with _either_ FX_NONLINEAR or FX_WAVE
	if ((mFlags & FX_LENGTH_PARM_MASK) == FX_LENGTH_NONLINEAR)
	{
		if (theFxHelper.mTime > mLengthParm)
		{
			// get percent done, using parm as the start of the non-linear fade
			perc2 = 1.0f - (theFxHelper.mTime - mLengthParm)
				/ (mTimeEnd - mLengthParm);
		}

		if (mFlags & FX_LENGTH_LINEAR)
		{
			// do an even blend
			perc1 = perc1 * 0.5f + perc2 * 0.5f;
		}
		else
		{
			// just copy it over...sigh
			perc1 = perc2;
		}
	}
	else if ((mFlags & FX_LENGTH_PARM_MASK) == FX_LENGTH_WAVE)
	{
		// wave gen, with parm being the frequency multiplier
#ifdef SP_GAME
		perc1 = perc1 * cos((theFxHelper.mTime - mTimeStart) * mLengthParm);
#else
		perc1 = perc1 * cosf((theFxHelper.mTime - mTimeStart) * mLengthParm);
#endif
	}
	else if ((mFlags & FX_LENGTH_PARM_MASK) == FX_LENGTH_CLAMP)
	{
		if (theFxHelper.mTime < mLengthParm)
		{
			// get percent done, using parm as the start of the non-linear fade
			perc2 = (mLengthParm - theFxHelper.mTime)
				/ (mLengthParm - mTimeStart);
		}
		else
		{
			perc2 = 0.0f; // make it full size??
		}

		if (mFlags & FX_LENGTH_LINEAR)
		{
			// do an even blend
			perc1 = perc1 * 0.5f + perc2 * 0.5f;
		}
		else
		{
			// just copy it over...sigh
			perc1 = perc2;
		}
	}

	// If needed, RAND can coexist with linear and either non-linear or wave.
	if (mFlags & FX_LENGTH_RAND)
	{
		// Random simply modulates the existing value
#ifdef SP_GAME
		perc1 = Q_flrand(0.0f, 1.0f) * perc1;
#else
		perc1 = flrand(0.0f, perc1);
#endif
	}

	mLength = mLengthStart * perc1 + mLengthEnd * (1.0f - perc1);
}

//----------------------------
#ifdef SP_GAME
void CTail::CalcNewEndpoint()
{
	vec3_t temp = {};
#else
void CTail::CalcNewEndpoint(void)
{
	vec3_t temp;
#endif

	// FIXME:  Hmmm, this looks dumb when physics are on and a bounce happens
	VectorSubtract(mOldOrigin, mOrigin1, temp);

	// I wish we didn't have to do a VectorNormalize every frame.....
	VectorNormalize(temp);

	VectorMA(mOrigin1, mLength, temp, mRefEnt.oldorigin);
}

//----------------------------
//
// Derived Cylinder Class
//
//----------------------------
#ifdef SP_GAME
void CCylinder::Draw()
{
#else
CCylinder::CCylinder(void) : mSize2Start(0), mSize2End(0), mSize2Parm(0)
{
	mRefEnt.reType = RT_CYLINDER;
	mTraceEnd = qfalse;
}

bool CCylinder::Cull(void)
{
	if (mTraceEnd)
	{
		//eh, don't cull variable-length cylinders
		return false;
	}

	return CTail::Cull();
}

void CCylinder::UpdateLength(void)
{
	if (mTraceEnd)
	{
		vec3_t temp;
		trace_t tr;

		VectorMA(mOrigin1, FX_MAX_TRACE_DIST, mRefEnt.axis[0], temp);
		theFxHelper.Trace(tr, mOrigin1, nullptr, nullptr, temp, -1, MASK_SOLID);
		VectorSubtract(tr.endpos, mOrigin1, temp);
		mLength = VectorLength(temp);
	}
	else
	{
		CTail::UpdateLength();
	}
}

//----------------------------
void CCylinder::Draw(void)
{
#endif
	if (mFlags & FX_DEPTH_HACK)
	{
		// Not sure if first person needs to be set, but it can't hurt?
		mRefEnt.renderfx |= RF_DEPTHHACK;
	}

	VectorCopy(mOrigin1, mRefEnt.origin);
	VectorMA(mOrigin1, mLength, mRefEnt.axis[0], mRefEnt.oldorigin);

	theFxHelper.AddFxToScene(&mRefEnt);

	drawnFx++;
}

//----------------------------
// Update Size2
//----------------------------
#ifdef SP_GAME
void CCylinder::UpdateSize2()
{
#else
void CCylinder::UpdateSize2(void)
{
#endif
	// completely biased towards start if it doesn't get overridden
	float perc1 = 1.0f, perc2 = 1.0f;

	if (mFlags & FX_SIZE2_LINEAR)
	{
		// calculate element biasing
		perc1 = 1.0f - static_cast<float>(theFxHelper.mTime - mTimeStart)
			/ static_cast<float>(mTimeEnd - mTimeStart);
	}

	// We can combine FX_LINEAR with _either_ FX_NONLINEAR or FX_WAVE
	if ((mFlags & FX_SIZE2_PARM_MASK) == FX_SIZE2_NONLINEAR)
	{
		if (theFxHelper.mTime > mSize2Parm)
		{
			// get percent done, using parm as the start of the non-linear fade
			perc2 = 1.0f - (theFxHelper.mTime - mSize2Parm)
				/ (mTimeEnd - mSize2Parm);
		}

		if (mFlags & FX_SIZE2_LINEAR)
		{
			// do an even blend
			perc1 = perc1 * 0.5f + perc2 * 0.5f;
		}
		else
		{
			// just copy it over...sigh
			perc1 = perc2;
		}
	}
	else if ((mFlags & FX_SIZE2_PARM_MASK) == FX_SIZE2_WAVE)
	{
		// wave gen, with parm being the frequency multiplier
#ifdef SP_GAME
		perc1 = perc1 * cos((theFxHelper.mTime - mTimeStart) * mSize2Parm);
	}
	else if ((mFlags & FX_SIZE2_PARM_MASK) == FX_SIZE2_CLAMP)
	{
#else
		perc1 = perc1 * cosf((theFxHelper.mTime - mTimeStart) * mSize2Parm);
	}
	else if ((mFlags & FX_SIZE2_PARM_MASK) == FX_PAPER_PHYSICS)
	{
#endif
		if (theFxHelper.mTime < mSize2Parm)
		{
			// get percent done, using parm as the start of the non-linear fade
			perc2 = (mSize2Parm - theFxHelper.mTime)
				/ (mSize2Parm - mTimeStart);
		}
		else
		{
			perc2 = 0.0f; // make it full size??
		}

		if (mFlags & FX_SIZE2_LINEAR)
		{
			// do an even blend
			perc1 = perc1 * 0.5f + perc2 * 0.5f;
		}
		else
		{
			// just copy it over...sigh
			perc1 = perc2;
		}
	}

	// If needed, RAND can coexist with linear and either non-linear or wave.
	if (mFlags & FX_SIZE2_RAND)
	{
		// Random simply modulates the existing value
#ifdef SP_GAME
		perc1 = Q_flrand(0.0f, 1.0f) * perc1;
	}

	mRefEnt.backlerp = mSize2Start * perc1 + mSize2End * (1.0f - perc1);
}

//----------------------------
bool CCylinder::Update()
{
#else
		perc1 = flrand(0.0f, perc1);
	}

	mRefEnt.rotation = mSize2Start * perc1 + mSize2End * (1.0f - perc1);
}

//----------------------------
bool CCylinder::Update(void)
{
#endif
	// Game pausing can cause dumb time things to happen, so kill the effect in this instance
	if (mTimeStart > theFxHelper.mTime)
	{
		return false;
	}

	if (mFlags & FX_RELATIVE)
	{
#ifdef SP_GAME
		if (mClientID < 0 || mClientID >= ENTITYNUM_WORLD)
		{
			// we are somehow not bolted even though the flag is on?
			return false;
		}

		vec3_t ax[3] = {};
		// Get our current position and direction
		if (mModelNum >= 0 && mBoltNum >= 0) //bolt style
		{
			const centity_t& cent = cg_entities[mClientID];
			if (!cent.gent || !cent.gent->ghoul2.IsValid())
			{
				return false;
			}

			if (!theFxHelper.GetOriginAxisFromBolt(cent, mModelNum, mBoltNum, mOrigin1, ax))
			{
				//could not get bolt
				return false;
			}
		}
		else
		{
			//fixme change this to bolt style...
			// Get our current position and direction
			GetOrigin(mClientID, mOrigin1);
			GetDir(mClientID, ax[0]);
		}
#else
		if (!re->G2API_IsGhoul2InfovValid(*mGhoul2))
		{
			// the thing we are bolted to is no longer valid, so we may as well just die.
			return false;
		}

		matrix3_t ax;
		// Get our current position and direction
		if (!theFxHelper.GetOriginAxisFromBolt(mGhoul2, mEntNum, mModelNum, mBoltNum, mOrigin1, ax))
		{
			//could not get bolt
			return false;
		}
#endif

		VectorAdd(mOrigin1, mOrgOffset, mOrigin1); //add the offset to the bolt point

		VectorCopy(ax[0], mRefEnt.axis[0]);
		//FIXME: should mNormal be a modifier on the forward axis?
		/*
		VectorMA( mOrigin1, mNormal[0], ax[0], mOrigin2 );
		VectorMA( mOrigin2, mNormal[1], ax[1], mOrigin2 );
		VectorMA( mOrigin2, mNormal[2], ax[2], mOrigin2 );
		*/
	}

#ifndef SP_GAME
	if (!Cull())
	{
#endif
		// Only update these if the thing is visible.
	UpdateSize();
	UpdateSize2();
	UpdateLength();
	UpdateRGB();
	UpdateAlpha();

	Draw();

#ifdef SP_GAME
	return true;
}

//----------------------------
//
// Derived Emitter Class
//
//----------------------------

//----------------------------
// Draw
//----------------------------
void CEmitter::Draw()
{
#else
	}

	return true;
}

//----------------------------
//
// Derived Emitter Class
//
//----------------------------
CEmitter::CEmitter(void) : mOldOrigin{}, mLastOrigin{}, mOldVelocity{}, mOldTime(0), mAngles{}, mAngleDelta{},
mEmitterFxID(0),
mDensity(0),
mVariance(0)
{
	// There may or may not be a model, but if there isn't one,
	//	we just won't bother adding the refEnt in our Draw func
	mRefEnt.reType = RT_MODEL;
}

//----------------------------
CEmitter::~CEmitter(void)
= default;

//----------------------------
// Draw
//----------------------------
void CEmitter::Draw(void)
{
#endif
	// Emitters don't draw themselves, but they may need to add an attached model
	if (mFlags & FX_ATTACHED_MODEL)
	{
		mRefEnt.nonNormalizedAxes = qtrue;

		VectorCopy(mOrigin1, mRefEnt.origin);

#ifdef SP_GAME
		// ensure that we are sized
		for (auto& axi : mRefEnt.axis)
		{
			VectorScale(axi, mRefEnt.radius, axi);
		}
#else
		VectorScale(mRefEnt.axis[0], mRefEnt.radius, mRefEnt.axis[0]);
		VectorScale(mRefEnt.axis[1], mRefEnt.radius, mRefEnt.axis[1]);
		VectorScale(mRefEnt.axis[2], mRefEnt.radius, mRefEnt.axis[2]);

		theFxHelper.AddFxToScene(static_cast<miniRefEntity_t*>(nullptr));
#endif
		// I hate having to do this, but this needs to get added as a regular refEntity
		theFxHelper.AddFxToScene(&mRefEnt);
	}

	// If we are emitting effects, we had better be careful because just calling it every cgame frame could
	//	either choke up the effects system on a fast machine, or look really nasty on a low end one.
	if (mFlags & FX_EMIT_FX)
	{
		vec3_t org{};

#ifdef SP_GAME
		constexpr auto TRAIL_RATE = 8; // we "think" at about a 60hz rate;

		// Pick a target step distance and square it
		float step = mDensity + Q_flrand(-1.0f, 1.0f) * mVariance;
#else
		constexpr auto TRAIL_RATE = 12; // we "think" at about a 60hz rate;

		// Pick a target step distance and square it
		float step = mDensity + flrand(-mVariance, mVariance);
#endif
		step *= step;

		int dif = 0;

		for (int t = mOldTime; t <= theFxHelper.mTime; t += TRAIL_RATE)
		{
#ifdef SP_GAME
			vec3_t v = {};
#else
			vec3_t v;
#endif
			dif += TRAIL_RATE;

			// ?Not sure if it's better to update this before or after updating the origin
			VectorMA(mOldVelocity, dif * 0.001f, mAccel, v);

			// Calc the time differences
			const float ftime = dif * 0.001f;
			const float time2 = ftime * ftime * 0.5f;

			// Predict the new position
#ifdef SP_GAME
			for (int i = 0; i < 3; i++)
			{
				org[i] = mOldOrigin[i] + ftime * v[i] + time2 * v[i];
			}

			// Only perform physics if this object is tagged to do so
			if (mFlags & FX_APPLY_PHYSICS)
			{
				bool solid = false;

				if (mFlags & FX_EXPENSIVE_PHYSICS
					&& fx_expensivePhysics.integer)
				{
					solid = true; // by setting this to true, we force a real trace to happen
				}
				else
				{
					// if this returns solid, we need to do a trace
					solid = !!(CG_PointContents(org, ENTITYNUM_WORLD) & MASK_SHOT);
				}

				if (solid)
				{
					trace_t trace;

					if (mFlags & FX_USE_BBOX)
					{
						theFxHelper.Trace(&trace, mOldOrigin, mMin, mMax, org, -1, MASK_SHOT);
					}
					else
					{
						theFxHelper.Trace(&trace, mOldOrigin, nullptr, nullptr, org, -1, MASK_SHOT);
					}

					// Hit something
					if (trace.fraction < 1.0f || trace.startsolid || trace.allsolid)
					{
						return;
					}
				}
			}
#else
			org[0] = mOldOrigin[0] + ftime * v[0] + time2 * v[0];
			org[1] = mOldOrigin[1] + ftime * v[1] + time2 * v[1];
			org[2] = mOldOrigin[2] + ftime * v[2] + time2 * v[2];
#endif

			// Is it time to draw an effect?
			if (DistanceSquared(org, mOldOrigin) >= step)
			{
				// Pick a new target step distance and square it
#ifdef SP_GAME
				step = mDensity + Q_flrand(-1.0f, 1.0f) * mVariance;
#else
				step = mDensity + flrand(-mVariance, mVariance);
#endif
				step *= step;

				// We met the step criteria so, we should add in the effect
				theFxScheduler.PlayEffect(mEmitterFxID, org, mRefEnt.axis);

				VectorCopy(org, mOldOrigin);
				VectorCopy(v, mOldVelocity);
				dif = 0;
				mOldTime = t;
			}
		}
	}

	drawnFx++;
}

//----------------------------
#ifdef SP_GAME
bool CEmitter::Update()
{
#else
bool CEmitter::Update(void)
{
#endif
	// Game pausing can cause dumb time things to happen, so kill the effect in this instance
	if (mTimeStart > theFxHelper.mTime)
	{
		return false;
	}

	//FIXME: Handle Relative and Bolted Effects
	/*
	if ( mFlags & FX_RELATIVE )
	{
		if ( mClientID < 0 || mClientID >= ENTITYNUM_WORLD )
		{	// we are somehow not bolted even though the flag is on?
			return false;
		}

		// Get our current position and direction
		if (mModelNum>=0 && mBoltNum>=0)	//bolt style
		{
		}
	}
	*/
	// Use this to track if we've stopped moving
	VectorCopy(mOrigin1, mOldOrigin);
	VectorCopy(mVel, mOldVelocity);

#ifndef SP_GAME
	if (mFlags & FX_RELATIVE)
	{
		if (!re->G2API_IsGhoul2InfovValid(*mGhoul2))
		{
			// the thing we are bolted to is no longer valid, so we may as well just die.
			return false;
		}
		assert(0); //need this?
	}
#endif

	if (mTimeStart < theFxHelper.mTime && UpdateOrigin() == false)
	{
		// we are marked for death
		return false;
	}

#ifdef SP_GAME
	// If the thing is no longer moving, kill the angle delta, but don't do it too quickly or it will
	//	look very artificial.  Don't do it too slowly or it will look like there is no friction.
	if (VectorCompare(mOldOrigin, mOrigin1))
	{
		VectorScale(mAngleDelta, 0.6f, mAngleDelta);
#else
	bool moving = false;

	// If the thing is no longer moving, kill the angle delta, but don't do it too quickly or it will
	//	look very artificial.  Don't do it too slowly or it will look like there is no friction.
	if (VectorCompare(mOldOrigin, mOrigin1))
	{
		VectorScale(mAngleDelta, 0.7f, mAngleDelta);
	}
	else
	{
		moving = true;
	}

	if (mFlags & FX_PAPER_PHYSICS)
	{
		// do this in a more framerate independent manner
		float sc = 20.0f / theFxHelper.mFrameTime;

		// bah, evil clamping
		if (sc >= 1.0f)
		{
			sc = 1.0f;
		}

		if (moving)
		{
			// scale the velocity down, basically inducing drag.  Acceleration ( gravity ) should keep it pulling down, which is what we want.
			VectorScale(mVel, (sc * 0.8f + 0.2f) * 0.92f, mVel);

			// add some chaotic motion based on the way we are oriented
			VectorMA(mVel, (1.5f - sc) * 4.0f, mRefEnt.axis[0], mVel);
			VectorMA(mVel, (1.5f - sc) * 4.0f, mRefEnt.axis[1], mVel);
		}

		// make us settle so we can lay flat
		mAngles[0] *= 0.97f * (sc * 0.4f + 0.6f);
		mAngles[2] *= 0.97f * (sc * 0.4f + 0.6f);

		// decay our angle delta so we don't rotate as quickly
		VectorScale(mAngleDelta, 0.96f * (sc * 0.1f + 0.9f), mAngleDelta);
#endif
	}

	UpdateAngles();
	UpdateSize();
	//	UpdateRGB();	// had wanted to do something slick whereby an emitted effect could somehow inherit these
	//	UpdateAlpha();	// values, but it's not a priority right now.

	Draw();

	return true;
}

//----------------------------
#ifdef SP_GAME
void CEmitter::UpdateAngles()
{
#else
void CEmitter::UpdateAngles(void)
{
#endif
	VectorMA(mAngles, theFxHelper.mFrameTime * 0.01f, mAngleDelta, mAngles);
	// was 0.001f, but then you really have to jack up the delta to even notice anything
	AnglesToAxis(mAngles, mRefEnt.axis);
}

#ifdef SP_GAME
//--------------------------
//
// Derived Light Class
//
//--------------------------
//----------------------------
// Update
//----------------------------
bool CLight::Update()
{
#else
//--------------------------
//
// Derived Light Class
//
//--------------------------

//----------------------------
void CLight::Draw(void)
{
	theFxHelper.AddLightToScene(mOrigin1, mRefEnt.radius, mRefEnt.origin[0], mRefEnt.origin[1], mRefEnt.origin[2]);
	drawnFx++;
}

//----------------------------
// Update
//----------------------------
bool CLight::Update(void)
{
#endif
	// Game pausing can cause dumb time things to happen, so kill the effect in this instance
	if (mTimeStart > theFxHelper.mTime)
	{
		return false;
	}

#ifndef SP_GAME
	if (mFlags & FX_RELATIVE)
	{
		if (!re->G2API_IsGhoul2InfovValid(*mGhoul2))
		{
			// the thing we are bolted to is no longer valid, so we may as well just die.
			return false;
		}

		matrix3_t ax;
		// Get our current position and direction
		if (!theFxHelper.GetOriginAxisFromBolt(mGhoul2, mEntNum, mModelNum, mBoltNum, mOrigin1, ax))
		{
			//could not get bolt
			return false;
		}

		VectorMA(mOrigin1, mOrgOffset[0], ax[0], mOrigin1);
		VectorMA(mOrigin1, mOrgOffset[1], ax[1], mOrigin1);
		VectorMA(mOrigin1, mOrgOffset[2], ax[2], mOrigin1);
	}
#endif

	//FIXME: Handle Relative and Bolted Effects
	/*
	if ( mFlags & FX_RELATIVE )
	{
		if ( mClientID < 0 || mClientID >= ENTITYNUM_WORLD )
		{	// we are somehow not bolted even though the flag is on?
			return false;
		}

		// Get our current position and direction
		if (mModelNum>=0 && mBoltNum>=0)	//bolt style
		{
		}
	}
	*/
	UpdateSize();
	UpdateRGB();

	Draw();

	return true;
}

//----------------------------
// Update Size
//----------------------------
#ifdef SP_GAME
void CLight::UpdateSize()
{
#else
void CLight::UpdateSize(void)
{
#endif
	// completely biased towards start if it doesn't get overridden
	float perc1 = 1.0f, perc2 = 1.0f;

	if (mFlags & FX_SIZE_LINEAR)
	{
		// calculate element biasing
		perc1 = 1.0f - static_cast<float>(theFxHelper.mTime - mTimeStart)
			/ static_cast<float>(mTimeEnd - mTimeStart);
	}

	// We can combine FX_LINEAR with _either_ FX_NONLINEAR or FX_WAVE
	if ((mFlags & FX_SIZE_PARM_MASK) == FX_SIZE_NONLINEAR)
	{
		if (theFxHelper.mTime > mSizeParm)
		{
			// get percent done, using parm as the start of the non-linear fade
			perc2 = 1.0f - (theFxHelper.mTime - mSizeParm)
				/ (mTimeEnd - mSizeParm);
		}

		if (mFlags & FX_SIZE_LINEAR)
		{
			// do an even blend
			perc1 = perc1 * 0.5f + perc2 * 0.5f;
		}
		else
		{
			// just copy it over...sigh
			perc1 = perc2;
		}
	}
	else if ((mFlags & FX_SIZE_PARM_MASK) == FX_SIZE_WAVE)
	{
		// wave gen, with parm being the frequency multiplier
#ifdef SP_GAME
		perc1 = perc1 * cos((theFxHelper.mTime - mTimeStart) * mSizeParm);
#else
		perc1 = perc1 * cosf((theFxHelper.mTime - mTimeStart) * mSizeParm);
#endif
	}
	else if ((mFlags & FX_SIZE_PARM_MASK) == FX_SIZE_CLAMP)
	{
		if (theFxHelper.mTime < mSizeParm)
		{
			// get percent done, using parm as the start of the non-linear fade
			perc2 = (mSizeParm - theFxHelper.mTime)
				/ (mSizeParm - mTimeStart);
		}
		else
		{
			perc2 = 0.0f; // make it full size??
		}

		if (mFlags & FX_SIZE_LINEAR)
		{
			// do an even blend
			perc1 = perc1 * 0.5f + perc2 * 0.5f;
		}
		else
		{
			// just copy it over...sigh
			perc1 = perc2;
		}
	}

	// If needed, RAND can coexist with linear and either non-linear or wave.
	if (mFlags & FX_SIZE_RAND)
	{
		// Random simply modulates the existing value
#ifdef SP_GAME
		perc1 = Q_flrand(0.0f, 1.0f) * perc1;
#else
		perc1 = flrand(0.0f, perc1);
#endif
	}

	mRefEnt.radius = mSizeStart * perc1 + mSizeEnd * (1.0f - perc1);
}

//----------------------------
// Update RGB
//----------------------------
#ifdef SP_GAME
void CLight::UpdateRGB()
{
	// completely biased towards start if it doesn't get overridden
	float perc1 = 1.0f, perc2 = 1.0f;
	vec3_t res = {};
#else
void CLight::UpdateRGB(void)
{
	// completely biased towards start if it doesn't get overridden
	float perc1 = 1.0f, perc2 = 1.0f;
	vec3_t res;
#endif

	if (mFlags & FX_RGB_LINEAR)
	{
		// calculate element biasing
		perc1 = 1.0f - static_cast<float>(theFxHelper.mTime - mTimeStart)
			/ static_cast<float>(mTimeEnd - mTimeStart);
	}

	// We can combine FX_LINEAR with _either_ FX_NONLINEAR or FX_WAVE
	if ((mFlags & FX_RGB_PARM_MASK) == FX_RGB_NONLINEAR)
	{
		if (theFxHelper.mTime > mRGBParm)
		{
			// get percent done, using parm as the start of the non-linear fade
			perc2 = 1.0f - (theFxHelper.mTime - mRGBParm)
				/ (mTimeEnd - mRGBParm);
		}

		if (mFlags & FX_RGB_LINEAR)
		{
			// do an even blend
			perc1 = perc1 * 0.5f + perc2 * 0.5f;
		}
		else
		{
			// just copy it over...sigh
			perc1 = perc2;
		}
	}
	else if ((mFlags & FX_RGB_PARM_MASK) == FX_RGB_WAVE)
	{
		// wave gen, with parm being the frequency multiplier
#ifdef SP_GAME
		perc1 = perc1 * cos((theFxHelper.mTime - mTimeStart) * mRGBParm);
#else
		perc1 = perc1 * cosf((theFxHelper.mTime - mTimeStart) * mRGBParm);
#endif
	}
	else if ((mFlags & FX_RGB_PARM_MASK) == FX_RGB_CLAMP)
	{
		if (theFxHelper.mTime < mRGBParm)
		{
			// get percent done, using parm as the start of the non-linear fade
			perc2 = (mRGBParm - theFxHelper.mTime)
				/ (mRGBParm - mTimeStart);
		}
		else
		{
			perc2 = 0.0f; // make it full size??
		}

		if (mFlags & FX_RGB_LINEAR)
		{
			// do an even blend
			perc1 = perc1 * 0.5f + perc2 * 0.5f;
		}
		else
		{
			// just copy it over...sigh
			perc1 = perc2;
		}
	}

	// If needed, RAND can coexist with linear and either non-linear or wave.
	if (mFlags & FX_RGB_RAND)
	{
		// Random simply modulates the existing value
#ifdef SP_GAME
		perc1 = Q_flrand(0.0f, 1.0f) * perc1;
	}

	// Now get the correct color
	VectorScale(mRGBStart, perc1, res);

	mRefEnt.lightingOrigin[0] = res[0] + (1.0f - perc1) * mRGBEnd[0];
	mRefEnt.lightingOrigin[1] = res[1] + (1.0f - perc1) * mRGBEnd[1];
	mRefEnt.lightingOrigin[2] = res[2] + (1.0f - perc1) * mRGBEnd[2];
#else
		perc1 = flrand(0.0f, perc1);
	}

	// Now get the correct color
	VectorScale(mRGBStart, perc1, res);
	VectorMA(res, 1.0f - perc1, mRGBEnd, res);

	ClampRGB(res, reinterpret_cast<byte*>(&mRefEnt.shaderRGBA));
#endif
}

//--------------------------
//
// Derived Trail Class
//
//--------------------------
constexpr auto NEW_MUZZLE = 0;
constexpr auto NEW_TIP = 1;
constexpr auto OLD_TIP = 2;
constexpr auto OLD_MUZZLE = 3;

//----------------------------
#ifdef SP_GAME
void CTrail::Draw() const
{
#else
void CTrail::Draw()
{
#endif
	polyVert_t verts[3]{};
	//	vec3_t		color;

	// build the first tri out of the new muzzle...new tip...old muzzle
	VectorCopy(mVerts[NEW_MUZZLE].origin, verts[0].xyz);
	VectorCopy(mVerts[NEW_TIP].origin, verts[1].xyz);
	VectorCopy(mVerts[OLD_MUZZLE].origin, verts[2].xyz);

	//	VectorScale( mVerts[NEW_MUZZLE].curRGB, mVerts[NEW_MUZZLE].curAlpha, color );
	verts[0].modulate[0] = mVerts[NEW_MUZZLE].rgb[0];
	verts[0].modulate[1] = mVerts[NEW_MUZZLE].rgb[1];
	verts[0].modulate[2] = mVerts[NEW_MUZZLE].rgb[2];
	verts[0].modulate[3] = mVerts[NEW_MUZZLE].alpha;

	//	VectorScale( mVerts[NEW_TIP].curRGB, mVerts[NEW_TIP].curAlpha, color );
	verts[1].modulate[0] = mVerts[NEW_TIP].rgb[0];
	verts[1].modulate[1] = mVerts[NEW_TIP].rgb[1];
	verts[1].modulate[2] = mVerts[NEW_TIP].rgb[2];
	verts[1].modulate[3] = mVerts[NEW_TIP].alpha;

	//	VectorScale( mVerts[OLD_MUZZLE].curRGB, mVerts[OLD_MUZZLE].curAlpha, color );
	verts[2].modulate[0] = mVerts[OLD_MUZZLE].rgb[0];
	verts[2].modulate[1] = mVerts[OLD_MUZZLE].rgb[1];
	verts[2].modulate[2] = mVerts[OLD_MUZZLE].rgb[2];
	verts[2].modulate[3] = mVerts[OLD_MUZZLE].alpha;

	verts[0].st[0] = mVerts[NEW_MUZZLE].curST[0];
	verts[0].st[1] = mVerts[NEW_MUZZLE].curST[1];
	verts[1].st[0] = mVerts[NEW_TIP].curST[0];
	verts[1].st[1] = mVerts[NEW_TIP].curST[1];
	verts[2].st[0] = mVerts[OLD_MUZZLE].curST[0];
	verts[2].st[1] = mVerts[OLD_MUZZLE].curST[1];

	// Add this tri
	theFxHelper.AddPolyToScene(mShader, 3, verts);

	// build the second tri out of the old muzzle...old tip...new tip
	VectorCopy(mVerts[OLD_MUZZLE].origin, verts[0].xyz);
	VectorCopy(mVerts[OLD_TIP].origin, verts[1].xyz);
	VectorCopy(mVerts[NEW_TIP].origin, verts[2].xyz);

	//	VectorScale( mVerts[OLD_MUZZLE].curRGB, mVerts[OLD_MUZZLE].curAlpha, color );
	verts[0].modulate[0] = mVerts[OLD_MUZZLE].rgb[0];
	verts[0].modulate[1] = mVerts[OLD_MUZZLE].rgb[1];
	verts[0].modulate[2] = mVerts[OLD_MUZZLE].rgb[2];
	verts[0].modulate[3] = mVerts[OLD_MUZZLE].alpha;

	//	VectorScale( mVerts[OLD_TIP].curRGB, mVerts[OLD_TIP].curAlpha, color );
	verts[1].modulate[0] = mVerts[OLD_TIP].rgb[0];
	verts[1].modulate[1] = mVerts[OLD_TIP].rgb[1];
	verts[1].modulate[2] = mVerts[OLD_TIP].rgb[2];
	verts[0].modulate[3] = mVerts[OLD_TIP].alpha;

	//	VectorScale( mVerts[NEW_TIP].curRGB, mVerts[NEW_TIP].curAlpha, color );
	verts[2].modulate[0] = mVerts[NEW_TIP].rgb[0];
	verts[2].modulate[1] = mVerts[NEW_TIP].rgb[1];
	verts[2].modulate[2] = mVerts[NEW_TIP].rgb[2];
	verts[0].modulate[3] = mVerts[NEW_TIP].alpha;

	verts[0].st[0] = mVerts[OLD_MUZZLE].curST[0];
	verts[0].st[1] = mVerts[OLD_MUZZLE].curST[1];
	verts[1].st[0] = mVerts[OLD_TIP].curST[0];
	verts[1].st[1] = mVerts[OLD_TIP].curST[1];
	verts[2].st[0] = mVerts[NEW_TIP].curST[0];
	verts[2].st[1] = mVerts[NEW_TIP].curST[1];

	// Add this tri
	theFxHelper.AddPolyToScene(mShader, 3, verts);

	drawnFx++;
}

//----------------------------
// Update
//----------------------------
bool CTrail::Update()
{
	// Game pausing can cause dumb time things to happen, so kill the effect in this instance
	if (mTimeStart > theFxHelper.mTime)
	{
		return false;
	}

	//FIXME: Handle Relative and Bolted Effects
	/*
	if ( mFlags & FX_RELATIVE )
	{
		if ( mClientID < 0 || mClientID >= ENTITYNUM_WORLD )
		{	// we are somehow not bolted even though the flag is on?
			return false;
		}

		// Get our current position and direction
		if (mModelNum>=0 && mBoltNum>=0)	//bolt style
		{
		}
	}
	*/
	const float perc = static_cast<float>(mTimeEnd - theFxHelper.mTime) / static_cast<float>(mTimeEnd - mTimeStart);

	for (auto& mVert : mVerts)
	{
		//		mVerts[t].curAlpha = mVerts[t].alpha * perc + mVerts[t].destAlpha * ( 1.0f - perc );
		//		if ( mVerts[t].curAlpha < 0.0f )
		//		{
		//			mVerts[t].curAlpha = 0.0f;
		//		}

		//		VectorScale( mVerts[t].rgb, perc, mVerts[t].curRGB );
		//		VectorMA( mVerts[t].curRGB, ( 1.0f - perc ), mVerts[t].destrgb, mVerts[t].curRGB );
		mVert.curST[0] = mVert.ST[0] * perc + mVert.destST[0] * (1.0f - perc);
		if (mVert.curST[0] > 1.0f)
		{
			mVert.curST[0] = 1.0f;
		}
		mVert.curST[1] = mVert.ST[1] * perc + mVert.destST[1] * (1.0f - perc);
	}

	Draw();

	return true;
}

#ifdef SP_GAME
//--------------------------
//
// Derived Poly Class
//
//--------------------------
bool CPoly::Cull() const
{
	vec3_t dir = {};

	// Get the direction to the view
	VectorSubtract(mOrigin1, cg.refdef.vieworg, dir);

	// Check if it's behind the viewer
	if (DotProduct(cg.refdef.viewaxis[0], dir) < 0)
	{
#else
//--------------------------
//
// Derived Poly Class
//
//--------------------------

//----------------------------
bool CPoly::Cull(void)
{
	vec3_t dir;

	// Get the direction to the view
	VectorSubtract(mOrigin1, theFxHelper.refdef->vieworg, dir);

	// Check if it's behind the viewer
	if (DotProduct(theFxHelper.refdef->viewaxis[0], dir) < 0)
	{
#endif
		return true;
	}

	const float len = VectorLengthSquared(dir);

	// Can't be too close
#ifdef SP_GAME
	if (len < 24 * 24)
	{
		return true;
	}

	return false;
}

//----------------------------
void CPoly::Draw() const
{
#else
	if (len < fx_nearCull->value * fx_nearCull->value)
	{
		return true;
	}

	return false;
}

//----------------------------
void CPoly::Draw(void)
{
#endif
	polyVert_t verts[MAX_CPOLY_VERTS]{};

	for (int i = 0; i < mCount; i++)
	{
		// Add our midpoint and vert offset to get the actual vertex
		VectorAdd(mOrigin1, mOrg[i], verts[i].xyz);

		// Assign the same color to each vert
		for (int k = 0; k < 4; k++)
			verts[i].modulate[k] = mRefEnt.shaderRGBA[k];

		// Copy the ST coords
		VectorCopy2(mST[i], verts[i].st);
	}

	// Add this poly
	theFxHelper.AddPolyToScene(mRefEnt.customShader, mCount, verts);

	drawnFx++;
}

//----------------------------
#ifdef SP_GAME
void CPoly::CalcRotateMatrix()
{
#else
void CPoly::CalcRotateMatrix(void)
{
#endif
	// rotate around Z
	float rad = DEG2RAD(mRotDelta[YAW] * theFxHelper.mFrameTime * 0.01f);
#ifdef SP_GAME
	const float cosZ = cos(rad);
	const float sinZ = sin(rad);
#else
	const float cosZ = cosf(rad);
	const float sinZ = sinf(rad);
#endif
	// rotate around X
	rad = DEG2RAD(mRotDelta[PITCH] * theFxHelper.mFrameTime * 0.01f);
#ifdef SP_GAME
	const float cosX = cos(rad);
	const float sinX = sin(rad);
#else
	const float cosX = cosf(rad);
	const float sinX = sinf(rad);
#endif

	/*Pitch - aroundx  Yaw - around z
	1 0  0			 c -s 0
	0 c -s			 s  c 0
	0 s  c			 0  0 1
	*/
	mRot[0][0] = cosZ;
	mRot[1][0] = -sinZ;
	mRot[2][0] = 0;
	mRot[0][1] = cosX * sinZ;
	mRot[1][1] = cosX * cosZ;
	mRot[2][1] = -sinX;
	mRot[0][2] = sinX * sinZ;
	mRot[1][2] = sinX * cosZ;
	mRot[2][2] = cosX;
	/*
	// ROLL is not supported unless anyone complains, if it needs to be added, use this format
	Roll

	 c 0 s
	 0 1 0
	-s 0 c
	*/
	mLastFrameTime = theFxHelper.mFrameTime;
}

//--------------------------------
#ifdef SP_GAME
void CPoly::Rotate()
{
	const float dif = abs(mLastFrameTime - theFxHelper.mFrameTime);

	// Very generous check with frameTimes
	if (dif > 0.5f * mLastFrameTime)
	{
#else
void CPoly::Rotate(void)
{
	const float dif = fabs(static_cast<float>(mLastFrameTime - theFxHelper.mFrameTime));

	if (dif > 0.1f * mLastFrameTime)
	{
#endif
		CalcRotateMatrix();
	}

	// Multiply our rotation matrix by each of the offset verts to get their new position
	for (int i = 0; i < mCount; i++)
	{
		vec3_t temp[MAX_CPOLY_VERTS]{};
		VectorRotate(mOrg[i], mRot, temp[i]);
		VectorCopy(temp[i], mOrg[i]);
	}
}

//----------------------------
// Update
//----------------------------
#ifdef SP_GAME
bool CPoly::Update()
{
	vec3_t mOldOrigin = { 0.0f };
#else
bool CPoly::Update(void)
{
#endif

	//FIXME: Handle Relative and Bolted Effects
	/*
	if ( mFlags & FX_RELATIVE )
	{
		if ( mClientID < 0 || mClientID >= ENTITYNUM_WORLD )
		{	// we are somehow not bolted even though the flag is on?
			return false;
		}

		// Get our current position and direction
		if (mModelNum>=0 && mBoltNum>=0)	//bolt style
		{
		}
	}
	*/
	// Game pausing can cause dumb time things to happen, so kill the effect in this instance
	if (mTimeStart > theFxHelper.mTime)
	{
		return false;
	}

	// If our timestamp hasn't exired yet, we won't even consider doing any kind of motion
	if (theFxHelper.mTime > mTimeStamp)
	{
#ifndef SP_GAME
		vec3_t mOldOrigin;
#endif
		VectorCopy(mOrigin1, mOldOrigin);

		if (mTimeStart < theFxHelper.mTime && UpdateOrigin() == false)
		{
			// we are marked for death
			return false;
		}
#ifdef SP_GAME
	}

	if (!Cull())
	{
		// only rotate when our start timestamp has expired
		if (theFxHelper.mTime > mTimeStamp)
		{
#endif
			// Only rotate whilst moving
			if (!VectorCompare(mOldOrigin, mOrigin1))
			{
				Rotate();
			}
		}

#ifndef SP_GAME
	if (!Cull())
	{
#endif
		// Only update these if the thing is visible.
		UpdateRGB();
		UpdateAlpha();

		Draw();
	}

	return true;
}

//----------------------------
#ifdef SP_GAME
void CPoly::PolyInit()
{
	if (mCount < 3)
	{
		return;
	}

	int i = 0;
	vec3_t org = { 0, 0, 0 };
#else
void CPoly::PolyInit(void)
{
	if (mCount < 3)
	{
		return;
	}

	int i = 0;
	vec3_t org = { 0.0f, 0.0f, 0.0f };
#endif

	// Find our midpoint
	for (i = 0; i < mCount; i++)
	{
		VectorAdd(org, mOrg[i], org);
	}

	VectorScale(org, 1.0f / mCount, org);

	// now store our midpoint for physics purposes
	VectorCopy(org, mOrigin1);

	// Now we process the passed in points and make it so that they aren't actually the point...
	//	rather, they are the offset from mOrigin1.
	for (i = 0; i < mCount; i++)
	{
		VectorSubtract(mOrg[i], mOrigin1, mOrg[i]);
	}

	CalcRotateMatrix();
}

#ifdef SP_GAME
/*
-------------------------
CBezier

Bezier curve line
-------------------------
*/
//----------------------------
bool CBezier::Update()
{
	//FIXME: Handle Relative and Bolted Effects
	/*
	if ( mFlags & FX_RELATIVE )
	{
		if ( mClientID < 0 || mClientID >= ENTITYNUM_WORLD )
		{	// we are somehow not bolted even though the flag is on?
			return false;
		}

		// Get our current position and direction
		if (mModelNum>=0 && mBoltNum>=0)	//bolt style
		{
		}
	}
	*/
	const float ftime = cg.frametime * 0.001f;
	const float time2 = ftime * ftime * 0.5f;

	for (int i = 0; i < 3; i++)
	{
		mControl1[i] = mControl1[i] + ftime * mControl1Vel[i] + time2 * mControl1Vel[i];
		mControl2[i] = mControl2[i] + ftime * mControl2Vel[i] + time2 * mControl2Vel[i];
	}
#else
/*
-------------------------
CBezier

Bezier curve line
-------------------------
*/
bool CBezier::Cull(void)
{
	vec3_t dir;

	VectorSubtract(mOrigin1, theFxHelper.refdef->vieworg, dir);

	//Check if it's in front of the viewer
	if (DotProduct(theFxHelper.refdef->viewaxis[0], dir) >= 0)
	{
		return false; //don't cull
	}

	VectorSubtract(mOrigin2, theFxHelper.refdef->vieworg, dir);

	//Check if it's in front of the viewer
	if (DotProduct(theFxHelper.refdef->viewaxis[0], dir) >= 0)
	{
		return false;
	}

	VectorSubtract(mControl1, theFxHelper.refdef->vieworg, dir);

	//Check if it's in front of the viewer
	if (DotProduct(theFxHelper.refdef->viewaxis[0], dir) >= 0)
	{
		return false;
	}

	return true; //all points behind viewer
}

//----------------------------
bool CBezier::Update(void)
{
	const float ftime = theFxHelper.mFrameTime * 0.001f;
	const float time2 = ftime * ftime * 0.5f;

	mControl1[0] = mControl1[0] + ftime * mControl1Vel[0] + time2 * mControl1Vel[0];
	mControl2[0] = mControl2[0] + ftime * mControl2Vel[0] + time2 * mControl2Vel[0];
	mControl1[1] = mControl1[1] + ftime * mControl1Vel[1] + time2 * mControl1Vel[1];
	mControl2[1] = mControl2[1] + ftime * mControl2Vel[1] + time2 * mControl2Vel[1];
	mControl1[2] = mControl1[2] + ftime * mControl1Vel[2] + time2 * mControl1Vel[2];
	mControl2[2] = mControl2[2] + ftime * mControl2Vel[2] + time2 * mControl2Vel[2];

	if (Cull() == false)
	{
#endif
		// Only update these if the thing is visible.
	UpdateSize();
	UpdateRGB();
	UpdateAlpha();

	Draw();

#ifdef SP_GAME
	return true;
}

//----------------------------
void CBezier::DrawSegment(vec3_t start, vec3_t end, const float texcoord1, const float texcoord2)
{
	vec3_t lineDir = {}, cross = {}, viewDir = {};
#else
	}
	return true;
}

//----------------------------
inline void CBezier::DrawSegment(vec3_t start, vec3_t end, const float texcoord1, const float texcoord2,
	const float segPercent, const float lastSegPercent)
{
	vec3_t lineDir, cross, viewDir;
#endif
	static vec3_t lastEnd[2];
	polyVert_t verts[4]{};

	VectorSubtract(end, start, lineDir);
#ifdef SP_GAME
	VectorSubtract(end, cg.refdef.vieworg, viewDir);
#else
	VectorSubtract(end, theFxHelper.refdef->vieworg, viewDir);
#endif
	CrossProduct(lineDir, viewDir, cross);
	VectorNormalize(cross);

#ifdef SP_GAME
	const float scale = mRefEnt.radius * 0.5f;
#else
	// scaleBottom is the width of the bottom edge of the quad, scaleTop is the width of the top edge
	const float scale = (mSizeStart + (mSizeEnd - mSizeStart) * lastSegPercent) * 0.5f;
	const float scaleTop = (mSizeStart + (mSizeEnd - mSizeStart) * segPercent) * 0.5f;
#endif

	//Construct the oriented quad
	if (mInit)
	{
		VectorCopy(lastEnd[0], verts[0].xyz);
		VectorCopy(lastEnd[1], verts[1].xyz);
	}
	else
	{
		VectorMA(start, -scale, cross, verts[0].xyz);
		VectorMA(start, scale, cross, verts[1].xyz);
	}

	verts[0].st[0] = 0.0f;
	verts[0].st[1] = texcoord1;

	verts[0].modulate[0] = mRefEnt.shaderRGBA[0] * (1.0f - texcoord1);
	verts[0].modulate[1] = mRefEnt.shaderRGBA[1] * (1.0f - texcoord1);
	verts[0].modulate[2] = mRefEnt.shaderRGBA[2] * (1.0f - texcoord1);
	verts[0].modulate[3] = mRefEnt.shaderRGBA[3];

	verts[1].st[0] = 1.0f;
	verts[1].st[1] = texcoord1;
	verts[1].modulate[0] = mRefEnt.shaderRGBA[0] * (1.0f - texcoord1);
	verts[1].modulate[1] = mRefEnt.shaderRGBA[1] * (1.0f - texcoord1);
	verts[1].modulate[2] = mRefEnt.shaderRGBA[2] * (1.0f - texcoord1);
	verts[1].modulate[3] = mRefEnt.shaderRGBA[3];

	if (texcoord1 == 0.0f)
	{
#ifdef SP_GAME
		verts[0].modulate[0] = 0;
		verts[0].modulate[1] = 0;
		verts[0].modulate[2] = 0;
		verts[0].modulate[3] = 0;
		verts[1].modulate[0] = 0;
		verts[1].modulate[1] = 0;
		verts[1].modulate[2] = 0;
		verts[1].modulate[3] = 0;
	}

	VectorMA(end, scale, cross, verts[2].xyz);
#else
		for (int k = 0; k < 4; k++)
		{
			verts[0].modulate[k] = verts[1].modulate[k] = 0;
		}
	}

	VectorMA(end, scaleTop, cross, verts[2].xyz);
#endif
	verts[2].st[0] = 1.0f;
	verts[2].st[1] = texcoord2;
	verts[2].modulate[0] = mRefEnt.shaderRGBA[0] * (1.0f - texcoord2);
	verts[2].modulate[1] = mRefEnt.shaderRGBA[1] * (1.0f - texcoord2);
	verts[2].modulate[2] = mRefEnt.shaderRGBA[2] * (1.0f - texcoord2);
	verts[2].modulate[3] = mRefEnt.shaderRGBA[3];

#ifdef SP_GAME
	VectorMA(end, -scale, cross, verts[3].xyz);
#else
	VectorMA(end, -scaleTop, cross, verts[3].xyz);
#endif
	verts[3].st[0] = 0.0f;
	verts[3].st[1] = texcoord2;
	verts[3].modulate[0] = mRefEnt.shaderRGBA[0] * (1.0f - texcoord2);
	verts[3].modulate[1] = mRefEnt.shaderRGBA[1] * (1.0f - texcoord2);
	verts[3].modulate[2] = mRefEnt.shaderRGBA[2] * (1.0f - texcoord2);
	verts[3].modulate[3] = mRefEnt.shaderRGBA[3];

#ifdef SP_GAME
	cgi_R_AddPolyToScene(mRefEnt.customShader, 4, verts);
#else
	theFxHelper.AddPolyToScene(mRefEnt.customShader, 4, verts);
#endif

	VectorCopy(verts[2].xyz, lastEnd[1]);
	VectorCopy(verts[3].xyz, lastEnd[0]);

	mInit = true;
}

constexpr float BEZIER_RESOLUTION = 16.0f;

//----------------------------
#ifdef SP_GAME
void CBezier::Draw()
{
	vec3_t pos{}, old_pos = {};
#else
void CBezier::Draw(void)
{
	vec3_t pos{}, old_pos;
#endif
	constexpr float incr = 1.0f / BEZIER_RESOLUTION;

	VectorCopy(mOrigin1, old_pos);

	mInit = false; //Signify a new batch for vert gluing

	// Calculate the texture coords so the texture can stretch along the whole bezier
	//	if ( mFlags & FXF_WRAP )
	//	{
	//		tex = m_stScale / 1.0f;
	//	}

	float tc1 = 0.0f;

	for (float mu = incr; mu <= 1.0f; mu += incr)
	{
		constexpr float tex = 1.0f;
		//Four point curve
		const float mum1 = 1 - mu;
		const float mum13 = mum1 * mum1 * mum1;
		const float mu3 = mu * mu * mu;
		const float group1 = 3 * mu * mum1 * mum1;
		const float group2 = 3 * mu * mu * mum1;

		for (int i = 0; i < 3; i++)
		{
			pos[i] = mum13 * mOrigin1[i] + group1 * mControl1[i] + group2 * mControl2[i] + mu3 * mOrigin2[i];
		}

		//		if ( m_flags & FXF_WRAP )
		//		{
		const float tc2 = mu * tex;

#ifdef SP_GAME
		//		}
		//		else
		//		{
		//			// Texture will get mapped onto each segement
		//			tc1 = 0.0f;
		//			tc2 = 1.0f;
		//		}

		//Draw it
		DrawSegment(old_pos, pos, tc1, tc2);
#else
		//Draw it
		DrawSegment(old_pos, pos, tc1, tc2, mu, mu - incr);
#endif

		VectorCopy(pos, old_pos);
		tc1 = tc2;
	}

	drawnFx++;
#ifdef SP_GAME
	mLines++; // NOT REALLY A LINE
}

/*
-------------------------
CFlash

Full screen flash
-------------------------
*/

//----------------------------
bool CFlash::Update()
{
	UpdateRGB();
	Draw();

	return true;
}

//----------------------------
void CFlash::Init()
{
	vec3_t dif = {};

	VectorSubtract(mOrigin1, cg.refdef.vieworg, dif);
	const float dis = VectorNormalize(dif);

	float mod = DotProduct(dif, cg.refdef.viewaxis[0]);

	if (dis > 600 || mod < 0.5f && dis > 100)
	{
#else
}

/*
-------------------------
CFlash

Full screen flash
-------------------------
*/

//----------------------------
bool CFlash::Update(void)
{
	if (UpdateOrigin() == false)
	{
		// we are marked for death
		return false;
	}

	UpdateSize();
	mRefEnt.radius *= mRadiusModifier;
	UpdateRGB();
	UpdateAlpha();

	Draw();
	return true;
}

static bool FX_WorldToScreen(vec3_t worldCoord, float* x, float* y)
{
	vec3_t local, transformed{};
	vec3_t vfwd, vright, vup;

	//NOTE: did it this way because most draw functions expect virtual 640x480 coords
	//	and adjust them for current resolution
	constexpr int xcenter = 640 / 2; //gives screen coords in virtual 640x480, to be adjusted when drawn
	constexpr int ycenter = 480 / 2; //gives screen coords in virtual 640x480, to be adjusted when drawn

	VectorSubtract(worldCoord, theFxHelper.refdef->vieworg, local);

	AngleVectors(theFxHelper.refdef->viewangles, vfwd, vright, vup);

	transformed[0] = DotProduct(local, vright);
	transformed[1] = DotProduct(local, vup);
	transformed[2] = DotProduct(local, vfwd);

	// Make sure Z is not negative.
	if (transformed[2] < 0.01)
	{
		return false;
	}
	// Simple convert to screen coords.
	const float xzi = xcenter / transformed[2] * (90.0 / theFxHelper.refdef->fov_x);
	const float yzi = ycenter / transformed[2] * (90.0 / theFxHelper.refdef->fov_y);

	*x = xcenter + xzi * transformed[0];
	*y = ycenter - yzi * transformed[1];

	return true;
}

//----------------------------
void CFlash::Init(void)
{
	// 10/19/01 kef -- maybe we want to do something different here for localized flashes, but right
	//now I want to be sure that whatever RGB changes occur to a non-localized flash will also occur
	//to a localized flash (so I'll have the same initial RGBA values for both...I need them sync'd for an effect)

	vec3_t dif;
	constexpr float maxRange = 900;

	VectorSubtract(mOrigin1, theFxHelper.refdef->vieworg, dif);
	const float dis = VectorNormalize(dif);

	float mod = DotProduct(dif, theFxHelper.refdef->viewaxis[0]);

	if (dis > maxRange || mod < 0.5f && dis > 100)
	{
#endif
		mod = 0.0f;
	}
	else if (mod < 0.5f && dis <= 100)
	{
		mod += 1.1f;
	}

#ifdef SP_GAME
	mod *= 1.0f - dis * dis / (600.0f * 600.0f);
#else
	mod *= 1.0f - dis * dis / (maxRange * maxRange);
#endif

	VectorScale(mRGBStart, mod, mRGBStart);
	VectorScale(mRGBEnd, mod, mRGBEnd);

#ifdef SP_GAME
}

//----------------------------
void CFlash::Draw()
{
	// Interestingly, if znear is set > than this, then the flash
	// doesn't appear at all.
	constexpr float FLASH_DISTANCE_FROM_VIEWER = 8.0f;

	mRefEnt.reType = RT_SPRITE;

	for (float& i : mRefEnt.lightingOrigin)
	{
		if (i > 1.0f)
		{
			i = 1.0f;
		}
		else if (i < 0.0f)
		{
			i = 0.0f;
		}
	}
	mRefEnt.shaderRGBA[0] = mRefEnt.lightingOrigin[0] * 255;
	mRefEnt.shaderRGBA[1] = mRefEnt.lightingOrigin[1] * 255;
	mRefEnt.shaderRGBA[2] = mRefEnt.lightingOrigin[2] * 255;
	mRefEnt.shaderRGBA[3] = 255;

	VectorCopy(cg.refdef.vieworg, mRefEnt.origin);
	VectorMA(mRefEnt.origin, FLASH_DISTANCE_FROM_VIEWER, cg.refdef.viewaxis[0], mRefEnt.origin);

	// This is assuming that the screen is wider than it is tall.
	mRefEnt.radius = FLASH_DISTANCE_FROM_VIEWER * tan(DEG2RAD(cg.refdef.fov_x * 0.5f));

	theFxHelper.AddFxToScene(&mRefEnt);

	drawnFx++;
}
#else
	if (mFlags & FX_LOCALIZED_FLASH)
	{
		FX_WorldToScreen(mOrigin1, &mScreenX, &mScreenY);

		// modify size of localized flash based on distance to effect (but not orientation)
		if (dis > 100 && dis < maxRange)
		{
			mRadiusModifier = 1.0f - dis * dis / (maxRange * maxRange);
		}
	}
}

//----------------------------
void CFlash::Draw(void)
{
	// Interestingly, if znear is set > than this, then the flash
	// doesn't appear at all.
	mRefEnt.reType = RT_SPRITE;

	if (mFlags & FX_LOCALIZED_FLASH)
	{
		vec4_t color{};

		color[0] = mRefEnt.shaderRGBA[0] / 255.0;
		color[1] = mRefEnt.shaderRGBA[1] / 255.0;
		color[2] = mRefEnt.shaderRGBA[2] / 255.0;
		color[3] = mRefEnt.shaderRGBA[3] / 255.0;

		// add this 2D effect to the proper list. it will get drawn after the trap->RenderScene call
		theFxScheduler.Add2DEffect(mScreenX, mScreenY, mRefEnt.radius, mRefEnt.radius, color, mRefEnt.customShader);
	}
	else
	{
		constexpr float FLASH_DISTANCE_FROM_VIEWER = 12.0f;
		VectorCopy(theFxHelper.refdef->vieworg, mRefEnt.origin);
		VectorMA(mRefEnt.origin, FLASH_DISTANCE_FROM_VIEWER, theFxHelper.refdef->viewaxis[0], mRefEnt.origin);

		// This is assuming that the screen is wider than it is tall.
		mRefEnt.radius = FLASH_DISTANCE_FROM_VIEWER * tan(DEG2RAD(theFxHelper.refdef->fov_x * 0.5f));

		theFxHelper.AddFxToScene(&mRefEnt);
	}
	drawnFx++;
}

void FX_AddPrimitive(CEffect** p_effect, int kill_time);

void FX_FeedTrail(const effectTrailArgStruct_t* a)
{
	auto fx = new CTrail;
	int i = 0;

	while (i < 4)
	{
		VectorCopy(a->mVerts[i].origin, fx->mVerts[i].origin);
		VectorCopy(a->mVerts[i].rgb, fx->mVerts[i].rgb);
		VectorCopy(a->mVerts[i].destrgb, fx->mVerts[i].destrgb);
		VectorCopy(a->mVerts[i].curRGB, fx->mVerts[i].curRGB);
		fx->mVerts[i].alpha = a->mVerts[i].alpha;
		fx->mVerts[i].destAlpha = a->mVerts[i].destAlpha;
		fx->mVerts[i].curAlpha = a->mVerts[i].curAlpha;
		fx->mVerts[i].ST[0] = a->mVerts[i].ST[0];
		fx->mVerts[i].ST[1] = a->mVerts[i].ST[1];
		fx->mVerts[i].destST[0] = a->mVerts[i].destST[0];
		fx->mVerts[i].destST[1] = a->mVerts[i].destST[1];
		fx->mVerts[i].curST[0] = a->mVerts[i].curST[0];
		fx->mVerts[i].curST[1] = a->mVerts[i].curST[1];
		i++;
	}

	fx->SetFlags(a->mSetFlags);

	fx->mShader = a->mShader;

	FX_AddPrimitive(reinterpret_cast<CEffect**>(&fx), a->mKillTime);
}
#endif

// end
