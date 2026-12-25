#ifdef REND2_RENDMD
#include <string>
#endif /* REND2_RENDMD */
#include "client/client.h"	//FIXME!! EVIL - just include the definitions needed
#include "q_profile.h"
#include "tr_local.h"
#include "qcommon/matcomp.h"
#include "qcommon/qcommon.h"
#include "ghoul2/G2.h"
#ifndef REND2_SP
#include "ghoul2/g2_local.h"
#endif // !REND2_SP
#ifdef _G2_GORE
#include "G2_gore_r2.h"
#endif

#ifdef _MSC_VER
#pragma warning (disable: 4512)	//default assignment operator could not be gened
#endif
#ifndef REND2_SP
#include "qcommon/disablewarnings.h"
#endif // !REND2_SP
#include "tr_cache.h"
#ifdef REND2_RENDMD
#include "tr_aaa.h"
#endif /* REND2_RENDMD */
#include "tr_weather.h"	// mesh cloth: weather wind (MC_WeatherWind)

#include "rd-vanilla/tr_meshcloth.h"
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <functional>
#include "q_jobs.h"
#include <cstddef>
#include <atomic>
#include <cstdint>
#include <memory>
#include <vector>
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
#include <float.h>
#endif

//rww - RAGDOLL_END

#ifdef REND2_SP
extern cvar_t* sv_mapname;
#endif

// Ghoul2 surfaces queued for drawing this frame (reset by RB_SwapBuffers). Every view adds its own -
// the main view, each sun shadow cascade and all six shadow faces of every dynamic light - so a big
// battle needs far more than the old fixed 4096. When those ran out the heap wrapped round to 0 and
// overwrote surfaces still queued for this frame, so models were drawn with other surfaces' meshes
// and bones (stray polygons). Now more blocks are added as needed; a block, once made, is kept and
// reused every frame, and pointers stay valid all frame. Wrapping only happens past the hard cap.
static const int RENDERABLE_SURFACE_BLOCK = 4096;
static const int MAX_RENDERABLE_SURFACE_BLOCKS = 64;	// 262144 surfaces, ~20 MB at most
static std::vector<std::unique_ptr<CRenderableSurface[]>> renderSurfBlocks;
static int currentRenderSurfIndex = 0;

static CRenderableSurface* AllocGhoul2RenderableSurface()
{
	int block = currentRenderSurfIndex / RENDERABLE_SURFACE_BLOCK;
	if (block >= MAX_RENDERABLE_SURFACE_BLOCKS)
	{
		ResetGhoul2RenderableSurfaceHeap();
		block = 0;
		ri.Printf(PRINT_DEVELOPER, "AllocRenderableSurface: Reached maximum number of Ghoul2 renderable surfaces (%d)\n", RENDERABLE_SURFACE_BLOCK * MAX_RENDERABLE_SURFACE_BLOCKS);
	}
	if (block >= static_cast<int>(renderSurfBlocks.size()))
	{
		renderSurfBlocks.emplace_back(new CRenderableSurface[RENDERABLE_SURFACE_BLOCK]);
	}

	CRenderableSurface* rs = &renderSurfBlocks[block][currentRenderSurfIndex % RENDERABLE_SURFACE_BLOCK];
	currentRenderSurfIndex++;

	rs->Init();

	return rs;
}

void ResetGhoul2RenderableSurfaceHeap()
{
	currentRenderSurfIndex = 0;
}

bool HackadelicOnClient = false; // means this is a render traversal

#ifndef REND2_SP // SP: ghoul2/G2.h declares them
qboolean G2_SetupModelPointers(CGhoul2Info* ghlInfo);
qboolean G2_SetupModelPointers(CGhoul2Info_v& ghoul2);
#endif

extern cvar_t* r_Ghoul2AnimSmooth;
extern cvar_t* r_Ghoul2UnSqashAfterSmooth;

static const mdxaBone_t identityMatrix =
{
	{
		{ 0.0f, -1.0f, 0.0f, 0.0f },
		{ 1.0f, 0.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 1.0f, 0.0f }
	}
};

// I hate doing this, but this is the simplest way to get this into the routines it needs to be
mdxaBone_t		worldMatrix;
mdxaBone_t		worldMatrixInv;
#ifdef _G2_GORE
qhandle_t		goreShader = -1;
#endif

// nasty little matrix multiply going on here..
void Mat3x4_Multiply(mdxaBone_t* out, const mdxaBone_t* in2, const mdxaBone_t* in)
{
	assert(out != nullptr);
	assert(in2 != nullptr);
	assert(in != nullptr);

	// Let's say we are doing R = N * M
	const float n00 = in2->matrix[0][0];
	const float n01 = in2->matrix[0][1];
	const float n02 = in2->matrix[0][2];
	const float n03 = in2->matrix[0][3];
	const float n10 = in2->matrix[1][0];
	const float n11 = in2->matrix[1][1];
	const float n12 = in2->matrix[1][2];
	const float n13 = in2->matrix[1][3];
	const float n20 = in2->matrix[2][0];
	const float n21 = in2->matrix[2][1];
	const float n22 = in2->matrix[2][2];
	const float n23 = in2->matrix[2][3];

	const float m00 = in->matrix[0][0];
	const float m01 = in->matrix[0][1];
	const float m02 = in->matrix[0][2];
	const float m03 = in->matrix[0][3];
	const float m10 = in->matrix[1][0];
	const float m11 = in->matrix[1][1];
	const float m12 = in->matrix[1][2];
	const float m13 = in->matrix[1][3];
	const float m20 = in->matrix[2][0];
	const float m21 = in->matrix[2][1];
	const float m22 = in->matrix[2][2];
	const float m23 = in->matrix[2][3];

	// first row of out
	out->matrix[0][0] = (n00 * m00) + (n01 * m10) + (n02 * m20);
	out->matrix[0][1] = (n00 * m01) + (n01 * m11) + (n02 * m21);
	out->matrix[0][2] = (n00 * m02) + (n01 * m12) + (n02 * m22);
	out->matrix[0][3] = (n00 * m03) + (n01 * m13) + (n02 * m23) + n03;

	// second row of outf out
	out->matrix[1][0] = (n10 * m00) + (n11 * m10) + (n12 * m20);
	out->matrix[1][1] = (n10 * m01) + (n11 * m11) + (n12 * m21);
	out->matrix[1][2] = (n10 * m02) + (n11 * m12) + (n12 * m22);
	out->matrix[1][3] = (n10 * m03) + (n11 * m13) + (n12 * m23) + n13;

	// third row of out  out
	out->matrix[2][0] = (n20 * m00) + (n21 * m10) + (n22 * m20);
	out->matrix[2][1] = (n20 * m01) + (n21 * m11) + (n22 * m21);
	out->matrix[2][2] = (n20 * m02) + (n21 * m12) + (n22 * m22);
	out->matrix[2][3] = (n20 * m03) + (n21 * m13) + (n22 * m23) + n23;
}

void Mat3x4_Scale(mdxaBone_t* result, const mdxaBone_t* lhs, const float scale)
{
	for (int i = 0; i < 3; ++i)
	{
		for (int j = 0; j < 3; ++j)
		{
			result->matrix[i][j] = lhs->matrix[i][j] * scale;
		}
	}
}

void Mat3x4_Lerp(mdxaBone_t* result, const mdxaBone_t* lhs, const mdxaBone_t* rhs, const float t)
{
	for (int i = 0; i < 3; ++i)
	{
		for (int j = 0; j < 4; ++j)
		{
			result->matrix[i][j] = lhs->matrix[i][j] * t + rhs->matrix[i][j] * (1.0f - t);
		}
	}
}

const mdxaBone_t operator +(const mdxaBone_t& lhs, const mdxaBone_t& rhs)
{
	mdxaBone_t result{};
	for (int i = 0; i < 3; ++i)
	{
		for (int j = 0; j < 4; ++j)
		{
			result.matrix[i][j] = lhs.matrix[i][j] + rhs.matrix[i][j];
		}
	}
	return result;
}

const mdxaBone_t operator -(const mdxaBone_t& lhs, const mdxaBone_t& rhs)
{
	mdxaBone_t result{};
	for (int i = 0; i < 3; ++i)
	{
		for (int j = 0; j < 4; ++j)
		{
			result.matrix[i][j] = lhs.matrix[i][j] - rhs.matrix[i][j];
		}
	}
	return result;
}

const mdxaBone_t operator *(const mdxaBone_t& lhs, const mdxaBone_t& rhs)
{
	mdxaBone_t result;
	Mat3x4_Multiply(&result, &lhs, &rhs);
	return result;
}

const mdxaBone_t operator *(const mdxaBone_t& lhs, const float scale)
{
	mdxaBone_t result{};
	for (int i = 0; i < 3; ++i)
	{
		for (int j = 0; j < 4; ++j)
		{
			result.matrix[i][j] = lhs.matrix[i][j] * scale;
		}
	}
	return result;
}

const mdxaBone_t operator *(const float scale, const mdxaBone_t& rhs)
{
	return rhs * scale;
}

class CConstructBoneList
{
public:
	int				surfaceNum;
	int* boneUsedList;
	surfaceInfo_v& rootSList;
	model_t* currentModel;
	boneInfo_v& boneList;

	CConstructBoneList(
		int initsurfaceNum,
		int* initboneUsedList,
		surfaceInfo_v& initrootSList,
		model_t* initcurrentModel,
		boneInfo_v& initboneList)
		: surfaceNum(initsurfaceNum)
		, boneUsedList(initboneUsedList)
		, rootSList(initrootSList)
		, currentModel(initcurrentModel)
		, boneList(initboneList)
	{}
};

struct SBoneCalc
{
	int newFrame;
	int	currentFrame;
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
#define G2_KEY_ENTRY_BYTES	(static_cast<int>(offsetof(boneInfo_t, boneBlendStart) + sizeof(int)))	// boneNumber .. boneBlendStart

class CTransformBone
{
public:
	int touch; // for minimal recalculation
	int touchRender;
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

