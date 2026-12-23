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
// Sequencer Header File
#include "icarus/blockstream.h"
#include "icarus/interface.h"
#include "icarus/taskmanager.h"
#include "icarus/sequence.h"

#include <list>
#include <vector>
#include <map>

//Defines
#define SQ_COMMON		0x00000000 	//Common one-pass sequence
#define	SQ_LOOP			0x00000001 	//Looping sequence
#define SQ_RETAIN		0x00000002 	//Inside a looping sequence list, retain the information
#define SQ_AFFECT		0x00000004 	//Affect sequence
#define SQ_RUN			0x00000008	//A run block
#define SQ_PENDING		0x00000010	//Pending use, don't free when flushing the sequences
#define SQ_CONDITIONAL	0x00000020	//Conditional statement
#define SQ_TASK			0x00000040	//Task block

#define	BF_ELSE			0x00000001	//Block has an else id	//FIXME: This was a sloppy fix for a problem that arose from conditionals

#define S_FAILED(a) (a!=SEQ_OK)
#endif
// Sequencer Header File

//Defines

//const int MAX_ERROR_LENGTH	= 256;

//Typedefs

using bstream_t = struct bstream_s
{
	CBlockStream* stream;
	bstream_s* last;
};

#ifdef SP_GAME
// Sequencer

/*
==================================================================================================

  CSequencer

==================================================================================================
*/

class CSequencer
{
	//typedef	map < int, CSequence * >			sequenceID_m;
	using sequence_l = std::list<CSequence*>;
	using taskSequence_m = std::map<CTaskGroup*, CSequence*>;

public:
	enum
	{
		BF_ELSE = 0x00000001,
		//Block has an else id	//FIXME: This was a sloppy fix for a problem that arose from conditionals
	};

	enum
	{
		SEQ_OK,
		//Command was successfully added
		SEQ_FAILED,
		//An error occured while trying to insert the command
	};

	CSequencer();

protected:
	~CSequencer();

public:
	int GetID() const { return m_id; };

	int Init(int owner_id, CTaskManager* task_manager);
	static CSequencer* Create();
	void Free(CIcarus* icarus);

	int Run(char* buffer, long size, CIcarus* icarus);
	int Callback(CTaskManager* task_manager, CBlock* block, int returnCode, CIcarus* icarus);
#else
//Enumerations

enum
{
	SEQ_OK,
	//Command was successfully added
	SEQ_FAILED,
	//An error occured while trying to insert the command
};

// Sequencer

class ICARUS_Instance;

/*
==================================================================================================

  CSequencer

==================================================================================================
*/

class CSequencer
{
	//	typedef	map < int, CSequence * >			sequenceID_m;
	using sequence_l = std::list<CSequence*>;
	using taskSequence_m = std::map<CTaskGroup*, CSequence*>;

public:
	CSequencer();
	~CSequencer();

	int Init(int ownerID, interface_export_t* ie, CTaskManager* task_manager, ICARUS_Instance* i_icarus);
	static CSequencer* Create(void);
	int Free(void);

	int Run(char* buffer, long size);
	int Callback(CTaskManager* task_manager, CBlock* block, int returnCode);

	ICARUS_Instance* GetOwner(void) const { return m_owner; }
#endif

	void SetOwnerID(const int owner) { m_ownerID = owner; }

#ifdef SP_GAME
	int GetOwnerID() const { return m_ownerID; }

	CTaskManager* GetTaskManager() const { return m_taskManager; }
#else
	int GetOwnerID(void) const { return m_ownerID; }
	interface_export_t* GetInterface(void) const { return m_ie; }
	CTaskManager* GetTaskManager(void) const { return m_taskManager; }
#endif

	void SetTaskManager(CTaskManager* tm) { if (tm) m_taskManager = tm; }

#ifdef SP_GAME
	int Save();
	int Load(CIcarus* icarus, IGameInterface* game);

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

	// moved to public on 2/12/2 to allow calling during shutdown
	int Recall(const CIcarus* icarus);

protected:
	int EvaluateConditional(CBlock* block, CIcarus* icarus) const;

	int Route(CSequence* sequence, bstream_t* bstream, CIcarus* icarus);
	int Flush(CSequence* owner, CIcarus* icarus);
	void Interrupt();

	bstream_t* AddStream();
#else
	static int Save(void);
	static int Load(void);

	// Overloaded new operator.
	void* operator new(const size_t size)
	{
		// Allocate the memory.
		return Z_Malloc(size, TAG_ICARUS2, qtrue);
	}

	// Overloaded delete operator.
	void operator delete(void* pRawData)
	{
		// Free the Memory.
		Z_Free(pRawData);
	}

