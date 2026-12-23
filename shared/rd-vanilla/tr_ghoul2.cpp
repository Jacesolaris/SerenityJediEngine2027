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
#include "server/exe_headers.h"
#include "q_profile.h"
#include "q_jobs.h"
#include <cstddef>
#include <atomic>
#include <cstdint>
#include <algorithm>
#include <memory>
#include <functional>
#include <unordered_map>
#include <vector>

#include "client/vmachine.h"

#if !defined(TR_LOCAL_H)
#include "rd-vanilla/tr_local.h"
#include "rd-vanilla/tr_meshcloth.h"
#include <unordered_map>
#endif

#include "tr_common.h"
#else
#include "client/client.h"	//FIXME!! EVIL - just include the definitions needed
#ifndef DEDICATED
#include "q_profile.h"
#include "q_jobs.h"
#include <algorithm>
#include <memory>
#include <functional>
#include <unordered_map>
#include <vector>
#endif
#include "rd-vanilla/tr_local.h"
#ifndef DEDICATED
#include "rd-vanilla/tr_meshcloth.h"
#include <unordered_map>
#endif
#endif

#include "qcommon/matcomp.h"
#ifdef SP_GAME
#if !defined(_QCOMMON_H_)
#include "qcommon/qcommon.h"
#endif
#if !defined(G2_H_INC)
#include "ghoul2/G2.h"
#endif

#ifdef _G2_GORE
#include "ghoul2/ghoul2_gore.h"
#endif
#else
#include "qcommon/qcommon.h"
#include "ghoul2/G2.h"
#include "ghoul2/g2_local.h"
#ifdef _G2_GORE
#include "ghoul2/ghoul2_gore.h"
#endif

#include "qcommon/disablewarnings.h"
#include <cstddef>
#include <cstdint>
#ifndef DEDICATED
#include <atomic>
#endif
#endif

#define	LL(x) x=LittleLong(x)
#ifdef SP_GAME
#define	LS(x) x=LittleShort(x)
#define	LF(x) x=LittleFloat(x)

#ifdef G2_PERFORMANCE_ANALYSIS
#include "qcommon/timing.h"
timing_c G2PerformanceTimer_RB_SurfaceGhoul;

int G2PerformanceCounter_G2_TransformGhoulBones = 0;

int G2Time_RB_SurfaceGhoul = 0;

void G2Time_ResetTimers(void)
{
	G2Time_RB_SurfaceGhoul = 0;
	G2PerformanceCounter_G2_TransformGhoulBones = 0;
}

void G2Time_ReportTimers(void)
{
	Com_Printf("\n---------------------------------\nRB_SurfaceGhoul: %i\nTransformGhoulBones calls: %i\n---------------------------------\n\n",
		G2Time_RB_SurfaceGhoul,
		G2PerformanceCounter_G2_TransformGhoulBones
	);
}
#endif

//rww - RAGDOLL_BEGIN
#include <cfloat>
//rww - RAGDOLL_END

extern cvar_t* r_Ghoul2UnSqash;
extern cvar_t* r_Ghoul2AnimSmooth;
extern cvar_t* r_Ghoul2NoLerp;
extern cvar_t* r_Ghoul2NoBlend;
#else
#ifndef DEDICATED
#define	LS(x) x=LittleShort(x)
#define	LF(x) x=LittleFloat(x)
#endif

#ifdef G2_PERFORMANCE_ANALYSIS
#include "qcommon/timing.h"

timing_c G2PerformanceTimer_RenderSurfaces;
timing_c G2PerformanceTimer_R_AddGHOULSurfaces;
timing_c G2PerformanceTimer_G2_TransformGhoulBones;
timing_c G2PerformanceTimer_G2_ProcessGeneratedSurfaceBolts;
timing_c G2PerformanceTimer_ProcessModelBoltSurfaces;
timing_c G2PerformanceTimer_G2_ConstructGhoulSkeleton;
timing_c G2PerformanceTimer_RB_SurfaceGhoul;
timing_c G2PerformanceTimer_G2_SetupModelPointers;
timing_c G2PerformanceTimer_PreciseFrame;

int G2PerformanceCounter_G2_TransformGhoulBones = 0;

int G2Time_RenderSurfaces = 0;
int G2Time_R_AddGHOULSurfaces = 0;
int G2Time_G2_TransformGhoulBones = 0;
int G2Time_G2_ProcessGeneratedSurfaceBolts = 0;
int G2Time_ProcessModelBoltSurfaces = 0;
int G2Time_G2_ConstructGhoulSkeleton = 0;
int G2Time_RB_SurfaceGhoul = 0;
int G2Time_G2_SetupModelPointers = 0;
int G2Time_PreciseFrame = 0;

void G2Time_ResetTimers(void)
{
	G2Time_RenderSurfaces = 0;
	G2Time_R_AddGHOULSurfaces = 0;
	G2Time_G2_TransformGhoulBones = 0;
	G2Time_G2_ProcessGeneratedSurfaceBolts = 0;
	G2Time_ProcessModelBoltSurfaces = 0;
	G2Time_G2_ConstructGhoulSkeleton = 0;
	G2Time_RB_SurfaceGhoul = 0;
	G2Time_G2_SetupModelPointers = 0;
	G2Time_PreciseFrame = 0;
	G2PerformanceCounter_G2_TransformGhoulBones = 0;
}

#ifndef DEDICATED
void G2Time_ReportTimers(void)
{
	ri.Printf(PRINT_ALL, "\n---------------------------------\nRenderSurfaces: %i\nR_AddGhoulSurfaces: %i\nG2_TransformGhoulBones: %i\nG2_ProcessGeneratedSurfaceBolts: %i\nProcessModelBoltSurfaces: %i\nG2_ConstructGhoulSkeleton: %i\nRB_SurfaceGhoul: %i\nG2_SetupModelPointers: %i\n\nPrecise frame time: %i\nTransformGhoulBones calls: %i\n---------------------------------\n\n",
		G2Time_RenderSurfaces,
		G2Time_R_AddGHOULSurfaces,
		G2Time_G2_TransformGhoulBones,
		G2Time_G2_ProcessGeneratedSurfaceBolts,
		G2Time_ProcessModelBoltSurfaces,
		G2Time_G2_ConstructGhoulSkeleton,
		G2Time_RB_SurfaceGhoul,
		G2Time_G2_SetupModelPointers,
		G2Time_PreciseFrame,
		G2PerformanceCounter_G2_TransformGhoulBones
	);
}
#else
void G2Time_ReportTimers(void)
{
	Com_Printf("\n---------------------------------\nRenderSurfaces: %i\nR_AddGhoulSurfaces: %i\nG2_TransformGhoulBones: %i\nG2_ProcessGeneratedSurfaceBolts: %i\nProcessModelBoltSurfaces: %i\nG2_ConstructGhoulSkeleton: %i\nRB_SurfaceGhoul: %i\nG2_SetupModelPointers: %i\n\nPrecise frame time: %i\nTransformGhoulBones calls: %i\n---------------------------------\n\n",
		G2Time_RenderSurfaces,
		G2Time_R_AddGHOULSurfaces,
		G2Time_G2_TransformGhoulBones,
		G2Time_G2_ProcessGeneratedSurfaceBolts,
		G2Time_ProcessModelBoltSurfaces,
		G2Time_G2_ConstructGhoulSkeleton,
		G2Time_RB_SurfaceGhoul,
		G2Time_G2_SetupModelPointers,
		G2Time_PreciseFrame,
		G2PerformanceCounter_G2_TransformGhoulBones
	);
}
#endif
#endif

//rww - RAGDOLL_BEGIN
#ifdef __linux__
#include <math.h>
#else
#include <cfloat>
#endif

//rww - RAGDOLL_END

bool HackadelicOnClient = false; // means this is a render traversal

qboolean G2_SetupModelPointers(CGhoul2Info* ghlInfo);
qboolean G2_SetupModelPointers(CGhoul2Info_v& ghoul2);

extern cvar_t* r_Ghoul2AnimSmooth;
#endif
extern cvar_t* r_Ghoul2UnSqashAfterSmooth;

#ifdef SP_GAME
bool HackadelicOnClient = false; // means this is a render traversal

// I hate doing this, but this is the simplest way to get this into the routines it needs to be
mdxaBone_t worldMatrix;
mdxaBone_t worldMatrixInv;
#ifdef _G2_GORE
qhandle_t goreShader = -1;
#endif
#else
#if 0
static inline int G2_Find_Bone_ByNum(const model_t* mod, boneInfo_v& blist, const int boneNum)
{
	size_t i = 0;

	while (i < blist.size())
	{
		if (blist[i].boneNumber == boneNum)
		{
			return i;
		}
		i++;
	}

	return -1;
}
#endif
#endif

constexpr static mdxaBone_t identityMatrix =
{
	{
		{ 0.0f, -1.0f, 0.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f, 0.0f }
	}
};

#ifndef SP_GAME
// I hate doing this, but this is the simplest way to get this into the routines it needs to be
mdxaBone_t worldMatrix;
mdxaBone_t worldMatrixInv;
#ifdef _G2_GORE
qhandle_t goreShader = -1;
#endif

class CConstructBoneList
{
public:
	int surfaceNum;
	int* boneUsedList;
	surfaceInfo_v& rootSList;
	model_t* currentModel;
	boneInfo_v& boneList;

	CConstructBoneList(
		const int initsurfaceNum,
		int* initboneUsedList,
		surfaceInfo_v& initrootSList,
		model_t* initcurrentModel,
		boneInfo_v& initboneList) :

		surfaceNum(initsurfaceNum),
		boneUsedList(initboneUsedList),
		rootSList(initrootSList),
		currentModel(initcurrentModel),
		boneList(initboneList)
	{}
};
#endif

struct SBoneCalc
{
	int newFrame;
	int currentFrame;
	float backlerp;
	float blendFrame;
	int blendOldFrame;
	bool blendMode;
	float blendLerp;
};

#ifdef SP_GAME
/*
g2_fastBones: bone pose reuse (from NicJK Unlimited, ported)

G2_TransformBone is a pure function of: the bone's incoming SBoneCalc (the root's is reset by
G2_TransformGhoulBones, every other bone's is its parent's outgoing one), the parent's final matrix
(the root uses the cache's rootMatrix), the first bone-list entry for the bone (boneNumber up to
boneBlendStart, and newMatrix), the evaluation time, the animation file,, HackadelicOnClient and (SP) the
r_Ghoul2NoBlend / r_Ghoul2NoLerp / r_Ghoul2UnSqash cvars (a change drops every stored pose). Its one side effect is G2_TimingModel clamping or clearing
fields of the entry.

So every evaluated bone stores those inputs (its "key") next to its outputs, and a version number
that changes whenever its outputs change bitwise. When the bone is asked for again and every input
is bit-identical (the parent's version included), the stored outputs are exactly what the original
code would compute again, and they are reused. A bone whose evaluation changed its entry stores no
key. All comparisons are bitwise (memcmp / integer), never float compares. g2_fastBonesVerify
computes the reusable poses anyway and compares them bit by bit.
*/
#define G2_KEY_ENTRY_BYTES	(static_cast<int>(offsetof(boneInfo_t, boneBlendStart) + sizeof(int)))	// boneNumber .. boneBlendStart

class CTransformBone
{
public:
#else
/*
g2_fastBones: bone pose reuse (from NicJK Unlimited, ported)

G2_TransformBone is a pure function of: the bone's incoming SBoneCalc (the root's is reset by
G2_TransformGhoulBones, every other bone's is its parent's outgoing one), the parent's final matrix
(the root uses the cache's rootMatrix), the first bone-list entry for the bone (boneNumber up to
boneBlendStart, and newMatrix), the evaluation time, the animation file, and HackadelicOnClient. Its one side effect is G2_TimingModel clamping or clearing
fields of the entry.

So every evaluated bone stores those inputs (its "key") next to its outputs, and a version number
that changes whenever its outputs change bitwise. When the bone is asked for again and every input
is bit-identical (the parent's version included), the stored outputs are exactly what the original
code would compute again, and they are reused. A bone whose evaluation changed its entry stores no
key. All comparisons are bitwise (memcmp / integer), never float compares. g2_fastBonesVerify
computes the reusable poses anyway and compares them bit by bit.
*/
#define G2_KEY_ENTRY_BYTES	(static_cast<int>(offsetof(boneInfo_t, lastTime)))	// boneNumber .. boneBlendStart

class CTransformBone
{
public:
	int touch; // for minimal recalculation
#endif
	//rww - RAGDOLL_BEGIN
	int touchRender;
	//rww - RAGDOLL_END

	mdxaBone_t boneMatrix; //final matrix
	int parent; // only set once
#ifdef SP_GAME
	int touch; // for minimal recalculation
#endif

	// g2_fastBones (see above). mFinalBones is allocated zeroed by R_Malloc without running this
	// constructor: all zero is a valid start (nothing stored yet).
	unsigned int outVer;		// changes when boneMatrix / outCalc change bitwise
	bool outValid;				// boneMatrix / outCalc hold a pose made under g2_fastBones
	bool keyValid;				// the key below describes the inputs of that pose
	bool keyHasEntry;
	bool keyHackadelic;
	unsigned int keyParentVer;
	int keyTime;
	SBoneCalc outCalc;			// outgoing SBoneCalc of that pose
	SBoneCalc keyInCalc;		// incoming SBoneCalc (root only; others are covered by keyParentVer)
	mdxaBone_t keyRoot;			// rootMatrix (root only)
	unsigned char keyEntry[G2_KEY_ENTRY_BYTES];
	mdxaBone_t keyNewMatrix;

	CTransformBone() : boneMatrix(), parent(0), outCalc(), keyInCalc(), keyRoot(), keyEntry(), keyNewMatrix()
	{
		touch = 0;

		//rww - RAGDOLL_BEGIN
		touchRender = 0;
		//rww - RAGDOLL_END
		outVer = 0;
		outValid = false;
		keyValid = false;
		keyHasEntry = false;
		keyHackadelic = false;
		keyParentVer = 0;
		keyTime = 0;
	}
};

// bitwise compare of two SBoneCalc, field by field (the struct has padding)
static bool G2_SameCalc(const SBoneCalc& a, const SBoneCalc& b)
{
	return a.newFrame == b.newFrame && a.currentFrame == b.currentFrame &&
		!memcmp(&a.backlerp, &b.backlerp, sizeof(float)) && !memcmp(&a.blendFrame, &b.blendFrame, sizeof(float)) &&
		a.blendOldFrame == b.blendOldFrame && a.blendMode == b.blendMode && !memcmp(&a.blendLerp, &b.blendLerp, sizeof(float));
}

static void G2_CopyCalc(SBoneCalc& to, const SBoneCalc& from)
{
	to.newFrame = from.newFrame;
	to.currentFrame = from.currentFrame;
	to.backlerp = from.backlerp;
	to.blendFrame = from.blendFrame;
	to.blendOldFrame = from.blendOldFrame;
	to.blendMode = from.blendMode;
	to.blendLerp = from.blendLerp;
}

cvar_t* g2_fastBones = nullptr;
cvar_t* g2_fastBonesVerify = nullptr;

// counters of the fast path, printed by G2_FastBonesReport (g2fastreport). Bones are posed on the
// render job workers too (r_threads), so they are atomic and only counted while g2_fastBonesVerify is on.
static struct
{
#ifdef SP_GAME
	std::atomic<uint64_t> evals{};			// bones posed (original code) while g2_fastBones was on
	std::atomic<uint64_t> reused{};		// bones whose stored pose was reused
	std::atomic<uint64_t> checks{};		// g2_fastBonesVerify: reusable poses that were computed again and compared
	std::atomic<uint64_t> diffs{};			// ... of which differed (must stay 0)
	std::atomic<uint64_t> diffWords{};		// floats / fields that differed
	std::atomic<uint64_t> surfMade{};		// collision surfaces transformed while g2_fastBones was on
	std::atomic<uint64_t> surfReused{};	// collision surfaces copied from the last identical transform
	std::atomic<uint64_t> surfChecks{};	// g2_fastBonesVerify: reusable surfaces transformed again and compared
	std::atomic<uint64_t> surfDiffs{};		// ... of which differed (must stay 0)
#else
#ifndef DEDICATED
	std::atomic<uint64_t> evals{};			// bones posed (original code) while g2_fastBones was on
	std::atomic<uint64_t> reused{};		// bones whose stored pose was reused
	std::atomic<uint64_t> checks{};		// g2_fastBonesVerify: reusable poses that were computed again and compared
	std::atomic<uint64_t> diffs{};			// ... of which differed (must stay 0)
	std::atomic<uint64_t> diffWords{};		// floats / fields that differed
	std::atomic<uint64_t> surfMade{};		// collision surfaces transformed while g2_fastBones was on
	std::atomic<uint64_t> surfReused{};	// collision surfaces copied from the last identical transform
	std::atomic<uint64_t> surfChecks{};	// g2_fastBonesVerify: reusable surfaces transformed again and compared
	std::atomic<uint64_t> surfDiffs{};		// ... of which differed (must stay 0)
#else
	uint64_t evals;			// bones posed (original code) while g2_fastBones was on
	uint64_t reused;		// bones whose stored pose was reused
	uint64_t checks;		// g2_fastBonesVerify: reusable poses that were computed again and compared
	uint64_t diffs;			// ... of which differed (must stay 0)
	uint64_t diffWords;		// floats / fields that differed
	uint64_t surfMade;		// collision surfaces transformed while g2_fastBones was on
	uint64_t surfReused;	// collision surfaces copied from the last identical transform
	uint64_t surfChecks;	// g2_fastBonesVerify: reusable surfaces transformed again and compared
	uint64_t surfDiffs;		// ... of which differed (must stay 0)
#endif
#endif
} g2Fast;

class CBoneCache;
// kjk Q-0080: mixing two bone matrices value by value shrinks a bone turned far between them (to nothing at
// half a turn), so the hand tag and the blade swing wide of where the bone really points. Mix the turn as a
// normalised quaternion instead, and keep the joint where the plain mix puts it (on its parent).
// result = a * (1 - w) + b * w
static void G2_ArcLerpBone(mdxaBone_t* out, const mdxaBone_t* a, const mdxaBone_t* b, const float w,
	const mdxaHeader_t* header, const int boneIndex)
{
	mdxaBone_t lerped;
	for (int i = 0; i < 3; i++)
	{
		for (int j = 0; j < 4; j++)
		{
			lerped.matrix[i][j] = a->matrix[i][j] * (1.0f - w) + b->matrix[i][j] * w;
		}
	}

	float q[2][4];
	const mdxaBone_t* src[2] = { a, b };
	for (int k = 0; k < 2; k++)
	{
		const float(*m)[4] = src[k]->matrix;
		const float tr = m[0][0] + m[1][1] + m[2][2];
		float* o = q[k];
		if (tr > 0.0f)
		{
			const float s = sqrtf(tr + 1.0f) * 2.0f;
			o[3] = 0.25f * s;
			o[0] = (m[2][1] - m[1][2]) / s;
			o[1] = (m[0][2] - m[2][0]) / s;
			o[2] = (m[1][0] - m[0][1]) / s;
		}
		else if (m[0][0] > m[1][1] && m[0][0] > m[2][2])
		{
			const float s = sqrtf(1.0f + m[0][0] - m[1][1] - m[2][2]) * 2.0f;
			o[3] = (m[2][1] - m[1][2]) / s;
			o[0] = 0.25f * s;
			o[1] = (m[0][1] + m[1][0]) / s;
			o[2] = (m[0][2] + m[2][0]) / s;
		}
		else if (m[1][1] > m[2][2])
		{
			const float s = sqrtf(1.0f + m[1][1] - m[0][0] - m[2][2]) * 2.0f;
			o[3] = (m[0][2] - m[2][0]) / s;
			o[0] = (m[0][1] + m[1][0]) / s;
			o[1] = 0.25f * s;
			o[2] = (m[1][2] + m[2][1]) / s;
		}
		else
		{
			const float s = sqrtf(1.0f + m[2][2] - m[0][0] - m[1][1]) * 2.0f;
			o[3] = (m[1][0] - m[0][1]) / s;
			o[0] = (m[0][2] + m[2][0]) / s;
			o[1] = (m[1][2] + m[2][1]) / s;
			o[2] = 0.25f * s;
		}
	}

	float dot = q[0][0] * q[1][0] + q[0][1] * q[1][1] + q[0][2] * q[1][2] + q[0][3] * q[1][3];
	const float sb = dot < 0.0f ? -1.0f : 1.0f;
	dot *= sb;
	if (dot > 0.9995f || w <= 0.0f || w >= 1.0f)
	{
		*out = lerped; // under ~4 degrees apart the plain mix loses well under 0.1% of the length
		return;
	}

	float r[4];
	float len = 0.0f;
	for (int k = 0; k < 4; k++)
	{
		r[k] = q[0][k] * (1.0f - w) + sb * q[1][k] * w;
		len += r[k] * r[k];
	}
	if (len < 1e-8f)
	{
		*out = lerped;
		return;
	}
	len = 1.0f / sqrtf(len);
	const float x = r[0] * len, y = r[1] * len, z = r[2] * len, qw = r[3] * len;

	const float rot[3][3] = {
		{ 1.0f - 2.0f * (y * y + z * z), 2.0f * (x * y - z * qw), 2.0f * (x * z + y * qw) },
		{ 2.0f * (x * y + z * qw), 1.0f - 2.0f * (x * x + z * z), 2.0f * (y * z - x * qw) },
		{ 2.0f * (x * z - y * qw), 2.0f * (y * z + x * qw), 1.0f - 2.0f * (x * x + y * y) } };

	// the joint, in the base pose, and where the plain mix puts it
	const mdxaSkelOffsets_t* offs = reinterpret_cast<const mdxaSkelOffsets_t*>(reinterpret_cast<const byte*>(header) + sizeof(mdxaHeader_t));
	const mdxaSkel_t* sk = reinterpret_cast<const mdxaSkel_t*>(reinterpret_cast<const byte*>(header) + sizeof(mdxaHeader_t) + offs->offsets[boneIndex]);
	const float p[3] = { sk->BasePoseMat.matrix[0][3], sk->BasePoseMat.matrix[1][3], sk->BasePoseMat.matrix[2][3] };

	for (int i = 0; i < 3; i++)
	{
		const float joint = lerped.matrix[i][0] * p[0] + lerped.matrix[i][1] * p[1] + lerped.matrix[i][2] * p[2] + lerped.matrix[i][3];
		out->matrix[i][0] = rot[i][0];
		out->matrix[i][1] = rot[i][1];
		out->matrix[i][2] = rot[i][2];
		out->matrix[i][3] = joint - (rot[i][0] * p[0] + rot[i][1] * p[1] + rot[i][2] * p[2]);
	}
}

#ifdef SP_GAME
void G2_TransformBone(int index, const CBoneCache& cb);
void G2_TransformBoneIndex(int index, const CBoneCache& cb, int boneListIndex);

// (DH 2026-12-01) foot IK: a number the game gave a bone (BONE_FOOT_IK in code/game/ghoul2_shared.h; MP never sets it)
static constexpr int G2_FOOT_IK_FLAG = 0x20000;

class CBoneCache
{
	// (DH 2026-12-01) foot IK. The game gives numbers with G2API_SetBoneAnglesMatrix and BONE_FOOT_IK (0x20000):
	//   pelvis          matrix[2][3] = a shift along the model's up, in model units
	//   ltalus / rtalus matrix[0..2][3] = that leg's target: with matrix[2][0] = 1 an offset from where the animation
	//                   has the ankle, with 0 a place in model space
	//   matrix[0][0] = weight 0..1, matrix[1][0] = the game time it was set (older than 300 ms: not used)
	// The pelvis is shifted when it is evaluated - everything hangs on it. A leg (hip lfemurYZ / rfemurYZ, knee l/rtibia,
	// ankle l/rtalus) is solved when its hip is evaluated: knee and ankle are evaluated as the animation has them, hip
	// and knee are turned so that the ankle reaches the target (the knee stays on its side; out of reach the leg
	// reaches towards it), the ankle gets the turn back so the foot keeps its angle. No number: as before.
	int mFootIkBone[2][3] = { { -1, -1, -1 },{ -1, -1, -1 } };
	int mFootIkPelvis = -1;
	float mFootIkBase[2][3][3] = {};
	int mFootIkTouch[2] = { -1, -1 };
	float mFootIkKneeTurn[2][3][3] = {};
	float mFootIkKneePivot[2][3] = {};
	float mFootIkAnkleTurn[2][3][3] = {};
	float mFootIkAnklePivot[2][3] = {};
	// the lean (DH 2026-12-02): with the pelvis' number matrix[0][2] = degrees the pelvis rolls (the left hip up; the
	// spine - lower_lumbar - takes it back), matrix[1][2] = degrees he leans forward, matrix[2][2] = degrees he leans
	// to his right. The pelvis is turned round its joint; a leg's ankle target and the foot's angle are those of the
	// pose without the lean.
	int mFootIkLumbar = -1;
	float mFootIkPelvisBase[3] = {};
	float mFootIkLumbarBase[3] = {};
	int mFootIkLeanTouch = -1;
	float mFootIkLean[3][3] = {};
	float mFootIkLeanPivot[3] = {};
	float mFootIkHipRoll = 0.0f;
	float mFootIkToeBase[2][3] = {}; // base pose: the ankle bone's own long axis (where the foot points)

	void FootIkInit()
	{
		static const char* const names[2][3] = { { "lfemurYZ", "ltibia", "ltalus" },{ "rfemurYZ", "rtibia", "rtalus" } };
		const mdxaSkelOffsets_t* offs = reinterpret_cast<const mdxaSkelOffsets_t*>(reinterpret_cast<const byte*>(header) + sizeof(mdxaHeader_t));
		mFootIkPelvis = -1;
		mFootIkLumbar = -1;
		for (int i = 0; i < header->numBones; i++)
		{
			const mdxaSkel_t* sk = reinterpret_cast<const mdxaSkel_t*>(reinterpret_cast<const byte*>(header) + sizeof(mdxaHeader_t) + offs->offsets[i]);
			if (mFootIkPelvis < 0 && !Q_stricmp(sk->name, "pelvis"))
			{
				mFootIkPelvis = i;
				for (int k = 0; k < 3; k++)
				{
					mFootIkPelvisBase[k] = sk->BasePoseMat.matrix[k][3];
				}
			}
			else if (mFootIkLumbar < 0 && !Q_stricmp(sk->name, "lower_lumbar"))
			{
				mFootIkLumbar = i;
				for (int k = 0; k < 3; k++)
				{
					mFootIkLumbarBase[k] = sk->BasePoseMat.matrix[k][3];
				}
			}
		}
		if (mFootIkLumbar >= 0 && (mFootIkPelvis < 0 || mFinalBones[mFootIkLumbar].parent != mFootIkPelvis))
		{
			mFootIkLumbar = -1; // only a spine that hangs on the pelvis
		}
		for (int leg = 0; leg < 2; leg++)
		{
			for (int j = 0; j < 3; j++)
			{
				mFootIkBone[leg][j] = -1;
				for (int i = 0; i < header->numBones; i++)
				{
					const mdxaSkel_t* sk = reinterpret_cast<const mdxaSkel_t*>(reinterpret_cast<const byte*>(header) + sizeof(mdxaHeader_t) + offs->offsets[i]);
					if (!Q_stricmp(sk->name, names[leg][j]))
					{
						mFootIkBone[leg][j] = i;
						for (int k = 0; k < 3; k++)
						{
							mFootIkBase[leg][j][k] = sk->BasePoseMat.matrix[k][3];
						}
						break;
					}
				}
			}
			// where the foot points: the ankle bone's own long axis in the base pose. (The skeleton has no toe bone. Raven's
			// bones run along their own x to their child - the shin's first base column is the way to the ankle - and the
			// ankle's first base column runs forward and down along the foot.)
			mFootIkToeBase[leg][0] = mFootIkToeBase[leg][1] = mFootIkToeBase[leg][2] = 0.0f;
			if (mFootIkBone[leg][2] >= 0)
			{
				const mdxaSkel_t* sk = reinterpret_cast<const mdxaSkel_t*>(reinterpret_cast<const byte*>(header) + sizeof(mdxaHeader_t) + offs->offsets[mFootIkBone[leg][2]]);
				const float along[3] = { sk->BasePoseMat.matrix[0][0], sk->BasePoseMat.matrix[1][0], sk->BasePoseMat.matrix[2][0] };
				const float lalong = sqrtf(along[0] * along[0] + along[1] * along[1] + along[2] * along[2]);
				if (lalong >= 0.001f)
				{
					for (int k = 0; k < 3; k++)
					{
						mFootIkToeBase[leg][k] = along[k] / lalong;
					}
				}
			}
			// only a plain chain hip -> knee -> ankle
			if (mFootIkBone[leg][0] < 0 || mFootIkBone[leg][1] < 0 || mFootIkBone[leg][2] < 0
				|| mFinalBones[mFootIkBone[leg][1]].parent != mFootIkBone[leg][0] || mFinalBones[mFootIkBone[leg][2]].parent != mFootIkBone[leg][1])
			{
				mFootIkBone[leg][0] = mFootIkBone[leg][1] = mFootIkBone[leg][2] = -1;
			}
		}
	}

	static void FootIkPoint(const mdxaBone_t& m, const float* p, float* out)
	{
		for (int i = 0; i < 3; i++)
		{
			out[i] = m.matrix[i][0] * p[0] + m.matrix[i][1] * p[1] + m.matrix[i][2] * p[2] + m.matrix[i][3];
		}
	}

	// the turn that takes the unit vector a to the unit vector b
	static void FootIkTurn(const float* a, const float* b, float r[3][3])
	{
		float ax[3] = { a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0] };
		const float s = sqrtf(ax[0] * ax[0] + ax[1] * ax[1] + ax[2] * ax[2]);
		const float c = a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
		for (int i = 0; i < 3; i++)
		{
			for (int j = 0; j < 3; j++)
			{
				r[i][j] = i == j ? 1.0f : 0.0f;
			}
		}
		if (s < 1e-6f)
		{
			return;
		}
		ax[0] /= s;
		ax[1] /= s;
		ax[2] /= s;
		const float k[3][3] = { { 0.0f, -ax[2], ax[1] },{ ax[2], 0.0f, -ax[0] },{ -ax[1], ax[0], 0.0f } };
		for (int i = 0; i < 3; i++)
		{
			for (int j = 0; j < 3; j++)
			{
				r[i][j] = (i == j ? c : 0.0f) + s * k[i][j] + (1.0f - c) * ax[i] * ax[j];
			}
		}
	}

	// a bone matrix turned by r round the point p
	static void FootIkTurnBone(mdxaBone_t& m, const float r[3][3], const float* p)
	{
		const mdxaBone_t o = m;
		for (int i = 0; i < 3; i++)
		{
			for (int j = 0; j < 3; j++)
			{
				m.matrix[i][j] = r[i][0] * o.matrix[0][j] + r[i][1] * o.matrix[1][j] + r[i][2] * o.matrix[2][j];
			}
			m.matrix[i][3] = r[i][0] * (o.matrix[0][3] - p[0]) + r[i][1] * (o.matrix[1][3] - p[1]) + r[i][2] * (o.matrix[2][3] - p[2]) + p[i];
		}
	}

	// the number the game gave this bone, when it is fresh
	const boneInfo_t* FootIkGiven(const int bone, float* weight) const
	{
		if (bone < 0 || !rootBoneList)
		{
			return nullptr;
		}
		const int bi = G2_Find_Bone_In_List(*rootBoneList, bone);
		if (bi < 0)
		{
			return nullptr;
		}
		const boneInfo_t& b = (*rootBoneList)[bi];
		if (!(b.flags & G2_FOOT_IK_FLAG))
		{
			return nullptr;
		}
		const float w = b.matrix.matrix[0][0];
		if (!(w > 0.001f) || fabsf(static_cast<float>(incomingTime) - b.matrix.matrix[1][0]) > 300.0f)
		{
			return nullptr;
		}
		*weight = w > 1.0f ? 1.0f : w;
		return &b;
	}

	// (2026-12-04) a bone the foot IK changed after it was evaluated: its children must not reuse a pose made on
	// the unchanged one, and the bone itself must not reuse its changed matrix as if it were the animation's (g2_fastBones).
	// Without this the knee and ankle - evaluated again after the hip turned - got their poses from before the turn: the
	// shin no longer sat on the thigh and the leg's skin stretched (a foot raised on a step, standing across stairs).
	void FootIkMoved(const int index)
	{
		mFinalBones[index].outVer++;
		mFinalBones[index].keyValid = false;
	}

	void FootIk(const int leg)
	{
		mFootIkTouch[leg] = -1;
		float weight = 0.0f;
		const boneInfo_t* given = FootIkGiven(mFootIkBone[leg][2], &weight);
		if (!given)
		{
			return;
		}
		const float target[3] = { given->matrix.matrix[0][3], given->matrix.matrix[1][3], given->matrix.matrix[2][3] };
		const bool from_animation = given->matrix.matrix[2][0] > 0.5f;
		const int hip = mFootIkBone[leg][0], knee = mFootIkBone[leg][1], ankle = mFootIkBone[leg][2];
		EvalLow(knee); // the leg as the animation has it
		EvalLow(ankle);
		float h[3], k[3], a[3];
		FootIkPoint(mFinalBones[hip].boneMatrix, mFootIkBase[leg][0], h);
		FootIkPoint(mFinalBones[knee].boneMatrix, mFootIkBase[leg][1], k);
		FootIkPoint(mFinalBones[ankle].boneMatrix, mFootIkBase[leg][2], a);
		mFinalBones[knee].touch = 0; // evaluated again on the turned hip
		mFinalBones[ankle].touch = 0;
		// the animation's ankle before the pelvis' lean: the lean does not carry a foot away
		float a0[3] = { a[0], a[1], a[2] };
		const bool lean = mFootIkLeanTouch == mCurrentTouch;
		if (lean)
		{
			for (int i = 0; i < 3; i++)
			{
				a0[i] = mFootIkLeanPivot[i] + mFootIkLean[0][i] * (a[0] - mFootIkLeanPivot[0]) + mFootIkLean[1][i] * (a[1] - mFootIkLeanPivot[1])
					+ mFootIkLean[2][i] * (a[2] - mFootIkLeanPivot[2]);
			}
		}
		float t[3], hk[3], ka[3], d[3];
		for (int i = 0; i < 3; i++)
		{
			t[i] = from_animation ? a0[i] + weight * target[i] : a[i] + weight * (target[i] - a[i]);
			hk[i] = k[i] - h[i];
			ka[i] = a[i] - k[i];
			d[i] = t[i] - h[i];
		}
		const float la = sqrtf(hk[0] * hk[0] + hk[1] * hk[1] + hk[2] * hk[2]);
		const float lb = sqrtf(ka[0] * ka[0] + ka[1] * ka[1] + ka[2] * ka[2]);
		float dl = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
		if (!(la >= 1.0f) || !(lb >= 1.0f) || !(dl >= 0.001f))
		{
			return;
		}
		const float dmax = la + lb - 0.25f, dmin = fabsf(la - lb) + 0.25f;
		const float dc = dl > dmax ? dmax : dl < dmin ? dmin : dl;
		float u[3] = { d[0] / dl, d[1] / dl, d[2] / dl };
		for (int i = 0; i < 3; i++)
		{
			t[i] = h[i] + u[i] * dc; // out of reach: as far as the leg goes towards it
		}
		// the knee's side. As animated: the part of hip -> knee square to hip -> target. A leg that is all but straight
		// has next to none of it, and what a wide stance leaves of it points out to the side: a foot raised onto a high
		// step folded the knee out sideways (DH: "das Knie knickt nach links weg, statt nach oben wie bei einem normalen
		// Menschen"). So the more the leg is shortened against the animation, and the less the animation bends it by
		// itself, the more the knee goes where the figure faces (model +x, square to hip -> target): forward and up,
		// as a man lifts his knee onto a step.
		// (The animation's side is measured on the animation's own leg - hip -> ankle as animated - and turned back with
		// the pelvis' lean; only then it is made square to hip -> target. Measured against hip -> target a leg that
		// merely hangs on a pelvis rolled by 8 degrees had its knee 2 units "out to the side", under a pelvis leaning
		// forward 1.8 units "behind": the straight leg he stands on bowed sideways, up a slope a knee went backwards -
		// DH: "eventuell geht das Knie auch in die falsche Richtung".)
		float side[3] = { hk[0], hk[1], hk[2] };
		const float leg_line[3] = { a[0] - h[0], a[1] - h[1], a[2] - h[2] };
		const float lline_sq = leg_line[0] * leg_line[0] + leg_line[1] * leg_line[1] + leg_line[2] * leg_line[2];
		if (lline_sq >= 0.0001f)
		{
			const float on_line = (hk[0] * leg_line[0] + hk[1] * leg_line[1] + hk[2] * leg_line[2]) / lline_sq;
			for (int i = 0; i < 3; i++)
			{
				side[i] = hk[i] - on_line * leg_line[i];
			}
		}
		const float bend = sqrtf(side[0] * side[0] + side[1] * side[1] + side[2] * side[2]); // the knee off its own leg's line
		if (lean)
		{
			const float tilted[3] = { side[0], side[1], side[2] };
			for (int i = 0; i < 3; i++)
			{
				side[i] = mFootIkLean[0][i] * tilted[0] + mFootIkLean[1][i] * tilted[1] + mFootIkLean[2][i] * tilted[2];
			}
		}
		const float along = side[0] * u[0] + side[1] * u[1] + side[2] * u[2];
		float v[3] = { side[0] - along * u[0], side[1] - along * u[1], side[2] - along * u[2] };
		const float lv = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
		// "Forward" is where the FOOT points (DH: "das Knie muss dem Fuss folgen ... es muss immer in Richtung des Fusses
		// zeigen") - in a stand the feet are turned out by up to 40 degrees, and a knee straight ahead over such a foot
		// is a twisted leg. The ankle bone's long axis as the animation has it (the base pose's axis turned with the
		// bone), the pelvis' lean turned back, laid flat; never more than about 60 degrees off the model's forward.
		float toe[3] = { 0.0f, 0.0f, 0.0f };
		for (int i = 0; i < 3; i++)
		{
			toe[i] = mFinalBones[ankle].boneMatrix.matrix[i][0] * mFootIkToeBase[leg][0] + mFinalBones[ankle].boneMatrix.matrix[i][1] * mFootIkToeBase[leg][1]
				+ mFinalBones[ankle].boneMatrix.matrix[i][2] * mFootIkToeBase[leg][2];
		}
		if (lean)
		{
			const float tilted[3] = { toe[0], toe[1], toe[2] };
			for (int i = 0; i < 3; i++)
			{
				toe[i] = mFootIkLean[0][i] * tilted[0] + mFootIkLean[1][i] * tilted[1] + mFootIkLean[2][i] * tilted[2];
			}
		}
		// (Trusted only while the foot lies about flat and does not point backwards. In a gait it does both: at the
		// push-off the toes point down, kicked up behind in a run they point backwards - laid flat such a foot "points"
		// anywhere. Then: the model's forward.)
		toe[2] = 0.0f;
		const float ltoe = sqrtf(toe[0] * toe[0] + toe[1] * toe[1]);
		float trust = (ltoe - 0.3f) / 0.3f;
		trust = trust < 0.0f ? 0.0f : trust > 1.0f ? 1.0f : trust;
		if (ltoe >= 0.001f)
		{
			toe[0] /= ltoe;
			toe[1] /= ltoe;
			const float ahead = toe[0] / 0.5f; // 60 degrees off the model's forward and more: less and less
			trust *= ahead < 0.0f ? 0.0f : ahead > 1.0f ? 1.0f : ahead;
		}
		toe[0] = 1.0f + (toe[0] - 1.0f) * trust;
		toe[1] *= trust;
		const float lflat = sqrtf(toe[0] * toe[0] + toe[1] * toe[1]);
		if (lflat >= 0.001f)
		{
			toe[0] /= lflat;
			toe[1] /= lflat;
		}
		else
		{
			toe[0] = 1.0f;
			toe[1] = 0.0f;
		}
		const float toe_along = toe[0] * u[0] + toe[1] * u[1];
		const float front[3] = { toe[0] - toe_along * u[0], toe[1] - toe_along * u[1], -toe_along * u[2] };
		const float lfront = sqrtf(front[0] * front[0] + front[1] * front[1] + front[2] * front[2]);
		const bool has_own = lv >= 0.01f, has_front = lfront >= 0.05f;
		if (!has_own && !has_front)
		{
			return; // no side to bend to
		}
		// How much the animation's own side counts: by how clear the animation's bend is, and by that alone - under half
		// a unit off its own leg's line none of it, from 2 units all of it. A leg the animation bends (every leg of a
		// gait) keeps the animation's knee, however far its ankle is raised. (Up to step 10 the foot's "forward" took
		// over the more the IK shortened a leg - on stairs, of all places, where a gait's foot points anywhere: "beim
		// hoch und runterlaufen knicken die knie wieder weg", DH.)
		const float animated = sqrtf((a[0] - h[0]) * (a[0] - h[0]) + (a[1] - h[1]) * (a[1] - h[1]) + (a[2] - h[2]) * (a[2] - h[2]));
		float own = (bend - 0.5f) / 1.5f;
		own = own < 0.0f ? 0.0f : own > 1.0f ? 1.0f : own;
		if (!has_front)
		{
			own = 1.0f; // the leg points straight ahead (a kick): nothing "forward" square to it
		}
		else if (!has_own)
		{
			own = 0.0f;
		}
		for (int i = 0; i < 3; i++)
		{
			v[i] = (has_own ? v[i] / lv : 0.0f) * own + (has_front ? front[i] / lfront : 0.0f) * (1.0f - own);
		}
		float lside = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
		if (!(lside >= 0.05f))
		{
			// (the two cancel each other: the animation's knee points backwards)
			if (!has_front)
			{
				return;
			}
			v[0] = front[0];
			v[1] = front[1];
			v[2] = front[2];
			lside = lfront;
		}
		v[0] /= lside;
		v[1] /= lside;
		v[2] /= lside;
		{
			// (the game asks for a line per solved leg: cg_footIKDebug)
			float pelvis_weight = 0.0f;
			const boneInfo_t* pelvis_given = FootIkGiven(mFootIkPelvis, &pelvis_weight);
			if (pelvis_given && pelvis_given->matrix.matrix[0][1] > 0.5f)
			{
				Com_Printf("KNIE leg %d bend %.2f short %.2f own %.2f pole %.2f %.2f %.2f toe %.2f %.2f\n", leg, bend, animated - dc, own, v[0], v[1], v[2], toe[0], toe[1]);
			}
		}
		float ca = (la * la + dc * dc - lb * lb) / (2.0f * la * dc);
		ca = ca > 1.0f ? 1.0f : ca < -1.0f ? -1.0f : ca;
		const float sa = sqrtf(1.0f - ca * ca);
		float k2[3], from[3], to[3];
		for (int i = 0; i < 3; i++)
		{
			k2[i] = h[i] + la * (ca * u[i] + sa * v[i]);
			from[i] = hk[i] / la;
			to[i] = (k2[i] - h[i]) / la;
		}
		float r1[3][3];
		FootIkTurn(from, to, r1);
		// the knee: from where the hip's turn takes the ankle to the target
		float a1[3];
		for (int i = 0; i < 3; i++)
		{
			a1[i] = h[i] + r1[i][0] * (a[0] - h[0]) + r1[i][1] * (a[1] - h[1]) + r1[i][2] * (a[2] - h[2]);
			from[i] = a1[i] - k2[i];
			to[i] = t[i] - k2[i];
		}
		const float lf = sqrtf(from[0] * from[0] + from[1] * from[1] + from[2] * from[2]);
		const float lt = sqrtf(to[0] * to[0] + to[1] * to[1] + to[2] * to[2]);
		if (!(lf >= 0.001f) || !(lt >= 0.001f))
		{
			return;
		}
		for (int i = 0; i < 3; i++)
		{
			from[i] /= lf;
			to[i] /= lt;
		}
		FootIkTurnBone(mFinalBones[hip].boneMatrix, r1, h);
		FootIkMoved(hip);
		FootIkTurn(from, to, mFootIkKneeTurn[leg]);
		// the ankle: both turns back, round the target, so the foot keeps the animation's angle
		float r21[3][3];
		for (int i = 0; i < 3; i++)
		{
			for (int j = 0; j < 3; j++)
			{
				r21[i][j] = mFootIkKneeTurn[leg][i][0] * r1[0][j] + mFootIkKneeTurn[leg][i][1] * r1[1][j] + mFootIkKneeTurn[leg][i][2] * r1[2][j];
			}
		}
		for (int i = 0; i < 3; i++)
		{
			for (int j = 0; j < 3; j++)
			{
				mFootIkAnkleTurn[leg][i][j] = r21[j][i];
			}
			mFootIkKneePivot[leg][i] = k2[i];
			mFootIkAnklePivot[leg][i] = t[i];
		}
		if (lean)
		{
			// ... and the lean's turn back too: the foot's angle is the animation's
			float both[3][3];
			for (int i = 0; i < 3; i++)
			{
				for (int j = 0; j < 3; j++)
				{
					both[i][j] = mFootIkLean[0][i] * mFootIkAnkleTurn[leg][0][j] + mFootIkLean[1][i] * mFootIkAnkleTurn[leg][1][j] + mFootIkLean[2][i] * mFootIkAnkleTurn[leg][2][j];
				}
			}
			memcpy(mFootIkAnkleTurn[leg], both, sizeof(both));
		}
		// the foot along its ground: matrix[0..2][1] is the ground's normal in model space ((0, 0, 1) or nothing:
		// flat) - the foot is turned from "up" to it, round the ankle, after it got its own angle back
		const float nrm[3] = { given->matrix.matrix[0][1], given->matrix.matrix[1][1], given->matrix.matrix[2][1] };
		const float nl = sqrtf(nrm[0] * nrm[0] + nrm[1] * nrm[1] + nrm[2] * nrm[2]);
		if (nl > 0.5f && nl < 1.5f && nrm[2] / nl > 0.7f && nrm[2] / nl < 0.99995f)
		{
			const float up_axis[3] = { 0.0f, 0.0f, 1.0f };
			const float to_axis[3] = { nrm[0] / nl, nrm[1] / nl, nrm[2] / nl };
			float tilt[3][3], both[3][3];
			FootIkTurn(up_axis, to_axis, tilt);
			for (int i = 0; i < 3; i++)
			{
				for (int j = 0; j < 3; j++)
				{
					both[i][j] = tilt[i][0] * mFootIkAnkleTurn[leg][0][j] + tilt[i][1] * mFootIkAnkleTurn[leg][1][j] + tilt[i][2] * mFootIkAnkleTurn[leg][2][j];
				}
			}
			memcpy(mFootIkAnkleTurn[leg], both, sizeof(both));
		}
		mFootIkTouch[leg] = mCurrentTouch;
	}

	// after a bone is evaluated: the pelvis takes its shift, a leg's hip runs the IK, its knee and ankle put on their turns
	void FootIkAfter(const int index)
	{
		if (index == mFootIkPelvis)
		{
			mFootIkLeanTouch = -1;
			float weight = 0.0f;
			const boneInfo_t* given = FootIkGiven(mFootIkPelvis, &weight);
			if (given && fabsf(given->matrix.matrix[2][3]) < 64.0f)
			{
				mFinalBones[index].boneMatrix.matrix[2][3] += weight * given->matrix.matrix[2][3];
				FootIkMoved(index);
				// the lean: the pelvis round its joint - round "forward" (model x: the left side up, the top to the right)
				// by the hip roll and the lean to his right, round "left" (model y: the top forward) by the lean forward
				const float hip_roll = weight * given->matrix.matrix[0][2], forward = weight * given->matrix.matrix[1][2], side = weight * given->matrix.matrix[2][2];
				if ((fabsf(hip_roll) > 0.01f || fabsf(forward) > 0.01f || fabsf(side) > 0.01f)
					&& fabsf(hip_roll) < 30.0f && fabsf(forward) < 30.0f && fabsf(side) < 30.0f)
				{
					const float rx = (hip_roll + side) * 0.01745329f, ry = forward * 0.01745329f;
					const float cx = cosf(rx), sx = sinf(rx), cy = cosf(ry), sy = sinf(ry);
					const float round_x[3][3] = { { 1.0f, 0.0f, 0.0f },{ 0.0f, cx, -sx },{ 0.0f, sx, cx } };
					const float round_y[3][3] = { { cy, 0.0f, sy },{ 0.0f, 1.0f, 0.0f },{ -sy, 0.0f, cy } };
					for (int i = 0; i < 3; i++)
					{
						for (int j = 0; j < 3; j++)
						{
							mFootIkLean[i][j] = round_x[i][0] * round_y[0][j] + round_x[i][1] * round_y[1][j] + round_x[i][2] * round_y[2][j];
						}
					}
					FootIkPoint(mFinalBones[index].boneMatrix, mFootIkPelvisBase, mFootIkLeanPivot);
					FootIkTurnBone(mFinalBones[index].boneMatrix, mFootIkLean, mFootIkLeanPivot);
					mFootIkHipRoll = hip_roll * 0.01745329f;
					mFootIkLeanTouch = mCurrentTouch;
				}
			}
			return;
		}
		if (index == mFootIkLumbar && mFootIkLumbar >= 0)
		{
			// the spine takes the pelvis' roll back: he stays upright over a tilted pelvis
			if (mFootIkLeanTouch == mCurrentTouch && fabsf(mFootIkHipRoll) > 0.0001f)
			{
				const float c = cosf(-mFootIkHipRoll), sn = sinf(-mFootIkHipRoll);
				const float back[3][3] = { { 1.0f, 0.0f, 0.0f },{ 0.0f, c, -sn },{ 0.0f, sn, c } };
				float joint[3];
				FootIkPoint(mFinalBones[index].boneMatrix, mFootIkLumbarBase, joint);
				FootIkTurnBone(mFinalBones[index].boneMatrix, back, joint);
				FootIkMoved(index);
			}
			return;
		}
		for (int leg = 0; leg < 2; leg++)
		{
			if (mFootIkBone[leg][0] < 0)
			{
				continue;
			}
			if (index == mFootIkBone[leg][0])
			{
				FootIk(leg);
			}
			else if (index == mFootIkBone[leg][1] && mFootIkTouch[leg] == mCurrentTouch)
			{
				FootIkTurnBone(mFinalBones[index].boneMatrix, mFootIkKneeTurn[leg], mFootIkKneePivot[leg]);
				FootIkMoved(index);
			}
			else if (index == mFootIkBone[leg][2] && mFootIkTouch[leg] == mCurrentTouch)
			{
				FootIkTurnBone(mFinalBones[index].boneMatrix, mFootIkAnkleTurn[leg], mFootIkAnklePivot[leg]);
				FootIkMoved(index);
			}
		}
	}

	void EvalLow(const int index)
	{
		assert(index >= 0 && index < mNumBones);
#else
void G2_TransformBone(int index, CBoneCache& cb);
void G2_TransformBoneIndex(int index, CBoneCache& cb, int boneListIndex);

#ifndef DEDICATED
// (DH 2026-12-01) foot IK: a number the game gave a bone (BONE_FOOT_IK in ghoul2/G2.h; the MP cgame sends it through
// G2API_SetBoneIKState with IKS_FOOT_IK, G2_API.cpp)
static constexpr int G2_FOOT_IK_FLAG = 0x20000;

class CBoneCache
{
	// (DH 2026-12-01) foot IK. The game gives numbers with G2API_SetBoneAnglesMatrix and BONE_FOOT_IK (0x20000):
	//   pelvis          matrix[2][3] = a shift along the model's up, in model units
	//   ltalus / rtalus matrix[0..2][3] = that leg's target: with matrix[2][0] = 1 an offset from where the animation
	//                   has the ankle, with 0 a place in model space
	//   matrix[0][0] = weight 0..1, matrix[1][0] = the game time it was set (older than 300 ms: not used)
	// The pelvis is shifted when it is evaluated - everything hangs on it. A leg (hip lfemurYZ / rfemurYZ, knee l/rtibia,
	// ankle l/rtalus) is solved when its hip is evaluated: knee and ankle are evaluated as the animation has them, hip
	// and knee are turned so that the ankle reaches the target (the knee stays on its side; out of reach the leg
	// reaches towards it), the ankle gets the turn back so the foot keeps its angle. No number: as before.
	int mFootIkBone[2][3] = { { -1, -1, -1 },{ -1, -1, -1 } };
	int mFootIkPelvis = -1;
	float mFootIkBase[2][3][3] = {};
	int mFootIkTouch[2] = { -1, -1 };
	float mFootIkKneeTurn[2][3][3] = {};
	float mFootIkKneePivot[2][3] = {};
	float mFootIkAnkleTurn[2][3][3] = {};
	float mFootIkAnklePivot[2][3] = {};
	// the lean (DH 2026-12-02): with the pelvis' number matrix[0][2] = degrees the pelvis rolls (the left hip up; the
	// spine - lower_lumbar - takes it back), matrix[1][2] = degrees he leans forward, matrix[2][2] = degrees he leans
	// to his right. The pelvis is turned round its joint; a leg's ankle target and the foot's angle are those of the
	// pose without the lean.
	int mFootIkLumbar = -1;
	float mFootIkPelvisBase[3] = {};
	float mFootIkLumbarBase[3] = {};
	int mFootIkLeanTouch = -1;
	float mFootIkLean[3][3] = {};
	float mFootIkLeanPivot[3] = {};
	float mFootIkHipRoll = 0.0f;
	float mFootIkToeBase[2][3] = {}; // base pose: the ankle bone's own long axis (where the foot points)

	void FootIkInit()
	{
		static const char* const names[2][3] = { { "lfemurYZ", "ltibia", "ltalus" },{ "rfemurYZ", "rtibia", "rtalus" } };
		const mdxaSkelOffsets_t* offs = reinterpret_cast<const mdxaSkelOffsets_t*>(reinterpret_cast<const byte*>(header) + sizeof(mdxaHeader_t));
		mFootIkPelvis = -1;
		mFootIkLumbar = -1;
		for (int i = 0; i < header->numBones; i++)
		{
			const mdxaSkel_t* sk = reinterpret_cast<const mdxaSkel_t*>(reinterpret_cast<const byte*>(header) + sizeof(mdxaHeader_t) + offs->offsets[i]);
			if (mFootIkPelvis < 0 && !Q_stricmp(sk->name, "pelvis"))
			{
				mFootIkPelvis = i;
				for (int k = 0; k < 3; k++)
				{
					mFootIkPelvisBase[k] = sk->BasePoseMat.matrix[k][3];
				}
			}
			else if (mFootIkLumbar < 0 && !Q_stricmp(sk->name, "lower_lumbar"))
			{
				mFootIkLumbar = i;
				for (int k = 0; k < 3; k++)
				{
					mFootIkLumbarBase[k] = sk->BasePoseMat.matrix[k][3];
				}
			}
		}
		if (mFootIkLumbar >= 0 && (mFootIkPelvis < 0 || mFinalBones[mFootIkLumbar].parent != mFootIkPelvis))
		{
			mFootIkLumbar = -1; // only a spine that hangs on the pelvis
		}
		for (int leg = 0; leg < 2; leg++)
		{
			for (int j = 0; j < 3; j++)
			{
				mFootIkBone[leg][j] = -1;
				for (int i = 0; i < header->numBones; i++)
				{
					const mdxaSkel_t* sk = reinterpret_cast<const mdxaSkel_t*>(reinterpret_cast<const byte*>(header) + sizeof(mdxaHeader_t) + offs->offsets[i]);
					if (!Q_stricmp(sk->name, names[leg][j]))
					{
						mFootIkBone[leg][j] = i;
						for (int k = 0; k < 3; k++)
						{
							mFootIkBase[leg][j][k] = sk->BasePoseMat.matrix[k][3];
						}
						break;
					}
				}
			}
			// where the foot points: the ankle bone's own long axis in the base pose. (The skeleton has no toe bone. Raven's
			// bones run along their own x to their child - the shin's first base column is the way to the ankle - and the
			// ankle's first base column runs forward and down along the foot.)
			mFootIkToeBase[leg][0] = mFootIkToeBase[leg][1] = mFootIkToeBase[leg][2] = 0.0f;
			if (mFootIkBone[leg][2] >= 0)
			{
				const mdxaSkel_t* sk = reinterpret_cast<const mdxaSkel_t*>(reinterpret_cast<const byte*>(header) + sizeof(mdxaHeader_t) + offs->offsets[mFootIkBone[leg][2]]);
				const float along[3] = { sk->BasePoseMat.matrix[0][0], sk->BasePoseMat.matrix[1][0], sk->BasePoseMat.matrix[2][0] };
				const float lalong = sqrtf(along[0] * along[0] + along[1] * along[1] + along[2] * along[2]);
				if (lalong >= 0.001f)
				{
					for (int k = 0; k < 3; k++)
					{
						mFootIkToeBase[leg][k] = along[k] / lalong;
					}
				}
			}
			// only a plain chain hip -> knee -> ankle
			if (mFootIkBone[leg][0] < 0 || mFootIkBone[leg][1] < 0 || mFootIkBone[leg][2] < 0
				|| mFinalBones[mFootIkBone[leg][1]].parent != mFootIkBone[leg][0] || mFinalBones[mFootIkBone[leg][2]].parent != mFootIkBone[leg][1])
			{
				mFootIkBone[leg][0] = mFootIkBone[leg][1] = mFootIkBone[leg][2] = -1;
			}
		}
	}

	static void FootIkPoint(const mdxaBone_t& m, const float* p, float* out)
	{
		for (int i = 0; i < 3; i++)
		{
			out[i] = m.matrix[i][0] * p[0] + m.matrix[i][1] * p[1] + m.matrix[i][2] * p[2] + m.matrix[i][3];
		}
	}

	// the turn that takes the unit vector a to the unit vector b
	static void FootIkTurn(const float* a, const float* b, float r[3][3])
	{
		float ax[3] = { a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0] };
		const float s = sqrtf(ax[0] * ax[0] + ax[1] * ax[1] + ax[2] * ax[2]);
		const float c = a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
		for (int i = 0; i < 3; i++)
		{
			for (int j = 0; j < 3; j++)
			{
				r[i][j] = i == j ? 1.0f : 0.0f;
			}
		}
		if (s < 1e-6f)
		{
			return;
		}
		ax[0] /= s;
		ax[1] /= s;
		ax[2] /= s;
		const float k[3][3] = { { 0.0f, -ax[2], ax[1] },{ ax[2], 0.0f, -ax[0] },{ -ax[1], ax[0], 0.0f } };
		for (int i = 0; i < 3; i++)
		{
			for (int j = 0; j < 3; j++)
			{
				r[i][j] = (i == j ? c : 0.0f) + s * k[i][j] + (1.0f - c) * ax[i] * ax[j];
			}
		}
	}

	// a bone matrix turned by r round the point p
	static void FootIkTurnBone(mdxaBone_t& m, const float r[3][3], const float* p)
	{
		const mdxaBone_t o = m;
		for (int i = 0; i < 3; i++)
		{
			for (int j = 0; j < 3; j++)
			{
				m.matrix[i][j] = r[i][0] * o.matrix[0][j] + r[i][1] * o.matrix[1][j] + r[i][2] * o.matrix[2][j];
			}
			m.matrix[i][3] = r[i][0] * (o.matrix[0][3] - p[0]) + r[i][1] * (o.matrix[1][3] - p[1]) + r[i][2] * (o.matrix[2][3] - p[2]) + p[i];
		}
	}

	// the number the game gave this bone, when it is fresh
	const boneInfo_t* FootIkGiven(const int bone, float* weight) const
	{
		if (bone < 0 || !rootBoneList)
		{
			return nullptr;
		}
		const int bi = G2_Find_Bone_In_List(*rootBoneList, bone);
		if (bi < 0)
		{
			return nullptr;
		}
		const boneInfo_t& b = (*rootBoneList)[bi];
		if (!(b.flags & G2_FOOT_IK_FLAG))
		{
			return nullptr;
		}
		const float w = b.matrix.matrix[0][0];
		if (!(w > 0.001f) || fabsf(static_cast<float>(incomingTime) - b.matrix.matrix[1][0]) > 300.0f)
		{
			return nullptr;
		}
		*weight = w > 1.0f ? 1.0f : w;
		return &b;
	}

	// (2026-12-04) a bone the foot IK changed after it was evaluated: its children must not reuse a pose made on
	// the unchanged one, and the bone itself must not reuse its changed matrix as if it were the animation's (g2_fastBones).
	// Without this the knee and ankle - evaluated again after the hip turned - got their poses from before the turn: the
	// shin no longer sat on the thigh and the leg's skin stretched (a foot raised on a step, standing across stairs).
	void FootIkMoved(const int index)
	{
		mFinalBones[index].outVer++;
		mFinalBones[index].keyValid = false;
	}

	void FootIk(const int leg)
	{
		mFootIkTouch[leg] = -1;
		float weight = 0.0f;
		const boneInfo_t* given = FootIkGiven(mFootIkBone[leg][2], &weight);
		if (!given)
		{
			return;
		}
		const float target[3] = { given->matrix.matrix[0][3], given->matrix.matrix[1][3], given->matrix.matrix[2][3] };
		const bool from_animation = given->matrix.matrix[2][0] > 0.5f;
		const int hip = mFootIkBone[leg][0], knee = mFootIkBone[leg][1], ankle = mFootIkBone[leg][2];
		EvalLow(knee); // the leg as the animation has it
		EvalLow(ankle);
		float h[3], k[3], a[3];
		FootIkPoint(mFinalBones[hip].boneMatrix, mFootIkBase[leg][0], h);
		FootIkPoint(mFinalBones[knee].boneMatrix, mFootIkBase[leg][1], k);
		FootIkPoint(mFinalBones[ankle].boneMatrix, mFootIkBase[leg][2], a);
		mFinalBones[knee].touch = 0; // evaluated again on the turned hip
		mFinalBones[ankle].touch = 0;
		// the animation's ankle before the pelvis' lean: the lean does not carry a foot away
		float a0[3] = { a[0], a[1], a[2] };
		const bool lean = mFootIkLeanTouch == mCurrentTouch;
		if (lean)
		{
			for (int i = 0; i < 3; i++)
			{
				a0[i] = mFootIkLeanPivot[i] + mFootIkLean[0][i] * (a[0] - mFootIkLeanPivot[0]) + mFootIkLean[1][i] * (a[1] - mFootIkLeanPivot[1])
					+ mFootIkLean[2][i] * (a[2] - mFootIkLeanPivot[2]);
			}
		}
		float t[3], hk[3], ka[3], d[3];
		for (int i = 0; i < 3; i++)
		{
			t[i] = from_animation ? a0[i] + weight * target[i] : a[i] + weight * (target[i] - a[i]);
			hk[i] = k[i] - h[i];
			ka[i] = a[i] - k[i];
			d[i] = t[i] - h[i];
		}
		const float la = sqrtf(hk[0] * hk[0] + hk[1] * hk[1] + hk[2] * hk[2]);
		const float lb = sqrtf(ka[0] * ka[0] + ka[1] * ka[1] + ka[2] * ka[2]);
		float dl = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
		if (!(la >= 1.0f) || !(lb >= 1.0f) || !(dl >= 0.001f))
		{
			return;
		}
		const float dmax = la + lb - 0.25f, dmin = fabsf(la - lb) + 0.25f;
		const float dc = dl > dmax ? dmax : dl < dmin ? dmin : dl;
		float u[3] = { d[0] / dl, d[1] / dl, d[2] / dl };
		for (int i = 0; i < 3; i++)
		{
			t[i] = h[i] + u[i] * dc; // out of reach: as far as the leg goes towards it
		}
		// the knee's side. As animated: the part of hip -> knee square to hip -> target. A leg that is all but straight
		// has next to none of it, and what a wide stance leaves of it points out to the side: a foot raised onto a high
		// step folded the knee out sideways (DH: "das Knie knickt nach links weg, statt nach oben wie bei einem normalen
		// Menschen"). So the more the leg is shortened against the animation, and the less the animation bends it by
		// itself, the more the knee goes where the figure faces (model +x, square to hip -> target): forward and up,
		// as a man lifts his knee onto a step.
		// (The animation's side is measured on the animation's own leg - hip -> ankle as animated - and turned back with
		// the pelvis' lean; only then it is made square to hip -> target. Measured against hip -> target a leg that
		// merely hangs on a pelvis rolled by 8 degrees had its knee 2 units "out to the side", under a pelvis leaning
		// forward 1.8 units "behind": the straight leg he stands on bowed sideways, up a slope a knee went backwards -
		// DH: "eventuell geht das Knie auch in die falsche Richtung".)
		float side[3] = { hk[0], hk[1], hk[2] };
		const float leg_line[3] = { a[0] - h[0], a[1] - h[1], a[2] - h[2] };
		const float lline_sq = leg_line[0] * leg_line[0] + leg_line[1] * leg_line[1] + leg_line[2] * leg_line[2];
		if (lline_sq >= 0.0001f)
		{
			const float on_line = (hk[0] * leg_line[0] + hk[1] * leg_line[1] + hk[2] * leg_line[2]) / lline_sq;
			for (int i = 0; i < 3; i++)
			{
				side[i] = hk[i] - on_line * leg_line[i];
			}
		}
		const float bend = sqrtf(side[0] * side[0] + side[1] * side[1] + side[2] * side[2]); // the knee off its own leg's line
		if (lean)
		{
			const float tilted[3] = { side[0], side[1], side[2] };
			for (int i = 0; i < 3; i++)
			{
				side[i] = mFootIkLean[0][i] * tilted[0] + mFootIkLean[1][i] * tilted[1] + mFootIkLean[2][i] * tilted[2];
			}
		}
		const float along = side[0] * u[0] + side[1] * u[1] + side[2] * u[2];
		float v[3] = { side[0] - along * u[0], side[1] - along * u[1], side[2] - along * u[2] };
		const float lv = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
		// "Forward" is where the FOOT points (DH: "das Knie muss dem Fuss folgen ... es muss immer in Richtung des Fusses
		// zeigen") - in a stand the feet are turned out by up to 40 degrees, and a knee straight ahead over such a foot
		// is a twisted leg. The ankle bone's long axis as the animation has it (the base pose's axis turned with the
		// bone), the pelvis' lean turned back, laid flat; never more than about 60 degrees off the model's forward.
		float toe[3] = { 0.0f, 0.0f, 0.0f };
		for (int i = 0; i < 3; i++)
		{
			toe[i] = mFinalBones[ankle].boneMatrix.matrix[i][0] * mFootIkToeBase[leg][0] + mFinalBones[ankle].boneMatrix.matrix[i][1] * mFootIkToeBase[leg][1]
				+ mFinalBones[ankle].boneMatrix.matrix[i][2] * mFootIkToeBase[leg][2];
		}
		if (lean)
		{
			const float tilted[3] = { toe[0], toe[1], toe[2] };
			for (int i = 0; i < 3; i++)
			{
				toe[i] = mFootIkLean[0][i] * tilted[0] + mFootIkLean[1][i] * tilted[1] + mFootIkLean[2][i] * tilted[2];
			}
		}
		// (Trusted only while the foot lies about flat and does not point backwards. In a gait it does both: at the
		// push-off the toes point down, kicked up behind in a run they point backwards - laid flat such a foot "points"
		// anywhere. Then: the model's forward.)
		toe[2] = 0.0f;
		const float ltoe = sqrtf(toe[0] * toe[0] + toe[1] * toe[1]);
		float trust = (ltoe - 0.3f) / 0.3f;
		trust = trust < 0.0f ? 0.0f : trust > 1.0f ? 1.0f : trust;
		if (ltoe >= 0.001f)
		{
			toe[0] /= ltoe;
			toe[1] /= ltoe;
			const float ahead = toe[0] / 0.5f; // 60 degrees off the model's forward and more: less and less
			trust *= ahead < 0.0f ? 0.0f : ahead > 1.0f ? 1.0f : ahead;
		}
		toe[0] = 1.0f + (toe[0] - 1.0f) * trust;
		toe[1] *= trust;
		const float lflat = sqrtf(toe[0] * toe[0] + toe[1] * toe[1]);
		if (lflat >= 0.001f)
		{
			toe[0] /= lflat;
			toe[1] /= lflat;
		}
		else
		{
			toe[0] = 1.0f;
			toe[1] = 0.0f;
		}
		const float toe_along = toe[0] * u[0] + toe[1] * u[1];
		const float front[3] = { toe[0] - toe_along * u[0], toe[1] - toe_along * u[1], -toe_along * u[2] };
		const float lfront = sqrtf(front[0] * front[0] + front[1] * front[1] + front[2] * front[2]);
		const bool has_own = lv >= 0.01f, has_front = lfront >= 0.05f;
		if (!has_own && !has_front)
		{
			return; // no side to bend to
		}
		// How much the animation's own side counts: by how clear the animation's bend is, and by that alone - under half
		// a unit off its own leg's line none of it, from 2 units all of it. A leg the animation bends (every leg of a
		// gait) keeps the animation's knee, however far its ankle is raised. (Up to step 10 the foot's "forward" took
		// over the more the IK shortened a leg - on stairs, of all places, where a gait's foot points anywhere: "beim
		// hoch und runterlaufen knicken die knie wieder weg", DH.)
		const float animated = sqrtf((a[0] - h[0]) * (a[0] - h[0]) + (a[1] - h[1]) * (a[1] - h[1]) + (a[2] - h[2]) * (a[2] - h[2]));
		float own = (bend - 0.5f) / 1.5f;
		own = own < 0.0f ? 0.0f : own > 1.0f ? 1.0f : own;
		if (!has_front)
		{
			own = 1.0f; // the leg points straight ahead (a kick): nothing "forward" square to it
		}
		else if (!has_own)
		{
			own = 0.0f;
		}
		for (int i = 0; i < 3; i++)
		{
			v[i] = (has_own ? v[i] / lv : 0.0f) * own + (has_front ? front[i] / lfront : 0.0f) * (1.0f - own);
		}
		float lside = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
		if (!(lside >= 0.05f))
		{
			// (the two cancel each other: the animation's knee points backwards)
			if (!has_front)
			{
				return;
			}
			v[0] = front[0];
			v[1] = front[1];
			v[2] = front[2];
			lside = lfront;
		}
		v[0] /= lside;
		v[1] /= lside;
		v[2] /= lside;
		{
			// (the game asks for a line per solved leg: cg_footIKDebug)
			float pelvis_weight = 0.0f;
			const boneInfo_t* pelvis_given = FootIkGiven(mFootIkPelvis, &pelvis_weight);
			if (pelvis_given && pelvis_given->matrix.matrix[0][1] > 0.5f)
			{
				Com_Printf("KNIE leg %d bend %.2f short %.2f own %.2f pole %.2f %.2f %.2f toe %.2f %.2f\n", leg, bend, animated - dc, own, v[0], v[1], v[2], toe[0], toe[1]);
			}
		}
		float ca = (la * la + dc * dc - lb * lb) / (2.0f * la * dc);
		ca = ca > 1.0f ? 1.0f : ca < -1.0f ? -1.0f : ca;
		const float sa = sqrtf(1.0f - ca * ca);
		float k2[3], from[3], to[3];
		for (int i = 0; i < 3; i++)
		{
			k2[i] = h[i] + la * (ca * u[i] + sa * v[i]);
			from[i] = hk[i] / la;
			to[i] = (k2[i] - h[i]) / la;
		}
		float r1[3][3];
		FootIkTurn(from, to, r1);
		// the knee: from where the hip's turn takes the ankle to the target
		float a1[3];
		for (int i = 0; i < 3; i++)
		{
			a1[i] = h[i] + r1[i][0] * (a[0] - h[0]) + r1[i][1] * (a[1] - h[1]) + r1[i][2] * (a[2] - h[2]);
			from[i] = a1[i] - k2[i];
			to[i] = t[i] - k2[i];
		}
		const float lf = sqrtf(from[0] * from[0] + from[1] * from[1] + from[2] * from[2]);
		const float lt = sqrtf(to[0] * to[0] + to[1] * to[1] + to[2] * to[2]);
		if (!(lf >= 0.001f) || !(lt >= 0.001f))
		{
			return;
		}
		for (int i = 0; i < 3; i++)
		{
			from[i] /= lf;
			to[i] /= lt;
		}
		FootIkTurnBone(mFinalBones[hip].boneMatrix, r1, h);
		FootIkMoved(hip);
		FootIkChanged(hip); // g2_fastBones: not the animation's pose any more
		FootIkTurn(from, to, mFootIkKneeTurn[leg]);
		// the ankle: both turns back, round the target, so the foot keeps the animation's angle
		float r21[3][3];
		for (int i = 0; i < 3; i++)
		{
			for (int j = 0; j < 3; j++)
			{
				r21[i][j] = mFootIkKneeTurn[leg][i][0] * r1[0][j] + mFootIkKneeTurn[leg][i][1] * r1[1][j] + mFootIkKneeTurn[leg][i][2] * r1[2][j];
			}
		}
		for (int i = 0; i < 3; i++)
		{
			for (int j = 0; j < 3; j++)
			{
				mFootIkAnkleTurn[leg][i][j] = r21[j][i];
			}
			mFootIkKneePivot[leg][i] = k2[i];
			mFootIkAnklePivot[leg][i] = t[i];
		}
		if (lean)
		{
			// ... and the lean's turn back too: the foot's angle is the animation's
			float both[3][3];
			for (int i = 0; i < 3; i++)
			{
				for (int j = 0; j < 3; j++)
				{
					both[i][j] = mFootIkLean[0][i] * mFootIkAnkleTurn[leg][0][j] + mFootIkLean[1][i] * mFootIkAnkleTurn[leg][1][j] + mFootIkLean[2][i] * mFootIkAnkleTurn[leg][2][j];
				}
			}
			memcpy(mFootIkAnkleTurn[leg], both, sizeof(both));
		}
		// the foot along its ground: matrix[0..2][1] is the ground's normal in model space ((0, 0, 1) or nothing:
		// flat) - the foot is turned from "up" to it, round the ankle, after it got its own angle back
		const float nrm[3] = { given->matrix.matrix[0][1], given->matrix.matrix[1][1], given->matrix.matrix[2][1] };
		const float nl = sqrtf(nrm[0] * nrm[0] + nrm[1] * nrm[1] + nrm[2] * nrm[2]);
		if (nl > 0.5f && nl < 1.5f && nrm[2] / nl > 0.7f && nrm[2] / nl < 0.99995f)
		{
			const float up_axis[3] = { 0.0f, 0.0f, 1.0f };
			const float to_axis[3] = { nrm[0] / nl, nrm[1] / nl, nrm[2] / nl };
			float tilt[3][3], both[3][3];
			FootIkTurn(up_axis, to_axis, tilt);
			for (int i = 0; i < 3; i++)
			{
				for (int j = 0; j < 3; j++)
				{
					both[i][j] = tilt[i][0] * mFootIkAnkleTurn[leg][0][j] + tilt[i][1] * mFootIkAnkleTurn[leg][1][j] + tilt[i][2] * mFootIkAnkleTurn[leg][2][j];
				}
			}
			memcpy(mFootIkAnkleTurn[leg], both, sizeof(both));
		}
		mFootIkTouch[leg] = mCurrentTouch;
	}

	// (MD team) g2_fastBones: a bone the foot IK changed after its evaluation. Its stored pose is no longer the
	// animation's - a second skeleton build with the same inputs (MP builds one several times a frame: bolts, the
	// render) reused it and the IK went on top again (the pelvis twice as low) - and the bones under it have to see
	// a new parent (or the knee kept the hip's pose from before the IK turned it)
	void FootIkChanged(const int index)
	{
		mFinalBones[index].keyValid = false;
		mFinalBones[index].outVer++;
	}

	// after a bone is evaluated: the pelvis takes its shift, a leg's hip runs the IK, its knee and ankle put on their turns
	void FootIkAfter(const int index)
	{
		if (index == mFootIkPelvis)
		{
			mFootIkLeanTouch = -1;
			float weight = 0.0f;
			const boneInfo_t* given = FootIkGiven(mFootIkPelvis, &weight);
			if (given && fabsf(given->matrix.matrix[2][3]) < 64.0f)
			{
				mFinalBones[index].boneMatrix.matrix[2][3] += weight * given->matrix.matrix[2][3];
				FootIkMoved(index);
				FootIkChanged(index); // g2_fastBones: not the animation's pose any more
				// the lean: the pelvis round its joint - round "forward" (model x: the left side up, the top to the right)
				// by the hip roll and the lean to his right, round "left" (model y: the top forward) by the lean forward
				const float hip_roll = weight * given->matrix.matrix[0][2], forward = weight * given->matrix.matrix[1][2], side = weight * given->matrix.matrix[2][2];
				if ((fabsf(hip_roll) > 0.01f || fabsf(forward) > 0.01f || fabsf(side) > 0.01f)
					&& fabsf(hip_roll) < 30.0f && fabsf(forward) < 30.0f && fabsf(side) < 30.0f)
				{
					const float rx = (hip_roll + side) * 0.01745329f, ry = forward * 0.01745329f;
					const float cx = cosf(rx), sx = sinf(rx), cy = cosf(ry), sy = sinf(ry);
					const float round_x[3][3] = { { 1.0f, 0.0f, 0.0f },{ 0.0f, cx, -sx },{ 0.0f, sx, cx } };
					const float round_y[3][3] = { { cy, 0.0f, sy },{ 0.0f, 1.0f, 0.0f },{ -sy, 0.0f, cy } };
					for (int i = 0; i < 3; i++)
					{
						for (int j = 0; j < 3; j++)
						{
							mFootIkLean[i][j] = round_x[i][0] * round_y[0][j] + round_x[i][1] * round_y[1][j] + round_x[i][2] * round_y[2][j];
						}
					}
					FootIkPoint(mFinalBones[index].boneMatrix, mFootIkPelvisBase, mFootIkLeanPivot);
					FootIkTurnBone(mFinalBones[index].boneMatrix, mFootIkLean, mFootIkLeanPivot);
					mFootIkHipRoll = hip_roll * 0.01745329f;
					mFootIkLeanTouch = mCurrentTouch;
				}
			}
			return;
		}
		if (index == mFootIkLumbar && mFootIkLumbar >= 0)
		{
			// the spine takes the pelvis' roll back: he stays upright over a tilted pelvis
			if (mFootIkLeanTouch == mCurrentTouch && fabsf(mFootIkHipRoll) > 0.0001f)
			{
				const float c = cosf(-mFootIkHipRoll), sn = sinf(-mFootIkHipRoll);
				const float back[3][3] = { { 1.0f, 0.0f, 0.0f },{ 0.0f, c, -sn },{ 0.0f, sn, c } };
				float joint[3];
				FootIkPoint(mFinalBones[index].boneMatrix, mFootIkLumbarBase, joint);
				FootIkTurnBone(mFinalBones[index].boneMatrix, back, joint);
				FootIkMoved(index);
				FootIkChanged(index); // g2_fastBones: not the animation's pose any more
			}
			return;
		}
		for (int leg = 0; leg < 2; leg++)
		{
			if (mFootIkBone[leg][0] < 0)
			{
				continue;
			}
			if (index == mFootIkBone[leg][0])
			{
				FootIk(leg);
			}
			else if (index == mFootIkBone[leg][1] && mFootIkTouch[leg] == mCurrentTouch)
			{
				FootIkTurnBone(mFinalBones[index].boneMatrix, mFootIkKneeTurn[leg], mFootIkKneePivot[leg]);
				FootIkMoved(index);
				FootIkChanged(index); // g2_fastBones: not the animation's pose any more
			}
			else if (index == mFootIkBone[leg][2] && mFootIkTouch[leg] == mCurrentTouch)
			{
				FootIkTurnBone(mFinalBones[index].boneMatrix, mFootIkAnkleTurn[leg], mFootIkAnklePivot[leg]);
				FootIkMoved(index);
				FootIkChanged(index); // g2_fastBones: not the animation's pose any more
			}
		}
	}
#else
class CBoneCache
{
#endif

	static void SetRenderMatrix(CTransformBone* bone)
	{}

	void EvalLow(const int index)
	{
		assert(index >= 0 && index < static_cast<int>(mBones.size()));
#endif
		if (mFinalBones[index].touch != mCurrentTouch)
		{
			// need to evaluate the bone
#ifdef SP_GAME
			assert(
				mFinalBones[index].parent >= 0 && mFinalBones[index].parent < mNumBones || index == 0 && mFinalBones[
					index].parent == -1);
#else
			assert(
				mFinalBones[index].parent >= 0 && mFinalBones[index].parent < static_cast<int>(mFinalBones.size()) ||
				index == 0 && mFinalBones[index].parent == -1);
#endif
			if (mFinalBones[index].parent >= 0)
			{
				EvalLow(mFinalBones[index].parent); // make sure parent is evaluated
				const SBoneCalc& par = mBones[mFinalBones[index].parent];
				mBones[index].newFrame = par.newFrame;
				mBones[index].currentFrame = par.currentFrame;
				mBones[index].backlerp = par.backlerp;
				mBones[index].blendFrame = par.blendFrame;
				mBones[index].blendOldFrame = par.blendOldFrame;
				mBones[index].blendMode = par.blendMode;
				mBones[index].blendLerp = par.blendLerp;
			}
			if (mFastMode)
			{
				EvalFast(index);
			}
			else
			{
				G2_TransformBone(index, *this);
			}
			mFinalBones[index].touch = mCurrentTouch;
#ifdef SP_GAME
			FootIkAfter(index); // (DH) foot IK
#else
#ifndef DEDICATED
			FootIkAfter(index); // (DH) foot IK
#endif
#endif
		}
	}

	// g2_fastBones: evaluate one bone (its parent is already evaluated), reusing its stored pose
	// when every input is bit-identical to the inputs of that pose
	void EvalFast(const int index)
	{
		CTransformBone& fb = mFinalBones[index];
		const int parent = fb.parent;
		const int entryIndex = G2_Find_Bone_In_List(*rootBoneList, index);
		const boneInfo_t* entry = entryIndex >= 0 ? &(*rootBoneList)[entryIndex] : nullptr;
		const unsigned int parentVer = parent >= 0 ? mFinalBones[parent].outVer : 0;
		const bool hackadelic = HackadelicOnClient;

		bool reusable = fb.keyValid && fb.outValid &&
			fb.keyParentVer == parentVer &&
			fb.keyHackadelic == hackadelic &&
			fb.keyHasEntry == (entry != nullptr);
		if (reusable && entry)
		{
			reusable = fb.keyTime == incomingTime &&
				!memcmp(fb.keyEntry, entry, G2_KEY_ENTRY_BYTES) &&
				!memcmp(&fb.keyNewMatrix, &entry->newMatrix, sizeof(mdxaBone_t));
		}
		if (reusable && index == 0)
		{
			reusable = !memcmp(&fb.keyRoot, &rootMatrix, sizeof(mdxaBone_t)) && G2_SameCalc(fb.keyInCalc, mBones[index]);
		}

		if (reusable && !mVerify)
		{
			G2_CopyCalc(mBones[index], fb.outCalc);
#ifndef SP_GAME
#ifdef DEDICATED
			g2Fast.reused++;
#endif
#endif
			return;
		}

		// capture the inputs before the evaluation (G2_TimingModel may change the entry)
		SBoneCalc inCalc;
		G2_CopyCalc(inCalc, mBones[index]);
		unsigned char entryBefore[G2_KEY_ENTRY_BYTES] = {};
		mdxaBone_t newMatrixBefore = {};
		if (entry)
		{
			memcpy(entryBefore, entry, G2_KEY_ENTRY_BYTES);
			newMatrixBefore = entry->newMatrix;
		}
		const mdxaBone_t oldMatrix = fb.boneMatrix;

		G2_TransformBoneIndex(index, *this, entryIndex);
#ifdef SP_GAME
		if (mVerify)
		{
			g2Fast.evals++;
		}
#else
#ifndef DEDICATED
		if (mVerify)
		{
			g2Fast.evals++;
		}
#else
		g2Fast.evals++;
#endif
#endif

		const bool sameOut = fb.outValid &&
			!memcmp(&oldMatrix, &fb.boneMatrix, sizeof(mdxaBone_t)) && G2_SameCalc(fb.outCalc, mBones[index]);
		if (reusable)
		{
			// g2_fastBonesVerify: the pose would have been reused; it must be bit-identical
			g2Fast.checks++;
			if (!sameOut)
			{
				int words = 0;
				for (int k = 0; k < 12; k++)
				{
					if (memcmp(&reinterpret_cast<const float*>(&oldMatrix)[k], &reinterpret_cast<const float*>(&fb.boneMatrix)[k], sizeof(float)))
					{
						words++;
					}
				}
				if (!G2_SameCalc(fb.outCalc, mBones[index]))
				{
					words++;
				}
				g2Fast.diffs++;
				g2Fast.diffWords += words;
#ifdef SP_GAME
				if (g2Fast.diffs <= 10 && !qjobs::OnWorkerThread()) // the console is main thread only
				{
#else
#ifndef DEDICATED
				if (g2Fast.diffs <= 10 && !qjobs::OnWorkerThread()) // the console is main thread only
				{
#else
				if (g2Fast.diffs <= 10)
				{
#endif
#endif
					Com_Printf("G2FAST verify DIFF: model %s bone %d time %d (%d values differ)\n", mod ? mod->name : "?", index, incomingTime, words);
				}
			}
		}
		if (!sameOut)
		{
			fb.outVer++;
		}
		fb.outValid = true;
		G2_CopyCalc(fb.outCalc, mBones[index]);

		// store the key, unless the evaluation changed the entry (then a repeat would not be a no-op)
		if (entry && (memcmp(entryBefore, entry, G2_KEY_ENTRY_BYTES) || memcmp(&newMatrixBefore, &entry->newMatrix, sizeof(mdxaBone_t))))
		{
			fb.keyValid = false;
			return;
		}
		fb.keyValid = true;
		fb.keyParentVer = parentVer;
		fb.keyHackadelic = hackadelic;
		fb.keyHasEntry = entry != nullptr;
		fb.keyTime = incomingTime;
		if (entry)
		{
			memcpy(fb.keyEntry, entryBefore, G2_KEY_ENTRY_BYTES);
			fb.keyNewMatrix = newMatrixBefore;
		}
		if (index == 0)
		{
			fb.keyRoot = rootMatrix;
			G2_CopyCalc(fb.keyInCalc, inCalc);
		}
	}

public:
	// forget every stored pose (made by the original code since, or for another animation file)
	void InvalidateKeys()
	{
#ifdef SP_GAME
		for (int i = 0; i < mNumBones; i++)
		{
			mFinalBones[i].keyValid = false;
			mFinalBones[i].outValid = false;
#else
		for (auto& fb : mFinalBones)
		{
			fb.keyValid = false;
			fb.outValid = false;
#endif
		}
		for (auto& vc : mVertCache)
		{
			vc.valid = false;
		}
	}

	//rww - RAGDOLL_BEGIN
#ifdef SP_GAME
	void SmoothLow(const int index) const
	{
#else
	void SmoothLow(int index)
	{
#endif
		if (mSmoothBones[index].touch == mLastTouch)
		{
#ifdef SP_GAME
			float* old_m = &mSmoothBones[index].boneMatrix.matrix[0][0];
			float* new_m = &mFinalBones[index].boneMatrix.matrix[0][0];
			for (int i = 0; i < 12; i++, old_m++, new_m++)
			{
				*old_m = mSmoothFactor * (*old_m - *new_m) + *new_m;
#else
#ifndef DEDICATED
			float* old_m = &mSmoothBones[index].boneMatrix.matrix[0][0];
			float* new_m = &mFinalBones[index].boneMatrix.matrix[0][0];
#else
			float* oldM = &mSmoothBones[index].boneMatrix.matrix[0][0];
			float* newM = &mFinalBones[index].boneMatrix.matrix[0][0];
#endif
#if 0 //this is just too slow. I need a better way.
			static float smoothFactor;

			smoothFactor = mSmoothFactor;

			//Special rag smoothing -rww
			if (smoothFactor < 0)
			{ //I need a faster way to do this but I do not want to store more in the bonecache
				static int blistIndex;
				assert(mod);
				assert(rootBoneList);
				blistIndex = G2_Find_Bone_ByNum(mod, *rootBoneList, index);

				assert(blistIndex != -1);

				boneInfo_t& bone = (*rootBoneList)[blistIndex];

				if (bone.flags & BONE_ANGLES_RAGDOLL)
				{
					if ((bone.RagFlags & (0x00008)) || //pelvis
						(bone.RagFlags & (0x00004))) //model_root
					{ //pelvis and root do not smooth much
						smoothFactor = 0.2f;
					}
					else if (bone.solidCount > 4)
					{ //if stuck in solid a lot then snap out quickly
						smoothFactor = 0.1f;
					}
					else
					{ //otherwise smooth a bunch
						smoothFactor = 0.8f;
					}
				}
				else
				{ //not a rag bone
					smoothFactor = 0.3f;
				}
			}
#endif

#ifndef DEDICATED
			for (int i = 0; i < 12; i++, old_m++, new_m++)
			{
				*old_m = mSmoothFactor * (*old_m - *new_m) + *new_m;
#else
			for (int i = 0; i < 12; i++, oldM++, newM++)
			{
				*oldM = mSmoothFactor * (*oldM - *newM) + *newM;
#endif
#endif
			}
		}
		else
		{
			memcpy(&mSmoothBones[index].boneMatrix, &mFinalBones[index].boneMatrix, sizeof(mdxaBone_t));
		}
		const mdxaSkelOffsets_t* offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)header + sizeof(mdxaHeader_t));
#ifdef SP_GAME
		const mdxaSkel_t* skel = reinterpret_cast<mdxaSkel_t*>((byte*)header + sizeof(mdxaHeader_t) + offsets->offsets[index]);
		mdxaBone_t temp_matrix;
		Multiply_3x4Matrix(&temp_matrix, &mSmoothBones[index].boneMatrix, &skel->BasePoseMat);
#else
		const auto skel = reinterpret_cast<mdxaSkel_t*>((byte*)header + sizeof(mdxaHeader_t) + offsets->offsets[index]);
#ifndef DEDICATED
		mdxaBone_t temp_matrix;
		Multiply_3x4Matrix(&temp_matrix, &mSmoothBones[index].boneMatrix, &skel->BasePoseMat);
#else
		mdxaBone_t tempMatrix;
		Multiply_3x4Matrix(&tempMatrix, &mSmoothBones[index].boneMatrix, &skel->BasePoseMat);
#endif
#endif
		const float maxl = VectorLength(&skel->BasePoseMat.matrix[0][0]);
#ifdef SP_GAME
		VectorNormalize(&temp_matrix.matrix[0][0]);
		VectorNormalize(&temp_matrix.matrix[1][0]);
		VectorNormalize(&temp_matrix.matrix[2][0]);

		VectorScale(&temp_matrix.matrix[0][0], maxl, &temp_matrix.matrix[0][0]);
		VectorScale(&temp_matrix.matrix[1][0], maxl, &temp_matrix.matrix[1][0]);
		VectorScale(&temp_matrix.matrix[2][0], maxl, &temp_matrix.matrix[2][0]);
		Multiply_3x4Matrix(&mSmoothBones[index].boneMatrix, &temp_matrix, &skel->BasePoseMatInv);
#else
#ifndef DEDICATED
		VectorNormalize(&temp_matrix.matrix[0][0]);
		VectorNormalize(&temp_matrix.matrix[1][0]);
		VectorNormalize(&temp_matrix.matrix[2][0]);

		VectorScale(&temp_matrix.matrix[0][0], maxl, &temp_matrix.matrix[0][0]);
		VectorScale(&temp_matrix.matrix[1][0], maxl, &temp_matrix.matrix[1][0]);
		VectorScale(&temp_matrix.matrix[2][0], maxl, &temp_matrix.matrix[2][0]);
		Multiply_3x4Matrix(&mSmoothBones[index].boneMatrix, &temp_matrix, &skel->BasePoseMatInv);
#else
		VectorNormalize(&tempMatrix.matrix[0][0]);
		VectorNormalize(&tempMatrix.matrix[1][0]);
		VectorNormalize(&tempMatrix.matrix[2][0]);

		VectorScale(&tempMatrix.matrix[0][0], maxl, &tempMatrix.matrix[0][0]);
		VectorScale(&tempMatrix.matrix[1][0], maxl, &tempMatrix.matrix[1][0]);
		VectorScale(&tempMatrix.matrix[2][0], maxl, &tempMatrix.matrix[2][0]);
		Multiply_3x4Matrix(&mSmoothBones[index].boneMatrix, &tempMatrix, &skel->BasePoseMatInv);
#endif
#endif
		// Added by BTO (VV) - I hope this is right.
		mSmoothBones[index].touch = mCurrentTouch;
#ifdef _DEBUG
		for (int i = 0; i < 3; i++)
		{
			for (int j = 0; j < 4; j++)
			{
				assert(!Q_isnan(mSmoothBones[index].boneMatrix.matrix[i][j]));
			}
		}
#endif// _DEBUG
	}

	//rww - RAGDOLL_END

public:
	int frameSize;
	const mdxaHeader_t* header;
	const model_t* mod;

	// these are split for better cpu cache behavior
#ifdef SP_GAME
	SBoneCalc* mBones;
	CTransformBone* mFinalBones;

	CTransformBone* mSmoothBones; // for render smoothing
	mdxaSkel_t** mSkels;

	int mNumBones;
#else
	std::vector<SBoneCalc> mBones;
	std::vector<CTransformBone> mFinalBones;

	std::vector<CTransformBone> mSmoothBones; // for render smoothing
#endif
	//vector<mdxaSkel_t *>   mSkels;

	boneInfo_v* rootBoneList;
	mdxaBone_t rootMatrix;
	int incomingTime;

	int mCurrentTouch;

	//rww - RAGDOLL_BEGIN
	int mCurrentTouchRender;
	int mLastTouch;
	int mLastLastTouch;
	//rww - RAGDOLL_END

	// for render smoothing
	bool mSmoothingActive;
	bool mUnsquash;
	float mSmoothFactor;

	// g2_fastBones state, set by G2_TransformGhoulBones for the evaluations of this touch
	bool mFastMode;					// reuse poses whose inputs are unchanged
	bool mVerify;					// ... but compute them anyway and compare (g2_fastBonesVerify)
	bool mKeysUsable;				// false after a touch evaluated by the original code
	const mdxaHeader_t* mKeyHeader;	// animation file the stored poses belong to
	const model_t* mKeyMod;
#ifdef SP_GAME
	int mKeySettings;				// r_Ghoul2NoBlend / NoLerp / UnSqash the stored poses were made with
#endif

	// g2_fastBones: the last collision transform of each surface (index = thisSurfaceIndex)
	struct SVertCache
	{
		const mdxmSurface_t* surface;		// mesh the entry belongs to (nullptr = empty)
		std::vector<int> bones;				// bones the vertex weights read
		std::vector<unsigned int> boneVers;	// their outVer when verts were made
		float scale[3];
		bool valid;							// verts / boneVers / scale describe one transform
		std::vector<float> verts;			// numVerts * 5, as R_TransformEachSurface writes them
		SVertCache() : surface(nullptr), scale{}, valid(false) {}
	};
	std::vector<SVertCache> mVertCache;

	//	int				mWraithID; // this is just used for debug prints, can use it for any int of interest in JK2

	CBoneCache(const model_t* amod, const mdxaHeader_t* aheader) : frameSize(0),
		header(aheader),
		mod(amod), rootBoneList(nullptr), rootMatrix(),
		incomingTime(0), mCurrentTouchRender(0)
	{
		assert(amod);
		assert(aheader);
		mSmoothingActive = false;
		mUnsquash = false;
		mSmoothFactor = 0.0f;
		mFastMode = false;
		mVerify = false;
		mKeysUsable = false;
		mKeyHeader = nullptr;
		mKeyMod = nullptr;

#ifdef SP_GAME
		mKeySettings = 0;

		mNumBones = header->numBones;
		mBones = new SBoneCalc[mNumBones];
		mFinalBones = static_cast<CTransformBone*>(R_Malloc(sizeof(CTransformBone) * mNumBones, TAG_GHOUL2, qtrue));
		mSmoothBones = static_cast<CTransformBone*>(R_Malloc(sizeof(CTransformBone) * mNumBones, TAG_GHOUL2, qtrue));
		mSkels = new mdxaSkel_t * [mNumBones];
		const auto offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)header + sizeof(mdxaHeader_t));

		for (int i = 0; i < mNumBones; i++)
		{
			const auto skel = reinterpret_cast<mdxaSkel_t*>((byte*)header + sizeof(mdxaHeader_t) + offsets->offsets[i]);
			mSkels[i] = skel;
#else
		const int numBones = header->numBones;
		mBones.resize(numBones);
		mFinalBones.resize(numBones);
		mSmoothBones.resize(numBones);
#ifndef DEDICATED
		const auto offsets = (mdxaSkelOffsets_t*)((byte*)header + sizeof(mdxaHeader_t));

		for (int i = 0; i < numBones; i++)
		{
			const auto skel = (mdxaSkel_t*)((byte*)header + sizeof(mdxaHeader_t) + offsets->offsets[i]);
#else
		const mdxaSkelOffsets_t* offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)header + sizeof(mdxaHeader_t));

		for (int i = 0; i < numBones; i++)
		{
			const mdxaSkel_t* skel = reinterpret_cast<mdxaSkel_t*>((byte*)header + sizeof(mdxaHeader_t) + offsets->offsets[i]);
#endif
#endif
			//mSkels[i]=skel;
			//ditto
			mFinalBones[i].parent = skel->parent;
		}
		mCurrentTouch = 3;

		//rww - RAGDOLL_BEGIN
		mLastTouch = 2;
		mLastLastTouch = 1;
#ifdef SP_GAME
		//rww - RAGDOLL_END
		FootIkInit(); // (DH) foot IK
	}

	~CBoneCache()
	{
		delete[] mBones;
		// Alignment
		R_Free(mFinalBones);
		R_Free(mSmoothBones);
		delete[] mSkels;
	}

	SBoneCalc& Root() const
	{
		assert(mNumBones);
		return mBones[0];
	}

	// 2026-12-22 r_holsterPhysics: the whole model moved (m in the space the root matrix goes to); its bones are worked out again
	void MoveRoot(const mdxaBone_t& m)
	{
		const mdxaBone_t was = rootMatrix;
		Multiply_3x4Matrix(&rootMatrix, &m, &was);
		for (int i = 0; i < mNumBones; i++)
		{
			mFinalBones[i].touch = 0;
		}
	}

	const mdxaBone_t& EvalUnsmooth(const int index)
	{
		EvalLow(index);
		if (mSmoothingActive && mSmoothBones[index].touch)
		{
			return mSmoothBones[index].boneMatrix;
		}
		return mFinalBones[index].boneMatrix;
	}

	// 2026-12-22: the bone as the renderer draws it in this frame, its smoothing (SmoothLow) counted in; keeps nothing. A bolt
	// has the pose that was drawn last: what is put by it (a saber stuck in a body) slid to and fro on a body that moves
	mdxaBone_t EvalDrawn(const int index, const float factor)
	{
		Eval(index);
		if (factor <= 0.0f)
		{
			return mFinalBones[index].boneMatrix;
		}
		if (mSmoothBones[index].touch == mCurrentTouch)
		{
			return mSmoothBones[index].boneMatrix;	// drawn, and nothing has changed since
		}
		const mdxaBone_t keptMatrix = mSmoothBones[index].boneMatrix;
		const int keptTouch = mSmoothBones[index].touch;
		const float keptFactor = mSmoothFactor;
		const int keptLast = mLastTouch;
		mSmoothFactor = factor;
		mLastTouch = mLastLastTouch;	// the last drawn pose, as G2_TransformGhoulBones has it for the renderer
		SmoothLow(index);
		const mdxaBone_t drawn = mSmoothBones[index].boneMatrix;
		mSmoothBones[index].boneMatrix = keptMatrix;
		mSmoothBones[index].touch = keptTouch;
		mSmoothFactor = keptFactor;
		mLastTouch = keptLast;
		return drawn;
	}

	const mdxaBone_t& Eval(const int index)
	{
		//all above is not necessary, smoothing is taken care of when we want to use smoothlow (only when evalrender)
		assert(index >= 0 && index < mNumBones);
#else
#ifndef DEDICATED
		//rww - RAGDOLL_END
		FootIkInit(); // (DH) foot IK
#endif
		//rww - RAGDOLL_END
	}

	SBoneCalc& Root()
	{
		assert(mBones.size());
		return mBones[0];
	}

#ifndef DEDICATED
	// 2026-12-22: the bone as the renderer draws it in this frame, its smoothing (SmoothLow) counted in; keeps nothing. A bolt
	// has the pose without it: what is put by it (a saber stuck in a body) slid to and fro on a body that moves
	mdxaBone_t EvalDrawn(const int index, const float factor)
	{
		Eval(index);
		if (factor <= 0.0f)
		{
			return mFinalBones[index].boneMatrix;
		}
		if (mSmoothBones[index].touch == mCurrentTouch)
		{
			return mSmoothBones[index].boneMatrix;	// drawn, and nothing has changed since
		}
		const mdxaBone_t keptMatrix = mSmoothBones[index].boneMatrix;
		const int keptTouch = mSmoothBones[index].touch;
		const float keptFactor = mSmoothFactor;
		const int keptLast = mLastTouch;
		mSmoothFactor = factor;
		mLastTouch = mLastLastTouch;	// the last drawn pose, as G2_TransformGhoulBones has it for the renderer
		SmoothLow(index);
		const mdxaBone_t drawn = mSmoothBones[index].boneMatrix;
		mSmoothBones[index].boneMatrix = keptMatrix;
		mSmoothBones[index].touch = keptTouch;
		mSmoothFactor = keptFactor;
		mLastTouch = keptLast;
		return drawn;
	}

	// 2026-12-22 r_holsterPhysics: the whole model moved (m in the space the root matrix goes to); its bones are worked out again
	void MoveRoot(const mdxaBone_t& m)
	{
		const mdxaBone_t was = rootMatrix;
		Multiply_3x4Matrix(&rootMatrix, &m, &was);
		for (int i = 0; i < static_cast<int>(mFinalBones.size()); i++)
		{
			mFinalBones[i].touch = 0;
		}
	}
#endif
	const mdxaBone_t& EvalUnsmooth(const int index)
	{
		EvalLow(index);
		if (mSmoothingActive && mSmoothBones[index].touch)
		{
			return mSmoothBones[index].boneMatrix;
		}
		return mFinalBones[index].boneMatrix;
	}

	const mdxaBone_t& Eval(const int index)
	{
		/*
		bool wasEval=EvalLow(index);
		if (mSmoothingActive)
		{
			if (mSmoothBones[index].touch!=incomingTime||wasEval)
			{
				float dif=float(incomingTime)-float(mSmoothBones[index].touch);
				if (mSmoothBones[index].touch&&dif<300.0f)
				{
					if (dif<16.0f)  // 60 fps
					{
						dif=16.0f;
					}
					if (dif>100.0f) // 10 fps
					{
						dif=100.0f;
					}
					float f=1.0f-pow(1.0f-mSmoothFactor,16.0f/dif);

					int i;
					float *oldM=&mSmoothBones[index].boneMatrix.matrix[0][0];
					float *newM=&mFinalBones[index].boneMatrix.matrix[0][0];
					for (i=0;i<12;i++,oldM++,newM++)
					{
						*oldM=f*(*oldM-*newM)+*newM;
					}
					if (mUnsquash)
					{
						mdxaBone_t tempMatrix;
						Multiply_3x4Matrix(&tempMatrix,&mSmoothBones[index].boneMatrix, &mSkels[index]->BasePoseMat);
						float maxl;
						maxl=VectorLength(&mSkels[index]->BasePoseMat.matrix[0][0]);
						VectorNormalize(&tempMatrix.matrix[0][0]);
						VectorNormalize(&tempMatrix.matrix[1][0]);
						VectorNormalize(&tempMatrix.matrix[2][0]);

						VectorScale(&tempMatrix.matrix[0][0],maxl,&tempMatrix.matrix[0][0]);
						VectorScale(&tempMatrix.matrix[1][0],maxl,&tempMatrix.matrix[1][0]);
						VectorScale(&tempMatrix.matrix[2][0],maxl,&tempMatrix.matrix[2][0]);
						Multiply_3x4Matrix(&mSmoothBones[index].boneMatrix,&tempMatrix,&mSkels[index]->BasePoseMatInv);
					}
				}
				else
				{
					memcpy(&mSmoothBones[index].boneMatrix,&mFinalBones[index].boneMatrix,sizeof(mdxaBone_t));
				}
				mSmoothBones[index].touch=incomingTime;
			}
			return mSmoothBones[index].boneMatrix;
		}
		return mFinalBones[index].boneMatrix;
		*/

		//Hey, this is what sof2 does. Let's try it out.
		assert(index >= 0 && index < static_cast<int>(mBones.size()));
#endif
		if (mFinalBones[index].touch != mCurrentTouch)
		{
			EvalLow(index);
		}
		return mFinalBones[index].boneMatrix;
	}

	//rww - RAGDOLL_BEGIN
	const mdxaBone_t& EvalRender(const int index)
	{
#ifdef SP_GAME
		assert(index >= 0 && index < mNumBones);
#else
		assert(index >= 0 && index < static_cast<int>(mBones.size()));
#endif
		if (mFinalBones[index].touch != mCurrentTouch)
		{
			mFinalBones[index].touchRender = mCurrentTouchRender;
			EvalLow(index);
		}
		if (mSmoothingActive)
		{
			if (mSmoothBones[index].touch != mCurrentTouch)
			{
				SmoothLow(index);
			}
			return mSmoothBones[index].boneMatrix;
		}
		return mFinalBones[index].boneMatrix;
	}

	//rww - RAGDOLL_END
	//rww - RAGDOLL_BEGIN
	bool WasRendered(const int index) const
	{
#ifdef SP_GAME
		assert(index >= 0 && index < mNumBones);
#else
		assert(index >= 0 && index < static_cast<int>(mBones.size()));
#endif
		return mFinalBones[index].touchRender == mCurrentTouchRender;
	}

	int GetParent(const int index) const
	{
		if (index == 0)
		{
			return -1;
		}
#ifdef SP_GAME
		assert(index >= 0 && index < mNumBones);
		return mFinalBones[index].parent;
	}

	//rww - RAGDOLL_END

	// Added by BTO (VV) - This is probably broken
	// Need to add in smoothing step?
	CTransformBone* EvalFull(int index)
	{
#ifdef JK2_MODE
		//		Eval(index);

		// FIXME BBi Was commented
		Eval(index);
#else
		EvalRender(index);
#endif // JK2_MODE
		if (mSmoothingActive)
		{
			return mSmoothBones + index;
		}
		return mFinalBones + index;
	}
};

static float G2_GetVertBoneWeightNotSlow(const mdxmVertex_t* pVert, const int iWeightNum)
{
	int i_temp = pVert->BoneWeightings[iWeightNum];

	i_temp |= (pVert->uiNmWeightsAndBoneIndexes >> (iG2_BONEWEIGHT_TOPBITS_SHIFT + (iWeightNum * 2))) &
		iG2_BONEWEIGHT_TOPBITS_AND;

	const float f_bone_weight = fG2_BONEWEIGHT_RECIPROCAL_MULT * i_temp;

	return f_bone_weight;
#else
		assert(index >= 0 && index < static_cast<int>(mBones.size()));
		return mFinalBones[index].parent;
	}

	//rww - RAGDOLL_END
};

void RemoveBoneCache(const CBoneCache* boneCache)
{
#ifdef _FULL_G2_LEAK_CHECKING
	g_Ghoul2Allocations -= sizeof(*boneCache);
#endif

	delete boneCache;
}

#ifdef _G2_LISTEN_SERVER_OPT
void CopyBoneCache(CBoneCache* to, CBoneCache* from)
{
	memcpy(to, from, sizeof(CBoneCache));
}
#endif

const mdxaBone_t& EvalBoneCache(const int index, CBoneCache* boneCache)
{
	assert(boneCache);
	return boneCache->Eval(index);
#endif
}

//rww - RAGDOLL_BEGIN
const mdxaHeader_t* G2_GetModA(const CGhoul2Info& ghoul2)
{
	if (!ghoul2.mBoneCache)
	{
		return nullptr;
	}

	const CBoneCache& boneCache = *ghoul2.mBoneCache;
	return boneCache.header;
}

int G2_GetBoneDependents(CGhoul2Info& ghoul2, const int boneNum, int* tempDependents, int maxDep)
{
	// fixme, these should be precomputed
	if (!ghoul2.mBoneCache || !maxDep)
	{
		return 0;
	}

	const CBoneCache& boneCache = *ghoul2.mBoneCache;
#ifdef SP_GAME
	const auto offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t));
	const auto skel = reinterpret_cast<mdxaSkel_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t) + offsets->offsets[boneNum]);
#else
#ifndef DEDICATED
	const auto offsets = (mdxaSkelOffsets_t*)((byte*)boneCache.header + sizeof(mdxaHeader_t));
	const auto skel = (mdxaSkel_t*)((byte*)boneCache.header + sizeof(mdxaHeader_t) + offsets->offsets[boneNum]);
#else
	const mdxaSkelOffsets_t* offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t));
	const mdxaSkel_t* skel = reinterpret_cast<mdxaSkel_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t) + offsets->offsets[boneNum]);
#endif
#endif
	int i = 0;
	int ret = 0;
	for (i = 0; i < skel->numChildren; i++)
	{
		if (!maxDep)
		{
			return i; // number added
		}
		*tempDependents = skel->children[i];
		assert(*tempDependents > 0 && *tempDependents < boneCache.header->numBones);
		maxDep--;
		tempDependents++;
		ret++;
	}
	for (i = 0; i < skel->numChildren; i++)
	{
		const int num = G2_GetBoneDependents(ghoul2, skel->children[i], tempDependents, maxDep);
		tempDependents += num;
		ret += num;
		maxDep -= num;
		assert(maxDep >= 0);
		if (!maxDep)
		{
			break;
		}
	}
	return ret;
}

bool G2_WasBoneRendered(const CGhoul2Info& ghoul2, const int boneNum)
{
	if (!ghoul2.mBoneCache)
	{
		return false;
	}
	const CBoneCache& boneCache = *ghoul2.mBoneCache;

	return boneCache.WasRendered(boneNum);
}

void G2_GetBoneBasepose(const CGhoul2Info& ghoul2, const int boneNum, mdxaBone_t*& retBasepose, mdxaBone_t*& retBaseposeInv)
{
	if (!ghoul2.mBoneCache)
	{
		// yikes
		retBasepose = const_cast<mdxaBone_t*>(&identityMatrix);
		retBaseposeInv = const_cast<mdxaBone_t*>(&identityMatrix);
		return;
	}
	assert(ghoul2.mBoneCache);
	const CBoneCache& boneCache = *ghoul2.mBoneCache;
	assert(boneCache.mod);
	assert(boneNum >= 0 && boneNum < boneCache.header->numBones);

#ifdef SP_GAME
	const auto offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t));
	const auto skel = reinterpret_cast<mdxaSkel_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t) + offsets->offsets[boneNum]);
#else
#ifndef DEDICATED
	const mdxaSkelOffsets_t* offsets = (mdxaSkelOffsets_t*)((byte*)boneCache.header + sizeof(mdxaHeader_t));
	const auto skel = (mdxaSkel_t*)((byte*)boneCache.header + sizeof(mdxaHeader_t) + offsets->offsets[boneNum]);
#else
	const mdxaSkelOffsets_t* offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t));
	const auto skel = reinterpret_cast<mdxaSkel_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t) + offsets->offsets[boneNum]);
#endif
#endif
	retBasepose = &skel->BasePoseMat;
	retBaseposeInv = &skel->BasePoseMatInv;
}

char* G2_GetBoneNameFromSkel(const CGhoul2Info& ghoul2, const int boneNum)
{
	if (!ghoul2.mBoneCache)
	{
		return nullptr;
	}
	const CBoneCache& boneCache = *ghoul2.mBoneCache;
	assert(boneCache.mod);
	assert(boneNum >= 0 && boneNum < boneCache.header->numBones);

#ifdef SP_GAME
	const auto offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t));
	const auto skel = reinterpret_cast<mdxaSkel_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t) + offsets->offsets[boneNum]);
#else
#ifndef DEDICATED
	const auto offsets = (mdxaSkelOffsets_t*)((byte*)boneCache.header + sizeof(mdxaHeader_t));
	const auto skel = (mdxaSkel_t*)((byte*)boneCache.header + sizeof(mdxaHeader_t) + offsets->offsets[boneNum]);
#else
	const mdxaSkelOffsets_t* offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t));
	const auto skel = reinterpret_cast<mdxaSkel_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t) + offsets->offsets[boneNum]);
#endif
#endif

	return skel->name;
}

void G2_RagGetBoneBasePoseMatrixLow(const CGhoul2Info& ghoul2, const int boneNum, const mdxaBone_t& boneMatrix, mdxaBone_t& retMatrix, vec3_t scale)
{
#ifdef SP_GAME
	assert(ghoul2.mBoneCache);
#else
#ifndef DEDICATED
	// ----------------------------------------------------------------------
	// Safety: validate bone cache
	// ----------------------------------------------------------------------
	if (ghoul2.mBoneCache == nullptr)
	{
		Com_Printf("G2_RagGetBoneBasePoseMatrixLow WARNING: mBoneCache is NULL\n");
		return;
	}
#else
	assert(ghoul2.mBoneCache);
#endif
#endif
	const CBoneCache& boneCache = *ghoul2.mBoneCache;

#ifdef SP_GAME
	assert(boneCache.mod);
	assert(boneNum >= 0 && boneNum < boneCache.header->numBones);

	const auto offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t));
	const auto skel = reinterpret_cast<mdxaSkel_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t) + offsets->offsets[boneNum]);
#else
#ifndef DEDICATED
	if (boneCache.mod == nullptr)
	{
		Com_Printf("G2_RagGetBoneBasePoseMatrixLow WARNING: boneCache.mod is NULL\n");
		return;
	}

	if (boneCache.header == nullptr)
	{
		Com_Printf("G2_RagGetBoneBasePoseMatrixLow WARNING: boneCache.header is NULL\n");
		return;
	}

	if (boneNum < 0 || boneNum >= boneCache.header->numBones)
	{
		Com_Printf(
			"G2_RagGetBoneBasePoseMatrixLow WARNING: boneNum %d out of range (numBones %d)\n",
			boneNum,
			boneCache.header->numBones
		);
		return;
	}

	// ----------------------------------------------------------------------
	// Compute skeleton pointer safely
	// ----------------------------------------------------------------------
	const mdxaSkelOffsets_t* offsets =
		reinterpret_cast<const mdxaSkelOffsets_t*>(
			reinterpret_cast<const byte*>(boneCache.header) + sizeof(mdxaHeader_t));

	if (offsets == nullptr)
	{
		Com_Printf("G2_RagGetBoneBasePoseMatrixLow WARNING: offsets is NULL\n");
		return;
	}

	const mdxaSkel_t* skel =
		reinterpret_cast<const mdxaSkel_t*>(
			reinterpret_cast<const byte*>(boneCache.header)
			+ sizeof(mdxaHeader_t)
			+ offsets->offsets[boneNum]);

	if (skel == nullptr)
	{
		Com_Printf("G2_RagGetBoneBasePoseMatrixLow WARNING: skel is NULL\n");
		return;
	}
#else
	assert(boneCache.mod);
	assert(boneNum >= 0 && boneNum < boneCache.header->numBones);

	const mdxaSkelOffsets_t* offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)boneCache.header + sizeof(
		mdxaHeader_t));
	const auto skel = reinterpret_cast<mdxaSkel_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t) + offsets->offsets[
		boneNum]);
#endif
#endif

	// ----------------------------------------------------------------------
	// Multiply boneMatrix with BasePoseMat
	// ----------------------------------------------------------------------
	Multiply_3x4Matrix(&retMatrix, &boneMatrix, &skel->BasePoseMat);

#ifdef SP_GAME
	if (scale[0])
	{
		retMatrix.matrix[0][3] *= scale[0];
	}
	if (scale[1])
	{
		retMatrix.matrix[1][3] *= scale[1];
	}
	if (scale[2])
	{
#else
#ifndef DEDICATED
	// ----------------------------------------------------------------------
	// Apply scale to translation components
	// ----------------------------------------------------------------------
	if (scale[0] != 0.0f)
	{
		retMatrix.matrix[0][3] *= scale[0];
	}
	if (scale[1] != 0.0f)
	{
		retMatrix.matrix[1][3] *= scale[1];
	}
	if (scale[2] != 0.0f)
	{
#else
	if (scale[0])
	{
		retMatrix.matrix[0][3] *= scale[0];
	}
	if (scale[1])
	{
		retMatrix.matrix[1][3] *= scale[1];
	}
	if (scale[2])
	{
#endif
#endif
		retMatrix.matrix[2][3] *= scale[2];
	}

	// ----------------------------------------------------------------------
	// Normalize the basis vectors
	// ----------------------------------------------------------------------
	VectorNormalize(reinterpret_cast<float*>(&retMatrix.matrix[0]));
	VectorNormalize(reinterpret_cast<float*>(&retMatrix.matrix[1]));
	VectorNormalize(reinterpret_cast<float*>(&retMatrix.matrix[2]));
}

void G2_GetBoneMatrixLow(const CGhoul2Info& ghoul2, const int boneNum, const vec3_t scale, mdxaBone_t& retMatrix, mdxaBone_t*& retBasepose, mdxaBone_t*& retBaseposeInv)
{
	if (!ghoul2.mBoneCache)
	{
		retMatrix = identityMatrix;
		// yikes
		retBasepose = const_cast<mdxaBone_t*>(&identityMatrix);
		retBaseposeInv = const_cast<mdxaBone_t*>(&identityMatrix);
		return;
	}
	mdxaBone_t bolt;
	assert(ghoul2.mBoneCache);
	CBoneCache& boneCache = *ghoul2.mBoneCache;
	assert(boneCache.mod);
	assert(boneNum >= 0 && boneNum < boneCache.header->numBones);

#ifdef SP_GAME
	const auto offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t));
	const auto skel = reinterpret_cast<mdxaSkel_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t) + offsets->offsets[boneNum]);
	Multiply_3x4Matrix(&bolt, &boneCache.Eval(boneNum), &skel->BasePoseMat); // DEST FIRST ARG
#else
#ifndef DEDICATED
	const auto offsets = (mdxaSkelOffsets_t*)((byte*)boneCache.header + sizeof(mdxaHeader_t));
	const auto skel = (mdxaSkel_t*)((byte*)boneCache.header + sizeof(mdxaHeader_t) + offsets->offsets[boneNum]);
	Multiply_3x4Matrix(&bolt, (mdxaBone_t*)&boneCache.Eval(boneNum), &skel->BasePoseMat); // DEST FIRST ARG
#else
	const mdxaSkelOffsets_t* offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t));
	const auto skel = reinterpret_cast<mdxaSkel_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t) + offsets->offsets[boneNum]);
	Multiply_3x4Matrix(&bolt, const_cast<mdxaBone_t*>(&boneCache.Eval(boneNum)), &skel->BasePoseMat); // DEST FIRST ARG
#endif
#endif
	retBasepose = &skel->BasePoseMat;
	retBaseposeInv = &skel->BasePoseMatInv;

	if (scale[0])
	{
		bolt.matrix[0][3] *= scale[0];
	}
	if (scale[1])
	{
		bolt.matrix[1][3] *= scale[1];
	}
	if (scale[2])
	{
		bolt.matrix[2][3] *= scale[2];
	}
	VectorNormalize(reinterpret_cast<float*>(&bolt.matrix[0]));
	VectorNormalize(reinterpret_cast<float*>(&bolt.matrix[1]));
	VectorNormalize(reinterpret_cast<float*>(&bolt.matrix[2]));

	Multiply_3x4Matrix(&retMatrix, &worldMatrix, &bolt);

#ifdef _DEBUG
	for (int i = 0; i < 3; i++)
	{
		for (int j = 0; j < 4; j++)
		{
#ifdef SP_GAME
			if (Q_isnan(retMatrix.matrix[i][j]))
			{
				Com_Printf("^1G2_GetBoneMatrixLow: NAN detected in retMatrix at [%d][%d]\n", i, j);
				Com_Printf("^1NAN in bone %d (%s)\n", boneNum, boneCache.mod->name);
			}
#else
			assert(!Q_isnan(retMatrix.matrix[i][j]));
#endif
		}
	}
#endif // _DEBUG
}

int G2_GetParentBoneMatrixLow(const CGhoul2Info& ghoul2, const int boneNum, const vec3_t scale, mdxaBone_t& retMatrix, mdxaBone_t*& retBasepose, mdxaBone_t*& retBaseposeInv)
{
	int parent = -1;
	if (ghoul2.mBoneCache)
	{
		const CBoneCache& boneCache = *ghoul2.mBoneCache;
		assert(boneCache.mod);
		assert(boneNum >= 0 && boneNum < boneCache.header->numBones);
		parent = boneCache.GetParent(boneNum);
		if (parent < 0 || parent >= boneCache.header->numBones)
		{
			parent = -1;
			retMatrix = identityMatrix;
			// yikes
			retBasepose = const_cast<mdxaBone_t*>(&identityMatrix);
			retBaseposeInv = const_cast<mdxaBone_t*>(&identityMatrix);
		}
		else
		{
			G2_GetBoneMatrixLow(ghoul2, parent, scale, retMatrix, retBasepose, retBaseposeInv);
		}
	}
	return parent;
}

#ifdef SP_GAME
//rww - RAGDOLL_END

void RemoveBoneCache(const CBoneCache* boneCache)
{
	delete boneCache;
}

const mdxaBone_t& EvalBoneCache(const int index, CBoneCache* boneCache)
{
	assert(boneCache);
	return boneCache->Eval(index);
}
#endif

//rww - RAGDOLL_END

class CRenderSurface
{
public:
	int surfaceNum;
	surfaceInfo_v& rootSList;
#ifdef SP_GAME
	const shader_t* cust_shader;
#else
	shader_t* cust_shader;
#endif
	int fogNum;
	qboolean personalModel;
	CBoneCache* boneCache;
	int renderfx;
#ifdef SP_GAME
	const skin_t* skin;
	const model_t* currentModel;
#else
	skin_t* skin;
	model_t* currentModel;
#endif
	int lod;
	boltInfo_v& boltList;
#ifdef _G2_GORE
	shader_t* gore_shader;
	CGoreSet* gore_set;
#endif

#ifdef SP_GAME
	CRenderSurface(
		const int initsurfaceNum,
		surfaceInfo_v& initrootSList,
		const shader_t* initcust_shader,
		const int initfogNum,
		const qboolean initpersonalModel,
		CBoneCache* initboneCache,
		const int initrenderfx,
		const skin_t* initskin,
		const model_t* initcurrentModel,
		const int initlod,
#else
	CRenderSurface(
		const int initsurfaceNum,
		surfaceInfo_v& initrootSList,
		shader_t* initcust_shader,
		const int initfogNum,
		const qboolean initpersonalModel,
		CBoneCache* initboneCache,
		const int initrenderfx,
		skin_t* initskin,
		model_t* initcurrentModel,
		const int initlod,
#endif
#ifdef _G2_GORE
		boltInfo_v& initboltList,
		shader_t* initgore_shader,
		CGoreSet* initgore_set) :
#else
		boltInfo_v& initboltList):
#endif
	surfaceNum(initsurfaceNum),
		rootSList(initrootSList),
		cust_shader(initcust_shader),
		fogNum(initfogNum),
		personalModel(initpersonalModel),
		boneCache(initboneCache),
		renderfx(initrenderfx),
		skin(initskin),
		currentModel(initcurrentModel),
		lod(initlod),
#ifdef _G2_GORE
		boltList(initboltList),
		gore_shader(initgore_shader),
		gore_set(initgore_set)
#else
		boltList(initboltList)
#endif
	{}
};

#ifdef SP_GAME
// Ghoul2 surfaces queued for drawing this frame, reset by RB_SwapBuffers (R_ResetGhoul2RenderSurfaces).
// This used to be a ring of 2048 that was never reset: a frame with more ghoul2 surfaces than that
// (big battles, plus shadow surfaces) wrapped round and overwrote surfaces still queued, so models
// were drawn with other surfaces' meshes and bones. Now more blocks are added as needed; a block,
// once made, is kept and reused every frame, and pointers stay valid all frame.
constexpr int RENDER_SURFACE_BLOCK = 2048;
constexpr int MAX_RENDER_SURFACE_BLOCKS = 128;	// 262144 surfaces at most; past that it wraps as before
static std::vector<std::unique_ptr<CRenderableSurface[]>> RSBlocksFrames[SMP_FRAMES];	// r_smp: one set per frame buffer
static int NextRSFrames[SMP_FRAMES] = {};
static int s_rsFrame = 0;		// the frame buffer the front end is filling (always 0 without r_smp)

static CRenderableSurface* AllocRS()
{
	auto& RSBlocks = RSBlocksFrames[s_rsFrame];
	int& NextRS = NextRSFrames[s_rsFrame];
	if (NextRS >= RENDER_SURFACE_BLOCK * MAX_RENDER_SURFACE_BLOCKS)
	{
		NextRS = 0;
	}
	const int block = NextRS / RENDER_SURFACE_BLOCK;
	if (block >= static_cast<int>(RSBlocks.size()))
	{
		RSBlocks.emplace_back(new CRenderableSurface[RENDER_SURFACE_BLOCK]);
	}
	CRenderableSurface* ret = &RSBlocks[block][NextRS % RENDER_SURFACE_BLOCK];
	ret->Init();
	NextRS++;
	return ret;
}

// called by RB_SwapBuffers: every surface queued this frame has been drawn
void R_ResetGhoul2RenderSurfaces()
{
	NextRSFrames[s_rsFrame] = 0;
}

// r_smp: memory that lives as long as one frame buffer (skinned vertices, gore copies). Blocks are
// kept and reused; pointers stay valid until the same frame buffer is filled again.
struct smpArena_t
{
	std::vector<std::unique_ptr<float[]>> blocks;
	std::vector<size_t> sizes;
	size_t block = 0;	// block being filled
	size_t used = 0;	// floats used in it
};
static smpArena_t s_smpArena[SMP_FRAMES];
static constexpr size_t SMP_ARENA_BLOCK = 256 * 1024;	// floats (1 MB)

static float* R_G2SmpAlloc(const size_t count)
{
	smpArena_t& a = s_smpArena[s_rsFrame];
	while (a.block < a.blocks.size() && a.used + count > a.sizes[a.block])
	{
		a.block++;
		a.used = 0;
	}
	if (a.block >= a.blocks.size())
	{
		const size_t size = (std::max)(SMP_ARENA_BLOCK, count);
		a.blocks.emplace_back(new float[size]);
		a.sizes.push_back(size);
		a.block = a.blocks.size() - 1;
		a.used = 0;
	}
	float* p = a.blocks[a.block].get() + a.used;
	a.used += count;
	return p;
}

// r_smp: the front end moves to frame buffer 'frame' (the back end has finished with it)
void R_G2SmpNewFrame(const int frame)
{
	s_rsFrame = frame;
	NextRSFrames[frame] = 0;
	s_smpArena[frame].block = 0;
	s_smpArena[frame].used = 0;
}

// r_smp: a gore piece's vertex data belongs to the game, which may free it while the render thread
// draws the frame - and the base surface writes its skinned vertices into it. Give the frame its own
// copy. Layout (RB_SurfaceGhoul): numVerts, numTris, numVerts vertex indexes, xyz[4][n], normal[4][n],
// st[2][n], indexes[3][numTris] - all 4 byte values.
static float* R_G2SmpGoreCopy(float* tex)
{
	if (!tex || !R_SmpActive())
	{
		return tex;
	}
	const auto header = reinterpret_cast<const int*>(tex);
	if (header[0] <= 0 || header[1] <= 0 || header[0] > SHADER_MAX_VERTEXES || header[1] > SHADER_MAX_INDEXES)
	{
		return tex;	// not what RB_SurfaceGhoul expects either
	}
	const size_t count = 2 + 11 * static_cast<size_t>(header[0]) + 3 * static_cast<size_t>(header[1]);
	float* copy = R_G2SmpAlloc(count);
	memcpy(copy, tex, count * sizeof(float));
	return copy;
}

/*

All bones should be an identity orientation to display the mesh exactly
as it is specified.

For all other frames, the bones represent the transformation from the
orientation of the bone in the base frame to the orientation in this
frame.

*/

/*
=============
R_ACullModel
=============
*/
static int R_GCullModel(const trRefEntity_t* ent)
{
	// scale the radius if need be
	float largestScale = ent->e.modelScale[0];

	if (ent->e.modelScale[1] > largestScale)
	{
		largestScale = ent->e.modelScale[1];
	}
	if (ent->e.modelScale[2] > largestScale)
	{
		largestScale = ent->e.modelScale[2];
	}
	if (!largestScale)
	{
		largestScale = 1;
	}

	// cull bounding sphere
	switch (R_CullLocalPointAndRadius(vec3_origin, ent->e.radius * largestScale))
	{
	case CULL_OUT:
		tr.pc.c_sphere_cull_md3_out++;
		return CULL_OUT;

	case CULL_IN:
		tr.pc.c_sphere_cull_md3_in++;
		return CULL_IN;

	case CULL_CLIP:
		tr.pc.c_sphere_cull_md3_clip++;
		return CULL_IN;
	default:;
	}
	return CULL_IN;
}

/*
=================
R_AComputeFogNum

=================
*/
static int R_GComputeFogNum(const trRefEntity_t* ent)
{
	if (tr.refdef.rdflags & RDF_NOWORLDMODEL)
	{
		return 0;
	}

	if (tr.refdef.doLAGoggles)
	{
		return tr.world->numfogs;
	}

	int partialFog = 0;
	for (int i = 1; i < tr.world->numfogs; i++)
	{
		const fog_t* fog = &tr.world->fogs[i];
		if (ent->e.origin[0] - ent->e.radius >= fog->bounds[0][0]
			&& ent->e.origin[0] + ent->e.radius <= fog->bounds[1][0]
			&& ent->e.origin[1] - ent->e.radius >= fog->bounds[0][1]
			&& ent->e.origin[1] + ent->e.radius <= fog->bounds[1][1]
			&& ent->e.origin[2] - ent->e.radius >= fog->bounds[0][2]
			&& ent->e.origin[2] + ent->e.radius <= fog->bounds[1][2])
		{
			//totally inside it
			return i;
		}
		if (ent->e.origin[0] - ent->e.radius >= fog->bounds[0][0] && ent->e.origin[1] - ent->e.radius >= fog->bounds[0][
			1] && ent->e.origin[2] - ent->e.radius >= fog->bounds[0][2] &&
				ent->e.origin[0] - ent->e.radius <= fog->bounds[1][0] && ent->e.origin[1] - ent->e.radius <= fog->bounds[1][
					1] && ent->e.origin[2] - ent->e.radius <= fog->bounds[1][2] ||
						ent->e.origin[0] + ent->e.radius >= fog->bounds[0][0] && ent->e.origin[1] + ent->e.radius >= fog->bounds[0][
							1] && ent->e.origin[2] + ent->e.radius >= fog->bounds[0][2] &&
								ent->e.origin[0] + ent->e.radius <= fog->bounds[1][0] && ent->e.origin[1] + ent->e.radius <= fog->bounds[1][
									1] && ent->e.origin[2] + ent->e.radius <= fog->bounds[1][2])
		{
			//partially inside it
			if (tr.refdef.fogIndex == i || R_FogParmsMatch(tr.refdef.fogIndex, i))
			{
				//take new one only if it's the same one that the viewpoint is in
				return i;
			}
			if (!partialFog)
			{
				//first partialFog
				partialFog = i;
			}
		}
	}
	//if nothing else, use the first partial fog you found
	return partialFog;
}

// work out lod for this entity.
static int G2_ComputeLOD(trRefEntity_t* ent, const model_t* currentModel, int lodBias)
{
	float flod = 0.0f;
	float projected_radius = 0.0f;

	if (currentModel->numLods < 2)
	{
		// model has only 1 LOD level, skip computations and bias
		return 0;
	}

	if (r_lodbias->integer > lodBias)
	{
		lodBias = r_lodbias->integer;
	}

	//**early out, it's going to be max lod
	if (lodBias >= currentModel->numLods)
	{
		return currentModel->numLods - 1;
	}

	// scale the radius if need be
	float largestScale = ent->e.modelScale[0];

	if (ent->e.modelScale[1] > largestScale)
	{
		largestScale = ent->e.modelScale[1];
	}
	if (ent->e.modelScale[2] > largestScale)
	{
		largestScale = ent->e.modelScale[2];
	}
	if (!largestScale)
	{
		largestScale = 1;
	}

	if ((projected_radius = ProjectRadius(0.75 * largestScale * ent->e.radius, ent->e.origin)) != 0)
		//we reduce the radius to make the LOD match other model types which use the actual bound box size
	{
		float lodscale = r_lodscale->value;
		if (lodscale > 20) lodscale = 20;
		flod = 1.0f - projected_radius * lodscale;
	}
	else
	{
		// object intersects near view plane, e.g. view weapon
		flod = 0;
	}

	flod *= currentModel->numLods;
	int lod = Q_ftol(flod);

	if (lod < 0)
	{
		lod = 0;
	}
	else if (lod >= currentModel->numLods)
	{
		lod = currentModel->numLods - 1;
	}

	lod += lodBias;

	if (lod >= currentModel->numLods)
		lod = currentModel->numLods - 1;
	if (lod < 0)
		lod = 0;

	return lod;
}
#else
#ifndef DEDICATED
static int s_rsFrame = 0;		// the frame buffer the front end is filling (always 0 without r_smp)

#ifdef _G2_GORE
// Ghoul2 surfaces queued for drawing this frame, reset by RB_SwapBuffers (R_ResetGhoul2RenderSurfaces).
// This used to be a ring of 2048 that was never reset: a frame with more ghoul2 surfaces than that
// (big battles, plus shadow surfaces) wrapped round and overwrote surfaces still queued, so models
// were drawn with other surfaces' meshes and bones. Now more blocks are added as needed; a block,
// once made, is kept and reused every frame, and pointers stay valid all frame.
constexpr int RENDER_SURFACE_BLOCK = 2048;
constexpr int MAX_RENDER_SURFACE_BLOCKS = 128;	// 262144 surfaces at most; past that it wraps as before
static std::vector<std::unique_ptr<CRenderableSurface[]>> RSBlocksFrames[SMP_FRAMES];	// r_smp: one set per frame buffer
static int NextRSFrames[SMP_FRAMES] = {};

static CRenderableSurface* AllocRS()
{
	auto& RSBlocks = RSBlocksFrames[s_rsFrame];
	int& NextRS = NextRSFrames[s_rsFrame];
	if (NextRS >= RENDER_SURFACE_BLOCK * MAX_RENDER_SURFACE_BLOCKS)
	{
		NextRS = 0;
	}
	const int block = NextRS / RENDER_SURFACE_BLOCK;
	if (block >= static_cast<int>(RSBlocks.size()))
	{
		RSBlocks.emplace_back(new CRenderableSurface[RENDER_SURFACE_BLOCK]);
	}
	CRenderableSurface* ret = &RSBlocks[block][NextRS % RENDER_SURFACE_BLOCK];
	ret->Init();
	NextRS++;
	return ret;
}

#endif

// called by RB_SwapBuffers: every surface queued this frame has been drawn
void R_ResetGhoul2RenderSurfaces()
{
#ifdef _G2_GORE
	NextRSFrames[s_rsFrame] = 0;
#endif
}

// r_smp: memory that lives as long as one frame buffer (skinned vertices, gore copies). Blocks are
// kept and reused; pointers stay valid until the same frame buffer is filled again.
struct smpArena_t
{
	std::vector<std::unique_ptr<float[]>> blocks;
	std::vector<size_t> sizes;
	size_t block = 0;	// block being filled
	size_t used = 0;	// floats used in it
};
static smpArena_t s_smpArena[SMP_FRAMES];
static constexpr size_t SMP_ARENA_BLOCK = 256 * 1024;	// floats (1 MB)

static float* R_G2SmpAlloc(const size_t count)
{
	smpArena_t& a = s_smpArena[s_rsFrame];
	while (a.block < a.blocks.size() && a.used + count > a.sizes[a.block])
	{
		a.block++;
		a.used = 0;
	}
	if (a.block >= a.blocks.size())
	{
		const size_t size = (std::max)(SMP_ARENA_BLOCK, count);
		a.blocks.emplace_back(new float[size]);
		a.sizes.push_back(size);
		a.block = a.blocks.size() - 1;
		a.used = 0;
	}
	float* p = a.blocks[a.block].get() + a.used;
	a.used += count;
	return p;
}

// r_smp: the front end moves to frame buffer 'frame' (the back end has finished with it)
void R_G2SmpNewFrame(const int frame)
{
	s_rsFrame = frame;
#ifdef _G2_GORE
	NextRSFrames[frame] = 0;
#endif
	s_smpArena[frame].block = 0;
	s_smpArena[frame].used = 0;
}

#ifdef _G2_GORE
// r_smp: a gore piece's vertex data belongs to the game, which may free it while the render thread
// draws the frame - and the base surface writes its skinned vertices into it. Give the frame its own
// copy. Layout (RB_SurfaceGhoul): numVerts, numTris, numVerts vertex indexes, xyz[4][n], normal[4][n],
// st[2][n], indexes[3][numTris] - all 4 byte values.
static float* R_G2SmpGoreCopy(float* tex)
{
	if (!tex || !R_SmpActive())
	{
		return tex;
	}
	const auto header = reinterpret_cast<const int*>(tex);
	if (header[0] <= 0 || header[1] <= 0 || header[0] > SHADER_MAX_VERTEXES || header[1] > SHADER_MAX_INDEXES)
	{
		return tex;	// not what RB_SurfaceGhoul expects either
	}
	const size_t count = 2 + 11 * static_cast<size_t>(header[0]) + 3 * static_cast<size_t>(header[1]);
	float* copy = R_G2SmpAlloc(count);
	memcpy(copy, tex, count * sizeof(float));
	return copy;
}
#endif

/*

All bones should be an identity orientation to display the mesh exactly
as it is specified.

For all other frames, the bones represent the transformation from the
orientation of the bone in the base frame to the orientation in this
frame.

*/

/*
=============
R_ACullModel
=============
*/
static int R_GCullModel(const trRefEntity_t* ent)
{
	// scale the radius if need be
	float largestScale = ent->e.modelScale[0];

	if (ent->e.modelScale[1] > largestScale)
	{
		largestScale = ent->e.modelScale[1];
	}
	if (ent->e.modelScale[2] > largestScale)
	{
		largestScale = ent->e.modelScale[2];
	}
	if (!largestScale)
	{
		largestScale = 1;
	}

	// cull bounding sphere
	switch (R_CullLocalPointAndRadius(vec3_origin, ent->e.radius * largestScale))
	{
	case CULL_OUT:
		tr.pc.c_sphere_cull_md3_out++;
		return CULL_OUT;

	case CULL_IN:
		tr.pc.c_sphere_cull_md3_in++;
		return CULL_IN;

	case CULL_CLIP:
		tr.pc.c_sphere_cull_md3_clip++;
		return CULL_IN;
	default:;
	}
	return CULL_IN;
}

/*
=================
R_AComputeFogNum

=================
*/
static int R_GComputeFogNum(const trRefEntity_t* ent)
{
	int j = 0;

	if (tr.refdef.rdflags & RDF_NOWORLDMODEL)
	{
		return 0;
	}

	for (int i = 1; i < tr.world->numfogs; i++)
	{
		const fog_t* fog = &tr.world->fogs[i];
		for (j = 0; j < 3; j++)
		{
			if (ent->e.origin[j] - ent->e.radius >= fog->bounds[1][j])
			{
				break;
			}
			if (ent->e.origin[j] + ent->e.radius <= fog->bounds[0][j])
			{
				break;
			}
		}
		if (j == 3)
		{
			return i;
		}
	}

	return 0;
}

// work out lod for this entity.
static int G2_ComputeLOD(trRefEntity_t* ent, const model_t* currentModel, int lodBias)
{
	float flod = 0.0f;
	float projectedRadius = 0.0f;

	if (currentModel->numLods < 2)
	{
		// model has only 1 LOD level, skip computations and bias
		return 0;
	}

	if (r_lodbias->integer > lodBias)
	{
		lodBias = r_lodbias->integer;
	}

	// scale the radius if need be
	float largestScale = ent->e.modelScale[0];

	if (ent->e.modelScale[1] > largestScale)
	{
		largestScale = ent->e.modelScale[1];
	}
	if (ent->e.modelScale[2] > largestScale)
	{
		largestScale = ent->e.modelScale[2];
	}
	if (!largestScale)
	{
		largestScale = 1;
	}

	if ((projectedRadius = ProjectRadius(0.75 * largestScale * ent->e.radius, ent->e.origin)) != 0)
		//we reduce the radius to make the LOD match other model types which use the actual bound box size
	{
		float lodscale = r_lodscale->value + r_autolodscalevalue->value;
		if (lodscale > 20)
		{
			lodscale = 20;
		}
		else if (lodscale < 0)
		{
			lodscale = 0;
		}
		flod = 1.0f - projectedRadius * lodscale;
	}
	else
	{
		// object intersects near view plane, e.g. view weapon
		flod = 0;
	}
	flod *= currentModel->numLods;
	int lod = Q_ftol(flod);

	if (lod < 0)
	{
		lod = 0;
	}
	else if (lod >= currentModel->numLods)
	{
		lod = currentModel->numLods - 1;
	}

	lod += lodBias;

	if (lod >= currentModel->numLods)
		lod = currentModel->numLods - 1;
	if (lod < 0)
		lod = 0;

	return lod;
}
#else
#ifdef _G2_GORE
#define MAX_RENDER_SURFACES (2048)
static CRenderableSurface RSStorage[MAX_RENDER_SURFACES];
static unsigned int NextRS = 0;

static CRenderableSurface* AllocRS()
{
	CRenderableSurface* ret = &RSStorage[NextRS];
	ret->Init();
	NextRS++;
	NextRS %= MAX_RENDER_SURFACES;
	return ret;
}
#endif
#endif

//======================================================================
//
// Bone Manipulation code

static void G2_CreateQuaterion(const mdxaBone_t* mat, vec4_t quat)
{
	// this is revised for the 3x4 matrix we use in G2.
	const float t = 1 + mat->matrix[0][0] + mat->matrix[1][1] + mat->matrix[2][2];
	float s = 0.0f;

	//If the trace of the matrix is greater than zero, then
	//perform an "instant" calculation.
	//Important note wrt. rouning errors:
	//Test if ( T > 0.00000001 ) to avoid large distortions!
	if (t > 0.00000001)
	{
		s = sqrt(t) * 2;
		quat[0] = (mat->matrix[1][2] - mat->matrix[2][1]) / s;
		quat[1] = (mat->matrix[2][0] - mat->matrix[0][2]) / s;
		quat[2] = (mat->matrix[0][1] - mat->matrix[1][0]) / s;
		quat[3] = 0.25 * s;
	}
	else
	{
		//If the trace of the matrix is equal to zero then identify
		//which major diagonal element has the greatest value.

		//Depending on this, calculate the following:

		if (mat->matrix[0][0] > mat->matrix[1][1] && mat->matrix[0][0] > mat->matrix[2][2])
		{
			// Column 0:
			s = sqrt(1.0 + mat->matrix[0][0] - mat->matrix[1][1] - mat->matrix[2][2]) * 2;
			quat[0] = 0.25 * s;
			quat[1] = (mat->matrix[0][1] + mat->matrix[1][0]) / s;
			quat[2] = (mat->matrix[2][0] + mat->matrix[0][2]) / s;
			quat[3] = (mat->matrix[1][2] - mat->matrix[2][1]) / s;
		}
		else if (mat->matrix[1][1] > mat->matrix[2][2])
		{
			// Column 1:
			s = sqrt(1.0 + mat->matrix[1][1] - mat->matrix[0][0] - mat->matrix[2][2]) * 2;
			quat[0] = (mat->matrix[0][1] + mat->matrix[1][0]) / s;
			quat[1] = 0.25 * s;
			quat[2] = (mat->matrix[1][2] + mat->matrix[2][1]) / s;
			quat[3] = (mat->matrix[2][0] - mat->matrix[0][2]) / s;
		}
		else
		{
			// Column 2:
			s = sqrt(1.0 + mat->matrix[2][2] - mat->matrix[0][0] - mat->matrix[1][1]) * 2;
			quat[0] = (mat->matrix[2][0] + mat->matrix[0][2]) / s;
			quat[1] = (mat->matrix[1][2] + mat->matrix[2][1]) / s;
			quat[2] = 0.25 * s;
			quat[3] = (mat->matrix[0][1] - mat->matrix[1][0]) / s;
		}
	}
}

static void G2_CreateMatrixFromQuaterion(mdxaBone_t* mat, vec4_t quat)
{
	const float xx = quat[0] * quat[0];
	const float xy = quat[0] * quat[1];
	const float xz = quat[0] * quat[2];
	const float xw = quat[0] * quat[3];

	const float yy = quat[1] * quat[1];
	const float yz = quat[1] * quat[2];
	const float yw = quat[1] * quat[3];

	const float zz = quat[2] * quat[2];
	const float zw = quat[2] * quat[3];

	mat->matrix[0][0] = 1 - 2 * (yy + zz);
	mat->matrix[1][0] = 2 * (xy - zw);
	mat->matrix[2][0] = 2 * (xz + yw);

	mat->matrix[0][1] = 2 * (xy + zw);
	mat->matrix[1][1] = 1 - 2 * (xx + zz);
	mat->matrix[2][1] = 2 * (yz - xw);

	mat->matrix[0][2] = 2 * (xz - yw);
	mat->matrix[1][2] = 2 * (yz + xw);
	mat->matrix[2][2] = 1 - 2 * (xx + yy);

	mat->matrix[0][3] = mat->matrix[1][3] = mat->matrix[2][3] = 0;
}
#endif

// nasty little matrix multiply going on here..
void Multiply_3x4Matrix(mdxaBone_t* out, const mdxaBone_t* in2, const mdxaBone_t* in)
{
	// first row of out
	out->matrix[0][0] = in2->matrix[0][0] * in->matrix[0][0] + in2->matrix[0][1] * in->matrix[1][0] + in2->matrix[0][2]
		* in->matrix[2][0];
	out->matrix[0][1] = in2->matrix[0][0] * in->matrix[0][1] + in2->matrix[0][1] * in->matrix[1][1] + in2->matrix[0][2]
		* in->matrix[2][1];
	out->matrix[0][2] = in2->matrix[0][0] * in->matrix[0][2] + in2->matrix[0][1] * in->matrix[1][2] + in2->matrix[0][2]
		* in->matrix[2][2];
	out->matrix[0][3] = in2->matrix[0][0] * in->matrix[0][3] + in2->matrix[0][1] * in->matrix[1][3] + in2->matrix[0][2]
		* in->matrix[2][3] + in2->matrix[0][3];
	// second row of outf out
	out->matrix[1][0] = in2->matrix[1][0] * in->matrix[0][0] + in2->matrix[1][1] * in->matrix[1][0] + in2->matrix[1][2]
		* in->matrix[2][0];
	out->matrix[1][1] = in2->matrix[1][0] * in->matrix[0][1] + in2->matrix[1][1] * in->matrix[1][1] + in2->matrix[1][2]
		* in->matrix[2][1];
	out->matrix[1][2] = in2->matrix[1][0] * in->matrix[0][2] + in2->matrix[1][1] * in->matrix[1][2] + in2->matrix[1][2]
		* in->matrix[2][2];
	out->matrix[1][3] = in2->matrix[1][0] * in->matrix[0][3] + in2->matrix[1][1] * in->matrix[1][3] + in2->matrix[1][2]
		* in->matrix[2][3] + in2->matrix[1][3];
	// third row of out  out
	out->matrix[2][0] = in2->matrix[2][0] * in->matrix[0][0] + in2->matrix[2][1] * in->matrix[1][0] + in2->matrix[2][2]
		* in->matrix[2][0];
	out->matrix[2][1] = in2->matrix[2][0] * in->matrix[0][1] + in2->matrix[2][1] * in->matrix[1][1] + in2->matrix[2][2]
		* in->matrix[2][1];
	out->matrix[2][2] = in2->matrix[2][0] * in->matrix[0][2] + in2->matrix[2][1] * in->matrix[1][2] + in2->matrix[2][2]
		* in->matrix[2][2];
	out->matrix[2][3] = in2->matrix[2][0] * in->matrix[0][3] + in2->matrix[2][1] * in->matrix[1][3] + in2->matrix[2][2]
		* in->matrix[2][3] + in2->matrix[2][3];
}
static int G2_GetBonePoolIndex(const mdxaHeader_t* pMDXAHeader, const int iFrameIn, const int iBoneIn)
{
	if (!pMDXAHeader)
	{
#ifdef _DEBUG
#ifdef SP_GAME
		if (!qjobs::OnWorkerThread())	// bones can be worked out on job workers: the console is main thread only
			Com_Printf("Debug: G2_GetBonePoolIndex - pMDXAHeader was NULL\n");
#else
#ifndef DEDICATED
		if (!qjobs::OnWorkerThread())	// bones can be worked out on job workers: the console is main thread only
			Com_Printf("Debug: G2_GetBonePoolIndex - pMDXAHeader was NULL\n");
#else
		Com_Printf("Debug: G2_GetBonePoolIndex - pMDXAHeader was NULL\n");
#endif
#endif
#endif
		return 0;
	}

	int iFrame = iFrameIn;
	int iBone = iBoneIn;

	// ------------------------------------------------------------
	// Validate and clamp iFrame
	// ------------------------------------------------------------
	if (iFrame < 0 || iFrame >= pMDXAHeader->numFrames)
	{
#ifdef _DEBUG
#ifdef SP_GAME
		if (!qjobs::OnWorkerThread())	// bones can be worked out on job workers: the console is main thread only
			Com_Printf("Debug: G2_GetBonePoolIndex - iFrame %d out of range (0..%d). Clamping.\n", iFrame, pMDXAHeader->numFrames - 1);
#else
#ifndef DEDICATED
		if (!qjobs::OnWorkerThread())	// bones can be worked out on job workers: the console is main thread only
			Com_Printf("Debug: G2_GetBonePoolIndex - iFrame %d out of range (0..%d). Clamping.\n", iFrame, pMDXAHeader->numFrames - 1);
#else
		Com_Printf("Debug: G2_GetBonePoolIndex - iFrame %d out of range (0..%d). Clamping.\n", iFrame, pMDXAHeader->numFrames - 1);
#endif
#endif
#endif
		if (iFrame < 0)
		{
			iFrame = 0;
		}
		else
		{
			iFrame = pMDXAHeader->numFrames - 1;
		}
	}

	// ------------------------------------------------------------
	// Validate and clamp iBone
	// ------------------------------------------------------------
	if (iBone < 0 || iBone >= pMDXAHeader->numBones)
	{
#ifdef _DEBUG
#ifdef SP_GAME
		if (!qjobs::OnWorkerThread())	// bones can be worked out on job workers: the console is main thread only
			Com_Printf("Debug: G2_GetBonePoolIndex - iBone %d out of range (0..%d). Clamping.\n", iBone, pMDXAHeader->numBones - 1);
#else
#ifndef DEDICATED
		if (!qjobs::OnWorkerThread())	// bones can be worked out on job workers: the console is main thread only
			Com_Printf("Debug: G2_GetBonePoolIndex - iBone %d out of range (0..%d). Clamping.\n", iBone, pMDXAHeader->numBones - 1);
#else
		Com_Printf("Debug: G2_GetBonePoolIndex - iBone %d out of range (0..%d). Clamping.\n", iBone, pMDXAHeader->numBones - 1);
#endif
#endif
#endif
		if (iBone < 0)
		{
			iBone = 0;
		}
		else
		{
			iBone = pMDXAHeader->numBones - 1;
		}
	}

	// ------------------------------------------------------------
	// Compute index safely
	// ------------------------------------------------------------
	const int iOffsetToIndex =
		iFrame * pMDXAHeader->numBones * 3 +
		iBone * 3;

	const byte* base = reinterpret_cast<const byte*>(pMDXAHeader);
	const mdxaIndex_t* pIndex =
		reinterpret_cast<const mdxaIndex_t*>(base + pMDXAHeader->ofsFrames + iOffsetToIndex);

	// ------------------------------------------------------------
	// Return packed index
	// ------------------------------------------------------------
	return (pIndex->iIndex[2] << 16) |
		(pIndex->iIndex[1] << 8) |
		pIndex->iIndex[0];
}

/*static inline*/
#ifdef SP_GAME
static void UnCompressBone(float mat[3][4], const int iBoneIndex, const mdxaHeader_t* p_mdxa_header, const int iFrame)
{
	const mdxaCompQuatBone_t* pCompBonePool = reinterpret_cast<mdxaCompQuatBone_t*>((byte*)p_mdxa_header + p_mdxa_header->ofsCompBonePool);
	MC_UnCompressQuat(mat, pCompBonePool[G2_GetBonePoolIndex(p_mdxa_header, iFrame, iBoneIndex)].Comp);
#else
static void UnCompressBone(float mat[3][4], const int iBoneIndex, const mdxaHeader_t* pMDXAHeader, const int iFrame)
{
#ifndef DEDICATED
	const mdxaCompQuatBone_t* pCompBonePool = (mdxaCompQuatBone_t*)((byte*)pMDXAHeader + pMDXAHeader->ofsCompBonePool);
#else
	const mdxaCompQuatBone_t* pCompBonePool = reinterpret_cast<mdxaCompQuatBone_t*>((byte*)pMDXAHeader + pMDXAHeader->ofsCompBonePool);
#endif
	MC_UnCompressQuat(mat, pCompBonePool[G2_GetBonePoolIndex(pMDXAHeader, iFrame, iBoneIndex)].Comp);
#endif
}

#define DEBUG_G2_TIMING (0)
#define DEBUG_G2_TIMING_RENDER_ONLY (1)

/*
====================
G2_TimingModel (rd-vanilla)

Safely computes animation timing for a bone:
- Replaces asserts with debug prints + clamping.
- Keeps original behaviour for valid data.
- Prevents crashes when start/end/current/new frames go out of range.
====================
*/
void G2_TimingModel(
	boneInfo_t& bone,
	const int current_time,
	const int numFramesInFile,
	int& currentFrame,
	int& newFrame,
	float& lerp)
{
	// --------------------------------------------------------
	// Validate and clamp start/end frames to valid range
	// --------------------------------------------------------
	if (bone.startFrame < 0 || bone.startFrame > numFramesInFile)
	{
		if (bone.startFrame < 0)
		{
			bone.startFrame = 0;
		}
		else
		{
			bone.startFrame = numFramesInFile - 1;
		}
	}

	if (bone.endFrame < 0 || bone.endFrame > numFramesInFile)
	{
		if (bone.endFrame < 0)
		{
			bone.endFrame = 0;
		}
		else
		{
			bone.endFrame = numFramesInFile - 1;
		}
	}

	// --------------------------------------------------------
	// Compute time in "frames" based on animSpeed and startTime
	// --------------------------------------------------------
	const float animSpeed = bone.animSpeed;
	float       time = 0.0f;

	if (bone.pauseTime != 0)
	{
		time = (bone.pauseTime - bone.startTime) / 50.0f;
	}
	else
	{
		time = (current_time - bone.startTime) / 50.0f;
	}

	if (time < 0.0f)
	{
		time = 0.0f;
	}

	float newFrame_g = bone.startFrame + time * animSpeed;

	const int   animSize = bone.endFrame - bone.startFrame;
	const float endFrame = static_cast<float>(bone.endFrame);

	// --------------------------------------------------------
	// Non-zero length animation
	// --------------------------------------------------------
	if (animSize != 0)
	{
		// Did we run off the end?
		if ((animSpeed > 0.0f && newFrame_g > endFrame - 1.0f) ||
			(animSpeed < 0.0f && newFrame_g < endFrame + 1.0f))
		{
			// We ran off the end; decide what to do.
			if ((bone.flags & BONE_ANIM_OVERRIDE_LOOP) != 0)
			{
				// Looping animation.
				if (animSpeed < 0.0f)
				{
					// Reverse loop (rarely used).

					// Virtual frame near end?
					if (newFrame_g < endFrame + 1.0f && newFrame_g >= endFrame)
					{
						lerp = (endFrame + 1.0f) - newFrame_g;

						currentFrame = static_cast<int>(endFrame);
						if (currentFrame < 0 || currentFrame >= numFramesInFile)
						{
							if (currentFrame < 0)
							{
								currentFrame = 0;
							}
							else
							{
								currentFrame = numFramesInFile - 1;
							}
						}

						newFrame = bone.startFrame;
						if (newFrame < 0 || newFrame >= numFramesInFile)
						{
							if (newFrame < 0)
							{
								newFrame = 0;
							}
							else
							{
								newFrame = numFramesInFile - 1;
							}
						}
					}
					else
					{
						if (newFrame_g <= endFrame + 1.0f)
						{
							newFrame_g =
								endFrame +
								static_cast<float>(fmod(newFrame_g - endFrame,
									static_cast<double>(animSize))) -
								static_cast<float>(animSize);
						}

						lerp = ceilf(newFrame_g) - newFrame_g;

						currentFrame = static_cast<int>(ceilf(newFrame_g));
						if (currentFrame < 0 || currentFrame >= numFramesInFile)
						{
							if (currentFrame < 0)
							{
								currentFrame = 0;
							}
							else
							{
								currentFrame = numFramesInFile - 1;
							}
						}

						if (currentFrame <= static_cast<int>(endFrame + 1.0f))
						{
							newFrame = bone.startFrame;
						}
						else
						{
							newFrame = currentFrame - 1;
						}

						if (newFrame < 0 || newFrame >= numFramesInFile)
						{
							if (newFrame < 0)
							{
								newFrame = 0;
							}
							else
							{
								newFrame = numFramesInFile - 1;
							}
						}
					}
				}
				else
				{
					// Forward loop.
					if (newFrame_g > endFrame - 1.0f && newFrame_g < endFrame)
					{
						lerp = newFrame_g - static_cast<float>(static_cast<int>(newFrame_g));

						currentFrame = static_cast<int>(newFrame_g);
						if (currentFrame < 0 || currentFrame >= numFramesInFile)
						{
							if (currentFrame < 0)
							{
								currentFrame = 0;
							}
							else
							{
								currentFrame = numFramesInFile - 1;
							}
						}

						newFrame = bone.startFrame;
						if (newFrame < 0 || newFrame >= numFramesInFile)
						{
							if (newFrame < 0)
							{
								newFrame = 0;
							}
							else
							{
								newFrame = numFramesInFile - 1;
							}
						}
					}
					else
					{
						if (newFrame_g >= endFrame)
						{
							newFrame_g =
								endFrame +
								static_cast<float>(fmod(newFrame_g - endFrame,
									static_cast<double>(animSize))) -
								static_cast<float>(animSize);
						}

						lerp = newFrame_g - static_cast<float>(static_cast<int>(newFrame_g));

						currentFrame = static_cast<int>(newFrame_g);
						if (currentFrame < 0 || currentFrame >= numFramesInFile)
						{
							if (currentFrame < 0)
							{
								currentFrame = 0;
							}
							else
							{
								currentFrame = numFramesInFile - 1;
							}
						}

						if (newFrame_g >= endFrame - 1.0f)
						{
							newFrame = bone.startFrame;
						}
						else
						{
							newFrame = currentFrame + 1;
						}

						if (newFrame < 0 || newFrame >= numFramesInFile)
						{
							if (newFrame < 0)
							{
								newFrame = 0;
							}
							else
							{
								newFrame = numFramesInFile - 1;
							}
						}
					}
				}
			}
			else
			{
				// Non-looping animation.
				if ((bone.flags & BONE_ANIM_OVERRIDE_FREEZE) == BONE_ANIM_OVERRIDE_FREEZE)
				{
					if (animSpeed > 0.0f)
					{
						currentFrame = bone.endFrame - 1;
					}
					else
					{
						currentFrame = bone.endFrame + 1;
					}

					if (currentFrame < 0 || currentFrame >= numFramesInFile)
					{
						if (currentFrame < 0)
						{
							currentFrame = 0;
						}
						else
						{
							currentFrame = numFramesInFile - 1;
						}
					}

					newFrame = currentFrame;
					lerp = 0.0f;
				}
				else
				{
					bone.flags &= ~(BONE_ANIM_TOTAL);
				}
			}
		}
		else
		{
			// Still within the animation range.
			if (animSpeed > 0.0f)
			{
				currentFrame = static_cast<int>(newFrame_g);
				lerp = newFrame_g - static_cast<float>(currentFrame);

				if (currentFrame < 0 || currentFrame >= numFramesInFile)
				{
					if (currentFrame < 0)
					{
						currentFrame = 0;
					}
					else
					{
						currentFrame = numFramesInFile - 1;
					}
				}

				newFrame = currentFrame + 1;

				if (newFrame >= static_cast<int>(endFrame))
				{
					if ((bone.flags & BONE_ANIM_OVERRIDE_LOOP) != 0)
					{
						newFrame = bone.startFrame;
					}
					else
					{
						newFrame = bone.endFrame - 1;
					}
				}

				if (newFrame < 0 || newFrame >= numFramesInFile)
				{
					if (newFrame < 0)
					{
						newFrame = 0;
					}
					else
					{
						newFrame = numFramesInFile - 1;
					}
				}
			}
			else
			{
				lerp = ceilf(newFrame_g) - newFrame_g;

				currentFrame = static_cast<int>(ceilf(newFrame_g));

				if (currentFrame > bone.startFrame)
				{
					currentFrame = bone.startFrame;
					newFrame = currentFrame;
					lerp = 0.0f;
				}
				else
				{
					newFrame = currentFrame - 1;

					if (newFrame < endFrame + 1.0f)
					{
						if ((bone.flags & BONE_ANIM_OVERRIDE_LOOP) != 0)
						{
							newFrame = bone.startFrame;
						}
						else
						{
							newFrame = bone.endFrame + 1;
						}
					}
				}

				if (currentFrame < 0 || currentFrame >= numFramesInFile)
				{
					if (currentFrame < 0)
					{
						currentFrame = 0;
					}
					else
					{
						currentFrame = numFramesInFile - 1;
					}
				}

				if (newFrame < 0 || newFrame >= numFramesInFile)
				{
					if (newFrame < 0)
					{
						newFrame = 0;
					}
					else
					{
						newFrame = numFramesInFile - 1;
					}
				}
			}
		}
	}
	else
	{
		// ----------------------------------------------------
		// Zero-length animation (startFrame == endFrame)
		// ----------------------------------------------------
		if (animSpeed < 0.0f)
		{
			currentFrame = bone.endFrame + 1;
		}
		else
		{
			currentFrame = bone.endFrame - 1;
		}

		if (currentFrame < 0)
		{
			currentFrame = 0;
		}
		else if (currentFrame >= numFramesInFile)
		{
			currentFrame = numFramesInFile - 1;
		}

		newFrame = currentFrame;
		lerp = 0.0f;
	}

	// --------------------------------------------------------
	// Final safety clamps (replacing final asserts)
	// --------------------------------------------------------
	if (currentFrame < 0 || currentFrame >= numFramesInFile)
	{
		if (currentFrame < 0)
		{
			currentFrame = 0;
		}
		else
		{
			currentFrame = numFramesInFile - 1;
		}
	}

	if (newFrame < 0 || newFrame >= numFramesInFile)
	{
		if (newFrame < 0)
		{
			newFrame = 0;
		}
		else
		{
			newFrame = numFramesInFile - 1;
		}
	}

	if (lerp < 0.0f || lerp > 1.0f)
	{
		if (lerp < 0.0f)
		{
			lerp = 0.0f;
		}
		else
		{
			lerp = 1.0f;
		}
	}
}

#ifndef SP_GAME
#ifdef _RAG_PRINT_TEST
void G2_RagPrintMatrix(mdxaBone_t* mat);
#endif
#endif

//basically construct a seperate skeleton with full hierarchy to store a matrix
//off which will give us the desired settling position given the frame in the skeleton
//that should be used -rww
int G2_Add_Bone(const model_t* mod, boneInfo_v& blist, const char* boneName);
#ifdef SP_GAME
int G2_Find_Bone(const CGhoul2Info* ghlInfo, const boneInfo_v& blist, const char* boneName);
#else
int G2_Find_Bone(const model_t* mod, const boneInfo_v& blist, const char* boneName);
#endif

void G2_RagGetAnimMatrix(CGhoul2Info& ghoul2, const int boneNum, mdxaBone_t& matrix, const int frame)
{
#ifdef SP_GAME
	mdxaBone_t anim_matrix{};
#else
	mdxaBone_t animMatrix{};
#endif
	mdxaSkel_t* skel = nullptr;
	mdxaSkelOffsets_t* offsets = nullptr;
	int parent = 0;
#ifdef SP_GAME
	int b_list_index = 0;
#else
	int bListIndex = 0;
#endif
#ifdef _RAG_PRINT_TEST
	bool actuallySet = false;
#endif

	assert(ghoul2.mBoneCache);
	assert(ghoul2.animModel);

#ifdef SP_GAME
	offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)ghoul2.mBoneCache->header + sizeof(mdxaHeader_t));
	skel = reinterpret_cast<mdxaSkel_t*>((byte*)ghoul2.mBoneCache->header + sizeof(mdxaHeader_t) + offsets->offsets[boneNum]);

	//find/add the bone in the list
	if (!skel->name[0])
	{
		b_list_index = -1;
	}
	else
	{
		b_list_index = G2_Find_Bone(&ghoul2, ghoul2.mBlist, skel->name);
		if (b_list_index == -1)
		{
#ifdef _RAG_PRINT_TEST
			Com_Printf("Attempting to add %s\n", skel->name);
#endif
			b_list_index = G2_Add_Bone(ghoul2.animModel, ghoul2.mBlist, skel->name);
		}
	}

	assert(b_list_index != -1);

	boneInfo_t& bone = ghoul2.mBlist[b_list_index];
#else
#ifndef DEDICATED
	offsets = (mdxaSkelOffsets_t*)((byte*)ghoul2.mBoneCache->header + sizeof(mdxaHeader_t));
	skel = (mdxaSkel_t*)((byte*)ghoul2.mBoneCache->header + sizeof(mdxaHeader_t) + offsets->offsets[boneNum]);
#else
	offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)ghoul2.mBoneCache->header + sizeof(mdxaHeader_t));
	skel = reinterpret_cast<mdxaSkel_t*>((byte*)ghoul2.mBoneCache->header + sizeof(mdxaHeader_t) + offsets->offsets[boneNum]);
#endif

	//find/add the bone in the list
	if (!skel->name[0])
	{
		bListIndex = -1;
	}
	else
	{
		bListIndex = G2_Find_Bone(ghoul2.animModel, ghoul2.mBlist, skel->name);
		if (bListIndex == -1)
		{
#ifdef _RAG_PRINT_TEST
#ifndef DEDICATED
			ri.Printf(PRINT_ALL, "Attempting to add %s\n", skel->name);
#else
			Com_Printf("Attempting to add %s\n", skel->name);
#endif
#endif
			bListIndex = G2_Add_Bone(ghoul2.animModel, ghoul2.mBlist, skel->name);
		}
	}

	assert(bListIndex != -1);

	boneInfo_t& bone = ghoul2.mBlist[bListIndex];
#endif

	if (bone.hasAnimFrameMatrix == frame)
	{
		//already calculated so just grab it
		matrix = bone.animFrameMatrix;
		return;
	}

	//get the base matrix for the specified frame
#ifdef SP_GAME
	UnCompressBone(anim_matrix.matrix, boneNum, ghoul2.mBoneCache->header, frame);
#else
	UnCompressBone(animMatrix.matrix, boneNum, ghoul2.mBoneCache->header, frame);
#endif

	parent = skel->parent;
	if (boneNum > 0 && parent > -1)
	{
#ifdef SP_GAME
		int parent_blist_index = 0;
#else
		int parentBlistIndex = 0;
#endif
		//recursively call to assure all parent matrices are set up
		G2_RagGetAnimMatrix(ghoul2, parent, matrix, frame);

		//assign the new skel ptr for our parent
#ifdef SP_GAME
		auto pskel = reinterpret_cast<mdxaSkel_t*>((byte*)ghoul2.mBoneCache->header + sizeof(mdxaHeader_t) + offsets->offsets[
			parent]);

		//taking bone matrix for the skeleton frame and parent's animFrameMatrix into account, determine our final animFrameMatrix
		if (!pskel->name[0])
		{
			parent_blist_index = -1;
		}
		else
		{
			parent_blist_index = G2_Find_Bone(&ghoul2, ghoul2.mBlist, pskel->name);
			if (parent_blist_index == -1)
			{
				parent_blist_index = G2_Add_Bone(ghoul2.animModel, ghoul2.mBlist, pskel->name);
			}
		}

		assert(parent_blist_index != -1);

		const boneInfo_t& pbone = ghoul2.mBlist[parent_blist_index];
#else
#ifndef DEDICATED
		auto* pskel = (mdxaSkel_t*)((byte*)ghoul2.mBoneCache->header + sizeof(mdxaHeader_t) + offsets->offsets[
			parent]);
#else
		auto pskel = reinterpret_cast<mdxaSkel_t*>((byte*)ghoul2.mBoneCache->header + sizeof(mdxaHeader_t) + offsets->offsets[
			parent]);
#endif

		//taking bone matrix for the skeleton frame and parent's animFrameMatrix into account, determine our final animFrameMatrix
		if (!pskel->name[0])
		{
			parentBlistIndex = -1;
		}
		else
		{
			parentBlistIndex = G2_Find_Bone(ghoul2.animModel, ghoul2.mBlist, pskel->name);
			if (parentBlistIndex == -1)
			{
				parentBlistIndex = G2_Add_Bone(ghoul2.animModel, ghoul2.mBlist, pskel->name);
			}
		}

		assert(parentBlistIndex != -1);

#ifndef DEDICATED
		const boneInfo_t& pbone = ghoul2.mBlist[parentBlistIndex];
#else
		boneInfo_t& pbone = ghoul2.mBlist[parentBlistIndex];
#endif
#endif

		assert(pbone.hasAnimFrameMatrix == frame); //this should have been calc'd in the recursive call

#ifdef SP_GAME
		Multiply_3x4Matrix(&bone.animFrameMatrix, &pbone.animFrameMatrix, &anim_matrix);

#ifdef _RAG_PRINT_TEST
		if (parentBlistIndex != -1 && bListIndex != -1)
		{
			actuallySet = true;
		}
		else
		{
			Com_Printf("BAD LIST INDEX: %s, %s [%i]\n", skel->name, pskel->name, parent);
		}
#endif
	}
	else
	{
		//root
		Multiply_3x4Matrix(&bone.animFrameMatrix, &ghoul2.mBoneCache->rootMatrix, &anim_matrix);
#else
		Multiply_3x4Matrix(&bone.animFrameMatrix, &pbone.animFrameMatrix, &animMatrix);

#ifdef _RAG_PRINT_TEST
		if (parentBlistIndex != -1 && bListIndex != -1)
		{
			actuallySet = true;
		}
		else
		{
#ifndef DEDICATED
			ri.Printf(PRINT_ALL, "BAD LIST INDEX: %s, %s [%i]\n", skel->name, pskel->name, parent);
#else
			Com_Printf("BAD LIST INDEX: %s, %s [%i]\n", skel->name, pskel->name, parent);
#endif
		}
#endif
	}
	else
	{
		//root
		Multiply_3x4Matrix(&bone.animFrameMatrix, &ghoul2.mBoneCache->rootMatrix, &animMatrix);
#endif
#ifdef _RAG_PRINT_TEST
		if (bListIndex != -1)
		{
			actuallySet = true;
		}
		else
		{
#ifdef SP_GAME
			Com_Printf("BAD LIST INDEX: %s\n", skel->name);
#else
#ifndef DEDICATED
			ri.Printf(PRINT_ALL, "BAD LIST INDEX: %s\n", skel->name);
#else
			Com_Printf("BAD LIST INDEX: %s\n", skel->name);
#endif
#endif
		}
#endif
		//bone.animFrameMatrix = ghoul2.mBoneCache->mFinalBones[boneNum].boneMatrix;
		//Maybe use this for the root, so that the orientation is in sync with the current
		//root matrix? However this would require constant recalculation of this base
		//skeleton which I currently do not want.
	}

	//never need to figure it out again
	bone.hasAnimFrameMatrix = frame;

#ifdef _RAG_PRINT_TEST
	if (!actuallySet)
	{
#ifdef SP_GAME
		Com_Printf("SET FAILURE\n");
#else
#ifndef DEDICATED
		ri.Printf(PRINT_ALL, "SET FAILURE\n");
#else
		Com_Printf("SET FAILURE\n");
#endif
		G2_RagPrintMatrix(&bone.animFrameMatrix);
#endif
	}
#endif

	matrix = bone.animFrameMatrix;
}

#ifdef SP_GAME
// transform each individual bone's information - making sure to use any override information provided, both for angles and for animations, as
// well as multiplying each bone's matrix by it's parents matrix
// (MD team) A blend whose old loop runs on (BONE_ANIM_BLEND_RUNNING - the game marks a change between two walk / run
// cycles). Ghoul2 blends from ONE frame of the old animation: it stood still for the whole blend, the legs mixed a frozen
// pose into the moving one. For such a blend the old loop's frames, speed and the time it was at its blend frame are
// kept here - not in boneInfo_t, which the save game writes as it is - and the blend takes the old loop's frame at the
// drawing time. Keyed by the bone entry; an entry that no longer matches its bone (the list moved, another blend began)
// is not used: that blend holds its frame as before.
static constexpr int G2_BLEND_RUNNING_FLAG = 0x10000; // = BONE_ANIM_BLEND_RUNNING (code/game/ghoul2_shared.h)
struct G2RunningBlend
{
	const boneInfo_t* bone;
	int boneNumber;
	float blendFrame; // the bone's blendFrame when the entry was made: the check that it is still this blend
	int startFrame;   // the old loop
	int endFrame;
	float animSpeed;  // frames per 50 ms
	int refTime;      // the old loop was at refFrame at refTime
	float refFrame;
};
static G2RunningBlend g2RunningBlends[256];

void G2_ForgetRunningBlend(const boneInfo_t& bone)
{
	for (G2RunningBlend& e : g2RunningBlends)
	{
		if (e.bone == &bone)
		{
			e.bone = nullptr;
		}
	}
}

void G2_NoteRunningBlend(const boneInfo_t& bone, const int startFrame, const int endFrame, const float animSpeed,
	const int refTime, const float refFrame)
{
	G2RunningBlend* slot = nullptr;
	for (G2RunningBlend& e : g2RunningBlends)
	{
		if (e.bone == &bone)
		{
			slot = &e;
			break;
		}
	}
	if (!slot)
	{
		// a free entry, or one whose blend is long over (no blend lasts 2 s), or the oldest
		for (G2RunningBlend& e : g2RunningBlends)
		{
			if (!e.bone || refTime - e.refTime > 2000 || refTime < e.refTime)
			{
				slot = &e;
				break;
			}
			if (!slot || e.refTime < slot->refTime)
			{
				slot = &e;
			}
		}
	}
	slot->bone = &bone;
	slot->boneNumber = bone.boneNumber;
	slot->blendFrame = bone.blendFrame;
	slot->startFrame = startFrame;
	slot->endFrame = endFrame;
	slot->animSpeed = animSpeed;
	slot->refTime = refTime;
	slot->refFrame = refFrame;
}

// the old loop's frame at time (and the frame after it, for the lerp); false: no running blend for this bone
static bool G2_RunningBlendFrame(const boneInfo_t& bone, const int time, float* frame, int* next)
{
	if (!(bone.flags & G2_BLEND_RUNNING_FLAG))
	{
		return false;
	}
	for (const G2RunningBlend& e : g2RunningBlends)
	{
		if (e.bone == &bone && e.boneNumber == bone.boneNumber && e.blendFrame == bone.blendFrame)
		{
			const int len = e.endFrame - e.startFrame;
			if (len < 2 || e.animSpeed <= 0.0f || time < e.refTime)
			{
				return false;
			}
			float f = e.refFrame + static_cast<float>(time - e.refTime) / 50.0f * e.animSpeed;
			f = static_cast<float>(e.startFrame) + fmodf(f - static_cast<float>(e.startFrame), static_cast<float>(len));
			if (f < static_cast<float>(e.startFrame))
			{
				f += static_cast<float>(len);
			}
			int n = static_cast<int>(f) + 1;
			if (n >= e.endFrame)
			{
				n = e.startFrame;
			}
			*frame = f;
			*next = n;
			return true;
		}
	}
	return false;
}

// a running blend source that does not run on (a new animation that keeps the source - G2_KeepBlendSource - but is not
// a running blend): it stands from now on on the frame it is at, not back on the frame it started from
void G2_StopRunningBlend(boneInfo_t& bone, const int time)
{
	float frame = 0.0f;
	int next = 0;
	if (G2_RunningBlendFrame(bone, time, &frame, &next))
	{
		bone.blendFrame = frame;
		bone.blendLerpFrame = next;
	}
	G2_ForgetRunningBlend(bone);
}

void G2_TransformBone(const int index, const CBoneCache& cb)
{
#else
#ifndef DEDICATED
// (MD team) A blend whose old loop runs on (BONE_ANIM_BLEND_RUNNING - the game marks a change between two walk / run
// cycles). Ghoul2 blends from ONE frame of the old animation: it stood still for the whole blend, the legs mixed a frozen
// pose into the moving one. For such a blend the old loop's frames, speed and the time it was at its blend frame are
// kept here - not in boneInfo_t, which the save game writes as it is - and the blend takes the old loop's frame at the
// drawing time. Keyed by the bone entry; an entry that no longer matches its bone (the list moved, another blend began)
// is not used: that blend holds its frame as before.
static constexpr int G2_BLEND_RUNNING_FLAG = 0x10000; // = BONE_ANIM_BLEND_RUNNING (code/game/ghoul2_shared.h)
struct G2RunningBlend
{
	const boneInfo_t* bone;
	int boneNumber;
	float blendFrame; // the bone's blendFrame when the entry was made: the check that it is still this blend
	int startFrame;   // the old loop
	int endFrame;
	float animSpeed;  // frames per 50 ms
	int refTime;      // the old loop was at refFrame at refTime
	float refFrame;
};
static G2RunningBlend g2RunningBlends[256];

void G2_ForgetRunningBlend(const boneInfo_t& bone)
{
	for (G2RunningBlend& e : g2RunningBlends)
	{
		if (e.bone == &bone)
		{
			e.bone = nullptr;
		}
	}
}

void G2_NoteRunningBlend(const boneInfo_t& bone, const int startFrame, const int endFrame, const float animSpeed,
	const int refTime, const float refFrame)
{
	G2RunningBlend* slot = nullptr;
	for (G2RunningBlend& e : g2RunningBlends)
	{
		if (e.bone == &bone)
		{
			slot = &e;
			break;
		}
	}
	if (!slot)
	{
		// a free entry, or one whose blend is long over (no blend lasts 2 s), or the oldest
		for (G2RunningBlend& e : g2RunningBlends)
		{
			if (!e.bone || refTime - e.refTime > 2000 || refTime < e.refTime)
			{
				slot = &e;
				break;
			}
			if (!slot || e.refTime < slot->refTime)
			{
				slot = &e;
			}
		}
	}
	slot->bone = &bone;
	slot->boneNumber = bone.boneNumber;
	slot->blendFrame = bone.blendFrame;
	slot->startFrame = startFrame;
	slot->endFrame = endFrame;
	slot->animSpeed = animSpeed;
	slot->refTime = refTime;
	slot->refFrame = refFrame;
}

// the old loop's frame at time (and the frame after it, for the lerp); false: no running blend for this bone
static bool G2_RunningBlendFrame(const boneInfo_t& bone, const int time, float* frame, int* next)
{
	if (!(bone.flags & G2_BLEND_RUNNING_FLAG))
	{
		return false;
	}
	for (const G2RunningBlend& e : g2RunningBlends)
	{
		if (e.bone == &bone && e.boneNumber == bone.boneNumber && e.blendFrame == bone.blendFrame)
		{
			const int len = e.endFrame - e.startFrame;
			if (len < 2 || e.animSpeed <= 0.0f || time < e.refTime)
			{
				return false;
			}
			float f = e.refFrame + static_cast<float>(time - e.refTime) / 50.0f * e.animSpeed;
			f = static_cast<float>(e.startFrame) + fmodf(f - static_cast<float>(e.startFrame), static_cast<float>(len));
			if (f < static_cast<float>(e.startFrame))
			{
				f += static_cast<float>(len);
			}
			int n = static_cast<int>(f) + 1;
			if (n >= e.endFrame)
			{
				n = e.startFrame;
			}
			*frame = f;
			*next = n;
			return true;
		}
	}
	return false;
}

// a running blend source that does not run on (a new animation that keeps the source - G2_KeepBlendSource - but is not
// a running blend): it stands from now on on the frame it is at, not back on the frame it started from
void G2_StopRunningBlend(boneInfo_t& bone, const int time)
{
	float frame = 0.0f;
	int next = 0;
	if (G2_RunningBlendFrame(bone, time, &frame, &next))
	{
		bone.blendFrame = frame;
		bone.blendLerpFrame = next;
	}
	G2_ForgetRunningBlend(bone);
}
#endif

void G2_TransformBone(const int index, CBoneCache& cb)
{
#endif
	// should this bone be overridden by a bone in the bone list?
	G2_TransformBoneIndex(index, cb, G2_Find_Bone_In_List(*cb.rootBoneList, index));
}

// G2_TransformBone with the bone-list lookup done by the caller (g2_fastBones)
#ifdef SP_GAME
void G2_TransformBoneIndex(const int index, const CBoneCache& cb, const int boneListIndex)
{
#else
void G2_TransformBoneIndex(const int index, CBoneCache& cb, const int boneListIndex)
{
#endif
	SBoneCalc& TB = cb.mBones[index];
	mdxaBone_t tbone[6]{};	// not static (here and below): bones can be worked out on job workers (r_threads)
#ifdef SP_GAME
	mdxaSkel_t* skel = nullptr;
	mdxaSkelOffsets_t* offsets = nullptr;
	boneInfo_v& boneList = *cb.rootBoneList;
	int j = 0;
#else
	// 	mdxaFrame_t		*aFrame=0;
	//	mdxaFrame_t		*bFrame=0;
	//	mdxaFrame_t		*aoldFrame=0;
	//	mdxaFrame_t		*boldFrame=0;
#ifndef DEDICATED
	mdxaSkel_t* skel = nullptr;
	mdxaSkelOffsets_t* offsets = nullptr;
	boneInfo_v& boneList = *cb.rootBoneList;
	int j = 0;
#else
	mdxaSkel_t* skel;
	mdxaSkelOffsets_t* offsets;
	boneInfo_v& boneList = *cb.rootBoneList;
	int j;
#endif
#endif
	int angleOverride = 0;

#if DEBUG_G2_TIMING
	bool printTiming = false;
#endif
	if (boneListIndex != -1)
	{
		// we found a bone in the list - we need to override something here.

		// do we override the rotational angles?
		if (boneList[boneListIndex].flags & (BONE_ANGLES_TOTAL))
		{
			angleOverride = boneList[boneListIndex].flags & (BONE_ANGLES_TOTAL);
		}

		// set blending stuff if we need to
		if (boneList[boneListIndex].flags & BONE_ANIM_BLEND)
		{
			float blendTime = cb.incomingTime - boneList[boneListIndex].blendStart;
			// only set up the blend anim if we actually have some blend time left on this bone anim - otherwise we might corrupt some blend higher up the hiearchy
			if (blendTime >= 0.0f && blendTime < boneList[boneListIndex].blendTime)
			{
#ifdef SP_GAME
				// (MD team, MD9 PR #27) a running blend: the old loop's frame now, not the frame it stood on (G2_RunningBlendFrame)
				float runningFrame = 0.0f;
				int runningNext = 0;
				if (G2_RunningBlendFrame(boneList[boneListIndex], cb.incomingTime, &runningFrame, &runningNext))
				{
					TB.blendFrame = runningFrame;
					TB.blendOldFrame = runningNext;
				}
				else
				{
#else
#ifndef DEDICATED
				// (MD team) a running blend: the old loop's frame now, not the frame it stood on (G2_RunningBlendFrame)
				float runningFrame = 0.0f;
				int runningNext = 0;
				if (G2_RunningBlendFrame(boneList[boneListIndex], cb.incomingTime, &runningFrame, &runningNext))
				{
					TB.blendFrame = runningFrame;
					TB.blendOldFrame = runningNext;
				}
				else
				{
#endif
#endif
					TB.blendFrame = boneList[boneListIndex].blendFrame;
					TB.blendOldFrame = boneList[boneListIndex].blendLerpFrame;
#ifdef SP_GAME
				}
#else
#ifndef DEDICATED
				}
#endif
#endif
				TB.blendLerp = blendTime / boneList[boneListIndex].blendTime;
				TB.blendMode = true;
			}
			else
			{
				TB.blendMode = false;
			}
		}
#ifdef SP_GAME
		else if (r_Ghoul2NoBlend->integer || boneList[boneListIndex].flags & (BONE_ANIM_OVERRIDE_LOOP |
			BONE_ANIM_OVERRIDE))
			// turn off blending if we are just doing a straing animation override
		{
#else
		else if (/*r_Ghoul2NoBlend->integer||*/boneList[boneListIndex].flags & (BONE_ANIM_OVERRIDE_LOOP |
			BONE_ANIM_OVERRIDE))
			// turn off blending if we are just doing a straing animation override
		{
#endif
			TB.blendMode = false;
		}

		// should this animation be overridden by an animation in the bone list?
		if (boneList[boneListIndex].flags & (BONE_ANIM_OVERRIDE_LOOP | BONE_ANIM_OVERRIDE))
		{
			G2_TimingModel(boneList[boneListIndex], cb.incomingTime, cb.header->numFrames, TB.currentFrame, TB.newFrame,
				TB.backlerp);
		}
#if DEBUG_G2_TIMING
		printTiming = true;
#endif
#ifdef SP_GAME
		if (r_Ghoul2NoLerp->integer || boneList[boneListIndex].flags & BONE_ANIM_NO_LERP)
		{
			TB.backlerp = 0.0f;
		}
#endif
		/*
		if ((r_Ghoul2NoLerp->integer)||((boneList[boneListIndex].flags) & (BONE_ANIM_NO_LERP)))
		{
			TB.backlerp = 0.0f;
		}
		*/
		//rwwFIXMEFIXME: Use?
	}
	// figure out where the location of the bone animation data is
	assert(TB.newFrame >= 0 && TB.newFrame < cb.header->numFrames);
	if (!(TB.newFrame >= 0 && TB.newFrame < cb.header->numFrames))
	{
		TB.newFrame = 0;
	}
	//	aFrame = (mdxaFrame_t *)((byte *)BC.header + BC.header->ofsFrames + TB.newFrame * BC.frameSize );
	assert(TB.currentFrame >= 0 && TB.currentFrame < cb.header->numFrames);
	if (!(TB.currentFrame >= 0 && TB.currentFrame < cb.header->numFrames))
	{
		TB.currentFrame = 0;
	}
	//	aoldFrame = (mdxaFrame_t *)((byte *)BC.header + BC.header->ofsFrames + TB.currentFrame * BC.frameSize );

	// figure out where the location of the blended animation data is
	assert(!(TB.blendFrame < 0.0 || TB.blendFrame >= cb.header->numFrames + 1));
	if (TB.blendFrame < 0.0 || TB.blendFrame >= cb.header->numFrames + 1)
	{
		TB.blendFrame = 0.0;
	}
	//	bFrame = (mdxaFrame_t *)((byte *)BC.header + BC.header->ofsFrames + (int)TB.blendFrame * BC.frameSize );
	assert(TB.blendOldFrame >= 0 && TB.blendOldFrame < cb.header->numFrames);
	if (!(TB.blendOldFrame >= 0 && TB.blendOldFrame < cb.header->numFrames))
	{
		TB.blendOldFrame = 0;
	}
#if DEBUG_G2_TIMING

#if DEBUG_G2_TIMING_RENDER_ONLY
	if (!HackadelicOnClient)
	{
		printTiming = false;
	}
#endif
	if (printTiming)
	{
		char mess[1000];
		if (TB.blendMode)
		{
			sprintf(mess, "b %2d %5d   %4d %4d %4d %4d  %f %f\n", boneListIndex, BC.incomingTime, (int)TB.newFrame, (int)TB.currentFrame, (int)TB.blendFrame, (int)TB.blendOldFrame, TB.backlerp, TB.blendLerp);
		}
		else
		{
			sprintf(mess, "a %2d %5d   %4d %4d            %f\n", boneListIndex, BC.incomingTime, TB.newFrame, TB.currentFrame, TB.backlerp);
		}
#ifdef SP_GAME
		OutputDebugString(mess);
#else
#ifndef DEDICATED
		Com_OPrintf("%s", mess);
#else
		OutputDebugString(mess);
#endif
#endif
		const boneInfo_t& bone = boneList[boneListIndex];
		if (bone.flags & BONE_ANIM_BLEND)
		{
			sprintf(mess, "                                                                    bfb[%2d] %5d  %5d  (%5d-%5d) %4.2f %4x   bt(%5d-%5d) %7.2f %5d\n",
				boneListIndex,
				BC.incomingTime,
				bone.startTime,
				bone.startFrame,
				bone.endFrame,
				bone.animSpeed,
				bone.flags,
				bone.blendStart,
				bone.blendStart + bone.blendTime,
				bone.blendFrame,
				bone.blendLerpFrame
			);
		}
		else
		{
			sprintf(mess, "                                                                    bfa[%2d] %5d  %5d  (%5d-%5d) %4.2f %4x\n",
				boneListIndex,
				BC.incomingTime,
				bone.startTime,
				bone.startFrame,
				bone.endFrame,
				bone.animSpeed,
				bone.flags
			);
		}
		//		OutputDebugString(mess);
	}
#endif
	//	boldFrame = (mdxaFrame_t *)((byte *)BC.header + BC.header->ofsFrames + TB.blendOldFrame * BC.frameSize );

	//	mdxaCompBone_t	*compBonePointer = (mdxaCompBone_t *)((byte *)BC.header + BC.header->ofsCompBonePool);

	assert(index >= 0 && index < cb.header->numBones);
	//	assert(bFrame->boneIndexes[child]>=0);
	//	assert(boldFrame->boneIndexes[child]>=0);
	//	assert(aFrame->boneIndexes[child]>=0);
	//	assert(aoldFrame->boneIndexes[child]>=0);

	// decide where the transformed bone is going

	// are we blending with another frame of anim?
	if (TB.blendMode)
	{
		float backlerp = TB.blendFrame - static_cast<int>(TB.blendFrame);
		const float frontlerp = 1.0 - backlerp;

		// 		MC_UnCompress(tbone[3].matrix,compBonePointer[bFrame->boneIndexes[child]].Comp);
		// 		MC_UnCompress(tbone[4].matrix,compBonePointer[boldFrame->boneIndexes[child]].Comp);
		UnCompressBone(tbone[3].matrix, index, cb.header, TB.blendFrame);
		UnCompressBone(tbone[4].matrix, index, cb.header, TB.blendOldFrame);

		for (j = 0; j < 12; j++)
		{
			reinterpret_cast<float*>(&tbone[5])[j] = frontlerp * reinterpret_cast<float*>(&tbone[3])[j] // kjk Q-0004: fraction goes on the later frame
				+ backlerp * reinterpret_cast<float*>(&tbone[4])[j];
		}
	}

	//
	// lerp this bone - use the temp space on the ref entity to put the bone transforms into
	//
	if (!TB.backlerp)
	{
		// 		MC_UnCompress(tbone[2].matrix,compBonePointer[aoldFrame->boneIndexes[child]].Comp);
		UnCompressBone(tbone[2].matrix, index, cb.header, TB.currentFrame);

		// blend in the other frame if we need to
		if (TB.blendMode)
		{
			G2_ArcLerpBone(&tbone[2], &tbone[5], &tbone[2], TB.blendLerp, cb.header, index);
		}

		if (!index)
		{
			// now multiply by the root matrix, so we can offset this model should we need to
			Multiply_3x4Matrix(&cb.mFinalBones[index].boneMatrix, &cb.rootMatrix, &tbone[2]);
		}
	}
	else
	{
		// 		MC_UnCompress(tbone[0].matrix,compBonePointer[aFrame->boneIndexes[child]].Comp);
		//		MC_UnCompress(tbone[1].matrix,compBonePointer[aoldFrame->boneIndexes[child]].Comp);
		UnCompressBone(tbone[0].matrix, index, cb.header, TB.newFrame);
		UnCompressBone(tbone[1].matrix, index, cb.header, TB.currentFrame);

		G2_ArcLerpBone(&tbone[2], &tbone[1], &tbone[0], TB.backlerp, cb.header, index);

		// blend in the other frame if we need to
		if (TB.blendMode)
		{
			G2_ArcLerpBone(&tbone[2], &tbone[5], &tbone[2], TB.blendLerp, cb.header, index);
		}

		if (!index)
		{
			// now multiply by the root matrix, so we can offset this model should we need to
			Multiply_3x4Matrix(&cb.mFinalBones[index].boneMatrix, &cb.rootMatrix, &tbone[2]);
		}
	}
	// figure out where the bone hirearchy info is
#ifdef SP_GAME
	offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)cb.header + sizeof(mdxaHeader_t));
	skel = reinterpret_cast<mdxaSkel_t*>((byte*)cb.header + sizeof(mdxaHeader_t) + offsets->offsets[index]);
#else
#ifndef DEDICATED
	offsets = (mdxaSkelOffsets_t*)((byte*)cb.header + sizeof(mdxaHeader_t));
	skel = (mdxaSkel_t*)((byte*)cb.header + sizeof(mdxaHeader_t) + offsets->offsets[index]);
#else
	offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)cb.header + sizeof(mdxaHeader_t));
	skel = reinterpret_cast<mdxaSkel_t*>((byte*)cb.header + sizeof(mdxaHeader_t) + offsets->offsets[index]);
#endif
#endif
	//	skel = BC.mSkels[child];
	//rww - removed mSkels

	const int parent = cb.mFinalBones[index].parent;
#ifdef SP_GAME
	assert(parent == -1 && index == 0 || parent >= 0 && parent < cb.mNumBones);
#else
	assert(parent == -1 && index == 0 || parent >= 0 && parent < static_cast<int>(cb.mBones.size()));
#endif
	if (angleOverride & BONE_ANGLES_REPLACE)
	{
		bool isRag = !!(angleOverride & BONE_ANGLES_RAGDOLL);
		if (!isRag)
		{
			//do the same for ik.. I suppose.
			isRag = !!(angleOverride & BONE_ANGLES_IK);
		}

		mdxaBone_t& bone = cb.mFinalBones[index].boneMatrix;
		const boneInfo_t& boneOverride = boneList[boneListIndex];

		if (isRag)
		{
			mdxaBone_t temp, firstPass;
			// give us the matrix the animation thinks we should have, so we can get the correct X&Y coors
			Multiply_3x4Matrix(&firstPass, &cb.mFinalBones[parent].boneMatrix, &tbone[2]);
			// this is crazy, we are gonna drive the animation to ID while we are doing post mults to compensate.
			Multiply_3x4Matrix(&temp, &firstPass, &skel->BasePoseMat);
			const float matrixScale = VectorLength(reinterpret_cast<float*>(&temp));
			mdxaBone_t toMatrix =	// not static: bones can be evaluated on job workers (r_threads)
			{
				{
					{ 1.0f, 0.0f, 0.0f, 0.0f },
					{ 0.0f, 1.0f, 0.0f, 0.0f },
					{ 0.0f, 0.0f, 1.0f, 0.0f }
				}
			};
			toMatrix.matrix[0][0] = matrixScale;
			toMatrix.matrix[1][1] = matrixScale;
			toMatrix.matrix[2][2] = matrixScale;
			toMatrix.matrix[0][3] = temp.matrix[0][3];
			toMatrix.matrix[1][3] = temp.matrix[1][3];
			toMatrix.matrix[2][3] = temp.matrix[2][3];

			Multiply_3x4Matrix(&temp, &toMatrix, &skel->BasePoseMatInv); //dest first arg

			float blendTime = cb.incomingTime - boneList[boneListIndex].boneBlendStart;
			float blendLerp = blendTime / boneList[boneListIndex].boneBlendTime;
			if (blendLerp > 0.0f)
			{
				// has started
				if (blendLerp > 1.0f)
				{
					// done
					//					Multiply_3x4Matrix(&bone, &BC.mFinalBones[parent].boneMatrix,&temp);
					memcpy(&bone, &temp, sizeof(mdxaBone_t));
				}
				else
				{
					//					mdxaBone_t lerp;
					// now do the blend into the destination
					const float blendFrontlerp = 1.0 - blendLerp;
					for (j = 0; j < 12; j++)
					{
						reinterpret_cast<float*>(&bone)[j] = blendLerp * reinterpret_cast<float*>(&temp)[j]
							+ blendFrontlerp * reinterpret_cast<float*>(&tbone[2])[j];
					}
					//					Multiply_3x4Matrix(&bone, &BC.mFinalBones[parent].boneMatrix,&lerp);
				}
			}
		}
		else
		{
			mdxaBone_t temp, firstPass;

			// give us the matrix the animation thinks we should have, so we can get the correct X&Y coors
			Multiply_3x4Matrix(&firstPass, &cb.mFinalBones[parent].boneMatrix, &tbone[2]);

			// are we attempting to blend with the base animation? and still within blend time?
			if (boneOverride.boneBlendTime && boneOverride.boneBlendTime + boneOverride.boneBlendStart < cb.
				incomingTime)
			{
				// ok, we are supposed to be blending. Work out lerp
				float blendTime = cb.incomingTime - boneList[boneListIndex].boneBlendStart;
				float blendLerp = blendTime / boneList[boneListIndex].boneBlendTime;

				if (blendLerp <= 1)
				{
					if (blendLerp < 0)
					{
						assert(0);
					}

					// now work out the matrix we want to get *to* - firstPass is where we are coming *from*
					Multiply_3x4Matrix(&temp, &firstPass, &skel->BasePoseMat);

					const float matrixScale = VectorLength(reinterpret_cast<float*>(&temp));

					mdxaBone_t newMatrixTemp{};

					if (HackadelicOnClient)
					{
						for (int i = 0; i < 3; i++)
						{
							for (int x = 0; x < 3; x++)
							{
								newMatrixTemp.matrix[i][x] = boneOverride.newMatrix.matrix[i][x] * matrixScale;
							}
						}

						newMatrixTemp.matrix[0][3] = temp.matrix[0][3];
						newMatrixTemp.matrix[1][3] = temp.matrix[1][3];
						newMatrixTemp.matrix[2][3] = temp.matrix[2][3];
					}
					else
					{
						for (int i = 0; i < 3; i++)
						{
							for (int x = 0; x < 3; x++)
							{
								newMatrixTemp.matrix[i][x] = boneOverride.matrix.matrix[i][x] * matrixScale;
							}
						}

						newMatrixTemp.matrix[0][3] = temp.matrix[0][3];
						newMatrixTemp.matrix[1][3] = temp.matrix[1][3];
						newMatrixTemp.matrix[2][3] = temp.matrix[2][3];
					}

					Multiply_3x4Matrix(&temp, &newMatrixTemp, &skel->BasePoseMatInv);

					// now do the blend into the destination
					const float blendFrontlerp = 1.0 - blendLerp;
					for (j = 0; j < 12; j++)
					{
						reinterpret_cast<float*>(&bone)[j] = blendLerp * reinterpret_cast<float*>(&temp)[j]
							+ blendFrontlerp * reinterpret_cast<float*>(&firstPass)[j];
					}
				}
				else
				{
					bone = firstPass;
				}
			}
			// no, so just override it directly
			else
			{
				Multiply_3x4Matrix(&temp, &firstPass, &skel->BasePoseMat);
				const float matrixScale = VectorLength(reinterpret_cast<float*>(&temp));

				mdxaBone_t newMatrixTemp{};

				if (HackadelicOnClient)
				{
					for (int i = 0; i < 3; i++)
					{
						for (int x = 0; x < 3; x++)
						{
							newMatrixTemp.matrix[i][x] = boneOverride.newMatrix.matrix[i][x] * matrixScale;
						}
					}

					newMatrixTemp.matrix[0][3] = temp.matrix[0][3];
					newMatrixTemp.matrix[1][3] = temp.matrix[1][3];
					newMatrixTemp.matrix[2][3] = temp.matrix[2][3];
				}
				else
				{
					for (int i = 0; i < 3; i++)
					{
						for (int x = 0; x < 3; x++)
						{
							newMatrixTemp.matrix[i][x] = boneOverride.matrix.matrix[i][x] * matrixScale;
						}
					}

					newMatrixTemp.matrix[0][3] = temp.matrix[0][3];
					newMatrixTemp.matrix[1][3] = temp.matrix[1][3];
					newMatrixTemp.matrix[2][3] = temp.matrix[2][3];
				}

				Multiply_3x4Matrix(&bone, &newMatrixTemp, &skel->BasePoseMatInv);
			}
		}
	}
	else if (angleOverride & BONE_ANGLES_PREMULT)
	{
		if (angleOverride & BONE_ANGLES_RAGDOLL || angleOverride & BONE_ANGLES_IK)
		{
			mdxaBone_t tmp;
			if (!index)
			{
				if (HackadelicOnClient)
				{
					Multiply_3x4Matrix(&tmp, &cb.rootMatrix, &boneList[boneListIndex].newMatrix);
				}
				else
				{
					Multiply_3x4Matrix(&tmp, &cb.rootMatrix, &boneList[boneListIndex].matrix);
				}
			}
			else
			{
				if (HackadelicOnClient)
				{
					Multiply_3x4Matrix(&tmp, &cb.mFinalBones[parent].boneMatrix, &boneList[boneListIndex].newMatrix);
				}
				else
				{
					Multiply_3x4Matrix(&tmp, &cb.mFinalBones[parent].boneMatrix, &boneList[boneListIndex].matrix);
				}
			}
			Multiply_3x4Matrix(&cb.mFinalBones[index].boneMatrix, &tmp, &tbone[2]);
		}
		else
		{
			if (!index)
			{
				// use the in coming root matrix as our basis
				if (HackadelicOnClient)
				{
					Multiply_3x4Matrix(&cb.mFinalBones[index].boneMatrix, &cb.rootMatrix,
						&boneList[boneListIndex].newMatrix);
				}
				else
				{
					Multiply_3x4Matrix(&cb.mFinalBones[index].boneMatrix, &cb.rootMatrix,
						&boneList[boneListIndex].matrix);
				}
			}
			else
			{
				// convert from 3x4 matrix to a 4x4 matrix
				if (HackadelicOnClient)
				{
					Multiply_3x4Matrix(&cb.mFinalBones[index].boneMatrix, &cb.mFinalBones[parent].boneMatrix,
						&boneList[boneListIndex].newMatrix);
				}
				else
				{
					Multiply_3x4Matrix(&cb.mFinalBones[index].boneMatrix, &cb.mFinalBones[parent].boneMatrix,
						&boneList[boneListIndex].matrix);
				}
			}
		}
	}
	else
		// now transform the matrix by it's parent, asumming we have a parent, and we aren't overriding the angles absolutely
		if (index)
		{
			Multiply_3x4Matrix(&cb.mFinalBones[index].boneMatrix, &cb.mFinalBones[parent].boneMatrix, &tbone[2]);
		}

	// now multiply our resulting bone by an override matrix should we need to
	if (angleOverride & BONE_ANGLES_POSTMULT)
	{
		mdxaBone_t tempMatrix;
		memcpy(&tempMatrix, &cb.mFinalBones[index].boneMatrix, sizeof(mdxaBone_t));
		if (HackadelicOnClient)
		{
			Multiply_3x4Matrix(&cb.mFinalBones[index].boneMatrix, &tempMatrix, &boneList[boneListIndex].newMatrix);
		}
		else
		{
			Multiply_3x4Matrix(&cb.mFinalBones[index].boneMatrix, &tempMatrix, &boneList[boneListIndex].matrix);
		}
	}
#ifdef SP_GAME
	if (r_Ghoul2UnSqash->integer)
	{
		mdxaBone_t tempMatrix;
		Multiply_3x4Matrix(&tempMatrix, &cb.mFinalBones[index].boneMatrix, &skel->BasePoseMat);
		const float maxl = VectorLength(&skel->BasePoseMat.matrix[0][0]);
		VectorNormalize(&tempMatrix.matrix[0][0]);
		VectorNormalize(&tempMatrix.matrix[1][0]);
		VectorNormalize(&tempMatrix.matrix[2][0]);

		VectorScale(&tempMatrix.matrix[0][0], maxl, &tempMatrix.matrix[0][0]);
		VectorScale(&tempMatrix.matrix[1][0], maxl, &tempMatrix.matrix[1][0]);
		VectorScale(&tempMatrix.matrix[2][0], maxl, &tempMatrix.matrix[2][0]);
		Multiply_3x4Matrix(&cb.mFinalBones[index].boneMatrix, &tempMatrix, &skel->BasePoseMatInv);
	}
}

constexpr auto GHOUL2_RAG_STARTED = 0x0010;
constexpr auto GHOUL2_RAG_FORCESOLVE = 0x1000; // (G2_bones.cpp)

// how much of the pose drawn last the renderer keeps in the bones it draws (0: nothing, no smoothing)
static float G2_SmoothFactor(const CGhoul2Info& ghoul2, const boneInfo_v& rootBoneList, const int time)
{
	float val = r_Ghoul2AnimSmooth->value;
	if (!(val > 0.0f && val < 1.0f))
	{
		return 0.0f;
	}
	if (ghoul2.mFlags & GHOUL2_RAG_STARTED)
	{
		for (const boneInfo_t& bone : rootBoneList)
		{
			if (bone.flags & BONE_ANGLES_RAGDOLL)
			{
				// DH 2026-12-02: a ragdoll the game leads (G2API_RagForceSolve: held up by a grip, dragged) is drawn with the light
				// smoothing of a body in the air all the time. The solver sets its "first collision" time anew every second while
				// such a body moves, and for the 250 ms after it the drawn bones kept 0.9 of their old place - the held body stayed
				// behind for a quarter of a second and was let go in one frame, a jerk once a second.
				if (ghoul2.mFlags & GHOUL2_RAG_FORCESOLVE)
				{
					val = 0.2f;
				}
				else if (bone.firstCollisionTime &&
					bone.firstCollisionTime > time - 250 &&
					bone.firstCollisionTime < time)
				{
					val = 0.9f;
				}
				else if (bone.airTime > time)
				{
					val = 0.2f;
				}
				else
				{
					val = 0.8f;
				}
				break;
			}
		}
	}
	return val;
}
#else
	/*
	if (r_Ghoul2UnSqash->integer)
	{
		mdxaBone_t tempMatrix;
		Multiply_3x4Matrix(&tempMatrix,&BC.mFinalBones[child].boneMatrix, &skel->BasePoseMat);
		float maxl;
		maxl=VectorLength(&skel->BasePoseMat.matrix[0][0]);
		VectorNormalize(&tempMatrix.matrix[0][0]);
		VectorNormalize(&tempMatrix.matrix[1][0]);
		VectorNormalize(&tempMatrix.matrix[2][0]);

		VectorScale(&tempMatrix.matrix[0][0],maxl,&tempMatrix.matrix[0][0]);
		VectorScale(&tempMatrix.matrix[1][0],maxl,&tempMatrix.matrix[1][0]);
		VectorScale(&tempMatrix.matrix[2][0],maxl,&tempMatrix.matrix[2][0]);
		Multiply_3x4Matrix(&BC.mFinalBones[child].boneMatrix,&tempMatrix,&skel->BasePoseMatInv);
	}
	*/
	//rwwFIXMEFIXME: Care?
}

static void G2_SetUpBolts(mdxaHeader_t* header, CGhoul2Info& ghoul2, const mdxaBone_v& bonePtr, boltInfo_v& boltList)
{
#ifndef DEDICATED
	const auto offsets = (mdxaSkelOffsets_t*)((byte*)header + sizeof(mdxaHeader_t));
#else
	const mdxaSkelOffsets_t* offsets = reinterpret_cast<mdxaSkelOffsets_t*>(reinterpret_cast<byte*>(header) + sizeof(mdxaHeader_t));
#endif

	for (auto& i : boltList)
	{
		if (i.boneNumber != -1)
		{
			// figure out where the bone hirearchy info is
#ifndef DEDICATED
			const auto skel = (mdxaSkel_t*)((byte*)header + sizeof(mdxaHeader_t) + offsets->offsets[i.boneNumber]);
#else
			const auto skel = reinterpret_cast<mdxaSkel_t*>(reinterpret_cast<byte*>(header) + sizeof(mdxaHeader_t) + offsets->offsets[i.boneNumber]);
#endif
			Multiply_3x4Matrix(&i.position, &bonePtr[i.boneNumber].second, &skel->BasePoseMat);
		}
	}
}

//rww - RAGDOLL_BEGIN
#define		GHOUL2_RAG_STARTED						0x0010
#ifndef DEDICATED
#define		GHOUL2_RAG_FORCESOLVE					0x1000 // (G2_bones.cpp)
//rww - RAGDOLL_END
//rwwFIXMEFIXME: Move this into the stupid header or something.

// how much of the pose drawn last the renderer keeps in the bones it draws (0: nothing, no smoothing)
static float G2_SmoothFactor(const CGhoul2Info& ghoul2, const boneInfo_v& rootBoneList, const int time)
{
	float val = r_Ghoul2AnimSmooth->value;
	if (!(val > 0.0f && val < 1.0f))
	{
		return 0.0f;
	}
	if (ghoul2.mFlags & GHOUL2_CRAZY_SMOOTH)
	{
		return 0.9f;
	}
	if (ghoul2.mFlags & GHOUL2_RAG_STARTED)
	{
		for (const boneInfo_t& bone : rootBoneList)
		{
			if (bone.flags & BONE_ANGLES_RAGDOLL)
			{
				// DH 2026-12-02: a ragdoll the game leads (G2API_RagForceSolve: held up by a grip, dragged) is drawn with the light
				// smoothing of a body in the air all the time. The solver sets its "first collision" time anew every second while
				// such a body moves, and for the 250 ms after it the drawn bones kept 0.9 of their old place - the held body stayed
				// behind for a quarter of a second and was let go in one frame, a jerk once a second.
				if (ghoul2.mFlags & GHOUL2_RAG_FORCESOLVE)
				{
					val = 0.2f;
				}
				else if (bone.firstCollisionTime &&
					bone.firstCollisionTime > time - 250 &&
					bone.firstCollisionTime < time)
				{
					val = 0.9f;
				}
				else if (bone.airTime > time)
				{
					val = 0.2f;
				}
				else
				{
					val = 0.8f;
				}
				break;
			}
		}
	}
	return val;
}
#endif
#endif

// start the recursive hirearchial bone transform and lerp process for this model
static void G2_TransformGhoulBones(boneInfo_v& rootBoneList, const mdxaBone_t& rootMatrix, CGhoul2Info& ghoul2, const int time, const bool smooth = true)
{
#ifdef SP_GAME
	PROFILE_ZONE("Ghoul2 bones");
#else
#ifndef DEDICATED
	PROFILE_ZONE("Ghoul2 bones");
#endif
#endif
#ifdef G2_PERFORMANCE_ANALYSIS
#ifndef SP_GAME
	G2PerformanceTimer_G2_TransformGhoulBones.Start();
#endif
	G2PerformanceCounter_G2_TransformGhoulBones++;
#endif

#ifndef SP_GAME
#ifndef DEDICATED
	const model_t* currentModel = (model_t*)ghoul2.currentModel;
	const mdxaHeader_t* aHeader = (mdxaHeader_t*)ghoul2.aHeader;
#else
	const model_t* currentModel = const_cast<model_t*>(ghoul2.currentModel);
	const mdxaHeader_t* aHeader = const_cast<mdxaHeader_t*>(ghoul2.aHeader);
#endif
#endif
	assert(ghoul2.aHeader);
	assert(ghoul2.currentModel);
	assert(ghoul2.currentModel->mdxm);
#ifdef SP_GAME
	if (!ghoul2.aHeader->numBones)
	{
#else
	if (!aHeader->numBones)
	{
#endif
		assert(0); // this would be strange
		return;
	}
	if (!ghoul2.mBoneCache)
	{
#ifdef SP_GAME
		ghoul2.mBoneCache = new CBoneCache(ghoul2.currentModel, ghoul2.aHeader);
	}
	ghoul2.mBoneCache->mod = ghoul2.currentModel;
	ghoul2.mBoneCache->header = ghoul2.aHeader;
	assert(ghoul2.mBoneCache->mNumBones == ghoul2.aHeader->numBones);
#else
		ghoul2.mBoneCache = new CBoneCache(currentModel, aHeader);

#ifdef _FULL_G2_LEAK_CHECKING
		g_Ghoul2Allocations += sizeof(*ghoul2.mBoneCache);
#endif
	}
	ghoul2.mBoneCache->mod = currentModel;
	ghoul2.mBoneCache->header = aHeader;
#ifndef DEDICATED
	assert(ghoul2.mBoneCache->mBones.size() == static_cast<unsigned>(aHeader->numBones));
#else
	assert(static_cast<int>(ghoul2.mBoneCache->mBones.size()) == aHeader->numBones);
#endif
#endif

	ghoul2.mBoneCache->mSmoothingActive = false;
	ghoul2.mBoneCache->mUnsquash = false;

	// master smoothing control
#ifdef SP_GAME
	const float val = smooth ? G2_SmoothFactor(ghoul2, rootBoneList, time) : 0.0f;
	if (val > 0.0f)
	{
#else
	if (HackadelicOnClient && smooth && !ri.Cvar_VariableIntegerValue("dedicated"))
	{
#endif
		ghoul2.mBoneCache->mLastTouch = ghoul2.mBoneCache->mLastLastTouch;
#ifndef SP_GAME
		/*
		float val=r_Ghoul2AnimSmooth->value;
		if (smooth&&val>0.0f&&val<1.0f)
		{
		//	if (HackadelicOnClient)
		//	{
				ghoul2.mBoneCache->mLastTouch=ghoul2.mBoneCache->mLastLastTouch;
		//	}

			ghoul2.mBoneCache->mSmoothFactor=val;
			ghoul2.mBoneCache->mSmoothingActive=true;
			if (r_Ghoul2UnSqashAfterSmooth->integer)
			{
				ghoul2.mBoneCache->mUnsquash=true;
			}
		}
		else
		{
			ghoul2.mBoneCache->mSmoothFactor=1.0f;
		}
		*/

		// master smoothing control
#ifndef DEDICATED
		const float val = G2_SmoothFactor(ghoul2, rootBoneList, time);
		if (val > 0.0f)
		{
#else
		float val = r_Ghoul2AnimSmooth->value;
		if (val > 0.0f && val < 1.0f)
		{
			//if (ghoul2.mFlags&GHOUL2_RESERVED_FOR_RAGDOLL)
#if 1
			if (ghoul2.mFlags & GHOUL2_CRAZY_SMOOTH)
			{
				val = 0.9f;
			}
			else if (ghoul2.mFlags & GHOUL2_RAG_STARTED)
			{
				for (const boneInfo_t& bone : rootBoneList)
				{
					if (bone.flags & BONE_ANGLES_RAGDOLL)
					{
						if (bone.firstCollisionTime &&
							bone.firstCollisionTime > time - 250 &&
							bone.firstCollisionTime < time)
						{
							val = 0.9f; //(val+0.8f)/2.0f;
						}
						else if (bone.airTime > time)
						{
							val = 0.2f;
						}
						else
						{
							val = 0.8f;
						}
						break;
					}
				}
			}
#endif
#endif
#endif
			//			ghoul2.mBoneCache->mSmoothFactor=(val + 1.0f-pow(1.0f-val,50.0f/dif))/2.0f;  // meaningless formula
			ghoul2.mBoneCache->mSmoothFactor = val; // meaningless formula
		ghoul2.mBoneCache->mSmoothingActive = true;
		if (r_Ghoul2UnSqashAfterSmooth->integer)
		{
			ghoul2.mBoneCache->mUnsquash = true;
		}
	}
#ifndef SP_GAME
	}
#endif
	else
	{
		ghoul2.mBoneCache->mSmoothFactor = 1.0f;
	}
	ghoul2.mBoneCache->mCurrentTouch++;

	// g2_fastBones: decided per touch, so every bone of one skeleton build follows one mode
	{
		CBoneCache& bc = *ghoul2.mBoneCache;
		const bool fast = g2_fastBones && g2_fastBones->integer;
		if (fast)
		{
#ifdef SP_GAME
			const int settings = (r_Ghoul2NoBlend->integer ? 1 : 0) | (r_Ghoul2NoLerp->integer ? 2 : 0) | (r_Ghoul2UnSqash->integer ? 4 : 0);
			if (!bc.mKeysUsable || bc.mKeyHeader != ghoul2.aHeader || bc.mKeyMod != ghoul2.currentModel || bc.mKeySettings != settings)
			{
#else
			if (!bc.mKeysUsable || bc.mKeyHeader != aHeader || bc.mKeyMod != currentModel)
			{
#endif
				bc.InvalidateKeys();
				bc.mKeysUsable = true;
#ifdef SP_GAME
				bc.mKeyHeader = ghoul2.aHeader;
				bc.mKeyMod = ghoul2.currentModel;
				bc.mKeySettings = settings;
#else
				bc.mKeyHeader = aHeader;
				bc.mKeyMod = currentModel;
#endif
			}
			bc.mVerify = g2_fastBonesVerify && g2_fastBonesVerify->integer;
		}
		else
		{
			bc.mKeysUsable = false;
			bc.mVerify = false;
		}
		bc.mFastMode = fast;
	}

	//rww - RAGDOLL_BEGIN
	if (HackadelicOnClient)
	{
		ghoul2.mBoneCache->mLastLastTouch = ghoul2.mBoneCache->mCurrentTouch;
		ghoul2.mBoneCache->mCurrentTouchRender = ghoul2.mBoneCache->mCurrentTouch;
	}
	else
	{
		ghoul2.mBoneCache->mCurrentTouchRender = 0;
	}
	//rww - RAGDOLL_END

	//	ghoul2.mBoneCache->mWraithID=0;
	ghoul2.mBoneCache->frameSize = 0;
	// can be deleted in new G2 format	//(int)( &((mdxaFrame_t *)0)->boneIndexes[ ghoul2.aHeader->numBones ] );

	ghoul2.mBoneCache->rootBoneList = &rootBoneList;
	ghoul2.mBoneCache->rootMatrix = rootMatrix;
	ghoul2.mBoneCache->incomingTime = time;

	SBoneCalc& TB = ghoul2.mBoneCache->Root();
	TB.newFrame = 0;
	TB.currentFrame = 0;
	TB.backlerp = 0.0f;
	TB.blendFrame = 0;
	TB.blendOldFrame = 0;
	TB.blendMode = false;
	TB.blendLerp = 0;

#ifdef SP_GAME
}

constexpr auto MDX_TAG_ORIGIN = 2;

//======================================================================
//
// Surface Manipulation code

// We've come across a surface that's designated as a bolt surface, process it and put it in the appropriate bolt place
static void G2_ProcessSurfaceBolt2(CBoneCache& boneCache, const mdxmSurface_t* surface, int boltNum, boltInfo_v& boltList, const surfaceInfo_t* surfInfo, const model_t* mod, mdxaBone_t& retMatrix)
{
#else
#ifdef G2_PERFORMANCE_ANALYSIS
	G2Time_G2_TransformGhoulBones += G2PerformanceTimer_G2_TransformGhoulBones.End();
#endif
}

#define MDX_TAG_ORIGIN 2

//======================================================================
//
// Surface Manipulation code

// We've come across a surface that's designated as a bolt surface, process it and put it in the appropriate bolt place
static void G2_ProcessSurfaceBolt(const mdxaBone_v& bonePtr, mdxmSurface_t* surface, const int boltNum, boltInfo_v& boltList,
	const surfaceInfo_t* surfInfo, model_t* mod)
{
#endif
	float pTri[3][3]{};
	int k = 0;

	// now there are two types of tag surface - model ones and procedural generated types - lets decide which one we have here.
	if (surfInfo && surfInfo->offFlags == G2SURFACEFLAG_GENERATED)
	{
		const int surfNumber = surfInfo->genPolySurfaceIndex & 0x0ffff;
		const int polyNumber = surfInfo->genPolySurfaceIndex >> 16 & 0x0ffff;

		// find original surface our original poly was in.
		const auto originalSurf = static_cast<mdxmSurface_t*>(G2_FindSurface(mod, surfNumber, surfInfo->genLod));
#ifdef SP_GAME
		const mdxmTriangle_t* originalTriangleIndexes = reinterpret_cast<mdxmTriangle_t*>((byte*)originalSurf + originalSurf->
			ofsTriangles);
#else
#ifndef DEDICATED
		const mdxmTriangle_t* originalTriangleIndexes = (mdxmTriangle_t*)((byte*)originalSurf + originalSurf->
			ofsTriangles);
#else
		const mdxmTriangle_t* originalTriangleIndexes = reinterpret_cast<mdxmTriangle_t*>((byte*)originalSurf + originalSurf->
			ofsTriangles);
#endif
#endif

		// get the original polys indexes
		const int index0 = originalTriangleIndexes[polyNumber].indexes[0];
		const int index1 = originalTriangleIndexes[polyNumber].indexes[1];
		const int index2 = originalTriangleIndexes[polyNumber].indexes[2];

		// decide where the original verts are
#ifdef SP_GAME
		auto vert0 = reinterpret_cast<mdxmVertex_t*>(reinterpret_cast<byte*>(originalSurf) + originalSurf->ofsVerts);
		vert0 += index0;

		auto vert1 = reinterpret_cast<mdxmVertex_t*>(reinterpret_cast<byte*>(originalSurf) + originalSurf->ofsVerts);
		vert1 += index1;

		auto vert2 = reinterpret_cast<mdxmVertex_t*>(reinterpret_cast<byte*>(originalSurf) + originalSurf->ofsVerts);
#else
#ifndef DEDICATED
		auto vert0 = (mdxmVertex_t*)((byte*)originalSurf + originalSurf->ofsVerts);
		vert0 += index0;

		auto vert1 = (mdxmVertex_t*)((byte*)originalSurf + originalSurf->ofsVerts);
		vert1 += index1;

		auto vert2 = (mdxmVertex_t*)((byte*)originalSurf + originalSurf->ofsVerts);
#else
		auto vert0 = reinterpret_cast<mdxmVertex_t*>(reinterpret_cast<byte*>(originalSurf) + originalSurf->ofsVerts);
		vert0 += index0;

		auto vert1 = reinterpret_cast<mdxmVertex_t*>(reinterpret_cast<byte*>(originalSurf) + originalSurf->ofsVerts);
		vert1 += index1;

		auto vert2 = reinterpret_cast<mdxmVertex_t*>(reinterpret_cast<byte*>(originalSurf) + originalSurf->ofsVerts);
#endif
#endif
		vert2 += index2;

		// clear out the triangle verts to be
		VectorClear(pTri[0]);
		VectorClear(pTri[1]);
		VectorClear(pTri[2]);

#ifdef SP_GAME
		const int* piBoneReferences = reinterpret_cast<int*>(reinterpret_cast<byte*>(originalSurf) + originalSurf->ofsBoneReferences);
#else
		//		mdxmWeight_t	*w;

#ifndef DEDICATED
		const int* piBoneRefs = (int*)((byte*)originalSurf + originalSurf->ofsBoneReferences);
#else
		const int* piBoneRefs = reinterpret_cast<int*>(reinterpret_cast<byte*>(originalSurf) + originalSurf->ofsBoneReferences);
#endif
#endif

		//		mdxmWeight_t	*w;

		// now go and transform just the points we need from the surface that was hit originally
		//		w = vert0->weights;
		float fTotalWeight = 0.0f;
		int iNumWeights = G2_GetVertWeights(vert0);
		for (k = 0; k < iNumWeights; k++)
		{
			const int iBoneIndex = G2_GetVertBoneIndex(vert0, k);
			const float fBoneWeight = G2_GetVertBoneWeight(vert0, k, fTotalWeight, iNumWeights);

#ifdef SP_GAME
			const mdxaBone_t& bone = boneCache.Eval(piBoneReferences[iBoneIndex]);

			pTri[0][0] += fBoneWeight * (DotProduct(bone.matrix[0], vert0->vertCoords) + bone.matrix[0][3]);
			pTri[0][1] += fBoneWeight * (DotProduct(bone.matrix[1], vert0->vertCoords) + bone.matrix[1][3]);
			pTri[0][2] += fBoneWeight * (DotProduct(bone.matrix[2], vert0->vertCoords) + bone.matrix[2][3]);
#else
			pTri[0][0] += fBoneWeight * (DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[0], vert0->vertCoords)
				+ bonePtr[piBoneRefs[iBoneIndex]].second.matrix[0][3]);
			pTri[0][1] += fBoneWeight * (DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[1], vert0->vertCoords)
				+ bonePtr[piBoneRefs[iBoneIndex]].second.matrix[1][3]);
			pTri[0][2] += fBoneWeight * (DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[2], vert0->vertCoords)
				+ bonePtr[piBoneRefs[iBoneIndex]].second.matrix[2][3]);
#endif
		}

		//		w = vert1->weights;
		fTotalWeight = 0.0f;
		iNumWeights = G2_GetVertWeights(vert1);
		for (k = 0; k < iNumWeights; k++)
		{
			const int iBoneIndex = G2_GetVertBoneIndex(vert1, k);
			const float fBoneWeight = G2_GetVertBoneWeight(vert1, k, fTotalWeight, iNumWeights);

#ifdef SP_GAME
			const mdxaBone_t& bone = boneCache.Eval(piBoneReferences[iBoneIndex]);

			pTri[1][0] += fBoneWeight * (DotProduct(bone.matrix[0], vert1->vertCoords) + bone.matrix[0][3]);
			pTri[1][1] += fBoneWeight * (DotProduct(bone.matrix[1], vert1->vertCoords) + bone.matrix[1][3]);
			pTri[1][2] += fBoneWeight * (DotProduct(bone.matrix[2], vert1->vertCoords) + bone.matrix[2][3]);
#else
			pTri[1][0] += fBoneWeight * (DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[0], vert1->vertCoords)
				+ bonePtr[piBoneRefs[iBoneIndex]].second.matrix[0][3]);
			pTri[1][1] += fBoneWeight * (DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[1], vert1->vertCoords)
				+ bonePtr[piBoneRefs[iBoneIndex]].second.matrix[1][3]);
			pTri[1][2] += fBoneWeight * (DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[2], vert1->vertCoords)
				+ bonePtr[piBoneRefs[iBoneIndex]].second.matrix[2][3]);
#endif
		}

		//		w = vert2->weights;
		fTotalWeight = 0.0f;
		iNumWeights = G2_GetVertWeights(vert2);
		for (k = 0; k < iNumWeights; k++)
		{
			const int iBoneIndex = G2_GetVertBoneIndex(vert2, k);
			const float fBoneWeight = G2_GetVertBoneWeight(vert2, k, fTotalWeight, iNumWeights);

#ifdef SP_GAME
			const mdxaBone_t& bone = boneCache.Eval(piBoneReferences[iBoneIndex]);

			pTri[2][0] += fBoneWeight * (DotProduct(bone.matrix[0], vert2->vertCoords) + bone.matrix[0][3]);
			pTri[2][1] += fBoneWeight * (DotProduct(bone.matrix[1], vert2->vertCoords) + bone.matrix[1][3]);
			pTri[2][2] += fBoneWeight * (DotProduct(bone.matrix[2], vert2->vertCoords) + bone.matrix[2][3]);
#else
			pTri[2][0] += fBoneWeight * (DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[0], vert2->vertCoords)
				+ bonePtr[piBoneRefs[iBoneIndex]].second.matrix[0][3]);
			pTri[2][1] += fBoneWeight * (DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[1], vert2->vertCoords)
				+ bonePtr[piBoneRefs[iBoneIndex]].second.matrix[1][3]);
			pTri[2][2] += fBoneWeight * (DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[2], vert2->vertCoords)
				+ bonePtr[piBoneRefs[iBoneIndex]].second.matrix[2][3]);
#endif
		}

		vec3_t normal;
		vec3_t up{};
		vec3_t right;
		vec3_t vec0, vec1;
		// work out baryCentricK
		const float baryCentricK = 1.0 - (surfInfo->genBarycentricI + surfInfo->genBarycentricJ);

		// now we have the model transformed into model space, now generate an origin.
#ifdef SP_GAME
		retMatrix.matrix[0][3] = pTri[0][0] * surfInfo->genBarycentricI + pTri[1][0] * surfInfo->genBarycentricJ + pTri[
			2][0] * baryCentricK;
			retMatrix.matrix[1][3] = pTri[0][1] * surfInfo->genBarycentricI + pTri[1][1] * surfInfo->genBarycentricJ + pTri[
				2][1] * baryCentricK;
				retMatrix.matrix[2][3] = pTri[0][2] * surfInfo->genBarycentricI + pTri[1][2] * surfInfo->genBarycentricJ + pTri[
					2][2] * baryCentricK;
#else
		boltList[boltNum].position.matrix[0][3] = pTri[0][0] * surfInfo->genBarycentricI + pTri[1][0] * surfInfo->
			genBarycentricJ + pTri[2][0] * baryCentricK;
		boltList[boltNum].position.matrix[1][3] = pTri[0][1] * surfInfo->genBarycentricI + pTri[1][1] * surfInfo->
			genBarycentricJ + pTri[2][1] * baryCentricK;
		boltList[boltNum].position.matrix[2][3] = pTri[0][2] * surfInfo->genBarycentricI + pTri[1][2] * surfInfo->
			genBarycentricJ + pTri[2][2] * baryCentricK;
#endif

					// generate a normal to this new triangle
					VectorSubtract(pTri[0], pTri[1], vec0);
					VectorSubtract(pTri[2], pTri[1], vec1);

					CrossProduct(vec0, vec1, normal);
					VectorNormalize(normal);

					// forward vector
#ifdef SP_GAME
					retMatrix.matrix[0][0] = normal[0];
					retMatrix.matrix[1][0] = normal[1];
					retMatrix.matrix[2][0] = normal[2];

					// up will be towards point 0 of the original triangle.
					// so lets work it out. Vector is hit point - point 0
					up[0] = retMatrix.matrix[0][3] - pTri[0][0];
					up[1] = retMatrix.matrix[1][3] - pTri[0][1];
					up[2] = retMatrix.matrix[2][3] - pTri[0][2];

					// normalise it
					VectorNormalize(up);

					// that's the up vector
					retMatrix.matrix[0][1] = up[0];
					retMatrix.matrix[1][1] = up[1];
					retMatrix.matrix[2][1] = up[2];

					// right is always straight

					CrossProduct(normal, up, right);
					// that's the up vector
					retMatrix.matrix[0][2] = right[0];
					retMatrix.matrix[1][2] = right[1];
					retMatrix.matrix[2][2] = right[2];
	}
	// no, we are looking at a normal model tag
	else
	{
		int j = 0;
		vec3_t sides[3];
		vec3_t axes[3];
		// whip through and actually transform each vertex
		auto v = reinterpret_cast<mdxmVertex_t*>((byte*)surface + surface->ofsVerts);
		const int* piBoneReferences = reinterpret_cast<int*>((byte*)surface + surface->ofsBoneReferences);
#else
		boltList[boltNum].position.matrix[0][0] = normal[0];
		boltList[boltNum].position.matrix[1][0] = normal[1];
		boltList[boltNum].position.matrix[2][0] = normal[2];

		// up will be towards point 0 of the original triangle.
		// so lets work it out. Vector is hit point - point 0
		up[0] = boltList[boltNum].position.matrix[0][3] - pTri[0][0];
		up[1] = boltList[boltNum].position.matrix[1][3] - pTri[0][1];
		up[2] = boltList[boltNum].position.matrix[2][3] - pTri[0][2];

		// normalise it
		VectorNormalize(up);

		// that's the up vector
		boltList[boltNum].position.matrix[0][1] = up[0];
		boltList[boltNum].position.matrix[1][1] = up[1];
		boltList[boltNum].position.matrix[2][1] = up[2];

		// right is always straight

		CrossProduct(normal, up, right);
		// that's the up vector
		boltList[boltNum].position.matrix[0][2] = right[0];
		boltList[boltNum].position.matrix[1][2] = right[1];
		boltList[boltNum].position.matrix[2][2] = right[2];
	}
	// no, we are looking at a normal model tag
	else
	{
		int j = 0;
		matrix3_t sides;
		matrix3_t axes;
#ifndef DEDICATED
		const int* piBoneRefs = (int*)((byte*)surface + surface->ofsBoneReferences);

		// whip through and actually transform each vertex
		auto v = (mdxmVertex_t*)((byte*)surface + surface->ofsVerts);
#else
		const int* piBoneRefs = reinterpret_cast<int*>(reinterpret_cast<byte*>(surface) + surface->ofsBoneReferences);

		// whip through and actually transform each vertex
		auto v = reinterpret_cast<mdxmVertex_t*>(reinterpret_cast<byte*>(surface) + surface->ofsVerts);
#endif
#endif
		for (j = 0; j < 3; j++)
		{
			// 			mdxmWeight_t	*w;

			VectorClear(pTri[j]);
			//			w = v->weights;

			const int iNumWeights = G2_GetVertWeights(v);

			float fTotalWeight = 0.0f;
			for (k = 0; k < iNumWeights; k++)
			{
				const int iBoneIndex = G2_GetVertBoneIndex(v, k);
				const float fBoneWeight = G2_GetVertBoneWeight(v, k, fTotalWeight, iNumWeights);

#ifdef SP_GAME
				const mdxaBone_t& bone = boneCache.Eval(piBoneReferences[iBoneIndex]);

				pTri[j][0] += fBoneWeight * (DotProduct(bone.matrix[0], v->vertCoords) + bone.matrix[0][3]);
				pTri[j][1] += fBoneWeight * (DotProduct(bone.matrix[1], v->vertCoords) + bone.matrix[1][3]);
				pTri[j][2] += fBoneWeight * (DotProduct(bone.matrix[2], v->vertCoords) + bone.matrix[2][3]);
#else
				//bone = bonePtr + piBoneRefs[w->boneIndex];
				pTri[j][0] += fBoneWeight * (DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[0], v->vertCoords)
					+ bonePtr[piBoneRefs[iBoneIndex]].second.matrix[0][3]);
				pTri[j][1] += fBoneWeight * (DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[1], v->vertCoords)
					+ bonePtr[piBoneRefs[iBoneIndex]].second.matrix[1][3]);
				pTri[j][2] += fBoneWeight * (DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[2], v->vertCoords)
					+ bonePtr[piBoneRefs[iBoneIndex]].second.matrix[2][3]);
#endif
			}

			v++; // = (mdxmVertex_t *)&v->weights[/*v->numWeights*/surface->maxVertBoneWeights];
		}

		// clear out used arrays
		memset(axes, 0, sizeof axes);
		memset(sides, 0, sizeof sides);

		// work out actual sides of the tag triangle
		for (j = 0; j < 3; j++)
		{
			sides[j][0] = pTri[(j + 1) % 3][0] - pTri[j][0];
			sides[j][1] = pTri[(j + 1) % 3][1] - pTri[j][1];
			sides[j][2] = pTri[(j + 1) % 3][2] - pTri[j][2];
		}

		// do math trig to work out what the matrix will be from this triangle's translated position
		VectorNormalize2(sides[iG2_TRISIDE_LONGEST], axes[0]);
		VectorNormalize2(sides[iG2_TRISIDE_SHORTEST], axes[1]);

		// project shortest side so that it is exactly 90 degrees to the longer side
		const float d = DotProduct(axes[0], axes[1]);
		VectorMA(axes[0], -d, axes[1], axes[0]);
		VectorNormalize2(axes[0], axes[0]);

		CrossProduct(sides[iG2_TRISIDE_LONGEST], sides[iG2_TRISIDE_SHORTEST], axes[2]);
		VectorNormalize2(axes[2], axes[2]);

		// set up location in world space of the origin point in out going matrix
#ifdef SP_GAME
		retMatrix.matrix[0][3] = pTri[MDX_TAG_ORIGIN][0];
		retMatrix.matrix[1][3] = pTri[MDX_TAG_ORIGIN][1];
		retMatrix.matrix[2][3] = pTri[MDX_TAG_ORIGIN][2];

		// copy axis to matrix - do some magic to orient minus Y to positive X and so on so bolt on stuff is oriented correctly
		retMatrix.matrix[0][0] = axes[1][0];
		retMatrix.matrix[0][1] = axes[0][0];
		retMatrix.matrix[0][2] = -axes[2][0];

		retMatrix.matrix[1][0] = axes[1][1];
		retMatrix.matrix[1][1] = axes[0][1];
		retMatrix.matrix[1][2] = -axes[2][1];

		retMatrix.matrix[2][0] = axes[1][2];
		retMatrix.matrix[2][1] = axes[0][2];
		retMatrix.matrix[2][2] = -axes[2][2];
	}
}

void G2_GetBoltMatrixLow(CGhoul2Info& ghoul2, const int boltNum, const vec3_t scale, mdxaBone_t& retMatrix)
{
	if (!ghoul2.mBoneCache)
	{
		retMatrix = identityMatrix;
		return;
	}
	assert(ghoul2.mBoneCache);
	CBoneCache& boneCache = *ghoul2.mBoneCache;
	assert(boneCache.mod);
	boltInfo_v& boltList = ghoul2.mBltlist;
	assert(boltNum >= 0 && boltNum < static_cast<int>(boltList.size()));
	// a model bolted to this one can still point at a bolt index that this model no
	// longer has (seen right after a weapon switch + vid_restart: boltNum 9, size 1);
	// the assert does nothing in release builds, so check it like rd-rend2 does
	if (boltNum < 0 || boltNum >= static_cast<int>(boltList.size()))
	{
		retMatrix = identityMatrix;
		return;
	}
	if (boltList[boltNum].boneNumber >= 0)
	{
		// the bone must exist in the bone cache this model uses right now
		if (boltList[boltNum].boneNumber >= boneCache.mNumBones)
		{
			retMatrix = identityMatrix;
			return;
		}
		const auto offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t));
		const auto skel = reinterpret_cast<mdxaSkel_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t) + offsets->offsets[boltList[boltNum]
			.boneNumber]);
		if (ghoul2.mFlags & GHOUL2_BOLTS_AS_DRAWN)
		{
			const mdxaBone_t drawn = boneCache.EvalDrawn(boltList[boltNum].boneNumber, G2_SmoothFactor(ghoul2, ghoul2.mBlist, boneCache.incomingTime));
			Multiply_3x4Matrix(&retMatrix, &drawn, &skel->BasePoseMat);
			return;
		}
		Multiply_3x4Matrix(&retMatrix, &boneCache.EvalUnsmooth(boltList[boltNum].boneNumber), &skel->BasePoseMat);
	}
	else if (boltList[boltNum].surfaceNumber >= 0)
	{
		const surfaceInfo_t* surfInfo = nullptr;
		{
			for (surfaceInfo_t& t : ghoul2.mSlist)
			{
				if (t.surface == boltList[boltNum].surfaceNumber)
				{
					surfInfo = &t;
				}
			}
		}
		const mdxmSurface_t* surface = nullptr;
		if (!surfInfo)
		{
			surface = static_cast<mdxmSurface_t*>(G2_FindSurface(boneCache.mod, boltList[boltNum].surfaceNumber, 0));
		}
		if (!surface && surfInfo && surfInfo->surface < 10000)
		{
			surface = static_cast<mdxmSurface_t*>(G2_FindSurface(boneCache.mod, surfInfo->surface, 0));
		}
		// a model surface bolt needs a surface this model really has
		// (generated surfaces find their own original surface)
		if (!surface && !(surfInfo && surfInfo->offFlags == G2SURFACEFLAG_GENERATED))
		{
			retMatrix = identityMatrix;
			return;
		}
		G2_ProcessSurfaceBolt2(boneCache, surface, boltNum, boltList, surfInfo, boneCache.mod, retMatrix);
	}
	else
	{
		// we have a bolt without a bone or surface, not a huge problem but we ought to at least clear the bolt matrix
		retMatrix = identityMatrix;
	}
}

void G2API_SetSurfaceOnOffFromSkin(CGhoul2Info* ghlInfo, const qhandle_t renderSkin)
{
	const skin_t* skin = R_GetSkinByHandle(renderSkin);
	//FIXME:  using skin handles means we have to increase the numsurfs in a skin, but reading directly would cause file hits, we need another way to cache or just deal with the larger skin_t

	if (skin)
	{
		ghlInfo->mSlist.clear(); //remove any overrides we had before.
		ghlInfo->mMeshFrameNum = 0;
		for (int j = 0; j < skin->numSurfaces; j++)
		{
			uint32_t flags = 0;
			const int surfaceNum = G2_IsSurfaceLegal(ghlInfo->currentModel, skin->surfaces[j]->name, &flags);
			// the names have both been lowercased
			if (!(flags & G2SURFACEFLAG_OFF) && strcmp(skin->surfaces[j]->shader->name, "*off") == 0)
			{
				G2_SetSurfaceOnOff(ghlInfo, skin->surfaces[j]->name, G2SURFACEFLAG_OFF);
			}
			else
			{
				//if ( strcmp( &skin->surfaces[j]->name[strlen(skin->surfaces[j]->name)-4],"_off") )
				if (surfaceNum != -1 && !(flags & G2SURFACEFLAG_OFF)) //only turn on if it's not an "_off" surface
				{
					//G2_SetSurfaceOnOff(ghlInfo, skin->surfaces[j]->name, 0);
				}
			}
		}
	}
}

// set up each surface ready for rendering in the back end
#include "rd-vanilla/tr_saberslice.h" // saber slice: R_SliceMetal, R_SliceResolvePlanes

constexpr float R_SLICE_SEAM_WIDTH = 1.6f;
constexpr int R_SLICE_MAX_CAP_SEGS = 2048;

// SJE saber slice options (vanilla): 0 r_saberSliceInsideCull, 1 r_saberSliceCap, 2 r_saberSliceSeam, 3 r_saberSliceFast (bits)
static int R_SliceOption(const int which)
{
	static cvar_t* cv[4] = { nullptr, nullptr, nullptr, nullptr };
	if (!cv[0])
	{
#ifdef R_SLICE_CVAR_DESC
		cv[0] = ri.Cvar_Get("r_saberSliceInsideCull", "1", CVAR_ARCHIVE_ND, "Saber cuts: draw the inside of a cut body only where a cut crosses it (1 on, 0 every surface)");
		cv[1] = ri.Cvar_Get("r_saberSliceCap", "1", CVAR_ARCHIVE_ND, "Saber cuts: close the cut with an exact flat cap (1 on, 0 off)");
		cv[2] = ri.Cvar_Get("r_saberSliceSeam", "1", CVAR_ARCHIVE_ND, "Saber cuts: glowing band along the cut edge that cools with the cut (1 on, 0 off)");
		cv[3] = ri.Cvar_Get("r_saberSliceFast", "127", CVAR_ARCHIVE_ND, "Saber cuts: the same picture with less work (bits) - 1 surfaces a cut took away whole are left out, 2 vertices no drawn triangle uses are left out, 4 the glow pass reuses the main pass, 8 bones decide for whole surfaces, 16 parts that did not move are not cut again, 32 with 16: a move smaller than float rounding counts as none, 64 with 16: parts the memo gave back are not skinned ahead; 127 all, 0 as before");
#else
		cv[0] = ri.Cvar_Get("r_saberSliceInsideCull", "1", CVAR_ARCHIVE_ND);
		cv[1] = ri.Cvar_Get("r_saberSliceCap", "1", CVAR_ARCHIVE_ND);
		cv[2] = ri.Cvar_Get("r_saberSliceSeam", "1", CVAR_ARCHIVE_ND);
		cv[3] = ri.Cvar_Get("r_saberSliceFast", "127", CVAR_ARCHIVE_ND);
#endif
	}
	return which >= 0 && which < 4 && cv[which] ? cv[which]->integer : 0;
}

static bool R_SliceIsInsideShader(const shader_t* sh)
{
	if (!sh)
	{
		return false;
	}
	for (int i = 0; i < 4; i++)
	{
		if (sh == tr.saberSliceInsideShader[i] || sh == tr.saberSliceMetalShader[i])
		{
			return true;
		}
	}
	return false;
}

/*
R_SliceSurfaceShowsCut (front end, SJE r_saberSliceInsideCull): false when no cut can show through this
surface, so its inside (and seam) pass isn't added at all. Bolt-ons (sabers, guns) go whole with one side
and never show a cut face. Not with r_smp: the slice caches belong to the render thread then (the back end
still skips the inside of a surface no cut crosses).
*/
static bool R_SliceSurfaceShowsCut(const mdxmSurface_t* surface, const CBoneCache* surfBones)
{
	const trRefEntity_t* ent = tr.currentEntity;
	if (!ent || !ent->e.ghoul2 || !surface || R_SmpActive())
	{
		return true;
	}
	CGhoul2Info_v& ghoul2 = *static_cast<CGhoul2Info_v*>(ent->e.ghoul2);
	if (!ghoul2.IsValid() || ghoul2.size() < 1 || !ghoul2[0].mValid || !ghoul2[0].mBoneCache || !ghoul2[0].aHeader)
	{
		return true;
	}
	if (surfBones != ghoul2[0].mBoneCache)
	{
		return false;
	}
	const sliceModes_t* m = R_SliceBuildModes(ent->e, *ghoul2[0].mBoneCache, ghoul2[0].aHeader, tr.frameCount);
	if (!m)
	{
		return false;
	}
	const int* refs = reinterpret_cast<const int*>(reinterpret_cast<const byte*>(surface) + surface->ofsBoneReferences);
	return R_SliceSurfaceCrossed(*m, refs, surface->numBoneReferences);
}

/*
R_SliceSurfaceHidden (front end, SJE r_saberSliceFast 1, DH 2026-12-03 "die fps sinken ein bei vielen
koerperteilen"): true when the clipper (RB_SaberSliceSurface) would leave nothing of this surface - every bone it is
skinned to went with another part of the cut body (R_SliceBonesHidden). Such a surface is not added at all: it was
skinned, copied, lit and uploaded for nothing (a cut-off hand drew every surface of the body, each clipped away).
Not with r_smp (the slice caches belong to the render thread then), not for bolt-ons (they go whole with one side),
not for a surface the clipper leaves whole (more vertices than it takes).
*/
static bool R_SliceSurfaceHidden(const mdxmSurface_t* surface, const CBoneCache* surfBones)
{
	const trRefEntity_t* ent = tr.currentEntity;
	if (!ent || !surface || !R_SliceActive(ent->e) || !ent->e.ghoul2 || R_SmpActive() || surface->numVerts > SHADER_MAX_VERTEXES
		|| !(R_SliceOption(3) & 1))
	{
		return false;
	}
	CGhoul2Info_v& ghoul2 = *static_cast<CGhoul2Info_v*>(ent->e.ghoul2);
	if (!ghoul2.IsValid() || ghoul2.size() < 1 || !ghoul2[0].mValid || !ghoul2[0].mBoneCache || !ghoul2[0].aHeader
		|| surfBones != ghoul2[0].mBoneCache)
	{
		return false;
	}
	const sliceModes_t* m = R_SliceBuildModes(ent->e, *ghoul2[0].mBoneCache, ghoul2[0].aHeader, tr.frameCount);
	if (!m)
	{
		return false;
	}
	const int* refs = reinterpret_cast<const int*>(reinterpret_cast<const byte*>(surface) + surface->ofsBoneReferences);
	return R_SliceBonesHidden(*m, refs, surface->numBoneReferences);
}

static void RenderSurfaces(CRenderSurface& RS)
{
	int offFlags = 0;
#ifdef _G2_GORE

#endif

	assert(RS.currentModel);
	assert(RS.currentModel->mdxm);
	// back track and get the surfinfo struct for this surface
	const auto surface = static_cast<mdxmSurface_t*>(G2_FindSurface(RS.currentModel, RS.surfaceNum, RS.lod));
	const auto surfIndexes = reinterpret_cast<mdxmHierarchyOffsets_t*>(reinterpret_cast<byte*>(RS.currentModel->mdxm) + sizeof(mdxmHeader_t));
	const mdxmSurfHierarchy_t* surfInfo = reinterpret_cast<mdxmSurfHierarchy_t*>((byte*)surfIndexes + surfIndexes->offsets[surface->
		thisSurfaceIndex]);

	// see if we have an override surface in the surface list
	const surfaceInfo_t* surfOverride = G2_FindOverrideSurface(RS.surfaceNum, RS.rootSList);

	// really, we should use the default flags for this surface unless it's been overriden
	offFlags = surfInfo->flags;

	// set the off flags if we have some
	if (surfOverride)
	{
		offFlags = surfOverride->offFlags;
	}

	// if this surface is not off, add it to the shader render list
	// (SJE: nor when a saber cut took all of it away - R_SliceSurfaceHidden; its children are still looked at)
	if (!offFlags && !R_SliceSurfaceHidden(surface, RS.boneCache))
	{
		const shader_t* shader = nullptr;
		if (RS.cust_shader)
		{
			shader = RS.cust_shader;
		}
		else if (RS.skin)
		{
			// match the surface name to something in the skin file
			shader = R_GetShaderByHandle(surfInfo->shaderIndex); //tr.defaultShader;
			for (int j = 0; j < RS.skin->numSurfaces; j++)
			{
				// the names have both been lowercased
				if (strcmp(RS.skin->surfaces[j]->name, surfInfo->name) == 0)
				{
					shader = RS.skin->surfaces[j]->shader;
					break;
				}
			}
		}
		else
		{
			shader = R_GetShaderByHandle(surfInfo->shaderIndex);
		}

		// we will add shadows even if the main object isn't visible in the view
		// stencil shadows can't do personal models unless I polyhedron clip
		//using z-fail now so can do personal models -rww
		if (r_AdvancedsurfaceSprites->integer)
		{
			if (r_shadows->integer == 2
				&& !(RS.renderfx & (RF_NOSHADOW | RF_DEPTHHACK))
				&& shader->sort == SS_OPAQUE)
			{
				// set the surface info to point at the where the transformed bone list is going to be for when the surface gets rendered out
				CRenderableSurface* newSurf = AllocRS();
				if (surface->numVerts >= SHADER_MAX_VERTEXES / 2)
				{
					//we need numVerts*2 xyz slots free in tess to do shadow, if this surf is going to exceed that then let's try the lowest lod -rww
					const auto lowsurface = static_cast<mdxmSurface_t*>(G2_FindSurface(RS.currentModel, RS.surfaceNum, RS.currentModel->numLods - 1));
					newSurf->surfaceData = lowsurface;
				}
				else
				{
					newSurf->surfaceData = surface;
				}
				newSurf->boneCache = RS.boneCache;
				R_AddDrawSurf(reinterpret_cast<surfaceType_t*>(newSurf), tr.shadowShader, 0, qfalse);
			}
		}
		else
		{
			if (r_shadows->integer == 2
				&& (RS.renderfx & RF_SHADOW_PLANE)
				&& !(RS.renderfx & (RF_NOSHADOW | RF_DEPTHHACK))
				&& shader->sort == SS_OPAQUE)
			{
				// set the surface info to point at the where the transformed bone list is going to be for when the surface gets rendered out
				CRenderableSurface* newSurf = AllocRS();
				if (surface->numVerts >= SHADER_MAX_VERTEXES / 2)
				{
					//we need numVerts*2 xyz slots free in tess to do shadow, if this surf is going to exceed that then let's try the lowest lod -rww
					const auto lowsurface = static_cast<mdxmSurface_t*>(G2_FindSurface(RS.currentModel, RS.surfaceNum, RS.currentModel->numLods - 1));
					newSurf->surfaceData = lowsurface;
				}
				else
				{
					newSurf->surfaceData = surface;
				}
				newSurf->boneCache = RS.boneCache;
				R_AddDrawSurf(reinterpret_cast<surfaceType_t*>(newSurf), tr.shadowShader, 0, qfalse);
			}
		}

		// projection shadows work fine with personal models
		if (r_shadows->integer == 3
			&& RS.renderfx & RF_SHADOW_PLANE
			&& !(RS.renderfx & RF_NOSHADOW)
			&& shader->sort == SS_OPAQUE)
		{
			// set the surface info to point at the where the transformed bone list is going to be for when the surface gets rendered out
			CRenderableSurface* newSurf = AllocRS();
			newSurf->surfaceData = surface;
			newSurf->boneCache = RS.boneCache;
			R_AddDrawSurf(reinterpret_cast<surfaceType_t*>(newSurf), tr.projectionShadowShader, 0, qfalse);
		}

		// don't add third_person objects if not viewing through a portal
		if (!RS.personalModel)
		{
			// set the surface info to point at the where the transformed bone list is going to be for when the surface gets rendered out
			CRenderableSurface* newSurf = AllocRS();
			newSurf->surfaceData = surface;
			newSurf->boneCache = RS.boneCache;
			R_AddDrawSurf(reinterpret_cast<surfaceType_t*>(newSurf), shader, RS.fogNum, qfalse);

			// saber slice: draw the inside of a cut model (its back faces, only seen through the cut) in a glowing
			// colour, so the cut face has exactly the body's shape (rend2 does this in its shaders)
			// SJE: only for surfaces a cut can show through (r_saberSliceInsideCull), plus the glowing seam band along
			// the cut while it is hot (r_saberSliceSeam); the exact flat cap is added to the inside pass by the clipper
			if (tr.currentEntity && (tr.currentEntity->e.renderfx & RF_SABERSLICE) && tr.currentEntity->e.sliceCount > 0
				&& shader->sort == SS_OPAQUE)
			{
				const float heat = tr.currentEntity->e.sliceHeat;
				const bool showsCut = !R_SliceOption(0) || R_SliceSurfaceShowsCut(surface, RS.boneCache);
				if (showsCut && shader->cullType == CT_FRONT_SIDED)
				{
					const int level = heat > 0.75f ? 0 : heat > 0.45f ? 1 : heat > 0.2f ? 2 : 3;
					shader_t* inside = R_SliceMetal(tr.currentEntity->e) && tr.saberSliceMetalShader[level]
						? tr.saberSliceMetalShader[level] // a metal body (super battle droid): hot metal
						: tr.saberSliceInsideShader[level];
					if (inside)
					{
						CRenderableSurface* insideSurf = AllocRS();
						insideSurf->surfaceData = surface;
						insideSurf->boneCache = RS.boneCache;
						R_AddDrawSurf(reinterpret_cast<surfaceType_t*>(insideSurf), inside, RS.fogNum, qfalse);
					}
				}
				if (showsCut && heat > 0.02f && tr.saberSliceSeamShader && R_SliceOption(2))
				{
					CRenderableSurface* seamSurf = AllocRS();
					seamSurf->surfaceData = surface;
					seamSurf->boneCache = RS.boneCache;
					R_AddDrawSurf(reinterpret_cast<surfaceType_t*>(seamSurf), tr.saberSliceSeamShader, RS.fogNum, qfalse);
				}
			}

#ifdef _G2_GORE
			if (RS.gore_set)
			{
				const int curTime = G2API_GetTime(tr.refdef.time);
				const std::pair<std::multimap<int, SGoreSurface>::iterator, std::multimap<int, SGoreSurface>::iterator>
					range =
					RS.gore_set->mGoreRecords.equal_range(RS.surfaceNum);
				CRenderableSurface* last = newSurf;
				for (auto k = range.first; k != range.second;)
				{
					auto kcur = k;
					++k;
					GoreTextureCoordinates* tex = FindGoreRecord((*kcur).second.mGoreTag);
					if (!tex || // it is gone, lets get rid of it
						kcur->second.mDeleteTime && curTime >= kcur->second.mDeleteTime) // out of time
					{
						if (tex)
						{
							(*tex).~GoreTextureCoordinates();
							//I don't know what's going on here, it should call the destructor for
							//this when it erases the record but sometimes it doesn't. -rww
						}

						RS.gore_set->mGoreRecords.erase(kcur);
					}
					else if (tex->tex[RS.lod])
					{
						CRenderableSurface* newSurf2 = AllocRS();
						*newSurf2 = *newSurf;
						newSurf2->goreChain = nullptr;
						newSurf2->alternateTex = R_G2SmpGoreCopy(tex->tex[RS.lod]);	// r_smp: the frame's own copy
						newSurf2->scale = 1.0f;
						newSurf2->fade = 1.0f;
						newSurf2->impactTime = 1.0f; // done with
						constexpr int magicFactor42 = 500; // ms, impact time
						if (curTime > (*kcur).second.mGoreGrowStartTime && curTime < (*kcur).second.mGoreGrowStartTime +
							magicFactor42)
						{
							newSurf2->impactTime = static_cast<float>(curTime - (*kcur).second.mGoreGrowStartTime) /
								static_cast<float>(magicFactor42); // linear
						}
						if (curTime < (*kcur).second.mGoreGrowEndTime)
						{
							newSurf2->scale = 1.0f / ((curTime - (*kcur).second.mGoreGrowStartTime) * (*kcur).second.mGoreGrowFactor + (*kcur).second.mGoreGrowOffset);
							if (newSurf2->scale < 1.0f)
							{
								newSurf2->scale = 1.0f;
							}
						}
						shader_t* gshader = nullptr;
						if ((*kcur).second.shader)
						{
							gshader = R_GetShaderByHandle((*kcur).second.shader);
						}
						else
						{
							gshader = R_GetShaderByHandle(goreShader);
						}

						// Set fade on surf.
						//Only if we have a fade time set, and let us fade on rgb if we want -rww
						if ((*kcur).second.mDeleteTime && (*kcur).second.mFadeTime)
						{
							if ((*kcur).second.mDeleteTime - curTime < (*kcur).second.mFadeTime)
							{
								newSurf2->fade = static_cast<float>((*kcur).second.mDeleteTime - curTime) / (*kcur).
									second.mFadeTime;
								if ((*kcur).second.mFadeRGB)
								{
									//RGB fades are scaled from 2.0f to 3.0f (simply to differentiate)
									newSurf2->fade += 2.0f;

									if (newSurf2->fade < 2.01f)
									{
										newSurf2->fade = 2.01f;
									}
								}
							}
						}

						last->goreChain = newSurf2;
						last = newSurf2;
						R_AddDrawSurf(reinterpret_cast<surfaceType_t*>(newSurf2), gshader, RS.fogNum, qfalse);
					}
				}
			}
#endif
		}
	}

	// if we are turning off all descendants, then stop this recursion now
	if (offFlags & G2SURFACEFLAG_NODESCENDANTS)
	{
		return;
	}

	// now recursively call for the children
	for (int i = 0; i < surfInfo->numChildren; i++)
	{
		RS.surfaceNum = surfInfo->childIndexes[i];
		RenderSurfaces(RS);
	}
#else
		boltList[boltNum].position.matrix[0][3] = pTri[MDX_TAG_ORIGIN][0];
		boltList[boltNum].position.matrix[1][3] = pTri[MDX_TAG_ORIGIN][1];
		boltList[boltNum].position.matrix[2][3] = pTri[MDX_TAG_ORIGIN][2];

		// copy axis to matrix - do some magic to orient minus Y to positive X and so on so bolt on stuff is oriented correctly
		boltList[boltNum].position.matrix[0][0] = axes[1][0];
		boltList[boltNum].position.matrix[0][1] = axes[0][0];
		boltList[boltNum].position.matrix[0][2] = -axes[2][0];

		boltList[boltNum].position.matrix[1][0] = axes[1][1];
		boltList[boltNum].position.matrix[1][1] = axes[0][1];
		boltList[boltNum].position.matrix[1][2] = -axes[2][1];

		boltList[boltNum].position.matrix[2][0] = axes[1][2];
		boltList[boltNum].position.matrix[2][1] = axes[0][2];
		boltList[boltNum].position.matrix[2][2] = -axes[2][2];
	}
}

// now go through all the generated surfaces that aren't included in the model surface hierarchy and create the correct bolt info for them
static void G2_ProcessGeneratedSurfaceBolts(CGhoul2Info& ghoul2, const mdxaBone_v& bonePtr, model_t* mod_t)
{
#ifdef G2_PERFORMANCE_ANALYSIS
	G2PerformanceTimer_G2_ProcessGeneratedSurfaceBolts.Start();
#endif
	// look through the surfaces off the end of the pre-defined model surfaces
	for (size_t i = 0; i < ghoul2.mSlist.size(); i++)
	{
		// only look for bolts if we are actually a generated surface, and not just an overriden one
		if (ghoul2.mSlist[i].offFlags & G2SURFACEFLAG_GENERATED)
		{
			// well alrighty then. Lets see if there is a bolt that is attempting to use it
			const int boltNum = G2_Find_Bolt_surfaceNum(ghoul2.mBltlist, i, G2SURFACEFLAG_GENERATED);
			// yes - ok, processing time.
			if (boltNum != -1)
			{
				G2_ProcessSurfaceBolt(bonePtr, nullptr, boltNum, ghoul2.mBltlist, &ghoul2.mSlist[i], mod_t);
			}
		}
	}
#ifdef G2_PERFORMANCE_ANALYSIS
	G2Time_G2_ProcessGeneratedSurfaceBolts += G2PerformanceTimer_G2_ProcessGeneratedSurfaceBolts.End();
#endif
}

#ifndef DEDICATED
#include "rd-vanilla/tr_saberslice.h" // saber slice: R_SliceMetal, R_SliceResolvePlanes

#define R_SLICE_CVAR_DESC
constexpr float R_SLICE_SEAM_WIDTH = 1.6f;
constexpr int R_SLICE_MAX_CAP_SEGS = 2048;

// SJE saber slice options (vanilla): 0 r_saberSliceInsideCull, 1 r_saberSliceCap, 2 r_saberSliceSeam, 3 r_saberSliceFast (bits)
static int R_SliceOption(const int which)
{
	static cvar_t* cv[4] = { nullptr, nullptr, nullptr, nullptr };
	if (!cv[0])
	{
#ifdef R_SLICE_CVAR_DESC
		cv[0] = ri.Cvar_Get("r_saberSliceInsideCull", "1", CVAR_ARCHIVE_ND, "Saber cuts: draw the inside of a cut body only where a cut crosses it (1 on, 0 every surface)");
		cv[1] = ri.Cvar_Get("r_saberSliceCap", "1", CVAR_ARCHIVE_ND, "Saber cuts: close the cut with an exact flat cap (1 on, 0 off)");
		cv[2] = ri.Cvar_Get("r_saberSliceSeam", "1", CVAR_ARCHIVE_ND, "Saber cuts: glowing band along the cut edge that cools with the cut (1 on, 0 off)");
		cv[3] = ri.Cvar_Get("r_saberSliceFast", "127", CVAR_ARCHIVE_ND, "Saber cuts: the same picture with less work (bits) - 1 surfaces a cut took away whole are left out, 2 vertices no drawn triangle uses are left out, 4 the glow pass reuses the main pass, 8 bones decide for whole surfaces, 16 parts that did not move are not cut again, 32 with 16: a move smaller than float rounding counts as none, 64 with 16: parts the memo gave back are not skinned ahead; 127 all, 0 as before");
#else
		cv[0] = ri.Cvar_Get("r_saberSliceInsideCull", "1", CVAR_ARCHIVE_ND);
		cv[1] = ri.Cvar_Get("r_saberSliceCap", "1", CVAR_ARCHIVE_ND);
		cv[2] = ri.Cvar_Get("r_saberSliceSeam", "1", CVAR_ARCHIVE_ND);
		cv[3] = ri.Cvar_Get("r_saberSliceFast", "127", CVAR_ARCHIVE_ND);
#endif
	}
	return which >= 0 && which < 4 && cv[which] ? cv[which]->integer : 0;
}

static bool R_SliceIsInsideShader(const shader_t* sh)
{
	if (!sh)
	{
		return false;
	}
	for (int i = 0; i < 4; i++)
	{
		if (sh == tr.saberSliceInsideShader[i] || sh == tr.saberSliceMetalShader[i])
		{
			return true;
		}
	}
	return false;
}

/*
R_SliceSurfaceShowsCut (front end, SJE r_saberSliceInsideCull): false when no cut can show through this
surface, so its inside (and seam) pass isn't added at all. Bolt-ons (sabers, guns) go whole with one side
and never show a cut face. Not with r_smp: the slice caches belong to the render thread then (the back end
still skips the inside of a surface no cut crosses).
*/
static bool R_SliceSurfaceShowsCut(const mdxmSurface_t* surface, const CBoneCache* surfBones)
{
	const trRefEntity_t* ent = tr.currentEntity;
	if (!ent || !ent->e.ghoul2 || !surface || R_SmpActive())
	{
		return true;
	}
	CGhoul2Info_v& ghoul2 = *static_cast<CGhoul2Info_v*>(ent->e.ghoul2);
	if (!ghoul2.IsValid() || ghoul2.size() < 1 || !ghoul2[0].mValid || !ghoul2[0].mBoneCache || !ghoul2[0].aHeader)
	{
		return true;
	}
	if (surfBones != ghoul2[0].mBoneCache)
	{
		return false;
	}
	const sliceModes_t* m = R_SliceBuildModes(ent->e, *ghoul2[0].mBoneCache, ghoul2[0].aHeader, tr.frameCount);
	if (!m)
	{
		return false;
	}
	const int* refs = reinterpret_cast<const int*>(reinterpret_cast<const byte*>(surface) + surface->ofsBoneReferences);
	return R_SliceSurfaceCrossed(*m, refs, surface->numBoneReferences);
}

/*
R_SliceSurfaceHidden (front end, SJE r_saberSliceFast 1, DH 2026-12-03 "die fps sinken ein bei vielen
koerperteilen"): true when the clipper (RB_SaberSliceSurface) would leave nothing of this surface - every bone it is
skinned to went with another part of the cut body (R_SliceBonesHidden). Such a surface is not added at all: it was
skinned, copied, lit and uploaded for nothing (a cut-off hand drew every surface of the body, each clipped away).
Not with r_smp (the slice caches belong to the render thread then), not for bolt-ons (they go whole with one side),
not for a surface the clipper leaves whole (more vertices than it takes).
*/
static bool R_SliceSurfaceHidden(const mdxmSurface_t* surface, const CBoneCache* surfBones)
{
	const trRefEntity_t* ent = tr.currentEntity;
	if (!ent || !surface || !R_SliceActive(ent->e) || !ent->e.ghoul2 || R_SmpActive() || surface->numVerts > SHADER_MAX_VERTEXES
		|| !(R_SliceOption(3) & 1))
	{
		return false;
	}
	CGhoul2Info_v& ghoul2 = *static_cast<CGhoul2Info_v*>(ent->e.ghoul2);
	if (!ghoul2.IsValid() || ghoul2.size() < 1 || !ghoul2[0].mValid || !ghoul2[0].mBoneCache || !ghoul2[0].aHeader
		|| surfBones != ghoul2[0].mBoneCache)
	{
		return false;
	}
	const sliceModes_t* m = R_SliceBuildModes(ent->e, *ghoul2[0].mBoneCache, ghoul2[0].aHeader, tr.frameCount);
	if (!m)
	{
		return false;
	}
	const int* refs = reinterpret_cast<const int*>(reinterpret_cast<const byte*>(surface) + surface->ofsBoneReferences);
	return R_SliceBonesHidden(*m, refs, surface->numBoneReferences);
}

static void RenderSurfaces(CRenderSurface& RS) //also ended up just ripping right from SP.
{
#ifdef G2_PERFORMANCE_ANALYSIS
	G2PerformanceTimer_RenderSurfaces.Start();
#endif
	int offFlags = 0;
#ifdef _G2_GORE
	constexpr bool drawGore = true;
#endif

	assert(RS.currentModel);
	assert(RS.currentModel->mdxm);
	// back track and get the surfinfo struct for this surface
	const auto surface = static_cast<mdxmSurface_t*>(G2_FindSurface(RS.currentModel, RS.surfaceNum, RS.lod));
	const auto surfIndexes = (mdxmHierarchyOffsets_t*)((byte*)RS.currentModel->mdxm + sizeof(mdxmHeader_t));
	const mdxmSurfHierarchy_t* surfInfo = (mdxmSurfHierarchy_t*)((byte*)surfIndexes + surfIndexes->offsets[surface->
		thisSurfaceIndex]);

	// see if we have an override surface in the surface list
	const surfaceInfo_t* surfOverride = G2_FindOverrideSurface(RS.surfaceNum, RS.rootSList);

	// really, we should use the default flags for this surface unless it's been overriden
	offFlags = surfInfo->flags;

	// set the off flags if we have some
	if (surfOverride)
	{
		offFlags = surfOverride->offFlags;
	}

	// if this surface is not off, add it to the shader render list
	// (SJE: nor when a saber cut took all of it away - R_SliceSurfaceHidden; its children are still looked at)
	if (!offFlags && !R_SliceSurfaceHidden(surface, RS.boneCache))
	{
		const shader_t* shader = nullptr;
		if (RS.cust_shader)
		{
			shader = RS.cust_shader;
		}
		else if (RS.skin)
		{
			// match the surface name to something in the skin file
			shader = tr.defaultShader;
			for (int j = 0; j < RS.skin->numSurfaces; j++)
			{
				// the names have both been lowercased
				if (strcmp(RS.skin->surfaces[j]->name, surfInfo->name) == 0)
				{
					shader = static_cast<shader_t*>(RS.skin->surfaces[j]->shader);
					break;
				}
			}
		}
		else
		{
			shader = R_GetShaderByHandle(surfInfo->shaderIndex);
		}

		// we will add shadows even if the main object isn't visible in the view
		// stencil shadows can't do personal models unless I polyhedron clip
		//using z-fail now so can do personal models -rww
		if (r_AdvancedsurfaceSprites->integer)
		{
			if (r_shadows->integer == 2
				&& !(RS.renderfx & (RF_NOSHADOW | RF_DEPTHHACK))
				&& shader->sort == SS_OPAQUE)
			{
				// set the surface info to point at the where the transformed bone list is going to be for when the surface gets rendered out
				const auto newSurf = new CRenderableSurface;
				if (surface->numVerts >= SHADER_MAX_VERTEXES / 2)
				{
					//we need numVerts*2 xyz slots free in tess to do shadow, if this surf is going to exceed that then let's try the lowest lod -rww
					const auto lowsurface = static_cast<mdxmSurface_t*>(G2_FindSurface(RS.currentModel, RS.surfaceNum, RS.currentModel->numLods - 1));
					newSurf->surfaceData = lowsurface;
				}
				else
				{
					newSurf->surfaceData = surface;
				}
				newSurf->boneCache = RS.boneCache;
				R_AddDrawSurf(reinterpret_cast<surfaceType_t*>(newSurf), tr.shadowShader, 0, qfalse);
			}
		}
		else
		{
			if (r_shadows->integer == 2
				&& (RS.renderfx & RF_SHADOW_PLANE)
				&& !(RS.renderfx & (RF_NOSHADOW | RF_DEPTHHACK))
				&& shader->sort == SS_OPAQUE)
			{
				// set the surface info to point at the where the transformed bone list is going to be for when the surface gets rendered out
				const auto newSurf = new CRenderableSurface;
				if (surface->numVerts >= SHADER_MAX_VERTEXES / 2)
				{
					//we need numVerts*2 xyz slots free in tess to do shadow, if this surf is going to exceed that then let's try the lowest lod -rww
					const auto lowsurface = static_cast<mdxmSurface_t*>(G2_FindSurface(RS.currentModel, RS.surfaceNum, RS.currentModel->numLods - 1));
					newSurf->surfaceData = lowsurface;
				}
				else
				{
					newSurf->surfaceData = surface;
				}
				newSurf->boneCache = RS.boneCache;
				R_AddDrawSurf((surfaceType_t*)newSurf, tr.shadowShader, 0, qfalse);
			}
		}

		// projection shadows work fine with personal models
		if (r_shadows->integer == 3
			&& RS.renderfx & RF_SHADOW_PLANE
			&& !(RS.renderfx & RF_NOSHADOW)
			&& shader->sort == SS_OPAQUE)
		{
			// set the surface info to point at the where the transformed bone list is going to be for when the surface gets rendered out
			const auto newSurf = new CRenderableSurface;
			newSurf->surfaceData = surface;
			newSurf->boneCache = RS.boneCache;
			R_AddDrawSurf(reinterpret_cast<surfaceType_t*>(newSurf), tr.projectionShadowShader, 0, qfalse);
		}

		// don't add third_person objects if not viewing through a portal
		if (!RS.personalModel)
		{
			// set the surface info to point at the where the transformed bone list is going to be for when the surface gets rendered out
			const auto newSurf = new CRenderableSurface;
			newSurf->surfaceData = surface;
			newSurf->boneCache = RS.boneCache;
			R_AddDrawSurf((surfaceType_t*)newSurf, (shader_t*)shader, RS.fogNum, qfalse);

			// saber slice: draw the inside of a cut model (its back faces, only seen through the cut) in a glowing
			// colour, so the cut face has exactly the body's shape (rend2 does this in its shaders)
			// SJE: only for surfaces a cut can show through (r_saberSliceInsideCull), plus the glowing seam band along
			// the cut while it is hot (r_saberSliceSeam); the exact flat cap is added to the inside pass by the clipper
			if (tr.currentEntity && (tr.currentEntity->e.renderfx & RF_SABERSLICE) && tr.currentEntity->e.sliceCount > 0
				&& shader->sort == SS_OPAQUE)
			{
				const float heat = tr.currentEntity->e.sliceHeat;
				const bool showsCut = !R_SliceOption(0) || R_SliceSurfaceShowsCut(surface, RS.boneCache);
				if (showsCut && shader->cullType == CT_FRONT_SIDED)
				{
					const int level = heat > 0.75f ? 0 : heat > 0.45f ? 1 : heat > 0.2f ? 2 : 3;
					shader_t* inside = R_SliceMetal(tr.currentEntity->e) && tr.saberSliceMetalShader[level]
						? tr.saberSliceMetalShader[level] // a metal body (super battle droid): hot metal
						: tr.saberSliceInsideShader[level];
					if (inside)
					{
						const auto insideSurf = new CRenderableSurface;
						insideSurf->surfaceData = surface;
						insideSurf->boneCache = RS.boneCache;
						R_AddDrawSurf(reinterpret_cast<surfaceType_t*>(insideSurf), inside, RS.fogNum, qfalse);
					}
				}
				if (showsCut && heat > 0.02f && tr.saberSliceSeamShader && R_SliceOption(2))
				{
					const auto seamSurf = new CRenderableSurface;
					seamSurf->surfaceData = surface;
					seamSurf->boneCache = RS.boneCache;
					R_AddDrawSurf(reinterpret_cast<surfaceType_t*>(seamSurf), tr.saberSliceSeamShader, RS.fogNum, qfalse);
				}
			}

#ifdef _G2_GORE
			if (RS.gore_set)
			{
				const int curTime = G2API_GetTime(tr.refdef.time);
				const std::pair<std::multimap<int, SGoreSurface>::iterator, std::multimap<int, SGoreSurface>::iterator>
					range =
					RS.gore_set->mGoreRecords.equal_range(RS.surfaceNum);
				CRenderableSurface* last = newSurf;
				for (auto k = range.first; k != range.second;)
				{
					auto kcur = k;
					++k;
					GoreTextureCoordinates* tex = FindGoreRecord((*kcur).second.mGoreTag);
					if (!tex || // it is gone, lets get rid of it
						kcur->second.mDeleteTime && curTime >= kcur->second.mDeleteTime) // out of time
					{
						if (tex)
						{
							(*tex).~GoreTextureCoordinates();
							//I don't know what's going on here, it should call the destructor for
							//this when it erases the record but sometimes it doesn't. -rww
						}

						RS.gore_set->mGoreRecords.erase(kcur);
					}
					else if (tex->tex[RS.lod])
					{
						CRenderableSurface* newSurf2 = AllocRS();
						*newSurf2 = *newSurf;
						newSurf2->goreChain = nullptr;
						newSurf2->alternateTex = R_G2SmpGoreCopy(tex->tex[RS.lod]);	// r_smp: the frame's own copy
						newSurf2->scale = 1.0f;
						newSurf2->fade = 1.0f;
						newSurf2->impactTime = 1.0f; // done with
						constexpr int magicFactor42 = 500; // ms, impact time
						if (curTime > (*kcur).second.mGoreGrowStartTime && curTime < (*kcur).second.mGoreGrowStartTime +
							magicFactor42)
						{
							newSurf2->impactTime = static_cast<float>(curTime - (*kcur).second.mGoreGrowStartTime) /
								static_cast<float>(magicFactor42); // linear
						}
						if (curTime < (*kcur).second.mGoreGrowEndTime)
						{
							newSurf2->scale = 1.0f / ((curTime - (*kcur).second.mGoreGrowStartTime) * (*kcur).second.mGoreGrowFactor + (*kcur).second.mGoreGrowOffset);
							if (newSurf2->scale < 1.0f)
							{
								newSurf2->scale = 1.0f;
							}
						}
						shader_t* gshader = nullptr;
						if ((*kcur).second.shader)
						{
							gshader = R_GetShaderByHandle((*kcur).second.shader);
						}
						else
						{
							gshader = R_GetShaderByHandle(goreShader);
						}

						// Set fade on surf.
						//Only if we have a fade time set, and let us fade on rgb if we want -rww
						if ((*kcur).second.mDeleteTime && (*kcur).second.mFadeTime)
						{
							if ((*kcur).second.mDeleteTime - curTime < (*kcur).second.mFadeTime)
							{
								newSurf2->fade = static_cast<float>((*kcur).second.mDeleteTime - curTime) / (*kcur).
									second.mFadeTime;
								if ((*kcur).second.mFadeRGB)
								{
									//RGB fades are scaled from 2.0f to 3.0f (simply to differentiate)
									newSurf2->fade += 2.0f;

									if (newSurf2->fade < 2.01f)
									{
										newSurf2->fade = 2.01f;
									}
								}
							}
						}

						last->goreChain = newSurf2;
						last = newSurf2;
						R_AddDrawSurf((surfaceType_t*)newSurf2, gshader, RS.fogNum, qfalse);
					}
				}
			}
#endif
		}
	}

	// if we are turning off all descendants, then stop this recursion now
	if (offFlags & G2SURFACEFLAG_NODESCENDANTS)
	{
		return;
	}

	// now recursively call for the children
	for (int i = 0; i < surfInfo->numChildren; i++)
	{
		RS.surfaceNum = surfInfo->childIndexes[i];
		RenderSurfaces(RS);
	}

#ifdef G2_PERFORMANCE_ANALYSIS
	G2Time_RenderSurfaces += G2PerformanceTimer_RenderSurfaces.End();
#endif
}
#endif

// Go through the model and deal with just the surfaces that are tagged as bolt on points - this is for the server side skeleton construction
static void ProcessModelBoltSurfaces(const int surfaceNum, surfaceInfo_v& rootSList, mdxaBone_v& bonePtr, model_t* currentModel, const int lod, boltInfo_v& boltList)
{
#ifdef G2_PERFORMANCE_ANALYSIS
	G2PerformanceTimer_ProcessModelBoltSurfaces.Start();
#endif

	// back track and get the surfinfo struct for this surface
	const auto surface = static_cast<mdxmSurface_t*>(G2_FindSurface(currentModel, surfaceNum, 0));
#ifndef DEDICATED
	const auto surfIndexes = (mdxmHierarchyOffsets_t*)((byte*)currentModel->mdxm + sizeof(mdxmHeader_t));
	const mdxmSurfHierarchy_t* surfInfo = (mdxmSurfHierarchy_t*)((byte*)surfIndexes + surfIndexes->offsets[surface->
		thisSurfaceIndex]);

	// see if we have an override surface in the surface list
	const surfaceInfo_t* surf_override = G2_FindOverrideSurface(surfaceNum, rootSList);
#else
	const auto surfIndexes = reinterpret_cast<mdxmHierarchyOffsets_t*>(reinterpret_cast<byte*>(currentModel->mdxm) + sizeof(mdxmHeader_t));
	const mdxmSurfHierarchy_t* surfInfo = reinterpret_cast<mdxmSurfHierarchy_t*>((byte*)surfIndexes + surfIndexes->offsets[surface->
		thisSurfaceIndex]);

	// see if we have an override surface in the surface list
	surfaceInfo_t* surf_override = G2_FindOverrideSurface(surfaceNum, rootSList);
#endif

	// really, we should use the default flags for this surface unless it's been overriden
	int offFlags = surfInfo->flags;

	// set the off flags if we have some
	if (surf_override)
	{
		offFlags = surf_override->offFlags;
	}

	// is this surface considered a bolt surface?
	if (surfInfo->flags & G2SURFACEFLAG_ISBOLT)
	{
		// well alrighty then. Lets see if there is a bolt that is attempting to use it
		const int bolt_num = G2_Find_Bolt_surfaceNum(boltList, surfaceNum, 0);
		// yes - ok, processing time.
		if (bolt_num != -1)
		{
			G2_ProcessSurfaceBolt(bonePtr, surface, bolt_num, boltList, surf_override, currentModel);
		}
	}

	// if we are turning off all descendants, then stop this recursion now
	if (offFlags & G2SURFACEFLAG_NODESCENDANTS)
	{
		return;
	}

	// now recursively call for the children
	for (int i = 0; i < surfInfo->numChildren; i++)
	{
		ProcessModelBoltSurfaces(surfInfo->childIndexes[i], rootSList, bonePtr, currentModel, lod, boltList);
	}

#ifdef G2_PERFORMANCE_ANALYSIS
	G2Time_ProcessModelBoltSurfaces += G2PerformanceTimer_ProcessModelBoltSurfaces.End();
#endif
}

// build the used bone list so when doing bone transforms we can determine if we need to do it or not
void G2_ConstructUsedBoneList(CConstructBoneList& CBL)
{
	int i = 0;

	// back track and get the surfinfo struct for this surface
	const mdxmSurface_t* surface = static_cast<mdxmSurface_t*>(G2_FindSurface(
		CBL.currentModel, CBL.surfaceNum, 0));
#ifndef DEDICATED
	const mdxmHierarchyOffsets_t* surfIndexes = (mdxmHierarchyOffsets_t*)((byte*)CBL.currentModel->mdxm + sizeof(
		mdxmHeader_t));
	const mdxmSurfHierarchy_t* surfInfo = (mdxmSurfHierarchy_t*)((byte*)surfIndexes + surfIndexes->offsets[surface->
		thisSurfaceIndex]);
#else
	const mdxmHierarchyOffsets_t* surfIndexes = reinterpret_cast<mdxmHierarchyOffsets_t*>((byte*)CBL.currentModel->mdxm + sizeof(
		mdxmHeader_t));
	const mdxmSurfHierarchy_t* surfInfo = reinterpret_cast<mdxmSurfHierarchy_t*>((byte*)surfIndexes + surfIndexes->offsets[surface->
		thisSurfaceIndex]);
#endif
	const model_t* mod_a = R_GetModelByHandle(CBL.currentModel->mdxm->animIndex);
#ifndef DEDICATED
	const mdxaSkelOffsets_t* offsets = (mdxaSkelOffsets_t*)((byte*)mod_a->mdxa + sizeof(mdxaHeader_t));
#else
	const mdxaSkelOffsets_t* offsets = reinterpret_cast<mdxaSkelOffsets_t*>(reinterpret_cast<byte*>(mod_a->mdxa) + sizeof(mdxaHeader_t));
#endif

	// see if we have an override surface in the surface list
	const surfaceInfo_t* surfOverride = G2_FindOverrideSurface(CBL.surfaceNum, CBL.rootSList);

	// really, we should use the default flags for this surface unless it's been overriden
	int offFlags = surfInfo->flags;

	// set the off flags if we have some
	if (surfOverride)
	{
		offFlags = surfOverride->offFlags;
	}

	// if this surface is not off, add it to the shader render list
	if (!(offFlags & G2SURFACEFLAG_OFF))
	{
#ifndef DEDICATED
		const int* bonesReferenced = (int*)((byte*)surface + surface->ofsBoneReferences);
#else
		const int* bonesReferenced = reinterpret_cast<int*>((byte*)surface + surface->ofsBoneReferences);
#endif
		// now whip through the bones this surface uses
		for (i = 0; i < surface->numBoneReferences; i++)
		{
			const int iBoneIndex = bonesReferenced[i];
			CBL.boneUsedList[iBoneIndex] = 1;

			// now go and check all the descendant bones attached to this bone and see if any have the always flag on them. If so, activate them
#ifndef DEDICATED
			const mdxaSkel_t* skel = (mdxaSkel_t*)((byte*)mod_a->mdxa + sizeof(mdxaHeader_t) + offsets->offsets[
				iBoneIndex]);

			// for every child bone...
			for (int j = 0; j < skel->numChildren; j++)
			{
				// get the skel data struct for each child bone of the referenced bone
				const mdxaSkel_t* childSkel = (mdxaSkel_t*)((byte*)mod_a->mdxa + sizeof(mdxaHeader_t) + offsets->offsets
					[skel->
					children[j]]);
#else
			const mdxaSkel_t* skel = reinterpret_cast<mdxaSkel_t*>((byte*)mod_a->mdxa + sizeof(mdxaHeader_t) + offsets->offsets[
				iBoneIndex]);

			// for every child bone...
			for (int j = 0; j < skel->numChildren; j++)
			{
				// get the skel data struct for each child bone of the referenced bone
				const mdxaSkel_t* childSkel = reinterpret_cast<mdxaSkel_t*>((byte*)mod_a->mdxa + sizeof(mdxaHeader_t) + offsets->offsets
					[skel->
					children[j]]);
#endif

				// does it have the always on flag on?
				if (childSkel->flags & G2BONEFLAG_ALWAYSXFORM)
				{
					// yes, make sure it's in the list of bones to be transformed.
					CBL.boneUsedList[skel->children[j]] = 1;
				}
			}

			// now we need to ensure that the parents of this bone are actually active...
			//
			int iParentBone = skel->parent;
			while (iParentBone != -1)
			{
				if (CBL.boneUsedList[iParentBone]) // no need to go higher
					break;
				CBL.boneUsedList[iParentBone] = 1;
#ifndef DEDICATED
				skel = (mdxaSkel_t*)((byte*)mod_a->mdxa + sizeof(mdxaHeader_t) + offsets->offsets[iParentBone]);
#else
				skel = reinterpret_cast<mdxaSkel_t*>(reinterpret_cast<byte*>(mod_a->mdxa) + sizeof(mdxaHeader_t) + offsets->offsets[iParentBone]);
#endif
				iParentBone = skel->parent;
			}
		}
	}
	else
		// if we are turning off all descendants, then stop this recursion now
		if (offFlags & G2SURFACEFLAG_NODESCENDANTS)
		{
			return;
		}

	// now recursively call for the children
	for (i = 0; i < surfInfo->numChildren; i++)
	{
		CBL.surfaceNum = surfInfo->childIndexes[i];
		G2_ConstructUsedBoneList(CBL);
	}
#endif
}

// sort all the ghoul models in this list so if they go in reference order. This will ensure the bolt on's are attached to the right place
// on the previous model, since it ensures the model being attached to is built and rendered first.

// NOTE!! This assumes at least one model will NOT have a parent. If it does - we are screwed
static void G2_Sort_Models(CGhoul2Info_v& ghoul2, int* const modelList, int* const modelCount)
{
	int i = 0;

	*modelCount = 0;

	// first walk all the possible ghoul2 models, and stuff the out array with those with no parents
	for (i = 0; i < ghoul2.size(); i++)
	{
		// have a ghoul model here?
#ifdef SP_GAME
		if (ghoul2[i].mModelindex == -1 || !ghoul2[i].mValid)
		{
#else
		if (ghoul2[i].mModelindex == -1)
		{
			continue;
		}

		if (!ghoul2[i].mValid)
		{
#endif
			continue;
		}
		// are we attached to anything?
		if (ghoul2[i].mModelBoltLink == -1)
		{
			// no, insert us first
			modelList[(*modelCount)++] = i;
		}
	}

	int startPoint = 0;
	int endPoint = *modelCount;

	// now, using that list of parentless models, walk the descendant tree for each of them, inserting the descendents in the list
	while (startPoint != endPoint)
	{
		for (i = 0; i < ghoul2.size(); i++)
		{
			// have a ghoul model here?
#ifdef SP_GAME
			if (ghoul2[i].mModelindex == -1 || !ghoul2[i].mValid)
			{
#else
			if (ghoul2[i].mModelindex == -1)
			{
				continue;
			}

			if (!ghoul2[i].mValid)
			{
#endif
				continue;
			}

			// what does this model think it's attached to?
			if (ghoul2[i].mModelBoltLink != -1)
			{
				const int boltTo = ghoul2[i].mModelBoltLink >> MODEL_SHIFT & MODEL_AND;
				// is it any of the models we just added to the list?
				for (int j = startPoint; j < endPoint; j++)
				{
					// is this my parent model?
					if (boltTo == modelList[j])
					{
						// yes, insert into list and exit now
						modelList[(*modelCount)++] = i;
						break;
					}
				}
			}
		}
		// update start and end points
		startPoint = endPoint;
		endPoint = *modelCount;
	}
}

#ifndef SP_GAME
static void* G2_FindSurface_BC(const model_s* mod, const int index, const int lod)
{
	assert(mod);
	assert(mod->mdxm);

	// point at first lod list
#ifndef DEDICATED
	auto current = (byte*)((intptr_t)mod->mdxm + mod->mdxm->ofsLODs);
#else
	auto current = reinterpret_cast<byte*>(reinterpret_cast<intptr_t>(mod->mdxm) + mod->mdxm->ofsLODs);
#endif

	//walk the lods
	assert(lod >= 0 && lod < mod->mdxm->numLODs);
	for (int i = 0; i < lod; i++)
	{
#ifndef DEDICATED
		const mdxmLOD_t* lodData = (mdxmLOD_t*)current;
#else
		const mdxmLOD_t* lodData = reinterpret_cast<mdxmLOD_t*>(current);
#endif
		current += lodData->ofsEnd;
	}

	// avoid the lod pointer data structure
	current += sizeof(mdxmLOD_t);

#ifndef DEDICATED
	const mdxmLODSurfOffset_t* indexes = (mdxmLODSurfOffset_t*)current;
#else
	const mdxmLODSurfOffset_t* indexes = reinterpret_cast<mdxmLODSurfOffset_t*>(current);
#endif
	// we are now looking at the offset array
	assert(index >= 0 && index < mod->mdxm->numSurfaces);
	current += indexes->offsets[index];

	return current;
}

//#define G2EVALRENDER

// We've come across a surface that's designated as a bolt surface, process it and put it in the appropriate bolt place
static void G2_ProcessSurfaceBolt2(CBoneCache& boneCache, const mdxmSurface_t* surface, int boltNum, boltInfo_v& boltList, const surfaceInfo_t* surfInfo, const model_t* mod, mdxaBone_t& retMatrix)
{
	float pTri[3][3]{};
	int k = 0;

	// now there are two types of tag surface - model ones and procedural generated types - lets decide which one we have here.
	if (surfInfo && surfInfo->offFlags == G2SURFACEFLAG_GENERATED)
	{
		const int surfNumber = surfInfo->genPolySurfaceIndex & 0x0ffff;
		const int polyNumber = surfInfo->genPolySurfaceIndex >> 16 & 0x0ffff;

		// find original surface our original poly was in.
		const auto originalSurf = static_cast<mdxmSurface_t*>(G2_FindSurface_BC(mod, surfNumber, surfInfo->genLod));
#ifndef DEDICATED
		const mdxmTriangle_t* originalTriangleIndexes = (mdxmTriangle_t*)((byte*)originalSurf + originalSurf->
			ofsTriangles);
#else
		const mdxmTriangle_t* originalTriangleIndexes = reinterpret_cast<mdxmTriangle_t*>((byte*)originalSurf + originalSurf->
			ofsTriangles);
#endif

		// get the original polys indexes
		const int index0 = originalTriangleIndexes[polyNumber].indexes[0];
		const int index1 = originalTriangleIndexes[polyNumber].indexes[1];
		const int index2 = originalTriangleIndexes[polyNumber].indexes[2];

		// decide where the original verts are
#ifndef DEDICATED
		auto vert0 = (mdxmVertex_t*)((byte*)originalSurf + originalSurf->ofsVerts);
		vert0 += index0;

		auto vert1 = (mdxmVertex_t*)((byte*)originalSurf + originalSurf->ofsVerts);
		vert1 += index1;

		auto vert2 = (mdxmVertex_t*)((byte*)originalSurf + originalSurf->ofsVerts);
#else
		auto vert0 = reinterpret_cast<mdxmVertex_t*>(reinterpret_cast<byte*>(originalSurf) + originalSurf->ofsVerts);
		vert0 += index0;

		auto vert1 = reinterpret_cast<mdxmVertex_t*>(reinterpret_cast<byte*>(originalSurf) + originalSurf->ofsVerts);
		vert1 += index1;

		auto vert2 = reinterpret_cast<mdxmVertex_t*>(reinterpret_cast<byte*>(originalSurf) + originalSurf->ofsVerts);
#endif
		vert2 += index2;

		// clear out the triangle verts to be
		VectorClear(pTri[0]);
		VectorClear(pTri[1]);
		VectorClear(pTri[2]);
#ifndef DEDICATED
		auto piBoneReferences = (int*)((byte*)originalSurf + originalSurf->ofsBoneReferences);
#else
		auto piBoneReferences = reinterpret_cast<int*>(reinterpret_cast<byte*>(originalSurf) + originalSurf->ofsBoneReferences);
#endif

		//		mdxmWeight_t	*w;

		// now go and transform just the points we need from the surface that was hit originally
		//		w = vert0->weights;
		float fTotalWeight = 0.0f;
		int iNumWeights = G2_GetVertWeights(vert0);
		for (k = 0; k < iNumWeights; k++)
		{
			int iBoneIndex = G2_GetVertBoneIndex(vert0, k);
			const float fBoneWeight = G2_GetVertBoneWeight(vert0, k, fTotalWeight, iNumWeights);

#ifdef G2EVALRENDER
			const mdxaBone_t& bone = boneCache.EvalRender(piBoneReferences[iBoneIndex]);
#else
			const mdxaBone_t& bone = boneCache.Eval(piBoneReferences[iBoneIndex]);
#endif

			pTri[0][0] += fBoneWeight * (DotProduct(bone.matrix[0], vert0->vertCoords) + bone.matrix[0][3]);
			pTri[0][1] += fBoneWeight * (DotProduct(bone.matrix[1], vert0->vertCoords) + bone.matrix[1][3]);
			pTri[0][2] += fBoneWeight * (DotProduct(bone.matrix[2], vert0->vertCoords) + bone.matrix[2][3]);
		}

		//		w = vert1->weights;
		fTotalWeight = 0.0f;
		iNumWeights = G2_GetVertWeights(vert1);
		for (k = 0; k < iNumWeights; k++)
		{
			int iBoneIndex = G2_GetVertBoneIndex(vert1, k);
			const float fBoneWeight = G2_GetVertBoneWeight(vert1, k, fTotalWeight, iNumWeights);

#ifdef G2EVALRENDER
			const mdxaBone_t& bone = boneCache.EvalRender(piBoneReferences[iBoneIndex]);
#else
			const mdxaBone_t& bone = boneCache.Eval(piBoneReferences[iBoneIndex]);
#endif

			pTri[1][0] += fBoneWeight * (DotProduct(bone.matrix[0], vert1->vertCoords) + bone.matrix[0][3]);
			pTri[1][1] += fBoneWeight * (DotProduct(bone.matrix[1], vert1->vertCoords) + bone.matrix[1][3]);
			pTri[1][2] += fBoneWeight * (DotProduct(bone.matrix[2], vert1->vertCoords) + bone.matrix[2][3]);
		}

		//		w = vert2->weights;
		fTotalWeight = 0.0f;
		iNumWeights = G2_GetVertWeights(vert2);
		for (k = 0; k < iNumWeights; k++)
		{
			int iBoneIndex = G2_GetVertBoneIndex(vert2, k);
			const float fBoneWeight = G2_GetVertBoneWeight(vert2, k, fTotalWeight, iNumWeights);

#ifdef G2EVALRENDER
			const mdxaBone_t& bone = boneCache.EvalRender(piBoneReferences[iBoneIndex]);
#else
			const mdxaBone_t& bone = boneCache.Eval(piBoneReferences[iBoneIndex]);
#endif

			pTri[2][0] += fBoneWeight * (DotProduct(bone.matrix[0], vert2->vertCoords) + bone.matrix[0][3]);
			pTri[2][1] += fBoneWeight * (DotProduct(bone.matrix[1], vert2->vertCoords) + bone.matrix[1][3]);
			pTri[2][2] += fBoneWeight * (DotProduct(bone.matrix[2], vert2->vertCoords) + bone.matrix[2][3]);
		}

		vec3_t normal;
		vec3_t up{};
		vec3_t right;
		vec3_t vec0, vec1;
		// work out baryCentricK
		const float baryCentricK = 1.0 - (surfInfo->genBarycentricI + surfInfo->genBarycentricJ);

		// now we have the model transformed into model space, now generate an origin.
		retMatrix.matrix[0][3] = pTri[0][0] * surfInfo->genBarycentricI + pTri[1][0] * surfInfo->genBarycentricJ + pTri[
			2][0] * baryCentricK;
			retMatrix.matrix[1][3] = pTri[0][1] * surfInfo->genBarycentricI + pTri[1][1] * surfInfo->genBarycentricJ + pTri[
				2][1] * baryCentricK;
				retMatrix.matrix[2][3] = pTri[0][2] * surfInfo->genBarycentricI + pTri[1][2] * surfInfo->genBarycentricJ + pTri[
					2][2] * baryCentricK;

					// generate a normal to this new triangle
					VectorSubtract(pTri[0], pTri[1], vec0);
					VectorSubtract(pTri[2], pTri[1], vec1);

					CrossProduct(vec0, vec1, normal);
					VectorNormalize(normal);

					// forward vector
					retMatrix.matrix[0][0] = normal[0];
					retMatrix.matrix[1][0] = normal[1];
					retMatrix.matrix[2][0] = normal[2];

					// up will be towards point 0 of the original triangle.
					// so lets work it out. Vector is hit point - point 0
					up[0] = retMatrix.matrix[0][3] - pTri[0][0];
					up[1] = retMatrix.matrix[1][3] - pTri[0][1];
					up[2] = retMatrix.matrix[2][3] - pTri[0][2];

					// normalise it
					VectorNormalize(up);

					// that's the up vector
					retMatrix.matrix[0][1] = up[0];
					retMatrix.matrix[1][1] = up[1];
					retMatrix.matrix[2][1] = up[2];

					// right is always straight

					CrossProduct(normal, up, right);
					// that's the up vector
					retMatrix.matrix[0][2] = right[0];
					retMatrix.matrix[1][2] = right[1];
					retMatrix.matrix[2][2] = right[2];
	}
	// no, we are looking at a normal model tag
	else
	{
		int j = 0;
		matrix3_t sides;
		matrix3_t axes;
		// whip through and actually transform each vertex
#ifndef DEDICATED
		auto v = (mdxmVertex_t*)((byte*)surface + surface->ofsVerts);
		auto piBoneReferences = (int*)((byte*)surface + surface->ofsBoneReferences);
#else
		auto v = reinterpret_cast<mdxmVertex_t*>((byte*)surface + surface->ofsVerts);
		auto piBoneReferences = reinterpret_cast<int*>((byte*)surface + surface->ofsBoneReferences);
#endif
		for (j = 0; j < 3; j++)
		{
			// 			mdxmWeight_t	*w;

			VectorClear(pTri[j]);
			//			w = v->weights;

			const int iNumWeights = G2_GetVertWeights(v);

			float fTotalWeight = 0.0f;
			for (k = 0; k < iNumWeights; k++)
			{
				int iBoneIndex = G2_GetVertBoneIndex(v, k);
				const float fBoneWeight = G2_GetVertBoneWeight(v, k, fTotalWeight, iNumWeights);

#ifdef G2EVALRENDER
				const mdxaBone_t& bone = boneCache.EvalRender(piBoneReferences[iBoneIndex]);
#else
				const mdxaBone_t& bone = boneCache.Eval(piBoneReferences[iBoneIndex]);
#endif

				pTri[j][0] += fBoneWeight * (DotProduct(bone.matrix[0], v->vertCoords) + bone.matrix[0][3]);
				pTri[j][1] += fBoneWeight * (DotProduct(bone.matrix[1], v->vertCoords) + bone.matrix[1][3]);
				pTri[j][2] += fBoneWeight * (DotProduct(bone.matrix[2], v->vertCoords) + bone.matrix[2][3]);
			}

			v++; // = (mdxmVertex_t *)&v->weights[/*v->numWeights*/surface->maxVertBoneWeights];
		}

		// clear out used arrays
		memset(axes, 0, sizeof axes);
		memset(sides, 0, sizeof sides);

		// work out actual sides of the tag triangle
		for (j = 0; j < 3; j++)
		{
			sides[j][0] = pTri[(j + 1) % 3][0] - pTri[j][0];
			sides[j][1] = pTri[(j + 1) % 3][1] - pTri[j][1];
			sides[j][2] = pTri[(j + 1) % 3][2] - pTri[j][2];
		}

		// do math trig to work out what the matrix will be from this triangle's translated position
		VectorNormalize2(sides[iG2_TRISIDE_LONGEST], axes[0]);
		VectorNormalize2(sides[iG2_TRISIDE_SHORTEST], axes[1]);

		// project shortest side so that it is exactly 90 degrees to the longer side
		const float d = DotProduct(axes[0], axes[1]);
		VectorMA(axes[0], -d, axes[1], axes[0]);
		VectorNormalize2(axes[0], axes[0]);

		CrossProduct(sides[iG2_TRISIDE_LONGEST], sides[iG2_TRISIDE_SHORTEST], axes[2]);
		VectorNormalize2(axes[2], axes[2]);

		// set up location in world space of the origin point in out going matrix
		retMatrix.matrix[0][3] = pTri[MDX_TAG_ORIGIN][0];
		retMatrix.matrix[1][3] = pTri[MDX_TAG_ORIGIN][1];
		retMatrix.matrix[2][3] = pTri[MDX_TAG_ORIGIN][2];

		// copy axis to matrix - do some magic to orient minus Y to positive X and so on so bolt on stuff is oriented correctly
		retMatrix.matrix[0][0] = axes[1][0];
		retMatrix.matrix[0][1] = axes[0][0];
		retMatrix.matrix[0][2] = -axes[2][0];

		retMatrix.matrix[1][0] = axes[1][1];
		retMatrix.matrix[1][1] = axes[0][1];
		retMatrix.matrix[1][2] = -axes[2][1];

		retMatrix.matrix[2][0] = axes[1][2];
		retMatrix.matrix[2][1] = axes[0][2];
		retMatrix.matrix[2][2] = -axes[2][2];
	}
}

void G2_GetBoltMatrixLow(CGhoul2Info& ghoul2, const int boltNum, const vec3_t scale, mdxaBone_t& retMatrix)
{
	if (!ghoul2.mBoneCache)
	{
		retMatrix = identityMatrix;
		return;
	}
	assert(ghoul2.mBoneCache);
	CBoneCache& boneCache = *ghoul2.mBoneCache;
	assert(boneCache.mod);
	boltInfo_v& boltList = ghoul2.mBltlist;
#ifndef DEDICATED
	// a model bolted to this one can still point at a bolt index that this model no
	// longer has (seen right after a weapon switch + vid_restart: boltNum 9, size 1);
	// the assert does nothing in release builds, so check it like rd-rend2 does
	if (boltNum < 0 || boltNum >= static_cast<int>(boltList.size()))
	{
		retMatrix = identityMatrix;
		return;
	}
#endif

	// This was causing a client crash when rendering a model with no valid g2 bolts, such as Ragnos =]
	if (boltList.size() < 1)
	{
		retMatrix = identityMatrix;
		return;
	}

	// A model bolted to this one can point at a bolt index this model does not have. The assert does nothing in a
	// release build: the bolt was read past the list and the client crashed in the matrix multiply below. Seen with
	// the droids (Mark 1, Mark 2): they have no bolts, and the two pistol models the client hangs on them point at
	// bolts 0 and 1. Harmless while the list is empty (above); the first bolt added to the body made bolt 1 a read
	// past the end (crash log of 2026-12-19, a Mark 2 killed). Checked as code/rd-vanilla and rd-rend2 do. (2026-12-20)
	// A model bolted to this one can point at a bolt index this model does not have; the assert does nothing in a
	// release build and the bolt was read past the list (see codemp/rd-vanilla/tr_ghoul2.cpp, 2026-12-20)
	if (boltNum < 0 || boltNum >= static_cast<int>(boltList.size()))
	{
		retMatrix = identityMatrix;
		return;
	}
#if 0 //rwwFIXMEFIXME: Disable this before release!!!!!! I am just trying to find a crash bug.
	if (boltNum < 0 || boltNum >= boltList.size())
	{
		char fName[MAX_QPATH];
		char mName[MAX_QPATH];
		int bLink = ghoul2.mModelBoltLink;

		if (ghoul2.currentModel)
		{
			strcpy(mName, ghoul2.currentModel->name);
		}
		else
		{
			strcpy(mName, "NULL!");
		}

		if (ghoul2.mFileName && ghoul2.mFileName[0])
		{
			strcpy(fName, ghoul2.mFileName);
		}
		else
		{
			strcpy(fName, "None?!");
		}

		Com_Error(ERR_DROP, "Write down or save this error message, show it to Rich\nBad bolt index on model %s (filename %s), index %i boltlink %i\n", mName, fName, boltNum, bLink);
	}
#endif
	if (boltList[boltNum].boneNumber >= 0)
	{
#ifndef DEDICATED
		// the bone must exist in the skeleton this model uses right now (as code/rd-vanilla) (MD 2026-12-20: the client
		// crashed next to a killed Mark 1 / Mark 2 droid)
		if (boltList[boltNum].boneNumber >= boneCache.header->numBones)
		{
			retMatrix = identityMatrix;
			return;
		}
		const auto offsets = (mdxaSkelOffsets_t*)((byte*)boneCache.header + sizeof(mdxaHeader_t));
		const auto skel = (mdxaSkel_t*)((byte*)boneCache.header + sizeof(mdxaHeader_t) + offsets->offsets[boltList[
			boltNum]
			.boneNumber]);
		if (ghoul2.mFlags & GHOUL2_BOLTS_AS_DRAWN)
		{
			const mdxaBone_t drawn = boneCache.EvalDrawn(boltList[boltNum].boneNumber, G2_SmoothFactor(ghoul2, ghoul2.mBlist, boneCache.incomingTime));
			Multiply_3x4Matrix(&retMatrix, &drawn, &skel->BasePoseMat);
			return;
		}
		Multiply_3x4Matrix(&retMatrix, (mdxaBone_t*)&boneCache.EvalUnsmooth(boltList[boltNum].boneNumber),
			&skel->BasePoseMat);
#else
		const mdxaSkelOffsets_t* offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t));
		const auto skel = reinterpret_cast<mdxaSkel_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t) + offsets->offsets[boltList[
			boltNum]
			.boneNumber]);
		Multiply_3x4Matrix(&retMatrix, const_cast<mdxaBone_t*>(&boneCache.EvalUnsmooth(boltList[boltNum].boneNumber)),
			&skel->BasePoseMat);
#endif
	}
	else if (boltList[boltNum].surfaceNumber >= 0)
	{
		const surfaceInfo_t* surfInfo = nullptr;
		{
			for (surfaceInfo_t& t : ghoul2.mSlist)
			{
				if (t.surface == boltList[boltNum].surfaceNumber)
				{
					surfInfo = &t;
				}
			}
		}
		const mdxmSurface_t* surface = nullptr;
		if (!surfInfo)
		{
			surface = static_cast<mdxmSurface_t*>(G2_FindSurface_BC(boneCache.mod, boltList[boltNum].surfaceNumber, 0));
		}
		if (!surface && surfInfo && surfInfo->surface < 10000)
		{
			surface = static_cast<mdxmSurface_t*>(G2_FindSurface_BC(boneCache.mod, surfInfo->surface, 0));
		}
#ifndef DEDICATED
		// a model surface bolt needs a surface this model really has
		// (generated surfaces find their own original surface)
		if (!surface && !(surfInfo && surfInfo->offFlags == G2SURFACEFLAG_GENERATED))
		{
			retMatrix = identityMatrix;
			return;
		}
#endif
		G2_ProcessSurfaceBolt2(boneCache, surface, boltNum, boltList, surfInfo, boneCache.mod, retMatrix);
	}
	else
	{
		// we have a bolt without a bone or surface, not a huge problem but we ought to at least clear the bolt matrix
		retMatrix = identityMatrix;
	}
}
#endif

static void RootMatrix(CGhoul2Info_v& ghoul2, const int time, const vec3_t scale, mdxaBone_t& retMatrix)
{
	for (int i = 0; i < ghoul2.size(); i++)
	{
		if (ghoul2[i].mModelindex != -1 && ghoul2[i].mValid)
		{
			if (ghoul2[i].mFlags & GHOUL2_NEWORIGIN)
			{
				mdxaBone_t bolt;
				mdxaBone_t tempMatrix{};

				G2_ConstructGhoulSkeleton(ghoul2, time, false, scale);
				G2_GetBoltMatrixLow(ghoul2[i], ghoul2[i].mNewOrigin, scale, bolt);
				tempMatrix.matrix[0][0] = 1.0f;
				tempMatrix.matrix[0][1] = 0.0f;
				tempMatrix.matrix[0][2] = 0.0f;
				tempMatrix.matrix[0][3] = -bolt.matrix[0][3];
				tempMatrix.matrix[1][0] = 0.0f;
				tempMatrix.matrix[1][1] = 1.0f;
				tempMatrix.matrix[1][2] = 0.0f;
				tempMatrix.matrix[1][3] = -bolt.matrix[1][3];
				tempMatrix.matrix[2][0] = 0.0f;
				tempMatrix.matrix[2][1] = 0.0f;
				tempMatrix.matrix[2][2] = 1.0f;
				tempMatrix.matrix[2][3] = -bolt.matrix[2][3];
#ifdef SP_GAME
				Multiply_3x4Matrix(&retMatrix, &tempMatrix, &identityMatrix);
				return;
			}
		}
	}
	retMatrix = identityMatrix;
}

extern cvar_t* r_shadowRange;

static bool bInShadowRange(vec3_t location)
{
	const float c = DotProduct(tr.viewParms.ori.axis[0], tr.viewParms.ori.origin);
	const float dist = DotProduct(tr.viewParms.ori.axis[0], location) - c;

	return dist < r_shadowRange->value;
}

// Stencil shadows (cg_shadows 2) for this character: within r_shadowRange, and (r_shadowMaxCharacters, default 16,
// 0 = no limit) one of the characters nearest the camera. Every shadowed character costs a shadow volume per
// surface, built on the CPU: 50 fighting NPCs spent 7.5 ms a frame on them. The limit is worked out once a view.
static bool R_StencilShadowAllowed(const trRefEntity_t* ent)
{
	vec3_t org;
	VectorCopy(ent->e.origin, org);
	if (!bInShadowRange(org))
	{
		return false;
	}
	static cvar_t* maxChars = nullptr;
	if (!maxChars)
	{
		maxChars = ri.Cvar_Get("r_shadowMaxCharacters", "16", CVAR_ARCHIVE_ND);
	}
	const int maxN = maxChars->integer;
	if (maxN <= 0)
	{
		return true;
	}
	static int lastView = -1;
	static float limitSq = 0.0f;
	if (lastView != tr.viewCount)
	{
		lastView = tr.viewCount;
		static std::vector<float> d;
		d.clear();
		for (int i = 0; i < tr.refdef.num_entities; i++)
		{
			const trRefEntity_t* e = &tr.refdef.entities[i];
			if (e->e.reType == RT_MODEL && e->e.ghoul2 && !(e->e.renderfx & RF_THIRD_PERSON))
			{
				d.push_back(DistanceSquared(e->e.origin, tr.viewParms.ori.origin));
			}
		}
		if (static_cast<int>(d.size()) <= maxN)
		{
			limitSq = 1e30f;
		}
		else
		{
			std::nth_element(d.begin(), d.begin() + (maxN - 1), d.end());
			limitSq = d[static_cast<size_t>(maxN) - 1];
		}
	}
	return DistanceSquared(ent->e.origin, tr.viewParms.ori.origin) <= limitSq;
}

static void R_HolsteredSaber(const trRefEntity_t* ent, CGhoul2Info_v& ghoul2, int index, const trRefdef_t* rd);

/*
==============
R_AddGHOULSurfaces
==============
*/
void R_AddGhoulSurfaces(trRefEntity_t* ent)
{
	shader_t* cust_shader = nullptr;
#ifdef _G2_GORE
#endif
	int i = 0, whichLod = 0;
	skin_t* skin = nullptr;
	int modelCount = 0;
	mdxaBone_t rootMatrix;

	// if we don't want ghoul2 models, then return
	if (r_noGhoul2->integer)
	{
		return;
	}

	assert(ent->e.ghoul2); //entity is foo if it has a glm model handle but no ghoul2 pointer!
	CGhoul2Info_v& ghoul2 = *((CGhoul2Info_v*)ent->e.ghoul2);

	if (!G2_SetupModelPointers(ghoul2))
	{
		return;
	}

	const int currentTime = G2API_GetTime(tr.refdef.time);

	// cull the entire model if merged bounding box of both frames
	// is outside the view frustum.
	const int cull = R_GCullModel(ent);
	if (cull == CULL_OUT)
	{
		return;
	}
	HackadelicOnClient = true;
	// are any of these models setting a new origin?
	RootMatrix(ghoul2, currentTime, ent->e.modelScale, rootMatrix);

	// don't add third_person objects if not in a portal
	auto personalModel = static_cast<qboolean>(ent->e.renderfx & RF_THIRD_PERSON && !tr.viewParms.isPortal);

	int modelList[32]{};
	assert(ghoul2.size() <= 31);
	modelList[31] = 548;

	// set up lighting now that we know we aren't culled
	if (!personalModel || r_shadows->integer > 1)
	{
		R_SetupEntityLighting(&tr.refdef, ent);
	}

	// see if we are in a fog volume
	int fogNum = R_GComputeFogNum(ent);

	// sort the ghoul 2 models so bolt ons get bolted to the right model
	G2_Sort_Models(ghoul2, modelList, &modelCount);
	assert(modelList[31] == 548);

#ifdef _G2_GORE
	if (goreShader == -1)
	{
		goreShader = RE_RegisterShader("gfx/damage/burnmark1");
	}
#endif

	// construct a world matrix for this entity
	G2_GenerateWorldMatrix(ent->e.angles, ent->e.origin);

	// walk each possible model for this entity and try rendering it out
	for (int j = 0; j < modelCount; j++)
	{
		i = modelList[j];
		if (ghoul2[i].mValid && !(ghoul2[i].mFlags & GHOUL2_NOMODEL) && !(ghoul2[i].mFlags & GHOUL2_NORENDER))
		{
			shader_t* gore_shader = nullptr;
			//
			// figure out whether we should be using a custom shader for this model
			//
			skin = nullptr;
			if (ent->e.customShader)
			{
				cust_shader = R_GetShaderByHandle(ent->e.customShader);
			}
			else
			{
				cust_shader = nullptr;
				// figure out the custom skin thing
				if (ent->e.customSkin)
				{
					skin = R_GetSkinByHandle(ent->e.customSkin);
				}
				else if (ghoul2[i].mSkin > 0 && ghoul2[i].mSkin < tr.numSkins)
				{
					skin = R_GetSkinByHandle(ghoul2[i].mSkin);
				}
			}

			if (j && ghoul2[i].mModelBoltLink != -1)
			{
				const int boltMod = ghoul2[i].mModelBoltLink >> MODEL_SHIFT & MODEL_AND;
				const int boltNum = ghoul2[i].mModelBoltLink >> BOLT_SHIFT & BOLT_AND;
				mdxaBone_t bolt;
				G2_GetBoltMatrixLow(ghoul2[boltMod], boltNum, ent->e.modelScale, bolt);
				G2_TransformGhoulBones(ghoul2[i].mBlist, bolt, ghoul2[i], currentTime);
				R_HolsteredSaber(ent, ghoul2, i, &tr.refdef);
			}
			else
			{
				G2_TransformGhoulBones(ghoul2[i].mBlist, rootMatrix, ghoul2[i], currentTime);
				// saber slice: place the cuts (sent in bone space) on the skeleton we draw this frame
				if (i == 0 && ghoul2[0].mBoneCache && ghoul2[0].aHeader)
				{
					R_SliceResolvePlanes(ent->e, *ghoul2[0].mBoneCache, ghoul2[0].aHeader);
				}
			}
			if (ent->e.renderfx & RF_G2MINLOD)
			{
				whichLod = G2_ComputeLOD(ent, ghoul2[i].currentModel, 10);
			}
			else
			{
				whichLod = G2_ComputeLOD(ent, ghoul2[i].currentModel, ghoul2[i].mLodBias);
			}
			G2_FindOverrideSurface(-1, ghoul2[i].mSlist); //reset the quick surface override lookup;
#ifdef _G2_GORE
			CGoreSet* gore = nullptr;
			if (ghoul2[i].mGoreSetTag)
			{
				gore = FindGoreSet(ghoul2[i].mGoreSetTag);
				if (!gore) // my gore is gone, so remove it
				{
					ghoul2[i].mGoreSetTag = 0;
				}
			}

			CRenderSurface RS(ghoul2[i].mSurfaceRoot, ghoul2[i].mSlist, cust_shader, fogNum, personalModel,
				ghoul2[i].mBoneCache, ent->e.renderfx, skin, ghoul2[i].currentModel, whichLod,
				ghoul2[i].mBltlist, gore_shader, gore);
#else
			CRenderSurface RS(ghoul2[i].mSurfaceRoot, ghoul2[i].mSlist, cust_shader, fogNum, personalModel, ghoul2[i].mBoneCache, ent->e.renderfx, skin, ghoul2[i].currentModel, whichLod, ghoul2[i].mBltlist);
#endif
			if (!personalModel && !R_StencilShadowAllowed(ent))
			{
				RS.renderfx |= RF_NOSHADOW;
			}
			RenderSurfaces(RS);
		}
	}
	HackadelicOnClient = false;
}
#else
				//				Inverse_Matrix(&bolt, &tempMatrix);
#ifndef DEDICATED
				Multiply_3x4Matrix(&retMatrix, &tempMatrix, (mdxaBone_t*)&identityMatrix);
				return;
			}
		}
	}
	retMatrix = identityMatrix;
}

extern cvar_t* r_shadowRange;

static bool bInShadowRange(vec3_t location)
{
	const float c = DotProduct(tr.viewParms.ori.axis[0], tr.viewParms.ori.origin);
	const float dist = DotProduct(tr.viewParms.ori.axis[0], location) - c;

	//	return (dist < tr.distanceCull/1.5f);
	return dist < r_shadowRange->value;
}

// Stencil shadows (cg_shadows 2) for this character: within r_shadowRange, and (r_shadowMaxCharacters, default 16,
// 0 = no limit) one of the characters nearest the camera. Every shadowed character costs a shadow volume per
// surface, built on the CPU: 50 fighting NPCs spent 7.5 ms a frame on them. The limit is worked out once a view.
static bool R_StencilShadowAllowed(const trRefEntity_t* ent)
{
	vec3_t org;
	VectorCopy(ent->e.origin, org);
	if (!bInShadowRange(org))
	{
		return false;
	}
	static cvar_t* maxChars = nullptr;
	if (!maxChars)
	{
		maxChars = ri.Cvar_Get("r_shadowMaxCharacters", "16", CVAR_ARCHIVE_ND, "Characters nearest the camera that cast stencil shadows (cg_shadows 2); 0 = all");
	}
	const int maxN = maxChars->integer;
	if (maxN <= 0)
	{
		return true;
	}
	static int lastView = -1;
	static float limitSq = 0.0f;
	if (lastView != tr.viewCount)
	{
		lastView = tr.viewCount;
		static std::vector<float> d;
		d.clear();
		for (int i = 0; i < tr.refdef.num_entities; i++)
		{
			const trRefEntity_t* e = &tr.refdef.entities[i];
			if (e->e.reType == RT_MODEL && e->e.ghoul2 && !(e->e.renderfx & RF_THIRD_PERSON))
			{
				d.push_back(DistanceSquared(e->e.origin, tr.viewParms.ori.origin));
			}
		}
		if (static_cast<int>(d.size()) <= maxN)
		{
			limitSq = 1e30f;
		}
		else
		{
			std::nth_element(d.begin(), d.begin() + (maxN - 1), d.end());
			limitSq = d[static_cast<size_t>(maxN) - 1];
		}
	}
	return DistanceSquared(ent->e.origin, tr.viewParms.ori.origin) <= limitSq;
}

static void R_HolsteredSaber(const trRefEntity_t* ent, CGhoul2Info_v& ghoul2, int index, const trRefdef_t* rd);

/*
==============
R_AddGHOULSurfaces
==============
*/
void R_AddGhoulSurfaces(trRefEntity_t* ent)
{
#ifdef G2_PERFORMANCE_ANALYSIS
	G2PerformanceTimer_R_AddGHOULSurfaces.Start();
#endif
	shader_t* cust_shader = nullptr;
#ifdef _G2_GORE
#endif
	int i = 0, whichLod = 0;
	skin_t* skin = nullptr;
	int modelCount = 0;
	mdxaBone_t rootMatrix;
	CGhoul2Info_v& ghoul2 = *static_cast<CGhoul2Info_v*>(ent->e.ghoul2);

	if (!ghoul2.IsValid())
	{
		return;
	}
	// if we don't want server ghoul2 models and this is one, or we just don't want ghoul2 models at all, then return
	if (r_noServerGhoul2->integer)
	{
		return;
	}
	if (!G2_SetupModelPointers(ghoul2))
	{
		return;
	}

	const int currentTime = G2API_GetTime(tr.refdef.time);

	// cull the entire model if merged bounding box of both frames
	// is outside the view frustum.
	const int cull = R_GCullModel(ent);
	if (cull == CULL_OUT)
	{
		return;
	}
	HackadelicOnClient = true;
	// are any of these models setting a new origin?
	RootMatrix(ghoul2, currentTime, ent->e.modelScale, rootMatrix);

	// don't add third_person objects if not in a portal
	auto personalModel = static_cast<qboolean>(ent->e.renderfx & RF_THIRD_PERSON && !tr.viewParms.isPortal);

	int modelList[256]{};
	assert(ghoul2.size() <= 255);
	modelList[255] = 548;

	// set up lighting now that we know we aren't culled
	if (!personalModel || r_shadows->integer > 1)
	{
		R_SetupEntityLighting(&tr.refdef, ent);
	}

	// see if we are in a fog volume
	int fogNum = R_GComputeFogNum(ent);

	// order sort the ghoul 2 models so bolt ons get bolted to the right model
	G2_Sort_Models(ghoul2, modelList, &modelCount);
	assert(modelList[255] == 548);

#ifdef _G2_GORE
	if (goreShader == -1)
	{
		goreShader = RE_RegisterShader("gfx/damage/burnmark1");
	}
#endif

	// construct a world matrix for this entity
	G2_GenerateWorldMatrix(ent->e.angles, ent->e.origin);

	// walk each possible model for this entity and try rendering it out
	for (int j = 0; j < modelCount; j++)
	{
		i = modelList[j];
		if (ghoul2[i].mValid && !(ghoul2[i].mFlags & GHOUL2_NOMODEL) && !(ghoul2[i].mFlags & GHOUL2_NORENDER))
		{
			shader_t* gore_shader = nullptr;
			//
			// figure out whether we should be using a custom shader for this model
			//
			skin = nullptr;
			if (ent->e.customShader)
			{
				cust_shader = R_GetShaderByHandle(ent->e.customShader);
			}
			else
			{
				cust_shader = nullptr;
				// figure out the custom skin thing
				if (ghoul2[i].mCustomSkin)
				{
					skin = R_GetSkinByHandle(ghoul2[i].mCustomSkin);
				}
				else if (ent->e.customSkin)
				{
					skin = R_GetSkinByHandle(ent->e.customSkin);
				}
				else if (ghoul2[i].mSkin > 0 && ghoul2[i].mSkin < tr.numSkins)
				{
					skin = R_GetSkinByHandle(ghoul2[i].mSkin);
				}
			}

			if (j && ghoul2[i].mModelBoltLink != -1)
			{
				const int boltMod = ghoul2[i].mModelBoltLink >> MODEL_SHIFT & MODEL_AND;
				const int boltNum = ghoul2[i].mModelBoltLink >> BOLT_SHIFT & BOLT_AND;
				mdxaBone_t bolt;
				G2_GetBoltMatrixLow(ghoul2[boltMod], boltNum, ent->e.modelScale, bolt);
				G2_TransformGhoulBones(ghoul2[i].mBlist, bolt, ghoul2[i], currentTime);
				R_HolsteredSaber(ent, ghoul2, i, &tr.refdef);
			}
			else
			{
				G2_TransformGhoulBones(ghoul2[i].mBlist, rootMatrix, ghoul2[i], currentTime);
				// saber slice: place the cuts (sent in bone space) on the skeleton we draw this frame
				if (i == 0 && ghoul2[0].mBoneCache && ghoul2[0].aHeader)
				{
					R_SliceResolvePlanes(ent->e, *ghoul2[0].mBoneCache, ghoul2[0].aHeader);
				}
			}
			whichLod = G2_ComputeLOD(ent, ghoul2[i].currentModel, ghoul2[i].mLodBias);
			G2_FindOverrideSurface(-1, ghoul2[i].mSlist); //reset the quick surface override lookup;

#ifdef _G2_GORE
			CGoreSet* gore = nullptr;
			if (ghoul2[i].mGoreSetTag)
			{
				gore = FindGoreSet(ghoul2[i].mGoreSetTag);
				if (!gore) // my gore is gone, so remove it
				{
					ghoul2[i].mGoreSetTag = 0;
				}
			}

			CRenderSurface RS(ghoul2[i].mSurfaceRoot, ghoul2[i].mSlist, cust_shader, fogNum, personalModel,
				ghoul2[i].mBoneCache, ent->e.renderfx, skin, (model_t*)ghoul2[i].currentModel, whichLod,
				ghoul2[i].mBltlist, gore_shader, gore);
#else
			CRenderSurface RS(ghoul2[i].mSurfaceRoot, ghoul2[i].mSlist, cust_shader, fogNum, personalModel, ghoul2[i].mBoneCache, ent->e.renderfx, skin, (model_t*)ghoul2[i].currentModel, whichLod, ghoul2[i].mBltlist);
#endif
			if (!personalModel && !R_StencilShadowAllowed(ent))
			{
				RS.renderfx |= RF_NOSHADOW;
			}
			RenderSurfaces(RS);
		}
	}
	HackadelicOnClient = false;

#ifdef G2_PERFORMANCE_ANALYSIS
	G2Time_R_AddGHOULSurfaces += G2PerformanceTimer_R_AddGHOULSurfaces.End();
#endif
}
#else
				Multiply_3x4Matrix(&retMatrix, &tempMatrix, const_cast<mdxaBone_t*>(&identityMatrix));
				return;
			}
		}
	}
	retMatrix = identityMatrix;
}

#if 0
extern cvar_t* r_shadowRange;
static inline bool bInShadowRange(vec3_t location)
{
	const float c = DotProduct(tr.viewParms.ori->axis[0], tr.viewParms.ori->origin);
	const float dist = DotProduct(tr.viewParms.ori->axis[0], location) - c;

	//	return (dist < tr.distanceCull/1.5f);
	return (dist < r_shadowRange->value);
}
#endif

/*
==============
R_AddGHOULSurfaces
==============
*/
void R_AddGhoulSurfaces(trRefEntity_t* ent)
{}
#endif

#ifdef _G2_LISTEN_SERVER_OPT
qboolean G2API_OverrideServerWithClientData(CGhoul2Info_v& ghoul2, int modelIndex);
#endif
#endif

bool G2_NeedsRecalc(CGhoul2Info* ghlInfo, const int frameNum)
{
	G2_SetupModelPointers(ghlInfo);
	// not sure if I still need this test, probably
	if (ghlInfo->mSkelFrameNum != frameNum ||
		!ghlInfo->mBoneCache ||
		ghlInfo->mBoneCache->mod != ghlInfo->currentModel)
	{
#ifndef SP_GAME
#ifdef _G2_LISTEN_SERVER_OPT
		if (ghlInfo->entityNum != ENTITYNUM_NONE &&
			G2API_OverrideServerWithClientData(ghlInfo, 0))
		{ //if we can manage this, then we don't have to reconstruct
			return false;
		}
#endif
#endif
		ghlInfo->mSkelFrameNum = frameNum;
		return true;
	}
	return false;
}

#ifdef SP_GAME
/*
==============
Mesh cloth glue (see tr_meshcloth.h)
==============
*/
void R_MeshClothLoadConfig()
{
	char* buf = nullptr;
	const long len = ri.FS_ReadFile("ext_data/meshcloth.dat", reinterpret_cast<void**>(&buf));
	if (len > 0 && buf)
	{
		const int n = MC_LoadConfig(buf);
		ri.Printf(PRINT_ALL, "Mesh cloth: %d surface(s) from ext_data/meshcloth.dat\n", n);
		ri.FS_FreeFile(buf);
	}
	else
	{
		MC_LoadConfig("");
	}
}

static void RB_MeshClothFoldsClear();	// SJE r_meshClothFolds

void R_MeshClothShutdown()
{
	MC_Clear();
	RB_MeshClothFoldsClear();	// SJE r_meshClothFolds: its per-surface data go with the models
	MC_WindZonesClear();	// SJE r_meshClothFans: the zones belong to a map (the cgame sends them again)
}

// Body capsules the cloth collides with, from _humanoid bone names.
static const char* const mcColliderBones[][2] = {
	{ "pelvis", "thoracic" },{ "thoracic", "cervical" },{ "cervical", "cranium" },
	{ "lfemurYZ", "ltibia" },{ "ltibia", "ltalus" },{ "rfemurYZ", "rtibia" },{ "rtibia", "rtalus" },
	{ "lhumerus", "lradius" },{ "lradius", "lhand" },{ "rhumerus", "rradius" },{ "rradius", "rhand" },
	{ "lclavical", "lhumerus" },{ "rclavical", "rhumerus" }	// shoulders (hard 2: grid-simulated cloth only)
};
static const float mcColliderRadius[] = { 6.0f, 4.5f, 3.8f, 5.0f, 3.8f, 5.0f, 3.8f, 2.5f, 2.2f, 2.5f, 2.2f, 4.2f, 4.2f };
static const int MC_NUM_COLLIDERS = sizeof(mcColliderRadius) / sizeof(mcColliderRadius[0]);
static const int MC_MAX_LYING_BODIES = 2;	// DH r_meshClothLying: dead bodies whose shapes one character's cloth feels
static const int MC_MAX_LYING = MC_MAX_LYING_BODIES * MC_NUM_COLLIDERS;

struct mcBoneLookup_t
{
	const mdxaHeader_t* header;
	int idx[MC_NUM_COLLIDERS][2];
	int fing[2][12];	// SJE r_meshClothFist: the bones of each hand past its wrist (its fingers), left / right
	int numFing[2];
};

static const mdxaSkel_t* MC_Skel(const mdxaHeader_t* h, const int i)
{
	const auto offsets = reinterpret_cast<const mdxaSkelOffsets_t*>(reinterpret_cast<const byte*>(h) + sizeof(mdxaHeader_t));
	return reinterpret_cast<const mdxaSkel_t*>(reinterpret_cast<const byte*>(h) + sizeof(mdxaHeader_t) + offsets->offsets[i]);
}

static const mcBoneLookup_t* MC_Lookup(const mdxaHeader_t* h)
{
	static mcBoneLookup_t cache[8];
	static int next = 0;
	for (auto& c : cache)
	{
		if (c.header == h) return &c;
	}
	mcBoneLookup_t& c = cache[next];
	next = (next + 1) % 8;
	c.header = h;
	for (int k = 0; k < MC_NUM_COLLIDERS; k++)
	{
		for (int e = 0; e < 2; e++)
		{
			c.idx[k][e] = -1;
			for (int i = 0; i < h->numBones; i++)
			{
				if (!Q_stricmp(MC_Skel(h, i)->name, mcColliderBones[k][e]))
				{
					c.idx[k][e] = i;
					break;
				}
			}
		}
	}
	// SJE r_meshClothFist: the bones of each hand past its wrist (finger joints, whatever they are called): bones
	// below the forearm bone in the skeleton - the fingers hang on the forearm bone or on the hand bone, by skeleton -
	// whose bind place lies beyond the wrist along the forearm
	for (int hs = 0; hs < 2; hs++)
	{
		c.numFing[hs] = 0;
		const int fb = c.idx[hs ? 10 : 8][0], hb = c.idx[hs ? 10 : 8][1];
		if (fb < 0 || hb < 0) continue;
		const mdxaBone_t& fm = MC_Skel(h, fb)->BasePoseMat;
		const mdxaBone_t& hm = MC_Skel(h, hb)->BasePoseMat;
		vec3_t along = { hm.matrix[0][3] - fm.matrix[0][3], hm.matrix[1][3] - fm.matrix[1][3], hm.matrix[2][3] - fm.matrix[2][3] };
		if (VectorNormalize(along) < 0.5f) continue;
		for (int i = 0; i < h->numBones && c.numFing[hs] < 12; i++)
		{
			if (i == fb || i == hb) continue;
			int p = MC_Skel(h, i)->parent;
			for (int up = 0; up < 6 && p >= 0 && p < h->numBones && p != fb; up++) p = MC_Skel(h, p)->parent;
			if (p != fb) continue;
			const mdxaBone_t& bm = MC_Skel(h, i)->BasePoseMat;
			const vec3_t d = { bm.matrix[0][3] - hm.matrix[0][3], bm.matrix[1][3] - hm.matrix[1][3], bm.matrix[2][3] - hm.matrix[2][3] };
			if (DotProduct(d, along) > 0.5f) c.fing[hs][c.numFing[hs]++] = i;
		}
	}
	return &c;
}

// r_meshClothBodyFit: which bones get a fitted body shape (torso, hips, legs, neck and head). Main thread.
static const std::vector<int>& MC_BoneClass(const mdxaHeader_t* h)
{
	static std::unordered_map<const mdxaHeader_t*, std::vector<int>> cache;
	const auto it = cache.find(h);
	if (it != cache.end())
	{
		return it->second;
	}
	static const char* const fitBones[] = { "pelvis", "lower_lumbar", "upper_lumbar", "thoracic", "cervical", "cranium",
		"lfemurYZ", "lfemurX", "ltibia", "ltalus", "rfemurYZ", "rfemurX", "rtibia", "rtalus" };
	std::vector<int> cls(h->numBones, -1);
	for (int i = 0; i < h->numBones; i++)
	{
		for (const char* n : fitBones)
		{
			if (!Q_stricmp(MC_Skel(h, i)->name, n))
			{
				cls[i] = 0;
			}
		}
		// SJE r_meshClothShoulders: the shoulder bones (class 1: no fitted shape; what they carry - a shoulder
		// plate - is kept under the drawn cloth)
		for (const char* n : { "lclavical", "rclavical", "lhumerus", "rhumerus" })
		{
			if (!Q_stricmp(MC_Skel(h, i)->name, n))
			{
				cls[i] = 1;
			}
		}
	}
	return cache.emplace(h, std::move(cls)).first->second;
}

static const float (*MC_BoneFn(void* ctx, const int boneIndex))[4]
{
	return static_cast<CBoneCache*>(ctx)->EvalRender(boneIndex).matrix;
}

// saber hilt colliders (r_meshClothHilt, r_meshClothHiltLen / HiltBack / HiltRadius), set up by MC_SolverParams
static cvar_t* mc_hilt = nullptr;
static cvar_t* mc_hiltLen = nullptr;
static cvar_t* mc_hiltBack = nullptr;
static cvar_t* mc_hiltRadius = nullptr;
static cvar_t* mc_fist = nullptr;	// SJE r_meshClothFist
static cvar_t* mc_subdivMean = nullptr;	// SJE r_meshClothSubdivMean (see MC_EdgePoint)
static cvar_t* mc_twoSide = nullptr;	// SJE r_meshClothTwoSide (see RB_SurfaceGhoul)
static const float MC_TWOSIDE_EDGE = 0.2f;	// ... the normal turns round over this much of facing away (cosine)

// saber hilt collider: the hand bolt tag (*r_hand, *l_hand) is skinned like the engine skins it
// for bolts; the hilt lies along the blade direction (the bolt's minus Y = the tag triangle's
// longest side) and reaches a little behind the fist and well in front of it
static bool MC_HiltCapsule(const mdxmSurface_t* clothSurf, CBoneCache* bones, const char* tag,
	const trRefEntity_t* ent, const vec3_t axis[3], mcCapsule_t& cap)
{
	const mdxmHeader_t* h = reinterpret_cast<const mdxmHeader_t*>(reinterpret_cast<const byte*>(clothSurf) + clothSurf->ofsHeader);
	const mdxmHierarchyOffsets_t* ho = reinterpret_cast<const mdxmHierarchyOffsets_t*>(reinterpret_cast<const byte*>(h) + sizeof(mdxmHeader_t));
	int ti = -1;
	for (int i = 0; i < h->numSurfaces && ti < 0; i++)
	{
		const mdxmSurfHierarchy_t* sh = reinterpret_cast<const mdxmSurfHierarchy_t*>(reinterpret_cast<const byte*>(ho) + ho->offsets[i]);
		if (!Q_stricmp(sh->name, tag)) ti = i;
	}
	if (ti < 0) return false;
	const mdxmSurface_t* ts = nullptr;
	const byte* lod = reinterpret_cast<const byte*>(h) + h->ofsLODs;
	for (int l = 0; l < h->numLODs && !ts; l++)
	{
		const mdxmLODSurfOffset_t* lo = reinterpret_cast<const mdxmLODSurfOffset_t*>(lod + sizeof(mdxmLOD_t));
		if (reinterpret_cast<const byte*>(lo) + lo->offsets[clothSurf->thisSurfaceIndex] == reinterpret_cast<const byte*>(clothSurf))
			ts = reinterpret_cast<const mdxmSurface_t*>(reinterpret_cast<const byte*>(lo) + lo->offsets[ti]);
		lod += reinterpret_cast<const mdxmLOD_t*>(lod)->ofsEnd;
	}
	if (!ts || ts->numVerts < 3) return false;
	const int* refs = reinterpret_cast<const int*>(reinterpret_cast<const byte*>(ts) + ts->ofsBoneReferences);
	const mdxmVertex_t* v = reinterpret_cast<const mdxmVertex_t*>(reinterpret_cast<const byte*>(ts) + ts->ofsVerts);
	vec3_t p[3];
	for (int j = 0; j < 3; j++, v++)
	{
		VectorClear(p[j]);
		const int nw = G2_GetVertWeights(v);
		float tot = 0.0f;
		for (int k = 0; k < nw; k++)
		{
			const int bi = refs[G2_GetVertBoneIndex(v, k)];
			const float w = G2_GetVertBoneWeight(v, k, tot, nw);
			const float (*m)[4] = MC_BoneFn(bones, bi);
			for (int r = 0; r < 3; r++) p[j][r] += w * (DotProduct(m[r], v->vertCoords) + m[r][3]);
		}
	}
	vec3_t sides[3];
	for (int j = 0; j < 3; j++) VectorSubtract(p[(j + 1) % 3], p[j], sides[j]);
	vec3_t dir;
	VectorCopy(sides[iG2_TRISIDE_LONGEST], dir);
	if (VectorNormalize(dir) < 1e-4f) return false;
	VectorScale(dir, -1.0f, dir);	// blade direction
	vec3_t la, lb;
	VectorMA(p[MDX_TAG_ORIGIN], -(mc_hiltBack ? mc_hiltBack->value : 4.0f), dir, la);
	VectorMA(p[MDX_TAG_ORIGIN], mc_hiltLen ? mc_hiltLen->value : 9.0f, dir, lb);
	for (int r = 0; r < 3; r++)
	{
		cap.a[r] = ent->e.origin[r] + axis[0][r] * la[0] + axis[1][r] * la[1] + axis[2][r] * la[2];
		cap.b[r] = ent->e.origin[r] + axis[0][r] * lb[0] + axis[1][r] * lb[1] + axis[2][r] * lb[2];
	}
	cap.r = mc_hiltRadius && mc_hiltRadius->value > 0.1f ? mc_hiltRadius->value : 1.6f;
	cap.hard = 4;	// a held thing: cloth is never modelled round it
	return true;
}

// The view cloth is prepared for: the back end's (RB_DrawSurfs), or with r_smp the front end's
// (R_G2SmpPrepareDrawSurfs sets these to tr.refdef / tr.viewParms while it runs).
static const trRefdef_t* s_mcRefdef = &backEnd.refdef;
static const viewParms_t* s_mcView = &backEnd.viewParms;

// MC_Blast (meshcloth_blast): is the line between an explosion and a character's cloth clear of walls?
// A blast centre inside a wall (impact points sit on surfaces) counts as clear.
bool R_MeshClothVisible(const float from[3], const float to[3])
{
	if (!tr.world)
	{
		return true;
	}
	trace_t trc;
	ri.SV_Trace(&trc, from, nullptr, nullptr, to, ENTITYNUM_NONE, CONTENTS_SOLID, G2_NOCOLLIDE, 0);
	return trc.startsolid || trc.fraction >= 0.99f;
}

// R_IsOutside on a map without inside / outside weather brushes (tr_WorldEffects.cpp): open sky straight above the
// point - nothing solid up to the sky, or the sky surface itself. The same test as MP's game (bg_weather.c
// BG_WeatherPointOutside), with the server's world and its solid entities (a roof can be a func_static).
// A map without any sky surface (hoth3, t3_stamp): all of it outside, as before (MC_SkyAboveCached).
bool R_WeatherSkyAbove(const vec3_t pos)
{
	if (!tr.world)
	{
		return false;
	}
	return MC_SkyAboveCached(pos, tr.world, ri.Milliseconds(), [](const float* p)
		{
			const vec3_t start = { p[0], p[1], p[2] };
			const vec3_t end = { p[0], p[1], p[2] + 16384.0f };
			trace_t trc;
			ri.SV_Trace(&trc, start, nullptr, nullptr, end, ENTITYNUM_NONE, CONTENTS_SOLID, G2_NOCOLLIDE, 0);
			if (trc.startsolid || trc.allsolid)
			{
				return false;
			}
			return trc.fraction >= 1.0f || (trc.surfaceFlags & SURF_SKY) != 0;
		}, []()
			{
				for (int i = 0; i < tr.world->numShaders; i++)
				{
					if (tr.world->shaders[i].surfaceFlags & SURF_SKY)
					{
						return true;
					}
				}
				return false;
			});
}

// r_meshClothWeatherWind: the map's weather wind (wind zones, constant wind - weather files, r_we) blows
// the cloth too, outside only. 1 = as the weather says, other values scale it, 0 = off.
bool R_GetWindVector(vec3_t windVector, vec3_t atpoint);
bool R_GetWindSpeed(float& windSpeed, vec3_t atpoint);
bool R_IsOutside(vec3_t pos);
bool R_IsInsideMarked(vec3_t pos);

bool R_IsWetWeather();

// the water surface above a character standing in water: found in 12-unit steps up from its feet
static bool MC_WaterHeight(const vec3_t origin, float* z)
{
	vec3_t p;
	VectorCopy(origin, p);
	p[2] -= 16.0f;	// near the feet (the origin is at the hips)
	if (!(ri.CM_PointContents(p, 0) & (CONTENTS_WATER | CONTENTS_SLIME)))
	{
		return false;
	}
	for (int i = 0; i < 8; i++)
	{
		p[2] += 12.0f;
		if (!(ri.CM_PointContents(p, 0) & (CONTENTS_WATER | CONTENTS_SLIME)))
		{
			*z = p[2] - 6.0f;
			return true;
		}
	}
	*z = p[2];
	return true;
}

// Mesh cloth solver settings, main thread (2026-10-27, from the meshcloth author's newer branch):
//  r_meshClothXPBD      1 = XPBD solver (stiffness no longer changes with r_meshClothIter; 'stretch' works), 0 = old
//  r_meshClothXPBDIter  XPBD passes per substep (1 = same cost as the old solver)
//  r_meshClothFriction  scales every surface's friction / sfriction (1 = the config's, 0 = frictionless)
//  r_meshClothLift      -2 = each surface's 'lift', -1 = no limit, N = units a cape may rise above its attached edge
//  r_meshClothEdgeCol   1 = cloth edges are pushed off arms, fists and hilts too (no forearm through a cape)
//  r_meshClothLayers    1 = a character's cloth layers keep their order: a cape stays over a robe (0 = off;
//                       2 = as before: turned-over triangles, points far on the wrong side and cloth lying
//                       against the body are pushed too - for comparison)
//  r_meshClothBodyCarry 1 = the cloth is carried along with the body's own fast travel inside its animation,
//                       e.g. the landing of a jump: no cape thrown up over the shoulders there (0 = off)
//  r_meshClothLiftAir 1 = air from below (a fall, an updraft) and strong wind open the lift limit behind the attached
//                       edge, so a cape's hem may flip up and stream out above the shoulders (0 = closed, as before)
//  r_meshClothLiftSlope 0.3 = the lift limit slopes down from the attached edge by this much per unit of cloth
//                       length, so a cape thrown up streams out and droops instead of lying flat (0 = level)
//  r_meshClothTwistFree 540 = deg/s of the body's turn about its upright axis the cloth lags by itself; the part of
//                       a faster turn is carried along (a cape is not wound round its wearer in a spin)
//  r_meshClothTwistLag  20 = degrees the cloth may trail behind such a fast turn before it is carried: in a fast
//                       flick of the body there and back the cape trails and comes back by itself (under 0 = carried
//                       at once, wherever it is: it goes round with the body like a part of it and is back with it)
//  r_meshClothTwistCarry 1 = the part of that excess that is carried (0 = none)
//  r_meshClothShapeScale 1 = the body shapes' radii follow a character drawn far off its size (Yoda 45 %; 0 = as before)
//  r_meshClothBreezeInside 0 = no breeze where the map marks the character as inside (still air; 1 = there too)
//  r_meshClothBreeze    1 = a light, slowly wandering breeze sways hanging cloth near the camera (strength;
//                       0 = off: in still air the cloth hangs frozen). Cloth in the breeze does not sleep.
//  r_meshClothShoulders 1 = the drawn cloth is kept over what the shoulder bones carry: no shoulder plate
//                       through the cape when the arm swings back (needs r_meshClothFaceCol; 0 = off)
//  r_meshClothOverArms 1 = a cape or cloak (cloth hanging from shoulder height) lies over arms and hands: a hand
//                       put behind the back stays under it (needs r_meshClothFaceCol; 0 = off)
//  r_meshClothGarment   1 = a body part that is itself a skirt (a tube round both legs that is not cloth: an
//                       inner robe) takes no part in the body fit: stiff, it swings with the legs and shook
//                       the cloth worn over it at a run (0 = as before)
//  r_meshClothNoRoom    1 = worn cloth (a robe, a skirt, the strips under it) takes the shape its wearer's pose
//                       gives it while it has no room to hang - crouching, kneeling, sitting, lying: it is
//                       not laid crumpled on the ground round the legs (the value scales the pull; 0 = off)
//  r_meshClothCarryFloor 1 = the body carry (r_meshClothBodyCarry) takes worn cloth (a robe, a skirt, the strips
//                       under it) down only as far as it has room above the floor: it is not thrown out over
//                       the ground when its wearer drops into a crouch (0 = as before)
//  r_meshClothShown     1 = what a character's skin has switched off takes no part in its cloth: the body shapes
//                       are fitted to the switched-on surfaces only (one model, several outfits: no hidden hood
//                       or padding under a cloak), hidden cloth holds no drawn cloth; 0 = as before
//  r_meshClothWornAir   0.25 = cloth worn round the body (a robe, a skirt) catches at most this part of the
//                       travel wind: its wearer stands in the wind's way (1 = all of it, as before)
//  r_meshClothBillow    1 = a cape in the air stream of its wearer's travel fills out, most a third of the way
//                       down its length (strength; 0 = off: the travel wind only drags it straight back)
//  r_meshClothDragQuad  air resistance that grows with the square of the speed, 1/unit (0.025: a sprinting
//                       character's cape streams out behind him and flaps; 0 = linear drag only, as before)
//  r_meshClothFaceCol   1 = cloth triangles are kept out of the whole body and on their own side of it (no leg,
//                       hip or arm slipping between a coarse cape's points; replaces r_meshClothEdgeCol), 0 = off
//  r_meshClothHilt      1 = saber hilt colliders; r_meshClothHiltLen / HiltBack / HiltRadius set their size
//  r_meshClothHeld      1 = things bolted to a character (saber hilts, blasters) push its cloth, shaped from their
//                       own mesh (0 = off)
//  r_meshClothBlade     1 = lit lightsaber blades push the cloth (0 = off)
//  r_meshClothSubdiv    1 = cloth is drawn with its triangles split on a smooth curved patch, 2 = split twice
//                       (0 = off)
//  r_meshClothSettle    4 = cloth that starts over settles this many steps per 16 ms (for a cape of 200 points)
//                       over the next frames (0 = all at once in one frame, as before)
//  r_meshClothSettleCut 1 = cloth that starts over in the frame of a camera cut settles at once (0 = over the
//                       next frames there too)
//  r_meshClothResume    0 = off; N = cloth out of view for up to N ms carries on where it was instead of
//                       settling anew
//  r_meshClothTwoSide   1 = cloth drawn two-sided is lit on the side the camera sees: its inner side, where it
//                       shows, is no longer lit as if seen from outside (dark jagged patches on folded
//                       strips and robes; 0 = as before)
//  r_meshClothSubdivMean 1 = cloth drawn split (r_meshClothSubdiv): the new points take the mean of their edge's
//                       two normals, so strips and sheared cloth are not lit in patches (0 = as before)
//  r_meshClothFist      1 = for a character with a cape or cloak the fist shape lies along the hand (towards its
//                       finger bones), not along the forearm: with the wrist bent (a hand behind the back) the
//                       fingers no longer reach out of it through the cape (0 = off)
//  r_meshClothSleep     1 = cloth at rest on a character standing still stops simulating until something moves it
//  r_meshClothLimbLie   1 = cloth lying against a still arm is not thrown as 'gone through' it (0 = as before)
//  r_meshClothSleepShown 1 = cloth the skin has switched off does not keep the cloth awake (0 = as before)
//  r_meshClothSelfSub   1 = self-collision in every substep, with cloth-on-cloth friction (0 = once per step, old)
//  r_meshClothRest      1 = cloth lying on a body that holds still is left to rest by the triangle test: cloth draped
//                       round a leg is not thrown 'back to its own side', and cloth the animation partly holds is
//                       not held further off an arm than the pose drapes it (0 = off)
//  r_meshClothEase      1 = a point the shake watchdog let go comes back gently: while the pose holds it still the
//                       body's triangle test moves it by a small step per call, not at full strength (0 = off)
//  r_meshClothCalm      1 = cloth on a body that holds still comes to rest (a cape round a crouching figure): a
//                       self-collision pair that shakes loses its closing speed (not where a limb moves the
//                       cloth), and a point that only trembles in place counts as at rest (0 = off)
//  r_meshClothBendModel 0 = bend links (default), 1 = isometric (cotangent) bending
//  r_meshClothFine      2.5 = cloth that collides with itself (a cape, a cloak: 'self') and whose spacing (the median
//                       length of its edges) is under this many units counts as fine. Then, so that a fine cape is
//                       as calm as a coarse one: its loose sheets bend by their curvature (with bend model 0; bend
//                       links hold less the finer the mesh is, so a fine cape rippled), the layer rule measures a
//                       heap pose by the cloth AREA under the floor, not by the points, and its self-collision keeps
//                       two points only as far apart as the pose lays them, a touching pair losing its closing
//                       speed (a crouch crushes the cape into folds tighter than the thickness; the stored push
//                       never let it rest). 0 = off: as before
//  r_meshClothAero      1 = the air pushes each triangle (drag + lift), 0 = each point (default)
static int R_RenderJobThreads();
// SJE r_meshClothSettleCut: every view of the level, once a frame, before its cloth is prepared (see MC_ViewCut).
// 1 = cloth that starts over in the frame of a camera cut settles at once (0 = spread over the next frames there too)
static void MC_NoteView(const trRefdef_t& fd)
{
	static cvar_t* cv = nullptr;
	if (!cv)
	{
		cv = ri.Cvar_Get("r_meshClothSettleCut", "1", CVAR_ARCHIVE_ND);
	}
	if (fd.rdflags & RDF_NOWORLDMODEL)
	{
		return;
	}
	MC_ViewCut(tr.frameCount, fd.time, fd.vieworg, fd.viewaxis[0], cv ? cv->integer : 1, R_RenderJobThreads());
}

static void MC_SolverParams(mcParams_t& prm)
{
	static cvar_t* xp = nullptr;
	static cvar_t* xi = nullptr;
	static cvar_t* fr = nullptr;
	static cvar_t* li = nullptr;
	static cvar_t* ec = nullptr;
	static cvar_t* fc = nullptr;
	static cvar_t* dq = nullptr;
	static cvar_t* ly = nullptr;
	static cvar_t* bcr = nullptr;
	static cvar_t* lsl = nullptr;
	static cvar_t* lai = nullptr;
	static cvar_t* twf = nullptr;
	static cvar_t* twl = nullptr;
	static cvar_t* twc = nullptr;
	static cvar_t* brz = nullptr;
	static cvar_t* bil = nullptr;
	static cvar_t* wna = nullptr;	// SJE r_meshClothWornAir
	static cvar_t* wnw = nullptr;	// SJE r_meshClothWornWind
	static cvar_t* fct = nullptr;	// SJE r_meshClothFreeCut
	static cvar_t* shn = nullptr;	// SJE r_meshClothShown
	static cvar_t* cfl = nullptr;	// SJE r_meshClothCarryFloor
	static cvar_t* nro = nullptr;	// SJE r_meshClothNoRoom
	static cvar_t* gmt = nullptr;	// SJE r_meshClothGarment
	static cvar_t* shd = nullptr;
	static cvar_t* ova = nullptr;
	static cvar_t* sl = nullptr;
	static cvar_t* llie = nullptr;	// SJE r_meshClothLimbLie
	static cvar_t* slsh = nullptr;	// SJE r_meshClothSleepShown
	static cvar_t* ss = nullptr;
	static cvar_t* calm = nullptr;
	static cvar_t* rst = nullptr;
	static cvar_t* ese = nullptr;
	static cvar_t* bm = nullptr;
	static cvar_t* fb = nullptr;
	static cvar_t* ae = nullptr;
	if (!xp)
	{
		xp = ri.Cvar_Get("r_meshClothXPBD", "1", CVAR_ARCHIVE_ND);
		xi = ri.Cvar_Get("r_meshClothXPBDIter", "1", CVAR_ARCHIVE_ND);
		fr = ri.Cvar_Get("r_meshClothFriction", "1", CVAR_ARCHIVE_ND);
		li = ri.Cvar_Get("r_meshClothLift", "-2", CVAR_ARCHIVE_ND);
		ec = ri.Cvar_Get("r_meshClothEdgeCol", "1", CVAR_ARCHIVE_ND);
		fc = ri.Cvar_Get("r_meshClothFaceCol", "1", CVAR_ARCHIVE_ND);
		dq = ri.Cvar_Get("r_meshClothDragQuad", "0.025", CVAR_ARCHIVE_ND);
		ly = ri.Cvar_Get("r_meshClothLayers", "1", CVAR_ARCHIVE_ND);
		bcr = ri.Cvar_Get("r_meshClothBodyCarry", "1", CVAR_ARCHIVE_ND);
		lsl = ri.Cvar_Get("r_meshClothLiftSlope", "0.3", CVAR_ARCHIVE_ND);
		lai = ri.Cvar_Get("r_meshClothLiftAir", "1", CVAR_ARCHIVE_ND);
		twf = ri.Cvar_Get("r_meshClothTwistFree", "540", CVAR_ARCHIVE_ND);
		twl = ri.Cvar_Get("r_meshClothTwistLag", "20", CVAR_ARCHIVE_ND);
		twc = ri.Cvar_Get("r_meshClothTwistCarry", "1", CVAR_ARCHIVE_ND);
		brz = ri.Cvar_Get("r_meshClothBreeze", "1", CVAR_ARCHIVE_ND);
		bil = ri.Cvar_Get("r_meshClothBillow", "1", CVAR_ARCHIVE_ND);
		wna = ri.Cvar_Get("r_meshClothWornAir", "0.25", CVAR_ARCHIVE_ND);
		wnw = ri.Cvar_Get("r_meshClothWornWind", "1", CVAR_ARCHIVE_ND);
		fct = ri.Cvar_Get("r_meshClothFreeCut", "1", CVAR_ARCHIVE_ND);
		shn = ri.Cvar_Get("r_meshClothShown", "1", CVAR_ARCHIVE_ND);
		cfl = ri.Cvar_Get("r_meshClothCarryFloor", "1", CVAR_ARCHIVE_ND);
		nro = ri.Cvar_Get("r_meshClothNoRoom", "1", CVAR_ARCHIVE_ND);
		gmt = ri.Cvar_Get("r_meshClothGarment", "1", CVAR_ARCHIVE_ND);
		shd = ri.Cvar_Get("r_meshClothShoulders", "1", CVAR_ARCHIVE_ND);
		ova = ri.Cvar_Get("r_meshClothOverArms", "1", CVAR_ARCHIVE_ND);
		sl = ri.Cvar_Get("r_meshClothSleep", "1", CVAR_ARCHIVE_ND);
		llie = ri.Cvar_Get("r_meshClothLimbLie", "1", CVAR_ARCHIVE_ND);
		slsh = ri.Cvar_Get("r_meshClothSleepShown", "1", CVAR_ARCHIVE_ND);
		ss = ri.Cvar_Get("r_meshClothSelfSub", "1", CVAR_ARCHIVE_ND);
		calm = ri.Cvar_Get("r_meshClothCalm", "1", CVAR_ARCHIVE_ND);
		rst = ri.Cvar_Get("r_meshClothRest", "1", CVAR_ARCHIVE_ND);
		ese = ri.Cvar_Get("r_meshClothEase", "1", CVAR_ARCHIVE_ND);
		bm = ri.Cvar_Get("r_meshClothBendModel", "0", CVAR_ARCHIVE_ND);
		fb = ri.Cvar_Get("r_meshClothFine", "2.5", CVAR_ARCHIVE_ND);
		ae = ri.Cvar_Get("r_meshClothAero", "0", CVAR_ARCHIVE_ND);
		mc_fist = ri.Cvar_Get("r_meshClothFist", "1", CVAR_ARCHIVE_ND);
		mc_subdivMean = ri.Cvar_Get("r_meshClothSubdivMean", "1", CVAR_ARCHIVE_ND);
		mc_twoSide = ri.Cvar_Get("r_meshClothTwoSide", "1", CVAR_ARCHIVE_ND);
		mc_hilt = ri.Cvar_Get("r_meshClothHilt", "1", CVAR_ARCHIVE_ND);
		mc_hiltLen = ri.Cvar_Get("r_meshClothHiltLen", "9", CVAR_ARCHIVE_ND);
		mc_hiltBack = ri.Cvar_Get("r_meshClothHiltBack", "4", CVAR_ARCHIVE_ND);
		mc_hiltRadius = ri.Cvar_Get("r_meshClothHiltRadius", "1.6", CVAR_ARCHIVE_ND);
	}
	prm.xpbd = xp ? xp->integer : 0;
	prm.xpbdIters = xi ? xi->integer : 1;
	prm.frictionScale = fr && fr->value > 0.0f ? fr->value : 0.0f;
	prm.liftLimit = li ? li->value : -2.0f;
	prm.edgeCol = ec ? ec->integer : 0;
	prm.faceCol = fc ? fc->integer : 0;
	prm.dragQuad = dq && dq->value > 0.0f ? dq->value : 0.0f;
	prm.layers = ly ? ly->integer : 0;
	prm.bodyCarry = bcr ? bcr->value : 1.0f;
	prm.liftSlope = lsl ? lsl->value : 0.3f;
	prm.liftAir = lai ? lai->value : 1.0f;
	{
		// SJE r_meshClothResume: cloth not simulated for up to this many ms (its character was out of view) carries
		// on where it was instead of settling anew from the pose (0 = off, as before)
		static cvar_t* rsm = nullptr;
		if (!rsm)
		{
			rsm = ri.Cvar_Get("r_meshClothResume", "0", CVAR_ARCHIVE_ND);
		}
		prm.resumeMs = rsm ? rsm->integer : 0;
	}
	{
		// SJE r_meshClothSettle: cloth that starts over settles a few steps per frame instead of all 40 in one frame
		// (this many per 16 ms for a cape of 200 points; 0 = all at once, as before). See mcParams_t::settle.
		static cvar_t* stl = nullptr;
		if (!stl)
		{
			stl = ri.Cvar_Get("r_meshClothSettle", "4", CVAR_ARCHIVE_ND);
		}
		prm.settle = stl ? stl->value : 0.0f;
		prm.settleJobs = R_RenderJobThreads();
	}
	prm.twistFree = twf && twf->value > 0.0f ? twf->value : 540.0f;
	prm.twistLag = twl ? twl->value : 20.0f;
	prm.twistCarry = twc ? twc->value : 1.0f;
	prm.breeze = brz && brz->value > 0.0f ? brz->value : 0.0f;
	prm.billow = bil && bil->value > 0.0f ? bil->value : 0.0f;
	prm.wornAir = wna ? (wna->value > 0.0f ? (wna->value < 1.0f ? wna->value : 1.0f) : 0.0f) : 0.25f;
	prm.wornWind = wnw ? wnw->value : 0.0f;
	prm.freeCut = fct ? fct->value : 0.0f;
	prm.shown = shn ? shn->integer : 1;
	prm.carryFloor = cfl ? cfl->integer : 1;
	prm.noRoom = nro ? (nro->value > 0.0f ? (nro->value < 8.0f ? nro->value : 8.0f) : 0.0f) : 1.0f;
	prm.garment = gmt ? gmt->integer : 1;
	prm.shoulders = shd ? shd->integer : 1;
	prm.overArms = ova ? ova->integer : 1;
	{	// SJE r_meshClothInside
		static cvar_t* ins = nullptr;
		if (!ins)
		{
			ins = ri.Cvar_Get("r_meshClothInside", "1", CVAR_ARCHIVE_ND);
		}
		prm.inside = ins->integer;
	}
	prm.sleep = sl ? sl->integer : 0;
	prm.limbLie = llie ? llie->integer : 1;
	{	// SJE r_meshClothBlastGain (MC_Blast, from the renderer commands; read here once a frame)
		static cvar_t* bgc = nullptr;
		if (!bgc)
		{
			bgc = ri.Cvar_Get("r_meshClothBlastGain", "3", CVAR_ARCHIVE_ND);
		}
		MC_SetBlastGain(bgc ? bgc->value : 3.0f);
	}
	{	// SJE r_meshClothArmGap
		static cvar_t* agc = nullptr;
		if (!agc)
		{
			agc = ri.Cvar_Get("r_meshClothArmGap", "1", CVAR_ARCHIVE_ND);
		}
		prm.armGap = agc ? agc->integer : 1;
	}
	prm.sleepShown = slsh ? slsh->integer : 1;
	prm.selfSub = ss ? ss->integer : 0;
	prm.calm = calm ? calm->integer : 1;
	prm.rest = rst ? rst->integer : 1;
	prm.ease = ese ? ese->integer : 1;
	prm.bendModel = bm ? bm->integer : 0;
	prm.fine = fb ? fb->value : 2.5f;
	prm.aero = ae ? ae->integer : 0;
}

// SJE r_meshClothLevelWind (1 = on, other values scale it, 0 = off): a cloth wind for one map, from its line in
// ext_data/meshcloth_wind.dat (tr_meshcloth.h MC_LevelWindParse) - for maps whose wind is not in their weather (a train
// whose scenery moves past). Read when the world changes. Returns true when the line says "only" (no weather wind there).
static bool MC_LevelWind(const trRefEntity_t* ent, const void* key, const int timeMs, mcParams_t& prm)
{
	static cvar_t* lw = nullptr;
	static char mapName[MAX_QPATH] = "";
	static mcLevelWind_t line;
	if (!lw)
	{
		lw = ri.Cvar_Get("r_meshClothLevelWind", "1", CVAR_ARCHIVE_ND);
	}
	if (Q_stricmp(mapName, tr.world->name))
	{
		Q_strncpyz(mapName, tr.world->name, sizeof(mapName));
		char* buf = nullptr;
		const long len = ri.FS_ReadFile("ext_data/meshcloth_wind.dat", reinterpret_cast<void**>(&buf));
		MC_LevelWindParse(len > 0 && buf ? buf : "", tr.world->name, &line);
		if (buf)
		{
			ri.FS_FreeFile(buf);
		}
		if (line.found)
		{
			ri.Printf(PRINT_ALL, "Mesh cloth: level wind %.0f %.0f %.0f%s%s for %s\n", line.wind[0], line.wind[1], line.wind[2],
				line.outside ? " outside" : "", line.only ? " only" : "", tr.world->name);
		}
	}
	if (!line.found || lw->value <= 0.0f)
	{
		return false;
	}
	float k = lw->value;
	if (line.outside)
	{
		vec3_t org;
		VectorCopy(ent->e.origin, org);
		vec3_t up;
		VectorCopy(org, up);
		up[2] += 32.0f;	// or at the shoulders: an inside volume can reach a little above a roof (MC_WeatherWind)
		k *= MC_StrongWindOutside(key, timeMs, R_IsOutside(org) || R_IsOutside(up));	// the game's outside test, eased
	}
	VectorMA(prm.wind, k, line.wind, prm.wind);
	if (line.gust >= 0.0f)
	{
		prm.gust = line.gust;
	}
	return line.only != 0;
}

// The weather on one character's cloth (key: its bone cache, the cloth's own key), main thread:
//  r_meshClothWeatherWind  the map's wind, outside only; fades in and out over ~0.4 s at a shelter edge
//  r_meshClothWater        in water: heavy drag, the cloth floats up a little (strength; 0 = off)
//  r_meshClothRain         outside in rain the cloth soaks and gets heavier, then dries (0 = off)
// SJE r_meshClothBreezeInside: no breeze where the map marks the character as inside (its weather volumes): still
// air indoors. A cape that keeps swaying in a room is a fault players notice. A map without
// such volumes keeps the breeze everywhere (its outside test says nothing about rooms). 1 = breeze inside too.
static void MC_BreezeInside(const trRefEntity_t* ent, mcParams_t& prm)
{
	static cvar_t* bi = nullptr;
	if (!bi)
	{
		bi = ri.Cvar_Get("r_meshClothBreezeInside", "0", CVAR_ARCHIVE_ND);
	}
	if (!(prm.breeze > 0.0f) || !bi || bi->value > 0.0f || !tr.world || (s_mcRefdef->rdflags & RDF_NOWORLDMODEL))
	{
		return;
	}
	vec3_t pos;
	VectorCopy(ent->e.origin, pos);
	pos[2] += 32.0f;	// the body, not the floor it stands on
	if (R_IsInsideMarked(pos))
	{
		prm.breeze = 0.0f;
	}
}

// SJE r_meshClothShapeScale: the fitted body shapes (MC_BodyShapesPose) move with the bone matrices, which carry
// the size the game draws a character at (the NPC's 'scale'), but keep the radius fitted on the model's own mesh.
// Yoda is drawn at 45 %: his shapes were more than twice as thick as his body and pushed his robe out like a bell,
// with or without wind. The radii are scaled with the model where it is drawn more than MC_SHAPE_SCALE_OFF off its
// size; the main characters (Vader 113 %, Dooku 107 %, Kylo 105 %, Sidious 96 %) keep their shapes as tuned.
static const float MC_SHAPE_SCALE_OFF = 0.2f;
static cvar_t* s_mcShapeScaleCv = nullptr;	// r_meshClothShapeScale (made by MC_ShapeScaleCvar, read by MC_ShapeScale and the nearby-characters list)
// the factor itself: the size the entity is drawn at where it is more than MC_SHAPE_SCALE_OFF off, else 1
static float MC_ShapeScaleOf(const trRefEntity_t* ent)
{
	float s = ent->e.modelScale[0];
	if (ent->e.modelScale[1] > s) s = ent->e.modelScale[1];
	if (ent->e.modelScale[2] > s) s = ent->e.modelScale[2];
	return s <= 0.0f || fabsf(s - 1.0f) <= MC_SHAPE_SCALE_OFF ? 1.0f : s;
}
// made on the main thread (RB_MeshClothPrepare): MC_ShapeScale runs on the job workers, and two of them making the
// cvar at once (the first frame with two caped characters) took the same free cvar slot twice - the cvar list then
// ran in a circle: the game hung, and the next config write (Cvar_Sort) crashed. 2026-12-10
static void MC_ShapeScaleCvar()
{
	if (!s_mcShapeScaleCv)
	{
		s_mcShapeScaleCv = ri.Cvar_Get("r_meshClothShapeScale", "1", CVAR_ARCHIVE_ND);
	}
}

static void MC_ShapeScale(const trRefEntity_t* ent, mcCapsule_t* c, const int n)
{
	const cvar_t* ss = s_mcShapeScaleCv;	// (made by MC_ShapeScaleCvar: this runs on the job workers)
	if (!ss || ss->value <= 0.0f || n <= 0)
	{
		return;
	}
	const float s = MC_ShapeScaleOf(ent);
	if (s == 1.0f)
	{
		return;	// not scaled (0 = the model's own size) or close to it
	}
	for (int i = 0; i < n; i++)
	{
		c[i].r *= s;
	}
}

static void MC_WeatherWind(const trRefEntity_t* ent, const void* key, const int timeMs, mcParams_t& prm)
{
	// r_meshClothFlutter: wind ripples across the cloth (tr_meshcloth.cpp Step), for any wind
	static cvar_t* fl = nullptr;
	if (!fl)
	{
		fl = ri.Cvar_Get("r_meshClothFlutter", "0.35", CVAR_ARCHIVE_ND);
	}
	prm.flutter = fl ? fl->value : 0.0f;

	static cvar_t* cv = nullptr;
	static cvar_t* wa = nullptr;
	static cvar_t* ra = nullptr;
	if (!cv)
	{
		cv = ri.Cvar_Get("r_meshClothWeatherWind", "1", CVAR_ARCHIVE_ND);
		wa = ri.Cvar_Get("r_meshClothWater", "1", CVAR_ARCHIVE_ND);
		ra = ri.Cvar_Get("r_meshClothRain", "1", CVAR_ARCHIVE_ND);
	}
	if (!tr.world || (s_mcRefdef->rdflags & RDF_NOWORLDMODEL))
	{
		return;
	}
	vec3_t pos;
	VectorCopy(ent->e.origin, pos);
	pos[2] += 32.0f;	// the body, not the floor it stands on
	const bool outside = R_IsOutside(pos);

	float wetTarget = 0.0f;
	float waterZ = 0.0f;
	if (wa->value > 0.0f && MC_WaterHeight(ent->e.origin, &waterZ))
	{
		prm.water = 1;
		prm.waterZ = waterZ;
		prm.waterDrag = 6.0f * wa->value;
		wetTarget = 2.0f;
	}
	else if (ra->value > 0.0f && outside && R_IsWetWeather())
	{
		wetTarget = 1.0f;
	}
	float outsideF = 0.0f, wet = 0.0f;
	MC_WeatherState(key, timeMs, outside, wetTarget, &outsideF, &wet);
	prm.wet = ra->value > 0.0f ? wet * ra->value : 0.0f;

	// SJE r_meshClothLevelWind: this map's own cloth wind (ext_data/meshcloth_wind.dat); "only" there = no weather wind
	if (MC_LevelWind(ent, key, timeMs, prm) || cv->value <= 0.0f)
	{
		return;
	}
	vec3_t dir;
	float speed = 0.0f;
	// SJE r_meshClothStrongWind (1 = on, 0 = off): strong wind, over MC_STRONG_WIND - where the game braces its characters
	// against it (bg_panimate.cpp TorsoAgainstWindTest) - by the game's own test: R_GetWindSpeed and R_IsOutside at the
	// character's origin (not 32 units up), standing, jumping or falling alike; at a strength the cloth takes without being
	// torn into strips (MC_StrongWindSpeed). Weaker wind stays as it was.
	static cvar_t* sw = nullptr;
	if (!sw)
	{
		sw = ri.Cvar_Get("r_meshClothStrongWind", "1", CVAR_ARCHIVE_ND);
	}
	if (sw->integer)
	{
		vec3_t org;
		VectorCopy(ent->e.origin, org);
		if (R_GetWindSpeed(speed, org) && speed > MC_STRONG_WIND)
		{
			// outside at the origin (the game's test) or at the shoulders, 32 units up: a map's inside volume can reach a
			// little above the roof it ends under - t1_rail's car interiors end at the height of the car roofs, so on a
			// roof the origin was inside and the cape hung still a few steps off the crates)
			const float outG = MC_StrongWindOutside(key, timeMs, R_IsOutside(org) || outside);
			if (outG > 0.0f && R_GetWindVector(dir, org))
			{
				VectorMA(prm.wind, MC_StrongWindSpeed(speed, prm.wet) * cv->value * outG, dir, prm.wind);
			}
			return;
		}
	}
	if (outsideF <= 0.0f)
	{
		return;
	}
	if (!R_GetWindVector(dir, pos) || !R_GetWindSpeed(speed, pos) || speed <= 0.0f)
	{
		return;
	}
	VectorMA(prm.wind, speed * cv->value * outsideF, dir, prm.wind);
}

// SJE r_meshClothFans: the air of the map's pushers - fans, jump pads, air streams - as the cgame told it (renderer
// command meshcloth_windzone, cg_clothFans): the zones this character's box touches, kept for a moment after it left
// them (tr_meshcloth.cpp MC_ZoneAir). No zones (most maps): nothing changes. Main thread.
static void MC_ZoneWind(const trRefEntity_t* ent, const void* key, const int timeMs, mcParams_t& prm)
{
	prm.zoneWind[0] = prm.zoneWind[1] = prm.zoneWind[2] = 0.0f;
	if (!tr.world || (s_mcRefdef->rdflags & RDF_NOWORLDMODEL))
	{
		return;
	}
	// the character's box as the game has it: its origin is the middle of a standing body (feet 24 below, head 40 above)
	const float mins[3] = { ent->e.origin[0] - 16.0f, ent->e.origin[1] - 16.0f, ent->e.origin[2] - 24.0f };
	const float maxs[3] = { ent->e.origin[0] + 16.0f, ent->e.origin[1] + 16.0f, ent->e.origin[2] + 40.0f };
	MC_ZoneAir(key, timeMs, mins, maxs, prm.zoneWind);
}

// SJE r_meshClothCarried (bits; 3 = both, 0 = as before): things a character carries that the game draws as models of their
// own - a gun in a holster on the hip or the back (cg_holster.cpp) - lit from the character's origin (RF_LIGHTING_ORIGIN,
// lightingOrigin copied from the origin the character is drawn at). r_meshClothOthers took every such model for a character
// standing there: a body 12 units round and 40 high about a holster on the hip or the back, inside its wearer, pushed the
// wearer's cape about, and the gun itself was no shape at all: the cape went through it. Bit 1: such a thing is no other
// character. Bit 2: it pushes its wearer's cloth like a thing bolted to it (r_meshClothHeld): shapes fitted from its own
// mesh, placed where it is drawn. Main thread.
static int MC_CarriedBits()
{
	static cvar_t* cc = nullptr;
	if (!cc)
	{
		cc = ri.Cvar_Get("r_meshClothCarried", "3", CVAR_ARCHIVE_ND);
	}
	return cc->integer;
}

// is e a model lit from the point org (drawn on the character standing there)?
static bool MC_LitFrom(const trRefEntity_t* e, const float* org)
{
	if (e->e.reType != RT_MODEL || !e->e.ghoul2 || !(e->e.renderfx & RF_LIGHTING_ORIGIN))
	{
		return false;
	}
	vec3_t d;
	VectorSubtract(e->e.lightingOrigin, org, d);
	return DotProduct(d, d) < 1e-4f;
}

// is e a thing carried by another model of the scene (lit from that model's origin, not from its own)?
static bool MC_IsCarried(const trRefdef_t* rd, const trRefEntity_t* e)
{
	if (!(MC_CarriedBits() & 1) || !(e->e.renderfx & RF_LIGHTING_ORIGIN) || MC_LitFrom(e, e->e.origin))
	{
		return false;
	}
	for (int i = 0; i < rd->num_entities; i++)
	{
		const trRefEntity_t* o = &rd->entities[i];
		if (o != e && o->e.reType == RT_MODEL && o->e.ghoul2 && o->e.ghoul2 != e->e.ghoul2 && MC_LitFrom(e, o->e.origin))
		{
			return true;
		}
	}
	return false;
}

// bit 2: the shapes of the things this character carries, from each one's own mesh (MC_HeldFit), where it is drawn
static int MC_CarriedShapes(const trRefdef_t* rd, const trRefEntity_t* ent, mcCapsule_t* out)
{
	if (!(MC_CarriedBits() & 2) || !rd || (rd->rdflags & RDF_NOWORLDMODEL) || !ent->e.ghoul2)
	{
		return 0;
	}
	int n = 0;
	for (int i = 0; i < rd->num_entities && n < MC_MAX_CARRIED; i++)
	{
		const trRefEntity_t* e = &rd->entities[i];
		if (e == ent || e->e.ghoul2 == ent->e.ghoul2 || !MC_LitFrom(e, ent->e.origin) || MC_LitFrom(e, e->e.origin))
		{
			continue;	// not drawn on this character, or a drawing of a character itself
		}
		CGhoul2Info_v& g2 = *((CGhoul2Info_v*)e->e.ghoul2);
		if (!g2.IsValid() || !g2.size() || !g2[0].currentModel || !g2[0].mBoneCache)
		{
			continue;	// (the bone matrices are there once the thing has been drawn)
		}
		const mdxmHeader_t* mdxm = g2[0].currentModel->mdxm;
		if (!mdxm)
		{
			continue;
		}
		// posed by its own bone matrices (a model's root bone is turned against the world) and placed where it is drawn
		n += MC_HeldShapesPose(MC_HeldFit(mdxm), MC_BoneFn, g2[0].mBoneCache, e->e.origin, e->e.axis, out + n, MC_MAX_CARRIED - n);
	}
	return n;
}

// 2026-12-22 r_holsterPhysics: what a thing that hangs on him has to give way to
struct mcWearer_t
{
	mcCapsule_t	body[7 + 96];	// his spine, neck and legs, and his fitted body if he wears cloth
	int			num;
	vec3_t		up, side;		// along his spine, across his hips
	bool		worn;			// a kama hangs on him
	float		scale;
};
static bool MC_ToolWearer(const trRefEntity_t* o, const int timeMs, mcWearer_t& w)
{
	CGhoul2Info_v& og = *((CGhoul2Info_v*)o->e.ghoul2);
	if (!og.IsValid() || !og.size() || !og[0].mBoneCache || !og[0].mBoneCache->header)
	{
		return false;
	}
	CBoneCache* bones = og[0].mBoneCache;
	const mcBoneLookup_t* lk = MC_Lookup(bones->header);
	w.num = 0;
	for (int k = 0; k < 7; k++)
	{
		if (lk->idx[k][0] < 0 || lk->idx[k][1] < 0)
		{
			return false;	// (no man: a droid, a creature)
		}
		for (int end = 0; end < 2; end++)
		{
			const int bi = lk->idx[k][end];
			const float (*m)[4] = MC_BoneFn(bones, bi);
			const mdxaBone_t& bp = MC_Skel(bones->header, bi)->BasePoseMat;
			float* out = end ? w.body[k].b : w.body[k].a;
			VectorCopy(o->e.origin, out);
			for (int r = 0; r < 3; r++)
			{
				const float l = m[r][0] * bp.matrix[0][3] + m[r][1] * bp.matrix[1][3] + m[r][2] * bp.matrix[2][3] + m[r][3];
				VectorMA(out, l, o->e.axis[r], out);
			}
		}
		w.body[k].r = mcColliderRadius[k];
		w.body[k].hard = 0;
		w.body[k].carried = 0;
		w.num++;
	}
	w.scale = MC_ShapeScaleOf(o);
	const void* fit = MC_ToolBodyFit(o->e.ghoul2, bones->header, timeMs, &w.worn);
	if (fit)
	{
		w.num += MC_BodyShapesPose(fit, MC_BoneFn, bones, o->e.origin, o->e.axis, w.body + w.num, 96);
	}
	for (int k = 0; k < w.num; k++)
	{
		w.body[k].r *= w.scale;
	}
	VectorSubtract(w.body[0].b, w.body[0].a, w.up);
	VectorSubtract(w.body[3].a, w.body[5].a, w.side);
	if (VectorNormalize(w.up) < 0.1f)
	{
		return false;
	}
	VectorMA(w.side, -DotProduct(w.side, w.up), w.up, w.side);
	return VectorNormalize(w.side) >= 0.1f;
}

static bool MC_HolsterPhysics(const trRefdef_t* rd)
{
	static cvar_t* hp = nullptr;
	if (!hp)
	{
		hp = ri.Cvar_Get("r_holsterPhysics", "1", CVAR_ARCHIVE_ND);
	}
	return hp->integer && rd && !(rd->rdflags & RDF_NOWORLDMODEL);
}

// is this bolt of a character one of his saber holsters (on, before or behind a hip, on the back, on the chest)?
static bool MC_HolsterBolt(const CGhoul2Info& body, const int boltNum)
{
	const mdxmHeader_t* mdxm = body.currentModel ? body.currentModel->mdxm : nullptr;
	if (!mdxm || boltNum < 0 || boltNum >= static_cast<int>(body.mBltlist.size()))
	{
		return false;
	}
	const int s = body.mBltlist[boltNum].surfaceNumber;
	if (s < 0 || s >= mdxm->numSurfaces)
	{
		return false;
	}
	const auto ho = reinterpret_cast<const mdxmHierarchyOffsets_t*>(reinterpret_cast<const byte*>(mdxm) + sizeof(mdxmHeader_t));
	const char* name = reinterpret_cast<const mdxmSurfHierarchy_t*>(reinterpret_cast<const byte*>(ho) + ho->offsets[s])->name;
	return !Q_stricmpn(name, "*hip_", 5) || !Q_stricmp(name, "*back") || !Q_stricmpn(name, "*lchest_", 8) || !Q_stricmpn(name, "*uchest_", 8);
}

// ... a holstered saber that is bolted to the character (singleplayer; in multiplayer it is a model of its own and goes with
// the guns, R_HolsteredGuns): the same for the root of its bones. Called right after it was hung on its bolt, for every view.
static void R_HolsteredSaber(const trRefEntity_t* ent, CGhoul2Info_v& ghoul2, const int index, const trRefdef_t* rd)
{
	CGhoul2Info& tool = ghoul2[index];
	if (tool.mModelBoltLink == -1 || (tool.mModelBoltLink >> MODEL_SHIFT & MODEL_AND) != 0 || !tool.mBoneCache || !tool.currentModel
		|| !MC_HolsterBolt(ghoul2[0], tool.mModelBoltLink >> BOLT_SHIFT & BOLT_AND) || !MC_HolsterPhysics(rd))
	{
		return;
	}
	vec3_t d;
	VectorSubtract(ent->e.origin, rd->vieworg, d);
	const mdxmHeader_t* mdxm = tool.currentModel->mdxm;
	static mcWearer_t w;
	if (!mdxm || DotProduct(d, d) > 1500.0f * 1500.0f || !MC_ToolWearer(ent, rd->time, w))
	{
		return;
	}
	CBoneCache* bc = tool.mBoneCache;
	bc->mSmoothingActive = false;	// (its place comes from the body's smoothed bones; the swing must not go into the next picture's smoothing)
	mcCapsule_t shapes[MC_MAX_CARRIED];
	const int n = MC_HeldShapesPose(MC_HeldFit(mdxm), MC_BoneFn, bc, ent->e.origin, ent->e.axis, shapes, MC_MAX_CARRIED);
	vec3_t pivot, move, rot[3];
	if (n < 1 || !MC_ToolStep(ent->e.ghoul2, mdxm, index, rd->time, w.body, w.num, shapes, n, w.up, w.side, w.worn, w.scale, pivot, move, rot))
	{
		return;
	}
	// the same move in the character's own space
	mdxaBone_t m;
	vec3_t at;
	VectorCopy(ent->e.origin, at);
	MC_ToolPoint(pivot, move, rot, at);
	VectorSubtract(at, ent->e.origin, at);
	for (int r = 0; r < 3; r++)
	{
		const float inv = 1.0f / DotProduct(ent->e.axis[r], ent->e.axis[r]);
		for (int c = 0; c < 3; c++)
		{
			const vec3_t turned = { DotProduct(rot[0], ent->e.axis[c]), DotProduct(rot[1], ent->e.axis[c]), DotProduct(rot[2], ent->e.axis[c]) };
			m.matrix[r][c] = DotProduct(ent->e.axis[r], turned) * inv;
		}
		m.matrix[r][3] = DotProduct(ent->e.axis[r], at) * inv;
	}
	bc->MoveRoot(m);
}

// 2026-12-22 r_holsterPhysics (1 = on, 0 = off): a gun in its holster, drawn by the cgame as a model of its own, was fixed to
// the hip bone: a leg went into it in a run, and a kama between the two had no room and came through one of them. It now
// hangs on its upper end, lags and swings a little, and the legs push it aside (MC_ToolStep, tr_meshcloth_tools.inl). The
// model is moved in the scene's own list, once per scene, before the cloth takes its shapes from there (MC_CarriedShapes).
// Multiplayer draws a holstered saber the same way; singleplayer bolts it to the body: R_HolsteredSaber. Main thread.
void R_HolsteredGuns(trRefdef_t* rd)
{
	if (!rd || !rd->entities || !MC_HolsterPhysics(rd))
	{
		return;
	}
	struct moved_t { const trRefEntity_t* e; int time; vec3_t origin; };
	static std::vector<moved_t> moved;	// another view of the same scene must not move it twice
	if (!moved.empty() && moved[0].time != rd->time)
	{
		moved.clear();
	}
	for (int i = 0; i < rd->num_entities; i++)
	{
		trRefEntity_t* e = &rd->entities[i];
		if (e->e.reType != RT_MODEL || !e->e.ghoul2 || !(e->e.renderfx & RF_LIGHTING_ORIGIN) || MC_LitFrom(e, e->e.origin))
		{
			continue;
		}
		vec3_t d;
		VectorSubtract(e->e.origin, rd->vieworg, d);
		if (DotProduct(d, d) > 1500.0f * 1500.0f)
		{
			continue;	// too far away to be seen
		}
		size_t at = 0;
		while (at < moved.size() && moved[at].e != e)
		{
			at++;
		}
		if (at < moved.size() && VectorCompare(moved[at].origin, e->e.origin))
		{
			continue;
		}
		CGhoul2Info_v& g2 = *((CGhoul2Info_v*)e->e.ghoul2);
		if (!g2.IsValid() || !g2.size() || !g2[0].currentModel || !g2[0].mBoneCache)
		{
			continue;	// (the bone matrices are there once the thing has been drawn)
		}
		const mdxmHeader_t* mdxm = g2[0].currentModel->mdxm;
		if (!mdxm)
		{
			continue;
		}
		// whose is it
		const trRefEntity_t* o = nullptr;
		for (int j = 0; j < rd->num_entities && !o; j++)
		{
			const trRefEntity_t* c = &rd->entities[j];
			if (c != e && c->e.reType == RT_MODEL && c->e.ghoul2 && c->e.ghoul2 != e->e.ghoul2 && MC_LitFrom(e, c->e.origin))
			{
				o = c;
			}
		}
		if (!o)
		{
			continue;
		}
		static mcWearer_t w;
		if (!MC_ToolWearer(o, rd->time, w))
		{
			continue;
		}
		mcCapsule_t tool[MC_MAX_CARRIED];
		const int nt = MC_HeldShapesPose(MC_HeldFit(mdxm), MC_BoneFn, g2[0].mBoneCache, e->e.origin, e->e.axis, tool, MC_MAX_CARRIED);
		int slot = 0;	// a second one of the same kind
		for (int j = 0; j < i; j++)
		{
			const trRefEntity_t* c = &rd->entities[j];
			slot += c->e.reType == RT_MODEL && c->e.ghoul2 == e->e.ghoul2 && MC_LitFrom(c, o->e.origin) ? 1 : 0;
		}
		vec3_t pivot, move, rot[3];
		if (nt < 1 || !MC_ToolStep(o->e.ghoul2, e->e.ghoul2, slot, rd->time, w.body, w.num, tool, nt, w.up, w.side, w.worn, w.scale, pivot, move, rot))
		{
			continue;
		}
		MC_ToolPoint(pivot, move, rot, e->e.origin);
		VectorCopy(e->e.origin, e->e.oldorigin);
		for (int k = 0; k < 3; k++)
		{
			const vec3_t a = { e->e.axis[k][0], e->e.axis[k][1], e->e.axis[k][2] };
			for (int r = 0; r < 3; r++)
			{
				e->e.axis[k][r] = DotProduct(rot[r], a);
			}
		}
		if (at == moved.size())
		{
			moved.emplace_back();
		}
		moved[at].e = e;
		moved[at].time = rd->time;
		VectorCopy(e->e.origin, moved[at].origin);
	}
}

// DH 2026-12-03: only a character that stands is a column for the cloth of the others (r_meshClothOthers). A body cut by
// the saber, every piece cut off one, a body in its ragdoll and a dead body in its death animation (RF_DEADBODY, set by
// the cgame) lie on the floor or hang in a grip - each stood there as a column 40 high and pushed the cape of whoever
// walked past or stood beside it. r_meshClothOthers 2 = every model, as before.
static bool MC_StandsThere(const trRefEntity_t* e, const int othersMode)
{
	if (othersMode == 2)
	{
		return true;
	}
	if (e->e.renderfx & (RF_SABERSLICE | RF_DEADBODY))
	{
		return false;
	}
	CGhoul2Info_v& g2 = *((CGhoul2Info_v*)e->e.ghoul2);
	return !(g2.IsValid() && g2.size() > 0 && (g2[0].mFlags & GHOUL2_RAG_STARTED));
}

// r_meshClothOthers (1 = on, 0 = off): the characters of this scene, listed once a frame, so the ones close
// to a character push its cloth (tr_meshcloth.cpp MC_NearCharacters). Main thread.
static int MC_OthersNear(const trRefEntity_t* ent, mcCapsule_t* out)
{
	static cvar_t* oc = nullptr;
	if (!oc)
	{
		oc = ri.Cvar_Get("r_meshClothOthers", "1", CVAR_ARCHIVE_ND);
	}
	if (!oc->integer || !s_mcRefdef || (s_mcRefdef->rdflags & RDF_NOWORLDMODEL))
	{
		return 0;
	}
	if (!MC_CharactersListed(tr.frameCount))
	{
		static std::vector<float> origins, scales;	// SJE r_meshClothShapeScale: a nearby character's column follows its size
		origins.clear();
		scales.clear();
		for (int i = 0; i < s_mcRefdef->num_entities; i++)
		{
			const trRefEntity_t* e = &s_mcRefdef->entities[i];
			if (e->e.reType == RT_MODEL && e->e.ghoul2 && !MC_IsCarried(s_mcRefdef, e) && MC_StandsThere(e, oc->integer))	// SJE r_meshClothCarried
			{
				origins.insert(origins.end(), e->e.origin, e->e.origin + 3);
				scales.push_back(MC_ShapeScaleOf(e));
			}
		}
		MC_SetCharacters(tr.frameCount, reinterpret_cast<const float(*)[3]>(origins.data()), static_cast<int>(origins.size() / 3),
			!s_mcShapeScaleCv || s_mcShapeScaleCv->value > 0.0f ? scales.data() : nullptr);
	}
	return MC_NearCharacters(ent->e.origin, out, MC_MAX_OTHERS);
}

// DH 2026-12-03 r_meshClothLying (1 on, 0 off): a dead body near a character is a shape its cloth lies on. Since only a
// standing character is a column for the cloth of the others (MC_StandsThere), a cape went through a body on the floor:
// a character standing in a dead body (bodies are no obstacle for walking, as in the original game) had its cape hang
// through it. The body is now its bones as the cloth's own body is (mcColliderBones), a little thicker (a body's mesh
// lies round its bones; the wearer's own capsules are only the core under its fitted shape), posed where and as it is
// drawn: lying, in its ragdoll, falling, carried in a grip. Hanging cloth is pushed fully out of it (hard 3, as the
// wearer's fitted body). Only the MC_MAX_LYING_BODIES nearest within MC_LYING_REACH; they come last in the list (the
// wearer's own shapes keep their room). Left out: bodies cut by the saber and their pieces - their skeleton still has
// the bones of the part that was cut away. Main thread (the bone matrices of the body are read here).
static const float MC_LYING_REACH = 110.0f;	// a body reaches about 40 from its origin, a cape about 40 from its wearer's
static const float mcLyingRadius[] = { 8.0f, 7.0f, 5.0f, 5.5f, 4.5f, 5.5f, 4.5f, 3.5f, 3.0f, 3.5f, 3.0f, 4.5f, 4.5f };
static int MC_LyingBodies(const trRefdef_t* rd, const trRefEntity_t* ent, mcCapsule_t* out)
{
	static cvar_t* lc = nullptr;
	if (!lc)
	{
		lc = ri.Cvar_Get("r_meshClothLying", "1", CVAR_ARCHIVE_ND);
	}
	if (!lc->integer || !rd || (rd->rdflags & RDF_NOWORLDMODEL) || !ent->e.ghoul2)
	{
		return 0;
	}
	const trRefEntity_t* best[MC_MAX_LYING_BODIES] = {};
	float bestD[MC_MAX_LYING_BODIES] = {};
	int nb = 0;
	for (int i = 0; i < rd->num_entities; i++)
	{
		const trRefEntity_t* e = &rd->entities[i];
		if (e == ent || e->e.reType != RT_MODEL || !e->e.ghoul2 || e->e.ghoul2 == ent->e.ghoul2 || (e->e.renderfx & RF_SABERSLICE))
		{
			continue;
		}
		const float dx = e->e.origin[0] - ent->e.origin[0], dy = e->e.origin[1] - ent->e.origin[1], dz = e->e.origin[2] - ent->e.origin[2];
		const float d2 = dx * dx + dy * dy;
		if (d2 > MC_LYING_REACH * MC_LYING_REACH || fabsf(dz) > 96.0f || MC_StandsThere(e, 1) || MC_IsCarried(rd, e))
		{
			continue;	// too far, standing, or a thing carried by a character
		}
		int at = nb;
		while (at > 0 && bestD[at - 1] > d2)
		{
			at--;
		}
		if (at >= MC_MAX_LYING_BODIES)
		{
			continue;
		}
		for (int k = nb < MC_MAX_LYING_BODIES ? nb : MC_MAX_LYING_BODIES - 1; k > at; k--)
		{
			best[k] = best[k - 1];
			bestD[k] = bestD[k - 1];
		}
		best[at] = e;
		bestD[at] = d2;
		if (nb < MC_MAX_LYING_BODIES)
		{
			nb++;
		}
	}
	int n = 0;
	for (int j = 0; j < nb; j++)
	{
		const trRefEntity_t* e = best[j];
		CGhoul2Info_v& g2 = *((CGhoul2Info_v*)e->e.ghoul2);
		if (!g2.IsValid() || !g2.size() || !g2[0].mBoneCache || !g2[0].mBoneCache->header)
		{
			continue;	// (the bone matrices are there once the body has been drawn)
		}
		CBoneCache* bc = g2[0].mBoneCache;
		const mcBoneLookup_t* lk = MC_Lookup(bc->header);
		const float s = !s_mcShapeScaleCv || s_mcShapeScaleCv->value > 0.0f ? MC_ShapeScaleOf(e) : 1.0f;
		for (int k = 0; k < MC_NUM_COLLIDERS && n < MC_MAX_LYING; k++)
		{
			if (lk->idx[k][0] < 0 || lk->idx[k][1] < 0)
			{
				continue;
			}
			mcCapsule_t& c = out[n];
			for (int en = 0; en < 2; en++)
			{
				const int bi = lk->idx[k][en];
				const float (*m)[4] = MC_BoneFn(bc, bi);
				const mdxaBone_t& bp = MC_Skel(bc->header, bi)->BasePoseMat;
				const vec3_t b = { bp.matrix[0][3], bp.matrix[1][3], bp.matrix[2][3] };
				vec3_t local;
				for (int r = 0; r < 3; r++)
				{
					local[r] = m[r][0] * b[0] + m[r][1] * b[1] + m[r][2] * b[2] + m[r][3];
				}
				float* p = en ? c.b : c.a;
				for (int r = 0; r < 3; r++)
				{
					p[r] = e->e.origin[r] + e->e.axis[0][r] * local[0] + e->e.axis[1][r] * local[1] + e->e.axis[2][r] * local[2];
				}
			}
			c.r = mcLyingRadius[k] * s;
			c.hard = 3;
			n++;
		}
	}
	return n;
}

// SJE: r_meshClothHeld (1 on, 0 off): the things bolted to this character - a saber hilt in the hand or on the
// belt, a blaster, a jet pack - push its cloth, with shapes fitted from their own mesh (MC_HeldFit) and posed by
// their own bones. Main thread (the bone matrices of a bolted model are looked up here).
static int MC_HeldShapes(const trRefEntity_t* ent, const vec3_t axis[3], mcCapsule_t* out)
{
	static cvar_t* hc = nullptr;
	if (!hc)
	{
		hc = ri.Cvar_Get("r_meshClothHeld", "1", CVAR_ARCHIVE_ND);
	}
	if (!hc->integer || !ent->e.ghoul2)
	{
		return 0;
	}
	CGhoul2Info_v& ghoul2 = *((CGhoul2Info_v*)ent->e.ghoul2);
	if (!ghoul2.IsValid())
	{
		return 0;
	}
	int n = 0;
	for (int i = 1; i < ghoul2.size() && n < MC_MAX_HELD; i++)
	{
		CGhoul2Info& held = ghoul2[i];
		if (held.mModelindex == -1 || !held.mValid || held.mModelBoltLink == -1 || !held.mBoneCache || !held.currentModel)
		{
			continue;	// no model here, or not bolted to anything
		}
		if (held.mFlags & (GHOUL2_NOMODEL | GHOUL2_NORENDER))
		{
			continue;
		}
		const mdxmHeader_t* mdxm = held.currentModel->mdxm;
		if (!mdxm)
		{
			continue;
		}
		const int more = MC_HeldShapesPose(MC_HeldFit(mdxm), MC_BoneFn, held.mBoneCache, ent->e.origin, axis, out + n, MC_MAX_HELD - n);
		// 2026-12-22 a saber in its holster is worn, not held
		const bool worn = (held.mModelBoltLink >> MODEL_SHIFT & MODEL_AND) == 0 && MC_HolsterBolt(ghoul2[0], held.mModelBoltLink >> BOLT_SHIFT & BOLT_AND);
		for (int k = n; k < n + more; k++)
		{
			out[k].carried = !worn ? 0 : out[k].carried == 2 ? 2 : 1;
		}
		n += more;
	}
	return n;
}

// SJE: r_meshClothBlade (1 on, 0 off): lit lightsaber blades near a character push its cloth (a thin capsule
// along each blade), so a blade no longer passes through a cape. The blades are the scene's saber glow
// entities - the game adds one per lit blade (base, direction, length) - so there is none while a saber is off.
static int MC_BladesNear(const trRefEntity_t* ent, mcCapsule_t* out)
{
	static cvar_t* bc = nullptr;
	if (!bc)
	{
		bc = ri.Cvar_Get("r_meshClothBlade", "1", CVAR_ARCHIVE_ND);
	}
	if (!bc->integer || !s_mcRefdef)
	{
		return 0;
	}
	int n = 0;
	for (int i = 0; i < s_mcRefdef->num_entities && n < MC_MAX_BLADES; i++)
	{
		const trRefEntity_t* e = &s_mcRefdef->entities[i];
		if (e->e.reType != RT_SABER_GLOW || e->e.saberLength < 4.0f)
		{
			continue;	// not a blade (stun and grapple start points use the type without a length)
		}
		vec3_t tip, ab, ao, d;
		VectorMA(e->e.origin, e->e.saberLength, e->e.axis[0], tip);
		// near this character? (its origin is at the hips; a cape reaches about 60 units from there)
		VectorSubtract(tip, e->e.origin, ab);
		VectorSubtract(ent->e.origin, e->e.origin, ao);
		const float len2 = DotProduct(ab, ab);
		float t = len2 > 1e-4f ? DotProduct(ao, ab) / len2 : 0.0f;
		t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
		VectorMA(e->e.origin, t, ab, d);
		VectorSubtract(d, ent->e.origin, d);
		if (DotProduct(d, d) > 72.0f * 72.0f)
		{
			continue;
		}
		// the game adds the blade and its trail: not a second one at (nearly) the same place
		bool dup = false;
		for (int k = 0; k < n && !dup; k++)
		{
			vec3_t da, db;
			VectorSubtract(out[k].a, e->e.origin, da);
			VectorSubtract(out[k].b, tip, db);
			dup = DotProduct(da, da) < 1.0f && DotProduct(db, db) < 4.0f;
		}
		if (dup)
		{
			continue;
		}
		VectorCopy(e->e.origin, out[n].a);
		VectorCopy(tip, out[n].b);
		out[n].r = 1.0f;
		out[n].hard = 4;	// a held thing: cloth is never modelled round it
		n++;
	}
	return n;
}

// SJE r_meshClothLee: the part of a line that is clear of walls (0..1; a start inside a wall counts as clear)
static float MC_LeeTrace(const float from[3], const float to[3])
{
	trace_t trc;
	ri.SV_Trace(&trc, from, nullptr, nullptr, to, ENTITYNUM_NONE, CONTENTS_SOLID, G2_NOCOLLIDE, 0);
	return (trc.startsolid || trc.allsolid) ? 1.0f : trc.fraction;
}

// SJE: the air round a character's cloth (tr_meshcloth.cpp), main thread:
//  r_meshClothTurbulence (1 = on, 0 = off, other values scale it): the travel air and the wind are not one even stream -
//    its direction wanders and eddies travel down the cloth with it, so the same move does not stream the cloth the
//    same way every time;
//  r_meshClothBladeAir (1 = on, 0 = off, other values scale it): a lit blade swung near cloth drags the air along (the
//    blades r_meshClothBlade found near this character; how fast they move from the frames before: MC_BladeMotion);
//  r_meshClothLee (1 = on, 0 = off): a wall, a crate or a train car upwind shelters the cloth from the weather wind
//    (MC_WindLee: five traces upwind every 150 ms, eased; the pushers' air is not touched). Not for cloth beyond
//    r_meshClothLodFar (not simulated).
static void MC_AirAround(const trRefEntity_t* ent, const void* key, const int timeMs, mcParams_t& prm, const mcCapsule_t* blades, const int numBlades)
{
	static cvar_t* tu = nullptr;
	static cvar_t* ba = nullptr;
	static cvar_t* le = nullptr;
	static cvar_t* dl = nullptr;
	static cvar_t* spo = nullptr;
	static cvar_t* tcm = nullptr;
	static cvar_t* whl = nullptr;
	static cvar_t* aph = nullptr;
	static cvar_t* frc = nullptr;
	static cvar_t* bks = nullptr;
	static cvar_t* af = nullptr;
	static cvar_t* ts = nullptr;
	if (!tu)
	{
		// SJE r_meshClothTailSide (1 = on, 0 = off): with the back to a strong wind the cape goes off to one side (tr_meshcloth.cpp)
		// (2 = on, without the stronger push while a lit blade is held - for comparison)
		ts = ri.Cvar_Get("r_meshClothTailSide", "1", CVAR_ARCHIVE_ND);
		// SJE r_meshClothAirFree (1 = on, 0 = off, between: part of it): moving air frees loose cloth (tr_meshcloth.cpp)
		af = ri.Cvar_Get("r_meshClothAirFree", "1", CVAR_ARCHIVE_ND);
		// SJE r_meshClothAirPhys (1 = on, 0 = the older air rules): the air's push by each point's own speed through it (tr_meshcloth.cpp)
		aph = ri.Cvar_Get("r_meshClothAirPhys", "1", CVAR_ARCHIVE_ND);
		// SJE r_meshClothFree: a cloth line's 'free F' counts - a free cape (tr_meshcloth.cpp, MC_CAPE_UMAX). 0 = ignored (as before),
		// 1 = free, 2 = calmer, 3 = heavier, 4 = free and it stands out in a fast turn, 5 = the same, stronger,
		// 6 = the physical cape (tr_meshcloth_cape.inl), for the lines with 'free 2' too (the default since 2026-12-22; it was 4)
		frc = ri.Cvar_Get("r_meshClothFree", "6", CVAR_ARCHIVE_ND);
		// SJE r_meshClothBackstop (1 = on, 0 = off): a cloth line's 'backstop D' counts - worn cloth stays in front of its animated place (tr_meshcloth.cpp)
		bks = ri.Cvar_Get("r_meshClothBackstop", "1", CVAR_ARCHIVE_ND);
		// SJE r_meshClothWhirl (1 = on, 0 = off): in a turn that goes on round and round the cape is not flung out level (tr_meshcloth.cpp)
		// (2 = only the frame 'damp' works in goes round with him; the cloth feels all of the whirl)
		whl = ri.Cvar_Get("r_meshClothWhirl", "1", CVAR_ARCHIVE_ND);
		// SJE r_meshClothTurnCalm (1 = on, 0 = off): the cape is not whipped round with fast turns of the shoulders (tr_meshcloth.cpp)
		// (2 = on, with the turn measured as before: a tremble of the shoulders counts as a turn - for comparison)
		tcm = ri.Cvar_Get("r_meshClothTurnCalm", "1", CVAR_ARCHIVE_ND);
		// SJE r_meshClothDampLag (seconds; 0 = off): the frame 'damp' works in follows the character's speed with a lag (tr_meshcloth.cpp)
		dl = ri.Cvar_Get("r_meshClothDampLag", "0.3", CVAR_ARCHIVE_ND);
		// SJE r_meshClothSpringPose (1 = on, 0 = off): 'spring' lets go when the pose itself jumps (tr_meshcloth.cpp)
		spo = ri.Cvar_Get("r_meshClothSpringPose", "1", CVAR_ARCHIVE_ND);
		tu = ri.Cvar_Get("r_meshClothTurbulence", "1", CVAR_ARCHIVE_ND);
		ba = ri.Cvar_Get("r_meshClothBladeAir", "1", CVAR_ARCHIVE_ND);
		le = ri.Cvar_Get("r_meshClothLee", "1", CVAR_ARCHIVE_ND);
	}
	prm.turb = tu ? tu->value : 0.0f;
	prm.dampLag = dl ? dl->value : 0.0f;
	prm.springPose = spo ? spo->value : 0.0f;
	prm.turnCalm = tcm ? tcm->value : 0.0f;
	prm.whirl = whl ? whl->value : 0.0f;
	prm.airPhys = aph ? aph->value : 0.0f;
	prm.freeCape = frc ? frc->value : 0.0f;
	prm.backstop = bks ? bks->value : 0.0f;
	if (prm.airPhys > 0.0f) {
		// SJE r_meshClothAirPhys: the cloth falls as everything in the game does - the air model is made for that (how fast
		// a sheet sinks is root(gravity x weight / drag)). r_meshClothGravity (700) belongs to the older air rules.
		const float gg = ri.Cvar_VariableValue("g_gravity");
		prm.gravity = gg > 0.0f ? gg : 800.0f;	// (a client that cannot read the server's value: the game's usual 800)
	}
	prm.airFree = af ? af->value : 0.0f;
	prm.tailSide = ts ? ts->value : 0.0f;
	prm.bladeAir = ba ? ba->value : 0.0f;
	prm.numBladeAir = 0;
	if (prm.bladeAir > 0.0f)
	{
		for (int i = 0; i < numBlades && prm.numBladeAir < MC_MAX_BLADE_AIR; i++)
		{
			const int k = prm.numBladeAir;
			if (MC_BladeMotion(tr.frameCount, timeMs, blades[i].a, blades[i].b, prm.bladeVA[k], prm.bladeVB[k]))
			{
				VectorCopy(blades[i].a, prm.bladeA[k]);
				VectorCopy(blades[i].b, prm.bladeB[k]);
				prm.numBladeAir++;
			}
		}
	}
	float lee = 1.0f;
	if (le && le->integer && tr.world && !(s_mcRefdef->rdflags & RDF_NOWORLDMODEL) && (prm.wind[0] != 0.0f || prm.wind[1] != 0.0f)
		&& !(prm.lodFar > 0.0f && prm.lodDist > prm.lodFar))
	{
		lee = MC_WindLee(key, timeMs, ent->e.origin, prm.wind, MC_LeeTrace);
		VectorScale(prm.wind, lee, prm.wind);
	}
}

// DH 2026-12-03 r_meshClothFloorBody (1 on, 0 off) - Jace: "can you look in to meshcloth physics when incamera
// (cut scenes). Test T2_RANCOR map with a cloak on": in the intro the stand-in hangs under a pipe and its cloak
// stood up over its head. A scripted animation can draw the body far from where the game leads it: there the
// entity is up in the pipe (origin z 1724, the pipe's floor 1695) and the drawn hips hang at 1645, 50 units under
// that floor. The floor is a plane, every free cloth point under it is pushed up onto it - the whole cloak went up
// to the pipe's floor. No body stands, sits or lies with its hips under its floor, so when the drawn hips are
// more than MC_FLOOR_BODY_UNDER under the floor found under the origin, that floor is not this body's: it is
// looked for under the hips (as far under the feet as from the origin), and the walls round the chest of the
// drawn body. Under a hanging body there is often none: its cloak hangs free. Everywhere else nothing changes.
static const float MC_FLOOR_BODY_UNDER = 4.0f;

// the drawn hips (pelvis bone) of a character in the world; false when its skeleton has no pelvis
static bool MC_HipsWorld(CBoneCache* bones, const trRefEntity_t* ent, const mcBoneLookup_t& lk, vec3_t out)
{
	const int bi = lk.idx[0][0];
	if (bi < 0 || !bones || !bones->header)
	{
		return false;
	}
	const float (*m)[4] = MC_BoneFn(bones, bi);
	const mdxaBone_t& bp = MC_Skel(bones->header, bi)->BasePoseMat;
	const vec3_t b = { bp.matrix[0][3], bp.matrix[1][3], bp.matrix[2][3] };
	vec3_t local;
	for (int r = 0; r < 3; r++)
	{
		local[r] = m[r][0] * b[0] + m[r][1] * b[1] + m[r][2] * b[2] + m[r][3];
	}
	for (int r = 0; r < 3; r++)
	{
		out[r] = ent->e.origin[r] + ent->e.axis[0][r] * local[0] + ent->e.axis[1][r] * local[1] + ent->e.axis[2][r] * local[2];
	}
	return true;
}

// the floor under a character, for its cloth: one trace per character per frame
// (hips: where the body is drawn, or nullptr - see r_meshClothFloorBody)
static void MC_FloorUnder(const trRefEntity_t* ent, const int timeMs, mcParams_t& prm, const float* hips)
{
	// no collision world (menus, character select, UI model views): no floor, never trace
	if (!tr.world || (s_mcRefdef->rdflags & RDF_NOWORLDMODEL))
	{
		prm.floor = 0;
		return;
	}
	struct floorCache_t { int time; int ok; float pt[3]; float n[3]; int body; float base[3]; };	// body: traced round base
	static cvar_t* floorBody = nullptr;
	if (!floorBody)
	{
		floorBody = ri.Cvar_Get("r_meshClothFloorBody", "1", CVAR_ARCHIVE_ND);
	}
	static std::unordered_map<const void*, floorCache_t> cache;
	floorCache_t& c = cache[ent];
	if (c.time != timeMs)
	{
		c.time = timeMs;
		c.ok = 0;
		trace_t tr;
		vec3_t start, end;
		VectorCopy(ent->e.origin, start);
		VectorCopy(ent->e.origin, end);
		start[2] += 8.0f;
		end[2] -= 96.0f;
		ri.SV_Trace(&tr, start, nullptr, nullptr, end, ENTITYNUM_NONE, CONTENTS_SOLID, G2_NOCOLLIDE, 0);
		if (tr.fraction < 1.0f && !tr.startsolid && !tr.allsolid && tr.plane.normal[2] > 0.5f)
		{
			c.ok = 1;
			VectorCopy(tr.endpos, c.pt);
			VectorCopy(tr.plane.normal, c.n);
		}
		// DH r_meshClothFloorBody: the drawn hips under that floor - it is not under this body (see MC_FLOOR_BODY_UNDER)
		c.body = 0;
		if (c.ok && hips && floorBody->integer)
		{
			vec3_t d;
			VectorSubtract(hips, c.pt, d);
			if (DotProduct(d, c.n) < -MC_FLOOR_BODY_UNDER)
			{
				c.body = 1;
				c.ok = 0;
				VectorCopy(hips, c.base);
				VectorCopy(hips, start);
				VectorCopy(hips, end);
				end[2] -= 112.0f;	// (the hips are about 40 above the feet: as far under the feet as the trace from the origin)
				ri.SV_Trace(&tr, start, nullptr, nullptr, end, ENTITYNUM_NONE, CONTENTS_SOLID, G2_NOCOLLIDE, 0);
				if (tr.startsolid || tr.allsolid)
				{
					c.body = 0;	// the hips are in the world (a body sunk into its floor): that floor is its own after all
					c.ok = 1;
				}
				else if (tr.fraction < 1.0f && tr.plane.normal[2] > 0.5f)
				{
					c.ok = 1;
					VectorCopy(tr.endpos, c.pt);
					VectorCopy(tr.plane.normal, c.n);
				}
			}
		}
		// (emptied, the cache took this entry with it: it is put back, as the walls' cache does - the lines below
		// read it, they read freed memory before)
		if (cache.size() > 256) { const floorCache_t keep = c; cache.clear(); cache[ent] = keep; }
	}
	const floorCache_t& fc = cache[ent];
	prm.floor = fc.ok;
	VectorCopy(fc.pt, prm.floorPt);
	VectorCopy(fc.n, prm.floorN);

	// r_meshClothWalls (KatarnEngine): walls round the character at chest height, so a cape doesn't swing through
	// them. 8 traces per character per frame, only for characters at full cloth detail (inside r_meshClothLodNear).
	prm.numWalls = 0;
	if (!r_meshClothWalls || !r_meshClothWalls->integer || (prm.lodNear > 0.0f && prm.lodDist > prm.lodNear))
	{
		return;
	}
	struct wallCache_t { int time; int num; float pt[8][3]; float n[8][3]; };
	static std::unordered_map<const void*, wallCache_t> walls;
	wallCache_t& w = walls[ent];
	if (w.time != timeMs || w.num < 0)
	{
		w.time = timeMs;
		w.num = 0;
		for (int k = 0; k < 8 && w.num < 8; k++)
		{
			trace_t tr;
			vec3_t start, end;
			if (fc.body)
			{
				VectorCopy(fc.base, start);	// DH r_meshClothFloorBody: round the chest of the drawn body
				start[2] += 18.0f;
			}
			else
			{
				VectorCopy(ent->e.origin, start);
				start[2] += 30.0f;
			}
			const float a = k * (M_PI / 4.0f);
			VectorSet(end, start[0] + cosf(a) * 48.0f, start[1] + sinf(a) * 48.0f, start[2]);
			ri.SV_Trace(&tr, start, nullptr, nullptr, end, ENTITYNUM_NONE, CONTENTS_SOLID, G2_NOCOLLIDE, 0);
			if (tr.fraction >= 1.0f || tr.startsolid || tr.allsolid || fabsf(tr.plane.normal[2]) > 0.7f)
			{
				continue;
			}
			// one plane per wall: neighbouring rays often hit the same one
			bool dup = false;
			for (int q = 0; q < w.num && !dup; q++)
			{
				vec3_t d;
				VectorSubtract(tr.endpos, w.pt[q], d);
				dup = DotProduct(tr.plane.normal, w.n[q]) > 0.98f && fabsf(DotProduct(d, w.n[q])) < 1.0f;
			}
			if (dup)
			{
				continue;
			}
			VectorCopy(tr.endpos, w.pt[w.num]);
			VectorCopy(tr.plane.normal, w.n[w.num]);
			w.num++;
		}
		if (walls.size() > 256) { const wallCache_t keep = w; walls.clear(); walls[ent] = keep; }
	}
	const wallCache_t& wc = walls[ent];
	prm.numWalls = wc.num;
	for (int q = 0; q < wc.num; q++)
	{
		VectorCopy(wc.pt[q], prm.wallPt[q]);
		VectorCopy(wc.n[q], prm.wallN[q]);
	}
}

// SJE: cloth config is matched by the folder the model was loaded from. The bone
// cache knows its .glm model; only trust it if it really owns this surface's header.
static const char* MC_ModelPath(const CBoneCache* bones, const mdxmHeader_t* mdxm)
{
	if (bones && bones->mod && bones->mod->mdxm == mdxm && bones->mod->name[0])
	{
		return bones->mod->name;
	}
	return mdxm->name;
}

// distance level of detail for mesh cloth (r_meshClothLodNear / r_meshClothLodFar): the
// character's distance from this view's camera, scaled by the field of view so that
// zooming in (scopes) counts as closer. The cloth module picks the band.
static void MC_LodParams(const trRefEntity_t* ent, mcParams_t& prm)
{
	prm.lodNear = r_meshClothLodNear ? r_meshClothLodNear->value : 0.0f;
	prm.lodFar = r_meshClothLodFar ? r_meshClothLodFar->value : 0.0f;
	vec3_t d;
	VectorSubtract(ent->e.origin, s_mcView->ori.origin, d);
	float dist = VectorLength(d);
	const float fov = s_mcView->fovX;
	if (fov > 1.0f && fov < 179.0f)
	{
		dist *= tanf(DEG2RAD(fov * 0.5f));
	}
	prm.lodDist = dist;
}

// Mesh cloth for one surface, in two parts so the simulation can run on a job worker:
//   RB_MeshClothPrepare  main thread: cloth state, console values, floor trace
//   RB_MeshClothRun      any thread (one per bone cache at a time): body capsules
//                        from the bone cache, then the simulation into xyz / normal
struct g2ClothPrep_t
{
	mcRun_t run{};
	mcParams_t prm{};
	mcBoneLookup_t lk{};
	vec3_t axis[3]{};
	int time = 0;
	mcCapsule_t others[MC_MAX_OTHERS]{};	// nearby characters (r_meshClothOthers)
	int numOthers = 0;
	mcCapsule_t blades[MC_MAX_BLADES]{};	// lit lightsaber blades nearby (r_meshClothBlade)
	int numBlades = 0;
	mcCapsule_t held[MC_MAX_HELD]{};	// things bolted to the character (r_meshClothHeld)
	int numHeld = 0;
	mcCapsule_t carried[MC_MAX_CARRIED]{};	// SJE: things the character carries drawn as models of their own (r_meshClothCarried)
	int numCarried = 0;
	mcCapsule_t lying[MC_MAX_LYING]{};	// DH: dead bodies nearby (r_meshClothLying)
	int numLying = 0;
	const void* bodyFit = nullptr;	// r_meshClothBodyFit (MC_BodyFit, fitted on the main thread)
	bool fistAlong = false;			// SJE r_meshClothFist: this character wears cloth hanging from shoulder height (MC_ClothHangsHigh)
	const void* ownerBones = nullptr;	// SJE: whose this was prepared for (a character's other cloth surfaces take it over)
	const void* ownerEnt = nullptr;
};

// SJE r_meshClothShown: which surfaces of this character's model are switched on - the skin's "*off" lines and the
// game's own switching, read from the ghoul2 surface list the way the renderer walks it (a switched-off surface
// with NODESCENDANTS hides what hangs below it). One byte per surface index. Main thread.
static bool MC_DrawnSurfaces(const trRefEntity_t* ent, const CBoneCache* bones, const mdxmSurface_t* surface, std::vector<unsigned char>& drawn)
{
	drawn.clear();
	if (!ent || !ent->e.ghoul2 || !surface)
	{
		return false;
	}
	CGhoul2Info_v& ghoul2 = *((CGhoul2Info_v*)ent->e.ghoul2);
	if (!ghoul2.IsValid())
	{
		return false;
	}
	for (int i = 0; i < ghoul2.size(); i++)
	{
		CGhoul2Info& g2 = ghoul2[i];
		if (g2.mBoneCache != bones)
		{
			continue;
		}
		const auto mdxm = reinterpret_cast<const mdxmHeader_t*>(reinterpret_cast<const byte*>(surface) + surface->ofsHeader);
		const auto ho = reinterpret_cast<const mdxmHierarchyOffsets_t*>(reinterpret_cast<const byte*>(mdxm) + sizeof(mdxmHeader_t));
		if (mdxm->numSurfaces <= 0 || mdxm->numSurfaces > 4096)
		{
			return false;
		}
		drawn.assign(mdxm->numSurfaces, 0);
		G2_FindOverrideSurface(-1, g2.mSlist);	// (starts the quick lookup for this list, as every user of it does)
		static std::vector<int> stack;
		stack.assign(1, g2.mSurfaceRoot);
		int guard = 0;
		while (!stack.empty() && guard++ < 8192)
		{
			const int s = stack.back();
			stack.pop_back();
			if (s < 0 || s >= mdxm->numSurfaces)
			{
				continue;
			}
			const auto sh = reinterpret_cast<const mdxmSurfHierarchy_t*>(reinterpret_cast<const byte*>(ho) + ho->offsets[s]);
			int off = sh->flags;
			const surfaceInfo_t* ov = G2_FindOverrideSurface(s, g2.mSlist);
			if (ov)
			{
				off = ov->offFlags;
			}
			if (!off)
			{
				drawn[s] = 1;
			}
			if (off & G2SURFACEFLAG_NODESCENDANTS)
			{
				continue;
			}
			for (int c = 0; c < sh->numChildren; c++)
			{
				stack.push_back(sh->childIndexes[c]);
			}
		}
		return true;
	}
	return false;
}

static bool RB_MeshClothPrepare(CBoneCache* bones, const mdxmSurface_t* surface, const trRefEntity_t* ent, const int timeMs, g2ClothPrep_t& cp,
	const g2ClothPrep_t* same = nullptr)
{
	if (!bones || !bones->header || !ent)
	{
		return false;
	}
	if (!MC_Prepare(surface, bones, timeMs, &cp.run))
	{
		return false;
	}
	// SJE: a character's cloth surfaces share one simulation (the first one drawn runs it, the others copy its
	// result), so what was prepared for an earlier surface of the same character in this view serves this one too
	if (same && same->ownerBones == bones && same->ownerEnt == ent && same->run.instance == cp.run.instance)
	{
		const mcRun_t run = cp.run;
		cp = *same;
		cp.run = run;
		return true;
	}
	cp.ownerBones = bones;
	cp.ownerEnt = ent;

	cp.lk = *MC_Lookup(bones->header);
	VectorCopy(ent->e.axis[0], cp.axis[0]);
	VectorCopy(ent->e.axis[1], cp.axis[1]);
	VectorCopy(ent->e.axis[2], cp.axis[2]);
	cp.time = timeMs;

	mcParams_t& prm = cp.prm;

	prm.gravity = r_meshClothGravity->value;
	prm.drag = r_meshClothDrag->value;
	prm.iterations = r_meshClothIter->integer;
	prm.shapeScale = r_meshClothShape->value;
	prm.inertia = r_meshClothInertia->value;
	prm.maxAccel = r_meshClothMaxAccel->value;
	prm.airDrag = r_meshClothAirDrag->value;
	prm.hipBone = cp.lk.idx[0][0];	// SJE: the hip bone (pelvis), for cloth lines with 'bell'

	{
		const int parsed = sscanf(
			r_meshClothWind->string,
			"%f %f %f",
			&prm.wind[0],
			&prm.wind[1],
			&prm.wind[2]);

		if (parsed < 3)
		{
			prm.wind[0] = 0.0f;
			prm.wind[1] = 0.0f;
			prm.wind[2] = 0.0f;
		}
	}

	prm.gust = r_meshClothGust->value;
	MC_WeatherWind(ent, bones, timeMs, prm);
	MC_ZoneWind(ent, bones, timeMs, prm);	// SJE r_meshClothFans (cg_clothFans)
	MC_SolverParams(prm);
	MC_BreezeInside(ent, prm);	// SJE r_meshClothBreezeInside (after the breeze is read)
	prm.timeSec = 0.0f;

	MC_LodParams(ent, prm);
	vec3_t hips;
	const bool hipsOk = MC_HipsWorld(bones, ent, cp.lk, hips);
	MC_FloorUnder(ent, timeMs, prm, hipsOk ? hips : nullptr);	// DH r_meshClothFloorBody: where the body is drawn
	MC_ShapeScaleCvar();	// here, on the main thread: RB_MeshClothRun's MC_ShapeScale only reads it
	cp.numOthers = MC_OthersNear(ent, cp.others);
	cp.numBlades = MC_BladesNear(ent, cp.blades);
	MC_AirAround(ent, bones, timeMs, prm, cp.blades, cp.numBlades);	// SJE r_meshClothTurbulence / BladeAir / Lee
	cp.numHeld = MC_HeldShapes(ent, cp.axis, cp.held);
	cp.numCarried = MC_CarriedShapes(s_mcRefdef, ent, cp.carried);	// SJE r_meshClothCarried
	cp.numLying = MC_LyingBodies(s_mcRefdef, ent, cp.lying);	// DH r_meshClothLying
	// r_meshClothBodyFit (KatarnEngine): only for characters at full cloth detail (inside r_meshClothLodNear)
	// SJE r_meshClothShown: the surfaces this character has switched on (main thread; kept for the fit below)
	static std::vector<unsigned char> mcDrawn;
	const bool mcDrawnOk = prm.shown != 0 && MC_DrawnSurfaces(ent, bones, surface, mcDrawn);
	MC_Shown(surface, bones, mcDrawnOk ? mcDrawn.data() : nullptr, mcDrawnOk ? static_cast<int>(mcDrawn.size()) : 0);
	cp.bodyFit = nullptr;
	cp.fistAlong = false;
	if (r_meshClothBodyFit && r_meshClothBodyFit->integer && !(prm.lodNear > 0.0f && prm.lodDist > prm.lodNear))
	{
		const std::vector<int>& cls = MC_BoneClass(bones->header);
		cp.bodyFit = MC_BodyFit(surface, cls.data(), static_cast<int>(cls.size()), mcDrawnOk ? mcDrawn.data() : nullptr, mcDrawnOk ? static_cast<int>(mcDrawn.size()) : 0, prm.garment);
		cp.fistAlong = cp.bodyFit != nullptr && MC_ClothHangsHigh(surface);
	}
	MC_ToolBody(ent->e.ghoul2, bones->header, cp.bodyFit, &cp.run, timeMs);	// 2026-12-22 r_holsterPhysics
	return true;
}

static void RB_MeshClothRun(CBoneCache* bones, const mdxmSurface_t* surface, const trRefEntity_t* ent, g2ClothPrep_t& cp,
	float (*xyz)[4], float (*normal)[4])
{
	const vec3_t* axis = cp.axis;

	// capsules: posed bone origin = skin matrix * bind position, then to world
	int ncaps = 0;
	mcCapsule_t caps[MC_NUM_COLLIDERS + 4 + MC_MAX_OTHERS + MC_MAX_BLADES + MC_MAX_HELD + MC_MAX_CARRIED + 96 + MC_MAX_LYING]{};	// + fitted body shapes (r_meshClothBodyFit)

	const mcBoneLookup_t* lk = &cp.lk;	// copied on the main thread (MC_Lookup is a shared cache)

	for (int k = 0; k < MC_NUM_COLLIDERS; k++)
	{
		if (lk->idx[k][0] < 0 || lk->idx[k][1] < 0)
		{
			continue;
		}

		for (int e = 0; e < 2; e++)
		{
			const int bi = lk->idx[k][e];

			const mdxaBone_t& m = bones->EvalRender(bi);
			const mdxaBone_t& bp = MC_Skel(bones->header, bi)->BasePoseMat;

			const vec3_t b =
			{
				bp.matrix[0][3],
				bp.matrix[1][3],
				bp.matrix[2][3]
			};

			vec3_t local{};

			for (int r = 0; r < 3; r++)
			{
				local[r] =
					m.matrix[r][0] * b[0] +
					m.matrix[r][1] * b[1] +
					m.matrix[r][2] * b[2] +
					m.matrix[r][3];
			}

			float* out = e ? caps[ncaps].b : caps[ncaps].a;

			for (int r = 0; r < 3; r++)
			{
				out[r] =
					ent->e.origin[r] +
					axis[0][r] * local[0] +
					axis[1][r] * local[1] +
					axis[2][r] * local[2];
			}
		}

		caps[ncaps].r = mcColliderRadius[k];
		caps[ncaps].hard = k >= 11 ? 2 : (k >= 7 ? 1 : 0);	// arms, shoulders
		ncaps++;

		// fists: a short capsule past each wrist, along the forearm
		if (k == 8 || k == 10)
		{
			const mcCapsule_t& fa = caps[ncaps - 1];

			vec3_t dir;
			VectorSubtract(fa.b, fa.a, dir);

			float len = VectorNormalize(dir);
			// SJE r_meshClothFist: the hand is not a piece of the forearm. With the wrist bent (a hand put behind the
			// back, a hand on the hip) it points away from the forearm's line, and the fingers reached out of a fist
			// shape laid along that line: finger joints showed as specks through a cape lying over the hand. The
			// shape now runs from the wrist towards the middle of the hand's own bones (its finger joints, taken from
			// the skeleton: MC_Lookup), with the same length and radius as before: turned with the wrist, no bigger
			// (made as long as the fingers reach it pushed robes more and woke cloth at rest in a crouch). Only for a
			// character whose cloth hangs from shoulder height or above (a cape, a cloak: cp.fistAlong) - the cloth
			// that lies over a hand. Against robes and skirts, which a hand lies ON as the pose was made, the old shape
			// stays: with the turned one a robed figure's cloth came to rest less often in a still crouch. Skeletons
			// without bones past the wrist keep the old shape too.
			const int hs = k == 8 ? 0 : 1;
			if (mc_fist && mc_fist->integer && cp.fistAlong && lk->numFing[hs] > 0)
			{
				vec3_t mean = { 0.0f, 0.0f, 0.0f }, hd;
				for (int f = 0; f < lk->numFing[hs]; f++)
				{
					const int bi = lk->fing[hs][f];
					const mdxaBone_t& m = bones->EvalRender(bi);
					const mdxaBone_t& bp = MC_Skel(bones->header, bi)->BasePoseMat;
					const vec3_t b = { bp.matrix[0][3], bp.matrix[1][3], bp.matrix[2][3] };
					vec3_t local, fp;
					for (int r = 0; r < 3; r++)
					{
						local[r] = m.matrix[r][0] * b[0] + m.matrix[r][1] * b[1] + m.matrix[r][2] * b[2] + m.matrix[r][3];
					}
					for (int r = 0; r < 3; r++)
					{
						fp[r] = ent->e.origin[r] + axis[0][r] * local[0] + axis[1][r] * local[1] + axis[2][r] * local[2];
					}
					VectorAdd(mean, fp, mean);
				}
				VectorScale(mean, 1.0f / lk->numFing[hs], mean);
				VectorSubtract(mean, fa.b, hd);
				if (VectorNormalize(hd) > 0.5f)
				{
					VectorCopy(hd, dir);
					len = 1.0f;
				}
			}

			if (len > 0.1f)
			{
				VectorCopy(fa.b, caps[ncaps].a);
				VectorMA(fa.b, 4.5f, dir, caps[ncaps].b);
				caps[ncaps].r = 2.8f;
				caps[ncaps].hard = 1;
				ncaps++;
			}
		}
	}

	// saber hilts in both hands (r_meshClothHilt): the old fixed capsules along the hand bolts. SJE: only where no
	// held thing was shaped from its own mesh (r_meshClothHeld) - next to those they were phantoms, one in each
	// hand, also the empty one, and not along the hilt
	if ((!mc_hilt || mc_hilt->integer) && cp.numHeld == 0)
	{
		if (MC_HiltCapsule(surface, bones, "*r_hand", ent, axis, caps[ncaps])) ncaps++;
		if (MC_HiltCapsule(surface, bones, "*l_hand", ent, axis, caps[ncaps])) ncaps++;
	}
	// nearby characters (r_meshClothOthers)
	for (int i = 0; i < cp.numOthers; i++)
	{
		caps[ncaps++] = cp.others[i];
	}
	// lit lightsaber blades (r_meshClothBlade)
	for (int i = 0; i < cp.numBlades; i++)
	{
		caps[ncaps++] = cp.blades[i];
	}
	// things bolted to the character, shaped from their own mesh (r_meshClothHeld)
	for (int i = 0; i < cp.numHeld; i++)
	{
		caps[ncaps++] = cp.held[i];
	}
	// things the character carries drawn as models of their own: holstered guns (r_meshClothCarried)
	for (int i = 0; i < cp.numCarried; i++)
	{
		caps[ncaps] = cp.carried[i];
		caps[ncaps].carried = cp.carried[i].carried == 2 ? 2 : 1;	// 2026-12-22 worn, not held
		ncaps++;
	}
	// the body's real shape, fitted from the model's own mesh (on top of the capsules above)
	if (cp.bodyFit)
	{
		const int nBody = ncaps;
		ncaps += MC_BodyShapesPose(cp.bodyFit, MC_BoneFn, bones, ent->e.origin, axis, caps + ncaps,
			static_cast<int>(sizeof(caps) / sizeof(caps[0])) - MC_MAX_LYING - ncaps);	// (the room of the dead bodies kept)
		MC_ShapeScale(ent, caps + nBody, ncaps - nBody);	// SJE r_meshClothShapeScale
	}
	// dead bodies nearby (r_meshClothLying), last: the wearer's own shapes keep their room
	for (int i = 0; i < cp.numLying; i++)
	{
		caps[ncaps++] = cp.lying[i];
	}

	MC_Run(&cp.run, surface, cp.time, ent->e.origin, axis, caps, ncaps, &cp.prm, MC_BoneFn, bones, xyz, normal);
}

static void RB_MeshClothApply(CRenderableSurface* surf, const mdxmSurface_t* surface)
{
	CBoneCache* bones = surf->boneCache;
	const trRefEntity_t* ent = backEnd.currentEntity;
	g2ClothPrep_t cp;
	if (RB_MeshClothPrepare(bones, surface, ent, backEnd.refdef.time, cp))
	{
		RB_MeshClothRun(bones, surface, ent, cp, &tess.xyz[tess.numVertexes], &tess.normal[tess.numVertexes]);
	}
	MC_Prune(backEnd.refdef.time);
}
#else
#ifndef DEDICATED
/*
==============
Mesh cloth glue (see tr_meshcloth.h)
==============
*/
void R_MeshClothLoadConfig()
{
	char* buf = nullptr;
	const long len = ri.FS_ReadFile("ext_data/meshcloth.dat", reinterpret_cast<void**>(&buf));
	if (len > 0 && buf)
	{
		const int n = MC_LoadConfig(buf);
		ri.Printf(PRINT_ALL, "Mesh cloth: %d surface(s) from ext_data/meshcloth.dat\n", n);
		ri.FS_FreeFile(buf);
	}
	else
	{
		MC_LoadConfig("");
	}
}

static void RB_MeshClothFoldsClear();	// SJE r_meshClothFolds

void R_MeshClothShutdown()
{
	MC_Clear();
	RB_MeshClothFoldsClear();	// SJE r_meshClothFolds: its per-surface data go with the models
	MC_WindZonesClear();	// SJE r_meshClothFans: the zones belong to a map (the cgame sends them again)
}

// Body capsules the cloth collides with, from _humanoid bone names.
static const char* const mcColliderBones[][2] = {
	{ "pelvis", "thoracic" },{ "thoracic", "cervical" },{ "cervical", "cranium" },
	{ "lfemurYZ", "ltibia" },{ "ltibia", "ltalus" },{ "rfemurYZ", "rtibia" },{ "rtibia", "rtalus" },
	{ "lhumerus", "lradius" },{ "lradius", "lhand" },{ "rhumerus", "rradius" },{ "rradius", "rhand" },
	{ "lclavical", "lhumerus" },{ "rclavical", "rhumerus" }	// shoulders (hard 2: grid-simulated cloth only)
};
static const float mcColliderRadius[] = { 6.0f, 4.5f, 3.8f, 5.0f, 3.8f, 5.0f, 3.8f, 2.5f, 2.2f, 2.5f, 2.2f, 4.2f, 4.2f };
static const int MC_NUM_COLLIDERS = sizeof(mcColliderRadius) / sizeof(mcColliderRadius[0]);
static const int MC_MAX_LYING_BODIES = 2;	// DH r_meshClothLying: dead bodies whose shapes one character's cloth feels
static const int MC_MAX_LYING = MC_MAX_LYING_BODIES * MC_NUM_COLLIDERS;

struct mcBoneLookup_t
{
	const mdxaHeader_t* header;
	int idx[MC_NUM_COLLIDERS][2];
	int fing[2][12];	// SJE r_meshClothFist: the bones of each hand past its wrist (its fingers), left / right
	int numFing[2];
};

static const mdxaSkel_t* MC_Skel(const mdxaHeader_t* h, const int i)
{
	const auto offsets = reinterpret_cast<const mdxaSkelOffsets_t*>(reinterpret_cast<const byte*>(h) + sizeof(mdxaHeader_t));
	return reinterpret_cast<const mdxaSkel_t*>(reinterpret_cast<const byte*>(h) + sizeof(mdxaHeader_t) + offsets->offsets[i]);
}

static const mcBoneLookup_t* MC_Lookup(const mdxaHeader_t* h)
{
	static mcBoneLookup_t cache[8];
	static int next = 0;
	for (auto& c : cache)
	{
		if (c.header == h) return &c;
	}
	mcBoneLookup_t& c = cache[next];
	next = (next + 1) % 8;
	c.header = h;
	for (int k = 0; k < MC_NUM_COLLIDERS; k++)
	{
		for (int e = 0; e < 2; e++)
		{
			c.idx[k][e] = -1;
			for (int i = 0; i < h->numBones; i++)
			{
				if (!Q_stricmp(MC_Skel(h, i)->name, mcColliderBones[k][e]))
				{
					c.idx[k][e] = i;
					break;
				}
			}
		}
	}
	// SJE r_meshClothFist: the bones of each hand past its wrist (finger joints, whatever they are called): bones
	// below the forearm bone in the skeleton - the fingers hang on the forearm bone or on the hand bone, by skeleton -
	// whose bind place lies beyond the wrist along the forearm
	for (int hs = 0; hs < 2; hs++)
	{
		c.numFing[hs] = 0;
		const int fb = c.idx[hs ? 10 : 8][0], hb = c.idx[hs ? 10 : 8][1];
		if (fb < 0 || hb < 0) continue;
		const mdxaBone_t& fm = MC_Skel(h, fb)->BasePoseMat;
		const mdxaBone_t& hm = MC_Skel(h, hb)->BasePoseMat;
		vec3_t along = { hm.matrix[0][3] - fm.matrix[0][3], hm.matrix[1][3] - fm.matrix[1][3], hm.matrix[2][3] - fm.matrix[2][3] };
		if (VectorNormalize(along) < 0.5f) continue;
		for (int i = 0; i < h->numBones && c.numFing[hs] < 12; i++)
		{
			if (i == fb || i == hb) continue;
			int p = MC_Skel(h, i)->parent;
			for (int up = 0; up < 6 && p >= 0 && p < h->numBones && p != fb; up++) p = MC_Skel(h, p)->parent;
			if (p != fb) continue;
			const mdxaBone_t& bm = MC_Skel(h, i)->BasePoseMat;
			const vec3_t d = { bm.matrix[0][3] - hm.matrix[0][3], bm.matrix[1][3] - hm.matrix[1][3], bm.matrix[2][3] - hm.matrix[2][3] };
			if (DotProduct(d, along) > 0.5f) c.fing[hs][c.numFing[hs]++] = i;
		}
	}
	return &c;
}

// r_meshClothBodyFit: which bones get a fitted body shape (torso, hips, legs, neck and head). Main thread.
static const std::vector<int>& MC_BoneClass(const mdxaHeader_t* h)
{
	static std::unordered_map<const mdxaHeader_t*, std::vector<int>> cache;
	const auto it = cache.find(h);
	if (it != cache.end())
	{
		return it->second;
	}
	static const char* const fitBones[] = { "pelvis", "lower_lumbar", "upper_lumbar", "thoracic", "cervical", "cranium",
		"lfemurYZ", "lfemurX", "ltibia", "ltalus", "rfemurYZ", "rfemurX", "rtibia", "rtalus" };
	std::vector<int> cls(h->numBones, -1);
	for (int i = 0; i < h->numBones; i++)
	{
		for (const char* n : fitBones)
		{
			if (!Q_stricmp(MC_Skel(h, i)->name, n))
			{
				cls[i] = 0;
			}
		}
		// SJE r_meshClothShoulders: the shoulder bones (class 1: no fitted shape; what they carry - a shoulder
		// plate - is kept under the drawn cloth)
		for (const char* n : { "lclavical", "rclavical", "lhumerus", "rhumerus" })
		{
			if (!Q_stricmp(MC_Skel(h, i)->name, n))
			{
				cls[i] = 1;
			}
		}
	}
	return cache.emplace(h, std::move(cls)).first->second;
}

static const float (*MC_BoneFn(void* ctx, const int boneIndex))[4]
{
	return static_cast<CBoneCache*>(ctx)->EvalRender(boneIndex).matrix;
}

// saber hilt colliders (r_meshClothHilt, r_meshClothHiltLen / HiltBack / HiltRadius), set up by MC_SolverParams
static cvar_t* mc_hilt = nullptr;
static cvar_t* mc_hiltLen = nullptr;
static cvar_t* mc_hiltBack = nullptr;
static cvar_t* mc_hiltRadius = nullptr;
static cvar_t* mc_fist = nullptr;	// SJE r_meshClothFist
static cvar_t* mc_subdivMean = nullptr;	// SJE r_meshClothSubdivMean (see MC_EdgePoint)
static cvar_t* mc_twoSide = nullptr;	// SJE r_meshClothTwoSide (see RB_SurfaceGhoul)
static const float MC_TWOSIDE_EDGE = 0.2f;	// ... the normal turns round over this much of facing away (cosine)

// saber hilt collider: the hand bolt tag (*r_hand, *l_hand) is skinned like the engine skins it
// for bolts; the hilt lies along the blade direction (the bolt's minus Y = the tag triangle's
// longest side) and reaches a little behind the fist and well in front of it
static bool MC_HiltCapsule(const mdxmSurface_t* clothSurf, CBoneCache* bones, const char* tag,
	const trRefEntity_t* ent, const vec3_t axis[3], mcCapsule_t& cap)
{
	const mdxmHeader_t* h = reinterpret_cast<const mdxmHeader_t*>(reinterpret_cast<const byte*>(clothSurf) + clothSurf->ofsHeader);
	const mdxmHierarchyOffsets_t* ho = reinterpret_cast<const mdxmHierarchyOffsets_t*>(reinterpret_cast<const byte*>(h) + sizeof(mdxmHeader_t));
	int ti = -1;
	for (int i = 0; i < h->numSurfaces && ti < 0; i++)
	{
		const mdxmSurfHierarchy_t* sh = reinterpret_cast<const mdxmSurfHierarchy_t*>(reinterpret_cast<const byte*>(ho) + ho->offsets[i]);
		if (!Q_stricmp(sh->name, tag)) ti = i;
	}
	if (ti < 0) return false;
	const mdxmSurface_t* ts = nullptr;
	const byte* lod = reinterpret_cast<const byte*>(h) + h->ofsLODs;
	for (int l = 0; l < h->numLODs && !ts; l++)
	{
		const mdxmLODSurfOffset_t* lo = reinterpret_cast<const mdxmLODSurfOffset_t*>(lod + sizeof(mdxmLOD_t));
		if (reinterpret_cast<const byte*>(lo) + lo->offsets[clothSurf->thisSurfaceIndex] == reinterpret_cast<const byte*>(clothSurf))
			ts = reinterpret_cast<const mdxmSurface_t*>(reinterpret_cast<const byte*>(lo) + lo->offsets[ti]);
		lod += reinterpret_cast<const mdxmLOD_t*>(lod)->ofsEnd;
	}
	if (!ts || ts->numVerts < 3) return false;
	const int* refs = reinterpret_cast<const int*>(reinterpret_cast<const byte*>(ts) + ts->ofsBoneReferences);
	const mdxmVertex_t* v = reinterpret_cast<const mdxmVertex_t*>(reinterpret_cast<const byte*>(ts) + ts->ofsVerts);
	vec3_t p[3];
	for (int j = 0; j < 3; j++, v++)
	{
		VectorClear(p[j]);
		const int nw = G2_GetVertWeights(v);
		float tot = 0.0f;
		for (int k = 0; k < nw; k++)
		{
			const int bi = refs[G2_GetVertBoneIndex(v, k)];
			const float w = G2_GetVertBoneWeight(v, k, tot, nw);
			const float (*m)[4] = MC_BoneFn(bones, bi);
			for (int r = 0; r < 3; r++) p[j][r] += w * (DotProduct(m[r], v->vertCoords) + m[r][3]);
		}
	}
	vec3_t sides[3];
	for (int j = 0; j < 3; j++) VectorSubtract(p[(j + 1) % 3], p[j], sides[j]);
	vec3_t dir;
	VectorCopy(sides[iG2_TRISIDE_LONGEST], dir);
	if (VectorNormalize(dir) < 1e-4f) return false;
	VectorScale(dir, -1.0f, dir);	// blade direction
	vec3_t la, lb;
	VectorMA(p[MDX_TAG_ORIGIN], -(mc_hiltBack ? mc_hiltBack->value : 4.0f), dir, la);
	VectorMA(p[MDX_TAG_ORIGIN], mc_hiltLen ? mc_hiltLen->value : 9.0f, dir, lb);
	for (int r = 0; r < 3; r++)
	{
		cap.a[r] = ent->e.origin[r] + axis[0][r] * la[0] + axis[1][r] * la[1] + axis[2][r] * la[2];
		cap.b[r] = ent->e.origin[r] + axis[0][r] * lb[0] + axis[1][r] * lb[1] + axis[2][r] * lb[2];
	}
	cap.r = mc_hiltRadius && mc_hiltRadius->value > 0.1f ? mc_hiltRadius->value : 1.6f;
	cap.hard = 4;	// a held thing: cloth is never modelled round it
	return true;
}

// The view cloth is prepared for: the back end's (RB_DrawSurfs), or with r_smp the front end's
// (R_G2SmpPrepareDrawSurfs sets these to tr.refdef / tr.viewParms while it runs).
static const trRefdef_t* s_mcRefdef = &backEnd.refdef;
static const viewParms_t* s_mcView = &backEnd.viewParms;

// The cloth's line traces (floor, walls, lee, blast). SP's renderer traces the server's world with its solid entities;
// MP's has the collision world only, so a cape on a lift, a bridge, a door or a func_static floor fell through it (and
// walls of brush entities did not hold it). Here: the world, then the brush models of this view - doors, lifts, movers,
// drawn where the game put them - each traced in its own frame and combined as the server combines entities.
static void MC_SceneTrace(trace_t* tr, const vec3_t start, const vec3_t end)
{
	ri.CM_BoxTrace(tr, start, end, vec3_origin, vec3_origin, 0, CONTENTS_SOLID, qfalse);
	if (tr->allsolid || !s_mcRefdef->entities)
	{
		return;
	}
	vec3_t lo, hi;
	for (int k = 0; k < 3; k++)
	{
		lo[k] = start[k] < end[k] ? start[k] : end[k];
		hi[k] = start[k] < end[k] ? end[k] : start[k];
	}
	for (int i = 0; i < s_mcRefdef->num_entities; i++)
	{
		const trRefEntity_t* e = &s_mcRefdef->entities[i];
		if (e->e.reType != RT_MODEL || e->e.ghoul2)
		{
			continue;
		}
		const model_t* m = R_GetModelByHandle(e->e.hModel);
		if (!m || m->type != MOD_BRUSH || !m->bmodel || m->name[0] != '*' || strchr(m->name, '-'))
		{
			continue;	// (a misc_bsp instance's models are not in the collision map)
		}
		const int clip = atoi(m->name + 1);
		if (clip <= 0)
		{
			continue;
		}
		const float* b0 = m->bmodel->bounds[0];
		const float* b1 = m->bmodel->bounds[1];
		const bool turned = e->e.axis[0][0] < 0.999f || e->e.axis[1][1] < 0.999f || e->e.axis[2][2] < 0.999f;
		const float r = turned ? RadiusFromBounds(b0, b1) : 0.0f;
		bool apart = false;
		for (int k = 0; k < 3 && !apart; k++)
		{
			const float mn = turned ? e->e.origin[k] - r : e->e.origin[k] + b0[k];
			const float mx = turned ? e->e.origin[k] + r : e->e.origin[k] + b1[k];
			apart = hi[k] < mn - 1.0f || lo[k] > mx + 1.0f;
		}
		if (apart)
		{
			continue;
		}
		vec3_t d, ls, le;
		VectorSubtract(start, e->e.origin, d);
		VectorSet(ls, DotProduct(d, e->e.axis[0]), DotProduct(d, e->e.axis[1]), DotProduct(d, e->e.axis[2]));
		VectorSubtract(end, e->e.origin, d);
		VectorSet(le, DotProduct(d, e->e.axis[0]), DotProduct(d, e->e.axis[1]), DotProduct(d, e->e.axis[2]));
		trace_t t;
		ri.CM_BoxTrace(&t, ls, le, vec3_origin, vec3_origin, clip, CONTENTS_SOLID, qfalse);
		if (t.allsolid)
		{
			tr->allsolid = qtrue;
			tr->startsolid = qtrue;
			tr->fraction = 0.0f;
			VectorCopy(start, tr->endpos);
			return;
		}
		if (t.startsolid)
		{
			tr->startsolid = qtrue;
		}
		if (t.fraction < tr->fraction)
		{
			tr->fraction = t.fraction;
			for (int k = 0; k < 3; k++)
			{
				tr->endpos[k] = start[k] + t.fraction * (end[k] - start[k]);
				tr->plane.normal[k] = t.plane.normal[0] * e->e.axis[0][k] + t.plane.normal[1] * e->e.axis[1][k] + t.plane.normal[2] * e->e.axis[2][k];
			}
			tr->plane.dist = DotProduct(tr->plane.normal, tr->endpos);
			tr->contents = t.contents;
			tr->surfaceFlags = t.surfaceFlags;
		}
	}
}

// MC_Blast (meshcloth_blast): is the line between an explosion and a character's cloth clear of walls?
// A blast centre inside a wall (impact points sit on surfaces) counts as clear.
bool R_MeshClothVisible(const float from[3], const float to[3])
{
	if (!tr.world)
	{
		return true;
	}
	trace_t trc;
	MC_SceneTrace(&trc, from, to);
	return trc.startsolid || trc.fraction >= 0.99f;
}

// R_IsOutside on a map without inside / outside weather brushes (tr_WorldEffects.cpp): open sky straight above the
// point - nothing solid up to the sky, or the sky surface itself. The same test as the game's (bg_weather.c
// BG_WeatherPointOutside), with the world and the brush models of this view (a roof can be a func_static).
// A map without any sky surface (hoth3, t3_stamp): all of it outside, as before (MC_SkyAboveCached).
bool R_WeatherSkyAbove(const vec3_t pos)
{
	if (!tr.world)
	{
		return false;
	}
	return MC_SkyAboveCached(pos, tr.world, ri.Milliseconds(), [](const float* p)
		{
			const vec3_t start = { p[0], p[1], p[2] };
			const vec3_t end = { p[0], p[1], p[2] + 16384.0f };
			trace_t trc;
			MC_SceneTrace(&trc, start, end);
			if (trc.startsolid || trc.allsolid)
			{
				return false;
			}
			return trc.fraction >= 1.0f || (trc.surfaceFlags & SURF_SKY) != 0;
		}, []()
			{
				for (int i = 0; i < tr.world->numShaders; i++)
				{
					if (tr.world->shaders[i].surfaceFlags & SURF_SKY)
					{
						return true;
					}
				}
				return false;
			});
}

// r_meshClothWeatherWind: the map's weather wind (wind zones, constant wind - weather commands, r_we)
// blows the cloth too, outside only. 1 = as the weather says, other values scale it, 0 = off.
bool R_GetWindVector(vec3_t windVector, vec3_t atpoint);
bool R_GetWindSpeed(float& windSpeed, vec3_t atpoint);
bool R_IsOutside(vec3_t pos);
bool R_IsInsideMarked(vec3_t pos);

bool R_IsWetWeather();

// the water surface above a character standing in water: found in 12-unit steps up from its feet
static bool MC_WaterHeight(const vec3_t origin, float* z)
{
	vec3_t p;
	VectorCopy(origin, p);
	p[2] -= 16.0f;	// near the feet (the origin is at the hips)
	if (!(ri.CM_PointContents(p, 0) & (CONTENTS_WATER | CONTENTS_SLIME)))
	{
		return false;
	}
	for (int i = 0; i < 8; i++)
	{
		p[2] += 12.0f;
		if (!(ri.CM_PointContents(p, 0) & (CONTENTS_WATER | CONTENTS_SLIME)))
		{
			*z = p[2] - 6.0f;
			return true;
		}
	}
	*z = p[2];
	return true;
}

// Mesh cloth solver settings, main thread (2026-10-27, from the meshcloth author's newer branch):
//  r_meshClothXPBD      1 = XPBD solver (stiffness no longer changes with r_meshClothIter; 'stretch' works), 0 = old
//  r_meshClothXPBDIter  XPBD passes per substep (1 = same cost as the old solver)
//  r_meshClothFriction  scales every surface's friction / sfriction (1 = the config's, 0 = frictionless)
//  r_meshClothLift      -2 = each surface's 'lift', -1 = no limit, N = units a cape may rise above its attached edge
//  r_meshClothEdgeCol   1 = cloth edges are pushed off arms, fists and hilts too (no forearm through a cape)
//  r_meshClothLayers    1 = a character's cloth layers keep their order: a cape stays over a robe (0 = off;
//                       2 = as before: turned-over triangles, points far on the wrong side and cloth lying
//                       against the body are pushed too - for comparison)
//  r_meshClothBodyCarry 1 = the cloth is carried along with the body's own fast travel inside its animation,
//                       e.g. the landing of a jump: no cape thrown up over the shoulders there (0 = off)
//  r_meshClothLiftAir 1 = air from below (a fall, an updraft) and strong wind open the lift limit behind the attached
//                       edge, so a cape's hem may flip up and stream out above the shoulders (0 = closed, as before)
//  r_meshClothLiftSlope 0.3 = the lift limit slopes down from the attached edge by this much per unit of cloth
//                       length, so a cape thrown up streams out and droops instead of lying flat (0 = level)
//  r_meshClothTwistFree 540 = deg/s of the body's turn about its upright axis the cloth lags by itself; the part of
//                       a faster turn is carried along (a cape is not wound round its wearer in a spin)
//  r_meshClothTwistLag  20 = degrees the cloth may trail behind such a fast turn before it is carried: in a fast
//                       flick of the body there and back the cape trails and comes back by itself (under 0 = carried
//                       at once, wherever it is: it goes round with the body like a part of it and is back with it)
//  r_meshClothTwistCarry 1 = the part of that excess that is carried (0 = none)
//  r_meshClothShapeScale 1 = the body shapes' radii follow a character drawn far off its size (Yoda 45 %; 0 = as before)
//  r_meshClothBreezeInside 0 = no breeze where the map marks the character as inside (still air; 1 = there too)
//  r_meshClothBreeze    1 = a light, slowly wandering breeze sways hanging cloth near the camera (strength;
//                       0 = off: in still air the cloth hangs frozen). Cloth in the breeze does not sleep.
//  r_meshClothShoulders 1 = the drawn cloth is kept over what the shoulder bones carry: no shoulder plate
//                       through the cape when the arm swings back (needs r_meshClothFaceCol; 0 = off)
//  r_meshClothOverArms 1 = a cape or cloak (cloth hanging from shoulder height) lies over arms and hands: a hand
//                       put behind the back stays under it (needs r_meshClothFaceCol; 0 = off)
//  r_meshClothGarment   1 = a body part that is itself a skirt (a tube round both legs that is not cloth: an
//                       inner robe) takes no part in the body fit: stiff, it swings with the legs and shook
//                       the cloth worn over it at a run (0 = as before)
//  r_meshClothNoRoom    1 = worn cloth (a robe, a skirt, the strips under it) takes the shape its wearer's pose
//                       gives it while it has no room to hang - crouching, kneeling, sitting, lying: it is
//                       not laid crumpled on the ground round the legs (the value scales the pull; 0 = off)
//  r_meshClothCarryFloor 1 = the body carry (r_meshClothBodyCarry) takes worn cloth (a robe, a skirt, the strips
//                       under it) down only as far as it has room above the floor: it is not thrown out over
//                       the ground when its wearer drops into a crouch (0 = as before)
//  r_meshClothShown     1 = what a character's skin has switched off takes no part in its cloth: the body shapes
//                       are fitted to the switched-on surfaces only (one model, several outfits: no hidden hood
//                       or padding under a cloak), hidden cloth holds no drawn cloth; 0 = as before
//  r_meshClothWornAir   0.25 = cloth worn round the body (a robe, a skirt) catches at most this part of the
//                       travel wind: its wearer stands in the wind's way (1 = all of it, as before)
//  r_meshClothBillow    1 = a cape in the air stream of its wearer's travel fills out, most a third of the way
//                       down its length (strength; 0 = off: the travel wind only drags it straight back)
//  r_meshClothDragQuad  air resistance that grows with the square of the speed, 1/unit (0.025: a sprinting
//                       character's cape streams out behind him and flaps; 0 = linear drag only, as before)
//  r_meshClothFaceCol   1 = cloth triangles are kept out of the whole body and on their own side of it (no leg,
//                       hip or arm slipping between a coarse cape's points; replaces r_meshClothEdgeCol), 0 = off
//  r_meshClothHilt      1 = saber hilt colliders; r_meshClothHiltLen / HiltBack / HiltRadius set their size
//  r_meshClothHeld      1 = things bolted to a character (saber hilts, blasters) push its cloth, shaped from their
//                       own mesh (0 = off)
//  r_meshClothBlade     1 = lit lightsaber blades push the cloth (0 = off)
//  r_meshClothSubdiv    1 = cloth is drawn with its triangles split on a smooth curved patch, 2 = split twice
//                       (0 = off)
//  r_meshClothSettle    4 = cloth that starts over settles this many steps per 16 ms (for a cape of 200 points)
//                       over the next frames (0 = all at once in one frame, as before)
//  r_meshClothSettleCut 1 = cloth that starts over in the frame of a camera cut settles at once (0 = over the
//                       next frames there too)
//  r_meshClothResume    0 = off; N = cloth out of view for up to N ms carries on where it was instead of
//                       settling anew
//  r_meshClothTwoSide   1 = cloth drawn two-sided is lit on the side the camera sees: its inner side, where it
//                       shows, is no longer lit as if seen from outside (dark jagged patches on folded
//                       strips and robes; 0 = as before)
//  r_meshClothSubdivMean 1 = cloth drawn split (r_meshClothSubdiv): the new points take the mean of their edge's
//                       two normals, so strips and sheared cloth are not lit in patches (0 = as before)
//  r_meshClothFist      1 = for a character with a cape or cloak the fist shape lies along the hand (towards its
//                       finger bones), not along the forearm: with the wrist bent (a hand behind the back) the
//                       fingers no longer reach out of it through the cape (0 = off)
//  r_meshClothSleep     1 = cloth at rest on a character standing still stops simulating until something moves it
//  r_meshClothLimbLie   1 = cloth lying against a still arm is not thrown as 'gone through' it (0 = as before)
//  r_meshClothSleepShown 1 = cloth the skin has switched off does not keep the cloth awake (0 = as before)
//  r_meshClothSelfSub   1 = self-collision in every substep, with cloth-on-cloth friction (0 = once per step, old)
//  r_meshClothRest      1 = cloth lying on a body that holds still is left to rest by the triangle test: cloth draped
//                       round a leg is not thrown 'back to its own side', and cloth the animation partly holds is
//                       not held further off an arm than the pose drapes it (0 = off)
//  r_meshClothEase      1 = a point the shake watchdog let go comes back gently: while the pose holds it still the
//                       body's triangle test moves it by a small step per call, not at full strength (0 = off)
//  r_meshClothCalm      1 = cloth on a body that holds still comes to rest (a cape round a crouching figure): a
//                       self-collision pair that shakes loses its closing speed (not where a limb moves the
//                       cloth), and a point that only trembles in place counts as at rest (0 = off)
//  r_meshClothBendModel 0 = bend links (default), 1 = isometric (cotangent) bending
//  r_meshClothFine      2.5 = cloth that collides with itself (a cape, a cloak: 'self') and whose spacing (the median
//                       length of its edges) is under this many units counts as fine. Then, so that a fine cape is
//                       as calm as a coarse one: its loose sheets bend by their curvature (with bend model 0; bend
//                       links hold less the finer the mesh is, so a fine cape rippled), the layer rule measures a
//                       heap pose by the cloth AREA under the floor, not by the points, and its self-collision keeps
//                       two points only as far apart as the pose lays them, a touching pair losing its closing
//                       speed (a crouch crushes the cape into folds tighter than the thickness; the stored push
//                       never let it rest). 0 = off: as before
//  r_meshClothAero      1 = the air pushes each triangle (drag + lift), 0 = each point (default)
static int R_RenderJobThreads();
// SJE r_meshClothSettleCut: every view of the level, once a frame, before its cloth is prepared (see MC_ViewCut).
// 1 = cloth that starts over in the frame of a camera cut settles at once (0 = spread over the next frames there too)
static void MC_NoteView(const trRefdef_t& fd)
{
	static cvar_t* cv = nullptr;
	if (!cv)
	{
		cv = ri.Cvar_Get("r_meshClothSettleCut", "1", CVAR_ARCHIVE_ND, "Mesh cloth that starts over in the frame of a camera cut settles at once (0 = over the next frames there too)");
	}
	if (fd.rdflags & RDF_NOWORLDMODEL)
	{
		return;
	}
	MC_ViewCut(tr.frameCount, fd.time, fd.vieworg, fd.viewaxis[0], cv ? cv->integer : 1, R_RenderJobThreads());
}

static void MC_SolverParams(mcParams_t& prm)
{
	static cvar_t* xp = nullptr;
	static cvar_t* xi = nullptr;
	static cvar_t* fr = nullptr;
	static cvar_t* li = nullptr;
	static cvar_t* ec = nullptr;
	static cvar_t* fc = nullptr;
	static cvar_t* dq = nullptr;
	static cvar_t* ly = nullptr;
	static cvar_t* bcr = nullptr;
	static cvar_t* lsl = nullptr;
	static cvar_t* lai = nullptr;
	static cvar_t* twf = nullptr;
	static cvar_t* twl = nullptr;
	static cvar_t* twc = nullptr;
	static cvar_t* brz = nullptr;
	static cvar_t* bil = nullptr;
	static cvar_t* wna = nullptr;	// SJE r_meshClothWornAir
	static cvar_t* wnw = nullptr;	// SJE r_meshClothWornWind
	static cvar_t* fct = nullptr;	// SJE r_meshClothFreeCut
	static cvar_t* shn = nullptr;	// SJE r_meshClothShown
	static cvar_t* cfl = nullptr;	// SJE r_meshClothCarryFloor
	static cvar_t* nro = nullptr;	// SJE r_meshClothNoRoom
	static cvar_t* gmt = nullptr;	// SJE r_meshClothGarment
	static cvar_t* shd = nullptr;
	static cvar_t* ova = nullptr;
	static cvar_t* sl = nullptr;
	static cvar_t* llie = nullptr;	// SJE r_meshClothLimbLie
	static cvar_t* slsh = nullptr;	// SJE r_meshClothSleepShown
	static cvar_t* ss = nullptr;
	static cvar_t* calm = nullptr;
	static cvar_t* rst = nullptr;
	static cvar_t* ese = nullptr;
	static cvar_t* bm = nullptr;
	static cvar_t* fb = nullptr;
	static cvar_t* ae = nullptr;
	if (!xp)
	{
		xp = ri.Cvar_Get("r_meshClothXPBD", "1", CVAR_ARCHIVE_ND, "Mesh cloth solver: 1 XPBD (stiffness independent of substeps), 0 old projection");
		xi = ri.Cvar_Get("r_meshClothXPBDIter", "1", CVAR_ARCHIVE_ND, "Mesh cloth XPBD solver passes per substep (1-8)");
		fr = ri.Cvar_Get("r_meshClothFriction", "1", CVAR_ARCHIVE_ND, "Scales mesh cloth friction on the body and floor (0 frictionless)");
		li = ri.Cvar_Get("r_meshClothLift", "-2", CVAR_ARCHIVE_ND, "How high mesh cloth may rise above its attached edge: -2 per surface, -1 no limit, N units");
		ec = ri.Cvar_Get("r_meshClothEdgeCol", "1", CVAR_ARCHIVE_ND, "Mesh cloth edges collide with arms, fists and saber hilts (1 on, 0 off)");
		fc = ri.Cvar_Get("r_meshClothFaceCol", "1", CVAR_ARCHIVE_ND, "Mesh cloth triangles collide with the whole body (1 on, 0 off)");
		dq = ri.Cvar_Get("r_meshClothDragQuad", "0.025", CVAR_ARCHIVE_ND, "Mesh cloth air resistance that grows with the square of the speed (capes stream out when running); 0 off");
		ly = ri.Cvar_Get("r_meshClothLayers", "1", CVAR_ARCHIVE_ND, "A character's mesh cloth layers keep their order (a cape stays over a robe); 0 off, 2 without the body tests (comparison)");
		bcr = ri.Cvar_Get("r_meshClothBodyCarry", "1", CVAR_ARCHIVE_ND, "The mesh cloth is carried along with the body's own fast travel inside its animation (the landing of a jump); 0 off");
		lsl = ri.Cvar_Get("r_meshClothLiftSlope", "0.3", CVAR_ARCHIVE_ND, "The mesh cloth's lift limit drops by this much per unit of cloth length from the attached edge (no flat sheet at shoulder height in a jump); 0 level");
		lai = ri.Cvar_Get("r_meshClothLiftAir", "1", CVAR_ARCHIVE_ND, "Air from below (a fall, an updraft) and strong wind open the mesh cloth's lift limit behind the attached edge, so a cape's hem may flip up; 0 closed");
		twf = ri.Cvar_Get("r_meshClothTwistFree", "540", CVAR_ARCHIVE_ND, "Degrees per second of the body's turn the mesh cloth lags by itself; a faster turn's excess is carried along");
		twl = ri.Cvar_Get("r_meshClothTwistLag", "20", CVAR_ARCHIVE_ND, "Degrees the mesh cloth may trail behind a fast turn before it is carried along; under 0 at once, wherever the cloth is");
		twc = ri.Cvar_Get("r_meshClothTwistCarry", "1", CVAR_ARCHIVE_ND, "The part of a fast turn's excess the mesh cloth is carried along by; 0 none");
		brz = ri.Cvar_Get("r_meshClothBreeze", "1", CVAR_ARCHIVE_ND, "A light, slowly wandering breeze sways hanging mesh cloth near the camera (strength); 0 off");
		bil = ri.Cvar_Get("r_meshClothBillow", "1", CVAR_ARCHIVE_ND, "Mesh cloth fills out in the air stream of its wearer's travel, most a third of the way down its length (strength); 0 off");
		wna = ri.Cvar_Get("r_meshClothWornAir", "0.25", CVAR_ARCHIVE_ND, "Mesh cloth worn round the body (a robe, a skirt) catches at most this part of the travel wind; 1 = all of it, as before");
		wnw = ri.Cvar_Get("r_meshClothWornWind", "1", CVAR_ARCHIVE_ND, "Mesh cloth worn round the body (a robe, a skirt) catches up to this part of the WIND (weather, fans); its share rises from r_meshClothWornAir with the wind's part of the air against the wearer (0 = as r_meshClothWornAir)");
		fct = ri.Cvar_Get("r_meshClothFreeCut", "1", CVAR_ARCHIVE_ND, "A free mesh cloth cape (r_meshClothFree) keeps the cut it has while its wearer stands, instead of taking its lengths from the animated mesh of the moment: 1 = in wind, 2 = always (0 = as before)");
		shn = ri.Cvar_Get("r_meshClothShown", "1", CVAR_ARCHIVE_ND, "Mesh cloth: what a character's skin has switched off takes no part - body shapes fitted to the switched-on surfaces only, hidden cloth holds no drawn cloth; 0 = as before");
		cfl = ri.Cvar_Get("r_meshClothCarryFloor", "1", CVAR_ARCHIVE_ND, "Mesh cloth: the body carry takes worn cloth (a robe, a skirt, strips under it) down only as far as it has room above the floor, so it is not thrown out over the ground when its wearer drops into a crouch; 0 = as before");
		nro = ri.Cvar_Get("r_meshClothNoRoom", "1", CVAR_ARCHIVE_ND, "Mesh cloth worn round the body (a robe, a skirt, strips under it) takes the shape its wearer's pose gives it while it has no room to hang (crouching, kneeling, sitting, lying); the value scales the pull, 0 = off");
		gmt = ri.Cvar_Get("r_meshClothGarment", "1", CVAR_ARCHIVE_ND, "Mesh cloth: a body part that is itself a skirt (a tube round both legs that is not cloth, an inner robe) takes no part in the body fit - stiff, it swings with the legs and shook the cloth worn over it at a run; 0 = as before");
		shd = ri.Cvar_Get("r_meshClothShoulders", "1", CVAR_ARCHIVE_ND, "Mesh cloth: the drawn cloth is kept over what the shoulder bones carry (no shoulder plate through a cape); 0 off");
		ova = ri.Cvar_Get("r_meshClothOverArms", "1", CVAR_ARCHIVE_ND, "Mesh cloth: a cape or cloak (hanging from shoulder height) lies over arms and hands, e.g. a hand behind the back; 0 off");
		sl = ri.Cvar_Get("r_meshClothSleep", "1", CVAR_ARCHIVE_ND, "Mesh cloth at rest sleeps until the pose, body, wind or a blast moves it (1 on, 0 off)");
		llie = ri.Cvar_Get("r_meshClothLimbLie", "1", CVAR_ARCHIVE_ND, "Mesh cloth: cloth lying against a still arm is not thrown as gone through it (1 on, 0 off)");
		slsh = ri.Cvar_Get("r_meshClothSleepShown", "1", CVAR_ARCHIVE_ND, "Mesh cloth: cloth the skin has switched off does not keep the cloth awake (1 on, 0 off)");
		ss = ri.Cvar_Get("r_meshClothSelfSub", "1", CVAR_ARCHIVE_ND, "Mesh cloth self-collision in every substep with cloth-on-cloth friction (1 on, 0 once per step)");
		calm = ri.Cvar_Get("r_meshClothCalm", "1", CVAR_ARCHIVE_ND, "Mesh cloth on a body that holds still comes to rest: self-collision pairs that shake lose their closing speed, points trembling in place count as at rest; 0 off");
		rst = ri.Cvar_Get("r_meshClothRest", "1", CVAR_ARCHIVE_ND, "Mesh cloth lying on a body that holds still is left to rest by the triangle test (no throw back to the animated side for cloth draped round a shape, a collar not held off the arm further than the pose has it); 0 off");
		ese = ri.Cvar_Get("r_meshClothEase", "1", CVAR_ARCHIVE_ND, "Mesh cloth: a point the shake watchdog let go comes back gently while the pose holds it still (no throw of several units every few seconds where two body shapes dispute a piece of cloth); 0 off");
		bm = ri.Cvar_Get("r_meshClothBendModel", "0", CVAR_ARCHIVE_ND, "Mesh cloth bending: 0 bend links, 1 isometric (cotangent) bending");
		fb = ri.Cvar_Get("r_meshClothFine", "2.5", CVAR_ARCHIVE_ND, "Mesh cloth: self-colliding cloth (a cape, a cloak) whose spacing (median edge length, units) is under this counts as fine: its loose sheets bend by their curvature (bend links hold less the finer the mesh is), the layer rule measures a heap pose by cloth area, and its self-collision keeps two points only as far apart as the pose lays them, a touching pair losing its closing speed; 0 off");
		ae = ri.Cvar_Get("r_meshClothAero", "0", CVAR_ARCHIVE_ND, "Mesh cloth air: 0 per point, 1 per triangle (drag + lift)");
		mc_fist = ri.Cvar_Get("r_meshClothFist", "1", CVAR_ARCHIVE_ND, "Mesh cloth: the fist shape lies along the hand (towards its finger bones), not along the forearm, so the fingers of a bent hand stay under a cape lying over it; 0 off");
		mc_subdivMean = ri.Cvar_Get("r_meshClothSubdivMean", "1", CVAR_ARCHIVE_ND, "Mesh cloth drawn split (r_meshClothSubdiv): the new points take the mean of their edge's two normals - even shading on strips and sheared cloth; 0 = the curved patch's own normal, as before");
		mc_twoSide = ri.Cvar_Get("r_meshClothTwoSide", "1", CVAR_ARCHIVE_ND, "Mesh cloth drawn two-sided is lit on the side the camera sees (no dark patches where its inner side shows); 0 = as before");
		mc_hilt = ri.Cvar_Get("r_meshClothHilt", "1", CVAR_ARCHIVE_ND, "Saber hilts push mesh cloth (1 on, 0 off)");
		mc_hiltLen = ri.Cvar_Get("r_meshClothHiltLen", "9", CVAR_ARCHIVE_ND, "Mesh cloth hilt collider length in front of the fist");
		mc_hiltBack = ri.Cvar_Get("r_meshClothHiltBack", "4", CVAR_ARCHIVE_ND, "Mesh cloth hilt collider length behind the fist");
		mc_hiltRadius = ri.Cvar_Get("r_meshClothHiltRadius", "1.6", CVAR_ARCHIVE_ND, "Mesh cloth hilt collider thickness");
	}
	prm.xpbd = xp ? xp->integer : 0;
	prm.xpbdIters = xi ? xi->integer : 1;
	prm.frictionScale = fr && fr->value > 0.0f ? fr->value : 0.0f;
	prm.liftLimit = li ? li->value : -2.0f;
	prm.edgeCol = ec ? ec->integer : 0;
	prm.faceCol = fc ? fc->integer : 0;
	prm.dragQuad = dq && dq->value > 0.0f ? dq->value : 0.0f;
	prm.layers = ly ? ly->integer : 0;
	prm.bodyCarry = bcr ? bcr->value : 1.0f;
	prm.liftSlope = lsl ? lsl->value : 0.3f;
	prm.liftAir = lai ? lai->value : 1.0f;
	{
		// SJE r_meshClothResume: cloth not simulated for up to this many ms (its character was out of view) carries
		// on where it was instead of settling anew from the pose (0 = off, as before)
		static cvar_t* rsm = nullptr;
		if (!rsm)
		{
			rsm = ri.Cvar_Get("r_meshClothResume", "0", CVAR_ARCHIVE_ND, "Mesh cloth out of view for up to this many ms carries on where it was instead of settling anew; 0 off");
		}
		prm.resumeMs = rsm ? rsm->integer : 0;
	}
	{
		// SJE r_meshClothSettle: cloth that starts over settles a few steps per frame instead of all 40 in one frame
		// (this many per 16 ms for a cape of 200 points; 0 = all at once, as before). See mcParams_t::settle.
		static cvar_t* stl = nullptr;
		if (!stl)
		{
			stl = ri.Cvar_Get("r_meshClothSettle", "4", CVAR_ARCHIVE_ND, "Mesh cloth that starts over settles this many steps per 16 ms (for a cape of 200 points) over the next frames; 0 = all at once in one frame");
		}
		prm.settle = stl ? stl->value : 0.0f;
		prm.settleJobs = R_RenderJobThreads();
	}
	prm.twistFree = twf && twf->value > 0.0f ? twf->value : 540.0f;
	prm.twistLag = twl ? twl->value : 20.0f;
	prm.twistCarry = twc ? twc->value : 1.0f;
	prm.breeze = brz && brz->value > 0.0f ? brz->value : 0.0f;
	prm.billow = bil && bil->value > 0.0f ? bil->value : 0.0f;
	prm.wornAir = wna ? (wna->value > 0.0f ? (wna->value < 1.0f ? wna->value : 1.0f) : 0.0f) : 0.25f;
	prm.wornWind = wnw ? wnw->value : 0.0f;
	prm.freeCut = fct ? fct->value : 0.0f;
	prm.shown = shn ? shn->integer : 1;
	prm.carryFloor = cfl ? cfl->integer : 1;
	prm.noRoom = nro ? (nro->value > 0.0f ? (nro->value < 8.0f ? nro->value : 8.0f) : 0.0f) : 1.0f;
	prm.garment = gmt ? gmt->integer : 1;
	prm.shoulders = shd ? shd->integer : 1;
	prm.overArms = ova ? ova->integer : 1;
	{	// SJE r_meshClothInside
		static cvar_t* ins = nullptr;
		if (!ins)
		{
			ins = ri.Cvar_Get("r_meshClothInside", "1", CVAR_ARCHIVE_ND, "In strong wind, loose layers the model has under worn cloth (tunic strips under a robe) stay inside it (0 off)");
		}
		prm.inside = ins->integer;
	}
	prm.sleep = sl ? sl->integer : 0;
	prm.limbLie = llie ? llie->integer : 1;
	{	// SJE r_meshClothBlastGain (MC_Blast, from the renderer commands; read here once a frame)
		static cvar_t* bgc = nullptr;
		if (!bgc)
		{
			bgc = ri.Cvar_Get("r_meshClothBlastGain", "3", CVAR_ARCHIVE_ND, "Mesh cloth: how hard explosions blow capes and robes (3; 1 = the old strength, 0 = off)");
		}
		MC_SetBlastGain(bgc ? bgc->value : 3.0f);
	}
	{	// SJE r_meshClothArmGap
		static cvar_t* agc = nullptr;
		if (!agc)
		{
			agc = ri.Cvar_Get("r_meshClothArmGap", "1", CVAR_ARCHIVE_ND, "1 = mesh cloth lines with 'armgap G' (a cloak over the arms) are kept G units further off the arms and pushed out harder; 0 = ignored");
		}
		prm.armGap = agc ? agc->integer : 1;
	}
	prm.sleepShown = slsh ? slsh->integer : 1;
	prm.selfSub = ss ? ss->integer : 0;
	prm.calm = calm ? calm->integer : 1;
	prm.rest = rst ? rst->integer : 1;
	prm.ease = ese ? ese->integer : 1;
	prm.bendModel = bm ? bm->integer : 0;
	prm.fine = fb ? fb->value : 2.5f;
	prm.aero = ae ? ae->integer : 0;
}

// SJE r_meshClothLevelWind (1 = on, other values scale it, 0 = off): a cloth wind for one map, from its line in
// ext_data/meshcloth_wind.dat (tr_meshcloth.h MC_LevelWindParse) - for maps whose wind is not in their weather (a train
// whose scenery moves past). Read when the world changes. Returns true when the line says "only" (no weather wind there).
static bool MC_LevelWind(const trRefEntity_t* ent, const void* key, const int timeMs, mcParams_t& prm)
{
	static cvar_t* lw = nullptr;
	static char mapName[MAX_QPATH] = "";
	static mcLevelWind_t line;
	if (!lw)
	{
		lw = ri.Cvar_Get("r_meshClothLevelWind", "1", CVAR_ARCHIVE_ND, "Per-map cloth wind from ext_data/meshcloth_wind.dat (1 as written, 0 off)");
	}
	if (Q_stricmp(mapName, tr.world->name))
	{
		Q_strncpyz(mapName, tr.world->name, sizeof(mapName));
		char* buf = nullptr;
		const long len = ri.FS_ReadFile("ext_data/meshcloth_wind.dat", reinterpret_cast<void**>(&buf));
		MC_LevelWindParse(len > 0 && buf ? buf : "", tr.world->name, &line);
		if (buf)
		{
			ri.FS_FreeFile(buf);
		}
		if (line.found)
		{
			ri.Printf(PRINT_ALL, "Mesh cloth: level wind %.0f %.0f %.0f%s%s for %s\n", line.wind[0], line.wind[1], line.wind[2],
				line.outside ? " outside" : "", line.only ? " only" : "", tr.world->name);
		}
	}
	if (!line.found || lw->value <= 0.0f)
	{
		return false;
	}
	float k = lw->value;
	if (line.outside)
	{
		vec3_t org;
		VectorCopy(ent->e.origin, org);
		vec3_t up;
		VectorCopy(org, up);
		up[2] += 32.0f;	// or at the shoulders: an inside volume can reach a little above a roof (MC_WeatherWind)
		k *= MC_StrongWindOutside(key, timeMs, R_IsOutside(org) || R_IsOutside(up));	// the game's outside test, eased
	}
	VectorMA(prm.wind, k, line.wind, prm.wind);
	if (line.gust >= 0.0f)
	{
		prm.gust = line.gust;
	}
	return line.only != 0;
}

// The weather on one character's cloth (key: its bone cache, the cloth's own key), main thread:
//  r_meshClothWeatherWind  the map's wind, outside only; fades in and out over ~0.4 s at a shelter edge
//  r_meshClothWater        in water: heavy drag, the cloth floats up a little (strength; 0 = off)
//  r_meshClothRain         outside in rain the cloth soaks and gets heavier, then dries (0 = off)
// SJE r_meshClothBreezeInside: no breeze where the map marks the character as inside (its weather volumes): still
// air indoors. A cape that keeps swaying in a room is a fault players notice. A map without
// such volumes keeps the breeze everywhere (its outside test says nothing about rooms). 1 = breeze inside too.
static void MC_BreezeInside(const trRefEntity_t* ent, mcParams_t& prm)
{
	static cvar_t* bi = nullptr;
	if (!bi)
	{
		bi = ri.Cvar_Get("r_meshClothBreezeInside", "0", CVAR_ARCHIVE_ND, "0 = no breeze on mesh cloth where the map marks the character as inside (still air); 1 = breeze there too");
	}
	if (!(prm.breeze > 0.0f) || !bi || bi->value > 0.0f || !tr.world || (s_mcRefdef->rdflags & RDF_NOWORLDMODEL))
	{
		return;
	}
	vec3_t pos;
	VectorCopy(ent->e.origin, pos);
	pos[2] += 32.0f;	// the body, not the floor it stands on
	if (R_IsInsideMarked(pos))
	{
		prm.breeze = 0.0f;
	}
}

// SJE r_meshClothShapeScale: the fitted body shapes (MC_BodyShapesPose) move with the bone matrices, which carry
// the size the game draws a character at (the NPC's 'scale'), but keep the radius fitted on the model's own mesh.
// Yoda is drawn at 45 %: his shapes were more than twice as thick as his body and pushed his robe out like a bell,
// with or without wind. The radii are scaled with the model where it is drawn more than MC_SHAPE_SCALE_OFF off its
// size; the main characters (Vader 113 %, Dooku 107 %, Kylo 105 %, Sidious 96 %) keep their shapes as tuned.
static const float MC_SHAPE_SCALE_OFF = 0.2f;
static cvar_t* s_mcShapeScaleCv = nullptr;	// r_meshClothShapeScale (made by MC_ShapeScaleCvar, read by MC_ShapeScale and the nearby-characters list)
// the factor itself: the size the entity is drawn at where it is more than MC_SHAPE_SCALE_OFF off, else 1
static float MC_ShapeScaleOf(const trRefEntity_t* ent)
{
	float s = ent->e.modelScale[0];
	if (ent->e.modelScale[1] > s) s = ent->e.modelScale[1];
	if (ent->e.modelScale[2] > s) s = ent->e.modelScale[2];
	return s <= 0.0f || fabsf(s - 1.0f) <= MC_SHAPE_SCALE_OFF ? 1.0f : s;
}
// made on the main thread (RB_MeshClothPrepare): MC_ShapeScale runs on the job workers, and two of them making the
// cvar at once (the first frame with two caped characters) took the same free cvar slot twice - the cvar list then
// ran in a circle: the game hung, and the next config write (Cvar_Sort) crashed. 2026-12-10
static void MC_ShapeScaleCvar()
{
	if (!s_mcShapeScaleCv)
	{
		s_mcShapeScaleCv = ri.Cvar_Get("r_meshClothShapeScale", "1", CVAR_ARCHIVE_ND, "1 = the mesh cloth's body shapes follow a character drawn far off its size (Yoda); 0 = as before");
	}
}

static void MC_ShapeScale(const trRefEntity_t* ent, mcCapsule_t* c, const int n)
{
	const cvar_t* ss = s_mcShapeScaleCv;	// (made by MC_ShapeScaleCvar: this runs on the job workers)
	if (!ss || ss->value <= 0.0f || n <= 0)
	{
		return;
	}
	const float s = MC_ShapeScaleOf(ent);
	if (s == 1.0f)
	{
		return;	// not scaled (0 = the model's own size) or close to it
	}
	for (int i = 0; i < n; i++)
	{
		c[i].r *= s;
	}
}

static void MC_WeatherWind(const trRefEntity_t* ent, const void* key, const int timeMs, mcParams_t& prm)
{
	// r_meshClothFlutter: wind ripples across the cloth (tr_meshcloth.cpp Step), for any wind
	static cvar_t* fl = nullptr;
	if (!fl)
	{
		fl = ri.Cvar_Get("r_meshClothFlutter", "0.35", CVAR_ARCHIVE_ND, "Wind ripples across mesh cloth: 0 even push .. 1 strong flapping");
	}
	prm.flutter = fl ? fl->value : 0.0f;

	static cvar_t* cv = nullptr;
	static cvar_t* wa = nullptr;
	static cvar_t* ra = nullptr;
	if (!cv)
	{
		cv = ri.Cvar_Get("r_meshClothWeatherWind", "1", CVAR_ARCHIVE_ND, "Weather wind blows mesh cloth (outside): 1 as the weather says, 0 off");
		wa = ri.Cvar_Get("r_meshClothWater", "1", CVAR_ARCHIVE_ND, "Mesh cloth in water: drag and floating (strength, 0 off)");
		ra = ri.Cvar_Get("r_meshClothRain", "1", CVAR_ARCHIVE_ND, "Mesh cloth soaks in the rain and gets heavier (strength, 0 off)");
	}
	if (!tr.world || (s_mcRefdef->rdflags & RDF_NOWORLDMODEL))
	{
		return;
	}
	vec3_t pos;
	VectorCopy(ent->e.origin, pos);
	pos[2] += 32.0f;	// the body, not the floor it stands on
	const bool outside = R_IsOutside(pos);

	float wetTarget = 0.0f;
	float waterZ = 0.0f;
	if (wa->value > 0.0f && MC_WaterHeight(ent->e.origin, &waterZ))
	{
		prm.water = 1;
		prm.waterZ = waterZ;
		prm.waterDrag = 6.0f * wa->value;
		wetTarget = 2.0f;
	}
	else if (ra->value > 0.0f && outside && R_IsWetWeather())
	{
		wetTarget = 1.0f;
	}
	float outsideF = 0.0f, wet = 0.0f;
	MC_WeatherState(key, timeMs, outside, wetTarget, &outsideF, &wet);
	prm.wet = ra->value > 0.0f ? wet * ra->value : 0.0f;

	// SJE r_meshClothLevelWind: this map's own cloth wind (ext_data/meshcloth_wind.dat); "only" there = no weather wind
	if (MC_LevelWind(ent, key, timeMs, prm) || cv->value <= 0.0f)
	{
		return;
	}
	vec3_t dir;
	float speed = 0.0f;
	// SJE r_meshClothStrongWind (1 = on, 0 = off): strong wind, over MC_STRONG_WIND - where the game braces its characters
	// against it (bg_panimate.cpp TorsoAgainstWindTest) - by the game's own test: R_GetWindSpeed and R_IsOutside at the
	// character's origin (not 32 units up), standing, jumping or falling alike; at a strength the cloth takes without being
	// torn into strips (MC_StrongWindSpeed). Weaker wind stays as it was.
	static cvar_t* sw = nullptr;
	if (!sw)
	{
		sw = ri.Cvar_Get("r_meshClothStrongWind", "1", CVAR_ARCHIVE_ND, "Strong weather wind (where characters brace against it) blows mesh cloth by the game's outside test, without tearing it (0 = as weak wind)");
	}
	if (sw->integer)
	{
		vec3_t org;
		VectorCopy(ent->e.origin, org);
		if (R_GetWindSpeed(speed, org) && speed > MC_STRONG_WIND)
		{
			// outside at the origin (the game's test) or at the shoulders, 32 units up: a map's inside volume can reach a
			// little above the roof it ends under - t1_rail's car interiors end at the height of the car roofs, so on a
			// roof the origin was inside and the cape hung still a few steps off the crates)
			const float outG = MC_StrongWindOutside(key, timeMs, R_IsOutside(org) || outside);
			if (outG > 0.0f && R_GetWindVector(dir, org))
			{
				VectorMA(prm.wind, MC_StrongWindSpeed(speed, prm.wet) * cv->value * outG, dir, prm.wind);
			}
			return;
		}
	}
	if (outsideF <= 0.0f)
	{
		return;
	}
	if (!R_GetWindVector(dir, pos) || !R_GetWindSpeed(speed, pos) || speed <= 0.0f)
	{
		return;
	}
	VectorMA(prm.wind, speed * cv->value * outsideF, dir, prm.wind);
}

// SJE r_meshClothCarried (bits; 3 = both, 0 = as before): things a character carries that the game draws as models of their
// own - a gun in a holster on the hip or the back (cg_holster.cpp) - lit from the character's origin (RF_LIGHTING_ORIGIN,
// lightingOrigin copied from the origin the character is drawn at). r_meshClothOthers took every such model for a character
// standing there: a body 12 units round and 40 high about a holster on the hip or the back, inside its wearer, pushed the
// wearer's cape about, and the gun itself was no shape at all: the cape went through it. Bit 1: such a thing is no other
// character. Bit 2: it pushes its wearer's cloth like a thing bolted to it (r_meshClothHeld): shapes fitted from its own
// mesh, placed where it is drawn. Main thread.
static int MC_CarriedBits()
{
	static cvar_t* cc = nullptr;
	if (!cc)
	{
		cc = ri.Cvar_Get("r_meshClothCarried", "3", CVAR_ARCHIVE_ND, "Things a character carries drawn as models of their own (holstered guns): 1 = not taken for other characters, 2 = they push the cloth, 3 = both, 0 = off");
	}
	return cc->integer;
}

// is e a model lit from the point org (drawn on the character standing there)?
static bool MC_LitFrom(const trRefEntity_t* e, const float* org)
{
	if (e->e.reType != RT_MODEL || !e->e.ghoul2 || !(e->e.renderfx & RF_LIGHTING_ORIGIN))
	{
		return false;
	}
	vec3_t d;
	VectorSubtract(e->e.lightingOrigin, org, d);
	return DotProduct(d, d) < 1e-4f;
}

// is e a thing carried by another model of the scene (lit from that model's origin, not from its own)?
static bool MC_IsCarried(const trRefdef_t* rd, const trRefEntity_t* e)
{
	if (!(MC_CarriedBits() & 1) || !(e->e.renderfx & RF_LIGHTING_ORIGIN) || MC_LitFrom(e, e->e.origin))
	{
		return false;
	}
	for (int i = 0; i < rd->num_entities; i++)
	{
		const trRefEntity_t* o = &rd->entities[i];
		if (o != e && o->e.reType == RT_MODEL && o->e.ghoul2 && o->e.ghoul2 != e->e.ghoul2 && MC_LitFrom(e, o->e.origin))
		{
			return true;
		}
	}
	return false;
}

// bit 2: the shapes of the things this character carries, from each one's own mesh (MC_HeldFit), where it is drawn
static int MC_CarriedShapes(const trRefdef_t* rd, const trRefEntity_t* ent, mcCapsule_t* out)
{
	if (!(MC_CarriedBits() & 2) || !rd || (rd->rdflags & RDF_NOWORLDMODEL) || !ent->e.ghoul2)
	{
		return 0;
	}
	int n = 0;
	for (int i = 0; i < rd->num_entities && n < MC_MAX_CARRIED; i++)
	{
		const trRefEntity_t* e = &rd->entities[i];
		if (e == ent || e->e.ghoul2 == ent->e.ghoul2 || !MC_LitFrom(e, ent->e.origin) || MC_LitFrom(e, e->e.origin))
		{
			continue;	// not drawn on this character, or a drawing of a character itself
		}
		CGhoul2Info_v& g2 = *((CGhoul2Info_v*)e->e.ghoul2);
		if (!g2.IsValid() || !g2.size() || !g2[0].currentModel || !g2[0].mBoneCache)
		{
			continue;	// (the bone matrices are there once the thing has been drawn)
		}
		const mdxmHeader_t* mdxm = g2[0].currentModel->mdxm;
		if (!mdxm)
		{
			continue;
		}
		// posed by its own bone matrices (a model's root bone is turned against the world) and placed where it is drawn
		n += MC_HeldShapesPose(MC_HeldFit(mdxm), MC_BoneFn, g2[0].mBoneCache, e->e.origin, e->e.axis, out + n, MC_MAX_CARRIED - n);
	}
	return n;
}

// 2026-12-22 r_holsterPhysics: what a thing that hangs on him has to give way to
struct mcWearer_t
{
	mcCapsule_t	body[7 + 96];	// his spine, neck and legs, and his fitted body if he wears cloth
	int			num;
	vec3_t		up, side;		// along his spine, across his hips
	bool		worn;			// a kama hangs on him
	float		scale;
};
static bool MC_ToolWearer(const trRefEntity_t* o, const int timeMs, mcWearer_t& w)
{
	CGhoul2Info_v& og = *((CGhoul2Info_v*)o->e.ghoul2);
	if (!og.IsValid() || !og.size() || !og[0].mBoneCache || !og[0].mBoneCache->header)
	{
		return false;
	}
	CBoneCache* bones = og[0].mBoneCache;
	const mcBoneLookup_t* lk = MC_Lookup(bones->header);
	w.num = 0;
	for (int k = 0; k < 7; k++)
	{
		if (lk->idx[k][0] < 0 || lk->idx[k][1] < 0)
		{
			return false;	// (no man: a droid, a creature)
		}
		for (int end = 0; end < 2; end++)
		{
			const int bi = lk->idx[k][end];
			const float (*m)[4] = MC_BoneFn(bones, bi);
			const mdxaBone_t& bp = MC_Skel(bones->header, bi)->BasePoseMat;
			float* out = end ? w.body[k].b : w.body[k].a;
			VectorCopy(o->e.origin, out);
			for (int r = 0; r < 3; r++)
			{
				const float l = m[r][0] * bp.matrix[0][3] + m[r][1] * bp.matrix[1][3] + m[r][2] * bp.matrix[2][3] + m[r][3];
				VectorMA(out, l, o->e.axis[r], out);
			}
		}
		w.body[k].r = mcColliderRadius[k];
		w.body[k].hard = 0;
		w.body[k].carried = 0;
		w.num++;
	}
	w.scale = MC_ShapeScaleOf(o);
	const void* fit = MC_ToolBodyFit(o->e.ghoul2, bones->header, timeMs, &w.worn);
	if (fit)
	{
		w.num += MC_BodyShapesPose(fit, MC_BoneFn, bones, o->e.origin, o->e.axis, w.body + w.num, 96);
	}
	for (int k = 0; k < w.num; k++)
	{
		w.body[k].r *= w.scale;
	}
	VectorSubtract(w.body[0].b, w.body[0].a, w.up);
	VectorSubtract(w.body[3].a, w.body[5].a, w.side);
	if (VectorNormalize(w.up) < 0.1f)
	{
		return false;
	}
	VectorMA(w.side, -DotProduct(w.side, w.up), w.up, w.side);
	return VectorNormalize(w.side) >= 0.1f;
}

static bool MC_HolsterPhysics(const trRefdef_t* rd)
{
	static cvar_t* hp = nullptr;
	if (!hp)
	{
		hp = ri.Cvar_Get("r_holsterPhysics", "1", CVAR_ARCHIVE_ND, "A gun or a saber in its holster swings and the legs push it aside: 1 = on, 0 = off (fixed to the hip bone)");
	}
	return hp->integer && rd && !(rd->rdflags & RDF_NOWORLDMODEL);
}

// is this bolt of a character one of his saber holsters (on, before or behind a hip, on the back, on the chest)?
static bool MC_HolsterBolt(const CGhoul2Info& body, const int boltNum)
{
	const mdxmHeader_t* mdxm = body.currentModel ? body.currentModel->mdxm : nullptr;
	if (!mdxm || boltNum < 0 || boltNum >= static_cast<int>(body.mBltlist.size()))
	{
		return false;
	}
	const int s = body.mBltlist[boltNum].surfaceNumber;
	if (s < 0 || s >= mdxm->numSurfaces)
	{
		return false;
	}
	const auto ho = reinterpret_cast<const mdxmHierarchyOffsets_t*>(reinterpret_cast<const byte*>(mdxm) + sizeof(mdxmHeader_t));
	const char* name = reinterpret_cast<const mdxmSurfHierarchy_t*>(reinterpret_cast<const byte*>(ho) + ho->offsets[s])->name;
	return !Q_stricmpn(name, "*hip_", 5) || !Q_stricmp(name, "*back") || !Q_stricmpn(name, "*lchest_", 8) || !Q_stricmpn(name, "*uchest_", 8);
}

// ... a holstered saber that is bolted to the character (singleplayer; in multiplayer it is a model of its own and goes with
// the guns, R_HolsteredGuns): the same for the root of its bones. Called right after it was hung on its bolt, for every view.
static void R_HolsteredSaber(const trRefEntity_t* ent, CGhoul2Info_v& ghoul2, const int index, const trRefdef_t* rd)
{
	CGhoul2Info& tool = ghoul2[index];
	if (tool.mModelBoltLink == -1 || (tool.mModelBoltLink >> MODEL_SHIFT & MODEL_AND) != 0 || !tool.mBoneCache || !tool.currentModel
		|| !MC_HolsterBolt(ghoul2[0], tool.mModelBoltLink >> BOLT_SHIFT & BOLT_AND) || !MC_HolsterPhysics(rd))
	{
		return;
	}
	vec3_t d;
	VectorSubtract(ent->e.origin, rd->vieworg, d);
	const mdxmHeader_t* mdxm = tool.currentModel->mdxm;
	static mcWearer_t w;
	if (!mdxm || DotProduct(d, d) > 1500.0f * 1500.0f || !MC_ToolWearer(ent, rd->time, w))
	{
		return;
	}
	CBoneCache* bc = tool.mBoneCache;
	bc->mSmoothingActive = false;	// (its place comes from the body's smoothed bones; the swing must not go into the next picture's smoothing)
	mcCapsule_t shapes[MC_MAX_CARRIED];
	const int n = MC_HeldShapesPose(MC_HeldFit(mdxm), MC_BoneFn, bc, ent->e.origin, ent->e.axis, shapes, MC_MAX_CARRIED);
	vec3_t pivot, move, rot[3];
	if (n < 1 || !MC_ToolStep(ent->e.ghoul2, mdxm, index, rd->time, w.body, w.num, shapes, n, w.up, w.side, w.worn, w.scale, pivot, move, rot))
	{
		return;
	}
	// the same move in the character's own space
	mdxaBone_t m;
	vec3_t at;
	VectorCopy(ent->e.origin, at);
	MC_ToolPoint(pivot, move, rot, at);
	VectorSubtract(at, ent->e.origin, at);
	for (int r = 0; r < 3; r++)
	{
		const float inv = 1.0f / DotProduct(ent->e.axis[r], ent->e.axis[r]);
		for (int c = 0; c < 3; c++)
		{
			const vec3_t turned = { DotProduct(rot[0], ent->e.axis[c]), DotProduct(rot[1], ent->e.axis[c]), DotProduct(rot[2], ent->e.axis[c]) };
			m.matrix[r][c] = DotProduct(ent->e.axis[r], turned) * inv;
		}
		m.matrix[r][3] = DotProduct(ent->e.axis[r], at) * inv;
	}
	bc->MoveRoot(m);
}

// 2026-12-22 r_holsterPhysics (1 = on, 0 = off): a gun in its holster, drawn by the cgame as a model of its own, was fixed to
// the hip bone: a leg went into it in a run, and a kama between the two had no room and came through one of them. It now
// hangs on its upper end, lags and swings a little, and the legs push it aside (MC_ToolStep, tr_meshcloth_tools.inl). The
// model is moved in the scene's own list, once per scene, before the cloth takes its shapes from there (MC_CarriedShapes).
// Multiplayer draws a holstered saber the same way; singleplayer bolts it to the body: R_HolsteredSaber. Main thread.
void R_HolsteredGuns(trRefdef_t* rd)
{
	if (!rd || !rd->entities || !MC_HolsterPhysics(rd))
	{
		return;
	}
	struct moved_t { const trRefEntity_t* e; int time; vec3_t origin; };
	static std::vector<moved_t> moved;	// another view of the same scene must not move it twice
	if (!moved.empty() && moved[0].time != rd->time)
	{
		moved.clear();
	}
	for (int i = 0; i < rd->num_entities; i++)
	{
		trRefEntity_t* e = &rd->entities[i];
		if (e->e.reType != RT_MODEL || !e->e.ghoul2 || !(e->e.renderfx & RF_LIGHTING_ORIGIN) || MC_LitFrom(e, e->e.origin))
		{
			continue;
		}
		vec3_t d;
		VectorSubtract(e->e.origin, rd->vieworg, d);
		if (DotProduct(d, d) > 1500.0f * 1500.0f)
		{
			continue;	// too far away to be seen
		}
		size_t at = 0;
		while (at < moved.size() && moved[at].e != e)
		{
			at++;
		}
		if (at < moved.size() && VectorCompare(moved[at].origin, e->e.origin))
		{
			continue;
		}
		CGhoul2Info_v& g2 = *((CGhoul2Info_v*)e->e.ghoul2);
		if (!g2.IsValid() || !g2.size() || !g2[0].currentModel || !g2[0].mBoneCache)
		{
			continue;	// (the bone matrices are there once the thing has been drawn)
		}
		const mdxmHeader_t* mdxm = g2[0].currentModel->mdxm;
		if (!mdxm)
		{
			continue;
		}
		// whose is it
		const trRefEntity_t* o = nullptr;
		for (int j = 0; j < rd->num_entities && !o; j++)
		{
			const trRefEntity_t* c = &rd->entities[j];
			if (c != e && c->e.reType == RT_MODEL && c->e.ghoul2 && c->e.ghoul2 != e->e.ghoul2 && MC_LitFrom(e, c->e.origin))
			{
				o = c;
			}
		}
		if (!o)
		{
			continue;
		}
		static mcWearer_t w;
		if (!MC_ToolWearer(o, rd->time, w))
		{
			continue;
		}
		mcCapsule_t tool[MC_MAX_CARRIED];
		const int nt = MC_HeldShapesPose(MC_HeldFit(mdxm), MC_BoneFn, g2[0].mBoneCache, e->e.origin, e->e.axis, tool, MC_MAX_CARRIED);
		int slot = 0;	// a second one of the same kind
		for (int j = 0; j < i; j++)
		{
			const trRefEntity_t* c = &rd->entities[j];
			slot += c->e.reType == RT_MODEL && c->e.ghoul2 == e->e.ghoul2 && MC_LitFrom(c, o->e.origin) ? 1 : 0;
		}
		vec3_t pivot, move, rot[3];
		if (nt < 1 || !MC_ToolStep(o->e.ghoul2, e->e.ghoul2, slot, rd->time, w.body, w.num, tool, nt, w.up, w.side, w.worn, w.scale, pivot, move, rot))
		{
			continue;
		}
		MC_ToolPoint(pivot, move, rot, e->e.origin);
		VectorCopy(e->e.origin, e->e.oldorigin);
		for (int k = 0; k < 3; k++)
		{
			const vec3_t a = { e->e.axis[k][0], e->e.axis[k][1], e->e.axis[k][2] };
			for (int r = 0; r < 3; r++)
			{
				e->e.axis[k][r] = DotProduct(rot[r], a);
			}
		}
		if (at == moved.size())
		{
			moved.emplace_back();
		}
		moved[at].e = e;
		moved[at].time = rd->time;
		VectorCopy(e->e.origin, moved[at].origin);
	}
}

// DH 2026-12-03: only a character that stands is a column for the cloth of the others (r_meshClothOthers). A body cut by
// the saber, every piece cut off one, a body in its ragdoll and a dead body in its death animation (RF_DEADBODY, set by
// the cgame) lie on the floor or hang in a grip - each stood there as a column 40 high and pushed the cape of whoever
// walked past or stood beside it. r_meshClothOthers 2 = every model, as before.
static bool MC_StandsThere(const trRefEntity_t* e, const int othersMode)
{
	if (othersMode == 2)
	{
		return true;
	}
	if (e->e.renderfx & (RF_SABERSLICE | RF_DEADBODY))
	{
		return false;
	}
	CGhoul2Info_v& g2 = *((CGhoul2Info_v*)e->e.ghoul2);
	return !(g2.IsValid() && g2.size() > 0 && (g2[0].mFlags & GHOUL2_RAG_STARTED));
}

// SJE r_meshClothFans: the air of the map's pushers - fans, jump pads, air streams - as the cgame told it (renderer
// command meshcloth_windzone, cg_clothFans): the zones this character's box touches, kept for a moment after it left
// them (tr_meshcloth.cpp MC_ZoneAir). No zones (most maps): nothing changes. Main thread.
static void MC_ZoneWind(const trRefEntity_t* ent, const void* key, const int timeMs, mcParams_t& prm)
{
	prm.zoneWind[0] = prm.zoneWind[1] = prm.zoneWind[2] = 0.0f;
	if (!tr.world || (s_mcRefdef->rdflags & RDF_NOWORLDMODEL))
	{
		return;
	}
	// the character's box as the game has it: its origin is the middle of a standing body (feet 24 below, head 40 above)
	const float mins[3] = { ent->e.origin[0] - 16.0f, ent->e.origin[1] - 16.0f, ent->e.origin[2] - 24.0f };
	const float maxs[3] = { ent->e.origin[0] + 16.0f, ent->e.origin[1] + 16.0f, ent->e.origin[2] + 40.0f };
	MC_ZoneAir(key, timeMs, mins, maxs, prm.zoneWind);
}

// r_meshClothOthers (1 = on, 0 = off): the characters of this scene, listed once a frame, so the ones close
// to a character push its cloth (tr_meshcloth.cpp MC_NearCharacters). Main thread.
static int MC_OthersNear(const trRefEntity_t* ent, mcCapsule_t* out)
{
	static cvar_t* oc = nullptr;
	if (!oc)
	{
		oc = ri.Cvar_Get("r_meshClothOthers", "1", CVAR_ARCHIVE_ND, "Characters close to each other push each other's mesh cloth (0 off; 2 bodies that lie or are cut too, as before)");
	}
	if (!oc->integer || !s_mcRefdef || (s_mcRefdef->rdflags & RDF_NOWORLDMODEL))
	{
		return 0;
	}
	if (!MC_CharactersListed(tr.frameCount))
	{
		static std::vector<float> origins, scales;	// SJE r_meshClothShapeScale: a nearby character's column follows its size
		origins.clear();
		scales.clear();
		for (int i = 0; i < s_mcRefdef->num_entities; i++)
		{
			const trRefEntity_t* e = &s_mcRefdef->entities[i];
			if (e->e.reType == RT_MODEL && e->e.ghoul2 && !MC_IsCarried(s_mcRefdef, e) && MC_StandsThere(e, oc->integer))	// SJE r_meshClothCarried
			{
				origins.insert(origins.end(), e->e.origin, e->e.origin + 3);
				scales.push_back(MC_ShapeScaleOf(e));
			}
		}
		MC_SetCharacters(tr.frameCount, reinterpret_cast<const float(*)[3]>(origins.data()), static_cast<int>(origins.size() / 3),
			!s_mcShapeScaleCv || s_mcShapeScaleCv->value > 0.0f ? scales.data() : nullptr);
	}
	return MC_NearCharacters(ent->e.origin, out, MC_MAX_OTHERS);
}

// DH 2026-12-03 r_meshClothLying (1 on, 0 off): a dead body near a character is a shape its cloth lies on. Since only a
// standing character is a column for the cloth of the others (MC_StandsThere), a cape went through a body on the floor:
// a character standing in a dead body (bodies are no obstacle for walking, as in the original game) had its cape hang
// through it. The body is now its bones as the cloth's own body is (mcColliderBones), a little thicker (a body's mesh
// lies round its bones; the wearer's own capsules are only the core under its fitted shape), posed where and as it is
// drawn: lying, in its ragdoll, falling, carried in a grip. Hanging cloth is pushed fully out of it (hard 3, as the
// wearer's fitted body). Only the MC_MAX_LYING_BODIES nearest within MC_LYING_REACH; they come last in the list (the
// wearer's own shapes keep their room). Left out: bodies cut by the saber and their pieces - their skeleton still has
// the bones of the part that was cut away. Main thread (the bone matrices of the body are read here).
static const float MC_LYING_REACH = 110.0f;	// a body reaches about 40 from its origin, a cape about 40 from its wearer's
static const float mcLyingRadius[] = { 8.0f, 7.0f, 5.0f, 5.5f, 4.5f, 5.5f, 4.5f, 3.5f, 3.0f, 3.5f, 3.0f, 4.5f, 4.5f };
static int MC_LyingBodies(const trRefdef_t* rd, const trRefEntity_t* ent, mcCapsule_t* out)
{
	static cvar_t* lc = nullptr;
	if (!lc)
	{
		lc = ri.Cvar_Get("r_meshClothLying", "1", CVAR_ARCHIVE_ND, "A dead body near a character is a shape its cloth lies on (its bones, posed as it is drawn): 1 = on, 0 = off (the cloth goes through bodies on the floor)");
	}
	if (!lc->integer || !rd || (rd->rdflags & RDF_NOWORLDMODEL) || !ent->e.ghoul2)
	{
		return 0;
	}
	const trRefEntity_t* best[MC_MAX_LYING_BODIES] = {};
	float bestD[MC_MAX_LYING_BODIES] = {};
	int nb = 0;
	for (int i = 0; i < rd->num_entities; i++)
	{
		const trRefEntity_t* e = &rd->entities[i];
		if (e == ent || e->e.reType != RT_MODEL || !e->e.ghoul2 || e->e.ghoul2 == ent->e.ghoul2 || (e->e.renderfx & RF_SABERSLICE))
		{
			continue;
		}
		const float dx = e->e.origin[0] - ent->e.origin[0], dy = e->e.origin[1] - ent->e.origin[1], dz = e->e.origin[2] - ent->e.origin[2];
		const float d2 = dx * dx + dy * dy;
		if (d2 > MC_LYING_REACH * MC_LYING_REACH || fabsf(dz) > 96.0f || MC_StandsThere(e, 1) || MC_IsCarried(rd, e))
		{
			continue;	// too far, standing, or a thing carried by a character
		}
		int at = nb;
		while (at > 0 && bestD[at - 1] > d2)
		{
			at--;
		}
		if (at >= MC_MAX_LYING_BODIES)
		{
			continue;
		}
		for (int k = nb < MC_MAX_LYING_BODIES ? nb : MC_MAX_LYING_BODIES - 1; k > at; k--)
		{
			best[k] = best[k - 1];
			bestD[k] = bestD[k - 1];
		}
		best[at] = e;
		bestD[at] = d2;
		if (nb < MC_MAX_LYING_BODIES)
		{
			nb++;
		}
	}
	int n = 0;
	for (int j = 0; j < nb; j++)
	{
		const trRefEntity_t* e = best[j];
		CGhoul2Info_v& g2 = *((CGhoul2Info_v*)e->e.ghoul2);
		if (!g2.IsValid() || !g2.size() || !g2[0].mBoneCache || !g2[0].mBoneCache->header)
		{
			continue;	// (the bone matrices are there once the body has been drawn)
		}
		CBoneCache* bc = g2[0].mBoneCache;
		const mcBoneLookup_t* lk = MC_Lookup(bc->header);
		const float s = !s_mcShapeScaleCv || s_mcShapeScaleCv->value > 0.0f ? MC_ShapeScaleOf(e) : 1.0f;
		for (int k = 0; k < MC_NUM_COLLIDERS && n < MC_MAX_LYING; k++)
		{
			if (lk->idx[k][0] < 0 || lk->idx[k][1] < 0)
			{
				continue;
			}
			mcCapsule_t& c = out[n];
			for (int en = 0; en < 2; en++)
			{
				const int bi = lk->idx[k][en];
				const float (*m)[4] = MC_BoneFn(bc, bi);
				const mdxaBone_t& bp = MC_Skel(bc->header, bi)->BasePoseMat;
				const vec3_t b = { bp.matrix[0][3], bp.matrix[1][3], bp.matrix[2][3] };
				vec3_t local;
				for (int r = 0; r < 3; r++)
				{
					local[r] = m[r][0] * b[0] + m[r][1] * b[1] + m[r][2] * b[2] + m[r][3];
				}
				float* p = en ? c.b : c.a;
				for (int r = 0; r < 3; r++)
				{
					p[r] = e->e.origin[r] + e->e.axis[0][r] * local[0] + e->e.axis[1][r] * local[1] + e->e.axis[2][r] * local[2];
				}
			}
			c.r = mcLyingRadius[k] * s;
			c.hard = 3;
			n++;
		}
	}
	return n;
}

// SJE: r_meshClothHeld (1 on, 0 off): the things bolted to this character - a saber hilt in the hand or on the
// belt, a blaster, a jet pack - push its cloth, with shapes fitted from their own mesh (MC_HeldFit) and posed by
// their own bones. Main thread (the bone matrices of a bolted model are looked up here).
static int MC_HeldShapes(const trRefEntity_t* ent, const vec3_t axis[3], mcCapsule_t* out)
{
	static cvar_t* hc = nullptr;
	if (!hc)
	{
		hc = ri.Cvar_Get("r_meshClothHeld", "1", CVAR_ARCHIVE_ND, "Things bolted to a character (saber hilts, blasters) push its mesh cloth, shaped from their own mesh (1 on, 0 off)");
	}
	if (!hc->integer || !ent->e.ghoul2)
	{
		return 0;
	}
	CGhoul2Info_v& ghoul2 = *((CGhoul2Info_v*)ent->e.ghoul2);
	if (!ghoul2.IsValid())
	{
		return 0;
	}
	int n = 0;
	for (int i = 1; i < ghoul2.size() && n < MC_MAX_HELD; i++)
	{
		CGhoul2Info& held = ghoul2[i];
		if (held.mModelindex == -1 || !held.mValid || held.mModelBoltLink == -1 || !held.mBoneCache || !held.currentModel)
		{
			continue;	// no model here, or not bolted to anything
		}
		if (held.mFlags & (GHOUL2_NOMODEL | GHOUL2_NORENDER))
		{
			continue;
		}
		const mdxmHeader_t* mdxm = held.currentModel->mdxm;
		if (!mdxm)
		{
			continue;
		}
		const int more = MC_HeldShapesPose(MC_HeldFit(mdxm), MC_BoneFn, held.mBoneCache, ent->e.origin, axis, out + n, MC_MAX_HELD - n);
		// 2026-12-22 a saber in its holster is worn, not held
		const bool worn = (held.mModelBoltLink >> MODEL_SHIFT & MODEL_AND) == 0 && MC_HolsterBolt(ghoul2[0], held.mModelBoltLink >> BOLT_SHIFT & BOLT_AND);
		for (int k = n; k < n + more; k++)
		{
			out[k].carried = !worn ? 0 : out[k].carried == 2 ? 2 : 1;
		}
		n += more;
	}
	return n;
}

// SJE: r_meshClothBlade (1 on, 0 off): lit lightsaber blades near a character push its cloth (a thin capsule
// along each blade), so a blade no longer passes through a cape. The blades are the scene's saber glow
// entities - the game adds one per lit blade (base, direction, length) - so there is none while a saber is off.
static int MC_BladesNear(const trRefEntity_t* ent, mcCapsule_t* out)
{
	static cvar_t* bc = nullptr;
	if (!bc)
	{
		bc = ri.Cvar_Get("r_meshClothBlade", "1", CVAR_ARCHIVE_ND, "Lit lightsaber blades push mesh cloth (1 on, 0 off)");
	}
	if (!bc->integer || !s_mcRefdef)
	{
		return 0;
	}
	int n = 0;
	for (int i = 0; i < s_mcRefdef->num_entities && n < MC_MAX_BLADES; i++)
	{
		const trRefEntity_t* e = &s_mcRefdef->entities[i];
		if (e->e.reType != RT_SABER_GLOW || e->e.saberLength < 4.0f)
		{
			continue;	// not a blade (stun and grapple start points use the type without a length)
		}
		vec3_t tip, ab, ao, d;
		VectorMA(e->e.origin, e->e.saberLength, e->e.axis[0], tip);
		// near this character? (its origin is at the hips; a cape reaches about 60 units from there)
		VectorSubtract(tip, e->e.origin, ab);
		VectorSubtract(ent->e.origin, e->e.origin, ao);
		const float len2 = DotProduct(ab, ab);
		float t = len2 > 1e-4f ? DotProduct(ao, ab) / len2 : 0.0f;
		t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
		VectorMA(e->e.origin, t, ab, d);
		VectorSubtract(d, ent->e.origin, d);
		if (DotProduct(d, d) > 72.0f * 72.0f)
		{
			continue;
		}
		// the game adds the blade and its trail: not a second one at (nearly) the same place
		bool dup = false;
		for (int k = 0; k < n && !dup; k++)
		{
			vec3_t da, db;
			VectorSubtract(out[k].a, e->e.origin, da);
			VectorSubtract(out[k].b, tip, db);
			dup = DotProduct(da, da) < 1.0f && DotProduct(db, db) < 4.0f;
		}
		if (dup)
		{
			continue;
		}
		VectorCopy(e->e.origin, out[n].a);
		VectorCopy(tip, out[n].b);
		out[n].r = 1.0f;
		out[n].hard = 4;	// a held thing: cloth is never modelled round it
		n++;
	}
	return n;
}

// SJE r_meshClothLee: the part of a line that is clear of walls (0..1; a start inside a wall counts as clear)
static float MC_LeeTrace(const float from[3], const float to[3])
{
	trace_t trc;
	MC_SceneTrace(&trc, from, to);
	return (trc.startsolid || trc.allsolid) ? 1.0f : trc.fraction;
}

// SJE: the air round a character's cloth (tr_meshcloth.cpp), main thread:
//  r_meshClothTurbulence (1 = on, 0 = off, other values scale it): the travel air and the wind are not one even stream -
//    its direction wanders and eddies travel down the cloth with it, so the same move does not stream the cloth the
//    same way every time;
//  r_meshClothBladeAir (1 = on, 0 = off, other values scale it): a lit blade swung near cloth drags the air along (the
//    blades r_meshClothBlade found near this character; how fast they move from the frames before: MC_BladeMotion);
//  r_meshClothLee (1 = on, 0 = off): a wall, a crate or a train car upwind shelters the cloth from the weather wind
//    (MC_WindLee: five traces upwind every 150 ms, eased; the pushers' air is not touched). Not for cloth beyond
//    r_meshClothLodFar (not simulated).
static void MC_AirAround(const trRefEntity_t* ent, const void* key, const int timeMs, mcParams_t& prm, const mcCapsule_t* blades, const int numBlades)
{
	static cvar_t* tu = nullptr;
	static cvar_t* ba = nullptr;
	static cvar_t* le = nullptr;
	static cvar_t* dl = nullptr;
	static cvar_t* spo = nullptr;
	static cvar_t* tcm = nullptr;
	static cvar_t* whl = nullptr;
	static cvar_t* aph = nullptr;
	static cvar_t* frc = nullptr;
	static cvar_t* bks = nullptr;
	static cvar_t* af = nullptr;
	static cvar_t* ts = nullptr;
	if (!tu)
	{
		// SJE r_meshClothTailSide (1 = on, 0 = off): with the back to a strong wind the cape goes off to one side (tr_meshcloth.cpp)
		// (2 = on, without the stronger push while a lit blade is held - for comparison)
		ts = ri.Cvar_Get("r_meshClothTailSide", "1", CVAR_ARCHIVE_ND, "Mesh cloth: with the back to a strong wind the cape goes off to one side (0 = it lies on the back, 2 = without the stronger push with a lit blade, for comparison)");
		// SJE r_meshClothAirFree (1 = on, 0 = off, between: part of it): moving air frees loose cloth (tr_meshcloth.cpp)
		af = ri.Cvar_Get("r_meshClothAirFree", "1", CVAR_ARCHIVE_ND, "Mesh cloth: moving air (travel, a fall, wind) frees the cloth (0 = as before)");
		// SJE r_meshClothAirPhys (1 = on, 0 = the older air rules): the air's push by each point's own speed through it (tr_meshcloth.cpp)
		aph = ri.Cvar_Get("r_meshClothAirPhys", "1", CVAR_ARCHIVE_ND, "Mesh cloth: the air acts on each point of cloth by its own speed through it and by how the cloth lies to it, and the cloth falls with the game's gravity (0 = the older air rules, with r_meshClothGravity)");
		// SJE r_meshClothFree: a cloth line's 'free F' counts - a free cape (tr_meshcloth.cpp, MC_CAPE_UMAX). 0 = ignored (as before),
		// 1 = free, 2 = calmer, 3 = heavier, 4 = free and it stands out in a fast turn, 5 = the same, stronger,
		// 6 = the physical cape (tr_meshcloth_cape.inl), for the lines with 'free 2' too (the default since 2026-12-22; it was 4)
		frc = ri.Cvar_Get("r_meshClothFree", "6", CVAR_ARCHIVE_ND, "Mesh cloth: a cloth line's 'free' counts - a free cape (0 = ignored, 1 = free, 2 = calmer, 3 = heavier, 4 = free and it stands out in a fast turn, 5 = the same, stronger, 6 = the physical cape)");
		// SJE r_meshClothBackstop (1 = on, 0 = off): a cloth line's 'backstop D' counts - worn cloth stays in front of its animated place (tr_meshcloth.cpp)
		bks = ri.Cvar_Get("r_meshClothBackstop", "1", CVAR_ARCHIVE_ND, "Mesh cloth: a cloth line's 'backstop' counts - worn cloth (a skirt round the hips) does not go behind its animated place into the body (0 = ignored)");
		// SJE r_meshClothWhirl (1 = on, 0 = off): in a turn that goes on round and round the cape is not flung out level (tr_meshcloth.cpp)
		// (2 = only the frame 'damp' works in goes round with him; the cloth feels all of the whirl)
		whl = ri.Cvar_Get("r_meshClothWhirl", "1", CVAR_ARCHIVE_ND, "Mesh cloth: in a turn that goes on round and round (circling, a spin) the cape streams as in a run and is not flung out level (0 = off, 2 = it feels all of the whirl, only the damping goes round with its wearer)");
		// SJE r_meshClothTurnCalm (1 = on, 0 = off): the cape is not whipped round with fast turns of the shoulders (tr_meshcloth.cpp)
		// (2 = on, with the turn measured as before: a tremble of the shoulders counts as a turn - for comparison)
		tcm = ri.Cvar_Get("r_meshClothTurnCalm", "1", CVAR_ARCHIVE_ND, "Mesh cloth: while the shoulders turn faster than a person can, the cape is not whipped round after them (0 = off, 2 = older measure for comparison)");
		// SJE r_meshClothDampLag (seconds; 0 = off): the frame 'damp' works in follows the character's speed with a lag (tr_meshcloth.cpp)
		dl = ri.Cvar_Get("r_meshClothDampLag", "0.3", CVAR_ARCHIVE_ND, "Mesh cloth: seconds the frame 'damp' works in lags the character's speed: the cape swings out after a stop (0 = off)");
		// SJE r_meshClothSpringPose (1 = on, 0 = off): 'spring' lets go when the pose itself jumps (tr_meshcloth.cpp)
		spo = ri.Cvar_Get("r_meshClothSpringPose", "1", CVAR_ARCHIVE_ND, "Mesh cloth: 'spring' lets go when the pose itself jumps, the cape swings on from where it is (0 = off)");
		tu = ri.Cvar_Get("r_meshClothTurbulence", "1", CVAR_ARCHIVE_ND, "Mesh cloth: eddies in the air round a character (0 = one even stream, as before)");
		ba = ri.Cvar_Get("r_meshClothBladeAir", "1", CVAR_ARCHIVE_ND, "Mesh cloth: a lit blade swung near cloth drags the air along (0 = off)");
		le = ri.Cvar_Get("r_meshClothLee", "1", CVAR_ARCHIVE_ND, "Mesh cloth: walls and crates upwind shelter cloth from the weather wind (0 = off)");
	}
	prm.turb = tu ? tu->value : 0.0f;
	prm.dampLag = dl ? dl->value : 0.0f;
	prm.springPose = spo ? spo->value : 0.0f;
	prm.turnCalm = tcm ? tcm->value : 0.0f;
	prm.whirl = whl ? whl->value : 0.0f;
	prm.airPhys = aph ? aph->value : 0.0f;
	prm.freeCape = frc ? frc->value : 0.0f;
	prm.backstop = bks ? bks->value : 0.0f;
	if (prm.airPhys > 0.0f) {
		// SJE r_meshClothAirPhys: the cloth falls as everything in the game does - the air model is made for that (how fast
		// a sheet sinks is root(gravity x weight / drag)). r_meshClothGravity (700) belongs to the older air rules.
		const float gg = ri.Cvar_VariableValue("g_gravity");
		prm.gravity = gg > 0.0f ? gg : 800.0f;	// (a client that cannot read the server's value: the game's usual 800)
	}
	prm.airFree = af ? af->value : 0.0f;
	prm.tailSide = ts ? ts->value : 0.0f;
	prm.bladeAir = ba ? ba->value : 0.0f;
	prm.numBladeAir = 0;
	if (prm.bladeAir > 0.0f)
	{
		for (int i = 0; i < numBlades && prm.numBladeAir < MC_MAX_BLADE_AIR; i++)
		{
			const int k = prm.numBladeAir;
			if (MC_BladeMotion(tr.frameCount, timeMs, blades[i].a, blades[i].b, prm.bladeVA[k], prm.bladeVB[k]))
			{
				VectorCopy(blades[i].a, prm.bladeA[k]);
				VectorCopy(blades[i].b, prm.bladeB[k]);
				prm.numBladeAir++;
			}
		}
	}
	float lee = 1.0f;
	if (le && le->integer && tr.world && !(s_mcRefdef->rdflags & RDF_NOWORLDMODEL) && (prm.wind[0] != 0.0f || prm.wind[1] != 0.0f)
		&& !(prm.lodFar > 0.0f && prm.lodDist > prm.lodFar))
	{
		lee = MC_WindLee(key, timeMs, ent->e.origin, prm.wind, MC_LeeTrace);
		VectorScale(prm.wind, lee, prm.wind);
	}
}

// DH 2026-12-03 r_meshClothFloorBody (1 on, 0 off) - Jace: "can you look in to meshcloth physics when incamera
// (cut scenes). Test T2_RANCOR map with a cloak on": in the intro the stand-in hangs under a pipe and its cloak
// stood up over its head. A scripted animation can draw the body far from where the game leads it: there the
// entity is up in the pipe (origin z 1724, the pipe's floor 1695) and the drawn hips hang at 1645, 50 units under
// that floor. The floor is a plane, every free cloth point under it is pushed up onto it - the whole cloak went up
// to the pipe's floor. No body stands, sits or lies with its hips under its floor, so when the drawn hips are
// more than MC_FLOOR_BODY_UNDER under the floor found under the origin, that floor is not this body's: it is
// looked for under the hips (as far under the feet as from the origin), and the walls round the chest of the
// drawn body. Under a hanging body there is often none: its cloak hangs free. Everywhere else nothing changes.
static const float MC_FLOOR_BODY_UNDER = 4.0f;

// the drawn hips (pelvis bone) of a character in the world; false when its skeleton has no pelvis
static bool MC_HipsWorld(CBoneCache* bones, const trRefEntity_t* ent, const mcBoneLookup_t& lk, vec3_t out)
{
	const int bi = lk.idx[0][0];
	if (bi < 0 || !bones || !bones->header)
	{
		return false;
	}
	const float (*m)[4] = MC_BoneFn(bones, bi);
	const mdxaBone_t& bp = MC_Skel(bones->header, bi)->BasePoseMat;
	const vec3_t b = { bp.matrix[0][3], bp.matrix[1][3], bp.matrix[2][3] };
	vec3_t local;
	for (int r = 0; r < 3; r++)
	{
		local[r] = m[r][0] * b[0] + m[r][1] * b[1] + m[r][2] * b[2] + m[r][3];
	}
	for (int r = 0; r < 3; r++)
	{
		out[r] = ent->e.origin[r] + ent->e.axis[0][r] * local[0] + ent->e.axis[1][r] * local[1] + ent->e.axis[2][r] * local[2];
	}
	return true;
}

// the floor under a character, for its cloth: one trace per character per frame
// (hips: where the body is drawn, or nullptr - see r_meshClothFloorBody)
static void MC_FloorUnder(const trRefEntity_t* ent, const int timeMs, mcParams_t& prm, const float* hips)
{
	// no collision world (menus, character select, UI model views): no floor, never trace
	if (!tr.world || (s_mcRefdef->rdflags & RDF_NOWORLDMODEL))
	{
		prm.floor = 0;
		return;
	}
	struct floorCache_t { int time; int ok; float pt[3]; float n[3]; int body; float base[3]; };	// body: traced round base
	static cvar_t* floorBody = nullptr;
	if (!floorBody)
	{
		floorBody = ri.Cvar_Get("r_meshClothFloorBody", "1", CVAR_ARCHIVE_ND, "Mesh cloth: when an animation draws the body under the floor found where the game leads it (a scripted scene), the floor and walls are looked for round the drawn body: 1 = on, 0 = off");
	}
	static std::unordered_map<const void*, floorCache_t> cache;
	floorCache_t& c = cache[ent];
	if (c.time != timeMs)
	{
		c.time = timeMs;
		c.ok = 0;
		trace_t tr;
		vec3_t start, end;
		VectorCopy(ent->e.origin, start);
		VectorCopy(ent->e.origin, end);
		start[2] += 8.0f;
		end[2] -= 96.0f;
		MC_SceneTrace(&tr, start, end);
		if (tr.fraction < 1.0f && !tr.startsolid && !tr.allsolid && tr.plane.normal[2] > 0.5f)
		{
			c.ok = 1;
			VectorCopy(tr.endpos, c.pt);
			VectorCopy(tr.plane.normal, c.n);
		}
		// DH r_meshClothFloorBody: the drawn hips under that floor - it is not under this body (see MC_FLOOR_BODY_UNDER)
		c.body = 0;
		if (c.ok && hips && floorBody->integer)
		{
			vec3_t d;
			VectorSubtract(hips, c.pt, d);
			if (DotProduct(d, c.n) < -MC_FLOOR_BODY_UNDER)
			{
				c.body = 1;
				c.ok = 0;
				VectorCopy(hips, c.base);
				VectorCopy(hips, start);
				VectorCopy(hips, end);
				end[2] -= 112.0f;	// (the hips are about 40 above the feet: as far under the feet as the trace from the origin)
				MC_SceneTrace(&tr, start, end);
				if (tr.startsolid || tr.allsolid)
				{
					c.body = 0;	// the hips are in the world (a body sunk into its floor): that floor is its own after all
					c.ok = 1;
				}
				else if (tr.fraction < 1.0f && tr.plane.normal[2] > 0.5f)
				{
					c.ok = 1;
					VectorCopy(tr.endpos, c.pt);
					VectorCopy(tr.plane.normal, c.n);
				}
			}
		}
		// (emptied, the cache took this entry with it: it is put back, as the walls' cache does - the lines below
		// read it, they read freed memory before)
		if (cache.size() > 256) { const floorCache_t keep = c; cache.clear(); cache[ent] = keep; }
	}
	const floorCache_t& fc = cache[ent];
	prm.floor = fc.ok;
	VectorCopy(fc.pt, prm.floorPt);
	VectorCopy(fc.n, prm.floorN);

	// r_meshClothWalls (KatarnEngine): walls round the character at chest height, so a cape doesn't swing through
	// them. 8 traces per character per frame, only for characters at full cloth detail (inside r_meshClothLodNear).
	prm.numWalls = 0;
	if (!r_meshClothWalls || !r_meshClothWalls->integer || (prm.lodNear > 0.0f && prm.lodDist > prm.lodNear))
	{
		return;
	}
	struct wallCache_t { int time; int num; float pt[8][3]; float n[8][3]; };
	static std::unordered_map<const void*, wallCache_t> walls;
	wallCache_t& w = walls[ent];
	if (w.time != timeMs || w.num < 0)
	{
		w.time = timeMs;
		w.num = 0;
		for (int k = 0; k < 8 && w.num < 8; k++)
		{
			trace_t tr;
			vec3_t start, end;
			if (fc.body)
			{
				VectorCopy(fc.base, start);	// DH r_meshClothFloorBody: round the chest of the drawn body
				start[2] += 18.0f;
			}
			else
			{
				VectorCopy(ent->e.origin, start);
				start[2] += 30.0f;
			}
			const float a = k * (M_PI / 4.0f);
			VectorSet(end, start[0] + cosf(a) * 48.0f, start[1] + sinf(a) * 48.0f, start[2]);
			MC_SceneTrace(&tr, start, end);
			if (tr.fraction >= 1.0f || tr.startsolid || tr.allsolid || fabsf(tr.plane.normal[2]) > 0.7f)
			{
				continue;
			}
			// one plane per wall: neighbouring rays often hit the same one
			bool dup = false;
			for (int q = 0; q < w.num && !dup; q++)
			{
				vec3_t d;
				VectorSubtract(tr.endpos, w.pt[q], d);
				dup = DotProduct(tr.plane.normal, w.n[q]) > 0.98f && fabsf(DotProduct(d, w.n[q])) < 1.0f;
			}
			if (dup)
			{
				continue;
			}
			VectorCopy(tr.endpos, w.pt[w.num]);
			VectorCopy(tr.plane.normal, w.n[w.num]);
			w.num++;
		}
		if (walls.size() > 256) { const wallCache_t keep = w; walls.clear(); walls[ent] = keep; }
	}
	const wallCache_t& wc = walls[ent];
	prm.numWalls = wc.num;
	for (int q = 0; q < wc.num; q++)
	{
		VectorCopy(wc.pt[q], prm.wallPt[q]);
		VectorCopy(wc.n[q], prm.wallN[q]);
	}
}

// SJE: cloth config is matched by the folder the model was loaded from. The bone
// cache knows its .glm model; only trust it if it really owns this surface's header.
static const char* MC_ModelPath(const CBoneCache* bones, const mdxmHeader_t* mdxm)
{
	if (bones && bones->mod && bones->mod->mdxm == mdxm && bones->mod->name[0])
	{
		return bones->mod->name;
	}
	return mdxm->name;
}

// distance level of detail for mesh cloth (r_meshClothLodNear / r_meshClothLodFar): the
// character's distance from this view's camera, scaled by the field of view so that
// zooming in (scopes) counts as closer. The cloth module picks the band.
static void MC_LodParams(const trRefEntity_t* ent, mcParams_t& prm)
{
	prm.lodNear = r_meshClothLodNear ? r_meshClothLodNear->value : 0.0f;
	prm.lodFar = r_meshClothLodFar ? r_meshClothLodFar->value : 0.0f;
	vec3_t d;
	VectorSubtract(ent->e.origin, s_mcView->ori.origin, d);
	float dist = VectorLength(d);
	const float fov = s_mcView->fovX;
	if (fov > 1.0f && fov < 179.0f)
	{
		dist *= tanf(DEG2RAD(fov * 0.5f));
	}
	prm.lodDist = dist;
}

// Mesh cloth for one surface, in two parts so the simulation can run on a job worker:
//   RB_MeshClothPrepare  main thread: cloth state, console values, floor trace
//   RB_MeshClothRun      any thread (one per bone cache at a time): body capsules
//                        from the bone cache, then the simulation into xyz / normal
struct g2ClothPrep_t
{
	mcRun_t run{};
	mcParams_t prm{};
	mcBoneLookup_t lk{};
	vec3_t axis[3]{};
	int time = 0;
	mcCapsule_t others[MC_MAX_OTHERS]{};	// nearby characters (r_meshClothOthers)
	int numOthers = 0;
	mcCapsule_t blades[MC_MAX_BLADES]{};	// lit lightsaber blades nearby (r_meshClothBlade)
	int numBlades = 0;
	mcCapsule_t held[MC_MAX_HELD]{};	// things bolted to the character (r_meshClothHeld)
	int numHeld = 0;
	mcCapsule_t carried[MC_MAX_CARRIED]{};	// SJE: things the character carries drawn as models of their own (r_meshClothCarried)
	int numCarried = 0;
	mcCapsule_t lying[MC_MAX_LYING]{};	// DH: dead bodies nearby (r_meshClothLying)
	int numLying = 0;
	const void* bodyFit = nullptr;	// r_meshClothBodyFit (MC_BodyFit, fitted on the main thread)
	bool fistAlong = false;			// SJE r_meshClothFist: this character wears cloth hanging from shoulder height (MC_ClothHangsHigh)
	const void* ownerBones = nullptr;	// SJE: whose this was prepared for (a character's other cloth surfaces take it over)
	const void* ownerEnt = nullptr;
};

// SJE r_meshClothShown: which surfaces of this character's model are switched on - the skin's "*off" lines and the
// game's own switching, read from the ghoul2 surface list the way the renderer walks it (a switched-off surface
// with NODESCENDANTS hides what hangs below it). One byte per surface index. Main thread.
static bool MC_DrawnSurfaces(const trRefEntity_t* ent, const CBoneCache* bones, const mdxmSurface_t* surface, std::vector<unsigned char>& drawn)
{
	drawn.clear();
	if (!ent || !ent->e.ghoul2 || !surface)
	{
		return false;
	}
	CGhoul2Info_v& ghoul2 = *((CGhoul2Info_v*)ent->e.ghoul2);
	if (!ghoul2.IsValid())
	{
		return false;
	}
	for (int i = 0; i < ghoul2.size(); i++)
	{
		CGhoul2Info& g2 = ghoul2[i];
		if (g2.mBoneCache != bones)
		{
			continue;
		}
		const auto mdxm = reinterpret_cast<const mdxmHeader_t*>(reinterpret_cast<const byte*>(surface) + surface->ofsHeader);
		const auto ho = reinterpret_cast<const mdxmHierarchyOffsets_t*>(reinterpret_cast<const byte*>(mdxm) + sizeof(mdxmHeader_t));
		if (mdxm->numSurfaces <= 0 || mdxm->numSurfaces > 4096)
		{
			return false;
		}
		drawn.assign(mdxm->numSurfaces, 0);
		G2_FindOverrideSurface(-1, g2.mSlist);	// (starts the quick lookup for this list, as every user of it does)
		static std::vector<int> stack;
		stack.assign(1, g2.mSurfaceRoot);
		int guard = 0;
		while (!stack.empty() && guard++ < 8192)
		{
			const int s = stack.back();
			stack.pop_back();
			if (s < 0 || s >= mdxm->numSurfaces)
			{
				continue;
			}
			const auto sh = reinterpret_cast<const mdxmSurfHierarchy_t*>(reinterpret_cast<const byte*>(ho) + ho->offsets[s]);
			int off = sh->flags;
			const surfaceInfo_t* ov = G2_FindOverrideSurface(s, g2.mSlist);
			if (ov)
			{
				off = ov->offFlags;
			}
			if (!off)
			{
				drawn[s] = 1;
			}
			if (off & G2SURFACEFLAG_NODESCENDANTS)
			{
				continue;
			}
			for (int c = 0; c < sh->numChildren; c++)
			{
				stack.push_back(sh->childIndexes[c]);
			}
		}
		return true;
	}
	return false;
}

static bool RB_MeshClothPrepare(CBoneCache* bones, const mdxmSurface_t* surface, const trRefEntity_t* ent, const int timeMs, g2ClothPrep_t& cp,
	const g2ClothPrep_t* same = nullptr)
{
	if (!bones || !bones->header || !ent)
	{
		return false;
	}
	if (!MC_Prepare(surface, bones, timeMs, &cp.run))
	{
		return false;
	}
	// SJE: a character's cloth surfaces share one simulation (the first one drawn runs it, the others copy its
	// result), so what was prepared for an earlier surface of the same character in this view serves this one too
	if (same && same->ownerBones == bones && same->ownerEnt == ent && same->run.instance == cp.run.instance)
	{
		const mcRun_t run = cp.run;
		cp = *same;
		cp.run = run;
		return true;
	}
	cp.ownerBones = bones;
	cp.ownerEnt = ent;

	cp.lk = *MC_Lookup(bones->header);
	VectorCopy(ent->e.axis[0], cp.axis[0]);
	VectorCopy(ent->e.axis[1], cp.axis[1]);
	VectorCopy(ent->e.axis[2], cp.axis[2]);
	cp.time = timeMs;

	mcParams_t& prm = cp.prm;

	prm.gravity = r_meshClothGravity->value;
	prm.drag = r_meshClothDrag->value;
	prm.iterations = r_meshClothIter->integer;
	prm.shapeScale = r_meshClothShape->value;
	prm.inertia = r_meshClothInertia->value;
	prm.maxAccel = r_meshClothMaxAccel->value;
	prm.airDrag = r_meshClothAirDrag->value;
	prm.hipBone = cp.lk.idx[0][0];	// SJE: the hip bone (pelvis), for cloth lines with 'bell'

	{
		const int parsed = sscanf(
			r_meshClothWind->string,
			"%f %f %f",
			&prm.wind[0],
			&prm.wind[1],
			&prm.wind[2]);

		if (parsed < 3)
		{
			prm.wind[0] = 0.0f;
			prm.wind[1] = 0.0f;
			prm.wind[2] = 0.0f;
		}
	}

	prm.gust = r_meshClothGust->value;
	MC_WeatherWind(ent, bones, timeMs, prm);
	MC_ZoneWind(ent, bones, timeMs, prm);	// SJE r_meshClothFans (cg_clothFans)
	MC_SolverParams(prm);
	MC_BreezeInside(ent, prm);	// SJE r_meshClothBreezeInside (after the breeze is read)
	prm.timeSec = 0.0f;

	MC_LodParams(ent, prm);
	vec3_t hips;
	const bool hipsOk = MC_HipsWorld(bones, ent, cp.lk, hips);
	MC_FloorUnder(ent, timeMs, prm, hipsOk ? hips : nullptr);	// DH r_meshClothFloorBody: where the body is drawn
	MC_ShapeScaleCvar();	// here, on the main thread: RB_MeshClothRun's MC_ShapeScale only reads it
	cp.numOthers = MC_OthersNear(ent, cp.others);
	cp.numBlades = MC_BladesNear(ent, cp.blades);
	MC_AirAround(ent, bones, timeMs, prm, cp.blades, cp.numBlades);	// SJE r_meshClothTurbulence / BladeAir / Lee
	cp.numHeld = MC_HeldShapes(ent, cp.axis, cp.held);
	cp.numCarried = MC_CarriedShapes(s_mcRefdef, ent, cp.carried);	// SJE r_meshClothCarried
	cp.numLying = MC_LyingBodies(s_mcRefdef, ent, cp.lying);	// DH r_meshClothLying
	// r_meshClothBodyFit (KatarnEngine): only for characters at full cloth detail (inside r_meshClothLodNear)
	// SJE r_meshClothShown: the surfaces this character has switched on (main thread; kept for the fit below)
	static std::vector<unsigned char> mcDrawn;
	const bool mcDrawnOk = prm.shown != 0 && MC_DrawnSurfaces(ent, bones, surface, mcDrawn);
	MC_Shown(surface, bones, mcDrawnOk ? mcDrawn.data() : nullptr, mcDrawnOk ? static_cast<int>(mcDrawn.size()) : 0);
	cp.bodyFit = nullptr;
	cp.fistAlong = false;
	if (r_meshClothBodyFit && r_meshClothBodyFit->integer && !(prm.lodNear > 0.0f && prm.lodDist > prm.lodNear))
	{
		const std::vector<int>& cls = MC_BoneClass(bones->header);
		cp.bodyFit = MC_BodyFit(surface, cls.data(), static_cast<int>(cls.size()), mcDrawnOk ? mcDrawn.data() : nullptr, mcDrawnOk ? static_cast<int>(mcDrawn.size()) : 0, prm.garment);
		cp.fistAlong = cp.bodyFit != nullptr && MC_ClothHangsHigh(surface);
	}
	MC_ToolBody(ent->e.ghoul2, bones->header, cp.bodyFit, &cp.run, timeMs);	// 2026-12-22 r_holsterPhysics
	return true;
}

static void RB_MeshClothRun(CBoneCache* bones, const mdxmSurface_t* surface, const trRefEntity_t* ent, g2ClothPrep_t& cp,
	float (*xyz)[4], float (*normal)[4])
{
	const vec3_t* axis = cp.axis;

	// capsules: posed bone origin = skin matrix * bind position, then to world
	mcCapsule_t caps[MC_NUM_COLLIDERS + 4 + MC_MAX_OTHERS + MC_MAX_BLADES + MC_MAX_HELD + MC_MAX_CARRIED + 96 + MC_MAX_LYING]{};	// + fitted body shapes (r_meshClothBodyFit)
	int ncaps = 0;
	const mcBoneLookup_t* lk = &cp.lk;	// copied on the main thread (MC_Lookup is a shared cache)

	for (int k = 0; k < MC_NUM_COLLIDERS; k++)
	{
		if (lk->idx[k][0] < 0 || lk->idx[k][1] < 0)
		{
			continue;
		}

		for (int e = 0; e < 2; e++)
		{
			const int bi = lk->idx[k][e];

			const mdxaBone_t& m = bones->EvalRender(bi);
			const mdxaBone_t& bp = MC_Skel(bones->header, bi)->BasePoseMat;

			const vec3_t b =
			{
				bp.matrix[0][3],
				bp.matrix[1][3],
				bp.matrix[2][3]
			};

			vec3_t local{};

			for (int r = 0; r < 3; r++)
			{
				local[r] =
					m.matrix[r][0] * b[0] +
					m.matrix[r][1] * b[1] +
					m.matrix[r][2] * b[2] +
					m.matrix[r][3];
			}

			float* out = e ? caps[ncaps].b : caps[ncaps].a;

			for (int r = 0; r < 3; r++)
			{
				out[r] =
					ent->e.origin[r] +
					axis[0][r] * local[0] +
					axis[1][r] * local[1] +
					axis[2][r] * local[2];
			}
		}

		caps[ncaps].r = mcColliderRadius[k];
		caps[ncaps].hard = k >= 11 ? 2 : (k >= 7 ? 1 : 0);	// arms, shoulders
		ncaps++;

		// fists: a short capsule past each wrist, along the forearm
		if (k == 8 || k == 10)
		{
			const mcCapsule_t& fa = caps[ncaps - 1];

			vec3_t dir;
			VectorSubtract(fa.b, fa.a, dir);

			float len = VectorNormalize(dir);
			// SJE r_meshClothFist: the hand is not a piece of the forearm. With the wrist bent (a hand put behind the
			// back, a hand on the hip) it points away from the forearm's line, and the fingers reached out of a fist
			// shape laid along that line: finger joints showed as specks through a cape lying over the hand. The
			// shape now runs from the wrist towards the middle of the hand's own bones (its finger joints, taken from
			// the skeleton: MC_Lookup), with the same length and radius as before: turned with the wrist, no bigger
			// (made as long as the fingers reach it pushed robes more and woke cloth at rest in a crouch). Only for a
			// character whose cloth hangs from shoulder height or above (a cape, a cloak: cp.fistAlong) - the cloth
			// that lies over a hand. Against robes and skirts, which a hand lies ON as the pose was made, the old shape
			// stays: with the turned one a robed figure's cloth came to rest less often in a still crouch. Skeletons
			// without bones past the wrist keep the old shape too.
			const int hs = k == 8 ? 0 : 1;
			if (mc_fist && mc_fist->integer && cp.fistAlong && lk->numFing[hs] > 0)
			{
				vec3_t mean = { 0.0f, 0.0f, 0.0f }, hd;
				for (int f = 0; f < lk->numFing[hs]; f++)
				{
					const int bi = lk->fing[hs][f];
					const mdxaBone_t& m = bones->EvalRender(bi);
					const mdxaBone_t& bp = MC_Skel(bones->header, bi)->BasePoseMat;
					const vec3_t b = { bp.matrix[0][3], bp.matrix[1][3], bp.matrix[2][3] };
					vec3_t local, fp;
					for (int r = 0; r < 3; r++)
					{
						local[r] = m.matrix[r][0] * b[0] + m.matrix[r][1] * b[1] + m.matrix[r][2] * b[2] + m.matrix[r][3];
					}
					for (int r = 0; r < 3; r++)
					{
						fp[r] = ent->e.origin[r] + axis[0][r] * local[0] + axis[1][r] * local[1] + axis[2][r] * local[2];
					}
					VectorAdd(mean, fp, mean);
				}
				VectorScale(mean, 1.0f / lk->numFing[hs], mean);
				VectorSubtract(mean, fa.b, hd);
				if (VectorNormalize(hd) > 0.5f)
				{
					VectorCopy(hd, dir);
					len = 1.0f;
				}
			}

			if (len > 0.1f)
			{
				VectorCopy(fa.b, caps[ncaps].a);
				VectorMA(fa.b, 4.5f, dir, caps[ncaps].b);
				caps[ncaps].r = 2.8f;
				caps[ncaps].hard = 1;
				ncaps++;
			}
		}
	}

	// saber hilts in both hands (r_meshClothHilt): the old fixed capsules along the hand bolts. SJE: only where no
	// held thing was shaped from its own mesh (r_meshClothHeld) - next to those they were phantoms, one in each
	// hand, also the empty one, and not along the hilt
	if ((!mc_hilt || mc_hilt->integer) && cp.numHeld == 0)
	{
		if (MC_HiltCapsule(surface, bones, "*r_hand", ent, axis, caps[ncaps])) ncaps++;
		if (MC_HiltCapsule(surface, bones, "*l_hand", ent, axis, caps[ncaps])) ncaps++;
	}
	// nearby characters (r_meshClothOthers)
	for (int i = 0; i < cp.numOthers; i++)
	{
		caps[ncaps++] = cp.others[i];
	}
	// lit lightsaber blades (r_meshClothBlade)
	for (int i = 0; i < cp.numBlades; i++)
	{
		caps[ncaps++] = cp.blades[i];
	}
	// things bolted to the character, shaped from their own mesh (r_meshClothHeld)
	for (int i = 0; i < cp.numHeld; i++)
	{
		caps[ncaps++] = cp.held[i];
	}
	// things the character carries drawn as models of their own: holstered guns (r_meshClothCarried)
	for (int i = 0; i < cp.numCarried; i++)
	{
		caps[ncaps] = cp.carried[i];
		caps[ncaps].carried = cp.carried[i].carried == 2 ? 2 : 1;	// 2026-12-22 worn, not held
		ncaps++;
	}
	// the body's real shape, fitted from the model's own mesh (on top of the capsules above)
	if (cp.bodyFit)
	{
		const int nBody = ncaps;
		ncaps += MC_BodyShapesPose(cp.bodyFit, MC_BoneFn, bones, ent->e.origin, axis, caps + ncaps,
			static_cast<int>(sizeof(caps) / sizeof(caps[0])) - MC_MAX_LYING - ncaps);	// (the room of the dead bodies kept)
		MC_ShapeScale(ent, caps + nBody, ncaps - nBody);	// SJE r_meshClothShapeScale
	}
	// dead bodies nearby (r_meshClothLying), last: the wearer's own shapes keep their room
	for (int i = 0; i < cp.numLying; i++)
	{
		caps[ncaps++] = cp.lying[i];
	}

	MC_Run(&cp.run, surface, cp.time, ent->e.origin, axis, caps, ncaps, &cp.prm, MC_BoneFn, bones, xyz, normal);
}

static void RB_MeshClothApply(CBoneCache* bones, const mdxmSurface_t* surface)
{
	const trRefEntity_t* ent = backEnd.currentEntity;
	g2ClothPrep_t cp;
	if (RB_MeshClothPrepare(bones, surface, ent, backEnd.refdef.time, cp))
	{
		RB_MeshClothRun(bones, surface, ent, cp, &tess.xyz[tess.numVertexes], &tess.normal[tess.numVertexes]);
	}
	MC_Prune(backEnd.refdef.time);
}
#endif
#endif

/*
==============
G2_ConstructGhoulSkeleton - builds a complete skeleton for all ghoul models in a CGhoul2Info_v class	- using LOD 0
==============
*/
void G2_ConstructGhoulSkeleton(CGhoul2Info_v& ghoul2, const int frameNum, const bool checkForNewOrigin, const vec3_t scale)
{
#ifdef SP_GAME
	int modelCount = 0;
	mdxaBone_t rootMatrix;

	int modelList[32]{};
	assert(ghoul2.size() <= 31);
	modelList[31] = 548;
#else
#ifdef G2_PERFORMANCE_ANALYSIS
	G2PerformanceTimer_G2_ConstructGhoulSkeleton.Start();
#endif
	int modelCount = 0;
	mdxaBone_t rootMatrix;

	int modelList[256]{};
	assert(ghoul2.size() <= 255);
	modelList[255] = 548;
#endif

	if (checkForNewOrigin)
	{
		RootMatrix(ghoul2, frameNum, scale, rootMatrix);
	}
	else
	{
		rootMatrix = identityMatrix;
	}

	G2_Sort_Models(ghoul2, modelList, &modelCount);
#ifdef SP_GAME
	assert(modelList[31] == 548);

	for (int j = 0; j < modelCount; j++)
	{
		// get the sorted model to play with
		const int i = modelList[j];
#else
	assert(modelList[255] == 548);

	for (int j = 0; j < modelCount; j++)
	{
		// get the sorted model to play with
		int i = modelList[j];
#endif

		if (ghoul2[i].mValid)
		{
			if (j && ghoul2[i].mModelBoltLink != -1)
			{
				const int boltMod = ghoul2[i].mModelBoltLink >> MODEL_SHIFT & MODEL_AND;
				const int boltNum = ghoul2[i].mModelBoltLink >> BOLT_SHIFT & BOLT_AND;

				mdxaBone_t bolt;
				G2_GetBoltMatrixLow(ghoul2[boltMod], boltNum, scale, bolt);
				G2_TransformGhoulBones(ghoul2[i].mBlist, bolt, ghoul2[i], frameNum, checkForNewOrigin);
			}
#ifdef SP_GAME
			else
			{
#else
#ifdef _G2_LISTEN_SERVER_OPT
			else if (ghoul2[i].entityNum == ENTITYNUM_NONE || ghoul2[i].mSkelFrameNum != frameNum)
#else
			else
#endif
			{
#endif
				G2_TransformGhoulBones(ghoul2[i].mBlist, rootMatrix, ghoul2[i], frameNum, checkForNewOrigin);
			}
		}
	}
#ifdef SP_GAME
}

/*
==============
G2_SkinSurface: one ghoul2 surface's vertices posed by its bone cache.
Used by RB_SurfaceGhoul and by the threaded pre-pass (on job workers: it
only touches this bone cache and the output arrays).
==============
*/
static void G2_SkinSurface(const mdxmSurface_t* surface, CBoneCache* bones, float (*outXyz)[4], float (*outNormal)[4])
{
	const int numVerts = surface->numVerts;
	const int* piBoneReferences = reinterpret_cast<const int*>(reinterpret_cast<const byte*>(surface) + surface->ofsBoneReferences);
	mdxmVertex_t* v = reinterpret_cast<mdxmVertex_t*>(const_cast<byte*>(reinterpret_cast<const byte*>(surface)) + surface->ofsVerts);
	int k = 0;

	float fTotalWeight = 0.0f;
	float fBoneWeight = 0.0f;
	float t1 = 0.0f;
	float t2 = 0.0f;
	const mdxaBone_t* bone = nullptr;
	const mdxaBone_t* bone2 = nullptr;
	for (int j = 0; j < numVerts; j++, v++)
	{
		bone = &bones->EvalRender(piBoneReferences[G2_GetVertBoneIndex(v, 0)]);
		int iNumWeights = G2_GetVertWeights(v);
		outNormal[j][0] = DotProduct(bone->matrix[0], v->normal);
		outNormal[j][1] = DotProduct(bone->matrix[1], v->normal);
		outNormal[j][2] = DotProduct(bone->matrix[2], v->normal);

		if (iNumWeights == 1)
		{
			outXyz[j][0] = DotProduct(bone->matrix[0], v->vertCoords) + bone->matrix[0][3];
			outXyz[j][1] = DotProduct(bone->matrix[1], v->vertCoords) + bone->matrix[1][3];
			outXyz[j][2] = DotProduct(bone->matrix[2], v->vertCoords) + bone->matrix[2][3];
		}
		else
		{
			fBoneWeight = G2_GetVertBoneWeightNotSlow(v, 0);
			if (iNumWeights == 2)
			{
				bone2 = &bones->EvalRender(piBoneReferences[G2_GetVertBoneIndex(v, 1)]);

				t1 = DotProduct(bone->matrix[0], v->vertCoords) + bone->matrix[0][3];
				t2 = DotProduct(bone2->matrix[0], v->vertCoords) + bone2->matrix[0][3];
				outXyz[j][0] = fBoneWeight * (t1 - t2) + t2;
				t1 = DotProduct(bone->matrix[1], v->vertCoords) + bone->matrix[1][3];
				t2 = DotProduct(bone2->matrix[1], v->vertCoords) + bone2->matrix[1][3];
				outXyz[j][1] = fBoneWeight * (t1 - t2) + t2;
				t1 = DotProduct(bone->matrix[2], v->vertCoords) + bone->matrix[2][3];
				t2 = DotProduct(bone2->matrix[2], v->vertCoords) + bone2->matrix[2][3];
				outXyz[j][2] = fBoneWeight * (t1 - t2) + t2;
			}
			else
			{
				outXyz[j][0] = fBoneWeight * (DotProduct(bone->matrix[0], v->vertCoords) + bone->matrix[0][
					3]);
				outXyz[j][1] = fBoneWeight * (DotProduct(bone->matrix[1], v->vertCoords) + bone->matrix[1][
					3]);
				outXyz[j][2] = fBoneWeight * (DotProduct(bone->matrix[2], v->vertCoords) + bone->matrix[2][
					3]);

				fTotalWeight = fBoneWeight;
				for (k = 1; k < iNumWeights - 1; k++)
				{
					bone = &bones->EvalRender(piBoneReferences[G2_GetVertBoneIndex(v, k)]);
					fBoneWeight = G2_GetVertBoneWeightNotSlow(v, k);
					fTotalWeight += fBoneWeight;

					outXyz[j][0] += fBoneWeight * (DotProduct(bone->matrix[0], v->vertCoords) + bone->matrix[
						0][3]);
					outXyz[j][1] += fBoneWeight * (DotProduct(bone->matrix[1], v->vertCoords) + bone->matrix[
						1][3]);
					outXyz[j][2] += fBoneWeight * (DotProduct(bone->matrix[2], v->vertCoords) + bone->matrix[
						2][3]);
				}
				bone = &bones->EvalRender(piBoneReferences[G2_GetVertBoneIndex(v, k)]);
				fBoneWeight = 1.0f - fTotalWeight;

				outXyz[j][0] += fBoneWeight * (DotProduct(bone->matrix[0], v->vertCoords) + bone->matrix[0][
					3]);
				outXyz[j][1] += fBoneWeight * (DotProduct(bone->matrix[1], v->vertCoords) + bone->matrix[1][
					3]);
				outXyz[j][2] += fBoneWeight * (DotProduct(bone->matrix[2], v->vertCoords) + bone->matrix[2][
					3]);
			}
		}
	}
}

/*
==============
Threaded ghoul2 skinning + mesh cloth (r_threads)

Before a draw list is drawn, every ghoul2 surface in it is skinned, and its
cloth simulated, on the job workers. RB_SurfaceGhoul then only copies the
finished vertices into tess.

Surfaces are grouped by bone cache: a bone cache works out each bone the
first time it is used, so all surfaces of one bone cache are done by one
thread. Everything that is not thread-safe is done on the main thread first:
deciding which surfaces are cloth, creating cloth state, console values,
floor traces and the collider bone lookup.

r_threads 0 skips all of this and draws exactly as before.
==============
*/
struct g2PreSurf_t
{
	CRenderableSurface* surf;
	const trRefEntity_t* ent;
	int vertOfs;		// first vertex in s_g2PreXyz / s_g2PreNormal
	int cloth;			// index into s_g2PreCloth, or -1
};

static qjobs::Pool* s_g2Pool = nullptr;		// heap: stopped in R_ShutdownRenderJobs, never by a static destructor
static std::vector<g2PreSurf_t> s_g2PreSurfs;
static std::vector<int> s_g2PreGroups;			// start of each bone cache's run in s_g2PreSurfs, then the end
static std::vector<g2ClothPrep_t> s_g2PreCloth;
static std::vector<float> s_g2PreXyz;			// 4 floats per vertex, like tess.xyz
static std::vector<float> s_g2PreNormal;
static std::unordered_map<const CRenderableSurface*, int> s_g2PreIndex;
static bool s_g2PreActive = false;

// worker threads for renderer jobs: r_threads -1 = automatic, 0 = off, N = N workers
static int R_RenderJobThreads()
{
	const int want = r_threads ? r_threads->integer : 0;
	if (want < 0)
	{
		// SJE: on a CPU with 16 hardware threads or more, half of them less one (at most 15) instead of 7: a crowd of
		// caped characters is one job each (16 capes: 6.1 ms on 7 workers, 4.0 ms on 15). Smaller CPUs as before.
		const int hw = qjobs::Pool::DefaultThreads() + 1;
		const int most = hw >= 16 ? (std::min)(hw / 2 - 1, 15) : 7;
		return (std::min)(qjobs::Pool::DefaultThreads(), (std::max)(most, 7));
	}
	return (std::min)(want, qjobs::Pool::kMaxThreads);
}

static const g2PreSurf_t* RB_G2PreSkinned(const CRenderableSurface* surf)
{
	if (!s_g2PreActive)
	{
		return nullptr;
	}
	const auto it = s_g2PreIndex.find(surf);
	return it == s_g2PreIndex.end() ? nullptr : &s_g2PreSurfs[it->second];
}

// where RB_G2PreSkinGroups writes: s_g2PreXyz / s_g2PreNormal (back end), or this frame's memory (r_smp)
static float* s_g2DstXyz = nullptr;
static float* s_g2DstNormal = nullptr;

static void RB_G2PreSkinGroups(const int begin, const int end)
{
	for (int gi = begin; gi < end; gi++)
	{
		for (int i = s_g2PreGroups[gi]; i < s_g2PreGroups[static_cast<size_t>(gi) + 1]; i++)
		{
			g2PreSurf_t& ps = s_g2PreSurfs[i];
			const mdxmSurface_t* surface = ps.surf->surfaceData;
			const auto xyz = reinterpret_cast<float(*)[4]>(&s_g2DstXyz[static_cast<size_t>(ps.vertOfs) * 4]);
			const auto nrm = reinterpret_cast<float(*)[4]>(&s_g2DstNormal[static_cast<size_t>(ps.vertOfs) * 4]);
			G2_SkinSurface(surface, ps.surf->boneCache, xyz, nrm);
			if (ps.cloth >= 0)
			{
				RB_MeshClothRun(ps.surf->boneCache, surface, ps.ent, s_g2PreCloth[ps.cloth], xyz, nrm);
			}
		}
	}
}

// called by RB_DrawSurfs (backEnd.refdef is already this view's) before anything is drawn
static bool RB_SliceMemoSkipsSkin(const trRefEntity_t* ent, const CRenderableSurface* cs); // SJE r_saberSliceFast 64

void RB_G2PrepareDrawSurfs(drawSurf_t* drawSurfs, const int numDrawSurfs)
{
	if (R_SmpActive())
	{
		return;	// r_smp: the front end did it (R_G2SmpPrepareDrawSurfs), into the frame's own memory
	}
	MC_NoteView(backEnd.refdef);
	s_g2PreActive = false;
	s_g2PreIndex.clear();

	const int threads = R_RenderJobThreads();
	if (threads <= 0 && s_g2Pool)
	{
		s_g2Pool->Start(0);	// switched off: let the workers go
	}
	if (threads <= 0 || numDrawSurfs <= 0)
	{
		return;
	}

	PROFILE_ZONE("Ghoul2 skin + cloth (threaded)");

	if (!s_g2Pool)
	{
		s_g2Pool = new qjobs::Pool;
	}
	s_g2Pool->Start(threads);

	// every ghoul2 surface in the list, once
	s_g2PreSurfs.clear();
	s_g2PreCloth.clear();
	for (int i = 0; i < numDrawSurfs; i++)
	{
		const drawSurf_t* ds = &drawSurfs[i];
		if (*ds->surface != SF_MDX)
		{
			continue;
		}
		const auto cs = reinterpret_cast<CRenderableSurface*>(ds->surface);
#ifdef _G2_GORE
		if (cs->alternateTex)
		{
			continue;	// gore pieces: filled from their base surface when that is drawn
		}
#endif
		if (!cs->surfaceData || !cs->boneCache || cs->surfaceData->numVerts <= 0)
		{
			continue;
		}
		int entityNum = 0, fogNum = 0, dlighted = 0;
		shader_t* shader = nullptr;
		R_DecomposeSort(ds->sort, &entityNum, &shader, &fogNum, &dlighted);
		if (entityNum == REFENTITYNUM_WORLD)
		{
			continue;
		}
		if (RB_SliceMemoSkipsSkin(&backEnd.refdef.entities[entityNum], cs))
		{
			continue;	// SJE r_saberSliceFast 64: the memo gave it back in the frame before - skinned when drawn, if a pass needs it
		}
		if (!s_g2PreIndex.emplace(cs, 0).second)
		{
			continue;	// drawn more than once: skin once
		}
		s_g2PreSurfs.push_back({ cs, &backEnd.refdef.entities[entityNum], 0, -1 });
	}
	if (s_g2PreSurfs.empty())
	{
		s_g2PreIndex.clear();
		return;
	}

	// group by bone cache, keeping draw order inside each group
	std::stable_sort(s_g2PreSurfs.begin(), s_g2PreSurfs.end(), [](const g2PreSurf_t& a, const g2PreSurf_t& b)
		{
			return std::less<const void*>()(a.surf->boneCache, b.surf->boneCache);
		});

	const int count = static_cast<int>(s_g2PreSurfs.size());
	int totalVerts = 0;
	s_g2PreGroups.clear();
	for (int i = 0; i < count; i++)
	{
		g2PreSurf_t& ps = s_g2PreSurfs[i];
		s_g2PreIndex[ps.surf] = i;
		ps.vertOfs = totalVerts;
		totalVerts += ps.surf->surfaceData->numVerts;
		if (i == 0 || ps.surf->boneCache != s_g2PreSurfs[static_cast<size_t>(i) - 1].surf->boneCache)
		{
			s_g2PreGroups.push_back(i);
		}
	}
	s_g2PreGroups.push_back(count);

	// cloth: main thread only. Which surfaces are cloth first (that can reset all
	// cloth state when models were reloaded), then the per-surface preparation.
	if (r_meshCloth && r_meshCloth->integer)
	{
		static std::vector<int> isCloth;
		isCloth.assign(count, 0);
		for (int i = 0; i < count; i++)
		{
			const mdxmSurface_t* surface = s_g2PreSurfs[i].surf->surfaceData;
			const auto mdxm = reinterpret_cast<const mdxmHeader_t*>(reinterpret_cast<const byte*>(surface) + surface->ofsHeader);
			const auto ho = reinterpret_cast<const mdxmHierarchyOffsets_t*>(reinterpret_cast<const byte*>(mdxm) + sizeof(mdxmHeader_t));
			const auto sh = reinterpret_cast<const mdxmSurfHierarchy_t*>(reinterpret_cast<const byte*>(ho) + ho->offsets[surface->thisSurfaceIndex]);
			isCloth[i] = MC_IsClothSurface(surface, MC_ModelPath(s_g2PreSurfs[i].surf->boneCache, mdxm), sh->name, mdxm->name) ? 1 : 0;
		}
		for (int i = 0; i < count; i++)
		{
			if (!isCloth[i])
			{
				continue;
			}
			g2PreSurf_t& ps = s_g2PreSurfs[i];
			g2ClothPrep_t cp;
			// (the surfaces are sorted by bone cache: a character's earlier cloth surface is the one prepared last)
			const g2ClothPrep_t* same = !s_g2PreCloth.empty() ? &s_g2PreCloth.back() : nullptr;
			if (RB_MeshClothPrepare(ps.surf->boneCache, ps.surf->surfaceData, ps.ent, backEnd.refdef.time, cp, same))
			{
				ps.cloth = static_cast<int>(s_g2PreCloth.size());
				s_g2PreCloth.push_back(cp);
			}
		}
	}

	s_g2PreXyz.resize(static_cast<size_t>(totalVerts) * 4);
	s_g2PreNormal.resize(static_cast<size_t>(totalVerts) * 4);
	s_g2DstXyz = s_g2PreXyz.data();
	s_g2DstNormal = s_g2PreNormal.data();

	// one job per bone cache
	s_g2Pool->ParallelFor(static_cast<int>(s_g2PreGroups.size()) - 1, 1, [](const int begin, const int end)
		{
			RB_G2PreSkinGroups(begin, end);
		});

	if (!s_g2PreCloth.empty())
	{
		MC_Prune(backEnd.refdef.time);
	}
	s_g2PreActive = true;
}

/*
==============
R_G2SmpPrepareDrawSurfs

r_smp: the same work as RB_G2PrepareDrawSurfs, done by the front end for one view when its draw
list is queued (R_AddDrawSurfCmd), into the frame buffer's own memory (CRenderableSurface::smpXyz).
The render thread then never touches a bone cache, which the game and cgame change (and can free)
while it draws. Every ghoul2 surface is done, whatever r_threads is (r_threads 0: on this thread).
==============
*/
void R_G2SmpPrepareDrawSurfs(drawSurf_t* drawSurfs, const int numDrawSurfs)
{
	if (!R_SmpActive() || numDrawSurfs <= 0)
	{
		return;
	}
	MC_NoteView(tr.refdef);
	PROFILE_ZONE("Ghoul2 skin + cloth (front end, r_smp)");

	s_g2PreSurfs.clear();
	s_g2PreCloth.clear();
	s_g2PreIndex.clear();
	for (int i = 0; i < numDrawSurfs; i++)
	{
		const drawSurf_t* ds = &drawSurfs[i];
		if (*ds->surface != SF_MDX)
		{
			continue;
		}
		const auto cs = reinterpret_cast<CRenderableSurface*>(ds->surface);
#ifdef _G2_GORE
		if (cs->alternateTex)
		{
			continue;	// gore pieces: filled from their base surface when that is drawn
		}
#endif
		if (cs->smpXyz || !cs->surfaceData || !cs->boneCache || cs->surfaceData->numVerts <= 0)
		{
			continue;
		}
		if (!s_g2PreIndex.emplace(cs, 0).second)
		{
			continue;	// drawn more than once: skin once
		}
		int entityNum = 0, fogNum = 0, dlighted = 0;
		shader_t* shader = nullptr;
		R_DecomposeSort(ds->sort, &entityNum, &shader, &fogNum, &dlighted);
		const trRefEntity_t* ent = entityNum == REFENTITYNUM_WORLD ? nullptr : &tr.refdef.entities[entityNum];
		s_g2PreSurfs.push_back({ cs, ent, 0, -1 });
	}
	s_g2PreIndex.clear();
	if (s_g2PreSurfs.empty())
	{
		return;
	}

	// group by bone cache, keeping draw order inside each group
	std::stable_sort(s_g2PreSurfs.begin(), s_g2PreSurfs.end(), [](const g2PreSurf_t& a, const g2PreSurf_t& b)
		{
			return std::less<const void*>()(a.surf->boneCache, b.surf->boneCache);
		});

	const int count = static_cast<int>(s_g2PreSurfs.size());
	size_t totalVerts = 0;
	s_g2PreGroups.clear();
	for (int i = 0; i < count; i++)
	{
		g2PreSurf_t& ps = s_g2PreSurfs[i];
		ps.vertOfs = static_cast<int>(totalVerts);
		totalVerts += ps.surf->surfaceData->numVerts;
		if (i == 0 || ps.surf->boneCache != s_g2PreSurfs[static_cast<size_t>(i) - 1].surf->boneCache)
		{
			s_g2PreGroups.push_back(i);
		}
	}
	s_g2PreGroups.push_back(count);

	s_g2DstXyz = R_G2SmpAlloc(totalVerts * 4);
	s_g2DstNormal = R_G2SmpAlloc(totalVerts * 4);
	for (const g2PreSurf_t& ps : s_g2PreSurfs)
	{
		ps.surf->smpXyz = s_g2DstXyz + static_cast<size_t>(ps.vertOfs) * 4;
		ps.surf->smpNormal = s_g2DstNormal + static_cast<size_t>(ps.vertOfs) * 4;
	}

	// cloth, on this (the main) thread as in RB_G2PrepareDrawSurfs, for this view
	if (r_meshCloth && r_meshCloth->integer)
	{
		s_mcRefdef = &tr.refdef;
		s_mcView = &tr.viewParms;
		static std::vector<int> isCloth;
		isCloth.assign(count, 0);
		for (int i = 0; i < count; i++)
		{
			const mdxmSurface_t* surface = s_g2PreSurfs[i].surf->surfaceData;
			const auto mdxm = reinterpret_cast<const mdxmHeader_t*>(reinterpret_cast<const byte*>(surface) + surface->ofsHeader);
			const auto ho = reinterpret_cast<const mdxmHierarchyOffsets_t*>(reinterpret_cast<const byte*>(mdxm) + sizeof(mdxmHeader_t));
			const auto sh = reinterpret_cast<const mdxmSurfHierarchy_t*>(reinterpret_cast<const byte*>(ho) + ho->offsets[surface->thisSurfaceIndex]);
			isCloth[i] = MC_IsClothSurface(surface, MC_ModelPath(s_g2PreSurfs[i].surf->boneCache, mdxm), sh->name, mdxm->name) ? 1 : 0;
		}
		for (int i = 0; i < count; i++)
		{
			g2PreSurf_t& ps = s_g2PreSurfs[i];
			if (!isCloth[i] || !ps.ent)
			{
				continue;
			}
			g2ClothPrep_t cp;
			// (the surfaces are sorted by bone cache: a character's earlier cloth surface is the one prepared last)
			const g2ClothPrep_t* same = !s_g2PreCloth.empty() ? &s_g2PreCloth.back() : nullptr;
			if (RB_MeshClothPrepare(ps.surf->boneCache, ps.surf->surfaceData, ps.ent, tr.refdef.time, cp, same))
			{
				ps.cloth = static_cast<int>(s_g2PreCloth.size());
				s_g2PreCloth.push_back(cp);
			}
		}
		s_mcRefdef = &backEnd.refdef;
		s_mcView = &backEnd.viewParms;
	}

	if (!s_g2Pool)
	{
		s_g2Pool = new qjobs::Pool;
	}
	s_g2Pool->Start((std::max)(R_RenderJobThreads(), 0));	// r_threads 0: no workers, all on this thread

	// one job per bone cache
	s_g2Pool->ParallelFor(static_cast<int>(s_g2PreGroups.size()) - 1, 1, [](const int begin, const int end)
		{
			RB_G2PreSkinGroups(begin, end);
		});

#ifdef _G2_GORE
	// gore pieces can be drawn before their base surface (sorted earlier): give them this frame's
	// vertices now (RB_SurfaceGhoul writes the same values again when the base surface is drawn)
	for (const g2PreSurf_t& ps : s_g2PreSurfs)
	{
		const int numVerts = ps.surf->surfaceData->numVerts;
		for (auto g = static_cast<CRenderableSurface*>(ps.surf->goreChain); g; g = static_cast<CRenderableSurface*>(g->goreChain))
		{
			if (!g->alternateTex)
			{
				continue;
			}
			const auto data = reinterpret_cast<int*>(g->alternateTex) + 2;
			const int gnumVerts = data[-2];
			float* fxyz = reinterpret_cast<float*>(data) + gnumVerts;
			float* fnrm = fxyz + static_cast<size_t>(gnumVerts) * 4;
			for (int j = 0; j < gnumVerts; j++)
			{
				if (data[j] >= 0 && data[j] < numVerts)
				{
					memcpy(fxyz + j * 4, ps.surf->smpXyz + static_cast<size_t>(data[j]) * 4, sizeof(float) * 3);
					memcpy(fnrm + j * 4, ps.surf->smpNormal + static_cast<size_t>(data[j]) * 4, sizeof(float) * 3);
				}
			}
		}
	}
#endif

	if (!s_g2PreCloth.empty())
	{
		MC_Prune(tr.refdef.time);
	}
}

// called by RB_DrawSurfs when the list has been drawn
void RB_G2FinishDrawSurfs()
{
	if (R_SmpActive())
	{
		return;	// r_smp: nothing of this was used (and the front end may be using the index)
	}
	s_g2PreActive = false;
	s_g2PreIndex.clear();
}

// called by RE_Shutdown: the workers must be gone before the renderer is unloaded
void R_ShutdownRenderJobs()
{
	RB_G2FinishDrawSurfs();
	RB_SliceMemoClear(); // SJE r_saberSliceFast 16: shaders and models go now
	delete s_g2Pool;
	s_g2Pool = nullptr;
}

// The same workers for other renderer work done on the main thread, such as image
// loading (tr_image.cpp, tr_image_load.cpp). nullptr when r_threads is 0, so the
// caller runs serially exactly as before.
qjobs::Pool* R_RenderJobPool()
{
	const int threads = R_RenderJobThreads();
	if (threads <= 0)
	{
		if (s_g2Pool)
		{
			s_g2Pool->Start(0);	// switched off: let the workers go
		}
		return nullptr;
	}
	if (!s_g2Pool)
	{
		s_g2Pool = new qjobs::Pool;
	}
	s_g2Pool->Start(threads);
	return s_g2Pool;
}

/*
==============
RB_SurfaceGhoul//
==============
*/

/*
==============
Saber slice (Jedi Survivor style cuts), see tr_saberslice.h

The vanilla renderer skins ghoul2 on the CPU, so the cut is done exactly here:
every triangle of the surface that crosses a cut plane is clipped against it,
triangles on the cut away side are dropped. The game draws the glowing cut caps.
==============
*/
#include "rd-vanilla/tr_saberslice.h"

static int G2_SliceDominantBone(const mdxmVertex_t* v, const int* piBoneReferences)
{
	const int numWeights = G2_GetVertWeights(v);
	int best = 0;
	float bestWeight = -1.0f;
	float total = 0.0f;
	for (int k = 0; k < numWeights; k++)
	{
		const float w = k < numWeights - 1 ? G2_GetVertBoneWeightNotSlow(v, k) : 1.0f - total;
		total += w;
		if (w > bestWeight)
		{
			bestWeight = w;
			best = k;
		}
	}
	return piBoneReferences[G2_GetVertBoneIndex(v, best)];
}

/*
R_SliceDominantBones (SJE r_saberSliceFast 8, DH 2026-12-03 "die fps sinken ein bei vielen koerperteilen"): the
dominant bone of every vertex of a surface - mesh data, the same for every entity of the model and every pass - worked
out once a frame. The clipper worked it out for every vertex of every surface of a cut entity in every pass: a cut body
of a high-poly model and its parts each frame many times the model's vertex count.
*/
static const int* R_SliceDominantBones(const mdxmSurface_t* surface, const int* piBoneReferences)
{
	static std::unordered_map<const mdxmSurface_t*, size_t> index;
	static std::vector<int> bones;
	static int frame = -1;
	if (frame != tr.frameCount)
	{
		frame = tr.frameCount;
		index.clear();
		bones.clear();
	}
	const auto it = index.find(surface);
	if (it != index.end())
	{
		return &bones[it->second];
	}
	const size_t ofs = bones.size();
	bones.resize(ofs + static_cast<size_t>(surface->numVerts > 0 ? surface->numVerts : 1));
	const auto verts = reinterpret_cast<const mdxmVertex_t*>(reinterpret_cast<const byte*>(surface) + surface->ofsVerts);
	for (int v = 0; v < surface->numVerts; v++)
	{
		bones[ofs + v] = G2_SliceDominantBone(&verts[v], piBoneReferences);
	}
	index.emplace(surface, ofs);
	return &bones[ofs];
}

/*
RB_SaberSliceSurface: clips the surface just written to tess (numVerts vertices from
baseVertex, numIndexes indexes from baseIndex) against the entity's cut planes.
origVert maps each tess vertex to its vertex in the mdxm surface (gore), or nullptr.
Returns how many vertexes the caller should add to tess.numVertexes (the clip adds
new ones after the surface's own) and sets outNumIndexes.

SJE 2026-11-01, by the shader being drawn:
  inside pass (saberslice_inside / _metal): skipped when no cut crosses the surface
	(r_saberSliceInsideCull), and closed with the exact flat cap built from the clip
	edge (r_saberSliceCap): the new edge points of every clipped triangle are joined
	into loops on each cut plane and each loop is filled with a fan from its centre.
  seam pass (saberslice_cap, r_saberSliceSeam): only the band of the kept surface
	within R_SLICE_SEAM_WIDTH of a cut is drawn, in vertex colours from the heat,
	fading away from the edge.
*/
// SJE r_saberSliceFast 16: the seam band's fading per tess vertex before the heat, as the clipper made it (a pass kept
// for later frames gets its colours from their heat - RB_SliceMemoTake)
static float s_sliceSeamK[SHADER_MAX_VERTEXES];
// SJE r_saberSliceFast 16: set by the clipper when it ran out of room in the batch (that pass is not kept)
static bool s_sliceNoRoom = false;

// the seam band's colour for the entity's heat, and the heat (0..1)
static float R_SliceSeamRgb(const refEntity_t& e, float* rgb)
{
	const float heat = e.sliceHeat < 0.0f ? 0.0f : (e.sliceHeat > 1.0f ? 1.0f : e.sliceHeat);
	const bool metal = R_SliceMetal(e);
	for (int x = 0; x < 3; x++)
	{
		static const float coolF[3] = { 0.6f, 0.06f, 0.0f }, hotF[3] = { 1.0f, 0.75f, 0.35f };
		static const float coolM[3] = { 0.55f, 0.35f, 0.25f }, hotM[3] = { 1.0f, 0.92f, 0.8f };
		rgb[x] = metal ? coolM[x] + (hotM[x] - coolM[x]) * heat : coolF[x] + (hotF[x] - coolF[x]) * heat;
	}
	return heat;
}

static int RB_SaberSliceSurface(const CRenderableSurface* surf, const mdxmSurface_t* surface, const int baseVertex,
	const int numVerts, const int baseIndex, const int numIndexes, const int* origVert, int* outNumIndexes, const bool mayCompact)
{
	s_sliceNoRoom = false;
	const bool seamPass = tess.shader && tess.shader == tr.saberSliceSeamShader;
	const bool insidePass = R_SliceIsInsideShader(tess.shader);
	*outNumIndexes = seamPass ? 0 : numIndexes; // the seam pass draws nothing unless a cut crosses the surface

	const trRefEntity_t* ent = backEnd.currentEntity;
	if (!ent || !surface || !surf->boneCache || !R_SliceActive(ent->e) || !ent->e.ghoul2)
	{
		return numVerts;
	}
	CGhoul2Info_v& ghoul2 = *static_cast<CGhoul2Info_v*>(ent->e.ghoul2);
	if (!ghoul2.IsValid() || ghoul2.size() < 1 || !ghoul2[0].mValid || !ghoul2[0].mBoneCache || !ghoul2[0].aHeader)
	{
		return numVerts;
	}
	CBoneCache& mainBones = *ghoul2[0].mBoneCache;
	const sliceModes_t* m = R_SliceBuildModes(ent->e, mainBones, ghoul2[0].aHeader, tr.frameCount);
	if (!m || numVerts > SHADER_MAX_VERTEXES)
	{
		return numVerts;
	}

	// a saber or gun bolted onto the model goes whole with one side
	const bool boltOn = surf->boneCache != &mainBones;
	unsigned char boltModes[MAX_SABER_SLICES] = {};
	if (boltOn)
	{
		const float boltPos[3] = {
			surf->boneCache->rootMatrix.matrix[0][3],
			surf->boneCache->rootMatrix.matrix[1][3],
			surf->boneCache->rootMatrix.matrix[2][3] };
		R_SliceBoltOnModes(*m, mainBones, ghoul2[0].aHeader, boltPos, boltModes);
	}

	// per vertex value for each cut, > 0 = cut away
	static float vd[SHADER_MAX_VERTEXES][MAX_SABER_SLICES];
	// SJE r_saberSliceFast 8: per vertex of the surface, bit c = on the kept side of cut c (vd <= 0)
	static unsigned char inCut[SHADER_MAX_VERTEXES];
	static glIndex_t outIdx[SHADER_MAX_INDEXES];

	const int* piBoneReferences = reinterpret_cast<const int*>(reinterpret_cast<const byte*>(surface) + surface->ofsBoneReferences);
	const auto verts = reinterpret_cast<const mdxmVertex_t*>(reinterpret_cast<const byte*>(surface) + surface->ofsVerts);
	// SJE r_saberSliceFast 2: only the vertices a drawn triangle uses stay in tess (see the end) - a pass that draws
	// nothing of the surface leaves none
	const bool dropUnused = mayCompact && (R_SliceOption(3) & 2);
	// SJE r_saberSliceFast 8 (DH 2026-12-03 "die fps sinken ein bei vielen koerperteilen"): where the bones decide every
	// vertex (a surface no cut reaches, a bolt-on), the vertex loop below is skipped with the answer it would give;
	// otherwise the dominant bones come from the frame's list (R_SliceDominantBones)
	const bool fastBones = (R_SliceOption(3) & 8) != 0;
	if (fastBones && numVerts > 0)
	{
		const int whole = boltOn ? R_SliceModesWhole(*m, boltModes)
			: !origVert && R_SliceBonesAllKept(*m, piBoneReferences, surface->numBoneReferences) ? 1 : -1;
		if (whole == 1)
		{
			// as for !anyCut below
			if (insidePass && R_SliceOption(0))
			{
				*outNumIndexes = 0;
			}
			return dropUnused && *outNumIndexes == 0 ? 0 : numVerts;
		}
		if (whole == 0)
		{
			// as for !anyKept below
			*outNumIndexes = 0;
			return dropUnused ? 0 : numVerts;
		}
	}
	const int* domBones = fastBones && !boltOn ? R_SliceDominantBones(surface, piBoneReferences) : nullptr;
	bool anyCut = false;
	bool anyKept = false;
	for (int j = 0; j < numVerts; j++)
	{
		int bone = 0;
		if (!boltOn)
		{
			const int ov = origVert ? origVert[j] : j;
			bone = ov >= 0 && ov < surface->numVerts ? (domBones ? domBones[ov] : G2_SliceDominantBone(&verts[ov], piBoneReferences)) : 0;
			if (bone < 0 || bone >= m->numBones)
			{
				bone = 0;
			}
		}
		bool kept = true;
		unsigned char in = 0;
		for (int c = 0; c < m->numCuts; c++)
		{
			const unsigned char mode = boltOn ? boltModes[c] : m->mode[c][bone];
			vd[j][c] = R_SliceValue(*m, c, mode, tess.xyz[baseVertex + j]);
			if (vd[j][c] > 0.0f)
			{
				kept = false;
			}
			if (vd[j][c] <= 0.0f)
			{
				in = static_cast<unsigned char>(in | 1 << c);
			}
		}
		inCut[j] = in;
		if (kept)
		{
			anyKept = true;
		}
		else
		{
			anyCut = true;
		}
	}
	if (!anyCut)
	{
		// SJE r_saberSliceInsideCull: no cut runs through this surface, so its inside can't be seen
		if (insidePass && R_SliceOption(0))
		{
			*outNumIndexes = 0;
		}
		return dropUnused && *outNumIndexes == 0 ? 0 : numVerts;
	}
	if (!anyKept)
	{
		*outNumIndexes = 0;
		return dropUnused ? 0 : numVerts;
	}

	int nextVert = numVerts; // local index of the next new vertex

	// clip the polygon poly (polyCount points) to the side of cut c where s * (vd - off) <= 0, adding the new
	// points where it crosses. false: the polygon is gone (or there was no room for a new vertex).
	auto clipPoly = [&](int* poly, int& polyCount, const int c, const float s, const float off) -> bool
		{
			int numIn = 0;
			for (int k = 0; k < polyCount; k++)
			{
				if (s * (vd[poly[k]][c] - off) <= 0.0f)
				{
					numIn++;
				}
			}
			if (numIn == polyCount)
			{
				return true;
			}
			if (numIn == 0)
			{
				return false;
			}
			int out[3 + MAX_SABER_SLICES * 2 + 2];
			int outN = 0;
			for (int k = 0; k < polyCount && outN < static_cast<int>(ARRAY_LEN(out)) - 1; k++)
			{
				const int a = poly[k];
				const int b = poly[(k + 1) % polyCount];
				const float da = s * (vd[a][c] - off);
				const float db = s * (vd[b][c] - off);
				if (da <= 0.0f)
				{
					out[outN++] = a;
				}
				if ((da <= 0.0f) != (db <= 0.0f))
				{
					if (baseVertex + nextVert >= SHADER_MAX_VERTEXES - 1 || nextVert >= SHADER_MAX_VERTEXES)
					{
						s_sliceNoRoom = true; // SJE r_saberSliceFast 16: a pass that ran out of room is not kept
						return false; // no room for a new vertex: drop the triangle
					}
					const float f = da / (da - db);
					const int nv = nextVert++;
					const int gA = baseVertex + a, gB = baseVertex + b, gN = baseVertex + nv;
					for (int x = 0; x < 3; x++)
					{
						tess.xyz[gN][x] = tess.xyz[gA][x] + f * (tess.xyz[gB][x] - tess.xyz[gA][x]);
						tess.normal[gN][x] = tess.normal[gA][x] + f * (tess.normal[gB][x] - tess.normal[gA][x]);
					}
					tess.xyz[gN][3] = 1.0f;
					tess.normal[gN][3] = 0.0f;
					VectorNormalize(tess.normal[gN]);
					tess.texCoords[gN][0][0] = tess.texCoords[gA][0][0] + f * (tess.texCoords[gB][0][0] - tess.texCoords[gA][0][0]);
					tess.texCoords[gN][0][1] = tess.texCoords[gA][0][1] + f * (tess.texCoords[gB][0][1] - tess.texCoords[gA][0][1]);
					for (int x = 0; x < 4; x++)
					{
						tess.svars.colors[gN][x] = static_cast<byte>(tess.svars.colors[gA][x] + f * (tess.svars.colors[gB][x] - tess.svars.colors[gA][x]));
					}
					for (int cc = 0; cc < m->numCuts; cc++)
					{
						vd[nv][cc] = vd[a][cc] + f * (vd[b][cc] - vd[a][cc]);
					}
					vd[nv][c] = off; // exactly on the clip plane (the cap and the seam look for these)
					out[outN++] = nv;
				}
			}
			if (outN < 3)
			{
				return false;
			}
			memcpy(poly, out, sizeof(int) * outN);
			polyCount = outN;
			return true;
		};

	// SJE r_saberSliceCap: the edges of the clipped mesh that lie on a cut plane
	const bool wantCap = insidePass && R_SliceOption(1) && !boltOn;
	static int capSeg[R_SLICE_MAX_CAP_SEGS][3]; // local vertex a, b, cut
	int numCapSegs = 0;
	float windSign = 0.0f; // > 0: a triangle's (b - a) x (c - a) points along its outward normal
	// (SJE r_saberSliceFast 8: summed only when there is a cap to wind - after the triangle loop, which adds its new
	// vertices after the surface's own and leaves the surface's indexes in tess as they are - and without calls per
	// triangle; the same sums in the same order)
	auto sumWind = [&]()
		{
			for (int t = 0; t + 2 < numIndexes; t += 3)
			{
				const int i0 = static_cast<int>(tess.indexes[baseIndex + t]);
				const int i1 = static_cast<int>(tess.indexes[baseIndex + t + 1]);
				const int i2 = static_cast<int>(tess.indexes[baseIndex + t + 2]);
				const float* p0 = tess.xyz[i0];
				const float* p1 = tess.xyz[i1];
				const float* p2 = tess.xyz[i2];
				const float* n0 = tess.normal[i0];
				const float* n1 = tess.normal[i1];
				const float* n2 = tess.normal[i2];
				const float e1[3] = { p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2] };
				const float e2[3] = { p2[0] - p0[0], p2[1] - p0[1], p2[2] - p0[2] };
				const float cr[3] = { e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0] };
				const float ns[3] = { n0[0] + n1[0] + n2[0], n0[1] + n1[1] + n2[1], n0[2] + n1[2] + n2[2] };
				windSign += cr[0] * ns[0] + cr[1] * ns[1] + cr[2] * ns[2];
			}
		};
	if (wantCap && !fastBones)
	{
		sumWind();
	}

	const int seamCuts = m->numCuts;
	const unsigned char allCuts = static_cast<unsigned char>((1 << m->numCuts) - 1);
	int outCount = 0;
	for (int t = 0; t + 2 < numIndexes; t += 3)
	{
		int poly[3 + MAX_SABER_SLICES * 2 + 2];
		int polyCount = 3;
		for (int k = 0; k < 3; k++)
		{
			poly[k] = static_cast<int>(tess.indexes[baseIndex + t + k]) - baseVertex;
		}

		bool dropped = false;
		// (SJE r_saberSliceFast 8: all three on the kept side of every cut - the clipping would leave it as it is)
		const bool wholeIn = fastBones && (inCut[poly[0]] & inCut[poly[1]] & inCut[poly[2]]) == allCuts;
		for (int c = 0; c < m->numCuts && !dropped && !wholeIn; c++)
		{
			if (!clipPoly(poly, polyCount, c, 1.0f, 0.0f))
			{
				dropped = true;
			}
		}
		if (dropped)
		{
			continue;
		}
		if (seamPass)
		{
			// only the band of this polygon within R_SLICE_SEAM_WIDTH of each cut
			for (int c = 0; c < seamCuts; c++)
			{
				bool nearCut = false;
				for (int k = 0; k < polyCount && !nearCut; k++)
				{
					nearCut = vd[poly[k]][c] > -R_SLICE_SEAM_WIDTH;
				}
				if (!nearCut)
				{
					continue;
				}
				int band[3 + MAX_SABER_SLICES * 2 + 2];
				int bandCount = polyCount;
				memcpy(band, poly, sizeof(int) * polyCount);
				if (!clipPoly(band, bandCount, c, -1.0f, -R_SLICE_SEAM_WIDTH))
				{
					continue;
				}
				for (int k = 1; k + 1 < bandCount; k++)
				{
					if (baseIndex + outCount + 3 > SHADER_MAX_INDEXES)
					{
						s_sliceNoRoom = true; // SJE r_saberSliceFast 16
						break;
					}
					outIdx[outCount++] = static_cast<glIndex_t>(baseVertex + band[0]);
					outIdx[outCount++] = static_cast<glIndex_t>(baseVertex + band[k]);
					outIdx[outCount++] = static_cast<glIndex_t>(baseVertex + band[k + 1]);
				}
			}
			continue;
		}
		for (int k = 1; k + 1 < polyCount; k++)
		{
			if (baseIndex + outCount + 3 > SHADER_MAX_INDEXES)
			{
				s_sliceNoRoom = true; // SJE r_saberSliceFast 16
				break;
			}
			outIdx[outCount++] = static_cast<glIndex_t>(baseVertex + poly[0]);
			outIdx[outCount++] = static_cast<glIndex_t>(baseVertex + poly[k]);
			outIdx[outCount++] = static_cast<glIndex_t>(baseVertex + poly[k + 1]);
		}
		if (wantCap)
		{
			for (int k = 0; k < polyCount && numCapSegs < R_SLICE_MAX_CAP_SEGS; k++)
			{
				const int a = poly[k], b = poly[(k + 1) % polyCount];
				for (int c = 0; c < m->numCuts; c++)
				{
					if (vd[a][c] == 0.0f && vd[b][c] == 0.0f && numCapSegs < R_SLICE_MAX_CAP_SEGS)
					{
						capSeg[numCapSegs][0] = a;
						capSeg[numCapSegs][1] = b;
						capSeg[numCapSegs][2] = c;
						numCapSegs++;
					}
				}
			}
		}
	}

	if (wantCap && fastBones && numCapSegs > 0)
	{
		sumWind();
	}

	if (seamPass && outCount > 0)
	{
		// vertex colours from the heat, fading with the distance from the cut; pushed a little off the skin
		float rgb[3];
		const float heat = R_SliceSeamRgb(ent->e, rgb);
		for (int j = 0; j < nextVert; j++)
		{
			float dist = 1000.0f;
			for (int c = 0; c < m->numCuts; c++)
			{
				const float d = -vd[j][c] < 0.0f ? 0.0f : -vd[j][c];
				if (d < dist)
				{
					dist = d;
				}
			}
			float k = 1.0f - dist / R_SLICE_SEAM_WIDTH;
			k = k < 0.0f ? 0.0f : k * k;
			const int g = baseVertex + j;
			s_sliceSeamK[g] = k; // SJE r_saberSliceFast 16
			for (int x = 0; x < 3; x++)
			{
				tess.vertexColors[g][x] = static_cast<byte>(255.0f * rgb[x]);
				tess.xyz[g][x] += 0.2f * tess.normal[g][x];
			}
			tess.vertexColors[g][3] = static_cast<byte>(255.0f * (k * heat));
			tess.texCoords[g][0][0] = tess.texCoords[g][0][1] = 0.5f; // the cap image's white middle
		}
	}

	if (wantCap && numCapSegs > 0 && windSign != 0.0f)
	{
		// join the segments into loops: their ends meet at the same points (each clipped triangle made its own
		// copies), found by position on a 1/16 unit grid; one loop (or several, e.g. both legs) per cut plane
		static int parent[R_SLICE_MAX_CAP_SEGS * 2];
		static long long keyOf[R_SLICE_MAX_CAP_SEGS * 2];
		const int numEnds = numCapSegs * 2;
		for (int i = 0; i < numEnds; i++)
		{
			const int lv = capSeg[i >> 1][i & 1];
			const float* p = tess.xyz[baseVertex + lv];
			const long long qx = static_cast<long long>(floorf(p[0] * 16.0f + 0.5f)) & 0xFFFFF;
			const long long qy = static_cast<long long>(floorf(p[1] * 16.0f + 0.5f)) & 0xFFFFF;
			const long long qz = static_cast<long long>(floorf(p[2] * 16.0f + 0.5f)) & 0xFFFFF;
			keyOf[i] = (static_cast<long long>(capSeg[i >> 1][2]) << 60) ^ (qx << 40) ^ (qy << 20) ^ qz;
			parent[i] = i;
		}
		auto findRoot = [&](int i)
			{
				while (parent[i] != i)
				{
					parent[i] = parent[parent[i]];
					i = parent[i];
				}
				return i;
			};
		auto unite = [&](const int a, const int b)
			{
				const int ra = findRoot(a), rb = findRoot(b);
				if (ra != rb)
				{
					parent[ra] = rb;
				}
			};
		// the two ends of a segment belong together; ends at the same point too (sort by key)
		static int order[R_SLICE_MAX_CAP_SEGS * 2];
		for (int i = 0; i < numEnds; i++)
		{
			order[i] = i;
			if (i & 1)
			{
				unite(i - 1, i);
			}
		}
		std::sort(order, order + numEnds, [](const int a, const int b) { return keyOf[a] < keyOf[b]; });
		for (int i = 1; i < numEnds; i++)
		{
			if (keyOf[order[i]] == keyOf[order[i - 1]])
			{
				unite(order[i], order[i - 1]);
			}
		}
		// one centre per loop: the length-weighted middle of its segments
		static float centre[R_SLICE_MAX_CAP_SEGS][4];
		static int centreVert[R_SLICE_MAX_CAP_SEGS];
		for (int s = 0; s < numCapSegs; s++)
		{
			centre[s][0] = centre[s][1] = centre[s][2] = centre[s][3] = 0.0f;
			centreVert[s] = -1;
		}
		for (int s = 0; s < numCapSegs; s++)
		{
			const int r = findRoot(s * 2) >> 1;
			const float* a = tess.xyz[baseVertex + capSeg[s][0]];
			const float* b = tess.xyz[baseVertex + capSeg[s][1]];
			const float len = Distance(a, b);
			for (int x = 0; x < 3; x++)
			{
				centre[r][x] += 0.5f * len * (a[x] + b[x]);
			}
			centre[r][3] += len;
		}
		auto addCapVert = [&](const float* p, const float* n, const float* ta, const float* tb) -> int
			{
				if (baseVertex + nextVert >= SHADER_MAX_VERTEXES - 1 || nextVert >= SHADER_MAX_VERTEXES)
				{
					s_sliceNoRoom = true; // SJE r_saberSliceFast 16: a pass that ran out of room is not kept
					return -1;
				}
				const int lv = nextVert++;
				const int g = baseVertex + lv;
				VectorCopy(p, tess.xyz[g]);
				tess.xyz[g][3] = 1.0f;
				VectorCopy(n, tess.normal[g]);
				tess.normal[g][3] = 0.0f;
				tess.texCoords[g][0][0] = DotProduct(p, ta) * (1.0f / 40.0f);
				tess.texCoords[g][0][1] = DotProduct(p, tb) * (1.0f / 40.0f);
				for (int x = 0; x < 4; x++)
				{
					tess.svars.colors[g][x] = 255;
					tess.vertexColors[g][x] = 255;
				}
				for (int cc = 0; cc < m->numCuts; cc++)
				{
					vd[lv][cc] = 0.0f;
				}
				return lv;
			};
		for (int s = 0; s < numCapSegs; s++)
		{
			const int c = capSeg[s][2];
			const int r = findRoot(s * 2) >> 1;
			if (centre[r][3] <= 1e-4f)
			{
				continue;
			}
			// the cap faces the cut away side; drawn by the inside shader (it shows the faces that point away
			// from the camera), so it is wound like a mesh triangle whose outside points into the body
			vec3_t into, ta, tb;
			VectorScale(m->plane[c], -m->sign[c], into);
			VectorNormalize(into);
			PerpendicularVector(ta, into);
			CrossProduct(into, ta, tb);
			if (centreVert[r] < 0)
			{
				vec3_t cp;
				VectorScale(centre[r], 1.0f / centre[r][3], cp);
				centreVert[r] = addCapVert(cp, into, ta, tb);
				if (centreVert[r] < 0)
				{
					break;
				}
			}
			int a = addCapVert(tess.xyz[baseVertex + capSeg[s][0]], into, ta, tb);
			int b = addCapVert(tess.xyz[baseVertex + capSeg[s][1]], into, ta, tb);
			if (a < 0 || b < 0)
			{
				break;
			}
			vec3_t e1, e2, cr;
			VectorSubtract(tess.xyz[baseVertex + a], tess.xyz[baseVertex + centreVert[r]], e1);
			VectorSubtract(tess.xyz[baseVertex + b], tess.xyz[baseVertex + centreVert[r]], e2);
			CrossProduct(e1, e2, cr);
			const float facing = DotProduct(cr, into);
			if (facing == 0.0f)
			{
				continue;
			}
			if ((facing > 0.0f) != (windSign > 0.0f))
			{
				const int sw = a;
				a = b;
				b = sw;
			}
			if (baseIndex + outCount + 3 > SHADER_MAX_INDEXES)
			{
				s_sliceNoRoom = true; // SJE r_saberSliceFast 16
				break;
			}
			outIdx[outCount++] = static_cast<glIndex_t>(baseVertex + centreVert[r]);
			outIdx[outCount++] = static_cast<glIndex_t>(baseVertex + a);
			outIdx[outCount++] = static_cast<glIndex_t>(baseVertex + b);
		}
	}

	// SJE r_saberSliceFast 2 (DH 2026-12-03 "die fps sinken ein bei vielen koerperteilen"): only the vertices the kept
	// triangles use stay in tess. Every vertex of the surface was written to it, and the stage iterator lights (and the
	// driver sends) every vertex in tess - on a cut body most of a surface a cut runs through is gone, and the seam band
	// and the inside use a sliver of it. The used ones move down in their order (each to a place at or before its own),
	// the indexes follow. Not for cloth (its folds and subdivision after the clip go by the surface's own numbers).
	if (dropUnused)
	{
		static int remap[SHADER_MAX_VERTEXES];
		for (int j = 0; j < nextVert; j++)
		{
			remap[j] = -1;
		}
		for (int t = 0; t < outCount; t++)
		{
			remap[static_cast<int>(outIdx[t]) - baseVertex] = 0;
		}
		int used = 0;
		for (int j = 0; j < nextVert; j++)
		{
			if (remap[j] < 0)
			{
				continue;
			}
			remap[j] = used;
			if (used != j)
			{
				const int from = baseVertex + j, to = baseVertex + used;
				memcpy(tess.xyz[to], tess.xyz[from], sizeof(tess.xyz[0]));
				memcpy(tess.normal[to], tess.normal[from], sizeof(tess.normal[0]));
				memcpy(tess.texCoords[to], tess.texCoords[from], sizeof(tess.texCoords[0]));
				memcpy(tess.vertexColors[to], tess.vertexColors[from], sizeof(tess.vertexColors[0]));
				memcpy(tess.vertexAlphas[to], tess.vertexAlphas[from], sizeof(tess.vertexAlphas[0]));
				tess.vertexdlight_bits[to] = tess.vertexdlight_bits[from];
				memcpy(tess.svars.colors[to], tess.svars.colors[from], sizeof(tess.svars.colors[0]));
				s_sliceSeamK[to] = s_sliceSeamK[from]; // SJE r_saberSliceFast 16
			}
			used++;
		}
		if (used < nextVert)
		{
			for (int t = 0; t < outCount; t++)
			{
				outIdx[t] = static_cast<glIndex_t>(baseVertex + remap[static_cast<int>(outIdx[t]) - baseVertex]);
			}
			nextVert = used;
		}
	}

	memcpy(&tess.indexes[baseIndex], outIdx, sizeof(glIndex_t) * outCount);
	*outNumIndexes = outCount;
	return nextVert;
}

// SJE r_meshClothFolds (0.5; 0 = off): mesh cloth darkens the valleys of its folds. A coarse cape has too few points for
// its folds to shade themselves: lit by the vertex normals alone, a fold between two points is a soft gradient at best,
// and in ambient light nothing at all. Each point is shaded by how deep it lies in a valley of the cloth as it is drawn -
// the mean height of its neighbours over its tangent plane, as a part of their distance (a curvature measure, as in
// cavity shading) - beyond what the model's own bind shape has there (painted folds are not darkened twice): from
// MC_FOLD_LO on, up to this much darker at MC_FOLD_HI. Points with the same place in the model (texture seams) count
// as one. Drawing only; the shade is one byte per vertex in tess (ComputeColors multiplies the stage colours by it).
struct mcFold_t
{
	std::vector<int> group;		// per vertex: its group (vertices at the same bind place)
	std::vector<int> start, nb;	// per group: where its neighbour groups start in nb (+ 1 entry)
	std::vector<float> bind;	// per group: the bind shape's valley measure
};
static std::unordered_map<const mdxmSurface_t*, mcFold_t> s_mcFold;
static cvar_t* mc_folds = nullptr;
static void RB_MeshClothFoldsClear()
{
	s_mcFold.clear();
}
static const float MC_FOLD_LO = 0.02f;	// valley measure (beyond the bind shape's) from which a point is darkened ...
static const float MC_FOLD_HI = 0.22f;	// ... and at which it is darkened in full (running capes: a tenth of the points are over 0.15,
// one in a hundred over 0.3 - measured on Dooku, Vader and the Mandalorian)

static float MC_FoldValley(const mcFold_t& f, const int g, const float* gp, const float* gn)
{
	const float* p = &gp[static_cast<size_t>(g) * 3], * n = &gn[static_cast<size_t>(g) * 3];
	float h = 0.0f, len = 0.0f;
	for (int k = f.start[g]; k < f.start[static_cast<size_t>(g) + 1]; k++)
	{
		const float* q = &gp[static_cast<size_t>(f.nb[k]) * 3];
		const float d[3] = { q[0] - p[0], q[1] - p[1], q[2] - p[2] };
		h += n[0] * d[0] + n[1] * d[1] + n[2] * d[2];
		len += sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
	}
	return len > 1e-4f ? h / len : 0.0f;
}

// group positions and unit normals from per-vertex data (stride floats apart)
static void MC_FoldGather(const mcFold_t& f, const int numGroups, const float* xyz, const float* nrm, const int stride, std::vector<float>& gp, std::vector<float>& gn)
{
	gp.assign(static_cast<size_t>(numGroups) * 3, 0.0f);
	gn.assign(static_cast<size_t>(numGroups) * 3, 0.0f);
	static std::vector<int> cnt;
	cnt.assign(numGroups, 0);
	for (size_t i = 0; i < f.group.size(); i++)
	{
		const int g = f.group[i];
		for (int c = 0; c < 3; c++)
		{
			gp[static_cast<size_t>(g) * 3 + c] += xyz[i * stride + c];
			gn[static_cast<size_t>(g) * 3 + c] += nrm[i * stride + c];
		}
		cnt[g]++;
	}
	for (int g = 0; g < numGroups; g++)
	{
		float* p = &gp[static_cast<size_t>(g) * 3], * n = &gn[static_cast<size_t>(g) * 3];
		const float ic = cnt[g] > 0 ? 1.0f / cnt[g] : 0.0f;
		p[0] *= ic; p[1] *= ic; p[2] *= ic;
		const float l = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
		if (l > 1e-6f) { n[0] /= l; n[1] /= l; n[2] /= l; }
	}
}

static void RB_MeshClothFolds(const mdxmSurface_t* surface, const int baseVertex, const int numVerts)
{
	if (!mc_folds)
	{
		mc_folds = ri.Cvar_Get("r_meshClothFolds", "0.5", CVAR_ARCHIVE_ND);
	}
	const float strength = mc_folds->value > 1.0f ? 1.0f : mc_folds->value;
	if (!(strength > 0.0f) || numVerts < 3 || baseVertex < 0 || baseVertex + numVerts > SHADER_MAX_VERTEXES)
	{
		return;
	}
	static std::vector<float> gp, gn;
	auto it = s_mcFold.find(surface);
	if (it == s_mcFold.end())
	{
		if (s_mcFold.size() > 512)
		{
			s_mcFold.clear();
		}
		mcFold_t f;
		const mdxmVertex_t* v = reinterpret_cast<const mdxmVertex_t*>(reinterpret_cast<const byte*>(surface) + surface->ofsVerts);
		// vertices at the same bind place are one group
		std::unordered_map<unsigned long long, int> at;
		f.group.resize(numVerts);
		int numGroups = 0;
		for (int i = 0; i < numVerts; i++)
		{
			unsigned long long key = 0;
			for (int c = 0; c < 3; c++)
			{
				key = key * 2097169ULL + static_cast<unsigned long long>(static_cast<long long>(floorf(v[i].vertCoords[c] * 64.0f + 0.5f)) + 1048576LL);
			}
			const auto found = at.find(key);
			if (found == at.end())
			{
				at.emplace(key, numGroups);
				f.group[i] = numGroups++;
			}
			else
			{
				f.group[i] = found->second;
			}
		}
		// each group's neighbour groups, from the triangles
		std::vector<std::vector<int>> nbs(numGroups);
		const int* tri = reinterpret_cast<const int*>(reinterpret_cast<const byte*>(surface) + surface->ofsTriangles);
		for (int k = 0; k < surface->numTriangles; k++)
		{
			for (int e = 0; e < 3; e++)
			{
				const int ia = tri[k * 3 + e], ib = tri[k * 3 + (e + 1) % 3];
				if (ia < 0 || ia >= numVerts || ib < 0 || ib >= numVerts)
				{
					continue;
				}
				const int a = f.group[ia], b = f.group[ib];
				if (a == b)
				{
					continue;
				}
				if (std::find(nbs[a].begin(), nbs[a].end(), b) == nbs[a].end()) nbs[a].push_back(b);
				if (std::find(nbs[b].begin(), nbs[b].end(), a) == nbs[b].end()) nbs[b].push_back(a);
			}
		}
		f.start.resize(static_cast<size_t>(numGroups) + 1);
		for (int g = 0; g < numGroups; g++)
		{
			f.start[g] = static_cast<int>(f.nb.size());
			f.nb.insert(f.nb.end(), nbs[g].begin(), nbs[g].end());
		}
		f.start[numGroups] = static_cast<int>(f.nb.size());
		// the bind shape's own valleys
		std::vector<float> bp(static_cast<size_t>(numVerts) * 3), bn(static_cast<size_t>(numVerts) * 3);
		for (int i = 0; i < numVerts; i++)
		{
			for (int c = 0; c < 3; c++)
			{
				bp[static_cast<size_t>(i) * 3 + c] = v[i].vertCoords[c];
				bn[static_cast<size_t>(i) * 3 + c] = v[i].normal[c];
			}
		}
		MC_FoldGather(f, numGroups, bp.data(), bn.data(), 3, gp, gn);
		f.bind.resize(numGroups);
		for (int g = 0; g < numGroups; g++)
		{
			f.bind[g] = MC_FoldValley(f, g, gp.data(), gn.data());
		}
		it = s_mcFold.emplace(surface, std::move(f)).first;
	}
	const mcFold_t& f = it->second;
	if (static_cast<int>(f.group.size()) != numVerts)
	{
		return;
	}
	const int numGroups = static_cast<int>(f.bind.size());
	MC_FoldGather(f, numGroups, &tess.xyz[baseVertex][0], &tess.normal[baseVertex][0], 4, gp, gn);
	static std::vector<unsigned char> gs;
	gs.resize(numGroups);
	bool any = false;
	for (int g = 0; g < numGroups; g++)
	{
		float x = (MC_FoldValley(f, g, gp.data(), gn.data()) - f.bind[g] - MC_FOLD_LO) * (1.0f / (MC_FOLD_HI - MC_FOLD_LO));
		x = x < 0.0f ? 0.0f : (x > 1.0f ? 1.0f : x);
		x = x * x * (3.0f - 2.0f * x);
		gs[g] = static_cast<unsigned char>(255.0f * (1.0f - strength * x) + 0.5f);
		any = any || gs[g] < 255;
	}
	if (!any && tess.clothShadeNum == 0)
	{
		return;	// nothing to darken in this batch so far
	}
	// vertices of the batch before this surface are lit as they are
	for (int i = tess.clothShadeNum; i < baseVertex; i++)
	{
		tess.clothShade[i] = 255;
	}
	for (int i = 0; i < numVerts; i++)
	{
		tess.clothShade[baseVertex + i] = gs[f.group[i]];
	}
	tess.clothShadeNum = baseVertex + numVerts;
}

// SJE: r_meshClothSubdiv (0 = off, 1 = on, 2 = twice). A coarse cape (Vader's: 10-15 units between points) is drawn
// with flat facets and straight edges, most visibly along its outline and in its folds. Mesh cloth surfaces are
// drawn with each triangle split in four, the new points on the smooth curved patch through the corners and their
// normals (MC_EdgePoint: PN triangles). Drawing only: the simulation and the model are untouched. Triangles sharing
// an edge share its new point, and the copies of a point at a texture seam get theirs at the same spot (the cloth
// gives them the same position and normal), so no cracks open.
static int RB_MeshClothSubdivRoom(const int verts, const int tris, const int levels)
{
	int v = verts, t = tris, lv = 0;
	for (; lv < levels; lv++)
	{
		if (v + 3 * t >= SHADER_MAX_VERTEXES || 12 * t >= SHADER_MAX_INDEXES)
		{
			break;
		}
		v += 3 * t;
		t *= 4;
	}
	return lv;
}

static void RB_MeshClothSubdivide(const int firstVert, const int firstIndex)
{
	const int nv = tess.numVertexes - firstVert;
	const int ni = tess.numIndexes - firstIndex;
	const int nt = ni / 3;
	if (nt <= 0 || nv <= 0 || nv >= 4096)
	{
		return;
	}
	if (tess.numVertexes + 3 * nt >= SHADER_MAX_VERTEXES || tess.numIndexes + 9 * nt >= SHADER_MAX_INDEXES)
	{
		return;
	}
	// the triangles' indexes, copied first: the new ones are written over them (a plain loop with its bound checked
	// rather than memcpy, so code analysis can see every read below is of a copied index, C6385)
	const int n3 = nt * 3;
	if (n3 > SHADER_MAX_INDEXES || firstIndex < 0 || firstIndex + n3 > SHADER_MAX_INDEXES)
	{
		return;
	}
	static glIndex_t oldIdx[SHADER_MAX_INDEXES];
	for (int i = 0; i < n3; i++)
	{
		oldIdx[i] = tess.indexes[firstIndex + i];
	}
	// edge -> its new point: open addressing, keyed by the two local vertex numbers (12 bits each)
	constexpr int HB = 15, HS = 1 << HB;
	static int hKey[HS], hVal[HS], hUsed[HS];
	int nUsed = 0;
	auto edgePoint = [&](const int a, const int b) -> glIndex_t
		{
			const int la = a - firstVert, lb = b - firstVert;
			const int key = (la < lb ? (la << 12) | lb : (lb << 12) | la) + 1;
			unsigned h = (static_cast<unsigned>(key) * 2654435761u) >> (32 - HB);
			while (hKey[h])
			{
				if (hKey[h] == key)
				{
					return static_cast<glIndex_t>(hVal[h]);
				}
				h = (h + 1) & (HS - 1);
			}
			const int v = tess.numVertexes++;
			MC_EdgePoint(tess.xyz[a], tess.normal[a], tess.xyz[b], tess.normal[b], tess.xyz[v], tess.normal[v], mc_subdivMean ? mc_subdivMean->integer : 1);
			tess.xyz[v][3] = tess.xyz[a][3];
			tess.normal[v][3] = tess.normal[a][3];
			if (tess.clothShadeNum > 0)	// SJE r_meshClothFolds
			{
				tess.clothShade[v] = static_cast<byte>((tess.clothShade[a] + tess.clothShade[b] + 1) >> 1);
			}
			for (int s = 0; s < NUM_TEX_COORDS; s++)
			{
				tess.texCoords[v][s][0] = 0.5f * (tess.texCoords[a][s][0] + tess.texCoords[b][s][0]);
				tess.texCoords[v][s][1] = 0.5f * (tess.texCoords[a][s][1] + tess.texCoords[b][s][1]);
			}
			// DH 2026-12-03: and the colours, the mean of the two ends. The saber cut's seam band on cut cloth is drawn in
			// vertex colours (rgbGen / alphaGen vertex): a new point had whatever an earlier batch had left at its place in
			// tess, so parts of the band came out grey or in another surface's colours, depending on what was drawn before
			for (int x = 0; x < 4; x++)
			{
				tess.vertexColors[v][x] = static_cast<byte>((tess.vertexColors[a][x] + tess.vertexColors[b][x] + 1) >> 1);
				tess.vertexAlphas[v][x] = static_cast<byte>((tess.vertexAlphas[a][x] + tess.vertexAlphas[b][x] + 1) >> 1);
				tess.svars.colors[v][x] = static_cast<byte>((tess.svars.colors[a][x] + tess.svars.colors[b][x] + 1) >> 1);
			}
			tess.vertexdlight_bits[v] = tess.vertexdlight_bits[a] | tess.vertexdlight_bits[b];
			hKey[h] = key;
			hVal[h] = v;
			hUsed[nUsed++] = static_cast<int>(h);
			return static_cast<glIndex_t>(v);
		};
	glIndex_t* out = &tess.indexes[firstIndex];
	for (int i = 0; i + 2 < n3; i += 3)
	{
		const glIndex_t a = oldIdx[i], b = oldIdx[i + 1], c = oldIdx[i + 2];
		const glIndex_t ab = edgePoint(a, b), bc = edgePoint(b, c), ca = edgePoint(c, a);
		*out++ = a; *out++ = ab; *out++ = ca;
		*out++ = ab; *out++ = b; *out++ = bc;
		*out++ = ca; *out++ = bc; *out++ = c;
		*out++ = ab; *out++ = bc; *out++ = ca;
	}
	tess.numIndexes = firstIndex + nt * 12;
	for (int i = 0; i < nUsed; i++)
	{
		hKey[hUsed[i]] = 0;
	}
}

/*
RB_SliceGlowKeep / RB_SliceGlowReuse (SJE r_saberSliceFast 4, DH 2026-12-03 "die fps sinken ein bei vielen
koerperteilen"): with dynamic glow the back end draws the list a second time, only the shaders with a glow stage - a
hot cut's inside and its seam band. Each of those cut surfaces was copied and clipped again for it, to exactly the
same vertices and triangles. The main pass keeps what it wrote to tess for such a surface, the glow pass copies it
back. One view at a time (RB_SliceGlowReset at the start of RB_DrawSurfs); not for cloth.
*/
struct sliceGlowKeep_t
{
	int vertOfs, numVerts, idxOfs, numIdx;
};
static std::unordered_map<const CRenderableSurface*, sliceGlowKeep_t> s_sgKeep;
static std::vector<float> s_sgXyz, s_sgNormal, s_sgTex;
static std::vector<byte> s_sgVertColor, s_sgVertAlpha, s_sgColor;
static std::vector<int> s_sgDlight;
static std::vector<glIndex_t> s_sgIdx;

void RB_SliceGlowReset()
{
	if (s_sgKeep.empty())
	{
		return;
	}
	s_sgKeep.clear();
	s_sgXyz.clear();
	s_sgNormal.clear();
	s_sgTex.clear();
	s_sgVertColor.clear();
	s_sgVertAlpha.clear();
	s_sgColor.clear();
	s_sgDlight.clear();
	s_sgIdx.clear();
}

static void RB_SliceGlowKeep(const CRenderableSurface* surf, const int baseVertex, const int baseIndex, const bool isCloth)
{
	extern bool g_bRenderGlowingObjects;
	extern bool g_bDynamicGlowSupported;
	if (g_bRenderGlowingObjects || isCloth || !(R_SliceOption(3) & 4) || !g_bDynamicGlowSupported || !(r_DynamicGlow->integer)
		|| !tess.shader || !tess.shader->hasGlow || !backEnd.currentEntity || !(backEnd.currentEntity->e.renderfx & RF_SABERSLICE)
		|| backEnd.currentEntity->e.sliceCount <= 0)
	{
		return;
	}
	const int nv = tess.numVertexes - baseVertex, ni = tess.numIndexes - baseIndex;
	if (nv < 0 || ni < 0)
	{
		return;
	}
	const sliceGlowKeep_t k = { static_cast<int>(s_sgXyz.size() / 4), nv, static_cast<int>(s_sgIdx.size()), ni };
	s_sgXyz.insert(s_sgXyz.end(), &tess.xyz[baseVertex][0], &tess.xyz[baseVertex][0] + 4 * nv);
	s_sgNormal.insert(s_sgNormal.end(), &tess.normal[baseVertex][0], &tess.normal[baseVertex][0] + 4 * nv);
	s_sgTex.insert(s_sgTex.end(), &tess.texCoords[baseVertex][0][0], &tess.texCoords[baseVertex][0][0] + 2 * NUM_TEX_COORDS * nv);
	s_sgVertColor.insert(s_sgVertColor.end(), &tess.vertexColors[baseVertex][0], &tess.vertexColors[baseVertex][0] + 4 * nv);
	s_sgVertAlpha.insert(s_sgVertAlpha.end(), &tess.vertexAlphas[baseVertex][0], &tess.vertexAlphas[baseVertex][0] + 4 * nv);
	s_sgColor.insert(s_sgColor.end(), &tess.svars.colors[baseVertex][0], &tess.svars.colors[baseVertex][0] + 4 * nv);
	s_sgDlight.insert(s_sgDlight.end(), &tess.vertexdlight_bits[baseVertex], &tess.vertexdlight_bits[baseVertex] + nv);
	for (int t = 0; t < ni; t++)
	{
		s_sgIdx.push_back(static_cast<glIndex_t>(tess.indexes[baseIndex + t] - baseVertex));
	}
	s_sgKeep[surf] = k;
}

static bool RB_SliceGlowReuse(const CRenderableSurface* surf)
{
	extern bool g_bRenderGlowingObjects;
	if (!g_bRenderGlowingObjects || s_sgKeep.empty())
	{
		return false;
	}
	const auto it = s_sgKeep.find(surf);
	if (it == s_sgKeep.end())
	{
		return false;
	}
	const sliceGlowKeep_t& k = it->second;
	RB_CheckOverflow(k.numVerts, k.numIdx);
	const int baseVertex = tess.numVertexes, baseIndex = tess.numIndexes;
	if (k.numVerts > 0)
	{
		const size_t v = static_cast<size_t>(k.vertOfs);
		memcpy(&tess.xyz[baseVertex][0], &s_sgXyz[v * 4], sizeof(float) * 4 * k.numVerts);
		memcpy(&tess.normal[baseVertex][0], &s_sgNormal[v * 4], sizeof(float) * 4 * k.numVerts);
		memcpy(reinterpret_cast<float*>(tess.texCoords) + static_cast<size_t>(baseVertex) * 2 * NUM_TEX_COORDS, &s_sgTex[v * 2 * NUM_TEX_COORDS], sizeof(float) * 2 * NUM_TEX_COORDS * k.numVerts); // (the whole block: all its texture sets)
		memcpy(&tess.vertexColors[baseVertex][0], &s_sgVertColor[v * 4], 4 * k.numVerts);
		memcpy(&tess.vertexAlphas[baseVertex][0], &s_sgVertAlpha[v * 4], 4 * k.numVerts);
		memcpy(&tess.svars.colors[baseVertex][0], &s_sgColor[v * 4], 4 * k.numVerts);
		memcpy(&tess.vertexdlight_bits[baseVertex], &s_sgDlight[v], sizeof(int) * k.numVerts);
	}
	for (int t = 0; t < k.numIdx; t++)
	{
		tess.indexes[baseIndex + t] = static_cast<glIndex_t>(baseVertex + s_sgIdx[static_cast<size_t>(k.idxOfs) + t]);
	}
	tess.numVertexes += k.numVerts;
	tess.numIndexes += k.numIdx;
	if (tess.clothShadeNum > 0) // as the surface's own path does for a surface that is not cloth (r_meshClothFolds)
	{
		for (int g = tess.clothShadeNum; g < tess.numVertexes; g++)
		{
			tess.clothShade[g] = 255;
		}
		tess.clothShadeNum = tess.numVertexes;
	}
	return true;
}

/*
RB_SliceOwnBatch (DH 2026-12-03): in the inside and the seam band pass each surface of a cut model is drawn in a batch
of its own. Those shaders add light in their later stages (the cut face's blood and glow, the band's glow), and the
stage iterator draws one stage for the whole batch before the next: where two cut faces lie on each other (armour over
the body, cut by the same plane) a shared batch added the covered face's light as well - twice as bright there, and
only where the two had happened to share a batch, which depended on how full it was. Alone, each surface is drawn
whole before the next, as surfaces of two different shaders always were. Not in the glow pass: only the adding stages
are drawn there, and their sum is the same in any order.
*/
static void RB_SliceOwnBatch()
{
	extern bool g_bRenderGlowingObjects;
	const trRefEntity_t* const ent = backEnd.currentEntity;
	if (g_bRenderGlowingObjects || !ent || !(ent->e.renderfx & RF_SABERSLICE) || ent->e.sliceCount <= 0 || !tess.shader
		|| tess.numVertexes <= 0 || !(R_SliceIsInsideShader(tess.shader) || tess.shader == tr.saberSliceSeamShader))
	{
		return;
	}
	RB_EndSurface();
	RB_BeginSurface(tess.shader, tess.fogNum);
}

/*
RB_SliceMemoTake / RB_SliceMemoKeep (SJE r_saberSliceFast 16, DH 2026-12-03 "je mehr koerperstuecke da liegen umso mehr
dropt die fps"): the parts of cut bodies lie still most of the time, yet each pass (main, inside, seam band) of each of
their surfaces was skinned, clipped and capped anew in every frame - with 20 cut bodies right after the cuts that was
half of the frame. Counted on 20 cut bodies: 92 % of the passes had the same input as the frame before, right after the
cuts 85 % with the seam band's heat set aside. What a pass left in tess is kept, with what it was made from: the
matrices of the bones the surface's vertices are skinned with, the cut planes and modes, the options. A later frame
with the same inputs takes it back - the same numbers, so the same picture; the seam band's colours are made from that
frame's heat, as the clipper makes them. Not for cloth (simulated), a surface with gore marks (they read the skinned
surface), a bolt-on (its modes come from where it sits on the body), r_smp, a pass the clipper ran out of room for. Let
go when not drawn for a while, and all of it at a renderer restart and a new level (surfaces and shaders may then be
others at the same addresses). A pass is kept anew at most every 16th frame: one whose inputs keep changing (MP's
ragdolls do not settle) was copied into the memo in every frame and hardly ever taken back.
(2026-12-21) r_saberSliceFast 32: lying bodies and pieces are never quite still - their bone matrices and cut planes
change in the last digits from frame to frame (2^-16 seen in the matrices).
Five cut battle droids lying still: 140 passes a frame were clipped again for that alone (and 274 taken back).
With bit 32 a pass is taken back when no value differs from the kept one by more than R_SLICE_MEMO_TURN (the
turning part of a matrix, the plane's direction) or R_SLICE_MEMO_MOVE (a position, the plane's distance, in units):
what is drawn then lies at most about 0.005 units from where the clipper would put it (a 50 unit body), far below
a pixel, and it is always measured against the kept pass, so it does not add up. Anything that really moves is
clipped anew as before.
*/
struct sliceMemoKey_t
{
	const void* bones;
	const void* surface;
	const void* shader;
	bool operator==(const sliceMemoKey_t& o) const
	{
		return bones == o.bones && surface == o.surface && shader == o.shader;
	}
};
struct sliceMemoKeyHash_t
{
	size_t operator()(const sliceMemoKey_t& k) const
	{
		size_t h = std::hash<const void*>()(k.bones);
		h ^= std::hash<const void*>()(k.surface) + 0x9e3779b9 + (h << 6) + (h >> 2);
		h ^= std::hash<const void*>()(k.shader) + 0x9e3779b9 + (h << 6) + (h >> 2);
		return h;
	}
};
struct sliceMemo_t
{
	int frame = 0; // last drawn
	int kept = 0; // the frame it was last kept in (kept again 16 frames later at the earliest)
	int options = 0;
	int numCuts = 0, numBones = 0;
	float plane[MAX_SABER_SLICES][4] = {};
	float sign[MAX_SABER_SLICES] = {};
	std::vector<unsigned char> modes; // numCuts rows of numBones (at most SLICE_MAX_BONES)
	std::vector<float> boneMats; // 12 floats per bone reference the surface's vertices use
	int numVerts = 0, numIdx = 0;
	std::vector<float> xyz, normal, tex;
	std::vector<byte> vertColor, vertAlpha, color;
	std::vector<int> dlight;
	std::vector<glIndex_t> idx; // from the pass's first vertex
	std::vector<float> seamK; // seam band: the fading per vertex before the heat
};
static std::unordered_map<sliceMemoKey_t, sliceMemo_t, sliceMemoKeyHash_t> s_smMemo;
static std::unordered_map<const void*, std::vector<int>> s_smRefs; // per surface: the bone references its vertices use
static int s_smNewest = 0, s_smSwept = 0;
struct sliceMemoPending_t // what RB_SliceMemoTake did not have, for RB_SliceMemoKeep after the clipper
{
	bool valid;
	sliceMemoKey_t key;
	const sliceModes_t* m;
	int options;
};
static sliceMemoPending_t s_smPending = {};

/*
(2026-12-21) r_saberSliceFast 64: RB_G2PrepareDrawSurfs skins every ghoul2 surface on the job workers before the list
is drawn - also the surfaces of cut bodies whose passes the memo then gives back, so that skinning was thrown away.
Five cut battle droids lying still: 117,000 vertices skinned ahead in every frame, 66,000 with this.
Per surface of a cut body (bone cache, surface): the last frame one of its passes was given back and the last frame
one was not. A surface whose passes were all given back in the frame before is left out of the skinning ahead; if
a pass then needs it after all (the part moved), the surface is skinned when drawn, by the same G2_SkinSurface as
on the workers - the same numbers, so the same picture either way. Not for cloth and the rest the memo leaves out
(they are never given back), not with r_smp (no memo).
*/
struct sliceMemoUse_t
{
	int taken = -1;  // the last frame a pass was given back from the memo
	int missed = -1; // the last frame a pass was not
};
static std::unordered_map<sliceMemoKey_t, sliceMemoUse_t, sliceMemoKeyHash_t> s_smUse; // shader left empty in the key

void RB_SliceMemoClear()
{
	s_smMemo.clear();
	s_smRefs.clear();
	s_smNewest = s_smSwept = 0;
	s_smPending = {};
	s_smUse.clear();
}

// the bone references the vertices of a surface are skinned with - all that G2_SkinSurface reads of the bones
static const std::vector<int>& RB_SliceMemoRefs(const mdxmSurface_t* surface)
{
	const auto it = s_smRefs.find(surface);
	if (it != s_smRefs.end())
	{
		return it->second;
	}
	std::vector<unsigned char> used(static_cast<size_t>(surface->numBoneReferences > 0 ? surface->numBoneReferences : 0), 0);
	const auto* v = reinterpret_cast<const mdxmVertex_t*>(reinterpret_cast<const byte*>(surface) + surface->ofsVerts);
	for (int j = 0; j < surface->numVerts; j++, v++)
	{
		const int n = G2_GetVertWeights(v);
		for (int k = 0; k < n; k++)
		{
			const int r = G2_GetVertBoneIndex(v, k);
			if (r >= 0 && r < surface->numBoneReferences)
			{
				used[static_cast<size_t>(r)] = 1;
			}
		}
	}
	std::vector<int>& out = s_smRefs[surface];
	for (int r = 0; r < surface->numBoneReferences; r++)
	{
		if (used[static_cast<size_t>(r)])
		{
			out.push_back(r);
		}
	}
	return out;
}

// the options the clipper's result depends on
static int RB_SliceMemoOptions()
{
	return (R_SliceOption(0) ? 1 : 0) | (R_SliceOption(1) ? 2 : 0) | (R_SliceOption(3) & (2 | 8)) << 2;
}

// (2026-12-21) r_saberSliceFast 32: rows of 4 floats (3 turning values, then a position / distance), compared within
// float rounding; a NaN never counts as near
#define R_SLICE_MEMO_TURN 1.0e-4f
#define R_SLICE_MEMO_MOVE 1.0e-3f
static bool RB_SliceMemoNear(const float* a, const float* b, const int n)
{
	for (int i = 0; i < n; i++)
	{
		if (!(fabsf(a[i] - b[i]) <= ((i & 3) == 3 ? R_SLICE_MEMO_MOVE : R_SLICE_MEMO_TURN)))
		{
			return false;
		}
	}
	return true;
}

static bool RB_SliceMemoSame(const sliceMemo_t& e, CBoneCache* bones, const mdxmSurface_t* surface, const sliceModes_t* m, const int options)
{
	if (e.options != options || e.numCuts != m->numCuts || e.numBones != m->numBones)
	{
		return false;
	}
	const size_t numCuts = static_cast<size_t>(m->numCuts);
	const bool roundingOnly = (R_SliceOption(3) & 32) != 0; // (2026-12-21) within float rounding
	if ((roundingOnly ? !RB_SliceMemoNear(&e.plane[0][0], &m->plane[0][0], static_cast<int>(4 * numCuts))
		: memcmp(e.plane, m->plane, sizeof(float) * 4 * numCuts) != 0) || memcmp(e.sign, m->sign, sizeof(float) * numCuts))
	{
		return false;
	}
	const size_t numBones = static_cast<size_t>(m->numBones < SLICE_MAX_BONES ? m->numBones : SLICE_MAX_BONES);
	for (size_t c = 0; c < numCuts; c++)
	{
		if (memcmp(&e.modes[c * numBones], m->mode[c], numBones))
		{
			return false;
		}
	}
	const int* refs = reinterpret_cast<const int*>(reinterpret_cast<const byte*>(surface) + surface->ofsBoneReferences);
	const std::vector<int>& used = RB_SliceMemoRefs(surface);
	if (e.boneMats.size() != used.size() * 12)
	{
		return false;
	}
	for (size_t i = 0; i < used.size(); i++)
	{
		const float* now = &bones->EvalRender(refs[used[i]]).matrix[0][0];
		if (roundingOnly ? !RB_SliceMemoNear(&e.boneMats[i * 12], now, 12) : memcmp(&e.boneMats[i * 12], now, sizeof(float) * 12) != 0)
		{
			return false;
		}
	}
	return true;
}

// the seam band's colours from the heat now, on vertices kept from an earlier frame (as the clipper colours them)
static void RB_SliceSeamColours(const refEntity_t& e, const float* seamK, const int baseVertex, const int numVerts)
{
	float rgb[3];
	const float heat = R_SliceSeamRgb(e, rgb);
	for (int j = 0; j < numVerts; j++)
	{
		const int g = baseVertex + j;
		for (int x = 0; x < 3; x++)
		{
			tess.vertexColors[g][x] = static_cast<byte>(255.0f * rgb[x]);
		}
		tess.vertexColors[g][3] = static_cast<byte>(255.0f * (seamK[j] * heat));
	}
}

// is this pass of the current entity's surface one for the memo? The modes into *mOut.
static bool RB_SliceMemoFor(const CRenderableSurface* surf, const mdxmSurface_t* surface, const bool isCloth, const sliceModes_t** mOut)
{
	if (!(R_SliceOption(3) & 16) || isCloth || R_SmpActive() || surf->smpXyz || !surface || !surf->boneCache
		|| surface->numVerts <= 0 || surface->numVerts > SHADER_MAX_VERTEXES)
	{
		return false;
	}
#ifdef _G2_GORE
	if (surf->goreChain)
	{
		return false;
	}
#endif
	const trRefEntity_t* ent = backEnd.currentEntity;
	if (!ent || !R_SliceActive(ent->e) || !ent->e.ghoul2)
	{
		return false;
	}
	CGhoul2Info_v& ghoul2 = *static_cast<CGhoul2Info_v*>(ent->e.ghoul2);
	if (!ghoul2.IsValid() || ghoul2.size() < 1 || !ghoul2[0].mValid || !ghoul2[0].mBoneCache || !ghoul2[0].aHeader
		|| surf->boneCache != ghoul2[0].mBoneCache)
	{
		return false;
	}
	const sliceModes_t* m = R_SliceBuildModes(ent->e, *ghoul2[0].mBoneCache, ghoul2[0].aHeader, tr.frameCount);
	if (!m)
	{
		return false;
	}
	*mOut = m;
	return true;
}

// true: the pass was kept from an earlier frame with the same inputs and is now in tess, from *outBaseVertex /
// *outBaseIndex (a batch without room for it is drawn first - where the clipper would have run out of room)
static bool RB_SliceMemoTake(const CRenderableSurface* surf, const mdxmSurface_t* surface, const bool isCloth, int* outBaseVertex, int* outBaseIndex)
{
	s_smPending.valid = false;
	const sliceModes_t* m = nullptr;
	if (!RB_SliceMemoFor(surf, surface, isCloth, &m))
	{
		if (!s_smUse.empty() && backEnd.currentEntity && (backEnd.currentEntity->e.renderfx & RF_SABERSLICE) && surf)
		{
			const auto u = s_smUse.find({ surf->boneCache, surface, nullptr }); // (r_saberSliceFast 64) e.g. gore marks now
			if (u != s_smUse.end())
			{
				u->second.missed = tr.frameCount;
			}
		}
		return false;
	}
	if (tr.frameCount < s_smNewest)
	{
		RB_SliceMemoClear(); // the frame count started over (a renderer restart)
	}
	s_smNewest = tr.frameCount;
	if (tr.frameCount - s_smSwept > 64)
	{
		for (auto it = s_smMemo.begin(); it != s_smMemo.end();)
		{
			it = tr.frameCount - it->second.frame > 32 ? s_smMemo.erase(it) : std::next(it);
		}
		for (auto it = s_smUse.begin(); it != s_smUse.end();)
		{
			it = tr.frameCount - (std::max)(it->second.taken, it->second.missed) > 32 ? s_smUse.erase(it) : std::next(it);
		}
		s_smSwept = tr.frameCount;
	}
	const sliceMemoKey_t key = { surf->boneCache, surface, tess.shader };
	const int options = RB_SliceMemoOptions();
	sliceMemoUse_t& use = s_smUse[{ surf->boneCache, surface, nullptr }]; // (r_saberSliceFast 64)
	const int missedBefore = use.missed;
	use.missed = tr.frameCount; // unless it is given back below
	const auto it = s_smMemo.find(key);
	if (it == s_smMemo.end())
	{
		s_smPending = { true, key, m, options };
		return false;
	}
	sliceMemo_t& e = it->second;
	e.frame = tr.frameCount;
	if (!RB_SliceMemoSame(e, surf->boneCache, surface, m, options))
	{
		// other inputs: kept anew after the clipper - but not more often than every 16th frame. A part that keeps
		// moving (MP's ragdolls do not settle) was copied into the memo in every frame and hardly ever taken back;
		// once it lies still it is taken back again 16 frames later at the most
		if (tr.frameCount - e.kept >= 16)
		{
			s_smPending = { true, key, m, options };
		}
		return false;
	}
	use.missed = missedBefore;
	use.taken = tr.frameCount;
	RB_CheckOverflow(e.numVerts, e.numIdx);
	const int baseVertex = tess.numVertexes, baseIndex = tess.numIndexes;
	*outBaseVertex = baseVertex;
	*outBaseIndex = baseIndex;
	if (e.numVerts > 0)
	{
		const size_t n = static_cast<size_t>(e.numVerts);
		memcpy(&tess.xyz[baseVertex][0], e.xyz.data(), sizeof(float) * 4 * n);
		memcpy(&tess.normal[baseVertex][0], e.normal.data(), sizeof(float) * 4 * n);
		memcpy(reinterpret_cast<float*>(tess.texCoords) + static_cast<size_t>(baseVertex) * 2 * NUM_TEX_COORDS, e.tex.data(), sizeof(float) * 2 * NUM_TEX_COORDS * n); // (the whole block: all its texture sets)
		memcpy(&tess.vertexColors[baseVertex][0], e.vertColor.data(), 4 * n);
		memcpy(&tess.vertexAlphas[baseVertex][0], e.vertAlpha.data(), 4 * n);
		memcpy(&tess.svars.colors[baseVertex][0], e.color.data(), 4 * n);
		memcpy(&tess.vertexdlight_bits[baseVertex], e.dlight.data(), sizeof(int) * n);
	}
	for (int t = 0; t < e.numIdx; t++)
	{
		tess.indexes[baseIndex + t] = static_cast<glIndex_t>(baseVertex + e.idx[static_cast<size_t>(t)]);
	}
	if (!e.seamK.empty())
	{
		RB_SliceSeamColours(backEnd.currentEntity->e, e.seamK.data(), baseVertex, e.numVerts);
	}
	tess.numVertexes += e.numVerts;
	tess.numIndexes += e.numIdx;
	return true;
}

// after the clipper: keep what the pass left in tess, if RB_SliceMemoTake asked for it
static void RB_SliceMemoKeep(const CRenderableSurface* surf, const mdxmSurface_t* surface, const int baseVertex, const int baseIndex)
{
	if (!s_smPending.valid)
	{
		return;
	}
	s_smPending.valid = false;
	if (s_smPending.key.bones != surf->boneCache || s_smPending.key.surface != surface || s_smPending.key.shader != tess.shader)
	{
		return;
	}
	const int nv = tess.numVertexes - baseVertex, ni = tess.numIndexes - baseIndex;
	if (nv < 0 || ni < 0)
	{
		return;
	}
	if (s_sliceNoRoom)
	{
		s_smMemo.erase(s_smPending.key); // what it made depended on where the batch stood
		return;
	}
	const sliceModes_t* m = s_smPending.m;
	sliceMemo_t& e = s_smMemo[s_smPending.key];
	e.frame = tr.frameCount;
	e.kept = tr.frameCount;
	e.options = s_smPending.options;
	e.numCuts = m->numCuts;
	e.numBones = m->numBones;
	memcpy(e.plane, m->plane, sizeof(e.plane));
	memcpy(e.sign, m->sign, sizeof(e.sign));
	const size_t numBones = static_cast<size_t>(m->numBones < SLICE_MAX_BONES ? m->numBones : SLICE_MAX_BONES);
	e.modes.resize(static_cast<size_t>(m->numCuts) * numBones);
	for (int c = 0; c < m->numCuts; c++)
	{
		memcpy(&e.modes[static_cast<size_t>(c) * numBones], m->mode[c], numBones);
	}
	const int* refs = reinterpret_cast<const int*>(reinterpret_cast<const byte*>(surface) + surface->ofsBoneReferences);
	const std::vector<int>& used = RB_SliceMemoRefs(surface);
	e.boneMats.resize(used.size() * 12);
	for (size_t i = 0; i < used.size(); i++)
	{
		memcpy(&e.boneMats[i * 12], surf->boneCache->EvalRender(refs[used[i]]).matrix, sizeof(float) * 12);
	}
	e.numVerts = nv;
	e.numIdx = ni;
	e.xyz.assign(&tess.xyz[baseVertex][0], &tess.xyz[baseVertex][0] + 4 * nv);
	e.normal.assign(&tess.normal[baseVertex][0], &tess.normal[baseVertex][0] + 4 * nv);
	e.tex.assign(&tess.texCoords[baseVertex][0][0], &tess.texCoords[baseVertex][0][0] + 2 * NUM_TEX_COORDS * nv);
	e.vertColor.assign(&tess.vertexColors[baseVertex][0], &tess.vertexColors[baseVertex][0] + 4 * nv);
	e.vertAlpha.assign(&tess.vertexAlphas[baseVertex][0], &tess.vertexAlphas[baseVertex][0] + 4 * nv);
	e.color.assign(&tess.svars.colors[baseVertex][0], &tess.svars.colors[baseVertex][0] + 4 * nv);
	e.dlight.assign(&tess.vertexdlight_bits[baseVertex], &tess.vertexdlight_bits[baseVertex] + nv);
	e.idx.resize(static_cast<size_t>(ni));
	for (int t = 0; t < ni; t++)
	{
		e.idx[static_cast<size_t>(t)] = static_cast<glIndex_t>(tess.indexes[baseIndex + t] - baseVertex);
	}
	if (tess.shader == tr.saberSliceSeamShader && ni > 0)
	{
		e.seamK.assign(&s_sliceSeamK[baseVertex], &s_sliceSeamK[baseVertex] + nv);
	}
	else
	{
		e.seamK.clear();
	}
}

// (2026-12-21) r_saberSliceFast 64: leave this surface out of the skinning ahead - every pass of it was given back
// from the memo in the frame before, none was not
static bool RB_SliceMemoSkipsSkin(const trRefEntity_t* ent, const CRenderableSurface* cs)
{
	if ((R_SliceOption(3) & (16 | 64)) != (16 | 64) || s_smUse.empty() || !ent || !(ent->e.renderfx & RF_SABERSLICE)
		|| ent->e.sliceCount <= 0 || !cs->boneCache)
	{
		return false;
	}
	const auto u = s_smUse.find({ cs->boneCache, cs->surfaceData, nullptr });
	return u != s_smUse.end() && u->second.taken >= tr.frameCount - 1 && u->second.missed < u->second.taken;
}

/*
RB_SliceRoom (DH 2026-12-03): the room a surface of the current entity asks for in tess. A cut model's clipper adds
the vertices where triangles cross a cut and the cap's (RB_SaberSliceSurface): with room for the surface's own
vertices only, a batch already well filled had none left for them - triangles along the cut were dropped and the cut
face left unfinished, depending on what was drawn before it in the batch. For a cut model: as many vertices again,
and the triangles as indexes (three each) twice, at most a whole batch. Otherwise as it always was.
*/
static void RB_SliceRoom(const int numVerts, const int numTriangles)
{
	const trRefEntity_t* const ent = backEnd.currentEntity;
	if (!ent || !(ent->e.renderfx & RF_SABERSLICE) || ent->e.sliceCount <= 0)
	{
		RB_CheckOverflow(numVerts, numTriangles);
		return;
	}
	RB_SliceOwnBatch();
	const int verts = numVerts * 2 < SHADER_MAX_VERTEXES - 1 ? numVerts * 2 : SHADER_MAX_VERTEXES - 1;
	const int indexes = numTriangles * 6 < SHADER_MAX_INDEXES - 1 ? numTriangles * 6 : SHADER_MAX_INDEXES - 1;
	RB_CheckOverflow(verts > numVerts ? verts : numVerts, indexes > numTriangles ? indexes : numTriangles);
}

void RB_SurfaceGhoul(CRenderableSurface* surf)
{
	PROFILE_ZONE("Ghoul2 surface (skin + cloth)");
	CRenderableSurface* const sliceSurf = surf; // surf is reused by the gore loop below
	if (RB_SliceGlowReuse(sliceSurf)) // SJE r_saberSliceFast 4: the main pass kept it for the glow pass
	{
		return;
	}
#ifdef G2_PERFORMANCE_ANALYSIS
	G2PerformanceTimer_RB_SurfaceGhoul.Start();
#endif

	int j = 0;
	int baseIndex = 0, baseVertex = 0;
	int numVerts = 0;
	mdxmVertex_t* v = nullptr;
	int* triangles = nullptr;
	int indexes = 0;
	glIndex_t* tessIndexes = nullptr;
	mdxmVertexTexCoord_t* pTexCoords = nullptr;

#ifdef _G2_GORE
	if (surf->alternateTex)
	{
		auto data = reinterpret_cast<int*>(surf->alternateTex);
		numVerts = *data++;
		indexes = *data++;
		// first up, sanity check our numbers (a cut model: room for what its clipper adds)
		RB_SliceRoom(numVerts, indexes);
		indexes *= 3;

		const int* goreMap = data; // gore vertex -> mdxm surface vertex
		data += numVerts;

		baseIndex = tess.numIndexes;
		baseVertex = tess.numVertexes;

		memcpy(&tess.xyz[baseVertex][0], data, sizeof(float) * 4 * numVerts);
		data += 4 * numVerts;
		memcpy(&tess.normal[baseVertex][0], data, sizeof(float) * 4 * numVerts);
		data += 4 * numVerts;
		assert(numVerts > 0);

		//float *texCoords = tess.texCoords[0][baseVertex];
		float* texCoords = tess.texCoords[baseVertex][0];
		int hack = baseVertex;
		//rww - since the array is arranged as such we cannot increment
		//the relative memory position to get where we want. Maybe this
		//is why sof2 has the texCoords array reversed. In any case, I
		//am currently too lazy to get around it.
		//Or can you += array[.][x]+2?
		if (surf->scale > 1.0f)
		{
			for (j = 0; j < numVerts; j++)
			{
				texCoords[0] = (*reinterpret_cast<float*>(data) - 0.5f) * surf->scale + 0.5f;
				data++;
				texCoords[1] = (*reinterpret_cast<float*>(data) - 0.5f) * surf->scale + 0.5f;
				data++;
				hack++;
				texCoords = tess.texCoords[hack][0];
			}
		}
		else
		{
			for (j = 0; j < numVerts; j++)
			{
				texCoords[0] = *reinterpret_cast<float*>(data++);
				texCoords[1] = *reinterpret_cast<float*>(data++);
				hack++;
				texCoords = tess.texCoords[hack][0];
			}
		}

		//now check for fade overrides -rww
		if (surf->fade)
		{
			static int lFade;
			static int i;

			if (surf->fade < 1.0)
			{
				tess.fading = true;
				lFade = Q_ftol(254.4f * surf->fade);

				for (i = 0; i < numVerts; i++)
				{
					tess.svars.colors[i + baseVertex][3] = lFade;
				}
			}
			else if (surf->fade > 2.0f && surf->fade < 3.0f)
			{
				//hack to fade out on RGB if desired (don't want to add more to CRenderableSurface) -rww
				tess.fading = true;
				lFade = Q_ftol(254.4f * (surf->fade - 2.0f));

				for (i = 0; i < numVerts; i++)
				{
					if (lFade < tess.svars.colors[i + baseVertex][0])
					{
						//don't set it unless the fade is less than the current r value (to avoid brightening suddenly before we start fading)
						tess.svars.colors[i + baseVertex][0] = tess.svars.colors[i + baseVertex][1] = tess.svars.colors[
							i + baseVertex][2] = lFade;
					}

					//Set the alpha as well I suppose, no matter what
					tess.svars.colors[i + baseVertex][3] = lFade;
				}
			}
		}

		glIndex_t* indexPtr = &tess.indexes[baseIndex];
		triangles = data;
		for (j = indexes; j; j--)
		{
			*indexPtr++ = baseVertex + *triangles++;
		}
		// saber slice: clip the gore marks with the body
		int sliceNumIndexes = indexes;
		const int sliceNumVerts = RB_SaberSliceSurface(sliceSurf, sliceSurf->surfaceData, baseVertex, numVerts, baseIndex, indexes, goreMap, &sliceNumIndexes, true);
		tess.numIndexes += sliceNumIndexes;
		tess.numVertexes += sliceNumVerts;
		return;
	}
#endif

	// grab the pointer to the surface info within the loaded mesh file
	mdxmSurface_t* surface = surf->surfaceData;

	CBoneCache* bones = surf->boneCache;

	// mesh cloth surface? (r_smp: the cloth state is the front end's, not looked at from here)
	bool isCloth = false;
	if (!R_SmpOnRenderThread() && r_meshCloth && r_meshCloth->integer)
	{
		const auto mdxm = reinterpret_cast<const mdxmHeader_t*>(reinterpret_cast<const byte*>(surface) + surface->ofsHeader);
		const auto ho = reinterpret_cast<const mdxmHierarchyOffsets_t*>(reinterpret_cast<const byte*>(mdxm) + sizeof(mdxmHeader_t));
		const auto sh = reinterpret_cast<const mdxmSurfHierarchy_t*>(reinterpret_cast<const byte*>(ho) + ho->offsets[surface->thisSurfaceIndex]);
		isCloth = MC_IsClothSurface(surface, MC_ModelPath(surf->boneCache, mdxm), sh->name, mdxm->name);
	}
	// SJE: r_meshClothSubdiv: cloth is drawn with its triangles split, so room for that
	const int mcLevels = isCloth && r_meshClothSubdiv && r_meshClothSubdiv->integer > 0
		? RB_MeshClothSubdivRoom(surface->numVerts, surface->numTriangles, r_meshClothSubdiv->integer > 2 ? 2 : r_meshClothSubdiv->integer) : 0;

	// first up, sanity check our numbers
	if (mcLevels)
	{
		int needVerts = surface->numVerts, needTris = surface->numTriangles;
		for (int lv = 0; lv < mcLevels; lv++)
		{
			needVerts += 3 * needTris;
			needTris *= 4;
		}
		RB_SliceOwnBatch(); // a cut model's cloth too
		RB_CheckOverflow(needVerts, needTris * 3);
	}
	else
	{
		RB_SliceRoom(surface->numVerts, surface->numTriangles); // a cut model: room for what its clipper adds
	}

	// SJE r_saberSliceFast 16: a pass of a cut model whose inputs are those of an earlier frame - what it made then
	{
		int memoBaseVertex = 0, memoBaseIndex = 0;
		if (RB_SliceMemoTake(sliceSurf, surface, isCloth, &memoBaseVertex, &memoBaseIndex))
		{
			if (tess.clothShadeNum > 0) // as below for a surface that is not cloth (r_meshClothFolds)
			{
				for (int g = tess.clothShadeNum; g < tess.numVertexes; g++)
				{
					tess.clothShade[g] = 255;
				}
				tess.clothShadeNum = tess.numVertexes;
			}
			RB_SliceGlowKeep(sliceSurf, memoBaseVertex, memoBaseIndex, isCloth); // SJE r_saberSliceFast 4
#ifdef G2_PERFORMANCE_ANALYSIS
			G2Time_RB_SurfaceGhoul += G2PerformanceTimer_RB_SurfaceGhoul.End();
#endif
			return;
		}
	}

	//
	// deform the vertexes by the lerped bones
	//

	// first up, sanity check our numbers
	baseVertex = tess.numVertexes;
	triangles = reinterpret_cast<int*>(reinterpret_cast<byte*>(surface) + surface->ofsTriangles);
	baseIndex = tess.numIndexes;
#if 0
	indexes = surface->numTriangles * 3;
	for (j = 0; j < indexes; j++) {
		tess.indexes[baseIndex + j] = baseVertex + triangles[j];
	}
	tess.numIndexes += indexes;
#else
	indexes = surface->numTriangles; //*3;	//unrolled 3 times, don't multiply
	tessIndexes = &tess.indexes[baseIndex];
	for (j = 0; j < indexes; j++)
	{
		*tessIndexes++ = baseVertex + *triangles++;
		*tessIndexes++ = baseVertex + *triangles++;
		*tessIndexes++ = baseVertex + *triangles++;
	}
	tess.numIndexes += indexes * 3;
#endif

	numVerts = surface->numVerts;

	baseVertex = tess.numVertexes;
	v = reinterpret_cast<mdxmVertex_t*>(reinterpret_cast<byte*>(surface) + surface->ofsVerts);
	pTexCoords = reinterpret_cast<mdxmVertexTexCoord_t*>(&v[numVerts]);

	const g2PreSurf_t* pre = RB_G2PreSkinned(surf);
	const bool smpSkinned = surf->smpXyz != nullptr;
	if (smpSkinned)
	{
		// r_smp: skinned, and its cloth simulated, by the front end into this frame's memory
		memcpy(&tess.xyz[baseVertex][0], surf->smpXyz, sizeof(float) * 4 * numVerts);
		memcpy(&tess.normal[baseVertex][0], surf->smpNormal, sizeof(float) * 4 * numVerts);
	}
	else if (pre)
	{
		// skinned, and its cloth simulated, on the job workers before this list was drawn
		memcpy(&tess.xyz[baseVertex][0], &s_g2PreXyz[static_cast<size_t>(pre->vertOfs) * 4], sizeof(float) * 4 * numVerts);
		memcpy(&tess.normal[baseVertex][0], &s_g2PreNormal[static_cast<size_t>(pre->vertOfs) * 4], sizeof(float) * 4 * numVerts);
	}
	else
	{
		G2_SkinSurface(surface, bones, &tess.xyz[baseVertex], &tess.normal[baseVertex]);
	}
	for (j = 0; j < numVerts; j++)
	{
		tess.texCoords[baseVertex + j][0][0] = pTexCoords[j].texCoords[0];
		tess.texCoords[baseVertex + j][0][1] = pTexCoords[j].texCoords[1];
	}

	// mesh cloth: replace free robe vertices with simulated positions before
	// gore copies them and before the surface is drawn (the pre-pass already did)
	if (isCloth && !pre && !smpSkinned)
	{
		RB_MeshClothApply(surf, surface);
	}

#ifdef _G2_GORE
	//CRenderableSurface* storeSurf = surf;

	while (surf->goreChain)
	{
		surf = static_cast<CRenderableSurface*>(surf->goreChain);
		if (surf->alternateTex)
		{
			auto data = reinterpret_cast<int*>(surf->alternateTex);
			int gnumVerts = *data++;
			data++;

			auto fdata = reinterpret_cast<float*>(data);
			fdata += gnumVerts;
			for (j = 0; j < gnumVerts; j++)
			{
				assert(data[j] >= 0 && data[j] < numVerts);
				memcpy(fdata, &tess.xyz[tess.numVertexes + data[j]][0], sizeof(float) * 3);
				fdata += 4;
			}
			for (j = 0; j < gnumVerts; j++)
			{
				assert(data[j] >= 0 && data[j] < numVerts);
				memcpy(fdata, &tess.normal[tess.numVertexes + data[j]][0], sizeof(float) * 3);
				fdata += 4;
			}
		}
		else
		{
			assert(0);
		}
	}

	// NOTE: This is required because a ghoul model might need to be rendered twice a frame (don't cringe,
	// it's not THAT bad), so we only delete it when doing the glow pass. Warning though, this assumes that
	// the glow is rendered _second_!!! If that changes, change this!
#endif

	// saber slice: clip the surface against the cut planes (adds the new edge vertices)
	{
		int sliceNumIndexes = tess.numIndexes - baseIndex;
		const int sliceNumVerts = RB_SaberSliceSurface(sliceSurf, surface, baseVertex, surface->numVerts, baseIndex, tess.numIndexes - baseIndex, nullptr, &sliceNumIndexes, !isCloth);
		tess.numIndexes = baseIndex + sliceNumIndexes;
		tess.numVertexes += sliceNumVerts;
		RB_SliceMemoKeep(sliceSurf, surface, baseVertex, baseIndex); // SJE r_saberSliceFast 16
	}
	// SJE r_meshClothFolds: the valleys of the cloth's folds a little darker (per vertex; the slice's and the subdivision's
	// new vertices follow)
	if (isCloth)
	{
		RB_MeshClothFolds(surface, baseVertex, surface->numVerts);
	}
	if (tess.clothShadeNum > 0)
	{
		for (int g = tess.clothShadeNum; g < tess.numVertexes; g++)
		{
			tess.clothShade[g] = 255;
		}
		tess.clothShadeNum = tess.numVertexes;
	}
	// SJE: r_meshClothSubdiv: the cloth's triangles drawn split, on the curved patch through its points
	for (int lv = 0; lv < mcLevels; lv++)
	{
		RB_MeshClothSubdivide(baseVertex, baseIndex);
	}
	// SJE r_meshClothTwoSide: cloth drawn two-sided is lit on the side the camera sees. The vertex lighting takes
	// the modelled (outer) normal for both sides, so cloth that turns its inner side to the camera - a strip folded
	// over, a robe panel lying on the ground inner side up - was lit as if seen from its other side: dark jagged
	// patches in bright cloth, which read as holes ("torn"). Animated cloth never shows its inner side like that;
	// simulated cloth does. A vertex whose normal points away from the view point gets it turned round, through the
	// direction to the camera where it lies edge-on (no jump as the cloth turns). Vertices that face the camera are
	// not touched. rend2 does this per pixel in its shader.
	if (isCloth && mc_twoSide && mc_twoSide->integer && tess.shader && tess.shader->cullType == CT_TWO_SIDED)
	{
		const float* vo = backEnd.ori.viewOrigin;
		for (int g = baseVertex; g < tess.numVertexes; g++)
		{
			float* n = tess.normal[g];
			vec3_t toView;
			VectorSubtract(vo, tess.xyz[g], toView);
			if (VectorNormalize(toView) < 1e-4f) continue;
			const float d = DotProduct(n, toView);
			if (d >= 0.0f) continue;
			const float t = d <= -MC_TWOSIDE_EDGE ? 1.0f : d * (-1.0f / MC_TWOSIDE_EDGE);	// 0 edge-on .. 1 turned away
			const float a = 1.0f - 2.0f * t, b = 1.0f - fabsf(a);
			for (int x = 0; x < 3; x++) n[x] = a * n[x] + b * toView[x];
			VectorNormalize(n);
			if (g < tess.clothShadeNum)	// SJE r_meshClothFolds: seen from its inner side a valley is a ridge - not darkened
			{
				tess.clothShade[g] = static_cast<byte>(tess.clothShade[g] + t * (255 - tess.clothShade[g]));
			}
		}
	}
	if (tess.clothShadeNum > 0)	// SJE r_meshClothFolds: the subdivision's new vertices have theirs
	{
		tess.clothShadeNum = tess.numVertexes;
	}

	RB_SliceGlowKeep(sliceSurf, baseVertex, baseIndex, isCloth); // SJE r_saberSliceFast 4

#ifdef G2_PERFORMANCE_ANALYSIS
	G2Time_RB_SurfaceGhoul += G2PerformanceTimer_RB_SurfaceGhoul.End();
#endif
}
#else
#ifdef G2_PERFORMANCE_ANALYSIS
	G2Time_G2_ConstructGhoulSkeleton += G2PerformanceTimer_G2_ConstructGhoulSkeleton.End();
#endif
}

#ifndef DEDICATED
static float G2_GetVertBoneWeightNotSlow(const mdxmVertex_t* pVert, const int iWeightNum)
{
	int iTemp = pVert->BoneWeightings[iWeightNum];

	iTemp |= (pVert->uiNmWeightsAndBoneIndexes >> (iG2_BONEWEIGHT_TOPBITS_SHIFT + (iWeightNum * 2))) &
		iG2_BONEWEIGHT_TOPBITS_AND;

	const float fBoneWeight = fG2_BONEWEIGHT_RECIPROCAL_MULT * iTemp;

	return fBoneWeight;
}

/*
==============
G2_SkinSurface: one ghoul2 surface's vertices posed by its bone cache.
Used by RB_SurfaceGhoul and by the threaded pre-pass (on job workers: it
only touches this bone cache and the output arrays).
==============
*/
static void G2_SkinSurface(const mdxmSurface_t* surface, CBoneCache* bones, float (*outXyz)[4], float (*outNormal)[4])
{
	const int numVerts = surface->numVerts;
	const int* piBoneReferences = reinterpret_cast<const int*>(reinterpret_cast<const byte*>(surface) + surface->ofsBoneReferences);
	mdxmVertex_t* v = reinterpret_cast<mdxmVertex_t*>(const_cast<byte*>(reinterpret_cast<const byte*>(surface)) + surface->ofsVerts);
	int k = 0;

	for (int j = 0; j < numVerts; j++, v++)
	{
		const mdxaBone_t* bone = &bones->EvalRender(piBoneReferences[G2_GetVertBoneIndex(v, 0)]);
		int iNumWeights = G2_GetVertWeights(v);
		outNormal[j][0] = DotProduct(bone->matrix[0], v->normal);
		outNormal[j][1] = DotProduct(bone->matrix[1], v->normal);
		outNormal[j][2] = DotProduct(bone->matrix[2], v->normal);

		if (iNumWeights == 1)
		{
			outXyz[j][0] = DotProduct(bone->matrix[0], v->vertCoords) + bone->matrix[0][3];
			outXyz[j][1] = DotProduct(bone->matrix[1], v->vertCoords) + bone->matrix[1][3];
			outXyz[j][2] = DotProduct(bone->matrix[2], v->vertCoords) + bone->matrix[2][3];
		}
		else
		{
			float fBoneWeight = G2_GetVertBoneWeightNotSlow(v, 0);
			if (iNumWeights == 2)
			{
				const mdxaBone_t* bone2 = &bones->EvalRender(piBoneReferences[G2_GetVertBoneIndex(v, 1)]);

				float t1 = DotProduct(bone->matrix[0], v->vertCoords) + bone->matrix[0][3];
				float t2 = DotProduct(bone2->matrix[0], v->vertCoords) + bone2->matrix[0][3];
				outXyz[j][0] = fBoneWeight * (t1 - t2) + t2;
				t1 = DotProduct(bone->matrix[1], v->vertCoords) + bone->matrix[1][3];
				t2 = DotProduct(bone2->matrix[1], v->vertCoords) + bone2->matrix[1][3];
				outXyz[j][1] = fBoneWeight * (t1 - t2) + t2;
				t1 = DotProduct(bone->matrix[2], v->vertCoords) + bone->matrix[2][3];
				t2 = DotProduct(bone2->matrix[2], v->vertCoords) + bone2->matrix[2][3];
				outXyz[j][2] = fBoneWeight * (t1 - t2) + t2;
			}
			else
			{
				outXyz[j][0] = fBoneWeight * (DotProduct(bone->matrix[0], v->vertCoords) + bone->matrix[0][
					3]);
				outXyz[j][1] = fBoneWeight * (DotProduct(bone->matrix[1], v->vertCoords) + bone->matrix[1][
					3]);
				outXyz[j][2] = fBoneWeight * (DotProduct(bone->matrix[2], v->vertCoords) + bone->matrix[2][
					3]);

				float fTotalWeight = fBoneWeight;
				for (k = 1; k < iNumWeights - 1; k++)
				{
					bone = &bones->EvalRender(piBoneReferences[G2_GetVertBoneIndex(v, k)]);
					fBoneWeight = G2_GetVertBoneWeightNotSlow(v, k);
					fTotalWeight += fBoneWeight;

					outXyz[j][0] += fBoneWeight * (DotProduct(bone->matrix[0], v->vertCoords) + bone->matrix[
						0][3]);
					outXyz[j][1] += fBoneWeight * (DotProduct(bone->matrix[1], v->vertCoords) + bone->matrix[
						1][3]);
					outXyz[j][2] += fBoneWeight * (DotProduct(bone->matrix[2], v->vertCoords) + bone->matrix[
						2][3]);
				}
				bone = &bones->EvalRender(piBoneReferences[G2_GetVertBoneIndex(v, k)]);
				fBoneWeight = 1.0f - fTotalWeight;

				outXyz[j][0] += fBoneWeight * (DotProduct(bone->matrix[0], v->vertCoords) + bone->matrix[0][
					3]);
				outXyz[j][1] += fBoneWeight * (DotProduct(bone->matrix[1], v->vertCoords) + bone->matrix[1][
					3]);
				outXyz[j][2] += fBoneWeight * (DotProduct(bone->matrix[2], v->vertCoords) + bone->matrix[2][
					3]);
			}
		}
	}
}

/*
==============
Threaded ghoul2 skinning + mesh cloth (r_threads)

Before a draw list is drawn, every ghoul2 surface in it is skinned, and its
cloth simulated, on the job workers. RB_SurfaceGhoul then only copies the
finished vertices into tess.

Surfaces are grouped by bone cache: a bone cache works out each bone the
first time it is used, so all surfaces of one bone cache are done by one
thread. Everything that is not thread-safe is done on the main thread first:
deciding which surfaces are cloth, creating cloth state, console values,
floor traces and the collider bone lookup.

r_threads 0 skips all of this and draws exactly as before.
==============
*/
struct g2PreSurf_t
{
	CRenderableSurface* surf;
	const trRefEntity_t* ent;
	int vertOfs;		// first vertex in s_g2PreXyz / s_g2PreNormal
	int cloth;			// index into s_g2PreCloth, or -1
};

static qjobs::Pool* s_g2Pool = nullptr;		// heap: stopped in R_ShutdownRenderJobs, never by a static destructor
static std::vector<g2PreSurf_t> s_g2PreSurfs;
static std::vector<int> s_g2PreGroups;			// start of each bone cache's run in s_g2PreSurfs, then the end
static std::vector<g2ClothPrep_t> s_g2PreCloth;
static std::vector<float> s_g2PreXyz;			// 4 floats per vertex, like tess.xyz
static std::vector<float> s_g2PreNormal;
static std::unordered_map<const CRenderableSurface*, int> s_g2PreIndex;
static bool s_g2PreActive = false;

// worker threads for renderer jobs: r_threads -1 = automatic, 0 = off, N = N workers
static int R_RenderJobThreads()
{
	const int want = r_threads ? r_threads->integer : 0;
	if (want < 0)
	{
		// SJE: on a CPU with 16 hardware threads or more, half of them less one (at most 15) instead of 7: a crowd of
		// caped characters is one job each (16 capes: 6.1 ms on 7 workers, 4.0 ms on 15). Smaller CPUs as before.
		const int hw = qjobs::Pool::DefaultThreads() + 1;
		const int most = hw >= 16 ? (std::min)(hw / 2 - 1, 15) : 7;
		return (std::min)(qjobs::Pool::DefaultThreads(), (std::max)(most, 7));
	}
	return (std::min)(want, qjobs::Pool::kMaxThreads);
}

static const g2PreSurf_t* RB_G2PreSkinned(const CRenderableSurface* surf)
{
	if (!s_g2PreActive)
	{
		return nullptr;
	}
	const auto it = s_g2PreIndex.find(surf);
	return it == s_g2PreIndex.end() ? nullptr : &s_g2PreSurfs[it->second];
}

// where RB_G2PreSkinGroups writes: s_g2PreXyz / s_g2PreNormal (back end), or this frame's memory (r_smp)
static float* s_g2DstXyz = nullptr;
static float* s_g2DstNormal = nullptr;

static void RB_G2PreSkinGroups(const int begin, const int end)
{
	for (int gi = begin; gi < end; gi++)
	{
		for (int i = s_g2PreGroups[gi]; i < s_g2PreGroups[static_cast<size_t>(gi) + 1]; i++)
		{
			g2PreSurf_t& ps = s_g2PreSurfs[i];
			const mdxmSurface_t* surface = ps.surf->surfaceData;
			const auto xyz = reinterpret_cast<float(*)[4]>(&s_g2DstXyz[static_cast<size_t>(ps.vertOfs) * 4]);
			const auto nrm = reinterpret_cast<float(*)[4]>(&s_g2DstNormal[static_cast<size_t>(ps.vertOfs) * 4]);
			G2_SkinSurface(surface, ps.surf->boneCache, xyz, nrm);
			if (ps.cloth >= 0)
			{
				RB_MeshClothRun(ps.surf->boneCache, surface, ps.ent, s_g2PreCloth[ps.cloth], xyz, nrm);
			}
		}
	}
}

// called by RB_DrawSurfs (backEnd.refdef is already this view's) before anything is drawn
static bool RB_SliceMemoSkipsSkin(const trRefEntity_t* ent, const CRenderableSurface* cs); // SJE r_saberSliceFast 64

void RB_G2PrepareDrawSurfs(drawSurf_t* drawSurfs, const int numDrawSurfs)
{
	if (R_SmpActive())
	{
		return;	// r_smp: the front end did it (R_G2SmpPrepareDrawSurfs), into the frame's own memory
	}
	MC_NoteView(backEnd.refdef);
	s_g2PreActive = false;
	s_g2PreIndex.clear();

	const int threads = R_RenderJobThreads();
	if (threads <= 0 && s_g2Pool)
	{
		s_g2Pool->Start(0);	// switched off: let the workers go
	}
	if (threads <= 0 || numDrawSurfs <= 0)
	{
		return;
	}

	PROFILE_ZONE("Ghoul2 skin + cloth (threaded)");

	if (!s_g2Pool)
	{
		s_g2Pool = new qjobs::Pool;
	}
	s_g2Pool->Start(threads);

	// every ghoul2 surface in the list, once
	s_g2PreSurfs.clear();
	s_g2PreCloth.clear();
	for (int i = 0; i < numDrawSurfs; i++)
	{
		const drawSurf_t* ds = &drawSurfs[i];
		if (*ds->surface != SF_MDX)
		{
			continue;
		}
		const auto cs = reinterpret_cast<CRenderableSurface*>(ds->surface);
#ifdef _G2_GORE
		if (cs->alternateTex)
		{
			continue;	// gore pieces: filled from their base surface when that is drawn
		}
#endif
		if (!cs->surfaceData || !cs->boneCache || cs->surfaceData->numVerts <= 0)
		{
			continue;
		}
		int entityNum = 0, fogNum = 0, dlighted = 0;
		shader_t* shader = nullptr;
		R_DecomposeSort(ds->sort, &entityNum, &shader, &fogNum, &dlighted);
		if (entityNum == REFENTITYNUM_WORLD)
		{
			continue;
		}
		if (RB_SliceMemoSkipsSkin(&backEnd.refdef.entities[entityNum], cs))
		{
			continue;	// SJE r_saberSliceFast 64: the memo gave it back in the frame before - skinned when drawn, if a pass needs it
		}
		if (!s_g2PreIndex.emplace(cs, 0).second)
		{
			continue;	// drawn more than once: skin once
		}
		s_g2PreSurfs.push_back({ cs, &backEnd.refdef.entities[entityNum], 0, -1 });
	}
	if (s_g2PreSurfs.empty())
	{
		s_g2PreIndex.clear();
		return;
	}

	// group by bone cache, keeping draw order inside each group
	std::stable_sort(s_g2PreSurfs.begin(), s_g2PreSurfs.end(), [](const g2PreSurf_t& a, const g2PreSurf_t& b)
		{
			return std::less<const void*>()(a.surf->boneCache, b.surf->boneCache);
		});

	const int count = static_cast<int>(s_g2PreSurfs.size());
	int totalVerts = 0;
	s_g2PreGroups.clear();
	for (int i = 0; i < count; i++)
	{
		g2PreSurf_t& ps = s_g2PreSurfs[i];
		s_g2PreIndex[ps.surf] = i;
		ps.vertOfs = totalVerts;
		totalVerts += ps.surf->surfaceData->numVerts;
		if (i == 0 || ps.surf->boneCache != s_g2PreSurfs[static_cast<size_t>(i) - 1].surf->boneCache)
		{
			s_g2PreGroups.push_back(i);
		}
	}
	s_g2PreGroups.push_back(count);

	// cloth: main thread only. Which surfaces are cloth first (that can reset all
	// cloth state when models were reloaded), then the per-surface preparation.
	if (r_meshCloth && r_meshCloth->integer)
	{
		static std::vector<int> isCloth;
		isCloth.assign(count, 0);
		for (int i = 0; i < count; i++)
		{
			const mdxmSurface_t* surface = s_g2PreSurfs[i].surf->surfaceData;
			const auto mdxm = reinterpret_cast<const mdxmHeader_t*>(reinterpret_cast<const byte*>(surface) + surface->ofsHeader);
			const auto ho = reinterpret_cast<const mdxmHierarchyOffsets_t*>(reinterpret_cast<const byte*>(mdxm) + sizeof(mdxmHeader_t));
			const auto sh = reinterpret_cast<const mdxmSurfHierarchy_t*>(reinterpret_cast<const byte*>(ho) + ho->offsets[surface->thisSurfaceIndex]);
			isCloth[i] = MC_IsClothSurface(surface, MC_ModelPath(s_g2PreSurfs[i].surf->boneCache, mdxm), sh->name, mdxm->name) ? 1 : 0;
		}
		for (int i = 0; i < count; i++)
		{
			if (!isCloth[i])
			{
				continue;
			}
			g2PreSurf_t& ps = s_g2PreSurfs[i];
			g2ClothPrep_t cp;
			// (the surfaces are sorted by bone cache: a character's earlier cloth surface is the one prepared last)
			const g2ClothPrep_t* same = !s_g2PreCloth.empty() ? &s_g2PreCloth.back() : nullptr;
			if (RB_MeshClothPrepare(ps.surf->boneCache, ps.surf->surfaceData, ps.ent, backEnd.refdef.time, cp, same))
			{
				ps.cloth = static_cast<int>(s_g2PreCloth.size());
				s_g2PreCloth.push_back(cp);
			}
		}
	}

	s_g2PreXyz.resize(static_cast<size_t>(totalVerts) * 4);
	s_g2PreNormal.resize(static_cast<size_t>(totalVerts) * 4);
	s_g2DstXyz = s_g2PreXyz.data();
	s_g2DstNormal = s_g2PreNormal.data();

	// one job per bone cache
	s_g2Pool->ParallelFor(static_cast<int>(s_g2PreGroups.size()) - 1, 1, [](const int begin, const int end)
		{
			RB_G2PreSkinGroups(begin, end);
		});

	if (!s_g2PreCloth.empty())
	{
		MC_Prune(backEnd.refdef.time);
	}
	s_g2PreActive = true;
}

/*
==============
R_G2SmpPrepareDrawSurfs

r_smp: the same work as RB_G2PrepareDrawSurfs, done by the front end for one view when its draw
list is queued (R_AddDrawSurfCmd), into the frame buffer's own memory (CRenderableSurface::smpXyz).
The render thread then never touches a bone cache, which the game and cgame change (and can free)
while it draws. Every ghoul2 surface is done, whatever r_threads is (r_threads 0: on this thread).
==============
*/
void R_G2SmpPrepareDrawSurfs(drawSurf_t* drawSurfs, const int numDrawSurfs)
{
	if (!R_SmpActive() || numDrawSurfs <= 0)
	{
		return;
	}
	MC_NoteView(tr.refdef);
	PROFILE_ZONE("Ghoul2 skin + cloth (front end, r_smp)");

	s_g2PreSurfs.clear();
	s_g2PreCloth.clear();
	s_g2PreIndex.clear();
	for (int i = 0; i < numDrawSurfs; i++)
	{
		const drawSurf_t* ds = &drawSurfs[i];
		if (*ds->surface != SF_MDX)
		{
			continue;
		}
		const auto cs = reinterpret_cast<CRenderableSurface*>(ds->surface);
#ifdef _G2_GORE
		if (cs->alternateTex)
		{
			continue;	// gore pieces: filled from their base surface when that is drawn
		}
#endif
		if (cs->smpXyz || !cs->surfaceData || !cs->boneCache || cs->surfaceData->numVerts <= 0)
		{
			continue;
		}
		if (!s_g2PreIndex.emplace(cs, 0).second)
		{
			continue;	// drawn more than once: skin once
		}
		int entityNum = 0, fogNum = 0, dlighted = 0;
		shader_t* shader = nullptr;
		R_DecomposeSort(ds->sort, &entityNum, &shader, &fogNum, &dlighted);
		const trRefEntity_t* ent = entityNum == REFENTITYNUM_WORLD ? nullptr : &tr.refdef.entities[entityNum];
		s_g2PreSurfs.push_back({ cs, ent, 0, -1 });
	}
	s_g2PreIndex.clear();
	if (s_g2PreSurfs.empty())
	{
		return;
	}

	// group by bone cache, keeping draw order inside each group
	std::stable_sort(s_g2PreSurfs.begin(), s_g2PreSurfs.end(), [](const g2PreSurf_t& a, const g2PreSurf_t& b)
		{
			return std::less<const void*>()(a.surf->boneCache, b.surf->boneCache);
		});

	const int count = static_cast<int>(s_g2PreSurfs.size());
	size_t totalVerts = 0;
	s_g2PreGroups.clear();
	for (int i = 0; i < count; i++)
	{
		g2PreSurf_t& ps = s_g2PreSurfs[i];
		ps.vertOfs = static_cast<int>(totalVerts);
		totalVerts += ps.surf->surfaceData->numVerts;
		if (i == 0 || ps.surf->boneCache != s_g2PreSurfs[static_cast<size_t>(i) - 1].surf->boneCache)
		{
			s_g2PreGroups.push_back(i);
		}
	}
	s_g2PreGroups.push_back(count);

	s_g2DstXyz = R_G2SmpAlloc(totalVerts * 4);
	s_g2DstNormal = R_G2SmpAlloc(totalVerts * 4);
	for (const g2PreSurf_t& ps : s_g2PreSurfs)
	{
		ps.surf->smpXyz = s_g2DstXyz + static_cast<size_t>(ps.vertOfs) * 4;
		ps.surf->smpNormal = s_g2DstNormal + static_cast<size_t>(ps.vertOfs) * 4;
	}

	// cloth, on this (the main) thread as in RB_G2PrepareDrawSurfs, for this view
	if (r_meshCloth && r_meshCloth->integer)
	{
		s_mcRefdef = &tr.refdef;
		s_mcView = &tr.viewParms;
		static std::vector<int> isCloth;
		isCloth.assign(count, 0);
		for (int i = 0; i < count; i++)
		{
			const mdxmSurface_t* surface = s_g2PreSurfs[i].surf->surfaceData;
			const auto mdxm = reinterpret_cast<const mdxmHeader_t*>(reinterpret_cast<const byte*>(surface) + surface->ofsHeader);
			const auto ho = reinterpret_cast<const mdxmHierarchyOffsets_t*>(reinterpret_cast<const byte*>(mdxm) + sizeof(mdxmHeader_t));
			const auto sh = reinterpret_cast<const mdxmSurfHierarchy_t*>(reinterpret_cast<const byte*>(ho) + ho->offsets[surface->thisSurfaceIndex]);
			isCloth[i] = MC_IsClothSurface(surface, MC_ModelPath(s_g2PreSurfs[i].surf->boneCache, mdxm), sh->name, mdxm->name) ? 1 : 0;
		}
		for (int i = 0; i < count; i++)
		{
			g2PreSurf_t& ps = s_g2PreSurfs[i];
			if (!isCloth[i] || !ps.ent)
			{
				continue;
			}
			g2ClothPrep_t cp;
			// (the surfaces are sorted by bone cache: a character's earlier cloth surface is the one prepared last)
			const g2ClothPrep_t* same = !s_g2PreCloth.empty() ? &s_g2PreCloth.back() : nullptr;
			if (RB_MeshClothPrepare(ps.surf->boneCache, ps.surf->surfaceData, ps.ent, tr.refdef.time, cp, same))
			{
				ps.cloth = static_cast<int>(s_g2PreCloth.size());
				s_g2PreCloth.push_back(cp);
			}
		}
		s_mcRefdef = &backEnd.refdef;
		s_mcView = &backEnd.viewParms;
	}

	if (!s_g2Pool)
	{
		s_g2Pool = new qjobs::Pool;
	}
	s_g2Pool->Start((std::max)(R_RenderJobThreads(), 0));	// r_threads 0: no workers, all on this thread

	// one job per bone cache
	s_g2Pool->ParallelFor(static_cast<int>(s_g2PreGroups.size()) - 1, 1, [](const int begin, const int end)
		{
			RB_G2PreSkinGroups(begin, end);
		});

#ifdef _G2_GORE
	// gore pieces can be drawn before their base surface (sorted earlier): give them this frame's
	// vertices now (RB_SurfaceGhoul writes the same values again when the base surface is drawn)
	for (const g2PreSurf_t& ps : s_g2PreSurfs)
	{
		const int numVerts = ps.surf->surfaceData->numVerts;
		for (auto g = static_cast<CRenderableSurface*>(ps.surf->goreChain); g; g = static_cast<CRenderableSurface*>(g->goreChain))
		{
			if (!g->alternateTex)
			{
				continue;
			}
			const auto data = reinterpret_cast<int*>(g->alternateTex) + 2;
			const int gnumVerts = data[-2];
			float* fxyz = reinterpret_cast<float*>(data) + gnumVerts;
			float* fnrm = fxyz + static_cast<size_t>(gnumVerts) * 4;
			for (int j = 0; j < gnumVerts; j++)
			{
				if (data[j] >= 0 && data[j] < numVerts)
				{
					memcpy(fxyz + j * 4, ps.surf->smpXyz + static_cast<size_t>(data[j]) * 4, sizeof(float) * 3);
					memcpy(fnrm + j * 4, ps.surf->smpNormal + static_cast<size_t>(data[j]) * 4, sizeof(float) * 3);
				}
			}
		}
	}
#endif

	if (!s_g2PreCloth.empty())
	{
		MC_Prune(tr.refdef.time);
	}
}

// called by RB_DrawSurfs when the list has been drawn
void RB_G2FinishDrawSurfs()
{
	if (R_SmpActive())
	{
		return;	// r_smp: nothing of this was used (and the front end may be using the index)
	}
	s_g2PreActive = false;
	s_g2PreIndex.clear();
}

// called by RE_Shutdown: the workers must be gone before the renderer is unloaded
void R_ShutdownRenderJobs()
{
	RB_G2FinishDrawSurfs();
	RB_SliceMemoClear(); // SJE r_saberSliceFast 16: shaders and models go now
	delete s_g2Pool;
	s_g2Pool = nullptr;
}

// The same workers for other renderer work done on the main thread, such as image
// loading (tr_image.cpp, tr_image_load.cpp). nullptr when r_threads is 0, so the
// caller runs serially exactly as before.
qjobs::Pool* R_RenderJobPool()
{
	const int threads = R_RenderJobThreads();
	if (threads <= 0)
	{
		if (s_g2Pool)
		{
			s_g2Pool->Start(0);	// switched off: let the workers go
		}
		return nullptr;
	}
	if (!s_g2Pool)
	{
		s_g2Pool = new qjobs::Pool;
	}
	s_g2Pool->Start(threads);
	return s_g2Pool;
}

//This is a slightly mangled version of the same function from the sof2sp base.
//It provides a pretty significant performance increase over the existing one.

/*
==============
Saber slice (Jedi Survivor style cuts), see tr_saberslice.h

The vanilla renderer skins ghoul2 on the CPU, so the cut is done exactly here:
every triangle of the surface that crosses a cut plane is clipped against it,
triangles on the cut away side are dropped. The game draws the glowing cut caps.
==============
*/
#include "rd-vanilla/tr_saberslice.h"

static int G2_SliceDominantBone(const mdxmVertex_t* v, const int* piBoneReferences)
{
	const int numWeights = G2_GetVertWeights(v);
	int best = 0;
	float bestWeight = -1.0f;
	float total = 0.0f;
	for (int k = 0; k < numWeights; k++)
	{
		const float w = k < numWeights - 1 ? G2_GetVertBoneWeightNotSlow(v, k) : 1.0f - total;
		total += w;
		if (w > bestWeight)
		{
			bestWeight = w;
			best = k;
		}
	}
	return piBoneReferences[G2_GetVertBoneIndex(v, best)];
}

/*
R_SliceDominantBones (SJE r_saberSliceFast 8, DH 2026-12-03 "die fps sinken ein bei vielen koerperteilen"): the
dominant bone of every vertex of a surface - mesh data, the same for every entity of the model and every pass - worked
out once a frame. The clipper worked it out for every vertex of every surface of a cut entity in every pass: a cut body
of a high-poly model and its parts each frame many times the model's vertex count.
*/
static const int* R_SliceDominantBones(const mdxmSurface_t* surface, const int* piBoneReferences)
{
	static std::unordered_map<const mdxmSurface_t*, size_t> index;
	static std::vector<int> bones;
	static int frame = -1;
	if (frame != tr.frameCount)
	{
		frame = tr.frameCount;
		index.clear();
		bones.clear();
	}
	const auto it = index.find(surface);
	if (it != index.end())
	{
		return &bones[it->second];
	}
	const size_t ofs = bones.size();
	bones.resize(ofs + static_cast<size_t>(surface->numVerts > 0 ? surface->numVerts : 1));
	const auto verts = reinterpret_cast<const mdxmVertex_t*>(reinterpret_cast<const byte*>(surface) + surface->ofsVerts);
	for (int v = 0; v < surface->numVerts; v++)
	{
		bones[ofs + v] = G2_SliceDominantBone(&verts[v], piBoneReferences);
	}
	index.emplace(surface, ofs);
	return &bones[ofs];
}

/*
RB_SaberSliceSurface: clips the surface just written to tess (numVerts vertices from
baseVertex, numIndexes indexes from baseIndex) against the entity's cut planes.
origVert maps each tess vertex to its vertex in the mdxm surface (gore), or nullptr.
Returns how many vertexes the caller should add to tess.numVertexes (the clip adds
new ones after the surface's own) and sets outNumIndexes.

SJE 2026-11-01, by the shader being drawn:
  inside pass (saberslice_inside / _metal): skipped when no cut crosses the surface
	(r_saberSliceInsideCull), and closed with the exact flat cap built from the clip
	edge (r_saberSliceCap): the new edge points of every clipped triangle are joined
	into loops on each cut plane and each loop is filled with a fan from its centre.
  seam pass (saberslice_cap, r_saberSliceSeam): only the band of the kept surface
	within R_SLICE_SEAM_WIDTH of a cut is drawn, in vertex colours from the heat,
	fading away from the edge.
*/
// SJE r_saberSliceFast 16: the seam band's fading per tess vertex before the heat, as the clipper made it (a pass kept
// for later frames gets its colours from their heat - RB_SliceMemoTake)
static float s_sliceSeamK[SHADER_MAX_VERTEXES];
// SJE r_saberSliceFast 16: set by the clipper when it ran out of room in the batch (that pass is not kept)
static bool s_sliceNoRoom = false;

// the seam band's colour for the entity's heat, and the heat (0..1)
static float R_SliceSeamRgb(const refEntity_t& e, float* rgb)
{
	const float heat = e.sliceHeat < 0.0f ? 0.0f : (e.sliceHeat > 1.0f ? 1.0f : e.sliceHeat);
	const bool metal = R_SliceMetal(e);
	for (int x = 0; x < 3; x++)
	{
		static const float coolF[3] = { 0.6f, 0.06f, 0.0f }, hotF[3] = { 1.0f, 0.75f, 0.35f };
		static const float coolM[3] = { 0.55f, 0.35f, 0.25f }, hotM[3] = { 1.0f, 0.92f, 0.8f };
		rgb[x] = metal ? coolM[x] + (hotM[x] - coolM[x]) * heat : coolF[x] + (hotF[x] - coolF[x]) * heat;
	}
	return heat;
}

static int RB_SaberSliceSurface(const CRenderableSurface* surf, const mdxmSurface_t* surface, const int baseVertex,
	const int numVerts, const int baseIndex, const int numIndexes, const int* origVert, int* outNumIndexes, const bool mayCompact)
{
	s_sliceNoRoom = false;
	const bool seamPass = tess.shader && tess.shader == tr.saberSliceSeamShader;
	const bool insidePass = R_SliceIsInsideShader(tess.shader);
	*outNumIndexes = seamPass ? 0 : numIndexes; // the seam pass draws nothing unless a cut crosses the surface

	const trRefEntity_t* ent = backEnd.currentEntity;
	if (!ent || !surface || !surf->boneCache || !R_SliceActive(ent->e) || !ent->e.ghoul2)
	{
		return numVerts;
	}
	CGhoul2Info_v& ghoul2 = *static_cast<CGhoul2Info_v*>(ent->e.ghoul2);
	if (!ghoul2.IsValid() || ghoul2.size() < 1 || !ghoul2[0].mValid || !ghoul2[0].mBoneCache || !ghoul2[0].aHeader)
	{
		return numVerts;
	}
	CBoneCache& mainBones = *ghoul2[0].mBoneCache;
	const sliceModes_t* m = R_SliceBuildModes(ent->e, mainBones, ghoul2[0].aHeader, tr.frameCount);
	if (!m || numVerts > SHADER_MAX_VERTEXES)
	{
		return numVerts;
	}

	// a saber or gun bolted onto the model goes whole with one side
	const bool boltOn = surf->boneCache != &mainBones;
	unsigned char boltModes[MAX_SABER_SLICES] = {};
	if (boltOn)
	{
		const float boltPos[3] = {
			surf->boneCache->rootMatrix.matrix[0][3],
			surf->boneCache->rootMatrix.matrix[1][3],
			surf->boneCache->rootMatrix.matrix[2][3] };
		R_SliceBoltOnModes(*m, mainBones, ghoul2[0].aHeader, boltPos, boltModes);
	}

	// per vertex value for each cut, > 0 = cut away
	static float vd[SHADER_MAX_VERTEXES][MAX_SABER_SLICES];
	// SJE r_saberSliceFast 8: per vertex of the surface, bit c = on the kept side of cut c (vd <= 0)
	static unsigned char inCut[SHADER_MAX_VERTEXES];
	static glIndex_t outIdx[SHADER_MAX_INDEXES];

	const int* piBoneReferences = reinterpret_cast<const int*>(reinterpret_cast<const byte*>(surface) + surface->ofsBoneReferences);
	const auto verts = reinterpret_cast<const mdxmVertex_t*>(reinterpret_cast<const byte*>(surface) + surface->ofsVerts);
	// SJE r_saberSliceFast 2: only the vertices a drawn triangle uses stay in tess (see the end) - a pass that draws
	// nothing of the surface leaves none
	const bool dropUnused = mayCompact && (R_SliceOption(3) & 2);
	// SJE r_saberSliceFast 8 (DH 2026-12-03 "die fps sinken ein bei vielen koerperteilen"): where the bones decide every
	// vertex (a surface no cut reaches, a bolt-on), the vertex loop below is skipped with the answer it would give;
	// otherwise the dominant bones come from the frame's list (R_SliceDominantBones)
	const bool fastBones = (R_SliceOption(3) & 8) != 0;
	if (fastBones && numVerts > 0)
	{
		const int whole = boltOn ? R_SliceModesWhole(*m, boltModes)
			: !origVert && R_SliceBonesAllKept(*m, piBoneReferences, surface->numBoneReferences) ? 1 : -1;
		if (whole == 1)
		{
			// as for !anyCut below
			if (insidePass && R_SliceOption(0))
			{
				*outNumIndexes = 0;
			}
			return dropUnused && *outNumIndexes == 0 ? 0 : numVerts;
		}
		if (whole == 0)
		{
			// as for !anyKept below
			*outNumIndexes = 0;
			return dropUnused ? 0 : numVerts;
		}
	}
	const int* domBones = fastBones && !boltOn ? R_SliceDominantBones(surface, piBoneReferences) : nullptr;
	bool anyCut = false;
	bool anyKept = false;
	for (int j = 0; j < numVerts; j++)
	{
		int bone = 0;
		if (!boltOn)
		{
			const int ov = origVert ? origVert[j] : j;
			bone = ov >= 0 && ov < surface->numVerts ? (domBones ? domBones[ov] : G2_SliceDominantBone(&verts[ov], piBoneReferences)) : 0;
			if (bone < 0 || bone >= m->numBones)
			{
				bone = 0;
			}
		}
		bool kept = true;
		unsigned char in = 0;
		for (int c = 0; c < m->numCuts; c++)
		{
			const unsigned char mode = boltOn ? boltModes[c] : m->mode[c][bone];
			vd[j][c] = R_SliceValue(*m, c, mode, tess.xyz[baseVertex + j]);
			if (vd[j][c] > 0.0f)
			{
				kept = false;
			}
			if (vd[j][c] <= 0.0f)
			{
				in = static_cast<unsigned char>(in | 1 << c);
			}
		}
		inCut[j] = in;
		if (kept)
		{
			anyKept = true;
		}
		else
		{
			anyCut = true;
		}
	}
	if (!anyCut)
	{
		// SJE r_saberSliceInsideCull: no cut runs through this surface, so its inside can't be seen
		if (insidePass && R_SliceOption(0))
		{
			*outNumIndexes = 0;
		}
		return dropUnused && *outNumIndexes == 0 ? 0 : numVerts;
	}
	if (!anyKept)
	{
		*outNumIndexes = 0;
		return dropUnused ? 0 : numVerts;
	}

	int nextVert = numVerts; // local index of the next new vertex

	// clip the polygon poly (polyCount points) to the side of cut c where s * (vd - off) <= 0, adding the new
	// points where it crosses. false: the polygon is gone (or there was no room for a new vertex).
	auto clipPoly = [&](int* poly, int& polyCount, const int c, const float s, const float off) -> bool
		{
			int numIn = 0;
			for (int k = 0; k < polyCount; k++)
			{
				if (s * (vd[poly[k]][c] - off) <= 0.0f)
				{
					numIn++;
				}
			}
			if (numIn == polyCount)
			{
				return true;
			}
			if (numIn == 0)
			{
				return false;
			}
			int out[3 + MAX_SABER_SLICES * 2 + 2];
			int outN = 0;
			for (int k = 0; k < polyCount && outN < static_cast<int>(ARRAY_LEN(out)) - 1; k++)
			{
				const int a = poly[k];
				const int b = poly[(k + 1) % polyCount];
				const float da = s * (vd[a][c] - off);
				const float db = s * (vd[b][c] - off);
				if (da <= 0.0f)
				{
					out[outN++] = a;
				}
				if ((da <= 0.0f) != (db <= 0.0f))
				{
					if (baseVertex + nextVert >= SHADER_MAX_VERTEXES - 1 || nextVert >= SHADER_MAX_VERTEXES)
					{
						s_sliceNoRoom = true; // SJE r_saberSliceFast 16: a pass that ran out of room is not kept
						return false; // no room for a new vertex: drop the triangle
					}
					const float f = da / (da - db);
					const int nv = nextVert++;
					const int gA = baseVertex + a, gB = baseVertex + b, gN = baseVertex + nv;
					for (int x = 0; x < 3; x++)
					{
						tess.xyz[gN][x] = tess.xyz[gA][x] + f * (tess.xyz[gB][x] - tess.xyz[gA][x]);
						tess.normal[gN][x] = tess.normal[gA][x] + f * (tess.normal[gB][x] - tess.normal[gA][x]);
					}
					tess.xyz[gN][3] = 1.0f;
					tess.normal[gN][3] = 0.0f;
					VectorNormalize(tess.normal[gN]);
					tess.texCoords[gN][0][0] = tess.texCoords[gA][0][0] + f * (tess.texCoords[gB][0][0] - tess.texCoords[gA][0][0]);
					tess.texCoords[gN][0][1] = tess.texCoords[gA][0][1] + f * (tess.texCoords[gB][0][1] - tess.texCoords[gA][0][1]);
					for (int x = 0; x < 4; x++)
					{
						tess.svars.colors[gN][x] = static_cast<byte>(tess.svars.colors[gA][x] + f * (tess.svars.colors[gB][x] - tess.svars.colors[gA][x]));
					}
					for (int cc = 0; cc < m->numCuts; cc++)
					{
						vd[nv][cc] = vd[a][cc] + f * (vd[b][cc] - vd[a][cc]);
					}
					vd[nv][c] = off; // exactly on the clip plane (the cap and the seam look for these)
					out[outN++] = nv;
				}
			}
			if (outN < 3)
			{
				return false;
			}
			memcpy(poly, out, sizeof(int) * outN);
			polyCount = outN;
			return true;
		};

	// SJE r_saberSliceCap: the edges of the clipped mesh that lie on a cut plane
	const bool wantCap = insidePass && R_SliceOption(1) && !boltOn;
	static int capSeg[R_SLICE_MAX_CAP_SEGS][3]; // local vertex a, b, cut
	int numCapSegs = 0;
	float windSign = 0.0f; // > 0: a triangle's (b - a) x (c - a) points along its outward normal
	// (SJE r_saberSliceFast 8: summed only when there is a cap to wind - after the triangle loop, which adds its new
	// vertices after the surface's own and leaves the surface's indexes in tess as they are - and without calls per
	// triangle; the same sums in the same order)
	auto sumWind = [&]()
		{
			for (int t = 0; t + 2 < numIndexes; t += 3)
			{
				const int i0 = static_cast<int>(tess.indexes[baseIndex + t]);
				const int i1 = static_cast<int>(tess.indexes[baseIndex + t + 1]);
				const int i2 = static_cast<int>(tess.indexes[baseIndex + t + 2]);
				const float* p0 = tess.xyz[i0];
				const float* p1 = tess.xyz[i1];
				const float* p2 = tess.xyz[i2];
				const float* n0 = tess.normal[i0];
				const float* n1 = tess.normal[i1];
				const float* n2 = tess.normal[i2];
				const float e1[3] = { p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2] };
				const float e2[3] = { p2[0] - p0[0], p2[1] - p0[1], p2[2] - p0[2] };
				const float cr[3] = { e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0] };
				const float ns[3] = { n0[0] + n1[0] + n2[0], n0[1] + n1[1] + n2[1], n0[2] + n1[2] + n2[2] };
				windSign += cr[0] * ns[0] + cr[1] * ns[1] + cr[2] * ns[2];
			}
		};
	if (wantCap && !fastBones)
	{
		sumWind();
	}

	const int seamCuts = m->numCuts;
	const unsigned char allCuts = static_cast<unsigned char>((1 << m->numCuts) - 1);
	int outCount = 0;
	for (int t = 0; t + 2 < numIndexes; t += 3)
	{
		int poly[3 + MAX_SABER_SLICES * 2 + 2];
		int polyCount = 3;
		for (int k = 0; k < 3; k++)
		{
			poly[k] = static_cast<int>(tess.indexes[baseIndex + t + k]) - baseVertex;
		}

		bool dropped = false;
		// (SJE r_saberSliceFast 8: all three on the kept side of every cut - the clipping would leave it as it is)
		const bool wholeIn = fastBones && (inCut[poly[0]] & inCut[poly[1]] & inCut[poly[2]]) == allCuts;
		for (int c = 0; c < m->numCuts && !dropped && !wholeIn; c++)
		{
			if (!clipPoly(poly, polyCount, c, 1.0f, 0.0f))
			{
				dropped = true;
			}
		}
		if (dropped)
		{
			continue;
		}
		if (seamPass)
		{
			// only the band of this polygon within R_SLICE_SEAM_WIDTH of each cut
			for (int c = 0; c < seamCuts; c++)
			{
				bool nearCut = false;
				for (int k = 0; k < polyCount && !nearCut; k++)
				{
					nearCut = vd[poly[k]][c] > -R_SLICE_SEAM_WIDTH;
				}
				if (!nearCut)
				{
					continue;
				}
				int band[3 + MAX_SABER_SLICES * 2 + 2];
				int bandCount = polyCount;
				memcpy(band, poly, sizeof(int) * polyCount);
				if (!clipPoly(band, bandCount, c, -1.0f, -R_SLICE_SEAM_WIDTH))
				{
					continue;
				}
				for (int k = 1; k + 1 < bandCount; k++)
				{
					if (baseIndex + outCount + 3 > SHADER_MAX_INDEXES)
					{
						s_sliceNoRoom = true; // SJE r_saberSliceFast 16
						break;
					}
					outIdx[outCount++] = static_cast<glIndex_t>(baseVertex + band[0]);
					outIdx[outCount++] = static_cast<glIndex_t>(baseVertex + band[k]);
					outIdx[outCount++] = static_cast<glIndex_t>(baseVertex + band[k + 1]);
				}
			}
			continue;
		}
		for (int k = 1; k + 1 < polyCount; k++)
		{
			if (baseIndex + outCount + 3 > SHADER_MAX_INDEXES)
			{
				s_sliceNoRoom = true; // SJE r_saberSliceFast 16
				break;
			}
			outIdx[outCount++] = static_cast<glIndex_t>(baseVertex + poly[0]);
			outIdx[outCount++] = static_cast<glIndex_t>(baseVertex + poly[k]);
			outIdx[outCount++] = static_cast<glIndex_t>(baseVertex + poly[k + 1]);
		}
		if (wantCap)
		{
			for (int k = 0; k < polyCount && numCapSegs < R_SLICE_MAX_CAP_SEGS; k++)
			{
				const int a = poly[k], b = poly[(k + 1) % polyCount];
				for (int c = 0; c < m->numCuts; c++)
				{
					if (vd[a][c] == 0.0f && vd[b][c] == 0.0f && numCapSegs < R_SLICE_MAX_CAP_SEGS)
					{
						capSeg[numCapSegs][0] = a;
						capSeg[numCapSegs][1] = b;
						capSeg[numCapSegs][2] = c;
						numCapSegs++;
					}
				}
			}
		}
	}

	if (wantCap && fastBones && numCapSegs > 0)
	{
		sumWind();
	}

	if (seamPass && outCount > 0)
	{
		// vertex colours from the heat, fading with the distance from the cut; pushed a little off the skin
		float rgb[3];
		const float heat = R_SliceSeamRgb(ent->e, rgb);
		for (int j = 0; j < nextVert; j++)
		{
			float dist = 1000.0f;
			for (int c = 0; c < m->numCuts; c++)
			{
				const float d = -vd[j][c] < 0.0f ? 0.0f : -vd[j][c];
				if (d < dist)
				{
					dist = d;
				}
			}
			float k = 1.0f - dist / R_SLICE_SEAM_WIDTH;
			k = k < 0.0f ? 0.0f : k * k;
			const int g = baseVertex + j;
			s_sliceSeamK[g] = k; // SJE r_saberSliceFast 16
			for (int x = 0; x < 3; x++)
			{
				tess.vertexColors[g][x] = static_cast<byte>(255.0f * rgb[x]);
				tess.xyz[g][x] += 0.2f * tess.normal[g][x];
			}
			tess.vertexColors[g][3] = static_cast<byte>(255.0f * (k * heat));
			tess.texCoords[g][0][0] = tess.texCoords[g][0][1] = 0.5f; // the cap image's white middle
		}
	}

	if (wantCap && numCapSegs > 0 && windSign != 0.0f)
	{
		// join the segments into loops: their ends meet at the same points (each clipped triangle made its own
		// copies), found by position on a 1/16 unit grid; one loop (or several, e.g. both legs) per cut plane
		static int parent[R_SLICE_MAX_CAP_SEGS * 2];
		static long long keyOf[R_SLICE_MAX_CAP_SEGS * 2];
		const int numEnds = numCapSegs * 2;
		for (int i = 0; i < numEnds; i++)
		{
			const int lv = capSeg[i >> 1][i & 1];
			const float* p = tess.xyz[baseVertex + lv];
			const long long qx = static_cast<long long>(floorf(p[0] * 16.0f + 0.5f)) & 0xFFFFF;
			const long long qy = static_cast<long long>(floorf(p[1] * 16.0f + 0.5f)) & 0xFFFFF;
			const long long qz = static_cast<long long>(floorf(p[2] * 16.0f + 0.5f)) & 0xFFFFF;
			keyOf[i] = (static_cast<long long>(capSeg[i >> 1][2]) << 60) ^ (qx << 40) ^ (qy << 20) ^ qz;
			parent[i] = i;
		}
		auto findRoot = [&](int i)
			{
				while (parent[i] != i)
				{
					parent[i] = parent[parent[i]];
					i = parent[i];
				}
				return i;
			};
		auto unite = [&](const int a, const int b)
			{
				const int ra = findRoot(a), rb = findRoot(b);
				if (ra != rb)
				{
					parent[ra] = rb;
				}
			};
		// the two ends of a segment belong together; ends at the same point too (sort by key)
		static int order[R_SLICE_MAX_CAP_SEGS * 2];
		for (int i = 0; i < numEnds; i++)
		{
			order[i] = i;
			if (i & 1)
			{
				unite(i - 1, i);
			}
		}
		std::sort(order, order + numEnds, [](const int a, const int b) { return keyOf[a] < keyOf[b]; });
		for (int i = 1; i < numEnds; i++)
		{
			if (keyOf[order[i]] == keyOf[order[i - 1]])
			{
				unite(order[i], order[i - 1]);
			}
		}
		// one centre per loop: the length-weighted middle of its segments
		static float centre[R_SLICE_MAX_CAP_SEGS][4];
		static int centreVert[R_SLICE_MAX_CAP_SEGS];
		for (int s = 0; s < numCapSegs; s++)
		{
			centre[s][0] = centre[s][1] = centre[s][2] = centre[s][3] = 0.0f;
			centreVert[s] = -1;
		}
		for (int s = 0; s < numCapSegs; s++)
		{
			const int r = findRoot(s * 2) >> 1;
			const float* a = tess.xyz[baseVertex + capSeg[s][0]];
			const float* b = tess.xyz[baseVertex + capSeg[s][1]];
			const float len = Distance(a, b);
			for (int x = 0; x < 3; x++)
			{
				centre[r][x] += 0.5f * len * (a[x] + b[x]);
			}
			centre[r][3] += len;
		}
		auto addCapVert = [&](const float* p, const float* n, const float* ta, const float* tb) -> int
			{
				if (baseVertex + nextVert >= SHADER_MAX_VERTEXES - 1 || nextVert >= SHADER_MAX_VERTEXES)
				{
					s_sliceNoRoom = true; // SJE r_saberSliceFast 16: a pass that ran out of room is not kept
					return -1;
				}
				const int lv = nextVert++;
				const int g = baseVertex + lv;
				VectorCopy(p, tess.xyz[g]);
				tess.xyz[g][3] = 1.0f;
				VectorCopy(n, tess.normal[g]);
				tess.normal[g][3] = 0.0f;
				tess.texCoords[g][0][0] = DotProduct(p, ta) * (1.0f / 40.0f);
				tess.texCoords[g][0][1] = DotProduct(p, tb) * (1.0f / 40.0f);
				for (int x = 0; x < 4; x++)
				{
					tess.svars.colors[g][x] = 255;
					tess.vertexColors[g][x] = 255;
				}
				for (int cc = 0; cc < m->numCuts; cc++)
				{
					vd[lv][cc] = 0.0f;
				}
				return lv;
			};
		for (int s = 0; s < numCapSegs; s++)
		{
			const int c = capSeg[s][2];
			const int r = findRoot(s * 2) >> 1;
			if (centre[r][3] <= 1e-4f)
			{
				continue;
			}
			// the cap faces the cut away side; drawn by the inside shader (it shows the faces that point away
			// from the camera), so it is wound like a mesh triangle whose outside points into the body
			vec3_t into, ta, tb;
			VectorScale(m->plane[c], -m->sign[c], into);
			VectorNormalize(into);
			PerpendicularVector(ta, into);
			CrossProduct(into, ta, tb);
			if (centreVert[r] < 0)
			{
				vec3_t cp;
				VectorScale(centre[r], 1.0f / centre[r][3], cp);
				centreVert[r] = addCapVert(cp, into, ta, tb);
				if (centreVert[r] < 0)
				{
					break;
				}
			}
			int a = addCapVert(tess.xyz[baseVertex + capSeg[s][0]], into, ta, tb);
			int b = addCapVert(tess.xyz[baseVertex + capSeg[s][1]], into, ta, tb);
			if (a < 0 || b < 0)
			{
				break;
			}
			vec3_t e1, e2, cr;
			VectorSubtract(tess.xyz[baseVertex + a], tess.xyz[baseVertex + centreVert[r]], e1);
			VectorSubtract(tess.xyz[baseVertex + b], tess.xyz[baseVertex + centreVert[r]], e2);
			CrossProduct(e1, e2, cr);
			const float facing = DotProduct(cr, into);
			if (facing == 0.0f)
			{
				continue;
			}
			if ((facing > 0.0f) != (windSign > 0.0f))
			{
				const int sw = a;
				a = b;
				b = sw;
			}
			if (baseIndex + outCount + 3 > SHADER_MAX_INDEXES)
			{
				s_sliceNoRoom = true; // SJE r_saberSliceFast 16
				break;
			}
			outIdx[outCount++] = static_cast<glIndex_t>(baseVertex + centreVert[r]);
			outIdx[outCount++] = static_cast<glIndex_t>(baseVertex + a);
			outIdx[outCount++] = static_cast<glIndex_t>(baseVertex + b);
		}
	}

	// SJE r_saberSliceFast 2 (DH 2026-12-03 "die fps sinken ein bei vielen koerperteilen"): only the vertices the kept
	// triangles use stay in tess. Every vertex of the surface was written to it, and the stage iterator lights (and the
	// driver sends) every vertex in tess - on a cut body most of a surface a cut runs through is gone, and the seam band
	// and the inside use a sliver of it. The used ones move down in their order (each to a place at or before its own),
	// the indexes follow. Not for cloth (its folds and subdivision after the clip go by the surface's own numbers).
	if (dropUnused)
	{
		static int remap[SHADER_MAX_VERTEXES];
		for (int j = 0; j < nextVert; j++)
		{
			remap[j] = -1;
		}
		for (int t = 0; t < outCount; t++)
		{
			remap[static_cast<int>(outIdx[t]) - baseVertex] = 0;
		}
		int used = 0;
		for (int j = 0; j < nextVert; j++)
		{
			if (remap[j] < 0)
			{
				continue;
			}
			remap[j] = used;
			if (used != j)
			{
				const int from = baseVertex + j, to = baseVertex + used;
				memcpy(tess.xyz[to], tess.xyz[from], sizeof(tess.xyz[0]));
				memcpy(tess.normal[to], tess.normal[from], sizeof(tess.normal[0]));
				memcpy(tess.texCoords[to], tess.texCoords[from], sizeof(tess.texCoords[0]));
				memcpy(tess.vertexColors[to], tess.vertexColors[from], sizeof(tess.vertexColors[0]));
				memcpy(tess.vertexAlphas[to], tess.vertexAlphas[from], sizeof(tess.vertexAlphas[0]));
				tess.vertexDlightBits[to] = tess.vertexDlightBits[from];
				memcpy(tess.svars.colors[to], tess.svars.colors[from], sizeof(tess.svars.colors[0]));
				s_sliceSeamK[to] = s_sliceSeamK[from]; // SJE r_saberSliceFast 16
			}
			used++;
		}
		if (used < nextVert)
		{
			for (int t = 0; t < outCount; t++)
			{
				outIdx[t] = static_cast<glIndex_t>(baseVertex + remap[static_cast<int>(outIdx[t]) - baseVertex]);
			}
			nextVert = used;
		}
	}

	memcpy(&tess.indexes[baseIndex], outIdx, sizeof(glIndex_t) * outCount);
	*outNumIndexes = outCount;
	return nextVert;
}

// SJE r_meshClothFolds (0.5; 0 = off; as the SP renderer): mesh cloth darkens the valleys of its folds. A coarse cape has too few points for
// its folds to shade themselves: lit by the vertex normals alone, a fold between two points is a soft gradient at best,
// and in ambient light nothing at all. Each point is shaded by how deep it lies in a valley of the cloth as it is drawn -
// the mean height of its neighbours over its tangent plane, as a part of their distance (a curvature measure, as in
// cavity shading) - beyond what the model's own bind shape has there (painted folds are not darkened twice): from
// MC_FOLD_LO on, up to this much darker at MC_FOLD_HI. Points with the same place in the model (texture seams) count
// as one. Drawing only; the shade is one byte per vertex in tess (ComputeColors multiplies the stage colours by it).
struct mcFold_t
{
	std::vector<int> group;		// per vertex: its group (vertices at the same bind place)
	std::vector<int> start, nb;	// per group: where its neighbour groups start in nb (+ 1 entry)
	std::vector<float> bind;	// per group: the bind shape's valley measure
};
static std::unordered_map<const mdxmSurface_t*, mcFold_t> s_mcFold;
static cvar_t* mc_folds = nullptr;
static void RB_MeshClothFoldsClear()
{
	s_mcFold.clear();
}
static const float MC_FOLD_LO = 0.02f;	// valley measure (beyond the bind shape's) from which a point is darkened ...
static const float MC_FOLD_HI = 0.22f;	// ... and at which it is darkened in full (running capes: a tenth of the points are over 0.15,
// one in a hundred over 0.3 - measured on Dooku, Vader and the Mandalorian)

static float MC_FoldValley(const mcFold_t& f, const int g, const float* gp, const float* gn)
{
	const float* p = &gp[static_cast<size_t>(g) * 3], * n = &gn[static_cast<size_t>(g) * 3];
	float h = 0.0f, len = 0.0f;
	for (int k = f.start[g]; k < f.start[g + 1]; k++)
	{
		const float* q = &gp[static_cast<size_t>(f.nb[k]) * 3];
		const float d[3] = { q[0] - p[0], q[1] - p[1], q[2] - p[2] };
		h += n[0] * d[0] + n[1] * d[1] + n[2] * d[2];
		len += sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
	}
	return len > 1e-4f ? h / len : 0.0f;
}

// group positions and unit normals from per-vertex data (stride floats apart)
static void MC_FoldGather(const mcFold_t& f, const int numGroups, const float* xyz, const float* nrm, const int stride, std::vector<float>& gp, std::vector<float>& gn)
{
	gp.assign(static_cast<size_t>(numGroups) * 3, 0.0f);
	gn.assign(static_cast<size_t>(numGroups) * 3, 0.0f);
	static std::vector<int> cnt;
	cnt.assign(numGroups, 0);
	for (size_t i = 0; i < f.group.size(); i++)
	{
		const int g = f.group[i];
		for (int c = 0; c < 3; c++)
		{
			gp[static_cast<size_t>(g) * 3 + c] += xyz[i * stride + c];
			gn[static_cast<size_t>(g) * 3 + c] += nrm[i * stride + c];
		}
		cnt[g]++;
	}
	for (int g = 0; g < numGroups; g++)
	{
		float* p = &gp[static_cast<size_t>(g) * 3], * n = &gn[static_cast<size_t>(g) * 3];
		const float ic = cnt[g] > 0 ? 1.0f / cnt[g] : 0.0f;
		p[0] *= ic; p[1] *= ic; p[2] *= ic;
		const float l = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
		if (l > 1e-6f) { n[0] /= l; n[1] /= l; n[2] /= l; }
	}
}

static void RB_MeshClothFolds(const mdxmSurface_t* surface, const int baseVertex, const int numVerts)
{
	if (!mc_folds)
	{
		mc_folds = ri.Cvar_Get("r_meshClothFolds", "0.5", CVAR_ARCHIVE_ND, "Mesh cloth darkens the valleys of its folds, up to this much (0 = off, 1 = most)");
	}
	const float strength = mc_folds->value > 1.0f ? 1.0f : mc_folds->value;
	if (!(strength > 0.0f) || numVerts < 3 || baseVertex < 0 || baseVertex + numVerts > SHADER_MAX_VERTEXES)
	{
		return;
	}
	static std::vector<float> gp, gn;
	auto it = s_mcFold.find(surface);
	if (it == s_mcFold.end())
	{
		if (s_mcFold.size() > 512)
		{
			s_mcFold.clear();
		}
		mcFold_t f;
		const mdxmVertex_t* v = reinterpret_cast<const mdxmVertex_t*>(reinterpret_cast<const byte*>(surface) + surface->ofsVerts);
		// vertices at the same bind place are one group
		std::unordered_map<unsigned long long, int> at;
		f.group.resize(numVerts);
		int numGroups = 0;
		for (int i = 0; i < numVerts; i++)
		{
			unsigned long long key = 0;
			for (int c = 0; c < 3; c++)
			{
				key = key * 2097169ULL + static_cast<unsigned long long>(static_cast<long long>(floorf(v[i].vertCoords[c] * 64.0f + 0.5f)) + 1048576LL);
			}
			const auto found = at.find(key);
			if (found == at.end())
			{
				at.emplace(key, numGroups);
				f.group[i] = numGroups++;
			}
			else
			{
				f.group[i] = found->second;
			}
		}
		// each group's neighbour groups, from the triangles
		std::vector<std::vector<int>> nbs(numGroups);
		const int* tri = reinterpret_cast<const int*>(reinterpret_cast<const byte*>(surface) + surface->ofsTriangles);
		for (int k = 0; k < surface->numTriangles; k++)
		{
			for (int e = 0; e < 3; e++)
			{
				const int ia = tri[k * 3 + e], ib = tri[k * 3 + (e + 1) % 3];
				if (ia < 0 || ia >= numVerts || ib < 0 || ib >= numVerts)
				{
					continue;
				}
				const int a = f.group[ia], b = f.group[ib];
				if (a == b)
				{
					continue;
				}
				if (std::find(nbs[a].begin(), nbs[a].end(), b) == nbs[a].end()) nbs[a].push_back(b);
				if (std::find(nbs[b].begin(), nbs[b].end(), a) == nbs[b].end()) nbs[b].push_back(a);
			}
		}
		f.start.resize(static_cast<size_t>(numGroups) + 1);
		for (int g = 0; g < numGroups; g++)
		{
			f.start[g] = static_cast<int>(f.nb.size());
			f.nb.insert(f.nb.end(), nbs[g].begin(), nbs[g].end());
		}
		f.start[numGroups] = static_cast<int>(f.nb.size());
		// the bind shape's own valleys
		std::vector<float> bp(static_cast<size_t>(numVerts) * 3), bn(static_cast<size_t>(numVerts) * 3);
		for (int i = 0; i < numVerts; i++)
		{
			for (int c = 0; c < 3; c++)
			{
				bp[static_cast<size_t>(i) * 3 + c] = v[i].vertCoords[c];
				bn[static_cast<size_t>(i) * 3 + c] = v[i].normal[c];
			}
		}
		MC_FoldGather(f, numGroups, bp.data(), bn.data(), 3, gp, gn);
		f.bind.resize(numGroups);
		for (int g = 0; g < numGroups; g++)
		{
			f.bind[g] = MC_FoldValley(f, g, gp.data(), gn.data());
		}
		it = s_mcFold.emplace(surface, std::move(f)).first;
	}
	const mcFold_t& f = it->second;
	if (static_cast<int>(f.group.size()) != numVerts)
	{
		return;
	}
	const int numGroups = static_cast<int>(f.bind.size());
	MC_FoldGather(f, numGroups, &tess.xyz[baseVertex][0], &tess.normal[baseVertex][0], 4, gp, gn);
	static std::vector<unsigned char> gs;
	gs.resize(numGroups);
	bool any = false;
	for (int g = 0; g < numGroups; g++)
	{
		float x = (MC_FoldValley(f, g, gp.data(), gn.data()) - f.bind[g] - MC_FOLD_LO) * (1.0f / (MC_FOLD_HI - MC_FOLD_LO));
		x = x < 0.0f ? 0.0f : (x > 1.0f ? 1.0f : x);
		x = x * x * (3.0f - 2.0f * x);
		gs[g] = static_cast<unsigned char>(255.0f * (1.0f - strength * x) + 0.5f);
		any = any || gs[g] < 255;
	}
	if (!any && tess.clothShadeNum == 0)
	{
		return;	// nothing to darken in this batch so far
	}
	// vertices of the batch before this surface are lit as they are
	for (int i = tess.clothShadeNum; i < baseVertex; i++)
	{
		tess.clothShade[i] = 255;
	}
	for (int i = 0; i < numVerts; i++)
	{
		tess.clothShade[baseVertex + i] = gs[f.group[i]];
	}
	tess.clothShadeNum = baseVertex + numVerts;
}

// SJE: r_meshClothSubdiv (0 = off, 1 = on, 2 = twice). A coarse cape (Vader's: 10-15 units between points) is drawn
// with flat facets and straight edges, most visibly along its outline and in its folds. Mesh cloth surfaces are
// drawn with each triangle split in four, the new points on the smooth curved patch through the corners and their
// normals (MC_EdgePoint: PN triangles). Drawing only: the simulation and the model are untouched. Triangles sharing
// an edge share its new point, and the copies of a point at a texture seam get theirs at the same spot (the cloth
// gives them the same position and normal), so no cracks open.
static int RB_MeshClothSubdivRoom(const int verts, const int tris, const int levels)
{
	int v = verts, t = tris, lv = 0;
	for (; lv < levels; lv++)
	{
		if (v + 3 * t >= SHADER_MAX_VERTEXES || 12 * t >= SHADER_MAX_INDEXES)
		{
			break;
		}
		v += 3 * t;
		t *= 4;
	}
	return lv;
}

static void RB_MeshClothSubdivide(const int firstVert, const int firstIndex)
{
	const int nv = tess.numVertexes - firstVert;
	const int ni = tess.numIndexes - firstIndex;
	const int nt = ni / 3;
	if (nt <= 0 || nv <= 0 || nv >= 4096)
	{
		return;
	}
	if (tess.numVertexes + 3 * nt >= SHADER_MAX_VERTEXES || tess.numIndexes + 9 * nt >= SHADER_MAX_INDEXES)
	{
		return;
	}
	// the triangles' indexes, copied first: the new ones are written over them (a plain loop with its bound checked
	// rather than memcpy, so code analysis can see every read below is of a copied index, C6385)
	const int n3 = nt * 3;
	if (n3 > SHADER_MAX_INDEXES || firstIndex < 0 || firstIndex + n3 > SHADER_MAX_INDEXES)
	{
		return;
	}
	static glIndex_t oldIdx[SHADER_MAX_INDEXES];
	for (int i = 0; i < n3; i++)
	{
		oldIdx[i] = tess.indexes[firstIndex + i];
	}
	// edge -> its new point: open addressing, keyed by the two local vertex numbers (12 bits each)
	constexpr int HB = 15, HS = 1 << HB;
	static int hKey[HS], hVal[HS], hUsed[HS];
	int nUsed = 0;
	auto edgePoint = [&](const int a, const int b) -> glIndex_t
		{
			const int la = a - firstVert, lb = b - firstVert;
			const int key = (la < lb ? (la << 12) | lb : (lb << 12) | la) + 1;
			unsigned h = (static_cast<unsigned>(key) * 2654435761u) >> (32 - HB);
			while (hKey[h])
			{
				if (hKey[h] == key)
				{
					return static_cast<glIndex_t>(hVal[h]);
				}
				h = (h + 1) & (HS - 1);
			}
			const int v = tess.numVertexes++;
			MC_EdgePoint(tess.xyz[a], tess.normal[a], tess.xyz[b], tess.normal[b], tess.xyz[v], tess.normal[v], mc_subdivMean ? mc_subdivMean->integer : 1);
			tess.xyz[v][3] = tess.xyz[a][3];
			tess.normal[v][3] = tess.normal[a][3];
			if (tess.clothShadeNum > 0)	// SJE r_meshClothFolds
			{
				tess.clothShade[v] = static_cast<byte>((tess.clothShade[a] + tess.clothShade[b] + 1) >> 1);
			}
			for (int s = 0; s < NUM_TEX_COORDS; s++)
			{
				tess.texCoords[v][s][0] = 0.5f * (tess.texCoords[a][s][0] + tess.texCoords[b][s][0]);
				tess.texCoords[v][s][1] = 0.5f * (tess.texCoords[a][s][1] + tess.texCoords[b][s][1]);
			}
			// DH 2026-12-03: and the colours, the mean of the two ends. The saber cut's seam band on cut cloth is drawn in
			// vertex colours (rgbGen / alphaGen vertex): a new point had whatever an earlier batch had left at its place in
			// tess, so parts of the band came out grey or in another surface's colours, depending on what was drawn before
			for (int x = 0; x < 4; x++)
			{
				tess.vertexColors[v][x] = static_cast<byte>((tess.vertexColors[a][x] + tess.vertexColors[b][x] + 1) >> 1);
				tess.vertexAlphas[v][x] = static_cast<byte>((tess.vertexAlphas[a][x] + tess.vertexAlphas[b][x] + 1) >> 1);
				tess.svars.colors[v][x] = static_cast<byte>((tess.svars.colors[a][x] + tess.svars.colors[b][x] + 1) >> 1);
			}
			tess.vertexDlightBits[v] = tess.vertexDlightBits[a] | tess.vertexDlightBits[b];
			hKey[h] = key;
			hVal[h] = v;
			hUsed[nUsed++] = static_cast<int>(h);
			return static_cast<glIndex_t>(v);
		};
	glIndex_t* out = &tess.indexes[firstIndex];
	for (int i = 0; i + 2 < n3; i += 3)
	{
		const glIndex_t a = oldIdx[i], b = oldIdx[i + 1], c = oldIdx[i + 2];
		const glIndex_t ab = edgePoint(a, b), bc = edgePoint(b, c), ca = edgePoint(c, a);
		*out++ = a; *out++ = ab; *out++ = ca;
		*out++ = ab; *out++ = b; *out++ = bc;
		*out++ = ca; *out++ = bc; *out++ = c;
		*out++ = ab; *out++ = bc; *out++ = ca;
	}
	tess.numIndexes = firstIndex + nt * 12;
	for (int i = 0; i < nUsed; i++)
	{
		hKey[hUsed[i]] = 0;
	}
}

/*
RB_SliceGlowKeep / RB_SliceGlowReuse (SJE r_saberSliceFast 4, DH 2026-12-03 "die fps sinken ein bei vielen
koerperteilen"): with dynamic glow the back end draws the list a second time, only the shaders with a glow stage - a
hot cut's inside and its seam band. Each of those cut surfaces was copied and clipped again for it, to exactly the
same vertices and triangles. The main pass keeps what it wrote to tess for such a surface, the glow pass copies it
back. One view at a time (RB_SliceGlowReset at the start of RB_DrawSurfs); not for cloth.
*/
struct sliceGlowKeep_t
{
	int vertOfs, numVerts, idxOfs, numIdx;
};
static std::unordered_map<const CRenderableSurface*, sliceGlowKeep_t> s_sgKeep;
static std::vector<float> s_sgXyz, s_sgNormal, s_sgTex;
static std::vector<byte> s_sgVertColor, s_sgVertAlpha, s_sgColor;
static std::vector<int> s_sgDlight;
static std::vector<glIndex_t> s_sgIdx;

void RB_SliceGlowReset()
{
	if (s_sgKeep.empty())
	{
		return;
	}
	s_sgKeep.clear();
	s_sgXyz.clear();
	s_sgNormal.clear();
	s_sgTex.clear();
	s_sgVertColor.clear();
	s_sgVertAlpha.clear();
	s_sgColor.clear();
	s_sgDlight.clear();
	s_sgIdx.clear();
}

static void RB_SliceGlowKeep(const CRenderableSurface* surf, const int baseVertex, const int baseIndex, const bool isCloth)
{
	extern bool g_bRenderGlowingObjects;
	extern bool g_bDynamicGlowSupported;
	if (g_bRenderGlowingObjects || isCloth || !(R_SliceOption(3) & 4) || !g_bDynamicGlowSupported || !(RB_SMP(dynamicGlow, r_DynamicGlow->integer))
		|| !tess.shader || !tess.shader->hasGlow || !backEnd.currentEntity || !(backEnd.currentEntity->e.renderfx & RF_SABERSLICE)
		|| backEnd.currentEntity->e.sliceCount <= 0)
	{
		return;
	}
	const int nv = tess.numVertexes - baseVertex, ni = tess.numIndexes - baseIndex;
	if (nv < 0 || ni < 0)
	{
		return;
	}
	const sliceGlowKeep_t k = { static_cast<int>(s_sgXyz.size() / 4), nv, static_cast<int>(s_sgIdx.size()), ni };
	s_sgXyz.insert(s_sgXyz.end(), &tess.xyz[baseVertex][0], &tess.xyz[baseVertex][0] + 4 * nv);
	s_sgNormal.insert(s_sgNormal.end(), &tess.normal[baseVertex][0], &tess.normal[baseVertex][0] + 4 * nv);
	s_sgTex.insert(s_sgTex.end(), &tess.texCoords[baseVertex][0][0], &tess.texCoords[baseVertex][0][0] + 2 * NUM_TEX_COORDS * nv);
	s_sgVertColor.insert(s_sgVertColor.end(), &tess.vertexColors[baseVertex][0], &tess.vertexColors[baseVertex][0] + 4 * nv);
	s_sgVertAlpha.insert(s_sgVertAlpha.end(), &tess.vertexAlphas[baseVertex][0], &tess.vertexAlphas[baseVertex][0] + 4 * nv);
	s_sgColor.insert(s_sgColor.end(), &tess.svars.colors[baseVertex][0], &tess.svars.colors[baseVertex][0] + 4 * nv);
	s_sgDlight.insert(s_sgDlight.end(), &tess.vertexDlightBits[baseVertex], &tess.vertexDlightBits[baseVertex] + nv);
	for (int t = 0; t < ni; t++)
	{
		s_sgIdx.push_back(static_cast<glIndex_t>(tess.indexes[baseIndex + t] - baseVertex));
	}
	s_sgKeep[surf] = k;
}

static bool RB_SliceGlowReuse(const CRenderableSurface* surf)
{
	extern bool g_bRenderGlowingObjects;
	if (!g_bRenderGlowingObjects || s_sgKeep.empty())
	{
		return false;
	}
	const auto it = s_sgKeep.find(surf);
	if (it == s_sgKeep.end())
	{
		return false;
	}
	const sliceGlowKeep_t& k = it->second;
	RB_CheckOverflow(k.numVerts, k.numIdx);
	const int baseVertex = tess.numVertexes, baseIndex = tess.numIndexes;
	if (k.numVerts > 0)
	{
		const size_t v = static_cast<size_t>(k.vertOfs);
		memcpy(&tess.xyz[baseVertex][0], &s_sgXyz[v * 4], sizeof(float) * 4 * k.numVerts);
		memcpy(&tess.normal[baseVertex][0], &s_sgNormal[v * 4], sizeof(float) * 4 * k.numVerts);
		memcpy(reinterpret_cast<float*>(tess.texCoords) + static_cast<size_t>(baseVertex) * 2 * NUM_TEX_COORDS, &s_sgTex[v * 2 * NUM_TEX_COORDS], sizeof(float) * 2 * NUM_TEX_COORDS * k.numVerts); // (the whole block: all its texture sets)
		memcpy(&tess.vertexColors[baseVertex][0], &s_sgVertColor[v * 4], 4 * k.numVerts);
		memcpy(&tess.vertexAlphas[baseVertex][0], &s_sgVertAlpha[v * 4], 4 * k.numVerts);
		memcpy(&tess.svars.colors[baseVertex][0], &s_sgColor[v * 4], 4 * k.numVerts);
		memcpy(&tess.vertexDlightBits[baseVertex], &s_sgDlight[v], sizeof(int) * k.numVerts);
	}
	for (int t = 0; t < k.numIdx; t++)
	{
		tess.indexes[baseIndex + t] = static_cast<glIndex_t>(baseVertex + s_sgIdx[static_cast<size_t>(k.idxOfs) + t]);
	}
	tess.numVertexes += k.numVerts;
	tess.numIndexes += k.numIdx;
	if (tess.clothShadeNum > 0) // as the surface's own path does for a surface that is not cloth (r_meshClothFolds)
	{
		for (int g = tess.clothShadeNum; g < tess.numVertexes; g++)
		{
			tess.clothShade[g] = 255;
		}
		tess.clothShadeNum = tess.numVertexes;
	}
	return true;
}

/*
RB_SliceOwnBatch (DH 2026-12-03): in the inside and the seam band pass each surface of a cut model is drawn in a batch
of its own. Those shaders add light in their later stages (the cut face's blood and glow, the band's glow), and the
stage iterator draws one stage for the whole batch before the next: where two cut faces lie on each other (armour over
the body, cut by the same plane) a shared batch added the covered face's light as well - twice as bright there, and
only where the two had happened to share a batch, which depended on how full it was. Alone, each surface is drawn
whole before the next, as surfaces of two different shaders always were. Not in the glow pass: only the adding stages
are drawn there, and their sum is the same in any order.
*/
static void RB_SliceOwnBatch()
{
	extern bool g_bRenderGlowingObjects;
	const trRefEntity_t* const ent = backEnd.currentEntity;
	if (g_bRenderGlowingObjects || !ent || !(ent->e.renderfx & RF_SABERSLICE) || ent->e.sliceCount <= 0 || !tess.shader
		|| tess.numVertexes <= 0 || !(R_SliceIsInsideShader(tess.shader) || tess.shader == tr.saberSliceSeamShader))
	{
		return;
	}
	RB_EndSurface();
	RB_BeginSurface(tess.shader, tess.fogNum);
}

/*
RB_SliceMemoTake / RB_SliceMemoKeep (SJE r_saberSliceFast 16, DH 2026-12-03 "je mehr koerperstuecke da liegen umso mehr
dropt die fps"): the parts of cut bodies lie still most of the time, yet each pass (main, inside, seam band) of each of
their surfaces was skinned, clipped and capped anew in every frame - with 20 cut bodies right after the cuts that was
half of the frame. Counted on 20 cut bodies: 92 % of the passes had the same input as the frame before, right after the
cuts 85 % with the seam band's heat set aside. What a pass left in tess is kept, with what it was made from: the
matrices of the bones the surface's vertices are skinned with, the cut planes and modes, the options. A later frame
with the same inputs takes it back - the same numbers, so the same picture; the seam band's colours are made from that
frame's heat, as the clipper makes them. Not for cloth (simulated), a surface with gore marks (they read the skinned
surface), a bolt-on (its modes come from where it sits on the body), r_smp, a pass the clipper ran out of room for. Let
go when not drawn for a while, and all of it at a renderer restart and a new level (surfaces and shaders may then be
others at the same addresses). A pass is kept anew at most every 16th frame: one whose inputs keep changing (MP's
ragdolls do not settle) was copied into the memo in every frame and hardly ever taken back.
(2026-12-21) r_saberSliceFast 32: lying bodies and pieces are never quite still - their bone matrices and cut planes
change in the last digits from frame to frame (2^-16 seen in the matrices).
Five cut battle droids lying still: 140 passes a frame were clipped again for that alone (and 274 taken back).
With bit 32 a pass is taken back when no value differs from the kept one by more than R_SLICE_MEMO_TURN (the
turning part of a matrix, the plane's direction) or R_SLICE_MEMO_MOVE (a position, the plane's distance, in units):
what is drawn then lies at most about 0.005 units from where the clipper would put it (a 50 unit body), far below
a pixel, and it is always measured against the kept pass, so it does not add up. Anything that really moves is
clipped anew as before.
*/
struct sliceMemoKey_t
{
	const void* bones;
	const void* surface;
	const void* shader;
	bool operator==(const sliceMemoKey_t& o) const
	{
		return bones == o.bones && surface == o.surface && shader == o.shader;
	}
};
struct sliceMemoKeyHash_t
{
	size_t operator()(const sliceMemoKey_t& k) const
	{
		size_t h = std::hash<const void*>()(k.bones);
		h ^= std::hash<const void*>()(k.surface) + 0x9e3779b9 + (h << 6) + (h >> 2);
		h ^= std::hash<const void*>()(k.shader) + 0x9e3779b9 + (h << 6) + (h >> 2);
		return h;
	}
};
struct sliceMemo_t
{
	int frame = 0; // last drawn
	int kept = 0; // the frame it was last kept in (kept again 16 frames later at the earliest)
	int options = 0;
	int numCuts = 0, numBones = 0;
	float plane[MAX_SABER_SLICES][4] = {};
	float sign[MAX_SABER_SLICES] = {};
	std::vector<unsigned char> modes; // numCuts rows of numBones (at most SLICE_MAX_BONES)
	std::vector<float> boneMats; // 12 floats per bone reference the surface's vertices use
	int numVerts = 0, numIdx = 0;
	std::vector<float> xyz, normal, tex;
	std::vector<byte> vertColor, vertAlpha, color;
	std::vector<int> dlight;
	std::vector<glIndex_t> idx; // from the pass's first vertex
	std::vector<float> seamK; // seam band: the fading per vertex before the heat
};
static std::unordered_map<sliceMemoKey_t, sliceMemo_t, sliceMemoKeyHash_t> s_smMemo;
static std::unordered_map<const void*, std::vector<int>> s_smRefs; // per surface: the bone references its vertices use
static int s_smNewest = 0, s_smSwept = 0;
struct sliceMemoPending_t // what RB_SliceMemoTake did not have, for RB_SliceMemoKeep after the clipper
{
	bool valid;
	sliceMemoKey_t key;
	const sliceModes_t* m;
	int options;
};
static sliceMemoPending_t s_smPending = {};

/*
(2026-12-21) r_saberSliceFast 64: RB_G2PrepareDrawSurfs skins every ghoul2 surface on the job workers before the list
is drawn - also the surfaces of cut bodies whose passes the memo then gives back, so that skinning was thrown away.
Five cut battle droids lying still: 117,000 vertices skinned ahead in every frame, 66,000 with this.
Per surface of a cut body (bone cache, surface): the last frame one of its passes was given back and the last frame
one was not. A surface whose passes were all given back in the frame before is left out of the skinning ahead; if
a pass then needs it after all (the part moved), the surface is skinned when drawn, by the same G2_SkinSurface as
on the workers - the same numbers, so the same picture either way. Not for cloth and the rest the memo leaves out
(they are never given back), not with r_smp (no memo).
*/
struct sliceMemoUse_t
{
	int taken = -1;  // the last frame a pass was given back from the memo
	int missed = -1; // the last frame a pass was not
};
static std::unordered_map<sliceMemoKey_t, sliceMemoUse_t, sliceMemoKeyHash_t> s_smUse; // shader left empty in the key

void RB_SliceMemoClear()
{
	s_smMemo.clear();
	s_smRefs.clear();
	s_smNewest = s_smSwept = 0;
	s_smPending = {};
	s_smUse.clear();
}

// the bone references the vertices of a surface are skinned with - all that G2_SkinSurface reads of the bones
static const std::vector<int>& RB_SliceMemoRefs(const mdxmSurface_t* surface)
{
	const auto it = s_smRefs.find(surface);
	if (it != s_smRefs.end())
	{
		return it->second;
	}
	std::vector<unsigned char> used(static_cast<size_t>(surface->numBoneReferences > 0 ? surface->numBoneReferences : 0), 0);
	const auto* v = reinterpret_cast<const mdxmVertex_t*>(reinterpret_cast<const byte*>(surface) + surface->ofsVerts);
	for (int j = 0; j < surface->numVerts; j++, v++)
	{
		const int n = G2_GetVertWeights(v);
		for (int k = 0; k < n; k++)
		{
			const int r = G2_GetVertBoneIndex(v, k);
			if (r >= 0 && r < surface->numBoneReferences)
			{
				used[static_cast<size_t>(r)] = 1;
			}
		}
	}
	std::vector<int>& out = s_smRefs[surface];
	for (int r = 0; r < surface->numBoneReferences; r++)
	{
		if (used[static_cast<size_t>(r)])
		{
			out.push_back(r);
		}
	}
	return out;
}

// the options the clipper's result depends on
static int RB_SliceMemoOptions()
{
	return (R_SliceOption(0) ? 1 : 0) | (R_SliceOption(1) ? 2 : 0) | (R_SliceOption(3) & (2 | 8)) << 2;
}

// (2026-12-21) r_saberSliceFast 32: rows of 4 floats (3 turning values, then a position / distance), compared within
// float rounding; a NaN never counts as near
#define R_SLICE_MEMO_TURN 1.0e-4f
#define R_SLICE_MEMO_MOVE 1.0e-3f
static bool RB_SliceMemoNear(const float* a, const float* b, const int n)
{
	for (int i = 0; i < n; i++)
	{
		if (!(fabsf(a[i] - b[i]) <= ((i & 3) == 3 ? R_SLICE_MEMO_MOVE : R_SLICE_MEMO_TURN)))
		{
			return false;
		}
	}
	return true;
}

static bool RB_SliceMemoSame(const sliceMemo_t& e, CBoneCache* bones, const mdxmSurface_t* surface, const sliceModes_t* m, const int options)
{
	if (e.options != options || e.numCuts != m->numCuts || e.numBones != m->numBones)
	{
		return false;
	}
	const size_t numCuts = static_cast<size_t>(m->numCuts);
	const bool roundingOnly = (R_SliceOption(3) & 32) != 0; // (2026-12-21) within float rounding
	if ((roundingOnly ? !RB_SliceMemoNear(&e.plane[0][0], &m->plane[0][0], static_cast<int>(4 * numCuts))
		: memcmp(e.plane, m->plane, sizeof(float) * 4 * numCuts) != 0) || memcmp(e.sign, m->sign, sizeof(float) * numCuts))
	{
		return false;
	}
	const size_t numBones = static_cast<size_t>(m->numBones < SLICE_MAX_BONES ? m->numBones : SLICE_MAX_BONES);
	for (size_t c = 0; c < numCuts; c++)
	{
		if (memcmp(&e.modes[c * numBones], m->mode[c], numBones))
		{
			return false;
		}
	}
	const int* refs = reinterpret_cast<const int*>(reinterpret_cast<const byte*>(surface) + surface->ofsBoneReferences);
	const std::vector<int>& used = RB_SliceMemoRefs(surface);
	if (e.boneMats.size() != used.size() * 12)
	{
		return false;
	}
	for (size_t i = 0; i < used.size(); i++)
	{
		const float* now = &bones->EvalRender(refs[used[i]]).matrix[0][0];
		if (roundingOnly ? !RB_SliceMemoNear(&e.boneMats[i * 12], now, 12) : memcmp(&e.boneMats[i * 12], now, sizeof(float) * 12) != 0)
		{
			return false;
		}
	}
	return true;
}

// the seam band's colours from the heat now, on vertices kept from an earlier frame (as the clipper colours them)
static void RB_SliceSeamColours(const refEntity_t& e, const float* seamK, const int baseVertex, const int numVerts)
{
	float rgb[3];
	const float heat = R_SliceSeamRgb(e, rgb);
	for (int j = 0; j < numVerts; j++)
	{
		const int g = baseVertex + j;
		for (int x = 0; x < 3; x++)
		{
			tess.vertexColors[g][x] = static_cast<byte>(255.0f * rgb[x]);
		}
		tess.vertexColors[g][3] = static_cast<byte>(255.0f * (seamK[j] * heat));
	}
}

// is this pass of the current entity's surface one for the memo? The modes into *mOut.
static bool RB_SliceMemoFor(const CRenderableSurface* surf, const mdxmSurface_t* surface, const bool isCloth, const sliceModes_t** mOut)
{
	if (!(R_SliceOption(3) & 16) || isCloth || R_SmpActive() || surf->smpXyz || !surface || !surf->boneCache
		|| surface->numVerts <= 0 || surface->numVerts > SHADER_MAX_VERTEXES)
	{
		return false;
	}
#ifdef _G2_GORE
	if (surf->goreChain)
	{
		return false;
	}
#endif
	const trRefEntity_t* ent = backEnd.currentEntity;
	if (!ent || !R_SliceActive(ent->e) || !ent->e.ghoul2)
	{
		return false;
	}
	CGhoul2Info_v& ghoul2 = *static_cast<CGhoul2Info_v*>(ent->e.ghoul2);
	if (!ghoul2.IsValid() || ghoul2.size() < 1 || !ghoul2[0].mValid || !ghoul2[0].mBoneCache || !ghoul2[0].aHeader
		|| surf->boneCache != ghoul2[0].mBoneCache)
	{
		return false;
	}
	const sliceModes_t* m = R_SliceBuildModes(ent->e, *ghoul2[0].mBoneCache, ghoul2[0].aHeader, tr.frameCount);
	if (!m)
	{
		return false;
	}
	*mOut = m;
	return true;
}

// true: the pass was kept from an earlier frame with the same inputs and is now in tess, from *outBaseVertex /
// *outBaseIndex (a batch without room for it is drawn first - where the clipper would have run out of room)
static bool RB_SliceMemoTake(const CRenderableSurface* surf, const mdxmSurface_t* surface, const bool isCloth, int* outBaseVertex, int* outBaseIndex)
{
	s_smPending.valid = false;
	const sliceModes_t* m = nullptr;
	if (!RB_SliceMemoFor(surf, surface, isCloth, &m))
	{
		if (!s_smUse.empty() && backEnd.currentEntity && (backEnd.currentEntity->e.renderfx & RF_SABERSLICE) && surf)
		{
			const auto u = s_smUse.find({ surf->boneCache, surface, nullptr }); // (r_saberSliceFast 64) e.g. gore marks now
			if (u != s_smUse.end())
			{
				u->second.missed = tr.frameCount;
			}
		}
		return false;
	}
	if (tr.frameCount < s_smNewest)
	{
		RB_SliceMemoClear(); // the frame count started over (a renderer restart)
	}
	s_smNewest = tr.frameCount;
	if (tr.frameCount - s_smSwept > 64)
	{
		for (auto it = s_smMemo.begin(); it != s_smMemo.end();)
		{
			it = tr.frameCount - it->second.frame > 32 ? s_smMemo.erase(it) : std::next(it);
		}
		for (auto it = s_smUse.begin(); it != s_smUse.end();)
		{
			it = tr.frameCount - (std::max)(it->second.taken, it->second.missed) > 32 ? s_smUse.erase(it) : std::next(it);
		}
		s_smSwept = tr.frameCount;
	}
	const sliceMemoKey_t key = { surf->boneCache, surface, tess.shader };
	const int options = RB_SliceMemoOptions();
	sliceMemoUse_t& use = s_smUse[{ surf->boneCache, surface, nullptr }]; // (r_saberSliceFast 64)
	const int missedBefore = use.missed;
	use.missed = tr.frameCount; // unless it is given back below
	const auto it = s_smMemo.find(key);
	if (it == s_smMemo.end())
	{
		s_smPending = { true, key, m, options };
		return false;
	}
	sliceMemo_t& e = it->second;
	e.frame = tr.frameCount;
	if (!RB_SliceMemoSame(e, surf->boneCache, surface, m, options))
	{
		// other inputs: kept anew after the clipper - but not more often than every 16th frame. A part that keeps
		// moving (MP's ragdolls do not settle) was copied into the memo in every frame and hardly ever taken back;
		// once it lies still it is taken back again 16 frames later at the most
		if (tr.frameCount - e.kept >= 16)
		{
			s_smPending = { true, key, m, options };
		}
		return false;
	}
	use.missed = missedBefore;
	use.taken = tr.frameCount;
	RB_CheckOverflow(e.numVerts, e.numIdx);
	const int baseVertex = tess.numVertexes, baseIndex = tess.numIndexes;
	*outBaseVertex = baseVertex;
	*outBaseIndex = baseIndex;
	if (e.numVerts > 0)
	{
		const size_t n = static_cast<size_t>(e.numVerts);
		memcpy(&tess.xyz[baseVertex][0], e.xyz.data(), sizeof(float) * 4 * n);
		memcpy(&tess.normal[baseVertex][0], e.normal.data(), sizeof(float) * 4 * n);
		memcpy(reinterpret_cast<float*>(tess.texCoords) + static_cast<size_t>(baseVertex) * 2 * NUM_TEX_COORDS, e.tex.data(), sizeof(float) * 2 * NUM_TEX_COORDS * n); // (the whole block: all its texture sets)
		memcpy(&tess.vertexColors[baseVertex][0], e.vertColor.data(), 4 * n);
		memcpy(&tess.vertexAlphas[baseVertex][0], e.vertAlpha.data(), 4 * n);
		memcpy(&tess.svars.colors[baseVertex][0], e.color.data(), 4 * n);
		memcpy(&tess.vertexDlightBits[baseVertex], e.dlight.data(), sizeof(int) * n);
	}
	for (int t = 0; t < e.numIdx; t++)
	{
		tess.indexes[baseIndex + t] = static_cast<glIndex_t>(baseVertex + e.idx[static_cast<size_t>(t)]);
	}
	if (!e.seamK.empty())
	{
		RB_SliceSeamColours(backEnd.currentEntity->e, e.seamK.data(), baseVertex, e.numVerts);
	}
	tess.numVertexes += e.numVerts;
	tess.numIndexes += e.numIdx;
	return true;
}

// after the clipper: keep what the pass left in tess, if RB_SliceMemoTake asked for it
static void RB_SliceMemoKeep(const CRenderableSurface* surf, const mdxmSurface_t* surface, const int baseVertex, const int baseIndex)
{
	if (!s_smPending.valid)
	{
		return;
	}
	s_smPending.valid = false;
	if (s_smPending.key.bones != surf->boneCache || s_smPending.key.surface != surface || s_smPending.key.shader != tess.shader)
	{
		return;
	}
	const int nv = tess.numVertexes - baseVertex, ni = tess.numIndexes - baseIndex;
	if (nv < 0 || ni < 0)
	{
		return;
	}
	if (s_sliceNoRoom)
	{
		s_smMemo.erase(s_smPending.key); // what it made depended on where the batch stood
		return;
	}
	const sliceModes_t* m = s_smPending.m;
	sliceMemo_t& e = s_smMemo[s_smPending.key];
	e.frame = tr.frameCount;
	e.kept = tr.frameCount;
	e.options = s_smPending.options;
	e.numCuts = m->numCuts;
	e.numBones = m->numBones;
	memcpy(e.plane, m->plane, sizeof(e.plane));
	memcpy(e.sign, m->sign, sizeof(e.sign));
	const size_t numBones = static_cast<size_t>(m->numBones < SLICE_MAX_BONES ? m->numBones : SLICE_MAX_BONES);
	e.modes.resize(static_cast<size_t>(m->numCuts) * numBones);
	for (int c = 0; c < m->numCuts; c++)
	{
		memcpy(&e.modes[static_cast<size_t>(c) * numBones], m->mode[c], numBones);
	}
	const int* refs = reinterpret_cast<const int*>(reinterpret_cast<const byte*>(surface) + surface->ofsBoneReferences);
	const std::vector<int>& used = RB_SliceMemoRefs(surface);
	e.boneMats.resize(used.size() * 12);
	for (size_t i = 0; i < used.size(); i++)
	{
		memcpy(&e.boneMats[i * 12], surf->boneCache->EvalRender(refs[used[i]]).matrix, sizeof(float) * 12);
	}
	e.numVerts = nv;
	e.numIdx = ni;
	e.xyz.assign(&tess.xyz[baseVertex][0], &tess.xyz[baseVertex][0] + 4 * nv);
	e.normal.assign(&tess.normal[baseVertex][0], &tess.normal[baseVertex][0] + 4 * nv);
	e.tex.assign(&tess.texCoords[baseVertex][0][0], &tess.texCoords[baseVertex][0][0] + 2 * NUM_TEX_COORDS * nv);
	e.vertColor.assign(&tess.vertexColors[baseVertex][0], &tess.vertexColors[baseVertex][0] + 4 * nv);
	e.vertAlpha.assign(&tess.vertexAlphas[baseVertex][0], &tess.vertexAlphas[baseVertex][0] + 4 * nv);
	e.color.assign(&tess.svars.colors[baseVertex][0], &tess.svars.colors[baseVertex][0] + 4 * nv);
	e.dlight.assign(&tess.vertexDlightBits[baseVertex], &tess.vertexDlightBits[baseVertex] + nv);
	e.idx.resize(static_cast<size_t>(ni));
	for (int t = 0; t < ni; t++)
	{
		e.idx[static_cast<size_t>(t)] = static_cast<glIndex_t>(tess.indexes[baseIndex + t] - baseVertex);
	}
	if (tess.shader == tr.saberSliceSeamShader && ni > 0)
	{
		e.seamK.assign(&s_sliceSeamK[baseVertex], &s_sliceSeamK[baseVertex] + nv);
	}
	else
	{
		e.seamK.clear();
	}
}

// (2026-12-21) r_saberSliceFast 64: leave this surface out of the skinning ahead - every pass of it was given back
// from the memo in the frame before, none was not
static bool RB_SliceMemoSkipsSkin(const trRefEntity_t* ent, const CRenderableSurface* cs)
{
	if ((R_SliceOption(3) & (16 | 64)) != (16 | 64) || s_smUse.empty() || !ent || !(ent->e.renderfx & RF_SABERSLICE)
		|| ent->e.sliceCount <= 0 || !cs->boneCache)
	{
		return false;
	}
	const auto u = s_smUse.find({ cs->boneCache, cs->surfaceData, nullptr });
	return u != s_smUse.end() && u->second.taken >= tr.frameCount - 1 && u->second.missed < u->second.taken;
}

/*
RB_SliceRoom (DH 2026-12-03): the room a surface of the current entity asks for in tess. A cut model's clipper adds
the vertices where triangles cross a cut and the cap's (RB_SaberSliceSurface): with room for the surface's own
vertices only, a batch already well filled had none left for them - triangles along the cut were dropped and the cut
face left unfinished, depending on what was drawn before it in the batch. For a cut model: as many vertices again,
and the triangles as indexes (three each) twice, at most a whole batch. Otherwise as it always was.
*/
static void RB_SliceRoom(const int numVerts, const int numTriangles)
{
	const trRefEntity_t* const ent = backEnd.currentEntity;
	if (!ent || !(ent->e.renderfx & RF_SABERSLICE) || ent->e.sliceCount <= 0)
	{
		RB_CheckOverflow(numVerts, numTriangles);
		return;
	}
	RB_SliceOwnBatch();
	const int verts = numVerts * 2 < SHADER_MAX_VERTEXES - 1 ? numVerts * 2 : SHADER_MAX_VERTEXES - 1;
	const int indexes = numTriangles * 6 < SHADER_MAX_INDEXES - 1 ? numTriangles * 6 : SHADER_MAX_INDEXES - 1;
	RB_CheckOverflow(verts > numVerts ? verts : numVerts, indexes > numTriangles ? indexes : numTriangles);
}

void RB_SurfaceGhoul(CRenderableSurface* surf)
{
	PROFILE_ZONE("Ghoul2 surface (skin + cloth)");
	CRenderableSurface* const sliceSurf = surf; // surf is reused by the gore loop below
	if (RB_SliceGlowReuse(sliceSurf)) // SJE r_saberSliceFast 4: the main pass kept it for the glow pass
	{
#ifdef _G2_GORE
		delete sliceSurf; // as the surface's own path does in the glow pass (the main pass left it for this)
#endif
		return;
	}
#ifdef G2_PERFORMANCE_ANALYSIS
	G2PerformanceTimer_RB_SurfaceGhoul.Start();
#endif

	static int j;
	static int baseIndex, baseVertex;
	static int numVerts;
	static mdxmVertex_t* v;
	static int* triangles;
	static int indexes;
	static glIndex_t* tessIndexes;
	static mdxmVertexTexCoord_t* pTexCoords;

#ifdef _G2_GORE
	if (surf->alternateTex)
	{
		auto data = (int*)surf->alternateTex;
		numVerts = *data++;
		indexes = *data++;
		// first up, sanity check our numbers (a cut model: room for what its clipper adds)
		RB_SliceRoom(numVerts, indexes);
		indexes *= 3;

		const int* goreMap = data; // gore vertex -> mdxm surface vertex
		data += numVerts;

		baseIndex = tess.numIndexes;
		baseVertex = tess.numVertexes;

		memcpy(&tess.xyz[baseVertex][0], data, sizeof(float) * 4 * numVerts);
		data += 4 * numVerts;
		memcpy(&tess.normal[baseVertex][0], data, sizeof(float) * 4 * numVerts);
		data += 4 * numVerts;
		assert(numVerts > 0);

		float* texCoords = tess.texCoords[baseVertex][0];
		int hack = baseVertex;
		//rww - since the array is arranged as such we cannot increment
		//the relative memory position to get where we want. Maybe this
		//is why sof2 has the texCoords array reversed. In any case, I
		//am currently too lazy to get around it.
		//Or can you += array[.][x]+2?
		if (surf->scale > 1.0f)
		{
			for (j = 0; j < numVerts; j++)
			{
				texCoords[0] = (*(float*)data - 0.5f) * surf->scale + 0.5f;
				data++;
				texCoords[1] = (*(float*)data - 0.5f) * surf->scale + 0.5f;
				data++;
				hack++;
				texCoords = tess.texCoords[hack][0];
			}
		}
		else
		{
			for (j = 0; j < numVerts; j++)
			{
				texCoords[0] = *(float*)data++;
				texCoords[1] = *(float*)data++;
				hack++;
				texCoords = tess.texCoords[hack][0];
			}
		}

		//now check for fade overrides -rww
		if (surf->fade)
		{
			static int lFade;
			static int i;

			if (surf->fade < 1.0)
			{
				tess.fading = true;
				lFade = Q_ftol(254.4f * surf->fade);

				for (i = 0; i < numVerts; i++)
				{
					tess.svars.colors[i + baseVertex][3] = lFade;
				}
			}
			else if (surf->fade > 2.0f && surf->fade < 3.0f)
			{
				//hack to fade out on RGB if desired (don't want to add more to CRenderableSurface) -rww
				tess.fading = true;
				lFade = Q_ftol(254.4f * (surf->fade - 2.0f));

				for (i = 0; i < numVerts; i++)
				{
					if (lFade < tess.svars.colors[i + baseVertex][0])
					{
						//don't set it unless the fade is less than the current r value (to avoid brightening suddenly before we start fading)
						tess.svars.colors[i + baseVertex][0] = tess.svars.colors[i + baseVertex][1] = tess.svars.colors[
							i + baseVertex][2] = lFade;
					}

					//Set the alpha as well I suppose, no matter what
					tess.svars.colors[i + baseVertex][3] = lFade;
				}
			}
		}

		glIndex_t* indexPtr = &tess.indexes[baseIndex];
		triangles = data;
		for (j = indexes; j; j--)
		{
			*indexPtr++ = baseVertex + *triangles++;
		}
		// saber slice: clip the gore marks with the body
		int sliceNumIndexes = indexes;
		const int sliceNumVerts = RB_SaberSliceSurface(sliceSurf, sliceSurf->surfaceData, baseVertex, numVerts, baseIndex, indexes, goreMap, &sliceNumIndexes, true);
		tess.numIndexes += sliceNumIndexes;
		tess.numVertexes += sliceNumVerts;
		return;
	}
#endif

	// grab the pointer to the surface info within the loaded mesh file
	mdxmSurface_t* surface = surf->surfaceData;

	CBoneCache* bones = surf->boneCache;

#ifndef _G2_GORE //we use this later, for gore
	delete surf;
#endif

	// mesh cloth surface? (r_smp: the cloth state is the front end's, not looked at from here)
	bool isCloth = false;
	if (!R_SmpOnRenderThread() && r_meshCloth && r_meshCloth->integer)
	{
		const auto mdxm = reinterpret_cast<const mdxmHeader_t*>(reinterpret_cast<const byte*>(surface) + surface->ofsHeader);
		const auto ho = reinterpret_cast<const mdxmHierarchyOffsets_t*>(reinterpret_cast<const byte*>(mdxm) + sizeof(mdxmHeader_t));
		const auto sh = reinterpret_cast<const mdxmSurfHierarchy_t*>(reinterpret_cast<const byte*>(ho) + ho->offsets[surface->thisSurfaceIndex]);
		isCloth = MC_IsClothSurface(surface, MC_ModelPath(bones, mdxm), sh->name, mdxm->name);
	}
	// SJE: r_meshClothSubdiv: cloth is drawn with its triangles split, so room for that
	const int mcLevels = isCloth && r_meshClothSubdiv && r_meshClothSubdiv->integer > 0
		? RB_MeshClothSubdivRoom(surface->numVerts, surface->numTriangles, r_meshClothSubdiv->integer > 2 ? 2 : r_meshClothSubdiv->integer) : 0;

	// first up, sanity check our numbers
	if (mcLevels)
	{
		int needVerts = surface->numVerts, needTris = surface->numTriangles;
		for (int lv = 0; lv < mcLevels; lv++)
		{
			needVerts += 3 * needTris;
			needTris *= 4;
		}
		RB_SliceOwnBatch(); // a cut model's cloth too
		RB_CheckOverflow(needVerts, needTris * 3);
	}
	else
	{
		RB_SliceRoom(surface->numVerts, surface->numTriangles); // a cut model: room for what its clipper adds
	}

	// SJE r_saberSliceFast 16: a pass of a cut model whose inputs are those of an earlier frame - what it made then
	{
		int memoBaseVertex = 0, memoBaseIndex = 0;
		if (RB_SliceMemoTake(sliceSurf, surface, isCloth, &memoBaseVertex, &memoBaseIndex))
		{
			if (tess.clothShadeNum > 0) // as below for a surface that is not cloth (r_meshClothFolds)
			{
				for (int g = tess.clothShadeNum; g < tess.numVertexes; g++)
				{
					tess.clothShade[g] = 255;
				}
				tess.clothShadeNum = tess.numVertexes;
			}
			RB_SliceGlowKeep(sliceSurf, memoBaseVertex, memoBaseIndex, isCloth); // SJE r_saberSliceFast 4
#ifdef _G2_GORE
			// as at the end below: the surface is let go after its last pass
			extern bool g_bRenderGlowingObjects;
			extern bool g_bDynamicGlowSupported;
			if (!tess.shader->hasGlow || g_bRenderGlowingObjects || !g_bDynamicGlowSupported || !RB_SMP(dynamicGlow, r_DynamicGlow->integer))
			{
				delete sliceSurf;
			}
#endif
#ifdef G2_PERFORMANCE_ANALYSIS
			G2Time_RB_SurfaceGhoul += G2PerformanceTimer_RB_SurfaceGhoul.End();
#endif
			return;
		}
	}

	//
	// deform the vertexes by the lerped bones
	//

	// first up, sanity check our numbers
	baseVertex = tess.numVertexes;
	triangles = (int*)((byte*)surface + surface->ofsTriangles);
	baseIndex = tess.numIndexes;
#if 0
	indexes = surface->numTriangles * 3;
	for (j = 0; j < indexes; j++) {
		tess.indexes[baseIndex + j] = baseVertex + triangles[j];
	}
	tess.numIndexes += indexes;
#else
	indexes = surface->numTriangles; //*3;	//unrolled 3 times, don't multiply
	tessIndexes = &tess.indexes[baseIndex];
	for (j = 0; j < indexes; j++)
	{
		*tessIndexes++ = baseVertex + *triangles++;
		*tessIndexes++ = baseVertex + *triangles++;
		*tessIndexes++ = baseVertex + *triangles++;
	}
	tess.numIndexes += indexes * 3;
#endif

	numVerts = surface->numVerts;

	baseVertex = tess.numVertexes;
	v = (mdxmVertex_t*)((byte*)surface + surface->ofsVerts);
	pTexCoords = (mdxmVertexTexCoord_t*)&v[numVerts];

	const g2PreSurf_t* pre = RB_G2PreSkinned(surf);
	const bool smpSkinned = surf->smpXyz != nullptr;
	if (smpSkinned)
	{
		// r_smp: skinned, and its cloth simulated, by the front end into this frame's memory
		memcpy(&tess.xyz[baseVertex][0], surf->smpXyz, sizeof(float) * 4 * numVerts);
		memcpy(&tess.normal[baseVertex][0], surf->smpNormal, sizeof(float) * 4 * numVerts);
	}
	else if (pre)
	{
		// skinned, and its cloth simulated, on the job workers before this list was drawn
		memcpy(&tess.xyz[baseVertex][0], &s_g2PreXyz[static_cast<size_t>(pre->vertOfs) * 4], sizeof(float) * 4 * numVerts);
		memcpy(&tess.normal[baseVertex][0], &s_g2PreNormal[static_cast<size_t>(pre->vertOfs) * 4], sizeof(float) * 4 * numVerts);
	}
	else
	{
		G2_SkinSurface(surface, bones, &tess.xyz[baseVertex], &tess.normal[baseVertex]);
	}
	for (j = 0; j < numVerts; j++)
	{
		tess.texCoords[baseVertex + j][0][0] = pTexCoords[j].texCoords[0];
		tess.texCoords[baseVertex + j][0][1] = pTexCoords[j].texCoords[1];
	}

	// mesh cloth: replace free robe vertices with simulated positions before
	// gore copies them and before the surface is drawn (the pre-pass already did)
	if (isCloth && !pre && !smpSkinned)
	{
		RB_MeshClothApply(bones, surface);
	}

#ifdef _G2_GORE
	const CRenderableSurface* storeSurf = surf;

	while (surf->goreChain)
	{
		surf = static_cast<CRenderableSurface*>(surf->goreChain);
		if (surf->alternateTex)
		{
			auto data = (int*)surf->alternateTex;
			const int gnumVerts = *data++;
			data++;

			auto fdata = (float*)data;
			fdata += gnumVerts;
			for (j = 0; j < gnumVerts; j++)
			{
				assert(data[j] >= 0 && data[j] < numVerts);
				memcpy(fdata, &tess.xyz[tess.numVertexes + data[j]][0], sizeof(float) * 3);
				fdata += 4;
			}
			for (j = 0; j < gnumVerts; j++)
			{
				assert(data[j] >= 0 && data[j] < numVerts);
				memcpy(fdata, &tess.normal[tess.numVertexes + data[j]][0], sizeof(float) * 3);
				fdata += 4;
			}
		}
		else
		{
			assert(0);
		}
	}

#endif

	// saber slice: clip the surface against the cut planes (adds the new edge vertices)
	{
		int sliceNumIndexes = tess.numIndexes - baseIndex;
		const int sliceNumVerts = RB_SaberSliceSurface(sliceSurf, surface, baseVertex, surface->numVerts, baseIndex, tess.numIndexes - baseIndex, nullptr, &sliceNumIndexes, !isCloth);
		tess.numIndexes = baseIndex + sliceNumIndexes;
		tess.numVertexes += sliceNumVerts;
		RB_SliceMemoKeep(sliceSurf, surface, baseVertex, baseIndex); // SJE r_saberSliceFast 16
	}
	// SJE r_meshClothFolds: the valleys of the cloth's folds a little darker (per vertex; the slice's and the subdivision's
	// new vertices follow)
	if (isCloth)
	{
		RB_MeshClothFolds(surface, baseVertex, surface->numVerts);
	}
	if (tess.clothShadeNum > 0)
	{
		for (int g = tess.clothShadeNum; g < tess.numVertexes; g++)
		{
			tess.clothShade[g] = 255;
		}
		tess.clothShadeNum = tess.numVertexes;
	}
	// SJE: r_meshClothSubdiv: the cloth's triangles drawn split, on the curved patch through its points
	for (int lv = 0; lv < mcLevels; lv++)
	{
		RB_MeshClothSubdivide(baseVertex, baseIndex);
	}
	// SJE r_meshClothTwoSide: cloth drawn two-sided is lit on the side the camera sees. The vertex lighting takes
	// the modelled (outer) normal for both sides, so cloth that turns its inner side to the camera - a strip folded
	// over, a robe panel lying on the ground inner side up - was lit as if seen from its other side: dark jagged
	// patches in bright cloth, which read as holes ("torn"). Animated cloth never shows its inner side like that;
	// simulated cloth does. A vertex whose normal points away from the view point gets it turned round, through the
	// direction to the camera where it lies edge-on (no jump as the cloth turns). Vertices that face the camera are
	// not touched. rend2 does this per pixel in its shader.
	if (isCloth && mc_twoSide && mc_twoSide->integer && tess.shader && tess.shader->cullType == CT_TWO_SIDED)
	{
		const float* vo = backEnd.ori.viewOrigin;
		for (int g = baseVertex; g < tess.numVertexes; g++)
		{
			float* n = tess.normal[g];
			vec3_t toView;
			VectorSubtract(vo, tess.xyz[g], toView);
			if (VectorNormalize(toView) < 1e-4f) continue;
			const float d = DotProduct(n, toView);
			if (d >= 0.0f) continue;
			const float t = d <= -MC_TWOSIDE_EDGE ? 1.0f : d * (-1.0f / MC_TWOSIDE_EDGE);	// 0 edge-on .. 1 turned away
			const float a = 1.0f - 2.0f * t, b = 1.0f - fabsf(a);
			for (int x = 0; x < 3; x++) n[x] = a * n[x] + b * toView[x];
			VectorNormalize(n);
			if (g < tess.clothShadeNum)	// SJE r_meshClothFolds: seen from its inner side a valley is a ridge - not darkened
			{
				tess.clothShade[g] = static_cast<byte>(tess.clothShade[g] + t * (255 - tess.clothShade[g]));
			}
		}
	}
	if (tess.clothShadeNum > 0)	// SJE r_meshClothFolds: the subdivision's new vertices have theirs
	{
		tess.clothShadeNum = tess.numVertexes;
	}

	RB_SliceGlowKeep(sliceSurf, baseVertex, baseIndex, isCloth); // SJE r_saberSliceFast 4

#ifdef _G2_GORE
	// SJE: deleted last of all - the saber slice clipper above still reads the surface (its bone cache). The delete
	// came before the clipper, which then read freed memory (mostly still the old values; a wrong cut or a crash
	// once the heap had handed the block out again).
	// NOTE: This is required because a ghoul model might need to be rendered twice a frame (don't cringe,
	// it's not THAT bad), so we only delete it when doing the glow pass. Warning though, this assumes that
	// the glow is rendered _second_!!! If that changes, change this!
	extern bool g_bRenderGlowingObjects;
	extern bool g_bDynamicGlowSupported;
	if (!tess.shader->hasGlow || g_bRenderGlowingObjects || !g_bDynamicGlowSupported || !RB_SMP(dynamicGlow, r_DynamicGlow->integer))	// r_smp: the frame's value, as the glow pass sees it
	{
		delete storeSurf;
	}
#endif

#ifdef G2_PERFORMANCE_ANALYSIS
	G2Time_RB_SurfaceGhoul += G2PerformanceTimer_RB_SurfaceGhoul.End();
#endif
}
#endif
#endif

/*
=================
R_LoadMDXM - load a Ghoul 2 Mesh file
=================
*/
/*

Some information used in the creation of the JK2 - JKA bone remap table

These are the old bones:
Complete list of all 72 bones:

*/

int OldToNewRemapTable[72] = {
	0, // Bone 0:   "model_root":           Parent: ""  (index -1)
	1, // Bone 1:   "pelvis":               Parent: "model_root"  (index 0)
	2, // Bone 2:   "Motion":               Parent: "pelvis"  (index 1)
	3, // Bone 3:   "lfemurYZ":             Parent: "pelvis"  (index 1)
	4, // Bone 4:   "lfemurX":              Parent: "pelvis"  (index 1)
	5, // Bone 5:   "ltibia":               Parent: "pelvis"  (index 1)
	6, // Bone 6:   "ltalus":               Parent: "pelvis"  (index 1)
	6, // Bone 7:   "ltarsal":              Parent: "pelvis"  (index 1)
	7, // Bone 8:   "rfemurYZ":             Parent: "pelvis"  (index 1)
	8, // Bone 9:   "rfemurX":	            Parent: "pelvis"  (index 1)
	9, // Bone10:   "rtibia":	            Parent: "pelvis"  (index 1)
	10, // Bone11:   "rtalus":	            Parent: "pelvis"  (index 1)
	10, // Bone12:   "rtarsal":              Parent: "pelvis"  (index 1)
	11, // Bone13:   "lower_lumbar":         Parent: "pelvis"  (index 1)
	12, // Bone14:   "upper_lumbar":	        Parent: "lower_lumbar"  (index 13)
	13, // Bone15:   "thoracic":	            Parent: "upper_lumbar"  (index 14)
	14, // Bone16:   "cervical":	            Parent: "thoracic"  (index 15)
	15, // Bone17:   "cranium":              Parent: "cervical"  (index 16)
	16, // Bone18:   "ceyebrow":	            Parent: "face_always_"  (index 71)
	17, // Bone19:   "jaw":                  Parent: "face_always_"  (index 71)
	18, // Bone20:   "lblip2":	            Parent: "face_always_"  (index 71)
	19, // Bone21:   "leye":		            Parent: "face_always_"  (index 71)
	20, // Bone22:   "rblip2":	            Parent: "face_always_"  (index 71)
	21, // Bone23:   "ltlip2":               Parent: "face_always_"  (index 71)
	22, // Bone24:   "rtlip2":	            Parent: "face_always_"  (index 71)
	23, // Bone25:   "reye":		            Parent: "face_always_"  (index 71)
	24, // Bone26:   "rclavical":            Parent: "thoracic"  (index 15)
	25, // Bone27:   "rhumerus":             Parent: "thoracic"  (index 15)
	26, // Bone28:   "rhumerusX":            Parent: "thoracic"  (index 15)
	27, // Bone29:   "rradius":              Parent: "thoracic"  (index 15)
	28, // Bone30:   "rradiusX":             Parent: "thoracic"  (index 15)
	29, // Bone31:   "rhand":                Parent: "thoracic"  (index 15)
	29, // Bone32:   "mc7":                  Parent: "thoracic"  (index 15)
	34, // Bone33:   "r_d5_j1":              Parent: "thoracic"  (index 15)
	35, // Bone34:   "r_d5_j2":              Parent: "thoracic"  (index 15)
	35, // Bone35:   "r_d5_j3":              Parent: "thoracic"  (index 15)
	30, // Bone36:   "r_d1_j1":              Parent: "thoracic"  (index 15)
	31, // Bone37:   "r_d1_j2":              Parent: "thoracic"  (index 15)
	31, // Bone38:   "r_d1_j3":              Parent: "thoracic"  (index 15)
	32, // Bone39:   "r_d2_j1":              Parent: "thoracic"  (index 15)
	33, // Bone40:   "r_d2_j2":              Parent: "thoracic"  (index 15)
	33, // Bone41:   "r_d2_j3":              Parent: "thoracic"  (index 15)
	32, // Bone42:   "r_d3_j1":			    Parent: "thoracic"  (index 15)
	33, // Bone43:   "r_d3_j2":		        Parent: "thoracic"  (index 15)
	33, // Bone44:   "r_d3_j3":              Parent: "thoracic"  (index 15)
	34, // Bone45:   "r_d4_j1":              Parent: "thoracic"  (index 15)
	35, // Bone46:   "r_d4_j2":	            Parent: "thoracic"  (index 15)
	35, // Bone47:   "r_d4_j3":		        Parent: "thoracic"  (index 15)
	36, // Bone48:   "rhang_tag_bone":	    Parent: "thoracic"  (index 15)
	37, // Bone49:   "lclavical":            Parent: "thoracic"  (index 15)
	38, // Bone50:   "lhumerus":	            Parent: "thoracic"  (index 15)
	39, // Bone51:   "lhumerusX":	        Parent: "thoracic"  (index 15)
	40, // Bone52:   "lradius":	            Parent: "thoracic"  (index 15)
	41, // Bone53:   "lradiusX":	            Parent: "thoracic"  (index 15)
	42, // Bone54:   "lhand":	            Parent: "thoracic"  (index 15)
	42, // Bone55:   "mc5":		            Parent: "thoracic"  (index 15)
	43, // Bone56:   "l_d5_j1":	            Parent: "thoracic"  (index 15)
	44, // Bone57:   "l_d5_j2":	            Parent: "thoracic"  (index 15)
	44, // Bone58:   "l_d5_j3":	            Parent: "thoracic"  (index 15)
	43, // Bone59:   "l_d4_j1":	            Parent: "thoracic"  (index 15)
	44, // Bone60:   "l_d4_j2":	            Parent: "thoracic"  (index 15)
	44, // Bone61:   "l_d4_j3":	            Parent: "thoracic"  (index 15)
	45, // Bone62:   "l_d3_j1":	            Parent: "thoracic"  (index 15)
	46, // Bone63:   "l_d3_j2":	            Parent: "thoracic"  (index 15)
	46, // Bone64:   "l_d3_j3":	            Parent: "thoracic"  (index 15)
	45, // Bone65:   "l_d2_j1":	            Parent: "thoracic"  (index 15)
	46, // Bone66:   "l_d2_j2":	            Parent: "thoracic"  (index 15)
	46, // Bone67:   "l_d2_j3":	            Parent: "thoracic"  (index 15)
	47, // Bone68:   "l_d1_j1":				Parent: "thoracic"  (index 15)
	48, // Bone69:   "l_d1_j2":	            Parent: "thoracic"  (index 15)
	48, // Bone70:   "l_d1_j3":				Parent: "thoracic"  (index 15)
	52 // Bone71:   "face_always_":			Parent: "cranium"  (index 17)
};

#ifdef SP_GAME
int NewToOldRemapTable[53] = {
0,  // JKA Bone 00 model_root           to JK2 Bone 00 model_root
1,  // JKA Bone 01 pelvis               to JK2 Bone 01 pelvis
2,  // JKA Bone 02 Motion               to JK2 Bone 02 Motion
3,  // JKA Bone 03 lfemurYZ             to JK2 Bone 03 lfemurYZ
4,  // JKA Bone 04 lfemurX              to JK2 Bone 04 lfemurX
5,  // JKA Bone 05 ltibia               to JK2 Bone 05 ltibia
6,  // JKA Bone 06 ltalus               to JK2 Bone 06 ltalus
8,  // JKA Bone 07 rfemurYZ             to JK2 Bone 08 rfemurYZ
9,  // JKA Bone 08 rfemurX              to JK2 Bone 09 rfemurX
10, // JKA Bone 09 rtibia               to JK2 Bone 10 rtibia
11, // JKA Bone 10 rtalus               to JK2 Bone 11 rtalus
13, // JKA Bone 11 lower_lumbar         to JK2 Bone 13 lower_lumbar
14, // JKA Bone 12 upper_lumbar         to JK2 Bone 14 upper_lumbar
15, // JKA Bone 13 thoracic             to JK2 Bone 15 thoracic
16, // JKA Bone 14 cervical             to JK2 Bone 16 cervical
17, // JKA Bone 15 cranium              to JK2 Bone 17 cranium
18, // JKA Bone 16 ceyebrow             to JK2 Bone 18 ceyebrow
19, // JKA Bone 17 jaw                  to JK2 Bone 19 jaw
20, // JKA Bone 18 lblip2               to JK2 Bone 20 lblip2
21, // JKA Bone 19 leye                 to JK2 Bone 21 leye
22, // JKA Bone 20 rblip2               to JK2 Bone 22 rblip2
23, // JKA Bone 21 ltlip2               to JK2 Bone 23 ltlip2
24, // JKA Bone 22 rtlip2               to JK2 Bone 24 rtlip2
25, // JKA Bone 23 reye                 to JK2 Bone 25 reye
26, // JKA Bone 24 rclavical            to JK2 Bone 26 rclavical
27, // JKA Bone 25 rhumerus             to JK2 Bone 27 rhumerus
28, // JKA Bone 26 rhumerusX            to JK2 Bone 28 rhumerusX
29, // JKA Bone 27 rradius              to JK2 Bone 29 rradius
30, // JKA Bone 28 rradiusX             to JK2 Bone 30 rradiusX
31, // JKA Bone 29 rhand                to JK2 Bone 31 rhand
36, // JKA Bone 30 r_d1_j1              to JK2 Bone 36 r_d1_j1
37, // JKA Bone 31 r_d1_j2              to JK2 Bone 37 r_d1_j2
39, // JKA Bone 32 r_d2_j1              to JK2 Bone 39 r_d2_j1
40, // JKA Bone 33 r_d2_j2              to JK2 Bone 40 r_d2_j2
45, // JKA Bone 34 r_d4_j1              to JK2 Bone 45 r_d4_j1
46, // JKA Bone 35 r_d4_j2              to JK2 Bone 46 r_d4_j2
48, // JKA Bone 36 rhang_tag_bone       to JK2 Bone 48 rhang_tag_bone
49, // JKA Bone 37 lclavical            to JK2 Bone 49 lclavical
50, // JKA Bone 38 lhumerus             to JK2 Bone 50 lhumerus
51, // JKA Bone 39 lhumerusX            to JK2 Bone 51 lhumerusX
52, // JKA Bone 40 lradius              to JK2 Bone 52 lradius
53, // JKA Bone 41 lradiusX             to JK2 Bone 53 lradiusX
54, // JKA Bone 42 lhand                to JK2 Bone 54 lhand
59, // JKA Bone 43 l_d4_j1              to JK2 Bone 59 l_d4_j1
60, // JKA Bone 44 l_d4_j2              to JK2 Bone 60 l_d4_j2
65, // JKA Bone 45 l_d2_j1              to JK2 Bone 65 l_d2_j1
66, // JKA Bone 46 l_d2_j2              to JK2 Bone 66 l_d2_j2
68, // JKA Bone 47 l_d1_j1              to JK2 Bone 68 l_d1_j1
69, // JKA Bone 48 l_d1_j2              to JK2 Bone 69 l_d1_j2
3,  // JKA Bone 49 ltail                to JK2 Bone 03 lfemurYZ
8,  // JKA Bone 50 rtail                to JK2 Bone 08 rfemurYZ
54, // JKA Bone 51 lhang_tag_bone       to JK2 Bone 54 lhand
71  // JKA Bone 52 face                 to JK2 Bone 71 face
};
#else
// MD->SJE parity (2026-10-13): the animation set (GLA) a mesh loads, the one its glm names or the master (tr_model.cpp)
qhandle_t R_SJE_ChooseAnimGLA(const char* meshName, const mdxmHeader_t* mdxm, qboolean fresh, qboolean server, char* usedName,
	int usedNameSize);
#endif

qboolean R_LoadMDXM(model_t* mod, void* buffer, const char* mod_name, qboolean& bAlreadyCached)
{
#ifdef SP_GAME
	PROFILE_ZONE("Load: model .glm");
	int					i = 0, l = 0, j = 0;
#else
#ifndef DEDICATED
	PROFILE_ZONE("Load: model .glm");
#endif
	int i = 0, j = 0;
#endif
	mdxmHeader_t* pinmodel = nullptr, * mdxm = nullptr;
	mdxmLOD_t* lod = nullptr;
	mdxmSurface_t* surf = nullptr;
	int					version = 0;
	int					size = 0;
#ifdef SP_GAME
	shader_t* sh = nullptr;
	mdxmSurfHierarchy_t* surfInfo = nullptr;

#ifdef Q3_BIG_ENDIAN
	int					k;
	mdxmTriangle_t* tri;
	mdxmVertex_t* v;
	int* boneRef;
	mdxmLODSurfOffset_t* indexes;
	mdxmVertexTexCoord_t* pTexCoords;
	mdxmHierarchyOffsets_t* surfIndexes;
#endif
#else
	mdxmSurfHierarchy_t* surfInfo = nullptr;

#ifndef DEDICATED
#ifdef Q3_BIG_ENDIAN
	int					k;
	mdxmTriangle_t* tri;
	mdxmVertex_t* v;
	int* boneRef;
	mdxmLODSurfOffset_t* indexes;
	mdxmVertexTexCoord_t* pTexCoords;
	mdxmHierarchyOffsets_t* surfIndexes;
#endif
#else
#if 0 //#ifndef _M_IX86
	int					k;
	int					frameSize;
	mdxmTag_t* tag;
	mdxmTriangle_t* tri;
	mdxmVertex_t* v;
	mdxmFrame_t* cframe;
	int* boneRef;
#endif
#endif
#endif

	pinmodel = static_cast<mdxmHeader_t*>(buffer);
	//
	// read some fields from the binary, but only LittleLong() them when we know this wasn't an already-cached model...
	//
	version = (pinmodel->version);
	size = (pinmodel->ofsEnd);

	if (!bAlreadyCached)
	{
		LL(version);
		LL(size);
	}

	if (version != MDXM_VERSION)
	{
		Com_Printf(S_COLOR_YELLOW  "R_LoadMDXM: %s has wrong version (%i should be %i)\n", mod_name, version, MDXM_VERSION);
		return qfalse;
	}

	mod->type = MOD_MDXM;
	mod->dataSize += size;

	qboolean bAlreadyFound = qfalse;
	mdxm = mod->mdxm = static_cast<mdxmHeader_t*>(RE_RegisterModels_Malloc(size, buffer, mod_name, &bAlreadyFound, TAG_MODEL_GLM));

	if (bAlreadyCached != bAlreadyFound)
	{
		Com_Printf(S_COLOR_YELLOW "R_LoadMDXM: cache flag mismatch for %s (caller:%d cache:%d)\n", mod_name, bAlreadyCached, bAlreadyFound);
	}

	if (!bAlreadyFound)
	{
		bAlreadyCached = qtrue;
		assert(mdxm == buffer);

		LL(mdxm->ident);
		LL(mdxm->version);
#ifdef SP_GAME
		LL(mdxm->numBones);
#else
#ifndef DEDICATED
		LL(mdxm->numBones);
#endif
#endif
		LL(mdxm->numLODs);
		LL(mdxm->ofsLODs);
		LL(mdxm->numSurfaces);
		LL(mdxm->ofsSurfHierarchy);
		LL(mdxm->ofsEnd);
	}

#ifdef SP_GAME
	// first up, go load in the animation file we need that has the skeletal animation info for this model
	mdxm->animIndex = RE_RegisterModel(va("%s.gla", mdxm->animName));

	char  animGLAName[MAX_QPATH];
	char* strippedName = nullptr;
	char* slash = NULL;
	const char* mapname = sv_mapname->string;

	if (strcmp(mapname, "nomap"))
	{
		if (strrchr(mapname, '/'))	//maps in subfolders use the root name, ( presuming only one level deep!)
		{
			mapname = strrchr(mapname, '/') + 1;
		}
		//stripped name of GLA for this model
		Q_strncpyz(animGLAName, mdxm->animName, sizeof(animGLAName));
		slash = strrchr(animGLAName, '/');
		if (slash)
		{
			*slash = 0;
		}
		strippedName = COM_SkipPath(animGLAName);
		// *default (droids, sentries, turrets: their own skeleton) never has a map's cutscene GLA, and a name past MAX_QPATH
		// can't be a file: both failed and were retried for every model load ("Model name exceeds MAX_QPATH" flood)
		if (VALIDSTRING(strippedName) && strippedName[0] != '*')
		{
			const char* cinematic_gla = va("models/players/%s_%s/%s_%s.gla", strippedName, mapname, strippedName, mapname);
			if (strlen(cinematic_gla) < MAX_QPATH)
			{
				RE_RegisterModel(cinematic_gla);
			}
		}
	}

#ifndef JK2_MODE
	bool isAnOldModelFile = false;
	if (mdxm->numBones == 72 && strstr(mdxm->animName, "_humanoid"))
	{
		isAnOldModelFile = true;
	}
#else
	bool isANewModelFile = false;
	if (mdxm->numBones == 53 && strstr(mdxm->animName, "_humanoid"))
	{
		isANewModelFile = true;
	}
#endif

	if (!mdxm->animIndex)
	{
		ri.Printf(PRINT_WARNING, "R_LoadMDXM: missing animation file %s for mesh %s\n", mdxm->animName, mdxm->name);
		return qfalse;
	}
#ifndef JK2_MODE
	else
	{
		// let us mix JK2/JKA models and animations
		if (tr.models[mdxm->animIndex]->mdxa->numBones != 53
			&& tr.models[mdxm->animIndex]->mdxa->numBones != 72 &&
			mdxm->numBones != 53 &&
			mdxm->numBones != 72)
		{
			assert(tr.models[mdxm->animIndex]->mdxa->numBones == mdxm->numBones);
		}
		if (tr.models[mdxm->animIndex]->mdxa->numBones != mdxm->numBones)
		{
			if (isAnOldModelFile)
			{
				ri.Printf(PRINT_WARNING, "R_LoadMDXM: converting jk2 model %s\n", mod_name);
			}
			else
			{
#ifdef _DEBUG
				Com_Error(ERR_DROP, "R_LoadMDXM: %s has different bones than anim (%i != %i)\n", mod_name, mdxm->numBones, tr.models[mdxm->animIndex]->mdxa->numBones);
#else
				ri.Printf(PRINT_WARNING, "R_LoadMDXM: %s has different bones than anim (%i != %i)\n", mod_name, mdxm->numBones, tr.models[mdxm->animIndex]->mdxa->numBones);
#endif
			}
			if (!isAnOldModelFile)
			{//hmm, load up the old JK2 ones anyway?
				return qfalse;
			}
		}
	}
#endif
#else
	// first up, go load in the animation file we need that has the skeletal animation info for this model
	// MD->SJE parity (2026-10-13): the GLA the glm names, or the master one (R_SJE_ChooseAnimGLA, tr_model.cpp); the glm
	// keeps the name of the GLA actually loaded (G2API_GetGLAName: the game and cgame pick the animation.cfg from it)
	char animNameToUse[MAX_QPATH];
	mdxm->animIndex = R_SJE_ChooseAnimGLA(mod_name, mdxm, (qboolean)!bAlreadyFound, qfalse, animNameToUse, sizeof animNameToUse);
	if (mdxm->animIndex)
	{
		Q_strncpyz(mdxm->animName, animNameToUse, sizeof mdxm->animName);
	}

	if (!mdxm->animIndex)
	{
		Com_Printf(S_COLOR_YELLOW  "R_LoadMDXM: missing animation file %s for mesh %s\n", mdxm->animName, mdxm->name);
		return qfalse;
	}
#endif

	mod->numLods = mdxm->numLODs - 1;	//copy this up to the model for ease of use - it wil get inced after this.

	if (bAlreadyFound)
	{
		return qtrue;	// All done. Stop, go no further, do not LittleLong(), do not pass Go...
	}

#ifndef SP_GAME
	bool isAnOldModelFile = false;
	if (mdxm->numBones == 72 && strstr(mdxm->animName, "_humanoid"))
	{
		isAnOldModelFile = true;
	}
#endif

	surfInfo = reinterpret_cast<mdxmSurfHierarchy_t*>(reinterpret_cast<byte*>(mdxm) + mdxm->ofsSurfHierarchy);
#ifdef SP_GAME
#ifdef Q3_BIG_ENDIAN
	surfIndexes = static_cast<mdxmHierarchyOffsets_t*>(reinterpret_cast<byte*>(mdxm) + sizeof(mdxmHeader_t));
#endif
	for (i = 0; i < mdxm->numSurfaces; i++)
	{
		LL(surfInfo->flags);
#else
#ifndef DEDICATED
#ifdef Q3_BIG_ENDIAN
	surfIndexes = (mdxmHierarchyOffsets_t*)((byte*)mdxm + sizeof(mdxmHeader_t));
#endif
	for (i = 0; i < mdxm->numSurfaces; i++)
	{
		LL(surfInfo->flags);
#else
	for (i = 0; i < mdxm->numSurfaces; i++)
	{
#endif
#endif
		LL(surfInfo->numChildren);
		LL(surfInfo->parentIndex);

		Q_strlwr(surfInfo->name);	//just in case

#ifdef SP_GAME
		if (strlen(surfInfo->name) >= 4 && !strcmp(&surfInfo->name[strlen(surfInfo->name) - 4], "_off"))
		{
#else
		if (strlen(surfInfo->name) >= 4 && strcmp(&surfInfo->name[strlen(surfInfo->name) - 4], "_off") == 0)
		{
#endif
			surfInfo->name[strlen(surfInfo->name) - 4] = 0;	//remove "_off" from name
		}

#ifdef SP_GAME
		if (surfInfo->shader[0] == '[')
		{
			surfInfo->shader[0] = 0;	//kill the stupid [nomaterial] since carcass doesn't
		}
#endif

		// do all the children indexs
		for (j = 0; j < surfInfo->numChildren; j++)
		{
			LL(surfInfo->childIndexes[j]);
		}

#ifdef SP_GAME
		// get the shader name
		sh = R_FindShader(surfInfo->shader, lightmapsNone, stylesDefault, qtrue);
		// insert it in the surface list

		if (!sh)
		{
			surfInfo = reinterpret_cast<mdxmSurfHierarchy_t*>((byte*)surfInfo + (intptr_t) & static_cast<mdxmSurfHierarchy_t*>(nullptr)->childIndexes[surfInfo->numChildren]);
			continue;
		}

		if (!sh->defaultShader)
		{
			surfInfo->shaderIndex = sh->index;
		}

		if (surfInfo->shaderIndex)
		{
#else
#ifndef DEDICATED
		// get the shader name
		const shader_t* sh = R_FindShader(surfInfo->shader, lightmapsNone, stylesDefault, qtrue);
		// insert it in the surface list
		if (sh->defaultShader)
		{
			surfInfo->shaderIndex = 0;
		}
		else
		{
			surfInfo->shaderIndex = sh->index;
		}
#else
		surfInfo->shaderIndex = 0;
#endif
#endif
			RE_RegisterModels_StoreShaderRequest(mod_name, &surfInfo->shader[0], &surfInfo->shaderIndex);

#ifdef SP_GAME
		}

#ifdef Q3_BIG_ENDIAN
		// swap the surface offset
		LL(surfIndexes->offsets[i]);
		assert(surfInfo == (mdxmSurfHierarchy_t*)((byte*)surfIndexes + surfIndexes->offsets[i]));
#endif

		// find the next surface
		surfInfo = reinterpret_cast<mdxmSurfHierarchy_t*>((byte*)surfInfo + (intptr_t) & static_cast<mdxmSurfHierarchy_t*>(nullptr)->childIndexes[surfInfo->numChildren]);
#else
#ifndef DEDICATED
#ifdef Q3_BIG_ENDIAN
		// swap the surface offset
		LL(surfIndexes->offsets[i]);
		assert(surfInfo == (mdxmSurfHierarchy_t*)((byte*)surfIndexes + surfIndexes->offsets[i]));
#endif
#endif

		// find the next surface
		surfInfo = reinterpret_cast<mdxmSurfHierarchy_t*>((byte*)surfInfo + (size_t) & static_cast<mdxmSurfHierarchy_t*>(nullptr)->childIndexes[surfInfo->numChildren]);
#endif
	}

	// swap all the LOD's	(we need to do the middle part of this even for intel, because of shader reg and err-check)
	lod = reinterpret_cast<mdxmLOD_t*>(reinterpret_cast<byte*>(mdxm) + mdxm->ofsLODs);
#ifdef SP_GAME
	for (l = 0; l < mdxm->numLODs; l++)
	{
#else
	for (int l = 0; l < mdxm->numLODs; l++)
	{
#endif
		int	triCount = 0;

		LL(lod->ofsEnd);
		// swap all the surfaces
		surf = reinterpret_cast<mdxmSurface_t*>(reinterpret_cast<byte*>(lod) + sizeof(mdxmLOD_t) + (mdxm->numSurfaces * sizeof(mdxmLODSurfOffset_t)));
		for (i = 0; i < mdxm->numSurfaces; i++)
		{
#ifdef SP_GAME
			LL(surf->thisSurfaceIndex);
			LL(surf->ofsHeader);
			LL(surf->numVerts);
			LL(surf->ofsVerts);
#else
#ifndef DEDICATED
			LL(surf->thisSurfaceIndex);
			LL(surf->ofsHeader);
			LL(surf->numVerts);
			LL(surf->ofsVerts);
#endif
#endif
			LL(surf->numTriangles);
			LL(surf->ofsTriangles);
#ifndef SP_GAME
#ifdef DEDICATED
			LL(surf->numVerts);
			LL(surf->ofsVerts);
			LL(surf->ofsEnd);
			LL(surf->ofsHeader);
#endif
#endif
			LL(surf->numBoneReferences);
			LL(surf->ofsBoneReferences);
#ifdef SP_GAME
			LL(surf->ofsEnd);
#else
#ifndef DEDICATED
			LL(surf->ofsEnd);
#endif
#endif

			triCount += surf->numTriangles;

			if (surf->numVerts > SHADER_MAX_VERTEXES) {
				Com_Error(ERR_DROP, "R_LoadMDXM: %s has more than %i verts on a surface (%i)",
					mod_name, SHADER_MAX_VERTEXES, surf->numVerts);
			}
			if (surf->numTriangles * 3 > SHADER_MAX_INDEXES) {
				Com_Error(ERR_DROP, "R_LoadMDXM: %s has more than %i triangles on a surface (%i)",
					mod_name, SHADER_MAX_INDEXES / 3, surf->numTriangles);
			}

			// change to surface identifier
			surf->ident = SF_MDX;

#ifdef SP_GAME
			// register the shaders
#ifdef Q3_BIG_ENDIAN
			// swap the LOD offset
			indexes = (mdxmLODSurfOffset_t*)((byte*)lod + sizeof(mdxmLOD_t));
			LL(indexes->offsets[surf->thisSurfaceIndex]);

			// do all the bone reference data
			boneRef = (int*)((byte*)surf + surf->ofsBoneReferences);
			for (j = 0; j < surf->numBoneReferences; j++)
			{
				LL(boneRef[j]);
			}

			// swap all the triangles
			tri = (mdxmTriangle_t*)((byte*)surf + surf->ofsTriangles);
			for (j = 0; j < surf->numTriangles; j++, tri++)
			{
				LL(tri->indexes[0]);
				LL(tri->indexes[1]);
				LL(tri->indexes[2]);
			}

			// swap all the vertexes
			v = (mdxmVertex_t*)((byte*)surf + surf->ofsVerts);
			pTexCoords = (mdxmVertexTexCoord_t*)&v[surf->numVerts];

			for (j = 0; j < surf->numVerts; j++)
			{
				LF(v->normal[0]);
				LF(v->normal[1]);
				LF(v->normal[2]);

				LF(v->vertCoords[0]);
				LF(v->vertCoords[1]);
				LF(v->vertCoords[2]);

				LF(pTexCoords[j].texCoords[0]);
				LF(pTexCoords[j].texCoords[1]);

				LL(v->uiNmWeightsAndBoneIndexes);

				v++;
			}
#endif

#ifndef JK2_MODE
			if (isAnOldModelFile)
			{
				auto boneRef = reinterpret_cast<int*>(reinterpret_cast<byte*>(surf) + surf->ofsBoneReferences);
				for (j = 0; j < surf->numBoneReferences; j++)
				{
					assert(boneRef[j] >= 0 && boneRef[j] < 72);
					if (boneRef[j] >= 0 && boneRef[j] < 72)
					{
						boneRef[j] = OldToNewRemapTable[boneRef[j]];
					}
					else
					{
						boneRef[j] = 0;
					}
				}
			}
#else
			if (isANewModelFile)
			{
				auto boneRef = reinterpret_cast<int*>(reinterpret_cast<byte*>(surf) + surf->ofsBoneReferences);
				for (j = 0; j < surf->numBoneReferences; j++)
				{
					assert(boneRef[j] >= 0 && boneRef[j] < 53);
					if (boneRef[j] >= 0 && boneRef[j] < 53)
					{
						boneRef[j] = NewToOldRemapTable[boneRef[j]];
					}
					else
					{
						boneRef[j] = 0;
					}
				}
			}
#endif
			// find the next surface
			surf = reinterpret_cast<mdxmSurface_t*>(reinterpret_cast<byte*>(surf) + surf->ofsEnd);
		}
		// find the next LOD
		lod = reinterpret_cast<mdxmLOD_t*>(reinterpret_cast<byte*>(lod) + lod->ofsEnd);
	}

	return qtrue;
}
#else
#ifndef DEDICATED
			// register the shaders
#ifdef Q3_BIG_ENDIAN
			// swap the LOD offset
			indexes = (mdxmLODSurfOffset_t*)((byte*)lod + sizeof(mdxmLOD_t));
			LL(indexes->offsets[surf->thisSurfaceIndex]);

			// do all the bone reference data
			boneRef = (int*)((byte*)surf + surf->ofsBoneReferences);
			for (j = 0; j < surf->numBoneReferences; j++)
			{
				LL(boneRef[j]);
			}

			// swap all the triangles
			tri = (mdxmTriangle_t*)((byte*)surf + surf->ofsTriangles);
			for (j = 0; j < surf->numTriangles; j++, tri++)
			{
				LL(tri->indexes[0]);
				LL(tri->indexes[1]);
				LL(tri->indexes[2]);
			}

			// swap all the vertexes
			v = (mdxmVertex_t*)((byte*)surf + surf->ofsVerts);
			pTexCoords = (mdxmVertexTexCoord_t*)&v[surf->numVerts];

			for (j = 0; j < surf->numVerts; j++)
			{
				LF(v->normal[0]);
				LF(v->normal[1]);
				LF(v->normal[2]);

				LF(v->vertCoords[0]);
				LF(v->vertCoords[1]);
				LF(v->vertCoords[2]);

				LF(pTexCoords[j].texCoords[0]);
				LF(pTexCoords[j].texCoords[1]);

				LL(v->uiNmWeightsAndBoneIndexes);

				v++;
			}
#endif
#endif

			if (isAnOldModelFile)
			{
				auto boneRef = reinterpret_cast<int*>(reinterpret_cast<byte*>(surf) + surf->ofsBoneReferences);
				for (j = 0; j < surf->numBoneReferences; j++)
				{
					assert(boneRef[j] >= 0 && boneRef[j] < 72);
					if (boneRef[j] >= 0 && boneRef[j] < 72)
					{
						boneRef[j] = OldToNewRemapTable[boneRef[j]];
					}
					else
					{
						boneRef[j] = 0;
					}
				}
			}
			// find the next surface
			surf = reinterpret_cast<mdxmSurface_t*>(reinterpret_cast<byte*>(surf) + surf->ofsEnd);
		}
		// find the next LOD
		lod = reinterpret_cast<mdxmLOD_t*>(reinterpret_cast<byte*>(lod) + lod->ofsEnd);
	}
	return qtrue;
}

//#define CREATE_LIMB_HIERARCHY

#ifdef CREATE_LIMB_HIERARCHY

#define NUM_ROOTPARENTS				4
#define NUM_OTHERPARENTS			12
#define NUM_BOTTOMBONES				4

#define CHILD_PADDING				4 //I don't know, I guess this can be changed.

static const char* rootParents[NUM_ROOTPARENTS] =
{
	"rfemurYZ",
	"rhumerus",
	"lfemurYZ",
	"lhumerus"
};

static const char* otherParents[NUM_OTHERPARENTS] =
{
	"rhumerusX",
	"rradius",
	"rradiusX",
	"lhumerusX",
	"lradius",
	"lradiusX",
	"rfemurX",
	"rtibia",
	"rtalus",
	"lfemurX",
	"ltibia",
	"ltalus"
};

static const char* bottomBones[NUM_BOTTOMBONES] =
{
	"rtarsal",
	"rhand",
	"ltarsal",
	"lhand"
};

static qboolean BoneIsRootParent(char* name)
{
	int i = 0;

	while (i < NUM_ROOTPARENTS)
	{
		if (!Q_stricmp(name, rootParents[i]))
		{
			return qtrue;
		}

		i++;
	}

	return qfalse;
}

static qboolean BoneIsOtherParent(char* name)
{
	int i = 0;

	while (i < NUM_OTHERPARENTS)
	{
		if (!Q_stricmp(name, otherParents[i]))
		{
			return qtrue;
		}

		i++;
	}

	return qfalse;
}

static qboolean BoneIsBottom(char* name)
{
	int i = 0;

	while (i < NUM_BOTTOMBONES)
	{
		if (!Q_stricmp(name, bottomBones[i]))
		{
			return qtrue;
		}

		i++;
	}

	return qfalse;
}

static void ShiftMemoryDown(mdxaSkelOffsets_t* offsets, mdxaHeader_t* mdxa, int boneIndex, byte** endMarker)
{
	int i = 0;

	//where the next bone starts
	byte* nextBone = ((byte*)mdxa + sizeof(mdxaHeader_t) + offsets->offsets[boneIndex + 1]);
	int size = (*endMarker - nextBone);

	memmove((nextBone + CHILD_PADDING), nextBone, size);
	memset(nextBone, 0, CHILD_PADDING);
	*endMarker += CHILD_PADDING;
	//Move the whole thing down CHILD_PADDING amount in memory, clear the new preceding space, and increment the end pointer.

	i = boneIndex + 1;

	//Now add CHILD_PADDING amount to every offset beginning at the offset of the bone that was moved.
	while (i < mdxa->numBones)
	{
		offsets->offsets[i] += CHILD_PADDING;
		i++;
	}

	mdxa->ofsFrames += CHILD_PADDING;
	mdxa->ofsCompBonePool += CHILD_PADDING;
	mdxa->ofsEnd += CHILD_PADDING;
	//ofsSkel does not need to be updated because we are only moving memory after that point.
}

//Proper/desired hierarchy list
static const char* BoneHierarchyList[] =
{
	"lfemurYZ",
	"lfemurX",
	"ltibia",
	"ltalus",
	"ltarsal",

	"rfemurYZ",
	"rfemurX",
	"rtibia",
	"rtalus",
	"rtarsal",

	"lhumerus",
	"lhumerusX",
	"lradius",
	"lradiusX",
	"lhand",

	"rhumerus",
	"rhumerusX",
	"rradius",
	"rradiusX",
	"rhand",

	0
};

//Gets the index of a child or parent. If child is passed as qfalse then parent is assumed.
static int BoneParentChildIndex(mdxaHeader_t* mdxa, mdxaSkelOffsets_t* offsets, mdxaSkel_t* boneInfo, qboolean child)
{
	int i = 0;
	int matchindex = -1;
	mdxaSkel_t* bone;
	const char* match = NULL;

	while (BoneHierarchyList[i])
	{
		if (!Q_stricmp(boneInfo->name, BoneHierarchyList[i]))
		{ //we have a match, the slot above this will be our desired parent. (or below for child)
			if (child)
			{
				match = BoneHierarchyList[i + 1];
			}
			else
			{
				match = BoneHierarchyList[i - 1];
			}
			break;
		}
		i++;
	}

	if (!match)
	{ //no good
		return -1;
	}

	i = 0;

	while (i < mdxa->numBones)
	{
		bone = (mdxaSkel_t*)((byte*)mdxa + sizeof(mdxaHeader_t) + offsets->offsets[i]);

		if (bone && !Q_stricmp(bone->name, match))
		{ //this is the one
			matchindex = i;
			break;
		}

		i++;
	}

	return matchindex;
}
#endif //CREATE_LIMB_HIERARCHY
#endif

/*
=================
R_LoadMDXA - load a Ghoul 2 animation file
=================
*/
qboolean R_LoadMDXA(model_t* mod, void* buffer, const char* mod_name, qboolean& bAlreadyCached)
{
#ifdef SP_GAME
	PROFILE_ZONE("Load: animation .gla");
#else
#ifndef DEDICATED
	PROFILE_ZONE("Load: animation .gla");
#endif
#endif
	mdxaHeader_t* pinmodel = nullptr, * mdxa = nullptr;
	int version = 0;
	int size = 0;

#ifdef SP_GAME
#ifdef Q3_BIG_ENDIAN
	int					j, k, i;
	mdxaSkel_t* boneInfo;
	mdxaSkelOffsets_t* offsets;
	int					maxBoneIndex = 0;
	mdxaCompQuatBone_t* pCompBonePool;
	unsigned short* pwIn;
	mdxaIndex_t* pIndex;
	int					tmp;
#endif
#else
#ifdef CREATE_LIMB_HIERARCHY
	int					oSize = 0;
	byte* sizeMarker;
#endif

#ifndef DEDICATED
#ifdef Q3_BIG_ENDIAN
	int					j, k, i;
	mdxaSkel_t* boneInfo;
	mdxaSkelOffsets_t* offsets;
	int					maxBoneIndex = 0;
	mdxaCompQuatBone_t* pCompBonePool;
	unsigned short* pwIn;
	mdxaIndex_t* pIndex;
	int					tmp;
#endif
#else
#if 0 //#ifndef _M_IX86
	int					j, k, i;
	int					frameSize;
	mdxaFrame_t* pIndex;
	mdxaSkel_t* boneInfo;
#endif
#endif
#endif

	pinmodel = static_cast<mdxaHeader_t*>(buffer);
	//
	// read some fields from the binary, but only LittleLong() them when we know this wasn't an already-cached model...
	//
	version = (pinmodel->version);
	size = (pinmodel->ofsEnd);

	if (!bAlreadyCached)
	{
		LL(version);
		LL(size);
	}

	if (version != MDXA_VERSION)
	{
#ifdef SP_GAME
		ri.Printf(PRINT_WARNING, "R_LoadMDXA: %s has wrong version (%i should be %i)\n", mod_name, version,
			MDXA_VERSION);
#else
#ifndef DEDICATED
		ri.Printf(PRINT_ALL, S_COLOR_YELLOW "R_LoadMDXA: %s has wrong version (%i should be %i)\n", mod_name, version,
			MDXA_VERSION);
#else
		Com_Printf(S_COLOR_YELLOW "R_LoadMDXA: %s has wrong version (%i should be %i)\n", mod_name, version, MDXA_VERSION);
#endif
#endif
		return qfalse;
	}

	mod->type = MOD_MDXA;
	mod->dataSize += size;

	qboolean bAlreadyFound = qfalse;

#ifdef SP_GAME
	mdxa = mod->mdxa = static_cast<mdxaHeader_t*>(RE_RegisterModels_Malloc(
		size, buffer, mod_name, &bAlreadyFound, TAG_MODEL_GLA));
#else
#ifdef CREATE_LIMB_HIERARCHY
	oSize = size;

	int childNumber = (NUM_ROOTPARENTS + NUM_OTHERPARENTS);
	size += (childNumber * (CHILD_PADDING * 8)); //Allocate us some extra space so we can shift memory down.
#endif //CREATE_LIMB_HIERARCHY

	mdxa = mod->mdxa = static_cast<mdxaHeader_t*>(RE_RegisterModels_Malloc(size,
#ifdef CREATE_LIMB_HIERARCHY
		NULL,	// I think this'll work, can't really test on PC
#else
		buffer,
#endif
		mod_name, &bAlreadyFound, TAG_MODEL_GLA));
#endif

	if (bAlreadyCached != bAlreadyFound)
	{
		Com_Printf(S_COLOR_YELLOW "R_LoadMDXA: cache flag mismatch for %s (caller:%d cache:%d)\n", mod_name, bAlreadyCached, bAlreadyFound);
	}

	if (!bAlreadyFound)
	{
#ifdef SP_GAME
		bAlreadyCached = qtrue;
		assert(mdxa == buffer);
#else
#ifdef CREATE_LIMB_HIERARCHY
		memcpy(mdxa, buffer, oSize);
#else
		bAlreadyCached = qtrue;
		assert(mdxa == buffer);
#endif
#endif

		LL(mdxa->ident);
		LL(mdxa->version);
		LL(mdxa->numFrames);
#ifdef SP_GAME
		LL(mdxa->ofsFrames);
		LL(mdxa->numBones);
		LL(mdxa->ofsCompBonePool);
		LL(mdxa->ofsSkel);
		LL(mdxa->ofsEnd);
	}

	if (mdxa->numFrames < 1)
	{
		ri.Printf(PRINT_WARNING, "R_LoadMDXA: %s has no frames\n", mod_name);
#else
#ifndef DEDICATED
		LL(mdxa->ofsFrames);
		LL(mdxa->numBones);
		LL(mdxa->ofsCompBonePool);
		LL(mdxa->ofsSkel);
#else
		LL(mdxa->numBones);
		LL(mdxa->ofsFrames);
#endif
		LL(mdxa->ofsEnd);
	}

#ifdef CREATE_LIMB_HIERARCHY
	if (!bAlreadyFound)
	{
		mdxaSkel_t* boneParent;
#if 0 //#ifdef _M_IX86
		mdxaSkel_t* boneInfo;
		int i, k;
#endif

		sizeMarker = (byte*)mdxa + mdxa->ofsEnd;

		//rww - This is probably temporary until we put actual hierarchy in for the models.
		//It is necessary for the correct operation of ragdoll.
		mdxaSkelOffsets_t* offsets = (mdxaSkelOffsets_t*)((byte*)mdxa + sizeof(mdxaHeader_t));

		for (i = 0; i < mdxa->numBones; i++)
		{
			boneInfo = (mdxaSkel_t*)((byte*)mdxa + sizeof(mdxaHeader_t) + offsets->offsets[i]);

			if (boneInfo)
			{
				char* bname = boneInfo->name;

				if (BoneIsRootParent(bname))
				{ //These are the main parent bones. We don't want to change their parents, but we want to give them children.
					ShiftMemoryDown(offsets, mdxa, i, &sizeMarker);

					boneInfo = (mdxaSkel_t*)((byte*)mdxa + sizeof(mdxaHeader_t) + offsets->offsets[i]);

					int newChild = BoneParentChildIndex(mdxa, offsets, boneInfo, qtrue);

					if (newChild != -1)
					{
						boneInfo->numChildren++;
						boneInfo->children[boneInfo->numChildren - 1] = newChild;
					}
					else
					{
						assert(!"Failed to find matching child for bone in hierarchy creation");
					}
				}
				else if (BoneIsOtherParent(bname) || BoneIsBottom(bname))
				{
					if (!BoneIsBottom(bname))
					{ //unless it's last in the chain it has the next bone as a child.
						ShiftMemoryDown(offsets, mdxa, i, &sizeMarker);

						boneInfo = (mdxaSkel_t*)((byte*)mdxa + sizeof(mdxaHeader_t) + offsets->offsets[i]);

						int newChild = BoneParentChildIndex(mdxa, offsets, boneInfo, qtrue);

						if (newChild != -1)
						{
							boneInfo->numChildren++;
							boneInfo->children[boneInfo->numChildren - 1] = newChild;
						}
						else
						{
							assert(!"Failed to find matching child for bone in hierarchy creation");
						}
					}

					//Before we set the parent we want to remove this as a child for whoever was parenting it.
					int oldParent = boneInfo->parent;

					if (oldParent > -1)
					{
						boneParent = (mdxaSkel_t*)((byte*)mdxa + sizeof(mdxaHeader_t) + offsets->offsets[oldParent]);
					}
					else
					{
						boneParent = NULL;
					}

					if (boneParent)
					{
						k = 0;

						while (k < boneParent->numChildren)
						{
							if (boneParent->children[k] == i)
							{ //this bone is the child
								k++;
								while (k < boneParent->numChildren)
								{
									boneParent->children[k - 1] = boneParent->children[k];
									k++;
								}
								boneParent->children[k - 1] = 0;
								boneParent->numChildren--;
								break;
							}
							k++;
						}
					}

					//Now that we have cleared the original parent of ownership, mark the bone's new parent.
					int newParent = BoneParentChildIndex(mdxa, offsets, boneInfo, qfalse);

					if (newParent != -1)
					{
						boneInfo->parent = newParent;
					}
					else
					{
						assert(!"Failed to find matching parent for bone in hierarchy creation");
					}
				}
			}
		}
	}
#endif //CREATE_LIMB_HIERARCHY

	if (mdxa->numFrames < 1)
	{
#ifndef DEDICATED
		ri.Printf(PRINT_ALL, S_COLOR_YELLOW "R_LoadMDXA: %s has no frames\n", mod_name);
#else
		Com_Printf(S_COLOR_YELLOW "R_LoadMDXA: %s has no frames\n", mod_name);
#endif
#endif
		return qfalse;
	}

	if (bAlreadyFound)
	{
		return qtrue; // All done, stop here, do not LittleLong() etc. Do not pass go...
	}

#ifdef SP_GAME
#ifdef Q3_BIG_ENDIAN
	// swap the bone info
	offsets = (mdxaSkelOffsets_t*)((byte*)mdxa + sizeof(mdxaHeader_t));
	for (i = 0; i < mdxa->numBones; i++)
	{
		LL(offsets->offsets[i]);
		boneInfo = (mdxaSkel_t*)((byte*)mdxa + sizeof(mdxaHeader_t) + offsets->offsets[i]);
		LL(boneInfo->flags);
		LL(boneInfo->parent);
		for (j = 0; j < 3; j++)
		{
			for (k = 0; k < 4; k++)
			{
				LF(boneInfo->BasePoseMat.matrix[j][k]);
				LF(boneInfo->BasePoseMatInv.matrix[j][k]);
			}
		}
		LL(boneInfo->numChildren);

		for (k = 0; k < boneInfo->numChildren; k++)
		{
			LL(boneInfo->children[k]);
		}
	}

	// Determine the amount of compressed bones.

	// Find the largest index by iterating through all frames.
	// It is not guaranteed that the compressed bone pool resides
	// at the end of the file.
	for (i = 0; i < mdxa->numFrames; i++)
	{
		for (j = 0; j < mdxa->numBones; j++)
		{
			k = (i * mdxa->numBones * 3) + (j * 3);	// iOffsetToIndex
			pIndex = (mdxaIndex_t*)((byte*)mdxa + mdxa->ofsFrames + k);
			tmp = (pIndex->iIndex[2] << 16) + (pIndex->iIndex[1] << 8) + (pIndex->iIndex[0]);

			if (maxBoneIndex < tmp) {
				maxBoneIndex = tmp;
			}
		}
	}

	// Swap the compressed bones.
	pCompBonePool = (mdxaCompQuatBone_t*)((byte*)mdxa + mdxa->ofsCompBonePool);
	for (i = 0; i <= maxBoneIndex; i++)
	{
		pwIn = (unsigned short*)pCompBonePool[i].Comp;

		for (k = 0; k < 7; k++)
			LS(pwIn[k]);
	}
#endif
#else
#ifndef DEDICATED
#ifdef Q3_BIG_ENDIAN
	// swap the bone info
	offsets = (mdxaSkelOffsets_t*)((byte*)mdxa + sizeof(mdxaHeader_t));
	for (i = 0; i < mdxa->numBones; i++)
	{
		LL(offsets->offsets[i]);
		boneInfo = (mdxaSkel_t*)((byte*)mdxa + sizeof(mdxaHeader_t) + offsets->offsets[i]);
		LL(boneInfo->flags);
		LL(boneInfo->parent);
		for (j = 0; j < 3; j++)
		{
			for (k = 0; k < 4; k++)
			{
				LF(boneInfo->BasePoseMat.matrix[j][k]);
				LF(boneInfo->BasePoseMatInv.matrix[j][k]);
			}
		}
		LL(boneInfo->numChildren);

		for (k = 0; k < boneInfo->numChildren; k++)
		{
			LL(boneInfo->children[k]);
		}
	}

	// Determine the amount of compressed bones.

	// Find the largest index by iterating through all frames.
	// It is not guaranteed that the compressed bone pool resides
	// at the end of the file.
	for (i = 0; i < mdxa->numFrames; i++)
	{
		for (j = 0; j < mdxa->numBones; j++)
		{
			k = (i * mdxa->numBones * 3) + (j * 3);	// iOffsetToIndex
			pIndex = (mdxaIndex_t*)((byte*)mdxa + mdxa->ofsFrames + k);
			tmp = (pIndex->iIndex[2] << 16) + (pIndex->iIndex[1] << 8) + (pIndex->iIndex[0]);

			if (maxBoneIndex < tmp)
			{
				maxBoneIndex = tmp;
			}
		}
	}

	// Swap the compressed bones.
	pCompBonePool = (mdxaCompQuatBone_t*)((byte*)mdxa + mdxa->ofsCompBonePool);
	for (i = 0; i <= maxBoneIndex; i++)
	{
		pwIn = (unsigned short*)pCompBonePool[i].Comp;

		for (k = 0; k < 7; k++)
			LS(pwIn[k]);
	}
#endif
#else
#if 0 //#ifndef _M_IX86

	//
	// optimisation, we don't bother doing this for standard intel case since our data's already in that format...
	//

	// swap all the skeletal info
	boneInfo = (mdxaSkel_t*)((byte*)mdxa + mdxa->ofsSkel);
	for (i = 0; i < mdxa->numBones; i++)
	{
		LL(boneInfo->numChildren);
		LL(boneInfo->parent);
		for (k = 0; k < boneInfo->numChildren; k++)
		{
			LL(boneInfo->children[k]);
		}

		// get next bone
		boneInfo += (size_t)(&((mdxaSkel_t*)0)->children[boneInfo->numChildren]);
	}

	// swap all the frames
	frameSize = (size_t)(&((mdxaFrame_t*)0)->bones[mdxa->numBones]);
	for (i = 0; i < mdxa->numFrames; i++)
	{
		pIndex = (mdxaFrame_t*)((byte*)mdxa + mdxa->ofsFrames + i * frameSize);
		pIndex->radius = LittleFloat(pIndex->radius);
		for (j = 0; j < 3; j++)
		{
			pIndex->bounds[0][j] = LittleFloat(pIndex->bounds[0][j]);
			pIndex->bounds[1][j] = LittleFloat(pIndex->bounds[1][j]);
			pIndex->localOrigin[j] = LittleFloat(pIndex->localOrigin[j]);
		}
		for (j = 0; j < mdxa->numBones * sizeof(mdxaBone_t) / 2; j++)
		{
			((short*)pIndex->bones)[j] = LittleShort(((short*)pIndex->bones)[j]);
		}
	}
#endif
#endif
#endif
	return qtrue;
}

/*
==============
G2_VertCacheBegin / G2_VertCacheEnd

g2_fastBones for the collision transform (R_TransformEachSurface). The transformed vertices of a
surface are a pure function of the mesh, the scale and the final matrices of the bones its vertex
weights read. Every final matrix made under g2_fastBones carries a version that changes whenever
the matrix changes bitwise, so if the surface, the scale bits and the versions of all those bones
equal the ones of the stored transform, the stored vertices are exactly what the transform would
write again, and they are copied into the freshly allocated vertex space (allocation unchanged).

G2_VertCacheBegin first evaluates exactly the bones the vertex loop would evaluate (in another
order, which cannot change a pose: each bone depends only on its parent chain and its own entry).
Returns 0: transform as usual (call G2_VertCacheEnd after), 1: dest was filled, 2: reusable but
g2_fastBonesVerify is on (transform as usual, G2_VertCacheEnd compares), -1: g2_fastBones off.
==============
*/
int G2_VertCacheBegin(CBoneCache* bc, const mdxmSurface_t* surface, const float* scale, float* dest)
{
	if (!bc || !bc->mFastMode)
	{
		return -1;
	}
	const int si = surface->thisSurfaceIndex;
	if (si < 0)
	{
		return -1;
	}
	if (static_cast<int>(bc->mVertCache.size()) <= si)
	{
		bc->mVertCache.resize(si + 1);
	}
	CBoneCache::SVertCache& vc = bc->mVertCache[si];
	if (vc.surface != surface)
	{
		// bones read by the vertex weights (static mesh data), each once
		const int* piBoneReferences = reinterpret_cast<const int*>(reinterpret_cast<const byte*>(surface) + surface->ofsBoneReferences);
		const mdxmVertex_t* v = reinterpret_cast<const mdxmVertex_t*>(reinterpret_cast<const byte*>(surface) + surface->ofsVerts);
#ifdef SP_GAME
		std::vector<char> seen(bc->mNumBones, 0);
#else
		std::vector<char> seen(bc->mFinalBones.size(), 0);
#endif
		vc.bones.clear();
		for (int j = 0; j < surface->numVerts; j++, v++)
		{
			const int n = G2_GetVertWeights(v);
			for (int k = 0; k < n; k++)
			{
				const int b = piBoneReferences[G2_GetVertBoneIndex(v, k)];
				if (b >= 0 && b < static_cast<int>(seen.size()))
				{
					if (!seen[b])
					{
						seen[b] = 1;
						vc.bones.push_back(b);
					}
				}
				else
				{
					vc.bones.push_back(b); // out of range: the original reads it as well; never reused
				}
			}
		}
		vc.boneVers.assign(vc.bones.size(), 0);
		vc.surface = surface;
		vc.valid = false;
	}
	bool reusable = vc.valid && !memcmp(vc.scale, scale, sizeof vc.scale);
	for (size_t i = 0; i < vc.bones.size(); i++)
	{
		const int b = vc.bones[i];
#ifdef SP_GAME
		if (b < 0 || b >= bc->mNumBones)
		{
#else
		if (b < 0 || b >= static_cast<int>(bc->mFinalBones.size()))
		{
#endif
			reusable = false;
			continue; // left to the original loop
		}
		bc->Eval(b);
		if (bc->mFinalBones[b].outVer != vc.boneVers[i] || !bc->mFinalBones[b].outValid)
		{
			reusable = false;
		}
	}
	if (!reusable)
	{
		return 0;
	}
	if (bc->mVerify)
	{
		return 2;
	}
	memcpy(dest, vc.verts.data(), vc.verts.size() * sizeof(float));
#ifndef SP_GAME
#ifdef DEDICATED
	g2Fast.surfReused++;
#endif
#endif
	return 1;
}

void G2_VertCacheEnd(CBoneCache* bc, const mdxmSurface_t* surface, const float* scale, const float* verts, const int begin)
{
	CBoneCache::SVertCache& vc = bc->mVertCache[surface->thisSurfaceIndex];
	const size_t n = static_cast<size_t>(surface->numVerts) * 5;
#ifdef SP_GAME
	if (bc->mVerify)
	{
		g2Fast.surfMade++;
	}
#else
#ifndef DEDICATED
	if (bc->mVerify)
	{
		g2Fast.surfMade++;
	}
#else
	g2Fast.surfMade++;
#endif
#endif
	if (begin == 2)
	{
		g2Fast.surfChecks++;
		if (vc.verts.size() != n || memcmp(vc.verts.data(), verts, n * sizeof(float)))
		{
			g2Fast.surfDiffs++;
			if (g2Fast.surfDiffs <= 10)
			{
				Com_Printf("G2FAST verify DIFF: collision surface %d of %s\n", surface->thisSurfaceIndex, bc->mod ? bc->mod->name : "?");
			}
		}
	}
	vc.verts.assign(verts, verts + n);
	memcpy(vc.scale, scale, sizeof vc.scale);
	bool ok = true;
	for (size_t i = 0; i < vc.bones.size(); i++)
	{
		const int b = vc.bones[i];
#ifdef SP_GAME
		if (b < 0 || b >= bc->mNumBones || !bc->mFinalBones[b].outValid)
		{
#else
		if (b < 0 || b >= static_cast<int>(bc->mFinalBones.size()) || !bc->mFinalBones[b].outValid)
		{
#endif
			ok = false;
			break;
		}
		vc.boneVers[i] = bc->mFinalBones[b].outVer;
	}
	vc.valid = ok && n > 0;
}

/*
==============
G2_FastBonesReport

g2_fastBones counters: bones posed, poses reused, collision surfaces reused, and with
g2_fastBonesVerify the reusable results that were computed again and compared bit by bit
(differences must stay 0).
==============
*/
#ifdef SP_GAME
static const uint64_t g2FastLookupChecks = 0, g2FastLookupDiffs = 0; // no model handle cache in this renderer
void G2_FastBonesReport(const char* why)
{
	if (!g2Fast.evals && !g2Fast.checks)
	{
		Com_Printf("G2FAST %s: nothing counted (the counts are kept while g2_fastBones 1 and g2_fastBonesVerify 1)\n", why);
		return;
	}
	// while verifying nothing is reused: "reused" here counts the poses / surfaces that would have been
	const uint64_t total = g2Fast.evals;
	const uint64_t reusable = g2Fast.checks;
	const uint64_t surfs = g2Fast.surfMade;
	Com_Printf("G2FAST %s: bone poses %llu, reusable %llu (%.1f%%), verify checks %llu, differences %llu (%llu values); model lookups checked %llu, differences %llu\n",
		why, static_cast<unsigned long long>(total), static_cast<unsigned long long>(reusable), total ? 100.0 * reusable / total : 0.0,
		static_cast<unsigned long long>(g2Fast.checks), static_cast<unsigned long long>(g2Fast.diffs), static_cast<unsigned long long>(g2Fast.diffWords),
		static_cast<unsigned long long>(g2FastLookupChecks), static_cast<unsigned long long>(g2FastLookupDiffs));
	Com_Printf("G2FAST %s: collision surfaces %llu, reusable %llu (%.1f%%), verify checks %llu, differences %llu\n",
		why, static_cast<unsigned long long>(surfs), static_cast<unsigned long long>(g2Fast.surfChecks.load()),
		surfs ? 100.0 * g2Fast.surfChecks / surfs : 0.0,
		static_cast<unsigned long long>(g2Fast.surfChecks), static_cast<unsigned long long>(g2Fast.surfDiffs));
}

void G2_FastBonesReport_f(void)
{
	G2_FastBonesReport("g2fastreport");
}
#else
extern uint64_t g2FastLookupChecks, g2FastLookupDiffs;
#ifndef DEDICATED
void G2_FastBonesReport(const char* why)
{
	if (!g2Fast.evals && !g2Fast.checks)
	{
		Com_Printf("G2FAST %s: nothing counted (the counts are kept while g2_fastBones 1 and g2_fastBonesVerify 1)\n", why);
		return;
	}
	// while verifying nothing is reused: "reused" here counts the poses / surfaces that would have been
	const uint64_t total = g2Fast.evals;
	const uint64_t reusable = g2Fast.checks;
	const uint64_t surfs = g2Fast.surfMade;
	Com_Printf("G2FAST %s: bone poses %llu, reusable %llu (%.1f%%), verify checks %llu, differences %llu (%llu values); model lookups checked %llu, differences %llu\n",
		why, static_cast<unsigned long long>(total), static_cast<unsigned long long>(reusable), total ? 100.0 * reusable / total : 0.0,
		static_cast<unsigned long long>(g2Fast.checks), static_cast<unsigned long long>(g2Fast.diffs), static_cast<unsigned long long>(g2Fast.diffWords),
		static_cast<unsigned long long>(g2FastLookupChecks), static_cast<unsigned long long>(g2FastLookupDiffs));
	Com_Printf("G2FAST %s: collision surfaces %llu, reusable %llu (%.1f%%), verify checks %llu, differences %llu\n",
		why, static_cast<unsigned long long>(surfs), static_cast<unsigned long long>(g2Fast.surfChecks.load()),
		surfs ? 100.0 * g2Fast.surfChecks / surfs : 0.0,
		static_cast<unsigned long long>(g2Fast.surfChecks), static_cast<unsigned long long>(g2Fast.surfDiffs));
}

void G2_FastBonesReport_f(void)
{
	G2_FastBonesReport("g2fastreport");
}
#else
void G2_FastBonesReport(const char* why)
{
	if (!g2Fast.evals && !g2Fast.reused)
	{
		return;
	}
	const uint64_t total = g2Fast.evals + g2Fast.reused;
	const uint64_t surfs = g2Fast.surfMade + g2Fast.surfReused;
	Com_Printf("G2FAST %s: bone poses %llu, reused %llu (%.1f%%), verify checks %llu, differences %llu (%llu values); model lookups checked %llu, differences %llu\n",
		why, static_cast<unsigned long long>(total), static_cast<unsigned long long>(g2Fast.reused), total ? 100.0 * g2Fast.reused / total : 0.0,
		static_cast<unsigned long long>(g2Fast.checks), static_cast<unsigned long long>(g2Fast.diffs), static_cast<unsigned long long>(g2Fast.diffWords),
		static_cast<unsigned long long>(g2FastLookupChecks), static_cast<unsigned long long>(g2FastLookupDiffs));
	Com_Printf("G2FAST %s: collision surfaces %llu, reused %llu (%.1f%%), verify checks %llu, differences %llu\n",
		why, static_cast<unsigned long long>(surfs), static_cast<unsigned long long>(g2Fast.surfReused),
		surfs ? 100.0 * g2Fast.surfReused / surfs : 0.0,
		static_cast<unsigned long long>(g2Fast.surfChecks), static_cast<unsigned long long>(g2Fast.surfDiffs));
}
#endif
#endif
