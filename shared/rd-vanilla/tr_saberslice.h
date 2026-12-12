/*
===========================================================================
Saber slice (Jedi Survivor style cuts at the saber contact point)

Shared by the renderers (rd-vanilla SP + MP, rd-rend2). Header only.

The game ties each cut to a cut slot (tr_types.h SaberSlice_Seg: per skeleton
an anchor bone and the bone at the far end of its segment, found by name) and
sends it in refEntity_t as a plane in the anchor bone's space (RF_SABERSLICE,
sliceBone = slot | SABERSLICE_PLANE_LOCAL);
R_SliceResolvePlanes turns it into a world plane on the drawn skeleton. Here we decide, per skeleton bone, what
the cut does to the vertices that mostly follow that bone:

  SLICE_PLANE  the vertex is tested against the plane (the real cut):
               the anchor bone (and its twist bone), its parent and its
               children, plus the whole spine for a torso cut
  SLICE_GONE   the vertex is cut away whole (a hand beyond an arm cut)
  SLICE_KEEP   the vertex stays whole

Below a cut limb or neck segment everything goes with the piece. Other
bones attached to a PLANE bone go with the side of the plane their joint
is on, so a diagonal chest cut takes the arm whose shoulder is above the
cut and leaves the other arm on the legs. For a limb or neck cut such a
bone also has to be near the cut limb (skeletons where every bone hangs
off the pelvis or chest, like _humanoid: a right thigh cut must not take
the left foot), and it is never another part of the body that the cut
table knows (another limb, the spine, the head). A trunk cut that cuts a
limb's first bone cuts that bone's twist bone with it. Everything else
follows its parent.

Who goes with the cut-away side is decided once, by the game, when it
cuts (refEntity_t::sliceOwned, tr_types.h "A cut's OWNERS"; in MP the
server decides and sends it with the cut). A cut
that comes without that is decided here when it is first drawn, and kept
per entity (frozen modes, below).

The positive side of a plane is cut away. A flying piece shows only the
cut away side (sign -1).

Needs before including: mdxaHeader_t, mdxaSkel_t, mdxaSkelOffsets_t,
mdxaBone_t, refEntity_t (with the slice fields), Q_stricmp.
===========================================================================
*/
#pragma once

enum
{
	SLICE_KEEP = 0,
	SLICE_PLANE = 1,
	SLICE_GONE = 2
};

constexpr int SLICE_MAX_BONES = 256;

// bounds-checked read of a per-bone flag array (the bone index comes from the GLA; keeps Code Analysis happy)
static inline unsigned char R_SliceFlag(const unsigned char* flags, const int bone)
{
	return bone >= 0 && bone < SLICE_MAX_BONES ? flags[bone] : 0;
}
constexpr float SLICE_FAR = 1000.0f;

struct sliceModes_t
{
	int numCuts;
	int numBones;
	float plane[MAX_SABER_SLICES][4]; // model space (where the ghoul2 vertices are skinned)
	float sign[MAX_SABER_SLICES]; // +1 = keep the negative side, -1 = flying piece (keep the positive side)
	unsigned char mode[MAX_SABER_SLICES][SLICE_MAX_BONES];
};

static inline bool R_SliceActive(const refEntity_t& e)
{
	return (e.renderfx & RF_SABERSLICE) && e.sliceCount > 0 && e.sliceCount <= MAX_SABER_SLICES;
}

// world plane -> model space. p_world = origin + x*axis[0] + y*axis[1] + z*axis[2]
static inline void R_SlicePlaneToModel(const refEntity_t& e, const float* w, float* out)
{
	out[0] = w[0] * e.axis[0][0] + w[1] * e.axis[0][1] + w[2] * e.axis[0][2];
	out[1] = w[0] * e.axis[1][0] + w[1] * e.axis[1][1] + w[2] * e.axis[1][2];
	out[2] = w[0] * e.axis[2][0] + w[1] * e.axis[2][1] + w[2] * e.axis[2][2];
	out[3] = w[3] - (w[0] * e.origin[0] + w[1] * e.origin[1] + w[2] * e.origin[2]);
}

static inline const mdxaSkel_t* R_SliceSkel(const mdxaHeader_t* gla, const int i)
{
	const auto offsets = reinterpret_cast<const mdxaSkelOffsets_t*>(reinterpret_cast<const byte*>(gla) + sizeof(mdxaHeader_t));
	return reinterpret_cast<const mdxaSkel_t*>(reinterpret_cast<const byte*>(gla) + sizeof(mdxaHeader_t) + offsets->offsets[i]);
}

static inline int R_SliceFindBone(const mdxaHeader_t* gla, const char* name)
{
	const int n = gla->numBones < SLICE_MAX_BONES ? gla->numBones : SLICE_MAX_BONES;
	for (int i = 0; i < n; i++)
	{
		if (!Q_stricmp(R_SliceSkel(gla, i)->name, name))
		{
			return i;
		}
	}
	return -1;
}

static inline int R_SliceHasBone(void* gla, const char* name)
{
	return R_SliceFindBone(static_cast<const mdxaHeader_t*>(gla), name) >= 0;
}

constexpr int SLICE_CHAIN = 4;
constexpr int SLICE_SPINE = 5 + SABERSLICE_SLOT_COUNT;

// bone indices we need, looked up once per skeleton
struct sliceSkelInfo_t
{
	const mdxaHeader_t* gla;
	int anchor[SABERSLICE_SLOT_COUNT];
	int extra[SABERSLICE_SLOT_COUNT]; // twist bone cut with the anchor
	int chain[SABERSLICE_SLOT_COUNT][SLICE_CHAIN]; // anchor, child, then the next segments down the limb (-1 ends)
	float radius[SABERSLICE_SLOT_COUNT];
	int spine[SLICE_SPINE]; // pelvis, lower_lumbar, upper_lumbar, thoracic, cervical + this skeleton's torso anchors
};

