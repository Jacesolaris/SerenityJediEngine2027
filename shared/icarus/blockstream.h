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

// BlockStream.h

#ifdef SP_GAME
#include <cassert>

using vec3_t = float[3];
#else
#include "qcommon/qcommon.h"
#include <cstdio>

#include <list>
#include <vector>

#define	IBI_EXT			".IBI"	//(I)nterpreted (B)lock (I)nstructions
#define IBI_HEADER_ID	"IBI"
#define IBI_HEADER_ID_LENGTH 4 // Length of IBI_HEADER_ID + 1 for the null terminating byte.

constexpr float IBI_VERSION = 1.57f;
constexpr int MAX_FILENAME_LENGTH = 1024;

using vector_t = float[3];

enum
{
	POP_FRONT,
	POP_BACK,
	PUSH_FRONT,
	PUSH_BACK
};
#endif

// Templates

// CBlockMember

class CBlockMember
{
public:
	CBlockMember();

#ifdef SP_GAME
protected:
	~CBlockMember();

public:
	void Free(IGameInterface* game);
#else
	~CBlockMember();

	void Free(void);
#endif

	int WriteMember(FILE*) const; //Writes the member's data, in block format, to FILE *
#ifdef SP_GAME
	int ReadMember(char**, long*, const CIcarus* icarus); //Reads the member's data, in block format, from FILE *
#else
	int ReadMember(char**, int*); //Reads the member's data, in block format, from FILE *
#endif

	void SetID(const int id) { m_id = id; } //Set the ID member variable
	void SetSize(const int size) { m_size = size; } //Set the size member variable

	void GetInfo(int*, int*, void**) const;

	//SetData overloads
#ifdef SP_GAME
	void SetData(const char*, CIcarus* icarus);
	void SetData(vec3_t, CIcarus* icarus);
	void SetData(const void* data, int size, const CIcarus* icarus);

	int GetID() const { return m_id; } //Get ID member variables
	void* GetData() const { return m_data; } //Get data member variable
	int GetSize() const { return m_size; } //Get size member variable

	// Overloaded new operator.
	void* operator new(const size_t size)
	{
		// Allocate the memory.
		return IGameInterface::GetGame()->Malloc(size);
	}

	// Overloaded delete operator.
	void operator delete(void* pRawData)
	{
		// Free the Memory.
		IGameInterface::GetGame()->Free(pRawData);
	}

	CBlockMember* Duplicate(const CIcarus* icarus) const;

