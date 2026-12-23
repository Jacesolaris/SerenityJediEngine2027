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

#ifndef SP_GAME
#include "qcommon/q_shared.h"
#endif
//
// qfiles.h: quake file formats
// This file must be identical in the quake and utils directories
//

// surface geometry should not exceed these limits
#define	SHADER_MAX_VERTEXES	4000	// raised from 1000 (cloth / dense robes)
#define	SHADER_MAX_INDEXES	(6*SHADER_MAX_VERTEXES)

// the maximum size of game relative pathnames
#define	MAX_QPATH		64

#ifdef SP_GAME
/*
========================================================================

QVM files

========================================================================
*/

constexpr auto VM_MAGIC = 0x12721444;
using vmHeader_t = struct
{
	int vmMagic;

	int instructionCount;

	int codeOffset;
	int codeLength;

	int dataOffset;
	int dataLength;
	int litLength; // ( dataLength - litLength ) should be byte swapped on load
	int bssLength; // zero filled memory appended to data length
};

/*
========================================================================

PCX files are used for 8 bit images

========================================================================
*/

using pcx_t = struct
{
#else
/*
========================================================================

PCX files are used for 8 bit images

========================================================================
*/

typedef struct pcx_s {
#endif
	char manufacturer;
	char version;
	char encoding;
	char bits_per_pixel;
	unsigned short xmin, ymin, xmax, ymax;
	unsigned short hres, vres;
	unsigned char palette[48];
	char reserved;
	char color_planes;
	unsigned short bytes_per_line;
	unsigned short palette_type;
	char filler[58];
	unsigned char data; // unbounded
#ifdef SP_GAME
};

/*
========================================================================

.MD3 triangle model file format

========================================================================
*/

constexpr auto MD3_IDENT = ('3' << 24) + ('P' << 16) + ('D' << 8) + 'I';
constexpr auto MD3_VERSION = 15;

#define MDR_IDENT	(('5'<<24)+('M'<<16)+('D'<<8)+'R')
#define MDR_VERSION	2
#define	MDR_MAX_BONES	128

// limits
constexpr auto MD3_MAX_LODS = 3;
constexpr auto MD3_MAX_TRIANGLES = 8192; // per surface;
constexpr auto MD3_MAX_VERTS = 4096; // per surface;
constexpr auto MD3_MAX_SHADERS = 256; // per surface;
constexpr auto MD3_MAX_FRAMES = 1024; // per model;
constexpr auto MD3_MAX_SURFACES = 32 + 32; // per model;
constexpr auto MD3_MAX_TAGS = 16; // per frame;

// vertex scales
constexpr auto MD3_XYZ_SCALE = 1.0 / 64;

using md3Frame_t = struct md3Frame_s
{
#else
} pcx_t;

/*
========================================================================

.MD3 triangle model file format

========================================================================
*/

#define MD3_IDENT			(('3'<<24)+('P'<<16)+('D'<<8)+'I')
#define MD3_VERSION			15

// limits
#define MD3_MAX_LODS		3
#define	MD3_MAX_TRIANGLES	8192	// per surface
#define MD3_MAX_VERTS		4096	// per surface
#define MD3_MAX_SHADERS		256		// per surface
#define MD3_MAX_FRAMES		1024	// per model
#define	MD3_MAX_SURFACES	32 + 32	// per model
#define MD3_MAX_TAGS		16		// per frame

// vertex scales
#define	MD3_XYZ_SCALE		(1.0/64)

typedef struct md3Frame_s {
#endif
	vec3_t bounds[2];
	vec3_t localOrigin;
	float radius;
	char name[16];
#ifdef SP_GAME
};

using md3Tag_t = struct md3Tag_s
{
#else
} md3Frame_t;

typedef struct md3Tag_s {
#endif
	char name[MAX_QPATH]; // tag name
	vec3_t origin;
#ifdef SP_GAME
	vec3_t axis[3];
};

/*
** md3Surface_t
**
** CHUNK			SIZE
** header			sizeof( md3Surface_t )
** shaders			sizeof( md3Shader_t ) * numShaders
** triangles[0]		sizeof( md3Triangle_t ) * numTriangles
** st				sizeof( md3St_t ) * numVerts
** XyzNormals		sizeof( md3XyzNormal_t ) * numVerts * numFrames
*/
using md3Surface_t = struct
{
#else
	matrix3_t	axis;
} md3Tag_t;

/*
** md3Surface_t
**
** CHUNK			SIZE
** header			sizeof( md3Surface_t )
** shaders			sizeof( md3Shader_t ) * numShaders
** triangles[0]		sizeof( md3Triangle_t ) * numTriangles
** st				sizeof( md3St_t ) * numVerts
** XyzNormals		sizeof( md3XyzNormal_t ) * numVerts * numFrames
*/
typedef struct md3Surface_s {
#endif
	int ident; //

	char name[MAX_QPATH]; // polyset name

	int flags;
	int numFrames; // all surfaces in a model should have the same

	int numShaders; // all surfaces in a model should have the same
	int numVerts;

	int numTriangles;
	int ofsTriangles;

	int ofsShaders; // offset from start of
	int ofsSt; // texture coords are common for all frames
	int ofsXyzNormals; // numVerts * numFrames

	int ofsEnd; // next surface follows
#ifdef SP_GAME
};

using md3Shader_t = struct
{
#else
} md3Surface_t;

typedef struct md3Shader_s {
#endif
	char name[MAX_QPATH];
	int shaderIndex; // for in-game use
#ifdef SP_GAME
};

using md3Triangle_t = struct
{
	int indexes[3];
};

using md3St_t = struct
{
	float st[2];
};

using md3XyzNormal_t = struct
{
	short xyz[3];
	short normal;
};

using md3Header_t = struct
{
#else
} md3Shader_t;

typedef struct md3Triangle_s {
	int			indexes[3];
} md3Triangle_t;

typedef struct md3St_s {
	float		st[2];
} md3St_t;

typedef struct md3XyzNormal_s {
	short		xyz[3];
	short		normal;
} md3XyzNormal_t;

typedef struct md3Header_s {
#endif
	int ident;
	int version;

	char name[MAX_QPATH]; // model name

	int flags;

	int numFrames;
	int numTags;
	int numSurfaces;

	int numSkins;

	int ofsFrames; // offset for first frame
	int ofsTags; // numFrames * numTags
	int ofsSurfaces; // first surface, others follow

	int ofsEnd; // end of file
#ifdef SP_GAME
};

typedef struct {
	int			ident;
	int			version;

	char		name[MAX_QPATH];	// model name

	// frames and bones are shared by all levels of detail
	int			numFrames;
	int			numBones;
	int			ofsFrames;			// mdrFrame_t[numFrames]

	// each level of detail has completely separate sets of surfaces
	int			numLODs;
	int			ofsLODs;

	int                     numTags;
	int                     ofsTags;

	int			ofsEnd;				// end of file
} mdrHeader_t;

typedef struct {
	float		matrix[3][4];
} mdrBone_t;

typedef struct {
	vec3_t		bounds[2];		// bounds of all surfaces of all LOD's for this frame
	vec3_t		localOrigin;		// midpoint of bounds, used for sphere cull
	float		radius;			// dist from localOrigin to corner
	char		name[16];
	mdrBone_t	bones[1];		// [numBones]
} mdrFrame_t;
#else
} md3Header_t;

