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

#include "client/client.h"	//FIXME!! EVIL - just include the definitions needed
#include "tr_local.h"
#include "qcommon/matcomp.h"
#include "qcommon/qcommon.h"
#include "ghoul2/G2.h"
#include "ghoul2/g2_local.h"
#ifdef _G2_GORE
#include "ghoul2/G2_gore.h"
#endif

#include "qcommon/disablewarnings.h"
#include <cstddef>
#include <cstdint>

#define	LL(x) x=LittleLong(x)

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
extern cvar_t* r_Ghoul2UnSqashAfterSmooth;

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

constexpr static mdxaBone_t identityMatrix =
{
	{
		{ 0.0f, -1.0f, 0.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f, 0.0f }
	}
};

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
	//rww - RAGDOLL_BEGIN
	int touchRender;
	//rww - RAGDOLL_END
	mdxaBone_t boneMatrix; //final matrix
	int parent; // only set once

	// g2_fastBones (see above)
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

// counters of the fast path, printed by G2_FastBonesReport
static struct
{
	uint64_t evals;			// bones posed (original code) while g2_fastBones was on
	uint64_t reused;		// bones whose stored pose was reused
	uint64_t checks;		// g2_fastBonesVerify: reusable poses that were computed again and compared
	uint64_t diffs;			// ... of which differed (must stay 0)
	uint64_t diffWords;		// floats / fields that differed
	uint64_t surfMade;		// collision surfaces transformed while g2_fastBones was on
	uint64_t surfReused;	// collision surfaces copied from the last identical transform
	uint64_t surfChecks;	// g2_fastBonesVerify: reusable surfaces transformed again and compared
	uint64_t surfDiffs;		// ... of which differed (must stay 0)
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

void G2_TransformBone(int index, CBoneCache& cb);
void G2_TransformBoneIndex(int index, CBoneCache& cb, int boneListIndex);

class CBoneCache
{
	static void SetRenderMatrix(CTransformBone* bone)
	{}

	void EvalLow(const int index)
	{
		assert(index >= 0 && index < static_cast<int>(mBones.size()));
		if (mFinalBones[index].touch != mCurrentTouch)
		{
			// need to evaluate the bone
			assert(
				mFinalBones[index].parent >= 0 && mFinalBones[index].parent < static_cast<int>(mFinalBones.size()) ||
				index == 0 && mFinalBones[index].parent == -1);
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
			g2Fast.reused++;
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
		g2Fast.evals++;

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
				if (g2Fast.diffs <= 10)
				{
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
		for (auto& fb : mFinalBones)
		{
			fb.keyValid = false;
			fb.outValid = false;
		}
		for (auto& vc : mVertCache)
		{
			vc.valid = false;
		}
	}

	//rww - RAGDOLL_BEGIN
	void SmoothLow(int index)
	{
		if (mSmoothBones[index].touch == mLastTouch)
		{
			float* oldM = &mSmoothBones[index].boneMatrix.matrix[0][0];
			float* newM = &mFinalBones[index].boneMatrix.matrix[0][0];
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

			for (int i = 0; i < 12; i++, oldM++, newM++)
			{
				*oldM = mSmoothFactor * (*oldM - *newM) + *newM;
			}
		}
		else
		{
			memcpy(&mSmoothBones[index].boneMatrix, &mFinalBones[index].boneMatrix, sizeof(mdxaBone_t));
		}
		const mdxaSkelOffsets_t* offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)header + sizeof(mdxaHeader_t));
		const auto skel = reinterpret_cast<mdxaSkel_t*>((byte*)header + sizeof(mdxaHeader_t) + offsets->offsets[index]);
		mdxaBone_t tempMatrix;
		Multiply_3x4Matrix(&tempMatrix, &mSmoothBones[index].boneMatrix, &skel->BasePoseMat);
		const float maxl = VectorLength(&skel->BasePoseMat.matrix[0][0]);
		VectorNormalize(&tempMatrix.matrix[0][0]);
		VectorNormalize(&tempMatrix.matrix[1][0]);
		VectorNormalize(&tempMatrix.matrix[2][0]);

		VectorScale(&tempMatrix.matrix[0][0], maxl, &tempMatrix.matrix[0][0]);
		VectorScale(&tempMatrix.matrix[1][0], maxl, &tempMatrix.matrix[1][0]);
		VectorScale(&tempMatrix.matrix[2][0], maxl, &tempMatrix.matrix[2][0]);
		Multiply_3x4Matrix(&mSmoothBones[index].boneMatrix, &tempMatrix, &skel->BasePoseMatInv);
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
	std::vector<SBoneCalc> mBones;
	std::vector<CTransformBone> mFinalBones;

	std::vector<CTransformBone> mSmoothBones; // for render smoothing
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

		const int numBones = header->numBones;
		mBones.resize(numBones);
		mFinalBones.resize(numBones);
		mSmoothBones.resize(numBones);
		const mdxaSkelOffsets_t* offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)header + sizeof(mdxaHeader_t));