	CTransformBone()
		: touch(0)
		, touchRender(0)
		, boneMatrix()
		, parent(0)
		, outCalc()
		, keyInCalc()
		, keyRoot()
		, keyEntry()
		, keyNewMatrix()
	{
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
	std::atomic<uint64_t> evals{};			// bones posed (original code) while g2_fastBones was on
	std::atomic<uint64_t> reused{};		// bones whose stored pose was reused
	std::atomic<uint64_t> checks{};		// g2_fastBonesVerify: reusable poses that were computed again and compared
	std::atomic<uint64_t> diffs{};			// ... of which differed (must stay 0)
	std::atomic<uint64_t> diffWords{};		// floats / fields that differed
	std::atomic<uint64_t> surfMade{};		// collision surfaces transformed while g2_fastBones was on
	std::atomic<uint64_t> surfReused{};	// collision surfaces copied from the last identical transform
	std::atomic<uint64_t> surfChecks{};	// g2_fastBonesVerify: reusable surfaces transformed again and compared
	std::atomic<uint64_t> surfDiffs{};		// ... of which differed (must stay 0)
} g2Fast;

#ifdef REND2_RENDMD

// Face rigs (bones named FACIAL_* / eyeball_*) sit tightly inside the head: smoothing each of their
// matrices on its own (a component-wise lerp, then re-normalised about the bone's own pivot) pulls
// them apart from the head during fast moves - the jaw pokes out and the head warps on strikes. Keep
// them rigid with their parent instead: smoothed = smoothed(parent) * final(parent)^-1 * final(bone).
static bool G2_IsRigidFaceBone(const char* name)
{
	return !Q_stricmpn(name, "FACIAL_", 7) || !Q_stricmpn(name, "eyeball_", 8);
}

static void G2_Invert3x4(const mdxaBone_t& m, mdxaBone_t& out)
{
	const float a = m.matrix[0][0], b = m.matrix[0][1], c = m.matrix[0][2];
	const float d = m.matrix[1][0], e = m.matrix[1][1], f = m.matrix[1][2];
	const float g = m.matrix[2][0], h = m.matrix[2][1], i = m.matrix[2][2];
	const float A = e * i - f * h, B = -(d * i - f * g), C = d * h - e * g;
	float det = a * A + b * B + c * C;
	if (fabsf(det) < 1e-12f) det = 1e-12f;
	const float id = 1.0f / det;
	const float r[3][3] = {
		{ A * id, -(b * i - c * h) * id, (b * f - c * e) * id },
		{ B * id, (a * i - c * g) * id, -(a * f - c * d) * id },
		{ C * id, -(a * h - b * g) * id, (a * e - b * d) * id } };
	for (int y = 0; y < 3; y++)
	{
		for (int x = 0; x < 3; x++) out.matrix[y][x] = r[y][x];
		out.matrix[y][3] = -(r[y][0] * m.matrix[0][3] + r[y][1] * m.matrix[1][3] + r[y][2] * m.matrix[2][3]);
	}
}

#endif /* REND2_RENDMD */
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

static void G2_TransformBone(int index, CBoneCache& CB);
static void G2_TransformBoneIndex(int index, CBoneCache& CB, int boneListIndex);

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
				FootIkChanged(index); // g2_fastBones: not the animation's pose any more
			}
			else if (index == mFootIkBone[leg][2] && mFootIkTouch[leg] == mCurrentTouch)
			{
				FootIkTurnBone(mFinalBones[index].boneMatrix, mFootIkAnkleTurn[leg], mFootIkAnklePivot[leg]);
				FootIkChanged(index); // g2_fastBones: not the animation's pose any more
			}
		}
	}

	void EvalLow(int index)
	{
		assert(index >= 0 && index < (int)mBones.size());

		if (mFinalBones[index].touch != mCurrentTouch)
		{
			// need to evaluate the bone
			assert((mFinalBones[index].parent >= 0
				&& mFinalBones[index].parent < (int)mFinalBones.size()) ||
				(index == 0 && mFinalBones[index].parent == -1));

			if (mFinalBones[index].parent >= 0)
			{
				EvalLow(mFinalBones[index].parent); // make sure parent is evaluated

				const SBoneCalc& par = mBones[mFinalBones[index].parent];
				SBoneCalc& bone = mBones[index];
				bone.newFrame = par.newFrame;
				bone.currentFrame = par.currentFrame;
				bone.backlerp = par.backlerp;
				bone.blendFrame = par.blendFrame;
				bone.blendOldFrame = par.blendOldFrame;
				bone.blendMode = par.blendMode;
				bone.blendLerp = par.blendLerp;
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
			FootIkAfter(index); // (DH) foot IK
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
		if (mVerify)
		{
			g2Fast.evals++;
		}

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
				if (g2Fast.diffs <= 10 && !qjobs::OnWorkerThread()) // the console is main thread only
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

	void SmoothLow(int index)
	{
#ifdef REND2_RENDMD
		{
			const mdxaSkelOffsets_t* offs = (mdxaSkelOffsets_t*)((byte*)header + sizeof(mdxaHeader_t));
			const mdxaSkel_t* sk = (mdxaSkel_t*)((byte*)offs + offs->offsets[index]);
			const int parent = mFinalBones[index].parent;
			if (parent >= 0 && G2_IsRigidFaceBone(sk->name))
			{
				if (mSmoothBones[parent].touch != mCurrentTouch) SmoothLow(parent);
				mdxaBone_t inv;
				G2_Invert3x4(mFinalBones[parent].boneMatrix, inv);
				mSmoothBones[index].boneMatrix = mSmoothBones[parent].boneMatrix * (inv * mFinalBones[index].boneMatrix);
				mSmoothBones[index].touch = mCurrentTouch;
				return;
			}
		}
#endif /* REND2_RENDMD */
		if (mSmoothBones[index].touch == mLastTouch)
		{
			const mdxaBone_t& newM = mFinalBones[index].boneMatrix;
			mdxaBone_t& oldM = mSmoothBones[index].boneMatrix;

			oldM = mSmoothFactor * (oldM - newM) + newM;
		}
		else
		{
			mSmoothBones[index].boneMatrix = mFinalBones[index].boneMatrix;
		}

		const mdxaSkelOffsets_t* offsets =
			(mdxaSkelOffsets_t*)((byte*)header + sizeof(mdxaHeader_t));
		const mdxaSkel_t* skel =
			(mdxaSkel_t*)((byte*)offsets + offsets->offsets[index]);

		mdxaBone_t tempMatrix =
			mSmoothBones[index].boneMatrix * skel->BasePoseMat;
		const float maxl = VectorLength(&skel->BasePoseMat.matrix[0][0]);
		VectorNormalize(&tempMatrix.matrix[0][0]);
		VectorNormalize(&tempMatrix.matrix[1][0]);
		VectorNormalize(&tempMatrix.matrix[2][0]);
		Mat3x4_Scale(&tempMatrix, &tempMatrix, maxl);

		mSmoothBones[index].boneMatrix = tempMatrix * skel->BasePoseMatInv;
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

public:
	int frameSize;
	const mdxaHeader_t* header;
	const model_t* mod;

	// these are split for better cpu cache behavior
	std::vector<SBoneCalc> mBones;
	std::vector<CTransformBone> mFinalBones;
	std::vector<CTransformBone> mSmoothBones; // for render smoothing

	boneInfo_v* rootBoneList;
	mdxaBone_t rootMatrix;
	int incomingTime;

	int mCurrentTouch;
	int mCurrentTouchRender;
	int mLastTouch;
	int mLastLastTouch;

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

	// GPU Data
	mat3x4_t boneMatrices[MAX_G2_BONES];
	int      uboOffset;
	int	     uboPreviousOffset;
	int	     uboGPUFrame;

	CBoneCache(const model_t* amod, const mdxaHeader_t* aheader)
		: frameSize(0)
		, header(aheader)
		, mod(amod)
		, mBones(header->numBones)
		, mFinalBones(header->numBones)
		, mSmoothBones(header->numBones)
		, rootBoneList(nullptr)
		, rootMatrix()
		, incomingTime(0)
		, mCurrentTouch(3)
		, mCurrentTouchRender(0)
		, mLastTouch(2)
		, mLastLastTouch(1)
		, mSmoothingActive(false)
		, mUnsquash(false)
		, mSmoothFactor(0.0f)
		, mFastMode(false)
		, mVerify(false)
		, mKeysUsable(false)
		, mKeyHeader(nullptr)
		, mKeyMod(nullptr)
		, uboOffset(-1)
		, uboPreviousOffset(-1)
		, uboGPUFrame(-1)
	{
		assert(amod);
		assert(aheader);

		Com_Memset(boneMatrices, 0, sizeof(boneMatrices));

		int numBones = header->numBones;
		mdxaSkelOffsets_t* offsets =
			(mdxaSkelOffsets_t*)((byte*)header + sizeof(mdxaHeader_t));

		for (int i = 0; i < numBones; ++i)
		{
			mdxaSkel_t* skel =
				(mdxaSkel_t*)((byte*)offsets + offsets->offsets[i]);
			mFinalBones[i].parent = skel->parent;
		}
		FootIkInit(); // (DH) foot IK
	}

	SBoneCalc& Root()
	{
		assert(mBones.size());
		return mBones[0];
	}

	// 2026-12-22: the bone as the renderer draws it in this frame, its smoothing (SmoothLow) counted in; keeps nothing. A bolt
	// has the pose without it, or the one drawn last: what is put by it (a saber stuck in a body) slid to and fro on a body that moves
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
		Mat3x4_Multiply(&rootMatrix, &m, &was);
		for (int i = 0; i < static_cast<int>(mFinalBones.size()); i++)
		{
			mFinalBones[i].touch = 0;
		}
	}
	const mdxaBone_t& EvalUnsmooth(int index)
	{
		EvalLow(index);
		if (mSmoothingActive && mSmoothBones[index].touch)
		{
			return mSmoothBones[index].boneMatrix;
		}

		return mFinalBones[index].boneMatrix;
	}

	const mdxaBone_t& Eval(int index)
	{
		//Hey, this is what sof2 does. Let's try it out.
		assert(index >= 0 && index < (int)mBones.size());
		if (mFinalBones[index].touch != mCurrentTouch)
		{
			EvalLow(index);
		}

		return mFinalBones[index].boneMatrix;
	}

	const mdxaBone_t& EvalRender(int index)
	{
		assert(index >= 0 && index < (int)mBones.size());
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

	bool WasRendered(int index)
	{
		assert(index >= 0 && index < (int)mBones.size());
		return mFinalBones[index].touchRender == mCurrentTouchRender;
	}

	int GetParent(int index)
	{
		if (index == 0)
		{
			return -1;
		}

		assert(index > 0 && index < (int)mBones.size());
		return mFinalBones[index].parent;
	}
};

#ifdef REND2_SP
void RemoveBoneCache(CBoneCache* boneCache)
#else
void RemoveBoneCache(const CBoneCache* boneCache)	// MP: declared const in ghoul2/g2_local.h
#endif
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

const mdxaBone_t& EvalBoneCache(int index, CBoneCache* boneCache)
{
	assert(boneCache);
	return boneCache->Eval(index);
}

// rww - RAGDOLL_BEGIN
const mdxaHeader_t* G2_GetModA(CGhoul2Info& ghoul2)
{
	if (!ghoul2.mBoneCache)
	{
		return 0;
	}

	CBoneCache& boneCache = *ghoul2.mBoneCache;
	return boneCache.header;
}

int G2_GetBoneDependents(CGhoul2Info& ghoul2, const int boneNum, int* tempDependents, int maxDep)
{
	// fixme, these should be precomputed
	if (!ghoul2.mBoneCache || !maxDep)
	{
		return 0;
	}

	CBoneCache& boneCache = *ghoul2.mBoneCache;
	mdxaSkelOffsets_t* offsets =
		(mdxaSkelOffsets_t*)((byte*)boneCache.header + sizeof(mdxaHeader_t));
	mdxaSkel_t* skel =
		(mdxaSkel_t*)((byte*)offsets + offsets->offsets[boneNum]);

	int numDependencies = 0;
	for (int i = 0; i < skel->numChildren; i++)
	{
		if (!maxDep)
		{
			return i; // number added
		}

		*tempDependents = skel->children[i];
		assert(*tempDependents > 0 && *tempDependents < boneCache.header->numBones);
		maxDep--;
		tempDependents++;
		numDependencies++;
	}

	for (int i = 0; i < skel->numChildren; i++)
	{
		int num = G2_GetBoneDependents(ghoul2, skel->children[i], tempDependents, maxDep);
		tempDependents += num;
		numDependencies += num;
		maxDep -= num;
		assert(maxDep >= 0);
		if (!maxDep)
		{
			break;
		}
	}

	return numDependencies;
}

bool G2_WasBoneRendered(const CGhoul2Info& ghoul2, const int boneNum)
{
	if (!ghoul2.mBoneCache)
	{
		return false;
	}

	CBoneCache& boneCache = *ghoul2.mBoneCache;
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
	CBoneCache& boneCache = *ghoul2.mBoneCache;
	assert(boneCache.mod);
	assert(boneNum >= 0 && boneNum < boneCache.header->numBones);

	mdxaSkelOffsets_t* offsets =
		(mdxaSkelOffsets_t*)((byte*)boneCache.header + sizeof(mdxaHeader_t));
	mdxaSkel_t* skel = (mdxaSkel_t*)((byte*)offsets + offsets->offsets[boneNum]);

	retBasepose = &skel->BasePoseMat;
	retBaseposeInv = &skel->BasePoseMatInv;
}

char* G2_GetBoneNameFromSkel(const CGhoul2Info& ghoul2, const int boneNum)
{
	if (!ghoul2.mBoneCache)
	{
		return NULL;
	}

	CBoneCache& boneCache = *ghoul2.mBoneCache;
	assert(boneCache.mod);
	assert(boneNum >= 0 && boneNum < boneCache.header->numBones);

	mdxaSkelOffsets_t* offsets =
		(mdxaSkelOffsets_t*)((byte*)boneCache.header + sizeof(mdxaHeader_t));
	mdxaSkel_t* skel = (mdxaSkel_t*)((byte*)offsets + offsets->offsets[boneNum]);

	return skel->name;
}

void G2_RagGetBoneBasePoseMatrixLow(const CGhoul2Info& ghoul2, const int boneNum, const mdxaBone_t& boneMatrix, mdxaBone_t& retMatrix, vec3_t scale)
{
	assert(ghoul2.mBoneCache);
	CBoneCache& boneCache = *ghoul2.mBoneCache;
	assert(boneCache.mod);
	assert(boneNum >= 0 && boneNum < boneCache.header->numBones);

	mdxaSkelOffsets_t* offsets =
		(mdxaSkelOffsets_t*)((byte*)boneCache.header + sizeof(mdxaHeader_t));
	mdxaSkel_t* skel = (mdxaSkel_t*)((byte*)offsets + offsets->offsets[boneNum]);

	Mat3x4_Multiply(&retMatrix, &boneMatrix, &skel->BasePoseMat);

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

	VectorNormalize((float*)&retMatrix.matrix[0]);
	VectorNormalize((float*)&retMatrix.matrix[1]);
	VectorNormalize((float*)&retMatrix.matrix[2]);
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

	mdxaSkelOffsets_t* offsets =
		(mdxaSkelOffsets_t*)((byte*)boneCache.header + sizeof(mdxaHeader_t));
	mdxaSkel_t* skel = (mdxaSkel_t*)((byte*)offsets + offsets->offsets[boneNum]);

	Mat3x4_Multiply(
		&bolt,
		&boneCache.Eval(boneNum),
		&skel->BasePoseMat);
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

	VectorNormalize((float*)&bolt.matrix[0]);
	VectorNormalize((float*)&bolt.matrix[1]);
	VectorNormalize((float*)&bolt.matrix[2]);

	Mat3x4_Multiply(&retMatrix, &worldMatrix, &bolt);

#ifdef _DEBUG
	for (int i = 0; i < 3; i++)
	{
		for (int j = 0; j < 4; j++)
		{
			if (Q_isnan(retMatrix.matrix[i][j]))
			{
				Com_Printf("^1G2_GetBoneMatrixLow: NAN detected in retMatrix at [%d][%d]\n", i, j);
				Com_Printf("^1NAN in bone %d (%s)\n", boneNum, boneCache.mod->name);
			}
		}
	}
#endif // _DEBUG
}

int G2_GetParentBoneMatrixLow(const CGhoul2Info& ghoul2, const int boneNum, const vec3_t scale, mdxaBone_t& retMatrix, mdxaBone_t*& retBasepose, mdxaBone_t*& retBaseposeInv)
{
	int parent = -1;
	if (ghoul2.mBoneCache)
	{
		CBoneCache& boneCache = *ghoul2.mBoneCache;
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
			G2_GetBoneMatrixLow(
				ghoul2,
				parent,
				scale,
				retMatrix,
				retBasepose,
				retBaseposeInv);
		}
	}
	return parent;
}
//rww - RAGDOLL_END

class CRenderSurface
{
public:
	int				surfaceNum;
	surfaceInfo_v& rootSList;
	shader_t* cust_shader;
	int				fogNum;
	qboolean		personalModel;
	CBoneCache* boneCache;
	int				renderfx;
	skin_t* skin;
	model_t* currentModel;
	int				lod;
	boltInfo_v& boltList;
#ifdef _G2_GORE
	shader_t* gore_shader;
	CGoreSet* gore_set;
#endif
	// the entity's dynamic lights and cubemap: the same for all its surfaces, so worked out once (RenderSurfaces)
	bool			lightsDone = false;
	int				dlightBits = 0;
	int				cubemapIndex = 0;

	CRenderSurface(
		int				initsurfaceNum,
		surfaceInfo_v& initrootSList,
		shader_t* initcust_shader,
		int				initfogNum,
		qboolean		initpersonalModel,
		CBoneCache* initboneCache,
		int				initrenderfx,
		skin_t* initskin,
		model_t* initcurrentModel,
		int				initlod,
#ifdef _G2_GORE
		boltInfo_v& initboltList,
		shader_t* initgore_shader,
		CGoreSet* initgore_set
#else
		boltInfo_v& initboltList
#endif
	)
		: surfaceNum(initsurfaceNum)
		, rootSList(initrootSList)
		, cust_shader(initcust_shader)
		, fogNum(initfogNum)
		, personalModel(initpersonalModel)
		, boneCache(initboneCache)
		, renderfx(initrenderfx)
		, skin(initskin)
		, currentModel(initcurrentModel)
		, lod(initlod)
		, boltList(initboltList)
#ifdef _G2_GORE
		, gore_shader(initgore_shader)
		, gore_set(initgore_set)
#endif
	{}
};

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
	int				i = 0, j = 0;
	float			frameRadius = 0.0f;
	fog_t* fog = nullptr;
	vec3_t			localOrigin;

	if (tr.refdef.rdflags & RDF_NOWORLDMODEL) {
		return 0;
	}

	VectorCopy(ent->e.origin, localOrigin);
	frameRadius = ent->e.radius;
#ifndef REND2_SP
	for (i = 1; i < tr.world->numfogs; i++) {
		fog = &tr.world->fogs[i];
		for (j = 0; j < 3; j++) {
			if (localOrigin[j] - frameRadius >= fog->bounds[1][j]) {
				break;
			}
			if (localOrigin[j] + frameRadius <= fog->bounds[0][j]) {
				break;
			}
		}
		if (j == 3) {
			return i;
		}
	}
	return 0;
#else
	int partialFog = 0;
	for (i = 1; i < tr.world->numfogs; i++) {
		fog = &tr.world->fogs[i];
		if (localOrigin[0] - frameRadius >= fog->bounds[0][0]
			&& localOrigin[0] + frameRadius <= fog->bounds[1][0]
			&& localOrigin[1] - frameRadius >= fog->bounds[0][1]
			&& localOrigin[1] + frameRadius <= fog->bounds[1][1]
			&& localOrigin[2] - frameRadius >= fog->bounds[0][2]
			&& localOrigin[2] + frameRadius <= fog->bounds[1][2])
		{//totally inside it
			return i;
			break;
		}
		if ((localOrigin[0] - frameRadius >= fog->bounds[0][0] && localOrigin[1] - frameRadius >= fog->bounds[0][1] && localOrigin[2] - frameRadius >= fog->bounds[0][2] &&
			localOrigin[0] - frameRadius <= fog->bounds[1][0] && localOrigin[1] - frameRadius <= fog->bounds[1][1] && localOrigin[2] - frameRadius <= fog->bounds[1][2]) ||
			(localOrigin[0] + frameRadius >= fog->bounds[0][0] && localOrigin[1] + frameRadius >= fog->bounds[0][1] && localOrigin[2] + frameRadius >= fog->bounds[0][2] &&
				localOrigin[0] + frameRadius <= fog->bounds[1][0] && localOrigin[1] + frameRadius <= fog->bounds[1][1] && localOrigin[2] + frameRadius <= fog->bounds[1][2]))
		{//partially inside it
			if (!partialFog)
			{//first partialFog
				partialFog = i;
			}
		}
	}
	return partialFog;
#endif
}

// SJE: ProjectRadius as the scene's camera sees it (tr.refdef), whatever view is being built
// (the camera view's projectionMatrix[5] is 1 / tan(fov_y / 2))
static float G2_SceneProjectRadius(const float r, const vec3_t location)
{
	const float c = DotProduct(tr.refdef.viewaxis[0], tr.refdef.vieworg);
	const float dist = DotProduct(tr.refdef.viewaxis[0], location) - c;
	if (dist <= 0)
		return 0;
	const float t = tan(tr.refdef.fov_y * M_PI / 360.0f);
	if (t <= 0.0f)
		return 0;
	float pr = fabs(r) / t / dist;
	if (pr > 1.0f)
		pr = 1.0f;
	return pr;
}

// SJE r_meshClothShadowLod (rend2, with shadow map views: sun, lights, character shadows), 0 = as before:
//  bit 1 = a character with mesh cloth is drawn into the shadow maps at the level of detail the scene's camera gives
//          it (one cloth per character instead of one per level in use),
//  bit 2 = the shadow map views give the cloth the camera's distance (r_meshClothLodNear / LodFar work with shadows on)
static bool MC_ShadowLodBit(const int bit)
{
	static cvar_t* cv = nullptr;
	if (!cv)
	{
#ifdef REND2_SP
		cv = ri.Cvar_Get("r_meshClothShadowLod", "3", CVAR_ARCHIVE_ND);
#else
		cv = ri.Cvar_Get("r_meshClothShadowLod", "3", CVAR_ARCHIVE_ND, "Mesh cloth and shadow maps: 1 = caped characters cast their shadow with the mesh the camera sees (one cloth simulation per character), 2 = the cloth's distance bands work with shadows on, 3 = both, 0 = off");
#endif
	}
	return cv && (cv->integer & bit) != 0;
}
// has this model mesh cloth? (MC_ModelHasCloth; the answer is kept with the model's name, as models come and go
// at the same address, and forgotten with the cloth config and state)
struct mcModelCloth_t
{
	char name[MAX_QPATH];
	const void* header;
	bool has;
};
static std::unordered_map<const model_t*, mcModelCloth_t> s_mcModelCloth;
static bool MC_ModelHasCloth(const model_t* mod, int lod);

// work out lod for this entity.
// sceneCamera (SJE): the level the scene's camera gives it, whatever view is being built
static int G2_ComputeLOD(trRefEntity_t* ent, const model_t* currentModel, int lodBias, const bool sceneCamera = false)
{
	float flod = 0.0f, lodscale = 0.0f;
	float projectedRadius = 0.0f;
	int lod = 0;

	if (currentModel->numLods < 2)
	{	// model has only 1 LOD level, skip computations and bias
		return(0);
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

	projectedRadius = sceneCamera ? G2_SceneProjectRadius(0.75 * largestScale * ent->e.radius, ent->e.origin)
		: ProjectRadius(0.75 * largestScale * ent->e.radius, ent->e.origin);

	// we reduce the radius to make the LOD match other model types which use
	// the actual bound box size
	if (projectedRadius != 0)
	{
		lodscale = (r_lodscale->value + r_autolodscalevalue->value);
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
	lod = Q_ftol(flod);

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

//======================================================================
//
// Bone Manipulation code

static void G2_CreateQuaterion(const mdxaBone_t* mat, vec4_t quat)
{
	// this is revised for the 3x4 matrix we use in G2.
	float t = 1 + mat->matrix[0][0] + mat->matrix[1][1] + mat->matrix[2][2];
	float s = 0.0f;

	// If the trace of the matrix is greater than zero, then
	// perform an "instant" calculation.
	// Important note wrt. rouning errors:
	// Test if ( T > 0.00000001 ) to avoid large distortions!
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
		// If the trace of the matrix is equal to zero then identify
		// which major diagonal element has the greatest value.

		// Depending on this, calculate the following:
		if (mat->matrix[0][0] > mat->matrix[1][1] && mat->matrix[0][0] > mat->matrix[2][2]) {
			// Column 0:
			s = sqrt(1.0 + mat->matrix[0][0] - mat->matrix[1][1] - mat->matrix[2][2]) * 2;
			quat[0] = 0.25 * s;
			quat[1] = (mat->matrix[0][1] + mat->matrix[1][0]) / s;
			quat[2] = (mat->matrix[2][0] + mat->matrix[0][2]) / s;
			quat[3] = (mat->matrix[1][2] - mat->matrix[2][1]) / s;
		}
		else if (mat->matrix[1][1] > mat->matrix[2][2]) {
			// Column 1:
			s = sqrt(1.0 + mat->matrix[1][1] - mat->matrix[0][0] - mat->matrix[2][2]) * 2;
			quat[0] = (mat->matrix[0][1] + mat->matrix[1][0]) / s;
			quat[1] = 0.25 * s;
			quat[2] = (mat->matrix[1][2] + mat->matrix[2][1]) / s;
			quat[3] = (mat->matrix[2][0] - mat->matrix[0][2]) / s;
		}
		else {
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

/*
====================
G2_GetBonePoolIndex

Safe version:
- Removes asserts
- Adds debug prints + clamping
- Prevents crashes when iFrame/iBone are out of range
- Behaviour preserved for valid data
====================
*/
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

static void UnCompressBone(float mat[3][4], const int iBoneIndex, const mdxaHeader_t* pMDXAHeader, const int iFrame)
{
	mdxaCompQuatBone_t* pCompBonePool = (mdxaCompQuatBone_t*)((byte*)pMDXAHeader + pMDXAHeader->ofsCompBonePool);
	MC_UnCompressQuat(mat, pCompBonePool[G2_GetBonePoolIndex(pMDXAHeader, iFrame, iBoneIndex)].Comp);
}

#define DEBUG_G2_TIMING (0)
#define DEBUG_G2_TIMING_RENDER_ONLY (1)

/*
====================
G2_TimingModel

Safely computes animation timing for a bone:
- Replaces asserts with debug prints and clamping.
- Keeps original behaviour unless invalid data would crash.
- Assumes numFramesInFile is the total number of valid frames (0..numFramesInFile-1).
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
	if (bone.startFrame < 0 || bone.startFrame >= numFramesInFile)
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

	// endFrame is one past the last frame, so endFrame == numFramesInFile is valid: an anim that ends on the
	// file's last frame. Clamping it to numFramesInFile - 1 (2026-11-15, DH) cut that frame off and changed the
	// bone's stored end, so the game no longer saw the anim as playing and restarted it every frame (the protocol
	// droid's walk, the last frames of protocol.gla, stood frozen on its first frame on rend2).
	if (bone.endFrame < 0 || bone.endFrame > numFramesInFile)
	{
		if (bone.endFrame < 0)
		{
			bone.endFrame = 0;
		}
		else
		{
			bone.endFrame = numFramesInFile;
		}
	}

	// --------------------------------------------------------
	// Compute time in "frames" based on animSpeed and startTime
	// --------------------------------------------------------
	const float animSpeed = bone.animSpeed;
	float time = 0.0f;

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

	float newLerpFrame = bone.startFrame + (time * animSpeed);

	const int   numFramesInAnim = bone.endFrame - bone.startFrame;
	const float endFrame = (float)bone.endFrame;

	// --------------------------------------------------------
	// Non-zero length animation
	// --------------------------------------------------------
	if (numFramesInAnim != 0)
	{
		// Did we run off the end of the anim?
		if ((animSpeed > 0.0f && newLerpFrame > (endFrame - 1.0f)) ||
			(animSpeed < 0.0f && newLerpFrame < (endFrame + 1.0f)))
		{
			// We ran off the end; decide what to do based on flags.
			if ((bone.flags & BONE_ANIM_OVERRIDE_LOOP) != 0)
			{
				// Looping animation
				if (animSpeed < 0.0f)
				{
					// Negative speed (reverse) case.
					// Original comment: "we don't use this case, or so I am told"

					// Virtual frame near end?
					if ((newLerpFrame < (endFrame + 1.0f)) && (newLerpFrame >= endFrame))
					{
						// Lerp fraction between endFrame and startFrame.
						lerp = (endFrame + 1.0f) - newLerpFrame;

						currentFrame = (int)endFrame;
						newFrame = bone.startFrame;
					}
					else
					{
						if (newLerpFrame <= (endFrame + 1.0f))
						{
							newLerpFrame =
								endFrame +
								(float)fmod(newLerpFrame - endFrame, (double)numFramesInAnim) -
								(float)numFramesInAnim;
						}

						lerp = ceilf(newLerpFrame) - newLerpFrame;

						currentFrame = (int)ceilf(newLerpFrame);

						if (currentFrame <= (int)(endFrame + 1.0f))
						{
							newFrame = bone.startFrame;
						}
						else
						{
							newFrame = currentFrame - 1;
						}
					}
				}
				else
				{
					// Positive speed (normal forward loop).
					if ((newLerpFrame > (endFrame - 1.0f)) && (newLerpFrame < endFrame))
					{
						// Virtual frame between last frame and startFrame.
						lerp = newLerpFrame - (float)((int)newLerpFrame);

						currentFrame = (int)newLerpFrame;
						newFrame = bone.startFrame;
					}
					else
					{
						if (newLerpFrame >= endFrame)
						{
							newLerpFrame =
								endFrame +
								(float)fmod(newLerpFrame - endFrame, (double)numFramesInAnim) -
								(float)numFramesInAnim;
						}

						lerp = newLerpFrame - (float)((int)newLerpFrame);

						currentFrame = (int)newLerpFrame;

						if (newLerpFrame >= (endFrame - 1.0f))
						{
							newFrame = bone.startFrame;
						}
						else
						{
							newFrame = currentFrame + 1;
						}
					}
				}
			}
			else
			{
				// Non-looping animation
				if ((bone.flags & BONE_ANIM_OVERRIDE_FREEZE) == BONE_ANIM_OVERRIDE_FREEZE)
				{
					// Freeze on last frame depending on direction.
					if (animSpeed > 0.0f)
					{
						currentFrame = bone.endFrame - 1;
					}
					else
					{
						currentFrame = bone.endFrame + 1;
					}

					newFrame = currentFrame;
					lerp = 0.0f;
				}
				else
				{
					// End the animation.
					bone.flags &= ~BONE_ANIM_TOTAL;
				}
			}
		}
		else
		{
			// Still within the animation range.
			if (animSpeed > 0.0f)
			{
				// Forward animation.
				currentFrame = (int)newLerpFrame;
				lerp = newLerpFrame - (float)currentFrame;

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

				if (newFrame >= (int)endFrame)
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
			}
			else
			{
				// Reverse animation.
				lerp = ceilf(newLerpFrame) - newLerpFrame;

				currentFrame = (int)ceilf(newLerpFrame);

				if (currentFrame > bone.startFrame)
				{
					currentFrame = bone.startFrame;
					newFrame = currentFrame;
					lerp = 0.0f;
				}
				else
				{
					newFrame = currentFrame - 1;

					if (newFrame < (endFrame + 1.0f))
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
	// Final safety clamps (replace final asserts)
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
// basically construct a seperate skeleton with full hierarchy to store a matrix
// off which will give us the desired settling position given the frame in the skeleton
// that should be used -rww
int G2_Add_Bone(const model_t* mod, boneInfo_v& blist, const char* boneName);
#ifdef REND2_SP
int G2_Find_Bone(const model_t* mod, boneInfo_v& blist, const char* boneName);
#else
int G2_Find_Bone(const model_t* mod, const boneInfo_v& blist, const char* boneName);	// MP G2_bones.cpp
#endif

void G2_RagGetAnimMatrix(CGhoul2Info& ghoul2, const int boneNum, mdxaBone_t& matrix, const int frame)
{
	mdxaBone_t animMatrix{};
	mdxaSkel_t* skel = nullptr;
	mdxaSkel_t* pskel = nullptr;
	mdxaSkelOffsets_t* offsets = nullptr;
	int parent = 0;
	int bListIndex = 0;
	int parentBlistIndex = 0;
#ifdef _RAG_PRINT_TEST
	bool actuallySet = false;
#endif

	assert(ghoul2.mBoneCache);
	assert(ghoul2.animModel);

	offsets = (mdxaSkelOffsets_t*)((byte*)ghoul2.mBoneCache->header + sizeof(mdxaHeader_t));
	skel = (mdxaSkel_t*)((byte*)offsets + offsets->offsets[boneNum]);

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
	{ //already calculated so just grab it
		matrix = bone.animFrameMatrix;
		return;
	}

	//get the base matrix for the specified frame
	UnCompressBone(animMatrix.matrix, boneNum, ghoul2.mBoneCache->header, frame);

	parent = skel->parent;
	if (boneNum > 0 && parent > -1)
	{
		// recursively call to assure all parent matrices are set up
		G2_RagGetAnimMatrix(ghoul2, parent, matrix, frame);

		// assign the new skel ptr for our parent
		pskel = (mdxaSkel_t*)((byte*)offsets + offsets->offsets[parent]);

		// taking bone matrix for the skeleton frame and parent's
		// animFrameMatrix into account, determine our final animFrameMatrix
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

		// this should have been calc'd in the recursive call
		assert(pbone.hasAnimFrameMatrix == frame);

		Mat3x4_Multiply(&bone.animFrameMatrix, &pbone.animFrameMatrix, &animMatrix);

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
		// root
		Mat3x4_Multiply(&bone.animFrameMatrix, &ghoul2.mBoneCache->rootMatrix, &animMatrix);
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

static void G2_TransformBone(int child, CBoneCache& BC)
{
	// should this bone be overridden by a bone in the bone list?
	G2_TransformBoneIndex(child, BC, G2_Find_Bone_In_List(*BC.rootBoneList, child));
}

// G2_TransformBone with the bone-list lookup done by the caller (g2_fastBones)
static void G2_TransformBoneIndex(int child, CBoneCache& BC, const int boneListIndex)
{
	SBoneCalc& TB = BC.mBones[child];
	mdxaBone_t currentBone{};
	boneInfo_v& boneList = *BC.rootBoneList;
	int angleOverride = 0;

#if DEBUG_G2_TIMING
	bool printTiming = false;
#endif
	if (boneListIndex != -1)
	{
		// we found a bone in the list - we need to override something here.
		boneInfo_t& bone = boneList[boneListIndex];
		int boneFlags = bone.flags;

		// do we override the rotational angles?
		if (boneFlags & BONE_ANGLES_TOTAL)
		{
			angleOverride = boneFlags & BONE_ANGLES_TOTAL;
		}

		// set blending stuff if we need to
		if (boneFlags & BONE_ANIM_BLEND)
		{
			const float blendTime = BC.incomingTime - bone.blendStart;

			// only set up the blend anim if we actually have some blend time
			// left on this bone anim - otherwise we might corrupt some blend
			// higher up the hiearchy
			if (blendTime >= 0.0f && blendTime < bone.blendTime)
			{
				// (MD team) a running blend: the old loop's frame now, not the frame it stood on (G2_RunningBlendFrame)
				float runningFrame = 0.0f;
				int runningNext = 0;
				if (G2_RunningBlendFrame(bone, BC.incomingTime, &runningFrame, &runningNext))
				{
					TB.blendFrame = runningFrame;
					TB.blendOldFrame = runningNext;
				}
				else
				{
					TB.blendFrame = bone.blendFrame;
					TB.blendOldFrame = bone.blendLerpFrame;
				}
				TB.blendLerp = (blendTime / bone.blendTime);
				TB.blendMode = true;
			}
			else
			{
				TB.blendMode = false;
			}
		}
		else if (boneFlags & (BONE_ANIM_OVERRIDE_LOOP | BONE_ANIM_OVERRIDE))
		{
			// turn off blending if we are just doing a straing animation
			// override
			TB.blendMode = false;
		}

		// should this animation be overridden by an animation in the bone
		// list?
		if (boneFlags & (BONE_ANIM_OVERRIDE_LOOP | BONE_ANIM_OVERRIDE))
		{
			G2_TimingModel(
				bone,
				BC.incomingTime,
				BC.header->numFrames,
				TB.currentFrame,
				TB.newFrame,
				TB.backlerp);
		}

#if DEBUG_G2_TIMING
		printTiming = true;
#endif
	}

	// figure out where the location of the bone animation data is
	if (!(TB.newFrame >= 0 && TB.newFrame < BC.header->numFrames))
	{
		TB.newFrame = 0;
	}

	if (!(TB.currentFrame >= 0 && TB.currentFrame < BC.header->numFrames))
	{
		TB.currentFrame = 0;
	}

	// figure out where the location of the blended animation data is
	if (TB.blendFrame < 0.0 || TB.blendFrame >= (BC.header->numFrames + 1))
	{
		TB.blendFrame = 0.0;
	}

	if (!(TB.blendOldFrame >= 0 && TB.blendOldFrame < BC.header->numFrames))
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
			sprintf(
				mess,
				"b %2d %5d   %4d %4d %4d %4d  %f %f\n",
				boneListIndex,
				BC.incomingTime,
				(int)TB.newFrame,
				(int)TB.currentFrame,
				(int)TB.blendFrame,
				(int)TB.blendOldFrame,
				TB.backlerp,
				TB.blendLerp);
		}
		else
		{
			sprintf(
				mess,
				"a %2d %5d   %4d %4d            %f\n",
				boneListIndex,
				BC.incomingTime,
				TB.newFrame,
				TB.currentFrame,
				TB.backlerp);
		}

		Com_OPrintf("%s", mess);

		const boneInfo_t& bone = boneList[boneListIndex];
		if (bone.flags & BONE_ANIM_BLEND)
		{
			sprintf(
				mess,
				"                                                                    bfb[%2d] %5d  %5d  (%5d-%5d) %4.2f %4x   bt(%5d-%5d) %7.2f %5d\n",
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
				bone.blendLerpFrame);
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
				bone.flags);
		}
	}
#endif

	assert(child >= 0 && child < BC.header->numBones);

	// decide where the transformed bone is going

	// lerp this bone - use the temp space on the ref entity to put the bone
	// transforms into
	if (!TB.backlerp)
	{
		UnCompressBone(currentBone.matrix, child, BC.header, TB.currentFrame);
	}
	else
	{
		mdxaBone_t newFrameBone{};
		mdxaBone_t currentFrameBone{};
		UnCompressBone(newFrameBone.matrix, child, BC.header, TB.newFrame);
		UnCompressBone(currentFrameBone.matrix, child, BC.header, TB.currentFrame);
		G2_ArcLerpBone(&currentBone, &currentFrameBone, &newFrameBone, TB.backlerp, BC.header, child);
	}

	// are we blending with another frame of anim?
	// blend in the other frame if we need to
	if (TB.blendMode)
	{
		mdxaBone_t blendFrameBone{};
		mdxaBone_t blendOldFrameBone{};
		UnCompressBone(blendFrameBone.matrix, child, BC.header, TB.blendFrame);
		UnCompressBone(blendOldFrameBone.matrix, child, BC.header, TB.blendOldFrame);

		const float backlerp = TB.blendFrame - (int)TB.blendFrame;
		mdxaBone_t lerpFrameBone;
		Mat3x4_Lerp(&lerpFrameBone, &blendFrameBone, &blendOldFrameBone, 1.0f - backlerp); // kjk Q-0004: fraction goes on the later frame
		G2_ArcLerpBone(&currentBone, &lerpFrameBone, &currentBone, TB.blendLerp, BC.header, child);
	}

	if (!child)
	{
		// now multiply by the root matrix, so we can offset this model
		// should we need to
		BC.mFinalBones[child].boneMatrix = BC.rootMatrix * currentBone;
	}

	// figure out where the bone hirearchy info is
	mdxaSkelOffsets_t* offsets =
		(mdxaSkelOffsets_t*)((byte*)BC.header + sizeof(mdxaHeader_t));
	mdxaSkel_t* skel =
		(mdxaSkel_t*)((byte*)offsets + offsets->offsets[child]);

	int parent = BC.mFinalBones[child].parent;
	assert((parent == -1 && child == 0) || (parent >= 0 && parent < (int)BC.mBones.size()));

	if (angleOverride & BONE_ANGLES_REPLACE)
	{
		const bool isRag =
			((angleOverride & (BONE_ANGLES_RAGDOLL | BONE_ANGLES_IK)) != 0);

		mdxaBone_t& bone = BC.mFinalBones[child].boneMatrix;
		const boneInfo_t& boneOverride = boneList[boneListIndex];

		// give us the matrix the animation thinks we should have, so we
		// can get the correct X&Y coors
		const mdxaBone_t firstPass = BC.mFinalBones[parent].boneMatrix * currentBone;
		if (isRag)
		{
			// this is crazy, we are gonna drive the animation to ID while we
			// are doing post mults to compensate.
			mdxaBone_t temp = firstPass * skel->BasePoseMat;
			const float matrixScale = VectorLength((float*)&temp);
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

			temp = toMatrix * skel->BasePoseMatInv;

			float blendTime = BC.incomingTime - boneOverride.boneBlendStart;
			float blendLerp = (blendTime / boneOverride.boneBlendTime);
			if (blendLerp > 0.0f)
			{
				// has started
				if (blendLerp > 1.0f)
				{
					bone = temp;
				}
				else
				{
					Mat3x4_Lerp(&bone, &temp, &currentBone, blendLerp);
				}
			}
		}
		else
		{
			// are we attempting to blend with the base animation? and still
			// within blend time?
			if (boneOverride.boneBlendTime > 0.0f &&
				(((boneOverride.boneBlendStart + boneOverride.boneBlendTime) < BC.incomingTime)))
			{
				// ok, we are supposed to be blending. Work out lerp
				const float blendTime = BC.incomingTime - boneOverride.boneBlendStart;
				const float blendLerp = (blendTime / boneOverride.boneBlendTime);

				if (blendLerp <= 1)
				{
					if (blendLerp < 0)
					{
						assert(0);
					}

					// now work out the matrix we want to get *to* - firstPass
					// is where we are coming *from*
					mdxaBone_t temp = firstPass * skel->BasePoseMat;
					const float matrixScale = VectorLength((const float*)&temp);

					const mdxaBone_t& m =
						HackadelicOnClient ? boneOverride.newMatrix : boneOverride.matrix;

					mdxaBone_t newMatrixTemp;
					Mat3x4_Scale(&newMatrixTemp, &m, matrixScale);
					newMatrixTemp.matrix[0][3] = temp.matrix[0][3];
					newMatrixTemp.matrix[1][3] = temp.matrix[1][3];
					newMatrixTemp.matrix[2][3] = temp.matrix[2][3];

					temp = newMatrixTemp * skel->BasePoseMatInv;
					Mat3x4_Lerp(&bone, &temp, &firstPass, blendLerp);
				}
				else
				{
					bone = firstPass;
				}
			}
			else
			{
				// no, so just override it directly
				const mdxaBone_t temp = firstPass * skel->BasePoseMat;
				const float matrixScale = VectorLength((const float*)&temp);

				const mdxaBone_t& m =
					HackadelicOnClient ? boneOverride.newMatrix : boneOverride.matrix;

				mdxaBone_t newMatrixTemp;
				Mat3x4_Scale(&newMatrixTemp, &m, matrixScale);
				newMatrixTemp.matrix[0][3] = temp.matrix[0][3];
				newMatrixTemp.matrix[1][3] = temp.matrix[1][3];
				newMatrixTemp.matrix[2][3] = temp.matrix[2][3];

				bone = newMatrixTemp * skel->BasePoseMatInv;
			}
		}
	}
	else if (angleOverride & BONE_ANGLES_PREMULT)
	{
		const mdxaBone_t& boneA =
			child ? BC.mFinalBones[parent].boneMatrix : BC.rootMatrix;

		const mdxaBone_t& boneB =
			HackadelicOnClient ?
			boneList[boneListIndex].newMatrix :
			boneList[boneListIndex].matrix;

		BC.mFinalBones[child].boneMatrix = boneA * boneB;

		if ((angleOverride & (BONE_ANGLES_RAGDOLL | BONE_ANGLES_IK)) == 0)
		{
			BC.mFinalBones[child].boneMatrix =
				BC.mFinalBones[child].boneMatrix * currentBone;
		}
	}
	else if (child)
	{
		// now transform the matrix by it's parent, asumming we have a parent, and
		// we aren't overriding the angles absolutely
		BC.mFinalBones[child].boneMatrix =
			BC.mFinalBones[parent].boneMatrix * currentBone;
	}

	// now multiply our resulting bone by an override matrix should we need to
	if (angleOverride & BONE_ANGLES_POSTMULT)
	{
		const mdxaBone_t& postMultMatrix =
			HackadelicOnClient ?
			boneList[boneListIndex].newMatrix :
			boneList[boneListIndex].matrix;

		BC.mFinalBones[child].boneMatrix =
			BC.mFinalBones[child].boneMatrix * postMultMatrix;
	}
}

/*
void G2_SetUpBolts(
	mdxaHeader_t *header,
	CGhoul2Info &ghoul2,
	mdxaBone_v &bonePtr,
	boltInfo_v &boltList)
{
	mdxaSkelOffsets_t *offsets =
		(mdxaSkelOffsets_t *)((byte *)header + sizeof(mdxaHeader_t));

	for ( size_t i = 0; i < boltList.size(); ++i )
	{
		if ( boltList[i].boneNumber == -1 )
		{
			continue;
		}

		// figure out where the bone hirearchy info is
		mdxaSkel_t *skel =
			(mdxaSkel_t *)((byte *)offsets + offsets->offsets[boltList[i].boneNumber]);
		boltList[i].position = bonePtr[boltList[i].boneNumber].second * skel->BasePoseMat;
	}
}
*/

#define		GHOUL2_RAG_STARTED						0x0010
#define		GHOUL2_RAG_FORCESOLVE					0x1000 // (G2_bones.cpp)
//rwwFIXMEFIXME: Move this into the stupid header or something.

// how much of the pose drawn last the renderer keeps in the bones it draws (0: nothing, no smoothing)
static float G2_SmoothFactor(const CGhoul2Info& ghoul2, const boneInfo_v& rootBoneList, const int time)
{
	float val = r_Ghoul2AnimSmooth->value;
	if (!(val > 0.0f && val < 1.0f))
	{
		return 0.0f;
	}
#ifndef REND2_SP
	if (ghoul2.mFlags & GHOUL2_CRAZY_SMOOTH)
	{
		return 0.9f;
	}
#endif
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

static void G2_TransformGhoulBones(boneInfo_v& rootBoneList, const mdxaBone_t& rootMatrix, CGhoul2Info& ghoul2, const int time, const bool smooth = true)
{
	PROFILE_ZONE("Ghoul2 bones");
#ifdef G2_PERFORMANCE_ANALYSIS
	G2PerformanceTimer_G2_TransformGhoulBones.Start();
	G2PerformanceCounter_G2_TransformGhoulBones++;
#endif

	model_t* currentModel = (model_t*)ghoul2.currentModel;
	mdxaHeader_t* aHeader = (mdxaHeader_t*)ghoul2.aHeader;

	assert(ghoul2.aHeader);
	assert(ghoul2.currentModel);
	assert(ghoul2.currentModel->data.glm && ghoul2.currentModel->data.glm->header);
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
	assert(ghoul2.mBoneCache->mBones.size() == (unsigned)aHeader->numBones);

	ghoul2.mBoneCache->mSmoothingActive = false;
	ghoul2.mBoneCache->mUnsquash = false;

	// master smoothing control
	if (HackadelicOnClient && smooth && !ri.Cvar_VariableIntegerValue("dedicated"))
	{
		ghoul2.mBoneCache->mLastTouch = ghoul2.mBoneCache->mLastLastTouch;

		// master smoothing control
		const float val = G2_SmoothFactor(ghoul2, rootBoneList, time);
		if (val > 0.0f)
		{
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

	if (HackadelicOnClient)
	{
		ghoul2.mBoneCache->mLastLastTouch = ghoul2.mBoneCache->mCurrentTouch;
		ghoul2.mBoneCache->mCurrentTouchRender = ghoul2.mBoneCache->mCurrentTouch;
	}
	else
	{
		ghoul2.mBoneCache->mCurrentTouchRender = 0;
	}

	ghoul2.mBoneCache->frameSize = 0;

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

#ifndef REND2_SP
// We've come across a surface that's designated as a bolt surface, process it and put it in the appropriate bolt place
static void G2_ProcessSurfaceBolt(
	mdxaBone_v& bonePtr,
	mdxmSurface_t* surface,
	int boltNum,
	boltInfo_v& boltList,
	surfaceInfo_t* surfInfo,
	model_t* mod)
{
	mdxmVertex_t* v = nullptr, * vert0 = nullptr, * vert1 = nullptr, * vert2 = nullptr;
	vec3_t axes[3], sides[3];
	float pTri[3][3], d = 0.0f;
	int j = 0, k = 0;

	// now there are two types of tag surface - model ones and procedural
	// generated types - lets decide which one we have here.
	if (surfInfo && surfInfo->offFlags == G2SURFACEFLAG_GENERATED)
	{
		int surfNumber = surfInfo->genPolySurfaceIndex & 0x0ffff;
		int polyNumber = (surfInfo->genPolySurfaceIndex >> 16) & 0x0ffff;

		// find original surface our original poly was in.
		mdxmSurface_t* originalSurf =
			(mdxmSurface_t*)G2_FindSurface((void*)mod, surfNumber, surfInfo->genLod);
		mdxmTriangle_t* originalTriangleIndexes =
			(mdxmTriangle_t*)((byte*)originalSurf + originalSurf->ofsTriangles);

		// get the original polys indexes
		int index0 = originalTriangleIndexes[polyNumber].indexes[0];
		int index1 = originalTriangleIndexes[polyNumber].indexes[1];
		int index2 = originalTriangleIndexes[polyNumber].indexes[2];

		// decide where the original verts are

		vert0 = (mdxmVertex_t*)((byte*)originalSurf + originalSurf->ofsVerts);
		vert0 += index0;

		vert1 = (mdxmVertex_t*)((byte*)originalSurf + originalSurf->ofsVerts);
		vert1 += index1;

		vert2 = (mdxmVertex_t*)((byte*)originalSurf + originalSurf->ofsVerts);
		vert2 += index2;

		// clear out the triangle verts to be
		VectorClear(pTri[0]);
		VectorClear(pTri[1]);
		VectorClear(pTri[2]);

		int* piBoneRefs = (int*)((byte*)originalSurf + originalSurf->ofsBoneReferences);

		// now go and transform just the points we need from the surface that
		// was hit originally
		//		w = vert0->weights;
		float fTotalWeight = 0.0f;
		int iNumWeights = G2_GetVertWeights(vert0);
		for (k = 0; k < iNumWeights; k++)
		{
			int iBoneIndex = G2_GetVertBoneIndex(vert0, k);
			float fBoneWeight = G2_GetVertBoneWeight(vert0, k, fTotalWeight, iNumWeights);

			pTri[0][0] +=
				fBoneWeight *
				(DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[0], vert0->vertCoords) +
					bonePtr[piBoneRefs[iBoneIndex]].second.matrix[0][3]);
			pTri[0][1] +=
				fBoneWeight *
				(DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[1], vert0->vertCoords) +
					bonePtr[piBoneRefs[iBoneIndex]].second.matrix[1][3]);
			pTri[0][2] +=
				fBoneWeight *
				(DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[2], vert0->vertCoords) +
					bonePtr[piBoneRefs[iBoneIndex]].second.matrix[2][3]);
		}

		fTotalWeight = 0.0f;
		iNumWeights = G2_GetVertWeights(vert1);
		for (k = 0; k < iNumWeights; k++)
		{
			int iBoneIndex = G2_GetVertBoneIndex(vert1, k);
			float fBoneWeight = G2_GetVertBoneWeight(vert1, k, fTotalWeight, iNumWeights);

			pTri[1][0] +=
				fBoneWeight *
				(DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[0], vert1->vertCoords) +
					bonePtr[piBoneRefs[iBoneIndex]].second.matrix[0][3]);
			pTri[1][1] +=
				fBoneWeight *
				(DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[1], vert1->vertCoords) +
					bonePtr[piBoneRefs[iBoneIndex]].second.matrix[1][3]);
			pTri[1][2] +=
				fBoneWeight *
				(DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[2], vert1->vertCoords) +
					bonePtr[piBoneRefs[iBoneIndex]].second.matrix[2][3]);
		}

		fTotalWeight = 0.0f;
		iNumWeights = G2_GetVertWeights(vert2);
		for (k = 0; k < iNumWeights; k++)
		{
			int iBoneIndex = G2_GetVertBoneIndex(vert2, k);
			float fBoneWeight = G2_GetVertBoneWeight(vert2, k, fTotalWeight, iNumWeights);

			pTri[2][0] +=
				fBoneWeight *
				(DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[0], vert2->vertCoords) +
					bonePtr[piBoneRefs[iBoneIndex]].second.matrix[0][3]);
			pTri[2][1] +=
				fBoneWeight *
				(DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[1], vert2->vertCoords) +
					bonePtr[piBoneRefs[iBoneIndex]].second.matrix[1][3]);
			pTri[2][2] +=
				fBoneWeight *
				(DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[2], vert2->vertCoords) +
					bonePtr[piBoneRefs[iBoneIndex]].second.matrix[2][3]);
		}

		vec3_t normal;
		vec3_t up;
		vec3_t right;
		vec3_t vec0, vec1;
		// work out baryCentricK
		float baryCentricK = 1.0 - (surfInfo->genBarycentricI + surfInfo->genBarycentricJ);

		// now we have the model transformed into model space, now generate an origin.
		boltList[boltNum].position.matrix[0][3] = (pTri[0][0] * surfInfo->genBarycentricI) +
			(pTri[1][0] * surfInfo->genBarycentricJ) +
			(pTri[2][0] * baryCentricK);
		boltList[boltNum].position.matrix[1][3] = (pTri[0][1] * surfInfo->genBarycentricI) +
			(pTri[1][1] * surfInfo->genBarycentricJ) +
			(pTri[2][1] * baryCentricK);
		boltList[boltNum].position.matrix[2][3] = (pTri[0][2] * surfInfo->genBarycentricI) +
			(pTri[1][2] * surfInfo->genBarycentricJ) +
			(pTri[2][2] * baryCentricK);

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
		int* piBoneRefs = (int*)((byte*)surface + surface->ofsBoneReferences);

		// whip through and actually transform each vertex
		v = (mdxmVertex_t*)((byte*)surface + surface->ofsVerts);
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
				float fBoneWeight = G2_GetVertBoneWeight(v, k, fTotalWeight, iNumWeights);

				// bone = bonePtr + piBoneRefs[w->boneIndex];
				pTri[j][0] +=
					fBoneWeight *
					(DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[0], v->vertCoords) +
						bonePtr[piBoneRefs[iBoneIndex]].second.matrix[0][3]);
				pTri[j][1] +=
					fBoneWeight *
					(DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[1], v->vertCoords) +
						bonePtr[piBoneRefs[iBoneIndex]].second.matrix[1][3]);
				pTri[j][2] +=
					fBoneWeight *
					(DotProduct(bonePtr[piBoneRefs[iBoneIndex]].second.matrix[2], v->vertCoords) +
						bonePtr[piBoneRefs[iBoneIndex]].second.matrix[2][3]);
			}

			v++;
		}

		// clear out used arrays
		memset(axes, 0, sizeof(axes));
		memset(sides, 0, sizeof(sides));

		// work out actual sides of the tag triangle
		for (j = 0; j < 3; j++)
		{
			sides[j][0] = pTri[(j + 1) % 3][0] - pTri[j][0];
			sides[j][1] = pTri[(j + 1) % 3][1] - pTri[j][1];
			sides[j][2] = pTri[(j + 1) % 3][2] - pTri[j][2];
		}

		// do math trig to work out what the matrix will be from this
		// triangle's translated position
		VectorNormalize2(sides[iG2_TRISIDE_LONGEST], axes[0]);
		VectorNormalize2(sides[iG2_TRISIDE_SHORTEST], axes[1]);

		// project shortest side so that it is exactly 90 degrees to the longer
		// side
		d = DotProduct(axes[0], axes[1]);
		VectorMA(axes[0], -d, axes[1], axes[0]);
		VectorNormalize2(axes[0], axes[0]);

		CrossProduct(sides[iG2_TRISIDE_LONGEST], sides[iG2_TRISIDE_SHORTEST], axes[2]);
		VectorNormalize2(axes[2], axes[2]);

		// set up location in world space of the origin point in out going
		// matrix
		boltList[boltNum].position.matrix[0][3] = pTri[MDX_TAG_ORIGIN][0];
		boltList[boltNum].position.matrix[1][3] = pTri[MDX_TAG_ORIGIN][1];
		boltList[boltNum].position.matrix[2][3] = pTri[MDX_TAG_ORIGIN][2];

		// copy axis to matrix - do some magic to orient minus Y to positive X
		// and so on so bolt on stuff is oriented correctly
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