/*
==============================================================================

MDR file format

==============================================================================
*/

/*
 * Here are the definitions for Ravensoft's model format of md4. Raven stores their
 * playermodels in .mdr files, in some games, which are pretty much like the md4
 * format implemented by ID soft. It seems like ID's original md4 stuff is not used at all.
 * MDR is being used in EliteForce, JediKnight2 and Soldiers of Fortune2 (I think).
 * So this comes in handy for anyone who wants to make it possible to load player
 * models from these games.
 * This format has bone tags, which is similar to the thing you have in md3 I suppose.
 * Raven has released their version of md3view under GPL enabling me to add support
 * to this codebase. Thanks to Steven Howes aka Skinner for helping with example
 * source code.
 *
 * - Thilo Schulz (arny@ats.s.bawue.de)
 */

#define MDR_IDENT	(('5'<<24)+('M'<<16)+('D'<<8)+'R')
#define MDR_VERSION	2
#define	MDR_MAX_BONES	128

typedef struct {
	int			boneIndex;	// these are indexes into the boneReferences,
	float		   boneWeight;		// not the global per-frame bone list
	vec3_t		offset;
} mdrWeight_t;

typedef struct {
	vec3_t		normal;
	vec2_t		texCoords;
	int			numWeights;
	mdrWeight_t	weights[1];		// variable sized
} mdrVertex_t;

