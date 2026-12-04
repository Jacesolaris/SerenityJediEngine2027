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

// tr_models.c -- model loading and caching

#include "tr_local.h"
#include "q_profile.h"
#include "qcommon/disablewarnings.h"
#include "qcommon/sstring.h"	// #include <string>

#include <vector>
#include <map>

#define	LL(x) x=LittleLong(x)
#define	LS(x) x=LittleShort(x)
#define	LF(x) x=LittleFloat(x)

static qboolean R_LoadMD3(model_t* mod, int lod, void* buffer, const char* name, qboolean& bAlreadyCached);
/*
Ghoul2 Insert Start
*/

using modelHash_t = struct modelHash_s
{
	char		name[MAX_QPATH];
	qhandle_t	handle;
	modelHash_s* next;
};

#define FILE_HASH_SIZE		1024
static	modelHash_t* mhHashTable[FILE_HASH_SIZE];

// changes whenever the name -> handle table above changes (models added, table cleared); lets
// G2_SetupModelPointers keep a model handle it looked up while the table is unchanged (g2_fastBones)
int tr_modelHashGeneration = 1;

/*
Ghoul2 Insert End
*/

// This stuff looks a bit messy, but it's kept here as black box, and nothing appears in any .H files for other
//	modules to worry about. I may make another module for this sometime.
//
using StringOffsetAndShaderIndexDest_t = std::pair<int, int>;
using ShaderRegisterData_t = std::vector <StringOffsetAndShaderIndexDest_t>;
struct CachedEndianedModelBinary_s
{
	void* pModelDiskImage;
	int		iAllocSize;		// may be useful for mem-query, but I don't actually need it
	ShaderRegisterData_t ShaderRegisterData;
	int		iLastLevelUsedOn;
	int		iPAKFileCheckSum;	// else -1 if not from PAK

	CachedEndianedModelBinary_s()
	{
		pModelDiskImage = nullptr;
		iAllocSize = 0;
		ShaderRegisterData.clear();
		iLastLevelUsedOn = -1;
		iPAKFileCheckSum = -1;
	}
};
using CachedEndianedModelBinary_t = CachedEndianedModelBinary_s;
using CachedModels_t = std::map <sstring_t, CachedEndianedModelBinary_t>;
CachedModels_t* CachedModels = nullptr;	// the important cache item.

void RE_RegisterModels_StoreShaderRequest(const char* psModelFileName, const char* psShaderName, int* piShaderIndexPoke)
{
	char sModelName[MAX_QPATH];

	assert(CachedModels);

	Q_strncpyz(sModelName, psModelFileName, sizeof sModelName);
	Q_strlwr(sModelName);

	CachedEndianedModelBinary_t& ModelBin = (*CachedModels)[sModelName];

	if (ModelBin.pModelDiskImage == nullptr)
	{
		assert(0);	// should never happen, means that we're being called on a model that wasn't loaded
	}
	else
	{
		int iNameOffset = psShaderName - static_cast<char*>(ModelBin.pModelDiskImage);
		int iPokeOffset = (char*)piShaderIndexPoke - static_cast<char*>(ModelBin.pModelDiskImage);

		ModelBin.ShaderRegisterData.emplace_back(iNameOffset, iPokeOffset);
	}
}

static const byte FakeGLAFile[] =
{
0x32, 0x4C, 0x47, 0x41, 0x06, 0x00, 0x00, 0x00, 0x2A, 0x64, 0x65, 0x66, 0x61, 0x75, 0x6C, 0x74,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3F, 0x01, 0x00, 0x00, 0x00,
0x14, 0x01, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x18, 0x01, 0x00, 0x00, 0x68, 0x00, 0x00, 0x00,
0x26, 0x01, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x4D, 0x6F, 0x64, 0x56, 0x69, 0x65, 0x77, 0x20,
0x69, 0x6E, 0x74, 0x65, 0x72, 0x6E, 0x61, 0x6C, 0x20, 0x64, 0x65, 0x66, 0x61, 0x75, 0x6C, 0x74,
0x00, 0xCD, 0xCD, 0xCD, 0xCD, 0xCD, 0xCD, 0xCD, 0xCD, 0xCD, 0xCD, 0xCD, 0xCD, 0xCD, 0xCD, 0xCD,
0xCD, 0xCD, 0xCD, 0xCD, 0xCD, 0xCD, 0xCD, 0xCD, 0xCD, 0xCD, 0xCD, 0xCD, 0xCD, 0xCD, 0xCD, 0xCD,
0xCD, 0xCD, 0xCD, 0xCD, 0xCD, 0xCD, 0xCD, 0xCD, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF,
0x00, 0x00, 0x80, 0x3F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3F, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x80, 0x3F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3F, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFD, 0xBF, 0xFE, 0x7F, 0xFE, 0x7F, 0xFE, 0x7F,
0x00, 0x80, 0x00, 0x80, 0x00, 0x80
};

void RE_LoadWorldMap_Actual(const char* name, world_t& worldData, const int index);

// returns qtrue if loaded, and sets the supplied qbool to true if it was from cache (instead of disk)
//   (which we need to know to avoid LittleLong()ing everything again (well, the Mac needs to know anyway)...
//
// don't use ri.xxx functions in case running on dedicated...
//
static qboolean RE_RegisterModels_GetDiskFile(const char* psModelFileName, void** ppvBuffer, qboolean* pqbAlreadyCached)
{
	char sModelName[MAX_QPATH];

	assert(CachedModels);

	Q_strncpyz(sModelName, psModelFileName, sizeof sModelName);
	Q_strlwr(sModelName);

	const CachedEndianedModelBinary_t& ModelBin = (*CachedModels)[sModelName];

	if (ModelBin.pModelDiskImage == nullptr)
	{
		// didn't have it cached, so try the disk...
		//

			// special case intercept first...
			//
		if (strcmp(sDEFAULT_GLA_NAME ".gla", psModelFileName) == 0)
		{
			// return fake params as though it was found on disk...
			//
			void* pvFakeGLAFile = Z_Malloc(sizeof FakeGLAFile, TAG_FILESYS, qfalse);
			memcpy(pvFakeGLAFile, &FakeGLAFile[0], sizeof FakeGLAFile);
			*ppvBuffer = pvFakeGLAFile;
			*pqbAlreadyCached = qfalse;	// faking it like this should mean that it works fine on the Mac as well
			return qtrue;
		}

		ri.FS_ReadFile(sModelName, ppvBuffer);
		*pqbAlreadyCached = qfalse;
		const qboolean bSuccess = !!*ppvBuffer ? qtrue : qfalse;

		if (bSuccess)
		{
			ri.Printf(PRINT_DEVELOPER, "RE_RegisterModels_GetDiskFile(): Disk-loading \"%s\"\n", psModelFileName);
		}

		return bSuccess;
	}
	*ppvBuffer = ModelBin.pModelDiskImage;
	*pqbAlreadyCached = qtrue;
	return qtrue;
}