static inline const sliceSkelInfo_t* R_SliceSkelInfo(const mdxaHeader_t* gla)
{
	static sliceSkelInfo_t cache[16];
	static int next = 0;
	for (auto& c : cache)
	{
		if (c.gla == gla)
		{
			return &c;
		}
	}
	sliceSkelInfo_t& c = cache[next];
	next = (next + 1) % 16;
	c.gla = gla;
	void* ctx = const_cast<mdxaHeader_t*>(gla);
	static const char* const spineNames[5] = { "pelvis", "lower_lumbar", "upper_lumbar", "thoracic", "cervical" };
	for (int i = 0; i < 5; i++)
	{
		c.spine[i] = R_SliceFindBone(gla, spineNames[i]);
	}
	for (int b = 0; b < SABERSLICE_SLOT_COUNT; b++)
	{
		const saberSliceSeg_t* seg = SaberSlice_FindSeg(b, R_SliceHasBone, ctx);
		c.anchor[b] = seg ? R_SliceFindBone(gla, seg->bone) : -1;
		c.extra[b] = seg && seg->extra ? R_SliceFindBone(gla, seg->extra) : -1;
		c.radius[b] = seg ? seg->radius : 3.0f;
		c.spine[5 + b] = seg && SaberSlice_IsTorso(b) ? c.anchor[b] : -1;
		for (int k = 0; k < SLICE_CHAIN; k++)
		{
			c.chain[b][k] = -1;
		}
		if (!seg)
		{
			continue;
		}
		// down the limb: the anchor, its child, then any segment that starts where the last one ends
		c.chain[b][0] = c.anchor[b];
		c.chain[b][1] = R_SliceFindBone(gla, seg->child);
		const char* end = seg->child;
		for (int k = 2; k < SLICE_CHAIN; k++)
		{
			const saberSliceSeg_t* next = nullptr;
			const saberSliceSeg_t* s;
			for (int i = 0; (s = SaberSlice_Seg(i)) != nullptr; i++)
			{
				if (!Q_stricmp(s->bone, end) && R_SliceHasBone(ctx, s->child))
				{
					next = s;
					break;
				}
			}
			if (!next)
			{
				break;
			}
			c.chain[b][k] = R_SliceFindBone(gla, next->child);
			end = next->child;
		}
	}
	return &c;
}

// joint position of bone i in model space: render matrix * base pose
template <class TBoneCache>
static inline void R_SliceJoint(TBoneCache& bones, const mdxaHeader_t* gla, const int i, float* out)
{
	const mdxaBone_t& m = bones.EvalRender(i);
	const mdxaSkel_t* skel = R_SliceSkel(gla, i);
	const float bx = skel->BasePoseMat.matrix[0][3];
	const float by = skel->BasePoseMat.matrix[1][3];
	const float bz = skel->BasePoseMat.matrix[2][3];
	for (int k = 0; k < 3; k++)
	{
		out[k] = m.matrix[k][0] * bx + m.matrix[k][1] * by + m.matrix[k][2] * bz + m.matrix[k][3];
	}
}

/*
Frozen modes: which side each attached bone goes with is decided once, the
first time a cut is drawn, and then kept for as long as the entity is drawn.
Deciding it again every frame from the current pose made whole limbs pop in
and out while a cut body moved (a fall, a death anim): a leg whose hip joint
crossed the infinite cut plane flipped between the body and the piece.
Cuts are matched by anchor bone + piece bit (the game never cuts the same
bone twice), so a cut the cgame skips for a frame doesn't shift the others.
*/
constexpr int SLICE_FROZEN_ENTRIES = 32;
constexpr int SLICE_FROZEN_TIMEOUT = 2000; // frames not drawn before an entry is forgotten

struct sliceFrozen_t
{
	const void* ghoul2;
	const mdxaHeader_t* gla;
	int lastFrame;
	float heat;
	int count;
	int bone[MAX_SABER_SLICES];
	int invert[MAX_SABER_SLICES];
	unsigned char mode[MAX_SABER_SLICES][SLICE_MAX_BONES];
};

static inline int R_SliceFrozenFind(const sliceFrozen_t* f, const int bone, const int invert)
{
	for (int i = 0; i < f->count; i++)
	{
		if (f->bone[i] == bone && f->invert[i] == invert)
		{
			return i;
		}
	}
	return -1;
}

static inline sliceFrozen_t* R_SliceFrozenFor(const refEntity_t& e, const mdxaHeader_t* gla, const int frameNum)
{
	static sliceFrozen_t cache[SLICE_FROZEN_ENTRIES];
	sliceFrozen_t* f = nullptr;
	for (auto& c : cache)
	{
		if (c.ghoul2 == e.ghoul2 && c.gla == gla)
		{
			f = &c;
			break;
		}
	}
	if (f)
	{
		const int age = frameNum - f->lastFrame;
		bool newCut = false;
		for (int s = 0; s < e.sliceCount; s++)
		{
			if (R_SliceFrozenFind(f, e.sliceBone[s] & SABERSLICE_BONE_MASK, (e.sliceInvert >> s) & 1) < 0)
			{
				newCut = true;
			}
		}
		// hotter than last time with no new cut: a fresh entity in the same slot, cut at the same bones
		if (age < 0 || age > SLICE_FROZEN_TIMEOUT || (e.sliceHeat > f->heat + 0.05f && !newCut))
		{
			f->count = 0;
		}
	}
	else
	{
		// the entry drawn longest ago
		f = &cache[0];
		for (auto& c : cache)
		{
			if (!c.ghoul2)
			{
				f = &c;
				break;
			}
			if (c.lastFrame - frameNum < f->lastFrame - frameNum)
			{
				f = &c;
			}
		}
		f->ghoul2 = e.ghoul2;
		f->gla = gla;
		f->count = 0;
	}
	f->lastFrame = frameNum;
	f->heat = e.sliceHeat;
	return f;
}

