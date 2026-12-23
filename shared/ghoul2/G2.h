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

#ifdef SP_GAME
class CMiniHeap;

// defines to setup the
constexpr auto ENTITY_WIDTH = 12;
constexpr auto MODEL_WIDTH = 10;
constexpr auto BOLT_WIDTH = 10;
#else
#define BONE_ANGLES_PREMULT			0x0001
#define BONE_ANGLES_POSTMULT		0x0002
#define BONE_ANGLES_REPLACE			0x0004

//added for a trace optimization. set in routines where a bone is
//set to be transformed in any way. -rww
#define	BONE_NEED_TRANSFORM			0x8000

//rww - RAGDOLL_BEGIN
#define BONE_ANGLES_RAGDOLL			0x2000  // the rag flags give more details
//rww - RAGDOLL_END
#define BONE_ANGLES_IK				0x4000  // the rag flags give more details

#define BONE_ANGLES_TOTAL			( BONE_ANGLES_PREMULT | BONE_ANGLES_POSTMULT | BONE_ANGLES_REPLACE )
#define BONE_ANIM_OVERRIDE			0x0008
#define BONE_ANIM_OVERRIDE_LOOP		0x0010
#define BONE_ANIM_OVERRIDE_FREEZE	( 0x0040 + BONE_ANIM_OVERRIDE )
#define BONE_ANIM_BLEND				0x0080
// (MD team, as SP's ghoul2_shared.h) a blend whose old loop keeps running (a change between two walk / run cycles,
// cgame CG_SetLerpFrameAnimation, cg_gaitBlendRunning); the renderer notes the old loop (tr_ghoul2.cpp)
#define BONE_ANIM_BLEND_RUNNING		0x10000
#define BONE_ANIM_TOTAL				( BONE_ANIM_OVERRIDE | BONE_ANIM_OVERRIDE_LOOP | BONE_ANIM_OVERRIDE_FREEZE | BONE_ANIM_BLEND | BONE_ANIM_BLEND_RUNNING)
// (MD team, as SP's ghoul2_shared.h) foot IK: G2API_SetBoneAnglesMatrix with this flag gives the renderer's CBoneCache a
// number - on the pelvis a shift along the model's up (matrix[2][3]) and the lean, on an ankle (ltalus / rtalus) that
// leg's IK target ([0..2][3]; matrix[2][0] = 1: an offset from the animation's ankle, 0: a place in model space).
// matrix[0][0] weight 0..1, [1][0] the game time it was set (older than 300 ms: not used). Not an angles flag: the bone
// keeps its animation (cgame CG_FootIK, cg_footIK)
#define BONE_FOOT_IK				0x20000

// defines to setup the
#define		ENTITY_WIDTH 12
#define		MODEL_WIDTH	10
#define		BOLT_WIDTH	10
#endif

#define		MODEL_AND	((1<<MODEL_WIDTH)-1)
#define		BOLT_AND	((1<<BOLT_WIDTH)-1)
#define		ENTITY_AND	((1<<ENTITY_WIDTH)-1)

#ifdef SP_GAME
constexpr auto BOLT_SHIFT = 0;
#else
#define		BOLT_SHIFT	0
#endif
#define		MODEL_SHIFT	(BOLT_SHIFT + BOLT_WIDTH)
#define		ENTITY_SHIFT (MODEL_SHIFT + MODEL_WIDTH)

#ifdef SP_GAME
//rww - RAGDOLL_BEGIN
class CRagDollUpdateParams;
//rww - RAGDOLL_END

struct model_s;
// internal surface calls  G2_surfaces.cpp
qboolean G2_SetSurfaceOnOff(CGhoul2Info* ghlInfo, const char* surfaceName, const int offFlags);
qboolean G2_SetRootSurface(CGhoul2Info_v& ghoul2, const int modelIndex, const char* surfaceName);
int G2_AddSurface(CGhoul2Info* ghoul2, const int surfaceNumber, const int polyNumber, const float BarycentricI, const float BarycentricJ, int lod);
qboolean G2_RemoveSurface(surfaceInfo_v& slist, const int index);
const surfaceInfo_t* G2_FindOverrideSurface(const int surfaceNum, const surfaceInfo_v& surfaceList);
int G2_IsSurfaceLegal(const model_s* mod_m, const char* surfaceName, uint32_t* flags);
int G2_GetParentSurface(CGhoul2Info* ghlInfo, const int index);
int G2_GetSurfaceIndex(CGhoul2Info* ghlInfo, const char* surfaceName);
int G2_IsSurfaceRendered(CGhoul2Info* ghlInfo, const char* surfaceName, surfaceInfo_v& slist);

