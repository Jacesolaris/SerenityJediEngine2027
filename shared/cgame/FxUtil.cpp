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
#if !defined(FX_SCHEDULER_H_INC)
#include "cgame/FxScheduler.h"
#include "q_profile.h"
#endif

vec3_t WHITE = { 1.0f, 1.0f, 1.0f };
extern void FX_CopeWithAnyLoadedSaveGames();
#else
#include "client/client.h"
#include "cgame/FxScheduler.h"

vec3_t WHITE = { 1.0f, 1.0f, 1.0f };
#endif

struct SEffectList
{
	CEffect* mEffect;
	int mKillTime;
	bool mPortal;
};

constexpr auto PI = 3.14159f;

SEffectList effectList[MAX_EFFECTS];
SEffectList* nextValidEffect;
SFxHelper theFxHelper;

int activeFx = 0;
#ifdef SP_GAME
int mMax = 0;
int mMaxTime = 0;
int drawnFx;
int mParticles;
int mOParticles;
int mLines;
int mTails;
qboolean fxInitialized = qfalse;

//-------------------------
// FX_Free
//
// Frees all FX
//-------------------------
bool FX_Free()
{
#else
int drawnFx;
qboolean fxInitialized = qfalse;

//-------------------------
// FX_Free
//
// Frees all FX
//-------------------------
bool FX_Free(const bool templates)
{
#endif
	for (auto& i : effectList)
	{
		if (i.mEffect)
		{
			delete i.mEffect;
		}

		i.mEffect = nullptr;
	}

	activeFx = 0;

#ifdef SP_GAME
	theFxScheduler.Clean();
#else
	theFxScheduler.Clean(templates);
#endif
	return true;
}

//-------------------------
// FX_Stop
//
// Frees all active FX but leaves the templates
//-------------------------
void FX_Stop()
{
	for (auto& i : effectList)
	{
		if (i.mEffect)
		{
			delete i.mEffect;
		}

		i.mEffect = nullptr;
	}

	activeFx = 0;

	theFxScheduler.Clean(false);
}

//-------------------------
// FX_Init
//
// Preps system for use
//-------------------------
#ifdef SP_GAME
int FX_Init()
{
#else
int FX_Init(refdef_t* refdef)
{
#endif
	//	FX_Free( true );
	if (fxInitialized == qfalse)
	{
		fxInitialized = qtrue;

		for (auto& i : effectList)
		{
			i.mEffect = nullptr;
		}
	}

#ifdef SP_GAME
	FX_Free();

	mMax = 0;
	mMaxTime = 0;

	nextValidEffect = &effectList[0];

	theFxHelper.Init();

	FX_CopeWithAnyLoadedSaveGames();

	return true;
}
#else
	nextValidEffect = &effectList[0];

#ifdef _DEBUG
	fx_freeze = Cvar_Get("fx_freeze", "0", CVAR_CHEAT);
#endif
	fx_debug = Cvar_Get("fx_debug", "0", CVAR_TEMP);
	fx_countScale = Cvar_Get("fx_countScale", "1", CVAR_ARCHIVE_ND);
	fx_nearCull = Cvar_Get("fx_nearCull", "16", CVAR_ARCHIVE_ND);
	fx_optimizedParticles = Cvar_Get("fx_optimizedParticles", "0", CVAR_ARCHIVE);

	theFxHelper.ReInit(refdef);

	return true;
}

void FX_SetRefDef(refdef_t* refdef)
{
	theFxHelper.refdef = refdef;
}
#endif

//-------------------------
// FX_FreeMember
//-------------------------
static void FX_FreeMember(SEffectList* obj)
{
	if (obj == nullptr)
	{
		return;
	}

	if (obj->mEffect)
	{
		obj->mEffect->Die();
		delete obj->mEffect;
		obj->mEffect = nullptr;
	}

	// May as well mark this to be used next
	nextValidEffect = obj;

	if (activeFx > 0)
	{
		activeFx--;
	}
}

//-------------------------
// FX_GetValidEffect
//
// Finds an unused effect slot
//
// Note - in the editor, this function may return NULL, indicating that all
// effects are being stopped.
//-------------------------
static SEffectList* FX_GetValidEffect()
{
	if (nextValidEffect == nullptr)
	{
		nextValidEffect = &effectList[0];
	}
	if (nextValidEffect->mEffect == nullptr)
	{
		return nextValidEffect;
	}

	int i = 0;
	SEffectList* ef = nullptr;

	// Blah..plow through the list till we find something that is currently untainted
	for (i = 0, ef = effectList; i < MAX_EFFECTS; i++, ef++)
	{
		if (ef->mEffect == nullptr)
		{
			return ef;
		}
	}

	// report the error.
#ifndef FINAL_BUILD
	theFxHelper.Print("FX system out of effects\n");
#endif

	// Hmmm.. just trashing the first effect in the list is a poor approach
	FX_FreeMember(&effectList[0]);

	// Recursive call
	return nextValidEffect;
}

#ifdef SP_GAME
//-------------------------
// FX_ActiveFx
//
// Returns whether these are any active or scheduled effects
//-------------------------
bool FX_ActiveFx()
{
	return activeFx > 0 || theFxScheduler.NumScheduledFx() > 0;
}

//-------------------------
// FX_Add
//
// Adds all fx to the view
//-------------------------
void FX_Add(const bool portal)
{
	PROFILE_ZONE("FX: update + draw effects");
#else
//-------------------------
// FX_Add
//
// Adds all fx to the view
//-------------------------
void FX_Add(const bool portal)
{
#endif
	int i = 0;
	SEffectList* ef = nullptr;

	drawnFx = 0;

#ifdef SP_GAME
	mParticles = 0;
	mOParticles = 0;
	mLines = 0;
	mTails = 0;

	int numFx = activeFx; //but stop when there can't be any more left!
	for (i = 0, ef = effectList; i < MAX_EFFECTS && numFx; i++, ef++)
	{
		if (ef->mEffect != nullptr)
		{
			--numFx;
#else
	int num_fx = activeFx; //but stop when there can't be any more left!
	for (i = 0, ef = effectList; i < MAX_EFFECTS && num_fx; i++, ef++)
	{
		if (ef->mEffect != nullptr)
		{
			--num_fx;
#endif
			if (portal != ef->mPortal)
			{
				continue; //this one does not render in this scene
			}
			// Effect is active
			if (theFxHelper.mTime > ef->mKillTime)
			{
				// Clean up old effects, calling any death effects as needed
				// this flag just has to be cleared otherwise death effects might not happen correctly
				ef->mEffect->ClearFlags(FX_KILL_ON_IMPACT);
				FX_FreeMember(ef);
			}
			else
			{
				if (ef->mEffect->Update() == false)
				{
					// We've been marked for death
					FX_FreeMember(ef);
				}
			}
		}
	}

#ifdef SP_GAME
	if (fx_debug.integer == 2 && !portal)
	{
		if (theFxHelper.mFrameTime > 100 || theFxHelper.mFrameTime < 5)
			theFxHelper.Print("theFxHelper.mFrameTime = %i\n", theFxHelper.mFrameTime);
	}
	if (fx_debug.integer == 1 && !portal)
	{
		if (theFxHelper.mTime > mMaxTime)
		{
			// decay pretty harshly when we do it
			mMax *= 0.9f;
			mMaxTime = theFxHelper.mTime + 200; // decay 5 times a second if we haven't set a new max
		}
		if (activeFx > mMax)
		{
			// but we can never be less that the current activeFx count
			mMax = activeFx;
			mMaxTime = theFxHelper.mTime + 4000; // since we just increased the max, hold it for at least 4 seconds
		}

		// Particles
		if (mParticles > 500)
		{
			theFxHelper.Print(">Particles  ^1%4i  ", mParticles);
		}
		else if (mParticles > 250)
		{
			theFxHelper.Print(">Particles  ^3%4i  ", mParticles);
		}
		else
		{
			theFxHelper.Print(">Particles  %4i  ", mParticles);
		}

		// Lines
		if (mLines > 500)
		{
			theFxHelper.Print(">Lines ^1%4i\n", mLines);
		}
		else if (mLines > 250)
		{
			theFxHelper.Print(">Lines ^3%4i\n", mLines);
		}
		else
		{
			theFxHelper.Print(">Lines %4i\n", mLines);
		}

		// OParticles
		if (mOParticles > 500)
		{
			theFxHelper.Print(">OParticles ^1%4i  ", mOParticles);
		}
		else if (mOParticles > 250)
		{
			theFxHelper.Print(">OParticles ^3%4i  ", mOParticles);
		}
		else
		{
			theFxHelper.Print(">OParticles %4i  ", mOParticles);
		}

		// Tails
		if (mTails > 400)
		{
			theFxHelper.Print(">Tails ^1%4i\n", mTails);
		}
		else if (mTails > 200)
		{
			theFxHelper.Print(">Tails ^3%4i\n", mTails);
		}
		else
		{
			theFxHelper.Print(">Tails %4i\n", mTails);
		}

		// Active
		if (activeFx > 600)
		{
			theFxHelper.Print(">Active     ^1%4i  ", activeFx);
		}
		else if (activeFx > 400)
		{
			theFxHelper.Print(">Active     ^3%4i  ", activeFx);
		}
		else
		{
			theFxHelper.Print(">Active     %4i  ", activeFx);
		}

		// Drawn
		if (drawnFx > 600)
		{
			theFxHelper.Print(">Drawn ^1%4i  ", drawnFx);
		}
		else if (drawnFx > 400)
		{
			theFxHelper.Print(">Drawn ^3%4i  ", drawnFx);
		}
		else
		{
			theFxHelper.Print(">Drawn %4i  ", drawnFx);
		}

		// Max
		if (mMax > 600)
		{
			theFxHelper.Print(">Max ^1%4i  ", mMax);
		}
		else if (mMax > 400)
		{
			theFxHelper.Print(">Max ^3%4i  ", mMax);
		}
		else
		{
			theFxHelper.Print(">Max %4i  ", mMax);
		}

		// Scheduled
		if (theFxScheduler.NumScheduledFx() > 100)
		{
			theFxHelper.Print(">Scheduled ^1%4i\n", theFxScheduler.NumScheduledFx());
		}
		else if (theFxScheduler.NumScheduledFx() > 50)
		{
			theFxHelper.Print(">Scheduled ^3%4i\n", theFxScheduler.NumScheduledFx());
		}
		else
		{
			theFxHelper.Print(">Scheduled %4i\n", theFxScheduler.NumScheduledFx());
		}
#else
	if (fx_debug->integer && !portal)
	{
		theFxHelper.Print("Active    FX: %i\n", activeFx);
		theFxHelper.Print("Drawn     FX: %i\n", drawnFx);
		theFxHelper.Print("Scheduled FX: %i High: %i\n", theFxScheduler.NumScheduledFx(),
			theFxScheduler.GetHighWatermark());
#endif
	}
}

//-------------------------
// FX_AddPrimitive
//
// Note - in the editor, this function may change *pEffect to NULL, indicating that
// all effects are being stopped.
//-------------------------
extern bool gEffectsInPortal; //from FXScheduler.cpp so i don't have to pass it in on EVERY FX_ADD*
void FX_AddPrimitive(CEffect** p_effect, const int kill_time)
{
	if (p_effect == nullptr || *p_effect == nullptr)
	{
		return;
	}

	SEffectList* item = FX_GetValidEffect();

	if (item == nullptr)
	{
		delete* p_effect;
		*p_effect = nullptr;
		return;
	}

	item->mEffect = *p_effect;
	item->mKillTime = theFxHelper.mTime + kill_time;
	item->mPortal = gEffectsInPortal; //global set in AddScheduledEffects

	activeFx++;

	// Stash these in the primitive so it has easy access to the vals
	(*p_effect)->SetTimeStart(theFxHelper.mTime);
	(*p_effect)->SetTimeEnd(theFxHelper.mTime + kill_time);
}

//-------------------------
//  FX_AddParticle
//-------------------------
#ifdef SP_GAME
CParticle* FX_AddParticle(const int client_id, const vec3_t org, const vec3_t vel, const vec3_t accel,
	const float gravity,
	const float size1, const float size2, const float size_parm,
	const float alpha1, const float alpha2, const float alpha_parm,
	const vec3_t s_rgb, const vec3_t e_rgb, const float rgb_parm,
	const float rotation, const float rotation_delta,
	const vec3_t min, const vec3_t max, const float elasticity,
	const int death_id, const int impact_id,
	const int kill_time, const qhandle_t shader, const int flags, const int model_num,
	const int bolt_num)
{
#else
CParticle* FX_AddParticle(vec3_t org, vec3_t vel, vec3_t accel, const float size1, const float size2,
	const float size_parm,
	const float alpha1, const float alpha2, const float alpha_parm,
	vec3_t s_rgb, vec3_t e_rgb, const float rgb_parm,
	const float rotation, const float rotation_delta,
	vec3_t min, vec3_t max, const float elasticity,
	const int death_id, const int impact_id,
	const int kill_time, const qhandle_t shader, const int flags = 0,
	const EMatImpactEffect mat_impact_fx, const int fx_parm,
	CGhoul2Info_v* ghoul2, const int entNum, const int model_num,
	const int bolt_num)
{
#endif
	if (theFxHelper.mFrameTime < 1)
	{
		// disallow adding effects when the system is paused
		return nullptr;
	}

#ifdef SP_GAME
	auto* fx = new CParticle;

	if (fx)
	{
		if (flags & FX_RELATIVE && client_id >= 0)
		{
#else
	auto fx = new CParticle;

	if (fx)
	{
		if (flags & FX_RELATIVE && ghoul2 != nullptr)
		{
#endif
			fx->SetOrigin1(nullptr);
			fx->SetOrgOffset(org);
#ifdef SP_GAME
			fx->SetClient(client_id, model_num, bolt_num);
		}
		else
		{
			fx->SetOrigin1(org);
		}
		fx->SetVel(vel);
		fx->SetAccel(accel);
		fx->SetGravity(gravity);
#else
			fx->SetBoltinfo(ghoul2, entNum, model_num, bolt_num);
		}
		else
		{
			fx->SetOrigin1(org);
		}
		fx->SetOrigin1(org);
		fx->SetMatImpactFX(mat_impact_fx);
		fx->SetMatImpactParm(fx_parm);
		fx->SetVel(vel);
		fx->SetAccel(accel);
#endif

		// RGB----------------
		fx->SetRGBStart(s_rgb);
		fx->SetRGBEnd(e_rgb);

		if ((flags & FX_RGB_PARM_MASK) == FX_RGB_WAVE)
		{
			fx->SetRGBParm(rgb_parm * PI * 0.001f);
		}
		else if (flags & FX_RGB_PARM_MASK)
		{
			// rgbParm should be a value from 0-100..
			fx->SetRGBParm(rgb_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		// Alpha----------------
		fx->SetAlphaStart(alpha1);
		fx->SetAlphaEnd(alpha2);

		if ((flags & FX_ALPHA_PARM_MASK) == FX_ALPHA_WAVE)
		{
			fx->SetAlphaParm(alpha_parm * PI * 0.001f);
		}
		else if (flags & FX_ALPHA_PARM_MASK)
		{
			fx->SetAlphaParm(alpha_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		// Size----------------
		fx->SetSizeStart(size1);
		fx->SetSizeEnd(size2);

		if ((flags & FX_SIZE_PARM_MASK) == FX_SIZE_WAVE)
		{
			fx->SetSizeParm(size_parm * PI * 0.001f);
		}
		else if (flags & FX_SIZE_PARM_MASK)
		{
			fx->SetSizeParm(size_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		fx->SetFlags(flags);
		fx->SetShader(shader);
		fx->SetRotation(rotation);
		fx->SetRotationDelta(rotation_delta);
		fx->SetElasticity(elasticity);
		fx->SetMin(min);
		fx->SetMax(max);
		fx->SetDeathFxID(death_id);
		fx->SetImpactFxID(impact_id);

#ifndef SP_GAME
		fx->Init();
#endif

		CEffect* base_fx = fx;
		FX_AddPrimitive(&base_fx, kill_time);
		if (base_fx == nullptr)
		{
			fx = nullptr;
		}
		// in the editor, fx may now be NULL
	}

	return fx;
}

//-------------------------
//  FX_AddLine
//-------------------------
#ifdef SP_GAME
CLine* FX_AddLine(const int client_id, vec3_t start, vec3_t end, const float size1, const float size2,
	const float size_parm,
	const float alpha1, const float alpha2, const float alpha_parm,
	vec3_t s_rgb, vec3_t e_rgb, const float rgb_parm,
	const int kill_time, const qhandle_t shader, const int impact_fx_id, const int flags,
	const int model_num, const int bolt_num)
{
#else
CLine* FX_AddLine(vec3_t start, vec3_t end, const float size1, const float size2, const float size_parm,
	const float alpha1, const float alpha2, const float alpha_parm,
	vec3_t s_rgb, vec3_t e_rgb, const float rgb_parm,
	const int kill_time, const qhandle_t shader, const int flags = 0,
	const EMatImpactEffect mat_impact_fx, const int fx_parm,
	CGhoul2Info_v* ghoul2, const int entNum, const int model_num, const int bolt_num)
{
#endif
	if (theFxHelper.mFrameTime < 1)
	{
		// disallow adding new effects when the system is paused
		return nullptr;
	}

#ifdef SP_GAME
	auto* fx = new CLine;

	if (fx)
	{
		if (flags & FX_RELATIVE && client_id >= 0)
		{
#else
	auto fx = new CLine;

	if (fx)
	{
		if (flags & FX_RELATIVE && ghoul2 != nullptr)
		{
#endif
			fx->SetOrigin1(nullptr);
			fx->SetOrgOffset(start); //offset from bolt pos
			fx->SetVel(end); //vel is the vector offset from bolt+orgOffset
#ifdef SP_GAME
			fx->SetClient(client_id, model_num, bolt_num);
#else
			fx->SetBoltinfo(ghoul2, entNum, model_num, bolt_num);
#endif
		}
		else
		{
			fx->SetOrigin1(start);
			fx->SetOrigin2(end);
		}
#ifndef SP_GAME
		fx->SetMatImpactFX(mat_impact_fx);
		fx->SetMatImpactParm(fx_parm);
#endif
		// RGB----------------
		fx->SetRGBStart(s_rgb);
		fx->SetRGBEnd(e_rgb);

		if ((flags & FX_RGB_PARM_MASK) == FX_RGB_WAVE)
		{
			fx->SetRGBParm(rgb_parm * PI * 0.001f);
		}
		else if (flags & FX_RGB_PARM_MASK)
		{
			// rgbParm should be a value from 0-100..
			fx->SetRGBParm(rgb_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		// Alpha----------------
		fx->SetAlphaStart(alpha1);
		fx->SetAlphaEnd(alpha2);

		if ((flags & FX_ALPHA_PARM_MASK) == FX_ALPHA_WAVE)
		{
			fx->SetAlphaParm(alpha_parm * PI * 0.001f);
		}
		else if (flags & FX_ALPHA_PARM_MASK)
		{
			fx->SetAlphaParm(alpha_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		// Size----------------
		fx->SetSizeStart(size1);
		fx->SetSizeEnd(size2);

		if ((flags & FX_SIZE_PARM_MASK) == FX_SIZE_WAVE)
		{
			fx->SetSizeParm(size_parm * PI * 0.001f);
		}
		else if (flags & FX_SIZE_PARM_MASK)
		{
			fx->SetSizeParm(size_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		fx->SetShader(shader);
		fx->SetFlags(flags);

		fx->SetSTScale(1.0f, 1.0f);
#ifdef SP_GAME
		fx->SetImpactFxID(impact_fx_id);
#endif
		//fx->SetImpactFxID(impact_fx_id);

		CEffect* base_fx = fx;
		FX_AddPrimitive(&base_fx, kill_time);
		if (base_fx == nullptr)
		{
			fx = nullptr;
		}
		// in the editor, fx may now be NULL
	}

	return fx;
}

//-------------------------
//  FX_AddElectricity
//-------------------------
#ifdef SP_GAME
CElectricity* FX_AddElectricity(const int client_id, vec3_t start, vec3_t end, const float size1, const float size2,
	const float size_parm,
	const float alpha1, const float alpha2, const float alpha_parm,
	vec3_t s_rgb, vec3_t e_rgb, const float rgb_parm,
	const float chaos, const int kill_time, const qhandle_t shader, const int flags,
	const int model_num, const int bolt_num)
{
#else
CElectricity* FX_AddElectricity(vec3_t start, vec3_t end, const float size1, const float size2, const float size_parm,
	const float alpha1, const float alpha2, const float alpha_parm,
	vec3_t s_rgb, vec3_t e_rgb, const float rgb_parm,
	const float chaos, const int kill_time, const qhandle_t shader, const int flags = 0,
	const EMatImpactEffect mat_impact_fx /*MATIMPACTFX_NONE*/, const int fx_parm /*-1*/,
	CGhoul2Info_v* ghoul2/*0*/, const int entNum/*-1*/, const int model_num/*-1*/,
	const int bolt_num/*-1*/)
{
#endif
	if (theFxHelper.mFrameTime < 1)
	{
		// disallow adding new effects when the system is paused
		return nullptr;
	}

#ifdef SP_GAME
	auto* fx = new CElectricity;

	if (fx)
	{
		if (flags & FX_RELATIVE && client_id >= 0)
		{
#else
	auto fx = new CElectricity;

	if (fx)
	{
		if (flags & FX_RELATIVE && ghoul2 != nullptr)
		{
#endif
			fx->SetOrigin1(nullptr);
			fx->SetOrgOffset(start); //offset
			fx->SetVel(end); //vel is the vector offset from bolt+orgOffset
#ifdef SP_GAME
			fx->SetClient(client_id, model_num, bolt_num);
#else
			fx->SetBoltinfo(ghoul2, entNum, model_num, bolt_num);
#endif
		}
		else
		{
			fx->SetOrigin1(start);
			fx->SetOrigin2(end);
		}
#ifndef SP_GAME
		fx->SetMatImpactFX(mat_impact_fx);
		fx->SetMatImpactParm(fx_parm);
#endif

		// RGB----------------
		fx->SetRGBStart(s_rgb);
		fx->SetRGBEnd(e_rgb);

		if ((flags & FX_RGB_PARM_MASK) == FX_RGB_WAVE)
		{
			fx->SetRGBParm(rgb_parm * PI * 0.001f);
		}
		else if (flags & FX_RGB_PARM_MASK)
		{
			// rgbParm should be a value from 0-100..
			fx->SetRGBParm(rgb_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		// Alpha----------------
		fx->SetAlphaStart(alpha1);
		fx->SetAlphaEnd(alpha2);

		if ((flags & FX_ALPHA_PARM_MASK) == FX_ALPHA_WAVE)
		{
			fx->SetAlphaParm(alpha_parm * PI * 0.001f);
		}
		else if (flags & FX_ALPHA_PARM_MASK)
		{
			fx->SetAlphaParm(alpha_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		// Size----------------
		fx->SetSizeStart(size1);
		fx->SetSizeEnd(size2);

		if ((flags & FX_SIZE_PARM_MASK) == FX_SIZE_WAVE)
		{
			fx->SetSizeParm(size_parm * PI * 0.001f);
		}
		else if (flags & FX_SIZE_PARM_MASK)
		{
			fx->SetSizeParm(size_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		fx->SetShader(shader);
		fx->SetFlags(flags);
		fx->SetChaos(chaos);

		fx->SetSTScale(1.0f, 1.0f);

		CEffect* base_fx = fx;
		FX_AddPrimitive(&base_fx, kill_time);
		if (base_fx == nullptr)
		{
			fx = nullptr;
		}
		// in the editor, fx may now be NULL?
		if (fx)
		{
			fx->Initialize();
		}
	}

	return fx;
}

//-------------------------
//  FX_AddTail
//-------------------------
#ifdef SP_GAME
CTail* FX_AddTail(const int client_id, vec3_t org, vec3_t vel, vec3_t accel,
	const float size1, const float size2, const float size_parm,
	const float length1, const float length2, const float length_parm,
	const float alpha1, const float alpha2, const float alpha_parm,
	vec3_t s_rgb, vec3_t e_rgb, const float rgb_parm,
	vec3_t min, vec3_t max, const float elasticity,
	const int death_id, const int impact_id,
	const int kill_time, const qhandle_t shader, const int flags, const int model_num, const int bolt_num)
{
#else
CTail* FX_AddTail(vec3_t org, vec3_t vel, vec3_t accel,
	const float size1, const float size2, const float size_parm,
	const float length1, const float length2, const float length_parm,
	const float alpha1, const float alpha2, const float alphaParm,
	vec3_t s_rgb, vec3_t e_rgb, const float rgb_parm,
	vec3_t min, vec3_t max, const float elasticity,
	const int death_id, const int impact_id,
	const int kill_time, const qhandle_t shader, const int flags = 0,
	const EMatImpactEffect mat_impact_fx /*MATIMPACTFX_NONE*/, const int fx_parm /*-1*/,
	CGhoul2Info_v* ghoul2/*0*/, const int entNum/*-1*/, const int model_num/*-1*/, const int bolt_num/*-1*/)
{
#endif
	if (theFxHelper.mFrameTime < 1)
	{
		// disallow adding effects when the system is paused
		return nullptr;
	}

#ifdef SP_GAME
	auto* fx = new CTail;

	if (fx)
	{
		if (flags & FX_RELATIVE && client_id >= 0)
		{
#else
	auto fx = new CTail;

	if (fx)
	{
		if (flags & FX_RELATIVE && ghoul2 != nullptr)
		{
#endif
			fx->SetOrigin1(nullptr);
			fx->SetOrgOffset(org);
#ifdef SP_GAME
			fx->SetClient(client_id, model_num, bolt_num);
		}
		else
		{
			fx->SetOrigin1(org);
		}
#else
			fx->SetBoltinfo(ghoul2, entNum, model_num, bolt_num);
		}
		else
		{
			fx->SetOrigin1(org);
		}
		fx->SetMatImpactFX(mat_impact_fx);
		fx->SetMatImpactParm(fx_parm);
#endif
		fx->SetVel(vel);
		fx->SetAccel(accel);
		// RGB----------------
		fx->SetRGBStart(s_rgb);
		fx->SetRGBEnd(e_rgb);

		if ((flags & FX_RGB_PARM_MASK) == FX_RGB_WAVE)
		{
			fx->SetRGBParm(rgb_parm * PI * 0.001f);
		}
		else if (flags & FX_RGB_PARM_MASK)
		{
			// rgbParm should be a value from 0-100..
			fx->SetRGBParm(rgb_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		// Alpha----------------
		fx->SetAlphaStart(alpha1);
		fx->SetAlphaEnd(alpha2);

		if ((flags & FX_ALPHA_PARM_MASK) == FX_ALPHA_WAVE)
		{
#ifdef SP_GAME
			fx->SetAlphaParm(alpha_parm * PI * 0.001f);
		}
		else if (flags & FX_ALPHA_PARM_MASK)
		{
			fx->SetAlphaParm(alpha_parm * 0.01f * kill_time + theFxHelper.mTime);
#else
			fx->SetAlphaParm(alphaParm * PI * 0.001f);
		}
		else if (flags & FX_ALPHA_PARM_MASK)
		{
			fx->SetAlphaParm(alphaParm * 0.01f * kill_time + theFxHelper.mTime);
#endif
		}

		// Size----------------
		fx->SetSizeStart(size1);
		fx->SetSizeEnd(size2);

		if ((flags & FX_SIZE_PARM_MASK) == FX_SIZE_WAVE)
		{
			fx->SetSizeParm(size_parm * PI * 0.001f);
		}
		else if (flags & FX_SIZE_PARM_MASK)
		{
			fx->SetSizeParm(size_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		// Length----------------
		fx->SetLengthStart(length1);
		fx->SetLengthEnd(length2);

		if ((flags & FX_LENGTH_PARM_MASK) == FX_LENGTH_WAVE)
		{
			fx->SetLengthParm(length_parm * PI * 0.001f);
		}
		else if (flags & FX_LENGTH_PARM_MASK)
		{
			fx->SetLengthParm(length_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		fx->SetFlags(flags);
		fx->SetShader(shader);
		fx->SetElasticity(elasticity);
		fx->SetMin(min);
		fx->SetMax(max);
		fx->SetSTScale(1.0f, 1.0f);
		fx->SetDeathFxID(death_id);
		fx->SetImpactFxID(impact_id);

		CEffect* base_fx = fx;
		FX_AddPrimitive(&base_fx, kill_time);
		if (base_fx == nullptr)
		{
			fx = nullptr;
		}
		// in the editor, fx may now be NULL
	}

	return fx;
}

//-------------------------
//  FX_AddCylinder
//-------------------------
#ifdef SP_GAME
CCylinder* FX_AddCylinder(const int client_id, vec3_t start, vec3_t normal,
	const float size1_s, const float size1_e, const float size_parm,
	const float size2_s, const float size2_e, const float size2_parm,
	const float length1, const float length2, const float length_parm,
	const float alpha1, const float alpha2, const float alpha_parm,
	vec3_t rgb1, vec3_t rgb2, const float rgb_parm,
	const int kill_time, const qhandle_t shader, const int flags, const int model_num,
	const int bolt_num)
{
#else
CCylinder* FX_AddCylinder(vec3_t start, vec3_t normal,
	const float size1_s, const float size1_e, const float size_parm,
	const float size2_s, const float size2_e, const float size2_parm,
	const float length1, const float length2, const float length_parm,
	const float alpha1, const float alpha2, const float alpha_parm,
	vec3_t rgb1, vec3_t rgb2, const float rgb_parm,
	const int kill_time, const qhandle_t shader, const int flags,
	const EMatImpactEffect mat_impact_fx /*MATIMPACTFX_NONE*/, const int fx_parm /*-1*/,
	CGhoul2Info_v* client_id/*0*/, const int entNum/*-1*/, const int model_num/*-1*/,
	const int bolt_num/*-1*/,
	const qboolean trace_end)
{
#endif
	if (theFxHelper.mFrameTime < 1)
	{
		// disallow adding new effects when the system is paused
		return nullptr;
	}

#ifdef SP_GAME
	auto* fx = new CCylinder;

	if (fx)
	{
		if (flags & FX_RELATIVE && client_id >= 0)
		{
#else
	auto fx = new CCylinder;

	if (fx)
	{
		if (flags & FX_RELATIVE && client_id != nullptr)
		{
#endif
			fx->SetOrigin1(nullptr);
			fx->SetOrgOffset(start); //offset
#ifdef SP_GAME
			//NOTE: relative version doesn't ever use normal!
			//fx->SetNormal( normal );
			fx->SetClient(client_id, model_num, bolt_num);
		}
		else
		{
			fx->SetOrigin1(start);
			fx->SetNormal(normal);
		}
#else
			fx->SetBoltinfo(client_id, entNum, model_num, bolt_num);
		}
		else
		{
			fx->SetOrigin1(start);
		}
		fx->SetTraceEnd(trace_end);

		fx->SetMatImpactFX(mat_impact_fx);
		fx->SetMatImpactParm(fx_parm);
		fx->SetOrigin1(start);
		fx->SetNormal(normal);
#endif

		// RGB----------------
		fx->SetRGBStart(rgb1);
		fx->SetRGBEnd(rgb2);

		if ((flags & FX_RGB_PARM_MASK) == FX_RGB_WAVE)
		{
			fx->SetRGBParm(rgb_parm * PI * 0.001f);
		}
		else if (flags & FX_RGB_PARM_MASK)
		{
			// rgbParm should be a value from 0-100..
			fx->SetRGBParm(rgb_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		// Size1----------------
		fx->SetSizeStart(size1_s);
		fx->SetSizeEnd(size1_e);

		if ((flags & FX_SIZE_PARM_MASK) == FX_SIZE_WAVE)
		{
			fx->SetSizeParm(size_parm * PI * 0.001f);
		}
		else if (flags & FX_SIZE_PARM_MASK)
		{
			fx->SetSizeParm(size_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		// Size2----------------
		fx->SetSize2Start(size2_s);
		fx->SetSize2End(size2_e);

		if ((flags & FX_SIZE2_PARM_MASK) == FX_SIZE2_WAVE)
		{
			fx->SetSize2Parm(size2_parm * PI * 0.001f);
		}
		else if (flags & FX_SIZE2_PARM_MASK)
		{
			fx->SetSize2Parm(size2_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		// Length1---------------
		fx->SetLengthStart(length1);
		fx->SetLengthEnd(length2);

		if ((flags & FX_LENGTH_PARM_MASK) == FX_LENGTH_WAVE)
		{
			fx->SetLengthParm(length_parm * PI * 0.001f);
		}
		else if (flags & FX_LENGTH_PARM_MASK)
		{
			fx->SetLengthParm(length_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		// Alpha----------------
		fx->SetAlphaStart(alpha1);
		fx->SetAlphaEnd(alpha2);

		if ((flags & FX_ALPHA_PARM_MASK) == FX_ALPHA_WAVE)
		{
			fx->SetAlphaParm(alpha_parm * PI * 0.001f);
		}
		else if (flags & FX_ALPHA_PARM_MASK)
		{
			fx->SetAlphaParm(alpha_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		fx->SetShader(shader);
		fx->SetFlags(flags);

		CEffect* base_fx = fx;
		FX_AddPrimitive(&base_fx, kill_time);
		if (base_fx == nullptr)
		{
			fx = nullptr;
		}
	}

	return fx;
}

//-------------------------
//  FX_AddEmitter
//-------------------------
#ifdef SP_GAME
CEmitter* FX_AddEmitter(vec3_t org, vec3_t vel, vec3_t accel,
	const float size1, const float size2, const float size_parm,
	const float alpha1, const float alpha2, const float alpha_parm,
	vec3_t rgb1, vec3_t rgb2, const float rgb_parm,
	vec3_t angs, vec3_t delta_angs,
	vec3_t min, vec3_t max, const float elasticity,
	const int death_id, const int impact_id, const int emitter_id,
	const float density, const float variance,
	const int kill_time, const qhandle_t model, const int flags)
{
#else
CEmitter* FX_AddEmitter(vec3_t org, vec3_t vel, vec3_t accel,
	const float size1, const float size2, const float size_parm,
	const float alpha1, const float alpha2, const float alpha_parm,
	vec3_t rgb1, vec3_t rgb2, const float rgb_parm,
	vec3_t angs, vec3_t delta_angs,
	vec3_t min, vec3_t max, const float elasticity,
	const int death_id, const int impact_id, const int emitter_id,
	const float density, const float variance,
	const int kill_time, const qhandle_t model, const int flags = 0,
	const EMatImpactEffect mat_impact_fx, const int fx_parm,
	const CGhoul2Info_v* ghoul2)
{
#endif
	if (theFxHelper.mFrameTime < 1)
	{
		// disallow adding effects when the system is paused
		return nullptr;
	}

	auto fx = new CEmitter;

	if (fx)
	{
#ifndef SP_GAME
		if (flags & FX_RELATIVE && ghoul2 != nullptr)
		{
			assert(0); //not done
			//			fx->SetBoltinfo( ghoul2, entNum, modelNum, boltNum );
		}
		fx->SetMatImpactFX(mat_impact_fx);
		fx->SetMatImpactParm(fx_parm);
#endif
		fx->SetOrigin1(org);
		fx->SetVel(vel);
		fx->SetAccel(accel);

		// RGB----------------
		fx->SetRGBStart(rgb1);
		fx->SetRGBEnd(rgb2);

		if ((flags & FX_RGB_PARM_MASK) == FX_RGB_WAVE)
		{
			fx->SetRGBParm(rgb_parm * PI * 0.001f);
		}
		else if (flags & FX_RGB_PARM_MASK)
		{
			// rgbParm should be a value from 0-100..
			fx->SetRGBParm(rgb_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		// Size----------------
		fx->SetSizeStart(size1);
		fx->SetSizeEnd(size2);

		if ((flags & FX_SIZE_PARM_MASK) == FX_SIZE_WAVE)
		{
			fx->SetSizeParm(size_parm * PI * 0.001f);
		}
		else if (flags & FX_SIZE_PARM_MASK)
		{
			fx->SetSizeParm(size_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		// Alpha----------------
		fx->SetAlphaStart(alpha1);
		fx->SetAlphaEnd(alpha2);

		if ((flags & FX_ALPHA_PARM_MASK) == FX_ALPHA_WAVE)
		{
			fx->SetAlphaParm(alpha_parm * PI * 0.001f);
		}
		else if (flags & FX_ALPHA_PARM_MASK)
		{
			fx->SetAlphaParm(alpha_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		fx->SetAngles(angs);
		fx->SetAngleDelta(delta_angs);
		fx->SetFlags(flags);
		fx->SetModel(model);
		fx->SetElasticity(elasticity);
		fx->SetMin(min);
		fx->SetMax(max);
		fx->SetDeathFxID(death_id);
		fx->SetImpactFxID(impact_id);
		fx->SetEmitterFxID(emitter_id);
		fx->SetDensity(density);
		fx->SetVariance(variance);
		fx->SetOldTime(theFxHelper.mTime);

		fx->SetLastOrg(org);
		fx->SetLastVel(vel);

		CEffect* base_fx = fx;
		FX_AddPrimitive(&base_fx, kill_time);
		if (base_fx == nullptr)
		{
			fx = nullptr;
		}
		// in the editor, fx may now be NULL
	}

	return fx;
}

//-------------------------
//  FX_AddLight
//-------------------------
#ifdef SP_GAME
CLight* FX_AddLight(vec3_t org, const float size1, const float size2, const float size_parm,
	vec3_t rgb1, vec3_t rgb2, const float rgb_parm,
	const int kill_time, const int flags)
{
#else
CLight* FX_AddLight(vec3_t org, const float size1, const float size2, const float size_parm,
	vec3_t rgb1, vec3_t rgb2, const float rgb_parm,
	const int kill_time, const int flags = 0,
	const EMatImpactEffect mat_impact_fx /*MATIMPACTFX_NONE*/, const int fx_parm /*-1*/,
	CGhoul2Info_v* ghoul2/*0*/, const int entNum/*-1*/, const int model_num/*-1*/,
	const int bolt_num/*-1*/)
{
#endif
	if (theFxHelper.mFrameTime < 1)
	{
		// disallow adding effects when the system is paused
		return nullptr;
	}

#ifdef SP_GAME
	auto* fx = new CLight;

	if (fx)
	{
		fx->SetOrigin1(org);
#else
	auto fx = new CLight;

	if (fx)
	{
		if (flags & FX_RELATIVE && ghoul2 != nullptr)
		{
			fx->SetOrigin1(nullptr);
			fx->SetOrgOffset(org); //offset
			fx->SetBoltinfo(ghoul2, entNum, model_num, bolt_num);
		}
		else
		{
			fx->SetOrigin1(org);
		}
		fx->SetMatImpactFX(mat_impact_fx);
		fx->SetMatImpactParm(fx_parm);
#endif

		// RGB----------------
		fx->SetRGBStart(rgb1);
		fx->SetRGBEnd(rgb2);

		if ((flags & FX_RGB_PARM_MASK) == FX_RGB_WAVE)
		{
			fx->SetRGBParm(rgb_parm * PI * 0.001f);
		}
		else if (flags & FX_RGB_PARM_MASK)
		{
			// rgbParm should be a value from 0-100..
			fx->SetRGBParm(rgb_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		// Size----------------
		fx->SetSizeStart(size1);
		fx->SetSizeEnd(size2);

		if ((flags & FX_SIZE_PARM_MASK) == FX_SIZE_WAVE)
		{
			fx->SetSizeParm(size_parm * PI * 0.001f);
		}
		else if (flags & FX_SIZE_PARM_MASK)
		{
			fx->SetSizeParm(size_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		fx->SetFlags(flags);

		CEffect* base_fx = fx;
		FX_AddPrimitive(&base_fx, kill_time);
		if (base_fx == nullptr)
		{
			fx = nullptr;
		}
		// in the editor, fx may now be NULL
	}

	return fx;
}

//-------------------------
//  FX_AddOrientedParticle
//-------------------------
#ifdef SP_GAME
COrientedParticle* FX_AddOrientedParticle(const int client_id, vec3_t org, vec3_t norm, vec3_t vel, vec3_t accel,
	const float size1, const float size2, const float size_parm,
	const float alpha1, const float alpha2, const float alphaParm,
	vec3_t rgb1, vec3_t rgb2, const float rgb_parm,
	const float rotation, const float rotation_delta,
	vec3_t min, vec3_t max, const float bounce,
	const int death_id, const int impact_id,
	const int kill_time, const qhandle_t shader, const int flags,
	const int model_num, const int bolt_num)
{
#else
COrientedParticle* FX_AddOrientedParticle(vec3_t org, vec3_t norm, vec3_t vel, vec3_t accel,
	const float size1, const float size2, const float size_parm,
	const float alpha1, const float alpha2, const float alpha_parm,
	vec3_t rgb1, vec3_t rgb2, const float rgb_parm,
	const float rotation, const float rotation_delta,
	vec3_t min, vec3_t max, const float bounce,
	const int death_id, const int impact_id,
	const int kill_time, const qhandle_t shader, const int flags = 0,
	const EMatImpactEffect mat_impact_fx /*MATIMPACTFX_NONE*/,
	const int fx_parm /*-1*/,
	CGhoul2Info_v* ghoul2/*0*/, const int entNum/*-1*/, const int model_num/*-1*/,
	const int bolt_num/*-1*/)
{
#endif
	if (theFxHelper.mFrameTime < 1)
	{
		// disallow adding effects when the system is paused
		return nullptr;
	}

#ifdef SP_GAME
	auto* fx = new COrientedParticle;

	if (fx)
	{
		if (flags & FX_RELATIVE && client_id >= 0)
		{
#else
	auto fx = new COrientedParticle;

	if (fx)
	{
		if (flags & FX_RELATIVE && ghoul2 != nullptr)
		{
#endif
			fx->SetOrigin1(nullptr);
			fx->SetOrgOffset(org); //offset
#ifdef SP_GAME
			fx->SetNormalOffset(norm);
			fx->SetClient(client_id, model_num, bolt_num);
		}
		else
		{
			fx->SetOrigin1(org);
			fx->SetNormal(norm);
		}
#else
			fx->SetBoltinfo(ghoul2, entNum, model_num, bolt_num);
		}
		else
		{
			fx->SetOrigin1(org);
		}
		fx->SetMatImpactFX(mat_impact_fx);
		fx->SetMatImpactParm(fx_parm);
		fx->SetOrigin1(org);
		fx->SetNormal(norm);
#endif
		fx->SetVel(vel);
		fx->SetAccel(accel);

		// RGB----------------
		fx->SetRGBStart(rgb1);
		fx->SetRGBEnd(rgb2);

		if ((flags & FX_RGB_PARM_MASK) == FX_RGB_WAVE)
		{
			fx->SetRGBParm(rgb_parm * PI * 0.001f);
		}
		else if (flags & FX_RGB_PARM_MASK)
		{
			// rgbParm should be a value from 0-100..
			fx->SetRGBParm(rgb_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		// Alpha----------------
		fx->SetAlphaStart(alpha1);
		fx->SetAlphaEnd(alpha2);

		if ((flags & FX_ALPHA_PARM_MASK) == FX_ALPHA_WAVE)
		{
#ifdef SP_GAME
			fx->SetAlphaParm(alphaParm * PI * 0.001f);
		}
		else if (flags & FX_ALPHA_PARM_MASK)
		{
			fx->SetAlphaParm(alphaParm * 0.01f * kill_time + theFxHelper.mTime);
#else
			fx->SetAlphaParm(alpha_parm * PI * 0.001f);
		}
		else if (flags & FX_ALPHA_PARM_MASK)
		{
			fx->SetAlphaParm(alpha_parm * 0.01f * kill_time + theFxHelper.mTime);
#endif
		}

		// Size----------------
		fx->SetSizeStart(size1);
		fx->SetSizeEnd(size2);

		if ((flags & FX_SIZE_PARM_MASK) == FX_SIZE_WAVE)
		{
			fx->SetSizeParm(size_parm * PI * 0.001f);
		}
		else if (flags & FX_SIZE_PARM_MASK)
		{
			fx->SetSizeParm(size_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		fx->SetFlags(flags);
		fx->SetShader(shader);
		fx->SetRotation(rotation);
		fx->SetRotationDelta(rotation_delta);
		fx->SetElasticity(bounce);
		fx->SetMin(min);
		fx->SetMax(max);
		fx->SetDeathFxID(death_id);
		fx->SetImpactFxID(impact_id);

		CEffect* base_fx = fx;
		FX_AddPrimitive(&base_fx, kill_time);
		if (base_fx == nullptr)
		{
			fx = nullptr;
		}
		// in the editor, fx may now be NULL
	}

	return fx;
}

//-------------------------
//  FX_AddPoly
//-------------------------
CPoly* FX_AddPoly(const vec3_t* verts, const vec2_t* st, const int numVerts,
	vec3_t vel, vec3_t accel,
	const float alpha1, const float alpha2, const float alpha_parm,
	vec3_t rgb1, vec3_t rgb2, const float rgb_parm,
	vec3_t rotation_delta, const float bounce, const int motion_delay,
	const int kill_time, const qhandle_t shader, const int flags)
{
	if (theFxHelper.mFrameTime < 1 || !verts)
	{
		// disallow adding effects when the system is paused or the user doesn't pass in a vert array
		return nullptr;
	}

#ifdef SP_GAME
	auto* fx = new CPoly;

	if (fx)
	{
		// Do a cheesy copy of the verts and texture coords into our own structure
		for (int i = 0; i < numVerts; i++)
		{
#else
	// a CPoly holds MAX_CPOLY_VERTS points: more were written past its arrays (the saber wall marks sent up to 10)
	const int vert_count = numVerts > MAX_CPOLY_VERTS ? MAX_CPOLY_VERTS : numVerts < 0 ? 0 : numVerts;

	auto fx = new CPoly;

	if (fx)
	{
		// Do a cheesy copy of the verts and texture coords into our own structure
		for (int i = 0; i < vert_count; i++)
		{
#endif
			VectorCopy(verts[i], fx->mOrg[i]);
			VectorCopy2(st[i], fx->mST[i]);
		}

		fx->SetVel(vel);
		fx->SetAccel(accel);

		// RGB----------------
		fx->SetRGBStart(rgb1);
		fx->SetRGBEnd(rgb2);

		if ((flags & FX_RGB_PARM_MASK) == FX_RGB_WAVE)
		{
			fx->SetRGBParm(rgb_parm * PI * 0.001f);
		}
		else if (flags & FX_RGB_PARM_MASK)
		{
			// rgbParm should be a value from 0-100..
			fx->SetRGBParm(rgb_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		// Alpha----------------
		fx->SetAlphaStart(alpha1);
		fx->SetAlphaEnd(alpha2);

		if ((flags & FX_ALPHA_PARM_MASK) == FX_ALPHA_WAVE)
		{
			fx->SetAlphaParm(alpha_parm * PI * 0.001f);
		}
		else if (flags & FX_ALPHA_PARM_MASK)
		{
			fx->SetAlphaParm(alpha_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		fx->SetFlags(flags);
		fx->SetShader(shader);
		fx->SetRot(rotation_delta);
		fx->SetElasticity(bounce);
		fx->SetMotionTimeStamp(motion_delay);
#ifdef SP_GAME
		fx->SetNumVerts(numVerts);
#else
		fx->SetNumVerts(vert_count);
#endif

		// Now that we've set our data up, let's process it into a useful format
		fx->PolyInit();

		CEffect* base_fx = fx;
		FX_AddPrimitive(&base_fx, kill_time);
		if (base_fx == nullptr)
		{
			fx = nullptr;
		}
		// in the editor, fx may now be NULL
	}

	return fx;
}

#ifdef SP_GAME
//-------------------------
//  FX_AddBezier
//-------------------------
CBezier* FX_AddBezier(const vec3_t start, const vec3_t end,
	const vec3_t control1, const vec3_t control1_vel,
	const vec3_t control2, const vec3_t control2_vel,
	const float size1, const float size2, const float size_parm,
	const float alpha1, const float alpha2, const float alpha_parm,
	const vec3_t s_rgb, const vec3_t e_rgb, const float rgb_parm,
	const int kill_time, const qhandle_t shader, const int flags)
{
#else
//-------------------------
//  FX_AddFlash
//-------------------------
CFlash* FX_AddFlash(vec3_t origin,
	const float size1, const float size2, const float size_parm,
	const float alpha1, const float alpha2, const float alpha_parm,
	vec3_t s_rgb, vec3_t e_rgb, const float rgb_parm,
	const int kill_time, const qhandle_t shader, const int flags,
	const EMatImpactEffect mat_impact_fx /*MATIMPACTFX_NONE*/, const int fx_parm /*-1*/)
{
	if (theFxHelper.mFrameTime < 1)
	{
		// disallow adding new effects when the system is paused
		return nullptr;
	}

	if (!shader)
	{
		//yeah..this is bad, I guess, but SP seems to handle it by not drawing the flash, so I will too.
		//assert(shader);
		return nullptr;
	}

	auto fx = new CFlash;

	if (fx)
	{
		fx->SetMatImpactFX(mat_impact_fx);
		fx->SetMatImpactParm(fx_parm);
		fx->SetOrigin1(origin);

		// RGB----------------
		fx->SetRGBStart(s_rgb);
		fx->SetRGBEnd(e_rgb);

		if ((flags & FX_RGB_PARM_MASK) == FX_RGB_WAVE)
		{
			fx->SetRGBParm(rgb_parm * PI * 0.001f);
		}
		else if (flags & FX_RGB_PARM_MASK)
		{
			// rgbParm should be a value from 0-100..
			fx->SetRGBParm(rgb_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		// Alpha----------------
		fx->SetAlphaStart(alpha1);
		fx->SetAlphaEnd(alpha2);

		if ((flags & FX_ALPHA_PARM_MASK) == FX_ALPHA_WAVE)
		{
			fx->SetAlphaParm(alpha_parm * PI * 0.001f);
		}
		else if (flags & FX_ALPHA_PARM_MASK)
		{
			fx->SetAlphaParm(alpha_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		// Size----------------
		fx->SetSizeStart(size1);
		fx->SetSizeEnd(size2);

		if ((flags & FX_SIZE_PARM_MASK) == FX_SIZE_WAVE)
		{
			fx->SetSizeParm(size_parm * PI * 0.001f);
		}
		else if (flags & FX_SIZE_PARM_MASK)
		{
			fx->SetSizeParm(size_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		fx->SetShader(shader);
		fx->SetFlags(flags);

		//		fx->SetSTScale( 1.0f, 1.0f );

		fx->Init();

		CEffect* base_fx = fx;
		FX_AddPrimitive(&base_fx, kill_time);
		if (base_fx == nullptr)
		{
			fx = nullptr;
		}
	}

	return fx;
}

//-------------------------
//  FX_AddBezier
//-------------------------
CBezier* FX_AddBezier(vec3_t start, vec3_t end,
	vec3_t control1, vec3_t control1_vel,
	vec3_t control2, vec3_t control2_vel,
	const float size1, const float size2, const float size_parm,
	const float alpha1, const float alpha2, const float alpha_parm,
	vec3_t s_rgb, vec3_t e_rgb, const float rgb_parm,
	const int kill_time, const qhandle_t shader, const int flags)
{
#endif
	if (theFxHelper.mFrameTime < 1)
	{
		// disallow adding new effects when the system is paused
		return nullptr;
	}

#ifdef SP_GAME
	auto* fx = new CBezier;
#else
	auto fx = new CBezier;
#endif

	if (fx)
	{
		fx->SetOrigin1(start);
		fx->SetOrigin2(end);

		fx->SetControlPoints(control1, control2);
		fx->SetControlVel(control1_vel, control2_vel);

		// RGB----------------
		fx->SetRGBStart(s_rgb);
		fx->SetRGBEnd(e_rgb);

		if ((flags & FX_RGB_PARM_MASK) == FX_RGB_WAVE)
		{
			fx->SetRGBParm(rgb_parm * PI * 0.001f);
		}
		else if (flags & FX_RGB_PARM_MASK)
		{
			// rgbParm should be a value from 0-100..
			fx->SetRGBParm(rgb_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		// Alpha----------------
		fx->SetAlphaStart(alpha1);
		fx->SetAlphaEnd(alpha2);

		if ((flags & FX_ALPHA_PARM_MASK) == FX_ALPHA_WAVE)
		{
			fx->SetAlphaParm(alpha_parm * PI * 0.001f);
		}
		else if (flags & FX_ALPHA_PARM_MASK)
		{
			fx->SetAlphaParm(alpha_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		// Size----------------
		fx->SetSizeStart(size1);
		fx->SetSizeEnd(size2);

		if ((flags & FX_SIZE_PARM_MASK) == FX_SIZE_WAVE)
		{
			fx->SetSizeParm(size_parm * PI * 0.001f);
		}
		else if (flags & FX_SIZE_PARM_MASK)
		{
			fx->SetSizeParm(size_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		fx->SetShader(shader);
		fx->SetFlags(flags);

		fx->SetSTScale(1.0f, 1.0f);

#ifdef SP_GAME
		CEffect* base_fx = fx;
		FX_AddPrimitive(&base_fx, kill_time);
		if (base_fx == nullptr)
		{
			fx = nullptr;
		}
	}

	return fx;
}

//-------------------------
//  FX_AddFlash
//-------------------------
CFlash* FX_AddFlash(vec3_t origin, vec3_t s_rgb, vec3_t e_rgb, const float rgb_parm,
	const int kill_time, const qhandle_t shader, const int flags = 0)
{
	if (theFxHelper.mFrameTime < 1)
	{
		// disallow adding new effects when the system is paused
		return nullptr;
	}

	auto* fx = new CFlash;

	if (fx)
	{
		fx->SetOrigin1(origin);

		// RGB----------------
		fx->SetRGBStart(s_rgb);
		fx->SetRGBEnd(e_rgb);

		if ((flags & FX_RGB_PARM_MASK) == FX_RGB_WAVE)
		{
			fx->SetRGBParm(rgb_parm * PI * 0.001f);
		}
		else if (flags & FX_RGB_PARM_MASK)
		{
			// rgbParm should be a value from 0-100..
			fx->SetRGBParm(rgb_parm * 0.01f * kill_time + theFxHelper.mTime);
		}

		/*		// Alpha----------------
				fx->SetAlphaStart( alpha1 );
				fx->SetAlphaEnd( alpha2 );

				if (( flags & FX_ALPHA_PARM_MASK ) == FX_ALPHA_WAVE )
				{
					fx->SetAlphaParm( alphaParm * PI * 0.001f );
				}
				else if ( flags & FX_ALPHA_PARM_MASK )
				{
					fx->SetAlphaParm( alphaParm * 0.01f * killTime + theFxHelper.mTime );
				}

				// Size----------------
				fx->SetSizeStart( size1 );
				fx->SetSizeEnd( size2 );

				if (( flags & FX_SIZE_PARM_MASK ) == FX_SIZE_WAVE )
				{
					fx->SetSizeParm( sizeParm * PI * 0.001f );
				}
				else if ( flags & FX_SIZE_PARM_MASK )
				{
					fx->SetSizeParm( sizeParm * 0.01f * killTime + theFxHelper.mTime );
				}
		*/
		fx->SetShader(shader);
		fx->SetFlags(flags);

		//		fx->SetSTScale( 1.0f, 1.0f );

		fx->Init();

		CEffect* base_fx = fx;
		FX_AddPrimitive(&base_fx, kill_time);
		if (base_fx == nullptr)
		{
			fx = nullptr;
		}
	}

	return fx;
}

//-------------------------------------------------------
// Functions for limited backward compatibility with EF.
//	These calls can be used for simple programmatic
//	effects, temp effects or debug graphics.
// Note that this is not an all-inclusive list of
//	fx add functions from EF, nor are the calls guaranteed
//	to produce the exact same result.
//-------------------------------------------------------

//---------------------------------------------------
void FX_AddSprite(vec3_t origin, vec3_t vel, vec3_t accel,
	const float scale,
	const float s_alpha, const float e_alpha,
	const float rotation, const float bounce,
	const int life, const qhandle_t shader, const int flags)
{
	FX_AddParticle(-1, origin, vel, accel, 0, scale, scale, 0,
		s_alpha, e_alpha, FX_ALPHA_LINEAR,
		WHITE, WHITE, 0,
		rotation, 0,
		vec3_origin, vec3_origin, bounce,
		0, 0,
		life, shader, flags);
}

//---------------------------------------------------
void FX_AddSprite(vec3_t origin, vec3_t vel, vec3_t accel,
	const float scale,
	const float s_alpha, const float e_alpha,
	vec3_t s_rgb, vec3_t e_rgb,
	const float rotation, const float bounce,
	const int life, const qhandle_t shader, const int flags)
{
	FX_AddParticle(-1, origin, vel, accel, 0, scale, scale, 0,
		s_alpha, e_alpha, FX_ALPHA_LINEAR,
		s_rgb, e_rgb, 0,
		rotation, 0,
		vec3_origin, vec3_origin, bounce,
		0, 0,
		life, shader, flags);
}

//---------------------------------------------------
void FX_AddLine(vec3_t start, vec3_t end,
	const float width,
	const float s_alpha, const float e_alpha,
	const int life, const qhandle_t shader)
{
	FX_AddLine(-1, start, end, width, width, 0,
		s_alpha, e_alpha, FX_ALPHA_LINEAR,
		WHITE, WHITE, 0,
		life, shader, 0, 0);
}

//---------------------------------------------------
void FX_AddLine(vec3_t start, vec3_t end,
	const float width,
	const float s_alpha, const float e_alpha,
	vec3_t s_rgb, vec3_t e_rgb,
	const int life, const qhandle_t shader, const int flags)
{
	FX_AddLine(-1, start, end, width, width, 0,
		s_alpha, e_alpha, FX_ALPHA_LINEAR,
		s_rgb, e_rgb, 0,
		life, shader, 0, flags);
}

//---------------------------------------------------
void FX_AddQuad(vec3_t origin, vec3_t normal,
	vec3_t vel, vec3_t accel,
	const float sradius, const float eradius,
	const float salpha, const float ealpha,
	vec3_t s_rgb, vec3_t e_rgb,
	const float rotation, const int life, const qhandle_t shader)
{
	FX_AddOrientedParticle(-1, origin, normal, vel, accel,
		sradius, eradius, 0.0f,
		salpha, ealpha, 0.0f,
		s_rgb, e_rgb, 0.0f,
		rotation, 0.0f,
		nullptr, nullptr, 0.0f, 0, 0, life,
		shader, 0);
}
#else
		FX_AddPrimitive(reinterpret_cast<CEffect**>(&fx), kill_time);
	}

	return fx;
}
#endif