	template <class T>
	void WriteData(T& data, CIcarus* icarus)
	{
		IGameInterface* game = icarus->GetGame();
		if (m_data)
		{
			game->Free(m_data);
		}

		m_data = game->Malloc(sizeof(T));
#else
	void SetData(const char*);
	void SetData(vector_t);
	void SetData(const void* data, int size);

	int GetID(void) const { return m_id; } //Get ID member variables
	void* GetData(void) const { return m_data; } //Get data member variable
	int GetSize(void) const { return m_size; } //Get size member variable

	void* operator new(const size_t size)
	{
		// Allocate the memory.
		return Z_Malloc(size, TAG_ICARUS4, qtrue);
	}

	// Overloaded delete operator.
	void operator delete(void* pRawData)
	{
		// Free the Memory.
		Z_Free(pRawData);
	}

	CBlockMember* Duplicate(void) const;

	template <class T>
	void WriteData(T& data)
	{
		if (m_data)
		{
			ICARUS_Free(m_data);
		}

		m_data = ICARUS_Malloc(sizeof(T));
#endif
		*static_cast<T*>(m_data) = data;
		m_size = sizeof(T);
	}

#ifdef SP_GAME
	template <class T>
	void WriteDataPointer(const T* data, const int num, CIcarus* icarus)
	{
		IGameInterface* game = icarus->GetGame();
		if (m_data)
		{
			game->Free(m_data);
		}

		m_data = game->Malloc(num * sizeof(T));
#else
	template <class T>
	void WriteDataPointer(const T* data, const int num)
	{
		if (m_data)
		{
			ICARUS_Free(m_data);
		}

		m_data = ICARUS_Malloc(num * sizeof(T));
#endif
		memcpy(m_data, data, num * sizeof(T));
		m_size = num * sizeof(T);
	}

protected:
	int m_id; //ID of the value contained in data
	int m_size; //Size of the data member variable
	void* m_data; //Data for this member
};

//CBlock

class CBlock
{
	using blockMember_v = std::vector<CBlockMember*>;

public:
#ifdef SP_GAME
	CBlock()
	{
		m_flags = 0;
		m_id = 0;
	}

	~CBlock()
	{
		assert(!GetNumMembers());
	}

	int Init();

	int Create(int);
	int Free(const CIcarus* icarus);

	//Write Overloads

	int Write(int, vec3_t, CIcarus* icarus);
	int Write(int, float, CIcarus* icarus);
	int Write(int, const char*, CIcarus* icarus);
	int Write(int, int, CIcarus* icarus);
	int Write(CBlockMember*, CIcarus* icaru);
#else
	CBlock();
	~CBlock();

	int Init(void);

	int Create(int);
	int Free();

	//Write Overloads

	int Write(int, vector_t);
	int Write(int, float);
	int Write(int, const char*);
	int Write(int, int);
	int Write(CBlockMember*);
#endif

	//Member push / pop functions

	int AddMember(CBlockMember*);
	CBlockMember* GetMember(int member_num) const;

	void* GetMemberData(int member_num) const;

#ifdef SP_GAME
	CBlock* Duplicate(const CIcarus* icarus);

	int GetBlockID() const { return m_id; } //Get the ID for the block
	int GetNumMembers() const { return static_cast<int>(m_members.size()); }
#else
	CBlock* Duplicate(void);

	int GetBlockID(void) const { return m_id; } //Get the ID for the block
	int GetNumMembers(void) const { return static_cast<int>(m_members.size()); }
#endif
	//Get the number of member in the block's list

	void SetFlags(const unsigned char flags) { m_flags = flags; }
	void SetFlag(const unsigned char flag) { m_flags |= flag; }

	int HasFlag(const unsigned char flag) const { return m_flags & flag; }
#ifdef SP_GAME
	unsigned char GetFlags() const { return m_flags; }

	// Overloaded new operator.
	void* operator new(const size_t size)
	{
		// Allocate the memory.
		return IGameInterface::GetGame()->Malloc(size);
	}

	// Overloaded delete operator.
	void operator delete(void* pRawData)
	{
		// Validate data.
		if (pRawData == nullptr)
			return;

		// Free the Memory.
		IGameInterface::GetGame()->Free(pRawData);
	}
#else
	unsigned char GetFlags(void) const { return m_flags; }
#endif

protected:
	blockMember_v m_members; //List of all CBlockMembers owned by this list
	int m_id; //ID of the block
	unsigned char m_flags;
};

// CBlockStream

class CBlockStream
{
public:
#ifdef SP_GAME
	CBlockStream()
	{
		m_stream = nullptr;
		m_streamPos = 0;
		m_fileHandle = nullptr;        // FIX: initialize to silence C26495
		m_fileSize = 0;              // optional but good practice
		m_fileName[0] = '\0';          // optional but safe
	}

	~CBlockStream()
	{}

	int Init();

	int Create(const char*);
	int Free();

	// Stream I/O functions
	int BlockAvailable() const;

	int WriteBlock(CBlock*, const CIcarus* icarus) const;
	int ReadBlock(CBlock*, const CIcarus* icarus);
#else
	CBlockStream();
	~CBlockStream();

	int Init(void);

	int Create(const char*);
	int Free(void);

	// Stream I/O functions

	int BlockAvailable(void) const;

	int WriteBlock(CBlock*) const; //Write the block out
	int ReadBlock(CBlock*); //Read the block in
#endif

	int Open(char*, long); //Open a stream for reading / writing

#ifdef SP_GAME
	void* operator new(const size_t size)
	{
		return IGameInterface::GetGame()->Malloc(size);
	}

	void operator delete(void* pRawData)
	{
		IGameInterface::GetGame()->Free(pRawData);
	}

protected:
#else
protected:
	unsigned GetUnsignedInteger(void);
	int GetInteger(void);

	char GetChar(void);
	long GetLong(void);
	float GetFloat(void);
#endif
	long  m_fileSize;                                   // Size of the file
	FILE* m_fileHandle;                                 // FIXED: now initialized
#ifdef SP_GAME
	char  m_fileName[CIcarus::MAX_FILENAME_LENGTH];     // Name of the current file

	char* m_stream;                                     // Stream of data to be parsed
	long  m_streamPos;

	static char* s_IBI_EXT;
	static char* s_IBI_HEADER_ID;
	static const float s_IBI_VERSION;
};
#else
	char m_fileName[MAX_FILENAME_LENGTH]; //Name of the current file

	char* m_stream; //Stream of data to be parsed
	int m_streamPos;
};
#endif