// internal bone calls - G2_Bones.cpp
qboolean	G2_Set_Bone_Angles(CGhoul2Info* ghlInfo, boneInfo_v& blist, const char* boneName, const float* angles, const int flags,
	const Eorientations up, const Eorientations left, const Eorientations forward,
	const int blendTime, const int currentTime);

qboolean G2_Remove_Bone(const CGhoul2Info* ghlInfo, boneInfo_v& blist, const char* boneName);
qboolean G2_Remove_Bone_Index(boneInfo_v& blist, const int index);

qboolean G2_Set_Bone_Anim(const CGhoul2Info* ghlInfo, boneInfo_v& blist, const char* boneName, const int startFrame, const int endFrame, const int flags, const float animSpeed, const int currentTime, const float setFrame, const int blendTime);

qboolean G2_Get_Bone_Anim(const CGhoul2Info* ghlInfo, boneInfo_v& blist, const char* boneName, const int currentTime, float* currentFrame, int* startFrame, int* endFrame, int* flags, float* retAnimSpeed);

qboolean G2_Get_Bone_Anim_Range(const CGhoul2Info* ghlInfo, const boneInfo_v& blist, const char* boneName, int* startFrame, int* endFrame);

qboolean G2_Get_Bone_Anim_Range_Index(const boneInfo_v& blist, const int boneIndex, int* startFrame, int* endFrame);
qboolean G2_Pause_Bone_Anim(const CGhoul2Info* ghlInfo, boneInfo_v& blist, const char* boneName, const int currentTime);
qboolean G2_Pause_Bone_Anim_Index(boneInfo_v& blist, const int boneIndex, const int currentTime, const int numFrames);
qboolean G2_IsPaused(const CGhoul2Info* ghlInfo, const boneInfo_v& blist, const char* boneName);
qboolean G2_Stop_Bone_Anim(const CGhoul2Info* ghlInfo, boneInfo_v& blist, const char* boneName);
qboolean G2_Stop_Bone_Angles(const CGhoul2Info* ghlInfo, boneInfo_v& blist, const char* boneName);
//rww - RAGDOLL_BEGIN
void G2_Animate_Bone_List(CGhoul2Info_v& ghoul2, const int currentTime, const int index, CRagDollUpdateParams* params);
//rww - RAGDOLL_END

void G2_Init_Bone_List(boneInfo_v& blist, const int numBones);
int G2_Find_Bone_In_List(const boneInfo_v& blist, const int boneNum);
qboolean G2_Set_Bone_Angles_Matrix(const CGhoul2Info* ghlInfo, boneInfo_v& blist, const char* boneName, const mdxaBone_t& matrix, const int flags, const int blendTime, const int currentTime);
int G2_Get_Bone_Index(CGhoul2Info* ghoul2, const char* boneName, qboolean bAddIfNotFound);
qboolean G2_Set_Bone_Angles_Index(CGhoul2Info* ghlInfo, boneInfo_v& blist, const int index, const float* angles, const int flags, const Eorientations yaw, const Eorientations pitch, const Eorientations roll, const int blendTime, const int currentTime);
qboolean G2_Set_Bone_Angles_Matrix_Index(boneInfo_v& blist, const int index, const mdxaBone_t& matrix, const int flags, const int blendTime, const int currentTime);
qboolean G2_Stop_Bone_Anim_Index(boneInfo_v& blist, const int index);
qboolean G2_Stop_Bone_Angles_Index(boneInfo_v& blist, const int index);

qboolean G2_Set_Bone_Anim_Index(boneInfo_v& blist, const int index, const int startFrame, const int endFrame, const int flags, const float animSpeed, const int currentTime, const float setFrame, const int blendTime, const int numFrames);