typedef struct {
	int			indexes[3];
} mdrTriangle_t;
#endif

typedef struct {
	int			ident;

	char		name[MAX_QPATH];	// polyset name
	char		shader[MAX_QPATH];
	int			shaderIndex;	// for in-game use

	int			ofsHeader;	// this will be a negative number

	int			numVerts;
	int			ofsVerts;

	int			numTriangles;
	int			ofsTriangles;

	// Bone references are a set of ints representing all the bones
	// present in any vertex weights for this surface.  This is
	// needed because a model may have surfaces that need to be
	// drawn at different sort times, and we don't want to have
	// to re-interpolate all the bones for each surface.
	int			numBoneReferences;
	int			ofsBoneReferences;

	int			ofsEnd;		// next surface follows
} mdrSurface_t;

typedef struct {
#ifdef SP_GAME
	int			numSurfaces;
	int			ofsSurfaces;		// first surface, others follow
	int			ofsEnd;				// next lod follows
} mdrLOD_t;

typedef struct {
	int			boneIndex;	// these are indexes into the boneReferences,
	float		   boneWeight;		// not the global per-frame bone list
	vec3_t		offset;
} mdrWeight_t;

typedef struct {
	vec3_t		normal;
	vec2_t		texCoords;
	int			numWeights;
	mdrWeight_t	weights[1];		// variable sized
} mdrVertex_t;

typedef struct {
	int			indexes[3];
} mdrTriangle_t;

typedef struct {
	int                     boneIndex;
	char            name[32];
} mdrTag_t;
#else
	float		matrix[3][4];
} mdrBone_t;

typedef struct {
	vec3_t		bounds[2];		// bounds of all surfaces of all LOD's for this frame
	vec3_t		localOrigin;		// midpoint of bounds, used for sphere cull
	float		radius;			// dist from localOrigin to corner
	char		name[16];
	mdrBone_t	bones[1];		// [numBones]
} mdrFrame_t;
#endif

typedef struct {
	unsigned char Comp[24]; // MC_COMP_BYTES is in MatComp.h, but don't want to couple
} mdrCompBone_t;

typedef struct {
	vec3_t          bounds[2];		// bounds of all surfaces of all LOD's for this frame
	vec3_t          localOrigin;		// midpoint of bounds, used for sphere cull
	float           radius;			// dist from localOrigin to corner
	mdrCompBone_t   bones[1];		// [numBones]
} mdrCompFrame_t;

#ifdef SP_GAME
/*
==============================================================================

  .BSP file format

==============================================================================
*/

constexpr auto BSP_IDENT = ('P' << 24) + ('S' << 16) + ('B' << 8) + 'R';
// little-endian "IBSP"

constexpr auto BSP_VERSION = 1;

// there shouldn't be any problem with increasing these values at the
// expense of more memory allocation in the utilities
constexpr auto MAX_MAP_MODELS = 0x400;
constexpr auto MAX_MAP_BRUSHES = 0x8000;
constexpr auto MAX_MAP_ENTITIES = 0x800;
constexpr auto MAX_MAP_ENTSTRING = 0x40000;
constexpr auto MAX_MAP_SHADERS = 0x400;

constexpr auto MAX_MAP_AREAS = 0x100; // MAX_MAP_AREA_BYTES in q_shared must match!;
constexpr auto MAX_MAP_FOGS = 0x100;
constexpr auto MAX_MAP_PLANES = 0x20000;
constexpr auto MAX_MAP_NODES = 0x20000;
constexpr auto MAX_MAP_BRUSHSIDES = 0x20000;
constexpr auto MAX_MAP_LEAFS = 0x20000;
constexpr auto MAX_MAP_LEAFFACES = 0x20000;
constexpr auto MAX_MAP_LEAFBRUSHES = 0x40000;
constexpr auto MAX_MAP_PORTALS = 0x20000;
constexpr auto MAX_MAP_LIGHTING = 0x800000;
constexpr auto MAX_MAP_LIGHTGRID = 65535;
constexpr auto MAX_MAP_LIGHTGRID_ARRAY = 0x100000;

constexpr auto MAX_MAP_VISIBILITY = 0x400000;