		for (int i = 0; i < numBones; i++)
		{
			const mdxaSkel_t* skel = reinterpret_cast<mdxaSkel_t*>((byte*)header + sizeof(mdxaHeader_t) + offsets->offsets[i]);
			//mSkels[i]=skel;
			//ditto
			mFinalBones[i].parent = skel->parent;
		}
		mCurrentTouch = 3;
		//rww - RAGDOLL_BEGIN
		mLastTouch = 2;
		mLastLastTouch = 1;
		//rww - RAGDOLL_END
	}

	SBoneCalc& Root()
	{
		assert(mBones.size());
		return mBones[0];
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
		if (mFinalBones[index].touch != mCurrentTouch)
		{
			EvalLow(index);
		}
		return mFinalBones[index].boneMatrix;
	}

	//rww - RAGDOLL_BEGIN
	const mdxaBone_t& EvalRender(const int index)
	{
		assert(index >= 0 && index < static_cast<int>(mBones.size()));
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
		assert(index >= 0 && index < static_cast<int>(mBones.size()));
		return mFinalBones[index].touchRender == mCurrentTouchRender;
	}

	int GetParent(const int index) const
	{
		if (index == 0)
		{
			return -1;
		}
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
	const mdxaSkelOffsets_t* offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t));
	const mdxaSkel_t* skel = reinterpret_cast<mdxaSkel_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t) + offsets->offsets[boneNum]);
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

	const mdxaSkelOffsets_t* offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t));
	const auto skel = reinterpret_cast<mdxaSkel_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t) + offsets->offsets[boneNum]);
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

	const mdxaSkelOffsets_t* offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t));
	const auto skel = reinterpret_cast<mdxaSkel_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t) + offsets->offsets[boneNum]);

	return skel->name;
}

void G2_RagGetBoneBasePoseMatrixLow(const CGhoul2Info& ghoul2, const int boneNum, const mdxaBone_t& boneMatrix, mdxaBone_t& retMatrix, vec3_t scale)
{
	assert(ghoul2.mBoneCache);
	const CBoneCache& boneCache = *ghoul2.mBoneCache;
	assert(boneCache.mod);
	assert(boneNum >= 0 && boneNum < boneCache.header->numBones);

	const mdxaSkelOffsets_t* offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)boneCache.header + sizeof(
		mdxaHeader_t));
	const auto skel = reinterpret_cast<mdxaSkel_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t) + offsets->offsets[
		boneNum]);
	Multiply_3x4Matrix(&retMatrix, &boneMatrix, &skel->BasePoseMat);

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
		retMatrix.matrix[2][3] *= scale[2];
	}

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

	const mdxaSkelOffsets_t* offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t));
	const auto skel = reinterpret_cast<mdxaSkel_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t) + offsets->offsets[boneNum]);
	Multiply_3x4Matrix(&bolt, const_cast<mdxaBone_t*>(&boneCache.Eval(boneNum)), &skel->BasePoseMat); // DEST FIRST ARG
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
			assert(!Q_isnan(retMatrix.matrix[i][j]));
		}
	}
#endif// _DEBUG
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

//rww - RAGDOLL_END

class CRenderSurface
{
public:
	int surfaceNum;
	surfaceInfo_v& rootSList;
	shader_t* cust_shader;
	int fogNum;
	qboolean personalModel;
	CBoneCache* boneCache;
	int renderfx;
	skin_t* skin;
	model_t* currentModel;
	int lod;
	boltInfo_v& boltList;
#ifdef _G2_GORE
	shader_t* gore_shader;
	CGoreSet* gore_set;
#endif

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

/*

All bones should be an identity orientation to display the mesh exactly
as it is specified.

For all other frames, the bones represent the transformation from the
orientation of the bone in the base frame to the orientation in this
frame.

*/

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
		Com_Printf("Debug: G2_GetBonePoolIndex - pMDXAHeader was NULL\n");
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
		Com_Printf("Debug: G2_GetBonePoolIndex - iFrame %d out of range (0..%d). Clamping.\n", iFrame, pMDXAHeader->numFrames - 1);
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
		Com_Printf("Debug: G2_GetBonePoolIndex - iBone %d out of range (0..%d). Clamping.\n", iBone, pMDXAHeader->numBones - 1);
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
static void UnCompressBone(float mat[3][4], const int iBoneIndex, const mdxaHeader_t* pMDXAHeader, const int iFrame)
{
	const mdxaCompQuatBone_t* pCompBonePool = reinterpret_cast<mdxaCompQuatBone_t*>((byte*)pMDXAHeader + pMDXAHeader->ofsCompBonePool);
	MC_UnCompressQuat(mat, pCompBonePool[G2_GetBonePoolIndex(pMDXAHeader, iFrame, iBoneIndex)].Comp);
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

#ifdef _RAG_PRINT_TEST
void G2_RagPrintMatrix(mdxaBone_t* mat);
#endif
//basically construct a seperate skeleton with full hierarchy to store a matrix
//off which will give us the desired settling position given the frame in the skeleton
//that should be used -rww
int G2_Add_Bone(const model_t* mod, boneInfo_v& blist, const char* boneName);
int G2_Find_Bone(const model_t* mod, const boneInfo_v& blist, const char* boneName);

void G2_RagGetAnimMatrix(CGhoul2Info& ghoul2, const int boneNum, mdxaBone_t& matrix, const int frame)
{
	mdxaBone_t animMatrix{};
	mdxaSkel_t* skel = nullptr;
	mdxaSkelOffsets_t* offsets = nullptr;
	int parent = 0;
	int bListIndex = 0;
#ifdef _RAG_PRINT_TEST
	bool actuallySet = false;
#endif

	assert(ghoul2.mBoneCache);
	assert(ghoul2.animModel);

	offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)ghoul2.mBoneCache->header + sizeof(mdxaHeader_t));
	skel = reinterpret_cast<mdxaSkel_t*>((byte*)ghoul2.mBoneCache->header + sizeof(mdxaHeader_t) + offsets->offsets[boneNum]);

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
			Com_Printf("Attempting to add %s\n", skel->name);
#endif
			bListIndex = G2_Add_Bone(ghoul2.animModel, ghoul2.mBlist, skel->name);
		}
	}

	assert(bListIndex != -1);

	boneInfo_t& bone = ghoul2.mBlist[bListIndex];

	if (bone.hasAnimFrameMatrix == frame)
	{
		//already calculated so just grab it
		matrix = bone.animFrameMatrix;
		return;
	}

	//get the base matrix for the specified frame
	UnCompressBone(animMatrix.matrix, boneNum, ghoul2.mBoneCache->header, frame);

	parent = skel->parent;
	if (boneNum > 0 && parent > -1)
	{
		int parentBlistIndex = 0;
		//recursively call to assure all parent matrices are set up
		G2_RagGetAnimMatrix(ghoul2, parent, matrix, frame);

		//assign the new skel ptr for our parent
		auto pskel = reinterpret_cast<mdxaSkel_t*>((byte*)ghoul2.mBoneCache->header + sizeof(mdxaHeader_t) + offsets->offsets[
			parent]);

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

		boneInfo_t& pbone = ghoul2.mBlist[parentBlistIndex];

		assert(pbone.hasAnimFrameMatrix == frame); //this should have been calc'd in the recursive call

		Multiply_3x4Matrix(&bone.animFrameMatrix, &pbone.animFrameMatrix, &animMatrix);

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
		Multiply_3x4Matrix(&bone.animFrameMatrix, &ghoul2.mBoneCache->rootMatrix, &animMatrix);
#ifdef _RAG_PRINT_TEST
		if (bListIndex != -1)
		{
			actuallySet = true;
		}
		else
		{
			Com_Printf("BAD LIST INDEX: %s\n", skel->name);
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
		Com_Printf("SET FAILURE\n");
		G2_RagPrintMatrix(&bone.animFrameMatrix);
	}
#endif

	matrix = bone.animFrameMatrix;
}

