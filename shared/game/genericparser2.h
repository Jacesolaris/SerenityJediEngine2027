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
// Filename:-	genericparser2.h

#include <vector>
#include <forward_list>
#include <array>
#include <cassert>

#include "qcommon/safe/gsl.h"
#include "qcommon/safe/memory.h"
#include "qcommon/safe/files.h"
#include "qcommon/safe/string.h"

namespace GP2
{
	template <typename T>
	using Vector = std::vector<T, Zone::Allocator<T, TAG_GP2>>;
}

class CGPProperty
{
public:
	using Values = GP2::Vector<gsl::cstring_view>;

private:
	gsl::cstring_view mKey;
	Values mValues;

public:
	CGPProperty(gsl::cstring_view initKey, gsl::cstring_view initValue = {});

	const gsl::cstring_view& GetName() const { return mKey; }

	bool IsList() const NOEXCEPT
	{
		return mValues.size() > 1;
	}

	const gsl::cstring_view& GetTopValue() const NOEXCEPT
	{
		static gsl::cstring_view empty{};
		return mValues.empty() ? empty : mValues.front();
	}

	const Values& GetValues() const NOEXCEPT
	{
		return mValues;
	}

	void AddValue(gsl::cstring_view newValue);
};

class CGPGroup
{
public:
	/// Key-Value-Pairs
	using Properties = GP2::Vector<CGPProperty>;
	using SubGroups = GP2::Vector<CGPGroup>;

private:
	Properties mProperties;
	gsl::cstring_view mName = CSTRING_VIEW("Top Level");
	SubGroups mSubGroups;

public:
	CGPGroup() = default;
	CGPGroup(const gsl::cstring_view& initName);
	// non-copyable; but just for performance reasons, since it would incur a deep copy.
	CGPGroup(const CGPGroup&) = delete;
	CGPGroup& operator=(const CGPGroup&) = delete;
	// movable
#if defined( _MSC_VER ) && _MSC_VER < 1900
	// alas no default move constructors on VS2013.
	// TODO DELETEME once we drop VS2013 (because fuck that).
	CGPGroup(CGPGroup&& rhs)
		: mProperties(std::move(rhs.mProperties))
		, mName(std::move(rhs.mName))
		, mSubGroups(std::move(rhs.mSubGroups))
	{}
	CGPGroup& operator=(CGPGroup&& rhs)
	{
		mProperties = std::move(rhs.mProperties);
		mName = std::move(rhs.mName);
		mSubGroups = std::move(rhs.mSubGroups);
		return *this;
	}
#else
	CGPGroup(CGPGroup&&) = default;
	CGPGroup& operator=(CGPGroup&&) = default;
#endif

	const Properties& GetProperties() const NOEXCEPT
	{
		return mProperties;
	}

	const SubGroups& GetSubGroups() const NOEXCEPT
	{
		return mSubGroups;
	}

	const CGPGroup* FindSubGroup(const gsl::cstring_view& name) const NOEXCEPT
	{
		for (auto& sub : GetSubGroups())
		{
			if (Q::stricmp(name, sub.GetName()) == Q::Ordering::EQ)
			{
				return &sub;
			}
		}
		return nullptr;
	}

	const CGPProperty* FindProperty(const gsl::cstring_view& name) const NOEXCEPT
	{
		for (auto& prop : GetProperties())
		{
			if (Q::stricmp(name, prop.GetName()) == Q::Ordering::EQ)
			{
				return &prop;
			}
		}
		return nullptr;
	}

	const gsl::cstring_view& GetName() const NOEXCEPT
	{
		return mName;
	}

	void Clear() NOEXCEPT
	{
		// name is retained
		mProperties.clear();
		mSubGroups.clear();
	}

