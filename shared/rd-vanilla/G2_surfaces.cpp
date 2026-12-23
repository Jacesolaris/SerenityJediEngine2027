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

#ifndef __Q_SHARED_H
#include "qcommon/q_shared.h"
#endif

#if !defined(TR_LOCAL_H)
#include "rd-vanilla/tr_local.h"
#endif

#if !defined(G2_H_INC)
#include "ghoul2/G2.h"
#endif

#define G2_MODEL_OK(g) ((g)&&(g)->mValid&&(g)->aHeader&&(g)->currentModel&&(g)->animModel)

class CQuickOverride
{
	int mOverride[512];
	int mAt[512];
	int mCurrentTouch;
public:
	CQuickOverride() : mAt{}
	{
		mCurrentTouch = 1;
		for (int i = 0; i < 512; i++)
		{
			mOverride[i] = 0;
		}
	}

	void Invalidate()
	{
		mCurrentTouch++;
	}
	void Set(const int index, const int pos)
	{
		if (index == 10000)
		{
			return;
		}
		assert(index >= 0 && index < 512);
		mOverride[index] = mCurrentTouch;
		mAt[index] = pos;
	}
	int Test(const int index) const
	{
		assert(index >= 0 && index < 512);
		if (mOverride[index] != mCurrentTouch)
		{
			return -1;
		}
		return mAt[index];
	}
};

static CQuickOverride QuickOverride;

// find a particular surface in the surface override list
const surfaceInfo_t* G2_FindOverrideSurface(const int surfaceNum, const surfaceInfo_v& surfaceList)
{
	if (surfaceNum < 0)
	{
		// starting a new lookup
		QuickOverride.Invalidate();
		for (size_t i = 0; i < surfaceList.size(); i++)
		{
			if (surfaceList[i].surface >= 0)
			{
				QuickOverride.Set(surfaceList[i].surface, i);
			}
		}
		return nullptr;
	}
	const int idx = QuickOverride.Test(surfaceNum);
	if (idx < 0)
	{
		if (surfaceNum == 10000)
		{
			for (const auto& i : surfaceList)
			{
				if (i.surface == surfaceNum)
				{
					return &i;
				}
			}
		}
#if _DEBUG
		// look through entire list
		size_t i;
		for (i = 0; i < surfaceList.size(); i++)
		{
			if (surfaceList[i].surface == surfaceNum)
			{
				break;
			}
		}
		// didn't find it.
		assert(i == surfaceList.size()); // our quickoverride is not working right
#endif
		return nullptr;
	}
	assert(idx >= 0 && idx < static_cast<int>(surfaceList.size()));
	assert(surfaceList[idx].surface == surfaceNum);
	return &surfaceList[idx];
}

