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
#include "cgame/common_headers.h"

#if !defined(FX_SCHEDULER_H_INC)
#include "cgame/FxScheduler.h"
#include "q_profile.h"
#endif

#if !defined(GHOUL2_SHARED_H_INC)
#include "game/ghoul2_shared.h"	//for CGhoul2Info_v
#endif

#if !defined(G2_H_INC)
#include "ghoul2/G2.h"
#endif

#if !defined(__Q_SHARED_H)
#include "qcommon/q_shared.h"
#endif

#include "qcommon/safe/string.h"
#include <cmath>
#include "qcommon/ojk_saved_game_helper.h"
#include <bg_public.h>

CFxScheduler theFxScheduler;

// don't even ask,. it's to do with loadsave...
//
std::vector<sstring_t> g_vstrEffectsNeededPerSlot;
SLoopedEffect gLoopedEffectArray[MAX_LOOPED_FX]; // must be in sync with CFxScheduler::mLoopedEffectArray
void CFxScheduler::FX_CopeWithAnyLoadedSaveGames()
{
	if (!g_vstrEffectsNeededPerSlot.empty())
	{
		memcpy(mLoopedEffectArray, gLoopedEffectArray, sizeof mLoopedEffectArray);
		assert(g_vstrEffectsNeededPerSlot.size() == MAX_LOOPED_FX);

		for (size_t iFX = 0; iFX < g_vstrEffectsNeededPerSlot.size(); iFX++)
		{
			const char* psFX_Filename = g_vstrEffectsNeededPerSlot[iFX].c_str();
			if (psFX_Filename[0])
			{
				// register it...
				//
				mLoopedEffectArray[iFX].mId = RegisterEffect(psFX_Filename);
				//
				// cope with any relative stop time...
				//
				if (mLoopedEffectArray[iFX].mLoopStopTime)
				{
					mLoopedEffectArray[iFX].mLoopStopTime -= mLoopedEffectArray[iFX].mNextTime;
				}
				//
				// and finally reset the time to be the newly-zeroed game time...
				//
				mLoopedEffectArray[iFX].mNextTime = 0; // otherwise it won't process until game time catches up
			}
			else
			{
				mLoopedEffectArray[iFX].mId = 0;
			}
		}

		g_vstrEffectsNeededPerSlot.clear();
	}
}

void FX_CopeWithAnyLoadedSaveGames()
{
	theFxScheduler.FX_CopeWithAnyLoadedSaveGames();
}

// for loadsave...
//
void fx_read()
{
	theFxScheduler.LoadSave_Read();
}

// for loadsave...
//
void fx_write()
{
	theFxScheduler.LoadSave_Write();
}

void CFxScheduler::LoadSave_Read()
{
	Clean(); // need to get rid of old pre-cache handles, or it thinks it has some older effects when it doesn't
	g_vstrEffectsNeededPerSlot.clear(); // jic

	ojk::SavedGameHelper saved_game(
		gi.saved_game);

	saved_game.read_chunk(
		INT_ID('F', 'X', 'L', 'E'),
		gLoopedEffectArray);

	//
	// now read in and re-register the effects we need for those structs...
	//
	for (int iFX = 0; iFX < MAX_LOOPED_FX; iFX++)
	{
		char sFX_Filename[MAX_QPATH] = {};

		saved_game.read_chunk(
			INT_ID('F', 'X', 'F', 'N'),
			sFX_Filename);

		g_vstrEffectsNeededPerSlot.emplace_back(sFX_Filename);
	}
}

void CFxScheduler::LoadSave_Write()
{
	ojk::SavedGameHelper saved_game(
		gi.saved_game);

	// bsave the data we need...
	//
	saved_game.write_chunk(
		INT_ID('F', 'X', 'L', 'E'),
		mLoopedEffectArray);

	//
	// then cope with the fact that the mID field in each struct of the array we've just saved will not
	//	necessarily point at the same thing when reloading, so save out the actual fx filename strings they
	//	need for re-registration...
	//
	// since this is only for savegames, and I've got < 2 hours to finish this and test it I'm going to be lazy
	//	with the ondisk data... (besides, the RLE compression will kill most of this anyway)
	//
	for (auto& iFX : mLoopedEffectArray)
	{
		char sFX_Filename[MAX_QPATH] = {};
		// instead of "sFX_Filename[0]=0;" so RLE will squash whole array to nothing, not just stop at '\0' then have old crap after it to compress

		const int& iID = iFX.mId;
		if (iID)
		{
			// now we need to look up what string this represents, unfortunately the existing
			//	lookup table is backwards (keywise) for our needs, so parse the whole thing...
			//
			for (auto& mEffectID : mEffectIDs)
			{
				if (mEffectID.second == iID)
				{
					Q_strncpyz(sFX_Filename, mEffectID.first.c_str(), sizeof sFX_Filename);
					break;
				}
			}
		}

		// write out this string...
		//
		saved_game.write_chunk(
			INT_ID('F', 'X', 'F', 'N'),
			sFX_Filename);
	}
}