constexpr auto MAX_MAP_DRAW_SURFS = 0x20000;
constexpr auto MAX_MAP_DRAW_VERTS = 0x80000;
constexpr auto MAX_MAP_DRAW_INDEXES = 0x80000;

// key / value pair sizes in the entities lump
constexpr auto MAX_KEY = 32;
constexpr auto MAX_VALUE = 1024;

// the editor uses these predefined yaw angles to orient entities up or down
constexpr auto ANGLE_UP = -1;
constexpr auto ANGLE_DOWN = -2;

constexpr auto LIGHTMAP_WIDTH = 128;
constexpr auto LIGHTMAP_HEIGHT = 128;

//=============================================================================

using lump_t = struct
{
	int fileofs, filelen;
};

constexpr auto LUMP_ENTITIES = 0;
constexpr auto LUMP_SHADERS = 1;
constexpr auto LUMP_PLANES = 2;
constexpr auto LUMP_NODES = 3;
constexpr auto LUMP_LEAFS = 4;
constexpr auto LUMP_LEAFSURFACES = 5;
constexpr auto LUMP_LEAFBRUSHES = 6;
constexpr auto LUMP_MODELS = 7;
constexpr auto LUMP_BRUSHES = 8;
constexpr auto LUMP_BRUSHSIDES = 9;
constexpr auto LUMP_DRAWVERTS = 10;
constexpr auto LUMP_DRAWINDEXES = 11;
constexpr auto LUMP_FOGS = 12;
constexpr auto LUMP_SURFACES = 13;
constexpr auto LUMP_LIGHTMAPS = 14;
constexpr auto LUMP_LIGHTGRID = 15;
constexpr auto LUMP_VISIBILITY = 16;
constexpr auto LUMP_LIGHTARRAY = 17;
constexpr auto HEADER_LUMPS = 18;