void G2_TransformBone(const int index, CBoneCache& cb)
{
	// should this bone be overridden by a bone in the bone list?
	G2_TransformBoneIndex(index, cb, G2_Find_Bone_In_List(*cb.rootBoneList, index));
}

// G2_TransformBone with the bone-list lookup done by the caller (g2_fastBones). The scratch
// matrices and loop variables used to be function statics; as locals they give the same results.
void G2_TransformBoneIndex(const int index, CBoneCache& cb, const int boneListIndex)
{
	SBoneCalc& TB = cb.mBones[index];
	mdxaBone_t tbone[6]{}; // zeroed like the renderers' copies (was static, C6001)
	// 	mdxaFrame_t		*aFrame=0;
	//	mdxaFrame_t		*bFrame=0;
	//	mdxaFrame_t		*aoldFrame=0;
	//	mdxaFrame_t		*boldFrame=0;
	mdxaSkel_t* skel;
	mdxaSkelOffsets_t* offsets;
	boneInfo_v& boneList = *cb.rootBoneList;
	int j;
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
				TB.blendFrame = boneList[boneListIndex].blendFrame;
				TB.blendOldFrame = boneList[boneListIndex].blendLerpFrame;
				TB.blendLerp = blendTime / boneList[boneListIndex].blendTime;
				TB.blendMode = true;
			}
			else
			{
				TB.blendMode = false;
			}
		}
		else if (/*r_Ghoul2NoBlend->integer||*/boneList[boneListIndex].flags & (BONE_ANIM_OVERRIDE_LOOP |
			BONE_ANIM_OVERRIDE))
			// turn off blending if we are just doing a straing animation override
		{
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
		OutputDebugString(mess);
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
	offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)cb.header + sizeof(mdxaHeader_t));
	skel = reinterpret_cast<mdxaSkel_t*>((byte*)cb.header + sizeof(mdxaHeader_t) + offsets->offsets[index]);
	//	skel = BC.mSkels[child];
	//rww - removed mSkels

	const int parent = cb.mFinalBones[index].parent;
	assert(parent == -1 && index == 0 || parent >= 0 && parent < static_cast<int>(cb.mBones.size()));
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
			mdxaBone_t toMatrix =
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
	const mdxaSkelOffsets_t* offsets = reinterpret_cast<mdxaSkelOffsets_t*>(reinterpret_cast<byte*>(header) + sizeof(mdxaHeader_t));

	for (auto& i : boltList)
	{
		if (i.boneNumber != -1)
		{
			// figure out where the bone hirearchy info is
			const auto skel = reinterpret_cast<mdxaSkel_t*>(reinterpret_cast<byte*>(header) + sizeof(mdxaHeader_t) + offsets->offsets[i.boneNumber]);
			Multiply_3x4Matrix(&i.position, &bonePtr[i.boneNumber].second, &skel->BasePoseMat);
		}
	}
}

//rww - RAGDOLL_BEGIN
#define		GHOUL2_RAG_STARTED						0x0010
//rww - RAGDOLL_END
//rwwFIXMEFIXME: Move this into the stupid header or something.