// given a surface name, lets see if it's legal in the model
int G2_IsSurfaceLegal(const model_s* mod_m, const char* surfaceName, uint32_t* flags)
{
	assert(mod_m);
	assert(mod_m->mdxm);
#else
#include "rd-common/tr_types.h"
#include "ghoul2/G2.h"
#include "ghoul2/g2_local.h"
#include "rd-vanilla/tr_local.h"

class CConstructBoneList
{
public:
	int				surfaceNum;
	int* boneUsedList;
	surfaceInfo_v& rootSList;
	model_t* currentModel;
	boneInfo_v& boneList;

	CConstructBoneList(
		const int				initsurfaceNum,
		int* initboneUsedList,
		surfaceInfo_v& initrootSList,
		model_t* initcurrentModel,
		boneInfo_v& initboneList) :

		surfaceNum(initsurfaceNum),
		boneUsedList(initboneUsedList),
		rootSList(initrootSList),
		currentModel(initcurrentModel),
		boneList(initboneList) {}
};

extern void G2_ConstructUsedBoneList(CConstructBoneList& CBL);

//=====================================================================================================================
// Surface List handling routines - so entities can determine what surfaces attached to a model are operational or not.

// find a particular surface in the surface override list
surfaceInfo_t* G2_FindOverrideSurface(const int surfaceNum, surfaceInfo_v& surfaceList)
{
	// look through entire list
	for (auto& i : surfaceList)
	{
		if (i.surface == surfaceNum)
		{
			return &i;
		}
	}
	// didn't find it.
	return nullptr;
}

// given a surface name, lets see if it's legal in the model
int G2_IsSurfaceLegal(void* mod, const char* surfaceName, int* flags)
{
	const model_t* mod_m = static_cast<model_t*>(mod);
#endif
	auto surf = reinterpret_cast<mdxmSurfHierarchy_t*>(reinterpret_cast<byte*>(mod_m->mdxm) + mod_m->mdxm->ofsSurfHierarchy);

	for (int i = 0; i < mod_m->mdxm->numSurfaces; i++)
	{
		if (!Q_stricmp(surfaceName, surf->name))
		{
			*flags = surf->flags;
			return i;
		}
		// find the next surface
#ifdef SP_GAME
		surf = reinterpret_cast<mdxmSurfHierarchy_t*>(reinterpret_cast<byte*>(surf) + reinterpret_cast<intptr_t>(&static_cast<mdxmSurfHierarchy_t*>(nullptr)->childIndexes
			[surf->numChildren]));
	}
	return -1;
}

/************************************************************************************************
 * G2_FindSurface
 *    find a surface in a ghoul2 surface override list based on it's name
 *
 * Input
 *    filename of model, surface list of model instance, name of surface, int to be filled in
 * with the index of this surface (defaults to NULL)
 *
 * Output
 *    pointer to surface if successful, false otherwise
 *
 ************************************************************************************************/
static const mdxmSurface_t* G2_FindSurface(const CGhoul2Info* ghlInfo, const surfaceInfo_v& slist, const char* surfaceName, int* surfIndex)
{
	// find the model we want
	assert(G2_MODEL_OK(ghlInfo));

	const mdxmHierarchyOffsets_t* surfIndexes = reinterpret_cast<mdxmHierarchyOffsets_t*>(reinterpret_cast<byte*>(ghlInfo->currentModel->mdxm) + sizeof(mdxmHeader_t));
#else
		surf = reinterpret_cast<mdxmSurfHierarchy_t*>(reinterpret_cast<byte*>(surf) + reinterpret_cast<size_t>(&static_cast<mdxmSurfHierarchy_t*>(nullptr)->childIndexes[
			surf->numChildren]));
	}
	return -1;
}

/************************************************************************************************
 * G2_FindSurface
 *    find a surface in a ghoul2 surface override list based on it's name
 *
 * Input
 *    filename of model, surface list of model instance, name of surface, int to be filled in
 * with the index of this surface (defaults to NULL)
 *
 * Output
 *    pointer to surface if successful, false otherwise
 *
 ************************************************************************************************/
mdxmSurface_t* G2_FindSurface(const CGhoul2Info* ghlInfo, const surfaceInfo_v& slist, const char* surfaceName, int* surfIndex)
{
	// find the model we want
	const auto mod = const_cast<model_t*>(ghlInfo->currentModel);
	const auto surfIndexes = reinterpret_cast<mdxmHierarchyOffsets_t*>(reinterpret_cast<byte*>(mod->mdxm) + sizeof(mdxmHeader_t));

	// did we find a ghoul 2 model or not?
	if (!mod->mdxm)
	{
		assert(0);
		if (surfIndex)
		{
			*surfIndex = -1;
		}
		return nullptr;
	}
#endif

	// first find if we already have this surface in the list
	for (int i = slist.size() - 1; i >= 0; i--)
	{
		if (slist[i].surface != 10000 && slist[i].surface != -1)
		{
#ifdef SP_GAME
			const mdxmSurface_t* surf = static_cast<mdxmSurface_t*>(G2_FindSurface(ghlInfo->currentModel, slist[i].surface, 0));
			// back track and get the surfinfo struct for this surface
			const mdxmSurfHierarchy_t* surfInfo = reinterpret_cast<mdxmSurfHierarchy_t*>((byte*)surfIndexes + surfIndexes->offsets[surf->thisSurfaceIndex]);
#else
			const auto surf = static_cast<mdxmSurface_t*>(G2_FindSurface(mod, slist[i].surface, 0));
			// back track and get the surfinfo struct for this surface
			const mdxmSurfHierarchy_t* surfInfo = reinterpret_cast<mdxmSurfHierarchy_t*>(reinterpret_cast<byte*>(surfIndexes) + surfIndexes->offsets[surf->
				thisSurfaceIndex]);
#endif

			// are these the droids we're looking for?
			if (!Q_stricmp(surfInfo->name, surfaceName))
			{
				// yup
				if (surfIndex)
				{
					*surfIndex = i;
				}
				return surf;
			}
		}
	}
	// didn't find it
	if (surfIndex)
	{
		*surfIndex = -1;
	}
	return nullptr;
}

