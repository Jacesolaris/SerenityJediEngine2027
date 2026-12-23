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

// Interpreted Block Stream Functions
//
//	-- jweier

// this include must remain at the top of every Icarus CPP file
#ifdef SP_GAME
#include "icarus/StdAfx.h"

#include "icarus/IcarusInterface.h"
#include "icarus/IcarusImplementation.h"

#ifdef __linux__
#include <string.h>
#include <stdio.h>
#endif
#else
#include "icarus/icarus.h"

#include <cstring>
#endif
#include "icarus/blockstream.h"

/*
===================================================================================================

  CBlockMember

===================================================================================================
*/

#ifdef SP_GAME
inline CBlockMember::CBlockMember()
{
	m_id = -1;
	m_size = -1;
	m_data = nullptr;
}

inline CBlockMember::~CBlockMember()
{}

/*
-------------------------
Free
-------------------------
*/

void CBlockMember::Free(IGameInterface* game)
{
	if (m_data != nullptr)
	{
		game->Free(m_data);
		m_data = nullptr;

		m_id = m_size = -1;
	}
	delete this;
#else
CBlockMember::CBlockMember(void)
{
	m_id = -1;
	m_size = -1;
	m_data = nullptr;
}

CBlockMember::~CBlockMember(void)
{
	Free();
}

/*
-------------------------
Free
-------------------------
*/

void CBlockMember::Free(void)
{
	if (m_data != nullptr)
	{
		ICARUS_Free(m_data);
		m_data = nullptr;

		m_id = m_size = -1;
	}
#endif
}

/*
-------------------------
GetInfo
-------------------------
*/

void CBlockMember::GetInfo(int* id, int* size, void** data) const
{
	*id = m_id;
	*size = m_size;
	*data = m_data;
}

/*
-------------------------
SetData overloads
-------------------------
*/

#ifdef SP_GAME
void CBlockMember::SetData(const char* data, CIcarus* icarus)
{
	WriteDataPointer(data, strlen(data) + 1, icarus);
}

void CBlockMember::SetData(vec3_t data, CIcarus* icarus)
{
	WriteDataPointer(data, 3, icarus);
}

void CBlockMember::SetData(const void* data, const int size, const CIcarus* icarus)
{
	IGameInterface* game = icarus->GetGame();
	if (m_data)
		game->Free(m_data);

	m_data = game->Malloc(size);
	memcpy(m_data, data, size);
	m_size = size;
}

//	Member I/O functions

/*
-------------------------
ReadMember
-------------------------
*/

int CBlockMember::ReadMember(char** stream, long* streamPos, const CIcarus* icarus)
{
	IGameInterface* game = icarus->GetGame();
#else
void CBlockMember::SetData(const char* data)
{
	WriteDataPointer(data, strlen(data) + 1);
}

void CBlockMember::SetData(vector_t data)
{
	WriteDataPointer(data, 3);
}

void CBlockMember::SetData(const void* data, const int size)
{
	if (m_data)
		ICARUS_Free(m_data);

	m_data = ICARUS_Malloc(size);
	memcpy(m_data, data, size);
	m_size = size;
}

//	Member I/O functions

/*
-------------------------
ReadMember
-------------------------
*/

int CBlockMember::ReadMember(char** stream, int* streamPos)
{
#endif
	m_id = LittleLong * reinterpret_cast<int*>(*stream + *streamPos);
	*streamPos += sizeof(int);

#ifdef SP_GAME
	if (m_id == CIcarus::ID_RANDOM)
	{
#else
	if (m_id == ID_RANDOM)
	{
#endif
		//special case, need to initialize this member's data to Q3_INFINITE so we can randomize the number only the first time random is checked when inside a wait
		m_size = sizeof(float);
		*streamPos += sizeof(int);
#ifdef SP_GAME
		m_data = game->Malloc(m_size);
		const float infinite = game->MaxFloat();
#else
		m_data = ICARUS_Malloc(m_size);
		constexpr float infinite = Q3_INFINITE;
#endif
		memcpy(m_data, &infinite, m_size);
	}
	else
	{
		m_size = LittleLong * reinterpret_cast<int*>(*stream + *streamPos);
		*streamPos += sizeof(int);
#ifdef SP_GAME
		m_data = game->Malloc(m_size);
#else
		m_data = ICARUS_Malloc(m_size);
#endif
		memcpy(m_data, *stream + *streamPos, m_size);
#ifdef Q3_BIG_ENDIAN
		// only TK_INT, TK_VECTOR and TK_FLOAT has to be swapped, but just in case
#ifdef SP_GAME
		if (m_size == 4 && m_id != CIcarus::TK_STRING && m_id != CIcarus::TK_IDENTIFIER && m_id != CIcarus::TK_CHAR)
			*(int*)m_data = LittleLong(*(int*)m_data);
#else
		if (m_size == 4 && m_id != TK_STRING && m_id != TK_IDENTIFIER && m_id != TK_CHAR)
			*(int*)m_data = LittleLong(*(int*)m_data);
#endif
#endif
	}
	*streamPos += m_size;

	return true;
}

/*
-------------------------
WriteMember
-------------------------
*/

int CBlockMember::WriteMember(FILE* m_fileHandle) const
{
	fwrite(&m_id, sizeof m_id, 1, m_fileHandle);
	fwrite(&m_size, sizeof m_size, 1, m_fileHandle);
	fwrite(m_data, m_size, 1, m_fileHandle);

	return true;
}

/*
-------------------------
Duplicate
-------------------------
*/

#ifdef SP_GAME
CBlockMember* CBlockMember::Duplicate(const CIcarus* icarus) const
{
#else
CBlockMember* CBlockMember::Duplicate(void) const
{
#endif
	const auto newblock = new CBlockMember;

	if (newblock == nullptr)
		return nullptr;

#ifdef SP_GAME
	newblock->SetData(m_data, m_size, icarus);
#else
	newblock->SetData(m_data, m_size);
#endif
	newblock->SetSize(m_size);
	newblock->SetID(m_id);

	return newblock;
}

#ifdef SP_GAME
/*
===================================================================================================

  CBlock

===================================================================================================
*/

/*
-------------------------
Init
-------------------------
*/

int CBlock::Init()
{
#else
/*
===================================================================================================

  CBlock

===================================================================================================
*/

CBlock::CBlock(void)
{
	m_flags = 0;
	m_id = 0;
}

CBlock::~CBlock(void)
{
	Free();
}

/*
-------------------------
Init
-------------------------
*/

int CBlock::Init(void)
{
#endif
	m_flags = 0;
	m_id = 0;

	return true;
}

/*
-------------------------
Create
-------------------------
*/

int CBlock::Create(const int block_id)
{
	Init();

	m_id = block_id;

	return true;
}

/*
-------------------------
Free
-------------------------
*/

#ifdef SP_GAME
int CBlock::Free(const CIcarus* icarus)
{
	IGameInterface* game = icarus->GetGame();
#else
int CBlock::Free(void)
{
#endif
	int numMembers = GetNumMembers();

	while (numMembers--)
	{
#ifdef SP_GAME
		CBlockMember* bMember = GetMember(numMembers);

		if (!bMember)
			return false;

		bMember->Free(game);
#else
		const CBlockMember* bMember = GetMember(numMembers);

		if (!bMember)
			return false;

		delete bMember;
#endif
	}

	m_members.clear(); //List of all CBlockMembers owned by this list

	return true;
}

//	Write overloads

/*
-------------------------
Write
-------------------------
*/

#ifdef SP_GAME
int CBlock::Write(const int member_id, const char* member_data, CIcarus* icarus)
{
#else
int CBlock::Write(const int member_id, const char* member_data)
{
#endif
	const auto bMember = new CBlockMember;

	bMember->SetID(member_id);

#ifdef SP_GAME
	bMember->SetData(member_data, icarus);
#else
	bMember->SetData(member_data);
#endif
	bMember->SetSize(strlen(member_data) + 1);

	AddMember(bMember);

	return true;
}

#ifdef SP_GAME
int CBlock::Write(const int member_id, vec3_t member_data, CIcarus* icarus)
{
#else
int CBlock::Write(const int member_id, vector_t member_data)
{
#endif
	const auto bMember = new CBlockMember;

	bMember->SetID(member_id);
#ifdef SP_GAME
	bMember->SetData(member_data, icarus);
	bMember->SetSize(sizeof(vec3_t));

	AddMember(bMember);

	return true;
}

int CBlock::Write(const int member_id, float member_data, CIcarus* icarus)
{
#else
	bMember->SetData(member_data);
	bMember->SetSize(sizeof(vector_t));

	AddMember(bMember);

	return true;
}

int CBlock::Write(const int member_id, float member_data)
{
#endif
	const auto bMember = new CBlockMember;

	bMember->SetID(member_id);
#ifdef SP_GAME
	bMember->WriteData(member_data, icarus);
#else
	bMember->WriteData(member_data);
#endif
	bMember->SetSize(sizeof member_data);

	AddMember(bMember);

	return true;
}

#ifdef SP_GAME
int CBlock::Write(const int member_id, int member_data, CIcarus* icarus)
{
#else
int CBlock::Write(const int member_id, int member_data)
{
#endif
	const auto bMember = new CBlockMember;

	bMember->SetID(member_id);
#ifdef SP_GAME
	bMember->WriteData(member_data, icarus);
#else
	bMember->WriteData(member_data);
#endif
	bMember->SetSize(sizeof member_data);

	AddMember(bMember);

	return true;
}

#ifdef SP_GAME
int CBlock::Write(CBlockMember* bMember, CIcarus*)
{
#else
int CBlock::Write(CBlockMember* bMember)
{
#endif
	// findme: this is wrong:	bMember->SetSize( sizeof(bMember->GetData()) );

	AddMember(bMember);

	return true;
}

// Member list functions

/*
-------------------------
AddMember
-------------------------
*/

int CBlock::AddMember(CBlockMember* member)
{
	m_members.insert(m_members.end(), member);
	return true;
}

/*
-------------------------
GetMember
-------------------------
*/

CBlockMember* CBlock::GetMember(const int member_num) const
{
#ifdef SP_GAME
	if (member_num >= GetNumMembers())
	{
#else
	if (member_num > GetNumMembers() - 1)
	{
#endif
		return nullptr;
	}
	return m_members[member_num];
}

/*
-------------------------
GetMemberData
-------------------------
*/

void* CBlock::GetMemberData(const int member_num) const
{
	if (member_num >= GetNumMembers())
	{
		return nullptr;
	}
	return GetMember(member_num)->GetData();
}

/*
-------------------------
Duplicate
-------------------------
*/

#ifdef SP_GAME
CBlock* CBlock::Duplicate(const CIcarus* icarus)
{
#else
CBlock* CBlock::Duplicate(void)
{
#endif
	const auto newblock = new CBlock;

	if (newblock == nullptr)
		return nullptr;

	newblock->Create(m_id);

	//Duplicate entire block and return the cc
	for (auto mi = m_members.begin(); mi != m_members.end(); ++mi)
	{
#ifdef SP_GAME
		newblock->AddMember((*mi)->Duplicate(icarus));
	}

	return newblock;
}

/*
===================================================================================================

  CBlockStream

===================================================================================================
*/

constexpr int IBI_HEADER_ID_LENGTH = 4; // Length of s_IBI_HEADER_ID + 1 (for null terminating byte)
char* CBlockStream::s_IBI_EXT = ".IBI"; //(I)nterpreted (B)lock (I)nstructions
char* CBlockStream::s_IBI_HEADER_ID = "IBI";
constexpr float CBlockStream::s_IBI_VERSION = 1.57f;

/*
-------------------------
Free
-------------------------
*/

int CBlockStream::Free()
{
#else
		newblock->AddMember((*mi)->Duplicate());
	}

	return newblock;
}

/*
===================================================================================================

  CBlockStream

===================================================================================================
*/

CBlockStream::CBlockStream(void) : m_fileSize(0), m_fileHandle(nullptr), m_fileName{}
{
	m_stream = nullptr;
	m_streamPos = 0;
}

CBlockStream::~CBlockStream(void)
= default;

/*
-------------------------
GetChar
-------------------------
*/

char CBlockStream::GetChar(void)
{
	const char data = *(m_stream + m_streamPos);
	m_streamPos += sizeof data;

	return data;
}

/*
-------------------------
GetUnsignedInteger
-------------------------
*/

unsigned CBlockStream::GetUnsignedInteger(void)
{
	const unsigned data = *reinterpret_cast<unsigned*>(m_stream + m_streamPos);
	m_streamPos += sizeof data;

	return data;
}

/*
-------------------------
GetInteger
-------------------------
*/

int CBlockStream::GetInteger(void)
{
	const int data = *reinterpret_cast<int*>(m_stream + m_streamPos);
	m_streamPos += sizeof data;

	return data;
}

/*
-------------------------
GetLong
-------------------------
*/

long CBlockStream::GetLong(void)
{
	const long data = *reinterpret_cast<int*>(m_stream + m_streamPos);
	m_streamPos += sizeof data;

	return data;
}

/*
-------------------------
GetFloat
-------------------------
*/

float CBlockStream::GetFloat(void)
{
	const float data = *reinterpret_cast<float*>(m_stream + m_streamPos);
	m_streamPos += sizeof data;

	return data;
}

/*
-------------------------
Free
-------------------------
*/

int CBlockStream::Free(void)
{
#endif
	//NOTENOTE: It is assumed that the user will free the passed memory block (m_stream) immediately after the run call
	//			That's why this doesn't free the memory, it only clears its internal pointer

	m_stream = nullptr;
	m_streamPos = 0;

	return true;
}

/*
-------------------------
Create
-------------------------
*/

int CBlockStream::Create(const char* filename)
{
#ifndef SP_GAME
	const auto id_header = IBI_HEADER_ID;
	constexpr float version = IBI_VERSION;
#endif
	//Strip the extension and add the BLOCK_EXT extension
	COM_StripExtension(filename, m_fileName, sizeof m_fileName);
#ifdef SP_GAME
	COM_DefaultExtension(m_fileName, sizeof m_fileName, s_IBI_EXT);
#else
	COM_DefaultExtension(m_fileName, sizeof m_fileName, IBI_EXT);
#endif

	if ((m_fileHandle = fopen(m_fileName, "wb")) == nullptr)
	{
		return false;
	}

#ifdef SP_GAME
	fwrite(s_IBI_HEADER_ID, 1, sizeof s_IBI_HEADER_ID, m_fileHandle);
	fwrite(&s_IBI_VERSION, 1, sizeof s_IBI_VERSION, m_fileHandle);

	return true;
}

/*
-------------------------
Init
-------------------------
*/

int CBlockStream::Init()
{
#else
	fwrite(id_header, IBI_HEADER_ID_LENGTH, 1, m_fileHandle);
	fwrite(&version, sizeof version, 1, m_fileHandle);

	return true;
}

/*
-------------------------
Init
-------------------------
*/

int CBlockStream::Init(void)
{
#endif
	m_fileHandle = nullptr;
	memset(m_fileName, 0, sizeof m_fileName);

	m_stream = nullptr;
	m_streamPos = 0;

	return true;
}

//	Block I/O functions

/*
-------------------------
WriteBlock
-------------------------
*/

#ifdef SP_GAME
int CBlockStream::WriteBlock(CBlock* block, const CIcarus* icarus) const
{
#else
int CBlockStream::WriteBlock(CBlock* block) const
{
#endif
	const int id = block->GetBlockID();
	const int numMembers = block->GetNumMembers();
	const unsigned char flags = block->GetFlags();

	fwrite(&id, sizeof id, 1, m_fileHandle);
	fwrite(&numMembers, sizeof numMembers, 1, m_fileHandle);
	fwrite(&flags, sizeof flags, 1, m_fileHandle);

	for (int i = 0; i < numMembers; i++)
	{
		const CBlockMember* bMember = block->GetMember(i);
		bMember->WriteMember(m_fileHandle);
	}

#ifdef SP_GAME
	block->Free(icarus);

	return true;
}

/*
-------------------------
BlockAvailable
-------------------------
*/

int CBlockStream::BlockAvailable() const
{
#else
	block->Free();

	return true;
}

/*
-------------------------
BlockAvailable
-------------------------
*/

int CBlockStream::BlockAvailable(void) const
{
#endif
	if (m_streamPos >= m_fileSize)
		return false;

	return true;
}

/*
-------------------------
ReadBlock
-------------------------
*/

#ifdef SP_GAME
int CBlockStream::ReadBlock(CBlock* get, const CIcarus* icarus)
{
	if (!BlockAvailable())
		return false;

	const int b_id = *reinterpret_cast<int*>(m_stream + m_streamPos);
	m_streamPos += sizeof b_id;

	int numMembers = *reinterpret_cast<int*>(m_stream + m_streamPos);
	m_streamPos += sizeof numMembers;

	const unsigned char flags = *reinterpret_cast<unsigned char*>(m_stream + m_streamPos);
	m_streamPos += sizeof flags;
#else
int CBlockStream::ReadBlock(CBlock* get)
{
	if (!BlockAvailable())
		return false;

	const int b_id = GetInteger();
	int numMembers = GetInteger();
	const unsigned char flags = static_cast<unsigned char>(GetChar());
#endif

	if (numMembers < 0)
		return false;

	get->Create(b_id);
	get->SetFlags(flags);

	// Stream blocks are generally temporary as they
	// are just used in an initial parsing phase...
	while (numMembers-- > 0)
	{
		const auto bMember = new CBlockMember;
#ifdef SP_GAME
		bMember->ReadMember(&m_stream, &m_streamPos, icarus);
#else
		bMember->ReadMember(&m_stream, &m_streamPos);
#endif
		get->AddMember(bMember);
	}

	return true;
}

/*
-------------------------
Open
-------------------------
*/

int CBlockStream::Open(char* buffer, const long size)
{
#ifdef SP_GAME
	char id_header[IBI_HEADER_ID_LENGTH];
#else
	char id_header[IBI_HEADER_ID_LENGTH]{};
#endif

	Init();

	m_fileSize = size;

	m_stream = buffer;

	for (size_t i = 0; i < sizeof id_header; i++)
	{
		id_header[i] = *(m_stream + m_streamPos++);
	}

	const float version = *reinterpret_cast<float*>(m_stream + m_streamPos);
	m_streamPos += sizeof version;

	//Check for valid header
#ifdef SP_GAME
	if (strcmp(id_header, s_IBI_HEADER_ID))
	{
		Free();
		return false;
	}

	//Check for valid version
	if (version != s_IBI_VERSION)
	{
#else
	if (strcmp(id_header, IBI_HEADER_ID))
	{
		Free();
		return false;
	}

	//Check for valid version
	if (version != IBI_VERSION)
	{
#endif
		Free();
		return false;
	}

	return true;
}