static void G2_TransformGhoulBones(boneInfo_v& rootBoneList, const mdxaBone_t& rootMatrix, CGhoul2Info& ghoul2, const int time, const bool smooth = true)
{
#ifdef G2_PERFORMANCE_ANALYSIS
	G2PerformanceTimer_G2_TransformGhoulBones.Start();
	G2PerformanceCounter_G2_TransformGhoulBones++;
#endif

	const model_t* currentModel = const_cast<model_t*>(ghoul2.currentModel);
	const mdxaHeader_t* aHeader = const_cast<mdxaHeader_t*>(ghoul2.aHeader);

	assert(ghoul2.aHeader);
	assert(ghoul2.currentModel);
	assert(ghoul2.currentModel->mdxm);
	if (!aHeader->numBones)
	{
		assert(0); // this would be strange
		return;
	}
	if (!ghoul2.mBoneCache)
	{
		ghoul2.mBoneCache = new CBoneCache(currentModel, aHeader);

#ifdef _FULL_G2_LEAK_CHECKING
		g_Ghoul2Allocations += sizeof(*ghoul2.mBoneCache);
#endif
	}
	ghoul2.mBoneCache->mod = currentModel;
	ghoul2.mBoneCache->header = aHeader;
	assert(static_cast<int>(ghoul2.mBoneCache->mBones.size()) == aHeader->numBones);

	ghoul2.mBoneCache->mSmoothingActive = false;
	ghoul2.mBoneCache->mUnsquash = false;

	// master smoothing control
	if (HackadelicOnClient && smooth && !ri.Cvar_VariableIntegerValue("dedicated"))
	{
		ghoul2.mBoneCache->mLastTouch = ghoul2.mBoneCache->mLastLastTouch;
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

			//			ghoul2.mBoneCache->mSmoothFactor=(val + 1.0f-pow(1.0f-val,50.0f/dif))/2.0f;  // meaningless formula
			ghoul2.mBoneCache->mSmoothFactor = val; // meaningless formula
			ghoul2.mBoneCache->mSmoothingActive = true;

			if (r_Ghoul2UnSqashAfterSmooth->integer)
			{
				ghoul2.mBoneCache->mUnsquash = true;
			}
		}
	}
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
			if (!bc.mKeysUsable || bc.mKeyHeader != aHeader || bc.mKeyMod != currentModel)
			{
				bc.InvalidateKeys();
				bc.mKeysUsable = true;
				bc.mKeyHeader = aHeader;
				bc.mKeyMod = currentModel;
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

	ghoul2.mBoneCache->frameSize = 0;
	// can be deleted in new G2 format	//(size_t)( &((mdxaFrame_t *)0)->boneIndexes[ ghoul2.aHeader->numBones ] );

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

#ifdef G2_PERFORMANCE_ANALYSIS
	G2Time_G2_TransformGhoulBones += G2PerformanceTimer_G2_TransformGhoulBones.End();
#endif
}

#define MDX_TAG_ORIGIN 2

//======================================================================
//
// Surface Manipulation code