// set a named surface offFlags - if it doesn't find a surface with this name in the list then it will add one.
#ifdef SP_GAME
qboolean G2_SetSurfaceOnOff(CGhoul2Info* ghlInfo, const char* surfaceName, const int offFlags)
{
	int					surfIndex = -1;

	// find the model we want
	// first find if we already have this surface in the list
	const mdxmSurface_t* surf = G2_FindSurface(ghlInfo, ghlInfo->mSlist, surfaceName, &surfIndex);
	if (surf)
	{
		// set descendants value

		// slist[surfIndex].offFlags = offFlags;
		// seems to me that we shouldn't overwrite the other flags.
		// the only bit we really care about in the incoming flags is the off bit
		ghlInfo->mSlist[surfIndex].offFlags &= ~(G2SURFACEFLAG_OFF | G2SURFACEFLAG_NODESCENDANTS);
		ghlInfo->mSlist[surfIndex].offFlags |= offFlags & (G2SURFACEFLAG_OFF | G2SURFACEFLAG_NODESCENDANTS);
		return qtrue;
	}
	// ok, not in the list already - in that case, lets verify this surface exists in the model mesh
	uint32_t flags = 0;
	const int surfaceNum = G2_IsSurfaceLegal(ghlInfo->currentModel, surfaceName, &flags);
	if (surfaceNum != -1)
	{
		uint32_t newflags = flags;
#else
qboolean G2_SetSurfaceOnOff(CGhoul2Info* ghlInfo, surfaceInfo_v& slist, const char* surfaceName, const int offFlags)
{
	int					surfIndex = -1;
	// find the model we want
	const auto mod = const_cast<model_t*>(ghlInfo->currentModel);

	// did we find a ghoul 2 model or not?
	if (!mod->mdxm)
	{
		assert(0);
		return qfalse;
	}

	// first find if we already have this surface in the list
	const mdxmSurface_t* surf = G2_FindSurface(ghlInfo, slist, surfaceName, &surfIndex);
	if (surf)
	{
		// set descendants value

		// slist[surfIndex].offFlags = offFlags;
		// seems to me that we shouldn't overwrite the other flags.
		// the only bit we really care about in the incoming flags is the off bit
		slist[surfIndex].offFlags &= ~(G2SURFACEFLAG_OFF | G2SURFACEFLAG_NODESCENDANTS);
		slist[surfIndex].offFlags |= offFlags & (G2SURFACEFLAG_OFF | G2SURFACEFLAG_NODESCENDANTS);
		return qtrue;
	}
	// ok, not in the list already - in that case, lets verify this surface exists in the model mesh
	int	flags = 0;
	const int surfaceNum = G2_IsSurfaceLegal(mod, surfaceName, &flags);
	if (surfaceNum != -1)
	{
		int newflags = flags;
#endif
		// the only bit we really care about in the incoming flags is the off bit
		newflags &= ~(G2SURFACEFLAG_OFF | G2SURFACEFLAG_NODESCENDANTS);
		newflags |= offFlags & (G2SURFACEFLAG_OFF | G2SURFACEFLAG_NODESCENDANTS);

		if (newflags != flags)
		{
			surfaceInfo_t temp_slist_entry;
			// insert here then because it changed, no need to add an override otherwise
			temp_slist_entry.offFlags = newflags;
			temp_slist_entry.surface = surfaceNum;

#ifdef SP_GAME
			ghlInfo->mSlist.push_back(temp_slist_entry);
		}
		return qtrue;
	}
	return qfalse;
}

static void G2_FindRecursiveSurface(const model_t* currentModel, int surfaceNum, surfaceInfo_v& root_list, int* activeSurfaces)
{
	assert(currentModel);
	assert(currentModel->mdxm);
#else
			slist.push_back(temp_slist_entry);
		}
		return qtrue;
	}
	return qfalse;
}