	bool Parse(gsl::cstring_view& data, bool topLevel = true);
#else
#ifdef DEBUG_LINKING
#pragma message("...including GenericParser2.h")
#endif

#include "qcommon/disablewarnings.h"

#ifdef USE_LOCAL_GENERICPARSER
#include <memory.h>
#include <malloc.h>
#include <string.h>

#define trap_Z_Malloc(x, y)		malloc(x)
#define trap_Z_Free(x)			free(x)

#endif

class CTextPool;
class CGPObject;

class CTextPool
{
private:
	char* mPool;
	CTextPool* mNext;
	int mSize, mUsed;

public:
	CTextPool(int initSize = 10240);
	~CTextPool(void);

	CTextPool* GetNext(void) const { return mNext; }
	void SetNext(CTextPool* which) { mNext = which; }
	char* GetPool(void) const { return mPool; }
	int GetUsed(void) const { return mUsed; }

	char* AllocText(char* text, bool addNULL = true, CTextPool** poolPtr = nullptr);
};

void CleanTextPool(CTextPool* pool);

class CGPObject
{
protected:
	const char* mName;
	CGPObject* mNext, * mInOrderNext, * mInOrderPrevious;

public:
	CGPObject(const char* initName);

	virtual ~CGPObject(void)
	{}

	const char* GetName(void) const { return mName; }

	CGPObject* GetNext(void) const { return mNext; }
	void SetNext(CGPObject* which) { mNext = which; }
	CGPObject* GetInOrderNext(void) const { return mInOrderNext; }
	void SetInOrderNext(CGPObject* which) { mInOrderNext = which; }
	CGPObject* GetInOrderPrevious(void) const { return mInOrderPrevious; }
	void SetInOrderPrevious(CGPObject* which) { mInOrderPrevious = which; }

	bool WriteText(CTextPool** textPool, const char* text) const;
};

class CGPValue : public CGPObject
{
private:
	CGPObject* mList;

public:
	CGPValue(const char* initName, const char* initValue = nullptr);
	~CGPValue(void) override;

	CGPValue* GetNext(void) const { return static_cast<CGPValue*>(mNext); }

	CGPValue* Duplicate(CTextPool** textPool = nullptr) const;

	bool IsList(void) const;
	const char* GetTopValue(void) const;
	CGPObject* GetList(void) const { return mList; }
	void AddValue(const char* newValue, CTextPool** textPool = nullptr);

	bool Parse(char** dataPtr, CTextPool** textPool);

	bool Write(CTextPool** textPool, int depth) const;
};

class CGPGroup : public CGPObject
{
private:
	CGPValue* mPairs, * mInOrderPairs;
	CGPValue* mCurrentPair;
	CGPGroup* mSubGroups, * mInOrderSubGroups;
	CGPGroup* mCurrentSubGroup;
	CGPGroup* mParent;
	bool mWriteable;

	static void SortObject(CGPObject* object, CGPObject** unsortedList, CGPObject** sortedList,
		CGPObject** lastObject);

public:
	CGPGroup(const char* initName = "Top Level", CGPGroup* initParent = nullptr);
	~CGPGroup(void) override;

	CGPGroup* GetParent(void) const { return mParent; }
	CGPGroup* GetNext(void) const { return static_cast<CGPGroup*>(mNext); }
	int GetNumSubGroups(void) const;
	int GetNumPairs(void) const;

	void Clean(void);
	CGPGroup* Duplicate(CTextPool** textPool = nullptr, CGPGroup* initParent = nullptr) const;

	void SetWriteable(const bool writeable) { mWriteable = writeable; }
	CGPValue* GetPairs(void) const { return mPairs; }
	CGPValue* GetInOrderPairs(void) const { return mInOrderPairs; }
	CGPGroup* GetSubGroups(void) const { return mSubGroups; }
	CGPGroup* GetInOrderSubGroups(void) const { return mInOrderSubGroups; }

	CGPValue* AddPair(const char* name, const char* value, CTextPool** textPool = nullptr);
	void AddPair(CGPValue* NewPair);
	CGPGroup* AddGroup(const char* name, CTextPool** textPool = nullptr);
	void AddGroup(CGPGroup* NewGroup);
	CGPGroup* FindSubGroup(const char* name) const;
	bool Parse(char** dataPtr, CTextPool** textPool);
	bool Write(CTextPool** textPool, int depth) const;

