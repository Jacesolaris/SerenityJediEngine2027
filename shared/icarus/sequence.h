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

#ifndef SP_GAME
// Sequence Header File

#include "icarus/blockstream.h"
#include "icarus/interface.h"
#include "icarus/taskmanager.h"

class ICARUS_Instance;
#endif
// Sequence Header File

class CSequence
{
	using sequence_l = std::list<CSequence*>;
#ifdef SP_GAME
	//	typedef	map	< int, CSequence *> sequenceID_m;
	using block_l = std::list<CBlock*>;

public:
	//Constructors / Destructors
	CSequence();
	~CSequence();

	//Creation and deletion
	static CSequence* Create();
	void Delete(const CIcarus* icarus);
#else
	using sequenceID_m = std::map<int, CSequence*>;
	using block_l = std::list<CBlock*>;

public:
	//Constructors / Destructors
	CSequence(void);
	~CSequence(void);

	//Creation and deletion
	static CSequence* Create(void);
	void Delete(void);
#endif

	//Organization functions
	void AddChild(CSequence*);
	void RemoveChild(CSequence*);

	void SetParent(CSequence*);
#ifdef SP_GAME
	CSequence* GetParent() const { return m_parent; }
#else
	CSequence* GetParent(void) const { return m_parent; }
#endif

	//Block manipulation
	CBlock* PopCommand(int);
	int PushCommand(CBlock*, int);

	//Flag utilties
	void SetFlag(int);
	void RemoveFlag(int, bool = false);
	int HasFlag(int) const;
#ifdef SP_GAME
	int GetFlags() const { return m_flags; }
#else
	int GetFlags(void) const { return m_flags; }
#endif
	void SetFlags(const int flags) { m_flags = flags; }

	//Various encapsulation utilities
#ifdef SP_GAME
	int GetIterations() const { return m_iterations; }
#else
	int GetIterations(void) const { return m_iterations; }
#endif
	void SetIterations(const int it) { m_iterations = it; }

#ifdef SP_GAME
	int GetID() const { return m_id; }
	void SetID(const int id) { m_id = id; }

	CSequence* GetReturn() const { return m_return; }

	void SetReturn(CSequence* sequence);

	int GetNumCommands() const { return m_numCommands; }
	int GetNumChildren() const { return m_children.size(); }

	CSequence* GetChildByID(int id);
#else
	int GetID(void) const { return m_id; }
	void SetID(const int id) { m_id = id; }

	CSequence* GetReturn(void) const { return m_return; }

	void SetReturn(CSequence* sequence);

	int GetNumCommands(void) const { return m_numCommands; }
	int GetNumChildren(void) const { return static_cast<int>(m_children.size()); }
#endif
	CSequence* GetChildByIndex(int i_index);
	bool HasChild(CSequence* sequence) const;

#ifdef SP_GAME
	int Save();
	int Load(CIcarus* icarus);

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

	enum
	{
		SQ_COMMON = 0x00000000,
		//Common one-pass sequence
		SQ_LOOP = 0x00000001,
		//Looping sequence
		SQ_RETAIN = 0x00000002,
		//Inside a looping sequence list, retain the information
		SQ_AFFECT = 0x00000004,
		//Affect sequence
		SQ_RUN = 0x00000008,
		//A run block
		SQ_PENDING = 0x00000010,
		//Pending use, don't free when flushing the sequences
		SQ_CONDITIONAL = 0x00000020,
		//Conditional statement
		SQ_TASK = 0x00000040,
		//Task block
	};

	enum
	{
		POP_FRONT,
		POP_BACK,
		PUSH_FRONT,
		PUSH_BACK
	};

protected:
	static int SaveCommand(const CBlock* block);
	static int LoadCommand(CBlock* block, CIcarus* icarus);

	//Organization information
	sequence_l m_children;
	//sequenceID_m			m_childrenMap;

	//int						m_numChildren;
	CSequence* m_parent;
	CSequence* m_return;
#else
	void SetOwner(ICARUS_Instance* owner) { m_owner = owner; }

	static int Save(void);
	static int Load(void);

	void* operator new(const size_t size)
	{
		// Allocate the memory.
		return Z_Malloc(size, TAG_ICARUS3, qtrue);
	}

	// Overloaded delete operator.
	void operator delete(void* pRawData)
	{
		// Free the Memory.
		Z_Free(pRawData);
	}

protected:
	int SaveCommand(const CBlock* block) const;

	ICARUS_Instance* m_owner;

	//Organization information
	sequence_l m_children;
	CSequence* m_parent = nullptr;
	CSequence* m_return = nullptr;
#endif

	//Data information
	block_l m_commands;
	int m_flags;
	int m_iterations;
	int m_id;
	int m_numCommands;
};