void G2_SetSurfaceOnOffFromSkin(CGhoul2Info* ghlInfo, const qhandle_t renderSkin)
{
	const skin_t* skin = R_GetSkinByHandle(renderSkin);

	ghlInfo->mSlist.clear();	//remove any overrides we had before.
	ghlInfo->mMeshFrameNum = 0;

	for (int j = 0; j < skin->numSurfaces; j++)
	{
		// the names have both been lowercased
		//FIXME: why is this using the shader name and not the surface name?
		if (strcmp(static_cast<shader_t*>(skin->surfaces[j]->shader)->name, "*off") == 0) {
			G2_SetSurfaceOnOff(ghlInfo, ghlInfo->mSlist, skin->surfaces[j]->name, G2SURFACEFLAG_OFF);
		}
		else
		{
			int	flags = 0;
			const int surfaceNum = G2_IsSurfaceLegal((void*)ghlInfo->currentModel, skin->surfaces[j]->name, &flags);
			if (surfaceNum != -1 && !(flags & G2SURFACEFLAG_OFF))	//only turn on if it's not an "_off" surface
			{
				G2_SetSurfaceOnOff(ghlInfo, ghlInfo->mSlist, skin->surfaces[j]->name, 0);
			}
		}
	}
}

// return a named surfaces off flags - should tell you if this surface is on or off.
int G2_IsSurfaceOff(CGhoul2Info* ghlInfo, surfaceInfo_v& slist, const char* surfaceName)
{
	const model_t* mod = const_cast<model_t*>(ghlInfo->currentModel);
	int					surfIndex = -1;

	// did we find a ghoul 2 model or not?
	if (!mod->mdxm)
	{
		return 0;
	}

	// first find if we already have this surface in the list
	const mdxmSurface_t* surf = G2_FindSurface(ghlInfo, slist, surfaceName, &surfIndex);
	if (surf)
	{
		// set descendants value
		return slist[surfIndex].offFlags;
	}
	// ok, we didn't find it in the surface list. Lets look at the original surface then.

	auto surface = reinterpret_cast<mdxmSurfHierarchy_t*>(reinterpret_cast<byte*>(mod->mdxm) + mod->mdxm->ofsSurfHierarchy);

	for (int i = 0; i < mod->mdxm->numSurfaces; i++)
	{
		if (!Q_stricmp(surfaceName, surface->name))
		{
			return surface->flags;
		}
		// find the next surface
		surface = reinterpret_cast<mdxmSurfHierarchy_t*>(reinterpret_cast<byte*>(surface) + reinterpret_cast<intptr_t>(&static_cast<mdxmSurfHierarchy_t*>(nullptr)->
			childIndexes[surface->numChildren]));
	}

	assert(0);
	return 0;
}

static void G2_FindRecursiveSurface(model_t* currentModel, int surfaceNum, surfaceInfo_v& root_list, int* activeSurfaces)
{
#endif
	const mdxmSurface_t* surface = static_cast<mdxmSurface_t*>(G2_FindSurface(currentModel, surfaceNum, 0));
#ifdef SP_GAME
	const mdxmHierarchyOffsets_t* surfIndexes = reinterpret_cast<mdxmHierarchyOffsets_t*>(reinterpret_cast<byte*>(currentModel->mdxm) + sizeof(mdxmHeader_t));
	const mdxmSurfHierarchy_t* surfInfo = reinterpret_cast<mdxmSurfHierarchy_t*>((byte*)surfIndexes + surfIndexes->offsets[surface->thisSurfaceIndex]);
#else
	const auto surfIndexes = reinterpret_cast<mdxmHierarchyOffsets_t*>(reinterpret_cast<byte*>(currentModel->mdxm) + sizeof(mdxmHeader_t));
	const mdxmSurfHierarchy_t* surfInfo = reinterpret_cast<mdxmSurfHierarchy_t*>(reinterpret_cast<byte*>(surfIndexes) + surfIndexes->offsets[surface->thisSurfaceIndex]);
#endif

	// see if we have an override surface in the surface list
	const surfaceInfo_t* surf_override = G2_FindOverrideSurface(surfaceNum, root_list);

	// really, we should use the default flags for this surface unless it's been overriden
	int offFlags = surfInfo->flags;

	// set the off flags if we have some
	if (surf_override)
	{
		offFlags = surf_override->offFlags;
	}

	// if this surface is not off, indicate as such in the active surface list
	if (!(offFlags & G2SURFACEFLAG_OFF))
	{
		activeSurfaces[surfaceNum] = 1;
	}
	else
		// if we are turning off all descendants, then stop this recursion now
		if (offFlags & G2SURFACEFLAG_NODESCENDANTS)
		{
			return;
		}

	// now recursively call for the children
	for (int i = 0; i < surfInfo->numChildren; i++)
	{
		surfaceNum = surfInfo->childIndexes[i];
		G2_FindRecursiveSurface(currentModel, surfaceNum, root_list, activeSurfaces);
	}
}