// now go through all the generated surfaces that aren't included in the model
// surface hierarchy and create the correct bolt info for them
static void G2_ProcessGeneratedSurfaceBolts(CGhoul2Info& ghoul2, mdxaBone_v& bonePtr, model_t* mod_t)
{
#ifdef G2_PERFORMANCE_ANALYSIS
	G2PerformanceTimer_G2_ProcessGeneratedSurfaceBolts.Start();
#endif

	// look through the surfaces off the end of the pre-defined model surfaces
	for (size_t i = 0, numSurfaces = ghoul2.mSlist.size(); i < numSurfaces; i++)
	{
		// only look for bolts if we are actually a generated surface, and not
		// just an overriden one
		if (ghoul2.mSlist[i].offFlags & G2SURFACEFLAG_GENERATED)
		{
			// well alrighty then. Lets see if there is a bolt that is
			// attempting to use it
			int boltNum = G2_Find_Bolt_surfaceNum(
				ghoul2.mBltlist, i, G2SURFACEFLAG_GENERATED);

			if (boltNum != -1)
			{
				G2_ProcessSurfaceBolt(
					bonePtr,
					nullptr,
					boltNum,
					ghoul2.mBltlist,
					&ghoul2.mSlist[i], mod_t);
			}
		}
	}

#ifdef G2_PERFORMANCE_ANALYSIS
	G2Time_G2_ProcessGeneratedSurfaceBolts +=
		G2PerformanceTimer_G2_ProcessGeneratedSurfaceBolts.End();
#endif
}
#endif

// (2026-12-21) which entry of a skin gives a model surface its shader. RenderSurfaces compared the surface's name
// with every entry of the skin, for every drawn surface of every model in every view of the frame: the main view,
// the sun's shadow cascades and six faces per shadowed dynamic light. A battle droid has 125 surfaces and 78 skin
// entries - near 10,000 string compares per droid and view (md_roc_jedi's hangar fight: about 0.3 - 0.6 ms a
// frame). Each skin now remembers the entry it found per surface number; a remembered entry is used only after the
// one compare that proves it (same name), so a skin or model loaded later over the same memory can't give a wrong
// shader - it is simply looked up again. Surfaces with no entry are looked up each time, as before.
// r_g2SkinCache 0 = the old search each time, 2 = a check (both ways, counts any difference).
#define G2_SKINCACHE_SLOTS	1024	// skins remembered (power of two)
#define G2_SKINCACHE_SURFS	256		// surface numbers per skin
#define G2_SKINCACHE_NONE	255		// no entry remembered for that surface
struct g2SkinCacheSlot_t
{
	const void* skin;
	unsigned char entry[G2_SKINCACHE_SURFS];
};
static g2SkinCacheSlot_t s_g2SkinCache[G2_SKINCACHE_SLOTS];

// R_InitSkins: the skins go, and with them every remembered entry
void G2_SkinCacheClear()
{
	memset(s_g2SkinCache, 0, sizeof s_g2SkinCache);
}

static g2SkinCacheSlot_t* G2_SkinCacheSlot(const void* skin)
{
	const uintptr_t key = reinterpret_cast<uintptr_t>(skin);
	unsigned int slot = static_cast<unsigned int>((key >> 4) * 2654435761u) & (G2_SKINCACHE_SLOTS - 1);
	for (int probe = 0; probe < 8; probe++, slot = (slot + 1) & (G2_SKINCACHE_SLOTS - 1))
	{
		g2SkinCacheSlot_t& s = s_g2SkinCache[slot];
		if (s.skin == skin)
		{
			return &s;
		}
		if (!s.skin)
		{
			s.skin = skin;
			memset(s.entry, G2_SKINCACHE_NONE, sizeof s.entry);
			return &s;
		}
	}
	return nullptr; // crowded here: this skin searches as before
}

// the entry of 'skin' named 'name' (both lowercased), -1 = none
static int G2_SkinEntryForSurface(const skin_t* skin, const int surfaceNum, const char* name)
{
	static cvar_t* skinCache = nullptr;
	if (!skinCache)
	{
#ifdef REND2_SP
		skinCache = ri.Cvar_Get("r_g2SkinCache", "1", CVAR_ARCHIVE_ND);
#else
		skinCache = ri.Cvar_Get("r_g2SkinCache", "1", CVAR_ARCHIVE_ND, "Ghoul2 models: each skin remembers which of its entries a surface uses (the same shaders, found faster); 0 = search the skin every time");
#endif
	}
	g2SkinCacheSlot_t* slot = nullptr;
	int remembered = -1;
	if (skinCache->integer && surfaceNum >= 0 && surfaceNum < G2_SKINCACHE_SURFS && !qjobs::OnWorkerThread())
	{
		slot = G2_SkinCacheSlot(skin);
		if (slot)
		{
			const int j = slot->entry[surfaceNum];
			if (j != G2_SKINCACHE_NONE && j < skin->numSurfaces && !strcmp(skin->surfaces[j]->name, name))
			{
				if (skinCache->integer != 2)
				{
					return j;
				}
				remembered = j;
			}
		}
	}
	int found = -1;
	for (int j = 0; j < skin->numSurfaces; j++)
	{
		if (!strcmp(skin->surfaces[j]->name, name))
		{
			found = j;
			break;
		}
	}
	if (slot && found >= 0 && found < G2_SKINCACHE_NONE)
	{
		slot->entry[surfaceNum] = static_cast<unsigned char>(found);
	}
	if (skinCache->integer == 2 && slot)
	{
		// r_g2SkinCache 2: a check - both ways each time, and how often the remembered entry would have differed
		static int checked = 0, fromCache = 0, differ = 0;
		checked++;
		if (remembered >= 0)
		{
			fromCache++;
			if (remembered != found)
			{
				differ++;
			}
		}
		if (checked % 200000 == 0)
		{
			ri.Printf(PRINT_ALL, "G2 skin cache check: %d lookups, %d from the cache, %d differ\n", checked, fromCache, differ);
		}
	}
	return found;
}

