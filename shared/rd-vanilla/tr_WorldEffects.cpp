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
////////////////////////////////////////////////////////////////////////////////////////
// RAVEN SOFTWARE - STAR WARS: JK II
//  (c) 2002 Activision
//
// World Effects
//
//
////////////////////////////////////////////////////////////////////////////////////////
#include "server/exe_headers.h"

////////////////////////////////////////////////////////////////////////////////////////
// Externs & Fwd Decl.
////////////////////////////////////////////////////////////////////////////////////////
extern void			SetViewportAndScissor();

extern	cvar_t* g_Weather;
#endif

////////////////////////////////////////////////////////////////////////////////////////
// Includes
////////////////////////////////////////////////////////////////////////////////////////
#include "rd-vanilla/tr_local.h"
#include "rd-vanilla/tr_WorldEffects.h"
#include "Ravl/CVec.h"
#include "Ratl/vector_vs.h"
#include "Ratl/bits_vs.h"
#ifndef SP_GAME
#include "qcommon/q_windgust.h"
#endif
#include <mutex>

// r_smp: the render thread simulates and draws the weather (RB_RenderWorldEffects) while the game
// and cgame ask about it (wind, outside) and change it. With r_smp on, every use takes this lock.
// Changes that load images (RE_WorldEffectCommand) wait for the render thread instead.
static std::recursive_mutex s_weMutex;
#define WE_LOCK() std::unique_lock<std::recursive_mutex> weLock(s_weMutex, std::defer_lock); if (R_SmpActive()) weLock.lock()

#ifndef SP_GAME
#include "rd-vanilla/glext.h"
#endif

////////////////////////////////////////////////////////////////////////////////////////
// Defines
////////////////////////////////////////////////////////////////////////////////////////
#define GLS_ALPHA				(GLS_SRCBLEND_SRC_ALPHA | GLS_DSTBLEND_ONE_MINUS_SRC_ALPHA)
#ifdef SP_GAME
constexpr auto MAX_WIND_ZONES = 12;
constexpr auto MAX_WEATHER_ZONES = 50;	// so we can more zones that are smaller;
constexpr auto MAX_PUFF_SYSTEMS = 2;
constexpr auto MAX_PARTICLE_CLOUDS = 5;
constexpr auto POINTCACHE_CELL_SIZE = 32.0f;
#else
#define	MAX_WIND_ZONES			10
// (2026-12-20, vjun1 in a mission: the rain fell indoors too) SP's numbers (code/rd-vanilla): 50 zones of
// 32-unit cells. MP kept 10 of 96: vjun1 has 45 misc_weather_zone volumes, the 35 past the tenth were dropped, and a
// point in no zone counts as outside - its acid rain fell in every hall of the west half.
#define MAX_WEATHER_ZONES		50
#define	MAX_PUFF_SYSTEMS		2
#define	MAX_PARTICLE_CLOUDS		5

#define POINTCACHE_CELL_SIZE	32.0f
#endif

////////////////////////////////////////////////////////////////////////////////////////
// Globals
////////////////////////////////////////////////////////////////////////////////////////
float		mMillisecondsElapsed = 0;
float		mSecondsElapsed = 0;
bool		mFrozen = false;

CVec3		mGlobalWindVelocity;
CVec3		mGlobalWindDirection;
float		mGlobalWindSpeed;
int			mParticlesRendered;

#ifdef SP_GAME
////////////////////////////////////////////////////////////////////////////////////////
// Handy Functions
////////////////////////////////////////////////////////////////////////////////////////
inline static void	VectorMA(vec3_t vecAdd, const float scale, const vec3_t vecScale)
{
	vecAdd[0] += scale * vecScale[0];
	vecAdd[1] += scale * vecScale[1];
	vecAdd[2] += scale * vecScale[2];
}
#else
////////////////////////////////////////////////////////////////////////////////////////
// Handy Functions
////////////////////////////////////////////////////////////////////////////////////////
// Returns a float min <= x < max (exclusive; will get max - 0.00001; but never max)
inline float WE_flrand(const float min, const float max)
{
	return rand() * (max - min) / RAND_MAX + min;
}

////////////////////////////////////////////////////////////////////////////////////////
// Externs & Fwd Decl.
////////////////////////////////////////////////////////////////////////////////////////
extern void SetViewportAndScissor();
#endif

inline static void VectorFloor(vec3_t in)
{
	in[0] = floorf(in[0]);
	in[1] = floorf(in[1]);
	in[2] = floorf(in[2]);
}

inline static void VectorCeil(vec3_t in)
{
	in[0] = ceilf(in[0]);
	in[1] = ceilf(in[1]);
	in[2] = ceilf(in[2]);
}

inline static float	FloatRand()
{
	return static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
}

#ifdef SP_GAME
inline static float	fast_flrand(const float min, const float max)
{
	//return min + (max - min) * flrand;
	return Q_flrand(min, max); //fixme?
}