#ifdef SP_GAME
qboolean G2_SetRootSurface(CGhoul2Info_v& ghoul2, const int modelIndex, const char* surfaceName)
{
	uint32_t flags = 0;

	// ----------------------------------------------------------------------
	// Safety: validate model index
	// ----------------------------------------------------------------------
	if (modelIndex < 0 || modelIndex >= static_cast<int>(ghoul2.size()))
	{
		Com_Printf(
			"G2_SetRootSurface WARNING: invalid modelIndex %d (size %d)\n",
			modelIndex,
			static_cast<int>(ghoul2.size())
		);
		return qfalse;
	}

	// ----------------------------------------------------------------------
	// Safety: validate model and mdxm pointer
	// ----------------------------------------------------------------------
	if (ghoul2[modelIndex].currentModel == nullptr)
	{
		Com_Printf(
			"G2_SetRootSurface WARNING: currentModel is NULL for modelIndex %d\n",
			modelIndex
		);
		return qfalse;
	}

	if (ghoul2[modelIndex].currentModel->mdxm == nullptr)
	{
		Com_Printf(
			"G2_SetRootSurface WARNING: mdxm is NULL for modelIndex %d\n",
			modelIndex
		);
		return qfalse;
	}

	// ----------------------------------------------------------------------
	// Find legal surface and set as root if found
	// ----------------------------------------------------------------------
	const int surf = G2_IsSurfaceLegal(
		ghoul2[modelIndex].currentModel,
		surfaceName,
		&flags
	);

	if (surf != -1)
	{
		ghoul2[modelIndex].mSurfaceRoot = surf;
		return qtrue;
	}

	// ----------------------------------------------------------------------
	// Surface not found: log instead of assert
	// ----------------------------------------------------------------------
	Com_Printf(
		"G2_SetRootSurface WARNING: surface '%s' not found on modelIndex %d\n",
		surfaceName,
		modelIndex
	);

	return qfalse;
}
#else
void G2_RemoveRedundantGeneratedSurfaces(surfaceInfo_v& slist, const int* activeSurfaces)
{
	// walk the surface list, removing surface overrides or generated surfaces that are pointing at surfaces that aren't active anymore
	for (size_t i = 0; i < slist.size(); i++)
	{
		if (slist[i].surface != -1)
		{
			// is this a generated surface?
			if (slist[i].offFlags & G2SURFACEFLAG_GENERATED)
			{
				// if it's not in the list, remove it
				if (!activeSurfaces[slist[i].genPolySurfaceIndex & 0xffff])
				{
					G2_RemoveSurface(slist, i);
				}
			}
			// no, so it does point back at a legal surface
			else
			{
				// if it's not in the list, remove it
				if (!activeSurfaces[slist[i].surface])
				{
					G2_RemoveSurface(slist, i);
				}
			}
		}
	}
}