// We've come across a surface that's designated as a bolt surface, process it and put it in the appropriate bolt place
static void G2_ProcessSurfaceBolt(const mdxaBone_v& bonePtr, mdxmSurface_t* surface, const int boltNum, boltInfo_v& boltList, const surfaceInfo_t* surfInfo, model_t* mod)
{
	float pTri[3][3]{};
	int k = 0;

	// now there are two types of tag surface - model ones and procedural generated types - lets decide which one we have here.
	if (surfInfo && surfInfo->offFlags == G2SURFACEFLAG_GENERATED)
	{
		const int surfNumber = surfInfo->genPolySurfaceIndex & 0x0ffff;
		const int polyNumber = surfInfo->genPolySurfaceIndex >> 16 & 0x0ffff;

		// find original surface our original poly was in.
		const auto originalSurf = static_cast<mdxmSurface_t*>(G2_FindSurface(mod, surfNumber, surfInfo->genLod));
		const mdxmTriangle_t* originalTriangleIndexes = reinterpret_cast<mdxmTriangle_t*>((byte*)originalSurf + originalSurf->
			ofsTriangles);

		// get the original polys indexes
		const int index0 = originalTriangleIndexes[polyNumber].indexes[0];
		const int index1 = originalTriangleIndexes[polyNumber].indexes[1];
		const int index2 = originalTriangleIndexes[polyNumber].indexes[2];

		// decide where the original verts are

		auto vert0 = reinterpret_cast<mdxmVertex_t*>(reinterpret_cast<byte*>(originalSurf) + originalSurf->ofsVerts);
		vert0 += index0;

		auto vert1 = reinterpret_cast<mdxmVertex_t*>(reinterpret_cast<byte*>(originalSurf) + originalSurf->ofsVerts);
		vert1 += index1;

		auto vert2 = reinterpret_cast<mdxmVertex_t*>(reinterpret_cast<byte*>(originalSurf) + originalSurf->ofsVerts);
		vert2 += index2;

		// clear out the triangle verts to be
		VectorClear(pTri[0]);
		VectorClear(pTri[1]);
		VectorClear(pTri[2]);

		//		mdxmWeight_t	*w;

		const int* piBoneRefs = reinterpret_cast<int*>(reinterpret_cast<byte*>(originalSurf) + originalSurf->ofsBoneReferences);

		// now go and transform just the points we need from the surface that was hit originally
		//		w = vert0->weights;
		float fTotalWeight = 0.0f;
		int iNumWeights = G2_GetVertWeights(vert0);
		for (k = 0; k < iNumWeights; k++)
		{
			const int iBoneIndex = G2_GetVertBoneIndex(vert0, k);
			const float fBoneWeight = G2_GetVertBoneWeight(vert0, k, fTotalWeight, iNumWeights);

			pTri[0][0] += fBoneWeight * (DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[0], vert0->vertCoords)
				+ bonePtr[piBoneRefs[iBoneIndex]].second.matrix[0][3]);
			pTri[0][1] += fBoneWeight * (DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[1], vert0->vertCoords)
				+ bonePtr[piBoneRefs[iBoneIndex]].second.matrix[1][3]);
			pTri[0][2] += fBoneWeight * (DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[2], vert0->vertCoords)
				+ bonePtr[piBoneRefs[iBoneIndex]].second.matrix[2][3]);
		}
		//		w = vert1->weights;
		fTotalWeight = 0.0f;
		iNumWeights = G2_GetVertWeights(vert1);
		for (k = 0; k < iNumWeights; k++)
		{
			const int iBoneIndex = G2_GetVertBoneIndex(vert1, k);
			const float fBoneWeight = G2_GetVertBoneWeight(vert1, k, fTotalWeight, iNumWeights);

			pTri[1][0] += fBoneWeight * (DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[0], vert1->vertCoords)
				+ bonePtr[piBoneRefs[iBoneIndex]].second.matrix[0][3]);
			pTri[1][1] += fBoneWeight * (DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[1], vert1->vertCoords)
				+ bonePtr[piBoneRefs[iBoneIndex]].second.matrix[1][3]);
			pTri[1][2] += fBoneWeight * (DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[2], vert1->vertCoords)
				+ bonePtr[piBoneRefs[iBoneIndex]].second.matrix[2][3]);
		}
		//		w = vert2->weights;
		fTotalWeight = 0.0f;
		iNumWeights = G2_GetVertWeights(vert2);
		for (k = 0; k < iNumWeights; k++)
		{
			const int iBoneIndex = G2_GetVertBoneIndex(vert2, k);
			const float fBoneWeight = G2_GetVertBoneWeight(vert2, k, fTotalWeight, iNumWeights);

			pTri[2][0] += fBoneWeight * (DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[0], vert2->vertCoords)
				+ bonePtr[piBoneRefs[iBoneIndex]].second.matrix[0][3]);
			pTri[2][1] += fBoneWeight * (DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[1], vert2->vertCoords)
				+ bonePtr[piBoneRefs[iBoneIndex]].second.matrix[1][3]);
			pTri[2][2] += fBoneWeight * (DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[2], vert2->vertCoords)
				+ bonePtr[piBoneRefs[iBoneIndex]].second.matrix[2][3]);
		}

		vec3_t normal;
		vec3_t up{};
		vec3_t right;
		vec3_t vec0, vec1;
		// work out baryCentricK
		const float baryCentricK = 1.0 - (surfInfo->genBarycentricI + surfInfo->genBarycentricJ);

		// now we have the model transformed into model space, now generate an origin.
		boltList[boltNum].position.matrix[0][3] = pTri[0][0] * surfInfo->genBarycentricI + pTri[1][0] * surfInfo->
			genBarycentricJ + pTri[2][0] * baryCentricK;
		boltList[boltNum].position.matrix[1][3] = pTri[0][1] * surfInfo->genBarycentricI + pTri[1][1] * surfInfo->
			genBarycentricJ + pTri[2][1] * baryCentricK;
		boltList[boltNum].position.matrix[2][3] = pTri[0][2] * surfInfo->genBarycentricI + pTri[1][2] * surfInfo->
			genBarycentricJ + pTri[2][2] * baryCentricK;

		// generate a normal to this new triangle
		VectorSubtract(pTri[0], pTri[1], vec0);
		VectorSubtract(pTri[2], pTri[1], vec1);

		CrossProduct(vec0, vec1, normal);
		VectorNormalize(normal);

		// forward vector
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
		const int* piBoneRefs = reinterpret_cast<int*>(reinterpret_cast<byte*>(surface) + surface->ofsBoneReferences);

		// whip through and actually transform each vertex
		auto v = reinterpret_cast<mdxmVertex_t*>(reinterpret_cast<byte*>(surface) + surface->ofsVerts);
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

				//bone = bonePtr + piBoneRefs[w->boneIndex];
				pTri[j][0] += fBoneWeight * (DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[0], v->vertCoords)
					+ bonePtr[piBoneRefs[iBoneIndex]].second.matrix[0][3]);
				pTri[j][1] += fBoneWeight * (DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[1], v->vertCoords)
					+ bonePtr[piBoneRefs[iBoneIndex]].second.matrix[1][3]);
				pTri[j][2] += fBoneWeight * (DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[2], v->vertCoords)
					+ bonePtr[piBoneRefs[iBoneIndex]].second.matrix[2][3]);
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

