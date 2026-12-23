#ifdef SP_GAME
#include "server/exe_headers.h"
#endif

#include "ghoul2/G2.h"
#ifdef SP_GAME
#include "ghoul2/ghoul2_gore.h" // ragdoll
#include "qcommon/q_shared.h"
#else
#include "ghoul2/g2_local.h"
#endif
#include "qcommon/MiniHeap.h"
#ifdef SP_GAME
#include "rd-common/tr_common.h"
#endif
#include "tr_local.h"

#ifndef SP_GAME
//rww - RAGDOLL_BEGIN
#include "ghoul2/ghoul2_gore.h"
#endif
//rww - RAGDOLL_END

#include <set>

#ifdef _MSC_VER
#pragma warning (push, 3)	//go back down to 3 for the stl include
#endif
#include <list>
#ifdef _MSC_VER
#pragma warning (pop)
#endif

#ifdef SP_GAME
extern mdxaBone_t worldMatrix;
extern mdxaBone_t worldMatrixInv;

#define NUM_G2T_TIME (2)
#ifndef REND2_SP
// must be a power of two
#define MAX_G2_MODELS (65536) // was 1024: "Out of ghoul2 info slots" with big NPC scenes on a listen server (server + client share it; NicJK, 2026-12-01) //jacesolaris was 512
#define G2_MODEL_BITS (16)   //jacesolaris was 9
#else
#define MAX_G2_MODELS (65536) // was 1024: "Out of ghoul2 info slots" with big NPC scenes on a listen server (server + client share it; NicJK, 2026-12-01) //jacesolaris was 512
#define G2_MODEL_BITS (16)   //jacesolaris was 9
#endif
#define G2_INDEX_MASK (MAX_G2_MODELS-1)
// rww - RAGDOLL_BEGIN
#define GHOUL2_RAG_STARTED						0x0010
#define GHOUL2_RAG_FORCESOLVE					0x1000		//api-override, determine if ragdoll should be forced to continue solving even if it thinks it is settled
// rww - RAGDOLL_END

#if G2API_DEBUG

#define G2ERROR(exp,m) (void)( (exp) || (G2APIError().Error(m,0,__FILE__,__LINE__), 0) )
#define G2WARNING(exp,m) (void)( (exp) || (G2APIError().Error(m,1,__FILE__,__LINE__), 0) )
#define G2NOTE(exp,m) (void)( (exp) || (G2APIError().Error(m,2,__FILE__,__LINE__), 0) )
#define G2ANIM(ghlInfo,m) (void)((G2APIError().AnimTest(ghlInfo,m,__FILE__,__LINE__), 0) )

#else

#define G2ERROR(exp,m) ((void)0)
#define G2WARNING(exp,m) ((void)0)
#define G2NOTE(exp,m) ((void)0)
#define G2ANIM(ghlInfo,m) ((void)0)

#endif

// get/set time
static int G2TimeBases[NUM_G2T_TIME];

// used in tr_init.cpp
qboolean gG2_GBMNoReconstruct;
qboolean gG2_GBMUseSPMethod;

// Local functions pre-definition
qboolean G2_TestModelPointers(CGhoul2Info* ghlInfo);
void CL_InitRef(void);
#endif

#ifdef _FULL_G2_LEAK_CHECKING
int g_Ghoul2Allocations = 0;
int g_G2ServerAlloc = 0;
int g_G2ClientAlloc = 0;
int g_G2AllocServer = 0;

//stupid debug crap to track leaks in case they happen.
//we used to shove everything into a map and delete it all and not care about
//leaks, but that was not the Right Thing. -rww
#define MAX_TRACKED_ALLOC					4096
static bool g_G2AllocTrackInit = false; //want to keep this thing contained
static CGhoul2Info_v* g_G2AllocTrack[MAX_TRACKED_ALLOC];

static void G2_DEBUG_InitPtrTracker(void)
{
	memset(g_G2AllocTrack, 0, sizeof(g_G2AllocTrack));
	g_G2AllocTrackInit = true;
}

void G2_DEBUG_ReportLeaks(void)
{
	int i = 0;

	if (!g_G2AllocTrackInit)
	{
		Com_Printf("g2 leak tracker was never initialized!\n");
		return;
	}

	while (i < MAX_TRACKED_ALLOC)
	{
		if (g_G2AllocTrack[i])
		{
			Com_Printf("Bad guy found in slot %i, attempting to access...", i);
			CGhoul2Info_v& g2v = *g_G2AllocTrack[i];
			CGhoul2Info& g2 = g2v[0];

			if (g2v.IsValid() && g2.mFileName && g2.mFileName[0])
			{
				Com_Printf("Bad guy's filename is %s\n", g2.mFileName);
			}
			else
			{
				Com_Printf("He's not valid! BURN HIM!\n");
			}
		}
		i++;
	}
}

static void G2_DEBUG_ShovePtrInTracker(CGhoul2Info_v* g2)
{
	int i = 0;

	if (!g_G2AllocTrackInit)
	{
		G2_DEBUG_InitPtrTracker();
	}

	if (!g_G2AllocTrackInit)
	{
		G2_DEBUG_InitPtrTracker();
	}

	while (i < MAX_TRACKED_ALLOC)
	{
		if (!g_G2AllocTrack[i])
		{
			g_G2AllocTrack[i] = g2;
			return;
		}
		i++;
	}

	CGhoul2Info_v& g2v = *g2;

	if (g2v[0].currentModel && g2v[0].currentModel->name && g2v[0].currentModel->name[0])
	{
		Com_Printf("%s could not be fit into g2 debug instance tracker.\n", g2v[0].currentModel->name);
	}
	else
	{
		Com_Printf("Crap g2 instance passed to instance tracker (in).\n");
	}
}

static void G2_DEBUG_RemovePtrFromTracker(CGhoul2Info_v* g2)
{
	int i = 0;

	if (!g_G2AllocTrackInit)
	{
		G2_DEBUG_InitPtrTracker();
	}

	while (i < MAX_TRACKED_ALLOC)
	{
		if (g_G2AllocTrack[i] == g2)
		{
			g_G2AllocTrack[i] = NULL;
			return;
		}
		i++;
	}

	CGhoul2Info_v& g2v = *g2;

	if (g2v[0].currentModel && g2v[0].currentModel->name && g2v[0].currentModel->name[0])
	{
		Com_Printf("%s not in g2 debug instance tracker.\n", g2v[0].currentModel->name);
	}
	else
	{
		Com_Printf("Crap g2 instance passed to instance tracker (out).\n");
	}
}
#endif

#ifndef SP_GAME
qboolean G2_SetupModelPointers(CGhoul2Info* ghlInfo);
qboolean G2_SetupModelPointers(CGhoul2Info_v& ghoul2);
qboolean G2_TestModelPointers(CGhoul2Info* ghlInfo);

//rww - RAGDOLL_BEGIN
#define NUM_G2T_TIME (2)
static int G2TimeBases[NUM_G2T_TIME];
#endif

// RAGDOLL_BEGIN
void G2API_SetTime(const int currentTime, const int clock)
{
	assert(clock >= 0 && clock < NUM_G2T_TIME);
#if G2_DEBUG_TIME
	Com_Printf("Set Time: before c%6d  s%6d", G2TimeBases[1], G2TimeBases[0]);
#endif
	G2TimeBases[clock] = currentTime;
	if (G2TimeBases[1] > G2TimeBases[0] + 200)
	{
		G2TimeBases[1] = 0; // use server time instead
		return;
	}
#if G2_DEBUG_TIME
	Com_Printf(" after c%6d  s%6d\n", G2TimeBases[1], G2TimeBases[0]);
#endif
}

int	G2API_GetTime(int argTime) // this may or may not return arg depending on ghoul2_time cvar
{
	int ret = G2TimeBases[1];
	if (!ret)
	{
		ret = G2TimeBases[0];
	}

	return ret;
}
#ifndef SP_GAME
//rww - RAGDOLL_END

//rww - Stuff to allow association of ghoul2 instances to entity numbers.
//This way, on listen servers when both the client and server are doing
//ghoul2 operations, we can copy relevant data off the client instance
//directly onto the server instance and slash the transforms and whatnot
//right in half.
#ifdef _G2_LISTEN_SERVER_OPT
CGhoul2Info_v* g2ClientAttachments[MAX_GENTITIES];
#endif
#endif
//rww - RAGDOLL_END

void G2API_AttachInstanceToEntNum(CGhoul2Info_v& ghoul2, int entityNum, qboolean server)
{ //Assign the pointers in the arrays
#ifdef _G2_LISTEN_SERVER_OPT
	if (server)
	{
		ghoul2[0].entityNum = entityNum;
	}
	else
	{
		g2ClientAttachments[entityNum] = &ghoul2;
	}
#endif
}

void G2API_ClearAttachedInstance(int entityNum)
{
#ifdef _G2_LISTEN_SERVER_OPT
	g2ClientAttachments[entityNum] = NULL;
#endif
}

void G2API_CleanEntAttachments(void)
{
#ifdef _G2_LISTEN_SERVER_OPT
	int i = 0;

	while (i < MAX_GENTITIES)
	{
		g2ClientAttachments[i] = NULL;
		i++;
	}
#endif
}

#ifdef _G2_LISTEN_SERVER_OPT
void CopyBoneCache(CBoneCache* to, CBoneCache* from);
#endif

qboolean G2API_OverrideServerWithClientData(CGhoul2Info_v& ghoul2, int modelIndex)
{
#ifndef _G2_LISTEN_SERVER_OPT
	return qfalse;
#else
	CGhoul2Info* serverInstance = &ghoul2[modelIndex];
	CGhoul2Info* clientInstance;

	if (ri.Cvar_VariableIntegerValue("dedicated"))
	{ //No client to get from!
		return qfalse;
	}

	if (!g2ClientAttachments[serverInstance->entityNum])
	{ //No clientside instance is attached to this entity
		return qfalse;
	}

	CGhoul2Info_v& g2Ref = *g2ClientAttachments[serverInstance->entityNum];
	clientInstance = &g2Ref[0];

	int frameNum = G2API_GetTime(0);

	if (clientInstance->mSkelFrameNum != frameNum)
	{ //it has to be constructed already
		return qfalse;
	}

	if (!clientInstance->mBoneCache)
	{ //that just won't do
		return qfalse;
	}

	//Just copy over the essentials
	serverInstance->aHeader = clientInstance->aHeader;
	serverInstance->animModel = clientInstance->animModel;
	serverInstance->currentAnimModelSize = clientInstance->currentAnimModelSize;
	serverInstance->currentModel = clientInstance->currentModel;
	serverInstance->currentModelSize = clientInstance->currentModelSize;
	serverInstance->mAnimFrameDefault = clientInstance->mAnimFrameDefault;
	serverInstance->mModel = clientInstance->mModel;
	serverInstance->mModelindex = clientInstance->mModelindex;
	serverInstance->mSurfaceRoot = clientInstance->mSurfaceRoot;
	serverInstance->mTransformedVertsArray = clientInstance->mTransformedVertsArray;

	if (!serverInstance->mBoneCache)
	{ //if this is the case.. I guess we can use the client one instead
		serverInstance->mBoneCache = clientInstance->mBoneCache;
	}

	//Copy the contents of the client cache over the contents of the server cache
	if (serverInstance->mBoneCache != clientInstance->mBoneCache)
	{
		CopyBoneCache(serverInstance->mBoneCache, clientInstance->mBoneCache);
	}

	serverInstance->mSkelFrameNum = clientInstance->mSkelFrameNum;
	return qtrue;
#endif
}

#ifdef SP_GAME
void RemoveBoneCache(CBoneCache* boneCache);
#else
// must be a power of two
#define MAX_G2_MODELS (65536) // was 1024: "Out of ghoul2 info slots" with big NPC scenes on a listen server (server + client share it; NicJK, 2026-12-01)
#define G2_MODEL_BITS (16)

#define G2_INDEX_MASK (MAX_G2_MODELS-1)
#endif

static size_t GetSizeOfGhoul2Info(const CGhoul2Info& g2Info)
{
	size_t size = 0;

	// This is pretty ugly, but we don't want to save everything in the CGhoul2Info object.
	size += offsetof(CGhoul2Info, mTransformedVertsArray) - offsetof(CGhoul2Info, mModelindex);

	// Surface vector + size
	size += sizeof(int);
	size += g2Info.mSlist.size() * sizeof(surfaceInfo_t);

	// Bone vector + size
	size += sizeof(int);
	size += g2Info.mBlist.size() * sizeof(boneInfo_t);

	// Bolt vector + size
	size += sizeof(int);
	size += g2Info.mBltlist.size() * sizeof(boltInfo_t);

	return size;
}

static size_t SerializeGhoul2Info(char* buffer, const CGhoul2Info& g2Info)
{
	char* base = buffer;
	size_t blockSize = 0;

	// Oh the ugliness...
	blockSize = offsetof(CGhoul2Info, mTransformedVertsArray) - offsetof(CGhoul2Info, mModelindex);
	memcpy(buffer, &g2Info.mModelindex, blockSize);
	buffer += blockSize;

	// Surfaces vector + size
	*(int*)buffer = g2Info.mSlist.size();
	buffer += sizeof(int);

	blockSize = g2Info.mSlist.size() * sizeof(surfaceInfo_t);
	memcpy(buffer, g2Info.mSlist.data(), g2Info.mSlist.size() * sizeof(surfaceInfo_t));
	buffer += blockSize;

	// Bones vector + size
	*(int*)buffer = g2Info.mBlist.size();
	buffer += sizeof(int);

	blockSize = g2Info.mBlist.size() * sizeof(boneInfo_t);
	memcpy(buffer, g2Info.mBlist.data(), g2Info.mBlist.size() * sizeof(boneInfo_t));
	buffer += blockSize;

	// Bolts vector + size
	*(int*)buffer = g2Info.mBltlist.size();
	buffer += sizeof(int);

	blockSize = g2Info.mBltlist.size() * sizeof(boltInfo_t);
	memcpy(buffer, g2Info.mBltlist.data(), g2Info.mBltlist.size() * sizeof(boltInfo_t));
	buffer += blockSize;

	return static_cast<size_t>(buffer - base);
}

static size_t DeserializeGhoul2Info(const char* buffer, CGhoul2Info& g2Info) // rend2 sp
{
	const char* base = buffer;

#ifdef SP_GAME
	size_t size = offsetof(CGhoul2Info, mTransformedVertsArray) - offsetof(CGhoul2Info, mModelindex);
#else
	size_t size = 0;

	size = offsetof(CGhoul2Info, mTransformedVertsArray) - offsetof(CGhoul2Info, mModelindex);
#endif
	memcpy(&g2Info.mModelindex, buffer, size);
	buffer += size;

	// Surfaces vector
	size = *(int*)buffer;
	buffer += sizeof(int);

	g2Info.mSlist.assign((surfaceInfo_t*)buffer, (surfaceInfo_t*)buffer + size);
	buffer += sizeof(surfaceInfo_t) * size;

	// Bones vector
	size = *(int*)buffer;
	buffer += sizeof(int);

	g2Info.mBlist.assign((boneInfo_t*)buffer, (boneInfo_t*)buffer + size);
	buffer += sizeof(boneInfo_t) * size;

	// Bolt vector
	size = *(int*)buffer;
	buffer += sizeof(int);

	g2Info.mBltlist.assign((boltInfo_t*)buffer, (boltInfo_t*)buffer + size);
	buffer += sizeof(boltInfo_t) * size;

	return static_cast<size_t>(buffer - base);
}

class Ghoul2InfoArray : public IGhoul2InfoArray
{
	std::vector<CGhoul2Info> mInfos[MAX_G2_MODELS];
	int mIds[MAX_G2_MODELS];
	std::list<int> mFreeIndecies;
	void DeleteLow(int idx)
	{
		for (size_t model = 0; model < mInfos[idx].size(); model++)
		{
			if (mInfos[idx][model].mBoneCache)
			{
				RemoveBoneCache(mInfos[idx][model].mBoneCache);
				mInfos[idx][model].mBoneCache = 0;
			}
		}

		mInfos[idx].clear();

		if ((mIds[idx] >> G2_MODEL_BITS) > (1 << (31 - G2_MODEL_BITS)))
		{
			mIds[idx] = MAX_G2_MODELS + idx; //rollover reset id to minimum value
			mFreeIndecies.push_back(idx);
		}
		else
		{
			mIds[idx] += MAX_G2_MODELS;
			mFreeIndecies.push_front(idx);
		}
	}
public:
	Ghoul2InfoArray()
	{
		int i = 0;
		for (i = 0; i < MAX_G2_MODELS; i++)
		{
			mIds[i] = MAX_G2_MODELS + i;
			mFreeIndecies.push_back(i);
		}
	}

	size_t GetSerializedSize() const
	{
		size_t size = 0;

		size += sizeof(int); // size of mFreeIndecies linked list
		size += mFreeIndecies.size() * sizeof(int);

		size += sizeof(mIds);

		for (size_t i = 0; i < MAX_G2_MODELS; i++)
		{
			size += sizeof(int); // size of the mInfos[i] vector

			for (size_t j = 0; j < mInfos[i].size(); j++)
			{
				size += GetSizeOfGhoul2Info(mInfos[i][j]);
			}
		}

		return size;
	}

	size_t Serialize(char* buffer) const
	{
		char* base = buffer;

		// Free indices
		*(int*)buffer = mFreeIndecies.size();
		buffer += sizeof(int);

		std::copy(mFreeIndecies.begin(), mFreeIndecies.end(), (int*)buffer);
		buffer += sizeof(int) * mFreeIndecies.size();

		// IDs
		memcpy(buffer, mIds, sizeof(mIds));
		buffer += sizeof(mIds);

		// Ghoul2 infos
		for (size_t i = 0; i < MAX_G2_MODELS; i++)
		{
			*(int*)buffer = mInfos[i].size();
			buffer += sizeof(int);

			for (size_t j = 0; j < mInfos[i].size(); j++)
			{
				buffer += SerializeGhoul2Info(buffer, mInfos[i][j]);
			}
		}

		return static_cast<size_t>(buffer - base);
	}