using dheader_t = struct
{
#else
typedef struct {
	int			numSurfaces;
	int			ofsSurfaces;		// first surface, others follow
	int			ofsEnd;				// next lod follows
} mdrLOD_t;

typedef struct {
	int                     boneIndex;
	char            name[32];
} mdrTag_t;

typedef struct {
	int			ident;
	int			version;

	char		name[MAX_QPATH];	// model name

	// frames and bones are shared by all levels of detail
	int			numFrames;
	int			numBones;
	int			ofsFrames;			// mdrFrame_t[numFrames]

	// each level of detail has completely separate sets of surfaces
	int			numLODs;
	int			ofsLODs;

	int                     numTags;
	int                     ofsTags;

	int			ofsEnd;				// end of file
} mdrHeader_t;

/*
==============================================================================

  .BSP file format

==============================================================================
*/

// little-endian "RBSP"
#define BSP_IDENT				(('P'<<24)+('S'<<16)+('B'<<8)+'R')

#define BSP_VERSION				1

// there shouldn't be any problem with increasing these values at the
// expense of more memory allocation in the utilities
#define	MAX_MAP_MODELS			0x400
#define	MAX_MAP_BRUSHES			0x8000
#define	MAX_MAP_ENTITIES		0x800
#define	MAX_MAP_ENTSTRING		0x40000
#define	MAX_MAP_SHADERS			0x400

#define	MAX_MAP_AREAS			0x100	// MAX_MAP_AREA_BYTES in q_shared must match!
#define	MAX_MAP_FOGS			0x100
#define	MAX_MAP_PLANES			0x20000
#define	MAX_MAP_NODES			0x20000
#define	MAX_MAP_BRUSHSIDES		0x20000
#define	MAX_MAP_LEAFS			0x20000
#define	MAX_MAP_LEAFFACES		0x20000
#define	MAX_MAP_LEAFBRUSHES		0x40000
#define	MAX_MAP_PORTALS			0x20000
#define	MAX_MAP_LIGHTING		0x800000
#define	MAX_MAP_LIGHTGRID		65535
#define	MAX_MAP_LIGHTGRID_ARRAY	0x100000
#define	MAX_MAP_VISIBILITY		0x600000

#define	MAX_MAP_DRAW_SURFS	0x20000
#define	MAX_MAP_DRAW_VERTS	0x80000
#define	MAX_MAP_DRAW_INDEXES	0x80000

// key / value pair sizes in the entities lump
#define	MAX_KEY				32
#define	MAX_VALUE			1024

// the editor uses these predefined yaw angles to orient entities up or down
#define	ANGLE_UP			-1
#define	ANGLE_DOWN			-2

#define	LIGHTMAP_WIDTH		128
#define	LIGHTMAP_HEIGHT		128

//=============================================================================

typedef struct lump_s {
	int		fileofs, filelen;
} lump_t;

#define	LUMP_ENTITIES		0
#define	LUMP_SHADERS		1
#define	LUMP_PLANES			2
#define	LUMP_NODES			3
#define	LUMP_LEAFS			4
#define	LUMP_LEAFSURFACES	5
#define	LUMP_LEAFBRUSHES	6
#define	LUMP_MODELS			7
#define	LUMP_BRUSHES		8
#define	LUMP_BRUSHSIDES		9
#define	LUMP_DRAWVERTS		10
#define	LUMP_DRAWINDEXES	11
#define	LUMP_FOGS			12
#define	LUMP_SURFACES		13
#define	LUMP_LIGHTMAPS		14
#define	LUMP_LIGHTGRID		15
#define	LUMP_VISIBILITY		16
#define LUMP_LIGHTARRAY		17
#define	HEADER_LUMPS		18

typedef struct dheader_s {
#endif
	int ident;
	int version;

	lump_t lumps[HEADER_LUMPS];
#ifdef SP_GAME
};

using dmodel_t = struct
{
#else
} dheader_t;

typedef struct dmodel_s {
#endif
	float mins[3], maxs[3];
	int firstSurface, numSurfaces;
	int firstBrush, numBrushes;
#ifdef SP_GAME
};

using dshader_t = struct dshader_s
{
#else
} dmodel_t;

typedef struct dshader_s {
#endif
	char shader[MAX_QPATH];
	int surfaceFlags;
	int contentFlags;
#ifdef SP_GAME
};

// planes x^1 is allways the opposite of plane x

using dplane_t = struct
{
	float normal[3];
	float dist;
};

using dnode_t = struct
{
#else
} dshader_t;

// planes x^1 is allways the opposite of plane x

typedef struct dplane_s {
	float		normal[3];
	float		dist;
} dplane_t;

typedef struct dnode_s {
#endif
	int planeNum;
	int children[2]; // negative numbers are -(leafs+1), not nodes
	int mins[3]; // for frustom culling
	int maxs[3];
#ifdef SP_GAME
};

using dleaf_t = struct
{
#else
} dnode_t;

typedef struct dleaf_s {
#endif
	int cluster; // -1 = opaque cluster (do I still store these?)
	int area;

	int mins[3]; // for frustum culling
	int maxs[3];

	int firstLeafSurface;
	int numLeafSurfaces;

	int firstLeafBrush;
	int numLeafBrushes;
#ifdef SP_GAME
};

using dbrushside_t = struct
{
#else
} dleaf_t;

typedef struct dbrushside_s {
#endif
	int planeNum; // positive plane side faces out of the leaf
	int shaderNum;
	int drawSurfNum;
#ifdef SP_GAME
};

using dbrush_t = struct
{
#else
} dbrushside_t;

typedef struct dbrush_s {
#endif
	int firstSide;
	int numSides;
	int shaderNum; // the shader that determines the contents flags
#ifdef SP_GAME
};

using dfog_t = struct
{
#else
} dbrush_t;

typedef struct dfog_s {
#endif
	char shader[MAX_QPATH];
	int brushNum;
	int visibleSide; // the brush side that ray tests need to clip against (-1 == none)
#ifdef SP_GAME
};

// Light Style Constants
constexpr auto MAXLIGHTMAPS = 4;
constexpr auto LS_NORMAL = 0x00;
constexpr auto LS_UNUSED = 0xfe;
#define	LS_NONE			0xff
#else
} dfog_t;

// Light Style Constants
#define	MAXLIGHTMAPS	4
#define LS_NORMAL		0x00
#define LS_UNUSED		0xfe
#define	LS_LSNONE		0xff //rww - changed name because it unhappily conflicts with a lightsaber state name and changing this is just easier
#endif
#define MAX_LIGHT_STYLES		64