	// moved to public on 2/12/2 to allow calling during shutdown
	int Recall(void);

protected:
	int EvaluateConditional(CBlock* block) const;

	int Route(CSequence* sequence, bstream_t* bstream);
	int Flush(CSequence* owner);
	void Interrupt(void);

	bstream_t* AddStream(void);
#endif
	void DeleteStream(const bstream_t* bstream);

#ifdef SP_GAME
	int AddAffect(const bstream_t* bstream, int retain, int* id, CIcarus* icarus);

	CSequence* AddSequence(CIcarus* icarus);
	CSequence* AddSequence(CSequence* parent, CSequence* return_seq, int flags, CIcarus* icarus);

	CSequence* GetSequence(int id);

	//NOTENOTE: This only removes references to the sequence, IT DOES NOT FREE THE ALLOCATED MEMORY!
	static int RemoveSequence(CSequence* sequence, const CIcarus* icarus);
	int DestroySequence(CSequence* sequence, CIcarus* icarus);
#else
	int AddAffect(const bstream_t* bstream, int retain, int* id);

	CSequence* AddSequence(void);
	CSequence* AddSequence(CSequence* parent, CSequence* returnSeq, int flags);

	CSequence* GetSequence(int id);

	//NOTENOTE: This only removes references to the sequence, IT DOES NOT FREE THE ALLOCATED MEMORY!
	int RemoveSequence(CSequence* sequence) const;
	int DestroySequence(CSequence* sequence);
#endif

	int PushCommand(CBlock* command, int flag);
	CBlock* PopCommand(int flag);

	static inline CSequence* ReturnSequence(CSequence* sequence);

#ifdef SP_GAME
	void CheckRun(CBlock**, CIcarus* icarus);
	void CheckLoop(CBlock**, CIcarus* icarus);
	void CheckAffect(CBlock**, CIcarus* icarus);
	void CheckIf(CBlock**, CIcarus* icarus);
	void CheckDo(CBlock**, CIcarus* icarus);
	void CheckFlush(CBlock**, CIcarus* icarus);

	void Prep(CBlock**, CIcarus* icarus);

	int Prime(CTaskManager* task_manager, CBlock* command, CIcarus* icarus);

	int ParseRun(CBlock* block, CIcarus* icarus);
	int ParseLoop(CBlock* block, bstream_t* bstream, CIcarus* icarus);
	int ParseAffect(CBlock* block, bstream_t* bstream, CIcarus* icarus);
	int ParseIf(CBlock* block, bstream_t* bstream, CIcarus* icarus);
	int ParseElse(CBlock* block, bstream_t* bstream, CIcarus* icarus);
	int ParseTask(CBlock* block, bstream_t* bstream, CIcarus* icarus);

	int Affect(int id, int type, CIcarus* icarus);
#else
	void CheckRun(CBlock**);
	void CheckLoop(CBlock**);
	void CheckAffect(CBlock**);
	void CheckIf(CBlock**);
	void CheckDo(CBlock**);
	void CheckFlush(CBlock**);

	void Prep(CBlock**);

	int Prime(CTaskManager* task_manager, CBlock* command);

	int ParseRun(CBlock* block);
	int ParseLoop(CBlock* block, bstream_t* bstream);
	int ParseAffect(CBlock* block, bstream_t* bstream);
	int ParseIf(CBlock* block, bstream_t* bstream);
	int ParseElse(const CBlock* block, bstream_t* bstream);
	int ParseTask(const CBlock* block, bstream_t* bstream);

	int Affect(int id, int type);
#endif

	void AddTaskSequence(CSequence* sequence, CTaskGroup* group);
	CSequence* GetTaskSequence(CTaskGroup* group);

#ifndef SP_GAME
	//Member variables

	ICARUS_Instance* m_owner;
#endif

	//Member variables

	int m_ownerID;

	CTaskManager* m_taskManager;
#ifndef SP_GAME
	interface_export_t* m_ie;
#endif
	//This is unique to the sequencer so that client side and server side sequencers could both
	//operate under different interfaces (for client side scripting)

	int m_numCommands; //Total number of commands for the sequencer (including all child sequences)

	//sequenceID_m		m_sequenceMap;
	sequence_l m_sequences;
	taskSequence_m m_taskSequences;

	CSequence* m_curSequence;
	CTaskGroup* m_curGroup;

	bstream_t* m_curStream;

	int m_elseValid;
	CBlock* m_elseOwner;
	std::vector<bstream_t*> m_streamsCreated;

#ifdef SP_GAME
	int m_id;
};
#else
};
#endif