inline	static void	SnapFloatToGrid(float& f, const int grid_size)
{
#else
inline static void SnapFloatToGrid(float& f, const int GridSize)
{
#endif
	f = static_cast<int>(f);

	const bool	f_neg = f < 0;
	if (f_neg)
	{
		f *= -1;		// Temporarly make it positive
	}

#ifdef SP_GAME
	int		offset = static_cast<int>(f) % grid_size;
	const int		offset_abs = abs(offset);
	if (offset_abs > grid_size / 2)
	{
		offset = (grid_size - offset_abs) * -1;
#else
	int offset = static_cast<int>(f) % GridSize;
	const int offset_abs = abs(offset);
	if (offset_abs > GridSize / 2)
	{
		offset = (GridSize - offset_abs) * -1;
#endif
	}

	f -= offset;

	if (f_neg)
	{
		f *= -1;		// Put It Back To Negative
	}

	f = static_cast<int>(f);

#ifdef SP_GAME
	assert(static_cast<int>(f) % static_cast<int>(grid_size) == 0);
}

inline	static void	SnapVectorToGrid(CVec3& vec, const int grid_size)
{
	SnapFloatToGrid(vec[0], grid_size);
	SnapFloatToGrid(vec[1], grid_size);
	SnapFloatToGrid(vec[2], grid_size);
}
#else
	assert(static_cast<int>(f) % GridSize == 0);
}

inline static void SnapVectorToGrid(CVec3& vec, const int GridSize)
{
	SnapFloatToGrid(vec[0], GridSize);
	SnapFloatToGrid(vec[1], GridSize);
	SnapFloatToGrid(vec[2], GridSize);
}
#endif

////////////////////////////////////////////////////////////////////////////////////////
// Range Structures
////////////////////////////////////////////////////////////////////////////////////////
struct	SVecRange
{
	CVec3	mMins;
	CVec3	mMaxs;

	void	Clear()
	{
		mMins.Clear();
		mMaxs.Clear();
	}

	void Pick(CVec3& V)
	{
#ifdef SP_GAME
		V[0] = Q_flrand(mMins[0], mMaxs[0]);
		V[1] = Q_flrand(mMins[1], mMaxs[1]);
		V[2] = Q_flrand(mMins[2], mMaxs[2]);
	}

	void Wrap(CVec3& V)
	{
		if (V[0] <= mMins[0])
		{
			if (mMins[0] - V[0] > 500)
			{
				Pick(V);
				return;
			}
			V[0] = mMaxs[0] - 10.0f;
		}
		if (V[0] >= mMaxs[0])
		{
			if (V[0] - mMaxs[0] > 500)
			{
				Pick(V);
				return;
			}
			V[0] = mMins[0] + 10.0f;
		}

		if (V[1] <= mMins[1])
		{
			if (mMins[1] - V[1] > 500)
			{
				Pick(V);
				return;
			}
			V[1] = mMaxs[1] - 10.0f;
		}
		if (V[1] >= mMaxs[1])
		{
			if (V[1] - mMaxs[1] > 500)
			{
				Pick(V);
				return;
			}
			V[1] = mMins[1] + 10.0f;
		}

		if (V[2] <= mMins[2])
		{
			if (mMins[2] - V[2] > 500)
			{
				Pick(V);
				return;
			}
			V[2] = mMaxs[2] - 10.0f;
		}
		if (V[2] >= mMaxs[2])
		{
			if (V[2] - mMaxs[2] > 500)
			{
				Pick(V);
				return;
			}
			V[2] = mMins[2] + 10.0f;
#else
		V[0] = WE_flrand(mMins[0], mMaxs[0]);
		V[1] = WE_flrand(mMins[1], mMaxs[1]);
		V[2] = WE_flrand(mMins[2], mMaxs[2]);
	}

	void Wrap(CVec3& V)
	{
		if (V[0] < mMins[0])
		{
			const float d = mMins[0] - V[0];
			V[0] = mMaxs[0] - fmod(d, mMaxs[0] - mMins[0]);
		}
		if (V[0] > mMaxs[0])
		{
			const float d = V[0] - mMaxs[0];
			V[0] = mMins[0] + fmod(d, mMaxs[0] - mMins[0]);
		}

		if (V[1] < mMins[1])
		{
			const float d = mMins[1] - V[1];
			V[1] = mMaxs[1] - fmod(d, mMaxs[1] - mMins[1]);
		}
		if (V[1] > mMaxs[1])
		{
			const float d = V[1] - mMaxs[1];
			V[1] = mMins[1] + fmod(d, mMaxs[1] - mMins[1]);
		}

		if (V[2] < mMins[2])
		{
			const float d = mMins[2] - V[2];
			V[2] = mMaxs[2] - fmod(d, mMaxs[2] - mMins[2]);
		}
		if (V[2] > mMaxs[2])
		{
			const float d = V[2] - mMaxs[2];
			V[2] = mMins[2] + fmod(d, mMaxs[2] - mMins[2]);
#endif
		}
	}

	bool In(const CVec3& V) const
	{
		return V > mMins && V < mMaxs;
	}
};

struct	SFloatRange
{
	float	mMin;
	float	mMax;

	void	Clear()
	{
		mMin = 0;
		mMin = 0;
	}

	void Pick(float& V) const
	{
#ifdef SP_GAME
		V = Q_flrand(mMin, mMax);
#else
		V = WE_flrand(mMin, mMax);
#endif
	}

	bool In(const float& V) const
	{
		return V > mMin && V < mMax;
	}
};

struct	SIntRange
{
	int	mMin;
	int	mMax;

	void	Clear()
	{
		mMin = 0;
		mMin = 0;
	}

	void Pick(int& V) const
	{
		V = Q_irand(mMin, mMax);
	}

	bool In(const int& V) const
	{
		return V > mMin && V < mMax;
	}
};

////////////////////////////////////////////////////////////////////////////////////////
// The Particle Class
////////////////////////////////////////////////////////////////////////////////////////
#ifdef SP_GAME
class	WFXParticle
{
#else
class CWeatherParticle
{
#endif
public:
	enum
	{
		FLAG_RENDER = 0,

		FLAG_FADEIN,
		FLAG_FADEOUT,
		FLAG_RESPAWN,

		FLAG_MAX
	};
	using TFlags = ratl::bits_vs<FLAG_MAX>;

	float	mAlpha = 1.0f;
	TFlags	mFlags;
#ifdef SP_GAME
	CVec3	mPosition{ 0.0f, 0.0f, 0.0f };
	CVec3	mVelocity{ 0.0f, 0.0f, 0.0f };
#else
	CVec3 mPosition = { 0, 0, 0 };
	CVec3 mVelocity = { 0, 0, 0 };
#endif
	float	mMass = 1.0f;			// A higher number will more greatly resist force and result in greater gravity
};

////////////////////////////////////////////////////////////////////////////////////////
// The Wind
////////////////////////////////////////////////////////////////////////////////////////
class	CWindZone
{
public:
	bool		mGlobal = false;
#ifdef SP_GAME
	SVecRange	mRBounds;
	SVecRange	mRVelocity;
#else
	SVecRange mRBounds = {};
	SVecRange mRVelocity = {};
#endif
	SIntRange	mRDuration = {};
	SIntRange	mRDeadTime = {};
	float		mMaxDeltaVelocityPerUpdate = 0.0f;
	float		mChanceOfDeadTime = 0.0f;

#ifdef SP_GAME
	CVec3		mCurrentVelocity;
	CVec3		mTargetVelocity;
#else
	CVec3 mCurrentVelocity = { 0, 0, 0 };
	CVec3 mTargetVelocity = { 0, 0, 0 };
#endif
	int			mTargetVelocityTimeRemaining = 0;

	// SJE r_weatherSwirlingWind: fx_wind's "swirlingwind" - a wind that slowly turns round (and breathes a little):
	// mCurrentVelocity is set from the angle, which turns with the game time (SwirlUpdate), not per update
	bool		mSwirl = false;

#ifdef SP_GAME
	float		mSwirlAngle = 0.0f;	// radians, about up
	int			mSwirlTime = -1;	// game time of the last turn (ms); -1 = not yet

public:
	////////////////////////////////////////////////////////////////////////////////////
	// Initialize - Will setup default values for all data
	////////////////////////////////////////////////////////////////////////////////////
	void		Initialize()
	{
		mSwirl = false;
		mSwirlAngle = 0.0f;
		mSwirlTime = -1;
#else
	// MP: "wind", "gustingwind" and "swirlingwind" are a function of the server time (q_windgust.h), the same on every
	// client and in the game's copy of the weather: R_WorldEffectsWind sets mCurrentVelocity from it once a frame. They
	// were random targets counted in frames (Update) and a swirl from a random angle
	int mGustKind = WINDGUST_NONE;
	unsigned int mGustSeed = 0;

public:
	////////////////////////////////////////////////////////////////////////////////////
	// Initialize - Will setup default values for all data
	////////////////////////////////////////////////////////////////////////////////////
	void Initialize()
	{
		mSwirl = false;
		mGustKind = WINDGUST_NONE;
		mGustSeed = 0;
#endif
		mRBounds.Clear();
		mGlobal = true;

		mRVelocity.mMins = -1500.0f;
		mRVelocity.mMins[2] = -10.0f;
		mRVelocity.mMaxs = 1500.0f;
		mRVelocity.mMaxs[2] = 10.0f;

		mMaxDeltaVelocityPerUpdate = 10.0f;

		mRDuration.mMin = 1000;
		mRDuration.mMax = 2000;

		mChanceOfDeadTime = 0.3f;
		mRDeadTime.mMin = 1000;
		mRDeadTime.mMax = 3000;

		mCurrentVelocity.Clear();
		mTargetVelocity.Clear();
		mTargetVelocityTimeRemaining = 0;
	}

#ifdef SP_GAME
	////////////////////////////////////////////////////////////////////////////////////
	// SwirlUpdate - SJE "swirlingwind": the wind turns round about once in 25 s (faster and slower in turn) at
	// SWIRL_SPEED units/s, give or take a fifth. timeMs: game time; the first call only takes the time.
	////////////////////////////////////////////////////////////////////////////////////
	static constexpr float SWIRL_SPEED = 500.0f;
	void		SwirlUpdate(const int timeMs)
	{
		float dt = mSwirlTime < 0 ? 0.0f : (timeMs - mSwirlTime) * 0.001f;
		if (dt < 0.0f || dt > 0.25f)
		{
			dt = 0.0f;	// a reload, a pause, a jump in time: carry on from where it was
		}
		mSwirlTime = timeMs;
		const float t = timeMs * 0.001f;
		mSwirlAngle += dt * 0.25f * (1.0f + 0.5f * sinf(t * 0.13f));
		if (mSwirlAngle > 6.2831853f)
		{
			mSwirlAngle -= 6.2831853f;
		}
		const float speed = SWIRL_SPEED * (1.0f + 0.2f * sinf(t * 0.21f + 1.0f));
		mCurrentVelocity[0] = cosf(mSwirlAngle) * speed;
		mCurrentVelocity[1] = sinf(mSwirlAngle) * speed;
		mCurrentVelocity[2] = 0.0f;
	}
#endif

	////////////////////////////////////////////////////////////////////////////////////
	// Update - Changes wind when current target velocity expires
	////////////////////////////////////////////////////////////////////////////////////
	void		Update()
	{
		if (mSwirl)
		{
			return;	// turned by SwirlUpdate
		}
		if (mTargetVelocityTimeRemaining == 0)
		{
			if (FloatRand() < mChanceOfDeadTime)
			{
				mRDeadTime.Pick(mTargetVelocityTimeRemaining);
				mTargetVelocity.Clear();
			}
			else
			{
				mRDuration.Pick(mTargetVelocityTimeRemaining);
				mRVelocity.Pick(mTargetVelocity);
			}
		}
		else if (mTargetVelocityTimeRemaining != -1)
		{
			mTargetVelocityTimeRemaining--;

			CVec3	DeltaVelocity(mTargetVelocity - mCurrentVelocity);
			float	DeltaVelocityLen = VectorNormalize(DeltaVelocity.v);
			if (DeltaVelocityLen > mMaxDeltaVelocityPerUpdate)
			{
				DeltaVelocityLen = mMaxDeltaVelocityPerUpdate;
			}
			DeltaVelocity *= DeltaVelocityLen;
			mCurrentVelocity += DeltaVelocity;
		}
	}
};
ratl::vector_vs<CWindZone, MAX_WIND_ZONES>		mWindZones;
#ifdef SP_GAME
ratl::vector_vs<CWindZone*, MAX_WIND_ZONES>		mLocalWindZones;
#else
// the local wind zones ("windzone ( mins ) ( maxs ) ( velocity )", the map's fx_wind_zone): wind in their box only, on top of
// the global wind (as SP; they point into mWindZones, cleared with it)
// (a plain array, not ratl::vector_vs: its pointer version left members uninitialised for the code analysis, C26495)
struct localWindZones_t
{
	CWindZone* zones[MAX_WIND_ZONES] = {};
	int count = 0;
	int size() const { return count; }
	void clear() { count = 0; }
	void push_back(CWindZone* zone) { if (count < MAX_WIND_ZONES) { zones[count++] = zone; } }
	CWindZone* operator[](const int i) const { return zones[i]; }
};
static localWindZones_t mLocalWindZones;

// a new changing wind (q_windgust.h): its kind and its seed - how many winds of its kind came before it since the last
// "clear", as the game's copy of the weather counts them (bg_weather.c)
static void WE_SetGustKind(CWindZone& wind, const int kind)
{
	int before = 0;
	for (int wz = 0; wz < mWindZones.size(); wz++)
	{
		if (&mWindZones[wz] != &wind && mWindZones[wz].mGustKind == kind)
		{
			before++;
		}
	}
	wind.mGustKind = kind;
	wind.mGustSeed = WindGust_Seed(kind, before);
}

// the server time of the last scene with the world (the cgame's view: cg.time), for the changing winds. Menu scenes
// (a model drawn in the UI, RDF_NOWORLDMODEL) have a time of their own
static int mWorldSceneTime = 0;

void R_WorldEffectsSceneTime(const int time)
{
	mWorldSceneTime = time;
}
#endif

// the wind at a point: the global wind and the local zones the point is in (as SP); atpoint nullptr: the global wind
bool R_GetWindVector(vec3_t windVector, vec3_t atpoint)
{
	WE_LOCK();
	VectorCopy(mGlobalWindDirection.v, windVector);
	// Rain or snow without wind is no wind (2026-12-22). The direction is (1, 0, 0) then, or that of the wind there was
	// last: a crate thrown in the snow drifted off to +x, a light one by some 160 units in two seconds.
	// Rain or snow without wind is no wind (2026-12-22, as SP): the direction is (1, 0, 0) then, or that of the wind there
	// was last.
	bool blows = mGlobalWindSpeed > 0.0f;
	if (atpoint && mLocalWindZones.size())
	{
		for (int curLocalWindZone = 0; curLocalWindZone < mLocalWindZones.size(); curLocalWindZone++)
		{
			if (mLocalWindZones[curLocalWindZone]->mRBounds.In(atpoint))
			{
				VectorAdd(windVector, mLocalWindZones[curLocalWindZone]->mCurrentVelocity.v, windVector);
				blows = true;
			}
		}
		VectorNormalize(windVector);
	}
	return blows;
}

bool R_GetWindSpeed(float& windSpeed, vec3_t atpoint)
{
	WE_LOCK();
	windSpeed = mGlobalWindSpeed;
	if (atpoint && mLocalWindZones.size())
	{
		for (int curLocalWindZone = 0; curLocalWindZone < mLocalWindZones.size(); curLocalWindZone++)
		{
			if (mLocalWindZones[curLocalWindZone]->mRBounds.In(atpoint))
			{
				windSpeed += VectorLength(mLocalWindZones[curLocalWindZone]->mCurrentVelocity.v);
			}
		}
	}
	return true;
}

#ifndef SP_GAME
// refexport GetWindVector / GetWindGusting (the MP game and cgame ask through the engine for BOTH_WIND at the figure's
// origin, as SP does)
bool R_GetWindVectorAt(vec3_t windVector, vec3_t atpoint)
{
	return R_GetWindVector(windVector, atpoint);
}
#endif

bool R_GetWindGusting(vec3_t atpoint)
{
	float windSpeed = 0.0f;
	R_GetWindSpeed(windSpeed, atpoint);
	return windSpeed > 1000.0f;
}

////////////////////////////////////////////////////////////////////////////////////////
// Outside Point Cache
////////////////////////////////////////////////////////////////////////////////////////
class COutside
{
#ifdef SP_GAME
#define COUTSIDE_STRUCT_VERSION 1	// you MUST increase this any time you change any binary (fields) inside this class, or cahced files will fuck up
#endif
public:
	////////////////////////////////////////////////////////////////////////////////////
	//Global Public Outside Variables
	////////////////////////////////////////////////////////////////////////////////////

	bool			mOutsideShake;
	float			mOutsidePain;

#ifdef SP_GAME
	CVec3			mFogColor;
	int				mFogColorInt;
	bool			mFogColorTempActive;
#endif

private:
	////////////////////////////////////////////////////////////////////////////////////
	// The Outside Cache
	////////////////////////////////////////////////////////////////////////////////////
	bool			mCacheInit;			// Has It Been Cached?
	bool			mNoMarks = false;	// no inside / outside weather brush in this map: PointOutside looks for open sky instead

	struct SWeatherZone
	{
		static bool	mMarkedOutside;
		uint32_t* mPointCache = nullptr;			// malloc block ptr

#ifdef SP_GAME
		int			miPointCacheByteSize = 0;	// size of block
		SVecRange	mExtents;
		SVecRange	mSize;
		int			mWidth = 0;
		int			mHeight = 0;
		int			mDepth = 0;

		void WriteToDisk(const fileHandle_t f) const
		{
			ri.FS_Write(&mMarkedOutside, sizeof mMarkedOutside, f);
			ri.FS_Write(mPointCache, miPointCacheByteSize, f);
		}

		void ReadFromDisk(const fileHandle_t f) const
		{
			ri.FS_Read(&mMarkedOutside, sizeof mMarkedOutside, f);
			ri.FS_Read(mPointCache, miPointCacheByteSize, f);
		}
#else
		SVecRange mExtents = {};
		SVecRange mSize = {};
		int mWidth = 0;
		int mHeight = 0;
		int mDepth = 0;
#endif

		////////////////////////////////////////////////////////////////////////////////////
		// Convert To Cell
		////////////////////////////////////////////////////////////////////////////////////
		void	ConvertToCell(const CVec3& pos, int& x, int& y, int& z, int& bit)
		{
			x = static_cast<int>(pos[0] / POINTCACHE_CELL_SIZE - mSize.mMins[0]);
			y = static_cast<int>(pos[1] / POINTCACHE_CELL_SIZE - mSize.mMins[1]);
			z = static_cast<int>(pos[2] / POINTCACHE_CELL_SIZE - mSize.mMins[2]);

			bit = z & 31;
			z >>= 5;
		}

		////////////////////////////////////////////////////////////////////////////////////
		// CellOutside - Test to see if a given cell is outside
		////////////////////////////////////////////////////////////////////////////////////
		bool	CellOutside(const int x, const int y, const int z, const int bit) const
		{
			if (x < 0 || x >= mWidth || (y < 0 || y >= mHeight) || (z < 0 || z >= mDepth) || (bit < 0 || bit >= 32))
			{
				return !mMarkedOutside;
			}
			return mMarkedOutside == !!(mPointCache[(z * mWidth * mHeight + y * mWidth + x)] & 1 << bit);
		}
	};
	ratl::vector_vs<SWeatherZone, MAX_WEATHER_ZONES>	mWeatherZones;

private:
	////////////////////////////////////////////////////////////////////////////////////
	// Iteration Variables
	////////////////////////////////////////////////////////////////////////////////////
	int				mWCells;
	int				mHCells;

	int				mXCell;
	int				mYCell;
	int				mZBit;

	int				mXMax;
	int				mYMax;
	int				mZMax;

private:

	////////////////////////////////////////////////////////////////////////////////////
	// Contents Outside
	////////////////////////////////////////////////////////////////////////////////////
	bool	ContentsOutside(const int contents) const
	{
		if (contents & CONTENTS_WATER || contents & CONTENTS_SOLID)
		{
			return false;
		}
		if (mCacheInit)
		{
			if (SWeatherZone::mMarkedOutside)
			{
				return !!(contents & CONTENTS_OUTSIDE);
			}
			return !(contents & CONTENTS_INSIDE);
		}
		return !!(contents & CONTENTS_OUTSIDE);
	}

public:
	////////////////////////////////////////////////////////////////////////////////////
	// Constructor - Will setup default values for all data
	////////////////////////////////////////////////////////////////////////////////////
	void Reset()
	{
		mOutsideShake = false;
		mOutsidePain = 0.0;
		mCacheInit = false;
		mNoMarks = false;
		SWeatherZone::mMarkedOutside = false;

#ifdef SP_GAME
		mFogColor.Clear();
		mFogColorInt = 0;
		mFogColorTempActive = false;
#endif

		for (int wz = 0; wz < mWeatherZones.size(); wz++)
		{
#ifdef SP_GAME
			R_Free(mWeatherZones[wz].mPointCache);
			mWeatherZones[wz].mPointCache = nullptr;
			mWeatherZones[wz].miPointCacheByteSize = 0;	// not really necessary because of .clear() below, but keeps things together in case stuff changes
#else
			Z_Free(mWeatherZones[wz].mPointCache);
			mWeatherZones[wz].mPointCache = nullptr;
#endif
		}
		mWeatherZones.clear();
	}

	COutside()
	{
		Reset();
	}
	~COutside()
	{
		Reset();
	}

	bool			Initialized() const
	{
		return mCacheInit;
	}

	////////////////////////////////////////////////////////////////////////////////////
	// AddWeatherZone - Will add a zone of mins and maxes
	////////////////////////////////////////////////////////////////////////////////////
	void			AddWeatherZone(vec3_t mins, vec3_t maxs)
	{
#ifdef SP_GAME
		if (mCacheInit)
		{
			return;
		}
#endif
		if (!mWeatherZones.full())
		{
			SWeatherZone& Wz = mWeatherZones.push_back();
			Wz.mExtents.mMins = mins;
			Wz.mExtents.mMaxs = maxs;

			SnapVectorToGrid(Wz.mExtents.mMins, POINTCACHE_CELL_SIZE);
			SnapVectorToGrid(Wz.mExtents.mMaxs, POINTCACHE_CELL_SIZE);

			Wz.mSize.mMins = Wz.mExtents.mMins;
			Wz.mSize.mMaxs = Wz.mExtents.mMaxs;

			Wz.mSize.mMins /= POINTCACHE_CELL_SIZE;
			Wz.mSize.mMaxs /= POINTCACHE_CELL_SIZE;
			Wz.mWidth = static_cast<int>(Wz.mSize.mMaxs[0] - Wz.mSize.mMins[0]);
			Wz.mHeight = static_cast<int>(Wz.mSize.mMaxs[1] - Wz.mSize.mMins[1]);
			Wz.mDepth = (static_cast<int>(Wz.mSize.mMaxs[2] - Wz.mSize.mMins[2]) + 31) >> 5;

#ifdef SP_GAME
			Wz.miPointCacheByteSize = (static_cast<unsigned long long>(Wz.mWidth) * Wz.mHeight * Wz.mDepth) * sizeof(uint32_t);
			Wz.mPointCache = static_cast<uint32_t*>(R_Malloc(Wz.miPointCacheByteSize, TAG_POINTCACHE, qtrue));
		}
		else
		{
			assert("MaxWeatherZones Hit!" == nullptr);
		}
	}

	static const char* GenCachedWeatherFilename()
	{
		return va("maps/%s.weather", sv_mapname->string);
	}

	// weather file format...
	//
	struct WeatherFileHeader_t
	{
		int m_iVersion;
		int m_iChecksum;

		WeatherFileHeader_t()
		{
			m_iVersion = COUTSIDE_STRUCT_VERSION;
			m_iChecksum = sv_mapChecksum->integer;
		}
	};

	static fileHandle_t WriteCachedWeatherFile()
	{
		const fileHandle_t f = ri.FS_FOpenFileWrite(GenCachedWeatherFilename(), qtrue);
		if (f)
		{
			const WeatherFileHeader_t WeatherFileHeader;

			ri.FS_Write(&WeatherFileHeader, sizeof WeatherFileHeader, f);
			return f;
		}
		ri.Printf(PRINT_WARNING, "(Unable to open weather file \"%s\" for writing!)\n", GenCachedWeatherFilename());

		return 0;
	}

	// returns 0 for not-found or invalid file, else open handle to continue read from (which you then close yourself)...
	//
	static fileHandle_t ReadCachedWeatherFile()
	{
		fileHandle_t f = 0;
		ri.FS_FOpenFileRead(GenCachedWeatherFilename(), &f, qfalse);
		if (f)
		{
			// ok, it exists, but is it valid for this map?...
			//
			const WeatherFileHeader_t WeatherFileHeaderForCompare;
			WeatherFileHeader_t WeatherFileHeaderFromDisk;

			ri.FS_Read(&WeatherFileHeaderFromDisk, sizeof WeatherFileHeaderFromDisk, f);

			if (memcmp(&WeatherFileHeaderForCompare, &WeatherFileHeaderFromDisk, sizeof WeatherFileHeaderFromDisk) == 0)
			{
				// go for it...
				//
				return f;
			}

			ri.Printf(PRINT_WARNING, "( Cached weather file \"%s\" out of date, regenerating... )\n", GenCachedWeatherFilename());
			ri.FS_FCloseFile(f);
		}
		else
		{
			ri.Printf(PRINT_WARNING, "( No cached weather file found, generating... )\n");
		}

		return 0;
#else
			const int arraySize = (Wz.mWidth * Wz.mHeight * Wz.mDepth);
			Wz.mPointCache = static_cast<uint32_t*>(Z_Malloc(arraySize * sizeof(uint32_t), TAG_POINTCACHE, qtrue));
		}
#endif
	}

	////////////////////////////////////////////////////////////////////////////////////
	// ScanBox - moves a box over some columns of cells straight up or down: how far until it meets an inside / outside
	// brush? False if there is none. start: it began in one, nothing is known about the others then.
	////////////////////////////////////////////////////////////////////////////////////
	static bool ScanBox(const SWeatherZone& wz, const int x, const int y, const int width, const int height, const bool down, bool& start, float& where)
	{
		const float low = wz.mExtents.mMins[2] - 2.0f;
		const float high = wz.mExtents.mMins[2] + wz.mDepth * 32 * POINTCACHE_CELL_SIZE + 2.0f;
		const vec3_t from = { wz.mExtents.mMins[0] + x * POINTCACHE_CELL_SIZE, wz.mExtents.mMins[1] + y * POINTCACHE_CELL_SIZE, down ? high : low };
		const vec3_t to = { from[0], from[1], down ? low : high };
		const vec3_t mins = { -1.0f, -1.0f, -1.0f };
		const vec3_t maxs = { width * POINTCACHE_CELL_SIZE + 1.0f, height * POINTCACHE_CELL_SIZE + 1.0f, 1.0f };
		trace_t trace;

#ifdef SP_GAME
		ri.SV_Trace(&trace, from, mins, maxs, to, ENTITYNUM_NONE, CONTENTS_INSIDE | CONTENTS_OUTSIDE, G2_NOCOLLIDE, 0);
#else
		ri.CM_BoxTrace(&trace, from, to, mins, maxs, 0, CONTENTS_INSIDE | CONTENTS_OUTSIDE, 0);
#endif

		start = trace.startsolid || trace.allsolid;
		where = trace.endpos[2];
		return start || trace.fraction < 1.0f;
	}

	////////////////////////////////////////////////////////////////////////////////////
	// ScanColumns - Marks the cells in these columns that lie in an inside / outside brush
	//
	// 2026-12-23: every cell of the zone was tested, without zones the whole map: 456 million in duel_crait, the game stood
	// still for minutes. Now two box traces tell whether these columns have such a brush at all and between which heights;
	// then each quarter of them is looked at, and only what is left is tested cell by cell. The marks are the same.
	////////////////////////////////////////////////////////////////////////////////////
	void ScanColumns(const SWeatherZone& wz, const int x, const int y, const int width, const int height)
	{
		bool inHigh, inLow;
		float high, low;

		if (width <= 0 || height <= 0 || !ScanBox(wz, x, y, width, height, true, inHigh, high))
		{
			return;
		}
		if (width > 8 || height > 8)
		{
			const int halfWidth = (width + 1) / 2;
			const int halfHeight = (height + 1) / 2;
			ScanColumns(wz, x, y, halfWidth, halfHeight);
			ScanColumns(wz, x + halfWidth, y, width - halfWidth, halfHeight);
			ScanColumns(wz, x, y + halfHeight, halfWidth, height - halfHeight);
			ScanColumns(wz, x + halfWidth, y + halfHeight, width - halfWidth, height - halfHeight);
			return;
		}

		int first = 0;
		int last = wz.mDepth * 32 - 1;
		if (!inHigh)
		{
			last = Q_min(last, static_cast<int>((high - wz.mExtents.mMins[2]) / POINTCACHE_CELL_SIZE) + 1);
		}
		if (ScanBox(wz, x, y, width, height, false, inLow, low) && !inLow)
		{
			first = Q_max(first, static_cast<int>((low - wz.mExtents.mMins[2]) / POINTCACHE_CELL_SIZE) - 1);
		}

		for (int cell = first; cell <= last; cell++)
		{
			const int z = cell >> 5;
			const uint32_t bit = 1u << (cell & 31);

			for (int i = x; i < x + width; i++)
			{
				for (int j = y; j < y + height; j++)
				{
					// Make Sure Point Contents Checks Occur At The CENTER Of The Cell
					//-----------------------------------------------------------------
					const vec3_t pos = {
						wz.mExtents.mMins[0] + i * POINTCACHE_CELL_SIZE + POINTCACHE_CELL_SIZE / 2,
						wz.mExtents.mMins[1] + j * POINTCACHE_CELL_SIZE + POINTCACHE_CELL_SIZE / 2,
						wz.mExtents.mMins[2] + cell * POINTCACHE_CELL_SIZE + POINTCACHE_CELL_SIZE / 2 };

					const uint32_t contents = ri.CM_PointContents(pos, 0);
					if (contents & CONTENTS_INSIDE || contents & CONTENTS_OUTSIDE)
					{
						const bool curPosOutside = (contents & CONTENTS_OUTSIDE) != 0;
						if (!mCacheInit)
						{
							mCacheInit = true;
							SWeatherZone::mMarkedOutside = curPosOutside;
						}
						else if (SWeatherZone::mMarkedOutside != curPosOutside)
						{
							assert(0);
							Com_Error(ERR_DROP,
								"Weather Effect: Both Indoor and Outdoor brushs encountered in map.\n");
						}

						// Mark The Point
						//----------------
						wz.mPointCache[z * wz.mWidth * wz.mHeight + j * wz.mWidth + i] |= bit;
					}
				}
			}
		}
	}

	////////////////////////////////////////////////////////////////////////////////////
	// Cache - Will Scan the World, Creating The Cache
	////////////////////////////////////////////////////////////////////////////////////
	void			Cache()
	{
		if (!tr.world || mCacheInit)
		{
			return;
		}

		// all this piece of code does really is fill in the bool "SWeatherZone::mMarkedOutside", plus the mPointCache[] for each zone,
		//	so we can diskload those. Maybe.
		// No brush in this map has inside/outside contents (no shader of the map carries those flags):
		// the scan below would test every 32-unit cell of the weather zones (with no zones, the whole
		// map: millions of point checks - the game froze for seconds, sound looping, the first time
		// weather was switched on) and mark nothing. Same result, at once.
		{
			bool anyInsideOutside = false;
			for (int i = 0; i < tr.world->numShaders; i++)
			{
				if (tr.world->shaders[i].contentFlags & (CONTENTS_INSIDE | CONTENTS_OUTSIDE))
				{
					anyInsideOutside = true;
					break;
				}
			}
			if (!anyInsideOutside)
			{
				mCacheInit = true;
				mNoMarks = true;
				SWeatherZone::mMarkedOutside = false;		// Assume All Is Outside, Except Solid
				return;
			}
		}

		// Record The Extents Of The World Incase No Other Weather Zones Exist
		//---------------------------------------------------------------------
		if (!mWeatherZones.size())
		{
#ifdef SP_GAME
			if (ri.Cvar_VariableIntegerValue("developer")) // 2026-10-31: developer only
			{
				Com_Printf("WARNING: No Weather Zones Encountered\n");
			}
#else
			ri.Printf(PRINT_DEVELOPER, "WARNING: No Weather Zones Encountered\n"); // 2026-10-31: developer only
#endif
			AddWeatherZone(tr.world->bmodels[0].bounds[0], tr.world->bmodels[0].bounds[1]);
		}

#ifdef SP_GAME
		fileHandle_t f = ReadCachedWeatherFile();
		if (f)
		{
			for (int iZone = 0; iZone < mWeatherZones.size(); iZone++)
			{
				SWeatherZone wz = mWeatherZones[iZone];
				wz.ReadFromDisk(f);
			}

			mCacheInit = true;
		}
		else
		{
			f = WriteCachedWeatherFile();
#endif

			// Iterate Over All Weather Zones
			//--------------------------------
			for (int zone = 0; zone < mWeatherZones.size(); zone++)
			{
				const SWeatherZone	wz = mWeatherZones[zone];

				ScanColumns(wz, 0, 0, wz.mWidth, wz.mHeight);

#ifdef SP_GAME
				if (f)
				{
					mWeatherZones[zone].WriteToDisk(f);
				}
			}
		}

		if (f)
		{
			ri.FS_FCloseFile(f);
			f = 0;	// not really necessary, but wtf.
#endif
		}

		// If no indoor or outdoor brushes were found
		//--------------------------------------------
		if (!mCacheInit)
		{
			mCacheInit = true;
			mNoMarks = true;
			SWeatherZone::mMarkedOutside = false;		// Assume All Is Outside, Except Solid
		}
	}

public:
	////////////////////////////////////////////////////////////////////////////////////
	// PointOutside - Test to see if a given point is outside
	////////////////////////////////////////////////////////////////////////////////////
	// SJE mesh cloth (r_meshClothBreezeInside): inside by the map's own weather volumes - false on a map without them
	// (there PointOutside counts all of the map as inside or as outside, which says nothing about a room)
	bool	InsideMarked(const CVec3& pos)
	{
		return mCacheInit && !mNoMarks && !PointOutside(pos);
	}

	bool	PointOutside(const CVec3& pos)
	{
		if (!mCacheInit)
		{
			return ContentsOutside(ri.CM_PointContents(pos.v, 0));
		}
		// A map without inside / outside weather brushes says nothing about its rooms: all of it counted as outside,
		// and the weather wind blew capes and braced characters in every room. There: open sky straight above the
		// point (as MP's game, bg_weather.c BG_WeatherPointOutside); in a wall or in water never. The particles keep
		// the old rule.
		if (mNoMarks)
		{
			if (ri.CM_PointContents(pos.v, 0) & (CONTENTS_SOLID | CONTENTS_WATER | CONTENTS_SLIME | CONTENTS_LAVA))
			{
				return false;
			}
			return R_WeatherSkyAbove(pos.v);
		}
		for (int zone = 0; zone < mWeatherZones.size(); zone++)
		{
			SWeatherZone	wz = mWeatherZones[zone];
			if (wz.mExtents.In(pos))
			{
				int		bit = 0, x = 0, y = 0, z = 0;
				wz.ConvertToCell(pos, x, y, z, bit);
				return wz.CellOutside(x, y, z, bit);
			}
		}
		return !SWeatherZone::mMarkedOutside;
	}

	////////////////////////////////////////////////////////////////////////////////////
	// PointOutside - Test to see if a given bounded plane is outside
	////////////////////////////////////////////////////////////////////////////////////
	bool	PointOutside(const CVec3& pos, const float width, const float height)
	{
		for (int zone = 0; zone < mWeatherZones.size(); zone++)
		{
			SWeatherZone	wz = mWeatherZones[zone];
			if (wz.mExtents.In(pos))
			{
				int		bit = 0, x = 0, y = 0, z = 0;
				wz.ConvertToCell(pos, x, y, z, bit);
				if (width < POINTCACHE_CELL_SIZE || height < POINTCACHE_CELL_SIZE)
				{
					return wz.CellOutside(x, y, z, bit);
				}

				mWCells = static_cast<int>(width) / POINTCACHE_CELL_SIZE;
				mHCells = static_cast<int>(height) / POINTCACHE_CELL_SIZE;

				mXMax = x + mWCells;
				mYMax = y + mWCells;
				mZMax = bit + mHCells;

				for (mXCell = x - mWCells; mXCell <= mXMax; mXCell++)
				{
					for (mYCell = y - mWCells; mYCell <= mYMax; mYCell++)
					{
						for (mZBit = bit - mHCells; mZBit <= mZMax; mZBit++)
						{
							if (!wz.CellOutside(mXCell, mYCell, z, mZBit))
							{
								return false;
							}
						}
					}
				}
				return true;
			}
		}
		return !SWeatherZone::mMarkedOutside;
	}
};
COutside			mOutside;
bool				COutside::SWeatherZone::mMarkedOutside = false;

#ifdef SP_GAME
void R_AddWeatherZone(vec3_t mins, vec3_t maxs)
{
#else
void RE_AddWeatherZone(vec3_t mins, vec3_t maxs)
{
#endif
	R_SyncRenderThread();	// r_smp: map load
	mOutside.AddWeatherZone(mins, maxs);
}

bool R_IsOutside(vec3_t pos)
{
	WE_LOCK();
	return mOutside.PointOutside(pos);
}

// SJE mesh cloth (r_meshClothBreezeInside): inside a volume the map marks as inside (false on a map without them)
bool R_IsInsideMarked(vec3_t pos)
{
	WE_LOCK();
	return mOutside.InsideMarked(pos);
}

#ifdef SP_GAME
bool R_IsShaking(vec3_t pos)
{
	WE_LOCK();
	return mOutside.mOutsideShake && mOutside.PointOutside(pos);
}
#else
static bool R_IsShaking()
{
	WE_LOCK();
	return mOutside.mOutsideShake && mOutside.PointOutside(backEnd.viewParms.ori.origin);
}
#endif

float R_IsOutsideCausingPain(vec3_t pos)
{
	WE_LOCK();
	return mOutside.mOutsidePain && mOutside.PointOutside(pos);
}

#ifdef SP_GAME
bool R_SetTempGlobalFogColor(vec3_t color)
{
	WE_LOCK();
	if (tr.world && tr.world->globalFog != -1)
	{
		// If Non Zero, Try To Set The Color
		//-----------------------------------
		if (color[0] || color[1] || color[2])
		{
			// Remember The Normal Fog Color
			//-------------------------------
			if (!mOutside.mFogColorTempActive)
			{
				mOutside.mFogColor = tr.world->fogs[tr.world->globalFog].parms.color;
				mOutside.mFogColorInt = tr.world->fogs[tr.world->globalFog].colorInt;
				mOutside.mFogColorTempActive = true;
			}

			// Set The New One
			//-----------------
			tr.world->fogs[tr.world->globalFog].parms.color[0] = color[0];
			tr.world->fogs[tr.world->globalFog].parms.color[1] = color[1];
			tr.world->fogs[tr.world->globalFog].parms.color[2] = color[2];
			tr.world->fogs[tr.world->globalFog].colorInt = ColorBytes4(
				color[0] * tr.identityLight,
				color[1] * tr.identityLight,
				color[2] * tr.identityLight,
				1.0);
		}

		// If Unable TO Parse The Command Color Vector, Restore The Previous Fog Color
		//-----------------------------------------------------------------------------
		else if (mOutside.mFogColorTempActive)
		{
			mOutside.mFogColorTempActive = false;

			tr.world->fogs[tr.world->globalFog].parms.color[0] = mOutside.mFogColor[0];
			tr.world->fogs[tr.world->globalFog].parms.color[1] = mOutside.mFogColor[1];
			tr.world->fogs[tr.world->globalFog].parms.color[2] = mOutside.mFogColor[2];
			tr.world->fogs[tr.world->globalFog].colorInt = mOutside.mFogColorInt;
		}
	}
	return true;
}

////////////////////////////////////////////////////////////////////////////////////////
// Particle Cloud
////////////////////////////////////////////////////////////////////////////////////////
class	CParticleCloud
{
private:
	////////////////////////////////////////////////////////////////////////////////////
	// DYNAMIC MEMORY
	////////////////////////////////////////////////////////////////////////////////////
	image_t* mImage;
	WFXParticle* mParticles;
#else
////////////////////////////////////////////////////////////////////////////////////////
// Particle Cloud
////////////////////////////////////////////////////////////////////////////////////////
class CWeatherParticleCloud
{
private:
	////////////////////////////////////////////////////////////////////////////////////
	// DYNAMIC MEMORY
	////////////////////////////////////////////////////////////////////////////////////
	image_t* mImage;
	CWeatherParticle* mParticles;
#endif

private:
	////////////////////////////////////////////////////////////////////////////////////
	// RUN TIME VARIANTS
	////////////////////////////////////////////////////////////////////////////////////
	float		mSpawnSpeed;
	CVec3		mSpawnPlaneNorm;
	CVec3		mSpawnPlaneRight;
	CVec3		mSpawnPlaneUp;
	SVecRange	mRange;

	CVec3		mCameraPosition;
	CVec3		mCameraForward;
	CVec3		mCameraLeft;
	CVec3		mCameraDown;
	CVec3		mCameraLeftPlusUp;
	CVec3		mCameraLeftMinusUp;

	int			mParticleCountRender;
	int			mGLModeEnum;

	bool		mPopulated;

public:
	////////////////////////////////////////////////////////////////////////////////////
	// CONSTANTS
	////////////////////////////////////////////////////////////////////////////////////
	bool		mOrientWithVelocity;
	float		mSpawnPlaneSize;
	float		mSpawnPlaneDistance;
	SVecRange	mSpawnRange;

	float		mGravity;			// How much gravity affects the velocity of a particle
	CVec4		mColor;				// RGBA color
	int			mVertexCount;		// 3 for triangle, 4 for quad, other numbers not supported

	float		mWidth;
	float		mHeight;

	int			mBlendMode;			// 0 = ALPHA, 1 = SRC->SRC
	int			mFilterMode;		// 0 = LINEAR, 1 = NEAREST

	float		mFade;				// How much to fade in and out 1.0 = instant, 0.01 = very slow

	SFloatRange	mRotation;
	float		mRotationDelta;
	float		mRotationDeltaTarget;
	float		mRotationCurrent;
	SIntRange	mRotationChangeTimer;
	int			mRotationChangeNext;

	SFloatRange	mMass;				// Determines how slowness to accelerate, higher number = slower
	float		mFrictionInverse;	// How much air friction does this particle have 1.0=none, 0.0=nomove

	int			mParticleCount;

	bool		mWaterParticles;

public:
	////////////////////////////////////////////////////////////////////////////////////
	// Initialize - Create Image, Particles, And Setup All Values
	////////////////////////////////////////////////////////////////////////////////////
	void	Initialize(const int count, const char* texturePath, const int VertexCount = 4)
	{
		Reset();
		assert(mParticleCount == 0 && mParticles == nullptr);
		assert(mImage == nullptr);

		// Create The Image
		//------------------
		mImage = R_FindImageFile(texturePath, qfalse, qfalse, qfalse, GL_CLAMP);
		if (!mImage)
		{
#ifdef SP_GAME
			Com_Error(ERR_DROP, "CParticleCloud: Could not texture %s", texturePath);
		}

		GL_Bind(mImage);

		// Create The Particles
		//----------------------
		mParticleCount = count;
		mParticles = new WFXParticle[mParticleCount];
#else
			Com_Error(ERR_DROP, "CWeatherParticleCloud: Could not texture %s", texturePath);
		}

		GL_Bind(mImage);

		// Create The Particles
		//----------------------
		mParticleCount = count;
		mParticles = new CWeatherParticle[mParticleCount];
#endif

		for (int particleNum = 0; particleNum < mParticleCount; particleNum++)
		{
#ifdef SP_GAME
			WFXParticle* part = &mParticles[particleNum];
#else
			CWeatherParticle* part = &mParticles[particleNum];
#endif
			part->mPosition.Clear();
			part->mVelocity.Clear();
			part->mAlpha = 0.0f;
			mMass.Pick(part->mMass);
		}

		mVertexCount = VertexCount;
		mGLModeEnum = mVertexCount == 3 ? GL_TRIANGLES : GL_QUADS;
	}

	////////////////////////////////////////////////////////////////////////////////////
	// Reset - Initializes all data to default values
	////////////////////////////////////////////////////////////////////////////////////
	void		Reset()
	{
		if (mImage)
		{
			// TODO: Free Image?
		}
		mImage = nullptr;
		if (mParticleCount)
		{
			delete[] mParticles;
		}
		mParticleCount = 0;
		mParticles = nullptr;

		mPopulated = false;

		// These Are The Default Startup Values For Constant Data
		//========================================================
		mOrientWithVelocity = false;
		mWaterParticles = false;

		mSpawnPlaneDistance = 500;
		mSpawnPlaneSize = 500;
		mSpawnRange.mMins = -(mSpawnPlaneDistance * 1.25f);
		mSpawnRange.mMaxs = mSpawnPlaneDistance * 1.25f;

		mGravity = 300.0f;	// Units Per Second

		mColor = 1.0f;

		mVertexCount = 4;
		mWidth = 1.0f;
		mHeight = 1.0f;

		mBlendMode = 0;
		mFilterMode = 0;

		mFade = 10.0f;

		mRotation.Clear();
		mRotationDelta = 0.0f;
		mRotationDeltaTarget = 0.0f;
		mRotationCurrent = 0.0f;
		mRotationChangeNext = -1;
		mRotation.mMin = -0.7f;
		mRotation.mMax = 0.7f;
		mRotationChangeTimer.mMin = 500;
		mRotationChangeTimer.mMax = 2000;

		mMass.mMin = 5.0f;
		mMass.mMax = 10.0f;

		mFrictionInverse = 0.7f;		// No Friction?
	}

	////////////////////////////////////////////////////////////////////////////////////
	// Constructor - Will setup default values for all data
	////////////////////////////////////////////////////////////////////////////////////
#ifdef SP_GAME
	CParticleCloud()
	{
#else
	CWeatherParticleCloud()
	{
#endif
		mImage = nullptr;
		mParticleCount = 0;
		Reset();
	}

	////////////////////////////////////////////////////////////////////////////////////
	// Initialize - Will setup default values for all data
	////////////////////////////////////////////////////////////////////////////////////
#ifdef SP_GAME
	~CParticleCloud()
	{
#else
	~CWeatherParticleCloud()
	{
#endif
		Reset();
	}

	////////////////////////////////////////////////////////////////////////////////////
	// UseSpawnPlane - Check To See If We Should Spawn On A Plane, Or Just Wrap The Box
	////////////////////////////////////////////////////////////////////////////////////
	bool	UseSpawnPlane() const
	{
		return mGravity != 0.0f;
	}

	////////////////////////////////////////////////////////////////////////////////////
	// Update - Applies All Physics Forces To All Contained Particles
	////////////////////////////////////////////////////////////////////////////////////
	void		Update()
	{
		const float		particleFade = mFade * mSecondsElapsed;
		const int			numLocalWindZones = mLocalWindZones.size();

		// Compute Camera
		//----------------
		{
			mCameraPosition = backEnd.viewParms.ori.origin;
			mCameraForward = backEnd.viewParms.ori.axis[0];
			mCameraLeft = backEnd.viewParms.ori.axis[1];
			mCameraDown = backEnd.viewParms.ori.axis[2];

			if (mRotationChangeNext != -1)
			{
				if (mRotationChangeNext == 0)
				{
					mRotation.Pick(mRotationDeltaTarget);
					mRotationChangeTimer.Pick(mRotationChangeNext);
					if (mRotationChangeNext <= 0)
					{
						mRotationChangeNext = 1;
					}
				}
				mRotationChangeNext--;

				const float	RotationDeltaDifference = mRotationDeltaTarget - mRotationDelta;
				if (fabsf(RotationDeltaDifference) > 0.01)
				{
					mRotationDelta += RotationDeltaDifference;		// Blend To New Delta
				}
				mRotationCurrent += mRotationDelta * mSecondsElapsed;
				const float s = sinf(mRotationCurrent);
				const float c = cosf(mRotationCurrent);

				const CVec3	TempCamLeft(mCameraLeft);

				mCameraLeft *= c * mWidth;
				mCameraLeft.ScaleAdd(mCameraDown, s * mWidth * -1.0f);

				mCameraDown *= c * mHeight;
				mCameraDown.ScaleAdd(TempCamLeft, s * mHeight);
			}
			else
			{
				mCameraLeft *= mWidth;
				mCameraDown *= mHeight;
			}
		}

		// Compute Global Force
		//----------------------
		CVec3		force{};
		{
			force.Clear();

			// Apply Gravity
			//---------------
			force[2] = -1.0f * mGravity;

			// Apply Wind Velocity
			//---------------------
			force += mGlobalWindVelocity;
		}

		// Update Range
		//--------------
		{
			mRange.mMins = mCameraPosition + mSpawnRange.mMins;
			mRange.mMaxs = mCameraPosition + mSpawnRange.mMaxs;

			// If Using A Spawn Plane, Increase The Range Box A Bit To Account For Rotation On The Spawn Plane
			//-------------------------------------------------------------------------------------------------
			if (UseSpawnPlane())
			{
				for (int dim = 0; dim < 3; dim++)
				{
					if (force[dim] > 0.01)
					{
						mRange.mMins[dim] -= mSpawnPlaneDistance / 2.0f;
					}
					else if (force[dim] < -0.01)
					{
						mRange.mMaxs[dim] += mSpawnPlaneDistance / 2.0f;
					}
				}
				mSpawnPlaneNorm = force;
				mSpawnSpeed = VectorNormalize(mSpawnPlaneNorm.v);
				MakeNormalVectors(mSpawnPlaneNorm.v, mSpawnPlaneRight.v, mSpawnPlaneUp.v);
#ifndef SP_GAME
				if (mOrientWithVelocity)
				{
					mCameraDown = mSpawnPlaneNorm;
					mCameraDown *= mHeight * -1;
				}
#endif
			}

			// Optimization For Quad Position Calculation
			//--------------------------------------------
			if (mVertexCount == 4)
			{
				mCameraLeftPlusUp = mCameraLeft - mCameraDown;
				mCameraLeftMinusUp = mCameraLeft + mCameraDown;
			}
			else
			{
				mCameraLeftPlusUp = mCameraDown + mCameraLeft;		// should really be called mCamera Left + Down
			}
		}

		// Stop All Additional Processing
		//--------------------------------
		if (mFrozen)
		{
			return;
		}

		// Now Update All Particles
		//--------------------------
		mParticleCountRender = 0;
		for (int particleNum = 0; particleNum < mParticleCount; particleNum++)
		{
#ifdef SP_GAME
			WFXParticle* part = &mParticles[particleNum];
#else
			CWeatherParticle* part = &mParticles[particleNum];
#endif

			if (!mPopulated)
			{
				mRange.Pick(part->mPosition);		// First Time Spawn Location
			}

			// Grab The Force And Apply Non Global Wind
			//------------------------------------------
			CVec3 partForce = force;

#ifdef SP_GAME
			if (numLocalWindZones)
			{
#endif
				for (int curLocalWindZone = 0; curLocalWindZone < numLocalWindZones; curLocalWindZone++)
				{
					if (mLocalWindZones[curLocalWindZone]->mRBounds.In(part->mPosition))
					{
						partForce += mLocalWindZones[curLocalWindZone]->mCurrentVelocity;
					}
				}
#ifdef SP_GAME
			}
#endif

			partForce /= part->mMass;

			// Apply The Force
			//-----------------
			part->mVelocity += partForce;
			part->mVelocity *= mFrictionInverse;

			part->mPosition.ScaleAdd(part->mVelocity, mSecondsElapsed);

			CVec3 partToCamera = part->mPosition - mCameraPosition;
#ifdef SP_GAME
			bool partRendering = part->mFlags.get_bit(WFXParticle::FLAG_RENDER);
#else
			bool partRendering = part->mFlags.get_bit(CWeatherParticle::FLAG_RENDER);
#endif
			const bool partOutside = mOutside.PointOutside(part->mPosition, mWidth, mHeight);
			bool partInRange = mRange.In(part->mPosition);
			const bool partInView = partOutside && partInRange && partToCamera.Dot(mCameraForward) > 0.0f;

			// Process Respawn
			//-----------------
			if (!partInRange && !partRendering)
			{
				part->mVelocity.Clear();

				// Reselect A Position On The Spawn Plane
				//----------------------------------------
				if (UseSpawnPlane())
				{
					part->mPosition = mCameraPosition;
					part->mPosition -= mSpawnPlaneNorm * mSpawnPlaneDistance;
#ifdef SP_GAME
					part->mPosition += mSpawnPlaneRight * Q_flrand(-mSpawnPlaneSize, mSpawnPlaneSize);
					part->mPosition += mSpawnPlaneUp * Q_flrand(-mSpawnPlaneSize, mSpawnPlaneSize);
#else
					part->mPosition += mSpawnPlaneRight * WE_flrand(-mSpawnPlaneSize, mSpawnPlaneSize);
					part->mPosition += mSpawnPlaneUp * WE_flrand(-mSpawnPlaneSize, mSpawnPlaneSize);
#endif
				}

				// Otherwise, Just Wrap Around To The Other End Of The Range
				//-----------------------------------------------------------
				else
				{
					mRange.Wrap(part->mPosition);
				}
				partInRange = true;
			}

			// Process Fade
			//--------------
			{
				// Start A Fade Out
				//------------------
				if (partRendering && !partInView)
				{
#ifdef SP_GAME
					part->mFlags.clear_bit(WFXParticle::FLAG_FADEIN);
					part->mFlags.set_bit(WFXParticle::FLAG_FADEOUT);
				}

				// Switch From Fade Out To Fade In
				//---------------------------------
				else if (partRendering && partInView && part->mFlags.get_bit(WFXParticle::FLAG_FADEOUT))
				{
					part->mFlags.set_bit(WFXParticle::FLAG_FADEIN);
					part->mFlags.clear_bit(WFXParticle::FLAG_FADEOUT);
#else
					part->mFlags.clear_bit(CWeatherParticle::FLAG_FADEIN);
					part->mFlags.set_bit(CWeatherParticle::FLAG_FADEOUT);
				}

				// Switch From Fade Out To Fade In
				//---------------------------------
				else if (partRendering && partInView && part->mFlags.get_bit(CWeatherParticle::FLAG_FADEOUT))
				{
					part->mFlags.set_bit(CWeatherParticle::FLAG_FADEIN);
					part->mFlags.clear_bit(CWeatherParticle::FLAG_FADEOUT);
#endif
				}

				// Start A Fade In
				//-----------------
				else if (!partRendering && partInView)
				{
					partRendering = true;
					part->mAlpha = 0.0f;
#ifdef SP_GAME
					part->mFlags.set_bit(WFXParticle::FLAG_RENDER);
					part->mFlags.set_bit(WFXParticle::FLAG_FADEIN);
					part->mFlags.clear_bit(WFXParticle::FLAG_FADEOUT);
				}

				// Update Fade
				//-------------
				if (partRendering)
				{
					// Update Fade Out
					//-----------------
					if (part->mFlags.get_bit(WFXParticle::FLAG_FADEOUT))
					{
#else
					part->mFlags.set_bit(CWeatherParticle::FLAG_RENDER);
					part->mFlags.set_bit(CWeatherParticle::FLAG_FADEIN);
					part->mFlags.clear_bit(CWeatherParticle::FLAG_FADEOUT);
				}

				// Update Fade
				//-------------
				if (partRendering)
				{
					// Update Fade Out
					//-----------------
					if (part->mFlags.get_bit(CWeatherParticle::FLAG_FADEOUT))
					{
#endif
						part->mAlpha -= particleFade;
						if (part->mAlpha <= 0.0f)
						{
							part->mAlpha = 0.0f;
#ifdef SP_GAME
							part->mFlags.clear_bit(WFXParticle::FLAG_FADEOUT);
							part->mFlags.clear_bit(WFXParticle::FLAG_FADEIN);
							part->mFlags.clear_bit(WFXParticle::FLAG_RENDER);
							partRendering = false;
						}
					}

					// Update Fade In
					//----------------
					else if (part->mFlags.get_bit(WFXParticle::FLAG_FADEIN))
					{
#else
							part->mFlags.clear_bit(CWeatherParticle::FLAG_FADEOUT);
							part->mFlags.clear_bit(CWeatherParticle::FLAG_FADEIN);
							part->mFlags.clear_bit(CWeatherParticle::FLAG_RENDER);
							partRendering = false;
						}
					}

					// Update Fade In
					//----------------
					else if (part->mFlags.get_bit(CWeatherParticle::FLAG_FADEIN))
					{
#endif
						part->mAlpha += particleFade;
						if (part->mAlpha >= mColor[3])
						{
#ifdef SP_GAME
							part->mFlags.clear_bit(WFXParticle::FLAG_FADEIN);
							part->mAlpha = mColor[3];
						}
					}
				}
			}

			// Keep Track Of The Number Of Particles To Render
			//-------------------------------------------------
			if (part->mFlags.get_bit(WFXParticle::FLAG_RENDER))
			{
#else
							part->mFlags.clear_bit(CWeatherParticle::FLAG_FADEIN);
							part->mAlpha = mColor[3];
						}
					}
				}
			}

			// Keep Track Of The Number Of Particles To Render
			//-------------------------------------------------
			if (part->mFlags.get_bit(CWeatherParticle::FLAG_RENDER))
			{
#endif
				mParticleCountRender++;
			}
		}
		mPopulated = true;
	}

	////////////////////////////////////////////////////////////////////////////////////
	// Render -
	////////////////////////////////////////////////////////////////////////////////////
	void		Render()
	{
		// Set The GL State And Image Binding
		//------------------------------------
		GL_State(mBlendMode == 0 ? GLS_ALPHA : GLS_SRCBLEND_ONE | GLS_DSTBLEND_ONE);
		GL_Bind(mImage);

		// Enable And Disable Things
		//---------------------------
		qglEnable(GL_TEXTURE_2D);
#ifdef SP_GAME
		qglDisable(GL_CULL_FACE);
#else
		//qglDisable(GL_CULL_FACE);
		//naughty, you are making the assumption that culling is on when you get here. -rww
		GL_Cull(CT_TWO_SIDED);
#endif

		qglTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, mFilterMode == 0 ? GL_LINEAR : GL_NEAREST);
		qglTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, mFilterMode == 0 ? GL_LINEAR : GL_NEAREST);

		// Setup Matrix Mode And Translation
		//-----------------------------------
		qglMatrixMode(GL_MODELVIEW);
		qglPushMatrix();

		// Begin
		//-------
		qglBegin(mGLModeEnum);
		for (int particleNum = 0; particleNum < mParticleCount; particleNum++)
		{
#ifdef SP_GAME
			WFXParticle* part = &mParticles[particleNum];
			if (!part->mFlags.get_bit(WFXParticle::FLAG_RENDER))
			{
				continue;
			}

			// If Oriented With Velocity, We Want To Calculate Vertx Offsets Differently For Each Particle
			//---------------------------------------------------------------------------------------------
			if (mOrientWithVelocity)
			{
				CVec3 partDirection = part->mVelocity;
				VectorNormalize(partDirection.v);
				mCameraDown = partDirection;
				mCameraDown *= mHeight * -1;
				if (mVertexCount == 4)
				{
					mCameraLeftPlusUp = mCameraLeft - mCameraDown;
					mCameraLeftMinusUp = mCameraLeft + mCameraDown;
				}
				else
				{
					mCameraLeftPlusUp = mCameraDown + mCameraLeft;
				}
			}
#else
			CWeatherParticle* part = &mParticles[particleNum];
			if (!part->mFlags.get_bit(CWeatherParticle::FLAG_RENDER))
			{
				continue;
			}
#endif

			// Blend Mode Zero -> Apply Alpha Just To Alpha Channel
			//------------------------------------------------------
			if (mBlendMode == 0)
			{
				qglColor4f(mColor[0], mColor[1], mColor[2], part->mAlpha);
			}

			// Otherwise Apply Alpha To All Channels
			//---------------------------------------
			else
			{
				qglColor4f(mColor[0] * part->mAlpha, mColor[1] * part->mAlpha, mColor[2] * part->mAlpha, mColor[3] * part->mAlpha);
			}

			// Render A Triangle
			//-------------------
			if (mVertexCount == 3)
			{
				qglTexCoord2f(1.0, 0.0);
				qglVertex3f(part->mPosition[0],
					part->mPosition[1],
					part->mPosition[2]);

				qglTexCoord2f(0.0, 1.0);
				qglVertex3f(part->mPosition[0] + mCameraLeft[0],
					part->mPosition[1] + mCameraLeft[1],
					part->mPosition[2] + mCameraLeft[2]);

				qglTexCoord2f(0.0, 0.0);
				qglVertex3f(part->mPosition[0] + mCameraLeftPlusUp[0],
					part->mPosition[1] + mCameraLeftPlusUp[1],
					part->mPosition[2] + mCameraLeftPlusUp[2]);
			}

			// Render A Quad
			//---------------
			else
			{
				// Left bottom.
				qglTexCoord2f(0.0, 0.0);
				qglVertex3f(part->mPosition[0] - mCameraLeftMinusUp[0],
					part->mPosition[1] - mCameraLeftMinusUp[1],
					part->mPosition[2] - mCameraLeftMinusUp[2]);

				// Right bottom.
				qglTexCoord2f(1.0, 0.0);
				qglVertex3f(part->mPosition[0] - mCameraLeftPlusUp[0],
					part->mPosition[1] - mCameraLeftPlusUp[1],
					part->mPosition[2] - mCameraLeftPlusUp[2]);

				// Right top.
				qglTexCoord2f(1.0, 1.0);
				qglVertex3f(part->mPosition[0] + mCameraLeftMinusUp[0],
					part->mPosition[1] + mCameraLeftMinusUp[1],
					part->mPosition[2] + mCameraLeftMinusUp[2]);

				// Left top.
				qglTexCoord2f(0.0, 1.0);
				qglVertex3f(part->mPosition[0] + mCameraLeftPlusUp[0],
					part->mPosition[1] + mCameraLeftPlusUp[1],
					part->mPosition[2] + mCameraLeftPlusUp[2]);
			}
		}
		qglEnd();

#ifdef SP_GAME
		qglEnable(GL_CULL_FACE);
#endif

		//qglEnable(GL_CULL_FACE);
		//you don't need to do this when you are properly setting cull state.
		qglPopMatrix();

		mParticlesRendered += mParticleCountRender;
	}
};

#ifdef SP_GAME
ratl::vector_vs<CParticleCloud, MAX_PARTICLE_CLOUDS>	mParticleClouds;

////////////////////////////////////////////////////////////////////////////////////////
// Init World Effects - Will Iterate Over All Particle Clouds, Clear Them Out, And Erase
////////////////////////////////////////////////////////////////////////////////////////
void R_InitWorldEffects()
{
#else
ratl::vector_vs<CWeatherParticleCloud, MAX_PARTICLE_CLOUDS> mParticleClouds;

////////////////////////////////////////////////////////////////////////////////////////
// Init World Effects - Will Iterate Over All Particle Clouds, Clear Them Out, And Erase
////////////////////////////////////////////////////////////////////////////////////////
void R_InitWorldEffects()
{
	srand(ri.Milliseconds());
#endif
	for (int i = 0; i < mParticleClouds.size(); i++)
	{
		mParticleClouds[i].Reset();
	}
	mParticleClouds.clear();
	mWindZones.clear();
	mLocalWindZones.clear();
	mOutside.Reset();
#ifdef SP_GAME
	mGlobalWindSpeed = 0.0f;
	mGlobalWindDirection[0] = 1.0f;
	mGlobalWindDirection[1] = 0.0f;
	mGlobalWindDirection[2] = 0.0f;
#endif
}

////////////////////////////////////////////////////////////////////////////////////////
// Init World Effects - Will Iterate Over All Particle Clouds, Clear Them Out, And Erase
////////////////////////////////////////////////////////////////////////////////////////
void R_ShutdownWorldEffects()
{
	R_InitWorldEffects();
}

////////////////////////////////////////////////////////////////////////////////////////
// RB_RenderWorldEffects - If any particle clouds exist, this will update and render them
////////////////////////////////////////////////////////////////////////////////////////
#ifdef SP_GAME
void RB_RenderWorldEffects()
{
	WE_LOCK();
	if (!tr.world ||
		RB_SMP(refdef, tr.refdef).rdflags & RDF_NOWORLDMODEL ||
		backEnd.refdef.rdflags & RDF_SKYBOXPORTAL ||
		!mParticleClouds.size() ||
		ri.CL_IsRunningInGameCinematic())
	{	//  no world rendering or no world or no particle clouds
#else
void RB_RenderWorldEffects(void)
{
	WE_LOCK();
	if (!tr.world ||
		RB_SMP(refdef, tr.refdef).rdflags & RDF_NOWORLDMODEL ||
		backEnd.refdef.rdflags & RDF_SKYBOXPORTAL ||
		!mParticleClouds.size())
	{
#endif
		//  no world rendering or no world or no particle clouds
		return;
	}

	SetViewportAndScissor();
	qglMatrixMode(GL_MODELVIEW);
	qglLoadMatrixf(backEnd.viewParms.world.modelMatrix);

	// Calculate Elapsed Time For Scale Purposes
	//-------------------------------------------
	mMillisecondsElapsed = backEnd.refdef.frametime;
	if (mMillisecondsElapsed < 1)
	{
		mMillisecondsElapsed = 1.0f;
	}
	if (mMillisecondsElapsed > 1000.0f)
	{
		mMillisecondsElapsed = 1000.0f;
	}
	mSecondsElapsed = mMillisecondsElapsed / 1000.0f;

	// Make Sure We Are Always Outside Cached
	//----------------------------------------
	if (!mOutside.Initialized())
	{
		// reads files and allocates: the main thread does it with r_smp (R_WorldEffectsSmpCache)
		if (!R_SmpOnRenderThread())
		{
			mOutside.Cache();
		}
	}
	else
	{
		// the wind zones change once a frame in R_WorldEffectsWind (RE_BeginFrame), with or without particles

		// Update All Particle Clouds
		//----------------------------
		mParticlesRendered = 0;
		for (int i = 0; i < mParticleClouds.size(); i++)
		{
			mParticleClouds[i].Update();
			mParticleClouds[i].Render();
		}
	}
}

#ifdef SP_GAME
void R_WorldEffect_f(void)
{
	char	temp[2048];
	ri.Cmd_ArgsBuffer(temp, sizeof temp);
	RE_WorldEffectCommand(temp);
}

void R_WeatherEffect_f(void)
{
	char	temp[2048];
#else
static qboolean weatherCommandFromConsole; // "r_we" typed: print the command list for an unknown command

void R_WorldEffect_f(void)
{
	char temp[2048] = { 0 };
	ri.Cmd_ArgsBuffer(temp, sizeof temp);
	weatherCommandFromConsole = qtrue;
	RE_WorldEffectCommand(temp);
	weatherCommandFromConsole = qfalse;
}

void R_WeatherEffect_f(void)
{
	char temp[2048] = { 0 };
#endif
	ri.Cmd_ArgsBuffer(temp, sizeof temp);
	RE_WorldEffectCommand(temp);
}

void R_SetWeatherEffect_f(void)
{
#ifdef SP_GAME
	char	temp[2048];
#else
	char temp[2048] = { 0 };
#endif
	ri.Cmd_ArgsBuffer(temp, sizeof temp);
	RE_WorldEffectCommand(temp);
}

/*
==================
WE_ParseVector
Imported from MP/Ensiform's fixes
==================
*/

static qboolean WE_ParseVector(const char** text, const int count, float* v) {
#ifdef SP_GAME
	// FIXME: spaces are currently required after parens, should change parseext...
	COM_BeginParseSession();
#endif
	// FIXME: spaces are currently required after parens, should change parseext...
	const char* token = COM_ParseExt(text, qfalse);
	if (strcmp(token, "(") != 0) {
#ifdef SP_GAME
		Com_Printf("^3WARNING: missing parenthesis in weather effect\n");
		COM_EndParseSession();
#else
		ri.Printf(PRINT_WARNING, "WARNING: missing parenthesis in weather effect\n");
#endif
		return qfalse;
	}

	for (int i = 0; i < count; i++) {
		token = COM_ParseExt(text, qfalse);
		if (!token[0]) {
#ifdef SP_GAME
			Com_Printf("^3WARNING: missing vector element in weather effect\n");
			COM_EndParseSession();
#else
			ri.Printf(PRINT_WARNING, "WARNING: missing vector element in weather effect\n");
#endif
			return qfalse;
		}
		v[i] = atof(token);
	}

	token = COM_ParseExt(text, qfalse);
#ifdef SP_GAME
	COM_EndParseSession();
	if (strcmp(token, ")") != 0) {
		Com_Printf("^3WARNING: missing parenthesis in weather effect\n");
#else
	if (strcmp(token, ")") != 0)
	{
		ri.Printf(PRINT_WARNING, "WARNING: missing parenthesis in weather effect\n");
#endif
		return qfalse;
	}
	return qtrue;
}

void RE_WorldEffectCommand(const char* command) // vanilla sp
{
	R_SyncRenderThread();	// r_smp: changes the weather and may load images: the render thread must be idle

	if (!command)
	{
		return;
	}

#ifndef SP_GAME
	COM_BeginParseSession("RE_WorldEffectCommand");
#endif

	const char* token = nullptr;//, *origCommand;

#ifdef SP_GAME
	COM_BeginParseSession();

	token = COM_ParseExt(&command, qfalse);

	if (!token)
	{
		COM_EndParseSession();
		return;
	}

	// The bare "r_weather" command (the menu's: "weather clear; wait 100; r_weather") or a number:
	// the r_weather cvar picks the preset. 5 and 6 are the named fog commands below (they had no
	// preset of their own here, so heavy rain fog and fog did nothing), and -1 is the menu's "Off":
	// the menu has already cleared the weather, so there is nothing to add (it printed the list of
	// valid commands, as if the value were wrong).
	//
	// The preset: a number given with the command is used as it is - a map's Weather/<mapname>.cfg ("r_weather 6",
	// exec'd at map start). It used to read the r_weather cvar instead, but "r_weather 6" runs the r_weather command,
	// which does not set the cvar, and SV_Map_ sets the cvar to 0 for every new map: every map file became "clear".
	// The bare command uses the cvar. Named commands (a map's "rain", "fog" ...) have no preset (-1): before, the
	// cvar turned them into its own preset, or into "clear" with r_weather 0.
	int spPreset = -1;
	if (!token[0] || (token[0] >= '0' && token[0] <= '9') || token[0] == '-')
	{
		if (g_Weather->integer < 0 || token[0] == '-')
		{
			COM_EndParseSession();
			return;
		}
		spPreset = token[0] ? atoi(token) : g_Weather->integer;
		if (spPreset == 5)
		{
			token = "heavyrainfog";
		}
		else if (spPreset == 6)
		{
			token = "fog";
		}
	}
#else
	token = COM_ParseExt(&command, qfalse);

	if (!token || !token[0])
	{
		return;
	}

	// A number is one of the numbered presets (the menu's r_weather values, see the cgame's CG_ApplyWeather).
	// Named commands always do what they say: before, the r_weather cvar replaced most of them with its own preset,
	// and r_weather 0 (the default) turned every map weather command into "clear".
	const int spPreset = token[0] >= '0' && token[0] <= '9' ? atoi(token) : -1;

	//Die - clean up the whole weather system -rww
	if (Q_stricmp(token, "die") == 0)
	{
		R_ShutdownWorldEffects();
		return;
	}
#endif

	// Clear - Removes All Particle Clouds And Wind Zones
	//----------------------------------------------------
	if (Q_stricmp(token, "clear") == 0)
	{
		for (int p = 0; p < mParticleClouds.size(); p++)
		{
			mParticleClouds[p].Reset();
		}
		mParticleClouds.clear();
		mWindZones.clear();
#ifdef SP_GAME
		mLocalWindZones.clear();
		mOutside.mOutsidePain = 0.0f;
#endif
	}
	else if (spPreset == 0)
	{
		for (int p = 0; p < mParticleClouds.size(); p++)
		{
			mParticleClouds[p].Reset();
		}
		mParticleClouds.clear();
		mWindZones.clear();
		mLocalWindZones.clear();
#ifdef SP_GAME
		mOutside.mOutsidePain = 0.0f;
#endif
	}

	// Freeze / UnFreeze - Stops All Particle Motion Updates
	//--------------------------------------------------------
	else if (Q_stricmp(token, "freeze") == 0)
	{
		mFrozen = !mFrozen;
	}

	// Add a zone
	//---------------
	else if (Q_stricmp(token, "zone") == 0)
	{
		vec3_t	mins;
		vec3_t	maxs;
		if (WE_ParseVector(&command, 3, mins) && WE_ParseVector(&command, 3, maxs))
		{
			mOutside.AddWeatherZone(mins, maxs);
		}
	}

	// Basic Wind
	//------------
	else if (Q_stricmp(token, "wind") == 0)
	{
		if (mWindZones.full())
		{
#ifdef SP_GAME
			COM_EndParseSession();
#endif
			return;
		}
		CWindZone& nWind = mWindZones.push_back();
		nWind.Initialize();
	}
	else if (spPreset == 8)
	{
		if (mWindZones.full())
		{
#ifdef SP_GAME
			COM_EndParseSession();
#endif
			return;
		}
		CWindZone& nWind = mWindZones.push_back();
		nWind.Initialize();
#ifndef SP_GAME
		WE_SetGustKind(nWind, WINDGUST_WIND);
		WindGust_At(nWind.mGustKind, nWind.mGustSeed, mWorldSceneTime, nWind.mCurrentVelocity.v);
#endif
	}

	// Constant Wind
	//---------------
	else if (Q_stricmp(token, "constantwind") == 0)
	{
		if (mWindZones.full())
		{
#ifdef SP_GAME
			COM_EndParseSession();
#endif
			return;
		}
		CWindZone& nWind = mWindZones.push_back();
		nWind.Initialize();
		if (!WE_ParseVector(&command, 3, nWind.mCurrentVelocity.v))
		{
			nWind.mCurrentVelocity.Clear();
			nWind.mCurrentVelocity[1] = 800.0f;
		}
		nWind.mTargetVelocityTimeRemaining = -1;
	}

	// Gusting Wind
	//--------------
	else if (Q_stricmp(token, "gustingwind") == 0)
	{
		if (mWindZones.full())
		{
#ifdef SP_GAME
			COM_EndParseSession();
#endif
			return;
		}
		CWindZone& nWind = mWindZones.push_back();
		nWind.Initialize();
		nWind.mRVelocity.mMins = -3000.0f;
		nWind.mRVelocity.mMins[2] = -100.0f;
		nWind.mRVelocity.mMaxs = 3000.0f;
		nWind.mRVelocity.mMaxs[2] = 100.0f;

		nWind.mMaxDeltaVelocityPerUpdate = 10.0f;

		nWind.mRDuration.mMin = 1000;
		nWind.mRDuration.mMax = 3000;

		nWind.mChanceOfDeadTime = 0.5f;
		nWind.mRDeadTime.mMin = 2000;
		nWind.mRDeadTime.mMax = 4000;
#ifndef SP_GAME
		WE_SetGustKind(nWind, WINDGUST_GUSTING);	// (these values, as times: WindGust_Parms)
		WindGust_At(nWind.mGustKind, nWind.mGustSeed, mWorldSceneTime, nWind.mCurrentVelocity.v);
#endif
	}

	// Swirling Wind (SJE: fx_wind spawnflag 8 sends it; it used to be ignored): a wind that slowly turns round.
	// r_weatherSwirlingWind 0 = ignored, as before
	//---------------
	else if (Q_stricmp(token, "swirlingwind") == 0)
	{
		static cvar_t* sw = nullptr;
		if (!sw)
		{
#ifdef SP_GAME
			sw = ri.Cvar_Get("r_weatherSwirlingWind", "1", CVAR_ARCHIVE_ND);
#else
			sw = ri.Cvar_Get("r_weatherSwirlingWind", "1", CVAR_ARCHIVE_ND, "fx_wind's swirling wind: a wind that slowly turns round (0 = ignored)");
#endif
		}
		if (sw->integer && !mWindZones.full())
		{
			CWindZone& nWind = mWindZones.push_back();
			nWind.Initialize();
			nWind.mSwirl = true;
#ifdef SP_GAME
			nWind.mSwirlAngle = Q_flrand(0.0f, 6.2831853f);
			nWind.mTargetVelocityTimeRemaining = -1;
			nWind.mCurrentVelocity[0] = cosf(nWind.mSwirlAngle) * CWindZone::SWIRL_SPEED;
			nWind.mCurrentVelocity[1] = sinf(nWind.mSwirlAngle) * CWindZone::SWIRL_SPEED;
			nWind.mCurrentVelocity[2] = 0.0f;
#else
			nWind.mTargetVelocityTimeRemaining = -1;
			WE_SetGustKind(nWind, WINDGUST_SWIRL);	// MP: the angle from the seed and the server time, not Q_flrand
			WindGust_Swirl(nWind.mGustSeed, mWorldSceneTime, nWind.mCurrentVelocity.v);
#endif
		}
	}

	// Local Wind Zone
	//-----------------
	else if (Q_stricmp(token, "windzone") == 0)
	{
		if (mWindZones.full())
		{
#ifdef SP_GAME
			COM_EndParseSession();
#endif
			return;
		}
		CWindZone& nWind = mWindZones.push_back();
		nWind.Initialize();

		nWind.mGlobal = false;

		// Read Mins
		if (!WE_ParseVector(&command, 3, nWind.mRBounds.mMins.v))
		{
#ifdef SP_GAME
			assert("Wind Zone: Unable To Parse Mins Vector!" == nullptr);
			mWindZones.pop_back();
			COM_EndParseSession();
#else
			mWindZones.pop_back();
#endif
			return;
		}

		// Read Maxs
		if (!WE_ParseVector(&command, 3, nWind.mRBounds.mMaxs.v))
		{
#ifdef SP_GAME
			assert("Wind Zone: Unable To Parse Maxs Vector!" == nullptr);
			mWindZones.pop_back();
			COM_EndParseSession();
#else
			mWindZones.pop_back();
#endif
			return;
		}

		// Read Velocity
		if (!WE_ParseVector(&command, 3, nWind.mCurrentVelocity.v))
		{
			nWind.mCurrentVelocity.Clear();
			nWind.mCurrentVelocity[1] = 800.0f;
		}
		nWind.mTargetVelocityTimeRemaining = -1;

		mLocalWindZones.push_back(&nWind);
	}

	// Create A Rain Storm
	//---------------------
	else if (Q_stricmp(token, "lightrain") == 0)
	{
		if (mParticleClouds.full())
		{
#ifdef SP_GAME
			COM_EndParseSession();
			return;
		}
		CParticleCloud& nCloud = mParticleClouds.push_back();
#else
			return;
		}
		CWeatherParticleCloud& nCloud = mParticleClouds.push_back();
#endif
		nCloud.Initialize(500, "gfx/world/rain.jpg", 3);
		nCloud.mHeight = 80.0f;
		nCloud.mWidth = 1.2f;
		nCloud.mGravity = 2000.0f;
		nCloud.mFilterMode = 1;
		nCloud.mBlendMode = 1;
		nCloud.mFade = 100.0f;
		nCloud.mColor = 0.5f;
		nCloud.mOrientWithVelocity = true;
		nCloud.mWaterParticles = true;
	}

	// Create A Rain Storm
	//---------------------
	else if (Q_stricmp(token, "rain") == 0)
	{
		if (mParticleClouds.full())
		{
#ifdef SP_GAME
			COM_EndParseSession();
			return;
		}
		CParticleCloud& nCloud = mParticleClouds.push_back();
#else
			return;
		}
		CWeatherParticleCloud& nCloud = mParticleClouds.push_back();
#endif
		nCloud.Initialize(1000, "gfx/world/rain.jpg", 3);
		nCloud.mHeight = 80.0f;
		nCloud.mWidth = 1.2f;
		nCloud.mGravity = 2000.0f;
		nCloud.mFilterMode = 1;
		nCloud.mBlendMode = 1;
		nCloud.mFade = 100.0f;
		nCloud.mColor = 0.5f;
		nCloud.mOrientWithVelocity = true;
		nCloud.mWaterParticles = true;
	}
	else if (spPreset == 2)
	{
		if (mParticleClouds.full())
		{
#ifdef SP_GAME
			COM_EndParseSession();
			return;
		}
		CParticleCloud& nCloud = mParticleClouds.push_back();
#else
			return;
		}
		CWeatherParticleCloud& nCloud = mParticleClouds.push_back();
#endif
		nCloud.Initialize(1000, "gfx/world/rain.jpg", 3);
		nCloud.mHeight = 80.0f;
		nCloud.mWidth = 1.2f;
		nCloud.mGravity = 2000.0f;
		nCloud.mFilterMode = 1;
		nCloud.mBlendMode = 1;
		nCloud.mFade = 100.0f;
		nCloud.mColor = 0.5f;
		nCloud.mOrientWithVelocity = true;
		nCloud.mWaterParticles = true;
	}

	// Create A Rain Storm
	//---------------------
	else if (Q_stricmp(token, "acidrain") == 0)
	{
		if (mParticleClouds.full())
		{
#ifdef SP_GAME
			COM_EndParseSession();
			return;
		}
		CParticleCloud& nCloud = mParticleClouds.push_back();
#else
			return;
		}
		CWeatherParticleCloud& nCloud = mParticleClouds.push_back();
#endif
		nCloud.Initialize(1000, "gfx/world/rain.jpg", 3);
		nCloud.mHeight = 80.0f;
		nCloud.mWidth = 2.0f;
		nCloud.mGravity = 2000.0f;
		nCloud.mFilterMode = 1;
		nCloud.mBlendMode = 1;
		nCloud.mFade = 100.0f;

		nCloud.mColor[0] = 0.34f;
		nCloud.mColor[1] = 0.70f;
		nCloud.mColor[2] = 0.34f;
		nCloud.mColor[3] = 0.70f;

		nCloud.mOrientWithVelocity = true;
		nCloud.mWaterParticles = true;

		mOutside.mOutsidePain = 0.1f;
	}
	else if (spPreset == 7)
	{
		if (mParticleClouds.full())
		{
#ifdef SP_GAME
			COM_EndParseSession();
			return;
		}
		CParticleCloud& nCloud = mParticleClouds.push_back();
#else
			return;
		}
		CWeatherParticleCloud& nCloud = mParticleClouds.push_back();
#endif
		nCloud.Initialize(1000, "gfx/world/rain.jpg", 3);
		nCloud.mHeight = 80.0f;
		nCloud.mWidth = 2.0f;
		nCloud.mGravity = 2000.0f;
		nCloud.mFilterMode = 1;
		nCloud.mBlendMode = 1;
		nCloud.mFade = 100.0f;

		nCloud.mColor[0] = 0.34f;
		nCloud.mColor[1] = 0.70f;
		nCloud.mColor[2] = 0.34f;
		nCloud.mColor[3] = 0.70f;

		nCloud.mOrientWithVelocity = true;
		nCloud.mWaterParticles = true;

		mOutside.mOutsidePain = 0.1f;
	}

	// Create A Rain Storm
	//---------------------
	else if (Q_stricmp(token, "heavyrain") == 0)
	{
		if (mParticleClouds.full())
		{
#ifdef SP_GAME
			COM_EndParseSession();
			return;
		}
		CParticleCloud& nCloud = mParticleClouds.push_back();
#else
			return;
		}
		CWeatherParticleCloud& nCloud = mParticleClouds.push_back();
#endif
		nCloud.Initialize(1000, "gfx/world/rain.jpg", 3);
		nCloud.mHeight = 80.0f;
		nCloud.mWidth = 1.2f;
		nCloud.mGravity = 2800.0f;
		nCloud.mFilterMode = 1;
		nCloud.mBlendMode = 1;
		nCloud.mFade = 15.0f;
		nCloud.mColor = 0.5f;
		nCloud.mOrientWithVelocity = true;
		nCloud.mWaterParticles = true;
	}

	// Create A Snow Storm
	//---------------------
	else if (Q_stricmp(token, "snow") == 0)
	{
		if (mParticleClouds.full())
		{
#ifdef SP_GAME
			COM_EndParseSession();
			return;
		}
		CParticleCloud& nCloud = mParticleClouds.push_back();
		nCloud.Initialize(1000, "gfx/effects/snowflake1");
#else
			return;
		}
		CWeatherParticleCloud& nCloud = mParticleClouds.push_back();
		nCloud.Initialize(1000, "gfx/effects/snowflake1.bmp");
#endif
		nCloud.mBlendMode = 1;
		nCloud.mRotationChangeNext = 0;
		nCloud.mColor = 0.75f;
		nCloud.mWaterParticles = true;
	}
	else if (spPreset == 1)
	{
		if (mParticleClouds.full())
		{
#ifdef SP_GAME
			COM_EndParseSession();
			return;
		}
		CParticleCloud& nCloud = mParticleClouds.push_back();
		nCloud.Initialize(1000, "gfx/effects/snowflake1");
#else
			return;
		}
		CWeatherParticleCloud& nCloud = mParticleClouds.push_back();
		nCloud.Initialize(1000, "gfx/effects/snowflake1.bmp");