qboolean G2_Get_Bone_Anim_Index(boneInfo_v& blist, const int index, const int currentTime, float* currentFrame, int* startFrame, int* endFrame, int* flags, float* retAnimSpeed, const int numFrames);

// misc functions G2_misc.cpp
void G2_List_Model_Surfaces(const char* fileName);
void G2_List_Model_Bones(const char* fileName);
qboolean G2_GetAnimFileName(const char* fileName, char** filename);

#ifdef _G2_GORE
void G2_TraceModels(CGhoul2Info_v& ghoul2, vec3_t rayStart, vec3_t rayEnd, CCollisionRecord* collRecMap, int entNum, EG2_Collision eG2TraceType, int useLod, float fRadius, const float ssize, const float tsize, const float theta, const int shader, SSkinGoreData* gore, const qboolean skipIfLODNotMatch);
#else
void G2_TraceModels(CGhoul2Info_v& ghoul2, vec3_t rayStart, vec3_t rayEnd, CCollisionRecord* collRecMap, int entNum, EG2_Collision eG2TraceType, int useLod, float fRadius);
#endif
#ifdef _G2_GORE
void G2_TransformModel(CGhoul2Info_v& ghoul2, const int frameNum, vec3_t scale, CMiniHeap* G2VertSpace, int useLod, const bool ApplyGore, const SSkinGoreData* gore = nullptr);
#else
void G2_TransformModel(CGhoul2Info_v& ghoul2, const int frameNum, vec3_t scale, CMiniHeap* G2VertSpace, int useLod);
#endif

void TransformAndTranslatePoint(const vec3_t in, vec3_t out, const mdxaBone_t* mat);
void G2_GenerateWorldMatrix(const vec3_t angles, const vec3_t origin);
void TransformPoint(const vec3_t in, vec3_t out, const mdxaBone_t* mat);
void Inverse_Matrix(const mdxaBone_t* src, mdxaBone_t* dest);
void* G2_FindSurface(const model_s* mod, const int index, const int lod);
void G2_SaveGhoul2Models(CGhoul2Info_v& ghoul2);
void G2_LoadGhoul2Model(CGhoul2Info_v& ghoul2, const char* buffer);

// internal bolt calls. G2_bolts.cpp
int G2_Add_Bolt(const CGhoul2Info* ghlInfo, boltInfo_v& bltlist, surfaceInfo_v& slist, const char* boneName);
qboolean G2_Remove_Bolt(boltInfo_v& bltlist, const int index);
void G2_Init_Bolt_List(boltInfo_v& bltlist);
int G2_Find_Bolt_boneNum(const boltInfo_v& bltlist, const int boneNum);
int G2_Find_Bolt_surfaceNum(const boltInfo_v& bltlist, const int surfaceNum, const int flags);
int G2_Add_Bolt_Surf_Num(const CGhoul2Info* ghlInfo, boltInfo_v& bltlist, const surfaceInfo_v& slist, const int surfNum);

// API calls - G2_API.cpp
void RestoreGhoul2InfoArray();
void SaveGhoul2InfoArray();

qhandle_t G2API_PrecacheGhoul2Model(const char* fileName);

int G2API_InitGhoul2Model(CGhoul2Info_v& ghoul2, const char* fileName, int modelIndex, const qhandle_t customSkin = NULL_HANDLE, const qhandle_t customShader = NULL_HANDLE, int modelFlags = 0, const int lodBias = 0);
qboolean G2API_SetLodBias(CGhoul2Info* ghlInfo, const int lodBias);
qboolean G2API_SetSkin(CGhoul2Info* ghlInfo, const qhandle_t customSkin, const qhandle_t renderSkin = 0);
qboolean G2API_SetShader(CGhoul2Info* ghlInfo, const qhandle_t customShader);
qboolean G2API_RemoveGhoul2Model(CGhoul2Info_v& ghlInfo, const int modelIndex);
qboolean G2API_SetSurfaceOnOff(CGhoul2Info* ghlInfo, const char* surfaceName, const int flags);
qboolean G2API_SetRootSurface(CGhoul2Info_v& ghlInfo, const int modelIndex, const char* surfaceName);
qboolean G2API_RemoveSurface(CGhoul2Info* ghlInfo, const int index);
int G2API_AddSurface(CGhoul2Info* ghlInfo, const int surfaceNumber, const int polyNumber, const float BarycentricI, const float BarycentricJ, const int lod);