qboolean G2_SetRootSurface(CGhoul2Info_v& ghoul2, const int modelIndex, const char* surfaceName)
{
	int					flags = 0;

	assert(ghoul2[modelIndex].currentModel && ghoul2[modelIndex].animModel);

	const auto mod_m = const_cast<model_t*>(ghoul2[modelIndex].currentModel);
	const model_t* mod_a = const_cast<model_t*>(ghoul2[modelIndex].animModel);

	// did we find a ghoul 2 model or not?
	if (!mod_m->mdxm)
	{
		return qfalse;
	}

	// first find if we already have this surface in the list
	const int surf = G2_IsSurfaceLegal(mod_m, surfaceName, &flags);
	if (surf != -1)
	{
		// first see if this ghoul2 model already has this as a root surface
		if (ghoul2[modelIndex].mSurfaceRoot == surf)
		{
			return qtrue;
		}

		// set the root surface
		ghoul2[modelIndex].mSurfaceRoot = surf;

		// ok, now the tricky bits.
		// firstly, generate a list of active / on surfaces below the root point

		// gimme some space to put this list into
		const auto activeSurfaces = static_cast<int*>(Z_Malloc(mod_m->mdxm->numSurfaces * 4, TAG_GHOUL2, qtrue));
		memset(activeSurfaces, 0, static_cast<size_t>(mod_m->mdxm->numSurfaces) * 4);
		const auto active_bones = static_cast<int*>(Z_Malloc(mod_a->mdxa->numBones * 4, TAG_GHOUL2, qtrue));
		memset(active_bones, 0, static_cast<size_t>(mod_a->mdxa->numBones) * 4);

		G2_FindRecursiveSurface(mod_m, surf, ghoul2[modelIndex].mSlist, activeSurfaces);

		// now generate the used bone list
		CConstructBoneList	cbl(ghoul2[modelIndex].mSurfaceRoot,
			active_bones,
			ghoul2[modelIndex].mSlist,
			mod_m,
			ghoul2[modelIndex].mBlist);

		G2_ConstructUsedBoneList(cbl);

		// now remove all procedural or override surfaces that refer to surfaces that arent on this list
		G2_RemoveRedundantGeneratedSurfaces(ghoul2[modelIndex].mSlist, activeSurfaces);

		// now remove all bones that are pointing at bones that aren't active
		G2_RemoveRedundantBoneOverrides(ghoul2[modelIndex].mBlist, active_bones);

		// then remove all bolts that point at surfaces or bones that *arent* active.
		G2_RemoveRedundantBolts(ghoul2[modelIndex].mBltlist, ghoul2[modelIndex].mSlist, activeSurfaces, active_bones);

		// then remove all models on this ghoul2 instance that use those bolts that are being removed.
		for (int i = 0; i < ghoul2.size(); i++)
		{
			// are we even bolted to anything?
			if (ghoul2[i].mModelindex != -1 && ghoul2[i].mModelBoltLink != -1) // skip slots already removed (Debug assert in G2API_RemoveGhoul2Model when a saber cut a limb)
			{
				const int	bolt_mod = ghoul2[i].mModelBoltLink >> MODEL_SHIFT & MODEL_AND;
				const int	bolt_num = ghoul2[i].mModelBoltLink >> BOLT_SHIFT & BOLT_AND;
				// if either the bolt list is too small, or the bolt we are pointing at references nothing, remove this model
				if (static_cast<int>(ghoul2[bolt_mod].mBltlist.size()) <= bolt_num ||
					ghoul2[bolt_mod].mBltlist[bolt_num].boneNumber == -1 &&
					ghoul2[bolt_mod].mBltlist[bolt_num].surfaceNumber == -1)
				{
					CGhoul2Info_v* g2i = &ghoul2;
					G2API_RemoveGhoul2Model(&g2i, i);
				}
			}
		}
		//No support for this, for now.

		// remember to free what we used
		Z_Free(activeSurfaces);
		Z_Free(active_bones);

		return qtrue;
	}
	return qfalse;
}
#endif