// if return == true, no further action needed by the caller...
//
// don't use ri.xxx functions in case running on dedicated
//
void* RE_RegisterModels_Malloc(const int iSize, void* pvDiskBufferIfJustLoaded, const char* psModelFileName, qboolean* pqbAlreadyFound, const memtag_t eTag)
{
	char sModelName[MAX_QPATH];

	assert(CachedModels);

	Q_strncpyz(sModelName, psModelFileName, sizeof sModelName);
	Q_strlwr(sModelName);

	CachedEndianedModelBinary_t& ModelBin = (*CachedModels)[sModelName];

	if (ModelBin.pModelDiskImage == nullptr)
	{
		// ... then this entry has only just been created, ie we need to load it fully...
		//
		// new, instead of doing a Z_Malloc and assigning that we just morph the disk buffer alloc
		//	then don't thrown it away on return - cuts down on mem overhead
		//
		// ... groan, but not if doing a limb hierarchy creation (some VV stuff?), in which case it's NULL
		//
		if (pvDiskBufferIfJustLoaded)
		{
			Z_MorphMallocTag(pvDiskBufferIfJustLoaded, eTag);
		}
		else
		{
			pvDiskBufferIfJustLoaded = Z_Malloc(iSize, eTag, qfalse);
		}

		ModelBin.pModelDiskImage = pvDiskBufferIfJustLoaded;
		ModelBin.iAllocSize = iSize;

		int iCheckSum = 0;
		if (ri.FS_FileIsInPAK(sModelName, &iCheckSum) == 1)
		{
			ModelBin.iPAKFileCheckSum = iCheckSum;	// else ModelBin's constructor will leave it as -1
		}

		*pqbAlreadyFound = qfalse;
	}
	else
	{
		// if we already had this model entry, then re-register all the shaders it wanted...
		//
		const int iEntries = ModelBin.ShaderRegisterData.size();
		for (int i = 0; i < iEntries; i++)
		{
			const int iShaderNameOffset = ModelBin.ShaderRegisterData[i].first;
			const int iShaderPokeOffset = ModelBin.ShaderRegisterData[i].second;

			const char* psShaderName = &static_cast<char*>(ModelBin.pModelDiskImage)[iShaderNameOffset];
			const auto piShaderPokePtr = (int*)&static_cast<char*>(ModelBin.pModelDiskImage)[iShaderPokeOffset];

			const shader_t* sh = R_FindShader(psShaderName, lightmapsNone, stylesDefault, qtrue);

			if (sh->defaultShader)
			{
				*piShaderPokePtr = 0;
			}
			else {
				*piShaderPokePtr = sh->index;
			}
		}
		*pqbAlreadyFound = qtrue;	// tell caller not to re-Endian or re-Shader this binary
	}

	ModelBin.iLastLevelUsedOn = RE_RegisterMedia_GetLevel();

	return ModelBin.pModelDiskImage;
}

// Unfortunately the dedicated server also hates shader loading. So we need an alternate of this func.
//
static void* RE_RegisterServerModels_Malloc(const int iSize, void* pvDiskBufferIfJustLoaded, const char* psModelFileName, qboolean* pqbAlreadyFound, const memtag_t eTag)
{
	char sModelName[MAX_QPATH];

	assert(CachedModels);

	Q_strncpyz(sModelName, psModelFileName, sizeof sModelName);
	Q_strlwr(sModelName);

	CachedEndianedModelBinary_t& ModelBin = (*CachedModels)[sModelName];

	if (ModelBin.pModelDiskImage == nullptr)
	{
		// new, instead of doing a Z_Malloc and assigning that we just morph the disk buffer alloc
		//	then don't thrown it away on return - cuts down on mem overhead
		//
		// ... groan, but not if doing a limb hierarchy creation (some VV stuff?), in which case it's NULL
		//
		if (pvDiskBufferIfJustLoaded)
		{
			Z_MorphMallocTag(pvDiskBufferIfJustLoaded, eTag);
		}
		else
		{
			pvDiskBufferIfJustLoaded = Z_Malloc(iSize, eTag, qfalse);
		}

		ModelBin.pModelDiskImage = pvDiskBufferIfJustLoaded;
		ModelBin.iAllocSize = iSize;

		int iCheckSum = 0;
		if (ri.FS_FileIsInPAK(sModelName, &iCheckSum) == 1)
		{
			ModelBin.iPAKFileCheckSum = iCheckSum;	// else ModelBin's constructor will leave it as -1
		}

		*pqbAlreadyFound = qfalse;
	}
	else
	{
		// if we already had this model entry, then re-register all the shaders it wanted...
		//
		/*
		int iEntries = ModelBin.ShaderRegisterData.size();
		for (int i=0; i<iEntries; i++)
		{
			int iShaderNameOffset	= ModelBin.ShaderRegisterData[i].first;
			int iShaderPokeOffset	= ModelBin.ShaderRegisterData[i].second;

			char *psShaderName		=		  &((char*)ModelBin.pModelDiskImage)[iShaderNameOffset];
			int  *piShaderPokePtr	= (int *) &((char*)ModelBin.pModelDiskImage)[iShaderPokeOffset];

			shader_t *sh = R_FindShader( psShaderName, lightmapsNone, stylesDefault, qtrue );

			if ( sh->defaultShader )
			{
				*piShaderPokePtr = 0;
			} else {
				*piShaderPokePtr = sh->index;
			}
		}
		*/
		//No. Bad.
		*pqbAlreadyFound = qtrue;	// tell caller not to re-Endian or re-Shader this binary
	}

	ModelBin.iLastLevelUsedOn = RE_RegisterMedia_GetLevel();

	return ModelBin.pModelDiskImage;
}

// dump any models not being used by this level if we're running low on memory...
//
static int GetModelDataAllocSize(void)
{
	return	Z_MemSize(TAG_MODEL_MD3) +
		Z_MemSize(TAG_MODEL_GLM) +
		Z_MemSize(TAG_MODEL_GLA);
}
extern cvar_t* r_modelpoolmegs;
//
// return qtrue if at least one cached model was freed (which tells z_malloc()-fail recoveryt code to try again)
//
extern qboolean gbInsideRegisterModel;
qboolean RE_RegisterModels_LevelLoadEnd(const qboolean bDeleteEverythingNotUsedThisLevel)
{
	qboolean bAtLeastoneModelFreed = qfalse;

	assert(CachedModels);

	ri.Printf(PRINT_DEVELOPER, S_COLOR_RED "RE_RegisterModels_LevelLoadEnd():\n");

	if (gbInsideRegisterModel)
	{
		ri.Printf(PRINT_DEVELOPER, "(Inside RE_RegisterModel (z_malloc recovery?), exiting...\n");
	}
	else
	{
		int iLoadedModelBytes = GetModelDataAllocSize();
		const int iMaxModelBytes = r_modelpoolmegs->integer * 1024 * 1024;

		for (auto itModel = CachedModels->begin(); itModel != CachedModels->end() && (bDeleteEverythingNotUsedThisLevel || iLoadedModelBytes > iMaxModelBytes); )
		{
			const CachedEndianedModelBinary_t& CachedModel = (*itModel).second;

			qboolean b_delete_this;

			if (bDeleteEverythingNotUsedThisLevel)
			{
				b_delete_this = CachedModel.iLastLevelUsedOn != RE_RegisterMedia_GetLevel() ? qtrue : qfalse;
			}
			else
			{
				b_delete_this = CachedModel.iLastLevelUsedOn < RE_RegisterMedia_GetLevel() ? qtrue : qfalse;
			}

			// if it wasn't used on this level, dump it...
			//
			if (b_delete_this)
			{
				const char* psModelName = (*itModel).first.c_str();
				ri.Printf(PRINT_DEVELOPER, S_COLOR_RED "Dumping \"%s\"", psModelName);

#ifdef _DEBUG
				ri.Printf(PRINT_DEVELOPER, S_COLOR_RED ", used on lvl %d\n", CachedModel.iLastLevelUsedOn);
#endif

				if (CachedModel.pModelDiskImage) {
					Z_Free(CachedModel.pModelDiskImage);
					//CachedModel.pModelDiskImage = NULL;	// REM for reference, erase() call below negates the need for it.
					bAtLeastoneModelFreed = qtrue;
				}
				CachedModels->erase(itModel++);

				iLoadedModelBytes = GetModelDataAllocSize();
			}
			else
			{
				++itModel;
			}
		}
	}

	ri.Printf(PRINT_DEVELOPER, S_COLOR_RED "RE_RegisterModels_LevelLoadEnd(): Ok\n");

	return bAtLeastoneModelFreed;
}