// Go through the model and deal with just the surfaces that are tagged as bolt on points - this is for the server side skeleton construction
static void ProcessModelBoltSurfaces(const int surfaceNum, surfaceInfo_v& rootSList, mdxaBone_v& bonePtr, model_t* currentModel, const int lod, boltInfo_v& boltList)
{
#ifdef G2_PERFORMANCE_ANALYSIS
	G2PerformanceTimer_ProcessModelBoltSurfaces.Start();
#endif

	// back track and get the surfinfo struct for this surface
	const auto surface = static_cast<mdxmSurface_t*>(G2_FindSurface(currentModel, surfaceNum, 0));
	const auto surfIndexes = reinterpret_cast<mdxmHierarchyOffsets_t*>(reinterpret_cast<byte*>(currentModel->mdxm) + sizeof(mdxmHeader_t));
	const mdxmSurfHierarchy_t* surfInfo = reinterpret_cast<mdxmSurfHierarchy_t*>((byte*)surfIndexes + surfIndexes->offsets[surface->
		thisSurfaceIndex]);

	// see if we have an override surface in the surface list
	surfaceInfo_t* surfOverride = G2_FindOverrideSurface(surfaceNum, rootSList);

	// really, we should use the default flags for this surface unless it's been overriden
	int offFlags = surfInfo->flags;

	// set the off flags if we have some
	if (surfOverride)
	{
		offFlags = surfOverride->offFlags;
	}

	// is this surface considered a bolt surface?
	if (surfInfo->flags & G2SURFACEFLAG_ISBOLT)
	{
		// well alrighty then. Lets see if there is a bolt that is attempting to use it
		const int boltNum = G2_Find_Bolt_surfaceNum(boltList, surfaceNum, 0);
		// yes - ok, processing time.
		if (boltNum != -1)
		{
			G2_ProcessSurfaceBolt(bonePtr, surface, boltNum, boltList, surfOverride, currentModel);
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
	const mdxmHierarchyOffsets_t* surfIndexes = reinterpret_cast<mdxmHierarchyOffsets_t*>((byte*)CBL.currentModel->mdxm + sizeof(
		mdxmHeader_t));
	const mdxmSurfHierarchy_t* surfInfo = reinterpret_cast<mdxmSurfHierarchy_t*>((byte*)surfIndexes + surfIndexes->offsets[surface->
		thisSurfaceIndex]);
	const model_t* mod_a = R_GetModelByHandle(CBL.currentModel->mdxm->animIndex);
	const mdxaSkelOffsets_t* offsets = reinterpret_cast<mdxaSkelOffsets_t*>(reinterpret_cast<byte*>(mod_a->mdxa) + sizeof(mdxaHeader_t));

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
		const int* bonesReferenced = reinterpret_cast<int*>((byte*)surface + surface->ofsBoneReferences);
		// now whip through the bones this surface uses
		for (i = 0; i < surface->numBoneReferences; i++)
		{
			const int iBoneIndex = bonesReferenced[i];
			CBL.boneUsedList[iBoneIndex] = 1;

			// now go and check all the descendant bones attached to this bone and see if any have the always flag on them. If so, activate them
			const mdxaSkel_t* skel = reinterpret_cast<mdxaSkel_t*>((byte*)mod_a->mdxa + sizeof(mdxaHeader_t) + offsets->offsets[
				iBoneIndex]);

			// for every child bone...
			for (int j = 0; j < skel->numChildren; j++)
			{
				// get the skel data struct for each child bone of the referenced bone
				const mdxaSkel_t* childSkel = reinterpret_cast<mdxaSkel_t*>((byte*)mod_a->mdxa + sizeof(mdxaHeader_t) + offsets->offsets
					[skel->
					children[j]]);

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
				skel = reinterpret_cast<mdxaSkel_t*>(reinterpret_cast<byte*>(mod_a->mdxa) + sizeof(mdxaHeader_t) + offsets->offsets[iParentBone]);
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
		if (ghoul2[i].mModelindex == -1)
		{
			continue;
		}

		if (!ghoul2[i].mValid)
		{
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
			if (ghoul2[i].mModelindex == -1)
			{
				continue;
			}

			if (!ghoul2[i].mValid)
			{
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

static void* G2_FindSurface_BC(const model_s* mod, const int index, const int lod)
{
	assert(mod);
	assert(mod->mdxm);

	// point at first lod list
	auto current = reinterpret_cast<byte*>(reinterpret_cast<intptr_t>(mod->mdxm) + mod->mdxm->ofsLODs);

	//walk the lods
	assert(lod >= 0 && lod < mod->mdxm->numLODs);
	for (int i = 0; i < lod; i++)
	{
		const mdxmLOD_t* lodData = reinterpret_cast<mdxmLOD_t*>(current);
		current += lodData->ofsEnd;
	}

	// avoid the lod pointer data structure
	current += sizeof(mdxmLOD_t);

	const mdxmLODSurfOffset_t* indexes = reinterpret_cast<mdxmLODSurfOffset_t*>(current);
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
		const mdxmTriangle_t* originalTriangleIndexes = reinterpret_cast<mdxmTriangle_t*>((byte*)originalSurf + originalSurf->
			ofsTriangles);

		// get the original polys indexes
		const int index0 = originalTriangleIndexes[polyNumber].indexes[0];
		const int index1 = originalTriangleIndexes[polyNumber].indexes[1];
		const int index2 = originalTriangleIndexes[polyNumber].indexes[2];

		// decide where the original verts are
		auto vert0 = reinterpret_cast<mdxmVertex_t*>(reinterpret_cast<byte*>(originalSurf) + originalSurf->ofsVerts);
		vert0 += index0;

		auto vert1 = reinterpret_cast<mdxmVertex_t*>(reinterpret_cast<byte*>(originalSurf) + originalSurf->ofsVerts);
		vert1 += index1;

		auto vert2 = reinterpret_cast<mdxmVertex_t*>(reinterpret_cast<byte*>(originalSurf) + originalSurf->ofsVerts);
		vert2 += index2;

		// clear out the triangle verts to be
		VectorClear(pTri[0]);
		VectorClear(pTri[1]);
		VectorClear(pTri[2]);
		auto piBoneReferences = reinterpret_cast<int*>(reinterpret_cast<byte*>(originalSurf) + originalSurf->ofsBoneReferences);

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
		auto v = reinterpret_cast<mdxmVertex_t*>((byte*)surface + surface->ofsVerts);
		auto piBoneReferences = reinterpret_cast<int*>((byte*)surface + surface->ofsBoneReferences);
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

	if (boltList.size() < 1)
	{
		retMatrix = identityMatrix;
		return;
	}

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
		const mdxaSkelOffsets_t* offsets = reinterpret_cast<mdxaSkelOffsets_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t));
		const auto skel = reinterpret_cast<mdxaSkel_t*>((byte*)boneCache.header + sizeof(mdxaHeader_t) + offsets->offsets[boltList[
			boltNum]
			.boneNumber]);
		Multiply_3x4Matrix(&retMatrix, const_cast<mdxaBone_t*>(&boneCache.EvalUnsmooth(boltList[boltNum].boneNumber)),
			&skel->BasePoseMat);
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
		G2_ProcessSurfaceBolt2(boneCache, surface, boltNum, boltList, surfInfo, boneCache.mod, retMatrix);
	}
	else
	{
		// we have a bolt without a bone or surface, not a huge problem but we ought to at least clear the bolt matrix
		retMatrix = identityMatrix;
	}
}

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
				//				Inverse_Matrix(&bolt, &tempMatrix);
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

#ifdef _G2_LISTEN_SERVER_OPT
qboolean G2API_OverrideServerWithClientData(CGhoul2Info_v& ghoul2, int modelIndex);
#endif

bool G2_NeedsRecalc(CGhoul2Info* ghlInfo, const int frameNum)
{
	G2_SetupModelPointers(ghlInfo);
	// not sure if I still need this test, probably
	if (ghlInfo->mSkelFrameNum != frameNum ||
		!ghlInfo->mBoneCache ||
		ghlInfo->mBoneCache->mod != ghlInfo->currentModel)
	{
#ifdef _G2_LISTEN_SERVER_OPT
		if (ghlInfo->entityNum != ENTITYNUM_NONE &&
			G2API_OverrideServerWithClientData(ghlInfo, 0))
		{ //if we can manage this, then we don't have to reconstruct
			return false;
		}
#endif
		ghlInfo->mSkelFrameNum = frameNum;
		return true;
	}
	return false;
}

/*
==============
G2_ConstructGhoulSkeleton - builds a complete skeleton for all ghoul models in a CGhoul2Info_v class	- using LOD 0
==============
*/
void G2_ConstructGhoulSkeleton(CGhoul2Info_v& ghoul2, const int frameNum, const bool checkForNewOrigin, const vec3_t scale)
{
#ifdef G2_PERFORMANCE_ANALYSIS
	G2PerformanceTimer_G2_ConstructGhoulSkeleton.Start();
#endif
	int modelCount = 0;
	mdxaBone_t rootMatrix;

	int modelList[256]{};
	assert(ghoul2.size() <= 255);
	modelList[255] = 548;

	if (checkForNewOrigin)
	{
		RootMatrix(ghoul2, frameNum, scale, rootMatrix);
	}
	else
	{
		rootMatrix = identityMatrix;
	}

	G2_Sort_Models(ghoul2, modelList, &modelCount);
	assert(modelList[255] == 548);

	for (int j = 0; j < modelCount; j++)
	{
		// get the sorted model to play with
		int i = modelList[j];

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
#ifdef _G2_LISTEN_SERVER_OPT
			else if (ghoul2[i].entityNum == ENTITYNUM_NONE || ghoul2[i].mSkelFrameNum != frameNum)
#else
			else
#endif
			{
				G2_TransformGhoulBones(ghoul2[i].mBlist, rootMatrix, ghoul2[i], frameNum, checkForNewOrigin);
			}
		}
	}
#ifdef G2_PERFORMANCE_ANALYSIS
	G2Time_G2_ConstructGhoulSkeleton += G2PerformanceTimer_G2_ConstructGhoulSkeleton.End();
#endif
}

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

// MD->SJE parity (2026-10-13): the animation set (GLA) a mesh loads, the one its glm names or the master (tr_model.cpp)
qhandle_t R_SJE_ChooseAnimGLA(const char* meshName, const mdxmHeader_t* mdxm, qboolean fresh, qboolean server, char* usedName,
	int usedNameSize);

qboolean R_LoadMDXM(model_t* mod, void* buffer, const char* mod_name, qboolean& bAlreadyCached)
{
	int i = 0, j = 0;
	mdxmHeader_t* pinmodel = nullptr, * mdxm = nullptr;
	mdxmLOD_t* lod = nullptr;
	mdxmSurface_t* surf = nullptr;
	int version = 0;
	int size = 0;
	mdxmSurfHierarchy_t* surfInfo = nullptr;

#if 0 //#ifndef _M_IX86
	int					k;
	int					frameSize;
	mdxmTag_t* tag;
	mdxmTriangle_t* tri;
	mdxmVertex_t* v;
	mdxmFrame_t* cframe;
	int* boneRef;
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
		Com_Printf(S_COLOR_YELLOW "R_LoadMDXM: %s has wrong version (%i should be %i)\n", mod_name, version, MDXM_VERSION);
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
		LL(mdxm->numLODs);
		LL(mdxm->ofsLODs);
		LL(mdxm->numSurfaces);
		LL(mdxm->ofsSurfHierarchy);
		LL(mdxm->ofsEnd);
	}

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
		Com_Printf(S_COLOR_YELLOW "R_LoadMDXM: missing animation file %s for mesh %s\n", mdxm->animName, mdxm->name);
		return qfalse;
	}

	mod->numLods = mdxm->numLODs - 1; //copy this up to the model for ease of use - it wil get inced after this.

	if (bAlreadyFound)
	{
		return qtrue; // All done. Stop, go no further, do not LittleLong(), do not pass Go...
	}

	bool isAnOldModelFile = false;
	if (mdxm->numBones == 72 && strstr(mdxm->animName, "_humanoid"))
	{
		isAnOldModelFile = true;
	}

	surfInfo = reinterpret_cast<mdxmSurfHierarchy_t*>(reinterpret_cast<byte*>(mdxm) + mdxm->ofsSurfHierarchy);
	for (i = 0; i < mdxm->numSurfaces; i++)
	{
		LL(surfInfo->numChildren);
		LL(surfInfo->parentIndex);

		Q_strlwr(surfInfo->name); //just in case
		if (strlen(surfInfo->name) >= 4 && strcmp(&surfInfo->name[strlen(surfInfo->name) - 4], "_off") == 0)
		{
			surfInfo->name[strlen(surfInfo->name) - 4] = 0; //remove "_off" from name
		}

		// do all the children indexs
		for (j = 0; j < surfInfo->numChildren; j++)
		{
			LL(surfInfo->childIndexes[j]);
		}
		surfInfo->shaderIndex = 0;
		RE_RegisterModels_StoreShaderRequest(mod_name, &surfInfo->shader[0], &surfInfo->shaderIndex);

		// find the next surface
		surfInfo = reinterpret_cast<mdxmSurfHierarchy_t*>((byte*)surfInfo + (size_t) & static_cast<mdxmSurfHierarchy_t*>(nullptr)->childIndexes[surfInfo->numChildren]);
	}

	// swap all the LOD's	(we need to do the middle part of this even for intel, because of shader reg and err-check)
	lod = reinterpret_cast<mdxmLOD_t*>(reinterpret_cast<byte*>(mdxm) + mdxm->ofsLODs);
	for (int l = 0; l < mdxm->numLODs; l++)
	{
		int triCount = 0;

		LL(lod->ofsEnd);
		// swap all the surfaces
		surf = reinterpret_cast<mdxmSurface_t*>(reinterpret_cast<byte*>(lod) + sizeof(mdxmLOD_t) + (mdxm->numSurfaces * sizeof(mdxmLODSurfOffset_t)));
		for (i = 0; i < mdxm->numSurfaces; i++)
		{
			LL(surf->numTriangles);
			LL(surf->ofsTriangles);
			LL(surf->numVerts);
			LL(surf->ofsVerts);
			LL(surf->ofsEnd);
			LL(surf->ofsHeader);
			LL(surf->numBoneReferences);
			LL(surf->ofsBoneReferences);

			triCount += surf->numTriangles;

			if (surf->numVerts > SHADER_MAX_VERTEXES)
			{
				Com_Error(ERR_DROP, "R_LoadMDXM: %s has more than %i verts on a surface (%i)", mod_name,
					SHADER_MAX_VERTEXES, surf->numVerts);
			}
			if (surf->numTriangles * 3 > SHADER_MAX_INDEXES)
			{
				Com_Error(ERR_DROP, "R_LoadMDXM: %s has more than %i triangles on a surface (%i)", mod_name,
					SHADER_MAX_INDEXES / 3, surf->numTriangles);
			}

			// change to surface identifier
			surf->ident = SF_MDX;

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

/*
=================
R_LoadMDXA - load a Ghoul 2 animation file
=================
*/
qboolean R_LoadMDXA(model_t* mod, void* buffer, const char* mod_name, qboolean& bAlreadyCached)
{
	mdxaHeader_t* pinmodel = nullptr, * mdxa = nullptr;
	int version = 0;
	int size = 0;
#ifdef CREATE_LIMB_HIERARCHY
	int					oSize = 0;
	byte* sizeMarker;
#endif

#if 0 //#ifndef _M_IX86
	int					j, k, i;
	int					frameSize;
	mdxaFrame_t* cframe;
	mdxaSkel_t* boneInfo;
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
		Com_Printf(S_COLOR_YELLOW "R_LoadMDXA: %s has wrong version (%i should be %i)\n", mod_name, version, MDXA_VERSION);
		return qfalse;
	}

	mod->type = MOD_MDXA;
	mod->dataSize += size;

	qboolean bAlreadyFound = qfalse;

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

	if (bAlreadyCached != bAlreadyFound)
	{
		Com_Printf(S_COLOR_YELLOW "R_LoadMDXA: cache flag mismatch for %s (caller:%d cache:%d)\n", mod_name, bAlreadyCached, bAlreadyFound);
	}

	if (!bAlreadyFound)
	{
#ifdef CREATE_LIMB_HIERARCHY
		memcpy(mdxa, buffer, oSize);
#else
		bAlreadyCached = qtrue;
		assert(mdxa == buffer);
#endif
		LL(mdxa->ident);
		LL(mdxa->version);
		LL(mdxa->numFrames);
		LL(mdxa->numBones);
		LL(mdxa->ofsFrames);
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
		Com_Printf(S_COLOR_YELLOW "R_LoadMDXA: %s has no frames\n", mod_name);
		return qfalse;
	}

	if (bAlreadyFound)
	{
		return qtrue; // All done, stop here, do not LittleLong() etc. Do not pass go...
	}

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
		cframe = (mdxaFrame_t*)((byte*)mdxa + mdxa->ofsFrames + i * frameSize);
		cframe->radius = LittleFloat(cframe->radius);
		for (j = 0; j < 3; j++)
		{
			cframe->bounds[0][j] = LittleFloat(cframe->bounds[0][j]);
			cframe->bounds[1][j] = LittleFloat(cframe->bounds[1][j]);
			cframe->localOrigin[j] = LittleFloat(cframe->localOrigin[j]);
		}
		for (j = 0; j < mdxa->numBones * sizeof(mdxaBone_t) / 2; j++)
		{
			((short*)cframe->bones)[j] = LittleShort(((short*)cframe->bones)[j]);
		}
	}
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
		std::vector<char> seen(bc->mFinalBones.size(), 0);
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
		if (b < 0 || b >= static_cast<int>(bc->mFinalBones.size()))
		{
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
	g2Fast.surfReused++;
	return 1;
}

void G2_VertCacheEnd(CBoneCache* bc, const mdxmSurface_t* surface, const float* scale, const float* verts, const int begin)
{
	CBoneCache::SVertCache& vc = bc->mVertCache[surface->thisSurfaceIndex];
	const size_t n = static_cast<size_t>(surface->numVerts) * 5;
	g2Fast.surfMade++;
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
		if (b < 0 || b >= static_cast<int>(bc->mFinalBones.size()) || !bc->mFinalBones[b].outValid)
		{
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
extern uint64_t g2FastLookupChecks, g2FastLookupDiffs;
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