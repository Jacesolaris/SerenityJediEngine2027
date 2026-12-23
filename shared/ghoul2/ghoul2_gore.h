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

#pragma once

#ifndef SP_GAME
#include "game/ghoul2_shared.h"
#include "qcommon/q_shared.h"
#endif
#ifdef _G2_GORE

#define MAX_LODS (8)
struct GoreTextureCoordinates
{
	float* tex[MAX_LODS];

#ifdef SP_GAME
	GoreTextureCoordinates()
	{
		int i = 0;
		for (i = 0; i < MAX_LODS; i++)
		{
			tex[i] = 0;
		}
	}
	~GoreTextureCoordinates()
	{
		int i = 0;
		for (i = 0; i < MAX_LODS; i++)
		{
			if (tex[i])
			{
				extern void R_Free(void* pvAddress);
				R_Free(tex[i]);
				tex[i] = 0;
			}
		}
	}
};

int AllocGoreRecord();
GoreTextureCoordinates* FindGoreRecord(int tag);
void DeleteGoreRecord(int tag);
#else
	GoreTextureCoordinates();
	~GoreTextureCoordinates();
};

int AllocGoreRecord();
GoreTextureCoordinates* FindGoreRecord(const int tag);
void DeleteGoreRecord(const int tag);
#endif

struct SGoreSurface
{
	int			shader;
	int			mGoreTag;
	int			mDeleteTime;
	int			mFadeTime;
	bool		mFadeRGB;

	int			mGoreGrowStartTime;
	int			mGoreGrowEndTime;    // set this to -1 to disable growing
	//curscale = (curtime-mGoreGrowStartTime)*mGoreGrowFactor + mGoreGrowOffset;
	float		mGoreGrowFactor;
	float		mGoreGrowOffset;
};

class CGoreSet
{
public:
	int		 mMyGoreSetTag;
	unsigned char mRefCount;
	std::multimap<int, SGoreSurface> mGoreRecords; // a map from surface index
#ifdef SP_GAME
	CGoreSet(int tag) : mMyGoreSetTag(tag), mRefCount(0) {}
	~CGoreSet();
};

CGoreSet* FindGoreSet(int goreSetTag);
CGoreSet* NewGoreSet();
void		DeleteGoreSet(int goreSetTag);
#else
	CGoreSet(const int tag) : mMyGoreSetTag(tag), mRefCount(0)
	{}

	~CGoreSet();
};

CGoreSet* FindGoreSet(const int goreSetTag);
CGoreSet* NewGoreSet();
void DeleteGoreSet(const int goreSetTag);
#endif

#endif // _G2_GORE

//rww - RAGDOLL_BEGIN

/// ragdoll stuff
struct SRagDollEffectorCollision
{
	vec3_t			effectorPosition;
	const trace_t& tr;
	bool			useTracePlane;
	SRagDollEffectorCollision(const vec3_t effectorPos, const trace_t& t) :
		tr(t),
		useTracePlane(false)
	{
		VectorCopy(effectorPos, effectorPosition);
	}
};

class CRagDollUpdateParams
{
public:
#ifndef SP_GAME
	virtual ~CRagDollUpdateParams() = default;
#endif
	vec3_t angles = { 0.0f, 0.0f, 0.0f };
	vec3_t position = { 0.0f, 0.0f, 0.0f };
	vec3_t scale = { 0.0f, 0.0f, 0.0f };
	vec3_t velocity = { 0.0f, 0.0f, 0.0f };
	//CServerEntity *me;
	int me = 0; //index!
	int settleFrame = 0;

#ifdef SP_GAME
	int groundEnt = 0;
#endif

	//at some point I'll want to make VM callbacks in here. For now I am just doing nothing.
	virtual void EffectorCollision(const SRagDollEffectorCollision& data)
	{
		//assert(0); // you probably meant to override this
	}
	virtual void RagDollBegin()
	{
		//assert(0); // you probably meant to override this
	}
	virtual void RagDollSettled()
	{
		//assert(0); // you probably meant to override this
	}

	virtual void Collision()
	{
		//assert(0); // you probably meant to override this
		// we had a collision, uhh I guess call SetRagDoll RP_DEATH_COLLISION
	}

#ifdef _DEBUG
#ifdef SP_GAME
	virtual void DebugLine(vec3_t p1, vec3_t p2, int color, bool bbox) { assert(0); }
#else
	virtual void DebugLine(const vec3_t p1, const vec3_t p2, bool bbox) { assert(0); }
#endif
#endif
};

class CRagDollParams
{
public:

	enum ERagPhase
	{
		RP_START_DEATH_ANIM,
		RP_END_DEATH_ANIM,
		RP_DEATH_COLLISION,
		RP_CORPSE_SHOT,
		RP_GET_PELVIS_OFFSET,  // this actually does nothing but set the pelvisAnglesOffset, and pelvisPositionOffset
		// this actually does nothing but set the pelvisAnglesOffset, and pelvisPositionOffset
		RP_SET_PELVIS_OFFSET,  // this actually does nothing but set the pelvisAnglesOffset, and pelvisPositionOffset
#ifdef SP_GAME
		RP_DISABLE_EFFECTORS, // this removes effectors given by the effectorsToTurnOff member
		RP_END_RAGDOLL
	};
#else
		// this actually does nothing but set the pelvisAnglesOffset, and pelvisPositionOffset
		RP_DISABLE_EFFECTORS // this removes effectors given by the effectorsToTurnOff member
	};
#endif
	vec3_t angles;
	vec3_t position;
	vec3_t scale;
	vec3_t pelvisAnglesOffset;    // always set on return, an argument for RP_SET_PELVIS_OFFSET
	vec3_t pelvisPositionOffset; // always set on return, an argument for RP_SET_PELVIS_OFFSET

	float fImpactStrength; //should be applicable when RagPhase is RP_DEATH_COLLISION
	float fShotStrength; //should be applicable for setting velocity of corpse on shot (probably only on RP_CORPSE_SHOT)
	//CServerEntity *me;
	int me;

#ifdef SP_GAME
	int groundEnt;
#endif

	//rww - we have convenient animation/frame access in the game, so just send this info over from there.
	int startFrame;
	int endFrame;

	int collisionType; // 1 = from a fall, 0 from effectors, this will be going away soon, hence no enum

#ifdef SP_GAME
	bool CallRagDollBegin; // a return value, means that we are now begininng ragdoll and the NPC stuff needs to happen
#else
	qboolean CallRagDollBegin;
#endif
	// a return value, means that we are now begininng ragdoll and the NPC stuff needs to happen

	ERagPhase RagPhase;

	// effector control, used for RP_DISABLE_EFFECTORS call

	enum ERagEffector
	{
		RE_MODEL_ROOT = 0x00000001, //"model_root"
		//"model_root"
		RE_PELVIS = 0x00000002, //"pelvis"
		//"pelvis"
		RE_LOWER_LUMBAR = 0x00000004, //"lower_lumbar"
		//"lower_lumbar"
		RE_UPPER_LUMBAR = 0x00000008, //"upper_lumbar"
		//"upper_lumbar"
		RE_THORACIC = 0x00000010, //"thoracic"
		//"thoracic"
		RE_CRANIUM = 0x00000020, //"cranium"
		//"cranium"
		RE_RHUMEROUS = 0x00000040, //"rhumerus"
		//"rhumerus"
		RE_LHUMEROUS = 0x00000080, //"lhumerus"
		//"lhumerus"
		RE_RRADIUS = 0x00000100, //"rradius"
		//"rradius"
		RE_LRADIUS = 0x00000200, //"lradius"
		//"lradius"
		RE_RFEMURYZ = 0x00000400, //"rfemurYZ"
		//"rfemurYZ"
		RE_LFEMURYZ = 0x00000800, //"lfemurYZ"
		//"lfemurYZ"
		RE_RTIBIA = 0x00001000, //"rtibia"
		//"rtibia"
		RE_LTIBIA = 0x00002000, //"ltibia"
		//"ltibia"
		RE_RHAND = 0x00004000, //"rhand"
		//"rhand"
		RE_LHAND = 0x00008000, //"lhand"
		//"lhand"
		RE_RTARSAL = 0x00010000, //"rtarsal"
		//"rtarsal"
		RE_LTARSAL = 0x00020000, //"ltarsal"
		//"ltarsal"
		RE_RTALUS = 0x00040000, //"rtalus"
		//"rtalus"
		RE_LTALUS = 0x00080000, //"ltalus"
		//"ltalus"
		RE_RRADIUSX = 0x00100000, //"rradiusX"
		//"rradiusX"
		RE_LRADIUSX = 0x00200000, //"lradiusX"
		//"lradiusX"
		RE_RFEMURX = 0x00400000, //"rfemurX"
		//"rfemurX"
		RE_LFEMURX = 0x00800000, //"lfemurX"
		//"lfemurX"
		RE_CEYEBROW = 0x01000000 //"ceyebrow"
	};

	ERagEffector effectorsToTurnOff;  // set this to an | of the above flags for a RP_DISABLE_EFFECTORS
};
//rww - RAGDOLL_END