// scan through all loaded models and see if their PAK checksums are still valid with the current pure PAK lists,
//	dump any that aren't (so people can't cheat by using models with huge spikes that show through walls etc)
//
// (avoid using ri.xxxx stuff here in case running on dedicated)
//
static void RE_RegisterModels_DumpNonPure(void)
{
	ri.Printf(PRINT_DEVELOPER, "RE_RegisterModels_DumpNonPure():\n");

	if (!CachedModels)
	{
		return;
	}

	for (auto itModel = CachedModels->begin(); itModel != CachedModels->end(); /* empty */)
	{
		qboolean bEraseOccured = qfalse;

		const char* psModelName = (*itModel).first.c_str();
		const CachedEndianedModelBinary_t& CachedModel = (*itModel).second;

		int iCheckSum = -1;
		const int iInPak = ri.FS_FileIsInPAK(psModelName, &iCheckSum);

		if (iInPak == -1 || iCheckSum != CachedModel.iPAKFileCheckSum)
		{
			if (Q_stricmp(sDEFAULT_GLA_NAME ".gla", psModelName))	// don't dump "*default.gla", that's program internal anyway
			{
				// either this is not from a PAK, or it's from a non-pure one, so ditch it...
				//
				ri.Printf(PRINT_DEVELOPER, "Dumping none pure model \"%s\"", psModelName);

				if (CachedModel.pModelDiskImage) {
					Z_Free(CachedModel.pModelDiskImage);
					//CachedModel.pModelDiskImage = NULL;	// REM for reference, erase() call below negates the need for it.
				}
				CachedModels->erase(itModel++);
				bEraseOccured = qtrue;
			}
		}

		if (!bEraseOccured)
		{
			++itModel;
		}
	}

	ri.Printf(PRINT_DEVELOPER, "RE_RegisterModels_DumpNonPure(): Ok\n");
}

void RE_RegisterModels_Info_f(void)
{
	int iTotalBytes = 0;
	if (!CachedModels) {
		ri.Printf(PRINT_ALL, "%d bytes total (%.2fMB)\n", iTotalBytes, static_cast<float>(iTotalBytes) / 1024.0f / 1024.0f);
		return;
	}

	const int iModels = CachedModels->size();
	int iModel = 0;

	for (auto itModel = CachedModels->begin(); itModel != CachedModels->end(); ++itModel, iModel++)
	{
		const CachedEndianedModelBinary_t& CachedModel = (*itModel).second;

		ri.Printf(PRINT_ALL, "%d/%d: \"%s\" (%d bytes)", iModel, iModels, (*itModel).first.c_str(), CachedModel.iAllocSize);

#ifdef _DEBUG
		ri.Printf(PRINT_ALL, ", lvl %d\n", CachedModel.iLastLevelUsedOn);
#endif

		iTotalBytes += CachedModel.iAllocSize;
	}
	ri.Printf(PRINT_ALL, "%d bytes total (%.2fMB)\n", iTotalBytes, static_cast<float>(iTotalBytes) / 1024.0f / 1024.0f);
}

// (don't use ri.xxx functions since the renderer may not be running here)...
//
static void RE_RegisterModels_DeleteAll(void)
{
	if (!CachedModels) {
		return;	//argh!
	}

	for (auto itModel = CachedModels->begin(); itModel != CachedModels->end(); )
	{
		const CachedEndianedModelBinary_t& CachedModel = (*itModel).second;

		if (CachedModel.pModelDiskImage) {
			Z_Free(CachedModel.pModelDiskImage);
		}

		CachedModels->erase(itModel++);
	}
}

// do not use ri.xxx functions in here, the renderer may not be running (ie. if on a dedicated server)...
//
static int giRegisterMedia_CurrentLevel = 0;
void RE_RegisterMedia_LevelLoadBegin(const char* psMapName, const ForceReload_e eForceReload)
{
	R_SyncRenderThread();	// r_smp: frees images and models the back end may use
	// this map's JPGs/PNGs decoded ahead on the job workers from the start of the load (the game's entities load many)
	R_ImagePrefetch_Begin(psMapName, "gl_mp", qtrue);
	// for development purposes we may want to ditch certain media just before loading a map...
	//
	const bool bDeleteModels = eForceReload == eForceReload_MODELS || eForceReload == eForceReload_ALL;
	//	bool bDeleteBSP		= eForceReload == eForceReload_BSP    || eForceReload == eForceReload_ALL;

	if (bDeleteModels)
	{
		RE_RegisterModels_DeleteAll();
	}
	else
	{
		if (ri.Cvar_VariableIntegerValue("sv_pure"))
		{
			RE_RegisterModels_DumpNonPure();
		}
	}

	tr.numBSPModels = 0;

	// not used in MP codebase...
	//
	//	if (bDeleteBSP)
	//	{
	//		CM_DeleteCachedMap();
	R_Images_DeleteLightMaps();	// always do this now, makes no real load time difference, and lets designers work ok
	//	}

		// at some stage I'll probably want to put some special logic here, like not incrementing the level number
		//	when going into a map like "brig" or something, so returning to the previous level doesn't require an
		//	asset reload etc, but for now...
		//
		// only bump level number if we're not on the same level.
		//	Note that this will hide uncached models, which is perhaps a bad thing?...
		//
	static char sPrevMapName[MAX_QPATH] = { 0 };
	if (Q_stricmp(psMapName, sPrevMapName))
	{
		Q_strncpyz(sPrevMapName, psMapName, sizeof sPrevMapName);
		giRegisterMedia_CurrentLevel++;
	}
}

int RE_RegisterMedia_GetLevel(void)
{
	return giRegisterMedia_CurrentLevel;
}

// this is now only called by the client, so should be ok to dump media...
//
void RE_RegisterMedia_LevelLoadEnd(void)
{
	R_SyncRenderThread();	// r_smp: frees images and models the back end may use
	RE_RegisterModels_LevelLoadEnd(qfalse);

	RE_RegisterImages_LevelLoadEnd();
	ri.SND_RegisterAudio_LevelLoadEnd(qfalse);
	//	RE_InitDissolve();
	ri.S_RestartMusic();
}

/*
** R_GetModelByHandle
*/
model_t* R_GetModelByHandle(const qhandle_t index) {
	// out of range gets the defualt model
	if (index < 1 || index >= tr.numModels) {
		return tr.models[0];
	}

	model_t* mod = tr.models[index];

	return mod;
}

//===============================================================================

/*
** R_AllocModel
*/
model_t* R_AllocModel(void) {
	if (tr.numModels == MAX_MOD_KNOWN) {
		return nullptr;
	}

	const auto mod = static_cast<model_s*>(Hunk_Alloc(sizeof * tr.models[tr.numModels], h_low));
	mod->index = tr.numModels;
	tr.models[tr.numModels] = mod;
	tr.numModels++;

	return mod;
}

/*
Ghoul2 Insert Start
*/

/*
================
return a hash value for the filename
================
*/
static long generateHashValue(const char* fname, const int size) {
	long hash = 0;
	int i = 0;
	while (fname[i] != '\0') {
		char letter = tolower(static_cast<unsigned char>(fname[i]));
		if (letter == '.') break;				// don't include extension
		if (letter == '\\') letter = '/';		// damn path names
		hash += static_cast<long>(letter) * (i + 119);
		i++;
	}
	hash &= size - 1;
	return hash;
}

void RE_InsertModelIntoHash(const char* name, const model_t* mod)
{
	const int hash = generateHashValue(name, FILE_HASH_SIZE);

	// insert this file into the hash table so we can look it up faster later
	const auto mh = static_cast<modelHash_t*>(Hunk_Alloc(sizeof(modelHash_t), h_low));

	mh->next = mhHashTable[hash];
	mh->handle = mod->index;
	strcpy(mh->name, name);
	mhHashTable[hash] = mh;
	tr_modelHashGeneration++;
}
/*
Ghoul2 Insert End
*/