#endif
		nCloud.mBlendMode = 1;
		nCloud.mRotationChangeNext = 0;
		nCloud.mColor = 0.75f;
		nCloud.mWaterParticles = true;
	}

#ifdef SP_GAME
	// Create A lava Storm
	//---------------------
	else if (Q_stricmp(token, "lava") == 0)
	{
		if (mParticleClouds.full())
		{
			COM_EndParseSession();
			return;
		}
		CParticleCloud& nCloud = mParticleClouds.push_back();
		nCloud.Initialize(1000, "gfx/effects/snowflake2");
#else
	else if (Q_stricmp(token, "Lava") == 0)
	{
		if (mParticleClouds.full())
		{
			return;
		}
		CWeatherParticleCloud& nCloud = mParticleClouds.push_back();
		nCloud.Initialize(1000, "gfx/effects/snowflake2.bmp");
#endif
		nCloud.mBlendMode = 1;
		nCloud.mRotationChangeNext = 0;
		nCloud.mColor = 0.75f;
		nCloud.mWaterParticles = true;
	}
	else if (spPreset == 3)
	{
		if (mParticleClouds.full())
		{
#ifdef SP_GAME
			COM_EndParseSession();
			return;
		}
		CParticleCloud& nCloud = mParticleClouds.push_back();
		nCloud.Initialize(1000, "gfx/effects/snowflake2");
#else
			return;
		}
		CWeatherParticleCloud& nCloud = mParticleClouds.push_back();
		nCloud.Initialize(1000, "gfx/effects/snowflake2.bmp");
#endif
		nCloud.mBlendMode = 1;
		nCloud.mRotationChangeNext = 0;
		nCloud.mColor = 0.75f;
		nCloud.mWaterParticles = true;
	}

	// Create A Some stuff
	//---------------------
	else if (Q_stricmp(token, "spacedust") == 0)
	{
		if (mParticleClouds.full())
		{
#ifdef SP_GAME
			COM_EndParseSession();
			return;
		}

		CParticleCloud& nCloud = mParticleClouds.push_back();
#else
			return;
		}

		CWeatherParticleCloud& nCloud = mParticleClouds.push_back();