static inline void R_SliceFreeze(sliceFrozen_t* f, const int bone, const int invert, const unsigned char* mode)
{
	if (!f || f->count >= MAX_SABER_SLICES)
	{
		return;
	}
	const int i = f->count++;
	f->bone[i] = bone;
	f->invert[i] = invert;
	memcpy(f->mode[i], mode, sizeof(f->mode[i]));
}

// a metal body (droids): the cut face is hot metal, not flesh
static inline bool R_SliceMetal(const refEntity_t& e)
{
	for (int s = 0; s < e.sliceCount && s < MAX_SABER_SLICES; s++)
	{
		if (e.sliceBone[s] & SABERSLICE_METAL)
		{
			return true;
		}
	}
	return false;
}

/*
R_SliceResolvePlanes: the cgame sends each cut in its anchor bone's space
(sliceBone | SABERSLICE_PLANE_LOCAL). Place it on the skeleton the renderer
draws this frame (smoothed, ragdoll) and write the world plane back, so the
cut can't drift off the drawn body: the cgame's bolt matrices are unsmoothed,
and a falling ragdoll could show a cut-off head on the body again.
Call once per entity per frame, after the main model's bones are set up.
Multiplayer (DH 2026-12-04): the game made the plane on the MP Ghoul2 API's bolt
matrices (G2API_GetBoltMatrix), whose x and y axes are turned 90 degrees about z
(its "90 degree offset"; single player has none). Placed on the unturned bone the
cut stood 90 degrees off the saber's: the trunk was cut down the back.
*/
static inline void R_SlicePlaneModelToWorld(const refEntity_t& e, const float* model, float* out)
{
	// p_world = origin + sum p_k axis[k]; the axes may be scaled
	float n[3] = { 0.0f, 0.0f, 0.0f };
	for (int k = 0; k < 3; k++)
	{
		const float lenSq = e.axis[k][0] * e.axis[k][0] + e.axis[k][1] * e.axis[k][1] + e.axis[k][2] * e.axis[k][2];
		if (lenSq > 0.0001f)
		{
			for (int c = 0; c < 3; c++)
			{
				n[c] += model[k] / lenSq * e.axis[k][c];
			}
		}
	}
	float d = model[3] + n[0] * e.origin[0] + n[1] * e.origin[1] + n[2] * e.origin[2];
	const float len = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
	if (len > 0.0001f)
	{
		n[0] /= len;
		n[1] /= len;
		n[2] /= len;
		d /= len;
	}
	out[0] = n[0];
	out[1] = n[1];
	out[2] = n[2];
	out[3] = d;
}

template <class TBoneCache>
static inline void R_SliceResolvePlanes(refEntity_t& e, TBoneCache& bones, const mdxaHeader_t* gla)
{
	if (!gla || !R_SliceActive(e))
	{
		return;
	}
	const sliceSkelInfo_t* info = nullptr;
	const int numBones = gla->numBones < SLICE_MAX_BONES ? gla->numBones : SLICE_MAX_BONES;
	for (int s = 0; s < e.sliceCount; s++)
	{
		if (!(e.sliceBone[s] & SABERSLICE_PLANE_LOCAL))
		{
			continue;
		}
		e.sliceBone[s] &= ~SABERSLICE_PLANE_LOCAL;
		const int b = e.sliceBone[s] & SABERSLICE_BONE_MASK;
		if (!info)
		{
			info = R_SliceSkelInfo(gla);
		}
		const int a = info && b < SABERSLICE_SLOT_COUNT ? info->anchor[b] : -1;
		float model[4];
		bool ok = false;
		if (a >= 0 && a < numBones)
		{
			// the bolt matrix the game made the plane with: bone * base pose, axes normalized (G2API_GetBoltMatrix)
			const mdxaBone_t& r = bones.EvalRender(a);
			const mdxaBone_t& base = R_SliceSkel(gla, a)->BasePoseMat;
			float m[3][4] = {{0}};
			for (int i = 0; i < 3; i++)
			{
				for (int j = 0; j < 4; j++)
				{
					m[i][j] = r.matrix[i][0] * base.matrix[0][j] + r.matrix[i][1] * base.matrix[1][j] + r.matrix[i][2] * base.matrix[2][j];
				}
				m[i][3] += r.matrix[i][3];
				const float len = sqrtf(m[i][0] * m[i][0] + m[i][1] * m[i][1] + m[i][2] * m[i][2]);
				if (len > 0.0001f)
				{
					m[i][0] /= len;
					m[i][1] /= len;
					m[i][2] /= len;
				}
			}
#if !defined(_JK2EXE) && !defined(REND2_SP) // MP renderers (vanilla and rend2)
			// ... with the MP bolt matrix's axes: x = -y, y = x (above)
			for (int i = 0; i < 3; i++)
			{
				const float x = m[i][0];
				m[i][0] = -m[i][1];
				m[i][1] = x;
			}
#endif
			ok = SaberSlice_PlaneFromBone(m, e.slicePlane[s], model) != 0;
		}
		if (ok)
		{
			R_SlicePlaneModelToWorld(e, model, e.slicePlane[s]);
		}
		else
		{
			// nothing to place it on: the body keeps everything, a piece shows nothing (as the cgame did)
			e.slicePlane[s][0] = 0.0f;
			e.slicePlane[s][1] = 0.0f;
			e.slicePlane[s][2] = 1.0f;
			e.slicePlane[s][3] = 1.0e6f;
		}
	}
}

