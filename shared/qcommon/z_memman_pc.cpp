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
// Created 2/3/03 by Brian Osman - split Zone code from common.cpp

#include "qcommon/q_shared.h"
#include "qcommon/qcommon.h"

#ifdef DEBUG_ZONE_ALLOCS
#include "qcommon/sstring.h"
int giZoneSnaphotNum = 0;
#define DEBUG_ZONE_ALLOC_OPTIONAL_LABEL_SIZE 256
typedef sstring<DEBUG_ZONE_ALLOC_OPTIONAL_LABEL_SIZE> sDebugString_t;
#endif

static void Z_Details_f();
extern int SND_FreeOldestSound();
#else
// Created 3/13/03 by Brian Osman (VV) - Split Zone/Hunk from common

#include "client/client.h" // hi i'm bad
#endif

// define a string table of all mem tags...
//
#ifdef TAGDEF	// itu?
#undef TAGDEF
#endif
#define TAGDEF(blah) #blah
#ifdef SP_GAME
static const char* psTagStrings[TAG_COUNT + 1] = // +1 because TAG_COUNT will itself become a string here. Oh well.
{
#else
const static char* psTagStrings[TAG_COUNT + 1] = // +1 because TAG_COUNT will itself become a string here. Oh well.
{
#endif
#include "qcommon/tags.h"
};
#ifndef SP_GAME
//
////////////////////////////////////////////////

static void Z_Details_f(void);
void CIN_CloseAllVideos();
extern int SND_FreeOldestSound();
#endif

// This handles zone memory allocation.
// It is a wrapper around malloc with a tag id and a magic number at the start

#define ZONE_MAGIC			0x21436587

// if you change ANYTHING in this structure, be sure to update the tables below using DEF_STATIC...
//
using zoneHeader_t = struct zoneHeader_s
{
	int iMagic;
	memtag_t eTag;
	int iSize;
	zoneHeader_s* pNext;
	zoneHeader_s* pPrev;

#ifdef SP_GAME
#ifdef DEBUG_ZONE_ALLOCS
	char				sSrcFileBaseName[MAX_QPATH];
	int					iSrcFileLineNum;
	char				sOptionalLabel[DEBUG_ZONE_ALLOC_OPTIONAL_LABEL_SIZE];
	int					iSnapshotNumber;
#endif
};

using zoneTail_t = struct
{
	int iMagic;
};

static inline zoneTail_t* ZoneTailFromHeader(zoneHeader_t* pHeader)
{
	return (zoneTail_t*)((char*)pHeader + sizeof * pHeader + pHeader->iSize);
}
#else
};

using zoneTail_t = struct
{
	int iMagic;
};

static zoneTail_t* ZoneTailFromHeader(zoneHeader_t* pHeader)
{
	return reinterpret_cast<zoneTail_t*>((char*)pHeader + sizeof * pHeader + pHeader->iSize);
}
#endif

#ifdef DETAILED_ZONE_DEBUG_CODE
#ifdef SP_GAME
std::map <void*, int> mapAllocatedZones;
#else
map <void*, int> mapAllocatedZones;
#endif
#endif

using zoneStats_t = struct zoneStats_s
{
	int iCount;
	int iCurrent;
	int iPeak;

	// I'm keeping these updated on the fly, since it's quicker for cache-pool
	//	purposes rather than recalculating each time...
	//
	int iSizesPerTag[TAG_COUNT];
	int iCountsPerTag[TAG_COUNT];
};

using zone_t = struct zone_s
{
	zoneStats_t Stats;
	zoneHeader_t Header;
};

cvar_t* com_validateZone;

zone_t TheZone = {};

// Scans through the linked list of mallocs and makes sure no data has been overwritten