#endif
		nCloud.Initialize(1000, "gfx/effects/snowpuff1.tga");
		nCloud.mHeight = 2.5f;
		nCloud.mWidth = 2.5f;
		nCloud.mGravity = 0.0f;
		nCloud.mBlendMode = 1;
		nCloud.mRotationChangeNext = 0;
		nCloud.mColor = 0.75f;
		nCloud.mWaterParticles = true;
		nCloud.mMass.mMax = 30.0f;
		nCloud.mMass.mMin = 10.0f;
		nCloud.mSpawnRange.mMins[0] = -1500.0f;
		nCloud.mSpawnRange.mMins[1] = -1500.0f;
		nCloud.mSpawnRange.mMins[2] = -1500.0f;
		nCloud.mSpawnRange.mMaxs[0] = 1500.0f;
		nCloud.mSpawnRange.mMaxs[1] = 1500.0f;
		nCloud.mSpawnRange.mMaxs[2] = 1500.0f;
	}
	else if (spPreset == 9)
	{
		if (mParticleClouds.full())
		{
#ifdef SP_GAME
			COM_EndParseSession();
			return;
		}

		CParticleCloud& nCloud = mParticleClouds.push_back();
#else
			return;
		}

		CWeatherParticleCloud& nCloud = mParticleClouds.push_back();