extern int G2_DecideTraceLod(CGhoul2Info& ghoul2, int useLod);
int G2_AddSurface(CGhoul2Info* ghoul2, const int surfaceNumber, const int polyNumber, const float BarycentricI, const float BarycentricJ, int lod)
{
#ifdef SP_GAME
	lod = G2_DecideTraceLod(*ghoul2, lod);

	// first up, see if we have a free one already set up  - look only from the end of the constant surfaces onwards
	size_t i = 0;
	for (i = 0; i < ghoul2->mSlist.size(); i++)
	{
		// is the surface count -1? That would indicate it's free
		if (ghoul2->mSlist[i].surface == -1)
		{
			break;
		}
	}
	if (i == ghoul2->mSlist.size())
	{
		ghoul2->mSlist.emplace_back();
	}
#else
	surfaceInfo_t temp_slist_entry;

	// decide if LOD is legal
	lod = G2_DecideTraceLod(*ghoul2, lod);

	// first up, see if we have a free one already set up  - look only from the end of the constant surfaces onwards
	for (size_t i = 0; i < ghoul2->mSlist.size(); i++)
	{
		// is the surface count -1? That would indicate it's free
		if (ghoul2->mSlist[i].surface == -1)
		{
#endif
	ghoul2->mSlist[i].offFlags = G2SURFACEFLAG_GENERATED;
	ghoul2->mSlist[i].surface = 10000;		// no model will ever have 10000 surfaces
	ghoul2->mSlist[i].genBarycentricI = BarycentricI;
	ghoul2->mSlist[i].genBarycentricJ = BarycentricJ;
	ghoul2->mSlist[i].genPolySurfaceIndex = (polyNumber & 0xffff) << 16 | surfaceNumber & 0xffff;
	ghoul2->mSlist[i].genLod = lod;
	return i;
}
#ifndef SP_GAME
	}

	// ok, didn't find one. Better create one

	temp_slist_entry.offFlags = G2SURFACEFLAG_GENERATED;
	temp_slist_entry.surface = 10000;
	temp_slist_entry.genBarycentricI = BarycentricI;
	temp_slist_entry.genBarycentricJ = BarycentricJ;
	temp_slist_entry.genPolySurfaceIndex = (polyNumber & 0xffff) << 16 | surfaceNumber & 0xffff;
	temp_slist_entry.genLod = lod;

	ghoul2->mSlist.push_back(temp_slist_entry);

	return ghoul2->mSlist.size() - 1;
}
#endif

qboolean G2_RemoveSurface(surfaceInfo_v& slist, const int index)
{
	// did we find it?
	if (index != -1)
	{
		// set us to be the 'not active' state
		slist[index].surface = -1;

#ifdef SP_GAME
		return qtrue;
	}
	assert(0);
	return qfalse;
}

int G2_GetParentSurface(CGhoul2Info* ghlInfo, const int index)
{
	assert(ghlInfo->currentModel);
	assert(ghlInfo->currentModel->mdxm);
	const mdxmHierarchyOffsets_t* surfIndexes = reinterpret_cast<mdxmHierarchyOffsets_t*>(reinterpret_cast<byte*>(ghlInfo->currentModel->mdxm) + sizeof(mdxmHeader_t));

	// walk each surface and see if this index is listed in it's children
	const mdxmSurface_t* surf = static_cast<mdxmSurface_t*>(G2_FindSurface(ghlInfo->currentModel, index, 0));
	const mdxmSurfHierarchy_t* surfInfo = reinterpret_cast<mdxmSurfHierarchy_t*>((byte*)surfIndexes + surfIndexes->offsets[surf->thisSurfaceIndex]);

	return surfInfo->parentIndex;
}
#else
		unsigned int new_size = slist.size();
		// now look through the list from the back and see if there is a block of -1's we can resize off the end of the list
		for (int i = slist.size() - 1; i > -1; i--)
		{
			if (slist[i].surface == -1)
			{
				new_size = i;
			}
			// once we hit one that isn't a -1, we are done.
			else
			{
				break;
			}
		}
		// do we need to resize?
		if (new_size != slist.size())
		{
			// yes, so lets do it
			slist.resize(new_size);
		}

		return qtrue;
	}

	assert(0);

	// no
	return qfalse;
}

int G2_GetParentSurface(CGhoul2Info* ghlInfo, const int index)
{
	const auto mod = const_cast<model_t*>(ghlInfo->currentModel);
	const auto surfIndexes = reinterpret_cast<mdxmHierarchyOffsets_t*>(reinterpret_cast<byte*>(mod->mdxm) + sizeof(mdxmHeader_t));

	// walk each surface and see if this index is listed in it's children
	const mdxmSurface_t* surf = static_cast<mdxmSurface_t*>(G2_FindSurface(mod, index, 0));
	const mdxmSurfHierarchy_t* surfInfo = reinterpret_cast<mdxmSurfHierarchy_t*>(reinterpret_cast<byte*>(surfIndexes) + surfIndexes->offsets[surf->
		thisSurfaceIndex]);

	return surfInfo->parentIndex;
}
#endif

int G2_GetSurfaceIndex(CGhoul2Info* ghlInfo, const char* surfaceName)
{
#ifdef SP_GAME
	uint32_t			flags = 0;
	assert(ghlInfo->currentModel);
	return G2_IsSurfaceLegal(ghlInfo->currentModel, surfaceName, &flags);
#else
	const auto mod = const_cast<model_t*>(ghlInfo->currentModel);
	int			flags = 0;

	return G2_IsSurfaceLegal(mod, surfaceName, &flags);
#endif
}