qboolean G2API_SetBoneAnim(CGhoul2Info* ghlInfo, const char* boneName, const int startFrame, const int endFrame, const int flags, const float animSpeed, const int currentTime, const float setFrame = -1, const int blendTime = -1);

qboolean	G2API_GetBoneAnim(CGhoul2Info* ghlInfo, const char* boneName, const int currentTime, float* currentFrame,
	int* startFrame, int* endFrame, int* flags, float* animSpeed, qhandle_t* modelList);
qboolean	G2API_GetBoneAnimIndex(CGhoul2Info* ghlInfo, const int iBoneIndex, const int currentTime, float* currentFrame,
	int* startFrame, int* endFrame, int* flags, float* animSpeed, qhandle_t* modelList);

qboolean G2API_GetAnimRange(CGhoul2Info* ghlInfo, const char* boneName, int* startFrame, int* endFrame);
qboolean G2API_GetAnimRangeIndex(CGhoul2Info* ghlInfo, const int boneIndex, int* startFrame, int* endFrame);
qboolean	G2API_PauseBoneAnim(CGhoul2Info* ghlInfo, const char* boneName, const int currentTime);
qboolean	G2API_PauseBoneAnimIndex(CGhoul2Info* ghlInfo, const int boneIndex, const int currentTime);
qboolean G2API_IsPaused(CGhoul2Info* ghlInfo, const char* boneName);
qboolean G2API_StopBoneAnim(CGhoul2Info* ghlInfo, const char* boneName);

qboolean G2API_SetBoneAngles(CGhoul2Info* ghlInfo, const char* boneName, const vec3_t angles, const int flags, const Eorientations up, const Eorientations left, const Eorientations forward, qhandle_t* modelList, const int blendTime = 0, const int currentTime = 0);

qboolean	G2API_SetBoneAnglesOffset(CGhoul2Info* ghlInfo, const char* boneName, const vec3_t angles, const int flags,
	const Eorientations up, const Eorientations right, const Eorientations forward, qhandle_t* modelList,
	int blendTime = 0, int currentTime = 0, const vec3_t offset = nullptr);

qboolean G2API_StopBoneAngles(CGhoul2Info* ghlInfo, const char* boneName);
qboolean G2API_RemoveBone(CGhoul2Info* ghlInfo, const char* boneName);
qboolean G2API_RemoveBolt(CGhoul2Info* ghlInfo, const int index);
int G2API_AddBolt(CGhoul2Info* ghlInfo, const char* boneName);
int G2API_AddBoltSurfNum(CGhoul2Info* ghlInfo, const int surfIndex);
qboolean G2API_AttachG2Model(CGhoul2Info* ghlInfo, CGhoul2Info* ghlInfoTo, int toBoltIndex, int toModel);
qboolean G2API_DetachG2Model(CGhoul2Info* ghlInfo);
qboolean G2API_AttachEnt(int* boltInfo, CGhoul2Info* ghlInfoTo, int toBoltIndex, int entNum, int toModelNum);
void G2API_DetachEnt(int* boltInfo);

qboolean G2API_GetBoltMatrix(CGhoul2Info_v& ghoul2, const int modelIndex, const int boltIndex, mdxaBone_t* matrix, const vec3_t angles, const vec3_t position, const int frameNum, qhandle_t* modelList, const vec3_t scale);

void G2API_ListSurfaces(CGhoul2Info* ghlInfo);
void G2API_ListBones(CGhoul2Info* ghlInfo, const int frame);
qboolean	G2API_HaveWeGhoul2Models(CGhoul2Info_v& ghoul2);
void G2API_SetGhoul2ModelIndexes(CGhoul2Info_v& ghoul2, qhandle_t* modelList, const qhandle_t* skinList);
qboolean G2API_SetGhoul2ModelFlags(CGhoul2Info* ghlInfo, const int flags);
int G2API_GetGhoul2ModelFlags(CGhoul2Info* ghlInfo);

qboolean G2API_GetAnimFileName(CGhoul2Info* ghlInfo, char** filename);