#endif
		nCloud.Initialize(1000, "gfx/effects/snowpuff1.tga");
		nCloud.mHeight = 2.5f;
		nCloud.mWidth = 2.5f;
		nCloud.mGravity = 0.0f;
		nCloud.mBlendMode = 1;
		nCloud.mRotationChangeNext = 0;
		nCloud.mColor = 0.75f;
		nCloud.mWaterParticles = true;
		nCloud.mMass.mMax = 30.0f;
		nCloud.mMass.mMin = 10.0f;
		nCloud.mSpawnRange.mMins[0] = -1500.0f;
		nCloud.mSpawnRange.mMins[1] = -1500.0f;
		nCloud.mSpawnRange.mMins[2] = -1500.0f;
		nCloud.mSpawnRange.mMaxs[0] = 1500.0f;
		nCloud.mSpawnRange.mMaxs[1] = 1500.0f;
		nCloud.mSpawnRange.mMaxs[2] = 1500.0f;
	}

	// Create A Sand Storm
	//---------------------
#ifdef SP_GAME
	else if (Q_stricmp(token, "sand") == 0)
	{
		if (mParticleClouds.full())
		{
			COM_EndParseSession();
			return;
		}
		CParticleCloud& nCloud = mParticleClouds.push_back();
#else
	else if (Q_stricmp(token, "Sandstorm") == 0)
	{
		if (mParticleClouds.full())
		{
			return;
		}
		CWeatherParticleCloud& nCloud = mParticleClouds.push_back();
#endif
		nCloud.Initialize(400, "gfx/effects/alpha_smoke2b.tga");

		nCloud.mGravity = 0;
		nCloud.mWidth = 70;
		nCloud.mHeight = 70;
		nCloud.mColor[0] = 0.9f;
		nCloud.mColor[1] = 0.6f;
		nCloud.mColor[2] = 0.0f;
		nCloud.mColor[3] = 0.5f;
		nCloud.mFade = 5.0f;
		nCloud.mMass.mMax = 30.0f;
		nCloud.mMass.mMin = 10.0f;
		nCloud.mSpawnRange.mMins[2] = -150;
		nCloud.mSpawnRange.mMaxs[2] = 150;

		nCloud.mRotationChangeNext = 0;
	}

#ifdef SP_GAME
	else if (spPreset == 4)
	{
		if (mParticleClouds.full())
		{
			COM_EndParseSession();
			return;
		}
		CParticleCloud& nCloud = mParticleClouds.push_back();
#else
	// Create A Sand Storm
	//---------------------
	else if (Q_stricmp(token, "sand") == 0)
	{
		if (mParticleClouds.full())
		{
			return;
		}
		CWeatherParticleCloud& nCloud = mParticleClouds.push_back();
#endif
		nCloud.Initialize(400, "gfx/effects/alpha_smoke2b.tga");

		nCloud.mGravity = 0;
		nCloud.mWidth = 70;
		nCloud.mHeight = 70;
		nCloud.mColor[0] = 0.9f;
		nCloud.mColor[1] = 0.6f;
		nCloud.mColor[2] = 0.0f;
		nCloud.mColor[3] = 0.5f;
		nCloud.mFade = 5.0f;
		nCloud.mMass.mMax = 30.0f;
		nCloud.mMass.mMin = 10.0f;
		nCloud.mSpawnRange.mMins[2] = -150;
		nCloud.mSpawnRange.mMaxs[2] = 150;

		nCloud.mRotationChangeNext = 0;
	}

#ifdef SP_GAME
	// Create A Sand Storm
	//---------------------
	else if (Q_stricmp(token, "Sandstorm") == 0)
	{
		if (mParticleClouds.full())
		{
			COM_EndParseSession();
			return;
		}
		CParticleCloud& nCloud = mParticleClouds.push_back();
#else
	else if (spPreset == 4)
	{
		if (mParticleClouds.full())
		{
			return;
		}
		CWeatherParticleCloud& nCloud = mParticleClouds.push_back();
#endif
		nCloud.Initialize(400, "gfx/effects/alpha_smoke2b.tga");

		nCloud.mGravity = 0;
		nCloud.mWidth = 70;
		nCloud.mHeight = 70;
		nCloud.mColor[0] = 0.9f;
		nCloud.mColor[1] = 0.6f;
		nCloud.mColor[2] = 0.0f;
		nCloud.mColor[3] = 0.5f;
		nCloud.mFade = 5.0f;
		nCloud.mMass.mMax = 30.0f;
		nCloud.mMass.mMin = 10.0f;
		nCloud.mSpawnRange.mMins[2] = -150;
		nCloud.mSpawnRange.mMaxs[2] = 150;

		nCloud.mRotationChangeNext = 0;
	}

	// Create Blowing Clouds Of Fog
	//------------------------------
	else if (Q_stricmp(token, "fog") == 0)
	{
		if (mParticleClouds.full())
		{
#ifdef SP_GAME
			COM_EndParseSession();
			return;
		}
		CParticleCloud& nCloud = mParticleClouds.push_back();
		nCloud.Initialize(240, "gfx/effects/alpha_smoke2b.tga");
#else
			return;
		}
		CWeatherParticleCloud& nCloud = mParticleClouds.push_back();
		nCloud.Initialize(60, "gfx/effects/alpha_smoke2b.tga");
#endif
		nCloud.mBlendMode = 1;
		nCloud.mGravity = 0;
		nCloud.mWidth = 70;
		nCloud.mHeight = 70;
		nCloud.mColor = 0.2f;
		nCloud.mFade = 5.0f;
		nCloud.mMass.mMax = 30.0f;
		nCloud.mMass.mMin = 10.0f;
		nCloud.mSpawnRange.mMins[2] = -150;
		nCloud.mSpawnRange.mMaxs[2] = 150;

		nCloud.mRotationChangeNext = 0;
	}
	else if (spPreset == 6)
	{
		if (mParticleClouds.full())
		{
#ifdef SP_GAME
			COM_EndParseSession();
			return;
		}
		CParticleCloud& nCloud = mParticleClouds.push_back();
		nCloud.Initialize(240, "gfx/effects/alpha_smoke2b.tga");
#else
			return;
		}
		CWeatherParticleCloud& nCloud = mParticleClouds.push_back();
		nCloud.Initialize(60, "gfx/effects/alpha_smoke2b.tga");
#endif
		nCloud.mBlendMode = 1;
		nCloud.mGravity = 0;
		nCloud.mWidth = 70;
		nCloud.mHeight = 70;
		nCloud.mColor = 0.2f;
		nCloud.mFade = 5.0f;
		nCloud.mMass.mMax = 30.0f;
		nCloud.mMass.mMin = 10.0f;
		nCloud.mSpawnRange.mMins[2] = -150;
		nCloud.mSpawnRange.mMaxs[2] = 150;

		nCloud.mRotationChangeNext = 0;
	}

	// Create Heavy Rain Particle Cloud
	//-----------------------------------
	else if (Q_stricmp(token, "heavyrainfog") == 0)
	{
		if (mParticleClouds.full())
		{
#ifdef SP_GAME
			COM_EndParseSession();
			return;
		}
		CParticleCloud& nCloud = mParticleClouds.push_back();
#else
			return;
		}
		CWeatherParticleCloud& nCloud = mParticleClouds.push_back();
#endif
		nCloud.Initialize(70, "gfx/effects/alpha_smoke2b.tga");
		nCloud.mBlendMode = 1;
		nCloud.mGravity = 0;
		nCloud.mWidth = 100;
		nCloud.mHeight = 100;
		nCloud.mColor = 0.3f;
		nCloud.mFade = 1.0f;
		nCloud.mMass.mMax = 10.0f;
		nCloud.mMass.mMin = 5.0f;

		nCloud.mSpawnRange.mMins = -(nCloud.mSpawnPlaneDistance * 1.25f);
		nCloud.mSpawnRange.mMaxs = nCloud.mSpawnPlaneDistance * 1.25f;
		nCloud.mSpawnRange.mMins[2] = -150;
		nCloud.mSpawnRange.mMaxs[2] = 150;

		nCloud.mRotationChangeNext = 0;
	}
	else if (spPreset == 5)
	{
		if (mParticleClouds.full())
		{
#ifdef SP_GAME
			COM_EndParseSession();
			return;
		}
		CParticleCloud& nCloud = mParticleClouds.push_back();
#else
			return;
		}
		CWeatherParticleCloud& nCloud = mParticleClouds.push_back();
