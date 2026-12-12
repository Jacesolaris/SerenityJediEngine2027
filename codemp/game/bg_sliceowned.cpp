/*
===========================================================================
Copyright (C) 2013 - 2015,MovieDuels contributors

This file is part of the MovieDuels source code.

MovieDuels is free software; you can redistribute it and/or modify it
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

/*
===========================================================================
A saber cut's OWNERS in multiplayer (rd-common/tr_types.h "A cut's OWNERS"; as single player g_limbbody.h "a cut's
owners", 689b78e).

Which of the bones that hang on the cut region go WHOLE with the cut-away side - the arm above a slanted cut through
the chest, a forearm raised over a cut at the neck's foot - was decided by each client's renderer when it first drew
the cut, from the pose of that moment, every entity for itself. Now the server decides once, as it cuts, from the pose
of the cut, and the decision goes to every client with the cut (g_combat.c G_SaberSlice).

The rules are the renderers' own (tr_saberslice.h), used here as they are: this file is C++ for them. The skeleton is
read from the GLA file, as the renderer has it (the header and the skeleton block right behind it).

The game and the cgame also judge by a decided cut what they do themselves - the bodies of the pieces, the ragdoll's
points, the saber's hits, the cut faces (BG_SliceOwnedModes) - as single player does (g_limbbody.h "a cut's owners").
===========================================================================
*/
#include "qcommon/q_shared.h"
#include "rd-common/tr_types.h"
#include "rd-vanilla/tr_saberslice.h"
#include "bg_sliceowned.h"

static_assert(BG_SLICEOWNED_KEEP == SLICE_KEEP && BG_SLICEOWNED_PLANE == SLICE_PLANE && BG_SLICEOWNED_GONE == SLICE_GONE, "the renderers' modes");

// the skeletons read so far. Once read one is kept for good (until the module is unloaded): the rules' own tables
// (R_SliceSkelInfo) go by its address. They are kept in the module's own memory - a skeleton block is about 10 KB (_humanoid)
// and at most 256 bones of some 200 bytes
constexpr int SLICE_GLA_FILES = 48;
constexpr int SLICE_GLA_POOL = 1024 * 1024;
alignas(16) static unsigned char s_sliceGlaPool[SLICE_GLA_POOL];
static int s_sliceGlaPoolUsed = 0;
struct sliceGla_t
{
	char name[MAX_QPATH];
	unsigned char* data; // the GLA's header and its skeleton block as the file has them; nullptr: not readable
};
static sliceGla_t s_sliceGla[SLICE_GLA_FILES];
static int s_sliceGlaCount = 0;

static const mdxaHeader_t* BG_SliceGla(const char* gla, const sliceReadFile_t read_file)
{
	if (!gla || !gla[0] || !read_file)
	{
		return nullptr;
	}
	for (int i = 0; i < s_sliceGlaCount; i++)
	{
		if (Q_stricmp(s_sliceGla[i].name, gla) == 0)
		{
			return reinterpret_cast<const mdxaHeader_t*>(s_sliceGla[i].data);
		}
	}
	if (s_sliceGlaCount >= SLICE_GLA_FILES)
	{
		return nullptr; // (more skeletons than a game has: such a cut is decided by the renderer, as before)
	}
	sliceGla_t& g = s_sliceGla[s_sliceGlaCount++];
	Q_strncpyz(g.name, gla, sizeof g.name);
	g.data = nullptr;
	char path[MAX_QPATH] = {};
	Q_strncpyz(path, gla, sizeof path);
	if (!Q_stristr(gla, ".gla"))
	{
		Q_strcat(path, sizeof path, ".gla");
	}

	// the skeleton block stands right behind the header: the table of offsets, then the bones. (Read with what comes after
	// it: the last bone's entry is shorter than the struct if it has no children.)
	constexpr int head_size = static_cast<int>(sizeof(mdxaHeader_t));
	alignas(16) static unsigned char file[head_size + 512 * 1024];
	const int len = read_file(path, file, static_cast<int>(sizeof file));
	if (len <= head_size)
	{
		return nullptr;
	}
	mdxaHeader_t head;
	memcpy(&head, file, sizeof head);
	if (head.ident != MDXA_IDENT || head.numBones <= 0 || head.numBones > SLICE_MAX_BONES)
	{
		return nullptr;
	}
	const unsigned char* block = file + head_size;
	const int size = len - head_size;
	const int* offsets = reinterpret_cast<const int*>(block);
	int used = head.numBones * 4;
	for (int i = 0; i < head.numBones; i++)
	{
		if ((i + 1) * 4 > size || offsets[i] < 0 || offsets[i] + static_cast<int>(sizeof(mdxaSkel_t)) > size
			|| reinterpret_cast<const mdxaSkel_t*>(block + offsets[i])->parent >= head.numBones)
		{
			return nullptr;
		}
		if (offsets[i] + static_cast<int>(sizeof(mdxaSkel_t)) > used)
		{
			used = offsets[i] + static_cast<int>(sizeof(mdxaSkel_t));
		}
	}
	const int keep = (head_size + used + 15) & ~15;
	if (s_sliceGlaPoolUsed + keep > SLICE_GLA_POOL)
	{
		return nullptr; // (no room left: such a cut is decided by the renderer, as before)
	}
	g.data = s_sliceGlaPool + s_sliceGlaPoolUsed;
	s_sliceGlaPoolUsed += keep;
	memcpy(g.data, file, static_cast<size_t>(head_size) + static_cast<size_t>(used));
	return reinterpret_cast<const mdxaHeader_t*>(g.data);
}