void G2API_CollisionDetect(CCollisionRecord* collRecMap, CGhoul2Info_v& ghoul2, const vec3_t angles, const vec3_t position, const int frame_Number, int entNum, vec3_t rayStart, vec3_t rayEnd, vec3_t scale, CMiniHeap* G2VertSpace, EG2_Collision eG2TraceType, int useLod, float fRadius);
void G2API_GiveMeVectorFromMatrix(mdxaBone_t& boltMatrix, Eorientations flags, vec3_t& vec);
void G2API_CopyGhoul2Instance(const CGhoul2Info_v& ghoul2From, CGhoul2Info_v& ghoul2To, int modelIndex = -1);
void G2API_CleanGhoul2Models(CGhoul2Info_v& ghoul2);
int G2API_GetParentSurface(CGhoul2Info* ghlInfo, const int index);
int G2API_GetSurfaceIndex(CGhoul2Info* ghlInfo, const char* surfaceName);
char* G2API_GetSurfaceName(CGhoul2Info* ghlInfo, const int surfNumber);
char* G2API_GetGLAName(CGhoul2Info* ghlInfo);

qboolean	G2API_SetBoneAnglesMatrix(CGhoul2Info* ghlInfo, const char* boneName, const mdxaBone_t& matrix, const int flags,
	qhandle_t* modelList, int blendTime = 0, int currentTime = 0);

qboolean G2API_SetNewOrigin(CGhoul2Info* ghlInfo, const int boltIndex);
int G2API_GetBoneIndex(CGhoul2Info* ghlInfo, const char* boneName, const qboolean bAddIfNotFound);
qboolean G2API_StopBoneAnglesIndex(CGhoul2Info* ghlInfo, const int index);
qboolean G2API_StopBoneAnimIndex(CGhoul2Info* ghlInfo, const int index);

qboolean	G2API_SetBoneAnglesIndex(CGhoul2Info* ghlInfo, const int index, const vec3_t angles, const int flags,
	const Eorientations yaw, const Eorientations pitch, const Eorientations roll,
	qhandle_t* modelList, int blendTime, int currentTime);

qboolean	G2API_SetBoneAnglesMatrixIndex(CGhoul2Info* ghlInfo, const int index, const mdxaBone_t& matrix,
	const int flags, qhandle_t* modelList, int blendTime, int currentTime);

qboolean G2API_SetBoneAnimIndex(CGhoul2Info* ghlInfo, const int index, const int astartFrame, const int aendFrame, const int flags, const float animSpeed, const int currentTime, const float setFrame, const int blendTime);

qboolean G2API_SetAnimIndex(CGhoul2Info* ghlInfo, const int index);
int G2API_GetAnimIndex(const CGhoul2Info* ghlInfo);
void G2API_SaveGhoul2Models(CGhoul2Info_v& ghoul2);
void G2API_LoadGhoul2Models(CGhoul2Info_v& ghoul2, const char* buffer);
void G2API_LoadSaveCodeDestructGhoul2Info(CGhoul2Info_v& ghoul2);
char* G2API_GetAnimFileNameIndex(const qhandle_t modelIndex);
char* G2API_GetAnimFileInternalNameIndex(const qhandle_t modelIndex);
int G2API_GetSurfaceRenderStatus(CGhoul2Info* ghlInfo, const char* surfaceName);

// From tr_ghoul2.cpp
void G2_ConstructGhoulSkeleton(CGhoul2Info_v& ghoul2, const int frameNum, const bool checkForNewOrigin, const vec3_t scale);
void G2_GetBoltMatrixLow(CGhoul2Info& ghoul2, const int boltNum, const vec3_t scale, mdxaBone_t& retMatrix);
void G2_TimingModel(boneInfo_t& bone, const int currentTime, const int numFramesInFile, int& currentFrame, int& newFrame, float& lerp);

qboolean G2_SetupModelPointers(CGhoul2Info_v& ghoul2); // returns true if any model is properly set up
qboolean G2_SetupModelPointers(CGhoul2Info* ghlInfo); // returns true if the model is properly set up

//#ifdef _G2_GORE	// These exist regardless, non-gore versions are empty
void G2API_AddSkinGore(CGhoul2Info_v& ghoul2, SSkinGoreData& gore);
void G2API_ClearSkinGore(CGhoul2Info_v& ghoul2);
#endif
//#endif