#endif
		nCloud.Initialize(70, "gfx/effects/alpha_smoke2b.tga");
		nCloud.mBlendMode = 1;
		nCloud.mGravity = 0;
		nCloud.mWidth = 100;
		nCloud.mHeight = 100;
		nCloud.mColor = 0.3f;
		nCloud.mFade = 1.0f;
		nCloud.mMass.mMax = 10.0f;
		nCloud.mMass.mMin = 5.0f;

		nCloud.mSpawnRange.mMins = -(nCloud.mSpawnPlaneDistance * 1.25f);
		nCloud.mSpawnRange.mMaxs = nCloud.mSpawnPlaneDistance * 1.25f;
		nCloud.mSpawnRange.mMins[2] = -150;
		nCloud.mSpawnRange.mMaxs[2] = 150;

		nCloud.mRotationChangeNext = 0;
	}

	// Create Blowing Clouds Of Fog
	//------------------------------
	else if (Q_stricmp(token, "light_fog") == 0)
	{
		if (mParticleClouds.full())
		{
#ifdef SP_GAME
			COM_EndParseSession();
			return;
		}
		CParticleCloud& nCloud = mParticleClouds.push_back();
#else
			return;
		}
		CWeatherParticleCloud& nCloud = mParticleClouds.push_back();
