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

#pragma once

#ifdef SP_GAME
#include "qcommon/q_shared.h"
#include "qcommon/qcommon.h"
#endif
#include "qcommon/cm_polylib.h"
#ifndef SP_GAME
#include "qcommon/cm_public.h"
#include "qcommon/qcommon.h"

#define	MAX_SUBMODELS			512
#endif

#define	BOX_MODEL_HANDLE	(MAX_SUBMODELS-1)

#ifdef SP_GAME
struct Point
{
	long x, y;
};

using cNode_t = struct
{
#else
#define CAPSULE_MODEL_HANDLE	(MAX_SUBMODELS-2)

struct Point
{
	long x, y;
};

using cNode_t = struct cNode_s
{
#endif
	cplane_t* plane;
	int children[2]; // negative numbers are leafs
};

#ifdef SP_GAME
using cLeaf_t = struct
{
#else
using cLeaf_t = struct cLeaf_s
{
#endif
	int cluster;
	int area;

	ptrdiff_t firstLeafBrush;
	int numLeafBrushes;

	ptrdiff_t firstLeafSurface;
	int numLeafSurfaces;

	int accelRoot; // cm_accel: 1 + index into clipMap_t::accelNodes, 0 = no hierarchy for this leaf
};

// cm_accel (from NicJK Unlimited): per-leaf bounding volume hierarchy over the leaf's brush list
// (see CM_BuildLeafAccel). Inner node: count == 0, children are nodes[first] and nodes[first+1].
// Leaf node: count > 0, items are accelItems[first .. first+count-1]; each item is the position k
// of a brush inside its BSP leaf's brush list.
using cmAccelNode_t = struct cmAccelNode_s
{
	vec3_t mins;
	int first;
	vec3_t maxs;
	int count;
};

#define	CM_ACCEL_MIN_LEAF_BRUSHES	24		// leaves with fewer brushes are walked linearly
#define	CM_ACCEL_NODE_ITEMS			4		// max brushes in a hierarchy leaf node
#define	CM_ACCEL_MAX_CANDIDATES		4096	// more overlapping brushes than this -> linear walk

using cmodel_t = struct cmodel_s
{
	vec3_t mins, maxs;
	cLeaf_t leaf; // submodels don't reference the main tree
#ifndef SP_GAME
	int firstNode; // only for cmodel[0] (for the main and bsp instances)
#endif
};

using cbrushside_t = struct cbrushside_s
{
	cplane_t* plane;
	int shaderNum;
};

using cbrush_t = struct cbrush_s
{
	int shaderNum; // the shader that determined the contents
	int contents;
	vec3_t bounds[2];
	cbrushside_t* sides;
	unsigned short numsides;
	unsigned short boundsUsable; // cm_accel: bounds[] really contain the brush (first six sides are the axial planes)
	int checkcount; // to avoid repeated testings (int: clipMap_t::checkcount is an int and passes 65535 within
	// seconds; the 16-bit copy never matched after that, so shared brushes were tested again)
};

class CCMShader
{
public:
	char shader[MAX_QPATH];
	CCMShader* mNext;
	int surfaceFlags;
	int contentFlags;

#ifdef SP_GAME
	const char* GetName() const { return shader; }
	CCMShader* GetNext() const { return mNext; }
#else
	const char* GetName(void) const { return shader; }
	CCMShader* GetNext(void) const { return mNext; }
#endif
	void SetNext(CCMShader* next) { mNext = next; }

#ifdef SP_GAME
	static void Destroy()
	{}
};

using cPatch_t = struct
{
#else
	static void Destroy(void)
	{}
};

using cPatch_t = struct cPatch_s
{
#endif
	int checkcount; // to avoid repeated testings
	int surfaceFlags;
	int contents;
	struct patchCollide_s* pc;
};

#ifdef SP_GAME
using cArea_t = struct
{
	int floodnum;
	int floodvalid;
};

using clipMap_t = struct
{
#else
using cArea_t = struct cArea_s
{
	int floodnum;
	int floodvalid;
};

using clipMap_t = struct clipMap_s
{
#endif
	char name[MAX_QPATH];

	int numShaders;
	//dshader_t	*shaders;
	CCMShader* shaders;

	int numBrushSides;
	cbrushside_t* brushsides;

	int numPlanes;
	cplane_t* planes;

	int numNodes;
	cNode_t* nodes;

	int numLeafs;
	cLeaf_t* leafs;

	int numLeafBrushes;
	int* leafbrushes;

	int numLeafSurfaces;
	int* leafsurfaces;

	int numSubModels;
	cmodel_t* cmodels;

	int numBrushes;
	cbrush_t* brushes;

	int numClusters;
	int clusterBytes;
	byte* visibility;
	qboolean vised; // if false, visibility is just a single cluster of ffs

	int numEntityChars;
	char* entityString;

	int numAreas;
	cArea_t* areas;
	int* areaPortals; // [ numAreas*numAreas ] reference counts

	int numSurfaces;
	cPatch_t** surfaces; // non-patches will be NULL

	int floodvalid;
	int checkcount; // incremented on each trace

	int numAccelNodes; // cm_accel: per-leaf brush hierarchies, all leaves in one pool
	cmAccelNode_t* accelNodes;
	int numAccelItems;
	int* accelItems;
};

// keep 1/8 unit away to keep the position valid before network snapping
// and to avoid various numeric issues
#ifdef SP_GAME
constexpr auto SURFACE_CLIP_EPSILON = 0.125;
#else
#define	SURFACE_CLIP_EPSILON	(0.125)
#endif

extern clipMap_t cmg; //rwwRMG - changed from cm
extern int c_pointcontents;
extern int c_traces, c_brush_traces, c_patch_traces;
extern cvar_t* cm_noAreas;
extern cvar_t* cm_noCurves;
extern cvar_t* cm_playerCurveClip;
#ifndef SP_GAME
extern cvar_t* cm_extraVerbose;
#endif
extern cvar_t* cm_accel;
extern cvar_t* cm_accelVerify;

// cm_accel: the moving trace volume as a segment plus half-extents, for swept culling against boxes
using cmSweep_t = struct cmSweep_s
{
	int use; // 0 for position tests / when cm_accel is off
	float start[3];
	float delta[3]; // end - start
	float invDelta[3]; // 1/delta, unused where delta is 0
	float ext[3]; // half-size of the trace volume plus a safety margin
};

#define	CM_SWEEP_MARGIN		1.0f	// > SURFACE_CLIP_EPSILON; brushes are effectively that much larger

extern thread_local cmSweep_t cm_sweep;
extern thread_local int cm_accelActive;

// true when the swept volume can touch the box [mins,maxs]
static inline bool CM_SweepTouchesBox(const cmSweep_t* sw, const float* mins, const float* maxs)
{
	float tmin = 0.0f, tmax = 1.0f;

	for (int a = 0; a < 3; a++)
	{
		const float lo = mins[a] - sw->ext[a] - sw->start[a];
		const float hi = maxs[a] + sw->ext[a] - sw->start[a];

		if (sw->delta[a] == 0.0f)
		{
			if (lo > 0.0f || hi < 0.0f)
			{
				return false;
			}
			continue;
		}
		float t0 = lo * sw->invDelta[a];
		float t1 = hi * sw->invDelta[a];
		if (t0 > t1)
		{
			const float t = t0;
			t0 = t1;
			t1 = t;
		}
		if (t0 > tmin) tmin = t0;
		if (t1 < tmax) tmax = t1;
		if (tmin > tmax)
		{
			return false;
		}
	}
	return true;
}

void CM_BuildLeafAccel(clipMap_t& cm);
int CM_AccelCollect(const clipMap_t* local, const cLeaf_t* leaf, const vec3_t mins, const vec3_t maxs, const cmSweep_t* sweep, int* out, int maxOut);

#ifdef SP_GAME
extern clipMap_t SubBSP[MAX_SUB_BSP];
extern int NumSubBSP;

// cm_test.c

// Used for oriented capsule collision detection
using sphere_t = struct
{
#else
// cm_test.c

// Used for oriented capsule collision detection
using sphere_t = struct sphere_s
{
#endif
	qboolean use;
	float radius;
	float halfheight;
	vec3_t offset;
};

using traceWork_t = struct traceWork_s
{
	//rwwRMG - modified
	vec3_t start = { 0, 0, 0 };
	vec3_t end = { 0, 0, 0 };
	vec3_t size[2] = { { 0, 0, 0 },{ 0, 0, 0 } }; // size of the box being swept through the model
	vec3_t offsets[8] = { { 0, 0, 0 },{ 0, 0, 0 },{ 0, 0, 0 },{ 0, 0, 0 },{ 0, 0, 0 },{ 0, 0, 0 },{ 0, 0, 0 },{ 0, 0, 0 } }; // [signbits][x] = either size[0][x] or size[1][x]
#ifdef SP_GAME
	float maxOffset = 0.0f; // longest corner length from origin
#else
	float maxOffset = 0; // longest corner length from origin
#endif
	vec3_t extents = { 0, 0, 0 }; // greatest of abs(size[0]) and abs(size[1])

#ifdef SP_GAME
	vec3_t bounds[2] = { { 0, 0, 0 },{ 0, 0, 0 } }; // enclosing box of start and end surrounding by size
	vec3pair_t localBounds = { { 0, 0, 0 },{ 0, 0, 0 } }; // enclosing box of start and end surrounding by size for a segment
#endif

	vec3_t modelOrigin = { 0, 0, 0 }; // origin of the model tracing through
	int contents = 0; // ored contents of the model tracing through
	qboolean isPoint = qfalse; // optimized case

#ifdef SP_GAME
	sphere_t sphere = { qfalse, 0.0f, 0.0f,{ 0, 0, 0 } }; // sphere for oriendted capsule collision

	float baseEnterFrac = 0.0f; // global enter fraction (before processing subsections of the brush)
	float baseLeaveFrac = 1.0f; // global leave fraction (before processing subsections of the brush)
	float enterFrac = 0.0f; // fraction where the ray enters the brush
	float leaveFrac = 1.0f; // fraction where the ray leaves the brush
#else
	sphere_t sphere = { qfalse, 0, 0,{ 0, 0, 0 } }; // sphere for oriendted capsule collision

	//rwwRMG - added:
	vec3pair_t bounds = { { 0, 0, 0 },{ 0, 0, 0 } }; // enclosing box of start and end surrounding by size
	vec3pair_t localBounds = { { 0, 0, 0 },{ 0, 0, 0 } }; // enclosing box of start and end surrounding by size for a segment

	float baseEnterFrac = 0; // global enter fraction (before processing subsections of the brush)
	float baseLeaveFrac = 0; // global leave fraction (before processing subsections of the brush)
	float enterFrac = 0; // fraction where the ray enters the brush
	float leaveFrac = 0; // fraction where the ray leaves the brush
#endif
	cbrushside_t* leadside = nullptr;
	cplane_t* clipplane = nullptr;
	bool startout = false;
	bool getout = false;

#ifdef SP_GAME
	trace_t trace; // returned from trace call
#endif
	// make sure nothing goes under here for Ghoul2 collision purposes
};

using leafList_t = struct leafList_s
{
	int count;
	int maxcount;
	qboolean overflowed;
	int* list;
	vec3_t bounds[2];
	int lastLeaf; // for overflows where each leaf can't be stored individually
	void (*storeLeafs)(leafList_s* ll, int nodenum);
};

void CM_StoreLeafs(leafList_t* ll, int nodenum);
void CM_StoreBrushes(leafList_t* ll, int nodenum);

void CM_BoxLeafnums_r(leafList_t* ll, int nodenum);

cmodel_t* CM_clip_handleToModel(clipHandle_t handle, clipMap_t** clip_map = nullptr);

#ifdef SP_GAME
void CM_CleanLeafCache();

// cm_load.c
void CM_ModelBounds(clipMap_t& cm, clipHandle_t model, vec3_t mins, vec3_t maxs);

// cm_patch.c

patchCollide_s* CM_GeneratePatchCollide(int width, int height, vec3_t* points);
void CM_TraceThroughPatchCollide(traceWork_t* tw, const patchCollide_s* pc);
#else
// cm_patch.c

struct patchCollide_s* CM_GeneratePatchCollide(int width, int height, vec3_t* points);
void CM_TraceThroughPatchCollide(traceWork_t* tw, trace_t& trace, const struct patchCollide_s* pc);
#endif
qboolean CM_PositionTestInPatchCollide(traceWork_t* tw, const struct patchCollide_s* pc);
#ifdef SP_GAME
void CM_ClearLevelPatches();

//cm_trace.cpp
void CM_CalcExtents(const vec3_t start, const vec3_t end, const traceWork_t* tw, vec3pair_t bounds);
bool CM_GenericBoxCollide(const vec3pair_t abounds, const vec3pair_t bbounds);
#else
void CM_ClearLevelPatches(void);
void CM_ClearLevelPatches(void);
#endif