int G2_IsSurfaceRendered(CGhoul2Info* ghlInfo, const char* surfaceName, surfaceInfo_v& slist)
{
#ifdef SP_GAME
	uint32_t				flags = 0u;//, surfFlags = 0;
#else
	int						flags = 0;//, surfFlags = 0;
#endif
	int						surfIndex = 0;
	assert(ghlInfo->currentModel);
	assert(ghlInfo->currentModel->mdxm);
	if (!ghlInfo->currentModel->mdxm)
	{
		return -1;
	}

	// now travel up the skeleton to see if any of it's ancestors have a 'no descendants' turned on

	// find the original surface in the surface list
#ifdef SP_GAME
	int surfNum = G2_IsSurfaceLegal(ghlInfo->currentModel, surfaceName, &flags);
#else
	int surfNum = G2_IsSurfaceLegal(const_cast<model_t*>(ghlInfo->currentModel), surfaceName, &flags);
#endif
	if (surfNum != -1)
	{//must be legal
		//must be legal
		const mdxmHierarchyOffsets_t* surfIndexes = reinterpret_cast<mdxmHierarchyOffsets_t*>(reinterpret_cast<byte*>(ghlInfo->currentModel->mdxm) + sizeof(mdxmHeader_t));
		const mdxmSurfHierarchy_t* surfInfo = reinterpret_cast<mdxmSurfHierarchy_t*>((byte*)surfIndexes + surfIndexes->offsets[surfNum]);
		surfNum = surfInfo->parentIndex;
		// walk the surface hierarchy up until we hit the root
		// a parent index outside the model (bad or stale model data) ends the walk instead of reading outside it
		// (SJE MP crash in CG_General -> BG_GetRootSurfNameWithVariant, 2026-11-17)
		int walk_guard = 0;
		while (surfNum != -1)
		{
			if (surfNum < 0 || surfNum >= ghlInfo->currentModel->mdxm->numSurfaces || ++walk_guard > ghlInfo->currentModel->mdxm->numSurfaces
				|| surfIndexes->offsets[surfNum] <= 0 || surfIndexes->offsets[surfNum] >= ghlInfo->currentModel->mdxm->ofsEnd)
			{
				break;
			}
#ifdef SP_GAME
			uint32_t parent_flags = 0u;
#else
			int						parent_flags = 0;
#endif

			const mdxmSurfHierarchy_t* parent_surf_info = reinterpret_cast<mdxmSurfHierarchy_t*>((byte*)surfIndexes + surfIndexes->offsets[
				surfNum]);

			// find the original surface in the surface list
			//G2 was error, above comment was accurate, but we don't want the original flags, we want the parent flags
#ifdef SP_GAME
			G2_IsSurfaceLegal(ghlInfo->currentModel, parent_surf_info->name, &parent_flags);
#else
			G2_IsSurfaceLegal(const_cast<model_t*>(ghlInfo->currentModel), parent_surf_info->name, &parent_flags);
#endif

			// now see if we already have overriden this surface in the slist
			const mdxmSurface_t* parent_surf = G2_FindSurface(ghlInfo, slist, parent_surf_info->name, &surfIndex);
			if (parent_surf)
			{
				// set descendants value
				parent_flags = slist[surfIndex].offFlags;
			}
			// now we have the parent flags, lets see if any have the 'no descendants' flag set
			if (parent_flags & G2SURFACEFLAG_NODESCENDANTS)
			{
				flags |= G2SURFACEFLAG_OFF;
				break;
			}
			// set up scan of next parent
			surfNum = parent_surf_info->parentIndex;
		}
	}
	else
	{
		return -1;
	}
	if (flags == 0)
	{//it's not being overridden by a parent
		// now see if we already have overriden this surface in the slist
		const mdxmSurface_t* surf = G2_FindSurface(ghlInfo, slist, surfaceName, &surfIndex);
		if (surf)
		{
			// set descendants value
			flags = slist[surfIndex].offFlags;
		}
		// ok, at this point in flags we have what this surface is set to, and the index of the surface itself
	}
	return flags;
}