#endif
		nCloud.Initialize(40, "gfx/effects/alpha_smoke2b.tga");
		nCloud.mBlendMode = 1;
		nCloud.mGravity = 0;
		nCloud.mWidth = 100;
		nCloud.mHeight = 100;
		nCloud.mColor[0] = 0.19f;
		nCloud.mColor[1] = 0.6f;
		nCloud.mColor[2] = 0.7f;
		nCloud.mColor[3] = 0.12f;
		nCloud.mFade = 0.10f;
		nCloud.mMass.mMax = 30.0f;
		nCloud.mMass.mMin = 10.0f;
		nCloud.mSpawnRange.mMins[2] = -150;
		nCloud.mSpawnRange.mMaxs[2] = 150;

		nCloud.mRotationChangeNext = 0;
	}
	else if (Q_stricmp(token, "outsideshake") == 0)
	{
		mOutside.mOutsideShake = !mOutside.mOutsideShake;
	}
	else if (Q_stricmp(token, "outsidepain") == 0)
	{
		mOutside.mOutsidePain = !mOutside.mOutsidePain;
	}
#ifdef SP_GAME
	else if (spPreset < 0)
	{
		// a name this renderer doesn't have (maps send e.g. fx_wind "swirlingwind", fx_snow "lightsnow"): ignore it.
		// With r_weather 0 it used to fall into the "clear" preset and wipe the weather the map had set up.
		ri.Printf(PRINT_DEVELOPER, "R_WorldEffectCommand: unknown command '%s' ignored\n", token);
	}
	else
	{
		Com_Printf("Weather Effect: Please enter a valid command.\n");
		Com_Printf("	clear\n");
		Com_Printf("	freeze\n");
		Com_Printf("	zone (mins) (maxs)\n");
		Com_Printf("	wind\n");
		Com_Printf("	constantwind (velocity)\n");
		Com_Printf("	gustingwind\n");
		Com_Printf("	windzone (mins) (maxs) (velocity)\n");
		Com_Printf("	lightrain\n");
		Com_Printf("	rain\n");
		Com_Printf("	acidrain\n");
		Com_Printf("	heavyrain\n");
		Com_Printf("	snow\n");
		Com_Printf("	spacedust\n");
		Com_Printf("	Sandstorm\n");
		Com_Printf("	Sand\n");
		Com_Printf("	fog\n");
		Com_Printf("	heavyrainfog\n");
		Com_Printf("	light_fog\n");
		Com_Printf("	outsideshake\n");
		Com_Printf("	outsidepain\n");
		Com_Printf("	lava\n");
	}
	COM_EndParseSession();