// squared distance from p to the cut limb (its chain of joints, model space)
template <class TBoneCache>
static inline float R_SliceChainDistSq(TBoneCache& bones, const mdxaHeader_t* gla, const sliceSkelInfo_t* info, const int slot, const float* p)
{
	const int numBones = gla->numBones < SLICE_MAX_BONES ? gla->numBones : SLICE_MAX_BONES;
	float best = 1e30f;
	float prev[3] = { 0 };
	bool havePrev = false;
	for (int k = 0; k < SLICE_CHAIN; k++)
	{
		const int i = info->chain[slot][k];
		if (i < 0 || i >= numBones)
		{
			break;
		}
		float j[3] = { 0 };
		R_SliceJoint(bones, gla, i, j);
		float d[3] = { p[0] - j[0], p[1] - j[1], p[2] - j[2] };
		if (havePrev)
		{
			// nearest point on the segment prev -> j
			const float ab[3] = { j[0] - prev[0], j[1] - prev[1], j[2] - prev[2] };
			const float ap[3] = { p[0] - prev[0], p[1] - prev[1], p[2] - prev[2] };
			const float lenSq = ab[0] * ab[0] + ab[1] * ab[1] + ab[2] * ab[2];
			float t = lenSq > 0.0001f ? (ap[0] * ab[0] + ap[1] * ab[1] + ap[2] * ab[2]) / lenSq : 0.0f;
			t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
			for (int c = 0; c < 3; c++)
			{
				d[c] = ap[c] - t * ab[c];
			}
		}
		const float distSq = d[0] * d[0] + d[1] * d[1] + d[2] * d[2];
		if (distSq < best)
		{
			best = distSq;
		}
		prev[0] = j[0];
		prev[1] = j[1];
		prev[2] = j[2];
		havePrev = true;
	}
	return best;
}

// bone i is the cut limb's child bone (or further down it), or the anchor's twist bone
static inline bool R_SliceInChain(const sliceSkelInfo_t* info, const int slot, const int i)
{
	if (info->extra[slot] == i)
	{
		return true;
	}
	for (int k = 1; k < SLICE_CHAIN; k++)
	{
		if (info->chain[slot][k] == i)
		{
			return true;
		}
	}
	return false;
}

// bone i's joint is on the cut away side (and, for a limb, near the cut limb)
template <class TBoneCache>
static inline bool R_SliceGoesWithPiece(TBoneCache& bones, const mdxaHeader_t* gla, const sliceSkelInfo_t* info, const int slot, const int i,
	const float* pl, const bool torso, const float chainNearSq)
{
	float j[3] = { 0 };
	R_SliceJoint(bones, gla, i, j);
	if (j[0] * pl[0] + j[1] * pl[1] + j[2] * pl[2] - pl[3] <= 0.0f)
	{
		return false;
	}
	return torso || R_SliceChainDistSq(bones, gla, info, slot, j) <= chainNearSq;
}

// ---------------------------------------------------------------------------------------------------------------------
// What a cut does to each bone, in two steps (DH 2026-12-02; tr_types.h "A cut's OWNERS"):
//   1. R_SliceCutSetup - from the SKELETON alone: which bones the plane itself cuts, which lie beyond the cut segment,
//      and which have to be asked "is your joint on the cut-away side?" - the decision bones, numbered in bone order.
//   2. R_SliceResolve - every bone's mode from that and an answer per decision bone.
// The answers come from the game's bits (decided once at the cut, kept with the cut, inherited by its pieces) or - for
// a cut without them - from the pose, as before (frozen per entity, see above).
// ---------------------------------------------------------------------------------------------------------------------
enum
{
	SLICE_KIND_PLANE = 0,  // the plane cuts it
	SLICE_KIND_KEEP,       // no parent: it stays
	SLICE_KIND_BEYOND,     // beyond the cut segment of a limb or the neck: always with the piece
	SLICE_KIND_ASK,        // hangs on a bone the plane cuts: with the side its joint is on (a limb: and near the cut limb)
	SLICE_KIND_FOLLOW_ASK, // follows its parent; if that stays, its own joint is asked (part of a cut limb hanging off the root)
	SLICE_KIND_FOLLOW      // follows its parent
};

struct sliceCut_t
{
	bool torso;
	int numBones;
	int decisions; // how many decision bones this cut has on this skeleton
	unsigned char kind[SLICE_MAX_BONES];
	short rank[SLICE_MAX_BONES]; // a decision bone's number (bone order), -1: not one
};