// a body's pose for the cut rules: bone i's joint as the caller sees it right now - about the body's origin and without
// the model's scale (the rules' own lengths are the skeleton's)
struct sliceCutPose_t
{
	const mdxaHeader_t* gla;
	sliceJointPos_t joint;
	void* ctx;
	vec3_t origin;
	float scale;
	mdxaBone_t m; // (R_SliceJoint: this matrix times the bone's base place. There is no turn in it: the joint's place itself)
	float at[SLICE_MAX_BONES][3];
	unsigned char known[SLICE_MAX_BONES]; // 1 looked up, 2 looked up and found

	const mdxaBone_t& EvalRender(const int i)
	{
		memset(&m, 0, sizeof m);
		if (i < 0 || i >= SLICE_MAX_BONES)
		{
			return m;
		}
		if (!known[i])
		{
			vec3_t world = { 0.0f, 0.0f, 0.0f };
			known[i] = joint(ctx, R_SliceSkel(gla, i)->name, world) ? 2 : 1;
			for (int k = 0; k < 3; k++)
			{
				at[i][k] = (world[k] - origin[k]) / scale;
			}
		}
		if (known[i] == 2)
		{
			for (int k = 0; k < 3; k++)
			{
				m.matrix[k][3] = at[i][k];
			}
		}
		return m;
	}
};

extern "C" qboolean BG_SliceOwnersDecide(const char* gla_name, const sliceReadFile_t read_file, const int slot, const float* world_plane,
	const vec3_t origin, const float scale, const sliceJointPos_t joint, void* ctx, float* two)
{
	two[0] = two[1] = 0.0f;
	const mdxaHeader_t* gla = BG_SliceGla(gla_name, read_file);
	if (!gla || !joint || slot < 0 || slot >= SABERSLICE_SLOT_COUNT)
	{
		return qfalse;
	}
	const sliceSkelInfo_t* info = R_SliceSkelInfo(gla);
	if (info->anchor[slot] < 0)
	{
		return qfalse;
	}
	static sliceCut_t setup; // (not small; one cut at a time)
	R_SliceCutSetup(gla, info, slot, setup);
	if (setup.decisions > SABERSLICE_OWNED_BITS)
	{
		return qfalse; // (more bones to ask than a cut has room for)
	}
	static sliceCutPose_t pose;
	memset(&pose, 0, sizeof pose);
	pose.gla = gla;
	pose.joint = joint;
	pose.ctx = ctx;
	VectorCopy(origin, pose.origin);
	pose.scale = scale > 0.0f ? scale : 1.0f;
	const float pl[4] = { world_plane[0], world_plane[1], world_plane[2],
		(world_plane[3] - DotProduct(world_plane, origin)) / pose.scale };
	SaberSlice_OwnedToFloats(R_SliceDecide(pose, gla, slot, pl), two);
	return qtrue;
}

// a bone's index in a skeleton read here, by its name (kept by the name's address: the callers' names are literals and
// tables - asked for every cut body each frame)
static int BG_SliceBoneIndex(const mdxaHeader_t* gla, const char* name)
{
	struct known_t
	{
		const mdxaHeader_t* gla;
		const char* name;
		int index;
	};
	static known_t known[128];
	static int next = 0;
	for (const known_t& k : known)
	{
		if (k.gla == gla && k.name == name)
		{
			return k.index;
		}
	}
	known_t& k = known[next];
	next = (next + 1) % 128;
	k.gla = gla;
	k.name = name;
	k.index = R_SliceFindBone(gla, name);
	return k.index;
}

extern "C" qboolean BG_SliceOwnedModes(const char* gla_name, const sliceReadFile_t read_file, const int slot, const float* two,
	const char* const* bones, const int count, signed char* modes)
{
	unsigned long long bits = 0;
	if (!two || !bones || !modes || count <= 0 || !SaberSlice_OwnedFromFloats(two, &bits))
	{
		return qfalse;
	}
	const mdxaHeader_t* gla = BG_SliceGla(gla_name, read_file);
	static unsigned char mode[SLICE_MAX_BONES];
	if (!gla || !R_SliceModesOwned(gla, slot, bits, SABERSLICE_OWNED_BITS, mode))
	{
		return qfalse;
	}
	for (int k = 0; k < count; k++)
	{
		const int i = bones[k] ? BG_SliceBoneIndex(gla, bones[k]) : -1;
		modes[k] = i >= 0 ? static_cast<signed char>(R_SliceFlag(mode, i)) : static_cast<signed char>(-1);
	}
	return qtrue;
}