#else
	else if (!weatherCommandFromConsole)
	{
		// a map's weather name this renderer doesn't have (e.g. fx_lava's "lightlava"): ignore it
		ri.Printf(PRINT_DEVELOPER, "RE_WorldEffectCommand: unknown weather command '%s' ignored\n", token);
	}
	else
	{
		ri.Printf(PRINT_ALL, "Weather Effect: Please enter a valid command.\n");
		ri.Printf(PRINT_ALL, "	die\n");
		ri.Printf(PRINT_ALL, "	clear\n");
		ri.Printf(PRINT_ALL, "	freeze\n");
		ri.Printf(PRINT_ALL, "	zone (mins) (maxs)\n");
		ri.Printf(PRINT_ALL, "	wind\n");
		ri.Printf(PRINT_ALL, "	constantwind (velocity)\n");
		ri.Printf(PRINT_ALL, "	gustingwind\n");
		ri.Printf(PRINT_ALL, "	windzone (mins) (maxs) (velocity)\n");
		ri.Printf(PRINT_ALL, "	lightrain\n");
		ri.Printf(PRINT_ALL, "	rain\n");
		ri.Printf(PRINT_ALL, "	acidrain\n");
		ri.Printf(PRINT_ALL, "	heavyrain\n");
		ri.Printf(PRINT_ALL, "	snow\n");
		ri.Printf(PRINT_ALL, "	spacedust\n");
		ri.Printf(PRINT_ALL, "	Sandstorm\n");
		ri.Printf(PRINT_ALL, "	sand\n");
		ri.Printf(PRINT_ALL, "	fog\n");
		ri.Printf(PRINT_ALL, "	heavyrainfog\n");
		ri.Printf(PRINT_ALL, "	light_fog\n");
		ri.Printf(PRINT_ALL, "	outsideshake\n");
		ri.Printf(PRINT_ALL, "	outsidepain\n");
		ri.Printf(PRINT_ALL, "	lava\n");
	}
#endif
}

float R_GetChanceOfSaberFizz()
{
	WE_LOCK();
	float	chance = 0.0f;
	int		numWater = 0;
	for (int i = 0; i < mParticleClouds.size(); i++)
	{
		if (mParticleClouds[i].mWaterParticles)
		{
			chance += mParticleClouds[i].mGravity / 20000.0f;
			numWater++;
		}
	}
	if (numWater)
	{
		return chance / numWater;
	}
	return 0.0f;
}

bool R_IsRaining()
{
	WE_LOCK();
	return !mParticleClouds.empty();
}
// mesh cloth (r_meshClothRain): rain is falling - a rain cloud (water drops falling as streaks), not snow or dust
bool R_IsWetWeather()
{
	WE_LOCK();
	for (int i = 0; i < mParticleClouds.size(); i++)
	{
		if (mParticleClouds[i].mWaterParticles && mParticleClouds[i].mOrientWithVelocity)
		{
			return true;
		}
	}
	return false;
}

bool R_IsPuffing()
{
	//Eh? Don't want surfacesprites to know this?
	return false;
}
// r_smp: RE_BeginFrame, main thread - the outside map cache (file reads, memory) that
// RB_RenderWorldEffects makes the first time it draws weather on a map
void R_WorldEffectsSmpCache()
{
	if (!R_SmpActive() || !tr.world || !mParticleClouds.size() || mOutside.Initialized())
	{
		return;
	}
	WE_LOCK();
	mOutside.Cache();
}

// RE_BeginFrame, main thread, once a frame: the wind zones change here instead of only while weather
// particles are drawn, so wind with no rain or snow (and while the weather is off screen) still blows
// mesh cloth (tr_ghoul2.cpp MC_WeatherWind) and reaches R_GetWindVector. No world or no wind: nothing.
void R_WorldEffectsWind()
{
	if (!tr.world || !mWindZones.size())
	{
		// SJE: no wind left (the weather was cleared during the map - "clear", the menu's weather off): no wind. The
		// last global wind used to stay: capes kept blowing, the game kept its characters braced against it
		if (mGlobalWindSpeed != 0.0f)
		{
			WE_LOCK();
			mGlobalWindVelocity.Clear();
			mGlobalWindSpeed = 0.0f;
		}
		return;
	}
	WE_LOCK();
	if (!mOutside.Initialized())
	{
		mOutside.Cache();	// R_IsOutside needs it, as the particles do
	}
	if (mFrozen)
	{
		return;
	}
	mGlobalWindVelocity.Clear();
	for (int wz = 0; wz < mWindZones.size(); wz++)
	{
#ifdef SP_GAME
		if (mWindZones[wz].mSwirl)
		{
			mWindZones[wz].SwirlUpdate(tr.refdef.time);	// SJE "swirlingwind": turns with the game time
		}
#else
		if (mWindZones[wz].mGustKind == WINDGUST_SWIRL)
		{
			WindGust_Swirl(mWindZones[wz].mGustSeed, mWorldSceneTime, mWindZones[wz].mCurrentVelocity.v);
		}
		else if (mWindZones[wz].mGustKind != WINDGUST_NONE)
		{
			// the gusts at this server time, the same on every client (was: Update, random targets counted in frames)
			WindGust_At(mWindZones[wz].mGustKind, mWindZones[wz].mGustSeed, mWorldSceneTime, mWindZones[wz].mCurrentVelocity.v);
		}
		else
		{
#endif
			mWindZones[wz].Update();	// constant winds and wind zones (nothing changes)
#ifndef SP_GAME
		}
#endif
		if (mWindZones[wz].mGlobal)
		{
			mGlobalWindVelocity += mWindZones[wz].mCurrentVelocity;
		}
	}
	mGlobalWindDirection = mGlobalWindVelocity;
	mGlobalWindSpeed = VectorNormalize(mGlobalWindDirection.v);
}