//rww - Please forgive me for all of the below. Feel free to destroy it and replace it with something better.
//You obviously can't touch anything relating to shaders or ri. functions here in case a dedicated
//server is running, which is the entire point of having these seperate functions. If anything major
//is changed in the non-server-only versions of these functions it would be wise to incorporate it
//here as well.

/*
=================
ServerLoadMDXA - load a Ghoul 2 animation file
=================
*/
static qboolean ServerLoadMDXA(model_t* mod, void* buffer, const char* mod_name, qboolean& bAlreadyCached)
{
	mdxaHeader_t* pinmodel = nullptr, * mdxa = nullptr;
	int					version = 0;
	int					size = 0;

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
		return qfalse;
	}

	mod->type = MOD_MDXA;
	mod->dataSize += size;

	qboolean bAlreadyFound = qfalse;
	mdxa = mod->mdxa = static_cast<mdxaHeader_t*>(RE_RegisterServerModels_Malloc(size, buffer, mod_name, &bAlreadyFound, TAG_MODEL_GLA));

	if (bAlreadyCached != bAlreadyFound)
	{
		Com_Printf(S_COLOR_YELLOW "ServerLoadMDXA: cache flag mismatch for %s (caller:%d cache:%d)\n", mod_name, bAlreadyCached, bAlreadyFound);
	}

	if (!bAlreadyFound)
	{
		bAlreadyCached = qtrue;
		assert(mdxa == buffer);

		LL(mdxa->ident);
		LL(mdxa->version);
		LL(mdxa->numFrames);
		LL(mdxa->ofsFrames);
		LL(mdxa->numBones);
		LL(mdxa->ofsCompBonePool);
		LL(mdxa->ofsSkel);
		LL(mdxa->ofsEnd);
	}

	if (mdxa->numFrames < 1)
	{
		return qfalse;
	}

	if (bAlreadyFound)
	{
		return qtrue;	// All done, stop here, do not LittleLong() etc. Do not pass go...
	}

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
	return qtrue;
}

/*
=================
MD->SJE parity (2026-10-13): MovieDuels' choice of the animation set (GLA) a mesh loads (its R_MD_ChooseAnimGLA, the
Classic style only: SJE has no Master style), shared by R_LoadMDXM (tr_ghoul2.cpp) and the server mesh loader:
 - a mesh whose GLA is outside the humanoid family (sjeHumanoidPrefixes) loads that GLA, as before;
 - a humanoid-family mesh loads the GLA its model.glm names when that folder has an animation.cfg (_humanoid_yoda,
   protocol, wampa...). Else, or when that GLA is missing (an MD model on _humanoid_md, _humanoid_kotor... that SJE does not
   ship), it uses the master models/players/_humanoid GLA - unless the mesh's bone count does not fit the master skeleton
   (MD's sbd 43, jabba 71...): then its own GLA, which may fail as before.
 - a mesh with more bones than its own GLA is refused (its bone references would read past the GLA's bone cache).
The cached glm buffer keeps the GLA actually loaded in mdxm->animName (G2API_GetGLAName: the game and cgame pick the
animation.cfg from it), so the glm's own name is remembered here. bg mirrors this rule (bg_skeleton.c
BG_GLAFallsBackToMaster), so server, client and the character menu agree.
=================
*/
#define SJE_MASTER_HUMANOID_GLA		"models/players/_humanoid/_humanoid"
#define SJE_MAX_MESH_ANIMNAMES		2048

static const char* const sjeHumanoidPrefixes[] =
{
	"models/players/_humanoid",
	"models/players/JK2anims",
	"models/players/_humanoid_ani",
	"models/players/_humanoid_bdroid",
	"models/players/_humanoid_ben",
	"models/players/_humanoid_cal",
	"models/players/_humanoid_clo",
	"models/players/_humanoid_deka",
	"models/players/_humanoid_df2",
	"models/players/_humanoid_dooku",
	"models/players/_humanoid_galen",
	"models/players/_humanoid_gon",
	"models/players/_humanoid_grievous",
	"models/players/_humanoid_jabba",
	"models/players/_humanoid_jango",
	"models/players/_humanoid_kotor",
	"models/players/_humanoid_luke",
	"models/players/_humanoid_mace",
	"models/players/_humanoid_maul",
	"models/players/_humanoid_md",
	"models/players/_humanoid_melee",
	"models/players/_humanoid_obi",
	"models/players/_humanoid_obi3",
	"models/players/_humanoid_pal",
	"models/players/_humanoid_reb",
	"models/players/_humanoid_ren",
	"models/players/_humanoid_rey",
	"models/players/_humanoid_sbd",
	"models/players/_humanoid_vader",
	"models/players/_humanoid_yoda",
	"models/players/darktrooper_tv",
	"models/players/hazardtrooper/hazardtrooper",
	"models/players/rockettrooper/rockettrooper",
	"models/players/protocol/protocol",
	"models/players/assassin_droid/model",
	"models/players/saber_droid/model",
	"models/players/wampa/wampa"
};

static qboolean R_SJE_IsHumanoidPath(const char* animName)
{
	if (!animName || !animName[0])
	{
		return qfalse;
	}
	for (int i = 0; i < (int)ARRAY_LEN(sjeHumanoidPrefixes); i++)
	{
		if (!Q_stricmpn(animName, sjeHumanoidPrefixes[i], (int)strlen(sjeHumanoidPrefixes[i])))
		{
			return qtrue;
		}
	}
	return qfalse;
}

typedef struct sjeMeshAnimName_s
{
	char mesh[MAX_QPATH];
	char animName[MAX_QPATH];
} sjeMeshAnimName_t;

static sjeMeshAnimName_t sjeMeshAnimNames[SJE_MAX_MESH_ANIMNAMES];
static int sjeNumMeshAnimNames = 0;

// The GLA the glm file names. fresh: the header was just read from the file (not a cached, possibly rewritten copy).
static const char* R_SJE_MeshOwnAnimName(const char* meshName, const char* headerAnimName, const qboolean fresh)
{
	for (int i = 0; i < sjeNumMeshAnimNames; i++)
	{
		if (!Q_stricmp(sjeMeshAnimNames[i].mesh, meshName))
		{
			if (fresh)
			{
				Q_strncpyz(sjeMeshAnimNames[i].animName, headerAnimName, sizeof sjeMeshAnimNames[i].animName);
			}
			return sjeMeshAnimNames[i].animName;
		}
	}
	if (sjeNumMeshAnimNames < SJE_MAX_MESH_ANIMNAMES)
	{
		sjeMeshAnimName_t* entry = &sjeMeshAnimNames[sjeNumMeshAnimNames++];
		Q_strncpyz(entry->mesh, meshName, sizeof entry->mesh);
		Q_strncpyz(entry->animName, headerAnimName, sizeof entry->animName);
		return entry->animName;
	}
	return headerAnimName;
}

// does the GLA's folder have an animation.cfg (pk3s included)?
static qboolean R_SJE_GLAFolderHasAnimCfg(const char* gla)
{
	char path[MAX_QPATH];

	Q_strncpyz(path, gla, sizeof path);
	char* slash = strrchr(path, '/');
	if (!slash || (size_t)(slash - path) + sizeof "/animation.cfg" > sizeof path)
	{
		return qfalse;
	}
	Q_strncpyz(slash, "/animation.cfg", (int)(sizeof path - (size_t)(slash - path)));
	return ri.FS_ReadFile(path, NULL) > 0 ? qtrue : qfalse;
}