	size_t Deserialize(const char* buffer, size_t size)
	{
		const char* base = buffer;
		size_t count = 0;

		// Free indices
		count = *(int*)buffer;
		buffer += sizeof(int);

		mFreeIndecies.assign((int*)buffer, (int*)buffer + count);
		buffer += sizeof(int) * count;

		// IDs
		memcpy(mIds, buffer, sizeof(mIds));
		buffer += sizeof(mIds);

		// Ghoul2 infos
		for (size_t i = 0; i < MAX_G2_MODELS; i++)
		{
			mInfos[i].clear();

			count = *(int*)buffer;
			buffer += sizeof(int);

			mInfos[i].resize(count);

			for (size_t j = 0; j < count; j++)
			{
				buffer += DeserializeGhoul2Info(buffer, mInfos[i][j]);
			}
		}

		return static_cast<size_t>(buffer - base);
	}

#ifdef SP_GAME
	~Ghoul2InfoArray()
	{
		if (mFreeIndecies.size() < MAX_G2_MODELS)
		{
#if G2API_DEBUG
			char mess[1000];
			sprintf(mess, "************************\nLeaked %ld ghoul2info slots\n", MAX_G2_MODELS - mFreeIndecies.size());
			Com_DPrintf(mess);
#endif
			for (int i = 0; i < MAX_G2_MODELS; i++)
			{
				std::list<int>::iterator j;
				for (j = mFreeIndecies.begin(); j != mFreeIndecies.end(); ++j)
				{
					if (*j == i)
						break;
				}
				if (j == mFreeIndecies.end())
				{
#if G2API_DEBUG
					sprintf(mess, "Leaked Info idx=%d id=%d sz=%ld\n", i, mIds[i], mInfos[i].size());
					Com_DPrintf(mess);
					if (mInfos[i].size())
					{
						sprintf(mess, "%s\n", mInfos[i][0].mFileName);
						Com_DPrintf(mess);
					}
#endif
					DeleteLow(i);
				}
			}
		}
#if G2API_DEBUG
		else
		{
			Com_DPrintf("No ghoul2 info slots leaked\n");
		}
#endif
	}
#else
#if G2API_DEBUG
	~Ghoul2InfoArray()
	{
		char mess[1000];
		if (mFreeIndecies.size() < MAX_G2_MODELS)
		{
			sprintf(mess, "************************\nLeaked %d ghoul2info slots\n", MAX_G2_MODELS - mFreeIndecies.size());
			OutputDebugString(mess);
			int i;
			for (i = 0; i < MAX_G2_MODELS; i++)
			{
				list<int>::iterator j;
				for (j = mFreeIndecies.begin(); j != mFreeIndecies.end(); j++)
				{
					if (*j == i)
						break;
				}
				if (j == mFreeIndecies.end())
				{
					sprintf(mess, "Leaked Info idx=%d id=%d sz=%d\n", i, mIds[i], mInfos[i].size());
					OutputDebugString(mess);
					if (mInfos[i].size())
					{
						sprintf(mess, "%s\n", mInfos[i][0].mFileName);
						OutputDebugString(mess);
					}
				}
			}
		}
		else
		{
			OutputDebugString("No ghoul2 info slots leaked\n");
		}
	}
#endif
#endif