#ifdef SP_GAME
int Z_Validate()
{
	int ret = 0;
#else
void Z_Validate(void)
{
#endif
	if (!com_validateZone || !com_validateZone->integer)
	{
#ifdef SP_GAME
		return ret;
#else
		return;
#endif
	}

	zoneHeader_t* pMemory = TheZone.Header.pNext;
	while (pMemory)
	{
#ifdef DETAILED_ZONE_DEBUG_CODE
		// this won't happen here, but wtf?
		int& iAllocCount = mapAllocatedZones[pMemory];
		if (iAllocCount <= 0)
		{
			Com_Error(ERR_FATAL, "Z_Validate(): Bad block allocation count!");
#ifdef SP_GAME
			return ret;
#else
			return;
#endif
		}
#endif

		if (pMemory->iMagic != ZONE_MAGIC)
		{
			Com_Error(ERR_FATAL, "Z_Validate(): Corrupt zone header!");
		}

#ifdef SP_GAME
		// this block of code is intended to make sure all of the data is paged in
		if (pMemory->eTag != TAG_IMAGE_T
			&& pMemory->eTag != TAG_MODEL_MD3
			&& pMemory->eTag != TAG_MODEL_GLM
			&& pMemory->eTag != TAG_MODEL_GLA)
			//don't bother with disk caches as they've already been hit or will be thrown out next
		{
			auto memstart = (unsigned char*)pMemory;
			int totalSize = pMemory->iSize;
			while (totalSize > 4096)
			{
				memstart += 4096;
				ret += static_cast<int>(*memstart); // this fools the optimizer
				totalSize -= 4096;
			}
		}
#endif

		if (ZoneTailFromHeader(pMemory)->iMagic != ZONE_MAGIC)
		{
			Com_Error(ERR_FATAL, "Z_Validate(): Corrupt zone tail!");
		}

		pMemory = pMemory->pNext;
	}
#ifdef SP_GAME
	return ret;
#endif
}

// static mem blocks to reduce a lot of small zone overhead
//
#pragma pack(push)
#pragma pack(1)
#ifdef SP_GAME
using StaticZeroMem_t = struct
{
	zoneHeader_t Header;
	//	byte mem[0];
	zoneTail_t Tail;
};

using StaticMem_t = struct
{
#else
using StaticZeroMem_t = struct StaticZeroMem_s
{
	zoneHeader_t Header;
	//	byte mem[0];
	zoneTail_t Tail;
};

using StaticMem_t = struct StaticMem_s
{
#endif
	zoneHeader_t Header;
	byte mem[2];
	zoneTail_t Tail;
};
#pragma pack(pop)

#ifdef SP_GAME
const static StaticZeroMem_t gZeroMalloc =
{ { ZONE_MAGIC, TAG_STATIC, 0, nullptr, nullptr },{ ZONE_MAGIC } };

#ifdef DEBUG_ZONE_ALLOCS
#define DEF_STATIC(_char) {ZONE_MAGIC, TAG_STATIC,2,NULL,NULL, "<static>",0,"",0},{_char,'\0'},{ZONE_MAGIC}
#else
#define DEF_STATIC(_char) {ZONE_MAGIC, TAG_STATIC,2,NULL,NULL			        },{_char,'\0'},{ZONE_MAGIC}
#endif

const static StaticMem_t gEmptyString =
{ DEF_STATIC('\0') };

const static StaticMem_t gNumberString[] = {
	{ DEF_STATIC('0') },
	{ DEF_STATIC('1') },
	{ DEF_STATIC('2') },
	{ DEF_STATIC('3') },
	{ DEF_STATIC('4') },
	{ DEF_STATIC('5') },
	{ DEF_STATIC('6') },
	{ DEF_STATIC('7') },
	{ DEF_STATIC('8') },
	{ DEF_STATIC('9') },
};

qboolean gbMemFreeupOccured = qfalse;

#ifdef DEBUG_ZONE_ALLOCS
// returns actual filename only, no path
// (copes with either slash-scheme for names)
//
// (normally I'd call another function for this, but this is supposed to be engine-independent,
//	 so a certain amount of re-invention of the wheel is to be expected...)
//
static char* _D_Z_Filename_WithoutPath(const char* psFilename)
{
	static char sString[MAX_QPATH];

	const char* psCopyPos = psFilename;

	while (*psFilename)
	{
		if (*psFilename == PATH_SEP)
			psCopyPos = psFilename + 1;
		psFilename++;
	}

	strcpy(sString, psCopyPos);

	return sString;
}
#endif

#include "rd-common/tr_public.h"	// sorta hack sorta not
extern refexport_t re;

#ifdef DEBUG_ZONE_ALLOCS
void* _D_Z_Malloc(const int iSize, const memtag_t eTag, const qboolean bZeroit, const char* psFile, const int iLine)
#else
void* Z_Malloc(const int iSize, const memtag_t eTag, const qboolean bZeroit, const int unusedAlign)
#endif
{
	gbMemFreeupOccured = qfalse;

	if (iSize == 0)
	{
		auto pMemory = (zoneHeader_t*)&gZeroMalloc;
#else
StaticZeroMem_t gZeroMalloc =
{ { ZONE_MAGIC, TAG_STATIC, 0, nullptr, nullptr },{ ZONE_MAGIC } };
StaticMem_t gEmptyString =
{ { ZONE_MAGIC, TAG_STATIC, 2, nullptr, nullptr },{ '\0', '\0' },{ ZONE_MAGIC } };
StaticMem_t gNumberString[] = {
	{ { ZONE_MAGIC, TAG_STATIC, 2, nullptr, nullptr },{ '0', '\0' },{ ZONE_MAGIC } },
	{ { ZONE_MAGIC, TAG_STATIC, 2, nullptr, nullptr },{ '1', '\0' },{ ZONE_MAGIC } },
	{ { ZONE_MAGIC, TAG_STATIC, 2, nullptr, nullptr },{ '2', '\0' },{ ZONE_MAGIC } },
	{ { ZONE_MAGIC, TAG_STATIC, 2, nullptr, nullptr },{ '3', '\0' },{ ZONE_MAGIC } },
	{ { ZONE_MAGIC, TAG_STATIC, 2, nullptr, nullptr },{ '4', '\0' },{ ZONE_MAGIC } },
	{ { ZONE_MAGIC, TAG_STATIC, 2, nullptr, nullptr },{ '5', '\0' },{ ZONE_MAGIC } },
	{ { ZONE_MAGIC, TAG_STATIC, 2, nullptr, nullptr },{ '6', '\0' },{ ZONE_MAGIC } },
	{ { ZONE_MAGIC, TAG_STATIC, 2, nullptr, nullptr },{ '7', '\0' },{ ZONE_MAGIC } },
	{ { ZONE_MAGIC, TAG_STATIC, 2, nullptr, nullptr },{ '8', '\0' },{ ZONE_MAGIC } },
	{ { ZONE_MAGIC, TAG_STATIC, 2, nullptr, nullptr },{ '9', '\0' },{ ZONE_MAGIC } },
};

qboolean gbMemFreeupOccured = qfalse;

void* Z_Malloc(const int iSize, const memtag_t eTag, const qboolean bZeroit, const int iUnusedAlign)
{
	gbMemFreeupOccured = qfalse;

	if (iSize == 0)
	{
		auto pMemory = reinterpret_cast<zoneHeader_t*>(&gZeroMalloc);
#endif
		return &pMemory[1];
	}

	// Add in tracking info and round to a longword...  (ignore longword aligning now we're not using contiguous blocks)
	//
	//	int iRealSize = (iSize + sizeof(zoneHeader_t) + sizeof(zoneTail_t) + 3) & 0xfffffffc;
	const int iRealSize = iSize + sizeof(zoneHeader_t) + sizeof(zoneTail_t);

	// Allocate a chunk...
	//
	zoneHeader_t* pMemory = nullptr;
	while (pMemory == nullptr)
	{
		if (gbMemFreeupOccured)
		{
			Sys_Sleep(1000); // sleep for a second, so Windows has a chance to shuffle mem to de-swiss-cheese it
		}

		if (bZeroit)
		{
			pMemory = static_cast<zoneHeader_t*>(calloc(iRealSize, 1));
		}
		else
		{
			pMemory = static_cast<zoneHeader_t*>(malloc(iRealSize));
		}
		if (!pMemory)
		{
#ifndef SP_GAME
			// new bit, if we fail to malloc memory, try dumping some of the cached stuff that's non-vital and try again...
			//

			// ditch the BSP cache...
			//
			extern qboolean CM_DeleteCachedMap(qboolean bGuaranteedOkToDelete);
#endif
			// new bit, if we fail to malloc memory, try dumping some of the cached stuff that's non-vital and try again...
			//

			// ditch the BSP cache...
			//
			if (CM_DeleteCachedMap(qfalse))
			{
				gbMemFreeupOccured = qtrue;
				continue; // we've just ditched a whole load of memory, so try again with the malloc
			}

			// ditch any sounds not used on this level...
			//
			extern qboolean SND_RegisterAudio_LevelLoadEnd(qboolean bDeleteEverythingNotUsedThisLevel);
			if (SND_RegisterAudio_LevelLoadEnd(qtrue))
			{
				gbMemFreeupOccured = qtrue;
				continue; // we've dropped at least one sound, so try again with the malloc
			}

#ifdef SP_GAME
			// ditch any image_t's (and associated GL texture mem) not used on this level...
			//
			if (re.RegisterImages_LevelLoadEnd())
			{
				gbMemFreeupOccured = qtrue;
				continue; // we've dropped at least one image, so try again with the malloc
			}

			// ditch the model-binaries cache...  (must be getting desperate here!)
			//
			if (re.RegisterModels_LevelLoadEnd(qtrue))
			{
#else
#ifndef DEDICATED
			// ditch any image_t's (and associated GL memory) not used on this level...
			//
			if (re->RegisterImages_LevelLoadEnd())
			{
				gbMemFreeupOccured = qtrue;
				continue; // we've dropped at least one image, so try again with the malloc
			}
#endif

			// ditch the model-binaries cache...  (must be getting desperate here!)
			//
			if (re->RegisterModels_LevelLoadEnd(qtrue))
			{
#endif
				gbMemFreeupOccured = qtrue;
				continue;
			}

			// as a last panic measure, dump all the audio memory, but not if we're in the audio loader
			//	(which is annoying, but I'm not sure how to ensure we're not dumping any memory needed by the sound
			//	currently being loaded if that was the case)...
			//
			// note that this keeps querying until it's freed up as many bytes as the requested size, but freeing
			//	several small blocks might not mean that one larger one is satisfiable after freeup, however that'll
			//	just make it go round again and try for freeing up another bunch of blocks until the total is satisfied
			//	again (though this will have freed twice the requested amount in that case), so it'll either work
			//	eventually or not free up enough and drop through to the final ERR_DROP. No worries...
			//
			extern qboolean gbInsideLoadSound;
			// I had to add a void-arg version of this because of link issues, sigh
			if (!gbInsideLoadSound)
			{
				int iBytesFreed = SND_FreeOldestSound();
				if (iBytesFreed)
				{
					int i_these_bytes_freed = 0;
					while ((i_these_bytes_freed = SND_FreeOldestSound()) != 0)
					{
						iBytesFreed += i_these_bytes_freed;
						if (iBytesFreed >= iRealSize)
							break; // early opt-out since we've managed to recover enough (mem-contiguity issues aside)
					}
					gbMemFreeupOccured = qtrue;
					continue;
				}
			}

			// sigh, dunno what else to try, I guess we'll have to give up and report this as an out-of-mem error...
			//
			// findlabel:  "recovermem"

			Com_Printf(S_COLOR_RED"Z_Malloc(): Failed to alloc %d bytes (TAG_%s) !!!!!\n", iSize, psTagStrings[eTag]);
			Z_Details_f();
			Com_Error(ERR_FATAL, "(Repeat): Z_Malloc(): Failed to alloc %d bytes (TAG_%s) !!!!!\n", iSize,
				psTagStrings[eTag]);
		}
	}

#ifdef SP_GAME
#ifdef DEBUG_ZONE_ALLOCS
	Q_strncpyz(pMemory->sSrcFileBaseName, _D_Z_Filename_WithoutPath(psFile), sizeof(pMemory->sSrcFileBaseName));
	pMemory->iSrcFileLineNum = iLine;
	pMemory->sOptionalLabel[0] = '\0';
	pMemory->iSnapshotNumber = giZoneSnaphotNum;
#endif
#endif

	// Link in
	pMemory->iMagic = ZONE_MAGIC;
	pMemory->eTag = eTag;
	pMemory->iSize = iSize;
	pMemory->pNext = TheZone.Header.pNext;
	TheZone.Header.pNext = pMemory;
	if (pMemory->pNext)
	{
		pMemory->pNext->pPrev = pMemory;
	}
	pMemory->pPrev = &TheZone.Header;
	//
	// add tail...
	//
	ZoneTailFromHeader(pMemory)->iMagic = ZONE_MAGIC;

	// Update stats...
	//
	TheZone.Stats.iCurrent += iSize;
	TheZone.Stats.iCount++;
	TheZone.Stats.iSizesPerTag[eTag] += iSize;
	TheZone.Stats.iCountsPerTag[eTag]++;

	if (TheZone.Stats.iCurrent > TheZone.Stats.iPeak)
	{
		TheZone.Stats.iPeak = TheZone.Stats.iCurrent;
	}

#ifdef DETAILED_ZONE_DEBUG_CODE
	mapAllocatedZones[pMemory]++;
#endif

	Z_Validate(); // check for corruption

	void* pvReturnMem = &pMemory[1];
	return pvReturnMem;
}

// Special wrapper around Z_Malloc for better separation between the main engine
// code and the bundled minizip library.

extern "C" Q_EXPORT void* SerenityJediEngine2027_minizip_malloc(int size);
extern "C" Q_EXPORT void SerenityJediEngine2027_minizip_free(void* to_free);

void* SerenityJediEngine2027_minizip_malloc(const int size)
{
#ifdef SP_GAME
	return Z_Malloc(size, TAG_MINIZIP, qfalse);
#else
	return Z_Malloc(size, TAG_MINIZIP, qfalse, 0);
#endif
}

void SerenityJediEngine2027_minizip_free(void* to_free)
{
	Z_Free(to_free);
}

// used during model cacheing to save an extra malloc, lets us morph the disk-load buffer then
//	just not fs_freefile() it afterwards.
//
void Z_MorphMallocTag(void* pvAddress, const memtag_t eDesiredTag)
{
	zoneHeader_t* pMemory = static_cast<zoneHeader_t*>(pvAddress) - 1;

	if (pMemory->iMagic != ZONE_MAGIC)
	{
		Com_Error(ERR_FATAL, "Z_MorphMallocTag(): Not a valid zone header!");
	}

	// DEC existing tag stats...
	//
	//	TheZone.Stats.iCurrent	- unchanged
	//	TheZone.Stats.iCount	- unchanged
	TheZone.Stats.iSizesPerTag[pMemory->eTag] -= pMemory->iSize;
	TheZone.Stats.iCountsPerTag[pMemory->eTag]--;

	// morph...
	//
	pMemory->eTag = eDesiredTag;

	// INC new tag stats...
	//
	//	TheZone.Stats.iCurrent	- unchanged
	//	TheZone.Stats.iCount	- unchanged
	TheZone.Stats.iSizesPerTag[pMemory->eTag] += pMemory->iSize;
	TheZone.Stats.iCountsPerTag[pMemory->eTag]++;
}

#ifdef SP_GAME
static int Zone_FreeBlock(zoneHeader_t* pMemory)
{
	const int iSize = pMemory->iSize;
#else
static void Zone_FreeBlock(zoneHeader_t* pMemory)
{
#endif
	if (pMemory->eTag != TAG_STATIC) // belt and braces, should never hit this though
	{
		// Update stats...
		//
		TheZone.Stats.iCount--;
		TheZone.Stats.iCurrent -= pMemory->iSize;
		TheZone.Stats.iSizesPerTag[pMemory->eTag] -= pMemory->iSize;
		TheZone.Stats.iCountsPerTag[pMemory->eTag]--;

		// Sanity checks...
		//
		assert(pMemory->pPrev->pNext == pMemory);
		assert(!pMemory->pNext || pMemory->pNext->pPrev == pMemory);

		// Unlink and free...
		//
		pMemory->pPrev->pNext = pMemory->pNext;
		if (pMemory->pNext)
		{
			pMemory->pNext->pPrev = pMemory->pPrev;
		}

#ifdef SP_GAME
		//debugging double frees
		pMemory->iMagic = INT_ID('F', 'R', 'E', 'E');
#endif
		free(pMemory);

#ifdef DETAILED_ZONE_DEBUG_CODE
		// this has already been checked for in execution order, but wtf?
		int& iAllocCount = mapAllocatedZones[pMemory];
		if (iAllocCount == 0)
		{
			Com_Error(ERR_FATAL, "Zone_FreeBlock(): Double-freeing block!");
#ifdef SP_GAME
			return -1;
#else
			return;
#endif
		}
		iAllocCount--;
#endif
	}
#ifdef SP_GAME
	return iSize;
}

// stats-query function to to see if it's our malloc
// returns block size if so
// By design this peeks at the header in front of any pointer, including string literals
// (e.g. entity classnames), so AddressSanitizer is told to skip it.
#if defined(_MSC_VER) && defined(__SANITIZE_ADDRESS__)
__declspec(no_sanitize_address)
#endif
qboolean Z_IsFromZone(const void* pvAddress, const memtag_t eTag)
{
	const zoneHeader_t* pMemory = static_cast<const zoneHeader_t*>(pvAddress) - 1;
#if 1	//debugging double free
	if (pMemory->iMagic == INT_ID('F', 'R', 'E', 'E'))
	{
		Com_Printf("Z_IsFromZone(%x): Ptr has been freed already!(%9s)\n", pvAddress, pvAddress);
		return qfalse;
	}
#endif
	if (pMemory->iMagic != ZONE_MAGIC)
	{
		return qfalse;
	}

	//looks like it is from our zone, let's double check the tag

	if (pMemory->eTag != eTag)
	{
		return qfalse;
	}

	return static_cast<qboolean>(pMemory->iSize != 0);
}
#else
}
#endif

// stats-query function to ask how big a malloc is...
//
int Z_Size(void* pvAddress)
{
	const zoneHeader_t* pMemory = static_cast<zoneHeader_t*>(pvAddress) - 1;

	if (pMemory->eTag == TAG_STATIC)
	{
		return 0; // kind of
	}

	if (pMemory->iMagic != ZONE_MAGIC)
	{
		Com_Error(ERR_FATAL, "Z_Size(): Not a valid zone header!");
	}

	return pMemory->iSize;
}

#ifdef SP_GAME
#ifdef DEBUG_ZONE_ALLOCS
void Z_Label(const void* pvAddress, const char* psLabel)
{
	zoneHeader_t* pMemory = ((zoneHeader_t*)pvAddress) - 1;

	if (pMemory->eTag == TAG_STATIC)
	{
		return;
	}

	if (pMemory->iMagic != ZONE_MAGIC)
	{
		Com_Error(ERR_FATAL, "_D_Z_Label(): Not a valid zone header!");
	}

	Q_strncpyz(pMemory->sOptionalLabel, psLabel, sizeof(pMemory->sOptionalLabel));
}
#endif

// Frees a block of memory...
//
int Z_Free(void* pvAddress)
{
	if (!TheZone.Stats.iCount)
	{
		//Com_Error(ERR_FATAL, "Z_Free(): Zone has been cleard already!");
		Com_Printf("Z_Free(%x): Zone has been cleard already!\n", pvAddress);
		return -1;
#else
// Frees a block of memory...
//
void Z_Free(void* pvAddress)
{
	if (pvAddress == nullptr) // I've put this in as a safety measure because of some bits of #ifdef BSPC stuff	-Ste.
	{
		//Com_Error(ERR_FATAL, "Z_Free(): NULL arg");
		return;
#endif
	}

	zoneHeader_t* pMemory = static_cast<zoneHeader_t*>(pvAddress) - 1;

#ifdef SP_GAME
#if 1	//debugging double free
	if (pMemory->iMagic == INT_ID('F', 'R', 'E', 'E'))
	{
		Com_Error(ERR_FATAL, "Z_Free(%s): Block already-freed, or not allocated through Z_Malloc!", pvAddress);
	}
#endif

	if (pMemory->eTag == TAG_STATIC)
	{
		return 0;
#else
	if (pMemory->eTag == TAG_STATIC)
	{
		return;
#endif
	}

#ifdef DETAILED_ZONE_DEBUG_CODE
	//
	// check this error *before* barfing on bad magics...
	//
	int& iAllocCount = mapAllocatedZones[pMemory];
	if (iAllocCount <= 0)
	{
		Com_Error(ERR_FATAL, "Z_Free(): Block already-freed, or not allocated through Z_Malloc!");
#ifdef SP_GAME
		return -1;
#else
		return;
#endif
	}
#endif

	if (pMemory->iMagic != ZONE_MAGIC)
	{
		Com_Error(ERR_FATAL, "Z_Free(): Corrupt zone header!");
	}
	if (ZoneTailFromHeader(pMemory)->iMagic != ZONE_MAGIC)
	{
		Com_Error(ERR_FATAL, "Z_Free(): Corrupt zone tail!");
	}

#ifdef SP_GAME
	return Zone_FreeBlock(pMemory);
#else
	Zone_FreeBlock(pMemory);
#endif
}

int Z_MemSize(const memtag_t eTag)
{
	return TheZone.Stats.iSizesPerTag[eTag];
}

// Frees all blocks with the specified tag...
//
void Z_TagFree(const memtag_t eTag)
{
	//#ifdef _DEBUG
	//	int iZoneBlocks = TheZone.Stats.iCount;
	//#endif

	zoneHeader_t* pMemory = TheZone.Header.pNext;
	while (pMemory)
	{
		zoneHeader_t* pNext = pMemory->pNext;
		if (eTag == TAG_ALL || pMemory->eTag == eTag)
		{
			Zone_FreeBlock(pMemory);
		}
		pMemory = pNext;
	}
}

#ifdef SP_GAME
#ifdef DEBUG_ZONE_ALLOCS
void* _D_S_Malloc(const int iSize, const char* psFile, const int iLine)
{
	return _D_Z_Malloc(iSize, TAG_SMALL, qfalse, psFile, iLine);
}
#else
void* S_Malloc(const int iSize)
{
	return Z_Malloc(iSize, TAG_SMALL, qfalse);
}
#endif

#ifdef _DEBUG
static void Z_MemRecoverTest_f()
{
	// needs to be in _DEBUG only, not good for final game!
	//
	if (Cmd_Argc() != 2)
	{
		Com_Printf("Usage: zone_memrecovertest max2alloc\n");
		return;
	}

	const int iMaxAlloc = 1024 * 1024 * atoi(Cmd_Argv(1));
	int iTotalMalloc = 0;
	while (true)
	{
		constexpr int iThisMalloc = 5 * (1024 * 1024);
		Z_Malloc(iThisMalloc, TAG_SPECIAL_MEM_TEST, qfalse); // and lose, just to consume memory
		iTotalMalloc += iThisMalloc;

		if (gbMemFreeupOccured || iTotalMalloc >= iMaxAlloc)
			break;
	}

	Z_TagFree(TAG_SPECIAL_MEM_TEST);
}
#endif

// Gives a summary of the zone memory usage

static void Z_Stats_f()
{
#else
void* S_Malloc(const int iSize)
{
	return Z_Malloc(iSize, TAG_SMALL);
}

#ifdef _DEBUG
static void Z_MemRecoverTest_f(void)
{
	// needs to be in _DEBUG only, not good for final game!
	// fixme: findmeste: Remove this sometime
	//
	int iTotalMalloc = 0;
	while (true)
	{
		constexpr int iThisMalloc = 5 * (1024 * 1024);
		Z_Malloc(iThisMalloc, TAG_SPECIAL_MEM_TEST, qfalse); // and lose, just to consume memory
		iTotalMalloc += iThisMalloc;

		if (gbMemFreeupOccured)
			break;
	}

	Z_TagFree(TAG_SPECIAL_MEM_TEST);
}
#endif

// Gives a summary of the zone memory usage

static void Z_Stats_f(void)
{
#endif
	Com_Printf("\nThe zone is using %d bytes (%.2fMB) in %d memory blocks\n",
		TheZone.Stats.iCurrent,
		static_cast<float>(TheZone.Stats.iCurrent) / 1024.0f / 1024.0f,
		TheZone.Stats.iCount
	);

	Com_Printf("The zone peaked at %d bytes (%.2fMB)\n",
		TheZone.Stats.iPeak,
		static_cast<float>(TheZone.Stats.iPeak) / 1024.0f / 1024.0f
	);
}

#ifdef SP_GAME
// Gives a detailed breakdown of the memory blocks in the zone
//
static void Z_Details_f()
{
#else
// Gives a detailed breakdown of the memory blocks in the zone

static void Z_Details_f(void)
{
#endif
	Com_Printf("---------------------------------------------------------------------------\n");
	Com_Printf("%20s %9s\n", "Zone Tag", "Bytes");
	Com_Printf("%20s %9s\n", "--------", "-----");
	for (int i = 0; i < TAG_COUNT; i++)
	{
		const int iThisCount = TheZone.Stats.iCountsPerTag[i];
		const int iThisSize = TheZone.Stats.iSizesPerTag[i];

		if (iThisCount)
		{
			// can you believe that using %2.2f as a format specifier doesn't bloody work?
			//	It ignores the left-hand specifier. Sigh, now I've got to do shit like this...
			//
			const float fSize = static_cast<float>(iThisSize) / 1024.0f / 1024.0f;
			const int iSize = fSize;
			const int iRemainder = 100.0f * (fSize - floor(fSize));
#ifdef SP_GAME
			Com_Printf("%20s %9d (%2d.%02dMB) in %6d blocks (%9d Bytes/block)\n",
				psTagStrings[i],
				iThisSize,
				iSize, iRemainder,
				iThisCount, iThisSize / iThisCount);
#else
			Com_Printf("%20s %9d (%2d.%02dMB) in %6d blocks (%9d average)\n",
				psTagStrings[i],
				iThisSize,
				iSize, iRemainder,
				iThisCount, iThisSize / iThisCount
			);
#endif
		}
	}
	Com_Printf("---------------------------------------------------------------------------\n");

	Z_Stats_f();
}

#ifdef SP_GAME
#ifdef DEBUG_ZONE_ALLOCS
typedef std::map <sDebugString_t, int> LabelRefCount_t;	// yet another place where Gil's string class works and MS's doesn't
typedef std::map <sDebugString_t, LabelRefCount_t>	TagBlockLabels_t;

static TagBlockLabels_t AllTagBlockLabels;

static void Z_Snapshot_f(void)
{
	AllTagBlockLabels.clear();

	zoneHeader_t* pMemory = TheZone.Header.pNext;
	while (pMemory)
	{
		AllTagBlockLabels[psTagStrings[pMemory->eTag]][pMemory->sOptionalLabel]++;
		pMemory = pMemory->pNext;
	}

	giZoneSnaphotNum++;
	Com_Printf("Ok.    ( Current snapshot num is now %d )\n", giZoneSnaphotNum);
}

static void Z_TagDebug_f(void)
{
	TagBlockLabels_t AllTagBlockLabels_Local;
	qboolean bSnapShotTestActive = qfalse;

	memtag_t eTag = TAG_ALL;

	const char* psTAGName = Cmd_Argv(1);
	if (psTAGName[0])
	{
		// check optional arg...
		//
		if (!Q_stricmp(psTAGName, "#snap"))
		{
			bSnapShotTestActive = qtrue;

			AllTagBlockLabels_Local = AllTagBlockLabels;	// horrible great STL copy

			psTAGName = Cmd_Argv(2);
		}

		if (psTAGName[0])
		{
			// skip over "tag_" if user supplied it...
			//
			if (!Q_stricmpn(psTAGName, "TAG_", 4))
			{
				psTAGName += 4;
			}

			// see if the user specified a valid tag...
			//
			for (int i = 0; i < TAG_COUNT; i++)
			{
				if (!Q_stricmp(psTAGName, psTagStrings[i]))
				{
					eTag = (memtag_t)i;
					break;
				}
			}
		}
	}
	else
	{
		Com_Printf("Usage: 'zone_tagdebug [#snap] <tag>', e.g. TAG_GHOUL2, TAG_ALL (careful!)\n");
		return;
	}

	Com_Printf("Dumping debug data for tag \"%s\"...%s\n\n", psTagStrings[eTag], bSnapShotTestActive ? "( since snapshot only )" : "");

	Com_Printf("%8s", " ");	// to compensate for code further down:   Com_Printf("(%5d) ",iBlocksListed);
	if (eTag == TAG_ALL)
	{
		Com_Printf("%20s ", "Zone Tag");
	}
	Com_Printf("%9s\n", "Bytes");
	Com_Printf("%8s", " ");
	if (eTag == TAG_ALL)
	{
		Com_Printf("%20s ", "--------");
	}
	Com_Printf("%9s\n", "-----");

	if (bSnapShotTestActive)
	{
		// dec ref counts in last snapshot for all current blocks (which will make new stuff go negative)
		//
		zoneHeader_t* pMemory = TheZone.Header.pNext;
		while (pMemory)
		{
			if (pMemory->eTag == eTag || eTag == TAG_ALL)
			{
				AllTagBlockLabels_Local[psTagStrings[pMemory->eTag]][pMemory->sOptionalLabel]--;
			}
			pMemory = pMemory->pNext;
		}
	}

	// now dump them out...
	//
	int iBlocksListed = 0;
	int iTotalSize = 0;
	zoneHeader_t* pMemory = TheZone.Header.pNext;
	while (pMemory)
	{
		if ((pMemory->eTag == eTag || eTag == TAG_ALL)
			&& (!bSnapShotTestActive || (pMemory->iSnapshotNumber == giZoneSnaphotNum && AllTagBlockLabels_Local[psTagStrings[pMemory->eTag]][pMemory->sOptionalLabel] < 0))
			)
		{
			float	fSize = (float)(pMemory->iSize) / 1024.0f / 1024.0f;
			int		iSize = fSize;
			int		iRemainder = 100.0f * (fSize - floor(fSize));

			Com_Printf("(%5d) ", iBlocksListed);

			if (eTag == TAG_ALL)
			{
				Com_Printf("%20s", psTagStrings[pMemory->eTag]);
			}

			Com_Printf(" %9d (%2d.%02dMB) File: \"%s\", Line: %d\n",
				pMemory->iSize,
				iSize, iRemainder,
				pMemory->sSrcFileBaseName,
				pMemory->iSrcFileLineNum
			);
			if (pMemory->sOptionalLabel[0])
			{
				Com_Printf("( Label: \"%s\" )\n", pMemory->sOptionalLabel);
			}
			iBlocksListed++;
			iTotalSize += pMemory->iSize;

			if (bSnapShotTestActive)
			{
				// bump ref count so we only 1 warning per new string, not for every one sharing that label...
				//
				AllTagBlockLabels_Local[psTagStrings[pMemory->eTag]][pMemory->sOptionalLabel]++;
			}
		}
		pMemory = pMemory->pNext;
	}

	Com_Printf("( %d blocks listed, %d bytes (%.2fMB) total )\n", iBlocksListed, iTotalSize, (float)iTotalSize / 1024.0f / 1024.0f);
}
#endif

// Shuts down the zone memory system and frees up all memory
void Com_ShutdownZoneMemory()
{
#else
// Shuts down the zone memory system and frees up all memory
void Com_ShutdownZoneMemory(void)
{
#endif
	//	Com_Printf("Shutting down zone memory .....\n");

	Cmd_RemoveCommand("zone_stats");
	Cmd_RemoveCommand("zone_details");

#ifdef SP_GAME
#ifdef _DEBUG
	Cmd_RemoveCommand("zone_memrecovertest");
#endif

#ifdef DEBUG_ZONE_ALLOCS
	Cmd_RemoveCommand("zone_tagdebug");
	Cmd_RemoveCommand("zone_snapshot");
#endif
#endif

	if (TheZone.Stats.iCount)
	{
		Com_Printf("Automatically freeing %d blocks making up %d bytes\n", TheZone.Stats.iCount,
			TheZone.Stats.iCurrent);
		Z_TagFree(TAG_ALL);

#ifdef SP_GAME
		if (TheZone.Stats.iCount < 0)
		{
			Com_Printf(S_COLOR_YELLOW"WARNING: Freeing %d extra blocks (%d bytes) not tracked by the zone manager\n",
				abs(TheZone.Stats.iCount), abs(TheZone.Stats.iCurrent));
		}
	}
}

// Initialises the zone memory system

void Com_InitZoneMemory()
{
#else
		assert(!TheZone.Stats.iCount);
		assert(!TheZone.Stats.iCurrent);
	}
}

// Initialises the zone memory system

void Com_InitZoneMemory(void)
{
#endif
	memset(&TheZone, 0, sizeof TheZone);
	TheZone.Header.iMagic = ZONE_MAGIC;
}

#ifdef SP_GAME
void Com_InitZoneMemoryVars()
{
#else
void Com_InitZoneMemoryVars(void)
{
#endif
	com_validateZone = Cvar_Get("com_validateZone", "0", 0);

#ifdef SP_GAME
	Cmd_AddCommand("zone_stats", Z_Stats_f);
	Cmd_AddCommand("zone_details", Z_Details_f);
#else
	Cmd_AddCommand("zone_stats", Z_Stats_f, "Prints out zone memory stats");
	Cmd_AddCommand("zone_details", Z_Details_f, "Prints out full detailed zone memory info");
#endif

#ifdef _DEBUG
	Cmd_AddCommand("zone_memrecovertest", Z_MemRecoverTest_f);
#endif

#ifdef SP_GAME
#ifdef DEBUG_ZONE_ALLOCS
	Cmd_AddCommand("zone_tagdebug", Z_TagDebug_f);
	Cmd_AddCommand("zone_snapshot", Z_Snapshot_f);
#endif
#endif
}

/*
========================
CopyString

 NOTE:	never write over the memory CopyString returns because
		memory from a memstatic_t might be returned
========================
*/
char* CopyString(const char* in)
{
	if (!in[0])
	{
#ifdef SP_GAME
		return (char*)&gEmptyString + sizeof(zoneHeader_t);
	}
	if (!in[1])
	{
		if (in[0] >= '0' && in[0] <= '9')
		{
			return (char*)&gNumberString[in[0] - '0'] + sizeof(zoneHeader_t);
#else
		return reinterpret_cast<char*>(&gEmptyString) + sizeof(zoneHeader_t);
	}
	if (!in[1])
	{
		if (in[0] >= '0' && in[0] <= '9')
		{
			return reinterpret_cast<char*>(&gNumberString[in[0] - '0']) + sizeof(zoneHeader_t);
#endif
		}
	}

	const auto out = static_cast<char*>(S_Malloc(strlen(in) + 1));
	strcpy(out, in);

#ifdef SP_GAME
	Z_Label(out, in);

	return out;
}

/*
===============
Com_TouchMemory

Touch all known used data to make sure it is paged in
===============
*/
void Com_TouchMemory()
{
	Z_Validate();

	//start = Sys_Milliseconds();

	int sum = 0;
	int totalTouched = 0;
#else
	return out;
}

static memtag_t hunk_tag;

/*
===============
Com_TouchMemory

Touch all known used data to make sure it is paged in
===============
*/
void Com_TouchMemory(void)
{
	//	start = Sys_Milliseconds();
	Z_Validate();

	int sum = 0;
#endif

	zoneHeader_t* pMemory = TheZone.Header.pNext;
	while (pMemory)
	{
#ifdef SP_GAME
		const auto pMem = (byte*)&pMemory[1];
#else
		const auto pMem = reinterpret_cast<byte*>(&pMemory[1]);
#endif
		const int j = pMemory->iSize >> 2;
		for (int i = 0; i < j; i += 64)
		{
#ifdef SP_GAME
			sum += ((int*)pMem)[i];
		}
		totalTouched += pMemory->iSize;
		pMemory = pMemory->pNext;
	}
}
#else
			sum += reinterpret_cast<int*>(pMem)[i];
		}

		pMemory = pMemory->pNext;
	}

	//	end = Sys_Milliseconds();
	//	Com_Printf( "Com_TouchMemory: %i msec\n", end - start );
}

qboolean Com_TheHunkMarkHasBeenMade(void)
{
	if (hunk_tag == TAG_HUNK_MARK2)
	{
		return qtrue;
	}
	return qfalse;
}

/*
=================
Com_InitHunkMemory
=================
*/
void Com_InitHunkMemory(void)
{
	hunk_tag = TAG_HUNK_MARK1;
	Hunk_Clear();
}

void Com_ShutdownHunkMemory(void)
{
	//Er, ok. Clear it then I guess.
	Z_TagFree(TAG_HUNK_MARK1);
	Z_TagFree(TAG_HUNK_MARK2);
}

/*
====================
Hunk_MemoryRemaining
====================
*/
int Hunk_MemoryRemaining(void)
{
	return 64 * 1024 * 1024 - (Z_MemSize(TAG_HUNK_MARK1) + Z_MemSize(TAG_HUNK_MARK2));
	//Yeah. Whatever. We've got no size now.
}

/*
===================
Hunk_SetMark

The server calls this after the level and game VM have been loaded
===================
*/
void Hunk_SetMark(void)
{
	hunk_tag = TAG_HUNK_MARK2;
}

/*
=================
Hunk_ClearToMark

The client calls this before starting a vid_restart or snd_restart
=================
*/
void Hunk_ClearToMark(void)
{
	assert(hunk_tag == TAG_HUNK_MARK2); //if this is not true then no mark has been made
	Z_TagFree(TAG_HUNK_MARK2);
}

/*
=================
Hunk_CheckMark
=================
*/
qboolean Hunk_CheckMark(void)
{
	//if( hunk_low.mark || hunk_high.mark ) {
	if (hunk_tag != TAG_HUNK_MARK1)
	{
		return qtrue;
	}
	return qfalse;
}

void CL_ShutdownCGame(void);
void CL_ShutdownUI(void);
void SV_ShutdownGameProgs();

/*
=================
Hunk_Clear

The server calls this before shutting down or loading a new map
=================
*/
void R_HunkClearCrap(void);
#ifdef _FULL_G2_LEAK_CHECKING
void G2_DEBUG_ReportLeaks(void);
#endif

void Hunk_Clear(void)
{
#ifndef DEDICATED
	CL_ShutdownCGame();
	CL_ShutdownUI();
#endif
	SV_ShutdownGameProgs();

#ifndef DEDICATED
	CIN_CloseAllVideos();
#endif

	hunk_tag = TAG_HUNK_MARK1;
	Z_TagFree(TAG_HUNK_MARK1);
	Z_TagFree(TAG_HUNK_MARK2);

	if (re && re->HunkClearCrap)
	{
		re->HunkClearCrap();
	}

	//	Com_Printf( "Hunk_Clear: reset the hunk ok\n" );
	VM_Clear();

	//See if any ghoul2 stuff was leaked, at this point it should be all cleaned up.
#ifdef _FULL_G2_LEAK_CHECKING
	assert(g_Ghoul2Allocations == 0 && g_G2ClientAlloc == 0 && g_G2ServerAlloc == 0);
	if (g_Ghoul2Allocations)
	{
		Com_Printf("%i bytes leaked by ghoul2 routines (%i client, %i server)\n", g_Ghoul2Allocations, g_G2ClientAlloc, g_G2ServerAlloc);
		G2_DEBUG_ReportLeaks();
	}
#endif
}

/*
=================
Hunk_Alloc

Allocate permanent (until the hunk is cleared) memory
=================
*/
void* Hunk_Alloc(const int size, const ha_pref preference)
{
	return Z_Malloc(size, hunk_tag, qtrue);
}

/*
=================
Hunk_AllocateTempMemory

This is used by the file loading system.
Multiple files can be loaded in temporary memory.
When the files-in-use count reaches zero, all temp memory will be deleted
=================
*/
void* Hunk_AllocateTempMemory(int size)
{
	// don't bother clearing, because we are going to load a file over it
	return Z_Malloc(size, TAG_TEMP_HUNKALLOC, qfalse);
}

/*
==================
Hunk_FreeTempMemory
==================
*/
void Hunk_FreeTempMemory(void* buf)
{
	Z_Free(buf);
}

/*
=================
Hunk_ClearTempMemory

The temp space is no longer needed.  If we have left more
touched but unused memory on this side, have future
permanent allocs use this side.
=================
*/
void Hunk_ClearTempMemory(void)
{
	Z_TagFree(TAG_TEMP_HUNKALLOC);
}
#endif