static void RenderSurfaces(CRenderSurface& RS, const trRefEntity_t* ent, int entityNum)
{
#ifdef G2_PERFORMANCE_ANALYSIS
	G2PerformanceTimer_RenderSurfaces.Start();
#endif

	int i = 0;
	const shader_t* shader = 0;
	int offFlags = 0;
#ifdef _G2_GORE
	bool drawGore = true;
#endif

	assert(RS.currentModel);
	assert(RS.currentModel->data.glm && RS.currentModel->data.glm->header);
	// back track and get the surfinfo struct for this surface
	mdxmSurface_t* surface =
		(mdxmSurface_t*)G2_FindSurface(RS.currentModel, RS.surfaceNum, RS.lod);
	mdxmHierarchyOffsets_t* surfIndexes = (mdxmHierarchyOffsets_t*)
		((byte*)RS.currentModel->data.glm->header + sizeof(mdxmHeader_t));
	mdxmSurfHierarchy_t* surfInfo = (mdxmSurfHierarchy_t*)
		((byte*)surfIndexes + surfIndexes->offsets[surface->thisSurfaceIndex]);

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
	if (!offFlags)
	{
		if (RS.cust_shader)
		{
			shader = RS.cust_shader;
		}
		else if (RS.skin)
		{
			// match the surface name to something in the skin file
#ifdef REND2_SP
			shader = R_GetShaderByHandle(surfInfo->shaderIndex);
#else
			shader = tr.defaultShader;
#endif
			// the names have both been lowercased
			const int j = G2_SkinEntryForSurface(RS.skin, surface->thisSurfaceIndex, surfInfo->name);
			if (j >= 0)
			{
				shader = (shader_t*)RS.skin->surfaces[j]->shader;
			}
		}
		else
		{
			shader = R_GetShaderByHandle(surfInfo->shaderIndex);
		}

		// Get dlightBits and Cubemap
		// (once per entity and view: they only depend on the entity, not the surface)
		if (!RS.lightsDone)
		{
			// scale the radius if needed
			const float largestScale = MAX(ent->e.modelScale[0], MAX(ent->e.modelScale[1], ent->e.modelScale[2]));
			const float radius = ent->e.radius * largestScale;
			RS.dlightBits = R_DLightsForPoint(ent->e.origin, radius);
			RS.cubemapIndex = R_CubemapForPoint(ent->e.origin);
			RS.lightsDone = true;
		}
		const int dlightBits = RS.dlightBits;
		const int cubemapIndex = RS.cubemapIndex;

		// don't add third_person objects if not viewing through a portal
		if (!RS.personalModel)
		{
			// set the surface info to point at the where the transformed bone
			// list is going to be for when the surface gets rendered out
			CRenderableSurface* newSurf = AllocGhoul2RenderableSurface();
			newSurf->vboMesh = &RS.currentModel->data.glm->vboModels[RS.lod].vboMeshes[RS.surfaceNum];
			assert(newSurf->vboMesh != NULL && RS.surfaceNum == surface->thisSurfaceIndex);
			newSurf->surfaceData = surface;
			newSurf->boneCache = RS.boneCache;
			newSurf->dlightBits = dlightBits;

			// render shadows? No stencil shadow volumes for Ghoul2 models in rend2 (DH 2026-10-25): the old test was
			// inverted (it asked for RF_NOSHADOW | RF_DEPTHHACK), so only menu models (RF_NOSHADOW) and first person
			// views got them, and rend2 builds the volumes from tess.xyz, which GPU-skinned surfaces don't fill. Result:
			// hard black shards over the menu character (SJE character creation, cg_shadows 2). Characters in a level
			// never got these volumes, so nothing changes there.
			newSurf->genShadows = qfalse;

			R_AddDrawSurf(
				(surfaceType_t*)newSurf,
				entityNum,
				(shader_t*)shader,
				RS.fogNum,
				qfalse,
				R_IsPostRenderEntity(ent),
				cubemapIndex);

#ifdef _G2_GORE
			if (RS.gore_set && drawGore)
			{
				int curTime = G2API_GetTime(tr.refdef.time);

				auto range = RS.gore_set->mGoreRecords.equal_range(RS.surfaceNum);
				CRenderableSurface* last = newSurf;
				for (auto& k = range.first; k != range.second;)
				{
					auto kcur = k;
					k++;

					R2GoreTextureCoordinates* tex = FindR2GoreRecord(kcur->second.mGoreTag);
					if (!tex ||	// it is gone, lets get rid of it
						(kcur->second.mDeleteTime &&
							curTime >= kcur->second.mDeleteTime)) // out of time
					{
						RS.gore_set->mGoreRecords.erase(kcur);
					}
					else if (tex->tex[RS.lod])
					{
						CRenderableSurface* newSurf2 = AllocGhoul2RenderableSurface();
						*newSurf2 = *newSurf;
						newSurf2->goreChain = 0;
						newSurf2->alternateTex = tex->tex[RS.lod];
						newSurf2->scale = 1.0f;
						newSurf2->fade = 1.0f;
						newSurf2->impactTime = 1.0f;  // done with
						int magicFactor42 = 500; // ms, impact time
						if (curTime > kcur->second.mGoreGrowStartTime &&
							curTime < (kcur->second.mGoreGrowStartTime + magicFactor42))
						{
							newSurf2->impactTime =
								float(curTime - kcur->second.mGoreGrowStartTime) /
								float(magicFactor42);  // linear
						}
#ifdef REND2_SP
						if (curTime < (*kcur).second.mGoreGrowEndTime)
						{
							newSurf2->scale = 1.0f / ((curTime - (*kcur).second.mGoreGrowStartTime) * (*kcur).second.mGoreGrowFactor + (*kcur).second.mGoreGrowOffset);
							if (newSurf2->scale < 1.0f)
							{
								newSurf2->scale = 1.0f;
							}
						}
#endif
						shader_t* gshader = nullptr;
						if (kcur->second.shader)
						{
							gshader = R_GetShaderByHandle(kcur->second.shader);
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
						R_AddDrawSurf(
							(surfaceType_t*)newSurf2,
							entityNum,
							gshader,
							RS.fogNum,
							qfalse,
							R_IsPostRenderEntity(ent),
							cubemapIndex);
					}
				}
			}
#endif
		}

		// No projection shadow surfaces in rend2: cg_shadows 3 uses the character shadow maps like 2 (the old path
		// only tagged menu models, and is why cg_shadows 3 used to be forced back to 2 at start up) (DH 2026-10-26)
	}

	// if we are turning off all descendants, then stop this recursion now
	if (offFlags & G2SURFACEFLAG_NODESCENDANTS)
	{
		return;
	}

	// now recursively call for the children
	for (i = 0; i < surfInfo->numChildren; i++)
	{
		RS.surfaceNum = surfInfo->childIndexes[i];
		RenderSurfaces(RS, ent, entityNum);
	}

#ifdef G2_PERFORMANCE_ANALYSIS
	G2Time_RenderSurfaces += G2PerformanceTimer_RenderSurfaces.End();
#endif
}

// build the used bone list so when doing bone transforms we can determine if we need to do it or not
void G2_ConstructUsedBoneList(CConstructBoneList& CBL)
{
	int	 		i = 0, j = 0;
	int			offFlags = 0;
	mdxmHeader_t* mdxm = CBL.currentModel->data.glm->header;

	// back track and get the surfinfo struct for this surface
#ifndef REND2_SP
	const mdxmSurface_t* surface = (mdxmSurface_t*)G2_FindSurface((void*)CBL.currentModel, CBL.surfaceNum, 0);
#else
	const mdxmSurface_t* surface = (mdxmSurface_t*)G2_FindSurface(CBL.currentModel, CBL.surfaceNum, 0);
#endif
	const mdxmHierarchyOffsets_t* surfIndexes = (mdxmHierarchyOffsets_t*)((byte*)mdxm + sizeof(mdxmHeader_t));
	const mdxmSurfHierarchy_t* surfInfo = (mdxmSurfHierarchy_t*)((byte*)surfIndexes + surfIndexes->offsets[surface->thisSurfaceIndex]);
	const model_t* mod_a = R_GetModelByHandle(mdxm->animIndex);
	mdxaHeader_t* mdxa = mod_a->data.gla;
	const mdxaSkelOffsets_t* offsets = (mdxaSkelOffsets_t*)((byte*)mdxa + sizeof(mdxaHeader_t));
	const mdxaSkel_t* skel = nullptr, * childSkel = nullptr;

	// see if we have an override surface in the surface list
	const surfaceInfo_t* surfOverride = G2_FindOverrideSurface(CBL.surfaceNum, CBL.rootSList);

	// really, we should use the default flags for this surface unless it's been overriden
	offFlags = surfInfo->flags;

	// set the off flags if we have some
	if (surfOverride)
	{
		offFlags = surfOverride->offFlags;
	}

	// if this surface is not off, add it to the shader render list
	if (!(offFlags & G2SURFACEFLAG_OFF))
	{
		int* bonesReferenced = (int*)((byte*)surface + surface->ofsBoneReferences);
		// now whip through the bones this surface uses
		for (i = 0; i < surface->numBoneReferences; i++)
		{
			int iBoneIndex = bonesReferenced[i];
			CBL.boneUsedList[iBoneIndex] = 1;

			// now go and check all the descendant bones attached to this bone and see if any have the always flag on them. If so, activate them
			skel = (mdxaSkel_t*)((byte*)mdxa + sizeof(mdxaHeader_t) + offsets->offsets[iBoneIndex]);

			// for every child bone...
			for (j = 0; j < skel->numChildren; j++)
			{
				// get the skel data struct for each child bone of the referenced bone
				childSkel = (mdxaSkel_t*)((byte*)mdxa + sizeof(mdxaHeader_t) + offsets->offsets[skel->children[j]]);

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
				if (CBL.boneUsedList[iParentBone])	// no need to go higher
					break;
				CBL.boneUsedList[iParentBone] = 1;
				skel = (mdxaSkel_t*)((byte*)mdxa + sizeof(mdxaHeader_t) + offsets->offsets[iParentBone]);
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

// sort all the ghoul models in this list so if they go in reference order.
// This will ensure the bolt on's are attached to the right place on the
// previous model, since it ensures the model being attached to is built and
// rendered first.
// NOTE!! This assumes at least one model will NOT have a parent. If it does -
// we are screwed
static void G2_Sort_Models(CGhoul2Info_v& ghoul2, int* const modelList, int modelListCapacity, int* const modelCount)
{
	*modelCount = 0;

	if (modelListCapacity < ghoul2.size())
	{
		return;
	}

	// first walk all the possible ghoul2 models, and stuff the out array with
	// those with no parents
	for (int i = 0, numModels = ghoul2.size(); i < numModels; ++i)
	{
		CGhoul2Info& g2Info = ghoul2[i];

		// have a ghoul model here?
		if (g2Info.mModelindex == -1)
		{
			continue;
		}

		if (!g2Info.mValid)
		{
			continue;
		}

		// are we attached to anything?
		if (g2Info.mModelBoltLink == -1)
		{
			// no, insert us first
			modelList[(*modelCount)++] = i;
		}
	}

	int startPoint = 0;
	int endPoint = *modelCount;

	// now, using that list of parentless models, walk the descendant tree for
	// each of them, inserting the descendents in the list
	while (startPoint != endPoint)
	{
		for (int i = 0, numModels = ghoul2.size(); i < numModels; ++i)
		{
			CGhoul2Info& g2Info = ghoul2[i];

			// have a ghoul model here?
			if (g2Info.mModelindex == -1)
			{
				continue;
			}

			if (!g2Info.mValid)
			{
				continue;
			}

			// what does this model think it's attached to?
			if (g2Info.mModelBoltLink == -1)
			{
				continue;
			}

			int boltTo = (g2Info.mModelBoltLink >> MODEL_SHIFT) & MODEL_AND;

			// is it any of the models we just added to the list?
			for (int j = startPoint; j < endPoint; ++j)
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

		// update start and end points
		startPoint = endPoint;
		endPoint = *modelCount;
	}
}

static void* G2_FindSurface_BC(const model_s* mod, int index, int lod)
{
	mdxmHeader_t* mdxm = mod->data.glm->header;
	assert(mod);
	assert(mdxm);

	// point at first lod list
	byte* current = (byte*)((intptr_t)mdxm + (intptr_t)mdxm->ofsLODs);
	int i = 0;

	//walk the lods
	assert(lod >= 0 && lod < mdxm->numLODs);
	for (i = 0; i < lod; i++)
	{
		mdxmLOD_t* lodData = (mdxmLOD_t*)current;
		current += lodData->ofsEnd;
	}

	// avoid the lod pointer data structure
	current += sizeof(mdxmLOD_t);

	mdxmLODSurfOffset_t* indexes = (mdxmLODSurfOffset_t*)current;
	// we are now looking at the offset array
	assert(index >= 0 && index < mdxm->numSurfaces);
	current += indexes->offsets[index];

	return (void*)current;
}

// We've come across a surface that's designated as a bolt surface, process it and put it in the appropriate bolt place
static void G2_ProcessSurfaceBolt2(CBoneCache& boneCache, const mdxmSurface_t* surface, int boltNum, boltInfo_v& boltList, const surfaceInfo_t* surfInfo, const model_t* mod, mdxaBone_t& retMatrix)
{
	float pTri[3][3]{};

	// now there are two types of tag surface - model ones and procedural
	// generated types - lets decide which one we have here.
	if (surfInfo && surfInfo->offFlags == G2SURFACEFLAG_GENERATED)
	{
		const int surfNumber = surfInfo->genPolySurfaceIndex & 0x0ffff;
		const int polyNumber = (surfInfo->genPolySurfaceIndex >> 16) & 0x0ffff;

		// find original surface our original poly was in.
		const mdxmSurface_t* originalSurf =
			(mdxmSurface_t*)G2_FindSurface_BC(mod, surfNumber, surfInfo->genLod);
		const mdxmTriangle_t* originalTriangleIndexes =
			(mdxmTriangle_t*)((byte*)originalSurf + originalSurf->ofsTriangles);

		// get the original polys indexes
		const int index0 = originalTriangleIndexes[polyNumber].indexes[0];
		const int index1 = originalTriangleIndexes[polyNumber].indexes[1];
		const int index2 = originalTriangleIndexes[polyNumber].indexes[2];

		// decide where the original verts are
		const mdxmVertex_t* surfVerts =
			(mdxmVertex_t*)((byte*)originalSurf + originalSurf->ofsVerts);
		const mdxmVertex_t* verts[3] = {
			surfVerts + index0,
			surfVerts + index1,
			surfVerts + index2
		};

		// clear out the triangle verts to be
		VectorClear(pTri[0]);
		VectorClear(pTri[1]);
		VectorClear(pTri[2]);
		const int* piBoneReferences =
			(int*)((byte*)originalSurf + originalSurf->ofsBoneReferences);

		for (int i = 0; i < 3; ++i)
		{
			// now go and transform just the points we need from the surface that
			// was hit originally
			const int iNumWeights = G2_GetVertWeights(verts[i]);
			float fTotalWeight = 0.0f;
			for (int k = 0; k < iNumWeights; k++)
			{
				const int iBoneIndex = G2_GetVertBoneIndex(verts[i], k);
				const float fBoneWeight = G2_GetVertBoneWeight(
					verts[i], k, fTotalWeight, iNumWeights);
				const mdxaBone_t& bone = boneCache.Eval(piBoneReferences[iBoneIndex]);

				pTri[i][0] += fBoneWeight *
					(DotProduct(bone.matrix[0], verts[i]->vertCoords) + bone.matrix[0][3]);
				pTri[i][1] += fBoneWeight *
					(DotProduct(bone.matrix[1], verts[i]->vertCoords) + bone.matrix[1][3]);
				pTri[i][2] += fBoneWeight *
					(DotProduct(bone.matrix[2], verts[i]->vertCoords) + bone.matrix[2][3]);
			}
		}

		const float baryCentricK =
			1.0f - (surfInfo->genBarycentricI + surfInfo->genBarycentricJ);

		// now we have the model transformed into model space, now generate an origin.
		for (int i = 0; i < 3; ++i)
		{
			retMatrix.matrix[i][3] =
				(pTri[0][i] * surfInfo->genBarycentricI) +
				(pTri[1][i] * surfInfo->genBarycentricJ) +
				(pTri[2][i] * baryCentricK);
		}

		// generate a normal to this new triangle
		vec3_t vec0, vec1;
		VectorSubtract(pTri[0], pTri[1], vec0);
		VectorSubtract(pTri[2], pTri[1], vec1);

		vec3_t normal;
		CrossProduct(vec0, vec1, normal);
		VectorNormalize(normal);

		// forward vector
		retMatrix.matrix[0][0] = normal[0];
		retMatrix.matrix[1][0] = normal[1];
		retMatrix.matrix[2][0] = normal[2];

		// up will be towards point 0 of the original triangle.
		// so lets work it out. Vector is hit point - point 0
		vec3_t up{};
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
		vec3_t right;
		CrossProduct(normal, up, right);

		// that's the up vector
		retMatrix.matrix[0][2] = right[0];
		retMatrix.matrix[1][2] = right[1];
		retMatrix.matrix[2][2] = right[2];
	}
	// no, we are looking at a normal model tag
	else
	{
		// whip through and actually transform each vertex
		const mdxmVertex_t* v =
			(const mdxmVertex_t*)((byte*)surface + surface->ofsVerts);
		const int* piBoneReferences =
			(const int*)((byte*)surface + surface->ofsBoneReferences);
		for (int j = 0; j < 3; j++)
		{
			VectorClear(pTri[j]);

			const int iNumWeights = G2_GetVertWeights(v);
			float fTotalWeight = 0.0f;
			for (int k = 0; k < iNumWeights; k++)
			{
				const int iBoneIndex = G2_GetVertBoneIndex(v, k);
				const float fBoneWeight =
					G2_GetVertBoneWeight(v, k, fTotalWeight, iNumWeights);
				const mdxaBone_t& bone = boneCache.Eval(piBoneReferences[iBoneIndex]);

				pTri[j][0] += fBoneWeight *
					(DotProduct(bone.matrix[0], v->vertCoords) + bone.matrix[0][3]);
				pTri[j][1] += fBoneWeight *
					(DotProduct(bone.matrix[1], v->vertCoords) + bone.matrix[1][3]);
				pTri[j][2] += fBoneWeight *
					(DotProduct(bone.matrix[2], v->vertCoords) + bone.matrix[2][3]);
			}

			v++;
		}

		// clear out used arrays
		vec3_t axes[3] = {};
		vec3_t sides[3] = {};

		// work out actual sides of the tag triangle
		for (int j = 0; j < 3; j++)
		{
			sides[j][0] = pTri[(j + 1) % 3][0] - pTri[j][0];
			sides[j][1] = pTri[(j + 1) % 3][1] - pTri[j][1];
			sides[j][2] = pTri[(j + 1) % 3][2] - pTri[j][2];
		}

		// do math trig to work out what the matrix will be from this
		// triangle's translated position
		VectorNormalize2(sides[iG2_TRISIDE_LONGEST], axes[0]);
		VectorNormalize2(sides[iG2_TRISIDE_SHORTEST], axes[1]);

		// project shortest side so that it is exactly 90 degrees to the longer
		// side
		float d = DotProduct(axes[0], axes[1]);
		VectorMA(axes[0], -d, axes[1], axes[0]);
		VectorNormalize2(axes[0], axes[0]);

		CrossProduct(sides[iG2_TRISIDE_LONGEST], sides[iG2_TRISIDE_SHORTEST], axes[2]);
		VectorNormalize2(axes[2], axes[2]);

		// set up location in world space of the origin point in out going
		// matrix
		retMatrix.matrix[0][3] = pTri[MDX_TAG_ORIGIN][0];
		retMatrix.matrix[1][3] = pTri[MDX_TAG_ORIGIN][1];
		retMatrix.matrix[2][3] = pTri[MDX_TAG_ORIGIN][2];

		// copy axis to matrix - do some magic to orient minus Y to positive X
		// and so on so bolt on stuff is oriented correctly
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

	CBoneCache& boneCache = *ghoul2.mBoneCache;
	assert(boneCache.mod);

	boltInfo_v& boltList = ghoul2.mBltlist;
	if (boltList.empty() || boltNum >= boltList.size())
	{
		retMatrix = identityMatrix;
		return;
	}

	boltInfo_t& bolt = boltList[boltNum];
	int boltBone = bolt.boneNumber;
	int boltSurface = bolt.surfaceNumber;

	if (boltBone >= 0)
	{
		mdxaSkelOffsets_t* offsets =
			(mdxaSkelOffsets_t*)((byte*)boneCache.header + sizeof(mdxaHeader_t));
		mdxaSkel_t* skel =
			(mdxaSkel_t*)((byte*)offsets + offsets->offsets[boltBone]);

		if (ghoul2.mFlags & GHOUL2_BOLTS_AS_DRAWN)
		{
			const mdxaBone_t drawn = boneCache.EvalDrawn(boltBone, G2_SmoothFactor(ghoul2, ghoul2.mBlist, boneCache.incomingTime));
			Mat3x4_Multiply(&retMatrix, &drawn, &skel->BasePoseMat);
			return;
		}
		Mat3x4_Multiply(
			&retMatrix,
			(mdxaBone_t*)&boneCache.EvalUnsmooth(boltBone),
			&skel->BasePoseMat);
	}
	else if (boltSurface >= 0)
	{
		const surfaceInfo_t* surfInfo = nullptr;
		for (const surfaceInfo_t& t : ghoul2.mSlist)
		{
			if (t.surface == boltSurface)
			{
				surfInfo = &t;
			}
		}

		mdxmSurface_t* surface = nullptr;
		if (!surfInfo)
		{
			surface = (mdxmSurface_t*)G2_FindSurface_BC(
				boneCache.mod, boltSurface, 0);
		}

		if (!surface && surfInfo && surfInfo->surface < 10000)
		{
			surface = (mdxmSurface_t*)G2_FindSurface_BC(
				boneCache.mod, surfInfo->surface, 0);
		}

		G2_ProcessSurfaceBolt2(
			boneCache,
			surface,
			boltNum,
			boltList,
			surfInfo,
			(model_t*)boneCache.mod,
			retMatrix);
	}
	else
	{
		// we have a bolt without a bone or surface, not a huge problem but we
		// ought to at least clear the bolt matrix
		retMatrix = identityMatrix;
	}
}

static void RootMatrix(CGhoul2Info_v& ghoul2, const int time, const vec3_t scale, mdxaBone_t& retMatrix)
{
	for (int i = 0, numModels = ghoul2.size(); i < numModels; ++i)
	{
		if (ghoul2[i].mModelindex == -1 || !ghoul2[i].mValid)
		{
			continue;
		}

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

			retMatrix = tempMatrix * identityMatrix;
			return;
		}
	}

	retMatrix = identityMatrix;
}

/*
==============
R_AddGHOULSurfaces
==============
*/

#ifdef REND2_RENDMD
// RendSJE: where a character's head, trunk, knees and feet are, for its soft shadow (tr_aaa.cpp)
static void AAA_AddBody(CGhoul2Info& g2, const trRefEntity_t* ent)
{
	static const struct { const char* name; float r; } part[8] = { { "cranium", 6.0f }, { "thoracic", 10.0f }, { "pelvis", 9.5f }, { "ltibia", 5.5f }, { "rtibia", 5.5f }, { "ltalus", 5.0f }, { "rtalus", 5.0f }, { "lower_lumbar", 9.5f } };
	static const mdxaHeader_t* known = nullptr;
	static int bone[8];
	const mdxaHeader_t* h = g2.aHeader;
	if (!g2.mBoneCache || !h)
		return;
	const mdxaSkelOffsets_t* off = (const mdxaSkelOffsets_t*)((const byte*)h + sizeof(mdxaHeader_t));
	auto skel = [&](int i) { return (const mdxaSkel_t*)((const byte*)h + sizeof(mdxaHeader_t) + off->offsets[i]); };
	if (h != known)
	{
		known = h;
		for (int k = 0; k < 8; k++)
		{
			bone[k] = -1;
			for (int i = 0; i < h->numBones; i++)
				if (!Q_stricmp(skel(i)->name, part[k].name)) { bone[k] = i; break; }
		}
	}
	if (bone[2] < 0)
		return;	// not a figure
	vec4_t sp[8];
	int n = 0;
	const float sc = ent->e.modelScale[2] > 0.0f ? ent->e.modelScale[2] : 1.0f;
	for (int k = 0; k < 8; k++)
	{
		if (bone[k] < 0) continue;
		const mdxaBone_t& m = g2.mBoneCache->EvalRender(bone[k]);
		const mdxaBone_t& b = skel(bone[k])->BasePoseMat;
		vec3_t p;
		for (int i = 0; i < 3; i++)
			p[i] = m.matrix[i][0] * b.matrix[0][3] + m.matrix[i][1] * b.matrix[1][3] + m.matrix[i][2] * b.matrix[2][3] + m.matrix[i][3];
		for (int i = 0; i < 3; i++)
			sp[n][i] = ent->e.origin[i] + p[0] * ent->e.axis[0][i] + p[1] * ent->e.axis[1][i] + p[2] * ent->e.axis[2][i];
		sp[n++][3] = part[k].r * sc;
	}
	R_AAA_Body(sp[n > 2 ? 2 : 0], sp, n);
}

#endif /* REND2_RENDMD */
void R_AddGhoulSurfaces(trRefEntity_t* ent, int entityNum)
{
#ifdef G2_PERFORMANCE_ANALYSIS
	G2PerformanceTimer_R_AddGHOULSurfaces.Start();
#endif

	CGhoul2Info_v& ghoul2 = *((CGhoul2Info_v*)ent->e.ghoul2);

	if (!ghoul2.IsValid())
	{
		return;
	}

	// if we don't want server ghoul2 models and this is one, or we just don't
	// want ghoul2 models at all, then return
	if (r_noServerGhoul2->integer)
	{
		return;
	}

	if (!G2_SetupModelPointers(ghoul2))
	{
		return;
	}

	int currentTime = G2API_GetTime(tr.refdef.time);

	// cull the entire model if merged bounding box of both frames is outside
	// the view frustum.
	int cull = R_GCullModel(ent);
	if (cull == CULL_OUT)
	{
		return;
	}

#ifdef REND2_RENDMD
	if ((tr.viewParms.flags & VPF_DEPTHSHADOW) && ent->e.shaderRGBA[3] < 255 && R_IsHologram(ent))
		return;	// light throws no shadow

#endif /* REND2_RENDMD */
	HackadelicOnClient = true;

	// don't add third_person objects if not in a portal
	qboolean personalModel = (qboolean)(
		(ent->e.renderfx & RF_THIRD_PERSON) &&
		!(tr.viewParms.isPortal ||
			(tr.viewParms.flags & VPF_DEPTHSHADOW)));

	int modelList[256]{};
	assert(ghoul2.size() < ARRAY_LEN(modelList));
	modelList[255] = 548;

	// see if we are in a fog volume
	int fogNum = R_GComputeFogNum(ent);

	// order sort the ghoul 2 models so bolt ons get bolted to the right model
	int modelCount = 0;
	G2_Sort_Models(ghoul2, modelList, ARRAY_LEN(modelList), &modelCount);
	assert(modelList[255] == 548);

#ifdef _G2_GORE
	if (goreShader == -1)
	{
		goreShader = RE_RegisterShader("gfx/damage/burnmark1");
	}
#endif

	// walk each possible model for this entity and try rendering it out
	for (int j = 0; j < modelCount; ++j)
	{
		CGhoul2Info& g2Info = ghoul2[modelList[j]];

		if (!g2Info.mValid)
		{
			continue;
		}

		if ((g2Info.mFlags & (GHOUL2_NOMODEL | GHOUL2_NORENDER)) != 0)
		{
			continue;
		}

		// figure out whether we should be using a custom shader for this model
		skin_t* skin = nullptr;
		shader_t* cust_shader = nullptr;

		if (ent->e.customShader)
		{
			cust_shader = R_GetShaderByHandle(ent->e.customShader);
		}
		else
		{
			cust_shader = nullptr;
#ifndef REND2_SP
			// figure out the custom skin thing
			if (g2Info.mCustomSkin)
			{
				skin = R_GetSkinByHandle(g2Info.mCustomSkin);
			}
			else
#endif
				if (ent->e.customSkin)
				{
					skin = R_GetSkinByHandle(ent->e.customSkin);
				}
				else if (g2Info.mSkin > 0 && g2Info.mSkin < tr.numSkins)
				{
					skin = R_GetSkinByHandle(g2Info.mSkin);
				}
		}

		int whichLod = G2_ComputeLOD(ent, g2Info.currentModel, g2Info.mLodBias);
		// SJE (r_meshClothShadowLod bit 1): a shadow map view picks its own level of detail of the model, by its own
		// projection, and each level has its own mesh cloth: with sun shadows a cape was simulated once per level in
		// use, up to three times a frame (8 Vaders: 24 simulations). A character with mesh cloth is drawn into the
		// shadow maps at the level the scene's camera gives it: one cloth per character, and the shadow is that of
		// the mesh in view. Models without mesh cloth are not touched.
		if ((tr.viewParms.flags & VPF_DEPTHSHADOW) && g2Info.currentModel && g2Info.currentModel->numLods >= 2
			&& r_meshCloth && r_meshCloth->integer && MC_ShadowLodBit(1))
		{
			const int camLod = G2_ComputeLOD(ent, g2Info.currentModel, g2Info.mLodBias, true);
			if (camLod != whichLod && MC_ModelHasCloth(g2Info.currentModel, camLod))
			{
				whichLod = camLod;
			}
		}
		G2_FindOverrideSurface(-1, g2Info.mSlist); //reset the quick surface override lookup;

#ifdef _G2_GORE
		CGoreSet* gore = nullptr;
		if (g2Info.mGoreSetTag)
		{
			gore = FindGoreSet(g2Info.mGoreSetTag);
			if (!gore) // my gore is gone, so remove it
			{
				g2Info.mGoreSetTag = 0;
			}
		}

		CRenderSurface RS(g2Info.mSurfaceRoot,
			g2Info.mSlist,
			cust_shader,
			fogNum,
			personalModel,
			g2Info.mBoneCache,
			ent->e.renderfx,
			skin,
			(model_t*)g2Info.currentModel,
			whichLod,
			g2Info.mBltlist,
			nullptr,
			gore);
#else
		CRenderSurface RS(g2Info.mSurfaceRoot,
			g2Info.mSlist,
			cust_shader,
			fogNum,
			personalModel,
			g2Info.mBoneCache,
			ent->e.renderfx,
			skin,
			(model_t*)g2Info.currentModel,
			whichLod,
			g2Info.mBltlist);
#endif
		if (!personalModel && (RS.renderfx & RF_SHADOW_PLANE))
		{
			RS.renderfx |= RF_NOSHADOW;
		}

		RenderSurfaces(RS, ent, entityNum);
#ifdef REND2_RENDMD
		if (!j && R_AAA() && !(tr.viewParms.flags & VPF_DEPTHSHADOW))
			AAA_AddBody(g2Info, ent);
#endif /* REND2_RENDMD */
	}

	HackadelicOnClient = false;

#ifdef G2_PERFORMANCE_ANALYSIS
	G2Time_R_AddGHOULSurfaces += G2PerformanceTimer_R_AddGHOULSurfaces.End();
#endif
}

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
G2_ConstructGhoulSkeleton
builds a complete skeleton for all ghoul models in a CGhoul2Info_v class
using LOD 0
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

	assert(ghoul2.size() <= ARRAY_LEN(modelList));
	modelList[255] = 548;

	if (checkForNewOrigin)
	{
		RootMatrix(ghoul2, frameNum, scale, rootMatrix);
	}
	else
	{
		rootMatrix = identityMatrix;
	}

	G2_Sort_Models(ghoul2, modelList, ARRAY_LEN(modelList), &modelCount);
	assert(modelList[255] == 548);

	for (int j = 0; j < modelCount; j++)
	{
		int i = modelList[j];
		CGhoul2Info& g2Info = ghoul2[i];

		if (!g2Info.mValid)
		{
			continue;
		}

		if (j && g2Info.mModelBoltLink != -1)
		{
			int	boltMod = (g2Info.mModelBoltLink >> MODEL_SHIFT) & MODEL_AND;
			int	boltNum = (g2Info.mModelBoltLink >> BOLT_SHIFT) & BOLT_AND;

			mdxaBone_t bolt;
			G2_GetBoltMatrixLow(ghoul2[boltMod], boltNum, scale, bolt);
			G2_TransformGhoulBones(
				g2Info.mBlist,
				bolt,
				g2Info,
				frameNum,
				checkForNewOrigin);
		}
		else
#ifdef _G2_LISTEN_SERVER_OPT
			if (g2Info.entityNum == ENTITYNUM_NONE || g2Info.mSkelFrameNum != frameNum)
#endif
			{
				G2_TransformGhoulBones(
					g2Info.mBlist,
					rootMatrix,
					g2Info,
					frameNum,
					checkForNewOrigin);
			}
	}

#ifdef G2_PERFORMANCE_ANALYSIS
	G2Time_G2_ConstructGhoulSkeleton += G2PerformanceTimer_G2_ConstructGhoulSkeleton.End();
#endif
}

static inline float G2_GetVertBoneWeightNotSlow(const mdxmVertex_t* pVert, const int iWeightNum)
{
	float fBoneWeight = 0.0f;

	int iTemp = pVert->BoneWeightings[iWeightNum];

	iTemp |= (pVert->uiNmWeightsAndBoneIndexes >> (iG2_BONEWEIGHT_TOPBITS_SHIFT + (iWeightNum * 2))) & iG2_BONEWEIGHT_TOPBITS_AND;

	fBoneWeight = fG2_BONEWEIGHT_RECIPROCAL_MULT * iTemp;

	return fBoneWeight;
}

/*
==============
Saber slice (Jedi Survivor style cuts), see tr_saberslice.h

rend2 skins on the GPU, so the per bone cut modes go to the shaders with the
bone matrices (2 bits per cut per bone) and the cut planes with the Entity
block. Returns false when this model isn't cut.
==============
*/
#include "tr_saberslice.h"

static bool RB_SliceFillBoneModes(const trRefEntity_t* ent, CGhoul2Info_v& ghoul2, CGhoul2Info& g2Info,
	int currentFrameNum, SkeletonBoneMatricesBlock& block)
{
	if (!R_SliceActive(ent->e) || ghoul2.size() < 1 || !ghoul2[0].mValid || !ghoul2[0].mBoneCache || !ghoul2[0].aHeader)
		return false;

	CBoneCache& mainBones = *ghoul2[0].mBoneCache;
	const sliceModes_t* m = R_SliceBuildModes(ent->e, mainBones, ghoul2[0].aHeader, currentFrameNum);
	if (!m)
		return false;

	memset(block.sliceModes, 0, sizeof(block.sliceModes));
	CBoneCache* bc = g2Info.mBoneCache;
	const int numBones = (int)bc->mBones.size() < MAX_G2_BONES ? (int)bc->mBones.size() : MAX_G2_BONES;

	if (bc == &mainBones)
	{
		for (int b = 0; b < numBones && b < m->numBones; b++)
		{
			uint32_t bits = 0;
			for (int c = 0; c < m->numCuts; c++)
				bits |= (uint32_t)(m->mode[c][b] & 3) << (c * 2);
			block.sliceModes[b >> 2] |= bits << ((b & 3) * 8);
		}
	}
	else
	{
		// a saber or gun bolted onto the model goes whole with one side
		const float boltPos[3] = { bc->rootMatrix.matrix[0][3], bc->rootMatrix.matrix[1][3], bc->rootMatrix.matrix[2][3] };
		unsigned char boltModes[MAX_SABER_SLICES] = {};
		R_SliceBoltOnModes(*m, mainBones, ghoul2[0].aHeader, boltPos, boltModes);
		uint32_t bits = 0;
		for (int c = 0; c < m->numCuts; c++)
			bits |= (uint32_t)(boltModes[c] & 3) << (c * 2);
		for (int b = 0; b < numBones; b++)
			block.sliceModes[b >> 2] |= bits << ((b & 3) * 8);
	}
	return true;
}

static void R_HolsteredSaber(const trRefEntity_t* ent, CGhoul2Info_v& ghoul2, int index, const trRefdef_t* rd);

void RB_TransformBones(const trRefEntity_t* ent, const trRefdef_t* refdef, int currentFrameNum, gpuFrame_t* frame)
{
	if (!ent->e.ghoul2 || !G2API_HaveWeGhoul2Models(*((CGhoul2Info_v*)ent->e.ghoul2)))
		return;

	CGhoul2Info_v& ghoul2 = *((CGhoul2Info_v*)ent->e.ghoul2);

	if (!ghoul2.IsValid())
		return;

	// if we don't want server ghoul2 models and this is one, or we just don't
	// want ghoul2 models at all, then return
	if (r_noServerGhoul2->integer)
	{
		return;
	}

	if (!G2_SetupModelPointers(ghoul2))
	{
		return;
	}

	int currentTime = G2API_GetTime(refdef->time);

	HackadelicOnClient = true;

	mdxaBone_t rootMatrix;
	RootMatrix(ghoul2, currentTime, ent->e.modelScale, rootMatrix);

	int modelList[256]{};
	assert((size_t)ghoul2.size() < ARRAY_LEN(modelList));
	modelList[255] = 548;

	// order sort the ghoul 2 models so bolt ons get bolted to the right model
	int modelCount = 0;
	G2_Sort_Models(ghoul2, modelList, ARRAY_LEN(modelList), &modelCount);
	assert(modelList[255] == 548);

	// construct a world matrix for this entity
	G2_GenerateWorldMatrix(ent->e.angles, ent->e.origin);

	// walk each possible model for this entity and try transforming all bones
	for (int j = 0; j < modelCount; ++j)
	{
		CGhoul2Info& g2Info = ghoul2[modelList[j]];

		if (!g2Info.mValid)
		{
			continue;
		}

		if ((g2Info.mFlags & (GHOUL2_NOMODEL | GHOUL2_NORENDER)) != 0)
		{
			continue;
		}

		if (j && g2Info.mModelBoltLink != -1)
		{
			int	boltMod = (g2Info.mModelBoltLink >> MODEL_SHIFT) & MODEL_AND;
			int	boltNum = (g2Info.mModelBoltLink >> BOLT_SHIFT) & BOLT_AND;

			mdxaBone_t bolt;
			G2_GetBoltMatrixLow(ghoul2[boltMod], boltNum, ent->e.modelScale, bolt);
			G2_TransformGhoulBones(g2Info.mBlist, bolt, g2Info, currentTime);
			R_HolsteredSaber(ent, ghoul2, modelList[j], refdef);
		}
		else
		{
			G2_TransformGhoulBones(g2Info.mBlist, rootMatrix, g2Info, currentTime);
			// saber slice: place the cuts (sent in bone space) on the skeleton we draw this frame,
			// before RB_UpdateEntityConstants sends the planes to the shaders
			if (&g2Info == &ghoul2[0] && g2Info.mBoneCache && g2Info.aHeader)
			{
				R_SliceResolvePlanes(const_cast<refEntity_t&>(ent->e), *g2Info.mBoneCache, g2Info.aHeader);
			}
		}

		CBoneCache* bc = g2Info.mBoneCache;
		if (bc->uboGPUFrame == currentFrameNum)
			return;

		for (int bone = 0; bone < (int)bc->mBones.size(); bone++)
		{
			const mdxaBone_t& b = bc->EvalRender(bone);
			Com_Memcpy(
				bc->boneMatrices + bone,
				&b, // the whole 3x4 matrix (was &b.matrix[0][0], same address)
				sizeof(mat3x4_t));
		}
		bc->uboOffset = -1;

		SkeletonBoneMatricesBlock bonesBlock = {};
		Com_Memcpy(
			bonesBlock.matrices,
			bc->boneMatrices,
			sizeof(mat3x4_t) * bc->mBones.size());

		// saber slice: a cut model also sends its per bone cut modes (needs the whole block)
		size_t bonesBlockSize = sizeof(mat3x4_t) * bc->mBones.size();
		if (RB_SliceFillBoneModes(ent, ghoul2, g2Info, currentFrameNum, bonesBlock))
			bonesBlockSize = sizeof(bonesBlock);

		int uboOffset = RB_AppendConstantsData(
			frame, &bonesBlock, bonesBlockSize);

		bc->uboOffset = uboOffset;
		bc->uboGPUFrame = currentFrameNum;

		if (!backEndData->cachePreviousFrameUbos)
		{
			bc->uboPreviousOffset = -1;
			continue;
		}

		if (frame->numCachedGhoulUboOffsets == MAX_GENTITIES)
		{
			ri.Printf(PRINT_DEVELOPER, "Too many ghoul2 models to cache, skipping now.\n");
		}
		else
		{
			frame->cachedGhoulUboOffsets[frame->numCachedGhoulUboOffsets].ghoulPointer = ent->e.ghoul2;
			frame->cachedGhoulUboOffsets[frame->numCachedGhoulUboOffsets].model = g2Info.mModel;
			frame->cachedGhoulUboOffsets[frame->numCachedGhoulUboOffsets].boltIndex = g2Info.mModelBoltLink;
			frame->cachedGhoulUboOffsets[frame->numCachedGhoulUboOffsets].boneUboOffset = uboOffset;
			frame->numCachedGhoulUboOffsets++;
		}

		int foundCache = -1;
		for (int c = 0; c < backEndData->previousFrame->numCachedGhoulUboOffsets; c++)
		{
			ghoul2UboCache_t* currentCache = &backEndData->previousFrame->cachedGhoulUboOffsets[c];
			if (currentCache->ghoulPointer != ent->e.ghoul2)
				continue;
			if (currentCache->model != g2Info.mModel)
				continue;
			if (currentCache->boltIndex != g2Info.mModelBoltLink && foundCache == -1)
			{
				foundCache = c;
				continue;
			}
			foundCache = c;
			break;
		}

		if (foundCache == -1)
			bc->uboPreviousOffset = 0;
		else
			bc->uboPreviousOffset = backEndData->previousFrame->cachedGhoulUboOffsets[foundCache].boneUboOffset;
	}
}

int RB_GetBoneUboOffset(CRenderableSurface* surf)
{
	if (surf->boneCache)
		return surf->boneCache->uboOffset;
	else
		return -1;
}

int RB_GetPreviousBoneUboOffset(CRenderableSurface* surf)
{
	if (surf->boneCache)
		return surf->boneCache->uboPreviousOffset;
	else
		return -1;
}

void RB_SetBoneUboOffset(CRenderableSurface* surf, int offset, int currentFrameNum)
{
	surf->boneCache->uboOffset = offset;
	surf->boneCache->uboGPUFrame = currentFrameNum;
}

void RB_FillBoneBlock(CRenderableSurface* surf, mat3x4_t* outMatrices)
{
	Com_Memcpy(
		outMatrices,
		surf->boneCache->boneMatrices,
		sizeof(surf->boneCache->boneMatrices));
}

/*
==============
Mesh cloth (see code/rd-vanilla/tr_meshcloth.h)

rend2 skins Ghoul2 meshes on the GPU from a static vertex buffer. For a
cloth surface we skin it on the CPU, let the cloth module move the free
vertices, then upload the result into a per-character vertex buffer. Each
vertex is stored relative to one bone with weight 1 (position, normal and
tangent pre-multiplied by that bone's inverse), so the GPU skinning puts it
exactly where the simulation did and every rend2 shader keeps working.
==============
*/
void R_MeshClothLoadConfig()
{
	s_mcModelCloth.clear();
#ifndef REND2_RENDMD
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
#else /* REND2_RENDMD */
	// ext_data/meshcloth.dat (the game's list), then every ext_data/meshcloth/*.dat (add-on packs such as
	// the Battlefront II models' capes, so a pack adds its lines without replacing the game's list)
	std::string text;
	auto add = [&text](const char* path) {
		char* buf = nullptr;
		const long len = ri.FS_ReadFile(path, reinterpret_cast<void**>(&buf));
		if (len > 0 && buf)
		{
			text.append(buf, static_cast<size_t>(len));
			text += "\n";
			ri.FS_FreeFile(buf);
		}
	};
	add("ext_data/meshcloth.dat");
	int numFiles = 0;
	char** files = ri.FS_ListFiles("ext_data/meshcloth", ".dat", &numFiles);
	for (int i = 0; files && i < numFiles; i++)
	{
		add(va("ext_data/meshcloth/%s", files[i]));
	}
	if (files) ri.FS_FreeFileList(files);
	const int n = MC_LoadConfig(text.c_str());
	if (n > 0) ri.Printf(PRINT_ALL, "Mesh cloth: %d surface(s) from ext_data/meshcloth.dat + %d add-on file(s)\n", n, numFiles);
#endif /* REND2_RENDMD */
}

static void MC_FreeRend2Buffers();

// SJE (r_meshClothShadowLod bit 1): has this model mesh cloth? Asked once per model, by the surfaces of the given level
// (the one about to be drawn).
static bool MC_ModelHasCloth(const model_t* mod, const int lod)
{
	if (!mod || !mod->data.glm || !mod->data.glm->header)
	{
		return false;
	}
	const mdxmHeader_t* h = mod->data.glm->header;
	const auto found = s_mcModelCloth.find(mod);
	if (found != s_mcModelCloth.end() && found->second.header == h && !Q_stricmp(found->second.name, mod->name))
	{
		return found->second.has;
	}
	bool has = false;
	if (lod >= 0 && lod < h->numLODs)
	{
		const mdxmHierarchyOffsets_t* ho = reinterpret_cast<const mdxmHierarchyOffsets_t*>(reinterpret_cast<const byte*>(h) + sizeof(mdxmHeader_t));
		const byte* l = reinterpret_cast<const byte*>(h) + h->ofsLODs;
		for (int i = 0; i < lod; i++)
		{
			l += reinterpret_cast<const mdxmLOD_t*>(l)->ofsEnd;
		}
		const mdxmLODSurfOffset_t* lo = reinterpret_cast<const mdxmLODSurfOffset_t*>(l + sizeof(mdxmLOD_t));
		for (int i = 0; i < h->numSurfaces && !has; i++)
		{
			const mdxmSurface_t* surf = reinterpret_cast<const mdxmSurface_t*>(reinterpret_cast<const byte*>(lo) + lo->offsets[i]);
			const mdxmSurfHierarchy_t* sh = reinterpret_cast<const mdxmSurfHierarchy_t*>(reinterpret_cast<const byte*>(ho) + ho->offsets[i]);
			has = MC_IsClothSurface(surf, mod->name[0] ? mod->name : h->name, sh->name, h->name);
		}
	}
	mcModelCloth_t& e = s_mcModelCloth[mod];
	Q_strncpyz(e.name, mod->name, sizeof(e.name));
	e.header = h;
	e.has = has;
	return has;
}

void R_MeshClothShutdown()
{
	MC_Clear();
	MC_WindZonesClear();	// SJE r_meshClothFans: the zones belong to a map (the cgame sends them again)
	MC_FreeRend2Buffers();
	s_mcModelCloth.clear();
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
	return reinterpret_cast<const float(*)[4]>(static_cast<CBoneCache*>(ctx)->boneMatrices[boneIndex]);
}

// saber hilt colliders (r_meshClothHilt, r_meshClothHiltLen / HiltBack / HiltRadius), set up by MC_SolverParams
static cvar_t* mc_hilt = nullptr;
static cvar_t* mc_hiltLen = nullptr;
static cvar_t* mc_hiltBack = nullptr;
static cvar_t* mc_hiltRadius = nullptr;
static cvar_t* mc_fist = nullptr;	// SJE r_meshClothFist
static cvar_t* mc_subdivMean = nullptr;	// SJE r_meshClothSubdivMean (see MC_EdgePoint)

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

#ifndef REND2_SP
// The cloth's line traces (floor, walls, lee, blast). SP's renderer traces the server's world with its solid entities;
// MP's has the collision world only, so a cape on a lift, a bridge, a door or a func_static floor fell through it (and
// walls of brush entities did not hold it). Here: the world, then the brush models of this view - doors, lifts, movers,
// drawn where the game put them - each traced in its own frame and combined as the server combines entities.
static void MC_SceneTrace(trace_t* tr, const vec3_t start, const vec3_t end)
{
	ri.CM_BoxTrace(tr, start, end, vec3_origin, vec3_origin, 0, CONTENTS_SOLID, qfalse);
	const trRefdef_t& fd = backEnd.refdef;
	if (tr->allsolid || !fd.entities)
	{
		return;
	}
	vec3_t lo, hi;
	for (int k = 0; k < 3; k++)
	{
		lo[k] = start[k] < end[k] ? start[k] : end[k];
		hi[k] = start[k] < end[k] ? end[k] : start[k];
	}
	for (int i = 0; i < fd.num_entities; i++)
	{
		const trRefEntity_t* e = &fd.entities[i];
		if (e->e.reType != RT_MODEL || e->e.ghoul2)
		{
			continue;
		}
		const model_t* m = R_GetModelByHandle(e->e.hModel);
		if (!m || m->type != MOD_BRUSH || !m->data.bmodel || m->name[0] != '*' || strchr(m->name, '-'))
		{
			continue;	// (a misc_bsp instance's models are not in the collision map)
		}
		const int clip = atoi(m->name + 1);
		if (clip <= 0)
		{
			continue;
		}
		const float* b0 = m->data.bmodel->bounds[0];
		const float* b1 = m->data.bmodel->bounds[1];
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
#endif // !REND2_SP

// MC_Blast (meshcloth_blast): is the line between an explosion and a character's cloth clear of walls?
// A blast centre inside a wall (impact points sit on surfaces) counts as clear.
bool R_MeshClothVisible(const float from[3], const float to[3])
{
	if (!tr.world)
	{
		return true;
	}
	trace_t trc;
#ifdef REND2_SP
	ri.SV_Trace(&trc, from, nullptr, nullptr, to, ENTITYNUM_NONE, CONTENTS_SOLID, G2_NOCOLLIDE, 0);
#else
	MC_SceneTrace(&trc, from, to);
#endif
	return trc.startsolid || trc.fraction >= 0.99f;
}

// R_IsOutside on a map without weather brushes (tr_weather.cpp): open sky straight above the point - nothing solid
// up to the sky, or the sky surface itself. The same test as MP's game (bg_weather.c BG_WeatherPointOutside), with
// the world and the solid entities - SP: the server's, MP: the brush models of this view (a roof can be a func_static).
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
#ifdef REND2_SP
			ri.SV_Trace(&trc, start, nullptr, nullptr, end, ENTITYNUM_NONE, CONTENTS_SOLID, G2_NOCOLLIDE, 0);
#else
			MC_SceneTrace(&trc, start, end);
#endif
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

// r_meshClothWeatherWind: the map's weather wind (tr.weatherSystem: constant wind and wind zones) blows
// the cloth too, outside only. 1 = as the weather says, other values scale it, 0 = off.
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

static cvar_t* MC_ClothCvar(const char* name, const char* value, const char* desc)
{
#ifdef REND2_SP
	return ri.Cvar_Get(name, value, CVAR_ARCHIVE_ND);
#else
	return ri.Cvar_Get(name, value, CVAR_ARCHIVE_ND, desc);
#endif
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
//  r_meshClothShadowLod 3 = with shadow maps: 1 = a character with cloth casts its shadow with the mesh the camera
//                       sees (one cloth simulation per character), 2 = the cloth's distance bands work with
//                       shadows on, 3 = both, 0 = off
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
static int MC_ThreadMode();
// SJE r_meshClothSettleCut: every view of the level, once a frame, before its cloth is prepared (see MC_ViewCut).
// 1 = cloth that starts over in the frame of a camera cut settles at once (0 = spread over the next frames there too)
static void MC_NoteView(const trRefdef_t& fd)
{
	static cvar_t* cv = nullptr;
	if (!cv)
	{
		cv = MC_ClothCvar("r_meshClothSettleCut", "1", "Mesh cloth that starts over in the frame of a camera cut settles at once (0 = over the next frames there too)");
	}
	if (fd.rdflags & RDF_NOWORLDMODEL)
	{
		return;
	}
	MC_ViewCut(tr.frameCount, fd.time, fd.vieworg, fd.viewaxis[0], cv ? cv->integer : 1, MC_ThreadMode() > 0 ? R_RenderJobThreads() : 1);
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
		xp = MC_ClothCvar("r_meshClothXPBD", "1", "Mesh cloth solver: 1 XPBD (stiffness independent of substeps), 0 old projection");
		xi = MC_ClothCvar("r_meshClothXPBDIter", "1", "Mesh cloth XPBD solver passes per substep (1-8)");
		fr = MC_ClothCvar("r_meshClothFriction", "1", "Scales mesh cloth friction on the body and floor (0 frictionless)");
		li = MC_ClothCvar("r_meshClothLift", "-2", "How high mesh cloth may rise above its attached edge: -2 per surface, -1 no limit, N units");
		ec = MC_ClothCvar("r_meshClothEdgeCol", "1", "Mesh cloth edges collide with arms, fists and saber hilts (1 on, 0 off)");
		fc = MC_ClothCvar("r_meshClothFaceCol", "1", "Mesh cloth triangles collide with the whole body (1 on, 0 off)");
		dq = MC_ClothCvar("r_meshClothDragQuad", "0.025", "Mesh cloth air resistance that grows with the square of the speed (capes stream out when running); 0 off");
		ly = MC_ClothCvar("r_meshClothLayers", "1", "A character's mesh cloth layers keep their order (a cape stays over a robe); 0 off, 2 without the body tests (comparison)");
		bcr = MC_ClothCvar("r_meshClothBodyCarry", "1", "The mesh cloth is carried along with the body's own fast travel inside its animation (the landing of a jump); 0 off");
		lsl = MC_ClothCvar("r_meshClothLiftSlope", "0.3", "The mesh cloth's lift limit drops by this much per unit of cloth length from the attached edge (no flat sheet at shoulder height in a jump); 0 level");
		lai = MC_ClothCvar("r_meshClothLiftAir", "1", "Air from below (a fall, an updraft) and strong wind open the mesh cloth's lift limit behind the attached edge, so a cape's hem may flip up; 0 closed");
		twf = MC_ClothCvar("r_meshClothTwistFree", "540", "Degrees per second of the body's turn the mesh cloth lags by itself; a faster turn's excess is carried along");
		twl = MC_ClothCvar("r_meshClothTwistLag", "20", "Degrees the mesh cloth may trail behind a fast turn before it is carried along; under 0 at once, wherever the cloth is");
		twc = MC_ClothCvar("r_meshClothTwistCarry", "1", "The part of a fast turn's excess the mesh cloth is carried along by; 0 none");
		brz = MC_ClothCvar("r_meshClothBreeze", "1", "A light, slowly wandering breeze sways hanging mesh cloth near the camera (strength); 0 off");
		bil = MC_ClothCvar("r_meshClothBillow", "1", "Mesh cloth fills out in the air stream of its wearer's travel, most a third of the way down its length (strength); 0 off");
		wna = MC_ClothCvar("r_meshClothWornAir", "0.25", "Mesh cloth worn round the body (a robe, a skirt) catches at most this part of the travel wind; 1 = all of it, as before");
		wnw = MC_ClothCvar("r_meshClothWornWind", "1", "Mesh cloth worn round the body (a robe, a skirt) catches up to this part of the WIND (weather, fans); its share rises from r_meshClothWornAir with the wind's part of the air against the wearer (0 = as r_meshClothWornAir)");
		fct = MC_ClothCvar("r_meshClothFreeCut", "1", "A free mesh cloth cape (r_meshClothFree) keeps the cut it has while its wearer stands, instead of taking its lengths from the animated mesh of the moment: 1 = in wind, 2 = always (0 = as before)");
		shn = MC_ClothCvar("r_meshClothShown", "1", "Mesh cloth: what a character's skin has switched off takes no part - body shapes fitted to the switched-on surfaces only, hidden cloth holds no drawn cloth; 0 = as before");
		cfl = MC_ClothCvar("r_meshClothCarryFloor", "1", "Mesh cloth: the body carry takes worn cloth (a robe, a skirt, strips under it) down only as far as it has room above the floor, so it is not thrown out over the ground when its wearer drops into a crouch; 0 = as before");
		nro = MC_ClothCvar("r_meshClothNoRoom", "1", "Mesh cloth worn round the body (a robe, a skirt, strips under it) takes the shape its wearer's pose gives it while it has no room to hang (crouching, kneeling, sitting, lying); the value scales the pull, 0 = off");
		gmt = MC_ClothCvar("r_meshClothGarment", "1", "Mesh cloth: a body part that is itself a skirt (a tube round both legs that is not cloth, an inner robe) takes no part in the body fit - stiff, it swings with the legs and shook the cloth worn over it at a run; 0 = as before");
		shd = MC_ClothCvar("r_meshClothShoulders", "1", "Mesh cloth: the drawn cloth is kept over what the shoulder bones carry (no shoulder plate through a cape); 0 off");
		ova = MC_ClothCvar("r_meshClothOverArms", "1", "Mesh cloth: a cape or cloak (hanging from shoulder height) lies over arms and hands, e.g. a hand behind the back; 0 off");
		sl = MC_ClothCvar("r_meshClothSleep", "1", "Mesh cloth at rest sleeps until the pose, body, wind or a blast moves it (1 on, 0 off)");
		llie = MC_ClothCvar("r_meshClothLimbLie", "1", "Mesh cloth: cloth lying against a still arm is not thrown as gone through it (1 on, 0 off)");
		slsh = MC_ClothCvar("r_meshClothSleepShown", "1", "Mesh cloth: cloth the skin has switched off does not keep the cloth awake (1 on, 0 off)");
		ss = MC_ClothCvar("r_meshClothSelfSub", "1", "Mesh cloth self-collision in every substep with cloth-on-cloth friction (1 on, 0 once per step)");
		calm = MC_ClothCvar("r_meshClothCalm", "1", "Mesh cloth on a body that holds still comes to rest: self-collision pairs that shake lose their closing speed, points trembling in place count as at rest; 0 off");
		rst = MC_ClothCvar("r_meshClothRest", "1", "Mesh cloth lying on a body that holds still is left to rest by the triangle test (no throw back to the animated side for cloth draped round a shape, a collar not held off the arm further than the pose has it); 0 off");
		ese = MC_ClothCvar("r_meshClothEase", "1", "Mesh cloth: a point the shake watchdog let go comes back gently while the pose holds it still (no throw of several units every few seconds where two body shapes dispute a piece of cloth); 0 off");
		bm = MC_ClothCvar("r_meshClothBendModel", "0", "Mesh cloth bending: 0 bend links, 1 isometric (cotangent) bending");
		fb = MC_ClothCvar("r_meshClothFine", "2.5", "Mesh cloth: self-colliding cloth (a cape, a cloak) whose spacing (median edge length, units) is under this counts as fine: its loose sheets bend by their curvature (bend links hold less the finer the mesh is), the layer rule measures a heap pose by cloth area, and its self-collision keeps two points only as far apart as the pose lays them, a touching pair losing its closing speed; 0 off");
		ae = MC_ClothCvar("r_meshClothAero", "0", "Mesh cloth air: 0 per point, 1 per triangle (drag + lift)");
		mc_fist = MC_ClothCvar("r_meshClothFist", "1", "Mesh cloth: the fist shape lies along the hand (towards its finger bones), not along the forearm, so the fingers of a bent hand stay under a cape lying over it; 0 off");
		mc_subdivMean = MC_ClothCvar("r_meshClothSubdivMean", "1", "Mesh cloth drawn split (r_meshClothSubdiv): the new points take the mean of their edge's two normals - even shading on strips and sheared cloth; 0 = the curved patch's own normal, as before");
		mc_hilt = MC_ClothCvar("r_meshClothHilt", "1", "Saber hilts push mesh cloth (1 on, 0 off)");
		mc_hiltLen = MC_ClothCvar("r_meshClothHiltLen", "9", "Mesh cloth hilt collider length in front of the fist");
		mc_hiltBack = MC_ClothCvar("r_meshClothHiltBack", "4", "Mesh cloth hilt collider length behind the fist");
		mc_hiltRadius = MC_ClothCvar("r_meshClothHiltRadius", "1.6", "Mesh cloth hilt collider thickness");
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
			rsm = MC_ClothCvar("r_meshClothResume", "0", "Mesh cloth out of view for up to this many ms carries on where it was instead of settling anew; 0 off");
		}
		prm.resumeMs = rsm ? rsm->integer : 0;
	}
	{
		// SJE r_meshClothSettle: cloth that starts over settles a few steps per frame instead of all 40 in one frame
		// (this many per 16 ms for a cape of 200 points; 0 = all at once, as before). See mcParams_t::settle.
		static cvar_t* stl = nullptr;
		if (!stl)
		{
			stl = MC_ClothCvar("r_meshClothSettle", "4", "Mesh cloth that starts over settles this many steps per 16 ms (for a cape of 200 points) over the next frames; 0 = all at once in one frame");
		}
		prm.settle = stl ? stl->value : 0.0f;
		prm.settleJobs = MC_ThreadMode() > 0 ? R_RenderJobThreads() : 1;	// (r_meshClothThreads 0: all cloth on the main thread)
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
			ins = MC_ClothCvar("r_meshClothInside", "1", "In strong wind, loose layers the model has under worn cloth (tunic strips under a robe) stay inside it (0 off)");
		}
		prm.inside = ins->integer;
	}
	prm.sleep = sl ? sl->integer : 0;
	prm.limbLie = llie ? llie->integer : 1;
	{	// SJE r_meshClothBlastGain (MC_Blast, from the renderer commands; read here once a frame)
		static cvar_t* bgc = nullptr;
		if (!bgc)
		{
			bgc = MC_ClothCvar("r_meshClothBlastGain", "3", "Mesh cloth: how hard explosions blow capes and robes (3; 1 = the old strength, 0 = off)");
		}
		MC_SetBlastGain(bgc ? bgc->value : 3.0f);
	}
	{	// SJE r_meshClothArmGap
		static cvar_t* agc = nullptr;
		if (!agc)
		{
			agc = MC_ClothCvar("r_meshClothArmGap", "1", "1 = mesh cloth lines with 'armgap G' (a cloak over the arms) are kept G units further off the arms and pushed out harder; 0 = ignored");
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
		lw = MC_ClothCvar("r_meshClothLevelWind", "1", "Per-map cloth wind from ext_data/meshcloth_wind.dat (1 as written, 0 off)");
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
//  r_meshClothWeatherWind  the map's wind (tr.weatherSystem: constant wind and wind zones), outside only;
//                          fades in and out over ~0.4 s at a shelter edge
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
		bi = MC_ClothCvar("r_meshClothBreezeInside", "0", "0 = no breeze on mesh cloth where the map marks the character as inside (still air); 1 = breeze there too");
	}
	if (!(prm.breeze > 0.0f) || !bi || bi->value > 0.0f || !tr.world || (backEnd.refdef.rdflags & RDF_NOWORLDMODEL))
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
static void MC_ShapeScaleCvar()
{
	if (!s_mcShapeScaleCv)
	{
		s_mcShapeScaleCv = MC_ClothCvar("r_meshClothShapeScale", "1", "1 = the mesh cloth's body shapes follow a character drawn far off its size (Yoda); 0 = as before");
	}
}
static void MC_ShapeScale(const trRefEntity_t* ent, mcCapsule_t* c, const int n)
{
	const cvar_t* ss = s_mcShapeScaleCv;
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
	static cvar_t* cv = nullptr;
	static cvar_t* wa = nullptr;
	static cvar_t* ra = nullptr;
	if (!fl)
	{
		fl = MC_ClothCvar("r_meshClothFlutter", "0.35", "Wind ripples across mesh cloth: 0 even push .. 1 strong flapping");
		cv = MC_ClothCvar("r_meshClothWeatherWind", "1", "Weather wind blows mesh cloth (outside): 1 as the weather says, 0 off");
		wa = MC_ClothCvar("r_meshClothWater", "1", "Mesh cloth in water: drag and floating (strength, 0 off)");
		ra = MC_ClothCvar("r_meshClothRain", "1", "Mesh cloth soaks in the rain and gets heavier (strength, 0 off)");
	}
	prm.flutter = fl ? fl->value : 0.0f;

	if (!tr.world || !tr.weatherSystem || (backEnd.refdef.rdflags & RDF_NOWORLDMODEL))
	{
		return;
	}
	vec3_t pos;
	VectorCopy(ent->e.origin, pos);
	pos[2] += 32.0f;	// the body, not the floor it stands on
#ifndef REND2_RENDMD
	const bool outside = R_IsOutside(pos);
#else /* REND2_RENDMD */
	const bool outside = R_OUT_Map() ? !R_OUT_Inside(pos) : R_IsOutside(pos);
#endif /* REND2_RENDMD */

	float wetTarget = 0.0f;
	float waterZ = 0.0f;
	if (wa->value > 0.0f && MC_WaterHeight(ent->e.origin, &waterZ))
	{
		prm.water = 1;
		prm.waterZ = waterZ;
		prm.waterDrag = 6.0f * wa->value;
		wetTarget = 2.0f;
	}
	else if (ra->value > 0.0f && outside && tr.weatherSystem->weatherSlots[WEATHER_RAIN].active)
	{
		wetTarget = 1.0f;
	}
	float outsideF = 0.0f, wet = 0.0f;
	MC_WeatherState(key, timeMs, outside, wetTarget, &outsideF, &wet);
	prm.wet = ra->value > 0.0f ? wet * ra->value : 0.0f;

#ifdef REND2_RENDMD
	vec3_t air; float unsteady = 0.0f;
	if (cv->value > 0.0f && R_OUT_Wind(ent->e.origin, timeMs, air, &unsteady))
	{	// RendSJE, an open world: its own wind (outdoor.cfg)
		VectorMA(prm.wind, cv->value * outsideF, air, prm.wind);
		prm.gust = unsteady;
	}
#endif /* REND2_RENDMD */
	// SJE r_meshClothLevelWind: this map's own cloth wind (ext_data/meshcloth_wind.dat); "only" there = no weather wind
	if (MC_LevelWind(ent, key, timeMs, prm) || cv->value <= 0.0f)
	{
		return;
	}
	// SJE r_meshClothStrongWind (1 = on, 0 = off): strong wind, over MC_STRONG_WIND - where the game braces its characters
	// against it (R_GetWindGusting: over 1.0 here, in thousandths) - by the game's own outside test at the character's
	// origin (not 32 units up), standing, jumping or falling alike; at a strength the cloth takes without being torn into
	// strips (MC_StrongWindSpeed). Weaker wind stays as it was.
	static cvar_t* sw = nullptr;
	if (!sw)
	{
		sw = MC_ClothCvar("r_meshClothStrongWind", "1", "Strong weather wind (where characters brace against it) blows mesh cloth by the game's outside test, without tearing it (0 = as weak wind)");
	}
	const float mapSpeed = VectorLength(tr.weatherSystem->windDirection) * 1000.0f;
	if (sw->integer && mapSpeed > MC_STRONG_WIND)
	{
		vec3_t org;
		VectorCopy(ent->e.origin, org);
		// outside at the origin (the game's test) or at the shoulders, 32 units up: t1_rail's car interiors end at the
		// height of the car roofs, so on a roof the origin was inside (vanilla MC_WeatherWind)
		const float outG = MC_StrongWindOutside(key, timeMs, R_IsOutside(org) || outside);
		if (outG > 0.0f)
		{
			VectorMA(prm.wind, MC_StrongWindSpeed(mapSpeed, prm.wet) * cv->value * outG / mapSpeed * 1000.0f, tr.weatherSystem->windDirection, prm.wind);
		}
		return;
	}
	if (outsideF <= 0.0f)
	{
		return;
	}
	// rend2 keeps its wind in thousandths ("constantwind 0 900 0" is stored as 0 0.9 0, gusts go to 1.5):
	// back to units per second, the same strength as the vanilla renderer
	VectorMA(prm.wind, cv->value * outsideF * 1000.0f, tr.weatherSystem->windDirection, prm.wind);
}

// SJE r_meshClothFans: the air of the map's pushers - fans, jump pads, air streams - as the cgame told it (renderer
// command meshcloth_windzone, cg_clothFans): the zones this character's box touches, kept for a moment after it left
// them (tr_meshcloth.cpp MC_ZoneAir). No zones (most maps): nothing changes. Main thread.
static void MC_ZoneWind(const trRefEntity_t* ent, const void* key, const int timeMs, mcParams_t& prm)
{
	prm.zoneWind[0] = prm.zoneWind[1] = prm.zoneWind[2] = 0.0f;
	if (!tr.world || (backEnd.refdef.rdflags & RDF_NOWORLDMODEL))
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
		cc = MC_ClothCvar("r_meshClothCarried", "3", "Things a character carries drawn as models of their own (holstered guns): 1 = not taken for other characters, 2 = they push the cloth, 3 = both, 0 = off");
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
		const mdxmHeader_t* mdxm = (g2[0].currentModel->data.glm ? g2[0].currentModel->data.glm->header : nullptr);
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
		hp = MC_ClothCvar("r_holsterPhysics", "1", "A gun or a saber in its holster swings and the legs push it aside: 1 = on, 0 = off (fixed to the hip bone)");
	}
	return hp->integer && rd && !(rd->rdflags & RDF_NOWORLDMODEL);
}

// is this bolt of a character one of his saber holsters (on, before or behind a hip, on the back, on the chest)?
static bool MC_HolsterBolt(const CGhoul2Info& body, const int boltNum)
{
	const mdxmHeader_t* mdxm = body.currentModel && body.currentModel->data.glm ? body.currentModel->data.glm->header : nullptr;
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
	const mdxmHeader_t* mdxm = tool.currentModel->data.glm ? tool.currentModel->data.glm->header : nullptr;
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
		const mdxmHeader_t* mdxm = (g2[0].currentModel->data.glm ? g2[0].currentModel->data.glm->header : nullptr);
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
		oc = MC_ClothCvar("r_meshClothOthers", "1", "Characters close to each other push each other's mesh cloth (0 off; 2 bodies that lie or are cut too, as before)");
	}
	if (!oc->integer || (backEnd.refdef.rdflags & RDF_NOWORLDMODEL))
	{
		return 0;
	}
	if (!MC_CharactersListed(tr.frameCount))
	{
		static std::vector<float> origins, scales;	// SJE r_meshClothShapeScale: a nearby character's column follows its size
		origins.clear();
		scales.clear();
		for (int i = 0; i < backEnd.refdef.num_entities; i++)
		{
			const trRefEntity_t* e = &backEnd.refdef.entities[i];
			if (e->e.reType == RT_MODEL && e->e.ghoul2 && !MC_IsCarried((&backEnd.refdef), e) && MC_StandsThere(e, oc->integer))	// SJE r_meshClothCarried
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
		lc = MC_ClothCvar("r_meshClothLying", "1", "A dead body near a character is a shape its cloth lies on (its bones, posed as it is drawn): 1 = on, 0 = off (the cloth goes through bodies on the floor)");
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
		hc = MC_ClothCvar("r_meshClothHeld", "1", "Things bolted to a character (saber hilts, blasters) push its mesh cloth, shaped from their own mesh (1 on, 0 off)");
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
		const mdxmHeader_t* mdxm = held.currentModel->data.glm ? held.currentModel->data.glm->header : nullptr;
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
		bc = MC_ClothCvar("r_meshClothBlade", "1", "Lit lightsaber blades push mesh cloth (1 on, 0 off)");
	}
	if (!bc->integer)
	{
		return 0;
	}
	int n = 0;
	for (int i = 0; i < backEnd.refdef.num_entities && n < MC_MAX_BLADES; i++)
	{
		const trRefEntity_t* e = &backEnd.refdef.entities[i];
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
#ifdef REND2_SP
	ri.SV_Trace(&trc, from, nullptr, nullptr, to, ENTITYNUM_NONE, CONTENTS_SOLID, G2_NOCOLLIDE, 0);
#else
	MC_SceneTrace(&trc, from, to);
#endif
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
		ts = MC_ClothCvar("r_meshClothTailSide", "1", "Mesh cloth: with the back to a strong wind the cape goes off to one side (0 = it lies on the back, 2 = without the stronger push with a lit blade, for comparison)");
		// SJE r_meshClothAirFree (1 = on, 0 = off, between: part of it): moving air frees loose cloth (tr_meshcloth.cpp)
		af = MC_ClothCvar("r_meshClothAirFree", "1", "Mesh cloth: moving air (travel, a fall, wind) frees the cloth (0 = as before)");
		// SJE r_meshClothAirPhys (1 = on, 0 = the older air rules): the air's push by each point's own speed through it (tr_meshcloth.cpp)
		aph = MC_ClothCvar("r_meshClothAirPhys", "1", "Mesh cloth: the air acts on each point of cloth by its own speed through it and by how the cloth lies to it, and the cloth falls with the game's gravity (0 = the older air rules, with r_meshClothGravity)");
		// SJE r_meshClothFree: a cloth line's 'free F' counts - a free cape (tr_meshcloth.cpp, MC_CAPE_UMAX). 0 = ignored (as before),
		// 1 = free, 2 = calmer, 3 = heavier, 4 = free and it stands out in a fast turn, 5 = the same, stronger,
		// 6 = the physical cape (tr_meshcloth_cape.inl), for the lines with 'free 2' too (the default since 2026-12-22; it was 4)
		frc = MC_ClothCvar("r_meshClothFree", "6", "Mesh cloth: a cloth line's 'free' counts - a free cape (0 = ignored, 1 = free, 2 = calmer, 3 = heavier, 4 = free and it stands out in a fast turn, 5 = the same, stronger, 6 = the physical cape)");
		// SJE r_meshClothBackstop (1 = on, 0 = off): a cloth line's 'backstop D' counts - worn cloth stays in front of its animated place (tr_meshcloth.cpp)
		bks = MC_ClothCvar("r_meshClothBackstop", "1", "Mesh cloth: a cloth line's 'backstop' counts - worn cloth (a skirt round the hips) does not go behind its animated place into the body (0 = ignored)");
		// SJE r_meshClothWhirl (1 = on, 0 = off): in a turn that goes on round and round the cape is not flung out level (tr_meshcloth.cpp)
		// (2 = only the frame 'damp' works in goes round with him; the cloth feels all of the whirl)
		whl = MC_ClothCvar("r_meshClothWhirl", "1", "Mesh cloth: in a turn that goes on round and round (circling, a spin) the cape streams as in a run and is not flung out level (0 = off, 2 = it feels all of the whirl, only the damping goes round with its wearer)");
		// SJE r_meshClothTurnCalm (1 = on, 0 = off): the cape is not whipped round with fast turns of the shoulders (tr_meshcloth.cpp)
		// (2 = on, with the turn measured as before: a tremble of the shoulders counts as a turn - for comparison)
		tcm = MC_ClothCvar("r_meshClothTurnCalm", "1", "Mesh cloth: while the shoulders turn faster than a person can, the cape is not whipped round after them (0 = off, 2 = older measure for comparison)");
		// SJE r_meshClothDampLag (seconds; 0 = off): the frame 'damp' works in follows the character's speed with a lag (tr_meshcloth.cpp)
		dl = MC_ClothCvar("r_meshClothDampLag", "0.3", "Mesh cloth: seconds the frame 'damp' works in lags the character's speed: the cape swings out after a stop (0 = off)");
		// SJE r_meshClothSpringPose (1 = on, 0 = off): 'spring' lets go when the pose itself jumps (tr_meshcloth.cpp)
		spo = MC_ClothCvar("r_meshClothSpringPose", "1", "Mesh cloth: 'spring' lets go when the pose itself jumps, the cape swings on from where it is (0 = off)");
		tu = MC_ClothCvar("r_meshClothTurbulence", "1", "Mesh cloth: eddies in the air round a character (0 = one even stream, as before)");
		ba = MC_ClothCvar("r_meshClothBladeAir", "1", "Mesh cloth: a lit blade swung near cloth drags the air along (0 = off)");
		le = MC_ClothCvar("r_meshClothLee", "1", "Mesh cloth: walls and crates upwind shelter cloth from the weather wind (0 = off)");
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
	if (le && le->integer && tr.world && !(backEnd.refdef.rdflags & RDF_NOWORLDMODEL) && (prm.wind[0] != 0.0f || prm.wind[1] != 0.0f)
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
	if (!tr.world || (backEnd.refdef.rdflags & RDF_NOWORLDMODEL))
	{
		prm.floor = 0;
		return;
	}
	struct floorCache_t { int time; int ok; float pt[3]; float n[3]; int body; float base[3]; };	// body: traced round base
	static cvar_t* floorBody = nullptr;
	if (!floorBody)
	{
		floorBody = MC_ClothCvar("r_meshClothFloorBody", "1", "Mesh cloth: when an animation draws the body under the floor found where the game leads it (a scripted scene), the floor and walls are looked for round the drawn body: 1 = on, 0 = off");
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
#ifdef REND2_SP
		ri.SV_Trace(&tr, start, nullptr, nullptr, end, ENTITYNUM_NONE, CONTENTS_SOLID, G2_NOCOLLIDE, 0);
#else
		MC_SceneTrace(&tr, start, end);
#endif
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
#ifdef REND2_SP
				ri.SV_Trace(&tr, start, nullptr, nullptr, end, ENTITYNUM_NONE, CONTENTS_SOLID, G2_NOCOLLIDE, 0);
#else
				MC_SceneTrace(&tr, start, end);
#endif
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
#ifdef REND2_SP
			ri.SV_Trace(&tr, start, nullptr, nullptr, end, ENTITYNUM_NONE, CONTENTS_SOLID, G2_NOCOLLIDE, 0);
#else
			MC_SceneTrace(&tr, start, end);
#endif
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

// Per cloth surface: bind-pose tangents and an index buffer starting at 0.
struct mcR2Surf_t
{
	std::vector<float> bindTangent;	// 4 floats per vertex
	IBO_t* ibo = nullptr;
	int numIndexes = 0;
	int sigVerts = -1, sigTris = -1, sigOfsVerts = -1;	// detects reused memory after a reload
	// SJE: r_meshClothSubdiv: the triangles drawn split (levels times); after the surface's own vertices come the
	// split points, each in the middle of the edge between two earlier vertices (edgeA / edgeB)
	int levels = 0;
	int drawVerts = 0;
	std::vector<int> edgeA, edgeB;
};

// SJE: r_meshClothSubdiv: 0 = off, 1 = cloth triangles drawn split in four on a smooth curved patch, 2 = twice
static int MC_R2SubdivLevels()
{
	static cvar_t* cv = nullptr;
	if (!cv)
	{
		cv = MC_ClothCvar("r_meshClothSubdiv", "1", "Mesh cloth drawn with its triangles split on a smooth curved patch: 0 off, 1 on, 2 twice");
	}
	return cv->integer < 0 ? 0 : (cv->integer > 2 ? 2 : cv->integer);
}

// Per character and cloth surface: the dynamic vertex buffer.
struct mcR2Inst_t
{
	const void* key = nullptr;
	const mdxmSurface_t* surface = nullptr;
	VBO_t* vbo = nullptr;
	int numVerts = 0;
	unsigned uploadedFrame = ~0u;
	int lastUsedMs = 0;
	std::vector<g2GoreVert_t> pending;	// built on a job worker before drawing (r_threads)
	unsigned pendingFrame = ~0u;		// frame 'pending' was built for
	bool pendingOk = false;				// false: draw this surface normally this frame
};

static std::unordered_map<const mdxmSurface_t*, mcR2Surf_t> mcR2Surfs;
static std::vector<mcR2Inst_t> mcR2Insts;
static const int MC_R2_MAX_INSTANCES = 192;

static void MC_FreeRend2Buffers()
{
	// the VBO/IBO objects belong to tr.vbos / tr.ibos and are deleted with them
	mcR2Surfs.clear();
	mcR2Insts.clear();
}

static mcR2Surf_t* MC_R2Surface(const mdxmSurface_t* surface)
{
	if (!surface)
	{
		return nullptr;
	}
	const int wantLevels = MC_R2SubdivLevels();
	auto it = mcR2Surfs.find(surface);
	if (it != mcR2Surfs.end() && it->second.sigVerts == surface->numVerts &&
		it->second.sigTris == surface->numTriangles && it->second.sigOfsVerts == surface->ofsVerts && it->second.levels == wantLevels)
	{
		return it->second.ibo ? &it->second : nullptr;
	}
	if (it != mcR2Surfs.end())
	{
		// a different surface now lives at this address, or r_meshClothSubdiv changed: forget its buffers
		for (auto& in : mcR2Insts)
		{
			if (in.surface == surface) { in.surface = nullptr; in.key = nullptr; }
		}
	}
	mcR2Surf_t& s = mcR2Surfs[surface];
	s = mcR2Surf_t();
	s.sigVerts = surface->numVerts;
	s.sigTris = surface->numTriangles;
	s.sigOfsVerts = surface->ofsVerts;
	s.levels = wantLevels;
	if (surface->numVerts <= 0 || surface->numTriangles <= 0)
	{
		return nullptr;
	}

	const mdxmTriangle_t* t = reinterpret_cast<const mdxmTriangle_t*>(reinterpret_cast<const byte*>(surface) + surface->ofsTriangles);
	std::vector<glIndex_t> idx(static_cast<size_t>(surface->numTriangles) * 3);
	for (int k = 0; k < surface->numTriangles; k++)
	{
		for (int e = 0; e < 3; e++)
		{
			idx[static_cast<std::vector<glIndex_t, std::allocator<glIndex_t>>::size_type>(k) * 3 + e] = t[k].indexes[e];
		}
	}

	mdxmVertex_t* v = reinterpret_cast<mdxmVertex_t*>(reinterpret_cast<byte*>(const_cast<mdxmSurface_t*>(surface)) + surface->ofsVerts);
	mdxmVertexTexCoord_t* tc = reinterpret_cast<mdxmVertexTexCoord_t*>(v + surface->numVerts);
	std::vector<uint32_t> packed(surface->numVerts);
	std::vector<glIndex_t> idxCopy(idx);
	R_CalcMikkTSpaceGlmSurface(surface->numTriangles, v, tc, packed.data(), idxCopy.data());
	s.bindTangent.resize(static_cast<std::vector<float, std::allocator<float>>::size_type>(surface->numVerts) * 4);
	for (int i = 0; i < surface->numVerts; i++)
	{
		R_VboUnpackTangent(&s.bindTangent[static_cast<std::vector<float, std::allocator<float>>::size_type>(i) * 4], packed[i]);
	}

	// SJE: r_meshClothSubdiv: each triangle split in four; neighbours share the point on their common edge
	s.drawVerts = surface->numVerts;
	for (int lv = 0; lv < wantLevels; lv++)
	{
		const int nt = static_cast<int>(idx.size() / 3);
		if (s.drawVerts + 3 * nt >= SHADER_MAX_VERTEXES)
		{
			break;
		}
		std::unordered_map<unsigned long long, int> edges;
		edges.reserve(static_cast<size_t>(nt) * 2);
		auto edgePoint = [&](const int a, const int b) -> glIndex_t
			{
				const unsigned long long key = a < b ? (static_cast<unsigned long long>(a) << 32) | static_cast<unsigned>(b)
					: (static_cast<unsigned long long>(b) << 32) | static_cast<unsigned>(a);
				const auto e = edges.find(key);
				if (e != edges.end())
				{
					return static_cast<glIndex_t>(e->second);
				}
				s.edgeA.push_back(a);
				s.edgeB.push_back(b);
				edges.emplace(key, s.drawVerts);
				return static_cast<glIndex_t>(s.drawVerts++);
			};
		std::vector<glIndex_t> next;
		next.reserve(idx.size() * 4);
		for (int k = 0; k < nt; k++)
		{
			const glIndex_t a = idx[static_cast<size_t>(k) * 3], b = idx[static_cast<size_t>(k) * 3 + 1], c = idx[static_cast<size_t>(k) * 3 + 2];
			const glIndex_t ab = edgePoint(a, b), bc = edgePoint(b, c), ca = edgePoint(c, a);
			const glIndex_t quad[12] = { a, ab, ca, ab, b, bc, ca, bc, c, ab, bc, ca };
			next.insert(next.end(), quad, quad + 12);
		}
		idx.swap(next);
	}

	s.numIndexes = static_cast<int>(idx.size());
	s.ibo = R_CreateIBO(reinterpret_cast<byte*>(idx.data()), sizeof(glIndex_t) * s.numIndexes, VBO_USAGE_STATIC,
		va("meshcloth_ibo_%d", (int)mcR2Surfs.size()));
	return &s;
}

static mcR2Inst_t* MC_R2Instance(const void* key, const mdxmSurface_t* surface, const int drawVerts, const int timeMs)
{
	// never reallocate: the threaded pre-pass keeps pointers to instances until they are drawn
	if (mcR2Insts.capacity() < static_cast<size_t>(MC_R2_MAX_INSTANCES))
	{
		mcR2Insts.reserve(MC_R2_MAX_INSTANCES);
	}
	mcR2Inst_t* reuse = nullptr;
	for (auto& in : mcR2Insts)
	{
		if (in.key == key && in.surface == surface && in.numVerts == drawVerts)
		{
			in.lastUsedMs = timeMs;
			return &in;
		}
		// a buffer of the same size whose character hasn't been drawn for 2 s
		if (!reuse && in.numVerts == drawVerts && (!in.surface || timeMs - in.lastUsedMs > 2000 || timeMs < in.lastUsedMs))
		{
			reuse = &in;
		}
	}
	if (!reuse)
	{
		if ((int)mcR2Insts.size() >= MC_R2_MAX_INSTANCES)
		{
			return nullptr;
		}
		mcR2Inst_t in;
		in.numVerts = drawVerts;
		// the vertices, then the constant block the model VBOs end with (R_LoadMDXM): white vertex colour, lightmap
		// coordinates and light direction, read with an instance step rate. Without it the colour attribute read the
		// cloth positions: dark, see-through capes in rend2's main menu character views (DH 2026-10-25).
		const int vertBytes = static_cast<int>(sizeof(g2GoreVert_t)) * drawVerts;
		const int constBytes = static_cast<int>(sizeof(vec4_t) + sizeof(vec2_t) + sizeof(uint32_t));
		in.vbo = R_CreateVBO(nullptr, static_cast<size_t>(vertBytes) + constBytes, VBO_USAGE_DYNAMIC,
			va("meshcloth_vbo_%d", (int)mcR2Insts.size()));
		{
			byte constData[sizeof(vec4_t) + sizeof(vec2_t) + sizeof(uint32_t)] = {};
			const vec4_t white = { 1.0f, 1.0f, 1.0f, 1.0f };
			memcpy(constData, white, sizeof(vec4_t));	// lightmap coordinates and light direction stay 0
			R_BindVBO(in.vbo);
			qglBufferSubData(GL_ARRAY_BUFFER, vertBytes, constBytes, constData);
		}
		VBO_t* vbo = in.vbo;
		vbo->offsets[ATTR_INDEX_POSITION] = offsetof(g2GoreVert_t, position);
		vbo->offsets[ATTR_INDEX_NORMAL] = offsetof(g2GoreVert_t, normal);
		vbo->offsets[ATTR_INDEX_TEXCOORD0] = offsetof(g2GoreVert_t, texCoords);
		vbo->offsets[ATTR_INDEX_BONE_INDEXES] = offsetof(g2GoreVert_t, bonerefs);
		vbo->offsets[ATTR_INDEX_BONE_WEIGHTS] = offsetof(g2GoreVert_t, weights);
		vbo->offsets[ATTR_INDEX_TANGENT] = offsetof(g2GoreVert_t, tangents);
		const int attrs[] = { ATTR_INDEX_POSITION, ATTR_INDEX_NORMAL, ATTR_INDEX_TEXCOORD0,
			ATTR_INDEX_BONE_INDEXES, ATTR_INDEX_BONE_WEIGHTS, ATTR_INDEX_TANGENT };
		for (const int a : attrs)
		{
			vbo->strides[a] = sizeof(g2GoreVert_t);
		}
		vbo->sizes[ATTR_INDEX_POSITION] = sizeof(vec3_t);
		vbo->sizes[ATTR_INDEX_NORMAL] = sizeof(uint32_t);
		vbo->sizes[ATTR_INDEX_TEXCOORD0] = sizeof(vec2_t);
		vbo->sizes[ATTR_INDEX_BONE_WEIGHTS] = sizeof(byte);
		vbo->sizes[ATTR_INDEX_BONE_INDEXES] = sizeof(byte);
		vbo->sizes[ATTR_INDEX_TANGENT] = sizeof(uint32_t);
		const int ofsColor = vertBytes;
		const int ofsLMCoords = vertBytes + static_cast<int>(sizeof(vec4_t));
		const int ofsLightDir = ofsLMCoords + static_cast<int>(sizeof(vec2_t));
		vbo->offsets[ATTR_INDEX_COLOR] = ofsColor;
		vbo->strides[ATTR_INDEX_COLOR] = sizeof(vec4_t);
		vbo->sizes[ATTR_INDEX_COLOR] = sizeof(vec4_t);
		vbo->stepRates[ATTR_INDEX_COLOR] = MAX_INSTANCES;
		const int lmAttrs[] = { ATTR_INDEX_TEXCOORD1, ATTR_INDEX_TEXCOORD2, ATTR_INDEX_TEXCOORD3, ATTR_INDEX_TEXCOORD4 };
		for (const int a : lmAttrs)
		{
			vbo->offsets[a] = ofsLMCoords;
			vbo->strides[a] = sizeof(vec2_t);
			vbo->sizes[a] = sizeof(vec2_t);
			vbo->stepRates[a] = MAX_INSTANCES;
		}
		vbo->offsets[ATTR_INDEX_LIGHTDIRECTION] = ofsLightDir;
		vbo->strides[ATTR_INDEX_LIGHTDIRECTION] = sizeof(uint32_t);
		vbo->sizes[ATTR_INDEX_LIGHTDIRECTION] = sizeof(uint32_t);
		vbo->stepRates[ATTR_INDEX_LIGHTDIRECTION] = MAX_INSTANCES;
		mcR2Insts.push_back(in);
		reuse = &mcR2Insts.back();
	}
	reuse->key = key;
	reuse->surface = surface;
	reuse->uploadedFrame = ~0u;
	reuse->pendingFrame = ~0u;
	reuse->lastUsedMs = timeMs;
	return reuse;
}

// inverse of the 3x3 part of a bone matrix; false if it's degenerate
static bool MC_Invert3x3(const float (*m)[4], float inv[3][3])
{
	const float a = m[0][0], b = m[0][1], c = m[0][2];
	const float d = m[1][0], e = m[1][1], f = m[1][2];
	const float g = m[2][0], h = m[2][1], i = m[2][2];
	const float A = e * i - f * h, B = f * g - d * i, C = d * h - e * g;
	const float det = a * A + b * B + c * C;
	if (fabsf(det) < 1e-8f) return false;
	const float r = 1.0f / det;
	inv[0][0] = A * r; inv[0][1] = (c * h - b * i) * r; inv[0][2] = (b * f - c * e) * r;
	inv[1][0] = B * r; inv[1][1] = (a * i - c * g) * r; inv[1][2] = (c * d - a * f) * r;
	inv[2][0] = C * r; inv[2][1] = (b * g - a * h) * r; inv[2][2] = (a * e - b * d) * r;
	return true;
}

static void MC_Mul3(const float m[3][3], const float* v, float* out)
{
	for (int r = 0; r < 3; r++)
	{
		out[r] = m[r][0] * v[0] + m[r][1] * v[1] + m[r][2] * v[2];
	}
}

static void MC_Normalize(float* v)
{
	const float l = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
	if (l > 1e-8f)
	{
		v[0] /= l; v[1] /= l; v[2] /= l;
	}
	else
	{
		v[0] = 0; v[1] = 0; v[2] = 1;
	}
}

// distance level of detail for mesh cloth (r_meshClothLodNear / r_meshClothLodFar): the
// character's distance from this view's camera, scaled by the field of view so that
// zooming in (scopes) counts as closer. The cloth module picks the band.
static void MC_LodParams(const trRefEntity_t* ent, mcParams_t& prm)
{
	prm.lodNear = r_meshClothLodNear ? r_meshClothLodNear->value : 0.0f;
	prm.lodFar = r_meshClothLodFar ? r_meshClothLodFar->value : 0.0f;
	vec3_t d;
	VectorSubtract(ent->e.origin, backEnd.viewParms.ori.origin, d);
	float dist = VectorLength(d);
	const float fov = backEnd.viewParms.fovX;
	if (fov > 1.0f && fov < 179.0f)
	{
		dist *= tanf(DEG2RAD(fov * 0.5f));
	}
	prm.lodDist = dist;
	if (backEnd.viewParms.flags & VPF_DEPTHSHADOW)
	{
		prm.lodDist = -1.0f;	// shadow map view (sun, lights): keep the camera view's level of detail
		// SJE (r_meshClothShadowLod bit 2): the shadow map views are drawn first in a frame and build the cloth; the
		// camera view then finds it built. So with any such shadows on, the cloth never got a distance and stayed at
		// full detail however far away. A shadow map view gives the distance from the scene's camera instead.
		if (MC_ShadowLodBit(2))
		{
			VectorSubtract(ent->e.origin, backEnd.refdef.vieworg, d);
			dist = VectorLength(d);
			const float sceneFov = backEnd.refdef.fov_x;
			if (sceneFov > 1.0f && sceneFov < 179.0f)
			{
				dist *= tanf(DEG2RAD(sceneFov * 0.5f));
			}
			prm.lodDist = dist;
		}
	}
}

// Mesh cloth for one surface, in parts so the simulation can run on a job worker:
//   RB_MeshClothPrepare  main thread: cloth state, console values, floor trace
//   RB_MeshClothBuild    any thread (one per bone cache at a time): body capsules,
//                        CPU skinning, the simulation, packed vertices for the buffer
//   RB_MeshClothUpload   main thread (OpenGL)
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
	bool ok = false;	// false: no cloth state for this surface (skin it, don't simulate)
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

static void RB_MeshClothPrepare(CBoneCache* bones, const mdxmSurface_t* surface, const trRefEntity_t* ent, const int timeMs, g2ClothPrep_t& cp,
	const g2ClothPrep_t* same = nullptr)
{
	MC_ShapeScaleCvar();
	cp.ok = MC_Prepare(surface, bones, timeMs, &cp.run);
	// SJE: a character's cloth surfaces share one simulation (the first one drawn runs it, the others copy its
	// result), so what was prepared for an earlier surface of the same character in this view serves this one too
	if (same && cp.ok && same->ok && same->ownerBones == bones && same->ownerEnt == ent && same->run.instance == cp.run.instance)
	{
		const mcRun_t run = cp.run;
		cp = *same;
		cp.run = run;
		return;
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
	cp.numOthers = MC_OthersNear(ent, cp.others);
	cp.numBlades = MC_BladesNear(ent, cp.blades);
	MC_AirAround(ent, bones, timeMs, prm, cp.blades, cp.numBlades);	// SJE r_meshClothTurbulence / BladeAir / Lee
	cp.numHeld = MC_HeldShapes(ent, cp.axis, cp.held);
	cp.numCarried = MC_CarriedShapes((&backEnd.refdef), ent, cp.carried);	// SJE r_meshClothCarried
	cp.numLying = MC_LyingBodies((&backEnd.refdef), ent, cp.lying);	// DH r_meshClothLying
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
}

// false: a degenerate bone, draw the surface normally
static bool RB_MeshClothBuild(CBoneCache* bones, const mdxmSurface_t* surface, const mcR2Surf_t* rs, const trRefEntity_t* ent,
	g2ClothPrep_t& cp, std::vector<g2GoreVert_t>& out)
{
	const vec3_t* axis = cp.axis;

	// capsules: posed bone origin = skin matrix * bind position, then to world
	mcCapsule_t caps[MC_NUM_COLLIDERS + 4 + MC_MAX_OTHERS + MC_MAX_BLADES + MC_MAX_HELD + MC_MAX_CARRIED + 96 + MC_MAX_LYING]{};	// + fitted body shapes (r_meshClothBodyFit)
	int ncaps = 0;
	const mcBoneLookup_t* lk = &cp.lk;	// copied on the main thread (MC_Lookup is a shared cache)
	for (int k = 0; k < MC_NUM_COLLIDERS; k++)
	{
		if (lk->idx[k][0] < 0 || lk->idx[k][1] < 0) continue;
		for (int e = 0; e < 2; e++)
		{
			const int bi = lk->idx[k][e];
			const float (*m)[4] = reinterpret_cast<const float(*)[4]>(bones->boneMatrices[bi]);
			const mdxaBone_t& bp = MC_Skel(bones->header, bi)->BasePoseMat;
			const vec3_t b = { bp.matrix[0][3], bp.matrix[1][3], bp.matrix[2][3] };
			vec3_t local{};
			for (int r = 0; r < 3; r++)
			{
				local[r] = m[r][0] * b[0] + m[r][1] * b[1] + m[r][2] * b[2] + m[r][3];
			}
			float* out = e ? caps[ncaps].b : caps[ncaps].a;
			for (int r = 0; r < 3; r++)
			{
				out[r] = ent->e.origin[r] + axis[0][r] * local[0] + axis[1][r] * local[1] + axis[2][r] * local[2];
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
					const float (*m)[4] = reinterpret_cast<const float(*)[4]>(bones->boneMatrices[bi]);
					const mdxaBone_t& bp = MC_Skel(bones->header, bi)->BasePoseMat;
					const vec3_t b = { bp.matrix[0][3], bp.matrix[1][3], bp.matrix[2][3] };
					vec3_t local, fp;
					for (int r = 0; r < 3; r++)
					{
						local[r] = m[r][0] * b[0] + m[r][1] * b[1] + m[r][2] * b[2] + m[r][3];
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

	// CPU skinning: positions, normals and tangents
	// per thread: this can run on job workers
	thread_local static std::vector<float> xyzBuf, nrmBuf, tanBuf;
	thread_local static std::vector<int> mainBone;
	const int n = surface->numVerts;
	const int nd = rs->drawVerts > n ? rs->drawVerts : n;	// SJE: + the split points (r_meshClothSubdiv)
	xyzBuf.resize(static_cast<std::vector<float, std::allocator<float>>::size_type>(nd) * 4);
	nrmBuf.resize(static_cast<std::vector<float, std::allocator<float>>::size_type>(nd) * 4);
	tanBuf.resize(static_cast<std::vector<float, std::allocator<float>>::size_type>(nd) * 3);
	float (*xyz)[4] = reinterpret_cast<float(*)[4]>(xyzBuf.data());
	float (*nrm)[4] = reinterpret_cast<float(*)[4]>(nrmBuf.data());
	float (*tan)[3] = reinterpret_cast<float(*)[3]>(tanBuf.data()); mainBone.resize(nd); out.resize(nd);

	const mdxmVertex_t* v = reinterpret_cast<const mdxmVertex_t*>(reinterpret_cast<const byte*>(surface) + surface->ofsVerts);
	const mdxmVertexTexCoord_t* tc = reinterpret_cast<const mdxmVertexTexCoord_t*>(v + n);
	const int* refs = reinterpret_cast<const int*>(reinterpret_cast<const byte*>(surface) + surface->ofsBoneReferences);
	for (int i = 0; i < n; i++)
	{
		const int nw = G2_GetVertWeights(&v[i]);
		float total = 0.0f, bestW = -1.0f;
		float* p = xyz[i]; float* q = nrm[i]; float* t = tan[i];
		VectorClear(p); VectorClear(q); VectorClear(t);
		p[3] = q[3] = 0.0f;
		mainBone[i] = 0;
		for (int k = 0; k < nw; k++)
		{
			const float w = G2_GetVertBoneWeight(&v[i], k, total, nw);
			const int bi = refs[G2_GetVertBoneIndex(&v[i], k)];
			const float (*m)[4] = reinterpret_cast<const float(*)[4]>(bones->boneMatrices[bi]);
			if (w > bestW) { bestW = w; mainBone[i] = bi; }
			for (int r = 0; r < 3; r++)
			{
				p[r] += w * (m[r][0] * v[i].vertCoords[0] + m[r][1] * v[i].vertCoords[1] + m[r][2] * v[i].vertCoords[2] + m[r][3]);
				q[r] += w * (m[r][0] * v[i].normal[0] + m[r][1] * v[i].normal[1] + m[r][2] * v[i].normal[2]);
				t[r] += w * (m[r][0] * rs->bindTangent[static_cast<std::vector<float, std::allocator<float>>::size_type>(i) * 4 + 0] + m[r][1] * rs->bindTangent[static_cast<std::vector<float,
					std::allocator<float>>::size_type>(i) * 4 + 1] + m[r][2] * rs->bindTangent[static_cast<std::vector<float, std::allocator<float>>::size_type>(i) * 4 + 2]);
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

	if (cp.ok)
	{
		MC_Run(&cp.run, surface, cp.time, ent->e.origin, axis, caps, ncaps, &cp.prm, MC_BoneFn, bones, xyz, nrm);
	}

	// SJE: r_meshClothSubdiv: the split points, in order (one can lie between earlier split points), on the curved
	// patch through their edge's ends (MC_EdgePoint); texture coordinates, tangent and main bone from the ends
	thread_local static std::vector<float> uvBuf;
	uvBuf.resize(static_cast<std::vector<float, std::allocator<float>>::size_type>(nd) * 3);
	for (int i = 0; i < n; i++)
	{
		uvBuf[static_cast<size_t>(i) * 3] = tc[i].texCoords[0];
		uvBuf[static_cast<size_t>(i) * 3 + 1] = tc[i].texCoords[1];
		uvBuf[static_cast<size_t>(i) * 3 + 2] = rs->bindTangent[static_cast<size_t>(i) * 4 + 3];
	}
	for (int i = n; i < nd; i++)
	{
		const int a = rs->edgeA[static_cast<size_t>(i) - n], b = rs->edgeB[static_cast<size_t>(i) - n];
		vec3_t na = { nrm[a][0], nrm[a][1], nrm[a][2] }, nb = { nrm[b][0], nrm[b][1], nrm[b][2] };
		MC_Normalize(na);
		MC_Normalize(nb);
		MC_EdgePoint(xyz[a], na, xyz[b], nb, xyz[i], nrm[i], mc_subdivMean ? mc_subdivMean->integer : 1);
		for (int r = 0; r < 3; r++)
		{
			tan[i][r] = tan[a][r] + tan[b][r];
		}
		mainBone[i] = mainBone[a];
		uvBuf[static_cast<size_t>(i) * 3] = 0.5f * (uvBuf[static_cast<size_t>(a) * 3] + uvBuf[static_cast<size_t>(b) * 3]);
		uvBuf[static_cast<size_t>(i) * 3 + 1] = 0.5f * (uvBuf[static_cast<size_t>(a) * 3 + 1] + uvBuf[static_cast<size_t>(b) * 3 + 1]);
		uvBuf[static_cast<size_t>(i) * 3 + 2] = uvBuf[static_cast<size_t>(a) * 3 + 2];
	}

	// express every vertex in its main bone's space, weight 1
	for (int i = 0; i < nd; i++)
	{
		const int bi = mainBone[i];
		const float (*m)[4] = reinterpret_cast<const float(*)[4]>(bones->boneMatrices[bi]);
		float inv[3][3];
		g2GoreVert_t& o = out[i];
		if (!MC_Invert3x3(m, inv))
		{
			return false;
		}
		const vec3_t rel = { xyz[i][0] - m[0][3], xyz[i][1] - m[1][3], xyz[i][2] - m[2][3] };
		MC_Mul3(inv, rel, o.position);

		vec3_t nn = { nrm[i][0], nrm[i][1], nrm[i][2] };
		MC_Normalize(nn);
		// tangent: skinned bind tangent, kept perpendicular to the new normal
		vec3_t tt = { tan[i][0], tan[i][1], tan[i][2] };
		const float d = DotProduct(tt, nn);
		VectorMA(tt, -d, nn, tt);
		MC_Normalize(tt);

		vec3_t ln, lt;
		MC_Mul3(inv, nn, ln);
		MC_Normalize(ln);
		MC_Mul3(inv, tt, lt);
		MC_Normalize(lt);
		o.normal = R_VboPackNormal(ln);
		vec4_t lt4 = { lt[0], lt[1], lt[2], uvBuf[static_cast<size_t>(i) * 3 + 2] < 0.0f ? -1.0f : 1.0f };
		o.tangents = R_VboPackTangent(lt4);

		o.texCoords[0] = uvBuf[static_cast<size_t>(i) * 3];
		o.texCoords[1] = uvBuf[static_cast<size_t>(i) * 3 + 1];
		o.bonerefs[0] = (byte)bi;
		o.bonerefs[1] = o.bonerefs[2] = o.bonerefs[3] = 0;
		o.weights[0] = 255;
		o.weights[1] = o.weights[2] = o.weights[3] = 0;
	}

	return true;
}

static void RB_MeshClothUpload(mcR2Inst_t* in, const std::vector<g2GoreVert_t>& out, const int n)
{
	R_BindVBO(in->vbo);
	qglBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(g2GoreVert_t) * n, out.data());
	in->uploadedFrame = backEndData->realFrameNumber;
}

static int R_RenderJobThreads();

// r_meshClothThreads (with r_threads on): 1 (or more) = cloth simulated on the job workers before each
// camera view is drawn; 0 = cloth on the main thread exactly as with r_threads 0 (everything else stays
// threaded). With r_threads 0 this is always 0.
static int MC_ThreadMode()
{
	static cvar_t* cv = nullptr;
	if (!cv)
	{
#ifdef REND2_SP
		cv = ri.Cvar_Get("r_meshClothThreads", "1", CVAR_ARCHIVE);
#else
		cv = ri.Cvar_Get("r_meshClothThreads", "1", CVAR_ARCHIVE, "Mesh cloth with r_threads: 1 workers, 0 main thread, 2 workers but shadow views simulate for themselves");
#endif
	}
	if (R_RenderJobThreads() <= 0 || !cv)
	{
		return 0;
	}
	return cv->integer;
}

// Simulate and upload one cloth surface. Returns the instance to draw with,
// or nullptr to draw the surface normally.
static mcR2Inst_t* RB_MeshClothUpdate(CRenderableSurface* surf, const mdxmSurface_t* surface, mcR2Surf_t* rs)
{
	CBoneCache* bones = surf->boneCache;
	const trRefEntity_t* ent = backEnd.currentEntity;
	if (!bones || !bones->header || !ent || surface->numVerts > SHADER_MAX_VERTEXES)
	{
		return nullptr;
	}
	const int timeMs = backEnd.refdef.time;
	mcR2Inst_t* in = MC_R2Instance(bones, surface, rs->drawVerts, timeMs);
	if (!in)
	{
		return nullptr;
	}
	// drawn again this frame (shadow map, another view): reuse the upload
	if (in->uploadedFrame == backEndData->realFrameNumber)
	{
		return in;
	}

	// (Shadow map views used to reuse the camera view's last upload here with r_threads on. That drew
	// Dooku's cape as stray strips and patches in MD's Geonosis scenes - Jace's r_meshClothThreads 1/2/0
	// test - so shadow views simulate for themselves again, as with r_threads 0.)

	// built on a job worker before this list was drawn (r_threads): only the upload is left
	if (in->pendingFrame == backEndData->realFrameNumber)
	{
		in->pendingFrame = ~0u;
		if (!in->pendingOk)
		{
			return nullptr;
		}
		RB_MeshClothUpload(in, in->pending, rs->drawVerts);
		return in;
	}

	g2ClothPrep_t cp;
	RB_MeshClothPrepare(bones, surface, ent, timeMs, cp);
	thread_local static std::vector<g2GoreVert_t> out;
	const bool ok = RB_MeshClothBuild(bones, surface, rs, ent, cp, out);
	MC_Prune(timeMs);
	if (!ok)
	{
		return nullptr;
	}
	RB_MeshClothUpload(in, out, rs->drawVerts);
	return in;
}

// Draws a cloth surface from its own buffers. Returns false to let
// RB_SurfaceGhoul draw it normally.
// SJE: cloth config is matched by the folder the model was loaded from. The bone
// cache knows its .glm model; only trust it if it really owns this surface's header.
static const char* MC_ModelPath(const CBoneCache* bones, const mdxmHeader_t* mdxm)
{
	if (bones && bones->mod && bones->mod->data.glm && bones->mod->data.glm->header == mdxm && bones->mod->name[0])
	{
		return bones->mod->name;
	}
	return mdxm->name;
}

// In-game menu model views (character menus: a 3D view without a world drawn while a level is loaded) get no cloth
// simulation in rend2: the surfaces are drawn normally, in their animated pose. Jace's test (23/10/2026): MD9's in-game
// character menu drew hooded/caped models (Jedi Warrior, Sith Eradicator, Arcann, Sidious) with exploded cloth triangles
// in rend2 only, with r_threads 0 as well, while the same characters in the level and the main menu (no level) were fine.
// Cause not found yet; the main menu (no level loaded) keeps its cloth.
// r_meshClothMenus (DH 2026-10-27): 1 = in-game menus simulate cloth again, 0 = skip as above. Likely fixed by the
// batch fix in RB_MeshClothDraw (2026-10-25): surfaces batched before a cape were drawn from the cloth buffer,
// which gives exactly this kind of exploded triangle. If the menus show broken cloth again, set it to 0.
static bool MC_SkipScene()
{
	static cvar_t* menus = nullptr;
	if (!menus)
	{
		menus = MC_ClothCvar("r_meshClothMenus", "1", "Mesh cloth in in-game menu model views (character / saber menus): 1 on, 0 off");
	}
	return !menus->integer && tr.world && (backEnd.refdef.rdflags & RDF_NOWORLDMODEL);
}

static bool RB_MeshClothDraw(CRenderableSurface* surf)
{
	if (!r_meshCloth || !r_meshCloth->integer || !surf->surfaceData || MC_SkipScene())
	{
		return false;
	}
#ifdef _G2_GORE
	if (surf->alternateTex)
	{
		return false;
	}
#endif
	const mdxmSurface_t* surface = surf->surfaceData;
	const auto mdxm = reinterpret_cast<const mdxmHeader_t*>(reinterpret_cast<const byte*>(surface) + surface->ofsHeader);
	const auto ho = reinterpret_cast<const mdxmHierarchyOffsets_t*>(reinterpret_cast<const byte*>(mdxm) + sizeof(mdxmHeader_t));
	const auto sh = reinterpret_cast<const mdxmSurfHierarchy_t*>(reinterpret_cast<const byte*>(ho) + ho->offsets[surface->thisSurfaceIndex]);
	if (!MC_IsClothSurface(surface, MC_ModelPath(surf->boneCache, mdxm), sh->name, mdxm->name))
	{
		return false;
	}
	// Draw what is batched so far first: creating and uploading the cloth buffers binds them, and the batch
	// (surfaces of the same shader drawn just before, e.g. the robe's shoulder pieces) would then be drawn
	// from the cloth buffer instead of the model's - pieces next to the cloak went missing in the SJE MP
	// character menu (DH 2026-10-25).
	RB_EndSurface();
	RB_BeginSurface(tess.shader, tess.fogNum, tess.cubemapIndex);
	mcR2Surf_t* rs = MC_R2Surface(surface);
	if (!rs)
	{
		return false;
	}
	mcR2Inst_t* in = RB_MeshClothUpdate(surf, surface, rs);
	if (!in)
	{
		return false;
	}

	// draw on its own: these buffers can't be merged with the model's
	R_BindVBO(in->vbo);
	R_BindIBO(rs->ibo);
	tess.externalIBO = rs->ibo;
	glState.genShadows = surf->genShadows;

	tess.multiDrawNumIndexes[0] = rs->numIndexes;
	tess.multiDrawFirstIndex[0] = (glIndex_t*)BUFFER_OFFSET(0);
	tess.multiDrawLastIndex[0] = (glIndex_t*)BUFFER_OFFSET(rs->numIndexes * sizeof(glIndex_t));
	tess.multiDrawMinIndex[0] = 0;
	tess.multiDrawMaxIndex[0] = rs->drawVerts - 1;
	tess.multiDrawPrimitives = 1;
	backEnd.pc.c_multidraws++;

	tess.numIndexes += rs->numIndexes;
	tess.numVertexes += rs->drawVerts;
	tess.useInternalVBO = qfalse;
	tess.dlightBits |= surf->dlightBits;
	glState.skeletalAnimation = qtrue;

	RB_EndSurface();
	RB_BeginSurface(tess.shader, tess.fogNum, tess.cubemapIndex);
	return true;
}

/*
==============
Threaded mesh cloth (r_threads)

rend2 skins Ghoul2 models on the GPU, so only cloth surfaces have CPU work:
skinning, the simulation and packing the vertex buffer. Before a draw list is
drawn, that is done on the job workers for every cloth surface not yet
uploaded this frame; drawing then only uploads the result.

Cloth surfaces are grouped by bone cache (one cloth state per character).
The bone matrices were all worked out at the start of the frame, so the
workers only read them. Everything else that is not thread-safe (buffers,
cloth state, console values, floor traces, the collider bone lookup) is done
on the main thread first.

r_threads 0 skips all of this and draws exactly as before.
==============
*/
struct g2R2ClothJob_t
{
	CBoneCache* bones;
	const mdxmSurface_t* surface;
	const mcR2Surf_t* rs;
	const trRefEntity_t* ent;
	mcR2Inst_t* in;
	int prep;			// index into s_r2ClothPrep
};

static qjobs::Pool* s_g2Pool = nullptr;		// heap: stopped in R_ShutdownRenderJobs, never by a static destructor
static std::vector<g2R2ClothJob_t> s_r2ClothJobs;
static std::vector<g2ClothPrep_t> s_r2ClothPrep;
static std::vector<int> s_r2ClothGroups;		// start of each bone cache's run in s_r2ClothJobs, then the end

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

static void RB_G2R2ClothGroups(const int begin, const int end)
{
	for (int gi = begin; gi < end; gi++)
	{
		for (int i = s_r2ClothGroups[gi]; i < s_r2ClothGroups[static_cast<size_t>(gi) + 1]; i++)
		{
			const g2R2ClothJob_t& j = s_r2ClothJobs[i];
			j.in->pendingOk = RB_MeshClothBuild(j.bones, j.surface, j.rs, j.ent, s_r2ClothPrep[j.prep], j.in->pending);
		}
	}
}

// called by RB_DrawSurfs (backEnd.refdef is already this view's) before anything is drawn
void RB_G2PrepareDrawSurfs(drawSurf_t* drawSurfs, const int numDrawSurfs)
{
	MC_NoteView(backEnd.refdef);
	const int threads = R_RenderJobThreads();
	if (threads <= 0 && s_g2Pool)
	{
		s_g2Pool->Start(0);	// switched off: let the workers go
	}
	if (threads <= 0 || numDrawSurfs <= 0 || !r_meshCloth || !r_meshCloth->integer || MC_ThreadMode() <= 0 || MC_SkipScene())
	{
		return;
	}
	// SJE: shadow map views (sun, lights, character shadows) are drawn before the camera view and simulate for
	// themselves (RB_MeshClothUpdate). This pre-pass used to leave them out, so with any such shadows on, all cloth
	// was built in their draw loop, on the main thread, and nothing was left for the workers (8 Vaders: 19 ms of
	// the frame). Their cloth is built here too now - the same surfaces with the same input, only on the workers.
	const bool shadowView = (backEnd.viewParms.flags & VPF_DEPTHSHADOW) != 0;

	PROFILE_ZONE("Mesh cloth (threaded)");

	const unsigned frame = backEndData->realFrameNumber;
	const int timeMs = backEnd.refdef.time;

	// the cloth surfaces in the list. Which surfaces are cloth is decided first
	// for all of them: that can reset all cloth state when models were reloaded.
	static std::vector<CRenderableSurface*> cand;
	static std::vector<const trRefEntity_t*> candEnt;
	cand.clear();
	candEnt.clear();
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
			continue;
		}
#endif
		if (!cs->surfaceData || !cs->boneCache || !cs->boneCache->header)
		{
			continue;
		}
		int entityNum = 0, cubemapIndex = 0, postRender = 0;
		shader_t* shader = nullptr;
		R_DecomposeSort(ds->sort, &entityNum, &shader, &cubemapIndex, &postRender);
		if (entityNum == REFENTITYNUM_WORLD)
		{
			continue;
		}
		// a shadow map view draws only what its depth pass takes (RB_SubmitDrawSurfsForDepthFill); the rest of its
		// list is left to the view that draws it, as before
		if (shadowView && (!shader || shader->sort != SS_OPAQUE || shader->useDistortion || shader->depthPrepass == DEPTHPREPASS_SKIP))
		{
			continue;
		}
		const mdxmSurface_t* surface = cs->surfaceData;
		const auto mdxm = reinterpret_cast<const mdxmHeader_t*>(reinterpret_cast<const byte*>(surface) + surface->ofsHeader);
		const auto ho = reinterpret_cast<const mdxmHierarchyOffsets_t*>(reinterpret_cast<const byte*>(mdxm) + sizeof(mdxmHeader_t));
		const auto sh = reinterpret_cast<const mdxmSurfHierarchy_t*>(reinterpret_cast<const byte*>(ho) + ho->offsets[surface->thisSurfaceIndex]);
		if (!MC_IsClothSurface(surface, MC_ModelPath(cs->boneCache, mdxm), sh->name, mdxm->name))
		{
			continue;
		}
		cand.push_back(cs);
		candEnt.push_back(&backEnd.refdef.entities[entityNum]);
	}

	s_r2ClothJobs.clear();
	s_r2ClothPrep.clear();
	for (size_t c = 0; c < cand.size(); c++)
	{
		CRenderableSurface* cs = cand[c];
		const mdxmSurface_t* surface = cs->surfaceData;
		if (surface->numVerts > SHADER_MAX_VERTEXES)
		{
			continue;
		}
		mcR2Surf_t* rs = MC_R2Surface(surface);
		if (!rs)
		{
			continue;
		}
		mcR2Inst_t* in = MC_R2Instance(cs->boneCache, surface, rs->drawVerts, timeMs);
		if (!in || in->uploadedFrame == frame || in->pendingFrame == frame)
		{
			continue;	// no buffer, or already done this frame
		}
		g2ClothPrep_t cp;
		const g2ClothPrep_t* same = nullptr;
		for (size_t q = s_r2ClothPrep.size(); q-- > 0 && !same; )
		{
			if (s_r2ClothPrep[q].ownerBones == cs->boneCache && s_r2ClothPrep[q].ownerEnt == candEnt[c])
			{
				same = &s_r2ClothPrep[q];
			}
		}
		RB_MeshClothPrepare(cs->boneCache, surface, candEnt[c], timeMs, cp, same);
		in->pendingFrame = frame;
		in->pendingOk = false;
		s_r2ClothJobs.push_back({ cs->boneCache, surface, rs, candEnt[c], in, static_cast<int>(s_r2ClothPrep.size()) });
		s_r2ClothPrep.push_back(cp);
	}
	if (s_r2ClothJobs.empty())
	{
		return;
	}

	// group by bone cache, keeping draw order inside each group
	std::stable_sort(s_r2ClothJobs.begin(), s_r2ClothJobs.end(), [](const g2R2ClothJob_t& a, const g2R2ClothJob_t& b)
		{
			return std::less<const void*>()(a.bones, b.bones);
		});
	s_r2ClothGroups.clear();
	for (size_t i = 0; i < s_r2ClothJobs.size(); i++)
	{
		if (i == 0 || s_r2ClothJobs[i].bones != s_r2ClothJobs[i - 1].bones)
		{
			s_r2ClothGroups.push_back(static_cast<int>(i));
		}
	}
	s_r2ClothGroups.push_back(static_cast<int>(s_r2ClothJobs.size()));

	if (!s_g2Pool)
	{
		s_g2Pool = new qjobs::Pool;
	}
	s_g2Pool->Start(threads);

	// one job per bone cache
	s_g2Pool->ParallelFor(static_cast<int>(s_r2ClothGroups.size()) - 1, 1, [](const int begin, const int end)
		{
			RB_G2R2ClothGroups(begin, end);
		});

	MC_Prune(timeMs);
}

// called by RB_DrawSurfs when the list has been drawn (rend2: results are kept per frame)
void RB_G2FinishDrawSurfs()
{}

// called by RE_Shutdown: the workers must be gone before the renderer is unloaded
void R_ShutdownRenderJobs()
{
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

void RB_SurfaceGhoul(CRenderableSurface* surf)
{
	PROFILE_ZONE("Ghoul2 surface");
	if (RB_MeshClothDraw(surf))
	{
		return;
	}

	mdxmVBOMesh_t* surface = surf->vboMesh;

	if (surface->vbo == NULL || surface->ibo == NULL)
	{
		return;
	}

	uint32_t numIndexes = surface->numIndexes;
	uint32_t numVertexes = surface->numVertexes;
	uint32_t minIndex = surface->minIndex;
	uint32_t maxIndex = surface->maxIndex;
	uint32_t indexOffset = surface->indexOffset;

#ifdef _G2_GORE
	if (surf->alternateTex)
	{
		if (!surf->alternateTex->cachedInFrame[backEndData->realFrameNumber % MAX_FRAMES])
		{
			RB_UpdateGoreVertexData(backEndData->currentFrame, surf->alternateTex, false);
		}
		else
		{
			R_BindVBO(backEndData->currentFrame->goreVBO);
			R_BindIBO(backEndData->currentFrame->goreIBO);
		}
		tess.externalIBO = backEndData->currentFrame->goreIBO;

		numIndexes = surf->alternateTex->numIndexes;
		numVertexes = surf->alternateTex->numVerts;
		minIndex = surf->alternateTex->firstVert;
		maxIndex = surf->alternateTex->firstVert + surf->alternateTex->numVerts;
		indexOffset = surf->alternateTex->firstIndex;

#ifdef REND2_SP_GORE
		// UNTESTED CODE
		if (surf->scale > 1.0f)
		{
			tess.scale = true;
			tess.texCoords[tess.firstIndex][0][0] = surf->scale;
		}

		//now check for fade overrides -rww
		if (surf->fade)
		{
			static int lFade;
			if (surf->fade < 1.0)
			{
				tess.fade = true;
				lFade = Q_ftol(254.4f * surf->fade);
				tess.svars.colors[tess.firstIndex][0] =
					tess.svars.colors[tess.firstIndex][1] =
					tess.svars.colors[tess.firstIndex][2] = Q_ftol(1.0f);
				tess.svars.colors[tess.firstIndex][3] = lFade;
			}
			else if (surf->fade > 2.0f && surf->fade < 3.0f)
			{ //hack to fade out on RGB if desired (don't want to add more to CRenderableSurface) -rww
				tess.fade = true;
				lFade = Q_ftol(254.4f * (surf->fade - 2.0f));
				if (lFade < tess.svars.colors[tess.firstIndex][0])
				{ //don't set it unless the fade is less than the current r value (to avoid brightening suddenly before we start fading)
					tess.svars.colors[tess.firstIndex][0] =
						tess.svars.colors[tess.firstIndex][1] =
						tess.svars.colors[tess.firstIndex][2] = lFade;
				}
				tess.svars.colors[tess.firstIndex][3] = lFade;
			}
		}
#endif
	}
	else {
#endif

		R_BindVBO(surface->vbo);
		R_BindIBO(surface->ibo);
		tess.externalIBO = surface->ibo;

		glState.genShadows = surf->genShadows;
#ifdef _G2_GORE
	}
#endif
	int i = 0, mergeForward = 0, mergeBack = 0;
	GLvoid* firstIndexOffset = nullptr, * lastIndexOffset = nullptr;

	// merge this into any existing multidraw primitives
	mergeForward = -1;
	mergeBack = -1;
	firstIndexOffset = BUFFER_OFFSET(indexOffset * sizeof(glIndex_t));
	lastIndexOffset = BUFFER_OFFSET((indexOffset + numIndexes) * sizeof(glIndex_t));

	if (r_mergeMultidraws->integer)
	{
		i = 0;

		if (r_mergeMultidraws->integer == 1)
		{
			// lazy merge, only check the last primitive
			if (tess.multiDrawPrimitives)
			{
				i = tess.multiDrawPrimitives - 1;
			}
		}

		for (; i < tess.multiDrawPrimitives; i++)
		{
			if (tess.multiDrawLastIndex[i] == firstIndexOffset)
			{
				mergeBack = i;
			}

			if (lastIndexOffset == tess.multiDrawFirstIndex[i])
			{
				mergeForward = i;
			}
		}
	}

	// ">= 0" / "< 0" instead of "!= -1" / "== -1": same result (an index is -1 or a valid slot), and /analyze can see it is not negative
	if (mergeBack >= 0 && mergeForward < 0)
	{
		tess.multiDrawNumIndexes[mergeBack] += numIndexes;
		tess.multiDrawLastIndex[mergeBack] = tess.multiDrawFirstIndex[mergeBack] + tess.multiDrawNumIndexes[mergeBack];
		tess.multiDrawMinIndex[mergeBack] = MIN(tess.multiDrawMinIndex[mergeBack], minIndex);
		tess.multiDrawMaxIndex[mergeBack] = MAX(tess.multiDrawMaxIndex[mergeBack], maxIndex);
		backEnd.pc.c_multidrawsMerged++;
	}
	else if (mergeBack < 0 && mergeForward >= 0)
	{
		tess.multiDrawNumIndexes[mergeForward] += numIndexes;
		tess.multiDrawFirstIndex[mergeForward] = (glIndex_t*)firstIndexOffset;
		tess.multiDrawLastIndex[mergeForward] = tess.multiDrawFirstIndex[mergeForward] + tess.multiDrawNumIndexes[mergeForward];
		tess.multiDrawMinIndex[mergeForward] = MIN(tess.multiDrawMinIndex[mergeForward], minIndex);
		tess.multiDrawMaxIndex[mergeForward] = MAX(tess.multiDrawMaxIndex[mergeForward], maxIndex);
		backEnd.pc.c_multidrawsMerged++;
	}
	else if (mergeBack >= 0 && mergeForward >= 0)
	{
		tess.multiDrawNumIndexes[mergeBack] += numIndexes + tess.multiDrawNumIndexes[mergeForward];
		tess.multiDrawLastIndex[mergeBack] = tess.multiDrawFirstIndex[mergeBack] + tess.multiDrawNumIndexes[mergeBack];
		tess.multiDrawMinIndex[mergeBack] = MIN(tess.multiDrawMinIndex[mergeBack], MIN(tess.multiDrawMinIndex[mergeForward], minIndex));
		tess.multiDrawMaxIndex[mergeBack] = MAX(tess.multiDrawMaxIndex[mergeBack], MAX(tess.multiDrawMaxIndex[mergeForward], maxIndex));
		tess.multiDrawPrimitives--;

		if (mergeForward != tess.multiDrawPrimitives)
		{
			tess.multiDrawNumIndexes[mergeForward] = tess.multiDrawNumIndexes[tess.multiDrawPrimitives];
			tess.multiDrawFirstIndex[mergeForward] = tess.multiDrawFirstIndex[tess.multiDrawPrimitives];
		}
		backEnd.pc.c_multidrawsMerged += 2;
	}
	else if (mergeBack < 0 && mergeForward < 0)
	{
		tess.multiDrawNumIndexes[tess.multiDrawPrimitives] = numIndexes;
		tess.multiDrawFirstIndex[tess.multiDrawPrimitives] = (glIndex_t*)firstIndexOffset;
		tess.multiDrawLastIndex[tess.multiDrawPrimitives] = (glIndex_t*)lastIndexOffset;
		tess.multiDrawMinIndex[tess.multiDrawPrimitives] = minIndex;
		tess.multiDrawMaxIndex[tess.multiDrawPrimitives] = maxIndex;
		tess.multiDrawPrimitives++;
	}

	backEnd.pc.c_multidraws++;

	tess.numIndexes += numIndexes;
	tess.numVertexes += numVertexes;
	tess.useInternalVBO = qfalse;
	tess.dlightBits |= surf->dlightBits;

	glState.skeletalAnimation = qtrue;
}

/*
=================
R_LoadMDXM - load a Ghoul 2 Mesh file
=================
*/

int OldToNewRemapTable[72] = {
0,// Bone 0:   "model_root":           Parent: ""  (index -1)
1,// Bone 1:   "pelvis":               Parent: "model_root"  (index 0)
2,// Bone 2:   "Motion":               Parent: "pelvis"  (index 1)
3,// Bone 3:   "lfemurYZ":             Parent: "pelvis"  (index 1)
4,// Bone 4:   "lfemurX":              Parent: "pelvis"  (index 1)
5,// Bone 5:   "ltibia":               Parent: "pelvis"  (index 1)
6,// Bone 6:   "ltalus":               Parent: "pelvis"  (index 1)
6,// Bone 7:   "ltarsal":              Parent: "pelvis"  (index 1)
7,// Bone 8:   "rfemurYZ":             Parent: "pelvis"  (index 1)
8,// Bone 9:   "rfemurX":	            Parent: "pelvis"  (index 1)
9,// Bone10:   "rtibia":	            Parent: "pelvis"  (index 1)
10,// Bone11:   "rtalus":	            Parent: "pelvis"  (index 1)
10,// Bone12:   "rtarsal":              Parent: "pelvis"  (index 1)
11,// Bone13:   "lower_lumbar":         Parent: "pelvis"  (index 1)
12,// Bone14:   "upper_lumbar":	        Parent: "lower_lumbar"  (index 13)
13,// Bone15:   "thoracic":	            Parent: "upper_lumbar"  (index 14)
14,// Bone16:   "cervical":	            Parent: "thoracic"  (index 15)
15,// Bone17:   "cranium":              Parent: "cervical"  (index 16)
16,// Bone18:   "ceyebrow":	            Parent: "face_always_"  (index 71)
17,// Bone19:   "jaw":                  Parent: "face_always_"  (index 71)
18,// Bone20:   "lblip2":	            Parent: "face_always_"  (index 71)
19,// Bone21:   "leye":		            Parent: "face_always_"  (index 71)
20,// Bone22:   "rblip2":	            Parent: "face_always_"  (index 71)
21,// Bone23:   "ltlip2":               Parent: "face_always_"  (index 71)
22,// Bone24:   "rtlip2":	            Parent: "face_always_"  (index 71)
23,// Bone25:   "reye":		            Parent: "face_always_"  (index 71)
24,// Bone26:   "rclavical":            Parent: "thoracic"  (index 15)
25,// Bone27:   "rhumerus":             Parent: "thoracic"  (index 15)
26,// Bone28:   "rhumerusX":            Parent: "thoracic"  (index 15)
27,// Bone29:   "rradius":              Parent: "thoracic"  (index 15)
28,// Bone30:   "rradiusX":             Parent: "thoracic"  (index 15)
29,// Bone31:   "rhand":                Parent: "thoracic"  (index 15)
29,// Bone32:   "mc7":                  Parent: "thoracic"  (index 15)
34,// Bone33:   "r_d5_j1":              Parent: "thoracic"  (index 15)
35,// Bone34:   "r_d5_j2":              Parent: "thoracic"  (index 15)
35,// Bone35:   "r_d5_j3":              Parent: "thoracic"  (index 15)
30,// Bone36:   "r_d1_j1":              Parent: "thoracic"  (index 15)
31,// Bone37:   "r_d1_j2":              Parent: "thoracic"  (index 15)
31,// Bone38:   "r_d1_j3":              Parent: "thoracic"  (index 15)
32,// Bone39:   "r_d2_j1":              Parent: "thoracic"  (index 15)
33,// Bone40:   "r_d2_j2":              Parent: "thoracic"  (index 15)
33,// Bone41:   "r_d2_j3":              Parent: "thoracic"  (index 15)
32,// Bone42:   "r_d3_j1":			    Parent: "thoracic"  (index 15)
33,// Bone43:   "r_d3_j2":		        Parent: "thoracic"  (index 15)
33,// Bone44:   "r_d3_j3":              Parent: "thoracic"  (index 15)
34,// Bone45:   "r_d4_j1":              Parent: "thoracic"  (index 15)
35,// Bone46:   "r_d4_j2":	            Parent: "thoracic"  (index 15)
35,// Bone47:   "r_d4_j3":		        Parent: "thoracic"  (index 15)
36,// Bone48:   "rhang_tag_bone":	    Parent: "thoracic"  (index 15)
37,// Bone49:   "lclavical":            Parent: "thoracic"  (index 15)
38,// Bone50:   "lhumerus":	            Parent: "thoracic"  (index 15)
39,// Bone51:   "lhumerusX":	        Parent: "thoracic"  (index 15)
40,// Bone52:   "lradius":	            Parent: "thoracic"  (index 15)
41,// Bone53:   "lradiusX":	            Parent: "thoracic"  (index 15)
42,// Bone54:   "lhand":	            Parent: "thoracic"  (index 15)
42,// Bone55:   "mc5":		            Parent: "thoracic"  (index 15)
43,// Bone56:   "l_d5_j1":	            Parent: "thoracic"  (index 15)
44,// Bone57:   "l_d5_j2":	            Parent: "thoracic"  (index 15)
44,// Bone58:   "l_d5_j3":	            Parent: "thoracic"  (index 15)
43,// Bone59:   "l_d4_j1":	            Parent: "thoracic"  (index 15)
44,// Bone60:   "l_d4_j2":	            Parent: "thoracic"  (index 15)
44,// Bone61:   "l_d4_j3":	            Parent: "thoracic"  (index 15)
45,// Bone62:   "l_d3_j1":	            Parent: "thoracic"  (index 15)
46,// Bone63:   "l_d3_j2":	            Parent: "thoracic"  (index 15)
46,// Bone64:   "l_d3_j3":	            Parent: "thoracic"  (index 15)
45,// Bone65:   "l_d2_j1":	            Parent: "thoracic"  (index 15)
46,// Bone66:   "l_d2_j2":	            Parent: "thoracic"  (index 15)
46,// Bone67:   "l_d2_j3":	            Parent: "thoracic"  (index 15)
47,// Bone68:   "l_d1_j1":				Parent: "thoracic"  (index 15)
48,// Bone69:   "l_d1_j2":	            Parent: "thoracic"  (index 15)
48,// Bone70:   "l_d1_j3":				Parent: "thoracic"  (index 15)
52// Bone71:   "face_always_":			Parent: "cranium"  (index 17)
};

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

#ifndef REND2_SP
// MD->SJE parity (2026-10-13): the animation set (GLA) a mesh loads, the one its glm names or the master (tr_model.cpp)
qhandle_t R_SJE_ChooseAnimGLA(const char* meshName, const mdxmHeader_t* mdxm, qboolean fresh, qboolean server, char* usedName,
	int usedNameSize);
#endif // !REND2_SP

qboolean R_LoadMDXM(model_t* mod, void* buffer, const char* mod_name, qboolean& bAlreadyCached)
{
	PROFILE_ZONE("Load: model .glm");
	int					i = 0, l = 0, j = 0;
	mdxmHeader_t* pinmodel = nullptr, * mdxm = nullptr;
	mdxmLOD_t* lod = nullptr;
	mdxmSurface_t* surf = nullptr;
	int					version = 0;
	int					size = 0;
	mdxmSurfHierarchy_t* surfInfo = nullptr;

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
	mdxm = (mdxmHeader_t*)CModelCache->Allocate(size, buffer, mod_name, &bAlreadyFound, TAG_MODEL_GLM);
	mod->data.glm = (mdxmData_t*)Hunk_Alloc(sizeof(mdxmData_t), h_low);
	mod->data.glm->header = mdxm;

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

	if (mdxm->numBones > MAX_G2_BONES)
	{
		Com_Printf(S_COLOR_YELLOW  "R_LoadMDXM: model %s has too many bones for rend2\n", mdxm->name);
		return qfalse;
	}

	// first up, go load in the animation file we need that has the skeletal animation info for this model
#ifndef REND2_SP
	// MD->SJE parity (2026-10-13): the GLA the glm names, or the master one (R_SJE_ChooseAnimGLA, tr_model.cpp); the glm
	// keeps the name of the GLA actually loaded (G2API_GetGLAName: the game and cgame pick the animation.cfg from it)
	{
		char animNameToUse[MAX_QPATH];
		mdxm->animIndex = R_SJE_ChooseAnimGLA(mod_name, mdxm, (qboolean)!bAlreadyFound, qfalse, animNameToUse, sizeof animNameToUse);
		if (mdxm->animIndex)
		{
			Q_strncpyz(mdxm->animName, animNameToUse, sizeof mdxm->animName);
		}
	}
#else
	const char* anim_set = mdxm->animName;
#ifdef REND2_MOVIEDUELS
	// MovieDuels: with the Master animation style (g_animationStyleActive 1) the humanoid sets use the master
	// _humanoid set (md_animsets.h)
	anim_set = MD_AnimSetGLA(mdxm->animName, ri.Cvar_VariableIntegerValue(MD_ANIMSTYLE_ACTIVE_CVAR) == 1);
#endif
	mdxm->animIndex = RE_RegisterModel(va("%s.gla", anim_set));
#ifdef REND2_MOVIEDUELS
	if (anim_set != mdxm->animName && mdxm->animIndex)
	{
		const model_t* master_model = R_GetModelByHandle(mdxm->animIndex);
		if (master_model && master_model->data.gla
			&& !MD_SkeletonFitsMaster(mdxm->numBones, master_model->data.gla->numBones, mdxm->animName))
		{
			anim_set = mdxm->animName; // the master skeleton does not fit this mesh: keep its own set
			mdxm->animIndex = RE_RegisterModel(va("%s.gla", anim_set));
		}
	}
#endif
#endif

#ifdef REND2_SP // per-map GLA override (sv_mapname is an SP renderer cvar)
	char  animGLAName[MAX_QPATH];
	char* strippedName;
	char* slash = NULL;
	const char* mapname = sv_mapname->string;

	if (strcmp(mapname, "nomap"))
	{
		if (strrchr(mapname, '/'))	//maps in subfolders use the root name, ( presuming only one level deep!)
		{
			mapname = strrchr(mapname, '/') + 1;
		}
		//stripped name of GLA for this model (the set actually loaded)
		Q_strncpyz(animGLAName, anim_set, sizeof(animGLAName));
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
#endif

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
		Com_Printf(S_COLOR_YELLOW  "R_LoadMDXM: missing animation file %s for mesh %s\n", mdxm->animName, mdxm->name);
		return qfalse;
	}

#ifndef JK2_MODE
	// Same check as rd-vanilla: a mesh whose bone count does not match its skeleton (GLA) must not be
	// used. Its surfaces/bolts reference bones the skeleton does not have, and G2_ProcessSurfaceBolt2 ->
	// G2_TransformBone later reads outside the bone cache (crash). Old JK2 meshes (72 bones on
	// _humanoid) are still allowed, they are converted.
	{
		const model_t* anim_model = R_GetModelByHandle(mdxm->animIndex);
		if (anim_model && anim_model->data.gla && anim_model->data.gla->numBones != mdxm->numBones
			&& !isAnOldModelFile)
		{
			ri.Printf(PRINT_WARNING, "R_LoadMDXM: %s has different bones than anim (%i != %i)\n", mod_name,
				mdxm->numBones, anim_model->data.gla->numBones);
			return qfalse;
		}
	}
#endif

	mod->numLods = mdxm->numLODs - 1;	//copy this up to the model for ease of use - it wil get inced after this.

	surfInfo = reinterpret_cast<mdxmSurfHierarchy_t*>(reinterpret_cast<byte*>(mdxm) + mdxm->ofsSurfHierarchy);
	for (i = 0; i < mdxm->numSurfaces; i++)
	{
		LL(surfInfo->numChildren);
		LL(surfInfo->parentIndex);

		Q_strlwr(surfInfo->name);	//just in case

		if (strlen(surfInfo->name) >= 4 && !strcmp(&surfInfo->name[strlen(surfInfo->name) - 4], "_off"))
		{
			surfInfo->name[strlen(surfInfo->name) - 4] = 0;	//remove "_off" from name
		}

		if (surfInfo->shader[0] == '[')
		{
			surfInfo->shader[0] = 0;	//kill the stupid [nomaterial] since carcass doesn't
		}

		// do all the children indexs
		for (j = 0; j < surfInfo->numChildren; j++)
		{
			LL(surfInfo->childIndexes[j]);
		}

		shader_t* sh = nullptr;
		// get the shader name
		sh = R_FindShader(surfInfo->shader, lightmapsNone, stylesDefault, qtrue);
		// insert it in the surface list
		if (sh->defaultShader)
		{
			surfInfo->shaderIndex = 0;
		}
		else
		{
			surfInfo->shaderIndex = sh->index;
		}

		CModelCache->StoreShaderRequest(mod_name, &surfInfo->shader[0], &surfInfo->shaderIndex);

		// find the next surface
		surfInfo = reinterpret_cast<mdxmSurfHierarchy_t*>((byte*)surfInfo + offsetof(mdxmSurfHierarchy_t, childIndexes) + sizeof(int) * surfInfo->numChildren);
	}

	// swap all the LOD's	(we need to do the middle part of this even for intel, because of shader reg and err-check)
	lod = reinterpret_cast<mdxmLOD_t*>(reinterpret_cast<byte*>(mdxm) + mdxm->ofsLODs);
	for (l = 0; l < mdxm->numLODs; l++)
	{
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

			if (surf->numVerts > SHADER_MAX_VERTEXES) {
				Com_Error(
					ERR_DROP,
					"R_LoadMDXM: %s has more than %i verts on a surface (%i)",
					mod_name,
					SHADER_MAX_VERTEXES,
					surf->numVerts);
			}
			if (surf->numTriangles * 3 > SHADER_MAX_INDEXES) {
				Com_Error(
					ERR_DROP,
					"R_LoadMDXM: %s has more than %i triangles on a surface (%i)",
					mod_name,
					SHADER_MAX_INDEXES / 3,
					surf->numTriangles);
			}

			// change to surface identifier
			surf->ident = SF_MDX;
			// register the shaders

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

	// Make a copy on the GPU
	lod = reinterpret_cast<mdxmLOD_t*>(reinterpret_cast<byte*>(mdxm) + mdxm->ofsLODs);

	mod->data.glm->vboModels = (mdxmVBOModel_t*)Hunk_Alloc(sizeof(mdxmVBOModel_t) * mdxm->numLODs, h_low);
	for (l = 0; l < mdxm->numLODs; l++)
	{
		mdxmVBOModel_t* vboModel = &mod->data.glm->vboModels[l];
		mdxmVBOMesh_t* vboMeshes = nullptr;

		vec3_t* verts = nullptr;
		uint32_t* normals = nullptr;
		vec2_t* texcoords = nullptr;
		byte* bonerefs = nullptr;
		byte* weights = nullptr;
		uint32_t* tangents = nullptr;

		byte* data = nullptr;
		int dataSize = 0;
		int ofsPosition = 0, ofsNormals = 0, ofsTexcoords = 0, ofsBoneRefs = 0, ofsWeights = 0, ofsTangents = 0, ofsColor = 0, ofsLMCoords = 0, ofsLightDir = 0;
		int stride = 0;
		int numVerts = 0;
		int numTriangles = 0;

		// +1 to add total vertex count
		int* baseVertexes = (int*)Hunk_AllocateTempMemory(sizeof(int) * (static_cast<unsigned long long>(mdxm->numSurfaces) + 1));
		int* indexOffsets = (int*)Hunk_AllocateTempMemory(sizeof(int) * mdxm->numSurfaces);

		vboModel->numVBOMeshes = mdxm->numSurfaces;
		vboModel->vboMeshes = (mdxmVBOMesh_t*)Hunk_Alloc(sizeof(mdxmVBOMesh_t) * mdxm->numSurfaces, h_low);
		vboMeshes = vboModel->vboMeshes;

		surf = reinterpret_cast<mdxmSurface_t*>(reinterpret_cast<byte*>(lod) + sizeof(mdxmLOD_t) + (mdxm->numSurfaces * sizeof(mdxmLODSurfOffset_t)));

		// Calculate the required size of the vertex buffer.
		for (int n = 0; n < mdxm->numSurfaces; n++)
		{
			baseVertexes[n] = numVerts;
			indexOffsets[n] = numTriangles * 3;

			numVerts += surf->numVerts;
			numTriangles += surf->numTriangles;

			surf = (mdxmSurface_t*)((byte*)surf + surf->ofsEnd);
		}

		baseVertexes[mdxm->numSurfaces] = numVerts;

		dataSize += numVerts * sizeof(*verts);
		dataSize += numVerts * sizeof(*normals);
		dataSize += numVerts * sizeof(*texcoords);
		dataSize += numVerts * sizeof(*weights) * 4;
		dataSize += numVerts * sizeof(*bonerefs) * 4;
		dataSize += numVerts * sizeof(*tangents);
		dataSize += sizeof(vec4_t) + sizeof(vec2_t) + sizeof(uint32_t);

		// Allocate and write to memory
		data = (byte*)Hunk_AllocateTempMemory(dataSize);

		ofsPosition = stride;
		verts = (vec3_t*)(data + ofsPosition);
		stride += sizeof(*verts);

		ofsNormals = stride;
		normals = (uint32_t*)(data + ofsNormals);
		stride += sizeof(*normals);

		ofsTexcoords = stride;
		texcoords = (vec2_t*)(data + ofsTexcoords);
		stride += sizeof(*texcoords);

		ofsBoneRefs = stride;
		bonerefs = data + ofsBoneRefs;
		stride += sizeof(*bonerefs) * 4;

		ofsWeights = stride;
		weights = data + ofsWeights;
		stride += sizeof(*weights) * 4;

		ofsTangents = stride;
		tangents = (uint32_t*)(data + ofsTangents);
		stride += sizeof(*tangents);

		ofsColor = dataSize - (sizeof(vec4_t) + sizeof(vec2_t) + sizeof(uint32_t));
		float* color = (float*)(data + ofsColor);
		VectorSet4(color, 1.0f, 1.0f, 1.0f, 1.0f);

		ofsLMCoords = dataSize - (sizeof(vec2_t) + sizeof(uint32_t));
		float* lmTcs = (float*)(data + ofsLMCoords);
		VectorSet2(lmTcs, 0.0f, 0.0f);

		ofsLightDir = dataSize - sizeof(uint32_t);
		uint32_t* lightdir = (uint32_t*)(data + ofsLightDir);
		*lightdir = 0;

		// Fill in the index buffer and compute tangents
		glIndex_t* indices = (glIndex_t*)Hunk_AllocateTempMemory(sizeof(glIndex_t) * numTriangles * 3);
		glIndex_t* index = indices;
		uint32_t* tangentsf = (uint32_t*)Hunk_AllocateTempMemory(sizeof(uint32_t) * numVerts);

		surf = reinterpret_cast<mdxmSurface_t*>(reinterpret_cast<byte*>(lod) + sizeof(mdxmLOD_t) + (mdxm->numSurfaces * sizeof(mdxmLODSurfOffset_t)));

		for (int n = 0; n < mdxm->numSurfaces; n++)
		{
			mdxmTriangle_t* t = reinterpret_cast<mdxmTriangle_t*>(reinterpret_cast<byte*>(surf) + surf->ofsTriangles);
			glIndex_t* surf_indices = (glIndex_t*)Hunk_AllocateTempMemory(sizeof(glIndex_t) * surf->numTriangles * 3);
			glIndex_t* surf_index = surf_indices;

			for (int k = 0; k < surf->numTriangles; k++, index += 3, surf_index += 3)
			{
				index[0] = t[k].indexes[0] + baseVertexes[n];
				assert(index[0] >= 0 && index[0] < (unsigned)numVerts);

				index[1] = t[k].indexes[1] + baseVertexes[n];
				assert(index[1] >= 0 && index[1] < (unsigned)numVerts);

				index[2] = t[k].indexes[2] + baseVertexes[n];
				assert(index[2] >= 0 && index[2] < (unsigned)numVerts);

				surf_index[0] = t[k].indexes[0];
				surf_index[1] = t[k].indexes[1];
				surf_index[2] = t[k].indexes[2];
			}

			// Build tangent space
			mdxmVertex_t* vertices = (mdxmVertex_t*)((byte*)surf + surf->ofsVerts);
			mdxmVertexTexCoord_t* textureCoordinates = (mdxmVertexTexCoord_t*)(vertices + surf->numVerts);

			R_CalcMikkTSpaceGlmSurface(
				surf->numTriangles,
				vertices,
				textureCoordinates,
				tangentsf + baseVertexes[n],
				surf_indices
			);

			Hunk_FreeTempMemory(surf_indices);

			surf = (mdxmSurface_t*)((byte*)surf + surf->ofsEnd);
		}

		assert(index == (indices + numTriangles * 3));

		surf = reinterpret_cast<mdxmSurface_t*>(reinterpret_cast<byte*>(lod) + sizeof(mdxmLOD_t) + (mdxm->numSurfaces * sizeof(mdxmLODSurfOffset_t)));

		for (int n = 0; n < mdxm->numSurfaces; n++)
		{
			// Positions and normals
			mdxmVertex_t* v = reinterpret_cast<mdxmVertex_t*>(reinterpret_cast<byte*>(surf) + surf->ofsVerts);
			int* boneRef = reinterpret_cast<int*>(reinterpret_cast<byte*>(surf) + surf->ofsBoneReferences);

			for (int k = 0; k < surf->numVerts; k++)
			{
				VectorCopy(v[k].vertCoords, *verts);
				*normals = R_VboPackNormal(v[k].normal);

				verts = (vec3_t*)((byte*)verts + stride);
				normals = (uint32_t*)((byte*)normals + stride);
			}

			// Weights
			for (int k = 0; k < surf->numVerts; k++)
			{
				int numWeights = G2_GetVertWeights(&v[k]);
				int lastWeight = 255;
				int lastInfluence = numWeights - 1;
				for (int w = 0; w < lastInfluence; w++)
				{
					float weight = G2_GetVertBoneWeightNotSlow(&v[k], w);
					weights[w] = (byte)(weight * 255.0f);
					int packedIndex = G2_GetVertBoneIndex(&v[k], w);
					bonerefs[w] = boneRef[packedIndex];

					lastWeight -= weights[w];
				}

#ifdef DEBUG

				assert(lastWeight > 0);
#endif

				// Ensure that all the weights add up to 1.0
				weights[lastInfluence] = lastWeight;
				int packedIndex = G2_GetVertBoneIndex(&v[k], lastInfluence);
				bonerefs[lastInfluence] = boneRef[packedIndex];

				// Fill in the rest of the info with zeroes.
				for (int w = numWeights; w < 4; w++)
				{
					weights[w] = 0;
					bonerefs[w] = 0;
				}

				weights += stride;
				bonerefs += stride;
			}

			// Texture coordinates
			mdxmVertexTexCoord_t* tc = (mdxmVertexTexCoord_t*)(v + surf->numVerts);
			for (int k = 0; k < surf->numVerts; k++)
			{
				(*texcoords)[0] = tc[k].texCoords[0];
				(*texcoords)[1] = tc[k].texCoords[1];

				texcoords = (vec2_t*)((byte*)texcoords + stride);
			}

			for (int k = 0; k < surf->numVerts; k++)
			{
				*tangents = *(tangentsf + baseVertexes[n] + k);
				tangents = (uint32_t*)((byte*)tangents + stride);
			}

			surf = (mdxmSurface_t*)((byte*)surf + surf->ofsEnd);
		}

		const char* modelName = strrchr(mdxm->name, '/');
		if (modelName == NULL)
		{
			modelName = mdxm->name;
		}
		VBO_t* vbo = R_CreateVBO(data, dataSize, VBO_USAGE_STATIC, mod_name);
		IBO_t* ibo = R_CreateIBO((byte*)indices, sizeof(glIndex_t) * numTriangles * 3, VBO_USAGE_STATIC, mod_name);

		Hunk_FreeTempMemory(data);
		Hunk_FreeTempMemory(tangentsf);
		Hunk_FreeTempMemory(indices);

		vbo->offsets[ATTR_INDEX_POSITION] = ofsPosition;
		vbo->offsets[ATTR_INDEX_NORMAL] = ofsNormals;
		vbo->offsets[ATTR_INDEX_TEXCOORD0] = ofsTexcoords;
		vbo->offsets[ATTR_INDEX_BONE_INDEXES] = ofsBoneRefs;
		vbo->offsets[ATTR_INDEX_BONE_WEIGHTS] = ofsWeights;
		vbo->offsets[ATTR_INDEX_TANGENT] = ofsTangents;

		vbo->offsets[ATTR_INDEX_COLOR] = ofsColor;
		vbo->offsets[ATTR_INDEX_TEXCOORD1] = ofsLMCoords;
		vbo->offsets[ATTR_INDEX_TEXCOORD2] = ofsLMCoords;
		vbo->offsets[ATTR_INDEX_TEXCOORD3] = ofsLMCoords;
		vbo->offsets[ATTR_INDEX_TEXCOORD4] = ofsLMCoords;
		vbo->offsets[ATTR_INDEX_LIGHTDIRECTION] = ofsLightDir;

		vbo->strides[ATTR_INDEX_POSITION] = stride;
		vbo->strides[ATTR_INDEX_NORMAL] = stride;
		vbo->strides[ATTR_INDEX_TEXCOORD0] = stride;
		vbo->strides[ATTR_INDEX_BONE_INDEXES] = stride;
		vbo->strides[ATTR_INDEX_BONE_WEIGHTS] = stride;
		vbo->strides[ATTR_INDEX_TANGENT] = stride;

		vbo->strides[ATTR_INDEX_COLOR] = sizeof(vec4_t);
		vbo->strides[ATTR_INDEX_TEXCOORD1] = sizeof(vec2_t);
		vbo->strides[ATTR_INDEX_TEXCOORD2] = sizeof(vec2_t);
		vbo->strides[ATTR_INDEX_TEXCOORD3] = sizeof(vec2_t);
		vbo->strides[ATTR_INDEX_TEXCOORD4] = sizeof(vec2_t);
		vbo->strides[ATTR_INDEX_LIGHTDIRECTION] = sizeof(uint32_t);

		vbo->sizes[ATTR_INDEX_POSITION] = sizeof(*verts);
		vbo->sizes[ATTR_INDEX_NORMAL] = sizeof(*normals);
		vbo->sizes[ATTR_INDEX_TEXCOORD0] = sizeof(*texcoords);
		vbo->sizes[ATTR_INDEX_BONE_WEIGHTS] = sizeof(*weights);
		vbo->sizes[ATTR_INDEX_BONE_INDEXES] = sizeof(*bonerefs);
		vbo->sizes[ATTR_INDEX_TANGENT] = sizeof(*tangents);

		vbo->sizes[ATTR_INDEX_COLOR] = sizeof(vec4_t);
		vbo->sizes[ATTR_INDEX_TEXCOORD1] = sizeof(vec2_t);
		vbo->sizes[ATTR_INDEX_TEXCOORD2] = sizeof(vec2_t);
		vbo->sizes[ATTR_INDEX_TEXCOORD3] = sizeof(vec2_t);
		vbo->sizes[ATTR_INDEX_TEXCOORD4] = sizeof(vec2_t);
		vbo->sizes[ATTR_INDEX_LIGHTDIRECTION] = sizeof(uint32_t);

		vbo->stepRates[ATTR_INDEX_COLOR] = MAX_INSTANCES;
		vbo->stepRates[ATTR_INDEX_TEXCOORD1] = MAX_INSTANCES;
		vbo->stepRates[ATTR_INDEX_TEXCOORD2] = MAX_INSTANCES;
		vbo->stepRates[ATTR_INDEX_TEXCOORD3] = MAX_INSTANCES;
		vbo->stepRates[ATTR_INDEX_TEXCOORD4] = MAX_INSTANCES;
		vbo->stepRates[ATTR_INDEX_LIGHTDIRECTION] = MAX_INSTANCES;

		surf = reinterpret_cast<mdxmSurface_t*>(reinterpret_cast<byte*>(lod) + sizeof(mdxmLOD_t) + (mdxm->numSurfaces * sizeof(mdxmLODSurfOffset_t)));

		for (int n = 0; n < mdxm->numSurfaces; n++)
		{
			vboMeshes[n].vbo = vbo;
			vboMeshes[n].ibo = ibo;

			vboMeshes[n].indexOffset = indexOffsets[n];
			vboMeshes[n].minIndex = baseVertexes[n];
			vboMeshes[n].maxIndex = baseVertexes[n + 1] - 1;
			vboMeshes[n].numVertexes = surf->numVerts;
			vboMeshes[n].numIndexes = surf->numTriangles * 3;

			surf = (mdxmSurface_t*)((byte*)surf + surf->ofsEnd);
		}

		vboModel->vbo = vbo;
		vboModel->ibo = ibo;

		Hunk_FreeTempMemory(indexOffsets);
		Hunk_FreeTempMemory(baseVertexes);

		lod = (mdxmLOD_t*)((byte*)lod + lod->ofsEnd);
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
	// Move the whole thing down CHILD_PADDING amount in memory, clear the new
	// preceding space, and increment the end pointer.

	i = boneIndex + 1;

	// Now add CHILD_PADDING amount to every offset beginning at the offset of
	// the bone that was moved.
	while (i < mdxa->numBones)
	{
		offsets->offsets[i] += CHILD_PADDING;
		i++;
	}

	mdxa->ofsFrames += CHILD_PADDING;
	mdxa->ofsCompBonePool += CHILD_PADDING;
	mdxa->ofsEnd += CHILD_PADDING;
	// ofsSkel does not need to be updated because we are only moving memory
	// after that point.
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
static int BoneParentChildIndex(
	mdxaHeader_t* mdxa,
	mdxaSkelOffsets_t* offsets,
	mdxaSkel_t* boneInfo,
	qboolean child)
{
	int i = 0;
	int matchindex = -1;
	mdxaSkel_t* bone;
	const char* match = NULL;

	while (BoneHierarchyList[i])
	{
		if (!Q_stricmp(boneInfo->name, BoneHierarchyList[i]))
		{
			// we have a match, the slot above this will be our desired parent.
			// (or below for child)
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
	PROFILE_ZONE("Load: animation .gla");
	mdxaHeader_t* pinmodel = nullptr, * mdxa = nullptr;
	int version = 0;
	int size = 0;
#ifdef CREATE_LIMB_HIERARCHY
	int oSize = 0;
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
	// read some fields from the binary, but only LittleLong() them when we know this wasn't an
	// already-cached model...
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
		Com_Printf(
			S_COLOR_YELLOW "R_LoadMDXA: %s has wrong version (%i should be %i)\n",
			mod_name,
			version,
			MDXA_VERSION);
		return qfalse;
	}

	mod->type = MOD_MDXA;
	mod->dataSize += size;

	qboolean bAlreadyFound = qfalse;

#ifdef CREATE_LIMB_HIERARCHY
	oSize = size;

	int childNumber = (NUM_ROOTPARENTS + NUM_OTHERPARENTS);

	// Allocate us some extra space so we can shift memory down.
	size += (childNumber * (CHILD_PADDING * 8));
#endif // CREATE_LIMB_HIERARCHY

	mdxa = (mdxaHeader_t*)CModelCache->Allocate(
		size, buffer, mod_name, &bAlreadyFound, TAG_MODEL_GLA);
	mod->data.gla = mdxa;

	if (bAlreadyCached != bAlreadyFound)
	{
		Com_Printf(S_COLOR_YELLOW "R_LoadMDXA: cache flag mismatch for %s (caller:%d cache:%d)\n", mod_name, bAlreadyCached, bAlreadyFound);
	}

	if (!bAlreadyFound)
	{
#ifdef CREATE_LIMB_HIERARCHY
		memcpy(mdxa, buffer, oSize);
#else
		// horrible new hackery, if !bAlreadyFound then we've just done a
		// tag-morph, so we need to set the bool reference passed into this
		// function to true, to tell the caller NOT to do an
		// ri.FS_Freefile since we've hijacked that memory block...
		//
		// Aaaargh. Kill me now...
		//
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

		sizeMarker = (byte*)mdxa + mdxa->ofsEnd;

		// rww - This is probably temporary until we put actual hierarchy in
		// for the models.  It is necessary for the correct operation of
		// ragdoll.
		mdxaSkelOffsets_t* offsets = (mdxaSkelOffsets_t*)((byte*)mdxa + sizeof(mdxaHeader_t));

		for (i = 0; i < mdxa->numBones; i++)
		{
			boneInfo = (mdxaSkel_t*)((byte*)offsets + offsets->offsets[i]);

			if (boneInfo)
			{
				char* bname = boneInfo->name;

				if (BoneIsRootParent(bname))
				{
					// These are the main parent bones. We don't want to change
					// their parents, but we want to give them children.
					ShiftMemoryDown(offsets, mdxa, i, &sizeMarker);

					boneInfo = (mdxaSkel_t*)((byte*)offsets + offsets->offsets[i]);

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
					{ // unless it's last in the chain it has the next bone as a child.
						ShiftMemoryDown(offsets, mdxa, i, &sizeMarker);

						boneInfo = (mdxaSkel_t*)
							((byte*)mdxa + sizeof(mdxaHeader_t) + offsets->offsets[i]);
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

					// Before we set the parent we want to remove this as a
					// child for whoever was parenting it.
					int oldParent = boneInfo->parent;

					if (oldParent > -1)
					{
						boneParent = (mdxaSkel_t*)
							((byte*)offsets + offsets->offsets[oldParent]);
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
							{ // this bone is the child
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

					// Now that we have cleared the original parent of
					// ownership, mark the bone's new parent.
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
#endif // CREATE_LIMB_HIERARCHY

	if (mdxa->numFrames < 1)
	{
		Com_Printf(S_COLOR_YELLOW "R_LoadMDXA: %s has no frames\n", mod_name);
		return qfalse;
	}

	if (bAlreadyFound)
	{
		return qtrue; // All done, stop here, do not LittleLong() etc. Do not pass go...
	}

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
	return 1;
}

void G2_VertCacheEnd(CBoneCache* bc, const mdxmSurface_t* surface, const float* scale, const float* verts, const int begin)
{
	CBoneCache::SVertCache& vc = bc->mVertCache[surface->thisSurfaceIndex];
	const size_t n = static_cast<size_t>(surface->numVerts) * 5;
	if (bc->mVerify)
	{
		g2Fast.surfMade++;
	}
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