	int New()
	{
		if (mFreeIndecies.empty())
		{
			assert(0);
			Com_Error(ERR_FATAL, "Out of ghoul2 info slots");
		}
		// gonna pull from the front, doing a
		int idx = *mFreeIndecies.begin();
		mFreeIndecies.erase(mFreeIndecies.begin());
		return mIds[idx];
	}
#ifdef SP_GAME
	bool IsValid(int handle) const
	{
		if (handle <= 0)
		{
			return false;
		}
		assert((handle & G2_INDEX_MASK) >= 0 && (handle & G2_INDEX_MASK) < MAX_G2_MODELS); //junk handle
		if (mIds[handle & G2_INDEX_MASK] != handle) // not a valid handle, could be old
		{
#else
	bool IsValid(const int handle) const override
	{
		if (handle <= 0)
		{
#ifndef FINAL_BUILD
			Com_Printf(S_COLOR_RED "G2 WARNING: invalid handle (%d)\n", handle);
#endif
			return false;
		}

		const int index = (handle & G2_INDEX_MASK);

		if (index < 0 || index >= MAX_G2_MODELS)
		{
#ifndef FINAL_BUILD
			Com_Printf(S_COLOR_RED "G2 WARNING: handle index out of range (%d)\n", index);
#endif
			return false;
		}

		if (mIds[index] != handle)
		{
#ifndef FINAL_BUILD
			Com_Printf(S_COLOR_RED "G2 WARNING: stale or mismatched handle (%d)\n", handle);
#endif
#endif
			return false;
		}
		return true;
	}
	void Delete(int handle)
	{
		if (handle <= 0)
		{
			return;
		}
#ifdef SP_GAME
		assert(handle > 0); //null handle
#endif
		assert((handle & G2_INDEX_MASK) >= 0 && (handle & G2_INDEX_MASK) < MAX_G2_MODELS); //junk handle
		assert(mIds[handle & G2_INDEX_MASK] == handle); // not a valid handle, could be old or garbage
		if (mIds[handle & G2_INDEX_MASK] == handle)
		{
			DeleteLow(handle & G2_INDEX_MASK);
		}
	}
	std::vector<CGhoul2Info>& Get(int handle)
	{
		assert(handle > 0); //null handle
		assert((handle & G2_INDEX_MASK) >= 0 && (handle & G2_INDEX_MASK) < MAX_G2_MODELS); //junk handle
		assert(mIds[handle & G2_INDEX_MASK] == handle); // not a valid handle, could be old or garbage
		assert(!(handle <= 0 || (handle & G2_INDEX_MASK) < 0 || (handle & G2_INDEX_MASK) >= MAX_G2_MODELS || mIds[handle & G2_INDEX_MASK] != handle));

		return mInfos[handle & G2_INDEX_MASK];
	}
	const std::vector<CGhoul2Info>& Get(int handle) const
	{
		assert(handle > 0);
		assert(mIds[handle & G2_INDEX_MASK] == handle); // not a valid handle, could be old or garbage
		return mInfos[handle & G2_INDEX_MASK];
	}

#if G2API_DEBUG
#ifdef SP_GAME
	std::vector<CGhoul2Info>& GetDebug(int handle)
	{
		assert(!(handle <= 0 || (handle & G2_INDEX_MASK) < 0 || (handle & G2_INDEX_MASK) >= MAX_G2_MODELS || mIds[handle & G2_INDEX_MASK] != handle));
#else
	vector<CGhoul2Info>& GetDebug(int handle)
	{
		static vector<CGhoul2Info> null;
		if (handle <= 0 || (handle & G2_INDEX_MASK) < 0 || (handle & G2_INDEX_MASK) >= MAX_G2_MODELS || mIds[handle & G2_INDEX_MASK] != handle)
		{
			return *(vector<CGhoul2Info> *)0; // null reference, intentional
		}
#endif

		return mInfos[handle & G2_INDEX_MASK];
	}
	void TestAllAnims()
	{
		int j;
		for (j = 0; j < MAX_G2_MODELS; j++)
		{
			vector<CGhoul2Info>& ghoul2 = mInfos[j];
			int i;
			for (i = 0; i < ghoul2.size(); i++)
			{
				if (G2_SetupModelPointers(&ghoul2[i]))
				{
					G2ANIM(&ghoul2[i], "Test All");
				}
			}
		}
	}

#endif
};

static Ghoul2InfoArray* singleton = NULL;
IGhoul2InfoArray& TheGhoul2InfoArray()
{
	if (!singleton) {
		singleton = new Ghoul2InfoArray;
	}
	return *singleton;
}

#ifdef SP_GAME
#if G2API_DEBUG
std::vector<CGhoul2Info>& DebugG2Info(int handle)
{
	return ((Ghoul2InfoArray*)(&TheGhoul2InfoArray()))->GetDebug(handle);
}

CGhoul2Info& DebugG2InfoI(int handle, int item)
{
	return ((Ghoul2InfoArray*)(&TheGhoul2InfoArray()))->GetDebug(handle)[item];
}

void TestAllGhoul2Anims()
{
	((Ghoul2InfoArray*)(&TheGhoul2InfoArray()))->TestAllAnims();
}
#endif
#endif

#define PERSISTENT_G2DATA "g2infoarray"

void RestoreGhoul2InfoArray()
{
	// Create the ghoul2 info array. It can already exist here: after a vid_restart the
	// server frame (G_RunFrame) may touch ghoul2 before R_Init() runs, which creates a
	// new, empty array. Restore the stored data in that case too - otherwise every
	// entity keeps an invalid handle, loses its models and the game adds new models
	// into the wrong list (crash in G2API_AttachG2Model / G2_GetBoltMatrixLow).
	TheGhoul2InfoArray();

	size_t size = 0;
	const void* data = ri.PD_Load(PERSISTENT_G2DATA, &size);
	if (data == nullptr)
	{
		return;
	}

#ifdef _DEBUG
	size_t read =
#endif // _DEBUG
		singleton->Deserialize((const char*)data, size);
#ifdef SP_GAME
	R_Free((void*)data);
#else
	Z_Free((void*)data);
#endif
#ifdef _DEBUG
	assert(read == size);
#endif
}

void SaveGhoul2InfoArray()
{
	const size_t size = singleton->GetSerializedSize();
#ifdef SP_GAME
	void* data = R_Malloc(size, TAG_GHOUL2, qfalse);
#else
	void* data = Z_Malloc(size, TAG_GHOUL2);
#endif
	size_t written = singleton->Serialize((char*)data);

#ifdef SP_GAME
#ifdef _DEBUG
	assert(written == size);
#endif // _DEBUG
#else
	assert(written == size);
#endif

	if (!ri.PD_Store(PERSISTENT_G2DATA, data, size))
	{
		Com_Printf(S_COLOR_RED "ERROR: Failed to store persistent renderer data.\n");
	}
}

static void Ghoul2InfoArray_Free(void)
{
	if (singleton) {
		delete singleton;
		singleton = NULL;
	}
}

// this is the ONLY function to read entity states directly
#ifdef SP_GAME
void G2API_CleanGhoul2Models(CGhoul2Info_v& ghoul2)
{
#else
void G2API_CleanGhoul2Models(CGhoul2Info_v** ghoul2Ptr)
{
	if (*ghoul2Ptr)
	{
		CGhoul2Info_v& ghoul2 = *(*ghoul2Ptr);

#if 0 //rwwFIXMEFIXME: Disable this before release!!!!!! I am just trying to find a crash bug.
		extern int R_GetRNumEntities(void);
		extern void R_SetRNumEntities(int num);
		//check if this instance is actually on a refentity
		int i = 0;
		int r = R_GetRNumEntities();

		while (i < r)
		{
			if ((CGhoul2Info_v*)backEndData->entities[i].e.ghoul2 == *ghoul2Ptr)
			{
				char fName[MAX_QPATH];
				char mName[MAX_QPATH];

				if (ghoul2[0].currentModel)
				{
					strcpy(mName, ghoul2[0].currentModel->name);
				}
				else
				{
					strcpy(mName, "NULL!");
				}

				if (ghoul2[0].mFileName && ghoul2[0].mFileName[0])
				{
					strcpy(fName, ghoul2[0].mFileName);
				}
				else
				{
					strcpy(fName, "None?!");
				}

				Com_Printf("ERROR, GHOUL2 INSTANCE BEING REMOVED BELONGS TO A REFENTITY!\nThis is in caps because it's important. Tell Rich and save the following text.\n\n");
				Com_Printf("Ref num: %i\nModel: %s\nFilename: %s\n", i, mName, fName);

				R_SetRNumEntities(0); //avoid recursive error
				Com_Error(ERR_DROP, "Write down or save this error message, show it to Rich\nRef num: %i\nModel: %s\nFilename: %s\n", i, mName, fName);
			}
			i++;
		}
#endif
#endif
#ifdef _G2_GORE
	G2API_ClearSkinGore(ghoul2);
#endif

#ifdef SP_GAME
	ghoul2.~CGhoul2Info_v();
}
#else
#ifdef _FULL_G2_LEAK_CHECKING
		if (g_G2AllocServer)
		{
			g_G2ServerAlloc -= sizeof(*ghoul2Ptr);
		}
		else
		{
			g_G2ClientAlloc -= sizeof(*ghoul2Ptr);
		}
		g_Ghoul2Allocations -= sizeof(*ghoul2Ptr);
		G2_DEBUG_RemovePtrFromTracker(*ghoul2Ptr);
#endif

		delete* ghoul2Ptr;
		*ghoul2Ptr = NULL;
	}
}

qboolean G2_ShouldRegisterServer(void)
{
	vm_t* currentVM = ri.GetCurrentVM();

	if (currentVM && currentVM->slot == VM_GAME)
	{
		if (ri.Cvar_VariableIntegerValue("cl_running") &&
			ri.Com_TheHunkMarkHasBeenMade() && ShaderHashTableExists())
		{ //if the hunk has been marked then we are now loading client assets so don't load on server.
			return qfalse;
		}

		return qtrue;
	}
	return qfalse;
}
#endif

qhandle_t G2API_PrecacheGhoul2Model(const char* fileName)
{
#ifdef SP_GAME
	return RE_RegisterModel(fileName);
}

// initialise all that needs to be on a new Ghoul II model
int G2API_InitGhoul2Model(CGhoul2Info_v& ghoul2, const char* fileName, int modelIndex, const qhandle_t customSkin, const qhandle_t customShader, int modelFlags, const int lodBias)
{
	int model = -1;

	G2ERROR(fileName && fileName[0], "NULL filename");
#else
	if (G2_ShouldRegisterServer())
		return RE_RegisterServerModel(fileName);
	else
		return RE_RegisterModel(fileName);
}

void CL_InitRef(void);

// initialise all that needs to be on a new Ghoul II model
int G2API_InitGhoul2Model(CGhoul2Info_v** ghoul2Ptr, const char* fileName, int modelIndex, const qhandle_t customSkin, const qhandle_t customShader, int modelFlags, const int lodBias)
{
	int				model = 0;
	CGhoul2Info		newModel;
#endif

	// are we actually asking for a model to be loaded.
	if (!fileName || !fileName[0])
	{
		assert(0);
		return -1;
	}

#ifndef SP_GAME
	if (!(*ghoul2Ptr))
	{
		*ghoul2Ptr = new CGhoul2Info_v;
#ifdef _FULL_G2_LEAK_CHECKING
		if (g_G2AllocServer)
		{
			g_G2ServerAlloc += sizeof(CGhoul2Info_v);
		}
		else
		{
			g_G2ClientAlloc += sizeof(CGhoul2Info_v);
		}
		g_Ghoul2Allocations += sizeof(CGhoul2Info_v);
		G2_DEBUG_ShovePtrInTracker(*ghoul2Ptr);
#endif
	}

	CGhoul2Info_v& ghoul2 = *(*ghoul2Ptr);
#endif

	// find a free spot in the list
	for (model = 0; model < ghoul2.size(); model++)
	{
		if (ghoul2[model].mModelindex == -1)
		{
			ghoul2[model] = CGhoul2Info();
			break;
		}
	}
	if (model == ghoul2.size())
	{	//init should not be used to create additional models, only the first one
#ifdef SP_GAME
		assert(model < 8);	//arb, just catching run-away models (why 4 instead of 8 in MP?)
		CGhoul2Info info;
		Q_strncpyz(info.mFileName, fileName, sizeof(info.mFileName));
		info.mModelindex = 0;

		if (G2_TestModelPointers(&info))
		{
			ghoul2.push_back(CGhoul2Info());
		}
		else
		{
			return -1;
		}
	}

	Q_strncpyz(ghoul2[model].mFileName, fileName, sizeof(ghoul2[model].mFileName));
#else
		assert(ghoul2.size() < 4); //use G2API_CopySpecificG2Model to add models
		ghoul2.push_back(CGhoul2Info());
	}

	strcpy(ghoul2[model].mFileName, fileName);
#endif

	ghoul2[model].mModelindex = model;
	if (!G2_TestModelPointers(&ghoul2[model]))
	{
		ghoul2[model].mFileName[0] = 0;
		ghoul2[model].mModelindex = -1;
	}
	else
	{
		G2_Init_Bone_List(ghoul2[model].mBlist, ghoul2[model].aHeader->numBones);
		G2_Init_Bolt_List(ghoul2[model].mBltlist);
		ghoul2[model].mCustomShader = customShader;
		ghoul2[model].mCustomSkin = customSkin;
		ghoul2[model].mLodBias = lodBias;
		ghoul2[model].mAnimFrameDefault = 0;
		ghoul2[model].mFlags = 0;

		ghoul2[model].mModelBoltLink = -1;
	}
	return ghoul2[model].mModelindex;
}

qboolean G2API_SetLodBias(CGhoul2Info* ghlInfo, const int lodBias)
{
#ifdef SP_GAME
	G2ERROR(ghlInfo, "G2API_SetLodBias: NULL ghlInfo");
	if (G2_SetupModelPointers(ghlInfo))
	{
#else
	if (ghlInfo)
	{
#endif
		ghlInfo->mLodBias = lodBias;
		return qtrue;
	}
	return qfalse;
}

#ifdef SP_GAME
qboolean G2API_SetSkin(CGhoul2Info* ghlInfo, const qhandle_t customSkin, const qhandle_t renderSkin)
{
	G2ERROR(ghlInfo, "G2API_SetSkin: NULL ghlInfo");
	if (G2_SetupModelPointers(ghlInfo))
	{
		ghlInfo->mCustomSkin = customSkin;
#ifndef JK2_MODE
		if (renderSkin)
		{
			// this is going to set the surfs on/off matching the skin file
			// header moved to tr_local.h, implemented in G2_surface.cpp
			G2_SetSurfaceOnOffFromSkin(ghlInfo, renderSkin);
		}
#endif
#else
void G2_SetSurfaceOnOffFromSkin(CGhoul2Info* ghlInfo, qhandle_t renderSkin);
qboolean G2API_SetSkin(CGhoul2Info_v& ghoul2, const int modelIndex, const qhandle_t customSkin, const qhandle_t renderSkin)
{
	CGhoul2Info* ghlInfo = &ghoul2[modelIndex];

	if (ghlInfo)
	{
		ghlInfo->mCustomSkin = customSkin;
		if (renderSkin)
		{//this is going to set the surfs on/off matching the skin file
			G2_SetSurfaceOnOffFromSkin(ghlInfo, renderSkin);
		}
#endif
		return qtrue;
	}
	return qfalse;
}

qboolean G2API_SetShader(CGhoul2Info* ghlInfo, const qhandle_t customShader)
{
#ifdef SP_GAME
	G2ERROR(ghlInfo, "G2API_SetShader: NULL ghlInfo");
#endif
	if (ghlInfo)
	{
		ghlInfo->mCustomShader = customShader;
		return qtrue;
	}
	return qfalse;
}

#ifdef SP_GAME
qboolean G2API_SetSurfaceOnOff(CGhoul2Info* ghlInfo, const char* surfaceName, const int flags)
{
	G2ERROR(ghlInfo, "G2API_SetSurfaceOnOff: NULL ghlInfo");
	if (G2_SetupModelPointers(ghlInfo))
	{
		G2ERROR(!(flags & ~(G2SURFACEFLAG_OFF | G2SURFACEFLAG_NODESCENDANTS)), "G2API_SetSurfaceOnOff Illegal Flags");
		// ensure we flush the cache
		ghlInfo->mMeshFrameNum = 0;
		return G2_SetSurfaceOnOff(ghlInfo, surfaceName, flags);
	}
	return qfalse;
}
#else
qboolean G2API_SetSurfaceOnOff(CGhoul2Info_v& ghoul2, const char* surfaceName, const int flags)
{
	CGhoul2Info* ghlInfo = NULL;

	if (ghoul2.size() > 0)
	{
		ghlInfo = &ghoul2[0];
	}

	if (ghlInfo && G2_SetupModelPointers(ghlInfo))
	{
		// ensure we flush the cache
		ghlInfo->mMeshFrameNum = 0;
		return G2_SetSurfaceOnOff(ghlInfo, ghlInfo->mSlist, surfaceName, flags);
	}
	return qfalse;
}

int G2API_GetSurfaceOnOff(CGhoul2Info* ghlInfo, const char* surfaceName)
{
	if (ghlInfo)
	{
		return G2_IsSurfaceOff(ghlInfo, ghlInfo->mSlist, surfaceName);
	}
	return -1;
}
#endif

qboolean G2API_SetRootSurface(CGhoul2Info_v& ghoul2, const int modelIndex, const char* surfaceName)
{
#ifdef SP_GAME
	G2ERROR(ghoul2.IsValid(), "G2API_SetRootSurface: Invalid ghlInfo");
	G2ERROR(surfaceName, "G2API_SetRootSurface: Invalid surfaceName");

	if (G2_SetupModelPointers(ghoul2))
	{
		G2ERROR(modelIndex >= 0 && modelIndex < ghlInfo.size(), "Bad Model Index");
		if (modelIndex >= 0 && modelIndex < ghoul2.size())
		{
#else
	if (G2_SetupModelPointers(ghoul2))
	{
#endif
			return G2_SetRootSurface(ghoul2, modelIndex, surfaceName);
		}
#ifdef SP_GAME
	}
#endif

	return qfalse;
}

int G2API_AddSurface(CGhoul2Info* ghlInfo, const int surfaceNumber, const int polyNumber, const float BarycentricI, const float BarycentricJ, const int lod)
{
	if (G2_SetupModelPointers(ghlInfo))
	{
		// ensure we flush the cache
		ghlInfo->mMeshFrameNum = 0;
		return G2_AddSurface(ghlInfo, surfaceNumber, polyNumber, BarycentricI, BarycentricJ, lod);
	}
	return -1;
}

qboolean G2API_RemoveSurface(CGhoul2Info* ghlInfo, const int index)
{
	if (G2_SetupModelPointers(ghlInfo))
	{
		// ensure we flush the cache
		ghlInfo->mMeshFrameNum = 0;
		return G2_RemoveSurface(ghlInfo->mSlist, index);
	}
	return qfalse;
}

int G2API_GetParentSurface(CGhoul2Info* ghlInfo, const int index)
{
	if (G2_SetupModelPointers(ghlInfo))
	{
		return G2_GetParentSurface(ghlInfo, index);
	}
	return -1;
}

#ifdef SP_GAME
int G2API_GetSurfaceRenderStatus(CGhoul2Info* ghlInfo, const char* surfaceName)
{
	G2ERROR(surfaceName, "G2API_GetSurfaceRenderStatus: Invalid surfaceName");
#else
int G2API_GetSurfaceRenderStatus(CGhoul2Info_v& ghoul2, const int modelIndex, const char* surfaceName)
{
	CGhoul2Info* ghlInfo = &ghoul2[modelIndex];
#endif
	if (G2_SetupModelPointers(ghlInfo))
	{
		return G2_IsSurfaceRendered(ghlInfo, surfaceName, ghlInfo->mSlist);
	}
	return -1;
}

#ifdef SP_GAME
qboolean G2API_RemoveGhoul2Model(CGhoul2Info_v& ghlInfo, const int modelIndex)
{
	// sanity check
	if (!ghlInfo.size() || (ghlInfo.size() <= modelIndex) || modelIndex < 0 || (ghlInfo[modelIndex].mModelindex < 0))
	{
		// if we hit this assert then we are trying to delete a ghoul2 model on a ghoul2 instance that
		// one way or another is already gone.
		assert(0);
		return qfalse;
	}

	if (modelIndex < ghlInfo.size())
	{
#else
qboolean G2API_HasGhoul2ModelOnIndex(CGhoul2Info_v** ghlRemove, const int modelIndex)
{
	CGhoul2Info_v& ghlInfo = **ghlRemove;

	if (!ghlInfo.size() || (ghlInfo.size() <= modelIndex) || (ghlInfo[modelIndex].mModelindex == -1))
	{
		return qfalse;
	}

	return qtrue;
}

qboolean G2API_RemoveGhoul2Model(CGhoul2Info_v** ghlRemove, const int modelIndex)
{
	CGhoul2Info_v& ghlInfo = **ghlRemove;

	// sanity check
	if (!ghlInfo.size() || (ghlInfo.size() <= modelIndex) || (ghlInfo[modelIndex].mModelindex == -1))
	{
		// if we hit this assert then we are trying to delete a ghoul2 model on a ghoul2 instance that
		// one way or another is already gone.
		assert(0);
		return qfalse;
	}

	if (ghlInfo.size() > modelIndex)
	{
#endif
#ifdef _G2_GORE
		// Cleanup the gore attached to this model
		if (ghlInfo[modelIndex].mGoreSetTag)
		{
			DeleteGoreSet(ghlInfo[modelIndex].mGoreSetTag);
			ghlInfo[modelIndex].mGoreSetTag = 0;
		}
#endif

		if (ghlInfo[modelIndex].mBoneCache)
		{
			RemoveBoneCache(ghlInfo[modelIndex].mBoneCache);
			ghlInfo[modelIndex].mBoneCache = 0;
		}

		// clear out the vectors this model used.
		ghlInfo[modelIndex].mBlist.clear();
		ghlInfo[modelIndex].mBltlist.clear();
		ghlInfo[modelIndex].mSlist.clear();

		// set us to be the 'not active' state
		ghlInfo[modelIndex].mModelindex = -1;
#ifdef SP_GAME
		ghlInfo[modelIndex].mFileName[0] = 0;
		ghlInfo[modelIndex] = CGhoul2Info();
#endif

		int newSize = ghlInfo.size();

		// ! the part below doesn't exist in SP Vanilla, but it makes sence !

		// now look through the list from the back and see if there is a block of -1's we can resize off the end of the list
		for (int i = ghlInfo.size() - 1; i > -1; i--)
		{
			if (ghlInfo[i].mModelindex == -1)
			{
				newSize = i;
			}
			// once we hit one that isn't a -1, we are done.
			else
			{
				break;
			}
		}
		// do we need to resize?
		if (newSize != ghlInfo.size())
		{
			// yes, so lets do it
			ghlInfo.resize(newSize);
		}

#ifdef SP_GAME
	}

	return qtrue;
}

int G2API_GetAnimIndex(const CGhoul2Info* ghlInfo)
{
	return (ghlInfo)
		? ghlInfo->animModelIndexOffset
		: 0;
}

qboolean G2API_SetAnimIndex(CGhoul2Info* ghlInfo, const int index)
{
	// Is This A Valid G2 Model?
	if (ghlInfo)
	{
		// Is This A New Anim Index?
		if (ghlInfo->animModelIndexOffset != index)
		{
			ghlInfo->animModelIndexOffset = index;
			// Clear anim size so SetupModelPointers recalcs
			ghlInfo->currentAnimModelSize = 0;

			// Kill All Existing Animation, Blending, Etc.
			//---------------------------------------------
			for (size_t index = 0; index < ghlInfo->mBlist.size(); index++)
			{
				ghlInfo->mBlist[index].flags &= ~(BONE_ANIM_TOTAL);
				ghlInfo->mBlist[index].flags &= ~(BONE_ANGLES_TOTAL);
			}
		}
		return qtrue;
	}
	return qfalse;
#else
		// if we are not using any space, just delete the ghoul2 vector entirely
		if (!ghlInfo.size())
		{
#ifdef _FULL_G2_LEAK_CHECKING
			if (g_G2AllocServer)
			{
				g_G2ServerAlloc -= sizeof(*ghlRemove);
			}
			else
			{
				g_G2ClientAlloc -= sizeof(*ghlRemove);
			}
			g_Ghoul2Allocations -= sizeof(*ghlRemove);
#endif
			delete* ghlRemove;
			*ghlRemove = NULL;
		}
	}

	return qtrue;
}

qboolean G2API_RemoveGhoul2Models(CGhoul2Info_v** ghlRemove)
{//remove 'em ALL!
	CGhoul2Info_v& ghlInfo = **ghlRemove;
	int	modelIndex = 0;
	int newSize = 0;
	int i = 0;

	// sanity check
	if (!ghlInfo.size())
	{// if we hit this then we are trying to delete a ghoul2 model on a ghoul2 instance that
		// one way or another is already gone.
		return qfalse;
	}

	for (modelIndex = 0; modelIndex < ghlInfo.size(); modelIndex++)
	{
		if (ghlInfo[modelIndex].mModelindex == -1)
		{
			continue;
		}
#ifdef _G2_GORE
		// Cleanup the gore attached to this model
		if (ghlInfo[modelIndex].mGoreSetTag)
		{
			DeleteGoreSet(ghlInfo[modelIndex].mGoreSetTag);
			ghlInfo[modelIndex].mGoreSetTag = 0;
		}
#endif

		if (ghlInfo[modelIndex].mBoneCache)
		{
			RemoveBoneCache(ghlInfo[modelIndex].mBoneCache);
			ghlInfo[modelIndex].mBoneCache = 0;
		}

		// clear out the vectors this model used.
		ghlInfo[modelIndex].mBlist.clear();
		ghlInfo[modelIndex].mBltlist.clear();
		ghlInfo[modelIndex].mSlist.clear();

		// set us to be the 'not active' state
		ghlInfo[modelIndex].mModelindex = -1;
	}

	newSize = ghlInfo.size();
	// now look through the list from the back and see if there is a block of -1's we can resize off the end of the list
	for (i = ghlInfo.size() - 1; i > -1; i--)
	{
		if (ghlInfo[i].mModelindex == -1)
		{
			newSize = i;
		}
		// once we hit one that isn't a -1, we are done.
		else
		{
			break;
		}
	}
	// do we need to resize?
	if (newSize != ghlInfo.size())
	{
		// yes, so lets do it
		ghlInfo.resize(newSize);
	}

	// if we are not using any space, just delete the ghoul2 vector entirely
	if (!ghlInfo.size())
	{
#ifdef _FULL_G2_LEAK_CHECKING
		if (g_G2AllocServer)
		{
			g_G2ServerAlloc -= sizeof(*ghlRemove);
		}
		else
		{
			g_G2ClientAlloc -= sizeof(*ghlRemove);
		}
		g_Ghoul2Allocations -= sizeof(*ghlRemove);
#endif
		delete* ghlRemove;
		*ghlRemove = NULL;
	}
	return qtrue;
#endif
}

//check if a bone exists on skeleton without actually adding to the bone list -rww
qboolean G2API_DoesBoneExist(CGhoul2Info_v& ghoul2, const int modelIndex, const char* boneName)
{
	CGhoul2Info* ghlInfo = &ghoul2[modelIndex];

	if (G2_SetupModelPointers(ghlInfo))
	{ //model is valid
		mdxaHeader_t* mdxa = ghlInfo->currentModel->data.gla;
		if (mdxa)
		{ //get the skeleton data and iterate through the bones
			int i = 0;
			mdxaSkel_t* skel = nullptr;
			mdxaSkelOffsets_t* offsets = nullptr;

			offsets = (mdxaSkelOffsets_t*)((byte*)mdxa + sizeof(mdxaHeader_t));

			for (i = 0; i < mdxa->numBones; i++)
			{
				skel = (mdxaSkel_t*)((byte*)mdxa + sizeof(mdxaHeader_t) + offsets->offsets[i]);
				if (!Q_stricmp(skel->name, boneName))
				{ //got it
					return qtrue;
				}
			}
		}
	}

	//guess it doesn't exist
	return qfalse;
}

#ifdef SP_GAME
qboolean G2API_SetBoneAnimIndex(CGhoul2Info* ghlInfo, const int index, const int astartFrame, const int aendFrame, const int flags, const float animSpeed, const int currentTime, const float setFrame, const int blendTime)
{
	//rww - RAGDOLL_BEGIN
	if (ghlInfo && (ghlInfo->mFlags & GHOUL2_RAG_STARTED))
	{
		return qfalse;
	}
	//rww - RAGDOLL_END

	qboolean ret = qfalse;
	if (ghlInfo && G2_SetupModelPointers(ghlInfo))
	{
		G2ERROR(astartFrame >= 0, "startframe < 0");
		G2ERROR(astartFrame < ghlInfo->aHeader->numFrames, "startframe >= numframes");
		G2ERROR(aendFrame > 0, "endframe <= 0");
		G2ERROR(aendFrame <= ghlInfo->aHeader->numFrames, "endframe > numframes");
		G2ERROR(setFrame < ghlInfo->aHeader->numFrames, "setframe >= numframes");
		G2ERROR(setFrame == -1.0f || setFrame >= 0.0f, "setframe < 0 but not -1");

		// this is cruel
		if (astartFrame < 0 || astartFrame >= ghlInfo->aHeader->numFrames)
		{
			*(int*)&astartFrame = 0; // cast away const
		}
		if (aendFrame <= 0 || aendFrame > ghlInfo->aHeader->numFrames)
		{
			*(int*)&aendFrame = 1;
		}
		if (setFrame != -1.0f && (setFrame < 0.0f || setFrame >= (float)ghlInfo->aHeader->numFrames))
		{
			*(float*)&setFrame = 0.0f;
		}
		ghlInfo->mSkelFrameNum = 0;

		G2ERROR(index >= 0 && index < (int)ghlInfo->mBlist.size(), va("Out of Range Bone Index (%s)", ghlInfo->mFileName));

		if (index >= 0 && index < (int)ghlInfo->mBlist.size())
		{
			G2ERROR(ghlInfo->mBlist[index].boneNumber >= 0, va("Bone Index is not Active (%s)", ghlInfo->mFileName));
			int a_currentTime = G2API_GetTime(currentTime);

			ret = G2_Set_Bone_Anim_Index(ghlInfo->mBlist, index, astartFrame, aendFrame, flags, animSpeed, a_currentTime, setFrame, blendTime, ghlInfo->aHeader->numFrames);
			G2ANIM(ghlInfo, "G2API_SetBoneAnimIndex");
		}
	}

	G2WARNING(ret, va("G2API_SetBoneAnimIndex Failed (%s)", ghlInfo->mFileName));
	return ret;
}

qboolean G2API_SetBoneAnim(CGhoul2Info* ghlInfo, const char* boneName, const int startFrame, const int endFrame, const int flags, const float animSpeed, const int currentTime, const float setFrame, const int blendTime)
{
	qboolean ret = qfalse;
	G2ERROR(boneName, "G2API_SetBoneAnim: NULL boneName");
	if (boneName)
	{
		int a_startFrame = (startFrame < 0 || startFrame > 100000) ? 0 : startFrame;
		int a_endFrame = (endFrame < 0 || endFrame > 100000) ? 1 : endFrame;
		float a_setFrame = ((setFrame < 0.f && setFrame != -1.f) || setFrame > 100000) ? 0.f : setFrame;

		qboolean setPtrs = qfalse;
		bool res = false;
#else
//rww - RAGDOLL_BEGIN
#define		GHOUL2_RAG_STARTED						0x0010
#define		GHOUL2_RAG_FORCESOLVE					0x1000		//api-override, determine if ragdoll should be forced to continue solving even if it thinks it is settled
//rww - RAGDOLL_END

qboolean G2API_SetBoneAnimIndex(CGhoul2Info* ghlInfo, const int index, const int astartFrame, const int aendFrame, const int flags, const float animSpeed, const int currentTime, const float AsetFrame, const int blendTime)
{
	qboolean setPtrs = qfalse;
	qboolean res = qfalse;

	//rww - RAGDOLL_BEGIN
	if (ghlInfo)
	{
		res = G2_SetupModelPointers(ghlInfo);
		setPtrs = qtrue;

		if (res)
		{
			if (ghlInfo->mFlags & GHOUL2_RAG_STARTED)
			{
				return qfalse;
			}
		}
	}
	//rww - RAGDOLL_END

	int endFrame = aendFrame;
	int startFrame = astartFrame;
	float setFrame = AsetFrame;
	assert(endFrame > 0);
	assert(startFrame >= 0);
	// (MovieDuels 2026-12-02: the frame limits in this file were 10000000 - Raven's sanity check for a GLA of some 30000
	// frames. The Master _humanoid has more than 189000: an animation beyond frame 10000000 was played as frames 0 - 1.)
	assert(endFrame < 10000000);
	assert(startFrame < 10000000);
	assert(setFrame >= 0.0f || setFrame == -1.0f);
	assert(setFrame <= 10000000.0f);
	if (endFrame <= 0)
	{
		endFrame = 1;
	}
	if (endFrame >= 10000000)
	{
		endFrame = 1;
	}
	if (startFrame < 0)
	{
		startFrame = 0;
	}
	if (startFrame >= 10000000)
	{
		startFrame = 0;
	}
	if (setFrame < 0.0f && setFrame != -1.0f)
	{
		setFrame = 0.0f;
	}
	if (setFrame > 10000000.0f)
	{
		setFrame = 0.0f;
	}
	if (!setPtrs)
	{
		res = G2_SetupModelPointers(ghlInfo);
	}

	if (res && ghlInfo) // res is never true for a NULL ghlInfo; the check just makes that explicit
	{
		// ensure we flush the cache
		ghlInfo->mSkelFrameNum = 0;
		return G2_Set_Bone_Anim_Index(ghlInfo->mBlist, index, startFrame, endFrame, flags, animSpeed, currentTime, setFrame, blendTime, ghlInfo->aHeader->numFrames);
	}
	return qfalse;
}

#define _PLEASE_SHUT_THE_HELL_UP

qboolean G2API_SetBoneAnim(CGhoul2Info_v& ghoul2, const int modelIndex, const char* boneName, const int astartFrame, const int aendFrame, const int flags, const float animSpeed, const int currentTime, const float asetFrame, const int blendTime)
{
	int endFrame = aendFrame;
	int startFrame = astartFrame;
	float setFrame = asetFrame;
#ifndef _PLEASE_SHUT_THE_HELL_UP
	assert(endFrame > 0);
	assert(startFrame >= 0);
	assert(endFrame < 10000000);
	assert(startFrame < 10000000);
	assert(setFrame >= 0.0f || setFrame == -1.0f);
	assert(setFrame <= 10000000.0f);
#endif
	if (endFrame <= 0)
	{
		endFrame = 1;
	}
	if (endFrame >= 10000000)
	{
		endFrame = 1;
	}
	if (startFrame < 0)
	{
		startFrame = 0;
	}
	if (startFrame >= 10000000)
	{
		startFrame = 0;
	}
	if (setFrame < 0.0f && setFrame != -1.0f)
	{
		setFrame = 0.0f;
	}
	if (setFrame > 10000000.0f)
	{
		setFrame = 0.0f;
	}
	if (ghoul2.size() > modelIndex)
	{
		CGhoul2Info* ghlInfo = &ghoul2[modelIndex];
		qboolean setPtrs = qfalse;
		qboolean res = qfalse;
#endif

		//rww - RAGDOLL_BEGIN
		if (ghlInfo)
		{
			res = G2_SetupModelPointers(ghlInfo);
			setPtrs = qtrue;

			if (res)
			{
				if (ghlInfo->mFlags & GHOUL2_RAG_STARTED)
				{
					return qfalse;
				}
			}
		}
		//rww - RAGDOLL_END

		if (!setPtrs)
		{
			res = G2_SetupModelPointers(ghlInfo);
		}

		if (res && ghlInfo) // res is never true for a NULL ghlInfo; the check just makes that explicit
		{
			// ensure we flush the cache
			ghlInfo->mSkelFrameNum = 0;
#ifdef SP_GAME
			int a_currentTime = G2API_GetTime(currentTime);
			return G2_Set_Bone_Anim(ghlInfo, ghlInfo->mBlist, boneName, a_startFrame, a_endFrame, flags, animSpeed, a_currentTime, a_setFrame, blendTime);
		}
	}
	return qfalse;
}

qboolean G2API_GetBoneAnim(CGhoul2Info* ghlInfo, const char* boneName, const int currentTime, float* currentFrame,
	int* startFrame, int* endFrame, int* flags, float* animSpeed, qhandle_t* modelList)
{
	G2ERROR(boneName, "G2API_GetBoneAnim: NULL boneName");
#else
			return G2_Set_Bone_Anim(ghlInfo, ghlInfo->mBlist, boneName, startFrame, endFrame, flags, animSpeed, currentTime, setFrame, blendTime);
		}
	}
	return qfalse;
}

qboolean G2API_GetBoneAnim(CGhoul2Info_v& ghoul2, const int modelIndex, const char* boneName, const int currentTime, float* currentFrame, int* startFrame, int* endFrame, int* flags, float* animSpeed, int* modelList)
{
#endif

	assert(startFrame != endFrame); //this is bad
	assert(startFrame != flags); //this is bad
	assert(endFrame != flags); //this is bad
	assert(currentFrame != animSpeed); //this is bad

#ifdef SP_GAME
	if (G2_SetupModelPointers(ghlInfo))
	{
		int a_CurrentTime = G2API_GetTime(currentTime);
#else
	CGhoul2Info* ghlInfo = &ghoul2[modelIndex];

	if (G2_SetupModelPointers(ghlInfo))
	{
		const int a_CurrentTime = G2API_GetTime(currentTime);
		const qboolean ret = G2_Get_Bone_Anim(ghlInfo, ghlInfo->mBlist, boneName, a_CurrentTime, currentFrame, startFrame, endFrame, flags, animSpeed, modelList, ghlInfo->mModelindex);
#endif
#ifdef _DEBUG
		if (*endFrame < 1)
		{
			*endFrame = 1;
		}
		// (MovieDuels 2026-12-02: the frame limits in this file were 10000000 - Raven's sanity check for a GLA of some 30000
		// frames. The Master _humanoid has more than 189000: an animation beyond frame 10000000 was played as frames 0 - 1.)
		if (*endFrame > 10000000)
		{
			*endFrame = 1;
		}
		if (*startFrame < 0)
		{
			*startFrame = 0;
		}
		if (*startFrame > 10000000)
		{
			*startFrame = 1;
		}
		if (*currentFrame < 0.0f)
		{
			*currentFrame = 0.0f;
		}
		if (*currentFrame > 10000000)
		{
			*currentFrame = 1;
		}
#endif

#ifdef SP_GAME
		qboolean ret = G2_Get_Bone_Anim(ghlInfo, ghlInfo->mBlist, boneName, a_CurrentTime, currentFrame, startFrame, endFrame, flags, animSpeed);
		return ret;
	}

	G2WARNING(ret, "G2API_GetBoneAnim Failed");
	return qfalse;
}

qboolean G2API_GetBoneAnimIndex(CGhoul2Info* ghlInfo, const int iBoneIndex, const int currentTime, float* currentFrame,
	int* startFrame, int* endFrame, int* flags, float* animSpeed, qhandle_t* modelList)
{
	qboolean ret = qfalse;
	if (G2_SetupModelPointers(ghlInfo))
	{
		int a_currentTime = G2API_GetTime(currentTime);

		if (iBoneIndex >= 0 && iBoneIndex < (int)ghlInfo->mBlist.size())
		{
			if ((ghlInfo->mBlist[iBoneIndex].flags & (BONE_ANIM_OVERRIDE_LOOP | BONE_ANIM_OVERRIDE)))
			{
				int sf = 0, ef = 0;
				ret = G2_Get_Bone_Anim_Index(
					ghlInfo->mBlist,// boneInfo_v &blist,
					iBoneIndex,		// const int index,
					a_currentTime,	// const int a_currentTime,
					currentFrame,	// float *currentFrame,
					&sf,			// int *startFrame,
					&ef,			// int *endFrame,
					flags,			// int *flags,
					animSpeed,		// float *retAnimSpeed,
					ghlInfo->aHeader->numFrames
				);

				G2ERROR(sf >= 0, "returning startframe<0");
				G2ERROR(sf < ghlInfo->aHeader->numFrames, "returning startframe>=numframes");
				G2ERROR(ef > 0, "returning endframe<=0");
				G2ERROR(ef <= ghlInfo->aHeader->numFrames, "returning endframe>numframes");

				if (currentFrame)
				{
					G2ERROR(*currentFrame >= 0.0f, "returning currentframe<0");
					G2ERROR(((int)(*currentFrame)) < ghlInfo->aHeader->numFrames, "returning currentframe>=numframes");
				}
				if (endFrame)
				{
					*endFrame = ef;
				}
				if (startFrame)
				{
					*startFrame = sf;
				}
			}
		}
	}
	if (!ret)
	{
		if (endFrame) *endFrame = 1;
		if (startFrame) *startFrame = 0;
		if (flags) *flags = 0;
		if (currentFrame) *currentFrame = 0.0f;
		if (animSpeed) *animSpeed = 1.0f;
	}
	G2NOTE(ret, "G2API_GetBoneAnimIndex Failed");
	return ret;
}
#else
		return ret;
	}
	return qfalse;
}
#endif

qboolean G2API_GetAnimRange(CGhoul2Info* ghlInfo, const char* boneName, int* startFrame, int* endFrame)
{
#ifdef SP_GAME
	G2ERROR(boneName, "G2API_GetAnimRange: NULL boneName");
#endif
	assert(startFrame != endFrame); //this is bad

#ifdef SP_GAME
	if (boneName && G2_SetupModelPointers(ghlInfo))
	{
#else
	if (G2_SetupModelPointers(ghlInfo))
	{
#endif
		qboolean ret = G2_Get_Bone_Anim_Range(ghlInfo, ghlInfo->mBlist, boneName, startFrame, endFrame);
#ifdef SP_GAME
		G2ANIM(ghlInfo, "G2API_GetAnimRange");
#endif
#ifdef _DEBUG
		assert(*endFrame > 0);
		assert(*endFrame < 10000000);
		assert(*startFrame >= 0);
		assert(*startFrame < 10000000);
#ifndef SP_GAME
		if (*endFrame < 1)
		{
			*endFrame = 1;
		}
		if (*endFrame > 10000000)
		{
			*endFrame = 1;
		}
		if (*startFrame < 0)
		{
			*startFrame = 0;
		}
		if (*startFrame > 10000000)
		{
			*startFrame = 1;
		}
#endif
#endif
		return ret;
	}
	return qfalse;
}

#ifdef SP_GAME
qboolean G2API_GetAnimRangeIndex(CGhoul2Info* ghlInfo, const int boneIndex, int* startFrame, int* endFrame)
{
	if (G2_SetupModelPointers(ghlInfo))
	{
		G2ERROR(boneIndex >= 0 && boneIndex < (int)ghlInfo->mBlist.size(), "Bad Bone Index");
		if (boneIndex >= 0 && boneIndex < (int)ghlInfo->mBlist.size())
		{
			return G2_Get_Bone_Anim_Range_Index(ghlInfo->mBlist, boneIndex, startFrame, endFrame);
		}
	}
	return qfalse;
}
#endif

qboolean G2API_PauseBoneAnim(CGhoul2Info* ghlInfo, const char* boneName, const int currentTime)
{
#ifdef SP_GAME
	G2ERROR(boneName, "G2API_PauseBoneAnim: NULL boneName");
	if (G2_SetupModelPointers(ghlInfo))
	{
		int a_currentTime = G2API_GetTime(currentTime);
		return G2_Pause_Bone_Anim(ghlInfo, ghlInfo->mBlist, boneName, a_currentTime);
	}
	G2WARNING(ret, "G2API_PauseBoneAnim Failed");
	return qfalse;
}

qboolean G2API_PauseBoneAnimIndex(CGhoul2Info* ghlInfo, const int boneIndex, const int currentTime)
{
	if (G2_SetupModelPointers(ghlInfo))
	{
		int a_currentTime = G2API_GetTime(currentTime);

		if (boneIndex >= 0 && boneIndex < (int)ghlInfo->mBlist.size())
		{
			return G2_Pause_Bone_Anim_Index(ghlInfo->mBlist, boneIndex, a_currentTime, ghlInfo->aHeader->numFrames);
		}
	}

	G2WARNING(ret, "G2API_PauseBoneAnimIndex Failed");
	return qfalse;
}
#else
	if (G2_SetupModelPointers(ghlInfo))
	{
		return G2_Pause_Bone_Anim(ghlInfo, ghlInfo->mBlist, boneName, currentTime);
	}
	return qfalse;
}
#endif

qboolean G2API_IsPaused(CGhoul2Info* ghlInfo, const char* boneName)
{
#ifdef SP_GAME
	G2ERROR(boneName, "G2API_IsPaused: NULL boneName");
	if (G2_SetupModelPointers(ghlInfo))
	{
		return G2_IsPaused(ghlInfo, ghlInfo->mBlist, boneName);
#else
	if (G2_SetupModelPointers(ghlInfo))
	{
		return G2_IsPaused(ghlInfo->mFileName, ghlInfo->mBlist, boneName);
#endif
	}
	return qfalse;
}

qboolean G2API_StopBoneAnimIndex(CGhoul2Info* ghlInfo, const int index)
{
#ifdef SP_GAME
	G2ERROR(ghlInfo, "G2API_StopBoneAnimIndex: NULL ghlInfo");
	if (G2_SetupModelPointers(ghlInfo))
	{
		if (index >= 0 && index < (int)ghlInfo->mBlist.size())
		{
#else
	if (G2_SetupModelPointers(ghlInfo))
	{
#endif
			return G2_Stop_Bone_Anim_Index(ghlInfo->mBlist, index);
		}
#ifdef SP_GAME
	}
#endif
	return qfalse;
}

qboolean G2API_StopBoneAnim(CGhoul2Info* ghlInfo, const char* boneName)
{
#ifdef SP_GAME
	G2ERROR(boneName, "G2API_StopBoneAnim: NULL boneName");
	if (G2_SetupModelPointers(ghlInfo))
	{
		return G2_Stop_Bone_Anim(ghlInfo, ghlInfo->mBlist, boneName);
	}
	G2WARNING(ret, "G2API_StopBoneAnim Failed");
	return qfalse;
}

static qboolean G2API_SetBoneAnglesOffsetIndex(CGhoul2Info* ghlInfo, const int index, const vec3_t angles, const int flags,
	const Eorientations yaw, const Eorientations pitch, const Eorientations roll,
	qhandle_t*, int blendTime, int AcurrentTime, const vec3_t offset)
{
	//rww - RAGDOLL_BEGIN
	if (ghlInfo && ghlInfo->mFlags & GHOUL2_RAG_STARTED)
	{
		return qfalse;
	}
	//rww - RAGDOLL_END

	qboolean ret = qfalse;
	if (ghlInfo && G2_SetupModelPointers(ghlInfo))
	{
		int currentTime = G2API_GetTime(AcurrentTime);
		// ensure we flush the cache
		ghlInfo->mSkelFrameNum = 0;
		G2ERROR(index >= 0 && index < (int)ghlInfo->mBlist.size(), "G2API_SetBoneAnglesIndex:Invalid bone index");
		if (index >= 0 && index < (int)ghlInfo->mBlist.size())
		{
			ret = G2_Set_Bone_Angles_Index(ghlInfo, ghlInfo->mBlist, index, angles, flags, yaw, pitch, roll, blendTime, currentTime);
		}
	}
	G2WARNING(ret, "G2API_SetBoneAnglesIndex Failed");
	return ret;
}

qboolean G2API_SetBoneAnglesIndex(CGhoul2Info* ghlInfo, const int index, const vec3_t angles, const int flags,
	const Eorientations yaw, const Eorientations pitch, const Eorientations roll,
	qhandle_t*, int blendTime, int AcurrentTime)
{
	return G2API_SetBoneAnglesOffsetIndex(ghlInfo, index, angles, flags, yaw, pitch, roll, 0, blendTime, AcurrentTime, nullptr);
}

qboolean G2API_SetBoneAnglesOffset(CGhoul2Info* ghlInfo, const char* boneName, const vec3_t angles, const int flags,
	const Eorientations up, const Eorientations left, const Eorientations forward,
	qhandle_t*, int blendTime, int AcurrentTime, const vec3_t offset)
{
	//rww - RAGDOLL_BEGIN
	if (ghlInfo && ghlInfo->mFlags & GHOUL2_RAG_STARTED)
	{
		return qfalse;
	}
	//rww - RAGDOLL_END

	qboolean ret = qfalse;
	G2ERROR(boneName, "NULL boneName");
	if (boneName && ghlInfo && G2_SetupModelPointers(ghlInfo))
	{
		int currentTime = G2API_GetTime(AcurrentTime);
		// ensure we flush the cache
		ghlInfo->mSkelFrameNum = 0;
		ret = G2_Set_Bone_Angles(ghlInfo, ghlInfo->mBlist, boneName, angles, flags, up, left, forward, blendTime, currentTime);
	}
	G2WARNING(ret, "G2API_SetBoneAngles Failed");
	return ret;
}

qboolean G2API_SetBoneAngles(CGhoul2Info* ghlInfo, const char* boneName, const vec3_t angles, const int flags,
	const Eorientations up, const Eorientations left, const Eorientations forward,
	qhandle_t*, int blendTime, int AcurrentTime)
{
	return G2API_SetBoneAnglesOffset(ghlInfo, boneName, angles, flags, up, left, forward, 0, blendTime, AcurrentTime, nullptr);
}

qboolean G2API_SetBoneAnglesMatrixIndex(
	CGhoul2Info* ghlInfo, const int index, const mdxaBone_t& matrix, const int flags,
	qhandle_t* modelList, int blendTime, int currentTime)
{
	if (G2_SetupModelPointers(ghlInfo))
	{
		currentTime = G2API_GetTime(currentTime);
		// ensure we flush the cache
		ghlInfo->mSkelFrameNum = 0;
		G2ERROR(index >= 0 && index < (int)ghlInfo->mBlist.size(), "Bad Bone Index");
		if (index >= 0 && index < (int)ghlInfo->mBlist.size())
		{
			return G2_Set_Bone_Angles_Matrix_Index(ghlInfo->mBlist, index, matrix, flags, blendTime, currentTime);
		}
	}
	return qfalse;
}

qboolean G2API_SetBoneAnglesMatrix(
	CGhoul2Info* ghlInfo, const char* boneName, const mdxaBone_t& matrix, const int flags,
	qhandle_t* modelList, int blendTime, int currentTime)
{
	G2ERROR(boneName, "G2API_SetBoneAnglesMatrix: NULL boneName");
	if (G2_SetupModelPointers(ghlInfo))
	{
		currentTime = G2API_GetTime(currentTime);
		// ensure we flush the cache
		ghlInfo->mSkelFrameNum = 0;
		return G2_Set_Bone_Angles_Matrix(ghlInfo, ghlInfo->mBlist, boneName, matrix, flags, blendTime, currentTime);
	}
	return qfalse;
}
#else
	if (G2_SetupModelPointers(ghlInfo))
	{
		return G2_Stop_Bone_Anim(ghlInfo->mFileName, ghlInfo->mBlist, boneName);
	}
	return qfalse;
}

qboolean G2API_SetBoneAnglesIndex(CGhoul2Info* ghlInfo, const int index, const vec3_t angles, const int flags, const Eorientations yaw, const Eorientations pitch, const Eorientations roll, qhandle_t* modelList, const int blendTime, const int AcurrentTime)
{
	qboolean setPtrs = qfalse;
	qboolean res = qfalse;

	if (ghlInfo)
	{
		res = G2_SetupModelPointers(ghlInfo);
		setPtrs = qtrue;

		if (res)
		{
			if (ghlInfo->mFlags & GHOUL2_RAG_STARTED)
			{
				return qfalse;
			}
		}
	}

	if (!setPtrs)
	{
		res = G2_SetupModelPointers(ghlInfo);
	}

	if (res && ghlInfo) // res is never true for a NULL ghlInfo; the check just makes that explicit
	{
		// ensure we flush the cache
		ghlInfo->mSkelFrameNum = 0;
		return G2_Set_Bone_Angles_Index(ghlInfo->mBlist, index, angles, flags, yaw, pitch, roll, modelList, ghlInfo->mModelindex, blendTime, AcurrentTime);
	}

	return qfalse;
}

qboolean G2API_SetBoneAngles(CGhoul2Info_v& ghoul2, const int modelIndex, const char* boneName, const vec3_t angles, const int flags, const Eorientations up, const Eorientations left, const Eorientations forward, qhandle_t* modelList, const int blendTime, const int currentTime)
{
	if (ghoul2.size() > modelIndex)
	{
		CGhoul2Info* ghlInfo = &ghoul2[modelIndex];
		qboolean setPtrs = qfalse;
		qboolean res = qfalse;

		// rww - RAGDOLL_BEGIN
		if (ghlInfo)
		{
			res = G2_SetupModelPointers(ghlInfo);
			setPtrs = qtrue;

			if (res)
			{
				if (ghlInfo->mFlags & GHOUL2_RAG_STARTED)
				{
					return qfalse;
				}
			}
		}
		// rww - RAGDOLL_END

		if (!setPtrs)
		{
			res = G2_SetupModelPointers(ghoul2);
		}

		if (res && ghlInfo) // res is never true for a NULL ghlInfo; the check just makes that explicit
		{
			// ensure we flush the cache
			ghlInfo->mSkelFrameNum = 0;
			return G2_Set_Bone_Angles(ghlInfo, ghlInfo->mBlist, boneName, angles, flags, up, left, forward, modelList, ghlInfo->mModelindex, blendTime, currentTime);
		}
	}
	return qfalse;
}

qboolean G2API_SetBoneAnglesMatrixIndex(CGhoul2Info* ghlInfo, const int index, const mdxaBone_t& matrix, const int flags, qhandle_t* modelList, const int blendTime, const int currentTime)
{
	if (G2_SetupModelPointers(ghlInfo))
	{
		// ensure we flush the cache
		ghlInfo->mSkelFrameNum = 0;
		return G2_Set_Bone_Angles_Matrix_Index(ghlInfo->mBlist, index, matrix, flags, modelList, ghlInfo->mModelindex, blendTime, currentTime);
	}
	return qfalse;
}

qboolean G2API_SetBoneAnglesMatrix(CGhoul2Info* ghlInfo, const char* boneName, const mdxaBone_t& matrix, const int flags, const qhandle_t* modelList, const int blendTime, const int currentTime)
{
	if (G2_SetupModelPointers(ghlInfo))
	{
		// ensure we flush the cache
		ghlInfo->mSkelFrameNum = 0;
		return G2_Set_Bone_Angles_Matrix(ghlInfo->mFileName, ghlInfo->mBlist, boneName, matrix, flags, modelList, ghlInfo->mModelindex, blendTime, currentTime);
	}
	return qfalse;
}
#endif

qboolean G2API_StopBoneAnglesIndex(CGhoul2Info* ghlInfo, const int index)
{
	if (G2_SetupModelPointers(ghlInfo))
	{
		// ensure we flush the cache
		ghlInfo->mSkelFrameNum = 0;
#ifdef SP_GAME
		G2ERROR(index >= 0 && index < (int)ghlInfo->mBlist.size(), "Bad Bone Index");
		if (index >= 0 && index < (int)ghlInfo->mBlist.size())
		{
#endif
			return G2_Stop_Bone_Angles_Index(ghlInfo->mBlist, index);
		}
#ifdef SP_GAME
	}
#endif
	return qfalse;
}

qboolean G2API_StopBoneAngles(CGhoul2Info* ghlInfo, const char* boneName)
{
#ifdef SP_GAME
	if (boneName && G2_SetupModelPointers(ghlInfo))
	{
		// ensure we flush the cache
		ghlInfo->mSkelFrameNum = 0;
		return G2_Stop_Bone_Angles(
			ghlInfo, ghlInfo->mBlist, boneName);
	}
	return qfalse;
}
#else
	if (G2_SetupModelPointers(ghlInfo))
	{
		// ensure we flush the cache
		ghlInfo->mSkelFrameNum = 0;
		return G2_Stop_Bone_Angles(
			ghlInfo->mFileName, ghlInfo->mBlist, boneName);
	}
	return qfalse;
}

// the bolts of this model as the renderer draws them in this frame, or as always (GHOUL2_BOLTS_AS_DRAWN; 2026-12-22)
void G2API_BoltsAsDrawn(CGhoul2Info_v& ghoul2, const int modelIndex, const qboolean on)
{
	if (modelIndex < 0 || modelIndex >= ghoul2.size())
	{
		return;
	}
	if (on)
	{
		ghoul2[modelIndex].mFlags |= GHOUL2_BOLTS_AS_DRAWN;
	}
	else
	{
		ghoul2[modelIndex].mFlags &= ~GHOUL2_BOLTS_AS_DRAWN;
	}
}
#endif

void G2API_AbsurdSmoothing(CGhoul2Info_v& ghoul2, qboolean status)
{
	assert(ghoul2.size());
	CGhoul2Info* ghlInfo = &ghoul2[0];

#ifdef SP_GAME
#ifndef REND2_SP
	if (status)
	{ //turn it on
		ghlInfo->mFlags |= GHOUL2_CRAZY_SMOOTH;
	}
	else
	{ //off
		ghlInfo->mFlags &= ~GHOUL2_CRAZY_SMOOTH;
	}
#endif
#else
	if (status)
	{ //turn it on
		ghlInfo->mFlags |= GHOUL2_CRAZY_SMOOTH;
	}
	else
	{ //off
		ghlInfo->mFlags &= ~GHOUL2_CRAZY_SMOOTH;
	}
#endif
}

//rww - RAGDOLL_BEGIN
class CRagDollParams;
void G2_SetRagDoll(CGhoul2Info_v& ghoul2_v, CRagDollParams* parms);
void G2API_SetRagDoll(CGhoul2Info_v& ghoul2, CRagDollParams* parms)
{
	G2_SetRagDoll(ghoul2, parms);
}

void G2_ResetRagDoll(CGhoul2Info_v& ghoul2_v);
void G2API_ResetRagDoll(CGhoul2Info_v& ghoul2)
{
	G2_ResetRagDoll(ghoul2);
}
//rww - RAGDOLL_END

#ifdef SP_GAME
qboolean G2API_RemoveBone(CGhoul2Info* ghlInfo, const char* boneName)
{
	G2ERROR(boneName, "G2API_RemoveBone: NULL boneName");

	if (boneName && G2_SetupModelPointers(ghlInfo))
	{
#else
qboolean G2API_RemoveBone(CGhoul2Info_v& ghoul2, const int modelIndex, const char* boneName)
{
	CGhoul2Info* ghlInfo = &ghoul2[modelIndex];

	if (G2_SetupModelPointers(ghlInfo))
	{
#endif
		// ensure we flush the cache
		ghlInfo->mSkelFrameNum = 0;
		return G2_Remove_Bone(ghlInfo, ghlInfo->mBlist, boneName);
	}
	return qfalse;
}

// This is G2API_AnimateG2Models
void G2API_AnimateG2ModelsRag(CGhoul2Info_v& ghoul2, const int AcurrentTime, CRagDollUpdateParams* params)
{
	int model = 0;
	int currentTime = G2API_GetTime(AcurrentTime);

	// Walk the list and find all models that are active
	for (model = 0; model < ghoul2.size(); model++)
	{
		if (ghoul2[model].mModel)
		{
			G2_Animate_Bone_List(ghoul2, currentTime, model, params);
		}
	}
}
// rww - RAGDOLL_END

int G2_Find_Bone_Rag(const CGhoul2Info* ghlInfo, const boneInfo_v& blist, const char* boneName);
#define RAG_PCJ						(0x00001)
#define RAG_EFFECTOR				(0x00100)

static boneInfo_t* G2_GetRagBoneConveniently(CGhoul2Info_v& ghoul2, const char* boneName)
{
	assert(ghoul2.size());
	CGhoul2Info* ghlInfo = &ghoul2[0];

	if (!(ghlInfo->mFlags & GHOUL2_RAG_STARTED))
	{ // can't do this if not in ragdoll
		return NULL;
	}

	int boneIndex = G2_Find_Bone_Rag(ghlInfo, ghlInfo->mBlist, boneName);

	if (boneIndex < 0)
	{ // bad bone specification
		return NULL;
	}

	boneInfo_t* bone = &ghlInfo->mBlist[boneIndex];

	if (!(bone->flags & BONE_ANGLES_RAGDOLL))
	{ // only want to return rag bones
		return NULL;
	}

	return bone;
}

qboolean G2API_RagPCJConstraint(CGhoul2Info_v& ghoul2, const char* boneName, vec3_t min, vec3_t max)
{
	boneInfo_t* bone = G2_GetRagBoneConveniently(ghoul2, boneName);

	if (!bone)
	{
		return qfalse;
	}

	if (!(bone->RagFlags & RAG_PCJ))
	{ // this function is only for PCJ bones
		return qfalse;
	}

	VectorCopy(min, bone->minAngles);
	VectorCopy(max, bone->maxAngles);

	return qtrue;
}

qboolean G2API_RagPCJGradientSpeed(CGhoul2Info_v& ghoul2, const char* boneName, const float speed)
{
	boneInfo_t* bone = G2_GetRagBoneConveniently(ghoul2, boneName);

	if (!bone)
	{
		return qfalse;
	}

	if (!(bone->RagFlags & RAG_PCJ))
	{ // this function is only for PCJ bones
		return qfalse;
	}

	bone->overGradSpeed = speed;

	return qtrue;
}

qboolean G2API_RagEffectorGoal(CGhoul2Info_v& ghoul2, const char* boneName, vec3_t pos)
{
	boneInfo_t* bone = G2_GetRagBoneConveniently(ghoul2, boneName);

	if (!bone)
	{
		return qfalse;
	}

	if (!(bone->RagFlags & RAG_EFFECTOR))
	{ // this function is only for effectors
		return qfalse;
	}

	if (!pos)
	{ // go back to none in case we have one then
		bone->hasOverGoal = false;
	}
	else
	{
		VectorCopy(pos, bone->overGoalSpot);
		bone->hasOverGoal = true;
	}
	return qtrue;
}

qboolean G2API_GetRagBonePos(CGhoul2Info_v& ghoul2, const char* boneName, vec3_t pos, vec3_t entAngles, vec3_t entPos, vec3_t entScale)
{ //do something?
	return qfalse;
}

qboolean G2API_RagEffectorKick(CGhoul2Info_v& ghoul2, const char* boneName, vec3_t velocity)
{
	boneInfo_t* bone = G2_GetRagBoneConveniently(ghoul2, boneName);

	if (!bone)
	{
		return qfalse;
	}

	if (!(bone->RagFlags & RAG_EFFECTOR))
	{ //this function is only for effectors
		return qfalse;
	}

	bone->epVelocity[2] = 0;
	VectorAdd(bone->epVelocity, velocity, bone->epVelocity);
	bone->physicsSettled = false;

	return qtrue;
}

qboolean G2API_RagForceSolve(CGhoul2Info_v& ghoul2, const qboolean force)
{
	assert(ghoul2.size());
	CGhoul2Info* ghlInfo = &ghoul2[0];

	if (!(ghlInfo->mFlags & GHOUL2_RAG_STARTED))
	{ //can't do this if not in ragdoll
		return qfalse;
	}

	if (force)
	{
		ghlInfo->mFlags |= GHOUL2_RAG_FORCESOLVE;
	}
	else
	{
		ghlInfo->mFlags &= ~GHOUL2_RAG_FORCESOLVE;
	}

	return qtrue;
}

qboolean G2_SetBoneIKState(CGhoul2Info_v& ghoul2, const int time, const char* boneName, const int ikState, sharedSetBoneIKStateParams_t* params);

qboolean G2API_SetBoneIKState(CGhoul2Info_v& ghoul2, const int time, const char* boneName, const int ikState, sharedSetBoneIKStateParams_t* params)
{
#ifndef SP_GAME
	if (ikState == IKS_FOOT_IK)
	{
		// (MD team) foot IK numbers from the MP cgame (cg_players.c CG_FootIK; q_shared.h IKS_FOOT_IK): the matrix of SP's
		// G2API_SetBoneAnglesMatrix(..., BONE_FOOT_IK) call, row by row in pcjMins, pcjMaxs, origin, angles
		if (!boneName || !params || !ghoul2.size() || !ghoul2[0].mFileName[0])
		{
			return qfalse;
		}
		const float* from[4] = { params->pcjMins, params->pcjMaxs, params->origin, params->angles };
		mdxaBone_t matrix;
		for (int k = 0; k < 12; k++)
		{
			matrix.matrix[k / 4][k % 4] = from[k / 3][k % 3];
		}
		return G2API_SetBoneAnglesMatrix(&ghoul2[0], boneName, matrix, BONE_FOOT_IK, nullptr, 0, time);
	}
	if (ikState == IKS_BONE_MATRIX)
	{
		// Apply a server-provided physics-ragdoll bone matrix in the model's own axes.
		if (!boneName || !params || !ghoul2.size() || !ghoul2[0].mFileName[0])
		{
			return qfalse;
		}
		if (!params->pcjOverrides)
		{
			return G2API_StopBoneAngles(&ghoul2[0], boneName);
		}
		const float* from[4] = { params->pcjMins, params->pcjMaxs, params->origin, params->angles };
		mdxaBone_t matrix;
		for (int k = 0; k < 12; k++)
		{
			matrix.matrix[k / 4][k % 4] = from[k / 3][k % 3];
		}
		return G2API_SetBoneAnglesMatrix(&ghoul2[0], boneName, matrix, params->pcjOverrides, nullptr, params->blendTime, time);
	}
#endif
	return G2_SetBoneIKState(ghoul2, time, boneName, ikState, params);
}

qboolean G2_IKMove(CGhoul2Info_v& ghoul2, int time, sharedIKMoveParams_t* params);

qboolean G2API_IKMove(CGhoul2Info_v& ghoul2, const int time, sharedIKMoveParams_t* params)
{
	return G2_IKMove(ghoul2, time, params);
}

qboolean G2API_RemoveBolt(CGhoul2Info* ghlInfo, const int index)
{
	if (G2_SetupModelPointers(ghlInfo))
	{
		return G2_Remove_Bolt(ghlInfo->mBltlist, index);
	}
	return qfalse;
}

#ifdef SP_GAME
int G2API_AddBolt(CGhoul2Info* ghlInfo, const char* boneName)
{
	//	assert(ghoul2.size()>modelIndex);
	if (boneName && G2_SetupModelPointers(ghlInfo))
	{
#else
int G2API_AddBolt(CGhoul2Info_v& ghoul2, const int modelIndex, const char* boneName)
{
	if (ghoul2.size() > modelIndex)
	{
		CGhoul2Info* ghlInfo = &ghoul2[modelIndex];
		if (G2_SetupModelPointers(ghlInfo))
		{
#endif
		return G2_Add_Bolt(ghlInfo, ghlInfo->mBltlist, ghlInfo->mSlist, boneName);
	}
#ifndef SP_GAME
	}
#endif
	return -1;
}

int G2API_AddBoltSurfNum(CGhoul2Info* ghlInfo, const int surfIndex)
{
	if (G2_SetupModelPointers(ghlInfo))
	{
		return G2_Add_Bolt_Surf_Num(
			ghlInfo, ghlInfo->mBltlist, ghlInfo->mSlist, surfIndex);
	}
	return -1;
}

#ifdef SP_GAME
qboolean G2API_AttachG2Model(CGhoul2Info* ghlInfo, CGhoul2Info* ghlInfoTo, int toBoltIndex, int toModel)
{
	qboolean ret = qfalse;

	if (G2_SetupModelPointers(ghlInfo) && G2_SetupModelPointers(ghlInfoTo))
	{
		G2ERROR(toBoltIndex >= 0 && toBoltIndex < (int)ghlInfoTo->mBltlist.size(), "Invalid Bolt Index");
		G2ERROR(ghlInfoTo->mBltlist.size() > 0, "Empty Bolt List");

		assert(toBoltIndex >= 0);

		if (toBoltIndex >= 0 && ghlInfoTo->mBltlist.size())
		{
			// make sure we have a model to attach, a model to attach to, and a bolt on that model
			if (((ghlInfoTo->mBltlist[toBoltIndex].boneNumber != -1) || (ghlInfoTo->mBltlist[toBoltIndex].surfaceNumber != -1)))
			{
				// encode the bolt address into the model bolt link
				toModel &= MODEL_AND;
				toBoltIndex &= BOLT_AND;
				ghlInfo->mModelBoltLink = (toModel << MODEL_SHIFT) | (toBoltIndex << BOLT_SHIFT);
				ret = qtrue;
			}
		}
	}
	G2WARNING(ret, "G2API_AttachG2Model Failed");
	return ret;
}
#else
qboolean G2API_AttachG2Model(CGhoul2Info_v& ghlInfo, const int modelFrom, CGhoul2Info_v& ghoul2To, int toBoltIndex, int toModel)
{
	assert(toBoltIndex >= 0);
	if (toBoltIndex < 0)
	{
		return qfalse;
	}

	if (G2_SetupModelPointers(ghlInfo) && G2_SetupModelPointers(ghoul2To))
	{
		// make sure we have a model to attach, a model to attach to, and a
		// bolt on that model
		if ((ghlInfo.size() > modelFrom) && (ghoul2To.size() > toModel) &&
			((ghoul2To[toModel].mBltlist[toBoltIndex].boneNumber != -1) ||
				(ghoul2To[toModel].mBltlist[toBoltIndex].surfaceNumber != -1)))
		{
			// encode the bolt address into the model bolt link
			toModel &= MODEL_AND;
			toBoltIndex &= BOLT_AND;
			ghlInfo[modelFrom].mModelBoltLink =
				(toModel << MODEL_SHIFT) | (toBoltIndex << BOLT_SHIFT);
			return qtrue;
		}
	}
	return qfalse;
}
#endif

void G2API_SetBoltInfo(CGhoul2Info_v& ghoul2, const int modelIndex, const int boltInfo)
{
	if (ghoul2.size() > modelIndex)
	{
		ghoul2[modelIndex].mModelBoltLink = boltInfo;
	}
}

qboolean G2API_DetachG2Model(CGhoul2Info* ghlInfo)
{
	if (G2_SetupModelPointers(ghlInfo))
	{
		ghlInfo->mModelBoltLink = -1;
		return qtrue;
	}
	return qfalse;
}

#ifdef SP_GAME
qboolean G2API_AttachEnt(int* boltInfo, CGhoul2Info* ghlInfoTo, int toBoltIndex, int entNum, int toModelNum)
{
	qboolean ret = qfalse;

	G2ERROR(boltInfo, "NULL boltInfo");
	if (!boltInfo)
	{
		return qfalse;
	}

	if (!ghlInfoTo || !G2_SetupModelPointers(ghlInfoTo))
	{
		*boltInfo = 0;
		G2WARNING(ret, "G2API_AttachEnt Failed (no model or setup failed)");
		return qfalse;
	}

	const int bltCount = (int)ghlInfoTo->mBltlist.size();

	// validate bolt index bounds
	if (bltCount <= 0 || toBoltIndex < 0 || toBoltIndex >= bltCount)
	{
		Com_Printf("G2API_AttachEnt: invalid toBoltIndex %d for model %s (num bolts %d), entNum %d\n",
			toBoltIndex,
			(ghlInfoTo->mFileName && ghlInfoTo->mFileName[0]) ? ghlInfoTo->mFileName : "<unknown>",
			bltCount,
			entNum);
		*boltInfo = 0;
		G2WARNING(ret, "G2API_AttachEnt Failed (invalid bolt index)");
		return qfalse;
	}

	// safe to index now
	const boltInfo_t& bolt = ghlInfoTo->mBltlist[toBoltIndex];
	if (bolt.boneNumber != -1 || bolt.surfaceNumber != -1)
	{
		toModelNum &= MODEL_AND;
		toBoltIndex &= BOLT_AND;
		entNum &= ENTITY_AND;

		*boltInfo = (toBoltIndex << BOLT_SHIFT) |
			(toModelNum << MODEL_SHIFT) |
			(entNum << ENTITY_SHIFT);

		ret = qtrue;
	}
	else
	{
		*boltInfo = 0;
	}

	G2WARNING(ret, "G2API_AttachEnt Failed");
	return ret;
}

void G2API_DetachEnt(int* boltInfo)
{
	G2ERROR(boltInfo, "G2API_DetachEnt: NULL boltInfo");
	if (boltInfo)
	{
		*boltInfo = 0;
	}
}
#else
qboolean G2API_AttachEnt(int* boltInfo, CGhoul2Info_v& ghoul2, const int modelIndex, int toBoltIndex, int entNum, int toModelNum)
{
	CGhoul2Info* ghlInfoTo = &ghoul2[modelIndex];

	if (boltInfo && G2_SetupModelPointers(ghlInfoTo))
	{
		// make sure we have a model to attach, a model to attach to, and a
		// bolt on that model
		if (ghlInfoTo->mBltlist.size() &&
			((ghlInfoTo->mBltlist[toBoltIndex].boneNumber != -1) ||
				(ghlInfoTo->mBltlist[toBoltIndex].surfaceNumber != -1)))
		{
			// encode the bolt address into the model bolt link
			toModelNum &= MODEL_AND;
			toBoltIndex &= BOLT_AND;
			entNum &= ENTITY_AND;
			*boltInfo = (toBoltIndex << BOLT_SHIFT) |
				(toModelNum << MODEL_SHIFT) |
				(entNum << ENTITY_SHIFT);
			return qtrue;
		}
	}
	return qfalse;
}

qboolean gG2_GBMNoReconstruct;
qboolean gG2_GBMUseSPMethod;

qboolean G2API_GetBoltMatrix_SPMethod(CGhoul2Info_v& ghoul2, const int modelIndex, const int boltIndex, mdxaBone_t* matrix, const vec3_t angles, const vec3_t position, const int frameNum, qhandle_t* modelList, const vec3_t scale)
{
	vec3_t noScale = { 0.0f, 0.0f, 0.0f };
	if (!scale)
	{
		// no scale given (NULL): no scaling, instead of reading through a null pointer (2026-10-24)
		scale = noScale;
	}
	assert(ghoul2.size() > modelIndex);

	if (ghoul2.size() > modelIndex)
	{
		CGhoul2Info* ghlInfo = &ghoul2[modelIndex];

		if (ghlInfo &&
			(boltIndex < (int)ghlInfo->mBltlist.size()) &&
			boltIndex >= 0)
		{
			// make sure we have transformed the skeleton
			if (!gG2_GBMNoReconstruct)
			{
				G2_ConstructGhoulSkeleton(ghoul2, frameNum, true, scale);
			}

			gG2_GBMNoReconstruct = qfalse;

			mdxaBone_t scaled;
			mdxaBone_t* use = nullptr;
			use = &ghlInfo->mBltlist[boltIndex].position;

			if (scale[0] || scale[1] || scale[2])
			{
				scaled = *use;
				use = &scaled;

				// scale the bolt position by the scale factor for this model
				// since at this point its still in model space
				if (scale[0])
				{
					scaled.matrix[0][3] *= scale[0];
				}
				if (scale[1])
				{
					scaled.matrix[1][3] *= scale[1];
				}
				if (scale[2])
				{
					scaled.matrix[2][3] *= scale[2];
				}
			}

			// pre generate the world matrix
			G2_GenerateWorldMatrix(angles, position);

			VectorNormalize((float*)use->matrix[0]);
			VectorNormalize((float*)use->matrix[1]);
			VectorNormalize((float*)use->matrix[2]);

			Mat3x4_Multiply(matrix, &worldMatrix, use);
			return qtrue;
		}
	}
	return qfalse;
}

#define G2ERROR(exp, m) ((void)0) // rwwFIXMEFIXME: This is because I'm lazy.
#define G2WARNING(exp, m) ((void)0)
#define G2NOTE(exp, m) ((void)0)
#define G2ANIM(ghlInfo, m) ((void)0)
#endif

bool G2_NeedsRecalc(CGhoul2Info* ghlInfo, const int frameNum);

#ifdef SP_GAME
qboolean G2API_GetBoltMatrix(CGhoul2Info_v& ghoul2, const int modelIndex, const int boltIndex, mdxaBone_t* matrix, const vec3_t angles, const vec3_t position, const int frameNum, qhandle_t* modelList, const vec3_t scale)
{
	G2ERROR(ghoul2.IsValid(), "Invalid ghlInfo");
	G2ERROR(matrix, "NULL matrix");
	G2ERROR(modelIndex >= 0 && modelIndex < ghoul2.size(), "Invalid ModelIndex");
#else
void G2_GetBoltMatrixLow(CGhoul2Info& ghoul2, const int boltNum, const vec3_t scale, mdxaBone_t& retMatrix);
void G2_GetBoneMatrixLow(const CGhoul2Info& ghoul2, const int boneNum, const vec3_t scale, mdxaBone_t& retMatrix, mdxaBone_t*& retBasepose, mdxaBone_t*& retBaseposeInv);

qboolean G2API_GetBoltMatrix(CGhoul2Info_v& ghoul2, const int modelIndex, const int boltIndex, mdxaBone_t* matrix, const vec3_t angles, const vec3_t position, const int frameNum, qhandle_t* modelList, vec3_t scale)
{
	vec3_t noScale = { 0.0f, 0.0f, 0.0f };
	if (!scale)
	{
		// no scale given (NULL): no scaling, instead of reading through a null pointer (2026-10-24)
		scale = noScale;
	}
	G2ERROR(matrix, "NULL matrix");
	G2ERROR(
		modelIndex >= 0 && modelIndex < ghoul2.size(),
		"Invalid modelIndex");
#endif
	const static mdxaBone_t identityMatrix =
	{
		{
			{ 0.0f, -1.0f, 0.0f, 0.0f },
			{ 1.0f, 0.0f, 0.0f, 0.0f },
			{ 0.0f, 0.0f, 1.0f, 0.0f }
		}
	};

	G2_GenerateWorldMatrix(angles, position);
	if (G2_SetupModelPointers(ghoul2))
	{
		if (matrix && modelIndex >= 0 && modelIndex < ghoul2.size())
		{
			int tframeNum = G2API_GetTime(frameNum);
			CGhoul2Info* ghlInfo = &ghoul2[modelIndex];
			G2ERROR
			(boltIndex >= 0 && (boltIndex < ghlInfo->mBltlist.size()),
				va("Invalid Bolt Index (%d:%s)",
					boltIndex,
					ghlInfo->mFileName));

			if (boltIndex >= 0 && ghlInfo && (boltIndex < (int)ghlInfo->mBltlist.size()))
			{
				mdxaBone_t bolt;

				if (G2_NeedsRecalc(ghlInfo, tframeNum))
				{
					G2_ConstructGhoulSkeleton(ghoul2, tframeNum, true, scale);
				}

				G2_GetBoltMatrixLow(*ghlInfo, boltIndex, scale, bolt);

				// scale the bolt position by the scale factor for this model
				// since at this point its still in model space
				if (scale[0])
				{
					bolt.matrix[0][3] *= scale[0];
				}

				if (scale[1])
				{
					bolt.matrix[1][3] *= scale[1];
				}

				if (scale[2])
				{
					bolt.matrix[2][3] *= scale[2];
				}

				VectorNormalize((float*)&bolt.matrix[0]);
				VectorNormalize((float*)&bolt.matrix[1]);
				VectorNormalize((float*)&bolt.matrix[2]);

				Mat3x4_Multiply(matrix, &worldMatrix, &bolt);
#if G2API_DEBUG
				for (int i = 0; i < 3; i++)
				{
					for (int j = 0; j < 4; j++)
					{
						assert(!_isnan(matrix->matrix[i][j]));
					}
				}
#endif // _DEBUG
				G2ANIM(ghlInfo, "G2API_GetBoltMatrix");

#ifndef SP_GAME
				if (!gG2_GBMUseSPMethod)
				{
					// this is horribly stupid and I hate it. But lots of game
					// code is written to assume this 90 degree offset thing.
					mdxaBone_t rotMat, tempMatrix;
					vec3_t newangles = { 0, 270, 0 };
					Create_Matrix(newangles, &rotMat);

					// make the model space matrix we have for this bolt into a
					// world matrix
					Mat3x4_Multiply(&tempMatrix, &worldMatrix, &bolt);
					vec3_t origin;
					origin[0] = tempMatrix.matrix[0][3];
					origin[1] = tempMatrix.matrix[1][3];
					origin[2] = tempMatrix.matrix[2][3];
					tempMatrix.matrix[0][3] =
						tempMatrix.matrix[1][3] =
						tempMatrix.matrix[2][3] = 0;
					Mat3x4_Multiply(matrix, &tempMatrix, &rotMat);
					matrix->matrix[0][3] = origin[0];
					matrix->matrix[1][3] = origin[1];
					matrix->matrix[2][3] = origin[2];
				}
				else
				{ // reset it
					gG2_GBMUseSPMethod = qfalse;
				}
#endif

				return qtrue;
			}
		}
	}
	else
	{
		G2WARNING(0, "G2API_GetBoltMatrix Failed on empty or bad model");
	}
	Mat3x4_Multiply(matrix, &worldMatrix, (mdxaBone_t*)&identityMatrix);
	return qfalse;
}

void G2API_ListSurfaces(CGhoul2Info* ghlInfo)
{
	if (G2_SetupModelPointers(ghlInfo))
	{
		G2_List_Model_Surfaces(ghlInfo->mFileName);
	}
}

void G2API_ListBones(CGhoul2Info* ghlInfo, const int frame)
{
	if (G2_SetupModelPointers(ghlInfo))
	{
		G2_List_Model_Bones(ghlInfo->mFileName);
	}
}

// decide if we have Ghoul2 models associated with this ghoul list or not
qboolean G2API_HaveWeGhoul2Models(CGhoul2Info_v& ghoul2)
{
	if (ghoul2.size())
	{
		for (int i = 0; i < ghoul2.size(); i++)
		{
			if (ghoul2[i].mModelindex != -1)
			{
				return qtrue;
			}
		}
	}
	return qfalse;
}

// run through the Ghoul2 models and set each of the mModel values to the
// correct one from the cgs.gameModel offset lsit
#ifdef SP_GAME
void G2API_SetGhoul2ModelIndexes(CGhoul2Info_v& ghoul2, qhandle_t* modelList, const qhandle_t* skinList)
{
	G2ERROR(ghoul2.IsValid(), "Invalid ghlInfo");
	for (int i = 0; i < ghoul2.size(); i++)
	{
		if (ghoul2[i].mModelindex != -1)
		{
			ghoul2[i].mSkin = skinList[ghoul2[i].mCustomSkin];
		}
	}
}
#else
void G2API_SetGhoul2model_indexes(CGhoul2Info_v& ghoul2, qhandle_t* modelList, qhandle_t* skinList)
{
	return;
#if 0
	int i;
	if (&ghoul2)
	{
		for (i = 0; i < ghoul2.size(); i++)
		{
			if (ghoul2[i].mModelindex != -1)
			{
				// broken into 3 lines for debugging, STL is a pain to view...
				//
				int imodel_index = ghoul2[i].mModelindex;
				qhandle_t mModel = modelList[imodel_index];
				ghoul2[i].mModel = mModel;

				ghoul2[i].mSkin = skinList[ghoul2[i].mCustomSkin];
			}
		}
	}
#endif
}
#endif

char* G2API_GetAnimFileNameIndex(const qhandle_t modelIndex)
{
	model_t* mod_m = R_GetModelByHandle(modelIndex);

#ifdef SP_GAME
	G2ERROR(mod_m && mod_m->data.glm, "G2API_GetAnimFileNameIndex: Bad Model");
	if (mod_m && mod_m->data.glm && mod_m->data.glm->header)
	{
#endif
		return mod_m->data.glm->header->animName;
	}
#ifdef SP_GAME
	return "";
}

// As above, but gets the internal embedded name, not the name of the disk file.
// This is needed for some unfortunate jiggery-hackery to do with frameskipping & the animevents.cfg file
char* G2API_GetAnimFileInternalNameIndex(const qhandle_t modelIndex)
{
	model_t* mod_a = R_GetModelByHandle(modelIndex);

	G2ERROR(mod_a && mod_a->data.gla, "G2API_GetAnimFileInternalNameIndex: Bad Model");
	if (mod_a && mod_a->data.gla)
	{
		return mod_a->data.gla->name;
	}
	return "";
}
#endif

qboolean G2API_GetAnimFileName(CGhoul2Info* ghlInfo, char** filename)
{
	if (G2_SetupModelPointers(ghlInfo))
	{
		return G2_GetAnimFileName(ghlInfo->mFileName, filename);
	}
	return qfalse;
}

#ifdef SP_GAME
/*
=======================
SV_QsortEntityNumbers
=======================
*/
static int QDECL QsortDistance(const void* a, const void* b)
{
	const float& ea = ((CCollisionRecord*)a)->mDistance;
	const float& eb = ((CCollisionRecord*)b)->mDistance;
	return (ea < eb) ? -1 : 1;
}

void G2API_CollisionDetect(CCollisionRecord* collRecMap, CGhoul2Info_v& ghoul2, const vec3_t angles, const vec3_t position, const int frame_Number, int entNum, vec3_t rayStart, vec3_t rayEnd, vec3_t scale, CMiniHeap* G2VertSpace, EG2_Collision eG2TraceType, int useLod, float fRadius)
{
	// not exactly correct, but doesn't matter
	G2ERROR(ghoul2.IsValid(), "G2API_CollisionDetect: Invalid ghlInfo");
	G2ERROR(collRecMap, "G2API_CollisionDetect: NULL Collision Rec");

	if (G2_SetupModelPointers(ghoul2) && collRecMap)
	{
		int frameNumber = G2API_GetTime(frame_Number);
		vec3_t transRayStart, transRayEnd;

		// make sure we have transformed the whole skeletons for each model
		G2_ConstructGhoulSkeleton(ghoul2, frameNumber, true, scale);

		// pre generate the world matrix - used to transform the incoming ray
		G2_GenerateWorldMatrix(angles, position);

		ri.GetG2VertSpaceServer()->ResetHeap();

		// now having done that, time to build the model
#ifdef _G2_GORE
		G2_TransformModel(ghoul2, frameNumber, scale, ri.GetG2VertSpaceServer(), useLod, false);
#else
		G2_TransformModel(ghoul2, frameNumber, scale, ri.GetG2VertSpaceServer(), useLod);
#endif

		// model is built. Lets check to see if any triangles are actually hit.
		// first up, translate the ray to model space
		TransformAndTranslatePoint(rayStart, transRayStart, &worldMatrixInv);
		TransformAndTranslatePoint(rayEnd, transRayEnd, &worldMatrixInv);

		// now walk each model and check the ray against each poly - sigh, this is SO expensive. I wish there was a better way to do this.
#ifdef _G2_GORE
		G2_TraceModels(ghoul2, transRayStart, transRayEnd, collRecMap, entNum, eG2TraceType, useLod, fRadius, 0, 0, 0, 0, 0, qfalse);
#else
		G2_TraceModels(ghoul2, transRayStart, transRayEnd, collRecMap, entNum, eG2TraceType, useLod, fRadius);
#endif

		ri.GetG2VertSpaceServer()->ResetHeap();
		// now sort the resulting array of collision records so they are distance ordered
		qsort(collRecMap, MAX_G2_COLLISIONS, sizeof(CCollisionRecord), QsortDistance);
		G2ANIM(ghoul2, "G2API_CollisionDetect");
	}
}
#else
/*
=======================
SV_Qsortentity_numbers
=======================
*/
static int QDECL QsortDistance(const void* a, const void* b)
{
	const float& ea = ((CollisionRecord_t*)a)->mDistance;
	const float& eb = ((CollisionRecord_t*)b)->mDistance;

	if (ea < eb)
	{
		return -1;
	}
	return 1;
}

static bool G2_NeedRetransform(CGhoul2Info* g2, const int frameNum)
{
	// see if we need to do another transform
	bool needTrans = false;
	for (auto& bone : g2->mBlist)
	{
		float time = 0.0f;
		if (bone.pauseTime)
		{
			time = (bone.pauseTime - bone.startTime) / 50.0f;
		}
		else
		{
			time = (frameNum - bone.startTime) / 50.0f;
		}

		const int newFrame = bone.startFrame + (time * bone.animSpeed);
		if (newFrame < bone.endFrame ||
			(bone.flags & BONE_ANIM_OVERRIDE_LOOP) ||
			(bone.flags & BONE_NEED_TRANSFORM))
		{
			// ok, we're gonna have to do it. bone is apparently animating.
			bone.flags &= ~BONE_NEED_TRANSFORM;
			needTrans = true;
		}
	}

	return needTrans;
}

void G2API_CollisionDetectCache(CollisionRecord_t* collRecMap, CGhoul2Info_v& ghoul2, const vec3_t angles, const vec3_t position, int frameNumber, int entNum, vec3_t rayStart, vec3_t rayEnd, vec3_t scale, IHeapAllocator* G2VertSpace, int traceFlags, int useLod, float fRadius)
{
	// this will store off the transformed verts for the next trace - this is
	// slower, but for models that do not animate frequently it is much much
	// faster. -rww
	if (G2_SetupModelPointers(ghoul2))
	{
		vec3_t transRayStart, transRayEnd;

		int tframeNum = G2API_GetTime(frameNumber);

		// make sure we have transformed the whole skeletons for each model
		if (G2_NeedRetransform(&ghoul2[0], tframeNum) ||
			!ghoul2[0].mTransformedVertsArray)
		{
			// optimization, only create new transform space if we need to,
			// otherwise store it off!
			int i = 0;
			while (i < ghoul2.size())
			{
				CGhoul2Info& g2 = ghoul2[i];

				if (!g2.mTransformedVertsArray ||
					!(g2.mFlags & GHOUL2_ZONETRANSALLOC))
				{
					// reworked so we only alloc once!  if we have a pointer,
					// but not a ghoul2_zonetransalloc flag, then that means it
					// is a miniheap pointer. Just stomp over it.
					int iSize =
						g2.currentModel->data.glm->header->numSurfaces * sizeof(size_t); // (2026-12-22: 4 was half of it, 64 bit)
					g2.mTransformedVertsArray =
						(size_t*)Z_Malloc(iSize, TAG_GHOUL2, qtrue);
				}

				g2.mFlags |= GHOUL2_ZONETRANSALLOC;

				i++;
			}
			G2_ConstructGhoulSkeleton(ghoul2, frameNumber, true, scale);
			G2VertSpace->ResetHeap();

			// now having done that, time to build the model
#ifdef _G2_GORE
			G2_TransformModel(
				ghoul2,
				frameNumber,
				scale,
				G2VertSpace,
				useLod,
				false);
#else
			G2_TransformModel(ghoul2, frameNumber, scale, G2VertSpace, useLod);
#endif
		}

		// pre generate the world matrix - used to transform the incoming ray
		G2_GenerateWorldMatrix(angles, position);

		// model is built. Lets check to see if any triangles are actually hit.
		// first up, translate the ray to model space
		TransformAndTranslatePoint(rayStart, transRayStart, &worldMatrixInv);
		TransformAndTranslatePoint(rayEnd, transRayEnd, &worldMatrixInv);

		// now walk each model and check the ray against each poly - sigh, this
		// is SO expensive. I wish there was a better way to do this.
		G2_TraceModels(
			ghoul2,
			transRayStart,
			transRayEnd,
			collRecMap,
			entNum,
			traceFlags,
			useLod,
			fRadius
#ifdef _G2_GORE
			,
			0,
			0,
			0,
			0,
			0,
			qfalse
#endif
		);

		int i = 0;
		for (i = 0;
			i < MAX_G2_COLLISIONS && collRecMap[i].mEntityNum != -1;
			i++)
		{
		}

		// now sort the resulting array of collision records so they are
		// distance ordered
		qsort(collRecMap, i, sizeof(CollisionRecord_t), QsortDistance);
	}
}

void G2API_CollisionDetect(CollisionRecord_t* collRecMap, CGhoul2Info_v& ghoul2, const vec3_t angles, const vec3_t position, int frameNumber, int entNum, vec3_t rayStart, vec3_t rayEnd, vec3_t scale, IHeapAllocator* G2VertSpace, int traceFlags, int useLod, float fRadius)
{
	if (G2_SetupModelPointers(ghoul2))
	{
		vec3_t transRayStart, transRayEnd;

		// make sure we have transformed the whole skeletons for each model
		G2_ConstructGhoulSkeleton(ghoul2, frameNumber, true, scale);

		// pre generate the world matrix - used to transform the incoming ray
		G2_GenerateWorldMatrix(angles, position);

		G2VertSpace->ResetHeap();

		// now having done that, time to build the model
#ifdef _G2_GORE
		G2_TransformModel(
			ghoul2, frameNumber, scale, G2VertSpace, useLod, false);
#else
		G2_TransformModel(ghoul2, frameNumber, scale, G2VertSpace, useLod);
#endif

		// model is built. Lets check to see if any triangles are actually hit.
		// first up, translate the ray to model space
		TransformAndTranslatePoint(rayStart, transRayStart, &worldMatrixInv);
		TransformAndTranslatePoint(rayEnd, transRayEnd, &worldMatrixInv);

		// now walk each model and check the ray against each poly - sigh, this
		// is SO expensive. I wish there was a better way to do this.
		G2_TraceModels(
			ghoul2,
			transRayStart,
			transRayEnd,
			collRecMap,
			entNum,
			traceFlags,
			useLod,
			fRadius
#ifdef _G2_GORE
			,
			0,
			0,
			0,
			0,
			0,
			qfalse
#endif
		);

		int i = 0;
		for (i = 0;
			i < MAX_G2_COLLISIONS && collRecMap[i].mEntityNum != -1;
			i++)
		{
		}

		// now sort the resulting array of collision records so they are
		// distance ordered
		qsort(collRecMap, i, sizeof(CollisionRecord_t), QsortDistance);
	}
}
#endif

qboolean G2API_SetGhoul2ModelFlags(CGhoul2Info* ghlInfo, const int flags)
{
	if (G2_SetupModelPointers(ghlInfo))
	{
		ghlInfo->mFlags &= GHOUL2_NEWORIGIN;
		ghlInfo->mFlags |= flags;
		return qtrue;
	}
	return qfalse;
}

int G2API_GetGhoul2ModelFlags(CGhoul2Info* ghlInfo)
{
	if (G2_SetupModelPointers(ghlInfo))
	{
		return (ghlInfo->mFlags & ~GHOUL2_NEWORIGIN);
	}
	return 0;
}

// given a boltmatrix, return in vec a normalised vector for the axis requested in flags
#ifdef SP_GAME
void G2API_GiveMeVectorFromMatrix(mdxaBone_t& boltMatrix, Eorientations flags, vec3_t& vec)
{
	switch (flags)
	{
	case ORIGIN:
		vec[0] = boltMatrix.matrix[0][3];
		vec[1] = boltMatrix.matrix[1][3];
		vec[2] = boltMatrix.matrix[2][3];
		break;
	case POSITIVE_Y:
		vec[0] = boltMatrix.matrix[0][1];
		vec[1] = boltMatrix.matrix[1][1];
		vec[2] = boltMatrix.matrix[2][1];
		break;
	case POSITIVE_X:
		vec[0] = boltMatrix.matrix[0][0];
		vec[1] = boltMatrix.matrix[1][0];
		vec[2] = boltMatrix.matrix[2][0];
		break;
	case POSITIVE_Z:
		vec[0] = boltMatrix.matrix[0][2];
		vec[1] = boltMatrix.matrix[1][2];
		vec[2] = boltMatrix.matrix[2][2];
		break;
	case NEGATIVE_Y:
		vec[0] = -boltMatrix.matrix[0][1];
		vec[1] = -boltMatrix.matrix[1][1];
		vec[2] = -boltMatrix.matrix[2][1];
		break;
	case NEGATIVE_X:
		vec[0] = -boltMatrix.matrix[0][0];
		vec[1] = -boltMatrix.matrix[1][0];
		vec[2] = -boltMatrix.matrix[2][0];
		break;
	case NEGATIVE_Z:
		vec[0] = -boltMatrix.matrix[0][2];
		vec[1] = -boltMatrix.matrix[1][2];
		vec[2] = -boltMatrix.matrix[2][2];
		break;
	}
}

// copy a model from one ghoul2 instance to another, and reset the root surface on the new model if need be
// NOTE if modelIndex = -1 then copy all the models
void G2API_CopyGhoul2Instance(const CGhoul2Info_v& ghoul2From, CGhoul2Info_v& ghoul2To, int modelIndex)
{
	G2ERROR(ghoul2From.IsValid(), "G2API_CopyGhoul2Instance: Invalid ghlInfo");

	if (ghoul2From.IsValid())
	{
		ghoul2To.DeepCopy(ghoul2From);

#ifdef _G2_GORE //check through gore stuff then, as well.
		int model = 0;

		//(since we are sharing this gore set with the copied instance we will have to increment
		//the reference count - if the goreset is "removed" while the refcount is > 0, the refcount
		//is decremented to avoid giving other instances an invalid pointer -rww)
		while (model < ghoul2To.size())
		{
			if (ghoul2To[model].mGoreSetTag)
			{
				CGoreSet* gore = FindGoreSet(ghoul2To[model].mGoreSetTag);
				assert(gore);
				if (gore)
				{
					gore->mRefCount++;
				}
			}

			model++;
		}
#endif
		G2ANIM(ghoul2From, "G2API_CopyGhoul2Instance (source)");
		G2ANIM(ghoul2To, "G2API_CopyGhoul2Instance (dest)");
	}
}

char* G2API_GetSurfaceName(CGhoul2Info* ghlInfo, const int surfNumber)
{
	static char noSurface[1] = "";
#else
void G2API_GiveMeVectorFromMatrix(mdxaBone_t* boltMatrix, Eorientations flags, vec3_t vec)
{
	switch (flags)
	{
	case ORIGIN:
		vec[0] = boltMatrix->matrix[0][3];
		vec[1] = boltMatrix->matrix[1][3];
		vec[2] = boltMatrix->matrix[2][3];
		break;
	case POSITIVE_Y:
		vec[0] = boltMatrix->matrix[0][1];
		vec[1] = boltMatrix->matrix[1][1];
		vec[2] = boltMatrix->matrix[2][1];
		break;
	case POSITIVE_X:
		vec[0] = boltMatrix->matrix[0][0];
		vec[1] = boltMatrix->matrix[1][0];
		vec[2] = boltMatrix->matrix[2][0];
		break;
	case POSITIVE_Z:
		vec[0] = boltMatrix->matrix[0][2];
		vec[1] = boltMatrix->matrix[1][2];
		vec[2] = boltMatrix->matrix[2][2];
		break;
	case NEGATIVE_Y:
		vec[0] = -boltMatrix->matrix[0][1];
		vec[1] = -boltMatrix->matrix[1][1];
		vec[2] = -boltMatrix->matrix[2][1];
		break;
	case NEGATIVE_X:
		vec[0] = -boltMatrix->matrix[0][0];
		vec[1] = -boltMatrix->matrix[1][0];
		vec[2] = -boltMatrix->matrix[2][0];
		break;
	case NEGATIVE_Z:
		vec[0] = -boltMatrix->matrix[0][2];
		vec[1] = -boltMatrix->matrix[1][2];
		vec[2] = -boltMatrix->matrix[2][2];
		break;
	}
}

int G2API_CopyGhoul2Instance(const CGhoul2Info_v& ghoul2From, CGhoul2Info_v& ghoul2To, const int modelIndex)
{
	assert(modelIndex == -1); // copy individual bolted parts is not used in jk2 and I didn't want to deal with it
	// if ya want it, we will add it back correctly

//G2ERROR(ghoul2From.IsValid(),"Invalid ghlInfo");
	if (ghoul2From.IsValid())
	{
#ifdef _DEBUG
		if (ghoul2To.IsValid())
		{
			assert(!"Copying to a valid g2 instance?!");

			if (ghoul2To[0].mBoneCache)
			{
				assert(!"Instance has a bonecache too.. it's gonna get stomped");
			}
		}
#endif
		ghoul2To.DeepCopy(ghoul2From);

#ifdef _G2_GORE //check through gore stuff then, as well.
		int model = 0;

		while (model < ghoul2To.size())
		{
			if (ghoul2To[model].mGoreSetTag)
			{
				CGoreSet* gore = FindGoreSet(ghoul2To[model].mGoreSetTag);
				assert(gore);
				gore->mRefCount++;
			}

			model++;
		}
#endif
		//G2ANIM(ghoul2From,"G2API_CopyGhoul2Instance (source)");
		//G2ANIM(ghoul2To,"G2API_CopyGhoul2Instance (dest)");
	}

	return -1;
}

void G2API_CopySpecificG2Model(CGhoul2Info_v& ghoul2From,
	const int modelFrom,
	CGhoul2Info_v& ghoul2To,
	const int modelTo)
{
	// Ensure we actually have a model to copy from
	if (ghoul2From.size() <= modelFrom)
	{
#ifdef _DEBUG
		Com_Printf("G2API_CopySpecificG2Model: modelFrom index %d out of range (size %zu)\n",
			modelFrom, ghoul2From.size());
#endif
		return;
	}

	// If destination vector is too small, resize it
	if (ghoul2To.size() <= modelTo)
	{
#ifdef _DEBUG
		if (modelTo >= 5 && ri.Cvar_VariableIntegerValue("developer")) // (the holstered weapons take more: only for developers)
		{
			Com_Printf("G2API_CopySpecificG2Model: WARNING — modelTo index %d exceeds expected limit (max 4)\n",
				modelTo);
		}
#endif
		ghoul2To.resize(modelTo + 1);
	}

	// If the destination slot is valid, clear its bone cache before overwriting
	if (ghoul2To.IsValid() && ghoul2To.size() > modelTo)
	{
		if (ghoul2To[modelTo].mBoneCache)
		{
			RemoveBoneCache(ghoul2To[modelTo].mBoneCache);
			ghoul2To[modelTo].mBoneCache = nullptr;
		}
	}

	// Perform the actual copy
	ghoul2To[modelTo] = ghoul2From[modelFrom];
}

// This version will automatically copy everything about this model, and make a new one if necessary.
void G2API_DuplicateGhoul2Instance(const CGhoul2Info_v& g2_from, CGhoul2Info_v** g2_to)
{
	//int ignore;

	if (*g2_to)
	{	// This is bad.  We only want to do this if there is not yet a to declared.
		assert(0);
		return;
	}

	*g2_to = new CGhoul2Info_v;
#ifdef _FULL_G2_LEAK_CHECKING
	if (g_G2AllocServer)
	{
		g_G2ServerAlloc += sizeof(CGhoul2Info_v);
	}
	else
	{
		g_G2ClientAlloc += sizeof(CGhoul2Info_v);
	}
	g_Ghoul2Allocations += sizeof(CGhoul2Info_v);
	G2_DEBUG_ShovePtrInTracker(*g2_to);
#endif
	CGhoul2Info_v& ghoul2 = *(*g2_to);

	/*ignore = */G2API_CopyGhoul2Instance(g2_from, ghoul2, -1);

	return;
}

char* G2API_GetSurfaceName(CGhoul2Info_v& ghoul2, const int modelIndex, const int surfNumber)
{
	static char noSurface[1] = "";
	CGhoul2Info* ghlInfo = &ghoul2[modelIndex];
#endif

	if (G2_SetupModelPointers(ghlInfo))
	{
		model_t* mod = (model_t*)ghlInfo->currentModel;
		mdxmSurface_t* surf = 0;
		mdxmSurfHierarchy_t* surfInfo = 0;
		mdxmHeader_t* mdxm = nullptr;

#ifndef SP_GAME
#ifndef FINAL_BUILD
		if (!mod || !mod->data.glm || !mod->data.glm->header)
		{
			Com_Error(ERR_DROP, "G2API_GetSurfaceName: Bad model on instance %s.", ghlInfo->mFileName);
		}
#endif
#endif

		mdxm = mod->data.glm->header;

		//ok, I guess it's semi-valid for the user to be passing in surface > numSurfs because they don't know how many surfs a model
		//may have.. but how did they get that surf index to begin with? Oh well.
		if (surfNumber < 0 || surfNumber >= mdxm->numSurfaces)
		{
			Com_Printf("G2API_GetSurfaceName: You passed in an invalid surface number (%i) for model %s.\n", surfNumber, ghlInfo->mFileName);
			return noSurface;
		}

#ifdef SP_GAME
		surf = (mdxmSurface_t*)G2_FindSurface(mod, surfNumber, 0);
		if (surf)
		{
			mdxmHierarchyOffsets_t* surfIndexes = (mdxmHierarchyOffsets_t*)((byte*)ghlInfo->currentModel->data.glm->header + sizeof(mdxmHeader_t));
#else
		surf = (mdxmSurface_t*)G2_FindSurface((void*)mod, surfNumber, 0);
		if (surf)
		{
#ifndef FINAL_BUILD
			if (surf->thisSurfaceIndex < 0 || surf->thisSurfaceIndex >= mdxm->numSurfaces)
			{
				Com_Error(ERR_DROP, "G2API_GetSurfaceName: Bad surf num (%i) on surf for instance %s.", surf->thisSurfaceIndex, ghlInfo->mFileName);
			}
#endif
			mdxmHierarchyOffsets_t* surfIndexes = (mdxmHierarchyOffsets_t*)((byte*)mdxm + sizeof(mdxmHeader_t));
#endif
			surfInfo = (mdxmSurfHierarchy_t*)((byte*)surfIndexes + surfIndexes->offsets[surf->thisSurfaceIndex]);
			return surfInfo->name;
		}
	}
	return noSurface;
}

int	G2API_GetSurfaceIndex(CGhoul2Info* ghlInfo, const char* surfaceName)
{
#ifdef SP_GAME
	G2ERROR(surfaceName, "G2API_GetSurfaceIndex: NULL surfaceName");
#endif

	if (G2_SetupModelPointers(ghlInfo))
	{
		return G2_GetSurfaceIndex(ghlInfo, surfaceName);
	}
	return -1;
}

#ifdef SP_GAME
char* G2API_GetGLAName(CGhoul2Info* ghlInfo)
{
	if (G2_SetupModelPointers(ghlInfo))
	{
		assert(ghlInfo && ghlInfo->currentModel->data.glm);
		return (char*)ghlInfo->aHeader->name;
	}
	return NULL;
}

qboolean G2API_SetNewOrigin(CGhoul2Info* ghlInfo, const int boltIndex)
{
	if (G2_SetupModelPointers(ghlInfo))
	{
#else
char* G2API_GetGLAName(CGhoul2Info_v& ghlInfo, const int modelIndex)
{
	if (G2_SetupModelPointers(ghlInfo))
	{
		if (ghlInfo.size() > modelIndex)
		{
			//model_t	*mod = R_GetModelByHandle(RE_RegisterModel(ghoul2[modelIndex].mFileName));
			//return mod->mdxm->animName;

			assert(ghlInfo[modelIndex].currentModel && ghlInfo[modelIndex].currentModel->data.glm);
			return ghlInfo[modelIndex].currentModel->data.glm->header->animName;
		}
	}
	return NULL;
}

qboolean G2API_SetNewOrigin(CGhoul2Info_v& ghoul2, const int boltIndex)
{
	CGhoul2Info* ghlInfo = NULL;

	if (ghoul2.size() > 0)
	{
		ghlInfo = &ghoul2[0];
	}

	if (ghlInfo && G2_SetupModelPointers(ghlInfo))
	{
#endif
		if (boltIndex < 0)
		{
			char modelName[MAX_QPATH];
			if (ghlInfo->currentModel && ghlInfo->currentModel->name[0])
			{
				strcpy(modelName, ghlInfo->currentModel->name);
			}
			else
			{
#ifdef SP_GAME
				strcpy(modelName, "[Unknown - unexpected]");
#else
				strcpy(modelName, "None?!");
#endif
			}

			Com_Error(ERR_DROP, "Bad boltindex (%i) trying to SetNewOrigin (naughty naughty!)\nModel %s\n", boltIndex, modelName);
		}

		ghlInfo->mNewOrigin = boltIndex;
		ghlInfo->mFlags |= GHOUL2_NEWORIGIN;
		return qtrue;
	}
	return qfalse;
}

#ifdef SP_GAME
int G2API_GetBoneIndex(CGhoul2Info* ghlInfo, const char* boneName, const qboolean bAddIfNotFound)
{
	G2ERROR(boneName, "G2API_GetBoneIndex: NULL boneName");
	if (boneName && G2_SetupModelPointers(ghlInfo))
	{
		return G2_Get_Bone_Index(ghlInfo, boneName, bAddIfNotFound);
	}
	return -1;
}

void G2API_SaveGhoul2Models(CGhoul2Info_v& ghoul2)
{
	G2_SaveGhoul2Models(ghoul2);
	G2ANIM(ghoul2, "G2API_SaveGhoul2Models");
}
#else
int G2API_GetBoneIndex(CGhoul2Info* ghlInfo, const char* boneName)
{
	if (G2_SetupModelPointers(ghlInfo))
	{
		return G2_Get_Bone_Index(ghlInfo, boneName);
	}
	return -1;
}

qboolean G2API_SaveGhoul2Models(CGhoul2Info_v& ghoul2, char** buffer, int* size)
{
	return G2_SaveGhoul2Models(ghoul2, buffer, size);
}
#endif

void G2API_LoadGhoul2Models(CGhoul2Info_v& ghoul2, const char* buffer)
{
	G2_LoadGhoul2Model(ghoul2, buffer);
#ifdef SP_GAME
	G2ANIM(ghoul2, "G2API_LoadGhoul2Models");
}
#else
}

void G2API_FreeSaveBuffer(char* buffer)
{
	Z_Free(buffer);
}
#endif

// this is kinda sad, but I need to call the destructor in this module (exe), not the game.dll...
//
void G2API_LoadSaveCodeDestructGhoul2Info(CGhoul2Info_v& ghoul2)
{
#ifdef _G2_GORE
	G2API_ClearSkinGore(ghoul2);
#endif
	ghoul2.~CGhoul2Info_v();	// so I can load junk over it then memset to 0 without orphaning
}

//see if surfs have any shader info...
qboolean G2API_SkinlessModel(CGhoul2Info_v& ghoul2, const int modelIndex)
{
	CGhoul2Info* g2 = &ghoul2[modelIndex];

	if (G2_SetupModelPointers(g2))
	{
		model_t* mod = (model_t*)g2->currentModel;

		if (mod &&
			mod->data.glm &&
			mod->data.glm->header)
		{
			mdxmSurfHierarchy_t* surf = nullptr;
			int i = 0;
			mdxmHeader_t* mdxm = mod->data.glm->header;

			surf = (mdxmSurfHierarchy_t*)((byte*)mdxm + mdxm->ofsSurfHierarchy);

			for (i = 0; i < mdxm->numSurfaces; i++)
			{
				if (surf->shader[0])
				{ //found a surface with a shader name, ok.
					return qfalse;
				}

				surf = (mdxmSurfHierarchy_t*)((byte*)surf + (intptr_t)(&((mdxmSurfHierarchy_t*)0)->childIndexes[surf->numChildren]));
			}
		}
	}

	//found nothing.
	return qtrue;
}

int G2API_Ghoul2Size(const CGhoul2Info_v& ghoul2)
{
	return ghoul2.size();
}

//#ifdef _SOF2
#ifdef SP_GAME
#ifdef _G2_GORE
void ResetGoreTag(); // put here to reduce coupling

//way of seeing how many marks are on a model currently -rww
int G2API_GetNumGoreMarks(CGhoul2Info_v& ghoul2, const int modelIndex)
{
	CGhoul2Info* g2 = &ghoul2[modelIndex];

	if (g2->mGoreSetTag)
	{
		CGoreSet* goreSet = FindGoreSet(g2->mGoreSetTag);

		if (goreSet)
		{
			return goreSet->mGoreRecords.size();
		}
	}

	return 0;
}

void G2API_ClearSkinGore(CGhoul2Info_v& ghoul2)
{
	for (int i = 0; i < ghoul2.size(); i++)
	{
		if (ghoul2[i].mGoreSetTag)
		{
			DeleteGoreSet(ghoul2[i].mGoreSetTag);
			ghoul2[i].mGoreSetTag = 0;
		}
	}
}

extern int G2_DecideTraceLod(CGhoul2Info& ghoul2, int useLod);

void G2API_AddSkinGore(CGhoul2Info_v& ghoul2, SSkinGoreData& gore)
{
	if (VectorLength(gore.rayDirection) < .1f)
	{
		assert(0); // can't add gore without a shot direction
		return;
	}

	// Refresh mValid / currentModel first, like G2API_CollisionDetect does. Right after a
	// save game is loaded they still describe the models from before the load, so a saber
	// hit mark could trace into a MOD_BAD model (mdxm == NULL) and crash in G2_DecideTraceLod.
	if (!G2_SetupModelPointers(ghoul2))
	{
		return;
	}

	// make sure we have transformed the whole skeletons for each model
	G2_ConstructGhoulSkeleton(ghoul2, gore.currentTime, true, gore.scale);

	// pre generate the world matrix - used to transform the incoming ray
	G2_GenerateWorldMatrix(gore.angles, gore.position);

	// first up, translate the ray to model space
	vec3_t	transRayDirection, transHitLocation;
	TransformAndTranslatePoint(gore.hitLocation, transHitLocation, &worldMatrixInv);
	TransformPoint(gore.rayDirection, transRayDirection, &worldMatrixInv);
	if (!gore.useTheta)
	{
		vec3_t t;
		VectorCopy(gore.uaxis, t);
		TransformPoint(t, gore.uaxis, &worldMatrixInv);
	}

	int lod = 0;
	ResetGoreTag();
	const int lodbias = Com_Clamp(0, 2, G2_DecideTraceLod(ghoul2[0], r_lodbias->integer));
	const int maxLod = Com_Clamp(0, ghoul2[0].currentModel->numLods, 3);	//limit to the number of lods the main model has

	for (lod = lodbias; lod < maxLod; lod++)
	{
		// now having done that, time to build the model
		ri.GetG2VertSpaceServer()->ResetHeap();

		G2_TransformModel(ghoul2, gore.currentTime, gore.scale, ri.GetG2VertSpaceServer(), lod, true, &gore);

		// now walk each model and compute new texture coordinates
		G2_TraceModels(ghoul2, transHitLocation, transRayDirection, 0, gore.entNum, G2_NOCOLLIDE, lod, 1.0f, gore.SSize, gore.TSize, gore.theta, gore.shader, &gore, qtrue);
	}
}
#else

void G2API_ClearSkinGore(CGhoul2Info_v& ghoul2) {}
void G2API_AddSkinGore(CGhoul2Info_v& ghoul2, SSkinGoreData& gore) {}

#endif
#else
#ifdef _G2_GORE
void ResetGoreTag(); // put here to reduce coupling

//way of seeing how many marks are on a model currently -rww
int G2API_GetNumGoreMarks(CGhoul2Info_v& ghoul2, const int modelIndex)
{
	const CGhoul2Info* g2 = &ghoul2[modelIndex];

	if (g2->mGoreSetTag)
	{
		const CGoreSet* goreSet = FindGoreSet(g2->mGoreSetTag);

		if (goreSet)
		{
			return goreSet->mGoreRecords.size();
		}
	}

	return 0;
}

void G2API_ClearSkinGore(CGhoul2Info_v& ghoul2)
{
	int i = 0;

	for (i = 0; i < ghoul2.size(); i++)
	{
		if (ghoul2[i].mGoreSetTag)
		{
			DeleteGoreSet(ghoul2[i].mGoreSetTag);
			ghoul2[i].mGoreSetTag = 0;
		}
	}
}

extern int G2_DecideTraceLod(CGhoul2Info& ghoul2, int useLod);
void G2API_AddSkinGore(CGhoul2Info_v& ghoul2, SSkinGoreData& gore)
{
	if (VectorLength(gore.rayDirection) < .1f)
	{
		assert(0); // can't add gore without a shot direction
		return;
	}

	// Refresh mValid / currentModel first, like G2API_CollisionDetect does. Right after a
	// save game is loaded they still describe the models from before the load, so a saber
	// hit mark could trace into a MOD_BAD model (mdxm == NULL) and crash in G2_DecideTraceLod.
	if (!G2_SetupModelPointers(ghoul2))
	{
		return;
	}

	// make sure we have transformed the whole skeletons for each model
	G2_ConstructGhoulSkeleton(ghoul2, gore.currentTime, true, gore.scale);

	// pre generate the world matrix - used to transform the incoming ray
	G2_GenerateWorldMatrix(gore.angles, gore.position);

	// first up, translate the ray to model space
	vec3_t	transRayDirection, transHitLocation;
	TransformAndTranslatePoint(gore.hitLocation, transHitLocation, &worldMatrixInv);
	TransformPoint(gore.rayDirection, transRayDirection, &worldMatrixInv);

	int lod = 0;
	ResetGoreTag();
	const int lodbias = Com_Clamp(0, 2, G2_DecideTraceLod(ghoul2[0], ri.Cvar_VariableIntegerValue("r_lodbias")));
	const int maxLod = Com_Clamp(0, ghoul2[0].currentModel->numLods, 3);	//limit to the number of lods the main model has
	for (lod = lodbias; lod < maxLod; lod++)
	{
		// now having done that, time to build the model
		ri.GetG2VertSpaceServer()->ResetHeap();

		G2_TransformModel(ghoul2, gore.currentTime, gore.scale, ri.GetG2VertSpaceServer(), lod, true);

		// now walk each model and compute new texture coordinates
		G2_TraceModels(ghoul2, transHitLocation, transRayDirection, 0, gore.entNum, 0, lod, 0.0f, gore.SSize, gore.TSize, gore.theta, gore.shader, &gore, qtrue);
	}
}
#endif
#endif

qboolean G2_TestModelPointers(CGhoul2Info* ghlInfo) // returns true if the model is properly set up
{
#ifdef SP_GAME
	G2ERROR(ghlInfo, "G2_TestModelPointers: NULL ghlInfo");
#else
	G2ERROR(ghlInfo, "NULL ghlInfo");
#endif
	if (!ghlInfo)
	{
		return qfalse;
	}
	ghlInfo->mValid = false;
	if (ghlInfo->mModelindex != -1)
	{
#ifndef SP_GAME
		if (ri.Cvar_VariableIntegerValue("dedicated") ||
			(G2_ShouldRegisterServer())) //supreme hackery!
		{
			ghlInfo->mModel = RE_RegisterServerModel(ghlInfo->mFileName);
		}
		else
		{
#endif
		ghlInfo->mModel = RE_RegisterModel(ghlInfo->mFileName);
#ifndef SP_GAME
		}
#endif
		ghlInfo->currentModel = R_GetModelByHandle(ghlInfo->mModel);
		if (ghlInfo->currentModel &&
			ghlInfo->currentModel->type == MOD_MDXM) //Rend2 - data is a union now, so we need to make sure it's also a glm that is loaded
		{
			if (ghlInfo->currentModel->data.glm &&
				ghlInfo->currentModel->data.glm->header)
			{
				mdxmHeader_t* mdxm = ghlInfo->currentModel->data.glm->header;
				if (ghlInfo->currentModelSize)
				{
					if (ghlInfo->currentModelSize != mdxm->ofsEnd)
					{
						Com_Error(ERR_DROP, "Ghoul2 model was reloaded and has changed, map must be restarted.\n");
					}
				}

				ghlInfo->currentModelSize = mdxm->ofsEnd;
#ifdef SP_GAME
				ghlInfo->animModel = R_GetModelByHandle(mdxm->animIndex + ghlInfo->animModelIndexOffset);
#else
				ghlInfo->animModel = R_GetModelByHandle(mdxm->animIndex);
#endif

				if (ghlInfo->animModel)
				{
					ghlInfo->aHeader = ghlInfo->animModel->data.gla;
					if (ghlInfo->aHeader)
					{
						if (ghlInfo->currentAnimModelSize)
						{
							if (ghlInfo->currentAnimModelSize != ghlInfo->aHeader->ofsEnd)
							{
								Com_Error(ERR_DROP, "Ghoul2 model was reloaded and has changed, map must be restarted.\n");
							}
						}
						ghlInfo->currentAnimModelSize = ghlInfo->aHeader->ofsEnd;
						ghlInfo->mValid = true;
					}
				}
			}
		}
	}
	if (!ghlInfo->mValid)
	{
#ifdef SP_GAME
		ghlInfo->currentModel = NULL;
		ghlInfo->currentModelSize = 0;
		ghlInfo->animModel = NULL;
		ghlInfo->currentAnimModelSize = 0;
		ghlInfo->aHeader = NULL;
#else
		ghlInfo->currentModel = 0;
		ghlInfo->currentModelSize = 0;
		ghlInfo->animModel = 0;
		ghlInfo->currentAnimModelSize = 0;
		ghlInfo->aHeader = 0;
#endif
	}
	return (qboolean)ghlInfo->mValid;
}

#ifdef G2_PERFORMANCE_ANALYSIS
#include "qcommon/timing.h"
extern timing_c G2PerformanceTimer_G2_SetupModelPointers;
extern int G2Time_G2_SetupModelPointers;
#endif

qboolean G2_SetupModelPointers(CGhoul2Info* ghlInfo) // returns true if the model is properly set up
{
#ifdef G2_PERFORMANCE_ANALYSIS
	G2PerformanceTimer_G2_SetupModelPointers.Start();
#endif
#ifdef SP_GAME
	G2ERROR(ghlInfo, "G2_SetupModelPointers: NULL ghlInfo");
	if (!ghlInfo)
	{
		return qfalse;
	}
#else
	G2ERROR(ghlInfo, "NULL ghlInfo");
	if (!ghlInfo)
	{
		return qfalse;
	}

	//	if (ghlInfo->mValid && ghlInfo->currentModel)
	if (0)
	{ //rww - Why are we bothering with all this? We can't change models like this anyway.
	  //This function goes over 200k on the precision timer (in debug, but still), so I'm
	  //cutting it off here because it gets called constantly.
#ifdef G2_PERFORMANCE_ANALYSIS
		G2Time_G2_SetupModelPointers += G2PerformanceTimer_G2_SetupModelPointers.End();
#endif
		return qtrue;
	}
#endif

	ghlInfo->mValid = false;

	//	G2WARNING(ghlInfo->mModelindex != -1,"Setup request on non-used info slot?");
	if (ghlInfo->mModelindex != -1)
	{
		G2ERROR(ghlInfo->mFileName[0], "empty ghlInfo->mFileName");

#ifndef SP_GAME
		// RJ - experimental optimization!
		if (!ghlInfo->mModel || 1)
		{
			if (ri.Cvar_VariableIntegerValue("dedicated") ||
				(G2_ShouldRegisterServer())) //supreme hackery!
			{
				ghlInfo->mModel = RE_RegisterServerModel(ghlInfo->mFileName);
			}
			else
			{
#endif

		// RJ - experimental optimization!
		ghlInfo->mModel = RE_RegisterModel(ghlInfo->mFileName);
#ifndef SP_GAME
			}
#endif
		ghlInfo->currentModel = R_GetModelByHandle(ghlInfo->mModel);
#ifndef SP_GAME
		}
#endif

		G2ERROR(ghlInfo->currentModel, va("NULL Model (glm) %s", ghlInfo->mFileName));
		if (ghlInfo->currentModel)
		{
			G2ERROR(ghlInfo->currentModel->modelData, va("Model has no mdxm (glm) %s", ghlInfo->mFileName));

			if (ghlInfo->currentModel->data.glm && ghlInfo->currentModel->data.glm->header)
			{
				mdxmHeader_t* mdxm = ghlInfo->currentModel->data.glm->header;
				if (ghlInfo->currentModelSize)
				{
					if (ghlInfo->currentModelSize != mdxm->ofsEnd)
					{
						Com_Error(ERR_DROP, "Ghoul2 model was reloaded and has changed, map must be restarted.\n");
					}
				}
				ghlInfo->currentModelSize = mdxm->ofsEnd;
				G2ERROR(ghlInfo->currentModelSize, va("Zero sized Model? (glm) %s", ghlInfo->mFileName));

#ifdef SP_GAME
				ghlInfo->animModel = R_GetModelByHandle(mdxm->animIndex + ghlInfo->animModelIndexOffset);
#else
				ghlInfo->animModel = R_GetModelByHandle(mdxm->animIndex);
#endif
				G2ERROR(ghlInfo->animModel, va("NULL Model (gla) %s", ghlInfo->mFileName));

				if (ghlInfo->animModel)
				{
					ghlInfo->aHeader = ghlInfo->animModel->data.gla;
					G2ERROR(ghlInfo->aHeader, va("Model has no mdxa (gla) %s", ghlInfo->mFileName));
					if (ghlInfo->aHeader)
					{
						if (ghlInfo->currentAnimModelSize)
						{
							if (ghlInfo->currentAnimModelSize != ghlInfo->aHeader->ofsEnd)
							{
								Com_Error(ERR_DROP, "Ghoul2 model was reloaded and has changed, map must be restarted.\n");
							}
						}

						ghlInfo->currentAnimModelSize = ghlInfo->aHeader->ofsEnd;
						G2ERROR(ghlInfo->currentAnimModelSize, va("Zero sized Model? (gla) %s", ghlInfo->mFileName));
						ghlInfo->mValid = true;
					}
				}
			}
		}
	}
	if (!ghlInfo->mValid)
	{
#ifdef SP_GAME
		ghlInfo->currentModel = NULL;
		ghlInfo->currentModelSize = 0;
		ghlInfo->animModel = NULL;
		ghlInfo->currentAnimModelSize = 0;
		ghlInfo->aHeader = NULL;
#else
		ghlInfo->currentModel = 0;
		ghlInfo->currentModelSize = 0;
		ghlInfo->animModel = 0;
		ghlInfo->currentAnimModelSize = 0;
		ghlInfo->aHeader = 0;
#endif
	}

#ifdef G2_PERFORMANCE_ANALYSIS
	G2Time_G2_SetupModelPointers += G2PerformanceTimer_G2_SetupModelPointers.End();
#endif
	return (qboolean)ghlInfo->mValid;
}

qboolean G2_SetupModelPointers(CGhoul2Info_v& ghoul2) // returns true if any model is properly set up
{
#ifdef SP_GAME
	qboolean ret = qfalse;

	for (int i = 0; i < ghoul2.size(); i++)
	{
#else
	bool ret = false;
	int i = 0;
	for (i = 0; i < ghoul2.size(); i++)
	{
#endif
		qboolean r = G2_SetupModelPointers(&ghoul2[i]);
#ifdef SP_GAME
		ret = (qboolean)(ret || r);
	}
	return ret;
#else
		ret = ret || r;
	}
	return (qboolean)ret;
#endif
}

qboolean G2API_IsGhoul2InfovValid(const CGhoul2Info_v& ghoul2)
{
	return (qboolean)ghoul2.IsValid();
}

#ifdef SP_GAME
const char* G2API_GetModelName(CGhoul2Info_v& ghoul2, const int modelIndex)
{
#else
const char* G2API_GetModelName(CGhoul2Info_v& ghoul2, int modelIndex)
{
#endif
	return ghoul2[modelIndex].mFileName;
}