//-----------------------------------------------------------
void CMediaHandles::operator=(const CMediaHandles& that)
{
#else
#include "client/client.h"
#include "client/cl_cgameapi.h"
#include "cgame/FxScheduler.h"
#include "qcommon/q_shared.h"

#include <algorithm>
#include <cmath>
#include <string>

CFxScheduler theFxScheduler;

//-----------------------------------------------------------
CMediaHandles& CMediaHandles::operator=(const CMediaHandles& that)
{
#endif
	mMediaList.clear();

	for (int i : that.mMediaList)
	{
		mMediaList.push_back(i);
	}
#ifdef SP_GAME
}

//------------------------------------------------------
CFxScheduler::CFxScheduler()
{
#else
	return *this;
}

//------------------------------------------------------
CFxScheduler::CFxScheduler()
{
	mNextFree2DEffect = 0;
#endif
	memset(&mEffectTemplates, 0, sizeof mEffectTemplates);
	memset(&mLoopedEffectArray, 0, sizeof mLoopedEffectArray);
}

#ifdef SP_GAME
int CFxScheduler::ScheduleLoopedEffect(const int id, const int boltInfo, const bool isPortal, const int iLoopTime,
	const bool isRelative)
{
#else
int CFxScheduler::ScheduleLoopedEffect(const int id, const int boltInfo, CGhoul2Info_v* ghoul2, const bool isPortal,
	const int iLoopTime, const bool isRelative)
{
#endif
	int i = 0;

	assert(id);
	assert(boltInfo != -1);

	for (i = 0; i < MAX_LOOPED_FX; i++) //see if it's already playing so we can just update it
	{
		if (mLoopedEffectArray[i].mId == id &&
			mLoopedEffectArray[i].mBoltInfo == boltInfo &&
			mLoopedEffectArray[i].mPortalEffect == isPortal
			)
		{
#ifdef _DEBUG
#ifndef SP_GAME
			theFxHelper.Print("CFxScheduler::ScheduleLoopedEffect- updating %s\n", mEffectTemplates[id].mEffectName);
#endif
			//			theFxHelper.Print( "CFxScheduler::ScheduleLoopedEffect- updating %s\n", mEffectTemplates[id].mEffectName);
#endif
			break;
		}
	}

	if (i == MAX_LOOPED_FX) //didn't find it existing, so find a free spot
	{
		for (i = 0; i < MAX_LOOPED_FX; i++)
		{
			if (!mLoopedEffectArray[i].mId)
			{
				break;
			}
		}
	}

	if (i == MAX_LOOPED_FX)
	{
		//bad
		assert(i != MAX_LOOPED_FX);
		theFxHelper.Print("CFxScheduler::AddLoopedEffect- No Free Slots available for %d\n",
			mEffectTemplates[id].mEffectName);
		return -1;
	}
	mLoopedEffectArray[i].mId = id;
	mLoopedEffectArray[i].mBoltInfo = boltInfo;
#ifndef SP_GAME
	mLoopedEffectArray[i].mGhoul2 = ghoul2;
#endif
	mLoopedEffectArray[i].mPortalEffect = isPortal;
	mLoopedEffectArray[i].mIsRelative = isRelative;
	mLoopedEffectArray[i].mNextTime = theFxHelper.mTime + mEffectTemplates[id].mRepeatDelay;
	mLoopedEffectArray[i].mLoopStopTime = iLoopTime == 1 ? 0 : theFxHelper.mTime + iLoopTime;
	return i;
}

void CFxScheduler::StopEffect(const char* file, const int boltInfo, const bool isPortal)
{
#ifdef SP_GAME
	char sfile[MAX_QPATH] = {};
#else
	char sfile[MAX_QPATH];
#endif

	// Get an extenstion stripped version of the file
	COM_StripExtension(file, sfile, sizeof sfile);
	const int id = mEffectIDs[sfile];
#ifndef FINAL_BUILD
	if (id == 0)
	{
		theFxHelper.Print("CFxScheduler::StopEffect- unregistered/non-existent effect: %s\n", sfile);
		return;
	}
#endif

	for (auto& i : mLoopedEffectArray)
	{
		if (i.mId == id &&
			i.mBoltInfo == boltInfo &&
			i.mPortalEffect == isPortal
			)
		{
			memset(&i, 0, sizeof i);
			return;
		}
	}
#ifdef SP_GAME
#ifdef _DEBUG_FX
	theFxHelper.Print("CFxScheduler::StopEffect- (%s) is not looping!\n", file);
#endif
}

void CFxScheduler::AddLoopedEffects()
{
	for (auto& i : mLoopedEffectArray)
	{
		if (i.mId && i.mNextTime < theFxHelper.mTime)
		{
			const int entNum = i.mBoltInfo >> ENTITY_SHIFT & ENTITY_AND;
			if (cg_entities[entNum].gent->inuse)
			{
				// only play the looped effect when the ent is still inUse....
				PlayEffect(i.mId, cg_entities[entNum].lerpOrigin, nullptr,
					i.mBoltInfo, -1, i.mPortalEffect, false,
					i.mIsRelative);
				//very important to send FALSE looptime to not recursively add me!
				i.mNextTime = theFxHelper.mTime + mEffectTemplates[i.mId].
					mRepeatDelay;
			}
			else
			{
				theFxHelper.Print(
					"CFxScheduler::AddLoopedEffects- entity was removed without stopping any looping fx it owned.");
				memset(&i, 0, sizeof i);
				continue;
			}
			if (i.mLoopStopTime && i.mLoopStopTime < theFxHelper.mTime)
				//time's up
			{
				//kill this entry
				memset(&i, 0, sizeof i);
			}
		}
	}
}

//-----------------------------------------------------------
void SEffectTemplate::operator=(const SEffectTemplate& that)
{
#else
#ifdef _DEBUG
	theFxHelper.Print("CFxScheduler::StopEffect- (%s) is not looping!\n", file);
#endif
}

void CFxScheduler::AddLoopedEffects()
{
	for (int i = 0; i < MAX_LOOPED_FX; i++)
	{
		if (mLoopedEffectArray[i].mId && mLoopedEffectArray[i].mNextTime < theFxHelper.mTime)
		{
			const int entNum = mLoopedEffectArray[i].mBoltInfo >> ENTITY_SHIFT & ENTITY_AND;
			// Find out where the entity currently is
			const auto data = reinterpret_cast<TCGVectorData*>(cl.mSharedMemory);

			data->mEntityNum = entNum;
			CGVM_GetLerpOrigin();

			// vol and rad were missing here, so the portal flag went in as the volume and the relative flag as
			// the portal flag: every repeat of a looping bolted effect only drew in the sky portal, and only its
			// first play showed (the Possessed Tavion scepter beam, 2026-10-24)
			PlayEffect(mLoopedEffectArray[i].mId, data->mPoint, nullptr, mLoopedEffectArray[i].mBoltInfo,
				mLoopedEffectArray[i].mGhoul2, -1, -1, -1, mLoopedEffectArray[i].mPortalEffect, false,
				mLoopedEffectArray[i].mIsRelative); //very important to send FALSE to not recursively add me!
			mLoopedEffectArray[i].mNextTime = theFxHelper.mTime + mEffectTemplates[mLoopedEffectArray[i].mId].
				mRepeatDelay;
			if (mLoopedEffectArray[i].mLoopStopTime && mLoopedEffectArray[i].mLoopStopTime < theFxHelper.mTime)
				//time's up
			{
				//kill this entry
				memset(&mLoopedEffectArray[i], 0, sizeof mLoopedEffectArray[i]);
			}
		}
	}
}

//-----------------------------------------------------------
SEffectTemplate& SEffectTemplate::operator=(const SEffectTemplate& that)
{
#endif
	mCopy = true;

	strcpy(mEffectName, that.mEffectName);

	mPrimitiveCount = that.mPrimitiveCount;

	for (int i = 0; i < mPrimitiveCount; i++)
	{
		mPrimitives[i] = new CPrimitiveTemplate;
		*mPrimitives[i] = *that.mPrimitives[i];
		// Mark use as a copy so that we know that we should be chucked when used up
		mPrimitives[i]->mCopy = true;
	}
#ifndef SP_GAME
	return *this;
#endif
}

//------------------------------------------------------
// Clean
//	Free up any memory we've allocated so we aren't leaking memory
//
// Input:
//	Whether to clean everything or just stop the playing (active) effects
//
// Return:
//	None
//
//------------------------------------------------------
void CFxScheduler::Clean(const bool bRemoveTemplates /*= true*/, const int idToPreserve /*= 0*/)
{
	// Ditch any scheduled effects
	auto itr = mFxSchedule.begin();

	while (itr != mFxSchedule.end())
	{
		auto next = itr;
		++next;

		mScheduledEffectsPool.Free(*itr);
		mFxSchedule.erase(itr);

		itr = next;
	}

	if (bRemoveTemplates)
	{
		// Ditch any effect templates
		for (int i = 1; i < FX_MAX_EFFECTS; i++)
		{
			if (i == idToPreserve)
			{
				continue;
			}

			if (mEffectTemplates[i].mInUse)
			{
				// Ditch the primitives
				for (int j = 0; j < mEffectTemplates[i].mPrimitiveCount; j++)
				{
					delete mEffectTemplates[i].mPrimitives[j];
				}
			}

			mEffectTemplates[i].mInUse = false;
		}

		if (idToPreserve == 0)
		{
			mEffectIDs.clear();
		}
		else
		{
			// Clear the effect names, but first get the name of the effect to preserve,
			// and restore it after clearing.
#ifdef SP_GAME
			fxString_t str;
#else
			std::string str;
#endif

			for (const auto& mEffectID : mEffectIDs)
			{
				if (mEffectID.second == idToPreserve)
				{
					str = mEffectID.first;
					break;
				}
			}

			mEffectIDs.clear();

			mEffectIDs[str] = idToPreserve;
		}
	}
}

//------------------------------------------------------
// RegisterEffect
//	Attempt to open the specified effect file, if
//	file read succeeds, parse the file.
//
// Input:
//	path or filename to open
//
// Return:
//	int handle to the effect
//------------------------------------------------------
#ifdef SP_GAME
int CFxScheduler::RegisterEffect(const char* path, const bool bHasCorrectPath /*= false*/)
{
	// Dealing with file names:
	// File names can come from two places - the editor, in which case we should use the given
	// path as is, and the effect file, in which case we should add the correct path and extension.
	// In either case we create a stripped file name to use for naming effects.
	//

	// FIXME: this could maybe be a cstring_view, if mEffectIDs were to use a transparent comparator, but those were only added in C++14, which we don't support yet (sigh)
	char filenameNoExt[MAX_QPATH] = {};

	// Get an extension stripped version of the file
	if (bHasCorrectPath)
	{
		// FIXME: this is basically COM_SkipPath, except it also accepts '\\' instead of '/'
		const char* last = path, * p = path;
		while (*p != '\0')
		{
			if (*p == '/' || *p == '\\')
			{
				last = p + 1;
			}
			p++;
		}

		COM_StripExtension(last, filenameNoExt, sizeof filenameNoExt);
	}
	else
	{
		COM_StripExtension(path, filenameNoExt, sizeof filenameNoExt);
	}

	const auto itr = mEffectIDs.find(filenameNoExt);

	if (itr != mEffectIDs.end())
	{
		return (*itr).second;
	}

	const char* pfile = nullptr;
	// Must outlive the if/else: pfile may point into it and is used below.
	char correctFilenameBuffer[MAX_QPATH] = {};
	if (bHasCorrectPath)
	{
		pfile = path;
	}
	else
	{
		// Add on our extension and prepend the file with the default path
		Com_sprintf(correctFilenameBuffer, sizeof correctFilenameBuffer, "%s/%s.efx", FX_FILE_PATH, filenameNoExt);
		pfile = correctFilenameBuffer;
	}

	// Let the generic parser process the whole file
	CGenericParser2 parser;
	if (!parser.Parse(pfile))
	{
		if (!parser.ValidFile())
		{
			theFxHelper.Print("RegisterEffect: INVALID file: %s\n", pfile);
		}
		return false;
	}
	// Lets convert the effect file into something that we can work with
	return ParseEffect(filenameNoExt, parser.GetBaseParseGroup());
}

//------------------------------------------------------
// ParseEffect
//	Starts at ground zero, using each group header to
//	determine which kind of effect we are working with.
//	Then we call the appropriate function to parse the
//	specified effect group.
//
// Input:
//	base group, essentially the whole files contents
//
// Return:
//	int handle of the effect
//------------------------------------------------------

int CFxScheduler::ParseEffect(const char* file, const CGPGroup& base)
{
	int handle = 0;
	SEffectTemplate* effect = GetNewEffectTemplate(&handle, file);

	if (!handle || !effect)
	{
		// failure
		return 0;
	}

	for (auto& property : base.GetProperties())
	{
		if (Q::stricmp(property.GetName(), CSTRING_VIEW("repeatDelay")) == Q::Ordering::EQ)
		{
			effect->mRepeatDelay = Q::svtoi(property.GetTopValue());
		}
	}

	for (const auto& primitiveGroup : base.GetSubGroups())
	{
		static std::map<gsl::cstring_view, EPrimType, Q::CStringViewILess> primitiveTypes{
			{ CSTRING_VIEW("particle"), Particle },
			{ CSTRING_VIEW("line"), Line },
			{ CSTRING_VIEW("tail"), Tail },
			{ CSTRING_VIEW("sound"), Sound },
			{ CSTRING_VIEW("cylinder"), Cylinder },
			{ CSTRING_VIEW("electricity"), Electricity },
			{ CSTRING_VIEW("emitter"), Emitter },
			{ CSTRING_VIEW("decal"), Decal },
			{ CSTRING_VIEW("orientedparticle"), OrientedParticle },
			{ CSTRING_VIEW("fxrunner"), FxRunner },
			{ CSTRING_VIEW("light"), Light },
			{ CSTRING_VIEW("cameraShake"), CameraShake },
			{ CSTRING_VIEW("flash"), ScreenFlash }
		};
		auto pos = primitiveTypes.find(primitiveGroup.GetName());
		if (pos != primitiveTypes.end())
		{
			const auto prim = new CPrimitiveTemplate;

			prim->mType = pos->second;
			prim->ParsePrimitive(primitiveGroup);

			// Add our primitive template to the effect list
			AddPrimitiveToEffect(effect, prim);
		}
	}

	return handle;
}
#else
int CFxScheduler::RegisterEffect(const char* path, bool bHasCorrectPath)
{
	char filenameNoExt[MAX_QPATH];

	COM_StripExtension(path, filenameNoExt, sizeof filenameNoExt);

	std::string s = filenameNoExt;
	std::transform(s.begin(), s.end(), s.begin(), tolower);

	Com_DPrintf("Registering effect : %s\n", filenameNoExt);

	const auto itr = mEffectIDs.find(filenameNoExt);
	if (itr != mEffectIDs.end())
	{
		return (*itr).second;
	}

	CGenericParser2 parser;
	fileHandle_t fh = 0;
	char* pfile = nullptr;

	// if our file doesn't have an extension, add one
	std::string finalFilename = path;
	if (finalFilename.find('.') == std::string::npos)
	{
		finalFilename += ".efx";
	}

	// ensure path starts with "effects/"
	if (finalFilename.size() < 7 || finalFilename.compare(0, 7, "effects") != 0)
	{
		finalFilename = "effects/" + finalFilename;
	}

	const int len = theFxHelper.OpenFile(finalFilename.c_str(), &fh, FS_READ);
	if (len < 0)
	{
		theFxHelper.Print("Effect file load failed: %s\n", finalFilename.c_str());
		return 0;
	}
	if (len == 0)
	{
		theFxHelper.Print("INVALID Effect file: %s\n", finalFilename.c_str());
		theFxHelper.CloseFile(fh);
		return 0;
	}

	// Protect against absurdly large files and integer overflow
	if (static_cast<unsigned int>(len) >= 64 * 1024u) // keep same practical limit as original
	{
		theFxHelper.Print("Effect file too large: %s\n", finalFilename.c_str());
		theFxHelper.CloseFile(fh);
		return 0;
	}

	// Allocate parse buffer on the heap to avoid large stack usage
	std::vector<char> data;
	data.resize(static_cast<size_t>(len) + 1); // +1 for NUL terminator

	theFxHelper.ReadFile(data.data(), len, fh);
	data[static_cast<size_t>(len)] = '\0';
	pfile = data.data();

	// Let the generic parser process the whole file
	parser.Parse(&pfile);

	theFxHelper.CloseFile(fh);

	// Convert the effect file into something we can work with
	return ParseEffect(filenameNoExt, parser.GetBaseParseGroup());
}

//------------------------------------------------------
// ParseEffect
//	Starts at ground zero, using each group header to
//	determine which kind of effect we are working with.
//	Then we call the appropriate function to parse the
//	specified effect group.
//
// Input:
//	base group, essentially the whole files contents
//
// Return:
//	int handle of the effect
//------------------------------------------------------

struct primitiveType_s
{
	const char* name;
	EPrimType type;
} primitiveTypes[] = {
	{ "particle", Particle },
	{ "line", Line },
	{ "tail", Tail },
	{ "sound", Sound },
	{ "cylinder", Cylinder },
	{ "electricity", Electricity },
	{ "emitter", Emitter },
	{ "decal", Decal },
	{ "orientedparticle", OrientedParticle },
	{ "fxrunner", FxRunner },
	{ "light", Light },
	{ "cameraShake", CameraShake },
	{ "flash", ScreenFlash },
};

int CFxScheduler::ParseEffect(const char* file, const CGPGroup* base)
{
	const char* grpName = nullptr;
	int handle = 0;
	CGPValue* pair = nullptr;

	SEffectTemplate* effect = GetNewEffectTemplate(&handle, file);

	if (!handle || !effect)
	{
		// failure
		return 0;
	}
	if ((pair = base->GetPairs()) != nullptr)
	{
		grpName = pair->GetName();
		if (!Q_stricmp(grpName, "repeatDelay"))
		{
			effect->mRepeatDelay = atoi(pair->GetTopValue());
		}
		else
		{
			//unknown
		}
	}

	const CGPGroup* primitiveGroup = base->GetSubGroups();

	while (primitiveGroup)
	{
		grpName = primitiveGroup->GetName();

		EPrimType type = None;
		for (const auto& primitiveType : primitiveTypes)
		{
			if (!Q_stricmp(grpName, primitiveType.name))
			{
				type = primitiveType.type;
				break;
			}
		}

		if (type != None)
		{
			const auto prim = new CPrimitiveTemplate;

			prim->mType = type;
			prim->ParsePrimitive(primitiveGroup);

			// Add our primitive template to the effect list
			AddPrimitiveToEffect(effect, prim);
		}

		primitiveGroup = primitiveGroup->GetNext();
	}

	return handle;
}
#endif

//------------------------------------------------------
// AddPrimitiveToEffect
//	Takes a primitive and attaches it to the effect.
//
// Input:
//	Effect template that we tack the primitive on to
//	Primitive to add to the effect template
//
// Return:
//	None
//------------------------------------------------------
void CFxScheduler::AddPrimitiveToEffect(SEffectTemplate* fx, CPrimitiveTemplate* prim)
{
	const int ct = fx->mPrimitiveCount;

	if (ct >= FX_MAX_EFFECT_COMPONENTS)
	{
		theFxHelper.Print("FxScheduler:  Error--too many primitives in an effect\n");
	}
	else
	{
		fx->mPrimitives[ct] = prim;
		fx->mPrimitiveCount++;
	}
}

//------------------------------------------------------
// GetNewEffectTemplate
//	Finds an unused effect template and returns it to the
//	caller.
//
// Input:
//	pointer to an id that will be filled in,
//	file name-- should be NULL when requesting a copy
//
// Return:
//	the id of the added effect template
//------------------------------------------------------
SEffectTemplate* CFxScheduler::GetNewEffectTemplate(int* id, const char* file)
{
	// wanted zero to be a bogus effect ID, so we just skip it.
	for (int i = 1; i < FX_MAX_EFFECTS; i++)
	{
		SEffectTemplate* effect = &mEffectTemplates[i];

		if (!effect->mInUse)
		{
			*id = i;
			memset(effect, 0, sizeof(SEffectTemplate));

			// If we are a copy, we really won't have a name that we care about saving for later
			if (file)
			{
				mEffectIDs[file] = i;
				strcpy(effect->mEffectName, file);
			}

			effect->mInUse = true;
			effect->mRepeatDelay = 300;
			return effect;
		}
	}

	theFxHelper.Print("FxScheduler:  Error--reached max effects\n");
	*id = 0;
	return nullptr;
}

//------------------------------------------------------
// GetEffectCopy
//	Returns a copy of the desired effect so that it can
//	easily be modified run-time.
//
// Input:
//	file-- the name of the effect file that you want a copy of
//	newHandle-- will actually be the returned handle to the new effect
//				you have to hold onto this if you intend to call it again
//
// Return:
//	the pointer to the copy
//------------------------------------------------------
SEffectTemplate* CFxScheduler::GetEffectCopy(const char* file, int* newHandle)
{
	return GetEffectCopy(mEffectIDs[file], newHandle);
}

//------------------------------------------------------
// GetEffectCopy
//	Returns a copy of the desired effect so that it can
//	easily be modified run-time.
//
// Input:
//	fxHandle-- the handle to the effect that you want a copy of
//	newHandle-- will actually be the returned handle to the new effect
//				you have to hold onto this if you intend to call it again
//
// Return:
//	the pointer to the copy
//------------------------------------------------------
SEffectTemplate* CFxScheduler::GetEffectCopy(const int fxHandle, int* newHandle)
{
#ifdef SP_GAME
	if (fxHandle < 1 || fxHandle >= FX_MAX_EFFECTS || !mEffectTemplates[fxHandle].mInUse)
	{
		// Didn't even request a valid effect to copy!!!
		theFxHelper.Print("FxScheduler: Bad effect file copy request\n");

		*newHandle = 0;
		return nullptr;
	}

	// never get a copy when time is frozen
	if (fx_freeze.integer)
	{
		return nullptr;
	}
#else
	if (fxHandle < 1 || fxHandle >= FX_MAX_EFFECTS)
	{
		// Didn't even request a valid effect to copy!!!
		theFxHelper.Print("FxScheduler: Bad effect file copy request: id = %d\n", fxHandle);

		*newHandle = 0;
		return nullptr;
	}

	if (!mEffectTemplates[fxHandle].mInUse)
	{
		// Didn't even request a valid effect to copy!!!
		theFxHelper.Print("FxScheduler: Bad effect file copy request: id %d not inuse\n", fxHandle);

		*newHandle = 0;
		return nullptr;
	}

#ifdef _DEBUG
	// never get a copy when time is frozen
	if (fx_freeze->integer)
	{
		return nullptr;
	}
#endif
#endif

	// Copies shouldn't have names, otherwise they could trash our stl map used for getting ID from name
	SEffectTemplate* copy = GetNewEffectTemplate(newHandle, nullptr);

	if (copy && *newHandle)
	{
		// do the effect copy and mark us as what we are
		*copy = mEffectTemplates[fxHandle];
		copy->mCopy = true;

		// the user had better hold onto this handle if they ever hope to call this effect.
		return copy;
	}

	// No space left to return an effect
	*newHandle = 0;
	return nullptr;
}

//------------------------------------------------------
// GetPrimitiveCopy
//	Helper function that returns a copy of the desired primitive
//
// Input:
//	fxHandle - the pointer to the effect copy you want to override
//	componentName - name of the component to find
//
// Return:
//	the pointer to the desired primitive
//------------------------------------------------------
CPrimitiveTemplate* CFxScheduler::GetPrimitiveCopy(const SEffectTemplate* effectCopy, const char* componentName)
{
	if (!effectCopy || !effectCopy->mInUse)
	{
		return nullptr;
	}

	for (int i = 0; i < effectCopy->mPrimitiveCount; i++)
	{
		if (!Q_stricmp(effectCopy->mPrimitives[i]->mName, componentName))
		{
			// we found a match, so return it
			return effectCopy->mPrimitives[i];
		}
	}

	// bah, no good.
	return nullptr;
}

#ifndef SP_GAME
void CFxScheduler::MaterialImpact(trace_t* tr, CEffect* effect)
{
	/*	EMatImpactEffect matImpactEffect = effect->GetMatImpactFX();
		int impactParm = effect->GetMatImpactParm();

		if (matImpactEffect == MATIMPACTFX_NONE)
		{
			return;
		}
		else if (matImpactEffect == MATIMPACTFX_SHELLSOUND)
		{
			// only want to play this for the first impact
			effect->SetMatImpactFX(MATIMPACTFX_NONE);

			int	material = tr->surfaceFlags & MATERIAL_MASK;
			const char *ammoName = CWeaponSystem::GetAmmoName(impactParm);

			if(ammoName && materials[material].HasShellSound(ammoName))
			{
				theFxHelper.PlaySound( tr->endpos, ENTITYNUM_NONE, CHAN_AUTO, materials[material].GetShellSoundHandle(ammoName) );
			}
		}*/
}
#endif

//------------------------------------------------------
static void ReportPlayEffectError(const int id)
{
#ifdef SP_GAME
#ifdef _DEBUG
	theFxHelper.Print("CFxScheduler::PlayEffect called with invalid effect ID: %i\n", id);
#endif
}

//------------------------------------------------------
// PlayEffect
//	Handles scheduling an effect so all the components
//	happen at the specified time.  Applies a default up
//	axis.
//
// Input:
//	Effect file id and the origin
//
// Return:
//	none
//------------------------------------------------------
void CFxScheduler::PlayEffect(const int id, vec3_t origin, const bool isPortal)
{
	vec3_t axis[3]{};

	VectorSet(axis[0], 0, 0, 1);
	VectorSet(axis[1], 1, 0, 0);
	VectorSet(axis[2], 0, 1, 0);

	PlayEffect(id, origin, axis, -1, -1, isPortal);
}

//------------------------------------------------------
// PlayEffect
//	Handles scheduling an effect so all the components
//	happen at the specified time.  Takes a fwd vector
//	and builds a right and up vector
//
// Input:
//	Effect file id, the origin, and a fwd vector
//
// Return:
//	none
//------------------------------------------------------
void CFxScheduler::PlayEffect(const int id, vec3_t origin, vec3_t forward, const bool isPortal)
{
	vec3_t axis[3]{};
#else
	// (DH 2026-12-10) 0 is the handle of an effect whose file could not be registered (that was said when it was
	// registered): playing it does nothing, quietly. A looping effect played it every frame, and a line every frame
	// filled the console and froze the game. Other bad ids are told once every 5 s at most; id 0 with developer only
	static int lastPrint = -10000;

	if (id == 0 && !Cvar_VariableIntegerValue("developer"))
	{
		return;
	}
	const int now = Sys_Milliseconds();
	if (now - lastPrint < 5000 && now >= lastPrint)
	{
		return;
	}
	lastPrint = now;
	theFxHelper.Print("CFxScheduler::PlayEffect called with invalid effect ID: %i\n", id);
}

//------------------------------------------------------
// PlayEffect
//	Handles scheduling an effect so all the components
//	happen at the specified time.  Applies a default up
//	axis.
//
// Input:
//	Effect file id and the origin
//
// Return:
//	none
//------------------------------------------------------
/*void CFxScheduler::PlayEffect( int id, vec3_t origin, int vol, int rad )
{
	matrix3_t	axis;

	VectorSet( axis[0], 0, 0, 1 );
	VectorSet( axis[1], 1, 0, 0 );
	VectorSet( axis[2], 0, 1, 0 );

	PlayEffect( id, origin, axis, vol, rad );
}
*/
//------------------------------------------------------
// PlayEffect
//	Handles scheduling an effect so all the components
//	happen at the specified time.  Takes a fwd vector
//	and builds a right and up vector
//
// Input:
//	Effect file id, the origin, and a fwd vector
//
// Return:
//	none
//------------------------------------------------------
void CFxScheduler::PlayEffect(const int id, vec3_t origin, vec3_t forward, const int vol, const int rad,
	const bool isPortal)
{
	matrix3_t axis{};
#endif

	// Take the forward vector and create two arbitrary but perpendicular vectors
	VectorCopy(forward, axis[0]);
	MakeNormalVectors(forward, axis[1], axis[2]);

#ifdef SP_GAME
	PlayEffect(id, origin, axis, -1, -1, isPortal);
}

//------------------------------------------------------
// PlayEffect
//	Handles scheduling an effect so all the components
//	happen at the specified time.  Uses the specified axis
//
// Input:
//	Effect file name, the origin, and axis.
//	Optional boltInfo (defaults to -1)
//  Optional entity number to be used by a cheap entity origin bolt (defaults to -1)
//
// Return:
//	none
//------------------------------------------------------
void CFxScheduler::PlayEffect(const char* file, vec3_t origin, vec3_t axis[3], const int boltInfo, const int entNum,
	const bool isPortal, const int iLoopTime, const bool isRelative)
{
	char sfile[MAX_QPATH] = {};
#else
	PlayEffect(id, origin, axis, -1, nullptr, -1, vol, rad, isPortal);
}

//------------------------------------------------------
// PlayEffect
//	Handles scheduling an effect so all the components
//	happen at the specified time.  Uses the specified axis
//
// Input:
//	Effect file name, the origin, and axis.
//	Optional boltInfo (defaults to -1)
//  and iGhoul2 used by boltInfo
//
// Return:
//	none
//------------------------------------------------------
void CFxScheduler::PlayEffect(const char* file, vec3_t origin, matrix3_t axis, const int boltInfo,
	CGhoul2Info_v* ghoul2,
	const int fxParm /*-1*/, const int vol, const int rad, const int iLoopTime,
	const bool isRelative)
{
	char sfile[MAX_QPATH];
#endif

	// Get an extenstion stripped version of the file
	COM_StripExtension(file, sfile, sizeof sfile);

#ifdef SP_GAME
	// This is a horribly dumb thing to have to do, but QuakeIII might not have calc'd the lerpOrigin
	//	for the entity we may be trying to bolt onto.  We like having the correct origin, so we are
	//	forced to call this function....
	if (entNum > -1)
	{
		CG_CalcEntityLerpPositions(&cg_entities[entNum]);
	}

#ifndef FINAL_BUILD
	if (mEffectIDs[sfile] == 0)
	{
		theFxHelper.Print("CFxScheduler::PlayEffect unregistered/non-existent effect: %s\n", sfile);
	}
#endif

	PlayEffect(mEffectIDs[sfile], origin, axis, boltInfo, entNum, isPortal, iLoopTime, isRelative);
}

//------------------------------------------------------
// PlayEffect
//	Handles scheduling an effect so all the components
//	happen at the specified time.  Uses the specified axis
//
// Input:
//	Effect file name, the origin, and axis.
//	Optional boltInfo (defaults to -1)
//  Optional entity number to be used by a cheap entity origin bolt (defaults to -1)
//
// Return:
//	none
//------------------------------------------------------
void CFxScheduler::PlayEffect(const char* file, const int client_id, const bool isPortal)
{
	char sfile[MAX_QPATH] = {};

	// Get an extenstion stripped version of the file
	COM_StripExtension(file, sfile, sizeof sfile);
	int id = mEffectIDs[sfile];

#ifndef FINAL_BUILD
	if (id == 0)
	{
		theFxHelper.Print("CFxScheduler::PlayEffect unregistered/non-existent effect: %s\n", file);
	}
#endif

	int delay = 0;
	float factor = 0.0f;

	if (id < 1 || id >= FX_MAX_EFFECTS || !mEffectTemplates[id].mInUse)
	{
		// Now you've done it!
		ReportPlayEffectError(id);
		return;
	}

	// Don't bother scheduling the effect if the system is currently frozen

	// Get the effect.
	SEffectTemplate* fx = &mEffectTemplates[id];

	// Loop through the primitives and schedule each bit
	for (int i = 0; i < fx->mPrimitiveCount; i++)
	{
		CPrimitiveTemplate* prim = fx->mPrimitives[i];

		const int count = prim->mSpawnCount.GetRoundedVal();

		if (prim->mCopy)
		{
			// If we are a copy, we need to store a "how many references count" so that we
			//	can keep the primitive template around for the correct amount of time.
			prim->mRefCount = count;
		}

		if (prim->mSpawnFlags & FX_EVEN_DISTRIBUTION)
		{
			factor = fabs(prim->mSpawnDelay.GetMax() - prim->mSpawnDelay.GetMin()) / static_cast<float>(count);
		}

		// Schedule the random number of bits
		for (int t = 0; t < count; t++)
		{
			if (prim->mSpawnFlags & FX_EVEN_DISTRIBUTION)
			{
				delay = t * factor;
			}
			else
			{
				delay = prim->mSpawnDelay.GetVal();
			}

			// if the delay is so small, we may as well just create this bit right now
			if (delay < 1 && !isPortal)
			{
				CreateEffect(prim, client_id);
			}
			else
			{
				SScheduledEffect* sfx = mScheduledEffectsPool.Alloc();

				if (sfx == nullptr)
				{
					Com_Error(ERR_DROP, "ERROR: Failed to allocate EFX from memory pool.");
				}

				sfx->mStartTime = theFxHelper.mTime + delay;
				sfx->mpTemplate = prim;
				sfx->mClientID = client_id;

				if (isPortal)
				{
					sfx->mPortalEffect = true;
				}
				else
				{
					sfx->mPortalEffect = false;
				}

				mFxSchedule.push_front(sfx);
			}
		}
	}

	// We track effect templates and primitive templates separately.
	if (fx->mCopy)
	{
		// We don't use dynamic memory allocation, so just mark us as dead
		fx->mInUse = false;
	}
}

bool gEffectsInPortal = false;
//this is just because I don't want to have to add an mPortalEffect field to every actual effect.

//------------------------------------------------------
// CreateEffect
//	Creates the specified fx taking into account the
//	multitude of different ways it could be spawned.
//
// Input:
//	template used to build the effect, desired effect origin,
//	desired orientation and how late the effect is so that
//	it can be moved to the correct spot
//
// Return:
//	none
//------------------------------------------------------
void CFxScheduler::CreateEffect(CPrimitiveTemplate* fx, const int client_id) const
{
	vec3_t sRGB = {}, eRGB = {};
	vec3_t vel = {}, accel = {};
	vec3_t org = {}, org2 = {};
	int flags = 0;

	// Origin calculations -- completely ignores most things
	//-------------------------------------
	VectorSet(org, fx->mOrigin1X.GetVal(), fx->mOrigin1Y.GetVal(), fx->mOrigin1Z.GetVal());
	VectorSet(org2, fx->mOrigin2X.GetVal(), fx->mOrigin2Y.GetVal(), fx->mOrigin2Z.GetVal());
#else
#ifndef FINAL_BUILD
	if (mEffectIDs[sfile] == 0)
	{
		theFxHelper.Print("CFxScheduler::PlayEffect unregistered/non-existent effect: %s\n", sfile);
		return;
	}
#endif

	PlayEffect(mEffectIDs[sfile], origin, axis, boltInfo, ghoul2, fxParm, vol, rad, qfalse, iLoopTime, isRelative);
}

int totalPrimitives = 0;
int totalEffects = 0;

static void GetRGB_Colors(const CPrimitiveTemplate* fx, vec3_t outStartRGB, vec3_t outEndRGB)
{
#endif

	// handle RGB color
	if (fx->mSpawnFlags & FX_RGB_COMPONENT_INTERP)
	{
#ifdef SP_GAME
		const float perc = Q_flrand(0.0f, 1.0f);

		VectorSet(sRGB, fx->mRedStart.GetVal(perc), fx->mGreenStart.GetVal(perc), fx->mBlueStart.GetVal(perc));
		VectorSet(eRGB, fx->mRedEnd.GetVal(perc), fx->mGreenEnd.GetVal(perc), fx->mBlueEnd.GetVal(perc));
	}
	else
	{
		VectorSet(sRGB, fx->mRedStart.GetVal(), fx->mGreenStart.GetVal(), fx->mBlueStart.GetVal());
		VectorSet(eRGB, fx->mRedEnd.GetVal(), fx->mGreenEnd.GetVal(), fx->mBlueEnd.GetVal());
	}

	// NOTE: This completely disregards a few specialty flags.
	VectorSet(vel, fx->mVelX.GetVal(), fx->mVelY.GetVal(), fx->mVelZ.GetVal());
	VectorSet(accel, fx->mAccelX.GetVal(), fx->mAccelY.GetVal(), fx->mAccelZ.GetVal());

	// If depth hack ISN'T already on, then turn it on.  Otherwise, we treat a pre-existing depth_hack flag as NOT being depth_hack.
	//	This is done because muzzle flash fx files are shared amongst all shooters, but for the player we need to do depth hack in first person....
	if (!(fx->mFlags & FX_DEPTH_HACK) && !cg.renderingThirdPerson) // hack!
	{
		flags = fx->mFlags | FX_RELATIVE | FX_DEPTH_HACK;
	}
	else
	{
		flags = (fx->mFlags | FX_RELATIVE) & ~FX_DEPTH_HACK;
	}

	// We only support particles for now
	//------------------------
	switch (fx->mType)
	{
		//---------
	case Particle:
		//---------

		FX_AddParticle(client_id, org, vel, accel, fx->mGravity.GetVal(),
			fx->mSizeStart.GetVal(), fx->mSizeEnd.GetVal(), fx->mSizeParm.GetVal(),
			fx->mAlphaStart.GetVal(), fx->mAlphaEnd.GetVal(), fx->mAlphaParm.GetVal(),
			sRGB, eRGB, fx->mRGBParm.GetVal(),
			fx->mRotation.GetVal(), fx->mRotationDelta.GetVal(),
			fx->mMin, fx->mMax, fx->mElasticity.GetVal(),
			fx->mDeathFxHandles.GetHandle(), fx->mImpactFxHandles.GetHandle(),
			fx->mLife.GetVal(), fx->mMediaHandles.GetHandle(), flags);
		break;

		//---------
	case Line:
		//---------

		FX_AddLine(client_id, org, org2,
			fx->mSizeStart.GetVal(), fx->mSizeEnd.GetVal(), fx->mSizeParm.GetVal(),
			fx->mAlphaStart.GetVal(), fx->mAlphaEnd.GetVal(), fx->mAlphaParm.GetVal(),
			sRGB, eRGB, fx->mRGBParm.GetVal(),
			fx->mLife.GetVal(), fx->mMediaHandles.GetHandle(), fx->mImpactFxHandles.GetHandle(), flags);
		break;

		//---------
	case Tail:
		//---------

		FX_AddTail(client_id, org, vel, accel,
			fx->mSizeStart.GetVal(), fx->mSizeEnd.GetVal(), fx->mSizeParm.GetVal(),
			fx->mLengthStart.GetVal(), fx->mLengthEnd.GetVal(), fx->mLengthParm.GetVal(),
			fx->mAlphaStart.GetVal(), fx->mAlphaEnd.GetVal(), fx->mAlphaParm.GetVal(),
			sRGB, eRGB, fx->mRGBParm.GetVal(),
			fx->mMin, fx->mMax, fx->mElasticity.GetVal(),
			fx->mDeathFxHandles.GetHandle(), fx->mImpactFxHandles.GetHandle(),
			fx->mLife.GetVal(), fx->mMediaHandles.GetHandle(), flags);
		break;

		//---------
	case Sound:
		//---------

		if (gEffectsInPortal)
		{
			//could orient this anyway for panning, but eh. It's going to appear to the player in the sky the same place no matter what, so just make it a local sound.
			theFxHelper.PlayLocalSound(fx->mMediaHandles.GetHandle(), CHAN_AUTO);
		}
		else
		{
			// bolted sounds actually play on the client....
			theFxHelper.PlaySound(nullptr, client_id, CHAN_WEAPON, fx->mMediaHandles.GetHandle());
		}
		break;
		//---------
	case Light:
		//---------

		// don't much care if the light stays bolted...so just add it.
		if (client_id >= 0 && client_id < ENTITYNUM_WORLD)
		{
			// ..um, ok.....
			const centity_t* cent = &cg_entities[client_id];

			if (cent && cent->gent && cent->gent->client)
			{
				FX_AddLight(cent->gent->client->renderInfo.muzzlePoint, fx->mSizeStart.GetVal(), fx->mSizeEnd.GetVal(),
					fx->mSizeParm.GetVal(),
					sRGB, eRGB, fx->mRGBParm.GetVal(),
					fx->mLife.GetVal(), fx->mFlags);
			}
		}
		break;

		//---------
	case CameraShake:
		//---------

		if (client_id >= 0 && client_id < ENTITYNUM_WORLD)
		{
			// ..um, ok.....
			const centity_t* cent = &cg_entities[client_id];

			if (cent && cent->gent && cent->gent->client)
			{
				theFxHelper.CameraShake(cent->gent->currentOrigin, fx->mElasticity.GetVal(), fx->mRadius.GetVal(),
					fx->mLife.GetVal());
			}
		}
		break;

	default:
		break;
	}

	// Track when we need to clean ourselves up if we are a copy
	if (fx->mCopy)
	{
		fx->mRefCount--;

		if (fx->mRefCount <= 0)
		{
			delete fx;
		}
	}
}

//------------------------------------------------------
// PlayEffect
//	Handles scheduling an effect so all the components
//	happen at the specified time.  Uses the specified axis
//
// Input:
//	Effect id, the origin, and axis.
//	Optional boltInfo (defaults to -1)
//  Optional entity number to be used by a cheap entity origin bolt (defaults to -1)
//
// Return:
//	none
//------------------------------------------------------
void CFxScheduler::PlayEffect(const int id, vec3_t origin, vec3_t axis[3], const int boltInfo, const int entNum,
	const bool isPortal, const int iLoopTime, const bool isRelative)
{
	int delay = 0;
	float factor = 0.0f;
#else
		const float percent = flrand(0.0f, 1.0f);

		VectorSet(outStartRGB, fx->mRedStart.GetVal(percent), fx->mGreenStart.GetVal(percent),
			fx->mBlueStart.GetVal(percent));
		VectorSet(outEndRGB, fx->mRedEnd.GetVal(percent), fx->mGreenEnd.GetVal(percent), fx->mBlueEnd.GetVal(percent));
	}
	else
	{
		VectorSet(outStartRGB, fx->mRedStart.GetVal(), fx->mGreenStart.GetVal(), fx->mBlueStart.GetVal());
		VectorSet(outEndRGB, fx->mRedEnd.GetVal(), fx->mGreenEnd.GetVal(), fx->mBlueEnd.GetVal());
	}
}

//------------------------------------------------------
// PlayEffect
//	Handles scheduling an effect so all the components
//	happen at the specified time.  Uses the specified axis
//
// Input:
//	Effect id, the origin, and axis.
//	Optional boltInfo (defaults to -1)
//  Optional entity number to be used by a cheap entity origin bolt (defaults to -1)
//
// Return:
//	none
//------------------------------------------------------
void CFxScheduler::PlayEffect(const int id, vec3_t origin, matrix3_t axis, const int boltInfo, CGhoul2Info_v* ghoul2,
	const int fxParm /*-1*/, const int vol, const int rad, const bool isPortal/*false*/,
	const int iLoopTime/*0*/, const bool isRelative)
{
	SEffectTemplate* fx = nullptr;
	CPrimitiveTemplate* prim = nullptr;
	int count = 0;
	int delay = 0;
	float factor = 0.0f, fxscale = 0.0f;
#endif
	bool forceScheduling = false;

	if (id < 1 || id >= FX_MAX_EFFECTS || !mEffectTemplates[id].mInUse)
	{
		// Now you've done it!
		ReportPlayEffectError(id);
		return;
	}

#ifdef SP_GAME
	// Don't bother scheduling the effect if the system is currently frozen
	if (fx_freeze.integer)
	{
		return;
	}

	int modelNum = 0, boltNum = -1;
	int entityNum = entNum;

	if (boltInfo > 0)
	{
#else
#ifdef _DEBUG
	// Don't bother scheduling the effect if the system is currently frozen
	if (fx_freeze->integer)
	{
		return;
	}
#endif

	int modelNum = 0, boltNum = -1;
	int entityNum = -1;

	// (2026-12-22) 0 is a bolt too: entity 0, model 0, bolt 0 (G2API_AttachEnt) - the first player of a server. It was taken
	// for "not bolted", the effect was made at once with the axis a bolted effect does not have, and the game crashed (Dark
	// Stasis). A bolted effect comes with its ghoul2
	if (boltInfo > 0 || boltInfo == 0 && ghoul2)
	{
#endif
		// extract the wraith ID from the bolt info
		modelNum = boltInfo >> MODEL_SHIFT & MODEL_AND;
		boltNum = boltInfo >> BOLT_SHIFT & BOLT_AND;
		entityNum = boltInfo >> ENTITY_SHIFT & ENTITY_AND;

		// We always force ghoul bolted objects to be scheduled so that they don't play right away.
		forceScheduling = true;

		if (iLoopTime) //0 = not looping, 1 for infinite, else duration
		{
			//store off the id to reschedule every frame
#ifdef SP_GAME
			ScheduleLoopedEffect(id, boltInfo, isPortal, iLoopTime, isRelative);
		}
	}

	// Get the effect.
	SEffectTemplate* fx = &mEffectTemplates[id];

	// Loop through the primitives and schedule each bit
	for (int i = 0; i < fx->mPrimitiveCount; i++)
	{
		CPrimitiveTemplate* prim = fx->mPrimitives[i];

		if (prim->mCullRange)
		{
			if (DistanceSquared(origin, cg.refdef.vieworg) > prim->mCullRange) // cull range has already been squared
			{
				// is too far away, so don't add this primitive group
				continue;
			}
		}

		const int count = prim->mSpawnCount.GetRoundedVal();
#else
			ScheduleLoopedEffect(id, boltInfo, ghoul2, !!isPortal, iLoopTime, isRelative);
		}
	}

	matrix3_t upAxis = { { 0, 0, 1 }, { 1, 0, 0 }, { 0, 1, 0 } };
	if (!axis)
	{
		axis = upAxis; // (never without one)
	}

	// Get the effect.
	fx = &mEffectTemplates[id];

#ifndef FINAL_BUILD
	if (fx_debug->integer == 2)
	{
		Com_Printf("> %s\n", fx->mEffectName);
	}
#endif

	// Loop through the primitives and schedule each bit
	for (int i = 0; i < fx->mPrimitiveCount; i++)
	{
		totalPrimitives++;
		prim = fx->mPrimitives[i];

		prim->mSoundRadius = rad;
		prim->mSoundVolume = vol;

		if (prim->mCullRange)
		{
			if (DistanceSquared(origin, theFxHelper.refdef->vieworg) > prim->mCullRange)
				// cullrange gets squared on load
			{
				// is too far away
				continue;
			}
		}

		// Scale the particles based on the countscale factor.  Never, ever scale the particles upwards, however.
		fxscale = fx_countScale->value;
		if (fxscale > 1.0)
		{
			fxscale = 1.0;
		}
		// Only use scalability if there is a range
		// Temp fix until I have time to reweight all the scalability files
		if (fabsf(prim->mSpawnCount.GetMax() - prim->mSpawnCount.GetMin()) > 1.0f)
		{
			count = Round(prim->mSpawnCount.GetVal() * fxscale);
		}
		else
		{
			count = Round(prim->mSpawnCount.GetVal());
		}
		// Make sure we have at least one particle after scaling
		if (prim->mSpawnCount.GetMin() >= 1.0f && count < 1)
		{
			count = 1;
		}
#endif

		if (prim->mCopy)
		{
			// If we are a copy, we need to store a "how many references count" so that we
			//	can keep the primitive template around for the correct amount of time.
			prim->mRefCount = count;
		}

		if (prim->mSpawnFlags & FX_EVEN_DISTRIBUTION)
		{
#ifdef SP_GAME
			factor = fabs(prim->mSpawnDelay.GetMax() - prim->mSpawnDelay.GetMin()) / static_cast<float>(count);
		}

		// Schedule the random number of bits
		for (int t = 0; t < count; t++)
		{
#else
			factor = abs(prim->mSpawnDelay.GetMax() - prim->mSpawnDelay.GetMin()) / static_cast<float>(count);
		}

		// Schedule the random number of bits
		for (int t = 0; t < count; t++)
		{
			totalEffects++;
#endif
			if (prim->mSpawnFlags & FX_EVEN_DISTRIBUTION)
			{
				delay = t * factor;
			}
			else
			{
				delay = prim->mSpawnDelay.GetVal();
			}

			// if the delay is so small, we may as well just create this bit right now
			if (delay < 1 && !forceScheduling && !isPortal)
			{
#ifdef SP_GAME
				if (boltInfo == -1 && entNum != -1)
				{
					// Find out where the entity currently is
					CreateEffect(prim, cg_entities[entNum].lerpOrigin, axis, -delay);
				}
				else
				{
					CreateEffect(prim, origin, axis, -delay);
#else
				if (boltInfo == -1 && entityNum != -1)
				{
					// Find out where the entity currently is
					const auto data = reinterpret_cast<TCGVectorData*>(cl.mSharedMemory);

					data->mEntityNum = entityNum;
					CGVM_GetLerpOrigin();
					CreateEffect(prim, data->mPoint, axis, -delay, fxParm);
				}
				else
				{
					CreateEffect(prim, origin, axis, -delay, fxParm);
#endif
				}
			}
			else
			{
				SScheduledEffect* sfx = mScheduledEffectsPool.Alloc();

				if (sfx == nullptr)
				{
					Com_Error(ERR_DROP, "ERROR: Failed to allocate EFX from memory pool.");
				}

				sfx->mStartTime = theFxHelper.mTime + delay;
				sfx->mpTemplate = prim;
#ifdef SP_GAME
				sfx->mClientID = -1;
				sfx->mIsRelative = isRelative;
				sfx->mEntNum = entityNum; //ent if bolted, else -1 for none, or -2 for _Immersion client 0
#else
				sfx->mIsRelative = isRelative;
#endif

				sfx->mPortalEffect = isPortal;

				if (boltInfo == -1)
				{
#ifdef SP_GAME
					if (entNum == -1)
					{
						// we aren't bolting, so make sure the spawn system knows this by putting -1's in these fields
						sfx->mBoltNum = -1;
#else
					sfx->ghoul2 = nullptr;
					if (entityNum == -1)
					{
						// we aren't bolting, so make sure the spawn system knows this by putting -1's in these fields
						sfx->mBoltNum = -1;
						sfx->mEntNum = ENTITYNUM_NONE;
#endif
						sfx->mModelNum = 0;

						if (origin)
						{
							VectorCopy(origin, sfx->mOrigin);
						}
						else
						{
							VectorClear(sfx->mOrigin);
						}

						AxisCopy(axis, sfx->mAxis);
					}
					else
					{
						// we are doing bolting onto the origin of the entity, so use a cheaper method
						sfx->mBoltNum = -1;
#ifndef SP_GAME
						sfx->mEntNum = entityNum;
#endif
						sfx->mModelNum = 0;

						AxisCopy(axis, sfx->mAxis);
					}
				}
				else
				{
					// we are bolting, so store the extra info
					sfx->mBoltNum = boltNum;
#ifdef SP_GAME
					sfx->mModelNum = modelNum;
#else
					sfx->mEntNum = entityNum;
					sfx->mModelNum = modelNum;
					sfx->ghoul2 = ghoul2;
#endif

					// Also, the ghoul bolt may not be around yet, so delay the creation one frame
					sfx->mStartTime++;
				}

				mFxSchedule.push_front(sfx);
			}
		}
	}

	// We track effect templates and primitive templates separately.
	if (fx->mCopy)
	{
		// We don't use dynamic memory allocation, so just mark us as dead
		fx->mInUse = false;
	}
}

#ifdef SP_GAME
//------------------------------------------------------
// PlayEffect
//	Handles scheduling an effect so all the components
//	happen at the specified time.  Applies a default up
//	axis.
//
// Input:
//	Effect file name and the origin
//
// Return:
//	none
//------------------------------------------------------
void CFxScheduler::PlayEffect(const char* file, vec3_t origin, const bool isPortal)
{
	char sfile[MAX_QPATH] = {};
#else
//------------------------------------------------------
// PlayEffect
//	Handles scheduling an effect so all the components
//	happen at the specified time.  Applies a default up
//	axis.
//
// Input:
//	Effect file name and the origin
//
// Return:
//	none
//------------------------------------------------------
/*
void CFxScheduler::PlayEffect( const char *file, vec3_t origin, int vol, int rad )
{
	char	sfile[MAX_QPATH];

	// Get an extenstion stripped version of the file
	COM_StripExtension( file, sfile, sizeof(sfile) );

	PlayEffect( mEffectIDs[sfile], origin, vol, rad );
}
*/
//------------------------------------------------------
// PlayEffect
//	Handles scheduling an effect so all the components
//	happen at the specified time.  Takes a forward vector
//	and uses this to complete the axis field.
//
// Input:
//	Effect file name, the origin, and a forward vector
//
// Return:
//	none
//------------------------------------------------------
void CFxScheduler::PlayEffect(const char* file, vec3_t origin, vec3_t forward, const int vol, const int rad)
{
	char sfile[MAX_QPATH];
#endif

	// Get an extenstion stripped version of the file
	COM_StripExtension(file, sfile, sizeof sfile);

#ifdef SP_GAME
	PlayEffect(mEffectIDs[sfile], origin, isPortal);

#ifndef FINAL_BUILD
	if (mEffectIDs[sfile] == 0)
	{
		theFxHelper.Print("CFxScheduler::PlayEffect unregistered/non-existent effect: %s\n", file);
	}
#endif
}

//------------------------------------------------------
// PlayEffect
//	Handles scheduling an effect so all the components
//	happen at the specified time.  Takes a forward vector
//	and uses this to complete the axis field.
//
// Input:
//	Effect file name, the origin, and a forward vector
//
// Return:
//	none
//------------------------------------------------------
void CFxScheduler::PlayEffect(const char* file, vec3_t origin, vec3_t forward, const bool isPortal)
{
	char sfile[MAX_QPATH] = {};

	// Get an extenstion stripped version of the file
	COM_StripExtension(file, sfile, sizeof sfile);

	PlayEffect(mEffectIDs[sfile], origin, forward, isPortal);

#ifndef FINAL_BUILD
	if (mEffectIDs[sfile] == 0)
	{
		theFxHelper.Print("CFxScheduler::PlayEffect unregistered/non-existent effect: %s\n", file);
	}
#endif
}
#else
	PlayEffect(mEffectIDs[sfile], origin, forward, vol, rad);
}

//------------------------------------------------------
// AddScheduledEffects
//	Handles determining if a scheduled effect should
//	be created or not.  If it should it handles converting
//	the template effect into a real one.
//
// Input:
//	none
//
// Return:
//	none
//------------------------------------------------------
bool gEffectsInPortal = qfalse;
#endif

//------------------------------------------------------
// AddScheduledEffects
//	Handles determining if a scheduled effect should
//	be created or not.  If it should it handles converting
//	the template effect into a real one.
//
// Input:
//	boolean portal (true when adding effects to be drawn in the skyportal)
//
// Return:
//	none
//------------------------------------------------------
void CFxScheduler::AddScheduledEffects(const bool portal)
{
#ifdef SP_GAME
	int oldEntNum = -1;
	int old_bolt_index = -1;
	int old_model_num = -1;
#else
	TScheduledEffect::iterator next;
	int oldEntNum = -1, old_bolt_index = -1, old_model_num = -1;
#endif
	qboolean does_bolt_exist = qfalse;

	if (portal)
	{
#ifdef SP_GAME
		gEffectsInPortal = qtrue;
	}
	else
	{
		PROFILE_ZONE("FX: looped effects");
#else
		gEffectsInPortal = true;
	}
	else
	{
#endif
		AddLoopedEffects();
	}

	for (auto itr = mFxSchedule.begin(); itr != mFxSchedule.end(); /* nothing */)
	{
		SScheduledEffect* effect = *itr;

		if (portal == effect->mPortalEffect &&
			effect->mStartTime <= theFxHelper.mTime)
		{
#ifdef SP_GAME
			// ------------------------------------------------------------
			// CLIENT-ID EFFECT
			// ------------------------------------------------------------
			if (effect->mClientID >= 0)
			{
				CreateEffect(effect->mpTemplate, effect->mClientID);
			}

			// ------------------------------------------------------------
			// NORMAL EFFECT (no bolt)
			// ------------------------------------------------------------
			else if (effect->mBoltNum == -1)
			{
				if (effect->mEntNum != -1)
				{
					// NOTE: mEntNum is assumed valid here by original code;
					// this path is used for non-bolted effects and typically
					// comes from trusted scheduling.
					CreateEffect(
						effect->mpTemplate,
						cg_entities[effect->mEntNum].lerpOrigin,
						effect->mAxis,
						theFxHelper.mTime - effect->mStartTime);
#else
			//only render portal fx on the skyportal pass and vice versa
			if (effect->mBoltNum == -1)
			{
				// ok, are we spawning a bolt on effect or a normal one?
				if (effect->mEntNum != ENTITYNUM_NONE)
				{
					// Find out where the entity currently is
					const auto data = reinterpret_cast<TCGVectorData*>(cl.mSharedMemory);

					data->mEntityNum = effect->mEntNum;
					CGVM_GetLerpOrigin();
					CreateEffect(effect->mpTemplate,
						data->mPoint, effect->mAxis,
						theFxHelper.mTime - effect->mStartTime);
#endif
				}
				else
				{
					CreateEffect(
						effect->mpTemplate,
						effect->mOrigin,
						effect->mAxis,
						theFxHelper.mTime - effect->mStartTime);
				}
			}

			// ------------------------------------------------------------
			// BOLTED EFFECT
			// ------------------------------------------------------------
			else
			{
#ifdef SP_GAME
				vec3_t axis[3] = {};
				vec3_t origin = {};
#else
				matrix3_t axis;
				vec3_t origin;
#endif

				// Only re-fetch bolt matrix if something changed
				if (effect->mModelNum != old_model_num ||
					effect->mEntNum != oldEntNum ||
					effect->mBoltNum != old_bolt_index)
				{
#ifdef SP_GAME
					does_bolt_exist = qfalse;

					// --------------------------------------------
					// VALIDATE ENTITY INDEX
					// --------------------------------------------
					if (effect->mEntNum < 0 || effect->mEntNum >= MAX_GENTITIES)
					{
						gi.Printf(
							"CFxScheduler::AddScheduledEffects: invalid entNum %d (max %d)\n",
							effect->mEntNum, MAX_GENTITIES);
					}
					else
					{
						const centity_t& cent = cg_entities[effect->mEntNum];

						if (cent.gent != NULL && cent.gent->ghoul2.IsValid() == qtrue)
						{
							const int modelNum = effect->mModelNum;

							if (modelNum >= 0 && modelNum < cent.gent->ghoul2.size())
							{
								if (cent.gent->ghoul2[modelNum].mModelindex >= 0)
								{
									does_bolt_exist = (theFxHelper.GetOriginAxisFromBolt(
										cent,
										modelNum,
										effect->mBoltNum,
										origin,
										axis) != 0)
										? qtrue
										: qfalse;
								}
							}
						}
					}
#endif

					old_model_num = effect->mModelNum;
					oldEntNum = effect->mEntNum;
					old_bolt_index = effect->mBoltNum;

#ifdef SP_GAME
				}

				// Only spawn if bolt exists
				if (does_bolt_exist == qtrue)
				{
					if (effect->mIsRelative == qtrue)
					{
						CreateEffect(
							effect->mpTemplate,
							vec3_origin,
							axis,
							0,
							effect->mEntNum,
							effect->mModelNum,
							effect->mBoltNum);
#else
					does_bolt_exist = theFxHelper.GetOriginAxisFromBolt(effect->ghoul2, effect->mEntNum,
						effect->mModelNum, effect->mBoltNum, origin,
						axis);
				}

				// only do this if we found the bolt
				if (does_bolt_exist)
				{
					if (effect->mIsRelative)
					{
						CreateEffect(effect->mpTemplate,
							origin, axis, 0, -1,
							effect->ghoul2, effect->mEntNum, effect->mModelNum, effect->mBoltNum);
#endif
					}
					else
					{
						CreateEffect(
							effect->mpTemplate,
							origin,
							axis,
							theFxHelper.mTime - effect->mStartTime);
					}
				}
			}

			mScheduledEffectsPool.Free(effect);
			itr = mFxSchedule.erase(itr);
		}
		else
		{
			++itr;
		}
	}

	// Add all active effects into the scene
#ifdef SP_GAME
	FX_Add(portal);

	gEffectsInPortal = qfalse;
}

//------------------------------------------------------
// CreateEffect
//	Creates the specified fx taking into account the
//	multitude of different ways it could be spawned.
//
// Input:
//	template used to build the effect, desired effect origin,
//	desired orientation and how late the effect is so that
//	it can be moved to the correct spot
//
// Return:
//	none
//------------------------------------------------------
void CFxScheduler::CreateEffect(CPrimitiveTemplate* fx, const vec3_t origin, vec3_t axis[3], const int lateTime,
	const int client_id,
	const int modelNum, const int boltNum)
{
	vec3_t org = {}, org2 = {}, temp = {},
		vel = {}, accel = {},
		sRGB = {}, eRGB = {},
		ang = {}, angDelta = {},
		ax[3] = {};
	trace_t tr;
#else
	FX_Add(!!portal);

	gEffectsInPortal = false;
}

bool CFxScheduler::Add2DEffect(const float x, const float y, const float w, const float h, vec4_t color,
	const qhandle_t shaderHandle)
{
	// need some sort of scale here because the effect was created using world units, not pixels

	if (mNextFree2DEffect < FX_MAX_2DEFFECTS)
	{
		constexpr float fxScale2D = 10.0f;
		m2DEffects[mNextFree2DEffect].mScreenX = x;
		m2DEffects[mNextFree2DEffect].mScreenY = y;
		m2DEffects[mNextFree2DEffect].mWidth = w * fxScale2D;
		m2DEffects[mNextFree2DEffect].mHeight = h * fxScale2D;
		VectorCopy4(color, m2DEffects[mNextFree2DEffect].mColor);
		m2DEffects[mNextFree2DEffect].mShaderHandle = shaderHandle;

		mNextFree2DEffect++;
		return true;
	}
	return false;
}

void CFxScheduler::Draw2DEffects(const float screenXScale, const float screenYScale)
{
	for (int i = 0; i < mNextFree2DEffect; i++)
	{
		float x = m2DEffects[i].mScreenX;
		float y = m2DEffects[i].mScreenY;
		float w = m2DEffects[i].mWidth;
		float h = m2DEffects[i].mHeight;

		x *= screenXScale;
		w *= screenXScale;
		y *= screenYScale;
		h *= screenYScale;

		//allow 2d effect coloring?
		re->DrawStretchPic(x - w * 0.5f, y - h * 0.5f, w, h, 0, 0, 1, 1, /*m2DEffects[i].mColor,*/
			m2DEffects[i].mShaderHandle);
	}
	// now that all 2D effects have been drawn we can consider the entire array to be free
	mNextFree2DEffect = 0;
}

//------------------------------------------------------
// CreateEffect
//	Creates the specified fx taking into account the
//	multitude of different ways it could be spawned.
//
// Input:
//	template used to build the effect, desired effect origin,
//	desired orientation and how late the effect is so that
//	it can be moved to the correct spot
//
// Return:
//	none
//------------------------------------------------------
void CFxScheduler::CreateEffect(CPrimitiveTemplate* fx, const vec3_t origin, matrix3_t axis, const int lateTime,
	const int fxParm /*-1*/, CGhoul2Info_v* ghoul2, const int entNum, const int modelNum,
	const int boltNum)
{
	vec3_t org, org2, temp,
		vel, accel,
		sRGB, eRGB,
		ang, angDelta,
		ax[3];
#endif
	int emitterModel = 0;

	// We may modify the axis, so make a work copy
	AxisCopy(axis, ax);

	int flags = fx->mFlags;
#ifdef SP_GAME
	if (client_id >= 0 && modelNum >= 0 && boltNum >= 0)
	{
		//since you passed in these values, mark as relative to use them
		flags |= FX_RELATIVE;
#else
	if (ghoul2 != nullptr && modelNum >= 0 && boltNum >= 0)
	{
		//since you passed in these values, mark as relative to use them if it is supported
		switch (fx->mType)
		{
		case Particle:
		case Line:
		case Tail:
		case Electricity:
		case Cylinder:
		case Emitter:
		case OrientedParticle:
		case Light:
			flags |= FX_RELATIVE;
			break;
		case Decal:
		case FxRunner:
		case ScreenFlash:
			//not supported yet
		case Sound:
		case CameraShake:
			//does not work bolted
			break;
		default:
			break;
		}
#endif
	}

	if (fx->mSpawnFlags & FX_RAND_ROT_AROUND_FWD)
	{
#ifdef SP_GAME
		RotatePointAroundVector(ax[1], ax[0], axis[1], Q_flrand(0.0f, 1.0f) * 360.0f);
#else
		RotatePointAroundVector(ax[1], ax[0], axis[1], flrand(0.0f, 360.0f));
#endif
		CrossProduct(ax[0], ax[1], ax[2]);
	}

	// Origin calculations
	//-------------------------------------
	if (fx->mSpawnFlags & FX_CHEAP_ORG_CALC || flags & FX_RELATIVE)
	{
		// let's take the easy way out
		VectorSet(org, fx->mOrigin1X.GetVal(), fx->mOrigin1Y.GetVal(), fx->mOrigin1Z.GetVal());
	}
	else
	{
		// time for some extra work
		VectorScale(ax[0], fx->mOrigin1X.GetVal(), org);
		VectorMA(org, fx->mOrigin1Y.GetVal(), ax[1], org);
		VectorMA(org, fx->mOrigin1Z.GetVal(), ax[2], org);
	}

#ifdef SP_GAME
	// We always add our calculated offset to the passed in origin...
	VectorAdd(org, origin, org);

	// Now, we may need to calc a point on a sphere/ellipsoid/cylinder/disk and add that to it
	//----------------------------------------------------------------
	if (fx->mSpawnFlags & FX_ORG_ON_SPHERE)
	{
		const float x = DEG2RAD(Q_flrand(0.0f, 1.0f) * 360.0f);
		const float y = DEG2RAD(Q_flrand(0.0f, 1.0f) * 180.0f);
#else
	// We always add our calculated offset to the passed in origin, unless relative!
	if (!(flags & FX_RELATIVE))
	{
		VectorAdd(org, origin, org);
	}
	// Now, we may need to calc a point on a sphere/ellipsoid/cylinder/disk and add that to it
	//----------------------------------------------------------------
	if (fx->mSpawnFlags & FX_ORG_ON_SPHERE)
	{
		const float x = DEG2RAD(flrand(0.0f, 360.0f));
		const float y = DEG2RAD(flrand(0.0f, 180.0f));
#endif

		const float width = fx->mRadius.GetVal();
		const float height = fx->mHeight.GetVal();

		// calculate point on ellipse
		VectorSet(temp, sin(x) * width * sin(y), cos(x) * width * sin(y), cos(y) * height);
		VectorAdd(org, temp, org);

		if (fx->mSpawnFlags & FX_AXIS_FROM_SPHERE)
		{
			// well, we will now override the axis at the users request
			VectorNormalize2(temp, ax[0]);
			MakeNormalVectors(ax[0], ax[1], ax[2]);
		}
	}
	else if (fx->mSpawnFlags & FX_ORG_ON_CYLINDER)
	{
#ifdef SP_GAME
		vec3_t pt = {};
#else
		vec3_t pt;
#endif

		// set up our point, then rotate around the current direction to.  Make unrotated cylinder centered around 0,0,0
		VectorScale(ax[1], fx->mRadius.GetVal(), pt);
#ifdef SP_GAME
		VectorMA(pt, Q_flrand(-1.0f, 1.0f) * 0.5f * fx->mHeight.GetVal(), ax[0], pt);
		RotatePointAroundVector(temp, ax[0], pt, Q_flrand(0.0f, 1.0f) * 360.0f);
#else
		VectorMA(pt, flrand(-1.0f, 1.0f) * 0.5f * fx->mHeight.GetVal(), ax[0], pt);
		RotatePointAroundVector(temp, ax[0], pt, flrand(0.0f, 360.0f));
#endif

		VectorAdd(org, temp, org);

		if (fx->mSpawnFlags & FX_AXIS_FROM_SPHERE)
		{
			vec3_t up = { 0, 0, 1 };

			// well, we will now override the axis at the users request
			VectorNormalize2(temp, ax[0]);

			if (ax[0][2] == 1.0f)
			{
				// readjust up
				VectorSet(up, 0, 1, 0);
			}

			CrossProduct(up, ax[0], ax[1]);
			CrossProduct(ax[0], ax[1], ax[2]);
		}
	}

#ifndef SP_GAME
	if (fx->mType == OrientedParticle)
	{
		//bolted oriented particles use origin2 as an angular rotation offset...
		if (flags & FX_RELATIVE)
		{
			VectorSet(ax[0], fx->mOrigin2X.GetVal(), fx->mOrigin2Y.GetVal(), fx->mOrigin2Z.GetVal());
		}
	}
#endif

	// There are only a few types that really use velocity and acceleration, so do extra work for those types
	//--------------------------------------------------------------------------------------------------------
	if (fx->mType == Particle || fx->mType == OrientedParticle || fx->mType == Tail || fx->mType == Emitter)
	{
		// Velocity calculations
		//-------------------------------------
		if (fx->mSpawnFlags & FX_VEL_IS_ABSOLUTE || flags & FX_RELATIVE)
		{
			VectorSet(vel, fx->mVelX.GetVal(), fx->mVelY.GetVal(), fx->mVelZ.GetVal());
		}
		else
		{
			// bah, do some extra work to coerce it
			VectorScale(ax[0], fx->mVelX.GetVal(), vel);
			VectorMA(vel, fx->mVelY.GetVal(), ax[1], vel);
			VectorMA(vel, fx->mVelZ.GetVal(), ax[2], vel);
		}

#ifndef SP_GAME
		//-------------------------------------
		if (fx->mSpawnFlags & FX_AFFECTED_BY_WIND)
		{
			/*rjr			vec3_t wind;

						// wind is affecting us, so modify our initial velocity.  ideally, we would update throughout our lives, but this is easier
						CL_GetWindVector( wind );
						VectorMA( vel, fx->mWindModifier.GetVal() * 0.01f, wind, vel );
						*/
		}
#endif

		// Acceleration calculations
		//-------------------------------------
		if (fx->mSpawnFlags & FX_ACCEL_IS_ABSOLUTE || flags & FX_RELATIVE)
		{
			VectorSet(accel, fx->mAccelX.GetVal(), fx->mAccelY.GetVal(), fx->mAccelZ.GetVal());
		}
		else
		{
			VectorScale(ax[0], fx->mAccelX.GetVal(), accel);
			VectorMA(accel, fx->mAccelY.GetVal(), ax[1], accel);
			VectorMA(accel, fx->mAccelZ.GetVal(), ax[2], accel);
		}

		// Gravity is completely decoupled from acceleration since it is __always__ absolute
		// NOTE: I only effect Z ( up/down in the Quake world )
		accel[2] += fx->mGravity.GetVal();

		// There may be a lag between when the effect should be created and when it actually gets created.
		//	Since we know what the discrepancy is, we can attempt to compensate...
		if (lateTime > 0)
		{
			// Calc the time differences
			const float ftime = lateTime * 0.001f;
			const float time2 = ftime * ftime * 0.5f;

			VectorMA(vel, ftime, accel, vel);

			// Predict the new position
			for (int i = 0; i < 3; i++)
			{
				org[i] = org[i] + ftime * vel[i] + time2 * vel[i];
			}
		}
	} // end moving types

	// Line type primitives work with an origin2, so do the extra work for them
	//--------------------------------------------------------------------------
	if (fx->mType == Line || fx->mType == Electricity)
	{
		// We may have to do a trace to find our endpoint
		if (fx->mSpawnFlags & FX_ORG2_FROM_TRACE)
		{
#ifndef SP_GAME
			trace_t tr;
#endif
			VectorMA(org, FX_MAX_TRACE_DIST, ax[0], temp);

			if (fx->mSpawnFlags & FX_ORG2_IS_OFFSET)
			{
				// add a random flair to the endpoint...note: org2 will have to be pretty large to affect this much
				// we also do this pre-trace as opposed to post trace since we may have to render an impact effect
				//	and we will want the normal at the exact endpos...
				if (fx->mSpawnFlags & FX_CHEAP_ORG2_CALC || flags & FX_RELATIVE)
				{
					VectorSet(org2, fx->mOrigin2X.GetVal(), fx->mOrigin2Y.GetVal(), fx->mOrigin2Z.GetVal());
					VectorAdd(org2, temp, temp);
				}
				else
				{
					// I can only imagine a few cases where you might want to do this...
					VectorMA(temp, fx->mOrigin2X.GetVal(), ax[0], temp);
					VectorMA(temp, fx->mOrigin2Y.GetVal(), ax[1], temp);
					VectorMA(temp, fx->mOrigin2Z.GetVal(), ax[2], temp);
				}
			}

#ifdef SP_GAME
			theFxHelper.Trace(&tr, org, nullptr, nullptr, temp, -1, CONTENTS_SOLID | CONTENTS_SHOTCLIP); //MASK_SHOT );

			if (tr.startsolid || tr.allsolid)
			{
				VectorCopy(org, org2); // this is not a very good solution
			}
			else
			{
				VectorCopy(tr.endpos, org2);
			}
#else
			theFxHelper.Trace(tr, org, nullptr, nullptr, temp, -1, MASK_SOLID);

			VectorCopy(tr.endpos, org2);
#endif

			if (fx->mSpawnFlags & FX_TRACE_IMPACT_FX)
			{
				PlayEffect(fx->mImpactFxHandles.GetHandle(), org2, tr.plane.normal);
			}
		}
		else
		{
			if (fx->mSpawnFlags & FX_CHEAP_ORG2_CALC || flags & FX_RELATIVE)
			{
				VectorSet(org2, fx->mOrigin2X.GetVal(), fx->mOrigin2Y.GetVal(), fx->mOrigin2Z.GetVal());
			}
			else
			{
				VectorScale(ax[0], fx->mOrigin2X.GetVal(), org2);
				VectorMA(org2, fx->mOrigin2Y.GetVal(), ax[1], org2);
				VectorMA(org2, fx->mOrigin2Z.GetVal(), ax[2], org2);
#ifndef SP_GAME
			}
			if (!(flags & FX_RELATIVE))
			{
#endif

				VectorAdd(org2, origin, org2);
			}
		}
	} // end special org2 types

	// handle RGB color, but only for types that will use it
	//---------------------------------------------------------------------------
	if (fx->mType != Sound && fx->mType != FxRunner && fx->mType != CameraShake)
	{
#ifdef SP_GAME
		if (fx->mSpawnFlags & FX_RGB_COMPONENT_INTERP)
		{
			const float perc = Q_flrand(0.0f, 1.0f);

			VectorSet(sRGB, fx->mRedStart.GetVal(perc), fx->mGreenStart.GetVal(perc), fx->mBlueStart.GetVal(perc));
			VectorSet(eRGB, fx->mRedEnd.GetVal(perc), fx->mGreenEnd.GetVal(perc), fx->mBlueEnd.GetVal(perc));
		}
		else
		{
			VectorSet(sRGB, fx->mRedStart.GetVal(), fx->mGreenStart.GetVal(), fx->mBlueStart.GetVal());
			VectorSet(eRGB, fx->mRedEnd.GetVal(), fx->mGreenEnd.GetVal(), fx->mBlueEnd.GetVal());
		}
	}

	// Now create the appropriate effect entity
	//------------------------
	switch (fx->mType)
	{
		//---------
	case Particle:
		//---------

		FX_AddParticle(client_id, org, vel, accel, fx->mGravity.GetVal(),
			fx->mSizeStart.GetVal(), fx->mSizeEnd.GetVal(), fx->mSizeParm.GetVal(),
			fx->mAlphaStart.GetVal(), fx->mAlphaEnd.GetVal(), fx->mAlphaParm.GetVal(),
			sRGB, eRGB, fx->mRGBParm.GetVal(),
			fx->mRotation.GetVal(), fx->mRotationDelta.GetVal(),
			fx->mMin, fx->mMax, fx->mElasticity.GetVal(),
			fx->mDeathFxHandles.GetHandle(), fx->mImpactFxHandles.GetHandle(),
			fx->mLife.GetVal(), fx->mMediaHandles.GetHandle(), flags, modelNum, boltNum);
		break;

		//---------
	case Line:
		//---------

		FX_AddLine(client_id, org, org2,
			fx->mSizeStart.GetVal(), fx->mSizeEnd.GetVal(), fx->mSizeParm.GetVal(),
			fx->mAlphaStart.GetVal(), fx->mAlphaEnd.GetVal(), fx->mAlphaParm.GetVal(),
			sRGB, eRGB, fx->mRGBParm.GetVal(),
			fx->mLife.GetVal(), fx->mMediaHandles.GetHandle(), fx->mImpactFxHandles.GetHandle(), flags, modelNum,
			boltNum);
		break;

		//---------
	case Tail:
		//---------

		FX_AddTail(client_id, org, vel, accel,
			fx->mSizeStart.GetVal(), fx->mSizeEnd.GetVal(), fx->mSizeParm.GetVal(),
			fx->mLengthStart.GetVal(), fx->mLengthEnd.GetVal(), fx->mLengthParm.GetVal(),
			fx->mAlphaStart.GetVal(), fx->mAlphaEnd.GetVal(), fx->mAlphaParm.GetVal(),
			sRGB, eRGB, fx->mRGBParm.GetVal(),
			fx->mMin, fx->mMax, fx->mElasticity.GetVal(),
			fx->mDeathFxHandles.GetHandle(), fx->mImpactFxHandles.GetHandle(),
			fx->mLife.GetVal(), fx->mMediaHandles.GetHandle(), flags, modelNum, boltNum);
		break;

		//----------------
	case Electricity:
		//----------------

		FX_AddElectricity(client_id, org, org2,
			fx->mSizeStart.GetVal(), fx->mSizeEnd.GetVal(), fx->mSizeParm.GetVal(),
			fx->mAlphaStart.GetVal(), fx->mAlphaEnd.GetVal(), fx->mAlphaParm.GetVal(),
			sRGB, eRGB, fx->mRGBParm.GetVal(),
			fx->mElasticity.GetVal(), fx->mLife.GetVal(), fx->mMediaHandles.GetHandle(), flags, modelNum,
			boltNum);
		break;

		//---------
	case Cylinder:
		//---------

		FX_AddCylinder(client_id, org, ax[0],
			fx->mSizeStart.GetVal(), fx->mSizeEnd.GetVal(), fx->mSizeParm.GetVal(),
			fx->mSize2Start.GetVal(), fx->mSize2End.GetVal(), fx->mSize2Parm.GetVal(),
			fx->mLengthStart.GetVal(), fx->mLengthEnd.GetVal(), fx->mLengthParm.GetVal(),
			fx->mAlphaStart.GetVal(), fx->mAlphaEnd.GetVal(), fx->mAlphaParm.GetVal(),
			sRGB, eRGB, fx->mRGBParm.GetVal(),
			fx->mLife.GetVal(), fx->mMediaHandles.GetHandle(), flags, modelNum, boltNum);
#else
		GetRGB_Colors(fx, sRGB, eRGB);
	}

	// Now create the appropriate effect entity
	//------------------------
	switch (fx->mType)
	{
		//---------
	case Particle:
		//---------

		FX_AddParticle(org, vel, accel,
			fx->mSizeStart.GetVal(), fx->mSizeEnd.GetVal(), fx->mSizeParm.GetVal(),
			fx->mAlphaStart.GetVal(), fx->mAlphaEnd.GetVal(), fx->mAlphaParm.GetVal(),
			sRGB, eRGB, fx->mRGBParm.GetVal(),
			fx->mRotation.GetVal(), fx->mRotationDelta.GetVal(),
			fx->mMin, fx->mMax, fx->mElasticity.GetVal(),
			fx->mDeathFxHandles.GetHandle(), fx->mImpactFxHandles.GetHandle(),
			fx->mLife.GetVal(), fx->mMediaHandles.GetHandle(), flags, fx->mMatImpactFX, fxParm,
			ghoul2, entNum, modelNum, boltNum);
		break;

		//---------
	case Line:
		//---------

	{
		CLine* line = FX_AddLine(org, org2,
			fx->mSizeStart.GetVal(), fx->mSizeEnd.GetVal(), fx->mSizeParm.GetVal(),
			fx->mAlphaStart.GetVal(), fx->mAlphaEnd.GetVal(), fx->mAlphaParm.GetVal(),
			sRGB, eRGB, fx->mRGBParm.GetVal(),
			fx->mLife.GetVal(), fx->mMediaHandles.GetHandle(), flags, fx->mMatImpactFX, fxParm,
			ghoul2, entNum, modelNum, boltNum);
		if (line)
		{
			// a traced line's impact effect (SP's, CLine::Update with FX_APPLY_PHYSICS)
			line->SetImpactFxID(fx->mImpactFxHandles.GetHandle());
		}
		break;
	}

	//---------
	case Tail:
		//---------

		FX_AddTail(org, vel, accel,
			fx->mSizeStart.GetVal(), fx->mSizeEnd.GetVal(), fx->mSizeParm.GetVal(),
			fx->mLengthStart.GetVal(), fx->mLengthEnd.GetVal(), fx->mLengthParm.GetVal(),
			fx->mAlphaStart.GetVal(), fx->mAlphaEnd.GetVal(), fx->mAlphaParm.GetVal(),
			sRGB, eRGB, fx->mRGBParm.GetVal(),
			fx->mMin, fx->mMax, fx->mElasticity.GetVal(),
			fx->mDeathFxHandles.GetHandle(), fx->mImpactFxHandles.GetHandle(),
			fx->mLife.GetVal(), fx->mMediaHandles.GetHandle(), flags, fx->mMatImpactFX, fxParm,
			ghoul2, entNum, modelNum, boltNum);
		break;

		//----------------
	case Electricity:
		//----------------

		FX_AddElectricity(org, org2,
			fx->mSizeStart.GetVal(), fx->mSizeEnd.GetVal(), fx->mSizeParm.GetVal(),
			fx->mAlphaStart.GetVal(), fx->mAlphaEnd.GetVal(), fx->mAlphaParm.GetVal(),
			sRGB, eRGB, fx->mRGBParm.GetVal(),
			fx->mElasticity.GetVal(), fx->mLife.GetVal(), fx->mMediaHandles.GetHandle(), flags,
			fx->mMatImpactFX, fxParm,
			ghoul2, entNum, modelNum, boltNum);
		break;

		//---------
	case Cylinder:
		//---------

		FX_AddCylinder(org, ax[0],
			fx->mSizeStart.GetVal(), fx->mSizeEnd.GetVal(), fx->mSizeParm.GetVal(),
			fx->mSize2Start.GetVal(), fx->mSize2End.GetVal(), fx->mSize2Parm.GetVal(),
			fx->mLengthStart.GetVal(), fx->mLengthEnd.GetVal(), fx->mLengthParm.GetVal(),
			fx->mAlphaStart.GetVal(), fx->mAlphaEnd.GetVal(), fx->mAlphaParm.GetVal(),
			sRGB, eRGB, fx->mRGBParm.GetVal(),
			fx->mLife.GetVal(), fx->mMediaHandles.GetHandle(), flags, fx->mMatImpactFX, fxParm,
			ghoul2, entNum, modelNum, boltNum,
			static_cast<qboolean>(fx->mSpawnFlags & FX_ORG2_FROM_TRACE));
#endif
		break;

		//---------
	case Emitter:
		//---------

		// for chunk angles, you don't really need much control over the end result...you just want variation..
		VectorSet(ang,
			fx->mAngle1.GetVal(),
			fx->mAngle2.GetVal(),
			fx->mAngle3.GetVal());

		vectoangles(ax[0], temp);
		VectorAdd(ang, temp, ang);

		VectorSet(angDelta,
			fx->mAngle1Delta.GetVal(),
			fx->mAngle2Delta.GetVal(),
			fx->mAngle3Delta.GetVal());

		emitterModel = fx->mMediaHandles.GetHandle();

#ifdef SP_GAME
		FX_AddEmitter(org, vel, accel,
			fx->mSizeStart.GetVal(), fx->mSizeEnd.GetVal(), fx->mSizeParm.GetVal(),
			fx->mAlphaStart.GetVal(), fx->mAlphaEnd.GetVal(), fx->mAlphaParm.GetVal(),
			sRGB, eRGB, fx->mRGBParm.GetVal(),
			ang, angDelta,
			fx->mMin, fx->mMax, fx->mElasticity.GetVal(),
			fx->mDeathFxHandles.GetHandle(), fx->mImpactFxHandles.GetHandle(),
			fx->mEmitterFxHandles.GetHandle(),
			fx->mDensity.GetVal(), fx->mVariance.GetVal(),
			fx->mLife.GetVal(), emitterModel, flags);
		break;

		//---------
	case Decal:
		//---------

		// I'm calling this function ( at least for now ) because it handles projecting
		//	the decal mark onto the surfaces properly.  This is especially important for large marks.
		// The downside is that it's much less flexible....
		if (VectorCompare(ax[0], vec3_origin))
		{
			//no direction to project it along (an impact that started inside something has no surface normal)
			break;
		}
		CG_ImpactMark(fx->mMediaHandles.GetHandle(), org, ax[0], fx->mRotation.GetVal(),
			sRGB[0], sRGB[1], sRGB[2], fx->mAlphaStart.GetVal(),
			qtrue, fx->mSizeStart.GetVal(), qfalse);

		if (fx->mFlags & FX_GHOUL2_DECALS)
		{
			trace_t trace;
			vec3_t end = {};

			VectorMA(org, 64, ax[0], end);

			theFxHelper.G2Trace(&trace, org, nullptr, nullptr, end, ENTITYNUM_NONE, MASK_PLAYERSOLID);

			if (trace.entityNum < ENTITYNUM_WORLD &&
				g_entities[trace.entityNum].ghoul2.size())
			{
				gentity_t* ent = &g_entities[trace.entityNum];

				if (ent != nullptr)
				{
					if (!(ent->s.eFlags & EF_NODRAW))
					{
						constexpr float firstModel = 0;
						float entYaw = 0.0f;
						vec3_t entOrg = {};
						//not drawn, no marks
						if (ent->client)
						{
							VectorCopy(ent->client->ps.origin, entOrg);
						}
						else
						{
							VectorCopy(ent->currentOrigin, entOrg);
						}
						if (ent->client)
						{
							entYaw = ent->client->ps.viewangles[YAW];
						}
						else
						{
							entYaw = ent->currentAngles[YAW];
						}
						//if ( VectorCompare( tr.plane.normal, vec3_origin ) )
						{
							vec3_t hitDir = {};
							//hunh, no plane?  Use trace dir
							VectorCopy(ax[0], hitDir);
						}
						/*
						else
						{
							VectorCopy( tr.plane.normal, hitDir );
						}
						*/

						CG_AddGhoul2Mark(fx->mMediaHandles.GetHandle(), fx->mSizeStart.GetVal(), trace.endpos,
							trace.plane.normal,
							trace.entityNum, entOrg, entYaw,
							ent->ghoul2, ent->s.modelScale, Q_irand(40000, 60000), firstModel);
					}
				}
			}
		}
		break;

		//-------------------
	case OrientedParticle:
		//-------------------

		FX_AddOrientedParticle(client_id, org, ax[0], vel, accel,
			fx->mSizeStart.GetVal(), fx->mSizeEnd.GetVal(), fx->mSizeParm.GetVal(),
			fx->mAlphaStart.GetVal(), fx->mAlphaEnd.GetVal(), fx->mAlphaParm.GetVal(),
			sRGB, eRGB, fx->mRGBParm.GetVal(),
			fx->mRotation.GetVal(), fx->mRotationDelta.GetVal(),
			fx->mMin, fx->mMax, fx->mElasticity.GetVal(),
			fx->mDeathFxHandles.GetHandle(), fx->mImpactFxHandles.GetHandle(),
			fx->mLife.GetVal(), fx->mMediaHandles.GetHandle(), flags, modelNum, boltNum);
#else
		FX_AddEmitter(org, vel, accel,
			fx->mSizeStart.GetVal(), fx->mSizeEnd.GetVal(), fx->mSizeParm.GetVal(),
			fx->mAlphaStart.GetVal(), fx->mAlphaEnd.GetVal(), fx->mAlphaParm.GetVal(),
			sRGB, eRGB, fx->mRGBParm.GetVal(),
			ang, angDelta,
			fx->mMin, fx->mMax, fx->mElasticity.GetVal(),
			fx->mDeathFxHandles.GetHandle(), fx->mImpactFxHandles.GetHandle(),
			fx->mEmitterFxHandles.GetHandle(),
			fx->mDensity.GetVal(), fx->mVariance.GetVal(),
			fx->mLife.GetVal(), emitterModel, flags, fx->mMatImpactFX, fxParm);
		break;

		//---------
	case Decal:
		//---------

		/* rjr
				// This function is a somewhat higher-cost function for projecting a decal mark onto a surface.
				// We shouldn't always need this, only for big hits or when a decal is very close-up.

				// If the impact size is greater than 6, don't even try to use cheap sprites.  Big marks need real decals.
				if (fx->mSizeStart.GetVal()<6)
				{
					vec3_t dest, normal;
					int findmarkret;

					findmarkret = CG_FindMark(org, ax[0], dest, normal);

					if (findmarkret)
					{	// Legal to put down a mark.
						if ( findmarkret == FINDMARK_CHEAP ||		// If we can't put down a decal OR if and distance > 200
								DistanceSquared( dest, cg.refdef.vieworg ) > 40000)
						{	// Use cheap oriented particle decals.
							vec3_t zerovec={0,0,0};

							FX_AddOrientedParticle( effectCloud, org, ax[0],
									zerovec,	// velocity
									zerovec,	// acceleration
									fx->mSizeStart.GetVal(), fx->mSizeStart.GetVal(), 0,	// size params
									fx->mAlphaStart.GetVal(), 0, 0.75,						// alpha params (start fading at 75% life)
									sRGB, sRGB, 0,											// rgb params
									fx->mRotation.GetVal(), 0,								// rotation delta
									zerovec,	// min
									zerovec,	// max
									0,			// bounce
									0,			// deathID
									0,			// impactID
									20000,		// lifetime
									fx->mMediaHandles.GetHandle(),
									(fx->mFlags&~FX_ALPHA_PARM_MASK)|FX_ALPHA_NONLINEAR,
									MATIMPACTFX_NONE, -1);
						}
						else
						{	// Use the expensive kind.
							color.rgba.r = sRGB[0] * 0xff;
							color.rgba.g = sRGB[1] * 0xff;
							color.rgba.b = sRGB[2] * 0xff;
							color.rgba.a = fx->mAlphaStart.GetVal() * 0xff;

							CG_ImpactMark( fx->mMediaHandles.GetHandle(), org, ax[0],
										fx->mRotation.GetVal(), color.c, 12000, 8000,
										true, fx->mSizeStart.GetVal(), false );
						}
					}
				}
				else
				{	// Use the expensive kind.
					color.rgba.r = sRGB[0] * 0xff;
					color.rgba.g = sRGB[1] * 0xff;
					color.rgba.b = sRGB[2] * 0xff;
					color.rgba.a = fx->mAlphaStart.GetVal() * 0xff;

					CG_ImpactMark( fx->mMediaHandles.GetHandle(), org, ax[0],
								fx->mRotation.GetVal(), color.c, 12000, 8000,
								true, fx->mSizeStart.GetVal(), false );
				} */

		theFxHelper.AddDecalToScene(fx->mMediaHandles.GetHandle(), org, ax[0], fx->mRotation.GetVal(), sRGB[0], sRGB[1],
			sRGB[2], fx->mAlphaStart.GetVal(), qtrue, fx->mSizeStart.GetVal(), qfalse);

		if (fx->mFlags & FX_GHOUL2_DECALS)
		{
			theFxHelper.AddGhoul2Decal(fx->mMediaHandles.GetHandle(), org, ax[0], fx->mSizeStart.GetVal());
		}

		break;

		//-------------------
	case OrientedParticle:
		//-------------------

		FX_AddOrientedParticle(org, ax[0], vel, accel,
			fx->mSizeStart.GetVal(), fx->mSizeEnd.GetVal(), fx->mSizeParm.GetVal(),
			fx->mAlphaStart.GetVal(), fx->mAlphaEnd.GetVal(), fx->mAlphaParm.GetVal(),
			sRGB, eRGB, fx->mRGBParm.GetVal(),
			fx->mRotation.GetVal(), fx->mRotationDelta.GetVal(),
			fx->mMin, fx->mMax, fx->mElasticity.GetVal(),
			fx->mDeathFxHandles.GetHandle(), fx->mImpactFxHandles.GetHandle(),
			fx->mLife.GetVal(), fx->mMediaHandles.GetHandle(), flags, fx->mMatImpactFX, fxParm,
			ghoul2, entNum, modelNum, boltNum);
#endif
		break;

		//---------
	case Sound:
		//---------
		if (gEffectsInPortal)
		{
			//could orient this anyway for panning, but eh. It's going to appear to the player in the sky the same place no matter what, so just make it a local sound.
			theFxHelper.PlayLocalSound(fx->mMediaHandles.GetHandle(), CHAN_AUTO);
		}
#ifdef SP_GAME
		else if (client_id >= 0 && client_id < ENTITYNUM_WORLD)
		{
			//an effect that sits on an entity (a relative bolted one: org is not a place in the world here). Its sound
			//goes with the entity - and the ship the player is flying is heard from the camera, some way behind it.
			const int chan = fx->mSpawnFlags & FX_SND_LESS_ATTENUATION
				|| client_id == cg.predictedPlayerState.m_iVehicleNum ? CHAN_LESS_ATTEN : CHAN_AUTO;
			theFxHelper.PlaySound(nullptr, client_id, chan, fx->mMediaHandles.GetHandle());
		}
		else if (fx->mSpawnFlags & FX_SND_LESS_ATTENUATION)
		{
			theFxHelper.PlaySound(org, ENTITYNUM_NONE, CHAN_LESS_ATTEN, fx->mMediaHandles.GetHandle());
		}
		else
		{
			theFxHelper.PlaySound(org, ENTITYNUM_NONE, CHAN_AUTO, fx->mMediaHandles.GetHandle());
#else
		else
		{
			theFxHelper.PlaySound(org, ENTITYNUM_NONE, CHAN_AUTO, fx->mMediaHandles.GetHandle(), fx->mSoundVolume,
				fx->mSoundRadius);
#endif
		}
		break;
		//---------
	case FxRunner:
		//---------

		PlayEffect(fx->mPlayFxHandles.GetHandle(), org, ax);
		break;

		//---------
	case Light:
		//---------

#ifdef SP_GAME
		FX_AddLight(org, fx->mSizeStart.GetVal(), fx->mSizeEnd.GetVal(), fx->mSizeParm.GetVal(),
			sRGB, eRGB, fx->mRGBParm.GetVal(),
			fx->mLife.GetVal(), fx->mFlags);
#else
		FX_AddLight(org, fx->mSizeStart.GetVal(), fx->mSizeEnd.GetVal(), fx->mSizeParm.GetVal(),
			sRGB, eRGB, fx->mRGBParm.GetVal(),
			fx->mLife.GetVal(), flags, fx->mMatImpactFX, fxParm,
			ghoul2, entNum, modelNum, boltNum);
#endif
		break;

		//---------
	case CameraShake:
		//---------
		// It calculates how intense the shake should be based on how close you are to the origin you pass in here
		//	elasticity is actually the intensity...radius is the distance in which the shake will have some effect
		//	life is how long the effect lasts.
		theFxHelper.CameraShake(org, fx->mElasticity.GetVal(), fx->mRadius.GetVal(), fx->mLife.GetVal());
		break;

		//--------------
	case ScreenFlash:
		//--------------

#ifdef SP_GAME
		FX_AddFlash(org,
			sRGB, eRGB, fx->mRGBParm.GetVal(),
			fx->mLife.GetVal(), fx->mMediaHandles.GetHandle(), fx->mFlags);
#else
		FX_AddFlash(org, fx->mSizeStart.GetVal(), fx->mSizeEnd.GetVal(), fx->mSizeParm.GetVal(),
			fx->mAlphaStart.GetVal(), fx->mAlphaEnd.GetVal(), fx->mAlphaParm.GetVal(),
			sRGB, eRGB, fx->mRGBParm.GetVal(),
			fx->mLife.GetVal(), fx->mMediaHandles.GetHandle(), flags, fx->mMatImpactFX, fxParm);
#endif
		break;

	default:
		//assert(0);
		break;
	}

	// Track when we need to clean ourselves up if we are a copy
	if (fx->mCopy)
	{
		fx->mRefCount--;

		if (fx->mRefCount <= 0)
		{
			delete fx;
		}
	}
}

#ifndef SP_GAME
//------------------------------------------------------
// CreateEffect
//	Creates the fx_runner
//
// Input:
//	template used to build the effect, and the scheduled effect we are based off of
//
// Return:
//	none
//------------------------------------------------------
void CFxScheduler::CreateEffect(const CPrimitiveTemplate* fx, SScheduledEffect* scheduledFx)
{
	// annoying bit....we have to pack the values back into an int before calling playEffect since there isn't the ideal overload we can already use.
	int boltInfo = (scheduledFx->mModelNum & MODEL_AND) << MODEL_SHIFT;
	boltInfo |= (scheduledFx->mBoltNum & BOLT_AND) << BOLT_SHIFT;
	boltInfo |= (scheduledFx->mEntNum & ENTITY_AND) << ENTITY_SHIFT;

	PlayEffect(fx->mPlayFxHandles.GetHandle(), scheduledFx->mOrigin, scheduledFx->mAxis, boltInfo);
}
#endif