static inline void R_SliceCutSetup(const mdxaHeader_t* gla, const sliceSkelInfo_t* info, const int b, sliceCut_t& c)
{
	const int numBones = gla->numBones < SLICE_MAX_BONES ? gla->numBones : SLICE_MAX_BONES;
	const int a = info->anchor[b];
	const int anchorParent = R_SliceSkel(gla, a)->parent;
	c.torso = SaberSlice_IsTorso(b) != 0;
	c.numBones = numBones;
	c.decisions = 0;

	// the bones whose vertices are tested against the plane
	unsigned char inPlane[SLICE_MAX_BONES] = {};
	inPlane[a] = 1;
	if (info->extra[b] >= 0 && info->extra[b] < numBones)
	{
		inPlane[info->extra[b]] = 1;
	}
	if (anchorParent >= 0 && anchorParent < numBones)
	{
		inPlane[anchorParent] = 1;
	}
	for (int i = 0; i < numBones; i++)
	{
		if (R_SliceSkel(gla, i)->parent == a)
		{
			inPlane[i] = 1;
		}
	}
	if (c.torso)
	{
		for (const int sp : info->spine)
		{
			if (sp >= 0 && sp < numBones)
			{
				inPlane[sp] = 1;
			}
		}
		// ... and a limb's first bone that the plane cuts takes its twist bone with it, as a cut limb bone itself does
		// (DH 2026-12-02: a slanted cut at the neck's foot cuts the upper arms. Asked by its own joint - the middle of
		// the upper arm - the twist bone's flesh went whole to one side: the upper arm was torn out down to the elbow
		// and the forearm on the other side hung in the air.)
		for (int other = 0; other < SABERSLICE_SLOT_COUNT; other++)
		{
			const int bone = info->anchor[other], twist = info->extra[other];
			if (bone >= 0 && bone < numBones && twist >= 0 && twist < numBones && inPlane[bone])
			{
				inPlane[twist] = 1;
			}
		}
	}

	// the anchor's parent and its parents up to the root
	unsigned char ancestor[SLICE_MAX_BONES] = {};
	for (int p = anchorParent, guard = 0; p >= 0 && p < numBones && guard < SLICE_MAX_BONES; p = R_SliceSkel(gla, p)->parent, guard++)
	{
		ancestor[p] = 1;
	}

	// DH 2026-12-02: a cut through a limb or the neck never takes ANOTHER part of the body - a bone that has a place of
	// its own in the cut table (another limb's bones and their twist bones, the spine, the head) or one on the way from
	// the root to the cut. Such a bone is not asked. Asked by its joint ("on the cut-away side and near the cut limb")
	// a cut through an upper arm that hung beside the body took the belly with it (a hole in the body, its flesh on
	// the arm's piece), a cut through a forearm the twist bone of a bent upper arm, and a slanted cut through a thigh
	// could take the other leg or the whole upper body. What is still asked: what the table does not know - the feet
	// and toes of a rancor that hang on its root, and the cut limb's own bones further down.
	unsigned char fixed[SLICE_MAX_BONES] = {};
	if (!c.torso)
	{
		for (int other = 0; other < SABERSLICE_SLOT_COUNT; other++)
		{
			if (info->extra[other] >= 0 && info->extra[other] < numBones)
			{
				fixed[info->extra[other]] = 1;
			}
			for (const int link : info->chain[other])
			{
				if (link >= 0 && link < numBones)
				{
					fixed[link] = 1;
				}
			}
		}
		for (const int sp : info->spine)
		{
			if (sp >= 0 && sp < numBones)
			{
				fixed[sp] = 1;
			}
		}
		for (const int link : info->chain[b])
		{
			if (link >= 0 && link < numBones)
			{
				fixed[link] = 0;
			}
		}
		if (info->extra[b] >= 0 && info->extra[b] < numBones)
		{
			fixed[info->extra[b]] = 0;
		}
		for (int i = 0; i < numBones; i++)
		{
			if (ancestor[i])
			{
				fixed[i] = 1;
			}
		}
	}

	for (int i = 0; i < numBones; i++)
	{
		const int parent = R_SliceSkel(gla, i)->parent;
		c.rank[i] = -1;
		if (inPlane[i])
		{
			c.kind[i] = SLICE_KIND_PLANE;
		}
		else if (parent < 0 || parent >= numBones)
		{
			c.kind[i] = SLICE_KIND_KEEP;
		}
		else if (inPlane[parent] && !c.torso && parent != anchorParent && R_SliceInChain(info, b, parent))
		{
			c.kind[i] = SLICE_KIND_BEYOND;
		}
		else if (inPlane[parent] && fixed[i])
		{
			c.kind[i] = SLICE_KIND_KEEP;
		}
		else if (inPlane[parent])
		{
			// (another limb hanging off the same parent stays: flat skeletons, R2-D2's legs on a dome cut)
			c.kind[i] = SLICE_KIND_ASK;
			c.rank[i] = static_cast<short>(c.decisions++);
		}
		else if (!c.torso && ancestor[parent] && !fixed[i])
		{
			// (rancor and wampa feet and toes)
			c.kind[i] = SLICE_KIND_FOLLOW_ASK;
			c.rank[i] = static_cast<short>(c.decisions++);
		}
		else
		{
			c.kind[i] = SLICE_KIND_FOLLOW;
		}
	}
}

// every bone's mode (parents first; the skeleton is small, so just iterate until done). answer(i): decision bone i goes
// with the cut-away side
template <class TAnswer>
static inline void R_SliceResolve(const mdxaHeader_t* gla, const sliceCut_t& c, TAnswer answer, unsigned char* mode)
{
	unsigned char done[SLICE_MAX_BONES] = {};
	int remaining = c.numBones;
	for (int pass = 0; pass < 64 && remaining > 0; pass++)
	{
		for (int i = 0; i < c.numBones; i++)
		{
			if (done[i])
			{
				continue;
			}
			if (c.kind[i] == SLICE_KIND_PLANE)
			{
				mode[i] = SLICE_PLANE;
			}
			else if (c.kind[i] == SLICE_KIND_KEEP)
			{
				mode[i] = SLICE_KEEP;
			}
			else if (c.kind[i] == SLICE_KIND_BEYOND)
			{
				mode[i] = SLICE_GONE;
			}
			else if (c.kind[i] == SLICE_KIND_ASK)
			{
				mode[i] = answer(i) ? SLICE_GONE : SLICE_KEEP;
			}
			else
			{
				const int parent = R_SliceSkel(gla, i)->parent;
				if (!R_SliceFlag(done, parent))
				{
					continue;
				}
				mode[i] = mode[parent];
				if (c.kind[i] == SLICE_KIND_FOLLOW_ASK && mode[i] == SLICE_KEEP && answer(i))
				{
					mode[i] = SLICE_GONE;
				}
			}
			done[i] = 1;
			remaining--;
		}
	}
	for (int i = 0; i < c.numBones; i++)
	{
		if (!done[i])
		{
			mode[i] = SLICE_KEEP;
		}
	}
}