#ifdef SP_GAME
using mapVert_t = struct
{
#else
typedef struct mapVert_s {
#endif
	vec3_t xyz;
	float st[2];
	float lightmap[MAXLIGHTMAPS][2];
	vec3_t normal;
	byte color[MAXLIGHTMAPS][4];
#ifdef SP_GAME
};

using drawVert_t = struct
{
#else
} mapVert_t;

typedef struct drawVert_s {
#endif
	vec3_t xyz;
	float st[2];
	float lightmap[MAXLIGHTMAPS][2];
	vec3_t normal;
	byte color[MAXLIGHTMAPS][4];
#ifdef SP_GAME
};

using dgrid_t = struct
{
#else
} drawVert_t;

typedef struct dgrid_s {
#endif
	byte ambientLight[MAXLIGHTMAPS][3];
	byte directLight[MAXLIGHTMAPS][3];
	byte styles[MAXLIGHTMAPS];
	byte latLong[2];
#ifdef SP_GAME
};

using mapSurfaceType_t = enum
{
#else
} dgrid_t;

typedef enum {
#endif
	MST_BAD,
	MST_PLANAR,
	MST_PATCH,
	MST_TRIANGLE_SOUP,
#ifdef SP_GAME
	MST_FLARE
};

using dsurface_t = struct
{
#else
	MST_FLARE
} mapSurfaceType_t;

typedef struct dsurface_s {
#endif
	int shaderNum;
	int fogNum;
	int surfaceType;

	int firstVert;
	int numVerts;

	int firstIndex;
	int numIndexes;

	byte lightmapStyles[MAXLIGHTMAPS], vertexStyles[MAXLIGHTMAPS];
	int lightmapNum[MAXLIGHTMAPS];
	int lightmapX[MAXLIGHTMAPS], lightmapY[MAXLIGHTMAPS];
	int lightmapWidth, lightmapHeight;

	vec3_t lightmapOrigin;
#ifdef SP_GAME
	vec3_t lightmapVecs[3]; // for patches, [0] and [1] are lodbounds

	int patchWidth;
	int patchHeight;
};

using hunkAllocType_t = enum //# hunkAllocType_e
{
	HA_MISC,
	HA_MAP,
	HA_SHADERS,
	HA_LIGHTING,
	HA_FOG,
	HA_PATCHES,
	HA_VIS,
	HA_SUBMODELS,
	HA_MODELS,
	MAX_HA_TYPES
};

/////////////////////////////////////////////////////////////
//
// Defines and structures required for fonts

constexpr auto GLYPH_COUNT = 256;

// Must match define in stmparse.h
constexpr auto STYLE_DROPSHADOW = 0x80000000;
constexpr auto STYLE_BLINK = 0x40000000;
constexpr auto SET_MASK = 0x00ffffff;

using glyphInfo_t = struct
{
#else
	matrix3_t	lightmapVecs;	// for patches, [0] and [1] are lodbounds

	int			patchWidth;
	int			patchHeight;
} dsurface_t;

/////////////////////////////////////////////////////////////
//
// Defines and structures required for fonts

#define GLYPH_COUNT			256

// Must match define in stmparse.h
#define STYLE_DROPSHADOW	0x80000000
#define STYLE_BLINK			0x40000000
#define	SET_MASK			0x00ffffff

typedef struct
{
#endif
	short width; // number of pixels wide
	short height; // number of scan lines
	short horizAdvance; // number of pixels to advance to the next char
	short horizOffset; // x offset into space to render glyph
	int baseline; // y offset
	float s; // x start tex coord
	float t; // y start tex coord
	float s2; // x end tex coord
	float t2; // y end tex coord
#ifdef SP_GAME
};

// this file corresponds 1:1 with the "*.fontdat" files, so don't change it unless you're going to
//	recompile the fontgen util and regenerate all the fonts!
//
using dfontdat_t = struct dfontdat_s
{
#else
} glyphInfo_t;

// this file corresponds 1:1 with the "*.fontdat" files, so don't change it unless you're going to
//	recompile the fontgen util and regenerate all the fonts!
//
typedef struct dfontdat_s
{
#endif
	glyphInfo_t mGlyphs[GLYPH_COUNT];

	short mPointSize;
	short mHeight; // max height of font
	short mAscender;
	short mDescender;

	short mKoreanHack;
#ifdef SP_GAME
	// unused field, written out by John's fontgen program but we have to leave it there for disk structs <sigh>
};
#else
} dfontdat_t;
#endif

/////////////////// fonts end ////////////////////////////////////