static qhandle_t R_SJE_RegisterGLA(const char* gla, const qboolean server)
{
	return server ? RE_RegisterServerModel(va("%s.gla", gla)) : RE_RegisterModel(va("%s.gla", gla));
}

// the bone count of a registered GLA, 0 when it is not one
static int R_SJE_GLABoneCount(const qhandle_t handle)
{
	const model_t* gla = R_GetModelByHandle(handle);
	return gla && gla->type == MOD_MDXA && gla->mdxa ? gla->mdxa->numBones : 0;
}

qhandle_t R_SJE_ChooseAnimGLA(const char* meshName, const mdxmHeader_t* mdxm, const qboolean fresh, const qboolean server,
	char* usedName, const int usedNameSize)
{
	const char* ownName = R_SJE_MeshOwnAnimName(meshName, mdxm->animName, fresh);
	qhandle_t animIndex = 0;

	Q_strncpyz(usedName, ownName, usedNameSize);

	if (R_SJE_IsHumanoidPath(ownName))
	{
		// the model's dedicated humanoid set (models/players/_humanoid_yoda/...), when its folder has the animation.cfg
		if (Q_stricmpn(ownName, "models/players/_humanoid/", (int)strlen("models/players/_humanoid/")) &&
			R_SJE_GLAFolderHasAnimCfg(ownName))
		{
			animIndex = R_SJE_RegisterGLA(ownName, server);
		}

		if (!animIndex)
		{
			animIndex = R_SJE_RegisterGLA(SJE_MASTER_HUMANOID_GLA, server);
			if (!animIndex)
			{
				return 0;
			}

			// A mesh with another bone count than the master skeleton (MD's super battle droid 43, jabba 71...) was built
			// for its own skeleton: on the master its bones would be wrong. Keep its own GLA (old 72-bone models are
			// remapped by the caller).
			const int masterBones = R_SJE_GLABoneCount(animIndex);
			if (mdxm->numBones != 72 && masterBones && mdxm->numBones != masterBones)
			{
				animIndex = R_SJE_RegisterGLA(ownName, server);
			}
			else
			{
				Q_strncpyz(usedName, SJE_MASTER_HUMANOID_GLA, usedNameSize);
				return animIndex;
			}
		}
	}
	else
	{
		// non-humanoid or custom skeleton: the model's own GLA, as before
		animIndex = R_SJE_RegisterGLA(ownName, server);
	}

	// the own GLA: refuse a mesh that has more bones than it (not the old 72-bone humanoid models, remapped by the caller)
	const int glaBones = animIndex ? R_SJE_GLABoneCount(animIndex) : 0;
	if (glaBones && mdxm->numBones != 72 && mdxm->numBones > glaBones)
	{
		Com_Printf(S_COLOR_YELLOW "WARNING: %s has %d bones, more than its animation file %s (%d), not loaded\n", meshName,
			mdxm->numBones, ownName, glaBones);
		return 0;
	}
	return animIndex;
}

/*
=================
ServerLoadMDXM - load a Ghoul 2 Mesh file
=================
*/
extern int OldToNewRemapTable[72];