// how near the cut limb a bone hanging off the anchor's parent has to be to go with the piece (squared; a torso cut: 0)
template <class TBoneCache>
static inline float R_SliceChainNear(TBoneCache& bones, const mdxaHeader_t* gla, const sliceSkelInfo_t* info, const int b, const bool torso)
{
	if (torso)
	{
		return 0.0f;
	}
	const int numBones = gla->numBones < SLICE_MAX_BONES ? gla->numBones : SLICE_MAX_BONES;
	float j0[3] = { 0 }, j1[3] = { 0 };
	R_SliceJoint(bones, gla, info->anchor[b], j0);
	const int c1 = info->chain[b][1];
	float len = 0.0f;
	if (c1 >= 0 && c1 < numBones)
	{
		R_SliceJoint(bones, gla, c1, j1);
		len = sqrtf((j1[0] - j0[0]) * (j1[0] - j0[0]) + (j1[1] - j0[1]) * (j1[1] - j0[1]) + (j1[2] - j0[2]) * (j1[2] - j0[2]));
	}
	const float nearDist = 0.5f * len + info->radius[b];
	return nearDist * nearDist;
}

// THE GAME'S CALL AT THE CUT: the answers of the decision bones as bits (bit k = decision bone k goes with the cut-away
// side), from the pose 'bones' gives and the plane 'pl' in the same space. 0 for a skeleton that has no such cut.
template <class TBoneCache>
static inline unsigned long long R_SliceDecide(TBoneCache& bones, const mdxaHeader_t* gla, const int b, const float* pl)
{
	const sliceSkelInfo_t* info = R_SliceSkelInfo(gla);
	if (b < 0 || b >= SABERSLICE_SLOT_COUNT || info->anchor[b] < 0)
	{
		return 0;
	}
	sliceCut_t setup;
	R_SliceCutSetup(gla, info, b, setup);
	const float chainNearSq = R_SliceChainNear(bones, gla, info, b, setup.torso);
	unsigned long long bits = 0;
	for (int i = 0; i < setup.numBones; i++)
	{
		const int k = setup.rank[i];
		if (k >= 0 && k < 64 && R_SliceGoesWithPiece(bones, gla, info, b, i, pl, setup.torso, chainNearSq))
		{
			bits |= 1ull << k;
		}
	}
	return bits;
}

// every bone's mode for a cut whose owners are known ('owned', the bits above; 'most' of them count). false: the
// skeleton has no such cut (everything stays)
static inline bool R_SliceModesOwned(const mdxaHeader_t* gla, const int b, const unsigned long long owned, const int most, unsigned char* mode)
{
	// (kept: a cut body is drawn every frame and the same few cuts are asked for again and again - by skeleton, slot and
	// owners; the skeleton also by its name and size, in case its address is used again for another one)
	struct kept_t
	{
		const mdxaHeader_t* gla;
		int slot, most, numBones;
		unsigned long long owned;
		char name[MAX_QPATH];
		unsigned char mode[SLICE_MAX_BONES];
	};
	static kept_t kept[32];
	static int next = 0;

	const sliceSkelInfo_t* info = R_SliceSkelInfo(gla);
	if (b < 0 || b >= SABERSLICE_SLOT_COUNT || info->anchor[b] < 0)
	{
		memset(mode, SLICE_KEEP, SLICE_MAX_BONES);
		return false;
	}
	for (const kept_t& k : kept)
	{
		if (k.gla == gla && k.slot == b && k.owned == owned && k.most == most && k.numBones == gla->numBones
			&& !Q_stricmp(k.name, gla->name))
		{
			memcpy(mode, k.mode, SLICE_MAX_BONES);
			return true;
		}
	}
	kept_t& k = kept[next];
	next = (next + 1) % 32;
	k.gla = nullptr; // (not to be found while it is made)
	memset(k.mode, SLICE_KEEP, sizeof(k.mode));
	sliceCut_t setup;
	R_SliceCutSetup(gla, info, b, setup);
	R_SliceResolve(gla, setup, [&](const int i)
		{
			const int r = setup.rank[i];
			return r >= 0 && r < most && (owned >> r & 1) != 0;
		}, k.mode);
	k.slot = b;
	k.most = most;
	k.numBones = gla->numBones;
	k.owned = owned;
	memcpy(k.name, gla->name, sizeof(k.name));
	k.name[sizeof(k.name) - 1] = 0;
	k.gla = gla;
	memcpy(mode, k.mode, SLICE_MAX_BONES);
	return true;
}