	CGPValue* FindPair(const char* key) const;
	const char* FindPairValue(const char* key, const char* defaultVal = nullptr) const;
#endif
};

/**
Generic Text Parser.

Used to parse effect files and the dynamic music system files. Parses blocks of the form `name { \n ... \n }`; blocks can contain other blocks or properties of the form `key value`. Value can also be a list; in that case the format is `key [\n value1 \n value2\n]`. Mind the separating newlines, values are actually newline-delimited.
*/
class CGenericParser2
{
private:
	CGPGroup mTopLevel;
#ifdef SP_GAME
	FS::FileBuffer mFileContent;

public:
	const CGPGroup& GetBaseParseGroup()
	{
		return mTopLevel;
	}

	bool Parse(gsl::czstring filename);
	void Clear() NOEXCEPT;

	bool ValidFile() const NOEXCEPT
	{
		return mFileContent.valid();
	}
};
#else
	CTextPool* mTextPool;
	bool mWriteable;

public:
	CGenericParser2(void);
	~CGenericParser2(void);

	void SetWriteable(const bool writeable) { mWriteable = writeable; }
	CGPGroup* GetBaseParseGroup(void) { return &mTopLevel; }

	bool Parse(char** dataPtr, bool cleanFirst = true, bool writeable = false);

	bool Parse(char* dataPtr, const bool cleanFirst = true, const bool writeable = false)
	{
		return Parse(&dataPtr, cleanFirst, writeable);
	}

	void Clean(void);

	bool Write(CTextPool* textPool) const;
};

// The following groups of routines are used for a C interface into GP2.
// C++ users should just use the objects as normally and not call these routines below
//

using TGenericParser2 = void*;
using TGPGroup = void*;
using TGPValue = void*;

// CGenericParser2 (void *) routines
TGenericParser2 GP_Parse(char** dataPtr, bool cleanFirst, bool writeable);
void GP_Clean(TGenericParser2 GP2);
void GP_Delete(TGenericParser2* GP2);
TGPGroup GP_GetBaseParseGroup(TGenericParser2 GP2);

// CGPGroup (void *) routines
const char* GPG_GetName(TGPGroup GPG);
bool GPG_GetName(TGPGroup GPG, char* Value);
TGPGroup GPG_GetNext(TGPGroup GPG);
TGPGroup GPG_GetInOrderNext(TGPGroup GPG);
TGPGroup GPG_GetInOrderPrevious(TGPGroup GPG);
TGPGroup GPG_GetPairs(TGPGroup GPG);
TGPGroup GPG_GetInOrderPairs(TGPGroup GPG);
TGPGroup GPG_GetSubGroups(TGPGroup GPG);
TGPGroup GPG_GetInOrderSubGroups(TGPGroup GPG);
TGPGroup GPG_FindSubGroup(TGPGroup GPG, const char* name);
TGPValue GPG_FindPair(TGPGroup GPG, const char* key);
const char* GPG_FindPairValue(TGPGroup GPG, const char* key, const char* defaultVal);
bool GPG_FindPairValue(TGPGroup GPG, const char* key, const char* defaultVal, char* Value);

// CGPValue (void *) routines
const char* GPV_GetName(TGPValue GPV);
bool GPV_GetName(TGPValue GPV, char* Value);
TGPValue GPV_GetNext(TGPValue GPV);
TGPValue GPV_GetInOrderNext(TGPValue GPV);
TGPValue GPV_GetInOrderPrevious(TGPValue GPV);
bool GPV_IsList(TGPValue GPV);
const char* GPV_GetTopValue(TGPValue GPV);
bool GPV_GetTopValue(TGPValue GPV, char* Value);
TGPValue GPV_GetList(TGPValue GPV);
#endif

//////////////////// eof /////////////////////