static qboolean ServerLoadMDXM(model_t* mod, void* buffer, const char* mod_name, qboolean& bAlreadyCached)
{
	int					i = 0, j = 0;
	mdxmHeader_t* pinmodel = nullptr, * mdxm = nullptr;
	mdxmLOD_t* lod = nullptr;
	mdxmSurface_t* surf = nullptr;
	int					version = 0;
	int					size = 0;
	//shader_t			*sh;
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

	if (version != MDXM_VERSION) {
		return qfalse;
	}

	mod->type = MOD_MDXM;
	mod->dataSize += size;

	qboolean bAlreadyFound = qfalse;
	mdxm = mod->mdxm = static_cast<mdxmHeader_t*>(RE_RegisterServerModels_Malloc(size, buffer, mod_name, &bAlreadyFound, TAG_MODEL_GLM));

	if (bAlreadyCached != bAlreadyFound)
	{
		Com_Printf(S_COLOR_YELLOW "ServerLoadMDXM: cache flag mismatch for %s (caller:%d cache:%d)\n", mod_name, bAlreadyCached, bAlreadyFound);
	}

	if (!bAlreadyFound)
	{
		bAlreadyCached = qtrue;
		assert(mdxm == buffer);

		LL(mdxm->ident);
		LL(mdxm->version);
		LL(mdxm->numBones);
		LL(mdxm->numLODs);
		LL(mdxm->ofsLODs);
		LL(mdxm->numSurfaces);
		LL(mdxm->ofsSurfHierarchy);
		LL(mdxm->ofsEnd);
	}

	// first up, go load in the animation file we need that has the skeletal animation info for this model
	// MD->SJE parity (2026-10-13): the GLA the glm names, or the master one (R_SJE_ChooseAnimGLA); the glm keeps the name
	// of the GLA actually loaded, as in R_LoadMDXM
	char animNameToUse[MAX_QPATH];
	mdxm->animIndex = R_SJE_ChooseAnimGLA(mod_name, mdxm, (qboolean)!bAlreadyFound, qtrue, animNameToUse, sizeof animNameToUse);
	if (!mdxm->animIndex)
	{
		return qfalse;
	}
	Q_strncpyz(mdxm->animName, animNameToUse, sizeof mdxm->animName);

	mod->numLods = mdxm->numLODs - 1;	//copy this up to the model for ease of use - it wil get inced after this.

	if (bAlreadyFound)
	{
		return qtrue;	// All done. Stop, go no further, do not LittleLong(), do not pass Go...
	}

	bool isAnOldModelFile = false;
	if (mdxm->numBones == 72 && strstr(mdxm->animName, "_humanoid"))
	{
		isAnOldModelFile = true;
	}

	surfInfo = reinterpret_cast<mdxmSurfHierarchy_t*>(reinterpret_cast<byte*>(mdxm) + mdxm->ofsSurfHierarchy);
#ifdef Q3_BIG_ENDIAN
	surfIndexes = (mdxmHierarchyOffsets_t*)((byte*)mdxm + sizeof(mdxmHeader_t));
#endif
	for (i = 0; i < mdxm->numSurfaces; i++)
	{
		LL(surfInfo->numChildren);
		LL(surfInfo->parentIndex);

		// do all the children indexs
		for (int j = 0; j < surfInfo->numChildren; j++)
		{
			LL(surfInfo->childIndexes[j]);
		}

		// We will not be using shaders on the server.
		//sh = 0;
		// insert it in the surface list

		surfInfo->shaderIndex = 0;

		RE_RegisterModels_StoreShaderRequest(mod_name, &surfInfo->shader[0], &surfInfo->shaderIndex);

#ifdef Q3_BIG_ENDIAN
		// swap the surface offset
		LL(surfIndexes->offsets[i]);
		assert(surfInfo == (mdxmSurfHierarchy_t*)((byte*)surfIndexes + surfIndexes->offsets[i]));
#endif

		// find the next surface
		surfInfo = reinterpret_cast<mdxmSurfHierarchy_t*>(reinterpret_cast<byte*>(surfInfo) + reinterpret_cast<intptr_t>(&static_cast<mdxmSurfHierarchy_t*>(nullptr)->childIndexes[surfInfo->numChildren]));
	}

	// swap all the LOD's	(we need to do the middle part of this even for intel, because of shader reg and err-check)
	lod = reinterpret_cast<mdxmLOD_t*>(reinterpret_cast<byte*>(mdxm) + mdxm->ofsLODs);
	for (int l = 0; l < mdxm->numLODs; l++)
	{
		int	triCount = 0;

		LL(lod->ofsEnd);
		// swap all the surfaces
		surf = reinterpret_cast<mdxmSurface_t*>(reinterpret_cast<byte*>(lod) + sizeof(mdxmLOD_t) + (mdxm->numSurfaces * sizeof(mdxmLODSurfOffset_t)));
		for (i = 0; i < mdxm->numSurfaces; i++)
		{
			LL(surf->thisSurfaceIndex);
			LL(surf->ofsHeader);
			LL(surf->numVerts);
			LL(surf->ofsVerts);
			LL(surf->numTriangles);
			LL(surf->ofsTriangles);
			LL(surf->numBoneReferences);
			LL(surf->ofsBoneReferences);
			LL(surf->ofsEnd);

			triCount += surf->numTriangles;

			if (surf->numVerts > SHADER_MAX_VERTEXES) {
				return qfalse;
			}
			if (surf->numTriangles * 3 > SHADER_MAX_INDEXES) {
				return qfalse;
			}

			// change to surface identifier
			surf->ident = SF_MDX;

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

/*
====================
RE_RegisterServerModel

Same as RE_RegisterModel, except used by the server to handle ghoul2 instance models.
====================
*/
qhandle_t RE_RegisterServerModel(const char* name) {
	model_t* mod = nullptr;
	unsigned* buf = nullptr;
	int			lod = 0;
	qboolean	loaded;
	/*
	Ghoul2 Insert End
	*/

	if (!r_noServerGhoul2)
	{ //keep it from choking when it gets to these checks in the g2 code. Registering all r_ cvars for the server would be a Bad Thing though.
		r_noServerGhoul2 = ri.Cvar_Get("r_noserverghoul2", "0", 0, "");
	}

	if (!name || !name[0]) {
		return 0;
	}

	if (strlen(name) >= MAX_QPATH) {
		return 0;
	}

	const int hash = generateHashValue(name, FILE_HASH_SIZE);

	//
	// see if the model is already loaded
	//
	for (const modelHash_t* mh = mhHashTable[hash]; mh; mh = mh->next) {
		if (Q_stricmp(mh->name, name) == 0) {
			return mh->handle;
		}
	}

	if ((mod = R_AllocModel()) == nullptr) {
		return 0;
	}

	// only set the name after the model has been successfully loaded
	Q_strncpyz(mod->name, name, sizeof mod->name);

	// make sure the render thread is stopped
	R_IssuePendingRenderCommands();

	int iLODStart = 0;
	if (strstr(name, ".md3")) {
		iLODStart = MD3_MAX_LODS - 1;	// this loads the md3s in reverse so they can be biased
	}
	mod->numLods = 0;

	//
	// load the files
	//
	int numLoaded = 0;

	for (lod = iLODStart; lod >= 0; lod--) {
		char filename[1024];

		strcpy(filename, name);

		if (lod != 0) {
			char namebuf[80];

			if (strrchr(filename, '.')) {
				*strrchr(filename, '.') = 0;
			}
			sprintf(namebuf, "_%d.md3", lod);
			strcat(filename, namebuf);
		}

		qboolean bAlreadyCached = qfalse;
		if (!RE_RegisterModels_GetDiskFile(filename, (void**)&buf, &bAlreadyCached))
		{
			continue;
		}

		//loadmodel = mod;	// this seems to be fairly pointless

		// important that from now on we pass 'filename' instead of 'name' to all model load functions,
		//	because 'filename' accounts for any LOD mangling etc so guarantees unique lookups for yet more
		//	internal caching...
		//
		int ident = *buf;
		if (!bAlreadyCached)
		{
			LL(ident);
		}

		switch (ident)
		{ //if you're trying to register anything else as a model type on the server, you are out of luck
		case MDXA_IDENT:
			loaded = ServerLoadMDXA(mod, buf, filename, bAlreadyCached);
			break;
		case MDXM_IDENT:
			loaded = ServerLoadMDXM(mod, buf, filename, bAlreadyCached);
			break;
		default:
			goto fail;
		}

		if (!bAlreadyCached) {	// important to check!!
			ri.FS_FreeFile(buf);
		}

		if (!loaded) {
			if (lod == 0) {
				goto fail;
			}
			break;
		}
		mod->numLods++;
		numLoaded++;
	}

	if (numLoaded) {
		// duplicate into higher lod spots that weren't
		// loaded, in case the user changes r_lodbias on the fly
		for (lod--; lod >= 0; lod--) {
			mod->numLods++;
			mod->md3[lod] = mod->md3[lod + 1];
		}

		/*
		Ghoul2 Insert Start
		*/

		RE_InsertModelIntoHash(name, mod);
		return mod->index;
		/*
		Ghoul2 Insert End
		*/
	}

fail:
	// we still keep the model_t around, so if the model name is asked for
	// again, we won't bother scanning the filesystem
	mod->type = MOD_BAD;
	RE_InsertModelIntoHash(name, mod);
	return 0;
}

/*
====================
RE_RegisterModel

Loads in a model for the given name

Zero will be returned if the model fails to load.
An entry will be retained for failed models as an
optimization to prevent disk rescanning if they are
asked for again.
====================
*/
static qhandle_t RE_RegisterModel_Actual(const char* name) {
	model_t* mod = nullptr;
	unsigned* buf = nullptr;
	int			lod = 0;
	qboolean	loaded;
	modelHash_t* mh = nullptr;
	/*
	Ghoul2 Insert End
	*/

	if (!name || !name[0]) {
		ri.Printf(PRINT_WARNING, "RE_RegisterModel: NULL name\n");
		return 0;
	}

	if (strlen(name) >= MAX_QPATH) {
		ri.Printf(PRINT_DEVELOPER, S_COLOR_RED "Model name exceeds MAX_QPATH\n");
		return 0;
	}

	/*
	Ghoul2 Insert Start
	*/
	//	if (!tr.registered) {
	//		ri.Printf( PRINT_ALL, S_COLOR_YELLOW  "RE_RegisterModel (%s) called before ready!\n",name );
	//		return 0;
	//	}
		//
		// search the currently loaded models
		//
	int hash = generateHashValue(name, FILE_HASH_SIZE);

	//
	// see if the model is already loaded
	//
	for (mh = mhHashTable[hash]; mh; mh = mh->next) {
		if (Q_stricmp(mh->name, name) == 0) {
			return mh->handle;
		}
	}

	if (name[0] == '#')
	{
		char		temp[MAX_QPATH];

		tr.numBSPModels++;
		RE_LoadWorldMap_Actual(va("maps/%s.bsp", name + 1), tr.bspModels[tr.numBSPModels - 1], tr.numBSPModels);
		Com_sprintf(temp, MAX_QPATH, "*%d-0", tr.numBSPModels);
		hash = generateHashValue(temp, FILE_HASH_SIZE);
		for (mh = mhHashTable[hash]; mh; mh = mh->next)
		{
			if (Q_stricmp(mh->name, temp) == 0)
			{
				return mh->handle;
			}
		}

		return 0;
	}

	if (name[0] == '*')
	{	// don't create a bad model for a bsp model
		if (Q_stricmp(name, "*default.gla"))
		{
			return 0;
		}
	}

	/*
	Ghoul2 Insert End
	*/

	// allocate a new model_t

	if ((mod = R_AllocModel()) == nullptr) {
		ri.Printf(PRINT_ALL, S_COLOR_YELLOW  "RE_RegisterModel: R_AllocModel() failed for '%s'\n", name);
		return 0;
	}

	// only set the name after the model has been successfully loaded
	Q_strncpyz(mod->name, name, sizeof mod->name);

	// make sure the render thread is stopped
	R_IssuePendingRenderCommands();

	int iLODStart = 0;
	if (strstr(name, ".md3")) {
		iLODStart = MD3_MAX_LODS - 1;	// this loads the md3s in reverse so they can be biased
	}
	mod->numLods = 0;

	//
	// load the files
	//
	int numLoaded = 0;

	for (lod = iLODStart; lod >= 0; lod--) {
		char filename[1024];

		strcpy(filename, name);

		if (lod != 0) {
			char namebuf[80];

			if (strrchr(filename, '.')) {
				*strrchr(filename, '.') = 0;
			}
			sprintf(namebuf, "_%d.md3", lod);
			strcat(filename, namebuf);
		}

		qboolean bAlreadyCached = qfalse;
		if (!RE_RegisterModels_GetDiskFile(filename, (void**)&buf, &bAlreadyCached))
		{
			continue;
		}

		//loadmodel = mod;	// this seems to be fairly pointless

		// important that from now on we pass 'filename' instead of 'name' to all model load functions,
		//	because 'filename' accounts for any LOD mangling etc so guarantees unique lookups for yet more
		//	internal caching...
		//
		int ident = *buf;
		if (!bAlreadyCached)
		{
			LL(ident);
		}

		switch (ident)
		{
			// if you add any new types of model load in this switch-case, tell me,
			//	or copy what I've done with the cache scheme (-ste).
			//
		case MDXA_IDENT:
			loaded = R_LoadMDXA(mod, buf, filename, bAlreadyCached);
			break;

		case MDXM_IDENT:
			loaded = R_LoadMDXM(mod, buf, filename, bAlreadyCached);
			break;

		case MD3_IDENT:
			loaded = R_LoadMD3(mod, lod, buf, filename, bAlreadyCached);
			break;

		default:
			ri.Printf(PRINT_ALL, S_COLOR_YELLOW"RE_RegisterModel: unknown fileid for %s\n", filename);
			goto fail;
		}

		if (!bAlreadyCached) {	// important to check!!
			ri.FS_FreeFile(buf);
		}

		if (!loaded) {
			if (lod == 0) {
				goto fail;
			}
			break;
		}
		mod->numLods++;
		numLoaded++;
		// if we have a valid model and are biased
		// so that we won't see any higher detail ones,
		// stop loading them
		if (lod <= r_lodbias->integer) {
			break;
		}
	}

	if (numLoaded) {
		// duplicate into higher lod spots that weren't
		// loaded, in case the user changes r_lodbias on the fly
		for (lod--; lod >= 0; lod--) {
			mod->numLods++;
			mod->md3[lod] = mod->md3[lod + 1];
		}

		RE_InsertModelIntoHash(name, mod);
		return mod->index;
		/*
		Ghoul2 Insert End
		*/
	}
#ifdef _DEBUG
	ri.Printf(PRINT_ALL, S_COLOR_YELLOW"RE_RegisterModel: couldn't load %s\n", name);
#endif

fail:
	// we still keep the model_t around, so if the model name is asked for
	// again, we won't bother scanning the filesystem
	mod->type = MOD_BAD;
	RE_InsertModelIntoHash(name, mod);
	return 0;
}

// wrapper function needed to avoid problems with mid-function returns so I can safely use this bool to tell the
//	z_malloc-fail recovery code whether it's safe to ditch any model caches...
//
qboolean gbInsideRegisterModel = qfalse;
qhandle_t RE_RegisterModel(const char* name)
{
	PROFILE_ZONE("Load: model register");
	const qboolean bWhatitwas = gbInsideRegisterModel;
	gbInsideRegisterModel = qtrue;	// !!!!!!!!!!!!!!

	const qhandle_t q = RE_RegisterModel_Actual(name);

	gbInsideRegisterModel = bWhatitwas;

	return q;
}

/*
=================
R_LoadMD3
=================
*/
static qboolean R_LoadMD3(model_t* mod, int lod, void* buffer, const char* name, qboolean& bAlreadyCached) {
	PROFILE_ZONE("Load: model .md3");
	int j = 0;
	md3Header_t* pinmodel = nullptr;
	md3Surface_t* surf = nullptr;
	int					version = 0;
	int					size = 0;

#ifdef Q3_BIG_ENDIAN
	md3Frame_t* frame;
	md3Triangle_t* tri;
	md3St_t* st;
	md3XyzNormal_t* xyz;
	md3Tag_t* tag;
#endif

	pinmodel = static_cast<md3Header_t*>(buffer);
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

	if (version != MD3_VERSION) {
		ri.Printf(PRINT_ALL, S_COLOR_YELLOW  "R_LoadMD3: %s has wrong version (%i should be %i)\n",
			name, version, MD3_VERSION);
		return qfalse;
	}

	mod->type = MOD_MESH;
	mod->dataSize += size;

	qboolean bAlreadyFound = qfalse;
	mod->md3[lod] = static_cast<md3Header_t*>(RE_RegisterModels_Malloc(size, buffer, name, &bAlreadyFound, TAG_MODEL_MD3));

	if (bAlreadyCached != bAlreadyFound)
	{
		Com_Printf(S_COLOR_YELLOW "R_LoadMD3: cache flag mismatch for %s (caller:%d cache:%d)\n", name, bAlreadyCached, bAlreadyFound);
	}

	if (!bAlreadyFound)
	{
		bAlreadyCached = qtrue;
		assert(mod->md3[lod] == buffer);

		LL(mod->md3[lod]->ident);
		LL(mod->md3[lod]->version);
		LL(mod->md3[lod]->numFrames);
		LL(mod->md3[lod]->numTags);
		LL(mod->md3[lod]->numSurfaces);
		LL(mod->md3[lod]->ofsFrames);
		LL(mod->md3[lod]->ofsTags);
		LL(mod->md3[lod]->ofsSurfaces);
		LL(mod->md3[lod]->ofsEnd);
	}

	if (mod->md3[lod]->numFrames < 1) {
		ri.Printf(PRINT_ALL, S_COLOR_YELLOW  "R_LoadMD3: %s has no frames\n", name);
		return qfalse;
	}

	if (bAlreadyFound)
	{
		return qtrue;	// All done. Stop, go no further, do not pass Go...
	}

#ifdef Q3_BIG_ENDIAN
	// swap all the frames
	frame = (md3Frame_t*)((byte*)mod->md3[lod] + mod->md3[lod]->ofsFrames);
	for (i = 0; i < mod->md3[lod]->numFrames; i++, frame++) {
		LF(frame->radius);
		for (j = 0; j < 3; j++) {
			LF(frame->bounds[0][j]);
			LF(frame->bounds[1][j]);
			LF(frame->localOrigin[j]);
		}
	}

	// swap all the tags
	tag = (md3Tag_t*)((byte*)mod->md3[lod] + mod->md3[lod]->ofsTags);
	for (i = 0; i < mod->md3[lod]->numTags * mod->md3[lod]->numFrames; i++, tag++) {
		for (j = 0; j < 3; j++) {
			LF(tag->origin[j]);
			LF(tag->axis[0][j]);
			LF(tag->axis[1][j]);
			LF(tag->axis[2][j]);
		}
	}
#endif

	// swap all the surfaces
	surf = (md3Surface_t*)((byte*)mod->md3[lod] + mod->md3[lod]->ofsSurfaces);
	for (int i = 0; i < mod->md3[lod]->numSurfaces; i++) {
		LL(surf->flags);
		LL(surf->numFrames);
		LL(surf->numShaders);
		LL(surf->numTriangles);
		LL(surf->ofsTriangles);
		LL(surf->numVerts);
		LL(surf->ofsShaders);
		LL(surf->ofsSt);
		LL(surf->ofsXyzNormals);
		LL(surf->ofsEnd);

		if (surf->numVerts >= SHADER_MAX_VERTEXES) {
			Com_Error(ERR_DROP, "R_LoadMD3: %s has more than %i verts on %s (%i)",
				name, SHADER_MAX_VERTEXES - 1, surf->name[0] ? surf->name : "a surface", surf->numVerts);
		}
		if (surf->numTriangles * 3 >= SHADER_MAX_INDEXES) {
			Com_Error(ERR_DROP, "R_LoadMD3: %s has more than %i triangles on %s (%i)",
				name, SHADER_MAX_INDEXES / 3 - 1, surf->name[0] ? surf->name : "a surface", surf->numTriangles);
		}

		// change to surface identifier
		surf->ident = SF_MD3;

		// lowercase the surface name so skin compares are faster
		Q_strlwr(surf->name);

		// strip off a trailing _1 or _2
		// this is a crutch for q3data being a mess
		j = strlen(surf->name);
		if (j > 2 && surf->name[j - 2] == '_') {
			surf->name[j - 2] = 0;
		}
		auto shader = (md3Shader_t*)((byte*)surf + surf->ofsShaders);
		for (j = 0; j < surf->numShaders; j++, shader++) {
			const shader_t* sh = R_FindShader(shader->name, lightmapsNone, stylesDefault, qtrue);
			if (sh->defaultShader) {
				shader->shaderIndex = 0;
			}
			else {
				shader->shaderIndex = sh->index;
			}
			RE_RegisterModels_StoreShaderRequest(name, &shader->name[0], &shader->shaderIndex);
		}

#ifdef Q3_BIG_ENDIAN
		// swap all the triangles
		tri = (md3Triangle_t*)((byte*)surf + surf->ofsTriangles);
		for (j = 0; j < surf->numTriangles; j++, tri++) {
			LL(tri->indexes[0]);
			LL(tri->indexes[1]);
			LL(tri->indexes[2]);
		}

		// swap all the ST
		st = (md3St_t*)((byte*)surf + surf->ofsSt);
		for (j = 0; j < surf->numVerts; j++, st++) {
			LF(st->st[0]);
			LF(st->st[1]);
		}

		// swap all the XyzNormals
		xyz = (md3XyzNormal_t*)((byte*)surf + surf->ofsXyzNormals);
		for (j = 0; j < surf->numVerts * surf->numFrames; j++, xyz++)
		{
			LS(xyz->xyz[0]);
			LS(xyz->xyz[1]);
			LS(xyz->xyz[2]);

			LS(xyz->normal);
		}
#endif

		// find the next surface
		surf = (md3Surface_t*)((byte*)surf + surf->ofsEnd);
	}

	return qtrue;
}

//=============================================================================
/*
** RE_BeginRegistration
*/
void RE_BeginRegistration(glconfig_t* glconfigOut) {
	PROFILE_ZONE("Load: renderer begin registration");
	RB_SliceMemoClear(); // SJE r_saberSliceFast 16: a new level may load other models where the old ones were
	R_Init();

	*glconfigOut = glConfig;

	R_IssuePendingRenderCommands();

	tr.viewCluster = -1;		// force markleafs to regenerate

	// rww - 9-13-01 [1-26-01-sof2]
	//R_ClearFlares();

	RE_ClearScene();

	tr.registered = qtrue;

	// NOTE: this sucks, for some reason the first stretch pic is never drawn
	// without this we'd see a white flash on a level load because the very
	// first time the level shot would not be drawn
//	RE_StretchPic(0, 0, 0, 0, 0, 0, 1, 1, 0);
}

//=============================================================================

void R_SVModelInit()
{
	R_ModelInit();
}

/*
===============
R_ModelInit
===============
*/
void R_ModelInit(void)
{
	if (!CachedModels)
	{
		CachedModels = new CachedModels_t;
	}

	// leave a space for NULL model
	tr.numModels = 0;
	memset(mhHashTable, 0, sizeof mhHashTable);
	tr_modelHashGeneration++;

	model_t* mod = R_AllocModel();
	mod->type = MOD_BAD;
}

extern void KillTheShaderHashTable();
void RE_HunkClearCrap(void)
{ //get your dirty sticky assets off me, you damn dirty hunk!
	KillTheShaderHashTable();
	tr.numModels = 0;
	memset(mhHashTable, 0, sizeof mhHashTable);
	tr_modelHashGeneration++;
	tr.numShaders = 0;
	tr.numSkins = 0;
}

static void R_ModelFree(void)
{
	if (CachedModels) {
		RE_RegisterModels_DeleteAll();
		delete CachedModels;
		CachedModels = nullptr;
	}
}

/*
================
R_Modellist_f
================
*/
void R_Modellist_f(void) {
	int total = 0;
	for (int i = 1; i < tr.numModels; i++) {
		model_t* mod = tr.models[i];
		int lods = 1;
		for (int j = 1; j < MD3_MAX_LODS; j++) {
			if (mod->md3[j] && mod->md3[j] != mod->md3[j - 1]) {
				lods++;
			}
		}
		ri.Printf(PRINT_ALL, "%8i : (%i) %s\n", mod->dataSize, lods, mod->name);
		total += mod->dataSize;
	}
	ri.Printf(PRINT_ALL, "%8i : Total models\n", total);

#if	0		// not working right with new hunk
	if (tr.world) {
		ri.Printf(PRINT_ALL, "\n%8i : %s\n", tr.world->dataSize, tr.world->name);
	}
#endif
}

//=============================================================================

/*
================
R_GetTag
================
*/
static md3Tag_t* R_GetTag(md3Header_t* mod, int frame, const char* tagName) {
	if (frame >= mod->numFrames) {
		// it is possible to have a bad frame while changing models, so don't error
		frame = mod->numFrames - 1;
	}

	md3Tag_t* tag = (md3Tag_t*)((byte*)mod + mod->ofsTags) + frame * mod->numTags;
	for (int i = 0; i < mod->numTags; i++, tag++) {
		if (strcmp(tag->name, tagName) == 0) {
			return tag;	// found it
		}
	}

	return nullptr;
}

/*
================
R_LerpTag
================
*/
int R_LerpTag(orientation_t* tag, const qhandle_t handle, const int startFrame, const int endFrame, const float frac, const char* tagName)
{
	const model_t* model = R_GetModelByHandle(handle);
	if (!model->md3[0]) {
		AxisClear(tag->axis);
		VectorClear(tag->origin);
		return qfalse;
	}

	const md3Tag_t* start = R_GetTag(model->md3[0], startFrame, tagName);
	const md3Tag_t* end = R_GetTag(model->md3[0], endFrame, tagName);
	if (!start || !end) {
		AxisClear(tag->axis);
		VectorClear(tag->origin);
		return qfalse;
	}

	const float frontLerp = frac;
	const float backLerp = 1.0f - frac;

	for (int i = 0; i < 3; i++) {
		tag->origin[i] = start->origin[i] * backLerp + end->origin[i] * frontLerp;
		tag->axis[0][i] = start->axis[0][i] * backLerp + end->axis[0][i] * frontLerp;
		tag->axis[1][i] = start->axis[1][i] * backLerp + end->axis[1][i] * frontLerp;
		tag->axis[2][i] = start->axis[2][i] * backLerp + end->axis[2][i] * frontLerp;
	}
	VectorNormalize(tag->axis[0]);
	VectorNormalize(tag->axis[1]);
	VectorNormalize(tag->axis[2]);
	return qtrue;
}

/*
====================
R_ModelBounds
====================
*/
void R_ModelBounds(const qhandle_t handle, vec3_t mins, vec3_t maxs) {
	const model_t* model = R_GetModelByHandle(handle);

	if (model->bmodel) {
		VectorCopy(model->bmodel->bounds[0], mins);
		VectorCopy(model->bmodel->bounds[1], maxs);
		return;
	}

	if (!model->md3[0]) {
		VectorClear(mins);
		VectorClear(maxs);
		return;
	}

	md3Header_t* header = model->md3[0];

	const md3Frame_t* frame = (md3Frame_t*)((byte*)header + header->ofsFrames);

	VectorCopy(frame->bounds[0], mins);
	VectorCopy(frame->bounds[1], maxs);
}