/*
R_SliceBuildModes: per bone modes for the main model of a sliced entity.
Cached per bone cache and frame (a model can be drawn in several passes).
Returns nullptr when nothing is cut (no anchor bone in this skeleton).
*/
template <class TBoneCache>
static inline const sliceModes_t* R_SliceBuildModes(const refEntity_t& e, TBoneCache& bones, const mdxaHeader_t* gla, const int frameNum)
{
	struct entry_t
	{
		const void* key;
		int frame;
		bool valid;
		sliceModes_t m;
	};
	// SJE (DH 2026-12-03 "die fps sinken ein bei vielen koerperteilen"): room for every cut entity of a frame. There
	// were 16 places, the 17th entity took the oldest - and the back end draws by shader, each shader's surfaces of all
	// entities in turn: with more cut entities than places (a few cut bodies and their parts) every place was taken
	// again before its entity came round again, and the modes were made anew for every surface of every pass. Found by
	// the bone cache's address (open addressing; a place of another frame is free: places this frame are only ever
	// taken, so an entity made this frame is found before the first free place on its way).
	enum { CACHE_BITS = 8, CACHE_SIZE = 1 << CACHE_BITS };
	static entry_t cache[CACHE_SIZE];
	static int newest = 0;

	if (!gla || !R_SliceActive(e))
	{
		return nullptr;
	}
	if (frameNum < newest)
	{
		// the frame count started over (a renderer restart): nothing kept from before is this frame's
		for (entry_t& p : cache)
		{
			p.key = nullptr;
		}
	}
	newest = frameNum;
	// a cut still in bone space (its main model's bones weren't set up through the usual path): place it now
	R_SliceResolvePlanes(const_cast<refEntity_t&>(e), bones, gla);
	const void* key = &bones;
	const unsigned long long hash = (static_cast<unsigned long long>(reinterpret_cast<size_t>(key)) >> 4) * 0x9E3779B97F4A7C15ull;
	const int home = static_cast<int>(hash >> (64 - CACHE_BITS));
	int place = home; // all places taken this frame (more than CACHE_SIZE cut entities): the home place is made anew
	for (int probe = 0; probe < CACHE_SIZE; probe++)
	{
		const int i = (home + probe) & (CACHE_SIZE - 1);
		const entry_t& p = cache[i];
		if (p.key == key && p.frame == frameNum)
		{
			return p.valid ? &p.m : nullptr;
		}
		if (!p.key || p.frame != frameNum)
		{
			place = i;
			break;
		}
	}

	entry_t& c = cache[place];
	c.key = key;
	c.frame = frameNum;
	c.valid = false;

	const sliceSkelInfo_t* info = R_SliceSkelInfo(gla);
	const int numBones = gla->numBones < SLICE_MAX_BONES ? gla->numBones : SLICE_MAX_BONES;
	sliceModes_t& m = c.m;
	m.numCuts = 0;
	m.numBones = numBones;
	sliceFrozen_t* frozen = nullptr; // (only for a cut the game has not decided)

	for (int s = 0; s < e.sliceCount; s++)
	{
		// cut index == slice index, so rend2 can use the refEntity planes as they are
		const int b = e.sliceBone[s] & SABERSLICE_BONE_MASK;
		const int cut = m.numCuts;
		float* pl = m.plane[cut];
		R_SlicePlaneToModel(e, e.slicePlane[s], pl);
		m.sign[cut] = (e.sliceInvert & (1 << s)) ? -1.0f : 1.0f;
		if (b < 0 || b >= SABERSLICE_SLOT_COUNT || info->anchor[b] < 0)
		{
			// anchor bone not in this skeleton: this cut leaves the model whole
			memset(m.mode[cut], SLICE_KEEP, sizeof(m.mode[cut]));
			m.numCuts++;
			continue;
		}

#ifdef SABERSLICE_OWNED
		// the game decided at the cut who goes with the cut-away side: body and pieces draw the same decision, whatever
		// pose they are in by now and however many cut bodies lie about
		unsigned long long owned = 0;
		if (SaberSlice_OwnedFromFloats(e.sliceOwned[s], &owned))
		{
			R_SliceModesOwned(gla, b, owned, SABERSLICE_OWNED_BITS, m.mode[cut]);
			m.numCuts++;
			continue;
		}
#endif

		// not decided by the game (an older save, an older MP server, g_saberSliceOwned 0): decided here when this cut is first drawn, then kept
		if (!frozen)
		{
			frozen = R_SliceFrozenFor(e, gla, frameNum);
		}
		const int invert = (e.sliceInvert >> s) & 1;
		const int kept = frozen ? R_SliceFrozenFind(frozen, b, invert) : -1;
		if (kept >= 0 && frozen)
		{
			memcpy(m.mode[cut], frozen->mode[kept], sizeof(m.mode[cut]));
			m.numCuts++;
			continue;
		}

		sliceCut_t setup;
		R_SliceCutSetup(gla, info, b, setup);
		const float chainNearSq = R_SliceChainNear(bones, gla, info, b, setup.torso);
		R_SliceResolve(gla, setup, [&](const int i)
			{
				return R_SliceGoesWithPiece(bones, gla, info, b, i, pl, setup.torso, chainNearSq);
			}, m.mode[cut]);
		R_SliceFreeze(frozen, b, invert, m.mode[cut]);
		m.numCuts++;
	}

	c.valid = m.numCuts > 0;
	return c.valid ? &m : nullptr;
}

