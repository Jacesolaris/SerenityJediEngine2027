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
A saber cut's OWNERS (rd-common/tr_types.h "A cut's OWNERS"; as single player g_limbbody.h "a cut's owners"): who goes
with the cut-away side of a cut, decided once, at the cut, with the renderers' own rules (tr_saberslice.h, C++ - this is
the C side of bg_sliceowned.cpp).
*/
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

	// reads the start of the file 'path' into 'buffer' (at most 'max_len' bytes): the bytes read, <= 0 when it can't
	typedef int (*sliceReadFile_t)(const char* path, void* buffer, int max_len);
	// the joint of the bone 'bone' in world space, as the caller's pose has it. qfalse: no such bone
	typedef qboolean(*sliceJointPos_t)(void* ctx, const char* bone, vec3_t out);

	/*
	BG_SliceOwnersDecide: who goes with the cut-away side of a cut through the cut slot 'slot' along 'world_plane' (normal +
	dist, the positive side is cut away), on the skeleton 'gla_name' (G2API_GetGLAName) in the pose 'joint' gives about
	'origin' at the model scale 'scale'. Fills the two floats that go with the cut (SaberSlice_OwnedToFloats); qfalse and
	0 0 (not decided: the renderer decides as before) for a skeleton that can't be read or has no such cut.
	*/
	qboolean BG_SliceOwnersDecide(const char* gla_name, sliceReadFile_t read_file, int slot, const float* world_plane, const vec3_t origin,
		float scale, sliceJointPos_t joint, void* ctx, float* two);

	/*
	BG_SliceOwnedModes (as single player g_combat.cpp G_SaberSliceBoneModes): what the cut through the cut slot 'slot' with
	the owners 'two' (SaberSlice_OwnedToFloats) does to each of the 'count' bones named in 'bones' (names that stay where
	they are: string literals, tables), as the renderers draw it: 0 the bone stays whole, 1 the plane itself cuts it, 2 it
	goes with the cut-away side (tr_saberslice.h SLICE_KEEP / PLANE / GONE), -1 the skeleton has no such bone. qfalse: the
	cut has no owners (an older server, g_saberSliceOwned 0) or the skeleton can't be read - judged as before.
	*/
#define BG_SLICEOWNED_KEEP	0
#define BG_SLICEOWNED_PLANE	1
#define BG_SLICEOWNED_GONE	2
	qboolean BG_SliceOwnedModes(const char* gla_name, sliceReadFile_t read_file, int slot, const float* two, const char* const* bones, int count,
		signed char* modes);

#ifdef __cplusplus
}
#endif