/*
R_SliceBoltOnModes: a model bolted onto the main model (a saber or gun in a hand)
goes whole with the side its bolt point is on, but only when the main model bone
nearest that point is affected by the cut.
out[cut] = SLICE_KEEP or SLICE_GONE.
*/
template <class TBoneCache>
static inline void R_SliceBoltOnModes(const sliceModes_t& m, TBoneCache& mainBones, const mdxaHeader_t* mainGla, const float* boltPos, unsigned char* out)
{
	int nearest = -1;
	float best = 1e30f;
	for (int i = 0; i < m.numBones; i++)
	{
		float j[3] = { 0 };
		R_SliceJoint(mainBones, mainGla, i, j);
		const float dx = j[0] - boltPos[0], dy = j[1] - boltPos[1], dz = j[2] - boltPos[2];
		const float d = dx * dx + dy * dy + dz * dz;
		if (d < best)
		{
			best = d;
			nearest = i;
		}
	}
	for (int cut = 0; cut < m.numCuts; cut++)
	{
		unsigned char mode = nearest >= 0 ? m.mode[cut][nearest] : static_cast<unsigned char>(SLICE_KEEP);
		if (mode == SLICE_PLANE)
		{
			const float* pl = m.plane[cut];
			mode = (boltPos[0] * pl[0] + boltPos[1] * pl[1] + boltPos[2] * pl[2] - pl[3]) > 0.0f ? SLICE_GONE : SLICE_KEEP;
		}
		out[cut] = mode;
	}
}

/*
R_SliceSurfaceCrossed (SJE, r_saberSliceInsideCull): can a cut show through a surface skinned to these bones
(the surface's bone reference list)? Only if a cut plane runs through one of its bones, or a cut takes some
of its bones away whole and leaves others (a hole between them). Bones outside the skeleton count as bone 0,
as in the clipper.
*/
static inline bool R_SliceSurfaceCrossed(const sliceModes_t& m, const int* boneRefs, const int numRefs)
{
	for (int c = 0; c < m.numCuts; c++)
	{
		bool gone = false, kept = false;
		for (int r = 0; r < numRefs; r++)
		{
			int b = boneRefs[r];
			if (b < 0 || b >= m.numBones || b >= SLICE_MAX_BONES)
			{
				b = 0;
			}
			const unsigned char mode = m.mode[c][b];
			if (mode == SLICE_PLANE)
			{
				return true;
			}
			if (mode == SLICE_GONE)
			{
				gone = true;
			}
			else
			{
				kept = true;
			}
			if (gone && kept)
			{
				return true;
			}
		}
	}
	return false;
}

/*
R_SliceBonesHidden: is every one of these bones (a surface's bone references) cut away whole by some cut? Then the
clipper leaves nothing of a surface skinned to them: a vertex is hidden when R_SliceValue of its dominant bone (always
one of the references) is > 0 for any cut, and for a bone a cut does not cut through (not SLICE_PLANE) that value is
the same everywhere. Bones outside the skeleton count as bone 0, as in the clipper.
*/
static inline bool R_SliceBonesHidden(const sliceModes_t& m, const int* boneRefs, const int numRefs)
{
	if (numRefs <= 0)
	{
		return false;
	}
	for (int r = 0; r < numRefs; r++)
	{
		int b = boneRefs[r];
		if (b < 0 || b >= m.numBones || b >= SLICE_MAX_BONES)
		{
			b = 0;
		}
		bool hidden = false;
		for (int c = 0; c < m.numCuts && !hidden; c++)
		{
			const unsigned char mode = m.mode[c][b];
			hidden = mode != SLICE_PLANE && (mode == SLICE_GONE) == (m.sign[c] > 0.0f);
		}
		if (!hidden)
		{
			return false;
		}
	}
	return true;
}

/*
R_SliceBonesAllKept / R_SliceModesWhole (SJE r_saberSliceFast 8): what the clipper's vertex loop would find, from the
bones alone where it is the same for every vertex. All kept: no cut runs through any of these bones (a surface's bone
references - the dominant bone of each of its vertices is one of them) and none hides one of them, so no vertex of the
surface is cut away. R_SliceModesWhole, for a bolt-on (one mode per cut for all of it): 1 every vertex kept, 0 every
vertex cut away, -1 a cut runs through it (look at the vertices). Bones outside the skeleton count as bone 0, as in the
clipper.
*/
static inline bool R_SliceBonesAllKept(const sliceModes_t& m, const int* boneRefs, const int numRefs)
{
	if (numRefs <= 0)
	{
		return false;
	}
	for (int r = 0; r < numRefs; r++)
	{
		int b = boneRefs[r];
		if (b < 0 || b >= m.numBones || b >= SLICE_MAX_BONES)
		{
			b = 0;
		}
		for (int c = 0; c < m.numCuts; c++)
		{
			const unsigned char mode = m.mode[c][b];
			if (mode == SLICE_PLANE || (mode == SLICE_GONE) == (m.sign[c] > 0.0f))
			{
				return false;
			}
		}
	}
	return true;
}

static inline int R_SliceModesWhole(const sliceModes_t& m, const unsigned char* modes)
{
	int whole = 1;
	for (int c = 0; c < m.numCuts; c++)
	{
		if (modes[c] == SLICE_PLANE)
		{
			return -1;
		}
		if ((modes[c] == SLICE_GONE) == (m.sign[c] > 0.0f))
		{
			whole = 0;
		}
	}
	return whole;
}

// signed value for one vertex and one cut: > 0 means this vertex is hidden
static inline float R_SliceValue(const sliceModes_t& m, const int cut, const unsigned char mode, const float* p)
{
	float d;
	if (mode == SLICE_PLANE)
	{
		const float* pl = m.plane[cut];
		d = p[0] * pl[0] + p[1] * pl[1] + p[2] * pl[2] - pl[3];
	}
	else
	{
		d = mode == SLICE_GONE ? SLICE_FAR : -SLICE_FAR;
	}
	return d * m.sign[cut];
}
